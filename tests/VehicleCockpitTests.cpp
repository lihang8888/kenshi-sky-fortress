// SPDX-License-Identifier: GPL-3.0-or-later
#include "VehicleCockpit.h"
#include "DeckCruise.h"
#include <cstdio>
#include <stdexcept>
using namespace VehicleCockpit;
static void Check(bool ok,const char* why) { if(!ok) throw std::runtime_error(why); }
int main()
{
    try
    {
        Input in;in.mode(true,W);Axes a=in.tick(W,true,false,false);
        Check(!a.throttle && in.captured(),"enter replays a key held before mode entry");
        in.tick(0,true,false,false);a=in.tick(W|D|LSHIFT,true,false,false);
        Check(a.throttle==1 && a.yaw==-1 && a.lift==1,"combined direct inputs lost");
        Check(in.tick(RSHIFT,true,false,false).lift==1 && in.tick(RCTRL,true,false,false).lift==-1,"right modifiers");
        Check(in.tick(RSHIFT|LSHIFT,true,false,false).lift==1 && !in.tick(RSHIFT|LCTRL,true,false,false).lift,"modifier combinations");
        in.tick(0,true,false,false);
        a=in.tick(ALL,true,false,false);Check(!a.throttle && !a.yaw && !a.lift,"opposing keys do not cancel");
        a=in.tick(W|D,true,true,false);Check(!in.captured() && !a.throttle && !a.yaw,"Alt did not release input");
        a=in.tick(W|D,true,false,false);Check(!a.throttle && !a.yaw,"Alt release replays held keys");
        in.tick(0,true,false,false);a=in.tick(S|A|LCTRL,true,false,false);
        Check(a.throttle==-1 && a.yaw==1 && a.lift==-1,"reverse/yaw/descent axis signs");
        in.tick(0,false,false,false);a=in.tick(W,true,false,false);
        Check(!a.throttle,"focus regain replays unseen held keys");
        in.tick(0,true,false,false);a=in.tick(W,true,false,true);Check(!a.throttle,"pause accepts throttle");
        a=in.tick(W,true,false,false);Check(!a.throttle,"unpause replays held key");
        in.tick(0,true,false,false);a=in.tick(W,true,false,false);Check(a.throttle==1,"fresh press after pause blocked");
        in.disarm(W);a=in.tick(W,true,false,false);Check(!a.throttle,"emergency/obstacle stop retriggers held key");
        in.tick(0,true,false,false);a=in.tick(S,true,false,false);Check(a.throttle==-1,"retreat after obstacle blocked");
        in.mode(false,S);a=in.tick(W,true,false,false);Check(!a.throttle && !in.captured(),"mode exit retains control");
        Check(ORBIT_RADIANS_PER_PIXEL>0 && 1000*ORBIT_RADIANS_PER_PIXEL<0.9,"mouse remains over-sensitive for a1000-pixel sweep");
        Check(Pitch(1,100)==1.35 && Pitch(0,-100)==-0.15,"camera pitch flips");
        Check(Zoom(100,120,50,1500)<100 && Zoom(100,-120,50,1500)>100,"wheel direction wrong");
        Check(Zoom(1490,-1200,50,1500)==1500 && Zoom(51,1200,50,1500)==50,"zoom escapes hull-sized bounds");
        DeckCruise::Controller ship;MovementControls::Vector p;
        ship.setSpeed(24);
        for(int i=0;i<200;++i) { ship.manualVelocity(p,MovementControls::Vector(0,12,24));ship.tick(1.0/30,false,p); }
        Check(ship.horizontalSpeed()>23.9 && ship.verticalSpeed()>11.9,"lift input steals forward speed");
        ship.brake();for(int i=0;i<300 && ship.active();++i) ship.tick(1.0/30,false,p);
        Check(!ship.active(),"released direct input never reaches a full stop");
        std::puts("PASS VehicleCockpit: mode/Alt/focus/edit/pause held-key barriers, reverse and independent axes, emergency retreat, bounded orbit/zoom and direct smooth stop");return 0;
    }
    catch(const std::exception& e) { std::printf("FAIL VehicleCockpit: %s\n",e.what());return 1; }
}
