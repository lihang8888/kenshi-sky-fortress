// SPDX-License-Identifier: GPL-3.0-or-later
    struct SupportWorld
    {
        typedef DeckSupportLayer::Floor Floor;
        typedef DeckSupportLayer::Contact Contact;
        DeckSupportLayer::Atlas atlas;
        boost::weak_ptr<ColliderLifetime::Token> source;
        void clear() { atlas.reset(0);source.reset(); }
        bool bind(DeckWorldStep& step)
        {
            const boost::shared_ptr<ColliderLifetime::Token>& token=step.collision.lifetime;
            if(!step.deferVisualAndGrid || !token || !token->clean() || !step.owner->shared ||
               step.owner->shared->shapePoses.sourceToken()!=token.get() || GangwayOpen()) return false;
            if(source.lock()!=token || atlas.voyage!=g_interactionVoyage)
            { atlas.reset(g_interactionVoyage);source=token; }
            return true;
        }
        // Only a real, owned floor observation may register a shape. Copy its
        // geometry under the lifetime lock, never keep the SDK address here.
        bool learn(DeckWorldStep& step,const physHit& hit,const DeckRigid::Transform& toLocal,size_t& id)
        {
            if(!hit.hit || hit._traceWasAborted || !hit.shape || !(hit.normal.y>=.70) ||
               hit._group>=28 || !IsDeckHostOrChild(step.building,hit.hitObject)) return false;
            const NativeShapePose::References& refs=step.owner->shared->shapePoses;
            if(!refs.slot(hit.shape,id)) return false;
            Floor* f=atlas.find(id);
            if(!f)
            {
                if(atlas.floors.size()>=DeckSupportLayer::Atlas::MAX_FLOORS || !DeckSurface::Supported()) return false;
                ColliderLifetime::Lock guard;
                if(!step.collision.lifetime->clean()) return false;
                void* shape=refs.shapes()[id].native;
                NativeVehicleCollision::Method(shape,NativeFlightPick::GROUP);
                NativeVehicleCollision::Method(shape,NativeFlightPick::FLAGS);
                NativeVehicleCollision::Method(shape,NativeFlightPick::RAYCAST);
                if(NativeFlightPick::disabled(shape) || NativeVehicleCollision::Trigger(shape)) return false;
                const NativeShapePose::Pose pose=NativeShapePose::Global(shape);
                f=&atlas.floors[id];
                f->group=NativeFlightPick::group(shape);
                f->heading=-toLocal.angle;
                f->center=toLocal.point(Vector(pose.position.x,pose.position.y,pose.position.z));
                f->axes=pose.rotation.rotated(toLocal);
                f->usable=DeckSurface::Capture(shape,toLocal.before,f->geometry,atlas.remaining);
            }
            return f->usable && f->group==hit._group;
        }

        // Both ends of the rigid step must still have the learned shape at
        // the same relative pose. Cast directly on it, bypassing the world's
        // spatial index during the uncommitted move.
        bool verify(DeckWorldStep& step,const DeckRigid::Transform& toLocal,const Vector& point,
                    Contact& contact,bool after)
        {
            Floor* f=atlas.find(contact.id);
            const Vector local=toLocal.point(point);
            double y=0;
            if(!f || !f->sample(local,y) || (after && !contact.unchanged(local))) return false;
            const NativeShapePose::References& refs=step.owner->shared->shapePoses;
            ColliderLifetime::Lock guard;
            if(!step.collision.lifetime->clean() || contact.id>=refs.shapes().size()) return false;
            void* shape=refs.shapes()[contact.id].native;
            if(!shape || NativeFlightPick::group(shape)!=f->group || NativeFlightPick::disabled(shape) ||
               NativeVehicleCollision::Trigger(shape)) return false;
            const NativeShapePose::Pose pose=NativeShapePose::Global(shape);
            const Vector center=toLocal.point(Vector(pose.position.x,pose.position.y,pose.position.z));
            if(!f->poseMatches(center,pose.rotation.rotated(toLocal))) return false;
            const Vector start(point.x,toLocal.before.y+y+2,point.z);
            const DeckSurface::RayHit hit=NativeFlightPick::cast(shape,start,Vector(0,-1,0),true);
            if(!hit.hit || !(hit.localNormal.y>=.70) || !step.collision.lifetime->clean()) return false;
            if(!after) { contact.feet=local;contact.y=y; }
            return contact.agrees(y,y+2-hit.distance);
        }
    } g_supportWorld;

    struct MemberSupport
    {
        typedef DeckSupportLayer::Contact Contact;
        typedef DeckSupportLayer::Audit Audit;
        Contact active,pending;
        Audit history,staged;
        // A plate may be visible in the committed scene but missing from
        // its spatial index during the next turn. Keep only a generation-
        // scoped slot and a relative pose, never an SDK pointer.
        bool prepared,bowReady;
        size_t bowSlot;
        unsigned int bowGroup,bowGeneration,bowFace;
        Vector bowFeet,bowCenter;
        DeckRigid::Matrix bowAxes;
        MemberSupport():prepared(false),bowReady(false) {}

        bool castBow(DeckWorldStep& step,const DeckRigid::Transform& basis,const Vector& feet,bool after)
        {
            const NativeShapePose::References& refs=step.owner->shared->shapePoses;
            ColliderLifetime::Lock guard;
            if(!step.collision.lifetime->clean() || bowSlot>=refs.shapes().size()) return false;
            void* shape=refs.shapes()[bowSlot].native;
            if(!shape) return false;
            NativeVehicleCollision::Method(shape,NativeFlightPick::GROUP);
            NativeVehicleCollision::Method(shape,NativeFlightPick::FLAGS);
            NativeVehicleCollision::Method(shape,NativeFlightPick::RAYCAST);
            if(NativeFlightPick::group(shape)!=bowGroup || NativeFlightPick::disabled(shape) ||
               NativeVehicleCollision::Trigger(shape)) return false;
            const NativeShapePose::Pose pose=NativeShapePose::Global(shape);
            const Vector center=basis.point(Vector(pose.position.x,pose.position.y,pose.position.z));
            const DeckRigid::Matrix axes=pose.rotation.rotated(basis);
            if(!axes.valid() || !center.finite()) return false;
            if(!after) { bowCenter=center;bowAxes=axes; }
            const Vector delta=center-bowCenter;
            if(!(delta.dot(delta)<.05*.05) || !axes.matches(bowAxes)) return false;
            const Vector start(feet.x,basis.before.y+SkyGunDeck::BowY+2,feet.z);
            const DeckSurface::RayHit hit=NativeFlightPick::cast(shape,start,Vector(0,-1,0),true);
            return hit.hit && step.collision.lifetime->clean() &&
                DeckGroundCoherence::BowPlateContact(bowFeet,basis.point(feet),hit.distance,hit.localNormal.y);
        }
        void prepareBow(DeckWorldStep& step,const DeckContext& member,const Vector& feet,
            unsigned int face,const physHit& initial)
        {
            const DeckRigid::Transform& basis=step.localFrame.toLocal;
            bowFeet=basis.point(feet);
            if(!DeckGroundCoherence::BowPlate(bowFeet) || initial._traceWasAborted ||
               TemplateID(step.building)!="100005-FloatingBaseMovementLab.mod") return;
            const Vector top(feet.x,basis.before.y+SkyGunDeck::BowY,feet.z);
            if(!nearDeck(member,top)) return;
            // A nearby ray may identify the hull, but cannot support the
            // passenger. Both direct casts below are at the actual feet.
            physHit nearby(true,true,static_cast<float>(top.y-2));
            const physHit* source=&initial;
            if(!ExactMainDeckHit(step.building,initial,top))
            {
                if(initial.hit && (initial.hitObject.index || initial.hitObject.serial ||
                    !(initial.position.y<top.y-24))) return;
                const Vector p=top+basis.inverse().direction(Vector(0,0,-2));
                UtilityT::traceFloorHeight(nearby,Ogre::Vector3(float(p.x),float(p.y+4),float(p.z)),0);
                if(!ExactMainDeckHit(step.building,nearby,p)) return;
                source=&nearby;
            }
            if(!source->shape || source->_group>=28 || !(source->normal.y>=.98) ||
               !step.owner->shared->shapePoses.slot(source->shape,bowSlot)) return;
            bowGroup=source->_group;bowGeneration=g_supportWorld.atlas.generation;bowFace=face;
            bowReady=castBow(step,basis,feet,false);
        }
        bool confirmBow(DeckWorldStep& step,const DeckContext& member,const Vector& feet,unsigned int face,int layer)
        {
            return bowReady && !layer && face==bowFace && primary(member,face) && g_supportWorld.bind(step) &&
                bowGeneration==g_supportWorld.atlas.generation &&
                nearDeck(member,Vector(feet.x,step.nextPosition.y+SkyGunDeck::BowY,feet.z)) &&
                castBow(step,step.localFrame.toWorld.inverse(),feet,true);
        }
        void publish(unsigned int shift)
        { active=pending;active.shift=shift;history=staged; }
        void reset()
        { prepared=false;bowReady=false;pending=Contact();staged=Audit(); }
        bool primary(const DeckContext& member,unsigned int face) const
        {
            return member->shared && member->shared->primaryComponent>=0 && face!=~0U &&
                member->proxy && member->proxy->validateFaceKey(face) &&
                NativeDeckCharacter::HasPrimaryComponent(member->shared->faceComponents,
                    member->shared->primaryComponent,face);
        }
        bool nearDeck(const DeckContext& member,const Vector& top) const
        {
            Vector nav;
            const unsigned int key=member->deck.closest(top,nav,Vector(6,6,6));
            return primary(member,key) && DeckSupportLayer::navigable(top,nav);
        }
        void prepare(DeckWorldStep& step,const DeckContext& member,const Vector& feet,
                     unsigned int before,unsigned int face,int layer)
        {
            reset();
            if(layer<0 || layer>3 || member->shared!=step.owner->shared ||
               !(TargetKey(member->platform)==TargetKey(step.building->getHandle())) ||
               !primary(member,face) || !g_supportWorld.bind(step)) return;
            const DeckRigid::Transform& basis=step.localFrame.toLocal;
            const DeckSupportLayer::Atlas& atlas=g_supportWorld.atlas;
            const bool known=active.current(atlas,before,face,layer);
            if(known) pending=active;
            if(!known || !g_supportWorld.verify(step,basis,feet,pending,false))
            {
                // Acquire a new layer or shape at the old, committed pose.
                // The origin clears the full accepted vertical band on slopes.
                ++g_flightCosts.supportAcquire;
                physHit hit(true,true,static_cast<float>(feet.y-24));
                UtilityT::traceFloorHeight(hit,Ogre::Vector3(static_cast<float>(feet.x),
                    static_cast<float>(feet.y+14),static_cast<float>(feet.z)),layer);
                if(!g_supportWorld.learn(step,hit,basis,pending.id) ||
                   !g_supportWorld.verify(step,basis,feet,pending,false) ||
                   !(fabs(hit.position.y-basis.before.y-pending.y)<.025))
                {
                    reset();
                    if(layer==0) prepareBow(step,member,feet,face,hit);
                    return;
                }
                ++g_flightCosts.supportLearned;
            }
            else if(active.unchanged(pending.feet) && fabs(active.y-pending.y)<.025)
                staged=history;
            pending.generation=atlas.generation;pending.face=face;pending.floor=layer;pending.shift=before;
            // On a stationary audited contact, the last committed endpoint
            // already supplied this projection. Still recheck the component,
            // live shape and the new endpoint on every substep.
            if(staged.due() && !nearDeck(member,Vector(feet.x,basis.before.y+pending.y,feet.z)))
            { reset();return; }
            prepared=true;
        }
        bool confirm(DeckWorldStep& step,const DeckContext& member,const Vector& point,
                     unsigned int before,unsigned int face,int layer)
        {
            if(!prepared || !g_supportWorld.bind(step) ||
               !pending.current(g_supportWorld.atlas,before,face,layer) || !primary(member,face) ||
               !g_supportWorld.verify(step,step.localFrame.toWorld.inverse(),point,pending,true)) return false;
            return nearDeck(member,Vector(point.x,step.nextPosition.y+pending.y,point.z));
        }
        bool sameObservation(DeckWorldStep& step,const physHit& hit) const
        {
            size_t slot=0;
            return hit.hit && !hit._traceWasAborted && hit.shape &&
                step.owner->shared->shapePoses.slot(hit.shape,slot) && slot==pending.id &&
                fabs(double(hit.position.y)-step.nextPosition.y-pending.y)<.025;
        }
    };
