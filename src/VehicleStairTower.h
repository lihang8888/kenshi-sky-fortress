// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "MovementControls.h"
#include <vector>
#include <cmath>
#include <algorithm>
#include <float.h>

namespace VehicleStairTower
{
    using MovementControls::Vector;
    // Keep the initial area rebuild separate from the interior jobs.
    // Interior requests share the native worker queue. Drain a bounded
    // batch before posting another, never release during a busy sample.
    struct InteriorQueue
    {
        enum { BATCH_SIZE=4 };
        unsigned int batches,idleFrames;
        float quiet;
        InteriorQueue():batches(0),idleFrames(0),quiet(0) {}
        void posted() { ++batches;idleFrames=0;quiet=0; }
        bool ready(bool generating,bool physicsQuiet,bool paused,bool observed,
                   bool last,float stepTime,float dt)
        {
            if(generating || !physicsQuiet || paused)
            { quiet=0;idleFrames=0;return false; }
            ++idleFrames;
            quiet+=dt>0 && dt<.25f?dt:0;
            const float fallback=last?.90f:.50f;
            if(!batches) return observed || stepTime>=fallback;
            // isGenerating can flicker between tasks. Wait for a stable
            // idle interval, including when a task finishes between frames.
            return idleFrames>=3 && quiet>=(last?.16f:.08f) && (observed || stepTime>=fallback);
        }
    };
    const double MIN_DROP = 20.0;
    const double MAX_DROP = 520.0;
    const double STAIR_ANGLE_RAD = 0.8726646259971648; // 50 deg (10 deg margin below Kenshi material-1 60 deg limit)
    const double STAIR_SLOPE_TAN = 1.19175359259421; // tan(50 deg)
    const double WALK_WIDTH = 36.0;
    const double APRON_WIDTH = 44.0;
    const double SLAB_THICK = 3.0;
    const double APRON_INSET = 64.0;
    const double APRON_OUT = 26.0;
    const double GROUND_PENETRATION = 28.0;
    const double GANTRY_HEIGHT = 74.0;

    enum PartKind
    {
        PART_APRON = 0,
        PART_STAIR = 1,
        PART_INWARD_RAMP = 2
    };

    struct BoxPart
    {
        Vector center, fullSize, hingeWorld;
        double yaw, pitch;
        PartKind kind;
        BoxPart() : yaw(0), pitch(0), kind(PART_APRON) {}
    };

    struct Plan
    {
        bool valid, clampedMaxDrop, fromWinch;
        double drop, stairLength, upperLength, lowerLength, baseYaw, stairPitch, inwardInset;
        int portIndex;
        Vector origin, outDir, uAxis, hingeWorld, deckEntry, groundExit, minBounds, maxBounds;
        std::vector<BoxPart> slabs;
        std::vector<Vector> seeds;
        Plan() : valid(false), clampedMaxDrop(false), fromWinch(false), drop(0), stairLength(0),
            upperLength(0), lowerLength(0), baseYaw(0), stairPitch(0), inwardInset(APRON_INSET), portIndex(-1) {}
    };

    inline Vector LocalToWorld(const Vector& origin, const Vector& uAxis, const Vector& wAxis,
        double u, double y, double w)
    {
        return Vector(origin.x + uAxis.x * u + wAxis.x * w, y, origin.z + uAxis.z * u + wAxis.z * w);
    }

    inline void IncludePoint(Vector& lo, Vector& hi, bool& has, const Vector& p, double margin = 0.0)
    {
        const Vector m(margin, margin, margin);
        if(!has) { has = true; lo = p - m; hi = p + m; return; }
        lo.x = (std::min)(lo.x, p.x - margin); lo.y = (std::min)(lo.y, p.y - margin); lo.z = (std::min)(lo.z, p.z - margin);
        hi.x = (std::max)(hi.x, p.x + margin); hi.y = (std::max)(hi.y, p.y + margin); hi.z = (std::max)(hi.z, p.z + margin);
    }

    inline BoxPart MakeFlatSlab(const Vector& origin, const Vector& uAxis, const Vector& wAxis,
        double uCenter, double ySurface, double wCenter, double widthU, double lengthW, double baseYaw)
    {
        BoxPart box;
        box.center = LocalToWorld(origin, uAxis, wAxis, uCenter, ySurface - 0.5 * SLAB_THICK, wCenter);
        box.fullSize = Vector(widthU, SLAB_THICK, lengthW);
        box.yaw = baseYaw;
        box.pitch = 0.0;
        return box;
    }

    inline BoxPart MakeSlopedSlab(const Vector& origin, const Vector& uAxis, const Vector& wAxis,
        double uCenter, double yTop, double wStart, double yBot, double wEnd,
        double width, double extraOverlap, double baseYaw)
    {
        const double dw = wEnd - wStart;
        const double dy = yTop - yBot;
        const double run = fabs(dw);
        const double yawOffset = (dw >= 0.0) ? 0.0 : 3.1415926535897932;
        const double length = std::sqrt(run * run + dy * dy) + extraOverlap;
        const double pitch = std::atan2(dy, (std::max)(0.01, run));
        const double cp = std::cos(pitch), sp = std::sin(pitch);
        const double wMid = 0.5 * (wStart + wEnd) - (dw >= 0.0 ? 1.0 : -1.0) * 0.5 * SLAB_THICK * sp;
        const double yMid = 0.5 * (yTop + yBot) - 0.5 * SLAB_THICK * cp;
        BoxPart box;
        box.center = LocalToWorld(origin, uAxis, wAxis, uCenter, yMid, wMid);
        box.fullSize = Vector(width, SLAB_THICK, length);
        box.yaw = baseYaw + yawOffset;
        box.pitch = pitch;
        return box;
    }

    inline Vector BoxCornerOffset(const BoxPart& box, int sx, int sy, int sz)
    {
        const double lx = sx * 0.5 * box.fullSize.x;
        const double ly = sy * 0.5 * box.fullSize.y;
        const double lz = sz * 0.5 * box.fullSize.z;
        const double cp = std::cos(box.pitch), sp = std::sin(box.pitch);
        const double px = lx;
        const double py = cp * ly - sp * lz;
        const double pz = sp * ly + cp * lz;
        const double cy = std::cos(box.yaw), syaw = std::sin(box.yaw);
        return Vector(cy * px + syaw * pz, py, -syaw * px + cy * pz);
    }

    // Invert the same yaw and pitch used for the physical box. The
    // world-aligned envelope also contains the ground under the whole ramp.
    inline bool OnWalkSurface(const Plan& plan,const Vector& feet)
    {
        if(!plan.valid || !feet.finite()) return false;
        for(size_t i=0;i<plan.slabs.size();++i)
        {
            const BoxPart& part=plan.slabs[i];
            const Vector d=feet-part.center;
            const double u=cos(part.yaw)*d.x-sin(part.yaw)*d.z;
            const double w=sin(part.yaw)*d.x+cos(part.yaw)*d.z;
            const double along=cos(part.pitch)*w-sin(part.pitch)*d.y;
            const double normal=sin(part.pitch)*w+cos(part.pitch)*d.y-.5*part.fullSize.y;
            if(fabs(u)>.5*part.fullSize.x+6 || fabs(along)>.5*part.fullSize.z+8 ||
               normal < -8 || normal > 10) continue;
            // The last part is deliberately buried for terrain stitching.
            if(part.kind==PART_STAIR && !plan.clampedMaxDrop &&
               (feet-plan.hingeWorld).dot(plan.outDir)>=plan.drop/STAIR_SLOPE_TAN &&
               fabs(feet.y-plan.groundExit.y)<=6) continue;
            return true;
        }
        return false;
    }

    inline void ComputeBounds(Plan& plan)
    {
        bool has = false;
        Vector lo, hi;
        for(size_t i = 0; i < plan.slabs.size(); ++i)
        {
            const BoxPart& b = plan.slabs[i];
            for(int sx = -1; sx <= 1; sx += 2)
                for(int sy = -1; sy <= 1; sy += 2)
                    for(int sz = -1; sz <= 1; sz += 2)
                        IncludePoint(lo, hi, has, b.center + BoxCornerOffset(b, sx, sy, sz), 2.0);
        }
        IncludePoint(lo, hi, has, plan.deckEntry, 6.0);
        IncludePoint(lo, hi, has, plan.groundExit, 6.0);
        IncludePoint(lo, hi, has, plan.origin + Vector(0.0, GANTRY_HEIGHT, 0.0), 4.0);
        plan.minBounds = lo;
        plan.maxBounds = hi;
    }

    inline bool BuildDrawbridge(const Vector& origin, const Vector& outDir, double rawDrop,
        int portIndex, bool clampedMaxDrop, Plan& out,
        double inwardInset = APRON_INSET, double deckTopY = 0.0, bool hasDeckTopY = false, bool fromWinch = false)
    {
        const double len = std::sqrt(outDir.x * outDir.x + outDir.z * outDir.z);
        if(!origin.finite() || len < 1e-6 || !_finite(rawDrop)) return false;
        const Vector wAxis(outDir.x / len, 0.0, outDir.z / len);
        const Vector uAxis(wAxis.z, 0.0, -wAxis.x);
        const double baseYaw = std::atan2(wAxis.x, wAxis.z);
        const double inset = (std::max)(APRON_INSET, (std::min)(240.0, inwardInset));
        const double drop = (std::max)(MIN_DROP, (std::min)(MAX_DROP, rawDrop));
        const double totalVert = drop + GROUND_PENETRATION;
        const double totalRun = totalVert / STAIR_SLOPE_TAN;
        const double groundRun = drop / STAIR_SLOPE_TAN;

        Plan plan;
        plan.drop = drop;
        plan.clampedMaxDrop = clampedMaxDrop;
        plan.fromWinch = fromWinch;
        plan.inwardInset = inset;
        plan.portIndex = portIndex;
        plan.origin = origin;
        plan.outDir = wAxis;
        plan.uAxis = uAxis;
        plan.baseYaw = baseYaw;
        plan.hingeWorld = LocalToWorld(origin, uAxis, wAxis, 0.0, origin.y, APRON_OUT);
        plan.groundExit = LocalToWorld(origin, uAxis, wAxis, 0.0, origin.y - drop, APRON_OUT + groundRun + 22.0);

        const bool slopedConnector = hasDeckTopY && fabs(origin.y - deckTopY) > 2.5 && fabs(origin.y - deckTopY) <= 120.0;
        const double apronTopY = fromWinch ? (origin.y - 0.1) : origin.y;

        if(!slopedConnector)
        {
            const double wStart = -inset;
            const double wEnd = APRON_OUT + 4.0;
            BoxPart apron = MakeFlatSlab(origin, uAxis, wAxis, 0.0, apronTopY,
                0.5 * (wStart + wEnd), APRON_WIDTH, wEnd - wStart, baseYaw);
            apron.kind = PART_APRON;
            apron.hingeWorld = origin;
            plan.slabs.push_back(apron);

            plan.deckEntry = LocalToWorld(origin, uAxis, wAxis, 0.0, origin.y, -(inset - 14.0));
            for(double w = -(inset - 14.0); w <= 12.0; w += 32.0)
                plan.seeds.push_back(LocalToWorld(origin, uAxis, wAxis, 0.0, origin.y, w));
        }
        else
        {
            const double thresholdIn = -26.0;
            const double wEnd = APRON_OUT + 4.0;
            BoxPart apron = MakeFlatSlab(origin, uAxis, wAxis, 0.0, apronTopY,
                0.5 * (thresholdIn + wEnd), APRON_WIDTH, wEnd - thresholdIn, baseYaw);
            apron.kind = PART_APRON;
            apron.hingeWorld = origin;
            plan.slabs.push_back(apron);

            const double dh = fabs(origin.y - deckTopY);
            const double rampRun = (std::max)(26.0, dh / 0.85);
            const double rampEndW = -22.0 - rampRun;
            BoxPart conn = MakeSlopedSlab(origin, uAxis, wAxis, 0.0, origin.y, -22.0, deckTopY, rampEndW,
                APRON_WIDTH, 6.0, baseYaw);
            conn.kind = PART_INWARD_RAMP;
            conn.hingeWorld = LocalToWorld(origin, uAxis, wAxis, 0.0, origin.y, -22.0);
            plan.slabs.push_back(conn);

            const double padIn = (std::min)(-inset, rampEndW - 44.0);
            BoxPart deckPad = MakeFlatSlab(origin, uAxis, wAxis, 0.0, deckTopY,
                0.5 * (padIn + rampEndW + 4.0), APRON_WIDTH, (rampEndW + 4.0) - padIn, baseYaw);
            deckPad.kind = PART_APRON;
            deckPad.hingeWorld = LocalToWorld(origin, uAxis, wAxis, 0.0, deckTopY, rampEndW);
            plan.slabs.push_back(deckPad);

            plan.inwardInset = -padIn;
            plan.deckEntry = LocalToWorld(origin, uAxis, wAxis, 0.0, deckTopY, padIn + 14.0);
            plan.seeds.push_back(plan.deckEntry);
            plan.seeds.push_back(LocalToWorld(origin, uAxis, wAxis, 0.0, 0.5 * (origin.y + deckTopY), -22.0 - 0.5 * rampRun));
            plan.seeds.push_back(LocalToWorld(origin, uAxis, wAxis, 0.0, origin.y, 4.0));
        }

        // Final slab: continuous 50-deg telescoping stair slope into the ground
        {
            BoxPart stair = MakeSlopedSlab(origin, uAxis, wAxis, 0.0, origin.y,
                APRON_OUT, origin.y - totalVert, APRON_OUT + totalRun, WALK_WIDTH, 8.0, baseYaw);
            stair.kind = PART_STAIR;
            stair.hingeWorld = plan.hingeWorld;
            plan.stairPitch = stair.pitch;
            plan.stairLength = std::sqrt(totalRun * totalRun + totalVert * totalVert);
            plan.upperLength = 0.56 * plan.stairLength;
            plan.lowerLength = 0.54 * plan.stairLength;
            plan.slabs.push_back(stair);
        }

        for(int s = 1; s <= 3; ++s)
        {
            const double t = 0.25 * s;
            plan.seeds.push_back(LocalToWorld(origin, uAxis, wAxis, 0.0,
                origin.y - drop * t, APRON_OUT + groundRun * t));
        }
        plan.seeds.push_back(plan.groundExit);

        plan.valid = true;
        ComputeBounds(plan);
        out = plan;
        return true;
    }

    inline bool PointInsideSlabExpanded(const BoxPart& box, const Vector& worldPt, double margin)
    {
        if(!box.center.finite() || !box.fullSize.finite() || !worldPt.finite() || !_finite(box.yaw) || !_finite(box.pitch) || !_finite(margin) || margin < 0.0)
            return false;
        const Vector d = worldPt - box.center;
        const double cy = std::cos(box.yaw), syaw = std::sin(box.yaw);
        const double ax = cy * d.x - syaw * d.z;
        const double ay = d.y;
        const double az = syaw * d.x + cy * d.z;
        const double cp = std::cos(box.pitch), sp = std::sin(box.pitch);
        const double lx = ax;
        const double ly = cp * ay + sp * az;
        const double lz = -sp * ay + cp * az;
        return fabs(lx) <= 0.5 * box.fullSize.x + margin &&
            fabs(ly) <= 0.5 * box.fullSize.y + margin &&
            fabs(lz) <= 0.5 * box.fullSize.z + margin;
    }

    inline bool TriangleBelongsToSlabs(const std::vector<BoxPart>& slabs, const Vector& a, const Vector& b, const Vector& c, double margin)
    {
        for(size_t i = 0; i < slabs.size(); ++i)
        {
            if(PointInsideSlabExpanded(slabs[i], a, margin) &&
                PointInsideSlabExpanded(slabs[i], b, margin) &&
                PointInsideSlabExpanded(slabs[i], c, margin))
                return true;
        }
        return false;
    }

    template<class Surface>
    inline bool BuildWinchDrawbridgePlan(const Vector& shipRoot, double shipHeading,
        const Vector& winchPos, const Vector& winchOutDir, double deckTopY, Surface ground, Plan& out)
    {
        const double outLen = std::sqrt(winchOutDir.x * winchOutDir.x + winchOutDir.z * winchOutDir.z);
        if(!shipRoot.finite() || !_finite(shipHeading) || !winchPos.finite() || outLen < 1e-6 || !_finite(deckTopY))
            return false;
        const Vector wAxis(winchOutDir.x / outLen, 0.0, winchOutDir.z / outLen);
        const Vector bow(std::sin(shipHeading), 0.0, std::cos(shipHeading));
        const Vector right(bow.z, 0.0, -bow.x);

        double neededDist = 0.0;
        for(double d = 0.0; d <= 200.0; d += 16.0)
        {
            const Vector pt = winchPos - wAxis * d - shipRoot;
            const double lx = fabs(pt.x * right.x + pt.z * right.z);
            const double lz = fabs(pt.x * bow.x + pt.z * bow.z);
            neededDist = d;
            if(lx <= 450.0 && lz <= 550.0) break;
        }
        const double inwardInset = (std::max)(APRON_INSET, (std::min)(220.0, neededDist + 42.0));

        const Vector probe1 = winchPos + wAxis * (APRON_OUT + 90.0);
        double gh = 0.0;
        bool wet = false;
        bool found = ground(probe1, gh, wet) && _finite(gh);
        double drop = MAX_DROP;
        bool clamped = true;
        if(found)
        {
            double estDrop = winchPos.y - gh;
            const double estRun = (std::max)(20.0, (std::min)(MAX_DROP, estDrop)) / STAIR_SLOPE_TAN;
            const Vector probe2 = winchPos + wAxis * (APRON_OUT + estRun + 14.0);
            double gh2 = gh;
            bool wet2 = wet;
            if(ground(probe2, gh2, wet2) && _finite(gh2))
            {
                gh = gh2;
                wet = wet2;
                estDrop = winchPos.y - gh2;
            }
            if(!wet)
            {
                clamped = (estDrop > MAX_DROP);
                drop = (std::max)(MIN_DROP, (std::min)(MAX_DROP, estDrop));
            }
        }
        return BuildDrawbridge(winchPos, wAxis, drop, 100, clamped, out, inwardInset, deckTopY, true, true);
    }

    template<class Surface>
    inline bool SelectDrawbridgePlan(const Vector& root, double heading, Surface ground, Plan& out)
    {
        if(!root.finite() || !_finite(heading)) return false;
        const Vector bow(std::sin(heading), 0.0, std::cos(heading));
        const Vector stern(-bow.x, 0.0, -bow.z);
        const Vector right(bow.z, 0.0, -bow.x);

        // Strictly bow ports only; bow center (port 0) always wins when dry and within MAX_DROP.
        struct Port { double x, z; bool isBow; };
        static const Port ports[3] = {
            { 0.0, 638.0, true },
            { -160.0, 638.0, true },
            { 160.0, 638.0, true }
        };

        int bestPort = -1;
        double bestDrop = MAX_DROP;
        double bestScore = 1e12;
        int fallbackDryPort = -1;
        double fallbackDrop = MAX_DROP;

        for(int p = 0; p < 3; ++p)
        {
            const Vector outDir = bow;
            const Vector origin = root + Vector(0.0, 16.0, 0.0) + right * ports[p].x + bow * ports[p].z;
            const Vector probe1 = origin + outDir * (APRON_OUT + 90.0);
            double gh = 0.0;
            bool wet = false;
            if(!ground(probe1, gh, wet) || !_finite(gh)) continue;
            double estDrop = origin.y - gh;
            const double estRun = (std::max)(20.0, (std::min)(MAX_DROP, estDrop)) / STAIR_SLOPE_TAN;
            const Vector probe2 = origin + outDir * (APRON_OUT + estRun + 14.0);
            double gh2 = gh;
            bool wet2 = wet;
            if(ground(probe2, gh2, wet2) && _finite(gh2))
            {
                gh = gh2;
                wet = wet2;
                estDrop = origin.y - gh2;
            }
            if(wet) continue;

            if(estDrop < fallbackDrop)
            {
                fallbackDrop = estDrop;
                fallbackDryPort = p;
            }
            if(estDrop <= MAX_DROP)
            {
                const double clipped = (std::max)(MIN_DROP, estDrop);
                const double score = clipped - (p == 0 ? 10000.0 : 0.0);
                if(score < bestScore)
                {
                    bestScore = score;
                    bestDrop = clipped;
                    bestPort = p;
                }
            }
        }

        if(bestPort >= 0)
        {
            const Vector outDir = ports[bestPort].isBow ? bow : stern;
            const Vector origin = root + Vector(0.0, 16.0, 0.0) + right * ports[bestPort].x + bow * ports[bestPort].z;
            return BuildDrawbridge(origin, outDir, bestDrop, bestPort, false, out, APRON_INSET, root.y + 16.0, true, false);
        }

        const int portIdx = (fallbackDryPort >= 0) ? fallbackDryPort : 0;
        const Vector outDir = ports[portIdx].isBow ? bow : stern;
        const Vector origin = root + Vector(0.0, 16.0, 0.0) + right * ports[portIdx].x + bow * ports[portIdx].z;
        const double clampedDrop = (fallbackDryPort >= 0) ? (std::max)(MIN_DROP, (std::min)(MAX_DROP, fallbackDrop)) : MAX_DROP;
        return BuildDrawbridge(origin, outDir, clampedDrop, portIdx, true, out, APRON_INSET, root.y + 16.0, true, false);
    }
}
