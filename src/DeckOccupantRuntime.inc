// SPDX-License-Identifier: GPL-3.0-or-later
// Handle occupants outside the private passenger registry. Only the native
// current action owns this pose. Never enroll a captive or change its orders.
    bool g_occupantPoseReady=false;
    struct OccupiedDeckSite
    {
        Building* site;
        hand siteHandle;
        BuildingFunction kind;
        TargetKey occupant;
        DeckChildMotion::TaskPoseState before;
        unsigned char published[28];
        bool written;
        OccupiedDeckSite(Building* b):site(b),siteHandle(b->getHandle()),kind(b->specialFunction),written(false)
        { std::memset(published,0,sizeof(published)); }
    };
    std::vector<OccupiedDeckSite> g_occupiedDeckSites;

    void CollectOccupiedSite(Building* b)
    {
        if(!g_occupantPoseReady) return;
        const BuildingFunction kind=b->specialFunction;
        if(kind!=BF_BED && kind!=BF_SKELETON_BED && kind!=BF_CAGE) return;
        UseableStuff* use=b->getUseableStuff();
        if(use && use==b && use->currentOperators.size()==1)
            g_occupiedDeckSites.push_back(OccupiedDeckSite(b));
    }

    Tasker* OccupiedSiteAction(Building* b,intptr_t base,TargetKey* identity=NULL)
    {
        if(!g_occupantPoseReady || !base || !b || b->isDestroyed() || !b->isPhysical()) return NULL;
        const Building::ConstructionState* state=b->getBuildState();
        if(state && (!state->isComplete || state->isDismantled)) return NULL;
        const BuildingFunction kind=b->specialFunction;
        const bool cage=kind==BF_CAGE;
        if(!cage && kind!=BF_BED && kind!=BF_SKELETON_BED) return NULL;
        UseableStuff* use=b->getUseableStuff();
        if(!use || use!=b || use->currentOperators.size()!=1) return NULL;
        const hand occupant=use->getOccupant();
        Character* person=occupant.getCharacter();
        if(!person || !DeckCaptureSpan(person,0x320) || !(TargetKey(person->getHandle())==TargetKey(occupant)) ||
            person->inSomething!=(cage?IN_PRISON:IN_BED) || person->isDead() || person->isBeingCarried()) return NULL;
        const TargetKey site(b->getHandle());
        if(!(TargetKey(person->inWhat)==site)) return NULL;
        AI* ai=person->getAI();
        Tasker* task=ai && ai->body?ai->body->getCurrentActionOrMessage():NULL;
        if(!task || !DeckCaptureSpan(task,DeckChildMotion::TASK_BED_POSE_MIN_SPAN) ||
            NativeDeckProbe::At<intptr_t>(task,0)!=base+(cage?0x16BFA78:0x16BF998) ||
            !(TargetKey(task->subject)==site) || task->subject.getBuilding()!=b) return NULL;
        if(identity) *identity=TargetKey(occupant);
        return task;
    }

    template<class Batch>
    void ShiftUnlistedOccupants(intptr_t base,const DeckRigid::Transform& motion,bool turning,
        const DeckLocalMotion::Frame& frame,Batch& points,bool stable,const std::vector<Tasker*>& sortedCrew)
    {
        for(size_t i=0;i<g_occupiedDeckSites.size();++i)
        {
            OccupiedDeckSite& entry=g_occupiedDeckSites[i];
            if(entry.written || entry.siteHandle.getBuilding()!=entry.site ||
                !(TargetKey(entry.siteHandle)==TargetKey(entry.site->getHandle())) ||
                entry.kind!=entry.site->specialFunction) continue;
            Tasker* task=OccupiedSiteAction(entry.site,base,&entry.occupant);
            if(!task || std::binary_search(sortedCrew.begin(),sortedCrew.end(),task,std::less<Tasker*>()) ||
                !DeckChildMotion::CaptureTaskBedPose(task,entry.before)) continue;
            const Vector before=DeckLocalMotion::load(entry.before.position);
            const Vector offset=before-PositionOf(entry.site);
            // Ignore a stale pose from another floor or a prior site.
            if(!(offset.dot(offset)<=40.0*40.0)) continue;
            Vector after=motion.point(before);
            if(stable) after=points.add(frame,TargetKey(task->subject),
                reinterpret_cast<size_t>(task)+DeckChildMotion::TASK_BED_POS_OFFSET,
                DeckLocalMotion::OCCUPIED_POSE,before,after);
            DeckChildMotion::ApplyTaskBedPose(entry.before,motion,turning,&after);
            // Only undo the bytes we wrote. Original pose and quaternion are contiguous.
            static_assert(DeckChildMotion::TASK_BED_ROT_OFFSET==DeckChildMotion::TASK_BED_POS_OFFSET+12,
                "task pose span");
            std::memcpy(entry.published,reinterpret_cast<const char*>(task)+DeckChildMotion::TASK_BED_POS_OFFSET,
                sizeof(entry.published));
            entry.written=true;
        }
    }

    void RestoreUnlistedOccupants(intptr_t base)
    {
        for(size_t i=g_occupiedDeckSites.size();i>0;--i)
        {
            OccupiedDeckSite& entry=g_occupiedDeckSites[i-1];
            if(!entry.written) continue;
            TargetKey current;
            if(entry.siteHandle.getBuilding()==entry.site &&
                TargetKey(entry.siteHandle)==TargetKey(entry.site->getHandle()) && entry.kind==entry.site->specialFunction &&
                OccupiedSiteAction(entry.site,base,&current)==entry.before.task && current==entry.occupant &&
                std::memcmp(entry.published,static_cast<const char*>(entry.before.task)+DeckChildMotion::TASK_BED_POS_OFFSET,
                    sizeof(entry.published))==0)
                DeckChildMotion::RestoreTaskBedPose(entry.before);
            entry.written=false;
        }
    }
