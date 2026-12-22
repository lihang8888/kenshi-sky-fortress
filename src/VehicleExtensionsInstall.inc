// Audited native time multiplier and read-only loaded terrain access.
    void InstallVehicleExtensions()
    {
        const intptr_t base=reinterpret_cast<intptr_t>(GetModuleHandleW(NULL));
        g_timeReady=true;
        if(!MatchesCode(base+0x66BCD0,0x9,0x8E946346U)) { g_timeReady=false;Record("VEHICLE_EXTENSION_DISABLED signature: multiplier"); }
        if(!MatchesCode(base+0x787170,0x7B,0x6E3A2C88U)) { g_timeReady=false;Record("VEHICLE_EXTENSION_DISABLED signature: multiplierApply"); }
        // The selected game-speed setting is separate from frameSpeedMult.
        // Verify its setter, UI reader and the native render-time multiply,
        // then derive read-only storage from their actual RIP operands.
        if(!MatchesCode(base+0x787300,0x30,0x57D87748U) ||
           !MatchesCode(base+0x7EDC58,0x12,0x638866A0U) ||
           !MatchesCode(base+0x723D70,0x8,0x1808C0E9U))
        { g_timeReady=false;Record("VEHICLE_EXTENSION_DISABLED signature: selectedGameSpeed"); }
        if(g_timeReady)
        {
            int32_t writeOffset=0,renderOffset=0,uiOffset=0;
            memcpy(&writeOffset,reinterpret_cast<const void*>(base+0x78732C),4);
            memcpy(&renderOffset,reinterpret_cast<const void*>(base+0x7EDC5C),4);
            memcpy(&uiOffset,reinterpret_cast<const void*>(base+0x723D74),4);
            const intptr_t storage=base+0x787330+writeOffset;
            if(storage!=base+0x7EDC60+renderOffset || storage!=base+0x723D78+uiOffset ||
               storage!=base+0x21337B0 || ResolveGameMethod(&GameWorld::setGameSpeed,"vehicle selected speed storage")!=base+0x787300)
            { g_timeReady=false;Record("VEHICLE_EXTENSION_DISABLED: selected speed storage mismatch"); }
            else g_selectedGameSpeed=reinterpret_cast<const volatile float*>(storage);
        }
        g_groundReady=true;
        if(!MatchesCode(base+0xA07BA0,0x1D,0xA415B37BU)) { g_groundReady=false;Record("VEHICLE_EXTENSION_DISABLED signature: terrainLoaded"); }
        if(!MatchesCode(base+0x9B2420,0xF5,0xB884719EU)) { g_groundReady=false;Record("VEHICLE_EXTENSION_DISABLED signature: terrainFast"); }
        if(!MatchesCode(base+0x9B28A0,0x27,0xDB01FBAAU)) { g_groundReady=false;Record("VEHICLE_EXTENSION_DISABLED signature: water"); }
        if(ResolveGameMethod(&GameWorld::getFrameSpeedMultiplier,"vehicle simulation multiplier")!=base+0x66BCD0) g_timeReady=false;
        if(ResolveGameMethod(&ZoneMap::getTerrainHeight,"vehicle loaded terrain")!=base+0xA07BA0 ||
            ResolveGameMethod(&UtilityT::getPositionInWater,"vehicle water classification")!=base+0x9B28A0) g_groundReady=false;
        if(g_timeReady)
        {
            std::ostringstream clock;clock<<"VEHICLE_TIME_SOURCE nativeMultiplierOnly=1 selectedStorageAliasesFrame="
                <<(g_selectedGameSpeed==&ou->frameSpeedMult);Record(clock.str());
        }
        g_streamReady=true;
        if(!MatchesCode(base+0xA085C0,0x40,0x00FB7ABEU)) g_streamReady=false;
        if(!MatchesCode(base+0xA0E1B0,0x248,0xC2EFF8B3U)) g_streamReady=false;
        if(!MatchesCode(base+0xA0D6A0,0x195,0x0F152B0AU)) g_streamReady=false;
        if(!MatchesCode(base+0x9FA300,0x7F,0xDBA0F182U)) g_streamReady=false;
        if(!MatchesCode(base+0x9FE280,0xB0,0x6ED70FA5U)) g_streamReady=false;
        if(!MatchesCode(base+0x9FE1E0,0x99,0xC30D9155U)) g_streamReady=false;
        if(!MatchesCode(base+0x9FE0F0,0xE7,0x7FA0BB24U)) g_streamReady=false;
        typedef bool (ZoneManager::*ActivateZone)(ZoneMap*,iVector2,int,ZoneActivationType,float);
        const ActivateZone activate=static_cast<ActivateZone>(&ZoneManager::activateZoneMap);
        if(ResolveGameMethod(activate,"vehicle bounded region lease")!=base+0xA0E1B0 ||
           ResolveGameMethod(&ZoneManager::getZoneMapFromBuildingHandle,"vehicle original owner region")!=base+0xA085C0 ||
           ResolveGameMethod(&ZoneSpacialGrid::getFullKey,"vehicle spatial-grid key")!=base+0x9FA300 ||
           ResolveGameMethod(&ZoneSpacialGrid::update,"vehicle spatial-grid update")!=base+0x9FE280) g_streamReady=false;
        Record(g_streamReady?"VEHICLE_STREAM_READY: max4 home zones;16 local requests/250ms;60s home/8s local leases; grid commit/rollback; saved owner hint":"VEHICLE_STREAM_DISABLED: native region/grid interface validation failed");
        Record(g_timeReady?"VEHICLE_CRUISE_READY: QPC times effective native simulation multiplier ONCE; adaptive integration, swept batches; max24 batches/frame;10ms CPU budget; speed40 default/80 cap; translation inertia":"VEHICLE_CRUISE_DISABLED: time interface validation failed");
        Record(g_groundReady?"VEHICLE_GROUND_READY: loaded terrain only; bounded readonly AABB survey; no descent permission":"VEHICLE_GROUND_DISABLED: terrain interface validation failed");
    }
