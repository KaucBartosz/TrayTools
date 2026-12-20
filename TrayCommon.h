#pragma once
#include <windows.h>
#include <shellapi.h>
#include <strsafe.h>

#include "TrayBridge.h"
namespace Tray {
HWND hwnd;
NOTIFYICONDATAW data{};
constexpr UINT callback=WM_APP+1;
UINT created=RegisterWindowMessageW(L"TaskbarCreated");
bool added;

template<class Pixel> HICON draw(Pixel pixel,bool premultiplied=false) {
    int n=GetSystemMetrics(SM_CXSMICON);
    BITMAPINFO info{};
    info.bmiHeader={sizeof(BITMAPINFOHEADER),n,-n,1,32,BI_RGB,0,0,0,0,0};
    DWORD* p=nullptr;
    auto bmp=CreateDIBSection(nullptr,&info,DIB_RGB_COLORS,(void**)&p,nullptr,0);
    auto mask=CreateBitmap(n,n,1,1,nullptr);
    if (!bmp || !mask) { DeleteObject(bmp); DeleteObject(mask); return nullptr; }
    for (int y=0;y<n;y++) for (int x=0;x<n;x++) {
        DWORD rgb=pixel(16*x/n,16*y/n);
        p[y*n+x]=premultiplied?rgb:(rgb?0xff000000|rgb:0);
    }
    ICONINFO ii{TRUE,0,0,mask,bmp};
    auto h=CreateIconIndirect(&ii);
    DeleteObject(mask);
    DeleteObject(bmp);
    return h;
}

void show(HICON icon,LPCWSTR tip) {
    data.cbSize=sizeof(data);
    data.hWnd=hwnd;
    data.uID=1;
    data.uCallbackMessage=callback;
    data.uFlags=NIF_ICON|NIF_TIP|NIF_MESSAGE;
    data.hIcon=icon;
    if (tip!=data.szTip) StringCchCopyW(data.szTip,128,tip);
    Bridge::changed();
    if(Bridge::hidden){
        KillTimer(hwnd,100);
        if(added) Shell_NotifyIconW(NIM_DELETE,&data);
        added=false;return;
    }
    added=Shell_NotifyIconW(added?NIM_MODIFY:NIM_ADD,&data);
    if (!added) SetTimer(hwnd,100,3000,nullptr);
}
int menu(HMENU m) {
    AppendMenuW(m,MF_SEPARATOR,0,nullptr);
    AppendMenuW(m,0,99,L"Exit");
    POINT p;
    GetCursorPos(&p);
    SetForegroundWindow(hwnd);
    int id=TrackPopupMenu(m,TPM_RETURNCMD|TPM_RIGHTBUTTON,p.x,p.y,0,hwnd,nullptr);
    DestroyMenu(m);
    PostMessageW(hwnd,id==99?WM_CLOSE:WM_NULL,0,0);
    return id;
}
int run(HINSTANCE instance,LPCWSTR name,WNDPROC proc) {
    HANDLE mutex=CreateMutexW(nullptr,FALSE,name);
    if (!mutex || GetLastError()==ERROR_ALREADY_EXISTS) return 0;
    SetProcessDPIAware();
    WNDCLASSW cls{};
    cls.hInstance=instance;
    cls.lpszClassName=name;
    cls.lpfnWndProc=proc;
    if (!RegisterClassW(&cls)) return 1;
    hwnd=CreateWindowExW(WS_EX_TOOLWINDOW,name,name,WS_POPUP,0,0,0,0,nullptr,nullptr,instance,nullptr);
    if (!hwnd) return 1;
    SendMessageW(hwnd,WM_APP,0,0);
    MSG msg;
    while (GetMessageW(&msg,nullptr,0,0)>0) DispatchMessageW(&msg);
    CloseHandle(mutex);
    return 0;
}
LRESULT fallback(HWND h,UINT msg,WPARAM w,LPARAM l) {
    if (msg==created || (msg==WM_TIMER && w==100)) {
        KillTimer(h,100);
        added=false;
        show(data.hIcon,data.szTip);
        return 0;
    }
    if (msg==WM_DESTROY) {
        Shell_NotifyIconW(NIM_DELETE,&data);
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(h,msg,w,l);
}
}
