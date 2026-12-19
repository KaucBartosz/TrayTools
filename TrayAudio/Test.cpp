#define TRAY_AUDIO_TEST
#include "TrayAudio.cpp"
#include <cassert>
#include <cstdio>

int wmain() {
    assert(SUCCEEDED(CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED)));
    for (unsigned i=0;i<Artwork::count;i++) {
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
    assert(SUCCEEDED(CoCreateInstance(__uuidof(MMDeviceEnumerator),nullptr,CLSCTX_ALL,IID_PPV_ARGS(&devices))));
    scan(nullptr);
    unsigned count=0;
    for (auto p=outputs;p;p=p->next) {
        assert(*p->label && p->visible && find(p->icon.uID)==p);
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
    scan(nullptr);
    unsigned i=0;
    for (auto p=outputs;p;p=p->next,i++) {
        assert(p->style==i%Artwork::count && p->visible==(i%2==0));
    }
    assert(i==count);
    if (count) assert(RegDeleteKeyW(HKEY_CURRENT_USER,settings)==ERROR_SUCCESS);
    devices->Release();
    Artwork::clear();
    CoUninitialize();
    puts("Device settings OK");
    return 0;
}
