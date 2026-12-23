// SPDX-License-Identifier: GPL-3.0-or-later
// A moving house keeps its old save handle but the zone factory can give
// it a different live handle. Kenshi loads zone containers on a background
// worker thread, so keep room tracking thread-safe across load threads.
    typedef bool (*RoomHandleReader)(GameData*,hand&,const std::string&);
    RoomHandleReader g_roomHandleOriginal=NULL;
    void* g_roomParentCaller=NULL;
    void* g_roomStateCaller=NULL;
    void* g_roomLoadFallbackCaller=NULL;
    void* g_mountFactoryCaller=NULL;
    void* g_lightStateCaller=NULL;
    void* g_turretStateCaller=NULL;
    struct DeckRoomLoad
    {
        CRITICAL_SECTION mutex;
        volatile LONG enabled;
        bool checked;
        bool hasShipPos;
        DeckSave::Vector shipPos;
        unsigned int platformContainer;
        std::vector<DeckSave::BuildingRecord> buildings;
        std::vector<DeckZoneSave::LoadedRoom> rooms;
        std::map<std::string,DeckSave::Identity> liveLoaded;
        // Opaque tokens only. No native state is dereferenced from this table.
        std::map<DeckSave::Identity,uintptr_t,DeckSave::IdentityLess> verifiedStates;
        DeckLoadIdentity::Links crossZone,waiting;
        struct EarlyLight
        {
            uintptr_t field;
            DeckSave::Vector world;
            std::string uid,model;
            EarlyLight():field(0) {}
        };
        std::map<DeckSave::Identity,EarlyLight,DeckSave::IdentityLess> earlyLights;
        struct Lock
        {
            CRITICAL_SECTION& cs;
            explicit Lock(CRITICAL_SECTION& m):cs(m) { EnterCriticalSection(&cs); }
            ~Lock() { LeaveCriticalSection(&cs); }
        private:
            Lock(const Lock&);
            Lock& operator=(const Lock&);
        };
        DeckRoomLoad():enabled(0),checked(false),hasShipPos(false),platformContainer(0) { InitializeCriticalSection(&mutex); }
        ~DeckRoomLoad() { DeleteCriticalSection(&mutex); }
        void begin(bool enable)
        {
            Lock guard(mutex);
            InterlockedExchange(&enabled,0);
            checked=false;hasShipPos=false;shipPos=DeckSave::Vector();platformContainer=0;buildings.clear();rooms.clear();liveLoaded.clear();verifiedStates.clear();crossZone.clear();waiting.clear();earlyLights.clear();
            if(enable && g_roomHandleOriginal) InterlockedExchange(&enabled,1);
        }
        bool active()
        { return InterlockedCompareExchange(&enabled,0,0)!=0; }
        bool isChecked()
        { Lock guard(mutex); return checked; }
        bool shipPosition(DeckSave::Vector& out)
        {
            Lock guard(mutex);
            if(!active() || !checked || !hasShipPos) return false;
            out=shipPos;
            return true;
        }
        void publish(const DeckSave::Snapshot& snapshot,const DeckLoadIdentity::Links* evidence=NULL)
        {
            Lock guard(mutex);
            if(!active()) return;
            if(evidence)
            {
                crossZone=*evidence;
                for(size_t j=0;j<snapshot.buildings.size();++j)
                {
                    const DeckSave::BuildingRecord& b=snapshot.buildings[j];
                    if(!crossZone.count(b.identity)) continue;
                    EarlyLight& e=earlyLights[b.identity];e.uid=b.instanceID;e.model=b.templateID;
                    e.world=DeckLoadIdentity::SavedWorld(snapshot,b.localPosition);
                }
            }
            checked=true;platformContainer=snapshot.platform.container;buildings=snapshot.buildings;
            hasShipPos=snapshot.present && DeckSave::PositionValid(snapshot.position);
            if(hasShipPos) shipPos=snapshot.position; else shipPos=DeckSave::Vector();
            if(snapshot.present && !snapshot.instanceID.empty())
            {
                bool hasPlatform=false;
                for(size_t i=0;i<buildings.size();++i)
                {
                    if(buildings[i].instanceID==snapshot.instanceID) { hasPlatform=true;break; }
                }
                if(!hasPlatform)
                {
                    DeckSave::BuildingRecord plat;
                    plat.identity=snapshot.platform;
                    plat.instanceID=snapshot.instanceID;
                    plat.templateID=snapshot.templateID;
                    plat.homeX=snapshot.homeX;
                    plat.homeZ=snapshot.homeZ;
                    buildings.push_back(plat);
                }
            }
        }
        bool findBuilding(const std::string& uid,const std::string& model,DeckSave::BuildingRecord& out,unsigned int* outPlatformContainer=NULL)
        {
            Lock guard(mutex);
            if(!active() || !checked || buildings.empty()) return false;
            if(outPlatformContainer) *outPlatformContainer=platformContainer;
            for(size_t i=0;i<buildings.size();++i)
            {
                const DeckSave::BuildingRecord& rec=buildings[i];
                if(uid==rec.instanceID && model==rec.templateID) { out=rec;return true; }
            }
            return false;
        }
        void verifyState(const DeckSave::Identity& id,GameData* state)
        {
            Lock guard(mutex);
            if(active() && checked) verifiedStates[id]=reinterpret_cast<uintptr_t>(state);
        }
        bool lookupMount(GameData* state,const DeckSave::Identity& child,
            const DeckSave::Identity& parent,DeckZoneSave::LoadedRoom& out)
        {
            Lock guard(mutex);
            if(!active() || !checked) return false;
            const auto token=verifiedStates.find(child);
            if(token==verifiedStates.end() || token->second!=reinterpret_cast<uintptr_t>(state)) return false;
            const DeckSave::BuildingRecord* rec=DeckZoneSave::MountParent(buildings,child,parent);
            if(!rec) return false;
            const auto it=liveLoaded.find(LiveKey(rec->instanceID,rec->templateID));
            if(it==liveLoaded.end()) return false;
            out.saved=parent;out.live=it->second;out.uid=rec->instanceID;out.model=rec->templateID;
            return true;
        }
        // A light can stream before its building in another zone. Keep only
        // handles from the same verified load, never a pointer to an actor.
        bool waitForParent(GameData* state,const DeckSave::Identity& child,const DeckSave::Identity& parent,uintptr_t field)
        {
            Lock guard(mutex);
            if(!active() || !checked) return false;
            const auto edge=crossZone.find(child);
            const auto token=verifiedStates.find(child);
            if(edge==crossZone.end() || !DeckSave::Same(edge->second,parent) ||
                token==verifiedStates.end() || token->second!=reinterpret_cast<uintptr_t>(state)) return false;
            const DeckSave::BuildingRecord* rec=DeckZoneSave::MountParent(buildings,child,parent);
            if(!rec || liveLoaded.count(LiveKey(rec->instanceID,rec->templateID))) return false;
            const auto light=earlyLights.find(child);
            if(!field || light==earlyLights.end()) return false;
            light->second.field=field;
            waiting[child]=parent;
            return true;
        }
        bool earlyLight(uintptr_t field,EarlyLight& result)
        {
            Lock guard(mutex);
            if(!active() || !field || waiting.empty()) return false;
            for(auto it=earlyLights.begin();it!=earlyLights.end();++it)
                if(it->second.field==field && waiting.count(it->first))
                { result=it->second;return true; }
            return false;
        }
        bool pendingLight(const DeckSave::Identity& child,DeckSave::Identity& parent)
        {
            Lock guard(mutex);
            const auto it=waiting.find(child);
            if(!active() || it==waiting.end()) return false;
            parent=it->second;return true;
        }
        bool finishLight(const DeckSave::BuildingRecord& child,const DeckSave::Identity& savedParent,
            const DeckSave::Identity& before,const DeckSave::Identity& after,
            const DeckSave::Identity& parent,const DeckSave::Identity& mounted)
        {
            Lock guard(mutex);
            const auto it=liveLoaded.find(LiveKey(child.instanceID,child.templateID));
            return active() && checked && it!=liveLoaded.end() &&
                DeckLoadIdentity::CommitMount(waiting,child.identity,savedParent,before,after,parent,mounted,it->second);
        }
        void upsertRoom(const DeckZoneSave::LoadedRoom& room)
        {
            Lock guard(mutex);
            if(!active()) return;
            for(size_t i=0;i<rooms.size();++i)
            {
                if(DeckSave::Same(rooms[i].saved,room.saved)) { rooms[i]=room;return; }
            }
            if(rooms.size()<4096) rooms.push_back(room);
        }
        bool lookupRoom(const DeckSave::Identity& parent,const DeckSave::Identity& child,DeckZoneSave::LoadedRoom& out)
        {
            Lock guard(mutex);
            if(!active() || rooms.empty()) return false;
            const DeckZoneSave::LoadedRoom* found=DeckZoneSave::RoomFor(rooms,parent,child);
            if(!found) return false;
            out=*found;
            return true;
        }
        static std::string LiveKey(const std::string& uid,const std::string& model)
        { return uid+"\n"+model; }
        void recordLive(const std::string& uid,const std::string& model,const DeckSave::Identity& liveId)
        {
            Lock guard(mutex);
            if(!active() || uid.empty() || model.empty()) return;
            liveLoaded[LiveKey(uid,model)]=liveId;
        }
        bool lookupLive(const std::string& uid,const std::string& model,DeckSave::Identity& out)
        {
            Lock guard(mutex);
            if(!active() || liveLoaded.empty()) return false;
            const std::map<std::string,DeckSave::Identity>::const_iterator it=liveLoaded.find(LiveKey(uid,model));
            if(it==liveLoaded.end()) return false;
            out=it->second;
            return true;
        }
    } g_roomLoad;

    bool ShouldSkipStaleSavedBuilding(GameSaveState* save,GameData* data,const Ogre::Vector3& position)
    {
        if(!save || !data || !g_roomLoad.active()) return false;
        const std::string& uid=save->instanceID;
        const std::string& model=data->stringID;
        DeckSave::BuildingRecord rec; unsigned int platContainer=0;
        if(!g_roomLoad.findBuilding(uid,model,rec,&platContainer)) return false;
        GameData* state=save->getState(GAMESTATE_BUILDING);
        hand saved;
        if(!state || !g_roomHandleOriginal(state,saved,"handle")) return false;
        const DeckSave::Identity savedId=SaveIdentity(saved);
        DeckSave::Identity liveId;
        const bool hasLive=g_roomLoad.lookupLive(uid,model,liveId);
        bool liveExists=false;
        if(hasLive)
        {
            Building* existing=SavedHandle(liveId).getBuilding();
            liveExists=existing && !existing->isDestroyed() && VehicleUID(existing)==uid && TemplateID(existing)==model;
            if(liveExists)
            {
                std::ostringstream ev;ev<<"DECK_ROOM_SKIP_ALREADY_LOADED uid="<<uid
                    <<" live="<<liveId.container<<":"<<liveId.index;
                Record(ev.str());
                return true;
            }
        }
        DeckSave::Vector savedShipPos;
        const bool hasShipPos=g_roomLoad.shipPosition(savedShipPos);
        const DeckSave::Vector candPos(position.x,position.y,position.z);
        if(DeckSave::ShouldSkipStaleBuilding(savedId,rec.identity,platContainer,hasLive,liveId,liveExists,hasShipPos,savedShipPos,candPos))
        {
            std::ostringstream ev;ev<<"DECK_ROOM_SKIP_STALE_DUPLICATE uid="<<uid
                <<" saved="<<savedId.container<<":"<<savedId.index
                <<" expected="<<rec.identity.container<<":"<<rec.identity.index;
            if(hasShipPos && DeckSave::PositionValid(candPos))
            {
                const double dx=candPos.x-savedShipPos.x,dz=candPos.z-savedShipPos.z;
                ev<<" distXZ="<<sqrt(dx*dx+dz*dz);
            }
            Record(ev.str());
            return true;
        }
        const bool nearShip=hasShipPos && DeckSave::NearSavedShipXZ(savedShipPos,candPos);
        if(DeckSave::Same(savedId,rec.identity) || (nearShip && DeckSave::SameObjectIdentity(savedId,rec.identity)))
        {
            g_roomLoad.verifyState(savedId,state);
            if(!DeckSave::Same(savedId,rec.identity))
                g_roomLoad.verifyState(rec.identity,state);
        }
        return false;
    }

    void RememberLoadedRoom(GameSaveState* save,Building* b)
    {
        const std::string uid=VehicleUID(b);
        const std::string model=TemplateID(b);
        DeckSave::BuildingRecord rec;
        if(!g_roomLoad.findBuilding(uid,model,rec)) return;
        if(!ou || !ou->player || SafeBuildingFaction(b)!=ou->player->getFaction())
        { Record("DECK_ROOM_SKIP_FACTION uid="+uid);return; }
        GameData* state=save->getState(GAMESTATE_BUILDING);
        hand saved;
        if(!state || !g_roomHandleOriginal(state,saved,"handle"))
        { Record("DECK_ROOM_UNVERIFIED saved parent handle missing");return; }
        const DeckSave::Identity savedId=SaveIdentity(saved);
        DeckSave::Vector savedShipPos;
        const bool hasShipPos=g_roomLoad.shipPosition(savedShipPos);
        const bool nearShip=hasShipPos && DeckSave::NearSavedShipXZ(savedShipPos,DeckSave::Vector(b->pos.x,b->pos.y,b->pos.z));
        if(!DeckSave::Same(savedId,rec.identity) && !(nearShip && DeckSave::SameObjectIdentity(savedId,rec.identity)))
        { Record("DECK_ROOM_UNVERIFIED saved parent differs from metadata");return; }
        const DeckSave::Identity liveId=SaveIdentity(b->getHandle());
        g_roomLoad.recordLive(uid,model,liveId);
        DeckZoneSave::LoadedRoom room;room.saved=savedId;room.live=liveId;
        room.uid=uid;room.model=rec.templateID;
        for(unsigned int n=0;n<1024;++n)
        {
            std::ostringstream key;key<<"internalbuildings-"<<n;hand child;
            if(!g_roomHandleOriginal(state,child,key.str()) || child.type!=BUILDING || !child.container || !child.index) break;
            room.children.push_back(SaveIdentity(child));
        }
        if(!room.children.empty())
        {
            std::ostringstream ev;ev<<"DECK_ROOM_LOADED uid="<<uid<<" saved="<<room.saved.container<<":"<<room.saved.index
                <<" live="<<room.live.container<<":"<<room.live.index<<" links="<<room.children.size();Record(ev.str());
            g_roomLoad.upsertRoom(room);
            if(!DeckSave::Same(savedId,rec.identity))
            {
                DeckZoneSave::LoadedRoom alias=room;
                alias.saved=rec.identity;
                g_roomLoad.upsertRoom(alias);
            }
        }
    }

    bool RoomHandleHook(GameData* state,hand& out,const std::string& name)
    {
        const bool ok=g_roomHandleOriginal(state,out,name);
        void* const caller=_ReturnAddress();
        const bool isFactory=caller==g_roomParentCaller;
        const bool isFallbackState=(g_roomLoadFallbackCaller!=NULL && caller==g_roomLoadFallbackCaller);
        const bool isState=(caller==g_roomStateCaller) || isFallbackState;
        const bool isLightState=caller==g_lightStateCaller;
        const bool isTurretState=caller==g_turretStateCaller;
        const bool isMountState=isLightState || isTurretState;
        const bool mount=caller==g_mountFactoryCaller || isMountState;
        if(!ok || (!isFactory && !isState && !mount) || out.type!=BUILDING || !g_roomLoad.active() ||
            name!=(mount?"mounted":"isInsideBuilding")) return ok;
        const char* callerTag=isLightState?"light":(isTurretState?"turret":(isFallbackState?"state2":(isState?"state":"factory")));
        try
        {
            hand child;
            if(!g_roomHandleOriginal(state,child,"handle")) return ok;
            DeckZoneSave::LoadedRoom room;
            if(mount)
            {
                if(!g_roomLoad.lookupMount(state,SaveIdentity(child),SaveIdentity(out),room))
                {
                    if(isMountState && g_roomLoad.waitForParent(state,SaveIdentity(child),SaveIdentity(out),reinterpret_cast<uintptr_t>(&out)))
                    {
                        std::ostringstream wait;wait<<(isTurretState?"DECK_TURRET_WAIT child=":"DECK_LIGHT_WAIT child=")<<child.container<<":"<<child.index
                            <<" parent="<<out.container<<":"<<out.index;
                        Record(wait.str());
                        // An unresolved non-null mount makes native creation discard
                        // the child. Leave it unmounted until both ends are live.
                        out=hand();
                        return ok;
                    }
                    std::ostringstream miss;miss<<"DECK_MOUNT_UNRESOLVED child="<<child.container<<":"<<child.index
                        <<" parent="<<out.container<<":"<<out.index<<" caller="<<callerTag;
                    Record(miss.str());
                    return ok;
                }
            }
            else if(!g_roomLoad.lookupRoom(SaveIdentity(out),SaveIdentity(child),room)) return ok;
            const hand live=SavedHandle(room.live);
            Building* b=live.getBuilding();
            if(!b || (mount && b->isDestroyed()) || !ou || !ou->player || SafeBuildingFaction(b)!=ou->player->getFaction() ||
                VehicleUID(b)!=room.uid || TemplateID(b)!=room.model || !DeckSave::Same(SaveIdentity(b->getHandle()),room.live))
            { Record("DECK_ROOM_UNVERIFIED live parent unavailable");return ok; }
            const bool changed=!DeckSave::Same(room.saved,room.live);
            std::ostringstream ev;ev<<(mount?"DECK_MOUNT_PARENT uid=":"DECK_ROOM_PARENT uid=")<<room.uid
                <<(mount?" child=":" furniture=")<<child.container<<":"<<child.index
                <<" caller="<<callerTag<<" rebound="<<changed;
            Record(ev.str());
            if(changed) out=live; // Native reader output only, never mutate the saved GameData.
        }
        catch(...) { Record("DECK_ROOM_UNVERIFIED native lookup retained"); }
        return ok;
    }

    void InstallRoomLoad(intptr_t base)
    {
        g_roomParentCaller=reinterpret_cast<void*>(base+0x57C4EB);
        g_roomStateCaller=reinterpret_cast<void*>(base+0x5550CA);
        const bool ready=GAMESTATE_BUILDING==35 && offsetof(GameSaveState,states)==0x68 &&
            offsetof(GameSaveState,instanceID)==0x40 &&
            MatchesCode(base+0x57C464,0x100,0x69496B63U) &&
            MatchesCode(base+0x5550A0,0x40,0xEF6C52F3U) &&
            MatchesCode(base+0x6BCCB0,0x206,0x6E4E8DD2U) &&
            (g_zoneHandleFallbackReady || MatchesCode(base+0x9F8050,0x56,0x883E1612U)) &&
            KenshiLib::SUCCESS==KenshiLib::AddHook(base+0x6BCCB0,RoomHandleHook,&g_roomHandleOriginal);
        // Independent checks keep interior loading and sibling mount paths available.
        const bool roomFallback=ready && MatchesCode(base+0x55645C,0x38,0x2B66EEC8U);
        if(roomFallback)
            g_roomLoadFallbackCaller=reinterpret_cast<void*>(base+0x556480);
        const bool mounts=ready && MatchesCode(base+0x57C94D,0x5F,0x4E7D644BU) &&
            MatchesCode(base+0x2A1BE0,0x39,0x7DE683D9U);
        if(mounts)
        {
            g_mountFactoryCaller=reinterpret_cast<void*>(base+0x57C979);
            g_lightStateCaller=reinterpret_cast<void*>(base+0x2A1C06);
        }
        const bool turretMount=ready && MatchesCode(base+0x2A1E97,0x39,0xF46B3B6AU);
        if(turretMount)
            g_turretStateCaller=reinterpret_cast<void*>(base+0x2A1EBD);
        if(mounts || turretMount)
        {
            std::ostringstream mev;
            mev<<"DECK_MOUNT_LOAD_READY factory="<<(mounts?1:0)<<" light="<<(mounts?1:0)<<" turret="<<(turretMount?1:0);
            Record(mev.str());
        }
        else Record("DECK_MOUNT_LOAD_DISABLED native contract mismatch");
        if(ready)
        {
            std::ostringstream rev;
            rev<<"DECK_ROOM_READY factoryAndStateParent=1 fallbackStateParent="<<(roomFallback?1:0)<<" crossThread=1 reciprocalLinks=1";
            Record(rev.str());
        }
        else Record("DECK_ROOM_DISABLED native contract mismatch");
    }
