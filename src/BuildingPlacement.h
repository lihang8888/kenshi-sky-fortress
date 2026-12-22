// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "MovementControls.h"
#include <cfloat>

namespace BuildingPlacement
{
    // Outdoor native creation reconstructs Y as terrain/water Y + this offset.
    // Recompute against the destination ground, including horizontal moves on slopes.
    inline bool HeightAboveGround(double worldY, double groundY, float& result)
    {
        if (!_finite(worldY) || !_finite(groundY)) return false;
        const double offset = worldY - groundY;
        if (!_finite(offset) || offset <= -FLT_MAX || offset >= FLT_MAX) return false;
        result = static_cast<float>(offset);
        return true;
    }

    inline bool Matches(const MovementControls::Vector& actual,
        const MovementControls::Vector& requested)
    {
        if (!actual.finite() || !requested.finite()) return false;
        const MovementControls::Vector delta = actual - requested;
        return delta.dot(delta) <= 0.05 * 0.05;
    }
}
