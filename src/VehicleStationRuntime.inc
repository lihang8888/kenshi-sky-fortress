// SPDX-License-Identifier: GPL-3.0-or-later
// Station logic runs on the frame thread. Grid hooks only see a published
// native town identity, never a cached building pointer or mutable UI state.
    VehicleStation::State g_station;
    MyGUI::Button* g_stationButton=NULL;
    std::string g_stationUID,g_anchorUID;
    TargetKey g_anchorKey,g_stationTown;
    bool g_townReady=false,g_gridReady=false,g_mapReady=false,g_anchorShared=false;
    DWORD g_anchorStamp=0,g_sharedStamp=0;
    bool g_stationLow=false,g_stationWaiting=false;
    float g_stationWait=0;
    bool StationLocked() { return g_station.locked(); }
    bool StationCancelRequested() { return g_station.requested; }
    bool StationRigReady(Building* b);

    NativePlatformMotion::Gate g_gridGate;
    TargetKey g_gridTown;
    bool g_gridPublished=false,g_gridConnected=false;
    float g_gridYield=0;
    // The same position-to-biome lookup as GameWorld::getWindSpeed on 1.0.65.
    // Snapshot both values from the ship's weather instance, never the camera.
    bool ShipWind(Building* b,float& direction,float& speed)
    {
        direction=speed=0;
        const intptr_t image=reinterpret_cast<intptr_t>(GetModuleHandleW(NULL));
        static const unsigned char expected[]={0x48,0x83,0xec,0x28,0x48,0x8b,0x0d,0x7d,0xdc,0x9a,0x01,0xe8,0x64,0x18,0x89,0xff,
            0x48,0x85,0xc0,0x74,0x1b,0x48,0x8b,0x88,0x98,0,0,0,0x48,0x85,0xc9};
        if(!b || !ReadableSpan((void*)(image+0x785410),sizeof(expected)) ||
            std::memcmp((void*)(image+0x785410),expected,sizeof(expected))!=0) return false;
        typedef const char* (*BiomeAt)(void*,const Ogre::Vector3&);
        void* manager=*reinterpret_cast<void**>(image+0x2133098);
        if(!manager) return false;
        const char* biome=reinterpret_cast<BiomeAt>(image+0x8f48a0)(manager,b->pos);
        if(!biome || !ReadableSpan(biome,0xa0)) return false;
        const char* region=*reinterpret_cast<const char* const*>(biome+0x98);
        if(!region || !ReadableSpan(region,0x38)) return false;
        const char* weather=*reinterpret_cast<const char* const*>(region+0x30);
        if(!weather || !ReadableSpan(weather,0x28)) return false;
        float data[4];std::memcpy(data,weather+0x18,sizeof(data));
        for(int i=0;i<4;++i) if(!_finite(data[i])) return false;
        const Ogre::Vector3 wind=b->getOrientation().Inverse()*Ogre::Vector3(data[1],0,data[3]);
        if(wind.squaredLength()<1e-8f || data[0]<0) return false;
        direction=atan2f(-wind.x,-wind.z);speed=data[0];return true;
    }
    void PublishYield(float fraction)
    { NativeDeckCharacter::Guard guard(g_gridGate.mutex);g_gridYield=fraction; }
    float StationOutput()
    { NativeDeckCharacter::Guard guard(g_gridGate.mutex);return g_gridPublished?g_gridYield*VehicleStation::OUTPUT:0; }
    void PublishStation(Town* t)
    {
        NativeDeckCharacter::Guard guard(g_gridGate.mutex);
        g_gridPublished=t!=NULL;g_gridConnected=false;g_gridYield=0;
        g_gridTown=t?TargetKey(t->getHandle()):TargetKey();
    }
    bool GridConnected()
    { NativeDeckCharacter::Guard guard(g_gridGate.mutex);return g_gridConnected; }
    void ResetStation()
    {
        if(!g_stationUID.empty()) PublishStation(NULL);
        g_station=VehicleStation::State();g_stationUID.clear();
        g_stationWaiting=false;g_stationWait=0;
        g_anchorUID.clear();g_anchorStamp=g_sharedStamp=0;g_anchorShared=false;
    }
    // No nearest-town fallback. A ship passing another settlement keeps its
    // original ownership, including across unload/reload boundaries.
    Town* PlayerShipTown(Building* b)
    {
        if(!g_townReady || !OwnVehicle(b) || !b->isPhysical()) return NULL;
        TownBase* tb=b->_town.getTown();
        if(!tb || !(TargetKey(tb->getHandle())==TargetKey(b->_town)) ||
            tb->getFaction()!=ou->player->getFaction()) return NULL;
        return tb->isTown();
    }
    bool SharedOutpost(Building* b,Town* t)
    {
        const TargetKey town(t->getHandle());
        for(std::map<std::string,hand>::const_iterator it=g_vehicles.begin();it!=g_vehicles.end();++it)
        {
            Building* other=it->second.getBuilding();
            if(other && other!=b && TargetKey(other->_town)==town && OwnVehicle(other)) return true;
        }
        lektor<RootObject*> objects;
        ou->getObjectsWithinBox(objects,t->pos,Ogre::Vector3(4096,4096,4096),Ogre::Quaternion::IDENTITY,BUILDING,16384,NULL);
        if(objects.size()>=16384) return true;
        for(unsigned int i=0;i<objects.size();++i)
        {
            Building* child=objects[i]?objects[i]->getHandle().getBuilding():NULL;
            if(!child || child==b || child->isDestroyed() || !(TargetKey(child->_town)==town)) continue;
            if(IsDuplicateVehicleClone(b,child)) continue;
            if(OwnVehicle(child) || !PointInsideVehicleBuildXZ(b,child->pos,20.0) ||
                child->pos.y<b->pos.y-120 || child->pos.y>b->pos.y+380) return true;
        }
        return false;
    }
    void TrackShipTown(Building* b,Town* t,bool force)
    {
        const DWORD now=GetTickCount();
        if(!force && g_anchorStamp && now-g_anchorStamp<250) return;
        g_anchorStamp=now;
        if(!t) { g_anchorUID.clear();g_anchorShared=false;return; }
        const bool fresh=g_anchorUID!=VehicleUID(b) || !(g_anchorKey==TargetKey(t->getHandle()));
        if(force || fresh || now-g_sharedStamp>=10000)
        {
            const bool shared=SharedOutpost(b,t);
            if(force || fresh || shared!=g_anchorShared)
            {
                std::ostringstream line;line<<"VEHICLE_TOWN_ANCHOR uid="<<VehicleUID(b)
                    <<" townContainer="<<b->_town.container<<":"<<b->_town.containerSerial<<" town="<<b->_town.index<<":"<<b->_town.serial<<" shared="<<shared;
                Record(line.str());
            }
            g_anchorShared=shared;g_sharedStamp=now;
            g_anchorUID=VehicleUID(b);g_anchorKey=TargetKey(t->getHandle());
            if(fresh)
            {
                const size_t reboundPower=SyncDeckChildrenPowerGrid(b);
                if(reboundPower>0)
                {
                    std::ostringstream pev;
                    pev<<"DECK_POWER_GRID_REBOUND uid="<<g_anchorUID<<" source=town_anchor count="<<reboundPower;
                    Record(pev.str());
                }
            }
        }
        if(!g_anchorShared && (b->pos-t->pos).squaredLength()>0.01f) t->setPosition(b->pos);
    }
    void SyncShipTownPositionFast(Building* b)
    {
        if(!b || g_anchorShared) return;
        Town* t=PlayerShipTown(b);
        if(!t || g_anchorUID!=VehicleUID(b) || !(g_anchorKey==TargetKey(t->getHandle()))) return;
        if((b->pos-t->pos).squaredLength()>0.01f) t->setPosition(b->pos);
    }
    void CaptureStation(DeckSave::Snapshot& s)
    {
        s.station=g_station.requested && !g_stationUID.empty() && s.instanceID==g_stationUID;
        if(!s.station) return;
        s.stationLow=g_stationLow;
        s.stationTown.type=g_stationTown.values[0];s.stationTown.container=g_stationTown.values[1];
        s.stationTown.containerSerial=g_stationTown.values[2];s.stationTown.index=g_stationTown.values[3];
        s.stationTown.serial=g_stationTown.values[4];
        Record("VEHICLE_STATION_SAVED uid="+s.instanceID);
    }
    void RestoreStation(Building* b,const DeckSave::Snapshot& s)
    {
        if(!s.station || !g_gridReady || !OwnVehicle(b) || VehicleUID(b)!=s.instanceID ||
            (s.templateID!="100005-FloatingBaseMovementLab.mod" && s.templateID!="100003-FloatingBaseMovementLab.mod")) return;
        g_stationUID=s.instanceID;g_stationTown=TargetKey(SavedHandle(s.stationTown));
        g_stationLow=s.stationLow;g_stationWaiting=true;g_stationWait=0;
        g_station.requested=true;g_station.fraction=1;
        g_drivePointInput.block();g_driveAxes=Vector();
        Record("VEHICLE_STATION_RESTORE uid="+g_stationUID);
    }
    void ToggleStation(MyGUI::WidgetPtr)
    {
        if(StationLocked())
        {
            if(g_station.toggle(false))
            {
                PublishStation(NULL);Record("VEHICLE_STATION_RETRACT");
                if(!StationLocked()) { g_stationUID.clear();g_drivePointInput.block(); }
            }
            return;
        }
        Building* b=g_target.getBuilding();
        if(!DriverPlayable() || !OwnVehicle(b) || !DeckCharacterActive() || g_sync.busy() ||
            g_vehicleSelection.phase()!=VehicleSelection::READY || g_trial.active() || g_loadRecoveryPending || FlightMotionActive() || g_altPhase!=ALT_IDLE)
        { FreeFlightNotice(L"请等待甲板就绪并完全刹停，再切换发电");return; }
        if(TemplateID(b)=="100005-FloatingBaseMovementLab.mod" && !CurrentMooring(b))
        { FreeFlightNotice(L"请先降落系泊停稳，再开启风力发电");return; }
        Town* town=PlayerShipTown(b);
        if(!town || !g_gridReady) { FreeFlightNotice(L"未接入玩家城镇电网，请检查据点或接口日志");return; }
        if(!StationRigReady(b)) { FreeFlightNotice(L"停驻风机模型尚未就绪");return; }
        double minimum=0;
        g_stationLow=!FlightDeckMinimumRoot(b,minimum) || b->pos.y-minimum<300.0;
        g_stationTown=TargetKey(town->getHandle());g_stationUID=VehicleUID(b);
        g_drivePointInput.block();g_driveAxes=Vector();
        g_stationWait=0;g_stationWaiting=false;g_station.toggle(true);
        Record("VEHICLE_STATION_DEPLOY uid="+g_stationUID+(g_stationLow?" outboard=1":" outboard=0"));
    }
    void UpdateStation(float elapsed)
    {
        Building* b=g_target.getBuilding();
        Town* t=PlayerShipTown(b);
        if(StationLocked())
        {
            // Native save synchronization briefly destroys the physics actor
            // and the visual rig. Keep the lock, but withdraw unverified power.
            const bool wrongShip=b && !VehicleUID(b).empty() && g_stationUID!=VehicleUID(b);
            const bool wrongTown=t && !(TargetKey(t->getHandle())==g_stationTown);
            const bool mooringPending=b && TemplateID(b)=="100005-FloatingBaseMovementLab.mod" && MooringRestorePending(b);
            const bool mooredAdjusting=b && g_altMooredAdjust && g_altPhase!=ALT_IDLE;
            const bool unmoored=b && TemplateID(b)=="100005-FloatingBaseMovementLab.mod" && !g_loadRecoveryPending && !mooringPending && !mooredAdjusting && !CurrentMooring(b);
            if(unmoored)
            { ResetStation();Record("VEHICLE_STATION_OFF reason=unmoored");return; }
            const bool ready=t && StationRigReady(b) && !g_sync.busy() && !ou->isLoadingFromASaveGame() && !mooringPending;
            const VehicleStation::Link link=VehicleStation::Binding(wrongShip,wrongTown,ready,g_stationWait);
            if(link==VehicleStation::DISCONNECT)
            { ResetStation();Record("VEHICLE_STATION_OFF reason=binding_lost");return; }
            if(link==VehicleStation::WAIT)
            {
                if(!g_stationWaiting) { PublishStation(NULL);Record("VEHICLE_STATION_WAIT rebuilding=1"); }
                g_stationWaiting=true;
                if(!ou->isPaused() && !g_loadRecoveryPending && elapsed>0) g_stationWait+=(std::min)(elapsed,0.25f);
                return;
            }
            const bool wasOnline=g_station.online() && !g_stationWaiting;
            g_stationWaiting=false;g_stationWait=0;
            if(!ou->isPaused()) g_station.tick(VehicleSimDt(elapsed));
            if(g_station.online() && !wasOnline)
            {
                PublishStation(t);
                if(TemplateID(b)=="100003-FloatingBaseMovementLab.mod") PublishYield(1);
                Record("VEHICLE_STATION_DEPLOYED capacity=2000");
            }
            if(!StationLocked())
            {
                g_stationUID.clear();g_drivePointInput.block();FreeFlightNotice(L"已退出发电，可以航行");
                Record("VEHICLE_STATION_STOWED");
            }
        }
        if(!g_loadRecoveryPending && g_vehicleSelection.phase()==VehicleSelection::READY) TrackShipTown(b,t,false);
        else g_anchorUID.clear();
    }

    // Native updatePowerGrid clears its totals, sorts consumers, sums sources,
    // then distributes and charges batteries. Only the exact top-level return
    // from that sort is a supply point. Recursion/registration are excluded.
    typedef void (*GridUpdateFn)(Town*);
    typedef void (*GridSortFn)(void*,void*,intptr_t,void*);
    GridUpdateFn g_originalGrid=NULL;
    GridSortFn g_originalSort=NULL;
    void* g_gridReturn=NULL;
    __declspec(thread) Town* g_gridFrame=NULL;
    void GridUpdateHook(Town* t)
    {
        struct ScopedGrid
        {
            Town* old;
            ScopedGrid(Town* town):old(g_gridFrame) { g_gridFrame=town; }
            ~ScopedGrid() { g_gridFrame=old; }
        } scope(t);
        g_originalGrid(t);
    }
    void GridSortHook(void* first,void* last,intptr_t count,void* less)
    {
        const bool distribution=_ReturnAddress()==g_gridReturn;
        g_originalSort(first,last,count,less);
        Town* t=g_gridFrame;
        if(!distribution || !t) return;
        bool firstSupply=false;
        {
            NativeDeckCharacter::Guard guard(g_gridGate.mutex);
            if(VehicleStation::Supply(g_gridPublished,TargetKey(t->handle)==g_gridTown,distribution,t->power_Stat,t->maxPower_Stat,g_gridYield))
            { firstSupply=!g_gridConnected;g_gridConnected=true; }
        }
        if(firstSupply) Record("VEHICLE_GRID_SUPPLY rated=2000");
    }

    // Native MapScreen computes the cursor world XZ including scroll and zoom.
    // Parent the marker to the native map image. Reacquire by name after
    // a UI rebuild instead of keeping pointers across world changes.
    typedef void (*MapUpdateFn)(void*);
    typedef MyGUI::IntPoint* (*MapProjectFn)(void*,MyGUI::IntPoint*,const Ogre::Vector3&);
    MapUpdateFn g_mapUpdate=NULL;
    MapProjectFn g_mapProject=NULL;
    void MapLabel(void* map,MyGUI::Widget* image,const char* name,const Ogre::Vector3* position,
        const wchar_t* caption,bool destination)
    {
        MyGUI::Widget* existing=image->findWidget(name);
        if(!position) { if(existing) existing->setVisible(false);return; }
        MyGUI::IntPoint p;g_mapProject(map,&p,*position);
        MyGUI::TextBox* label=existing?existing->castType<MyGUI::TextBox>(false):NULL;
        if(!existing)
        {
            label=image->createWidget<MyGUI::TextBox>("Kenshi_TextboxStandardText",0,0,128,24,MyGUI::Align::Default,name);
            label->setNeedMouseFocus(false);label->setNeedKeyFocus(false);
            label->setFontHeight(17);label->setTextAlign(MyGUI::Align::Center);
            label->setTextColour(destination?MyGUI::Colour(1,0.85f,0.3f):MyGUI::Colour(0.4f,1,0.93f));
        }
        if(!label) return;
        SetText(label,caption);label->setPosition(p.left-64,p.top+(destination?4:-30));label->setVisible(true);
    }
    void MapUpdateHook(void* map)
    {
        g_mapUpdate(map);
        try
        {
            MyGUI::Widget* image=*reinterpret_cast<MyGUI::Widget**>(static_cast<char*>(map)+0x20);
            if(!image) return;
            Building* b=InGame()?g_target.getBuilding():NULL;
            const bool show=OwnVehicle(b) && b->isPhysical();
            const bool route=show && g_freeFlight.mode()==DeckDrive::DESTINATION && !g_freeFlight.braking();
            const Vector& goal=g_freeFlight.goal();
            const Ogre::Vector3 p(static_cast<float>(goal.x),0,static_cast<float>(goal.z));
            MapLabel(map,image,"FloatingBaseTownPin",show?&b->pos:NULL,StationLocked()?L"◆ 停驻发电":L"◆ 浮空基地",false);
            MapLabel(map,image,"FloatingBaseGoalPin",route?&p:NULL,L"◇ 飞行航点",true);
        }
        catch(...) { static bool reported=false;if(!reported) { Record("VEHICLE_MAP_LABEL_ERROR");reported=true; } }
    }
    typedef void (*MapReleaseFn)(void*,MyGUI::Widget*,int,int,MyGUI::MouseButton);
    typedef bool (*MapWorldFn)(void*,Ogre::Vector3&);
    typedef void (*MapMarkerFn)(void*,const Ogre::Vector3&,float);
    MapReleaseFn g_mapRelease=NULL;
    MapWorldFn g_mapWorld=NULL;
    MapMarkerFn g_mapMarker=NULL;
    void MapReleaseHook(void* map,MyGUI::Widget* sender,int x,int y,MyGUI::MouseButton button)
    {
        if(button!=MyGUI::MouseButton::Right || !DriverPlayable() || !ShipCommandActive())
        { g_mapRelease(map,sender,x,y,button);return; }
        try
        {
            Building* b=g_target.getBuilding();
            if(GroundLocked() || g_altPhase!=ALT_IDLE) { FreeFlightNotice(L"请先完成升空再设置航点");return; }
            if(StationLocked()) { FreeFlightNotice(L"请先退出停驻发电");return; }
            if(!OwnVehicle(b) || !DeckCharacterActive() || g_vehicleSelection.phase()!=VehicleSelection::READY ||
                g_vehicleControl.vehicle()!=VehicleUID(b) || !g_vehicleControl.active() || g_loadRecoveryPending || g_sync.busy())
            { FreeFlightNotice(L"请等待飞艇就绪，再右键大地图");return; }
            Ogre::Vector3 p=Ogre::Vector3::ZERO;
            Vector goal,direction;double range=0;
            if(!g_mapWorld(map,p) || !DeckCruise::Waypoint(PositionOf(b),Vector(p.x,0,p.z),goal,direction,range,true))
            { FreeFlightNotice(L"地图目标无效，原航行继续");return; }
            if(!g_drivePointInput.offerMap(goal)) return;
            double mapGroundY=0.0;
            const bool mapGrounded=ResolveWaypointGroundY(goal.x,goal.z,mapGroundY);
            g_waypointGroundPos=mapGrounded?Vector(goal.x,mapGroundY,goal.z):goal;
            g_waypointHasSurface=mapGrounded;
            g_waypointSetStamp=GetTickCount();
            g_waypointCaptionDirty=true;
            g_waypointPreviewGoal=goal;
            g_waypointPreviewActive=true;
            p.y=b->pos.y;g_mapMarker(map,p,4.0f);
            std::ostringstream ev;ev<<"VEHICLE_MAP_POINT x="<<p.x<<" z="<<p.z<<" range="<<range;
            Record(ev.str());
        }
        catch(...) { Record("VEHICLE_MAP_POINT_ERROR"); }
    }
