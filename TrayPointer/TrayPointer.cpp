#define WINVER 0x0A00
#define _WIN32_WINNT 0x0A00
#define NOMINMAX
#include "Gesture.h"
#include "Overlay.h"
#include "../TrayCommon.h"
#include "../TrayStartup.h"

#include "../TrayBridge.h"
namespace {
constexpr wchar_t name[]=L"TrayPointer";
constexpr wchar_t key[]=L"Software\\TrayTools\\TrayPointer";
constexpr DWORD colors[]={0x56ffcf,0xffd24d,0xff526c,0x55bdff};
constexpr int durations[]={1000,1500,3000};
constexpr int rings[]={72,96,128};
// Keep the original registry values 0, 1 and 2 for Small, Medium and Large.
struct Preset { int halo, dot; };
constexpr Preset sizes[]={{36,8},{52,12},{72,16},{24,5},{30,6},{44,10},{60,14},{88,20},{104,24}};
constexpr int sizeOrder[]={3,4,0,5,1,6,2,7,8};
constexpr int menuBase=100, menuStride=10, toggleId=9; // Tray::menu reserves 99 for Exit.
constexpr int sizeCount=sizeof(sizes)/sizeof(*sizes);
static_assert(sizeCount<=toggleId);
constexpr int opacities[]={100,175,245};
enum Option { Highlight,Style,Clicks,Shake,Grow,Sensitivity,Duration,RingColor,RingSize,
              Shortcut,Color,Size,Opacity,Count };
struct Setting { LPCWSTR label; int value, maximum; };
Setting settings[Count]={
    {L"Highlight pointer",0,1},{L"Pointer style",0,2},{L"Show mouse clicks",0,1},
    {L"Shake to find cursor",0,1},{L"Grow cursor while shaking",0,1},
    {L"Shake sensitivity",1,2},{L"Locator duration",1,2},{L"Ring color",0,3},
    {L"Ring size",1,2},{L"Find cursor shortcut",0,1},
    {L"Color",1,3},{L"Size",1,sizeCount-1},{L"Opacity",1,2}
};
int get(Option opt) { return settings[opt].value; }
constexpr Shape styles[]={Halo,Laser,Circle};
Shape pointerShape() { return styles[get(Style)]; }
int pointerDiameter(int i) { return pointerShape()==Laser?sizes[i].dot:sizes[i].halo; }
int duration() { return durations[get(Duration)]; }
void warning(LPCWSTR message) { MessageBoxW(Tray::hwnd,message,name,MB_ICONWARNING); }
bool hotkey() {
    if (RegisterHotKey(Tray::hwnd,1,MOD_CONTROL|MOD_ALT|MOD_NOREPEAT,'P')) return true;
    warning(L"Ctrl+Alt+P is unavailable. Another application may already use it. The shortcut is inactive.");
    return false;
}
void load() {
    for (auto& s:settings) {
        DWORD v=0,n=sizeof(v);
        if (!RegGetValueW(HKEY_CURRENT_USER,key,s.label,RRF_RT_REG_DWORD,nullptr,&v,&n)
            && v<=DWORD(s.maximum)) s.value=int(v);
    }
    if (get(Shortcut) && !hotkey()) settings[Shortcut].value=0;
}

Gesture gesture;
Overlay pointer;
struct Mark { Overlay layer; ULONGLONG until; };
Mark marks[6]{};
unsigned nextMark;
ULONGLONG scheduled;
bool listening,queued,havePoint;
BOOL animations=TRUE;
POINT previous;
HWINEVENTHOOK events;
constexpr UINT refresh=WM_APP+2;
constexpr UINT_PTR timer=1;

void requestFrame() {
    if (!queued) queued=PostMessageW(Tray::hwnd,refresh,0,0);
}
void CALLBACK cursorEvent(HWINEVENTHOOK,DWORD event,HWND,LONG object,LONG,DWORD,DWORD) {
    if (object!=OBJID_CURSOR || !listening) return;
    if (event==EVENT_OBJECT_HIDE) {
        havePoint=false;
        if (!gesture.manual) gesture.cancel();
    }
    requestFrame();
}

void subscribe() {
    bool need=get(Shake)||get(Highlight)||get(Clicks)||gesture.end;
    if (need!=listening) {
        RAWINPUTDEVICE mouse{1,2,DWORD(need?RIDEV_INPUTSINK:RIDEV_REMOVE),need?Tray::hwnd:nullptr};
        if (!RegisterRawInputDevices(&mouse,1,sizeof(mouse))) {
            if (need) warning(L"Mouse input is unavailable. Toggle the effect to retry.");
            return;
        }
        listening=need;
        havePoint=need && GetCursorPos(&previous);
    }
    bool track=get(Shake)||get(Highlight)||gesture.end;
    if (track && !events)
        events=SetWinEventHook(EVENT_OBJECT_SHOW,EVENT_OBJECT_HIDE,nullptr,cursorEvent,0,0,WINEVENT_OUTOFCONTEXT);
    if (!track && events) {
        UnhookWinEvent(events);
        events=nullptr;
    }
}

bool cursorInfo(CURSORINFO& ci) {
    ci.cbSize=sizeof(ci);
    return GetCursorInfo(&ci) && ci.flags==CURSOR_SHOWING;
}
void draw() {
    ULONGLONG now=GetTickCount64(),due=0;
    gesture.expire(now);
    subscribe();
    CURSORINFO ci{};
    if ((gesture.end || get(Highlight)) && cursorInfo(ci)) {
        POINT p=ci.ptScreenPos;
        int dpi=dpiAt(p);
        if (gesture.end) {
            auto left=gesture.end-now;
            int alpha=animations && left<200 ? int(left*255/200) : 255;
            int steps=animations && get(Grow)?gesture.steps:0;
            pointer.show(p,{Ring,rings[get(RingSize)],dpi,colors[get(RingColor)],255,
                        steps?ci.hCursor:nullptr,steps},alpha);
        } else {
            pointer.show(p,{pointerShape(),pointerDiameter(get(Size)),dpi,
                         colors[get(Color)],opacities[get(Opacity)],nullptr,0});
        }
    } else {
        pointer.hide();
        if (!gesture.manual && gesture.end) gesture.cancel();
    }
    if (gesture.end) {
        due=gesture.end;
        if (animations) due=due-now>200 ? due-200 : std::min(due,now+16);
    }
    for (auto& mark:marks) if (mark.until) {
        if (now>=mark.until || !get(Clicks)) {
            mark.layer.hide();
            mark.until=0;
        } else if (!due || mark.until<due) due=mark.until;
    }
    if (due!=scheduled) {
        if (scheduled) KillTimer(Tray::hwnd,timer);
        scheduled=due && SetTimer(Tray::hwnd,timer,UINT(due-now),nullptr) ? due : 0;
    }
    if (!get(Highlight) && !gesture.end && pointer.window) pointer.release();
}
bool held() {
    for (int vk:{VK_LBUTTON,VK_RBUTTON,VK_MBUTTON,VK_XBUTTON1,VK_XBUTTON2})
        if (GetAsyncKeyState(vk)&0x8000) return true;
    return false;
}
void input(HRAWINPUT handle) {
    RAWINPUT raw{};
    UINT n=sizeof(raw);
    if (!listening || GetRawInputData(handle,RID_INPUT,&raw,&n,sizeof(RAWINPUTHEADER))==UINT(-1)
        || raw.header.dwType!=RIM_TYPEMOUSE) return;
    USHORT flags=raw.data.mouse.usButtonFlags;
    bool left=flags&RI_MOUSE_LEFT_BUTTON_DOWN, right=flags&RI_MOUSE_RIGHT_BUTTON_DOWN;
    if (!get(Shake) && !get(Highlight) && !gesture.end && !(left||right)) return;
    CURSORINFO ci{};
    bool visible=cursorInfo(ci);
    POINT p=ci.ptScreenPos;
    ULONGLONG now=GetTickCount64();
    if (visible && get(Clicks) && (left||right)) {
        auto& m=marks[nextMark++%6];
        m.layer.show(p,{left?LeftClick:RightClick,48,dpiAt(p),left?colors[3]:colors[2],255,nullptr,0});
        m.until=now+380;
        requestFrame();
    }
    bool wasActive=gesture.end;
    if (get(Shake) && !gesture.manual) {
        if (!visible || (flags&0x3ff) || held()) {
            if (gesture.end) gesture.cancel();
            else { auto ready=gesture.cooldown; gesture.cancel(); gesture.cooldown=ready; }
        } else if (havePoint && (p.x!=previous.x || p.y!=previous.y)) {
            double unit=96.0/dpiAt(p);
            gesture.move((p.x-previous.x)*unit,(p.y-previous.y)*unit,now,get(Sensitivity),duration(),get(Grow));
        }
    }
    previous=p;
    havePoint=visible;
    if (get(Highlight) || wasActive || gesture.end) requestFrame();
}

HICON icon;
void updateIcon() {
    auto old=icon;
    icon=Tray::draw([](int x,int y)->DWORD {
        int d=(2*x-15)*(2*x-15)+(2*y-15)*(2*y-15);
        if (d>250 || (d<85 && d>20)) return 0;
        if (d>195 || (d<120 && d>20)) return 0x172533;
        return get(Highlight)?colors[get(Color)]:0xe5f7ff;
    });
    wchar_t tip[128];
    StringCchPrintfW(tip,128,L"TrayPointer | Click to %ls %ls%ls%ls%ls",
        get(Highlight)?L"hide":L"show",pointerShape()==Circle?L"circle":pointerShape()==Laser?L"laser":L"halo",
        get(Shake)?(get(Grow)?L" | Shake + grow":L" | Shake"):L"",
        get(Clicks)?L" | Clicks":L"",get(Shortcut)?L" | Ctrl+Alt+P":L"");
    Tray::show(icon,tip);
    if (old) DestroyIcon(old);
}

void change(Option opt,int value) {
    Setting& s=settings[opt];
    if (s.value==value) return;
    if (opt==Shortcut) {
        if (value && !hotkey()) return;
        if (!value) UnregisterHotKey(Tray::hwnd,1);
    }
    s.value=value;
    if (opt==Shake || opt==Sensitivity) {
        if (!gesture.manual) gesture.cancel();
        havePoint=GetCursorPos(&previous);
    }
    if (opt==Grow) gesture.steps=0;
    if (opt==Clicks && !value) {
        for (auto& m:marks) { m.layer.release(); m.until=0; }
    }
    draw();
    updateIcon();
    if (RegSetKeyValueW(HKEY_CURRENT_USER,key,s.label,REG_DWORD,&value,sizeof(value)))
        warning(L"Could not save this setting. It applies only until you exit.");
}
void findNow() {
    gesture.find(GetTickCount64(),duration());
    draw();
}
void submenu(HMENU parent,HMENU child,LPCWSTR title) {
    AppendMenuW(parent,MF_POPUP,UINT_PTR(child),title);
}
int command(Option opt,int value) { return menuBase+opt*menuStride+value; }
void sizeMenu(HMENU parent) {
    HMENU sub=CreatePopupMenu();
    for (int i:sizeOrder) {
        wchar_t label[32];
        int diameter=pointerDiameter(i);
        StringCchPrintfW(label,32,L"%d DIP%ls",diameter,i==1?L" (default)":L"");
        AppendMenuW(sub,get(Size)==i?MF_CHECKED:0,command(Size,i),label);
    }
    submenu(parent,sub,settings[Size].label);
}
void toggle(HMENU menu,Option opt) {
    AppendMenuW(menu,get(opt)?MF_CHECKED:0,command(opt,toggleId),settings[opt].label);
}
void choices(HMENU menu,Option opt,std::initializer_list<LPCWSTR> labels) {
    HMENU sub=CreatePopupMenu();
    int i=0;
    for (auto label:labels) {
        AppendMenuW(sub,get(opt)==i?MF_CHECKED:0,command(opt,i),label);
        ++i;
    }
    submenu(menu,sub,settings[opt].label);
}
void menu() {
    TrayStartup startup(name);
    HMENU root=CreatePopupMenu(),appearance=CreatePopupMenu(),locator=CreatePopupMenu();
    auto palette={L"Mint",L"Gold",L"Coral",L"Sky blue"};
    AppendMenuW(root,0,1,L"Find cursor now");
    AppendMenuW(root,MF_SEPARATOR,0,nullptr);
    toggle(root,Highlight);
    choices(root,Style,{L"Halo",L"Laser dot",L"Circle"});
    toggle(root,Clicks);
    choices(appearance,Color,palette);
    sizeMenu(appearance);
    choices(appearance,Opacity,{L"Light",L"Medium",L"Strong"});
    submenu(root,appearance,L"Appearance");
    AppendMenuW(root,MF_SEPARATOR,0,nullptr);
    toggle(root,Shake);
    choices(locator,Sensitivity,{L"Low",L"Medium",L"High"});
    toggle(locator,Grow);
    choices(locator,Duration,{L"1 second",L"1.5 seconds",L"3 seconds"});
    choices(locator,RingColor,palette);
    choices(locator,RingSize,{L"72 DIP",L"96 DIP",L"128 DIP"});
    choices(locator,Shortcut,{L"Off",L"Ctrl+Alt+P"});
    submenu(root,locator,L"Locator settings");
    AppendMenuW(root,MF_SEPARATOR,0,nullptr);
    startup.append(root,2);
    int id=Tray::menu(root);
    if (id==1) findNow();
    if (id==2) startup.toggle(Tray::hwnd);
    if (id>=menuBase && id<menuBase+Count*menuStride) {
        Option opt=Option((id-menuBase)/menuStride);
        int value=(id-menuBase)%menuStride;
        if (value==toggleId) value=!get(opt);
        if (value<=settings[opt].maximum) change(opt,value);
    }
}

void resetEffects() {
    gesture.cancel();
    havePoint=false;
    for (auto& m:marks) { m.layer.release(); m.until=0; }
    pointer.release();
    draw();
}
LRESULT CALLBACK proc(HWND h,UINT msg,WPARAM w,LPARAM l) {
    LRESULT response;

    if(Bridge::handle(h,msg,w,l,9,
        [&]{Tray::show(Tray::data.hIcon,Tray::data.szTip);},
        [&]{PostMessageW(h,Tray::callback,1,WM_RBUTTONUP);},
        [&](const TrayActions::Request& req){
            bool active=(req.command==TrayActions::Laser && pointerShape()==Laser) ||
                        (req.command==TrayActions::Halo && pointerShape()==Halo);
            LPCWSTR status=pointerShape()==Circle?L"Circle enabled":pointerShape()==Laser?L"Laser enabled":L"Halo enabled";
            return Bridge::respond((HWND)w,Tray::data.hIcon,get(Highlight)?status:L"Pointer off",
                get(Highlight) && active?colors[get(Color)]:0xb0b9c9);
        },[](int){return false;},response)) return response;
    if(msg==WM_COPYDATA){
        auto req=TrayActions::parse(l,TrayActions::Halo,TrayActions::Find);
        if(!req) return 0;
        using namespace TrayActions;
        if(!req->probe){
            if(req->command==TrayActions::Find) findNow();
            else {
                int style=req->command==TrayActions::Laser;
                bool on=!get(Highlight) || get(Style)!=style;
                if(get(Style)!=style) change(Style,style);
                change(Highlight,on);
            }
        }
        return tag;
    }
    switch (msg) {
    case WM_APP:
        load();
        updateIcon();
        [[fallthrough]];
    case WM_SETTINGCHANGE:
        SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION,0,&animations,0);
        draw();
        return 0;
    case WM_INPUT:
        input(HRAWINPUT(l));
        break;
    case refresh:
        queued=false;
        draw();
        return 0;
    case WM_TIMER:
        if (w==timer) {
            KillTimer(h,timer);
            scheduled=0;
            draw();
            return 0;
        }
        break;
    case WM_DISPLAYCHANGE:
        resetEffects();
        break;
    case WM_POWERBROADCAST:
        if (w==PBT_APMSUSPEND || w==PBT_APMRESUMEAUTOMATIC) resetEffects();
        break;
    case WM_HOTKEY:
        if (w==1 && get(Shortcut)) findNow();
        return 0;
    case Tray::callback:
        if (l==WM_LBUTTONUP) change(Highlight,!get(Highlight));
        if (l==WM_RBUTTONUP) menu();
        return 0;
    case WM_DESTROY:
        KillTimer(h,timer);
        if (get(Shortcut)) UnregisterHotKey(h,1);
        if (events) UnhookWinEvent(events);
        if (listening) {
            RAWINPUTDEVICE mouse{1,2,RIDEV_REMOVE,nullptr};
            RegisterRawInputDevices(&mouse,1,sizeof(mouse));
        }
        pointer.release();
        for (auto& mark:marks) mark.layer.release();
        break;
    }
    return Tray::fallback(h,msg,w,l);
}
}

int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,LPWSTR,int) {
    SetProcessDpiAwareness(PROCESS_PER_MONITOR_DPI_AWARE);
    HRESULT com=CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED);
    int result=Tray::run(instance,name,proc);
    if (icon) DestroyIcon(icon);
    if (SUCCEEDED(com)) CoUninitialize();
    return result;
}
