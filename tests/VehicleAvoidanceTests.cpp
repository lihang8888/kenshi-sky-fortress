// SPDX-License-Identifier: GPL-3.0-or-later
#include "VehicleAvoidance.h"
#include <cstdio>
#include <stdexcept>
#include <vector>
using namespace VehicleAvoidance;
static void Check(bool yes,const char* why) { if(!yes) throw std::runtime_error(why); }
static VehicleCollision::Box Box(double x,double y,double z,double hx,double hy,double hz)
{ VehicleCollision::Box b;b.center=Vector(x,y,z);b.half=Vector(hx,hy,hz);return b; }
struct Oracle
{
    std::vector<VehicleCollision::Box> obstacles;unsigned int calls,limit;double fraction;bool failed;
    Oracle():calls(0),limit(256),fraction(1),failed(false) {}
    bool incomplete() const { return failed; }unsigned int tests() const { return calls; }
    double lastFraction() const { return fraction; }
    bool budget() { if(calls>=limit) { failed=true;return false; }++calls;return true; }
    bool bounds(unsigned int i,VehicleCollision::Box& b) { if(!budget()) return false;b=obstacles[i];return true; }
    bool terrain(unsigned int) { return false; }
    bool overlap(unsigned int i,const VehicleCollision::Box& box) { return sweep(i,box,Vector()); }
    bool sweep(unsigned int index,const VehicleCollision::Box& box,const Vector& motion)
    {
        if(!budget()) return true;
        const VehicleCollision::Box& obstacle=obstacles[index];const Vector d=box.center-obstacle.center,h=box.half+obstacle.half;
        const double start[3]={d.x,d.y,d.z},half[3]={h.x,h.y,h.z},delta[3]={motion.x,motion.y,motion.z};
        double enter=0,leave=1;
        for(int i=0;i<3;++i)
        {
            if(fabs(delta[i])<1e-12) { if(fabs(start[i])>half[i]) return false;continue; }
            double a=(-half[i]-start[i])/delta[i],b=(half[i]-start[i])/delta[i];if(a>b) std::swap(a,b);
            enter=(std::max)(enter,a);leave=(std::min)(leave,b);if(enter>leave) return false;
        }
        fraction=enter;return true;
    }
};
static Plan Predict(Oracle& q,const VehicleCollision::Box& hull,double speed=24)
{ return VehicleAvoidance::Predict(&hull,1,Lookahead(Vector(0,0,speed),speed),speed,static_cast<unsigned int>(q.obstacles.size()),q); }
int main()
{
    try
    {
        const VehicleCollision::Box hull=Box(0,100,0,5,5,10);
        Oracle reverse;reverse.obstacles.push_back(Box(0,100,-12,10,5,5));
        Check(Predict(reverse,hull).action==CLEAR,"existing contact cancelled retreat");
        reverse.obstacles.push_back(Box(0,100,22,8,6,3));
        Check(Predict(reverse,hull).action==STOP_LATE,"new wall ignored during retreat");
        Oracle deeper;deeper.obstacles.push_back(Box(0,100,12,10,5,5));
        Check(Predict(deeper,hull).action==STOP_LATE,"forecast allowed pushing through contact");
        Oracle low;low.obstacles.push_back(Box(0,100,160,10,10,1));Plan plan=Predict(low,hull);
        Check(plan.action==CLIMB && plan.rise>18 && plan.rise<19,"distant low obstacle does not produce feasible bounded climb");
        Oracle tall;tall.obstacles.push_back(Box(0,500,160,10,500,1));
        Check(Predict(tall,hull).action==STOP_HIGH,"tall pillar attempts a hopeless climb");
        Oracle late;late.obstacles.push_back(Box(0,100,25,10,10,1));
        Check(Predict(late,hull).action==STOP_LATE,"insufficient time still commands climb");
        Oracle roof;roof.obstacles=low.obstacles;roof.obstacles.push_back(Box(0,121,0,100,1,100));
        Check(Predict(roof,hull).action==STOP_ROOF,"overhead obstruction ignored");
        Oracle dense;dense.obstacles=low.obstacles;dense.limit=1;
        Check(Predict(dense,hull).action==STOP_UNKNOWN,"exhausted native query budget approves ascent");
        Oracle clear;Check(Predict(clear,hull).action==CLEAR,"empty route climbs");
        Oracle side;side.obstacles.push_back(Box(30,100,30,1,10,1));
        Check(Predict(side,hull).action==CLEAR,"nearby unrelated obstacle causes climb");
        const Vector capped=Lookahead(Vector(0,0,24),24,50);Oracle past;past.obstacles=low.obstacles;
        Check(VehicleAvoidance::Predict(&hull,1,capped,24,1,past).action==CLEAR,"obstacle beyond destination stops voyage");
        // Recorded 4631 save heading and slab world extents. Rotate by the
        // reported relative yaw, without rotating the inflated AABB again.
        const double heading=2*atan2(-0.84669595956802368,-0.53207707405090332);
        VehicleCollision::Box slab=Box(0,8,0,606.004,8.00012,568.625);
        Check(VehicleCollision::FitSkyDeck(slab,Vector(),heading),"4631 slab not recognized");
        const VehicleCollision::Box turned=VehicleCollision::RigidOBB(slab,Vector(),Vector(),-0.82434);
        Check(turned.half.x<401 && turned.half.z<481 && fabs(turned.yaw-heading+0.82434)<1e-5,"heading drift");
        VehicleCollision::Box broad=Box(0,8,0,400,8,480);
        VehicleCollision::IncludePart(broad,Box(400,90,0,22,15,25));
        Check(broad.center.y+broad.half.y>=105 && broad.center.x+broad.half.x>=422,"roof excluded from clearance");
        VehicleCollision::Box wide=Box(0,8,0,500,8,600);
        Check(VehicleCollision::FitSkyDeck(wide,Vector(),0) && wide.half.x>500 && wide.half.z>600,"expanded 500x600 deck");
        VehicleCollision::Box planA=Box(0,8,19,538,8,619);
        Check(VehicleCollision::FitSkyDeck(planA,Vector(),0) && planA.half.x>538 && planA.half.z>619 && fabs(planA.center.z-19)<1e-6,"Plan A unrotated 538x619 deck");
        const double yawA=0.63;
        const double cA=fabs(cos(yawA)),sA=fabs(sin(yawA));
        VehicleCollision::Box planARot=Box(19.0*sin(yawA),8,19.0*cos(yawA),538.0*cA+619.0*sA,8,538.0*sA+619.0*cA);
        Check(VehicleCollision::FitSkyDeck(planARot,Vector(),yawA) && fabs(planARot.half.x-538.08)<1e-6 && fabs(planARot.half.z-619.08)<1e-6 && fabs(planARot.yaw-yawA)<1e-9,"Plan A rotated 538x619 deck");
        for(int deg=0;deg<360;++deg)
        {
            const double yaw=deg*3.141592653589793/180.0,c=cos(yaw),s=sin(yaw);
            VehicleCollision::Box host=Box(-38454,673,-31825,538,8,619);
            host.yaw=yaw;
            for(int side=-1;side<=1;side+=2) for(int end=-1;end<=1;end+=2)
            {
                const double x=side*240.0,z=end>0?668.0:-837.0,hz=end>0?30:27;
                VehicleCollision::Box gun=Box(0,0,0,38*fabs(c)+hz*fabs(s),2.5,38*fabs(s)+hz*fabs(c));
                gun.center=host.center+Vector(c*x+s*z,-50.5,-s*x+c*z);
                Check(VehicleCollision::FitSkyGunDeck(gun,host.center,yaw) && gun.half.z<hz+.1 &&
                    gun.half.x<38.1 && gun.yaw==yaw,"gun deck rotated collision bounds");
                if(end>0)
                {
                    VehicleCollision::Box stair=Box(0,0,0,40*fabs(c)+51*fabs(s),37,40*fabs(s)+51*fabs(c));
                    stair.center=host.center+Vector(c*x+s*587,-21,-s*x+c*587);
                    Check(VehicleCollision::FitBowStair(stair,host.center,yaw) && stair.half.x<40.1 &&
                        stair.half.z<51.1 && stair.yaw==yaw,"stair stays inside bow footprint");
                    stair.center.y+=1;
                    Check(!VehicleCollision::FitBowStair(stair,host.center,yaw),"foreign stair bounds");
                }
                const double step=(43.77-hz)*end;
                const Vector feet=gun.center+Vector(step*s,2.5,step*c);
                Check(VehicleCollision::InGunDeckMargin(feet,host,-8.0),"gunner loses floor margin");
                gun.center.y+=1.0;
                Check(!VehicleCollision::FitSkyGunDeck(gun,host.center,yaw),"foreign gun deck bounds");
            }
        }
        double stepY=0;
        Check(VehicleCollision::BowStairY(-240,536,stepY) && stepY==16 &&
            VehicleCollision::BowStairY(240,581,stepY) && stepY==-16 &&
            VehicleCollision::BowStairY(240,632,stepY) && stepY==-48 &&
            !VehicleCollision::BowStairY(281,602,stepY),"recessed bow stair rise and landing");
        Check(!VehicleCollision::OnGunDeck(-205,680) && !VehicleCollision::OnGunDeck(205,680) &&
            VehicleCollision::OnGunDeck(275,680),"inner cutback for crossing shots");
        Check(!VehicleCollision::OnGunDeck(0,-850) && !VehicleCollision::OnGunDeck(240,-863) &&
            VehicleCollision::OnGunDeck(255,-863),"aft spacing and notch");
        Check(!VehicleCollision::OnGunDeck(240,693.5) && VehicleCollision::OnGunDeck(240,693.5,0,true) &&
            VehicleCollision::OnGunDeck(-240,-865.5,0,true),"floating socket vs support");
        for(int side=-1;side<=1;side+=2) for(int d=-1;d<=1;d+=2)
        {
            const double root=d>0?644:-810;
            Check(VehicleCollision::OnGunDeck(side*266,root+d*55.5,0,true) &&
                  !VehicleCollision::OnGunDeck(side*266,root+d*53) &&
                  VehicleCollision::OnGunDeck(side*253,root+d*(d>0?49:54)) &&
                  VehicleCollision::OnGunDeck(side*266.26,root+d*43.77,-8),
                  "outer station notch, ridge and gunner clearance");
        }
        VehicleCollision::Box planABadShift=Box(0,8,0,538,8,619);
        Check(!VehicleCollision::FitSkyDeck(planABadShift,Vector(),0),"Plan A with wrong center must be rejected");
        slab.half.x+=3;
        Check(!VehicleCollision::FitSkyDeck(slab,Vector(),0),"foreign geometry changed");
        const double lift=LocalRise(hull,Vector(0,0,50),0,12,0,late);
        Check(lift==24 && LocalRise(hull,Vector(0,0,180),0,12,0,tall)==0,"height probes");
        Check(!VehicleCollision::Refine(&hull,1,hull.center,Vector(0,lift,0),0,2,false,roof).clear(),"ceiling missed");
        Check(!LocalRise(hull,Vector(0,0,180),0,12,0,dense),"incomplete probe");
        for(int turn=0;turn<2;++turn)
        {
            DeckCruise::Controller route;DeckYaw::Controller yaw;
            Vector p(0,100,0);const Vector goal(0,100,400);
            Check(route.start(DeckDrive::DESTINATION,p,Vector(),goal,75,0) && route.escape(p,lift,80),"begin escape");
            DeckCruise::Controller cancelled=route;cancelled.brake();
            Check(!cancelled.evading() && !cancelled.holdClearance() && !cancelled.escape(p,lift,80),"brake must cancel");
            cancelled=route;cancelled.manualVelocity(p,Vector(0,0,10));
            Check(!cancelled.evading() && !cancelled.altitudeActive(),"takeover must cancel");
            DeckCruise::Controller retries=route;Vector held=p;
            retries.liftOnly(2,held);
            Check(retries.escape(held,480,80),"second recovery");
            for(int i=0;i<700 && retries.evading();++i) retries.liftOnly(0.05,held);
            Check(retries.escape(held,450,80),"third recovery up to cumulative cap");
            for(int i=0;i<700 && retries.evading();++i) retries.liftOnly(0.05,held);
            Check(!retries.escape(held,96,80),"unbounded retry");
            bool resumed=false;
            for(int i=0;i<800 && route.active();++i)
            {
                const bool lifting=route.evading();Vector to;double angle;unsigned int slices;
                Check(DeckCruise::Integrate(route,yaw,0.05,p,Vector(0,0,1),turn!=0,870.92,to,angle,slices),"escape integration");
                if(lifting) Check(to.z==p.z && to.x==p.x && !angle && to.y>p.y && route.holdClearance(),"turn or drift during lift");
                if(!lifting && to.z>1) resumed=true;
                Check(to.y<=124.001 && (to.z<=0 || to.y>=123.999),"moved before clear");
                if(to.z>100) Check(!route.holdClearance(),"descent permanently disabled");
                p=to;
            }
            Check(resumed && !route.active() && fabs(p.z-400)<0.1,"lost original waypoint");
        }
        std::puts("PASS 4631 hull, raised corridor, ceiling, incomplete query, brake, takeover and waypoint resumption");
        // Dynamic integration uses the same prediction/controller/uncached
        // exact box guard at1x/3x/5x. Altitude stays high after passing.
        for(int scale=1;scale<=5;scale+=2)
        {
            DeckCruise::Controller ship;DeckCruise::Clock clock;Vector p(0,100,0);
            ship.start(DeckDrive::DESTINATION,p,Vector(),Vector(0,100,400),24,0);
            double scanned=0;bool climbed=false;double target=0;
            for(int frame=0;frame<5000 && ship.active();++frame)
            {
                clock.begin(1.0/30,scale,false);
                for(;;)
                {
                    const double dt=DeckCruise::SafeStep(ship.actualSpeed(),0,50);if(!clock.take(dt)) break;
                    scanned+=dt;
                    const VehicleCollision::Box current=Box(p.x,p.y,p.z,5,5,10);
                    if(scanned>=0.1 && ship.horizontalSpeed()>0.01)
                    {
                        scanned=0;Oracle query;query.obstacles=low.obstacles;
                        const Plan next=VehicleAvoidance::Predict(&current,1,Lookahead(ship.velocity(),24,ship.goal().z-p.z),24,1,query);
                        Check(next.action==CLEAR || next.action==CLIMB,"feasible ongoing climb unexpectedly stops");
                        if(next.action==CLIMB && !climbed) { target=p.y+next.rise;ship.setAltitude(p,target,12,false);climbed=true; }
                    }
                    const Vector before=p;ship.tick(dt,false,p);Oracle hard;hard.obstacles=low.obstacles;
                    Check(!hard.sweep(0,VehicleCollision::Protected(current),p-before),"live simulated ship intersects obstacle during climb");
                    Check(p.y>=before.y && DeckCruise::Length(p-before)<=0.701,"climb descends or violates native displacement budget");
                }
            }
            Check(climbed && !ship.active() && fabs(p.z-400)<0.03 && fabs(p.y-target)<1e-8,"passed obstacle loses waypoint or automatically descends");
        }
        Check(ComputeVerticalEscapeRise(1400.0,1200.0,-132.0,160.0,120.0,480.0)==160.0,"flat terrain should keep minRise");
        Check(fabs(ComputeVerticalEscapeRise(1400.0,1450.0,-132.0,160.0,120.0,480.0)-302.0)<1e-6,"ridge clearing rise mismatch");
        Check(ComputeVerticalEscapeRise(1000.0,1800.0,-132.0,160.0,120.0,480.0)==480.0,"vertical escape clamp");
        Check(ComputeVerticalEscapeRise(std::numeric_limits<double>::quiet_NaN(),1200.0,-132.0,160.0,120.0,480.0)==0.0,"non-finite rootY safety");
        std::puts("PASS VehicleAvoidance: feasible low climb, tall/late/roof/unknown stop, destination cap and1x/3x/5x collision-free integration without descent");return 0;
    }
    catch(const std::exception& e) { std::printf("FAIL VehicleAvoidance: %s\n",e.what());return 1; }
}
