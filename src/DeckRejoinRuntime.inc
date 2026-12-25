// SPDX-License-Identifier: GPL-3.0-or-later
// On departure from the private deck, use the verified walking surface
// under a raised worker for both the saved position and the native handoff.
// This does not change ordinary boarding or the character's position.
    bool InteriorCrewFloor(const DeckContext& owner,Building* host,CharMovement* m,
                           Vector& foot,Vector& nav)
    {
        if(!host || !m || !m->havokCharacter || GangwayOpen() || !ou->physics ||
           !ou->physics->queuesAreClearMT() || !host->isPhysical()) return false;
        const hand support=m->isStandingOnSomething();
        if(!support.isValid() || !IsDeckHostOrChild(host,support) || !LiveDeckChild(host,support)) return false;
        const Ogre::Vector3 pos=m->getPosition();
        const Vector actual(pos.x,pos.y,pos.z);
        if(!actual.finite()) return false;
        physHit hit(true,true,pos.y-16);
        {
            NativePlatformMotion::TryLock gate;
            if(!gate.locked() || !ou->physics->queuesAreClearMT() ||
               !TraceDeckFloor(host,pos,m->getCurrentFloor(),hit,12) ||
               !hit.hit || hit._traceWasAborted || !(TargetKey(hit.hitObject)==TargetKey(support)))
                return false;
        }
        const Vector floor(hit.position.x,hit.position.y,hit.position.z);
        if(!floor.finite()) return false;
        if(owner)
        {
            if(!owner->shared || !owner->proxy || owner->shared->primaryComponent<0 ||
               owner->platform.getBuilding()!=host || !owner->sameRotation(host->getOrientation()) ||
               !DeckCharacterPolicy::SamePlatformPose(owner->platformPosition,PositionOf(host)) ||
               !owner->deck.sourceReady()) return false;
            const unsigned int key=owner->deck.closest(floor,nav,Vector(2,2,2));
            if(key==~0U || !owner->proxy->validateFaceKey(key) ||
               DeckCharacterPolicy::FaceKeyComponent(owner->shared->faceComponents,key)!=owner->shared->primaryComponent)
                return false;
        }
        else
        {
            if(!ou->navmesh || ou->navmesh->isGenerating()) return false;
            const NavigationProbe probe=ProbeNavigation(hit.position);
            if(!probe.accepted || !probe.interior ||
               !(TargetKey(ou->navmesh->getHandle(probe.key))==TargetKey(support))) return false;
            nav=Vector(probe.nearest.x,probe.nearest.y,probe.nearest.z);
        }
        if(!DeckCrewRecovery::Landing(actual,floor,nav,hit.normal.y)) return false;
        foot=floor;
        return true;
    }

// A positive standing handle alone is not an admission test. Only a
// transferred passenger with three matching observations reaches here.
    const char* CheckSavedRejoin(const DeckContext& owner,Building* host,const Passenger& p,
                                bool& pending)
    {
        Character* c=p.character.getCharacter();
        CharMovement* m=c?c->getMovement():NULL;
        if(!m || !m->havokCharacter || !FollowEligible(c) ||
           !(TargetKey(c->getHandle())==TargetKey(p.character))) return "lifecycle";
        if(NativeDeckCharacter::registry.forCharacter(m->havokCharacter)) return "ordinary";
        const Ogre::Vector3 pos=m->getPosition();
        const Vector current(pos.x,pos.y,pos.z);
        const hand support=m->isStandingOnSomething();
        if(!PassengerTransfer::RaisedAtTransfer(p.destination,current) || m->isCurrentlyMoving() ||
           !support.isValid() || !(p.raised.support==TargetKey(support)) ||
           !IsDeckHostOrChild(host,support) || !LiveDeckChild(host,support)) return "changed";
        pending=true;
        if(!owner->proxy || !owner->shared || owner->shared->primaryComponent<0 ||
           !owner->deck.sourceReady() || !ou->physics || !ou->physics->queuesAreClearMT()) return "busy";
        if(m->havokCharacter->characterState==HavokCharacter::MANUAL) return "manual";
        unsigned int key=~0U;
        {
            NativePlatformMotion::TryLock gate;
            if(!gate.locked() || !ou->physics->queuesAreClearMT()) return "busy";
            physHit floor(true,true,pos.y-16);
            if(!TraceDeckFloor(host,pos,m->getCurrentFloor(),floor,12) ||
               !floor.hit || floor._traceWasAborted || !(TargetKey(floor.hitObject)==p.raised.support))
                return "physical";
            Vector nav;
            key=owner->deck.closest(p.destination,nav,Vector(2,2,2));
            if(key==~0U || !owner->proxy->validateFaceKey(key) ||
               DeckCharacterPolicy::FaceKeyComponent(owner->shared->faceComponents,key)!=owner->shared->primaryComponent)
                return "private_face";
            if(!PassengerTransfer::RejoinFloor(p.destination,current,
               Vector(floor.position.x,floor.position.y,floor.position.z),nav,floor.normal.y)) return "level";
        }
        // Same face binding as ordinary admission. Do not overwrite the
        // worker's animation offset, body position, job or destination.
        if(!JoinDeckPassenger(owner,c,true,key)) return "join";
        pending=false;
        return "verified";
    }

    void ReviewSavedRejoins(const DeckContext& owner,Building* host)
    {
        if(!host || !(TargetKey(host->getHandle())==g_rejoinHost) || GangwayOpen() ||
           g_loadRecoveryPending || !owner->sameRotation(host->getOrientation()) ||
           !DeckCharacterPolicy::SamePlatformPose(owner->platformPosition,PositionOf(host)))
        { g_savedRejoins.clear();return; }
        static DWORD last=0;
        const DWORD now=GetTickCount();
        const bool report=!last || DWORD(now-last)>=1000;
        for(size_t i=g_savedRejoins.size();i>0;--i)
        {
            const Passenger& p=g_savedRejoins[i-1];
            bool pending=false;
            const char* reason=CheckSavedRejoin(owner,host,p,pending);
            if(report || !pending)
            {
                std::ostringstream ev;ev<<"DECK_SAVE_REJOIN character="<<p.character.index<<':'<<p.character.serial
                    <<" reason="<<reason<<" pending="<<pending<<" enrolled="<<NativeDeckCharacter::registry.count();
                Record(ev.str());last=now;
            }
            if(!pending) g_savedRejoins.erase(g_savedRejoins.begin()+i-1);
        }
    }
