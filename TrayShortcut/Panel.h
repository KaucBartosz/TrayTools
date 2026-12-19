#pragma once
#include <windowsx.h>
#include <dwmapi.h>
#include <shellscalingapi.h>
#include <cmath>
#include "Drop.h"
#include "Tools.h"
#include <list>
#include <commctrl.h>
void saveLayout();
void preservePanel();
bool focusPanel(UINT);
void closeFloating();
void panelChanged(){if(Tray::hwnd) PostMessageW(Tray::hwnd,Tools::sync,0,0);}
constexpr UINT headerBit=0x80000000;
bool tile(UINT id){return id && !(id&headerBit);}

void menu(Shortcut& s);
void middle(Shortcut& s);
void commit();
void openItem(Shortcut& s);
void reorder(UINT from,UINT to){
    auto first=std::find_if(items.begin(),items.end(),[&](auto& s){return s.id==from;});
    auto last=std::find_if(items.begin(),items.end(),[&](auto& s){return s.id==to;});
    if(first==items.end() || last==items.end() || first->group!=last->group) return;
    if(first<last) std::rotate(first,first+1,last+1);
    if(first>last) std::rotate(last,first,first+1);
}
RECT anchor(UINT id){
    NOTIFYICONIDENTIFIER ni{};
    ni.cbSize=sizeof(ni); ni.hWnd=Tray::hwnd;ni.uID=id;
    RECT rect{};
    if(FAILED(Shell_NotifyIconGetRect(&ni,&rect))){
        POINT p; GetCursorPos(&p); rect={p.x-10,p.y-10,p.x+10,p.y+10};
    }
    return rect;
}
struct Panel {
    HWND h=nullptr,tooltip=nullptr;
    int wheelDelta=0;
    wstring hint;
    void updateTip(){
        if(!tooltip) return;
        TOOLINFOW t{};t.cbSize=sizeof(t);t.hwnd=h;t.uId=1;
        hint.clear();
        if(hot>=0 && tile(ids[hot])){
            auto s=lookup(ids[hot]);hint=s->live && Tools::tips.count(s->id)?Tools::tips[s->id]:s->name;
        }
        t.lpszText=hint.data();
        SendMessageW(tooltip,TTM_UPDATETIPTEXTW,0,(LPARAM)&t);
        if(hint.empty()) SendMessageW(tooltip,TTM_POP,0,0);
    }
    void position(int x,int y){
        POINT pt{x,y};MONITORINFO mi{};mi.cbSize=sizeof(mi);
        GetMonitorInfoW(MonitorFromPoint(pt,MONITOR_DEFAULTTONEAREST),&mi);
        auto a=mi.rcWork;
        x=std::clamp(x,int(a.left),std::max(int(a.left),int(a.right)-width));
        y=std::clamp(y,int(a.top),std::max(int(a.top),int(a.bottom)-height));
        SetWindowPos(h,nullptr,x,y,0,0,SWP_NOSIZE|SWP_NOZORDER|SWP_NOACTIVATE);
    }
    UINT group=0,waiting=0;
    ULONGLONG suppressUntil=0;
    RECT origin{};
    int cols=1,rows=1,width=0,height=0,pad=0,cell=0,line=0,size=0,offset=0,hot=-1,down=-1;
    Timing timing;
    bool pinned=false,top=true,list=false;
    int bar=0,space=0;
    wstring query;
    bool labels=false,drag=false,dark=false;
    POINT press{};
    ULONGLONG outside=0;
    HFONT font=nullptr;
    std::vector<UINT> ids;
    std::vector<HICON> icons;
    std::vector<bool> requested;
    void loadPage(){
        for(int i=offset;i<std::min(int(ids.size()),offset+cols*rows);i++){
            if(!tile(ids[i]) || requested[i]) continue;
            requested[i]=true;
            auto& s=*lookup(ids[i]);
            icons[i]=Tools::image(s,size);
            if(s.icon==original) start(Tray::hwnd,Action::Icon,s.target,s.id);
        }
    }
    void cancel(){
        KillTimer(Tray::hwnd,101); waiting=0;
    }
    void filter(){
        for(auto icon:icons) if(icon) DestroyIcon(icon);
        ids.clear();icons.clear();requested.clear();offset=0;hot=down=-1;drag=false;
        auto& d=*config.find(group);
        auto match=[&](const wstring& text){
            return query.empty() || FindNLSStringEx(LOCALE_NAME_USER_DEFAULT,FIND_FROMSTART|NORM_IGNORECASE,
                text.c_str(),-1,query.c_str(),-1,nullptr,nullptr,nullptr,0)>=0;
        };
        std::vector<std::vector<UINT>> buckets(d.sections.size()+1);
        for(auto& s:items) if(s.group==group && s.visible && (match(s.name) || (d.paths && match(s.target))))
            buckets[s.section].push_back(s.id);
        for(size_t j=0;j<buckets.size();j++){
            auto& bucket=buckets[j];
            if(j && query.empty()){
                while(ids.size()%cols) ids.push_back(0);
                ids.push_back(headerBit|UINT(j));
                while(ids.size()%cols) ids.push_back(0);
                if(d.sections[j-1].collapsed && !d.sections[j-1].name.empty()) continue;
            }
            if(d.alpha) std::stable_sort(bucket.begin(),bucket.end(),[](UINT a,UINT b){
                return lstrcmpiW(lookup(a)->name.c_str(),lookup(b)->name.c_str())<0;
            });
            ids.insert(ids.end(),bucket.begin(),bucket.end());
        }
        icons.resize(ids.size());requested.resize(ids.size());
        if(h){
            for(size_t j=0;j<ids.size();j++) if(tile(ids[j])){hot=int(j);break;}
            updateTip();
            loadPage();InvalidateRect(h,nullptr,FALSE);
        }
    }
    void capturePosition(){
        auto d=config.find(group);if(!d || !h) return;
        RECT pos;GetWindowRect(h,&pos);
        MONITORINFOEXW mi{};mi.cbSize=sizeof(mi);
        GetMonitorInfoW(MonitorFromWindow(h,MONITOR_DEFAULTTONEAREST),&mi);
        d->monitor=mi.szDevice;
        d->x=pos.left-mi.rcWork.left;d->y=pos.top-mi.rcWork.top;d->positioned=true;
    }
    void restorePosition(const Drawer& d){
        struct Match {LPCWSTR name;POINT origin;};
        Match match{d.monitor.c_str(),{}};
        EnumDisplayMonitors(nullptr,nullptr,[](HMONITOR m,HDC,LPRECT,LPARAM data)->BOOL{
            auto& target=*(Match*)data;
            MONITORINFOEXW mi{};mi.cbSize=sizeof(mi);
            if(GetMonitorInfoW(m,&mi) && !lstrcmpiW(mi.szDevice,target.name)){
                target.origin={mi.rcWork.left,mi.rcWork.top};return FALSE;
            }
            return TRUE;
        },(LPARAM)&match);
        position(match.origin.x+d.x,match.origin.y+d.y);
    }
    void pin(){
        pinned=!pinned;
        auto d=config.find(group);
        if(pinned && d && d->remember && d->positioned) restorePosition(*d);
        SetWindowPos(h,pinned && !top?HWND_NOTOPMOST:HWND_TOPMOST,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_NOACTIVATE);
        if(pinned) KillTimer(h,1);else SetTimer(h,1,50,nullptr);
        outside=0;InvalidateRect(h,nullptr,FALSE);
    }
    void close(){
        cancel();
        query.clear();pinned=false;
        if(tooltip){DestroyWindow(tooltip);tooltip=nullptr;}
        if(h){panelChanged();RevokeDragDrop(h);HWND old=h;h=nullptr;DestroyWindow(old);}
        h=nullptr; group=0; down=hot=-1; offset=0; drag=false;outside=0;
        for(auto icon:icons) if(icon) DestroyIcon(icon);
        icons.clear(); ids.clear(); requested.clear();
        if(font) DeleteObject(font);
        font=nullptr;
    }
    void hover(UINT id){
        if(group==id || waiting==id || GetTickCount64()<suppressUntil) return;
        waiting=id; originPending=anchor(id);
        auto d=config.find(id);
        auto ms=(d->inherit?config.defaults:d->timing).open;
        if(ms) SetTimer(Tray::hwnd,101,ms,nullptr);else tick();
    }
    RECT originPending{};
    void tick(){
        POINT p;GetCursorPos(&p);
        UINT id=waiting; cancel();
        if(id && !busy && PtInRect(&originPending,p)) show(id,false);
    }
    int hit(POINT p) const {
        int x=p.x-pad,y=p.y-pad;
        if(x<0 || y<0 || x>=cols*cell || y>=rows*line) return -1;
        int row=offset+y/line*cols;
        if(row<int(ids.size()) && (ids[row]&headerBit)) return row;
        int i=row+x/cell;
        return i<int(ids.size()) && ids[i]?i:-1;
    }
    void setIcon(UINT id,HICON& icon){
        auto it=std::find(ids.begin(),ids.end(),id);
        if(h && it!=ids.end() && requested[it-ids.begin()]){
            std::swap(icons[it-ids.begin()],icon);
            InvalidateRect(h,nullptr,FALSE);
        }
    }
    void paint(HDC dest){
        HDC dc=CreateCompatibleDC(dest);
        auto bmp=CreateCompatibleBitmap(dest,width,height);
        auto old=SelectObject(dc,bmp);
        auto prev=SelectObject(dc,font);
        auto fill=[&](RECT r,COLORREF color){
            auto brush=CreateSolidBrush(color); FillRect(dc,&r,brush);DeleteObject(brush);
        };
        fill({0,0,width,height},dark?RGB(37,38,43):RGB(248,249,252));
        SetBkMode(dc,TRANSPARENT);
        SetTextColor(dc,dark?RGB(245,245,245):RGB(25,28,34));
        for(int i=offset;i<std::min(int(ids.size()),offset+cols*rows);i++){
            int x=pad+(i-offset)%cols*cell,y=pad+(i-offset)/cols*line;
            if(!ids[i]) continue;
            if(ids[i]&headerBit){
                auto& sec=config.find(group)->sections[(ids[i]&~headerBit)-1];
                RECT header{x+3,y,width-pad-3,y+line};
                if(sec.name.empty()) fill({x,y+line/2,width-pad,y+line/2+1},RGB(130,130,135));
                else {
                    wstring text=(sec.collapsed?L"+   ":L"\u2212   ")+sec.name;
                    fill(header,dark?RGB(56,58,66):RGB(227,234,242));
                    header.left+=6;
                    DrawTextW(dc,text.c_str(),-1,&header,DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS|DT_NOPREFIX);
                }
                continue;
            }
            if(hot==i || down==i)
                fill({x+1,y+1,x+cell-1,y+line-1},dark?RGB(69,73,83):RGB(216,230,247));
            DrawIconEx(dc,list?x+space/2:x+(cell-size)/2,y+space/2,icons[i],size,size,0,nullptr,DI_NORMAL);
            if(labels){
                RECT r{x+2,y+size+space/2,x+cell-2,y+line};
                if(list){r.left=x+size+space;r.top=y;}
                DrawTextW(dc,lookup(ids[i])->name.c_str(),-1,&r,(list?DT_LEFT:DT_CENTER)|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS|DT_NOPREFIX);
            }
        }
        RECT r{pad,height-bar,width-3*bar,height};
        RECT pinRect{width-3*bar,height-bar,width-bar,height},closeRect{width-bar,height-bar,width,height};
        fill(pinRect,pinned?(dark?RGB(46,102,91):RGB(170,227,212)):(dark?RGB(54,56,62):RGB(228,232,240)));
        DrawTextW(dc,pinned?L"Unpin":L"Pin",-1,&pinRect,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
        DrawTextW(dc,L"\u00d7",-1,&closeRect,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
        auto d=config.find(group);
        wstring title=hot>=0 && tile(ids[hot])?lookup(ids[hot])->name:d->title?d->name:L"";
        if(!query.empty()) title=query+L"  ("+std::to_wstring(ids.size())+L")";
        if(int(ids.size())>cols*rows) title=L"("+std::to_wstring(offset/cols+1)+L"/"+
            std::to_wstring((ids.size()+cols-1)/cols)+L") "+title;
        DrawTextW(dc,title.c_str(),-1,&r,DT_CENTER|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS|DT_NOPREFIX);
        BitBlt(dest,0,0,width,height,dc,0,0,SRCCOPY);
        SelectObject(dc,prev);SelectObject(dc,old);DeleteObject(bmp);DeleteDC(dc);
    }
    void scroll(int delta){
        int max=std::max(0,(int(ids.size())+cols-1)/cols-rows);
        offset=std::clamp(offset/cols+delta,0,max)*cols;
        loadPage();hot=-1; InvalidateRect(h,nullptr,FALSE);
    }
    static LRESULT CALLBACK proc(HWND,UINT,WPARAM,LPARAM);
    void show(UINT id,bool click){
        if(focusPanel(id)) return;
        preservePanel();close();
        auto d=config.find(id);
        if(!d || !config.occupied(*d)) return;
        group=id;origin=anchor(id);labels=d->labels;
        HMONITOR mon=MonitorFromRect(&origin,MONITOR_DEFAULTTONEAREST);
        MONITORINFO mi{};mi.cbSize=sizeof(mi);GetMonitorInfoW(mon,&mi);
        auto a=mi.rcWork;
        UINT dpi=96,dy=96;GetDpiForMonitor(mon,MDT_EFFECTIVE_DPI,&dpi,&dy);
        auto px=[&](int n){return MulDiv(n,dpi,96);};
        timing=d->inherit?config.defaults:d->timing;top=d->top;
        list=d->layout==1;labels=labels || list;
        space=px(d->layout==2?std::min(d->gap,3):d->gap);
        pad=px(9);bar=px(28);size=px(d->size);
        cell=list?px(264):labels?px(100):size+2*space;
        line=size+space+(labels && !list?px(21):0);
        int count=0;
        for(auto& s:items) if(s.group==id && s.visible) ++count;
        int ideal=list?1:d->cols?d->cols:std::max(4,int(ceil(sqrt(count*1.5))));
        cols=std::max(1,std::min({count,ideal,int((a.right-a.left-2*pad)/cell)}));
        filter();count=int(ids.size());
        rows=std::max(1,std::min((count+cols-1)/cols,int((a.bottom-a.top-bar-3*pad)/line)));
        loadPage();
        width=std::max(px(205),cols*cell+2*pad);height=rows*line+2*pad+bar;
        if(cols*cell+2*pad<width) cell=(width-2*pad)/cols;
        int x=(origin.left+origin.right-width)/2,y=origin.top-height-4;
        if(y<a.top) y=origin.bottom+4;
        x=std::clamp(x,int(a.left),std::max(int(a.left),int(a.right)-width));
        y=std::clamp(y,int(a.top),std::max(int(a.top),int(a.bottom)-height));
        DWORD light=1,n=4;
        RegGetValueW(HKEY_CURRENT_USER,L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize",
                     L"AppsUseLightTheme",RRF_RT_REG_DWORD,nullptr,&light,&n);
        dark=d->theme?d->theme==2:!light;
        font=CreateFontW(-px(13),0,0,0,FW_NORMAL,0,0,0,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,L"Segoe UI");
        WNDCLASSW cls{};cls.hInstance=GetModuleHandleW(nullptr);cls.lpfnWndProc=proc;
        cls.lpszClassName=L"TrayShortcutDrawer";cls.hCursor=LoadCursorW(nullptr,IDC_ARROW);
        RegisterClassW(&cls);
        h=CreateWindowExW(WS_EX_TOOLWINDOW|WS_EX_TOPMOST,cls.lpszClassName,d->name.c_str(),
            WS_POPUP,x,y,width,height,Tray::hwnd,nullptr,cls.hInstance,nullptr);
        if(!h){close();return;}
        tooltip=CreateWindowExW(WS_EX_TOPMOST,TOOLTIPS_CLASSW,nullptr,WS_POPUP|TTS_ALWAYSTIP|TTS_NOPREFIX,
            CW_USEDEFAULT,CW_USEDEFAULT,CW_USEDEFAULT,CW_USEDEFAULT,h,nullptr,cls.hInstance,nullptr);
        if(tooltip){
            TOOLINFOW t{};t.cbSize=sizeof(t);t.hwnd=h;t.uId=1;t.uFlags=TTF_SUBCLASS;GetClientRect(h,&t.rect);
            t.lpszText=hint.data();SendMessageW(tooltip,TTM_ADDTOOLW,0,(LPARAM)&t);
            SendMessageW(tooltip,TTM_SETMAXTIPWIDTH,0,px(360));
        }
        panelChanged();
        auto drop=new DrawerDrop(id);
        RegisterDragDrop(h,drop);drop->Release();
        DWORD corner=2;DwmSetWindowAttribute(h,33,&corner,sizeof(corner));
        ShowWindow(h,SW_SHOWNOACTIVATE);
        if(click) SetForegroundWindow(h);
        SetTimer(h,1,50,nullptr);
    }
} panel;

std::list<Panel> pinnedPanels;
template<class F> void eachPanel(F f){
    if(panel.h) f(panel);
    for(auto& p:pinnedPanels) if(p.h) f(p);
}
void closeFloating(){if(!panel.pinned) panel.close();else panel.cancel();}
void preservePanel(){
    pinnedPanels.remove_if([](auto& p){return !p.h;});
    if(!panel.pinned || !panel.h) return;
    pinnedPanels.emplace_back();
    std::swap(pinnedPanels.back(),panel);
}
bool focusPanel(UINT id){
    HWND found=nullptr;
    eachPanel([&](auto& p){if(p.pinned && p.group==id) found=p.h;});
    if(found) SetForegroundWindow(found);
    return found!=nullptr;
}
struct PinLocation{UINT id;RECT rect;};
std::vector<PinLocation> takePins(){
    std::vector<PinLocation> locations;
    eachPanel([&](auto& p){
        if(p.pinned){RECT rect;GetWindowRect(p.h,&rect);locations.push_back({p.group,rect});}
        p.close();
    });
    panel.cancel();
    return locations;
}
void restorePins(const std::vector<PinLocation>& pins){
    for(auto& loc:pins){
        if(!config.find(loc.id)) continue;
        panel.show(loc.id,false);
        if(panel.h && panel.group==loc.id){panel.pin();panel.position(loc.rect.left,loc.rect.top);}
    }
}
LRESULT CALLBACK Panel::proc(HWND h,UINT msg,WPARAM w,LPARAM l){
    Panel* owner=nullptr;
    eachPanel([&](auto& candidate){if(candidate.h==h) owner=&candidate;});
    if(!owner) return DefWindowProcW(h,msg,w,l);
    auto& p=*owner;
    POINT pt{GET_X_LPARAM(l),GET_Y_LPARAM(l)};
    if(h!=p.h) return DefWindowProcW(h,msg,w,l);
    switch(msg){
    case WM_PAINT:{
        PAINTSTRUCT ps; auto dc=BeginPaint(h,&ps);p.paint(dc);EndPaint(h,&ps);return 0;
    }
    case WM_TIMER:{
        if(p.pinned || busy) return 0;
        POINT pos;GetCursorPos(&pos);RECT r;GetWindowRect(h,&r);
        bool in=PtInRect(&r,pos),tray=PtInRect(&p.origin,pos);
        if(GetForegroundWindow()!=h && GetAsyncKeyState(VK_ESCAPE)&0x8000){p.close();return 0;}
        if(p.drag && p.down>=0){
            POINT local=pos;ScreenToClient(h,&local);
            if(local.y<0 && p.offset) p.scroll(-1);
            if(local.y>p.height && p.offset+p.cols*p.rows<int(p.ids.size())) p.scroll(1);
        }
        if(in || tray || p.down>=0) p.outside=0;
        else {
            if(!p.outside) p.outside=GetTickCount64();
            if((p.timing.autoClose && GetTickCount64()-p.outside>=p.timing.close) || ((GetAsyncKeyState(VK_LBUTTON)|GetAsyncKeyState(VK_RBUTTON))&0x8000))
                p.close();
        }
        return 0;
    }
    case WM_CHAR:
        if(w>=32 && w!=127 && p.query.size()<120){p.query+=wchar_t(w);p.filter();}
        return 0;
    case WM_KEYDOWN:{
        if(w==VK_ESCAPE){
            if(!p.query.empty()){p.query.clear();p.filter();}
            else p.close();
        } else if(w==VK_BACK){
            if(!p.query.empty()){p.query.pop_back();p.filter();}
        } else if(w==VK_RETURN && !p.ids.empty()){
            auto s=lookup(p.ids[std::max(0,p.hot)]);
            if(!s || !tile(p.ids[std::max(0,p.hot)])) return 0;
            if(!p.pinned && p.timing.after) p.close();
            openItem(*s);
        } else if(w>=VK_LEFT && w<=VK_DOWN && !p.ids.empty()){
            int delta=w==VK_LEFT?-1:w==VK_RIGHT?1:w==VK_UP?-p.cols:p.cols;
            p.hot=std::clamp(p.hot<0?0:p.hot+delta,0,int(p.ids.size())-1);
            while(p.hot>=0 && p.hot<int(p.ids.size()) && !tile(p.ids[p.hot])) p.hot+=delta<0?-1:1;
            if(p.hot<0 || p.hot>=int(p.ids.size())){p.hot=-1;return 0;}
            if(p.hot<p.offset || p.hot>=p.offset+p.rows*p.cols) p.offset=p.hot/p.cols*p.cols;
            p.loadPage();InvalidateRect(h,nullptr,FALSE);
        } else {
            // Tray::run dispatches messages directly. Translate only focused drawer input.
            MSG key{};key.hwnd=h;key.message=msg;key.wParam=w;key.lParam=l;TranslateMessage(&key);
        }
        return 0;
    }
    case WM_CLOSE: p.close();return 0;
    case WM_EXITSIZEMOVE:{
        auto d=config.find(p.group);
        if(d && p.pinned && d->remember && !d->locked){
            p.capturePosition();saveLayout();
        }
        return 0;
    }
    case WM_MOUSEWHEEL:{
        ScreenToClient(h,&pt);
        int hit=p.hit(pt),delta=GET_WHEEL_DELTA_WPARAM(w);
        if(hit>=0 && tile(p.ids[hit])){
            auto& s=*lookup(p.ids[hit]);
            if(Tools::index(s.action)==1 && s.wheel){
                p.wheelDelta+=delta;
                while(abs(p.wheelDelta)>=120){
                    Tools::control(1,p.wheelDelta>0?Bridge::Louder:Bridge::Quieter);
                    p.wheelDelta+=p.wheelDelta>0?-120:120;
                }
                return 0;
            }
        }
        p.scroll(delta>0?-1:1);return 0;
    }
    case WM_MOUSEMOVE:{
        int i=p.hit(pt);
        if(p.down>=0 && (abs(pt.x-p.press.x)>4 || abs(pt.y-p.press.y)>4)) p.drag=true;
        if(i!=p.hot){p.hot=i;p.wheelDelta=0;p.updateTip();InvalidateRect(h,nullptr,FALSE);}
        return 0;
    }
    case WM_CAPTURECHANGED: p.down=-1;p.drag=false;return 0;
    case WM_LBUTTONDOWN:
        SetFocus(h);
        if(pt.y>=p.height-p.bar){
            if(pt.x>=p.width-p.bar) p.close();
            else if(pt.x>=p.width-3*p.bar) p.pin();
            else if(p.pinned && !config.find(p.group)->locked) SendMessageW(h,WM_NCLBUTTONDOWN,HTCAPTION,0);
            return 0;
        }
        p.down=p.hit(pt);p.press=pt;
        if(p.down>=0) SetCapture(h);
        return 0;
    case WM_LBUTTONUP: case WM_RBUTTONUP: case WM_MBUTTONUP:{
        int i=p.hit(pt),from=p.down;bool drag=p.drag;
        if(GetCapture()==h) ReleaseCapture();
        if(i<0 || (msg==WM_LBUTTONUP && from<0)) return 0;
        if(p.ids[i]&headerBit){
            auto& sec=config.find(p.group)->sections[(p.ids[i]&~headerBit)-1];
            if(msg==WM_LBUTTONUP && !sec.name.empty()){
                sec.collapsed=!sec.collapsed;saveLayout();p.filter();
            }
            return 0;
        }
        if(from>=0 && !tile(p.ids[from])) return 0;
        auto& s=*lookup(p.ids[i]);
        if(drag && msg==WM_LBUTTONUP){
            if(i!=from && !config.find(p.group)->alpha && p.query.empty()){
                auto groupId=p.group,old=p.ids[from],target=p.ids[i];
                RECT r;GetWindowRect(h,&r);bool keep=p.pinned;
                lookup(old)->section=s.section;p.close();reorder(old,target);commit();panel.show(groupId,false);
                if(keep && panel.h){panel.pin();SetWindowPos(panel.h,nullptr,r.left,r.top,0,0,SWP_NOSIZE|SWP_NOZORDER);}
            }
            return 0;
        }
        if(msg==WM_LBUTTONUP && i!=from) return 0;
        if(!p.pinned && (msg!=WM_LBUTTONUP || p.timing.after)) p.close();
        busy=true;
        if(msg==WM_RBUTTONUP) menu(s);
        else if(msg==WM_MBUTTONUP) middle(s);
        else openItem(s);
        busy=false;return 0;
    }
    }
    return DefWindowProcW(h,msg,w,l);
}
