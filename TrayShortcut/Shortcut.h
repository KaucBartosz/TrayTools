#pragma once
#include <windows.h>
#include <shlobj.h>
#include <string>
#include <vector>
#include <algorithm>
#include <cwctype>
using std::wstring;

constexpr DWORD colors[]={0x57e3ae,0x38d9f5,0x62dd75,0x5599ff,0xb8ed55,0xa78bfa,
                          0xffd54a,0xff70bd,0xff984d,0xff6262,0xffffff,0xa0a0a0};
constexpr int original=48;
struct Launch {
    wstring args,dir;
    int state=0;
    bool admin=false;
};
constexpr int customIcon=49, side=48;
struct Shortcut {
    wstring key,target,name;
    int icon=47;
    DWORD rgb=colors[0];
    bool visible=true;
    UINT id=0;
    UINT group=0;
    Launch launch{};
    std::vector<DWORD> pixels{};
    UINT action=0,link=0,delay=500;
    std::vector<UINT> members{};
    wstring endpoint{};
    bool live=false,wheel=false;
    UINT secondaryMedia=0,alternate=0,section=0;
};
wstring trim(wstring s){
    auto start=s.find_first_not_of(L" \t\r\n");
    return start==wstring::npos?L"":s.substr(start,s.find_last_not_of(L" \t\r\n")-start+1);
}
wstring clean(wstring s){
    s=trim(s);
    if(s.size()>1 && s.front()==L'"' && s.back()==L'"') s=s.substr(1,s.size()-2);
    return s;
}
wstring expand(const wstring& s){
    if(s.find(L'%')==wstring::npos) return s;
    DWORD n=ExpandEnvironmentStringsW(s.c_str(),nullptr,0);
    if(!n || n>32768) return {};
    wstring out(n,0);
    DWORD used=ExpandEnvironmentStringsW(s.c_str(),out.data(),n);
    if(!used || used>n) return {};
    out.resize(used-1);
    return out;
}
struct Target {
    wstring path,label,type;
    int icon=25;
    bool web=false;
    explicit operator bool() const { return !type.empty(); }
};
Target identify(const wstring& raw,bool checkFolder=false){
    Target t;
    auto s=clean(raw);
    if(s.empty() || s.find_first_of(L"\"\r\n\t")!=wstring::npos) return {};
    size_t prefix=!_wcsnicmp(s.c_str(),L"https://",8)?8:!_wcsnicmp(s.c_str(),L"http://",7)?7:0;
    if(prefix){
        auto host=s.substr(prefix,s.find_first_of(L"/?#",prefix)-prefix);
        if(host.empty() || host[0]==L':' || s.find_first_of(L" \\")!=wstring::npos) return {};
        return {s,host,L"Website",32,true};
    }
    s=expand(s);
    std::replace(s.begin(),s.end(),L'/',L'\\');
    if(s.size()<3 || s.find_first_of(L"\"<>|?*\r\n")!=wstring::npos) return {};
    bool unc=s.substr(0,2)==L"\\\\" && s[2]!=L'.' && s[2]!=L'\\';
    if(!(unc || (iswalpha(s[0]) && s[1]==L':' && s[2]==L'\\')) ||
       s.find(L':',unc?0:2)!=wstring::npos) return {};
    t.path=s;
    bool folder=s.back()==L'\\';
    if(checkFolder){
        DWORD a=GetFileAttributesW(s.c_str());
        if(a!=INVALID_FILE_ATTRIBUTES) folder=(a&FILE_ATTRIBUTE_DIRECTORY)!=0;
    }
    while(s.size()>3 && s.back()==L'\\') s.pop_back();
    auto label=s.substr(s.find_last_of(L'\\')+1);
    t.label=label.empty()?s:label;
    if(folder){ t.icon=24; t.type=L"Folder"; return t; }
    size_t dot=label.rfind(L'.');
    auto ext=dot==wstring::npos?L"":label.c_str()+dot;
    if(!_wcsicmp(ext,L".exe")){ t.type=L"Application"; t.icon=17; }
    else if(!_wcsicmp(ext,L".cmd") || !_wcsicmp(ext,L".bat")){ t.type=L"Script"; t.icon=26; }
    else if(!_wcsicmp(ext,L".lnk")){ t.type=L"Windows shortcut"; t.icon=47; }
    else t.type=checkFolder?L"File":L"File or folder";
    if(dot && dot!=wstring::npos && t.icon!=25) t.label.resize(dot);
    return t;
}

constexpr wchar_t settings[]=L"Software\\TrayTools\\TrayShortcut\\Shortcuts";
// Legacy v1.0 records remain intact after migration.
#ifdef LEGACY_TEST
// A single registry value per shortcut keeps edits atomic. The first field is versioned.
bool save(Shortcut& s,LPCWSTR root=settings){
    if(s.key.empty()){
        GUID g; wchar_t key[40];
        if(FAILED(CoCreateGuid(&g)) || !StringFromGUID2(g,key,40)) return false;
        s.key=key;
    }
    wchar_t header[32];
    swprintf(header,32,L"1 %02d %06lx %d\n",s.icon,s.rgb,int(s.visible));
    wstring record=header+s.name+L"\n"+s.target;
    return RegSetKeyValueW(HKEY_CURRENT_USER,root,s.key.c_str(),REG_SZ,record.c_str(),
                           DWORD((record.size()+1)*sizeof(wchar_t)))==ERROR_SUCCESS;
}
bool removeEntry(const Shortcut& s,LPCWSTR root=settings){
    return RegDeleteKeyValueW(HKEY_CURRENT_USER,root,s.key.c_str())==ERROR_SUCCESS;
}
#endif
std::vector<Shortcut> load(LPCWSTR root=settings){
    HKEY h;
    std::vector<Shortcut> out;
    if(RegOpenKeyExW(HKEY_CURRENT_USER,root,0,KEY_QUERY_VALUE,&h)) return out;
    std::vector<wchar_t> buf(33000);
    for(DWORD i=0;;++i){
        wchar_t key[40]; DWORD len=40,bytes=DWORD(buf.size()*2),kind;
        auto err=RegEnumValueW(h,i,key,&len,nullptr,&kind,(BYTE*)buf.data(),&bytes);
        if(err==ERROR_MORE_DATA) continue;
        if(err) break;
        if(kind!=REG_SZ || bytes<32 || bytes%2 || buf[bytes/2-1]) continue;
        wstring r(buf.data(),bytes/2-1);
        auto p=r.find(L'\n',14);
        if(r[13]!=L'\n' || p==wstring::npos || p<=14 || p>134 ||
           r.find_first_of(L"\r\0",0,2)!=wstring::npos || r.find(L'\n',p+1)!=wstring::npos) continue;
        Shortcut s; int visible;
        if(swscanf(r.c_str(),L"1 %2d %6lx %1d",&s.icon,&s.rgb,&visible)!=3 ||
           s.icon<0 || s.icon>48 || s.rgb>0xffffff) continue;
        s.key=key; s.visible=visible!=0; s.name=r.substr(14,p-14); s.target=r.substr(p+1);
        if(!s.target.empty()) out.push_back(s);
    }
    RegCloseKey(h);
    return out;
}
