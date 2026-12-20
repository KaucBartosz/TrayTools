#define _UNICODE
#include <windows.h>
#include <shellapi.h>
#include <initguid.h>
#include <mmdeviceapi.h>
#include <strsafe.h>
#include "../TrayStartup.h"
#include "Icons.h"
#include <propsys.h>
#include <endpointvolume.h>
#include "Tone.h"

#include "../TrayBridge.h"
namespace {
constexpr UINT tray = WM_APP+1, changed = WM_APP+2;
const UINT taskbar = RegisterWindowMessageW(L"TaskbarCreated");
IMMDeviceEnumerator* devices = nullptr;
constexpr UINT rescan=WM_APP+3;

} // namespace

// Keep external linkage: the implementation lives in Windows. With internal
// linkage GCC can devirtualize this COM call to an unreachable target.
// IPolicyConfig is an undocumented Windows interface. Keep the ten unused slots.
struct Policy : IUnknown {
    virtual HRESULT STDMETHODCALLTYPE GetMixFormat() = 0;
    virtual HRESULT STDMETHODCALLTYPE GetDeviceFormat() = 0;
    virtual HRESULT STDMETHODCALLTYPE ResetDeviceFormat() = 0;
    virtual HRESULT STDMETHODCALLTYPE SetDeviceFormat() = 0;
    virtual HRESULT STDMETHODCALLTYPE GetProcessingPeriod() = 0;
    virtual HRESULT STDMETHODCALLTYPE SetProcessingPeriod() = 0;
    virtual HRESULT STDMETHODCALLTYPE GetShareMode() = 0;
    virtual HRESULT STDMETHODCALLTYPE SetShareMode() = 0;
    virtual HRESULT STDMETHODCALLTYPE GetPropertyValue() = 0;
    virtual HRESULT STDMETHODCALLTYPE SetPropertyValue() = 0;
    virtual HRESULT STDMETHODCALLTYPE SetDefaultEndpoint(LPCWSTR, ERole) = 0;
};

namespace {
bool selectOutput(LPCWSTR id,bool callsOnly,bool calls) {
    if (!devices) return false;
    IMMDevice* device = nullptr;
    if (FAILED(devices->GetDevice(id, &device))) return false;
    DWORD state = 0;
    device->GetState(&state);
    device->Release();
    if (state != DEVICE_STATE_ACTIVE) return false;
    CLSID cls;
    IID iid;
    CLSIDFromString(L"{870AF99C-171D-4F9E-AF0D-E63DF40C2BC9}", &cls);
    IIDFromString(L"{F8679F50-850A-41CF-9C72-430F290290C8}", &iid);
    Policy* policy = nullptr;
    if (FAILED(CoCreateInstance(cls,nullptr,CLSCTX_INPROC_SERVER,iid,(void**)&policy))) return false;
    bool ok = callsOnly || (SUCCEEDED(policy->SetDefaultEndpoint(id,eConsole)) &&
                            SUCCEEDED(policy->SetDefaultEndpoint(id,eMultimedia)));
    if (ok && (callsOnly || calls)) ok=SUCCEEDED(policy->SetDefaultEndpoint(id,eCommunications));
    policy->Release();
    return ok;
}

class Listener final : public IMMNotificationClient {
    LONG refs = 1; // The process owns the initial reference for its lifetime.
    HWND window;
public:
    explicit Listener(HWND w): window(w) {}
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID iid, void** out) override {
        if (!out) return E_POINTER;
        *out = nullptr;
        if (iid != IID_IUnknown && iid != __uuidof(IMMNotificationClient)) return E_NOINTERFACE;
        *out = static_cast<IMMNotificationClient*>(this);
        AddRef();
        return S_OK;
    }
    ULONG STDMETHODCALLTYPE AddRef() override { return InterlockedIncrement(&refs); }
    ULONG STDMETHODCALLTYPE Release() override {
        return InterlockedDecrement(&refs);
    }
    HRESULT STDMETHODCALLTYPE OnDefaultDeviceChanged(EDataFlow f, ERole r, LPCWSTR) override {
        if (f == eRender && (r == eMultimedia || r == eCommunications)) PostMessageW(window,changed,0,0);
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE OnDeviceAdded(LPCWSTR) override { PostMessageW(window,rescan,0,0); return S_OK; }
    HRESULT STDMETHODCALLTYPE OnDeviceRemoved(LPCWSTR) override { PostMessageW(window,rescan,0,0); return S_OK; }
    HRESULT STDMETHODCALLTYPE OnDeviceStateChanged(LPCWSTR,DWORD) override { PostMessageW(window,rescan,0,0); return S_OK; }
    HRESULT STDMETHODCALLTYPE OnPropertyValueChanged(LPCWSTR,const PROPERTYKEY) override { PostMessageW(window,rescan,0,0); return S_OK; }
};
Listener* listener=nullptr;
#ifdef TRAY_AUDIO_TEST
wchar_t settings[128];
#else
constexpr auto settings=L"Software\\TrayTools\\TrayAudio\\Outputs";
#endif
constexpr UINT firstStyle=10,firstOutput=100;
constexpr DWORD visibleFlag=0x100;
constexpr PROPERTYKEY friendlyName={{0xa45c254e,0xdf1c,0x4efd,{0x80,0x20,0x67,0xd1,0x46,0xa8,0x50,0xe0}},14};

#include "Profiles.h"
struct Output {
    Profile profile;
    IAudioEndpointVolume* volume;
    int level;
    bool muted,calls,wasConnected;
    wchar_t previous[512];
    LPCWSTR name() const { return *profile.alias?profile.alias:label; }
    Output* next;
    LPWSTR id;
    wchar_t label[256];
    NOTIFYICONDATAW icon;
    unsigned style;
    bool connected,visible,installed;
};
Output* outputs=nullptr;
Output fallback{};

bool menuOpen=false,initialized=false,volumePending=false;
#include "ProfileDialog.h"
#include "Controls.h"

Output* find(UINT number) {
    for (auto p=outputs;p;p=p->next) if (p->icon.uID==number) return p;
    return number==0?&fallback:nullptr;
}
void setup(Output& o,HWND w,UINT uid) {
    o.icon.cbSize=sizeof(o.icon);
    o.icon.hWnd=w;
    o.icon.uID=uid;
    o.icon.uFlags=NIF_ICON|NIF_TIP|NIF_MESSAGE;
    o.icon.uCallbackMessage=tray;
}
void hide(Output& o) {
    if (o.installed) Shell_NotifyIconW(NIM_DELETE,&o.icon);
    o.installed=false;
}
HICON describe(Output& o,bool active,wchar_t (&tip)[128]) {
    wchar_t volume[24]{};
    if (o.id && o.level>=0) StringCchPrintfW(volume,24,L" | %d%%",o.level);
    StringCchPrintfW(tip,128,L"%.76ls%ls%ls%ls%ls",o.name(),active?L" | Active":L"",
                     volume,o.muted?L" | Muted":L"",o.calls?L" | Calls":L"");
    return Artwork::get(o.style,active,o.muted,o.calls);
}
bool show(Output& o,bool active) {
    wchar_t tip[128];
    auto h=describe(o,active,tip);
    if (o.installed && o.icon.hIcon==h && !wcscmp(tip,o.icon.szTip)) return true;
    o.icon.hIcon=h;
    StringCchCopyW(o.icon.szTip,128,tip);
    o.installed=Shell_NotifyIconW(o.installed?NIM_MODIFY:NIM_ADD,&o.icon) ||
                Shell_NotifyIconW(o.installed?NIM_ADD:NIM_MODIFY,&o.icon);
    return o.installed;
}

void defaultId(ERole role,wchar_t (&id)[512]) {
    IMMDevice* device=nullptr;
    LPWSTR current=nullptr;
    *id=0;
    if (devices && SUCCEEDED(devices->GetDefaultAudioEndpoint(eRender,role,&device))) {
        if (SUCCEEDED(device->GetId(&current))) lstrcpynW(id,current,512);
        device->Release();
        CoTaskMemFree(current);
    }
}
void refresh(HWND w) {
    wchar_t calls[512];
    defaultId(eMultimedia,activeId);
    defaultId(eCommunications,calls);
    bool any=false,retry=false;
    for (auto p=outputs;p;p=p->next) {
        readLevel(*p);
        p->calls=!_wcsicmp(calls,p->id);
        bool active=!_wcsicmp(activeId,p->id);
        if (Bridge::hidden || !(options.mode==Multiple?p->visible:active)) hide(*p);
        else if (show(*p,active)) any=true;
        else retry=true;
    }
    if (any || Bridge::hidden) hide(fallback);
    else if (!show(fallback,false)) retry=true;
    Bridge::changed();
    if (retry) SetTimer(w,1,3000,nullptr);
}

void description(IMMDevice* device,Output& o,bool fresh) {
    IPropertyStore* properties=nullptr;
    if (FAILED(device->OpenPropertyStore(STGM_READ,&properties))) return;
    PROPVARIANT value{};
    if (SUCCEEDED(properties->GetValue(friendlyName,&value)) && value.vt==VT_LPWSTR && value.pwszVal)
        StringCchCopyW(o.label,ARRAYSIZE(o.label),value.pwszVal);
    PropVariantClear(&value);
    if (fresh && SUCCEEDED(properties->GetValue(PKEY_AudioEndpoint_FormFactor,&value)) && value.vt==VT_UI4) {
        if (value.ulVal==Headphones || value.ulVal==Headset) o.style=0;
        if (value.ulVal==DigitalAudioDisplayDevice) o.style=10;
    }
    PropVariantClear(&value);
    properties->Release();
}

// Keep tray identifiers stable when Windows changes the device enumeration order.
UINT trayId(LPCWSTR id) {
    UINT hash=2166136261u;
    while (*id) hash=(hash^*id++)*16777619u;
    UINT number=1+hash%60000;
    while (find(number)) number=1+number%60000;
    return number;
}

void scan(HWND w) {
    IMMDeviceCollection* list=nullptr;
    UINT count=0;
    if (!devices || FAILED(devices->EnumAudioEndpoints(eRender,DEVICE_STATE_ACTIVE,&list)) ||
        FAILED(list->GetCount(&count))) {
        if (list) list->Release();
        SetTimer(w,1,3000,nullptr);
        return;
    }
    for (auto p=outputs;p;p=p->next) { p->wasConnected=p->connected; p->connected=false; }
    for (UINT i=0;i<count;i++) {
        IMMDevice* device=nullptr;
        if (FAILED(list->Item(i,&device))) continue;
        LPWSTR id=nullptr;
        if (FAILED(device->GetId(&id))) { device->Release(); continue; }
        auto p=outputs;
        while (p && _wcsicmp(p->id,id)) p=p->next;
        bool fresh=!p;
        if (fresh) {
            p=(Output*)HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(Output));
            if (!p) { CoTaskMemFree(id); device->Release(); continue; }
            p->id=id;
            p->profile=loadProfile(id);
            p->next=outputs;
            outputs=p;
            p->style=1;
            p->visible=true;
            setup(*p,w,trayId(id));
            StringCchCopyW(p->label,ARRAYSIZE(p->label),id);
        } else CoTaskMemFree(id);
        p->connected=true;
        description(device,*p,fresh);
        attach(device,*p);
        device->Release();
        if (fresh) {
            DWORD saved=0,size=sizeof(saved);
            if (RegGetValueW(HKEY_CURRENT_USER,settings,p->id,RRF_RT_REG_DWORD,nullptr,&saved,&size)==ERROR_SUCCESS &&
                (saved&~visibleFlag)<Artwork::count) {
                p->style=saved&~visibleFlag;
                p->visible=(saved&visibleFlag)!=0;
            }
        }
    }
    list->Release();
    if (w && initialized) {
        auto old=byId(stableId);
        auto target=automaticTarget(old);
        if (target) {
            bool restoring=target->wasConnected;
            wchar_t prior[512];
            lstrcpynW(prior,target->previous,512);
            if (activate(w,*target,false,old && old->connected?old:nullptr) && restoring)
                lstrcpynW(target->previous,prior,512);
        } else {
            wchar_t now[512];
            defaultId(eMultimedia,now);
            if (_wcsicmp(now,stableId)) {
                if (auto manual=byId(now)) *manual->previous=0;
                lstrcpynW(stableId,now,512);
            }
        }
    } else if (w) {
        defaultId(eMultimedia,stableId);
        initialized=true;
    }
    // Disconnected endpoints are reloaded from the per-user settings on return.
    for (auto link=&outputs;*link;) {
        auto p=*link;
        if (p->connected) { link=&p->next; continue; }
        hide(*p);
        detach(*p);
        *link=p->next;
        CoTaskMemFree(p->id);
        HeapFree(GetProcessHeap(),0,p);
    }
}
void save(HWND w,Output& o,unsigned style,bool visible) {
    DWORD value=style|(visible?visibleFlag:0);
    if (RegSetKeyValueW(HKEY_CURRENT_USER,settings,o.id,REG_DWORD,&value,sizeof(value))!=ERROR_SUCCESS) {
        MessageBoxW(w,L"Could not save this device setting.",L"TrayAudio",MB_ICONWARNING);
        return;
    }
    o.style=style;
    o.visible=visible;
}
constexpr UINT firstSwitch=60101,firstProfile=120102;
void addOutputs(HMENU menu,UINT base) {
    for (auto p=outputs;p;p=p->next) {
        wchar_t label[512]{};
        int n=0;
        for (auto c=p->name();*c;c++) {
            if (*c==L'&') label[n++]=*c;
            label[n++]=*c;
        }
        bool checked=base==firstOutput?p->visible:base==firstProfile?p->profile.favorite:!_wcsicmp(activeId,p->id);
        AppendMenuW(menu,checked?MF_CHECKED:0,base+p->icon.uID,label);
    }
    if (!outputs) AppendMenuW(menu,MF_GRAYED,0,L"No playback devices connected");
}
void menu(HWND w,Output& selected,bool switchOnly=false) {
    if (menuOpen) return;
    menuOpen=true;
    Wheel::stop();
    POINT pt;
    GetCursorPos(&pt);
    HMENU m=CreatePopupMenu();
    Artwork::Picker picker;
    TrayStartup startup(L"TrayAudio");
    if (switchOnly) addOutputs(m,firstSwitch);
    else {
        if (selected.id) {
            AppendMenuW(m,MF_GRAYED,0,selected.name());
            AppendMenuW(m,0,30,L"Device profile and name...");
            AppendMenuW(m,MF_POPUP,(UINT_PTR)picker.create(selected.style,firstStyle),L"Device icon");
            AppendMenuW(m,selected.muted?MF_CHECKED:0,31,L"Mute\tMiddle click");
            AppendMenuW(m,selected.calls?MF_CHECKED:0,32,L"Use for communications\tShift + click");
            AppendMenuW(m,0,33,L"Test sound\tCtrl + click");
            AppendMenuW(m,MF_SEPARATOR,0,nullptr);
        }
        auto submenu=[&](LPCWSTR title,UINT base) {
            auto sub=CreatePopupMenu();
            addOutputs(sub,base);
            AppendMenuW(m,MF_POPUP,(UINT_PTR)sub,title);
        };
        submenu(L"Switch output",firstSwitch);
        submenu(L"Profiles and favorites",firstProfile);
        HMENU mode=CreatePopupMenu();
        AppendMenuW(mode,0,40,L"Multiple icons");
        AppendMenuW(mode,0,41,L"Single icon - choose from list");
        AppendMenuW(mode,0,42,L"Quick switch - cycle favorites");
        CheckMenuRadioItem(mode,40,42,40+options.mode,MF_BYCOMMAND);
        AppendMenuW(m,MF_POPUP,(UINT_PTR)mode,L"Tray mode");
        if (options.mode==Multiple) submenu(L"Show devices in tray",firstOutput);
        AppendMenuW(m,options.wheel?MF_CHECKED:0,43,L"Adjust volume with the mouse wheel");
        AppendMenuW(m,options.restore?MF_CHECKED:0,44,L"Restore previous output on disconnect");
        AppendMenuW(m,MF_SEPARATOR,0,nullptr);
        startup.append(m,2);
        AppendMenuW(m,MF_SEPARATOR,0,nullptr);
        AppendMenuW(m,0,1,L"Exit");
    }
    SetForegroundWindow(w);
    UINT choice=TrackPopupMenu(m,TPM_RETURNCMD|TPM_RIGHTBUTTON,pt.x,pt.y,0,w,nullptr);
    DestroyMenu(m);
    if (choice==2) startup.toggle(w);
    else if (choice==30 || choice>=firstProfile) {
        auto p=choice==30?&selected:find(choice-firstProfile);
        if (p && DialogBoxParamW(GetModuleHandleW(nullptr),MAKEINTRESOURCEW(200),w,editProfile,(LPARAM)p)==-1)
            warn(w,L"Could not open the profile editor.");
    } else if (choice>=firstSwitch) {
        if (auto p=find(choice-firstSwitch)) activate(w,*p);
    } else if (choice>=firstOutput) {
        if (auto p=find(choice-firstOutput)) save(w,*p,p->style,!p->visible);
    } else if (choice>=40 && choice<=44) {
        auto next=options;
        if (choice==43) next.wheel=!next.wheel;
        else if (choice==44) next.restore=!next.restore;
        else next.mode=choice-40;
        if (writeSetting(w,L"Options1",next)) options=next;
    } else if (choice==31) {
        if (!adjust(selected,0)) warn(w,L"Could not toggle mute.");
    } else if (choice==32) activate(w,selected,true);
    else if (choice==33) Tone::start(w,selected.id);
    else if (selected.id && choice>=firstStyle && choice<firstStyle+Artwork::count)
        save(w,selected,choice-firstStyle,selected.visible);
    menuOpen=false;
    refresh(w);
    PostMessageW(w,choice==1?WM_CLOSE:WM_NULL,0,0);
}

void connectAudio(HWND w) {
    if (!devices) {
        if (FAILED(CoCreateInstance(__uuidof(MMDeviceEnumerator),nullptr,CLSCTX_ALL,
                                    IID_PPV_ARGS(&devices))) ||
            FAILED(devices->RegisterEndpointNotificationCallback(listener))) {
            if (devices) devices->Release();
            devices=nullptr;
            SetTimer(w,1,3000,nullptr);
        }
    }
}

LRESULT CALLBACK proc(HWND w, UINT msg, WPARAM wp, LPARAM lp) {
    LRESULT response;
    if(msg==WM_APP+73){
        auto selected=find(UINT(wp));
        if(!menuOpen) menu(w,selected?*selected:fallback);
        return 0;
    }
    if(msg==WM_COPYDATA && wp && (HWND)wp==Bridge::host()){
        auto data=(const COPYDATASTRUCT*)lp;
        if(data && data->dwData==Bridge::version+2 && data->cbData==sizeof(TrayActions::Request) && data->lpData){
            auto& req=*(const TrayActions::Request*)data->lpData;
            if(req.command!=TrayActions::Output || req.endpoint[511]) return 0;
            for(auto p=outputs;p;p=p->next) if(!_wcsicmp(req.endpoint,p->id))
                return PostMessageW(w,WM_APP+73,p->icon.uID,0)?Bridge::version:0;
        }
    }
    if(Bridge::handle(w,msg,wp,lp,1,
        [&]{refresh(w);},
        [&]{PostMessageW(w,WM_APP+73,0,0);},
        [&](const TrayActions::Request& req){
            for(auto p=outputs;p;p=p->next) if(!_wcsicmp(p->id,req.endpoint)){
            bool active=!_wcsicmp(activeId,p->id);
            wchar_t tip[128];
            auto icon=describe(*p,active,tip);
            return Bridge::respond((HWND)wp,icon,tip);
        }
        return false;
        },[](int){return false;},response)) return response;
    if(msg==WM_COPYDATA){
        auto req=TrayActions::parse(lp,TrayActions::Output,TrayActions::Output);
        if(!req) return 0;
        using namespace TrayActions;
        for(auto p=outputs;p;p=p->next) if(p->connected && !_wcsicmp(p->id,req->endpoint)){
            if(req->probe) return tag;
            return !menuOpen && activate(w,*p)?tag:0;
        }
        return 0;
    }
    if (msg==taskbar && listener) {
        for (auto p=outputs;p;p=p->next) p->installed=false;
        fallback.installed=false;
        refresh(w);
        return 0;
    }
    switch (msg) {
    case WM_CREATE: {
        // One hidden window per process. Keep the callback alive through COM shutdown.
        static Listener client(w);
        listener=&client;
        setup(fallback,w,0);
        fallback.style=1;
        StringCchCopyW(fallback.label,256,L"TrayAudio • Select playback devices");
        levels.window=w;
        Options saved{};
        if (readSetting(L"Options1",saved) && saved.mode<=Quick) options=saved;
        connectAudio(w);
        scan(w);
        refresh(w);
        return 0;
    }
    case rescan:
        SetTimer(w,1,250,nullptr);
        return 0;
    case WM_TIMER:
        if (wp==2) { Wheel::hover(find(Wheel::icon)); return 0; }
        if (wp==3) { KillTimer(w,3); volumePending=false; refresh(w); return 0; }
        if (menuOpen) return 0;
        KillTimer(w,1);
        connectAudio(w);
        scan(w);
        refresh(w);
        return 0;
    case changed:
        refresh(w);
        // Wait for corresponding connection notifications before committing history.
        SetTimer(w,1,350,nullptr);
        return 0;
    case levelChanged:
        if (!volumePending) volumePending=SetTimer(w,3,40,nullptr)!=0;
        return 0;
    case Tone::failed:
        warn(w,L"Could not play the test tone on this output.");
        return 0;
    case scroll: {
        auto p=find(UINT(wp));
        if (!p || !p->installed || menuOpen || !options.wheel || wp!=Wheel::icon) return 0;
        Wheel::rest+=int(lp);
        int steps=Wheel::rest/WHEEL_DELTA;
        Wheel::rest%=WHEEL_DELTA;
        if (steps && !adjust(*p,steps)) warn(w,L"Could not change volume.");
        return 0;
    }
    case tray: {
        auto p=find(UINT(wp));
        if (!p || !p->installed || menuOpen) return 0;
        if (lp==WM_MOUSEMOVE) Wheel::hover(p);
        else if (lp==WM_RBUTTONUP || (!p->id && lp==WM_LBUTTONUP)) menu(w,*p);
        else if (p->id && lp==WM_MBUTTONUP) {
            if (!adjust(*p,0)) warn(w,L"Could not toggle mute.");
        } else if (p->id && lp==WM_LBUTTONUP) {
            if (GetAsyncKeyState(VK_CONTROL)<0) Tone::start(w,p->id);
            else if (GetAsyncKeyState(VK_SHIFT)<0) activate(w,*p,true);
            else if (options.mode==Multiple) activate(w,*p);
            else if (auto next=options.mode==Quick?nextFavorite(p):nullptr) activate(w,*next);
            else menu(w,*p,true);
        }
        return 0;
    }
    case WM_CLOSE:
        if (menuOpen) { EndMenu(); return 0; }
        break;
    case WM_DESTROY:
        Wheel::stop();
        if (devices) {
            devices->UnregisterEndpointNotificationCallback(listener);
            devices->Release();
        }
        listener=nullptr;
        hide(fallback);
        while (outputs) {
            auto p=outputs;
            outputs=p->next;
            hide(*p);
            detach(*p);
            CoTaskMemFree(p->id);
            HeapFree(GetProcessHeap(),0,p);
        }
        Artwork::clear();
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(w,msg,wp,lp);
}
}

int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,LPWSTR,int) {
    HANDLE mutex=CreateMutexW(nullptr,FALSE,L"Local\\TrayTools.TrayAudio");
    if (!mutex || GetLastError()==ERROR_ALREADY_EXISTS) return 0;
    if (FAILED(CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED))) return 1;
    WNDCLASSW cls{};
    cls.hInstance=instance;
    cls.lpfnWndProc=proc;
    cls.lpszClassName=L"TrayAudioNative";
    if (!RegisterClassW(&cls) || !CreateWindowW(cls.lpszClassName,L"TrayAudio",0,
            0,0,0,0,nullptr,nullptr,instance,nullptr)) return 1;
    MSG msg;
    while (GetMessageW(&msg,nullptr,0,0)>0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    CoUninitialize();
    CloseHandle(mutex);
    return 0;
}
