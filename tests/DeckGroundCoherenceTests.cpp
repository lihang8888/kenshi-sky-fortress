// SPDX-License-Identifier: GPL-3.0-or-later
#include "DeckGroundCoherence.h"
#include "DeckEnvelopeSafety.h"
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
// Synthetic registered floors, with the same projected height and
// footprint checks as the native adapter. No collision on the canvas.
struct EnvelopeFloor
{
    DeckRigid::Transform ship;
    Vector anchor;
    int hole;
    bool missing;
    double height;
    EnvelopeFloor(const DeckRigid::Transform& pose,const Vector& p)
        :ship(pose),anchor(p),hole(-1),missing(false),height(0) {}
    bool project(const Vector& p,double,Vector& out,unsigned int& key)
    {
        out=p;out.y=ship.after.y+anchor.y+height;key=17;
        return !missing;
    }
    bool supported(const Vector& p,int index)
    {
        const Vector v=ship.inverse().point(p)-anchor;
        return index!=hole && fabs(v.y)<.025 && fabs(v.x)<=4.01 && fabs(v.z)<=4.01;
    }
};
static void TestEnvelope()
{
    using namespace DeckEnvelope;
    double top=0;
    Check(roof(Vector(677,0,0),top) && fabs(top-82)<1e-7,"crown");
    Check(roof(Vector(-794,0,0),top) && fabs(top+24)<1e-7,"outboard seam");
    Check(roof(Vector(677,0,720),top) && fabs(top+12.87)<1e-6,"bow cap");
    Check(roof(Vector(-677,0,-712),top) && fabs(top+13.93)<1e-6,"stern cap");
    Check(!roof(Vector(794,0,695),top) && !roof(Vector(-677,0,721),top) &&
        !roof(Vector(500,0,0),top) && !roof(Vector(795,0,0),top),"taper, beyond, main hull");
    const double y[]={90.21,88.34},z[]={47,53},gap[]={1077.25,716.586};
    for(int sign=-1;sign<=1;sign+=2) for(int n=0;n<2;++n)
    {
        Anchor a;
        Check(!a.current(0,0,0),"uninitialized anchor");
        a.local=Vector(sign*691,106.3,69);a.layer=1;a.stamp=0xfffffff0U;a.epoch=3;a.layout=98231;
        Check(a.current(80,3,98231) && !a.current(80,4,98231) && !a.current(80,3,98232) &&
              !a.current(1300,3,98231),"clock wrap, owner generation, rebake, expired");
        const Vector h(sign*691,y[n],z[n]),feet=h-Vector(0,gap[n],0);
        Check(a.crossed(feet,h,true) && !a.crossed(feet,h,false) && !a.crossed(feet,feet,true) &&
            !a.crossed(h-Vector(0,24,0),h,true) && !a.crossed(feet+Vector(2,0,0),h,true),
            "211 split only, no gangway, disembarkation or ordinary stairs");
        Check(!a.crossed(a.local-Vector(0,200,0),a.local-Vector(0,17,0),true) &&
              !a.crossed(feet+Vector(0,0,100),h+Vector(0,0,100),true),"stacked floor and stale position");
        Anchor tall=a;tall.local.y=200;
        Check(!tall.crossed(tall.local-Vector(0,75,0),tall.local,true),"above skin");
        for(int degree=0;degree<360;++degree)
        {
            const DeckRigid::Transform pose(Vector(),Vector(63800+degree,1780.79-degree,-108700+degree),
                degree*3.141592653589793/180.0);
            EnvelopeFloor plate(pose,a.local);
            Vector out;unsigned int key=~0U;
            const Vector where=pose.point(a.local);
            Check(verify(plate,pose,where,4,out,key) && key==17 && (out-where).dot(out-where)<1e-8,"rigid anchor");
            for(int hole=0;hole<5;++hole)
            {
                plate.hole=hole;
                Check(!verify(plate,pose,where,4,out,key),"absent physical witness");
            }
            plate.hole=-1;plate.missing=true;
            Check(!verify(plate,pose,where,4,out,key),"removed navigation");
            plate.missing=false;plate.height=20;
            Check(!verify(plate,pose,where,4,out,key),"different floor");
        }
        a.clear();Check(!a.current(80,3,98231) && !a.crossed(feet,h,true),"handoff clears anchor");
    }
    std::puts("PASS 213 envelope: both sides, two split heights x 360 turns, layer/age/generation/footprint vetoes");
}
static void TestFlightFooting()
{
    // 219 shift 3486. Pivot approximated from the following tick.
    const Vector pivot(113660,5023.17,101528),h(114274,5123.07,101151),feet(114274,1258.02,101151);
    DeckEnvelope::FlightFooting f;
    Check(f.protect(feet,h,pivot,true,true,3486,100) &&
          !f.candidate(feet,h,pivot,true,3486,100,5,7),"face loss holds without permission to teleport");
    Check(f.protect(feet,feet,pivot,true,false,3486,2000),"hold survives second terrain sample");
    Check(!f.protect(feet,feet,pivot,false,false,3486,2001) && !f.held,"open gangway releases");
    const Vector previous=h-Vector(16,1,0);
    f.publish(previous,0,3486,0xfffffff0U,5,7);
    f.retry=true;
    Check(f.protect(feet,feet,pivot,true,false,3486,100) &&
          !f.candidate(feet,feet,pivot,true,3486,100,5,7),"rolled back, two low copies never authorize lift");
    Check(f.candidate(feet,h,pivot,true,3486,100,5,7) &&
          !f.candidate(feet,h,pivot,false,3486,100,5,7) &&
          !f.candidate(feet,h,pivot,true,3487,100,5,7) &&
          !f.candidate(feet,h,pivot,true,3486,1300,5,7) &&
          !f.candidate(feet,h,pivot,true,3486,100,6,7) &&
          !f.candidate(feet,h,pivot,true,3486,100,5,8),"rollback witness lifetime and generation");
    const DeckRigid::Transform ship(Vector(),pivot,1.7);
    EnvelopeFloor floor(ship,ship.inverse().point(previous));
    Vector out;unsigned int key=~0U;
    Check(DeckEnvelope::verify(floor,ship,f.point,4,out,key),"committed feet reprojected");
    floor.hole=3;
    Check(!DeckEnvelope::verify(floor,ship,f.point,4,out,key),"landing needs all supports");
    floor.hole=-1;floor.missing=true;
    Check(!DeckEnvelope::verify(floor,ship,f.point,4,out,key),"landing needs live primary nav");
    f.publish(h-Vector(0,12,0),0,3487,100,5,7);
    Check(!f.retry && !f.held && !f.candidate(feet,h,pivot,true,3487,110,5,7),"new commit and unrelated storey");
    f.publish(h-Vector(49,0,0),0,3487,100,5,7);
    Check(!f.candidate(feet,h,pivot,true,3487,110,5,7) &&
          !f.protect(feet,feet,pivot,true,false,3487,110),"distant crew cannot reboard");
    Check(!f.protect(h-Vector(0,15,0),h,pivot,true,true,3487,110),"ordinary stair transition");
    std::puts("PASS 219 shift 3486: split hold, rollback, fresh landing and unsafe recovery vetoes");
}
static void TestAttachedStairs()
{
    // 211: native terrain heights, simultaneous Havok and ship heights.
    const Vector h[]={Vector(64456.6,1871,-108963),Vector(69516.8,1711.34,-96507.4)};
    const double ground[]={793.75,994.754},pivotY[]={1780.79,1623};
    for(int j=0;j<2;++j)
    {
        const Vector feet(h[j].x,ground[j],h[j].z),pivot(0,pivotY[j],0);
        Check(SplitAboveHull(feet,h[j],pivot,true) && !SplitAboveHull(feet,h[j],pivot,false) &&
              !SplitAboveHull(feet,feet,pivot,true) && !SplitAboveHull(feet+Vector(2,0,0),h[j],pivot,true) &&
              !SplitAboveHull(h[j]-Vector(0,22,0),h[j],pivot,true),"211 separated feet");
        for(int angle=0;angle<360;++angle)
        {
            EdgeFixture room(false,angle*3.141592653589793/180,106.3);
            room.x0=664;room.x1=750;room.z0=52;room.z1=126;
            const Vector start=room.world(691,h[j].y-pivotY[j],41.41);
            const Vector target=room.world(691,106.3,57.7);
            Vector out;unsigned int face=~0U;
            Check(!SameSpot(room,start,4,out,face),"unsupported stairs");
            Check(PathLanding(room,start,target,4,out,face) && face==7,"verified adjacent landing");
            Check(!PathLanding(room,start,room.world(691,106.3,90),4,out,face) &&
                  !PathLanding(room,start,target+Vector(0,7,0),4,out,face) &&
                  !PathLanding(room,target-Vector(0,16,0),target,4,out,face),"far, wrong floor, direct vertical");
            for(int i=0;i<5;++i)
            {
                room.hole=i;
                Check(!PathLanding(room,start,target,4,out,face),"partial landing");
            }
            room.hole=-1;room.blocked=true;
            Check(!PathLanding(room,start,target,4,out,face),"foreign floor");
            room.blocked=false;room.missing=true;
            Check(!PathLanding(room,start,target,4,out,face),"unreachable floor");
        }
    }
    const Vector slope(239.6,-41.14,616.353),high=slope+Vector(0,35.4723,0);
    const Vector n(0,.814955,.579524);
    Check(BowDescent(high,slope,slope,n,slope,true),"211 steep descent retry");
    Check(!BowDescent(high,slope,slope,Vector(0,1,0),slope,true) &&
          !BowDescent(high,slope,slope,n,slope+Vector(0,4,0),true) &&
          !BowDescent(high+Vector(0,10,0),high,slope,n,slope,true) &&
          !BowDescent(high,slope,slope+Vector(0,1,0),n,slope,true) &&
          !BowDescent(slope,slope,high,n,slope,true),"descent exclusions");
    std::puts("PASS 211 split-height pair, adjacent stair landings x 360 headings, missing support, slope retry");
}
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
struct BowTestQuery
{
    BowSample first,left,right;
    int count;
    BowTestQuery(BowSample a,BowSample b=BowMiss,BowSample c=BowMiss):first(a),left(b),right(c),count(0) {}
    BowSample sample(const Vector&) { ++count;return count==1?first:count==2?left:right; }
};

static void TestDistantObject()
{
    FloorLayer rows[4];
    const double feet=1160.62,top=1160.69;
    for(int i=0;i<4;++i)
    {
        FloorLayer row={i,FloorLayer::Other,56,569946304,149.55f};
        rows[i]=row;
    }
    Check(DistantObjectOnly(rows,4,feet,top) && !BackgroundOnly(rows,4,feet,top),
        "216 bow: named distant hit may retry but cannot prove support");
    Check(!DistantObjectOnly(rows,3,feet,top),"partial scan");
    FloorLayer hit=rows[0];
    Check(DistantCentreMiss(rows,4,1,hit,feet,top) && !DistantCentreMiss(rows,4,2,hit,feet,top) &&
        !DistantCentreMiss(rows,4,3,hit,feet,top),"foreign contact cannot be a lateral witness");
    ++hit.index;
    Check(!DistantCentreMiss(rows,4,1,hit,feet,top),"new obstacle must veto");
    hit=rows[0];hit.y=1159;
    Check(!DistantCentreMiss(rows,4,1,hit,feet,top),"same object near deck must veto");
    rows[1].status=FloorLayer::Miss;
    Check(DistantObjectOnly(rows,4,feet,top),"miss and distant");
    rows[1].status=FloorLayer::Aborted;
    Check(!DistantObjectOnly(rows,4,feet,top),"aborted probe");
    rows[1].status=FloorLayer::Ship;
    Check(!DistantObjectOnly(rows,4,feet,top),"ship evidence must take precedence");
    rows[1]=rows[2];rows[1].serial++;
    Check(!DistantObjectOnly(rows,4,feet,top),"conflicting identities");
    rows[1].serial=0;
    Check(!DistantObjectOnly(rows,4,feet,top),"partial identity");
    rows[1]=rows[2];rows[1].y=1065;
    Check(!DistantObjectOnly(rows,4,feet,top) && !DistantObjectOnly(rows,4,top,feet),"near or obstructed");
    rows[1].y=static_cast<float>(feet+1);
    Check(!DistantObjectOnly(rows,4,feet,top),"above deck");
    for(int i=0;i<4;++i) rows[i].status=FloorLayer::Miss;
    Check(!DistantObjectOnly(rows,4,feet,top),"all missing is a separate path");
    std::puts("PASS 217 distant object, secondary evidence and rejection guards");
}

static void TestBowBackground()
{
    // 205, 22:56:42/47/59. Each of four layers returned the same 0:0 hit.
    const double cases[][3]={{1729.46,1733.82,989.002},{1729.46,1736.11,1104.84},
        {1809.46,1809.53,1050.48}};
    for(int i=0;i<3;++i)
    {
        const double feet=cases[i][0],top=cases[i][1];
        FloorLayer rows[4];
        for(int j=0;j<4;++j)
        {
            FloorLayer r={j,FloorLayer::Other,0,0,static_cast<float>(cases[i][2])};
            rows[j]=r;
        }
        Check(BackgroundOnly(rows,4,feet,top),"205 background should permit a probe");
        rows[0].status=FloorLayer::Miss;
        Check(BackgroundOnly(rows,4,feet,top),"miss plus distant returns");
        rows[2].status=FloorLayer::Aborted;
        Check(!BackgroundOnly(rows,4,feet,top),"aborted layer");
        rows[2].status=FloorLayer::Ship;
        Check(!BackgroundOnly(rows,4,feet,top),"ship layer");
        rows[2].status=FloorLayer::Other;
        rows[2].index=1;
        Check(!BackgroundOnly(rows,4,feet,top),"foreign layer");
        rows[2].index=0;rows[2].serial=1;
        Check(!BackgroundOnly(rows,4,feet,top),"partial handle");
        rows[2].serial=0;rows[2].y=static_cast<float>(feet-23);
        Check(!BackgroundOnly(rows,4,feet,top) && !BackgroundOnly(rows,4,top,feet),
            "must be below both heights");
        Check(!BackgroundOnly(rows,1,feet,top),"miss alone does not override a blocked retry");
    }
    std::puts("PASS 205 bow background: three stops, mixed layers and vetoes");
}

static void TestBowFlightSupport()
{
    // 210: both right outer stations were well inside the walkable
    // plate. Round the projected world coordinates as the game does.
    for(int degree=0;degree<360;++degree)
    {
        const double yaw=degree*3.141592653589793/180.0,c=cos(yaw),s=sin(yaw);
        for(int i=0;i<2;++i)
        {
            const Vector a=i?Vector(266.73,-48.07,691.30):Vector(266.42,-48.07,691.55);
            const double x=float(82794+c*a.x+s*a.z)-82794,z=float(-108106-s*a.x+c*a.z)+108106;
            const Vector b(c*x-s*z,-48.071,s*x+c*z);
            Check(BowPlateContact(a,b,2.001,1),"same bow floor after turn");
            Check(!BowPlateContact(a,b,2.1,1) && !BowPlateContact(a,b,2,.7) &&
                !BowPlateContact(a,b+Vector(0,0,.1),2,1),"wrong height, normal or moving feet");
        }
    }
    Check(!BowPlate(Vector(266,-48,696)) && !BowPlate(Vector(266,-48,699.5)) &&
          !BowPlate(Vector(240,-48,626)) && !BowPlate(Vector(240,-49,670)),"exclude lip, socket, ramp and falls");
    std::puts("PASS 210 plate contact: outer bow x 360 headings and vetoes");
    // 204 stops.csv. Last column is the upper triangle of the shipped XML,
    // calculated independently from the proposed ship pose at each failure.
    const double rows[][4]={
        {-228.27,-48,617.69,-42.09},{-206.82,15.73,536.35,15.75},
        {-207.78,-48,613.49,-39.11},{-213.19,-48,617.43,-41.91},
        {-210.36,-48.07,637.22,-48},{-267.93,-48.07,691.93,-48},
        {-209.6,-48,619.01,-43.03},{221.97,-47.41,615.91,-40.82},
        // 205: local X from rounded pose, ramp Z inferred from logged gap.
        {223.40,-48,619.865,-43.637},{229.64,-48,616.645,-41.348},
        {-265.84,-48.071,689.42,-48}
    };
    int below=0;
    for(int degree=0;degree<360;++degree) for(int i=0;i<11;++i)
    {
        const double yaw=degree*3.141592653589793/180.0,c=cos(yaw),s=sin(yaw);
        const Vector pivot(53348+degree,1362.54+i,-92497.9-degree);
        const double* r=rows[i];
        const Vector p=pivot+Vector(c*r[0]+s*r[2],r[1],-s*r[0]+c*r[2]);
        const Vector hit(p.x,pivot.y+r[3],p.z);
        if(p.y+4<hit.y) ++below;
        Vector top;
        Check(BowTop(p,pivot,c,s,top) && fabs(top.y-hit.y)<.02,"bow height vs XML");
        Check(BowFace(top,p,hit) && !BowFace(top,p,hit+Vector(0,14,0)) &&
              !BowFace(top,p,hit+Vector(7,0,0)),"bow navigation limits");
        Check(BowHit(true,false,true,hit,.815,top)==BowVerified,"bow ramp normal");
        Check(BowHit(true,false,false,hit,1,top)==BowBlocked &&
              BowHit(false,true,true,hit,1,top)==BowBlocked &&
              BowHit(true,false,true,hit,.2,top)==BowBlocked &&
              BowHit(true,false,true,hit+Vector(0,1,0),1,top)==BowBlocked,"bad bow hit");
        double offset=0;
        BowTestQuery centre(BowVerified),seam(BowMiss,BowVerified,BowVerified),
            wall(BowBlocked,BowVerified,BowVerified),hole(BowMiss),one(BowMiss,BowVerified,BowMiss);
        Check(BowSupport(centre,p,pivot,c,s,top,offset) && centre.count==1 && !offset,"centre");
        Check(BowSupport(seam,p,pivot,c,s,top,offset) && seam.count==3 && offset==1.25,"balanced seam");
        Check(!BowSupport(wall,p,pivot,c,s,top,offset) && wall.count==1 &&
              !BowSupport(hole,p,pivot,c,s,top,offset) &&
              !BowSupport(one,p,pivot,c,s,top,offset),"missing bow support");
    }
    Check(below==7*360,"204-205 old probe mismatch");
    Vector top;
    Check(!BowTop(Vector(240,-48,693.5),Vector(),1,0,top) &&
          !BowTop(Vector(-240,-48,-850),Vector(),1,0,top) &&
          !BowTop(Vector(190,-48,660),Vector(),1,0,top) &&
          !BowTop(Vector(-240,-61,650),Vector(),1,0,top),"socket, stern, side or fallen");
    const Vector edge(277.5,-48,654);
    BowTestQuery rim(BowMiss,BowVerified,BowVerified);
    double offset=0;
    Check(BowTop(edge,Vector(),1,0,top) && !BowSupport(rim,edge,Vector(),1,0,top,offset),
          "seam outside platform");
    std::puts("PASS 204-205 bow flight support: 11 positions x 360 headings, 7 low starts, seam and rejection cases");
}

static void TestFooting()
{
    for(int angle=0;angle<360;++angle)
    {
        EdgeFixture floor(false,angle*3.141592653589793/180,1448);
        floor.navInset=12;
        const Vector feet=floor.world(0,1448,598);
        const Vector safe=floor.world(0,1448,618);
        Vector out;unsigned int key=~0U;
        Check(SupportedStart(floor,feet,feet,out,key) && key==7 && (out-feet).dot(out-feet)>99,"worker inside carve");
        Check(!SameSpot(floor,feet,4,out,key),"cannot land on missing face");
        Check(SameSpot(floor,safe,4,out,key) && out.x==safe.x && out.z==safe.z,"vertical repair");
        for(int i=0;i<5;++i)
        {
            floor.hole=i;
            Check(!SameSpot(floor,safe,4,out,key) && !SupportedStart(floor,feet,feet,out,key),"incomplete floor");
        }
        floor.hole=-1;
        Check(!SupportedStart(floor,feet,feet+Vector(0,77,0),out,key),"height split");
        Check(!SupportedStart(floor,feet,feet+Vector(1,0,0),out,key),"movement split");
        floor.y+=4;
        Check(!SupportedStart(floor,feet,feet,out,key) && !SameSpot(floor,safe,4,out,key),"wrong floor");
        floor.y-=4;floor.missing=true;
        Check(!SupportedStart(floor,feet,feet,out,key) && !SameSpot(floor,safe,4,out,key),"face gone");
        floor.missing=false;floor.navInset=16;
        Check(!SupportedStart(floor,feet,feet,out,key),"far carve");
        floor.navInset=0;
        Check(!SameSpot(floor,feet,4,out,key),"physical lip");
    }
    std::puts("PASS same-level start and vertical recovery: 360 headings, gaps, floor and pose mismatch");
}
struct RampFixture
{
    Vector origin;
    int calls,hole;
    explicit RampFixture(const Vector& p):origin(p),calls(0),hole(-1) {}
    bool rampPoint(const Vector& p,const Vector& n)
    {
        const Vector offset=p-origin;
        return ++calls!=hole && fabs(offset.dot(n))<.0001 &&
            fabs(offset.x*offset.x+offset.z*offset.z-9)<.001 &&
            RampSample(p,n,p+Vector(.01,.02,-.01),n);
    }
};
static void TestBowTurnDescent()
{
    // 221 face 499: recorded X and height gaps. Reconstruct Z from
    // the known stair profile to avoid rounded world coordinates.
    // Actor and nav heights were not recorded, so test several hypotheses.
    const double x[]={224.17,240.05},upper[]={-1.70,16},gap[]={36.439,55.5391};
    const Vector n(0,.814955,.579524);
    for(int j=0;j<2;++j) for(int side=-1;side<=1;side+=2)
    {
        const double y=upper[j]-gap[j],z=536+(16-y)*90/64;
        const Vector feet(x[j]*side,upper[j],z),hit(feet.x,y,z);
        for(int degree=0;degree<360;++degree) for(int turn=-1;turn<=1;++turn)
        {
            const double angle=degree*3.141592653589793/180.0,delta=.004*turn;
            const Vector p(110614,5870.71,127781),q=p+Vector(-1,2.79,4);
            const DeckRigid::Transform old(Vector(),p,angle),step(p,q,delta),pose(Vector(),q,angle+delta);
            const DeckRigid::Transform basis=pose.inverse();
            const Vector actor=hit+Vector(0,4.9,0);
            const Vector h=basis.point(step.point(old.point(actor)));
            const Vector f=basis.point(step.point(old.point(feet)));
            const Vector physical=basis.point(pose.point(hit));
            const Vector normal=basis.direction(pose.direction(n));
            Check(BowDescent(f,h,physical,normal,hit,false),"physical nav projection");
            Check(BowDescent(f,h,physical,normal,actor,true),"same-face actor projection");
            Check(!BowDescent(f,h,physical,normal,actor,false) &&
                  !BowDescent(f,h,physical,normal,actor+Vector(0,2.5,0),true),"wrong face or level");
        }
        Check(!BowDescent(feet,hit+Vector(.6,0,0),hit,n,hit,true) &&
              !BowDescent(feet,hit-Vector(0,2,0),hit,n,hit,true) &&
              !BowDescent(feet,hit,hit,Vector(0,n.y,-n.z),hit,true) &&
              !BowDescent(feet,hit,hit+Vector(0,1,0),n,hit,true) &&
              !BowDescent(Vector(hit.x,17,z),hit,hit,n,hit,true),"actor, slope and entrance vetoes");
        if(j) Check(!BowDescent(feet,feet,hit,n,hit,true) &&
                    !BowDescent(feet,hit+Vector(0,6.1,0),hit,n,hit,true),"deep stale actor");
    }
    const Vector landing(240,-48,628);
    Check(!BowDescent(landing+Vector(0,20,0),landing,landing,n,landing,true),"flat landing");
    DeckCharacterPolicy::ContactRetryBudget budget;
    Check(budget.take(1,718) && budget.take(1,718) && !budget.available(1,718) &&
          !budget.take(1,718) && budget.available(1,719),"no extra retry on turns");
    std::puts("PASS 222 bow descent: 221 gaps x both sides x 360 headings x straight and both turns, evidence vetoes");
}

static void TestDeepStair()
{
    const Vector feet(117854,1201.42,2672.46),hit(117854,1157.28,2672.46);
    const Vector h(117854,1159.53,2672.46),normal(.572983,.769782,-.281294);
    const double depth=RampProbeDepth(feet,h);
    Check(!RampContact(feet,h,hit,normal) && depth>44.14 && depth<47 &&
        RampContact(feet,h,hit,normal,depth) && RampNavigation(h,hit,normal,h),
        "218 950 ramp height split");
    Check(!LandingContact(feet,h,hit,Vector(0,1,0)) &&
        !RampContact(feet,h,hit,Vector(0,1,0),depth) &&
        !RampContact(feet,h,hit-Vector(0,3,0),normal,depth) &&
        RampProbeDepth(feet,h+Vector(2,0,0))==40 &&
        RampProbeDepth(feet,h-Vector(0,60,0))==40,"deep stair false positive");
    RampFixture ramp(hit);
    Check(RampFootprint(ramp,hit,normal,3) && ramp.calls==4,"deep ramp footprint");
    const Vector actor(137180,1133.46,72843);
    Check(DeckEnvelope::NearSource(actor,actor+Vector(1.53,-1.32,0)) &&
        !DeckEnvelope::NearSource(actor,actor+Vector(3.1,0,0)) &&
        !DeckEnvelope::NearSource(actor,actor+Vector(0,2.1,0)),"218 anchor lip");
    DeckEnvelope::Anchor a;a.local=Vector(668,93,20);a.stamp=1200;a.layer=0;
    Check(DeckEnvelope::RecentFloor(a,a.local+Vector(7,1,0),1500) &&
        !DeckEnvelope::RecentFloor(a,a.local,1551) &&
        !DeckEnvelope::RecentFloor(a,a.local+Vector(13,0,0),1300) &&
        !DeckEnvelope::RecentFloor(a,a.local+Vector(0,3,0),1300),"source age, distance and level");
    std::puts("PASS 219 observed deep stair, envelope lip and stale floor vetoes");
}

static void TestChildLanding()
{
    const Vector feet(116205,1319.62,2188.86),hit(116205,1301.34,2188.85),n(0,1,0);
    const Vector h(116205,1301.10,2188.86);
    Check(LandingContact(feet,h,hit,n) && LandingNavigation(h,hit,h),"217 Past landing 5229");
    Check(!LandingContact(feet,h,hit,Vector(.6,.8,0)) && !LandingContact(feet,h,hit+Vector(0,2,0),n) &&
          !LandingContact(feet+Vector(1,0,0),h,hit,n) && !LandingContact(feet,h,feet,n) &&
          !LandingNavigation(h,hit,feet) && !LandingNavigation(h,hit,h+Vector(4,0,0)),
          "ramp, wrong floor, wrong column and island vetoes");
    RampFixture plate(hit);
    Check(LandingFootprint(plate,hit,n,3) && plate.calls==4,"four flat witnesses");
    for(int j=1;j<=4;++j)
    {
        RampFixture edge(hit);edge.hole=j;
        Check(!LandingFootprint(edge,hit,n,3),"flat edge veto");
    }
    std::puts("PASS 218 child landing: observed 18.28 split, four supports and floor vetoes");
}
static void TestChildRamp()
{
    // 212 01:58:07. The actor position is still in the previous frame.
    const Vector feet(85386.2,1863.49,-63780.3),h(85382,1842.94,-63787.4);
    const Vector shifted=h+Vector(4.2,-1.11,7.1);
    const Vector hit(85386.2,1838.47,-63780.3),n(.554394,.769783,-.316357);
    Check(!RampContact(feet,h,hit,n) && RampContact(feet,shifted,hit,n),"common ship pose only");
    Check(!RampContact(feet,shifted,hit,Vector(0,1,0)) &&
          !RampContact(feet,shifted,hit,Vector(1,0,0)) &&
          !RampContact(feet,shifted,hit-Vector(0,5,0),n) &&
          !RampContact(feet,shifted,hit+Vector(0,6,0),n) &&
          !RampContact(feet+Vector(0,24,0),shifted,hit,n),"flat, wall, other floor, excess gap");
    Check(RampNavigation(shifted,hit,n,shifted) && RampNavigation(shifted,hit,n,hit) &&
          !RampNavigation(shifted,hit,n,feet) &&
          !RampNavigation(shifted,hit,n,shifted+Vector(2,0,0)),"nearby walkable level");
    FloorLayer rows[4];
    for(int i=0;i<4;++i)
    {
        rows[i].layer=(4-i)%4;rows[i].index=950;rows[i].serial=2159301632U;
        rows[i].status=FloorLayer::Ship;rows[i].y=1838.47f;
    }
    Check(RampLayers(rows,4,950,2159301632U,hit.y),"four matching child hits");
    for(int i=0;i<4;++i)
    {
        const FloorLayer saved=rows[i];
        for(int k=0;k<6;++k)
        {
            rows[i]=saved;
            if(k==0) ++rows[i].serial;
            if(k==1) rows[i].status=FloorLayer::Aborted;
            if(k==2) rows[i].status=FloorLayer::Other;
            if(k==3) rows[i].status=FloorLayer::Miss;
            if(k==4) rows[i].y+=25;
            if(k==5) rows[i].layer=rows[(i+1)%4].layer;
            Check(!RampLayers(rows,4,950,2159301632U,hit.y),"missing, foreign, changed or upper floor");
        }
        rows[i]=saved;
    }
    for(int j=0;j<360;++j)
    {
        const double a=j*3.141592653589793/180;
        const Vector normal(n.x*cos(a)+n.z*sin(a),n.y,-n.x*sin(a)+n.z*cos(a));
        RampFixture ramp(hit);
        Check(RampContact(feet,shifted,hit,normal) && RampFootprint(ramp,hit,normal,3) &&
              ramp.calls==4,"rotated five point support");
        for(int k=1;k<=4;++k)
        {
            ramp.calls=0;ramp.hole=k;
            Check(!RampFootprint(ramp,hit,normal,3),"missing ramp edge");
        }
    }
    Check(!RampSample(hit,n,hit+Vector(0,1,0),n) && !RampSample(hit,n,hit,Vector(0,1,0)),
          "interrupted ramp");
    std::puts("PASS 212 child ramp split, four layers, 360 headings and discontinuities");
}

int main()
{
    try
    {
        TestFlightFooting();
        TestChildLanding();
        TestBowTurnDescent();
        TestDeepStair();
        TestChildRamp();
        {
        const Vector feet(75271.3,1407.83,-109233),ramp(75271.3,1418.30,-109233),nav(75270.4,1419.93,-109234);
        Check(!BowFace(ramp,feet,nav) && BowFace(ramp,feet,nav,true),"209 same face ramp trace");
        Check(!BowFace(ramp,feet-Vector(0,2,0),nav,true) && !BowFace(ramp,feet,nav+Vector(0,1,0),true) &&
            !BowFace(ramp,feet,nav+Vector(-3,0,0),true),"bound separate gaps");
        std::puts("PASS 209 bow step 6164: same-face trace gate and limits");
        }
        TestFooting();
        TestBowBackground();
        TestDistantObject();
        TestBowFlightSupport();
        TestGunSplit();
        TestEnvelope();
        TestAttachedStairs();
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
