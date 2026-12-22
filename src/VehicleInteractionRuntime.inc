// SPDX-License-Identifier: GPL-3.0-or-later
// Main-thread adapter. Native callbacks keep the existing character order path.
    bool VehicleWorldInput()
    {
        MyGUI::InputManager* input=MyGUI::InputManager::getInstancePtr();
        if(!DriverPlayable() || !input || input->isModalAny() || input->getMouseFocusWidget()) return false;
        MyGUI::Widget* focus=input->getKeyFocusWidget();
        MyGUI::EditBox* edit=focus?focus->castType<MyGUI::EditBox>(false):NULL;
        return !edit || edit->getEditReadOnly();
    }

    void EnterVehicleControls(MyGUI::WidgetPtr)
    {
        Building* b=g_target.getBuilding();
        if(!g_interactionReady || !OwnVehicle(b) || g_vehicleSelection.phase()!=VehicleSelection::READY)
        { FreeFlightNotice(L"请等待载具与输入接口准备完成。");return; }
        if(g_vehicleControl.active() && g_vehicleControl.vehicle()==VehicleUID(b)) g_vehicleControl.vehicleFocus();
        else { g_vehicleControl.enter(VehicleUID(b),key && key->mRight);g_drivePointInput.clear(); }
        MyGUI::InputManager* input=MyGUI::InputManager::getInstancePtr();if(input) input->resetKeyFocusWidget();
        g_driveNotice.clear();g_driveVisible=true;
        Record("VEHICLE_INPUT_FOCUS vehicle="+VehicleUID(b)+" receiver=vehicle");
    }

    void ExitVehicleControls(MyGUI::WidgetPtr)
    {
        g_vehicleControl.leave();g_drivePointInput.block();g_cameraAnchor=g_cameraFollow=g_cameraAutoRear=false;g_cameraRequest=0;g_cameraFollowOffset=Vector();
        g_driveAxes=Vector();g_freeFlight.brake();g_yaw.brake();
        FreeFlightNotice(L"已退出操控，正在刹停；甲板导航保留，人物可继续行走。");
        Record("VEHICLE_CONTROL_EXIT: input released; private deck retained");
    }

    void ToggleVehicleControls(MyGUI::WidgetPtr)
    {
        if(g_vehicleControl.active()) ExitVehicleControls(NULL);
        else if(g_vehicleSelection.phase()==VehicleSelection::FAILED || g_vehicleSelection.phase()==VehicleSelection::PARKED)
            VehicleParkOrRetry(NULL);
        else EnterVehicleControls(NULL);
    }

    void FocusVehicleControls(MyGUI::WidgetPtr)
    {
        if(!g_vehicleControl.active()) EnterVehicleControls(NULL);
        else
        {
            g_vehicleControl.vehicleFocus();
            Record("VEHICLE_INPUT_FOCUS receiver=vehicle explicit_panel_or_marker=1");
        }
    }

    void PickVehicleMarker(MyGUI::WidgetPtr sender)
    {
        for(int i=0;i<32;++i) if(sender==g_fleetMarkers[i])
        {
            Building* b=ListedVehicle(g_fleetMarkerUID[i]);if(!b || !DriverPlayable()) return;
            if(g_vehicleControl.active() && g_vehicleControl.vehicle()==VehicleUID(b))
            {
                if(g_vehicleControl.driving())
                {
                    g_yaw.brake();g_vehicleControl.nativeSelection(VehicleInteraction::OBJECTS);
                    Record("VEHICLE_MARKER_FOCUS active=0 existingVoyageRetained=1");
                }
                else FocusVehicleControls(NULL);
            }
            else
            {
                // A named scene badge is an explicit ship selection, unlike
                // ordinary building/person selection. The old deck still goes
                // through the existing single-world handoff before rebinding.
                if(g_vehicleControl.active()) ExitVehicleControls(NULL);
                RequestVehicle(b);
            }
            g_markerTextTime=1;return;
        }
    }

    void (*g_objectSelectedOriginal)(PlayerInterface*,RootObject*,bool)=NULL;
    void ObjectSelectedHook(PlayerInterface* self,RootObject* object,bool selected)
    {
        g_objectSelectedOriginal(self,object,selected);
        if(!g_interactionReady || !selected || !object || !g_vehicleControl.active() || !DriverPlayable()) return;
        if(ShipCommandActive()) return;
        try
        {
            const hand h=object->getHandle();
            const VehicleInteraction::Focus next=TargetKey(h)==TargetKey(g_target)?VehicleInteraction::VEHICLE:
                (h.getCharacter()?VehicleInteraction::PEOPLE:VehicleInteraction::OBJECTS);
            if(next==g_vehicleControl.focus()) return;
            g_vehicleControl.nativeSelection(next);
            // Selection affects future clicks only. Already-accepted platform
            // intent (including a bounded pending goal) continues unchanged.
            std::ostringstream event;event<<"VEHICLE_INPUT_FOCUS receiver="<<next<<" ordinary="<<h.index<<':'<<h.serial;
            Record(event.str());
        }
        catch(const std::exception& e) { Record(std::string("VEHICLE_SELECTION_ERROR: ")+e.what()); }
    }

    struct NativeRightMask
    {
        InputHandler* input;
        bool held,previous,down,up;
        NativeRightMask(InputHandler* p) : input(p),held(p->mRight),previous(p->lastMRight),down(p->mRDown),up(p->mRUp)
        { input->mRight=input->lastMRight=input->mRDown=input->mRUp=false; }
        ~NativeRightMask()
        { input->mRight=held;input->lastMRight=previous;input->mRDown=down;input->mRUp=up; }
    private: NativeRightMask(const NativeRightMask&);NativeRightMask& operator=(const NativeRightMask&);
    };

    void (*g_playerUpdateOriginal)(PlayerInterface*)=NULL;
    void PlayerUpdateHook(PlayerInterface* self)
    {
        bool consume=false;g_vehicleRightConsumed=false;
        try
        {
            if(g_interactionReady && key)
            {
                const bool buildingNow=InBuildPreviewMode();
                const bool shipCmd=ShipCommandActive();
                const bool world=!buildingNow && VehicleWorldInput() && !key->mLeft && shipCmd && !GroundLocked() && !StationLocked();
                const bool ready=DeckCharacterActive() && g_vehicleSelection.phase()==VehicleSelection::READY &&
                    !g_loadRecoveryPending && !g_sync.busy();
                const VehicleInteraction::RightAction action=g_vehicleControl.right(key->mRight,key->mRDown,key->mRUp,world,ready);
                if(action.consume) consume=true;
                g_vehicleRightConsumed=consume;
                if(action.waypoint && GroundLocked()) FreeFlightNotice(L"已停驻，请先点击升空");
                else if(action.waypoint && !StationLocked() && g_altPhase==ALT_IDLE)
                {
                    physHit hit(true,true,0);
                    const Ogre::Ray ray=UtilityT::getMouseRay();
                    // Combine general PhysX rayTrace (structures/loaded terrain) with Ogre
                    // Terrain::intersect so distant clicks always land on the real ground/water surface.
                    UtilityT::rayTrace(hit,ray,0xFFFFDE7FU);
                    Building* b=g_target.getBuilding();
                    const bool physOk=hit.hit && !hit._traceWasAborted;
                    Vector physPt;
                    if(physOk) physPt=Vector(hit.position.x,hit.position.y,hit.position.z);
                    Vector terrPt;
                    const bool terrOk=RaycastVisualTerrain(ray,terrPt);
                    const Ogre::Vector3 origin=ray.getOrigin(),axis=ray.getDirection();
                    const Vector originV(origin.x,origin.y,origin.z),axisV(axis.x,axis.y,axis.z);
                    bool surface=physOk || terrOk;
                    Vector point;
                    if(physOk && terrOk)
                    {
                        const double dPhysSq=(physPt-originV).dot(physPt-originV);
                        const double dTerrSq=(terrPt-originV).dot(terrPt-originV);
                        point=(dPhysSq<=dTerrSq)?physPt:terrPt;
                    }
                    else if(physOk) point=physPt;
                    else if(terrOk) point=terrPt;
                    if(surface)
                        point=VehicleViewport::ClampHitToWaterPlane(originV,axisV,point,100.0);
                    bool found=surface;
                    if(!surface && b)
                        found=DeckCruise::FlightPlanePoint(originV,axisV,b->pos.y,point);
                    Vector groundAnchor=point;
                    bool hasGroundAnchor=surface;
                    if(!hasGroundAnchor && found)
                    {
                        double gy=0.0;
                        if(ResolveWaypointGroundY(point.x,point.z,gy))
                        {
                            groundAnchor=Vector(point.x,gy,point.z);
                            hasGroundAnchor=true;
                        }
                    }
                    Vector goal,direction;double distance=0;
                    const bool valid=found && b && DeckCruise::Waypoint(PositionOf(b),point,goal,direction,distance);
                    if(valid)
                    {
                        g_drivePointInput.offer(goal);
                        g_waypointGroundPos=groundAnchor;
                        g_waypointHasSurface=hasGroundAnchor;
                        g_waypointSetStamp=GetTickCount();
                        g_waypointCaptionDirty=true;
                        g_waypointPreviewGoal=goal;
                        g_waypointPreviewActive=true;
                    }
                    else FreeFlightNotice(found?L"航点须在2000m以内且不能与当前位置重合，原航行继续。":L"此方向无法确定航点，请把鼠标稍向下移；原航行继续。");
                    if(valid && !hasGroundAnchor) FreeFlightNotice(L"远处表面尚未加载，已在当前航高平面设定航点。");
                    std::ostringstream event;event<<"VEHICLE_WORLD_POINT accepted="<<valid<<" surface="<<hasGroundAnchor
                        <<" phys="<<(physOk?1:0)<<" terr="<<(terrOk?1:0)
                        <<" range="<<distance<<" point=("<<point.x<<','<<point.z<<") groundY="<<groundAnchor.y
                        <<" maxRange="<<DeckCruise::MAX_WAYPOINT;Record(event.str());
                }
            }
        }
        catch(const std::exception& e)
        {
            // An owned vehicle gesture remains consumed on failure; do not
            // turn a failed ship click into a character interaction.
            Record(std::string("VEHICLE_WORLD_INPUT_ERROR: ")+e.what());
        }
        if(consume && key) { NativeRightMask mask(key);g_playerUpdateOriginal(self); }
        else g_playerUpdateOriginal(self);
    }

    bool FindFreeCameraShip(const Ogre::Vector3& worldPos,Building*& outShip,VehicleFreeCamera::ShipFootprint& outFootprint)
    {
        outShip=NULL;
        if(!InGame()) return false;
        Building* controlled=g_target.getBuilding();
        double bestDistSq=1e30;
        std::vector<Building*> candidates;
        if(OwnVehicle(controlled) && controlled->isPhysical()) candidates.push_back(controlled);
        for(std::map<std::string,hand>::const_iterator it=g_vehicles.begin();it!=g_vehicles.end();++it)
        {
            Building* b=it->second.getBuilding();
            if(b && b!=controlled && OwnVehicle(b) && b->isPhysical()) candidates.push_back(b);
        }
        for(size_t i=0;i<candidates.size();++i)
        {
            Building* b=candidates[i];
            const double dx=worldPos.x-b->pos.x,dz=worldPos.z-b->pos.z;
            const double d2=dx*dx+dz*dz;
            if(!outShip || d2<bestDistSq) { outShip=b;bestDistSq=d2; }
        }
        if(!outShip) return false;
        float deckTopY=outShip->pos.y+16.0f;
        ComputeVehicleDeckTopY(outShip,worldPos,deckTopY);
        const Ogre::Vector3 fwd=outShip->getOrientation()*Ogre::Vector3::UNIT_Z;
        const double yawRad=std::atan2(static_cast<double>(fwd.x),static_cast<double>(fwd.z));
        const std::string tmpl=TemplateID(outShip);
        const bool isSky=(tmpl=="100005-FloatingBaseMovementLab.mod");
        double hx=220.0,hz=220.0;
        if(isSky) { hx=538.0;hz=638.0; }
        else if(tmpl=="100003-FloatingBaseMovementLab.mod") { hx=105.0;hz=180.0; }
        else
        {
            const Ogre::Aabb aabb=outShip->getAABB();
            if(ValidBounds(aabb)) { hx=aabb.mHalfSize.x;hz=aabb.mHalfSize.z; }
        }
        outFootprint=VehicleFreeCamera::MakeShipFootprint(isSky,outShip->pos.x,outShip->pos.z,deckTopY,yawRad,hx,hz);
        return true;
    }

    void NotifyFreeCameraShipFocus(Building* b)
    {
        if(!OwnVehicle(b)) return;
        float topY=b->pos.y+16.0f;
        ComputeVehicleDeckTopY(b,b->pos,topY);
        VehicleFreeCamera::NotifyFocusShip(g_freeCamera,topY);
    }

    void (*g_cameraToGroundOriginal)(CameraClass*,bool)=NULL;
    void __fastcall VehicleCameraToGroundHook(CameraClass* self,bool smooth)
    {
        static DWORD lastTick=0;
        static bool prevPgDn=false;
        const DWORD now=GetTickCount();
        const double dt=(lastTick && now>=lastTick)?(std::min)(0.1,static_cast<double>(now-lastTick)/1000.0):0.016;
        lastTick=now;

        const Ogre::Vector3 preCenter=(self && self->center)?self->center->getPosition():Ogre::Vector3::ZERO;
        g_cameraToGroundOriginal(self,smooth);
        if(!g_freeCameraHooksReady || !self || !self->center || !DriverPlayable() || ou->isLoadingFromASaveGame()) return;

        const bool pgDnDown=(key && key->pgdn && IsGameForeground() && !InBuildPreviewMode());
        const bool pgDnEdge=pgDnDown && !prevPgDn;
        prevPgDn=pgDnDown;

        if(g_cameraFollow || g_cameraAnchor || self->objectCurrentlyFollowing.isValid())
        {
            VehicleFreeCamera::OnFollowObject(g_freeCamera);
            return;
        }
        try
        {
            const Ogre::Vector3 relOrigin=(self->center->getCreator())?self->center->getCreator()->getRelativeOrigin():Ogre::Vector3::ZERO;
            const Ogre::Vector3 afterCenter=self->center->getPosition();
            const Ogre::Vector3 worldCam=afterCenter+relOrigin;
            double terrainY=static_cast<double>(self->targetPositionY)+relOrigin.y;
            bool water=false;
            GroundSurface(Vector(worldCam.x,0.0,worldCam.z),terrainY,water);

            VehicleFreeCamera::StepInput in;
            in.camX=worldCam.x;
            in.camY=static_cast<double>(preCenter.y)+relOrigin.y;
            in.camZ=worldCam.z;
            in.terrainY=terrainY;
            in.nativeTargetY=static_cast<double>(self->targetPositionY)+relOrigin.y;
            in.dt=dt;
            Building* ship=NULL;
            in.shipPresent=FindFreeCameraShip(worldCam,ship,in.ship);
            in.followingCharacter=false;
            in.pageDownPressed=pgDnEdge;
            in.forceEngage=false;

            const VehicleFreeCamera::StepResult res=VehicleFreeCamera::Step(g_freeCamera,in);
            if(res.overrideActive)
            {
                self->targetPositionY=static_cast<float>(res.desiredY-relOrigin.y);
                self->speedY=0.0f;
                self->center->setPosition(Ogre::Vector3(afterCenter.x,static_cast<float>(res.smoothedY-relOrigin.y),afterCenter.z));
            }
        }
        catch(...) {}
    }

    void (*g_cameraZoomOriginal)(CameraClass*)=NULL;
    void __fastcall VehicleCameraZoomHook(CameraClass* self)
    {
        if(g_freeCameraHooksReady && self && self->center && key && key->alt && key->mWheel!=0 &&
            IsGameForeground() && DriverPlayable() && !ou->isLoadingFromASaveGame())
        {
            MyGUI::InputManager* input=MyGUI::InputManager::getInstancePtr();
            MyGUI::Widget* focus=input?input->getKeyFocusWidget():NULL;
            MyGUI::EditBox* edit=focus?focus->castType<MyGUI::EditBox>(false):NULL;
            const bool typing=edit && !edit->getEditReadOnly();
            if(input && !input->isModalAny() && !typing && !input->getMouseFocusWidget())
            {
                if(g_cameraFollow)
                {
                    Building* ship=g_target.getBuilding();
                    if(OwnVehicle(ship))
                    {
                        const double step=(static_cast<double>(key->mWheel)/120.0)*24.0;
                        g_cameraFollowOffset.y+=step;
                        const bool sky=TemplateID(ship)=="100005-FloatingBaseMovementLab.mod";
                        const Ogre::Aabb sbox=ship->getAABB();
                        const double hullR=ValidBounds(sbox)?VehicleViewport::HullRadius(sbox.mHalfSize.x,sbox.mHalfSize.y,sbox.mHalfSize.z):500.0;
                        VehicleFollowCamera::ClampOffset(g_cameraFollowOffset.x,g_cameraFollowOffset.y,g_cameraFollowOffset.z,
                            VehicleFollowCamera::MaxHorizontalRadius(sky,hullR),-40.0,240.0);
                        return;
                    }
                }
                if(!g_cameraAnchor && !self->objectCurrentlyFollowing.isValid())
                {
                    try
                    {
                        const Ogre::Vector3 relOrigin=(self->center->getCreator())?self->center->getCreator()->getRelativeOrigin():Ogre::Vector3::ZERO;
                        const Ogre::Vector3 worldCam=self->center->getPosition()+relOrigin;
                        double terrainY=static_cast<double>(worldCam.y);
                        bool water=false;
                        GroundSurface(Vector(worldCam.x,0.0,worldCam.z),terrainY,water);
                        Building* ship=NULL;
                        VehicleFreeCamera::ShipFootprint fp;
                        const bool hasShip=FindFreeCameraShip(worldCam,ship,fp);
                        const double deckY=hasShip?fp.deckTopY:worldCam.y;
                        const bool justLocked=VehicleFreeCamera::AdjustManualHeight(g_freeCamera,key->mWheel,worldCam.y,terrainY,deckY,hasShip);
                        self->targetPositionY=static_cast<float>(g_freeCamera.lockedY-relOrigin.y);
                        self->speedY=0.0f;
                        if(justLocked)
                        {
                            FreeFlightNotice(L"已开启自由视角锁高（Alt+滚轮调高度 · PageDown回地面）");
                            RefreshDriver();
                        }
                        return;
                    }
                    catch(...) {}
                }
            }
        }
        g_cameraZoomOriginal(self);
    }

    void ReturnVehicleCenter(MyGUI::WidgetPtr)
    {
        if(!g_cameraReady || !DriverPlayable() || !OwnVehicle(g_target.getBuilding())) return;
        NotifyFreeCameraShipFocus(g_target.getBuilding());
        g_cameraFollowOffset=Vector();
        g_cameraAutoRear=false;g_cameraRequest=1;
    }
    void ReturnVehicleRear(MyGUI::WidgetPtr)
    {
        if(!g_cameraReady || !DriverPlayable() || !OwnVehicle(g_target.getBuilding())) return;
        NotifyFreeCameraShipFocus(g_target.getBuilding());
        g_cameraFollowOffset=Vector();
        g_cameraAutoRear=true;g_cameraFollow=true;g_cameraRequest=2;
    }
    void ToggleVehicleCameraFollow(MyGUI::WidgetPtr)
    {
        if(!g_cameraReady || !DriverPlayable() || !OwnVehicle(g_target.getBuilding())) return;
        g_cameraFollowOffset=Vector();
        if(!g_cameraFollow)
        {
            g_cameraFollow=true;
            g_cameraAutoRear=false;
            g_cameraRequest=1;
            Record("VEHICLE_CAMERA_MODE mode=follow_free follow=1 autoRear=0");
        }
        else if(!g_cameraAutoRear)
        {
            g_cameraFollow=true;
            g_cameraAutoRear=true;
            g_cameraRequest=2;
            Record("VEHICLE_CAMERA_MODE mode=follow_fixed follow=1 autoRear=1");
        }
        else
        {
            g_cameraFollow=false;
            g_cameraAutoRear=false;
            g_cameraAnchor=false;
            g_cameraRequest=0;
            Record("VEHICLE_CAMERA_MODE mode=free follow=0 autoRear=0");
        }
        RefreshDriver();
    }
    void ApplyFlightCameraChange()
    {
        const bool driving=g_cameraReady && g_vehicleControl.active() && DriverPlayable();
        const VehicleFollowCamera::MotionChange change=g_flightCamera.update(driving,FlightMotionActive());
        if(change==VehicleFollowCamera::KEEP_VIEW) return;
        Building* b=g_target.getBuilding();
        if(!OwnVehicle(b) || g_vehicleControl.vehicle()!=VehicleUID(b)) { g_flightCamera.reset();return; }
        const bool follow=change==VehicleFollowCamera::START_FOLLOW_FREE;
        g_cameraFollowOffset=Vector();g_cameraAnchor=false;g_cameraAutoRear=false;
        g_cameraFollow=follow;g_cameraRequest=follow?1:0;
        if(follow) NotifyFreeCameraShipFocus(b);
        Record(follow?"VEHICLE_CAMERA_AUTO start=follow_free":"VEHICLE_CAMERA_AUTO stop=free");
        RefreshDriver();
    }
    void SyncFollowedVehicleCamera(CameraClass* camera,Building* b,bool allowPanDelta,const Ogre::Vector3& panWorldDelta,double realElapsed,DWORD stamp)
    {
        if(!g_cameraReady || !DriverPlayable() || !camera || !camera->center || !camera->node || !camera->camera) return;
        if(!OwnVehicle(b)) return;
        if(!g_cameraAnchor && !g_cameraFollow) return;
        const Ogre::Aabb box=b->getAABB();if(!ValidBounds(box)) return;
        const bool sky=TemplateID(b)=="100005-FloatingBaseMovementLab.mod";
        const double radius=VehicleViewport::HullRadius(box.mHalfSize.x,box.mHalfSize.y,box.mHalfSize.z);
        const Ogre::Vector3 shipFwd=b->getOrientation()*Ogre::Vector3::UNIT_Z;
        const double yawRad=atan2(static_cast<double>(shipFwd.x),static_cast<double>(shipFwd.z));
        if(g_cameraFollow)
        {
            const double maxHoriz=VehicleFollowCamera::MaxHorizontalRadius(sky,radius);
            if(allowPanDelta && (panWorldDelta.x*panWorldDelta.x+panWorldDelta.z*panWorldDelta.z)>1e-4f &&
                panWorldDelta.squaredLength()<250000.0f)
            {
                VehicleFollowCamera::ApplyWorldPan(panWorldDelta.x,panWorldDelta.z,yawRad,
                    g_cameraFollowOffset.x,g_cameraFollowOffset.z,maxHoriz);
            }
            VehicleFollowCamera::ClampOffset(g_cameraFollowOffset.x,g_cameraFollowOffset.y,g_cameraFollowOffset.z,maxHoriz,-40.0,240.0);
        }
        else
        {
            g_cameraFollowOffset=Vector();
        }
        const Ogre::Vector3 basePivot(b->pos.x,box.mCenter.y+box.mHalfSize.y,b->pos.z);
        const Ogre::Vector3 worldOffset=g_cameraFollow
            ?(b->getOrientation()*Ogre::Vector3(static_cast<float>(g_cameraFollowOffset.x),0.0f,static_cast<float>(g_cameraFollowOffset.z))+
                Ogre::Vector3(0.0f,static_cast<float>(g_cameraFollowOffset.y),0.0f))
            :Ogre::Vector3::ZERO;
        const Ogre::Vector3 pivot=basePivot+worldOffset;
        camera->center->setPosition(pivot);
        camera->targetPositionY=pivot.y;camera->speedY=0;
        const float minimum=g_cameraFollow?55.0f:static_cast<float>(radius*1.1+camera->camera->getNearClipDistance()+5);
        const Ogre::Vector3 offset=camera->node->getPosition();
        if(offset.z>-minimum) camera->node->setPosition(Ogre::Vector3(0,0,-minimum));
        if(allowPanDelta && g_cameraAutoRear && g_cameraFollow && static_cast<DWORD>(stamp-g_cameraTurnStamp)>1000 && !ou->isPaused())
        {
            const Ogre::Quaternion orientation=camera->center->getOrientation();
            const Ogre::Vector3 looking=orientation*Ogre::Vector3::UNIT_Z,heading=b->getOrientation()*Ogre::Vector3::UNIT_Z;
            const double adjustment=VehicleViewport::RearCorrection(atan2(looking.x,looking.z),atan2(heading.x,heading.z),realElapsed);
            camera->center->setOrientation(Ogre::Quaternion(Ogre::Radian(static_cast<float>(adjustment)),Ogre::Vector3::UNIT_Y)*orientation);
        }
    }
    void (*g_cameraUpdateOriginal)(CameraClass*,bool)=NULL;
    void VehicleCameraHook(CameraClass* camera,bool enabled)
    {
        const DWORD stamp=GetTickCount();
        const double realElapsed=g_cameraUpdateStamp?static_cast<DWORD>(stamp-g_cameraUpdateStamp)/1000.0:0;
        g_cameraUpdateStamp=stamp;
        const Ogre::Vector3 before=camera && camera->center?camera->center->getPosition():Ogre::Vector3::ZERO;
        g_cameraUpdateOriginal(camera,enabled);
        try
        {
            if(WorldLive() && ou->isLoadingFromASaveGame()) return;
            if(!g_cameraReady || !DriverPlayable() || !camera || !camera->center || !camera->node || !camera->camera)
            { g_cameraAnchor=g_cameraFollow=g_cameraAutoRear=false;g_cameraRequest=0;g_cameraFollowOffset=Vector();return; }
            Building* b=g_target.getBuilding();
            if(!OwnVehicle(b)) { g_cameraAnchor=g_cameraFollow=g_cameraAutoRear=false;g_cameraRequest=0;g_cameraFollowOffset=Vector();return; }
            if(camera->isRotating) g_cameraTurnStamp=stamp;
            const Ogre::Aabb box=b->getAABB();if(!ValidBounds(box)) return;
            const Ogre::Vector3 after=camera->center->getPosition();
            const Ogre::Vector3 panDelta=after-before;
            if(g_cameraAnchor && !g_cameraFollow && !g_cameraRequest && (panDelta.x*panDelta.x+panDelta.z*panDelta.z)>0.01) g_cameraAnchor=false;
            const bool hadRequest=(g_cameraRequest!=0);
            if(g_cameraRequest)
            {
                ou->player->stopTrackCharacter();
                g_cameraFollowOffset=Vector();
                const double radius=VehicleViewport::HullRadius(box.mHalfSize.x,box.mHalfSize.y,box.mHalfSize.z);
                const float distance=static_cast<float>(VehicleViewport::FrameDistance(radius,
                    camera->camera->getFOVy().valueRadians(),camera->camera->getAspectRatio(),camera->camera->getNearClipDistance()));
                Ogre::Quaternion rotation=camera->center->getOrientation();
                if(g_cameraRequest==2)
                {
                    rotation=b->getOrientation()*Ogre::Quaternion(Ogre::Radian(0.55f),Ogre::Vector3::UNIT_X);
                }
                camera->manuallySetOrientationAndZoom(rotation,-distance);
                g_cameraAnchor=true;g_cameraRequest=0;
                std::ostringstream event;event<<"VEHICLE_CAMERA_RETURN: radius="<<radius<<" zoomZ="<<-distance
                    <<" worldCenter="<<box.mCenter<<" relativeOrigin="<<camera->center->getCreator()->getRelativeOrigin()
                    <<" native pan releases anchor; control receiver unchanged";Record(event.str());
            }
            SyncFollowedVehicleCamera(camera,b,!hadRequest,panDelta,realElapsed,stamp);
        }
        catch(const std::exception& e)
        { g_cameraAnchor=g_cameraFollow=g_cameraAutoRear=false;g_cameraRequest=0;g_cameraFollowOffset=Vector();Record(std::string("VEHICLE_CAMERA_ERROR: ")+e.what()); }
    }

#include "VehicleMarkerRuntime.inc"
