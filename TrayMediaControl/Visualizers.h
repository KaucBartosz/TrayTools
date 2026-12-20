#pragma once
// Included by Scenes.h inside Look. Coordinates are in the 16 x 16 tray grid.
constexpr double turn=6.28318530718;
DWORD wheelColor(int n) {
    n=(n%24+24)%24;
    DWORD a=n%4*63,b=255-a;
    DWORD colors[]={0xff0030|(a<<8),(b<<16)|0xff30,0x00ff00|a,(b<<8)|255,(a<<16)|255,0xff0000|b};
    return colors[n/4];
}
void line(Scene& s,int x,int y,int u,int v,DWORD c) {
    int n=abs(x-u)+abs(y-v);
    s.dot(x,y,c);
    for(int i=1;i<=n;i++) s.dot(x+int(round(double(u-x)*i/n)),y+int(round(double(v-y)*i/n)),c);
}
void disc(Scene& s,int x,int y,int r,DWORD c) {
    for(int j=-r;j<=r;j++) for(int i=-r;i<=r;i++)
        if(i*i+j*j<=r*r+r/2) s.dot(x+i,y+j,c);
}
void performer(Scene& s,int shape,int f,double power) {
    constexpr DWORD white=0xfff5dc,ink=0x20172e,pink=0xff5078,gold=0xffbc38,blue=0x53e6ff;
    double t=f*turn/12;
    int sway=int(round(sin(t))),lift=int(round(power*3)),x=7+sway,y=5-lift/2;
    if(shape==Bat) {
        for(int d:{-1,1}) {
            int tip=6+int(round(4*sin(t)))-lift;
            for(int i=1;i<=6;i++) {
                int top=7+(tip-7)*i/6;
                line(s,8+d*i,top,8+d*i,top+6-i+(i%2),i%2?0xa881ff:0x7352c9);
            }
            s.dot(8+d,4,0xb890ff);
        }
        disc(s,8,8,2,0x533882);
        for(int i:{7,9}) s.dot(i,7,pink);
        return;
    }
    if(shape==Dragon) {
        for(int i=0;i<6;i++) line(s,i,4+i-lift,i,10+i/2,0x268574);
        disc(s,4,11,3,0x51d575);
        line(s,3,10,5,5,0x51d575);
        for(int j:{2,4,6}) s.dot(j,2-lift/2,gold);
        disc(s,5,y,3,0x6cde65);
        line(s,6,y+1,9,y+1,0x6cde65);
        line(s,6,y+3,8,y+3,0x41ae67);
        s.dot(6,y-1,ink);
        for(int j=0;j<int(power*8);j++) {
            int h=y+2+int(round(sin(t*2+j)));
            disc(s,9+j,h,j/4,0xff5322);
            s.dot(9+j,h,0xffe953);
        }
        return;
    }
    bool skeleton=shape==DancingSkeleton,robot=shape==DancingRobot,frog=shape==DJFrog;
    bool alien=shape==AlienDance,cat=shape==DancingCat,penguin=shape==DiscoPenguin;
    DWORD skin=skeleton?white:robot?blue:frog?0x70e252:alien?0x85ffbf:cat?0xffa641:penguin?0x506491:0xffbd91;
    DWORD suit=skeleton?white:robot?0x6c98cc:frog?0x37ad68:cat?0xff993a:penguin?0x415381:alien?0x9775ff:shape==Drummer?pink:0x8d66ee;
    int hip=12-lift/2;
    for(int d:{-1,1}) {
        int foot=7+d*(2+lift/2),bottom=15-(sway==d?lift:0);
        line(s,7+d,hip,foot,bottom,suit);
        line(s,foot,bottom,foot+d,bottom,penguin?gold:skin);
        int hand=8+d*6,h=9-lift+d*int(round(3*cos(t)));
        line(s,x+d*2,8,hand-d*2,10+d*sway,suit);
        line(s,hand-d*2,10+d*sway,hand,h,skin);
        if(!skeleton) disc(s,hand,h,1,skin);
        if(shape==Drummer) line(s,hand,h,hand-d*3,11-lift,gold);
    }
    for(int j=8;j<=hip;j++) {
        int r=skeleton?(j%2?0:2):penguin?3:2;
        line(s,7-r,j,8+r,j,suit);
        if(penguin || cat) line(s,7,j,8,j,white);
    }
    if(robot) {
        for(int j=-2;j<=2;j++) line(s,x-3,y+j,x+3,y+j,skin);
        line(s,x-2,y,x+2,y,ink);
        line(s,x,y-2,x,0,white); s.dot(x,0,pink);
        line(s,6,10,6+lift,10,pink);
    } else disc(s,x,y,3,skin);
    if(penguin) { disc(s,x,y+1,2,white); line(s,x-1,y+1,x+1,y+1,gold); }
    for(int d:{-1,1}) {
        if(cat) line(s,x+d*3,y-4,x+d*2,y-2,skin);
        if(frog) {
            disc(s,x+d*2,y-2,2,skin);
            disc(s,x+d*2,y-2,1,white);
            line(s,x+d*4,y-2,x+d*4,y+1,0xc96dff);
        }
        int eye=x+d*(robot || alien || frog?2:1);
        s.dot(eye,frog?y-2:y,robot?pink:ink);
        if(alien || skeleton) line(s,eye,y-1,eye+d,y,ink);
        if(alien) line(s,x+d,y-3,x+d*3,y-5,skin);
    }
    if(skeleton) for(int j=-2;j<=2;j+=2) s.dot(x+j,y+2,ink);
    if(frog) {
        line(s,x-1,y+1,x+1,y+1,ink);
        for(int j=12;j<16;j++) line(s,0,j,15,j,0x484177);
        for(int i:{3,12}) disc(s,i,13,1,white);
        for(int i=6;i<10;i++) line(s,i,15,i,15-(lift+i)%4,blue);
    }
    if(shape==Drummer) for(int i:{3,11}) {
        for(int j=12;j<=15;j++) line(s,i-3,j,i+3,j,j==12?white:0xb4345b);
    }
    if(shape==Guitarist) {
        disc(s,5,11,3,pink); disc(s,8,10,2,pink);
        line(s,6,11,14,7-lift,gold); disc(s,6,11,1,ink);
        s.dot(7,10+sway,white);
    }
}
void visualizer(Scene& s,int shape,int f,const MusicResponse* music) {
    constexpr DWORD cyan=0x35edff,pink=0xff408e,gold=0xffcb43,white=0xfff5de,violet=0x9665ff;
    double t=turn*f/24;
    double power=music?music->level:.5+.5*cos(t*4);
    int peak=int(round(power*5));
    auto band=[&](int i) {
        return music?music->bands[i%7]:.5+.45*sin(t*3+i*1.7);
    };
    if(shape>=DancingSkeleton) { performer(s,shape,f,power); return; }
    switch(shape) {
    case Subwoofer:
        disc(s,8,8,7,0x7087ac); disc(s,8,8,6,0x222745);
        disc(s,8,8,3+peak/2,cyan); disc(s,8,8,2+peak/2,0x3c4771);
        disc(s,8,8,1+peak/3,white);
        s.dot(8+int(round(6*cos(t))),8+int(round(6*sin(t))),white); break;
    case DiscoBall:
        line(s,8,0,8,3,white);
        for(int y=-5;y<=5;y++) for(int x=-5;x<=5;x++) if(x*x+y*y<=31)
            s.dot(x+8,y+8,shade(wheelColor(x+f+y*3),((x+y+f)%3?60:120)+peak*12));
        for(int i=0;i<4;i++) s.dot(i%2?15:0,2+(f+5*i)%12,white);
        break;
    case ElectricOrb:
        for(int j=0;j<7;j++) for(int i=2;i<=5+peak/2;i++) {
            double a=t+j*turn/7+.22*sin(i*7+f*3+j);
            s.dot(8+int(round(i*cos(a))),8+int(round(i*sin(a))),i%2?cyan:violet);
        }
        disc(s,8,8,2+peak/3,violet); disc(s,8,8,1+peak/4,white); break;
    case RainbowSpectrum:
        for(int i=0;i<7;i++) for(int j=0;j<=int(12*band(i)+power*2);j++)
            s.dot(1+2*i,15-j,wheelColor(3*i+j/3+f));
        break;
    case Headphones:{
        int y=4-peak/2;
        for(int i=-6;i<=6;i++) s.dot(8+i,y+6-int(round(sqrt(36-i*i))),white);
        for(int d:{-1,1}) for(int j=0;j<5;j++) line(s,8+d*4,y+6+j,8+d*7,y+6+j,j==1?white:pink);
        y+=int(round(sin(2*t)));
        line(s,7,y+5,7,y+9,cyan); line(s,7,y+5,9,y+5,cyan); disc(s,6,y+9,1,cyan);
        break;
    }
    case AudioVortex: case BassExplosion:
        for(int y=0;y<16;y++) for(int x=0;x<16;x++) {
            double u=x-7.5,v=y-7.5,r=sqrt(u*u+v*v);
            if(shape==AudioVortex) {
                if(r<7.9 && sin(4*atan2(v,u)+r*(1.1+power)-4*t)>.06)
                    s.dot(x,y,wheelColor(f+int(r*2)));
            } else {
                double radius=music?music->ages[(music->next+2)%3]-3:f%8;
                if(fabs(r-radius)<.8 || fabs(r-(radius+4))<.55 || r<1+power*2)
                    s.dot(x,y,r<3?white:cyan);
            }
        }
        break;
    case DNA:
        for(int y=0;y<16;y++) {
            int dx=int(round((3+power*3)*cos(y*.48+t*2)));
            if(y%3==0) line(s,8-dx,y,8+dx,y,0x785dbb);
            s.dot(8-dx,y,cyan); s.dot(8+dx,y,pink);
        }
        break;
    case LiquidAudio:
        for(int x=0;x<16;x++) {
            int h=13-2*peak+int(round(1.6*sin(.63*x+t*2)));
            for(int y=h;y<16;y++) s.dot(x,y,y==h?white:shade(cyan,100-(y-h)*5));
        }
        break;
    case Boombox:
        for(int y=1;y<6;y++) for(int x=3;x<=12;x++) if(y==1 || x==3 || x==12) s.dot(x,y,white);
        for(int y=4;y<15;y++) line(s,0,y,15,y,0x6979aa);
        for(int i=0;i<7;i++) s.dot(1+i*2,5,band(i)>.35?wheelColor(i*3+f):0x282440);
        for(int x:{4,11}) { disc(s,x,10,3,0x20243b); disc(s,x,10,1+peak/3,gold); }
        break;
    case Saturn:
        disc(s,8,8,4+peak/4,0xff9861);
        for(int i=0;i<48;i++) {
            double a=turn*i/48;
            int x=int(round(7*cos(a))),y=int(round((2+power*2)*sin(a)+x*.45*cos(t)));
            if(i<24 || abs(x)>4) s.dot(8+x,8+y,i%3?white:gold);
        }
        break;
    case Volcano:
        for(int y=9;y<16;y++) line(s,12-y,y,4+y,y,y==9?gold:0x946053);
        for(int i=0;i<9;i++) {
            int age=(f+i*5)%12;
            s.dot(8+(i%5-2)*age/4,9-int(round((2+peak)*sin(age*turn/24))),i%2?gold:0xff4924);
        }
        for(int i=0;i<6;i++) s.dot(8+(i+f/3)%2,9+i,0xff5b21);
        break;
    case AudioBubbles:
        for(int i=0;i<3+peak;i++) {
            int x=2+i*7%12,y=17-(f*(1+i%2)+i*5)%24,r=1+i%3;
            disc(s,x,y,r,wheelColor(i*3+10)); disc(s,x,y,r-1,0x24427a); s.dot(x-1,y-1,white);
        }
        break;
    case Piano:
        for(int i=0;i<7;i++) {
            line(s,1+2*i,3,1+2*i,13,band(i)>.5?wheelColor(i*3+f):white);
            line(s,2+2*i,3,2+2*i,9,0x352848);
            line(s,1+2*i,2,1+2*i,2-int(2*power),pink);
        }
        break;
    case Starfield:
        for(int i=0;i<22;i++) {
            double a=i*2.4,r=(f+7*i)%12*.85;
            for(int j=0;j<=peak/2 && j<=r;j++)
                s.dot(8+int(round((r-j)*cos(a))),8+int(round((r-j)*sin(a))),j?0x5482e5:white);
        }
        break;
    }
}
