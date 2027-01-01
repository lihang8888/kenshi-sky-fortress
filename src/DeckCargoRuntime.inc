// SPDX-License-Identifier: GPL-3.0-or-later
// Native handles are resolved every time. Addresses below are identity tags,
// not references to be dereferenced after a pickup or a zone unload.
    struct CargoBinding
    {
        hand handle,support;
        TargetKey ship;
        DeckCargo::Anchor base;
        size_t actorTag,nodeTag;
        Ogre::Quaternion itemRot,nodeRot;
        DeckRigid::Matrix bodyRot;
        LONG epoch;
    };
    typedef std::map<TargetKey,CargoBinding> CargoTable;
    CargoTable g_deckCargo;
    bool CargoParts(Building* ship,const hand& h,Item*& item,void*& actor,Ogre::SceneNode*& node)
    {
        item=h.getItem();
        if(!item || !ReadableSpan(item,sizeof(Item)) || !(TargetKey(item->getHandle())==TargetKey(h)) ||
           item->isInInventory || item->itemGroup || !item->onGround() || !item->_isPhysical ||
           item->creatingPhysical || !item->physical || !ship->rootNode) return false;
        const intptr_t image=reinterpret_cast<intptr_t>(GetModuleHandleW(NULL));
        void* p=item->physical;
        if(!ReadableSpan(p,0x70) || NativeDeckProbe::At<intptr_t>(p,0)!=image+0x16DD9E8 ||
            (NativeDeckProbe::At<unsigned char>(p,0x68)!=0)==item->useDynamicPhysics || NativeDeckProbe::At<unsigned int>(p,0x58)!=1) return false;
        void** actors=NativeDeckProbe::At<void**>(p,0x60);
        if(!actors || !ReadableSpan(actors,sizeof(void*)) || !actors[0] || !ReadableSpan(actors[0],16)) return false;
        actor=actors[0];
        NativePlatformMotion::VerifyPoseModule(actor);
        if(!DeckCargo::SettledItem(actor,item->useDynamicPhysics)) return false;
        Ogre::Entity* entity=NativeDeckProbe::At<Ogre::Entity*>(p,0x20);
        if(!entity || !ReadableSpan(entity,sizeof(Ogre::Entity)) ||
           (item->physicalEntity && item->physicalEntity!=entity)) return false;
        node=entity->getParentSceneNode();
        if(!node || !ReadableSpan(node,sizeof(Ogre::SceneNode)) || node->getCreator()!=ship->rootNode->getCreator() ||
           node->numAttachedObjects()!=1 || node->getAttachedObject(0)!=entity || !node->getParentSceneNode()) return false;
        return true;
    }

    void TryBindDeckCargo(Building* ship,const hand& h)
    {
        if(!g_streamReady || !ou->physics || !NativeRigidApi::ready || g_loadRecoveryPending || GangwayOpen()) return;
        try
        {
            NativePlatformMotion::TryLock gate;
            if(!gate.locked() || !ou->physics->queuesAreClearMT()) return;
            Item* item=NULL;void* actor=NULL;Ogre::SceneNode* node=NULL;
            if(!CargoParts(ship,h,item,actor,node)) return;
            const Vector record=DeckLocalMotion::load(&item->pos);
            if(ou->zoneMgr->itemGrid.getFullKey(item->pos)!=item->spacialKey || item->spacialKey==~0U) return;
            physHit floor(true,true,item->pos.y-5);
            if(!TraceDeckFloor(ship,item->pos,0,floor,3.0f) || !floor.hit || floor._traceWasAborted ||
               !IsDeckHostOrChild(ship,floor.hitObject) || floor.normal.y<0.5f) return;
            CargoBinding row;
            const Ogre::Vector3 w=node->_getDerivedPositionUpdated()+node->getCreator()->getRelativeOrigin();
            const DeckRigid::Transform pose(Vector(),PositionOf(ship),LocalHeading(ship->getOrientation()));
            if(!row.base.bind(pose,record,NativePlatformMotion::Position(actor),DeckLocalMotion::load(&w),
                true,item->pos.y-floor.position.y)) return;
            row.handle=h;row.support=floor.hitObject;row.ship=TargetKey(ship->getHandle());
            row.actorTag=reinterpret_cast<size_t>(actor);row.nodeTag=reinterpret_cast<size_t>(node);
            const Ogre::Quaternion inv=ship->getOrientation().Inverse();
            row.itemRot=inv*item->rot;row.nodeRot=inv*node->_getDerivedOrientationUpdated();
            row.bodyRot=NativePlatformMotion::Orientation(actor).rotated(pose.inverse());
            row.epoch=InterlockedCompareExchange(&g_deckChildPhysicalEpoch,0,0);
            g_deckCargo.insert(std::make_pair(TargetKey(h),row));
            std::ostringstream event;
            event<<"DECK_CARGO_BIND item="<<h.index<<':'<<h.serial<<" quantity="<<item->quantity<<" sleeping="<<item->useDynamicPhysics;
            Record(event.str());
        }
        catch(...) { Record("DECK_CARGO_BIND failed=1"); }
    }

    bool ApplyDeckCargo(Building* ship,CargoBinding& row,const DeckRigid::Transform& pose)
    {
        if(!(row.ship==TargetKey(ship->getHandle())) || !IsDeckHostOrChild(ship,row.support) ||
           row.epoch!=InterlockedCompareExchange(&g_deckChildPhysicalEpoch,0,0)) return false;
        Item* item=NULL;void* actor=NULL;Ogre::SceneNode* node=NULL;
        if(!CargoParts(ship,row.handle,item,actor,node) || row.actorTag!=reinterpret_cast<size_t>(actor) ||
            row.nodeTag!=reinterpret_cast<size_t>(node)) return false;
        const Ogre::Vector3 before=item->pos,oldNode=node->getPosition();
        const Ogre::Quaternion rot=item->rot,oldRot=node->getOrientation();
        const bool fixed=item->fixedPhysicalPosition;
        const Vector physical=NativePlatformMotion::Position(actor);
        Vector p,body,visual;
        if(!row.base.project(pose,DeckLocalMotion::load(&before),physical,p,body,visual)) return false;
        const Ogre::Vector3 next(float(p.x),float(p.y),float(p.z));
        const unsigned int key=ou->zoneMgr->itemGrid.getFullKey(next);
        if(key==~0U || item->spacialKey!=ou->zoneMgr->itemGrid.getFullKey(before)) return false;
        const DeckRigid::Matrix prior=NativePlatformMotion::Orientation(actor),nextBody=row.bodyRot.rotated(pose);
        if(!nextBody.valid()) return false;
        Ogre::SceneNode* parent=node->getParentSceneNode();
        const Ogre::Vector3 local=parent->convertWorldToLocalPosition(
            Ogre::Vector3(float(visual.x),float(visual.y),float(visual.z))-node->getCreator()->getRelativeOrigin());
        const Ogre::Quaternion orientation=ship->getOrientation()*row.nodeRot;
        try
        {
            NativePlatformMotion::SetOrientation(actor,nextBody);
            NativePlatformMotion::SetPosition(actor,body);
            if(item->useDynamicPhysics) DeckCargo::RestoreSleep(actor);
            if(!DeckLocalMotion::same(NativePlatformMotion::Position(actor),body))
                throw std::runtime_error("cargo pose readback");
            node->setPosition(local);
            node->setOrientation(node->getInheritOrientation()?parent->convertWorldToLocalOrientation(orientation):orientation);
            item->setPositionRotation(next,ship->getOrientation()*row.itemRot,item->useDynamicPhysics?fixed:true);
            if(item->spacialKey!=key) ou->zoneMgr->itemGrid.update(item);
            if(item->spacialKey!=key || !DeckLocalMotion::same(DeckLocalMotion::load(&item->pos),p))
                throw std::runtime_error("cargo grid readback");
            row.base.expected=p;row.base.expectedActor=body;
            return true;
        }
        catch(...)
        {
            NativePlatformMotion::SetOrientation(actor,prior);NativePlatformMotion::SetPosition(actor,physical);
            if(item->useDynamicPhysics) DeckCargo::RestoreSleep(actor);
            node->setPosition(oldNode);node->setOrientation(oldRot);
            item->setPositionRotation(before,rot,fixed);
            if(item->spacialKey!=ou->zoneMgr->itemGrid.getFullKey(before)) ou->zoneMgr->itemGrid.update(item);
            Record("DECK_CARGO_ROLLBACK");return false;
        }
    }
    void PublishDeckCargo(Building* ship)
    {
        if(g_deckCargo.empty() || !ship || !ou || !ou->physics || !ou->zoneMgr || !g_streamReady ||
           !ship->isPhysical() || ou->isLoadingFromASaveGame() || g_loadRecoveryPending) return;
        try
        {
            NativePlatformMotion::TryLock gate;
            if(!gate.locked() || !ou->physics->queuesAreClearMT()) return;
            if(GangwayOpen() || !OwnVehicle(ship)) { g_deckCargo.clear();return; }
            const DeckRigid::Transform pose(Vector(),PositionOf(ship),LocalHeading(ship->getOrientation()));
            size_t lost=0;
            for(CargoTable::iterator it=g_deckCargo.begin();it!=g_deckCargo.end();)
            {
                bool ok=false;
                try { ok=ApplyDeckCargo(ship,it->second,pose); } catch(...) {}
                if(ok) ++it;
                else { g_deckCargo.erase(it++);++lost; }
            }
            if(lost)
            {
                std::ostringstream event;event<<"DECK_CARGO_RELEASE count="<<lost<<" kept="<<g_deckCargo.size();
                Record(event.str());
            }
        }
        catch(...) { Record("DECK_CARGO_FRAME unavailable=1"); }
    }
    const char* const DECK_CARGO_FILE="floating-base-movement-lab.cargo";
    std::vector<DeckCargo::Record> g_cargoRecovery;
    DWORD g_cargoAttempt=0;
    unsigned int g_cargoRetries=0;

    void WriteDeckCargo(Building* ship,const DeckSave::Snapshot& snapshot)
    {
        SaveFileSystem* fs=SaveFileSystem::getSingleton();
        if(!fs) return;
        std::vector<DeckCargo::Record> rows,checked;
        if(snapshot.present && !g_loadRecoveryPending && ship && OwnVehicle(ship) && ship->isPhysical() &&
            PersistentUID(ship)==snapshot.instanceID && DeckSave::Same(SaveIdentity(ship->getHandle()),snapshot.platform))
        {
            CaptureDeckLooseItems(ship,true);
            for(CargoTable::const_iterator i=g_deckCargo.begin();i!=g_deckCargo.end();++i)
            {
                const CargoBinding& row=i->second;
                Item* item=row.handle.getItem();
                if(!(row.ship==TargetKey(ship->getHandle())) || !item || !item->onGround() || item->isInInventory ||
                   item->itemGroup || !DeckLocalMotion::same(DeckLocalMotion::load(&item->pos),row.base.expected)) continue;
                InstanceID* id=item->getInstanceID();
                if(!id || id->uid.empty()) continue;
                DeckCargo::Record r;
                r.id=SaveIdentity(row.handle);r.uid=id->uid;r.type=TemplateID(item);
                r.local=row.base.item;r.quantity=item->quantity;
                if(r.valid()) rows.push_back(r);
            }
        }
        if(rows.empty() && !fs->fileExists(DECK_CARGO_FILE)) return;
        const std::string meta=DeckSave::Encode(snapshot),bytes=DeckCargo::encode(meta,rows);
        const bool ok=DeckCargo::decode(meta,bytes,checked) && WriteDeckBytes(DECK_CARGO_FILE,bytes);
        if(!ok && fs->fileExists(DECK_CARGO_FILE)) fs->deleteFile(DECK_CARGO_FILE);
        std::ostringstream ev;ev<<"DECK_CARGO_SAVE rows="<<rows.size()<<" ok="<<ok;Record(ev.str());
    }
    void ReadDeckCargo(const std::string& metadata)
    {
        g_cargoRecovery.clear();g_cargoAttempt=0;g_cargoRetries=0;
        SaveFileSystem* fs=SaveFileSystem::getSingleton();
        if(!fs || !fs->fileExists(DECK_CARGO_FILE)) return;
        std::string bytes,why;
        const bool ok=ReadDeckBytes(NativeSavePath(fs->readFile(DECK_CARGO_FILE)),bytes,why) &&
            DeckCargo::decode(metadata,bytes,g_cargoRecovery);
        std::ostringstream ev;ev<<"DECK_CARGO_LOAD rows="<<g_cargoRecovery.size()<<" ok="<<ok;Record(ev.str());
    }

    // Reconcile height only for a positively identified, uncollected native
    // stack at its saved horizontal location. Never spawn or duplicate items.
    bool RecoverCargoRow(Building* ship,const DeckCargo::Record& r,const DeckRigid::Transform& pose)
    {
        const hand h=SavedHandle(r.id);
        Item* item=NULL;void* actor=NULL;Ogre::SceneNode* node=NULL;
        if(!CargoParts(ship,h,item,actor,node)) return false;
        InstanceID* id=item->getInstanceID();
        if(!id) return false;
        const Vector actual=DeckLocalMotion::load(&item->pos),target=pose.point(r.local),d=target-actual;
        if(!DeckCargo::mayRestore(r,id->uid,TemplateID(item),item->quantity,actual,target)) return true;
        physHit current(true,true,item->pos.y-5);
        if(TraceDeckFloor(ship,item->pos,0,current,2.0f) || current._traceWasAborted) return true;
        Ogre::Vector3 next(float(target.x),float(target.y),float(target.z));
        physHit floor(true,true,next.y-5);
        if(!TraceDeckFloor(ship,next,0,floor,3.0f) || !floor.hit || floor._traceWasAborted ||
            !IsDeckHostOrChild(ship,floor.hitObject) || floor.normal.y<0.5f) return false;
        CargoBinding row;
        row.ship=TargetKey(ship->getHandle());row.handle=h;row.support=floor.hitObject;
        row.epoch=InterlockedCompareExchange(&g_deckChildPhysicalEpoch,0,0);
        const Vector physical=NativePlatformMotion::Position(actor);
        const Ogre::Vector3 w=node->_getDerivedPositionUpdated()+node->getCreator()->getRelativeOrigin();
        if(!row.base.bind(pose,target,physical+d,DeckLocalMotion::load(&w)+d,true,target.y-floor.position.y)) return true;
        row.base.expected=actual;row.base.expectedActor=physical;
        row.actorTag=reinterpret_cast<size_t>(actor);row.nodeTag=reinterpret_cast<size_t>(node);
        const Ogre::Quaternion inv=ship->getOrientation().Inverse();
        row.itemRot=inv*item->rot;row.nodeRot=inv*node->_getDerivedOrientationUpdated();
        row.bodyRot=NativePlatformMotion::Orientation(actor).rotated(pose.inverse());
        if(ApplyDeckCargo(ship,row,pose)) Record("DECK_CARGO_HEIGHT uid="+r.uid);
        return true;
    }
    void RecoverDeckCargo()
    {
        if(g_loadRecoveryPending || !ou->physics || !g_streamReady || !NativeRigidApi::ready) return;
        if(FlightMotionActive() || GangwayOpen()) { g_cargoRecovery.clear();return; }
        const DWORD now=GetTickCount();
        if(g_cargoAttempt && DWORD(now-g_cargoAttempt)<500UL) return;
        g_cargoAttempt=now;
        if(++g_cargoRetries>40) { g_cargoRecovery.clear();return; }
        Building* b=g_target.getBuilding();
        if(!b || !OwnVehicle(b) || !b->isPhysical() || VehicleUID(b)!=g_loadSnapshot.instanceID ||
           !DeckCharacterPolicy::SamePlatformPose(PositionOf(b),g_loadSnapshot.position)) return;
        NativePlatformMotion::TryLock gate;
        if(!gate.locked() || !ou->physics->queuesAreClearMT()) return;
        const DeckRigid::Transform pose(Vector(),PositionOf(b),LocalHeading(b->getOrientation()));
        for(size_t i=g_cargoRecovery.size();i;--i)
        {
            try { if(!RecoverCargoRow(b,g_cargoRecovery[i-1],pose)) continue; }
            catch(...) { Record("DECK_CARGO_HEIGHT unavailable=1"); }
            g_cargoRecovery.erase(g_cargoRecovery.begin()+i-1);
        }
    }
