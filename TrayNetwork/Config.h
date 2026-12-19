#pragma once
#include <winsock2.h>
#include <windows.h>

extern wchar_t ini[MAX_PATH];
extern volatile LONG pingEnabled, pingInterval, transferInterval;
struct Tuning {
    int warning=80,critical=150,loss=5,attempts=3,timeout=1500;
    wchar_t addresses[4][48]={L"1.1.1.1",L"8.8.8.8",L"2606:4700:4700::1111",L"2001:4860:4860::8888"};
};
extern Tuning tuning;
bool locateIni();
void loadTuning();
int readSetting(LPCWSTR key,int fallback,int low,int high,LPCWSTR section=L"General");
bool saveSetting(LPCWSTR key,int value,LPCWSTR section=L"General");
enum class Startup { Off, On, Conflict };
Startup startupState();
bool changeStartup(Startup previous);
