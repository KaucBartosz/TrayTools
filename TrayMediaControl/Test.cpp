#define TRAY_SETTINGS_TEST
#include <cstdio>
#include <windows.h>
static int mediaKeys;
static UINT testInput(UINT count,INPUT* keys,int) {
    if(count==2 && keys[0].ki.wVk==VK_MEDIA_PLAY_PAUSE && keys[1].ki.dwFlags==KEYEVENTF_KEYUP)
        ++mediaKeys;
    return count;
}
#define SendInput testInput
#include "TrayMediaControl.cpp"
#undef SendInput
#include <initializer_list>
#include <cassert>
void appearanceTests() {
    using namespace Look;
    DWORD rgb=0;
    assert(parse(L"#00ffBA",rgb) && rgb==0xffba);
    assert(!parse(L"123",rgb) && !parse(L"00000g",rgb));
    assert(shapeFor(4,true)==Pause && shapeFor(5,true)==Play && shapeFor(0,false)==Play);
    cfg.mode=2;
    for(int shape=ShadowApple;shape<=Butterfly;shape++) {
        for(unsigned i=0;i<ARRAYSIZE(effects);i++) if(effects[i]==shape) cfg.effect=i;
        assert(cfg.valid() && shapeFor(4,true)==shape && shapeFor(5,true)==Play);
        for(int f=0;f<frames;f++) {
            int white=0;
            for(int x=0;x<16;x++) for(int y=0;y<16;y++) {
                DWORD p=shadowPixel(shape,x,y,f);
                assert(p==0xff000000u || p==0xffffffffu);
                white+=p==0xffffffffu;
            }
            assert(white>0 && white<256);
        }
    }
    for(unsigned i=0;i<ARRAYSIZE(effects);i++) {
        int shape=effects[i];
        if(shape<Zombie) continue;
        cfg.effect=i;
        assert(cfg.valid() && shapeFor(4,true)==shape);
        auto first=sceneFrame(shape,0,effectColors());
        bool moving=false;
        for(int f=0;f<frames;f++) {
            auto a=sceneFrame(shape,f,effectColors());
            auto b=sceneFrame(shape,f,{0x123456,0xabcdef,0,1});
            assert((memcmp(&a,&b,sizeof(a))==0)==fixedColors(shape));
            moving|=memcmp(&a,&first,sizeof(a))!=0;
            bool visible=false;
            for(auto& row:a.pixels) for(auto pixel:row) visible|=pixel!=0;
            assert(visible);
        }
        assert(moving);
        if(reactiveScene(shape)) {
            assert(supportsAudio(shape));
            MusicResponse response;
            response.update(0);
            auto quiet=sceneFrame(shape,0,effectColors(),&response);
            response.update(1);
            auto loud=sceneFrame(shape,0,effectColors(),&response);
            assert(memcmp(&quiet,&loud,sizeof(quiet))!=0);
            assert(response.ages[0]==4);
            for(int j=0;j<16;j++) response.update(1);
            assert(response.next==1 && response.ages[0]==16);
            response.update(0);
            response.update(.6f);
            assert(response.ages[1]==4);
            auto icon=render(1,shape,0,true,false,true);
            assert(icon && DestroyIcon(icon));
        }
    }
    MusicResponse pulses;
    pulses.update(.35f,true);
    assert(pulses.beat && pulses.level==1);
    pulses.update(.35f,true);
    assert(!pulses.beat && pulses.level<1);
    cfg.mode=1;
    assert(shapeFor(4,true)==Play && shapeFor(5,true)==Pause && shapeFor(3,true)==Stop);
    for(unsigned i=0;i<ARRAYSIZE(themes);i++) { theme(i); assert(cfg.valid()); }
    theme(1);
    assert(shapeFor(4,true)==Wave && shapeFor(0,false)==Note);
    cfg.rgb[2]=0x123456;
    assert(!RegSetKeyValueW(HKEY_CURRENT_USER,Volume::key,L"Appearance",REG_BINARY,&cfg,offsetof(Settings,paint)));
    cfg=Settings{};
    load();
    assert(cfg.rgb[2]==0x123456 && !effectColors().custom);
    cfg.paint[1]={0xff0000,0x0000ff,0,1};
    cfg.paint[2]={0x44cc00,0x123456,1,1};
    theme(1);
    cfg.rgb[2]=0x123456;
    assert(!RegSetKeyValueW(HKEY_CURRENT_USER,Volume::key,L"Appearance",REG_BINARY,&cfg,previousSize));
    cfg=Settings{};
    load();
    assert(cfg.effect==1 && cfg.paint[1].fg==0xff0000 && !cfg.paint[13].custom);
    cfg.source=2; cfg.fps=12; cfg.gain=75;
    assert(!RegSetKeyValueW(HKEY_CURRENT_USER,Volume::key,L"Appearance",REG_BINARY,&cfg,
        offsetof(Settings,paint)+29*sizeof(EffectColors)));
    cfg=Settings{}; load();
    assert(cfg.profiles[18].source==2 && cfg.profiles[18].fps==12 && cfg.profiles[18].gain==75);
    assert(cfg.profiles[29].fps==10 && cfg.profiles[29].source==0);
    cfg.paint[17]={0x991122,0,1,1};
    assert(!RegSetKeyValueW(HKEY_CURRENT_USER,Volume::key,L"Appearance",REG_BINARY,&cfg,seasonalSize));
    cfg=Settings{};
    load();
    assert(cfg.paint[17].fg==0x991122 && !cfg.paint[19].custom);
    assert(save());
    cfg=Settings{};
    load();
    assert(cfg.rgb[2]==0x123456 && cfg.effect==1);
    assert(blend(effectColors(),128)==0xff80007fu);
    assert(blend(cfg.paint[2],255)==0xff44cc00u && !blend(cfg.paint[2],0));
    cfg.effect=77;
    assert(!save());
    cfg=Settings{};
    for(int s=0;s<Custom;s++) {
        int count=0;
        for(int x=0;x<16;x++) for(int y=0;y<16;y++) count+=pixel(s,x,y,0,false);
        assert(count && count<256);
        HICON icon=render(0,s,0);
        assert(icon && DestroyIcon(icon));
    }
    HICON custom=imported(L"..\\TrayAudio\\ikony\\01.ico",16,true,0xff00ff,100);
    assert(custom && DestroyIcon(custom));
    custom=imported(L"..\\TrayAudio\\ikony\\zestawienie.png",32,false,0,100);
    assert(custom && DestroyIcon(custom));
    Bridge::hidden=true;
    auto h=CreateDialogParamW(GetModuleHandleW(nullptr),MAKEINTRESOURCEW(200),nullptr,settings,0);
    assert(h && GetDlgItem(h,73));
    proc(Tray::hwnd,Tray::callback,1,WM_LBUTTONUP);
    assert(mediaKeys==1);
    select(10,2);
    SendMessageW(h,WM_COMMAND,MAKEWPARAM(10,CBN_SELCHANGE),0);
    assert(cfg.mode==2 && cfg.rgb[1]==0x1db954);
    SetDlgItemTextW(h,50,L"#abcdef");
    assert(cfg.rgb[0]==0xabcdef);
    SetDlgItemTextW(h,53,L"#123456");
    SetDlgItemTextW(h,54,L"#654321");
    assert(!effectColors().transparent);
    SendDlgItemMessageW(h,91,BM_CLICK,0,0);
    assert(effectColors().fg==0x654321 && effectColors().bg==0x123456);
    SendDlgItemMessageW(h,86,BM_CLICK,0,0);
    assert(effectColors().transparent);
    auto choose=[&](int index) {
        gallery.page=index/pageSize;
        gallery.refresh(h);
        SendDlgItemMessageW(h,300+index%pageSize,BM_CLICK,0,0);
        assert(cfg.effect==index);
    };
    choose(1);
    SetDlgItemTextW(h,53,L"#987654");
    choose(7);
    assert(!IsWindowEnabled(GetDlgItem(h,63)));
    for(int cat=0;cat<int(ARRAYSIZE(categories));cat++) {
        select(94,cat); SendMessageW(h,WM_COMMAND,MAKEWPARAM(94,CBN_SELCHANGE),0);
        if(cat==2) assert(gallery.count==15);
        if(cat==3) assert(gallery.count==10);
        if(cat==1) assert(!gallery.count);
    }
    select(94,0); SendMessageW(h,WM_COMMAND,MAKEWPARAM(94,CBN_SELCHANGE),0);
    SendDlgItemMessageW(h,98,BM_CLICK,0,0);
    assert(gallery.page==1);
    SendDlgItemMessageW(h,97,BM_CLICK,0,0);
    assert(gallery.page==0);
    for(unsigned i=13;i<ARRAYSIZE(effects);i++) {
        choose(i);
        assert(cfg.effect==int(i));
        assert(!!IsWindowEnabled(GetDlgItem(h,15))==supportsAudio(effects[i]));
        assert(!!IsWindowEnabled(GetDlgItem(h,63))!=fixedColors(effects[i]));
    }
    choose(29);
    SendDlgItemMessageW(h,87,BM_CLICK,0,0);
    for(int id:{15,16,18,19,23}) {
        select(id,2);
        SendMessageW(h,WM_COMMAND,MAKEWPARAM(id,CBN_SELCHANGE),0);
    }
    for(int id:{88,89,93}) SendDlgItemMessageW(h,id,BM_CLICK,0,0);
    choose(30);
    assert(!cfg.options().source && shuffleChoice(42)==29);
    choose(29);
    assert(save());
    cfg=Settings{}; load();
    auto o=cfg.options();
    assert(o.favorite && o.beat && o.speed && o.fps==7 && o.source==2 && o.band==2 && o.hue==2 && cfg.shuffle);
    select(94,1); SendMessageW(h,WM_COMMAND,MAKEWPARAM(94,CBN_SELCHANGE),0);
    assert(gallery.count==1 && gallery.at(0)==29);
    select(94,0); SendMessageW(h,WM_COMMAND,MAKEWPARAM(94,CBN_SELCHANGE),0);
    choose(0);
    assert(effectColors().fg==0x654321);
    SendDlgItemMessageW(h,92,BM_CLICK,0,0);
    assert(!effectColors().custom && cfg.paint[1].fg==0x987654);
    SendDlgItemMessageW(h,90,BM_CLICK,0,0);
    assert(cfg.mode==0 && cfg.rgb[0]==0x39cc99);
    DestroyWindow(h);
    dialog=nullptr;
    proc(Tray::hwnd,Tray::callback,1,WM_LBUTTONUP);
    assert(mediaKeys==2);
    theme(2);
    present=true; state=4;
    cfg.shuffle=1; cfg.profiles[30].favorite=1;
    Details::track(L"First",L"A");
    Details::track(L"First",L"A");
    assert(cfg.effect==0);
    Details::track(L"Second",L"A");
    assert(cfg.effect==30);
    cfg=Settings{}; theme(2);
    rebuild();
    assert(!running);
    clear();
    assert(movieData() && movieFrame(1000,1000)==15 && movieFrame(219066,1000)==movieFrames-1 && movieFrame(219067,1000)==0);
    for(int f=0;f<=movieFrames;f++)
        assert(movieFrame((f*10000000LL+14)/15,10000000)==f%movieFrames);
    for(int f:{0,60,movieFrames-1}) {
        HICON icon=render(1,BadApple,f);
        assert(icon && DestroyIcon(icon));
    }
    surface.reset();
    moviePalette.update({0xff0044,0x331122,0,1});
    for(int i=0;i<256;i++) assert(moviePalette.colors[i]==blend(moviePalette.last,i));
    cfg.bars=5;
    Meter::levels[0]=0;
    auto silence=audioFrame(Bars);
    Meter::levels[0]=.01f;
    assert(audioFrame(Bars)==silence);
    Meter::levels[0]=.5f;
    assert(!(audioFrame(Bars)==silence));
    DWORD gdi=GetGuiResources(GetCurrentProcess(),GR_GDIOBJECTS);
    DWORD user=GetGuiResources(GetCurrentProcess(),GR_USEROBJECTS);
    for(unsigned i=0;i<ARRAYSIZE(effects);i++) {
        cfg.effect=i;
        rebuild();
        for(int j=0;j<frames*2;j++) draw(true);
        if(effects[i]==BadApple) {
            assert(dynamicIcon && shapeFor(4,true)==BadApple);
            for(auto icon:cache) assert(!icon);
        } else for(int f=0;f<frames;f++) {
            int shape=shapeFor(4,true);
            int k=cachedFrame(shape,f,cfg.effect==6);
            assert(k>=0 && k<frames && cache[k]);
            if(k!=f && shape>=ShadowApple) {
                for(int y=0;y<16;y++) for(int x=0;x<16;x++)
                    assert(shadowPixel(shape,x,y,f)==shadowPixel(shape,x,y,k));
            } else if(k!=f) {
                for(int y=0;y<16;y++) for(int x=0;x<16;x++)
                    assert(pixel(shape,x,y,f,false)==pixel(shape,x,y,k,false));
            }
        }
        proc(Tray::hwnd,Tray::callback,1,WM_LBUTTONUP);
        assert(mediaKeys==3+int(i));
    }
    cfg=Settings{}; state=0; present=false;
    clear();
    assert(GetGuiResources(GetCurrentProcess(),GR_GDIOBJECTS)<=gdi);
    assert(GetGuiResources(GetCurrentProcess(),GR_USEROBJECTS)<=user);
    Bridge::hidden=false;
    puts("Appearance, settings, icon rendering and dialog OK");
}
int playbackState() {
    Volume::Ref<Playback> info;
    int status=0;
    if(session && SUCCEEDED(session->GetPlaybackInfo(&info.p)) && info.p)
        info->get_PlaybackStatus(&status);
    return status;
}
bool clickAndWait(int expected) {
    proc(Tray::hwnd,Tray::callback,1,WM_LBUTTONUP);
    for(int i=0;i<60;i++) {
        Sleep(50);
        MSG msg;
        while(PeekMessageW(&msg,Tray::hwnd,WM_TIMER,WM_TIMER,PM_REMOVE))
            proc(Tray::hwnd,msg.message,msg.wParam,msg.lParam);
        if(playbackState()==expected) return true;
    }
    return false;
}
int wmain(int argc,wchar_t** argv) {
    Volume::Wheel wheel;
    assert(!wheel.steps(60,100));
    assert(wheel.steps(60,110)==1);
    assert(wheel.steps(2400,120)==20);
    assert(wheel.steps(120,250)==1);
    assert(wheel.steps(-120,1150)==-1);
    assert(Volume::adjusted(.99f,1)==100 && Volume::adjusted(.01f,-1)==0);
    for (int step=1;step<=10;step++) {
        Volume::step=step;
        Volume::Wheel fast;
        assert(Volume::adjusted(.5f,1)==50+step);
        assert(Volume::adjusted(.5f,-1)==50-step);
        assert(fast.steps(120*30,100)==30);
        assert(fast.steps(120,500)==1);
        assert(fast.steps(-120*30,501)==-30);
        assert(Volume::adjusted(.5f,100)==100);
        assert(Volume::adjusted(.5f,-100)==0);
    }
    Volume::step=2;
    puts("Wheel OK");
    if(FAILED(StringCchPrintfW(Volume::key,128,L"Software\\TrayTools\\Test-%lu-%llu",GetCurrentProcessId(),GetTickCount64()))) return 1;
    // Refuse to use any pre-existing key. Windows expires this volatile key at hive unload.
    HKEY testKey=nullptr;
    DWORD disposition=0;
    if(RegCreateKeyExW(HKEY_CURRENT_USER,Volume::key,0,nullptr,REG_OPTION_VOLATILE,
                       KEY_READ|KEY_WRITE,nullptr,&testKey,&disposition)!=ERROR_SUCCESS) return 1;
    if(disposition!=REG_CREATED_NEW_KEY) { RegCloseKey(testKey); return 1; }
    for (int step=1;step<=10;step++) {
        Volume::setStep(step);
        Volume::step=0;
        Volume::load();
        assert(Volume::step==step);
    }
    puts("Step save/load OK");
    if (FAILED(RoInitialize(RO_INIT_MULTITHREADED))) return 1;
    for (auto app:{L"TrayAudio",L"TrayMediaControl"}) {
        wchar_t expected[MAX_PATH],actual[MAX_PATH];
        GetModuleFileNameW(nullptr,expected,MAX_PATH);
        *wcsrchr(expected,L'\\')=0;
        *wcsrchr(expected,L'\\')=0;
        StringCchPrintfW(actual,MAX_PATH,L"%ls\\%ls\\%ls.exe",expected,app,app);
        TrayStartup startup(app,actual);
        auto popup=CreatePopupMenu();
        startup.append(popup,2);
        printf("%ls startup checked: %d\n",app,!!(GetMenuState(popup,2,MF_BYCOMMAND)&MF_CHECKED));
        DestroyMenu(popup);
    }
    Tray::hwnd=CreateWindowW(L"STATIC",L"",0,0,0,0,0,HWND_MESSAGE,nullptr,nullptr,nullptr);
    appearanceTests();
    RegCloseKey(testKey);
    connect();
    MSG msg;
    for (int i=0;i<100 && !manager;i++) {
        if (PeekMessageW(&msg,Tray::hwnd,ready,ready,PM_REMOVE)) proc(Tray::hwnd,ready,0,0);
        else Sleep(50);
    }
    printf("Manager %d, current session %d, subscribed %d\n",!!manager,!!session,watching);
    if (session) {
        printf("Mixer read-only: %d\n",Volume::volume(0));
        Details::hover();
        for(int i=0;i<40 && Details::pending;i++) { Sleep(50); Details::complete(); }
        printf("Extended tooltip: %d\n",!!wcscmp(Tray::data.szTip,Look::tip));
    }
    if(Meter::read(5,50,true)) {
        Sleep(120);
        bool ok=Meter::read(5,50,true);
        printf("Loopback: %d, rate: %d, channels: %d\n",ok,Meter::rate,Meter::channels);
        for(int i=0;i<5;i++) assert(Meter::levels[i]>=0 && Meter::levels[i]<=1);
    } else puts("Loopback unavailable");
    int result=(!manager || (session && !watching));
    if(argc==2 && !wcscmp(argv[1],L"--clicks")) {
        if(playbackState()==4) {
            bool paused=clickAndWait(5);
            bool resumed=paused && clickAndWait(4);
            printf("Live clicks: paused=%d resumed=%d\n",paused,resumed);
            if(!resumed) result=1;
        } else puts("Live clicks skipped: no playing session");
    }
    proc(Tray::hwnd,WM_DESTROY,0,0);
    RoUninitialize();
    return result;
}
