// SPDX-License-Identifier: GPL-3.0-or-later
// Included inside the movement adapter namespace, after navigation/lifecycle helpers.
    std::string PersistentUID(Building* b)
    {
        InstanceID* instance=b?b->getInstanceID():NULL;
        return instance?instance->uid:std::string();
    }

    bool DrivableTemplate(Building* b)
    {
        GameData* data=b?b->getGameData():NULL;
        return data && VehicleCatalog::Drivable(data->stringID);
    }

    std::string VehicleUID(Building* b)
    {
        if(b && g_createdVehicles.hasKeys && DrivableTemplate(b))
        {
            const std::string key=g_createdVehicles.lookup(b->getHandle());
            if(!key.empty()) return key;
        }
        return PersistentUID(b);
    }

    bool CompletedPlayerHull(Building* b)
    {
        if(!b || !InGame() || !ReadableSpan(b,sizeof(Building)) || b->isDestroyed() || b->isDoor() || b->imADoor ||
            !DrivableTemplate(b) ||
            SafeBuildingFaction(b)!=ou->player->getFaction()) return false;
        const Building::ConstructionState* state=b->getBuildState();
        return !state || (state->isComplete && !state->isDismantled);
    }

    bool OwnVehicle(Building* b) { return CompletedPlayerHull(b) && !VehicleUID(b).empty(); }

    std::wstring VehicleName(Building* b)
    {
        if(!b) return L"载具不可用";
        const std::string uid=VehicleUID(b);
        unsigned int hash=2166136261U;
        for(size_t i=0;i<uid.size();++i) { hash^=static_cast<unsigned char>(uid[i]);hash*=16777619U; }
        std::wostringstream out;
        out<<(TemplateID(b)=="100005-FloatingBaseMovementLab.mod"?L"巨型基地":
            (TemplateID(b)=="100003-FloatingBaseMovementLab.mod"?L"平底":
            (TemplateID(b)=="100002-FloatingBaseMovementLab.mod"?L"泻湖":L"原型")))
            <<L" · "<<std::uppercase<<std::hex<<std::setw(8)<<std::setfill(L'0')<<hash;
        return out.str();
    }

    Building* RetainedVehicle(const std::string& uid)
    {
        const std::map<std::string,hand>::const_iterator it=g_streamShips.find(uid);
        Building* b=it==g_streamShips.end()?NULL:it->second.getBuilding();
        return OwnVehicle(b) && VehicleUID(b)==uid?b:NULL;
    }

    Building* ListedVehicle(const std::string& uid)
    {
        Building* bound=g_target.getBuilding();
        if(!uid.empty() && OwnVehicle(bound) && VehicleUID(bound)==uid) return bound;
        if(Building* retained=RetainedVehicle(uid)) return retained;
        const std::map<std::string,hand>::const_iterator it=g_vehicles.find(uid);
        Building* b=it==g_vehicles.end()?NULL:it->second.getBuilding();
        return OwnVehicle(b) && VehicleUID(b)==uid?b:NULL;
    }

    void RegisterVehicle(Building* b,bool priority=false)
    {
        if(!CompletedPlayerHull(b)) return;
        std::string uid=VehicleUID(b);
        if(uid.empty())
        {
            if(g_loadRecoveryPending || ou->isLoadingFromASaveGame() || !b->isPhysical() || !b->rootNode) return;
            const hand h=b->getHandle();
            if(h.isNull() || h.getBuilding()!=b) return;
            uid=DeckSave::LiveHullKey(SaveIdentity(h));
            if(g_createdVehicles.commission(h,uid))
                Record("VEHICLE_COMMISSIONED key="+uid+" persistent=0");
        }
        Building* bound=g_target.getBuilding();
        if(OwnVehicle(bound) && VehicleUID(bound)==uid && bound!=b) return;
        // Visuals and right-click discovery must not wait for passenger recovery.
        // While loading, an exact saved pose takes priority over any stale copy.
        if(g_loadRecoveryPending && !g_loadRecoveryBound && uid==g_loadSnapshot.instanceID &&
            !SavedPoseMatches(b) && SavedPoseMatches(ListedVehicle(uid))) return;
        Building* retained=RetainedVehicle(uid);
        if(retained && retained!=b) return;
        if(priority && g_vehicles.size()>=32 && !g_vehicles.count(uid))
        {
            const std::string bound=VehicleUID(g_target.getBuilding());
            for(std::map<std::string,hand>::iterator it=g_vehicles.begin();it!=g_vehicles.end();++it)
                if(it->first!=bound && it->first!=g_vehicleSelection.selected())
                { g_deckSeeds.forgetParked(TargetKey(it->second));g_vehicles.erase(it);break; }
        }
        const std::map<std::string,hand>::iterator existing=g_vehicles.find(uid);
        if(existing!=g_vehicles.end() && !(TargetKey(existing->second)==TargetKey(b->getHandle())))
            g_deckSeeds.forgetParked(TargetKey(existing->second));
        if(g_vehicles.size()<32 || existing!=g_vehicles.end()) g_vehicles[uid]=b->getHandle();
    }

    void RefreshVehicleList()
    {
        if(!g_driveWindow) return;
        const size_t pages=(g_vehicles.size()+2)/3;
        if(g_vehiclePage>=pages) g_vehiclePage=pages?pages-1:0;
        std::map<std::string,hand>::const_iterator it=g_vehicles.begin();
        for(size_t skip=0;skip<g_vehiclePage*3 && it!=g_vehicles.end();++skip) ++it;
        for(int row=0;row<3;++row)
        {
            g_vehicleRowUID[row].clear();
            Building* b=it==g_vehicles.end()?NULL:ListedVehicle(it->first);
            const bool selected=b && it->first==g_vehicleSelection.selected();
            if(b) g_vehicleRowUID[row]=it->first;
            if(g_vehicleRows[row])
            {
                g_vehicleRows[row]->setEnabled(b && g_vehicleControl.maySwitch(it->first));
                g_vehicleRows[row]->setStateSelected(selected);
                g_vehicleRows[row]->setTextColour(MyGUI::Colour(0.08f,0.09f,0.1f));
                SetText(g_vehicleRows[row],b?(selected?L"▶ ":L"选择 · ")+VehicleName(b):
                    (row==0 && g_vehicles.empty()?L"暂无载具：请建造专用浮空载具":L"—"));
            }
            if(it!=g_vehicles.end()) ++it;
        }
        if(g_vehiclePrevious) g_vehiclePrevious->setEnabled(g_vehiclePage>0);
        if(g_vehicleNext) g_vehicleNext->setEnabled(g_vehiclePage+1<pages);
        if(g_vehiclePick) g_vehiclePick->setEnabled(DriverPlayable() && OwnVehicle(SelectedBuilding()) &&
            g_vehicleControl.maySwitch(VehicleUID(SelectedBuilding())));
    }

    std::wstring VehicleSelectionCaption()
    {
        if(g_vehicleSelection.selected().empty()) return L"当前载具：未选择";
        return L"当前载具："+VehicleName(ListedVehicle(g_vehicleSelection.selected()));
    }

    void RequestVehicle(Building* b)
    {
        if(GangwayOpen() && b!=g_target.getBuilding()) { FreeFlightNotice(L"请先收回舷梯");return; }
        if(StationLocked() && VehicleUID(b)!=g_stationUID) { FreeFlightNotice(L"切换飞艇前请先收回风机");return; }
        if(!DriverPlayable() || !ValidateTarget(b)) return;
        Building* bound=g_target.getBuilding();
        if(g_loadRecoveryPending) { FreeFlightNotice(L"请等待存档平台恢复完成");return; }
        if(Building* retained=RetainedVehicle(VehicleUID(b))) b=retained;
        if(OwnVehicle(bound) && VehicleUID(bound)==VehicleUID(b)) b=bound;
        if(!g_streamReady) { FreeFlightNotice(L"区域接口校验失败，无法接管，请反馈 RE_Kenshi 日志。");return; }
        if(!g_interactionReady) { FreeFlightNotice(L"输入接口校验未通过，请反馈日志。");return; }
        if(!g_vehicleControl.maySwitch(VehicleUID(b)))
        { FreeFlightNotice(L"请先退出当前飞艇操控，再切换另一艘。");return; }
        RegisterVehicle(b,true);
        if(!g_vehicles.count(VehicleUID(b)))
        { FreeFlightNotice(L"当前已登记32辆载具，请卸载远处载具后再试。");return; }
        if(!g_vehicleSelection.choose(VehicleUID(b))) { EnterVehicleControls(NULL);return; }
        g_vehicleControl.enter(VehicleUID(b),key && key->mRight);
        // Input is cleared immediately; physical ownership is changed only by
        // UpdateVehicleSelection after the old world's handoff has finished.
        g_drivePointInput.block();FinishFreeFlight("vehicle selection changed");ResetDriverInput();
        g_independent.cancel();g_driveNotice.clear();g_vehiclePrepareWait=0;
        g_driveVisible=true;
        Record("VEHICLE_SELECTED uid="+VehicleUID(b)+" template="+TemplateID(b));
        RefreshVehicleList();RefreshDriver();
    }

    void PickNativeVehicle(MyGUI::WidgetPtr) { RequestVehicle(SelectedBuilding()); }
    void PickVehicleRow(MyGUI::WidgetPtr sender)
    {
        for(int i=0;i<3;++i) if(sender==g_vehicleRows[i]) { RequestVehicle(ListedVehicle(g_vehicleRowUID[i]));return; }
    }
    void VehiclePrevious(MyGUI::WidgetPtr) { if(g_vehiclePage) --g_vehiclePage;RefreshVehicleList(); }
    void VehicleNext(MyGUI::WidgetPtr) { if((g_vehiclePage+1)*3<g_vehicles.size()) ++g_vehiclePage;RefreshVehicleList(); }

    void VehicleParkOrRetry(MyGUI::WidgetPtr)
    {
        if(!DriverPlayable() || g_vehicleSelection.selected().empty()) return;
        if(g_vehicleSelection.wanted() && g_vehicleSelection.phase()!=VehicleSelection::FAILED)
        {
            g_vehicleSelection.park();g_independent.cancel();ResetDriverInput();
            FinishFreeFlight("vehicle parked");StopDeckCharacter("vehicle parked; ordinary navigation handoff");
            Record("VEHICLE_PARK uid="+g_vehicleSelection.selected());
        }
        else RequestVehicle(ListedVehicle(g_vehicleSelection.selected()));
    }

    bool BindVehicle(Building* b)
    {
        if(!ValidateTarget(b)) return false;
        const Ogre::Quaternion rotation=b->getOrientation();MovementControls::Session next;
        if(!next.begin(PositionOf(b),rotation.w,rotation.x,rotation.y,rotation.z)) return false;
        // The caller has already awaited old work, sync, holds and observation.
        Building* old=g_target.getBuilding();
        if(OwnVehicle(old) && VehicleUID(old)!=VehicleUID(b))
        {
            const bool preserved=g_deckSeeds.preserveParked(TargetKey(g_target));
            Record(preserved?"VEHICLE_PARKED_ANCHOR_RETAINED":"VEHICLE_PARKED_ANCHOR_UNAVAILABLE");
        }
        ClearTarget();g_sync.clear();g_session=next;g_target=b->getHandle();
        if(!RememberSpatialState(b)) { ClearTarget();return false; }
        if(!RetainVehicleHome(b)) { ClearTarget();return false; }
        DriverFillPosition(NULL);g_driveNotice.clear();
        Record("VEHICLE_BOUND uid="+VehicleUID(b)+" template="+TemplateID(b));return true;
    }

    // Poll only recently created hulls between the regular spatial passes.
    // Use wall time so a paused simulation can still reveal a finished ship.
    void CheckCreatedHulls(bool fullPass)
    {
        static LONG seen=0;
        static DWORD last=0;
        static std::vector<hand> pending;
        static std::map<TargetKey,std::string> previous;
        const LONG revision=g_createdVehicles.revision;
        static VehicleDiscovery::RetryClock clock;
        const DWORD now=GetTickCount();
        const bool retryOnly=!clock.refresh(now,fullPass,seen!=revision);
        if(retryOnly && pending.empty()) return;
        if(retryOnly && now-last<100UL) return;
        last=now;
        if(!retryOnly)
        {
            seen=revision;
            pending.clear();
            g_createdVehicles.read(pending);
            std::map<TargetKey,std::string> current;
            size_t unique=0;
            for(size_t i=0;i<pending.size();++i)
            {
                const TargetKey key(pending[i]);
                if(current.insert(std::make_pair(key,previous[key])).second)
                    pending[unique++]=pending[i];
            }
            pending.resize(unique);
            previous.swap(current);
        }
        const size_t count=g_vehicles.size();
        size_t keep=0;
        for(size_t i=0;i<pending.size();++i)
        {
            const hand h=pending[i];
            const TargetKey key(h);
            bool retry=false;
            Building* b=h.getBuilding();
            const char* reason="ready";
            if(!b || !ReadableSpan(b,sizeof(Building)) || b->isDestroyed() ||
                !(TargetKey(b->getHandle())==key)) reason="stale_handle";
            else if(!VehicleCatalog::Drivable(TemplateID(b))) reason="template";
            else if(SafeBuildingFaction(b)!=ou->player->getFaction()) { reason="ownership";retry=clock.recent(now); }
            else if(!CompletedPlayerHull(b))
            {
                const Building::ConstructionState* state=b->getBuildState();
                reason=state && state->isDismantled?"dismantled":"construction";
                if(state && !state->isDismantled) retry=true;
            }
            else
            {
                RegisterVehicle(b);
                const std::string uid=VehicleUID(b);
                if(!b->isPhysical()) { reason="physics";retry=clock.recent(now); }
                else if(!b->rootNode || !b->rootNode->getCreator()) reason="scene";
                else if(uid.empty()) reason=g_loadRecoveryPending?"recovery":"identity";
                else if(ListedVehicle(uid)!=b) reason="fleet";
                else if(!g_streamReady) reason="stream_disabled";
                if(b->isPhysical() && (uid.empty() || !b->rootNode || !b->rootNode->getCreator())) retry=true;
            }
            if(retry) pending[keep++]=h;
            if(previous[key]!=reason)
            {
                previous[key]=reason;
                std::ostringstream ev;ev<<"VEHICLE_DISCOVERY handle="<<DeckSave::LiveHullKey(SaveIdentity(h))
                    <<" state="<<reason;
                Record(ev.str());
            }
        }
        pending.resize(keep);
        if(!fullPass && count!=g_vehicles.size()) RefreshVehicleList();
    }

    void UpdateVehicleSelection(float elapsed)
    {
        if(!InGame()) return;
        const float dt=elapsed>0?(elapsed>1?1:elapsed):0;
        g_vehicleDiscoverTime+=dt;
        if(g_vehicleDiscoverTime<1) CheckCreatedHulls(false);
        if(g_vehicleDiscoverTime>=1)
        {
            g_vehicleDiscoverTime=0;
            for(std::map<std::string,hand>::iterator it=g_vehicles.begin();it!=g_vehicles.end();)
            {
                if(!ListedVehicle(it->first))
                { g_deckSeeds.forgetParked(TargetKey(it->second));g_vehicles.erase(it++); }
                else ++it;
            }
            CheckCreatedHulls(true);
            Building* candidate=SelectedBuilding();RegisterVehicle(candidate);RegisterVehicle(g_target.getBuilding(),true);
            Character* person=ou->player->selectedCharacter.getCharacter();
            Building* current=g_target.getBuilding();
            // Existing verified bounded native spatial query, at most once/sec.
            // No whole-world scan or per-frame vehicle geometry enumeration.
            if(person || candidate || current)
            {
                const Ogre::Vector3 center=person?person->getPosition():(candidate?candidate->pos:current->pos);
                lektor<RootObject*> results;
                ou->getObjectsWithinBox(results,center,Ogre::Vector3(4096,4096,4096),Ogre::Quaternion::IDENTITY,BUILDING,16384,NULL);
                for(unsigned int i=0;i<results.size();++i)
                    RegisterVehicle(ResolveSpatialBuilding(results[i]));
            }
            RefreshVehicleList();
        }
        Building* bound=g_target.getBuilding();
        // DeckSave remains compatible with old prototypes. Only the two new
        // dedicated templates automatically enter the vehicle driving flow.
        if(g_vehicleSelection.selected().empty() && g_loadRecoveryBound && OwnVehicle(bound))
        { RegisterVehicle(bound,true);g_vehicleSelection.choose(VehicleUID(bound));Record("VEHICLE_LOAD_SELECTED uid="+VehicleUID(bound)); }
        if(g_vehicleSelection.selected().empty()) return;
        VehicleSelection::Observation o;
        o.available=ListedVehicle(g_vehicleSelection.selected())!=NULL;
        o.bound=VehicleUID(bound);o.active=DeckCharacterActive();o.workBusy=g_independent.busy();
        o.handoffBusy=g_loadRecoveryPending || g_follow.active() || g_sync.busy() || g_auto.pending() ||
            g_observingPassengers || g_followRegistry.count || g_loadHoldRegistry.count;
        o.syncFailed=g_sync.phase()==StationarySync::FAILED;
        const std::map<TargetKey,SpatialState>::const_iterator sp=g_spatial.find(TargetKey(g_target));
        o.canPrepare=DriverPlayable() && !ou->isPaused() && !ControlsBlocked() && !g_auto.pending() &&
            sp!=g_spatial.end() && !sp->second.dirty &&
            ou->physics && ou->physics->queuesAreClearMT() &&
            ou->navmesh && !ou->navmesh->isGenerating() && bound && bound->isPhysical();
        const VehicleSelection::Phase before=g_vehicleSelection.phase();
        const VehicleSelection::Action action=g_vehicleSelection.tick(o);
        if(before!=g_vehicleSelection.phase())
        {
            std::ostringstream event;event<<"VEHICLE_STATE phase="<<g_vehicleSelection.phase()<<" bound="<<o.bound
                <<" selected="<<g_vehicleSelection.selected()<<" active="<<o.active<<" handoff="<<o.handoffBusy;Record(event.str());
            if(g_vehicleSelection.phase()==VehicleSelection::READY) g_driveNotice.clear();
            if(g_vehicleSelection.phase()==VehicleSelection::FAILED && o.syncFailed)
                g_driveNotice=L"原载具交接同步失败，已停止切换。请反馈日志。";
            if(g_vehicleSelection.phase()==VehicleSelection::FAILED && !o.available)
            {
                FinishFreeFlight("controlled vehicle unavailable; no automatic rebind");
                g_driveNotice=L"原载具已卸载或不可用，已停航；不会自动换船。请反馈日志。";
            }
        }
        if(action==VehicleSelection::RELEASE)
        { StopDeckCharacter("vehicle switch; wait for old navigation and passenger handoff");return; }
        if(action==VehicleSelection::BIND)
        {
            Building* next=ListedVehicle(g_vehicleSelection.selected());
            if(!next || !BindVehicle(next))
            { g_vehicleSelection.fail();g_driveNotice=L"载具已卸载、未完工或不可用，请重新选择。"; }
            return;
        }
        if(action==VehicleSelection::PREPARE)
        {
            if(!OwnVehicle(bound) || !g_independentReady || !g_probeReady || !NativeDeckCharacter::ready)
            { g_vehicleSelection.fail();g_driveNotice=L"载具或驾驶接口未就绪，请反馈日志。";return; }
            g_driveNotice.clear();Record("VEHICLE_PREPARE uid="+o.bound);
            if(!StartIndependentDeckRequest(true,true))
            {
                Record("VEHICLE_PREPARE_ABORTED uid="+o.bound);
                g_vehicleSelection.fail();
                g_driveNotice=L"载具独立导航请求未发出，请确认平台停稳后重试。";
            }
        }
        if(g_vehicleSelection.phase()==VehicleSelection::WAITING && !ou->isPaused() && DriverPlayable())
        {
            g_vehiclePrepareWait+=dt;
            if(g_vehiclePrepareWait>90)
            { g_vehicleSelection.fail();g_driveNotice=L"载具准备等待超时，可点击重试准备。"; }
        }
        else g_vehiclePrepareWait=0;
    }
