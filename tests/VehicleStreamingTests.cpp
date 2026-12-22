// SPDX-License-Identifier: GPL-3.0-or-later
#include "VehicleStreaming.h"
#include <cstdio>
#include <stdexcept>
using namespace VehicleStreaming;
static void Check(bool ok,const char* why) { if(!ok) throw std::runtime_error(why); }
int main()
{
    try
    {
        Check(Container(Cell(23,35))==2264 && Container(Cell(24,35))==2265,"rescue zone containers");
        Check(!Container(Cell(-1,35)) && !Container(Cell(64,1)),"invalid container hint");
        for(int i=1;i<=4096;++i)
            Check(Container(Cell((i-1)&63,(i-1)>>6))==static_cast<unsigned int>(i),"container roundtrip");
        std::vector<Cell> homes;
        for(int i=0;i<1000;++i) Check(Append(homes,Cell(25,34),HOME_LIMIT),"shared original owner zone duplicated");
        Check(homes.size()==1,"multiple ships multiply terrain leases for the same owner");
        Check(LeaseSeconds(Cell(25,34),homes)==60 && LeaseSeconds(Cell(10,10),homes)==8,
            "prefetched terrain inherits long original-owner residency and retains unnecessary trail");
        for(int i=0;i<3;++i) Check(Append(homes,Cell(i,0),HOME_LIMIT),"bounded owner zone rejected");
        Check(!Append(homes,Cell(10,10),HOME_LIMIT) && homes.size()==4,"owner budget silently expanded");
        Check(!Append(homes,Cell(-1,10),REQUEST_LIMIT) && !Append(homes,Cell(64,10),REQUEST_LIMIT),"map bounds accepted");
        Vector p(-30000,1900,12000),goal(20000,0,0);
        Vector ahead=Lookahead(p,Vector(80,0,0),goal);
        Check(ahead.y==p.y && ahead.x-p.x>450 && ahead.x-p.x<500,"normal cruise prefetch misses braking corridor");
        Check(Lookahead(p,Vector(),Vector()).dot(Vector(1,0,0))==p.x,"stopped ship loads a random region");
        ahead=Lookahead(p,Vector(0,0,-80),Vector());
        Check(ahead.z<p.z-450 && ahead.z>p.z-500,"braking momentum corridor lost");
        ahead=Lookahead(p,Vector(1000,0,0),goal);
        Check(ahead.x-p.x<=1200,"high game speed loads unbounded route");
        std::puts("PASS VehicleStreaming: unique owner leases, native map/resource limits, local intent/braking corridor and no remote-goal expansion");return 0;
    }
    catch(const std::exception& e) { std::printf("FAIL VehicleStreaming: %s\n",e.what());return 1; }
}
