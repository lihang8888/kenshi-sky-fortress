// Generated after native input/camera call-site audit; Steam1.0.65 only.
    void InstallVehicleInteraction()
    {
        const intptr_t base=reinterpret_cast<intptr_t>(GetModuleHandleW(NULL));
        if(!MatchesCode(base+0x800A80,0xE1,0xB1A55C8AU)) { Record("VEHICLE_INPUT_DISABLED signature: PlayerUpdate");return; }
        if(!MatchesCode(base+0x7F7380,0x100,0x521DDC4CU)) { Record("VEHICLE_INPUT_DISABLED signature: ObjectSelected");return; }
        if(!MatchesCode(base+0x9B08C0,0x7E,0xA1B5E1C9U)) { Record("VEHICLE_INPUT_DISABLED signature: MouseRay");return; }
        if(!MatchesCode(base+0x9B6490,0xD0,0x590BBD28U)) { Record("VEHICLE_INPUT_DISABLED signature: RayTrace");return; }
        if(!MatchesCode(base+0x6B1540,0x100,0x0707EDCBU)) { Record("VEHICLE_INPUT_DISABLED signature: CameraUpdate");return; }
        if(!MatchesCode(base+0x6AF0C0,0x76,0xCA50BD5DU)) { Record("VEHICLE_INPUT_DISABLED signature: CameraOrient");return; }
        if(!MatchesCode(base+0x7F1BE0,0x50,0xD6A55FDAU)) { Record("VEHICLE_INPUT_DISABLED signature: StopTrack");return; }
        // Verify the exact native input storage operands used by Player::update.
        // The loaded library pointer/layout must agree before any masking occurs.
        if(!key || reinterpret_cast<intptr_t>(&key->mRight)!=base+0x2132414 ||
            reinterpret_cast<intptr_t>(&key->mRDown)!=base+0x2132418)
        { Record("VEHICLE_INPUT_DISABLED: native input storage/layout mismatch");return; }
        const intptr_t update=ResolveGameMethod(&PlayerInterface::update,"vehicle independent world input");
        const intptr_t selection=ResolveGameMethod(&PlayerInterface::objectSelected,"vehicle ordinary selection focus");
        const intptr_t camera=ResolveGameMethod(&CameraClass::update,"vehicle camera return boundary");
        if(update!=base+0x800A80 || selection!=base+0x7F7380 || camera!=base+0x6B1540)
        { Record("VEHICLE_INPUT_DISABLED: library version map mismatch");return; }
        if(KenshiLib::SUCCESS!=KenshiLib::AddHook(update,PlayerUpdateHook,&g_playerUpdateOriginal) ||
           KenshiLib::SUCCESS!=KenshiLib::AddHook(selection,ObjectSelectedHook,&g_objectSelectedOriginal))
        { Record("VEHICLE_INPUT_DISABLED: native hook installation incomplete");return; }
        g_interactionReady=true;
        // These native functions establish the rendering-origin subtraction
        // and negative camera-node Z conventions used by marker/reset logic.
        if(!MatchesCode(base+0x9B12C0,0x129,0x4FDCCB33U) || !MatchesCode(base+0x6AEEA0,0x47,0x6CB04D34U))
        { Record("VEHICLE_CAMERA_DISABLED: projection/zoom convention mismatch");return; }
        if(KenshiLib::SUCCESS==KenshiLib::AddHook(camera,VehicleCameraHook,&g_cameraUpdateOriginal)) g_cameraReady=true;
        const bool sigFreeCam=MatchesCode(base+0x6AF4A0,0x40,0x87C997D6U) && MatchesCode(base+0x6AF2E0,0x40,0x136F5655U);
        bool hToGround=false,hZoom=false;
        if(sigFreeCam)
        {
            hToGround=KenshiLib::SUCCESS==KenshiLib::AddHook(base+0x6AF4A0,VehicleCameraToGroundHook,&g_cameraToGroundOriginal);
            hZoom=KenshiLib::SUCCESS==KenshiLib::AddHook(base+0x6AF2E0,VehicleCameraZoomHook,&g_cameraZoomOriginal);
        }
        g_freeCameraHooksReady=sigFreeCam && hToGround && hZoom;
        Record(g_freeCameraHooksReady?"VEHICLE_FREE_CAMERA_READY toGround=1 zoom=1 cushion=1":"VEHICLE_FREE_CAMERA_DISABLED signature or hook failed");
        Record("VEHICLE_INPUT_READY: exclusive physical right gesture before native orders; ordinary selection independent; camera return/marker optional");
    }
