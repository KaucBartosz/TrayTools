#pragma once
#include "Options.h"

INT_PTR CALLBACK review(HWND h,UINT msg,WPARAM w,LPARAM l){
    if(msg==WM_INITDIALOG){
        auto& c=*(Config*)l;
        wstring text;
        for(auto& d:c.drawers) text+=L"Drawer: "+d.name+L"\r\n";
        for(auto& s:c.items){
            text+=L"\r\n"+s.name+L"  ["+(s.group?c.find(s.group)->name:L"Tray")+L"]";
            if(s.action==launchGroup){
                text+=L" (launch group)";
                for(auto id:s.members) text+=L"\r\n    "+c.item(id)->name;
            } else if(s.action){
                text+=L" (TrayTools action "+std::to_wstring(s.action)+L")";
                if(s.link) text+=L" "+c.find(s.link)->name;
            }
            if(s.launch.admin) text+=L"  (ADMIN)";
            text+=L"\r\n"+s.target+L"\r\n";
            if(!s.launch.args.empty()) text+=L"Arguments: "+s.launch.args+L"\r\n";
            if(!s.launch.dir.empty()) text+=L"Start in: "+s.launch.dir+L"\r\n";
        }
        if(!SetDlgItemTextW(h,50,text.c_str())) EndDialog(h,0);
        return TRUE;
    }
    if(msg==WM_COMMAND && (LOWORD(w)==IDOK || LOWORD(w)==IDCANCEL)){
        EndDialog(h,LOWORD(w)==IDOK);return TRUE;
    }
    return FALSE;
}
bool transfer(HWND h,bool importing){
    wchar_t path[MAX_PATH]{};
    OPENFILENAMEW f{}; f.lStructSize=sizeof(f); f.hwndOwner=h;
    f.lpstrFilter=L"TrayShortcut layout\0*.traylayout\0"; f.lpstrDefExt=L"traylayout";
    f.lpstrFile=path; f.nMaxFile=MAX_PATH; f.Flags=OFN_NOCHANGEDIR|(importing?OFN_FILEMUSTEXIST:OFN_OVERWRITEPROMPT);
    if(!(importing?GetOpenFileNameW(&f):GetSaveFileNameW(&f))) return false;
    bool ok=false;
    Config incoming;
    auto file=CreateFileW(path,importing?GENERIC_READ:GENERIC_WRITE,FILE_SHARE_READ,nullptr,
                          importing?OPEN_EXISTING:CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(file!=INVALID_HANDLE_VALUE){
        DWORD n=0;
        if(importing){
            LARGE_INTEGER len{};
            if(GetFileSizeEx(file,&len) && len.QuadPart>0 && len.QuadPart<=limit){
                Bytes b(size_t(len.QuadPart));
                ok=ReadFile(file,b.data(),DWORD(b.size()),&n,nullptr) && n==b.size() && decode(b,incoming);
            }
        } else {
            auto b=encode(config);
            ok=WriteFile(file,b.data(),DWORD(b.size()),&n,nullptr) && n==b.size();
        }
        CloseHandle(file);
    }
    if(!ok) MessageBoxW(h,L"Could not read or write this layout.",L"TrayShortcut",MB_ICONWARNING);
    if(ok && importing && DialogBoxParamW(nullptr,MAKEINTRESOURCEW(4),h,review,(LPARAM)&incoming)==1){
        // Machine-local automation requires local opt-in.
        incoming.hidden=0;incoming.startMode=0;
        for(auto& d:incoming.drawers) d.startPinned=false;
        assignIds(incoming); config=std::move(incoming); return true;
    }
    return false;
}
