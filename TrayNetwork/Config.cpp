#include "Config.h"
#include <ws2tcpip.h>
#include <strsafe.h>

wchar_t ini[MAX_PATH];
volatile LONG pingEnabled=1,pingInterval=15000,transferInterval=5000;
Tuning tuning;

bool locateIni() {
    DWORD n=GetModuleFileNameW(nullptr,ini,MAX_PATH);
    if (!n || n>=MAX_PATH) return false;
    auto slash=wcsrchr(ini,L'\\');
    if (!slash) return false;
    slash[1]=0;
    if (SUCCEEDED(StringCchCatW(ini,MAX_PATH,L"TrayNetwork.ini")) &&
        GetFileAttributesW(ini)!=INVALID_FILE_ATTRIBUTES) return true;
    n=GetEnvironmentVariableW(L"LOCALAPPDATA",ini,MAX_PATH);
    if (!n || n>=MAX_PATH || FAILED(StringCchCatW(ini,MAX_PATH,L"\\TrayNetwork"))) return false;
    if (GetFileAttributesW(ini)==INVALID_FILE_ATTRIBUTES) CreateDirectoryW(ini,nullptr);
    return SUCCEEDED(StringCchCatW(ini,MAX_PATH,L"\\TrayNetwork.ini"));
}

int readSetting(LPCWSTR key,int fallback,int low,int high,LPCWSTR section) {
    wchar_t raw[16];
    DWORD n=GetPrivateProfileStringW(section,key,L"",raw,16,ini);
    if (!n || n>9) return fallback;
    int result=0;
    for (DWORD i=0;i<n;++i) {
        if (raw[i]<L'0' || raw[i]>L'9') return fallback;
        result=result*10+raw[i]-L'0';
    }
    return result>=low && result<=high ? result : fallback;
}

bool saveSetting(LPCWSTR key,int value,LPCWSTR section) {
    wchar_t raw[16];
    StringCchPrintfW(raw,16,L"%d",value);
    return WritePrivateProfileStringW(section,key,raw,ini);
}

void loadTuning() {
    tuning=Tuning{};
    pingEnabled=readSetting(L"PingEnabled",1,0,1,L"Network");
    pingInterval=readSetting(L"PingInterval",15000,1000,600000,L"Network");
    transferInterval=readSetting(L"TransferInterval",5000,1000,60000,L"Network");
    tuning.timeout=readSetting(L"Timeout",1500,100,5000,L"Network");
    tuning.warning=readSetting(L"WarningPing",80,1,4999,L"Thresholds");
    tuning.critical=readSetting(L"CriticalPing",150,1,5000,L"Thresholds");
    if (tuning.critical<=tuning.warning) { tuning.warning=80; tuning.critical=150; }
    tuning.loss=readSetting(L"PacketLoss",5,1,100,L"Thresholds");
    tuning.attempts=readSetting(L"FailedAttempts",3,2,10,L"Thresholds");
    LPCWSTR keys[]={L"PingTarget",L"BackupTarget",L"PingTarget6",L"BackupTarget6"};
    for (int i=0;i<4;i++) {
        wchar_t raw[64];
        IN6_ADDR addr{};
        DWORD n=GetPrivateProfileStringW(L"Network",keys[i],L"",raw,64,ini);
        if (n && n<48 && InetPtonW(i<2?AF_INET:AF_INET6,raw,&addr)==1)
            StringCchCopyW(tuning.addresses[i],48,raw);
    }
}

#ifdef TRAY_TEST
static constexpr auto runKey=L"Software\\TrayTools\\TrayNetworkTest";
#else
static constexpr auto runKey=L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";
#endif
static constexpr auto entry=L"TrayNetwork";

static bool command(wchar_t (&out)[MAX_PATH+2]) {
    wchar_t path[MAX_PATH];
    DWORD n=GetModuleFileNameW(nullptr,path,MAX_PATH);
    return n && n+2<=260 && SUCCEEDED(StringCchPrintfW(out,MAX_PATH+2,L"\"%ls\"",path));
}

Startup startupState() {
    wchar_t expected[MAX_PATH+2],actual[MAX_PATH+2];
    if (!command(expected)) return Startup::Conflict;
    DWORD size=sizeof(actual);
    LONG result=RegGetValueW(HKEY_CURRENT_USER,runKey,entry,RRF_RT_REG_SZ,nullptr,actual,&size);
    if (result==ERROR_FILE_NOT_FOUND || result==ERROR_PATH_NOT_FOUND) return Startup::Off;
    if (result!=ERROR_SUCCESS || _wcsicmp(actual,expected)) return Startup::Conflict;
    return Startup::On;
}

bool changeStartup(Startup previous) {
    wchar_t value[MAX_PATH+2];
    if (previous==Startup::Conflict || !command(value) || startupState()!=previous) return false;
    if (previous==Startup::On)
        return RegDeleteKeyValueW(HKEY_CURRENT_USER,runKey,entry)==ERROR_SUCCESS;
    return RegSetKeyValueW(HKEY_CURRENT_USER,runKey,entry,REG_SZ,value,
                           DWORD((wcslen(value)+1)*sizeof(wchar_t)))==ERROR_SUCCESS;
}
