// SPDX-License-Identifier: GPL-3.0-or-later
#include "VehicleAltitude.h"
#include "DeckCruise.h"
#include <cstdio>
#include <fstream>
#include <sstream>
#include <stdexcept>
using namespace VehicleAltitude;
static void Check(bool ok,const char* why) { if(!ok) throw std::runtime_error(why); }
struct SiteGround
{
    int kind;
    SiteGround(int n):kind(n) {}
    bool operator()(const Vector& p,double& h,bool& wet) const
    {
        h=kind==2 && p.x>10?12:(kind==5?0.22*p.x+0.15*p.z:0);
        if(kind==3 && p.z<-650 && p.z>-720) h=120;
        if(kind==6 && p.x>950) h=240;
        if(kind==7 && p.z>670 && p.z<700) h=175;
        wet=kind==1 || (kind==8 && p.x>0 && p.z>0) || (kind==9 && p.x>0);
        return kind!=4;
    }
};
int main()
{
    try
    {
        const Vector berth(0,SkyMoorRoot(0.25),0);
        Check(SkyCanDescend(200,0.25) && !SkyCanDescend(berth.y,0.25) && berth.y>84.563,"sky landing cycle");
        const RampSite site=SurveyStern(berth,0,SiteGround(0));
        Check(site.run==288 && site.lip.z==-600 && site.foot.z==-888 && site.foot.y==0,"flat stern site");
        Check(fabs(SurveyStern(berth,1.57079632679,SiteGround(0)).foot.x+888)<0.01,"rotated stern site");
        Check(SurveyStern(berth,0,SiteGround(2)).run>0,"offset ramp missed");
        Check(OutsideMinimum(berth,0,SiteGround(0),103)==133,"round cell clearance");
        Check(OutsideMinimum(berth,0,SiteGround(6),103)==133,"outboard peak should not block");
        Check(OutsideMinimum(berth,1.57079632679,SiteGround(7),103)==135,"side peak cap");
        Check(OutsideMinimum(berth,0,SiteGround(4),103)==103,"unloaded side samples");
        DeckCruise::Controller landing;Vector from(0,661.758,0);
        Check(landing.setAltitude(from,372.152,30,true,true),"fast landing");
        int steps=0;
        while(landing.active() && steps<500) { landing.tick(1.0/30,false,from);++steps; }
        Check(steps<360 && fabs(from.y-372.152)<.001,"fast landing time or target");
        Check(!landing.setAltitude(from,480,30,true,true) && !landing.setAltitude(from,360,30,true),"ordinary lift cap");
        int tries=0;
        const RampSite alternate=SurveySternWhere(berth,0,SiteGround(0),54,
            [&](const RampSite&)->bool { return ++tries==2; });
        Check(tries==2 && alternate.run>0 && alternate.lip.x!=0,"retry alternate gangway after blocked nav endpoint");
        const RampSite r=SurveyStern(berth,0,SiteGround(0),54);
        const Vector rampDeck(0,r.lip.y,-566);
        Check(r.lip.z==-654 && RampPoint(rampDeck,r.lip,r.foot,44).z==-610 &&
            RampPoint(rampDeck,r.lip,r.foot,2000).z==r.foot.z,"hinge and landing pad");
        const Gear slope=FitGear(Vector(0,285.25,0),0,SiteGround(5));
        Check(slope.supported() && slope.count==8 && slope.length[0]-slope.length[7]>300,"uneven foot contact");
        Check(!FitGear(berth,0,SiteGround(1)).supported() && !FitGear(berth,0,SiteGround(4)).supported(),"water or missing support");
        const Gear shore=FitGear(berth,0,SiteGround(8));
        Check(shore.count==6 && shore.wet==2 && shore.supported(),"bank with one missing corner");
        Check(!FitGear(berth,0,SiteGround(9)).supported(),"one-sided contacts");
        Check(FitGear(Vector(0,820,0),0,SiteGround(0)).supported(),"long stroke");
        Check(FitGear(Vector(0,1100,0),0,SiteGround(0)).overReach==8 && FitGear(Vector(0,82,0),0,SiteGround(0)).shortStroke==8,"leg limits");
        for(int n=1;n<=4;++n) if(n!=2) Check(!SurveyStern(berth,0,SiteGround(n)).run,"water, crossfall, ridge or unavailable");
        std::puts("PASS SkyFortress mooring and stern site assessment");
        std::vector<VehicleCollision::Box> parts(2);parts[0].center=Vector(-10,0,0);parts[0].half=Vector(2,100,2);
        parts[1].center=Vector(10,20,0);parts[1].half=Vector(2,120,2);
        Survey flat;flat.begin(parts,Vector());while(flat.pending()) flat.add(true,0,false);
        Check(flat.complete() && flat.landable() && flat.requiredRoot==100,"piecewise terrain does not account for long embedded legs");
        Check(flat.clearance(130)==30,"takeoff altitude is not based on lowest support");
        Survey bad;bad.begin(parts,Vector());bad.add(false,0,false);Check(!bad.valid && !bad.complete(),"missing ground accepted");
        Survey water;water.begin(parts,Vector());while(water.pending()) water.add(true,0,true);
        Check(water.complete() && !water.landable(),"water accepted as land parking");
        Survey rough;rough.begin(parts,Vector());while(rough.pending()) rough.add(true,rough.checked==0?100:0,false);
        Check(!rough.landable() && rough.requiredRoot==200,"uneven ground or peak missed");
        double root=0;Check(RootForDeckHeight(400,100,800,root) && root==500,"deck AGL converted to root incorrectly");
        Check(!RootForDeckHeight(400,100,-1,root),"negative user AGL accepted");
        {
            double clampedOut=0;bool clamped=false;
            Check(ClampDescentTarget(1200,1150,1100,clampedOut,clamped) && !clamped && clampedOut==1150,"clear descent should not clamp");
            Check(ClampDescentTarget(1180,1036,1120,clampedOut,clamped) && clamped && clampedOut==1120,"high ship above slope minimum should descend to minimumRoot");
            Check(!ClampDescentTarget(1121,1036,1120,clampedOut,clamped),"ship already at minimum should reject lower descent");
        }
        double hullTakeoff=0;
        Check(TakeoffRootWithHullBottom(1784.49,1725.6,-65.8,1695.6,hullTakeoff) && hullTakeoff>=1695.6+65.8+HULL_TAKEOFF_GAP-1e-6,
            "deep hull/stair takeoff does not lift lowest bottom cleanly above ground");
        double flatTakeoff=0;
        Check(TakeoffRootWithHullBottom(100,100,0.0,100.0,flatTakeoff) && fabs(flatTakeoff-130.0)<1e-9,
            "flat bottom takeoff should preserve TAKEOFF_GAP");
        for(int multiplier=1;multiplier<=5;multiplier+=2)
        {
            DeckCruise::Controller ship;DeckCruise::Clock clock;Vector p;
            Check(ship.setAltitude(p,130,12,true),"takeoff goal rejected");
            for(int frame=0;frame<6000 && ship.active();++frame)
            {
                clock.begin(1.0/30,multiplier,false);
                for(;;)
                {
                    double dt=DeckCruise::SafeStep(ship.actualSpeed(),0,100);if(!clock.take(dt)) break;
                    ship.tick(dt,false,p);Check(p.y<130.05 && p.x==0 && p.z==0,"altitude goal overshoots or translates ship");
                }
            }
            Check(!ship.active() && fabs(p.y-130)<0.05,"takeoff never reaches hover");
            Check(ship.setAltitude(p,101.5,3,true),"landing goal rejected");
            for(int i=0;i<3000 && ship.active();++i) { ship.tick(1.0/30,false,p);Check(p.y>=101.45,"landing penetrates planned support height"); }
            Check(!ship.active() && fabs(p.y-101.5)<0.05,"landing never reaches safe parking height");
        }
        DeckCruise::Controller moving;Vector p;
        moving.start(DeckDrive::DESTINATION,p,Vector(),Vector(100,0,0),24,0);moving.setAltitude(p,30,12,false);
        for(int i=0;i<6000 && moving.active();++i) moving.tick(1.0/30,false,p);
        Check(!moving.active() && fabs(p.x-100)<0.05 && fabs(p.y-30)<0.05,"height channel breaks waypoint arrival");
        moving.setAltitude(p,100,12,true);moving.tick(1.0/30,false,p);moving.brake();
        for(int i=0;i<100 && moving.active();++i) moving.tick(1.0/30,false,p);
        Check(!moving.active() && !moving.altitudeActive(),"brake does not cancel automatic height");
        // Lift is constant from the very first step, independent of forward
        // acceleration. The final short step is exact, and brake is immediate.
        for(int speed=0;speed<=80;speed+=10)
        {
            DeckCruise::Controller lift;Vector point;
            if(speed) { lift.start(DeckDrive::MANUAL,point,Vector(0,0,1),Vector(),speed,0);for(int i=0;i<300;++i) lift.tick(1.0/30,false,point); }
            lift.setAltitude(point,point.y+13.7,12,speed==0);
            const Vector initial=point;
            double time=0;
            for(int i=0;i<1000 && lift.altitudeActive();++i)
            {
                const double dt=DeckCruise::SafeStep(lift.actualSpeed(),0,100);const Vector before=point;time+=dt;
                lift.tick(dt,false,point);
                Check(DeckCruise::Length(point-before)<=0.701,"instantaneous fixed lift breaks hull-safe substep");
                Check(fabs(point.y-initial.y-(std::min)(13.7,12*time))<1e-8,"lift speed ramps or target overshoots");
            }
            Check(fabs(point.y-initial.y-13.7)<1e-8,"fixed-rate target does not finish exactly");
            lift.setAltitude(point,point.y-100,12,false);lift.tick(1.0/30,false,point);lift.brake();
            const double height=point.y;lift.tick(1.0/30,false,point);
            Check(point.y==height && !lift.altitudeActive(),"brake leaves vertical drift");
        }
        // Catenary mooring cable solver & drape curve checks
        const Vector catStart(0, 50, 0), catEnd(100, 10, 0);
        const Vector catMid=CatenaryPoint(catStart, catEnd, 12.0, 0.5);
        Check((CatenaryPoint(catStart, catEnd, 12.0, 0.0)-catStart).dot(CatenaryPoint(catStart, catEnd, 12.0, 0.0)-catStart)<1e-9, "catenary t=0");
        Check((CatenaryPoint(catStart, catEnd, 12.0, 1.0)-catEnd).dot(CatenaryPoint(catStart, catEnd, 12.0, 1.0)-catEnd)<1e-9, "catenary t=1");
        Check(fabs(catMid.x-50.0)<1e-9 && fabs(catMid.y-(30.0-12.0))<1e-9, "catenary midpoint sag");
        const MooringPlan flatMoor=PlanMooring(berth, 0.0, SiteGround(0));
        Check(flatMoor.valid && flatMoor.anchoredCount==4 && flatMoor.cables[0].anchored && fabs(flatMoor.cables[0].worldGroundY)<1e-6, "flat 4/4 catenary cables + worldGroundY");
        Check(ClampMoorDeckAGL(50.0)==MOOR_MIN_DECK_AGL && ClampMoorDeckAGL(380.0)==380.0 && ClampMoorDeckAGL(900.0)==MOOR_MAX_DECK_AGL, "mooring deck AGL bounds");
        Check(NextMoorDeckAGL(260.0)==380.0 && NextMoorDeckAGL(380.0)==550.0 && NextMoorDeckAGL(550.0)==260.0, "mooring preset cycle");
        Check(TierOfMoorDeckAGL(260.0)==MOOR_TIER_LOW && TierOfMoorDeckAGL(319.9)==MOOR_TIER_LOW && TierOfMoorDeckAGL(320.0)==MOOR_TIER_MID && TierOfMoorDeckAGL(464.9)==MOOR_TIER_MID && TierOfMoorDeckAGL(465.0)==MOOR_TIER_HIGH, "mooring tier boundaries");
        Check(fabs(ToMeters(380.0)-38.0)<1e-9 && fabs(FromMeters(65.0)-650.0)<1e-9 && SKY_BELLY_OFFSET<-130.0, "metric conversion and belly offset");
        // Fast vertical climb/descent (4.8 m/s) for both stationary and concurrent in-flight waypoint cruise
        {
            DeckCruise::Controller fastStat;Vector fp(0,100,0);
            Check(fastStat.setAltitude(fp,340.0,DeckCruise::FAST_ALTITUDE_SPEED,true,false,true),"stationary fast climb accepted");
            int fsteps=0;
            while(fastStat.active() && fsteps<250) { fastStat.tick(1.0/30,false,fp);++fsteps; }
            Check(!fastStat.active() && fabs(fp.y-340.0)<0.05 && fsteps<210,"stationary fast climb 24m completed quickly (<7s)");
            Check(fastStat.setAltitude(fp,200.0,DeckCruise::FAST_ALTITUDE_SPEED,true,false,true),"stationary fast descent accepted");
            int dsteps=0;
            while(fastStat.active() && dsteps<200) { fastStat.tick(1.0/30,false,fp);++dsteps; }
            Check(!fastStat.active() && fabs(fp.y-200.0)<0.05 && dsteps<150,"stationary fast descent 14m completed quickly (<5s)");
        }
        {
            DeckCruise::Controller cruiseAlt;Vector cp(0,100,0);
            Check(cruiseAlt.start(DeckDrive::DESTINATION,cp,Vector(),Vector(600,100,0),40,0),"cruise started");
            for(int i=0;i<60;++i) cruiseAlt.tick(1.0/30,false,cp);
            const double beforeX=cp.x;
            Check(beforeX>5.0 && cruiseAlt.setAltitude(cp,340.0,DeckCruise::FAST_ALTITUDE_SPEED,false,false,true),"in-flight concurrent climb accepted");
            for(int i=0;i<40;++i) cruiseAlt.tick(1.0/30,false,cp);
            Check(cp.x>beforeX+15.0 && cp.y>140.0,"in-flight climb preserves forward motion while climbing quickly");
            Check(cruiseAlt.setAltitude(cp,220.0,DeckCruise::FAST_ALTITUDE_SPEED,false,false,true),"in-flight concurrent descent accepted");
            for(int i=0;i<800 && cruiseAlt.active();++i) cruiseAlt.tick(1.0/30,false,cp);
            Check(!cruiseAlt.active() && fabs(cp.x-600.0)<0.1 && fabs(cp.y-220.0)<0.1,"in-flight altitude finishes at waypoint and target Y");
        }
        const MooringPlan shoreMoor=PlanMooring(berth, 0.0, SiteGround(8));
        Check(shoreMoor.valid && shoreMoor.anchoredCount==3, "bank mooring 3/4 dry cables");
        const MooringPlan waterMoor=PlanMooring(berth, 0.0, SiteGround(1));
        Check(waterMoor.valid && waterMoor.anchoredCount==0, "water mooring still valid with 0 anchors");
        {
            std::string altSrc, intSrc;
            {
                std::ifstream f("src/VehicleAltitudeRuntime.inc", std::ios::binary);
                Check(f.good(), "read src/VehicleAltitudeRuntime.inc");
                std::ostringstream ss; ss << f.rdbuf(); altSrc = ss.str();
            }
            {
                std::ifstream f("src/VehicleInteractionRuntime.inc", std::ios::binary);
                Check(f.good(), "read src/VehicleInteractionRuntime.inc");
                std::ostringstream ss; ss << f.rdbuf(); intSrc = ss.str();
            }
            Check(altSrc.find("queuesAreClearMT()") != std::string::npos,
                "ALT_MOVING guards transient physics queue refreshes");
            Check(altSrc.find("g_startDeckBusyRetry") != std::string::npos,
                "landing/altitude retries transient busy lock without cancelling");
            Check(altSrc.find("curDeckAGL<=VehicleAltitude::MOOR_MAX_DECK_AGL+2.0") == std::string::npos,
                "ALT_SAMPLING must not immediate-moor mid-air before reaching targetRoot");
            Check(intSrc.find("!GroundLocked() && !StationLocked()") != std::string::npos,
                "PlayerUpdateHook releases right-clicks when moored or grounded");
        }
        std::puts("PASS VehicleAltitude: support footprint/terrain/water/relief gates, catenary mooring cables, deck AGL conversion, rise/park goals at1x/3x/5x, arrival with waypoints and brake cancellation");return 0;
    }
    catch(const std::exception& e) { std::printf("FAIL VehicleAltitude: %s\n",e.what());return 1; }
}
