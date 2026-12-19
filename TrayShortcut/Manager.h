#pragma once
#include "Tools.h"
namespace Tools {
bool integrated(int i,bool requireIcon=false){
    for(auto& s:items) if(s.group && s.visible && index(s.action)==i){
        if(!requireIcon) return true;
        if(!config.enabled || std::find(installed.begin(),installed.end(),s.group)==installed.end()) continue;
        if(i==0 && !TrayActions::send(s.action,s.endpoint.c_str(),true)) continue;
        return true;
    }
    return false;
}
void syncTools(){
    unsigned wanted=0;
    for(auto& s:items) if(s.live && s.visible && index(s.action)>=0){
        bool shown=config.shown(s);
        if(!shown) eachPanel([&](auto& p){if(p.group==s.group) shown=true;});
        if(shown) wanted|=1u<<index(s.action);
    }
    for(int i=0;i<count;i++){
        if(!window(i)) continue;
        bool hide=(config.hidden&(1u<<i)) && integrated(i,true);
        control(i,hide?Bridge::Hide:Bridge::Restore);
        control(i,(wanted&(1u<<i))?Bridge::Subscribe:Bridge::Unsubscribe);
    }
}
void redraw(int i){
    for(auto& s:items) if(s.visible && s.live && index(s.action)==i){
        if(config.shown(s)){
            auto icon=image(s,GetSystemMetrics(SM_CXSMICON));notify(s,icon,NIM_MODIFY);DestroyIcon(icon);
        } else eachPanel([&](auto& p){
            if(p.group!=s.group) return;
            auto it=std::find(p.ids.begin(),p.ids.end(),s.id);
            if(it==p.ids.end() || !p.requested[it-p.ids.begin()]) return;
            auto icon=image(s,p.size);p.setIcon(s.id,icon);
            if(icon) DestroyIcon(icon);
            if(p.hot==it-p.ids.begin()) p.updateTip();
        });
    }
}
void native(int i,LPCWSTR endpoint=L""){
    if(auto h=window(i)){
        DWORD pid=0;GetWindowThreadProcessId(h,&pid);AllowSetForegroundWindow(pid);
        if(i==0 && *endpoint){
            TrayActions::Request req{TrayActions::Output,0,{}};
            lstrcpynW(req.endpoint,endpoint,512);
            COPYDATASTRUCT packet{Bridge::version+2,sizeof(req),&req};
            DWORD_PTR result=0;
            if(SendMessageTimeoutW(h,WM_COPYDATA,(WPARAM)Tray::hwnd,(LPARAM)&packet,SMTO_ABORTIFHUNG,500,&result)
                && result==Bridge::version) return;
        }
        if(compatible(i) && PostMessageW(h,Bridge::control,Bridge::Menu,(LPARAM)Tray::hwnd)) return;
    }
    MessageBoxW(Tray::hwnd,L"Start the updated utility to open its menu.",names[i],MB_ICONINFORMATION);
}
struct Manager {
    UINT hidden=config.hidden;
    std::vector<int> rows;
    int selected(HWND h){
        int row=int(SendDlgItemMessageW(h,100,LB_GETCURSEL,0,0));
        return row<0 || row>=int(rows.size())?-1:rows[row];
    }
    void select(HWND h){
        int i=selected(h);
        auto file=i<0?wstring{}:executablePath(i);
        EnableWindow(GetDlgItem(h,101),i>=0 && !window(i) && !file.empty());
        EnableWindow(GetDlgItem(h,102),i>=0 && compatible(i));
        EnableWindow(GetDlgItem(h,103),!file.empty());
        EnableWindow(GetDlgItem(h,105),i>=0 && integrated(i));
        CheckDlgButton(h,105,i>=0 && (hidden&(1u<<i))?BST_CHECKED:BST_UNCHECKED);
    }
    void refresh(HWND h){
        int prev=selected(h),at=0;
        rows.clear();SendDlgItemMessageW(h,100,LB_RESETCONTENT,0,0);
        for(int i=0;i<count;i++) if(known(i)){
            auto state=window(i)?(compatible(i)?L"Running":L"Incompatible version"):
                executablePath(i).empty()?L"Executable not found":L"Stopped";
            wstring label=wstring(names[i])+L"    /    "+state;
            if(control(i,Bridge::IsHidden)) label+=L"    /    Hidden";
            if(prev==i) at=int(rows.size());
            rows.push_back(i);SendDlgItemMessageW(h,100,LB_ADDSTRING,0,(LPARAM)label.c_str());
        }
        if(rows.empty()) SendDlgItemMessageW(h,100,LB_ADDSTRING,0,(LPARAM)L"No tools found. Choose a folder below.");
        SendDlgItemMessageW(h,100,LB_SETCURSEL,at,0);select(h);
    }
};
INT_PTR CALLBACK manager(HWND h,UINT msg,WPARAM w,LPARAM l){
    auto p=(Manager*)GetWindowLongPtrW(h,DWLP_USER);
    if(msg==WM_INITDIALOG){
        p=(Manager*)l;SetWindowLongPtrW(h,DWLP_USER,l);
        for(auto n:{L"Show warning",L"Ask before starting",L"Start and execute once"}) addChoice(h,106,n);
        selectChoice(h,106,config.startMode);
        p->refresh(h);return TRUE;
    }
    if(!p) return FALSE;
    if(msg==WM_TIMER){KillTimer(h,1);p->refresh(h);return TRUE;}
    if(msg!=WM_COMMAND) return FALSE;
    int i=p->selected(h);
    switch(LOWORD(w)){
    case IDCANCEL:EndDialog(h,0);break;
    case IDOK:config.hidden=p->hidden;config.startMode=choice(h,106);EndDialog(h,1);break;
    case 100:if(HIWORD(w)==LBN_SELCHANGE) p->select(h);break;
    case 101:
        if(i>=0 && startTool(i)) SetTimer(h,1,700,nullptr);
        else MessageBoxW(h,L"Could not start tool.",L"TrayTools",MB_ICONWARNING);
        break;
    case 102:if(i>=0) native(i);break;
    case 103:if(i>=0) start(Tray::hwnd,Action::Locate,executablePath(i));break;
    case 104:p->refresh(h);break;
    case 105:if(i>=0) p->hidden^=1u<<i;break;
    case 107:{
        BROWSEINFOW bi{};bi.hwndOwner=h;bi.lpszTitle=L"Choose a trusted TrayTools folder";
        bi.ulFlags=BIF_RETURNONLYFSDIRS|BIF_NEWDIALOGSTYLE;
        auto id=SHBrowseForFolderW(&bi);
        if(id){
            wchar_t path[MAX_PATH]{};
            if(SHGetPathFromIDListW(id,path)){extra=path;p->refresh(h);}
            CoTaskMemFree(id);
        }
        break;
    }}
    return TRUE;
}
void manage(){
    Manager p;auto before=extra;
    if(DialogBoxParamW(nullptr,MAKEINTRESOURCEW(9),Tray::hwnd,manager,(LPARAM)&p)!=1){extra=before;return;}
    if(before!=extra && RegSetKeyValueW(HKEY_CURRENT_USER,appKey,L"ToolFolder",REG_SZ,extra.c_str(),DWORD((extra.size()+1)*2))){
        extra=before;MessageBoxW(Tray::hwnd,L"Cannot save this folder.",L"TrayTools",MB_ICONWARNING);
    }
    commit();
}
void generate(const std::vector<Choice15>& rows,bool live,bool hideNative){
    auto d=std::find_if(drawers.begin(),drawers.end(),[](auto& entry){return entry.generated;});
    if(d==drawers.end()){
        Drawer fresh;fresh.id=++serial;fresh.name=L"TrayTools";fresh.icon=52;fresh.generated=true;
        drawers.push_back(fresh);d=drawers.end()-1;
    }
    for(auto& a:rows){
        int i=index(a.cmd);if(i<0) continue;
        if(hideNative) config.hidden|=1u<<i;
        if(std::any_of(items.begin(),items.end(),[&](auto& s){
            return s.group==d->id && s.action==a.cmd && s.endpoint==a.endpoint;
        })) continue;
        Shortcut s;s.id=++serial;s.group=d->id;s.target=a.label;s.name=a.label.substr(0,120);
        s.action=a.cmd;s.endpoint=a.endpoint;s.icon=styles15[a.cmd];s.live=live;
        auto sec=std::find_if(d->sections.begin(),d->sections.end(),[&](auto& x){return x.name==names[i];});
        if(sec==d->sections.end()){d->sections.push_back({names[i]});s.section=UINT(d->sections.size());}
        else s.section=UINT(sec-d->sections.begin()+1);
        items.push_back(std::move(s));
    }
    config.enabled=true;
}
INT_PTR CALLBACK wizard(HWND h,UINT msg,WPARAM w,LPARAM l){
    auto rows=(std::vector<Choice15>*)GetWindowLongPtrW(h,DWLP_USER);
    if(msg==WM_INITDIALOG){
        rows=(std::vector<Choice15>*)l;SetWindowLongPtrW(h,DWLP_USER,l);
        for(auto& row:*rows) SendDlgItemMessageW(h,110,LB_ADDSTRING,0,(LPARAM)row.label.c_str());
        SendDlgItemMessageW(h,110,LB_SETHORIZONTALEXTENT,1400,0);
        CheckDlgButton(h,111,BST_CHECKED);SendDlgItemMessageW(h,110,LB_SETSEL,TRUE,-1);return TRUE;
    }
    if(msg!=WM_COMMAND) return FALSE;
    if(LOWORD(w)==IDCANCEL) EndDialog(h,0);
    if(LOWORD(w)==113) SendDlgItemMessageW(h,110,LB_SETSEL,TRUE,-1);
    if(LOWORD(w)==IDOK){
        std::vector<Choice15> selected;
        for(size_t j=0;j<rows->size();j++) if(SendDlgItemMessageW(h,110,LB_GETSEL,j,0)>0) selected.push_back((*rows)[j]);
        if(selected.empty()) return TRUE;
        generate(selected,IsDlgButtonChecked(h,111),IsDlgButtonChecked(h,112));EndDialog(h,1);
    }
    return TRUE;
}
void createDrawer(){
    auto rows=actions();
    rows.erase(std::remove_if(rows.begin(),rows.end(),[](auto& a){return a.cmd==drawerLink;}),rows.end());
    if(rows.empty()){
        MessageBoxW(Tray::hwnd,L"No available actions. Choose a folder in TrayTools Manager.",L"TrayTools",MB_ICONINFORMATION);return;
    }
    if(DialogBoxParamW(nullptr,MAKEINTRESOURCEW(10),Tray::hwnd,wizard,(LPARAM)&rows)==1) commit();
}
}
INT_PTR CALLBACK sectionDialog(HWND h,UINT msg,WPARAM w,LPARAM l){
    auto d=(Drawer*)GetWindowLongPtrW(h,DWLP_USER);
    if(msg==WM_INITDIALOG){
        d=(Drawer*)l;SetWindowLongPtrW(h,DWLP_USER,l);
        SendDlgItemMessageW(h,121,EM_SETLIMITTEXT,80,0);
    } else if(msg!=WM_COMMAND || !d) return FALSE;
    int row=int(SendDlgItemMessageW(h,120,LB_GETCURSEL,0,0));
    bool valid=row>=0 && row<int(d->sections.size());
    auto name=trim(field(h,121));
    if(msg==WM_COMMAND) switch(LOWORD(w)){
    case IDCANCEL:EndDialog(h,0);return TRUE;
    case IDOK:EndDialog(h,1);return TRUE;
    case 120:
        if(valid && HIWORD(w)==LBN_SELCHANGE) SetDlgItemTextW(h,121,d->sections[row].name.c_str());
        return TRUE;
    case 122:case 123:
        if(d->sections.size()>=512 || (LOWORD(w)==122 && name.empty())) return TRUE;
        d->sections.push_back({LOWORD(w)==123?L"":name});break;
    case 124:if(valid && !name.empty()) d->sections[row].name=name;break;
    case 125:
        if(valid){
            d->sections.erase(d->sections.begin()+row);
            for(auto& s:items) if(s.group==d->id && s.section>UINT(row))
                s.section=s.section==UINT(row+1)?0:s.section-1;
        }
        break;
    default:return FALSE;
    }
    SendDlgItemMessageW(h,120,LB_RESETCONTENT,0,0);
    for(auto& sec:d->sections) SendDlgItemMessageW(h,120,LB_ADDSTRING,0,(LPARAM)(sec.name.empty()?L"--- Separator ---":sec.name.c_str()));
    SetDlgItemTextW(h,121,L"");return TRUE;
}
INT_PTR CALLBACK interactionDialog(HWND h,UINT msg,WPARAM w,LPARAM l){
    auto s=(Shortcut*)GetWindowLongPtrW(h,DWLP_USER);
    if(msg==WM_INITDIALOG){
        s=(Shortcut*)l;SetWindowLongPtrW(h,DWLP_USER,l);
        addChoice(h,130,L"Use global setting");int k=0,selected=0;
        if(Tools::index(s->action)==1){
            for(int j=1;j<=3;j++){
                addChoice(h,130,names15[j+1]);SendDlgItemMessageW(h,130,CB_SETITEMDATA,++k,-j);
                if(int(s->secondaryMedia)==j) selected=k;
            }
        }
        for(auto& other:items) if(other.id!=s->id){
            addChoice(h,130,other.name.c_str());SendDlgItemMessageW(h,130,CB_SETITEMDATA,++k,other.id);
            if(s->alternate==other.id) selected=k;
        }
        selectChoice(h,130,selected);CheckDlgButton(h,131,s->wheel);
        EnableWindow(GetDlgItem(h,131),Tools::index(s->action)==1);return TRUE;
    }
    if(msg!=WM_COMMAND) return FALSE;
    if(LOWORD(w)==IDCANCEL) EndDialog(h,0);
    if(LOWORD(w)==IDOK){
        auto v=SendDlgItemMessageW(h,130,CB_GETITEMDATA,choice(h,130),0);
        s->alternate=v>0?UINT(v):0;s->secondaryMedia=v<0?UINT(-v):0;
        s->wheel=IsDlgButtonChecked(h,131)!=0;EndDialog(h,1);
    }
    return TRUE;
}
