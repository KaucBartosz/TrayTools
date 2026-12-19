#pragma once
#include "Options.h"
HWND activeEditor=nullptr;
struct Editor {
    Shortcut s;
    bool manualName,manualIcon,setting=false;
    UINT token=0;
    HICON native=nullptr;
    int selected;
    explicit Editor(const Shortcut& item):s(item),manualName(item.id!=0 || !item.name.empty()),
        manualIcon(manualName),selected(s.icon>=original?47:s.icon){}
    ~Editor(){ if(native) DestroyIcon(native); }

    void update(HWND h){
        bool use=s.icon>=original;
        wstring caption=L"Icon   /   ";
        caption+=s.icon==customIcon?L"Custom":use?L"Original":art[selected].name;
        SetDlgItemTextW(h,14,caption.c_str());
        wchar_t label[32]; swprintf(label,32,L"Color   /   #%06lX",s.rgb);
        SetDlgItemTextW(h,16,use?L"Original colors":label);
        EnableWindow(GetDlgItem(h,17),!use);
        CheckDlgButton(h,15,s.icon==original?BST_CHECKED:BST_UNCHECKED);
        for(int i=200;i<212;i++) EnableWindow(GetDlgItem(h,i),!use);
        RedrawWindow(h,nullptr,nullptr,RDW_INVALIDATE|RDW_ALLCHILDREN);
    }
    void suggest(HWND h,const Target& t){
        SetDlgItemTextW(h,12,t?t.type.c_str():L"Paste a path, drop a file or enter an HTTP(S) URL.");
        if(!manualName){
            setting=true;
            SetDlgItemTextW(h,13,t.label.substr(0,120).c_str());
            setting=false;
        }
        EnableWindow(GetDlgItem(h,22),executable(t));
        EnableWindow(GetDlgItem(h,15),!t.web);
        if(t.web && s.icon==original) s.icon=selected=32;
        if(!manualIcon && t) selected=s.icon=t.icon;
        update(h);
    }
    void changed(HWND h){
        token=++serial;
        if(native){ DestroyIcon(native); native=nullptr; }
        s.target=clean(field(h,10));
        auto t=identify(s.target);
        suggest(h,t);
        KillTimer(h,1);
        if(t && !t.web) SetTimer(h,1,250,nullptr);
    }
    void draw(HWND h,DRAWITEMSTRUCT& d){
        int id=d.CtlID;
        RECT r=d.rcItem;
        bool preview=id==18,swatch=id>=200;
        bool chosen=swatch?s.icon!=original && colors[id-200]==s.rgb:id==100+s.icon;
        FillRect(d.hDC,&r,GetSysColorBrush(chosen || (d.itemState&ODS_SELECTED)?COLOR_HIGHLIGHT:COLOR_BTNFACE));
        InflateRect(&r,-2,-2);
        if(swatch){
            HBRUSH b=CreateSolidBrush(colorRef(colors[id-200]));
            FillRect(d.hDC,&r,b); DeleteObject(b);
        } else {
            int n=std::min<int>(r.bottom-r.top,GetSystemMetrics(SM_CXSMICON)*(preview?1:2));
            bool use=preview && s.icon==original && native;
            auto icon=use?native:preview && s.icon==customIcon?iconFor(s,n):artwork(preview?selected:id-100,s.rgb,n);
            DrawIconEx(d.hDC,preview?r.left:(r.right+r.left-n)/2,(r.bottom+r.top-n)/2,icon,n,n,0,nullptr,DI_NORMAL);
            if(!use) DestroyIcon(icon);
            if(preview){
                r.left+=n+6;
                SetBkMode(d.hDC,TRANSPARENT);
                SetTextColor(d.hDC,GetSysColor(COLOR_BTNTEXT));
                DrawTextW(d.hDC,field(h,13).c_str(),-1,&r,DT_SINGLELINE|DT_VCENTER|DT_END_ELLIPSIS|DT_NOPREFIX);
            }
        }
        if(d.itemState&ODS_FOCUS) DrawFocusRect(d.hDC,&d.rcItem);
    }
    void command(HWND h,int id,int event){
        if(id==10 && event==EN_CHANGE) changed(h);
        if(id==13 && event==EN_CHANGE){
            if(!setting) manualName=!field(h,13).empty();
            InvalidateRect(GetDlgItem(h,18),nullptr,TRUE);
        }
        if(event!=BN_CLICKED) return;
        if(id==IDCANCEL){ EndDialog(h,0); return; }
        if(id==11){ browse(h); return; }
        if(id==19){ start(h,Action::Open,s.target,0,s.launch); return; }
        if(id==22) DialogBoxParamW(nullptr,MAKEINTRESOURCEW(2),h,advanced,(LPARAM)&s.launch);
        if(id==21 && chooseIcon(h,s)) manualIcon=true;
        if(id==IDOK){
            s.name=trim(field(h,13));
            if(!identify(s.target) || s.name.empty()){
                MessageBoxW(h,L"Enter a full path or HTTP(S) URL and a name.",L"TrayShortcut",MB_ICONWARNING);
                return;
            }
            int location=choice(h,20);
            s.group=location>0?drawers[location-1].id:0;
            if(!executable(identify(s.target))) s.launch={};
            if(s.icon!=customIcon) s.pixels.clear();
            EndDialog(h,1);
            return;
        }
        if(id>=100 && id<148){ manualIcon=true; selected=s.icon=id-100; }
        if(id>=200 && id<212) s.rgb=colors[id-200];
        if(id==15){
            manualIcon=true;
            s.icon=IsDlgButtonChecked(h,15)?original:selected;
            if(s.icon==original && !native) start(h,Action::Icon,s.target,token);
        }
        if(id==17){
            static COLORREF custom[16]{};
            CHOOSECOLORW c{};
            c.lStructSize=sizeof(c); c.hwndOwner=h; c.rgbResult=colorRef(s.rgb);
            c.lpCustColors=custom; c.Flags=CC_RGBINIT|CC_FULLOPEN;
            if(ChooseColorW(&c)) s.rgb=colorRef(c.rgbResult);
        }
        update(h);
    }
};
INT_PTR CALLBACK dialog(HWND h,UINT msg,WPARAM w,LPARAM l){
    auto e=(Editor*)GetWindowLongPtrW(h,DWLP_USER);
    if(msg==WM_INITDIALOG){
        activeEditor=h;
        e=(Editor*)l;
        SetWindowLongPtrW(h,DWLP_USER,l);
        SetWindowTextW(h,e->manualName?L"Edit shortcut  -  TrayShortcut":L"Add shortcut  -  TrayShortcut");
        SendDlgItemMessageW(h,10,EM_SETLIMITTEXT,32767,0);
        SendDlgItemMessageW(h,13,EM_SETLIMITTEXT,120,0);
        SetDlgItemTextW(h,13,e->s.name.c_str());
        addChoice(h,20,L"System tray");
        int location=0;
        for(size_t i=0;i<drawers.size();i++){
            addChoice(h,20,drawers[i].name.c_str());
            if(e->s.group==drawers[i].id) location=int(i)+1;
        }
        selectChoice(h,20,location);
        auto path=e->s.target;
        SetDlgItemTextW(h,10,path.c_str());
        e->changed(h);
        DragAcceptFiles(h,TRUE);
        DragAcceptFiles(GetDlgItem(h,10),FALSE);
        return TRUE;
    }
    if(!e) return FALSE;
    switch(msg){
    case WM_DESTROY: activeEditor=nullptr; return FALSE;
    case WM_TIMER:
        KillTimer(h,1);
        start(h,Action::Preview,e->s.target,e->token);
        if(e->s.icon==original) start(h,Action::Icon,e->s.target,e->token);
        return TRUE;
    case WM_DROPFILES:{
        HDROP drop=(HDROP)w;
        std::vector<wchar_t> path(32768);
        if(DragQueryFileW(drop,0,path.data(),DWORD(path.size()))) SetDlgItemTextW(h,10,path.data());
        DragFinish(drop);
        return TRUE;
    }
    case WM_DRAWITEM: e->draw(h,*(DRAWITEMSTRUCT*)l); return TRUE;
    case WM_COMMAND: e->command(h,LOWORD(w),HIWORD(w)); return TRUE;
    }
    return FALSE;
}
