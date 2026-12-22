// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

namespace VehicleBattery
{
    // 100012 Shipboard Battery Bay outputs 4000W vs vanilla Battery Bank's 40W (100x parallel scale).
    // Vanilla UseableStuff::threadedUpdate divides grid charge/drain by powerOutput, capping charge
    // rate at 1x vanilla unless scaled back to parallel bank equivalence.
    const float BATTERY_BAY_PARALLEL_SCALE = 100.0f;

    inline float ClampBatteryCharge(float charge, float maxCharge)
    {
        if(maxCharge <= 0.0f || charge <= 0.0f) return 0.0f;
        if(charge >= maxCharge) return maxCharge;
        return charge;
    }

    inline float ScaleBatteryChargeStep(float before, float after, float maxCharge, float scale)
    {
        if(maxCharge <= 0.0f) return 0.0f;
        if(scale <= 1.0f || after == before)
            return ClampBatteryCharge(after, maxCharge);
        const float rawDelta = after - before;
        return ClampBatteryCharge(before + rawDelta * scale, maxCharge);
    }
}
