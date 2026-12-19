#pragma once
#include "TrayActions.h"

namespace Bridge {
constexpr UINT version=0x17544154, statusTag=0x17544155;
inline UINT control=RegisterWindowMessageW(L"TrayTools.Control.1.7");
inline UINT event=RegisterWindowMessageW(L"TrayTools.Event.1.7");
enum Op : UINT { Capabilities=1, Hide, Restore, Subscribe, Unsubscribe, Menu, Louder, Quieter, IsHidden, OwnerEnded };
enum Event : UINT { Ready=1, Changed, Stopped };
struct Snapshot {
    wchar_t tip[128];
    DWORD pixels[32*32];
    DWORD accent;
};
inline HWND self=nullptr,subscriber=nullptr;
inline UINT tool=0;
inline bool hidden=false;
inline HANDLE process=nullptr,watch=nullptr;
inline HWND host(){return FindWindowW(L"TrayShortcut",nullptr);}
inline void changed(){
    if(subscriber) PostMessageW(subscriber,event,Changed,tool);
}
inline void announce(UINT action){
    auto h=host();if(h) PostMessageW(h,event,action,tool);
}
inline void release(){
    if(watch) UnregisterWaitEx(watch,INVALID_HANDLE_VALUE);
    if(process) CloseHandle(process);
    watch=process=nullptr;hidden=false;
}
inline void CALLBACK lost(PVOID ctx,BOOLEAN){
    PostMessageW((HWND)ctx,control,OwnerEnded,0);
}
inline bool bind(HWND owner){
    DWORD pid=0;GetWindowThreadProcessId(owner,&pid);
    if(!pid) return false;
    if(hidden && process && GetProcessId(process)==pid) return true;
    release();
    process=OpenProcess(SYNCHRONIZE|PROCESS_QUERY_LIMITED_INFORMATION,FALSE,pid);
    if(!process || !RegisterWaitForSingleObject(&watch,process,lost,self,INFINITE,WT_EXECUTEONLYONCE)){
        release();return false;
    }
    hidden=true;return true;
}
inline bool respond(HWND owner,HICON icon,LPCWSTR tip,DWORD accent=0xb0b9c9){
    if(!owner || !icon) return false;
    Snapshot s{};s.accent=accent;lstrcpynW(s.tip,tip,128);
    BITMAPINFO b{};b.bmiHeader={40,32,-32,1,32,BI_RGB,0,0,0,0,0};
    void* bits=nullptr;
    auto dc=CreateCompatibleDC(nullptr);
    auto bmp=CreateDIBSection(dc,&b,DIB_RGB_COLORS,&bits,nullptr,0);
    if(!dc || !bmp){DeleteDC(dc);DeleteObject(bmp);return false;}
    auto old=SelectObject(dc,bmp);
    ZeroMemory(bits,sizeof(s.pixels));
    DrawIconEx(dc,0,0,icon,32,32,0,nullptr,DI_NORMAL);
    GdiFlush();CopyMemory(s.pixels,bits,sizeof(s.pixels));
    SelectObject(dc,old);DeleteObject(bmp);DeleteDC(dc);
    COPYDATASTRUCT packet{statusTag,sizeof(s),&s};
    DWORD_PTR result=0;
    return SendMessageTimeoutW(owner,WM_COPYDATA,(WPARAM)self,(LPARAM)&packet,SMTO_ABORTIFHUNG,300,&result) && result==version;
}
template<class Update,class Show,class State,class Volume>
inline bool handle(HWND h,UINT msg,WPARAM w,LPARAM l,UINT kind,Update update,Show menu,State state,Volume volume,LRESULT& result){
    if(msg==WM_CREATE){
        self=h;tool=kind;announce(Ready);
    }
    if(msg==WM_DESTROY){
        release();subscriber=nullptr;announce(Stopped);
    }
    result=0;
    if(msg==WM_COPYDATA){
        auto p=(COPYDATASTRUCT*)l;
        if(!p || p->dwData!=version) return false;
        if(!w || (HWND)w!=host() || p->cbData!=sizeof(TrayActions::Request) || !p->lpData) return true;
        auto& req=*(TrayActions::Request*)p->lpData;
        if(req.endpoint[511] || req.command<1 || req.command>11 ||
           lstrcmpW(TrayActions::windowClass(req.command),TrayActions::windowClass(kind))) return true;
        if(state(req)) result=version;
        return true;
    }
    if(!control || msg!=control) return false;
    if(w==Capabilities){result=version;return true;}
    if(w==IsHidden){result=hidden;return true;}
    if(w==OwnerEnded){
        if(process && WaitForSingleObject(process,0)==WAIT_OBJECT_0){
            release();subscriber=nullptr;update();
        }
        return true;
    }
    if(!l || (HWND)l!=host()) return true;
    switch(w){
    case Hide:
        if(!hidden){if(!bind((HWND)l)) return true;update();}
        else if(!bind((HWND)l)){update();return true;}
        break;
    case Restore: if(hidden){release();update();}break;
    case Subscribe: subscriber=(HWND)l;break;
    case Unsubscribe: subscriber=nullptr;break;
    case Menu: menu();break;
    case Louder: case Quieter: if(!volume(w==Louder?120:-120)) return true;break;
    default:return true;
    }
    result=version;return true;
}
}
