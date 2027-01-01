// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "SkyGunDeckDimensions.h"
#include "SkyBattery.h"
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

    // Local coordinates identify a socket independently of preview order,
    // the mouse position during batch commit, or the renderer's current origin.
    inline int GunSocket(double x,double y,double z)
    {
        using namespace SkyGunDeck;
        if(!FiniteDouble(x) || !FiniteDouble(y) || !FiniteDouble(z)) return -1;
        if(y>0) return SkyBattery::find(x,y,z);
        const bool aft=z<0.0;
        // Preserve the original slot IDs. Bits 0, 1, 2 select starboard, aft and outboard.
        const double outboard=std::fabs(x)-Offset;
        const bool outer=outboard>Spacing*0.5;
        const double dz=z-(aft?AftRoot-Mount:BowRoot+Mount+(outer?BowStagger:0.0));
        const double dx=outboard-(outer?Spacing:0.0),dy=y-((aft?AftY:BowY)+MountLift);
        if(dx*dx+dy*dy+dz*dz>0.5*0.5) return -1;
        return (outer?4:0)+(aft?2:0)+(x>0.0?1:0);
    }

    // The factory receives terrain-relative Y and can run after the preview
    // disappears. Match only horizontal coordinates against a live socket.
    inline bool GunCommitMatch(int slot,int liveSlot,double dx,double dz)
    {
        return slot>=0 && slot<SkyBattery::End && liveSlot==slot && dx*dx+dz*dz<=0.25;
    }

    // Positive X pitch points +Z down. Yaw the whole frame for the stern,
    // including the pitch axis, so a rear mount never points upward.
    struct GunRotation
    {
        double w,x,y,z;
        explicit GunRotation(int slot)
        {
            using namespace SkyGunDeck;
            if(SkyBattery::ball(slot))
            {
                const SkyBattery::Mount mount(slot);
                const double half=.5*atan2(mount.dx,mount.dz);
                w=cos(half);x=z=0;y=sin(half);return;
            }
            const bool aft=(slot&2)!=0;
            w=aft?0:PitchCosHalf;x=aft?0:PitchSinHalf;
            y=aft?PitchCosHalf:0;z=aft?-PitchSinHalf:0;
        }
    };

    inline bool GunPoseValid(int socket,double x,double y,double z,
        double qw,double qx,double qy,double qz,bool attached)
    {
        if(!attached || socket<0 || GunSocket(x,y,z)!=socket) return false;
        const GunRotation expected(socket);
        const double norm=qw*qw+qx*qx+qy*qy+qz*qz;
        const double dot=qw*expected.w+qx*expected.x+qy*expected.y+qz*expected.z;
        return norm>0.99 && norm<1.01 && dot*dot>0.9999*norm;
    }

    // Old level turrets can occupy the same XZ without matching the new
    // socket elevation. Reserve them, but never use them for new placement.
    inline int OccupiedGunSocket(double x,double y,double z)
    {
        const int slot=GunSocket(x,y,z);
        if(slot>=0) return slot;
        const int legacy=GunSocket(x,y-1.1+SkyGunDeck::MountLift,z);
        return legacy<4?legacy:-1;
    }

    // During zone load the lowered gun may already exist but still be
    // waiting for its host. Never extend the generic deck bounding box.
    inline bool GunUsageSlot(double x,double y,double z,bool turret,bool sky)
    { return turret && sky && OccupiedGunSocket(x,y,z)>=0; }

    // Mouse-only volume around the pedestal and upper receiver. Ray is in
    // turret space. Limit is the nearest actual hit in world distance.
    inline bool GunMouseDistance(double x,double y,double z,double dx,double dy,double dz,
                                 double limit,double& distance,double& centre)
    {
        const double norm=dx*dx+dy*dy+dz*dz;
        if(!FiniteDouble(norm) || std::fabs(norm-1)>.001 || !FiniteDouble(limit) ||
           !FiniteDouble(x) || !FiniteDouble(y) || !FiniteDouble(z) || limit<=0) return false;
        bool found=false;
        const double heights[]={2.5,7.0};
        const double radii[]={2.5,3.5};
        for(int j=0;j<2;++j)
        {
            const double h=y-heights[j];
            const double along=-(x*dx+h*dy+z*dz)/norm;
            if(along<=0) continue;
            const double a=x+along*dx,b=h+along*dy,c=z+along*dz;
            const double chord=radii[j]*radii[j]-a*a-b*b-c*c;
            if(chord<0) continue;
            const double d=along-std::sqrt(chord/norm);
            if(d>.01 && d<limit)
            { distance=limit=d;centre=heights[j];found=true; }
        }
        return found;
    }

    // A second live preview on the same host may not take a reserved socket.
    template<class Map,class Preview,class Host>
    bool GunSocketBusy(const Map& previews,Preview self,Host host,int socket)
    {
        for(typename Map::const_iterator it=previews.begin();it!=previews.end();++it)
            if(it->first!=self && it->second.slot==socket && it->second.owner()==host) return true;
        return false;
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
