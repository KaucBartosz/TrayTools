#define TRAY_AUDIO_TEST
#include "TrayAudio.cpp"
#include <cassert>
#include <cstdio>

void checkProfiles() {
    Output a{},b{},c{};
    wchar_t speaker[]=L"speaker",usb[]=L"usb",bt[]=L"bluetooth";
    a.id=speaker; b.id=usb; c.id=bt;
    outputs=&a; a.next=&b; b.next=&c;
    a.profile=loadProfile(a.id);
    assert(a.profile.valid() && a.profile.maximum()==100 && !a.profile.automatic);
    b.profile=Profile{L"Headset",1,1,20,35,70,1,1};
    c.profile=Profile{L"Wireless",1,1,10,-1,50,0,0};
    wchar_t key[540];
    profileKey(key,b.id);
    assert(writeSetting(nullptr,key,b.profile));
    auto saved=loadProfile(b.id);
    assert(!wcscmp(saved.alias,L"Headset") && saved.start==35 && saved.maximum()==70 && saved.calls);
    saved.start=71;
    assert(!saved.valid());
    saved.start=0;
    saved.priority=100;
    assert(!saved.valid());
    Options test{Quick,1,0},loaded{};
    assert(writeSetting(nullptr,L"Options1",test) && readSetting(L"Options1",loaded));
    assert(loaded.mode==Quick && loaded.wheel && !loaded.restore);
    HWND dialog=CreateDialogParamW(GetModuleHandleW(nullptr),MAKEINTRESOURCEW(200),nullptr,editProfile,(LPARAM)&b);
    assert(dialog && GetDlgItemInt(dialog,206,nullptr,FALSE)==35 && IsDlgButtonChecked(dialog,203));
    SetDlgItemTextW(dialog,202,L"Desk");
    SetDlgItemInt(dialog,207,65,FALSE);
    SendMessageW(dialog,WM_COMMAND,IDOK,0);
    DestroyWindow(dialog);
    saved=loadProfile(b.id);
    assert(!wcscmp(saved.alias,L"Desk") && saved.limit==65);
    assert(activationLevel(saved,.9f)==.35f);
    saved.start=-1;
    assert(activationLevel(saved,.2f)==.2f && activationLevel(saved,.9f)==.65f);
    assert(wheelLevel(saved,64,1)==65 && wheelLevel(saved,1,-1)==0);
    a.connected=b.connected=c.connected=true;
    a.wasConnected=true;
    assert(automaticTarget(&a)==&c);
    c.wasConnected=true;
    assert(!automaticTarget(&c));
    b.wasConnected=true;
    assert(!automaticTarget(&a));
    c.connected=false;
    StringCchCopyW(c.previous,512,speaker);
    assert(automaticTarget(&c)==&a);
    options.restore=0;
    assert(automaticTarget(&c)==&b);
    options.restore=1;
    c.connected=true;
    assert(nextFavorite(&a)==&b && nextFavorite(&b)==&c && nextFavorite(&c)==&b);
    c.profile.favorite=0;
    assert(!nextFavorite(&b));
    b.calls=b.muted=true;
    b.level=35;
    wchar_t tip[128];
    assert(describe(b,true,tip) && wcsstr(tip,L"Desk") && wcsstr(tip,L"35%") &&
           wcsstr(tip,L"Muted") && wcsstr(tip,L"Calls"));
    outputs=nullptr;
    puts("Profiles, priority, restore, favorites and tooltip OK");
}

int wmain() {
    assert(SUCCEEDED(CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED)));
    for (unsigned i=0;i<Artwork::count;i++) {
        for (int flags=0;flags<8;flags++) assert(Artwork::get(i,flags&1,flags&2,flags&4));
        assert(Artwork::get(i,false) && Artwork::get(i,true));
        for (int active=0;active<=1;active++) {
            HBITMAP bmp=Artwork::bitmap(i,active,16);
            BITMAP data{};
            assert(bmp && GetObjectW(bmp,sizeof(data),&data));
            auto pixels=(DWORD*)data.bmBits;
            int solid=0,clear=0;
            for (int j=0;j<256;j++) {
                if ((pixels[j]>>24)>200) solid++;
                if (!pixels[j]) clear++;
            }
            assert(solid && clear);
            DeleteObject(bmp);
        }
        Artwork::Picker picker;
        auto m=picker.create(i,firstStyle);
        assert(GetMenuItemCount(m)==int(Artwork::count));
        assert(GetMenuState(m,firstStyle+i,MF_BYCOMMAND)&MF_CHECKED);
        DestroyMenu(m);
    }
    puts("Icon previews and active/inactive states OK");
    StringCchPrintfW(settings,128,L"Software\\TrayTools\\AudioTest-%lu-%llu",GetCurrentProcessId(),GetTickCount64());
    checkProfiles();
    assert(SUCCEEDED(CoCreateInstance(__uuidof(MMDeviceEnumerator),nullptr,CLSCTX_ALL,IID_PPV_ARGS(&devices))));
    levels.window=HWND_MESSAGE;
    scan(nullptr);
    unsigned count=0;
    for (auto p=outputs;p;p=p->next) {
        assert(*p->label && p->visible && find(p->icon.uID)==p);
        readLevel(*p);
        assert(p->level>=0 && p->level<=100);
        detach(*p);
        save(nullptr,*p,count%Artwork::count,count%2==0);
        count++;
    }
    printf("Playback devices: %u\n",count);
    while (outputs) {
        auto p=outputs;
        outputs=p->next;
        CoTaskMemFree(p->id);
        HeapFree(GetProcessHeap(),0,p);
    }
    levels.window=nullptr;
    scan(nullptr);
    unsigned i=0;
    for (auto p=outputs;p;p=p->next,i++) {
        assert(p->style==i%Artwork::count && p->visible==(i%2==0));
    }
    assert(i==count);
    assert(RegDeleteKeyW(HKEY_CURRENT_USER,settings)==ERROR_SUCCESS);
    devices->Release();
    Artwork::clear();
    CoUninitialize();
    puts("Device settings OK");
    return 0;
}
