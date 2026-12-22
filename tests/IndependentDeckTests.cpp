// SPDX-License-Identifier: GPL-3.0-or-later
#include "IndependentDeck.h"
#include "fixtures/NativeDeck021.h"
#include <cstdio>
#include <fstream>
#include <stdexcept>
using namespace DeckGeometryDiagnostics;
using namespace IndependentDeck;
void Check(bool v,const char* message) { if(!v) throw std::runtime_error(message); }
static void ReplayBarracks(const char* path,bool sky=false)
{
    std::ifstream input(path);
    std::string line;
    std::vector<Point4> vertices;
    std::vector<Face> faces;
    std::vector<Edge> edges;
    std::vector<Vector> points;
    Vector origin;
    while(std::getline(input,line))
    {
        std::istringstream row(line);
        std::string hash,key;
        int i;
        if(!(row>>hash>>key) || hash!="#") continue;
        if(key=="raw_origin") row>>origin.x>>origin.y>>origin.z;
        if(key=="raw_vertex")
        {
            Point4 v;row>>i>>v.values[0]>>v.values[1]>>v.values[2]>>v.values[3];vertices.push_back(v);
        }
        if(key=="raw_face")
        {
            Face f;row>>i>>f.startEdge>>f.startUserEdge>>f.edgeCount>>f.userEdgeCount>>f.cluster;
            faces.push_back(f);
        }
        if(key=="raw_edge")
        {
            Edge e;row>>i>>e.a>>e.b>>e.oppositeEdge>>e.oppositeFace>>e.flags>>e.userCost;edges.push_back(e);
        }
        if(key=="sample") { Vector p;row>>i>>p.x>>p.y>>p.z;points.push_back(p); }
        Check(!row.fail(),"barracks fixture parse");
    }
    Check(points.size()==9 && (sky?(vertices.size()==806 && faces.size()==236 && edges.size()==1231):
            (vertices.size()==619 && faces.size()==187 && edges.size()==972)),"navigation arrays");
    DeckGeometryDiagnostics::Mesh native={0};
    native.vertices.data=&vertices[0];native.vertices.count=native.vertices.capacityAndFlags=static_cast<int>(vertices.size());
    native.faces.data=&faces[0];native.faces.count=native.faces.capacityAndFlags=static_cast<int>(faces.size());
    native.edges.data=&edges[0];native.edges.count=native.edges.capacityAndFlags=static_cast<int>(edges.size());
    IndependentDeck::Mesh mesh;
    Check(Copy(native,origin,mesh),"barracks topology");
    const Result before=Analyse(mesh,points);
    if(sky)
    {
        Check(before.covered==8 && before.faces[8]<0,"4634 old preflight");
        std::vector<Footprint> houses;
        houses.push_back(Footprint(Vector(178.20,16,247.12),Vector(120,72,120)));
        houses.push_back(Footprint(Vector(-198.39,16,-209.04),Vector(120,72,120)));
        Check(ResampleOccupied(mesh,houses,points,before,true)==1 && Analyse(mesh,points).complete(),"4634 house perimeter");
        std::printf("PASS 4634 original grid 8/9 -> 9/9, probe %.2f %.2f\n",points[8].x,points[8].z);
        return;
    }
    Check(before.covered==7 && before.faces[5]<0 && before.faces[8]<0,"original 7/9 failure");
    std::vector<Footprint> obstacles;
    Check(!ResampleOccupied(mesh,obstacles,points,before),"no buildings, no relocation");
    // Barracks collision bounds from the corresponding generation pass.
    obstacles.push_back(Footprint(Vector(237,30,133),Vector(337,91,273)));
    Check(ResampleOccupied(mesh,obstacles,points,before)==2 && Analyse(mesh,points).complete(),"barracks reconnect");
    std::printf("PASS barracks 7/9 -> 9/9, probes (%.2f %.2f) (%.2f %.2f)\n",points[5].x,points[5].z,points[8].x,points[8].z);
}
int main(int argc,char** argv)
{
    try
    {
        if(argc>=2) ReplayBarracks(argv[1]);
        if(argc==3) ReplayBarracks(argv[2],true);
        Point4 vertices[4]={{{0,5,0,0}},{{1,5,0,0}},{{1,5,1,0}},{{0,5,1,0}}};
        Face faces[2]={{0,-1,3,0,0},{3,-1,3,0,0}};
        Edge edges[6]={{0,1,-1,-1,0,0},{1,2,-1,-1,0,0},{2,0,3,1,0,0},
            {0,2,2,0,0,0},{2,3,-1,-1,0,0},{3,0,-1,-1,0,0}};
        DeckGeometryDiagnostics::Mesh native={0};
        native.vertices.data=vertices; native.vertices.count=native.vertices.capacityAndFlags=4;
        native.faces.data=faces; native.faces.count=native.faces.capacityAndFlags=2;
        native.edges.data=edges; native.edges.count=native.edges.capacityAndFlags=6;
        IndependentDeck::Mesh mesh;
        const Vector origin(-30995,1785,13820);
        Check(Copy(native,origin,mesh),"copy reciprocal native mesh topology");
        std::vector<Vector> points; points.push_back(origin+Vector(8,50,2)); points.push_back(origin+Vector(2,50,8));
        Result r=Analyse(mesh,points);
        Check(r.complete() && r.covered==2 && r.components==1,"both sides of original zone boundary connected in one independent mesh");
        Check(mesh.polygons[0].vertices[0].y==1835,"native XYZ conversion keeps Y as height");
        edges[2].oppositeEdge=edges[2].oppositeFace=edges[3].oppositeEdge=edges[3].oppositeFace=-1;
        Check(Copy(native,origin,mesh),"disconnected polygons copy without inventing adjacency");
        r=Analyse(mesh,points); Check(!r.complete() && r.covered==2 && r.components==2,"coverage alone must not count as connectivity");
        points.push_back(origin+Vector(20,50,20)); r=Analyse(mesh,points);
        Check(!r.complete() && r.covered==2 && r.faces[2]==-1,"missing physical sample fails complete preflight");
        std::vector<Footprint> occupied(1,Footprint(origin+Vector(20,50,20),Vector(10,10,10)));
        Check(ResampleOccupied(mesh,occupied,points,r)==0 && !Analyse(mesh,points).complete(),
            "disconnected regions cannot be hidden by probe relocation");
        Check(Locate(mesh,origin+Vector(8,0,2))==-1,"ground below an elevated deck cannot match its polygon");
        edges[0].b=3; Check(!Copy(native,origin,mesh) && mesh.polygons.empty(),"broken polygon loops rejected and previous copy cleared");
        edges[0].b=1; edges[2].oppositeFace=0x400001; edges[2].oppositeEdge=3;
        Check(!Copy(native,origin,mesh),"external face keys cannot silently masquerade as local adjacency");
        edges[2].oppositeFace=1; edges[2].oppositeEdge=3;
        Check(!Copy(native,origin,mesh),"one-way native links fail reciprocal validation");
        std::string reason;
        Check(!Copy(native,origin,mesh,&reason) && reason.find("nonreciprocal-link face=0 edge=2")!=std::string::npos,
            "a failed native link identifies the exact check, face and edge");
        Check(CopyGeometry(native,origin,mesh,&reason) && reason.empty(),"valid surfaces survive an unconfirmed native link");
        r=Analyse(mesh,points,false);
        Check(r.valid && r.covered==2 && !r.topologyVerified && !r.complete() && r.components==0 && r.groups[0]==-1,
            "surface-only coverage never certifies connectivity or a connected component");
        std::ostringstream raw;
        Check(Snapshot(native,origin,raw) && raw.str().find("# raw_edge 2 2 0 3 1 0 0")!=std::string::npos &&
            raw.str().find("# raw_face 1 3 -1 3 0 0")!=std::string::npos &&
            raw.str().find("# raw_vertex 3 0 5 1 0")!=std::string::npos,
            "raw values remain available even when the topology parser rejects them");
        edges[3].oppositeFace=0; edges[3].oppositeEdge=2;
        Point4 splitVertices[6]={vertices[0],vertices[1],vertices[2],vertices[3],vertices[0],vertices[2]};
        native.vertices.data=splitVertices; native.vertices.count=native.vertices.capacityAndFlags=6;
        edges[3].a=4; edges[3].b=5; edges[4].a=5; edges[5].b=4;
        LinkMetrics metrics;
        Check(Copy(native,origin,mesh,&reason,&metrics) && metrics.directedLinks==2 && metrics.splitVertexLinks==2,
            "explicit reciprocal native portals allow duplicated seam vertex IDs");
        Check(Analyse(mesh,points).components==1,"duplicate seam vertices do not disconnect native linked faces");
        edges[3].oppositeEdge=-1;
        Check(!Copy(native,origin,mesh,&reason,&metrics) && metrics.directedLinks==0 && reason.find("nonreciprocal-link")!=std::string::npos,
            "split vertices never bypass reciprocal validation and failed metrics stay empty");
        edges[0].b=3;
        Check(!CopyGeometry(native,origin,mesh,&reason) && mesh.polygons.empty() && reason.find("polygon-loop")!=std::string::npos,
            "surface copy still rejects broken polygon geometry");
        std::vector<Point4> largeVertices(4100,vertices[0]);
        native.vertices.data=&largeVertices[0]; native.vertices.count=native.vertices.capacityAndFlags=4100;
        raw.str(""); raw.clear();
        Check(!Snapshot(native,origin,raw) && raw.str().find("# raw_snapshot full=0 vertices=4100")!=std::string::npos &&
            raw.str().find("# raw_vertex 4095 ")!=std::string::npos && raw.str().find("# raw_vertex 4096 ")==std::string::npos,
            "large snapshots are bounded and explicitly marked incomplete");
        // Real, complete native output: flat deck, ramp and small step seams.
        DeckGeometryDiagnostics::Mesh actual=NativeDeckFixture::Mesh();
        std::vector<Vector> actualPoints=NativeDeckFixture::Samples();
        Check(Copy(actual,NativeDeckFixture::Origin(),mesh,&reason,&metrics),"real 0.0.21 native output parses with reciprocal portal links");
        r=Analyse(mesh,actualPoints);
        Check(r.complete() && r.covered==17 && r.components==1 && mesh.polygons.size()==14,
            "real native deck/ramp fixture covers 17/17 samples in a single native component");
        Check(metrics.directedLinks==38 && metrics.splitVertexLinks==18 &&
            fabs(metrics.maxVerticalGap-0.55624)<0.00001 && fabs(metrics.maxHorizontalGap-0.019243)<0.00001,
            "real portal metrics retain native step/seam distances instead of demanding vertex identity");
        const Vector shift(100,50,-90);
        for(size_t i=0;i<actualPoints.size();++i) actualPoints[i]=actualPoints[i]+shift;
        Check(Copy(actual,NativeDeckFixture::Origin()+shift,mesh) && Analyse(mesh,actualPoints).complete(),
            "captured native geometry remains invariant under a common coordinate translation");
        const int rampLinks[]={5,42,32,37};
        for(int i=0;i<4;++i) NativeDeckFixture::edges[rampLinks[i]].oppositeEdge=NativeDeckFixture::edges[rampLinks[i]].oppositeFace=-1;
        Check(Copy(actual,NativeDeckFixture::Origin()+shift,mesh),"removed native portals remain boundaries without invented proximity links");
        r=Analyse(mesh,actualPoints);
        Check(!r.complete() && r.covered==17 && r.components==2,
            "real ramp disconnected from deck fails connectivity despite complete coverage and matching seam coordinates");
        // PruneSteepSidePortals: 1) Severs bogus cliff shortcut when flush stair entrance preserves connectivity.
        {
            Point4 cv[10]={
                {{0,8.6f,0,0}}, {{2,8.6f,0,0}}, {{2,8.6f,2,0}}, {{0,8.6f,2,0}},
                {{0,8.6f,4,0}}, {{2,8.6f,4,0}},
                {{2,8.58f,4,0}}, {{2,8.58f,2,0}}, {{2,7.70f,0,0}}, {{4,6.4f,0,0}}
            };
            Face cf[3]={{0,-1,4,0,0},{4,-1,4,0,0},{8,-1,4,0,0}};
            Edge ce[12]={
                {0,1,-1,-1,0,0}, {1,2,9,2,0,0}, {2,3,4,1,0,0}, {3,0,-1,-1,0,0},
                {3,2,2,0,0,0}, {2,5,8,2,0,0}, {5,4,-1,-1,0,0}, {4,3,-1,-1,0,0},
                {6,7,5,1,0,0}, {7,8,1,0,0,0}, {8,9,-1,-1,0,0}, {9,6,-1,-1,0,0}
            };
            DeckGeometryDiagnostics::Mesh stairNative={0};
            stairNative.vertices.data=cv; stairNative.vertices.count=stairNative.vertices.capacityAndFlags=10;
            stairNative.faces.data=cf; stairNative.faces.count=stairNative.faces.capacityAndFlags=3;
            stairNative.edges.data=ce; stairNative.edges.count=stairNative.edges.capacityAndFlags=12;
            const PruneMetrics pm=PruneSteepSidePortals(stairNative);
            Check(pm.candidates==1 && pm.pruned==1,"steep stair cliff shortcut identified and pruned when flush entrance preserves connectivity");
            Check(ce[1].oppositeFace==-1 && ce[1].oppositeEdge==-1 && ce[9].oppositeFace==-1 && ce[9].oppositeEdge==-1,"cliff edge endpoints cleanly unlinked on both sides");
            Check(ce[5].oppositeFace==2 && ce[8].oppositeFace==1,"flush stair entrance portal preserved");
            std::vector<Vector> sp; sp.push_back(Vector(10,86,10)); sp.push_back(Vector(10,86,30)); sp.push_back(Vector(25,80,20));
            Check(Copy(stairNative,Vector(0,0,0),mesh) && Analyse(mesh,sp).components==1,"pruned stair mesh remains single connected component");
            // 2) Bridge-only steep edge (disconnecting face 1 from face 2) must NOT be pruned.
            ce[1].oppositeEdge=9; ce[1].oppositeFace=2;
            ce[9].oppositeEdge=1; ce[9].oppositeFace=0;
            ce[5].oppositeEdge=-1; ce[5].oppositeFace=-1;
            ce[8].oppositeEdge=-1; ce[8].oppositeFace=-1;
            const PruneMetrics bridgePm=PruneSteepSidePortals(stairNative);
            Check(bridgePm.candidates==1 && bridgePm.pruned==0,"sole bridge steep edge never pruned to avoid splitting navmesh");
            Check(ce[1].oppositeFace==2 && ce[9].oppositeFace==0,"bridge edge stays intact");
            // 3) Flat doorway step (both faces flat spanY < 3.0) with vertical gap > 2.5 must NOT be pruned.
            Point4 dv[8]={
                {{0,1.6f,0,0}}, {{2,1.6f,0,0}}, {{2,1.6f,2,0}}, {{0,1.6f,2,0}},
                {{2,2.05f,0,0}}, {{4,2.05f,0,0}}, {{4,2.05f,2,0}}, {{2,2.05f,2,0}}
            };
            Face df[2]={{0,-1,4,0,0},{4,-1,4,0,0}};
            Edge de[8]={
                {0,1,-1,-1,0,0}, {1,2,7,1,0,0}, {2,3,-1,-1,0,0}, {3,0,-1,-1,0,0},
                {4,5,-1,-1,0,0}, {5,6,-1,-1,0,0}, {6,7,-1,-1,0,0}, {7,4,1,0,0,0}
            };
            DeckGeometryDiagnostics::Mesh doorNative={0};
            doorNative.vertices.data=dv; doorNative.vertices.count=doorNative.vertices.capacityAndFlags=8;
            doorNative.faces.data=df; doorNative.faces.count=doorNative.faces.capacityAndFlags=2;
            doorNative.edges.data=de; doorNative.edges.count=doorNative.edges.capacityAndFlags=8;
            const PruneMetrics doorPm=PruneSteepSidePortals(doorNative);
            Check(doorPm.candidates==0 && doorPm.pruned==0,"flat doorway threshold unaffected by steep side portal pruning");
            // 4) Low 3.5-world-unit deck curb on sloped face must NOT be pruned (< 8.0 threshold).
            ce[1].oppositeEdge=9; ce[1].oppositeFace=2;
            ce[9].oppositeEdge=1; ce[9].oppositeFace=0;
            ce[5].oppositeEdge=8; ce[5].oppositeFace=2;
            ce[8].oppositeEdge=5; ce[8].oppositeFace=1;
            cv[8].values[1]=8.25f;
            const PruneMetrics curbPm=PruneSteepSidePortals(stairNative);
            Check(curbPm.candidates==0 && curbPm.pruned==0,"low 3.5-world-unit step curb preserved by default pruning thresholds");
        }
        // PruneBuildingPartitionedProbes: building-trapped deck pockets vs half-split / empty deck / too few samples.
        {
            IndependentDeck::Mesh pmMesh;
            for(int q=0;q<10;++q)
            {
                Polygon poly;
                const double x0=q*10.0;
                poly.vertices.push_back(Vector(x0,16.0,0.0));
                poly.vertices.push_back(Vector(x0+10.0,16.0,0.0));
                poly.vertices.push_back(Vector(x0+10.0,16.0,10.0));
                poly.vertices.push_back(Vector(x0,16.0,10.0));
                if(q>0) poly.neighbours.push_back(q-1);
                if(q<9) poly.neighbours.push_back(q+1);
                pmMesh.polygons.push_back(poly);
            }
            for(int p=0;p<2;++p)
            {
                Polygon pocket;
                const double x0=200.0+p*30.0;
                pocket.vertices.push_back(Vector(x0,16.0,0.0));
                pocket.vertices.push_back(Vector(x0+10.0,16.0,0.0));
                pocket.vertices.push_back(Vector(x0+10.0,16.0,10.0));
                pocket.vertices.push_back(Vector(x0,16.0,10.0));
                pmMesh.polygons.push_back(pocket);
            }
            std::vector<Vector> baseSamples;
            std::vector<int> baseCells;
            for(int s=0;s<6;++s) { baseSamples.push_back(Vector(s*10.0+5.0,16.0,5.0)); baseCells.push_back(s); }
            baseSamples.push_back(Vector(205.0,16.0,5.0)); baseCells.push_back(10);
            baseSamples.push_back(Vector(235.0,16.0,5.0)); baseCells.push_back(11);
            baseSamples.push_back(Vector(400.0,16.0,5.0)); baseCells.push_back(12); // uncovered
            const Result initRes=Analyse(pmMesh,baseSamples);
            Check(!initRes.complete() && initRes.components==3 && initRes.covered==8,"initial partitioned mesh expected to fail preflight");

            // Empty buildings list must never prune disconnected components.
            std::vector<Footprint> noBuildings;
            std::vector<Vector> sCopy=baseSamples; std::vector<int> cCopy=baseCells;
            Check(PruneBuildingPartitionedProbes(pmMesh,noBuildings,sCopy,&cCopy,initRes)==0 && sCopy.size()==9,
                "empty deck never suppresses disconnected pockets");

            // With buildings present, dominant component (>=50% polys, >=4 samples, pockets <=1/3) succeeds.
            std::vector<Footprint> buildings;
            buildings.push_back(Footprint(Vector(50.0,16.0,5.0),Vector(20.0,20.0,20.0)));
            sCopy=baseSamples; cCopy=baseCells;
            size_t primaryFaces=0; int primaryGroup=-1;
            const size_t dropped=PruneBuildingPartitionedProbes(pmMesh,buildings,sCopy,&cCopy,initRes,&primaryFaces,&primaryGroup);
            const Result afterRes=Analyse(pmMesh,sCopy);
            Check(dropped==3 && sCopy.size()==6 && cCopy.size()==6 && primaryFaces==10 && primaryGroup==0 &&
                cCopy[0]==0 && cCopy[5]==5 && afterRes.complete() && afterRes.components==1 && afterRes.covered==6,
                "building-partitioned deck pockets pruned cleanly to primary walkable deck");

            // Too few primary samples (<4) rejected.
            std::vector<Vector> fewSamples;
            fewSamples.push_back(Vector(5.0,16.0,5.0));
            fewSamples.push_back(Vector(15.0,16.0,5.0));
            fewSamples.push_back(Vector(25.0,16.0,5.0));
            fewSamples.push_back(Vector(205.0,16.0,5.0));
            const Result fewRes=Analyse(pmMesh,fewSamples);
            Check(PruneBuildingPartitionedProbes(pmMesh,buildings,fewSamples,NULL,fewRes)==0,
                "primary component with <4 samples must not bypass preflight");

            // 50/50 split mesh (6 vs 6 polys, 4 vs 4 samples) must be rejected.
            IndependentDeck::Mesh splitMesh;
            for(int h=0;h<2;++h) for(int q=0;q<6;++q)
            {
                Polygon poly;
                const double x0=h*100.0+q*10.0;
                poly.vertices.push_back(Vector(x0,16.0,0.0));
                poly.vertices.push_back(Vector(x0+10.0,16.0,0.0));
                poly.vertices.push_back(Vector(x0+10.0,16.0,10.0));
                poly.vertices.push_back(Vector(x0,16.0,10.0));
                if(q>0) poly.neighbours.push_back(h*6+q-1);
                if(q<5) poly.neighbours.push_back(h*6+q+1);
                splitMesh.polygons.push_back(poly);
            }
            std::vector<Vector> splitSamples;
            for(int s=0;s<4;++s) splitSamples.push_back(Vector(s*10.0+5.0,16.0,5.0));
            for(int s=0;s<4;++s) splitSamples.push_back(Vector(100.0+s*10.0+5.0,16.0,5.0));
            const Result splitRes=Analyse(splitMesh,splitSamples);
            Check(PruneBuildingPartitionedProbes(splitMesh,buildings,splitSamples,NULL,splitRes)==0,
                "50/50 split navmesh must not be bypassed");
        }
        // ComputeFaceComponents unit tests
        {
            IndependentDeck::Mesh ccMesh;
            for(int q=0;q<4;++q)
            {
                Polygon poly;
                const double x0=q*10.0;
                poly.vertices.push_back(Vector(x0,16.0,0.0));
                poly.vertices.push_back(Vector(x0+10.0,16.0,0.0));
                poly.vertices.push_back(Vector(x0+10.0,16.0,10.0));
                poly.vertices.push_back(Vector(x0,16.0,10.0));
                ccMesh.polygons.push_back(poly);
            }
            // Faces 0, 1, 2 form main connected component; face 3 is disconnected pocket.
            ccMesh.polygons[0].neighbours.push_back(1);
            ccMesh.polygons[1].neighbours.push_back(0);
            ccMesh.polygons[1].neighbours.push_back(2);
            ccMesh.polygons[2].neighbours.push_back(1);
            std::vector<int> comps;
            Check(ComputeFaceComponents(ccMesh,comps) && comps.size()==4,
                "ComputeFaceComponents computes 1:1 polygon component IDs");
            Check(comps[0]==comps[1] && comps[1]==comps[2] && comps[0]!=comps[3],
                "ComputeFaceComponents distinguishes connected deck from disconnected pocket");
            IndependentDeck::Mesh emptyMesh;
            Check(!ComputeFaceComponents(emptyMesh,comps) && comps.empty(),
                "ComputeFaceComponents rejects empty mesh");
            ccMesh.polygons[3].neighbours.push_back(99);
            Check(!ComputeFaceComponents(ccMesh,comps),
                "ComputeFaceComponents rejects out-of-range neighbour");
        }
        std::puts("PASS: real 56-vertex/14-face/77-edge native fixture, 17/17 coverage, reciprocal split-vertex/height-step portals, removed ramp links, translation invariance, exact rejection details, bounded raw diagnostics, and steep stair cliff pruning.");
        return 0;
    }
    catch(const std::exception& e) { std::fprintf(stderr,"FAIL: %s\n",e.what()); return 1; }
}
