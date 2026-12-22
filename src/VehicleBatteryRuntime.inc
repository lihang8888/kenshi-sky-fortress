// SPDX-License-Identifier: GPL-3.0-or-later
// Native UseableStuff::threadedUpdate hook for Shipboard Battery Bays (100012):
// scales native powerTimeStored integration delta by BATTERY_BAY_PARALLEL_SCALE (100x)
// so a 4000W/12000cap bank charges and discharges at true 100x vanilla Battery Bank rate.
    static void (*g_useableThreadedUpdateOriginal)(UseableStuff*) = NULL;
    static bool g_batteryHookReady = false;

    void __fastcall UseableStuffThreadedUpdateHook(UseableStuff* self)
    {
        if(!self || !g_useableThreadedUpdateOriginal) return;
        if(!VehicleCatalog::BatteryBay(TemplateID(self)) || !self->isPhysical())
        {
            g_useableThreadedUpdateOriginal(self);
            return;
        }
        const float before = self->powerTimeStored;
        g_useableThreadedUpdateOriginal(self);
        const float after = self->powerTimeStored;
        if(after != before)
            self->powerTimeStored = VehicleBattery::ScaleBatteryChargeStep(
                before, after, self->getBatteryChargeMax(), VehicleBattery::BATTERY_BAY_PARALLEL_SCALE);
    }

    void InstallVehicleBatteryHook()
    {
        const intptr_t updateFn = ResolveGameMethod(&UseableStuff::_NV_threadedUpdate, "UseableStuff threadedUpdate");
        const bool sigOk = MatchesCode(updateFn, 0x10, 0xD82565B3U);
        if(updateFn && sigOk && KenshiLib::SUCCESS == KenshiLib::AddHook(updateFn, UseableStuffThreadedUpdateHook, &g_useableThreadedUpdateOriginal))
        {
            g_batteryHookReady = true;
            Record("VEHICLE_BATTERY_HOOK_READY rva=0x299460 scale=100");
        }
        else
        {
            std::ostringstream ev;
            ev << "VEHICLE_BATTERY_HOOK_DISABLED addr=" << std::hex << updateFn << " sig=" << (sigOk ? 1 : 0);
            Record(ev.str());
        }
    }
