// SPDX-License-Identifier: GPL-3.0-or-later
// Dedicated platform main-deck clearance. Foundations/stairs may touch TERRAIN;
// all foreign solid shapes still go through the original per-part guard.
    struct FlightTerrainCache
    {
        DeckContext owner;hand root;const void* source;Ogre::Quaternion rotation;
        VehicleDeckTerrain::Envelope envelope;NativeTerrainQuery::Capture capture;Vector deckReference;
        FlightTerrainCache(const DeckContext& context,Building* b):owner(context),root(b->getHandle()),
            source(context->deck.sourceMesh()),rotation(b->getOrientation())
        {
            if(TemplateID(b)=="100005-FloatingBaseMovementLab.mod")
            {
                if(!envelope.beginSky(PositionOf(b),rotation.w,rotation.x,rotation.y,rotation.z,deckReference))
                    throw std::runtime_error("invalid Sky Fortress deck attitude");
            }
            else
            {
                const LandingGeometry::Deck deck=LandingDeck(context);
                if(!VehicleDeckTerrain::Reference(deck.floors,deckReference)) throw std::runtime_error("main deck reference unavailable");
                if(!envelope.begin(deck.floors,PositionOf(b))) throw std::runtime_error("main deck envelope unavailable");
            }
            capture.begin(envelope.captured);
        }
        bool same(Building* b) const
        { return b && root.getBuilding()==b && owner==NativeDeckCharacter::registry.get() && source && owner->deck.sourceMesh()==source; }
    };
    boost::shared_ptr<FlightTerrainCache> g_flightTerrain,g_flightTerrainPending;
    bool FlightDeckReference(Building* b,Vector& reference)
    {
        if(b && TemplateID(b)=="100005-FloatingBaseMovementLab.mod")
        {
            const Ogre::Quaternion q=b->getOrientation();
            return VehicleDeckTerrain::SkyReference(PositionOf(b),q.w,q.x,q.y,q.z,reference);
        }
        boost::shared_ptr<FlightTerrainCache> cache=g_flightTerrain;
        if(!cache || !cache->same(b) || !cache->capture.unchanged()) cache=g_flightTerrainPending;
        if(!cache || !cache->same(b) || !cache->capture.unchanged()) return false;
        const Ogre::Quaternion delta=b->getOrientation()*cache->rotation.Inverse();
        if(fabs(delta.x)+fabs(delta.z)>1e-4 || !_finite(delta.w) || !_finite(delta.y)) return false;
        reference=DeckRigid::Transform(cache->envelope.root,PositionOf(b),2*atan2(delta.y,delta.w)).point(cache->deckReference);
        return reference.finite();
    }
    bool FlightGroundHeight(const Vector& point,double& height)
    {
        const boost::shared_ptr<FlightTerrainCache> cache=g_flightTerrain;
        return cache && cache->capture.done() && cache->same(g_target.getBuilding()) && cache->capture.unchanged() &&
            cache->envelope.captured.contains(point) && cache->capture.terrain.height(point,height);
    }
    DWORD g_flightTerrainRetry=0;
    void ClearFlightTerrain() { g_flightTerrain.reset();g_flightTerrainPending.reset();g_flightTerrainRetry=0; }
    void UpdateFlightTerrain()
    {
        const DeckContext owner=NativeDeckCharacter::registry.get();Building* b=owner?owner->platform.getBuilding():NULL;
        if(!OwnVehicle(b) || !g_vehicleControl.active()) { g_flightTerrain.reset();g_flightTerrainPending.reset();return; }
        NativeDeckCharacter::Guard guard(owner->mutex);NativePlatformMotion::TryLock physics;
        if(!physics.locked() || !ou->physics || !ou->physics->queuesAreClearMT()) return;
        try
        {
            if(!NativeTerrainQuery::ready && !NativeTerrainQuery::Install(MatchesCode,ReadableSpan,Record)) return;
            if(g_flightTerrain && (!g_flightTerrain->same(b) || !g_flightTerrain->capture.unchanged())) g_flightTerrain.reset();
            if(g_flightTerrainPending && (!g_flightTerrainPending->same(b) || !g_flightTerrainPending->capture.unchanged())) g_flightTerrainPending.reset();
            const Vector drift=g_flightTerrain?PositionOf(b)-g_flightTerrain->envelope.root:Vector(1000,0,0);
            const DWORD now=GetTickCount();
            // A stationary yaw can rotate the corners out of the old capture
            // even without translation. Recenter on the new heading as well.
            if(!g_flightTerrainPending && (fabs(g_flightTerrain?g_flightTerrain->rotation.Dot(b->getOrientation()):1.0f)<0.96f || drift.x*drift.x+drift.z*drift.z>20736 || !g_flightTerrain) &&
                static_cast<LONG>(now-g_flightTerrainRetry)>=0)
            {
                g_flightTerrainPending.reset(new FlightTerrainCache(owner,b));
                if(g_diagnostics)
                {
                    if(TemplateID(b)=="100005-FloatingBaseMovementLab.mod")
                        Record("VEHICLE_SKY_DECK_REFERENCE center=1 offset=16 collisionFootprint=1000x1200");
                    Record("VEHICLE_DECK_TERRAIN_BEGIN mainLoadBearingDeck=1 foundationsAndStairsExcluded=1 perFrameTriangles512=1 variableMargin=1");
                }
            }
            if(!g_flightTerrainPending) return;
            g_flightTerrainPending->capture.advance();
            if(!g_flightTerrainPending->capture.done()) return;
            g_flightTerrain=g_flightTerrainPending;g_flightTerrainPending.reset();
            if(g_diagnostics)
            {
                std::ostringstream event;event<<"VEHICLE_DECK_TERRAIN_READY triangles="<<g_flightTerrain->capture.count()
                    <<" deckMinY="<<g_flightTerrain->envelope.floorY<<" boundedPeakQueries=1 exactTerrainOnly=1";Record(event.str());
            }
        }
        catch(const std::exception& e)
        {
            g_flightTerrainPending.reset();g_flightTerrainRetry=GetTickCount()+1000;
            Record(std::string("VEHICLE_DECK_TERRAIN_WAIT ")+e.what());
        }
    }
    const NativeTerrainQuery::Capture* FlightTerrainPermit(Building* b,const Vector& motion,double yaw)
    {
        if(!g_flightTerrain || !g_flightTerrain->same(b) || !g_flightTerrain->capture.done() ||
            !g_flightTerrain->capture.unchanged()) return NULL;
        const Ogre::Quaternion delta=b->getOrientation()*g_flightTerrain->rotation.Inverse();
        if(fabs(delta.x)+fabs(delta.z)>1e-4 || !_finite(delta.w) || !_finite(delta.y)) return NULL;
        const double angle=2*atan2(delta.y,delta.w);LandingGeometry::Bounds swept;
        if(!g_flightTerrain->envelope.sweptBounds(PositionOf(b),angle,motion,yaw,swept)) return NULL;
        double peak=0;unsigned int visits=0;
        if(!g_flightTerrain->capture.terrain.maximumHeight(swept,peak,visits) ||
            !g_flightTerrain->envelope.above(PositionOf(b),motion,peak)) return NULL;
        if(g_diagnostics)
        {
            static DWORD lastReport=0;const DWORD now=GetTickCount();
            if(static_cast<DWORD>(now-lastReport)>1000)
            {
                lastReport=now;std::ostringstream event;event<<"VEHICLE_DECK_TERRAIN_PASS deckMinY="
                    <<g_flightTerrain->envelope.floorY+b->pos.y-g_flightTerrain->envelope.root.y
                    <<" terrainUpperY="<<peak<<" bvhVisits="<<visits<<" foundationDepthIgnored=1 actualMainDeckProtected=1";Record(event.str());
            }
        }
        return &g_flightTerrain->capture;
    }
    const NativeTerrainQuery::Capture* FlightTerrainForecastPermit(Building* b,const Vector& motion)
    {
        const NativeTerrainQuery::Capture* exact=FlightTerrainPermit(b,motion,0);
        if(exact) return exact;
        if(!g_flightTerrain || !g_flightTerrain->same(b) || !g_flightTerrain->capture.done() ||
            !g_flightTerrain->capture.unchanged()) return NULL;
        // Require the ship's current footprint to be strictly above exact terrain triangles first.
        if(!FlightTerrainPermit(b,Vector(),0)) return NULL;
        const double hLen=std::sqrt(motion.x*motion.x+motion.z*motion.z);
        if(hLen<=0.1) return &g_flightTerrain->capture;
        const Vector dir(motion.x/hLen,0,motion.z/hLen);
        const Vector right(-dir.z,0,dir.x);
        const bool sky=TemplateID(b)=="100005-FloatingBaseMovementLab.mod";
        const double halfW=sky?538.0:45.0;
        const double hullBottomOffset=sky?static_cast<double>(DeckChildMotion::SkyFortressCollisionBottomOffset()):0.0;
        const double minRootY=(std::min)(static_cast<double>(b->pos.y),static_cast<double>(b->pos.y)+motion.y);
        const double deckBottomY=minRootY+hullBottomOffset;
        const double bowReach=sky?638.0:45.0;
        const double totalAlong=bowReach+hLen;
        const int lanes=sky?2:1;
        for(double dist=bowReach;dist<=totalAlong+1.0;dist+=80.0)
        {
            const double d=(std::min)(dist,totalAlong);
            for(int lat=-lanes;lat<=lanes;++lat)
            {
                const double lateral=sky?(lat*250.0):(lat*halfW);
                const Vector p(b->pos.x+dir.x*d+right.x*lateral,0,b->pos.z+dir.z*d+right.z*lateral);
                double h=0;bool wet=false;
                if(!GroundSurface(p,h,wet)) return NULL;
                if(h>=deckBottomY-6.0) return NULL;
            }
        }
        return &g_flightTerrain->capture;
    }
    bool FlightDeckMinimumRoot(Building* b,double& minimum)
    {
        if(!g_flightTerrain || !g_flightTerrain->same(b) || !g_flightTerrain->capture.done() || !g_flightTerrain->capture.unchanged()) return false;
        const Ogre::Quaternion delta=b->getOrientation()*g_flightTerrain->rotation.Inverse();
        if(fabs(delta.x)+fabs(delta.z)>1e-4 || !_finite(delta.w) || !_finite(delta.y)) return false;
        LandingGeometry::Bounds box;
        if(!g_flightTerrain->envelope.sweptBounds(PositionOf(b),2*atan2(delta.y,delta.w),Vector(),0,box)) return false;
        double peak=0;unsigned int visits=0;if(!g_flightTerrain->capture.terrain.maximumHeight(box,peak,visits)) return false;
        minimum=g_flightTerrain->envelope.minimumRoot(peak);return _finite(minimum)!=0;
    }
