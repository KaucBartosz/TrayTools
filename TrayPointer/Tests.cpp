#include "TrayPointer.cpp"
#include <cassert>
#include <cstdio>

void gestures() {
    Gesture g;
    for (int level:{0,1,2}) {
        int distance=level==0?72:level==1?48:28;
        int strokes=level==0?5:4;
        for (int i=0;i<strokes;i++) {
            assert(!g.end);
            g.move(2,i%2?-distance:distance,100*i,level,1500,true);
        }
        assert(g.end && !g.steps);
        g.cancel();
    }
    for (int i=0;i<20;i++) g.move(60,0,10*i,1,1500,true);
    assert(!g.end);
    g.cancel();
    for (int i=0;i<20;i++) g.move(i%2?-47:47,0,10*i,1,1500,true);
    assert(!g.end);
    g.cancel();
    for (int i=0;i<4;i++) g.move(i%2?-48:48,0,300*i,1,1500,true);
    assert(!g.end);
    g.cancel();
    for (int i=0;i<24;i++) {
        g.move(i%2?-48:48,0,100*i,1,1500,true);
        if (i>=3) assert(g.steps==std::min(i-3,12) && g.end==1500u+100*i);
    }
    g.move(48,0,3001,1,1500,true);
    assert(g.end==3800);
    g.expire(3800);
    assert(!g.steps && g.cooldown==4800);
    for (int i=0;i<8;i++) g.move(i%2?-48:48,0,3900+100*i,1,1500,false);
    assert(!g.end);
    for (int i=0;i<8;i++) g.move(i%2?-48:48,0,4800+100*i,1,1500,false);
    assert(g.end==6600 && !g.steps);
    g.find(5600,1000);
    g.move(48,0,5700,1,1500,true);
    assert(g.manual && g.end==6600 && !g.steps);
}

void appearance() {
    for (int style:{0,1,2}) {
        assert(style<=settings[Style].maximum);
        settings[Style].value=style;
        HMENU parent=CreatePopupMenu();
        sizeMenu(parent);
        HMENU menu=GetSubMenu(parent,0);
        assert(GetMenuItemCount(menu)==9);
        int previous=0;
        for (int i=0;i<9;++i) {
            wchar_t label[32]{};
            GetMenuStringW(menu,i,label,32,MF_BYPOSITION);
            assert(_wtoi(label)>previous);
            previous=_wtoi(label);
            assert(GetMenuItemID(menu,i)==UINT(command(Size,sizeOrder[i])));
            assert(bool(GetMenuState(menu,i,MF_BYPOSITION)&MF_CHECKED)==(i==4));
        }
        DestroyMenu(parent);
    }
    assert(pointerShape()==Circle && pointerDiameter(1)==52);
    Overlay o{};
    for (int dpi:{96,192}) {
        assert(o.paint({pointerShape(),pointerDiameter(1),dpi,colors[0],175,nullptr,0}));
        int center=o.image.n/2;
        auto circle=o.image.pixels+center*o.image.n+center;
        assert(!circle[0] && !circle[23*dpi/96] && !circle[26*dpi/96]);
        assert(circle[24*dpi/96]==premultiply(colors[0],175));
        assert(o.paint({Ring,96,dpi,colors[0],255,nullptr,0}));
        int r=o.image.n/2;
        auto row=o.image.pixels+r*o.image.n+r;
        assert(!row[0] && !row[40*dpi/96] && row[40*dpi/96+1] && !row[48*dpi/96]);
    }
    o.release();
    settings[Style].value=0;
    puts("Size menus and ring thickness passed");
}

int main() {
    gestures();
    puts("Gesture tests passed");
    SetProcessDpiAwareness(PROCESS_PER_MONITOR_DPI_AWARE);
    appearance();
    Tray::hwnd=CreateWindowW(L"STATIC",L"",WS_POPUP,0,0,0,0,nullptr,nullptr,GetModuleHandleW(nullptr),nullptr);
    assert(Tray::hwnd);
    draw();
    assert(!listening && !events && !pointer.window);
    settings[Shake].value=1;
    draw();
    assert(listening && events);
    settings[Shake].value=0;
    draw();
    assert(!listening && !events);
    Overlay o{};
    Art a{Ring,96,96,colors[0],255,LoadCursorW(nullptr,IDC_ARROW),12};
    HANDLE process=GetCurrentProcess();
    DWORD gdi=0,user=0;
    for (int i=0;i<100;i++) {
        o.show({-2400,-2400},a);
        assert(o.visible && o.image.n>97);
        o.show({-2401,-2401},a,150);
        o.release();
        if (!i) {
            gdi=GetGuiResources(process,GR_GDIOBJECTS);
            user=GetGuiResources(process,GR_USEROBJECTS);
        }
    }
    assert(gdi==GetGuiResources(process,GR_GDIOBJECTS));
    assert(user==GetGuiResources(process,GR_USEROBJECTS));
    DestroyWindow(Tray::hwnd);
    puts("Input subscription and 100 overlay lifecycle tests passed");
}
