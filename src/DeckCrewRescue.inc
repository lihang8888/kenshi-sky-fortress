// SPDX-License-Identifier: GPL-3.0-or-later
// Explicit, stopped-only move near another member on the same floor.
// No saved IDs, background relocation or fallback to global navigation.
    bool CrewLanding(const DeckContext& member,Building* host,int floor,unsigned int anchorFace,
                     const Vector& point,double radius,Vector& landing,unsigned int& face,physHit& support)
    {
        const std::vector<int>& components=member->shared->faceComponents;
        if(DeckCharacterPolicy::FaceKeyComponent(components,anchorFace)<0) return false;
        // Check the centre and the four edges of the standing footprint.
        static const int dx[]={0,1,0,-1,0},dz[]={0,0,1,0,-1};
        for(int i=0;i<5;++i)
        {
            const Vector query=point+Vector(radius*dx[i],0,radius*dz[i]);
            Vector onMesh;
            const unsigned int key=member->deck.closest(query,onMesh,Vector(2,3,2));
            if(!DeckCharacterPolicy::FaceKeysConnected(components,anchorFace,key) ||
                !member->proxy->validateFaceKey(key) || !DeckCrewFrame::nearSurface(query,onMesh,1.5)) return false;
            // One floor only. Never substitute the lower hull for a roof.
            physHit hit(true,true,static_cast<float>(onMesh.y-3));
            UtilityT::traceFloorHeight(hit,Ogre::Vector3(static_cast<float>(onMesh.x),static_cast<float>(onMesh.y+18),
                static_cast<float>(onMesh.z)),floor);
            if(!hit.hit || hit._traceWasAborted || !IsDeckHostOrChild(host,hit.hitObject) ||
                !DeckCrewFrame::nearSurface(onMesh,Vector(hit.position.x,hit.position.y,hit.position.z),1.5)) return false;
            if(!i) { landing=onMesh;face=key;support=hit; }
            else if(hit.group()!=support.group() || fabs(onMesh.y-landing.y)>1.5) return false;
        }
        return true;
    }

    void RescueSelectedCrew()
    {
        if(!Ready() || !ou->player || ou->isLoadingFromASaveGame() || g_loadRecoveryPending ||
           g_independent.busy() || g_sync.busy() || g_follow.active() || FlightMotionActive() || GangwayOpen() ||
           g_altPhase!=ALT_IDLE || g_freeFlight.altitudeActive() ||
           g_deferredFlight.active || !ou->physics || !ou->navmesh || ou->navmesh->isGenerating())
        { FreeFlightNotice(L"请停稳并收起舷梯，等待甲板就绪");return; }
        Building* host=g_target.getBuilding();
        if(!OwnVehicle(host) || !host->isPhysical()) { FreeFlightNotice(L"请先接管飞艇");return; }
        lektor<RootObject*> selected;
        ou->player->getAllSelectedObjects(selected,CHARACTER);
        Character* c=ou->player->selectedCharacter.getCharacter();
        if(selected.size()!=1 || !selected[0] || selected[0]->getHandle().getCharacter()!=c || !FollowEligible(c))
        { FreeFlightNotice(L"请只选中一个需要脱困的己方船员");return; }
        CharMovement* m=c->getMovement();
        HavokCharacter* h=m?m->havokCharacter:NULL;
        const DeckContext member=h?NativeDeckCharacter::registry.forCharacter(h):DeckContext();
        if(!member || member->person.getCharacter()!=c || member->platform.getBuilding()!=host ||
            !member->shared || !member->proxy || !member->liveShiftVerified || !member->deck.sourceReady() ||
            c->inSomething!=IN_NOTHING || m->movementMode!=MOVE_NORMAL || m->animationOverride || !c->canTakePlayerOrdersAtThisTime() || c->isCarryingSomething ||
            !c->isUsingTurret.isNull() || h->characterState==HavokCharacter::MANUAL)
        { FreeFlightNotice(L"仅支持甲板上能独立行走、未背人且未操作设备的船员");return; }
        const DeckMembers roster=NativeDeckCharacter::registry.all();
        NativePlatformMotion::TryLock physics;
        if(!physics.locked() || !ou->physics->queuesAreClearMT())
        { FreeFlightNotice(L"物理队列忙，请暂停后再点船员脱困");return; }
        NativeDeckCharacter::Scope scope(*member);
        const int floor=m->getCurrentFloor();
        const Vector from(m->pos.x,m->pos.y,m->pos.z);
        if(!(h->radius>0 && h->radius<=0.8f) || !from.finite())
        { FreeFlightNotice(L"无法确认船员体型或当前位置");return; }
        const double r=(std::max)(4.0,double(h->radius)*10);
        std::vector<Vector> occupied;
        std::vector<std::pair<Vector,unsigned int> > anchors;
        for(size_t i=0;i<roster.size();++i)
        {
            const DeckContext& peer=roster[i];
            if(peer==member || peer->shared!=member->shared) continue;
            Character* other=peer->person.getCharacter();
            CharMovement* om=other?other->getMovement():NULL;
            if(!om || om->havokCharacter!=peer->character) continue;
            const Vector p(om->pos.x,om->pos.y,om->pos.z);
            occupied.push_back(p);
            if(!FollowEligible(other) || other->inSomething!=IN_NOTHING || !DeckCrewFrame::neighbour(from,p,floor,om->getCurrentFloor())) continue;
            Vector projected;
            const unsigned int k=member->deck.closest(p,projected);
            if(k!=~0U && DeckCrewFrame::nearSurface(p,projected,2) && member->proxy->validateFaceKey(k))
                anchors.push_back(std::make_pair(projected,k));
        }
        // Limit synchronous physics work even in a large crew.
        Vector dest;
        unsigned int face=~0U;
        physHit support(true,true,static_cast<float>(from.y-24));
        bool found=false;
        for(size_t attempt=0;attempt<48 && attempt<anchors.size()*16 && !found;++attempt)
        {
            const size_t i=attempt%anchors.size(),slot=attempt/anchors.size();
            const double angle=(slot%8)*0.7853981633974483;
            const double distance=2*r+4+(slot/8)*8;
            const Vector q=anchors[i].first+Vector(cos(angle)*distance,0,sin(angle)*distance);
            if(!DeckCrewFrame::neighbour(from,q,floor,floor) || !DeckCrewFrame::clearOf(from,q,r)) continue;
            bool clear=true;
            for(size_t j=0;j<occupied.size();++j)
                if(!DeckCrewFrame::clearOf(q,occupied[j],r+6)) { clear=false;break; }
            if(clear) found=CrewLanding(member,host,floor,anchors[i].second,q,r,dest,face,support) &&
                DeckCrewFrame::neighbour(from,dest,floor,floor);
        }
        if(!found)
        {
            Record("DECK_CREW_RESCUE accepted=0 reason=no_verified_peer_landing");
            FreeFlightNotice(L"未找到落脚点，请让一名队友站到附近同层的开阔处再试");return;
        }
        const Ogre::Vector3 point(static_cast<float>(dest.x),static_cast<float>(dest.y),static_cast<float>(dest.z));
        m->halt();h->clearPath();h->pathState=HavokCharacter::NONE;
        m->_setPositionAndTeleport(point,floor);
        m->destination=m->pathDestination=point;
        m->teleportCollisionHull(point);h->setPosition(point,face);
        h->currentFace=h->startingFace=face;h->positionChanged=true;
        h->boundary.m_size=h->edgeCache.edges.m_size=0;h->edgeCache.radius=0;
        m->building=support.hitObject;m->floorGroup=support.group();
        NativeDeckCharacter::ResetMovementFailureState(m,h);member->workRoute.clear();
        if(m->animation) m->animation->setPosition(point,m->getFacingDirection());
        std::ostringstream e;e<<"DECK_CREW_RESCUE accepted=1 character="<<member->person.index<<':'<<member->person.serial
            <<" floor="<<floor<<" from=("<<from.x<<','<<from.y<<','<<from.z<<") to="<<point<<" face="<<face;
        Record(e.str());FreeFlightNotice(L"已将选中船员移至同层队友附近，请重新下达移动指令");
    }
    void DashboardCrewRescue(MyGUI::WidgetPtr)
    {
        try { RescueSelectedCrew(); }
        catch(...) { Record("DECK_CREW_RESCUE exception=1");FreeFlightNotice(L"脱困操作异常，请检查船员位置"); }
    }
