#pragma once
#include <commdlg.h>
#include <initializer_list>
#include "Icons.h"
#include "Gallery.h"

namespace Look {
HWND dialog;
bool filling;
int preview;
HICON previewFrames[frames];
void clearPreview() {
    for(auto& icon:previewFrames) {
        if(icon) DestroyIcon(icon);
        icon=nullptr;
    }
}
constexpr int gains[]={10,25,50,75,100};
void add(int id,LPCWSTR text) { SendDlgItemMessageW(dialog,id,CB_ADDSTRING,0,(LPARAM)text); }
void select(int id,int item) { SendDlgItemMessageW(dialog,id,CB_SETCURSEL,item,0); }
void enable(int id,bool on) { EnableWindow(GetDlgItem(dialog,id),on); }
void fillEffect() {
    bool editable=!fixedColors(effects[cfg.effect]);
    auto p=effectColors();
    for(int id:{53,54,63,64,86,91,92}) enable(id,editable);
    CheckDlgButton(dialog,86,editable && p.transparent);
    for(int i=0;i<2;i++) {
        wchar_t hex[9]{};
        if(editable) StringCchPrintfW(hex,9,L"#%06lX",i?p.bg:p.fg);
        SetDlgItemTextW(dialog,53+i,hex);
    }
}
void fill(int themeIndex=-1) {
    filling=true;
    cfg.themeId=themeIndex<0?int(ARRAYSIZE(themes)):themeIndex;
    select(10,cfg.themeId);
    select(11,cfg.mode);
    int palette=ARRAYSIZE(palettes);
    for(int i=0;i<int(ARRAYSIZE(palettes));i++)
        if(cfg.rgb[0]==palettes[i].play && cfg.rgb[1]==palettes[i].pause) palette=i;
    select(12,palette);
    select(13,cfg.color); SetDlgItemTextW(dialog,14,animations[cfg.effect]); select(15,cfg.options().source);
    select(16,cfg.options().fps-5); select(17,(cfg.bars-3)/2);
    for(int i=0;i<5;i++) if(gains[i]==cfg.options().gain) select(18,i);
    int flags[]={cfg.linked,cfg.idle,cfg.hide,cfg.animate,cfg.rounded,cfg.details};
    for(int i=0;i<6;i++) CheckDlgButton(dialog,80+i,flags[i]);
    for(int i=0;i<3;i++) {
        select(20+i,cfg.shape[i]);
        CheckDlgButton(dialog,40+i,cfg.tint[i]);
        enable(40+i,cfg.shape[i]==Custom);
        wchar_t hex[9];
        StringCchPrintfW(hex,9,L"#%06lX",cfg.rgb[i==1 && cfg.linked?0:i]);
        SetDlgItemTextW(dialog,50+i,hex);
        enable(50+i,!cfg.color && !(i==1 && cfg.linked));
        enable(60+i,!cfg.color && !(i==1 && cfg.linked));
    }
    environment();
    fillEffect();
    auto& o=cfg.options();
    int shape=effects[cfg.effect];
    bool audio=supportsAudio(shape);
    SendDlgItemMessageW(dialog,19,CB_RESETCONTENT,0,0);
    add(19,L"Original"); add(19,L"Rainbow");
    if(audio) add(19,L"Color sync");
    select(19,o.hue); select(23,o.band);
    CheckDlgButton(dialog,87,o.favorite);
    CheckDlgButton(dialog,88,o.beat);
    CheckDlgButton(dialog,89,o.speed);
    CheckDlgButton(dialog,93,cfg.shuffle);
    enable(23,o.source==2 && (shape>=Zombie || (!cfg.effect && o.hue==2)));
    enable(88,shape>=Zombie && o.source);
    enable(89,shape>=Zombie && o.source);
    enable(19,shape!=RainbowBunny);
    gallery.refresh(dialog);
    enable(15,audio); enable(18,audio && cfg.options().source);
    enable(17,!cfg.effect); enable(84,!cfg.effect && cfg.bars<7);
    filling=false;
}
bool parse(LPCWSTR s,DWORD& rgb) {
    if(*s=='#') s++;
    if(wcslen(s)!=6) return false;
    for(int i=0;i<6;i++) if(!iswxdigit(s[i])) return false;
    rgb=wcstoul(s,nullptr,16);
    return true;
}
bool readHex(int i) {
    wchar_t text[10]{};
    GetDlgItemTextW(dialog,50+i,text,10);
    if(i<3) return parse(text,cfg.rgb[i]);
    auto p=effectColors();
    DWORD value;
    if(!parse(text,value)) return false;
    DWORD& target=i==3?p.fg:p.bg;
    if(value!=target) {
        target=value;
        p.custom=1;
        if(i==4) p.transparent=0;
        cfg.paint[cfg.effect]=p;
        CheckDlgButton(dialog,86,p.transparent);
    }
    return true;
}
DWORD reverseRGB(DWORD rgb) { return RGB(GetBValue(rgb),GetGValue(rgb),GetRValue(rgb)); }
bool browse(int i) {
    wchar_t file[MAX_PATH]{};
    OPENFILENAMEW o{};
    o.lStructSize=sizeof(o); o.hwndOwner=dialog;
    o.lpstrFilter=L"Images (*.png, *.ico)\0*.png;*.ico\0";
    o.lpstrFile=file; o.nMaxFile=MAX_PATH; o.Flags=OFN_FILEMUSTEXIST|OFN_NOCHANGEDIR;
    if(!GetOpenFileNameW(&o)) return false;
    HICON icon=imported(file,16,false,0,100);
    if(!icon) { MessageBoxW(dialog,L"Cannot read this image.",L"Appearance",MB_ICONWARNING); return false; }
    DestroyIcon(icon);
    StringCchCopyW(cfg.file[i],MAX_PATH,file);
    cfg.shape[i]=Custom;
    return true;
}
void paint(DRAWITEMSTRUCT& d) {
    int id=d.CtlID;
    bool swatch=id<70,playing=id==73;
    int slot=playing?slotFor(4,true):id%10;
    auto p=effectColors();
    DWORD rgb=id==63?p.fg:id==64?p.bg:swatch?color(slot):0;
    auto brush=CreateSolidBrush(!swatch?0x302820:id>=63 && fixedColors(effects[cfg.effect])?
        GetSysColor(COLOR_BTNFACE):reverseRGB(rgb));
    FillRect(d.hDC,&d.rcItem,brush);
    DeleteObject(brush);
    if(swatch) {
        DrawEdge(d.hDC,&d.rcItem,d.itemState&ODS_SELECTED?EDGE_SUNKEN:EDGE_RAISED,BF_RECT);
        if(d.itemState&ODS_FOCUS) DrawFocusRect(d.hDC,&d.rcItem);
        return;
    }
    int frame=playing && cfg.mode==2 && cfg.animate && motion?preview:0;
    int shape=playing?shapeFor(4,true):cfg.shape[slot];
    bool livePreview=playing && running && supportsAudio(shape) && dynamicIcon;
    bool cacheFrame=playing && shape!=BadApple && !livePreview;
    bool breathe=playing && cfg.mode==2 && cfg.effect==6;
    if(cacheFrame) frame=cachedFrame(shape,frame,breathe);
    if(shape==BadApple) frame=cfg.animate && motion?movieFrame(clock.elapsed(),clock.frequency):60;
    HICON h=livePreview?dynamicIcon:cacheFrame?previewFrames[frame]:nullptr;
    if(!h) h=render(slot,shape,frame,false,breathe,playing && cfg.mode==2);
    if(h) {
        int n=GetSystemMetrics(SM_CXSMICON);
        DrawIconEx(d.hDC,(d.rcItem.right-n)/2,(d.rcItem.bottom-n)/2,h,n,n,0,nullptr,DI_NORMAL);
        if(cacheFrame) previewFrames[frame]=h;
        else if(!livePreview) DestroyIcon(h);
    }
}
void update() {
    clearPreview();
    rebuild();
    KillTimer(dialog,1);
    KillTimer(dialog,2);
    if(cfg.animate && motion) {
        SetTimer(dialog,2,80,nullptr);
        if(cfg.mode==2) SetTimer(dialog,1,1000/cfg.options().fps,nullptr);
    }
    for(int id=60;id<=73;id++) if(id<=64 || id>=70) InvalidateRect(GetDlgItem(dialog,id),nullptr,FALSE);
}
INT_PTR CALLBACK settings(HWND h,UINT msg,WPARAM w,LPARAM l) {
    if(msg==WM_INITDIALOG) {
        dialog=h;
        for(auto s:themes) add(10,s);
        add(10,L"Custom");
        for(auto s:modes) add(11,s);
        for(auto p:palettes) add(12,p.name);
        add(12,L"Custom");
        for(auto s:colors) add(13,s);
        gallery={};
        for(auto s:categories) add(94,s);
        select(94,0);
        gallery.page=cfg.effect/pageSize;
        for(auto s:{L"Bass",L"Mid",L"Treble"}) add(23,s);
        for(auto s:sources) add(15,s);
        wchar_t label[16];
        for(int i=5;i<=15;i++) { StringCchPrintfW(label,16,L"%d fps",i); add(16,label); }
        for(int i=3;i<=7;i+=2) { StringCchPrintfW(label,16,L"%d",i); add(17,label); }
        for(int i:gains) { StringCchPrintfW(label,16,L"%d",i); add(18,label); }
        for(int i=0;i<3;i++) {
            for(auto s:shapes) add(20+i,s);
            SendDlgItemMessageW(h,50+i,EM_SETLIMITTEXT,7,0);
        }
        for(int id:{53,54}) SendDlgItemMessageW(h,id,EM_SETLIMITTEXT,7,0);
        fill(cfg.themeId); update(); return TRUE;
    }
    if(msg==WM_DESTROY) { clearPreview(); return TRUE; }
    if(msg==WM_DRAWITEM) {
        auto& item=*(DRAWITEMSTRUCT*)l;
        if(w>=300 && w<300+pageSize) gallery.paintTile(item);
        else paint(item);
        return TRUE;
    }
    if(msg==WM_TIMER && w==2) {
        for(int j=0;j<pageSize && gallery.at(j)>=0;j++) InvalidateRect(GetDlgItem(h,300+j),nullptr,FALSE);
        return TRUE;
    }
    if(msg==WM_TIMER && w==1) {
        // DialogBox runs a nested loop, so keep the tray moving with the preview.
        if(running && clock.timer) draw(true);
        preview=(preview+1)%frames;
        InvalidateRect(GetDlgItem(h,73),nullptr,FALSE);
        return TRUE;
    }
    if(msg==WM_CLOSE) { EndDialog(h,IDCANCEL); return TRUE; }
    if(msg!=WM_COMMAND || filling) return FALSE;
    int id=LOWORD(w),event=HIWORD(w),i=id%10;
    if(id==IDCANCEL) { EndDialog(h,id); return TRUE; }
    if(id==IDOK) {
        for(int j=0;j<5;j++) if(IsWindowEnabled(GetDlgItem(h,50+j)) && !readHex(j)) {
            MessageBoxW(h,L"Enter six hexadecimal digits, e.g. #39CC99.",L"Appearance",MB_ICONWARNING);
            SetFocus(GetDlgItem(h,50+j)); return TRUE;
        }
        if(save()) EndDialog(h,id);
        else MessageBoxW(h,L"Could not save settings.",L"Appearance",MB_ICONWARNING);
        return TRUE;
    }
    int themeIndex=-1;
    if(id>=50 && id<=54 && event==EN_CHANGE) {
        if(readHex(i)) {
            if(i>=3) {
                cfg.mode=2;
                select(11,2);
                update();
                return TRUE;
            }
            cfg.themeId=ARRAYSIZE(themes);
            select(10,cfg.themeId); select(12,ARRAYSIZE(palettes));
            if(!i && cfg.linked) {
                filling=true;
                wchar_t hex[9]; StringCchPrintfW(hex,9,L"#%06lX",cfg.rgb[0]);
                SetDlgItemTextW(h,51,hex); filling=false;
            }
            filling=true; fillEffect(); filling=false;
            update();
        }
        return TRUE;
    }
    if(id==94 && event==CBN_SELCHANGE) {
        gallery.category=SendDlgItemMessageW(h,94,CB_GETCURSEL,0,0);
        gallery.page=0; gallery.refresh(h); return TRUE;
    }
    if((id==97 || id==98) && event==BN_CLICKED) {
        gallery.page+=id==98?1:-1;
        if(gallery.page<0) gallery.page=0;
        gallery.refresh(h); return TRUE;
    }
    if(id>=10 && id<=23 && event==CBN_SELCHANGE) {
        int n=SendDlgItemMessageW(h,id,CB_GETCURSEL,0,0);
        if(n<0) return TRUE;
        switch(id) {
        case 10: if(n<int(ARRAYSIZE(themes))) theme(themeIndex=n); break;
        case 11: cfg.mode=n; break;
        case 12: if(n<int(ARRAYSIZE(palettes))) {
            cfg.rgb[0]=palettes[n].play; cfg.rgb[1]=palettes[n].pause; cfg.color=cfg.linked=0;
        } break;
        case 13: cfg.color=n; break;
        case 19: cfg.options().hue=n; if(n==2 && !cfg.options().source) cfg.options().source=1; break;
        case 23: cfg.options().band=n; break;
        case 15:
            cfg.options().source=n;
            if(!n && cfg.options().hue==2) cfg.options().hue=0;
            break;
        case 16: cfg.options().fps=n+5; break;
        case 17: cfg.bars=3+2*n; break;
        case 18: cfg.options().gain=gains[n]; break;
        default: if(n==Custom && !*cfg.file[i]) browse(i); else cfg.shape[i]=n;
        }
    } else if(event==BN_CLICKED) {
        if(id>=300 && id<300+pageSize) {
            int index=gallery.at(id-300);
            if(index<0) return TRUE;
            cfg.effect=index; cfg.mode=2;
        } else if(id==87) cfg.options().favorite=IsDlgButtonChecked(h,id);
        else if(id==88) cfg.options().beat=IsDlgButtonChecked(h,id);
        else if(id==89) cfg.options().speed=IsDlgButtonChecked(h,id);
        else if(id==93) cfg.shuffle=IsDlgButtonChecked(h,id);
        else if(id==90) { cfg=Settings{}; themeIndex=0; gallery={}; select(94,0); }
        else if(id>=30 && id<=32) { if(!browse(i)) return TRUE; }
        else if(id>=40 && id<=42) cfg.tint[i]=IsDlgButtonChecked(h,id);
        else if(id==91 || id==92 || id==86) {
            auto p=effectColors();
            p.custom=1;
            if(id==91) { DWORD tmp=p.fg; p.fg=p.bg; p.bg=tmp; }
            if(id==92) p=EffectColors{};
            if(id==86) p.transparent=IsDlgButtonChecked(h,86);
            cfg.paint[cfg.effect]=p;
            cfg.mode=2;
        } else if(id>=60 && id<=64) {
            static COLORREF custom[16]{};
            CHOOSECOLORW c{};
            c.lStructSize=sizeof(c); c.hwndOwner=h; c.lpCustColors=custom;
            auto p=effectColors();
            c.rgbResult=reverseRGB(i==3?p.fg:i==4?p.bg:cfg.rgb[i]); c.Flags=CC_FULLOPEN|CC_RGBINIT;
            if(!ChooseColorW(&c)) return TRUE;
            if(i<3) cfg.rgb[i]=reverseRGB(c.rgbResult);
            else {
                if(i==3) p.fg=reverseRGB(c.rgbResult);
                else { p.bg=reverseRGB(c.rgbResult); p.transparent=0; }
                p.custom=1;
                cfg.paint[cfg.effect]=p;
                cfg.mode=2;
            }
        } else if(id>=80 && id<=85) {
            int* flags[]={&cfg.linked,&cfg.idle,&cfg.hide,&cfg.animate,&cfg.rounded,&cfg.details};
            *flags[i]=IsDlgButtonChecked(h,id);
        } else return FALSE;
    } else return FALSE;
    if(id==10) { gallery.category=0; select(94,0); gallery.page=cfg.effect/pageSize; }
    if(id==22 || id==32 || id==42 || id==62) cfg.idle=1;
    fill(themeIndex); update(); return TRUE;
}
void open() {
    if(dialog) { SetForegroundWindow(dialog); return; }
    Settings old=cfg;
    auto result=DialogBoxParamW(GetModuleHandleW(nullptr),MAKEINTRESOURCEW(200),Tray::hwnd,settings,0);
    dialog=nullptr;
    if(result!=IDOK) cfg=old;
    rebuild();
}
}
