// SPDX-License-Identifier: GPL-3.0-or-later
#include "TrialFlight.h"
#include "AutoSync.h"
#include <cstdio>
#include <stdexcept>
#include <limits>
using namespace TrialFlight;
void Check(bool v,const char* s) { if(!v) throw std::runtime_error(s); }
bool Equal(const Vector& a,const Vector& b) { const Vector d=a-b; return d.dot(d)<1e-8; }
int main()
{
    try
    {
        Session s; const Vector origin(-31115,1758,13853),axis(1,0,0); Vector out(7,8,9);
        Check(!s.tick(1,false,out) && Equal(out,Vector(7,8,9)),"idle flight must not publish a destination");
        Check(!s.begin(origin,axis,21,50) && !s.begin(origin,axis,10,51) && !s.begin(origin,Vector(0,1,0),10,50),"experimental route is bounded and horizontal");
        Check(s.begin(origin,axis,10,50),"valid short flight starts");
        Check(!s.tick(10,true,out) && Equal(out,Vector(7,8,9)) && s.travelled()==0,"pause must consume neither route nor time");
        Check(!s.tick(0.01,false,out) && !s.tick(0.01,false,out) && !s.tick(0.01,false,out),"flight updates are limited to 30 Hz");
        Check(s.tick(0.01,false,out) && Equal(out,origin+Vector(0.4,0,0)),"first step advances from the immutable origin");
        Check(s.tick(20,false,out) && Equal(out,origin+Vector(1.4,0,0)),"slow frame cannot jump the entire route");
        for(int i=0;i<1000 && s.active();++i) s.tick(0.04,false,out);
        Check(!s.active() && Equal(out,origin+Vector(50,0,0)),"route finishes at the exact endpoint with no overshoot");
        Check(!s.tick(1,false,out) && Equal(out,origin+Vector(50,0,0)),"finished route cannot continue moving");
        Check(s.begin(origin,Vector(0,0,-1),5,25),"a later route may use another horizontal direction");
        s.tick(0.1,false,out); const Vector stopped=out; s.stop();
        Check(!s.active() && !s.tick(1,false,out) && Equal(out,stopped),"manual stop preserves the current position");
        Check(!s.begin(Vector(0,std::numeric_limits<double>::infinity(),0),axis,10,50),"invalid origin cannot start a route");
        Session spatial;
        Check(spatial.begin(origin,Vector(0,1,0),3,5,true),"shared deck mode permits lift");
        Check(!spatial.tick(1,true,out) && spatial.travelled()==0,"vertical flight also pauses");
        for(int i=0;i<100 && spatial.active();++i) spatial.tick(0.1,false,out);
        Check(Equal(out,origin+Vector(0,5,0)) && !spatial.active(),"lift finishes at exact deck altitude");
        Check(spatial.begin(out,Vector(0,-1,0),3,5,true),"descent starts from current platform pose");
        for(int i=0;i<100 && spatial.active();++i) spatial.tick(0.1,false,out);
        Check(Equal(out,origin),"up/down route returns to initial height");
        Check(spatial.begin(origin,axis,3,250,true),"general mode removes cumulative100 and horizontal50 bounds");
        spatial.tick(0.1,false,out); const Vector retarget=out; spatial.stop();
        Check(spatial.begin(retarget,Vector(0,0,-1),3,3,true),"mid-flight route change starts from actual current pose");
        for(int i=0;i<100 && spatial.active();++i) spatial.tick(0.1,false,out);
        Check(Equal(out,retarget+Vector(0,0,-3)),"retarget does not jump to abandoned route origin");
        Check(!spatial.begin(origin,axis,3,1001,true) && !spatial.begin(origin,Vector(0,0,0),3,5,true),"general mode keeps finite nonzero direction and bounded command length");
        Session route; AutoSync::Scheduler rebuild;
        Check(route.begin(origin,axis,10,50),"route and reconstruction scheduler can be composed");
        for(int i=0;i<1000 && route.active();++i)
        {
            if(route.tick(1.0/60.0,false,out)) rebuild.moved();
            Check(!rebuild.tick(1.0/60.0,false,!route.active()),"navigation cannot be dispatched during continuous travel or before the final quiet interval");
        }
        Check(!route.active() && rebuild.pending(),"route completion retains a reconstruction request");
        for(int i=0;i<60;++i) Check(!rebuild.tick(1.0/60.0,false,false),"busy native subsystem cannot consume the stop request");
        Check(rebuild.pending() && rebuild.tick(0.01,false,true) && !rebuild.pending(),"stopped route reconstructs exactly once when the native subsystem becomes ready");
        std::puts("PASS: bounded horizontal trial, pause, 30 Hz, slow-frame bound, exact finish, manual stop and deferred reconstruction across native busy state.");
        return 0;
    }
    catch(const std::exception& e) { std::fprintf(stderr,"FAIL: %s\n",e.what()); return 1; }
}
