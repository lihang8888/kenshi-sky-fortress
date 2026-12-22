// SPDX-License-Identifier: GPL-3.0-or-later
#include <cmath>
#include <cstdio>
#include "VehicleBattery.h"

namespace
{
    int Check(bool ok, const char* name)
    {
        if(!ok) std::printf("FAIL VehicleBattery: %s\n", name);
        return ok ? 0 : 1;
    }

    bool Near(float a, float b)
    {
        return std::fabs(a - b) <= 1e-4f;
    }
}

int main()
{
    int fail = 0;

    // 1. Normal charging scales raw delta by 100x without overflowing maxCharge (12000).
    fail += Check(Near(VehicleBattery::ScaleBatteryChargeStep(10.0f, 10.5f, 12000.0f, 100.0f), 60.0f), "charge_100x");

    // 2. Clamps cleanly at maxCharge when near full.
    fail += Check(Near(VehicleBattery::ScaleBatteryChargeStep(11980.0f, 11981.0f, 12000.0f, 100.0f), 12000.0f), "charge_clamp_max");

    // 3. Discharging scales raw negative delta by 100x and clamps cleanly at 0.
    fail += Check(Near(VehicleBattery::ScaleBatteryChargeStep(500.0f, 499.25f, 12000.0f, 100.0f), 425.0f), "discharge_100x");
    fail += Check(Near(VehicleBattery::ScaleBatteryChargeStep(20.0f, 19.0f, 12000.0f, 100.0f), 0.0f), "discharge_clamp_zero");

    // 4. Zero or unchanged delta / zero maxCharge edge cases.
    fail += Check(Near(VehicleBattery::ScaleBatteryChargeStep(100.0f, 100.0f, 12000.0f, 100.0f), 100.0f), "zero_delta");
    fail += Check(Near(VehicleBattery::ScaleBatteryChargeStep(10.0f, 11.0f, 0.0f, 100.0f), 0.0f), "zero_max_charge");

    if(fail == 0)
        std::puts("VehicleBattery: PASS (100x parallel charge/discharge scaling, clamping, edge guards)");
    return fail;
}
