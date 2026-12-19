#pragma once
#include <windows.h>

// Versioned, fixed commands only. No command lines, paths or pointers across processes.
namespace TrayActions {
enum Command : UINT { Output=1, Play, Previous, Next, Duplicate, Extend, Network, CopyIP, Halo, Laser, Find };
constexpr DWORD tag=0x31544154;
struct Request {
    UINT command;
    DWORD probe;
    wchar_t endpoint[512];
};
inline const Request* parse(LPARAM data,UINT first,UINT last){
    auto packet=reinterpret_cast<const COPYDATASTRUCT*>(data);
    if(!packet || packet->dwData!=tag || packet->cbData!=sizeof(Request) || !packet->lpData) return nullptr;
    auto r=static_cast<const Request*>(packet->lpData);
    if(r->command<first || r->command>last || r->probe>1 || r->endpoint[511]) return nullptr;
    if((r->command==Output)!=bool(r->endpoint[0])) return nullptr;
    return r;
}
inline LPCWSTR windowClass(UINT cmd){
    if(cmd==Output) return L"TrayAudioNative";
    if(cmd<=Next) return L"TrayMediaControl";
    if(cmd<=Extend) return L"TrayProjector";
    if(cmd<=CopyIP) return L"TrayTools.TrayNetwork";
    return L"TrayPointer";
}
inline bool send(UINT cmd,LPCWSTR endpoint,bool probe){
    if(cmd<Output || cmd>Find || wcslen(endpoint)>=512) return false;
    HWND h=FindWindowW(windowClass(cmd),nullptr);
    if(!h) return false;
    Request r{cmd,DWORD(probe),{}};
    lstrcpynW(r.endpoint,endpoint,512);
    COPYDATASTRUCT data{tag,sizeof(r),&r};
    DWORD_PTR result=0;
    return SendMessageTimeoutW(h,WM_COPYDATA,0,(LPARAM)&data,SMTO_ABORTIFHUNG|SMTO_BLOCK,1500,&result) && result==tag;
}
}
