// SPDX-License-Identifier: GPL-3.0-or-later
// Bounded native residency requests, separate from hull/private-nav motion.
    VehicleStreaming::Cell StreamCell(ZoneMap* zone)
    { return zone?VehicleStreaming::Cell(zone->coordinates.x,zone->coordinates.y):VehicleStreaming::Cell(-1,-1); }

    void CollectVehicleHomes(std::vector<VehicleStreaming::Cell>& homes,Building* b)
    {
        if(!b || !ou->zoneMgr) return;
        VehicleStreaming::Append(homes,StreamCell(ou->zoneMgr->getZoneMapFromBuildingHandle(b->getHandle())),VehicleStreaming::REQUEST_LIMIT);
        // Town/container ownership can differ from the scene node's new zone.
        VehicleStreaming::Append(homes,StreamCell(b->getZoneMapLocation()),VehicleStreaming::REQUEST_LIMIT);
        if(g_loadRecoveryPending && VehicleUID(b)==g_loadSnapshot.instanceID && g_loadSnapshot.homeX>=0 && g_loadSnapshot.homeZ>=0)
            VehicleStreaming::Append(homes,VehicleStreaming::Cell(g_loadSnapshot.homeX,g_loadSnapshot.homeZ),VehicleStreaming::REQUEST_LIMIT);
    }
    void ResetVehicleStreaming()
    { g_streamShips.clear();g_streamShipHomes.clear();g_streamHomes.clear();g_streamRequests.clear();g_streamStamp=g_streamReportStamp=0;g_streamWaiting=false; }
    void AppendCapturedVehicleHomes(std::vector<VehicleStreaming::Cell>& homes,const std::string& uid)
    {
        const std::map<std::string,std::vector<VehicleStreaming::Cell> >::const_iterator found=g_streamShipHomes.find(uid);
        if(found==g_streamShipHomes.end()) return;
        for(size_t i=0;i<found->second.size();++i)
            VehicleStreaming::Append(homes,found->second[i],VehicleStreaming::REQUEST_LIMIT);
    }

    bool RetainVehicleHome(Building* b)
    {
        if(!g_streamReady || !OwnVehicle(b) || !ou->zoneMgr) return false;
        ZoneMap* original=ou->zoneMgr->getZoneMapFromBuildingHandle(b->getHandle());
        if(!original || !original->isLoadedMT()) return false;
        const std::map<std::string,hand>::const_iterator cached=g_streamShips.find(VehicleUID(b));
        if(cached!=g_streamShips.end() && TargetKey(cached->second)==TargetKey(b->getHandle()))
        { RefreshVehicleStreaming();return true; }
        std::vector<VehicleStreaming::Cell> homes;homes.reserve(VehicleStreaming::REQUEST_LIMIT);
        for(std::map<std::string,hand>::iterator it=g_streamShips.begin();it!=g_streamShips.end();)
        {
            Building* ship=it->second.getBuilding();
            if(!OwnVehicle(ship)) { g_streamShipHomes.erase(it->first);g_streamShips.erase(it++); }
            else { AppendCapturedVehicleHomes(homes,it->first);++it; }
        }
        std::vector<VehicleStreaming::Cell> captured;captured.reserve(2);CollectVehicleHomes(captured,b);
        for(size_t i=0;i<captured.size();++i) VehicleStreaming::Append(homes,captured[i],VehicleStreaming::REQUEST_LIMIT);
        if(homes.size()>VehicleStreaming::HOME_LIMIT || (g_streamShips.size()>=32 && !g_streamShips.count(VehicleUID(b)))) return false;
        const bool fresh=!g_streamShips.count(VehicleUID(b));
        g_streamShips[VehicleUID(b)]=b->getHandle();g_streamShipHomes[VehicleUID(b)]=captured;g_streamHomes=homes;
        RefreshVehicleStreaming(fresh);
        if(fresh)
        {
            std::ostringstream event;event<<"VEHICLE_HOME_LEASE uid="<<VehicleUID(b)<<" homes="<<homes.size()
                <<" original="<<original->coordinates.x<<','<<original->coordinates.y<<" lifetimeOwnerUnchanged=1";Record(event.str());
        }
        return true;
    }
    bool AppendStreamRegion(const Vector& position,const Ogre::Vector3& offset,const Ogre::Vector3& half)
    {
        const Ogre::Vector3 center(static_cast<float>(position.x)+offset.x,static_cast<float>(position.y)+offset.y,static_cast<float>(position.z)+offset.z);
        ZoneMap* low=ou->zoneMgr->getZoneMap(center-Ogre::Vector3(half.x,0,half.z));
        ZoneMap* high=ou->zoneMgr->getZoneMap(center+Ogre::Vector3(half.x,0,half.z));
        if(!low || !high) return false;
        const int x0=(std::min)(low->coordinates.x,high->coordinates.x),x1=(std::max)(low->coordinates.x,high->coordinates.x);
        const int z0=(std::min)(low->coordinates.y,high->coordinates.y),z1=(std::max)(low->coordinates.y,high->coordinates.y);
        if((x1-x0+1)*(z1-z0+1)>static_cast<int>(VehicleStreaming::REQUEST_LIMIT)) return false;
        for(int x=x0;x<=x1;++x) for(int z=z0;z<=z1;++z)
            if(!VehicleStreaming::Append(g_streamRequests,VehicleStreaming::Cell(x,z),VehicleStreaming::REQUEST_LIMIT)) return false;
        return true;
    }
    void RefreshVehicleStreaming(bool force)
    {
        if(!g_streamReady || !InGame() || !ou->zoneMgr) return;
        const DWORD now=GetTickCount();
        if(!force && g_streamStamp && static_cast<DWORD>(now-g_streamStamp)<VehicleStreaming::PERIOD_MS) return;
        g_streamStamp=now;g_streamHomes.clear();g_streamRequests.clear();
        g_streamHomes.reserve(VehicleStreaming::REQUEST_LIMIT);g_streamRequests.reserve(VehicleStreaming::REQUEST_LIMIT);
        for(std::map<std::string,hand>::iterator it=g_streamShips.begin();it!=g_streamShips.end();)
        {
            Building* b=it->second.getBuilding();
            if(!OwnVehicle(b)) { g_streamShipHomes.erase(it->first);g_streamShips.erase(it++); }
            else { AppendCapturedVehicleHomes(g_streamHomes,it->first);++it; }
        }
        for(size_t i=0;i<g_streamHomes.size();++i)
            VehicleStreaming::Append(g_streamRequests,g_streamHomes[i],VehicleStreaming::REQUEST_LIMIT);
        std::vector<VehicleStreaming::Cell> childHomes;
        childHomes.reserve(VehicleStreaming::REQUEST_LIMIT);
        if(g_loadRecoveryPending)
        {
            // Only request a bounded region from the saved handle hint. Binding
            // still requires the exact persistent UID/template/ownership match.
            const VehicleStreaming::Cell savedHome(g_loadSnapshot.homeX,g_loadSnapshot.homeZ);
            if(savedHome.valid()) VehicleStreaming::Append(g_streamRequests,savedHome,VehicleStreaming::REQUEST_LIMIT);
            const hand hint=SavedHandle(g_loadSnapshot.platform);
            VehicleStreaming::Append(g_streamRequests,StreamCell(ou->zoneMgr->getZoneMapFromBuildingHandle(hint)),VehicleStreaming::REQUEST_LIMIT);
            AppendStreamRegion(g_loadSnapshot.position,Ogre::Vector3::ZERO,Ogre::Vector3(100,0,100));
            for(size_t i=0;i<g_loadSnapshot.buildings.size();++i)
            {
                const DeckSave::BuildingRecord& rec=g_loadSnapshot.buildings[i];
                if(rec.homeX>=0 && rec.homeZ>=0)
                {
                    const VehicleStreaming::Cell hc(rec.homeX,rec.homeZ);
                    VehicleStreaming::Append(childHomes,hc,VehicleStreaming::REQUEST_LIMIT);
                    VehicleStreaming::Append(g_streamRequests,hc,VehicleStreaming::REQUEST_LIMIT);
                }
                const hand ch=SavedHandle(rec.identity);
                VehicleStreaming::Append(g_streamRequests,StreamCell(ou->zoneMgr->getZoneMapFromBuildingHandle(ch)),VehicleStreaming::REQUEST_LIMIT);
            }
            std::vector<hand> created;
            g_createdVehicles.read(created);
            for(size_t i=0;i<created.size();++i)
                VehicleStreaming::Append(g_streamRequests,StreamCell(ou->zoneMgr->getZoneMapFromBuildingHandle(created[i])),VehicleStreaming::REQUEST_LIMIT);
        }
        Building* b=g_target.getBuilding();
        if(OwnVehicle(b) && b->isPhysical() && (DeckCharacterActive() || g_vehicleControl.active()))
        {
            const Ogre::Aabb bounds=b->getAABB();
            if(ValidBounds(bounds))
            {
                const Vector position=PositionOf(b);
                Vector intent=g_freeFlight.continuous()?g_freeFlight.direction():(g_freeFlight.active()?g_freeFlight.goal()-position:Vector());
                if(g_freeFlight.braking()) intent=Vector();
                const Ogre::Vector3 offset=bounds.mCenter-b->pos;
                AppendStreamRegion(position,offset,bounds.mHalfSize);
                if(g_freeFlight.waitingForRegion())
                {
                    const float r=static_cast<float>(g_freeFlight.corridorRadius());
                    AppendStreamRegion(g_freeFlight.corridor(),Ogre::Vector3::ZERO,Ogre::Vector3(r,0,r));
                }
                AppendStreamRegion(VehicleStreaming::Lookahead(position,g_freeFlight.velocity(),intent),offset,bounds.mHalfSize);
                AppendStreamRegion(VehicleStreaming::Lookahead(position,g_freeFlight.velocity(),Vector()),offset,bounds.mHalfSize);
            }
            const std::map<std::string,std::vector<hand> >::const_iterator chIt=g_deckChildHandles.find(VehicleUID(b));
            if(chIt!=g_deckChildHandles.end())
            {
                for(size_t i=0;i<chIt->second.size();++i)
                {
                    Building* cb=chIt->second[i].getBuilding();
                    if(!cb || cb->isDestroyed()) continue;
                    const VehicleStreaming::Cell ccell=StreamCell(ou->zoneMgr->getZoneMapFromBuildingHandle(chIt->second[i]));
                    VehicleStreaming::Append(childHomes,ccell,VehicleStreaming::REQUEST_LIMIT);
                    VehicleStreaming::Append(g_streamRequests,ccell,VehicleStreaming::REQUEST_LIMIT);
                }
            }
        }
        for(size_t i=0;i<g_streamRequests.size();++i)
        {
            const VehicleStreaming::Cell& cell=g_streamRequests[i];ZoneMap* zone=ou->zoneMgr->getZoneMap(cell.x,cell.z);
            float lease=(std::max)(VehicleStreaming::LeaseSeconds(cell,g_streamHomes),VehicleStreaming::LeaseSeconds(cell,childHomes));
            if(g_loadRecoveryPending) lease=(std::max)(lease,VehicleStreaming::LEASE_SECONDS);
            // range0: this requests exactly one region through the same native
            // activation/queue path; it does not load the full remote voyage.
            if(zone)
            {
                ou->zoneMgr->activateZoneMap(zone,zone->coordinates,0,ACTIVATION_CAMERA,lease);
                if(g_loadRecoveryPending)
                    ou->zoneMgr->activateZoneMap(zone,zone->coordinates,0,ACTIVATION_PLAYER_CHARACTER,lease);
            }
        }
        if(!g_streamRequests.empty() && (!g_streamReportStamp || static_cast<DWORD>(now-g_streamReportStamp)>=5000))
        {
            g_streamReportStamp=now;
            std::ostringstream event;event<<"VEHICLE_STREAM_STATE ships="<<g_streamShips.size()<<" requests="<<g_streamRequests.size()<<" homes=";
            for(size_t i=0;i<g_streamHomes.size();++i)
            {
                const VehicleStreaming::Cell& cell=g_streamHomes[i];ZoneMap* home=ou->zoneMgr->getZoneMap(cell.x,cell.z);
                event<<cell.x<<','<<cell.z<<':'<<(home && home->isLoadedMT())<<';';
            }
            if(g_loadRecoveryPending)
            {
                event<<" loading=";
                for(size_t i=0;i<g_streamRequests.size();++i)
                {
                    const VehicleStreaming::Cell& cell=g_streamRequests[i];
                    ZoneMap* zone=ou->zoneMgr->getZoneMap(cell.x,cell.z);
                    event<<cell.x<<','<<cell.z<<':'<<(zone && zone->isLoadedMT())<<';';
                }
            }
            Record(event.str());
        }
    }
    bool RepairVehicleGrid(Building* b)
    {
        if(!g_streamReady || !b || !ou->zoneMgr) return false;
        const unsigned int expected=ou->zoneMgr->buildingGrid.getFullKey(b->pos);
        if(expected==~0U) return false;
        if(b->spacialKey==expected) return true;
        const unsigned int before=b->spacialKey;
        const ZoneSpacialGrid::Result changed=ou->zoneMgr->buildingGrid.update(b);
        if(changed==ZoneSpacialGrid::UNLOADED_ZONE || b->spacialKey!=expected) return false;
        if((before>>16)!=(expected>>16) && OwnVehicle(b))
        {
            std::ostringstream event;event<<"VEHICLE_GRID_ZONE before="<<before<<" after="<<expected
                <<" ownerContainer="<<b->getHandle().container<<" homeLease=1";Record(event.str());
        }
        return true;
    }
