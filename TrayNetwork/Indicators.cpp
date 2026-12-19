#include <algorithm>
#include "Panel.h"
#include <shellapi.h>
#include <strsafe.h>

namespace {
struct Indicator {
    NOTIFYICONDATAW data{};
    wchar_t value[5]{};
    bool added=false;
} items[3];

HICON numberIcon(int i,LPCWSTR text) {
    int n=GetSystemMetrics(SM_CXSMICON);
    BITMAPINFO info{};
    info.bmiHeader={sizeof(BITMAPINFOHEADER),n,-n,1,32,BI_RGB,0,0,0,0,0};
    DWORD* p=nullptr;
    auto bmp=CreateDIBSection(nullptr,&info,DIB_RGB_COLORS,(void**)&p,nullptr,0);
    auto mask=CreateBitmap(n,n,1,1,nullptr);
    if (!bmp || !mask) { DeleteObject(bmp); DeleteObject(mask); return nullptr; }
    DWORD colors[]={0xff52dece,0xffbcabff,0xffffcd73};
    // Three columns per glyph keep the smallest 16 px tray size legible.
    const WORD glyphs[]={075557,026227,071747,071717,055711,074717,074757,071111,075757,075717,
                         055655,057555,074557,000700,002720};
    int len=(int)wcslen(text);
    for (int y=0;y<n;y++) for (int x=0;x<n;x++) {
        int u=x*16/n,v=y*16/n;
        int col=u-(16-(len*4-1))/2;
        bool ink=false;
        if (v>=4 && v<14 && col>=0 && col<len*4 && col%4<3) {
            LPCWSTR chars=L"0123456789kMG-+";
            auto pos=wcschr(chars,text[col/4]);
            if (pos) ink=(glyphs[pos-chars]>>(14-3*((v-4)/2)-col%4))&1;
        }
        if (v<3 && i<2) ink=abs(u-7)<=(i?v:2-v);
        p[y*n+x]=ink?0xff101929:colors[i];
    }
    ICONINFO ii{TRUE,0,0,mask,bmp};
    auto h=CreateIconIndirect(&ii);
    DeleteObject(mask);
    DeleteObject(bmp);
    return h;
}

void remove(Indicator& item) {
    if (item.added) Shell_NotifyIconW(NIM_DELETE,&item.data);
    if (item.data.hIcon) DestroyIcon(item.data.hIcon);
    item=Indicator{};
}
}

void removeExtras() { for (auto& item:items) remove(item); }

#include "../TrayBridge.h"
void updateExtras(bool reset) {
    if(Bridge::hidden){removeExtras();return;}
    for (int i=0;i<3;i++) {
        auto& item=items[i];
        if (!(extras&(1u<<i))) { if (item.data.hIcon) remove(item); continue; }
        if (reset) item.added=false;
        auto& d=item.data;
        wchar_t value[5]=L"-",full[24]=L"—",tip[128];
        if (i==2) {
            int ms=current.q.ping;
            if (ms>=0) {
                StringCchPrintfW(full,24,L"%d ms",ms);
                StringCchPrintfW(value,5,ms>999?L"999+":L"%d",ms);
            }
        } else {
            double rate=i?current.up:current.down;
            speed(rate,full);
            if (bits) rate*=8;
            if (rate>=0) {
                int unit=0;
                while (rate>=999.5 && unit<3) { rate/=1000; ++unit; }
                LPCWSTR units[]={L"",L"k",L"M",L"G"};
                StringCchPrintfW(value,5,L"%d%ls",std::min(999,int(rate+0.5)),units[unit]);
            }
        }
        LPCWSTR labels[]={tr(L"Pobieranie",L"Download"),tr(L"Wysyłanie",L"Upload"),L"Ping"};
        StringCchPrintfW(tip,128,L"%ls · %ls",labels[i],full);
        if (item.added && !wcscmp(tip,d.szTip) && !wcscmp(value,item.value)) continue;
        d.cbSize=sizeof(d);
        d.hWnd=window;
        d.uID=i+2;
        d.uCallbackMessage=WM_APP+1;
        d.uFlags=NIF_TIP|NIF_MESSAGE;
        if (!d.hIcon || wcscmp(value,item.value)) {
            auto h=numberIcon(i,value);
            if (!h) continue;
            if (d.hIcon) DestroyIcon(d.hIcon);
            d.hIcon=h;
            StringCchCopyW(item.value,5,value);
            d.uFlags|=NIF_ICON;
        }
        if (!item.added) d.uFlags|=NIF_ICON;
        StringCchCopyW(d.szTip,128,tip);
        item.added=Shell_NotifyIconW(item.added?NIM_MODIFY:NIM_ADD,&d);
        if (!item.added) SetTimer(window,1,2000,nullptr);
    }
}
