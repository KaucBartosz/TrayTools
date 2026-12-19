#include "TrayProjector.cpp"
#include <cassert>
#include <cstdio>
int wmain() {
    Screens before{},after{};
    before.list[before.count++]={{1,0},2};
    after=before;
    assert(!after.addedTo(before));
    after.list[after.count++]={{1,0},3};
    assert(after.addedTo(before));
    assert(!before.addedTo(after));
    assert(!external(DISPLAYCONFIG_OUTPUT_TECHNOLOGY_DISPLAYPORT_EMBEDDED));
    assert(external(DISPLAYCONFIG_OUTPUT_TECHNOLOGY_HDMI));
    assert(!after.needsRepair());
    after.internal=true;
    assert(after.needsRepair());
    after.mirrored=true;
    assert(!after.needsRepair());
    after.mirrored=false;
    after.count=0;
    assert(!after.needsRepair());
    Screens live;
    if (!snapshot(live)) return 1;
    printf("External targets %u, validate clone %ld, extend %ld\n",live.count,configure(false,true),configure(true,true));
    return 0;
}
