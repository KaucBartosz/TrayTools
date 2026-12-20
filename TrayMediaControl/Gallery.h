#pragma once
namespace Look {
constexpr LPCWSTR categories[]={L"All animations",L"Favorites",L"Music visualizers",L"Performers",
    L"Nature and space",L"Characters",L"Seasonal",L"Classic",L"Audio responsive"};
constexpr int pageSize=12;
struct Gallery {
    int category=0,page=0,count=0,items[ARRAYSIZE(effects)]{};
    bool matches(int i) const {
        int shape=effects[i];
        switch(category) {
        case 1:return cfg.profiles[i].favorite;
        case 2:return shape>=Subwoofer && shape<=Starfield;
        case 3:return shape>=DancingSkeleton;
        case 4:return shape==Snow || shape==Fire || shape==CustomFire || shape==Lightning ||
            shape==Rain || shape==Portal || shape==Rocket || shape==Jellyfish || shape==Butterfly;
        case 5:return shape==RainbowBunny || shape==Zombie || shape==Ghost || shape==PixelCat || shape==SantaSleigh;
        case 6:return shape==Snow || shape==Zombie || shape==Pumpkin || shape==Ghost || shape==SantaSleigh || shape==Fireworks;
        case 7:return i<13;
        case 8:return supportsAudio(shape);
        default:return true;
        }
    }
    int at(int slot) const {
        int k=page*pageSize+slot;
        return k<count?items[k]:-1;
    }
    void refresh(HWND h,bool reveal=false) {
        count=0;
        for(int i=0;i<int(ARRAYSIZE(effects));i++) if(matches(i)) {
            if(reveal && i==cfg.effect) page=count/pageSize;
            items[count++]=i;
        }
        int last=count?(count-1)/pageSize:0;
        if(page>last) page=last;
        for(int j=0;j<pageSize;j++) {
            int i=at(j);
            HWND tile=GetDlgItem(h,300+j);
            if(i>=0) SetWindowTextW(tile,animations[i]);
            ShowWindow(tile,i>=0?SW_SHOWNA:SW_HIDE);
            InvalidateRect(tile,nullptr,FALSE);
        }
        ShowWindow(GetDlgItem(h,96),count?SW_HIDE:SW_SHOWNA);
        EnableWindow(GetDlgItem(h,97),page>0);
        EnableWindow(GetDlgItem(h,98),page<last);
        wchar_t label[40];
        StringCchPrintfW(label,40,L"%d animations",count);
        SetDlgItemTextW(h,95,label);
        StringCchPrintfW(label,40,L"Page %d of %d",page+1,last+1);
        SetDlgItemTextW(h,99,label);
    }
    void paintTile(DRAWITEMSTRUCT& d) const {
        int i=at(d.CtlID-300);
        if(i<0) return;
        auto dc=d.hDC;
        RECT r=d.rcItem;
        bool active=i==cfg.effect && cfg.mode==2;
        auto brush=(HBRUSH)GetStockObject(DC_BRUSH);
        SetDCBrushColor(dc,active?RGB(25,70,85):RGB(27,34,49));
        FillRect(dc,&r,brush);
        if(active || (d.itemState&ODS_FOCUS)) {
            SetDCBrushColor(dc,active?RGB(32,205,170):RGB(164,184,208));
            FrameRect(dc,&r,brush);
        }
        int shape=effects[i];
        ULONGLONG ms=motion && cfg.animate?GetTickCount64():0;
        int f=int(ms*cfg.profiles[i].fps/1000%frames);
        if(shape==BadApple) f=ms?movieFrame(ms,1000):60;
        bool playing=active && running && supportsAudio(shape) && dynamicIcon;
        auto icon=playing?dynamicIcon:render(1,shape<0?cfg.shape[1]:shape,f,false,shape<0,true,i);
        int n=r.bottom*55/100;
        if(icon) {
            DrawIconEx(dc,(r.right-n)/2,r.bottom/10,icon,n,n,0,nullptr,DI_NORMAL);
            if(!playing) DestroyIcon(icon);
        }
        SetBkMode(dc,TRANSPARENT);
        if(cfg.profiles[i].favorite) {
            SetTextColor(dc,RGB(255,209,87));
            TextOutW(dc,5,3,L"\x2605",1);
        }
        SetTextColor(dc,active?RGB(121,255,225):RGB(238,242,252));
        r.top=r.bottom*67/100; r.left+=2; r.right-=2;
        DrawTextW(dc,animations[i],-1,&r,DT_SINGLELINE|DT_CENTER|DT_VCENTER|DT_END_ELLIPSIS);
    }
} gallery;
}
