#pragma once
#include "Config.h"
#include <winsock2.h>
#include <windows.h>

enum State { NoData, Good, Slow, Unstable, Offline };
struct Quality {
    int samples[20]{}, count=0, next=0, lost=0, ping=-1, jitter=-1;
    void add(int ms) {
        if (count==20) lost -= samples[next]<0;
        else ++count;
        samples[next]=ms;
        next=(next+1)%20;
        lost += ms<0;
        jitter = ping<0 || ms<0 ? -1 : abs(ms-ping);
        ping=ms;
    }
    int loss() const { return count ? 100*lost/count : 0; }
    State state() const {
        if (!count) return NoData;
        if (ping<0 || loss()>=tuning.loss || ping>=tuning.critical) return Unstable;
        return ping>=tuning.warning ? Slow : Good;
    }
};

struct Sample {
    wchar_t name[257]{}, ip[64]{};
    double down=-1, up=-1;
    Quality q;
    State state=NoData;
    bool link=false, backup=false;
    LONG generation=0;
};
constexpr UINT updated=WM_APP+2;
extern HWND window;
extern HANDLE wake;
extern volatile LONG generation, passive, paused, stopping;
DWORD WINAPI monitor(void*);
extern volatile LONG visiblePanel;
