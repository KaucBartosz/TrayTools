#pragma once
#include <algorithm>
#include <cmath>
#include <windows.h>
#include <shellscalingapi.h>

inline int dpiAt(POINT p) {
    UINT x=96,y=96;
    GetDpiForMonitor(MonitorFromPoint(p,MONITOR_DEFAULTTONEAREST),MDT_EFFECTIVE_DPI,&x,&y);
    return x;
}

struct Surface {
    HDC dc{};
    HBITMAP bitmap{};
    HGDIOBJ old{};
    DWORD* pixels{};
    int n{};

    void release() {
        if (old) SelectObject(dc,old);
        if (bitmap) DeleteObject(bitmap);
        if (dc) DeleteDC(dc);
        *this={};
    }
    bool resize(int size) {
        if (n==size) return true;
        release();
        BITMAPINFO info{};
        info.bmiHeader={sizeof(BITMAPINFOHEADER),size,-size,1,32,BI_RGB,0,0,0,0,0};
        dc=CreateCompatibleDC(nullptr);
        bitmap=CreateDIBSection(dc,&info,DIB_RGB_COLORS,(void**)&pixels,nullptr,0);
        if (!dc || !bitmap || !(old=SelectObject(dc,bitmap))) {
            release();
            return false;
        }
        n=size;
        return true;
    }
};

enum Shape { Ring, Halo, Laser, Circle, LeftClick, RightClick };
struct Art {
    Shape shape;
    int diameter, dpi;
    DWORD color;
    int opacity;
    HCURSOR cursor;
    int steps;
    bool same(const Art& b) const {
        return shape==b.shape && diameter==b.diameter && dpi==b.dpi &&
            color==b.color && opacity==b.opacity && cursor==b.cursor && steps==b.steps;
    }
};

inline DWORD premultiply(DWORD rgb,int a) {
    return (DWORD(a)<<24) | (((rgb>>16)*a/255)<<16) |
        ((((rgb>>8)&255)*a/255)<<8) | ((rgb&255)*a/255);
}

struct Overlay {
    HWND window{};
    Surface image{};
    Art cached{};
    POINT center{};
    int alpha{};
    bool visible{};

    void hide() {
        if (visible) ShowWindow(window,SW_HIDE);
        visible=false;
    }
    void release() {
        if (window) DestroyWindow(window);
        image.release();
        *this={};
    }

    // Render on black and white to recover premultiplied alpha, including mask cursors.
    bool cursorImage(const Art& a,Surface& copy,int& hx,int& hy) {
        ICONINFO ii{};
        if (!a.cursor || !a.steps || !GetIconInfo(a.cursor,&ii)) return false;
        BITMAP b{};
        GetObjectW(ii.hbmMask,sizeof(b),&b);
        int w=MulDiv(b.bmWidth,4+a.steps,4);
        int h=MulDiv(ii.hbmColor?b.bmHeight:b.bmHeight/2,4+a.steps,4);
        DeleteObject(ii.hbmMask);
        if (ii.hbmColor) DeleteObject(ii.hbmColor);
        hx=MulDiv(ii.xHotspot,4+a.steps,4);
        hy=MulDiv(ii.yHotspot,4+a.steps,4);
        int n=std::max(w,h);
        if (w<=0 || h<=0 || n>512 || hx>=w || hy>=h) return false;
        Surface white{};
        if (!copy.resize(n) || !white.resize(n)) return false;
        std::fill_n(copy.pixels,n*n,0);
        std::fill_n(white.pixels,n*n,0xffffff);
        bool ok=DrawIconEx(copy.dc,0,0,a.cursor,w,h,0,nullptr,DI_NORMAL) &&
                DrawIconEx(white.dc,0,0,a.cursor,w,h,0,nullptr,DI_NORMAL);
        GdiFlush();
        for (int i=0;ok && i<n*n;++i) {
            DWORD black=copy.pixels[i]&0xffffff;
            int diff=int(white.pixels[i]&255)-int(black&255);
            if (diff<0) ok=false;
            else copy.pixels[i]=black | (DWORD(255-diff)<<24);
        }
        white.release();
        return ok;
    }

    bool paint(const Art& a) {
        Surface copy{};
        int hx=0,hy=0;
        double scale=a.dpi/96.0;
        double radius=a.diameter*scale/2;
        bool enlarged=cursorImage(a,copy,hx,hy);
        if (enlarged) {
            int x=std::max(hx,copy.n-hx), y=std::max(hy,copy.n-hy);
            radius=std::max(radius,std::sqrt(double(x*x+y*y))+8*scale);
        }
        int r=int(std::ceil(radius))+1;
        if (!image.resize(2*r+1)) { copy.release(); return false; }
        for (int y=-r;y<=r;++y) for (int x=-r;x<=r;++x) {
            double d=(radius-std::sqrt(double(x*x+y*y)))/scale;
            double width=a.shape==Halo ? a.diameter*0.31 : a.shape==Laser ? a.diameter :
                         a.shape==Circle ? 3 : a.shape==Ring ? 8 : 5;
            if (a.shape==RightClick && d>5) d-=8;
            double coverage=std::clamp(std::min(d,width-d)*scale,0.,1.);
            bool edge=a.shape!=Circle && (d<1.3 || (a.shape!=Laser && d>width-1.3));
            image.pixels[(y+r)*image.n+x+r]=premultiply(edge?0x142232:a.color,int(a.opacity*coverage));
        }
        if (enlarged) {
            for (int y=0;y<copy.n;++y) for (int x=0;x<copy.n;++x)
                image.pixels[(r-hy+y)*image.n+r-hx+x]=copy.pixels[y*copy.n+x];
        }
        copy.release();
        cached=a;
        return true;
    }

    void show(POINT p,Art a,int opacity=255) {
        if (!window) window=CreateWindowExW(WS_EX_LAYERED|WS_EX_TRANSPARENT|WS_EX_NOACTIVATE|
            WS_EX_TOOLWINDOW|WS_EX_TOPMOST,L"STATIC",L"",WS_POPUP,0,0,0,0,nullptr,nullptr,GetModuleHandleW(nullptr),nullptr);
        if (!window) return;
        bool change=!image.n || !a.same(cached);
        if (change && !paint(a)) { hide(); return; }
        POINT pos{p.x-image.n/2,p.y-image.n/2};
        if (change || !visible || alpha!=opacity) {
            POINT src{};
            SIZE size{image.n,image.n};
            BLENDFUNCTION blend{AC_SRC_OVER,0,BYTE(opacity),AC_SRC_ALPHA};
            if (!UpdateLayeredWindow(window,nullptr,&pos,&size,image.dc,&src,0,&blend,ULW_ALPHA)) {
                hide();
                return;
            }
        } else if (p.x!=center.x || p.y!=center.y) {
            SetWindowPos(window,nullptr,pos.x,pos.y,0,0,SWP_NOSIZE|SWP_NOZORDER|SWP_NOACTIVATE);
        }
        if (!visible) ShowWindow(window,SW_SHOWNOACTIVATE);
        visible=true;
        center=p;
        alpha=opacity;
    }
};
