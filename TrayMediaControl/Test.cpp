#define TRAY_SETTINGS_TEST
#include "TrayMediaControl.cpp"
#include <cstdio>
#include <initializer_list>
#include <cassert>
int wmain() {
    Volume::Wheel wheel;
    assert(!wheel.steps(60,100));
    assert(wheel.steps(60,110)==1);
    assert(wheel.steps(2400,120)==20);
    assert(wheel.steps(120,250)==1);
    assert(wheel.steps(-120,1150)==-1);
    assert(Volume::adjusted(.99f,1)==100 && Volume::adjusted(.01f,-1)==0);
    for (int step=1;step<=10;step++) {
        Volume::step=step;
        Volume::Wheel fast;
        assert(Volume::adjusted(.5f,1)==50+step);
        assert(Volume::adjusted(.5f,-1)==50-step);
        assert(fast.steps(120*30,100)==30);
        assert(fast.steps(120,500)==1);
        assert(fast.steps(-120*30,501)==-30);
        assert(Volume::adjusted(.5f,100)==100);
        assert(Volume::adjusted(.5f,-100)==0);
    }
    Volume::step=2;
    puts("Wheel OK");
    StringCchPrintfW(Volume::key,128,L"Software\\TrayTools\\Test-%lu-%llu",GetCurrentProcessId(),GetTickCount64());
    for (int step=1;step<=10;step++) {
        Volume::setStep(step);
        Volume::step=0;
        Volume::load();
        assert(Volume::step==step);
    }
    assert(RegDeleteKeyW(HKEY_CURRENT_USER,Volume::key)==ERROR_SUCCESS);
    puts("Step save/load OK");
    if (FAILED(RoInitialize(RO_INIT_MULTITHREADED))) return 1;
    for (auto app:{L"TrayAudio",L"TrayMediaControl"}) {
        wchar_t expected[MAX_PATH],actual[MAX_PATH];
        GetModuleFileNameW(nullptr,expected,MAX_PATH);
        *wcsrchr(expected,L'\\')=0;
        *wcsrchr(expected,L'\\')=0;
        StringCchPrintfW(actual,MAX_PATH,L"%ls\\%ls\\%ls.exe",expected,app,app);
        TrayStartup startup(app,actual);
        auto popup=CreatePopupMenu();
        startup.append(popup,2);
        printf("%ls startup checked: %d\n",app,!!(GetMenuState(popup,2,MF_BYCOMMAND)&MF_CHECKED));
        DestroyMenu(popup);
    }
    Tray::hwnd=CreateWindowW(L"STATIC",L"",0,0,0,0,0,HWND_MESSAGE,nullptr,nullptr,nullptr);
    connect();
    MSG msg;
    for (int i=0;i<100 && !manager;i++) {
        if (PeekMessageW(&msg,Tray::hwnd,ready,ready,PM_REMOVE)) proc(Tray::hwnd,ready,0,0);
        else Sleep(50);
    }
    printf("Manager %d, current session %d, subscribed %d\n",!!manager,!!session,watching);
    if (session) printf("Mixer read-only: %d\n",Volume::volume(0));
    int result=(!manager || (session && !watching));
    proc(Tray::hwnd,WM_DESTROY,0,0);
    RoUninitialize();
    return result;
}
