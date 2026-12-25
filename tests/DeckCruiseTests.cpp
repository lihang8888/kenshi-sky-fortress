// SPDX-License-Identifier: GPL-3.0-or-later
#include "DeckCruise.h"
#include "DeckYaw.h"
#include "DeckRigid.h"
#include "VehicleCollision.h"
#include <stdexcept>
#include <cstdio>
using MovementControls::Vector;
static void Check(bool ok,const char* text) { if(!ok) throw std::runtime_error(text); }
static double Distance(const Vector& a,const Vector& b) { return DeckCruise::Length(a-b); }
static bool Tick(DeckCruise::Controller& ship,Vector& p)
{
    const Vector before=p;const double dt=DeckCruise::SafeStep(ship.actualSpeed(),0,0);
    const bool moved=ship.tick(dt,false,p);
    Check(Distance(before,p)<=0.701,"native translation substep budget exceeded");return moved;
}
static double Voyage(double multiplier,double fps)
{
    DeckCruise::Controller ship;DeckCruise::Clock clock;DeckYaw::Controller yaw;
    Vector p;ship.start(DeckDrive::MANUAL,p,Vector(0,0,1),Vector(),80,0);yaw.steer(1);
    double maxOuter=0;
    for(int frame=0;frame<static_cast<int>(10*fps);++frame)
    {
        clock.begin(1/fps,multiplier,false);unsigned int steps=0;
        while(true)
        {
            const double dt=DeckCruise::SafeStep(ship.actualSpeed(),DeckYaw::MaxRate(ship.actualSpeed()),100);
            if(!clock.take(dt)) break;
            const Vector before=p;ship.tick(dt,false,p);
            const double translation=Distance(before,p),angle=yaw.tick(dt,ship.horizontalSpeed(),100,translation);
            const double outer=translation+100*fabs(angle);
            if(outer>maxOuter) maxOuter=outer;
            Check(outer<0.71,"high-speed combined yaw/translation exceeds outer hull budget");++steps;
        }
        Check(steps<=DeckCruise::MAX_SUBSTEPS && !clock.limited(),"normal accelerated game frame throttled");
    }
    Check(maxOuter>0.4,"voyage never exercised high-speed steps");
    return p.z;
}
static double TimedDeck(double speed,double multiplier,int fps,bool turning)
{
    DeckCruise::Clock clock;DeckCruise::Controller ship;DeckYaw::Controller yaw;
    const double radius=870.92;
    Vector p(-33761.4,1629.33,16115);
    const Vector goal=p+Vector(turning?11000:0,0,10000);
    Check(ship.start(DeckDrive::DESTINATION,p,Vector(),goal,speed,0),"deck route");
    double heading=0,steady=0;
    unsigned int commits=0,total=0;
    for(int frame=0;frame<12*fps;++frame)
    {
        clock.begin(1.0/fps,multiplier,false);
        for(;;)
        {
            const double dt=clock.takeFlight(ship.horizontalSpeed(),yaw.rate(),radius,true);
            if(!dt) break;
            Vector next;unsigned int slices=0;double angle=0;
            Check(DeckCruise::Integrate(ship,yaw,dt,p,Vector(sin(heading),0,cos(heading)),true,radius,next,angle,slices),"batch failed");
            Check(Distance(p,next)+radius*fabs(angle)<=16.0 && slices && slices<=64,"swept limit");
            if(frame>=10*fps) steady+=Distance(p,next);
            ++commits;total+=slices;
            p=Vector((float)next.x,(float)next.y,(float)next.z);ship.reconcile(p);heading+=angle;
        }
        Check(!clock.limited() && clock.dropped()==0,"time dropped in simulated normal frame");
    }
    if(!turning)
    {
        Check(fabs(steady/2-speed*multiplier)<0.2,"tier or multiplier flattened");
        if(fps==30 && speed==75) std::printf("75 x%.0f: %.1f units/sec, %u steering slices, %u swept commits\n",multiplier,steady/2,total,commits);
    }
    else Check(heading>0.2 && heading<1.2,"turn failed");
    clock.begin(1,5,true);Check(!clock.takeFlight(speed,0,radius,true),"paused batch");
    return steady;
}
static void TestRegionWait()
{
    using namespace DeckCruise;
    Vector p(114357,1049.86,-6766.94),goal(109801,1106.57,-2663.36),probe(114018,1049.86,-6281);
    Controller ship;
    Check(ship.start(DeckDrive::DESTINATION,p,Vector(),goal,75,0,true),"216 route");
    for(int i=0;i<600;++i) Tick(ship,p);
    const Vector original=ship.goal();
    const double distance=ship.travelled();
    Check(distance>1 && ship.horizontalSpeed()>0,"approaching region");
    Check(!ship.waitForRegion(OutsideMap,probe,920) && !ship.waitForRegion(InvalidBounds,probe,920) &&
        !ship.waitForRegion(RequestLimit,probe,920) && !ship.waitForRegion(StreamUnavailable,probe,920) &&
        !ship.waitForRegion(RegionReady,probe,920) && !ship.waitForRegion(GridPending,probe,0),"invalid waits");
    Check(ship.waitForRegion(ZonePending,probe,920) && ship.active() && ship.actualSpeed()==0 &&
        !ship.braking() && ship.waitingForRegion(),"preserve active command, hold at rest");
    DeckYaw::Controller yaw;
    Vector next=p;double angle=0;unsigned int slices=0;
    for(int i=0;i<60;++i)
    {
        Check(!ship.releaseRegion(i%2?GridPending:GroundPending) && !ship.tick(.01,false,next) &&
            !Integrate(ship,yaw,.05,p,Vector(0,0,1),true,920,next,angle,slices),"pending advance");
        Check(!Distance(p,next) && ship.travelled()==distance && !Distance(ship.goal(),original) &&
            !Distance(ship.corridor(),probe) && ship.corridorRadius()==920,"region or goal drift");
    }
    Controller cancelled=ship;
    cancelled.brake();
    Check(!cancelled.waitingForRegion() && !cancelled.releaseRegion(RegionReady),"brake forgot wait");
    cancelled=ship;cancelled.stop();
    Check(!cancelled.active() && !cancelled.releaseRegion(RegionReady),"stop must cancel");
    cancelled=ship;cancelled.manualVelocity(p,Vector(0,0,10));
    Check(cancelled.continuous() && !cancelled.waitForRegion(ZonePending,probe,920) &&
        !cancelled.releaseRegion(RegionReady),"manual takeover");
    cancelled=ship;
    Check(cancelled.start(DeckDrive::DESTINATION,p,Vector(),p+Vector(500,0,0),75,0,true) &&
        !cancelled.releaseRegion(RegionReady) && Distance(original,cancelled.goal())>1,"new route wins");
    Check(ship.releaseRegion(RegionReady) && !ship.releaseRegion(RegionReady) &&
        Integrate(ship,yaw,.05,p,Vector(0,0,1),true,920,next,angle,slices) &&
        ship.travelled()>distance && ship.horizontalSpeed()<1 && !Distance(ship.goal(),original),
        "resume once from rest, original goal");
    std::puts("PASS 217 waypoint wait, full region, no drift, cancel, retarget and restart");
}

static void TestLargeHullLift()
{
    using namespace DeckCruise;
    // 220: raising deck AGL to 900 from root 2606, interrupted near 3157.
    const double radii[]={920,1250,1300,1350,1400,1600,2400};
    for(int i=0;i<7;++i) for(int descending=0;descending<2;++descending)
    {
        const double r=radii[i];
        const double target=descending?2606:3256;
        Vector p(109994,descending?3256:2606,95021.578125);
        Controller ship;DeckYaw::Controller helm;Clock clock;
        Check(ship.setAltitude(p,target,FAST_ALTITUDE_SPEED,true,false,true),"large hull lift setup");
        bool crossed=false;
        for(int k=0;k<300 && ship.active();++k)
        {
            clock.begin(.05,5,false);
            while(ship.active())
            {
                const double dt=clock.takeFlight(0,0,r,false,(std::max)(LIFT_SPEED,fabs(ship.verticalSpeed())));
                if(!dt) break;
                Vector n;double a;unsigned int slices;
                Check(Integrate(ship,helm,float(dt),p,Vector(0,0,1),false,r,n,a,slices),"large hull interval");
                Check(slices<=64 && slices && !a && n.x==p.x && n.z==p.z &&
                    fabs(n.y-p.y)<=16 && fabs(n.y-target)<=fabs(p.y-target),"pure vertical sweep");
                if((n.y-3156.95)*(p.y-3156.95)<=0) crossed=true;
                p=Vector(float(n.x),float(n.y),float(n.z));ship.reconcile(p);
            }
        }
        Check(crossed && !ship.active() && p.y==target,"preset did not reach target");
    }
    Controller ship;DeckYaw::Controller helm;
    Vector p(109994,3156.95,95021.6),n;double a;unsigned int slices;
    Check(ship.setAltitude(p,3256,48,true,false,true),"turning lift");
    helm.steer(1);
    Check(Integrate(ship,helm,.05,p,Vector(0,0,1),false,1400,n,a,slices) &&
        a>0 && slices>10 && Distance(n,p)+1400*fabs(a)<=16,"turning lift still swept");
    std::puts("PASS 221 pure lift: 14 large-hull climbs and descents, 5x, heading and sweep guards");
}

static void TestBowSweep()
{
    using namespace DeckCruise;
    Clock clock;
    BowSweep& bow=clock.bow;
    bow.rolledBack(7,712,6,3962890752U,479);
    bow.rolledBack(7,712,6,3962890752U,479);
    bow.rolledBack(7,741,6,3962890752U,479);
    bow.rolledBack(7,742,6,77,479);
    bow.rolledBack(7,743,6,77,480);
    Check(bow.span(7)==14.5,"duplicate, sporadic, different member or face");
    bow.rolledBack(7,744,6,77,480);
    Check(bow.span(7)==2 && bow.span(8)==14.5,"local to voyage");
    clock.begin(.05,5,false);
    const double limit=clock.takeFlight(75,0,1400,true,12,0,7);
    Check(limit>0 && limit<=2./75 && clock.takeFlight(75,0,1400,true,12,2,7)<limit &&
          clock.takeFlight(75,0,1400,true,12,0,7)==limit,"reserve remainder, preserve tighter retry");
    bow.committed(7,744);
    for(unsigned int i=745;i<756;++i) bow.committed(7,i);
    Check(bow.span(7)==2,"no early expansion");
    bow.committed(7,756);
    Check(bow.span(7)==3,"probe larger span");
    bow.rolledBack(7,757,6,77,480);
    Check(bow.span(7)==1.5,"second contraction");
    for(unsigned int i=758;i<860;++i) bow.committed(7,i);
    Check(bow.span(7)==14.5,"normal sweep restored");
    bow.rolledBack(7,860,6,77,480);
    bow.rolledBack(7,861,6,77,480);
    clock.reset();
    Check(bow.span(7)==14.5,"stop clears limit");
    // Controlled model: a long sweep misses and its 2-unit retry succeeds.
    // Verify that recurring misses stop forcing a rollback on every shift.
    unsigned int misses=0;
    for(unsigned int shift=3289;shift<5389;++shift)
    {
        if(bow.span(8)>2) { ++misses;bow.rolledBack(8,shift,6,3962890752U,479); }
        bow.committed(8,shift);
    }
    Check(misses>0 && misses<210,"persistent ray misses");
    std::printf("PASS 221 bow sweep: %u synthetic misses / 2100 shifts, bounded recovery and reset\n",misses);
}

int main()
{
    try
    {
        TestLargeHullLift();
        TestBowSweep();
        TestRegionWait();
        {
            // 218, shift 144. Do not replay the full turn after a miss.
            DeckCruise::Clock a,b,c;
            a.begin(.05,5,false);b.begin(.05,5,false);c.begin(.05,5,false);
            const double full=a.takeFlight(75,.04,920,true,12);
            const double first=b.takeFlight(75,.04,920,true,12,1);
            const double last=c.takeFlight(75,.04,920,true,12,2);
            Check(last>0 && first<=full*.14 && last<=first*.251 &&
                  (75+.04*920+12)*last<.51,"turn retry did not shrink");
            Check(fabs(c.takeFlight(75,.04,920,true,12)-full)<1e-9 &&
                !c.limited(),"only retry step should shrink");
            c.begin(.05,5,true);
            Check(!c.takeFlight(75,.04,920,true,12,2),"retry while paused");
            std::puts("PASS 219 support retry: shorter sweep, retained clock and pause");
        }
        const int fps[]={20,30,60};const double tiers[]={20,40,75};
        for(int f=0;f<3;++f) for(int s=0;s<3;++s) for(int m=1;m<=5;m+=2)
        {
            TimedDeck(tiers[s],m,fps[f],false);
            TimedDeck(tiers[s],m,fps[f],true);
        }
        DeckCruise::Controller ship;Vector p(10,100,20),next=p;
        Check(ship.speed()==40 && ship.start(DeckDrive::MANUAL,p,Vector(0,0,1),Vector(),80,0),"new default or maximum rejected");
        Check(Tick(ship,next) && ship.actualSpeed()<0.54 && next.z>p.z,"cruise teleports to full speed instead of accelerating");
        for(int i=0;i<1000;++i) Tick(ship,next);
        Check(ship.actualSpeed()>79.9,"cruise fails to reach new cap");
        p=next;Check(!ship.tick(1,true,next) && Distance(p,next)==0,"paused motion");
        const Vector velocity=ship.velocity();
        Check(ship.start(DeckDrive::MANUAL,next,Vector(0,0,-1),Vector(),80,0),"reverse input rejected");
        Check(Distance(velocity,ship.velocity())<1e-10,"new command discards momentum");
        Tick(ship,next);Check(ship.velocity().z>0,"reversal instantaneously reverses velocity");
        for(int i=0;i<1600;++i) Tick(ship,next);
        Check(ship.velocity().z<-79.9,"held reverse never reaches reverse motion");
        ship.brake();p=next;Tick(ship,next);
        Check(ship.active() && Distance(p,next)>0 && ship.actualSpeed()<80,"brake instantly stops or keeps throttle");
        for(int i=0;i<1000 && ship.active();++i) Tick(ship,next);
        Check(!ship.active() && ship.actualSpeed()==0,"brake fails to stop");
        Check(ship.start(DeckDrive::DESTINATION,next,Vector(),next+Vector(600,900,600),80,0),"long waypoint rejected");
        const Vector goal=ship.goal();const double altitude=next.y;
        for(int i=0;i<6000 && ship.active();++i)
        { Tick(ship,next);Check(next.y==altitude,"waypoint changes altitude"); }
        Check(!ship.active() && Distance(next,goal)<1e-8,"fast waypoint overshoots or fails exact arrival");
        Check(ship.start(DeckDrive::MANUAL,next,Vector(0,1,0),Vector(),80,0),"lift rejected");
        for(int i=0;i<200;++i) Tick(ship,next);
        Check(ship.verticalSpeed()==12,"new vertical cap missing");
        ship.stop();Check(!ship.active() && ship.actualSpeed()==0,"emergency stop retains inertia");
        const DeckDrive::Mode mode=ship.mode();
        Check(!ship.start(DeckDrive::DESTINATION,next,Vector(),next+Vector(20001,0,0),80,0) && ship.mode()==mode,"bad route corrupts controller");
        Check(ship.start(DeckDrive::DESTINATION,next,Vector(),next+Vector(19000,900,0),80,0) && ship.goal().y==next.y,
            "far waypoint retains old1000-unit prototype limit or changes altitude");ship.stop();
        Vector plane;
        Check(DeckCruise::FlightPlanePoint(Vector(-30000,2200,12000),Vector(0.5,-0.5,0),1900,plane) && plane.x==-29700 && plane.y==1900,
            "unloaded-terrain fallback flight plane misplaces distant world ray");
        Check(!DeckCruise::FlightPlanePoint(Vector(0,10,0),Vector(1,0,0),0,plane) &&
            !DeckCruise::FlightPlanePoint(Vector(0,10,0),Vector(1,1,0),0,plane),"sky/parallel ray creates backward waypoint");
        Check(!ship.setSpeed(81) && !ship.setSpeed(0),"bad cruise speed accepted");
        DeckCruise::Clock clock;unsigned int steps=0;
        Check(DeckCruise::SimulationMultiplier(2)==2 && DeckCruise::SimulationMultiplier(5)==5 &&
            DeckCruise::SimulationMultiplier(0)==0 && DeckCruise::SimulationMultiplier(-1)<0,
            "live game multiplier is squared or invalid clock accepted");
        for(int frame=0;frame<300;++frame) { clock.begin(1.0/60,3,false);while(clock.take()) ++steps;Check(!clock.limited(),"normal 3x/60fps is throttled"); }
        Check(steps==450,"time scale applied twice or missed");
        clock.begin(20,3,false);steps=0;while(clock.take()) ++steps;
        Check(steps<=DeckCruise::MAX_SUBSTEPS && clock.limited() && clock.dropped()>59,"slow frame unbounded catch-up");
        clock.begin(0,3,false);Check(!clock.take(),"full-step time debt survives following frame");
        clock.begin(1,3,true);Check(!clock.take(),"pause consumes substeps");
        clock.begin(1.0/60,1,false);Check(!clock.take(),"pause retained fractional time");
        clock.reset();clock.begin(0.25,1,false);steps=0;while(clock.take(0.001)) ++steps;
        Check(steps==24 && clock.limited() && clock.dropped()>0.22,"transaction budget leaves catch-up debt");
        clock.begin(0,1,false);Check(!clock.take(0.001),"budget overflow retained stale time");
        clock.begin(0.1,1,false);clock.discard();Check(!clock.take() && clock.limited(),"CPU budget exhaustion retains catch-up debt");
        const double one=Voyage(1,60),three=Voyage(3,60),slow=Voyage(3,20),five=Voyage(5,30);
        // At 80 units/s with 16 units/s^2 acceleration: 10s -> 600,
        // 30s -> 2200. This also detects multiplier applied twice.
        Check(fabs(one-600)<3 && fabs(three-2200)<3 && fabs(slow-three)<3,"accelerated voyage loses simulation time or double-applies multiplier");
        Check(fabs(five-3800)<3,"5x/30fps native game speed cannot keep up within normal transaction budget");
        // Airship continuous pursuit-curve waypoint steering tests.
        {
            DeckCruise::Controller steer;DeckYaw::Controller turn;Vector pos(0,100,0);double theta=0;
            const Vector target90(250,100,0);
            Check(steer.start(DeckDrive::DESTINATION,pos,Vector(),target90,24,0),"90 deg waypoint start failed");
            bool turnedRight=false;double maxZ=0;
            for(int i=0;i<3000 && (steer.active() || turn.active());++i)
            {
                const double ang=DeckYaw::MaxRate(steer.horizontalSpeed());
                const double dt=DeckCruise::SafeStep(steer.actualSpeed(),ang,50);
                const Vector before=pos;const Vector fwd(std::sin(theta),0,std::cos(theta));
                double herr=0;steer.tickWithHeading(dt,false,fwd,true,pos,herr);
                const double trans=Distance(before,pos);
                const double dyaw=turn.tickToward(herr,dt,steer.horizontalSpeed(),50,trans);
                if(dyaw>0.0005) turnedRight=true;
                theta+=dyaw;if(pos.z>maxZ) maxZ=pos.z;
                Check(trans+50*fabs(dyaw)<=0.801,"waypoint turn exceeded outer hull budget");
            }
            Check(turnedRight && maxZ>15.0,"ship did not sweep a smooth curve toward right waypoint");
            Check(!steer.active() && Distance(pos,target90)<0.15,"90 deg waypoint steering failed to arrive");
            Check(theta>1.1 && theta<2.2,"ship bow did not curve into east/southeast arrival heading");
        }
        {
            // While already cruising forward, turning 90 deg right must keep moving in a continuous curve (never brake to zero).
            DeckCruise::Controller steer;DeckYaw::Controller turn;Vector pos(0,100,0);double theta=0;
            steer.start(DeckDrive::MANUAL,pos,Vector(0,0,1),Vector(),24,0);
            for(int i=0;i<150;++i) { Vector next=pos;steer.tick(1.0/30,false,next);pos=next; }
            const Vector target90(pos.x+250,100,pos.z);
            Check(steer.start(DeckDrive::DESTINATION,pos,Vector(),target90,24,0),"cruise 90 deg retarget failed");
            double minMidSpeed=1e9;
            for(int i=0;i<3000 && (steer.active() || turn.active());++i)
            {
                const double ang=DeckYaw::MaxRate(steer.horizontalSpeed());
                const double dt=DeckCruise::SafeStep(steer.actualSpeed(),ang,50);
                const Vector before=pos;const Vector fwd(std::sin(theta),0,std::cos(theta));
                double herr=0;steer.tickWithHeading(dt,false,fwd,true,pos,herr);
                const double trans=Distance(before,pos);
                const double dyaw=turn.tickToward(herr,dt,steer.horizontalSpeed(),50,trans);
                theta+=dyaw;
                if(i>20 && i<250 && Distance(pos,target90)>30.0)
                    minMidSpeed=(std::min)(minMidSpeed,steer.horizontalSpeed());
            }
            Check(minMidSpeed>8.0,"cruise 90 deg turn braked too hard instead of sweeping curve");
            Check(!steer.active() && Distance(pos,target90)<0.15,"cruise 90 deg turn failed to arrive");
        }
        {
            DeckCruise::Controller steer;DeckYaw::Controller turn;Vector pos(0,100,0);double theta=0;
            const Vector target180(0,100,-200);
            Check(steer.start(DeckDrive::DESTINATION,pos,Vector(),target180,24,0),"180 deg waypoint start failed");
            for(int i=0;i<4000 && (steer.active() || turn.active());++i)
            {
                const double ang=DeckYaw::MaxRate(steer.horizontalSpeed());
                const double dt=DeckCruise::SafeStep(steer.actualSpeed(),ang,50);
                const Vector before=pos;const Vector fwd(std::sin(theta),0,std::cos(theta));
                double herr=0;steer.tickWithHeading(dt,false,fwd,true,pos,herr);
                const double trans=Distance(before,pos);
                const double dyaw=turn.tickToward(herr,dt,steer.horizontalSpeed(),50,trans);
                theta+=dyaw;
                Check(pos.z<80.0,"180 deg turn overshot far forward instead of curving back");
            }
            Check(!steer.active() && Distance(pos,target180)<0.15,"180 deg waypoint steering failed to arrive");
        }
        {
            DeckCruise::Controller steer;DeckYaw::Controller turn;Vector pos(0,100,0);double theta=0;
            const Vector shortSide(6,100,0);
            Check(steer.start(DeckDrive::DESTINATION,pos,Vector(),shortSide,24,0),"short side waypoint start failed");
            for(int i=0;i<1500 && (steer.active() || turn.active());++i)
            {
                const double ang=DeckYaw::MaxRate(steer.horizontalSpeed());
                const double dt=DeckCruise::SafeStep(steer.actualSpeed(),ang,50);
                const Vector before=pos;const Vector fwd(std::sin(theta),0,std::cos(theta));
                double herr=0;steer.tickWithHeading(dt,false,fwd,true,pos,herr);
                const double trans=Distance(before,pos);
                const double dyaw=turn.tickToward(herr,dt,steer.horizontalSpeed(),50,trans);
                theta+=dyaw;
            }
            Check(!steer.active() && Distance(pos,shortSide)<0.15,"short side waypoint circled instead of arriving");
        }
        {
            // Megastructure coasting inertia: radius=625 brakes smoothly over 3.5..5.5s, whereas radius=50 stops ~1s.
            DeckCruise::Controller lightShip,heavyShip;Vector lp(0,100,0),hp(0,100,0);
            lightShip.start(DeckDrive::MANUAL,lp,Vector(0,0,1),Vector(),24,0);
            heavyShip.start(DeckDrive::MANUAL,hp,Vector(0,0,1),Vector(),24,0);
            for(int i=0;i<300;++i) { lightShip.tick(1.0/30,false,lp,50.0);heavyShip.tick(1.0/30,false,hp,625.0); }
            Check(lightShip.horizontalSpeed()>23.9 && heavyShip.horizontalSpeed()>23.9,"cruise never reached steady 24 before brake");
            lightShip.brake();heavyShip.brake();
            double lightTime=0,heavyTime=0;
            for(int i=0;i<600 && lightShip.active();++i) { lightShip.tick(1.0/30,false,lp,50.0);lightTime+=1.0/30; }
            for(int i=0;i<600 && heavyShip.active();++i) { heavyShip.tick(1.0/30,false,hp,625.0);heavyTime+=1.0/30; }
            Check(!lightShip.active() && lightTime<=1.25,"small craft braked too slowly");
            Check(!heavyShip.active() && heavyTime>=3.5 && heavyTime<=5.5,"megastructure braked too abruptly instead of smooth coasting");
            const Vector smallLook=VehicleCollision::BrakingMotion(Vector(0,0,24.0));
            const Vector heavyLook=VehicleCollision::BrakingMotion(Vector(0,0,24.0),DeckCruise::EffectiveBraking(625.0));
            Check(heavyLook.z>smallLook.z*3.0,"braking lookahead failed to scale for megastructure inertia");
        }
        {
            DeckCruise::Controller climbShip;DeckYaw::Controller climbTurn;
            const double rad=920.0;
            Vector pos(0,200,0);double heading=0;
            const Vector goal(1200,200,2000);
            Check(climbShip.start(DeckDrive::DESTINATION,pos,Vector(),goal,75.0,0),"climb stress start");
            Check(!climbShip.setAltitude(pos,600.0,DeckCruise::TERRAIN_CLIMB_SPEED,false,false,false),"non-terrain climb rejects 22 rate");
            Check(climbShip.setAltitude(pos,600.0,DeckCruise::TERRAIN_CLIMB_SPEED,false,false,true),"terrain climb accepts 22 rate");
            DeckCruise::Clock clk;
            for(int frame=0;frame<300 && (climbShip.active() || climbTurn.active());++frame)
            {
                clk.begin(1.0/30,5.0,false);
                while(climbShip.active() || climbTurn.active())
                {
                    const double dt=clk.takeFlight(climbShip.horizontalSpeed(),climbTurn.rate(),rad,true,DeckCruise::TERRAIN_CLIMB_SPEED);
                    if(dt<=0) break;
                    Vector next;double ang=0;unsigned int slices=0;
                    Check(DeckCruise::Integrate(climbShip,climbTurn,dt,pos,Vector(std::sin(heading),0,std::cos(heading)),true,rad,next,ang,slices),"climb stress integrate failed");
                    const double bound=Distance(pos,next)+rad*std::fabs(ang);
                    Check(bound<=16.0 && DeckRigid::Transform(pos,next,ang).bound(960.0)<=16.05,"rig envelope exceeded 16.05 during 5x turning climb");
                    pos=next;heading+=ang;climbShip.reconcile(pos);
                }
            }
            Check(pos.y>550.0,"terrain climb failed to gain altitude smoothly");
        }
        {
            DeckCruise::Clock budgetClk;
            budgetClk.begin(1.0/15,5.0,false); // remainder ~ 0.3333
            const double first=budgetClk.takeFlight(40.0,0.0,920.0,false); // consumes 0.09, ~0.2433 left
            Check(first>0.01 && budgetClk.dropped()==0,"first slice before budget clamp failed");
            budgetClk.clampRemainder(0.08);
            Check(budgetClk.limited() && budgetClk.dropped()>0.0,"clampRemainder failed to drop excess debt");
            const double clamped=budgetClk.takeFlight(40.0,0.0,920.0,false);
            Check(clamped>0.0 && clamped<=0.081,"clampRemainder discarded bounded remainder");
        }
        std::puts("PASS DeckCruise: speed80/lift12/climb22, inertia/braking/arrival, adaptive hull-safe yaw, waypoint airship steering, megastructure coasting, 1x/3x/5x at60/30/20fps, bounded stall/CPU/pause debt");return 0;
    }
    catch(const std::exception& e) { std::printf("FAIL DeckCruise: %s\n",e.what());return 1; }
}
