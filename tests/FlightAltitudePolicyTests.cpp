// SPDX-License-Identifier: GPL-3.0-or-later
#include "VehicleAltitude.h"
#include "DeckCruise.h"
#include <cstdio>
#include <limits>
#include <stdexcept>
using MovementControls::Vector;
static void Check(bool ok,const char* why) { if(!ok) throw std::runtime_error(why); }
int main()
{
    try
    {
        for(int i=0;i<1000;++i)
        {
            const double safe=-10000+i*20.0,current=safe+20;double target=0;
            Check(!VehicleAltitude::LandingRequested(false,false,false,0,current,safe),"low deck without stairs cannot take off");
            Check(VehicleAltitude::TakeoffRoot(current,safe,target) && target==current+30,"buried foundation changes takeoff distance");
            Check(VehicleAltitude::LandingRequested(false,true,false,0,target,safe),"successful takeoff without stair cannot land");
            Check(VehicleAltitude::LandingRequested(false,false,true,-42,target,safe),"buried stair hides airborne main deck");
            Check(!VehicleAltitude::LandingRequested(true,true,false,0,target,safe),"safe mooring incorrectly requests another descent");
            Check(!VehicleAltitude::LandingRequested(false,false,true,0,current,safe),"grounded entrance misclassified");
            Check(VehicleAltitude::LandingRequested(false,false,true,10,current,safe),"positive entrance gap ignored");
        }
        // Actual user geometry: first flight formerly tried to offset a buried
        // entrance by72.3 units. New takeoff is30 units unless main deck starts
        // below its proven safe floor, independent of the stair measurement.
        const double original=1679.4869,minimum=1659.04;
        for(int speed=1;speed<=5;speed+=2)
        {
            double target=0;Check(VehicleAltitude::TakeoffRoot(original,minimum,target),"real root takeoff rejected");
            DeckCruise::Controller control;Vector point(0,original,0);double total=0;
            control.manualVelocity(point,Vector());Check(control.setAltitude(point,target,12,true),"height controller rejected takeoff");
            for(int frame=0;frame<10000 && control.altitudeActive();++frame)
            {
                const double dt=(std::min)(DeckCruise::STEP,1.0/120*speed);Vector next=point;
                control.tick(dt,false,next);
                Check(next.y>=point.y && next.y<=target+1e-7,"takeoff moved downward/overshot");
                Check(next.y-point.y<=12*dt+1e-6,"vertical rate exceeded fixed limit");
                point=next;total+=dt;
            }
            Check(fabs(point.y-(original+30))<1e-5 && total>=2.5-1e-7,"takeoff did not reach main-deck reference goal");
            Check(control.setAltitude(point,minimum,12,true),"safe descent rejected without stair");
            for(int frame=0;frame<10000 && control.altitudeActive();++frame)
            { Vector next=point;control.tick(1.0/120*speed,false,next);Check(next.y>=minimum-1e-6 && next.y<=point.y,"safe descent overshot");point=next; }
            Check(fabs(point.y-minimum)<1e-5,"descent did not reach safe mooring height");
        }
        double raised=0;
        Check(VehicleAltitude::TakeoffRoot(100,120,raised) && raised==150,"buried main deck not cleared on takeoff");
        Check(!VehicleAltitude::TakeoffRoot(std::numeric_limits<double>::quiet_NaN(),0,raised),"invalid root approved");
        std::puts("PASS FlightAltitudePolicy:1000 world origins and buried/missing/connected stairs;actual user-height takeoff and safe descent at1x/3x/5x with fixed rate/no overshoot;main-deck clearance independent of stair depth");return 0;
    }
    catch(const std::exception& e) { std::printf("FAIL FlightAltitudePolicy: %s\n",e.what());return 1; }
}
