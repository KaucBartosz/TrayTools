#pragma once
#include "Config.h"
#include <strsafe.h>
namespace NetworkStartup {
#ifdef TRAY_TEST
static constexpr auto runKey=L"Software\\TrayTools\\TrayNetworkTest";
#else
static constexpr auto runKey=L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";
#endif
static constexpr auto entry=L"TrayNetwork";

static bool command(wchar_t (&out)[MAX_PATH+2], LPCWSTR path) {
    return path && *path && wcslen(path)+2<=260 && SUCCEEDED(StringCchPrintfW(out,MAX_PATH+2,L"\"%ls\"",path));
}

inline Startup startupState(LPCWSTR path) {
    wchar_t expected[MAX_PATH+2],actual[MAX_PATH+2];
    if (!command(expected,path)) return Startup::Conflict;
    DWORD size=sizeof(actual);
    LONG result=RegGetValueW(HKEY_CURRENT_USER,runKey,entry,RRF_RT_REG_SZ,nullptr,actual,&size);
    if (result==ERROR_FILE_NOT_FOUND || result==ERROR_PATH_NOT_FOUND) return Startup::Off;
    if (result!=ERROR_SUCCESS || _wcsicmp(actual,expected)) return Startup::Conflict;
    return Startup::On;
}

inline bool changeStartup(Startup previous,LPCWSTR path) {
    wchar_t value[MAX_PATH+2];
    if (previous==Startup::Conflict || !command(value,path) || startupState(path)!=previous) return false;
    if (previous==Startup::On)
        return RegDeleteKeyValueW(HKEY_CURRENT_USER,runKey,entry)==ERROR_SUCCESS;
    return RegSetKeyValueW(HKEY_CURRENT_USER,runKey,entry,REG_SZ,value,
                           DWORD((wcslen(value)+1)*sizeof(wchar_t)))==ERROR_SUCCESS;
}
}
