// SPDX-License-Identifier: GPL-3.0-or-later
    // Only read platoons referenced by the matching ordinary save. Never
    // enumerate residual files in a reused slot or write to a loaded slot.
    void ReadMissingCrew(const std::wstring& folder,const DeckSave::Snapshot& snapshot)
    {
        using namespace DeckCrewRecovery;
        if(folder.empty() || snapshot.buildings.empty() ||
           snapshot.templateID!="100005-FloatingBaseMovementLab.mod") return;
        size_t budget=32*1024*1024;
        std::string bytes;
        DeckZoneSave::Require(ReadZoneBytes(folder+L"/quick.save",bytes,budget));
        Scan index;index.parse(bytes,true);
        std::vector<Candidate> all;
        std::set<std::wstring> files;
        for(size_t i=0;i<index.squads.size();++i)
        {
            const Squad& squad=index.squads[i];
            const std::wstring name=NativeSavePath(squad.name);
            DeckZoneSave::Require(!name.empty() && name.find_first_of(L"/\\:")==std::wstring::npos &&
                files.insert(name).second);
            Scan platoon;
            if(!ReadZoneBytes(folder+L"/platoon/"+name+L".platoon",bytes,budget)) continue;
            platoon.parse(bytes,false);
            platoon.append(squad,all);
        }
        std::map<DeckSave::Identity,unsigned int,DeckSave::IdentityLess> counts;
        for(size_t i=0;i<all.size();++i) ++counts[all[i].actor];
        std::vector<Candidate> missing;
        for(size_t i=0;i<all.size();++i)
            if(counts[all[i].actor]==1 && MissingInterior(snapshot,all[i])) missing.push_back(all[i]);
        g_missingNativeCrew.swap(missing);
        std::ostringstream ev;ev<<"DECK_LOAD_CREW_AUDIT native="<<all.size()
            <<" saved="<<snapshot.people.size()<<" candidates="<<g_missingNativeCrew.size();
        Record(ev.str());
    }

    const char* MissingCrewLanding(Building* host,const DeckCrewRecovery::Candidate& item,
                                   const std::vector<hand>& players,Passenger& p)
    {
        const hand h=SavedHandle(item.actor);
        size_t player=0;
        while(player<players.size() && !(TargetKey(players[player])==TargetKey(h))) ++player;
        if(player==players.size()) return "not_loaded";
        Character* c=players[player].getCharacter();
        if(!FollowEligible(c) || !DeckSave::Same(SaveIdentity(c->getHandle()),item.actor) ||
           TemplateID(c)!=item.model || !c->getMovement() || !c->getMovement()->havokCharacter) return "identity";
        const Ogre::Vector3 current=c->getMovement()->getPosition();
        p.source=Vector(current.x,current.y,current.z);
        if(!DeckCrewRecovery::SameColumn(p.source,item.world)) return "moved";
        const DeckSave::BuildingRecord* rec=NULL;
        for(size_t i=0;i<g_loadSnapshot.buildings.size();++i)
            if(DeckSave::Same(g_loadSnapshot.buildings[i].identity,item.room)) rec=&g_loadSnapshot.buildings[i];
        hand room=SavedHandle(item.room);
        const std::map<TargetKey,hand>::const_iterator it=g_crewRoomRemaps.find(TargetKey(room));
        if(it!=g_crewRoomRemaps.end()) room=it->second;
        if(!rec || !LiveDeckChild(host,room) || !IsDeckHostOrChild(host,room) ||
           !SavedChildMatches(room.getBuilding(),host,host->getOrientation().Inverse(),*rec)) return "room";
        const Ogre::Vector3 pos(static_cast<float>(item.world.x),static_cast<float>(item.world.y),
                                static_cast<float>(item.world.z));
        physHit hit(true,true,pos.y-16);
        {
            NativePlatformMotion::TryLock gate;
            if(!gate.locked() || !ou->physics || !ou->physics->queuesAreClearMT()) return "busy";
            if(!TraceDeckFloor(host,pos,item.floor,hit,12) || !hit.hit || hit._traceWasAborted ||
               !(TargetKey(hit.hitObject)==TargetKey(room))) return "floor";
        }
        const NavigationProbe nav=ProbeNavigation(hit.position);
        const Vector floor(hit.position.x,hit.position.y,hit.position.z);
        if(!nav.accepted || !nav.interior || !nav.sameBuilding ||
           !(TargetKey(ou->navmesh->getHandle(nav.key))==TargetKey(room)) ||
           !DeckCrewRecovery::Landing(item.world,floor,Vector(nav.nearest.x,nav.nearest.y,nav.nearest.z),
                hit.normal.y)) return "navigation";
        p.destination=floor;p.character=h;p.floor=item.floor;p.fromNativeRoom=true;
        return NULL;
    }

    void RecoverMissingCrew(Building* host,std::vector<Passenger>& passengers)
    {
        if(!OwnVehicle(host) || !SavedPoseMatches(host) || !g_loadJobsRemapped || GangwayOpen() ||
           !g_loadRecoveryBound || !g_loadRecoveryDispatched) return;
        const std::vector<hand> players=LoadedPlayerCharacters();
        for(size_t i=0;i<g_missingNativeCrew.size() && passengers.size()<8192;++i)
        {
            const DeckCrewRecovery::Candidate& a=g_missingNativeCrew[i];
            Passenger p;
            const char* reason=NULL;
            try { reason=MissingCrewLanding(host,a,players,p); }
            catch(...) { reason="query_failed"; }
            if(!reason) passengers.push_back(p);
            std::ostringstream ev;ev<<"DECK_LOAD_CREW_REPAIR character="<<a.actor.index<<':'<<a.actor.serial
                <<" room="<<a.room.index<<':'<<a.room.serial<<" result="<<(reason?reason:"verified")
                <<" nativeY="<<a.world.y<<" currentY="<<p.source.y<<" landingY="<<p.destination.y;
            Record(ev.str());
        }
    }
