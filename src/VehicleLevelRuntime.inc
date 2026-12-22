// SPDX-License-Identifier: GPL-3.0-or-later
// Level only new dedicated player vehicles. Saved objects are deliberately
// excluded: an existing ship needs a full rigid repair, never a visual edit.
// Also enables flat green deck building placement and preserves user preview yaw.
    typedef char DeckFootprintParentCheck[(offsetof(PreviewBuilding::Footprint,parent)==0x80)?1:-1];

    bool g_vehicleLevelReady=false,g_deckBuildReady=false,g_deckTownHookReady=false;
    void (*g_vehicleLevelBoundsOriginal)(PreviewBuilding*)=NULL;
    typedef Building* (*LevelBuildingFactory)(RootObjectFactory*,GameData*,Ogre::Vector3,TownBase*,Faction*,Ogre::Quaternion,
        FactoryCallbackInterface*,Layout*,Building*,GameSaveState*,Building*,bool,bool,bool,int,bool);
    LevelBuildingFactory g_vehicleLevelFactoryOriginal=NULL;
    intptr_t g_vehicleLevelFactoryCaller=0;

    typedef Ogre::Vector3* (__fastcall *DeckMountSnapFn)(Ogre::Vector3*,const Ogre::Vector3&,PreviewBuilding*);
    DeckMountSnapFn g_deckMountSnapOriginal=NULL;
    bool g_deckMountSnapReady=false;

    void (*g_deckPlacementUpdateOriginal)(PreviewBuilding*,physHit&,bool&,bool&)=NULL;
    float (*g_deckGroundHeightOriginal)(PreviewBuilding::Footprint*,const Ogre::Vector3&)=NULL;
    bool (*g_deckBuildNoCollideOriginal)(PreviewBuilding*,RootObject*,NxShape*,bool)=NULL;
    bool (*g_deckBuildVerifyOriginal)(PreviewBuilding*)=NULL;
    void (*g_deckPreviewDestructorOriginal)(PreviewBuilding*)=NULL;
    bool (*g_navPosValidOriginal)(NavMesh*,const Ogre::Vector3&)=NULL;
    float (*g_terrRendererHeightOriginal)(const Ogre::Vector3&)=NULL;
    float (*g_previewCenterHeightOriginal)(PreviewBuilding*)=NULL;

    typedef Town* (__fastcall *NearestTownFn)(void*,const Ogre::Vector3&,Faction*,void*,void*,int);
    typedef TownBase* (__fastcall *NearestRadiusTownFn)(void*,const Ogre::Vector3&,bool);
    typedef void (__fastcall *FigureOutWhichTownFn)(PreviewBuilding*);
    NearestTownFn g_nearestTownOriginal=NULL;
    NearestRadiusTownFn g_nearestRadiusTownOriginal=NULL;
    FigureOutWhichTownFn g_figureOutTownOriginal=NULL;

    std::map<PreviewBuilding*,hand> g_deckPreviewHosts;
    PreviewBuilding* g_activeDeckPreview=NULL;
    Building* g_activeDeckHost=NULL;
    float g_activeDeckTopY=0.0f;
    DWORD g_buildPreviewStamp=0;
    DWORD g_deckBuildLogStamp=0;

    __declspec(thread) bool g_deckSuppressTownCheck=false;
    struct DeckTownSuppressScope
    {
        bool prev;
        explicit DeckTownSuppressScope(bool on) : prev(g_deckSuppressTownCheck) { g_deckSuppressTownCheck=on; }
        ~DeckTownSuppressScope() { g_deckSuppressTownCheck=prev; }
    private: DeckTownSuppressScope(const DeckTownSuppressScope&);DeckTownSuppressScope& operator=(const DeckTownSuppressScope&);
    };

    Town* __fastcall DeckNearestTownHook(void* self,const Ogre::Vector3& pos,Faction* fac,void* a,void* b,int t)
    {
        if(g_deckSuppressTownCheck) return NULL;
        return g_nearestTownOriginal(self,pos,fac,a,b,t);
    }

    TownBase* __fastcall DeckNearestRadiusTownHook(void* self,const Ogre::Vector3& pos,bool playerOnly)
    {
        if(g_deckSuppressTownCheck) return NULL;
        return g_nearestRadiusTownOriginal(self,pos,playerOnly);
    }

    void __fastcall DeckFigureOutTownHook(PreviewBuilding* self)
    {
        if(self && g_deckTownHookReady)
        {
            const std::map<PreviewBuilding*,hand>::const_iterator it=g_deckPreviewHosts.find(self);
            Building* host=(it!=g_deckPreviewHosts.end())?it->second.getBuilding():NULL;
            if(OwnVehicle(host) && PointInsideVehicleBuildXZ(host,self->pos,0.0))
            {
                Town* shipTown=PlayerShipTown(host);
                if(shipTown)
                {
                    self->inTown=shipTown;
                    return;
                }
            }
        }
        g_figureOutTownOriginal(self);
    }

    bool InBuildPreviewMode()
    {
        return g_buildPreviewStamp && static_cast<DWORD>(GetTickCount()-g_buildPreviewStamp)<300UL;
    }

    void ClearBuildPreviewState()
    {
        g_deckPreviewHosts.clear();
        g_activeDeckPreview=NULL;
        g_activeDeckHost=NULL;
        g_activeDeckTopY=0.0f;
        g_buildPreviewStamp=0;
        g_deckBuildLogStamp=0;
    }

    struct DeckBuildScope
    {
        PreviewBuilding* prevPreview;
        Building* prevHost;
        float prevTopY;
        DeckBuildScope(PreviewBuilding* p,Building* h,float y)
            : prevPreview(g_activeDeckPreview),prevHost(g_activeDeckHost),prevTopY(g_activeDeckTopY)
        {
            g_activeDeckPreview=p;
            g_activeDeckHost=h;
            g_activeDeckTopY=y;
        }
        ~DeckBuildScope()
        {
            g_activeDeckPreview=prevPreview;
            g_activeDeckHost=prevHost;
            g_activeDeckTopY=prevTopY;
        }
    private: DeckBuildScope(const DeckBuildScope&);DeckBuildScope& operator=(const DeckBuildScope&);
    };

    bool LevelRotation(const Ogre::Quaternion& input,Ogre::Quaternion& output,double& yaw)
    {
        VehicleLevel::Rotation q;
        if(!VehicleLevel::Horizontal(VehicleLevel::Rotation(input.w,input.x,input.y,input.z),q,yaw)) return false;
        output=Ogre::Quaternion(static_cast<float>(q.w),0,static_cast<float>(q.y),0);return true;
    }

    bool ComputeSkyFortressSafeY(const Ogre::Vector3& position,const Ogre::Quaternion& level,float& safeY,double& maxTerrain)
    {
        if(!ou || !ou->zoneMgr) return false;
        maxTerrain=-1e9;bool found=false;
        for(int ix=-2;ix<=2;++ix) for(int iz=-2;iz<=2;++iz)
        {
            const Ogre::Vector3 pt=position+level*Ogre::Vector3(ix*250.0f,0.0f,iz*300.0f);
            ZoneMap* zone=ou->zoneMgr->getZoneMap(pt);
            if(!zone || !zone->isLoadedMT() || !zone->terrainCollision) continue;
            const double h=zone->getTerrainHeight(pt.x,pt.z);
            if(_finite(h) && h>-100000.0 && h<100000.0 && (!found || h>maxTerrain)) { maxTerrain=h;found=true; }
        }
        if(!found) return false;
        safeY=static_cast<float>(maxTerrain+20.0);
        return true;
    }

    bool IsPointInSkyLowerGalleryXZ(Building* b,const Ogre::Vector3& pt)
    {
        if(!b || TemplateID(b)!="100005-FloatingBaseMovementLab.mod") return false;
        const Ogre::Vector3 fwd=b->getOrientation()*Ogre::Vector3::UNIT_Z;
        const double yaw=std::atan2(static_cast<double>(fwd.x),static_cast<double>(fwd.z));
        const double c=std::cos(yaw),s=std::sin(yaw);
        const double dx=pt.x-b->pos.x,dz=pt.z-b->pos.z;
        const double lx=c*dx-s*dz;
        const double lz=s*dx+c*dz;
        return fabs(lx)<=430.0 && lz>=-820.0 && lz<=-640.0;
    }

    bool ComputeVehicleDeckTopY(Building* b,const Ogre::Vector3& probeXZ,float& topY)
    {
        if(!b || !b->isPhysical()) return false;
        const std::string tmpl=TemplateID(b);
        if(tmpl=="100005-FloatingBaseMovementLab.mod")
        {
            topY=IsPointInSkyLowerGalleryXZ(b,probeXZ)?(b->pos.y-48.0f):(b->pos.y+16.0f);
            return true;
        }
        if(tmpl=="100003-FloatingBaseMovementLab.mod") { topY=b->pos.y+12.0f;return true; }
        const Ogre::Aabb aabb=b->getAABB();
        if(!ValidBounds(aabb)) return false;
        topY=aabb.mCenter.y+aabb.mHalfSize.y;
        physHit floorHit(true,true,topY);
        UtilityT::traceFloorHeight(floorHit,Ogre::Vector3(probeXZ.x,topY+10.0f,probeXZ.z),0);
        if(floorHit.hit && !floorHit._traceWasAborted && TargetKey(floorHit.hitObject)==TargetKey(b->getHandle()))
            topY=floorHit.position.y;
        return true;
    }

    double DeckBuildOuterMargin(Building* b)
    {
        return (b && TemplateID(b)=="100005-FloatingBaseMovementLab.mod") ? -38.0 : -14.0;
    }

    double DeckFootprintOuterMargin(Building* b)
    {
        return (b && TemplateID(b)=="100005-FloatingBaseMovementLab.mod") ? -80.0 : -32.0;
    }

    bool VehicleDeckHalfExtents(Building* b,double& outHx,double& outHy,double& outHz)
    {
        if(!b || !b->isPhysical()) return false;
        const std::string tmpl=TemplateID(b);
        if(tmpl=="100005-FloatingBaseMovementLab.mod") { outHx=538.0;outHy=24.0;outHz=638.0;return true; }
        if(tmpl=="100003-FloatingBaseMovementLab.mod") { outHx=105.0;outHy=18.0;outHz=180.0;return true; }
        const Ogre::Aabb aabb=b->getAABB();
        if(!ValidBounds(aabb)) return false;
        outHx=aabb.mHalfSize.x;outHy=aabb.mHalfSize.y;outHz=aabb.mHalfSize.z;
        return true;
    }

    bool VehicleBuildHalfExtents(Building* b,double& outHx,double& outHy,double& outHz)
    {
        if(!b || !b->isPhysical()) return false;
        const std::string tmpl=TemplateID(b);
        // SkyFortress: main deck (+-500 x +-600) + twin side gasbags (|x| up to 794, |z| up to 720) + stern lower gallery (z down to -816).
        if(tmpl=="100005-FloatingBaseMovementLab.mod") { outHx=800.0;outHy=24.0;outHz=830.0;return true; }
        if(tmpl=="100003-FloatingBaseMovementLab.mod") { outHx=119.0;outHy=18.0;outHz=194.0;return true; }
        const Ogre::Aabb aabb=b->getAABB();
        if(!ValidBounds(aabb)) return false;
        outHx=aabb.mHalfSize.x+14.0;outHy=aabb.mHalfSize.y;outHz=aabb.mHalfSize.z+14.0;
        return true;
    }

    bool PreservesMountPitch(GameData* data)
    {
        if(!data) return false;
        const Ogre::vector<GameDataReference>::type* refs=data->getReferenceListIfExists("snaps to");
        return refs && !refs->empty();
    }

    double DeckFootprintExtraMargin(Building* b)
    {
        return (b && TemplateID(b)=="100005-FloatingBaseMovementLab.mod") ? 160.0 : 48.0;
    }

    bool PointInsideVehicleBuildXZ(Building* b,const Ogre::Vector3& pt,double extraMargin)
    {
        double hx=0.0,hy=0.0,hz=0.0;
        if(!VehicleBuildHalfExtents(b,hx,hy,hz)) return false;
        const double margin=extraMargin>0.0?extraMargin:0.0;
        const Ogre::Vector3 fwd=b->getOrientation()*Ogre::Vector3::UNIT_Z;
        VehicleCollision::Box box;
        box.center=VehicleCollision::Vector(b->pos.x,b->pos.y,b->pos.z);
        box.half=VehicleCollision::Vector(hx,hy,hz);
        box.yaw=std::atan2(static_cast<double>(fwd.x),static_cast<double>(fwd.z));
        return VehicleCollision::InPartMargin(VehicleCollision::Vector(pt.x,pt.y,pt.z),box,margin);
    }

    bool FindSupportingVehicleBuild(const Ogre::Vector3& pos,Building*& outHost,float& deckTopY,double extraMargin)
    {
        outHost=NULL;
        if(!InGame()) return false;
        std::vector<Building*> ships;
        Building* controlled=g_target.getBuilding();
        if(OwnVehicle(controlled)) ships.push_back(controlled);
        for(std::map<std::string,hand>::const_iterator it=g_vehicles.begin();it!=g_vehicles.end();++it)
        {
            Building* b=it->second.getBuilding();
            if(b && b!=controlled && OwnVehicle(b)) ships.push_back(b);
        }
        for(size_t i=0;i<ships.size();++i)
        {
            Building* b=ships[i];
            if(!PointInsideVehicleBuildXZ(b,pos,extraMargin)) continue;
            float topY=0.0f;
            if(!ComputeVehicleDeckTopY(b,pos,topY)) continue;
            if(pos.y>=topY-35.0f && pos.y<=topY+140.0f) { outHost=b;deckTopY=topY;return true; }
        }
        return false;
    }

    bool PointInsideVehicleDeckXZ(Building* b,const Ogre::Vector3& pt,double insetMargin)
    {
        double rawHx=0.0,rawHy=0.0,rawHz=0.0;
        if(!VehicleDeckHalfExtents(b,rawHx,rawHy,rawHz)) return false;
        const double hx=insetMargin>0.0?(std::max)(20.0,rawHx-insetMargin):rawHx;
        const double hz=insetMargin>0.0?(std::max)(20.0,rawHz-insetMargin):rawHz;
        const double outerMargin=insetMargin<0.0?-insetMargin:0.0;
        const Ogre::Vector3 fwd=b->getOrientation()*Ogre::Vector3::UNIT_Z;
        VehicleCollision::Box box;
        box.center=VehicleCollision::Vector(b->pos.x,b->pos.y,b->pos.z);
        box.half=VehicleCollision::Vector(hx,rawHy,hz);
        box.yaw=std::atan2(static_cast<double>(fwd.x),static_cast<double>(fwd.z));
        return VehicleCollision::InPartMargin(VehicleCollision::Vector(pt.x,pt.y,pt.z),box,outerMargin);
    }

    bool FindSupportingVehicleDeck(const Ogre::Vector3& pos,Building*& outHost,float& deckTopY,double insetMargin,bool allowMouseDeckRay)
    {
        outHost=NULL;
        if(!InGame()) return false;
        std::vector<Building*> ships;
        Building* controlled=g_target.getBuilding();
        if(OwnVehicle(controlled)) ships.push_back(controlled);
        for(std::map<std::string,hand>::const_iterator it=g_vehicles.begin();it!=g_vehicles.end();++it)
        {
            Building* b=it->second.getBuilding();
            if(b && b!=controlled && OwnVehicle(b)) ships.push_back(b);
        }
        for(size_t i=0;i<ships.size();++i)
        {
            Building* b=ships[i];
            if(!PointInsideVehicleDeckXZ(b,pos,insetMargin)) continue;
            float topY=0.0f;
            if(!ComputeVehicleDeckTopY(b,pos,topY)) continue;
            bool matched=(pos.y>=topY-35.0f && pos.y<=topY+90.0f);
            if(!matched && allowMouseDeckRay)
            {
                physHit mouseHit(true,true,0.0f);
                const Ogre::Ray ray=UtilityT::getMouseRay();
                UtilityT::rayTrace(mouseHit,ray,0xFFFFDE7FU);
                Building* hitBuilding=(mouseHit.hit && !mouseHit._traceWasAborted)?mouseHit.hitObject.getBuilding():NULL;
                if(hitBuilding==b && mouseHit.position.y>=topY-12.0f) matched=true;
            }
            if(matched) { outHost=b;deckTopY=topY;return true; }
        }
        return false;
    }

    bool FindSupportingVehicleDeck(const Ogre::Vector3& pos,float& deckTopY)
    {
        Building* host=NULL;
        return FindSupportingVehicleDeck(pos,host,deckTopY,-12.0,false);
    }

    float g_deckBuildHeightOffset=0.0f;
    float g_lastLoggedDeckBuildHeightOffset=0.0f;
    DWORD g_deckBuildHeightTickMs=0;

    void ResetDeckBuildHeightOffset()
    {
        g_deckBuildHeightOffset=0.0f;
        g_lastLoggedDeckBuildHeightOffset=0.0f;
        g_deckBuildHeightTickMs=0;
    }

    void DeckPreviewDestructorHook(PreviewBuilding* p)
    {
        g_deckPreviewHosts.erase(p);
        if(g_deckPreviewHosts.empty())
            ResetDeckBuildHeightOffset();
        g_deckPreviewDestructorOriginal(p);
    }

    bool TryHitVehicleDeckRimPlane(const physHit& existingHit,Building* trackedHost,Building*& outHost,float& outTopY,Ogre::Vector3& outWorldHit)
    {
        outHost=NULL;
        if(!InGame()) return false;
        const Ogre::Ray ray=UtilityT::getMouseRay();
        const Ogre::Vector3 origin=ray.getOrigin(),dir=ray.getDirection();
        if(fabs(dir.y)<1e-4f) return false;
        std::vector<Building*> ships;
        if(OwnVehicle(trackedHost) && trackedHost->isPhysical()) ships.push_back(trackedHost);
        Building* controlled=g_target.getBuilding();
        if(OwnVehicle(controlled) && controlled->isPhysical() && controlled!=trackedHost) ships.push_back(controlled);
        for(std::map<std::string,hand>::const_iterator it=g_vehicles.begin();it!=g_vehicles.end();++it)
        {
            Building* b=it->second.getBuilding();
            if(b && b!=trackedHost && b!=controlled && OwnVehicle(b) && b->isPhysical()) ships.push_back(b);
        }
        for(size_t i=0;i<ships.size();++i)
        {
            Building* b=ships[i];
            float topY=0.0f;
            if(!ComputeVehicleDeckTopY(b,b->pos,topY)) continue;
            if(existingHit.hit && !existingHit._traceWasAborted && existingHit.position.y>=topY-10.0f &&
                existingHit.hitObject.getBuilding()!=b) continue;
            const float t=(topY-origin.y)/dir.y;
            if(t>0.0f && t<5000.0f)
            {
                const Ogre::Vector3 pt=origin+dir*t;
                if(PointInsideVehicleBuildXZ(b,pt,0.0) && !IsPointInSkyLowerGalleryXZ(b,pt))
                {
                    outHost=b;outTopY=topY;outWorldHit=pt;
                    return true;
                }
            }
            if(TemplateID(b)=="100005-FloatingBaseMovementLab.mod")
            {
                const float lowY=b->pos.y-48.0f;
                const float tLow=(lowY-origin.y)/dir.y;
                if(tLow>0.0f && tLow<5000.0f)
                {
                    const Ogre::Vector3 ptLow=origin+dir*tLow;
                    if(IsPointInSkyLowerGalleryXZ(b,ptLow))
                    {
                        outHost=b;outTopY=lowY;outWorldHit=ptLow;
                        return true;
                    }
                }
            }
            if(t<=0.0f || t>=5000.0f) continue;
            const Ogre::Vector3 pt=origin+dir*t;
            if(b==trackedHost)
            {
                double hx=0.0,hy=0.0,hz=0.0;
                if(VehicleBuildHalfExtents(b,hx,hy,hz))
                {
                    const Ogre::Vector3 fwd=b->getOrientation()*Ogre::Vector3::UNIT_Z;
                    const double yaw=std::atan2(static_cast<double>(fwd.x),static_cast<double>(fwd.z));
                    const double stickyExtra=(TemplateID(b)=="100005-FloatingBaseMovementLab.mod")?100.0:60.0;
                    double cx=0.0,cz=0.0;
                    if(DeckPlacementSnap::ClampToDeckEdgeXZ(b->pos.x,b->pos.z,yaw,hx,hz,0.0,stickyExtra,pt.x,pt.z,cx,cz))
                    {
                        outHost=b;outTopY=topY;
                        outWorldHit=Ogre::Vector3(static_cast<float>(cx),topY,static_cast<float>(cz));
                        return true;
                    }
                }
            }
        }
        return false;
    }

    bool TryHitVehicleMountNodeRay(PreviewBuilding* p,const physHit& existingHit,Building* trackedHost,
        Building*& outHost,float& outTopY,Ogre::Vector3& outNodePos,
        Ogre::Quaternion* outNodeRot,int* outNodeFloor)
    {
        outHost=NULL;
        if(!InGame() || !g_locationNodeReady || !p || !PreservesMountPitch(p->buildDataPtr)) return false;
        const Ogre::vector<GameDataReference>::type* snapRefs=p->buildDataPtr->getReferenceListIfExists("snaps to");
        if(!snapRefs || snapRefs->empty()) return false;
        std::set<std::string> snapTargets;
        for(size_t i=0;i<snapRefs->size();++i)
            if(!(*snapRefs)[i].sid.empty()) snapTargets.insert((*snapRefs)[i].sid);
        if(snapTargets.empty()) return false;

        const Ogre::Ray ray=UtilityT::getMouseRay();
        const Ogre::Vector3 origin=ray.getOrigin(),dir=ray.getDirection();
        if(!_finite(origin.x) || !_finite(origin.y) || !_finite(origin.z) ||
           !_finite(dir.x) || !_finite(dir.y) || !_finite(dir.z)) return false;
        double maxRayDist=5000.0;
        if(existingHit.hit && !existingHit._traceWasAborted)
        {
            Building* hb=existingHit.hitObject.getBuilding();
            if(hb && !OwnVehicle(hb))
                maxRayDist=static_cast<double>((existingHit.position-origin).length())+1.0;
        }

        std::vector<Building*> ships;
        if(OwnVehicle(trackedHost) && trackedHost->isPhysical()) ships.push_back(trackedHost);
        Building* controlled=g_target.getBuilding();
        if(OwnVehicle(controlled) && controlled->isPhysical() && controlled!=trackedHost) ships.push_back(controlled);
        for(std::map<std::string,hand>::const_iterator it=g_vehicles.begin();it!=g_vehicles.end();++it)
        {
            Building* b=it->second.getBuilding();
            if(b && b!=trackedHost && b!=controlled && OwnVehicle(b) && b->isPhysical()) ships.push_back(b);
        }
        if(ships.empty()) return false;

        MountList list;
        if(!list.read()) return false;
        const intptr_t base=reinterpret_cast<intptr_t>(GetModuleHandleW(NULL));
        typedef int (*NodeFloorFn)(void*);
        std::vector<DeckPlacementSnap::MountNodeCandidate> candidates;
        std::vector<Building*> candidateHosts;
        std::vector<Ogre::Quaternion> candidateRots;
        std::vector<int> candidateFloors;
        candidates.reserve(64);
        candidateHosts.reserve(64);
        candidateRots.reserve(64);
        candidateFloors.reserve(64);
        for(size_t si=0;si<ships.size();++si)
        {
            Building* b=ships[si];
            const TargetKey hostKey(b->getHandle());
            if(!list.select(hostKey)) continue;
            for(size_t ni=0;ni<list.slots;++ni)
            {
                void* node=list.begin[ni];
                if(!node || !DeckCaptureSpan(node,0x148) || NativeDeckProbe::At<intptr_t>(node,0)!=base+0x16C43F8) continue;
                if(!(TargetKey(NativeDeckProbe::At<hand>(node,0xD0))==hostKey)) continue;
                // Skip already-occupied nodes (mirrors native NodeList::getNearestNode at 0x38AC4A..0x38AC65)
                if(NativeDeckProbe::At<unsigned int>(node,0x100)!=0x0BU)
                {
                    const hand occ=NativeDeckProbe::At<hand>(node,0xF8);
                    if(occ.getBuilding()!=NULL) continue;
                }
                GameData* nodeData=NativeDeckProbe::At<GameData*>(node,0x40);
                if(!nodeData || !ReadableSpan(nodeData,sizeof(GameData))) continue;
                if(snapTargets.find(nodeData->stringID)==snapTargets.end()) continue;
                DeckChildMotion::LocationNodeState pose;
                if(!DeckChildMotion::CaptureLocationNode(node,pose)) continue;
                int nodeFloor=0;
                void** nvt=NativeDeckProbe::At<void**>(node,0);
                if(nvt && ReadableSpan(nvt,0x68))
                {
                    NodeFloorFn getFloorFn=reinterpret_cast<NodeFloorFn>(nvt[0x60/sizeof(void*)]);
                    if(getFloorFn) nodeFloor=getFloorFn(node);
                }
                DeckPlacementSnap::MountNodeCandidate cand;
                cand.x=pose.position[0];cand.y=pose.position[1];cand.z=pose.position[2];
                candidates.push_back(cand);
                candidateHosts.push_back(b);
                candidateRots.push_back(Ogre::Quaternion(pose.orientation[0],pose.orientation[1],pose.orientation[2],pose.orientation[3]));
                candidateFloors.push_back(nodeFloor);
            }
        }
        if(candidates.empty()) return false;
        const int best=DeckPlacementSnap::PickMountNodeAlongRay(
            origin.x,origin.y,origin.z,dir.x,dir.y,dir.z,
            &candidates[0],candidates.size(),maxRayDist);
        if(best<0 || static_cast<size_t>(best)>=candidates.size()) return false;
        const size_t idx=static_cast<size_t>(best);
        outHost=candidateHosts[idx];
        outNodePos=Ogre::Vector3(
            static_cast<float>(candidates[idx].x),
            static_cast<float>(candidates[idx].y),
            static_cast<float>(candidates[idx].z));
        outTopY=outNodePos.y;
        if(outNodeRot) *outNodeRot=candidateRots[idx];
        if(outNodeFloor) *outNodeFloor=candidateFloors[idx];
        return true;
    }

    Ogre::Vector3* __fastcall DeckMountSnapHook(Ogre::Vector3* outPos,const Ogre::Vector3& inputPos,PreviewBuilding* self)
    {
        Ogre::Vector3* res=g_deckMountSnapOriginal(outPos,inputPos,self);
        if(!g_deckBuildReady || !g_deckMountSnapReady || !self || !self->buildDataPtr ||
            self->isCurrentlySnapped || self->isFurnitureOf || self->isIndoors ||
            !PreservesMountPitch(self->buildDataPtr) ||
            VehicleCatalog::Drivable(self->buildDataPtr->stringID))
            return res;

        Building* trackedHost=NULL;
        {
            const std::map<PreviewBuilding*,hand>::const_iterator it=g_deckPreviewHosts.find(self);
            if(it!=g_deckPreviewHosts.end()) trackedHost=it->second.getBuilding();
        }
        physHit occlHit(true,true,0.0f);
        const Ogre::Ray ray=UtilityT::getMouseRay();
        UtilityT::rayTrace(occlHit,ray,0xFFFFDE7FU);

        Building* host=NULL;
        float topY=0.0f;
        Ogre::Vector3 nodePos=Ogre::Vector3::ZERO;
        Ogre::Quaternion nodeRot=Ogre::Quaternion::IDENTITY;
        int nodeFloor=0;
        if(!TryHitVehicleMountNodeRay(self,occlHit,trackedHost,host,topY,nodePos,&nodeRot,&nodeFloor) || !OwnVehicle(host))
            return res;

        self->isCurrentlySnapped=true;
        self->snappedTo=host;
        self->floorNum=nodeFloor;
        self->setRotation(nodeRot);
        // Mirror native 0x1404DCF8B..0x1404DCFAC: if vtable[+0x108]() is true, yawBy(180.0f)
        typedef bool (*SnapYawFlagFn)(PreviewBuilding*);
        void** vt=*reinterpret_cast<void***>(self);
        if(vt && ReadableSpan(vt,0x110))
        {
            SnapYawFlagFn flagFn=reinterpret_cast<SnapYawFlagFn>(vt[0x108/sizeof(void*)]);
            if(flagFn && flagFn(self))
                self->yawBy(180.0f);
        }
        if(outPos) *outPos=nodePos;
        g_deckPreviewHosts[self]=host->getHandle();
        return outPos?outPos:res;
    }

    void DeckPlacementUpdateHook(PreviewBuilding* p,physHit& hit,bool& right,bool& left)
    {
        g_buildPreviewStamp=GetTickCount();
        Building* trackedHost=NULL;
        {
            const std::map<PreviewBuilding*,hand>::const_iterator it=g_deckPreviewHosts.find(p);
            if(it!=g_deckPreviewHosts.end()) trackedHost=it->second.getBuilding();
        }
        Building* host=NULL;
        float topY=0.0f;
        bool snapToDeckY=false;
        bool matchedMountNode=false;
        if(g_deckBuildReady && p && p->buildDataPtr && !p->isFurnitureOf && !p->isIndoors &&
            !VehicleCatalog::Drivable(p->buildDataPtr->stringID))
        {
            Ogre::Vector3 nodeHit=Ogre::Vector3::ZERO;
            if(PreservesMountPitch(p->buildDataPtr) &&
                TryHitVehicleMountNodeRay(p,hit,trackedHost,host,topY,nodeHit,NULL,NULL))
            {
                hit.hit=true;
                hit._traceWasAborted=false;
                hit.position=nodeHit;
                hit.hitObject=host->getHandle();
                matchedMountNode=true;
            }
            if(!matchedMountNode && hit.hit && !hit._traceWasAborted)
            {
                Building* hb=hit.hitObject.getBuilding();
                if(OwnVehicle(hb) && hb->isPhysical() && ComputeVehicleDeckTopY(hb,hit.position,topY))
                {
                    if(hit.position.y>=topY-20.0f) { host=hb;snapToDeckY=true; }
                }
                else if(hb && FindSupportingVehicleBuild(hit.position,host,topY,0.0))
                    ComputeVehicleDeckTopY(host,hit.position,topY);
            }
            if(!host)
            {
                Ogre::Vector3 rimHit=Ogre::Vector3::ZERO;
                if(TryHitVehicleDeckRimPlane(hit,trackedHost,host,topY,rimHit))
                {
                    hit.hit=true;
                    hit._traceWasAborted=false;
                    hit.position=rimHit;
                    hit.hitObject=host->getHandle();
                    snapToDeckY=true;
                }
            }
        }
        if(host)
        {
            const DWORD now=GetTickCount();
            const float dtSeconds=(g_deckBuildHeightTickMs==0)?0.016f:(static_cast<float>(static_cast<DWORD>(now-g_deckBuildHeightTickMs))/1000.0f);
            g_deckBuildHeightTickMs=now;
            if(!matchedMountNode && IsGameForeground())
            {
                const bool upPressed=((GetAsyncKeyState(VK_OEM_PLUS)&0x8000)!=0)||
                    ((GetAsyncKeyState(VK_ADD)&0x8000)!=0)||
                    ((GetAsyncKeyState(VK_PRIOR)&0x8000)!=0);
                const bool downPressed=((GetAsyncKeyState(VK_OEM_MINUS)&0x8000)!=0)||
                    ((GetAsyncKeyState(VK_SUBTRACT)&0x8000)!=0)||
                    ((GetAsyncKeyState(VK_NEXT)&0x8000)!=0);
                const bool homePressed=((GetAsyncKeyState(VK_HOME)&0x8000)!=0);
                const bool fine=((GetAsyncKeyState(VK_SHIFT)&0x8000)!=0);
                const int direction=(upPressed && !downPressed)?1:((downPressed && !upPressed)?-1:0);
                if(homePressed)
                {
                    if(g_deckBuildHeightOffset!=0.0f)
                    {
                        g_deckBuildHeightOffset=0.0f;
                        g_lastLoggedDeckBuildHeightOffset=0.0f;
                        std::ostringstream ev;
                        ev<<"VEHICLE_DECK_BUILD_HEIGHT offset="<<g_deckBuildHeightOffset<<" deckY="<<(topY+g_deckBuildHeightOffset)<<" reset=1";
                        Record(ev.str());
                    }
                }
                else if(direction!=0)
                {
                    g_deckBuildHeightOffset=DeckChildMotion::StepDeckBuildHeightOffset(g_deckBuildHeightOffset,direction,fine,dtSeconds);
                    const float diff=g_deckBuildHeightOffset-g_lastLoggedDeckBuildHeightOffset;
                    if(diff>=0.25f || diff<=-0.25f)
                    {
                        g_lastLoggedDeckBuildHeightOffset=g_deckBuildHeightOffset;
                        std::ostringstream ev;
                        ev<<"VEHICLE_DECK_BUILD_HEIGHT offset="<<g_deckBuildHeightOffset<<" deckY="<<(topY+g_deckBuildHeightOffset);
                        Record(ev.str());
                    }
                }
            }
            const bool keepMountPose=PreservesMountPitch(p->buildDataPtr);
            if(snapToDeckY && !keepMountPose)
                hit.position.y=topY+g_deckBuildHeightOffset;
            // Force non-terrain group and vertical normal so native PreviewUpdate does
            // not drop pos.y to terrain height or mark deck edges unbuildable on slope.
            hit._group=9;
            if(!keepMountPose)
            {
                hit.normal=Ogre::Vector3::UNIT_Y;
                p->matchSlope=false;
            }
            g_deckPreviewHosts[p]=host->getHandle();
            const float effectiveDeckTopY=matchedMountNode?topY:(topY+g_deckBuildHeightOffset);
            DeckBuildScope scope(p,host,effectiveDeckTopY);
            g_deckPlacementUpdateOriginal(p,hit,right,left);
        }
        else
        {
            g_deckPreviewHosts.erase(p);
            g_deckPlacementUpdateOriginal(p,hit,right,left);
        }
    }

    bool __fastcall DeckNavPosValidHook(NavMesh* self,const Ogre::Vector3& pos)
    {
        const VehicleCollision::Vector pt(pos.x,pos.y,pos.z);
        if(pt.finite() && g_deckBuildReady && g_activeDeckHost && OwnVehicle(g_activeDeckHost) &&
            PointInsideVehicleBuildXZ(g_activeDeckHost,pos,DeckFootprintExtraMargin(g_activeDeckHost)) &&
            pos.y>=g_activeDeckTopY-80.0f && pos.y<=g_activeDeckTopY+180.0f)
        {
            return true;
        }
        if(pt.finite() && g_deckBuildReady && !g_activeDeckHost && InGame() && !g_deckPreviewHosts.empty())
        {
            for(std::map<PreviewBuilding*,hand>::const_iterator it=g_deckPreviewHosts.begin();it!=g_deckPreviewHosts.end();++it)
            {
                Building* host=it->second.getBuilding();
                if(!OwnVehicle(host)) continue;
                float topY=0.0f;
                if(ComputeVehicleDeckTopY(host,pos,topY) &&
                    PointInsideVehicleBuildXZ(host,pos,DeckFootprintExtraMargin(host)) &&
                    pos.y>=topY-80.0f && pos.y<=topY+180.0f)
                    return true;
            }
        }
        if(g_navPosValidOriginal(self,pos)) return true;
        if(pt.finite() && !g_activeDeckHost && InterlockedCompareExchange(&NativeDeckCharacter::registry.enabled,0,0)!=0)
        {
            DeckContext owner=NativeDeckCharacter::registry.get();
            if(owner && owner->deck.sourceReady())
            {
                const NativeDeckCharacter::Vector& plat=owner->platformPosition;
                if(fabs(pt.x-plat.x)<=1200.0 && fabs(pt.z-plat.z)<=1200.0 &&
                    pt.y>=plat.y-80.0 && pt.y<=plat.y+420.0)
                {
                    const bool usePrivateDeck=ShouldUsePrivateDeckPoint(pos);
                    NativeDeckCharacter::Guard guard(owner->mutex);
                    try
                    {
                        NativeDeckCharacter::Vector hit;
                        const NativeDeckCharacter::Vector queryPt(pt.x,pt.y,pt.z);
                        if(owner->deck.closest(queryPt,hit,NativeDeckCharacter::Vector(2.5,4.0,2.5))!=~0U &&
                            fabs(hit.y-pt.y)<=3.5)
                            return true;
                        if(usePrivateDeck &&
                            owner->deck.closest(queryPt,hit,NativeDeckCharacter::Vector(12.0,24.0,12.0))!=~0U &&
                            DeckChildMotion::ElevatedTargetAccepted(pt.x,pt.y,pt.z,hit.x,hit.y,hit.z,1296.0,-10.0,36.0))
                            return true;
                    }
                    catch(...) {}
                }
            }
        }
        return false;
    }

    float __fastcall DeckTerrainRendererHeightHook(const Ogre::Vector3& pos)
    {
        if(g_deckBuildReady && g_activeDeckPreview && g_activeDeckHost && OwnVehicle(g_activeDeckHost) &&
            PointInsideVehicleBuildXZ(g_activeDeckHost,pos,DeckFootprintExtraMargin(g_activeDeckHost)))
        {
            double resolved=0.0;
            if(DeckPlacementSnap::ResolveDeckTerrainRendererHeight(pos.y,g_activeDeckTopY,true,resolved))
                return static_cast<float>(resolved);
        }
        if(g_deckBuildReady && InGame() && !g_activeDeckHost && !g_deckPreviewHosts.empty())
        {
            for(std::map<PreviewBuilding*,hand>::const_iterator it=g_deckPreviewHosts.begin();it!=g_deckPreviewHosts.end();++it)
            {
                Building* host=it->second.getBuilding();
                if(!OwnVehicle(host)) continue;
                float topY=0.0f;
                double resolved=0.0;
                if(ComputeVehicleDeckTopY(host,pos,topY) &&
                    PointInsideVehicleBuildXZ(host,pos,DeckFootprintExtraMargin(host)) &&
                    DeckPlacementSnap::ResolveDeckTerrainRendererHeight(pos.y,topY,false,resolved))
                    return static_cast<float>(resolved);
            }
        }
        return g_terrRendererHeightOriginal(pos);
    }

    float __fastcall DeckPreviewCenterHeightHook(PreviewBuilding* self)
    {
        if(g_deckBuildReady && self && g_activeDeckPreview==self && g_activeDeckHost && OwnVehicle(g_activeDeckHost) &&
            PointInsideVehicleBuildXZ(g_activeDeckHost,self->pos,DeckFootprintExtraMargin(g_activeDeckHost)))
        {
            if(fabs(self->pos.y-g_activeDeckTopY)<=35.0f) return g_activeDeckTopY;
            if(self->pos.y>g_activeDeckTopY+35.0f && self->pos.y<=g_activeDeckTopY+140.0f) return self->pos.y;
        }
        return g_previewCenterHeightOriginal(self);
    }

    float DeckGroundHeightHook(PreviewBuilding::Footprint* f,const Ogre::Vector3& position)
    {
        if(g_deckBuildReady && f && f->parent)
        {
            Building* host=NULL;
            float deckTopY=g_activeDeckTopY;
            if(g_activeDeckPreview && f->parent==g_activeDeckPreview && OwnVehicle(g_activeDeckHost))
                host=g_activeDeckHost;
            else
            {
                const std::map<PreviewBuilding*,hand>::const_iterator it=g_deckPreviewHosts.find(f->parent);
                if(it!=g_deckPreviewHosts.end())
                {
                    host=it->second.getBuilding();
                    if(OwnVehicle(host) && !ComputeVehicleDeckTopY(host,position,deckTopY))
                        host=NULL;
                }
            }
            if(OwnVehicle(host) && PointInsideVehicleBuildXZ(host,position,DeckFootprintExtraMargin(host)))
            {
                if(PreservesMountPitch(f->parent->buildDataPtr)) return f->parent->pos.y;
                return deckTopY;
            }
        }
        return g_deckGroundHeightOriginal(f,position);
    }

    bool DeckBuildNoCollideHook(PreviewBuilding* self,RootObject* what,NxShape* shape,bool node)
    {
        if(g_deckBuildReady && self && self->buildDataPtr && !VehicleCatalog::Drivable(self->buildDataPtr->stringID) && what)
        {
            Building* wb=what->getHandle().getBuilding();
            Building* host=g_activeDeckPreview==self?g_activeDeckHost:NULL;
            if(!host)
            {
                const std::map<PreviewBuilding*,hand>::const_iterator it=g_deckPreviewHosts.find(self);
                if(it!=g_deckPreviewHosts.end()) host=it->second.getBuilding();
            }
            if(wb && OwnVehicle(host))
            {
                if(wb==host) return true;
                // Never grant a general exemption to other ships or deck buildings.
                if(IsDuplicateVehicleClone(host,wb) && TemplateID(host)==TemplateID(wb) &&
                    host->rootNode && wb->rootNode && (host->pos-wb->pos).squaredLength()<=0.01f &&
                    fabs(host->getOrientation().Dot(wb->getOrientation()))>0.99999f &&
                    PlayerShipTown(host) && TargetKey(host->_town)==TargetKey(wb->_town)) return true;
                const bool ignored=g_deckBuildNoCollideOriginal(self,what,shape,node);
                static DWORD lastBlock=0;
                const DWORD now=GetTickCount();
                if(!ignored && now-lastBlock>=1500UL)
                {
                    lastBlock=now;
                    std::ostringstream ev; ev<<"VEHICLE_DECK_CONTACT host="<<VehicleUID(host)
                        <<" other="<<VehicleUID(wb)<<" template="<<TemplateID(wb)
                        <<" container="<<wb->getHandle().container<<" index="<<wb->getHandle().index;
                    Record(ev.str());
                }
                return ignored;
            }
        }
        return g_deckBuildNoCollideOriginal(self,what,shape,node);
    }

    bool DeckBuildVerifyHook(PreviewBuilding* self)
    {
        if(g_deckBuildReady && self && self->buildDataPtr && !self->isFurnitureOf && !self->isIndoors &&
            !VehicleCatalog::Drivable(self->buildDataPtr->stringID))
        {
            Building* host=(g_activeDeckPreview==self)?g_activeDeckHost:NULL;
            if(!OwnVehicle(host))
            {
                const std::map<PreviewBuilding*,hand>::const_iterator it=g_deckPreviewHosts.find(self);
                if(it!=g_deckPreviewHosts.end()) host=it->second.getBuilding();
            }
            if(OwnVehicle(host) && host->isPhysical())
            {
                float deckTopY=g_activeDeckTopY;
                ComputeVehicleDeckTopY(host,self->pos,deckTopY);
                const bool keepMountPose=PreservesMountPitch(self->buildDataPtr);
                const float effectiveDeckTopY=keepMountPose?self->pos.y:(deckTopY+g_deckBuildHeightOffset);
                const bool suppressTown=g_deckTownHookReady &&
                    PointInsideVehicleBuildXZ(host,self->pos,keepMountPose?DeckFootprintExtraMargin(host):0.0) &&
                    fabs(self->pos.y-effectiveDeckTopY)<90.0f;
                DeckBuildScope scope(self,host,effectiveDeckTopY);
                DeckTownSuppressScope townScope(suppressTown);
                const bool ok=g_deckBuildVerifyOriginal(self);
                const DWORD now=GetTickCount();
                if(static_cast<DWORD>(now-g_deckBuildLogStamp)>=2000UL)
                {
                    g_deckBuildLogStamp=now;
                    std::ostringstream ev;
                    ev<<"VEHICLE_DECK_BUILD_VERIFY ok="<<(ok?1:0)<<" template="<<self->buildDataPtr->stringID
                      <<" host="<<VehicleUID(host)<<" townContainer="<<host->_town.container
                      <<" col="<<(self->collisionOK?1:0)<<" char="<<(self->charactersOK?1:0)
                      <<" blk="<<(self->blockedBuildings?1:0)<<" floor="<<(self->floorOk?1:0)
                      <<" slope="<<(self->slopeOK?1:0)<<" valid="<<(self->validGround?1:0)
                      <<" nodes="<<(self->nodesOk?1:0)<<" ind="<<(self->indoorsOK?1:0)
                      <<" abv="<<self->spaceAbove<<" blw="<<self->spaceBelow
                      <<" inTown="<<(self->inTown?1:0)<<" townSuppressed="<<(suppressTown?1:0)
                      <<" snap="<<(self->isCurrentlySnapped?1:0)
                      <<" deckY="<<effectiveDeckTopY<<" offset="<<g_deckBuildHeightOffset;
                    Record(ev.str());
                }
                return ok;
            }
        }
        return g_deckBuildVerifyOriginal(self);
    }

    void VehicleLevelBoundsHook(PreviewBuilding* p)
    {
        if(g_vehicleLevelReady && p && p->buildDataPtr && p->parentNode && !p->isFurnitureOf && !p->isIndoors)
        {
            g_buildPreviewStamp=GetTickCount();
            const bool isVehicle=VehicleCatalog::Drivable(p->buildDataPtr->stringID) && !p->furniture && !p->exteriorFurniture;
            const std::map<PreviewBuilding*,hand>::const_iterator tracked=g_deckPreviewHosts.find(p);
            const bool onTrackedDeck=(tracked!=g_deckPreviewHosts.end() && OwnVehicle(tracked->second.getBuilding()));
            Building* host=NULL;float deckTopY=0.0f;
            const bool onFloatingDeck=!VehicleCatalog::Drivable(p->buildDataPtr->stringID) &&
                (onTrackedDeck || FindSupportingVehicleBuild(p->pos,host,deckTopY,0.0));
            if(isVehicle)
            {
                try
                {
                    const Ogre::Quaternion before=p->parentNode->getOrientation();Ogre::Quaternion level;double yaw=0;
                    if(LevelRotation(before,level,yaw))
                    {
                        if(fabs(before.x)>1e-7 || fabs(before.z)>1e-7 || fabs(before.Dot(level))<0.9999999f)
                            p->parentNode->setOrientation(level);
                        p->rot=level;p->yaw=static_cast<float>(yaw*57.29577951308232);p->matchSlope=false;
                        if(p->buildDataPtr->stringID=="100005-FloatingBaseMovementLab.mod")
                        {
                            Ogre::Vector3 cur=p->parentNode->getPosition();
                            float safeY=0.0f;double maxTerrain=0.0;
                            if(ComputeSkyFortressSafeY(cur,level,safeY,maxTerrain) && cur.y<safeY)
                            { cur.y=safeY;p->parentNode->setPosition(cur);p->pos=cur; }
                        }
                    }
                }
                catch(const std::exception& e) { Record(std::string("VEHICLE_LEVEL_PREVIEW_ERROR ")+e.what()); }
            }
            else if(onFloatingDeck && !PreservesMountPitch(p->buildDataPtr))
            {
                try
                {
                    // Strip only pitch/roll so DeckGroundHeightHook & native yawBy/RMB rotation run freely.
                    const Ogre::Quaternion before=p->parentNode->getOrientation();
                    if(fabs(before.x)>1e-5f || fabs(before.z)>1e-5f)
                    {
                        Ogre::Quaternion level;double yaw=0;
                        if(LevelRotation(before,level,yaw))
                        { p->parentNode->setOrientation(level);p->rot=level; }
                    }
                    p->matchSlope=false;
                }
                catch(const std::exception& e) { Record(std::string("VEHICLE_LEVEL_PREVIEW_ERROR ")+e.what()); }
            }
        }
        g_vehicleLevelBoundsOriginal(p);
    }

    Building* VehicleLevelFactoryHook(RootObjectFactory* factory,GameData* data,Ogre::Vector3 position,TownBase* town,Faction* owner,
        Ogre::Quaternion rotation,FactoryCallbackInterface* callback,Layout* furniture,Building* door,GameSaveState* save,
        Building* indoors,bool invisible,bool completed,bool foliage,int floor,bool outside)
    {
        bool checkDeckChild=false;
        if(g_vehicleLevelReady && reinterpret_cast<intptr_t>(_ReturnAddress())==g_vehicleLevelFactoryCaller &&
            data && ou && ou->player && owner==ou->player->getFaction() &&
            !save && !furniture && !door && !indoors && !invisible && !foliage)
        {
            const bool isVehicle=VehicleCatalog::Drivable(data->stringID);
            if(isVehicle)
            {
                Ogre::Quaternion level;double yaw=0;
                if(!LevelRotation(rotation,level,yaw))
                { Record("VEHICLE_LEVEL_CREATE_REJECT invalidRotation=1");return NULL; }
                rotation=level;
                std::ostringstream event;event<<"VEHICLE_LEVEL_CREATE yaw="<<yaw<<" pitch=0 roll=0 newPlayerPreview=1 savedObjectsChanged=0";
                if(data->stringID=="100005-FloatingBaseMovementLab.mod")
                {
                    float safeY=0.0f;double maxTerrain=0.0;
                    if(ComputeSkyFortressSafeY(position,level,safeY,maxTerrain))
                    {
                        const float beforeY=position.y;
                        if(position.y<safeY) position.y=safeY;
                        event<<" elevatedFrom="<<beforeY<<" elevatedTo="<<position.y<<" maxTerrain="<<maxTerrain;
                    }
                }
                Record(event.str());
            }
            else
            {
                // Note: RootObjectFactory receives terrain-relative position.y; never overwrite position.y here.
                checkDeckChild=true;
                Building* hostXZ=NULL;
                Building* controlled=g_target.getBuilding();
                if(OwnVehicle(controlled) && PointInsideVehicleBuildXZ(controlled,position,DeckFootprintExtraMargin(controlled))) hostXZ=controlled;
                else
                {
                    for(std::map<std::string,hand>::const_iterator it=g_vehicles.begin();it!=g_vehicles.end();++it)
                    {
                        Building* vb=it->second.getBuilding();
                        if(OwnVehicle(vb) && PointInsideVehicleBuildXZ(vb,position,DeckFootprintExtraMargin(vb))) { hostXZ=vb;break; }
                    }
                }
                if(hostXZ)
                {
                    if(!PreservesMountPitch(data) && (fabs(rotation.x)>1e-5f || fabs(rotation.z)>1e-5f))
                    {
                        Ogre::Quaternion level;double yaw=0;
                        if(LevelRotation(rotation,level,yaw)) rotation=level;
                    }
                    Town* shipTown=PlayerShipTown(hostXZ);
                    if(shipTown && town!=shipTown) town=shipTown;
                }
            }
        }
        if(save && data && !door && !furniture && g_roomLoad.active())
        {
            try { if(ShouldSkipStaleSavedBuilding(save,data,position)) return NULL; }
            catch(...) { Record("DECK_ROOM_UNVERIFIED stale duplicate check failed"); }
        }
        Building* created=g_vehicleLevelFactoryOriginal(factory,data,position,town,owner,rotation,callback,furniture,door,save,indoors,
            invisible,completed,foliage,floor,outside);
        if(save && created && !door && !furniture && g_roomLoad.active())
        {
            try { RememberLoadedRoom(save,created); }
            catch(...) { Record("DECK_ROOM_UNVERIFIED saved room metadata unavailable"); }
        }
        if(checkDeckChild && created && data)
        {
            Building* deckHost=NULL;float deckTopY=0.0f;
            if(FindSupportingVehicleBuild(created->pos,deckHost,deckTopY,20.0))
            {
                RegisterDeckChildBuilding(deckHost,created);
                std::vector<Building*> placedOne(1,created);
                RepairDeckChildUsageNodesY(deckHost,placedOne);
                std::ostringstream placed;
                placed<<"VEHICLE_DECK_BUILDING_PLACED template="<<data->stringID
                      <<" host="<<VehicleUID(deckHost)
                      <<" pos=("<<created->pos.x<<','<<created->pos.y<<','<<created->pos.z<<')'
                      <<" sameTown="<<(TargetKey(created->_town)==TargetKey(deckHost->_town))<<" deckY="<<deckTopY<<" hasInterior="<<(created->myInterior?1:0);
                Record(placed.str());
            }
            else if(PreservesMountPitch(data))
            {
                Building* mountedHost=created->getMountedBuilding().getBuilding();
                if(OwnVehicle(mountedHost))
                {
                    RegisterDeckChildBuilding(mountedHost,created);
                    std::ostringstream placed;
                    placed<<"VEHICLE_DECK_BUILDING_PLACED template="<<data->stringID
                          <<" host="<<VehicleUID(mountedHost)
                          <<" pos=("<<created->pos.x<<','<<created->pos.y<<','<<created->pos.z<<')'
                          <<" sameTown="<<(TargetKey(created->_town)==TargetKey(mountedHost->_town))
                          <<" mounted=1 hasInterior="<<(created->myInterior?1:0);
                    Record(placed.str());
                }
            }
        }
        return created;
    }

    void InstallVehicleLevel()
    {
        const intptr_t base=reinterpret_cast<intptr_t>(GetModuleHandleW(NULL));bool verified=false;
#include "VehicleLevelSignatures.inc"
        if(!verified || offsetof(PreviewBuilding,parentNode)!=8 || offsetof(PreviewBuilding,pos)!=0x10C || offsetof(PreviewBuilding,rot)!=0x118 ||
            offsetof(PreviewBuilding,buildDataPtr)!=0xF8 || offsetof(physHit,_group)!=0x50)
        { Record("VEHICLE_LEVEL_DISABLED native construction contract mismatch");return; }
        g_vehicleLevelFactoryCaller=base+0x4D6DE5;
        g_vehicleLevelReady=KenshiLib::SUCCESS==KenshiLib::AddHook(base+0x4D3240,VehicleLevelBoundsHook,&g_vehicleLevelBoundsOriginal) &&
            KenshiLib::SUCCESS==KenshiLib::AddHook(base+0x57C1E0,VehicleLevelFactoryHook,&g_vehicleLevelFactoryOriginal);
        Record(g_vehicleLevelReady?"VEHICLE_LEVEL_READY previewAndFactory=1 yawRetained=1 pitchRollRemoved=1 dedicatedOnly=1 savedObjectsChanged=0":
            "VEHICLE_LEVEL_DISABLED hook installation incomplete");

        if(g_vehicleLevelReady) InstallRoomLoad(base);
        const bool sigPlacement=MatchesCode(base+0x4D4990,0x337,0xE7AA513AU);
        const bool sigGround=MatchesCode(base+0x4D15F0,0x14C,0x11708AA9U);
        const bool sigNoCollide=MatchesCode(base+0x4D0A10,0x4F,0xC954541DU);
        const bool sigVerify=MatchesCode(base+0x4DAFB0,0x155F,0x3E70F874U);
        const bool sigDtor=MatchesCode(base+0x4D51B0,0x1A4,0x672CA4A2U);
        const bool sigOk=sigPlacement && sigGround && sigNoCollide && sigVerify && sigDtor;
        bool hPlacement=false,hGround=false,hNoCollide=false,hVerify=false,hDtor=false;
        if(sigOk)
        {
            hPlacement=KenshiLib::SUCCESS==KenshiLib::AddHook(base+0x4D4990,DeckPlacementUpdateHook,&g_deckPlacementUpdateOriginal);
            hGround=KenshiLib::SUCCESS==KenshiLib::AddHook(base+0x4D15F0,DeckGroundHeightHook,&g_deckGroundHeightOriginal);
            hNoCollide=KenshiLib::SUCCESS==KenshiLib::AddHook(base+0x4D0A10,DeckBuildNoCollideHook,&g_deckBuildNoCollideOriginal);
            hVerify=KenshiLib::SUCCESS==KenshiLib::AddHook(base+0x4DAFB0,DeckBuildVerifyHook,&g_deckBuildVerifyOriginal);
            hDtor=KenshiLib::SUCCESS==KenshiLib::AddHook(base+0x4D51B0,DeckPreviewDestructorHook,&g_deckPreviewDestructorOriginal);
        }
        g_deckBuildReady=sigOk && hPlacement && hGround && hNoCollide && hVerify && hDtor;
        if(g_deckBuildReady && MatchesCode(base+0x4DCD10,0x40,0xC0AEF46BU))
            g_deckMountSnapReady=(KenshiLib::SUCCESS==KenshiLib::AddHook(base+0x4DCD10,DeckMountSnapHook,&g_deckMountSnapOriginal));
        const bool sigTown=
            MatchesCode(base+0x927040,0x40,0x5FDD7EC6U) &&
            MatchesCode(base+0x9279C0,0x40,0x7930522AU) &&
            MatchesCode(base+0x4D6300,0x40,0x7CF746D4U);
        bool hNearest=false,hRadius=false,hFigureOut=false;
        if(sigTown && g_deckBuildReady)
        {
            hNearest=KenshiLib::SUCCESS==KenshiLib::AddHook(base+0x927040,DeckNearestTownHook,&g_nearestTownOriginal);
            hRadius=KenshiLib::SUCCESS==KenshiLib::AddHook(base+0x9279C0,DeckNearestRadiusTownHook,&g_nearestRadiusTownOriginal);
            hFigureOut=KenshiLib::SUCCESS==KenshiLib::AddHook(base+0x4D6300,DeckFigureOutTownHook,&g_figureOutTownOriginal);
        }
        g_deckTownHookReady=sigTown && hNearest && hRadius && hFigureOut;
        bool hPosValid=false,hTerrRenderer=false,hCenterH=false;
        if(g_deckBuildReady)
        {
            if(HMODULE kenshiLib=GetModuleHandleW(L"KenshiLib.dll"))
            {
                if(void* stub=reinterpret_cast<void*>(GetProcAddress(kenshiLib,"?getPositionValid@NavMesh@@QEAA_NAEBVVector3@Ogre@@@Z")))
                    if(const intptr_t real=KenshiLib::GetRealAddress(stub))
                        hPosValid=(KenshiLib::SUCCESS==KenshiLib::AddHook(real,DeckNavPosValidHook,&g_navPosValidOriginal));
                if(void* stub=reinterpret_cast<void*>(GetProcAddress(kenshiLib,"?getTerrainWithWaterHeightFromRenderer@UtilityT@@SAMAEBVVector3@Ogre@@@Z")))
                    if(const intptr_t real=KenshiLib::GetRealAddress(stub))
                        hTerrRenderer=(KenshiLib::SUCCESS==KenshiLib::AddHook(real,DeckTerrainRendererHeightHook,&g_terrRendererHeightOriginal));
                if(void* stub=reinterpret_cast<void*>(GetProcAddress(kenshiLib,"?getTerrainHeightAtCenter@PreviewBuilding@@UEAAMXZ")))
                    if(const intptr_t real=KenshiLib::GetRealAddress(stub))
                        hCenterH=(KenshiLib::SUCCESS==KenshiLib::AddHook(real,DeckPreviewCenterHeightHook,&g_previewCenterHeightOriginal));
            }
        }
        std::ostringstream ev;
        ev<<(g_deckBuildReady?"VEHICLE_DECK_BUILD_READY":"VEHICLE_DECK_BUILD_DISABLED")
          <<" sig="<<(sigOk?1:0)
          <<" placement="<<(hPlacement?1:0)<<" ground="<<(hGround?1:0)
          <<" noCollide="<<(hNoCollide?1:0)<<" verify="<<(hVerify?1:0)<<" dtor="<<(hDtor?1:0)
          <<" townHooks="<<(g_deckTownHookReady?1:0)
          <<" posValid="<<(hPosValid?1:0)<<" terrRenderer="<<(hTerrRenderer?1:0)<<" centerH="<<(hCenterH?1:0)
          <<" mountSnap="<<(g_deckMountSnapReady?1:0);
        Record(ev.str());
    }
