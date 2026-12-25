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
    // During a step the collision actors already use the proposed ship pose.
    // Use its bow profile to aim the ray, never as evidence of support.
    inline bool BowTop(const Vector& feet,const Vector& pivot,double c,double s,Vector& top)
    {
        if(!feet.finite() || !pivot.finite()) return false;
        const Vector d=feet-pivot;
        const double x=c*d.x-s*d.z,z=s*d.x+c*d.z;
        if(!(z>=SkyGunDeck::BowEntry)) return false;
        double y=SkyGunDeck::BowY;
        if(!VehicleCollision::BowStairY(x,z,y) && !VehicleCollision::OnGunDeck(x,z)) return false;
        if(fabs(y-d.y)>12.0) return false;
        top=Vector(feet.x,pivot.y+y,feet.z);
        return true;
    }

    // A walker above the bow stairs may still be descending while the
    // ground reply already describes the ramp. Only defer a failed step;
    // this cannot grant support, set a height or advance the ship.
    inline bool BowDescent(const Vector& feet,const Vector& actor,const Vector& physical,
                           const Vector& normal,const Vector& nav,bool sameFace)
    {
        using namespace SkyGunDeck;
        if(!feet.finite() || !actor.finite() || !physical.finite() || !normal.finite() || !nav.finite() ||
           feet.z>=BowLanding || feet.y>EntryY+.5 || normal.y<.80 || normal.y>.83 ||
           fabs(normal.x)>.02 || normal.z<=0 || fabs(normal.dot(normal)-1)>.01) return false;
        double y=0;
        if(!VehicleCollision::BowStairY(feet.x,feet.z,y) || feet.y-y<=12) return false;
        const Vector top(feet.x,y,feet.z),d=nav-top,drift=actor-feet;
        if(!MainDeckHit(true,false,true,physical,top) || d.x*d.x+d.z*d.z>4 ||
           drift.x*drift.x+drift.z*drift.z>.25 || drift.y>1 || actor.y<y-1) return false;

        // Preserve the tight floor projection for the original short lag.
        // To extend beyond it, the actor must already be at the ramp. The
        // upper bound comes from this stair's entrance, not a global depth.
        if(feet.y-y>40 && actor.y-y>6) return false;
        if(fabs(d.y)<=3) return true;
        // A simplified nav triangle can sit above the collision plane.
        // Only the live actor on that same face may corroborate the offset.
        return sameFace && d.y>3 && d.y<=6 && actor.y-y<=6 &&
               DeckCharacterPolicy::OnSurface(actor,nav);
    }

    // Flat walkable plate only. Leave clearance from the lip, sockets,
    // transition to the ramp and cutouts even under float rounding.
    inline bool BowPlate(const Vector& local)
    {
        if(!local.finite() || fabs(local.y-SkyGunDeck::BowY)>.5 ||
            local.z<SkyGunDeck::BowRoot+1) return false;
        for(int i=-1;i<=1;++i)
            if(!VehicleCollision::OnGunDeck(local.x+i,local.z+1)) return false;
        return true;
    }
    inline bool BowPlateContact(const Vector& before,const Vector& after,double distance,double normalY)
    {
        const Vector d=after-before;
        return BowPlate(before) && BowPlate(after) && d.dot(d)<.02*.02 &&
            _finite(normalY) && normalY>=.98 && fabs(distance-2)<.025;
    }

    inline bool BowFace(const Vector& top,const Vector& feet,const Vector& nav,bool sameFace=false)
    {
        const Vector d=nav-top;
        // A nav triangle can bridge the foot of the ramp. Keep both heights
        // bounded and require a nearby face on the main connected component.
        if(!nav.finite() || !feet.finite() || !top.finite() || d.x*d.x+d.z*d.z>36 ||
           fabs(top.y-feet.y)>12 || fabs(d.y)>12) return false;
        // On an ascending ramp the navmesh can run slightly above the
        // collision plane. Bound the actual feet-to-floor gap independently.
        // This only permits the exact hull trace, it cannot authorize motion.
        return fabs(nav.y-feet.y)<=12 ||
            (sameFace && top.y>feet.y && d.y>0 && d.y<=2 && d.x*d.x+d.z*d.z<=4);
    }

    // traceFloorHeight's default altitude is a fallback, not a ray limit.
    // A distant anonymous return may trigger another probe, never support.
    struct FloorLayer
    {
        enum Status { Miss, Aborted, Ship, Other };
        int layer;
        Status status;
        unsigned int index,serial;
        float y;
        bool background(double referenceY) const
        {
            return status==Other && !index && !serial && _finite(y) &&
                _finite(referenceY) && y<referenceY-24.0;
        }
        const char* label() const
        {
            return status==Miss?"miss":status==Aborted?"aborted":status==Ship?"ship":"other";
        }
    };
    // A delayed ground reply can leave the native feet high above a
    // descending walker. These tests are specific to a live child ramp.
    // Cast from the upper movement position, but size the search to the
    // actor already present under it. Extra depth only applies to stairs.
    inline double RampProbeDepth(const Vector& feet,const Vector& h)
    {
        const Vector d=feet-h;
        if(!feet.finite() || !h.finite() || d.x*d.x+d.z*d.z>.25 ||
           d.y<=35.5 || d.y>60) return 40;
        return d.y+4.5;
    }
    inline bool RampSplit(const Vector& feet,const Vector& h,double limit=40)
    {
        const Vector d=feet-h;
        return feet.finite() && h.finite() && d.y>12 && d.y<=limit && d.x*d.x+d.z*d.z<=.25;
    }
    inline bool RampContact(const Vector& feet,const Vector& h,const Vector& hit,const Vector& normal,double limit=40)
    {
        const Vector d=feet-hit;
        return RampSplit(feet,h,limit) && hit.finite() && normal.finite() &&
            normal.y>=.70 && normal.y<=.94 && fabs(normal.dot(normal)-1)<.01 &&
            d.x*d.x+d.z*d.z<=.0625 && d.y>12 && d.y<=limit &&
            h.y-hit.y>=-1 && h.y-hit.y<=4.5;
    }
    // A landing or flat floor can produce the same stale upper movement Y
    // as a stair. Require substantially tighter vertical agreement there.
    inline bool LandingContact(const Vector& feet,const Vector& h,const Vector& hit,const Vector& normal)
    {
        const Vector d=feet-hit;
        return RampSplit(feet,h) && hit.finite() && normal.finite() &&
            normal.y>=.995 && fabs(normal.dot(normal)-1)<.01 &&
            d.x*d.x+d.z*d.z<=.0625 && d.y>12 && d.y<=40 && fabs(h.y-hit.y)<=1.0;
    }
    inline bool LandingNavigation(const Vector& h,const Vector& hit,const Vector& nav)
    {
        const Vector d=nav-h;
        return nav.finite() && h.finite() && hit.finite() && d.x*d.x+d.z*d.z<=9 &&
            fabs(d.y)<=1.0 && fabs(nav.y-hit.y)<=1.0;
    }
    template<class Surface> bool LandingFootprint(Surface& surface,const Vector& hit,const Vector& n,double radius)
    {
        if(!n.finite() || n.y<.995 || !(radius>=2 && radius<=4)) return false;
        const Vector x(radius,-radius*n.x/n.y,0),z(0,-radius*n.z/n.y,radius);
        return surface.rampPoint(hit+x,n) && surface.rampPoint(hit-x,n) &&
            surface.rampPoint(hit+z,n) && surface.rampPoint(hit-z,n);
    }
    inline bool RampLayers(const FloorLayer* rows,int count,unsigned int index,unsigned int serial,double y)
    {
        if(count!=4 || !_finite(y)) return false;
        unsigned int mask=0;
        for(int i=0;i<count;++i)
        {
            const FloorLayer& r=rows[i];
            if(r.layer<0 || r.layer>3 || r.status!=FloorLayer::Ship || r.index!=index ||
               r.serial!=serial || !_finite(r.y) || fabs(r.y-y)>.25) return false;
            mask|=1U<<r.layer;
        }
        return mask==15;
    }
    inline bool RampNavigation(const Vector& h,const Vector& hit,const Vector& normal,const Vector& nav)
    {
        const Vector d=nav-h;
        const double gap=(nav-hit).dot(normal);
        return nav.finite() && h.finite() && hit.finite() && normal.finite() &&
            d.x*d.x+d.z*d.z<=2.25 && fabs(d.y)<=4.5 && gap>=-normal.y && gap<=4.5*normal.y;
    }
    // Sample both ways along the fall line and across the ramp. A nearby
    // horizontal floor or a second stair flight cannot supply missing rays.
    template<class Surface> bool RampFootprint(Surface& surface,const Vector& hit,const Vector& n,double radius)
    {
        const double span=sqrt(n.x*n.x+n.z*n.z);
        if(!(span>.30 && n.y>=.70 && radius>=2 && radius<=4)) return false;
        const Vector slope=Vector(n.x,-span*span/n.y,n.z)*(radius/span);
        const Vector side=Vector(-n.z,0,n.x)*(radius/span);
        return surface.rampPoint(hit+slope,n) && surface.rampPoint(hit-slope,n) &&
            surface.rampPoint(hit+side,n) && surface.rampPoint(hit-side,n);
    }
    inline bool RampSample(const Vector& expected,const Vector& normal,const Vector& actual,const Vector& other)
    {
        const Vector d=actual-expected;
        return actual.finite() && other.finite() && d.x*d.x+d.z*d.z<=.0625 &&
            fabs(d.y)<=.35 && (other-normal).dot(other-normal)<=.0025;
    }

    inline bool BackgroundOnly(const FloorLayer* rows,int count,double feetY,double topY)
    {
        bool found=false;
        for(int i=0;i<count;++i)
        {
            if(rows[i].status==FloorLayer::Miss) continue;
            if(!rows[i].background(feetY) || !rows[i].background(topY)) return false;
            found=true;
        }
        return found;
    }

    // Unlike anonymous terrain this can never validate a carried contact.
    // Only allow another observation, or a fresh pair of hull witnesses.
    inline bool DistantObject(const FloorLayer& row,double feetY,double topY)
    {
        return row.status==FloorLayer::Other && row.index && row.serial &&
            _finite(row.y) && _finite(feetY) && _finite(topY) &&
            row.y<feetY-96.0 && row.y<topY-96.0;
    }
    inline bool DistantObjectOnly(const FloorLayer* rows,int count,double feetY,double topY)
    {
        if(!rows || count!=4) return false;
        const FloorLayer* first=NULL;
        for(int i=0;i<count;++i)
        {
            const FloorLayer& r=rows[i];
            if(r.status==FloorLayer::Miss) continue;
            if(!DistantObject(r,feetY,topY)) return false;
            if(first && (r.index!=first->index || r.serial!=first->serial)) return false;
            first=&r;
        }
        return first!=NULL;
    }

    inline bool DistantCentreMiss(const FloorLayer* rows,int count,int ray,
                                  const FloorLayer& hit,double feetY,double topY)
    {
        if(ray!=1 || !DistantObject(hit,feetY,topY) ||
           !DistantObjectOnly(rows,count,feetY,topY)) return false;
        for(int i=0;i<count;++i)
            if(rows[i].status==FloorLayer::Other && rows[i].index==hit.index &&
               rows[i].serial==hit.serial) return true;
        return false;
    }

    enum BowSample { BowMiss, BowBlocked, BowVerified };
    inline BowSample BowHit(bool hit,bool aborted,bool host,const Vector& point,
                            double normalY,const Vector& top)
    {
        if(aborted) return BowBlocked;
        if(!hit) return BowMiss;
        // The ramp normal has an upward component of about 0.815.
        return normalY>=0.78 && MainDeckHit(hit,aborted,host,point,top)?BowVerified:BowBlocked;
    }

    template<class Query>
    bool BowSupport(Query& query,const Vector& feet,const Vector& pivot,double c,double s,
                    const Vector& top,double& witnessOffset)
    {
        witnessOffset=0;
        const BowSample centre=query.sample(top);
        if(centre!=BowMiss) return centre==BowVerified;
        // Only bridge a narrow seam. Both transverse samples must be inside
        // the solid footprint at this height and verified against the hull.
        const Vector side(c*1.25,0,-s*1.25);
        Vector a,b;
        if(!BowTop(feet-side,pivot,c,s,a) || !BowTop(feet+side,pivot,c,s,b) ||
            fabs(a.y-top.y)>.01 || fabs(b.y-top.y)>.01) return false;
        if(query.sample(a)!=BowVerified || query.sample(b)!=BowVerified) return false;
        witnessOffset=1.25;
        return true;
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

    // Same-level projection from a standing position inside a navmesh
    // cutout. It only supplies a route start, never a new actor position.
    template<class Surface>
    bool SupportedStart(Surface& surface,const Vector& feet,const Vector& movement,
                        Vector& out,unsigned int& key)
    {
        const Vector delta=feet-movement;
        if(!feet.finite() || !movement.finite() || delta.x*delta.x+delta.z*delta.z>.25 ||
           fabs(delta.y)>3) return false;
        Vector p;unsigned int k=~0U;
        if(!surface.project(feet,12,p,k) || k==~0U || !p.finite()) return false;
        const Vector d=p-feet;
        if(d.x*d.x+d.z*d.z>144 || fabs(d.y)>2 || fabs(p.y-movement.y)>3) return false;
        for(int i=0;i<=4;++i)
            if(!surface.supported(feet+d*(i*.25),i)) return false;
        out=p;key=k;
        return true;
    }

    // A native ground reply can drop to terrain while Havok is still over
    // a solid floor. Prefer a vertical recovery with no sideways displacement.
    template<class Surface>
    bool SameSpot(Surface& surface,const Vector& h,double radius,Vector& out,unsigned int& key)
    {
        if(!h.finite() || !(radius>=4 && radius<=8)) return false;
        Vector p;unsigned int k=~0U;
        if(!surface.project(h,1.0,p,k) || k==~0U || !p.finite() || fabs(p.y-h.y)>2) return false;
        const Vector d=p-h;
        if(d.x*d.x+d.z*d.z>.0625) return false;
        const Vector center(h.x,p.y,h.z);
        if(!Footprint(surface,center,Vector(radius,0,0),Vector(0,0,radius))) return false;
        out=center;key=k;
        return true;
    }

    // When native ground snaps to the terrain during an indoor stair
    // transition, the current path may already lead to a verified landing.
    // Only inspect nearby points on that path, never a global nearest floor.
    inline bool SplitAboveHull(const Vector& feet,const Vector& h,const Vector& pivot,bool sealed)
    {
        return EdgeDrop(feet,h,sealed) && pivot.finite() && feet.y<pivot.y-60 &&
               h.y>=pivot.y-50 && h.y<=pivot.y+380;
    }
    template<class Surface>
    bool PathLanding(Surface& surface,const Vector& h,const Vector& target,double radius,
        Vector& out,unsigned int& key)
    {
        if(!h.finite() || !target.finite() || !(radius>=4 && radius<=8)) return false;
        const Vector d=target-h;
        if(d.dot(d)>30*30 || fabs(d.y)>20) return false;
        Vector p;unsigned int k=~0U;
        if(!surface.project(target,2,p,k) || k==~0U || !p.finite()) return false;
        const Vector err=p-target,step=p-h;
        if(err.dot(err)>4 || step.dot(step)>30*30 || fabs(step.y)>20 ||
           step.x*step.x+step.z*step.z<step.y*step.y*.49) return false;
        if(!Footprint(surface,p,Vector(radius,0,0),Vector(0,0,radius))) return false;
        out=p;key=k;
        return true;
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
