// SPDX-License-Identifier: GPL-3.0-or-later
// Deck exterior UsageNode validation exemption & empty-list rescue.
    bool g_usageNodeHooksReady = false;

    typedef void (*UsageNodeValidateFn)(UsageNode*);
    typedef void (*BuildingUpdateUsageNodesFn)(Building*);
    typedef RootObject* (*PhysUserDataToObjectFn)(void*);

    UsageNodeValidateFn g_usageNodeValidateOriginal = NULL;
    BuildingUpdateUsageNodesFn g_buildingUpdateUsageNodesOriginal = NULL;
    BuildingUpdateUsageNodesFn g_buildingForceValidUsageNodesOriginal = NULL;
    PhysUserDataToObjectFn g_physUserDataToObject = NULL;

    struct UsageNodeThreadSlot
    {
        DWORD tid;
        Building* forceBuilding;
        bool sawVehicle;
        int depth;
        UsageNodeThreadSlot() : tid(0), forceBuilding(NULL), sawVehicle(false), depth(0) {}
    };

    struct UsageNodeScopeRegistry
    {
        CRITICAL_SECTION lock;
        UsageNodeThreadSlot slots[16];
        UsageNodeScopeRegistry() { InitializeCriticalSection(&lock); }
        ~UsageNodeScopeRegistry() { DeleteCriticalSection(&lock); }

        int acquireSlotLocked(DWORD tid)
        {
            for(int i = 0; i < 16; ++i)
                if(slots[i].tid == tid) return i;
            for(int i = 0; i < 16; ++i)
                if(slots[i].tid == 0)
                {
                    slots[i] = UsageNodeThreadSlot();
                    slots[i].tid = tid;
                    return i;
                }
            return -1;
        }

        void push()
        {
            const DWORD tid = GetCurrentThreadId();
            EnterCriticalSection(&lock);
            const int idx = acquireSlotLocked(tid);
            if(idx >= 0)
            {
                if(slots[idx].depth == 0) slots[idx].sawVehicle = false;
                ++slots[idx].depth;
            }
            LeaveCriticalSection(&lock);
        }

        bool pop()
        {
            const DWORD tid = GetCurrentThreadId();
            bool saw = false;
            EnterCriticalSection(&lock);
            for(int i = 0; i < 16; ++i)
            {
                if(slots[i].tid == tid)
                {
                    saw = slots[i].sawVehicle;
                    if(slots[i].depth > 0) --slots[i].depth;
                    if(slots[i].depth == 0 && !slots[i].forceBuilding)
                        slots[i] = UsageNodeThreadSlot();
                    break;
                }
            }
            LeaveCriticalSection(&lock);
            return saw;
        }

        void markSawVehicle()
        {
            const DWORD tid = GetCurrentThreadId();
            EnterCriticalSection(&lock);
            for(int i = 0; i < 16; ++i)
            {
                if(slots[i].tid == tid) { slots[i].sawVehicle = true; break; }
            }
            LeaveCriticalSection(&lock);
        }

        Building* getForceBuilding()
        {
            const DWORD tid = GetCurrentThreadId();
            Building* b = NULL;
            EnterCriticalSection(&lock);
            for(int i = 0; i < 16; ++i)
            {
                if(slots[i].tid == tid) { b = slots[i].forceBuilding; break; }
            }
            LeaveCriticalSection(&lock);
            return b;
        }

        void setForceBuilding(Building* b)
        {
            const DWORD tid = GetCurrentThreadId();
            EnterCriticalSection(&lock);
            const int idx = acquireSlotLocked(tid);
            if(idx >= 0)
            {
                slots[idx].forceBuilding = b;
                if(!b && slots[idx].depth == 0) slots[idx] = UsageNodeThreadSlot();
            }
            LeaveCriticalSection(&lock);
        }
    } g_usageNodeScopes;

    bool IsDrivableVehicleBuilding(Building* b)
    {
        if(!b || !ReadableSpan(b, sizeof(Building)) || b->isDestroyed() || b->isDoor() || b->imADoor)
            return false;
        return VehicleCatalog::Drivable(TemplateID(b));
    }

    bool BuildingNearLoadedVehicleDeck(Building* cb, Building* host)
    {
        if(!cb || !host || cb == host || !IsDrivableVehicleBuilding(host)) return false;
        const Ogre::Vector3 local = host->getOrientation().Inverse() * (cb->pos - host->pos);
        if(cb->pos.y < host->pos.y - 30.0f || cb->pos.y > host->pos.y + 420.0f)
            return (cb->getBuildingClass()==BCTYPE_TURRET && TemplateID(host)=="100005-FloatingBaseMovementLab.mod" &&
                SkyBattery::lowerSaved(TemplateID(cb),local.x,local.y,local.z)) ||
                (DeckPlacementSnap::GunUsageSlot(local.x,local.y,local.z,cb->getBuildingClass()==BCTYPE_TURRET,
                TemplateID(host)=="100005-FloatingBaseMovementLab.mod") && cb->getMountedBuilding().getBuilding()==host);
        return fabs(local.x) <= 580.0f && fabs(local.z) <= 680.0f;
    }

    bool IsBuildingOnLoadedVehicleDeck(Building* cb)
    {
        if(!cb || !ReadableSpan(cb, sizeof(Building)) || IsDrivableVehicleBuilding(cb)) return false;
        const TargetKey cbKey(cb->getHandle());
        for(std::map<std::string, std::set<TargetKey> >::const_iterator it = g_deckChildKeySet.begin();
            it != g_deckChildKeySet.end(); ++it)
        {
            if(it->second.find(cbKey) != it->second.end()) return true;
        }
        if(g_loadSnapshot.present)
        {
            if(cb->getBuildingClass()==BCTYPE_TURRET &&
               g_loadSnapshot.templateID=="100005-FloatingBaseMovementLab.mod")
            {
                const std::string uid=VehicleUID(cb);
                for(size_t i=0;!uid.empty() && i<g_loadSnapshot.buildings.size();++i)
                {
                    const DeckSave::BuildingRecord& rec=g_loadSnapshot.buildings[i];
                    if(uid!=rec.instanceID || TemplateID(cb)!=rec.templateID) continue;
                    const Vector& p=rec.localPosition;
                    if((DeckPlacementSnap::GunUsageSlot(p.x,p.y,p.z,true,true) || SkyBattery::lowerSaved(rec.templateID,p.x,p.y,p.z)) &&
                       DeckSave::Same(SaveIdentity(cb->getHandle()),rec.identity)) return true;
                    break;
                }
            }
            const Ogre::Vector3 snapPos(
                static_cast<float>(g_loadSnapshot.position.x),
                static_cast<float>(g_loadSnapshot.position.y),
                static_cast<float>(g_loadSnapshot.position.z));
            if(cb->pos.y >= snapPos.y - 30.0f && cb->pos.y <= snapPos.y + 420.0f)
            {
                const Ogre::Quaternion snapRot(
                    static_cast<float>(g_loadSnapshot.w),
                    static_cast<float>(g_loadSnapshot.x),
                    static_cast<float>(g_loadSnapshot.y),
                    static_cast<float>(g_loadSnapshot.z));
                const Ogre::Vector3 local = snapRot.Inverse() * (cb->pos - snapPos);
                if(fabs(local.x) <= 580.0f && fabs(local.z) <= 680.0f) return true;
            }
        }
        if(Building* target = g_target.getBuilding())
        {
            if(BuildingNearLoadedVehicleDeck(cb, target)) return true;
        }
        for(std::map<std::string, hand>::const_iterator vit = g_vehicles.begin(); vit != g_vehicles.end(); ++vit)
        {
            if(BuildingNearLoadedVehicleDeck(cb, vit->second.getBuilding())) return true;
        }
        std::vector<hand> created;
        g_createdVehicles.read(created);
        for(size_t i = 0; i < created.size(); ++i)
        {
            if(BuildingNearLoadedVehicleDeck(cb, created[i].getBuilding())) return true;
        }
        return false;
    }

    void UsageNodeValidateHook(UsageNode* self)
    {
        g_usageNodeValidateOriginal(self);
        if(!self || !ReadableSpan(self, 0x1B0)) return;
        if(NativeDeckProbe::At<unsigned char>(self, 0x170) != 0) return;

        Building* owner = NativeDeckProbe::At<hand>(self, 0xD0).getBuilding();
        if(!owner || !ReadableSpan(owner, sizeof(Building)) || IsDrivableVehicleBuilding(owner)) return;

        if(g_usageNodeScopes.getForceBuilding() == owner)
        {
            *(reinterpret_cast<unsigned char*>(self) + 0x170) = 1;
            *(reinterpret_cast<unsigned char*>(self) + 0x171) = 0;
            InterlockedIncrement(&g_usageNodesForcePreserved);
            return;
        }

        if(!ou || !ou->physics) return;
        void* scene = NativeDeckProbe::At<void*>(ou->physics, 0xE8);
        if(!scene) return;

        bool sawVehicle = false;
        bool blockedByOther = false;
        unsigned int n = 0;
        try
        {
            NativeVehicleCollision::Method(scene, 0x398);
            void* shapes[64];
            const void* obb = reinterpret_cast<const char*>(self) + 0x174;
            typedef unsigned int (*OverlapOBBCall)(void*, const void*, int, unsigned int, void**, void*, unsigned int, const void*, bool);
            n = reinterpret_cast<OverlapOBBCall>((*reinterpret_cast<void***>(scene))[0x398 / 8])(
                scene, obb, 3, 64U, shapes, NULL, 0x87FDE40U, NULL, true);

            Building* enclosing = owner->isInsideBuilding.getBuilding();
            const unsigned int count = (std::min)(n, 64U);
            for(unsigned int i = 0; i < count; ++i)
            {
                void* shape = shapes[i];
                if(!shape) continue;
                NativeVehicleCollision::Method(shape, 0x100);
                const bool overlaps = reinterpret_cast<bool (*)(void*, const void*)>(
                    (*reinterpret_cast<void***>(shape))[0x100 / 8])(shape, obb);
                if(!overlaps) continue;
                NativeVehicleCollision::Method(shape, 8);
                void* actor = reinterpret_cast<void* (*)(void*)>((*reinterpret_cast<void***>(shape))[1])(shape);
                void* ud = (actor && ReadableSpan(actor, 0x10)) ? NativeDeckProbe::At<void*>(actor, 8) : NULL;
                RootObject* hitObj = g_physUserDataToObject ? g_physUserDataToObject(ud) : NULL;
                Building* hitBld = (hitObj && ReadableSpan(hitObj, sizeof(RootObject)) && hitObj->getDataType() == BUILDING)
                    ? static_cast<Building*>(hitObj) : NULL;
                if(hitBld == owner) continue;
                if(hitBld && IsDrivableVehicleBuilding(hitBld)) { sawVehicle = true; continue; }
                if(hitBld && enclosing && hitBld == enclosing) continue;
                blockedByOther = true;
            }
        }
        catch(...)
        {
            return;
        }

        const bool onDeck = sawVehicle || IsBuildingOnLoadedVehicleDeck(owner);
        if(onDeck) g_usageNodeScopes.markSawVehicle();
        if(onDeck && !blockedByOther && n < 64U)
        {
            *(reinterpret_cast<unsigned char*>(self) + 0x170) = 1;
            *(reinterpret_cast<unsigned char*>(self) + 0x171) = 0;
            InterlockedIncrement(&g_usageNodesVehicleExempted);
        }
    }

    void RunProtectedUsageNodeUpdate(Building* self, BuildingUpdateUsageNodesFn original)
    {
        if(!original) return;
        if(!self || !ReadableSpan(self, sizeof(Building)) || IsDrivableVehicleBuilding(self))
        {
            original(self);
            return;
        }
        if(g_usageNodeScopes.getForceBuilding() == self)
        {
            original(self);
            return;
        }

        std::vector<UsageNode*> prevNodes;
        const unsigned int beforeCount = self->usageNodes.count;
        if(beforeCount > 0 && beforeCount <= 128 && beforeCount <= self->usageNodes.maxSize &&
            ReadableSpan(self->usageNodes.stuff, beforeCount * sizeof(UsageNode*)))
        {
            prevNodes.reserve(beforeCount);
            for(unsigned int i = 0; i < beforeCount; ++i)
                prevNodes.push_back(self->usageNodes[i]);
        }

        g_usageNodeScopes.push();
        original(self);
        const bool sawVehicle = g_usageNodeScopes.pop();

        if(self->usageNodes.count == 0 && !prevNodes.empty() &&
            (sawVehicle || IsBuildingOnLoadedVehicleDeck(self)) &&
            self->usageNodes.stuff && self->usageNodes.maxSize >= prevNodes.size() &&
            ReadableSpan(self->usageNodes.stuff, prevNodes.size() * sizeof(UsageNode*)))
        {
            for(size_t i = 0; i < prevNodes.size(); ++i)
                self->usageNodes.stuff[i] = prevNodes[i];
            self->usageNodes.count = static_cast<unsigned int>(prevNodes.size());
            g_usageNodeScopes.setForceBuilding(self);
            original(self);
            g_usageNodeScopes.setForceBuilding(NULL);
            InterlockedIncrement(&g_usageNodesBuildingsRescued);
            InterlockedIncrement(&g_usageNodeCacheEpoch);
        }
        else if(beforeCount != self->usageNodes.count)
        {
            InterlockedIncrement(&g_usageNodeCacheEpoch);
        }
    }

    void BuildingUpdateUsageNodesHook(Building* self)
    {
        RunProtectedUsageNodeUpdate(self, g_buildingUpdateUsageNodesOriginal);
    }

    void BuildingForceValidUsageNodesHook(Building* self)
    {
        RunProtectedUsageNodeUpdate(self, g_buildingForceValidUsageNodesOriginal);
    }

    void InstallDeckUsageNodeHooks(intptr_t base)
    {
        const bool sigOk =
            MatchesCode(base + 0x388ED0, 0x40, 0x2ECA7E89U) &&
            MatchesCode(base + 0x54ED30, 0x40, 0x086D8A3CU) &&
            MatchesCode(base + 0x54F040, 0x40, 0xCCE74FC9U) &&
            MatchesCode(base + 0x7E42C0, 0x40, 0x0181BFEAU);
        if(!sigOk)
        {
            Record("DECK_USAGE_NODES_HOOK_DISABLED reason=signature_mismatch");
            return;
        }
        g_physUserDataToObject = reinterpret_cast<PhysUserDataToObjectFn>(base + 0x7E42C0);
        const bool hooked =
            KenshiLib::SUCCESS == KenshiLib::AddHook(base + 0x388ED0, UsageNodeValidateHook, &g_usageNodeValidateOriginal) &&
            KenshiLib::SUCCESS == KenshiLib::AddHook(base + 0x54ED30, BuildingUpdateUsageNodesHook, &g_buildingUpdateUsageNodesOriginal) &&
            KenshiLib::SUCCESS == KenshiLib::AddHook(base + 0x54F040, BuildingForceValidUsageNodesHook, &g_buildingForceValidUsageNodesOriginal);
        g_usageNodeHooksReady = hooked;
        Record(hooked
            ? "DECK_USAGE_NODES_HOOK_READY validate=1 update=1 forceValid=1"
            : "DECK_USAGE_NODES_HOOK_DISABLED reason=add_hook_failed");
    }
