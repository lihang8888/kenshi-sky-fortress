// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <cmath>
#include <cfloat>

namespace VehicleHudPolicy
{
    // Keep the text instruments together. On narrow displays move the
    // whole control strip, including both drop-down anchors, to row two.
    struct BridgeLayout
    {
        enum { SpeedWidth=94, HeadingWidth=60, TrendWidth=26, AltWidth=96, NudgeWidth=48 };
        int width,height,mode,speed,heading,trend,alt,down,up,controls,buttonY;
        explicit BridgeLayout(int view)
        {
            const bool stacked=view<1086;
            width=stacked?540:1070;height=stacked?78:42;
            const int origin=stacked?6:0;
            mode=origin+6;speed=origin+118;heading=origin+226;
            trend=origin+300;alt=origin+328;
            down=origin+428;up=down+NudgeWidth+4;
            controls=stacked?6:536;buttonY=stacked?42:6;
        }
    };
    inline const wchar_t* TrendLabel(int trend)
    { return trend>0?L"^":(trend<0?L"v":L"-"); }

    enum ShipStatus
    {
        STATUS_UNMANNED = 0,
        STATUS_PREPARING,
        STATUS_DOCKED,
        STATUS_HOVERING,
        STATUS_CRUISING,
        STATUS_ALTITUDE,
        STATUS_WARNING
    };

    enum ClearanceLevel
    {
        CLEARANCE_UNKNOWN = 0,
        CLEARANCE_SAFE,
        CLEARANCE_CAUTION,
        CLEARANCE_DANGER
    };

    enum SpeedTier
    {
        SPEED_SLOW = 0,
        SPEED_CRUISE = 1,
        SPEED_FAST = 2
    };

    enum AltTier
    {
        ALT_TIER_LOW = 0,
        ALT_TIER_MID = 1,
        ALT_TIER_HIGH = 2
    };

    const double SPEED_SLOW_VAL = 20.0;
    const double SPEED_CRUISE_VAL = 40.0;
    const double SPEED_FAST_VAL = 75.0;
    const double UNITS_PER_SEC_TO_MPH = 0.22369362920544;
    const double ALT_LOW = 300.0;
    const double ALT_MID = 550.0;
    const double ALT_HIGH = 900.0;

    inline double SpeedToMph(double worldUnitsPerSec)
    {
        if(!_finite(worldUnitsPerSec)) return 0.0;
        return worldUnitsPerSec * UNITS_PER_SEC_TO_MPH;
    }

    inline int ClassifyVerticalTrend(bool avoidanceClimb, int terrainFollowAction,
        bool altMoving, double altDelta, bool flightAltActive, double flightAltDelta,
        double verticalSpeed)
    {
        if(avoidanceClimb) return 1;
        if(terrainFollowAction == 1) return 1;
        if(terrainFollowAction == 2) return -1;
        if(altMoving && _finite(altDelta))
        {
            if(altDelta > 0.5) return 1;
            if(altDelta < -0.5) return -1;
        }
        if(flightAltActive && _finite(flightAltDelta))
        {
            if(flightAltDelta > 0.5) return 1;
            if(flightAltDelta < -0.5) return -1;
        }
        if(_finite(verticalSpeed))
        {
            if(verticalSpeed > 0.25) return 1;
            if(verticalSpeed < -0.25) return -1;
        }
        return 0;
    }

    inline SpeedTier TierOfSpeed(double speed)
    {
        if(!_finite(speed) || speed < 30.0) return SPEED_SLOW;
        if(speed < 57.5) return SPEED_CRUISE;
        return SPEED_FAST;
    }

    inline double NextSpeed(double current)
    {
        const SpeedTier tier = TierOfSpeed(current);
        if(tier == SPEED_SLOW) return SPEED_CRUISE_VAL;
        if(tier == SPEED_CRUISE) return SPEED_FAST_VAL;
        return SPEED_SLOW_VAL;
    }

    inline AltTier TierOfAltitude(double agl)
    {
        if(!_finite(agl) || agl < 425.0) return ALT_TIER_LOW;
        if(agl < 725.0) return ALT_TIER_MID;
        return ALT_TIER_HIGH;
    }

    inline double NextAltitude(double currentAgl)
    {
        const AltTier tier = TierOfAltitude(currentAgl);
        if(tier == ALT_TIER_LOW) return ALT_MID;
        if(tier == ALT_TIER_MID) return ALT_HIGH;
        return ALT_LOW;
    }

    inline ClearanceLevel ClassifyClearance(bool known, double bottomAGL, bool hasObstacleWarning)
    {
        if(hasObstacleWarning) return CLEARANCE_DANGER;
        if(!known || !_finite(bottomAGL)) return CLEARANCE_UNKNOWN;
        if(bottomAGL < 15.0) return CLEARANCE_DANGER;
        if(bottomAGL < 45.0) return CLEARANCE_CAUTION;
        return CLEARANCE_SAFE;
    }

    inline bool ShowBoardingControls(bool airborne, bool moving, bool altBusy)
    {
        return !airborne && !moving && !altBusy;
    }

    inline ShipStatus ClassifyStatus(bool hasPilot, bool deckReady,
        bool hasWarning, bool altBusy, bool moving, bool airborne)
    {
        if(hasWarning) return STATUS_WARNING;
        if(!hasPilot) return STATUS_UNMANNED;
        if(!deckReady) return STATUS_PREPARING;
        if(altBusy) return STATUS_ALTITUDE;
        if(moving) return STATUS_CRUISING;
        if(!airborne) return STATUS_DOCKED;
        return STATUS_HOVERING;
    }

    inline bool ShipSteersRightClick(bool hasPilot, bool shipCommandMode, bool buildMode)
    {
        return hasPilot && shipCommandMode && !buildMode;
    }

    // Ogre/Kenshi right-handed Y-up: +1 yaw = CCW (bow left), -1 yaw = CW (bow right).
    // Car-like steering: forward/hover Left(-1)->+1, Right(+1)->-1;
    // reversing flips sign so Left(-1)->-1 (stern left) and Right(+1)->+1 (stern right).
    inline int ManualYawInput(int steerDir, bool reversing)
    {
        if(steerDir == 0) return 0;
        const int forwardYaw = (steerDir < 0) ? 1 : -1;
        return reversing ? -forwardYaw : forwardYaw;
    }
}
