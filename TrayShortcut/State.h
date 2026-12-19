#pragma once
#include "Shortcut.h"

#include <map>
#include "../TrayBridge.h"
constexpr UINT drawerLink=12,launchGroup=13;
struct Timing {
    UINT open=200,close=350;
    bool autoClose=true,after=true;
};
struct Section {wstring name;bool collapsed=false;};
struct Drawer : Shortcut {
    std::vector<Section> sections;
    bool remember=false,locked=false,startPinned=false,positioned=false;
    int x=0,y=0;
    wstring monitor;
    bool generated=false;
    Timing timing;
    bool inherit=true,top=true,title=true,alpha=false,paths=false;
    int layout=0,theme=0,gap=10;
    bool hover=true,labels=false;
    int size=28,cols=0;
    Drawer(){ name=L"Shortcut Drawer"; icon=48; }
};
struct Config {
    std::vector<Shortcut> items;
    std::vector<Drawer> drawers;
    bool enabled=true;
    Timing defaults;
    UINT hidden=0,startMode=0;
    int middle=1;
    Shortcut* item(UINT id){
        for(auto& s:items) if(s.id==id) return &s;
        return nullptr;
    }
    void detach(UINT id){
        for(auto& s:items){
            if(s.alternate==id) s.alternate=0;
            if(s.link==id) s.link=0;
            s.members.erase(std::remove(s.members.begin(),s.members.end(),id),s.members.end());
        }
    }
    Drawer* find(UINT id){
        for(auto& d:drawers) if(d.id==id) return &d;
        return nullptr;
    }
    bool shown(const Shortcut& s) const {return s.visible && (!enabled || !s.group);}
    bool occupied(const Drawer& d) const {
        return enabled && std::any_of(items.begin(),items.end(),[&](auto& s){return s.visible && s.group==d.id;});
    }
    void moveAll(UINT from,UINT to){
        for(auto& s:items) if((!from || s.group==from) && s.group!=to){s.group=to;s.section=0;}
        if(to) enabled=true;
    }
};
Config config;
auto& items=config.items;
auto& drawers=config.drawers;
UINT serial=0;
#ifdef LEGACY_TEST
wstring testRoot=L"Software\\TrayTools\\TrayShortcutTest-"+std::to_wstring(GetCurrentProcessId());
LPCWSTR appKey=testRoot.c_str();
#else
constexpr wchar_t appKey[]=L"Software\\TrayTools\\TrayShortcut";
#endif
constexpr DWORD limit=16*1024*1024;
using Bytes=std::vector<BYTE>;

// File and registry use the same length-prefixed UTF-16 snapshot. No pointers or handles.
struct Writer {
    Bytes b;
    void put(const void* p,size_t n){
        auto src=(const BYTE*)p;
        if(n) b.insert(b.end(),src,src+n);
    }
    void num(UINT v){ put(&v,4); }
    void str(const wstring& s){num(UINT(s.size())); put(s.data(),2*s.size());}
};
Bytes encode(const Config& c){
    Writer w;
    w.num(0x17315354); w.num(c.enabled); w.num(c.middle);w.num(c.hidden);w.num(c.startMode);
    auto timing=[&](const Timing& t){w.num(t.open);w.num(t.close);w.num(t.autoClose);w.num(t.after);};
    timing(c.defaults);
    w.num(UINT(c.drawers.size())); w.num(UINT(c.items.size()));
    for(auto& d:c.drawers){
        w.num(d.id); w.str(d.name); w.num(d.icon); w.num(d.rgb);
        w.num(d.size); w.num(d.cols); w.num(d.hover); w.num(d.labels);
        timing(d.timing);w.num(d.inherit);w.num(d.top);w.num(d.title);w.num(d.alpha);w.num(d.paths);
        w.num(d.layout);w.num(d.theme);w.num(d.gap);
        w.num(d.remember);w.num(d.locked);w.num(d.startPinned);w.num(d.positioned);
        w.num(d.x);w.num(d.y);w.str(d.monitor);w.num(d.generated);
        w.num(UINT(d.sections.size()));
        for(auto& section:d.sections){w.str(section.name);w.num(section.collapsed);}
    }
    for(auto& s:c.items){
        w.str(s.name); w.str(s.target); w.num(s.visible); w.num(s.icon); w.num(s.rgb); w.num(s.group);
        w.str(s.launch.args); w.str(s.launch.dir); w.num(s.launch.state); w.num(s.launch.admin);
        w.num(s.id);w.num(s.action);w.num(s.link);w.num(s.delay);w.str(s.endpoint);
        w.num(UINT(s.members.size()));
        for(auto id:s.members) w.num(id);
        w.num(s.live);w.num(s.wheel);w.num(s.secondaryMedia);w.num(s.alternate);w.num(s.section);
        if(s.icon==customIcon) w.put(s.pixels.data(),s.pixels.size()*4);
    }
    return std::move(w.b);
}
struct Reader {
    const Bytes& b;
    size_t pos=0;
    bool ok=true;
    bool take(void* dst,size_t n){
        if(!ok || n>b.size()-pos) return ok=false;
        if(n) memcpy(dst,b.data()+pos,n);
        pos+=n; return true;
    }
    UINT num(UINT max=UINT_MAX){
        UINT n=0;
        if(!take(&n,4) || n>max){ok=false; return 0;}
        return n;
    }
    wstring str(UINT max=32767){
        wstring s(num(max),0);
        if(!take(s.data(),s.size()*2) || s.find_first_of(L"\0\r\n",0,3)!=wstring::npos) ok=false;
        return s;
    }
};
bool decode(const Bytes& data,Config& result){
    Reader r{data};
    auto version=r.num();
    bool latest=version==0x17315354;
    bool modern=latest || version==0x15315354;
    if(data.size()>limit || (!modern && version!=0x13315354)) return false;
    auto timing=[&](Timing& t){t.open=r.num(60000);t.close=r.num(60000);t.autoClose=r.num(1);t.after=r.num(1);};
    std::map<UINT,UINT> types;
    Config c;
    c.enabled=r.num(1); c.middle=r.num(3);
    if(latest){c.hidden=r.num(31);c.startMode=r.num(2);}
    if(modern) timing(c.defaults);
    UINT nd=r.num(1000),ns=r.num(10000);
    for(UINT i=0;i<nd;i++){
        Drawer d;
        d.id=r.num(0x7fffffff); d.name=r.str(120); d.icon=r.num(55); d.rgb=r.num(0xffffff);
        d.size=r.num(36); d.cols=r.num(8); d.hover=r.num(1); d.labels=r.num(1);
        if(modern){
            timing(d.timing);d.inherit=r.num(1);d.top=r.num(1);d.title=r.num(1);d.alpha=r.num(1);d.paths=r.num(1);
            d.layout=r.num(2);d.theme=r.num(2);d.gap=r.num(24);
        }
        if(latest){
            d.remember=r.num(1);d.locked=r.num(1);d.startPinned=r.num(1);d.positioned=r.num(1);
            d.x=int(r.num());d.y=int(r.num());d.monitor=r.str(64);d.generated=r.num(1);
            auto count=r.num(512);
            for(UINT j=0;j<count;j++) d.sections.push_back({r.str(80),bool(r.num(1))});
            if(d.x < -1000000 || d.x>1000000 || d.y < -1000000 || d.y>1000000) return false;
        }
        if(!r.ok || !d.id || c.find(d.id) || d.name.empty() || d.icon<48 ||
            (d.size!=20 && d.size!=28 && d.size!=36) ||
            (d.cols && d.cols!=4 && d.cols!=6 && d.cols!=8)) return false;
        c.drawers.push_back(d);
    }
    for(UINT i=0;i<ns;i++){
        Shortcut s;
        s.name=r.str(120); s.target=r.str(); s.visible=r.num(1); s.icon=r.num(customIcon);
        s.rgb=r.num(0xffffff); s.group=r.num(); s.launch.args=r.str(); s.launch.dir=r.str();
        s.launch.state=r.num(2); s.launch.admin=r.num(1);
        if(modern){
            s.id=r.num();s.action=r.num(launchGroup);s.link=r.num();s.delay=r.num(60000);s.endpoint=r.str(511);
            UINT n=r.num(10000);
            if(!s.id || !types.emplace(s.id,s.action).second || (n && s.action!=launchGroup) ||
               (s.link && (s.action!=drawerLink || !c.find(s.link))) ||
               (s.action && s.icon==original) || (s.action==TrayActions::Output)!=!s.endpoint.empty()) return false;
            for(UINT j=0;j<n;j++) s.members.push_back(r.num());
        }
        if(latest){
            s.live=r.num(1);s.wheel=r.num(1);s.secondaryMedia=r.num(3);s.alternate=r.num();s.section=r.num(512);
            if(s.section && (!c.find(s.group) || c.find(s.group)->sections.size()<s.section)) return false;
        }
        if(s.icon==customIcon){ s.pixels.resize(side*side); r.take(s.pixels.data(),side*side*4); }
        if(!r.ok || s.name.empty() || s.target.empty() || (s.group && !c.find(s.group))) return false;
        c.items.push_back(std::move(s));
    }
    if(!r.ok || r.pos!=data.size()) return false;
    for(auto& s:c.items) if(s.alternate && (!types.count(s.alternate) || s.alternate==s.id)) return false;
    for(auto& s:c.items) for(auto id:s.members)
        if(!types.count(id) || types[id]==launchGroup) return false;
    result=std::move(c); return true;
}
void assignIds(Config& c){
    std::map<UINT,UINT> groups,entries;
    for(auto& d:c.drawers){ groups[d.id]=++serial;d.id=serial; }
    for(auto& s:c.items){ entries[s.id]=++serial;s.id=serial; }
    for(auto& s:c.items){
        if(s.group) s.group=groups.at(s.group);
        if(s.alternate) s.alternate=entries.at(s.alternate);
        if(s.link) s.link=groups.at(s.link);
        for(auto& id:s.members) id=entries.at(id);
    }
}
bool persist(const Config& c,LPCWSTR root=appKey){
    auto b=encode(c);
    Config check;
    return decode(b,check) && !RegSetKeyValueW(HKEY_CURRENT_USER,root,L"Layout17",REG_BINARY,b.data(),DWORD(b.size()));
}
bool restore(Config& c,LPCWSTR root=appKey,LPCWSTR legacy=settings){
    DWORD n=0;
    LPCWSTR value=L"Layout17";
    auto err=RegGetValueW(HKEY_CURRENT_USER,root,value,RRF_RT_REG_BINARY,nullptr,nullptr,&n);
    if(err==ERROR_FILE_NOT_FOUND || err==ERROR_PATH_NOT_FOUND){
        value=L"Layout15";
        err=RegGetValueW(HKEY_CURRENT_USER,root,value,RRF_RT_REG_BINARY,nullptr,nullptr,&n);
    }
    if(err==ERROR_FILE_NOT_FOUND || err==ERROR_PATH_NOT_FOUND){
        value=L"Layout13";
        err=RegGetValueW(HKEY_CURRENT_USER,root,value,RRF_RT_REG_BINARY,nullptr,nullptr,&n);
    }
    if(err==ERROR_FILE_NOT_FOUND || err==ERROR_PATH_NOT_FOUND){
        c=Config{}; c.items=load(legacy); c.drawers.emplace_back();
    } else {
        if(err || n>limit) return false;
        Bytes data(n);
        if(RegGetValueW(HKEY_CURRENT_USER,root,value,RRF_RT_REG_BINARY,nullptr,data.data(),&n) ||
           !decode(data,c)) return false;
    }
    assignIds(c);
    return true;
}
