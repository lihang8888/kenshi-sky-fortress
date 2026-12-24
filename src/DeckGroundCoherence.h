// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "DeckCharacterPolicy.h"
#include "VehicleCollision.h"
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
        if(s*d.x+c*d.z>SkyGunDeck::BowEntry &&
            fabs(fabs(c*d.x-s*d.z)-SkyGunDeck::Offset)<SkyGunDeck::StairHalf) return false;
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

    // Ground resolution can put CharMovement on terrain while Havok still
    // carries the deck elevation at the same XZ, just outside the last face.
    inline bool EdgeDrop(const Vector& nativeFeet,const Vector& havok,bool sealed)
    {
        const Vector d=nativeFeet-havok;
        return sealed && nativeFeet.finite() && havok.finite() &&
            d.y < -12.0 && d.x*d.x+d.z*d.z<=1.0;
    }

    struct EdgeEvidence
    {
        double gap;
        const char* reason;
        EdgeEvidence():gap(-1),reason("invalid_input") {}
    };

    // A face can be flush with the physical lip. At a sub-unit gap the
    // projection of the centre alone has no reliable horizontal normal.
    // Project four points around the body. An interior point on a flat
    // uninterrupted face produces no horizontal correction in any direction.
    template<class Surface>
    bool NearEdgeInward(Surface& surface,const Vector& edge,double radius,Vector& inward)
    {
        const Vector offsets[]={Vector(radius,0,0),Vector(-radius,0,0),
            Vector(0,0,radius),Vector(0,0,-radius)};
        double best=0.25; // squared distance, ignore sub-half-unit jitter
        bool found=false;
        for(int i=0;i<4;++i)
        {
            const Vector q=edge+offsets[i];
            Vector p;unsigned int key=~0U;
            if(!surface.project(q,radius+1.0,p,key) || !p.finite() || fabs(p.y-edge.y)>1.0) continue;
            const Vector correction(p.x-q.x,0,p.z-q.z);
            const double d2=correction.dot(correction);
            if(d2<=best || d2>(radius+0.25)*(radius+0.25) || correction.dot(offsets[i])>=0) continue;
            best=d2;inward=correction*(1.0/sqrt(d2));found=true;
        }
        return found;
    }

    template<class Surface>
    bool Footprint(Surface& surface,const Vector& p,const Vector& a,const Vector& b)
    {
        return surface.supported(p,0) && surface.supported(p-a,1) && surface.supported(p+a,2) &&
               surface.supported(p-b,3) && surface.supported(p+b,4);
    }

    // Query the *current* private world, not a saved polygon index or a hull
    // rectangle. Only use the closest primary edge on the same level. Probe
    // inwards first, then on either side of the normal at a crowded corner.
    template<class Surface>
    bool EdgeLanding(Surface& surface,const Vector& feet,double radius,Vector& landing,unsigned int& face,
        bool belowHull=false,EdgeEvidence* report=NULL)
    {
        EdgeEvidence local;
        EdgeEvidence& detail=report?*report:local;
        detail=EdgeEvidence();
        if(!feet.finite() || !(radius>=4.0 && radius<=8.0)) return false;
        Vector edge;
        detail.reason="no_primary_edge";
        if(!surface.project(feet,36.0,edge,face) || !edge.finite() || fabs(edge.y-feet.y)>3.0) return false;
        Vector inward(edge.x-feet.x,0,edge.z-feet.z);
        detail.gap=sqrt(inward.dot(inward));
        if(detail.gap>36.0) return false;
        if(detail.gap<0.25)
        {
            // Preserve ordinary floor correction on stairs and other levels.
            detail.reason="ordinary_floor";
            if(!belowHull) return false;
            detail.reason="no_boundary";
            if(!NearEdgeInward(surface,edge,radius,inward)) return false;
        }
        else inward=inward*(1.0/detail.gap);
        detail.reason="no_same_level_inset";
        const Vector tangent(-inward.z,0,inward.x);
        static const double fan[]={0.0,1.0,-1.0};
        for(int i=0;i<6;++i)
        {
            const double inset=radius+(i<3?2.0:8.0);
            const Vector q=edge+inward*inset+tangent*(fan[i%3]*inset);
            Vector p;
            unsigned int k=~0U;
            if(!surface.project(q,2.0,p,k) || !p.finite() || fabs(p.y-feet.y)>3.0) continue;
            const Vector err=p-q,step=p-feet;
            if(err.x*err.x+err.z*err.z>1.0 || step.x*step.x+step.z*step.z>44.0*44.0) continue;
            // The centre and all four footprint probes must lie on solid
            // owned geometry on the same layer, with room behind the lip.
            detail.reason="incomplete_support";
            if(!Footprint(surface,p,inward*radius,tangent*radius)) continue;
            detail.reason="verified";
            landing=p;face=k;
            return true;
        }
        return false;
    }

    // A stale upper-storey Y with an invalid face can miss the actual lip.
    // The known gun floor selects a query height only. Recheck navigation and
    // all five physical supports even if the previous repair just succeeded.
    template<class Surface>
    bool GunLanding(Surface& surface,const Vector& nativeFeet,const Vector& h,
        const Vector& pivot,double yaw,bool invalidFace,double radius,Vector& landing,
        unsigned int& face,EdgeEvidence& report)
    {
        if(!pivot.finite() || !_finite(yaw) || !EdgeDrop(nativeFeet,h,true) ||
           !(radius>=4 && radius<=8)) return false;
        const Vector d=h-pivot;
        const double c=cos(yaw),s=sin(yaw),x=c*d.x-s*d.z,z=s*d.x+c*d.z;
        if(!VehicleCollision::OnGunDeck(x,z,12.0)) return false;
        const double floor=pivot.y+(z>0?SkyGunDeck::BowY:SkyGunDeck::AftY);
        if(nativeFeet.y>=floor-96 || h.y<floor-3 || h.y>floor+160) return false;
        const bool stale=h.y>floor+3;
        if(stale && !invalidFace) return false;
        const Vector probe(h.x,floor,h.z);
        if(stale && EdgeLanding(surface,probe,radius,landing,face,true,&report))
        {
            report.reason="gun_edge";
            return true;
        }
        Vector p;unsigned int k=~0U;
        if(!surface.project(probe,2.0,p,k) || !p.finite() || fabs(p.y-floor)>1.0 ||
           fabs(p.x-h.x)>.1 || fabs(p.z-h.z)>.1) return false;
        // A repeated terrain reply at a fully supported interior point
        // must not pull the actor farther in or require a nearby boundary.
        p.x=h.x;p.z=h.z;
        if(!Footprint(surface,p,Vector(c*radius,0,-s*radius),Vector(s*radius,0,c*radius))) return false;
        landing=p;face=k;report.reason="gun_floor";report.gap=0;
        return true;
    }
}
