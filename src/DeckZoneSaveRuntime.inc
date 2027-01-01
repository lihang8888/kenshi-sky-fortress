// SPDX-License-Identifier: GPL-3.0-or-later
// Called synchronously after saveActiveZoneStates and quick.save, before the
// native worker receives copy requests. Never open a user slot for writing.
    __declspec(thread) DeckSave::Snapshot* g_zoneCommit=NULL;
    bool (*g_commitOriginal)(SaveFileSystem*,const std::string&)=NULL;
    void* g_commitCaller=NULL;
    struct ZoneCommitScope
    {
        DeckSave::Snapshot* prior;
        ZoneCommitScope(DeckSave::Snapshot* p):prior(g_zoneCommit) { g_zoneCommit=p; }
        ~ZoneCommitScope() { g_zoneCommit=prior; }
    };

    // Steam x64 member ABI: RCX = building, RDX = return storage. Preserve
    // the engine's GameSaveState, instance collection, layout offsets and
    // recursive furniture writer. No duplicate objects or replacement UIDs.
    typedef GameSaveState* (*ShipBuildingWriter)(Building*,GameSaveState*,GameDataContainer*,GameData*,PosRotPair*);
    ShipBuildingWriter g_shipBuildingWriter=NULL;
    PlayerInterface** g_savePlayerSlot=NULL;

    bool ResolveLiveHull(DeckSave::Snapshot& s)
    {
        Building* host=SavedHandle(s.platform).getBuilding();
        if(!OwnVehicle(host) || VehicleUID(host)!=s.instanceID) return false;
        const Ogre::Quaternion q=host->getOrientation();
        return DeckSave::ResolveFirstSave(s,SaveIdentity(host->getHandle()),TemplateID(host),
            PersistentUID(host),PositionOf(host),q.w,q.x,q.y,q.z);
    }

    std::string SavedDeckLookup(const DeckSave::Snapshot& s)
    {
        Building* host=SavedHandle(s.platform).getBuilding();
        if(host && PersistentUID(host)==s.instanceID) return VehicleUID(host);
        return s.instanceID;
    }

    bool SavedDeckParent(Building* b,const DeckSave::Snapshot& snapshot)
    {
        const hand h=b->getHandle();
        if(DeckSave::Same(SaveIdentity(h),snapshot.platform)) return true;
        const std::map<std::string,std::vector<hand> >::const_iterator it=g_deckChildHandles.find(SavedDeckLookup(snapshot));
        if(it==g_deckChildHandles.end()) return false;
        for(size_t i=0;i<it->second.size();++i)
            if(TargetKey(it->second[i])==TargetKey(h)) return true;
        return false;
    }

    GameSaveState* ShipBuildingSaveHook(Building* b,GameSaveState* out,GameDataContainer* source,GameData* list,PosRotPair* offset)
    {
        if(!g_zoneCommit || !b || !b->myInterior || !source || !list || !ou || !ou->player ||
            !SavedDeckParent(b,*g_zoneCommit) || SafeBuildingFaction(b)!=ou->player->getFaction())
            return g_shipBuildingWriter(b,out,source,list,offset);
        PlayerInterface* player=ou->player;
        const bool samePlayer=g_savePlayerSlot && *g_savePlayerSlot==player;
        LevelEditor* editor=player->levelEditor;
        const bool restoreInterior=samePlayer && editor!=NULL;
        std::ostringstream ev;ev<<"DECK_INTERIOR_SAVE parent="<<b->getHandle().container<<":"<<b->getHandle().index
            <<" internal="<<b->getNumInternalBuildings()<<" editorPresent="<<(editor!=NULL)
            <<" editorActive="<<(editor && editor->levelEditModeOn)<<" samePlayer="<<samePlayer
            <<" normalWriter="<<restoreInterior;
        Record(ev.str());
        if(!restoreInterior) return g_shipBuildingWriter(b,out,source,list,offset);
        DeckZoneSave::GameSaveView<LevelEditor> scope(player->levelEditor);
        return g_shipBuildingWriter(b,out,source,list,offset);
    }

    bool ReadZoneBytes(const std::wstring& path,std::string& data,size_t& budget)
    {
        HANDLE f=CreateFileW(path.c_str(),GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,NULL);
        if(f==INVALID_HANDLE_VALUE) return false;
        DWORD upper=0,n=GetFileSize(f,&upper),read=0;
        if(upper || n<12 || n>8388608 || n>budget) { CloseHandle(f);return false; }
        budget-=n;
        try { data.resize(n); } catch(...) { CloseHandle(f);throw; }
        const bool ok=ReadFile(f,&data[0],n,&read,NULL)!=FALSE && read==n;
        CloseHandle(f);return ok;
    }

    bool PublishZone(SaveFileSystem* fs,const std::string& name,const std::string& bytes)
    {
        const std::wstring sidecar=NativeSavePath(fs->readFile(DECK_SAVE_FILE));
        const size_t sep=sidecar.find_last_of(L"/\\");
        if(sep==std::wstring::npos) return false;
        const std::wstring root=sidecar.substr(0,sep+1);
        const size_t last=root.find_last_of(L"/\\",sep-1);
        if(last==std::wstring::npos || sep<=last+9 || root.compare(last+1,8,L"_current") ||
            root.find_first_not_of(L"0123456789",last+9)!=sep) return false;
        {
            boost::shared_lock<boost::shared_mutex> lock(fs->currentMutex);
            if(fs->currentPathIndex<0 || static_cast<unsigned int>(fs->currentPathIndex)>=fs->paths.size() ||
                NativeSavePath(fs->paths[fs->currentPathIndex])!=root) return false;
        }
        const std::wstring dest=root+NativeSavePath(name);
        const std::wstring tmp=dest+L".flight.tmp";
        HANDLE file=CreateFileW(tmp.c_str(),GENERIC_WRITE,0,NULL,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,NULL);
        if(file==INVALID_HANDLE_VALUE) return false;
        DWORD written=0;
        const bool ok=WriteFile(file,bytes.data(),static_cast<DWORD>(bytes.size()),&written,NULL)!=FALSE &&
            written==bytes.size() && FlushFileBuffers(file)!=FALSE;
        CloseHandle(file);
        if(!ok || !MoveFileExW(tmp.c_str(),dest.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH))
        { DeleteFileW(tmp.c_str());return false; }
        // Only register a replacement once a complete staged file exists.
        return NativeSavePath(fs->writeFile(name))==dest;
    }

    // A new building can receive its first persistent UID inside the native
    // writer, after CaptureDeckSave. Never synthesize a UID or edit a zone.
    void CompleteSavedChildren(const DeckSave::Snapshot& s,const DeckZoneSave::InteriorAudit& audit,
        const DeckZoneSave::ListedBuildings& listed)
    {
        DeckSave::BuildingIndex known;
        for(size_t i=0;i<s.buildings.size();++i) known.add(s.buildings[i]);
        Building* host=SavedHandle(s.platform).getBuilding();
        if(!OwnVehicle(host) || PersistentUID(host)!=s.instanceID) return;
        const Ogre::Quaternion pose=host->getOrientation();
        if(!DeckSave::PoseMatches(s,PositionOf(host),pose.w,pose.x,pose.y,pose.z)) return;
        const Ogre::Quaternion inv=pose.Inverse();
        DeckSave::Snapshot updated=s;
        size_t missing=0;
        for(size_t i=0;i<audit.tracked.size();++i)
        {
            const DeckSave::Identity& id=audit.tracked[i];
            if(DeckSave::Same(id,s.platform) || known.handles.count(id)) continue;
            ++missing;
            const DeckZoneSave::ListedBuildings::Item* item=listed.unique(id);
            if(!item || !item->fresh || item->uid==s.instanceID || updated.buildings.size()>=16384) continue;
            Building* cb=SavedHandle(id).getBuilding();
            if(!cb || cb==host || cb->isDestroyed() || !DeckSave::Same(id,SaveIdentity(cb->getHandle())) ||
               SafeBuildingFaction(cb)!=SafeBuildingFaction(host) || TemplateID(cb)!=item->model) continue;
            const std::string uid=VehicleUID(cb);
            if(!uid.empty() && uid!=item->uid) continue;
            if(item->parent.container || audit.links.count(id) || !cb->isInsideBuilding.isNull())
            {
                if(!listed.linked(audit,id) || !DeckSave::Same(item->parent,SaveIdentity(cb->isInsideBuilding))) continue;
            }
            else if(cb->getMountedBuilding().getBuilding()!=host) continue;
            DeckSave::BuildingRecord rec;
            if(CaptureChildRecord(host,cb,inv,item->uid,item->model,rec) && known.add(rec))
                updated.buildings.push_back(rec);
        }
        if(!missing) return;
        const size_t added=updated.buildings.size()-s.buildings.size();
        DeckSave::Snapshot checked;
        const bool written=added && DeckSave::Decode(DeckSave::Encode(updated),checked) &&
            checked.buildings.size()==updated.buildings.size() && WriteDeckSave(updated);
        std::ostringstream ev;
        ev<<"DECK_SAVE_CHILDREN_LATE missing="<<missing<<" verified="<<added<<" written="<<written
          <<" buildings="<<(written?updated.buildings.size():s.buildings.size());
        Record(ev.str());
    }

    void SyncSavedShip(SaveFileSystem* fs,const DeckSave::Snapshot& s)
    {
        using namespace DeckZoneSave;
        struct ZoneCandidate
        {
            std::string name,bytes;
            bool fresh,listed;
            ZoneCandidate():fresh(false),listed(false) {}
        };
        std::vector<ZoneCandidate> zones;
        {
            boost::shared_lock<boost::shared_mutex> lock(fs->currentMutex);
            typedef decltype(fs->fileSystem) Files;
            for(Files::const_iterator it=fs->fileSystem.begin();it!=fs->fileSystem.end();++it)
            {
                if(!IsZoneKey(it->first)) continue;
                ZoneCandidate z;
                z.name=it->first;
                z.fresh=(it->second==fs->currentPathIndex);
                zones.push_back(z);
            }
        }
        Require(!zones.empty() && zones.size()<=4096);
        size_t budget=134217728;
        std::string quickBytes;
        Require(ReadZoneBytes(NativeSavePath(fs->readFile("quick.save")),quickBytes,budget));
        const ZoneIndex index=ReadIndex(quickBytes);

        std::set<std::string> trackedUIDs;
        trackedUIDs.insert(s.instanceID);
        for(size_t j=0;j<s.buildings.size();++j) trackedUIDs.insert(s.buildings[j].instanceID);

        InteriorAudit audit;
        ListedBuildings listed;
        bool allParsed=true;
        audit.tracked.push_back(s.platform);
        for(size_t j=0;j<s.buildings.size();++j) audit.tracked.push_back(s.buildings[j].identity);
        const std::map<std::string,std::vector<hand> >::const_iterator children=g_deckChildHandles.find(SavedDeckLookup(s));
        if(children!=g_deckChildHandles.end())
        {
            for(size_t j=0;j<children->second.size();++j)
            {
                audit.tracked.push_back(SaveIdentity(children->second[j]));
                if(Building* cb=children->second[j].getBuilding())
                {
                    const std::string cuid=VehicleUID(cb);
                    if(!cuid.empty()) trackedUIDs.insert(cuid);
                }
            }
        }

        Entry current;
        std::string currentKey;
        std::map<std::string,std::string> freshCanonicalZone,canonicalZone;
        std::set<std::string> ambiguousFresh,ambiguousCanonical;

        for(size_t i=0;i<zones.size();++i)
        {
            ZoneCandidate& z=zones[i];
            if(!fs->fileExists(z.name)) continue;
            z.listed=index.contains(z.name);
            std::string bytes;
            Require(ReadZoneBytes(NativeSavePath(fs->readFile(z.name)),bytes,budget));
            const bool ship=bytes.find(s.instanceID)!=std::string::npos;
            bool deckZone=ship;
            int zx=-1,zz=-1;
            if(!ship && sscanf_s(z.name.c_str()+10,"%d.%d",&zx,&zz)==2)
                for(size_t j=0;j<audit.tracked.size();++j)
                    if(audit.tracked[j].container==static_cast<unsigned int>(1+zx+64*zz)) { deckZone=true;break; }

            if(z.listed && deckZone)
            {
                const Entry e=Inspect(bytes,s,&audit,!ship);
                if(ship && e.current)
                {
                    Require(currentKey.empty());
                    currentKey=z.name;current=e;
                }
            }
            if(z.listed)
            {
                bool parsed=false;
                ZoneSummary summary;
                // A container or inventory can precede the actual -S23
                // state. Use the strict load reader for identity evidence.
                bool evidence=false;
                try { InspectZoneBuildings(bytes,summary,true); parsed=true;evidence=true; }
                catch(...)
                {
                    allParsed=false;
                    try { InspectZoneBuildings(bytes,summary);parsed=true; }
                    catch(...) { parsed=false; }
                }
                if(deckZone) Require(parsed);
                if(parsed)
                {
                    for(size_t j=0;j<summary.items.size();++j)
                    {
                        if(evidence) listed.add(summary.items[j],z.fresh);
                        const std::string& uid=summary.items[j].uid;
                        if(!trackedUIDs.count(uid)) continue;
                        if(!ambiguousCanonical.count(uid))
                        {
                            std::map<std::string,std::string>::iterator cit=canonicalZone.find(uid);
                            if(cit==canonicalZone.end()) canonicalZone[uid]=z.name;
                            else if(cit->second!=z.name) { ambiguousCanonical.insert(uid);canonicalZone.erase(cit); }
                        }
                        if(z.fresh && !ambiguousFresh.count(uid))
                        {
                            std::map<std::string,std::string>::iterator fit=freshCanonicalZone.find(uid);
                            if(fit==freshCanonicalZone.end()) freshCanonicalZone[uid]=z.name;
                            else if(fit->second!=z.name) { ambiguousFresh.insert(uid);freshCanonicalZone.erase(fit); }
                        }
                    }
                }
            }
            if(!z.fresh) z.bytes.swap(bytes);
        }

        const size_t local=audit.matched;
        const size_t across=listed.resolve(audit);
        std::ostringstream report;
        report<<"DECK_INTERIOR_AUDIT records="<<audit.parents<<" marked="<<audit.marked
            <<" expected="<<audit.expected<<" matched="<<audit.matched
            <<" local="<<local<<" crossZone="<<across<<" parsedAll="<<allParsed;
        Record(report.str());
        if(audit.expected!=audit.matched)
            Record("DECK_INTERIOR_INCOMPLETE: unresolved interior references in native zone output.");

        Require(!currentKey.empty() && index.contains(currentKey));
        if(!ambiguousCanonical.count(s.instanceID)) canonicalZone[s.instanceID]=currentKey;

        std::vector<std::string> retiredNames;
        size_t retiredUnlisted=0,retiredListed=0;
        for(size_t i=0;i<zones.size();++i)
        {
            const ZoneCandidate& z=zones[i];
            if(z.fresh || z.bytes.empty()) continue;
            ZoneSummary summary;
            try { InspectZoneBuildings(z.bytes,summary); }
            catch(...) { continue; }

            if(!z.listed)
            {
                bool hasCanonicalCopy=summary.items.empty();
                for(size_t j=0;!hasCanonicalCopy && j<summary.items.size();++j)
                {
                    const std::string& uid=summary.items[j].uid;
                    if(canonicalZone.count(uid) && !ambiguousCanonical.count(uid))
                        hasCanonicalCopy=true;
                }
                if(!hasCanonicalCopy) continue;
                boost::unique_lock<boost::shared_mutex> lock(fs->currentMutex);
                typedef decltype(fs->fileSystem) Files;
                Files::const_iterator it=fs->fileSystem.find(z.name);
                if(it!=fs->fileSystem.end() && it->second!=fs->currentPathIndex)
                {
                    fs->deleteFile(z.name);
                    ++retiredUnlisted;
                    retiredNames.push_back(z.name);
                }
                continue;
            }

            std::set<std::string> staleHere;
            for(size_t j=0;j<summary.items.size();++j)
            {
                const std::string& uid=summary.items[j].uid;
                if(freshCanonicalZone.count(uid) && !ambiguousFresh.count(uid) && freshCanonicalZone[uid]!=z.name)
                    staleHere.insert(uid);
            }
            if(staleHere.empty()) continue;

            std::string check;
            Require(ReadZoneBytes(NativeSavePath(fs->readFile(z.name)),check,budget) && check==z.bytes);
            size_t removed=0;
            const std::string clean=RetireByUIDs(z.bytes,staleHere,removed);
            Require(removed>0);
            if(staleHere.count(s.instanceID)) Require(clean.find(s.instanceID)==std::string::npos);
            Require(PublishZone(fs,z.name,clean));
            ++retiredListed;
            retiredNames.push_back(z.name);
        }

        std::string retiredList="none";
        if(!retiredNames.empty())
        {
            retiredList.clear();
            for(size_t i=0;i<retiredNames.size();++i)
            {
                if(i) retiredList+=',';
                retiredList+=retiredNames[i];
            }
        }
        std::ostringstream commitEv;
        commitEv<<"DECK_ZONE_COMMIT uid="<<s.instanceID<<" current="<<currentKey
            <<" retiredUnlisted="<<retiredUnlisted<<" retiredListed="<<retiredListed<<" retired="<<retiredList;
        Record(commitEv.str());
        if(allParsed)
        {
            try { CompleteSavedChildren(s,audit,listed); }
            catch(...) { Record("DECK_SAVE_CHILDREN_LATE unavailable=1"); }
        }
    }

    bool CommitShipHook(SaveFileSystem* fs,const std::string& path)
    {
        if(_ReturnAddress()==g_commitCaller && fs && g_zoneCommit)
        {
            try
            {
                if(DeckSave::LiveHull(g_zoneCommit->instanceID))
                {
                    DeckSave::Snapshot first=*g_zoneCommit,checked;
                    if(ResolveLiveHull(first) && DeckSave::Decode(DeckSave::Encode(first),checked) && WriteDeckSave(first))
                    {
                        g_zoneCommit->instanceID=first.instanceID;
                        Record("DECK_FIRST_SAVE_BOUND uid="+first.instanceID);
                        try { WriteDeckCargo(SavedHandle(first.platform).getBuilding(),first); }
                        catch(...) { Record("DECK_CARGO_SAVE unavailable=1"); }
                    }
                }
                if(DeckSave::CanPublish(*g_zoneCommit)) SyncSavedShip(fs,*g_zoneCommit);
            }
            catch(...)
            { Record("DECK_ZONE_UNVERIFIED: unknown layout, ambiguous identity, budget or staging failure; native save continues."); }
        }
        return g_commitOriginal(fs,path);
    }
