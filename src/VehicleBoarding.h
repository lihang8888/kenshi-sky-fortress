// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "VehicleCollision.h"
namespace VehicleBoarding
{
    using MovementControls::Vector;
    const double BOARDING_MARGIN = 100.0;
    const double SLOT_SPACING = 8.0;
    const double DROP_STEP = 12.0;
    const unsigned int DROP_SEARCH_LIMIT = 25;

    inline bool InPartMargin(const Vector& point, const VehicleCollision::Box& part, double margin)
    {
        if(!point.finite() || !VehicleCollision::Valid(part) || !_finite(margin) || margin < 0) return false;
        const double dx = point.x - part.center.x, dz = point.z - part.center.z;
        const double c = std::cos(part.yaw), s = std::sin(part.yaw);
        const double lx = c * dx - s * dz, lz = s * dx + c * dz;
        return fabs(lx) <= part.half.x + margin && fabs(lz) <= part.half.z + margin;
    }

    inline bool InFootprintMargin(const Vector& point, const VehicleCollision::Box* parts,
        unsigned int count, double margin = BOARDING_MARGIN)
    {
        if(!point.finite() || !parts || !count || !_finite(margin) || margin < 0) return false;
        for(unsigned int i = 0; i < count; ++i)
            if(InPartMargin(point, parts[i], margin)) return true;
        return false;
    }

    inline Vector SpiralGrid(unsigned int index, double spacing)
    {
        if(!_finite(spacing) || spacing <= 0) return Vector();
        int x = 0, z = 0, dx = 1, dz = 0;
        unsigned int leg = 1, legDone = 0, turns = 0;
        for(unsigned int step = 0; step < index; ++step)
        {
            x += dx;
            z += dz;
            if(++legDone == leg)
            {
                legDone = 0;
                const int nextDx = -dz;
                dz = dx;
                dx = nextDx;
                if(++turns % 2 == 0) ++leg;
            }
        }
        return Vector(x * spacing, 0.0, z * spacing);
    }

    inline Vector SlotOffset(unsigned int index, double spacing = SLOT_SPACING)
    {
        return SpiralGrid(index, spacing);
    }

    inline Vector DropSpiralOffset(unsigned int index, double step = DROP_STEP)
    {
        return SpiralGrid(index, step);
    }
}
