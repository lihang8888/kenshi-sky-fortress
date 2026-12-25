// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "MovementControls.h"

namespace PassengerTransfer
{
    // Preserve three distinct observations; an incomplete transfer or a
    // missing witness reverts to the original observation window.
    inline float ReviewAt(unsigned int sample,bool fast)
    {
        const float regular[]={.5f,1.5f,3.0f},ship[]={.15f,.35f,.55f};
        return sample>=3?3.0f:(fast?ship[sample]:regular[sample]);
    }
    // Absolute slow deadlines run alongside the fast streak. A busy frame
    // cannot certify a passenger or make a later frame count twice.
    struct Review
    {
        float elapsed,nextFast;
        unsigned int streak,regular,busy;
        bool fast;
        explicit Review(bool eligible=false)
            :elapsed(0),nextFast(ReviewAt(0,true)),streak(0),regular(0),busy(0),fast(eligible) {}
        bool due(float dt)
        {
            if(!(dt>0) || complete()) return false;
            elapsed+=dt;
            return elapsed>=(fast?nextFast:ReviewAt(regular,false));
        }
        bool complete() const { return streak==3 || regular==3; }
        void observe(bool ready,bool passengersOK)
        {
            if(elapsed>=ReviewAt(regular,false) && regular<3) ++regular;
            if(!fast) return;
            if(!passengersOK || elapsed>=ReviewAt(1,false))
            { fast=false;streak=0;return; }
            if(!ready)
            {
                ++busy;streak=0;
                if(elapsed>=ReviewAt(0,false)) fast=false;
                else nextFast=elapsed+.15f;
                return;
            }
            ++streak;
            if(streak<3) nextFast=elapsed+(ReviewAt(streak,true)-ReviewAt(streak-1,true));
        }
    };

    // Only a positive ship AND navigation witness permits a busy retry.
    // This is never a successful sample in its own right.
    inline bool BusyWitness(bool onShip,bool navAccepted)
    { return onShip && navAccepted; }

    inline bool Settled(bool onShip,bool navAccepted,bool ownedNav,bool liveFace,bool lower)
    {
        // A verified walk down a stair may lower the feet legitimately.
        if(lower) return onShip && navAccepted;
        return (onShip && (navAccepted || liveFace)) || (navAccepted && ownedNav && liveFace);
    }

    // A stationary worker can have an animation offset above the actual
    // ship floor. Never widen the global boarding radius or lower the actor.
    inline bool RaisedAtTransfer(const MovementControls::Vector& saved,
                                 const MovementControls::Vector& current)
    {
        const MovementControls::Vector d=current-saved;
        return saved.finite() && current.finite() && d.x*d.x+d.z*d.z<=1 &&
            d.y>2 && d.y<=12;
    }
    template<class Key> struct RaisedWitness
    {
        Key support;
        unsigned int samples;
        RaisedWitness():support(),samples(0) {}
        void observe(const Key& key,bool valid)
        {
            if(!valid || !(support==key)) samples=0;
            if(valid) { support=key;++samples; }
        }
        bool ready() const { return samples>=3; }
    };

    inline bool RejoinFloor(const MovementControls::Vector& saved,const MovementControls::Vector& current,
                            const MovementControls::Vector& physical,const MovementControls::Vector& nav,
                            double up)
    {
        const MovementControls::Vector d=physical-current,n=nav-saved,p=physical-nav;
        return RaisedAtTransfer(saved,current) && physical.finite() && nav.finite() &&
            up>=.70 && up<=1.01 && d.x*d.x+d.z*d.z<=.0625 && d.y>=-12 && d.y<=0 &&
            fabs(physical.y-saved.y)<=2 && n.dot(n)<=4 && p.dot(p)<=4;
    }

    // Membership requires the engine's supporting-building identity. A large
    // building bounding box alone must never capture people standing below it.
    inline bool Eligible(bool playerOwned, bool standingOnTarget,
        bool dead, bool carried, bool ragdoll)
    { return playerOwned && standingOnTarget && !dead && !carried && !ragdoll; }

    inline bool Destination(const MovementControls::Vector& passenger,
        const MovementControls::Vector& oldPlatform,
        const MovementControls::Vector& newPlatform, MovementControls::Vector& result)
    {
        if (!passenger.finite() || !oldPlatform.finite() || !newPlatform.finite()) return false;
        const MovementControls::Vector next = passenger + (newPlatform - oldPlatform);
        if (!next.finite()) return false;
        result = next;
        return true;
    }

    inline bool Dropped(const MovementControls::Vector& actual,
        const MovementControls::Vector& expected)
    { return actual.finite() && expected.finite() && actual.y < expected.y - 2.0; }

    inline bool NavigationMatches(bool validKey, bool sameBuilding, bool interior,
        const MovementControls::Vector& requested, const MovementControls::Vector& nearest)
    {
        if (!validKey || (interior && !sameBuilding) || !requested.finite() || !nearest.finite()) return false;
        const MovementControls::Vector delta = requested - nearest;
        return delta.dot(delta) <= 4.0;
    }
}
