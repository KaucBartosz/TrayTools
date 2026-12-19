#pragma once
#include <shlobj.h>
#include <strsafe.h>

// One per-user shortcut, including shortcuts created before the menu existed.
class TrayStartup {
    wchar_t file[MAX_PATH]{},exe[MAX_PATH]{};
    LPCWSTR name;
    enum State { Off, On, Conflict } shown=Conflict;
    State inspect() const {
        if (!*file) return Conflict;
        if (GetFileAttributesW(file)==INVALID_FILE_ATTRIBUTES)
            return GetLastError()==ERROR_FILE_NOT_FOUND?Off:Conflict;
        return link(false)?On:Conflict;
    }
    bool link(bool create) const {
        IShellLinkW* shell=nullptr;
        if (FAILED(CoCreateInstance(CLSID_ShellLink,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&shell)))) return false;
        IPersistFile* storage=nullptr;
        bool ok=false;
        if (SUCCEEDED(shell->QueryInterface(IID_PPV_ARGS(&storage)))) {
            wchar_t path[MAX_PATH]{};
            if (create) {
                StringCchCopyW(path,MAX_PATH,exe);
                auto slash=wcsrchr(path,L'\\');
                if (slash) *slash=0;
                ok=slash && SUCCEEDED(shell->SetPath(exe)) &&
                   SUCCEEDED(shell->SetWorkingDirectory(path)) &&
                   SUCCEEDED(storage->Save(file,TRUE));
            } else {
                wchar_t args[256]{};
                ok=SUCCEEDED(storage->Load(file,STGM_READ)) &&
                   SUCCEEDED(shell->GetPath(path,MAX_PATH,nullptr,SLGP_RAWPATH)) &&
                   !_wcsicmp(path,exe) && SUCCEEDED(shell->GetArguments(args,256)) && !*args;
            }
            storage->Release();
        }
        shell->Release();
        return ok;
    }
public:
    explicit TrayStartup(LPCWSTR app):name(app) {
        DWORD n=GetModuleFileNameW(nullptr,exe,MAX_PATH);
        init(n);
    }
    TrayStartup(LPCWSTR app,LPCWSTR path):name(app) {
        StringCchCopyW(exe,MAX_PATH,path);
        init(wcslen(exe));
    }
    bool enabled() const { return shown==On; }
    bool conflict() const { return shown==Conflict; }
    bool change() const {
        return shown!=Conflict && inspect()==shown && (shown==On?DeleteFileW(file):link(true)) &&
               inspect()==(shown==On?Off:On);
    }
private:
    void init(DWORD n) {
        wchar_t dir[MAX_PATH];
        if (n && n<MAX_PATH && SUCCEEDED(SHGetFolderPathW(nullptr,CSIDL_STARTUP,nullptr,SHGFP_TYPE_CURRENT,dir)) &&
            SUCCEEDED(StringCchPrintfW(file,MAX_PATH,L"%ls\\%ls.lnk",dir,name)))
            shown=inspect();
    }
public:
    void append(HMENU menu,UINT id) const {
        AppendMenuW(menu,shown==On?MF_CHECKED:0,id,L"Start with Windows");
    }
    void toggle(HWND owner) const {
        if (!change())
            MessageBoxW(owner,L"Could not change startup settings. Check the shortcut and permissions in your Startup folder.",name,MB_ICONWARNING);
    }
};
