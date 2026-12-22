// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "DeckFacilityIndex.h"
#include "DeckRigid.h"

// Value-only input. Each index denotes one shape in this flight's frozen
// facility list. Never send an engine shape, building or actor to the probe.
namespace DeckSceneProbe
{
    using MovementControls::Vector;
    enum { MAX_SHAPES=256, MAX_RAYS=32 };
    struct Box { Vector center,half; };
    struct Ray
    {
        Vector start,direction;
        double limit;
        unsigned int expected[MAX_SHAPES/32];
    };
    struct Batch
    {
        Box boxes[MAX_SHAPES];
        Ray rays[MAX_RAYS];
        unsigned int count,n,positive,seen;
        double rotation;
        Batch() { reset(); }
        void reset() { count=n=positive=seen=0;rotation=0; }
        bool begin(const std::vector<DeckFlightDeferral::PickBox>& src,const Vector& pivot,double heading)
        {
            reset();
            if(src.empty() || src.size()>MAX_SHAPES || !pivot.finite() || !_finite(heading)) return false;
            rotation=-heading;
            const DeckRigid::Transform local(pivot,Vector(),rotation);
            for(size_t i=0;i<src.size();++i)
            {
                Box& b=boxes[i];b.center=local.point((src[i].localMin+src[i].localMax)*0.5);
                b.half=(src[i].localMax-src[i].localMin)*0.5;
                if(!b.center.finite() || !b.half.finite() || b.center.dot(b.center)>1e8 ||
                    b.half.x<0.001 || b.half.y<0.001 || b.half.z<0.001 || b.half.dot(b.half)>1e8) return false;
            }
            count=static_cast<unsigned int>(src.size());return true;
        }
        bool ready() const { return count && n && positive && (positive>=8 || n==MAX_RAYS || (positive>=4 && seen>=240) || seen>=1024); }
        void sample(const Vector& world,const Vector& direction,double limit,const Vector& ship,double heading,
            const std::vector<size_t>& candidates)
        {
            if(!count || n>=MAX_RAYS || ready() || !world.finite() || !ship.finite() || !_finite(heading) ||
                !direction.finite() || fabs(direction.dot(direction)-1)>1e-5 || !_finite(limit) || limit<=0) return;
            if(seen<1024) ++seen;
            if(candidates.empty() && (n-positive>=8 || (seen%5)!=1)) return;
            const DeckRigid::Transform local(ship,Vector(),-heading);
            Ray& ray=rays[n];ray.start=local.point(world);ray.direction=local.direction(direction);
            if(!ray.start.finite() || ray.start.dot(ray.start)>1e10) return;
            ray.limit=(std::min)(limit,200000.0);
            std::memset(ray.expected,0,sizeof(ray.expected));
            for(size_t i=0;i<candidates.size();++i)
            {
                const size_t id=candidates[i];
                if(id>=count) return;
                ray.expected[id/32]|=1u<<(id%32);
            }
            if(!candidates.empty())
            {
                // Do not spend a batch replaying a stationary cursor. Include
                // the candidate set so boundary crossings remain observable.
                for(unsigned int j=0;j<n;++j)
                {
                    const Ray& old=rays[j];
                    const Vector ds=old.start-ray.start,dd=old.direction-ray.direction;
                    if(ds.dot(ds)<0.01 && dd.dot(dd)<1e-10 && fabs(old.limit-ray.limit)<0.1 &&
                        !std::memcmp(old.expected,ray.expected,sizeof(ray.expected))) return;
                }
                ++positive;
            }
            ++n;
        }
    };
    struct Report
    {
        unsigned int exactRays,exactHits,exactMatches,normalMatches,cloned;
        unsigned int requested,failed,skipped,firstFailedType;
        unsigned int before,after,matched,missing,extra;
        Report():exactRays(0),exactHits(0),exactMatches(0),normalMatches(0),cloned(0),requested(0),failed(0),skipped(0),firstFailedType(~0u),before(0),after(0),matched(0),missing(0),extra(0) {}
    };
    // Stack-only borrowed shapes. No pointer is stored in Batch or Report.
    struct Borrow
    {
        void* shapes[MAX_SHAPES];
        Vector pivot;
    };
    const char* Compare(const Batch& input,Report& out,const Borrow* borrowed=NULL);
}
