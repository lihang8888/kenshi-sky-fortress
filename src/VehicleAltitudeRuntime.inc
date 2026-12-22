// SPDX-License-Identifier: GPL-3.0-or-later
    bool DeckReference(Building* b,Vector& world)
    {
        DeckContext owner=NativeDeckCharacter::registry.get();
        if(!owner || owner->platform.getBuilding()!=b) return false;
        NativeDeckCharacter::Guard guard(owner->mutex);
        return FlightDeckReference(b,world);
    }
    #include "VehicleLandingRuntime.inc"
    DWORD g_altTerrainLostStamp=0;
    void CancelAltitudeFlow(bool clear)
    {
        g_altPhase=ALT_IDLE;g_altPrepareWait=0;g_altHeightWaiting=false;
        g_altTerrainLostStamp=0;
        g_altMooredAdjust=false;
        g_terrainFollowOwnsAltitude=false;
        g_landingRequest.reset();
        if(clear) {
            // A control reset or a nav rebake must not release a parked ship.
            if(!g_mooringPose.valid) ClearLandingAnchors();
            ClearBoardingCheck();g_altSurvey=VehicleAltitude::Survey();g_altUID.clear();g_altNotice.clear();g_altAirborne=false; }
    }
    void AltitudeNotice(const wchar_t* text)
    { g_altNotice=text;FreeFlightNotice(g_altNotice); }
    bool GroundLocked()
    {
        Building* b=g_target.getBuilding();
        return b && TemplateID(b)=="100005-FloatingBaseMovementLab.mod" &&
            (CurrentMooring(b) || (!g_savedMooringUID.empty() && VehicleUID(b)==g_savedMooringUID) || GangwayOpen());
    }
    bool TryInFlightAltitudeAdjust(Building* b,double requestedDeckAGL)
    {
        if(!OwnVehicle(b) || GroundLocked() || GangwayOpen() || StationLocked()) return false;
        const bool mooredNow=TemplateID(b)=="100005-FloatingBaseMovementLab.mod" && CurrentMooring(b);
        if(mooredNow) return false;
        if(!g_vehicleControl.active() || !DeckCharacterActive() || !DriverPlayable() || !g_groundReady) return false;
        if(g_altPhase!=ALT_IDLE || !FlightMotionActive() || g_freeFlight.braking() || g_freeFlight.mode()==DeckDrive::STOPPED) return false;
        Vector reference;double ground=0;bool wet=false;
        if(!DeckReference(b,reference) || !SkyReferenceGround(b,reference,ground,wet)) return false;
        double targetRootY=0;
        if(!VehicleAltitude::RootForDeckHeight(reference.y-b->pos.y,ground,requestedDeckAGL,targetRootY)) return false;
        bool clampedDescent=false;
        if(targetRootY<b->pos.y)
        {
            double minimumRoot=0;
            if(!FlightDeckMinimumRoot(b,minimumRoot)) return false;
            if(TemplateID(b)=="100005-FloatingBaseMovementLab.mod")
                minimumRoot=(std::max)(minimumRoot,ground-VehicleAltitude::SKY_BELLY_OFFSET+20.0);
            double clampedTarget=targetRootY;
            if(!VehicleAltitude::ClampDescentTarget(b->pos.y,targetRootY,minimumRoot,clampedTarget,clampedDescent))
            {
                const double curAGL=reference.y-ground;
                std::wostringstream msg;
                msg<<L"已处于最低安全净空（"<<std::fixed<<std::setprecision(1)<<VehicleAltitude::ToMeters(curAGL)<<L"m），保持航向";
                FreeFlightNotice(msg.str());
                return true;
            }
            if(clampedDescent) targetRootY=clampedTarget;
        }
        const double finalDeckAGL=targetRootY+(reference.y-b->pos.y)-ground;
        if(fabs(targetRootY-b->pos.y)<=0.25)
        {
            g_altRequested=finalDeckAGL;
            g_terrainFollowTargetAGL=VehicleTerrainFollow::ClampCruiseAGL(finalDeckAGL);
            g_terrainFollowTargetSet=true;g_terrainFollowOwnsAltitude=false;
            if(g_altitudeField) g_altitudeField->setOnlyText(MyGUI::UString(FormatStep(VehicleAltitude::ToMeters(finalDeckAGL))));
            FreeFlightNotice(L"已处于该目标高度，保持当前航向");
            return true;
        }
        if(!g_freeFlight.setAltitude(PositionOf(b),targetRootY,DeckCruise::FAST_ALTITUDE_SPEED,false,false,true))
            return false;
        g_altRequested=finalDeckAGL;
        g_terrainFollowTargetAGL=VehicleTerrainFollow::ClampCruiseAGL(finalDeckAGL);
        g_terrainFollowTargetSet=true;g_terrainFollowOwnsAltitude=false;g_collisionNotice.clear();
        if(g_altitudeField) g_altitudeField->setOnlyText(MyGUI::UString(FormatStep(VehicleAltitude::ToMeters(finalDeckAGL))));
        std::wostringstream msg;
        msg<<(targetRootY>b->pos.y?L"航行中正在调高至 ":L"航行中正在降至 ")
            <<std::fixed<<std::setprecision(0)<<VehicleAltitude::ToMeters(finalDeckAGL)<<L"m（保持航向）";
        AltitudeNotice(msg.str().c_str());
        std::ostringstream ev;ev<<"VEHICLE_INFLIGHT_ALTITUDE targetDeckAGL="<<finalDeckAGL<<" targetRootY="<<targetRootY
            <<" mode="<<g_freeFlight.mode()<<" clamped="<<(clampedDescent?1:0);Record(ev.str());
        return true;
    }
    void BeginAltitude(bool requestedHeight)
    {
        if(GangwayOpen()) { AltitudeNotice(L"请先收回舷梯，再调高或升空");return; }
        Building* targetShip=g_target.getBuilding();
        const bool mooredNow=targetShip && TemplateID(targetShip)=="100005-FloatingBaseMovementLab.mod" && CurrentMooring(targetShip);
        if(StationLocked() && !(requestedHeight && mooredNow)) { AltitudeNotice(L"请先退出停驻发电");return; }
        if(GroundLocked() && (!mooredNow || requestedHeight==false) && (requestedHeight || !CurrentMooring(targetShip)))
        { AltitudeNotice(L"平台已停驻，请等待同步后点击升空");return; }
        if(!requestedHeight) g_canyonClimbHoldTimer=0.0f;
        if(requestedHeight && TryInFlightAltitudeAdjust(targetShip,g_altRequested)) return;
        g_altMooredAdjust=(requestedHeight && mooredNow);
        if(g_altMooredAdjust)
        {
            if(g_altRequested>VehicleAltitude::MOOR_MAX_DECK_AGL)
            {
                g_altRequested=VehicleAltitude::MOOR_MAX_DECK_AGL;
                if(g_altitudeField) g_altitudeField->setOnlyText(MyGUI::UString(FormatStep(g_altRequested)));
            }
            g_preferredMoorAGL=VehicleAltitude::ClampMoorDeckAGL(g_altRequested);
        }
        g_collisionNotice.clear();ClearBoardingCheck();
        g_altPrepareWait=0;g_altPrepareStamp=GetTickCount();g_altHeightWaiting=false;
        g_landingRequest.reset();
        if(!g_vehicleControl.active() || !DeckCharacterActive() || !DriverPlayable() || !g_groundReady)
        { g_altMooredAdjust=false;AltitudeNotice(L"请先接管飞艇，等待甲板与地形就绪");return; }
        g_freeFlight.brake();g_yaw.brake();g_driveAxes=Vector();g_drivePointInput.block();
        g_altHeightRequest=requestedHeight;g_altPhase=ALT_BRAKING;g_altUID=VehicleUID(targetShip);
        AltitudeNotice(g_altMooredAdjust?L"正在准备调整系泊高度":L"正在刹停，随后检查甲板净空");Record("VEHICLE_ALTITUDE_BEGIN brakeBeforeSurvey=1");
    }
    void ToggleTakeoff(MyGUI::WidgetPtr)
    {
        if(g_altPhase!=ALT_IDLE)
        { g_pendingTakeoffAfterPrep=false;StopFreeFlight(NULL);CancelAltitudeFlow();AltitudeNotice(L"已取消起降，正在悬停");return; }
        if(g_pendingTakeoffAfterPrep)
        { g_pendingTakeoffAfterPrep=false;AltitudeNotice(L"已取消自动升空");RefreshDriver();return; }
        Building* targetShip=g_target.getBuilding();
        const bool mooredNow=OwnVehicle(targetShip) && TemplateID(targetShip)=="100005-FloatingBaseMovementLab.mod" && CurrentMooring(targetShip);
        if((mooredNow || !g_altAirborne) && (GangwayOpen() || StationLocked()))
        {
            if(!g_vehicleControl.active() || !DeckCharacterActive() || !DriverPlayable() || !g_groundReady)
            { AltitudeNotice(L"请先接管飞艇，等待甲板与地形就绪");return; }
            if(GangwayOpen() && !GangwayBusy() && GangwayCrewBlockingRetract())
            { AltitudeNotice(L"舷梯上还有队员，请等队员离开梯道后再升空");return; }
            g_pendingTakeoffAfterPrep=true;
            if(GangwayOpen() && !GangwayBusy()) ToggleGangway(NULL);
            if(StationLocked() && StationCancelRequested()) ToggleStation(NULL);
            Record("VEHICLE_TAKEOFF_CHAIN_ARMED");
            AltitudeNotice(L"正在自动收梯/退发电，完成后将自动升空…");
            RefreshDriver();
            return;
        }
        BeginAltitude(false);
    }
    void ApplyAltitude(MyGUI::WidgetPtr)
    {
        if(GangwayOpen()) { AltitudeNotice(L"请先收回舷梯，再调整高度");return; }
        Building* b=g_target.getBuilding();
        const bool mooredNow=b && TemplateID(b)=="100005-FloatingBaseMovementLab.mod" && CurrentMooring(b);
        if(StationLocked() && !mooredNow) { AltitudeNotice(L"请先退出停驻发电");return; }
        if(GroundLocked() && !mooredNow) { AltitudeNotice(L"停驻中，请先升空");return; }
        double meters=0;
        if(!g_altitudeField || !DeckDrive::Number(g_altitudeField->getOnlyText().asUTF8(),0,1000,meters))
        { AltitudeNotice(L"目标离地高度请输入 0～1000m");return; }
        double value=VehicleAltitude::FromMeters(meters);
        if(mooredNow && value>VehicleAltitude::MOOR_MAX_DECK_AGL)
        {
            value=VehicleAltitude::MOOR_MAX_DECK_AGL;
            g_altitudeField->setOnlyText(MyGUI::UString(FormatStep(VehicleAltitude::ToMeters(value))));
            AltitudeNotice(L"系泊高度上限为 65m，已自动按上限调整");
        }
        g_altRequested=value;g_canyonClimbHoldTimer=0.0f;g_terrainFollowTargetAGL=VehicleTerrainFollow::ClampCruiseAGL(value);g_terrainFollowTargetSet=true;BeginAltitude(true);
    }
    void AdjustAltitude(double delta)
    {
        if(GangwayOpen()) { AltitudeNotice(L"请先收回舷梯，再调整系泊高度");return; }
        Building* b=g_target.getBuilding();
        const bool mooredNow=b && TemplateID(b)=="100005-FloatingBaseMovementLab.mod" && CurrentMooring(b);
        if(StationLocked() && !mooredNow) { AltitudeNotice(L"请先退出停驻发电");return; }
        if(GroundLocked() && !mooredNow) { AltitudeNotice(L"停驻中，请先升空");return; }
        Vector reference;double ground=0;bool wet=false;
        if(!OwnVehicle(b) || !DeckReference(b,reference) || !SkyReferenceGround(b,reference,ground,wet))
        { AltitudeNotice(L"甲板或地面高度未就绪，暂不能调整");return; }
        const double current=(g_altPhase!=ALT_IDLE && g_altHeightRequest)?g_altRequested:
            ((!mooredNow && g_freeFlight.altitudeActive() && !g_terrainFollowOwnsAltitude)?
                (g_freeFlight.altitudeGoal()+(reference.y-b->pos.y)-ground):(reference.y-ground));
        const double cap=mooredNow?VehicleAltitude::MOOR_MAX_DECK_AGL:10000.0;
        if(mooredNow && delta>0.0 && current>=cap-0.5)
        {
            AltitudeNotice(L"已达到最高系泊高度（65m）");
            return;
        }
        if(delta<0.0) g_canyonClimbHoldTimer=0.0f;
        g_altRequested=(std::max)(0.0,(std::min)(cap,current+delta));
        g_terrainFollowTargetAGL=VehicleTerrainFollow::ClampCruiseAGL(g_altRequested);g_terrainFollowTargetSet=true;
        if(g_altitudeField) g_altitudeField->setOnlyText(MyGUI::UString(FormatStep(VehicleAltitude::ToMeters(g_altRequested))));
        std::ostringstream event;event<<"VEHICLE_HEIGHT_NUDGE delta="<<delta<<" currentDeckAGL="<<reference.y-ground<<" targetDeckAGL="<<g_altRequested<<" moored="<<(mooredNow?1:0);Record(event.str());
        BeginAltitude(true);
    }
    void AltitudeDown(MyGUI::WidgetPtr) { AdjustAltitude(-50.0); }
    void AltitudeUp(MyGUI::WidgetPtr) { AdjustAltitude(50.0); }
    void AltitudeAccept(MyGUI::EditBox*) { ApplyAltitude(NULL); }
    bool StartAltitudeGoal(Building* b,bool clampedNotice=false,bool alreadyValidated=false)
    {
        if(!alreadyValidated && !StartDeckCommand(DeckDrive::MANUAL,Vector(),0,Vector(),false,true))
        {
            if(g_startDeckBusyRetry) return false;
            CancelAltitudeFlow();return false;
        }
        const bool fast=(g_altLanding && !g_altHeightRequest && g_altTarget<b->pos.y && TemplateID(b)=="100005-FloatingBaseMovementLab.mod");
        if(!g_freeFlight.setAltitude(PositionOf(b),g_altTarget,fast?DeckCruise::LANDING_SPEED:DeckCruise::FAST_ALTITUDE_SPEED,true,fast,!fast))
        { CancelAltitudeFlow();AltitudeNotice(L"高度指令无效，保持悬停");return false; }
        if(!g_altHeightRequest && g_altitudeField)
        {
            Vector reference;double ground=0;bool wet=false;
            if(DeckReference(b,reference) && SkyReferenceGround(b,reference,ground,wet))
                g_altitudeField->setOnlyText(MyGUI::UString(FormatStep(VehicleAltitude::ToMeters(g_altTarget+reference.y-b->pos.y-ground))));
        }
        const bool skyFortress=TemplateID(b)=="100005-FloatingBaseMovementLab.mod";
        const Ogre::Aabb box=b->getAABB();
        const double hullBottomOffset=skyFortress?VehicleAltitude::SKY_BELLY_OFFSET:(ValidBounds(box)?(box.mCenter.y-box.mHalfSize.y-b->pos.y):0.0);
        double hullBottomAGL=0;bool hullKnown=false;
        { Vector reference;double ground=0;bool wet=false;if(DeckReference(b,reference) && SkyReferenceGround(b,reference,ground,wet)) { hullBottomAGL=g_altTarget+hullBottomOffset-ground;hullKnown=true; } }
        g_altPhase=ALT_MOVING;g_driveAxes=Vector();g_altTerrainLostStamp=0;
        if(!clampedNotice)
            AltitudeNotice(g_altMooredAdjust?L"正在调整系泊高度，锚索同步伸缩中":(g_altHeightRequest?L"正在调整甲板离地高度":(g_altLanding?L"正在降至低空系泊高度，准备抛锚系泊":L"正在垂直升空，持续检查上方障碍")));
        std::ostringstream event;event<<"VEHICLE_ALTITUDE_GOAL rootY="<<g_altTarget<<" landing="<<g_altLanding<<" requestedDeckAGL="<<g_altRequested
            <<" hullBottomOffset="<<hullBottomOffset<<" hullBottomAGL="<<(hullKnown?hullBottomAGL:0)<<" hullBottomKnown="<<hullKnown
            <<" points="<<g_altSurvey.checked<<" terrainRange="<<g_altSurvey.minTerrain<<':'<<g_altSurvey.maxTerrain<<" physicalGuardEveryStep=1 entryGrounded="<<(g_altLanding && g_landingRequest && g_landingRequest->verified && g_landingRequest->plan.result==LandingGeometry::ACCEPTED);Record(event.str());
        return true;
    }
    // Steam 1.0.65 uses a waterline of 100. Use the exact terrain height
    // for both decisions, without a second fast terrain lookup at the shore.
    bool SkySurface(const Vector& point,double& h,bool& wet)
    {
        if(!FlightGroundHeight(point,h) && !GroundSurface(point,h,wet)) return false;
        if(!_finite(h) || h<=-100000 || h>=100000) return false;
        wet=h<=100.0;
        return true;
    }
    bool SkyReferenceGround(Building* b,const Vector& centerRef,double& outGround,bool& outWet)
    {
        if(!GroundSurface(centerRef,outGround,outWet)) return false;
        if(b && TemplateID(b)=="100005-FloatingBaseMovementLab.mod")
        {
            const Ogre::Vector3 fwdAxis=b->getOrientation()*Ogre::Vector3::UNIT_Z;
            const Vector f(fwdAxis.x,0.0,fwdAxis.z);
            const double fl=sqrt(f.x*f.x+f.z*f.z);
            if(fl>1e-4)
            {
                const Vector fwd=f*(1.0/fl),right(fwd.z,0.0,-fwd.x);
                static const double sx[8]={-420.0,420.0,-420.0,420.0,-420.0,420.0,0.0,0.0};
                static const double sz[8]={-480.0,-480.0,480.0,480.0,0.0,0.0,-480.0,480.0};
                for(int i=0;i<8;++i)
                {
                    const Vector pt(b->pos.x+right.x*sx[i]+fwd.x*sz[i],0.0,b->pos.z+right.z*sx[i]+fwd.z*sz[i]);
                    double h=0.0;bool w=false;
                    if(GroundSurface(pt,h,w) && _finite(h) && h>outGround) outGround=h;
                }
            }
            double minRoot=0.0;
            if(FlightDeckMinimumRoot(b,minRoot))
            {
                const double bvhPeak=minRoot+(centerRef.y-b->pos.y)-LandingGeometry::FLOOR_GAP;
                if(_finite(bvhPeak) && bvhPeak>outGround) outGround=bvhPeak;
            }
        }
        return true;
    }
    bool SurroundingPeakTerrain(Building* b,double& outPeakTerrain)
    {
        outPeakTerrain=0.0;
        if(!OwnVehicle(b) || !g_groundReady) return false;
        double peak=-1e18;
        bool valid=false;
        double hCenter=0.0;bool wetCenter=false;
        if(GroundSurface(PositionOf(b),hCenter,wetCenter) && _finite(hCenter))
        { peak=hCenter;valid=true; }
        double minRoot=0.0;
        if(FlightDeckMinimumRoot(b,minRoot))
        {
            Vector ref;
            if(DeckReference(b,ref))
            {
                const double bvhPeak=minRoot+(ref.y-b->pos.y)-LandingGeometry::FLOOR_GAP;
                if(_finite(bvhPeak) && (!valid || bvhPeak>peak)) { peak=bvhPeak;valid=true; }
            }
        }
        const bool sky=TemplateID(b)=="100005-FloatingBaseMovementLab.mod";
        static const double skyRadii[2]={650.0,1200.0};
        static const double smallRadii[2]={120.0,260.0};
        const double* radii=sky?skyRadii:smallRadii;
        for(int ri=0;ri<2;++ri)
        {
            const double r=radii[ri];
            for(int ai=0;ai<12;++ai)
            {
                const double a=ai*(6.283185307179586/12.0);
                const Vector pt(b->pos.x+std::cos(a)*r,0.0,b->pos.z+std::sin(a)*r);
                double h=0.0;bool w=false;
                if(GroundSurface(pt,h,w) && _finite(h) && (!valid || h>peak))
                { peak=h;valid=true; }
            }
        }
        if(!valid) return false;
        outPeakTerrain=peak;
        return true;
    }
    double SkyBerth(Building* b,double minimumRoot)
    {
        const Ogre::Vector3 axis=b->getOrientation()*Ogre::Vector3::UNIT_Z;
        return VehicleAltitude::OutsideMinimum(PositionOf(b),atan2(axis.x,axis.z),SkySurface,VehicleAltitude::SkyMoorRoot(minimumRoot));
    }
    VehicleAltitude::MooringPlan SkyMooringPlan(Building* b,double root)
    {
        const Ogre::Vector3 axis=b->getOrientation()*Ogre::Vector3::UNIT_Z;
        const VehicleAltitude::MooringPlan plan=VehicleAltitude::PlanMooring(Vector(b->pos.x,root,b->pos.z),atan2(axis.x,axis.z),SkySurface);
        std::ostringstream ev;ev<<"VEHICLE_SKY_MOORING_PLAN rootY="<<root<<" anchored="<<plan.anchoredCount<<'/'<<VehicleAltitude::MOORING_CABLE_COUNT;
        Record(ev.str());return plan;
    }
    void UpdateAltitudeWork()
    {
        UpdateBoardingCheck();
        if(g_pendingTakeoffAfterPrep)
        {
            Building* chainShip=g_target.getBuilding();
            if(!OwnVehicle(chainShip) || !g_vehicleControl.active() || !DriverPlayable() || g_altPhase!=ALT_IDLE)
            {
                g_pendingTakeoffAfterPrep=false;
            }
            else if(GangwayOpen())
            {
                if(!GangwayBusy())
                {
                    if(GangwayCrewBlockingRetract())
                    {
                        g_pendingTakeoffAfterPrep=false;
                        AltitudeNotice(L"舷梯上还有队员，已暂停自动升空");
                        RefreshDriver();
                    }
                    else
                        ToggleGangway(NULL);
                }
                return;
            }
            else if(StationLocked())
            {
                if(StationCancelRequested()) ToggleStation(NULL);
                return;
            }
            else if(!g_sync.busy() && !g_independent.busy() && DeckCharacterActive() &&
                g_vehicleSelection.phase()==VehicleSelection::READY)
            {
                g_pendingTakeoffAfterPrep=false;
                Record("VEHICLE_TAKEOFF_CHAIN_EXEC");
                BeginAltitude(false);
                return;
            }
            else
                return;
        }
        if(!g_savedMooringUID.empty() && !g_loadRecoveryPending && !g_sync.busy())
        {
            Building* docked=g_target.getBuilding();double minRoot=0;
            if(FlightMotionActive() || g_altPhase!=ALT_IDLE) g_savedMooringUID.clear();
            else if(OwnVehicle(docked) && g_savedMooringUID==VehicleUID(docked) &&
                FlightDeckMinimumRoot(docked,minRoot) && g_groundReady)
            {
                if(docked->pos.y+0.1>=minRoot+82.0)
                {
                    SetMooringPose(docked);g_mooringPose.mooring=SkyMooringPlan(docked,docked->pos.y);g_altAirborne=false;
                    g_shipCommandMode=false;
                    if(g_vehicleControl.active()) g_vehicleControl.nativeSelection(VehicleInteraction::PEOPLE);
                    RefreshDriver();
                    Record("VEHICLE_SKY_SUPPORT_RESTORED");
                }
                else
                {
                    g_altAirborne=true;
                    AltitudeNotice(L"地形不适合原停驻高度，保持悬停，请重新降落");
                    Record("VEHICLE_SKY_SUPPORT_UNAVAILABLE");
                }
                g_savedMooringUID.clear();
            }
        }
        if(g_altPhase==ALT_IDLE) return;
        Building* b=g_target.getBuilding();
        if(!OwnVehicle(b) || VehicleUID(b)!=g_altUID || !g_vehicleControl.active() || !DriverPlayable())
        { CancelAltitudeFlow();g_freeFlight.brake();AltitudeNotice(L"起降已取消：载具或操控状态变化");return; }
        if(g_landingRequest)
        {
            const DWORD now=GetTickCount(),elapsed=now-g_landingRequest->lastUpdate;g_landingRequest->lastUpdate=now;
            if(!ou->isPaused()) g_landingRequest->activeWait+=(std::min)(elapsed,1000UL);
            if(g_altPhase!=ALT_MOVING && g_landingRequest->activeWait>30000)
            { CancelAltitudeFlow();AltitudeNotice(L"降落检查超时，保持悬停，请反馈日志");Record("VEHICLE_LANDING_TIMEOUT activeWaitMs=30000");return; }
        }
        const DWORD prepareNow=GetTickCount(),prepareElapsed=prepareNow-g_altPrepareStamp;g_altPrepareStamp=prepareNow;
        if(ou->isPaused()) return;
        if(g_altPhase!=ALT_MOVING)
        {
            g_altPrepareWait+=(std::min)(prepareElapsed,1000UL);
            if(g_altPrepareWait>30000) { CancelAltitudeFlow();AltitudeNotice(L"高度检查超时，保持当前高度，请反馈日志");Record("VEHICLE_ALTITUDE_PREPARE_TIMEOUT");return; }
        }
        if(g_altPhase==ALT_LANDING_TERRAIN || g_altPhase==ALT_LANDING_PLAN)
        {
            DeckContext owner=NativeDeckCharacter::registry.get();
            if(!g_landingRequest || !owner || owner!=g_landingRequest->owner || !g_landingRequest->same(b,false))
            { CancelAltitudeFlow();AltitudeNotice(L"飞艇状态已改变，降落检查取消");return; }
            NativeDeckCharacter::Guard guard(owner->mutex);
            if(!ou->physics || !ou->physics->queuesAreClearMT() || !ou->navmesh || ou->navmesh->isGenerating()) return;
            NativePlatformMotion::Lock physics;
            if(!g_landingRequest->capture.unchanged())
            { CancelAltitudeFlow();AltitudeNotice(L"地形状态已变化，保持悬停");return; }
            if(g_altPhase==ALT_LANDING_TERRAIN)
            {
                g_landingRequest->capture.advance();
                if(!g_landingRequest->capture.done()) return;
                g_landingRequest->planner.begin(g_landingRequest->deck,g_landingRequest->capture.terrain,g_landingRequest->start.y);
                g_altPhase=ALT_LANDING_PLAN;AltitudeNotice(L"正在检查梯口接地与甲板完整净空");return;
            }
            g_landingRequest->planner.advance();if(!g_landingRequest->planner.done()) return;
            g_landingRequest->plan=g_landingRequest->planner.result();
            if(g_landingRequest->plan.result!=LandingGeometry::ACCEPTED && g_landingRequest->plan.result!=LandingGeometry::SAFE_MOORING)
            {
                const LandingGeometry::Rejection reason=g_landingRequest->plan.result;
                std::ostringstream event;event<<"VEHICLE_LANDING_REJECT reason="<<reason<<" triangles="<<g_landingRequest->capture.count()
                    <<" floors="<<g_landingRequest->deck.floors.size()<<" entryCandidates="<<g_landingRequest->deck.entries.size()
                    <<" minimumRoot="<<g_landingRequest->plan.minimumRoot<<" triangleTests="<<g_landingRequest->plan.triangleTests;Record(event.str());
                CancelAltitudeFlow();AltitudeNotice(L"主甲板下方地形不完整，保持高度，请换点重试");return;
            }
            if(g_landingRequest->plan.result==LandingGeometry::SAFE_MOORING && g_altSurvey.water)
            { CancelAltitudeFlow();AltitudeNotice(L"水域暂不支持接地停泊，可调整高度悬停");return; }
            if(g_landingRequest->plan.rootY>b->pos.y+0.05)
            { CancelAltitudeFlow();AltitudeNotice(L"甲板已低于此处安全高度，请先升高再降落");return; }
            if(g_landingRequest->plan.result==LandingGeometry::ACCEPTED && !VerifyLandingEntry(*g_landingRequest))
            {
                g_landingRequest->planner.excludeEntry(g_landingRequest->plan.entry);
                Record("VEHICLE_LANDING_ENTRY_REJECT nativePathOrDryGround=0 tryingRemainingEntries=1");return;
            }
            g_landingRequest->verified=true;g_altTarget=g_landingRequest->plan.rootY;
            std::ostringstream event;event<<"VEHICLE_LANDING_PLAN entry="<<g_landingRequest->plan.entry<<" rootY="<<g_altTarget
                <<" safeMooring="<<(g_landingRequest->plan.result==LandingGeometry::SAFE_MOORING)<<" stairFailure="<<g_landingRequest->plan.boardingFailure
                <<" entryGap="<<g_landingRequest->plan.entryGap<<" nativePrivateBidirectionalPath="<<(g_landingRequest->plan.result==LandingGeometry::ACCEPTED)<<" terrainTriangles="<<g_landingRequest->capture.count()
                <<" mainDeckTriangles="<<g_landingRequest->deck.floors.size()<<" triangleTests="<<g_landingRequest->plan.triangleTests<<" supportLegsMayEmbed=1 publicBoardingPending="<<(g_landingRequest->plan.result==LandingGeometry::ACCEPTED);Record(event.str());
            StartAltitudeGoal(b);return;
        }
        if(g_altPhase==ALT_MOVING)
        {
            if(!ou || !ou->physics || !ou->physics->queuesAreClearMT()) return;
            if(g_altLanding && !g_altHeightRequest && !g_landingRequest && g_freeFlight.altitudeActive())
            {
                double minimum=0;
                if(FlightDeckMinimumRoot(b,minimum))
                {
                    g_altTerrainLostStamp=0;
                    if(VehicleAltitude::SkyMoorRoot(minimum)>g_altTarget+0.5)
                    {
                        CancelAltitudeFlow();g_freeFlight.brake();AltitudeNotice(L"降落地形已变化，保持悬停");
                        std::ostringstream ev;ev<<"VEHICLE_LANDING_ABORT reason=terrain_higher minMoor="<<VehicleAltitude::SkyMoorRoot(minimum)<<" target="<<g_altTarget;Record(ev.str());
                        return;
                    }
                }
                else
                {
                    const DWORD now=GetTickCount();
                    if(!g_altTerrainLostStamp) g_altTerrainLostStamp=now;
                    if(static_cast<DWORD>(now-g_altTerrainLostStamp)>=3000UL)
                    {
                        CancelAltitudeFlow();g_freeFlight.brake();AltitudeNotice(L"降落地形已变化，保持悬停");
                        Record("VEHICLE_LANDING_ABORT reason=terrain_unavailable_timeout");
                        return;
                    }
                }
            }
            if(!g_freeFlight.altitudeActive())
            {
                if(fabs(b->pos.y-g_altTarget)>0.05) { CancelAltitudeFlow();AltitudeNotice(L"起降已中止，保持当前高度");return; }
                if(g_altMooredAdjust)
                {
                    g_altPhase=ALT_IDLE;g_altMooredAdjust=false;g_altAirborne=false;g_altTerrainLostStamp=0;
                    const VehicleAltitude::MooringPlan mooring=SkyMooringPlan(b,b->pos.y);
                    SetMooringPose(b);g_mooringPose.mooring=mooring;
                    g_shipCommandMode=false;
                    if(g_vehicleControl.active()) g_vehicleControl.nativeSelection(VehicleInteraction::PEOPLE);
                    RefreshDriver();
                    Vector ref;double ground=0;bool wet=false;
                    if(DeckReference(b,ref) && SkyReferenceGround(b,ref,ground,wet))
                        g_preferredMoorAGL=VehicleAltitude::ClampMoorDeckAGL(ref.y-ground);
                    std::ostringstream ev;ev<<"VEHICLE_SKY_MOORED root="<<b->pos<<" cables="<<mooring.anchoredCount<<" moorAGL="<<g_preferredMoorAGL;Record(ev.str());
                    std::wostringstream msg;
                    msg<<L"系泊高度已调至 "<<std::fixed<<std::setprecision(1)<<VehicleAltitude::ToMeters(g_preferredMoorAGL)<<L"m · ";
                    if(mooring.anchoredCount>0) msg<<mooring.anchoredCount<<L"/4 锚索固定";
                    else msg<<L"可放下舷梯";
                    AltitudeNotice(msg.str().c_str());
                    return;
                }
                if(g_altLanding && !g_altHeightRequest)
                {
                    if(TemplateID(b)!="100005-FloatingBaseMovementLab.mod") { FinishLanding(b);return; }
                    double minimum=0;
                    if(!FlightDeckMinimumRoot(b,minimum))
                    {
                        const DWORD now=GetTickCount();
                        if(!g_altTerrainLostStamp) g_altTerrainLostStamp=now;
                        if(static_cast<DWORD>(now-g_altTerrainLostStamp)<3000UL) return;
                        g_altPhase=ALT_IDLE;g_altAirborne=true;g_altTerrainLostStamp=0;
                        AltitudeNotice(L"降落地形已变化，保持悬停，请重新检查");
                        Record("VEHICLE_LANDING_ABORT reason=arrival_terrain_unavailable_timeout");
                        return;
                    }
                    g_altTerrainLostStamp=0;
                    g_altPhase=ALT_IDLE;g_altAirborne=false;
                    if(VehicleAltitude::SkyMoorRoot(minimum)>b->pos.y+0.5)
                    { g_altAirborne=true;AltitudeNotice(L"降落地形已变化，保持悬停，请重新检查");return; }
                    const VehicleAltitude::MooringPlan mooring=SkyMooringPlan(b,b->pos.y);
                    SetMooringPose(b);g_mooringPose.mooring=mooring;
                    g_shipCommandMode=false;
                    if(g_vehicleControl.active()) g_vehicleControl.nativeSelection(VehicleInteraction::PEOPLE);
                    RefreshDriver();
                    std::ostringstream ev;ev<<"VEHICLE_SKY_MOORED root="<<b->pos<<" cables="<<mooring.anchoredCount;Record(ev.str());
                    std::wostringstream msg;
                    if(mooring.anchoredCount>0) msg<<L"已系泊停稳 · "<<mooring.anchoredCount<<L"/4 锚索固定 · 可放下舷梯";
                    else msg<<L"已低空系泊停稳 · 可放下舷梯";
                    AltitudeNotice(msg.str().c_str());
                    return;
                }
                double gap=0,minimum=0;const bool entryKnown=CurrentBoardingGap(b,gap);
                if(!g_altHeightRequest && !g_altLanding) g_altAirborne=true;
                else if(FlightDeckMinimumRoot(b,minimum)) g_altAirborne=VehicleAltitude::LandingRequested(false,false,entryKnown,gap,b->pos.y,minimum);
                g_altPhase=ALT_IDLE;g_altPrepareWait=0;g_altHeightWaiting=false;
                AltitudeNotice(g_altHeightRequest?L"已到达目标高度，保持悬停":(g_altLanding?L"已到安全停泊高度；请确认上下船通道":L"已升空，保持悬停"));
                Record("VEHICLE_ALTITUDE_END targetReached=1 boardingNotCertified=1");
            }
            return;
        }
        if(g_altPhase==ALT_BRAKING)
        {
            if(FlightMotionActive()) return;
            if(!ou->physics || !ou->physics->queuesAreClearMT() || !ou->navmesh || ou->navmesh->isGenerating()) return;
            if(!StartDeckCommand(DeckDrive::MANUAL,Vector(),0,Vector(),false,true))
            {
                if(g_startDeckBusyRetry) return;
                CancelAltitudeFlow();AltitudeNotice(L"起降检查未通过，请反馈日志");return;
            }
            DeckContext owner=NativeDeckCharacter::registry.get();if(!owner) { CancelAltitudeFlow();return; }
            NativeDeckCharacter::Guard guard(owner->mutex);NativePlatformMotion::Lock physicsLock;
            NativePlatformMotion::Snapshot own;own.capture(b,owner->api.base);
            std::vector<Building*> children;GetCachedDeckChildBuildings(b,owner->api.base,children,false);
            for(size_t ci=0;ci<children.size();++ci) own.captureAdditional(children[ci],owner->api.base,NULL);
            NativeVehicleCollision::proxies.update(b,own,TemplateID(b)=="100005-FloatingBaseMovementLab.mod");
            g_altPlanRoot=PositionOf(b);g_altPlanRotation=b->getOrientation();
            // Foundations and stairs are not ground-clearance prerequisites.
            // Only the real main deck and actual obstacles can gate altitude.
            g_altSurvey=VehicleAltitude::Survey();
            g_altPhase=ALT_SAMPLING;AltitudeNotice(L"正在检查主甲板下方地形与净空");
        }
        if(g_altPhase!=ALT_SAMPLING) return;
        if(!DeckCharacterPolicy::SamePlatformPose(g_altPlanRoot,PositionOf(b)) || fabs(g_altPlanRotation.Dot(b->getOrientation()))<0.999999f)
        { CancelAltitudeFlow();AltitudeNotice(L"飞艇位置已改变，起降检查取消");return; }
        Vector reference;double ground=0;bool wet=false;
        const bool deckKnown=DeckReference(b,reference),groundKnown=deckKnown && SkyReferenceGround(b,reference,ground,wet);
        if(!deckKnown || !groundKnown)
        {
            if(!g_altHeightWaiting)
            {
                g_altHeightWaiting=true;AltitudeNotice(L"正在准备主甲板及真实地面高度，指令已保留");
                std::ostringstream event;event<<"VEHICLE_ALTITUDE_REFERENCE_WAIT deckKnown="<<deckKnown<<" groundKnown="<<groundKnown
                    <<" skyCenter="<<(TemplateID(b)=="100005-FloatingBaseMovementLab.mod");Record(event.str());
            }
            return;
        }
        g_altSurvey.water=wet;g_altSurvey.minTerrain=g_altSurvey.maxTerrain=ground;g_altSurvey.checked=1;
        double minimumRoot=0;
        if(!g_altHeightRequest)
        {
            if(!FlightDeckMinimumRoot(b,minimumRoot))
            {
                if(!g_altHeightWaiting) { g_altHeightWaiting=true;AltitudeNotice(L"正在准备甲板净空，高度指令已保留");Record("VEHICLE_ALTITUDE_WAIT_TERRAIN retainedRequest=1"); }
                return;
            }
            if(TemplateID(b)=="100005-FloatingBaseMovementLab.mod")
            {
                g_altLanding=!CurrentMooring(b);
                const double minBerth=(std::max)(SkyBerth(b,minimumRoot),ground-VehicleAltitude::SKY_BELLY_OFFSET+20.0);
                const double deckOff=reference.y-b->pos.y;
                const double curDeckAGL=reference.y-ground;
                if(g_altLanding)
                {
                    const double safeMoorRoot=(std::max)(minBerth,ground+VehicleAltitude::MOOR_MIN_DECK_AGL-deckOff);
                    const double prefRoot=ground+VehicleAltitude::ClampMoorDeckAGL(g_preferredMoorAGL)-deckOff;
                    const double maxRoot=(std::max)(safeMoorRoot,ground+VehicleAltitude::MOOR_MAX_DECK_AGL-deckOff);
                    const double targetRoot=(std::max)(safeMoorRoot,(std::min)(maxRoot,prefRoot));
                    if(b->pos.y<=safeMoorRoot+1.0 || fabs(b->pos.y-targetRoot)<=2.0)
                    {
                        g_preferredMoorAGL=VehicleAltitude::ClampMoorDeckAGL(curDeckAGL);
                        g_altPhase=ALT_IDLE;g_altAirborne=false;
                        const VehicleAltitude::MooringPlan mooring=SkyMooringPlan(b,b->pos.y);
                        SetMooringPose(b);g_mooringPose.mooring=mooring;
                        g_shipCommandMode=false;
                        if(g_vehicleControl.active()) g_vehicleControl.nativeSelection(VehicleInteraction::PEOPLE);
                        RefreshDriver();
                        std::ostringstream ev;ev<<"VEHICLE_SKY_MOORED root="<<b->pos<<" cables="<<mooring.anchoredCount<<" immediate=1 moorAGL="<<g_preferredMoorAGL;Record(ev.str());
                        std::wostringstream msg;
                        if(mooring.anchoredCount>0) msg<<L"已系泊停稳 · "<<mooring.anchoredCount<<L"/4 锚索固定 · 可放下舷梯";
                        else msg<<L"已低空系泊停稳 · 可放下舷梯";
                        AltitudeNotice(msg.str().c_str());
                        return;
                    }
                    g_altTarget=targetRoot;
                }
                else
                {
                    const double minAirRoot=(std::max)(minBerth,ground-VehicleAltitude::SKY_BELLY_OFFSET+VehicleAltitude::HULL_TAKEOFF_GAP);
                    g_altTarget=(std::max)(minAirRoot,static_cast<double>(b->pos.y)+VehicleAltitude::TAKEOFF_GAP);
                }
                if(StartAltitudeGoal(b,false,true) && !g_altLanding) ClearLandingAnchors();
                return;
            }
            double entryGap=0;const bool entryKnown=CurrentBoardingGap(b,entryGap);
            g_altLanding=
                VehicleAltitude::LandingRequested(CurrentMooring(b),g_altAirborne,entryKnown,entryGap,b->pos.y,minimumRoot);
            Record(entryKnown?"VEHICLE_ALTITUDE_REFERENCE mainDeckRequired=1 stairOptional=1 entryKnown=1":"VEHICLE_ALTITUDE_REFERENCE mainDeckRequired=1 stairOptional=1 entryKnown=0");
        }
        if(g_altLanding && !g_altHeightRequest)
        {
            if(!NativeTerrainQuery::ready) NativeTerrainQuery::Install(MatchesCode,ReadableSpan,Record);
            if(!NativeTerrainQuery::ready) { CancelAltitudeFlow();AltitudeNotice(L"降落地形接口未就绪，请反馈日志");return; }
            DeckContext owner=NativeDeckCharacter::registry.get();if(!owner) { CancelAltitudeFlow();return; }
            NativeDeckCharacter::Guard guard(owner->mutex);NativePlatformMotion::Lock physics;
            g_landingRequest.reset(new LandingRequest(owner,b));g_landingRequest->capture.begin(g_landingRequest->deck.bounds);
            g_altPhase=ALT_LANDING_TERRAIN;AltitudeNotice(L"正在检查梯口及下方真实地形");Record("VEHICLE_LANDING_BEGIN exactTerrainTriangles=1 mainDeckClearance=1 stairEntrySeparate=1 fixedVerticalRate=12");return;
        }
        bool clampedDescent=false;
        if(g_altHeightRequest && g_altMooredAdjust)
        {
            if(!FlightDeckMinimumRoot(b,minimumRoot))
            {
                if(!g_altHeightWaiting) { g_altHeightWaiting=true;AltitudeNotice(L"正在准备甲板净空，高度指令已保留");Record("VEHICLE_ALTITUDE_WAIT_TERRAIN retainedRequest=1"); }
                return;
            }
            const double minBerth=(std::max)(SkyBerth(b,minimumRoot),ground-VehicleAltitude::SKY_BELLY_OFFSET+20.0);
            const double deckOff=reference.y-b->pos.y;
            const double safeMoorRoot=(std::max)(minBerth,ground+VehicleAltitude::MOOR_MIN_DECK_AGL-deckOff);
            const double maxRoot=(std::max)(safeMoorRoot,ground+VehicleAltitude::MOOR_MAX_DECK_AGL-deckOff);
            const double clampedDeck=VehicleAltitude::ClampMoorDeckAGL(g_altRequested);
            if(!VehicleAltitude::RootForDeckHeight(deckOff,ground,clampedDeck,g_altTarget))
            { CancelAltitudeFlow();AltitudeNotice(L"无法确定系泊高度");return; }
            if(g_altTarget<safeMoorRoot) { g_altTarget=safeMoorRoot;clampedDescent=true; }
            if(g_altTarget>maxRoot) { g_altTarget=maxRoot;clampedDescent=true; }
            if(clampedDescent)
            {
                const double finalAGL=g_altTarget+deckOff-ground;
                g_preferredMoorAGL=VehicleAltitude::ClampMoorDeckAGL(finalAGL);
                if(g_altitudeField) g_altitudeField->setOnlyText(MyGUI::UString(FormatStep(VehicleAltitude::ToMeters(finalAGL))));
                AltitudeNotice(L"系泊高度已自动限制在安全范围（最高 65m）");
            }
            if(fabs(g_altTarget-b->pos.y)<=0.15)
            {
                g_altPhase=ALT_IDLE;g_altMooredAdjust=false;g_altAirborne=false;
                g_mooringPose.mooring=SkyMooringPlan(b,b->pos.y);SetMooringPose(b);
                if(clampedDescent)
                {
                    std::wostringstream msg;
                    msg<<L"已达安全系泊高度极限（"<<std::fixed<<std::setprecision(1)<<VehicleAltitude::ToMeters(g_altTarget+deckOff-ground)<<L"m）";
                    AltitudeNotice(msg.str().c_str());
                }
                else
                    AltitudeNotice(L"已处于该系泊高度");
                return;
            }
            StartAltitudeGoal(b,clampedDescent,true);return;
        }
        if(g_altHeightRequest)
        {
            if(!VehicleAltitude::RootForDeckHeight(reference.y-b->pos.y,ground,g_altRequested,g_altTarget))
            { CancelAltitudeFlow();AltitudeNotice(L"无法确定甲板及正下方地面高度");return; }
            // Moving upward cannot reduce current terrain clearance. Keep
            // uncached per-step obstacle/roof guards, but do not require a
            // completed downward terrain survey to escape upward.
            if(g_altTarget>=b->pos.y) { StartAltitudeGoal(b,false,true);return; }
            if(!FlightDeckMinimumRoot(b,minimumRoot))
            {
                if(!g_altHeightWaiting) { g_altHeightWaiting=true;AltitudeNotice(L"正在准备甲板净空，高度指令已保留");Record("VEHICLE_ALTITUDE_WAIT_TERRAIN retainedRequest=1"); }
                return;
            }
            double clampedTarget=g_altTarget;
            if(!VehicleAltitude::ClampDescentTarget(b->pos.y,g_altTarget,minimumRoot,clampedTarget,clampedDescent))
            {
                CancelAltitudeFlow();
                const double minDeckAGL=minimumRoot+(reference.y-b->pos.y)-ground;
                std::wostringstream message;
                message<<L"已处于此处最低安全高度（受周边地形限制，甲板最低离地 "<<std::fixed<<std::setprecision(1)<<VehicleAltitude::ToMeters(minDeckAGL)<<L"m）";
                g_altNotice=message.str();FreeFlightNotice(g_altNotice);
                std::ostringstream ev;ev<<"VEHICLE_ALTITUDE_TOO_LOW requestedRoot="<<g_altTarget<<" currentRoot="<<b->pos.y
                    <<" minimumRoot="<<minimumRoot<<" minDeckAGL="<<minDeckAGL;Record(ev.str());
                return;
            }
            if(clampedDescent)
            {
                g_altTarget=clampedTarget;
                const double clampedDeckAGL=g_altTarget+(reference.y-b->pos.y)-ground;
                if(g_altitudeField) g_altitudeField->setOnlyText(MyGUI::UString(FormatStep(VehicleAltitude::ToMeters(clampedDeckAGL))));
                g_terrainFollowTargetAGL=VehicleTerrainFollow::ClampCruiseAGL(clampedDeckAGL);
                g_terrainFollowTargetSet=true;
                std::ostringstream ev;ev<<"VEHICLE_ALTITUDE_CLAMPED requestedDeckAGL="<<g_altRequested
                    <<" clampedRoot="<<g_altTarget<<" clampedDeckAGL="<<clampedDeckAGL<<" currentRoot="<<b->pos.y;Record(ev.str());
                AltitudeNotice(L"下方地形起伏：正自动安全降至最低可行净空");
            }
        }
        else
        {
            const bool skyFortress=TemplateID(b)=="100005-FloatingBaseMovementLab.mod";
            const Ogre::Aabb box=b->getAABB();
            const double hullBottomOffset=skyFortress?VehicleAltitude::SKY_BELLY_OFFSET:(ValidBounds(box)?(box.mCenter.y-box.mHalfSize.y-b->pos.y):(reference.y-b->pos.y));
            if(!VehicleAltitude::TakeoffRootWithHullBottom(b->pos.y,minimumRoot,hullBottomOffset,ground,g_altTarget))
            { CancelAltitudeFlow();AltitudeNotice(L"无法确定安全升空高度");return; }
        }
        StartAltitudeGoal(b,clampedDescent,true);
    }
    void UpdateAltitude()
    {
        try { UpdateAltitudeWork(); }
        catch(const std::exception& error)
        {
            CancelAltitudeFlow();g_freeFlight.brake();g_yaw.brake();ClearBoardingCheck();
            AltitudeNotice(L"起降检查异常，已保持当前高度，请反馈日志");Record(std::string("VEHICLE_LANDING_ERROR ")+error.what());
        }
    }
