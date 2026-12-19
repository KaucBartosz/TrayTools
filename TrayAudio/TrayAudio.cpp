#define _UNICODE
#include <windows.h>
#include <shellapi.h>
#include <initguid.h>
#include <mmdeviceapi.h>
#include <strsafe.h>
#include "../TrayStartup.h"
#include "Icons.h"
#include <propsys.h>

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
bool selectOutput(LPCWSTR id) {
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
    bool ok = SUCCEEDED(policy->SetDefaultEndpoint(id, eConsole)) &&
              SUCCEEDED(policy->SetDefaultEndpoint(id, eMultimedia));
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
        if (f == eRender && r == eMultimedia) PostMessageW(window,changed,0,0);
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

struct Output {
    Output* next;
    LPWSTR id;
    wchar_t label[256];
    NOTIFYICONDATAW icon;
    unsigned style;
    bool connected,visible,installed;
};
Output* outputs=nullptr;
Output fallback{};

bool menuOpen=false;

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
bool show(Output& o,bool active) {
    auto h=Artwork::get(o.style,active);
    wchar_t tip[128];
    StringCchPrintfW(tip,128,L"%ls%.115ls",active?L"Active • ":L"",o.label);
    if (o.installed && o.icon.hIcon==h && !wcscmp(tip,o.icon.szTip)) return true;
    o.icon.hIcon=h;
    StringCchCopyW(o.icon.szTip,128,tip);
    o.installed=Shell_NotifyIconW(o.installed?NIM_MODIFY:NIM_ADD,&o.icon) ||
                Shell_NotifyIconW(o.installed?NIM_ADD:NIM_MODIFY,&o.icon);
    return o.installed;
}

wchar_t activeId[512]{};
void refresh(HWND w) {
    IMMDevice* device=nullptr;
    LPWSTR current=nullptr;
    if (devices && SUCCEEDED(devices->GetDefaultAudioEndpoint(eRender,eMultimedia,&device))) {
        device->GetId(&current);
        device->Release();
    }
    lstrcpynW(activeId,current?current:L"",512);
    Bridge::changed();
    if(Bridge::hidden){
        for(auto p=outputs;p;p=p->next) hide(*p);
        hide(fallback);CoTaskMemFree(current);return;
    }
    bool any=false,retry=false;
    for (auto p=outputs;p;p=p->next) {
        if (!p->connected || !p->visible) hide(*p);
        else if (show(*p,current && !_wcsicmp(current,p->id))) any=true;
        else retry=true;
    }
    if (any) hide(fallback);
    else if (!show(fallback,false)) retry=true;
    CoTaskMemFree(current);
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
    for (auto p=outputs;p;p=p->next) p->connected=false;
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
            p->next=outputs;
            outputs=p;
            p->style=1;
            p->visible=true;
            setup(*p,w,trayId(id));
            StringCchCopyW(p->label,ARRAYSIZE(p->label),id);
        } else CoTaskMemFree(id);
        p->connected=true;
        description(device,*p,fresh);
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
    // Disconnected endpoints are reloaded from the per-user settings on return.
    for (auto link=&outputs;*link;) {
        auto p=*link;
        if (p->connected) { link=&p->next; continue; }
        hide(*p);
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
void menu(HWND w,Output& selected) {
    if (menuOpen) return;
    menuOpen=true;
    POINT pt;
    GetCursorPos(&pt);
    HMENU m=CreatePopupMenu(),sub=CreatePopupMenu();
    Artwork::Picker picker;
    if (selected.id) {
        AppendMenuW(m,MF_GRAYED,0,selected.label);
        AppendMenuW(m,MF_POPUP,(UINT_PTR)picker.create(selected.style,firstStyle),L"Device icon");
    }
    for (auto p=outputs;p;p=p->next) {
        wchar_t label[512]{};
        int n=0;
        for (auto c:p->label) {
            if (!c) break;
            if (c==L'&') label[n++]=c;
            label[n++]=c;
        }
        AppendMenuW(sub,p->visible?MF_CHECKED:0,firstOutput+p->icon.uID,label);
    }
    if (!outputs) AppendMenuW(sub,MF_GRAYED,0,L"No playback devices connected");
    AppendMenuW(m,MF_POPUP,(UINT_PTR)sub,L"Show devices in tray");
    AppendMenuW(m,MF_SEPARATOR,0,nullptr);
    TrayStartup startup(L"TrayAudio");
    startup.append(m,2);
    AppendMenuW(m,MF_SEPARATOR,0,nullptr);
    AppendMenuW(m,0,1,L"Exit");
    SetForegroundWindow(w);
    UINT choice=TrackPopupMenu(m,TPM_RETURNCMD|TPM_RIGHTBUTTON,pt.x,pt.y,0,w,nullptr);
    DestroyMenu(m);
    if (choice==2) startup.toggle(w);
    if (choice>=firstOutput) {
        auto p=find(choice-firstOutput);
        if (p && p->id) save(w,*p,p->style,!p->visible);
    } else if (selected.id && choice>=firstStyle && choice<firstStyle+Artwork::count)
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
            wchar_t tip[128];StringCchPrintfW(tip,128,L"%ls • %.100ls",active?L"Active":L"Available",p->label);
            return Bridge::respond((HWND)wp,Artwork::get(p->style,active),tip);
        }
        return false;
        },[](int){return false;},response)) return response;
    if(msg==WM_COPYDATA){
        auto req=TrayActions::parse(lp,TrayActions::Output,TrayActions::Output);
        if(!req) return 0;
        using namespace TrayActions;
        for(auto p=outputs;p;p=p->next) if(p->connected && !_wcsicmp(p->id,req->endpoint)){
            if(req->probe) return tag;
            return selectOutput(p->id)?tag:0;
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
        connectAudio(w);
        scan(w);
        refresh(w);
        return 0;
    }
    case rescan:
        SetTimer(w,1,250,nullptr);
        return 0;
    case WM_TIMER:
        if (menuOpen) return 0;
        KillTimer(w,1);
        connectAudio(w);
        scan(w);
        refresh(w);
        return 0;
    case changed:
        refresh(w);
        return 0;
    case tray: {
        auto p=find((UINT)wp);
        if (!p || !p->installed || menuOpen) return 0;
        if (lp==WM_RBUTTONUP || (!p->id && lp==WM_LBUTTONUP)) menu(w,*p);
        else if (lp==WM_LBUTTONUP) {
            if (!selectOutput(p->id)) {
                auto notice=p->icon;
                notice.uFlags=NIF_INFO;
                notice.dwInfoFlags=NIIF_WARNING;
                wcscpy_s(notice.szInfoTitle,L"Could not switch audio output");
                StringCchPrintfW(notice.szInfo,ARRAYSIZE(notice.szInfo),L"Check the connection to %.220ls.",p->label);
                Shell_NotifyIconW(NIM_MODIFY,&notice);
            }
            refresh(w);
        }
        return 0;
    }
    case WM_DESTROY:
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
    // The tray thread has no text input controls.
    ImmDisableIME(0);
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
