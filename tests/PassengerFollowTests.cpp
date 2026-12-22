// SPDX-License-Identifier: GPL-3.0-or-later
#include "PassengerFollow.h"
#include <cstdio>
#include <stdexcept>
#include <limits>
using namespace PassengerFollow;
void Check(bool v,const char* message) { if(!v) throw std::runtime_error(message); }
bool Equal(const Vector& a,const Vector& b) { const Vector d=a-b; return d.dot(d)<1e-10; }
int main()
{
    try
    {
        Session s; Vector result(1,2,3);
        Check(!s.destination(Vector(),result) && Equal(result,Vector(1,2,3)),"inactive session never moves a passenger");
        const Vector platform(-31035.5,1768.41,13933.2),person(-30965,1815.93,14062.8);
        Check(!s.begin(platform,6,4) && !s.active() && !s.destination(person,result) && Equal(result,Vector(1,2,3)),"regression: six standing passengers with only four navigation-ready members must not begin or move anyone");
        Check(!s.begin(platform,0,0) && !s.active(),"an empty platform does not start a passenger hold");
        Check(s.begin(platform,6,6) && s.move(platform+Vector(0,10,0)) && s.destination(person,result) && Equal(result,person+Vector(0,10,0)),"complete roster can retry and immediately lift every passenger");
        Check(!s.begin(platform,6,4) && s.active() && s.destination(person,result) && Equal(result,person+Vector(0,10,0)),"a rejected second begin cannot replace an active hold");
        Check(s.move(platform+Vector(5,30,-8)) && s.destination(person,result) && Equal(result,person+Vector(5,30,-8)),"consecutive moves use original baseline without double displacement");
        Check(s.move(platform) && s.destination(person,result) && Equal(result,person),"undo and reset restore original offset");
        Check(!NeedsCorrection(result,result) && !NeedsCorrection(result+Vector(0,0.0001,0),result),"stable positions avoid repeated teleports");
        Check(NeedsCorrection(result-Vector(0,100,0),result),"ground snap is detected during temporary hold");
        Check(s.matches(platform) && !s.matches(platform+Vector(1,0,0)),"external platform movement terminates stale hold");
        s.clear(); Check(!s.active() && !s.tick(1,false) && !s.expired(),"release removes all correction scheduling");
        Check(s.begin(platform,6,6) && !s.tick(0.01,false) && !s.tick(0.01,false) && !s.tick(0.01,false) && s.tick(0.01,false),"maintenance is limited to at most 30 callbacks per second");
        Check(s.tick(10,false) && !s.tick(0,false),"slow frames coalesce without a catch-up burst");
        s.clear(); s.begin(platform,6,6);
        for(int i=0;i<200;++i) s.tick(1,true);
        Check(!s.expired(),"paused editing does not consume hold timeout");
        for(int i=0;i<91;++i) s.tick(1,false);
        Check(s.expired(),"uncompleted hold has an active-time limit");
        s.clear(); Check(!s.begin(Vector(0,std::numeric_limits<double>::infinity(),0),6,6),"invalid platform cannot start hold");
        std::puts("PASS: immediate relative follow, consecutive edits/undo, idle correction suppression, 30 Hz bound, pause, release, stale target and timeout.");
        return 0;
    }
    catch(const std::exception& e) { std::fprintf(stderr,"FAIL: %s\n",e.what()); return 1; }
}
