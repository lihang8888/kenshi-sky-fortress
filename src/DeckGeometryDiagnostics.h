// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "TransientSeeds.h"
#include <cstddef>

namespace DeckGeometryDiagnostics
{
    using MovementControls::Vector;
    using TransientSeeds::Point4;
    template<class T> struct Array { const T* data; int count, capacityAndFlags; };
    struct Triangle { int a,b,c,material; };
    struct Geometry
    {
        char referencedObject[16];
        Array<Point4> vertices;
        Array<Triangle> triangles;
    };
    struct Face
    {
        int startEdge, startUserEdge;
        unsigned short edgeCount, userEdgeCount;
        int cluster;
    };
    struct Edge { int a,b,oppositeEdge,oppositeFace; unsigned short flags,userCost; };
    struct Mesh
    {
        char referencedObject[16];
        Array<Face> faces;
        Array<Edge> edges;
        Array<Point4> vertices;
    };
    static_assert(sizeof(Point4)==16 && sizeof(Triangle)==16 && sizeof(Face)==16 && sizeof(Edge)==20,"native element strides");
    static_assert(offsetof(Geometry,vertices)==0x10 && offsetof(Geometry,triangles)==0x20,"native geometry arrays");
    static_assert(offsetof(Mesh,faces)==0x10 && offsetof(Mesh,edges)==0x20 && offsetof(Mesh,vertices)==0x30,"native mesh arrays");

    template<class T> bool Valid(const Array<T>& a)
    {
        const int capacity=a.capacityAndFlags & 0x3FFFFFFF;
        return a.count>=0 && a.count<=2000000 && capacity>=a.count && (!a.count || a.data);
    }
    inline Vector Position(const Point4& p) { return Vector(p.values[0],p.values[1],p.values[2]); }
    struct Sample
    {
        int intersections, nearCount, positive, negative, invalid, material0, material1, otherMaterial;
        double height, gap;
        Sample() : intersections(0),nearCount(0),positive(0),negative(0),invalid(0),material0(0),
            material1(0),otherMaterial(0),height(0),gap(DBL_MAX) {}
    };
    // Vertical intersection in Havok's local X/Z plane (Y is height).
    // Merely an input-surface measurement; it does not classify walkability.
    inline void Accumulate(const Vector& a,const Vector& b,const Vector& c,
        const Vector& p,int material,Sample& out)
    {
        if (!a.finite() || !b.finite() || !c.finite() || !p.finite()) { ++out.invalid; return; }
        const Vector u=b-a,v=c-a;
        const double determinant=u.x*v.z-u.z*v.x;
        if (fabs(determinant)<1e-10) return;
        const double x=p.x-a.x,z=p.z-a.z;
        const double s=(x*v.z-z*v.x)/determinant,t=(u.x*z-u.z*x)/determinant;
        if (s < -1e-6 || t < -1e-6 || s+t > 1.000001) return;
        const double height=a.y+s*u.y+t*v.y,gap=fabs(height-p.y);
        ++out.intersections;
        if (gap<out.gap) { out.gap=gap; out.height=height; }
        if (gap>0.2) return; // 2 world units, same radius as destination probing.
        ++out.nearCount;
        if (determinant<0) ++out.positive; else ++out.negative;
        if (material==0) ++out.material0; else if(material==1) ++out.material1; else ++out.otherMaterial;
    }
    inline bool Index(int i,int count) { return i>=0 && i<count; }
    inline Sample Scan(const Geometry& g,const Vector& p,int firstTriangle=0)
    {
        Sample result;
        if (!Valid(g.vertices) || !Valid(g.triangles) || firstTriangle<0 || firstTriangle>g.triangles.count)
        { ++result.invalid; return result; }
        for(int i=firstTriangle;i<g.triangles.count;++i)
        {
            const Triangle& t=g.triangles.data[i];
            if (!Index(t.a,g.vertices.count) || !Index(t.b,g.vertices.count) || !Index(t.c,g.vertices.count))
            { ++result.invalid; continue; }
            Accumulate(Position(g.vertices.data[t.a]),Position(g.vertices.data[t.b]),Position(g.vertices.data[t.c]),p,t.material,result);
        }
        return result;
    }
    inline Sample Scan(const Mesh& mesh,const Vector& p)
    {
        Sample result;
        if (!Valid(mesh.vertices) || !Valid(mesh.faces) || !Valid(mesh.edges)) { ++result.invalid; return result; }
        for(int i=0;i<mesh.faces.count;++i)
        {
            const Face& f=mesh.faces.data[i];
            if (f.edgeCount<3 || f.edgeCount>64 || f.startEdge<0 || f.startEdge>mesh.edges.count-f.edgeCount)
            { ++result.invalid; continue; }
            const int a=mesh.edges.data[f.startEdge].a;
            if (!Index(a,mesh.vertices.count)) { ++result.invalid; continue; }
            for(int j=1;j+1<f.edgeCount;++j)
            {
                const int b=mesh.edges.data[f.startEdge+j].a,c=mesh.edges.data[f.startEdge+j+1].a;
                if (!Index(b,mesh.vertices.count) || !Index(c,mesh.vertices.count)) { ++result.invalid; continue; }
                Accumulate(Position(mesh.vertices.data[a]),Position(mesh.vertices.data[b]),Position(mesh.vertices.data[c]),p,0,result);
            }
        }
        return result;
    }
}
