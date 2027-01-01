// SPDX-License-Identifier: GPL-3.0-or-later
#include "VehicleDiscovery.h"
#include <cstdio>
struct Handle { unsigned int slot,serial; };
struct Key
{
    Handle h;
    explicit Key(const Handle& value):h(value) {}
    bool operator==(const Key& k) const { return h.slot==k.h.slot && h.serial==k.h.serial; }
};
int main()
{
    using namespace VehicleDiscovery;
    RetryClock clock;
    const unsigned long start=0xffffff00UL;
    if(!clock.refresh(start,false,true)) return 5;
    unsigned int passes=0;
    for(unsigned long ms=1;ms<=10000;++ms)
    {
        if(clock.refresh(start+ms,false,false)) ++passes;
        if(clock.recent(start+ms)!=(ms<2000)) return 6;
    }
    if(passes!=10 || !clock.refresh(start+10001,false,true) || !clock.recent(start+10002)) return 7;
    std::puts("PASS paused discovery: 10 bounded passes in 10s, 2s fast window, rollover, new creation");
    Handle recent[32],h={0,1};unsigned int count=0;
    for(unsigned int i=0;i<32;++i) { h.slot=i;Remember<Key>(recent,count,h); }
    h.slot=0;
    for(unsigned int n=0;n<5000;++n) Remember<Key>(recent,count,h);
    if(count!=32 || recent[31].slot!=0) return 1;
    for(unsigned int i=0;i<31;++i) if(recent[i].slot!=i+1) return 2;
    h.serial=2;Remember<Key>(recent,count,h);
    if(count!=32 || recent[0].slot!=2 || recent[30].serial!=1 || recent[31].serial!=2) return 3;
    if(!RefreshFacilities(false,0,false) || RefreshFacilities(true,249,true) ||
        !RefreshFacilities(true,250,true) || RefreshFacilities(true,3999,false) ||
        !RefreshFacilities(true,4000,false) || RefreshFacilities(true,10UL-0xfffffff0UL,true)) return 4;
    std::puts("PASS discovery: 5000 duplicate creates, serial reuse, capacity, visual refresh and DWORD rollover");
    return 0;
}
