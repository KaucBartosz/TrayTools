#pragma once
#include "Icons.h"
#include "State.h"
#include <memory>
#include <process.h>


enum class Action { Preview, Icon, Open, Locate };
constexpr UINT completed=WM_APP+2;
struct Job {
    HWND owner;
    Action action;
    UINT token;
    wstring raw;
    Target target{};
    HICON icon=nullptr;
    LPCWSTR error=nullptr;
    Job* next=nullptr;
    Launch options{};
    ~Job(){ if(icon) DestroyIcon(icon); }
};
void execute(Job& j,decltype(&ShellExecuteExW) launch=ShellExecuteExW){
    auto& t=j.target;
    t=identify(j.raw,j.action==Action::Preview);
    if(!t){ j.error=L"Enter a full path or an HTTP(S) URL."; return; }
    LPCWSTR path=t.path.c_str();
    if(j.action==Action::Preview || j.action==Action::Icon){
        if(!t.web && j.action==Action::Icon){
            SHFILEINFOW info{};
            if(SHGetFileInfoW(path,0,&info,sizeof(info),SHGFI_ICON|SHGFI_SMALLICON)) j.icon=info.hIcon;
        }
        return;
    }
    if(!t.web && GetFileAttributesW(path)==INVALID_FILE_ATTRIBUTES){
        j.error=L"Target unavailable. Check the drive, permissions or path in Edit shortcut.";
        return;
    }
    if(j.action==Action::Locate){
        auto item=ILCreateFromPathW(path);
        HRESULT result=item?SHOpenFolderAndSelectItems(item,0,nullptr,0):E_FAIL;
        ILFree(item);
        if(FAILED(result)) j.error=L"Could not show the file in Explorer.";
        return;
    }
    SHELLEXECUTEINFOW info{}; info.cbSize=sizeof(info);
    info.fMask=SEE_MASK_FLAG_NO_UI|SEE_MASK_NOASYNC;
    info.hwnd=j.owner;
    info.lpFile=path;
    info.nShow=SW_SHOWNORMAL;
    wstring dir;
    if(t.type==L"Application" || t.type==L"Script"){
        dir=t.path.substr(0,t.path.find_last_of(L'\\')+1);
        if(!j.options.dir.empty()) dir=expand(j.options.dir);
        info.lpDirectory=dir.c_str();
        if(!j.options.args.empty()) info.lpParameters=j.options.args.c_str();
        if(j.options.admin) info.lpVerb=L"runas";
        if(j.options.state) info.nShow=j.options.state==1?SW_SHOWMINIMIZED:SW_SHOWMAXIMIZED;
    }
    if(!launch(&info)) j.error=L"Windows could not open this target. Check the default app and permissions.";
}
// Keep worker pointers private. A window message only signals queued results.
SRWLOCK queueLock=SRWLOCK_INIT;
Job* pending=nullptr;
HWND dispatcher=nullptr;
unsigned __stdcall worker(void* data){
    Job* j=static_cast<Job*>(data);
    auto hr=CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED);
    execute(*j);
    if(SUCCEEDED(hr)) CoUninitialize();
    AcquireSRWLockExclusive(&queueLock);
    j->next=pending;
    pending=j;
    if(!PostMessageW(dispatcher,completed,0,0)){
        pending=j->next;
        delete j;
    }
    ReleaseSRWLockExclusive(&queueLock);
    return 0;
}
std::unique_ptr<Job> takeJob(){
    AcquireSRWLockExclusive(&queueLock);
    Job* j=pending;
    if(j) pending=j->next;
    ReleaseSRWLockExclusive(&queueLock);
    return std::unique_ptr<Job>(j);
}
void start(HWND owner,Action action,const wstring& raw,UINT token=0,const Launch& options={}){
    auto job=new Job{owner,action,token,raw};
    job->options=options;
    auto thread=(HANDLE)_beginthreadex(nullptr,0,worker,job,0,nullptr);
    if(thread) CloseHandle(thread);
    else {
        delete job;
        MessageBoxW(owner,L"Could not start a worker thread.",L"TrayShortcut",MB_ICONERROR);
    }
}
void failure(HWND h,Job& j){
    MessageBoxW(h,(wstring(j.error)+L"\n\n"+j.raw).c_str(),L"TrayShortcut",MB_ICONWARNING);
}
wstring field(HWND h,int id){
    HWND control=GetDlgItem(h,id);
    wstring s(GetWindowTextLengthW(control)+1,0);
    s.resize(GetWindowTextW(control,s.data(),int(s.size())));
    return s;
}
void browse(HWND h){
    HMENU m=CreatePopupMenu();
    AppendMenuW(m,0,1,L"File...");
    AppendMenuW(m,0,2,L"Folder...");
    RECT r; GetWindowRect(GetDlgItem(h,11),&r);
    int choice=TrackPopupMenu(m,TPM_RETURNCMD,r.left,r.bottom,0,h,nullptr);
    DestroyMenu(m);
    if(!choice) return;
    IFileOpenDialog* dlg=nullptr;
    if(FAILED(CoCreateInstance(CLSID_FileOpenDialog,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&dlg)))) return;
    DWORD options=0;
    dlg->GetOptions(&options);
    dlg->SetOptions(options|FOS_FORCEFILESYSTEM|FOS_NODEREFERENCELINKS|FOS_NOCHANGEDIR|
                    (choice==2?DWORD(FOS_PICKFOLDERS):0u));
    IShellItem* item=nullptr;
    if(SUCCEEDED(dlg->Show(h)) && SUCCEEDED(dlg->GetResult(&item))){
        PWSTR path=nullptr;
        if(SUCCEEDED(item->GetDisplayName(SIGDN_FILESYSPATH,&path))){
            SetDlgItemTextW(h,10,path);
            CoTaskMemFree(path);
        }
        item->Release();
    }
    dlg->Release();
}
