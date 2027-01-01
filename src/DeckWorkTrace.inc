// SPDX-License-Identifier: GPL-3.0-or-later
// Only the fortification predicate can change. Never synthesize a goal or
// force the result of a whole requirements call (including cache hits).
namespace DeckWorkTrace
{
    typedef NativeDeckCharacter::WorkTrace Stats;
    static void (*chooseOriginal)(AITaskSytem*,bool)=NULL;
    static float (*sourceOriginal)(AI::AIResultsCacher*,hand&,GameData*,StorageBuilding*)=NULL;
    static StorageBuilding* (*storeOriginal)(AI*,GameData*,StorageBuilding*)=NULL;
    static bool (*requirementsOriginal)(TaskData*,AI*,const hand&,const Ogre::Vector3&,hand&,bool,StateType&)=NULL;
    static bool (*wallsOriginal)(AI*,const hand&,const Ogre::Vector3&)=NULL;
    static intptr_t image=0;
    static bool localReady=false;
#include "DeckWorkStations.inc"

    struct Scope
    {
        static __declspec(thread) Scope* current;
        Scope* previous;
        AI* worker;
        Stats* stats;
        Attempt* attempt;
        const hand* executing;
        Scope(AI* a,Stats* s,Attempt* pass,const hand* action=NULL)
            :previous(current),worker(a),stats(s),attempt(pass),executing(action) { current=this; }
        ~Scope() { current=previous; }
        static Stats* forAI(AI* a)
        { return current && a && a==current->worker?current->stats:NULL; }
    };
    __declspec(thread) Scope* Scope::current=NULL;

    static DeckContext memberFor(Character* c)
    {
        CharMovement* m=c?c->getMovement():NULL;
        DeckContext member=NativeDeckCharacter::registry.forCharacter(m?m->havokCharacter:NULL);
        if(member && !(TargetKey(member->person)==TargetKey(c->getHandle()))) member.reset();
        return member;
    }
    static void choose(AITaskSytem* tasks,bool locked)
    {
        Character* c=tasks && NativeDeckCharacter::registry.enabled?tasks->character:NULL;
        DeckContext member=memberFor(c);
        AI* ai=member?c->getAI():NULL;
        // Mask an outer ship planner even when the nested call is for an NPC.
        Attempt plan;
        Scope pass(ai,ai?&member->workTrace:NULL,&plan);
        chooseOriginal(tasks,locked);
        if(!ai || tasks->character!=c) return;
        Stats& s=member->workTrace;
        InterlockedIncrement(&s.choices);
        const TaskMatch& result=tasks->getCurrentGoal();
        if(result.taskData)
        {
            InterlockedIncrement(&s.goals);
            InterlockedExchange(&s.lastGoalTarget,result.subject.index);
        }
    }
    static float source(AI::AIResultsCacher* cache,hand& result,GameData* data,StorageBuilding* skip)
    {
        Stats* s=Scope::current && cache?Scope::forAI(cache->ai):NULL;
        const float score=sourceOriginal(cache,result,data,skip);
        if(s)
        {
            InterlockedIncrement(&s->sources);
            if(score>0 && !result.isNull())
            {
                InterlockedIncrement(&s->found);
                if(localReady && result.type==BUILDING) Scope::current->attempt->jobs.pick(TargetKey(result));
            }
        }
        return score;
    }
    static StorageBuilding* store(AI* ai,GameData* data,StorageBuilding* skip)
    {
        StorageBuilding* result=storeOriginal(ai,data,skip);
        Stats* s=Scope::forAI(ai);
        if(s)
        {
            InterlockedIncrement(&s->stores);
            if(result)
            {
                InterlockedIncrement(&s->selected);
                if(localReady && result!=skip && ReadableSpan(result,sizeof(Building)))
                    Scope::current->attempt->jobs.pick(TargetKey(result->getHandle()));
            }
        }
        return result;
    }
    static bool shipWork(AI* ai,const hand& target,Stats* s)
    {
        if(!localReady || target.type!=BUILDING || !target.index || GangwayOpen() || g_loadRecoveryPending) return false;
        const TargetKey key(target);
        const Scope& scope=*Scope::current;
        if(scope.executing && !(key==TargetKey(*scope.executing))) return false;
        Character* c=ai->me;
        const DeckContext member=memberFor(c);
        if(!member || &member->workTrace!=s || !member->liveShiftVerified || !member->shared ||
           c->inSomething!=IN_NOTHING || c->getAI()!=ai || !c->getStats() || c->getStats()->holdPositionMode() || !c->isUsingTurret.isNull()) return false;
        CharMovement* m=c->getMovement();
        HavokCharacter* h=m?m->havokCharacter:NULL;
        if(!h || h!=member->character || h->characterState==HavokCharacter::MANUAL ||
           m->movementMode!=MOVE_NORMAL || m->animationOverride) return false;
        AITaskSytem* tasks=ai->getTaskSystem();
        OrdersReceiver* orders=c->getOrdersReciever();
        if(!tasks || !orders || !ReadableSpan(tasks,sizeof(*tasks)) || !ReadableSpan(orders,sizeof(*orders)) ||
           tasks->character!=c || !tasks->isJobsEnabled() || !orders->isJobsEnabled() ||
           !tasks->orders.list.empty() || !orders->orders.list.empty()) return false;
        Attempt& pass=*scope.attempt;
        const bool aboard=pass.aboard(tasks,orders);
        if(!pass.layout || !pass.layout->current(*member))
        { InterlockedIncrement(&s->wallNoLayout);return false; }
        if(!aboard) { InterlockedIncrement(&s->wallJobs);return false; }
        const Layout& layout=*pass.layout;
        const Layout::Faces::const_iterator site=layout.faces.find(key);
        TargetKey main(tasks->mainGoalTarget);
        if(pass.jobs.mixed && !scope.executing)
        {
            const TaskMatch& goal=tasks->getCurrentGoal();
            if(!goal.taskData || !(TargetKey(goal.subject)==main)) main=TargetKey();
        }
        if(site==layout.faces.end() || !pass.jobs.related(key,scope.executing!=NULL,main))
        {
            InterlockedIncrement(&s->wallUnrelated);
            if(site==layout.faces.end()) InterlockedIncrement(&s->wallOutside);
            else if(pass.jobs.mixed) InterlockedIncrement(&s->wallMixedUnknown);
            InterlockedExchange(&s->lastWallUnrelated,target.index);
            return false;
        }
        const unsigned int feet=h->currentFace;
        const std::vector<int>& parts=member->shared->faceComponents;
        const DeckWorkRoute::Approach* match=site->second.find(DeckCharacterPolicy::FaceKeyComponent(parts,feet));
        if(!match || !DeckWork::workFaces(parts,layout.section,feet,match->face))
        {
            InterlockedIncrement(&s->wallDisconnected);
            if(site->second.points.empty()) InterlockedIncrement(&s->wallNoFace);
            else if(!DeckWork::workFaces(parts,layout.section,feet,feet)) InterlockedIncrement(&s->wallBadFeet);
            else InterlockedIncrement(&s->wallSplit);
            InterlockedExchange(&s->lastWallTarget,target.index);
            InterlockedExchange(&s->lastWallFeet,static_cast<LONG>(feet));
            InterlockedExchange(&s->lastWallFace,static_cast<LONG>(site->second.firstFace()));
            return false;
        }
        if(GangwayOpen() || !layout.current(*member) || snapshot()!=pass.layout) return false;
        if(match->source==DeckWorkRoute::SAME_FLOOR) InterlockedIncrement(&s->wallSameFloor);
        if(pass.jobs.mixed) InterlockedIncrement(&s->wallMixedLocal);
        return true;
    }
    static bool walls(AI* ai,const hand& target,const Ogre::Vector3& location)
    {
        const bool ok=wallsOriginal(ai,target,location);
        Stats* s=Scope::forAI(ai);
        if(s)
        {
            InterlockedIncrement(&s->walls);
            if(!ok)
            {
                InterlockedIncrement(&s->wallDenied);
                try
                {
                    if(shipWork(ai,target,s))
                    {
                        InterlockedIncrement(&s->wallLocal);
                        InterlockedExchange(&s->lastWallLocal,target.index);
                        return true;
                    }
                }
                catch(...) { InterlockedIncrement(&s->wallErrors); }
            }
        }
        return ok;
    }
    static bool requirements(TaskData* task,AI* ai,const hand& target,const Ogre::Vector3& point,
        hand& sub,bool findTarget,StateType& failed)
    {
        const intptr_t site=reinterpret_cast<intptr_t>(_ReturnAddress())-image;
        Stats* planning=Scope::forAI(ai);
        const bool walk=planning && (site==0x50EFDB || site==0x50F1B3 || site==0x50E1C8) &&
            task && task->key==MOVE_ON_FREE_WILL && target.type==BUILDING && target.index;
        const bool executing=!Scope::current && !findTarget && ai && NativeDeckCharacter::registry.enabled &&
            (site==0x50D050 || site==0x50D0B3 || site==0x5C6504) && task && target.type==BUILDING &&
            (task->key==MOVE_ON_FREE_WILL || task->key==OPERATE_MACHINERY || task->key==OPERATE_STORAGE ||
             task->key==DELIVER_RESOURCES || task->key==COLLECT_OUTPUT_RESOURCE || task->key==FILL_MACHINE);
        if(!walk && !executing) return requirementsOriginal(task,ai,target,point,sub,findTarget,failed);
        DeckContext held;
        if(executing) held=memberFor(ai->me);
        Stats* s=walk?planning:(held?&held->workTrace:NULL);
        const unsigned int index=target.index;
        Attempt action;
        Scope check(ai,s,walk?Scope::current->attempt:&action,executing?&target:NULL);
        const bool ok=requirementsOriginal(task,ai,target,point,sub,findTarget,failed);
        if(walk)
        {
            InterlockedIncrement(&s->walks);
            if(!ok)
            {
                InterlockedIncrement(&s->walkDenied);
                InterlockedExchange(&s->lastWalkTarget,index);
            }
        }
        else if(s)
        {
            InterlockedIncrement(&s->execution);
            if(!ok) InterlockedIncrement(&s->executionDenied);
        }
        return ok;
    }
    static void install(intptr_t base)
    {
        image=base;
        // Validate the original bodies and call sites before any detours.
        const bool verified=MatchesCode(base+0x510460,0x70,0x4D64F73BU) &&
            MatchesCode(base+0x59C570,0x9B0,0x6E9164C0U) && MatchesCode(base+0x59A240,0x370,0xF52D344FU) &&
            MatchesCode(base+0x60EEB0,0x3D0,0xFA55448EU) && MatchesCode(base+0x5A1E10,0x28,0x1AB3E121U) &&
            MatchesCode(base+0x50CEE0,0x1F4,0x4FCA3A5BU) && MatchesCode(base+0x5C6430,0xE4,0xE7FB7E56U) &&
            MatchesCode(base+0x50EFD6,5,0x491FBDE0U) && MatchesCode(base+0x50F1AE,5,0x0B611F1EU) &&
            MatchesCode(base+0x50E1C3,5,0x69594674U);
        const bool plan=verified && KenshiLib::SUCCESS==KenshiLib::AddHook(base+0x510460,choose,&chooseOriginal);
        const bool src=plan && KenshiLib::SUCCESS==KenshiLib::AddHook(base+0x59C570,source,&sourceOriginal);
        const bool dst=plan && KenshiLib::SUCCESS==KenshiLib::AddHook(base+0x59A240,store,&storeOriginal);
        const bool req=plan && KenshiLib::SUCCESS==KenshiLib::AddHook(base+0x60EEB0,requirements,&requirementsOriginal);
        const bool wall=req && KenshiLib::SUCCESS==KenshiLib::AddHook(base+0x5A1E10,walls,&wallsOriginal);
        localReady=wall && src && dst;
        std::ostringstream ev;
        ev<<"DECK_WORK_TRACE verified="<<verified<<" choose="<<plan<<" source="<<src<<" store="<<dst
          <<" requirements="<<req<<" walls="<<wall<<" shipWork="<<localReady;
        Record(ev.str());
    }
}
