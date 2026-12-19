#pragma once
#include <mmdeviceapi.h>
#include <propsys.h>
#include <deque>
void edit(Shortcut*,UINT,bool);
void editSpecial(Shortcut*,UINT,bool,bool);
void deleteItem(UINT id){
    config.detach(id);
    items.erase(std::remove_if(items.begin(),items.end(),[&](auto& s){return s.id==id;}),items.end());
}
constexpr LPCWSTR names15[]={L"",L"Audio / ",L"Media / Play or pause",L"Media / Previous",L"Media / Next",
    L"Projector / Duplicate",L"Projector / Extend",L"Network / Open panel",L"Network / Copy IP",
    L"Pointer / Toggle halo",L"Pointer / Toggle laser",L"Pointer / Find cursor",L"Open drawer / ",L"Launch group"};
constexpr int styles15[]={47,21,37,47,47,17,17,32,34,40,41,45,24,10};

struct Choice15 {
    UINT cmd,link;
    wstring label,endpoint;
};
std::vector<Choice15> actions(){
    std::vector<Choice15> list;
    IMMDeviceEnumerator* en=nullptr;
    IMMDeviceCollection* devices=nullptr;
    if(Tools::available(0) && SUCCEEDED(CoCreateInstance(__uuidof(MMDeviceEnumerator),nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&en)))){
        if(SUCCEEDED(en->EnumAudioEndpoints(eRender,DEVICE_STATE_ACTIVE,&devices))){
            UINT count=0;devices->GetCount(&count);
            constexpr PROPERTYKEY friendly={{0xa45c254e,0xdf1c,0x4efd,{0x80,0x20,0x67,0xd1,0x46,0xa8,0x50,0xe0}},14};
            for(UINT i=0;i<count;i++){
                IMMDevice* device=nullptr;
                if(FAILED(devices->Item(i,&device))) continue;
                LPWSTR id=nullptr;
                if(SUCCEEDED(device->GetId(&id))){
                    wstring title=id;
                    IPropertyStore* properties=nullptr;
                    if(SUCCEEDED(device->OpenPropertyStore(STGM_READ,&properties))){
                        PROPVARIANT value{};
                        if(SUCCEEDED(properties->GetValue(friendly,&value)) && value.vt==VT_LPWSTR) title=value.pwszVal;
                        PropVariantClear(&value); properties->Release();
                    }
                    list.push_back({1,0,names15[1]+title,id});
                    CoTaskMemFree(id);
                }
                device->Release();
            }
            devices->Release();
        }
        en->Release();
    }
    for(UINT cmd=2;cmd<=11;cmd++) if(Tools::available(Tools::index(cmd))) list.push_back({cmd,0,names15[cmd],{}});
    for(auto& d:drawers) list.push_back({drawerLink,d.id,names15[drawerLink]+d.name,{}});
    return list;
}
struct ActionPicker {Shortcut& s;std::vector<Choice15> rows;};
INT_PTR CALLBACK pickAction(HWND h,UINT msg,WPARAM w,LPARAM l){
    auto p=(ActionPicker*)GetWindowLongPtrW(h,DWLP_USER);
    if(msg==WM_INITDIALOG){
        p=(ActionPicker*)l;SetWindowLongPtrW(h,DWLP_USER,l);
        int selected=-1,i=0;
        for(auto& a:p->rows){
            SendDlgItemMessageW(h,73,LB_ADDSTRING,0,(LPARAM)a.label.c_str());
            if(p->s.action==a.cmd && p->s.link==a.link && a.endpoint==p->s.endpoint) selected=i;
            ++i;
        }
        SendDlgItemMessageW(h,73,LB_SETHORIZONTALEXTENT,1400,0);
        SendDlgItemMessageW(h,73,LB_SETCURSEL,selected,0);
        SendDlgItemMessageW(h,74,EM_SETLIMITTEXT,120,0);
        SetDlgItemTextW(h,74,p->s.name.c_str());return TRUE;
    }
    if(msg!=WM_COMMAND) return FALSE;
    if(LOWORD(w)==IDCANCEL){EndDialog(h,0);return TRUE;}
    int index=int(SendDlgItemMessageW(h,73,LB_GETCURSEL,0,0));
    if(index<0) return FALSE;
    auto& a=p->rows[index];
    if(LOWORD(w)==73 && HIWORD(w)==LBN_SELCHANGE && !p->s.action)
        SetDlgItemTextW(h,74,a.label.substr(0,120).c_str());
    if(LOWORD(w)==IDOK || (LOWORD(w)==73 && HIWORD(w)==LBN_DBLCLK)){
        auto& s=p->s;
        if(!s.action){s.icon=styles15[a.cmd];s.live=a.cmd<=11;}
        s.name=trim(field(h,74));if(s.name.empty()) s.name=a.label.substr(0,120);
        s.action=a.cmd;s.target=a.label;s.endpoint=a.endpoint;s.link=a.link;
        EndDialog(h,1);
    }
    return TRUE;
}
struct Batch {
    std::vector<Shortcut> candidates;
    Shortcut* group=nullptr;
    bool select=true;
};
INT_PTR CALLBACK batchDialog(HWND h,UINT msg,WPARAM w,LPARAM l){
    auto p=(Batch*)GetWindowLongPtrW(h,DWLP_USER);
    if(msg==WM_INITDIALOG){
        p=(Batch*)l;SetWindowLongPtrW(h,DWLP_USER,l);
        auto g=p->group;
        if(g){
            SetWindowTextW(h,L"Launch group");
            SetDlgItemTextW(h,65,L"Select shortcuts to launch in the order shown.");
            SetDlgItemInt(h,69,g->delay,FALSE);
            SendDlgItemMessageW(h,71,EM_SETLIMITTEXT,120,0);
            SetDlgItemTextW(h,71,g->name.c_str());
        }
        for(int i=67;i<=71;i++) ShowWindow(GetDlgItem(h,i),((i==67)!=bool(g))?SW_SHOW:SW_HIDE);
        int i=0;
        for(auto& s:p->candidates){
            auto line=s.name+L"   /   "+s.target;
            SendDlgItemMessageW(h,66,LB_ADDSTRING,0,(LPARAM)line.c_str());
            bool on=g?std::find(g->members.begin(),g->members.end(),s.id)!=g->members.end():p->select;
            SendDlgItemMessageW(h,66,LB_SETSEL,on,i++);
        }
        SendDlgItemMessageW(h,66,LB_SETHORIZONTALEXTENT,2400,0);
        return TRUE;
    }
    if(msg!=WM_COMMAND) return FALSE;
    if(LOWORD(w)==IDCANCEL) EndDialog(h,0);
    if(LOWORD(w)==72) SendDlgItemMessageW(h,66,LB_SETSEL,TRUE,-1);
    if(LOWORD(w)==IDOK){
        if(SendDlgItemMessageW(h,66,LB_GETSELCOUNT,0,0)<=0){
            MessageBoxW(h,L"Select at least one shortcut.",L"TrayShortcut",MB_ICONINFORMATION);return TRUE;
        }
        auto g=p->group;
        if(g){
            BOOL ok=FALSE;
            auto delay=GetDlgItemInt(h,69,&ok,FALSE);
            auto name=trim(field(h,71));
            if(!ok || delay>60000 || name.empty()){
                MessageBoxW(h,L"Enter a group name and a delay from 0 to 60000 ms.",L"TrayShortcut",MB_ICONWARNING);return TRUE;
            }
            g->members.clear();g->delay=delay;g->name=name;g->action=launchGroup;g->target=names15[launchGroup];
        }
        int i=0;
        for(auto& s:p->candidates) if(SendDlgItemMessageW(h,66,LB_GETSEL,i++,0)>0){
            if(g) g->members.push_back(s.id);
            else {
                if(IsDlgButtonChecked(h,67) && !identify(s.target).web) s.icon=original;
                s.id=++serial;items.push_back(std::move(s));
            }
        }
        EndDialog(h,1);
    }
    return TRUE;
}
void editSpecial(Shortcut* current,UINT group,bool duplicate,bool batch){
    Shortcut s=current?*current:Shortcut{};
    if(!current) s.group=group;
    if(duplicate) s.name=s.name.substr(0,112)+L" (copy)";
    if(batch){
        if(!current){s.icon=10;s.name=L"Launch group";}
        Batch b;b.group=&s;
        for(auto& item:items) if(item.action!=launchGroup) b.candidates.push_back(item);
        if(b.candidates.empty()){MessageBoxW(Tray::hwnd,L"Create a shortcut first.",L"Launch group",MB_ICONINFORMATION);return;}
        if(DialogBoxParamW(nullptr,MAKEINTRESOURCEW(6),Tray::hwnd,batchDialog,(LPARAM)&b)!=1) return;
    } else {
        ActionPicker picker{s,actions()};
        if(picker.rows.empty()){MessageBoxW(Tray::hwnd,L"No tools or drawers found. Choose a tool folder in TrayTools Manager.",L"TrayShortcut",MB_ICONINFORMATION);return;}
        if(DialogBoxParamW(nullptr,MAKEINTRESOURCEW(7),Tray::hwnd,pickAction,(LPARAM)&picker)!=1) return;
    }
    if(current && !duplicate) *current=std::move(s);
    else {s.id=++serial;items.push_back(std::move(s));}
    commit();
}
Shortcut suggested(const wstring& raw,UINT group){
    auto t=identify(raw,true);
    Shortcut s;s.target=raw;s.name=t.label.substr(0,120);s.icon=t.icon;s.group=group;
    return s;
}
void addBatch(Batch& b){
    if(b.candidates.empty()){
        MessageBoxW(Tray::hwnd,L"No supported targets found.",L"TrayShortcut",MB_ICONINFORMATION);return;
    }
    if(DialogBoxParamW(nullptr,MAKEINTRESOURCEW(6),Tray::hwnd,batchDialog,(LPARAM)&b)==1) commit();
}
Batch discover(const wstring& root,UINT group){
    Batch b;
    int i=0;
    for(wstring tool:{L"TrayAudio",L"TrayMediaControl",L"TrayNetwork",L"TrayPointer",L"TrayProjector"}){
        int icons[]={21,37,32,45,17};
        for(auto path:{root+L"\\"+tool+L".exe",root+L"\\"+tool+L"\\"+tool+L".exe"}){
            auto attr=GetFileAttributesW(path.c_str());
            if(attr==INVALID_FILE_ATTRIBUTES || (attr&FILE_ATTRIBUTE_DIRECTORY)) continue;
            auto s=suggested(path,group);s.icon=icons[i];b.candidates.push_back(s);break;
        }
        i++;
    }
    return b;
}
void findTools(UINT group,bool manual){
    wchar_t file[MAX_PATH]{};
    wstring root;
    if(manual){
        BROWSEINFOW bi{};bi.hwndOwner=Tray::hwnd;bi.lpszTitle=L"Choose the TrayTools folder";
        bi.ulFlags=BIF_RETURNONLYFSDIRS|BIF_NEWDIALOGSTYLE;
        auto pidl=SHBrowseForFolderW(&bi);
        if(!pidl) return;
        bool ok=SHGetPathFromIDListW(pidl,file);CoTaskMemFree(pidl);if(!ok) return;
        root=file;
    } else {
        GetModuleFileNameW(nullptr,file,MAX_PATH);
        root=file;root.resize(root.rfind(L'\\'));
        auto slash=root.rfind(L'\\');
        if(slash!=wstring::npos && !_wcsicmp(root.c_str()+slash+1,L"TrayShortcut")) root.resize(slash);
    }
    auto batch=discover(root,group);addBatch(batch);
}
std::deque<Shortcut> queue15;
UINT spacing=0;
void runNext();
void openItem(Shortcut& s){
    if(!s.action){start(Tray::hwnd,Action::Open,s.target,0,s.launch);return;}
    if(s.action==launchGroup){
        if(!queue15.empty()){
            MessageBoxW(Tray::hwnd,L"A launch group is already running.",L"TrayShortcut",MB_ICONINFORMATION);return;
        }
        for(auto id:s.members) if(auto entry=config.item(id)) queue15.push_back(*entry);
        if(!queue15.empty()){spacing=s.delay;runNext();return;}
    } else if(s.action==drawerLink){
        auto d=config.find(s.link);
        if(d && config.occupied(*d)){panel.show(d->id,true);return;}
    } else if(Tools::onDemand(s) || TrayActions::send(s.action,s.endpoint.c_str(),false)) return;
    MessageBoxW(Tray::hwnd,(s.name+L"\nAction unavailable. Check the updated utility, device or drawer contents.").c_str(),
        L"TrayShortcut",MB_ICONWARNING);
}
void runNext(){
    KillTimer(Tray::hwnd,102);
    if(queue15.empty()) return;
    auto s=std::move(queue15.front());queue15.pop_front();
    openItem(s);
    if(!queue15.empty()) SetTimer(Tray::hwnd,102,std::max(1u,spacing),nullptr);
}
