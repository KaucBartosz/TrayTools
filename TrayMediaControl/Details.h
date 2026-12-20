#pragma once
#include <asyncinfo.h>
#include <string>

namespace Details {
struct Properties : IInspectable {
    virtual HRESULT get_Title(HSTRING*)=0;
    virtual HRESULT get_Subtitle(HSTRING*)=0;
    virtual HRESULT get_AlbumArtist(HSTRING*)=0;
    virtual HRESULT get_Artist(HSTRING*)=0;
};
struct Operation : IInspectable {
    virtual HRESULT put_Completed(IUnknown*)=0;
    virtual HRESULT get_Completed(IUnknown**)=0;
    virtual HRESULT GetResults(Properties**)=0;
};
struct Timeline : IInspectable {
    virtual HRESULT get_StartTime(INT64*)=0;
    virtual HRESULT get_EndTime(INT64*)=0;
    virtual HRESULT get_MinSeekTime(INT64*)=0;
    virtual HRESULT get_MaxSeekTime(INT64*)=0;
    virtual HRESULT get_Position(INT64*)=0;
    virtual HRESULT get_LastUpdatedTime(INT64*)=0;
};
constexpr UINT poll=51;
Operation* pending;
bool background;
std::wstring lastTitle,lastArtist;
void track(LPCWSTR title,LPCWSTR artist) {
    if(!Look::cfg.shuffle || Look::cfg.mode!=2) {
        lastTitle.clear(); lastArtist.clear(); return;
    }
    if(!title || !*title || Look::dialog || Look::state!=4) return;
    if(!artist) artist=L"";
    bool changed=!lastTitle.empty() && (lastTitle!=title || lastArtist!=artist);
    lastTitle=title; lastArtist=artist;
    if(changed) {
        static unsigned seed=GetTickCount();
        seed=1664525u*seed+1013904223u;
        Look::cfg.effect=Look::shuffleChoice(seed>>8);
        Look::rebuild();
    }
}
ULONGLONG next,deadline;
void cancel() {
    KillTimer(Tray::hwnd,poll);
    if(pending) pending->Release();
    pending=nullptr; next=0;
}
void complete() {
    if(!pending) return;
    Volume::Ref<IAsyncInfo> info;
    AsyncStatus status=Started;
    if(SUCCEEDED(pending->QueryInterface(IID_PPV_ARGS(&info.p))) &&
       SUCCEEDED(info->get_Status(&status)) && status==Started && GetTickCount64()<deadline) return;
    Volume::Ref<Properties> props;
    HSTRING title=nullptr,artist=nullptr;
    if(status==Completed && SUCCEEDED(pending->GetResults(&props.p)) && props.p) {
        props->get_Title(&title);
        props->get_Artist(&artist);
    }
    cancel();
    track(WindowsGetStringRawBuffer(title,nullptr),WindowsGetStringRawBuffer(artist,nullptr));
    if(!background) next=GetTickCount64()+2000;
    if(!background && session && Look::cfg.details && !Look::hidden && !Volume::showing) {
        int level=Volume::volume(0);
        wchar_t time[40]{},volume[22]{},tip[128]{};
        Volume::Ref<Timeline> timeline;
        INT64 start=0,end=0,pos=0;
        if(SUCCEEDED(session->GetTimelineProperties((void**)&timeline.p)) && timeline.p &&
           SUCCEEDED(timeline->get_StartTime(&start)) && SUCCEEDED(timeline->get_EndTime(&end)) &&
           SUCCEEDED(timeline->get_Position(&pos)) && end>start && pos>=start && pos<=end) {
            pos=(pos-start)/10000000; end=(end-start)/10000000;
            StringCchPrintfW(time,40,L"\n%lld:%02lld / %lld:%02lld",pos/60,pos%60,end/60,end%60);
        }
        if(level>=0) StringCchPrintfW(volume,22,L"  Volume %d%%",level);
        auto& src=Volume::source;
        StringCchPrintfW(tip,128,L"%.22ls · %ls%ls%ls%ls%.20ls%ls%.40ls",
            *src.name?src.name:*src.id?src.id:L"TrayMediaControl",Look::state==4?L"Pause":L"Play",
            time,volume,title||artist?L"\n":L"",artist?WindowsGetStringRawBuffer(artist,nullptr):L"",
            artist&&title?L" - ":L"",title?WindowsGetStringRawBuffer(title,nullptr):L"");
        Tray::show(Tray::data.hIcon,tip);
    }
    WindowsDeleteString(title); WindowsDeleteString(artist);
}
void hover(bool shuffleOnly=false) {
    auto now=GetTickCount64();
    if(!session || pending) return;
    if(shuffleOnly) {
        if(!Look::cfg.shuffle || !Look::running || Look::dialog) return;
    } else if(!Look::cfg.details || now<next || Volume::showing) return;
    background=shuffleOnly;
    if(!background) next=now+2000;
    if(SUCCEEDED(session->TryGetMediaPropertiesAsync((void**)&pending)) && pending) {
        deadline=now+1500;
        SetTimer(Tray::hwnd,poll,60,nullptr);
    }
}
}
