// SPDX-License-Identifier: GPL-3.0-or-later
    unsigned long g_collisionHardQueries=0,g_collisionSweeps=0,g_collisionShapes=0;
    double g_collisionMaxSeconds=0;
    unsigned long g_collisionNarrowTests=0,g_collisionProxyGeneration=0;
    DWORD g_collisionLiftStamp=0;
    VehicleCollision::Hits ProfileFlightOverlap(PhysicsInterface* physics,const VehicleCollision::Box& box,
        const NativePlatformMotion::Snapshot& own,NativeVehicleCollision::Candidates* out)
    {
        FlightTimer timer(g_flightCosts.overlap);
        LONGLONG classifyTicks=-1;
        VehicleCollision::BoundsPolicy& policy=g_flightCosts.boundsPolicy;
        VehicleCollision::Box expanded;
        unsigned int self=0;
        if(out && !out->count && own.lifetime && own.lifetime->clean() &&
            own.actors.size()<VehicleCollision::HIT_LIMIT && VehicleCollision::BoundsEnvelope(box,expanded) &&
            policy.attempt(NativeVehicleCollision::proxies.generation,g_interactionVoyage))
        {
            self=NativeVehicleCollision::SelfBounds(physics,expanded,own,classifyTicks,g_flightCosts.boundsEvidence);
            if(!self) { policy.fallback();++g_flightCosts.boundsFallback; }
        }
        VehicleCollision::Hits hits;
        if(self && policy.acceptSelf())
        {
            hits.self=hits.examined=self;
            ++g_flightCosts.boundsFast;
        }
        else
        {
            hits=NativeVehicleCollision::Overlap(physics,box,own,out,&classifyTicks);
            if(self) { policy.compare(self,hits);++g_flightCosts.boundsChecks; }
        }
        g_flightCosts.classify.add(classifyTicks);
        g_flightCosts.selfShapes+=hits.self;
        g_flightCosts.triggerShapes+=hits.triggers;
        g_flightCosts.otherShapes+=hits.examined-hits.self-hits.triggers;
        if(hits.incomplete) ++g_flightCosts.incompleteQueries;
        return hits;
    }
    struct CollisionTimer
    {
        LARGE_INTEGER start,frequency;
        CollisionTimer() { QueryPerformanceFrequency(&frequency);QueryPerformanceCounter(&start); }
        ~CollisionTimer()
        { LARGE_INTEGER end;QueryPerformanceCounter(&end);if(frequency.QuadPart>0) g_collisionMaxSeconds=(std::max)(g_collisionMaxSeconds,static_cast<double>(end.QuadPart-start.QuadPart)/frequency.QuadPart); }
    };
    bool CollisionEnvelopeLoaded(const VehicleCollision::Box& box)
    {
        if(!ou->zoneMgr || !VehicleCollision::Valid(box)) return false;
        const Vector low=box.center-box.half,high=box.center+box.half;
        ZoneMap* a=ou->zoneMgr->getZoneMap(Ogre::Vector3(static_cast<float>(low.x),0,static_cast<float>(low.z)));
        ZoneMap* b=ou->zoneMgr->getZoneMap(Ogre::Vector3(static_cast<float>(high.x),0,static_cast<float>(high.z)));
        if(!a || !b) return false;
        const int x0=(std::min)(a->coordinates.x,b->coordinates.x),x1=(std::max)(a->coordinates.x,b->coordinates.x);
        const int z0=(std::min)(a->coordinates.y,b->coordinates.y),z1=(std::max)(a->coordinates.y,b->coordinates.y);
        if((x1-x0+1)*(z1-z0+1)>static_cast<int>(VehicleStreaming::REQUEST_LIMIT)) return false;
        for(int x=x0;x<=x1;++x) for(int z=z0;z<=z1;++z)
        { ZoneMap* zone=ou->zoneMgr->getZoneMap(x,z);if(!zone || !zone->isLoadedMT()) return false; }
        return true;
    }
    // 0: use normal braking forecast,1: verified feasible climb,2: brake,3: seamless waypoint climb took over.
    bool TryRouteLift(Building* b,const NativePlatformMotion::Snapshot& own,
        const DeckCruise::Controller& previous,const VehicleCollision::Box& box,
        const std::vector<VehicleCollision::Box>& parts,const NativeVehicleCollision::Candidates& candidates,
        const VehicleCollision::Detail& hit,const Vector& delta,double radius,double yaw,bool forecast);
    int ForecastVehicleClimb(Building* b,const NativePlatformMotion::Snapshot& own,
        const DeckCruise::Controller& previous,const VehicleCollision::Box& box,
        const VehicleCollision::Box& raw,const std::vector<VehicleCollision::Box>& parts,const Vector& velocity,double radius,double yaw)
    {
        // User descent/altitude plans and turning have priority. Predicting a
        // straight path must never silently authorize a curved path.
        if(g_altPhase!=ALT_IDLE || (g_freeFlight.altitudeActive() && !g_avoidanceClimb) ||
            (g_terrainFollowEnabled && g_freeFlight.mode()==DeckDrive::DESTINATION && g_terrainFollowAction==VehicleTerrainFollow::CLIMB) ||
            velocity.y<0 || fabs(yaw)>1e-10 || fabs(g_yaw.rate())>1e-5) return 0;
        const double cap=(std::max)(g_driveSpeed,g_freeFlight.horizontalSpeed());
        const double remaining=g_freeFlight.mode()==DeckDrive::DESTINATION?
            DeckCruise::Length(Vector(g_freeFlight.goal().x-b->pos.x,0,g_freeFlight.goal().z-b->pos.z)):-1;
        const Vector motion=VehicleAvoidance::Lookahead(velocity,cap,remaining);
        if(motion.dot(motion)<0.01) return 0;
        const VehicleCollision::Box search=VehicleAvoidance::SearchBox(raw,motion);
        // The normal braking guard still operates if distant prediction data
        // is not resident. Never interpret unloaded space as a safe climb.
        if(!CollisionEnvelopeLoaded(search)) return 0;
        NativeVehicleCollision::Candidates candidates;
        const VehicleCollision::Hits gathered=ProfileFlightOverlap(ou->physics,search,own,&candidates);
        NativeTerrainQuery::ForecastQuery query(ou->physics,candidates);VehicleAvoidance::Plan plan;
        if(gathered.incomplete) plan.action=VehicleAvoidance::STOP_UNKNOWN;
        else plan=VehicleAvoidance::Predict(&parts[0],static_cast<unsigned int>(parts.size()),motion,cap,candidates.count,query);
        g_collisionNarrowTests+=query.tests();++g_collisionSweeps;g_collisionShapes+=gathered.examined;
        if(plan.action==VehicleAvoidance::CLEAR) return 0;
        if(plan.action==VehicleAvoidance::CLIMB)
        {
            const double target=b->pos.y+plan.rise;
            if(!g_avoidanceClimb || target>g_avoidanceTarget+0.1)
            {
                if(!g_freeFlight.setAltitude(PositionOf(b),target,DeckCruise::LIFT_SPEED,false)) plan.action=VehicleAvoidance::STOP_UNKNOWN;
                else
                {
                    g_avoidanceClimb=true;g_avoidanceTarget=target;g_collisionNotice=L"前方低障碍：正在自动爬升，通过后保持高度";
                    std::ostringstream event;event<<"VEHICLE_CLIMB_BEGIN rise="<<plan.rise<<" rootTarget="<<target<<" availableSeconds="<<plan.arrivalSeconds
                        <<" rate="<<DeckCruise::LIFT_SPEED<<" calls="<<query.tests()<<" automaticDescent=0 hardGuardEveryStep=1";Record(event.str());
                }
            }
            if(plan.action==VehicleAvoidance::CLIMB) return 1;
        }
        // When waypoint flying encounters a tall or late obstacle, transition
        // cleanly into a vertical route-lift while preserving the waypoint.
        if(g_freeFlight.mode()==DeckDrive::DESTINATION &&
           (plan.action==VehicleAvoidance::STOP_HIGH || plan.action==VehicleAvoidance::STOP_LATE))
        {
            if(plan.part<parts.size() && plan.candidate<candidates.count)
            {
                VehicleCollision::Detail synth;
                synth.blocked=true;
                synth.part=plan.part;
                synth.candidate=plan.candidate;
                if(TryRouteLift(b,own,previous,box,parts,candidates,synth,motion,radius,0,true))
                    return 3;
            }
            return 0;
        }
        if(g_freeFlight.mode()==DeckDrive::DESTINATION &&
           (plan.action==VehicleAvoidance::STOP_UNKNOWN && !gathered.incomplete && query.incomplete())) return 0;
        g_avoidanceClimb=false;g_freeFlight.brake();g_yaw.brake();g_driveAxes=Vector();g_manualHelmGear=0;g_drivePointInput.block();
        g_canyonEscapeReverseUntil=GetTickCount()+15000UL;
        switch(plan.action)
        {
        case VehicleAvoidance::STOP_HIGH:g_collisionNotice=L"前方障碍过高：已刹车，请改变航线或手动升高";break;
        case VehicleAvoidance::STOP_LATE:g_collisionNotice=L"爬升时间不足：已刹车，请先升高再航行";break;
        case VehicleAvoidance::STOP_ROOF:g_collisionNotice=L"上方爬升空间受阻：已刹车";break;
        default:g_collisionNotice=L"前方避障信息不完整：已刹车";break;
        }
        if(plan.candidate<candidates.count && plan.part<parts.size())
        {
            VehicleCollision::Box obstacle;const bool known=query.bounds(plan.candidate,obstacle);
            const unsigned int type=query.type(plan.candidate),group=query.group(plan.candidate);
            std::ostringstream detail;detail<<"VEHICLE_CLIMB_BLOCKER candidate="<<plan.candidate<<" part="<<plan.part
                <<" type="<<type<<" group="<<group<<" boundsKnown="<<known<<" predictedContact="<<plan.firstFraction
                <<" partBottom="<<parts[plan.part].center.y-parts[plan.part].half.y;
            if(known) detail<<" obstacleCenter=("<<obstacle.center.x<<','<<obstacle.center.y<<','<<obstacle.center.z
                <<") obstacleHalf=("<<obstacle.half.x<<','<<obstacle.half.y<<','<<obstacle.half.z<<')';
            Record(detail.str());
        }
        FreeFlightNotice(g_collisionNotice);std::ostringstream event;
        event<<"VEHICLE_CLIMB_BRAKE reason="<<plan.action<<" rise="<<plan.rise<<" availableSeconds="<<plan.arrivalSeconds
            <<" calls="<<query.tests()<<" candidates="<<candidates.count<<" noForcedClimb=1";Record(event.str());return 2;
    }
    // Called under the same world lock as the hard check. A successful
    // recovery rejects the entire pending transform, including any yaw.
    bool TryRouteLift(Building* b,const NativePlatformMotion::Snapshot& own,
        const DeckCruise::Controller& previous,const VehicleCollision::Box& box,
        const std::vector<VehicleCollision::Box>& parts,const NativeVehicleCollision::Candidates& candidates,
        const VehicleCollision::Detail& hit,const Vector& delta,double radius,double yaw,bool forecast)
    {
        if(!hit.blocked || hit.incomplete || hit.part>=parts.size() || hit.candidate>=candidates.count ||
            previous.mode()!=DeckDrive::DESTINATION || previous.evading() || previous.braking() ||
            g_altPhase!=ALT_IDLE || StationLocked()) return false;
        NativeVehicleCollision::Narrow probe(ou->physics,candidates);
        double rise=VehicleAvoidance::LocalRise(parts[hit.part],delta,yaw,radius,hit.candidate,probe);
        g_collisionNarrowTests+=probe.tests();
        VehicleCollision::Box obs;
        if(!probe.incomplete() && probe.bounds(hit.candidate,obs))
        {
            const double obsTop=obs.center.y+obs.half.y;
            const double partBottom=parts[hit.part].center.y-parts[hit.part].half.y;
            double exactRise=obsTop-partBottom+28.0;
            if(TemplateID(b)=="100005-FloatingBaseMovementLab.mod")
            {
                const double bellyBottom=b->pos.y+VehicleAltitude::SKY_BELLY_OFFSET;
                exactRise=(std::max)(exactRise,obsTop-bellyBottom+24.0);
            }
            if(exactRise>rise && exactRise<=480.0)
            {
                const Vector upExact(0,exactRise,0);
                const VehicleCollision::Box pathExact=VehicleCollision::Swept(box,upExact,0,0);
                if(CollisionEnvelopeLoaded(pathExact))
                {
                    NativeVehicleCollision::Candidates aboveExact;
                    const VehicleCollision::Hits checkExact=ProfileFlightOverlap(ou->physics,pathExact,own,&aboveExact);
                    if(!checkExact.incomplete)
                    {
                        NativeVehicleCollision::Narrow vertExact(ou->physics,aboveExact);
                        const VehicleCollision::Detail roofExact=VehicleCollision::Refine(&parts[0],static_cast<unsigned int>(parts.size()),
                            PositionOf(b),upExact,0,aboveExact.count,false,vertExact);
                        if(roofExact.clear()) rise=exactRise;
                    }
                }
            }
        }
        if(rise<=0) return false;
        if(rise<60.0)
        {
            const Vector up60(0,60.0,0);
            const VehicleCollision::Box path60=VehicleCollision::Swept(box,up60,0,0);
            if(CollisionEnvelopeLoaded(path60))
            {
                NativeVehicleCollision::Candidates above60;
                const VehicleCollision::Hits check60=ProfileFlightOverlap(ou->physics,path60,own,&above60);
                if(!check60.incomplete)
                {
                    NativeVehicleCollision::Narrow vertical60(ou->physics,above60);
                    const VehicleCollision::Detail roof60=VehicleCollision::Refine(&parts[0],static_cast<unsigned int>(parts.size()),
                        PositionOf(b),up60,0,above60.count,false,vertical60);
                    if(roof60.clear()) rise=60.0;
                }
            }
        }
        const DWORD burstNow=GetTickCount();
        const int nextBurst=(g_routeLiftBurstStamp && static_cast<DWORD>(burstNow-g_routeLiftBurstStamp)<=12000UL)?(g_routeLiftBurstCount+1):1;
        if(nextBurst>=2)
        {
            double peakTerrain=0.0;
            if(SurroundingPeakTerrain(b,peakTerrain))
            {
                const double hullBottomOffset=(TemplateID(b)=="100005-FloatingBaseMovementLab.mod")?VehicleAltitude::SKY_BELLY_OFFSET:0.0;
                const double escRise=VehicleAvoidance::ComputeVerticalEscapeRise(b->pos.y,peakTerrain,hullBottomOffset,rise,95.0,480.0);
                if(escRise>rise)
                {
                    const Vector upEsc(0,escRise,0);
                    const VehicleCollision::Box pathEsc=VehicleCollision::Swept(box,upEsc,0,0);
                    if(CollisionEnvelopeLoaded(pathEsc))
                    {
                        NativeVehicleCollision::Candidates aboveEsc;
                        const VehicleCollision::Hits checkEsc=ProfileFlightOverlap(ou->physics,pathEsc,own,&aboveEsc);
                        if(!checkEsc.incomplete)
                        {
                            NativeVehicleCollision::Narrow vertEsc(ou->physics,aboveEsc);
                            const VehicleCollision::Detail roofEsc=VehicleCollision::Refine(&parts[0],static_cast<unsigned int>(parts.size()),
                                PositionOf(b),upEsc,0,aboveEsc.count,false,vertEsc);
                            if(roofEsc.clear()) rise=escRise;
                        }
                    }
                }
            }
        }
        const Vector up(0,rise,0);
        const VehicleCollision::Box path=VehicleCollision::Swept(box,up,0,0);
        if(!CollisionEnvelopeLoaded(path)) return false;
        NativeVehicleCollision::Candidates above;
        const VehicleCollision::Hits check=ProfileFlightOverlap(ou->physics,path,own,&above);
        ++g_collisionSweeps;g_collisionShapes+=check.examined;
        if(check.incomplete) return false;
        NativeVehicleCollision::Narrow vertical(ou->physics,above);
        const VehicleCollision::Detail roof=VehicleCollision::Refine(&parts[0],static_cast<unsigned int>(parts.size()),
            PositionOf(b),up,0,above.count,false,vertical);
        g_collisionNarrowTests+=roof.tests;
        if(!roof.clear()) return false;
        DeckCruise::Controller recovery=previous;
        if(!recovery.escape(PositionOf(b),rise,2*radius+DeckCruise::Length(delta)+120.0)) return false;
        g_routeLiftBurstStamp=burstNow;g_routeLiftBurstCount=nextBurst;
        ResetTerrainFollowRuntime(false);g_terrainFollowDescentCooldown=8.0f;g_canyonClimbHoldTimer=(std::max)(g_canyonClimbHoldTimer,18.0f);g_canyonEscapeReverseUntil=burstNow+15000UL;recovery.setSpeed(g_driveSpeed);
        g_freeFlight=recovery;g_yaw.stop();g_avoidanceClimb=true;g_avoidanceTarget=g_freeFlight.altitudeGoal();
        g_collisionForecastStamp=0;g_collisionForecastFrame=0;g_collisionNotice=L"前方有障碍，正自动抬高越障，随后继续原航线";
        FreeFlightNotice(g_collisionNotice);
        std::ostringstream ev;ev<<"VEHICLE_ROUTE_LIFT rise="<<rise<<" forecast="<<forecast<<" part="<<hit.part
            <<" burst="<<nextBurst<<" targetY="<<g_avoidanceTarget<<" goalXZ="<<previous.goal().x<<','<<previous.goal().z;
        Record(ev.str());return true;
    }

    void DescribeFixture(std::ostringstream& event,const DeferredFlightPhysicsState& fixtures,size_t live,size_t part)
    {
        if(part<live || part-live>=fixtures.hull.individual.size()) return;
        const DeckFixtureHull::Fixture& f=fixtures.hull.individual[part-live];
        event<<" fixture="<<f.index<<':'<<f.serial<<" grouped="<<(f.serial==0 && f.index==0);
    }

    bool CheckVehicleCollision(Building* b,const NativePlatformMotion::Snapshot& own,
        const Vector& delta,double radius,double yaw,const DeckCruise::Controller& previous)
    {
        const Vector velocity=previous.velocity();
        CollisionTimer measured;
        const Ogre::Aabb bounds=b->getAABB();
        VehicleCollision::Box raw;raw.center=Vector(bounds.mCenter.x,bounds.mCenter.y,bounds.mCenter.z);
        raw.half=Vector(bounds.mHalfSize.x,bounds.mHalfSize.y,bounds.mHalfSize.z);
        if(!NativeVehicleCollision::ready || !VehicleCollision::Valid(raw))
            throw std::runtime_error("collision protection unavailable; no unsafe movement allowed");
        if(TemplateID(b)=="100005-FloatingBaseMovementLab.mod")
        {
            const double rawTop=raw.center.y+raw.half.y;
            const double clampedMinY=DeckChildMotion::ClampSkyFortressBroadphaseMinY(raw.center.y-raw.half.y,b->pos.y);
            if(rawTop>clampedMinY)
            {
                raw.center.y=0.5*(rawTop+clampedMinY);
                raw.half.y=0.5*(rawTop-clampedMinY);
            }
        }
        NativeVehicleCollision::proxies.update(b,own,TemplateID(b)=="100005-FloatingBaseMovementLab.mod");
        const std::vector<VehicleCollision::Box>& live=NativeVehicleCollision::proxies.current;
        DeferredFlightPhysicsState& fixtures=g_deferredFlight;
        if(!fixtures.current(b))
        { g_freeStepQueueBusy=true;return false; }
        const double angle=fixtures.active?LocalHeading(b->getOrientation()*fixtures.capturedShipRot.Inverse()):0;
        const std::vector<VehicleCollision::Box>& clusters=fixtures.active?
            fixtures.hull.project(live,NativeVehicleCollision::proxies.generation,PositionOf(b),angle):live;
        for(size_t i=0;i<clusters.size();++i) VehicleCollision::IncludePart(raw,clusters[i]);
        const Vector offset=raw.center-PositionOf(b);
        const double rx=fabs(offset.x)+raw.half.x,rz=fabs(offset.z)+raw.half.z;
        radius=(std::max)(radius,sqrt(rx*rx+rz*rz));
        const VehicleCollision::Box box=VehicleCollision::Protected(raw);
        const VehicleCollision::Box swept=VehicleCollision::Swept(box,delta,radius+VehicleCollision::SKIN*1.4142135624,yaw);
        const DWORD now=GetTickCount();
        const bool forecastDue=VehicleCollision::ForecastDue(g_freeFlight.braking(),
            g_crewFrameId,g_collisionForecastFrame,now,g_collisionForecastStamp,g_gameMultiplier);
        Vector planned=forecastDue?LandingForecastMotion(b,VehicleCollision::BrakingMotion(velocity,
            DeckCruise::EffectiveBraking(radius))):Vector();
        const bool descending=g_altPhase==ALT_MOVING && VehicleCollision::RisingOnly(delta*-1,yaw) && g_altTarget<b->pos.y;
        if(descending && forecastDue)
            planned=VehicleCollision::DescentForecast(planned,delta,yaw,b->pos.y-g_altTarget);
        if(forecastDue && g_altPhase==ALT_MOVING && g_altTarget>b->pos.y &&
            VehicleCollision::RisingOnly(planned,0) && VehicleCollision::RisingOnly(delta,yaw))
            planned.y=(std::min)(planned.y,g_altTarget-b->pos.y);
        VehicleCollision::Box united;
        bool share=planned.dot(planned)>0.01 && VehicleCollision::UnionForForecast(swept,
            VehicleCollision::Swept(box,planned,0,0),united) && CollisionEnvelopeLoaded(united);
        NativeVehicleCollision::Candidates hardCandidates;
        VehicleCollision::Hits hard=ProfileFlightOverlap(ou->physics,share?united:swept,own,&hardCandidates);
        // Re-query the original envelope on crowded or incomplete results.
        // All candidate addresses expire at the end of this locked substep.
        if(share && (hard.incomplete || hardCandidates.count>4))
        {
            hardCandidates.shapes.clear();hardCandidates.count=0;share=false;
            hard=ProfileFlightOverlap(ou->physics,swept,own,&hardCandidates);
        }
        // Only project detailed fixtures if there is a candidate or a forecast.
        const bool needParts=hardCandidates.count!=0 || forecastDue;
        const std::vector<VehicleCollision::Box>& parts=fixtures.active && needParts?
            fixtures.hull.narrow(live,PositionOf(b),angle):live;
        if(needParts && g_collisionProxyGeneration!=NativeVehicleCollision::proxies.generation)
        {
            g_collisionProxyGeneration=NativeVehicleCollision::proxies.generation;
            std::ostringstream event;event<<"VEHICLE_COLLISION_HULL components="<<parts.size()<<" exposed="<<(parts.size()-live.size())
                <<" clusters="<<(clusters.size()-live.size())<<" geometryCached=1 localRigidOBB=1 halfXZ="<<parts[0].half.x<<','<<parts[0].half.z;Record(event.str());
        }
        NativeTerrainQuery::LandingQuery hardQuery(ou->physics,hardCandidates,LandingDescentPermit(b,delta,yaw),FlightTerrainPermit(b,delta,yaw));
        VehicleCollision::Detail detail;
        if(hard.incomplete) detail.incomplete=true;
        else detail=VehicleCollision::Refine(&parts[0],static_cast<unsigned int>(parts.size()),PositionOf(b),delta,yaw,hardCandidates.count,false,hardQuery);
        g_collisionNarrowTests+=detail.tests;
        if(detail.released && detail.clear() && static_cast<DWORD>(GetTickCount()-g_collisionLiftStamp)>500)
        {
            g_collisionLiftStamp=GetTickCount();std::ostringstream event;
            event<<"VEHICLE_COLLISION_LIFT_RELEASE contacts="<<detail.released<<" components="<<parts.size()<<" currentContactOnly=1 rising="<<VehicleCollision::RisingOnly(delta,yaw);Record(event.str());
        }
        ++g_collisionHardQueries;g_collisionShapes+=hard.examined;
        if(!detail.clear())
        {
            bool hitTerrain=false;
            if(TryRouteLift(b,own,previous,box,parts,hardCandidates,detail,delta,radius,yaw,false)) return false;
            if(detail.blocked && detail.candidate<hardCandidates.count)
            {
                VehicleCollision::Box obstacle;const bool known=hardQuery.bounds(detail.candidate,obstacle);
                hitTerrain=hardQuery.terrain(detail.candidate);
                std::ostringstream obstacleEvent;obstacleEvent<<"VEHICLE_COLLISION_BLOCKER type="<<hardQuery.type(detail.candidate)
                    <<" group="<<hardQuery.group(detail.candidate)<<" terrainVerified="<<hitTerrain<<" boundsKnown="<<known;
                if(known) obstacleEvent<<" center=("<<obstacle.center.x<<','<<obstacle.center.y<<','<<obstacle.center.z<<") half=("<<obstacle.half.x<<','<<obstacle.half.y<<','<<obstacle.half.z<<')';
                Record(obstacleEvent.str());
            }
            // FinishFreeFlight releases both the hull and candidate storage.
            std::ostringstream event;event<<"VEHICLE_COLLISION_STOP incomplete="<<detail.incomplete<<" hits="<<hard.examined
                <<" self="<<hard.self<<" triggers="<<hard.triggers<<" delta=("<<delta.x<<','<<delta.y<<','<<delta.z
                <<") yaw="<<yaw<<" components="<<parts.size()<<" narrowTests="<<detail.tests;
            if(detail.blocked && detail.part<parts.size())
            {
                const VehicleCollision::Box& part=parts[detail.part];
                event<<" blockedPart="<<detail.part<<" blockedYaw="<<part.yaw<<" blockedCenter=("<<part.center.x<<','<<part.center.y<<','<<part.center.z
                    <<") blockedHalf=("<<part.half.x<<','<<part.half.y<<','<<part.half.z<<')';
                DescribeFixture(event,fixtures,live.size(),detail.part);
            }
            event<<" preCommit=1 passengersRetained=1";Record(event.str());
            FinishFreeFlight(detail.incomplete?"collision query hit budget incomplete":"solid obstacle in swept hull envelope");
            g_canyonEscapeReverseUntil=GetTickCount()+15000UL;
            g_drivePointInput.block();g_collisionNotice=detail.incomplete?L"碰撞保护：查询不完整，已停航":(hitTerrain?L"贴地或前方地形阻挡：请先点击【升空】或升高后再航行":L"碰撞保护：船体或甲板上方有障碍，已停航");
            FreeFlightNotice(g_collisionNotice+L"；可重新发出倒退、升降或其他方向指令。");
            return false;
        }
        // The entire lift was prechecked. The live hard guard above still
        // runs on every slice. Do not extrapolate past the vertical target.
        if(previous.evading()) return true;
        // Forecast at most10Hz simulation time; reaction allowance covers the gap.
        // Hard checks above are never cached and remain active during braking.
        if(forecastDue)
        {
            g_collisionForecastStamp=now;
            g_collisionForecastFrame=g_crewFrameId;
            const int climb=ForecastVehicleClimb(b,own,previous,box,raw,parts,velocity,radius,yaw);
            if(climb==3) return false;
            if(climb) return true;
            const Vector motion=planned;
            if(motion.dot(motion)>0.01)
            {
                const Ogre::Vector3 check= b->pos+Ogre::Vector3(static_cast<float>(motion.x),static_cast<float>(motion.y),static_cast<float>(motion.z));
                const DeckCruise::RegionState region=DeckRegionState(b,check,radius);
                if(region!=DeckCruise::RegionReady)
                {
                    // Nothing has moved yet. Discard the speculative integration,
                    // including yaw, and keep only an existing waypoint command.
                    DeckCruise::Controller hold=previous;
                    if(g_altPhase==ALT_IDLE && hold.waitForRegion(region,Vector(check.x,check.y,check.z),radius))
                    {
                        g_freeFlight=hold;g_yaw.stop();g_streamStamp=0;
                        g_collisionForecastStamp=0;g_collisionForecastFrame=0;
                        std::ostringstream wait;
                        wait<<"VEHICLE_CORRIDOR_WAIT reason="<<DeckCruise::RegionReason(region)
                            <<" check="<<check<<" radius="<<radius<<" target=("<<hold.goal().x<<','<<hold.goal().z
                            <<") committed=0";
                        Record(wait.str());return false;
                    }
                    // Manual driving, invalid geometry and out-of-map requests
                    // must not leave an automatic restart pending.
                    g_freeFlight.brake();g_yaw.brake();g_driveAxes=Vector();g_drivePointInput.block();
                    g_collisionNotice=L"碰撞保护：制动范围尚未加载，正在刹车";
                    Record(std::string("VEHICLE_COLLISION_BRAKE reason=braking_corridor_unloaded detail=")+DeckCruise::RegionReason(region));
                }
                else
                {
                    NativeVehicleCollision::Candidates aheadCandidates;
                    // Broad phase needs identities, not possibly undefined
                    // initial-contact sweep fractions. The swept volume is a
                    // superset; each candidate still receives per-part tests.
                    const bool reuse=share;
                    VehicleCollision::Hits ahead;
                    if(reuse) { ahead=hard;aheadCandidates=hardCandidates;++g_flightCosts.sharedForecasts; }
                    else ahead=ProfileFlightOverlap(ou->physics,VehicleCollision::Swept(box,motion,0,0),own,&aheadCandidates);
                    NativeTerrainQuery::LandingQuery aheadQuery(ou->physics,aheadCandidates,LandingDescentPermit(b,motion,0),FlightTerrainForecastPermit(b,motion));VehicleCollision::Detail forecast;
                    if(ahead.incomplete) forecast.incomplete=true;
                    else forecast=VehicleCollision::Refine(&parts[0],static_cast<unsigned int>(parts.size()),PositionOf(b),motion,0,aheadCandidates.count,true,aheadQuery);
                    g_collisionNarrowTests+=forecast.tests;
                    ++g_collisionSweeps;if(!reuse) g_collisionShapes+=ahead.examined;
                    if(!forecast.clear())
                    {
                        if(TryRouteLift(b,own,previous,box,parts,aheadCandidates,forecast,motion,radius,0,true)) return false;
                        g_freeFlight.brake();g_yaw.brake();g_driveAxes=Vector();g_manualHelmGear=0;g_drivePointInput.block();
                        g_canyonEscapeReverseUntil=GetTickCount()+15000UL;
                        g_collisionNotice=forecast.incomplete?L"碰撞保护：前方查询不完整，正在刹车":L"碰撞保护：前方有障碍，正在刹车";
                        FreeFlightNotice(g_collisionNotice);
                        std::ostringstream event;event<<"VEHICLE_COLLISION_BRAKE hits="<<ahead.examined<<" self="<<ahead.self
                            <<" incomplete="<<forecast.incomplete<<" components="<<parts.size()<<" blockedPart="<<forecast.part<<" narrowTests="<<forecast.tests<<" speed="<<DeckCruise::Length(velocity)
                            <<" lookahead="<<DeckCruise::Length(motion)<<" descending="<<descending;
                        if(forecast.blocked && forecast.candidate<aheadCandidates.count && forecast.part<parts.size())
                        {
                            DescribeFixture(event,fixtures,live.size(),forecast.part);
                            VehicleCollision::Box obs;
                            if(aheadQuery.bounds(forecast.candidate,obs))
                                event<<" type="<<aheadQuery.type(forecast.candidate)<<" group="<<aheadQuery.group(forecast.candidate)
                                    <<" center=("<<obs.center.x<<','<<obs.center.y<<','<<obs.center.z<<") half=("<<obs.half.x<<','<<obs.half.y<<','<<obs.half.z<<')';
                        }
                        Record(event.str());
                    }
                }
            }
        }
        return true;
    }
