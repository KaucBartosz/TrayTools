#pragma once
#include "Appearance.h"
#include <cmath>

namespace Look {
struct Scene {
    DWORD pixels[16][16]{};
    void dot(int x,int y,DWORD rgb) {
        if(unsigned(x)<16 && unsigned(y)<16) pixels[y][x]=0xff000000u|rgb;
    }
    template<int H,int W>
    void sprite(int x,int y,const char (&rows)[H][W],const DWORD* palette) {
        for(int j=0;j<H;j++) for(int i=0;i<W-1;i++)
            if(rows[j][i]!='.') dot(x+i,y+j,palette[rows[j][i]-'0']);
    }
};
void zombie(Scene& s,int f) {
    constexpr DWORD colors[]={0x212037,0x86da65,0x489c58,0xffefbf,0xe94051,0x9560cb,0x503672,0x5586ad};
    constexpr char body[][15]={
        "..0000000.....",
        ".002004440....",
        ".021111110....",
        ".021301130....",
        ".021331110....",
        ".022110000....",
        "..0211030.....",
        "...02222..2111",
        "..65555555211.",
        ".655556.......",
        ".65555221111..",
        ".665656......."
    };
    constexpr int stride[]={-2,-1,0,1,2,1,0,-1};
    int step=stride[f%8];
    for(int side:{-1,1}) {
        int foot=5+side*(1+step),y=15-(side==(f%8<4?1:-1) && abs(step)<2);
        for(int i=0;i<2;i++) {
            s.dot(5+side+i,12,colors[7]);
            s.dot(foot+i,13,colors[7]);
            s.dot(foot+i,y-1,colors[7]);
        }
        for(int i=0;i<3;i++) s.dot(foot+i,y,colors[0]);
    }
    s.sprite(1+(f/12),abs(step)==2,body,colors);
}
void santa(Scene& s,int f) {
    constexpr DWORD colors[]={0x521e39,0xff3443,0xfff9e4,0xffbe86,0xffcb45,0x2ad299,0xa51c37};
    constexpr char sleigh[][17]={
        "........11......",
        "......21111.....",
        ".......22222....",
        "...4...23303....",
        "..161..222222...",
        ".11116.12222....",
        "116116111100..44",
        "44444444444444.4",
        ".61111111111644.",
        "..6666666666....",
        "....4.....4...4.",
        "..444444444444.."
    };
    for(int i=0;i<6;i++) s.dot((i*7+2*f)%16,(i*5+1)%16,0xffe890);
    int y=2+int(round(sin(f*6.2831853/24)));
    s.sprite(0,y,sleigh,colors);
    int hand=12+int(round(sin(f*6.2831853/8)));
    s.dot(11,y+6,colors[1]);
    s.dot(12,y+5,colors[2]);
    s.dot(hand,y+4,colors[5]);
    s.dot(hand,y+3,colors[5]);
}
void snow(Scene& s,int f,DWORD fg) {
    for(int i=0;i<18;i++) {
        int x=(i*7+i/4+16+int(round(1.4*sin(i+f*6.2831853/24))))%16;
        int y=(i*11+f*(i%3?16:32)/24)%16;
        s.dot(x,y,fg);
        if(i%5==0) for(int d:{-1,1}) {
            s.dot((x+d+16)%16,y,fg);
            s.dot(x,(y+d+16)%16,fg);
        }
    }
}
void flames(Scene& s,int f,bool custom,DWORD fg,int drop) {
    DWORD shades[]={0xed3331,0xff791c,0xffc42c,0xfff5ac};
    if(custom) for(int i=0;i<4;i++) {
        shades[i]=0;
        for(int shift=0;shift<24;shift+=8) {
            unsigned c=(fg>>shift)&255;
            unsigned v=i<3?c*(i+2)/4:c+(255-c)/2;
            shades[i]|=v<<shift;
        }
    }
    double t=f*6.2831853/24;
    for(int y=1;y<16;y++) {
        double h=15-y,center=7.5+h*.13*sin(3*t-.46*h);
        for(int x=1;x<15;x++) {
            double d=abs(x-center);
            double heat=13-h-1.85*d+2.3*sin(1.3*x+2*t-.55*h)+sin(5*t+x);
            if(h<4) heat-=pow(4-h,2)*.36;
            if(heat>0) s.dot(x,y+drop,shades[heat>8?3:heat>5?2:heat>2?1:0]);
        }
    }
    for(int i=0;i<3;i++) {
        int age=(f+4*i)%12;
        if(age<8) s.dot(3+5*i+int(round(sin(t*3+i))),8-age+drop,shades[age<4?2:0]);
    }
}
struct MusicResponse {
    float level=0,previous=0,bands[7]{};
    double position=0,ageFraction=0;
    bool beat=false,beatsOnly=false;
    int ages[3]={16,16,16},next=0,cooldown=0;
    void update(float signal,bool beatsOnly=false,bool audioSpeed=false) {
        this->beatsOnly=beatsOnly;
        beat=false;
        ageFraction+=audioSpeed?.6+1.4*signal:1.;
        int steps=int(ageFraction);
        ageFraction-=steps;
        for(auto& age:ages) age=age+steps<16?age+steps:16;
        if(cooldown) --cooldown;
        if(!cooldown && signal>.09f && signal>previous*1.12f+.035f) {
            beat=true;
            ages[next]=4;
            next=(next+1)%3;
            cooldown=2;
        }
        previous=signal;
        level=beatsOnly?(beat?1.f:level*.58f):signal;
        for(auto& b:bands) b=level;
    }
};
void fireworks(Scene& s,int f,const MusicResponse* music) {
    constexpr DWORD colors[]={0xff4376,0x45ddff,0xffbb29};
    for(int i=0;i<3;i++) {
        int age=music?music->ages[i]:(f+8*i)%24,cx=4+4*i,cy=i==1?4:7;
        if(music && music->beatsOnly && age<16 && age>=4)
            s.dot(cx,cy,0xffffff);
        if(age==16 && music) s.dot(cx,14-(f/4+i)%2,colors[i]);
        if(age<4) {
            int y=cy+(4-age)*2;
            s.dot(cx,y+1,colors[i]);
            s.dot(cx,y,0xfff4bf);
        } else if(age<16) {
            int a=age-4;
            if(a<3) s.dot(cx,cy,0xffffff);
            for(int j=0;j<12;j++) {
                if(a>8 && (a+j)%3) continue;
                double angle=j*6.2831853/12+i*.4;
                double r=(1+.91*a-.038*a*a)*(j%2?.72:1);
                int x=cx+int(round(r*cos(angle))),y=cy+int(round(r*sin(angle)+.035*a*a));
                s.dot(x,y,a<2 || (a+j)%7==0?0xfff8d7:colors[i]);
            }
        }
    }
}
DWORD shade(DWORD c,int percent) {
    DWORD result=0;
    for(int k=0;k<24;k+=8) {
        int channel=(c>>k)&255;
        int value=percent<=100?channel*percent/100:channel+(255-channel)*(percent-100)/100;
        result|=value<<k;
    }
    return result;
}
void ghost(Scene& s,int f,DWORD fg) {
    int top=2+int(round(sin(f*6.2831853/24)));
    for(int x=2;x<=13;x++) {
        int edge=abs(2*x-15);
        int hem=11+int(round(sin(x*1.45+f*6.2831853/8)));
        for(int y=edge==11?4:edge==9?2:edge>=7?1:0;y<=hem;y++)
            s.dot(x,y+top,edge==11 || y==hem?shade(fg,74):fg);
    }
    for(int x:{5,10}) {
        s.dot(x,top+5,0x211c40);
        if(f!=18) s.dot(x,top+4,0x211c40);
        s.dot(x+(x<8?-1:1),top+6,0xff93ad);
    }
    for(int x:{7,8}) s.dot(x,top+7,0x211c40);
}
void cat(Scene& s,int f) {
    constexpr DWORD colors[]={0x41233a,0xff993a,0xffe6aa,0xff6280,0xbe562a};
    constexpr char body[][14]={
        "......1....1.",
        "......11..11.",
        "......111111.",
        ".111141111111",
        "1141411101101",
        "1141411222322",
        "111111112222.",
        ".22222222...."
    };
    constexpr int stride[]={0,1,2,1,0,-1,-2,-1};
    int lift=abs(stride[f%8])==2,y=4-lift;
    for(int j=0;j<4;j++) {
        int x=j<2?5:10,dx=stride[(f+4*(j%2))%8];
        int foot=y+9-((f+4*(j%2))%8>=5);
        s.dot(x+dx/2,y+8,j%2?colors[4]:colors[1]);
        s.dot(x+dx,foot,colors[2]);
        s.dot(x+dx+1,foot,colors[2]);
    }
    for(int j=0;j<4;j++) {
        int h=y+4-j-int(round(sin(f*6.2831853/8)*j/3));
        s.dot(3-j,h,colors[1]);
        s.dot(3-j,h-1,j==3?colors[2]:colors[1]);
    }
    s.sprite(3,y,body,colors);
}
void lightning(Scene& s,int f,DWORD fg) {
    constexpr int path[]={10,9,8,7,6,5,4,3,9,8,7,6,5,4,3,2};
    int pulse=f%12;
    int jitter=(f*17+f*f*3+5)%11;
    for(int y=0;y<16;y++) {
        int x=path[y]+(f/12)+(pulse<3?(y*7+jitter)%3-1:0);
        int width=y==7?10:y==8?5:y<8?4:1+(15-y)/3;
        for(int i=0;i<width;i++)
            s.dot(x+i,y,shade(fg,pulse==1 || pulse==4?175:pulse<6?100:64));
        if(pulse<4 && y>8 && y<14) s.dot(y-1,y,fg);
    }
}
void rain(Scene& s,int f,DWORD fg) {
    for(int i=0;i<8;i++) {
        int age=(f+i*7)%12,x=i*2;
        if(age<9) {
            int y=age*2-1;
            for(int j=0;j<4;j++) s.dot(x+j/3,y-j,shade(fg,130-j*25));
        } else {
            int r=age-8;
            for(int d:{-1,1}) s.dot(x+d*r,r==2?13:14,fg);
        }
    }
}
void heart(Scene& s,int f,DWORD fg,const MusicResponse* music) {
    constexpr int beat[]={0,2,3,1,0,1,2,1,0,0,0,0};
    double size=4.2+(music?music->level*2.7:beat[f%12]*.9);
    for(int y=0;y<16;y++) for(int x=0;x<16;x++) {
        double u=(x-7.5)/size,v=(8.5-y)/size,a=u*u+v*v-1;
        if(a*a*a<=u*u*v*v*v && v<.56+1.4*abs(u))
            s.dot(x,y,shade(fg,y>10?78:u<-.4 && v>.52 && v<.86?168:100));
    }
}
void portal(Scene& s,int f,DWORD fg) {
    for(int y=0;y<16;y++) for(int x=0;x<16;x++) {
        double u=x-7.5,v=y-7.5,r=sqrt(u*u+v*v);
        double swirl=cos(3*atan2(v,u)+r*1.35-f*6.2831853/12);
        if(r<=7.6 && (r>6.25 || (r>1.5 && swirl>-.25)))
            s.dot(x,y,shade(fg,int(98+swirl*70)));
    }
}
void pumpkin(Scene& s,int f) {
    int glow=int(150+26*sin(f*6.2831853/6)+18*cos(f*6.2831853/8));
    DWORD colors[]={0x5ca442,0xf36613,0xb03d0e,shade(0xffed36,glow),0x652321};
    constexpr char rows[][17]={
        "........00......",
        ".......00.......",
        "...1112002111...",
        "..111121121111..",
        ".11112111121111.",
        "2113211111123112",
        "2133311111133312",
        "2333331331333332",
        "2111213333121112",
        "2141111111111412",
        ".21334333343312.",
        ".21133344333112.",
        "..211111111112..",
        "....22211222...."
    };
    s.sprite(0,1,rows,colors);
}
void rocket(Scene& s,int f) {
    for(int i=0;i<7;i++) s.dot((i*5+1)%16,(i*7+2*f)%16,0x97beff);
    constexpr DWORD colors[]={0xff354b,0xf5faff,0x9caedf,0x24539a,0x3ceafa};
    constexpr char ship[][11]={
        "....00....",
        "...0000...",
        "..011110..",
        "..113311..",
        "..134431..",
        "..134431..",
        "..113311..",
        ".02111120.",
        "0021111200",
        "00.2222.00",
        "0..3333..0"
    };
    int x=3+int(round(sin(f*6.2831853/24)));
    s.sprite(x,0,ship,colors);
    for(int j=0;j<4;j++) for(int k=0;k<2+(j%3!=0)+(7*f+j)%3;k++)
        s.dot(x+3+j,11+k,k<2?0xffed63:0xff6932);
}
void jellyfish(Scene& s,int f) {
    double t=f*6.2831853/12;
    int top=2+int(round(sin(t))),width=6+int(round(cos(t)));
    for(int i=-2;i<=2;i++) for(int j=0;j<7-abs(i);j++) {
        int x=8+i*2+int(round(1.3*sin(t-j*.79+i)));
        s.dot(x,top+6+j,shade(0x56deff,130-j*12));
    }
    for(int y=0;y<7;y++) for(int x=-width;x<width;x++) {
        double u=(x+.5)/width;
        if(u*u+(6-y)*(6-y)/36.5<=1)
            s.dot(8+x,top+y,y==6?0xffa4ef:y<2?0xffc7fa:shade(0xc05bff,130-y*9));
    }
    for(int x:{5,10}) s.dot(x,top+4,0x221b59);
}
void digitalRain(Scene& s,int f,DWORD fg) {
    for(int i=0;i<6;i++) {
        int head=(f*(i%2?2:3)+7*i)%24;
        for(int j=0;j<10;j++) {
            int y=(head+24-j)%24,x=i*3;
            if(!j) s.dot(x,y,shade(fg,172));
            else if((j+3*i)%4) {
                int bits=1+(y*7+i*13+f/3)%3;
                for(int b=0;b<2;b++) if(bits&(1<<b)) s.dot(x+b,y,shade(fg,110-10*j));
            }
        }
    }
}
#include "Visualizers.h"
Scene sceneFrame(int shape,int f,EffectColors p,const MusicResponse* music=nullptr) {
    Scene s;
    if(!fixedColors(shape) && !p.transparent)
        for(auto& row:s.pixels) for(auto& pixel:row) pixel=0xff000000u|p.bg;
    if(shape>=Subwoofer) visualizer(s,shape,f,music);
    switch(shape) {
    case Ghost: ghost(s,f,p.fg); break;
    case PixelCat: cat(s,f); break;
    case Lightning: lightning(s,f,p.fg); break;
    case Rain: rain(s,f,p.fg); break;
    case Heartbeat: heart(s,f,p.fg,music); break;
    case Portal: portal(s,f,p.fg); break;
    case Pumpkin: pumpkin(s,f); break;
    case Rocket: rocket(s,f); break;
    case Jellyfish: jellyfish(s,f); break;
    case DigitalRain: digitalRain(s,f,p.fg); break;
    case Zombie: zombie(s,f); break;
    case Snow: snow(s,f,p.fg); break;
    case SantaSleigh: santa(s,f); break;
    case Fire: case CustomFire: flames(s,f,shape==CustomFire,p.fg,music?int(8*(1-music->level)+.5):0); break;
    case Fireworks: fireworks(s,f,music); break;
    }
    return s;
}
}
