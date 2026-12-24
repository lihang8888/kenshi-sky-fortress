// SPDX-License-Identifier: GPL-3.0-or-later
#include "DeckAirShadow.h"
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>

namespace
{
    void Require(bool condition, const char* message)
    {
        if(!condition)
        {
            std::cerr << "FAIL DeckAirShadow: " << message << '\n';
            std::exit(1);
        }
    }

    bool Near(double a, double b, double eps = 1e-2)
    {
        return std::fabs(a - b) <= eps;
    }
}

int main()
{
    const float nanVal = std::numeric_limits<float>::quiet_NaN();

    DeckAirShadow::Bounds ship;
    ship.active=true;ship.centerX=53187.7f;ship.centerZ=-92378.2f;
    ship.halfX=912;ship.halfZ=890;ship.bottomY=1318.01f;
    Require(ship.splitGround(53858.7f,-92695.8f,1347,1060.75f),"203 ground agent at gun");
    Require(ship.splitGround(53772.5f,-92664,1357.93f,1052.5f),"203 ground agent near stairs");
    Require(!ship.splitGround(53858.7f,-92695.8f,1347,1346.93f),"normal walking");
    Require(!ship.splitGround(53858.7f,-92695.8f,1113,1060.75f),"terrain under ship");
    Require(!ship.splitGround(51858.7f,-92695.8f,1347,1060.75f),"outside hull");
    Require(ship.verifiedLower(1060.75f,1113.76f,true,false,false),"ground trace under hull");
    Require(!ship.verifiedLower(1060.75f,1113.76f,true,false,true) &&
            !ship.verifiedLower(1060.75f,1113.76f,true,true,false) &&
            !ship.verifiedLower(1060.75f,1113.76f,false,false,false) &&
            !ship.verifiedLower(1060.75f,1347,true,false,false),"unverified ground");
    ship.active=false;
    Require(!ship.splitGround(53858.7f,-92695.8f,1347,1060.75f),"disabled shadow");
    // 1. Exact SkyFortress_Rescue_4637 ship pose (heading = -176.06 deg) with outboard deck buildings
    const float px = -36792.43359375f;
    const float py = 1129.2012939453125f;
    const float pz = -42321.46484375f;
    const float c = -0.997633f;
    const float s = -0.068767f;

    DeckAirShadow::LocalBounds lb = DeckAirShadow::BaseLocalBounds(true);
    DeckAirShadow::ExpandLocal(lb, 718.9041f, 106.3354f, 75.9022f, 140.0f, 16.0f);
    DeckAirShadow::ExpandLocal(lb, -674.8234f, 103.8103f, 382.1079f, 140.0f, 16.0f);
    DeckAirShadow::ExpandLocal(lb, 227.0008f, -48.0f, -668.1589f, 140.0f, 16.0f);
    DeckAirShadow::ExpandLocal(lb, -97.7345f, 15.9983f, 627.2131f, 140.0f, 16.0f);

    const DeckAirShadow::Bounds bounds = DeckAirShadow::Finalize(px, py, pz, c, s, lb);
    Require(bounds.active, "shadow bounds active");
    Require(Near(bounds.bottomY, py - 64.0f, 0.05), "bottomY keeps -64 twin airship floor");

    // Verify all critical points are covered and far points are excluded
    Require(bounds.containsXZ(-37393.75f, -42361.70f), "sentinel_saved inside expanded shadow");
    Require(bounds.containsXZ(-37419.75f, -42419.53f), "bldg_657_ground inside expanded shadow");
    Require(bounds.containsXZ(-37156.38f, -42473.47f), "roof_12261 inside expanded shadow");
    Require(bounds.containsXZ(-37514.90f, -42347.80f), "far_outboard_6 inside expanded shadow");
    Require(!bounds.containsXZ(-35393.75f, -40361.70f), "point 2000 units away outside shadow");

    // 2. clampProjectLimit: large Havok limit clamped under ship; small/crew casts untouched
    {
        float clampedLimit = 0.0f, botY = 0.0f;
        const bool clamped = bounds.clampProjectLimit(-37393.75f, 711.84f, -42361.70f, 500.0f, clampedLimit, botY);
        Require(clamped, "500m Havok projectToNavMesh under ship is clamped");
        Require(Near(clampedLimit, 35.136, 0.05), "clamped limit stops 2 units below ship bottomY");
        Require(711.84f + clampedLimit * 10.0f < bounds.bottomY, "clamped world reach stays below bottomY");

        Require(!bounds.clampProjectLimit(-37393.75f, 711.84f, -42361.70f, 4.0f, clampedLimit, botY),
            "4m ground path project is not clamped");
        Require(!bounds.clampProjectLimit(-37393.75f, 1161.8f, -42361.70f, 500.0f, clampedLimit, botY),
            "deck crew at 1161.8 is not clamped");
        Require(!bounds.clampProjectLimit(-37393.75f, 1240.2f, -42361.70f, 500.0f, clampedLimit, botY),
            "deck crew at 1240.2 is not clamped");
    }

    // 3. blocksVerticalJump + safeClosestPointRadius
    {
        float botY = 0.0f, safeR = 0.0f;
        Require(bounds.blocksVerticalJump(-37393.75f, 711.84f, -42361.70f, -37156.38f, 1200.1f, -42473.47f, botY),
            "inside-shadow ground NPC jumping to 12261 roof is blocked");
        Require(bounds.blocksVerticalJump(-37393.75f, 711.84f, -43450.0f, -37156.38f, 1200.1f, -42473.47f, botY),
            "300u-outside-shadow ground NPC jumping sideways onto 12261 roof is blocked");

        Require(bounds.safeClosestPointRadius(-37393.75f, 711.84f, -42361.70f, 1000.0f, safeR, botY),
            "safeClosestPointRadius computes cap for ground NPC");
        Require(Near(safeR, 351.36, 0.2), "safe radius is (bottomY - 2) - 711.84 = ~351.36");
        Require(711.84f + safeR < bounds.bottomY, "safe radius keeps sphere below ship bottomY");

        Require(!bounds.blocksVerticalJump(-37156.38f, 1161.8f, -42473.47f, -37156.38f, 1240.2f, -42473.47f, botY),
            "crew moving upward on deck is not blocked");
        Require(!bounds.blocksVerticalJump(-37393.75f, 711.84f, -42361.70f, -37393.75f, 737.0f, -42361.70f, botY),
            "ground-to-ground correction is not blocked");
    }

    // 4. hitRoof covers outboard XZ too
    {
        float botY = 0.0f;
        Require(bounds.hitRoof(-37393.75f, 711.84f, -42361.70f, 1228.5f, botY),
            "outboard ground getFloorHeight hitting 1228.5 is intercepted");
        Require(!bounds.hitRoof(-37393.75f, 1161.8f, -42361.70f, 1240.2f, botY),
            "deck getFloorHeight is not intercepted");
    }

    // 5. ExpandWorld round-trip & NaN safety
    {
        DeckAirShadow::LocalBounds wlb = DeckAirShadow::BaseLocalBounds(false);
        DeckAirShadow::ExpandWorld(wlb, 100.0f, 500.0f, 200.0f, 0.0f, 1.0f, 100.0f, 460.0f, 550.0f, 24.0f, 4.0f);
        DeckAirShadow::ExpandWorld(wlb, 100.0f, 500.0f, 200.0f, 0.0f, 1.0f, nanVal, 400.0f, 550.0f, 24.0f, 4.0f);
        const DeckAirShadow::Bounds wb = DeckAirShadow::Finalize(100.0f, 500.0f, 200.0f, 0.0f, 1.0f, wlb);
        Require(wb.active, "ExpandWorld NaN safely ignored");
        Require(Near(wb.bottomY, 456.0f, 0.01), "ExpandWorld lowers bottomY from world Y");
        Require(wb.containsXZ(100.0f, 550.0f), "ExpandWorld point covered in world XZ");
        float dummy = 0.0f;
        Require(!wb.hitRoof(nanVal, 100.0f, 200.0f, 500.0f, dummy), "hitRoof rejects NaN");
    }

    std::cout << "PASS DeckAirShadow: all checks passed\n";
    return 0;
}
