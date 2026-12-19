#pragma once
#include <mmdeviceapi.h>
#include <audiopolicy.h>
#include <appmodel.h>
#include <shobjidl.h>

namespace Volume {
#ifdef TRAY_SETTINGS_TEST
wchar_t key[128];
#else
constexpr auto key=L"Software\\TrayTools\\TrayMediaControl";
#endif
constexpr UINT scroll=WM_APP+10, hoverTimer=11, tipTimer=12;
bool enabled;
int step=2;
HHOOK hook;
RECT rect;
struct Wheel {
    int rest=0;
    ULONGLONG times[20]{};
    unsigned index=0;
    ULONGLONG last=0;
    int steps(int delta,ULONGLONG now) {
        if (now-last>500 || (rest<0 && delta>0) || (rest>0 && delta<0)) rest=0;
        last=now;
        rest+=delta;
        int n=rest/WHEEL_DELTA;
        rest%=WHEEL_DELTA;
        int allowed=0;
        while (allowed<abs(n) && (!times[index] || now-times[index]>=1000)) {
            times[index]=now;
            index=(index+1)%(20/step);
            ++allowed;
        }
        return n<0?-allowed:allowed;
    }
} wheel;

template<class T> struct Ref {
    T* p=nullptr;
    ~Ref() { if (p) p->Release(); }
    T* operator->() const { return p; }
};
struct Source {
    wchar_t id[256]{},path[1024]{},name[256]{};
    void resolve(LPCWSTR app) {
        *this=Source{};
        if (!app || !*app || FAILED(StringCchCopyW(id,256,app))) return;
        wchar_t item[300];
        StringCchPrintfW(item,300,L"shell:AppsFolder\\%ls",id);
        Ref<IShellItem2> shell;
        if (FAILED(SHCreateItemFromParsingName(item,nullptr,IID_PPV_ARGS(&shell.p)))) return;
        constexpr PROPERTYKEY target={{0xb9b4b3fc,0x2b51,0x4a42,{0xb5,0xd8,0x32,0x41,0x46,0xaf,0xcf,0x25}},2};
        PWSTR text=nullptr;
        if (SUCCEEDED(shell->GetString(target,&text))) {
            StringCchCopyW(path,1024,text);
            CoTaskMemFree(text);
        }
        if (SUCCEEDED(shell->GetDisplayName(SIGDN_NORMALDISPLAY,&text))) {
            StringCchCopyW(name,256,text);
            CoTaskMemFree(text);
        }
    }
    bool matches(DWORD pid) const {
        HANDLE process=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION,FALSE,pid);
        if (!process) return false;
        wchar_t app[256]{},exe[1024]{};
        UINT32 len=256;
        bool same=GetApplicationUserModelId(process,&len,app)==ERROR_SUCCESS && !_wcsicmp(app,id);
        DWORD size=1024;
        if (!same && QueryFullProcessImageNameW(process,0,exe,&size)) {
            auto base=wcsrchr(exe,L'\\');
            base=base?base+1:exe;
            same=!*path?(!_wcsicmp(base,id) || !_wcsicmp(exe,id)):!_wcsicmp(exe,path);
            auto ext=wcsrchr(base,L'.');
            if (ext) *ext=0;
            if (!*path) same=same || !_wcsicmp(base,id) || !_wcsicmp(base,name);
        }
        CloseHandle(process);
        return same;
    }
} source;

int adjusted(float value,int steps) {
    int result=int(value*100+0.5f)+steps*step;
    return result<0?0:result>100?100:result;
}
// Zero steps is a read-only diagnostic.
int volume(int steps) {
    if (!session) return -1;
    if (!*source.id) {
        HSTRING id=nullptr;
        if (FAILED(session->get_SourceAppUserModelId(&id))) return -1;
        source.resolve(WindowsGetStringRawBuffer(id,nullptr));
        WindowsDeleteString(id);
    }
    if (!*source.id) return -1;
    Ref<IMMDeviceEnumerator> devices;
    Ref<IMMDeviceCollection> outputs;
    if (FAILED(CoCreateInstance(__uuidof(MMDeviceEnumerator),nullptr,CLSCTX_INPROC_SERVER,
                                IID_PPV_ARGS(&devices.p))) ||
        FAILED(devices->EnumAudioEndpoints(eRender,DEVICE_STATE_ACTIVE,&outputs.p))) return -1;
    UINT count=0;
    outputs->GetCount(&count);
    Ref<ISimpleAudioVolume> best;
    int rank=0;
    bool ambiguous=false;
    for (UINT i=0;i<count;i++) {
        Ref<IMMDevice> device;
        Ref<IAudioSessionManager2> mixer;
        Ref<IAudioSessionEnumerator> entries;
        if (FAILED(outputs->Item(i,&device.p)) ||
            FAILED(device->Activate(__uuidof(IAudioSessionManager2),CLSCTX_ALL,nullptr,(void**)&mixer.p)) ||
            FAILED(mixer->GetSessionEnumerator(&entries.p))) continue;
        int n=0;
        entries->GetCount(&n);
        for (int j=0;j<n;j++) {
            Ref<IAudioSessionControl> entry;
            Ref<IAudioSessionControl2> control;
            AudioSessionState state;
            DWORD pid=0;
            if (FAILED(entries->GetSession(j,&entry.p)) ||
                FAILED(entry->QueryInterface(IID_PPV_ARGS(&control.p))) ||
                FAILED(control->GetState(&state)) || state==AudioSessionStateExpired ||
                FAILED(control->GetProcessId(&pid)) || !pid || !source.matches(pid)) continue;
            int score=state==AudioSessionStateActive?2:1;
            if (score==rank) { ambiguous=true; continue; }
            if (score<rank) continue;
            Ref<ISimpleAudioVolume> candidate;
            if (FAILED(entry->QueryInterface(IID_PPV_ARGS(&candidate.p)))) continue;
            if (best.p) best.p->Release();
            best.p=candidate.p;
            candidate.p=nullptr;
            rank=score;
            ambiguous=false;
        }
    }
    float level=0;
    if (ambiguous || !best.p || FAILED(best->GetMasterVolume(&level))) return -1;
    int result=adjusted(level,steps);
    if (steps && FAILED(best->SetMasterVolume(result/100.f,nullptr))) return -1;
    return result;
}

void stop() {
    if (hook) UnhookWindowsHookEx(hook);
    hook=nullptr;
    KillTimer(Tray::hwnd,hoverTimer);
    wheel.rest=0;
}
bool over(POINT pt) {
    if (!PtInRect(&rect,pt)) return false;
    HWND root=GetAncestor(WindowFromPoint(pt),GA_ROOT);
    DWORD pid=0,shell=0;
    GetWindowThreadProcessId(root,&pid);
    GetWindowThreadProcessId(FindWindowW(L"Shell_TrayWnd",nullptr),&shell);
    return pid && pid==shell;
}
LRESULT CALLBACK mouse(int code,WPARAM w,LPARAM l) {
    if (code==HC_ACTION && w==WM_MOUSEWHEEL) {
        auto event=(MSLLHOOKSTRUCT*)l;
        if (over(event->pt) && PostMessageW(Tray::hwnd,scroll,HIWORD(event->mouseData),0)) return 1;
    }
    return CallNextHookEx(nullptr,code,w,l);
}
void hover() {
    NOTIFYICONIDENTIFIER icon{};
    icon.cbSize=sizeof(icon);
    icon.hWnd=Tray::hwnd;
    icon.uID=1;
    POINT pt;
    if (!enabled || !GetCursorPos(&pt) || FAILED(Shell_NotifyIconGetRect(&icon,&rect)) || !over(pt)) {
        stop();
        return;
    }
    if (!hook) {
        hook=SetWindowsHookExW(WH_MOUSE_LL,mouse,GetModuleHandleW(nullptr),0);
        if (hook) SetTimer(Tray::hwnd,hoverTimer,250,nullptr);
    }
}
void change(int delta) {
    int steps=wheel.steps(delta,GetTickCount64());
    if (!enabled || !steps) return;
    int level=volume(steps);
    wchar_t tip[128];
    if (level<0) StringCchCopyW(tip,128,L"TrayMediaControl · Nie rozpoznano sesji audio");
    else StringCchPrintfW(tip,128,L"TrayMediaControl · Głośność aplikacji %d%%",level);
    Tray::show(Tray::data.hIcon,tip);
    SetTimer(Tray::hwnd,tipTimer,1500,nullptr);
}
void setStep(int n) {
    if (n<1 || n>10) return;
    DWORD value=n;
    if (RegSetKeyValueW(HKEY_CURRENT_USER,key,L"Step",REG_DWORD,&value,sizeof(value))!=ERROR_SUCCESS) {
        MessageBoxW(Tray::hwnd,L"Nie udało się zapisać ustawienia.",L"TrayMediaControl",MB_ICONWARNING);
        return;
    }
    step=n;
    wheel=Wheel{};
}
void load() {
    DWORD value=0,size=sizeof(value);
    enabled=RegGetValueW(HKEY_CURRENT_USER,key,L"Wheel",RRF_RT_REG_DWORD,nullptr,&value,&size)==ERROR_SUCCESS && value==1;
    size=sizeof(value);
    if (RegGetValueW(HKEY_CURRENT_USER,key,L"Step",RRF_RT_REG_DWORD,nullptr,&value,&size)==ERROR_SUCCESS && value>=1 && value<=10) step=int(value);
}
void toggleSetting() {
    DWORD value=!enabled;
    if (RegSetKeyValueW(HKEY_CURRENT_USER,key,L"Wheel",REG_DWORD,&value,sizeof(value))!=ERROR_SUCCESS)
        MessageBoxW(Tray::hwnd,L"Nie udało się zapisać ustawienia.",L"TrayMediaControl",MB_ICONWARNING);
    else enabled=value;
    if (!enabled) stop();
}
}
