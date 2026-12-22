#include "TurbineDynamics.h"
#include <cmath>
#include <float.h>
#include <iostream>
#include <limits>

namespace
{
    int g_failures = 0;

    void Check(bool condition, const char* message)
    {
        if(condition) return;
        std::cerr << "FAIL TurbineDynamics: " << message << "\n";
        ++g_failures;
    }

    void StepMany(TurbineDynamics::BankState& s, const TurbineDynamics::Input& in, double side, double dir, int steps)
    {
        for(int i = 0; i < steps; ++i)
            TurbineDynamics::Step(s, in, side, dir, 0.05);
    }
}

int main()
{
    const double degToRad = 3.14159265358979323846 / 180.0;

    // 1. Hover idle stays level with ~2.6 rad/s RPM
    {
        TurbineDynamics::BankState s;
        TurbineDynamics::Input in;
        StepMany(s, in, -1.0, 1.0, 80);
        Check(fabs(s.pitchRad) < 1e-4, "hover pitch stays level");
        Check(fabs(s.rollRad) < 1e-4, "hover roll stays level");
        Check(fabs(s.rpm - 2.6) < 1e-3, "hover idle RPM stays ~2.6");
        Check(s.angleRad > 0.0, "hover spin advances");
    }

    // 2. Forward flight tilts forward (+pitch) and boosts RPM; braking tilts back (-pitch)
    {
        TurbineDynamics::BankState s;
        TurbineDynamics::Input in;
        in.localFwd = 24.0;
        in.maxSpeed = 24.0;
        StepMany(s, in, 1.0, -1.0, 80);
        Check(s.pitchRad > 20.0 * degToRad, "forward flight pitches forward");
        Check(s.rpm > 6.0, "forward flight increases RPM");
        Check(s.angleRad < 0.0, "reverse spin dir advances negatively");

        in.braking = true;
        StepMany(s, in, 1.0, -1.0, 80);
        Check(s.pitchRad < -13.0 * degToRad, "braking pitches backward");
    }

    // 3. Left (+yaw) and right (-yaw) turning produce differential pitch & RPM across -X and +X banks
    {
        TurbineDynamics::BankState rightBank; // sideSign = -1 (-X, outer on +yaw left turn)
        TurbineDynamics::BankState leftBank;  // sideSign = +1 (+X, inner on +yaw left turn)
        TurbineDynamics::Input in;
        in.localFwd = 12.0;
        in.maxSpeed = 24.0;
        in.yawRate = 0.25;
        in.maxYawRate = 0.25;
        StepMany(rightBank, in, -1.0, 1.0, 80);
        StepMany(leftBank, in, 1.0, -1.0, 80);
        Check(rightBank.pitchRad > leftBank.pitchRad + 20.0 * degToRad, "+yaw tilts outer right bank farther than inner left bank");
        Check(rightBank.rpm > leftBank.rpm + 3.5, "+yaw drives outer right bank RPM higher");

        in.yawRate = -0.25;
        StepMany(rightBank, in, -1.0, 1.0, 80);
        StepMany(leftBank, in, 1.0, -1.0, 80);
        Check(leftBank.pitchRad > rightBank.pitchRad + 20.0 * degToRad, "-yaw tilts outer left bank farther than inner right bank");
        Check(leftBank.rpm > rightBank.rpm + 3.5, "-yaw drives outer left bank RPM higher");
    }

    // 4. Lateral strafe rolls into strafe direction; climb boosts RPM and descent throttles down >= 1.4
    {
        TurbineDynamics::BankState s;
        TurbineDynamics::Input in;
        in.localStrafe = 24.0;
        in.maxSpeed = 24.0;
        StepMany(s, in, 1.0, 1.0, 80);
        Check(s.rollRad < -10.0 * degToRad, "strafe rolls into strafe direction");

        TurbineDynamics::BankState climb, descend;
        TurbineDynamics::Input up, down;
        up.localLift = 12.0;
        down.localLift = -12.0;
        StepMany(climb, up, 1.0, 1.0, 80);
        StepMany(descend, down, 1.0, 1.0, 80);
        Check(climb.rpm > 5.5, "climb boosts RPM");
        Check(descend.rpm >= 1.4 && descend.rpm < 2.0, "descent throttles down safely >= 1.4");

        TurbineDynamics::BankState fastSim;
        TurbineDynamics::Input loadIn;
        loadIn.localFwd = 12.0;
        loadIn.maxSpeed = 75.0;
        loadIn.climbLoad = 0.9;
        for(int i = 0; i < 10; ++i)
            TurbineDynamics::Step(fastSim, loadIn, 1.0, 1.0, 0.30);
        Check(fastSim.pitchRad < -10.0 * degToRad && fastSim.rpm > 5.5, "climbLoad tilts and boosts auxiliary fans at 5x dt");
    }

    // 5. Non-finite inputs and bad dt stay finite and safe
    {
        TurbineDynamics::BankState s;
        const double nanVal = std::numeric_limits<double>::quiet_NaN();
        s.pitchRad = nanVal;
        s.rollRad = nanVal;
        s.rpm = nanVal;
        s.angleRad = nanVal;
        TurbineDynamics::Input bad;
        bad.localFwd = nanVal;
        bad.yawRate = nanVal;
        TurbineDynamics::Step(s, bad, 1.0, 1.0, 0.0);
        TurbineDynamics::Step(s, bad, 1.0, 1.0, 0.05);
        Check(_finite(s.pitchRad) && _finite(s.rollRad) && _finite(s.rpm) && _finite(s.angleRad), "non-finite inputs stay finite");
    }

    if(g_failures != 0) return 1;
    std::cout << "PASS TurbineDynamics: hover, forward/brake tilt, yaw differential pitch/RPM, strafe roll, climb/descent, NaN guards\n";
    return 0;
}
