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
        // 214 autosave2 crossed from (50,17/18) to (55/56,29).
        std::vector<Cell> oldZones,newZones;
        oldZones.push_back(Cell(50,17));oldZones.push_back(Cell(50,18));
        newZones.push_back(Cell(55,29));newZones.push_back(Cell(56,29));
        std::vector<Cell> batch=oldZones;
        batch.insert(batch.end(),newZones.begin(),newZones.end());
        PurgeJobs jobs;
        jobs.begin(2);
        Check(!CanReuse(batch,oldZones,newZones,jobs),"dispatch is not completion");
        jobs.finish(1,true);
        Check(!CanReuse(batch,oldZones,newZones,jobs),"missing first splice");
        jobs.finish(0,true);
        Check(CanReuse(batch,oldZones,newZones,jobs),"214 four to two zones");
        std::vector<Cell> mixed=newZones;mixed.push_back(oldZones[1]);
        Check(CanReuse(batch,oldZones,mixed,jobs) && Contains(mixed,Cell(50,18)),
              "shared endpoints kept in destination");
        Check(!CanReuse(batch,oldZones,batch,jobs),"no change for same zones");
        batch.push_back(Cell(49,17));
        Check(!CanReuse(batch,oldZones,newZones,jobs),"third unknown zone cannot be dropped");
        batch.pop_back();
        jobs.finish(0,true);
        Check(!CanReuse(batch,oldZones,newZones,jobs),"later work invalidates proof");
        jobs.begin(2);jobs.finish(0,true);jobs.finish(1,false);
        Check(!CanReuse(batch,oldZones,newZones,jobs),"unfiltered task");
        jobs.begin(16);
        for(unsigned int j=0;j<16;++j) jobs.finish(j,true);
        Check(jobs.complete(),"sixteen certificates");
        jobs.begin(0);Check(!jobs.complete(),"reset");
        jobs.begin(17);Check(!jobs.complete(),"over limit");
        std::puts("PASS 215 purge completion, changed zone, shared destination, 214 four-zone replay");
        std::puts("PASS: rebuild endpoint union, duplicate zones, negative boundaries, native origin, no swept corridor and bounded atomic fallback");
    }
    catch(const std::exception& e) { std::puts(e.what()); return 1; }
    return 0;
}
