// SPDX-License-Identifier: GPL-3.0-or-later
#include "DeckYaw.h"
#include "DeckRigid.h"
#include <cstdio>
static void Check(bool p,const char* text) { if(!p) throw std::runtime_error(text); }
int main()
{
    try
    {
        DeckYaw::Controller slow;slow.steer(-1);const double first=slow.tick(1.0/30,0,50,0);
        Check(first<0 && fabs(first)<0.003,"left direction or angular acceleration wrong");
        for(int i=0;i<120;++i) slow.tick(1.0/30,0,50,0);
        const double lowRate=fabs(slow.rate());Check(lowRate>0.44 && lowRate<0.46,"hover yaw cap wrong");
        slow.steer(1);slow.tick(1.0/30,0,50,0);Check(slow.rate()<0,"turn input reversal instantaneously flips angular speed");
        slow.brake();for(int i=0;i<150 && slow.active();++i) slow.tick(1.0/30,0,50,0);
        Check(!slow.active(),"turn brake never finishes");
        DeckYaw::Controller fast;fast.steer(1);
        for(int i=0;i<120;++i) fast.tick(1.0/30,16,50,0.534);
        Check(fabs(fast.rate())<=lowRate*0.65,"fast cruise does not reduce turn rate");
        DeckYaw::Controller heavy;heavy.steer(1);
        for(int i=0;i<30;++i) heavy.tick(1.0/30,0,625,0);
        Check(fabs(heavy.rate())<0.08 && fabs(heavy.rate())>0.03,"megastructure rotational inertia spool-up wrong");
        heavy.brake();
        const double beforeCoast=heavy.rate();
        heavy.tick(1.0/30,0,625,0);
        Check(heavy.rate()>0 && heavy.rate()<beforeCoast,"megastructure rotational inertia fails to coast smoothly");
        DeckYaw::Controller towardPos;double heading=0;const double targetPos=1.5707963268;
        for(int i=0;i<400 && fabs(targetPos-heading)>1e-4;++i)
        {
            const double step=towardPos.tickToward(targetPos-heading,1.0/30,10,50,0.2);
            heading+=step;
            Check(heading<=targetPos+1e-9,"tickToward overshoots positive target");
        }
        Check(fabs(targetPos-heading)<0.01,"tickToward fails to converge to +90 deg");
        for(int i=0;i<30 && towardPos.active();++i) towardPos.tickToward(targetPos-heading,1.0/30,10,50,0.2);
        Check(!towardPos.active(),"tickToward remains active after settling");
        DeckYaw::Controller towardNeg;heading=0;const double targetNeg=-1.5707963268;
        for(int i=0;i<400 && fabs(targetNeg-heading)>1e-4;++i)
        {
            const double step=towardNeg.tickToward(targetNeg-heading,1.0/30,10,50,0.2);
            heading+=step;
            Check(heading>=targetNeg-1e-9,"tickToward overshoots negative target");
        }
        Check(fabs(targetNeg-heading)<0.01,"tickToward fails to converge to -90 deg");
        DeckYaw::Controller huge;huge.steer(1);
        for(int i=0;i<1000;++i)
        {
            const double a=huge.tick(1.0/30,16,4096,0.534);
            const DeckRigid::Transform t(MovementControls::Vector(),MovementControls::Vector(0.534,0,0),a);
            Check(t.bound(4096)<=0.800001,"outer hull exceeds per-step movement budget");
        }
        DeckYaw::Controller hugeToward;
        for(int i=0;i<1000;++i)
        {
            const double a=hugeToward.tickToward(1.0,1.0/30,16,4096,0.534);
            const DeckRigid::Transform t(MovementControls::Vector(),MovementControls::Vector(0.534,0,0),a);
            Check(t.bound(4096)<=0.800001,"tickToward outer hull exceeds per-step movement budget");
        }
        huge.stop();Check(!huge.active() && huge.rate()==0,"emergency stop retains angular momentum");
        std::puts("PASS DeckYaw: turn sign, angular ramps/reversal/brake, speed-dependent radius, huge footprint displacement budget");return 0;
    }
    catch(const std::exception& e) { std::printf("FAIL DeckYaw: %s\n",e.what());return 1; }
}
