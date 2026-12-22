// SPDX-License-Identifier: GPL-3.0-or-later
// Reuse the committed deck frame, not the previous rounded world writes.
    double LocalHeading(const Ogre::Quaternion& rotation)
    {
        const Ogre::Vector3 forward=rotation*Ogre::Vector3::UNIT_Z;
        return std::atan2(double(forward.x),double(forward.z));
    }
    struct LocalFacilityMotion
    {
        typedef DeckLocalMotion::Scope<TargetKey> Scope;
        typedef DeckLocalMotion::Batch<TargetKey> Batch;
        typedef std::pair<size_t,TargetKey> VisualOwner;
        std::vector<VisualOwner> owners,stagedOwners;
        Batch simulation,render,tasks,bodyPoints;
        DeckBodyFrame::Heading<TargetKey> heading;
        DeckOrientation::Batch<TargetKey> bodyAngles;
        DeckOrientation::Batch<TargetKey> angles,visualAngles;
        DeckOrientation::RigidBatch<TargetKey> rigid;
        boost::weak_ptr<ColliderLifetime::Token> turnSource;
        static void project(DeckOrientation::Batch<TargetKey>& stream,const TargetKey& key,size_t tag,
            DeckOrientation::Kind kind,const Ogre::Quaternion& observed,Ogre::Quaternion& target)
        {
            const float q[4]={observed.w,observed.x,observed.y,observed.z};
            const DeckOrientation::Result& a=stream.add(key,tag,kind,q);
            if(a.valid) { target.w=a.q[0];target.x=a.q[1];target.y=a.q[2];target.z=a.q[3]; }
        }
        Scope active,staged;
        boost::weak_ptr<ColliderLifetime::Token> token;
        unsigned int actorCount;
        LocalFacilityMotion():actorCount(0) {}
        void clear()
        {
            owners.clear();stagedOwners.clear();simulation.clear();render.clear();tasks.clear();
            angles.clear();visualAngles.clear();rigid.clear();turnSource.reset();
            bodyPoints.clear();bodyAngles.clear();heading.clear();
            token.reset();actorCount=0;
        }
        bool current(const TargetKey& ship) const
        {
            return ship==active.ship && active.voyage==g_interactionVoyage &&
                active.children==static_cast<unsigned int>(InterlockedCompareExchange(&g_deckChildPhysicalEpoch,0,0)) &&
                active.nodes==static_cast<unsigned int>(InterlockedCompareExchange(&g_usageNodeCacheEpoch,0,0));
        }
        void stage(const DeckLocalMotion::Frame& frame,const DeckRigid::Transform& delta,
            const TargetKey& ship,LONG children,LONG nodes,NativePlatformMotion::Snapshot& collision,
            std::vector<DeckWorldChildStep>& steps,const std::vector<Building*>& captured,bool swept)
        {
            staged.ship=ship;staged.voyage=g_interactionVoyage;
            staged.children=children;staged.nodes=nodes;
            simulation.begin(staged,frame);
            const bool turning=fabs(delta.angle)>1e-12;
            if(turning) angles.begin(staged,frame,delta.angle,
                steps.size()+g_deckWorldUsageNodes.size()+g_deckWorldLocationNodes.size());
            if(turning) rigid.begin(staged,frame,collision.lifetime && turnSource.lock()==collision.lifetime,
                collision.actors.size());
            stagedOwners.clear();actorCount=0;
            if(steps.size()!=captured.size()) return;
            for(size_t i=0;i<steps.size();++i)
            {
                DeckWorldChildStep& c=steps[i];
                if(!c.completeUsage || c.building!=captured[i] ||
                   c.hasDoorCache || c.hasTurretAim || c.building->imADoor || c.building->isDoor() ||
                   c.building->getBuildingClass()==BCTYPE_TURRET) continue;
                const TargetKey& key=c.usageOwner;
                const size_t tag=reinterpret_cast<size_t>(c.building);
                c.nextPos=simulation.add(frame,key,tag,DeckLocalMotion::BUILDING,c.oldPos,c.nextPos);
                const Vector marker(c.oldMarker.x,c.oldMarker.y,c.oldMarker.z);
                const Vector next=simulation.add(frame,key,tag,DeckLocalMotion::MARKER,marker,delta.point(marker));
                c.nextMarker=Ogre::Vector3(float(next.x),float(next.y),float(next.z));
                c.localStart=simulation.size();
                if(turning)
                {
                    project(angles,key,tag,DeckOrientation::BUILDING,c.oldRot,c.nextRot);
                    c.angleStart=angles.size();
                }
                for(size_t j=0;j<c.usageCount;++j)
                {
                    const DeckChildMotion::UsageNodeState& n=g_deckWorldUsageNodes[c.usageStart+j];
                    const Vector p=DeckLocalMotion::load(n.position),center=DeckLocalMotion::load(n.center);
                    const size_t id=reinterpret_cast<size_t>(n.node);
                    if(turning) angles.add(key,id,DeckOrientation::USAGE,n.orientation,n.rotation);
                    simulation.add(frame,key,id,DeckLocalMotion::USE_POINT,p,delta.point(p));
                    simulation.add(frame,key,id,DeckLocalMotion::USE_CENTER,center,delta.point(center));
                }
                c.localMotion=true;
                stagedOwners.push_back(VisualOwner(i,key));
            }
            // Additional captures skip actors already owned by the ship.
            // Parked shapes have no live entry and retain their existing basis.
            const bool reuse=collision.lifetime && token.lock()==collision.lifetime;
            for(size_t i=0;i<collision.actors.size();++i)
            {
                NativePlatformMotion::Actor& a=collision.actors[i];
                // Only the host capture owns the sentinel slot. Every
                // additional deck building has an explicit validated index.
                const bool root=a.childSlot==size_t(-1);
                if(!root && (a.childSlot>=steps.size() || !steps[a.childSlot].localMotion)) continue;
                const TargetKey& actorOwner=root?ship:steps[a.childSlot].usageOwner;
                const Vector ordinary=delta.point(a.before);
                const unsigned int skipped=simulation.bypassed;
                const Vector p=simulation.add(frame,actorOwner,
                    reinterpret_cast<size_t>(a.native),DeckLocalMotion::ACTOR,a.before,ordinary,reuse);
                if(simulation.bypassed!=skipped) continue;
                const Vector d=p-a.before,original=ordinary-a.before;
                const double limit=swept?256.0:1.01;
                if(d.dot(d)>limit || original.dot(original)>limit)
                { simulation.invalidateLast();continue; }
                a.projected=true;a.target=p;++actorCount;
                if(turning && collision.rotations && collision.shapes.nearPivot(a.native))
                    a.oriented=rigid.project(i,actorOwner,reinterpret_cast<size_t>(a.native),
                        a.rotation,delta,a.targetRotation);
            }
        }
        void publish(const DeckLocalMotion::Frame& frame,const NativePlatformMotion::Snapshot& collision)
        {
            simulation.publish(frame);tasks.publish(frame);active=staged;
            owners.swap(stagedOwners);token=collision.lifetime;
        }
    };
    LocalFacilityMotion g_localMotion;
