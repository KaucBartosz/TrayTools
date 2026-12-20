#pragma once
#include "Appearance.h"
#include "Silhouettes.h"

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
ULONGLONG movieStart;
int movieFrame(ULONGLONG elapsed) {
    return int(elapsed*15/1000%movieFrames);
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
HICON render(int slot,int shape,int frame,bool live=false,bool breathe=false,bool animated=false) {
    auto p=effectColors();
    DWORD background=p.transparent?0:0xff000000u|p.bg;
    if(shape==BadApple) {
        static const BYTE* movie=movieData();
        if(movie) {
            auto pixels=movie+frame*movieSize;
            return Tray::draw([=](int x,int y)->DWORD {
                if(y<2 || y>=14) return 0;
                return blend(p,pixels[(y-2)*16+x]);
            },true);
        }
        shape=Pause;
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
    return Tray::draw([=](int x,int y){return pixel(shape,x,y,frame,live)?ink:background;});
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
bool present,running,hidden;
wchar_t tip[128];
void clear() {
    KillTimer(Tray::hwnd,tick);
    running=false;
    Meter::stop();
    for(auto& h:cache) { if(h) DestroyIcon(h); h=nullptr; }
    if(dynamicIcon) DestroyIcon(dynamicIcon);
    dynamicIcon=nullptr;
    Tray::data.hIcon=nullptr;
    phase=0;
}
void draw(bool advance=false) {
    int shape=shapeFor(state,present),slot=slotFor(state,present);
    bool live=running && cfg.source && cfg.effect<=2 && Meter::read(cfg.bars,cfg.gain,cfg.source==2 && !cfg.effect);
    if(advance) phase=(phase+1)%frames;
    bool dynamic=live || shape==BadApple;
    int frame=shape==BadApple?(running?movieFrame(GetTickCount64()-movieStart):60):phase;
    auto& h=cache[phase];
    if(!dynamic && !h) h=render(slot,shape,phase,false,cfg.mode==2 && state==4 && cfg.effect==6,present && cfg.mode==2 && state==4);
    auto icon=dynamic?render(slot,shape,frame,live,false,true):h;
    if(!icon) return;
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
void rebuild() {
    clear();
    environment();
    movieStart=GetTickCount64();
    hidden=!present && cfg.hide;
    running=present && state==4 && cfg.mode==2 && cfg.animate && motion && !Bridge::hidden;
    draw();
    if(running) SetTimer(Tray::hwnd,tick,1000/cfg.fps,nullptr);
}
}
