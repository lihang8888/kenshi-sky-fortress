// SPDX-License-Identifier: GPL-3.0-or-later
// Included inside DeckWorkTrace. Only the main thread touches the child
// cache and projects stations. The planner gets immutable keys and faces.
typedef DeckWork::Assignments<TargetKey> Jobs;
struct Layout
{
    typedef std::map<TargetKey,DeckWorkRoute::Approaches> Faces;
    Faces faces;
    DeckWorkRoute::WorkAreas areas;
    DWORD scanned;
    boost::weak_ptr<NativeDeckCharacter::SharedDeck> deck;
    TargetKey host;
    LONG physical,usage;
    int section;
    bool current(const NativeDeckCharacter::Context& member) const
    {
        return deck.lock()==member.shared && host==TargetKey(member.platform) &&
            physical==InterlockedCompareExchange(&g_deckChildPhysicalEpoch,0,0) &&
            usage==InterlockedCompareExchange(&g_usageNodeCacheEpoch,0,0);
    }
};
typedef boost::shared_ptr<const Layout> Snapshot;
static NativePlatformMotion::Gate layoutGate;
static Snapshot published;
static Snapshot snapshot()
{
    NativeDeckCharacter::Guard lock(layoutGate.mutex);
    return published;
}
static void publish(const Snapshot& next)
{
    NativeDeckCharacter::Guard lock(layoutGate.mutex);
    published=next;
}
static bool fortified(Building* b)
{
    const BuildingClassType cls=b->getBuildingClass();
    const BuildingFunction kind=b->getSpecialFunction();
    return cls==BCTYPE_WALL || cls==BCTYPE_GATEWAY || kind==BF_WALL || kind==BF_GATE;
}
struct Site
{
    TargetKey id;
    DeckWorkRoute::Station points;
    DeckWorkRoute::StationSource source;
    Site(Building* b):id(b->getHandle()),points(PositionOf(b),DeckLocalMotion::load(&b->positionMarker)),
        source(DeckWorkRoute::MISSING_FACE) {}
    void collect(Building* b,intptr_t base)
    {
        const unsigned int count=b->usageNodes.count;
        if(!g_usagePoseReady || !count || count>128 || count>b->usageNodes.maxSize ||
           !b->usageNodes.stuff || !ReadableSpan(b->usageNodes.stuff,count*sizeof(UsageNode*))) return;
        for(unsigned int i=0;i<count;++i)
        {
            UsageNode* node=b->usageNodes.stuff[i];
            if(!node || !ReadableSpan(node,0x1B0) || NativeDeckProbe::At<intptr_t>(node,0)!=base+0x16C4B78 ||
               !(TargetKey(NativeDeckProbe::At<hand>(node,0xD0))==id)) continue;
            DeckChildMotion::UsageNodeState data;
            if(!DeckChildMotion::CaptureUsageNode(node,data)) continue;
            const Vector p(data.position[0],data.position[1],data.position[2]);
            if(DeckWork::onStationFloor(points.origin,p)) points.nodes.push_back(p);
        }
    }
};
static void refresh(const DeckContext& owner)
{
    static DWORD checked=0;
    static boost::weak_ptr<NativeDeckCharacter::SharedDeck> previous;
    const DWORD now=GetTickCount();
    const Snapshot old=snapshot();
    if(!owner || !owner->shared || !owner->liveShiftVerified || owner->shared->faceComponents.empty() ||
       g_independent.busy() || ou->player->isBuildMode() || !(TargetKey(owner->platform)==TargetKey(g_target)))
    {
        if(old) publish(Snapshot());
        return;
    }
    // Streaming can change the global physical epoch every frame. An old
    // snapshot is inert on the AI thread until the next bounded refresh.
    if(previous.lock()==owner->shared && DWORD(now-checked)<500) return;
    previous=owner->shared;checked=now;
    Building* host=owner->platform.getBuilding();
    if(!OwnVehicle(host) || !host->isPhysical() || fortified(host) ||
       TemplateID(host)!="100005-FloatingBaseMovementLab.mod" ||
       !owner->sameRotation(host->getOrientation()) ||
       !DeckCharacterPolicy::SamePlatformPose(owner->platformPosition,PositionOf(host)))
    { publish(Snapshot());return; }

    const LONG physical=InterlockedCompareExchange(&g_deckChildPhysicalEpoch,0,0);
    const LONG usage=InterlockedCompareExchange(&g_usageNodeCacheEpoch,0,0);
    std::vector<Building*> completed;
    CollectCompletedDeckNavBuildings(host,owner->api.base,completed);
    if(completed.empty() || !owner->shared->workLayoutVerified ||
       ComputeDeckNavChildFingerprint(host,completed)!=owner->shared->navChildFingerprint)
    { publish(Snapshot());return; }
    const std::vector<int>& parts=owner->shared->faceComponents;
    const int primary=owner->shared->primaryComponent;
    const int section=owner->deck.runtimeIndex();
    if(primary<0 || section<0 || section>=1023) { publish(Snapshot());return; }
    // Only search for the main deck and occupied components. A new crew
    // area invalidates the cache even without a building/physics change.
    DeckWorkRoute::WorkAreas areas;
    DeckWorkRoute::addArea(areas,primary);
    const DeckMembers crew=NativeDeckCharacter::registry.all();
    for(size_t i=0;i<crew.size();++i)
    {
        if(!crew[i] || crew[i]->shared!=owner->shared) continue;
        HavokCharacter* h=crew[i]->character;
        if(!h || !ReadableSpan(h,sizeof(*h))) continue;
        const unsigned int feet=h->currentFace;
        if(DeckWork::workFaces(parts,section,feet,feet))
            DeckWorkRoute::addArea(areas,DeckCharacterPolicy::FaceKeyComponent(parts,feet));
    }
    std::sort(areas.begin(),areas.end());
    // Re-read interaction points on the child-cache cadence as well. Mods
    // can update a marker without changing the building's physical shape.
    if(old && old->current(*owner) && old->section==section && old->areas==areas &&
       DWORD(now-old->scanned)<4000) return;

    boost::shared_ptr<Layout> next(new Layout);
    next->host=TargetKey(owner->platform);
    next->deck=owner->shared; next->physical=physical; next->usage=usage;
    next->section=section;next->areas=areas;next->scanned=now;
    std::vector<Site> sites;
    sites.reserve(completed.size());
    size_t buildings=0;
    for(size_t i=0;i<completed.size();++i)
    {
        Building* b=completed[i];
        if(!b || fortified(b)) { publish(Snapshot());return; }
        if(!b->isPhysical() || b->imADoor || b->isDoor() || SafeBuildingFaction(b)!=ou->player->getFaction()) continue;
        const hand& h=b->getHandle();
        if(h.type!=BUILDING || !h.index || !h.container) continue;
        ++buildings;
        // Only approved stations enter the map. An invalid face now means
        // projection failed, not that this was a bed, wall or unrelated prop.
        const BuildingFunction kind=b->getSpecialFunction();
        const BuildingClassType cls=b->getBuildingClass();
        if((kind==BF_MINE || kind==BF_RESOURCE_STORAGE || kind==BF_REFINERY || kind==BF_GENERATOR ||
            kind==BF_CRAFTING || kind==BF_GENERAL_STORAGE || kind==BF_RAIN_COLLECTOR ||
            cls==BCTYPE_STORAGE || cls==BCTYPE_PRODUCTION || cls==BCTYPE_CRAFTING || cls==BCTYPE_FARM) &&
            b->getFunctionStuff())
        {
            sites.push_back(Site(b));
            sites.back().collect(b,owner->api.base);
        }
    }
    unsigned int counts[DeckWorkRoute::SAME_FLOOR+1]={0};
    size_t partial=0;
    {
        NativeDeckCharacter::Guard lock(owner->mutex);
        for(size_t i=0;i<sites.size();++i)
        {
            Site& site=sites[i];
            DeckWorkRoute::Approaches& found=next->faces[site.id];
            site.points.project(owner->deck,parts,areas,found);
            const DeckWorkRoute::Approach* main=found.find(primary);
            if(main) site.source=main->source;
            if(!found.points.empty() && !found.covers(areas)) ++partial;
            ++counts[site.source];
        }
    }
    if(!next->current(*owner)) { publish(Snapshot());return; }
    publish(next);
    static DWORD lastLog=0;
    if(old && lastLog && DWORD(now-lastLog)<10000) return;
    lastLog=now;
    std::ostringstream ev;
    ev<<"DECK_WORK_STATIONS buildings="<<buildings<<" candidates="<<sites.size()
      <<" projected="<<sites.size()-counts[DeckWorkRoute::MISSING_FACE]<<" section="<<next->section
      <<" primary="<<primary<<" areas="<<areas.size()<<" partial="<<partial
      <<" usage="<<counts[DeckWorkRoute::USAGE_POINT]<<" marker="<<counts[DeckWorkRoute::POSITION_MARKER]
      <<" origin="<<counts[DeckWorkRoute::BUILDING_ORIGIN]<<" sameFloor="<<counts[DeckWorkRoute::SAME_FLOOR]
      <<" missing="<<counts[DeckWorkRoute::MISSING_FACE];
    Record(ev.str());
    for(size_t i=0;i<sites.size();++i)
    {
        const Site& s=sites[i];
        const DeckWorkRoute::Approaches& found=next->faces.find(s.id)->second;
        const DeckWorkRoute::Approach* main=found.find(primary);
        if(main && main->source!=DeckWorkRoute::SAME_FLOOR && found.covers(areas)) continue;
        std::ostringstream detail;
        detail<<"DECK_WORK_STATION target="<<s.id.values[3]<<':'<<s.id.values[4]
              <<" source="<<(!main?"missing":(main->source==DeckWorkRoute::SAME_FLOOR?"sameFloor":"partial"))
              <<" nodes="<<s.points.nodes.size()<<" face="<<(main?main->face:~0U)
              <<" approaches="<<found.points.size();
        Record(detail.str());
    }
}

static bool assigned(const lektor<Tasker*>& tasks,const Layout& layout,Jobs& jobs,unsigned int& total)
{
    if(!tasks.count) return true;
    if(tasks.count>Jobs::LIMIT-total || tasks.count>tasks.maxSize || !tasks.stuff ||
       !ReadableSpan(tasks.stuff,tasks.count*sizeof(Tasker*))) return false;
    total+=tasks.count;
    for(unsigned int i=0;i<tasks.count;++i)
    {
        const Tasker* t=tasks.stuff[i];
        if(!t || !ReadableSpan(t,sizeof(*t)) || !t->taskData || !ReadableSpan(t->taskData,sizeof(TaskData))) return false;
        const TaskType type=t->taskData->key;
        if(type==JOB_BUILDER) continue;
        if(type!=OPERATE_MACHINERY && type!=OPERATE_STORAGE && type!=OPERATE_AUTOMATIC_MACHINERY) return false;
        if(t->subject.type!=BUILDING || !t->subject.index) return false;
        const TargetKey key(t->subject);
        if(layout.faces.find(key)==layout.faces.end()) { jobs.mixed=true;continue; }
        jobs.stations.push_back(key);
    }
    return true;
}

struct Attempt
{
    Snapshot layout;
    Jobs jobs;
    bool checked,valid;
    Attempt():checked(false),valid(false) {}
    bool aboard(AITaskSytem* tasks,OrdersReceiver* orders)
    {
        if(checked) return valid;
        checked=true;
        layout=snapshot();
        unsigned int total=0;
        valid=layout && assigned(tasks->permajobs,*layout,jobs,total) && assigned(tasks->jobs,*layout,jobs,total) &&
            (orders==static_cast<OrdersReceiver*>(tasks) ||
             (assigned(orders->permajobs,*layout,jobs,total) && assigned(orders->jobs,*layout,jobs,total))) &&
             !jobs.stations.empty();
        return valid;
    }
};
