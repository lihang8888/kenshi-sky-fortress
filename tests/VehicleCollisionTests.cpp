// SPDX-License-Identifier: GPL-3.0-or-later
#include "VehicleCollision.h"
#include "DeckCruise.h"
#include <cstdio>
#include <stdexcept>
using namespace VehicleCollision;
static void Check(bool ok,const char* why) { if(!ok) throw std::runtime_error(why); }
static bool Contains(const Box& b,const Vector& p)
{ const Vector d=p-b.center;return fabs(d.x)<=b.half.x+1e-8 && fabs(d.y)<=b.half.y+1e-8 && fabs(d.z)<=b.half.z+1e-8; }
static bool Intersects(const Box& a,const Box& b)
{ return fabs(a.center.x-b.center.x)<=a.half.x+b.half.x && fabs(a.center.y-b.center.y)<=a.half.y+b.half.y && fabs(a.center.z-b.center.z)<=a.half.z+b.half.z; }
struct SelfShapes
{
    int* own;
    bool containsShape(const int* shape) const { return shape==own; }
};
static void SelfOnlyBroadPhase()
{
    int ours=1,other=2;
    SelfShapes owner={&ours};
    int* list[4]={&ours,&ours,&other,NULL};
    Check(ExclusivelySelf(list,2,4,owner),"self-only result");
    Check(!ExclusivelySelf(list,0,4,owner) && !ExclusivelySelf(list,3,4,owner),"empty or external result");
    list[2]=&ours;
    Check(!ExclusivelySelf(list,4,5,owner),"null shape");
    list[3]=&ours;
    Check(!ExclusivelySelf(list,4,4,owner) && !ExclusivelySelf(list,5,4,owner),"saturated self list");
    Hits exact;exact.add(true,false,0);
    BoundsPolicy gate;
    for(int i=0;i<4;++i) {
        Check(gate.attempt(5,8) && !gate.acceptSelf(),"required initial comparison");
        gate.compare(2,exact);
    }
    for(int j=0;j<31;++j) Check(gate.attempt(5,8) && gate.acceptSelf(),"eligible bounded reuse");
    Check(!gate.acceptSelf(),"periodic comparison required");
    gate.compare(2,exact);
    Check(gate.attempt(6,8) && !gate.acceptSelf(),"hull generation reset");
    for(int i=0;i<4;++i) gate.compare(1,exact);
    Check(gate.attempt(6,9) && !gate.acceptSelf(),"voyage reset");
    for(int i=0;i<4;++i) gate.fallback();
    for(int i=0;i<16;++i) Check(!gate.attempt(6,9),"mixed results backoff");
    Check(gate.attempt(6,9),"bounded retry");
    exact.add(false,false,0);gate.compare(2,exact);
    Check(!gate.attempt(7,10) && !gate.acceptSelf(),"mismatch latched disabled");
    for(int i=0;i<4;++i) {
        BoundsPolicy p;Hits h;
        if(i==0) h.complete(4,4);
        if(i==1) h.add(false,true,0);
        if(i==2) { h.add(true,false,0);h.add(true,false,0); }
        p.compare(1,h);Check(p.disabled,"incomplete, trigger, inconsistent count or empty audit");
    }
    Box q,expanded;q.half=Vector(500,120,600);q.center=Vector(-42300,702,-30200);q.yaw=1.25;
    Check(BoundsEnvelope(q,expanded) && expanded.yaw==q.yaw && expanded.half.x==500.125 &&
        expanded.half.z==600.125 && expanded.half.y==120.125,"preserve query orientation and pad");
    q.half.x=1999.99;Check(!BoundsEnvelope(q,expanded),"invalid padding falls back");
    q.half.x=1;q.center.x=100001;Check(!BoundsEnvelope(q,expanded),"coordinate budget");
    std::puts("PASS self-only bounds: mixed, saturation, lifecycle, audit, backoff and fail-closed guards");
}
int main()
{
    try
    {
        SelfOnlyBroadPhase();
        Box hull;hull.center=Vector(7,10,-3);hull.half=Vector(50,10,20);Box box=Protected(hull);
        for(int i=0;i<4096;++i)
        {
            Box a=box;a.center=Vector(-33621,463,-38794);a.half=Vector(600,130,750);a.yaw=i*.017;
            Box b=Swept(a,Vector(90*cos(i*.7),40*sin(i*.2),240*sin(i*.5)),0,0);
            a=Swept(a,Vector(.4,-.3,.2),1000,sin(i*.1)*.04);
            Box both;Check(UnionForForecast(a,b,both),"valid union rejected");
            for(int j=0;j<16;++j)
            {
                const Box& source=j<8?a:b;
                const double x=(j&1?1:-1)*source.half.x,z=(j&2?1:-1)*source.half.z;
                const double c=cos(source.yaw),s=sin(source.yaw);
                const Vector p=source.center+Vector(c*x+s*z,(j&4?1:-1)*source.half.y,-s*x+c*z);
                Check(InPartMargin(p,both,0),"combined query missed corner");
            }
            b.center.x+=8192;
            Check(!UnionForForecast(a,b,both),"oversized forecast union");
        }
        Check(Contains(box,Vector(7,24,-3)),"passenger headroom omitted");
        const double radius=80;Vector delta(-0.3,0.2,0.4);
        for(int sign=-1;sign<=1;sign+=2) for(int n=0;n<=200;++n)
        {
            const double angle=sign*0.02, t=n/200.0;Box envelope=Swept(box,delta,radius,angle);
            for(int corner=0;corner<8;++corner)
            {
                Vector p=hull.center+Vector((corner&1)?50:-50,(corner&2)?10:-10,(corner&4)?20:-20);
                const double x=p.x,z=p.z;p.x=cos(angle*t)*x+sin(angle*t)*z;p.z=-sin(angle*t)*x+cos(angle*t)*z;
                Check(Contains(envelope,p+delta*t),"rotating outer corner escapes continuous envelope");
            }
        }
        Hits hits;hits.add(true,false,0);hits.add(false,true,0.01);hits.add(false,false,0.8);hits.add(false,false,0.2);
        Check(!hits.clear() && hits.fraction==0.2 && hits.self==1 && hits.triggers==1,"self masks farther real obstacle or unsorted hits");
        Hits full;for(unsigned int i=0;i<HIT_LIMIT;++i) full.add(true,false,0);full.complete(HIT_LIMIT);
        Check(!full.clear() && full.incomplete,"full self-only buffer accepted without checking hidden obstacle");
        Hits empty;empty.complete(0);Check(empty.clear(),"empty complete volume rejected");
        Hits scaledOk;for(unsigned int i=0;i<3000;++i) scaledOk.add(true,false,0);scaledOk.complete(3000,4096);
        Check(scaledOk.clear() && !scaledOk.incomplete && scaledOk.self==3000,"dynamic hit capacity failed for >2048 self hits");
        Box yawed;yawed.center=Vector(10,20,30);yawed.half=Vector(3,4,5);yawed.yaw=0.7853981633974483;
        Vector wMin,wMax;WorldAABB(yawed,wMin,wMax);
        Check(fabs((wMax.y-wMin.y)-8.0)<1e-9,"WorldAABB changed Y extent");
        Check(fabs((wMax.x-wMin.x)-2.0*(3.0+5.0)*0.7071067811865475)<1e-6,"WorldAABB X extent mismatch");
        Check(AABBOverlap(Vector(0,0,0),Vector(2,2,2),Vector(2,2,2),Vector(4,4,4)),"touching AABB missed");
        Check(!AABBOverlap(Vector(0,0,0),Vector(2,2,2),Vector(2.1,0,0),Vector(4,2,2)),"disjoint AABB falsely overlapped");
        Hits scaledSat;for(unsigned int i=0;i<4096;++i) scaledSat.add(true,false,0);scaledSat.complete(4096,4096);
        Check(!scaledSat.clear() && scaledSat.incomplete,"dynamic hit capacity missed saturation");
        Box pillar;pillar.center=Vector(0,20,150);pillar.half=Vector(0.1,50,0.1);
        for(int multiplier=1;multiplier<=5;multiplier+=2)
        {
            DeckCruise::Controller ship;DeckCruise::Clock clock;Vector p;bool stopped=false;
            ship.start(DeckDrive::MANUAL,p,Vector(0,0,1),Vector(),80,0);
            for(int frame=0;frame<1200 && !stopped;++frame)
            {
                clock.begin(1.0/30,multiplier,false);
                for(;;)
                {
                    const double dt=DeckCruise::SafeStep(ship.actualSpeed(),0,80);if(!clock.take(dt)) break;
                    Box current;current.center=p+Vector(0,20,0);current.half=Vector(50,20,20);current=Protected(current);
                    // Analytical thin-pillar swept-box oracle for pure policy;
                    // actual triangle mesh sweep ABI is independently audited.
                    const Vector look=BrakingMotion(ship.velocity());
                    if(Intersects(Swept(current,look,80,0),pillar)) ship.brake();
                    Vector next=p;const DeckCruise::Controller before=ship;ship.tick(dt,false,next);
                    if(Intersects(Swept(current,next-p,80,0),pillar)) { ship=before;ship.stop();stopped=true;break; }
                    p=next;Check(!Intersects(current,pillar),"committed envelope penetrates thin pillar");
                    if(!ship.active()) { stopped=true;break; }
                }
            }
            Check(stopped && p.z<129.5 && p.z>100,"braking fails or cancels far too early at game multiplier");
        }
        const Vector lift=BrakingMotion(Vector(0,12,0));Check(lift.y>=9 && lift.x==0 && lift.z==0,"vertical stopping envelope too short");
        // Forecast cadence checks (1x, 5x floor, same-frame substep skip, wraparound)
        Check(!ForecastDue(true,1,0,1000,0,5.0),"braking never runs forecast");
        Check(ForecastDue(false,1,0,1000,0,5.0),"first uncached step runs forecast");
        Check(!ForecastDue(false,1,1,1040,1000,5.0),"same rendered frame substep skips duplicate forecast");
        Check(!ForecastDue(false,2,1,1025,1000,5.0),"5x respects 33ms floor before deadline");
        Check(ForecastDue(false,2,1,1033,1000,5.0),"5x runs forecast at 33ms deadline");
        Check(!ForecastDue(false,2,1,1100,1000,1.0),"1x respects 150ms interval");
        Check(ForecastDue(false,2,1,1150,1000,1.0),"1x runs forecast at 150ms");
        Check(!ForecastDue(false,5,4,100UL,0xFFFFFFF0UL,1.0),"DWORD wraparound before deadline skipped");
        Check(ForecastDue(false,5,4,140UL,0xFFFFFFF0UL,1.0),"DWORD wraparound at >=150ms respected");
        std::puts("PASS VehicleCollision: continuous translated/yawed hull and headroom containment, nearest-self filtering, hit exhaustion fail-closed, thin pillar braking at1x/3x/5x and vertical margin");return 0;
    }
    catch(const std::exception& e) { std::printf("FAIL VehicleCollision: %s\n",e.what());return 1; }
}
