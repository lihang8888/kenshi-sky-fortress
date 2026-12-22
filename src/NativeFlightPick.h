// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "DeckFlightDeferral.h"

// PhysX 2.8.4 x64. Resolve/validate these slots under the physics gate at
// capture. The ray is expressed in the parked scene's world coordinates.
namespace NativeFlightPick
{
    using MovementControls::Vector;
    struct Point { float x,y,z; };
    struct Ray { Point origin,direction; };
    struct Hit
    {
        void* shape;
        Point impact,normal;
        unsigned int face,internalFace;
        float distance,u,v;
        unsigned short material;
        unsigned int flags;
    };
    typedef char CheckLayout[(sizeof(Hit)==64 && sizeof(Ray)==24)?1:-1];
    enum { RAYCAST=0xF0, FLAGS=0x30, GROUP=0x18, BOUNDS=0x20, DISABLED=64 };
    inline Point point(const Vector& p)
    { Point v={float(p.x),float(p.y),float(p.z)};return v; }
    inline Vector vector(const Point& p) { return Vector(p.x,p.y,p.z); }
    inline unsigned short group(void* shape)
    { return reinterpret_cast<unsigned short(*)(void*)>((*reinterpret_cast<void***>(shape))[GROUP/8])(shape); }
    inline bool disabled(void* shape)
    { return reinterpret_cast<int(*)(void*,unsigned int)>((*reinterpret_cast<void***>(shape))[FLAGS/8])(shape,DISABLED)!=0; }
    inline DeckFlightDeferral::PickBox bounds(void* shape)
    {
        struct __declspec(align(16)) Bounds { Point lo,hi; } b;
        reinterpret_cast<void(*)(void*,void*)>((*reinterpret_cast<void***>(shape))[BOUNDS/8])(shape,&b);
        return DeckFlightDeferral::PickBox(vector(b.lo),vector(b.hi));
    }
    inline DeckFlightDeferral::RayHit cast(void* shape,const Vector& origin,const Vector& dir,bool requireNormal=false)
    {
        DeckFlightDeferral::RayHit out;
        Ray ray={point(origin),point(dir)};
        Hit hit={};
        typedef bool (*Cast)(void*,const Ray&,float,unsigned int,Hit&,bool);
        Cast fn=reinterpret_cast<Cast>((*reinterpret_cast<void***>(shape))[RAYCAST/8]);
        // firstHit=false selects the nearest face, including on triangle meshes.
        if(!fn(shape,ray,FLT_MAX,0x16,hit,false) || !(hit.flags&16) ||
           !_finite(hit.distance) || hit.distance<0) return out;
        Vector n=vector(hit.normal);
        const double len=n.dot(n);
        if(requireNormal && (!(hit.flags&4) || !_finite(len) || len<=1e-12)) return out;
        out.hit=true;out.distance=hit.distance;
        out.localNormal=(hit.flags&4) && _finite(len) && len>1e-12 ? n*(1.0/sqrt(len)) : dir*(-1.0);
        return out;
    }
}
