// SPDX-License-Identifier: GPL-3.0-or-later
    void ToggleFleetWindow(MyGUI::WidgetPtr)
    { g_fleetVisible=!g_fleetVisible;if(g_fleetWindow) g_fleetWindow->setVisible(g_fleetVisible && InGame());RefreshVehicleList(); }
    void DashboardCenter(MyGUI::WidgetPtr)
    { if(g_cameraFollow && g_cameraAutoRear) ReturnVehicleRear(NULL);else ReturnVehicleCenter(NULL); }
    void DashboardBrake(MyGUI::WidgetPtr)
    {
        g_pendingTakeoffAfterPrep=false;
        g_manualSteerDir=0;g_manualHoldActive=false;g_manualHoldKind=0;g_manualHoldStartMs=0;
        CancelAltitudeFlow();StopFreeFlight(NULL);g_altNotice=L"正在刹车，随后保持悬停";RefreshDriver();
    }
    void ApplyManualSteerYaw()
    {
        const bool reversingNow=(g_manualHelmGear<0 && g_freeFlight.continuous());
        const int yawDir=VehicleHudPolicy::ManualYawInput(g_manualSteerDir,reversingNow);
        if(yawDir==0) { g_yaw.brake(); return; }
        g_yaw.steer(yawDir);
    }
    void ReleaseManualHold(bool fromWidgetRelease)
    {
        if(!g_manualHoldActive) return;
        const int kind=g_manualHoldKind;
        const DWORD heldMs=GetTickCount()-g_manualHoldStartMs;
        g_manualHoldActive=false;
        g_manualHoldKind=0;
        if(kind==3 || kind==4)
        {
            g_manualSteerDir=0;
            g_yaw.brake();
            FreeFlightNotice(L"已停止转向微调");
            if(fromWidgetRelease) RefreshDriver();
            return;
        }
        if((kind==1 || kind==2) && heldMs>=320UL)
        {
            g_manualHelmGear=0;
            g_driveAxes=Vector();
            g_freeFlight.brake();
            ApplyManualSteerYaw();
            FreeFlightNotice(L"微调推进已松开，正在平滑减速");
            Record("VEHICLE_MANUAL_HELM gear=0 action=release_brake");
            if(fromWidgetRelease) RefreshDriver();
        }
    }
    void DashboardManualTurnPress(int steerDir)
    {
        Building* b=g_target.getBuilding();
        if(!OwnVehicle(b)) { FreeFlightNotice(L"当前没有可操控的飞艇");return; }
        if(GroundLocked() || StationLocked()) { FreeFlightNotice(L"停驻或发电锁定中，请先升空");return; }
        if(g_altPhase!=ALT_IDLE) { FreeFlightNotice(L"起降或调高执行中，请稍候");return; }
        if(g_freeFlight.mode()==DeckDrive::DESTINATION)
        {
            g_freeFlight.brake();
            g_manualHelmGear=0;
            g_driveAxes=Vector();
        }
        if(!StartDeckCommand(DeckDrive::MANUAL,Vector(),0,Vector(),true)) { RefreshDriver();return; }
        g_manualSteerDir=steerDir;
        ApplyManualSteerYaw();
        g_drivePointInput.block();
        g_manualHoldActive=true;
        g_manualHoldKind=(steerDir<0)?3:4;
        g_manualHoldStartMs=GetTickCount();
        const bool revNow=(g_manualHelmGear<0 && g_freeFlight.continuous());
        std::ostringstream ev;
        ev<<"VEHICLE_MANUAL_TURN steer="<<(steerDir<0?"left":"right")<<" yaw="<<g_yaw.input()<<" reverse="<<(revNow?1:0);
        Record(ev.str());
        if(revNow)
            FreeFlightNotice(steerDir<0?L"倒挡左转（汽车倒车方向：船尾向左偏，松开停止）":L"倒挡右转（汽车倒车方向：船尾向右偏，松开停止）");
        else
            FreeFlightNotice(steerDir<0?L"向左微调中（松开停止，可与前进/倒挡组合）":L"向右微调中（松开停止，可与前进/倒挡组合）");
        RefreshDriver();
    }
    void DashboardManualGearPress(int gear)
    {
        Building* b=g_target.getBuilding();
        if(!OwnVehicle(b)) { FreeFlightNotice(L"当前没有可操控的飞艇");return; }
        if(GroundLocked() || StationLocked()) { FreeFlightNotice(L"停驻或发电锁定中，请先升空");return; }
        if(g_altPhase!=ALT_IDLE) { FreeFlightNotice(L"起降或调高执行中，请稍候");return; }
        if(g_manualHelmGear==gear && g_freeFlight.continuous())
        {
            g_manualHelmGear=0;
            g_driveAxes=Vector();
            g_freeFlight.brake();
            g_manualHoldActive=false;
            g_manualHoldKind=0;
            ApplyManualSteerYaw();
            FreeFlightNotice(L"手动推进已切回空挡，正在平滑减速");
            Record("VEHICLE_MANUAL_HELM gear=0 action=neutral");
            RefreshDriver();
            return;
        }
        Vector bow;
        if(!LiveShipBow(b,bow)) { FreeFlightNotice(L"飞艇朝向未就绪");return; }
        const Vector axis=(gear<0)?(bow*(-1.0)):bow;
        g_drivePointInput.block();
        if(!StartDeckCommand(DeckDrive::MANUAL,axis,0,Vector())) { RefreshDriver();return; }
        g_manualHelmGear=gear;
        const double spd=ManualHelmSpeed(gear);
        g_freeFlight.manualVelocity(PositionOf(b),axis*spd);
        ApplyManualSteerYaw();
        g_manualHoldActive=true;
        g_manualHoldKind=(gear>0)?1:2;
        g_manualHoldStartMs=GetTickCount();
        std::ostringstream ev;ev<<"VEHICLE_MANUAL_HELM gear="<<gear<<" speed="<<spd;Record(ev.str());
        FreeFlightNotice(gear<0?L"手动倒挡中（长按松停 / 短按锁定，配左右实现汽车倒车转向）":L"手动前进中（长按松停 / 短按锁定，再按或点停取消）");
        RefreshDriver();
    }
    void DashboardManualTurnLeftPress(MyGUI::Widget*,int,int,MyGUI::MouseButton id)
    { if(id==MyGUI::MouseButton::Left) DashboardManualTurnPress(-1); }
    void DashboardManualTurnRightPress(MyGUI::Widget*,int,int,MyGUI::MouseButton id)
    { if(id==MyGUI::MouseButton::Left) DashboardManualTurnPress(1); }
    void DashboardManualForwardPress(MyGUI::Widget*,int,int,MyGUI::MouseButton id)
    { if(id==MyGUI::MouseButton::Left) DashboardManualGearPress(1); }
    void DashboardManualReversePress(MyGUI::Widget*,int,int,MyGUI::MouseButton id)
    { if(id==MyGUI::MouseButton::Left) DashboardManualGearPress(-1); }
    void DashboardManualHoldRelease(MyGUI::Widget*,int,int,MyGUI::MouseButton id)
    { if(id==MyGUI::MouseButton::Left) ReleaseManualHold(true); }
    void DashboardVerticalEscape(MyGUI::WidgetPtr)
    {
        Building* b=g_target.getBuilding();
        if(!OwnVehicle(b)) { FreeFlightNotice(L"当前没有可操控的飞艇");return; }
        if(GangwayOpen()) { FreeFlightNotice(L"请先收回舷梯，再拔高脱困");return; }
        if(StationLocked()) { FreeFlightNotice(L"请先退出停驻发电");return; }
        if(GroundLocked()) { FreeFlightNotice(L"平台已系泊，请先点击【升空】");return; }
        if(!g_vehicleControl.active() || !DeckCharacterActive() || !DriverPlayable() || !g_groundReady)
        { FreeFlightNotice(L"请先接管飞艇，等待甲板与地形就绪");return; }
        double peakTerrain=0.0;
        const bool hasPeak=SurroundingPeakTerrain(b,peakTerrain);
        const double hullBottomOffset=(TemplateID(b)=="100005-FloatingBaseMovementLab.mod")?VehicleAltitude::SKY_BELLY_OFFSET:0.0;
        const double rise=VehicleAvoidance::ComputeVerticalEscapeRise(b->pos.y,hasPeak?peakTerrain:(b->pos.y+hullBottomOffset),hullBottomOffset,160.0,120.0,480.0);
        const double targetRootY=b->pos.y+rise;
        CancelAltitudeFlow();
        g_drivePointInput.block();
        g_manualHelmGear=0;
        g_driveAxes=Vector();
        g_yaw.stop();
        g_freeFlight.stop();
        if(!StartDeckCommand(DeckDrive::MANUAL,Vector(),0,Vector(),false,true)) { RefreshDriver();return; }
        if(!g_freeFlight.setAltitude(PositionOf(b),targetRootY,DeckCruise::FAST_ALTITUDE_SPEED,true,false,true))
        { FreeFlightNotice(L"当前无法执行垂直拔高");RefreshDriver();return; }
        g_canyonClimbHoldTimer=25.0f;
        g_canyonEscapeReverseUntil=GetTickCount()+15000UL;
        g_avoidanceClimb=true;
        g_avoidanceTarget=targetRootY;
        g_collisionNotice.clear();
        std::ostringstream ev;ev<<"VEHICLE_VERTICAL_ESCAPE currentY="<<b->pos.y<<" peakTerrain="<<(hasPeak?peakTerrain:0.0)<<" targetY="<<targetRootY<<" rise="<<rise;Record(ev.str());
        std::wostringstream msg;msg<<L"正在原地垂直拔高脱困（+"<<std::fixed<<std::setprecision(0)<<VehicleAltitude::ToMeters(rise)<<L"m），随后悬停";
        FreeFlightNotice(msg.str());
        RefreshDriver();
    }
    void DashboardWindowButton(MyGUI::Window* window,const std::string& name)
    { if(name=="close" && window==g_fleetWindow) ToggleFleetWindow(NULL); }
    void ToggleTerrainFollow(MyGUI::WidgetPtr)
    {
        g_terrainFollowEnabled=!g_terrainFollowEnabled;
        if(!g_terrainFollowEnabled)
        {
            if(g_terrainFollowOwnsAltitude && g_freeFlight.altitudeActive()) g_freeFlight.cancelAltitude();
            if(g_terrainFollowThrottled) { g_freeFlight.setSpeed(g_driveSpeed);g_terrainFollowThrottled=false; }
            g_terrainFollowOwnsAltitude=false;g_terrainFollowAction=VehicleTerrainFollow::HOLD;
        }
        std::ostringstream ev;ev<<"VEHICLE_TERRAIN_FOLLOW_TOGGLE enabled="<<(g_terrainFollowEnabled?1:0)<<" targetAGL="<<g_terrainFollowTargetAGL;Record(ev.str());
        FreeFlightNotice(g_terrainFollowEnabled?L"自动地形随动已开启：巡航时将自动爬越山脊":L"自动地形随动已关闭：巡航保持当前固定海拔");
        RefreshDriver();
    }
    void CycleDriveSpeed(MyGUI::WidgetPtr)
    {
        const double next=VehicleHudPolicy::NextSpeed(g_driveSpeed);
        SetDriverSpeed(next);
        std::ostringstream ev; ev<<"VEHICLE_SPEED_TIER speed="<<next<<" mph="<<VehicleHudPolicy::SpeedToMph(next); Record(ev.str());
        RefreshDriver();
    }
    void ToggleHudSpeedMenu(MyGUI::WidgetPtr)
    {
        g_hudSpeedMenuVisible=!g_hudSpeedMenuVisible;
        if(g_hudSpeedMenuVisible) g_hudAltMenuVisible=false;
        RefreshDriver();
    }
    void SelectHudSpeedTier(int idx)
    {
        g_hudSpeedMenuVisible=false;
        const double target=idx==0?VehicleHudPolicy::SPEED_SLOW_VAL:(idx==1?VehicleHudPolicy::SPEED_CRUISE_VAL:VehicleHudPolicy::SPEED_FAST_VAL);
        SetDriverSpeed(target);
        std::ostringstream ev; ev<<"VEHICLE_SPEED_TIER speed="<<target<<" mph="<<VehicleHudPolicy::SpeedToMph(target); Record(ev.str());
        RefreshDriver();
    }
    void SelectHudSpeedTier0(MyGUI::WidgetPtr) { SelectHudSpeedTier(0); }
    void SelectHudSpeedTier1(MyGUI::WidgetPtr) { SelectHudSpeedTier(1); }
    void SelectHudSpeedTier2(MyGUI::WidgetPtr) { SelectHudSpeedTier(2); }
    void ApplyAltitudePreset(double agl)
    {
        Building* b=g_target.getBuilding();
        const bool mooredNow=b && TemplateID(b)=="100005-FloatingBaseMovementLab.mod" && CurrentMooring(b);
        if(GangwayOpen()) { FreeFlightNotice(L"请先收回舷梯，再调整高度");return; }
        if(GroundLocked() && !mooredNow) { FreeFlightNotice(L"停驻中，请先升空");return; }
        const double clamped=mooredNow?VehicleAltitude::ClampMoorDeckAGL(agl):agl;
        g_altRequested=clamped;g_canyonClimbHoldTimer=0.0f;g_terrainFollowTargetAGL=VehicleTerrainFollow::ClampCruiseAGL(clamped);g_terrainFollowTargetSet=true;
        if(g_altitudeField) g_altitudeField->setOnlyText(MyGUI::UString(FormatStep(VehicleAltitude::ToMeters(clamped))));
        std::ostringstream ev; ev<<"VEHICLE_ALTITUDE_PRESET targetDeckAGL="<<clamped<<" moored="<<(mooredNow?1:0); Record(ev.str());
        BeginAltitude(true);
    }
    void ApplyAltitudePresetLow(MyGUI::WidgetPtr) { ApplyAltitudePreset(VehicleHudPolicy::ALT_LOW); }
    void ApplyAltitudePresetMid(MyGUI::WidgetPtr) { ApplyAltitudePreset(VehicleHudPolicy::ALT_MID); }
    void ApplyAltitudePresetHigh(MyGUI::WidgetPtr) { ApplyAltitudePreset(VehicleHudPolicy::ALT_HIGH); }
    void ApplyMoorPresetLow(MyGUI::WidgetPtr) { ApplyAltitudePreset(VehicleAltitude::MOOR_LOW_DECK_AGL); }
    void ApplyMoorPresetMid(MyGUI::WidgetPtr) { ApplyAltitudePreset(VehicleAltitude::MOOR_DEFAULT_DECK_AGL); }
    void ApplyMoorPresetHigh(MyGUI::WidgetPtr) { ApplyAltitudePreset(VehicleAltitude::MOOR_HIGH_DECK_AGL); }
    void ToggleHudAltMenu(MyGUI::WidgetPtr)
    {
        g_hudAltMenuVisible=!g_hudAltMenuVisible;
        if(g_hudAltMenuVisible) g_hudSpeedMenuVisible=false;
        RefreshDriver();
    }
    void SelectHudAltTier(int idx)
    {
        g_hudAltMenuVisible=false;
        Building* b=g_target.getBuilding();
        const bool mooredNow=b && TemplateID(b)=="100005-FloatingBaseMovementLab.mod" && CurrentMooring(b);
        double target=VehicleHudPolicy::ALT_MID;
        if(mooredNow)
            target=idx==0?VehicleAltitude::MOOR_LOW_DECK_AGL:(idx==1?VehicleAltitude::MOOR_DEFAULT_DECK_AGL:VehicleAltitude::MOOR_HIGH_DECK_AGL);
        else
            target=idx==0?VehicleHudPolicy::ALT_LOW:(idx==1?VehicleHudPolicy::ALT_MID:VehicleHudPolicy::ALT_HIGH);
        ApplyAltitudePreset(target);
        RefreshDriver();
    }
    void SelectHudAltTier0(MyGUI::WidgetPtr) { SelectHudAltTier(0); }
    void SelectHudAltTier1(MyGUI::WidgetPtr) { SelectHudAltTier(1); }
    void SelectHudAltTier2(MyGUI::WidgetPtr) { SelectHudAltTier(2); }
    void CycleDriveAltitude(MyGUI::WidgetPtr)
    {
        double curAGL=VehicleHudPolicy::ALT_MID;
        Building* b=g_target.getBuilding();
        const bool mooredNow=b && TemplateID(b)=="100005-FloatingBaseMovementLab.mod" && CurrentMooring(b);
        if(g_altPhase!=ALT_IDLE && g_altHeightRequest) curAGL=g_altRequested;
        else if(!mooredNow && g_terrainFollowTargetSet) curAGL=g_terrainFollowTargetAGL;
        else
        {
            Vector ref;double ground=0;bool wet=false;
            if(OwnVehicle(b) && DeckReference(b,ref) && SkyReferenceGround(b,ref,ground,wet)) curAGL=ref.y-ground;
        }
        const double next=mooredNow?VehicleAltitude::NextMoorDeckAGL(curAGL):VehicleHudPolicy::NextAltitude(curAGL);
        ApplyAltitudePreset(next);
    }
    void ForceDeckNavRebake(MyGUI::WidgetPtr)
    {
        Building* b=g_target.getBuilding();
        if(!OwnVehicle(b)) { FreeFlightNotice(L"当前没有可重建的载具"); return; }
        if(FlightMotionActive() || g_sync.busy() || g_independent.busy())
        { FreeFlightNotice(L"请先刹停并等待当前导航任务完成"); return; }
        if(StartIndependentDeckRequest(true,true,true))
            FreeFlightNotice(L"正在重建甲板私有导航网……");
        else
            FreeFlightNotice(L"当前队列忙，稍候将自动重建");
    }
    void ToggleFreeCameraHeightLock(MyGUI::WidgetPtr)
    {
        if(!InGame() || !ou || !ou->player || !ou->player->camera || !ou->player->camera->center) return;
        CameraClass* cam=ou->player->camera;
        const Ogre::Vector3 relOrigin=(cam->center->getCreator())?cam->center->getCreator()->getRelativeOrigin():Ogre::Vector3::ZERO;
        const Ogre::Vector3 worldCam=cam->center->getPosition()+relOrigin;
        double terrainY=static_cast<double>(worldCam.y);
        bool water=false;
        GroundSurface(Vector(worldCam.x,0.0,worldCam.z),terrainY,water);
        Building* ship=NULL;
        VehicleFreeCamera::ShipFootprint fp;
        const bool hasShip=FindFreeCameraShip(worldCam,ship,fp);
        const double deckY=hasShip?fp.deckTopY:worldCam.y;
        VehicleFreeCamera::ToggleLock(g_freeCamera,worldCam.y,terrainY,deckY,hasShip);
        FreeFlightNotice(g_freeCamera.heightLocked?
            L"已开启自由视角锁高（Alt+滚轮调高度 · PageDown回地面）":
            L"已关闭自由视角锁高，恢复飞艇边缘自动托举");
        RefreshDriver();
    }
    void ResetVehicleCamera(MyGUI::WidgetPtr)
    {
        g_freeCamera.reset();
        g_cameraAnchor=g_cameraFollow=g_cameraAutoRear=false;
        g_cameraFollowOffset=Vector();
        g_cameraRequest=1;
        FreeFlightNotice(L"镜头已回中并解除视角锁高");
        RefreshDriver();
    }
    void RefreshDiagStatusWindow()
    {
        if(!g_diagStatusWindow || !g_diagStatusText) return;
        Building* b=g_target.getBuilding();
        if(!OwnVehicle(b) && !g_vehicles.empty()) b=ListedVehicle(g_vehicles.begin()->first);

        std::wostringstream out;
        out<<L"【状态总览】\n";
        if(!g_deckDiag.hasAnyAbnormal())
        {
            out<<L"  当前船体与甲板建筑状态正常，无读档丢失、未接入碰撞或导航异常。\n";
        }
        else
        {
            if(g_deckDiag.hasMissingWarning())
            {
                out<<L"  [!] 读档缺楼：共 "<<g_deckDiag.missingTotal<<L" 栋甲板建筑未恢复绑定"
                   <<(g_deckDiag.warningDismissed?L"（已忽略主栏提醒）":L"")<<L"。\n";
                if(!g_deckDiag.missingMods.empty())
                {
                    out<<L"      涉及 Mod：";
                    bool first=true;
                    for(std::set<std::string>::const_iterator it=g_deckDiag.missingMods.begin();it!=g_deckDiag.missingMods.end();++it)
                    {
                        if(!first) out<<L"、";
                        out<<NativeSavePath(*it);
                        first=false;
                    }
                    out<<L"\n";
                }
                if(g_deckDiag.backupCopied)
                {
                    out<<L"      安全备份：已自动保存原存档快照";
                    if(!g_diagBackupFolder.empty()) out<<L"（"<<g_diagBackupFolder<<L"）";
                    out<<L"。\n";
                }
                else
                {
                    out<<L"      安全备份：尚未复制原存档，建议先另存为新档以免覆盖。\n";
                }
                out<<L"      处理建议：检查对应 Mod 是否启用后重新读档；确认无需恢复可点下方【忽略提醒】。\n";
            }
            if(!g_deckDiag.unsupported.empty())
            {
                out<<L"  [i] 已跳过 "<<g_deckDiag.unsupported.size()<<L" 类未接入甲板同步的第三方装饰/无碰撞建筑（不影响开船与日常使用）。\n";
            }
            if(g_deckDiag.navCoverageMissing>0)
            {
                out<<L"  [!] 甲板导航采样缺口："<<g_deckDiag.navCoverageMissing<<L" 处（可在高级调试内重建或采样）。\n";
            }
        }

        if(!g_deckDiag.missing.empty() || !g_deckDiag.unsupported.empty())
        {
            out<<L"\n【异常明细】\n";
            for(size_t i=0;i<g_deckDiag.missing.size();++i)
            {
                const DeckDiagnostics::MissingBuildingEntry& m=g_deckDiag.missing[i];
                out<<L"  - 缺楼: "<<NativeSavePath(m.uid)<<L" | "<<NativeSavePath(m.templateID)
                   <<L" | local=("<<std::fixed<<std::setprecision(1)<<m.lx<<L","<<m.ly<<L","<<m.lz<<L")\n";
            }
            if(g_deckDiag.missingTotal>g_deckDiag.missing.size())
                out<<L"  ... 其余 "<<(g_deckDiag.missingTotal-g_deckDiag.missing.size())<<L" 栋未绑定建筑详见日志。\n";
            for(size_t i=0;i<g_deckDiag.unsupported.size();++i)
            {
                const DeckDiagnostics::UnsupportedChildEntry& u=g_deckDiag.unsupported[i];
                out<<L"  - 跳过碰撞同步: "<<NativeSavePath(u.templateID)
                   <<L" x"<<u.count<<L" ("<<NativeSavePath(u.reason)<<L")\n";
            }
        }

        out<<L"\n【运行与诊断】\n"
           <<L"  插件版本：FloatingBaseMovementLab 0.0.46.187\n"
           <<L"  活跃船员："<<NativeDeckCharacter::registry.count()
           <<L" | 已绑定甲板建筑："<<DeckChildBuildingCount(b)
           <<L" | 甲板导航："<<(DeckCharacterActive()?L"就绪":L"待命")<<L"\n"
           <<L"  高级调试窗口："<<(g_diagnostics?L"开启（可开关开发者实验面板）":L"关闭（推荐日常驾驶关闭）")<<L"\n"
           <<L"  运行日志：mods/FloatingBaseMovementLab/movement-check.txt\n";

        const std::wstring rendered=out.str();
        if(rendered!=g_diagLastRenderedText)
        {
            g_diagLastRenderedText=rendered;
            SetText(g_diagStatusText,rendered);
        }
        if(g_diagDismissBtn) g_diagDismissBtn->setEnabled(g_deckDiag.hasActiveAlert());
        if(g_diagAdvToggleBtn)
        {
            SetText(g_diagAdvToggleBtn,g_diagnostics?L"高级调试:开":L"高级调试:关");
            g_diagAdvToggleBtn->setStateSelected(g_diagnostics);
        }
    }
    void ToggleDiagStatusWindow(MyGUI::WidgetPtr)
    {
        g_diagStatusVisible=!g_diagStatusVisible;
        if(g_diagStatusWindow) g_diagStatusWindow->setVisible(g_diagStatusVisible && InGame());
        if(g_diagStatusVisible) RefreshDiagStatusWindow();
        RefreshDriver();
    }
    void DiagStatusWindowButton(MyGUI::Window* window,const std::string& name)
    {
        if(name=="close" && window==g_diagStatusWindow)
        {
            g_diagStatusVisible=false;
            g_diagStatusWindow->setVisible(false);
            RefreshDriver();
        }
    }
    void DismissDeckDiagAlert(MyGUI::WidgetPtr)
    {
        g_deckDiag.dismissWarning();
        RefreshDiagStatusWindow();
        RefreshDriver();
    }
    void ToggleDiagnosticsWindow(MyGUI::WidgetPtr)
    {
        g_diagnostics=!g_diagnostics;
        if(g_window) g_window->setVisible(g_diagnostics && InGame());
        if(g_diagStatusVisible) RefreshDiagStatusWindow();
        RefreshDriver();
    }
    bool AltitudeSurveyCurrent(Building* b)
    {
        return b && g_altUID==VehicleUID(b) && g_altSurvey.complete() &&
            fabs(b->pos.x-g_altPlanRoot.x)<0.1 && fabs(b->pos.z-g_altPlanRoot.z)<0.1 &&
            fabs(g_altPlanRotation.Dot(b->getOrientation()))>0.999999f;
    }
    std::wstring DashboardNotice(const std::wstring& source)
    {
        std::wstring out;unsigned int columns=0;
        for(size_t i=0;i<source.size();++i)
        {
            const unsigned int width=source[i]<128?1:2;
            if(source[i]==L'\n' || columns+width>70) { out+=L"…"; break; }
            out+=source[i];columns+=width;
        }
        return out;
    }
    void PaintHudSemantic(MyGUI::Widget* accent, MyGUI::Button* modeBtn, VehicleHudPolicy::ShipStatus status, bool shipCommandMode)
    {
        MyGUI::Colour accentCol(0.25f,0.34f,0.40f), bgCol(0.12f,0.15f,0.18f), fgCol(0.78f,0.84f,0.88f);
        const wchar_t* label=L"○ 接管飞艇";
        switch(status)
        {
        case VehicleHudPolicy::STATUS_WARNING:
            accentCol=MyGUI::Colour(0.88f,0.22f,0.22f); bgCol=MyGUI::Colour(0.38f,0.10f,0.10f); fgCol=MyGUI::Colour(1.0f,0.78f,0.78f);
            label=shipCommandMode?L"● 航行预警":L"● 队伍·预警";
            break;
        case VehicleHudPolicy::STATUS_PREPARING:
            accentCol=MyGUI::Colour(0.85f,0.64f,0.18f); bgCol=MyGUI::Colour(0.28f,0.22f,0.08f); fgCol=MyGUI::Colour(1.0f,0.86f,0.48f);
            label=L"◔ 导航就绪中";
            break;
        case VehicleHudPolicy::STATUS_UNMANNED:
            accentCol=MyGUI::Colour(0.28f,0.33f,0.38f); bgCol=MyGUI::Colour(0.13f,0.15f,0.18f); fgCol=MyGUI::Colour(0.75f,0.80f,0.85f);
            label=L"○ 接管飞艇";
            break;
        default:
            if(shipCommandMode)
            {
                accentCol=MyGUI::Colour(0.18f,0.78f,0.95f); bgCol=MyGUI::Colour(0.06f,0.28f,0.36f); fgCol=MyGUI::Colour(0.42f,0.94f,1.0f);
                label=L"● 航行模式";
            }
            else
            {
                accentCol=MyGUI::Colour(0.36f,0.48f,0.56f); bgCol=MyGUI::Colour(0.10f,0.19f,0.24f); fgCol=MyGUI::Colour(0.84f,0.92f,0.96f);
                label=L"◐ 队伍模式";
            }
            break;
        }
        if(accent) accent->setColour(accentCol);
        if(modeBtn)
        {
            SetText(modeBtn,label);
            const std::map<MyGUI::TextBox*,DashboardFace>::iterator face=g_dashboardFaces.find(modeBtn);
            if(face!=g_dashboardFaces.end())
            {
                if(face->second.background) face->second.background->setColour(bgCol);
                if(face->second.label) face->second.label->setTextColour(fgCol);
            }
        }
    }
    void RefreshDriver()
    {
        if(!g_hudBar || !g_driveWindow) return;
        const bool active=DeckCharacterActive(),playable=DriverPlayable();
        const bool piloted=HelmPilotingActive(),recovering=HelmRecovering();
        const bool shipCmd=ShipCommandActive();
        const bool baseControl=active && playable && piloted && g_vehicleSelection.phase()==VehicleSelection::READY &&
            !g_sync.busy() && !g_loadRecoveryPending;
        const bool enabled=!StationLocked() && baseControl;
        Building* b=g_target.getBuilding();
        if(!OwnVehicle(b) && !g_vehicles.empty()) b=ListedVehicle(g_vehicles.begin()->first);

        Vector reference;double ground=0;bool wet=false;
        const bool ref=OwnVehicle(b) && DeckReference(b,reference);
        const bool terrain=ref && SkyReferenceGround(b,reference,ground,wet);
        if(TemplateID(b)=="100005-FloatingBaseMovementLab.mod")
        {
            g_altAirborne=!CurrentMooring(b);
        }
        else if(CurrentMooring(b)) g_altAirborne=false;
        else if(g_altPhase==ALT_IDLE && OwnVehicle(b))
        {
            double minimum=0,entryGap=0;
            const bool entryKnown=CurrentBoardingGap(b,entryGap);
            if(FlightDeckMinimumRoot(b,minimum)) g_altAirborne=VehicleAltitude::LandingRequested(false,false,entryKnown,entryGap,b->pos.y,minimum);
        }

        const bool skyFortress=OwnVehicle(b) && TemplateID(b)=="100005-FloatingBaseMovementLab.mod";
        const bool mooredNow=skyFortress && CurrentMooring(b);
        const bool canMoorAlt=baseControl && mooredNow && !GangwayOpen();
        const Ogre::Aabb hullBox=OwnVehicle(b)?b->getAABB():Ogre::Aabb();
        bool bottomKnown=false;double bottomAGL=0;
        if(terrain && skyFortress) { bottomAGL=(b->pos.y+VehicleAltitude::SKY_BELLY_OFFSET)-ground; bottomKnown=true; }
        else if(terrain && ValidBounds(hullBox)) { bottomAGL=(hullBox.mCenter.y-hullBox.mHalfSize.y)-ground; bottomKnown=true; }

        double heading=0;bool headingKnown=false;
        if(OwnVehicle(b))
        {
            const Ogre::Vector3 forward=b->getOrientation()*Ogre::Vector3::UNIT_Z;
            heading=atan2(forward.x,forward.z)*180/3.141592653589793;if(heading<0) heading+=360;
            headingKnown=true;
        }
        const VehicleHudPolicy::ClearanceLevel clearance=VehicleHudPolicy::ClassifyClearance(bottomKnown,bottomAGL,!g_collisionNotice.empty());
        const VehicleHudPolicy::ShipStatus shipStatus=VehicleHudPolicy::ClassifyStatus(
            piloted || recovering, piloted && active && g_vehicleSelection.phase()==VehicleSelection::READY,
            !g_collisionNotice.empty(), g_altPhase!=ALT_IDLE, FlightMotionActive(), g_altAirborne);

        MyGUI::Colour clearanceColor(0.92f,0.96f,0.99f);
        if(clearance==VehicleHudPolicy::CLEARANCE_DANGER) clearanceColor=MyGUI::Colour(1.0f,0.45f,0.42f);
        else if(clearance==VehicleHudPolicy::CLEARANCE_CAUTION) clearanceColor=MyGUI::Colour(1.0f,0.82f,0.38f);
        else if(clearance==VehicleHudPolicy::CLEARANCE_SAFE) clearanceColor=MyGUI::Colour(0.42f,0.96f,0.68f);

        const bool manualReverseNow=(g_manualHelmGear<0 && g_freeFlight.continuous());
        const bool manualForwardNow=(g_manualHelmGear>0 && g_freeFlight.continuous());
        const bool anyReverse=g_freeFlight.reversing() || manualReverseNow;
        const bool effectivelyAirborne=skyFortress?(!CurrentMooring(b) && (!bottomKnown || bottomAGL>25.0)):(g_altAirborne || (bottomKnown && bottomAGL>25.0));
        const bool showBoarding=VehicleHudPolicy::ShowBoardingControls(effectivelyAirborne,FlightMotionActive(),g_altPhase!=ALT_IDLE);
        const bool canBoard=playable && showBoarding && !g_sync.busy() && !g_loadRecoveryPending;
        const bool ramp=skyFortress && CurrentMooring(b) && showBoarding;
        const bool stairWalk=GangwayGlobalWalkable();

        // Layer 1: Compact Top-Center Bridge Pill (4 fixed-width telemetry slots)
        if(g_hudModeBtn) g_hudModeBtn->setEnabled(playable && OwnVehicle(b) && !recovering);
        PaintHudSemantic(g_hudAccent,g_hudModeBtn,shipStatus,shipCmd);
        if(recovering && g_hudModeBtn) SetText(g_hudModeBtn,L"◔ 操控同步中");
        const double altDelta=(b && g_altPhase==ALT_MOVING)?(g_altTarget-b->pos.y):0.0;
        const double flightAltDelta=(b && g_freeFlight.altitudeActive())?(g_freeFlight.altitudeGoal()-b->pos.y):0.0;
        const int verticalTrend=VehicleHudPolicy::ClassifyVerticalTrend(
            g_avoidanceClimb,static_cast<int>(g_terrainFollowAction),
            g_altPhase==ALT_MOVING,altDelta,
            g_freeFlight.altitudeActive(),flightAltDelta,
            g_freeFlight.verticalSpeed());
        if(g_hudTelemetry)
        {
            if(StationLocked())
                SetText(g_hudTelemetry,GridConnected()?L"供电":L"锁定");
            else
            {
                std::wostringstream spd;
                if(anyReverse) spd<<L"-";
                spd<<std::fixed<<std::setprecision(1)<<VehicleHudPolicy::SpeedToMph(g_freeFlight.horizontalSpeed())<<L"mph";
                SetText(g_hudTelemetry,spd.str());
            }
            g_hudTelemetry->setTextColour(clearanceColor);
        }
        if(g_hudHeadingText)
        {
            if(headingKnown)
            {
                std::wostringstream hdg;
                hdg<<std::fixed<<std::setprecision(0)<<std::setw(3)<<std::setfill(L'0')<<heading<<L"°";
                SetText(g_hudHeadingText,hdg.str());
            }
            else SetText(g_hudHeadingText,L"—");
            g_hudHeadingText->setTextColour(MyGUI::Colour(0.90f,0.95f,0.99f));
        }
        if(g_hudClimbText)
        {
            if(verticalTrend>0)
            {
                SetText(g_hudClimbText,L"↑");
                g_hudClimbText->setTextColour(g_avoidanceClimb?MyGUI::Colour(1.0f,0.84f,0.35f):MyGUI::Colour(0.42f,0.96f,1.0f));
            }
            else if(verticalTrend<0)
            {
                SetText(g_hudClimbText,L"↓");
                g_hudClimbText->setTextColour(MyGUI::Colour(0.55f,0.84f,1.0f));
            }
            else
            {
                SetText(g_hudClimbText,L"—");
                g_hudClimbText->setTextColour(MyGUI::Colour(0.45f,0.54f,0.60f));
            }
        }
        if(g_hudAltText)
        {
            if(bottomKnown)
            {
                std::wostringstream alt;
                alt<<std::fixed<<std::setprecision(1)<<VehicleAltitude::ToMeters(bottomAGL)<<L"m";
                SetText(g_hudAltText,alt.str());
            }
            else SetText(g_hudAltText,L"—");
            g_hudAltText->setTextColour(clearanceColor);
        }
        if(g_takeoffButton)
        {
            g_takeoffButton->setEnabled(baseControl && (g_pendingTakeoffAfterPrep || g_altPhase!=ALT_IDLE || !StationLocked() || mooredNow || !g_altAirborne));
            SetText(g_takeoffButton,g_pendingTakeoffAfterPrep?L"取消升空":(g_altPhase!=ALT_IDLE?L"取消起降":(g_altAirborne?L"降落":L"升空")));
            g_takeoffButton->setStateSelected(g_pendingTakeoffAfterPrep || g_altPhase!=ALT_IDLE);
        }
        if(g_gangwayButton)
        {
            g_gangwayButton->setVisible(ramp);
            g_gangwayButton->setEnabled(canBoard && !GangwayBusy());
            SetText(g_gangwayButton,GangwayBusy()?(GangwayRetracting()?L"收回中…":L"放下中…"):(stairWalk?L"收回舷梯":L"放下舷梯"));
        }
        const VehicleHudPolicy::SpeedTier speedTier=VehicleHudPolicy::TierOfSpeed(g_driveSpeed);
        const bool speedBtnAllowed=enabled && !ramp;
        if(!speedBtnAllowed) g_hudSpeedMenuVisible=false;
        if(g_hudSpeedBtn)
        {
            g_hudSpeedBtn->setVisible(!ramp);
            g_hudSpeedBtn->setEnabled(speedBtnAllowed);
            g_hudSpeedBtn->setStateSelected(g_hudSpeedMenuVisible);
            const wchar_t* sarrow=g_hudSpeedMenuVisible?L" ▴":L" ▾";
            const wchar_t* sl=speedTier==VehicleHudPolicy::SPEED_SLOW?L"慢速4.5":(speedTier==VehicleHudPolicy::SPEED_FAST?L"全速16.8":L"巡航8.9");
            SetText(g_hudSpeedBtn,std::wstring(sl)+sarrow);
        }
        if(g_hudSpeedMenu)
        {
            const bool showSpeedMenu=g_hudSpeedMenuVisible && InGame() && !InBuildPreviewMode() && speedBtnAllowed;
            g_hudSpeedMenu->setVisible(showSpeedMenu);
            for(int i=0;i<3;++i) if(g_hudSpeedMenuBtns[i])
            {
                g_hudSpeedMenuBtns[i]->setEnabled(speedBtnAllowed);
                g_hudSpeedMenuBtns[i]->setStateSelected(static_cast<int>(speedTier)==i);
            }
        }
        double hudDisplayAGL=mooredNow?g_preferredMoorAGL:(g_terrainFollowTargetSet?g_terrainFollowTargetAGL:VehicleHudPolicy::ALT_MID);
        if(g_altPhase!=ALT_IDLE && g_altHeightRequest) hudDisplayAGL=g_altRequested;
        else if(!mooredNow && g_freeFlight.altitudeActive() && !g_terrainFollowOwnsAltitude && terrain && ref)
            hudDisplayAGL=g_freeFlight.altitudeGoal()+(reference.y-b->pos.y)-ground;
        else if(terrain && ref) hudDisplayAGL=reference.y-ground;
        const VehicleAltitude::MoorTier moorTier=VehicleAltitude::TierOfMoorDeckAGL(hudDisplayAGL);
        const VehicleHudPolicy::AltTier altTier=VehicleHudPolicy::TierOfAltitude(hudDisplayAGL);
        const bool altBtnAllowed=(enabled && !GroundLocked()) || canMoorAlt;
        if(!altBtnAllowed) g_hudAltMenuVisible=false;
        if(g_hudAltBtn)
        {
            g_hudAltBtn->setEnabled(altBtnAllowed);
            g_hudAltBtn->setStateSelected(g_hudAltMenuVisible);
            const wchar_t* arrow=g_hudAltMenuVisible?L" ▴":L" ▾";
            if(mooredNow)
            {
                const wchar_t* ml=moorTier==VehicleAltitude::MOOR_TIER_LOW?L"低泊26m":(moorTier==VehicleAltitude::MOOR_TIER_HIGH?L"高泊55m":L"中泊38m");
                SetText(g_hudAltBtn,std::wstring(ml)+arrow);
            }
            else
            {
                const wchar_t* al=altTier==VehicleHudPolicy::ALT_TIER_LOW?L"低空30m":(altTier==VehicleHudPolicy::ALT_TIER_HIGH?L"高空90m":L"中空55m");
                SetText(g_hudAltBtn,std::wstring(al)+arrow);
            }
        }
        if(g_hudAltMenu)
        {
            const bool showMenu=g_hudAltMenuVisible && InGame() && !InBuildPreviewMode() && altBtnAllowed;
            g_hudAltMenu->setVisible(showMenu);
            const wchar_t* labels[3]={
                mooredNow?L"低泊 26m":L"低空 30m",
                mooredNow?L"中泊 38m":L"中空 55m",
                mooredNow?L"高泊 55m":L"高空 90m"
            };
            const int activeIdx=mooredNow?static_cast<int>(moorTier):static_cast<int>(altTier);
            for(int i=0;i<3;++i) if(g_hudAltMenuBtns[i])
            {
                SetText(g_hudAltMenuBtns[i],labels[i]);
                g_hudAltMenuBtns[i]->setEnabled(altBtnAllowed);
                g_hudAltMenuBtns[i]->setStateSelected(activeIdx==i);
            }
            if(g_hudAltDownBtn) g_hudAltDownBtn->setEnabled(altBtnAllowed);
            if(g_hudAltUpBtn) g_hudAltUpBtn->setEnabled(altBtnAllowed);
        }
        if(g_hudBrakeBtn) g_hudBrakeBtn->setEnabled((enabled && (FlightMotionActive() || g_altPhase!=ALT_IDLE || g_pendingTakeoffAfterPrep)) || (baseControl && g_altMooredAdjust && g_altPhase!=ALT_IDLE));
        if(g_cameraFollowButton)
        {
            g_cameraFollowButton->setEnabled(playable && g_cameraReady && OwnVehicle(b));
            const wchar_t* camLabel=L"自由镜头";
            if(g_cameraFollow && g_cameraAutoRear) camLabel=L"固定尾随";
            else if(g_cameraFollow) camLabel=L"活动跟随";
            SetText(g_cameraFollowButton,camLabel);
            g_cameraFollowButton->setStateSelected(g_cameraFollow);
        }
        if(g_centerButton) g_centerButton->setEnabled(playable && g_cameraReady && OwnVehicle(b));
        if(g_hudExpandBtn) { SetText(g_hudExpandBtn,g_driveVisible?L"收起 ▴":(g_deckDiag.showExpandAlertBadge(g_driveVisible)?L"更多 ⚠":L"更多 ▾")); g_hudExpandBtn->setStateSelected(g_driveVisible); }
        PaintDashboardButtons();
        if(g_deckDiag.showExpandAlertBadge(g_driveVisible) && g_hudExpandBtn)
        {
            const std::map<MyGUI::TextBox*,DashboardFace>::iterator afit=g_dashboardFaces.find(g_hudExpandBtn);
            if(afit!=g_dashboardFaces.end())
            {
                if(afit->second.background) afit->second.background->setColour(MyGUI::Colour(0.36f,0.24f,0.07f));
                if(afit->second.label) afit->second.label->setTextColour(MyGUI::Colour(1.0f,0.88f,0.45f));
            }
        }
        if(g_diagStatusVisible) RefreshDiagStatusWindow();
        if(!g_driveVisible) return;

        // Layer 2: Unified Secondary Drawer (4-way D-pad + 2 feature rows)
        const bool manualAllowed=enabled && !GroundLocked() && g_altPhase==ALT_IDLE;
        if(g_helmTurnLeftBtn) { g_helmTurnLeftBtn->setEnabled(manualAllowed); g_helmTurnLeftBtn->setStateSelected(g_manualSteerDir<0); }
        if(g_helmForwardBtn) { g_helmForwardBtn->setEnabled(manualAllowed); g_helmForwardBtn->setStateSelected(manualForwardNow); }
        if(g_helmStopBtn) g_helmStopBtn->setEnabled(enabled && (FlightMotionActive() || g_altPhase!=ALT_IDLE || g_pendingTakeoffAfterPrep));
        if(g_helmReverseBtn) { g_helmReverseBtn->setEnabled(manualAllowed); g_helmReverseBtn->setStateSelected(manualReverseNow); }
        if(g_helmTurnRightBtn) { g_helmTurnRightBtn->setEnabled(manualAllowed); g_helmTurnRightBtn->setStateSelected(g_manualSteerDir>0); }
        if(g_helmEscapeBtn) { g_helmEscapeBtn->setEnabled(manualAllowed && !GangwayOpen()); g_helmEscapeBtn->setStateSelected(g_avoidanceClimb && g_freeFlight.altitudeActive()); }
        if(g_crewRescueBtn) g_crewRescueBtn->setEnabled(playable && OwnVehicle(b) && !FlightMotionActive() && !GangwayOpen() && g_altPhase==ALT_IDLE && !g_sync.busy() && !g_loadRecoveryPending);
        if(g_stationButton)
        {
            g_stationButton->setVisible(skyFortress || TemplateID(b)=="100003-FloatingBaseMovementLab.mod" || StationLocked());
            g_stationButton->setEnabled(playable && (g_station.requested || (!StationLocked() && active && !FlightMotionActive() && g_altPhase==ALT_IDLE && (!skyFortress || CurrentMooring(b)))));
            g_stationButton->setStateSelected(StationLocked());
            SetText(g_stationButton,g_station.requested?(skyFortress?L"停止发电":L"收回风机"):(StationLocked()?L"切换中":L"停驻发电"));
        }
        if(g_advTerrainFollowBtn)
        {
            SetText(g_advTerrainFollowBtn,g_terrainFollowEnabled?L"随地:开":L"随地:关");
            g_advTerrainFollowBtn->setStateSelected(g_terrainFollowEnabled);
        }
        if(g_altitudeField) g_altitudeField->setEnabled((enabled && !GroundLocked()) || canMoorAlt);
        if(g_driveGo) g_driveGo->setEnabled((enabled && !GroundLocked()) || canMoorAlt);
        if(g_advCamLockBtn)
        {
            g_advCamLockBtn->setEnabled(playable && g_freeCameraHooksReady);
            SetText(g_advCamLockBtn,g_freeCamera.heightLocked?L"视角锁高:开":L"视角锁高:关");
            g_advCamLockBtn->setStateSelected(g_freeCamera.heightLocked);
        }
        if(g_advCamResetBtn) g_advCamResetBtn->setEnabled(playable && g_cameraReady && OwnVehicle(b));
        RefreshVehicleList();
        if(g_advRebakeBtn) g_advRebakeBtn->setEnabled(playable && OwnVehicle(b) && !FlightMotionActive() && !g_independent.busy());
        if(g_driveAttach)
        {
            g_driveAttach->setEnabled(playable && !recovering && (piloted || active || OwnVehicle(b)));
            SetText(g_driveAttach,recovering?L"操控同步中":(piloted?L"退出操控":L"接管飞艇"));
        }
        if(g_advDiagBtn)
        {
            SetText(g_advDiagBtn,g_deckDiag.hasActiveAlert()?L"⚠异常":L"诊断");
            g_advDiagBtn->setStateSelected(g_diagStatusVisible || g_diagnostics);
        }
        if(g_advDiagText)
        {
            std::wostringstream diag;
            diag<<L"乘员 "<<NativeDeckCharacter::registry.count()<<L"  建筑 "<<DeckChildBuildingCount(b)
                <<L"  网 "<<(active?L"就绪":L"待命")
                <<L"  地形 ";
            if(terrain) diag<<std::fixed<<std::setprecision(1)<<ground<<(wet?L"(水)":L""); else diag<<L"—";
            diag<<L"  随地 "<<(g_terrainFollowEnabled?L"开":L"关");
            if(g_terrainFollowEnabled) diag<<L"("<<std::setprecision(0)<<VehicleAltitude::ToMeters(VehicleTerrainFollow::ClampCruiseAGL(g_terrainFollowTargetAGL))<<L"m)";
            diag<<L"  倍速 "<<std::setprecision(0)<<(g_timeReady?VehicleSimulationMultiplier():0)<<L"×"
                <<(g_cruiseLimited?L"(限)":L"")<<L"  视角 "<<(g_freeCamera.heightLocked?L"锁高":(g_freeCamera.cushionEngaged?L"托举":L"自由"))
                <<L"(Alt+滚轮/PgDn)";
            SetText(g_advDiagText,diag.str());
        }

        std::wstring notice;MyGUI::Colour color(0.9f,0.95f,0.98f);
        if(StationLocked())
        {
            notice=g_stationWaiting?L"停驻发电 · 等待平台和电网恢复":!g_station.requested?L"正在退出发电模式，稍后解锁航行":
                (!g_station.online()?L"四台风机切换中 · 航行已锁定":
                (GridConnected()?L"停驻发电 · 城镇电网 +2000 · 航行已锁定":L"风机已就绪 · 等待城镇电网结算"));
            if(g_station.online() && GridConnected())
            {
                std::wostringstream watts;watts<<L"停驻发电 · 当前 +"<<static_cast<int>(StationOutput()+.5f)<<L" / 2000 · 航行已锁定";
                notice=watts.str();
            }
            color=MyGUI::Colour(0.45f,0.95f,0.77f);
        }
        else if(g_pendingTakeoffAfterPrep)
        {
            notice=GangwayOpen()?L"正在自动收起舷梯，完成后自动升空…":L"正在自动退出停驻发电，完成后自动升空…";
            color=MyGUI::Colour(0.42f,0.94f,1.0f);
        }
        else if(recovering && g_vehicleSelection.phase()!=VehicleSelection::FAILED) notice=L"甲板同步完成后自动恢复飞艇操控";
        else if(!g_collisionNotice.empty()) { notice=g_collisionNotice;color=MyGUI::Colour(1,0.81f,0.4f); }
        else if(skyFortress && g_altPhase==ALT_MOVING && g_altLanding && !g_altHeightRequest)
        {
            const double gap=g_altTarget-b->pos.y;
            std::wostringstream landing;
            landing<<(gap>0.05?L"调整船底净空":L"正在降落")<<L" · 距停驻高度 "
                <<std::fixed<<std::setprecision(1)<<VehicleAltitude::ToMeters(fabs(gap))<<L"m";
            notice=landing.str();
        }
        else if(g_altPhase==ALT_IDLE && !g_freeNotice.empty() && g_freeFlight.mode()!=DeckDrive::DESTINATION) notice=g_freeNotice;
        else if(g_altPhase!=ALT_IDLE || !g_altNotice.empty()) notice=g_altNotice;
        else if(g_vehicleSelection.phase()==VehicleSelection::FAILED) { notice=g_driveNotice.empty()?L"导航准备失败，可点【重建导航】":g_driveNotice;color=MyGUI::Colour(1,0.57f,0.42f); }
        else if(!piloted) notice=L"按 "+g_hotkeyToggle.label+L" 或点顶部状态条接管飞艇，无需船员";
        else if(!active) notice=L"正在自动准备私有甲板与乘员，请稍候";
        else if(g_streamWaiting) notice=L"正在等待前方区域加载";
        else if(g_freeFlight.active() && g_freeFlight.mode()==DeckDrive::DESTINATION && !g_freeFlight.braking())
        {
            const double effSpeed=(std::max)(g_freeFlight.horizontalSpeed(),g_freeFlight.routeSpeed());
            const int eta=VehicleTerrainFollow::VoyageEtaSeconds(g_freeFlight.remaining(),effSpeed);
            const std::wstring etaText=VehicleTerrainFollow::FormatEta(eta);
            std::wostringstream nav;nav<<(g_freeFlight.reversing()?L"倒挡 · 距航点 ":L"巡航中 · 距航点 ")<<VehicleViewport::FormatDistance(VehicleAltitude::ToMeters(g_freeFlight.remaining()));
            if(!etaText.empty()) nav<<L" · 约 "<<etaText;
            if(g_terrainFollowAction==VehicleTerrainFollow::CLIMB && g_terrainFollowThrottled) nav<<L" · 翻山降速爬升";
            else if(g_terrainFollowAction==VehicleTerrainFollow::CLIMB) nav<<L" · 随地爬升";
            else if(g_terrainFollowAction==VehicleTerrainFollow::DESCEND) nav<<L" · 随地缓降";
            else nav<<L" · 全员自由活动";
            notice=nav.str();
        }
        else if(manualReverseNow) notice=L"手动倒挡中 · 配合左/右按汽车倒车方向转向";
        else if(manualForwardNow) notice=L"手动前进中 · 长按左右转向微调";
        else if(g_yaw.active() && !g_freeFlight.active()) notice=(g_yaw.input()>0?L"原地左转中 · 全员自由活动":(g_yaw.input()<0?L"原地右转中 · 全员自由活动":L"悬停转向中 · 全员自由活动"));
        else if(GangwayRetracting()) notice=L"正在收起舷梯……";
        else if(GangwayBusy()) notice=L"正在放下舷梯并生成路径，请保持游戏运行";
        else if(stairWalk) { notice=L"舷梯已放下 · 可右键尝试直接上下船";color=MyGUI::Colour(0.45f,0.95f,0.77f); }
        else notice=FlightMotionActive()?L"航行中 · 全员自由活动":(g_altAirborne?L"空中悬停就绪":L"已系泊 · 可直接点升空或放舷梯");
        SetText(g_driveStatus,DashboardNotice(notice));g_driveStatus->setTextColour(color);
        SetText(g_driveHelp,StationLocked()?L"停驻发电中 · 可直接点【升空】自动退出":
            (shipCmd?(g_mapReady?L"右键场景/地图设航点 · "+g_hotkeyToggle.label+L" 切队伍 · "+g_hotkeyFocus.label+L" 回船":L"右键设航点 · "+g_hotkeyToggle.label+L" 切队伍"):
            L"队伍指令 · "+g_hotkeyToggle.label+L" 操控飞艇 · "+g_hotkeyFocus.label+L" 回船"));
        PaintDashboardButtons();
        if(g_deckDiag.hasActiveAlert() && g_advDiagBtn)
        {
            const std::map<MyGUI::TextBox*,DashboardFace>::iterator afit=g_dashboardFaces.find(g_advDiagBtn);
            if(afit!=g_dashboardFaces.end())
            {
                if(afit->second.background) afit->second.background->setColour(MyGUI::Colour(0.36f,0.24f,0.07f));
                if(afit->second.label) afit->second.label->setTextColour(MyGUI::Colour(1.0f,0.88f,0.45f));
            }
        }
    }
