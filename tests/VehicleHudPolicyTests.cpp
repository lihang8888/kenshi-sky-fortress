// SPDX-License-Identifier: GPL-3.0-or-later
#include "VehicleHudPolicy.h"
#include <stdexcept>
#include <cstdio>
#include <limits>
#include <cmath>
using namespace VehicleHudPolicy;
void Check(bool ok, const char* msg) { if(!ok) throw std::runtime_error(msg); }
int main()
{
    try
    {
        for(int view=600;view<=3840;++view)
        {
            BridgeLayout hud(view);
            Check(hud.width<=view-16 && hud.mode+108<=hud.speed &&
                hud.speed+hud.SpeedWidth+14<=hud.heading &&
                hud.heading+hud.HeadingWidth+14<=hud.trend &&
                hud.trend+hud.TrendWidth<=hud.alt && hud.alt+hud.AltWidth<=hud.width,
                "instruments overflow");
            Check(hud.alt+hud.AltWidth+4<=hud.down && hud.down+hud.NudgeWidth+4<=hud.up &&
                hud.up+hud.NudgeWidth<=hud.width-6,"altitude nudges clipped");
            Check(hud.controls+528<=hud.width-6 && hud.buttonY+30<=hud.height-6 &&
                (hud.buttonY>=40 || hud.up+hud.NudgeWidth+8<=hud.controls),
                "control strip overlaps instruments");
            Check(hud.controls+59+118<=hud.width && hud.controls+154+116<=hud.width,
                "dropdown clipping");
        }
        Check(TrendLabel(1)[0]==L'^' && TrendLabel(-1)[0]==L'v' &&
              TrendLabel(0)[0]==L'-' && !TrendLabel(1)[1] && !TrendLabel(-1)[1] && !TrendLabel(0)[1],
              "ASCII climb, descent and level indicators");
        std::puts("PASS 233 HUD widths 600-3840, speed/heading margins, trend and dropdowns");
        // Status classification (all 7 outcomes + warning priority)
        Check(ClassifyStatus(true, true, true, true, true, true) == STATUS_WARNING, "warning takes highest priority");
        Check(ClassifyStatus(false, true, false, false, false, false) == STATUS_UNMANNED, "no pilot -> unmanned");
        Check(ClassifyStatus(true, false, false, false, false, false) == STATUS_PREPARING, "deck not ready -> preparing");
        Check(ClassifyStatus(true, true, false, true, false, true) == STATUS_ALTITUDE, "altitude busy -> altitude");
        Check(ClassifyStatus(true, true, false, false, true, true) == STATUS_CRUISING, "moving -> cruising");
        Check(ClassifyStatus(true, true, false, false, false, false) == STATUS_DOCKED, "idle low -> docked");
        Check(ClassifyStatus(true, true, false, false, false, true) == STATUS_HOVERING, "idle high -> hovering");

        // Clearance level boundaries
        const double nanVal = std::numeric_limits<double>::quiet_NaN();
        Check(ClassifyClearance(false, 200.0, false) == CLEARANCE_UNKNOWN, "unknown terrain -> unknown");
        Check(ClassifyClearance(true, nanVal, false) == CLEARANCE_UNKNOWN, "NaN bottomAGL -> unknown");
        Check(ClassifyClearance(true, -5.0, false) == CLEARANCE_DANGER, "negative AGL -> danger");
        Check(ClassifyClearance(true, 14.9, false) == CLEARANCE_DANGER, "< 15m -> danger");
        Check(ClassifyClearance(true, 15.0, false) == CLEARANCE_CAUTION, "15.0m -> caution");
        Check(ClassifyClearance(true, 44.9, false) == CLEARANCE_CAUTION, "44.9m -> caution");
        Check(ClassifyClearance(true, 45.0, false) == CLEARANCE_SAFE, ">= 45.0m -> safe");
        Check(ClassifyClearance(true, 300.0, true) == CLEARANCE_DANGER, "obstacle warning overrides high AGL");

        // Speed tiers and cycle 20 -> 40 -> 75 -> 20
        Check(TierOfSpeed(20.0) == SPEED_SLOW, "20 -> slow");
        Check(TierOfSpeed(29.9) == SPEED_SLOW, "29.9 -> slow");
        Check(TierOfSpeed(30.0) == SPEED_CRUISE, "30.0 -> cruise");
        Check(TierOfSpeed(57.4) == SPEED_CRUISE, "57.4 -> cruise");
        Check(TierOfSpeed(57.5) == SPEED_FAST, "57.5 -> fast");
        Check(fabs(NextSpeed(20.0) - 40.0) < 1e-9, "slow -> cruise (40)");
        Check(fabs(NextSpeed(40.0) - 75.0) < 1e-9, "cruise -> fast (75)");
        Check(fabs(NextSpeed(75.0) - 20.0) < 1e-9, "fast -> slow (20)");

        // Altitude tiers and cycle 300 -> 550 -> 900 -> 300 (30m -> 55m -> 90m)
        Check(TierOfAltitude(300.0) == ALT_TIER_LOW, "300 -> low");
        Check(TierOfAltitude(424.9) == ALT_TIER_LOW, "424.9 -> low");
        Check(TierOfAltitude(425.0) == ALT_TIER_MID, "425.0 -> mid");
        Check(TierOfAltitude(724.9) == ALT_TIER_MID, "724.9 -> mid");
        Check(TierOfAltitude(725.0) == ALT_TIER_HIGH, "725.0 -> high");
        Check(fabs(NextAltitude(300.0) - 550.0) < 1e-9, "low -> mid (550)");
        Check(fabs(NextAltitude(550.0) - 900.0) < 1e-9, "mid -> high (900)");
        Check(fabs(NextAltitude(900.0) - 300.0) < 1e-9, "high -> low (300)");

        // Boarding controls contextual truth table
        Check(ShowBoardingControls(false, false, false), "boarding allowed only when docked, stationary, idle altitude");
        Check(!ShowBoardingControls(true, false, false), "boarding hidden while airborne");
        Check(!ShowBoardingControls(false, true, false), "boarding hidden while moving");
        Check(!ShowBoardingControls(false, false, true), "boarding hidden during altitude flow");

        // Decoupled right-click command routing
        Check(ShipSteersRightClick(true, true, false), "piloted + ship command mode steers right-click");
        Check(!ShipSteersRightClick(false, true, false), "unmanned ship never steals right-click");
        Check(!ShipSteersRightClick(true, false, false), "squad command mode passes right-click to native RTS");
        Check(!ShipSteersRightClick(true, true, true), "build preview blocks world waypoint click");

        // Car-like manual yaw sign (+1 = CCW / bow left, -1 = CW / bow right)
        Check(ManualYawInput(-1, false) == 1, "forward/hover Left(-1) -> +1 (CCW bow left)");
        Check(ManualYawInput(1, false) == -1, "forward/hover Right(+1) -> -1 (CW bow right)");
        Check(ManualYawInput(0, false) == 0, "straight forward -> 0");
        Check(ManualYawInput(-1, true) == -1, "reverse Left(-1) -> -1 (car-like stern left)");
        Check(ManualYawInput(1, true) == 1, "reverse Right(+1) -> +1 (car-like stern right)");
        Check(ManualYawInput(0, true) == 0, "straight reverse -> 0");

        // Native mph conversion (10 u = 1 m -> 1 u/s = 0.223693629 mph)
        Check(fabs(SpeedToMph(20.0) - 4.47387) < 1e-4, "20 u/s -> ~4.474 mph");
        Check(fabs(SpeedToMph(40.0) - 8.94774) < 1e-4, "40 u/s -> ~8.948 mph");
        Check(fabs(SpeedToMph(75.0) - 16.77702) < 1e-4, "75 u/s -> ~16.777 mph");
        Check(fabs(SpeedToMph(90.0) - 20.13242) < 1e-4, "90 u/s -> ~20.132 mph");
        Check(SpeedToMph(nanVal) == 0.0, "NaN speed -> 0.0 mph");

        // Vertical trend classification (+1 climb, -1 descend, 0 level)
        Check(ClassifyVerticalTrend(true, 0, false, 0.0, false, 0.0, 0.0) == 1, "avoidance climb -> +1");
        Check(ClassifyVerticalTrend(false, 1, false, 0.0, false, 0.0, 0.0) == 1, "terrain climb -> +1");
        Check(ClassifyVerticalTrend(false, 2, false, 0.0, false, 0.0, 0.0) == -1, "terrain descend -> -1");
        Check(ClassifyVerticalTrend(false, 0, true, 5.0, false, 0.0, 0.0) == 1, "alt preset climb -> +1");
        Check(ClassifyVerticalTrend(false, 0, true, -5.0, false, 0.0, 0.0) == -1, "alt preset descend -> -1");
        Check(ClassifyVerticalTrend(false, 0, true, 0.3, false, 0.0, 0.0) == 0, "alt preset deadband -> 0");
        Check(ClassifyVerticalTrend(false, 0, false, 0.0, true, 3.0, 0.0) == 1, "flight alt climb -> +1");
        Check(ClassifyVerticalTrend(false, 0, false, 0.0, true, -3.0, 0.0) == -1, "flight alt descend -> -1");
        Check(ClassifyVerticalTrend(false, 0, false, 0.0, false, 0.0, 1.0) == 1, "vertical speed up -> +1");
        Check(ClassifyVerticalTrend(false, 0, false, 0.0, false, 0.0, -1.0) == -1, "vertical speed down -> -1");
        Check(ClassifyVerticalTrend(false, 0, false, 0.0, false, 0.0, 0.0) == 0, "level flight -> 0");
        Check(ClassifyVerticalTrend(false, 0, true, nanVal, true, nanVal, nanVal) == 0, "NaN vertical deltas -> 0");

        std::puts("PASS: VehicleHudPolicy statuses, clearance bands, speed tiers, boarding context, decoupled routing, car-like manual yaw, mph conversion, and vertical trend.");
        return 0;
    }
    catch(const std::exception& e) { std::fprintf(stderr, "FAIL: %s\n", e.what()); return 1; }
}
