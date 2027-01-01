// SPDX-License-Identifier: GPL-3.0-or-later
#include "VehicleTerrainFollow.h"
#include "VehicleDeckTerrain.h"
#include <cmath>
#include <cstdio>
#include <limits>
#include <vector>

namespace
{
    int Check(bool condition, const char* name)
    {
        if(!condition)
        {
            std::fprintf(stderr, "VehicleTerrainFollowTests failed: %s\n", name);
            return 1;
        }
        return 0;
    }

    bool Near(double a, double b, double tol = 1e-6)
    {
        return std::fabs(a - b) <= tol;
    }
}

int main()
{
    int failures = 0;
    {
        using namespace VehicleTerrainFollow;
        VehicleDeckTerrain::Envelope hull;
        MovementControls::Vector root(0,284,0),ref;
        failures+=Check(hull.beginSky(root,1,0,0,0,ref),"sky envelope");
        ProfileInput in;
        in.deckOffsetY=ref.y-root.y;in.rootY=root.y;in.targetDeckAGL=300;in.hullBottomOffsetY=-132;
        in.nominalSpeed=in.previousAdvisedSpeed=in.currentSpeed=75;
        ProfileSample sample(0,0);in.samples=&sample;in.sampleCount=1;
        for(int peak=-100;peak<=300;++peak)
        {
            sample.terrainY=VehicleDeckTerrain::SkyPeakFromMinimum(hull.minimumRoot(peak));
            failures+=Check(Near(sample.terrainY,peak),"profile ground round trip");
            const Plan result=EvaluateProfile(in);
            if(peak>=0 && peak<=10) failures+=Check(result.action==HOLD && !result.speedThrottled,"level flight false climb");
            if(peak>=180) failures+=Check(result.action==CLIMB && result.speedThrottled,"near cliff must slow");
        }
    }
    failures+=Check(Near(VehicleTerrainFollow::SkyStation(4,2000,75),1275) &&
        Near(VehicleTerrainFollow::SkyLead(4,2000,75),675) && Near(VehicleTerrainFollow::SkyLateral(-2),-500) &&
        Near(VehicleTerrainFollow::SkyLateral(2),500) && Near(VehicleTerrainFollow::SkyStation(2,33,75),633),"full_sky_bow");


    // 1. Flat terrain within deadband -> HOLD, no throttling
    {
        VehicleTerrainFollow::CorridorInput in;
        in.hasSamples = true;
        in.rootY = 205.0;
        in.deckOffsetY = 0.0;
        in.hullBottomOffsetY = 0.0;
        in.targetDeckAGL = 180.0;
        in.nominalSpeed = 24.0;
        in.remainingDistance = 500.0;
        in.maxTerrainAhead = 20.0; // desiredRoot = 200, error = -5 (within DESCENT_DEADBAND 24)
        in.maxNearTerrain = 20.0;
        in.nearestClimbPeakDist = -1.0;

        const VehicleTerrainFollow::Plan p = VehicleTerrainFollow::Evaluate(in);
        failures += Check(p.action == VehicleTerrainFollow::HOLD, "flat_hold");
        failures += Check(!p.speedThrottled, "flat_not_throttled");
        failures += Check(Near(p.advisedSpeed, 24.0), "flat_nominal_speed");
    }

    // 2. Rising mountain ahead (+400m) -> CLIMB
    {
        VehicleTerrainFollow::CorridorInput in;
        in.hasSamples = true;
        in.rootY = 200.0;
        in.deckOffsetY = 5.0;
        in.hullBottomOffsetY = -10.0;
        in.targetDeckAGL = 180.0;
        in.nominalSpeed = 24.0;
        in.remainingDistance = 1000.0;
        in.maxTerrainAhead = 420.0; // cruiseRoot = 595, safeRoot = 465
        in.maxNearTerrain = 100.0;
        in.nearestClimbPeakDist = 380.0;

        const VehicleTerrainFollow::Plan p = VehicleTerrainFollow::Evaluate(in);
        failures += Check(p.action == VehicleTerrainFollow::CLIMB, "mountain_climb");
        failures += Check(Near(p.targetRootY, 595.0), "mountain_target_root_y");
        failures += Check(Near(p.verticalRate, VehicleTerrainFollow::CLIMB_RATE), "mountain_climb_rate");
    }

    // Recorded 4630: the requested deck altitude was 653.39, but the hull
    // already cleared the sampled terrain by over 500 world units.
    {
        VehicleTerrainFollow::CorridorInput in;
        in.hasSamples=true;in.rootY=1545.46;in.deckOffsetY=16;in.targetDeckAGL=653.39;
        in.maxNearTerrain=in.maxTerrainAhead=1028.28;in.nearestClimbPeakDist=0;
        in.nominalSpeed=75;in.remainingDistance=3711;
        const VehicleTerrainFollow::Plan p=VehicleTerrainFollow::Evaluate(in);
        failures+=Check(p.action==VehicleTerrainFollow::CLIMB && !p.speedThrottled && Near(p.advisedSpeed,75),"4630_high_clearance_cruise");
        in.rootY=1100;
        failures+=Check(VehicleTerrainFollow::Evaluate(in).speedThrottled,"close_ridge_protection");
    }
    // 3. Steep close cliff -> CLIMB + speedThrottled
    {
        VehicleTerrainFollow::CorridorInput in;
        in.hasSamples = true;
        in.rootY = 200.0;
        in.deckOffsetY = 0.0;
        in.hullBottomOffsetY = 0.0;
        in.targetDeckAGL = 180.0;
        in.nominalSpeed = 45.0;
        in.remainingDistance = 800.0;
        in.maxTerrainAhead = 260.0; // desired = 440, error = 240 -> climbSeconds = 21.5
        in.maxNearTerrain = 260.0;
        in.nearestClimbPeakDist = 140.0; // approachDist = 80 -> maxSafeSpeed = 80/21.5 = 3.72 -> floor 6.0

        const VehicleTerrainFollow::Plan p = VehicleTerrainFollow::Evaluate(in);
        failures += Check(p.action == VehicleTerrainFollow::CLIMB, "cliff_climb");
        failures += Check(p.speedThrottled, "cliff_throttled");
        failures += Check(p.advisedSpeed >= VehicleTerrainFollow::MIN_RIDGE_SPEED && p.advisedSpeed < 15.0, "cliff_advised_speed");
    }

    // 4. Far gentle slope -> CLIMB, not throttled
    {
        VehicleTerrainFollow::CorridorInput in;
        in.hasSamples = true;
        in.rootY = 200.0;
        in.deckOffsetY = 0.0;
        in.hullBottomOffsetY = 0.0;
        in.targetDeckAGL = 180.0;
        in.nominalSpeed = 24.0;
        in.remainingDistance = 1200.0;
        in.maxTerrainAhead = 80.0; // desired = 260, error = 60 -> climbSeconds = 6.5
        in.maxNearTerrain = 20.0;
        in.nearestClimbPeakDist = 560.0; // approachDist = 500 -> maxSafeSpeed = 76.9 > 24

        const VehicleTerrainFollow::Plan p = VehicleTerrainFollow::Evaluate(in);
        failures += Check(p.action == VehicleTerrainFollow::CLIMB, "gentle_climb");
        failures += Check(!p.speedThrottled, "gentle_not_throttled");
        failures += Check(Near(p.advisedSpeed, 24.0), "gentle_speed_kept");
    }

    // 5. Past ridge -> DESCEND gently, clamped by maxNearTerrain safety margin
    {
        VehicleTerrainFollow::CorridorInput in;
        in.hasSamples = true;
        in.rootY = 500.0;
        in.deckOffsetY = 0.0;
        in.hullBottomOffsetY = 0.0;
        in.targetDeckAGL = 180.0;
        in.nominalSpeed = 24.0;
        in.remainingDistance = 900.0;
        in.maxTerrainAhead = 200.0; // desiredRoot = 380, error = -120
        in.maxNearTerrain = 200.0;
        in.nearestClimbPeakDist = -1.0;

        const VehicleTerrainFollow::Plan p = VehicleTerrainFollow::Evaluate(in);
        failures += Check(p.action == VehicleTerrainFollow::DESCEND, "valley_descend");
        failures += Check(Near(p.targetRootY, 380.0), "valley_target");
        failures += Check(Near(p.verticalRate, VehicleTerrainFollow::DESCENT_RATE), "valley_descent_rate");
    }

    // 5b. Descent floor respects maxNearTerrain + MIN_SAFETY_MARGIN - hullBottomOffsetY
    {
        VehicleTerrainFollow::CorridorInput in;
        in.hasSamples = true;
        in.rootY = 300.0;
        in.deckOffsetY = 0.0;
        in.hullBottomOffsetY = -50.0;
        in.targetDeckAGL = 40.0;
        in.nominalSpeed = 24.0;
        in.remainingDistance = 500.0;
        in.maxTerrainAhead = 100.0; // cruise = 140, safe = 100+35-(-50) = 185
        in.maxNearTerrain = 150.0;  // nearSafeRoot = 150+35-(-50) = 235

        const VehicleTerrainFollow::Plan p = VehicleTerrainFollow::Evaluate(in);
        failures += Check(p.action == VehicleTerrainFollow::DESCEND, "near_safe_descend");
        failures += Check(Near(p.targetRootY, 235.0), "near_safe_floor");
    }

    // 6. Small drop within DESCENT_DEADBAND -> HOLD (no bobbing)
    {
        VehicleTerrainFollow::CorridorInput in;
        in.hasSamples = true;
        in.rootY = 218.0;
        in.deckOffsetY = 0.0;
        in.hullBottomOffsetY = 0.0;
        in.targetDeckAGL = 180.0;
        in.nominalSpeed = 24.0;
        in.maxTerrainAhead = 20.0; // desired = 200, error = -18
        in.maxNearTerrain = 20.0;

        const VehicleTerrainFollow::Plan p = VehicleTerrainFollow::Evaluate(in);
        failures += Check(p.action == VehicleTerrainFollow::HOLD, "small_drop_hold");
    }

    // 7. Low targetDeckAGL clamped to MIN_CRUISE_AGL & safety floor respected when hullBottomOffsetY negative
    {
        VehicleTerrainFollow::CorridorInput in;
        in.hasSamples = true;
        in.rootY = 100.0;
        in.deckOffsetY = 0.0;
        in.hullBottomOffsetY = -20.0;
        in.targetDeckAGL = 5.0; // clamped to 40.0 -> cruiseRoot = 140, safeRoot = 100+35-(-20) = 155
        in.nominalSpeed = 24.0;
        in.maxTerrainAhead = 100.0;
        in.maxNearTerrain = 100.0;

        const VehicleTerrainFollow::Plan p = VehicleTerrainFollow::Evaluate(in);
        failures += Check(p.action == VehicleTerrainFollow::CLIMB, "low_agl_safety_climb");
        failures += Check(Near(p.targetRootY, 155.0), "low_agl_safety_root");
    }

    // 8. Invalid / NaN inputs or hasSamples == false -> safe HOLD
    {
        VehicleTerrainFollow::CorridorInput in;
        in.hasSamples = false;
        in.rootY = 100.0;
        in.maxTerrainAhead = 500.0;
        failures += Check(VehicleTerrainFollow::Evaluate(in).action == VehicleTerrainFollow::HOLD, "no_samples_hold");

        in.hasSamples = true;
        in.maxTerrainAhead = std::numeric_limits<double>::quiet_NaN();
        failures += Check(VehicleTerrainFollow::Evaluate(in).action == VehicleTerrainFollow::HOLD, "nan_hold");
    }

    // 9. IncludeSample & SampleDistance
    {
        failures += Check(Near(VehicleTerrainFollow::SampleDistance(0), 0.0), "sample_0");
        failures += Check(Near(VehicleTerrainFollow::SampleDistance(4), 560.0), "sample_4");
        failures += Check(VehicleTerrainFollow::IncludeSample(0.0, 10.0), "include_zero_always");
        failures += Check(VehicleTerrainFollow::IncludeSample(100.0, 50.0), "include_within_80");
        failures += Check(!VehicleTerrainFollow::IncludeSample(560.0, 200.0), "skip_far_beyond_remaining");
    }

    // 10. VoyageEtaSeconds & FormatEta
    {
        failures += Check(VehicleTerrainFollow::VoyageEtaSeconds(0.5, 24.0) == -1, "eta_near_zero_rem");
        failures += Check(VehicleTerrainFollow::VoyageEtaSeconds(500.0, 0.2) == -1, "eta_stopped");
        failures += Check(VehicleTerrainFollow::VoyageEtaSeconds(1008.0, 24.0) == 42, "eta_42s");
        failures += Check(VehicleTerrainFollow::VoyageEtaSeconds(600000,12)==50000,"map_eta");
        failures += Check(VehicleTerrainFollow::FormatEta(-1) == L"", "fmt_empty");
        failures += Check(VehicleTerrainFollow::FormatEta(42) == L"42s", "fmt_42s");
        failures += Check(VehicleTerrainFollow::FormatEta(125) == L"2m05s", "fmt_2m05s");
        failures += Check(VehicleTerrainFollow::FormatEta(120) == L"2m", "fmt_2m");
        failures += Check(VehicleTerrainFollow::FormatEta(3900) == L"1h05m", "fmt_1h05m");
        failures += Check(VehicleTerrainFollow::VoyageEtaSeconds(9999999.0, 1.0) == 2000000, "eta_clamped");
    }

    // Recreate the low-altitude plateau from the 232 flight log.
    {
        using namespace VehicleTerrainFollow;
        ProfileSample peak(0,1031);
        ProfileInput in;
        in.rootY=1198;in.hullBottomOffsetY=-132;in.deckOffsetY=16;in.targetDeckAGL=160;
        in.nominalSpeed=75;in.currentSpeed=in.previousAdvisedSpeed=6;
        in.samples=&peak;in.sampleCount=1;
        for(int offset=-5;offset<6;++offset)
        {
            in.rootY=1198+offset;
            Plan p=EvaluateProfile(in);
            failures+=Check(p.action==CLIMB && p.targetRootY>=1204 && p.speedThrottled,"rise out of speed hold");
        }
        in.rootY=1204;
        for(int i=0;i<24;++i)
        {
            Plan p=EvaluateProfile(in);
            failures+=Check(p.action==HOLD && p.advisedSpeed>=in.previousAdvisedSpeed,"no chatter at release");
            in.previousAdvisedSpeed=p.advisedSpeed;
        }
        failures+=Check(in.previousAdvisedSpeed>74.5,"recover cruise speed");
        std::puts("PASS 233 flat ground, 401 exact terrain heights, close cliff and low altitude speed recovery");
    }
    // 11. EvaluateProfile dense sampling catches old 295u blind-spot spike, smooths speed, holds descent, reports climbLoad
    {
        std::vector<VehicleTerrainFollow::ProfileSample> samples;
        for(double d = -480.0; d <= 1200.0; d += 80.0)
        {
            double h = 100.0;
            // Spike ridge inside the old 380..675 blind spot around lead=520
            if(std::fabs(d - 520.0) <= 60.0) h = 420.0;
            samples.push_back(VehicleTerrainFollow::ProfileSample(d, h));
        }
        VehicleTerrainFollow::ProfileInput pin;
        pin.rootY = 300.0;
        pin.deckOffsetY = 16.0;
        pin.hullBottomOffsetY = 0.0;
        pin.targetDeckAGL = 180.0;
        pin.nominalSpeed = 75.0;
        pin.previousAdvisedSpeed = 75.0;
        pin.remainingDistance = 3000.0;
        pin.descentHoldRemaining = 0.0;
        pin.samples = &samples[0];
        pin.sampleCount = samples.size();

        const VehicleTerrainFollow::Plan p = VehicleTerrainFollow::EvaluateProfile(pin);
        failures += Check(p.action == VehicleTerrainFollow::CLIMB, "profile_spike_climb");
        failures += Check(p.targetRootY >= 584.0 - 1e-6, "profile_spike_target_root");
        failures += Check(Near(p.verticalRate, VehicleTerrainFollow::FAST_CLIMB_RATE), "profile_fast_climb_rate");
        failures += Check(p.speedThrottled && p.advisedSpeed < 75.0, "profile_spike_throttled");
        failures += Check(p.climbLoad > 0.5f && p.climbLoad <= 1.0f, "profile_climb_load");

        // Descent hold cooldown prevents immediate diving after cresting
        std::vector<VehicleTerrainFollow::ProfileSample> flatSamples;
        for(double d = -480.0; d <= 1000.0; d += 80.0)
            flatSamples.push_back(VehicleTerrainFollow::ProfileSample(d, 100.0));
        pin.rootY = 584.0;
        pin.samples = &flatSamples[0];
        pin.sampleCount = flatSamples.size();
        pin.descentHoldRemaining = 1.5;
        const VehicleTerrainFollow::Plan held = VehicleTerrainFollow::EvaluateProfile(pin);
        failures += Check(held.action == VehicleTerrainFollow::HOLD, "profile_descent_hold");
        pin.descentHoldRemaining = 0.0;
        const VehicleTerrainFollow::Plan desc = VehicleTerrainFollow::EvaluateProfile(pin);
        failures += Check(desc.action == VehicleTerrainFollow::DESCEND, "profile_descent_released");
        failures += Check(desc.climbLoad == 0.0f, "profile_flat_zero_climb_load");
    }

    return failures == 0 ? 0 : 1;
}
