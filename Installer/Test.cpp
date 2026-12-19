// Exercise only the UI sequence. Never call ExecuteAction or InstallProduct.
#include <windows.h>
#include <msiquery.h>
#include <cassert>
#include <cstdio>
#include <string>
const wchar_t* names[]={L"TrayAudio",L"TrayMediaControl",L"TrayNetwork",L"TrayPointer",L"TrayProjector",L"TrayShortcut"};
BOOL CALLBACK inspect(HWND h,LPARAM data){
    DWORD pid;
    GetWindowThreadProcessId(h,&pid);
    if(pid!=GetCurrentProcessId() || !IsWindowVisible(h)) return TRUE;
    wchar_t text[128];
    GetWindowTextW(h,text,128);
    if(wcscmp(text,L"TrayTools")) return TRUE;
    auto mask=static_cast<int>(data);
    for(int i=0;i<6;i++){
        HWND box=FindWindowExW(h,nullptr,L"Button",names[i]);
        if(!box) return TRUE;
        assert(SendMessageW(box,BM_GETCHECK,0,0)==BST_CHECKED);
        if(!(mask&(1<<i))) SendMessageW(box,BM_CLICK,0,0);
    }
    PostMessageW(h,WM_KEYDOWN,VK_RETURN,0);
    return FALSE;
}
DWORD WINAPI selectTools(void* mask){
    for(int i=0;i<100;i++){
        Sleep(100);
        if(!EnumWindows(inspect,(LPARAM)mask)) return 0;
    }
    ExitProcess(10);
}
int wmain(int argc,wchar_t** argv){
    assert(argc==2);
    MsiSetInternalUI(INSTALLUILEVEL_FULL,nullptr);
    for(int mask:{21,0,63}){
        MSIHANDLE session;
        assert(MsiOpenPackageExW(argv[1],MSIOPENPACKAGEFLAGS_IGNOREMACHINESTATE,&session)==ERROR_SUCCESS);
        for(auto action:{L"CostInitialize",L"FileCost",L"CostFinalize"})
            assert(!MsiDoActionW(session,action));
        for(auto name:names) assert(!MsiDoActionW(session,(std::wstring(L"SetPick")+name).c_str()));
        HANDLE worker=CreateThread(nullptr,0,selectTools,(void*)(INT_PTR)mask,0,nullptr);
        assert(!MsiDoActionW(session,L"ChooseTools"));
        WaitForSingleObject(worker,INFINITE);
        CloseHandle(worker);
        INSTALLSTATE installed,requested;
        for(int i=0;i<=6;i++){
            assert(!MsiGetFeatureStateW(session,i==6?L"Manager":names[i],&installed,&requested));
            assert(requested==((i==6 || (mask&(1<<i)))?INSTALLSTATE_LOCAL:INSTALLSTATE_ABSENT));
        }
        MsiCloseHandle(session);
        printf("Selection %d OK\n",mask);
    }
    return 0;
}
