// SPDX-License-Identifier: GPL-3.0-or-later
// Remote piloting and 3-confirm safe dismantle.
    enum HelmState
    {
        HELM_IDLE = 0,
        HELM_PREPARING_DRIVE,
        HELM_RETRY_DRIVE,
        HELM_PILOTING
    };

    struct HelmSession
    {
        HelmState state;
        hand vehicle;
        std::string vehicleUID;
        bool recovering;
        float prepareTimer;
        HelmSession() : state(HELM_IDLE), recovering(false), prepareTimer(0.0f) {}
        void clear()
        {
            state = HELM_IDLE;recovering=false;
            vehicle = hand();
            vehicleUID.clear();
            prepareTimer = 0.0f;
        }
    };
    HelmSession g_helm;

    Building* ResolveHelmVehicle()
    {
        Building* direct = g_helm.vehicle.getBuilding();
        if(OwnVehicle(direct)) return direct;
        return ListedVehicle(g_helm.vehicleUID);
    }

    // 3-step dismantle UI widgets
    MyGUI::Window* g_dismantleWindow = NULL;
    MyGUI::TextBox* g_dismantleText = NULL;
    MyGUI::Button* g_dismantleConfirmBtn = NULL;
    MyGUI::Button* g_dismantleCancelBtn = NULL;
    hand g_dismantleTarget;
    int g_dismantleStep = 0;

    bool HelmPilotingActive()
    { return g_helm.state == HELM_PILOTING; }

    void StartHelmDrive(Building* b);
    bool RemoteFor(const std::string& uid)
    { return g_helm.vehicleUID==uid && g_helm.state!=HELM_IDLE; }
    bool HelmRecovering()
    { return (g_loadRecoveryPending && (g_loadSnapshot.hasPilot || g_loadSnapshot.remote)) || g_helm.recovering; }

    // No route, held keys, velocity or climb command belongs in the snapshot.
    void RememberDrive(Building* b)
    {
        if(!OwnVehicle(b) || HelmRecovering()) return;
        const std::string uid=VehicleUID(b);
        if(uid!=g_driveMemoryUID) { g_driveMemoryUID=uid;g_driveMemory=DeckSave::DriveSettings(); }
        g_driveMemory.speed=g_driveSpeed;
        g_driveMemory.follow=g_terrainFollowEnabled;
        g_driveMemory.target=g_terrainFollowTargetSet;
        g_driveMemory.agl=VehicleTerrainFollow::ClampCruiseAGL(g_terrainFollowTargetAGL);
        if(HelmPilotingActive() && uid==g_helm.vehicleUID)
        {
            g_driveMemory.cockpit=false;
            g_driveMemory.ship=g_shipCommandMode;
            g_driveMemory.camera=g_cameraFollow?(g_cameraAutoRear?2:1):0;
        }
    }
    void ApplyDrive(const std::string& uid,const DeckSave::DriveSettings& d)
    {
        if(!d.valid()) return;
        g_driveMemoryUID=uid;g_driveMemory=d;
        ResetTerrainFollowRuntime(true);
        g_driveSpeed=d.speed;g_freeFlight.setSpeed(d.speed);
        g_terrainFollowEnabled=d.follow;g_terrainFollowTargetSet=d.target;g_terrainFollowTargetAGL=d.agl;
        if(g_driveSpeedField) g_driveSpeedField->setOnlyText(MyGUI::UString(FormatStep(d.speed)));
        if(g_altitudeField && d.target) g_altitudeField->setOnlyText(MyGUI::UString(FormatStep(d.agl)));
        if(!uid.empty())
        {
            std::ostringstream ev;ev<<"VEHICLE_DRIVE_RESTORED uid="<<uid<<" speed="<<d.speed<<" target="<<d.target
                <<" agl="<<d.agl<<" terrain="<<d.follow<<" camera="<<d.camera<<" ship="<<d.ship<<" cockpit="<<d.cockpit;
            Record(ev.str());
        }
    }
    void PauseHelmForSave()
    {
        if(g_helm.state == HELM_PILOTING && ResolveHelmVehicle())
        {
            g_helm.recovering=true;
            g_helm.state = HELM_PREPARING_DRIVE;
            g_helm.prepareTimer = 0.0f;
            Record("VEHICLE_HELM_RESERVED uid="+g_helm.vehicleUID);
        }
    }

    void RestoreHelmAfterLoad(Building* b)
    {
        if(!OwnVehicle(b)) return;
        g_helm.clear();
        g_helm.recovering=true;
        g_helm.state = HELM_PREPARING_DRIVE;
        g_helm.vehicle = b->getHandle();
        g_helm.vehicleUID = VehicleUID(b);
        g_helm.prepareTimer = 0.0f;
        RequestVehicle(b);
        Record("DECK_LOAD_HELM_RESTORED remote=1 vehicle="+g_helm.vehicleUID);
    }


    bool ShipCommandActive()
    {
        return HelmPilotingActive() && g_shipCommandMode;
    }

    void ClearHelmSession()
    {
        g_helm.clear();
        g_shipCommandMode = false;
        g_pendingTakeoffAfterPrep = false;
        g_manualSteerDir = 0;
        g_manualHoldActive = false;
        g_manualHoldKind = 0;
        g_manualHoldStartMs = 0;
        if(g_dismantleWindow) g_dismantleWindow->setVisible(false);
        g_dismantleTarget = hand();
        g_dismantleStep = 0;
    }

    void LeaveHelmSeat(const char* reason)
    {
        if(g_helm.state == HELM_IDLE) return;
        if(HelmPilotingActive()) RememberDrive(ResolveHelmVehicle());
        const std::string prevUID = g_helm.vehicleUID;
        g_helm.clear();
        g_shipCommandMode = false;
        g_drivePointInput.block();
        g_cameraAnchor = g_cameraFollow = g_cameraAutoRear = false;
        g_cameraRequest = 0;
        g_driveAxes = Vector();
        g_manualHelmGear = 0;
        g_manualSteerDir = 0;
        g_manualHoldActive = false;
        g_manualHoldKind = 0;
        g_manualHoldStartMs = 0;
        g_pendingTakeoffAfterPrep = false;
        g_avoidanceClimb = false;
        g_freeFlight.brake();
        g_yaw.brake();
        if(g_vehicleControl.active())
            g_vehicleControl.nativeSelection(VehicleInteraction::PEOPLE);
        FreeFlightNotice(L"已退出飞艇操控");
        Record(std::string("VEHICLE_HELM_LEAVE vehicle=") + prevUID + " reason=" + (reason ? reason : "manual"));
        RefreshDriver();
    }

    void LeaveHelmButton(MyGUI::WidgetPtr)
    {
        LeaveHelmSeat("user clicked leave helm");
    }

    void ToggleShipCommandMode(MyGUI::WidgetPtr)
    {
        if(HelmRecovering()) return;
        if(HelmPilotingActive())
        {
            g_shipCommandMode = !g_shipCommandMode;
            if(g_shipCommandMode)
            {
                if(!g_vehicleControl.active() || g_vehicleControl.vehicle() != g_helm.vehicleUID)
                    g_vehicleControl.enter(g_helm.vehicleUID, false);
                else
                    g_vehicleControl.vehicleFocus();
                FreeFlightNotice(L"已切入【航行模式】：右键设定飞艇航点（左键仍可点选查看队员；"+g_hotkeyToggle.label+L" 切回队伍）");
            }
            else
            {
                if(g_vehicleControl.active())
                    g_vehicleControl.nativeSelection(VehicleInteraction::PEOPLE);
                FreeFlightNotice(L"已切回【队伍模式】：右键恢复人物原生指令（"+g_hotkeyToggle.label+L" 或顶部按钮切回航行）");
            }
            Record(g_shipCommandMode ? "VEHICLE_COMMAND_MODE shipCommand=1" : "VEHICLE_COMMAND_MODE shipCommand=0");
            RefreshDriver();
            return;
        }
        Building* b = g_target.getBuilding();
        if(!OwnVehicle(b) && !g_vehicles.empty()) b = ListedVehicle(g_vehicles.begin()->first);
        if(!OwnVehicle(b))
        {
            FreeFlightNotice(L"未发现己方浮空飞艇");
            return;
        }
        StartHelmDrive(b);
    }

    void ToggleHelmSeatButton(MyGUI::WidgetPtr)
    {
        if(HelmPilotingActive()) { LeaveHelmSeat("user unlocked helm from advanced drawer"); return; }
        ToggleShipCommandMode(NULL);
    }

    bool ConnectHelm(Building* b)
    {
        if(!OwnVehicle(b) || !DeckCharacterActive() || g_target.getBuilding()!=b) return false;
        const bool restoring=g_helm.recovering;
        g_helm.recovering=false;g_helm.state=HELM_PILOTING;
        g_helm.vehicle = b->getHandle();
        g_helm.vehicleUID = VehicleUID(b);
        const bool remembered=g_driveMemoryUID==g_helm.vehicleUID;
        g_shipCommandMode = (!restoring || !remembered || g_driveMemory.ship) && !CurrentMooring(b) && !MooringRestorePending(b) && !StationLocked();
        g_drivePointInput.clear();
        if(!g_vehicleControl.active() || g_vehicleControl.vehicle() != g_helm.vehicleUID)
            g_vehicleControl.enter(g_helm.vehicleUID, false);
        else
            g_vehicleControl.vehicleFocus();
        if(!g_shipCommandMode) g_vehicleControl.nativeSelection(VehicleInteraction::PEOPLE);
        if(remembered)
        {
            g_cameraFollow=g_driveMemory.camera!=0;g_cameraAutoRear=g_driveMemory.camera==2;
            if(g_cameraFollow) g_cameraRequest=g_driveMemory.camera;
        }
        FreeFlightNotice(L"飞艇已接入 · "+g_hotkeyToggle.label+L" 切换指令 · "+g_hotkeyFocus.label+L" 回到飞艇");
        Record("VEHICLE_REMOTE_READY vehicle="+g_helm.vehicleUID);
        RefreshDriver();
        return true;
    }

    void StartHelmDrive(Building* b)
    {
        if(!OwnVehicle(b) || !DriverPlayable() || g_loadRecoveryPending) return;
        if((StationLocked() && VehicleUID(b)!=g_stationUID) || (GangwayOpen() && b!=g_target.getBuilding())) return;
        g_helm.clear();
        if(g_vehicleSelection.phase()==VehicleSelection::READY && ConnectHelm(b)) return;
        g_helm.state=HELM_PREPARING_DRIVE;
        g_helm.vehicle=b->getHandle();g_helm.vehicleUID=VehicleUID(b);
        RequestVehicle(b);
        FreeFlightNotice(L"正在接入飞艇，等待甲板导航");
    }

    void UpdateHelm(float elapsed)
    {
        if(!WorldLive()) { ClearHelmSession(); return; }
        if(ou->isLoadingFromASaveGame()) return;
        {
            static bool wasForeground=false,togglePrevHeld=false,focusPrevHeld=false;
            if(!IsGameForeground())
            {
                if(g_hotkeyToggle.vkCode) GetAsyncKeyState(static_cast<int>(g_hotkeyToggle.vkCode));
                if(g_hotkeyFocus.vkCode && g_hotkeyFocus.vkCode!=g_hotkeyToggle.vkCode)
                    GetAsyncKeyState(static_cast<int>(g_hotkeyFocus.vkCode));
                wasForeground=false;togglePrevHeld=false;focusPrevHeld=false;
            }
            else
            {
                const SHORT toggleState=g_hotkeyToggle.vkCode?GetAsyncKeyState(static_cast<int>(g_hotkeyToggle.vkCode)):0;
                const SHORT focusState=(g_hotkeyFocus.vkCode==g_hotkeyToggle.vkCode)?toggleState:
                    (g_hotkeyFocus.vkCode?GetAsyncKeyState(static_cast<int>(g_hotkeyFocus.vkCode)):0);
                const bool toggleHeld=(toggleState & 0x8000)!=0;
                const bool focusHeld=(focusState & 0x8000)!=0;
                const bool toggleTapped=wasForeground && ((toggleState & 0x0001)!=0);
                const bool focusTapped=wasForeground && ((focusState & 0x0001)!=0);
                bool focusTrigger=false,toggleTrigger=false;
                if(!InBuildPreviewMode())
                {
                    MyGUI::InputManager* input=MyGUI::InputManager::getInstancePtr();
                    MyGUI::Widget* focus=input?input->getKeyFocusWidget():NULL;
                    MyGUI::EditBox* edit=focus?focus->castType<MyGUI::EditBox>(false):NULL;
                    const bool typing=edit && !edit->getEditReadOnly() && edit->getInheritedVisible();
                    if(input && !input->isModalAny() && !typing)
                    {
                        const bool ctrlDown=(GetAsyncKeyState(VK_CONTROL) & 0x8000)!=0;
                        const bool shiftDown=(GetAsyncKeyState(VK_SHIFT) & 0x8000)!=0;
                        const bool altDown=(GetAsyncKeyState(VK_MENU) & 0x8000)!=0;
                        focusTrigger=VehicleHotkeys::ShouldTrigger(g_hotkeyFocus,focusHeld,focusTapped,focusPrevHeld,ctrlDown,shiftDown,altDown);
                        toggleTrigger=VehicleHotkeys::ShouldTrigger(g_hotkeyToggle,toggleHeld,toggleTapped,togglePrevHeld,ctrlDown,shiftDown,altDown);
                    }
                }
                togglePrevHeld=toggleHeld;
                focusPrevHeld=focusHeld;
                wasForeground=true;
                if(focusTrigger && DriverPlayable() && !g_loadRecoveryPending)
                {
                    Record("VEHICLE_HOTKEY_TRIGGER kind=focus");
                    Building* ship=g_target.getBuilding();
                    if(!OwnVehicle(ship) && !g_vehicles.empty()) ship=ListedVehicle(g_vehicles.begin()->first);
                    if(OwnVehicle(ship))
                    {
                        NotifyFreeCameraShipFocus(ship);
                        ou->player->stopTrackCharacter();
                        ou->player->focusCamera(ship->pos);
                        if(ship==g_target.getBuilding()) ReturnVehicleCenter(NULL);
                    }
                    else FreeFlightNotice(L"当前没有已载入的飞艇");
                }
                if(toggleTrigger && !g_loadRecoveryPending)
                {
                    Record("VEHICLE_HOTKEY_TRIGGER kind=toggle");
                    ToggleShipCommandMode(NULL);
                }
            }
        }
        const float dt = (elapsed > 0.0f && elapsed < 0.5f) ? elapsed : 0.016f;
        if(g_helm.state == HELM_RETRY_DRIVE)
        {
            if(!ResolveHelmVehicle() || !g_vehicleSelection.wanted() ||
                g_vehicleSelection.selected()!=g_helm.vehicleUID) { g_helm.clear();return; }
            if(g_vehicleSelection.phase()==VehicleSelection::FAILED) return;
            g_helm.state=HELM_PREPARING_DRIVE;
            g_helm.prepareTimer=0;
        }
        if(g_helm.state == HELM_PREPARING_DRIVE)
        {
            if(!ou->isPaused() && !g_loadRecoveryPending && !g_sync.busy() && !g_independent.busy() &&
                !g_observingPassengers && !ou->player->isBuildMode()) g_helm.prepareTimer += dt;
            Building* b = ResolveHelmVehicle();
            if(g_helm.recovering && !b && g_helm.prepareTimer<20.0f) return;
            if(b && g_vehicleSelection.phase()==VehicleSelection::FAILED &&
                g_vehicleSelection.selected()==g_helm.vehicleUID)
            {
                g_helm.state=HELM_RETRY_DRIVE;
                g_helm.recovering=false;
                Record("VEHICLE_HELM_RETRY remote retained after deck preflight failure");
                FreeFlightNotice(L"甲板导航准备失败，请点击【接管飞艇】或按 "+g_hotkeyToggle.label+L" 重试");
                RefreshDriver();
                return;
            }
            if(!b || g_vehicleSelection.phase() == VehicleSelection::FAILED || g_helm.prepareTimer > 20.0f)
            {
                FreeFlightNotice(L"平台导航准备未能完成，请重试");
                g_helm.clear();
                RefreshDriver();
                return;
            }
            if(g_target.getBuilding() == b && DeckCharacterActive() && g_vehicleSelection.phase() == VehicleSelection::READY &&
                !g_sync.busy() && !g_loadRecoveryPending)
            {
                if(!ConnectHelm(b)) g_helm.clear();
            }
            return;
        }
        if(g_helm.state == HELM_PILOTING)
        {
            Building* b=ResolveHelmVehicle();
            if(b && b==g_target.getBuilding() && !DeckCharacterActive() &&
               (g_vehicleSelection.phase()==VehicleSelection::WAITING || g_vehicleSelection.phase()==VehicleSelection::GENERATING ||
               g_independent.busy())) return;
            if(!b || g_target.getBuilding()!=b || !DeckCharacterActive())
            { LeaveHelmSeat("platform unavailable");return; }
            const bool shipCmd = ShipCommandActive();
            if(!g_vehicleControl.active() || g_vehicleControl.vehicle() != g_helm.vehicleUID)
                g_vehicleControl.enter(g_helm.vehicleUID, false);
            if(shipCmd)
            {
                if(g_vehicleControl.focus() != VehicleInteraction::VEHICLE)
                    g_vehicleControl.vehicleFocus();
            }
            else
            {
                if(g_vehicleControl.focus() == VehicleInteraction::VEHICLE)
                    g_vehicleControl.nativeSelection(VehicleInteraction::PEOPLE);
            }
        }
    }

    // ---- Safe 3-step Dismantle UI ----
    void CancelSafeDismantle(MyGUI::WidgetPtr)
    {
        if(g_dismantleWindow) g_dismantleWindow->setVisible(false);
        g_dismantleTarget = hand();
        g_dismantleStep = 0;
    }

    void UpdateDismantlePrompt()
    {
        if(!g_dismantleWindow || !g_dismantleText || !g_dismantleConfirmBtn) return;
        std::wostringstream msg;
        std::wstring btn;
        if(g_dismantleStep == 1)
        {
            msg << L"【安全拆解确认 1 / 3】\n确认要彻底拆解整座浮空基地吗？\n基地将被拆除，此操作不可撤销。";
            btn = L"确认拆解 (1/3)";
        }
        else if(g_dismantleStep == 2)
        {
            msg << L"【安全拆解确认 2 / 3】\n请再次确认：确认甲板上重要物资与人员已清理，继续拆解？";
            btn = L"继续确认 (2/3)";
        }
        else
        {
            msg << L"【最终确认 3 / 3】\n最后一步！点击下方按钮将立即开始拆解该浮空基地！";
            btn = L"立即拆解 (3/3)";
        }
        SetText(g_dismantleText, msg.str());
        SetText(g_dismantleConfirmBtn, btn);
    }

    void BeginSafeDismantle(Building* b)
    {
        if(!OwnVehicle(b))
        {
            FreeFlightNotice(L"当前无法安全拆解该平台");
            return;
        }
        if((g_target.getBuilding() == b) && (FlightMotionActive() || g_altPhase != ALT_IDLE))
        {
            FreeFlightNotice(L"请先刹停并保持悬停，再进行安全拆解");
            return;
        }
        if(g_target.getBuilding() == b && NativeDeckCharacter::registry.count() > 0)
        {
            FreeFlightNotice(L"甲板上仍有乘员！请先放下舷梯让队员离船后再拆解");
            return;
        }
        if(g_dismantleWindow)
        {
            g_dismantleTarget = b->getHandle();
            g_dismantleStep = 1;
            UpdateDismantlePrompt();
            g_dismantleWindow->setVisible(true);
            MyGUI::LayerManager::getInstance().upLayerItem(g_dismantleWindow);
            Record("VEHICLE_SAFE_DISMANTLE_OPEN uid=" + VehicleUID(b));
        }
    }

    void SafeDismantleDashboardBtn(MyGUI::WidgetPtr)
    {
        Building* b = g_target.getBuilding();
        BeginSafeDismantle(b);
    }

    void AdvanceSafeDismantle(MyGUI::WidgetPtr)
    {
        Building* b = g_dismantleTarget.getBuilding();
        if(!OwnVehicle(b)) { CancelSafeDismantle(NULL); return; }
        if(g_target.getBuilding() == b && (FlightMotionActive() || g_altPhase != ALT_IDLE || NativeDeckCharacter::registry.count() > 0))
        {
            FreeFlightNotice(L"安全拆解中止：请确保平台停稳且甲板上已无乘员");
            CancelSafeDismantle(NULL);
            return;
        }
        if(g_dismantleStep < 3)
        {
            ++g_dismantleStep;
            UpdateDismantlePrompt();
            return;
        }
        const std::string uid = VehicleUID(b);
        CancelSafeDismantle(NULL);
        if(g_helm.state != HELM_IDLE) LeaveHelmSeat("safe dismantle executed");
        if(g_target.getBuilding() == b)
        {
            g_vehicleControl.leave();
            StopDeckCharacter("safe dismantle cleanup");
            g_independent.cancel();
            ClearTarget();
        }
        g_vehicleSelection.clear();
        g_vehicles.erase(uid);
        g_allowSafeVehicleDismantle = true;
        try { b->dismantleButton(NULL); }
        catch(...) {}
        g_allowSafeVehicleDismantle = false;
        FreeFlightNotice(L"已通过三次确认，开始拆解浮空基地");
        Record("VEHICLE_SAFE_DISMANTLE_EXECUTED uid=" + uid);
    }

    void CreateHelmUI(MyGUI::Gui* gui, const MyGUI::IntSize& view)
    {
        if(!gui) return;
        const MyGUI::Colour bg(0.06f, 0.08f, 0.10f), white(0.96f, 0.98f, 1.0f);
        const int dw = 420, dh = 190;
        g_dismantleWindow = gui->createWidget<MyGUI::Window>("Kenshi_WindowCX", (view.width - dw) / 2, (view.height - dh) / 2, dw, dh,
            MyGUI::Align::Default, "Window", "FloatingBaseSafeDismantle");
        g_dismantleWindow->setCaption(MyGUI::UString(L"浮空基地 · 安全拆解确认"));
        g_dismantleWindow->setMinSize(dw, dh);
        g_dismantleWindow->setMaxSize(dw, dh);
        MyGUI::Widget* dc = g_dismantleWindow->getClientWidget();
        MyGUI::Widget* dpanel = dc->createWidgetReal<MyGUI::Widget>("WhiteSkin", 0, 0, 1, 1, MyGUI::Align::Stretch);
        dpanel->setColour(bg);
        dpanel->setNeedMouseFocus(false);
        g_dismantleText = dc->createWidgetReal<MyGUI::TextBox>("Kenshi_TextboxStandardText", 0.05f, 0.10f, 0.90f, 0.48f, MyGUI::Align::Default);
        g_dismantleText->setTextAlign(MyGUI::Align::Left | MyGUI::Align::Top);
        g_dismantleText->setTextColour(white);
        g_dismantleText->setFontHeight(16);
        g_dismantleConfirmBtn = dc->createWidgetReal<MyGUI::Button>("PanelEmpty", 0.06f, 0.66f, 0.44f, 0.24f, MyGUI::Align::Default);
        g_dismantleCancelBtn = dc->createWidgetReal<MyGUI::Button>("PanelEmpty", 0.54f, 0.66f, 0.40f, 0.24f, MyGUI::Align::Default);
        StyleDashboardButton(g_dismantleConfirmBtn);
        StyleDashboardButton(g_dismantleCancelBtn);
        SetText(g_dismantleConfirmBtn, L"确认拆解 (1/3)");
        SetText(g_dismantleCancelBtn, L"取消");
        g_dismantleConfirmBtn->eventMouseButtonClick += MyGUI::newDelegate(AdvanceSafeDismantle);
        g_dismantleCancelBtn->eventMouseButtonClick += MyGUI::newDelegate(CancelSafeDismantle);
        g_dismantleWindow->setVisible(false);
    }
