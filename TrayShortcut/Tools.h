#pragma once
#include "State.h"
#include <array>
namespace Tools {
constexpr UINT first[]={1,2,5,7,9};
constexpr LPCWSTR names[]={L"TrayAudio",L"TrayMediaControl",L"TrayProjector",L"TrayNetwork",L"TrayPointer"};
constexpr int count=5;
constexpr UINT sync=WM_APP+39;
int index(UINT cmd){return !cmd || cmd>11?-1:cmd==1?0:cmd<=4?1:cmd<=6?2:cmd<=8?3:4;}
HWND window(int i){return FindWindowW(TrayActions::windowClass(first[i]),nullptr);}
DWORD_PTR control(int i,UINT op){
    HWND peer=window(i);
    if(!peer) return 0;
    if(op==Bridge::Menu){
        DWORD pid=0;GetWindowThreadProcessId(peer,&pid);AllowSetForegroundWindow(pid);
    }
    DWORD_PTR result=0;
    return SendMessageTimeoutW(peer,Bridge::control,op,(LPARAM)Tray::hwnd,SMTO_ABORTIFHUNG|SMTO_BLOCK,500,&result)?result:0;
}
bool compatible(int i){return control(i,Bridge::Capabilities)==Bridge::version;}
wstring folder(){
    wchar_t file[MAX_PATH]{};
    DWORD len=GetModuleFileNameW(nullptr,file,MAX_PATH);
    if(!len || len>=MAX_PATH) return {};
    wstring dir=file;return dir.substr(0,dir.rfind(L'\\'));
}
wstring extra;
void loadFolder(){
    wchar_t buf[MAX_PATH]{};DWORD n=sizeof(buf);
    if(!RegGetValueW(HKEY_CURRENT_USER,appKey,L"ToolFolder",RRF_RT_REG_SZ,nullptr,buf,&n)) extra=buf;
}
wstring executablePath(int i){
    auto dir=folder();
    wstring parent=dir;
    auto slash=dir.rfind(L'\\');
    if(slash!=wstring::npos && !_wcsicmp(dir.c_str()+slash+1,L"TrayShortcut")) parent.resize(slash);
    wstring name=names[i];
    for(auto& base:{extra,dir,parent}){
        if(base.empty()) continue;
        for(auto path:{base+L"\\"+name+L".exe",base+L"\\"+name+L"\\"+name+L".exe"}){
            auto a=GetFileAttributesW(path.c_str());
            if(a!=INVALID_FILE_ATTRIBUTES && !(a&FILE_ATTRIBUTE_DIRECTORY)) return path;
        }
    }
    return {};
}
bool known(int i){
    if(window(i) || !executablePath(i).empty()) return true;
    for(auto& s:items) if(index(s.action)==i) return true;
    return false;
}
bool available(int i){return window(i) || !executablePath(i).empty();}
bool startTool(int i){
    auto file=executablePath(i);
    if(file.empty()) return false;
    auto dir=file.substr(0,file.rfind(L'\\'));
    STARTUPINFOW si{};si.cb=sizeof(si);PROCESS_INFORMATION pi{};
    if(!CreateProcessW(file.c_str(),nullptr,nullptr,nullptr,FALSE,0,nullptr,dir.c_str(),&si,&pi)) return false;
    CloseHandle(pi.hThread);CloseHandle(pi.hProcess);return true;
}
struct Pending { Shortcut action;ULONGLONG until; };
std::vector<Pending> pending;
bool onDemand(const Shortcut& s){
    int i=index(s.action);
    if(i<0 || window(i) || !config.startMode) return false;
    auto path=executablePath(i);
    if(path.empty()) return false;
    if(config.startMode==1 && MessageBoxW(Tray::hwnd,(L"Start "+path+L" and execute "+s.name+L"?").c_str(),
        L"TrayTools",MB_YESNO|MB_DEFBUTTON2)!=IDYES) return true;
    for(auto& p:pending) if(p.action.id==s.id) return true;
    if(!std::any_of(pending.begin(),pending.end(),[&](auto& p){return index(p.action.action)==i;}) && !startTool(i)) return false;
    pending.push_back({s,GetTickCount64()+6000});
    SetTimer(Tray::hwnd,170,160,nullptr);return true;
}
void retry(){
    KillTimer(Tray::hwnd,170);
    bool error=false;
    for(size_t j=pending.size();j-->0;){
        auto& p=pending[j];auto& s=p.action;
        bool ready=TrayActions::send(s.action,s.endpoint.c_str(),true);
        if(!ready && GetTickCount64()<p.until) continue;
        if(!ready || !TrayActions::send(s.action,s.endpoint.c_str(),false)) error=true;
        pending.erase(pending.begin()+j);
    }
    if(!pending.empty()) SetTimer(Tray::hwnd,170,160,nullptr);
    if(error) MessageBoxW(Tray::hwnd,L"Tool or action unavailable. Check the version and device.",L"TrayTools",MB_ICONWARNING);
}

Bridge::Snapshot* receiving=nullptr;
HWND expected=nullptr;
LRESULT receive(WPARAM sender,LPARAM data){
    auto packet=(COPYDATASTRUCT*)data;
    if(!receiving || !expected || (HWND)sender!=expected || !packet || packet->dwData!=Bridge::statusTag ||
       packet->cbData!=sizeof(*receiving) || !packet->lpData) return 0;
    CopyMemory(receiving,packet->lpData,sizeof(*receiving));receiving->tip[127]=0;
    return Bridge::version;
}
std::map<UINT,wstring> tips;
bool query(const Shortcut& s,Bridge::Snapshot& snapshot){
    int i=index(s.action);
    if(i<0 || !(expected=window(i))) return false;
    TrayActions::Request req{s.action,0,{}};
    lstrcpynW(req.endpoint,s.endpoint.c_str(),512);
    COPYDATASTRUCT copy{Bridge::version,sizeof(req),&req};
    DWORD_PTR result=0;receiving=&snapshot;
    bool ok=SendMessageTimeoutW(expected,WM_COPYDATA,(WPARAM)Tray::hwnd,(LPARAM)&copy,SMTO_ABORTIFHUNG,500,&result) && result==Bridge::version;
    receiving=nullptr;expected=nullptr;
    return ok;
}
HICON actionIcon(const Shortcut& s,int n,const Bridge::Snapshot& state){
    // Separate the action glyph from its current on/off indicator.
    static constexpr unsigned short shapes[][12]={
        {0,0x806,0x81e,0x87e,0x9fe,0xffe,0xffe,0x9fe,0x87e,0x81e,0x806,0},
        {0,0x601,0x781,0x7e1,0x7f9,0x7ff,0x7ff,0x7f9,0x7e1,0x781,0x601,0},
        {0,0xff0,0x810,0x810,0x8ff,0x881,0x881,0xf81,0x081,0x081,0x0ff,0},
        {0,0xf9f,0x891,0x891,0x891,0x891,0x891,0x891,0xf9f,0x204,0x70e,0},
        {0x0f0,0x3fc,0x70e,0x606,0xc03,0xc03,0xc03,0xc03,0x606,0x70e,0x3fc,0x0f0},
        {0x060,0x060,0,0x0f0,0x1f8,0xdbb,0xdbb,0x1f8,0x0f0,0,0x060,0x060}
    };
    int idx=s.action==3?0:s.action==4?1:s.action==5?2:s.action==6?3:s.action==9?4:s.action==10?5:-1;
    DWORD color=idx<2?s.rgb:state.accent;
    return idx<0?iconFor(s,n):artwork(0,color,n,false,shapes[idx]);
}
HICON image(const Shortcut& s,int n){
    if(!s.live || index(s.action)<0) return iconFor(s,n);
    Bridge::Snapshot state{};
    if(!query(s,state)){
        tips[s.id]=s.name+L" - unavailable";
        return iconFor(s,n);
    }
    tips[s.id]=s.name+L"\n"+state.tip;
    if(s.action!=1 && s.action!=2 && s.action!=7) return actionIcon(s,n,state);
    BITMAPINFO b{};b.bmiHeader={40,32,-32,1,32,BI_RGB,0,0,0,0,0};
    void* bits=nullptr;
    auto bmp=CreateDIBSection(nullptr,&b,DIB_RGB_COLORS,&bits,nullptr,0);
    BYTE mask[128]{};
    auto m=CreateBitmap(32,32,1,1,mask);HICON icon=nullptr;
    if(bmp && m){
        CopyMemory(bits,state.pixels,sizeof(state.pixels));ICONINFO ii{TRUE,0,0,m,bmp};
        icon=CreateIconIndirect(&ii);
    }
    DeleteObject(bmp);DeleteObject(m);return icon?icon:iconFor(s,n);
}
void release(){
    for(int i=0;i<count;i++){
        control(i,Bridge::Restore);control(i,Bridge::Unsubscribe);
    }
}
}
