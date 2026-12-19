#pragma once
#include "Network.h"
extern Sample current;
extern bool bits;
extern HICON bars[5];
extern int theme;
extern UINT extras;
LPCWSTR tr(LPCWSTR,LPCWSTR);
void speed(double,wchar_t (&)[24]);
void recordPoint();
void showPanel();
void paintPanel();
void updateExtras(bool reset=false);
void removeExtras();
