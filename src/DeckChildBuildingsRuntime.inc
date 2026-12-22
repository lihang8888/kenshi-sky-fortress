// SPDX-License-Identifier: GPL-3.0-or-later
// Deck-built child building discovery, collider synchronization, and atomic pose helpers.
    std::map<std::string, std::vector<hand> > g_deckChildHandles;
    std::map<std::string, std::set<TargetKey> > g_deckChildKeySet;
    std::set<TargetKey> g_verifiedPowerProducers;
    DWORD g_deckChildUnsupportedLogStamp = 0;

    struct DeckChildCache
    {
        std::string hostUID;
        DWORD stampMs;
        LONG physicalEpoch;
        bool dirty;
        std::vector<Building*> buildings;
        std::vector<TargetKey> sortedKeys;
        DeckChildCache() : stampMs(0), physicalEpoch(-1), dirty(true) {}
        void invalidate() { dirty = true; }
        void clear() { hostUID.clear(); stampMs = 0; physicalEpoch = -1; dirty = true; buildings.clear(); sortedKeys.clear(); }
    } g_deckChildCache;

    void InvalidateDeckChildCache()
    {
        g_deckChildCache.invalidate();
        InterlockedIncrement(&g_usageNodeCacheEpoch);
    }

    void ClearDeckChildBuildings()
    {
        g_deckChildHandles.clear();
        g_deckChildKeySet.clear();
        g_verifiedPowerProducers.clear();
        g_deckChildUnsupportedLogStamp = 0;
        g_deckChildCache.clear();
    }

    bool EnsureDeckChildPowerRegistration(Building* host, Building* child)
    {
        if(!OwnVehicle(host) || !child || child == host || child->isDestroyed() || !child->isPhysical())
            return false;
        const Building::ConstructionState* bstate = child->getBuildState();
        if(bstate && (!bstate->isComplete || bstate->isDismantled))
            return false;
        Town* town = PlayerShipTown(host);
        if(!town || !ou || !ou->player)
            return false;
        if(SafeBuildingFaction(child) != ou->player->getFaction())
            return false;
        UseableStuff* u = child->getUseableStuff();
        if(!u)
            return false;
        if(child->_town.isNull() && !host->_town.isNull())
            child->_town = host->_town;
        const TargetKey townKey(town->getHandle());
        TownBase* childTown = child->getTown();
        if(!(TargetKey(child->_town) == townKey) && childTown != town)
            return false;
        if(!u->isPowerOn())
            return false;

        const bool consumes = u->_powerOutputMax < 0.0f;
        const bool isBattery = u->isBattery();
        const bool produces = !isBattery && u->_powerOutputMax > 0.0f;
        if(!consumes && !produces && !isBattery)
            return false;

        const hand ch = u->getHandle();
        const TargetKey chKey(ch);
        bool needsAdd = false;
        if(consumes)
        {
            bool foundUser = false;
            for(size_t i = 0; i < town->powerInList.size(); ++i)
            {
                if(TargetKey(town->powerInList[i]) == chKey) { foundUser = true; break; }
            }
            if(!foundUser) needsAdd = true;
        }
        if((produces || isBattery) && g_verifiedPowerProducers.find(chKey) == g_verifiedPowerProducers.end())
        {
            g_verifiedPowerProducers.insert(chKey);
            needsAdd = true;
        }
        if(!needsAdd)
            return false;

        town->addBuilding(u, consumes, produces, isBattery);
        return true;
    }

    size_t SyncDeckChildrenPowerGrid(Building* host)
    {
        if(!OwnVehicle(host) || !PlayerShipTown(host)) return 0;
        const std::string uid = VehicleUID(host);
        if(uid.empty()) return 0;
        const std::map<std::string, std::vector<hand> >::const_iterator it = g_deckChildHandles.find(uid);
        if(it == g_deckChildHandles.end()) return 0;
        size_t rebound = 0;
        for(size_t i = 0; i < it->second.size(); ++i)
        {
            Building* cb = it->second[i].getBuilding();
            if(cb && EnsureDeckChildPowerRegistration(host, cb))
                ++rebound;
        }
        return rebound;
    }

    void RegisterDeckChildBuilding(Building* host, Building* child)
    {
        if(!OwnVehicle(host) || !child || child == host) return;
        const std::string uid = VehicleUID(host);
        if(uid.empty()) return;
        const hand ch = child->getHandle();
        g_trackedShipDeckScope.addHandle(host->getHandle());
        g_trackedShipDeckScope.addHandle(ch);
        if(child->isPhysical()) g_liveBuildingHandles.record(child, ch);
        const TargetKey tk(ch);
        std::set<TargetKey>& keySet = g_deckChildKeySet[uid];
        if(keySet.find(tk) != keySet.end()) return;
        std::vector<hand>& list = g_deckChildHandles[uid];
        if(list.size() < 16384)
        {
            list.push_back(ch);
            keySet.insert(tk);
            if(g_deckChildCache.hostUID == uid) g_deckChildCache.invalidate();
            EnsureDeckChildPowerRegistration(host, child);
        }
    }

    bool DeckChildHullValid(void* hull, intptr_t base, const char*& rejectReason)
    {
        if(!hull) return true;
        if(!ReadableSpan(hull, 0x6C)) { rejectReason = "collider_unreadable"; return false; }
        bool isDoorHull = false;
        if(!NativePlatformMotion::AcceptedHullVtable(NativeDeckProbe::At<intptr_t>(hull, 0), base, isDoorHull))
        { rejectReason = "unsupported_collider_vtable"; return false; }
        if(isDoorHull && !ReadableSpan(hull, 0x8C))
        { rejectReason = "door_collider_unreadable"; return false; }
        NativeColliderState::LoadedArray state;
        state.loaded = NativeDeckProbe::At<unsigned char>(hull, 0x11) != 0;
        state.staticCollider = NativeDeckProbe::At<unsigned char>(hull, 0x68) != 0;
        state.constructionPending = NativeDeckProbe::At<void*>(hull, 8) != NULL;
        state.count = NativeDeckProbe::At<unsigned int>(hull, 0x58);
        state.capacity = NativeDeckProbe::At<unsigned int>(hull, 0x5C);
        void** pointers = NativeDeckProbe::At<void**>(hull, 0x60);
        state.pointersAvailable = pointers != NULL;
        if(const char* rej = state.rejection(isDoorHull)) { rejectReason = rej; return false; }
        if(state.count && !ReadableSpan(pointers, state.count * sizeof(void*)))
        { rejectReason = "actor_storage_unreadable"; return false; }
        return true;
    }

    bool DeckChildCollectionValid(PhysicsCollection* col, intptr_t base, const char*& rejectReason)
    {
        if(!col) return true;
        if(!ReadableSpan(col, sizeof(PhysicsCollection)))
        { rejectReason = "collection_unreadable"; return false; }
        const lektor<SimplePhysXEntity*>& parts = col->parts;
        if(parts.count > 64 || parts.count > parts.maxSize || parts.maxSize > 65536 ||
            (parts.count && !ReadableSpan(parts.stuff, parts.count * sizeof(SimplePhysXEntity*))))
        { rejectReason = "too_many_or_invalid_parts"; return false; }
        for(unsigned int i = 0; i < parts.count; ++i)
        {
            if(!DeckChildHullValid(parts[i], base, rejectReason)) return false;
        }
        return true;
    }

    bool DeckChildCollidersValid(Building* child, intptr_t base, const char*& rejectReason)
    {
        if(!ReadableSpan(child, sizeof(Building)))
        { rejectReason = "building_unreadable"; return false; }
        if(child->isPhysical() && child->physical)
        {
            if(!DeckChildCollectionValid(child->physical, base, rejectReason)) return false;
        }
        if(child->myInterior)
        {
            if(!ReadableSpan(child->myInterior, 0x168) || NativeDeckProbe::At<void*>(child->myInterior, 0) != child)
            { rejectReason = "interior_unreadable_or_owner_mismatch"; return false; }
            PhysicsCollection* interiorPhys = NativeDeckProbe::At<PhysicsCollection*>(child->myInterior, 0x10);
            if(!DeckChildCollectionValid(interiorPhys, base, rejectReason)) return false;
        }
        if(child->triggerVolume)
        {
            if(!DeckChildHullValid(child->triggerVolume, base, rejectReason)) return false;
        }
        if(child->getBuildingClass() == BCTYPE_FARM && ReadableSpan(child, 0x508))
        {
            void* farmHull = *reinterpret_cast<void* const*>(reinterpret_cast<const char*>(child) + 0x500);
            bool unusedDoor = false;
            if(farmHull && ReadableSpan(farmHull, sizeof(intptr_t)) &&
                NativePlatformMotion::AcceptedHullVtable(NativeDeckProbe::At<intptr_t>(farmHull, 0), base, unusedDoor))
            {
                if(!DeckChildHullValid(farmHull, base, rejectReason)) return false;
            }
        }
        return true;
    }

    bool IsDuplicateVehicleClone(Building* host, Building* other)
    {
        if(!host || !other || other == host || !OwnVehicle(other)) return false;
        const std::string hostUID = VehicleUID(host);
        if(hostUID.empty() || VehicleUID(other) != hostUID) return false;
        return (other->pos - host->pos).squaredLength() <= 4.0f;
    }

    bool DeckChildEligible(Building* host, Building* child, float deckTopY, intptr_t base,
        bool requireDeckBounds, const char*& rejectReason)
    {
        rejectReason = NULL;
        if(!host || !child || child == host || !ReadableSpan(child, sizeof(Building)) || child->isDestroyed())
            return false;
        if(OwnVehicle(child) && !IsDuplicateVehicleClone(host, child))
            return false;
        const Building::ConstructionState* bstate = child->getBuildState();
        if(bstate && bstate->isDismantled) return false;
        if(requireDeckBounds)
        {
            if(SafeBuildingFaction(child) != SafeBuildingFaction(host)) return false;
            const bool directlyMountedOnHost = (child->getMountedBuilding().getBuilding() == host);
            if(!directlyMountedOnHost)
            {
                if(!PointInsideVehicleBuildXZ(host, child->pos, 20.0)) return false;
                if(child->pos.y < deckTopY - 120.0f || child->pos.y > deckTopY + 380.0f) return false;
            }
        }
        if(!child->rootNode || !child->rootNode->getCreator())
        { rejectReason = "no_scene_node"; return false; }
        if(!DeckChildCollidersValid(child, base, rejectReason)) return false;
        return true;
    }

    void LogDeckChildUnsupported(Building* child, const char* rejectReason)
    {
        if(!rejectReason || !*rejectReason) return;
        const std::string tmpl = TemplateID(child);
        g_deckDiag.recordUnsupported(tmpl, rejectReason);
        const DWORD now = GetTickCount();
        if(static_cast<DWORD>(now - g_deckChildUnsupportedLogStamp) >= 5000UL)
        {
            g_deckChildUnsupportedLogStamp = now;
            Record("VEHICLE_DECK_CHILD_UNSUPPORTED template=" + tmpl + " reason=" + rejectReason);
        }
    }

    void AppendCandidateBuilding(std::vector<Building*>& pool, std::set<Building*>& poolSeen, Building* b)
    {
        if(!b || !poolSeen.insert(b).second) return;
        if(!ReadableSpan(b, sizeof(Building))) { poolSeen.erase(b); return; }
        pool.push_back(b);
    }

    bool HasNativeParentInPool(Building* host, Building* b, const std::set<Building*>& poolSeen)
    {
        Building* parents[4];
        parents[0] = b->furnitureParentBuilding();
        parents[1] = b->doorParentBuilding();
        parents[2] = b->isInsideBuilding.getBuilding();
        parents[3] = b->getMountedBuilding().getBuilding();
        for(int i = 0; i < 4; ++i)
        {
            Building* p = parents[i];
            if(p && p != b && p != host && !OwnVehicle(p) && poolSeen.find(p) != poolSeen.end())
                return true;
        }
        return false;
    }

    void CollectContainerBuildings(RootObjectContainer* container, std::vector<Building*>& out)
    {
        if(!container) return;
        const lektor<RootObject*>& things = container->things;
        if(things.count > 16384 || things.count > things.maxSize ||
            (things.count && !ReadableSpan(things.stuff, things.count * sizeof(RootObject*))))
            return;
        for(unsigned int i = 0; i < things.count; ++i)
        {
            RootObject* ro = things[i];
            if(!ro || !ReadableSpan(ro, sizeof(RootObject)) || ro->getDataType() != BUILDING) continue;
            Building* q = ro->getHandle().getBuilding();
            if(q) out.push_back(q);
        }
    }

    void CollectDeckChildBuildings(Building* host, intptr_t base, std::vector<Building*>& out)
    {
        out.clear();
        if(!OwnVehicle(host) || !InGame() || !ou->zoneMgr) return;
        const LONG observedEpoch = InterlockedCompareExchange(&g_deckChildPhysicalEpoch, 0, 0);
        float deckTopY = host->pos.y + 16.0f;
        ComputeVehicleDeckTopY(host, host->pos, deckTopY);

        std::vector<Building*> pool;
        std::set<Building*> poolSeen;
        pool.reserve(128);
        const std::string uid = VehicleUID(host);
        if(!uid.empty())
        {
            std::map<std::string, std::vector<hand> >::iterator it = g_deckChildHandles.find(uid);
            std::set<TargetKey>& keySet = g_deckChildKeySet[uid];
            if(it != g_deckChildHandles.end())
            {
                std::vector<hand>& handles = it->second;
                for(size_t i = 0; i < handles.size();)
                {
                    Building* child = handles[i].getBuilding();
                    if(!child)
                    {
                        ZoneMap* cz = ou->zoneMgr ? ou->zoneMgr->getZoneMapFromBuildingHandle(handles[i]) : NULL;
                        if(cz && cz->isLoadedMT())
                        {
                            keySet.erase(TargetKey(handles[i]));
                            handles.erase(handles.begin() + i);
                            continue;
                        }
                        ++i;
                        continue;
                    }
                    if(child->isDestroyed())
                    {
                        keySet.erase(TargetKey(handles[i]));
                        handles.erase(handles.begin() + i);
                        continue;
                    }
                    AppendCandidateBuilding(pool, poolSeen, child);
                    ++i;
                }
            }
        }
        if(Faction* hostFaction = SafeBuildingFaction(host))
        {
            lektor<Building*> found;
            ou->zoneMgr->findAllBuildings(found, NULL, hostFaction, false, BF_ANY, NULL);
            for(unsigned int i = 0; i < found.size(); ++i)
                AppendCandidateBuilding(pool, poolSeen, found[i]);
        }
        {
            lektor<Building*> hostMounted;
            host->getMountedBuildings(&hostMounted);
            for(unsigned int i = 0; i < hostMounted.size(); ++i)
                AppendCandidateBuilding(pool, poolSeen, hostMounted[i]);
        }

        std::map<Building*, std::vector<Building*> > byParent;
        for(size_t pi = 0; pi < pool.size(); ++pi)
        {
            Building* q = pool[pi];
            Building* p1 = q->furnitureParentBuilding(); if(p1 && p1 != q) byParent[p1].push_back(q);
            Building* p2 = q->isInsideBuilding.getBuilding(); if(p2 && p2 != q && p2 != p1) byParent[p2].push_back(q);
            Building* p3 = q->doorParentBuilding(); if(p3 && p3 != q && p3 != p1 && p3 != p2) byParent[p3].push_back(q);
            Building* p4 = q->getMountedBuilding().getBuilding(); if(p4 && p4 != q && p4 != p1 && p4 != p2 && p4 != p3) byParent[p4].push_back(q);
        }

        std::set<Building*> outSeen;
        std::vector<unsigned int> depths;
        depths.reserve(128);
        for(size_t i = 0; i < pool.size() && out.size() < 16384; ++i)
        {
            Building* candidate = pool[i];
            if(HasNativeParentInPool(host, candidate, poolSeen)) continue;
            const char* rejectReason = NULL;
            if(DeckChildEligible(host, candidate, deckTopY, base, true, rejectReason))
            {
                if(outSeen.insert(candidate).second)
                {
                    out.push_back(candidate);
                    depths.push_back(0);
                }
            }
            else
            {
                LogDeckChildUnsupported(candidate, rejectReason);
            }
        }

        for(size_t qi = 0; qi < out.size() && out.size() < 16384; ++qi)
        {
            const unsigned int d = depths[qi];
            if(d >= 8) continue;
            Building* p = out[qi];
            std::vector<Building*> rawChildren;
            if(p->doors.count <= 64 && p->doors.count <= p->doors.maxSize &&
                (!p->doors.count || ReadableSpan(p->doors.stuff, p->doors.count * sizeof(Building*))))
            {
                for(unsigned int di = 0; di < p->doors.count; ++di)
                    if(p->doors[di]) rawChildren.push_back(p->doors[di]);
            }
            if(DoorStuff* dSelf = p->getDoor()) rawChildren.push_back(reinterpret_cast<Building*>(dSelf));

            lektor<Building*> mounted;
            p->getMountedBuildings(&mounted);
            for(unsigned int mi = 0; mi < mounted.size(); ++mi)
                if(mounted[mi]) rawChildren.push_back(mounted[mi]);

            std::map<Building*, std::vector<Building*> >::const_iterator pit = byParent.find(p);
            if(pit != byParent.end())
                rawChildren.insert(rawChildren.end(), pit->second.begin(), pit->second.end());

            if(p->myInterior && ReadableSpan(p->myInterior, 0x168) &&
                NativeDeckProbe::At<void*>(p->myInterior, 0) == p)
            {
                RootObjectContainer* interiorBox = reinterpret_cast<RootObjectContainer*>(
                    reinterpret_cast<char*>(p->myInterior) + 0x30);
                CollectContainerBuildings(interiorBox, rawChildren);
                RootObjectContainer* exteriorBox = NativeDeckProbe::At<RootObjectContainer*>(p->myInterior, 0xD8);
                if(exteriorBox && ReadableSpan(exteriorBox, sizeof(RootObjectContainer)))
                    CollectContainerBuildings(exteriorBox, rawChildren);
            }

            for(size_t ci = 0; ci < rawChildren.size() && out.size() < 16384; ++ci)
            {
                Building* q = rawChildren[ci];
                if(!q || q == host || q == p || outSeen.find(q) != outSeen.end()) continue;
                const char* rejectReason = NULL;
                if(DeckChildEligible(host, q, deckTopY, base, false, rejectReason))
                {
                    outSeen.insert(q);
                    out.push_back(q);
                    depths.push_back(d + 1);
                }
                else
                {
                    LogDeckChildUnsupported(q, rejectReason);
                }
            }
        }
        for(size_t i = 0; i < out.size(); ++i)
        {
            Building* cb = out[i];
            if(cb && !cb->isDestroyed() && !IsDuplicateVehicleClone(host, cb))
                RegisterDeckChildBuilding(host, cb);
        }
        if(!uid.empty())
        {
            g_deckChildCache.hostUID = uid;
            g_deckChildCache.stampMs = GetTickCount();
            g_deckChildCache.physicalEpoch = observedEpoch;
            g_deckChildCache.dirty = false;
            g_deckChildCache.buildings = out;
            g_deckChildCache.sortedKeys.clear();
            g_deckChildCache.sortedKeys.reserve(out.size());
            for(size_t i = 0; i < out.size(); ++i)
                g_deckChildCache.sortedKeys.push_back(TargetKey(out[i]->getHandle()));
            std::sort(g_deckChildCache.sortedKeys.begin(), g_deckChildCache.sortedKeys.end());
            g_deckChildCache.sortedKeys.erase(
                std::unique(g_deckChildCache.sortedKeys.begin(), g_deckChildCache.sortedKeys.end()),
                g_deckChildCache.sortedKeys.end());
        }
    }

    void GetCachedDeckChildBuildings(Building* host, intptr_t base, std::vector<Building*>& out, bool forceRefresh)
    {
        out.clear();
        if(!OwnVehicle(host) || !InGame() || !ou->zoneMgr) return;
        const std::string uid = VehicleUID(host);
        const DWORD now = GetTickCount();
        const LONG currentEpoch = InterlockedCompareExchange(&g_deckChildPhysicalEpoch, 0, 0);
        if(forceRefresh || g_deckChildCache.dirty || g_deckChildCache.hostUID != uid ||
            g_deckChildCache.physicalEpoch != currentEpoch ||
            static_cast<DWORD>(now - g_deckChildCache.stampMs) >= 4000UL)
        {
            CollectDeckChildBuildings(host, base, out);
            return;
        }
        out.reserve(g_deckChildCache.buildings.size());
        for(size_t i = 0; i < g_deckChildCache.buildings.size(); ++i)
        {
            Building* cb = g_deckChildCache.buildings[i];
            if(cb && !cb->isDestroyed() && cb->isPhysical() && cb->rootNode)
                out.push_back(cb);
        }
    }

    bool IsCachedDeckChild(Building* host, const TargetKey& key)
    {
        if(!OwnVehicle(host) || !InGame()) return false;
        const std::string uid = VehicleUID(host);
        const LONG currentEpoch = InterlockedCompareExchange(&g_deckChildPhysicalEpoch, 0, 0);
        if(g_deckChildCache.dirty || g_deckChildCache.hostUID != uid ||
            g_deckChildCache.physicalEpoch != currentEpoch ||
            static_cast<DWORD>(GetTickCount() - g_deckChildCache.stampMs) >= 4000UL)
        {
            std::vector<Building*> refreshed;
            CollectDeckChildBuildings(host, reinterpret_cast<intptr_t>(GetModuleHandleW(NULL)), refreshed);
        }
        return std::binary_search(g_deckChildCache.sortedKeys.begin(), g_deckChildCache.sortedKeys.end(), key);
    }

    size_t DeckChildBuildingCount(Building* host)
    {
        if(!host) return 0;
        const std::string uid = VehicleUID(host);
        if(uid.empty()) return 0;
        const std::map<std::string, std::vector<hand> >::const_iterator it = g_deckChildHandles.find(uid);
        if(it == g_deckChildHandles.end()) return 0;
        size_t live = 0;
        for(size_t i = 0; i < it->second.size(); ++i)
        {
            Building* cb = it->second[i].getBuilding();
            if(cb && !cb->isDestroyed() && !IsDuplicateVehicleClone(host, cb)) ++live;
        }
        return live;
    }

    unsigned __int64 ComputeDeckChildFingerprint(const std::vector<Building*>& children, size_t actorCount)
    {
        unsigned __int64 hash = 14695981039346656037ULL;
        const unsigned __int64 prime = 1099511628211ULL;
        hash = (hash ^ static_cast<unsigned __int64>(children.size())) * prime;
        hash = (hash ^ static_cast<unsigned __int64>(actorCount)) * prime;
        for(size_t i = 0; i < children.size(); ++i)
        {
            Building* cb = children[i];
            hash = (hash ^ reinterpret_cast<unsigned __int64>(cb)) * prime;
            hash = (hash ^ reinterpret_cast<unsigned __int64>(cb->rootNode)) * prime;
            const unsigned int partsCount = (cb->isPhysical() && cb->physical) ? cb->physical->parts.count : 0;
            hash = (hash ^ static_cast<unsigned __int64>(partsCount)) * prime;
            unsigned int interiorPartsCount = 0;
            if(cb->myInterior && DeckCaptureSpan(cb->myInterior, 0x168) &&
                NativeDeckProbe::At<void*>(cb->myInterior, 0) == cb)
            {
                PhysicsCollection* ip = NativeDeckProbe::At<PhysicsCollection*>(cb->myInterior, 0x10);
                if(ip && DeckCaptureSpan(ip, sizeof(PhysicsCollection)))
                    interiorPartsCount = ip->parts.count;
            }
            hash = (hash ^ static_cast<unsigned __int64>(interiorPartsCount)) * prime;
            hash = (hash ^ reinterpret_cast<unsigned __int64>(cb->triggerVolume)) * prime;
            const Building::ConstructionState* bstate = cb->getBuildState();
            const unsigned __int64 complete = (bstate && bstate->isComplete) ? 1ULL : 0ULL;
            hash = (hash ^ complete) * prime;
        }
        return hash;
    }

    void CollectCompletedDeckNavBuildings(Building* host, intptr_t base, std::vector<Building*>& out)
    {
        out.clear();
        std::vector<Building*> all;
        GetCachedDeckChildBuildings(host, base, all, false);
        out.reserve(all.size());
        for(size_t i = 0; i < all.size(); ++i)
        {
            Building* child = all[i];
            if(!child || child->isDestroyed() || IsDuplicateVehicleClone(host, child)) continue;
            const Building::ConstructionState* bstate = child->getBuildState();
            if(!bstate || (bstate->isComplete && !bstate->isDismantled))
                out.push_back(child);
        }
    }

    unsigned long long ComputeDeckNavChildFingerprint(Building* host, const std::vector<Building*>& completed)
    {
        unsigned long long hash = 14695981039346656037ULL;
        const unsigned long long prime = 1099511628211ULL;
        hash = (hash ^ static_cast<unsigned long long>(completed.size())) * prime;
        if(!host) return hash;
        const Ogre::Quaternion invHost = host->getOrientation().Inverse();
        for(size_t i = 0; i < completed.size(); ++i)
        {
            Building* cb = completed[i];
            if(!cb) continue;
            hash = (hash ^ reinterpret_cast<unsigned long long>(cb)) * prime;
            const Ogre::Vector3 relPos = invHost * (cb->pos - host->pos);
            const long long qx = static_cast<long long>(std::floor(relPos.x * 2.0f + 0.5f));
            const long long qy = static_cast<long long>(std::floor(relPos.y * 2.0f + 0.5f));
            const long long qz = static_cast<long long>(std::floor(relPos.z * 2.0f + 0.5f));
            hash = (hash ^ static_cast<unsigned long long>(qx)) * prime;
            hash = (hash ^ static_cast<unsigned long long>(qy)) * prime;
            hash = (hash ^ static_cast<unsigned long long>(qz)) * prime;
            if(!cb->imADoor && !cb->isDoor())
            {
                Ogre::Quaternion relRot = invHost * cb->getOrientation();
                if(relRot.w < 0.0f) { relRot.w = -relRot.w; relRot.x = -relRot.x; relRot.y = -relRot.y; relRot.z = -relRot.z; }
                const long long qw = static_cast<long long>(std::floor(relRot.w * 100.0f + 0.5f));
                const long long rx = static_cast<long long>(std::floor(relRot.x * 100.0f + 0.5f));
                const long long ry = static_cast<long long>(std::floor(relRot.y * 100.0f + 0.5f));
                const long long rz = static_cast<long long>(std::floor(relRot.z * 100.0f + 0.5f));
                hash = (hash ^ static_cast<unsigned long long>(qw)) * prime;
                hash = (hash ^ static_cast<unsigned long long>(rx)) * prime;
                hash = (hash ^ static_cast<unsigned long long>(ry)) * prime;
                hash = (hash ^ static_cast<unsigned long long>(rz)) * prime;
            }
            const unsigned int partsCount = (cb->isPhysical() && cb->physical) ? cb->physical->parts.count : 0;
            hash = (hash ^ static_cast<unsigned long long>(partsCount)) * prime;
            unsigned int interiorPartsCount = 0;
            if(cb->myInterior && ReadableSpan(cb->myInterior, 0x168) &&
                NativeDeckProbe::At<void*>(cb->myInterior, 0) == cb)
            {
                PhysicsCollection* ip = NativeDeckProbe::At<PhysicsCollection*>(cb->myInterior, 0x10);
                if(ip && ReadableSpan(ip, sizeof(PhysicsCollection)))
                    interiorPartsCount = ip->parts.count;
            }
            hash = (hash ^ static_cast<unsigned long long>(interiorPartsCount)) * prime;
            hash = (hash ^ (cb->hasInterior() ? 1ULL : 0ULL)) * prime;
        }
        return hash;
    }

    void SyncDeckChildColliders(const DeckContext& owner, Building* host, NativePlatformMotion::Snapshot& collision,
        const std::vector<Building*>& children, bool syncLifetime)
    {
        for(size_t i = 0; i < children.size(); ++i)
        {
            if(IsDeferredFlightBuilding(children[i])) continue;
            collision.captureAdditional(children[i], owner->api.base, NULL, i);
        }
        if(!syncLifetime || !owner || !owner->shared) return;
        if(owner->shared->colliderLifetime && !owner->shared->colliderLifetime->clean())
        {
            owner->shared->colliderLifetime.reset();
            owner->shared->shapePoses.clear();
            collision.lifetime.reset();
        }
        const unsigned __int64 fp = ComputeDeckChildFingerprint(children, collision.actors.size());
        if(fp != owner->shared->childFingerprint)
        {
            const bool hadToken = (owner->shared->colliderLifetime != NULL);
            if(hadToken)
            {
                owner->shared->colliderLifetime.reset();
                owner->shared->shapePoses.clear();
                collision.lifetime.reset();
            }
            const bool shouldLog = !children.empty() || hadToken;
            owner->shared->childFingerprint = fp;
            if(shouldLog)
            {
                size_t doorCount = 0, interiorCount = 0;
                for(size_t i = 0; i < children.size(); ++i)
                {
                    Building* cb = children[i];
                    if(cb->imADoor || cb->isDoor() || cb->getDoor()) ++doorCount;
                    if(cb->myInterior != NULL) ++interiorCount;
                }
                std::ostringstream ev;
                ev << "VEHICLE_DECK_CHILDREN_SYNCED host=" << VehicleUID(host)
                   << " count=" << children.size()
                   << " doors=" << doorCount
                   << " interiors=" << interiorCount
                   << " actors=" << collision.actors.size()
                   << " hulls=" << collision.hulls.size();
                Record(ev.str());
            }
        }
    }
