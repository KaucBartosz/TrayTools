#include "../TrayNetwork/Startup.h"
#include "../TrayStartup.h"
#include "../TrayActions.h"
#include <commctrl.h>
#include <string>

namespace {
bool polish;
LPCWSTR tr(LPCWSTR pl,LPCWSTR en){return polish?pl:en;}
struct Tool {
    LPCWSTR name;
    UINT action;
    std::wstring path;
    Startup shown=Startup::Conflict;
    bool running() const {
        return FindWindowW(action?TrayActions::windowClass(action):name,nullptr)!=nullptr;
    }
    Startup state() const {
        if(action==TrayActions::Network) return NetworkStartup::startupState(path.c_str());
        TrayStartup link(name,path.c_str());
        return link.conflict()?Startup::Conflict:link.enabled()?Startup::On:Startup::Off;
    }
    bool toggle() const {
        if(action==TrayActions::Network) return NetworkStartup::changeStartup(shown,path.c_str());
        TrayStartup link(name,path.c_str());
        return link.enabled()==(shown==Startup::On) && link.change();
    }
    void launch(HWND h) const {
        if(running()) return;
        auto dir=path.substr(0,path.rfind(L'\\'));
        if((INT_PTR)ShellExecuteW(h,L"open",path.c_str(),nullptr,dir.c_str(),SW_SHOWNORMAL)<=32)
            MessageBoxW(h,tr(L"Nie można uruchomić programu.",L"Cannot start this tool."),name,MB_ICONERROR);
    }
};
Tool tools[]={
    {L"TrayAudio",TrayActions::Output,{}},{L"TrayMediaControl",TrayActions::Play,{}},
    {L"TrayNetwork",TrayActions::Network,{}},{L"TrayPointer",TrayActions::Halo,{}},
    {L"TrayProjector",TrayActions::Duplicate,{}},{L"TrayShortcut",0,{}}
};
bool exists(const std::wstring& path){
    auto attr=GetFileAttributesW(path.c_str());
    return attr!=INVALID_FILE_ATTRIBUTES && !(attr&FILE_ATTRIBUTE_DIRECTORY);
}
void refresh(HWND h,bool startup){
    int i=0;
    for(auto& t:tools){
        bool found=exists(t.path), active=t.running();
        if(startup) t.shown=found?t.state():Startup::Conflict;
        LPCWSTR label=!found?tr(L"Brak instalacji",L"Not installed"):
            t.shown==Startup::Conflict?tr(L"Konflikt autostartu",L"Startup conflict"):
            active?tr(L"Działa",L"Running"):tr(L"Zatrzymany",L"Stopped");
        wchar_t old[64];
        GetDlgItemTextW(h,100+i,old,64);
        if(wcscmp(old,label)) SetDlgItemTextW(h,100+i,label);
        EnableWindow(GetDlgItem(h,200+i),found && !active);
        EnableWindow(GetDlgItem(h,300+i),found && t.shown!=Startup::Conflict);
        if(startup) CheckDlgButton(h,300+i,t.shown==Startup::On?BST_CHECKED:BST_UNCHECKED);
        ++i;
    }
}
INT_PTR CALLBACK dialog(HWND h,UINT msg,WPARAM w,LPARAM){
    static HFONT bold;
    if(msg==WM_INITDIALOG){
        SendMessageW(h,WM_SETICON,ICON_BIG,(LPARAM)LoadIconW(GetModuleHandleW(nullptr),MAKEINTRESOURCEW(1)));
        LOGFONTW font{};
        GetObjectW((HFONT)SendDlgItemMessageW(h,10,WM_GETFONT,0,0),sizeof(font),&font);
        font.lfWeight=FW_BOLD;
        bold=CreateFontIndirectW(&font);
        SendDlgItemMessageW(h,10,WM_SETFONT,(WPARAM)bold,TRUE);
        if(polish){
            SetDlgItemTextW(h,11,L"Po zamknięciu tego okna narzędzia nadal będą działać.");
            SetDlgItemTextW(h,IDCANCEL,L"Zamknij");
            for(int i=0;i<6;i++){
                SetDlgItemTextW(h,200+i,L"Uruchom");
                SetDlgItemTextW(h,300+i,L"Uruchom z Windows");
            }
        }
        refresh(h,true);
        return TRUE;
    }
    if(msg==WM_ACTIVATE){
        if(LOWORD(w)==WA_INACTIVE) KillTimer(h,1);
        else {refresh(h,true);SetTimer(h,1,1500,nullptr);}
    }
    if(msg==WM_TIMER) refresh(h,false);
    if(msg==WM_DESTROY) DeleteObject(bold);
    if(msg!=WM_COMMAND) return FALSE;
    int id=LOWORD(w);
    if(id==IDCANCEL){EndDialog(h,0);return TRUE;}
    if(id>=200 && id<206) tools[id-200].launch(h);
    if(id>=300 && id<306 && !tools[id-300].toggle())
        MessageBoxW(h,tr(L"Sprawdź ustawienia autostartu i uprawnienia.",L"Check startup settings and permissions."),tools[id-300].name,MB_ICONWARNING);
    refresh(h,true);
    return TRUE;
}
}
int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,LPWSTR args,int){
    wchar_t file[MAX_PATH];
    DWORD n=GetModuleFileNameW(nullptr,file,MAX_PATH);
    if(!n || n>=MAX_PATH || FAILED(CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED))) return 1;
    std::wstring dir=file;
    dir.resize(dir.rfind(L'\\'));
    bool dev=!_wcsicmp(dir.c_str()+dir.rfind(L'\\')+1,L"TrayToolsManager");
    for(auto& t:tools){
        t.path=dir+L"\\"+t.name+L".exe";
        if(dev && !exists(t.path)) t.path=dir.substr(0,dir.rfind(L'\\'))+L"\\"+t.name+L"\\"+t.name+L".exe";
        if(!dev && std::wstring(L"/cleanup ")+t.name==args && t.state()==Startup::On){
            t.shown=Startup::On;
            t.toggle();
        }
    }
    polish=PRIMARYLANGID(GetUserDefaultUILanguage())==LANG_POLISH;
    InitCommonControls();
    auto result=*args?0:DialogBoxW(instance,MAKEINTRESOURCEW(1),nullptr,dialog);
    CoUninitialize();
    return result==-1;
}
