// SPDX-License-Identifier: GPL-3.0-or-later
// NodeList+0 is the building -> LocationNode vector map. NodeList+0x90
// contains UsageNodes, which are handled separately. Never call native
// operator[] here: probing a building without mounts must not insert a key.
    struct MountList
    {
        void* head;
        size_t count;
        // Cache just the last owner within this traversal. Never dereference
        // an old bucket or slot across capture, apply, rollback or rendering.
        TargetKey owner;
        void** begin;
        size_t slots;
        struct Bucket
        {
            TargetKey owner;
            void** begin;
            size_t slots;
            Bucket():begin(NULL),slots(0) {}
        };
        enum { BUCKET_CACHE_CAP=64 };
        Bucket cachedBuckets[BUCKET_CACHE_CAP];
        size_t cachedBucketCount;
        bool found;
        MountList():head(NULL),count(0),begin(NULL),slots(0),cachedBucketCount(0),found(false) {}
        bool read()
        {
            found=false;head=NULL;count=0;cachedBucketCount=0;
            if(!g_locationNodeReady || !ou) return false;
            void* list=NativeDeckProbe::At<void*>(ou,0x4B8);
            if(!list || !DeckCaptureSpan(list,0x28)) return false;
            head=NativeDeckProbe::At<void*>(list,8);
            count=NativeDeckProbe::At<size_t>(list,0x10);
            if(!head || count>200000 || !DeckCaptureSpan(head,0x60) ||
                NativeDeckProbe::At<unsigned char>(head,0x59)!=1) { head=NULL;return false; }
            return true;
        }
        bool select(const TargetKey& key)
        {
            if(found && owner==key) return true;
            for(size_t bi=0;bi<cachedBucketCount;++bi)
            {
                if(cachedBuckets[bi].owner==key)
                {
                    owner=key;begin=cachedBuckets[bi].begin;slots=cachedBuckets[bi].slots;found=true;
                    return true;
                }
            }
            found=false;begin=NULL;slots=0;
            if(!head || !count || key.values[0]!=0) return false;
            void* p=NativeDeckProbe::At<void*>(head,8);
            for(size_t depth=0;p!=head && depth<count && depth<48;++depth)
            {
                if(!p || !DeckCaptureSpan(p,0x60) || NativeDeckProbe::At<unsigned char>(p,0x59)) return false;
                const TargetKey here(NativeDeckProbe::At<hand>(p,0x18));
                // Native ordering uses the four unsigned identity fields,
                // excluding type. Require full equality before reading slots.
                int order=0;
                for(size_t j=1;j<5;++j)
                    if(here.values[j]!=key.values[j])
                    { order=here.values[j]<key.values[j]?-1:1;break; }
                if(order) { p=NativeDeckProbe::At<void*>(p,order<0?0x10:0);continue; }
                if(!(here==key)) return false;
                void** first=NativeDeckProbe::At<void**>(p,0x38);
                const size_t a=reinterpret_cast<size_t>(first);
                const size_t b=NativeDeckProbe::At<size_t>(p,0x40);
                const size_t end=NativeDeckProbe::At<size_t>(p,0x48);
                if(!a || b<=a || b>end || (a|b|end)%sizeof(void*) ||
                    (b-a)/sizeof(void*)>200000 || !DeckCaptureSpan(first,b-a)) return false;
                owner=key;begin=first;slots=(b-a)/sizeof(void*);found=true;
                if(cachedBucketCount<BUCKET_CACHE_CAP)
                {
                    cachedBuckets[cachedBucketCount].owner=owner;
                    cachedBuckets[cachedBucketCount].begin=begin;
                    cachedBuckets[cachedBucketCount].slots=slots;
                    ++cachedBucketCount;
                }
                return true;
            }
            return false;
        }
    };
    struct MountEntry
    {
        TargetKey owner;
        void* node;
        size_t slot,child,bucketSize;
        DeckMountFrame::Anchor basis;
        bool parentPresent(const std::vector<Building*>& children) const
        {
            return !child || (child<=children.size() && children[child-1] &&
                TargetKey(children[child-1]->getHandle())==owner);
        }
        bool live(MountList& list,intptr_t base) const
        {
            return list.select(owner) && slot<list.slots && list.begin[slot]==node && DeckCaptureSpan(node,0x148) &&
                NativeDeckProbe::At<intptr_t>(node,0)==base+0x16C43F8 &&
                TargetKey(NativeDeckProbe::At<hand>(node,0xD0))==owner;
        }
    };
    // A duplicate or blank slot may be replaced without changing vector size.
    // Compare its pointer only. It is never a target for a pose write.
    struct MountGap
    {
        TargetKey owner;
        size_t slot;
        void* value;
    };
    std::vector<MountGap> g_mountGaps;
    bool MountGapsUnchanged(MountList& list)
    {
        for(size_t i=0;i<g_mountGaps.size();++i)
        {
            const MountGap& gap=g_mountGaps[i];
            if(!list.select(gap.owner) || gap.slot>=list.slots || list.begin[gap.slot]!=gap.value) return false;
        }
        return true;
    }
    struct MountStep : DeckChildMotion::LocationNodeState
    {
        size_t index;
        DeckMountFrame::Anchor staged;
        bool applied;
        MountStep():index(0),applied(false) {}
    };
    std::vector<MountEntry> g_cachedDeckLocationNodes;
    std::vector<MountStep> g_deckWorldLocationNodes;
    MountList g_mountList;
    TargetKey g_mountHost;
    LONG g_mountChildren=-1,g_mountEpoch=-1;
    bool g_mountDirty=true;
    bool g_mountAnyMarkerObserved=false;
    size_t g_mountTypedCount=0,g_mountBuckets=0,g_mountSlots=0;
    DWORD g_mountScanTime=0;

    bool EnsureMountCache(Building* host,const std::vector<Building*>& children,intptr_t base,
        LONG childEpoch,LONG nodeEpoch,MountList& list)
    {
        if(!host || !list.read()) { g_mountDirty=true; return false; }
        const TargetKey hostKey(host->getHandle());
        if(!g_mountDirty && g_mountHost==hostKey && childEpoch==g_mountChildren && nodeEpoch==g_mountEpoch &&
           list.head==g_mountList.head && list.count==g_mountList.count && MountGapsUnchanged(list)) return true;
        g_mountDirty=true;
        // A preview rescan can discover new slots alongside old ones. Preserve
        // unchanged owner/slot anchors, but never carry a pointer across epochs.
        std::map<void*,MountEntry> previous;
        if(g_mountHost==hostKey && childEpoch==g_mountChildren && nodeEpoch==g_mountEpoch &&
           list.head==g_mountList.head)
            for(size_t i=0;i<g_cachedDeckLocationNodes.size();++i)
            {
                const MountEntry& e=g_cachedDeckLocationNodes[i];
                if(e.basis.valid) previous.insert(std::make_pair(e.node,e));
            }
        g_cachedDeckLocationNodes.clear();g_mountGaps.clear();
        std::map<TargetKey,size_t> family;
        family[hostKey]=0;
        for(size_t i=0;i<children.size();++i)
            if(children[i] && !children[i]->isDestroyed()) family[TargetKey(children[i]->getHandle())]=i+1;
        std::set<void*> seen;
        g_mountAnyMarkerObserved=false;
        g_mountTypedCount=0;g_mountBuckets=0;g_mountSlots=0;
        for(std::map<TargetKey,size_t>::const_iterator parent=family.begin();parent!=family.end();++parent)
        {
            if(!list.select(parent->first)) continue;
            ++g_mountBuckets;g_mountSlots+=list.slots;
            for(size_t i=0;i<list.slots;++i)
            {
                void* node=list.begin[i];
                const bool typed=node && DeckCaptureSpan(node,0x148) && NativeDeckProbe::At<intptr_t>(node,0)==base+0x16C43F8;
                if(typed) ++g_mountTypedCount;
                if(!typed || !(TargetKey(NativeDeckProbe::At<hand>(node,0xD0))==parent->first) || !seen.insert(node).second)
                {
                    MountGap gap;gap.owner=parent->first;gap.slot=i;gap.value=node;
                    g_mountGaps.push_back(gap);continue;
                }
                MountEntry e;e.node=node;e.owner=parent->first;e.slot=i;e.child=parent->second;e.bucketSize=list.slots;
                if(NativeDeckProbe::At<void*>(node,0x140)) g_mountAnyMarkerObserved=true;
                const std::map<void*,MountEntry>::const_iterator old=previous.find(node);
                if(old!=previous.end() && old->second.owner==e.owner && old->second.slot==e.slot)
                    e.basis=old->second.basis;
                g_cachedDeckLocationNodes.push_back(e);
            }
        }
        g_mountList.head=list.head;g_mountList.count=list.count;g_mountHost=hostKey;g_mountChildren=childEpoch;g_mountEpoch=nodeEpoch;
        g_mountDirty=false;g_mountScanTime=GetTickCount();
        return true;
    }

    void CaptureDeckMounts(Building* host,const std::vector<Building*>& children,intptr_t base,LONG childEpoch,LONG nodeEpoch)
    {
        // An in-place replacement can leave the list size unchanged. Rebuild
        // once before the move rather than carry a stale or foreign node.
        for(int pass=0;pass<2;++pass)
        {
            g_deckWorldLocationNodes.clear();
            MountList list;
            if(!EnsureMountCache(host,children,base,childEpoch,nodeEpoch,list)) return;
            for(size_t i=0;i<g_cachedDeckLocationNodes.size();++i)
            {
                const MountEntry& e=g_cachedDeckLocationNodes[i];
                if(!e.live(list,base) || list.slots!=e.bucketSize || !e.parentPresent(children))
                { g_mountDirty=true;continue; }
                MountStep step;step.index=i;
                if(DeckChildMotion::CaptureLocationNode(e.node,step)) g_deckWorldLocationNodes.push_back(step);
            }
            if(!g_mountDirty) return;
        }
    }

    void PublishDeckMounts()
    {
        for(size_t i=0;i<g_deckWorldLocationNodes.size();++i)
        {
            const MountStep& s=g_deckWorldLocationNodes[i];
            if(s.applied) g_cachedDeckLocationNodes[s.index].basis=s.staged;
        }
    }

    // Native build markers are individually attached under a scene root.
    // Never reposition a building, a shared parent or a scene root itself.
    bool SyncMountMarker(void* node,Ogre::SceneManager* scene,const Vector& origin,bool& changed,double& gap,double& residual)
    {
        Ogre::MovableObject* marker=NativeDeckProbe::At<Ogre::MovableObject*>(node,0x140);
        if(!marker || !ReadableSpan(marker,0x80)) return false;
        Ogre::SceneNode* sn=marker->getParentSceneNode();
        if(!sn || !ReadableSpan(sn,sizeof(Ogre::SceneNode)) || sn->getCreator()!=scene) return false;
        Ogre::SceneNode* parent=sn->getParentSceneNode();
        if(!parent || (parent!=scene->getRootSceneNode(Ogre::SCENE_DYNAMIC) &&
            parent!=scene->getRootSceneNode(Ogre::SCENE_STATIC)) ||
            sn->numAttachedObjects()!=1 || sn->getAttachedObject(0)!=marker) return false;
        DeckChildMotion::LocationNodeState pose;
        Vector v;
        if(!DeckChildMotion::CaptureLocationNode(node,pose) ||
            !DeckMountFrame::rendererPoint(DeckLocalMotion::load(pose.position),origin,v)) return false;
        const Ogre::Vector3 target=parent->convertWorldToLocalPosition(Ogre::Vector3(float(v.x),float(v.y),float(v.z)));
        const Ogre::Quaternion q=NativeDeckProbe::At<Ogre::Quaternion>(node,0xB0);
        const Ogre::Quaternion local=sn->getInheritOrientation()?parent->convertWorldToLocalOrientation(q):q;
        if(!Vector(target.x,target.y,target.z).finite() || !_finite(local.Norm()) || fabs(local.Norm()-1)>0.02) return false;
        const Ogre::Vector3 diff=target-sn->getPosition();
        const Ogre::Quaternion old=sn->getOrientation();
        gap=diff.length();
        if(!_finite(gap)) return false;
        const bool rotate=fabs(local.Dot(old))<0.999999f;
        changed=gap>0.0001 || rotate;
        if(gap>0.0001) sn->setPosition(target);
        if(rotate) sn->setOrientation(local);
        if(changed) scene->notifyStaticDirty(sn);
        residual=changed?(target-sn->getPosition()).length():gap;
        return true;
    }

    void SyncImmediateMount(void* node,Ogre::SceneManager* scene,const Vector& origin)
    {
        if(!scene || !NativeDeckProbe::At<void*>(node,0x140)) return;
        try
        {
            double gap=0,residual=0;bool changed=false;
            SyncMountMarker(node,scene,origin,changed,gap,residual);
        }
        catch(...) { g_mountDirty=true; }
    }

    void SyncDeckMountVisuals(Building* host,const std::vector<Building*>& children,bool preview)
    {
        if(!g_locationNodeReady || !host || !host->rootNode || !host->rootNode->getCreator()) return;
        const LONG curChildEpoch=InterlockedCompareExchange(&g_deckChildPhysicalEpoch,0,0);
        const LONG curNodeEpoch=InterlockedCompareExchange(&g_usageNodeCacheEpoch,0,0);
        if(!preview && !g_mountDirty && !g_mountAnyMarkerObserved &&
           (!ou || !ou->player || (!ou->player->isBuildMode() && !InBuildPreviewMode())) &&
           TargetKey(host->getHandle())==g_mountHost && curChildEpoch==g_mountChildren && curNodeEpoch==g_mountEpoch)
            return;
        try
        {
            const intptr_t base=reinterpret_cast<intptr_t>(GetModuleHandleW(NULL));
            MountList list;
            if(!EnsureMountCache(host,children,base,curChildEpoch,curNodeEpoch,list)) return;
            Ogre::SceneManager* scene=host->rootNode->getCreator();
            const Ogre::Vector3 o=scene->getRelativeOrigin();
            const Vector origin(o.x,o.y,o.z);
            size_t markers=0,updated=0,skipped=0;
            double maxGap=0,maxResidual=0;
            for(size_t i=0;i<g_cachedDeckLocationNodes.size();++i)
            {
                const MountEntry& e=g_cachedDeckLocationNodes[i];
                if(!e.live(list,base) || !e.parentPresent(children)) { g_mountDirty=true;++skipped;continue; }
                if(list.slots!=e.bucketSize) g_mountDirty=true;
                if(!NativeDeckProbe::At<void*>(e.node,0x140)) continue;
                g_mountAnyMarkerObserved=true;
                ++markers;
                double gap=0,residual=0;bool changed=false;
                if(!SyncMountMarker(e.node,scene,origin,changed,gap,residual)) { ++skipped;continue; }
                if(changed) ++updated;
                maxGap=(std::max)(maxGap,gap);
                maxResidual=(std::max)(maxResidual,residual);
            }
            static DWORD last[2]={0,0};
            const DWORD now=GetTickCount();DWORD& stamp=last[preview?1:0];
            if(!stamp || static_cast<DWORD>(now-stamp)>=2000)
            {
                stamp=now;
                std::ostringstream ev;ev<<"DECK_MOUNT_VISUAL preview="<<preview<<" nodes="<<g_cachedDeckLocationNodes.size()
                    <<" markers="<<markers<<" updated="<<updated<<" skipped="<<skipped<<" maxGapBefore="<<maxGap
                    <<" maxLocalGapAfter="<<maxResidual<<" ownerKeys="<<list.count<<" buckets="<<g_mountBuckets<<" slots="<<g_mountSlots<<" typed="<<g_mountTypedCount
                    <<" children="<<children.size()<<" origin="<<o;
                Record(ev.str());
            }
        }
        catch(...) { g_mountDirty=true; }
    }

    void UpdateBuildMountVisuals()
    {
        static bool active=false;
        static DWORD last=0;
        if(FlightMotionActive() || !g_locationNodeReady || !ou->player ||
            (!ou->player->isBuildMode() && !InBuildPreviewMode())) { active=false;return; }
        const DWORD now=GetTickCount();
        if(active && static_cast<DWORD>(now-last)<200) return;
        Building* b=g_target.getBuilding();
        if(!OwnVehicle(b) || !b->isPhysical()) { active=false;return; }
        // A delayed mount can populate an empty owner alongside existing mounts.
        if(!active || static_cast<DWORD>(now-g_mountScanTime)>=2000)
            g_mountDirty=true;
        active=true;last=now;
        std::vector<Building*> children;
        GetCachedDeckChildBuildings(b,reinterpret_cast<intptr_t>(GetModuleHandleW(NULL)),children,false);
        PreviewMountScope previewScope;
        SyncDeckMountVisuals(b,children,true);
    }
