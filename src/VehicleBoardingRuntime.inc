// SPDX-License-Identifier: GPL-3.0-or-later
// Hovering rope-ladder / lift boarding and disembarking while stopped.
    std::vector<Character*> CollectSelectedCharacters()
    {
        std::vector<Character*> out;
        if(!ou || !ou->player) return out;
        lektor<RootObject*> raw;
        ou->player->getAllSelectedObjects(raw, CHARACTER);
        for(unsigned int i = 0; i < raw.size(); ++i)
        {
            Character* c = raw[i] ? raw[i]->getHandle().getCharacter() : NULL;
            if(!c || !FollowEligible(c)) continue;
            bool seen = false;
            for(size_t j = 0; j < out.size(); ++j) if(out[j] == c) { seen = true; break; }
            if(!seen) out.push_back(c);
        }
        Character* primary = ou->player->selectedCharacter.getCharacter();
        if(primary && FollowEligible(primary))
        {
            bool seen = false;
            for(size_t j = 0; j < out.size(); ++j) if(out[j] == primary) { seen = true; break; }
            if(!seen) out.push_back(primary);
        }
        return out;
    }

    bool VehicleBoardingAnchor(Building* b, Vector& deckAnchor)
    {
        if(!OwnVehicle(b)) return false;
        if(DeckReference(b, deckAnchor)) return true;
        const Ogre::Aabb bounds = b->getAABB();
        if(!ValidBounds(bounds)) return false;
        deckAnchor = Vector(bounds.mCenter.x, bounds.mCenter.y + bounds.mHalfSize.y, bounds.mCenter.z);
        return deckAnchor.finite();
    }

    bool VehicleBoardingRangeCheck(Building* b, const Vector& p)
    {
        if(!b || !p.finite()) return false;
        if(NativeVehicleCollision::proxies.building == b && !NativeVehicleCollision::proxies.current.empty())
            return VehicleBoarding::InFootprintMargin(p, &NativeVehicleCollision::proxies.current[0],
                static_cast<unsigned int>(NativeVehicleCollision::proxies.current.size()), VehicleBoarding::BOARDING_MARGIN);
        const Ogre::Aabb bounds = b->getAABB();
        if(!ValidBounds(bounds)) return false;
        VehicleCollision::Box fallback;
        fallback.center = Vector(bounds.mCenter.x, bounds.mCenter.y, bounds.mCenter.z);
        fallback.half = Vector(bounds.mHalfSize.x, bounds.mHalfSize.y, bounds.mHalfSize.z);
        fallback.yaw = 0.0;
        return VehicleBoarding::InFootprintMargin(p, &fallback, 1, VehicleBoarding::BOARDING_MARGIN);
    }

    bool FindDeckBoardingSlot(const DeckContext& owner, Building* b, const Vector& deckAnchor,
        unsigned int slotHint, Ogre::Vector3& deckPos, unsigned int& deckFace)
    {
        if(!owner || !b || !deckAnchor.finite()) return false;
        const Ogre::Aabb bounds = b->getAABB();
        const float topProbeY = ValidBounds(bounds)
            ? static_cast<float>((std::max)(deckAnchor.y + 4.0, static_cast<double>(bounds.mCenter.y + bounds.mHalfSize.y + 2.0)))
            : static_cast<float>(deckAnchor.y + 4.0);
        for(unsigned int attempt = 0; attempt < VehicleBoarding::DROP_SEARCH_LIMIT; ++attempt)
        {
            const Vector offset = VehicleBoarding::SlotOffset(slotHint + attempt);
            const Vector candidate(deckAnchor.x + offset.x, deckAnchor.y, deckAnchor.z + offset.z);
            Vector hit;
            const unsigned int key = owner->deck.closest(candidate, hit);
            if(key == ~0U || !DeckCharacterPolicy::OnSurface(candidate, hit)) continue;
            const Ogre::Vector3 probe(static_cast<float>(hit.x), topProbeY, static_cast<float>(hit.z));
            physHit floorHit(true, true, static_cast<float>(hit.y - 4.0));
            UtilityT::traceFloorHeight(floorHit, probe, 0);
            if(!floorHit.hit || floorHit._traceWasAborted || !(TargetKey(floorHit.hitObject) == TargetKey(b->getHandle())))
                continue;
            if(fabs(static_cast<double>(floorHit.position.y) - hit.y) > 2.0) continue;
            deckPos = floorHit.position;
            deckFace = key;
            return true;
        }
        return false;
    }

    bool DirectTerrainHeight(const Vector& point, double& ground, bool& water)
    {
        if(!g_groundReady || !InGame() || !ou || !ou->zoneMgr || !point.finite()) return false;
        const Ogre::Vector3 p(static_cast<float>(point.x), 0.0f, static_cast<float>(point.z));
        ZoneMap* zone = ou->zoneMgr->getZoneMap(p);
        if(!zone || !zone->isLoadedMT() || !zone->terrainCollision) return false;
        ground = zone->getTerrainHeight(p.x, p.z);
        if(!_finite(ground) || ground <= -100000.0 || ground >= 100000.0) return false;
        water = UtilityT::getPositionInWater(p.x, p.z);
        return true;
    }

    struct DropFailStats
    {
        unsigned int noTerrain, water, noNav, interior, selfShip, onDeck, heightBad;
        DropFailStats() : noTerrain(0), water(0), noNav(0), interior(0), selfShip(0), onDeck(0), heightBad(0) {}
        std::string format() const
        {
            std::ostringstream oss;
            oss << "noTerrain=" << noTerrain << " water=" << water << " noNav=" << noNav
                << " interior=" << interior << " selfShip=" << selfShip
                << " onDeck=" << onDeck << " heightBad=" << heightBad;
            return oss.str();
        }
    };

    bool TryGroundDropCandidate(Building* b, const Vector& search, double deckTopY,
        Ogre::Vector3& dropPos, unsigned int& dropFace, DropFailStats& stats)
    {
        double groundY = 0.0;
        bool water = false;
        if(!DirectTerrainHeight(search, groundY, water)) { ++stats.noTerrain; return false; }
        if(water) { ++stats.water; return false; }
        Ogre::Vector3 nearest = Ogre::Vector3::ZERO;
        unsigned int key = 0xFFFFFFFF;
        const Ogre::Vector3 q1(static_cast<float>(search.x), static_cast<float>(groundY + 0.5), static_cast<float>(search.z));
        ou->navmesh->getClosestPoint(q1, 8.0f, 0.0f, false, nearest, key);
        if(key == 0xFFFFFFFF || !ou->navmesh->validateFaceKey(key) ||
            TargetKey(ou->navmesh->getHandle(key)) == TargetKey(b->getHandle()))
        {
            nearest = Ogre::Vector3::ZERO;
            key = 0xFFFFFFFF;
            const Ogre::Vector3 q2(static_cast<float>(search.x), static_cast<float>(groundY), static_cast<float>(search.z));
            ou->navmesh->getClosestPoint(q2, 16.0f, 0.0f, false, nearest, key);
        }
        if(key == 0xFFFFFFFF || !ou->navmesh->validateFaceKey(key)) { ++stats.noNav; return false; }
        if(ou->navmesh->isInterior(key)) { ++stats.interior; return false; }
        if(TargetKey(ou->navmesh->getHandle(key)) == TargetKey(b->getHandle())) { ++stats.selfShip; return false; }
        double nearGroundY = 0.0;
        bool nearWater = false;
        if(!DirectTerrainHeight(Vector(nearest.x, 0.0, nearest.z), nearGroundY, nearWater)) { ++stats.noTerrain; return false; }
        if(nearWater) { ++stats.water; return false; }
        if(static_cast<double>(nearest.y) >= deckTopY - 3.0 && fabs(static_cast<double>(nearest.y) - nearGroundY) > 6.0)
        { ++stats.onDeck; return false; }
        if(fabs(static_cast<double>(nearest.y) - nearGroundY) > 6.0)
        { ++stats.heightBad; return false; }
        dropPos = nearest;
        dropFace = key;
        return true;
    }

    bool FindGroundDropPoint(Building* b, const Vector& center, const Vector& aftDir, double deckTopY,
        unsigned int slotHint, Ogre::Vector3& dropPos, unsigned int& dropFace, std::string& failSummary)
    {
        if(!b || !g_groundReady || !ou || !ou->navmesh || !center.finite())
        {
            failSummary = "precondition_invalid";
            return false;
        }
        DropFailStats stats;
        const Vector spread = VehicleBoarding::SlotOffset(slotHint);
        const Vector origin(center.x + spread.x, center.y, center.z + spread.z);
        for(unsigned int attempt = 0; attempt < 49; ++attempt)
        {
            const Vector search = origin + VehicleBoarding::DropSpiralOffset(attempt, 10.0);
            if(TryGroundDropCandidate(b, search, deckTopY, dropPos, dropFace, stats)) return true;
        }
        Vector aft = aftDir;
        const double aftLen = std::sqrt(aft.x * aft.x + aft.z * aft.z);
        if(aftLen > 1e-6) { aft.x /= aftLen; aft.y = 0.0; aft.z /= aftLen; }
        else { aft = Vector(0.0, 0.0, -1.0); }
        const Vector right(-aft.z, 0.0, aft.x);
        const double aftDistances[4] = {20.0, 45.0, 75.0, 110.0};
        const double latOffsets[5] = {0.0, 20.0, -20.0, 40.0, -40.0};
        for(int d = 0; d < 4; ++d)
        {
            for(int l = 0; l < 5; ++l)
            {
                const Vector search(
                    origin.x + aft.x * aftDistances[d] + right.x * latOffsets[l],
                    origin.y,
                    origin.z + aft.z * aftDistances[d] + right.z * latOffsets[l]);
                if(TryGroundDropCandidate(b, search, deckTopY, dropPos, dropFace, stats)) return true;
            }
        }
        failSummary = stats.format();
        return false;
    }

    bool BoardingPreconditions(Building*& b, DeckContext& owner, std::wstring& message)
    {
        if(!DriverPlayable() || !g_vehicleControl.active() || g_vehicleSelection.phase() != VehicleSelection::READY)
        { message = L"请先接管一艘已准备就绪的浮空载具"; return false; }
        b = g_target.getBuilding();
        owner = NativeDeckCharacter::registry.get();
        if(!OwnVehicle(b) || !owner || owner->platform.getBuilding() != b || !g_groundReady)
        { message = L"甲板导航或地面数据尚未就绪"; return false; }
        if(FlightMotionActive() || g_altPhase != ALT_IDLE)
        { message = L"请先刹停并保持悬停，再使用悬梯登船或下船"; return false; }
        if(g_sync.busy() || g_loadRecoveryPending || g_follow.active() || g_observingPassengers ||
            g_followRegistry.count || g_loadHoldRegistry.count ||
            !ou->physics || !ou->physics->queuesAreClearMT() || !ou->navmesh || ou->navmesh->isGenerating())
        { message = L"引擎物理或导航正忙，请稍后再试"; return false; }
        return true;
    }

    void BoardSelectedCharacters(MyGUI::WidgetPtr)
    {
        Building* b = NULL;
        DeckContext owner;
        std::wstring busyNotice;
        if(!BoardingPreconditions(b, owner, busyNotice))
        { g_altNotice = busyNotice; FreeFlightNotice(busyNotice); RefreshDriver(); return; }
        const std::vector<Character*> selected = CollectSelectedCharacters();
        if(selected.empty())
        {
            g_altNotice = L"请先在地面或船边选中要登船的己方角色";
            FreeFlightNotice(g_altNotice);
            RefreshDriver();
            return;
        }
        Vector deckAnchor;
        if(!VehicleBoardingAnchor(b, deckAnchor))
        {
            g_altNotice = L"无法定位甲板接驳点，请稍后再试";
            FreeFlightNotice(g_altNotice);
            RefreshDriver();
            return;
        }
        NativeDeckCharacter::Guard lock(owner->mutex);
        unsigned int boarded = 0, already = 0, outOfRange = 0, full = 0, failed = 0;
        unsigned int slotIndex = static_cast<unsigned int>(NativeDeckCharacter::registry.count());
        for(size_t i = 0; i < selected.size(); ++i)
        {
            Character* c = selected[i];
            CharMovement* m = c ? c->getMovement() : NULL;
            HavokCharacter* h = m ? m->havokCharacter : NULL;
            if(!m || !h) { ++failed; continue; }
            if(NativeDeckCharacter::registry.forCharacter(h)) { ++already; continue; }
            const Ogre::Vector3 beforePos = m->getPosition();
            const Vector posVec(beforePos.x, beforePos.y, beforePos.z);
            if(!VehicleBoardingRangeCheck(b, posVec)) { ++outOfRange; continue; }
            if(h->characterState == HavokCharacter::MANUAL)
            { ++full; continue; }
            Ogre::Vector3 deckPos = Ogre::Vector3::ZERO;
            unsigned int deckFace = ~0U;
            if(!FindDeckBoardingSlot(owner, b, deckAnchor, slotIndex++, deckPos, deckFace))
            { ++failed; continue; }
            const int beforeFloor = m->getCurrentFloor();
            const unsigned int beforeFace = h->currentFace;
            m->halt();
            m->destination = deckPos;
            m->pathDestination = deckPos;
            h->clearPath();
            h->pathState = HavokCharacter::NONE;
            m->_setPositionAndTeleport(deckPos, 0);
            m->teleportCollisionHull(deckPos);
            if(m->animation) m->animation->setPosition(deckPos, m->getFacingDirection());
            if(!JoinDeckPassenger(owner, c, true))
            {
                m->_setPositionAndTeleport(beforePos, beforeFloor);
                m->teleportCollisionHull(beforePos);
                if(beforeFace != 0xFFFFFFFF && ou->navmesh->validateFaceKey(beforeFace))
                    h->setPosition(beforePos, beforeFace);
                if(m->animation) m->animation->setPosition(beforePos, m->getFacingDirection());
                ++failed;
                continue;
            }
            if(DeckContext joined = NativeDeckCharacter::registry.forCharacter(h))
            {
                NativeDeckCharacter::Scope scope(*joined);
                h->setPosition(deckPos, deckFace);
                h->currentFace = h->startingFace = deckFace;
                h->boundary.m_size = h->edgeCache.edges.m_size = 0;
                h->edgeCache.radius = 0;
                h->positionChanged = true;
            }
            ++boarded;
        }
        std::wostringstream msg;
        if(boarded > 0)
        {
            msg << L"经悬梯登船 " << boarded << L" 人";
            if(outOfRange > 0) msg << L"（另有 " << outOfRange << L" 人距船过远，请先走到船底下方附近）";
            else if(full > 0) msg << L"（部分成员已达 32 人上限）";
        }
        else if(outOfRange > 0) msg << L"所选角色距船过远（" << outOfRange << L" 人），请先走到船底下方或船边";
        else if(already > 0) msg << L"所选角色已经在甲板上（" << already << L" 人）";
        else if(full > 0) msg << L"甲板乘员已满（上限 32 人）";
        else msg << L"登船未能完成，请重试或反馈日志";
        g_altNotice = msg.str();
        FreeFlightNotice(g_altNotice);
        std::ostringstream log;
        log << "VEHICLE_BOARDING_BOARD selected=" << selected.size() << " boarded=" << boarded
            << " already=" << already << " outOfRange=" << outOfRange << " full=" << full << " failed=" << failed;
        Record(log.str());
        RefreshDriver();
    }

    void DisembarkSelectedCharacters(MyGUI::WidgetPtr)
    {
        Building* b = NULL;
        DeckContext owner;
        std::wstring busyNotice;
        if(!BoardingPreconditions(b, owner, busyNotice))
        { g_altNotice = busyNotice; FreeFlightNotice(busyNotice); RefreshDriver(); return; }
        const std::vector<Character*> selected = CollectSelectedCharacters();
        if(selected.empty())
        {
            g_altNotice = L"请先选中甲板上要下船的己方角色";
            FreeFlightNotice(g_altNotice);
            RefreshDriver();
            return;
        }
        Vector deckAnchor;
        if(!VehicleBoardingAnchor(b, deckAnchor))
        {
            g_altNotice = L"无法定位悬梯下方地面接驳点";
            FreeFlightNotice(g_altNotice);
            RefreshDriver();
            return;
        }
        const Ogre::Vector3 ladderPos = LadderStationWorldPos(b);
        Vector dropOrigin = deckAnchor;
        if(fabs(ladderPos.x) + fabs(ladderPos.y) + fabs(ladderPos.z) > 1e-4 &&
            _finite(ladderPos.x) && _finite(ladderPos.y) && _finite(ladderPos.z))
        {
            dropOrigin = Vector(ladderPos.x, ladderPos.y, ladderPos.z);
        }
        const Ogre::Vector3 fwd = b->getOrientation() * Ogre::Vector3::UNIT_Z;
        const Vector aftDir(-fwd.x, 0.0, -fwd.z);
        const double deckTopY = deckAnchor.y;
        NativeDeckCharacter::Guard lock(owner->mutex);
        unsigned int disembarked = 0, notOnboard = 0, badGround = 0, failed = 0;
        std::string lastFailSummary;
        for(size_t i = 0; i < selected.size(); ++i)
        {
            Character* c = selected[i];
            CharMovement* m = c ? c->getMovement() : NULL;
            HavokCharacter* h = m ? m->havokCharacter : NULL;
            if(!m || !h) { ++failed; continue; }
            DeckContext member = NativeDeckCharacter::registry.forCharacter(h);
            if(!member) { ++notOnboard; continue; }
            Ogre::Vector3 dropPos = Ogre::Vector3::ZERO;
            unsigned int dropFace = 0xFFFFFFFF;
            std::string failSummary;
            if(!FindGroundDropPoint(b, dropOrigin, aftDir, deckTopY, disembarked, dropPos, dropFace, failSummary))
            {
                lastFailSummary = failSummary;
                ++badGround;
                continue;
            }
            DetachDeckPassenger(member, "disembarked via rope ladder to ground");
            m->halt();
            m->destination = dropPos;
            m->pathDestination = dropPos;
            h->clearPath();
            h->pathState = HavokCharacter::NONE;
            m->_setPositionAndTeleport(dropPos, 0);
            m->teleportCollisionHull(dropPos);
            h->setPosition(dropPos, dropFace);
            h->currentFace = h->startingFace = dropFace;
            h->boundary.m_size = h->edgeCache.edges.m_size = 0;
            h->edgeCache.radius = 0;
            h->positionChanged = true;
            if(m->animation) m->animation->setPosition(dropPos, m->getFacingDirection());
            ++disembarked;
        }
        if(badGround > 0 && !lastFailSummary.empty())
        {
            std::ostringstream failLog;
            failLog << "VEHICLE_BOARDING_DISEMBARK_FAIL origin=(" << dropOrigin.x << ',' << dropOrigin.y << ',' << dropOrigin.z
                << ") deckTopY=" << deckTopY << ' ' << lastFailSummary;
            Record(failLog.str());
        }
        std::wostringstream msg;
        if(disembarked > 0)
        {
            msg << L"经悬梯下船 " << disembarked << L" 人（已恢复地面自由移动）";
            if(badGround > 0) msg << L"；另有 " << badGround << L" 人未找到安全落脚点";
        }
        else if(badGround > 0) msg << L"基地正下方地形不可站立（水面/悬崖/建筑），请移动后再下船";
        else if(notOnboard > 0) msg << L"所选角色当前不在甲板上（" << notOnboard << L" 人）";
        else msg << L"下船未能完成，请重试或反馈日志";
        g_altNotice = msg.str();
        FreeFlightNotice(g_altNotice);
        std::ostringstream log;
        log << "VEHICLE_BOARDING_DISEMBARK selected=" << selected.size() << " disembarked=" << disembarked
            << " notOnboard=" << notOnboard << " badGround=" << badGround << " failed=" << failed;
        Record(log.str());
        RefreshDriver();
    }
