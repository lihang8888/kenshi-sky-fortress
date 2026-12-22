// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "DeckCharacterPolicy.h"
namespace DeckGroundCoherence
{
    using MovementControls::Vector;
    // Sky fortress hull only. These bounds select a probe, never grant support.
    inline bool MainDeckProbe(const Vector& feet,const Vector& pivot,double yaw,Vector& top)
    {
        if(!feet.finite() || !pivot.finite() || !_finite(yaw)) return false;
        const Vector d=feet-pivot;
        if(fabs(d.y-16.0)>6.0) return false;
        const double c=std::cos(yaw),s=std::sin(yaw);
        if(fabs(c*d.x-s*d.z)>496.0 || fabs(s*d.x+c*d.z)>596.0) return false;
        top=Vector(feet.x,pivot.y+16.0,feet.z);
        return true;
    }
    inline bool MainDeckHit(bool hit,bool aborted,bool exactOwner,const Vector& physical,const Vector& top)
    {
        return hit && !aborted && exactOwner && physical.finite() && top.finite() &&
            fabs(physical.x-top.x)<=0.25 && fabs(physical.z-top.z)<=0.25 && fabs(physical.y-top.y)<=0.25;
    }
    inline bool MainDeckFace(const Vector& top,const Vector& face)
    {
        const double dx=face.x-top.x,dz=face.z-top.z;
        return top.finite() && face.finite() && fabs(face.y-top.y)<=2.0 && dx*dx+dz*dz<=400.0;
    }
    inline bool Candidate(const Vector& native,const Vector& havok,const Vector& floor)
    {
        if(!native.finite() || !DeckCharacterPolicy::OnSurface(havok,floor)) return false;
        const Vector horizontal(native.x-havok.x,0,native.z-havok.z);
        const Vector edge(havok.x-floor.x,0,havok.z-floor.z);
        return horizontal.dot(horizontal)<=0.0625 && edge.dot(edge)<=0.0625 && fabs(native.y-floor.y)>0.01;
    }
    inline bool Confirmed(bool hit,bool aborted,bool exactOwner,const Vector& physical,const Vector& floor)
    { return hit && !aborted && exactOwner && physical.finite() && floor.finite() &&
        fabs(physical.x-floor.x)<=0.25 && fabs(physical.z-floor.z)<=0.25 && fabs(physical.y-floor.y)<=2; }
}
