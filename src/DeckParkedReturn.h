// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "NativeShapePose.h"
#include "DeckFacilityIndex.h"

// Only used during teardown. A dirty group is never used for queries or
// movement. Lookup must produce a current actor from the same live building
// and hull. Cached addresses are comparison keys, never dereferenced.
namespace DeckParkedReturn
{
    using MovementControls::Vector;
    struct Saved
    {
        void* hull;
        void* actor;
        Vector capturedPos;
        DeckRigid::Matrix capturedRot;
    };
    template<class Lookup> bool restore(const ColliderLifetime::Token& source,const NativeShapePose::References& refs,
        const Saved& saved,const DeckRigid::Transform& motion,Lookup& live)
    {
        using namespace NativeShapePose;
        if(refs.sourceToken()!=&source) return false;
        const Actor* range=refs.actorRange(saved.actor);
        if(!range || !range->count || range->start+range->count>refs.shapes().size()) return false;
        Vector pos;DeckRigid::Matrix rot;
        DeckFlightDeferral::RestoreWorldPose(motion,saved.capturedPos,saved.capturedRot,pos,rot);
        if(!pos.finite() || !rot.valid()) return false;
        ColliderLifetime::Lock guard;
        if(!source.returnEligibleLocked(saved.hull,saved.actor)) return false;
        void* actor=live.find(saved.hull,saved.actor);
        if(!actor || actor!=saved.actor) return false;
        const Pose current=ActorWorld(actor);
        const Vector parked=saved.capturedPos+DeckFlightDeferral::ParkOffset();
        if(current.position.x!=float(parked.x) || current.position.y!=float(parked.y) ||
            current.position.z!=float(parked.z) || std::memcmp(current.rotation.value,saved.capturedRot.value,36)) return false;
        void*const* shapes=NULL;
        if(Shapes(actor,shapes)!=range->count) return false;
        for(size_t i=0;i<range->count;++i)
        {
            const Shape& s=refs.shapes()[range->start+i];
            if(s.actor!=actor || s.native!=shapes[i] || !Owned(shapes[i],actor)) return false;
        }
        Method(actor,0x28);
        DeckRigid::SetActorPose(actor,rot,pos);
        for(size_t i=0;i<range->count;++i)
            SetLocal(shapes[i],refs.shapes()[range->start+i].basis);
        const Pose next=ActorWorld(actor);
        if(next.position.x!=float(pos.x) || next.position.y!=float(pos.y) || next.position.z!=float(pos.z) ||
            !next.rotation.matches(rot)) return false;
        for(size_t i=0;i<range->count;++i)
            if(!RoundTripMatches(Local(shapes[i]),Global(shapes[i]),refs.shapes()[range->start+i].basis,next)) return false;
        return true;
    }
}
