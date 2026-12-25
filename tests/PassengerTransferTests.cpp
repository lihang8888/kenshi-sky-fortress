// SPDX-License-Identifier: GPL-3.0-or-later
#include "PassengerTransfer.h"
#include <cstdio>
#include <limits>
#include <stdexcept>
using MovementControls::Vector;
void Check(bool c, const char* name) { if (!c) throw std::runtime_error(name); }
bool Near(const Vector& a, const Vector& b) { const Vector d=a-b; return d.dot(d)<1e-8; }
int main()
{
    try
    {
        Check(PassengerTransfer::Eligible(true,true,false,false,false), "standing player passenger accepted");
        Check(!PassengerTransfer::Eligible(true,false,false,false,false), "ground character below platform excluded");
        Check(!PassengerTransfer::Eligible(false,true,false,false,false), "non-player excluded");
        Check(!PassengerTransfer::Eligible(true,true,true,false,false), "dead excluded");
        Check(!PassengerTransfer::Eligible(true,true,false,true,false), "carried excluded");
        Check(!PassengerTransfer::Eligible(true,true,false,false,true), "ragdoll excluded");
        using namespace PassengerTransfer;
        Check(ReviewAt(0,true)<ReviewAt(1,true) && ReviewAt(1,true)<ReviewAt(2,true) &&
            ReviewAt(2,true)==.55f && ReviewAt(2,false)==3.f,"three distinct review times");
        Check(Settled(true,true,false,true,false) && Settled(true,false,false,true,false) &&
              Settled(false,true,true,true,false),"ship, moving and owned interior");
        Check(!Settled(false,true,false,true,false) && !Settled(false,false,false,false,false) &&
              !Settled(true,false,true,true,true) && !Settled(false,true,true,true,true) &&
              Settled(true,true,false,true,true),"terrain, incomplete, drop or verified stairs");
        Check(BusyWitness(true,true) && !BusyWitness(false,true) && !BusyWitness(true,false) &&
              !BusyWitness(false,false),"no busy retry without both witnesses");
        const Vector saved(110085,1112.34,-13224.5),raised(110085,1122.91,-13224.5);
        const Vector nav(110085,1112.04,-13225.3);
        RaisedWitness<unsigned int> w;
        w.observe(1300781312U,true);w.observe(1300781312U,true);
        Check(!w.ready(),"two observations cannot bind a stationary worker");
        w.observe(1300781312U,true);
        Check(w.ready() && RaisedAtTransfer(saved,raised) && RejoinFloor(saved,raised,saved,nav,1),
              "214 worker, 10.57 offset, simulated matching floor");
        w.observe(1300781313U,true);
        Check(!w.ready() && w.samples==1,"replacement owner");
        w.observe(1300781313U,false);
        Check(!w.ready() && !w.samples,"busy or missing live face");
        Check(!RaisedAtTransfer(saved,raised+Vector(2,0,0)) && !RaisedAtTransfer(saved,raised+Vector(0,2,0))
            && !RaisedAtTransfer(raised,saved),"movement, excess gap and drop excluded");
        Check(!RejoinFloor(saved,raised,saved,raised,1) && !RejoinFloor(saved,raised,raised,nav,1)
            && !RejoinFloor(saved,raised,saved,nav,.1) &&
            !RejoinFloor(saved,raised,saved-Vector(0,1.6,0),nav,1) &&
            !RejoinFloor(saved,raised,saved,Vector(0,std::numeric_limits<double>::infinity(),0),1),
            "upper storey, wall, excessive physical offset and invalid face");
        std::puts("PASS 215 save rejoin: 214 stationary worker, stable identity and floor vetoes");
        Review normal(true);
        Check(!normal.due(0) && normal.due(.15f),"fast starts at 150 ms");
        normal.observe(true,true);
        Check(normal.due(.201f),"second clean sample");normal.observe(true,true);
        Check(!normal.complete() && normal.due(.201f),"third clean sample");normal.observe(true,true);
        Check(normal.complete() && normal.fast && normal.elapsed<.56f,"normal fast review");
        Review save(true);
        Check(save.due(.151f),"212 autosave first observation");save.observe(false,true);
        Check(save.fast && !save.streak && save.busy==1,"busy cannot earn credit");
        Check(!save.due(.10f) && save.due(.051f),"retry spaced");save.observe(true,true);
        Check(save.due(.201f),"stable after retry");save.observe(true,true);
        Check(!save.complete() && save.due(.201f),"still needs three");save.observe(true,true);
        Check(save.complete() && save.fast && save.elapsed<.71f,"transient clears on next sample");
        Review interrupted(true);
        interrupted.due(.15f);interrupted.observe(true,true);
        interrupted.due(.21f);interrupted.observe(false,true);
        Check(interrupted.fast && !interrupted.streak,"interruption cancels all credit");
        interrupted.due(.16f);interrupted.observe(true,true);
        interrupted.due(.21f);interrupted.observe(true,true);
        Check(!interrupted.complete(),"two after busy are insufficient");
        interrupted.due(.21f);interrupted.observe(true,true);
        Check(interrupted.complete(),"three after busy");
        for(int mode=0;mode<4;++mode)
        {
            Review slow(mode!=0);
            for(int tick=1;tick<=301 && !slow.complete();++tick)
            {
                if(!slow.due(.010f)) continue;
                slow.observe(mode==1,mode==0 || mode==2);
                Check(!slow.complete() || slow.elapsed>=3.f,"slow deadline retained");
                if(mode==1 || mode==3) Check(!slow.fast,"passenger failure including during busy");
            }
            Check(slow.complete() && !slow.fast && slow.regular==3 && slow.busy<=4,"bounded slow path");
        }
        Review late(true);
        Check(late.due(.75f),"frame hitch");late.observe(true,true);
        Check(!late.due(.001f) && late.due(.201f),"no catch-up burst");late.observe(true,false);
        Check(!late.fast && late.regular==1 && !late.due(.01f),"slow samples use original clock");
        std::puts("PASS passenger review: transient, interrupted, failed, delayed and persistent busy");
        std::puts("PASS passenger review: verified early handoff and uncertain fallback");
        const Vector platform(-31035,1708,13933), person(-31020,1712,13940);
        Vector next;
        Check(PassengerTransfer::Destination(person,platform,platform+Vector(50,0,-100),next) &&
            Near(next,person+Vector(50,0,-100)), "horizontal transfer preserves local position");
        Check(PassengerTransfer::Destination(person,platform,platform+Vector(0,80,0),next) &&
            Near(next,person+Vector(0,80,0)), "airborne transfer uses full height delta");
        const Vector first=next;
        Check(PassengerTransfer::Destination(first,platform+Vector(0,80,0),platform,next) &&
            Near(next,person), "reset transfers back without accumulated offset");
        Check(PassengerTransfer::Destination(person,platform,platform,next) && Near(next,person), "no delta leaves passenger unchanged");
        Check(!PassengerTransfer::Dropped(person,person), "stable passenger is not a drop");
        Check(PassengerTransfer::Dropped(person-Vector(0,30,0),person), "detect post-release drop without correcting it");
        next=person;
        Check(!PassengerTransfer::Destination(person,platform,Vector(0,std::numeric_limits<double>::infinity(),0),next)
            && Near(next,person), "invalid destination leaves result unchanged");
        Check(PassengerTransfer::NavigationMatches(true,true,true,person,person), "accept verified platform navigation face");
        Check(PassengerTransfer::NavigationMatches(true,false,false,person,person), "accept nearby exterior walkable surface");
        Check(!PassengerTransfer::NavigationMatches(false,true,true,person,person), "cached support cannot substitute for valid navigation key");
        Check(!PassengerTransfer::NavigationMatches(true,false,true,person,person), "reject another building interior");
        Check(!PassengerTransfer::NavigationMatches(true,true,true,person,person-Vector(0,70,0)), "reject ground navigation below airborne deck");
        std::puts("PASS: passenger membership, relative offsets, reset, invalid input, drop detection and navigation evidence including airborne-ground rejection.");
        return 0;
    }
    catch(const std::exception& e) { std::fprintf(stderr,"FAIL: %s\n",e.what()); return 1; }
}
