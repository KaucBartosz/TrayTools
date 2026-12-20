#pragma once
#include <windows.h>

namespace Artwork {
constexpr LPCWSTR names[]={L"Headphones",L"Two waves",L"One wave",L"Outline",
    L"Speaker",L"Megaphone",L"Cabinet",L"Stereo",L"Driver",L"Soundbar",L"Monitor"};
constexpr unsigned count=ARRAYSIZE(names);
HICON cache[count][8]{};

// Use the alpha channel of the bundled artwork for both tray states.
HBITMAP bitmap(unsigned style,bool active,int n,bool muted=false,bool calls=false) {
    if (style>=count) return nullptr;
    BITMAPINFO info{};
    info.bmiHeader={sizeof(BITMAPINFOHEADER),n,-n,1,32,BI_RGB,0,0,0,0,0};
    DWORD* pixels=nullptr;
    auto bmp=CreateDIBSection(nullptr,&info,DIB_RGB_COLORS,(void**)&pixels,nullptr,0);
    if (!bmp) return nullptr;
    if (style) {
        auto icon=(HICON)LoadImageW(GetModuleHandleW(nullptr),MAKEINTRESOURCEW(100+style),
                                    IMAGE_ICON,n,n,LR_DEFAULTCOLOR);
        auto dc=CreateCompatibleDC(nullptr);
        auto old=SelectObject(dc,bmp);
        ZeroMemory(pixels,n*n*sizeof(DWORD));
        bool ok=icon && old && DrawIconEx(dc,0,0,icon,n,n,0,nullptr,DI_NORMAL);
        SelectObject(dc,old);
        DeleteDC(dc);
        if (icon) DestroyIcon(icon);
        if (!ok) { DeleteObject(bmp); return nullptr; }
        GdiFlush();
    }
    for (int y=0;y<n;y++) for (int x=0;x<n;x++) {
        DWORD alpha=0;
        if (style) alpha=pixels[y*n+x]>>24;
        else {
            // The original headphones silhouette, sampled at 4x resolution.
            int hits=0;
            for (int a=0;a<4;a++) for (int b=0;b<4;b++) {
                double u=(x+(a+.5)/4)*32/n-16,v=(y+(b+.5)/4)*32/n-16;
                double d=u*u+v*v;
                hits+=(v<0 && d>=100 && d<=196) || (v>=-1 && v<12 && u*u>=36 && u*u<=196);
            }
            alpha=hits*255/16;
        }
        pixels[y*n+x]=(alpha<<24) | ((active?48:182)*alpha/255<<16) |
                      ((active?232:191)*alpha/255<<8) | ((active?174:205)*alpha/255);
    }
    for (int y=0;y<n;y++) for (int x=0;x<n;x++) {
        int d=abs(x+y-n+1);
        if (muted && d<=n/7) pixels[y*n+x]=d<=n/14?0xffff6969:0;
        int dx=x-3*n/4,dy=y-3*n/4,r=dx*dx+dy*dy;
        if (calls && r<=n*n/24) pixels[y*n+x]=r<=n*n/56?0xff67baff:0;
    }
    return bmp;
}

HICON get(unsigned style,bool active,bool muted=false,bool calls=false) {
    if (style>=count) return nullptr;
    auto& h=cache[style][active+2*muted+4*calls];
    if (!h) {
        constexpr int n=32;
        BYTE mask[n*n/8]{};
        ICONINFO ii{TRUE,0,0,CreateBitmap(n,n,1,1,mask),bitmap(style,active,n,muted,calls)};
        if (ii.hbmColor && ii.hbmMask) h=CreateIconIndirect(&ii);
        DeleteObject(ii.hbmMask);
        DeleteObject(ii.hbmColor);
    }
    return h;
}

struct Picker {
    HBITMAP previews[count]{};
    HMENU create(unsigned selected,UINT first) {
        HMENU m=CreatePopupMenu();
        for (unsigned i=0;i<count;i++) {
            AppendMenuW(m,selected==i?MF_CHECKED:0,first+i,names[i]);
            previews[i]=bitmap(i,true,GetSystemMetrics(SM_CXSMICON));
            MENUITEMINFOW item{};
            item.cbSize=sizeof(item);
            item.fMask=MIIM_BITMAP;
            item.hbmpItem=previews[i];
            SetMenuItemInfoW(m,first+i,FALSE,&item);
        }
        return m;
    }
    ~Picker() { for (auto bmp:previews) if (bmp) DeleteObject(bmp); }
};
void clear() {
    for (auto& pair:cache) for (auto& h:pair) {
        if (h) DestroyIcon(h);
        h=nullptr;
    }
}
}
