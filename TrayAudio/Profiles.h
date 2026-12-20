// Stored independently of the original visibility and artwork DWORD.
enum Mode : DWORD { Multiple, Single, Quick };
struct Options {
    DWORD mode,wheel,restore;
};
Options options{Multiple,0,1};
struct Profile {
    wchar_t alias[80];
    int favorite,automatic,priority,start,limit,calls,tone;
    bool valid() const {
        return !alias[79] && priority>=1 && priority<=99 && start>=-1 && start<=100 &&
               limit>=-1 && limit<=100 && (limit<0 || start<=limit);
    }
    int maximum() const { return limit<0?100:limit; }
};
template<class T> bool readSetting(LPCWSTR key,T& value) {
    DWORD size=sizeof(T);
    T temp{};
    if (RegGetValueW(HKEY_CURRENT_USER,settings,key,RRF_RT_REG_BINARY,nullptr,&temp,&size) ||
        size!=sizeof(T)) return false;
    value=temp;
    return true;
}
template<class T> bool writeSetting(HWND w,LPCWSTR key,const T& value) {
    if (!RegSetKeyValueW(HKEY_CURRENT_USER,settings,key,REG_BINARY,&value,sizeof(value))) return true;
    MessageBoxW(w,L"Could not save settings.",L"TrayAudio",MB_ICONWARNING);
    return false;
}
void profileKey(LPWSTR key,LPCWSTR id) {
    StringCchPrintfW(key,540,L"Profile1:%ls",id);
}
Profile loadProfile(LPCWSTR id) {
    wchar_t key[540];
    profileKey(key,id);
    Profile p{};
    if (readSetting(key,p) && p.valid()) return p;
    return Profile{{},0,0,50,-1,-1,0,0};
}
