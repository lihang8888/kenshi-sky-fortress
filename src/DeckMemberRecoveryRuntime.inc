// SPDX-License-Identifier: GPL-3.0-or-later
// Called on the main thread at a committed pose, before a new step. The flight
// controller still owns the original command. Nothing here can start it.
    struct RecheckSurface
    {
        DeckEdgeSurface deck;
        const DeckMembers& crew;
        physHit source;
        Vector origin;
        bool lateral,hostOnly;
        unsigned int projected,physical,accepted,occupied;
        std::set<TargetKey> children;
        RecheckSurface(NativeDeckCharacter::Context& c,Building* b,int floor,
                       const DeckMembers& roster,const Vector& from,bool island,bool stale)
            :deck(c,b,floor,true),crew(roster),source(true,true,float(from.y-22)),origin(from),lateral(island),hostOnly(stale),
             projected(0),physical(0),accepted(0),occupied(0)
        {
            const std::map<std::string,std::set<TargetKey> >::const_iterator it=g_deckChildKeySet.find(VehicleUID(b));
            if(it!=g_deckChildKeySet.end()) children=it->second;
            if(island)
                UtilityT::traceFloorHeight(source,Ogre::Vector3(float(from.x),float(from.y+4),float(from.z)),floor);
        }
        bool project(const Vector& q,double range,Vector& nav,unsigned int& key)
        { return deck.project(q,range,nav,key); }
        bool supported(const Vector& nav,int index)
        {
            if(!index) ++projected;
            if(!deck.supported(nav,index)) return false;
            if(index) return true;
            ++physical;
            const physHit& hit=deck.centre;
            const TargetKey id(hit.hitObject);
            const bool host=id==TargetKey(deck.member.platform);
            const bool child=!host && children.count(id) && LiveDeckChild(deck.host,hit.hitObject);
            // A steep source identifies the building only. It is never
            // accepted as a standing surface, even on the correct floor.
            const bool matches=lateral && source.hit && !source._traceWasAborted && source.hitObject.isValid() &&
                TargetKey(source.hitObject)==id && source.group()==hit.group();
            if(!DeckMemberRecovery::sameFloor(host,child,hostOnly,hit.normal.y,lateral,matches,
                matches?source.position.y-nav.y:0)) return false;
            ++accepted;
            return true;
        }
        bool wideHull() const
        {
            return deck.layer==0 && source.hit && !source._traceWasAborted && source.hitObject.isValid() &&
                TargetKey(source.hitObject)==TargetKey(deck.member.platform) && source.normal.y>=.95f &&
                fabs(source.position.y-origin.y)<=2;
        }
        bool clear(const Vector& p,double radius)
        {
            if(!lateral) return true;
            const Vector d=p-origin;
            if(d.x*d.x+d.z*d.z>48.*48.)
            {
                if(!wideHull() || !DeckMemberRecovery::continuousFloor(deck,origin,p)) return false;
            }
            for(size_t i=0;i<crew.size();++i)
            {
                const DeckContext& other=crew[i];
                if(other.get()==&deck.member || other->shared!=deck.member.shared) continue;
                Character* c=other->person.getCharacter();
                CharMovement* m=c?c->getMovement():NULL;
                if(!m || !other->character || m->havokCharacter!=other->character) return false;
                const double r=(std::max)(4.,10.*other->character->radius);
                if(!DeckCrewFrame::clearOf(p,Vector(m->pos.x,m->pos.y,m->pos.z),radius+r+1))
                { ++occupied;return false; }
            }
            return true;
        }
    };

    enum RecheckResult { RecheckReady, RecheckWait, RecheckStop };
    RecheckResult RecheckDeckMember(Building* b,MemberRecheck& ticket,bool early)
    {
        const DeckContext owner=NativeDeckCharacter::registry.get(),member=ticket.member.lock();
        const DeckMemberRecovery::Window& window=ticket.window;
        if(!owner || !member || owner!=ticket.owner.lock() || !owner->shared ||
           owner->shared!=member->shared || !b || !Ready() || !OwnVehicle(b) || !b->isPhysical() ||
           owner->platform.getBuilding()!=b || member->platform.getBuilding()!=b ||
           !owner->liveShiftVerified || !owner->liveRigidVerified || !member->liveShiftVerified ||
           !member->character || !member->proxy || !member->deck.sourceReady() ||
           GangwayOpen() || g_loadRecoveryPending || g_follow.active() || g_sync.busy() ||
           g_independent.busy() || ou->isLoadingFromASaveGame() || !ou->physics || !ou->navmesh ||
           !owner->sameRotation(b->getOrientation()) ||
           !DeckCharacterPolicy::SamePlatformPose(owner->platformPosition,PositionOf(b)) ||
           !window.current(g_interactionVoyage,owner->shifts,member->shifts,DeckChildGeneration(),
                           owner->shared->navChildFingerprint,GetTickCount())) return RecheckStop;
        // Restore deferred fixtures first, including furniture at an island.
        if(ou->navmesh->isGenerating() || !ou->physics->queuesAreClearMT()) return RecheckWait;
        if(!FlushDeferredFlightPhysics(b,"crew_recheck",owner) ||
           !window.current(g_interactionVoyage,owner->shifts,member->shifts,DeckChildGeneration(),
                           owner->shared->navChildFingerprint,GetTickCount())) return RecheckStop;
        if(!ou->physics->queuesAreClearMT()) return RecheckWait;

        NativeDeckCharacter::Guard guard(owner->mutex);
        HavokCharacter* actor=member->character;
        Character* c=member->person.getCharacter();
        CharMovement* m=c?c->getMovement():NULL;
        if(!FollowEligible(c) || !m || !actor || m->havokCharacter!=actor ||
           NativeDeckCharacter::registry.forCharacter(actor)!=member) return RecheckStop;
        // Preserve stationary turrets, beds, carrying and scripted movement.
        // Their ordinary support check may still succeed on the smaller step.
        if(m->movementMode!=MOVE_NORMAL || m->animationOverride || c->isCarryingSomething ||
           !c->isUsingTurret.isNull() || actor->characterState==HavokCharacter::MANUAL ||
           !ReadableSpan(c,0x300) || NativeDeckProbe::At<int>(c,0x2F8)!=0 ||
           !c->canTakePlayerOrdersAtThisTime() || !(actor->radius>0 && actor->radius<=.8f))
            return RecheckReady;
        // Existing, more specific edge, envelope, ramp and floor witnesses
        // have priority. A failed check never licenses a move from terrain.
        if(!early) ResolveDeckGround(*member,m,true);
        if(c->getMovement()!=m || m->havokCharacter!=actor) return RecheckStop;
        if(!member->shared || member->shared->primaryComponent<0 || member->shared->faceComponents.empty())
            return RecheckReady;
        NativePlatformMotion::TryLock gate;
        if(!gate.locked() || !ou->physics->queuesAreClearMT()) return RecheckWait;
        NativeDeckCharacter::Scope scope(*member);
        const Vector feet(m->pos.x,m->pos.y,m->pos.z);
        const Vector h=NativeDeckProbe::Value(NativeDeckProbe::At<TransientSeeds::Point4>(&actor->position,0))*10;
        if(!DeckMemberRecovery::sameColumn(feet,h) || !PointWithinShipAirborneEnvelope(b,m->pos))
            return RecheckReady;
        const int floor=m->getCurrentFloor();
        if(floor<0 || floor>3) return RecheckReady;
        const bool stale=ShouldResetStaleDeckFloorState(b,c,m,true);
        const int layer=stale?0:floor;
        DeckEdgeSurface start(*member,b,layer,true);
        Vector nearPoint;unsigned int nearest=~0U;
        const bool onPrimary=start.project(h,2,nearPoint,nearest) && DeckCharacterPolicy::OnSurface(h,nearPoint);
        const unsigned int oldKey=actor->currentFace;
        const int component=oldKey!=~0U && member->proxy->validateFaceKey(oldKey)?
            DeckCharacterPolicy::FaceKeyComponent(member->shared->faceComponents,oldKey):-1;
        const bool current=component==member->shared->primaryComponent;
        const bool island=DeckMemberRecovery::isolated(stale,component,member->shared->primaryComponent,onPrimary);
        if(early)
        {
            const Ogre::Vector3 f=member->platformRotation*Ogre::Vector3::UNIT_Z;
            const DeckWorkRoute::Pose pose(member->platformPosition,f.x,f.z,member->shifts);
            Vector here;
            if(!island || !pose.valid() || !member->routeIsland.pending ||
               !member->routeIsland.matches(oldKey,pose.local(h),member->shared->navChildFingerprint,GetTickCount()) ||
               member->deck.closest(h,here,Vector(2,3,2))!=oldKey || !DeckCharacterPolicy::OnSurface(h,here))
                return RecheckReady;
        }
        if(current && !stale && fabs(feet.y-h.y)<2) return RecheckReady;
        const DeckMembers crew=NativeDeckCharacter::registry.all();
        RecheckSurface surface(*member,b,layer,crew,h,island,stale);
        const double radius=(std::max)(4.,10.*actor->radius);
        Vector dest;unsigned int face=~0U;
        if(!DeckMemberRecovery::find(surface,h,radius,island,dest,face,early && surface.wideHull(),early))
        {
            std::ostringstream ev;ev<<"DECK_MEMBER_NO_LANDING character="<<member->person.index<<':'<<member->person.serial
              <<" shift="<<owner->shifts<<" floor="<<floor<<" face="<<oldKey<<" component="<<component
              <<" early="<<early<<" primary="<<member->shared->primaryComponent<<" island="<<island<<" stale="<<stale
              <<" feet="<<m->pos<<" actorY="<<h.y<<" projected="<<surface.projected
              <<" physical="<<surface.physical<<" sameFloor="<<surface.accepted<<" occupied="<<surface.occupied;
            if(island && surface.source.hit && !surface.source._traceWasAborted)
                ev<<" source="<<surface.source.hitObject.index<<':'<<surface.source.hitObject.serial
                  <<" group="<<surface.source.group()<<" normalY="<<surface.source.normal.y;
            Record(ev.str());
            if(early || !island) return RecheckReady;
            return ++ticket.misses<2?RecheckWait:RecheckStop;
        }
        if(!window.current(g_interactionVoyage,owner->shifts,member->shifts,DeckChildGeneration(),
                           owner->shared->navChildFingerprint,GetTickCount()) ||
           !ou->physics->queuesAreClearMT() || m->havokCharacter!=actor || m->getCurrentFloor()!=floor)
            return RecheckStop;
        const Ogre::Vector3 target(float(dest.x),float(dest.y),float(dest.z));
        if(early && (!member->routeIsland.pending || actor->currentFace!=oldKey ||
           unsigned(GetTickCount()-member->routeIsland.stamp)>750)) return RecheckReady;
        if(stale) c->notifyIndoors(hand());
        if(island || stale) m->_setPositionAndTeleport(target,layer);
        if(c->getMovement()!=m || m->havokCharacter!=actor) return RecheckStop;
        if(early) actor->clearPath();
        m->pos=target;c->pos=target;
        m->building=surface.deck.centre.hitObject;m->floorGroup=surface.deck.centre.group();
        m->teleportCollisionHull(target);
        NativeDeckProbe::At<TransientSeeds::Point4>(&actor->position,0)=NativeDeckProbe::Point(dest*.1);
        actor->currentFace=actor->startingFace=face;actor->positionChanged=true;
        actor->boundary.m_size=actor->edgeCache.edges.m_size=0;actor->edgeCache.radius=0;
        NativeDeckCharacter::ResetMovementFailureState(m,actor);
        member->routeIsland.cancel();
        member->workRoute.clear();member->envelope.clear();member->flightFooting.clear();
        ClearDeckStepCache(actor);
        std::ostringstream ev;ev<<(early?"DECK_ROUTE_ISLAND_REPAIRED":"DECK_MEMBER_REPAIRED")<<" character="<<member->person.index<<':'<<member->person.serial
          <<" kind="<<(island?"island":stale?"stale_floor":"footing")<<" shift="<<owner->shifts
          <<" oldFace="<<oldKey<<" face="<<face<<" floor="<<layer<<" fromY="<<feet.y
          <<" actorY="<<h.y<<" to="<<target<<" owner="<<m->building.index<<':'<<m->building.serial;
        Record(ev.str());
        return RecheckReady;
    }

    // A path miss is not a failed ship movement. Never arm the rollback
    // ticket or modify the flight controller, including when no spot is safe.
    void CheckRouteIslands()
    {
        if(!InterlockedExchange(&NativeDeckCharacter::pendingIsland,0)) return;
        const DeckContext owner=NativeDeckCharacter::registry.get();
        if(!owner || !owner->shared) return;
        const DeckMembers crew=NativeDeckCharacter::registry.all();
        NativeDeckCharacter::Guard guard(owner->mutex);
        const bool eligible=FlightMotionActive() && !GangwayOpen() && !g_loadRecoveryPending &&
            !g_sync.busy() && !g_follow.active() && !g_independent.busy() && !ou->isLoadingFromASaveGame();
        bool attempted=false;
        for(size_t i=0;i<crew.size();++i)
        {
            const DeckContext& member=crew[i];
            if(!member || member->shared!=owner->shared) continue;
            DeckMemberRecovery::RouteIsland& signal=member->routeIsland;
            if(!signal.pending) continue;
            const DWORD now=GetTickCount();
            HavokCharacter* actor=member->character;
            Character* c=member->person.getCharacter();
            CharMovement* m=c?c->getMovement():NULL;
            if(!eligible || !actor || !m || m->havokCharacter!=actor || actor->currentFace!=signal.face ||
               owner->shared->navChildFingerprint!=signal.layout || unsigned(now-signal.stamp)>750)
            { signal.cancel();continue; }
            if(attempted || g_memberRecheck.pending || !ou->physics || !ou->physics->queuesAreClearMT() ||
               !ou->navmesh || ou->navmesh->isGenerating())
            { InterlockedExchange(&NativeDeckCharacter::pendingIsland,1);continue; }
            NativePlatformMotion::TryLock gate;
            if(!gate.locked()) { InterlockedExchange(&NativeDeckCharacter::pendingIsland,1);continue; }
            attempted=true;
            MemberRecheck ticket;ticket.arm(owner,member,DeckChildGeneration());
            std::ostringstream ev;ev<<"DECK_ROUTE_ISLAND_CHECK character="<<member->person.index<<':'<<member->person.serial
                <<" face="<<signal.face<<" shift="<<owner->shifts<<" ageMs="<<unsigned(now-signal.stamp);
            Record(ev.str());
            const RecheckResult result=RecheckDeckMember(g_target.getBuilding(),ticket,true);
            if(result==RecheckWait && signal.pending)
                InterlockedExchange(&NativeDeckCharacter::pendingIsland,1);
            else signal.consume(GetTickCount());
        }
    }
