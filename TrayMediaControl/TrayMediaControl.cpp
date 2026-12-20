#include "../TrayCommon.h"
#include "../TrayStartup.h"
#include <roapi.h>
#include <winstring.h>

// Minimal x64 Windows.Media.Control ABI from the Windows SDK for MinGW.
using Token=INT64;
struct Playback : IInspectable {
    virtual HRESULT get_Controls(void**)=0;
    virtual HRESULT get_PlaybackStatus(int*)=0;
};
struct Session : IInspectable {
    virtual HRESULT get_SourceAppUserModelId(HSTRING*)=0;
    virtual HRESULT TryGetMediaPropertiesAsync(void**)=0;
    virtual HRESULT GetTimelineProperties(void**)=0;
    virtual HRESULT GetPlaybackInfo(Playback**)=0;
    virtual HRESULT TryPlayAsync(void**)=0;
    virtual HRESULT TryPauseAsync(void**)=0;
    virtual HRESULT TryStopAsync(void**)=0;
    virtual HRESULT TryRecordAsync(void**)=0;
    virtual HRESULT TryFastForwardAsync(void**)=0;
    virtual HRESULT TryRewindAsync(void**)=0;
    virtual HRESULT TrySkipNextAsync(void**)=0;
    virtual HRESULT TrySkipPreviousAsync(void**)=0;
    virtual HRESULT TryChangeChannelUpAsync(void**)=0;
    virtual HRESULT TryChangeChannelDownAsync(void**)=0;
    virtual HRESULT TryTogglePlayPauseAsync(IUnknown**)=0;
    virtual HRESULT TryChangeAutoRepeatModeAsync(int,void**)=0;
    virtual HRESULT TryChangePlaybackRateAsync(double,void**)=0;
    virtual HRESULT TryChangeShuffleActiveAsync(bool,void**)=0;
    virtual HRESULT TryChangePlaybackPositionAsync(INT64,void**)=0;
    virtual HRESULT add_TimelinePropertiesChanged(IUnknown*,Token*)=0;
    virtual HRESULT remove_TimelinePropertiesChanged(Token)=0;
    virtual HRESULT add_PlaybackInfoChanged(IUnknown*,Token*)=0;
    virtual HRESULT remove_PlaybackInfoChanged(Token)=0;
};
struct Manager : IInspectable {
    virtual HRESULT GetCurrentSession(Session**)=0;
    virtual HRESULT GetSessions(void**)=0;
    virtual HRESULT add_CurrentSessionChanged(IUnknown*,Token*)=0;
    virtual HRESULT remove_CurrentSessionChanged(Token)=0;
};
struct Request : IInspectable {
    virtual HRESULT put_Completed(IUnknown*)=0;
    virtual HRESULT get_Completed(IUnknown**)=0;
    virtual HRESULT GetResults(Manager**)=0;
};
struct Factory : IInspectable { virtual HRESULT RequestAsync(Request**)=0; };

constexpr UINT ready=WM_APP+2,changed=WM_APP+3,playback=WM_APP+4;
constexpr GUID agile={0x94ea2b94,0xe9cc,0x49e0,{0xc0,0xff,0xee,0x64,0xca,0x8f,0x5b,0x90}};
// Process-lifetime delegates. Only the window thread accesses the session.
template<class T> struct Handler : IUnknown {
    GUID iid{};
    UINT message;
    Handler(LPCWSTR id,UINT msg):message(msg) { CLSIDFromString(id,&iid); }
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID id,void** out) override {
        if (!out) return E_POINTER;
        *out=nullptr;
        if (id!=IID_IUnknown && id!=iid && id!=agile) return E_NOINTERFACE;
        *out=this; AddRef(); return S_OK;
    }
    ULONG STDMETHODCALLTYPE AddRef() override { return 2; }
    ULONG STDMETHODCALLTYPE Release() override { return 1; }
    virtual HRESULT STDMETHODCALLTYPE Invoke(void*,T) {
        PostMessageW(Tray::hwnd,message,0,0);
        return S_OK;
    }
};
Handler<int> done(L"{10f0074e-923d-5510-8f4a-dde37754ca0e}",ready);
Handler<void*> selection(L"{228bd0ed-1fa2-5e9b-a6ec-42566173103b}",changed);
Handler<void*> statusChange(L"{2bdf1426-d41f-5896-897f-efc0b0fa7392}",playback);
Manager* manager;
Session* session;
Request* request;
Token token,managerToken;
bool watching;
#include "Volume.h"
#include "AppearanceDialog.h"
#include "Details.h"
constexpr UINT editAppearance=WM_APP+20;


void detach() {
    Details::cancel();
    Volume::source=Volume::Source{};
    if (!session) return;
    if (watching) session->remove_PlaybackInfoChanged(token);
    session->Release();
    session=nullptr;
    watching=false;
}
void refresh(bool select) {
    if (select && manager) {
        detach();
        if (SUCCEEDED(manager->GetCurrentSession(&session)) && session)
            watching=SUCCEEDED(session->add_PlaybackInfoChanged(&statusChange,&token));
    }
    Playback* info=nullptr;
    int status=0;
    if (session && SUCCEEDED(session->GetPlaybackInfo(&info)) && info) {
        info->get_PlaybackStatus(&status);
        info->Release();
    }
    LPCWSTR tip=!manager?L"TrayMediaControl · Media key":
        !session?L"TrayMediaControl · No active media session":
        status==4?L"TrayMediaControl · Pause":L"TrayMediaControl · Play";
    bool reset=select || !Tray::data.hIcon || Look::state!=status || Look::present!=bool(session);
    Look::state=status;
    Look::present=bool(session);
    StringCchCopyW(Look::tip,128,tip);
    if(reset) Look::rebuild();
    else if(!Look::hidden && wcscmp(tip,Tray::data.szTip)) Tray::show(Tray::data.hIcon,tip);
}
void connect() {
    constexpr wchar_t name[]=L"Windows.Media.Control.GlobalSystemMediaTransportControlsSessionManager";
    GUID id;
    CLSIDFromString(L"{2050C4EE-11A0-57DE-AED7-C97C70338245}",&id);
    HSTRING str=nullptr;
    Factory* factory=nullptr;
    WindowsCreateString(name,ARRAYSIZE(name)-1,&str);
    if (SUCCEEDED(RoGetActivationFactory(str,id,(void**)&factory))) {
        if (SUCCEEDED(factory->RequestAsync(&request)) && request)
            request->put_Completed(&done);
        factory->Release();
    }
    WindowsDeleteString(str);
    refresh(false);
}
void toggle() {
    IUnknown* op=nullptr;
    if (session && SUCCEEDED(session->TryTogglePlayPauseAsync(&op)) && op) {
        op->Release();
        return;
    }
    INPUT keys[2]{};
    for (auto& key:keys) { key.type=INPUT_KEYBOARD; key.ki.wVk=VK_MEDIA_PLAY_PAUSE; }
    keys[1].ki.dwFlags=KEYEVENTF_KEYUP;
    SendInput(2,keys,sizeof(INPUT));
}
#include "../TrayBridge.h"
LRESULT CALLBACK proc(HWND h,UINT msg,WPARAM w,LPARAM l) {
    LRESULT response;

    if(Bridge::handle(h,msg,w,l,2,
        [&]{Volume::stop();Look::rebuild();},
        [&]{PostMessageW(h,Tray::callback,1,WM_RBUTTONUP);},
        [&](const TrayActions::Request&){
            return Bridge::respond((HWND)w,Tray::data.hIcon,Tray::data.szTip);
        },[](int delta){Volume::change(delta,true);return true;},response)) return response;
    if(msg==WM_COPYDATA){
        auto req=TrayActions::parse(l,TrayActions::Play,TrayActions::Next);
        if(!req) return 0;
        using namespace TrayActions;
        if(!req->probe){
            if(req->command==Play) toggle();
            else {
                INPUT keys[2]{};
                for(auto& k:keys){ k.type=INPUT_KEYBOARD;k.ki.wVk=req->command==Next?VK_MEDIA_NEXT_TRACK:VK_MEDIA_PREV_TRACK; }
                keys[1].ki.dwFlags=KEYEVENTF_KEYUP;
                if(SendInput(2,keys,sizeof(INPUT))!=2) return 0;
            }
        }
        return tag;
    }
    if(msg==Tray::created && Look::hidden) return 0;
    switch (msg) {
    case WM_APP:
        Look::load();
        Volume::load();
        connect(); return 0;
    case editAppearance: Look::open(); return 0;
    case WM_SETTINGCHANGE: case WM_THEMECHANGED: case WM_DWMCOLORIZATIONCOLORCHANGED:
        if(Tray::data.hIcon) Look::rebuild();
        return 0;
    case ready:
        if (request) {
            if (SUCCEEDED(request->GetResults(&manager)) && manager)
                manager->add_CurrentSessionChanged(&selection,&managerToken);
            request->Release(); request=nullptr;
            refresh(true);
        }
        return 0;
    case changed: refresh(true); return 0;
    case playback: refresh(false); return 0;
    case Volume::scroll: if(!Look::hidden) Volume::change((short)w); return 0;
    case WM_ENTERMENULOOP:
        Look::inMenu=true;
        if(Look::running) SetTimer(h,Look::tick,1000/Look::cfg.options().fps,nullptr);
        break;
    case WM_EXITMENULOOP:
        Look::inMenu=false;
        if(Look::clock.timer) KillTimer(h,Look::tick);
        break;
    case WM_TIMER:
        if (w==Volume::hoverTimer) { Volume::hover(); return 0; }
        if (w==Volume::tipTimer) { KillTimer(h,w); Volume::showing=false; refresh(false); return 0; }
        if (w==Look::shuffleTimer) { Details::hover(true); return 0; }
        if (w==Details::poll) { Details::complete(); return 0; }
        if (w==Look::tick) { if(Look::running) Look::draw(true); return 0; }
        if (w==100 && Look::hidden) return 0;
        break;
    case Tray::callback:
        if (l==WM_LBUTTONUP) { toggle(); return 0; }
        if(Look::dialog) { if(l==WM_RBUTTONUP) SetForegroundWindow(Look::dialog); return 0; }
        if(l==WM_MOUSEMOVE) Details::hover();
        if (l==WM_MOUSEMOVE && Volume::enabled && !Volume::hook) Volume::hover();
        if (l==WM_RBUTTONUP) {
            auto m=CreatePopupMenu();
            AppendMenuW(m,MF_GRAYED,0,Look::tip);
            Volume::stop();
            AppendMenuW(m,0,3,L"Appearance...");
            AppendMenuW(m,Volume::enabled?MF_CHECKED:0,1,L"Adjust volume with the mouse wheel");
            HMENU steps=CreatePopupMenu();
            for (int i=1;i<=10;i++) {
                wchar_t label[16];
                StringCchPrintfW(label,16,L"%d%%",i);
                AppendMenuW(steps,i==Volume::step?MF_CHECKED:0,10+i,label);
            }
            AppendMenuW(m,MF_POPUP,(UINT_PTR)steps,L"Volume step");
            AppendMenuW(m,MF_SEPARATOR,0,nullptr);
            TrayStartup startup(L"TrayMediaControl");
            startup.append(m,2);
            int choice=Tray::menu(m);
            if (choice==1) Volume::toggleSetting();
            if (choice==2) startup.toggle(h);
            if (choice==3) Look::open();
            if (choice>=11 && choice<=20) Volume::setStep(choice-10);
        }
        return 0;
    case WM_DESTROY:
        Look::clear();
        Volume::stop();
        detach();
        if (manager) { manager->remove_CurrentSessionChanged(managerToken); manager->Release(); }
        if (request) request->Release();
        break;
    }
    return Tray::fallback(h,msg,w,l);
}
int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,PWSTR,int) {
    if(auto existing=FindWindowW(L"TrayMediaControl",nullptr)) {
        PostMessageW(existing,editAppearance,0,0);
        return 0;
    }
    HRESULT hr=RoInitialize(RO_INIT_MULTITHREADED);
    int result=Tray::run(instance,L"TrayMediaControl",proc,Look::messageLoop);
    if (SUCCEEDED(hr)) RoUninitialize();
    return result;
}
