// Steam1.0.65 only; generated/reviewed native call and listener boundaries.
    void InstallVehicleDriving()
    {
        const intptr_t base=reinterpret_cast<intptr_t>(GetModuleHandleW(NULL));
        if(MatchesCode(base+0x7DB130,0x8C,0xB6C38643U) &&
            ResolveGameMethod(&PhysicsActual::setActorCollisionGroup,"vehicle component shape-array ABI")==base+0x7DB130 &&
            MatchesCode(base+0x9B6230,0x254,0xAF0F5304U) &&
            ResolveGameMethod(&UtilityT::boxTrace,"vehicle swept box ABI anchor")==base+0x9B6230)
        {
            NativeVehicleCollision::ready=true;
            NativeVehicleCollision::terrainReady=MatchesCode(base+0x7EA3F0,0x452,0xED51F010U);
            Record(NativeVehicleCollision::terrainReady?"VEHICLE_TERRAIN_ESCAPE_READY heightfieldType7=1 group2=1 uprightOnly=1 exactSectorActor=1 pureUpMonotone=1":"VEHICLE_TERRAIN_ESCAPE_DISABLED native terrain constructor mismatch");
            Record("VEHICLE_COLLISION_READY staticAllHits=1 ownActorFilter=1 sweptEnvelopeOverlap=1 headroomWorld=6 localRigidOBB=1 maxHits=2048 incompleteStops=1");
        }
        else Record("VEHICLE_COLLISION_DISABLED: native volume-query signature mismatch; flight disabled");
        const intptr_t ogre=reinterpret_cast<intptr_t>(GetModuleHandleW(L"OgreMain_x64.dll"));
        NativeRigidApi::sceneCoordinatesReady=ogre &&
            MatchesCode(ogre+0x2C7AF0,0x47,0x333240A0U) &&
            MatchesCode(ogre+0x2C7930,0x1B8,0xA4C32C8CU) &&
            MatchesCode(ogre+0x2C75C0,0x36F,0x513BF938U) &&
            MatchesCode(base+0x55C538,0x99,0x8FF713A9U);
        Record(NativeRigidApi::sceneCoordinatesReady?"VEHICLE_FLIGHT_SCENE_COORDINATES_READY rendererPivotCorrected=1 unchangedFrameRequired=1":"VEHICLE_FLIGHT_SCENE_COORDINATES_DISABLED native contract mismatch");
    }
