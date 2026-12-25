// SPDX-License-Identifier: GPL-3.0-or-later
// Main thread only. A queued purge is not a completed one. Keep exterior
// witnesses in world space so that a later ship turn cannot move them.
    struct DeckOrigin
    {
        typedef std::vector<NavigationRebuild::Cell> Cells;
        TargetKey host;
        NavMesh* nav;
        Ogre::Aabb box;
        Ogre::Vector3 pos;
        Cells cells;
        std::vector<ZoneMap*> zones;
        std::vector<Ogre::Vector3> points;
        bool pending,confirmed,reserved;
        DeckOrigin():nav(NULL),pending(false),confirmed(false),reserved(false) {}
        void reset()
        {
            if(pending || confirmed || reserved) g_originJobs.watch(TargetKey(),std::vector<ZoneMap*>());
            pending=confirmed=reserved=false;nav=NULL;
            cells.clear();zones.clear();points.clear();
        }
        static bool same(const Ogre::Aabb& a,const Ogre::Aabb& b)
        {
            return (a.mCenter-b.mCenter).squaredLength()<.0625f &&
                (a.mHalfSize-b.mHalfSize).squaredLength()<.0625f;
        }
        bool append(Cells& out,const Ogre::Aabb& bounds) const
        {
            const Ogre::Vector3 lo=bounds.mCenter-bounds.mHalfSize,hi=bounds.mCenter+bounds.mHalfSize;
            return ValidBounds(bounds) && NavigationRebuild::Append(out,Vector(lo.x,lo.y,lo.z),
                Vector(hi.x,hi.y,hi.z),nav->worldX,nav->worldY,nav->cellSize);
        }
        bool current(Building* b) const
        {
            return b && ou && nav && ou->navmesh==nav && nav->generator && ou->zoneMgr &&
                !ou->isLoadingFromASaveGame() && !GangwayOpen() && OwnVehicle(b) &&
                host==TargetKey(b->getHandle()) && host==TargetKey(g_target);
        }
        void begin(Building* b,const Ogre::Aabb& purge)
        {
            reset();
            host=TargetKey(b->getHandle());nav=ou->navmesh;
            const std::map<TargetKey,SpatialState>::const_iterator it=g_spatial.find(host);
            if(!current(b) || !g_seedHooksReady || !(host==g_coverageTarget) ||
               it==g_spatial.end() || it->second.displacedNavigation || it->second.dirty ||
               !same(it->second.bounds,b->getAABB())) return;
            box=it->second.bounds;pos=b->pos;
            if(!append(cells,box)) return;
            for(int axis=0;axis<3;++axis)
                if(fabs(purge.mCenter[axis]-box.mCenter[axis])+box.mHalfSize[axis]>purge.mHalfSize[axis]) return;
            for(size_t i=0;i<cells.size();++i)
            {
                ZoneMap* z=ou->zoneMgr->getZoneMap(cells[i].x,cells[i].z);
                if(!z || !z->isLoadedMT() || nav->generator->hasJob(z)) return;
                zones.push_back(z);
            }
            // Every original zone must have a real exterior face before removal.
            unsigned int mask=0;
            for(size_t i=0;i<g_coverageLocal.size();++i)
            {
                const Vector v=PositionOf(b)+g_coverageLocal[i];
                const Ogre::Vector3 p(static_cast<float>(v.x),static_cast<float>(v.y),static_cast<float>(v.z));
                const NavigationProbe probe=ProbeNavigation(p);
                if(!probe.accepted || probe.interior) continue;
                ZoneMap* zone=ou->zoneMgr->getZoneMap(probe.nearest);
                for(size_t j=0;j<zones.size();++j)
                    if(zones[j]==zone) { mask|=1U<<j;points.push_back(probe.nearest);break; }
            }
            if(points.size()<3 || mask!=(1U<<cells.size())-1) return;
            pending=true;
            g_originJobs.watch(host,zones);
        }
        bool cleared() const
        {
            for(size_t i=0;i<cells.size();++i)
            {
                ZoneMap* z=ou->zoneMgr->getZoneMap(cells[i].x,cells[i].z);
                if(!z || z!=zones[i] || !z->isLoadedMT() || nav->generator->hasJob(z)) return false;
            }
            for(size_t i=0;i<points.size();++i)
            {
                const NavigationProbe probe=ProbeNavigation(points[i]);
                if(probe.key!=~0U || probe.accepted) return false;
            }
            return g_originJobs.snapshot().complete();
        }
        void confirm(Building* b)
        {
            if(!current(b) || !DeckCharacterActive() || !same(box,b->getAABB()) ||
               (pos-b->pos).squaredLength()>.0625f) { reset();return; }
            if(nav->isGenerating() || !ou->physics || !ou->physics->queuesAreClearMT()) return;
            const NavigationRebuild::PurgeJobs jobs=g_originJobs.snapshot();
            confirmed=jobs.complete() && cleared();
            std::ostringstream ev;ev<<"PUBLIC_NAV_ORIGIN_CHECK verified="<<confirmed<<" cells="<<cells.size()
                <<" witnesses="<<points.size()<<" seen="<<jobs.seen<<" invalid="<<jobs.invalid;
            Record(ev.str());
            if(!confirmed) reset();
            pending=false;
        }
        bool reusable(Building* b,Cells& dest) const
        {
            if(!reserved || !confirmed || !current(b) || !HelmRecovering() ||
               !g_follow.active() || !g_follow.matches(PositionOf(b)) ||
               !same(box,g_oldBounds) || !append(dest,g_newBounds) || !ou->physics ||
               !ou->physics->queuesAreClearMT() || nav->isGenerating()) return false;
            const std::map<TargetKey,SpatialState>::const_iterator it=g_spatial.find(host);
            return it!=g_spatial.end() && it->second.displacedNavigation &&
                NavigationRebuild::CanReuse(g_syncCells,cells,dest,g_originJobs.snapshot()) && cleared();
        }
    } g_origin;
