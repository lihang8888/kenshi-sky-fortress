// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <algorithm>
#include <cmath>
#include <float.h>

namespace DeckAirShadow
{
    inline bool IsFiniteScalar(float v)
    {
        return _finite(v) != 0;
    }

    struct LocalBounds
    {
        float minX, maxX, minZ, maxZ, minY;
        LocalBounds() : minX(0.0f), maxX(0.0f), minZ(0.0f), maxZ(0.0f), minY(0.0f) {}
        LocalBounds(float x0, float x1, float z0, float z1, float y0)
            : minX(x0), maxX(x1), minZ(z0), maxZ(z1), minY(y0) {}
    };

    inline LocalBounds BaseLocalBounds(bool isTwinAirship)
    {
        if(isTwinAirship)
            return LocalBounds(-520.0f, 520.0f, -840.0f, 630.0f, -64.0f);
        return LocalBounds(-200.0f, 200.0f, -200.0f, 200.0f, -16.0f);
    }

    inline void ExpandLocal(LocalBounds& b, float lx, float ly, float lz, float xzMargin, float yMargin)
    {
        if(!IsFiniteScalar(lx) || !IsFiniteScalar(ly) || !IsFiniteScalar(lz) ||
            !IsFiniteScalar(xzMargin) || !IsFiniteScalar(yMargin) ||
            xzMargin < 0.0f || yMargin < 0.0f)
            return;
        b.minX = (std::min)(b.minX, lx - xzMargin);
        b.maxX = (std::max)(b.maxX, lx + xzMargin);
        b.minZ = (std::min)(b.minZ, lz - xzMargin);
        b.maxZ = (std::max)(b.maxZ, lz + xzMargin);
        b.minY = (std::min)(b.minY, ly - yMargin);
    }

    inline void ExpandWorld(LocalBounds& b, float posX, float posY, float posZ,
        float c, float s, float wx, float wy, float wz, float xzMargin, float yMargin)
    {
        if(!IsFiniteScalar(posX) || !IsFiniteScalar(posY) || !IsFiniteScalar(posZ) ||
            !IsFiniteScalar(c) || !IsFiniteScalar(s) ||
            !IsFiniteScalar(wx) || !IsFiniteScalar(wy) || !IsFiniteScalar(wz))
            return;
        const float dx = wx - posX;
        const float dz = wz - posZ;
        const float lx = c * dx - s * dz;
        const float lz = s * dx + c * dz;
        const float ly = wy - posY;
        ExpandLocal(b, lx, ly, lz, xzMargin, yMargin);
    }

    struct Bounds
    {
        float centerX, centerZ, halfX, halfZ, cosYaw, sinYaw, bottomY;
        bool active;

        Bounds()
            : centerX(0.0f), centerZ(0.0f), halfX(0.0f), halfZ(0.0f),
              cosYaw(1.0f), sinYaw(0.0f), bottomY(0.0f), active(false) {}

        bool containsXZ(float wx, float wz, float extraMargin = 0.0f) const
        {
            if(!active || !IsFiniteScalar(wx) || !IsFiniteScalar(wz) || !IsFiniteScalar(extraMargin))
                return false;
            const float dx = wx - centerX;
            const float dz = wz - centerZ;
            const float lx = cosYaw * dx - sinYaw * dz;
            const float lz = sinYaw * dx + cosYaw * dz;
            return std::fabs(lx) <= halfX + extraMargin &&
                std::fabs(lz) <= halfZ + extraMargin;
        }

        bool hitRoof(float ox, float oy, float oz, float resultY, float& outBottomY) const
        {
            if(!active || !IsFiniteScalar(ox) || !IsFiniteScalar(oy) ||
                !IsFiniteScalar(oz) || !IsFiniteScalar(resultY))
                return false;
            if(oy >= bottomY - 2.0f || resultY < bottomY - 1.0f)
                return false;
            if(!containsXZ(ox, oz, 0.0f))
                return false;
            outBottomY = bottomY;
            return true;
        }

        // A ground agent can acquire the ship's physical floor while its
        // public navigation stays on terrain. This only selects a probe.
        bool splitGround(float x,float z,float movementY,float navY) const
        {
            float ignored=0;
            return movementY-navY>96.0f && hitRoof(x,navY,z,movementY,ignored);
        }

        bool verifiedLower(float navY,float y,bool hit,bool aborted,bool ship) const
        {
            return active && hit && !aborted && !ship && IsFiniteScalar(y) &&
                IsFiniteScalar(navY) && y<bottomY-2 && std::fabs(y-navY)<=80.0f;
        }

        bool clampProjectLimit(float ox, float oy, float oz, float limitHavok,
            float& outClampedLimit, float& outBottomY) const
        {
            if(!active || !IsFiniteScalar(ox) || !IsFiniteScalar(oy) ||
                !IsFiniteScalar(oz) || !IsFiniteScalar(limitHavok))
                return false;
            if(oy >= bottomY - 2.0f || limitHavok <= 0.0f)
                return false;
            if(!containsXZ(ox, oz, 24.0f))
                return false;
            const float maxSafeLimit = ((bottomY - 2.0f) - oy) * 0.1f;
            if(limitHavok <= maxSafeLimit)
                return false;
            outClampedLimit = maxSafeLimit;
            outBottomY = bottomY;
            return true;
        }

        bool blocksVerticalJump(float ox, float oy, float oz,
            float destX, float destY, float destZ, float& outBottomY) const
        {
            if(!active || !IsFiniteScalar(ox) || !IsFiniteScalar(oy) || !IsFiniteScalar(oz) ||
                !IsFiniteScalar(destX) || !IsFiniteScalar(destY) || !IsFiniteScalar(destZ))
                return false;
            if(oy >= bottomY - 2.0f || destY < bottomY - 1.0f)
                return false;
            if(!containsXZ(destX, destZ, 24.0f))
                return false;
            outBottomY = bottomY;
            return true;
        }

        bool safeClosestPointRadius(float ox, float oy, float oz, float radiusWorld,
            float& outSafeRadius, float& outBottomY) const
        {
            if(!active || !IsFiniteScalar(ox) || !IsFiniteScalar(oy) ||
                !IsFiniteScalar(oz) || !IsFiniteScalar(radiusWorld))
                return false;
            if(oy >= bottomY - 2.0f || radiusWorld <= 0.0f)
                return false;
            const float rawSafe = (bottomY - 2.0f) - oy;
            const float clamped = (std::min)(radiusWorld, (std::max)(1.0f, rawSafe));
            outSafeRadius = clamped;
            outBottomY = bottomY;
            return true;
        }
    };

    inline Bounds Finalize(float posX, float posY, float posZ, float c, float s, const LocalBounds& lb)
    {
        Bounds out;
        if(!IsFiniteScalar(posX) || !IsFiniteScalar(posY) || !IsFiniteScalar(posZ) ||
            !IsFiniteScalar(c) || !IsFiniteScalar(s) ||
            !IsFiniteScalar(lb.minX) || !IsFiniteScalar(lb.maxX) ||
            !IsFiniteScalar(lb.minZ) || !IsFiniteScalar(lb.maxZ) || !IsFiniteScalar(lb.minY) ||
            lb.maxX < lb.minX || lb.maxZ < lb.minZ)
            return out;
        const float midX = 0.5f * (lb.minX + lb.maxX);
        const float midZ = 0.5f * (lb.minZ + lb.maxZ);
        out.centerX = posX + c * midX + s * midZ;
        out.centerZ = posZ - s * midX + c * midZ;
        out.halfX = 0.5f * (lb.maxX - lb.minX);
        out.halfZ = 0.5f * (lb.maxZ - lb.minZ);
        out.cosYaw = c;
        out.sinYaw = s;
        out.bottomY = posY + lb.minY;
        out.active = true;
        return out;
    }
}
