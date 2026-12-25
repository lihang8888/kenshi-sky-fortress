// SPDX-License-Identifier: GPL-3.0-or-later
// Real physical switchback steel stair tower integrated into Kenshi's global NavMesh.
    enum RampPhase { RAMP_CLOSED = 0, RAMP_BUILDING_NAV, RAMP_OPEN, RAMP_RETRACTING };
    typedef bool (__fastcall *NavPathExistsFn)(NavMesh*, unsigned int, unsigned int);

    struct Gangway
    {
        hand ship;
        RampPhase phase;
        unsigned int visualVersion;
        float waitTimer, stepTimer, unfoldProgress;
        float deferredHandoffTimer, deferredHandoffElapsed;
        bool navObservedBusy, globalRebakePending;
        unsigned int interiorRebakes;
        VehicleStairTower::InteriorQueue interiorQueue;
        unsigned long long lastGlobalNavFp;
        VehicleStairTower::Plan plan;
        std::vector<NxActor*> actors;
        std::vector<hand> pendingInteriors;
        Ogre::Aabb stairBounds, combinedBounds;
        Gangway() : phase(RAMP_CLOSED), visualVersion(1),
            waitTimer(0), stepTimer(0), unfoldProgress(0),
            deferredHandoffTimer(0), deferredHandoffElapsed(0),
            navObservedBusy(false), globalRebakePending(false), interiorRebakes(0), lastGlobalNavFp(0) {}
    } g_ramp;

    bool GangwayOpen() { return g_ramp.phase != RAMP_CLOSED; }
    bool GangwayBusy() { return g_ramp.phase == RAMP_BUILDING_NAV || g_ramp.phase == RAMP_RETRACTING; }
    bool GangwayRetracting() { return g_ramp.phase == RAMP_RETRACTING; }
    bool GangwayGlobalWalkable() { return g_ramp.phase == RAMP_OPEN; }
    Building* GangwayShip() { return g_ramp.ship.getBuilding(); }
    unsigned long long GangwayGlobalNavFingerprint() { return g_ramp.lastGlobalNavFp; }

    void GangwayVisualSnapshot(unsigned int& version, VehicleStairTower::Plan& outPlan, bool& visible, float& progress)
    {
        version = g_ramp.visualVersion;
        visible = g_ramp.phase != RAMP_CLOSED && g_ramp.plan.valid;
        progress = g_ramp.unfoldProgress;
        if(visible) outPlan = g_ramp.plan;
        else outPlan = VehicleStairTower::Plan();
    }

    NavPathExistsFn ResolveNavPathExists()
    {
        static NavPathExistsFn cached = NULL;
        static bool attempted = false;
        if(attempted) return cached;
        attempted = true;
        HMODULE kenshiLib = GetModuleHandleW(L"KenshiLib.dll");
        if(!kenshiLib) return NULL;
        void* stub = reinterpret_cast<void*>(GetProcAddress(kenshiLib, "?pathExists@NavMesh@@QEAA_NII@Z"));
        if(!stub) return NULL;
        const intptr_t real = KenshiLib::GetRealAddress(stub);
        if(real) cached = reinterpret_cast<NavPathExistsFn>(real);
        return cached;
    }

    NxActor* FindShipStaticHullActor(Building* b, void*& userDataOut, unsigned short& groupOut)
    {
        userDataOut = NULL; groupOut = 0;
        if(!b || !b->isPhysical() || !b->physical) return NULL;
        const lektor<SimplePhysXEntity*>& parts = b->physical->parts;
        if(parts.count > 64 || (parts.count && !ReadableSpan(parts.stuff, parts.count * sizeof(SimplePhysXEntity*))))
            return NULL;
        for(unsigned int i = 0; i < parts.count; ++i)
        {
            SimplePhysXEntity* hull = parts[i];
            if(!hull || !ReadableSpan(hull, 0x6C)) continue;
            const unsigned int count = NativeDeckProbe::At<unsigned int>(hull, 0x58);
            void** pointers = NativeDeckProbe::At<void**>(hull, 0x60);
            if(!count || count > 256 || !pointers || !ReadableSpan(pointers, count * sizeof(void*))) continue;
            for(unsigned int j = 0; j < count; ++j)
            {
                NxActor* actor = reinterpret_cast<NxActor*>(pointers[j]);
                if(!actor || !ReadableSpan(actor, 0x10)) continue;
                void* ud = NativeDeckProbe::At<void*>(actor, 8);
                if(ud)
                {
                    userDataOut = ud;
                    groupOut = PhysicsActual::getActorCollisionGroup(actor);
                    return actor;
                }
            }
        }
        return NULL;
    }

    void DestroyStairActors()
    {
        if(g_ramp.actors.empty()) return;
        PhysicsActual* physBack = (ou && ou->physics) ? ou->physics->getBackthread() : NULL;
        NativePlatformMotion::Lock guard;
        for(size_t i = 0; i < g_ramp.actors.size(); ++i)
        {
            NxActor* actor = g_ramp.actors[i];
            if(!actor) continue;
            // CRITICAL: PhysicsActual::_destroy deletes actor->userData if non-null!
            // Clear borrowed ship userData before destroying the stair actor.
            if(ReadableSpan(actor, 0x10)) NativeDeckProbe::At<void*>(actor, 8) = NULL;
            if(physBack) physBack->_destroy(actor);
        }
        g_ramp.actors.clear();
    }

    bool CharacterOnStairTower(Character* c, Building* ship, const VehicleStairTower::Plan& plan)
    {
        if(!c || !plan.valid) return false;
        CharMovement* m = c->getMovement();
        if(!m) return false;
        const Ogre::Vector3 p = m->getPosition();
        if(p.x < plan.minBounds.x - 10.0f || p.x > plan.maxBounds.x + 10.0f ||
            p.z < plan.minBounds.z - 10.0f || p.z > plan.maxBounds.z + 10.0f ||
            p.y < plan.minBounds.y - 10.0f || p.y > plan.maxBounds.y + 16.0f)
            return false;
        // Exclude characters already standing squarely on main deck or ground past exit.
        if(ship && PointInsideVehicleDeckXZ(ship, p, 2.0) && fabs(p.y - plan.deckEntry.y) <= 8.0)
            return false;
        const double groundDistSq = (p.x - plan.groundExit.x) * (p.x - plan.groundExit.x) +
            (p.z - plan.groundExit.z) * (p.z - plan.groundExit.z);
        if(groundDistSq <= 14.0 * 14.0 && fabs(p.y - plan.groundExit.y) <= 6.0) return false;
        return VehicleStairTower::OnWalkSurface(plan,Vector(p.x,p.y,p.z));
    }

    void SettleStairCharacters(Building* ship, const VehicleStairTower::Plan& plan)
    {
        if(!plan.valid || !ou || !ou->navmesh) return;
        const std::vector<hand> crew = LoadedPlayerCharacters();
        for(size_t i = 0; i < crew.size(); ++i)
        {
            Character* c = crew[i].getCharacter();
            if(!FollowEligible(c) || !CharacterOnStairTower(c, ship, plan)) continue;
            CharMovement* m = c->getMovement();
            HavokCharacter* h = m ? m->havokCharacter : NULL;
            if(!m || !h) continue;
            const Ogre::Vector3 cur = m->getPosition();
            const double dDeck = (cur.x - plan.deckEntry.x) * (cur.x - plan.deckEntry.x) +
                (cur.y - plan.deckEntry.y) * (cur.y - plan.deckEntry.y) +
                (cur.z - plan.deckEntry.z) * (cur.z - plan.deckEntry.z);
            const double dGround = (cur.x - plan.groundExit.x) * (cur.x - plan.groundExit.x) +
                (cur.y - plan.groundExit.y) * (cur.y - plan.groundExit.y) +
                (cur.z - plan.groundExit.z) * (cur.z - plan.groundExit.z);
            const Vector& destVec = (dDeck <= dGround) ? plan.deckEntry : plan.groundExit;
            Ogre::Vector3 dest(static_cast<float>(destVec.x), static_cast<float>(destVec.y), static_cast<float>(destVec.z));
            unsigned int face = 0xFFFFFFFF;
            ou->navmesh->getClosestPoint(dest, 10.0f, 0.0f, false, dest, face);
            if(face == 0xFFFFFFFF || !ou->navmesh->validateFaceKey(face)) continue;
            m->halt();
            m->destination = m->pathDestination = dest;
            h->clearPath(); h->pathState = HavokCharacter::NONE;
            m->_setPositionAndTeleport(dest, 0);
            m->teleportCollisionHull(dest);
            h->setPosition(dest, face);
            h->currentFace = h->startingFace = face;
            h->boundary.m_size = h->edgeCache.edges.m_size = 0; h->edgeCache.radius = 0; h->positionChanged = true;
            if(m->animation) { m->animation->setAnimationMoveSpeed(0); m->animation->setPosition(dest, m->getFacingDirection()); }
        }
    }

    void AppendGangwayChildSeed(const Vector& p, std::vector<Vector>& out, size_t maxTotal, ContentGeometry::SampleGrid& grid)
    {
        if(out.size() >= maxTotal || !p.finite()) return;
        grid.append(out, p, maxTotal);
    }

    void CollectGangwayDeckSeeds(Building* b, const std::vector<Vector>& stairSeeds, std::vector<Vector>& out)
    {
        out = stairSeeds;
        ContentGeometry::SampleGrid grid(2.0, 3.0);
        for(size_t si = 0; si < out.size(); ++si)
        {
            if(out[si].finite())
                grid.occupied.insert(ContentGeometry::SampleGrid::Pack(out[si], grid.cellXZ, grid.cellY));
        }
        const Vector shipPos = PositionOf(b);
        for(size_t i = 0; i < g_coverageLocal.size(); ++i)
            AppendGangwayChildSeed(shipPos + g_coverageLocal[i], out, 1024, grid);
        if(TemplateID(b) == "100005-FloatingBaseMovementLab.mod")
        {
            const Ogre::Quaternion shipRot = b->getOrientation();
            static const float lgSeeds[13][3] = {
                {-335.0f, 16.0f, -610.0f}, {-335.0f, 16.0f, -644.0f}, {-335.0f, -16.0f, -693.0f}, {-335.0f, -48.0f, -742.0f},
                { 335.0f, 16.0f, -610.0f}, { 335.0f, 16.0f, -644.0f}, { 335.0f, -16.0f, -693.0f}, { 335.0f, -48.0f, -742.0f},
                {-350.0f, -48.0f, -760.0f}, {-180.0f, -48.0f, -730.0f}, {0.0f, -48.0f, -730.0f}, {180.0f, -48.0f, -730.0f}, {350.0f, -48.0f, -760.0f}
            };
            for(int si = 0; si < 13; ++si)
            {
                const Ogre::Vector3 wp = b->pos + shipRot * Ogre::Vector3(lgSeeds[si][0], lgSeeds[si][1] + 2.0f, lgSeeds[si][2]);
                AppendGangwayChildSeed(Vector(wp.x, wp.y, wp.z), out, 1024, grid);
            }
        }
        const intptr_t nativeBase = reinterpret_cast<intptr_t>(GetModuleHandleW(NULL));
        std::vector<Building*> children;
        GetCachedDeckChildBuildings(b, nativeBase, children, false);
        const size_t cap = (std::min)(static_cast<size_t>(1024), out.size() + 512);
        const double minY = VehicleDeckMinY(b);
        for(size_t ci = 0; ci < children.size() && out.size() < cap; ++ci)
        {
            Building* cb = children[ci];
            if(!cb || cb->isDestroyed() || cb->pos.y < minY) continue;
            const Building::ConstructionState* bstate = cb->getBuildState();
            if(bstate && (!bstate->isComplete || bstate->isDismantled)) continue;
            if(cb->usageNodes.count > 0 && cb->usageNodes.count <= 128 &&
               cb->usageNodes.count <= cb->usageNodes.maxSize &&
               ReadableSpan(cb->usageNodes.stuff, cb->usageNodes.count * sizeof(UsageNode*)))
            {
                const TargetKey cbKey(cb->getHandle());
                for(unsigned int ui = 0; ui < cb->usageNodes.count && out.size() < cap; ++ui)
                {
                    UsageNode* u = cb->usageNodes[ui];
                    if(!u || !ReadableSpan(u, 0x1B0)) continue;
                    if(NativeDeckProbe::At<intptr_t>(u, 0) != nativeBase + 0x16C4B78) continue;
                    const size_t offset = g_usagePoseReady && TargetKey(NativeDeckProbe::At<hand>(u, 0xD0)) == cbKey ? 0x48 : 0x174;
                    float uc[3];
                    std::memcpy(uc, reinterpret_cast<const char*>(u) + offset, 12);
                    if(_finite(uc[0]) && _finite(uc[1]) && _finite(uc[2]) && uc[1] >= minY)
                        AppendGangwayChildSeed(Vector(uc[0], uc[1] + 2.0, uc[2]), out, cap, grid);
                }
            }
            if(cb->pos.y > b->pos.y + 20.0f && out.size() < cap)
                AppendGangwayChildSeed(Vector(cb->pos.x, cb->pos.y + 2.0, cb->pos.z), out, cap, grid);
        }
    }

    bool DeployDrawbridgePlan(Building* b, const VehicleStairTower::Plan& plan)
    {
        if(!b || !plan.valid || !ou || !ou->physics || !ou->navmesh) return false;
        if(!ou->physics->queuesAreClearMT()) return false;
        PhysicsActual* physBack = ou->physics->getBackthread();
        if(!physBack) return false;
        void* hostUserData = NULL; unsigned short hostGroup = 0;
        if(!FindShipStaticHullActor(b, hostUserData, hostGroup)) return false;

        g_ramp.plan = plan;
        g_ramp.waitTimer = 0;
        g_ramp.navObservedBusy = false;

        std::vector<NxActor*> spawned;
        spawned.reserve(plan.slabs.size());
        {
            NativePlatformMotion::Lock guard;
            for(size_t i = 0; i < plan.slabs.size(); ++i)
            {
                const VehicleStairTower::BoxPart& slab = plan.slabs[i];
                const Ogre::Vector3 pos(static_cast<float>(slab.center.x), static_cast<float>(slab.center.y), static_cast<float>(slab.center.z));
                const Ogre::Vector3 dim(static_cast<float>(slab.fullSize.x), static_cast<float>(slab.fullSize.y), static_cast<float>(slab.fullSize.z));
                const Ogre::Quaternion rot =
                    Ogre::Quaternion(Ogre::Radian(static_cast<float>(slab.yaw)), Ogre::Vector3::UNIT_Y) *
                    Ogre::Quaternion(Ogre::Radian(static_cast<float>(slab.pitch)), Ogre::Vector3::UNIT_X);
                NxActor* actor = physBack->_createStaticBox(pos, dim, rot, static_cast<int>(hostGroup));
                if(!actor)
                {
                    for(size_t k = 0; k < spawned.size(); ++k)
                    {
                        if(spawned[k])
                        {
                            if(ReadableSpan(spawned[k], 0x10)) NativeDeckProbe::At<void*>(spawned[k], 8) = NULL;
                            physBack->_destroy(spawned[k]);
                        }
                    }
                    return false;
                }
                NativeDeckProbe::At<void*>(actor, 8) = hostUserData;
                spawned.push_back(actor);
            }
        }
        g_ramp.actors.swap(spawned);
        ++g_ramp.visualVersion;

        const Ogre::Vector3 sMin(static_cast<float>(plan.minBounds.x), static_cast<float>(plan.minBounds.y), static_cast<float>(plan.minBounds.z));
        const Ogre::Vector3 sMax(static_cast<float>(plan.maxBounds.x), static_cast<float>(plan.maxBounds.y), static_cast<float>(plan.maxBounds.z));
        g_ramp.stairBounds = Ogre::Aabb((sMin + sMax) * 0.5f, (sMax - sMin) * 0.5f + Ogre::Vector3(16.0f, 16.0f, 16.0f));

        Ogre::Vector3 cMin(sMin.x - 16.0f, sMin.y - 16.0f, sMin.z - 16.0f);
        Ogre::Vector3 cMax(sMax.x + 16.0f, sMax.y + 16.0f, sMax.z + 16.0f);
        const Ogre::Aabb shipBox = b->getAABB();
        if(ValidBounds(shipBox))
        {
            const Ogre::Vector3 bMin = shipBox.mCenter - shipBox.mHalfSize;
            const Ogre::Vector3 bMax = shipBox.mCenter + shipBox.mHalfSize;
            cMin.x = (std::min)(cMin.x, bMin.x - 24.0f);
            cMin.y = (std::min)(cMin.y, bMin.y - 16.0f);
            cMin.z = (std::min)(cMin.z, bMin.z - 24.0f);
            cMax.x = (std::max)(cMax.x, bMax.x + 24.0f);
            cMax.y = (std::max)(cMax.y, bMax.y + 380.0f);
            cMax.z = (std::max)(cMax.z, bMax.z + 24.0f);
        }
        g_ramp.pendingInteriors.clear();
        {
            std::vector<Building*> completed;
            CollectCompletedDeckNavBuildings(b, reinterpret_cast<intptr_t>(GetModuleHandleW(NULL)), completed);
            for(size_t ci = 0; ci < completed.size(); ++ci)
            {
                Building* cb = completed[ci];
                if(!cb) continue;
                const Ogre::Aabb cab = cb->getAABB();
                if(ValidBounds(cab))
                {
                    const Ogre::Vector3 cbMin = cab.mCenter - cab.mHalfSize;
                    const Ogre::Vector3 cbMax = cab.mCenter + cab.mHalfSize;
                    cMin.x = (std::min)(cMin.x, cbMin.x - 12.0f);
                    cMin.y = (std::min)(cMin.y, cbMin.y - 16.0f);
                    cMin.z = (std::min)(cMin.z, cbMin.z - 12.0f);
                    cMax.x = (std::max)(cMax.x, cbMax.x + 12.0f);
                    cMax.y = (std::max)(cMax.y, cbMax.y + 32.0f);
                    cMax.z = (std::max)(cMax.z, cbMax.z + 12.0f);
                }
                if(cb->myInterior != NULL) g_ramp.pendingInteriors.push_back(cb->getHandle());
            }
        }
        const Ogre::Aabb combined((cMin + cMax) * 0.5f, (cMax - cMin) * 0.5f);
        g_ramp.combinedBounds = combined;

        std::vector<Vector> allSeeds;
        CollectGangwayDeckSeeds(b, plan.seeds, allSeeds);
        g_stairNavSeeds.set(
            Vector(combined.mCenter.x - combined.mHalfSize.x, combined.mCenter.y - combined.mHalfSize.y, combined.mCenter.z - combined.mHalfSize.z),
            Vector(combined.mCenter.x + combined.mHalfSize.x, combined.mCenter.y + combined.mHalfSize.y, combined.mCenter.z + combined.mHalfSize.z),
            allSeeds,
            plan.slabs);

        // One area request first. Keep its seeds until the area worker drains.
        g_ramp.interiorQueue=VehicleStairTower::InteriorQueue();
        ou->navmesh->generate(combined);

        g_ramp.phase = RAMP_BUILDING_NAV;
        // Gangway handoff changes which surfaces the player can walk onto.
        const DeckMembers priorCrew=NativeDeckCharacter::registry.all();
        for(size_t i=0;i<priorCrew.size();++i) priorCrew[i]->envelope.clear();
        g_ramp.unfoldProgress = 0.0f;
        g_ramp.waitTimer = 0.0f;
        g_ramp.stepTimer = 0.0f;
        g_ramp.deferredHandoffTimer = 0.0f;
        g_ramp.deferredHandoffElapsed = 0.0f;
        g_ramp.interiorRebakes = 0;
        g_ramp.globalRebakePending = false;
        std::ostringstream event;
        event << "VEHICLE_STAIR_DEPLOY drop=" << plan.drop << " port=" << plan.portIndex
              << " clamped=" << (plan.clampedMaxDrop ? 1 : 0)
              << " boxes=" << g_ramp.actors.size()
              << " interiors=" << g_ramp.pendingInteriors.size();
        Record(event.str());
        return true;
    }

    bool TriggerGlobalDeckNavRebake(Building* b, unsigned long long newFp)
    {
        if(!b || g_ramp.phase != RAMP_OPEN || !g_ramp.plan.valid || !ou || !ou->navmesh) return false;
        if(!ou->physics || !ou->physics->queuesAreClearMT() || ou->navmesh->isGenerating()) return false;
        const Ogre::Vector3 sMin(static_cast<float>(g_ramp.plan.minBounds.x), static_cast<float>(g_ramp.plan.minBounds.y), static_cast<float>(g_ramp.plan.minBounds.z));
        const Ogre::Vector3 sMax(static_cast<float>(g_ramp.plan.maxBounds.x), static_cast<float>(g_ramp.plan.maxBounds.y), static_cast<float>(g_ramp.plan.maxBounds.z));
        Ogre::Vector3 cMin(sMin.x - 16.0f, sMin.y - 16.0f, sMin.z - 16.0f);
        Ogre::Vector3 cMax(sMax.x + 16.0f, sMax.y + 16.0f, sMax.z + 16.0f);
        const Ogre::Aabb shipBox = b->getAABB();
        if(ValidBounds(shipBox))
        {
            const Ogre::Vector3 bMin = shipBox.mCenter - shipBox.mHalfSize;
            const Ogre::Vector3 bMax = shipBox.mCenter + shipBox.mHalfSize;
            cMin.x = (std::min)(cMin.x, bMin.x - 24.0f);
            cMin.y = (std::min)(cMin.y, bMin.y - 16.0f);
            cMin.z = (std::min)(cMin.z, bMin.z - 24.0f);
            cMax.x = (std::max)(cMax.x, bMax.x + 24.0f);
            cMax.y = (std::max)(cMax.y, bMax.y + 380.0f);
            cMax.z = (std::max)(cMax.z, bMax.z + 24.0f);
        }
        std::vector<Building*> completed;
        CollectCompletedDeckNavBuildings(b, reinterpret_cast<intptr_t>(GetModuleHandleW(NULL)), completed);
        for(size_t ci = 0; ci < completed.size(); ++ci)
        {
            Building* cb = completed[ci];
            if(!cb) continue;
            const Ogre::Aabb cab = cb->getAABB();
            if(ValidBounds(cab))
            {
                const Ogre::Vector3 cbMin = cab.mCenter - cab.mHalfSize;
                const Ogre::Vector3 cbMax = cab.mCenter + cab.mHalfSize;
                cMin.x = (std::min)(cMin.x, cbMin.x - 12.0f);
                cMin.y = (std::min)(cMin.y, cbMin.y - 16.0f);
                cMin.z = (std::min)(cMin.z, cbMin.z - 12.0f);
                cMax.x = (std::max)(cMax.x, cbMax.x + 12.0f);
                cMax.y = (std::max)(cMax.y, cbMax.y + 32.0f);
                cMax.z = (std::max)(cMax.z, cbMax.z + 12.0f);
            }
        }
        g_ramp.combinedBounds = Ogre::Aabb((cMin + cMax) * 0.5f, (cMax - cMin) * 0.5f);
        std::vector<Vector> allSeeds;
        CollectGangwayDeckSeeds(b, g_ramp.plan.seeds, allSeeds);
        g_stairNavSeeds.set(
            Vector(g_ramp.combinedBounds.mCenter.x - g_ramp.combinedBounds.mHalfSize.x,
                   g_ramp.combinedBounds.mCenter.y - g_ramp.combinedBounds.mHalfSize.y,
                   g_ramp.combinedBounds.mCenter.z - g_ramp.combinedBounds.mHalfSize.z),
            Vector(g_ramp.combinedBounds.mCenter.x + g_ramp.combinedBounds.mHalfSize.x,
                   g_ramp.combinedBounds.mCenter.y + g_ramp.combinedBounds.mHalfSize.y,
                   g_ramp.combinedBounds.mCenter.z + g_ramp.combinedBounds.mHalfSize.z),
            allSeeds,
            g_ramp.plan.slabs);
        ou->navmesh->generate(g_ramp.combinedBounds);
        g_ramp.lastGlobalNavFp = newFp;
        g_ramp.globalRebakePending = true;
        g_ramp.navObservedBusy = false;
        g_ramp.waitTimer = 0.0f;
        g_ramp.stepTimer = 0.0f;
        ClearDeckCharacterPathFailures();
        std::ostringstream ev;
        ev << "VEHICLE_DECK_GLOBAL_NAV_REBAKE uid=" << VehicleUID(b) << " fp=" << newFp;
        Record(ev.str());
        return true;
    }

    // Short-lived diagnostics only. Re-resolve character and task data on
    // every sample. No retained task pointers or forced AI restart.
    boost::weak_ptr<NativeDeckCharacter::Context> g_stairWorkOwner;
    unsigned int g_stairWorkPending=0;
    float g_stairWorkElapsed=0;

    void ObserveStairWork(Building* ship,const char* phase)
    {
        if(!ship || !WorldLive() || ou->isLoadingFromASaveGame()) return;
        try
        {
            const std::vector<hand> people=LoadedPlayerCharacters();
            size_t logged=0;
            for(size_t i=0;i<people.size() && logged<64;++i)
            {
                Character* c=people[i].getCharacter();
                CharMovement* m=c?c->getMovement():NULL;
                HavokCharacter* h=m?m->havokCharacter:NULL;
                if(!h || !FollowEligible(c) || !PointWithinShipAirborneEnvelope(ship,m->getPosition())) continue;
                AI* ai=c->getAI();
                AITaskSytem* tasks=ai?ai->getTaskSystem():NULL;
                Tasker* action=ai && ai->body?ai->body->getCurrentActionOrMessage():NULL;
                DeckContext member=NativeDeckCharacter::registry.forCharacter(h);
                std::ostringstream ev;
                ev<<"VEHICLE_STAIR_WORK phase="<<phase<<" character="<<people[i].index<<':'<<people[i].serial
                  <<" private="<<(member.get()!=NULL)
                  <<" pos="<<m->getPosition()<<" destination="<<m->destination<<" moving="<<m->isCurrentlyMoving()
                  <<" path="<<static_cast<int>(h->pathState)<<" face="<<h->currentFace;
                if(tasks && ReadableSpan(tasks,sizeof(AITaskSytem)))
                    ev<<" jobs="<<tasks->jobs.count<<" perma="<<tasks->permajobs.count<<" failures="<<tasks->pathFailures.size();
                if(action && ReadableSpan(action,sizeof(Tasker)))
                {
                    const hand subject=action->subject;
                    ev<<" subject="<<subject.type<<':'<<subject.index<<':'<<subject.serial<<" actionStart="<<action->startTime;
                    if(action->taskData && ReadableSpan(action->taskData,sizeof(TaskData)))
                        ev<<" task="<<static_cast<int>(action->taskData->key);
                    Building* b=!subject.isNull() && subject.isValid()?subject.getBuilding():NULL;
                    if(b && ReadableSpan(b,sizeof(Building)) && !b->isDestroyed() && b->isPhysical() && IsDeckHostOrChild(ship,subject))
                    {
                        UseableStuff* use=b->getUseableStuff();
                        if(use && ReadableSpan(use,sizeof(UseableStuff)))
                            ev<<" operators="<<use->currentOperators.size()<<" powerOn="<<b->isPowerOn();
                        ProductionBuilding* prod=b->getProductionBuilding();
                        if(prod && ReadableSpan(prod,sizeof(ProductionBuilding)))
                            ev<<" productionState="<<static_cast<int>(prod->productionState);
                    }
                }
                else ev<<" task=none";
                if(member)
                {
                    NativeDeckCharacter::Guard lock(member->mutex);
                    ev<<" accepted="<<member->accepted<<" rejected="<<member->rejected;
                    member->workTrace.append(ev);
                }
                Record(ev.str()); ++logged;
            }
        }
        catch(...) { Record("VEHICLE_STAIR_WORK unavailable=1"); }
    }

    void UpdateStairWork(float elapsed)
    {
        if(!g_stairWorkPending) return;
        const DeckContext owner=g_stairWorkOwner.lock();
        if(!owner || owner!=NativeDeckCharacter::registry.get() || owner->platform.getBuilding()!=g_target.getBuilding() ||
           FlightMotionActive() || (GangwayOpen() && !GangwayRetracting()))
        { g_stairWorkPending=0; return; }
        if(ou->isPaused() || !(elapsed>0)) return;
        g_stairWorkElapsed+=(std::min)(elapsed,0.25f);
        if(g_stairWorkElapsed<(g_stairWorkPending==2?2.0f:8.0f)) return;
        --g_stairWorkPending;
        ObserveStairWork(owner->platform.getBuilding(),g_stairWorkPending?"followup1":"followup2");
    }

    void FinishStairRetractToPrivate(bool settle, bool immediate)
    {
        g_stairWorkPending=0;
        if(!GangwayOpen()) return;
        const bool wasWalkable = (g_ramp.phase == RAMP_OPEN);
        Building* b = g_ramp.ship.getBuilding();
        const VehicleStairTower::Plan savedPlan = g_ramp.plan;
        const Ogre::Aabb savedBounds = g_ramp.stairBounds;
        const Ogre::Aabb savedCombinedBounds = g_ramp.combinedBounds;
        g_stairNavSeeds.clear();
        g_ramp.pendingInteriors.clear();
        g_ramp.globalRebakePending = false;
        g_ramp.stepTimer = 0.0f;
        g_ramp.deferredHandoffTimer = 0.0f;
        g_ramp.deferredHandoffElapsed = 0.0f;
        g_ramp.interiorRebakes = 0;

        if(settle && wasWalkable && WorldLive() && !ou->isLoadingFromASaveGame())
            SettleStairCharacters(b, savedPlan);

        const bool playerRetract=wasWalkable && !immediate && !settle;
        if(playerRetract) ObserveStairWork(b,"global");
        DestroyStairActors();
        // RefreshDeckMembers intentionally skips an OPEN (global) ramp.
        // Close global routing before the first private refresh and public navmesh scrub.
        g_ramp.phase = playerRetract ? RAMP_RETRACTING : RAMP_CLOSED;
        if(playerRetract && g_ramp.unfoldProgress <= 0.0f) g_ramp.unfoldProgress = 1.0f;
        if(!playerRetract)
        {
            g_ramp.unfoldProgress = 0.0f;
            g_ramp.ship = hand();
            g_ramp.plan = VehicleStairTower::Plan();
            ++g_ramp.visualVersion;
        }
        // Reset/load tears down this world. Do not enqueue a public rebuild
        // or reattach passengers to a private mesh that is about to be freed.
        if(immediate && !settle)
        {
            Record("VEHICLE_STAIR_RESET reattach=0 rebuild=0");
            return;
        }
        RefreshPublicNavIsolation(b);
        const Ogre::Aabb retractBounds = ValidBounds(savedCombinedBounds) ? savedCombinedBounds : savedBounds;
        if(!settle && wasWalkable && WorldLive() && !ou->isLoadingFromASaveGame() && ou->navmesh && ValidBounds(retractBounds))
            ou->navmesh->generate(retractBounds);

        if(WorldLive() && !ou->isLoadingFromASaveGame())
        {
            DeckContext owner = NativeDeckCharacter::registry.get();
            if(owner && b && owner->platform.getBuilding() == b)
            {
                NativeDeckCharacter::Guard lock(owner->mutex);
                const bool complete=RefreshDeckMembers(owner, true);
                if(playerRetract)
                {
                    g_stairWorkOwner=owner;
                    g_stairWorkElapsed=0;
                    g_stairWorkPending=2;
                    std::ostringstream ev;
                    ev<<"VEHICLE_STAIR_PRIVATE_HANDOFF complete="<<complete<<" enrolled="<<NativeDeckCharacter::registry.count();
                    Record(ev.str());
                }
            }
            ClearDeckCharacterPathFailures();
            if(playerRetract) ObserveStairWork(b,"private");
        }
        Record("VEHICLE_STAIR_RETRACT");
    }

    void CancelGangway(bool settle)
    {
        FinishStairRetractToPrivate(settle, true);
    }

    bool StairDeployPreconditions(Building*& b, DeckContext& owner, std::wstring& message)
    {
        if(!DriverPlayable() || !g_vehicleControl.active() || g_vehicleSelection.phase() != VehicleSelection::READY)
        { message = L"请先接管一艘已准备就绪的浮空载具"; return false; }
        b = g_target.getBuilding();
        owner = NativeDeckCharacter::registry.get();
        if(!OwnVehicle(b) || !owner || owner->platform.getBuilding() != b || !g_groundReady)
        { message = L"甲板导航或地面数据尚未就绪"; return false; }
        if(FlightMotionActive() || g_altPhase != ALT_IDLE)
        { message = L"请先刹停并保持悬停，再放下舷梯"; return false; }
        if(g_sync.busy() || g_loadRecoveryPending || g_follow.active() || g_observingPassengers ||
            g_followRegistry.count || g_loadHoldRegistry.count ||
            !ou->physics || !ou->physics->queuesAreClearMT() || !ou->navmesh || ou->navmesh->isGenerating())
        { message = L"引擎物理或导航正忙，请稍后再试"; return false; }
        return true;
    }

    bool WinchBuilt(Building* w)
    {
        if(!w || w->isDestroyed()) return false;
        const Building::ConstructionState* bstate = w->getBuildState();
        return !bstate || (bstate->isComplete && !bstate->isDismantled);
    }

    Building* FindDeckGangwayWinch(Building* ship)
    {
        if(!OwnVehicle(ship) || !ou || !ou->player) return NULL;
        std::vector<Building*> children;
        GetCachedDeckChildBuildings(ship, reinterpret_cast<intptr_t>(GetModuleHandleW(NULL)), children, false);
        Building* best = NULL;
        for(size_t i = 0; i < children.size(); ++i)
        {
            Building* cb = children[i];
            if(!cb || SafeBuildingFaction(cb) != ou->player->getFaction()) continue;
            if(!VehicleCatalog::GangwayWinch(TemplateID(cb))) continue;
            if(!WinchBuilt(cb)) continue;
            best = cb;
            break;
        }
        return best;
    }

    bool DeployGangwayFromTargetOrWinch(Building* b, Building* winch)
    {
        if(!b) return false;
        const Ogre::Vector3 bow = b->getOrientation() * Ogre::Vector3::UNIT_Z;
        const double shipHeading = atan2(bow.x, bow.z);
        VehicleStairTower::Plan plan;
        bool builtPlan = false;
        if(WinchBuilt(winch))
        {
            Ogre::Vector3 wFwd = winch->getOrientation() * Ogre::Vector3::UNIT_Z;
            wFwd.y = 0.0f;
            if(wFwd.squaredLength() < 1e-4f) wFwd = bow;
            wFwd.normalise();
            float deckTopY = b->pos.y + 16.0f;
            ComputeVehicleDeckTopY(b, winch->pos, deckTopY);
            builtPlan = VehicleStairTower::BuildWinchDrawbridgePlan(
                PositionOf(b), shipHeading, PositionOf(winch),
                VehicleStairTower::Vector(wFwd.x, 0.0, wFwd.z),
                static_cast<double>(deckTopY), SkySurface, plan);
        }
        if(!builtPlan)
            builtPlan = VehicleStairTower::SelectDrawbridgePlan(PositionOf(b), shipHeading, SkySurface, plan);
        if(!builtPlan)
        {
            FreeFlightNotice(L"载具姿态无效，暂无法放下舷梯");
            return false;
        }
        ObserveStairWork(b,"before_deploy");
        g_ramp.ship = b->getHandle();
        if(!DeployDrawbridgePlan(b, plan))
        {
            g_ramp = Gangway();
            FreeFlightNotice(L"舷梯碰撞体创建失败，请稍候重试");
            return false;
        }
        FreeFlightNotice(winch ?
            L"正在从【舷梯绞盘台】放下舷梯并生成通道，请保持游戏运行……" :
            L"正在放下舷梯并生成通道，请保持游戏运行……");
        return true;
    }

    void ToggleGangwayFromWinch(Building* winch)
    {
        if(GangwayOpen()) Record("VEHICLE_STAIR_RETRACT_REQUEST");
        if(GangwayBusy()) { FreeFlightNotice(GangwayRetracting()?L"正在收起舷梯，请稍候":L"正在放下舷梯并重建导航，请稍候"); return; }
        if(GangwayOpen())
        {
            if(GangwayCrewBlockingRetract()) return;
            FinishStairRetractToPrivate(false, false);
            FreeFlightNotice(L"正在收起舷梯……");
            return;
        }
        if(!WinchBuilt(winch))
        {
            FreeFlightNotice(L"舷梯绞盘台尚未建造完成");
            return;
        }
        Building* b = NULL; DeckContext owner; std::wstring reason;
        if(!StairDeployPreconditions(b, owner, reason)) { FreeFlightNotice(reason); return; }
        if(!CurrentMooring(b)) { FreeFlightNotice(L"请先降落系泊停稳，再点击绞盘台放下舷梯"); return; }
        if(!ou->physics->queuesAreClearMT() || ou->navmesh->isGenerating())
        { FreeFlightNotice(L"物理或导航队列正忙，请稍候再放下舷梯"); return; }
        DeployGangwayFromTargetOrWinch(b, winch);
    }

    bool GangwayCrewBlockingRetract()
    {
        if(!GangwayOpen()) return false;
        Building* b = g_ramp.ship.getBuilding();
        const std::vector<hand> crew = LoadedPlayerCharacters();
        for(size_t i = 0; i < crew.size(); ++i)
        {
            Character* c = crew[i].getCharacter();
            if(FollowEligible(c) && CharacterOnStairTower(c, b, g_ramp.plan))
            {
                std::ostringstream ev;ev<<"VEHICLE_STAIR_BLOCKED character="<<crew[i].index<<':'<<crew[i].serial
                    <<" position="<<c->getMovement()->getPosition()<<" port="<<g_ramp.plan.portIndex;
                Record(ev.str());
                AltitudeNotice((L"请先让 "+CharacterCaption(c,crew[i])+L" 离开舷梯，再收梯或升空").c_str());
                return true;
            }
        }
        return false;
    }

    void ToggleGangway(MyGUI::WidgetPtr)
    {
        if(GangwayOpen()) Record("VEHICLE_STAIR_RETRACT_REQUEST");
        if(GangwayBusy()) { FreeFlightNotice(GangwayRetracting()?L"正在收起舷梯，请稍候":L"正在放下舷梯并重建导航，请稍候"); return; }
        if(GangwayOpen())
        {
            if(GangwayCrewBlockingRetract()) return;
            FinishStairRetractToPrivate(false, false);
            FreeFlightNotice(L"正在收起舷梯……");
            return;
        }
        Building* b = NULL; DeckContext owner; std::wstring reason;
        if(!StairDeployPreconditions(b, owner, reason)) { FreeFlightNotice(reason); return; }
        if(!CurrentMooring(b)) { FreeFlightNotice(L"系泊停稳后才能放下舷梯"); return; }
        if(!ou->physics->queuesAreClearMT() || ou->navmesh->isGenerating())
        { FreeFlightNotice(L"物理或导航队列正忙，请稍候再放下舷梯"); return; }

        DeployGangwayFromTargetOrWinch(b, FindDeckGangwayWinch(b));
    }

    void UpdateGangway(float elapsed)
    {
        if(!GangwayOpen() || !WorldLive() || ou->isLoadingFromASaveGame()) return;
        Building* b = g_ramp.ship.getBuilding();
        DeckContext owner = NativeDeckCharacter::registry.get();
        if(!b || g_target.getBuilding() != b || !CurrentMooring(b) || !owner || owner->platform.getBuilding() != b)
        {
            CancelGangway(true);
            return;
        }
        const float dt = (elapsed > 0.0f && elapsed < 0.25f) ? elapsed : 0.016f;
        const float simDt = VehicleSimDt(elapsed);
        if(g_ramp.phase == RAMP_RETRACTING)
        {
            if(simDt > 0.0f) g_ramp.unfoldProgress = (std::max)(0.0f, g_ramp.unfoldProgress - simDt / 1.8f);
            if(g_ramp.unfoldProgress <= 0.0f)
            {
                g_ramp.phase = RAMP_CLOSED;
                g_ramp.ship = hand();
                g_ramp.plan = VehicleStairTower::Plan();
                ++g_ramp.visualVersion;
                FreeFlightNotice(L"舷梯已收回，可随时升空");
            }
            return;
        }
        if(simDt > 0.0f && g_ramp.unfoldProgress < 1.0f)
            g_ramp.unfoldProgress = (std::min)(1.0f, g_ramp.unfoldProgress + simDt / 2.2f);
        const bool generating = !ou->navmesh || !ou->navmesh->generator || ou->navmesh->isGenerating();
        if(generating) g_ramp.navObservedBusy = true;
        if(g_ramp.phase == RAMP_OPEN)
        {
            if(g_ramp.globalRebakePending)
            {
                if(!ou->isPaused()) g_ramp.waitTimer += dt;
                if((g_ramp.navObservedBusy || g_ramp.waitTimer >= 0.6f) && !generating)
                {
                    g_stairNavSeeds.clear();
                    g_ramp.globalRebakePending = false;
                }
            }
            if(!generating && NativeDeckCharacter::registry.count() > 0 && g_ramp.deferredHandoffElapsed < 8.0f)
            {
                if(!ou->isPaused())
                {
                    g_ramp.deferredHandoffTimer += dt;
                    g_ramp.deferredHandoffElapsed += dt;
                }
                if(g_ramp.deferredHandoffTimer >= 0.50f)
                {
                    g_ramp.deferredHandoffTimer = 0.0f;
                    NativeDeckCharacter::Guard lock(owner->mutex);
                    const DeckMembers members = NativeDeckCharacter::registry.all();
                    for(size_t i = 0; i < members.size(); ++i)
                    {
                        HavokCharacter* h = members[i]->character;
                        Character* c = members[i]->person.getCharacter();
                        CharMovement* m = c ? c->getMovement() : NULL;
                        if(!h || !m || m->havokCharacter != h) continue;
                        const Ogre::Vector3 cp = m->getPosition();
                        Ogre::Vector3 gHit = cp;
                        unsigned int gKey = 0xFFFFFFFF;
                        const bool hasGlobalFace = ou->navmesh->getClosestPoint(cp, 6.0f, 0.0f, false, gHit, gKey) &&
                            gKey != 0xFFFFFFFF && ou->navmesh->validateFaceKey(gKey) && fabs(gHit.y - cp.y) <= 6.0f;
                        if(!hasGlobalFace) continue;
                        const hand releasedPerson = members[i]->person;
                        NativeDeckCharacter::registry.remove(members[i]);
                        ClearDeckStepCache(h);
                        ClearPrivateCharacter(h, false);
                        h->setPosition(gHit, gKey);
                        h->currentFace = h->startingFace = gKey;
                        h->boundary.m_size = h->edgeCache.edges.m_size = 0;
                        h->edgeCache.radius = 0;
                        NativeDeckCharacter::ResetMovementFailureState(m, h);
                        h->positionChanged = true;
                        std::ostringstream dev;
                        dev << "VEHICLE_STAIR_HANDOFF_DEFERRED_RELEASE character="
                            << releasedPerson.index << ':' << releasedPerson.serial
                            << " gKey=" << gKey
                            << " remainingPrivate=" << NativeDeckCharacter::registry.count();
                        Record(dev.str());
                    }
                    ClearDeckCharacterPathFailures();
                }
            }
            return;
        }

        if(g_ramp.phase == RAMP_BUILDING_NAV)
        {
            if(!ou->isPaused()) { g_ramp.waitTimer += dt; g_ramp.stepTimer += dt; }
            const bool physClear = ou->physics && ou->physics->queuesAreClearMT();
            const bool timedOut = g_ramp.waitTimer > 24.0f;
            if(timedOut && physClear && !ou->isPaused() && generating)
            {
                // Do not submit more jobs or publish unverified public faces
                // after the original timeout. The open-phase handoff rechecks
                // each person after the generator drains.
                g_ramp.pendingInteriors.clear();
            }
            const bool stepReady=g_ramp.interiorQueue.ready(generating,physClear,ou->isPaused(),
                g_ramp.navObservedBusy,g_ramp.pendingInteriors.empty(),g_ramp.stepTimer,dt);
            if(stepReady && !g_ramp.pendingInteriors.empty())
            {
                g_stairNavSeeds.clear();
                unsigned int posted=0;
                while(!g_ramp.pendingInteriors.empty() && posted<VehicleStairTower::InteriorQueue::BATCH_SIZE)
                {
                    const hand ih=g_ramp.pendingInteriors.back();
                    g_ramp.pendingInteriors.pop_back();
                    Building* ib=ih.getBuilding();
                    if(!ib || !ib->myInterior || ib->isDestroyed()) continue;
                    if(!g_shipInteriors.track(ib))
                    { Record("VEHICLE_STAIR_INTERIOR_SKIPPED owner unavailable");continue; }
                    ou->navmesh->generate(ih);
                    ++posted;
                    ++g_ramp.interiorRebakes;
                    std::ostringstream iev;
                    iev<<"VEHICLE_STAIR_INTERIOR_REBAKE building="<<ih.index<<':'<<ih.serial
                       <<" remaining="<<g_ramp.pendingInteriors.size();
                    Record(iev.str());
                }
                if(posted)
                {
                    g_ramp.interiorQueue.posted();
                    g_ramp.navObservedBusy=ou->navmesh->isGenerating();
                    g_ramp.stepTimer=0;
                    std::ostringstream batch;batch<<"VEHICLE_STAIR_BATCH batch="<<g_ramp.interiorQueue.batches
                        <<" count="<<posted<<" elapsed="<<g_ramp.waitTimer<<" remaining="<<g_ramp.pendingInteriors.size();
                    Record(batch.str());
                    return;
                }
            }
            const bool ready=(stepReady || (timedOut && physClear && !ou->isPaused() && generating)) &&
                g_ramp.pendingInteriors.empty() && g_ramp.unfoldProgress>=.98f;
            if(!ready) return;

            g_stairNavSeeds.clear();
            g_ramp.pendingInteriors.clear();
            bool connected = false;
            unsigned int deckKey = 0xFFFFFFFF, groundKey = 0xFFFFFFFF;
            if(!generating)
            {
                NavPathExistsFn pathExists = ResolveNavPathExists();
                const VehicleStairTower::Plan& plan = g_ramp.plan;
                Ogre::Vector3 deckHit = Ogre::Vector3::ZERO, groundHit = Ogre::Vector3::ZERO;
                const Ogre::Vector3 deckQ(static_cast<float>(plan.deckEntry.x), static_cast<float>(plan.deckEntry.y), static_cast<float>(plan.deckEntry.z));
                const Ogre::Vector3 groundQ(static_cast<float>(plan.groundExit.x), static_cast<float>(plan.groundExit.y), static_cast<float>(plan.groundExit.z));
                ou->navmesh->getClosestPoint(deckQ, 12.0f, 0.0f, false, deckHit, deckKey);
                ou->navmesh->getClosestPoint(groundQ, 12.0f, 0.0f, false, groundHit, groundKey);
                const bool endpointsValid = deckKey != 0xFFFFFFFF && groundKey != 0xFFFFFFFF &&
                    ou->navmesh->validateFaceKey(deckKey) && ou->navmesh->validateFaceKey(groundKey) &&
                    fabs(deckHit.y - deckQ.y) <= 8.0f && fabs(groundHit.y - groundQ.y) <= 12.0f;
                connected = endpointsValid && pathExists && pathExists(ou->navmesh, deckKey, groundKey);
            }

            size_t keptPrivate = 0;
            if(!generating)
            {
                // Last sample on the same private contexts, before the handoff.
                ObserveStairWork(b,"before_release");
                NativeDeckCharacter::Guard lock(owner->mutex);
                const DeckMembers members = NativeDeckCharacter::registry.all();
                for(size_t i = 0; i < members.size(); ++i)
                {
                    HavokCharacter* h = members[i]->character;
                    Character* c = members[i]->person.getCharacter();
                    CharMovement* m = c ? c->getMovement() : NULL;
                    if(!h || !m || m->havokCharacter != h) continue;
                    const Ogre::Vector3 cp = m->getPosition();
                    Ogre::Vector3 gHit = cp;
                    unsigned int gKey = 0xFFFFFFFF;
                    const bool hasGlobalFace = ou->navmesh->getClosestPoint(cp, 6.0f, 0.0f, false, gHit, gKey) &&
                        gKey != 0xFFFFFFFF && ou->navmesh->validateFaceKey(gKey) && fabs(gHit.y - cp.y) <= 6.0f;
                    if(!hasGlobalFace)
                    {
                        ++keptPrivate;
                        std::ostringstream kev;
                        kev << "VEHICLE_STAIR_HANDOFF_KEPT_PRIVATE character="
                            << members[i]->person.index << ':' << members[i]->person.serial
                            << " pos=(" << cp.x << ',' << cp.y << ',' << cp.z << ')'
                            << " gKey=" << gKey << " gHitY=" << gHit.y;
                        Record(kev.str());
                        continue;
                    }
                    NativeDeckCharacter::registry.remove(members[i]);
                    ClearDeckStepCache(h);
                    ClearPrivateCharacter(h, false);
                    h->setPosition(gHit, gKey);
                    h->currentFace = h->startingFace = gKey;
                    h->boundary.m_size = h->edgeCache.edges.m_size = 0;
                    h->edgeCache.radius = 0;
                    NativeDeckCharacter::ResetMovementFailureState(m, h);
                    h->positionChanged = true;
                }
            }
            ClearDeckCharacterPathFailures();
            {
                std::vector<Building*> completed;
                CollectCompletedDeckNavBuildings(b, reinterpret_cast<intptr_t>(GetModuleHandleW(NULL)), completed);
                g_ramp.lastGlobalNavFp = ComputeDeckNavChildFingerprint(b, completed);
            }
            g_ramp.phase = RAMP_OPEN;
            g_ramp.unfoldProgress = 1.0f;
            g_ramp.deferredHandoffTimer = 0.0f;
            g_ramp.deferredHandoffElapsed = 0.0f;
            std::ostringstream ev;
            ev << "VEHICLE_STAIR_OPEN drop=" << g_ramp.plan.drop
               << " connected=" << (connected ? 1 : 0)
               << " clamped=" << (g_ramp.plan.clampedMaxDrop ? 1 : 0)
               << " interiorRebakes=" << g_ramp.interiorRebakes
               << " batches=" << g_ramp.interiorQueue.batches << " elapsed=" << g_ramp.waitTimer
               << " keptPrivate=" << keptPrivate
               << " deckKey=" << deckKey << " groundKey=" << groundKey;
            if(timedOut) ev << " timeout=1";
            Record(ev.str());
            FreeFlightNotice(connected ?
                L"舷梯已放下连通，可直接右键走上走下！" :
                L"舷梯已放下（下方落差较大或地形陡峭，部分位置可能无法直通地面）");
        }
    }
