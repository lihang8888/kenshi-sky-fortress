// SPDX-License-Identifier: GPL-3.0-or-later
#include "VehicleFreeCamera.h"
#include <cmath>
#include <cstdlib>
#include <iostream>

namespace
{
    void Check(bool ok, const char* msg)
    {
        if(!ok)
        {
            std::cerr << "FAIL VehicleFreeCameraTests: " << msg << std::endl;
            std::exit(1);
        }
    }

    VehicleFreeCamera::StepInput BaseSkyInput(double camX, double camZ, double camY, double nativeY)
    {
        VehicleFreeCamera::StepInput in;
        in.camX = camX;
        in.camY = camY;
        in.camZ = camZ;
        in.terrainY = 100.0;
        in.nativeTargetY = nativeY;
        in.dt = 0.05;
        in.shipPresent = true;
        in.ship = VehicleFreeCamera::MakeShipFootprint(true, 1000.0, 2000.0, 450.0, 0.0, 500.0, 600.0);
        return in;
    }
}

int main()
{
    using namespace VehicleFreeCamera;

    // 1. Inside SkyFortress cushion (+-960): native ray drops to terrain, cushion keeps camera at deckTopY (450)
    State st;
    StepResult r = Step(st, BaseSkyInput(1000.0 + 900.0, 2000.0, 450.0, 100.0));
    Check(r.overrideActive && st.cushionEngaged, "cushion should engage inside 960 edge");
    Check(std::fabs(r.desiredY - 450.0) < 1e-6, "inside cushion keeps deckTopY");

    // 2. Halfway through 460-unit transition band: smoothstep(0.5) = 0.5 -> midpoint between 450 and 100 = 275
    r = Step(st, BaseSkyInput(1000.0 + 960.0 + 230.0, 2000.0, 450.0, 100.0));
    Check(r.overrideActive, "active inside rampWidth");
    Check(std::fabs(r.desiredY - 275.0) < 1e-3, "halfway through ramp blends smoothly to 275");
    Check(r.smoothedY < 450.0 && r.smoothedY > 275.0, "smoothedY eases smoothly instead of snapping");

    // 3. Beyond rampWidth (960 + 460): disengages cleanly back to terrain
    r = Step(st, BaseSkyInput(1000.0 + 960.0 + 470.0, 2000.0, 200.0, 100.0));
    Check(!r.overrideActive && !st.cushionEngaged, "beyond ramp disengages cushion");

    // 4. Below deck (looking at ground under ship): does NOT yank camera up onto deck
    st.reset();
    r = Step(st, BaseSkyInput(1000.0 + 600.0, 2000.0, 105.0, 100.0));
    Check(!r.overrideActive && !st.cushionEngaged, "ground camera stays on ground");

    // 5. Rotated 90 deg ship: check oriented OBB XZ bounds
    st.reset();
    StepInput rotIn = BaseSkyInput(1000.0, 2000.0 + 950.0, 450.0, 100.0);
    rotIn.ship.yawRad = 1.5707963267948966;
    r = Step(st, rotIn);
    Check(r.overrideActive && r.outsideDistance == 0.0, "rotated footprint stays level inside 960");

    // 6. PageDown exits high cushion to ground and suppresses re-capture until returning to deck surface or leaving ramp
    StepInput pgIn = BaseSkyInput(1000.0 + 500.0, 2000.0, 450.0, 100.0);
    pgIn.pageDownPressed = true;
    r = Step(st, pgIn);
    Check(!r.overrideActive && st.groundOverride && !st.cushionEngaged, "PageDown releases cushion to ground");
    r = Step(st, BaseSkyInput(1000.0 + 700.0, 2000.0, 450.0, 100.0));
    Check(!r.overrideActive && st.groundOverride, "groundOverride prevents instant re-grab over terrain ray");
    r = Step(st, BaseSkyInput(1000.0, 2000.0, 450.0, 450.0));
    Check(r.overrideActive && !st.groundOverride, "re-engaging over physical deck clears groundOverride");

    // 7. Scheme B: ToggleLock & Alt+Scroll manual height lock
    st.reset();
    ToggleLock(st, 300.0, 100.0, 450.0, true);
    Check(st.heightLocked && std::fabs(st.lockedY - 300.0) < 1e-6, "toggle lock seeds current height");
    const bool justLocked = AdjustManualHeight(st, 240, 300.0, 100.0, 450.0, true); // +2 notches = +48
    Check(!justLocked && std::fabs(st.lockedY - 348.0) < 1e-6, "scroll up raises locked height");
    r = Step(st, BaseSkyInput(5000.0, 5000.0, 348.0, 100.0)); // even far from ship
    Check(r.overrideActive && std::fabs(r.desiredY - 348.0) < 1e-6, "locked height holds everywhere");

    // Clamp to floor & ceiling
    AdjustManualHeight(st, 100000, 348.0, 100.0, 450.0, true);
    Check(std::fabs(st.lockedY - 950.0) < 1e-6, "locked height clamps to deckTopY + 500 ceiling");
    AdjustManualHeight(st, -100000, 950.0, 120.0, 450.0, true);
    Check(std::fabs(st.lockedY - 120.0) < 1e-6, "locked height clamps to terrainY floor");

    // Toggle off + auto-engage via scroll when unlocked
    ToggleLock(st, 120.0, 100.0, 450.0, true);
    Check(!st.heightLocked, "toggle off unlocks");
    const bool engaged = AdjustManualHeight(st, 120, 450.0, 100.0, 450.0, true);
    Check(engaged && st.heightLocked && std::fabs(st.lockedY - 474.0) < 1e-6, "Alt+Scroll auto-locks and steps up");

    // Character follow releases both cushion & lock
    OnFollowObject(st);
    Check(!st.heightLocked && !st.cushionEngaged && !st.groundOverride, "following character clears free camera overrides");

    std::cout << "PASS VehicleFreeCamera: cushion bounds/blend, rotated OBB, PageDown ground override, Alt+Scroll & lock\n";
    return 0;
}
