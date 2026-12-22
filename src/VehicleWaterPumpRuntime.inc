// SPDX-License-Identifier: GPL-3.0-or-later
// Native RainCollectorBuilding::getRainAmount hook for Shipboard Water Pump Stations (100014):
// collects rainfall normally while flying/unmoored, and pumps surface/water aquifers natively while moored.
    static float (*g_rainAmountOriginal)(const RainCollectorBuilding*) = NULL;
    static bool g_waterPumpHookReady = false;

    Building* FindMooredHostForPump(Building* pump)
    {
        if(!pump || !InGame() || !pump->isPhysical()) return NULL;
        Building* controlled = g_target.getBuilding();
        if(OwnVehicle(controlled) && CurrentMooring(controlled) &&
            PointInsideVehicleBuildXZ(controlled, pump->pos, 48.0) &&
            fabs(pump->pos.y - controlled->pos.y) <= 220.0f)
            return controlled;
        for(std::map<std::string, hand>::const_iterator it = g_vehicles.begin(); it != g_vehicles.end(); ++it)
        {
            Building* ship = it->second.getBuilding();
            if(!ship || ship == controlled || !OwnVehicle(ship) || !CurrentMooring(ship)) continue;
            if(PointInsideVehicleBuildXZ(ship, pump->pos, 48.0) &&
                fabs(pump->pos.y - ship->pos.y) <= 220.0f)
                return ship;
        }
        return NULL;
    }

    float ComputeMooredGroundPumpEfficiency(Building* pump, Building* host)
    {
        if(!pump || !host) return 0.0f;
        const float x = pump->pos.x;
        const float z = pump->pos.z;
        if(g_groundReady && UtilityT::getPositionInWater(x, z))
            return 1.0f;
        double groundY = host->pos.y - 120.0;
        bool wet = false;
        if(GroundSurface(Vector(x, pump->pos.y, z), groundY, wet))
        {
            if(wet) return 1.0f;
            if(ou && ou->zoneMgr)
            {
                const Ogre::Vector3 groundPt(x, static_cast<float>(groundY), z);
                const GroundType gt = ou->zoneMgr->getGroundType(groundPt);
                if(gt == GROUND_WATER) return 1.0f;
                if(gt == GROUND_MUD) return 0.90f;
                if(gt == GROUND_GRASS || gt == GROUND_DIRT || gt == GROUND_SNOW) return 0.70f;
                return 0.45f;
            }
        }
        return 0.45f;
    }

    float __fastcall ShipWaterPumpRainHook(const RainCollectorBuilding* self)
    {
        const float rainEff = g_rainAmountOriginal(self);
        Building* b = const_cast<RainCollectorBuilding*>(self);
        if(!b || !VehicleCatalog::WaterPump(TemplateID(b)) || !b->isPhysical())
            return rainEff;
        Building* host = FindMooredHostForPump(b);
        if(!host) return rainEff;
        const float pumpEff = ComputeMooredGroundPumpEfficiency(b, host);
        return (std::max)(rainEff, pumpEff);
    }

    void InstallVehicleWaterPumpHook()
    {
        const intptr_t rainFn = ResolveGameMethod(&RainCollectorBuilding::getRainAmount, "RainCollectorBuilding getRainAmount");
        const bool sigOk = MatchesCode(rainFn, 0x40, 0xEF4DB0C7U);
        if(rainFn && sigOk && KenshiLib::SUCCESS == KenshiLib::AddHook(rainFn, ShipWaterPumpRainHook, &g_rainAmountOriginal))
        {
            g_waterPumpHookReady = true;
            Record("VEHICLE_WATER_PUMP_HOOK_READY rva=0x2983C0 nativeRainPlusMooredGroundPump=1");
        }
        else
        {
            std::ostringstream ev;
            ev << "VEHICLE_WATER_PUMP_HOOK_DISABLED addr=" << std::hex << rainFn << " sig=" << (sigOk ? 1 : 0);
            Record(ev.str());
        }
    }
