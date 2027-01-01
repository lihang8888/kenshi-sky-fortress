// SPDX-License-Identifier: GPL-3.0-or-later
// Crew tasks can also be queued. Do not assume they are the current action.
    struct CrewBedPose
    {
        Tasker* task;
        TargetKey site;
        intptr_t type;
        DeckChildMotion::TaskPoseState before;
        unsigned char published[28];
        bool written;
        CrewBedPose(Tasker* t,const DeckChildMotion::TaskPoseState& pose)
            :task(t),site(t->subject),type(NativeDeckProbe::At<intptr_t>(t,0)),before(pose),written(false)
        {
            static_assert(DeckChildMotion::TASK_BED_ROT_OFFSET==DeckChildMotion::TASK_BED_POS_OFFSET+12,"pose layout");
            std::memset(published,0,sizeof(published));
        }
        const char* bytes() const
        { return reinterpret_cast<const char*>(task)+DeckChildMotion::TASK_BED_POS_OFFSET; }
        bool matches() const
        {
            return DeckCaptureSpan(task,DeckChildMotion::TASK_BED_POSE_MIN_SPAN) &&
                NativeDeckProbe::At<intptr_t>(task,0)==type && TargetKey(task->subject)==site;
        }
        bool unchanged() const
        {
            return !written && matches() && !std::memcmp(bytes(),before.position,12) &&
                !std::memcmp(bytes()+12,before.orientation,16);
        }
        void publish(const DeckRigid::Transform& motion,bool turning,const Vector* projected)
        {
            DeckChildMotion::ApplyTaskBedPose(before,motion,turning,projected);
            std::memcpy(published,bytes(),sizeof(published));
            written=true;
        }
        void restore()
        {
            if(written && matches() && !std::memcmp(bytes(),published,sizeof(published)))
                DeckChildMotion::RestoreTaskBedPose(before);
            written=false;
        }
    };
    struct CrewBedOrder
    {
        bool operator()(CrewBedPose* a,CrewBedPose* b) const { return std::less<Tasker*>()(a->task,b->task); }
        bool operator()(CrewBedPose* a,Tasker* b) const { return std::less<Tasker*>()(a->task,b); }
        bool operator()(Tasker* a,CrewBedPose* b) const { return std::less<Tasker*>()(a,b->task); }
    };
    CrewBedPose* FindCrewBed(const std::vector<CrewBedPose*>& list,Tasker* t)
    {
        if(list.empty()) return NULL;
        const std::vector<CrewBedPose*>::const_iterator it=std::lower_bound(list.begin(),list.end(),t,CrewBedOrder());
        return it!=list.end() && (*it)->task==t?*it:NULL;
    }
