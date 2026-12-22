// SPDX-License-Identifier: GPL-3.0-or-later
#include "NavigationRebuild.h"
#include <cstdio>
#include <stdexcept>
static void Check(bool ok,const char* reason) { if(!ok) throw std::runtime_error(reason); }
int main()
{
    try
    {
        using namespace NavigationRebuild;
        using MovementControls::Vector;
        std::vector<Cell> cells;
        Check(Append(cells,Vector(-1,0,-1),Vector(1,0,1),0,0,100) && cells.size()==4,"negative boundary must use floor, not truncation");
        Check(Append(cells,Vector(-1,500,-1),Vector(1,500,1),0,0,100) && cells.size()==4,"vertical move must not duplicate zone jobs");
        Check(Append(cells,Vector(10000,0,10000),Vector(10001,0,10001),0,0,100) && cells.size()==5,"disjoint endpoint must not enqueue swept corridor");
        const size_t before=cells.size();
        Check(!Append(cells,Vector(0,0,0),Vector(2000,0,2000),0,0,100) && cells.size()==before,"oversized plan must preserve original queue");
        Check(!Append(cells,Vector(0,0,0),Vector(1,0,1),0,0,0),"invalid native cell size admitted");
        std::vector<Cell> shifted;
        Check(Append(shifted,Vector(1001,0,2001),Vector(1099,0,2099),1000,2000,100) && shifted.size()==1 && shifted[0].x==0 && shifted[0].z==0,"native world origin ignored");
        std::puts("PASS: rebuild endpoint union, duplicate zones, negative boundaries, native origin, no swept corridor and bounded atomic fallback");
    }
    catch(const std::exception& e) { std::puts(e.what()); return 1; }
    return 0;
}
