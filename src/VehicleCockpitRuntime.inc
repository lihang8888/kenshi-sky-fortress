// SPDX-License-Identifier: GPL-3.0-or-later
    unsigned int CockpitKey(OIS::KeyCode code)
    {
        switch(code)
        { case OIS::KC_W:return VehicleCockpit::W;case OIS::KC_S:return VehicleCockpit::S;
          case OIS::KC_A:return VehicleCockpit::A;case OIS::KC_D:return VehicleCockpit::D;
          case OIS::KC_LSHIFT:return VehicleCockpit::LSHIFT;case OIS::KC_RSHIFT:return VehicleCockpit::RSHIFT;
          case OIS::KC_LCONTROL:return VehicleCockpit::LCTRL;case OIS::KC_RCONTROL:return VehicleCockpit::RCTRL;default:return 0; }
    }
    bool CockpitForeground()
    {
        DWORD process=0;const HWND window=GetForegroundWindow();
        return window && GetWindowThreadProcessId(window,&process) && process==GetCurrentProcessId();
    }
    bool CockpitKeyboardReady()
    {
        if(!key || !key->keyboard) return false;
        HMODULE found=NULL,ois=GetModuleHandleW(L"OIS64.dll");
        void* method=(*reinterpret_cast<void***>(key->keyboard))[0x38/8];
        return ois && GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
            reinterpret_cast<LPCWSTR>(method),&found) && found==ois;
    }
    unsigned int CockpitHeld()
    {
        if(!g_cockpitReady || !CockpitKeyboardReady() || !CockpitForeground()) return 0;
        unsigned int held=0;
        const OIS::KeyCode codes[8]={OIS::KC_W,OIS::KC_S,OIS::KC_A,OIS::KC_D,OIS::KC_LSHIFT,OIS::KC_LCONTROL,OIS::KC_RSHIFT,OIS::KC_RCONTROL};
        for(int i=0;i<8;++i) if(key->keyboard->isKeyDown(codes[i])) held|=CockpitKey(codes[i]);
        return held;
    }
    bool CockpitAlt()
    { return CockpitKeyboardReady() && (key->keyboard->isKeyDown(OIS::KC_LMENU) || key->keyboard->isKeyDown(OIS::KC_RMENU)); }
    bool CockpitAvailable()
    {
        if(!g_cockpitReady || !g_cameraReady || !g_vehicleControl.active() || !DriverPlayable() || !CockpitForeground() ||
            !CockpitKeyboardReady() || !key->controlEnabled || key->gameMode!=InputHandler::GLOBAL ||
            g_vehicleSelection.phase()!=VehicleSelection::READY || g_loadRecoveryPending || g_sync.busy()) return false;
        MyGUI::InputManager* input=MyGUI::InputManager::getInstancePtr();
        if(!input || input->isModalAny()) return false;
        MyGUI::Widget* focus=input->getKeyFocusWidget();
        MyGUI::EditBox* edit=focus?focus->castType<MyGUI::EditBox>(false):NULL;
        return !edit || edit->getEditReadOnly();
    }
    bool CockpitCapturing()
    { return g_cockpit.mode() && CockpitAvailable() && !CockpitAlt(); }
    double g_cockpitMouseX=0,g_cockpitMouseY=0,g_cockpitWheel=0;
    bool g_cockpitTurnVerified=false;DWORD g_cockpitTurnRetry=0;
    bool g_cockpitOrbitFresh=true;
    void CockpitPointer(bool capture)
    {
        MyGUI::PointerManager* pointer=MyGUI::PointerManager::getInstancePtr();
        if(!pointer) return;
        if(capture)
        {
            if(!g_pointerHidden) { g_pointerWasVisible=pointer->isVisible();g_pointerHidden=true; }
            pointer->setVisible(false);
        }
        else if(g_pointerHidden) { pointer->setVisible(g_pointerWasVisible);g_pointerHidden=false; }
    }
    void ReleaseCockpit(bool leave)
    {
        g_cockpitDriving=false;g_cockpitAxes=VehicleCockpit::Axes();
        g_cockpitMouseX=g_cockpitMouseY=g_cockpitWheel=0;g_cockpitOrbitFresh=true;
        if(leave) g_cockpit.mode(false,CockpitHeld());else g_cockpit.disarm(CockpitHeld());
        CockpitPointer(false);
    }
    void ToggleCockpit(MyGUI::WidgetPtr)
    {
        Record("VEHICLE_COCKPIT_CLICK requestedToggle=1");g_cockpitNotice.clear();
        if(!g_cockpitReady || !g_cameraReady || !g_vehicleControl.active())
        { g_cockpitNotice=L"请先接管飞艇并等待准备完成";Record("VEHICLE_COCKPIT_REJECT reason=not_ready_or_not_controlled");return; }
        if(!g_cockpit.mode() && !CockpitKeyboardReady()) { g_cockpitNotice=L"座舱键盘接口未就绪，仍为点击模式";FreeFlightNotice(g_cockpitNotice);Record("VEHICLE_COCKPIT_REJECT reason=keyboard_module_or_device");return; }
        if(g_cockpit.mode())
        {
            const bool manual=g_cockpitDriving;ReleaseCockpit(true);
            if(manual) { g_freeFlight.brake();g_yaw.brake(); }
            FreeFlightNotice(L"已切换点击驾驶，私人甲板和人物路径继续保留。");
        }
        else
        {
            if(!StartDeckCommand(DeckDrive::MANUAL,Vector(),0,Vector(),false,true))
            { g_cockpitNotice=g_freeNotice.empty()?L"座舱准备未通过，请反馈日志":g_freeNotice;Record("VEHICLE_COCKPIT_REJECT reason=base_preflight");return; }
            g_cockpitTurnVerified=false;g_cockpitTurnRetry=0;
            MyGUI::InputManager* input=MyGUI::InputManager::getInstancePtr();if(input) input->resetKeyFocusWidget();
            // Clear old native WASD holds before claiming future events.
            const OIS::KeyCode codes[8]={OIS::KC_W,OIS::KC_S,OIS::KC_A,OIS::KC_D,OIS::KC_LSHIFT,OIS::KC_LCONTROL,OIS::KC_RSHIFT,OIS::KC_RCONTROL};
            for(int i=0;i<8;++i) key->keyUpEvent(codes[i]);
            g_cockpit.mode(true,CockpitHeld());g_cockpitDriving=false;g_cockpitOrbitFresh=true;
            if(HelmPilotingActive())
            {
                g_shipCommandMode=true;
                if(!g_vehicleControl.active() || g_vehicleControl.vehicle()!=VehicleUID(g_target.getBuilding()))
                    g_vehicleControl.enter(VehicleUID(g_target.getBuilding()),false);
                else
                    g_vehicleControl.vehicleFocus();
            }
            g_cameraRequest=2;g_cameraFollow=g_cameraAutoRear=true;g_cameraFollowOffset=Vector();
            g_drivePointInput.block();g_driveAxes=Vector();
            FreeFlightNotice(L"座舱驾驶：W/S前后，A/D转向，Shift升 Ctrl降；按住Alt操作人物和面板。");
        }
        Record(g_cockpit.mode()?"VEHICLE_COCKPIT_MODE direct=1 deckRetained=1":"VEHICLE_COCKPIT_MODE direct=0 deckRetained=1");
    }
    void UpdateCockpit()
    {
        if(!g_cockpit.mode()) { CockpitPointer(false);return; }
        const bool available=CockpitAvailable(),alt=CockpitAlt(),wasCaptured=g_cockpit.captured();
        const unsigned int held=CockpitHeld();
        VehicleCockpit::Axes axes=g_cockpit.tick(held,available,alt,ou->isPaused());
        CockpitPointer(g_cockpit.captured());
        if(wasCaptured!=g_cockpit.captured())
        {
            g_cockpitMouseX=g_cockpitMouseY=g_cockpitWheel=0;
            Record(g_cockpit.captured()?"VEHICLE_COCKPIT_CAPTURE on=1":"VEHICLE_COCKPIT_CAPTURE on=0");
        }
        if(!available)
        {
            if(g_cockpitDriving) { g_freeFlight.brake();g_yaw.brake(); }
            g_cockpitDriving=false;g_cockpitAxes=VehicleCockpit::Axes();return;
        }
        if(alt)
        {
            // Alt keeps accepted forward cruise/waypoint, but relinquishes
            // transient yaw/lift and never leaves a hidden arrow over the UI.
            g_cockpitAxes.yaw=g_cockpitAxes.lift=0;g_yaw.brake();return;
        }
        if(ou->isPaused()) { g_cockpitAxes=VehicleCockpit::Axes();return; }
        if(axes.yaw && !g_cockpitTurnVerified)
        {
            const DWORD now=GetTickCount();
            if(static_cast<LONG>(now-g_cockpitTurnRetry)>=0)
            {
                g_cockpitTurnVerified=StartDeckCommand(DeckDrive::MANUAL,Vector(),0,Vector(),true,true);
                if(!g_cockpitTurnVerified)
                {
                    g_cockpitNotice=g_freeNotice;g_cockpitTurnRetry=now+1000;
                    Record("VEHICLE_COCKPIT_YAW_UNAVAILABLE translationAndLiftRetained=1");
                }
            }
            if(!g_cockpitTurnVerified) axes.yaw=0;
        }
        if(!g_cockpitDriving && (axes.throttle || axes.yaw || axes.lift))
        {
            if(!StartDeckCommand(DeckDrive::MANUAL,Vector(),0,Vector(),false,true))
            { g_cockpit.disarm(held);return; }
            if(g_freeFlight.evading()) { g_freeFlight.brake();g_avoidanceClimb=false;g_collisionNotice.clear(); }
            g_cockpitDriving=true;g_freeFlight.reconcile(PositionOf(g_target.getBuilding()));
        }
        if(g_cockpitDriving)
        {
            g_cockpitAxes=axes;g_yaw.steer(axes.yaw);
            if(axes.lift) { CancelAltitudeFlow();g_freeFlight.cancelAltitude(); }
            // Start/stop in the same clock as ordinary voyages. Releasing all
            // keys uses smooth braking, without starting a fresh preflight.
            if(!axes.throttle && !axes.lift)
            { if(!g_freeFlight.altitudeActive()) g_freeFlight.brake();if(!axes.yaw && !FlightMotionActive()) g_cockpitDriving=false; }
            else if(!g_freeFlight.active())
            {
                const Ogre::Vector3 f=g_target.getBuilding()->getOrientation()*Ogre::Vector3::UNIT_Z;
                g_freeFlight.manualVelocity(PositionOf(g_target.getBuilding()),Vector(f.x,0,f.z)*(axes.throttle*g_driveSpeed)+Vector(0,axes.lift*DeckCruise::LIFT_SPEED,0));
            }
        }
    }
    bool (*g_cockpitKeyDownOriginal)(void*,const OIS::KeyEvent&)=NULL;
    bool (*g_cockpitKeyUpOriginal)(void*,const OIS::KeyEvent&)=NULL;
    bool CockpitKeyDownHook(void* self,const OIS::KeyEvent& event)
    {
        const unsigned int bit=CockpitKey(event.key);
        // Ownership lasts through key-up even if Alt/focus/mode changes.
        if(bit && ((g_cockpitConsumed&bit) || CockpitCapturing()))
        { g_cockpitConsumed|=bit;return true; }
        return g_cockpitKeyDownOriginal(self,event);
    }
    bool CockpitKeyUpHook(void* self,const OIS::KeyEvent& event)
    {
        const unsigned int bit=CockpitKey(event.key);
        if(bit && (g_cockpitConsumed&bit)) { g_cockpitConsumed&=~bit;return true; }
        return g_cockpitKeyUpOriginal(self,event);
    }
    bool (*g_cockpitMouseMoveOriginal)(void*,const OIS::MouseEvent&)=NULL;
    bool (*g_cockpitMouseDownOriginal)(void*,const OIS::MouseEvent&,OIS::MouseButtonID)=NULL;
    bool (*g_cockpitMouseUpOriginal)(void*,const OIS::MouseEvent&,OIS::MouseButtonID)=NULL;
    bool CockpitMouseMoveHook(void* self,const OIS::MouseEvent& event)
    {
        if(!CockpitCapturing()) return g_cockpitMouseMoveOriginal(self,event);
        g_cockpitMouseX=(std::max)(-2000.0,(std::min)(2000.0,g_cockpitMouseX+event.state.X.rel));
        g_cockpitMouseY=(std::max)(-2000.0,(std::min)(2000.0,g_cockpitMouseY+event.state.Y.rel));
        g_cockpitWheel=(std::max)(-1200.0,(std::min)(1200.0,g_cockpitWheel+event.state.Z.rel));return true;
    }
    bool CockpitMouseDownHook(void* self,const OIS::MouseEvent& event,OIS::MouseButtonID id)
    {
        if(id>=0 && id<8 && (CockpitCapturing() || (g_cockpitMouseConsumed&(1U<<id))))
        { g_cockpitMouseConsumed|=1U<<id;return true; }
        return g_cockpitMouseDownOriginal(self,event,id);
    }
    bool CockpitMouseUpHook(void* self,const OIS::MouseEvent& event,OIS::MouseButtonID id)
    {
        if(id>=0 && id<8 && (g_cockpitMouseConsumed&(1U<<id))) { g_cockpitMouseConsumed&=~(1U<<id);return true; }
        return g_cockpitMouseUpOriginal(self,event,id);
    }
