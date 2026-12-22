// SPDX-License-Identifier: GPL-3.0-or-later
    struct SupportWorld
    {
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
        // Keep the real SDK hit as the final test even on a local match.
        // Lookup by current token + slot. Never dereference yesterday's address.
        bool confirm(DeckWorldStep& step,const Vector& point,const Vector& local,
                     const DeckSupportLayer::Contact& contact)
        {
            DeckSupportLayer::Floor* f=atlas.find(contact.id);
            double y=0;
            if(!f || !f->sample(local,y) || fabs(y-contact.y)>=.025) return false;
            const NativeShapePose::References& refs=step.owner->shared->shapePoses;
            ColliderLifetime::Lock guard;
            if(!step.collision.lifetime->clean() || contact.id>=refs.shapes().size()) return false;
            void* shape=refs.shapes()[contact.id].native;
            if(!shape || NativeFlightPick::group(shape)!=f->group || NativeFlightPick::disabled(shape) ||
               NativeVehicleCollision::Trigger(shape)) return false;
            const DeckSurface::RayHit hit=NativeFlightPick::cast(shape,point+Vector(0,4,0),Vector(0,-1,0),true);
            return hit.hit && hit.localNormal.y>.95 && fabs(hit.distance-4)<1.5 &&
                contact.agrees(y,local.y+4-hit.distance);
        }
        bool capture(DeckWorldStep& step,const physHit& hit,const Vector& local,size_t& slot,double& height)
        {
            if(!hit.hit || hit._traceWasAborted || !hit.shape || !(hit.normal.y>.95) || hit._group>=28) return false;
            const NativeShapePose::References& refs=step.owner->shared->shapePoses;
            if(!refs.slot(hit.shape,slot)) return false;
            DeckSupportLayer::Floor* f=atlas.find(slot);
            if(!f)
            {
                if(atlas.floors.size()>=DeckSupportLayer::Atlas::MAX_FLOORS || !DeckSurface::Supported()) return false;
                f=&atlas.floors[slot];
                ColliderLifetime::Lock guard;
                if(!step.collision.lifetime->clean()) return false;
                void* shape=refs.shapes()[slot].native;
                NativeVehicleCollision::Method(shape,NativeFlightPick::GROUP);
                NativeVehicleCollision::Method(shape,NativeFlightPick::FLAGS);
                NativeVehicleCollision::Method(shape,NativeFlightPick::RAYCAST);
                if(NativeFlightPick::disabled(shape) || NativeVehicleCollision::Trigger(shape)) return false;
                f->group=NativeFlightPick::group(shape);
                f->heading=step.localFrame.toWorld.angle;
                f->usable=DeckSurface::Capture(shape,step.localFrame.toWorld.after,f->geometry,atlas.remaining);
            }
            if(f->group!=hit._group || !f->sample(local,height)) return false;
            return fabs(height-(double(hit.position.y)-step.localFrame.toWorld.after.y))<.025;
        }
    } g_supportWorld;
    struct MemberSupport
    {
        DeckSupportLayer::Contact active,pending;
        void publish(unsigned int shift)
        { active=pending;active.shift=shift; }
        bool tryLocal(DeckWorldStep& step,const Vector& point,unsigned int before,unsigned int face,int layer)
        {
            pending.generation=0;
            if(!g_supportWorld.bind(step)) return false;
            const Vector local=step.localFrame.toWorld.inverse().point(point);
            if(!active.matches(g_supportWorld.atlas,g_crewFrameId,before,face,layer,local)) return false;
            if(!g_supportWorld.confirm(step,point,local,active)) { ++g_flightCosts.supportFallback;return false; }
            pending=active;
            ++g_flightCosts.supportDirect;
            return true;
        }
        // Only a clean scene miss can use the last full observation. Leave
        // its frame unchanged: this cannot extend the proof into a second frame.
        bool recover(DeckWorldStep& step,const Vector& point,unsigned int before,unsigned int face,int layer)
        {
            pending.generation=0;
            if(!g_crewFrameId || !g_supportWorld.bind(step)) return false;
            const Vector local=step.localFrame.toWorld.inverse().point(point);
            if(!active.matches(g_supportWorld.atlas,g_crewFrameId-1,before,face,layer,local) ||
               !g_supportWorld.confirm(step,point,local,active)) return false;
            pending=active;
            ++g_flightCosts.supportRecovered;
            return true;
        }
        void observe(DeckWorldStep& step,const Vector& point,unsigned int face,int layer,const physHit& support)
        {
            pending.generation=0;
            if(face==~0U || layer<0 || layer>3 || !g_supportWorld.bind(step)) return;
            pending.feet=step.localFrame.toWorld.inverse().point(point);
            if(!g_supportWorld.capture(step,support,pending.feet,pending.id,pending.y)) return;
            pending.frame=g_crewFrameId;pending.face=face;pending.floor=layer;
            pending.generation=g_supportWorld.atlas.generation;
            ++g_flightCosts.supportLearned;
        }
    };
