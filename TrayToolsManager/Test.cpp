#include <winsock2.h>
#include <windows.h>
#include <shlobj.h>
#include <cassert>
#include <cstdio>

// Keep all test links in a temporary directory.
static wchar_t folder[MAX_PATH];
static HRESULT testFolder(HWND,int,HANDLE,DWORD,LPWSTR out){
    return wcscpy_s(out,MAX_PATH,folder)?E_FAIL:S_OK;
}
#define SHGetFolderPathW testFolder
#define TRAY_TEST
#include "Manager.cpp"

int wmain(){
    assert(SUCCEEDED(CoInitialize(nullptr)));
    InitCommonControls();
    wchar_t temp[MAX_PATH],exe[MAX_PATH];
    assert(GetTempPathW(MAX_PATH,temp) && GetModuleFileNameW(nullptr,exe,MAX_PATH));
    swprintf_s(folder,L"%lsTrayToolsTest-%lu",temp,GetCurrentProcessId());
    assert(CreateDirectoryW(folder,nullptr));
    for(auto& t:tools) t.path=exe;
    tools[5].path=std::wstring(folder)+L"\\missing.exe";
    polish=true;
    HWND h=CreateDialogW(GetModuleHandleW(nullptr),MAKEINTRESOURCEW(1),nullptr,dialog);
    assert(h);
    for(int i=0;i<6;i++){
        assert(GetDlgItem(h,100+i) && GetDlgItem(h,200+i) && GetDlgItem(h,300+i));
        if(i==2 || i==5) continue;
        assert(tools[i].state()==Startup::Off);
        SendDlgItemMessageW(h,300+i,BM_CLICK,0,0);
        assert(tools[i].state()==Startup::On && IsDlgButtonChecked(h,300+i)==BST_CHECKED);
        TrayStartup other(tools[i].name,tools[5].path.c_str());
        assert(other.conflict() && !other.change());
        SendDlgItemMessageW(h,300+i,BM_CLICK,0,0);
        assert(tools[i].state()==Startup::Off);
    }
    assert(!IsWindowEnabled(GetDlgItem(h,205)) && !IsWindowEnabled(GetDlgItem(h,305)));
    DestroyWindow(h);
    assert(RemoveDirectoryW(folder));
    CoUninitialize();
    puts("Manager controls, startup and conflict handling OK");
    return 0;
}
