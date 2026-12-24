// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "MovementControls.h"
#include "SkyGunDeckDimensions.h"
#include <algorithm>
namespace VehicleCollision
{
    using MovementControls::Vector;
    const unsigned int HIT_LIMIT=2048;
    const unsigned int HIT_MAX_LIMIT=65536;
    const double SKIN=0.25,HEADROOM=6.0,REACTION=0.20;
    const unsigned int PART_LIMIT=256,NARROW_LIMIT=2048,BOUNDS_LIMIT=2048;
    struct Box { Vector center,half;double yaw;Box():yaw(0) {} };
    inline void WorldAABB(const Box& b,Vector& outMin,Vector& outMax)
    {
        const double c=fabs(std::cos(b.yaw)),s=fabs(std::sin(b.yaw));
        const Vector ext(c*b.half.x+s*b.half.z,b.half.y,s*b.half.x+c*b.half.z);
        outMin=b.center-ext;
        outMax=b.center+ext;
    }
    inline bool AABBOverlap(const Vector& aMin,const Vector& aMax,const Vector& bMin,const Vector& bMax)
    {
        return aMin.x<=bMax.x && aMax.x>=bMin.x &&
            aMin.y<=bMax.y && aMax.y>=bMin.y &&
            aMin.z<=bMax.z && aMax.z>=bMin.z;
    }
    inline bool WithinBoxBudget(const Box& b)
    { return b.center.finite() && b.half.finite() && _finite(b.yaw) && b.half.x<2000 && b.half.y<4000 && b.half.z<2000; }
    inline bool Valid(const Box& b)
    { return WithinBoxBudget(b) && b.half.x>0 && b.half.y>0 && b.half.z>0; }
    inline bool InPartMargin(const Vector& point,const Box& part,double margin)
    {
        if(!point.finite() || !Valid(part) || !_finite(margin) || margin<0) return false;
        const double dx=point.x-part.center.x,dz=point.z-part.center.z;
        const double c=std::cos(part.yaw),s=std::sin(part.yaw);
        const double lx=c*dx-s*dz,lz=s*dx+c*dz;
        return fabs(lx)<=part.half.x+margin && fabs(lz)<=part.half.z+margin;
    }
    inline bool BowStairY(double x,double z,double& floor)
    {
        using namespace SkyGunDeck;
        if(!(fabs(fabs(x)-Offset)<StairHalf && z>=BowEntry && z<=BowRoot)) return false;
        const double t=(std::min)(1.0,(z-BowEntry)/(BowLanding-BowEntry));
        floor=EntryY+(BowY-EntryY)*t;
        return true;
    }
    // A snap socket is outside the solid floor.
    inline bool OnGunDeck(double x,double z,double margin=0.0,bool socket=false)
    {
        using namespace SkyGunDeck;
        const double lateral=fabs(fabs(x)-Offset);
        const double along=z>0 ? z-BowRoot : AftRoot-z;
        if(!(lateral<=HalfWidth+margin && along>=-margin)) return false;
        const double inward=Offset-fabs(x);
        const double toSocket=(std::min)(lateral,fabs(inward+Spacing));
        const double shoulder=-inward>Spacing?HalfWidth-Spacing:Shoulder;
        const double t=(std::max)(0.0,(std::min)(1.0,(toSocket-Notch)/(shoulder-Notch)));
        double lip=Center+t*(Tip-Center);
        double mount=Mount;
        if(z>0)
        {
            if(-inward>Spacing*0.5) mount+=BowStagger;
            if(inward>=0) lip=Center-(std::max)(0.0,inward-CutStart)*(Center-InnerTip)/(HalfWidth-CutStart);
            else if(-inward<=Spacing+Notch)
                lip=Center+BowStagger*(std::max)(0.0,(std::min)(1.0,(-inward-Notch)/(Spacing-2*Notch)));
            else lip+=BowStagger;
        }
        return along<=lip+margin || (socket && toSocket<=1.0+margin && fabs(along-mount)<=1.0+margin);
    }
    inline bool InGunDeckMargin(const Vector& point,const Box& hull,double margin,bool socket=false)
    {
        const Vector d=point-hull.center;
        const double c=cos(hull.yaw),s=sin(hull.yaw);
        return OnGunDeck(c*d.x-s*d.z,s*d.x+c*d.z,margin,socket);
    }
    // Keep a recessed stair inside its original ship-local footprint when
    // the physics API reports world-aligned bounds at an oblique heading.
    inline bool FitBowStair(Box& shape,const Vector& pivot,double heading)
    {
        using namespace SkyGunDeck;
        if(!Valid(shape) || !pivot.finite() || !_finite(heading)) return false;
        const Vector d=shape.center-pivot;
        const double c=cos(heading),s=sin(heading),hz=(BowRoot-BowEntry)*0.5;
        const double bottom=BowY-10.0;
        if(fabs(fabs(c*d.x-s*d.z)-Offset)>0.06 ||
            fabs(s*d.x+c*d.z-(BowEntry+hz))>0.06 ||
            fabs(d.y-(EntryY+bottom)*0.5)>0.06 ||
            fabs(shape.half.y-(EntryY-bottom)*0.5)>0.06 ||
            fabs(shape.half.x-StairHalf*fabs(c)-hz*fabs(s))>0.08 ||
            fabs(shape.half.z-StairHalf*fabs(s)-hz*fabs(c))>0.08) return false;
        shape.half=Vector(StairHalf+0.08,shape.half.y,hz+0.08);
        shape.yaw=heading;
        return true;
    }
    // Never merge matching outboard platforms into a wide child-building
    // cell. Require the complete projected bounds before undoing the yaw.
    inline bool FitSkyGunDeck(Box& shape,const Vector& pivot,double heading)
    {
        using namespace SkyGunDeck;
        if(!Valid(shape) || !pivot.finite() || !_finite(heading) ||
            fabs(shape.half.y-Thickness*0.5)>0.06) return false;
        const Vector d=shape.center-pivot;
        const double c=cos(heading),s=sin(heading),z=s*d.x+c*d.z;
        const double hz=(Tip+(z>0?BowStagger:0.0))*0.5;
        if(fabs(fabs(c*d.x-s*d.z)-Offset)>0.06 ||
            fabs(z-(z>0?BowRoot+hz:AftRoot-hz))>0.06 ||
            fabs(d.y-(z>0?BowY:AftY)+Thickness*0.5)>0.06 ||
            fabs(shape.half.x-HalfWidth*fabs(c)-hz*fabs(s))>0.08 ||
            fabs(shape.half.z-HalfWidth*fabs(s)-hz*fabs(c))>0.08) return false;
        shape.half=Vector(HalfWidth+0.08,shape.half.y,hz+0.08);
        shape.yaw=heading;
        return true;
    }
    // SkyFortress_1000x1200_COL.xml holds an upright deck slab: Plan A 1076x16x1238
    // centered at (0,8,+19), prior 1000x16x1200, or legacy 800x16x960 at (0,8,0).
    // Accept only a centered, upright slab matching one of those projected profiles.
    inline bool FitSkyDeck(Box& shape,const Vector& pivot,double heading)
    {
        if(!Valid(shape) || !pivot.finite() || !_finite(heading)) return false;
        const double rawSin=sin(heading),rawCos=cos(heading);
        const double c=fabs(rawCos),s=fabs(rawSin);
        const Vector d=shape.center-pivot;
        struct Profile { double hx,hz,zOff; };
        static const Profile profiles[3]={{538.0,619.0,19.0},{500.0,600.0,0.0},{400.0,480.0,0.0}};
        for(int i=0;i<3;++i)
        {
            const double hx=profiles[i].hx,hz=profiles[i].hz,zo=profiles[i].zOff;
            if(fabs(d.x-zo*rawSin)<=0.06 && fabs(d.z-zo*rawCos)<=0.06 && fabs(d.y-8.0)<=0.06 &&
                fabs(shape.half.y-8.0)<=0.06 && fabs(shape.half.x-hx*c-hz*s)<=0.08 &&
                fabs(shape.half.z-hx*s-hz*c)<=0.08)
            {
                shape.half=Vector(hx+0.08,shape.half.y,hz+0.08);shape.yaw=heading;
                return true;
            }
        }
        return false;
    }
    // Include roofs and overhanging fixtures in the broad phase. Each
    // individual shape still receives its own oriented narrow test.
    inline void IncludePart(Box& bounds,const Box& part)
    {
        const double c=fabs(cos(part.yaw)),s=fabs(sin(part.yaw));
        const Vector extent(c*part.half.x+s*part.half.z+0.11,part.half.y,s*part.half.x+c*part.half.z+0.11);
        const Vector lo=bounds.center-bounds.half,hi=bounds.center+bounds.half;
        const Vector a=part.center-extent,b=part.center+extent;
        const Vector low((std::min)(a.x,lo.x),(std::min)(a.y,lo.y),(std::min)(a.z,lo.z));
        const Vector high((std::max)(b.x,hi.x),(std::max)(b.y,hi.y),(std::max)(b.z,hi.z));
        bounds.center=(low+high)*0.5;bounds.half=(high-low)*0.5;
    }
    inline Box Protected(const Box& hull)
    {
        Box b=hull;b.center.y+=HEADROOM/2;
        b.half=b.half+Vector(SKIN,SKIN+HEADROOM/2,SKIN);return b;
    }
    // Contains every intermediate yawed hull point and the entire linear
    // substep, not just endpoint boxes. Radius is measured from the yaw pivot.
    inline Box Swept(const Box& b,const Vector& delta,double radius,double yaw)
    {
        Box out=b;const double arc=radius*fabs(yaw);
        const double c=std::cos(b.yaw),s=std::sin(b.yaw);
        const double lx=c*delta.x-s*delta.z,lz=s*delta.x+c*delta.z;
        out.center=out.center+delta*0.5;
        out.half=out.half+Vector(fabs(lx)*0.5+arc,fabs(delta.y)*0.5,fabs(lz)*0.5+arc);
        out.yaw=b.yaw+yaw*0.5;return out;
    }
    // Enclose both requests in the axes of the immediate sweep. Different
    // narrow phases still run with their original, unexpanded inputs.
    inline bool UnionForForecast(const Box& step,const Box& ahead,Box& out)
    {
        if(!Valid(step) || !Valid(ahead)) return false;
        const Vector d=ahead.center-step.center;
        const double c=cos(step.yaw),s=sin(step.yaw);
        const double ac=fabs(cos(step.yaw-ahead.yaw)),as=fabs(sin(step.yaw-ahead.yaw));
        const Vector p(c*d.x-s*d.z,d.y,s*d.x+c*d.z);
        const Vector h(ac*ahead.half.x+as*ahead.half.z,ahead.half.y,as*ahead.half.x+ac*ahead.half.z);
        const Vector lo((std::min)(-step.half.x,p.x-h.x),(std::min)(-step.half.y,p.y-h.y),(std::min)(-step.half.z,p.z-h.z));
        const Vector hi((std::max)(step.half.x,p.x+h.x),(std::max)(step.half.y,p.y+h.y),(std::max)(step.half.z,p.z+h.z));
        const Vector center=(hi+lo)*0.5;
        out=step;out.center=step.center+Vector(c*center.x+s*center.z,center.y,-s*center.x+c*center.z);
        out.half=(hi-lo)*0.5+Vector(0.05,0.05,0.05);
        return Valid(out) && out.center.dot(out.center)<1e10;
    }
    inline Vector BrakingMotion(const Vector& velocity,double braking=24.0)
    {
        const double horizontal=std::sqrt(velocity.x*velocity.x+velocity.z*velocity.z);
        const double decel=(_finite(braking) && braking>0.1)?braking:24.0;
        const double htime=horizontal/(2*decel)+REACTION;
        const double vtime=fabs(velocity.y)/(2*8.0)+REACTION;
        return Vector(velocity.x*htime,velocity.y*vtime,velocity.z*htime);
    }
    inline Box RigidBox(const Box& source,const Vector& from,const Vector& to,double yaw)
    {
        const double c=std::cos(yaw),s=std::sin(yaw);const Vector d=source.center-from;
        Box b;b.center=to+Vector(c*d.x+s*d.z,d.y,-s*d.x+c*d.z);
        b.half=Vector(fabs(c)*source.half.x+fabs(s)*source.half.z,source.half.y,fabs(s)*source.half.x+fabs(c)*source.half.z);return b;
    }
    inline Box RigidOBB(const Box& source,const Vector& from,const Vector& to,double yaw)
    {
        const double c=std::cos(yaw),s=std::sin(yaw);const Vector d=source.center-from;
        Box b;b.center=to+Vector(c*d.x+s*d.z,d.y,-s*d.x+c*d.z);
        b.half=source.half;b.yaw=source.yaw+yaw;return b;
    }
    inline int LocalCellIndex(double lx,double ly,double lz)
    {
        const int ix=(lx<-260.0)?0:(lx<0.0?1:(lx<260.0?2:3));
        const int iz=(lz<-300.0)?0:(lz<0.0?1:(lz<300.0?2:3));
        const int iy=(ly>=90.0)?1:0;
        return (iy*16)+(iz*4)+ix;
    }
    inline double OverlapLen(double a0,double a1,double b0,double b1)
    { return (std::max)(0.0,(std::min)(a1,b1)-(std::max)(a0,b0)); }
    inline bool SeparatesHorizontally(const Box& before,const Box& after,const Box& obstacle)
    {
        Vector bMin,bMax,aMin,aMax;
        WorldAABB(before,bMin,bMax);
        WorldAABB(after,aMin,aMax);
        const Vector oMin=obstacle.center-obstacle.half;
        const Vector oMax=obstacle.center+obstacle.half;
        const double ox0=OverlapLen(bMin.x,bMax.x,oMin.x,oMax.x);
        const double oy0=OverlapLen(bMin.y,bMax.y,oMin.y,oMax.y);
        const double oz0=OverlapLen(bMin.z,bMax.z,oMin.z,oMax.z);
        const double ox1=OverlapLen(aMin.x,aMax.x,oMin.x,oMax.x);
        const double oy1=OverlapLen(aMin.y,aMax.y,oMin.y,oMax.y);
        const double oz1=OverlapLen(aMin.z,aMax.z,oMin.z,oMax.z);
        const double area0=ox0*oz0,area1=ox1*oz1;
        const double dx=after.center.x-before.center.x,dz=after.center.z-before.center.z;
        const double outX=before.center.x-obstacle.center.x,outZ=before.center.z-obstacle.center.z;
        return area1<area0-1e-6 && oy1<=oy0+1e-6 && (dx*outX+dz*outZ)>1e-6;
    }
    inline bool RisingOnly(const Vector& delta,double yaw)
    { return delta.finite() && delta.y>0 && fabs(delta.x)+fabs(delta.z)<1e-9 && fabs(yaw)<1e-12; }
    // At the start of a descent the previous velocity can still be zero.
    // Reserve clearance beyond this step even at low speed, never below
    // the requested target. A fresh hard query still guards every slice.
    inline Vector DescentForecast(const Vector& braking,const Vector& delta,double yaw,double remaining)
    {
        if(!RisingOnly(delta*-1,yaw) || !_finite(remaining) || remaining<=0 ||
            fabs(braking.x)+fabs(braking.z)>1e-9) return braking;
        const double depth=(std::max)(-braking.y,-delta.y)+24.0;
        return Vector(0,-(std::min)(depth,remaining),0);
    }
    inline Box UpperHalf(const Box& b)
    { Box out=b;out.center.y+=b.half.y*0.5;out.half.y*=0.5;return out; }
    // For a translating OBB the only newly occupied volume enters through
    // its leading faces. Test the entire swept face (also for the original
    // shape, which may include disjoint surfaces) with a small inward pad.
    template<class Query> bool ClearLeadingFace(const Box& box,const Vector& delta,
        unsigned int dim,unsigned int candidate,Query& query)
    {
        const double c=cos(box.yaw),s=sin(box.yaw);
        const Vector axis=dim==0?Vector(c,0,-s):(dim==1?Vector(0,1,0):Vector(s,0,c));
        const double travel=axis.dot(delta);
        if(travel==0) return true;
        Box face=box;
        const double half=dim==0?box.half.x:(dim==1?box.half.y:box.half.z);
        const double pad=(std::min)(half,0.05);
        face.center=box.center+axis*((travel>0?1:-1)*(half-pad));
        if(dim==1) face.half.y=pad;
        else if(dim==0) face.half.x=pad;
        else face.half.z=pad;
        const Box span=Swept(face,delta,0,0);
        return Valid(span) && !query.overlap(candidate,span) && !query.incomplete();
    }
    template<class Query> bool LeavingContact(const Box& box,const Vector& delta,
        unsigned int candidate,Query& query)
    {
        Box obstacle;
        if(!query.bounds(candidate,obstacle) || query.incomplete()) return false;
        if(RisingOnly(delta,0))
        {
            // The upper half may already contain a ledge. Check the new
            // volume all the way out of its bounds, not just the end pose.
            const double top=box.center.y+box.half.y;
            const double clearance=obstacle.center.y+obstacle.half.y-top+SKIN;
            if(box.center.y<=obstacle.center.y || clearance>480.0) return false;
            return ClearLeadingFace(box,Vector(0,(std::max)(delta.y,clearance),0),
                1,candidate,query);
        }
        if(delta.y!=0) return false;
        const double length=sqrt(delta.dot(delta));
        if(length<=0) return false;
        // Evaluate the initial direction even for a long forecast. A far
        // endpoint on the other side of a wall is not evidence of retreat.
        Box step=box;step.center=box.center+delta*(length>1?1/length:1);
        if(!SeparatesHorizontally(box,step,obstacle)) return false;
        return ClearLeadingFace(box,delta,0,candidate,query) &&
               ClearLeadingFace(box,delta,2,candidate,query);
    }
    struct Detail
    {
        bool blocked,incomplete;unsigned int tests,released,part,candidate;
        Detail():blocked(false),incomplete(false),tests(0),released(0),part(0),candidate(0) {}
        bool clear() const { return !blocked && !incomplete; }
    };
    // Query is the same bounded native adapter in production and an analytic
    // static-box oracle in tests. No persistent obstacle exemption is created.
    template<class Query> Detail Refine(const Box* parts,unsigned int count,const Vector& pivot,
        const Vector& delta,double yaw,unsigned int candidates,bool forecast,Query& query)
    {
        Detail out;
        if(!parts || !count || count>PART_LIMIT || candidates>=HIT_MAX_LIMIT || !delta.finite() || !_finite(yaw))
        { out.incomplete=true;return out; }
        const bool rising=RisingOnly(delta,yaw);
        const bool cast=forecast && !RisingOnly(delta*-1,yaw);
        for(unsigned int i=0;i<count;++i)
        {
            const Box box=Protected(parts[i]);if(!Valid(box)) { out.incomplete=true;return out; }
            const Vector r=box.center-pivot;
            // Off-centre oriented attachments can point radially even when
            // their long axis is perpendicular to the world-space offset.
            const double radius=std::sqrt(r.x*r.x+r.z*r.z)+std::sqrt(box.half.x*box.half.x+box.half.z*box.half.z);
            for(unsigned int j=0;j<candidates;++j)
            {
                // A verified upright heightfield has no overhang. Its solid
                // region is everything BELOW its surface: pure upward motion
                // cannot increase immersion, including a support initially
                // below the surface where PhysX reports no starting overlap.
                // A surface-only overlap result is not a valid penetration test.
                if(rising && query.terrain(j))
                {
                    if(query.incomplete()) { out.incomplete=true;out.tests=query.tests();return out; }
                    ++out.released;continue;
                }
                // A vertical translation sweeps exactly one taller box. This also
                // detects thin surfaces missed by a native downward cast.
                const bool hit=cast?
                    query.sweep(j,box,delta):query.overlap(j,Swept(box,delta,radius,yaw));
                if(query.incomplete()) { out.incomplete=true;out.tests=query.tests();return out; }
                if(!hit) continue;
                bool release=false;
                if(query.overlap(j,box) && !query.incomplete())
                {
                    if(yaw==0 && delta.dot(delta)==0) release=true;
                    else if(rising)
                    {
                        release=!query.overlap(j,Swept(UpperHalf(box),delta,0,0));
                        if(!release && !query.incomplete()) release=LeavingContact(box,delta,j,query);
                    }
                    else if(yaw==0 && delta.y==0) release=LeavingContact(box,delta,j,query);
                    else if(!forecast && yaw!=0 && fabs(yaw)<=0.05 && delta.dot(delta)<=4.0)
                    {
                        // Keep the existing short-arc unwinding rule separate.
                        const Box moved=RigidOBB(box,pivot,pivot+delta,yaw);
                        Box obs;
                        release=!query.overlap(j,moved) || (!query.incomplete() &&
                            query.bounds(j,obs) && SeparatesHorizontally(box,moved,obs));
                    }
                }
                if(query.incomplete()) { out.incomplete=true;out.tests=query.tests();return out; }
                if(release) { ++out.released;continue; }
                out.blocked=true;out.part=i;out.candidate=j;out.tests=query.tests();return out;
            }
        }
        out.tests=query.tests();return out;
    }
    struct Hits
    {
        bool obstacle,incomplete;double fraction;unsigned int self,triggers,examined;
        Hits():obstacle(false),incomplete(false),fraction(1),self(0),triggers(0),examined(0) {}
        void add(bool own,bool trigger,double t)
        {
            ++examined;
            if(own) { ++self;return; }if(trigger) { ++triggers;return; }
            if(!_finite(t) || t<0 || t>1) { incomplete=true;return; }
            obstacle=true;fraction=(std::min)(fraction,t);
        }
        void complete(unsigned int reported,unsigned int limit=HIT_LIMIT) { if(reported>=limit) incomplete=true; }
        bool clear() const { return !obstacle && !incomplete; }
    };

    // A padded OBB tested against shape bounds is a superset of the exact
    // query. Only positive evidence of our own shapes can certify a clear
    // corridor. Empty, truncated and mixed lists must take the exact path.
    inline bool BoundsEnvelope(const Box& source,Box& expanded)
    {
        if(!Valid(source) || source.center.dot(source.center)>1e10) return false;
        expanded=source;
        expanded.half=source.half+Vector(.125,.125,.125);
        return Valid(expanded);
    }
    template<class Shape,class Owner>
    inline bool ExclusivelySelf(Shape*const* shapes,unsigned int count,unsigned int capacity,const Owner& owner)
    {
        if(!shapes || !count || count>=capacity || capacity>HIT_MAX_LIMIT) return false;
        for(unsigned int i=0;i<count;++i)
            if(!shapes[i] || !owner.containsShape(shapes[i])) return false;
        return true;
    }
    struct BoundsEvidence
    {
        unsigned int empty,overflow,external,blocked,actorMatches,budget;
        BoundsEvidence():empty(0),overflow(0),external(0),blocked(0),actorMatches(0),budget(0) {}
    };
    // Every non-owned shape must pass a fresh, exact separation test on
    // the padded box. A single contact returns the whole request to PhysX.
    template<class Shape,class Owner,class Query>
    inline unsigned int VerifyBounds(Shape*const* shapes,unsigned int count,unsigned int capacity,
        const Owner& owner,Query& query,BoundsEvidence& stats)
    {
        if(!shapes || !count) { ++stats.empty;return 0; }
        if(count>=capacity || capacity>HIT_MAX_LIMIT) { ++stats.overflow;return 0; }
        unsigned int matches=0,checks=0;
        for(unsigned int i=0;i<count;++i)
        {
            Shape* s=shapes[i];
            if(!s) { ++stats.blocked;return 0; }
            if(owner.containsShape(s)) { ++matches;continue; }
            if(query.ownActor(s)) { ++matches;++stats.actorMatches;continue; }
            if(++checks>32) { ++stats.budget;return 0; }
            ++stats.external;
            if(query.intersects(s)) { ++stats.blocked;return 0; }
        }
        return matches;
    }
    // Holds no scene pointers, shape lists or clearance from a prior step.
    // Warm up per hull generation. A disagreement latches off for this run.
    struct BoundsPolicy
    {
        unsigned long generation;
        unsigned int voyage,verified,untilCheck,misses,backoff;
        bool disabled;
        BoundsPolicy():generation(0),voyage(0),verified(0),untilCheck(0),misses(0),backoff(0),disabled(false) {}
        bool attempt(unsigned long hull,unsigned int trip)
        {
            if(disabled) return false;
            if(hull!=generation || trip!=voyage)
            {
                generation=hull;voyage=trip;verified=untilCheck=misses=backoff=0;
            }
            if(backoff) { --backoff;return false; }
            return true;
        }
        void fallback()
        {
            if(++misses>=4) { backoff=16;misses=0; }
        }
        bool acceptSelf()
        {
            misses=0;
            if(disabled || verified<4 || !untilCheck) return false;
            --untilCheck;return true;
        }
        void compare(unsigned int broad,const Hits& exact)
        {
            if(!broad || !exact.clear() || !exact.examined || exact.examined!=exact.self || exact.self>broad)
            { disabled=true;return; }
            if(verified<4) ++verified;
            untilCheck=31;
        }
    };
    inline bool ForecastDue(bool braking,unsigned __int64 currentFrame,unsigned __int64 lastForecastFrame,
        unsigned long nowMs,unsigned long lastForecastMs,double simMultiplier)
    {
        if(braking) return false;
        if(lastForecastMs!=0 && currentFrame!=0 && currentFrame==lastForecastFrame) return false;
        const double mult=(simMultiplier>1.0)?simMultiplier:1.0;
        const unsigned long raw=static_cast<unsigned long>(150.0/mult);
        const unsigned long interval=(raw<33UL)?33UL:raw;
        return lastForecastMs==0 || static_cast<unsigned long>(nowMs-lastForecastMs)>=interval;
    }
}
