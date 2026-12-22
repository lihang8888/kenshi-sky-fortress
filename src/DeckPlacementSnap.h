// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <cmath>
#include <cstdlib>
#include <float.h>

namespace DeckPlacementSnap
{
    struct PointXZ
    {
        double x;
        double z;
        PointXZ() : x(0.0), z(0.0) {}
        PointXZ(double px, double pz) : x(px), z(pz) {}
    };

    inline bool FiniteDouble(double v)
    {
        return _finite(v) != 0;
    }

    inline PointXZ WorldToLocalXZ(double centerX, double centerZ, double yaw, double worldX, double worldZ)
    {
        const double dx = worldX - centerX;
        const double dz = worldZ - centerZ;
        const double c = std::cos(yaw);
        const double s = std::sin(yaw);
        return PointXZ(c * dx - s * dz, s * dx + c * dz);
    }

    inline PointXZ LocalToWorldXZ(double centerX, double centerZ, double yaw, double localX, double localZ)
    {
        const double c = std::cos(yaw);
        const double s = std::sin(yaw);
        return PointXZ(centerX + c * localX + s * localZ, centerZ - s * localX + c * localZ);
    }

    inline bool ClampToDeckEdgeXZ(
        double centerX,
        double centerZ,
        double yaw,
        double halfX,
        double halfZ,
        double clampMargin,
        double stickyExtra,
        double worldX,
        double worldZ,
        double& outWorldX,
        double& outWorldZ)
    {
        if (!FiniteDouble(centerX) || !FiniteDouble(centerZ) || !FiniteDouble(yaw) ||
            !FiniteDouble(halfX) || !FiniteDouble(halfZ) || !FiniteDouble(clampMargin) ||
            !FiniteDouble(stickyExtra) || !FiniteDouble(worldX) || !FiniteDouble(worldZ) ||
            halfX <= 0.0 || halfZ <= 0.0 || clampMargin < 0.0 || stickyExtra < 0.0)
        {
            return false;
        }
        const PointXZ local = WorldToLocalXZ(centerX, centerZ, yaw, worldX, worldZ);
        const double clampHalfX = halfX + clampMargin;
        const double clampHalfZ = halfZ + clampMargin;
        if (std::fabs(local.x) > clampHalfX + stickyExtra || std::fabs(local.z) > clampHalfZ + stickyExtra)
            return false;
        double clx = local.x;
        double clz = local.z;
        if (clx < -clampHalfX) clx = -clampHalfX;
        else if (clx > clampHalfX) clx = clampHalfX;
        if (clz < -clampHalfZ) clz = -clampHalfZ;
        else if (clz > clampHalfZ) clz = clampHalfZ;
        const PointXZ snapped = LocalToWorldXZ(centerX, centerZ, yaw, clx, clz);
        outWorldX = snapped.x;
        outWorldZ = snapped.z;
        return true;
    }

    inline bool SanitizeTownZoneEntry(int centerX, int centerY, int& x, int& y)
    {
        // Vanilla TownBase::loadState (0x36FF5C / 0x36FF70) jumps back to the loop
        // header without incrementing esi whenever |center - zz| > 2.
        const int dx = (centerX >= x) ? (centerX - x) : (x - centerX);
        const int dy = (centerY >= y) ? (centerY - y) : (y - centerY);
        if (dx > 2 || dy > 2)
        {
            x = centerX;
            y = centerY;
            return true;
        }
        return false;
    }

    struct MountNodeCandidate
    {
        double x;
        double y;
        double z;
    };

    inline int PickMountNodeAlongRay(
        double ox, double oy, double oz,
        double dx, double dy, double dz,
        const MountNodeCandidate* nodes,
        size_t count,
        double maxRayDist)
    {
        if (!nodes || count == 0 || !FiniteDouble(ox) || !FiniteDouble(oy) || !FiniteDouble(oz) ||
            !FiniteDouble(dx) || !FiniteDouble(dy) || !FiniteDouble(dz) || !FiniteDouble(maxRayDist) ||
            maxRayDist <= 1.0)
        {
            return -1;
        }
        const double dlen = std::sqrt(dx * dx + dy * dy + dz * dz);
        if (!FiniteDouble(dlen) || dlen <= 1e-9) return -1;
        const double ux = dx / dlen;
        const double uy = dy / dlen;
        const double uz = dz / dlen;

        int bestIdx = -1;
        double bestRatio = 1e9;
        double bestT = 1e9;
        for (size_t i = 0; i < count; ++i)
        {
            const double nx = nodes[i].x;
            const double ny = nodes[i].y;
            const double nz = nodes[i].z;
            if (!FiniteDouble(nx) || !FiniteDouble(ny) || !FiniteDouble(nz)) continue;
            const double rx = nx - ox;
            const double ry = ny - oy;
            const double rz = nz - oz;
            const double t = rx * ux + ry * uy + rz * uz;
            if (t <= 1.0 || t >= maxRayDist) continue;
            const double px = rx - t * ux;
            const double py = ry - t * uy;
            const double pz = rz - t * uz;
            const double perp = std::sqrt(px * px + py * py + pz * pz);
            double tol = t * 0.055;
            if (tol < 24.0) tol = 24.0;
            else if (tol > 90.0) tol = 90.0;
            if (perp > tol) continue;
            const double ratio = perp / tol;
            if (bestIdx < 0 ||
                (std::fabs(ratio - bestRatio) < 0.08 ? (t < bestT) : (ratio < bestRatio)))
            {
                bestIdx = static_cast<int>(i);
                bestRatio = ratio;
                bestT = t;
            }
        }
        return bestIdx;
    }

    inline bool ResolveDeckTerrainRendererHeight(
        double posY,
        double deckTopY,
        bool hasActiveOffset,
        double& outHeight)
    {
        if (!FiniteDouble(posY) || !FiniteDouble(deckTopY))
            return false;
        if (posY < deckTopY - 80.0 || posY > deckTopY + 180.0)
            return false;
        const double snapTol = hasActiveOffset ? 35.0 : 30.0;
        if (std::fabs(posY - deckTopY) <= snapTol)
        {
            outHeight = deckTopY;
            return true;
        }
        outHeight = posY;
        return true;
    }
}
