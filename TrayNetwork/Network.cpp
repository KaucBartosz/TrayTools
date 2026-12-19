#include "Network.h"
#include <ws2tcpip.h>
#include <iphlpapi.h>
#include <icmpapi.h>
#include <netlistmgr.h>
#include <strsafe.h>

HWND window;
HANDLE wake;
volatile LONG visiblePanel, generation, passive, paused, stopping;

static SOCKADDR_INET target(bool v6, bool backup) {
    SOCKADDR_INET addr{};
    addr.si_family=v6 ? AF_INET6 : AF_INET;
    if (v6) InetPtonW(AF_INET6,tuning.addresses[2+backup],&addr.Ipv6.sin6_addr);
    else InetPtonW(AF_INET,tuning.addresses[backup],&addr.Ipv4.sin_addr);
    return addr;
}

static bool route(bool v6, MIB_IF_ROW2& row, SOCKADDR_INET& src) {
    auto dst=target(v6,false);
    MIB_IPFORWARD_ROW2 best{};
    if (GetBestRoute2(nullptr,0,nullptr,&dst,0,&best,&src)) return false;
    row.InterfaceLuid=best.InterfaceLuid;
    return GetIfEntry2(&row)==0 && row.OperStatus==IfOperStatusUp;
}

static int probe(SOCKADDR_INET src, bool backup) {
    bool v6=src.si_family==AF_INET6;
    auto dst=target(v6,backup);
    HANDLE h=v6 ? Icmp6CreateFile() : IcmpCreateFile();
    if (h==INVALID_HANDLE_VALUE) return -1;
    alignas(8) BYTE reply[512]{};
    char data[]="TrayNetwork";
    int ms=-1;
    if (v6) {
        auto r=reinterpret_cast<ICMPV6_ECHO_REPLY*>(reply);
        if (Icmp6SendEcho2(h,nullptr,nullptr,nullptr,&src.Ipv6,&dst.Ipv6,data,sizeof(data),
                           nullptr,reply,sizeof(reply),tuning.timeout) && r->Status==IP_SUCCESS)
            ms=r->RoundTripTime;
    } else {
        auto r=reinterpret_cast<ICMP_ECHO_REPLY*>(reply);
        if (IcmpSendEcho2Ex(h,nullptr,nullptr,nullptr,src.Ipv4.sin_addr.s_addr,dst.Ipv4.sin_addr.s_addr,
                            data,sizeof(data),nullptr,reply,sizeof(reply),tuning.timeout) && r->Status==IP_SUCCESS)
            ms=r->RoundTripTime;
    }
    IcmpCloseHandle(h);
    return ms;
}

DWORD WINAPI monitor(void*) {
    WSADATA ws{};
    WSAStartup(MAKEWORD(2,2),&ws);
    HRESULT com=CoInitializeEx(nullptr,COINIT_MULTITHREADED);
    INetworkListManager* manager=nullptr;
    if (SUCCEEDED(com)) CoCreateInstance(CLSID_NetworkListManager,nullptr,CLSCTX_ALL,
                                        IID_INetworkListManager,(void**)&manager);
    LONG epoch=-1;
    ULONGLONG last=0,rx=0,tx=0,id=0,due=0;
    int failures=0;
    bool previousV6=false;
    Sample s{};
    DWORD delay=0;
    while (!stopping) {
        WaitForSingleObject(wake,delay);
        if (stopping) break;
        if (epoch!=generation) {
            epoch=generation;
            last=due=id=0;
            failures=0;
            s=Sample{};
        }
        if (paused) { delay=INFINITE; continue; }
        bool local=passive;
        bool active=!local && pingEnabled;
        MIB_IF_ROW2 row{};
        SOCKADDR_INET src{};
        bool v6=!route(false,row,src);
        bool linked=!v6 || route(true,row,src);
        ULONGLONG now=GetTickCount64();
        if (linked && (id!=row.InterfaceLuid.Value || v6!=previousV6)) {
            s=Sample{};
            last=due=0;
            failures=0;
            id=row.InterfaceLuid.Value;
            previousV6=v6;
        }
        s.link=linked;
        if (!linked) {
            s=Sample{};
            last=id=due=0;
            if (active && ++failures>=tuning.attempts) s.state=Offline;
        } else {
            StringCchCopyW(s.name,257,row.Alias);
            if (v6) InetNtopW(AF_INET6,&src.Ipv6.sin6_addr,s.ip,64);
            else InetNtopW(AF_INET,&src.Ipv4.sin_addr,s.ip,64);
            if (last && now>last && row.InOctets>=rx && row.OutOctets>=tx) {
                s.down=(row.InOctets-rx)*1000.0/(now-last);
                s.up=(row.OutOctets-tx)*1000.0/(now-last);
            } else s.down=s.up=-1;
            rx=row.InOctets;
            tx=row.OutOctets;
            last=now;
            if (active && now>=due) {
                int ping=probe(src,false);
                if (stopping || generation!=epoch) { delay=0; continue; }
                s.q.add(ping);
                s.backup=ping<0 && probe(src,true)>=0;
                if (stopping || generation!=epoch) { delay=0; continue; }
                s.state=s.q.state();
                if (ping>=0 || s.backup) failures=0;
                else if (++failures>=tuning.attempts) {
                    VARIANT_BOOL internet=VARIANT_TRUE;
                    if (manager && SUCCEEDED(manager->IsConnectedToInternet(&internet)) &&
                        internet==VARIANT_FALSE) s.state=Offline;
                }
                due=now+(failures>0 && failures<tuning.attempts ? 1000 : pingInterval);
            }
        }
        s.generation=epoch;
        auto copy=new Sample(s);
        if (!PostMessageW(window,updated,0,(LPARAM)copy)) delete copy;
        DWORD period=failures>0 && failures<tuning.attempts ? 1000 : transferInterval;
        auto elapsed=GetTickCount64()-now;
        if (visiblePanel) period=1000;
        if (active && linked && due>now && due-now<period) period=DWORD(due-now);
        delay=local && !visiblePanel ? INFINITE : elapsed>=period ? 250 : period-(DWORD)elapsed;
    }
    if (manager) manager->Release();
    if (SUCCEEDED(com)) CoUninitialize();
    WSACleanup();
    return 0;
}
