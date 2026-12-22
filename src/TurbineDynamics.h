// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <algorithm>
#include <cmath>
#include <float.h>

namespace TurbineDynamics
{
    inline double Clamp(double v, double lo, double hi)
    {
        if(!_finite(v)) return 0.0;
        return (std::max)(lo, (std::min)(hi, v));
    }

    inline double SafeFinite(double v, double fallback = 0.0)
    {
        return _finite(v) ? v : fallback;
    }

    struct Input
    {
        double localFwd;
        double localStrafe;
        double localLift;
        double climbLoad;
        double maxSpeed;
        double liftSpeed;
        double yawRate;
        double maxYawRate;
        bool braking;
        Input() : localFwd(0.0), localStrafe(0.0), localLift(0.0), climbLoad(0.0),
            maxSpeed(24.0), liftSpeed(12.0), yawRate(0.0), maxYawRate(0.25), braking(false) {}
    };

    struct BankState
    {
        double pitchRad;
        double rollRad;
        double rpm;
        double angleRad;
        BankState() : pitchRad(0.0), rollRad(0.0), rpm(2.6), angleRad(0.0) {}
    };

    // sideSign: -1.0 for -X (starboard/right) bank, +1.0 for +X (port/left) bank.
    // Right-handed +yaw turns +Z toward +X (left turn), making -X outer (+pitch, +rpm) and +X inner.
    inline void Step(BankState& s, const Input& in, double sideSign, double spinDir, double dt)
    {
        if(!_finite(dt) || dt <= 0.0) return;
        double remaining = (std::min)(dt, 0.50);
        const double degToRad = 3.14159265358979323846 / 180.0;
        const double maxSpd = (std::max)(1.0, SafeFinite(in.maxSpeed, 24.0));
        const double maxLift = (std::max)(1.0, SafeFinite(in.liftSpeed, 12.0));
        const double maxYaw = (std::max)(0.02, SafeFinite(in.maxYawRate, 0.25));

        const double fwdNorm = Clamp(SafeFinite(in.localFwd) / maxSpd, -1.0, 1.0);
        const double strafeNorm = Clamp(SafeFinite(in.localStrafe) / maxSpd, -1.0, 1.0);
        const double liftNorm = Clamp(SafeFinite(in.localLift) / maxLift, -1.0, 1.0);
        const double climbNorm = Clamp(SafeFinite(in.climbLoad), 0.0, 1.0);
        const double yawNorm = Clamp(SafeFinite(in.yawRate) / maxYaw, -1.0, 1.0);
        const double side = (sideSign < 0.0) ? -1.0 : 1.0;

        const double fwdPitchDeg = in.braking
            ? (-fabs(fwdNorm) * 15.0)
            : (fwdNorm >= 0.0 ? fwdNorm * 22.0 : fwdNorm * 15.0);
        const double climbPitchDeg = (liftNorm > 0.0 || climbNorm > 0.0)
            ? (-(std::max)(liftNorm, climbNorm) * 18.0)
            : 0.0;
        const double yawPitchDeg = -side * yawNorm * 16.0;
        const double targetPitch = Clamp((fwdPitchDeg + climbPitchDeg + yawPitchDeg) * degToRad, -28.0 * degToRad, 28.0 * degToRad);
        const double targetRoll = Clamp(-strafeNorm * 12.0 * degToRad, -16.0 * degToRad, 16.0 * degToRad);

        const double liftBoost = (liftNorm >= 0.0) ? (liftNorm * 3.2) : (liftNorm * 1.2);
        const double climbExtra = climbNorm * 3.6;
        const double verticalRpm = (climbNorm > 0.0) ? (std::max)(liftBoost, climbExtra) : liftBoost;
        const double yawRpm = -side * yawNorm * 2.2;
        const double targetRpm = Clamp(
            2.6 + fabs(fwdNorm) * 3.8 + fabs(strafeNorm) * 1.5 + verticalRpm + yawRpm,
            1.4, 12.0);

        if(!_finite(s.pitchRad)) s.pitchRad = 0.0;
        if(!_finite(s.rollRad)) s.rollRad = 0.0;
        if(!_finite(s.rpm)) s.rpm = 2.6;
        if(!_finite(s.angleRad)) s.angleRad = 0.0;

        const double dir = (spinDir < 0.0) ? -1.0 : 1.0;
        const double wrap = 628.3185307179586;
        while(remaining > 1e-6)
        {
            const double stepDt = (std::min)(remaining, 0.1);
            remaining -= stepDt;
            const double alpha = 1.0 - std::exp(-stepDt * 5.0);
            s.pitchRad += (targetPitch - s.pitchRad) * alpha;
            s.rollRad += (targetRoll - s.rollRad) * alpha;
            s.rpm += (targetRpm - s.rpm) * alpha;
            s.angleRad += stepDt * s.rpm * dir;
        }
        if(s.angleRad > wrap) s.angleRad = std::fmod(s.angleRad, wrap);
        else if(s.angleRad < -wrap) s.angleRad = std::fmod(s.angleRad, wrap);
    }
}
