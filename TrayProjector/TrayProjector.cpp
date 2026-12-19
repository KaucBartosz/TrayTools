#include "../TrayCommon.h"
#include "../TrayStartup.h"
#include <dbt.h>

constexpr GUID monitorClass={0xe6f07b5f,0xee97,0x4a90,{0xb0,0x76,0x33,0xf5,0x7b,0xf4,0xea,0xa7}};
constexpr auto key=L"Software\\TrayTools\\TrayProjector";
HDEVNOTIFY listener;
HICON projector;
bool extendMode,automatic,guard;
ULONGLONG nextRepair;
bool monitoring() { return automatic || guard; }
struct Target {
    LUID adapter;
    UINT32 id;
};
struct Screens {
    Target list[64]{};
    unsigned count=0;
    unsigned active=0,cloned=0;
    bool internal=false,mirrored=false;
    bool needsRepair() const { return internal && count && !mirrored; }
    bool has(Target t) const {
        for (unsigned i=0;i<count;i++)
            if (list[i].id==t.id && list[i].adapter.HighPart==t.adapter.HighPart &&
                list[i].adapter.LowPart==t.adapter.LowPart) return true;
        return false;
    }
    bool addedTo(const Screens& before) const {
        for (unsigned i=0;i<count;i++) if (!before.has(list[i])) return true;
        return false;
    }
};
Screens previous;
bool initialized;
unsigned attempts;
int retries;

bool external(DISPLAYCONFIG_VIDEO_OUTPUT_TECHNOLOGY t) {
    return t!=DISPLAYCONFIG_OUTPUT_TECHNOLOGY_INTERNAL &&
           t!=DISPLAYCONFIG_OUTPUT_TECHNOLOGY_LVDS &&
           t!=DISPLAYCONFIG_OUTPUT_TECHNOLOGY_DISPLAYPORT_EMBEDDED &&
           t!=DISPLAYCONFIG_OUTPUT_TECHNOLOGY_UDI_EMBEDDED;
}
bool snapshot(Screens& out) {
    UINT32 n=0,m=0;
    if (GetDisplayConfigBufferSizes(QDC_ALL_PATHS,&n,&m)!=ERROR_SUCCESS) return false;
    auto heap=GetProcessHeap();
    auto paths=static_cast<DISPLAYCONFIG_PATH_INFO*>(HeapAlloc(heap,0,n*sizeof(DISPLAYCONFIG_PATH_INFO)));
    auto modes=static_cast<DISPLAYCONFIG_MODE_INFO*>(HeapAlloc(heap,0,m*sizeof(DISPLAYCONFIG_MODE_INFO)));
    if (!paths || !modes) {
        if (paths) HeapFree(heap,0,paths);
        if (modes) HeapFree(heap,0,modes);
        return false;
    }
    LONG code=QueryDisplayConfig(QDC_ALL_PATHS,&n,paths,&m,modes,nullptr);
    if (code==ERROR_SUCCESS) for (UINT32 i=0;i<n;++i) {
        auto& dst=paths[i].targetInfo;
        Target t{dst.adapterId,dst.id};
        if(paths[i].flags & DISPLAYCONFIG_PATH_ACTIVE){
            out.active++;
            for(UINT32 j=0;j<i;j++){
                auto& a=paths[i].sourceInfo;auto& b=paths[j].sourceInfo;
                if((paths[j].flags & DISPLAYCONFIG_PATH_ACTIVE) && a.id==b.id &&
                   a.adapterId.HighPart==b.adapterId.HighPart && a.adapterId.LowPart==b.adapterId.LowPart){
                    out.cloned++;break;
                }
            }
        }
        if (dst.targetAvailable && !external(dst.outputTechnology)) out.internal=true;
        if ((paths[i].flags & DISPLAYCONFIG_PATH_ACTIVE) && external(dst.outputTechnology)) {
            const auto& src=paths[i].sourceInfo;
            for (UINT32 j=0;j<n;++j) {
                const auto& other=paths[j].sourceInfo;
                if ((paths[j].flags & DISPLAYCONFIG_PATH_ACTIVE) &&
                    !external(paths[j].targetInfo.outputTechnology) && src.id==other.id &&
                    src.adapterId.LowPart==other.adapterId.LowPart &&
                    src.adapterId.HighPart==other.adapterId.HighPart) out.mirrored=true;
            }
        }
        if (dst.targetAvailable && external(dst.outputTechnology) && !out.has(t) && out.count<64)
            out.list[out.count++]=t;
    }
    HeapFree(heap,0,paths);
    HeapFree(heap,0,modes);
    return code==ERROR_SUCCESS;
}

LONG configure(bool extend,bool validate=false) {
    return SetDisplayConfig(0,nullptr,0,nullptr,(validate?SDC_VALIDATE:SDC_APPLY) |
                            (extend?SDC_TOPOLOGY_EXTEND:SDC_TOPOLOGY_CLONE));
}
void apply(bool extend) {
    LONG code=configure(extend);
    if (code==ERROR_SUCCESS) return;
    auto info=Tray::data;
    info.uFlags=NIF_INFO;
    info.dwInfoFlags=NIIF_WARNING;
    StringCchCopyW(info.szInfoTitle,64,L"TrayProjector");
    StringCchPrintfW(info.szInfo,256,L"Could not switch to %ls. Check the display connection. Windows error %ld.",
                     extend?L"Extend":L"Duplicate",code);
    Shell_NotifyIconW(NIM_MODIFY,&info);
}
void checkScreens() {
    Screens now;
    if (!snapshot(now)) return;
    bool arrived=initialized && now.addedTo(previous);
    previous=now;
    initialized=true;
    if (guard) {
        if (!now.needsRepair() || arrived) {
            attempts=0;
            nextRepair=0;
        }
        if (now.needsRepair() && attempts<2 && GetTickCount64()>=nextRepair) {
            ++attempts;
            nextRepair=GetTickCount64()+30000;
            apply(false);
        }
    } else if (automatic && arrived) apply(extendMode);
}
void watch(bool enabled) {
    if (listener) UnregisterDeviceNotification(listener);
    listener=nullptr;
    KillTimer(Tray::hwnd,1);
    KillTimer(Tray::hwnd,2);
    KillTimer(Tray::hwnd,3);
    attempts=0;
    initialized=false;
    if (!enabled) return;
    DEV_BROADCAST_DEVICEINTERFACE_W filter{};
    filter.dbcc_size=sizeof(filter);
    filter.dbcc_devicetype=DBT_DEVTYP_DEVICEINTERFACE;
    filter.dbcc_classguid=monitorClass;
    listener=RegisterDeviceNotificationW(Tray::hwnd,&filter,DEVICE_NOTIFY_WINDOW_HANDLE);
    nextRepair=0;
    if (guard) {
        retries=2;
        SetTimer(Tray::hwnd,1,1500,nullptr);
        // Losing a clone without a resolution change can produce no display broadcast.
        SetTimer(Tray::hwnd,3,60000,nullptr);
    } else checkScreens();
}
bool load(LPCWSTR name) {
    DWORD value=0,size=sizeof(value);
    return RegGetValueW(HKEY_CURRENT_USER,key,name,RRF_RT_REG_DWORD,nullptr,&value,&size)==ERROR_SUCCESS && value==1;
}
void save(LPCWSTR name,bool value) {
    DWORD number=value;
    if (RegSetKeyValueW(HKEY_CURRENT_USER,key,name,REG_DWORD,&number,sizeof(number))!=ERROR_SUCCESS)
        MessageBoxW(Tray::hwnd,L"Could not save this setting.",L"TrayProjector",MB_ICONWARNING);
}
void update() {
    wchar_t tip[128];
    StringCchPrintfW(tip,128,L"TrayProjector · %ls%ls",extendMode?L"Extend":L"Duplicate",
                     guard?L" · Keep duplicate mode":automatic?L" · Automatic":L"");
    Tray::show(projector,tip);
}
void menu() {
    HMENU m=CreatePopupMenu();
    AppendMenuW(m,MF_GRAYED,0,L"On left-click");
    AppendMenuW(m,!extendMode?MF_CHECKED:0,1,L"Duplicate");
    AppendMenuW(m,extendMode?MF_CHECKED:0,2,L"Extend");
    AppendMenuW(m,MF_SEPARATOR,0,nullptr);
    AppendMenuW(m,guard?MF_CHECKED:0,6,L"Keep laptop display duplicated");
    AppendMenuW(m,automatic?MF_CHECKED:0,3,L"Apply when a display connects");
    AppendMenuW(m,MF_SEPARATOR,0,nullptr);
    AppendMenuW(m,0,4,L"Duplicate now");
    AppendMenuW(m,0,5,L"Extend now");
    AppendMenuW(m,MF_SEPARATOR,0,nullptr);
    HRESULT com=CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED);
    TrayStartup startup(L"TrayProjector");
    startup.append(m,7);
    int id=Tray::menu(m);
    if (id==7) startup.toggle(Tray::hwnd);
    if (SUCCEEDED(com)) CoUninitialize();
    if (id==7) return;
    // Never immediately undo an intentional switch to extended desktop.
    if (guard && (id==2 || id==5 || id==3 || id==6)) {
        guard=false;
        save(L"Guard",false);
        watch(automatic);
        if (id==6) { update(); return; }
    }
    if (id==6) {
        guard=true;
        automatic=extendMode=false;
        save(L"Extend",false);
        save(L"Automatic",false);
        save(L"Guard",true);
        watch(true);
    } else if (id==1 || id==2) {
        extendMode=id==2;
        save(L"Extend",extendMode);
    } else if (id==3) {
        automatic=!automatic;
        watch(automatic);
        save(L"Automatic",automatic);
    } else if (id==4 || id==5) apply(id==5);
    update();
}
#include "../TrayBridge.h"
LRESULT CALLBACK proc(HWND h,UINT msg,WPARAM w,LPARAM l) {
    LRESULT response;
    if(msg==WM_DISPLAYCHANGE) Bridge::changed();
    if(Bridge::handle(h,msg,w,l,5,
        [&]{Tray::show(Tray::data.hIcon,Tray::data.szTip);},
        [&]{PostMessageW(h,Tray::callback,1,WM_RBUTTONUP);},
        [&](const TrayActions::Request& req){
            Screens screens{};
        if(!snapshot(screens) || screens.active<2 || (screens.cloned && screens.cloned+1!=screens.active))
            return Bridge::respond((HWND)w,projector,L"Display mode undetermined");
        bool clone=screens.cloned!=0;
        auto mark=Tray::draw([&](int x,int y)->DWORD{
            if(y<3 || y>12 || x<1 || x>14 || (x>=7 && x<=8)) return 0;
            return clone || x<7?0x57e3ae:0x5599ff;
        });
        bool ok=Bridge::respond((HWND)w,mark,clone?L"Duplicate":L"Extended",
            (req.command==TrayActions::Duplicate)==clone?0x57e3ae:0xb0b9c9);
        DestroyIcon(mark);return ok;
        },[](int){return false;},response)) return response;
    if(msg==WM_COPYDATA){
        auto req=TrayActions::parse(l,TrayActions::Duplicate,TrayActions::Extend);
        if(!req) return 0;
        using namespace TrayActions;
        if(!req->probe) apply(req->command==Extend);
        return tag;
    }
    switch (msg) {
    case WM_APP:
        projector=Tray::draw([](int x,int y) {
            int lens=(x-11)*(x-11)+(y-7)*(y-7);
            if (y>=3 && y<=11 && !(abs(2*x-15)==15 && (y==3 || y==11))) {
                if (lens<=4) return 0x54defa;
                if (lens<=10 || (x>=2 && x<=5 && (y==6 || y==8))) return 0x152840;
                return 0x849ab8;
            }
            return y==12 && ((x>=2 && x<=4)||(x>=11 && x<=13))?0x849ab8:0;
        });
        extendMode=load(L"Extend");
        automatic=load(L"Automatic");
        guard=load(L"Guard");
        if (guard) automatic=extendMode=false;
        watch(monitoring());
        update(); return 0;
    case WM_POWERBROADCAST:
        if (guard && (w==PBT_APMRESUMEAUTOMATIC || w==PBT_APMRESUMESUSPEND)) {
            attempts=0;
            nextRepair=0;
            retries=2;
            SetTimer(h,1,1800,nullptr);
        }
        break;
    case WM_DEVICECHANGE:
    case WM_DISPLAYCHANGE:
        if (monitoring() && (msg==WM_DISPLAYCHANGE || w==DBT_DEVNODES_CHANGED ||
                          w==DBT_DEVICEARRIVAL || w==DBT_DEVICEREMOVECOMPLETE)) {
            retries=2;
            SetTimer(h,1,650,nullptr);
        }
        break;
    case WM_TIMER:
        if (w==3) {
            if (guard) checkScreens();
            return 0;
        }
        if (w==2) {
            KillTimer(h,2);
            if (guard) checkScreens();
            return 0;
        }
        if (w==1) {
            KillTimer(h,1);
            if (monitoring()) {
                checkScreens();
                if (--retries>0) SetTimer(h,1,1500,nullptr);
                else if (guard && attempts<2 && previous.needsRepair() && nextRepair>GetTickCount64()) {
                    // One final check after the cooldown. Do not retry endlessly.
                    retries=0;
                    SetTimer(h,2,30050,nullptr);
                }
            }
            return 0;
        }
        break;
    case Tray::callback:
        if (l==WM_LBUTTONUP) apply(extendMode);
        if (l==WM_RBUTTONUP) menu();
        return 0;
    case WM_DESTROY: watch(false); break;
    }
    return Tray::fallback(h,msg,w,l);
}
int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,PWSTR,int) {
    int result=Tray::run(instance,L"TrayProjector",proc);
    if (projector) DestroyIcon(projector);
    return result;
}
