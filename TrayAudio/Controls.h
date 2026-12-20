constexpr UINT levelChanged=WM_APP+4,scroll=WM_APP+5;
class VolumeListener final : public IAudioEndpointVolumeCallback {
    LONG refs=1;
public:
    HWND window=nullptr;
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID id,void** out) override {
        if (!out) return E_POINTER;
        *out=nullptr;
        if (id!=IID_IUnknown && id!=__uuidof(IAudioEndpointVolumeCallback)) return E_NOINTERFACE;
        *out=static_cast<IAudioEndpointVolumeCallback*>(this);
        AddRef();
        return S_OK;
    }
    ULONG STDMETHODCALLTYPE AddRef() override { return InterlockedIncrement(&refs); }
    ULONG STDMETHODCALLTYPE Release() override { return InterlockedDecrement(&refs); }
    HRESULT STDMETHODCALLTYPE OnNotify(AUDIO_VOLUME_NOTIFICATION_DATA*) override {
        PostMessageW(window,levelChanged,0,0);
        return S_OK;
    }
};
VolumeListener levels;
void detach(Output& o) {
    if (!o.volume) return;
    o.volume->UnregisterControlChangeNotify(&levels);
    o.volume->Release();
    o.volume=nullptr;
}
void attach(IMMDevice* device,Output& o) {
    if (!levels.window) return;
    if (o.volume) {
        float value;
        if (SUCCEEDED(o.volume->GetMasterVolumeLevelScalar(&value))) return;
        detach(o);
    }
    if (SUCCEEDED(device->Activate(__uuidof(IAudioEndpointVolume),CLSCTX_ALL,nullptr,(void**)&o.volume)))
        o.volume->RegisterControlChangeNotify(&levels);
}
void readLevel(Output& o) {
    float v;
    BOOL muted=FALSE;
    o.level=o.volume && SUCCEEDED(o.volume->GetMasterVolumeLevelScalar(&v))?int(v*100+.5f):-1;
    o.muted=o.volume && SUCCEEDED(o.volume->GetMute(&muted)) && muted;
}
int wheelLevel(const Profile& p,int current,int steps) {
    int target=current+steps*2;
    if (target<0) return 0;
    return target>p.maximum()?p.maximum():target;
}
float activationLevel(const Profile& p,float current) {
    if (p.start>=0) return p.start/100.f;
    float ceiling=p.maximum()/100.f;
    return current<ceiling?current:ceiling;
}
bool adjust(Output& o,int steps) {
    readLevel(o);
    if (!o.volume) return false;
    if (!steps) return SUCCEEDED(o.volume->SetMute(!o.muted,nullptr));
    if (o.level<0) return false;
    int target=wheelLevel(o.profile,o.level,steps);
    return SUCCEEDED(o.volume->SetMasterVolumeLevelScalar(target/100.f,nullptr));
}
bool prepare(Output& o,float& original) {
    auto& p=o.profile;
    if (p.start<0 && p.limit<0) return true;
    if (!o.volume) return false;
    float current=0;
    if (FAILED(o.volume->GetMasterVolumeLevelScalar(&current))) return false;
    float target=activationLevel(p,current);
    if (current==target) return true;
    if (FAILED(o.volume->SetMasterVolumeLevelScalar(target,nullptr))) return false;
    original=current;
    return p.limit<0 || (SUCCEEDED(o.volume->GetMasterVolumeLevelScalar(&current)) &&
                         current<=p.limit/100.f+.00001f);
}

namespace Wheel {
HHOOK hook;
RECT rect;
HWND window;
UINT icon;
int rest;
void stop() {
    if (hook) UnhookWindowsHookEx(hook);
    if (window) KillTimer(window,2);
    hook=nullptr;
    rest=0;
    icon=0;
}
bool over(POINT pt) {
    if (!PtInRect(&rect,pt)) return false;
    DWORD pid=0,shell=0;
    GetWindowThreadProcessId(GetAncestor(WindowFromPoint(pt),GA_ROOT),&pid);
    GetWindowThreadProcessId(FindWindowW(L"Shell_TrayWnd",nullptr),&shell);
    return pid && pid==shell;
}
LRESULT CALLBACK mouse(int code,WPARAM wp,LPARAM lp) {
    if (code==HC_ACTION && wp==WM_MOUSEWHEEL) {
        auto event=(MSLLHOOKSTRUCT*)lp;
        if (over(event->pt) && PostMessageW(window,scroll,icon,short(HIWORD(event->mouseData)))) return 1;
    }
    return CallNextHookEx(nullptr,code,wp,lp);
}
void hover(Output* o) {
    if (!options.wheel || !o || !o->installed || !o->volume || menuOpen) return stop();
    if (hook && icon!=o->icon.uID) stop();
    window=o->icon.hWnd;
    icon=o->icon.uID;
    NOTIFYICONIDENTIFIER info{sizeof(info),window,icon,{}};
    POINT pt;
    if (!GetCursorPos(&pt) || FAILED(Shell_NotifyIconGetRect(&info,&rect)) || !over(pt)) return stop();
    if (!hook) {
        hook=SetWindowsHookExW(WH_MOUSE_LL,mouse,GetModuleHandleW(nullptr),0);
        if (!hook || !SetTimer(window,2,250,nullptr)) stop();
    }
}
}

wchar_t activeId[512]{},stableId[512]{};
Output* byId(LPCWSTR id) {
    for (auto p=outputs;p;p=p->next) if (!_wcsicmp(id,p->id)) return p;
    return nullptr;
}
void warn(HWND w,LPCWSTR message) {
    auto p=outputs;
    while (p && !p->installed) p=p->next;
    if (!p && !fallback.installed) {
        MessageBoxW(w,message,L"TrayAudio",MB_ICONWARNING);
        return;
    }
    auto notice=p?p->icon:fallback.icon;
    notice.uFlags=NIF_INFO;
    notice.dwInfoFlags=NIIF_WARNING;
    lstrcpynW(notice.szInfoTitle,L"TrayAudio",64);
    lstrcpynW(notice.szInfo,message,256);
    Shell_NotifyIconW(NIM_MODIFY,&notice);
}
bool activate(HWND w,Output& o,bool callsOnly=false,Output* previous=nullptr) {
    float original=-1;
    if (!callsOnly && !prepare(o,original)) {
        warn(w,L"Could not apply the volume profile. Switching cancelled.");
        return false;
    }
    if (!selectOutput(o.id,callsOnly,o.profile.calls)) {
        // A partial policy failure may already have routed playback here.
        // Never raise the level again on that path.
        if (original>=0) {
            float current;
            if (SUCCEEDED(o.volume->GetMasterVolumeLevelScalar(&current)) && original<current)
                o.volume->SetMasterVolumeLevelScalar(original,nullptr);
        }
        PostMessageW(w,changed,0,0);
        warn(w,L"Windows could not set all requested audio roles.");
        return false;
    }
    if (!callsOnly) {
        lstrcpynW(stableId,o.id,512);
        lstrcpynW(o.previous,previous?previous->id:L"",512);
        if (o.profile.tone) Tone::start(w,o.id);
    }
    PostMessageW(w,changed,0,0);
    return true;
}

// A smaller number wins. Only a new connection can preempt a manual choice.
Output* automaticTarget(Output* old) {
    Output* best=nullptr;
    for (auto p=outputs;p;p=p->next) {
        if (!p->connected || !p->profile.automatic || p->wasConnected) continue;
        if (old && old->connected && old->profile.automatic && old->profile.priority<=p->profile.priority) continue;
        if (!best || p->profile.priority<best->profile.priority) best=p;
    }
    if (best) return best;
    if (!old || old->connected) return nullptr;
    if (options.restore) {
        auto back=byId(old->previous);
        if (back && back->connected) return back;
    }
    if (old->profile.automatic) {
        for (auto p=outputs;p;p=p->next)
            if (p->connected && p->profile.automatic && (!best || p->profile.priority<best->profile.priority)) best=p;
    }
    return best;
}
Output* nextFavorite(Output* current) {
    Output* first=nullptr;
    bool passed=!current;
    for (auto p=outputs;p;p=p->next) {
        if (p==current) { passed=true; continue; }
        if (!p->profile.favorite) continue;
        if (passed) return p;
        if (!first) first=p;
    }
    return first;
}
