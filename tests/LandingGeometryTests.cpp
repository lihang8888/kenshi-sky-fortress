// SPDX-License-Identifier: GPL-3.0-or-later
#include "LandingGeometry.h"
#include "DeckCruise.h"
#include "../tests/fixtures/NativeDeck021.h"
#include <cstdio>
#include <stdexcept>
using namespace LandingGeometry;
static void Check(bool value,const char* text) { if(!value) throw std::runtime_error(text); }
static unsigned int randomState=0x1A263B;
static double Random() { randomState=randomState*1664525U+1013904223U;return (randomState&0xFFFF)/65535.0; }
static double Side(const Vector& a,const Vector& b) { return a.x*b.z-a.z*b.x; }
static bool Interior(const Triangle& triangle,const Vector& point)
{
    const Vector a=triangle.b-triangle.a,b=triangle.c-triangle.a,p=point-triangle.a;
    const double aa=a.x*a.x+a.z*a.z,bb=b.x*b.x+b.z*b.z,ab=a.x*b.x+a.z*b.z,
        pa=p.x*a.x+p.z*a.z,pb=p.x*b.x+p.z*b.z,denominator=aa*bb-ab*ab;
    if(fabs(denominator)<1e-12) return false;
    const double u=(bb*pa-ab*pb)/denominator,v=(aa*pb-ab*pa)/denominator;
    return u>=-1e-8 && v>=-1e-8 && u+v<=1+1e-8;
}
static bool Oracle(const Triangle& a,const Triangle& b,double x,double z,double offset,double& minimum)
{
    const Vector aa[3]={a.a,a.b,a.c},bb[3]={b.a,b.b,b.c};std::vector<Vector> points;
    for(int i=0;i<3;++i) { if(Interior(b,aa[i])) points.push_back(aa[i]);if(Interior(a,bb[i])) points.push_back(bb[i]); }
    for(int i=0;i<3;++i) for(int j=0;j<3;++j)
    {
        const Vector p=aa[i],r=aa[(i+1)%3]-p,q=bb[j],s=bb[(j+1)%3]-q;const double denominator=Side(r,s);
        if(fabs(denominator)<1e-12) continue;const double t=Side(q-p,s)/denominator,u=Side(q-p,r)/denominator;
        if(t>=0 && t<=1 && u>=0 && u<=1) points.push_back(p+r*t);
    }
    minimum=DBL_MAX;for(size_t i=0;i<points.size();++i) minimum=(std::min)(minimum,x*points[i].x+z*points[i].z+offset);
    return !points.empty();
}
static std::vector<Triangle> Ground(double slope=0)
{
    const Vector a(-1000,slope*(470+1000),-1000),b(1000,slope*(470+1000),-1000),
        c(1000,slope*(470-1000),1000),d(-1000,slope*(470-1000),1000);
    std::vector<Triangle> result;result.push_back(Triangle(a,b,c));result.push_back(Triangle(a,c,d));return result;
}
int main()
{
    try
    {
        const Triangle a(Vector(-2,0,-1),Vector(2,0,-1),Vector(0,0,2));
        const Triangle b(Vector(-2,5,1),Vector(2,9,1),Vector(0,7,-2));double minimum=0;
        Check(MinimumGap(a,b,minimum) && fabs(minimum+25.0/3)<1e-8,"interior edge crossings missed by terrain clearance");
        Check(MinimumGap(Triangle(a.c,a.b,a.a),Triangle(b.c,b.b,b.a),minimum) && fabs(minimum+25.0/3)<1e-8,"winding changes clearance");
        Check(!MinimumGap(a,Triangle(Vector(10,100,10),Vector(11,100,10),Vector(10,100,11)),minimum),"disjoint projection grants a false blocker");
        for(unsigned int scenario=0;scenario<2000;++scenario)
        {
            Vector points[6];const double ox=scenario&1?-20000:20000,oz=scenario&2?-30000:30000;
            const double fx=Random()-0.5,fz=Random()-0.5,gx=Random()-0.5,gz=Random()-0.5,fo=Random()*100,go=Random()*100;
            for(int i=0;i<6;++i) { points[i]=Vector(ox+Random()*100,0,oz+Random()*100);points[i].y=(i<3?fx:gx)*points[i].x+(i<3?fz:gz)*points[i].z+(i<3?fo:go); }
            const Triangle floor(points[0],points[1],points[2]),ground(points[3],points[4],points[5]);
            if(fabs(Area(floor))<1 || fabs(Area(ground))<1) continue;
            double reference=0;const bool found=Oracle(floor,ground,fx-gx,fz-gz,fo-go,reference),actual=MinimumGap(floor,ground,minimum);
            Check(found==actual && (!found || fabs(minimum-reference)<1e-5),"clipped terrain gap differs from independent vertex/edge-intersection oracle");
        }
        const float identity[16]={1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};Deck deck;
        Check(Extract(NativeDeckFixture::Mesh(),identity,deck),"real native deck/stair mesh failed extraction");
        Check(!deck.entries.empty() && deck.entries[0].point.y<45,"entry found on upper deck instead of stair foot");
        DeckGeometryDiagnostics::Mesh broken=NativeDeckFixture::Mesh();std::vector<DeckGeometryDiagnostics::Edge> edges(broken.edges.data,broken.edges.data+broken.edges.count);
        broken.edges.data=&edges[0];for(size_t i=0;i<edges.size();++i) if(edges[i].oppositeFace!=-1) { edges[i].oppositeEdge=-1;break; }
        Deck rejected;Check(!Extract(broken,identity,rejected),"broken stair adjacency accepted as an entrance");
        Terrain flat;flat.assign(Ground());Plan plan=Solve(deck,flat,300);
        Check(plan.result==ACCEPTED,"flat stair landing rejected");
        Check(fabs(deck.entries[plan.entry].point.y+plan.rootY-300-FLOOR_GAP)<1e-5,"ladder remains above ground after landing");
        Terrain hillside;hillside.assign(Ground(0.1));plan=Solve(deck,hillside,300);
        Check(plan.result==ACCEPTED,"large overall terrain relief rejects locally boardable stairs");
        Check(plan.entryGap<=ENTRY_STEP,"slope landing leaves an unreachable foot");
        Planner excluded;excluded.begin(deck,flat,300);unsigned int frames=0;
        while(!excluded.done()) { const unsigned int before=excluded.checkedFloors();excluded.advance(1,1);Check(excluded.checkedFloors()<=before+1,"floor planning ignores frame budget");++frames; }
        const Plan first=excluded.result();Check(first.result==ACCEPTED && frames>=deck.floors.size(),"sliced plan differs from full solve");
        excluded.excludeEntry(first.entry);while(!excluded.done()) excluded.advance(1,1);
        Check(excluded.result().result!=ACCEPTED && excluded.result().triangleTests==first.triangleTests,"rejected entrance rechecks all floor geometry or remains usable");
        Terrain rough;rough.assign(Ground(2));Check(Solve(deck,rough,300).result!=ACCEPTED,"steep local entry accepted");
        std::vector<Triangle> mountain=Ground();
        mountain.push_back(Triangle(Vector(175,0,345),Vector(190,0,345),Vector(182,200,352)));
        mountain.push_back(Triangle(Vector(190,0,345),Vector(190,0,360),Vector(182,200,352)));
        mountain.push_back(Triangle(Vector(190,0,360),Vector(175,0,360),Vector(182,200,352)));
        mountain.push_back(Triangle(Vector(175,0,360),Vector(175,0,345),Vector(182,200,352)));
        Terrain peak;peak.assign(mountain);const Plan blockedEntry=Solve(deck,peak,300);Check(blockedEntry.result==SAFE_MOORING && blockedEntry.boardingFailure==DECK_BURIED,"buried entry does not fall back to safe main-deck mooring");
        float moved[16];for(unsigned int i=0;i<16;++i) moved[i]=identity[i];
        const double yaw=0.7;moved[0]=static_cast<float>(cos(yaw));moved[2]=static_cast<float>(-sin(yaw));
        moved[8]=static_cast<float>(sin(yaw));moved[10]=static_cast<float>(cos(yaw));moved[12]=-2000;moved[13]=50;moved[14]=2000;
        Deck shifted;Check(Extract(NativeDeckFixture::Mesh(),moved,shifted),"world transformed native instance rejected");
        Check(fabs(shifted.entries[0].point.y-deck.entries[0].point.y-500)<1e-4,"Havok/world scale or origin is wrong");
        moved[5]=0.9f;Check(!Extract(NativeDeckFixture::Mesh(),moved,shifted),"tilted/scaled instance accepted for level descent");
        // Large terrain grid: a short local query must test nearby triangles,
        // not all triangles or every deck/terrain Cartesian pair.
        std::vector<Triangle> grid;
        for(int x=0;x<64;++x) for(int z=0;z<64;++z)
        {
            const Vector p(x*10,0,z*10);grid.push_back(Triangle(p,p+Vector(10,0,0),p+Vector(10,0,10)));
            grid.push_back(Triangle(p,p+Vector(10,0,10),p+Vector(0,0,10)));
        }
        Terrain large;large.assign(grid);unsigned int tested=0;
        Check(large.minimumGap(Triangle(Vector(301,10,301),Vector(302,10,301),Vector(301,10,302)),minimum,tested) &&
            minimum==10 && tested<32,"landing clearance scans all 8192 terrain triangles");
        const Plan flatPlan=Solve(deck,flat,300);
        for(int multiplier=1;multiplier<=5;multiplier+=2)
        {
            DeckCruise::Controller controller;DeckCruise::Clock clock;Vector position(0,300,0);
            Check(controller.setAltitude(position,flatPlan.rootY,12,true),"landing height rejected by real flight controller");
            for(unsigned int frame=0;frame<3000 && controller.active();++frame)
            {
                clock.begin(1.0/30,multiplier,false);
                for(;;)
                {
                    const double dt=DeckCruise::SafeStep(controller.actualSpeed(),0,400);if(!clock.take(dt)) break;
                    const double before=position.y;controller.tick(dt,false,position);
                    Check(position.y>=flatPlan.rootY-1e-8 && position.y<=before && fabs(position.y-before)<=12*dt+1e-8,"landing controller exceeds proved vertical corridor");
                    Check(deck.entries[flatPlan.entry].point.y+position.y-300>=FLOOR_GAP-1e-8,"ladder penetrates proved terrain during descent");
                }
            }
            Check(!controller.active() && fabs(position.y-flatPlan.rootY)<0.001,"landing never reaches entry contact at game speed");
        }
        std::puts("PASS LandingGeometry: actual native stair entry, exact edge-crossing gap, rough-site local boarding vs wide relief, interior peak rejection, rigid world transform and 8192-triangle bounded spatial queries");return 0;
    }
    catch(const std::exception& e) { std::printf("FAIL LandingGeometry: %s\n",e.what());return 1; }
}
