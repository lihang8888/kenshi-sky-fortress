// SPDX-License-Identifier: GPL-3.0-or-later
#include "LandingGeometry.h"
#include "DeckCruise.h"
#include <cstdio>
using namespace LandingGeometry;
static void Check(bool b,const char* message) { if(!b) throw std::runtime_error(message); }
static Terrain Ground(double slope)
{
    std::vector<Triangle> ts;
    const Vector a(-100,-100*slope,-100),b(100,-100*slope,-100),c(100,100*slope,100),d(-100,100*slope,100);
    ts.push_back(Triangle(a,b,c));ts.push_back(Triangle(a,c,d));Terrain t;t.assign(ts);return t;
}
static Deck Platform(double y)
{
    Deck d;d.floors.push_back(Triangle(Vector(-10,y,-10),Vector(10,y,-10),Vector(10,y,10)));
    d.floors.push_back(Triangle(Vector(-10,y,-10),Vector(10,y,10),Vector(-10,y,10)));
    Entry e;e.point=Vector(0,y-40,10);e.inside=Vector(0,y-40,9);e.outside=Vector(0,y-40,12.5);
    e.left=Vector(-1,y-40,10);e.right=Vector(1,y-40,10);e.face=0;d.entries.push_back(e);return d;
}
int main()
{
    try
    {
        Deck d=Platform(100);Terrain flat=Ground(0);Plan p=Solve(d,flat,100);
        Check(p.result==ACCEPTED && p.entry==0,"ordinary stair-contact landing lost");
        Terrain slope=Ground(2);p=Solve(d,slope,100);
        Check(p.result==SAFE_MOORING && p.entry==~0U && p.boardingFailure==ENTRY_ROUGH,"rough stair still prohibits safe parking or claims an entrance");
        Check(fabs(p.rootY-20.25)<1e-8,"safe parking not based on entire main deck");
        for(unsigned int speed=1;speed<=5;speed+=2)
        {
            Vector root(0,100,0);DeckCruise::Controller flight;DeckCruise::Clock clock;
            Check(flight.setAltitude(root,p.rootY,12,true),"mooring goal rejected");
            for(int frame=0;frame<1000 && flight.active();++frame)
            {
                clock.begin(1.0/30,speed,false);
                for(;;)
                {
                    const double dt=DeckCruise::SafeStep(flight.actualSpeed(),0,400);if(!clock.take(dt)) break;
                    flight.tick(dt,false,root);
                    for(size_t i=0;i<d.floors.size();++i)
                    {
                        double gap=0;unsigned int tests=0;Check(slope.minimumGap(d.floors[i],gap,tests) &&
                            gap+root.y-100>=FLOOR_GAP-1e-6,"descending main deck penetrates terrain");
                    }
                }
            }
            Check(fabs(root.y-p.rootY)<1e-5 && !flight.active(),"safe mooring fails to arrive at1x/3x/5x");
        }
        Planner retry;retry.begin(d,flat,100);while(!retry.done()) retry.advance(1,1);
        const unsigned int tested=retry.result().triangleTests;retry.excludeEntry(0);while(!retry.done()) retry.advance(1,1);
        Check(retry.result().result==SAFE_MOORING && retry.result().triangleTests==tested,"native entry-path rejection still prevents mooring or re-scans floors");
        d.entries.clear();p=Solve(d,flat,100);Check(p.result==SAFE_MOORING,"missing stairs prevent main-deck mooring");
        // Exercise actual source extraction, not just a manually cleared
        // planner input: no eligible boundary edge must still retain floors.
        {
            DeckGeometryDiagnostics::Face f={0,0,3,0,0};
            DeckGeometryDiagnostics::Edge es[3]={{0,1,-1,-1,0,0},{1,2,-1,-1,0,0},{2,0,-1,-1,0,0}};
            DeckGeometryDiagnostics::Point4 vs[3]={{{0,10,0,0}},{{0.1f,10,0,0}},{{0,10,0.1f,0}}};
            DeckGeometryDiagnostics::Mesh mesh;std::memset(&mesh,0,sizeof(mesh));
            mesh.faces.data=&f;mesh.faces.count=mesh.faces.capacityAndFlags=1;
            mesh.edges.data=es;mesh.edges.count=mesh.edges.capacityAndFlags=3;
            mesh.vertices.data=vs;mesh.vertices.count=mesh.vertices.capacityAndFlags=3;
            const float pose[16]={1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};Deck stairless;
            Check(Extract(mesh,pose,stairless) && stairless.entries.empty() && !stairless.floors.empty(),"source extractor still requires staircase candidate");
            Check(Solve(stairless,flat,100).result==SAFE_MOORING,"extracted stairless deck cannot safely moor");
        }
        Terrain empty;Check(Solve(d,empty,100).result!=SAFE_MOORING,"unknown terrain grants a parking permit");
        std::vector<Triangle> away;away.push_back(Triangle(Vector(50,0,50),Vector(60,0,50),Vector(60,0,60)));
        Terrain missing;missing.assign(away);Check(Solve(d,missing,100).result==NO_TERRAIN,"no floor/terrain overlap grants a permit");
        d=Platform(100);d.floors.push_back(away[0]);Check(Solve(d,Ground(0),100).result!=INVALID,"valid extra deck floor rejected");
        d.floors.push_back(Triangle(Vector(500,0,500),Vector(510,0,500),Vector(510,0,510)));
        Check(Solve(d,Ground(0),100).result==NO_TERRAIN,"one unproven floor hidden by other valid floor overlaps");
        for(int i=0;i<1000;++i)
        {
            const double height=10+i*.37;Deck shifted=Platform(height);p=Solve(shifted,slope,height);
            Check(p.result==SAFE_MOORING && fabs(p.rootY-20.25)<1e-6,"vertical position changes safe terrain target");
        }
        std::puts("PASS SafeMooring: stair rough/missing/path-rejected fallback; full main-deck clearance at1x/3x/5x, no boarding claim, no floor re-scan, unknown terrain rejection and1000 vertical origins");return 0;
    }
    catch(const std::exception& e) { std::printf("FAIL SafeMooring: %s\n",e.what());return 1; }
}
