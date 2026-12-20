#pragma once
#include <dwmapi.h>
#include <wincodec.h>
#include "AudioMeter.h"

namespace Look {
enum Shape { Play,Pause,Stop,Outline,OutlinePause,Circle,CirclePause,Double,Note,Notes,
             Bars,Flat,Wave,Sine,Pulse,Speaker,Loud,Small,Square,Record,Disc,Vinyl,Custom,RainbowBunny,ShadowApple,Pirouette,ShadowEye,Butterfly,BadApple,
             Zombie,Snow,SantaSleigh,Fire,CustomFire,Fireworks,
             Ghost,PixelCat,Lightning,Rain,Heartbeat,Portal,Pumpkin,Rocket,Jellyfish,DigitalRain,
    Subwoofer,DiscoBall,ElectricOrb,RainbowSpectrum,Headphones,
    AudioVortex,BassExplosion,DNA,LiquidAudio,Boombox,
    Saturn,Volcano,AudioBubbles,Piano,Starfield,
    DancingSkeleton,DancingRobot,DJFrog,DancingCat,AlienDance,
    DiscoPenguin,Drummer,Guitarist,Bat,Dragon };
constexpr LPCWSTR shapes[]={L"Triangle",L"Pause",L"Stop",L"Outline play",L"Outline pause",
    L"Circle play",L"Circle pause",L"Double play",L"Note",L"Double note",L"Equalizer",
    L"Flat line",L"Waveform",L"Sine",L"Pulse",L"Speaker",L"Sound waves",L"Mini play",
    L"Mini stop",L"Record",L"Disc",L"Vinyl",L"Custom file"};
constexpr int effects[]={Bars,Wave,Loud,Sine,Pulse,Vinyl,-1,RainbowBunny,ShadowApple,Pirouette,ShadowEye,Butterfly,BadApple,
             Zombie,Snow,SantaSleigh,Fire,CustomFire,Fireworks,
             Ghost,PixelCat,Lightning,Rain,Heartbeat,Portal,Pumpkin,Rocket,Jellyfish,DigitalRain,
    Subwoofer,DiscoBall,ElectricOrb,RainbowSpectrum,Headphones,
    AudioVortex,BassExplosion,DNA,LiquidAudio,Boombox,
    Saturn,Volcano,AudioBubbles,Piano,Starfield,
    DancingSkeleton,DancingRobot,DJFrog,DancingCat,AlienDance,
    DiscoPenguin,Drummer,Guitarist,Bat,Dragon};
constexpr LPCWSTR animations[]={L"Equalizer",L"Audio waveform",L"Sound waves",L"Sine wave",L"Pulse",L"Vinyl",L"Breathing",L"Rainbow Bunny",L"Shadow Apple",L"Pirouette",L"Eye",L"Butterfly",L"Bad Apple!!",
    L"Zombie",L"Snow",L"Santa in a sleigh",L"Fire",L"Fire (custom color)",L"Fireworks",
    L"Ghost",L"Pixel Cat",L"Lightning",L"Rain",L"Heartbeat",L"Portal",L"Pumpkin",L"Rocket",L"Jellyfish",L"Digital Rain",
    L"Subwoofer",L"Disco Ball",L"Electric Orb",L"Rainbow Spectrum",L"Headphones",
    L"Audio Vortex",L"Bass Explosion",L"DNA",L"Liquid Audio",L"Boombox",
    L"Saturn",L"Volcano",L"Audio Bubbles",L"Piano",L"Starfield",
    L"Dancing Skeleton",L"Dancing Robot",L"DJ Frog",L"Dancing Cat",L"Alien Dance",
    L"Disco Penguin",L"Drummer",L"Guitarist",L"Bat",L"Dragon"};
static_assert(ARRAYSIZE(effects)==ARRAYSIZE(animations));
constexpr LPCWSTR modes[]={L"Show action",L"Show status",L"Animated"};
constexpr LPCWSTR sources[]={L"Decorative",L"Audio level",L"Frequency bands"};
constexpr LPCWSTR colors[]={L"Manual",L"Windows contrast",L"Windows accent"};
constexpr LPCWSTR themes[]={L"Classic",L"Studio",L"Equalizer",L"Neon",L"Minimal",L"Vinyl",L"Recorder"};
struct Palette { LPCWSTR name; DWORD play,pause; };
constexpr Palette palettes[]={
    {L"Default",0x39cc99,0x54b8ff},{L"Spotify",0x1db954,0xffffff},{L"Neon",0x00e5ff,0xff2daa},
    {L"Sunset",0xff9f43,0xa855f7},{L"Traffic",0x4ade80,0xf87171},{L"Monochrome",0xffffff,0xffffff},
    {L"Nord",0x88c0d0,0xb48ead},{L"Gold",0xffd166,0xe5e7eb}};
struct EffectColors {
    DWORD fg=0,bg=0;
    int transparent=0,custom=0;
};
struct Options {
    int source=0,fps=10,gain=50,band=0,beat=0,hue=0,speed=0,favorite=0;
    bool valid() const {
        return unsigned(source)<3 && fps>=5 && fps<=15 && unsigned(band)<3 && unsigned(hue)<3 &&
            unsigned(beat|speed|favorite)<=1 && (gain==10 || gain==25 || gain==50 || gain==75 || gain==100);
    }
};
struct Settings {
    int version=1,themeId=0,shape[3]={Play,Pause,Note};
    DWORD rgb[3]={0x39cc99,0x54b8ff,0x808080};
    int tint[3]{},mode=0,effect=0,source=0,fps=10,bars=5,gain=50,color=0;
    int linked=0,rounded=0,animate=1,idle=0,hide=0,details=1;
    wchar_t file[3][MAX_PATH]{};
    EffectColors paint[ARRAYSIZE(effects)]{};
    Options profiles[ARRAYSIZE(effects)]{};
    int shuffle=0;
    Options& options() { return profiles[effect]; }
    bool valid() const {
        if(unsigned(shuffle)>1) return false;
        for(auto& o:profiles) if(!o.valid()) return false;
        for(auto p:paint)
            if(p.fg>0xffffff || p.bg>0xffffff || unsigned(p.transparent|p.custom)>1) return false;
        for(int i=0;i<3;i++)
            if(unsigned(shape[i])>Custom || rgb[i]>0xffffff || file[i][MAX_PATH-1] || unsigned(tint[i])>1) return false;
        return version==1 && unsigned(themeId)<=ARRAYSIZE(themes) && unsigned(mode)<3 && unsigned(effect)<ARRAYSIZE(effects) &&
            unsigned(source)<3 && fps>=5 && fps<=15 && (bars==3 || bars==5 || bars==7) &&
            (gain==10 || gain==25 || gain==50 || gain==75 || gain==100) &&
            unsigned(color)<3 && unsigned(linked|rounded|animate|idle|hide|details)<=1;
    }
} cfg;
// Older registry values ended after Fireworks (19) or Bad Apple!! (13).
constexpr DWORD seasonalSize=offsetof(Settings,paint)+19*sizeof(EffectColors);
constexpr DWORD previousSize=offsetof(Settings,paint)+13*sizeof(EffectColors);
void load() {
    Settings s;
    DWORD size=sizeof(s);
    if (RegGetValueW(HKEY_CURRENT_USER,Volume::key,L"Appearance",RRF_RT_REG_BINARY,nullptr,&s,&size)) return;
    if(size!=sizeof(s)) {
        if(size!=offsetof(Settings,paint)+29*sizeof(EffectColors) && size!=seasonalSize &&
           size!=previousSize && size!=offsetof(Settings,paint)) return;
        for(int i=0;i<29;i++) {
            auto& o=s.profiles[i];
            o.gain=s.gain; o.fps=s.fps;
            if(i<=2 || (i>=16 && i<=18) || i==23) o.source=s.source;
        }
    }
    if(s.valid()) cfg=s;
}
bool save() {
    return cfg.valid() && !RegSetKeyValueW(HKEY_CURRENT_USER,Volume::key,L"Appearance",REG_BINARY,&cfg,sizeof(cfg));
}
void theme(int n) {
    Settings s;
    s.mode=2; s.idle=1;
    switch(n) {
    case 0: s=Settings{}; break;
    case 1: s.effect=1; s.rgb[0]=0xb6bfcd; s.rgb[1]=0x39cc99; break;
    case 2: s.rgb[0]=0xffffff; s.rgb[1]=0x1db954; break;
    case 3: s.effect=1; s.rgb[0]=0xff2daa; s.rgb[1]=0x00e5ff; break;
    case 4: s.mode=0; s.linked=1; s.rgb[0]=s.rgb[1]=0xffffff; break;
    case 5: s.shape[0]=Vinyl; s.effect=5; break;
    case 6: s.shape[0]=Stop; s.effect=4; s.rgb[0]=0xb6bfcd; s.rgb[1]=0xff4747; break;
    }
    s.themeId=n; s.details=cfg.details; s.hide=cfg.hide;
    s.shuffle=cfg.shuffle;
    for(unsigned i=0;i<ARRAYSIZE(effects);i++) {
        s.paint[i]=cfg.paint[i];
        s.profiles[i]=cfg.profiles[i];
    }
    cfg=s;
}
DWORD systemColor;
bool motion;
void environment() {
    BOOL enabled=TRUE;
    SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION,0,&enabled,0);
    motion=enabled;
    DWORD light=0,size=4,accent=0;
    BOOL opaque;
    RegGetValueW(HKEY_CURRENT_USER,L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize",
        L"SystemUsesLightTheme",RRF_RT_REG_DWORD,nullptr,&light,&size);
    systemColor=light?0x202020:0xffffff;
    if(cfg.color==2 && SUCCEEDED(DwmGetColorizationColor(&accent,&opaque))) systemColor=accent&0xffffff;
}
DWORD color(int slot) {
    return cfg.color?systemColor:cfg.rgb[cfg.linked && slot==1?0:slot];
}
bool reactiveScene(int shape) {
    return shape>=Subwoofer || shape==Fire || shape==CustomFire || shape==Fireworks || shape==Heartbeat;
}
bool supportsAudio(int shape) {
    return shape==Bars || shape==Wave || shape==Loud || shape>=Zombie;
}
bool fixedColors(int shape) {
    return shape>=Subwoofer || shape==RainbowBunny || shape==Zombie || shape==SantaSleigh || shape==Fire || shape==Fireworks ||
        shape==PixelCat || shape==Pumpkin || shape==Rocket || shape==Jellyfish;
}
EffectColors effectColors(int index=cfg.effect) {
    auto p=cfg.paint[index];
    if(p.custom) return p;
    switch(effects[index]) {
    case Ghost: return {0xf5edff,0x23193c,1,0};
    case Lightning: return {0xffee62,0x161338,1,0};
    case Rain: return {0x61cbff,0x102343,1,0};
    case Heartbeat: return {0xff3260,0x260d20,1,0};
    case Portal: return {0xb766ff,0x1b1039,1,0};
    case DigitalRain: return {0x28ff77,0x04150c,0,0};
    }
    if(effects[index]==Snow) return {0xffffff,0x102343,1,0};
    if(effects[index]==CustomFire) return {0x36deff,0,1,0};
    if(effects[index]>=ShadowApple) return {0xffffff,0,0,0};
    return {color(1),0,1,0};
}
// Windows Imaging Component decodes both PNG and ICO into premultiplied BGRA.
HICON imported(LPCWSTR path,int n,bool tint,DWORD rgb,int brightness,DWORD background=0) {
    using namespace Volume;
    Ref<IWICImagingFactory> factory;
    Ref<IWICBitmapDecoder> decoder;
    Ref<IWICBitmapFrameDecode> frame;
    Ref<IWICBitmapScaler> scaler;
    Ref<IWICFormatConverter> convert;
    if (FAILED(CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&factory.p))) ||
        FAILED(factory->CreateDecoderFromFilename(path,nullptr,GENERIC_READ,WICDecodeMetadataCacheOnLoad,&decoder.p)) ||
        FAILED(decoder->GetFrame(0,&frame.p)) || FAILED(factory->CreateBitmapScaler(&scaler.p)) ||
        FAILED(scaler->Initialize(frame.p,n,n,WICBitmapInterpolationModeFant)) ||
        FAILED(factory->CreateFormatConverter(&convert.p)) ||
        FAILED(convert->Initialize(scaler.p,GUID_WICPixelFormat32bppPBGRA,WICBitmapDitherTypeNone,nullptr,0,WICBitmapPaletteTypeCustom))) return nullptr;
    BITMAPINFO b{};
    b.bmiHeader={40,n,-n,1,32,BI_RGB,0,0,0,0,0};
    BYTE* bits=nullptr;
    auto bmp=CreateDIBSection(nullptr,&b,DIB_RGB_COLORS,(void**)&bits,nullptr,0);
    auto mask=CreateBitmap(n,n,1,1,nullptr);
    HICON icon=nullptr;
    if (bmp && mask && SUCCEEDED(convert->CopyPixels(nullptr,4*n,4*n*n,bits))) {
        for(int i=0;i<4*n*n;i+=4) for(int j=0;j<3;j++)
            bits[i+j]=(tint?((rgb>>(8*j))&255)*bits[i+3]/255:bits[i+j])*brightness/100;
        if(background) for(int i=0;i<4*n*n;i+=4) {
            for(int j=0;j<3;j++)
                bits[i+j]+=((background>>(8*j))&255)*(255-bits[i+3])/255;
            bits[i+3]=255;
        }
        ICONINFO ii{TRUE,0,0,mask,bmp};
        icon=CreateIconIndirect(&ii);
    }
    DeleteObject(mask); DeleteObject(bmp);
    return icon;
}
}
