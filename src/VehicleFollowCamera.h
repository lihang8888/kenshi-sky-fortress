// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "MovementControls.h"
#include <algorithm>
#include <cfloat>
#include <cmath>

// Bounded ship-relative camera panning and follow bounds for WASD inspection
// while keeping the camera anchored to a moving ship.
namespace VehicleFollowCamera
{
    enum MotionChange { KEEP_VIEW, START_FOLLOW_FREE, STOP_TO_FREE };
    struct MotionSwitch
    {
        bool moving;
        MotionSwitch():moving(false) {}
        void reset() { moving=false; }
        MotionChange update(bool driving,bool active)
        {
            if(!driving) { reset();return KEEP_VIEW; }
            if(active==moving) return KEEP_VIEW;
            moving=active;
            return moving?START_FOLLOW_FREE:STOP_TO_FREE;
        }
    };

    inline double MaxHorizontalRadius(bool skyFortress, double hullRadius)
    {
        if(skyFortress) return 900.0;
        if(!_finite(hullRadius) || hullRadius <= 0.0) return 260.0;
        return (std::max)(260.0, hullRadius * 1.4);
    }

    inline void ClampOffset(double& localX, double& localY, double& localZ,
        double maxHorizRadius, double minY = -40.0, double maxY = 240.0)
    {
        if(!_finite(localX)) localX = 0.0;
        if(!_finite(localY)) localY = 0.0;
        if(!_finite(localZ)) localZ = 0.0;
        if(!_finite(maxHorizRadius) || maxHorizRadius <= 0.0)
        {
            localX = 0.0;
            localZ = 0.0;
        }
        else
        {
            const double len = std::sqrt(localX * localX + localZ * localZ);
            if(len > maxHorizRadius && len > 1e-9)
            {
                const double s = maxHorizRadius / len;
                localX *= s;
                localZ *= s;
            }
        }
        if(_finite(minY) && _finite(maxY) && minY <= maxY)
        {
            if(localY < minY) localY = minY;
            if(localY > maxY) localY = maxY;
        }
    }

    // Rotate a horizontal world pan delta (worldDx, worldDz) into the ship's local XZ frame
    // given ship heading yawRad (forward = (sin yaw, 0, cos yaw), right = (cos yaw, 0, -sin yaw)),
    // add to local offset, and clamp within the allowed circle.
    inline void ApplyWorldPan(double worldDx, double worldDz, double yawRad,
        double& localX, double& localZ, double maxHorizRadius)
    {
        if(!_finite(worldDx) || !_finite(worldDz) || !_finite(yawRad)) return;
        if(!_finite(localX)) localX = 0.0;
        if(!_finite(localZ)) localZ = 0.0;
        const double s = std::sin(yawRad);
        const double c = std::cos(yawRad);
        const double localDx = worldDx * c - worldDz * s;
        const double localDz = worldDx * s + worldDz * c;
        localX += localDx;
        localZ += localDz;
        double unusedY = 0.0;
        ClampOffset(localX, unusedY, localZ, maxHorizRadius, -40.0, 240.0);
    }
}
