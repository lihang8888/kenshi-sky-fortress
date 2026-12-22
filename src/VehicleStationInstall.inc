// Steam 1.0.65. Check the full bodies including chained unwind fragments.
    void InstallStationAndMap()
    {
        const intptr_t base=reinterpret_cast<intptr_t>(GetModuleHandleW(NULL));
        g_townReady=offsetof(Building,_town)==0x1D0 && offsetof(Town,pos)==0x48 &&
            ResolveGameMethod(&hand::getTown,"ship town handle")==base+0x791DE0 &&
            ResolveGameMethod(&Town::setPosition,"ship town center")==base+0x4EB4A0 &&
            MatchesCode(base+0x791DE0,0x93,0x2CC72180U) && MatchesCode(base+0x4EB4A0,0x20,0xA00F7DCFU) &&
            MatchesCode(base+0x9510E0,4,0xEDEDE404U);
        if(g_townReady && offsetof(Town,power_Stat)==0x474 && offsetof(Town,maxPower_Stat)==0x478 &&
            offsetof(Town,handle)==0x58 && offsetof(Building,_town)==0x1D0 &&
            ResolveGameMethod(&Town::_NV_updatePowerGrid,"ship power grid")==base+0x92BE90 &&
            MatchesCode(base+0x92BE90,0x649,0xBEE8EE24U) && MatchesCode(base+0x357E2,5,0xD2DECD56U) &&
            MatchesCode(base+0x9491F0,0x131,0x900FEB1EU))
        {
            g_gridReturn=reinterpret_cast<void*>(base+0x92BF08);
            g_gridReady=KenshiLib::SUCCESS==KenshiLib::AddHook(base+0x92BE90,GridUpdateHook,&g_originalGrid) &&
                KenshiLib::SUCCESS==KenshiLib::AddHook(base+0x9491F0,GridSortHook,&g_originalSort);
        }
        if(g_interactionReady && sizeof(MyGUI::MouseButton)==4 &&
            MatchesCode(base+0x48C680,0xBE,0xCB371C71U) && MatchesCode(base+0x2F95,5,0x210CFCE9U) &&
            MatchesCode(base+0x48C4E0,0x18D,0xDF2C0DFAU) && MatchesCode(base+0x48B490,0x16,0xE763CC6CU))
        {
            g_mapWorld=reinterpret_cast<MapWorldFn>(base+0x48C4E0);
            g_mapMarker=reinterpret_cast<MapMarkerFn>(base+0x48B490);
            g_mapReady=KenshiLib::SUCCESS==KenshiLib::AddHook(base+0x48C680,MapReleaseHook,&g_mapRelease);
        }
        bool labels=false;
        if(g_mapReady && MatchesCode(base+0x49A200,0x2BC,0xA721F5AEU) &&
            MatchesCode(base+0x48B950,0x80,0x88064AA8U))
        {
            g_mapProject=reinterpret_cast<MapProjectFn>(base+0x48B950);
            labels=KenshiLib::SUCCESS==KenshiLib::AddHook(base+0x49A200,MapUpdateHook,&g_mapUpdate);
        }
        std::ostringstream ev;ev<<"VEHICLE_STATION_INTERFACES town="<<g_townReady<<" grid="<<g_gridReady<<" map="<<g_mapReady<<" labels="<<labels;
        Record(ev.str());
    }
