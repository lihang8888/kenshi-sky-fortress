// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "DeckRigid.h"
#include <vector>
#include <cmath>

namespace DeckFlightDeferral
{
    using MovementControls::Vector;

    struct BoxInfo
    {
        double minX, maxX, minY, maxY, minZ, maxZ;
        BoxInfo() : minX(0), maxX(0), minY(0), maxY(0), minZ(0), maxZ(0) {}
        BoxInfo(double x0, double x1, double y0, double y1, double z0, double z1)
            : minX(x0), maxX(x1), minY(y0), maxY(y1), minZ(z0), maxZ(z1) {}
    };

    struct PropInfo
    {
        size_t index;
        BoxInfo bounds;
        bool isHostVehicle;
        bool isDrivable;
        bool isGangwayWinch;
        bool hasInterior;
        bool isDoor;
        bool isTurret;
        bool isFurnitureOf;
        bool isInsideBuilding;
        bool isPureFixtureClass;
        bool isStructuralCategory;
        PropInfo()
            : index(0), isHostVehicle(false), isDrivable(false), isGangwayWinch(false),
              hasInterior(false), isDoor(false), isTurret(false),
              isFurnitureOf(false), isInsideBuilding(false),
              isPureFixtureClass(false), isStructuralCategory(false) {}
    };

    inline bool OverlapXZ(const BoxInfo& a, const BoxInfo& b, double margin)
    {
        return a.maxX + margin >= b.minX && b.maxX + margin >= a.minX &&
               a.maxZ + margin >= b.minZ && b.maxZ + margin >= a.minZ;
    }

    // Conservative flight-mode PhysX deferral classifier:
    // Default is FALSE (load-bearing -> keeps real-time PhysX during flight).
    // Returns TRUE only for pure non-load-bearing props/furniture/storage/machines
    // that have nothing stacked on top of them and no crew standing on/against them.
    inline bool ShouldDeferFlightPhysics(const PropInfo& p, const std::vector<PropInfo>& allProps,
        const std::vector<Vector>& crewPositions, const std::vector<size_t>* candidates=NULL)
    {
        if(p.isHostVehicle || p.isDrivable || p.isGangwayWinch || p.hasInterior || p.isDoor || p.isTurret)
            return false;
        if(p.isStructuralCategory && !p.isFurnitureOf && !p.isInsideBuilding)
            return false;
        if(!p.isPureFixtureClass && !p.isFurnitureOf && !p.isInsideBuilding)
            return false;

        const size_t count=candidates?candidates->size():allProps.size();
        for(size_t i = 0; i < count; ++i)
        {
            const PropInfo& other = allProps[candidates?(*candidates)[i]:i];
            if(other.index == p.index) continue;
            // Enclosing interior shell spans floor-to-roof around indoor props, not stacked on them.
            if(other.hasInterior && other.bounds.minY <= p.bounds.minY + 4.0 && other.bounds.maxY >= p.bounds.maxY - 4.0)
                continue;
            if(OverlapXZ(p.bounds, other.bounds, 2.0) &&
               other.bounds.minY >= p.bounds.maxY - 4.0 &&
               other.bounds.minY <= p.bounds.maxY + 8.0)
                return false;
        }

        for(size_t i = 0; i < crewPositions.size(); ++i)
        {
            const Vector& c = crewPositions[i];
            if(c.x >= p.bounds.minX - 3.0 && c.x <= p.bounds.maxX + 3.0 &&
               c.z >= p.bounds.minZ - 3.0 && c.z <= p.bounds.maxZ + 3.0 &&
               c.y >= p.bounds.minY - 2.0 && c.y <= p.bounds.maxY + 12.0)
                return false;
        }
        return true;
    }

    struct PickBox
    {
        Vector localMin, localMax;
        PickBox() {}
        PickBox(const Vector& lo, const Vector& hi) : localMin(lo), localMax(hi) {}
    };

    struct RayHit
    {
        bool hit;
        double distance;
        Vector localNormal;
        RayHit() : hit(false), distance(0.0) {}
    };

    inline RayHit IntersectLocalRayBox(const Vector& localOrigin, const Vector& localDir,
        const Vector& bmin, const Vector& bmax)
    {
        RayHit res;
        if(!localOrigin.finite() || !localDir.finite() || !bmin.finite() || !bmax.finite()) return res;
        const double lenSq = localDir.x * localDir.x + localDir.y * localDir.y + localDir.z * localDir.z;
        if(lenSq < 1e-12) return res;
        const double invLen = 1.0 / std::sqrt(lenSq);
        const double ox = localOrigin.x, oy = localOrigin.y, oz = localOrigin.z;
        const double dx = localDir.x * invLen, dy = localDir.y * invLen, dz = localDir.z * invLen;

        const double oArr[3] = { ox, oy, oz };
        const double dArr[3] = { dx, dy, dz };
        const double minArr[3] = { bmin.x, bmin.y, bmin.z };
        const double maxArr[3] = { bmax.x, bmax.y, bmax.z };

        double tMin = -1e30;
        double tMax = 1e30;
        int hitAxis = 1;
        double hitSign = 1.0;

        for(int axis = 0; axis < 3; ++axis)
        {
            if(std::fabs(dArr[axis]) < 1e-9)
            {
                if(oArr[axis] < minArr[axis] || oArr[axis] > maxArr[axis])
                    return res;
            }
            else
            {
                const double invD = 1.0 / dArr[axis];
                double t0 = (minArr[axis] - oArr[axis]) * invD;
                double t1 = (maxArr[axis] - oArr[axis]) * invD;
                double s0 = -1.0;
                if(t0 > t1)
                {
                    const double tmp = t0; t0 = t1; t1 = tmp;
                    s0 = 1.0;
                }
                if(t0 > tMin)
                {
                    tMin = t0;
                    hitAxis = axis;
                    hitSign = s0;
                }
                if(t1 < tMax)
                    tMax = t1;
                if(tMin > tMax)
                    return res;
            }
        }
        if(tMax < 0.0) return res;
        res.hit = true;
        res.distance = (tMin >= 0.0) ? tMin : 0.0;
        if(tMin < 0.0)
        {
            res.localNormal = Vector(-dx, -dy, -dz);
        }
        else
        {
            double n[3] = { 0.0, 0.0, 0.0 };
            n[hitAxis] = hitSign;
            res.localNormal = Vector(n[0], n[1], n[2]);
        }
        return res;
    }

    inline void RestoreWorldPose(const DeckRigid::Transform& shipDelta,
        const Vector& capturedPos, const DeckRigid::Matrix& capturedRot,
        Vector& outWorldPos, DeckRigid::Matrix& outWorldRot)
    {
        outWorldPos = shipDelta.point(capturedPos);
        outWorldRot = capturedRot.rotated(shipDelta);
    }
}
