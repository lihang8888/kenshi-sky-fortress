// SPDX-License-Identifier: GPL-3.0-or-later
// Main thread, after a verified deck attachment. Let the normal planner
// choose a site, fetch materials and respect permanent job priorities.
    bool PermanentBuilder(const lektor<Tasker*>& jobs)
    {
        if(!jobs.count || jobs.count>128 || jobs.count>jobs.maxSize || !jobs.stuff ||
           !ReadableSpan(jobs.stuff,jobs.count*sizeof(Tasker*))) return false;
        for(unsigned int i=0;i<jobs.count;++i)
        {
            Tasker* job=jobs.stuff[i];
            if(job && ReadableSpan(job,sizeof(*job)) && job->taskData &&
               ReadableSpan(job->taskData,sizeof(TaskData)) && job->taskData->key==JOB_BUILDER) return true;
        }
        return false;
    }

    bool BuilderAtChair(Building* host,Tasker* action,const TaskMatch& goal)
    {
        if(!action || !ReadableSpan(action,sizeof(*action)) || action->subject.type!=BUILDING ||
           !action->subject.index || !action->taskData || !ReadableSpan(action->taskData,sizeof(TaskData))) return false;
        Building* chair=action->subject.getBuilding();
        if(!chair || chair->isDestroyed() || !chair->isPhysical() || chair->getSpecialFunction()!=BF_CHAIR ||
           !IsDeckHostOrChild(host,action->subject)) return false;
        const TaskType type=action->taskData->key;
        if(type!=SIT_AROUND && type!=IDLE && type!=REST && type!=OPERATE_MACHINERY) return false;
        if(goal.taskData && (!ReadableSpan(goal.taskData,sizeof(TaskData)) ||
           (goal.taskData->key!=SIT_AROUND && goal.taskData->key!=IDLE &&
            !(goal.taskData->key==REST && TargetKey(goal.subject)==TargetKey(action->subject))))) return false;
        return true;
    }

    struct ConstructionReview
    {
        typedef std::map<TargetKey,DeckWork::ConstructionWatch> Watches;
        Watches sites;
        std::map<TargetKey,DWORD> lastRequest;
        DWORD stamp;
        ConstructionReview():stamp(0) {}
        void reset() { sites.clear();lastRequest.clear();stamp=0; }
        void scan(Building* host,const DeckMembers& crew)
        {
            const DWORD now=GetTickCount();
            if(stamp && DWORD(now-stamp)<1000UL) return;
            stamp=now;
            const std::map<std::string,std::vector<hand> >::const_iterator it=g_deckChildHandles.find(VehicleUID(host));
            if(it==g_deckChildHandles.end()) { sites.clear();return; }

            std::set<TargetKey> claimed;
            for(size_t i=0;i<crew.size();++i)
            {
                if(!crew[i] || crew[i]->platform.getBuilding()!=host) continue;
                Character* c=crew[i]->person.getCharacter();
                AI* ai=FollowEligible(c)?c->getAI():NULL;
                AITaskSytem* t=ai?ai->getTaskSystem():NULL;
                if(!t || !ReadableSpan(t,sizeof(*t)) || t->character!=c || !ai->body || ai->body!=t->body) continue;
                Tasker* action=ai->body->getCurrentActionOrMessage();
                if(action && ReadableSpan(action,sizeof(*action))) claimed.insert(TargetKey(action->subject));
                const TaskMatch& goal=t->getCurrentGoal();
                if(goal.taskData) claimed.insert(TargetKey(goal.subject));
            }
            Watches next;
            std::vector<TargetKey> due;
            for(size_t i=0;i<it->second.size();++i)
            {
                const hand& h=it->second[i];
                Building* b=h.getBuilding();
                if(!b || b->isDestroyed() || !(TargetKey(b->getHandle())==TargetKey(h))) continue;
                const Building::ConstructionState* cs=b->getBuildState();
                if(!cs || !ReadableSpan(cs,sizeof(*cs)) || cs->isComplete || cs->isDismantled ||
                    cs->isPaused || SafeBuildingFaction(b)!=SafeBuildingFaction(host)) continue;
                const TargetKey key(h);
                if(next.count(key)) continue;
                DeckWork::ConstructionWatch& watch=next[key];
                Watches::const_iterator old=sites.find(key);
                if(old!=sites.end()) watch=old->second;
                const bool busy=cs->buildersThisFrame!=0 || claimed.count(key)!=0;
                const bool ready=watch.tick(busy);
                if(ready) due.push_back(key);
                if(old==sites.end() || (busy && old->second.quiet) || (ready && watch.quiet==2) || watch.quiet==8 || watch.quiet==30)
                {
                    std::ostringstream ev;
                    ev<<"DECK_BUILD_SITE building="<<h.index<<':'<<h.serial<<" template="<<TemplateID(b)
                      <<" claimed="<<busy<<" builders="<<cs->buildersThisFrame<<" quiet="<<watch.quiet
                      <<" progress="<<cs->constructionProgress<<" materialsRequired="<<cs->totalMats;
                    if(cs->mats.count<=64 && cs->mats.count<=cs->mats.maxSize && cs->mats.count &&
                       ReadableSpan(cs->mats.stuff,cs->mats.count*sizeof(void*)))
                        for(unsigned int j=0;j<cs->mats.count;++j)
                        {
                            const Building::ConstructionState::BuildMaterial* mat=cs->mats.stuff[j];
                            if(mat && ReadableSpan(mat,sizeof(*mat))) ev<<" mat"<<j<<'='<<mat->amountOfMaterials<<'/'<<mat->buildMatsTotal;
                        }
                    Record(ev.str());
                }
            }
            sites.swap(next);
            if(due.empty()) return;
            size_t sent=0;
            for(size_t i=0;i<crew.size() && sent<due.size();++i)
            {
                Character* c=NULL;CharMovement* m=NULL;AI* ai=NULL;AITaskSytem* t=NULL;
                OrdersReceiver* receiver=NULL;HavokCharacter* h=NULL;
                DeckWork::Crew state;
                if(!ReadCrewWorkState(crew[i],host,c,m,ai,t,receiver,h,state) ||
                   !(PermanentBuilder(t->permajobs) || PermanentBuilder(receiver->permajobs))) continue;
                Tasker* action=ai->body->getCurrentActionOrMessage();
                const TaskMatch& goal=t->getCurrentGoal();
                const bool seated=BuilderAtChair(host,action,goal);
                const TargetKey person(crew[i]->person);
                const std::map<TargetKey,DWORD>::const_iterator prev=lastRequest.find(person);
                const bool cooling=prev!=lastRequest.end() && DWORD(now-prev->second)<8000UL;
                const bool combat=c->isInCombatMode(true,true);
                const bool eligible=!cooling && DeckWork::reviewBuilder(state,true,combat,seated);
                const TargetKey& site=due[sent];
                const unsigned int quiet=sites[site].quiet;
                if(eligible || quiet==2 || quiet==8 || quiet==30)
                {
                    std::ostringstream ev;
                    ev<<"DECK_BUILD_REVIEW character="<<crew[i]->person.index<<':'<<crew[i]->person.serial
                      <<" trigger="<<site.values[3]<<':'<<site.values[4]<<" seated="<<seated<<" request="<<eligible
                      <<" goal="<<(goal.taskData && ReadableSpan(goal.taskData,sizeof(TaskData))?int(goal.taskData->key):-1)
                      <<" action="<<(action && ReadableSpan(action,sizeof(*action)) && action->taskData &&
                          ReadableSpan(action->taskData,sizeof(TaskData))?int(action->taskData->key):-1)
                      <<" cooling="<<cooling<<" combat="<<combat<<" enabled="<<state.enabled
                      <<" moving="<<state.moving<<" ordered="<<state.ordered<<" protected="<<state.protectedState;
                    Record(ev.str());
                }
                if(!eligible) continue;
                lastRequest[person]=now;
                sites[site].sent();++sent;
                t->_NV_setNeedGOAP();
                t->callForUpdate(false);
            }
        }
    };
