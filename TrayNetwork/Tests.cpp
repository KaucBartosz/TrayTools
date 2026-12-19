#include "Network.h"
#include <cassert>
#include <cstdio>

int wmain(int argc,wchar_t**) {
    wchar_t temp[MAX_PATH];
    assert(GetTempPathW(MAX_PATH,temp) && GetTempFileNameW(temp,L"tnw",0,ini));
    assert(saveSetting(L"Icons",7) && readSetting(L"Icons",0,0,7)==7);
    assert(saveSetting(L"WarningPing",200,L"Thresholds"));
    assert(saveSetting(L"PingInterval",30000,L"Network"));
    assert(saveSetting(L"TransferInterval",0,L"Network"));
    assert(WritePrivateProfileStringW(L"Network",L"PingTarget",L"invalid",ini));
    assert(WritePrivateProfileStringW(L"Network",L"BackupTarget",L"192.0.2.1",ini));
    loadTuning();
    assert(tuning.warning==80 && tuning.critical==150 && pingInterval==30000 && transferInterval==5000);
    assert(!wcscmp(tuning.addresses[0],L"1.1.1.1") && !wcscmp(tuning.addresses[1],L"192.0.2.1"));
    assert(DeleteFileW(ini));
    loadTuning();
    assert(pingInterval==15000);
    puts("INI OK");
#ifdef TRAY_TEST
    assert(startupState()==Startup::Off);
    assert(changeStartup(Startup::Off) && startupState()==Startup::On);
    assert(!changeStartup(Startup::Off));
    assert(changeStartup(Startup::On) && startupState()==Startup::Off);
    RegDeleteKeyW(HKEY_CURRENT_USER,L"Software\\TrayTools\\TrayNetworkTest");
    puts("Startup OK");
#endif
    Quality q;
    assert(q.state()==NoData);
    q.add(20);
    assert(q.state()==Good);
    q.add(80);
    assert(q.state()==Slow && q.jitter==60);
    q.add(150);
    assert(q.state()==Unstable);
    q.add(-1);
    assert(q.loss()==25 && q.jitter==-1);
    for (int i=0;i<19;++i) q.add(20);
    assert(q.loss()==5 && q.state()==Unstable);
    q.add(25);
    assert(!q.loss() && q.state()==Good);
    puts("Quality OK");

    window=CreateWindowW(L"STATIC",L"",0,0,0,0,0,HWND_MESSAGE,nullptr,nullptr,nullptr);
    wake=CreateEventW(nullptr,FALSE,FALSE,nullptr);
    passive=argc==1;
    auto thread=CreateThread(nullptr,0,monitor,nullptr,0,nullptr);
    assert(window && wake && thread);
    if (passive) {
        auto receive=[](DWORD wait) {
            if (MsgWaitForMultipleObjectsEx(0,nullptr,wait,QS_POSTMESSAGE,MWMO_INPUTAVAILABLE)!=WAIT_OBJECT_0)
                return false;
            MSG m{};
            if (!PeekMessageW(&m,window,updated,updated,PM_REMOVE)) return false;
            auto sample=(Sample*)m.lParam;
            assert(sample->q.count==0);
            delete sample;
            return true;
        };
        assert(receive(5000));
        assert(!receive(1300));
        InterlockedExchange(&visiblePanel,1);
        SetEvent(wake);
        assert(receive(2000));
        assert(receive(1800));
        InterlockedExchange(&visiblePanel,0);
        SetEvent(wake);
        assert(receive(2000));
        assert(!receive(1400));
        InterlockedExchange(&stopping,1);
        SetEvent(wake);
        assert(WaitForSingleObject(thread,5000)==WAIT_OBJECT_0);
        puts("Ultra Eco OK");
        return 0;
    }
    SetTimer(window,1,16000,nullptr);
    MSG msg{};
    int count=0;
    while (GetMessageW(&msg,nullptr,0,0)>0) {
        if (msg.message==WM_TIMER) break;
        if (msg.message!=updated) continue;
        auto s=(Sample*)msg.lParam;
        printf("link=%d address=%d ping=%d backup=%d down=%.2f up=%.2f\n",s->link,
               !!s->ip[0],s->q.ping,s->backup,s->down,s->up);
        bool valid=s->link && s->ip[0] && s->down>=0 && s->up>=0;
        delete s;
        ++count;
        if (valid && count>=2) break;
    }
    InterlockedExchange(&stopping,1);
    SetEvent(wake);
    assert(WaitForSingleObject(thread,5000)==WAIT_OBJECT_0);
    return count<2;
}
