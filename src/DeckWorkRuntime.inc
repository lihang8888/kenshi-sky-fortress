// SPDX-License-Identifier: GPL-3.0-or-later
// Review normal jobs once after the private surface or drive state changes.
// This never constructs a gangway, refreshes the global mesh or runs AI inline.
#include "DeckWorkTrace.inc"
    bool g_workReviewReady=false;
    void InstallDeckWorkReview(intptr_t base)
    {
        g_workReviewReady=MatchesCode(base+0x519CB0,0x5,0x9D2CCD74U) && MatchesCode(base+0x4B24A,0x5,0xF83F2216U) &&
            MatchesCode(base+0x506260,0x17,0x809231D8U) && MatchesCode(base+0x7784,0x5,0x50D01D76U) &&
            MatchesCode(base+0x50C330,0x88,0x86DBC6FCU) && MatchesCode(base+0x790FA0,0x55,0xCC7C82B1U) &&
            MatchesCode(base+0x9F6B,0x5,0x70C23085U) && MatchesCode(base+0x2E7C10,0x40,0x676A7144U);
        Record(g_workReviewReady?"DECK_WORK_REVIEW ready=1":"DECK_WORK_REVIEW ready=0 signature_mismatch");
        if(g_workReviewReady) DeckWorkTrace::install(base);
    }

    bool ReadCrewWorkState(const DeckContext& member,Building* host,Character*& outChar,CharMovement*& outMove,
        AI*& outAi,AITaskSytem*& outTasks,OrdersReceiver*& outRecv,HavokCharacter*& outHavok,DeckWork::Crew& state)
    {
        if(!member || member->platform.getBuilding()!=host || !member->character) return false;
        Character* c=member->person.getCharacter();
        if(!FollowEligible(c)) return false;
        CharMovement* m=c->getMovement();
        AI* ai=c->getAI();
        AITaskSytem* tasks=ai?ai->getTaskSystem():NULL;
        if(!tasks || !c->getStats()) return false;
        OrdersReceiver* receiver=c->getOrdersReciever();
        if(!m || m->havokCharacter!=member->character || !ReadableSpan(tasks,sizeof(AITaskSytem)) ||
           tasks->character!=c || !ai->body || tasks->body!=ai->body || !receiver || !ReadableSpan(receiver,sizeof(OrdersReceiver)))
            return false;
        HavokCharacter* h=m->havokCharacter;
        state.enabled=receiver->isJobsEnabled() && tasks->isJobsEnabled();
        state.assigned=tasks->jobs.count || tasks->permajobs.count || receiver->jobs.count || receiver->permajobs.count;
        state.ordered=!receiver->orders.list.empty() || !tasks->orders.list.empty() ||
            c->getStats()->holdPositionMode();
        state.moving=m->isCurrentlyMoving() || h->pathState==HavokCharacter::WAITING || h->pathState==HavokCharacter::UPDATING;
        state.action=ai->body->getCurrentActionOrMessage()!=NULL || !tasks->actions.list.empty() ||
            !tasks->actionsTryList.list.empty() || tasks->currentlySubTasking;
        state.choosing=tasks->choosingGoalMode || receiver->choosingGoalMode;
        state.goal=tasks->getCurrentGoal().taskData || receiver->getCurrentGoal().taskData;
        state.planning=tasks->needGOAP;
        bool validFace=false;
        if(member->proxy && h->currentFace!=~0U)
        {
            NativeDeckCharacter::Scope scope(*member);
            validFace=member->proxy->validateFaceKey(h->currentFace);
        }
        state.protectedState=c->inSomething!=IN_NOTHING || m->movementMode!=MOVE_NORMAL || m->animationOverride || !c->isUsingTurret.isNull() ||
            h->characterState==HavokCharacter::MANUAL || !member->liveShiftVerified || !member->proxy ||
            !validFace || !c->canTakePlayerOrdersAtThisTime();
        outChar=c; outMove=m; outAi=ai; outTasks=tasks; outRecv=receiver; outHavok=h;
        return true;
    }

    void ReviewCrewWork(const DeckContext& member,Building* host,DeckWork::Trigger cause,DeckWork::Step step)
    {
        Character* c=NULL; CharMovement* m=NULL; AI* ai=NULL; AITaskSytem* tasks=NULL;
        OrdersReceiver* receiver=NULL; HavokCharacter* h=NULL;
        DeckWork::Crew state;
        if(!ReadCrewWorkState(member,host,c,m,ai,tasks,receiver,h,state)) return;
        const DeckWork::Decision how=step==DeckWork::REVIEW?state.decide():DeckWork::SKIP;
        unsigned int accepted,rejected,hits,misses,searches,reused,reprojected,blocked,outside;
        {
            NativeDeckCharacter::Guard guard(member->mutex);
            accepted=member->accepted;rejected=member->rejected;
            DeckWorkRoute::Cache& cache=member->workRoute;
            hits=cache.repeatMisses;misses=cache.misses;searches=cache.searches;
            reused=cache.reused;reprojected=cache.reprojected;blocked=cache.blocked;outside=cache.outside;
            if(how!=DeckWork::SKIP)
            {
                cache.clear();
            }
        }
        if(how!=DeckWork::SKIP)
        {
            if(!tasks->pathFailures.empty()) tasks->pathFailures.clear();
            NativeDeckCharacter::ResetMovementFailureState(m,h);
            ClearDeckBuildingBadNodes(host,false);
            if(how==DeckWork::PLAN) tasks->_NV_setNeedGOAP();
            tasks->callForUpdate(false);
        }
        std::ostringstream ev;
        ev<<"DECK_CREW_WORK phase="<<(step==DeckWork::REVIEW?"review":"observe")
            <<" event="<<(cause==DeckWork::START?"start":cause==DeckWork::STOP?"stop":"attach")
            <<" character="<<member->person.index<<':'<<member->person.serial
            <<" decision="<<(how==DeckWork::PLAN?"plan":how==DeckWork::SCHEDULE?"schedule":"skip")
            <<" enabled="<<state.enabled<<" assigned="<<state.assigned<<" manual="<<state.ordered
            <<" moving="<<state.moving<<" action="<<state.action<<" choosing="<<state.choosing
            <<" goal="<<state.goal<<" planning="<<state.planning<<" protected="<<state.protectedState
            <<" jobs="<<tasks->jobs.count<<" permanent="<<tasks->permajobs.count<<" failures="<<tasks->pathFailures.size()
            <<" accepted="<<accepted<<" rejected="<<rejected<<" queryMisses="<<misses<<" repeatMisses="<<hits
            <<" searches="<<searches<<" reused="<<reused<<" reprojected="<<reprojected<<" coolingDown="<<blocked<<" outside="<<outside;
        member->workTrace.append(ev);
        Record(ev.str());
    }

    // Observations only. A change in the output section is stronger evidence
    // than a path request; another worker can also move the products.
    struct WorkSample
    {
        TargetKey goal,operating;
        int state,units,output,batteryState;
        float progress;
        WorkSample():state(-1),units(-1),output(-1),batteryState(-1),progress(-1) {}
        bool changed(const WorkSample& b) const
        {
            return batteryState!=b.batteryState || !(goal==b.goal) || !(operating==b.operating) || state!=b.state || units!=b.units || output!=b.output ||
                int(progress*10)!=int(b.progress*10);
        }
    };
    int WorkStock(Inventory* inventory)
    {
        if(!inventory || !ReadableSpan(inventory,sizeof(*inventory))) return -1;
        const lektor<Item*>& items=inventory->_allItems;
        if(items.count>512 || items.count>items.maxSize ||
           (items.count && !ReadableSpan(items.stuff,items.count*sizeof(Item*)))) return -1;
        int n=0;
        for(unsigned int i=0;i<items.count;++i)
        {
            Item* item=items.stuff[i];
            if(!item || !ReadableSpan(item,sizeof(*item)) || item->quantity<0 || item->quantity>1000000) return -1;
            n+=item->quantity;
        }
        return n;
    }
    int WorkOutput(ProductionBuilding* production)
    {
        if(!production || !ReadableSpan(production,sizeof(*production))) return -1;
        InventorySection* section=production->outSection;
        if(!section || !ReadableSpan(section,sizeof(*section))) return -1;
        const size_t count=section->items.size();
        if(count>256 || (count && !ReadableSpan(&section->items[0],count*sizeof(InventorySection::SectionItem)))) return -1;
        int n=0;
        for(size_t i=0;i<count;++i)
        {
            Item* item=section->items[i].item;
            if(!item || !ReadableSpan(item,sizeof(*item)) || item->quantity<0 || item->quantity>1000000) return -1;
            n+=item->quantity;
        }
        return n;
    }
    void ObserveWorkCycle(const DeckContext& owner,bool reset,bool underway)
    {
        static std::map<TargetKey,WorkSample> last;
        static DWORD stamp=0;
        const DWORD now=GetTickCount();
        if(reset) { last.clear();stamp=0; }
        if(ou->isPaused() || (stamp && DWORD(now-stamp)<1000UL)) return;
        stamp=now;
        Building* host=owner->platform.getBuilding();
        if(!host || host!=g_target.getBuilding() || !host->isPhysical()) return;
        std::map<TargetKey,WorkSample> next;
        const DeckMembers members=NativeDeckCharacter::registry.all();
        for(size_t i=0;i<members.size();++i)
        {
            if(!members[i] || members[i]->platform.getBuilding()!=host) continue;
            Character* c=members[i]->person.getCharacter();
            if(!FollowEligible(c)) continue;
            AI* ai=c->getAI();
            CharMovement* m=c->getMovement();
            if(!ai || !ai->body || !m || m->havokCharacter!=members[i]->character) continue;
            Tasker* task=ai->body->getCurrentActionOrMessage();
            Building* cb=task && ReadableSpan(task,0x78) && !task->subject.isNull()?task->subject.getBuilding():NULL;
            WorkSample s;
            if(!c->isUsingTurret.isNull()) s.operating=TargetKey(c->isUsingTurret);
            s.state=task?1:0;
            const TargetKey who(members[i]->person);
            double gap=-1;
            if(cb && ReadableSpan(cb,sizeof(Building)) && cb->isPhysical() && !cb->isDestroyed() &&
               TargetKey(cb->getHandle())==TargetKey(task->subject) && IsDeckHostOrChild(host,task->subject))
            {
                s.goal=TargetKey(task->subject);
                s.state=m->isCurrentlyMoving()?2:3;
                UseableStuff* use=cb->getUseableStuff();
                if(use && ReadableSpan(use,sizeof(*use)))
                {
                    if(_finite(use->progressBarLevel) && use->progressBarLevel>=0 && use->progressBarLevel<=100)
                        s.progress=use->progressBarLevel;
                    s.units=WorkStock(use->inventory);
                    s.output=WorkOutput(cb->getProductionBuilding());
                }
                const Vector dest=DeckLocalMotion::load(&m->destination);
                const Vector feet=DeckLocalMotion::load(&m->pos);
                if(dest.finite() && feet.finite()) gap=DeckInteractionFrame::gap(feet,dest);
                if(s.state==3 && gap>=0 && gap<=4.0) s.state=4;
            }
            TurretBuilding* battery=NULL;
            if(s.operating.values[4])
            {
                Building* gun=c->isUsingTurret.getBuilding();
                if(gun && gun->isPhysical() && !gun->isDestroyed() && gun->getBuildingClass()==BCTYPE_TURRET &&
                   SkyBattery::record(TemplateID(gun)))
                {
                    battery=static_cast<TurretBuilding*>(gun);
                    GunClassTurret* weapon=battery->gunClass;
                    if(weapon && weapon->turretBuilding==battery)
                        s.batteryState=(weapon->isOutOfPower()?1:0) | (weapon->active?2:0) |
                            (battery->aimDistInDegrees>=0?4:0) | ((weapon->numShotsCurrent&15)*8);
                }
            }
            next[who]=s;
            const std::map<TargetKey,WorkSample>::const_iterator prev=last.find(who);
            if(prev!=last.end() && !s.changed(prev->second)) continue;
            const bool same=prev!=last.end() && prev->second.goal==s.goal && s.state>=2;
            const char* states[]={"idle","other","approach","stationary","near_goal"};
            std::ostringstream ev;
            ev<<"DECK_WORK_CYCLE character="<<who.values[3]<<':'<<who.values[4]<<" movingShip="<<underway
              <<" state="<<states[s.state]<<" building="<<s.goal.values[3]<<':'<<s.goal.values[4]
              <<" gap="<<gap<<" stock="<<s.units<<" progress="<<s.progress<<" output="<<s.output;
            if(s.operating.values[4]) ev<<" operatingGun="<<s.operating.values[3]<<':'<<s.operating.values[4];
            if(battery)
            {
                ev<<" battery=1 totalTurns="<<g_batteryTurns<<" mounted="<<(battery->getMountedBuilding().getBuilding()==host)
                  <<" parts="<<(battery->hingePart!=NULL)<<':'<<(battery->gunPart!=NULL)
                  <<" aim="<<battery->aimTargetPos<<" error="<<battery->aimDistInDegrees;
                if(s.batteryState>=0)
                    ev<<" power="<<!(s.batteryState&1)<<" active="<<!!(s.batteryState&2)
                      <<" ammo="<<battery->gunClass->numShotsCurrent<<'/'<<battery->gunClass->numShotsMax
                      <<" origin="<<battery->gunClass->position;
            }
            if(same && s.output>=0 && prev->second.output>=0) ev<<" outputDelta="<<s.output-prev->second.output;
            Record(ev.str());
        }
        last.swap(next);
    }

#include "DeckConstructionRuntime.inc"

    typedef std::vector< std::pair<const NativeDeckCharacter::Context*,Vector> > WatchCrewPositions;
    struct WatchNearbyCrew
    {
        const WatchCrewPositions& crew;
        const NativeDeckCharacter::Context* self;
        const Vector& here;
        int count;
        WatchNearbyCrew(const WatchCrewPositions& positions,const NativeDeckCharacter::Context* me,const Vector& pos)
            :crew(positions),self(me),here(pos),count(0) {}
        bool operator()()
        {
            count=0;
            for(size_t i=0;i<crew.size();++i)
            {
                if(crew[i].first==self) continue;
                const Vector d=crew[i].second-here;
                if(d.dot(d)<=100.0) ++count;
            }
            return count>0;
        }
    };

    void UpdateCrewWorkWatchdogs(const DeckContext& owner,bool reset,float dt)
    {
        static std::map<TargetKey,DeckWork::IdleWatchdog> s_idleWatchdogs;
        static std::map<TargetKey,DeckWork::MovementStallWatchdog> s_stallWatchdogs;
        static DWORD s_lastBadNodeScrubMs=0;
        static ConstructionReview construction;
        if(reset) { construction.reset(); s_idleWatchdogs.clear(); s_stallWatchdogs.clear(); return; }
        if(ou->isPaused() || dt<=0.0f) return;
        Building* host=owner->platform.getBuilding();
        if(!host || host!=g_target.getBuilding() || !OwnVehicle(host) || !host->isPhysical()) return;
        const Vector shipPos=PositionOf(host);
        const Ogre::Vector3 fwd=host->getOrientation()*Ogre::Vector3::UNIT_Z;
        const DeckMembers members=NativeDeckCharacter::registry.all();
        try { construction.scan(host,members); }
        catch(...) { Record("DECK_BUILD_REVIEW unavailable=1"); }
        WatchCrewPositions crewPos;
        crewPos.reserve(members.size());
        for(size_t ci=0;ci<members.size();++ci)
        {
            const DeckContext& cm=members[ci];
            if(!cm || cm->platform.getBuilding()!=host || !cm->character) continue;
            Character* cc=cm->person.getCharacter();
            if(!FollowEligible(cc)) continue;
            CharMovement* cmm=cc->getMovement();
            if(!cmm || cmm->havokCharacter!=cm->character) continue;
            const Ogre::Vector3 cmp=cmm->getPosition();
            crewPos.push_back(std::make_pair(cm.get(),Vector(cmp.x,cmp.y,cmp.z)));
        }
        for(size_t i=0;i<members.size();++i)
        {
            const DeckContext& member=members[i];
            if(!member) continue;
            try
            {
                Character* c=NULL; CharMovement* m=NULL; AI* ai=NULL; AITaskSytem* tasks=NULL;
                OrdersReceiver* receiver=NULL; HavokCharacter* h=NULL;
                DeckWork::Crew state;
                if(!ReadCrewWorkState(member,host,c,m,ai,tasks,receiver,h,state)) continue;
                const TargetKey who(member->person);
                const DeckWork::Decision how=state.decide();
                const bool hasFailures=!tasks->pathFailures.empty() ||
                    NativeDeckProbe::At<int>(m,0x368)>0 || h->pathState==HavokCharacter::FAILED;
                if(s_idleWatchdogs[who].tick(how!=DeckWork::SKIP,hasFailures,dt))
                {
                    const size_t clearedFailures=tasks->pathFailures.size();
                    tasks->pathFailures.clear();
                    NativeDeckCharacter::ResetMovementFailureState(m,h);
                    {
                        NativeDeckCharacter::Guard lock(member->mutex);
                        member->workRoute.clear();
                    }
                    const DWORD nowMs=GetTickCount();
                    if(!s_lastBadNodeScrubMs || static_cast<DWORD>(nowMs-s_lastBadNodeScrubMs)>=10000UL)
                    {
                        s_lastBadNodeScrubMs=nowMs;
                        ClearDeckBuildingBadNodes(host,true);
                    }
                    if(how==DeckWork::PLAN) tasks->_NV_setNeedGOAP();
                    tasks->callForUpdate(false);
                    std::ostringstream ev;
                    ev<<"DECK_CREW_WORK_WATCHDOG character="<<who.values[3]<<':'<<who.values[4]
                      <<" decision="<<(how==DeckWork::PLAN?"plan":"schedule")
                      <<" failuresCleared="<<clearedFailures<<" jobs="<<tasks->jobs.count
                      <<" permanent="<<tasks->permajobs.count;
                    member->workTrace.append(ev);
                    Record(ev.str());
                }

                const Ogre::Vector3 mp=m->getPosition();
                const Vector mpWorld(mp.x,mp.y,mp.z);
                WatchNearbyCrew nearby(crewPos,member.get(),mpWorld);
                const Vector localPos=DeckWork::local(mpWorld,shipPos,fwd.x,fwd.z);
                const Vector destV(m->destination.x,m->destination.y,m->destination.z);
                const double goalDistSq=destV.finite()?(mp-m->destination).squaredLength():0.0;
                const bool hasPath=h->pathState==HavokCharacter::COMPLETE && h->currentPath.m_size>0;
                const bool activeMove=!state.protectedState && hasPath &&
                    (m->isCurrentlyMoving() || state.action || h->characterState==HavokCharacter::FOLLOWING_PATH);
                const bool verticalTransition=destV.finite() && fabs(destV.y-mp.y)>10.0;
                if(s_stallWatchdogs[who].tickWithPeers(activeMove,localPos,goalDistSq,dt,nearby,verticalTransition))
                {
                    if(c->inSomething!=IN_NOTHING) continue;
                    const Ogre::Vector3 savedDest=m->destination;
                    const Ogre::Vector3 savedPathDest=m->pathDestination;
                    const int savedFloor=m->getCurrentFloor();
                    const unsigned int oldFace=h->currentFace;
                    const int oldEdges=h->currentPath.m_size;
                    const int savedNextEdge=h->nextEdge;
                    std::vector<Vector> corridorPts;
                    std::vector<unsigned int> corridorFaces;
                    if(DeckTranslation::ValidArray(h->currentPath) && h->currentPath.m_size>0)
                    {
                        corridorPts.reserve(static_cast<size_t>(h->currentPath.m_size));
                        corridorFaces.reserve(static_cast<size_t>(h->currentPath.m_size));
                        for(int ei=0;ei<h->currentPath.m_size;++ei)
                        {
                            const Vector left=NativeDeckProbe::Value(NativeDeckProbe::At<TransientSeeds::Point4>(&h->currentPath.m_data[ei].mLeft,0));
                            const Vector right=NativeDeckProbe::Value(NativeDeckProbe::At<TransientSeeds::Point4>(&h->currentPath.m_data[ei].mRight,0));
                            corridorPts.push_back((left+right)*5.0);
                            corridorFaces.push_back(h->currentPath.m_data[ei].face);
                        }
                    }

                    bool nudged=false;
                    Ogre::Vector3 insetPos=mp;
                    unsigned int insetKey=~0U;
                    const char* nudgeMode="none";
                    const char* failReason="ok";
                    float stepDist=0.0f;
                    const float fromY=mp.y;
                    float toY=mp.y;
                    if(!ou->physics || !ou->physics->queuesAreClearMT())
                    {
                        failReason="queues_busy";
                        s_stallWatchdogs[who].retrySoon(0.10);
                    }
                    else
                    {
                        NativeDeckCharacter::Scope scope(*member);
                        member->workRoute.clear();
                        NativeDeckCharacter::ResetMovementFailureState(m,h);
                        NativePlatformMotion::Lock physLock;
                        if(NativeDeckCharacter::closestOriginal && member->proxy)
                        {
                            int targetCount=0;
                            if(!corridorPts.empty())
                            {
                                std::vector<Vector> peers;
                                peers.reserve(crewPos.size());
                                for(size_t pi=0;pi<crewPos.size();++pi)
                                    if(crewPos[pi].first!=member.get()) peers.push_back(crewPos[pi].second);
                                DeckWork::CorridorTarget targets[8];
                                targetCount=DeckWork::SelectCorridorUnstuckTargets(
                                    mpWorld,Vector(savedDest.x,savedDest.y,savedDest.z),oldFace,
                                    corridorPts,corridorFaces,savedNextEdge,peers,targets,8);
                                for(int ti=0;ti<targetCount && !nudged;++ti)
                                {
                                    const Vector& pt=targets[ti].point;
                                    const Ogre::Vector3 probe(static_cast<float>(pt.x),static_cast<float>(pt.y),static_cast<float>(pt.z));
                                    // Step 1: Gentle inset (0.35m = 3.5u) keeps the nudged character centered inside the stair tread away from railings.
                                    Ogre::Vector3 cand=probe;
                                    unsigned int candKey=~0U;
                                    if(NativeDeckCharacter::closestOriginal(member->proxy,probe,2.0f,0.35f,NULL,cand,candKey)!=0 &&
                                       candKey!=~0U && candKey!=oldFace &&
                                       member->proxy->validateFaceKey(candKey) &&
                                       DeckCharacterPolicy::FaceKeysConnected(member->shared->faceComponents,oldFace,candKey) &&
                                       fabs(cand.y-mp.y)<=36.0f)
                                    {
                                        const float moveSq=(cand-mp).squaredLength();
                                        if(moveSq>=2.25f && moveSq<=3025.0f)
                                        {
                                            insetPos=cand;
                                            insetKey=candKey;
                                            nudged=true;
                                            nudgeMode="corridor";
                                            stepDist=(cand-mp).length();
                                            toY=cand.y;
                                            break;
                                        }
                                    }
                                    // Step 2: Tight non-jumping box query centered in convex polygon / stair tread
                                    Vector tightHit;
                                    const unsigned int tightKey=member->deck.closest(pt,tightHit,Vector(1.5,2.5,1.5));
                                    if(tightKey!=~0U && tightKey!=oldFace &&
                                       member->proxy->validateFaceKey(tightKey) &&
                                       DeckCharacterPolicy::FaceKeysConnected(member->shared->faceComponents,oldFace,tightKey) &&
                                       fabs(tightHit.y-mp.y)<=36.0)
                                    {
                                        const Ogre::Vector3 boxCand(static_cast<float>(tightHit.x),static_cast<float>(tightHit.y),static_cast<float>(tightHit.z));
                                        const float moveSq=(boxCand-mp).squaredLength();
                                        if(moveSq>=2.25f && moveSq<=3025.0f)
                                        {
                                            insetPos=boxCand;
                                            insetKey=tightKey;
                                            nudged=true;
                                            nudgeMode="corridor";
                                            stepDist=(boxCand-mp).length();
                                            toY=boxCand.y;
                                            break;
                                        }
                                    }
                                    // Step 3: Zero-inset fallback requiring strict cross-face transition (never bounce back onto oldFace)
                                    cand=probe;
                                    candKey=~0U;
                                    if(NativeDeckCharacter::closestOriginal(member->proxy,probe,2.5f,0.0f,NULL,cand,candKey)!=0 &&
                                       candKey!=~0U && candKey!=oldFace &&
                                       member->proxy->validateFaceKey(candKey) &&
                                       DeckCharacterPolicy::FaceKeysConnected(member->shared->faceComponents,oldFace,candKey) &&
                                       fabs(cand.y-mp.y)<=36.0f)
                                    {
                                        const float moveSq=(cand-mp).squaredLength();
                                        if(moveSq>=2.25f && moveSq<=3025.0f)
                                        {
                                            insetPos=cand;
                                            insetKey=candKey;
                                            nudged=true;
                                            nudgeMode="corridor";
                                            stepDist=(cand-mp).length();
                                            toY=cand.y;
                                        }
                                    }
                                }
                            }
                            if(!nudged)
                            {
                                static const float kNudgeTiers[2][2]={{5.5f,2.0f},{8.0f,4.0f}};
                                for(int ti=0;ti<2 && !nudged;++ti)
                                {
                                    Ogre::Vector3 cand=mp;
                                    unsigned int candKey=~0U;
                                    if(NativeDeckCharacter::closestOriginal(member->proxy,mp,kNudgeTiers[ti][0],kNudgeTiers[ti][1],NULL,cand,candKey)!=0 &&
                                       candKey!=~0U && member->proxy->validateFaceKey(candKey) &&
                                       DeckCharacterPolicy::FaceKeysConnected(member->shared->faceComponents,oldFace,candKey) &&
                                       fabs(cand.y-mp.y)<=4.0f)
                                    {
                                        const float moveSq=(cand-mp).squaredLength();
                                        if(moveSq>=0.25f && moveSq<=49.0f)
                                        {
                                            insetPos=cand;
                                            insetKey=candKey;
                                            nudged=true;
                                            nudgeMode="inset";
                                            stepDist=(cand-mp).length();
                                            toY=cand.y;
                                        }
                                    }
                                }
                            }
                            if(!nudged)
                                failReason=corridorPts.empty()?"no_corridor":(targetCount==0?"no_crossface":"proj_reject");
                            if(nudged)
                            {
                                m->_setPositionAndTeleport(insetPos,savedFloor);
                                m->teleportCollisionHull(insetPos);
                                m->destination=savedDest;
                                m->pathDestination=savedPathDest;
                                h->setPosition(insetPos,insetKey);
                                h->currentFace=insetKey;
                                h->positionChanged=true;
                                ClearDeckStepCache(h);
                            }
                        }
                    }
                    std::ostringstream sev;
                    sev<<"DECK_CREW_MOVEMENT_STUCK character="<<who.values[3]<<':'<<who.values[4]
                       <<" localPos=("<<localPos.x<<','<<localPos.y<<','<<localPos.z<<")"
                       <<" dest=("<<savedDest.x<<','<<savedDest.y<<','<<savedDest.z<<")"
                       <<" fromFace="<<oldFace<<" toFace="<<h->currentFace
                       <<" fromY="<<fromY<<" toY="<<toY
                       <<" edges="<<oldEdges<<" nextEdge="<<savedNextEdge<<" peers="<<nearby.count
                       <<" nudged="<<(nudged?1:0)<<" mode="<<nudgeMode<<" reason="<<failReason<<" stepDist="<<stepDist;
                    Record(sev.str());
                    if(nudged) NativeDeckCharacter::Request(h,savedDest,2);
                }
            }
            catch(...) {}
        }
    }

    void UpdateDeckWork(float elapsed)
    {
        static boost::weak_ptr<NativeDeckCharacter::Context> source;
        static DeckWork::Cycle cycle;
        static float s_watchdogClock=0.0f;
        static float s_watchdogSimClock=0.0f;
        if(!g_workReviewReady) return;
        if(!DeckCharacterActive() || !Ready() || GangwayOpen() || g_loadRecoveryPending ||
            ou->isLoadingFromASaveGame() || g_sync.busy() || g_follow.active() || g_loadHoldRegistry.count)
        { DeckWorkTrace::publish(DeckWorkTrace::Snapshot());source.reset();cycle.cancel();s_watchdogClock=0.0f;s_watchdogSimClock=0.0f;UpdateCrewWorkWatchdogs(DeckContext(),true,0.0f);return; }
        const DeckContext owner=NativeDeckCharacter::registry.get();
        if(DeckWorkTrace::localReady)
        {
            try { DeckWorkTrace::refresh(owner); }
            catch(...) { DeckWorkTrace::publish(DeckWorkTrace::Snapshot());Record("DECK_WORK_STATIONS unavailable=1"); }
        }
        if(!owner) { source.reset();cycle.cancel();s_watchdogClock=0.0f;s_watchdogSimClock=0.0f;UpdateCrewWorkWatchdogs(DeckContext(),true,0.0f);return; }
        const bool changed=source.lock()!=owner;
        if(changed) { source=owner;s_watchdogClock=0.0f;s_watchdogSimClock=0.0f;UpdateCrewWorkWatchdogs(owner,true,0.0f); }
        const bool underway=FlightMotionActive() || g_altPhase!=ALT_IDLE;
        try { ObserveWorkCycle(owner,changed,underway); }
        catch(...) { Record("DECK_WORK_CYCLE unavailable=1"); }
        const bool ready=owner->liveShiftVerified && !g_independent.busy() && ou->navmesh &&
            !ou->navmesh->isGenerating() && !g_observingPassengers && !g_followRegistry.count;
        if(ready && !ou->isPaused())
        {
            const float wallDt=elapsed>0.25f?0.25f:elapsed;
            if(wallDt>0.0f)
            {
                s_watchdogClock+=wallDt;
                const float simSlice=VehicleSimDt(elapsed);
                s_watchdogSimClock+=(simSlice>0.0f)?simSlice:wallDt;
                if(s_watchdogClock>=0.10f)
                {
                    const float stepDt=s_watchdogSimClock;
                    s_watchdogClock=0.0f;
                    s_watchdogSimClock=0.0f;
                    UpdateCrewWorkWatchdogs(owner,false,stepDt);
                }
            }
        }
        if(!changed && cycle.active && !cycle.phase && cycle.moving==underway)
            return;
        const DeckWork::Step step=cycle.tick(changed,underway,ou->isPaused(),ready,elapsed);
        if(step==DeckWork::WAIT) return;
        Building* host=owner->platform.getBuilding();
        if(!host || host!=g_target.getBuilding() || !OwnVehicle(host) || !host->isPhysical()) return;
        const DeckMembers members=NativeDeckCharacter::registry.all();
        for(size_t i=0;i<members.size();++i)
        {
            try { ReviewCrewWork(members[i],host,cycle.cause,step); }
            catch(...) { Record("DECK_CREW_WORK unavailable=1"); }
        }
    }
