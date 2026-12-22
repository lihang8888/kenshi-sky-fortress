// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "MovementControls.h"

namespace PassengerTransfer
{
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
