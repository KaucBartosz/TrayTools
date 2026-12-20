#pragma once
#include "Appearance.h"
#include "Silhouettes.h"
#include "Scenes.h"

namespace Look {
constexpr int frames=24;
DWORD bunnyPixel(int x,int y,int frame) {
    constexpr char sprite[][12]={
        "...##..##..",
        "..#ww##ww#.",
        "..#wp##pw#.",
        "..#wp##pw#.",
        "...#wwwww#.",
        "..#wwwwwww#",
        ".#www#ww#w#",
        "#wwpwwwwwp#",
        "#wwwwwwwww#",
        ".#sswwwws#.",
        "..#ww##ww#.",
        "...##..##.."
    };
    constexpr DWORD rainbow[]={0xff4065,0xff9638,0xffe54a,0x42eb89,0x35caff,0xb577ff};
    constexpr int wave[]={0,0,1,1,0,0,-1,-1};
    int row=y-2-wave[frame%8];
    if(x>=5 && unsigned(row)<ARRAYSIZE(sprite)) {
        switch(sprite[row][x-5]) {
        case '#':return 0x291937;
        case 'w':return 0xfff9ef;
        case 'p':return 0xff83ac;
        case 's':return 0xc4baff;
        }
    }
    int stripe=y-5-wave[(frame+x/2+5)%8];
    if(x<9 && unsigned(stripe)<ARRAYSIZE(rainbow)) return rainbow[stripe];
    int star=(23-frame)%12;
    if(abs(x-star)+abs(y-(frame<12?2:13))<=(frame%6==2)) return 0xffe98a;
    return 0;
}
static_assert(ARRAYSIZE(silhouettes)==Butterfly-ShadowApple+1);
static_assert(ARRAYSIZE(silhouettes[0])==frames);
DWORD shadowPixel(int shape,int x,int y,int frame) {
    auto row=silhouettes[shape-ShadowApple][frame][y];
    // Tray::draw treats zero as transparent. Keep black opaque.
    return (row & (0x8000u>>x)) ? 0xffffffffu : 0xff000000u;
}
bool pixel(int shape,int x,int y,int frame,bool live) {
    double t=frame*6.2831853/frames;
    int u=x-8,v=y-8,d=u*u+v*v;
    bool triangle=x>=3 && x<=14 && abs(2*y-15)<=17-x;
    switch(shape) {
    case Play:return triangle;
    case Pause:return y>=2 && y<=13 && ((x>=2 && x<=5)||(x>=10 && x<=13));
    case Stop:return abs(u)<=5 && abs(v)<=5;
    case Outline:return triangle && (x<=4 || abs(2*y-15)>=14-x);
    case OutlinePause:return abs(v)<=6 && abs(u)>=2 && abs(u)<=5 && (abs(v)>=5 || abs(u)!=3);
    case Circle:case CirclePause:return (d>=37 && d<=53) ||
        (shape==Circle?(u>=-2 && 2*abs(v)<=3-u):(abs(v)<=3 && (abs(u)==1 || abs(u)==2)));
    case Double:return x>=1 && x<15 && abs(v)<=6-(x-1)%7;
    case Note:return (u+3)*(u+3)+(v-3)*(v-3)<=8 || (x>=7 && x<=8 && y>=1 && y<=11) ||
        (x>=8 && x<=13 && y>=1 && abs(y-2-(x-8)/2)<=1);
    case Notes:return ((x-3)*(x-3)+(y-12)*(y-12)<=5 || (x-11)*(x-11)+(y-11)*(y-11)<=5 ||
        (((x>=4 && x<=5)||(x>=12 && x<=13)) && y>=3 && y<=11) ||
        (x>=4 && x<=13 && abs(y-3+(x-4)/6)<=1));
    case Bars:{
        int width=15/cfg.bars,i=x/width,col=x%width;
        if(i>=cfg.bars || col==width-1) return false;
        float value=live?Meter::levels[i]:.5+.32*sin(2*t+i*2.3)+.18*cos(3*t+i);
        int height=2+int(12*value+.5);
        return y<15 && y>=15-height && !(cfg.rounded && width>=4 && y==15-height && (!col || col==width-2));
    }
    case Flat:return y==7 || y==8;
    case Wave:{
        double a=6.2831853*x/16+t;
        int height=live?int(7*Meter::wave[x]):int(6*fabs(.65*sin(3*a)+.35*cos(5*a))+.5);
        return abs(2*y-15)<=1+2*height;
    }
    case Sine:return fabs(v-4.5*sin(.48*x+t))<=1.4;
    case Pulse:{
        int k=(x+16*frame/frames)%16;
        constexpr int line[]={0,0,0,0,-1,-5,-6,-2,3,5,2,0,0,0,0,0};
        return abs(v-line[k])<=1 || (k==7 && v>=-5 && v<=2);
    }
    case Speaker:case Loud:{
        int rings=live?int(Meter::levels[0]*2+.5):1+frame/8;
        int r=(x-4)*(x-4)+v*v;
        return (x>=1 && x<=6 && abs(v)<=(x<3?2:x-1)) ||
            (shape==Loud && x>=8 && ((rings>=1 && r>=16 && r<=25) ||
            (rings>=2 && r>=42 && r<=56) || (rings>=3 && r>=85 && r<=108)));
    }
    case Small:return u>=-3 && abs(v)*2<=4-u;
    case Square:return abs(u)<=3 && abs(v)<=3;
    case Record:return d<=36;
    case Disc:return (d>=30 && d<=49) || d<=4;
    case Vinyl:return d<=49 && d>2 && !(d>=12 && u*cos(t)+v*sin(t)>.9*sqrt(d));
    default:return false;
    }
}
// Source frames are 16x12 grayscale at 15 fps. Sample by elapsed time
// so slower tray refresh rates skip frames without slowing the movie.
constexpr int movieSize=16*12, movieFrames=3286;
// Absolute deadlines avoid accumulating timer rounding and draw time.
struct FrameClock {
    HANDLE timer=nullptr;
    LONGLONG start=0,frequency=0;
    ULONGLONG index=0;
    static LONGLONG now() {
        LARGE_INTEGER q;
        QueryPerformanceCounter(&q);
        return q.QuadPart;
    }
    void reset() {
        if(timer) CloseHandle(timer);
        timer=nullptr;
        index=0;
        LARGE_INTEGER f;
        QueryPerformanceFrequency(&f);
        frequency=f.QuadPart;
        start=now();
    }
    LONGLONG elapsed() const { return now()-start; }
    bool arm() {
        // CREATE_WAITABLE_TIMER_HIGH_RESOLUTION, supported from Windows 10 1803.
        if(!timer) timer=CreateWaitableTimerExW(nullptr,nullptr,0x2,TIMER_MODIFY_STATE|SYNCHRONIZE);
        if(!timer) return false;
        LONGLONG elapsed=now()-start;
        ULONGLONG next=elapsed*cfg.options().fps/frequency+1;
        index=next>index?next:index+1;
        LONGLONG left=(index*frequency+cfg.options().fps-1)/cfg.options().fps-elapsed;
        LARGE_INTEGER due;
        due.QuadPart=left>0?-(left*10000000/frequency+1):-1;
        if(SetWaitableTimer(timer,&due,0,nullptr,nullptr,FALSE)) return true;
        CloseHandle(timer);
        timer=nullptr;
        return false;
    }
} clock;

int movieFrame(ULONGLONG elapsed,ULONGLONG frequency) {
    return int(elapsed*15/frequency%movieFrames);
}
const BYTE* movieData() {
    HMODULE app=GetModuleHandleW(nullptr);
    auto resource=FindResourceW(app,MAKEINTRESOURCEW(301),MAKEINTRESOURCEW(10));
    if(!resource || SizeofResource(app,resource)!=movieSize*movieFrames) return nullptr;
    return static_cast<const BYTE*>(LockResource(LoadResource(app,resource)));
}
DWORD blend(EffectColors p,unsigned level) {
    DWORD result=(p.transparent?level:255u)<<24;
    for(int shift=0;shift<24;shift+=8) {
        unsigned a=(p.fg>>shift)&255,b=p.transparent?0:(p.bg>>shift)&255;
        result|=((a*level+b*(255-level)+127)/255)<<shift;
    }
    return result;
}
// Quantize audio to exactly the dimensions the 16x16 renderer can display.
struct AudioFrame {
    BYTE size[16]{};
    bool operator==(const AudioFrame& other) const {
        return !memcmp(size,other.size,sizeof(size));
    }
};
AudioFrame audioFrame(int shape) {
    AudioFrame a;
    if(shape==Bars) for(int i=0;i<cfg.bars;i++) a.size[i]=int(12*Meter::levels[i]+.5);
    if(shape==Wave) for(int i=0;i<16;i++) a.size[i]=int(7*Meter::wave[i]);
    if(shape==Loud) a.size[0]=int(Meter::levels[0]*2+.5);
    return a;
}
Tray::IconSurface surface;
struct MoviePalette {
    DWORD colors[256]{};
    EffectColors last{};
    bool valid=false;
    void update(EffectColors p) {
        if(valid && p.fg==last.fg && p.bg==last.bg && p.transparent==last.transparent) return;
        for(int i=0;i<256;i++) colors[i]=blend(p,i);
        last=p;
        valid=true;
    }
} moviePalette;
MusicResponse music;
HICON render(int slot,int shape,int frame,bool live=false,bool breathe=false,bool animated=false,int index=cfg.effect) {
    auto p=effectColors(index);
    auto& o=cfg.profiles[index];
    bool tint=animated && (o.hue==1 || (o.hue==2 && live));
    DWORD hue=wheelColor(o.hue==2?int(music.level*18)+14:frame);
    if(tint && shape<Zombie) p.fg=hue;
    DWORD background=p.transparent?0:0xff000000u|p.bg;
    if(shape==BadApple) {
        static const BYTE* movie=movieData();
        if(movie) {
            auto pixels=movie+frame*movieSize;
            moviePalette.update(p);
            return surface.draw([=](int x,int y)->DWORD {
                if(y<2 || y>=14) return 0;
                return moviePalette.colors[pixels[(y-2)*16+x]];
            },true);
        }
        shape=Pause;
    }
    if(shape>=Zombie && shape<=Dragon) {
        auto scene=sceneFrame(shape,frame,p,live?&music:nullptr);
        if(tint) for(auto& row:scene.pixels) for(auto& c:row) if(c && (fixedColors(shape) || c!=background)) {
            int light=int(((c>>16)&255)+((c>>8)&255)+(c&255));
            c=0xff000000u|shade(hue,25+light/5);
        }
        if(live) return surface.draw([&](int x,int y){return scene.pixels[y][x];});
        return Tray::draw([&](int x,int y){return scene.pixels[y][x];});
    }
    if(shape==RainbowBunny) return Tray::draw([=](int x,int y){return bunnyPixel(x,y,frame);});
    if(shape>=ShadowApple && shape<=Butterfly)
        return Tray::draw([=](int x,int y){return shadowPixel(shape,x,y,frame)==0xffffffffu?(0xff000000u|p.fg):background;});
    if(!animated) background=0;
    DWORD rgb=animated?p.fg:color(slot);
    int brightness=breathe?int(70+30*cos(frame*6.2831853/frames)):100;
    if(shape==Custom) {
        auto icon=imported(cfg.file[slot],GetSystemMetrics(SM_CXSMICON),cfg.tint[slot] || (animated && p.custom),rgb,brightness,background);
        if(icon) return icon;
        shape=slot==0?Play:slot==1?Pause:Note;
    }
    DWORD ink=0xff000000;
    for(int i=0;i<24;i+=8) ink|=(((rgb>>i)&255)*brightness/100)<<i;
    auto paint=[=](int x,int y){return pixel(shape,x,y,frame,live)?ink:background;};
    return live?surface.draw(paint):Tray::draw(paint);
}
int slotFor(int status,bool present) {
    if(!present) return cfg.idle?2:0;
    return cfg.mode==1?(status==4?0:1):(status==4?1:0);
}
int shapeFor(int status,bool present) {
    if(present && cfg.mode==1 && status==3) return Stop;
    if(present && cfg.mode==2 && status==4 && effects[cfg.effect]>=0) return effects[cfg.effect];
    return cfg.shape[slotFor(status,present)];
}
constexpr UINT tick=50;
HICON cache[frames],dynamicIcon;
int phase,state;
int lastMovie=-1;
AudioFrame lastAudio;
bool inMenu;
int cachedFrame(int shape,int frame,bool breathe) {
    if(cfg.options().hue) return frame;
    if(breathe) {
        // A custom Pause shape can have its own motion as well as brightness.
        if(shape==Bars || shape==Wave || shape==Sine || shape==Pulse || shape==Loud || shape==Vinyl) return frame;
        return frame>frames/2?frames-frame:frame;
    }
    if(shape==Loud) return frame/8*8;
    if(shape==Pulse) return (16*frame/frames*frames+15)/16;
    if(shape==Wave) return frame%12;
    if(shape>=ShadowApple && shape<=Butterfly) {
        auto& sequence=silhouettes[shape-ShadowApple];
        for(int i=0;i<frame;i++)
            if(!memcmp(sequence[i],sequence[frame],sizeof(sequence[i]))) return i;
    }
    return frame;
}
bool present,running,hidden;
wchar_t tip[128];
void clear() {
    KillTimer(Tray::hwnd,tick);
    running=false;
    clock.reset();
    surface.reset();
    lastMovie=-1;
    music={};
    Meter::stop();
    for(auto& h:cache) { if(h) DestroyIcon(h); h=nullptr; }
    if(dynamicIcon) DestroyIcon(dynamicIcon);
    dynamicIcon=nullptr;
    Tray::data.hIcon=nullptr;
    phase=0;
}
void draw(bool advance=false) {
    int shape=shapeFor(state,present),slot=slotFor(state,present);
    auto& o=cfg.options();
    bool scene=shape>=Zombie;
    bool spectrum=o.source==2 && (shape==Bars || scene);
    bool live=running && o.source && supportsAudio(effects[cfg.effect]) &&
        Meter::read(scene?7:cfg.bars,o.gain,spectrum);
    if(live) {
        float signal=Meter::levels[spectrum?o.band*(scene?3:(cfg.bars-1)/2):0];
        music.update(signal,o.beat!=0,o.speed!=0);
        if(scene && spectrum) for(int i=0;i<7;i++) music.bands[i]=Meter::levels[i];
    } else music={};
    if(advance) {
        if(live && scene) {
            double speed=shape==AudioVortex || shape==Starfield || shape==Bat?.6+.85*music.level:1.;
            if(o.speed) speed*=.35+1.6*music.level;
            if(!reactiveScene(shape)) speed*=.5+music.level;
            music.position=fmod(music.position+speed,frames);
            phase=int(music.position);
        } else phase=(phase+1)%frames;
    }
    bool dynamic=live || shape==BadApple;
    bool breathe=present && cfg.mode==2 && state==4 && cfg.effect==6;
    int frame=shape==BadApple?(running?movieFrame(clock.elapsed(),clock.frequency):60):phase;
    bool canSkip=advance && Tray::added && Tray::data.hIcon;
    AudioFrame audio;
    if(live && !scene) {
        audio=audioFrame(shape);
        if(canSkip && !o.hue && dynamicIcon && audio==lastAudio) return;
    }
    if(canSkip && !o.hue && shape==BadApple && lastMovie>=0) {
        auto data=movieData();
        if(data && !memcmp(data+frame*movieSize,data+lastMovie*movieSize,movieSize)) return;
    }
    HICON icon;
    if(dynamic) icon=render(slot,shape,frame,live,false,true);
    else {
        auto& h=cache[cachedFrame(shape,phase,breathe)];
        if(!h) h=render(slot,shape,phase,false,breathe,present && cfg.mode==2 && state==4);
        icon=h;
        if(canSkip && icon==Tray::data.hIcon) return;
    }
    if(!icon) return;
    if(live) lastAudio=audio;
    if(shape==BadApple) lastMovie=frame;
    if(hidden) {
        KillTimer(Tray::hwnd,100);
        if(Tray::added) Shell_NotifyIconW(NIM_DELETE,&Tray::data);
        Tray::added=false;
        Tray::data.hIcon=icon;
        StringCchCopyW(Tray::data.szTip,128,tip);
        Bridge::changed();
    } else if(advance && Tray::added) {
        // Leave the hover text and callback untouched while animating.
        Tray::data.hIcon=icon;
        auto change=Tray::data;
        change.uFlags=NIF_ICON;
        if(!Shell_NotifyIconW(NIM_MODIFY,&change)) {
            Tray::added=false;
            SetTimer(Tray::hwnd,100,3000,nullptr);
        }
        Bridge::changed();
    } else Tray::show(icon,advance?Tray::data.szTip:tip);
    if(dynamicIcon) DestroyIcon(dynamicIcon);
    dynamicIcon=dynamic?icon:nullptr;
}
constexpr UINT shuffleTimer=52;
int shuffleChoice(unsigned random) {
    int choices[ARRAYSIZE(effects)],count=0;
    bool favorites=false;
    for(auto& o:cfg.profiles) favorites|=o.favorite!=0;
    for(int i=0;i<int(ARRAYSIZE(effects));i++)
        if(i!=cfg.effect && (!favorites || cfg.profiles[i].favorite)) choices[count++]=i;
    return count?choices[random%count]:cfg.effect;
}
void rebuild() {
    clear();
    environment();
    hidden=!present && cfg.hide;
    running=present && state==4 && cfg.mode==2 && cfg.animate && motion && !Bridge::hidden;
    KillTimer(Tray::hwnd,shuffleTimer);
    if(running && cfg.shuffle) SetTimer(Tray::hwnd,shuffleTimer,1200,nullptr);
    draw();
    if(running && (!clock.arm() || inMenu)) SetTimer(Tray::hwnd,tick,1000/cfg.options().fps,nullptr);
}
// Wait for both frame deadlines and normal messages on the UI thread.
void messageLoop() {
    MSG msg;
    for(;;) {
        if(running && clock.timer) {
            DWORD result=MsgWaitForMultipleObjectsEx(1,&clock.timer,INFINITE,QS_ALLINPUT,MWMO_INPUTAVAILABLE);
            if(result==WAIT_OBJECT_0) {
                draw(true);
                if(!clock.arm()) SetTimer(Tray::hwnd,tick,1000/cfg.options().fps,nullptr);
                continue;
            }
            if(result==WAIT_FAILED) {
                clock.reset();
                SetTimer(Tray::hwnd,tick,1000/cfg.options().fps,nullptr);
            }
            if(!PeekMessageW(&msg,nullptr,0,0,PM_REMOVE)) continue;
            if(msg.message==WM_QUIT) break;
        } else if(GetMessageW(&msg,nullptr,0,0)<=0) break;
        DispatchMessageW(&msg);
    }
}
}
