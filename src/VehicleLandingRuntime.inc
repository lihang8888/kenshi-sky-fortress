// SPDX-License-Identifier: GPL-3.0-or-later
// Entry/terrain preparation is done while stopped, in bounded frame slices.
    LandingGeometry::Deck LandingDeck(const DeckContext& owner)
    {
        const DeckGeometryDiagnostics::Mesh* source=static_cast<const DeckGeometryDiagnostics::Mesh*>(owner->deck.sourceMesh());
        if(!ReadableSpan(source,sizeof(*source)) || !ReadableArray(source->faces) || !ReadableArray(source->edges) || !ReadableArray(source->vertices))
            throw std::runtime_error("landing private source mesh unavailable");
        NativeDeckProbe::Buffer<64> pose;owner->deck.capturePose(pose);LandingGeometry::Deck deck;
        if(!LandingGeometry::Extract(*source,reinterpret_cast<const float*>(pose.data),deck))
            throw std::runtime_error("landing level deck/stair boundaries unavailable");
        if(!VehicleDeckTerrain::MainDeck(deck.floors)) throw std::runtime_error("load-bearing main deck plane unavailable");
        return deck;
    }
    struct BoardingAnchorCache
    {
        const void* source;hand root;LONG epoch;Vector position;Ogre::Quaternion rotation;std::vector<Vector> entries;
        BoardingAnchorCache():source(NULL),epoch(-1) {}
    } g_boardingAnchors;
    struct MooringPose
    {
        VehicleAltitude::MooringPlan mooring;
        hand root;std::string uid;Vector position;Ogre::Quaternion rotation;bool valid;
        MooringPose():valid(false) {}
    } g_mooringPose;
    bool g_altMooredAdjust=false;
    bool CurrentMooring(Building* b)
    {
        if(!g_mooringPose.valid || !b || g_mooringPose.root.getBuilding()!=b || VehicleUID(b)!=g_mooringPose.uid) return false;
        if(fabs(g_mooringPose.rotation.Dot(b->getOrientation()))<=0.999999f) return false;
        if(fabs(b->pos.x-g_mooringPose.position.x)>=0.1 || fabs(b->pos.z-g_mooringPose.position.z)>=0.1) return false;
        return (g_altMooredAdjust && g_altPhase!=ALT_IDLE) || fabs(b->pos.y-g_mooringPose.position.y)<0.1;
    }
    bool MooringRestorePending(Building* b)
    {
        return b && !g_savedMooringUID.empty() && g_savedMooringUID==VehicleUID(b);
    }
    void SetMooringPose(Building* b)
    { g_mooringPose.root=b->getHandle();g_mooringPose.uid=VehicleUID(b);g_mooringPose.position=PositionOf(b);g_mooringPose.rotation=b->getOrientation();g_mooringPose.valid=true; }
    void ClearLandingAnchors() { g_boardingAnchors.source=NULL;g_boardingAnchors.entries.clear();g_mooringPose=MooringPose();g_altMooredAdjust=false; }
    bool CurrentBoardingGap(Building* b,double& gap)
    {
        if(!b || TemplateID(b)=="100005-FloatingBaseMovementLab.mod") return false; // No boarding stair.
        DeckContext owner=NativeDeckCharacter::registry.get();if(!owner || owner->platform.getBuilding()!=b || !g_groundReady) return false;
        NativeDeckCharacter::Guard guard(owner->mutex);
        BoardingAnchorCache& cache=g_boardingAnchors;const void* source=owner->deck.sourceMesh();
        const LONG epoch=InterlockedCompareExchange(&NativeVehicleCollision::physicalEpoch,0,0);
        if(!source) return false;
        if(cache.source!=source || !(TargetKey(cache.root)==TargetKey(owner->platform)) || cache.epoch!=epoch)
        {
            LandingGeometry::Deck deck;try { deck=LandingDeck(owner); } catch(const std::exception&) { return false; }
            cache.entries.clear();
            for(size_t i=0;i<deck.entries.size();++i) cache.entries.push_back(deck.entries[i].point);
            cache.source=source;cache.root=owner->platform;cache.epoch=epoch;cache.position=PositionOf(b);cache.rotation=b->getOrientation();
        }
        const Ogre::Quaternion rotation=b->getOrientation()*cache.rotation.Inverse();gap=DBL_MAX;
        for(size_t i=0;i<cache.entries.size();++i)
        {
            const Vector local=cache.entries[i]-cache.position;
            const Ogre::Vector3 rotated=rotation*Ogre::Vector3(static_cast<float>(local.x),static_cast<float>(local.y),static_cast<float>(local.z));
            const Vector point=PositionOf(b)+Vector(rotated.x,rotated.y,rotated.z);double ground=0;bool wet=false;
            if(!GroundSurface(point,ground,wet)) return false;gap=(std::min)(gap,point.y-ground);
        }
        return _finite(gap) && gap!=DBL_MAX;
    }
    struct LandingRequest
    {
        DeckContext owner;hand root;std::string uid;InstanceID* instance;const void* source;Vector start;Ogre::Quaternion rotation;
        LandingGeometry::Deck deck;NativeTerrainQuery::Capture capture;LandingGeometry::Planner planner;LandingGeometry::Plan plan;
        bool verified;DWORD activeWait,lastUpdate;
        LandingRequest(const DeckContext& context,Building* b):owner(context),root(b->getHandle()),uid(VehicleUID(b)),
            instance(b->getInstanceID()),source(context->deck.sourceMesh()),start(PositionOf(b)),rotation(b->getOrientation()),deck(LandingDeck(context)),
            verified(false),activeWait(0),lastUpdate(GetTickCount()) {}
        bool same(Building* b,bool moved) const
        {
            return b && root.getBuilding()==b && DeckSave::SameLandingHull(uid,VehicleUID(b),
                SaveIdentity(b->getHandle()),instance && b->getInstanceID()==instance,PersistentUID(b)) &&
                NativeDeckCharacter::registry.get()==owner &&
                source && owner->deck.sourceMesh()==source && fabs(rotation.Dot(b->getOrientation()))>0.999999f &&
                fabs(b->pos.x-start.x)<0.001 && fabs(b->pos.z-start.z)<0.001 &&
                (moved || fabs(b->pos.y-start.y)<0.001);
        }
    };
    boost::shared_ptr<LandingRequest> g_landingRequest;
    struct BoardingCheck
    {
        hand root;std::string uid,lastFailure;Vector position,outside,inside;Ogre::Quaternion rotation;bool pending;DWORD activeWait,lastUpdate,nextTry;unsigned int waits;
        BoardingCheck():pending(false),activeWait(0),lastUpdate(GetTickCount()),nextTry(0),waits(0) {}
    };
    BoardingCheck g_boardingCheck;
    void ClearBoardingCheck() { g_boardingCheck=BoardingCheck(); }
    DeckProbe::Route PublicBoardingPath(NavMesh* nav,const NavigationFrame::Frame& frame,const Vector& start,const Vector& goal,
        const Ogre::Vector3& a,const Ogre::Vector3& b,unsigned int ka,unsigned int kb)
    {
        DeckProbe::Route route;
        const NativeDeckProbe::Api api(reinterpret_cast<intptr_t>(GetModuleHandleW(NULL)));api.allocator();
        NativeDeckProbe::NativeInput input(api,1);NativeDeckProbe::NativeOutput output(api);void* raw=input.storage.data;
        NativeDeckProbe::At<TransientSeeds::Point4>(raw,0x10)=NativeDeckProbe::Point(frame.native(Vector(a.x,a.y,a.z)));
        *NativeDeckProbe::At<TransientSeeds::Point4*>(raw,0x20)=NativeDeckProbe::Point(frame.native(Vector(b.x,b.y,b.z)));
        NativeDeckProbe::At<unsigned int>(raw,0x30)=ka;*NativeDeckProbe::At<unsigned int*>(raw,0x38)=kb;
        NativeDeckProbe::At<int>(raw,0x48)=10000;
        // The native wrapper multiplies its Havok-space radius by two.
        NativeDeckProbe::At<float>(raw,0x4C)=0.2f;
        NativeDeckProbe::At<TransientSeeds::Point4>(raw,0x60)=NativeDeckProbe::At<TransientSeeds::Point4>(nav->world,0x10);
        NativeDeckProbe::At<const void*>(raw,0x78)=frame.filter;
        NativeDeckProbe::At<unsigned char>(raw,DeckProbe::PATH_POINT_FLAGS_OFFSET)|=DeckProbe::PATH_POINTS_ENABLED;
        NativeDeckProbe::At<unsigned char>(raw,0x82)=3;NativeDeckProbe::At<unsigned char>(raw,0x83)=0;
        api.fn<void(*)(const void*,const void*,void*)>(0xCE56D0)(NativeDeckProbe::At<void*>(nav->world,0x20),raw,&output.output);
        route.startKey=ka;route.goalKey=kb;route.status=output.output.status;route.corridorEdges=output.output.edges.count;
        const NativeDeckProbe::Array<NativeDeckProbe::PathPoint>& points=output.output.points;
        if(points.count<0 || points.count>4096 || points.count>(points.capacity&0x3FFFFFFF) || (points.count && !points.data))
            throw std::runtime_error("boarding native path output invalid");
        double distance=0;
        for(int i=0;i<points.count;++i)
        {
            const Vector point=frame.worldPoint(NativeDeckProbe::Value(points.data[i].position));
            if(!point.finite()) return DeckProbe::Route();
            if(i) { const Vector delta=point-route.points.back();distance+=std::sqrt(delta.dot(delta)); }
            route.points.push_back(point);
        }
        const Vector delta=goal-start;
        route.valid=DeckProbe::ValidateRoute(route,start,goal) && distance<=40+4*std::sqrt(delta.dot(delta));return route;
    }
    bool PublicBoardingProof(const BoardingCheck& check,std::string& failure)
    {
        failure="public-api-or-world-not-ready";
        if(!NativeBoardingNavigation::ready || !ou || !ou->navmesh || NativeDeckCharacter::current) return false;
        NavMesh* nav=ou->navmesh;
        const intptr_t base=reinterpret_cast<intptr_t>(GetModuleHandleW(NULL));
        NavigationFrame::Read read(&nav->changeMutex,reinterpret_cast<void(*)(void*)>(base+0x168E10));
        failure="public-nav-busy";if(!read.locked()) return false;
        failure="public-coordinate-frame-invalid";
        const NavigationFrame::Frame frame=NativeBoardingNavigation::Capture(nav);if(!frame.valid()) return false;
        const Ogre::Vector3 from(static_cast<float>(check.outside.x),static_cast<float>(check.outside.y),static_cast<float>(check.outside.z)),
            to(static_cast<float>(check.inside.x),static_cast<float>(check.inside.y),static_cast<float>(check.inside.z));
        Ogre::Vector3 outside,inside;unsigned int a=~0U,b=~0U;
        // These native wrappers also TRY a read lock (never a blocking nested
        // lock). A pending writer can make them fail: retry on a later frame.
        nav->getClosestPoint(from,2,0,false,outside,a);nav->getClosestPoint(to,2,0,false,inside,b);
        const bool keys=a!=~0U && b!=~0U && nav->validateFaceKey(a) && nav->validateFaceKey(b);
        const bool closeEnough=keys && (outside-from).squaredLength()<=4 && (inside-to).squaredLength()<=4;
        const unsigned int exterior=keys?NativeBoardingNavigation::SectionUID(nav,a):~0U,
            interior=keys?NativeBoardingNavigation::SectionUID(nav,b):~0U;
        const bool ownership=closeEnough && exterior<=0xFFFFU && interior>0xFFFFU &&
            TargetKey(nav->getHandle(b))==TargetKey(check.root);
        std::ostringstream detail;detail<<"keys="<<a<<':'<<b<<" near="<<closeEnough<<" sectionUID="<<exterior<<':'<<interior
            <<" exactOwnership="<<ownership<<" worldShift=("<<frame.shift.x<<','<<frame.shift.y<<','<<frame.shift.z<<')';
        failure=detail.str();if(!ownership) return false;
        const bool connected=PublicBoardingPath(nav,frame,check.outside,check.inside,outside,inside,a,b).valid &&
            PublicBoardingPath(nav,frame,check.inside,check.outside,inside,outside,b,a).valid;
        return connected && ou->navmesh==nav && frame.same(NativeBoardingNavigation::Capture(nav));
    }
    void UpdateBoardingCheck()
    {
        if(!g_boardingCheck.pending) return;
        const DWORD now=GetTickCount(),elapsed=now-g_boardingCheck.lastUpdate;g_boardingCheck.lastUpdate=now;
        if(ou && !ou->isPaused()) g_boardingCheck.activeWait+=(std::min)(elapsed,1000UL);
        if(g_boardingCheck.activeWait>30000)
        { ClearBoardingCheck();g_altNotice=L"已接地，上下船导航等待超时，请反馈日志";Record("VEHICLE_BOARDING_TIMEOUT activeWaitMs=30000");return; }
        Building* b=g_boardingCheck.root.getBuilding();
        if(!OwnVehicle(b) || VehicleUID(b)!=g_boardingCheck.uid || g_vehicleSelection.selected()!=g_boardingCheck.uid ||
            !DeckCharacterPolicy::SamePlatformPose(PositionOf(b),g_boardingCheck.position) ||
            fabs(g_boardingCheck.rotation.Dot(b->getOrientation()))<0.999999f)
        { ClearBoardingCheck();return; }
        if(g_sync.phase()==StationarySync::FAILED)
        { ClearBoardingCheck();g_altNotice=L"已接地，但上下船通道同步失败，请反馈日志";Record("VEHICLE_BOARDING_REJECT syncFailed=1");return; }
        if(NativeDeckCharacter::current || ou->isPaused() || g_sync.busy() || g_auto.pending() || g_follow.active() || g_followRegistry.count || g_loadHoldRegistry.count ||
            !ou->navmesh || ou->navmesh->isGenerating() || !ou->physics || !ou->physics->queuesAreClearMT()) return;
        if(g_boardingCheck.waits && static_cast<LONG>(now-g_boardingCheck.nextTry)<0) return;
        NativePlatformMotion::Lock physics;
        const bool connected=PublicBoardingProof(g_boardingCheck,g_boardingCheck.lastFailure);
        ++g_boardingCheck.waits;g_boardingCheck.nextTry=now+250;
        if(!connected && g_boardingCheck.waits<20) return;
        std::ostringstream event;event<<"VEHICLE_BOARDING_RESULT connected="<<connected<<" bidirectionalNativePathProof="<<connected
            <<" exactDeckAndOutsideGroundProof="<<connected<<" attempts="<<g_boardingCheck.waits<<" privateWorldGrant=0 "<<g_boardingCheck.lastFailure;Record(event.str());
        ClearBoardingCheck();g_altNotice=connected?L"已降落，上下船通道已连接":L"梯口已接地，但原生上下船通道未连通，请反馈日志";
        FreeFlightNotice(g_altNotice);
    }
    void FinishLanding(Building* b)
    {
        if(NativeDeckCharacter::current) return;
        if(!g_landingRequest || !g_landingRequest->verified) throw std::runtime_error("landing completion proof lost");
        {
            NativeDeckCharacter::Guard guard(g_landingRequest->owner->mutex);NativePlatformMotion::TryLock physics;
            if(!physics.locked() || !ou->physics || !ou->physics->queuesAreClearMT()) return;
            if(!g_landingRequest->same(b,true) || !g_landingRequest->capture.unchanged())
                throw std::runtime_error("landing completion geometry changed");
        }
        if(g_landingRequest->plan.result==LandingGeometry::SAFE_MOORING)
        {
            SetMooringPose(b);ClearBoardingCheck();CancelAltitudeFlow();g_altAirborne=false;
            g_shipCommandMode=false;
            if(g_vehicleControl.active()) g_vehicleControl.nativeSelection(VehicleInteraction::PEOPLE);
            RefreshDriver();
            g_altNotice=L"已安全停泊；梯口未接通，可升空换点或调整高度";FreeFlightNotice(g_altNotice);
            Record("VEHICLE_LANDING_MOORED mainDeckSafe=1 stairNotCertified=1 privateNavigationRetained=1 ordinaryHandoff=0");return;
        }
        if(g_landingRequest->plan.entry>=g_landingRequest->deck.entries.size()) throw std::runtime_error("landing verified entry lost");
        const LandingGeometry::Entry& entry=g_landingRequest->deck.entries[g_landingRequest->plan.entry];const Vector shift=PositionOf(b)-g_landingRequest->start;
        BoardingCheck check;check.root=b->getHandle();check.uid=VehicleUID(b);check.position=PositionOf(b);check.rotation=b->getOrientation();
        check.inside=entry.inside+shift;check.outside=entry.outside+shift;
        double height=0;if(!g_landingRequest->capture.terrain.height(entry.outside,height)) throw std::runtime_error("landing outside ground proof lost");
        check.outside.y=height;check.pending=true;
        // Landing is an explicit ordinary-navigation handoff. Cruising/stopping
        // continues to retain private paths; no per-step rebuild was added.
        g_vehicleSelection.resume();StopDeckCharacter("landing reached verified stair entry; ordinary boarding handoff");
        SetMooringPose(b);g_boardingCheck=check;CancelAltitudeFlow();g_altAirborne=false;
        g_shipCommandMode=false;
        if(g_vehicleControl.active()) g_vehicleControl.nativeSelection(VehicleInteraction::PEOPLE);
        RefreshDriver();
        g_altNotice=L"梯口已接地，正在连接原生上下船通道";FreeFlightNotice(g_altNotice);
        Record("VEHICLE_LANDING_GROUNDED physicalGoalReached=1 ordinaryNavigationHandoff=1 publicBoardingPending=1");
    }
    bool VerifyLandingEntry(LandingRequest& request)
    {
        if(request.plan.result!=LandingGeometry::ACCEPTED || request.plan.entry>=request.deck.entries.size()) return false;
        const LandingGeometry::Entry& entry=request.deck.entries[request.plan.entry];const Vector points[4]={entry.point,entry.left,entry.right,entry.outside};
        for(int i=0;i<4;++i) { double height=0;bool wet=false;if(!GroundSurface(points[i],height,wet) || wet) return false; }
        Vector reference;if(!DeckReference(request.root.getBuilding(),reference)) return false;
        NativeDeckCharacter::Scope scope(*request.owner);std::vector<Vector> route;route.push_back(reference);route.push_back(entry.inside);
        return request.owner->deck.path(route,0,1).valid && request.owner->deck.path(route,1,0).valid;
    }
    const NativeTerrainQuery::Capture* LandingDescentPermit(Building* b,const Vector& delta,double yaw)
    {
        if(g_altPhase!=ALT_MOVING || !g_altLanding || g_altHeightRequest || !g_landingRequest || !g_landingRequest->verified ||
            !VehicleCollision::RisingOnly(delta*-1,yaw) || !g_landingRequest->same(b,true) ||
            fabs(g_altTarget-g_landingRequest->plan.rootY)>0.001 || b->pos.y>g_landingRequest->start.y+0.001 ||
            b->pos.y<g_altTarget-0.001 || b->pos.y+delta.y<g_altTarget-0.001 || !g_landingRequest->capture.unchanged()) return NULL;
        return &g_landingRequest->capture;
    }
    Vector LandingForecastMotion(Building* b,const Vector& motion)
    {
        Vector bounded=motion;
        if(b && g_altPhase==ALT_MOVING && g_altLanding && g_landingRequest && g_landingRequest->verified &&
            VehicleCollision::RisingOnly(motion*-1,0))
            bounded.y=(std::max)(motion.y,g_altTarget-b->pos.y);
        return bounded;
    }
