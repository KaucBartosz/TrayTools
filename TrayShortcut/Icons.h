#pragma once
#include "Art.h"
#include "Shortcut.h"

COLORREF colorRef(DWORD rgb){ return RGB(rgb>>16,rgb>>8,rgb); }
HICON artwork(int index,DWORD rgb,int n,bool add=false,const unsigned short* shape=nullptr){
    if(!shape) shape=art[index].rows;
    BITMAPINFO info{};
    info.bmiHeader={sizeof(BITMAPINFOHEADER),n,-n,1,32,BI_RGB,0,0,0,0,0};
    DWORD* pixels=nullptr;
    auto bmp=CreateDIBSection(nullptr,&info,DIB_RGB_COLORS,(void**)&pixels,nullptr,0);
    std::vector<BYTE> blank(((n+15)/16)*2*n);
    auto mask=CreateBitmap(n,n,1,1,blank.data());
    HICON icon=nullptr;
    if(bmp && mask){
        auto ink=[&](int x,int y){
            if(add && x>=7 && y>=7) return (x==10 || y==10) && x<=13 && y<=13;
            return x>=0 && x<12 && y>=0 && y<12 && (shape[y]&(2048>>x))!=0;
        };
        DWORD edge=(3*GetBValue(rgb)+6*GetGValue(rgb)+GetRValue(rgb)<1050)?0xeeeeee:0x151820;
        for(int j=0;j<n;j++) for(int i=0;i<n;i++){
            int x=(2*i+1)*16/(2*n)-2,y=(2*j+1)*16/(2*n)-2;
            bool line=ink(x-1,y)||ink(x+1,y)||ink(x,y-1)||ink(x,y+1);
            pixels[j*n+i]=ink(x,y)?0xff000000|rgb:line?0xff000000|edge:0;
        }
        ICONINFO ii{TRUE,0,0,mask,bmp};
        icon=CreateIconIndirect(&ii);
    }
    DeleteObject(mask); DeleteObject(bmp);
    return icon;
}
