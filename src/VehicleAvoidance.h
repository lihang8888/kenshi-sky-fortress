// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "VehicleCollision.h"
#include "DeckCruise.h"

// Bounded local climb prediction. This does not replace uncached native
// per-step collision checks, and never commands a descent or a teleport.
namespace VehicleAvoidance
{
    using MovementControls::Vector;
    const double HORIZON=8.0,MAX_RISE=360.0,TOP_GAP=3.0,TIME_MARGIN=0.5;
    enum Action { CLEAR,CLIMB,STOP_UNKNOWN,STOP_HIGH,STOP_LATE,STOP_ROOF };
    struct Plan
    {
        Action action;double rise,firstFraction,arrivalSeconds;unsigned int tests,part,candidate;
        Plan():action(CLEAR),rise(0),firstFraction(1),arrivalSeconds(0),tests(0),part(~0U),candidate(~0U) {}
    };
    inline Vector Lookahead(const Vector& velocity,double speedLimit,double remaining=-1)
    {
        const double speed=std::sqrt(velocity.x*velocity.x+velocity.z*velocity.z);
        if(speed<0.01 || !velocity.finite() || !DeckCruise::Speed(speedLimit)) return Vector();
        const double cap=(std::max)(speed,speedLimit);
        double distance=cap*(HORIZON+VehicleCollision::REACTION)+cap*cap/(2*DeckCruise::BRAKING);
        if(remaining>=0) distance=(std::min)(distance,remaining);
        return Vector(velocity.x,0,velocity.z)*(distance/speed);
    }
    inline VehicleCollision::Box SearchBox(const VehicleCollision::Box& hull,const Vector& motion)
    { return VehicleCollision::Swept(VehicleCollision::Protected(hull),motion+Vector(0,MAX_RISE,0),0,0); }

    // The local crossing can be far below a distant peak in the same mesh.
    template<class Query> double LocalRise(const VehicleCollision::Box& part,
        const Vector& delta,double yaw,double radius,unsigned int index,Query& query)
    {
        if(!VehicleCollision::Valid(part) || !delta.finite() || !_finite(yaw) || !_finite(radius) || radius<0) return 0;
        const double heights[]={24,56,96,160,260,380,480};
        const VehicleCollision::Box span=VehicleCollision::Swept(VehicleCollision::Protected(part),
            Vector(delta.x,0,delta.z),radius+1,yaw);
        if(!VehicleCollision::Valid(span)) return 0;
        for(int i=0;i<7;++i)
        {
            VehicleCollision::Box raised=span;raised.center.y+=heights[i];
            const bool blocked=query.overlap(index,raised);
            if(query.incomplete()) return 0;
            if(!blocked) return heights[i];
        }
        return 0;
    }

    // Query provides sweep/lastFraction, bounds and the native call budget.
    // Worst-case approach speed uses the configured cap, including acceleration;
    // actual collision/heading/region changes are re-evaluated during the climb.
    template<class Query> Plan Predict(const VehicleCollision::Box* parts,unsigned int count,
        const Vector& motion,double speedLimit,unsigned int candidates,Query& query)
    {
        Plan out;
        if(!parts || !count || count>VehicleCollision::PART_LIMIT || candidates>=VehicleCollision::HIT_LIMIT ||
            !motion.finite() || fabs(motion.y)>1e-8 || !DeckCruise::Speed(speedLimit))
        { out.action=STOP_UNKNOWN;return out; }
        const double distance=DeckCruise::Length(motion);
        if(distance<0.01) return out;
        for(unsigned int i=0;i<count;++i)
        {
            const VehicleCollision::Box box=VehicleCollision::Protected(parts[i]);
            if(!VehicleCollision::Valid(box)) { out.action=STOP_UNKNOWN;return out; }
            for(unsigned int j=0;j<candidates;++j)
            {
                if(!query.sweep(j,box,motion)) continue;
                if(query.incomplete()) { out.action=STOP_UNKNOWN;out.tests=query.tests();return out; }
                const double fraction=query.lastFraction();VehicleCollision::Box obstacle;
                if(!_finite(fraction) || fraction<0 || fraction>1 || !query.bounds(j,obstacle))
                { out.action=STOP_UNKNOWN;out.tests=query.tests();return out; }
                if(fraction==0 && query.overlap(j,box) && !query.incomplete() &&
                    VehicleCollision::LeavingContact(box,motion,j,query)) continue;
                if(query.incomplete()) { out.action=STOP_UNKNOWN;out.tests=query.tests();return out; }
                const double rise=obstacle.center.y+obstacle.half.y-(box.center.y-box.half.y)+TOP_GAP;
                if(!_finite(rise)) { out.action=STOP_UNKNOWN;return out; }
                if(rise>out.rise) { out.part=i;out.candidate=j; }
                out.rise=(std::max)(out.rise,rise);out.firstFraction=(std::min)(out.firstFraction,fraction);
            }
        }
        if(query.incomplete()) { out.action=STOP_UNKNOWN;out.tests=query.tests();return out; }
        if(out.rise<=0) { out.tests=query.tests();return out; }
        if(out.rise>MAX_RISE) { out.action=STOP_HIGH;out.tests=query.tests();return out; }
        out.arrivalSeconds=distance*out.firstFraction/speedLimit;
        if(out.arrivalSeconds<out.rise/DeckCruise::LIFT_SPEED+TIME_MARGIN+VehicleCollision::REACTION)
        { out.action=STOP_LATE;out.tests=query.tests();return out; }
        // Current vertical corridor and the complete raised corridor must be
        // clear. Actual diagonal progress keeps the independent hard guard.
        for(unsigned int i=0;i<count;++i)
        {
            const VehicleCollision::Box box=VehicleCollision::Protected(parts[i]);
            VehicleCollision::Box raised=box;raised.center.y+=out.rise;
            for(unsigned int j=0;j<candidates;++j)
            {
                if(query.sweep(j,box,Vector(0,out.rise,0)) || query.sweep(j,raised,motion))
                { out.action=query.incomplete()?STOP_UNKNOWN:STOP_ROOF;out.tests=query.tests();return out; }
            }
        }
        out.tests=query.tests();out.action=query.incomplete()?STOP_UNKNOWN:CLIMB;return out;
    }

    inline double ComputeVerticalEscapeRise(double currentRootY,double surroundingPeakTerrainY,
        double hullBottomOffset,double minRise,double ridgeClearance,double maxRise)
    {
        if(!_finite(currentRootY) || !_finite(minRise) || !_finite(maxRise) || maxRise<=0.0) return 0.0;
        double rise=minRise>0.0?minRise:0.0;
        if(_finite(surroundingPeakTerrainY) && _finite(hullBottomOffset) && _finite(ridgeClearance))
        {
            const double neededRoot=surroundingPeakTerrainY-hullBottomOffset+ridgeClearance;
            if(neededRoot-currentRootY>rise) rise=neededRoot-currentRootY;
        }
        if(rise<0.0) rise=0.0;
        if(rise>maxRise) rise=maxRise;
        return rise;
    }
}
