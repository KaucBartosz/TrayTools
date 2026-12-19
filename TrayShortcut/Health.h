#pragma once
#include "Features.h"

struct CheckReport {
    Config snapshot;
    std::vector<wstring> lines;
    int missing=0,unavailable=0,duplicates=0,valid=0;
};
unsigned __stdcall inspectTargets(void* arg){
    std::unique_ptr<std::shared_ptr<CheckReport>> held((std::shared_ptr<CheckReport>*)arg);
    auto& r=**held;
    std::map<wstring,int> seen;
    std::map<wstring,bool> responses;
    ULONGLONG deadline=GetTickCount64()+5000;
    for(auto& s:r.snapshot.items){
        wstring status,key;
        auto t=identify(s.target);
        if(s.action==launchGroup){
            if(s.members.empty()) status=L"Empty group";
        } else if(s.action==drawerLink){
            auto d=r.snapshot.find(s.link);
            if(!d || !r.snapshot.occupied(*d)) status=L"Drawer unavailable";
        } else if(s.action){
            auto command=std::to_wstring(s.action)+L"|"+s.endpoint;
            if(!responses.count(command) && GetTickCount64()<deadline)
                responses[command]=TrayActions::send(s.action,s.endpoint.c_str(),true);
            if(!responses.count(command)) status=L"Check timed out";
            else if(!responses[command]) status=L"Utility or device unavailable";
        } else if(!t) status=L"Invalid target";
        else if(!t.web && GetFileAttributesW(t.path.c_str())==INVALID_FILE_ATTRIBUTES){
            auto err=GetLastError();
            if((err==ERROR_FILE_NOT_FOUND || err==ERROR_PATH_NOT_FOUND) && t.path.size()>2 &&
               t.path[1]==L':' && GetDriveTypeW(t.path.substr(0,3).c_str())==DRIVE_FIXED) status=L"Missing file";
            else status=L"Unavailable";
        }
        if(status.empty()) {r.valid++;status=t.web?L"URL (offline check)":L"OK";}
        else if(status==L"Missing file") r.missing++;
        else r.unavailable++;
        if(s.action!=launchGroup){
            key=s.action?std::to_wstring(s.action)+L"|"+s.endpoint+L"|"+std::to_wstring(s.link):t.path;
            if(!s.action && !t.web && !key.empty()) CharLowerBuffW(key.data(),DWORD(key.size()));
            if(++seen[key]>1){status+=L" / duplicate target";r.duplicates++;}
        }
        r.lines.push_back(status+L"    "+s.name+L"    "+s.target);
    }
    return 0;
}
struct Health {
    HANDLE thread=nullptr;
    std::shared_ptr<CheckReport> report;
    UINT selected=0;
};
INT_PTR CALLBACK healthProc(HWND h,UINT msg,WPARAM w,LPARAM l){
    auto p=(Health*)GetWindowLongPtrW(h,DWLP_USER);
    if(msg==WM_INITDIALOG){
        p=(Health*)l;SetWindowLongPtrW(h,DWLP_USER,l);
        p->report=std::make_shared<CheckReport>();p->report->snapshot=config;
        auto job=new std::shared_ptr<CheckReport>(p->report);
        p->thread=(HANDLE)_beginthreadex(nullptr,0,inspectTargets,job,0,nullptr);
        if(!p->thread){delete job;EndDialog(h,0);return TRUE;}
        SetTimer(h,1,100,nullptr);return TRUE;
    }
    if(!p) return FALSE;
    if(msg==WM_TIMER && WaitForSingleObject(p->thread,0)==WAIT_OBJECT_0){
        KillTimer(h,1);
        auto& report=*p->report;
        auto summary=std::to_wstring(report.valid)+L" valid    "+std::to_wstring(report.missing)+L" missing    "+
            std::to_wstring(report.unavailable)+L" unavailable    "+std::to_wstring(report.duplicates)+L" duplicates";
        SetDlgItemTextW(h,75,summary.c_str());
        SendDlgItemMessageW(h,76,LB_SETHORIZONTALEXTENT,2400,0);
        int i=0;
        for(auto& line:report.lines){
            auto row=SendDlgItemMessageW(h,76,LB_ADDSTRING,0,(LPARAM)line.c_str());
            SendDlgItemMessageW(h,76,LB_SETITEMDATA,row,report.snapshot.items[i++].id);
        }
        return TRUE;
    }
    if(msg==WM_COMMAND){
        int id=LOWORD(w);
        if(id==IDOK || id==IDCANCEL){EndDialog(h,0);return TRUE;}
        auto row=SendDlgItemMessageW(h,76,LB_GETCURSEL,0,0);
        if(row==LB_ERR) return FALSE;
        if(id==79) SendDlgItemMessageW(h,76,LB_DELETESTRING,row,0);
        if(id==77 || id==78 || (id==76 && HIWORD(w)==LBN_DBLCLK)){
            p->selected=UINT(SendDlgItemMessageW(h,76,LB_GETITEMDATA,row,0));
            EndDialog(h,id==78?2:1);
        }
    }
    return FALSE;
}
void health(){
    for(;;){
        Health p;
        auto answer=DialogBoxParamW(nullptr,MAKEINTRESOURCEW(8),Tray::hwnd,healthProc,(LPARAM)&p);
        if(p.thread) CloseHandle(p.thread);
        auto s=config.item(p.selected);if(!s) return;
        if(answer==1) edit(s,0,false);
        else if(answer==2 && MessageBoxW(Tray::hwnd,(L"Remove "+s->name+L" from TrayShortcut?").c_str(),
             L"Health check",MB_YESNO|MB_DEFBUTTON2)==IDYES){deleteItem(s->id);commit();}
        else return;
    }
}
