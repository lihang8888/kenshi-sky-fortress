// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <algorithm>
#include <cfloat>
#include <cmath>
#include <iomanip>
#include <sstream>
#include <string>

namespace VehicleTerrainFollow
{
    const double MIN_CRUISE_AGL = 40.0;
    const double MAX_CRUISE_AGL = 2000.0;
    const double DEFAULT_CRUISE_AGL = 500.0;
    const double CLIMB_DEADBAND = 10.0;
    const double DESCENT_DEADBAND = 24.0;
    const double CLIMB_RATE = 12.0;
    const double FAST_CLIMB_RATE = 22.0;
    const double DESCENT_RATE = 6.0;
    const double SMOOTH_DESCENT_RATE = 10.0;
    const double DESCENT_HOLD_SECONDS = 2.2;
    const double MIN_RIDGE_SPEED = 6.0;
    const double MIN_SAFETY_MARGIN = 35.0;
    const double SPEED_RELEASE_MARGIN = 6.0;
    const double PEAK_CLEARANCE_LEAD = 60.0;
    const double CLIMB_TIME_MARGIN = 1.5;
    const int SAMPLE_COUNT = 5;

    struct ProfileSample
    {
        double bowLead;
        double terrainY;
        ProfileSample() : bowLead(0.0), terrainY(0.0) {}
        ProfileSample(double lead, double y) : bowLead(lead), terrainY(y) {}
    };

    struct ProfileInput
    {
        double rootY;
        double deckOffsetY;
        double hullBottomOffsetY;
        double targetDeckAGL;
        double nominalSpeed;
        double currentSpeed;
        double previousAdvisedSpeed;
        double remainingDistance;
        double descentHoldRemaining;
        const ProfileSample* samples;
        size_t sampleCount;

        ProfileInput()
            : rootY(0.0),
              deckOffsetY(0.0),
              hullBottomOffsetY(0.0),
              targetDeckAGL(DEFAULT_CRUISE_AGL),
              nominalSpeed(40.0),
              currentSpeed(0.0),
              previousAdvisedSpeed(0.0),
              remainingDistance(0.0),
              descentHoldRemaining(0.0),
              samples(NULL),
              sampleCount(0)
        {
        }
    };

    inline double SampleDistance(int index)
    {
        static const double DISTANCES[SAMPLE_COUNT] = { 0.0, 100.0, 220.0, 380.0, 560.0 };
        if(index < 0 || index >= SAMPLE_COUNT) return 0.0;
        return DISTANCES[index];
    }

    // Distances here are lead times expressed as travel from the bow.
    // At a short waypoint still inspect the far edge at the destination.
    inline double SkyLead(int i,double remaining,double speed)
    {
        const double dist=i==SAMPLE_COUNT-1?(std::max)(SampleDistance(i),speed*9.0):SampleDistance(i);
        return (std::min)(remaining,dist);
    }
    inline double SkyStation(int i,double remaining,double speed)
    { return 600.0+SkyLead(i,remaining,speed); }
    inline double SkyLateral(int lane) { return lane*250.0; }
    inline double ClampCruiseAGL(double agl)
    {
        if(!_finite(agl)) return DEFAULT_CRUISE_AGL;
        if(agl < MIN_CRUISE_AGL) return MIN_CRUISE_AGL;
        if(agl > MAX_CRUISE_AGL) return MAX_CRUISE_AGL;
        return agl;
    }

    inline bool IncludeSample(double sampleDist, double remaining)
    {
        if(sampleDist <= 0.1 || !_finite(remaining) || remaining <= 0.0) return true;
        return sampleDist <= remaining + 80.0;
    }

    enum Action
    {
        HOLD = 0,
        CLIMB = 1,
        DESCEND = 2
    };

    struct CorridorInput
    {
        double rootY;
        double deckOffsetY;
        double hullBottomOffsetY;
        double targetDeckAGL;
        double nominalSpeed;
        double remainingDistance;
        double maxTerrainAhead;
        double maxNearTerrain;
        double nearestClimbPeakDist;
        bool hasSamples;

        CorridorInput()
            : rootY(0.0),
              deckOffsetY(0.0),
              hullBottomOffsetY(0.0),
              targetDeckAGL(DEFAULT_CRUISE_AGL),
              nominalSpeed(40.0),
              remainingDistance(0.0),
              maxTerrainAhead(0.0),
              maxNearTerrain(0.0),
              nearestClimbPeakDist(-1.0),
              hasSamples(false)
        {
        }
    };

    struct Plan
    {
        Action action;
        double targetRootY;
        double verticalRate;
        double advisedSpeed;
        bool speedThrottled;
        float climbLoad;

        Plan()
            : action(HOLD),
              targetRootY(0.0),
              verticalRate(0.0),
              advisedSpeed(0.0),
              speedThrottled(false),
              climbLoad(0.0f)
        {
        }
    };

    inline Plan Evaluate(const CorridorInput& in)
    {
        Plan out;
        out.action = HOLD;
        out.targetRootY = _finite(in.rootY) ? in.rootY : 0.0;
        out.verticalRate = 0.0;
        out.advisedSpeed = (_finite(in.nominalSpeed) && in.nominalSpeed > 0.0) ? in.nominalSpeed : 24.0;
        out.speedThrottled = false;

        if(!in.hasSamples || !_finite(in.rootY) || !_finite(in.deckOffsetY) || !_finite(in.hullBottomOffsetY) ||
            !_finite(in.maxTerrainAhead) || !_finite(in.maxNearTerrain) ||
            !_finite(in.nominalSpeed) || in.nominalSpeed < 0.5)
        {
            return out;
        }

        const double agl = ClampCruiseAGL(in.targetDeckAGL);
        const double cruiseRoot = in.maxTerrainAhead + agl - in.deckOffsetY;
        const double safeRoot = in.maxTerrainAhead + MIN_SAFETY_MARGIN - in.hullBottomOffsetY;
        const double desiredRoot = (std::max)(cruiseRoot, safeRoot);
        const double error = desiredRoot - in.rootY;

        if(error > CLIMB_DEADBAND)
        {
            out.action = CLIMB;
            out.targetRootY = desiredRoot;
            out.verticalRate = CLIMB_RATE;
            // A selected high cruise altitude is a comfort target. Retain
            // climb throttling near ridges, including a full heavy-ship
            // braking interval at the minimum deceleration of 5.5.
            const double reserve=CLIMB_RATE*(CLIMB_TIME_MARGIN+in.nominalSpeed/5.5);
            if(in.rootY<=safeRoot+reserve && _finite(in.nearestClimbPeakDist) && in.nearestClimbPeakDist >= 0.0)
            {
                const double climbSeconds = error / CLIMB_RATE + CLIMB_TIME_MARGIN;
                const double approachDist = (std::max)(0.0, in.nearestClimbPeakDist - PEAK_CLEARANCE_LEAD);
                const double maxSafeSpeed = approachDist / climbSeconds;
                if(maxSafeSpeed < in.nominalSpeed)
                {
                    const double floorSpeed = (std::min)(in.nominalSpeed, MIN_RIDGE_SPEED);
                    out.advisedSpeed = (std::max)(floorSpeed, maxSafeSpeed);
                    out.speedThrottled = (out.advisedSpeed < in.nominalSpeed - 0.5);
                }
            }
            return out;
        }

        if(error < -DESCENT_DEADBAND)
        {
            const double nearSafeRoot = in.maxNearTerrain + MIN_SAFETY_MARGIN - in.hullBottomOffsetY;
            const double descentTarget = (std::max)(desiredRoot, nearSafeRoot);
            if(descentTarget - in.rootY < -DESCENT_DEADBAND)
            {
                out.action = DESCEND;
                out.targetRootY = descentTarget;
                out.verticalRate = DESCENT_RATE;
            }
            return out;
        }

        return out;
    }

    inline double DenseLookahead(double nominalSpeed)
    {
        if(!_finite(nominalSpeed) || nominalSpeed < 0.0) return 520.0;
        return (std::max)(520.0, (std::min)(1250.0, nominalSpeed * 11.0 + 420.0));
    }

    inline Plan EvaluateProfile(const ProfileInput& in)
    {
        Plan out;
        out.action = HOLD;
        out.targetRootY = _finite(in.rootY) ? in.rootY : 0.0;
        out.verticalRate = 0.0;
        const double nominal = (_finite(in.nominalSpeed) && in.nominalSpeed >= 0.5) ? in.nominalSpeed : 24.0;
        out.advisedSpeed = nominal;
        out.speedThrottled = false;
        out.climbLoad = 0.0f;

        if(!in.samples || !in.sampleCount || !_finite(in.rootY) || !_finite(in.deckOffsetY) ||
            !_finite(in.hullBottomOffsetY) || !_finite(in.nominalSpeed) || in.nominalSpeed < 0.5)
        {
            return out;
        }

        const double agl = ClampCruiseAGL(in.targetDeckAGL);
        const double lookaheadLimit = (in.remainingDistance > 0.0 && _finite(in.remainingDistance))
            ? (std::min)(DenseLookahead(nominal), in.remainingDistance + 80.0)
            : DenseLookahead(nominal);
        const double brakeStopDist = (nominal * nominal) / (2.0 * 5.5) + nominal * 0.4;
        const double safetyReserve = FAST_CLIMB_RATE * (CLIMB_TIME_MARGIN + nominal / 5.5);

        double maxCorridorRoot = -1e18;
        double maxImmediateSafeRoot = -1e18;
        double minSafeSpeed = nominal;
        double worstRiseNeed = 0.0;
        bool hasValid = false;

        for(size_t i = 0; i < in.sampleCount; ++i)
        {
            const ProfileSample& s = in.samples[i];
            if(!_finite(s.bowLead) || !_finite(s.terrainY)) continue;
            if(s.bowLead > lookaheadLimit) continue;
            hasValid = true;
            const double cruiseRoot = s.terrainY + agl - in.deckOffsetY;
            const double safeRoot = s.terrainY + MIN_SAFETY_MARGIN - in.hullBottomOffsetY;
            const double needRoot = (std::max)(cruiseRoot, safeRoot);
            // At low settings, aiming exactly for safeRoot leaves the ship
            // inside the speed limiter with no remaining climb request.
            // Cover its release margin even at the edge of the hold band.
            const double recoveryRoot=safeRoot+SPEED_RELEASE_MARGIN+CLIMB_DEADBAND;
            maxCorridorRoot=(std::max)(maxCorridorRoot,(std::max)(needRoot,recoveryRoot));
            if(s.bowLead <= (std::max)(320.0, brakeStopDist) && safeRoot > maxImmediateSafeRoot)
                maxImmediateSafeRoot = safeRoot;
            if(needRoot > in.rootY)
                worstRiseNeed = (std::max)(worstRiseNeed, needRoot - in.rootY);

            // Evaluate safe forward speed ONLY against terrain peaks that threaten hull safety.
            if(s.bowLead >= -400.0 && safeRoot + SPEED_RELEASE_MARGIN > in.rootY)
            {
                const double climbHeight = (std::max)(0.0, safeRoot - in.rootY);
                const double approach = (std::max)(0.0, s.bowLead - PEAK_CLEARANCE_LEAD);
                const double climbSeconds = climbHeight / FAST_CLIMB_RATE + CLIMB_TIME_MARGIN;
                const double candSafe = approach / climbSeconds;
                if(candSafe < minSafeSpeed) minSafeSpeed = candSafe;
            }
            else if(s.bowLead >= 0.0 && in.rootY < safeRoot + safetyReserve && needRoot > in.rootY + CLIMB_DEADBAND)
            {
                const double climbHeight = needRoot - in.rootY;
                const double approach = (std::max)(0.0, s.bowLead - PEAK_CLEARANCE_LEAD);
                const double climbSeconds = climbHeight / FAST_CLIMB_RATE + CLIMB_TIME_MARGIN;
                const double candSafe = approach / climbSeconds;
                if(candSafe < minSafeSpeed) minSafeSpeed = candSafe;
            }
        }
        if(!hasValid) return out;

        const double error = maxCorridorRoot - in.rootY;
        const double floorSpeed = (std::min)(nominal, MIN_RIDGE_SPEED);
        double targetSpeed = nominal;
        if(minSafeSpeed < nominal - 0.5)
        {
            targetSpeed = (std::max)(floorSpeed, minSafeSpeed);
        }

        // Asymmetric slew filter eliminates choppy oscillation between climb speed steps.
        if(_finite(in.previousAdvisedSpeed) && in.previousAdvisedSpeed >= floorSpeed && in.previousAdvisedSpeed <= nominal)
        {
            const double prev = in.previousAdvisedSpeed;
            if(targetSpeed < prev)
                targetSpeed = prev + (targetSpeed - prev) * 0.65;
            else if(targetSpeed > prev)
                targetSpeed = prev + (targetSpeed - prev) * 0.25;
        }
        out.advisedSpeed = (std::max)(floorSpeed, (std::min)(nominal, targetSpeed));
        out.speedThrottled = (out.advisedSpeed < nominal - 0.5);

        const double riseFactor = (std::min)(1.0, (std::max)(0.0, worstRiseNeed) / 140.0);
        const double throttleFactor = out.speedThrottled
            ? (std::min)(1.0, (nominal - out.advisedSpeed) / (std::max)(8.0, nominal))
            : 0.0;

        if(error > CLIMB_DEADBAND)
        {
            out.action = CLIMB;
            out.targetRootY = maxCorridorRoot;
            out.verticalRate = FAST_CLIMB_RATE;
            out.climbLoad = static_cast<float>((std::min)(1.0, (std::max)(0.25, (std::max)(riseFactor, throttleFactor))));
            return out;
        }

        out.climbLoad = static_cast<float>(throttleFactor);

        if(error < -DESCENT_DEADBAND && (!(_finite(in.descentHoldRemaining)) || in.descentHoldRemaining <= 0.0))
        {
            const double safeFloor = (maxImmediateSafeRoot > -1e17) ? maxImmediateSafeRoot : maxCorridorRoot;
            const double descentTarget = (std::max)(maxCorridorRoot, safeFloor);
            if(descentTarget - in.rootY < -DESCENT_DEADBAND)
            {
                out.action = DESCEND;
                out.targetRootY = descentTarget;
                out.verticalRate = SMOOTH_DESCENT_RATE;
            }
            return out;
        }

        return out;
    }

    inline int VoyageEtaSeconds(double remaining, double speed)
    {
        if(!_finite(remaining) || !_finite(speed) || remaining <= 1.0 || speed < 0.5)
            return -1;
        const double raw = std::ceil(remaining / speed);
        if(!_finite(raw) || raw < 1.0)
            return 1;
        if(raw > 2000000.0)
            return 2000000;
        return static_cast<int>(raw);
    }

    inline std::wstring FormatEta(int seconds)
    {
        if(seconds <= 0)
            return L"";
        std::wostringstream out;
        if(seconds < 60)
        {
            out << seconds << L"s";
        }
        else if(seconds < 3600)
        {
            const int m = seconds / 60;
            const int s = seconds % 60;
            out << m << L"m";
            if(s > 0)
                out << std::setw(2) << std::setfill(L'0') << s << L"s";
        }
        else
        {
            const int h = seconds / 3600;
            const int m = (seconds % 3600) / 60;
            out << h << L"h" << std::setw(2) << std::setfill(L'0') << m << L"m";
        }
        return out.str();
    }
}
