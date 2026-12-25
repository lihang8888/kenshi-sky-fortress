// SPDX-License-Identifier: GPL-3.0-or-later
    // This is the navigation thread's result consumer, not the generation
    // worker. It appends the registered NavInstance to the task's sector.
    // Reconcile before the same thread processes any zone unload messages.
    typedef std::map<TargetKey,DeckInteriorOwnership::Registration> InteriorMoves;
    struct ShipInteriorTracker
    {
        NativePlatformMotion::Gate gate;
        InteriorMoves moves;
        volatile LONG armed;
        bool ready;
        ShipInteriorTracker():armed(0),ready(false) {}
        void clear()
        {
            NativeDeckCharacter::Guard lock(gate.mutex);
            moves.clear();InterlockedExchange(&armed,0);
        }
        bool track(Building* b)
        {
            if(!b || !ou->zoneMgr) return false;
            const hand h=b->getHandle();
            ZoneMap* home=ou->zoneMgr->getZoneMapFromBuildingHandle(h);
            ZoneMap* dest=ou->zoneMgr->getZoneMap(b->pos);
            if(!home || !dest) return false;
            using namespace DeckInteriorOwnership;
            const Registration r(Location(home->coordinates.x,home->coordinates.y),
                                 Location(dest->coordinates.x,dest->coordinates.y));
            if(!ready) return r.home.matches(r.destination);
            NativeDeckCharacter::Guard lock(gate.mutex);
            moves[TargetKey(h)]=r;
            InterlockedExchange(&armed,1);
            return true;
        }
        void audit(NavMesh* nav)
        {
            using namespace DeckInteriorOwnership;
            typedef lektor<NavInstance*> Entries;
            static_assert(sizeof(Entries)==24 && offsetof(Entries,count)==8 && offsetof(Entries,stuff)==16 &&
                offsetof(NavMesh,sectors)==0x220 && offsetof(NavMesh,interiors)==0x248,"native navigation ownership layout");
            InteriorMoves snapshot;
            { NativeDeckCharacter::Guard lock(gate.mutex);snapshot=moves; }
            if(snapshot.empty()) return;
            std::ostringstream changes;
            size_t removed=0;
            {
                boost::unique_lock<boost::shared_mutex> lock(nav->mutex);
                std::vector<Sector<Entries> > lists;
                for(auto i=nav->sectors.begin();i!=nav->sectors.end();++i)
                {
                    if(!i->second) continue;
                    Entries* list=reinterpret_cast<Entries*>(reinterpret_cast<unsigned char*>(i->second)+0x58);
                    if(!ReadableSpan(list,sizeof(Entries)) || list->count>list->maxSize || list->count>16384 ||
                       (list->count && !ReadableSpan(list->stuff,sizeof(NavInstance*)*list->count))) return;
                    lists.push_back(Sector<Entries>(Location(i->first.x,i->first.y),list));
                }
                for(auto i=nav->interiors.begin();i!=nav->interiors.end();++i)
                {
                    if(!i->second) continue;
                    const InteriorMoves::const_iterator tracked=snapshot.find(TargetKey(i->first));
                    if(tracked==snapshot.end()) continue;
                    Location kept;
                    const size_t n=reconcile(lists,tracked->second,i->second,kept);
                    if(!n) continue;
                    removed+=n;
                    changes<<" building="<<i->first.index<<':'<<i->first.serial<<" kept="<<kept.x<<','<<kept.z
                           <<" destination="<<tracked->second.destination.x<<','<<tracked->second.destination.z;
                }
            }
            if(removed)
            {
                std::ostringstream ev;ev<<"DECK_INTERIOR_OWNER removed="<<removed<<changes.str();
                Record(ev.str());
            }
        }
    } g_shipInteriors;

    void (*g_applyInteriorOriginal)(NavMeshGenerator*)=NULL;
    void ApplyInteriorResultsHook(NavMeshGenerator* self)
    {
        const bool hasResults=self->done.front!=NULL;
        g_applyInteriorOriginal(self);
        if(!g_shipInteriors.armed || !self->navmesh) return;
        // Cover a producer publishing between the initial peek and update.
        static DWORD last=0;
        const DWORD now=GetTickCount();
        if(!hasResults && static_cast<DWORD>(now-last)<250) return;
        last=now;
        try { g_shipInteriors.audit(self->navmesh); }
        catch(...) { Record("DECK_INTERIOR_OWNER audit unavailable"); }
    }
    template<class T> intptr_t ResolveGameMethod(T method,const char* name);
    void InstallInteriorOwnership()
    {
        const intptr_t apply=ResolveGameMethod(&NavMeshGenerator::update,"deck interior result consumer");
        const intptr_t base=reinterpret_cast<intptr_t>(GetModuleHandleW(NULL));
        if(apply==base+0x3C8B70 && MatchesCode(apply,0x2CD,0x753DFA69U) &&
           MatchesCode(base+0x3AC8B0,0xC0,0x30D9BEFBU) && MatchesCode(base+0x3AD600,0x1DB,0x104D39A8U))
            g_shipInteriors.ready=KenshiLib::SUCCESS==KenshiLib::AddHook(apply,ApplyInteriorResultsHook,&g_applyInteriorOriginal);
        Record(g_shipInteriors.ready?"DECK_INTERIOR_OWNER_READY enabled=1":"DECK_INTERIOR_OWNER_READY enabled=0");
    }
