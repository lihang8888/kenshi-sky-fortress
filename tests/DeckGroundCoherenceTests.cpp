// SPDX-License-Identifier: GPL-3.0-or-later
#include "DeckGroundCoherence.h"
#include <cstdio>
#include <algorithm>
#include <stdexcept>
using namespace DeckGroundCoherence;
static void Check(bool value,const char* message) { if(!value) throw std::runtime_error(message); }
// Reconstruct the two bow edges from 197's six detachment coordinates.
// This is a synthetic primary navmesh inset, not a live Havok capture.
struct EdgeFixture
{
    double x0,x1,z0,z1,y,c,s;
    bool missing,blocked;
    int hole;
    double navInset;
    EdgeFixture(bool gun,double heading,double height)
      :x0(gun?-278:-490),x1(gun?-202:490),z0(gun?638:596),z1(gun?690:638),
       y(height),c(cos(heading)),s(sin(heading)),missing(false),blocked(false),hole(-1),navInset(4) {}
    Vector world(double x,double h,double z) const { return Vector(c*x+s*z,h,-s*x+c*z); }
    bool project(const Vector& p,double r,Vector& out,unsigned int& key)
    {
        const double x=c*p.x-s*p.z,z=s*p.x+c*p.z;
        const double ax=(std::max)(x0+navInset,(std::min)(x1-navInset,x)),az=(std::max)(z0+navInset,(std::min)(z1-navInset,z));
        out=world(ax,y,az);key=7;
        return !missing && fabs(x-ax)<=r && fabs(z-az)<=r;
    }
    bool supported(const Vector& p,int i)
    {
        const double x=c*p.x-s*p.z,z=s*p.x+c*p.z;
        return !blocked && i!=hole && x>=x0 && x<=x1 && z>=z0 && z<=z1 && fabs(p.y-y)<0.1;
    }
};
static void TestEdges()
{
    const double samples[][4]={{-245.75,694.85,1107.94,1447.94},{-229.81,699.67,1104.90,1447.94},
        {-240.24,694.98,1106.42,1447.94},{-280.01,711.54,1122.06,1447.94},
        {47.67,643.40,1009.35,1448.23},{30.17,648.09,1015.24,1448.23}};
    for(int i=0;i<6;++i) for(int degree=0;degree<360;++degree)
    {
        const double* row=samples[i];
        EdgeFixture surface(i<4,degree*3.141592653589793/180,1448.0);
        const Vector p=surface.world(row[0],row[2],row[1]),h=surface.world(row[0],row[3],row[1]);
        Vector dest;unsigned int key=~0U;
        Check(EdgeDrop(p,h,true) && !EdgeDrop(p,h,false),"sealed ship only");
        Check(!EdgeDrop(p,p,true) && !EdgeDrop(h,h+Vector(0,6,0),true) &&
            !EdgeDrop(p,h+Vector(2,0,0),true),"ordinary step, both fallen or horizontal disagreement");
        Check(EdgeLanding(surface,h,4,dest,key) && key==7 && surface.supported(dest,0),"missing verified edge recovery");
        Check(!EdgeDrop(dest,dest,true),"repaired feet retriggered");
        surface.hole=3;
        Check(!EdgeLanding(surface,h,4,dest,key),"unsupported footprint");
        surface.hole=-1;surface.missing=true;
        Check(!EdgeLanding(surface,h,4,dest,key),"missing primary component");
        surface.missing=false;surface.blocked=true;
        Check(!EdgeLanding(surface,h,4,dest,key),"foreign or aborted physical floor");
        surface.blocked=false;surface.y-=10;
        Check(!EdgeLanding(surface,h,4,dest,key),"different floor accepted");
    }
    EdgeFixture aft(false,0,-48);aft.z0=-864;aft.z1=-810;
    unsigned int key=~0U;Vector point;
    Check(EdgeLanding(aft,Vector(240,-48,-871),4,point,key),"lower gallery recovery");
    Check(!EdgeLanding(aft,Vector(240,-48,-901),4,point,key),"unbounded rescue");
    Check(!EdgeLanding(aft,Vector(240,-48,-840),4,point,key),"ordinary ground correction displaced feet");
    std::puts("PASS deck edges: six 197 observations x 360 headings on simulated floors, lower gallery, rejection checks");
}
// 200: local coordinates reconstructed from both guns and the saved yaw.
// Here the primary face ends at the lip, without the inset of the 197 fixture.
static void TestFlushEdges()
{
    const double rows[][3]={{237.223,690.078,992.172},{-238.694,692.398,1105.27},
        {-242.759,690.75,1105.90},{237.223,690,992.159},{237.223,689.98,992.159},
        {237.223,690.249,992.159},{237.223,690.251,992.159}};
    for(int degree=0;degree<360;++degree) for(int i=0;i<7;++i)
    {
        EdgeFixture surface(true,degree*3.141592653589793/180,1386.93);
        if(rows[i][0]>0) { surface.x0=202;surface.x1=278; }
        surface.navInset=0;
        const Vector h=surface.world(rows[i][0],surface.y,rows[i][1]);
        const Vector m=surface.world(rows[i][0],rows[i][2],rows[i][1]);
        Vector dest;unsigned int key=~0U;
        Check(EdgeDrop(m,h,true) && !EdgeDrop(m,h,false),"200 sealed height split");
        EdgeEvidence report;
        Check(EdgeLanding(surface,h,4,dest,key,true,&report),"200 flush bow landing");
        if(i==0 || i==3 || i==4 || i==5)
        {
            Check(report.gap<0.25,"missing near-edge branch");
            Check(!EdgeLanding(surface,h,4,dest,key,false),"normal stair transition moved laterally");
        }
        Check(key==7 && surface.s*dest.x+surface.c*dest.z<=686.01 &&
            fabs(dest.y-h.y)<0.01,"200 body not safely inside bow");
        for(int j=0;j<5;++j)
        {
            surface.hole=j;
            Check(!EdgeLanding(surface,h,4,dest,key,true),"accepted partial support");
        }
    }
    EdgeFixture floor(true,0,-48);floor.navInset=0;
    Vector dest;unsigned int key=~0U;
    Check(!EdgeLanding(floor,Vector(-240,-48,660),4,dest,key,true),"moved an interior actor");
    Check(EdgeLanding(floor,Vector(-240,-48,690),8,dest,key,true),"large character at zero gap");
    floor.blocked=true;
    Check(!EdgeLanding(floor,Vector(-240,-48,690),4,dest,key,true),"unverified ground");
    floor.blocked=false;floor.missing=true;
    Check(!EdgeLanding(floor,Vector(-240,-48,690),4,dest,key,true),"missing edge after rebuild");
    std::puts("PASS 200 deck edge: both bows, near-zero gap, 360 headings, five footprint probes");
}
static void TestGunSplit()
{
    // 203, port bow: stale upper floor followed by repeated terrain replies
    // after an edge inset. Synthetic lip and primary component.
    for(int degree=0;degree<360;++degree)
    {
        const double yaw=degree*3.141592653589793/180.0;
        EdgeFixture surface(true,yaw,1346.93);surface.navInset=0;
        const Vector pivot(0,1395,0);
        Vector p=surface.world(-230.84,1104.82,698.43),h=surface.world(-230.84,1480.29,698.43);
        Vector dest;unsigned int key=~0U;EdgeEvidence detail;
        Check(!GunLanding(surface,p,h,pivot,yaw,false,4,dest,key,detail),"valid upper floor stolen");
        Check(GunLanding(surface,p,h,pivot,yaw,true,4,dest,key,detail) && key==7 &&
              fabs(dest.y-1346.93)<.01 && surface.supported(dest,0),"203 stale upper navigation");
        const double samples[][3]={{-269.12,689.78,1112.92},{-238.90,682.76,1102.45},
                                   {-232.31,685.60,1101.4},{-232.59,682.26,1100.48}};
        for(int i=0;i<4;++i)
        {
            surface.z1=i==0?696:690;
            p=surface.world(samples[i][0],samples[i][2],samples[i][1]);
            h=surface.world(samples[i][0],1346.93,samples[i][1]);
            Check(GunLanding(surface,p,h,pivot,yaw,false,4,dest,key,detail) &&
                  (dest-h).dot(dest-h)<1e-6,"203 interior moved or unresolved");
            for(int j=0;j<5;++j)
            {
                surface.hole=j;
                Check(!GunLanding(surface,p,h,pivot,yaw,false,4,dest,key,detail),"hole in gun footprint");
            }
            surface.hole=-1;
            surface.missing=true;
            Check(!GunLanding(surface,p,h,pivot,yaw,false,4,dest,key,detail),"missing primary face");
            surface.missing=false;
            Check(!GunLanding(surface,h-Vector(0,30,0),h,pivot,yaw,false,4,dest,key,detail),"small floor transition");
            Check(!GunLanding(surface,p,p,pivot,yaw,true,4,dest,key,detail),"both coordinates below gun");
        }
    }
    std::puts("PASS 203 gun edge and four repeated terrain replies x 360 headings");
}
int main()
{
    try
    {
        TestGunSplit();
        TestEdges();
        TestFlushEdges();
        const Vector pivot(-31298.5,483.472,-40195.9),feet(-31099.4,495.4,-40472.8);
        const double yaw=2*atan2(0.548487,0.836159);
        Vector top;
        Check(MainDeckProbe(feet,pivot,yaw,top) && fabs(top.y-(feet.y+4)-0.072)<1e-6,"logged probe origin");
        Check(MainDeckHit(true,false,true,top,top),"verified roof");
        Check(!MainDeckHit(false,false,true,top,top),"hole");
        Check(!MainDeckHit(true,true,true,top,top),"interrupted");
        Check(!MainDeckHit(true,false,false,top,top),"other vessel");
        Check(!MainDeckHit(true,false,true,top+Vector(0,1,0),top),"different storey");
        Check(!MainDeckHit(true,false,true,top+Vector(0.3,0,0),top),"lateral hit");
        Check(MainDeckFace(top,top+Vector(sqrt(334.091),0,0)),"nearby same-level face");
        Check(!MainDeckFace(top,top+Vector(18,0,18)),"diagonal too far");
        Check(!MainDeckFace(top,top+Vector(0,2.1,0)),"upper floor");
        Check(!MainDeckProbe(pivot+Vector(0,-48,-680),pivot,0,top),"lower gallery");
        Check(!MainDeckProbe(pivot+Vector(0,9.9,0),pivot,0,top),"below allowed band");
        Check(!MainDeckProbe(pivot+Vector(498,16,0),pivot,0,top),"rim");
        for(int i=0;i<360;++i)
        {
            const double a=i*0.0174532925199433;
            Check(MainDeckProbe(pivot+Vector(590*sin(a),16,590*cos(a)),pivot,a,top),"rotated interior");
            Check(!MainDeckProbe(pivot+Vector(510*cos(a),16,-510*sin(a)),pivot,a,top),"rotated side");
        }
        // Simulate 32 people walking in different directions at 30 Hz while
        // their deck rises at 12 units/s. Cached floor replies lag one frame.
        for(int frame=0;frame<3000;++frame) for(int person=0;person<32;++person)
        {
            const Vector floor(-20000+frame*0.03+person,350+frame*0.4,20000-person*0.2);
            const Vector havok=floor+Vector(0,0.15,0);
            const Vector cached=floor-Vector(0,0.4,0);
            Check(Candidate(cached,havok,floor),"verified moving passenger not eligible for coherent floor");
            Check(Confirmed(true,false,true,cached,floor),"same ship delayed physical floor rejected");
            Check(!Candidate(floor,havok,floor),"already coherent position performs another repair");
            Check(!Candidate(cached,floor-Vector(0,3,0),floor),"fallen Havok actor gets snapped back aboard");
            Check(!Candidate(cached+Vector(1,0,0),havok,floor),"independent horizontal movement overwritten");
            Check(!Candidate(cached+Vector(1,0,0),havok+Vector(1,0,0),floor),"actor beyond deck edge held above empty space");
            Check(!Confirmed(true,false,false,cached,floor),"nearby different boat grants support");
            Check(!Confirmed(true,true,true,cached,floor),"aborted trace grants support");
            Check(!Confirmed(false,false,true,cached,floor),"missing physical floor grants support");
            Check(!Confirmed(true,false,true,floor-Vector(0,5,0),floor),"ground far below grants support");
        }
        std::puts("PASS DeckGroundCoherence: 4672 probe replay, 360 headings, bounded faces, 96000 walking/lifting frames, rejected foreign/aborted/missing support");return 0;
    }
    catch(const std::exception& e) { std::printf("FAIL DeckGroundCoherence: %s\n",e.what());return 1; }
}
