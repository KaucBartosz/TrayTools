#include <algorithm>
#include <initializer_list>
#include "Panel.h"
#include <shellapi.h>
#include <strsafe.h>

int theme;
UINT extras;
namespace {
struct Point { ULONGLONG time; double down,up; };
Point history[64];
int head,count;
int dpi=96;
int px(int n) { return MulDiv(n,dpi,96); }
bool darkMode() {
    if (theme) return theme==2;
    DWORD light=1,size=sizeof(light);
    RegGetValueW(HKEY_CURRENT_USER,L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize",
                 L"AppsUseLightTheme",RRF_RT_REG_DWORD,nullptr,&light,&size);
    return !light;
}
void draw(HDC dc) {
    bool dark=darkMode();
    const COLORREF bg=dark?RGB(24,32,44):RGB(250,252,255),
        fg=dark?RGB(243,248,255):RGB(19,35,55),
        muted=dark?RGB(168,185,208):RGB(79,98,122),
        grid=dark?RGB(50,65,84):RGB(218,227,238),
        down=dark?RGB(75,219,206):RGB(0,115,111),
        up=dark?RGB(174,158,255):RGB(98,71,190);
    RECT full{0,0,px(380),px(326)};
    auto brush=(HBRUSH)GetStockObject(DC_BRUSH);
    SetDCBrushColor(dc,bg);
    FillRect(dc,&full,brush);
    SetDCBrushColor(dc,grid);
    FrameRect(dc,&full,brush);
    SetBkMode(dc,TRANSPARENT);
    auto label=[&](int x,int y,int width,int size,COLORREF color,LPCWSTR str,bool bold=false,UINT align=DT_LEFT) {
        HFONT font=CreateFontW(-px(size),0,0,0,bold?600:400,0,0,0,DEFAULT_CHARSET,0,0,
                               CLEARTYPE_QUALITY,0,L"Segoe UI");
        auto old=SelectObject(dc,font);
        SetTextColor(dc,color);
        RECT r{px(x),px(y),px(x+width),px(y+size+7)};
        DrawTextW(dc,str,-1,&r,DT_SINGLELINE|DT_VCENTER|DT_END_ELLIPSIS|DT_NOPREFIX|align);
        SelectObject(dc,old);
        DeleteObject(font);
    };
    DrawIconEx(dc,px(21),px(19),bars[current.state],px(18),px(18),0,nullptr,DI_NORMAL);
    label(48,15,170,17,fg,L"TrayNetwork",true);
    label(209,17,150,13,muted,paused?tr(L"Wstrzymano",L"Paused"):
          current.state==Offline?tr(L"Brak internetu",L"Offline"):
          current.link?current.name:tr(L"Brak danych",L"No data"),false,DT_RIGHT);
    wchar_t a[24],b[24];
    speed(current.down,a);
    speed(current.up,b);
    label(21,56,162,14,down,tr(L"↓  Pobieranie",L"↓  Download"),true);
    label(199,56,160,14,up,tr(L"↑  Wysyłanie",L"↑  Upload"),true);
    label(21,77,170,24,fg,a,true);
    label(199,77,161,24,fg,b,true);
    auto old=SelectObject(dc,GetStockObject(DC_PEN));
    SetDCPenColor(dc,grid);
    for (int y:{120,160,200,273}) {
        MoveToEx(dc,px(21),px(y),nullptr);
        LineTo(dc,px(359),px(y));
    }
    double peak=1;
    ULONGLONG end=count?history[(head+63)%64].time:0;
    for (int i=0;i<count;++i) {
        auto p=history[(head+63-i)%64];
        if (end-p.time<=60000) peak=std::max(peak,std::max(p.down,p.up));
    }
    for (int series=0;series<2;++series) {
        auto pen=CreatePen(PS_SOLID,px(2),series?up:down);
        SelectObject(dc,pen);
        ULONGLONG prev=0;
        for (int i=count;i>0;--i) {
            auto p=history[(head+64-i)%64];
            if (end-p.time>60000) continue;
            int x=px(359)-int((end-p.time)*px(338)/60000);
            int y=px(199)-int((series?p.up:p.down)*px(77)/peak);
            if (!prev || p.time-prev>ULONGLONG(passive?8500:transferInterval+3500)) MoveToEx(dc,x,y,nullptr);
            else LineTo(dc,x,y);
            prev=p.time;
        }
        SelectObject(dc,old);
        DeleteObject(pen);
    }
    if (count<2) label(21,132,338,13,muted,paused?tr(L"Wstrzymano",L"Paused"):
                       tr(L"Oczekiwanie na próbki",L"Waiting for samples"),false,DT_CENTER);
    label(21,202,90,12,muted,L"−60 s");
    speed(peak,a);
    if (count) label(111,202,248,12,muted,a,false,DT_RIGHT);
    auto& q=current.q;
    int values[]={q.ping,q.jitter,q.count?q.loss():-1};
    LPCWSTR names[]={L"Ping",L"Jitter",tr(L"Straty",L"Loss")};
    for (int i=0;i<3;i++) {
        int x=21+i*119;
        label(x,227,110,13,muted,names[i]);
        if (values[i]<0) StringCchCopyW(a,24,L"—");
        else StringCchPrintfW(a,24,i==2?L"%d%%":L"%d ms",values[i]);
        label(x,245,110,16,fg,a,true);
    }
    label(21,288,263,13,muted,current.ip);
    label(285,288,74,13,muted,passive?L"Ultra Eco":L"Eco",true,DT_RIGHT);
}
}

void recordPoint() {
    if (current.down<0) head=count=0;
    else {
        history[head]={GetTickCount64(),current.down,current.up};
        head=(head+1)%64;
        if (count<64) ++count;
    }
    if (visiblePanel) InvalidateRect(window,nullptr,FALSE);
}

void showPanel() {
    POINT pt;
    GetCursorPos(&pt);
    MONITORINFO m{};
    m.cbSize=sizeof(m);
    GetMonitorInfoW(MonitorFromPoint(pt,MONITOR_DEFAULTTONEAREST),&m);
    RECT r=m.rcWork;
    auto dc=GetDC(window);
    dpi=GetDeviceCaps(dc,LOGPIXELSX);
    ReleaseDC(window,dc);
    int w=px(380),h=px(326);
    int x=std::max(r.left,std::min(r.right-w,pt.x-w/2));
    int y=pt.y-h-px(10);
    if (y<r.top) y=std::min(r.bottom-h,pt.y+px(10));
    y=std::max<int>(r.top,std::min<int>(r.bottom-h,y));
    SetWindowRgn(window,CreateRoundRectRgn(0,0,w+1,h+1,px(22),px(22)),FALSE);
    InterlockedExchange(&visiblePanel,1);
    SetWindowPos(window,HWND_TOPMOST,x,y,w,h,SWP_SHOWWINDOW);
    SetForegroundWindow(window);
    InvalidateRect(window,nullptr,FALSE);
    if (!paused) SetEvent(wake);
}

void paintPanel() {
    PAINTSTRUCT ps;
    HDC dc=BeginPaint(window,&ps);
    if (visiblePanel) {
        HDC mem=CreateCompatibleDC(dc);
        auto bmp=CreateCompatibleBitmap(dc,px(380),px(326));
        auto old=SelectObject(mem,bmp);
        draw(mem);
        BitBlt(dc,0,0,px(380),px(326),mem,0,0,SRCCOPY);
        SelectObject(mem,old);
        DeleteObject(bmp);
        DeleteDC(mem);
    }
    EndPaint(window,&ps);
}
