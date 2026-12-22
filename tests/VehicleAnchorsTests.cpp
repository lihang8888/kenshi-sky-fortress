// SPDX-License-Identifier: GPL-3.0-or-later
#include "VehicleAnchors.h"
#include <cstdio>
#include <stdexcept>
#include <limits>
using MovementControls::Vector;
static void Check(bool ok,const char* why) { if(!ok) throw std::runtime_error(why); }
int main()
{
    try
    {
        VehicleAnchors::Registry<int> registry;
        for(int i=0;i<32;++i) Check(registry.remember(i,Vector(i,1000,0)),"valid parked anchor rejected");
        Check(!registry.remember(32,Vector()),"parked anchors exceed existing native budget");
        Check(registry.remember(0,Vector(-10,1200,0)),"repositioned parked anchor not replaced");
        std::vector<Vector> points(32,Vector());registry.appendWithin(points,Vector(),Vector(100,0,100));
        Check(points.size()==64 && points[32].x==-10,"current seeds lost, moved anchor stale, or native64 limit exceeded");
        points.clear();registry.appendWithin(points,Vector(-10,0,0),Vector(1,0,1));
        Check(points.size()==1 && points[0].y==1200,"task bounds/altitude incorrect");
        registry.forget(0);points.clear();registry.appendWithin(points,Vector(-10,0,0),Vector(1,0,1));
        Check(points.empty(),"deleted/active vehicle leaves stale parked reference");
        Check(!registry.remember(2,Vector(std::numeric_limits<double>::infinity(),0,0)),"nonfinite seed accepted");
        registry.clear();Check(!registry.size(),"world reset leaves parked seeds");
        std::puts("VehicleAnchors: PASS (parked geometry, current/parked budget, bounds, relocation, lifecycle)");return 0;
    }
    catch(const std::exception& e) { std::printf("FAIL: %s\n",e.what());return 1; }
}
