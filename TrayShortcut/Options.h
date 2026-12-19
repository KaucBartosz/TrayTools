#pragma once
#include "Actions.h"
#include <gdiplus.h>

void addChoice(HWND h,int id,LPCWSTR title){
    SendDlgItemMessageW(h,id,CB_ADDSTRING,0,(LPARAM)title);
}
void selectChoice(HWND h,int id,int index){ SendDlgItemMessageW(h,id,CB_SETCURSEL,index,0); }
int choice(HWND h,int id){return int(SendDlgItemMessageW(h,id,CB_GETCURSEL,0,0));}
bool executable(const Target& t){return t.type==L"Application" || t.type==L"Script";}
INT_PTR CALLBACK advanced(HWND h,UINT msg,WPARAM w,LPARAM l){
    auto p=(Launch*)GetWindowLongPtrW(h,DWLP_USER);
    if(msg==WM_INITDIALOG){
        p=(Launch*)l; SetWindowLongPtrW(h,DWLP_USER,l);
        SetDlgItemTextW(h,30,p->args.c_str()); SetDlgItemTextW(h,31,p->dir.c_str());
        for(auto n:{L"Normal",L"Minimized",L"Maximized"}) addChoice(h,32,n);
        selectChoice(h,32,p->state); CheckDlgButton(h,33,p->admin);
        return TRUE;
    }
    if(msg!=WM_COMMAND) return FALSE;
    if(LOWORD(w)==IDCANCEL) EndDialog(h,0);
    if(LOWORD(w)==IDOK){
        auto dir=clean(field(h,31)); auto t=identify(dir);
        if(!dir.empty() && (!t || t.web)){
            MessageBoxW(h,L"Use an absolute directory path.",L"Launch options",MB_ICONWARNING); return TRUE;
        }
        *p={field(h,30),dir,choice(h,32),IsDlgButtonChecked(h,33)==BST_CHECKED};
        EndDialog(h,1);
    }
    return TRUE;
}
HICON iconFor(const Shortcut& s,int n){
    if(s.icon!=customIcon || s.pixels.size()!=side*side)
        return artwork(s.icon>=original?47:s.icon,s.rgb,n,!s.id);
    // Stored pixels are premultiplied BGRA, independent of the source file.
    BITMAPINFO b{};
    b.bmiHeader={40,side,-side,1,32,BI_RGB,0,0,0,0,0};
    void* bits=nullptr;
    auto bm=CreateDIBSection(nullptr,&b,DIB_RGB_COLORS,&bits,nullptr,0);
    BYTE mask[side*side/8]{};
    auto m=CreateBitmap(side,side,1,1,mask);
    HICON icon=nullptr;
    if(bm && m){
        memcpy(bits,s.pixels.data(),side*side*4);
        ICONINFO ii{TRUE,0,0,m,bm};
        icon=CreateIconIndirect(&ii);
    }
    DeleteObject(bm); DeleteObject(m);
    return icon;
}
bool raster(Shortcut& s,LPCWSTR path,HICON icon){
    Gdiplus::GdiplusStartupInput input;
    ULONG_PTR token;
    if(Gdiplus::GdiplusStartup(&token,&input,nullptr)!=Gdiplus::Ok) return false;
    bool ok=false;
    {
        std::unique_ptr<Gdiplus::Bitmap> src(icon?Gdiplus::Bitmap::FromHICON(icon):Gdiplus::Bitmap::FromFile(path));
        if(src && src->GetWidth() && src->GetHeight()){
            std::vector<DWORD> pixels(side*side);
            Gdiplus::Bitmap out(side,side,side*4,PixelFormat32bppPARGB,(BYTE*)pixels.data());
            Gdiplus::Graphics g(&out);
            double scale=double(side)/std::max(src->GetWidth(),src->GetHeight());
            int a=std::max(1,int(scale*src->GetWidth())),b=std::max(1,int(scale*src->GetHeight()));
            ok=g.DrawImage(src.get(),(side-a)/2,(side-b)/2,a,b)==Gdiplus::Ok;
            g.Flush(Gdiplus::FlushIntentionSync);
            if(ok){s.pixels=std::move(pixels);s.icon=customIcon;}
        }
    }
    Gdiplus::GdiplusShutdown(token);
    return ok;
}
bool chooseIcon(HWND h,Shortcut& s){
    wchar_t file[MAX_PATH]{};
    OPENFILENAMEW f{}; f.lStructSize=sizeof(f); f.hwndOwner=h;
    f.lpstrFilter=L"Icons and images\0*.png;*.ico;*.exe;*.dll\0";
    f.lpstrFile=file; f.nMaxFile=MAX_PATH; f.Flags=OFN_FILEMUSTEXIST|OFN_NOCHANGEDIR;
    if(!GetOpenFileNameW(&f)) return false;
    auto ext=wcsrchr(file,L'.');
    HICON icon=nullptr;
    bool png=ext && !_wcsicmp(ext,L".png");
    if(ext && !_wcsicmp(ext,L".ico"))
        icon=(HICON)LoadImageW(nullptr,file,IMAGE_ICON,side,side,LR_LOADFROMFILE);
    else if(!png){
        int index=0;
        if(PickIconDlg(h,file,MAX_PATH,&index)!=1) return false;
        ExtractIconExW(expand(file).c_str(),index,&icon,nullptr,1);
    }
    bool ok=(png || icon) && raster(s,file,icon);
    if(icon) DestroyIcon(icon);
    if(!ok) MessageBoxW(h,L"Cannot load this image.",L"TrayShortcut",MB_ICONERROR);
    return ok;
}
INT_PTR CALLBACK timingDialog(HWND h,UINT msg,WPARAM w,LPARAM l){
    auto p=(Timing*)GetWindowLongPtrW(h,DWLP_USER);
    if(msg==WM_INITDIALOG){
        p=(Timing*)l;SetWindowLongPtrW(h,DWLP_USER,l);
        for(int id:{60,61}) for(auto n:{0,100,200,350,500,1000,2000})
            addChoice(h,id,std::to_wstring(n).c_str());
    } else if(msg!=WM_COMMAND) return FALSE;
    if(msg==WM_INITDIALOG || LOWORD(w)==64){
        auto t=msg==WM_INITDIALOG?*p:Timing{};
        SetDlgItemInt(h,60,t.open,FALSE);SetDlgItemInt(h,61,t.close,FALSE);
        CheckDlgButton(h,62,t.autoClose);CheckDlgButton(h,63,t.after);return TRUE;
    }
    if(LOWORD(w)==IDCANCEL) EndDialog(h,0);
    if(LOWORD(w)==IDOK){
        for(int id:{60,61}){
            auto s=field(h,id);
            if(s.empty() || s.size()>5 || s.find_first_not_of(L"0123456789")!=wstring::npos || _wtoi(s.c_str())>60000){
                MessageBoxW(h,L"Enter 0 to 60000 milliseconds.",L"Drawer timing",MB_ICONWARNING);return TRUE;
            }
        }
        *p={GetDlgItemInt(h,60,nullptr,FALSE),GetDlgItemInt(h,61,nullptr,FALSE),
            IsDlgButtonChecked(h,62)!=0,IsDlgButtonChecked(h,63)!=0};
        EndDialog(h,1);
    }
    return TRUE;
}
INT_PTR CALLBACK drawerDialog(HWND h,UINT msg,WPARAM w,LPARAM l){
    auto d=(Drawer*)GetWindowLongPtrW(h,DWLP_USER);
    constexpr int cols[]={0,4,6,8};
    if(msg==WM_INITDIALOG){
        d=(Drawer*)l; SetWindowLongPtrW(h,DWLP_USER,l);
        SendDlgItemMessageW(h,40,EM_SETLIMITTEXT,120,0);
        SetDlgItemTextW(h,40,d->name.c_str());
        for(auto n:{L"20 px",L"28 px",L"36 px"}) addChoice(h,42,n);
        for(auto n:{L"Automatic",L"4",L"6",L"8"}) addChoice(h,43,n);
        selectChoice(h,42,(d->size-20)/8);
        for(int i=0;i<4;i++) if(cols[i]==d->cols) selectChoice(h,43,i);
        for(auto n:{L"Grid",L"List",L"Compact"}) addChoice(h,47,n);
        for(auto n:{L"System",L"Light",L"Dark"}) addChoice(h,48,n);
        selectChoice(h,47,d->layout);selectChoice(h,48,d->theme);
        SetDlgItemInt(h,49,d->gap,FALSE);
        CheckDlgButton(h,51,d->title);CheckDlgButton(h,52,d->alpha);CheckDlgButton(h,53,d->paths);
        CheckDlgButton(h,54,d->top);CheckDlgButton(h,55,d->inherit);
        CheckDlgButton(h,44,d->hover); CheckDlgButton(h,45,d->labels);
        SetDlgItemTextW(h,46,art[d->icon].name);
        return TRUE;
    }
    if(!d) return FALSE;
    if(msg==WM_DRAWITEM){
        auto& a=*(DRAWITEMSTRUCT*)l;
        int idx=int(a.CtlID)-300+48;
        FillRect(a.hDC,&a.rcItem,GetSysColorBrush(idx==d->icon?COLOR_HIGHLIGHT:COLOR_BTNFACE));
        int n=a.rcItem.bottom-4;
        auto ico=artwork(idx,d->rgb,n);
        DrawIconEx(a.hDC,(a.rcItem.right-n)/2,2,ico,n,n,0,nullptr,DI_NORMAL);
        DestroyIcon(ico); return TRUE;
    }
    if(msg!=WM_COMMAND || HIWORD(w)!=BN_CLICKED) return FALSE;
    int id=LOWORD(w);
    if(id==IDCANCEL){EndDialog(h,0);return TRUE;}
    if(id==56){
        auto t=d->inherit?config.defaults:d->timing;
        if(DialogBoxParamW(nullptr,MAKEINTRESOURCEW(5),h,timingDialog,(LPARAM)&t)==1){
            d->timing=t;d->inherit=false;CheckDlgButton(h,55,FALSE);
        }
        return TRUE;
    }
    if(id==55) d->inherit=IsDlgButtonChecked(h,55)!=0;
    if(id==IDOK){
        BOOL ok=FALSE;UINT gap=GetDlgItemInt(h,49,&ok,FALSE);
        if(!ok || gap>24){MessageBoxW(h,L"Spacing must be 0 to 24 pixels.",L"Drawer",MB_ICONWARNING);return TRUE;}
        d->gap=gap;d->layout=choice(h,47);d->theme=choice(h,48);
        d->title=IsDlgButtonChecked(h,51);d->alpha=IsDlgButtonChecked(h,52);d->paths=IsDlgButtonChecked(h,53);
        d->top=IsDlgButtonChecked(h,54);d->inherit=IsDlgButtonChecked(h,55);
        d->name=trim(field(h,40));
        if(d->name.empty()) return TRUE;
        d->size=20+8*choice(h,42); d->cols=cols[choice(h,43)];
        d->hover=IsDlgButtonChecked(h,44); d->labels=IsDlgButtonChecked(h,45);
        EndDialog(h,1); return TRUE;
    }
    if(id>=300 && id<308) d->icon=id-300+48;
    if(id==41){
        static COLORREF palette[16]{};
        CHOOSECOLORW c{}; c.lStructSize=sizeof(c); c.hwndOwner=h;
        c.lpCustColors=palette; c.Flags=CC_FULLOPEN|CC_RGBINIT; c.rgbResult=colorRef(d->rgb);
        if(ChooseColorW(&c)) d->rgb=colorRef(c.rgbResult);
    }
    SetDlgItemTextW(h,46,art[d->icon].name);
    RedrawWindow(h,nullptr,nullptr,RDW_INVALIDATE|RDW_ALLCHILDREN);
    return TRUE;
}
