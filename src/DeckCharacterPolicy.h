// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "MovementControls.h"
#include <cfloat>
#include <cstddef>
#include <cmath>
#include <cstring>
#include <vector>
namespace DeckCharacterPolicy
{
    inline bool CanRebaseOrders(size_t total,size_t plain)
    { return total<=32 && plain==total; } // Empty queue is normal on arrival.
    // An allocated BuildingInterior is not proof of an enclosed/usable interior.
    // Require actual native interior collection evidence, not pointer presence.
    struct InteriorGeometryEvidence
    {
        unsigned int calls,triangles;
        bool valid;
        InteriorGeometryEvidence() : calls(0),triangles(0),valid(true) {}
        void observe(int before,int after,int result)
        {
            ++calls;
            if(calls>64 || before<0 || after<before || after>1048576 || result!=0)
            { valid=false; return; }
            triangles+=static_cast<unsigned int>(after-before);
        }
        bool empty() const { return valid && calls>0 && triangles==0; }
    };
    inline bool CanAttach(bool eligible,bool supported,int characterState,int pathState)
    {
        // Attach only at rest, after all native asynchronous requests completed.
        return eligible && supported && (characterState==0 || characterState==1) &&
            pathState>=0 && pathState<=6 && pathState!=4 && pathState!=5;
    }
    inline bool SamePlatformPose(const MovementControls::Vector& a,const MovementControls::Vector& b)
    {
        const MovementControls::Vector d=a-b;
        return a.finite() && b.finite() && d.dot(d)<=0.0001;
    }
    inline bool OnSurface(const MovementControls::Vector& a,const MovementControls::Vector& b)
    {
        const MovementControls::Vector d=a-b;
        return a.finite() && b.finite() && d.dot(d)<=4.0;
    }
    inline int FaceKeyComponent(const std::vector<int>& faceComponents,unsigned int key)
    {
        if(key==~0U || faceComponents.empty()) return -1;
        const size_t idx=static_cast<size_t>(key & 0x3FFFFFU);
        return idx<faceComponents.size()?faceComponents[idx]:-1;
    }
    inline bool FaceKeysConnected(const std::vector<int>& faceComponents,unsigned int startKey,unsigned int goalKey)
    {
        if(startKey==~0U || goalKey==~0U) return false;
        if(faceComponents.empty()) return true;
        const size_t a=static_cast<size_t>(startKey & 0x3FFFFFU);
        const size_t b=static_cast<size_t>(goalKey & 0x3FFFFFU);
        if(a>=faceComponents.size() || b>=faceComponents.size()) return false;
        return faceComponents[a]>=0 && faceComponents[a]==faceComponents[b];
    }
    // A final zero-clearance retry must not manufacture a climb above
    // both ends of a job. An explicit destination on a roof stays legal.
    inline bool UnsafeRaisedSnap(bool expanded,bool zeroRadius,double startY,double requestedY,double surfaceY)
    {
        return expanded && zeroRadius && surfaceY>requestedY+4 && surfaceY>startY+4;
    }
    // The search can fail for a single work slot on a particular approach.
    // Keep only a small tolerance for world/ship float conversion.
    struct FailedGoalCache
    {
        enum { CAPACITY=8 };
        struct Entry
        {
            MovementControls::Vector local;
            int component;
            unsigned int face;
            unsigned long stamp;
            Entry():component(-1),face(~0U),stamp(0) {}
            bool matches(const MovementControls::Vector& p,int comp,unsigned int key) const
            {
                const MovementControls::Vector d=p-local;
                return comp>=0 && component==comp && face==key && d.dot(d)<=0.0025;
            }
        };
        Entry entries[CAPACITY];
        size_t nextSlot;
        FailedGoalCache():nextSlot(0) {}
        void clear()
        {
            for(size_t i=0;i<CAPACITY;++i) entries[i].component=-1;
            nextSlot=0;
        }
        bool isRecentFailure(const MovementControls::Vector& p,int comp,unsigned long nowMs,unsigned long ttlMs,
                             unsigned int key=~0U) const
        {
            for(size_t i=0;i<CAPACITY;++i)
                if(entries[i].matches(p,comp,key) && static_cast<unsigned long>(nowMs-entries[i].stamp)<ttlMs)
                    return true;
            return false;
        }
        void recordFailure(const MovementControls::Vector& p,int comp,unsigned long nowMs,unsigned int key=~0U)
        {
            if(!p.finite() || comp<0) return;
            for(size_t i=0;i<CAPACITY;++i)
                if(entries[i].matches(p,comp,key)) { entries[i].stamp=nowMs;return; }
            Entry& e=entries[nextSlot++%CAPACITY];
            e.local=p;e.component=comp;e.face=key;e.stamp=nowMs;
        }
    };

    inline bool DeferInitialJoinForManualState(int characterState,int manualState)
    { return characterState==manualState; }

    inline bool ShouldSkipHandoffForReason(const char* reason)
    {
        return !reason || std::strstr(reason,"before load") || std::strstr(reason,"world reset") ||
            std::strstr(reason,"initial group") || std::strstr(reason,"group activation failed");
    }

    inline bool NeedsSetPositionFloorGuard(double reqY,double actualY,bool validFace,bool inPrimaryComponent)
    {
        return !_finite(reqY) || !_finite(actualY) || !validFace || !inPrimaryComponent ||
            std::fabs(actualY-reqY)>12.0;
    }

    inline bool AcceptDeckClosestCandidate(double reqX,double reqY,double reqZ,
        double candX,double candY,double candZ,
        bool inPrimaryComponent,double maxVertDiff,double maxHorizSq)
    {
        if(!_finite(reqX) || !_finite(reqY) || !_finite(reqZ) ||
           !_finite(candX) || !_finite(candY) || !_finite(candZ) ||
           !_finite(maxVertDiff) || !_finite(maxHorizSq) || !inPrimaryComponent)
            return false;
        if(std::fabs(candY-reqY)>maxVertDiff)
            return false;
        const double dx=candX-reqX;
        const double dz=candZ-reqZ;
        return dx*dx+dz*dz<=maxHorizSq;
    }

    inline double PrimaryRecoveryScore(double reqX,double reqY,double reqZ,
        double candX,double candY,double candZ)
    {
        const double dx=candX-reqX;
        const double dy=candY-reqY;
        const double dz=candZ-reqZ;
        return dx*dx+dz*dz+4.0*dy*dy;
    }

    // Only the original exception can reach the retry handler. DeckGroup
    // replaces it with a hard failure if any restore operation failed.
    struct RetryContact
    {
        enum Reason { Turn, Floor, LostFace, TurnSurface, FloorSurface } reason;
        explicit RetryContact(Reason why=Turn):reason(why) {}
    };
    struct ContactRetryBudget
    {
        unsigned int voyage,shift,count;
        ContactRetryBudget():voyage(0),shift(0),count(0) {}
        bool available(unsigned int trip,unsigned int step) const
        { return voyage!=trip || shift!=step || count<2; }
        bool take(unsigned int trip,unsigned int step)
        {
            if(!available(trip,step)) return false;
            if(voyage!=trip || shift!=step) { voyage=trip;shift=step;count=0; }
            ++count;return true;
        }
    };

    // Evidence for retaining an existing passenger through a turn, never
    // for attaching a newcomer or choosing a new currentFace. Shape slots
    // belong to a single locked rigid step, not to a persistent cache.
    struct TurnContact
    {
        size_t slot;
        int layer;
        double gap;
        bool valid;
        TurnContact():slot(0),layer(-1),gap(0),valid(false) {}
        bool observe(size_t id,int floor,const MovementControls::Vector& feet,
                     const MovementControls::Vector& hit,double up)
        {
            slot=id;layer=floor;gap=feet.y-hit.y;
            const double dx=feet.x-hit.x,dz=feet.z-hit.z;
            valid=feet.finite() && hit.finite() && _finite(up) && up>=0.95 &&
                floor>=0 && floor<=3 && gap>=-2.0 && gap<=20.0 && dx*dx+dz*dz<=0.25*0.25;
            return valid;
        }
        bool matches(const TurnContact& other) const
        {
            return valid && other.valid && slot==other.slot && layer==other.layer &&
                std::fabs(gap-other.gap)<=0.25;
        }
    };

    // Probe only on a failed normal lookup. Each result must still be in
    // the primary component and at the passenger's height. A nearby point
    // is evidence only; it never becomes the passenger's position or goal.
    template<class Query> unsigned int NearbyTurnFace(Query& q,const MovementControls::Vector& feet)
    {
        typedef MovementControls::Vector V;
        if(!feet.finite()) return ~0U;
        for(int i=-1;i<8;++i)
        {
            const double a=i*0.7853981633974483;
            const V offset=i<0?V():V(26.0*std::cos(a),0,26.0*std::sin(a));
            const double r=i<0?32.0:10.0;
            V hit;
            const unsigned int key=q.closest(feet+offset,hit,V(r,4.0,r));
            if(key!=~0U && AcceptDeckClosestCandidate(feet.x,feet.y,feet.z,hit.x,hit.y,hit.z,
                q.primary(key),4.0,32.0*32.0)) return key;
        }
        return ~0U;
    }

    inline bool ShouldRecoverStrandedIsland(bool movingShip,int inSomething,
        bool currentFacePrimary,bool nearestFacePrimary)
    {
        return !movingShip && inSomething==0 && !currentFacePrimary && !nearestFacePrimary;
    }
}
