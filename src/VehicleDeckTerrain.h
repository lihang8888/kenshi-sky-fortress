// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "LandingGeometry.h"
namespace VehicleDeckTerrain
{
    using MovementControls::Vector;
    inline bool Reference(const std::vector<LandingGeometry::Triangle>& floors,Vector& point)
    {
        double largest=0;bool found=false;
        for(size_t i=0;i<floors.size();++i)
        {
            if(!LandingGeometry::Valid(floors[i])) return false;
            const double area=fabs(LandingGeometry::Area(floors[i]));
            if(area>largest) { largest=area;point=(floors[i].a+floors[i].b+floors[i].c)*(1.0/3.0);found=true; }
        }
        return found && point.finite();
    }
    // Dedicated empty-platform geometry only. The largest walkable projected
    // plane identifies the load-bearing main deck, not the low stair/footing.
    // Keep every coplanar triangle, including disjoint pieces of that deck.
    inline bool MainDeck(std::vector<LandingGeometry::Triangle>& floors)
    {
        if(floors.empty() || floors.size()>LandingGeometry::FLOOR_LIMIT) return false;
        size_t largest=0;double area=0;
        for(size_t i=0;i<floors.size();++i)
        {
            const double a=fabs(LandingGeometry::Area(floors[i]));
            if(!LandingGeometry::Valid(floors[i])) return false;
            if(a>area) { area=a;largest=i; }
        }
        const LandingGeometry::Triangle plane=floors[largest];
        std::vector<LandingGeometry::Triangle> deck;deck.reserve(floors.size());
        for(size_t i=0;i<floors.size();++i)
        {
            const LandingGeometry::Triangle& t=floors[i];const Vector v[3]={t.a,t.b,t.c};bool same=true;
            for(int j=0;j<3;++j) if(fabs(v[j].y-LandingGeometry::Height(plane,v[j]))>0.5) same=false;
            if(same) deck.push_back(t);
        }
        floors.swap(deck);return !floors.empty();
    }
    // SkyFortress_1000x1200_COL.xml contains an upright 1000 x 1200 slab. Navigation
    // changes with every interior rebuild. The slab and its centre do not.
    inline bool SkyReference(const Vector& root,double w,double x,double y,double z,Vector& point)
    {
        if(!root.finite() || !_finite(w) || !_finite(x) || !_finite(y) || !_finite(z) ||
            fabs(x)+fabs(z)>1e-5 || fabs(w*w+y*y-1)>1e-4) return false;
        point=root+Vector(0,16,0);return point.finite();
    }
    // beginSky sets depth to floorY-root.y, so minimumRoot is the
    // terrain peak plus FLOOR_GAP, independent of the deck reference.
    inline double SkyPeakFromMinimum(double minimum)
    { return minimum-LandingGeometry::FLOOR_GAP; }

    struct Envelope
    {
        LandingGeometry::Bounds deck,captured;
        Vector root,corners[4];double floorY,terrainY,radius,depth;
        Envelope():floorY(DBL_MAX),terrainY(-DBL_MAX),radius(0),depth(0) {}
        bool begin(const std::vector<LandingGeometry::Triangle>& floors,const Vector& origin,double padding=256)
        {
            *this=Envelope();root=origin;if(!root.finite() || floors.empty()) return false;
            for(size_t i=0;i<floors.size();++i)
            {
                const Vector v[3]={floors[i].a,floors[i].b,floors[i].c};
                for(int j=0;j<3;++j)
                {
                    if(!v[j].finite()) return false;deck.add(v[j]);floorY=(std::min)(floorY,v[j].y);
                    const Vector d(v[j].x-root.x,0,v[j].z-root.z);radius=(std::max)(radius,std::sqrt(d.dot(d)));
                }
            }
            corners[0]=Vector(deck.x0,0,deck.z0);corners[1]=Vector(deck.x0,0,deck.z1);
            corners[2]=Vector(deck.x1,0,deck.z0);corners[3]=Vector(deck.x1,0,deck.z1);
            return finish(padding);
        }
        bool beginSky(const Vector& origin,double w,double x,double y,double z,Vector& reference)
        {
            *this=Envelope();root=origin;
            if(!SkyReference(root,w,x,y,z,reference)) return false;
            floorY=reference.y;depth=floorY-root.y; // Full solid slab, down to root Y.
            const double angle=2*atan2(y,w),c=cos(angle),s=sin(angle);
            radius=sqrt(538.0*538.0+638.0*638.0);
            for(int i=0;i<4;++i)
            {
                const double dx=(i&2)?538.0:-538.0,dz=(i&1)?638.0:-600.0;
                corners[i]=reference+Vector(c*dx+s*dz,0,-s*dx+c*dz);deck.add(corners[i]);
            }
            return finish(480);
        }
        bool finish(double padding)
        {
            captured=deck;captured.x0-=padding;captured.x1+=padding;captured.z0-=padding;captured.z1+=padding;
            return _finite(floorY) && _finite(radius) && radius>0;
        }
        bool sweptBounds(const Vector& current,double yawFromCapture,const Vector& motion,double yawStep,LandingGeometry::Bounds& out) const
        {
            if(!current.finite() || !motion.finite() || !_finite(yawFromCapture) || !_finite(yawStep) ||
                fabs(yawStep)>0.25) return false;
            out=LandingGeometry::Bounds();
            const double c=cos(yawFromCapture),s=sin(yawFromCapture),arc=radius*fabs(yawStep)+0.1;

            for(int i=0;i<4;++i)
            {
                const double x=corners[i].x-root.x,z=corners[i].z-root.z;
                const Vector p(current.x+c*x+s*z,0,current.z-s*x+c*z);
                out.add(Vector(p.x+(std::min)(0.0,motion.x)-arc,0,p.z+(std::min)(0.0,motion.z)-arc));
                out.add(Vector(p.x+(std::max)(0.0,motion.x)+arc,0,p.z+(std::max)(0.0,motion.z)+arc));
            }
            return out.x0>=captured.x0 && out.x1<=captured.x1 && out.z0>=captured.z0 && out.z1<=captured.z1;
        }
        double minimumRoot(double peak) const
        { return root.y+peak+LandingGeometry::FLOOR_GAP-floorY+depth; }
        bool above(const Vector& current,const Vector& motion,double peak) const
        {
            return current.finite() && motion.finite() && _finite(peak) &&
                current.y+(std::min)(0.0,motion.y)>=minimumRoot(peak);
        }
    };
}
