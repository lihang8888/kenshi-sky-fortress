// SPDX-License-Identifier: GPL-3.0-or-later
#include "VehicleStairTower.h"
#include <cstdio>
#include <stdexcept>

static void Check(bool ok, const char* msg) { if(!ok) throw std::runtime_error(msg); }

struct StairGround
{
    int kind;
    explicit StairGround(int k) : kind(k) {}
    bool operator()(const VehicleStairTower::Vector& p, double& h, bool& wet) const
    {
        wet = false;
        if(kind == 0) { h = 0.0; return true; } // flat ground, 119 drop from root=103
        if(kind == 1) { h = -601.0; return true; } // tall cliff drop ~720 (> MAX_DROP 520)
        if(kind == 6) { h = -331.0; return true; } // extended 450 drop (<= MAX_DROP 520)
        if(kind == 2)
        {
            // Steep hillside: bow (+Z) is high ground (drop ~79), stern (-Z) is deep ravine (drop ~479)
            h = (p.z > 0.0) ? 40.0 : -360.0;
            return true;
        }
        if(kind == 3) { wet = true; h = 0.0; return true; } // all water
        if(kind == 4) { h = -700.0; return true; } // high cliff
        return false;
    }
};

int main()
{
    try
    {
        using namespace VehicleStairTower;
        Plan plan;

        // 1. Flat ground (root = 103, deck = 119)
        Check(SelectDrawbridgePlan(Vector(0, 103, 0), 0.0, StairGround(0), plan), "flat ground must yield drawbridge plan");
        Check(plan.valid && !plan.clampedMaxDrop && fabs(plan.drop - 119.0) < 1e-6, "flat ground exact 119 drop");
        Check(plan.slabs.size() == 2, "exactly 2 slabs (apron + continuous 50-deg stair)");
        Check(plan.slabs[0].kind == PART_APRON && plan.slabs[1].kind == PART_STAIR, "slab part kinds assigned");
        Check(plan.upperLength + plan.lowerLength > plan.stairLength, "telescoping flights overlap safely");
        Check(plan.seeds.size() >= 5, "seeds cover deck, apron, stair slope and exit");
        Check(plan.slabs[0].pitch == 0.0 && plan.slabs[1].pitch <= 0.90, "stair pitch <= 51.5 deg (10 deg margin below 60 deg limit)");
        Check(plan.slabs[1].pitch >= 0.85, "stair pitch >= 48.7 deg (steep compact companionway)");
        // Verify stair lowest corner penetrates ground by >= 20
        const BoxPart& stair = plan.slabs[1];
        double minY = 1e9;
        for(int sx = -1; sx <= 1; sx += 2)
            for(int sy = -1; sy <= 1; sy += 2)
                for(int sz = -1; sz <= 1; sz += 2)
                    minY = (std::min)(minY, stair.center.y + BoxCornerOffset(stair, sx, sy, sz).y);
        Check(minY <= -20.0, "stair penetrates ground deeply");
        Check(plan.groundExit.y == 0.0 && plan.deckEntry.y == 119.0, "endpoints match deck and ground");

        // 2. Hillside: bow (+Z) has drop ~79 whereas stern (-Z) has drop ~479, must select bow
        Check(SelectDrawbridgePlan(Vector(0, 103, 0), 0.35, StairGround(2), plan), "hillside must yield drawbridge plan");
        Check(!plan.clampedMaxDrop && plan.portIndex <= 2 && plan.drop < 120.0, "selects bow dry port within MAX_DROP");

        // 3. Flat ground picks port 0 (bow center, +Z) by default
        Check(SelectDrawbridgePlan(Vector(0, 103, 0), 0.0, StairGround(0), plan), "flat ground picks bow center port 0");
        Check(plan.portIndex == 0 && plan.outDir.z > 0.99 && !plan.fromWinch, "default port is bow center (+Z)");

        // 4. Winch pad placement on outer gasbag or elevated curb builds extended catwalk / inward ramp
        Plan winchFlush;
        Check(BuildWinchDrawbridgePlan(Vector(0, 103, 0), 0.0, Vector(620, 119, 0), Vector(1, 0, 0), 119.0, StairGround(0), winchFlush),
            "winch pad flush edge build");
        Check(winchFlush.fromWinch && winchFlush.inwardInset >= 180.0 && winchFlush.slabs.size() == 2 &&
            winchFlush.slabs[0].kind == PART_APRON && winchFlush.slabs[1].kind == PART_STAIR,
            "outer-edge winch extends inward catwalk onto main deck");

        Plan winchElevated;
        Check(BuildWinchDrawbridgePlan(Vector(0, 103, 0), 0.0, Vector(510, 150, 0), Vector(1, 0, 0), 119.0, StairGround(0), winchElevated),
            "elevated winch pad build");
        Check(winchElevated.fromWinch && winchElevated.slabs.size() == 4 &&
            winchElevated.slabs[0].kind == PART_APRON &&
            winchElevated.slabs[1].kind == PART_INWARD_RAMP &&
            winchElevated.slabs[2].kind == PART_APRON &&
            winchElevated.slabs[3].kind == PART_STAIR,
            "elevated winch generates apron + inward connector ramp + deck landing + 50-deg stair");

        // 4b. Stern ground 100m higher than bow ground must still keep bow center port 0 (never flip to stern)
        struct SternHighGround
        {
            bool operator()(const VehicleStairTower::Vector& p, double& h, bool& wet) const
            {
                wet = false;
                h = (p.z < 0.0) ? 100.0 : 0.0;
                return true;
            }
        };
        Check(SelectDrawbridgePlan(Vector(0, 103, 0), 0.0, SternHighGround(), plan) &&
            plan.portIndex == 0 && plan.outDir.z > 0.99, "bow center stays locked even when stern ground is higher");

        // 4c. Material-1 slab classification accepts triangle inside stair slab and rejects outside ground triangle
        Check(SelectDrawbridgePlan(Vector(0, 103, 0), 0.0, StairGround(0), plan), "drawbridge plan for slab test");
        const BoxPart& stSlab = plan.slabs[1];
        const Vector va = stSlab.center + BoxCornerOffset(stSlab, -1, 1, -1);
        const Vector vb = stSlab.center + BoxCornerOffset(stSlab, 1, 1, 0);
        const Vector vc = stSlab.center + BoxCornerOffset(stSlab, 0, 1, 1);
        Check(TriangleBelongsToSlabs(plan.slabs, va, vb, vc, 2.5), "stair slab triangle matched for material-1 tagging");
        Check(!TriangleBelongsToSlabs(plan.slabs, Vector(300, 0, 0), Vector(310, 0, 0), Vector(300, 0, 10), 2.5),
            "unrelated ground triangle excluded from material-1 tagging");

        // 5. Extended 450 drop succeeds unclamped; tall 720 drop, all-water, or unloaded ground STILL unconditionally deploys clamped at MAX_DROP=520 at bow center
        Check(SelectDrawbridgePlan(Vector(0, 103, 0), 0.0, StairGround(6), plan) &&
            !plan.clampedMaxDrop && plan.portIndex == 0 && fabs(plan.drop - 450.0) < 1e-6, "extended 450 drop stays unclamped under MAX_DROP=520");
        Check(SelectDrawbridgePlan(Vector(0, 103, 0), 0.0, StairGround(1), plan) &&
            plan.clampedMaxDrop && plan.portIndex == 0 && fabs(plan.drop - MAX_DROP) < 1e-6, "tall cliff clamps unconditionally to MAX_DROP");
        Check(SelectDrawbridgePlan(Vector(0, 103, 0), 0.0, StairGround(3), plan) &&
            plan.clampedMaxDrop && plan.portIndex == 0 && fabs(plan.drop - MAX_DROP) < 1e-6, "water deploys unconditionally clamped to MAX_DROP");
        Check(SelectDrawbridgePlan(Vector(0, 103, 0), 0.0, StairGround(5), plan) &&
            plan.clampedMaxDrop && plan.portIndex == 0 && fabs(plan.drop - MAX_DROP) < 1e-6, "unloaded ground deploys unconditionally clamped to MAX_DROP");

        std::puts("PASS VehicleStairTower: bow-default 50-deg drawbridge, material-1 slab bounds, winch edge catwalk/inward ramp, ground penetration, unconditional fallback");
        return 0;
    }
    catch(const std::exception& e)
    {
        std::printf("FAIL VehicleStairTower: %s\n", e.what());
        return 1;
    }
}
