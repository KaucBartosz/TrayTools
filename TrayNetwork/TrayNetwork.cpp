#include "Panel.h"
#include <shellapi.h>
#include <strsafe.h>

#include "../TrayBridge.h"
constexpr UINT tray=WM_APP+1;
const UINT created=RegisterWindowMessageW(L"TaskbarCreated");
NOTIFYICONDATAW icon{};
HICON bars[5]{};
bool pl, notify=true, bits=false, installed=false, sleeping=false, manualPause=false;

Sample current;
ULONGLONG outage=0;
HANDLE worker;
LPCWSTR tr(LPCWSTR a,LPCWSTR b) { return pl?a:b; }

HICON makeIcon(DWORD rgb) {
    int n=GetSystemMetrics(SM_CXSMICON);
    BITMAPINFO info{};
    info.bmiHeader={sizeof(BITMAPINFOHEADER),n,-n,1,32,BI_RGB,0,0,0,0,0};
    DWORD* pixels=nullptr;
    auto color=CreateDIBSection(nullptr,&info,DIB_RGB_COLORS,(void**)&pixels,nullptr,0);
    auto mask=CreateBitmap(n,n,1,1,nullptr);
    if (!color || !mask) { DeleteObject(color); DeleteObject(mask); return nullptr; }
    for (int y=0;y<n;++y) for (int x=0;x<n;++x) {
        int u=x*16/n,v=y*16/n;
        pixels[y*n+x]=(u%4!=3 && v>=11-3*(u/4) && v<15) ? 0xff000000|rgb : 0;
    }
    ICONINFO ii{TRUE,0,0,mask,color};
    HICON result=CreateIconIndirect(&ii);
    DeleteObject(mask);
    DeleteObject(color);
    return result;
}

void speed(double value,wchar_t (&out)[24]) {
    if (value<0) { StringCchCopyW(out,24,L"—"); return; }
    if (bits) value*=8;
    int i=0;
    while (value>=1000 && i<4) { value/=1000; ++i; }
    LPCWSTR prefix[]={L"",L"k",L"M",L"G",L"T"};
    StringCchPrintfW(out,24,L"%.2f %ls%lc/s",value,prefix[i],bits?L'b':L'B');
}

void display() {
    if(!Bridge::hidden) updateExtras();
    wchar_t tip[128]{},down[24],up[24],ping[18]=L"—",jitter[18]=L"—";
    auto& q=current.q;
    speed(current.down,down);
    speed(current.up,up);
    if (q.ping>=0) StringCchPrintfW(ping,18,L"%d ms",q.ping);
    if (q.jitter>=0) StringCchPrintfW(jitter,18,L"%d ms",q.jitter);
    if (paused || !current.link)
        StringCchPrintfW(tip,128,L"TrayNetwork — %ls",paused?tr(L"Wstrzymano",L"Paused"):
            current.state==Offline?tr(L"Brak połączenia",L"Offline"):tr(L"Brak danych",L"No data"));
    else {
        StringCchPrintfW(tip,128,L"TrayNetwork · %.20ls\n↓ %ls  ↑ %ls\n",current.name,down,up);
        if (passive) StringCchCatW(tip,128,L"Ultra Eco\n");
        else if (!pingEnabled) StringCchCatW(tip,128,tr(L"Ping wyłączony\n",L"Ping off\n"));
        else if (current.state==Offline) StringCchCatW(tip,128,tr(L"Brak internetu\n",L"Offline\n"));
        else if (current.backup) StringCchCatW(tip,128,tr(L"Odpowiada cel zapasowy\n",L"Backup reachable\n"));
        else {
            wchar_t line[80];
            StringCchPrintfW(line,80,L"Ping %ls · Jitter %ls · Loss %d%%\n",ping,jitter,q.loss());
            StringCchCatW(tip,128,line);
        }
        StringCchCatW(tip,128,current.ip);
    }
    if (!Bridge::hidden && installed && icon.hIcon==bars[current.state] && !wcscmp(tip,icon.szTip)) return;
    icon.hIcon=bars[current.state];
    icon.uFlags=NIF_ICON|NIF_TIP|NIF_MESSAGE;
    StringCchCopyW(icon.szTip,128,tip);
    Bridge::changed();
    if(Bridge::hidden){
        if(installed) Shell_NotifyIconW(NIM_DELETE,&icon);
        installed=false;removeExtras();return;
    }
    installed=Shell_NotifyIconW(installed?NIM_MODIFY:NIM_ADD,&icon);
    if (!installed) SetTimer(window,1,2000,nullptr);
}

void acceptSample(Sample s) {
    if (s.generation!=generation || paused) return;
    current=s;
    recordPoint();
    display();
    bool down=s.state==Offline;
    if (down==bool(outage) || (!down && s.q.ping<0 && !s.backup)) return;
    ULONGLONG now=GetTickCount64();
    auto seconds=(now-outage)/1000;
    outage=down?now:0;
    if (!notify || Bridge::hidden) return;
    icon.uFlags=NIF_INFO;
    icon.dwInfoFlags=down?NIIF_WARNING:NIIF_INFO;
    StringCchCopyW(icon.szInfoTitle,64,L"TrayNetwork");
    if (down) StringCchCopyW(icon.szInfo,256,tr(L"Utracono połączenie z internetem.",L"Internet connection lost."));
    else StringCchPrintfW(icon.szInfo,256,tr(L"Przywrócono połączenie po %llu min %llu s.",L"Back online after %llu min %llu s."),seconds/60,seconds%60);
    Shell_NotifyIconW(NIM_MODIFY,&icon);
}

void restart() {
    InterlockedExchange(&paused,sleeping || manualPause);
    InterlockedIncrement(&generation);
    outage=0;
    current=Sample{};
    recordPoint();
    display();
    SetEvent(wake);
}

void copyIP() {
    if (!current.ip[0] || !OpenClipboard(window)) return;
    SIZE_T size=(wcslen(current.ip)+1)*sizeof(wchar_t);
    HGLOBAL data=GlobalAlloc(GMEM_MOVEABLE,size);
    if (auto ptr=GlobalLock(data)) {
        CopyMemory(ptr,current.ip,size);
        GlobalUnlock(data);
        if (EmptyClipboard() && SetClipboardData(CF_UNICODETEXT,data)) data=nullptr;
    }
    if (data) GlobalFree(data);
    CloseClipboard();
}

constexpr int transferRates[]={1000,2000,5000,10000};
constexpr int pingRates[]={1000,5000,15000,30000,60000};

template<size_t N>
void intervals(HMENU parent,LPCWSTR title,int base,const int (&rates)[N],int selected,bool enabled) {
    auto sub=CreatePopupMenu();
    wchar_t text[64];
    StringCchPrintfW(text,64,L"%ls  (%g s)",title,selected/1000.);
    AppendMenuW(parent,MF_POPUP|(enabled?0:MF_GRAYED),(UINT_PTR)sub,text);
    for (size_t i=0;i<N;i++) {
        StringCchPrintfW(text,64,L"%d s",rates[i]/1000);
        AppendMenuW(sub,rates[i]==selected?MF_CHECKED:0,base+i,text);
    }
}

void menu() {
    HMENU m=CreatePopupMenu();
    AppendMenuW(m,MF_GRAYED,0,L"TrayNetwork  0.3");
    AppendMenuW(m,current.link?0:MF_GRAYED,1,tr(L"Kopiuj lokalny IP",L"Copy local IP"));
    AppendMenuW(m,0,2,tr(L"Ustawienia sieci",L"Network settings"));
    AppendMenuW(m,MF_SEPARATOR,0,nullptr);
    AppendMenuW(m,!passive?MF_CHECKED:0,3,L"Eco");
    AppendMenuW(m,passive?MF_CHECKED:0,4,L"Ultra Eco");
    HMENU timing=CreatePopupMenu();
    intervals(timing,tr(L"Transfer w tle",L"Background transfer"),20,transferRates,transferInterval,!passive);
    intervals(timing,L"Ping",30,pingRates,pingInterval,!passive && pingEnabled);
    AppendMenuW(m,MF_POPUP|(passive?MF_GRAYED:0),(UINT_PTR)timing,tr(L"Częstotliwość pomiarów",L"Sampling intervals"));
    AppendMenuW(m,passive?MF_GRAYED:pingEnabled?MF_CHECKED:0,16,tr(L"Monitorowanie pingu",L"Monitor ping"));
    AppendMenuW(m,MF_SEPARATOR,0,nullptr);
    HMENU icons=CreatePopupMenu(),themes=CreatePopupMenu();
    LPCWSTR labels[]={tr(L"Pobieranie",L"Download"),tr(L"Wysyłanie",L"Upload"),L"Ping"};
    LPCWSTR modes[]={tr(L"Systemowy",L"System"),tr(L"Jasny",L"Light"),tr(L"Ciemny",L"Dark")};
    for (int i=0;i<3;i++) {
        AppendMenuW(icons,(extras&(1u<<i))?MF_CHECKED:0,10+i,labels[i]);
        AppendMenuW(themes,theme==i?MF_CHECKED:0,13+i,modes[i]);
    }
    AppendMenuW(m,MF_POPUP,(UINT_PTR)icons,tr(L"Dodatkowe ikony",L"Additional icons"));
    AppendMenuW(m,MF_POPUP,(UINT_PTR)themes,tr(L"Motyw panelu",L"Panel theme"));
    AppendMenuW(m,bits?MF_CHECKED:0,5,L"Mb/s");
    AppendMenuW(m,notify?MF_CHECKED:0,6,tr(L"Powiadomienia",L"Notifications"));
    Startup start=startupState();
    AppendMenuW(m,start==Startup::On?MF_CHECKED:0,17,tr(L"Uruchamiaj z Windows",L"Start with Windows"));
    AppendMenuW(m,0,18,tr(L"Resetuj statystyki",L"Reset statistics"));
    AppendMenuW(m,manualPause?MF_CHECKED:0,7,tr(L"Wstrzymaj",L"Pause"));
    AppendMenuW(m,MF_SEPARATOR,0,nullptr);
    AppendMenuW(m,0,8,tr(L"Zakończ",L"Exit"));
    POINT p;
    GetCursorPos(&p);
    SetForegroundWindow(window);
    int choice=TrackPopupMenu(m,TPM_RETURNCMD|TPM_RIGHTBUTTON,p.x,p.y,0,window,nullptr);
    DestroyMenu(m);
    PostMessageW(window,WM_NULL,0,0);
    bool saved=true;
    switch(choice) {
        case 1: copyIP(); break;
        case 2: ShellExecuteW(window,L"open",L"ms-settings:network-status",nullptr,nullptr,SW_SHOW); break;
        case 3: case 4:
            if (passive==(choice==4)) break;
            InterlockedExchange(&passive,choice==4);
            saved=saveSetting(L"UltraEco",passive);
            restart(); break;
        case 5: bits=!bits; saved=saveSetting(L"Megabits",bits); display(); break;
        case 6: notify=!notify; saved=saveSetting(L"Notifications",notify); break;
        case 7: manualPause=!manualPause; restart(); break;
        case 8: DestroyWindow(window); return;
        case 10: case 11: case 12:
            extras^=1u<<(choice-10);
            saved=saveSetting(L"Icons",extras);
            display(); break;
        case 13: case 14: case 15:
            theme=choice-13;
            saved=saveSetting(L"Theme",theme); break;
        case 16:
            InterlockedExchange(&pingEnabled,!pingEnabled);
            saved=saveSetting(L"PingEnabled",pingEnabled,L"Network");
            restart(); break;
        case 17:
            if (!changeStartup(start))
                MessageBoxW(window,tr(L"Nie zmieniono autostartu. Sprawdź uprawnienia i wpisy innych kopii TrayNetwork.",
                                      L"Could not change startup. Check permissions and entries for other copies of TrayNetwork."),
                            L"TrayNetwork",MB_ICONWARNING);
            break;
        case 18: restart(); break;
        case 20: case 21: case 22: case 23:
            InterlockedExchange(&transferInterval,transferRates[choice-20]);
            saved=saveSetting(L"TransferInterval",transferInterval,L"Network");
            SetEvent(wake); break;
        case 30: case 31: case 32: case 33: case 34:
            InterlockedExchange(&pingInterval,pingRates[choice-30]);
            saved=saveSetting(L"PingInterval",pingInterval,L"Network");
            restart(); break;
    }
    if (!saved) MessageBoxW(window,tr(L"Nie zapisano ustawień.",L"Settings could not be saved."),L"TrayNetwork",MB_ICONWARNING);
}

LRESULT CALLBACK proc(HWND h,UINT msg,WPARAM w,LPARAM l) {
    LRESULT response;

    if(Bridge::handle(h,msg,w,l,7,
        [&]{display();},
        [&]{PostMessageW(h,tray,1,WM_RBUTTONUP);},
        [&](const TrayActions::Request&){
            return Bridge::respond((HWND)w,icon.hIcon,icon.szTip);
        },[](int){return false;},response)) return response;
    if(msg==WM_COPYDATA){
        auto req=TrayActions::parse(l,TrayActions::Network,TrayActions::CopyIP);
        if(!req) return 0;
        using namespace TrayActions;
        if(!req->probe){
            if(req->command==TrayActions::Network) showPanel();
            else {if(!current.ip[0]) return 0;copyIP();}
        }
        return tag;
    }
    if (msg==created && created) { installed=false; updateExtras(true); display(); return 0; }
    switch(msg) {
        case WM_PAINT: paintPanel(); return 0;
        case WM_SETTINGCHANGE:
            if (visiblePanel) InvalidateRect(h,nullptr,FALSE);
            break;
        case WM_ACTIVATE:
            if (LOWORD(w)!=WA_INACTIVE) break;
            [[fallthrough]];
        case WM_KEYDOWN:
            if (msg==WM_KEYDOWN && w!=VK_ESCAPE) break;
            if (InterlockedExchange(&visiblePanel,0)) {
                ShowWindow(h,SW_HIDE);
                SetEvent(wake);
            }
            return 0;
        case WM_TIMER: KillTimer(h,1); display(); return 0;
        case updated: {
            auto s=(Sample*)l;
            acceptSample(*s);
            delete s;
            return 0;
        }
        case tray:
            if (l==WM_RBUTTONUP) menu();
            if (l==WM_MBUTTONUP) copyIP();
            if (l==WM_LBUTTONUP) showPanel();
            return 0;
        case WM_POWERBROADCAST:
            if (w==PBT_APMSUSPEND || w==PBT_APMRESUMEAUTOMATIC) {
                sleeping=w==PBT_APMSUSPEND; restart();
            }
            return TRUE;
        case WM_DESTROY:
            InterlockedExchange(&stopping,1);
            SetEvent(wake);
            removeExtras();
            Shell_NotifyIconW(NIM_DELETE,&icon);
            PostQuitMessage(0);
            return 0;
    }
    return DefWindowProcW(h,msg,w,l);
}

int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,PWSTR,int) {
    HANDLE mutex=CreateMutexW(nullptr,FALSE,L"Local\\TrayTools.TrayNetwork");
    if (!mutex || GetLastError()==ERROR_ALREADY_EXISTS) return 0;
    if (!locateIni()) return 1;
    wchar_t language[16]{};
    GetPrivateProfileStringW(L"General",L"Language",L"en",language,ARRAYSIZE(language),ini);
    pl=_wcsicmp(language,L"pl")==0;
    loadTuning();
    extras=readSetting(L"Icons",0,0,7);
    theme=readSetting(L"Theme",0,0,2);
    passive=readSetting(L"UltraEco",0,0,1);
    bits=readSetting(L"Megabits",0,0,1);
    notify=readSetting(L"Notifications",1,0,1);
    WNDCLASSW wc{};
    wc.lpfnWndProc=proc;
    wc.hInstance=instance;
    wc.lpszClassName=L"TrayTools.TrayNetwork";
    if (!RegisterClassW(&wc)) return 1;
    window=CreateWindowExW(WS_EX_TOOLWINDOW,wc.lpszClassName,L"TrayNetwork",WS_POPUP,0,0,0,0,nullptr,nullptr,instance,nullptr);
    wake=CreateEventW(nullptr,FALSE,FALSE,nullptr);
    if (!window || !wake) return 1;
    DWORD colors[]={0x939fae,0x29ce86,0xffd139,0xff892e,0xf54552};
    for (int i=0;i<5;i++) bars[i]=makeIcon(colors[i]);
    icon.cbSize=sizeof(icon);
    icon.hWnd=window;
    icon.uID=1;
    icon.uCallbackMessage=tray;
    display();
    worker=CreateThread(nullptr,0,monitor,nullptr,0,nullptr);
    if (!worker) { DestroyWindow(window); return 1; }
    MSG msg{};
    while (GetMessageW(&msg,nullptr,0,0)>0) DispatchMessageW(&msg);
    WaitForSingleObject(worker,INFINITE);
    CloseHandle(worker);
    CloseHandle(wake);
    for (auto bar:bars) DestroyIcon(bar);
    CloseHandle(mutex);
    return 0;
}
