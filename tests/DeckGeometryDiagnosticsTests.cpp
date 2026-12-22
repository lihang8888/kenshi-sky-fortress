// SPDX-License-Identifier: GPL-3.0-or-later
#include "DeckGeometryDiagnostics.h"
#include <cstdio>
#include <stdexcept>
using namespace DeckGeometryDiagnostics;
void Check(bool ok,const char* reason) { if(!ok) throw std::runtime_error(reason); }
Point4 XZPoint(float x,float z,float height) { Point4 p={{x,height,z,0}}; return p; }
int main()
{
    try
    {
        Point4 vertices[]={XZPoint(0,0,175.5f),XZPoint(4,0,175.5f),XZPoint(4,4,175.5f),XZPoint(0,4,175.5f),
            XZPoint(0,0,169.5f),XZPoint(4,0,169.5f),XZPoint(4,4,169.5f)};
        Triangle triangles[]={{4,5,6,0},{0,1,2,1},{0,2,3,1}};
        Geometry g={0};
        g.vertices.data=vertices; g.vertices.count=g.vertices.capacityAndFlags=7;
        g.triangles.data=triangles; g.triangles.count=g.triangles.capacityAndFlags=3;
        Sample input=Scan(g,Vector(1,175.5,2));
        Check(input.nearCount==1 && input.material1==1 && input.gap<0.001,"detect elevated deck triangle at actual foot position");
        Check(Scan(g,Vector(1,176.5,2)).nearCount==0,"nearby ground or lower deck does not prove target surface");
        Check(Scan(g,Vector(8,175.5,8)).intersections==0,"reject a point outside triangle");
        Check(Scan(g,Vector(1,175.5,2),1).nearCount==1,"scan only appended building triangles after terrain prefix");
        Check(Scan(g,Vector(1,2,175.5)).intersections==0,"old XZY conversion misses a known deck and must not be used");
        Sample vertical;
        Accumulate(Vector(0,0,0),Vector(0,0,1),Vector(0,1,0),Vector(0,0,0),0,vertical);
        Check(vertical.intersections==0,"vertical walls are not horizontal deck intersections");
        Sample reverse;
        Accumulate(Vector(0,2,0),Vector(4,2,0),Vector(0,2,4),Vector(1,2,1),0,reverse);
        Check(reverse.nearCount==1 && reverse.negative==1,"report reversed winding without silently treating it as walkable");
        Face face={0,-1,4,0,0};
        Edge edges[]={{0,1,-1,-1,0,0},{1,2,-1,-1,0,0},{2,3,-1,-1,0,0},{3,0,-1,-1,0,0}};
        Mesh mesh={0}; mesh.vertices=g.vertices;
        mesh.faces.data=&face; mesh.faces.count=mesh.faces.capacityAndFlags=1;
        mesh.edges.data=edges; mesh.edges.count=mesh.edges.capacityAndFlags=4;
        Check(Scan(mesh,Vector(1,175.5,2)).nearCount==1,"triangulate generated convex face with native edge strides");
        face.startEdge=3;
        Check(Scan(mesh,Vector(1,175.5,2)).invalid==1,"reject corrupt face edge range before access");
        triangles[1].a=999;
        Check(Scan(g,Vector(1,175.5,2)).invalid==1,"reject invalid triangle vertex index before access");
        g.triangles.count=4;
        Check(Scan(g,Vector()).invalid==1,"reject native count greater than capacity");
        std::puts("PASS: elevated geometry vs ground, triangle boundaries, terrain prefix, vertical walls, winding, generated polygon and invalid index/range checks.");
        return 0;
    }
    catch(const std::exception& e) { std::fprintf(stderr,"FAIL: %s\n",e.what()); return 1; }
}
