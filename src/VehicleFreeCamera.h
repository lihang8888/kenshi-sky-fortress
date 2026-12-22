// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <algorithm>
#include <cmath>

namespace VehicleFreeCamera
{
    struct Config
    {
        double enterMarginBelow;
        double terrainClearance;
        double followSmoothRate;
        double wheelStep;
        double maxHeightAboveDeck;
        Config()
            : enterMarginBelow(65.0),
              terrainClearance(18.0),
              followSmoothRate(12.0),
              wheelStep(24.0),
              maxHeightAboveDeck(500.0) {}
    };

    struct ShipFootprint
    {
        double centerX;
        double centerZ;
        double deckTopY;
        double yawRad;
        double cushionHalfX;
        double cushionHalfZ;
        double rampWidth;
        ShipFootprint()
            : centerX(0.0), centerZ(0.0), deckTopY(0.0), yawRad(0.0),
              cushionHalfX(960.0), cushionHalfZ(960.0), rampWidth(460.0) {}
    };

    inline ShipFootprint MakeShipFootprint(bool isSkyFortress, double centerX, double centerZ,
        double deckTopY, double yawRad, double hullHalfX, double hullHalfZ)
    {
        ShipFootprint fp;
        fp.centerX = centerX;
        fp.centerZ = centerZ;
        fp.deckTopY = deckTopY;
        fp.yawRad = yawRad;
        if(isSkyFortress)
        {
            fp.cushionHalfX = 960.0;
            fp.cushionHalfZ = 960.0;
            fp.rampWidth = 460.0;
        }
        else
        {
            fp.cushionHalfX = (std::max)(260.0, hullHalfX + 260.0);
            fp.cushionHalfZ = (std::max)(260.0, hullHalfZ + 260.0);
            fp.rampWidth = 300.0;
        }
        return fp;
    }

    struct State
    {
        bool cushionEngaged;
        bool groundOverride;
        bool heightLocked;
        double lockedY;
        double smoothedY;
        bool hasSmoothedY;
        State()
            : cushionEngaged(false),
              groundOverride(false),
              heightLocked(false),
              lockedY(0.0),
              smoothedY(0.0),
              hasSmoothedY(false) {}
        void reset()
        {
            cushionEngaged = false;
            groundOverride = false;
            heightLocked = false;
            lockedY = 0.0;
            smoothedY = 0.0;
            hasSmoothedY = false;
        }
    };

    struct StepInput
    {
        double camX;
        double camY;
        double camZ;
        double terrainY;
        double nativeTargetY;
        double dt;
        bool shipPresent;
        ShipFootprint ship;
        bool followingCharacter;
        bool pageDownPressed;
        bool forceEngage;
        StepInput()
            : camX(0.0), camY(0.0), camZ(0.0), terrainY(0.0), nativeTargetY(0.0),
              dt(0.016), shipPresent(false), followingCharacter(false),
              pageDownPressed(false), forceEngage(false) {}
    };

    struct StepResult
    {
        bool overrideActive;
        double desiredY;
        double smoothedY;
        double outsideDistance;
        StepResult()
            : overrideActive(false), desiredY(0.0), smoothedY(0.0), outsideDistance(0.0) {}
    };

    inline double Clamp(double v, double lo, double hi)
    {
        return v < lo ? lo : (v > hi ? hi : v);
    }

    inline double OutsideDistanceXZ(const ShipFootprint& fp, double worldX, double worldZ)
    {
        const double dx = worldX - fp.centerX;
        const double dz = worldZ - fp.centerZ;
        const double c = std::cos(fp.yawRad);
        const double s = std::sin(fp.yawRad);
        const double localX = dx * c - dz * s;
        const double localZ = dx * s + dz * c;
        const double ex = (std::max)(0.0, std::fabs(localX) - fp.cushionHalfX);
        const double ez = (std::max)(0.0, std::fabs(localZ) - fp.cushionHalfZ);
        return std::sqrt(ex * ex + ez * ez);
    }

    inline void OnFollowObject(State& st)
    {
        st.heightLocked = false;
        st.cushionEngaged = false;
        st.groundOverride = false;
        st.hasSmoothedY = false;
    }

    inline void NotifyFocusShip(State& st, double deckTopY)
    {
        st.groundOverride = false;
        st.cushionEngaged = true;
        if(st.heightLocked && st.lockedY < deckTopY) st.lockedY = deckTopY;
        st.smoothedY = st.heightLocked ? st.lockedY : deckTopY;
        st.hasSmoothedY = true;
    }

    inline void ToggleLock(State& st, double currentY, double terrainY, double deckTopY, bool shipPresent, const Config& cfg = Config())
    {
        if(st.heightLocked)
        {
            st.heightLocked = false;
            return;
        }
        const double maxCeiling = shipPresent
            ? (std::max)(deckTopY + cfg.maxHeightAboveDeck, terrainY + 700.0)
            : (std::max)(currentY + 500.0, terrainY + 700.0);
        st.heightLocked = true;
        st.groundOverride = false;
        st.lockedY = Clamp((std::max)(currentY, terrainY), terrainY, maxCeiling);
        st.smoothedY = st.lockedY;
        st.hasSmoothedY = true;
    }

    inline bool AdjustManualHeight(State& st, int wheelDelta, double currentY, double terrainY,
        double deckTopY, bool shipPresent, const Config& cfg = Config())
    {
        if(wheelDelta == 0) return false;
        const bool wasLocked = st.heightLocked;
        if(!st.heightLocked)
        {
            st.heightLocked = true;
            st.lockedY = (std::max)(currentY, terrainY);
        }
        st.groundOverride = false;
        const double maxCeiling = shipPresent
            ? (std::max)(deckTopY + cfg.maxHeightAboveDeck, terrainY + 700.0)
            : (std::max)(currentY + 500.0, terrainY + 700.0);
        const double notches = static_cast<double>(wheelDelta) / 120.0;
        st.lockedY = Clamp(st.lockedY + notches * cfg.wheelStep, terrainY, maxCeiling);
        st.smoothedY = st.lockedY;
        st.hasSmoothedY = true;
        return !wasLocked;
    }

    inline StepResult Step(State& st, const StepInput& in, const Config& cfg = Config())
    {
        StepResult out;
        out.desiredY = in.nativeTargetY;
        out.smoothedY = in.camY;
        out.outsideDistance = in.shipPresent ? OutsideDistanceXZ(in.ship, in.camX, in.camZ) : 1e9;

        if(in.followingCharacter)
        {
            OnFollowObject(st);
            return out;
        }
        if(in.pageDownPressed)
        {
            st.heightLocked = false;
            st.cushionEngaged = false;
            st.hasSmoothedY = false;
            if(in.shipPresent && out.outsideDistance < in.ship.rampWidth)
                st.groundOverride = true;
            return out;
        }

        if(st.groundOverride)
        {
            if(!in.shipPresent || out.outsideDistance >= in.ship.rampWidth ||
                (out.outsideDistance <= 0.0 && in.nativeTargetY >= in.ship.deckTopY - 25.0))
            {
                st.groundOverride = false;
            }
        }

        const double dt = Clamp(in.dt, 0.001, 0.25);
        const double maxCeiling = in.shipPresent
            ? (std::max)(in.ship.deckTopY + cfg.maxHeightAboveDeck, in.terrainY + 700.0)
            : (std::max)(in.camY + 500.0, in.terrainY + 700.0);

        if(st.heightLocked)
        {
            st.lockedY = Clamp(st.lockedY, in.terrainY, maxCeiling);
            const double baseY = st.hasSmoothedY ? st.smoothedY : in.camY;
            const double alpha = Clamp(dt * 14.0, 0.12, 1.0);
            st.smoothedY = baseY + (st.lockedY - baseY) * alpha;
            if(st.smoothedY < in.nativeTargetY) st.smoothedY = in.nativeTargetY;
            st.hasSmoothedY = true;
            out.overrideActive = true;
            out.desiredY = st.lockedY;
            out.smoothedY = st.smoothedY;
            return out;
        }

        if(!st.groundOverride && in.shipPresent && in.ship.deckTopY > in.terrainY + cfg.terrainClearance)
        {
            if(!st.cushionEngaged)
            {
                if(out.outsideDistance <= 0.0 &&
                    (in.camY >= in.ship.deckTopY - cfg.enterMarginBelow ||
                     in.nativeTargetY >= in.ship.deckTopY - cfg.enterMarginBelow ||
                     in.forceEngage))
                {
                    st.cushionEngaged = true;
                }
            }
            if(st.cushionEngaged)
            {
                if(out.outsideDistance >= in.ship.rampWidth)
                {
                    st.cushionEngaged = false;
                    st.hasSmoothedY = false;
                    return out;
                }
                double rawY = in.ship.deckTopY;
                if(out.outsideDistance <= 0.0)
                {
                    rawY = (std::max)(in.nativeTargetY, in.ship.deckTopY);
                }
                else
                {
                    const double u = Clamp(out.outsideDistance / in.ship.rampWidth, 0.0, 1.0);
                    const double s = u * u * (3.0 - 2.0 * u);
                    rawY = in.ship.deckTopY * (1.0 - s) + in.nativeTargetY * s;
                    if(rawY < in.nativeTargetY) rawY = in.nativeTargetY;
                }
                const double baseY = st.hasSmoothedY ? st.smoothedY : in.camY;
                const double alpha = Clamp(dt * cfg.followSmoothRate, 0.08, 1.0);
                double nextY = baseY + (rawY - baseY) * alpha;
                if(nextY < in.nativeTargetY) nextY = in.nativeTargetY;
                st.smoothedY = nextY;
                st.hasSmoothedY = true;
                out.overrideActive = true;
                out.desiredY = rawY;
                out.smoothedY = nextY;
                return out;
            }
        }
        st.hasSmoothedY = false;
        return out;
    }
}
