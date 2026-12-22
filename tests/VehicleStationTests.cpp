// SPDX-License-Identifier: GPL-3.0-or-later
#include "VehicleStation.h"
#include "DeckCruise.h"
#include <cstdio>
#include <stdexcept>

static void Check(bool ok,const char* msg) { if(!ok) throw std::runtime_error(msg); }
int main()
{
    using namespace VehicleStation;
    using MovementControls::Vector;
    try
    {
        Check(Binding(false,false,false,1)==WAIT && Binding(false,false,true,3)==CONNECT,"rebind after save");
        Check(Binding(false,false,false,31)==DISCONNECT && Binding(true,false,true,0)==DISCONNECT &&
            Binding(false,true,true,0)==DISCONNECT,"timeout, ship or town mismatch");
        Outboard pod;
        for(int i=0;i<90;++i) pod.step(.03f,75,0,false);
        Check(pod.pitch<0.01f && pod.rate>5,"side thrust");
        for(int i=0;i<120;++i) pod.step(.03f,-16,0,false);
        Check(pod.pitch<0.01f && pod.rate<0,"astern thrust");
        for(int i=0;i<90;++i) pod.step(.03f,0,0,false);
        Check(pod.pitch>1.56f && pod.rate>1,"hover");
        for(int i=0;i<90;++i) pod.step(.03f,0,0,true);
        Check(!pod.rate,"landed idle");
        for(int i=0;i<110;++i) pod.step(.03f,0,1,true,1.4f,65);
        Check(pod.boom>=0.99f && pod.erect>=0.99f && pod.pitch<.01f && fabs(pod.yaw-1.4f)<.01 && pod.rate>3 && fabs(pod.efficiency-.65)<.01,"outboard generation");
        {
            Outboard seq;
            for(int i=0;i<15;++i) seq.step(.03f,0,0.34f,true,1.4f,65);
            Check(seq.boom>0.5f && seq.boom<0.98f && seq.erect==0.0f && fabs(seq.yaw)<1e-6f && seq.efficiency==0.0f,"boom must extend before mast pivots upright");
            for(int i=0;i<30;++i) seq.step(.03f,0,0.55f,true,1.4f,65);
            Check(seq.boom>=0.98f && seq.erect>0.3f && fabs(seq.yaw)<1e-6f && seq.efficiency==0.0f,"mast erection must keep yaw locked at 0");
            for(int i=0;i<90;++i) seq.step(.03f,0,1.0f,true,1.4f,65);
            Check(seq.boom>=0.99f && seq.erect>=0.99f && fabs(seq.yaw-1.4f)<0.01f && seq.efficiency>0.6f,"full boom+erect unlocks yaw and power");
            seq.step(.03f,0,0.2f,true,1.4f,65);
            Check(seq.boom>=0.99f && seq.erect>=0.99f && seq.yaw<1.4f && seq.efficiency==0.0f,"retract must center yaw before folding mast down");
            for(int i=0;i<40;++i) seq.step(.03f,0,0.0f,true,1.4f,65);
            Check(seq.boom>=0.99f && seq.erect<0.8f && seq.erect>0.02f,"retract must fold mast before retracting boom");
            for(int i=0;i<90;++i) seq.step(.03f,0,0.0f,true,1.4f,65);
            Check(seq.erect<0.01f && seq.boom<0.01f && fabs(seq.yaw)<0.01f,"retract finishes fully stowed");
        }
        pod.step(.03f,0,1,true,-1.75f,80);
        Check(pod.efficiency==0,"backwind cannot generate");
        for(int i=0;i<120;++i) pod.step(.03f,0,1,true,-1.75f,0);
        Check(pod.rate==0 && pod.efficiency==0,"calm wind");
        {
            Outboard climbPod, cruisePod;
            for(int i=0;i<60;++i)
            {
                cruisePod.step(.03f,60.0,0.0f,false,0.0f,0.0f,0.0,0.0f);
                climbPod.step(.03f,24.0,0.0f,false,0.0f,0.0f,18.0,0.9f);
            }
            Check(climbPod.pitch>0.6f && climbPod.rate>9.0f && climbPod.rate>cruisePod.rate,"climb feedback pitches nacelles up and boosts RPM");
            State s1, s5;
            s1.toggle(true); s5.toggle(true);
            s1.tick(0.05f); s5.tick(0.25f);
            Check(fabs(s5.fraction-s1.fraction*5.0f)<1e-4f,"station deploy scales linearly with game speed");
        }
        float generated=0,rated=0;
        Check(Supply(true,true,true,generated,rated,.45f) && generated==900 && rated==2000,"wind power");
        State s;
        Check(!s.toggle(false) && !s.locked(),"flight deployment");
        Check(s.toggle(true) && s.locked() && !s.online(),"deployment lock");
        s.tick(1);s.tick(0);
        Check(s.toggle(false) && s.locked() && !s.online(),"partial retract");
        Check(!s.toggle(true),"double toggle");
        s.tick(1.1f);
        Check(!s.locked() && s.toggle(true),"could not redeploy");
        for(int i=0;i<43;++i) s.tick(0.1f);
        Check(s.online(),"no power at full extension");
        for(int mask=0;mask<8;++mask)
        {
            float current=12,maximum=45;
            const bool fed=Supply((mask&1)!=0,(mask&2)!=0,(mask&4)!=0,current,maximum);
            Check(fed==(mask==7) && current==(fed?2012:12) && maximum==(fed?2045:45),"grid scope");
        }
        Check(s.toggle(true) && !s.online() && s.locked(),"supply during retraction");
        s.tick(4.3f);Check(!s.locked(),"stuck");
        Check(!PropellerRate(0) && PropellerRate(-16)<0 && PropellerRate(12)<PropellerRate(45),"thrust animation");
        DeckCruise::Controller c;Vector p(0,200,0);
        Check(!c.start(DeckDrive::DESTINATION,p,Vector(),Vector(300000,0,0),45,0),"ordinary range bypass");
        Check(c.start(DeckDrive::DESTINATION,p,Vector(),Vector(300000,0,0),45,0,true) && c.goal().y==200,"map route");
        Check(!c.start(DeckDrive::DESTINATION,p,Vector(),Vector(1000001,0,0),45,0,true),"map range");
        Check(!DeckCruise::PreferReverse(3.14,10000,45,625,0),"long range slow reverse");
        Check(DeckCruise::PreferReverse(3.14,200,45,625,0),"short reverse");
        Check(DeckCruise::PreferReverse(3.14,420,75,920,0),"large ship stern sector reverse");
        Check(DeckCruise::PreferReverse(2.0,900,75,920,0,true),"canyon escape window reverse");
        for(int j=0;j<4;++j)
        {
            const Vector target(j==0?0:((j==1)?75:-70),200,j==3?-25:-200);
            p=Vector(0,200,0);c.stop();
            DeckYaw::Controller turn;
            double theta=0;
            Check(c.start(DeckDrive::DESTINATION,p,Vector(),target,45,0),"astern route");
            for(int i=0;i<30000 && c.active();++i)
            {
                const Vector before=p;
                const double dt=DeckCruise::SafeStep(c.actualSpeed(),DeckYaw::MaxRate(c.horizontalSpeed(),625),625);
                double error=0;
                c.tickWithHeading(dt,false,Vector(sin(theta),0,cos(theta)),true,p,error,625);
                const double d=DeckCruise::Length(p-before);
                const double yaw=turn.tickToward(error,dt,c.horizontalSpeed(),625,d);
                theta+=yaw;
                Check(d+625*fabs(yaw)<=0.801,"turn budget");
                Check(!c.active() || (c.reversing() && c.horizontalSpeed()<=DeckCruise::REVERSE_SPEED+0.001),"reverse cap");
                Check(fabs(theta)<(j?1.65:0.0001),"unnecessary spin");
            }
            Check(!c.active() && DeckCruise::Length(p-target)<0.15,"failed to dock");
        }
        p=Vector(280000,200,-280000);
        const Vector distant=p+Vector(0,0,-180);
        Check(c.start(DeckDrive::DESTINATION,p,Vector(),distant,45,0,true),"remote start");
        for(int i=0;i<5000 && c.active();++i)
        {
            double heading=0;
            c.tickWithHeading(0.006,false,Vector(0,0,1),true,p,heading,625);
            p=Vector(static_cast<float>(p.x),200,static_cast<float>(p.z));
            c.reconcile(p);
        }
        Check(!c.active() && DeckCruise::Length(p-distant)<0.1,"stalled by float rounding");
        c.start(DeckDrive::MANUAL,p,Vector(0,0,1),Vector(),24,0);
        for(int i=0;i<180;++i) c.tick(1.0/30,false,p,625);
        c.start(DeckDrive::DESTINATION,p,Vector(),p+Vector(0,0,-90),24,0);
        double error=0;c.tickWithHeading(0.01,false,Vector(0,0,1),true,p,error,625);
        Check(c.reversing() && c.velocity().z>23.9 && !error,"instant velocity reversal");
        p=Vector(0,200,0);c.stop();
        Check(c.start(DeckDrive::DESTINATION,p,Vector(),Vector(0,200,-800),75,0),"forced reverse route");
        c.forceReverse(true);
        for(int i=0;i<200;++i)
        {
            double herr=0;c.tickWithHeading(1.0/30,false,Vector(0,0,1),true,p,herr,920);
            Check(c.reversing() && c.horizontalSpeed()<=DeckCruise::REVERSE_SPEED+0.001,"forced reverse latch or speed cap");
        }
        std::puts("PASS VehicleStation: lock, grid, propellers, map, astern docking, inertia");return 0;
    }
    catch(const std::exception& e) { std::printf("FAIL VehicleStation: %s\n",e.what());return 1; }
}
