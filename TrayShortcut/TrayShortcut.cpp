#define _WIN32_WINNT 0x0A00
#define __STRSAFE__NO_INLINE
#define STRSAFE_NO_DEPRECATE
#define _UNICODE
#include <windows.h>
#include <strsafe.h>
#include "Dialog.h"
#include "../TrayCommon.h"
#include "../TrayStartup.h"

#include "Transfer.h"
Shortcut fallbackIcon{L"",L"",L"TrayShortcut \u2022 Add shortcut"};
std::vector<UINT> installed;
bool busy=false;
int retries=0;

Shortcut* lookup(UINT id){
    if(!id) return &fallbackIcon;
    for(auto& s:items) if(s.id==id) return &s;
    return config.find(id);
}
#include "Panel.h"
void syncBridge();
bool notify(Shortcut& s,HICON icon,DWORD action){
    NOTIFYICONDATAW d{};
    d.cbSize=sizeof(d); d.hWnd=Tray::hwnd; d.uID=s.id;
    d.uFlags=NIF_ICON|NIF_TIP|NIF_MESSAGE; d.uCallbackMessage=Tray::callback;
    d.hIcon=icon;
    auto tip=s.live && Tools::tips.count(s.id)?Tools::tips[s.id]:s.name;
    StringCchCopyNW(d.szTip,128,tip.c_str(),127);
    return Shell_NotifyIconW(action,&d);
}
void hide(UINT id){
    NOTIFYICONDATAW d{};
    d.cbSize=sizeof(d); d.hWnd=Tray::hwnd; d.uID=id;
    Shell_NotifyIconW(NIM_DELETE,&d);
}
void refresh(bool reset=true){
    KillTimer(Tray::hwnd,100);
    if(reset) retries=0;
    bool any=false,failed=false;
    auto ensure=[&](Shortcut& s){
        if(std::find(installed.begin(),installed.end(),s.id)!=installed.end()) return;
        int n=GetSystemMetrics(SM_CXSMICON);
        bool drawer=config.find(s.id)!=nullptr;
        HICON icon=drawer?artwork(s.icon,s.rgb,n):Tools::image(s,n);
        if(icon && (notify(s,icon,NIM_ADD) || notify(s,icon,NIM_MODIFY))){
            installed.push_back(s.id);
            if(!drawer && s.icon==original) start(Tray::hwnd,Action::Icon,s.target,s.id);
        } else failed=true;
        DestroyIcon(icon);
    };
    for(auto& d:drawers) if(config.occupied(d)){ensure(d);any=true;}
    for(auto& s:items) if(config.shown(s)){ ensure(s); any=true; }
    if(!any) ensure(fallbackIcon);
    installed.erase(std::remove_if(installed.begin(),installed.end(),[&](UINT id){
        auto s=lookup(id);
        auto d=config.find(id);
        if(id?(!s || !(d?config.occupied(*d):config.shown(*s))):any){ hide(id); return true; }
        return false;
    }),installed.end());
    syncBridge();
    if(failed && ++retries<=10) SetTimer(Tray::hwnd,100,2000,nullptr);
}
Config saved;
void saveLayout(){
    if(persist(config)) saved=config;
}
void commit(){
    auto pins=takePins();
    Tools::tips.clear();
    for(int i=0;i<5;i++){
        bool assigned=false;
        for(auto& s:items) if(s.group && Tools::index(s.action)==i) assigned=true;
        if(!assigned) config.hidden&=~(1u<<i);
    }
    if(persist(config)){
        auto invalidate=[&](const Shortcut& old){
            auto next=lookup(old.id);
            if(next && (next->name!=old.name || next->rgb!=old.rgb || next->icon!=old.icon ||
               next->live!=old.live || next->action!=old.action || next->target!=old.target || next->pixels!=old.pixels)){
                hide(old.id);
                installed.erase(std::remove(installed.begin(),installed.end(),old.id),installed.end());
            }
        };
        for(auto& d:saved.drawers) invalidate(d);
        for(auto& s:saved.items) invalidate(s);
        saved=config;
    }
    else {
        config=saved;
        MessageBoxW(Tray::hwnd,L"Could not save this layout. Changes reverted.",L"TrayShortcut",MB_ICONERROR);
    }

    restorePins(pins);
    refresh();
}
#include "Health.h"
#include "Manager.h"
void syncBridge(){
#ifndef LEGACY_TEST
    Tools::syncTools();
#endif
}
void edit(Shortcut* current,UINT group=0,bool duplicate=false){
    if(current && current->action){editSpecial(current,group,duplicate,current->action==launchGroup);return;}
    Editor editor(current?*current:Shortcut{});
    if(!current) editor.s.group=group;
    else if(duplicate) editor.s.name=(current->name.substr(0,112)+L" (copy)");
    auto result=DialogBoxParamW(nullptr,MAKEINTRESOURCEW(1),Tray::hwnd,dialog,(LPARAM)&editor);
    if(result!=1) return;
    if(editor.s.group && (!current || current->group!=editor.s.group)) config.enabled=true;
    if(!current || current->group!=editor.s.group) editor.s.section=0;
    if(current && !duplicate) *current=editor.s;
    else {editor.s.id=++serial;items.push_back(editor.s);}
    commit();
}
void copyTarget(const wstring& text){
    SIZE_T size=(text.size()+1)*sizeof(wchar_t);
    HGLOBAL data=GlobalAlloc(GMEM_MOVEABLE,size);
    if(data){
        if(auto ptr=GlobalLock(data)){
            memcpy(ptr,text.c_str(),size);
            GlobalUnlock(data);
            if(OpenClipboard(Tray::hwnd)){
                bool ok=EmptyClipboard() && SetClipboardData(CF_UNICODETEXT,data);
                CloseClipboard();
                if(ok) return;
            }
        }
        GlobalFree(data);
    }
    MessageBoxW(Tray::hwnd,L"Could not copy the target.",L"TrayShortcut",MB_ICONWARNING);
}
wstring escaped(const wstring& s){
    wstring label;
    for(auto ch:s){ label+=ch; if(ch==L'&') label+=ch; }
    return label;
}
void appearance(HMENU m,const Shortcut& s){
    constexpr LPCWSTR groups[]={L"Gaming && Retro",L"Space && Fantasy",L"Devices",
                                L"Files && Tools",L"Internet && Media",L"Symbols"};
    constexpr LPCWSTR names[]={L"Mint",L"Cyan",L"Green",L"Blue",L"Lime",L"Purple",
                               L"Yellow",L"Pink",L"Orange",L"Red",L"White",L"Gray"};
    HMENU icons=CreatePopupMenu(),palette=CreatePopupMenu();
    for(int group=0;group<6;group++){
        HMENU sub=CreatePopupMenu();
        for(int i=group*8;i<group*8+8;i++)
            AppendMenuW(sub,s.icon==i?MF_CHECKED:0,10+i,art[i].name);
        AppendMenuW(icons,MF_POPUP,(UINT_PTR)sub,groups[group]);
    }
    if(!s.action && !identify(s.target).web)
        AppendMenuW(icons,s.icon==original?MF_CHECKED:0,58,L"Original icon");
    AppendMenuW(m,MF_POPUP,(UINT_PTR)icons,L"Shortcut icon");
    for(int i=0;i<12;i++)
        AppendMenuW(palette,s.rgb==colors[i]?MF_CHECKED:0,60+i,names[i]);
    AppendMenuW(m,MF_POPUP|(s.icon>=original?MF_GRAYED:0),(UINT_PTR)palette,L"Shortcut color");
}
void middle(Shortcut& s){
    if(s.alternate){if(auto target=config.item(s.alternate)) openItem(*target);return;}
    if(s.secondaryMedia && Tools::index(s.action)==1){
        auto cmd=s;cmd.action=s.secondaryMedia+1;openItem(cmd);return;
    }
    switch(config.middle){
    case 1:
        if(!s.action && !identify(s.target).web){start(Tray::hwnd,Action::Locate,s.target);break;}
        [[fallthrough]];
    case 2: copyTarget(s.target);break;
    case 3: edit(&s);break;
    }
}
void configureDrawer(Drawer* existing,Shortcut* member=nullptr){
    Drawer d;
    if(existing) d=*existing;
    else {
        d.id=++serial;d.icon=48+drawers.size()%8;d.rgb=colors[drawers.size()%12];
        if(!drawers.empty()) d.name=L"Drawer "+std::to_wstring(drawers.size()+1);
    }
    if(DialogBoxParamW(nullptr,MAKEINTRESOURCEW(3),Tray::hwnd,drawerDialog,(LPARAM)&d)!=1) return;
    if(existing) *existing=d;
    else {
        drawers.push_back(d);
        if(member) member->group=d.id;
        config.enabled=true;
    }
    commit();
}
// Build the potentially long membership list only for the open submenu.
void populateMembers(HMENU list){
    MENUINFO info{}; info.cbSize=sizeof(info);info.fMask=MIM_MENUDATA;
    if(!GetMenuInfo(list,&info) || !info.dwMenuData) return;
    auto base=UINT(info.dwMenuData);
    if(base<30000 || (base-30000)%11000 || (base-30000)/11000>=drawers.size()) return;
    auto& d=drawers[(base-30000)/11000];
    DeleteMenu(list,0,MF_BYPOSITION);
    info.dwMenuData=0;SetMenuInfo(list,&info);
    for(size_t i=0;i<items.size();i++)
        AppendMenuW(list,items[i].group==d.id?MF_CHECKED:0,base+10+i,escaped(items[i].name).c_str());
}
void drawerCommands(HMENU m,Drawer& d,UINT base){
    AppendMenuW(m,0,base,L"Add shortcut here...");
    AppendMenuW(m,0,base+1,L"Move all shortcuts to this drawer");
    AppendMenuW(m,0,base+2,L"Move contents to tray");
    auto list=CreatePopupMenu();
    AppendMenuW(list,MF_GRAYED,0,L"No shortcuts");
    MENUINFO info{};info.cbSize=sizeof(info);info.fMask=MIM_MENUDATA;info.dwMenuData=base;
    if(!items.empty()) SetMenuInfo(list,&info);
    AppendMenuW(m,MF_POPUP,(UINT_PTR)list,L"Drawer shortcuts");
    AppendMenuW(m,0,base+3,L"Drawer appearance...");
    AppendMenuW(m,d.hover?MF_CHECKED:0,base+4,L"Open on hover");
    AppendMenuW(m,0,base+6,L"Sections and separators...");
    AppendMenuW(m,d.remember?MF_CHECKED:0,base+7,L"Remember position");
    AppendMenuW(m,d.startPinned?MF_CHECKED:0,base+8,L"Open pinned at startup");
    AppendMenuW(m,d.locked?MF_CHECKED:0,base+9,L"Lock position");
    AppendMenuW(m,0,13000+UINT(&d-drawers.data()),L"Reset position");
    AppendMenuW(m,0,base+5,L"Remove drawer...");
}
void menu(Shortcut& s){
    HWND h=Tray::hwnd;
    HMENU m=CreatePopupMenu();
    Drawer* d=config.find(s.id);
    bool item=s.id && !d;
    if(s.id) AppendMenuW(m,MF_GRAYED,0,escaped(s.name).c_str());
    if(d){
        drawerCommands(m,*d,30000+11000*UINT(d-drawers.data()));
        AppendMenuW(m,MF_SEPARATOR,0,nullptr);
    }
    if(item){
        AppendMenuW(m,0,1,L"Open");
        if(Tools::index(s.action)>=0){
            AppendMenuW(m,0,91,(wstring(Tools::names[Tools::index(s.action)])+L" menu...").c_str());
            AppendMenuW(m,s.live?MF_CHECKED:0,92,L"Live TrayTools icon");
        }
        AppendMenuW(m,0,93,L"Shortcut interactions...");
        if(auto parent=config.find(s.group)){
            auto sections=CreatePopupMenu();
            AppendMenuW(sections,!s.section?MF_CHECKED:0,15000,L"No section");
            UINT j=0;
            for(auto& sec:parent->sections){
                ++j;
                AppendMenuW(sections,s.section==j?MF_CHECKED:0,15000+j,
                    sec.name.empty()?L"After separator":escaped(sec.name).c_str());
            }
            AppendMenuW(sections,0,94,L"Manage sections...");
            AppendMenuW(m,MF_POPUP,(UINT_PTR)sections,L"Section");
        }
        if(!s.action && !identify(s.target).web) AppendMenuW(m,0,2,L"Open file location");
        AppendMenuW(m,0,3,L"Copy target");
        AppendMenuW(m,MF_SEPARATOR,0,nullptr);
        AppendMenuW(m,0,4,L"Edit shortcut...");
        AppendMenuW(m,0,8,L"Duplicate shortcut...");
        appearance(m,s);
        if(s.group) AppendMenuW(m,0,9,L"Move to tray");
        auto move=CreatePopupMenu();
        for(size_t i=0;i<drawers.size();i++)
            AppendMenuW(move,s.group==drawers[i].id?MF_CHECKED:0,11000+i,escaped(drawers[i].name).c_str());
        AppendMenuW(move,0,72,L"New drawer...");
        AppendMenuW(m,MF_POPUP,(UINT_PTR)move,L"Move to drawer");
        AppendMenuW(m,0,5,L"Remove shortcut...");
        AppendMenuW(m,MF_SEPARATOR,0,nullptr);
    }
    if(!d) AppendMenuW(m,0,6,L"Add shortcut...");
    if(!items.empty()){
        HMENU sub=CreatePopupMenu();
        UINT id=100;
        for(auto& entry:items) AppendMenuW(sub,entry.visible?MF_CHECKED:0,id++,escaped(entry.name).c_str());
        AppendMenuW(m,MF_POPUP,(UINT_PTR)sub,L"Visible shortcuts");
    }
    HMENU tools=CreatePopupMenu();
    AppendMenuW(tools,0,95,L"TrayTools Manager...");
    AppendMenuW(tools,0,96,L"Create or refresh TrayTools drawer...");
    HMENU visibility=CreatePopupMenu();
    for(int i=0;i<5;i++) if(Tools::known(i))
        AppendMenuW(visibility,(config.hidden&(1u<<i)?MF_CHECKED:0)|(Tools::integrated(i)?0:MF_GRAYED),
                    16000+i,Tools::names[i]);
    AppendMenuW(visibility,0,97,L"Hide all integrated tools");
    AppendMenuW(visibility,0,98,L"Restore all tray icons");
    AppendMenuW(tools,MF_POPUP,(UINT_PTR)visibility,L"Hide native tray icons");
    AppendMenuW(tools,0,84,L"Add TrayTools action...");
    AppendMenuW(tools,0,85,L"Find TrayTools shortcuts...");
    AppendMenuW(tools,0,86,L"Choose TrayTools folder...");
    AppendMenuW(m,MF_POPUP,(UINT_PTR)tools,L"TrayTools");
    AppendMenuW(m,0,87,L"Add launch group...");
    if(!queue15.empty()) AppendMenuW(m,0,90,L"Stop launch group");
    auto manage=CreatePopupMenu();
    AppendMenuW(manage,0,73,L"New drawer...");
    AppendMenuW(manage,0,74,L"Move all shortcuts to tray");
    for(size_t i=0;i<drawers.size();i++){
        auto sub=CreatePopupMenu();
        drawerCommands(sub,drawers[i],30000+11000*UINT(i));
        AppendMenuW(manage,MF_POPUP,(UINT_PTR)sub,escaped(drawers[i].name).c_str());
    }
    AppendMenuW(m,MF_POPUP,(UINT_PTR)manage,L"Drawers");
    AppendMenuW(m,config.enabled?MF_CHECKED:0,75,L"Enable shortcut drawers");
    auto options=CreatePopupMenu(),mid=CreatePopupMenu();
    int index=0;
    for(auto label:{L"None",L"Open file location / copy URL",L"Copy target",L"Edit shortcut..."}){
        AppendMenuW(mid,config.middle==index?MF_CHECKED:0,80+index,label); ++index;
    }
    AppendMenuW(options,MF_POPUP,(UINT_PTR)mid,L"Middle-click action");
    AppendMenuW(options,0,88,L"Default drawer timing...");
    AppendMenuW(options,0,89,L"Shortcut health check...");
    AppendMenuW(options,0,76,L"Export shortcuts...");
    AppendMenuW(options,0,77,L"Import shortcuts...");
    AppendMenuW(m,MF_POPUP,(UINT_PTR)options,L"Settings");
    AppendMenuW(m,MF_SEPARATOR,0,nullptr);
    TrayStartup startup(L"TrayShortcut");
    startup.append(m,7);
    int id=Tray::menu(m);
    if(id>=16000 && id<16005){config.hidden^=1u<<(id-16000);commit();return;}
    if(id>=15000 && id<=15512){s.section=UINT(id-15000);commit();return;}
    if(id>=13000 && id<14000){
        auto& current=drawers[id-13000];current.positioned=false;current.monitor.clear();
        eachPanel([&](auto& p){if(p.group==current.id) p.close();});commit();return;
    }
    if(id==94 && s.group) id=30006+11000*int(config.find(s.group)-drawers.data());
    if(id>=30000){
        if(size_t((id-30000)/11000)>=drawers.size()) return;
        auto& drawer=drawers[(id-30000)/11000];
        int action=(id-30000)%11000;
        switch(action){
        case 0: edit(nullptr,drawer.id);return;
        case 1: config.moveAll(0,drawer.id);break;
        case 2: config.moveAll(drawer.id,0);break;
        case 3: configureDrawer(&drawer);return;
        case 4: drawer.hover=!drawer.hover;break;
        case 6:{
            auto snapshot=config;
            auto pins=takePins();
            if(DialogBoxParamW(nullptr,MAKEINTRESOURCEW(11),h,sectionDialog,(LPARAM)&drawer)!=1){
                config=std::move(snapshot);restorePins(pins);return;
            }
            commit();restorePins(pins);return;
        }
        case 7: drawer.remember=!drawer.remember;
            if(drawer.remember) eachPanel([&](auto& p){if(p.pinned && p.group==drawer.id) p.capturePosition();});
            break;
        case 8: drawer.startPinned=!drawer.startPinned;break;
        case 9: drawer.locked=!drawer.locked;break;
        case 5:
            if(MessageBoxW(h,L"Remove this drawer and return its shortcuts to the tray?",L"TrayShortcut",
                           MB_YESNO|MB_DEFBUTTON2)!=IDYES) return;
            config.detach(drawer.id);
            config.moveAll(drawer.id,0);
            drawers.erase(drawers.begin()+(&drawer-drawers.data()));break;
        default:{
            if(action<10 || size_t(action-10)>=items.size()) return;
            auto& target=items[action-10];
            target.section=0;target.group=target.group==drawer.id?0:drawer.id;
            if(target.group) config.enabled=true;
        }}
    } else switch(id){
    case 1: openItem(s);return;
    case 2: start(h,Action::Locate,s.target);return;
    case 3: copyTarget(s.target);return;
    case 4: edit(&s);return;
    case 5:
        if(MessageBoxW(h,(L"Remove \""+s.name+L"\"? The target will be kept.").c_str(),
                       L"TrayShortcut",MB_YESNO|MB_DEFBUTTON2|MB_ICONQUESTION)!=IDYES) return;
        deleteItem(s.id);break;
    case 6: edit(nullptr);return;
    case 7: startup.toggle(h);return;
    case 8: edit(&s,0,true);return;
    case 9: s.section=s.group=0;break;
    case 72: configureDrawer(nullptr,&s);return;
    case 73: configureDrawer(nullptr);return;
    case 74: config.moveAll(0,0);break;
    case 75: config.enabled=!config.enabled;break;
    case 84: editSpecial(nullptr,d?d->id:s.group,false,false);return;
    case 85: case 86: findTools(d?d->id:s.group,id==86);return;
    case 87: editSpecial(nullptr,d?d->id:s.group,false,true);return;
    case 88: if(DialogBoxParamW(nullptr,MAKEINTRESOURCEW(5),h,timingDialog,(LPARAM)&config.defaults)!=1) return;break;
    case 89: health();return;
    case 91: Tools::native(Tools::index(s.action),s.endpoint.c_str());return;
    case 92: s.live=!s.live;break;
    case 93: if(DialogBoxParamW(nullptr,MAKEINTRESOURCEW(12),h,interactionDialog,(LPARAM)&s)!=1) return;break;
    case 95: Tools::manage();return;
    case 96: Tools::createDrawer();return;
    case 97: for(int i=0;i<5;i++) if(Tools::integrated(i)) config.hidden|=1u<<i;break;
    case 98: config.hidden=0;Tools::release();break;
    case 90: queue15.clear();KillTimer(h,102);return;
    case 76: case 77: if(!transfer(h,id==77)) return;break;
    default:
        if(id>=11000 && size_t(id-11000)<drawers.size()){s.section=0;s.group=drawers[id-11000].id;config.enabled=true;}
        else if(id>=100 && size_t(id-100)<items.size()) items[id-100].visible=!items[id-100].visible;
        else if(id>=80 && id<=83) config.middle=id-80;
        else if(id>=10 && id<=58){s.live=false;s.icon=id-10;s.pixels.clear();}
        else if(id>=60 && id<72){s.live=false;s.rgb=colors[id-60];}
        else return;
    }
    commit();
}
LRESULT CALLBACK windowProc(HWND h,UINT msg,WPARAM w,LPARAM l){
    if(msg==WM_COPYDATA) return Tools::receive(w,l);
    if(msg==Bridge::event){
        int i=Tools::index(UINT(l));
        if(i>=0){
            if(w==Bridge::Ready || w==Bridge::Stopped) SetTimer(h,171,180,nullptr);
            else if(w==Bridge::Changed){
                Tools::redraw(i);
                if(!i && (config.hidden&1)) syncBridge();
            }
        }
        return 0;
    }
    if(msg==Tools::sync){syncBridge();return 0;}
    if(msg==WM_TIMER && w==170){Tools::retry();return 0;}
    if(msg==WM_TIMER && w==171){
        KillTimer(h,171);syncBridge();
        for(int i=0;i<5;i++) Tools::redraw(i);
        return 0;
    }
    if(msg==WM_DISPLAYCHANGE){
        eachPanel([](auto& p){auto d=config.find(p.group);
            if(p.pinned && d && d->remember && d->positioned) p.restorePosition(*d);
            else {RECT r;GetWindowRect(p.h,&r);p.position(r.left,r.top);}
        });return 0;
    }
    if(msg==WM_INITMENUPOPUP) populateMembers((HMENU)w);
    else if(msg==WM_APP){
        dispatcher=h;Tools::loadFolder();
        if(!restore(config)){
            MessageBoxW(h,L"Layout could not be loaded. Existing settings have been preserved.",L"TrayShortcut",MB_ICONERROR);
            PostMessageW(h,WM_CLOSE,0,0);return 0;
        }
        saved=config;
        refresh();
        for(auto& d:drawers) if(d.startPinned && config.occupied(d)){
            panel.show(d.id,false);if(panel.h && !panel.pinned) panel.pin();
        }
    } else if(msg==Tray::created){
        closeFloating(); installed.clear(); refresh();
    } else if(msg==WM_TIMER && w==100) refresh(false);
    else if(msg==WM_TIMER && w==101) panel.tick();
    else if(msg==WM_TIMER && w==102){
        if(!busy && IsWindowEnabled(h)) runNext();
    } else if(msg==dropMessage && !dropped.empty()){
        auto paths=std::move(dropped);dropped.clear();
        if(busy || !config.find(dropGroup)) return 0;
        busy=true;
        auto group=dropGroup;closeFloating();
        Batch batch;
        for(auto& path:paths) if(identify(path)) batch.candidates.push_back(suggested(path,group));
        addBatch(batch);
        busy=false;
    } else if(msg==completed){
        auto j=takeJob();
        if(!j) return 0;
        if(j->action==Action::Open || j->action==Action::Locate){
            if(j->error) failure(IsWindow(j->owner)?j->owner:h,*j);
        } else if(j->owner!=h){
            if(j->owner!=activeEditor) return 0;
            auto e=(Editor*)GetWindowLongPtrW(j->owner,DWLP_USER);
            if(!e || j->token!=e->token) return 0;
            if(j->action==Action::Preview) e->suggest(j->owner,j->target);
            else {
                std::swap(e->native,j->icon);
                if(!e->native) SetDlgItemTextW(j->owner,12,L"Original icon unavailable. Using a fallback.");
                e->update(j->owner);
            }
        } else {
            auto s=lookup(j->token);
            if(s && !config.find(s->id) && s->visible && s->icon==original && s->target==j->raw && j->icon){
                if(config.shown(*s)) notify(*s,j->icon,NIM_MODIFY);
                else eachPanel([&](auto& p){if(p.group==s->group) p.setIcon(s->id,j->icon);});
            }
        }
    } else if(msg==Tray::callback){
        auto s=lookup(UINT(w));
        if(!s || busy || !IsWindowEnabled(h)) return 0;
        auto d=config.find(s->id);
        if(!s->id && !installed.empty() && installed.front()!=0) return 0;
        if(l==WM_MOUSEMOVE){
            if(d && d->hover) panel.hover(d->id);
            else panel.cancel();
            return 0;
        }
        if(l!=WM_RBUTTONUP && l!=WM_LBUTTONUP && l!=WM_MBUTTONUP) return 0;
        busy=true;
        if(d && l==WM_LBUTTONUP && focusPanel(d->id)){busy=false;return 0;}
        bool toggle=d && !panel.pinned && panel.group==d->id;
        // A hover popup does not take focus until explicitly clicked.
        if(toggle && l==WM_LBUTTONUP && GetForegroundWindow()!=panel.h){
            SetForegroundWindow(panel.h);SetFocus(panel.h);busy=false;return 0;
        }
        closeFloating();
        if(l==WM_RBUTTONUP) menu(*s);
        else if(l==WM_MBUTTONUP){if(!d && s->id) middle(*s);}
        else if(d){
            if(!toggle) panel.show(d->id,true);
            else panel.suppressUntil=GetTickCount64()+600;
        }
        else if(s->id) openItem(*s);
        else edit(nullptr);
        busy=false;
    } else if(msg==WM_DESTROY){
        takePins();Tools::release();
        for(UINT id:installed) hide(id);
        PostQuitMessage(0);
    } else return DefWindowProcW(h,msg,w,l);
    return 0;
}
int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,LPWSTR,int){
    SetProcessDpiAwareness(PROCESS_PER_MONITOR_DPI_AWARE);
    INITCOMMONCONTROLSEX init{sizeof(init),ICC_WIN95_CLASSES};InitCommonControlsEx(&init);
    auto hr=OleInitialize(nullptr);
    int result=Tray::run(instance,L"TrayShortcut",windowProc);
    if(SUCCEEDED(hr)) OleUninitialize();
    return result;
}
