// SPDX-License-Identifier: GPL-3.0-or-later
// Visual rig for drivable vehicles (Twin gas cells, pivoting outboard rotors and independent feet
// on SkyFortress, bow helm console, stern ladder).
// Attached via dynamic Ogre SceneNodes only: zero physics/navmesh impact.
    struct VehicleVisualRig
    {
        hand target;
        Ogre::SceneManager* scene;
        Ogre::SceneNode* root;
        Ogre::SceneNode* gimbalNodes[8];
        Ogre::SceneNode* bladeNodes[8];
        float turbineSide[8];
        float bladeDir[8];
        TurbineDynamics::BankState turbines[8];
        int bladeCount;
        struct StationFan
        {
            Ogre::SceneNode *boom,*mast,*hub,*rotor;
            StationFan():boom(NULL),mast(NULL),hub(NULL),rotor(NULL) {}
        } fans[4];
        Ogre::SceneNode* props[4];
        Ogre::SceneNode *booms[4],*masts[4],*rams[4];
        Ogre::SceneNode* cableSegs[VehicleAltitude::MOORING_CABLE_COUNT][VehicleAltitude::MOORING_CATENARY_SEGMENTS];
        Ogre::SceneNode* cableAnchors[VehicleAltitude::MOORING_CABLE_COUNT];
        VehicleAltitude::MooringPlan mooringPlan;
        bool mooringVisualActive;
        enum { MAX_PUMP_HOSES = 4 };
        Ogre::SceneNode* pumpIntakes[MAX_PUMP_HOSES];
        Ogre::SceneNode* pumpHoseSegs[MAX_PUMP_HOSES][VehicleAltitude::MOORING_CATENARY_SEGMENTS];
        int hosesBuilt,hosesActive;
        DWORD hoseFailure;
        float pumpHoseDeploy;
        enum { STAIR_SECTIONS = 4, STAIR_MAX_APRONS = 4 };
        Ogre::SceneNode *stairRoot,*stairGantry,*stairApron,*stairCableL,*stairCableR;
        Ogre::SceneNode *stairSections[STAIR_SECTIONS],*stairApronPool[STAIR_MAX_APRONS];
        bool stairPoolReady;
        VehicleVisualUpdates::StairState stairs;
        std::vector<Ogre::Entity*> stairEntities;
        struct StairDeckSlab
        {
            Ogre::SceneNode* node;
            Ogre::Vector3 finalPos,finalScale;
            Ogre::Quaternion finalRot;
            StairDeckSlab():node(NULL),finalPos(Ogre::Vector3::ZERO),finalScale(Ogre::Vector3::UNIT_SCALE),finalRot(Ogre::Quaternion::IDENTITY) {}
        };
        std::vector<StairDeckSlab> stairAprons;
        Ogre::Vector3 stairOriginLocal,stairHingeLocal;
        Ogre::Quaternion stairBaseRot;
        float stairPitch,stairTotalLen,stairUpperLen,stairLowerLen,stairWalkWidth;
        bool stairFromWinch;
        VehicleStation::Outboard outboard;
        float extension;
        int propCount,fanCount;
        float propAngle,windAngle,windAge,windDirection,windSpeed;
        bool large;
        bool hasHull;
        bool windmillMaterial;
        std::vector<Ogre::SceneNode*> allNodes;
        std::vector<Ogre::Entity*> entities;
        VehicleVisualRig() : scene(NULL), root(NULL), bladeCount(0), mooringVisualActive(false),
            hosesBuilt(0), hosesActive(0), hoseFailure(0), pumpHoseDeploy(0.0f),
            stairRoot(NULL), stairGantry(NULL), stairApron(NULL),
            stairCableL(NULL), stairCableR(NULL), stairPoolReady(false),
            stairOriginLocal(Ogre::Vector3::ZERO), stairHingeLocal(Ogre::Vector3::ZERO),
            stairBaseRot(Ogre::Quaternion::IDENTITY), stairPitch(0.9425f), stairTotalLen(100.0f),
            stairUpperLen(56.0f), stairLowerLen(54.0f), stairWalkWidth(36.0f), stairFromWinch(false),
            propCount(0), fanCount(0), propAngle(0), windAngle(0), windAge(1),
            windDirection(0), windSpeed(0), large(false), hasHull(false), windmillMaterial(false)
        {
            extension=0;
            for(int i=0;i<STAIR_SECTIONS;++i) stairSections[i]=NULL;
            for(int i=0;i<STAIR_MAX_APRONS;++i) stairApronPool[i]=NULL;
            for(int i=0;i<MAX_PUMP_HOSES;++i)
            {
                pumpIntakes[i]=NULL;
                for(int s=0;s<VehicleAltitude::MOORING_CATENARY_SEGMENTS;++s) pumpHoseSegs[i][s]=NULL;
            }
            for(int i=0;i<VehicleAltitude::MOORING_CABLE_COUNT;++i)
            {
                cableAnchors[i]=NULL;
                for(int s=0;s<VehicleAltitude::MOORING_CATENARY_SEGMENTS;++s) cableSegs[i][s]=NULL;
            }
            for(int i=0;i<4;++i) booms[i]=masts[i]=rams[i]=NULL;
            for(int i=0;i<8;++i)
            {
                if(i<4) props[i]=NULL;
                gimbalNodes[i]=NULL;
                bladeNodes[i]=NULL;
                turbineSide[i]=1.0f;
                bladeDir[i]=1.0f;
            }
        }
    };
    std::map<std::string, VehicleVisualRig> g_vehicleVisuals;
    Ogre::SceneManager* g_wpScene=NULL;
    Ogre::SceneNode* g_wpNode=NULL;
    Ogre::SceneNode* g_wpBeamNode=NULL;
    Ogre::Entity* g_wpBeamEnt=NULL;
    Ogre::SceneNode* g_wpArrowNode=NULL;
    Ogre::Entity* g_wpArrowEnt=NULL;
    Ogre::SceneNode* g_wpRingNode=NULL;
    Ogre::Entity* g_wpRingEnt=NULL;
    Ogre::GpuProgramParametersSharedPtr g_wpBeamFp;
    Ogre::GpuProgramParametersSharedPtr g_wpBeamFpXray;
    Ogre::GpuProgramParametersSharedPtr g_wpArrowFpLit;
    Ogre::GpuProgramParametersSharedPtr g_wpArrowFpXray;
    Ogre::GpuProgramParametersSharedPtr g_wpRingFpLit;
    Ogre::GpuProgramParametersSharedPtr g_wpRingFpXray;
    float g_wpSpin=0.0f;
    bool g_wpBeaconLogged=false;

    bool g_hullResourcesReady=false;
    DWORD g_resourceAttempt=0;
    std::map<std::string,DWORD> g_rigFailures;

    const char* MissingVisualMesh(Ogre::ResourceGroupManager& rgm)
    {
        static const char* const files[]={
            "FBSkyAnchor.mesh","FBSkyBatteryCopper.mesh","FBSkyBatteryDetail.mesh","FBSkyBatteryGlow.mesh",
            "FBSkyBatteryPit.mesh","FBSkyBoom.mesh","FBSkyCable.mesh","FBSkyCorePiston.mesh",
            "FBSkyCoreRotor.mesh","FBSkyEnvelope.mesh","FBSkyGantry.mesh","FBSkyKeelIron.mesh",
            "FBSkyLowerAccent.mesh","FBSkyLowerCopper.mesh","FBSkyMast.mesh","FBSkyOxide.mesh",
            "FBSkyPatch.mesh","FBSkyPowerCopper.mesh","FBSkyPowerDetail.mesh","FBSkyPowerPit.mesh",
            "FBSkyRam.mesh","FBSkyScute.mesh","FBSkySheet.mesh","FBSkyStairDeck.mesh",
            "FBSkyStairFlight.mesh","FBSkySteamPuff.mesh","FBSkyWaterCopper.mesh","FBSkyWaterDetail.mesh",
            "FBSkyWaterPlate.mesh","FBSkyWaypointArrow.mesh","FBSkyWaypointRing.mesh","SkyFortressHull.mesh"
        };
        for(size_t i=0;i<sizeof(files)/sizeof(files[0]);++i)
            if(!rgm.resourceExistsInAnyGroup(files[i])) return files[i];
        return NULL;
    }

    bool OgreDirectory(const std::wstring& path,std::string& encoded)
    {
        const int len=WideCharToMultiByte(CP_ACP,0,path.c_str(),-1,NULL,0,NULL,NULL);
        if(len<=1) return false;
        encoded.resize(len);
        if(!WideCharToMultiByte(CP_ACP,0,path.c_str(),-1,&encoded[0],len,NULL,NULL)) return false;
        encoded.resize(len-1);
        std::vector<wchar_t> check(path.size()+1);
        return MultiByteToWideChar(CP_ACP,0,encoded.c_str(),-1,&check[0],static_cast<int>(check.size())) &&
            path==&check[0];
    }

    inline void EnsureSkyHullResourcePath()
    {
        if(g_hullResourcesReady) return;
        const DWORD now=GetTickCount();
        if(g_resourceAttempt && now-g_resourceAttempt<2000UL) return;
        g_resourceAttempt=now;
        try
        {
            Ogre::ResourceGroupManager& rgm=Ogre::ResourceGroupManager::getSingleton();
            if(!MissingVisualMesh(rgm)) { g_hullResourcesReady=true;return; }
            HMODULE selfMod=NULL;
            if(!GetModuleHandleExW(
                GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                reinterpret_cast<LPCWSTR>(&EnsureSkyHullResourcePath), &selfMod) || !selfMod) throw std::runtime_error("module unavailable");
            std::vector<wchar_t> wpath(32768);
            const DWORD n=GetModuleFileNameW(selfMod,&wpath[0],static_cast<DWORD>(wpath.size()));
            if(!n || n>=wpath.size()) throw std::runtime_error("module path unavailable");
            std::wstring dir(&wpath[0], n);
            const size_t slash=dir.find_last_of(L"\\/");
            if(slash==std::wstring::npos) return;
            dir.resize(slash+1);
            dir+=L"buildings\\SkyFortress";
            std::string apath;
            if(!OgreDirectory(dir,apath))
            {
                const DWORD count=GetShortPathNameW(dir.c_str(),&wpath[0],static_cast<DWORD>(wpath.size()));
                if(!count || count>=wpath.size() || !OgreDirectory(&wpath[0],apath))
                    throw std::runtime_error("resource directory not representable in Windows code page");
            }
            if(!rgm.resourceLocationExists(apath,"General"))
                rgm.addResourceLocation(apath, "FileSystem", "General", false);
            rgm.initialiseResourceGroup("General");
            const char* missing=MissingVisualMesh(rgm);
            g_hullResourcesReady=!missing;
            if(missing) Record(std::string("VEHICLE_RESOURCES_WAIT missing=")+missing);
            else Record("VEHICLE_RESOURCES_READY");
        }
        catch(const std::exception& e) { Record(std::string("VEHICLE_RESOURCES_WAIT error=")+e.what()); }
        catch(...) { Record("VEHICLE_RESOURCES_WAIT unknown_error"); }
    }

    inline bool EnsureSurfaceMaterial(const char* matName, const char* diffuseTex, const char* normalTex, float glossMult,float tiling=1.0f)
    {
        try
        {
            Ogre::MaterialManager& mm=Ogre::MaterialManager::getSingleton();
            Ogre::MaterialPtr mat=mm.getByName(matName);
            if(mat.isNull())
            {
                Ogre::MaterialPtr base=mm.getByName("StaticObject");
                if(base.isNull()) return false;
                mat=base->clone(matName, true, "General");
            }
            if(mat.isNull()) return false;
            mat->load();
            if(mat->getNumTechniques()==0) return false;
            Ogre::Technique* tech=mat->getTechnique(0);
            if(!tech || tech->getNumPasses()==0) return false;
            Ogre::Pass* pass=tech->getPass(0);
            if(!pass) return false;
            Ogre::TextureUnitState* diff=pass->getTextureUnitState("diffuseMap");
            if(!diff && pass->getNumTextureUnitStates()>0) diff=pass->getTextureUnitState(0);
            if(diff) diff->setTextureName(diffuseTex);
            Ogre::TextureUnitState* norm=pass->getTextureUnitState("normalMap");
            if(!norm && pass->getNumTextureUnitStates()>1) norm=pass->getTextureUnitState(1);
            if(norm) norm->setTextureName(normalTex);
            Ogre::TextureUnitState* metal=pass->getTextureUnitState("metalnessMap");
            if(!metal && pass->getNumTextureUnitStates()>2) metal=pass->getTextureUnitState(2);
            if(metal) metal->setTextureName("black.dds");
            if(!diff || !norm || !metal || !pass->hasFragmentProgram()) return false;
            if(pass->hasVertexProgram())
            {
                Ogre::GpuProgramParametersSharedPtr vp=pass->getVertexProgramParameters();
                if(!vp.isNull()) vp->setNamedConstant("tiling", Ogre::Vector2(tiling,tiling));
            }
            if(pass->hasFragmentProgram())
            {
                Ogre::GpuProgramParametersSharedPtr fp=pass->getFragmentProgramParameters();
                if(fp.isNull()) return false;
                fp->setNamedConstant("glossMult", glossMult);
            }
            return true;
        }
        catch(...) { return false; }
    }

    inline void ApplyEntityMaterial(Ogre::Entity* ent, const char* matName)
    {
        if(!ent || !matName) return;
        try { ent->setMaterialName(matName); }
        catch(...) {}
    }

    Ogre::GpuProgramParametersSharedPtr g_blueGlowFp;

    inline bool EnsureEmissiveMaterial(const char* matName, const char* diffuseTex, const char* normalTex, float brightness, float glossMult, float tiling=1.0f)
    {
        try
        {
            Ogre::MaterialManager& mm=Ogre::MaterialManager::getSingleton();
            Ogre::MaterialPtr mat=mm.getByName(matName);
            if(mat.isNull())
            {
                Ogre::MaterialPtr base=mm.getByName("Building_Emissive");
                if(base.isNull()) return false;
                mat=base->clone(matName, true, "General");
            }
            if(mat.isNull()) return false;
            mat->load();
            if(mat->getNumTechniques()==0) return false;
            Ogre::Technique* tech=mat->getTechnique(0);
            if(!tech || tech->getNumPasses()==0) return false;
            Ogre::Pass* pass=tech->getPass(0);
            if(!pass) return false;
            Ogre::TextureUnitState* diff=pass->getTextureUnitState("diffuseMap");
            if(!diff && pass->getNumTextureUnitStates()>0) diff=pass->getTextureUnitState(0);
            if(diff) diff->setTextureName(diffuseTex);
            Ogre::TextureUnitState* norm=pass->getTextureUnitState("normalMap");
            if(!norm && pass->getNumTextureUnitStates()>1) norm=pass->getTextureUnitState(1);
            if(norm) norm->setTextureName(normalTex);
            Ogre::TextureUnitState* metal=pass->getTextureUnitState("metalnessMap");
            if(!metal && pass->getNumTextureUnitStates()>2) metal=pass->getTextureUnitState(2);
            if(metal) metal->setTextureName("black.dds");
            if(pass->hasVertexProgram())
            {
                Ogre::GpuProgramParametersSharedPtr vp=pass->getVertexProgramParameters();
                if(!vp.isNull() && vp->_findNamedConstantDefinition("tiling", false))
                    vp->setNamedConstant("tiling", Ogre::Vector2(tiling, tiling));
            }
            if(pass->hasFragmentProgram())
            {
                Ogre::GpuProgramParametersSharedPtr fp=pass->getFragmentProgramParameters();
                if(fp.isNull()) return false;
                if(fp->_findNamedConstantDefinition("glossMult", false))
                    fp->setNamedConstant("glossMult", glossMult);
                if(fp->_findNamedConstantDefinition("brightness", false))
                    fp->setNamedConstant("brightness", brightness);
                if(std::strcmp(matName, "FBSkyBlueGlow")==0)
                    g_blueGlowFp=fp;
            }
            return true;
        }
        catch(...) { return false; }
    }

    inline void SetEmissiveBrightness(const char* matName, float brightness)
    {
        try
        {
            if(matName && std::strcmp(matName, "FBSkyBlueGlow")==0 && !g_blueGlowFp.isNull())
            {
                if(g_blueGlowFp->_findNamedConstantDefinition("brightness", false))
                    g_blueGlowFp->setNamedConstant("brightness", brightness);
                return;
            }
            Ogre::MaterialPtr mat=Ogre::MaterialManager::getSingleton().getByName(matName);
            if(mat.isNull() || mat->getNumTechniques()==0) return;
            Ogre::Technique* tech=mat->getTechnique(0);
            if(!tech || tech->getNumPasses()==0) return;
            Ogre::Pass* pass=tech->getPass(0);
            if(!pass || !pass->hasFragmentProgram()) return;
            Ogre::GpuProgramParametersSharedPtr fp=pass->getFragmentProgramParameters();
            if(!fp.isNull() && fp->_findNamedConstantDefinition("brightness", false))
                fp->setNamedConstant("brightness", brightness);
        }
        catch(...) {}
    }

    inline bool EnsureSteamMaterial(const char* matName, const char* steamTex)
    {
        try
        {
            Ogre::MaterialManager& mm=Ogre::MaterialManager::getSingleton();
            Ogre::MaterialPtr mat=mm.getByName(matName);
            if(mat.isNull())
            {
                const char* texName=Ogre::ResourceGroupManager::getSingleton().resourceExistsInAnyGroup(steamTex)?steamTex:"FBSkySteamPuff.dds";
                mat=mm.create(matName, "General");
                if(mat.isNull()) return false;
                Ogre::Pass* pass=mat->getTechnique(0)->getPass(0);
                pass->setVertexProgram("Basic_Texture_VP");
                pass->setFragmentProgram("Basic_Texture_FP");
                pass->setLightingEnabled(false);
                pass->setDepthCheckEnabled(true);
                pass->setDepthWriteEnabled(false);
                pass->setCullingMode(Ogre::CULL_NONE);
                pass->setSceneBlending(Ogre::SBT_TRANSPARENT_ALPHA);
                Ogre::TextureUnitState* tus=pass->createTextureUnitState(texName);
                if(tus) tus->setTextureAddressingMode(Ogre::TextureUnitState::TAM_CLAMP);
                if(pass->hasFragmentProgram())
                {
                    Ogre::GpuProgramParametersSharedPtr fp=pass->getFragmentProgramParameters();
                    if(!fp.isNull() && fp->_findNamedConstantDefinition("colour", false))
                        fp->setNamedConstant("colour", Ogre::Vector4(0.95f, 0.92f, 0.86f, 0.17f));
                }
            }
            mat->load();
            return true;
        }
        catch(...) { return false; }
    }

    void DestroyVisualRig(VehicleVisualRig& rig)
    {
        if(rig.scene)
        {
            if(rig.root)
            {
                try
                {
                    rig.root->removeAndDestroyAllChildren();
                    rig.scene->destroySceneNode(rig.root);
                }
                catch(...) {}
            }
            for(size_t i=0;i<rig.entities.size();++i)
            {
                if(rig.entities[i])
                {
                    try { rig.scene->destroyEntity(rig.entities[i]); }
                    catch(...) {}
                }
            }
        }
        rig.entities.clear();
        rig.allNodes.clear();
        rig.stairEntities.clear();
        rig.stairAprons.clear();
        rig.stairRoot=NULL;
        rig.stairGantry=rig.stairApron=rig.stairCableL=rig.stairCableR=NULL;
        for(int i=0;i<VehicleVisualRig::STAIR_SECTIONS;++i) rig.stairSections[i]=NULL;
        for(int i=0;i<VehicleVisualRig::STAIR_MAX_APRONS;++i) rig.stairApronPool[i]=NULL;
        rig.stairPoolReady=false;
        rig.stairs=VehicleVisualUpdates::StairState();
        rig.mooringVisualActive=false;
        rig.hosesBuilt=rig.hosesActive=0;rig.hoseFailure=0;
        rig.pumpHoseDeploy=0.0f;
        for(int i=0;i<VehicleVisualRig::MAX_PUMP_HOSES;++i)
        {
            rig.pumpIntakes[i]=NULL;
            for(int s=0;s<VehicleAltitude::MOORING_CATENARY_SEGMENTS;++s) rig.pumpHoseSegs[i][s]=NULL;
        }
        for(int i=0;i<VehicleAltitude::MOORING_CABLE_COUNT;++i)
        {
            rig.cableAnchors[i]=NULL;
            for(int s=0;s<VehicleAltitude::MOORING_CATENARY_SEGMENTS;++s) rig.cableSegs[i][s]=NULL;
        }
        rig.root=NULL;
        rig.scene=NULL;
        rig.bladeCount=0;
        rig.hasHull=false;
    }

    void ClearWaypointBeacon()
    {
        if(g_wpScene)
        {
            if(g_wpNode)
            {
                try { g_wpNode->removeAndDestroyAllChildren(); g_wpScene->destroySceneNode(g_wpNode); }
                catch(...) {}
            }
            if(g_wpBeamEnt)
            {
                try { g_wpScene->destroyEntity(g_wpBeamEnt); }
                catch(...) {}
            }
            if(g_wpArrowEnt)
            {
                try { g_wpScene->destroyEntity(g_wpArrowEnt); }
                catch(...) {}
            }
            if(g_wpRingEnt)
            {
                try { g_wpScene->destroyEntity(g_wpRingEnt); }
                catch(...) {}
            }
        }
        g_wpScene=NULL;
        g_wpNode=NULL;
        g_wpBeamNode=NULL;
        g_wpBeamEnt=NULL;
        g_wpArrowNode=NULL;
        g_wpArrowEnt=NULL;
        g_wpRingNode=NULL;
        g_wpRingEnt=NULL;
        g_wpBeamFp.setNull();
        g_wpBeamFpXray.setNull();
        g_wpArrowFpLit.setNull();
        g_wpArrowFpXray.setNull();
        g_wpRingFpLit.setNull();
        g_wpRingFpXray.setNull();
        g_wpBeaconLogged=false;
    }

    inline bool EnsureWaypointMaterial(
        const char* matName,
        const Ogre::Vector4& litCol,
        const Ogre::Vector4& xrayCol,
        bool cullNone,
        bool depthWritePass0,
        Ogre::GpuProgramParametersSharedPtr& outLitFp,
        Ogre::GpuProgramParametersSharedPtr& outXrayFp)
    {
        try
        {
            Ogre::MaterialManager& mm=Ogre::MaterialManager::getSingleton();
            Ogre::MaterialPtr mat=mm.getByName(matName);
            if(mat.isNull())
            {
                Ogre::MaterialPtr base=mm.getByName("debug_marker");
                if(base.isNull()) base=mm.getByName("greenbuilding");
                if(base.isNull()) return false;
                mat=base->clone(matName, true, "General");
                if(mat.isNull()) return false;
                if(mat->getNumTechniques()>0)
                {
                    Ogre::Technique* tech=mat->getTechnique(0);
                    if(tech && tech->getNumPasses()>0)
                    {
                        Ogre::Pass* pass0=tech->getPass(0);
                        if(pass0)
                        {
                            pass0->setSceneBlending(Ogre::SBT_TRANSPARENT_ALPHA);
                            pass0->setDepthWriteEnabled(depthWritePass0);
                            if(cullNone) pass0->setCullingMode(Ogre::CULL_NONE);
                        }
                    }
                    if(tech && tech->getNumPasses()>1)
                    {
                        Ogre::Pass* pass1=tech->getPass(1);
                        if(pass1 && cullNone)
                            pass1->setCullingMode(Ogre::CULL_NONE);
                    }
                }
            }
            mat->load();
            if(mat->getNumTechniques()>0)
            {
                Ogre::Technique* tech=mat->getTechnique(0);
                if(tech && tech->getNumPasses()>0)
                {
                    Ogre::Pass* pass0=tech->getPass(0);
                    if(outLitFp.isNull() && pass0 && pass0->hasFragmentProgram())
                        outLitFp=pass0->getFragmentProgramParameters();
                    if(!outLitFp.isNull() && outLitFp->_findNamedConstantDefinition("colour", false))
                        outLitFp->setNamedConstant("colour", litCol);
                }
                if(tech && tech->getNumPasses()>1)
                {
                    Ogre::Pass* pass1=tech->getPass(1);
                    if(outXrayFp.isNull() && pass1 && pass1->hasFragmentProgram())
                        outXrayFp=pass1->getFragmentProgramParameters();
                    if(!outXrayFp.isNull() && outXrayFp->_findNamedConstantDefinition("colour", false))
                        outXrayFp->setNamedConstant("colour", xrayCol);
                }
            }
            return true;
        }
        catch(...) { return false; }
    }

    struct FacilityVisualRig
    {
        hand target;
        Ogre::SceneManager* scene;
        Ogre::SceneNode* root;
        int kind; // 1 = PowerCore, 2 = BatteryBay, 3 = WaterPump
        Ogre::Entity* glowEnt;
        Ogre::SceneNode* rotors[2];
        Ogre::SceneNode* pistons[4];
        Ogre::SceneNode* steam[6];
        float phase;
        float spinSpeed;
        float steamAge[6];
        bool glowActive,coreInitialized;
        std::vector<Ogre::Entity*> entities;
        FacilityVisualRig()
            : scene(NULL), root(NULL), kind(0), glowEnt(NULL),
              phase(0.0f), spinSpeed(0.0f), glowActive(true),coreInitialized(false)
        {
            for(int i=0;i<2;++i) rotors[i]=NULL;
            for(int i=0;i<4;++i) pistons[i]=NULL;
            for(int i=0;i<6;++i) { steam[i]=NULL; steamAge[i]=static_cast<float>(i)/6.0f; }
        }
    };
    std::map<hand, FacilityVisualRig> g_facilityVisuals;
    // Only visual facilities are retained across frames. The motion/navigation
    // cache remains authoritative and is never populated from this list.
    struct VisualFacilities
    {
        std::vector<hand> handles;
        DWORD stamp;
        LONG physical;
        unsigned int frame;
        bool valid;
        VisualFacilities():stamp(0),physical(0),frame(0),valid(false) {}
    };
    unsigned int g_visualFrame=0;
    std::map<TargetKey,VisualFacilities> g_visualFacilities;
    std::map<TargetKey,DWORD> g_facilityFailures;

    const std::vector<hand>& VisualFacilityHandles(Building* ship,DWORD now)
    {
        VisualFacilities& list=g_visualFacilities[TargetKey(ship->getHandle())];
        list.frame=g_visualFrame;
        const LONG epoch=InterlockedCompareExchange(&g_deckChildPhysicalEpoch,0,0);
        // Coalesce bursts of unrelated world geometry changes while streaming.
        if(VehicleDiscovery::RefreshFacilities(list.valid,now-list.stamp,epoch!=list.physical))
        {
            std::vector<Building*> children;
            GetCachedDeckChildBuildings(ship,reinterpret_cast<intptr_t>(GetModuleHandleW(NULL)),children,false);
            list.valid=false;
            list.handles.clear();
            for(size_t i=0;i<children.size();++i)
            {
                Building* child=children[i];
                if(!child || child->isDestroyed()) continue;
                GameData* data=child->getGameData();
                if(data && VehicleCatalog::ShipFacility(data->stringID))
                    list.handles.push_back(child->getHandle());
            }
            list.physical=epoch;list.stamp=now;list.valid=true;
        }
        return list.handles;
    }

    Building* VisualFacility(const hand& h)
    {
        Building* b=h.getBuilding();
        if(!b || b->isDestroyed() || !b->isPhysical() || !(TargetKey(b->getHandle())==TargetKey(h))) return NULL;
        const Building::ConstructionState* state=b->getBuildState();
        return state && (!state->isComplete || state->isDismantled)?NULL:b;
    }

    float g_blueGlowPulsePhase=0.0f;

    Ogre::Entity* NewFacilityEntity(FacilityVisualRig& rig,Ogre::SceneNode* node,const char* mesh)
    {
        if(!node) throw std::runtime_error("facility node missing");
        Ogre::Entity* ent=rig.scene->createEntity(mesh,Ogre::ResourceGroupManager::AUTODETECT_RESOURCE_GROUP_NAME,Ogre::SCENE_DYNAMIC);
        if(!ent) throw std::runtime_error(mesh);
        rig.entities.push_back(ent);
        return ent;
    }

    void DestroyFacilityVisual(FacilityVisualRig& rig)
    {
        if(rig.scene)
        {
            if(rig.root)
            {
                try
                {
                    rig.root->removeAndDestroyAllChildren();
                    rig.scene->destroySceneNode(rig.root);
                }
                catch(...) {}
            }
            for(size_t i=0;i<rig.entities.size();++i)
            {
                if(rig.entities[i])
                {
                    try { rig.scene->destroyEntity(rig.entities[i]); }
                    catch(...) {}
                }
            }
        }
        rig.entities.clear();
        rig.glowEnt=NULL;
        for(int i=0;i<2;++i) rig.rotors[i]=NULL;
        for(int i=0;i<4;++i) rig.pistons[i]=NULL;
        for(int i=0;i<6;++i) rig.steam[i]=NULL;
        rig.root=NULL;
        rig.scene=NULL;
    }

    void ClearFacilityVisuals()
    {
        for(std::map<hand, FacilityVisualRig>::iterator it=g_facilityVisuals.begin();it!=g_facilityVisuals.end();++it)
            DestroyFacilityVisual(it->second);
        g_facilityVisuals.clear();g_visualFacilities.clear();g_facilityFailures.clear();
    }

    void ClearVehicleVisuals()
    {
        g_blueGlowFp.setNull();
        for(std::map<std::string, VehicleVisualRig>::iterator it=g_vehicleVisuals.begin();it!=g_vehicleVisuals.end();++it)
            DestroyVisualRig(it->second);
        g_vehicleVisuals.clear();
        g_rigFailures.clear();g_hullResourcesReady=false;g_resourceAttempt=0;
        ClearFacilityVisuals();
        ClearWaypointBeacon();
    }

    Ogre::Entity* AttachVisualEntity(VehicleVisualRig& rig, Ogre::SceneNode* node, const char* meshName)
    {
        if(!rig.scene || !node || !meshName) return NULL;
        Ogre::Entity* ent=rig.scene->createEntity(meshName,
            Ogre::ResourceGroupManager::AUTODETECT_RESOURCE_GROUP_NAME, Ogre::SCENE_DYNAMIC);
        if(!ent) throw std::runtime_error(meshName);
        rig.entities.push_back(ent);
        // Override only our rig instances. Native world windmills keep their materials.
        if(rig.windmillMaterial && std::strncmp(meshName,"windmill03",10)==0)
        {
            const char* material="FBWindmill03";
            try { ent->setMaterialName(material); }
            catch(...) { Record(std::string("VEHICLE_FAN_MATERIAL_ERROR mesh=")+meshName); }
        }
        node->attachObject(ent);
        return ent;
    }

    bool StationRigReady(Building* b)
    {
        std::map<std::string,VehicleVisualRig>::const_iterator it=g_vehicleVisuals.find(VehicleUID(b));
        return it!=g_vehicleVisuals.end() && it->second.target.getBuilding()==b && (it->second.large?it->second.propCount==4:it->second.fanCount==4);
    }

    Ogre::SceneNode* RigPart(VehicleVisualRig& rig,Ogre::SceneNode* parent,const char* mesh,
        const Ogre::Vector3& p,float scale)
    {
        Ogre::SceneNode* node=parent->createChildSceneNode(Ogre::SCENE_DYNAMIC,p,Ogre::Quaternion::IDENTITY);
        if(!node) throw std::runtime_error("rig node missing");
        node->setScale(scale,scale,scale);
        if(mesh && !AttachVisualEntity(rig,node,mesh)) throw std::runtime_error(mesh);
        return node;
    }

    void CreateAuxiliaryFans(VehicleVisualRig& rig,bool large)
    {
        rig.large=large;
        const Ogre::Quaternion aft(Ogre::Degree(180),Ogre::Vector3::UNIT_Y);
        const Ogre::Quaternion shaft(Ogre::Degree(-90),Ogre::Vector3::UNIT_X);
        // Leave the middle clear for the boarding steps. Paired, five-bladed
        // stern propellers sit on short horizontal trusses through the transom.
        for(int i=0;i<(large?4:2);++i)
        {
            const float sign=(i%2)?1.0f:-1.0f;
            const float x=sign*(large?(i<2?112.0f:310.0f):63.0f);
            const float y=large?-30.0f:3.0f;
            const float s=large?0.74f:0.30f;
            Ogre::SceneNode* support=RigPart(rig,rig.root,"windmill03.mesh",
                Ogre::Vector3(x,y,large?-404.0f:-139.0f),s);
            support->setOrientation(shaft);support->setScale(s*0.62f,large?0.56f:0.28f,s*0.62f);
            Ogre::SceneNode* head=RigPart(rig,rig.root,"windmill03_head.mesh",
                Ogre::Vector3(x,y,large?-514.0f:-194.0f),s);
            head->setOrientation(aft);
            rig.props[i]=RigPart(rig,head,"windmill03_blades_5.mesh",Ogre::Vector3(0,0,17),1);
            ++rig.propCount;
        }
        for(int i=0;i<4;++i)
        {
            VehicleVisualRig::StationFan& f=rig.fans[i];
            const float side=(i%2)?1.0f:-1.0f;
            const float z=(i<2?-1.0f:1.0f)*(large?220.0f:84.0f);
            f.boom=RigPart(rig,rig.root,"windmill03.mesh",Ogre::Vector3(side*(large?360.0f:88.0f),0,z),1);
            f.boom->setOrientation(Ogre::Quaternion(Ogre::Degree(-90*side),Ogre::Vector3::UNIT_Z));
            f.boom->setVisible(false);
            f.mast=RigPart(rig,rig.root,"windmill03.mesh",Ogre::Vector3::ZERO,1);
            f.mast->setVisible(false);
            f.hub=RigPart(rig,rig.root,"windmill03_head.mesh",Ogre::Vector3::ZERO,1);
            f.rotor=RigPart(rig,f.hub,"windmill03_blades_3.mesh",Ogre::Vector3(0,0,16),1);
            f.hub->setVisible(false);++rig.fanCount;
        }
    }

    void AnimateAuxiliaryFans(VehicleVisualRig& rig,float dt,double forward,float deployment)
    {
        rig.propAngle=fmodf(rig.propAngle+dt*VehicleStation::PropellerRate(forward),6.2831853f);
        for(int i=0;i<rig.propCount;++i)
            rig.props[i]->setOrientation(Ogre::Quaternion(Ogre::Radian((i%2?-1:1)*rig.propAngle+0.37f*i),Ogre::Vector3::UNIT_Z));
        const float reach=VehicleStation::Smooth(deployment/0.55f);
        const float drop=VehicleStation::Smooth((deployment-0.42f)/0.58f);
        const float spin=VehicleStation::Smooth((deployment-0.65f)/0.35f);
        rig.windAngle=fmodf(rig.windAngle+dt*spin*2.2f,6.2831853f);
        const bool large=rig.large;
        const float scale=large?0.90f:0.48f;
        for(int i=0;i<rig.fanCount;++i)
        {
            VehicleVisualRig::StationFan& f=rig.fans[i];
            f.boom->setVisible(reach>0);f.mast->setVisible(drop>0);f.hub->setVisible(drop>0);
            if(reach<=0) continue;
            const float side=i%2?1.0f:-1.0f;
            const float z=(i<2?-1.0f:1.0f)*(large?220.0f:84.0f);
            const float length=reach*(large?336.0f:132.0f);
            const float y=g_stationLow?0.0f:(large?-48.0f:-6.0f);
            const float x=side*(large?360.0f:88.0f);
            f.boom->setPosition(Ogre::Vector3(x,y,z));
            f.boom->setScale(scale*0.65f,length/196.5f,scale*0.65f);
            if(drop<=0) continue;
            const float height=(g_stationLow?1.0f:-1.0f)*drop*scale*162.0f;
            f.mast->setPosition(Ogre::Vector3(x+side*length,y,z));
            f.mast->setScale(scale*0.8f,fabsf(height)/196.5f,scale*0.8f);
            f.mast->setOrientation(Ogre::Quaternion(Ogre::Degree(g_stationLow?0.0f:180.0f),Ogre::Vector3::UNIT_Z));
            f.hub->setPosition(Ogre::Vector3(x+side*length,y+height,z));
            f.hub->setOrientation(Ogre::Quaternion(Ogre::Degree(i<2?180.0f:0.0f),Ogre::Vector3::UNIT_Y));
            f.hub->setScale(scale*drop,scale*drop,scale*drop);
            f.rotor->setOrientation(Ogre::Quaternion(Ogre::Radian(side*rig.windAngle+0.83f*i),Ogre::Vector3::UNIT_Z));
        }
    }

    void EnsureFacilityMaterials()
    {
        EnsureSurfaceMaterial("FBSkyPaint","redpaintrust.dds","redpaintrust_n.dds",0.02f,0.5f);
        EnsureSurfaceMaterial("FBSkyIron","MetalFloorsRusted0045_L.dds","MetalFloorsRusted0045_L_n.dds",0.01f,0.5f);
        EnsureSurfaceMaterial("FBSkySheet","RustSheet_DIF.dds","RustSheet_NML.dds",0.02f,0.34f);
        EnsureSurfaceMaterial("FBSkyPlate","DirtPLates-RUSTY_DIF.dds","DirtPLates-RUSTY_NML.dds",0.025f,0.32f);
        EnsureSurfaceMaterial("FBSkyPitDark","FBSkyPitDark.dds","MetalFloorsRusted0045_L_n.dds",0.0f,1.0f);
        EnsureEmissiveMaterial("FBSkyBlueGlow","FBSkyBlueGlow.dds","FBSkyEmissiveFlat_n.dds",0.85f,0.12f,1.0f);
        EnsureEmissiveMaterial("FBSkyBlueGlowDim","FBSkyBlueGlow.dds","FBSkyEmissiveFlat_n.dds",0.28f,0.08f,1.0f);
        EnsureSteamMaterial("FBSkySteam","Snake-Wisps-Vertical.png");
    }

    bool CreateVisualRig(Building* b, const std::string& uid, VehicleVisualRig& rig)
    {
        if(!b || !b->rootNode || !b->rootNode->getCreator()) return false;
        const std::string tmpl=TemplateID(b);
        const bool isSkyFortress=(tmpl=="100005-FloatingBaseMovementLab.mod");
        const bool isFlatDeck=(tmpl=="100003-FloatingBaseMovementLab.mod");
        if(!isSkyFortress && !isFlatDeck) return false;
        Ogre::SceneManager* scene=b->rootNode->getCreator();
        Ogre::SceneNode* dynRoot=scene->getRootSceneNode(Ogre::SCENE_DYNAMIC);
        if(!dynRoot) { Record("VEHICLE_VISUALS_WAIT dynamic_root uid="+uid);return false; }
        rig=VehicleVisualRig();
        rig.target=b->getHandle();
        rig.scene=scene;
        try
        {
            rig.entities.reserve(80);
            rig.root=dynRoot->createChildSceneNode(Ogre::SCENE_DYNAMIC,
                b->rootNode->getPosition(), b->rootNode->getOrientation());
            if(!rig.root) throw std::runtime_error("visual root node null");
            rig.allNodes.push_back(rig.root);

            // Vanilla windmill03 FCS material 1997-gamedata.base uses this
            // atlas for all submeshes, including the head and lattice tower.
            rig.windmillMaterial=EnsureSurfaceMaterial("FBWindmill03","Windmill_D.dds","windmill_N.dds",1.0f);
            Record(rig.windmillMaterial?"VEHICLE_FAN_WINDMILL03 atlas=1997-gamedata.base tile=1 gloss=1":
                "VEHICLE_FAN_MATERIAL_ERROR missing shader or surface");
            EnsureSurfaceMaterial("SkyFortressRustHull", "Barge01_DIF.dds", "Barge01_NML.dds", 0.03f);
            EnsureSurfaceMaterial("SkyFortressRustIron", "LargeRustPanels_DIF_HI.dds", "LargeRustPanels_NML_HI.dds", 0.05f);

            if(isSkyFortress)
            {
                EnsureSkyHullResourcePath();
                rig.large=true;
                EnsureSurfaceMaterial("FBSkyCanvas","FBSkyCanvas.dds","Tiling_Cloth_normal.dds",0.0f,0.115f);
                EnsureFacilityMaterials();
                EnsureSurfaceMaterial("FBSkyHide","Leatheresque_DIF.dds","Leatheresque_NML.dds",0.0f,0.33f);
                const char* shells[]={"SkyFortressHull.mesh","FBSkyEnvelope.mesh","FBSkyKeelIron.mesh","FBSkyOxide.mesh","FBSkyScute.mesh","FBSkySheet.mesh","FBSkyPatch.mesh","FBSkyLowerAccent.mesh","FBSkyLowerCopper.mesh"};
                const char* mats[]={"FBSkyIron","FBSkyCanvas","SkyFortressRustIron","FBSkyPaint","FBSkyPlate","FBSkySheet","FBSkyHide","FBSkyPaint","FBSkySheet"};
                for(int k=0;k<9;++k) ApplyEntityMaterial(AttachVisualEntity(rig,rig.root,shells[k]),mats[k]);
                rig.hasHull=true;
                for(int k=0;k<4;++k)
                {
                    const float side=(k%2?1.0f:-1.0f),x=side*966.0f,z=(k<2?-297.0f:297.0f);
                    rig.booms[k]=RigPart(rig,rig.root,NULL,Ogre::Vector3(side*782.0f,56,z),1);
                    ApplyEntityMaterial(AttachVisualEntity(rig,rig.booms[k],"FBSkyBoom.mesh"),"FBSkyIron");
                    rig.booms[k]->setOrientation(side<0.0f?Ogre::Quaternion(Ogre::Degree(180.0f),Ogre::Vector3::UNIT_Y):Ogre::Quaternion::IDENTITY);
                    rig.booms[k]->setVisible(false);
                    rig.masts[k]=RigPart(rig,rig.root,NULL,Ogre::Vector3(side*822.0f,56,z),1);
                    ApplyEntityMaterial(AttachVisualEntity(rig,rig.masts[k],"FBSkyMast.mesh"),"FBSkyIron");
                    rig.masts[k]->setVisible(false);
                    rig.rams[k]=RigPart(rig,rig.root,NULL,Ogre::Vector3(side*770.0f,42,z),1);
                    ApplyEntityMaterial(AttachVisualEntity(rig,rig.rams[k],"FBSkyRam.mesh"),"FBSkyPaint");
                    rig.rams[k]->setVisible(false);
                    Ogre::SceneNode* pivot=RigPart(rig,rig.root,"windmill03_head.mesh",Ogre::Vector3(x,56,z),1.12f);
                    rig.gimbalNodes[k]=pivot;
                    rig.props[k]=RigPart(rig,pivot,"windmill03_blades_5.mesh",Ogre::Vector3(0,0,17),1);
                    ++rig.propCount;
                }
                for(int k=0;k<VehicleAltitude::MOORING_CABLE_COUNT;++k)
                {
                    const Ogre::Vector3 winch(
                        static_cast<float>(VehicleAltitude::MooringWinchX(k)),
                        static_cast<float>(VehicleAltitude::MooringWinchY(k)),
                        static_cast<float>(VehicleAltitude::MooringWinchZ(k)));
                    rig.cableAnchors[k]=RigPart(rig,rig.root,NULL,winch,1.0f);
                    ApplyEntityMaterial(AttachVisualEntity(rig,rig.cableAnchors[k],"FBSkyAnchor.mesh"),"FBSkyPaint");
                    rig.cableAnchors[k]->setVisible(false);
                    for(int s=0;s<VehicleAltitude::MOORING_CATENARY_SEGMENTS;++s)
                    {
                        rig.cableSegs[k][s]=RigPart(rig,rig.root,NULL,winch,1.0f);
                        ApplyEntityMaterial(AttachVisualEntity(rig,rig.cableSegs[k][s],"FBSkyCable.mesh"),"FBSkyIron");
                        rig.cableSegs[k][s]->setVisible(false);
                    }
                }
                Record("VEHICLE_TWIN_AIRSHIP envelopes=2 outboards=4 mooringCables=4 deck=1000x1200");
            }
            try { if(!isSkyFortress) CreateAuxiliaryFans(rig,false); }
            catch(...) { Record("VEHICLE_AUX_FAN_MESH_ERROR uid="+uid); }
            std::ostringstream ev;
            ev<<"VEHICLE_VISUALS_CREATED uid="<<uid<<" template="<<tmpl<<" turbines="<<rig.bladeCount
                <<" props="<<rig.propCount<<" generators="<<rig.fanCount<<" hull="<<(rig.hasHull?1:0)<<" entities="<<rig.entities.size();
            Record(ev.str());
            return true;
        }
        catch(const std::exception& e)
        {
            Record(std::string("VEHICLE_VISUALS_ERROR uid=")+uid+" error="+e.what());
            DestroyVisualRig(rig);
            return false;
        }
        catch(...)
        {
            Record("VEHICLE_VISUALS_ERROR unknown uid="+uid);
            DestroyVisualRig(rig);
            return false;
        }
    }

    Ogre::SceneNode* CreateStairEntityNode(VehicleVisualRig& rig,const char* meshName,const char* matName,
        const Ogre::Vector3& pos,const Ogre::Quaternion& rot,const Ogre::Vector3& scale)
    {
        Ogre::SceneNode* node=rig.stairRoot->createChildSceneNode(Ogre::SCENE_DYNAMIC,pos,rot);
        node->setScale(scale);
        try
        {
            Ogre::Entity* ent=rig.scene->createEntity(meshName,
                Ogre::ResourceGroupManager::AUTODETECT_RESOURCE_GROUP_NAME,Ogre::SCENE_DYNAMIC);
            if(ent) { rig.entities.push_back(ent); ApplyEntityMaterial(ent,matName); node->attachObject(ent); }
        }
        catch(...) {}
        return node;
    }

    void EnsureStairVisualPool(VehicleVisualRig& rig)
    {
        if(rig.stairPoolReady || !rig.scene || !rig.root) return;
        if(!rig.stairRoot)
            rig.stairRoot=rig.root->createChildSceneNode(Ogre::SCENE_DYNAMIC,Ogre::Vector3::ZERO,Ogre::Quaternion::IDENTITY);
        rig.stairGantry=CreateStairEntityNode(rig,"FBSkyGantry.mesh","FBSkyIron",Ogre::Vector3::ZERO,Ogre::Quaternion::IDENTITY,Ogre::Vector3::UNIT_SCALE);
        for(int i=0;i<VehicleVisualRig::STAIR_MAX_APRONS;++i)
            rig.stairApronPool[i]=CreateStairEntityNode(rig,"FBSkyStairDeck.mesh","FBSkyIron",Ogre::Vector3::ZERO,Ogre::Quaternion::IDENTITY,Ogre::Vector3::UNIT_SCALE);
        for(int i=0;i<VehicleVisualRig::STAIR_SECTIONS;++i)
            rig.stairSections[i]=CreateStairEntityNode(rig,"FBSkyStairFlight.mesh","FBSkyPlate",Ogre::Vector3::ZERO,Ogre::Quaternion::IDENTITY,Ogre::Vector3::UNIT_SCALE);
        rig.stairCableL=CreateStairEntityNode(rig,"FBSkyCable.mesh","FBSkyIron",Ogre::Vector3::ZERO,Ogre::Quaternion::IDENTITY,Ogre::Vector3::UNIT_SCALE);
        rig.stairCableR=CreateStairEntityNode(rig,"FBSkyCable.mesh","FBSkyIron",Ogre::Vector3::ZERO,Ogre::Quaternion::IDENTITY,Ogre::Vector3::UNIT_SCALE);
        rig.stairApron=rig.stairApronPool[0];
        rig.stairRoot->setVisible(false);
        rig.stairPoolReady=true;
    }

    void SyncStairVisuals(VehicleVisualRig& rig,Building* b)
    {
        if(!rig.scene || !rig.root || !b) return;
        const VehicleStairTower::Plan& plan=g_ramp.plan;
        const bool owner=GangwayOpen() && plan.valid && plan.slabs.size()>=2 &&
            TargetKey(g_ramp.ship)==TargetKey(rig.target) && GangwayShip()==b;
        const unsigned int version=g_ramp.visualVersion;
        const float progress=g_ramp.unfoldProgress;
        const VehicleVisualUpdates::StairAction action=rig.stairs.action(owner,version,progress);
        if(action==VehicleVisualUpdates::Keep) return;
        if(action==VehicleVisualUpdates::Hide)
        {
            if(rig.stairRoot) rig.stairRoot->setVisible(false);
            rig.stairs=VehicleVisualUpdates::StairState();
            rig.stairAprons.clear();
            return;
        }
        if(action==VehicleVisualUpdates::Rebuild)
        {
            rig.stairAprons.clear();
            EnsureStairVisualPool(rig);
            const Ogre::Quaternion invShip=b->getOrientation().Inverse();
            const Ogre::Vector3 shipPos=b->pos;
            const Ogre::Quaternion baseWorldRot(Ogre::Radian(static_cast<float>(plan.baseYaw)),Ogre::Vector3::UNIT_Y);
            rig.stairBaseRot=invShip*baseWorldRot;
            rig.stairOriginLocal=invShip*(Ogre::Vector3(static_cast<float>(plan.origin.x),static_cast<float>(plan.origin.y),static_cast<float>(plan.origin.z))-shipPos);
            rig.stairHingeLocal=invShip*(Ogre::Vector3(static_cast<float>(plan.hingeWorld.x),static_cast<float>(plan.hingeWorld.y),static_cast<float>(plan.hingeWorld.z))-shipPos);
            rig.stairPitch=static_cast<float>(plan.stairPitch);
            rig.stairTotalLen=static_cast<float>(plan.stairLength);
            rig.stairUpperLen=static_cast<float>(plan.upperLength);
            rig.stairLowerLen=static_cast<float>(plan.lowerLength);
            rig.stairWalkWidth=static_cast<float>(VehicleStairTower::WALK_WIDTH);
            rig.stairFromWinch=plan.fromWinch;

            for(size_t si=0;si+1<plan.slabs.size() && si<VehicleVisualRig::STAIR_MAX_APRONS;++si)
            {
                const VehicleStairTower::BoxPart& slab=plan.slabs[si];
                const Ogre::Quaternion worldRot=
                    Ogre::Quaternion(Ogre::Radian(static_cast<float>(slab.yaw)),Ogre::Vector3::UNIT_Y)*
                    Ogre::Quaternion(Ogre::Radian(static_cast<float>(slab.pitch)),Ogre::Vector3::UNIT_X);
                VehicleVisualRig::StairDeckSlab item;
                item.finalPos=invShip*(Ogre::Vector3(static_cast<float>(slab.center.x),static_cast<float>(slab.center.y),static_cast<float>(slab.center.z))-shipPos);
                item.finalRot=invShip*worldRot;
                item.finalScale=Ogre::Vector3(static_cast<float>(slab.fullSize.x),static_cast<float>(slab.fullSize.y),static_cast<float>(slab.fullSize.z));
                item.node=rig.stairApronPool[si];
                rig.stairAprons.push_back(item);
            }
        }
        if(!rig.stairPoolReady) return;
        rig.stairRoot->setVisible(true);

        // Stage 1 (0.00 -> 0.30): slide horizontally outward from deck + gently tilt down to stair pitch.
        const float gantryLift=rig.stairFromWinch?1.0f:VehicleStation::Smooth(progress/0.20f);
        const float slideFrac=VehicleStation::Smooth(progress/0.24f);
        const float tiltFrac=VehicleStation::Smooth((progress-0.06f)/0.24f);

        const Ogre::Vector3 gantryPos=rig.stairOriginLocal-Ogre::Vector3(0.0f,24.0f*(1.0f-gantryLift),0.0f);
        if(rig.stairGantry)
        {
            rig.stairGantry->setVisible(!rig.stairFromWinch && gantryLift>0.01f);
            if(!rig.stairFromWinch)
            {
                rig.stairGantry->setPosition(gantryPos);
                rig.stairGantry->setOrientation(rig.stairBaseRot);
            }
        }

        const float apronFrac=rig.stairFromWinch?slideFrac:(0.25f+0.75f*gantryLift);
        for(size_t si=0;si<VehicleVisualRig::STAIR_MAX_APRONS;++si)
        {
            if(!rig.stairApronPool[si]) continue;
            if(si>=rig.stairAprons.size() || apronFrac<=0.01f)
            {
                rig.stairApronPool[si]->setVisible(false);
                continue;
            }
            const VehicleVisualRig::StairDeckSlab& item=rig.stairAprons[si];
            rig.stairApronPool[si]->setVisible(true);
            rig.stairApronPool[si]->setOrientation(item.finalRot);
            rig.stairApronPool[si]->setScale(item.finalScale.x,item.finalScale.y,item.finalScale.z*(si==0?(0.25f+0.75f*apronFrac):apronFrac));
            rig.stairApronPool[si]->setPosition(item.finalPos);
        }

        // Stage 2 (0.28 -> 1.00): extend 4 nested stair sections sequentially one by one.
        const float secLen=(std::min)(rig.stairTotalLen,(std::max)(44.0f,rig.stairTotalLen*0.31f));
        const float slideBack=-38.0f*(1.0f-slideFrac);
        const float curPitch=rig.stairPitch*tiltFrac;
        const Ogre::Vector3 pivotLocal=rig.stairHingeLocal+rig.stairBaseRot*Ogre::Vector3(0.0f,0.0f,slideBack);
        const Ogre::Quaternion flightRot=rig.stairBaseRot*Ogre::Quaternion(Ogre::Radian(curPitch),Ogre::Vector3::UNIT_X);
        const float maxSlide=(std::max)(0.0f,rig.stairTotalLen-secLen);
        const float stepMax=maxSlide/static_cast<float>(VehicleVisualRig::STAIR_SECTIONS-1);

        float zCursor=0.0f;
        for(int k=0;k<VehicleVisualRig::STAIR_SECTIONS;++k)
        {
            if(k>0)
            {
                const float startT=0.28f+0.22f*static_cast<float>(k-1);
                const float secFrac=VehicleStation::Smooth((progress-startT)/0.28f);
                zCursor+=stepMax*secFrac;
            }
            if(!rig.stairSections[k]) continue;
            if(progress<=0.02f) { rig.stairSections[k]->setVisible(false); continue; }
            const float w=(std::max)(16.0f,rig.stairWalkWidth-2.6f*static_cast<float>(k));
            const float h=3.2f-0.32f*static_cast<float>(k);
            rig.stairSections[k]->setVisible(true);
            rig.stairSections[k]->setOrientation(flightRot);
            rig.stairSections[k]->setScale(w,h,secLen);
            rig.stairSections[k]->setPosition(pivotLocal+flightRot*Ogre::Vector3(0.0f,-1.5f-0.32f*static_cast<float>(k),zCursor+0.5f*secLen));
        }

        Ogre::SceneNode* cables[2]={rig.stairCableL,rig.stairCableR};
        const Ogre::Vector3 housingCenter=pivotLocal+flightRot*Ogre::Vector3(0.0f,-1.5f,0.5f*secLen);
        for(int side=0;side<2;++side)
        {
            if(!cables[side]) continue;
            const float sx=(side==0)?-1.0f:1.0f;
            const Ogre::Vector3 sheave=rig.stairFromWinch
                ?(rig.stairOriginLocal+rig.stairBaseRot*Ogre::Vector3(sx*20.0f,48.0f,-16.0f))
                :(gantryPos+rig.stairBaseRot*Ogre::Vector3(sx*21.0f,static_cast<float>(VehicleStairTower::GANTRY_HEIGHT),4.0f));
            const Ogre::Vector3 lug=housingCenter+flightRot*Ogre::Vector3(sx*18.0f,1.8f,0.05f*secLen);
            const Ogre::Vector3 d=lug-sheave;
            const float len=d.length();
            if(progress<=0.02f || len<1.0f) { cables[side]->setVisible(false); continue; }
            cables[side]->setVisible(true);
            cables[side]->setPosition(sheave);
            cables[side]->setOrientation(Ogre::Vector3::UNIT_Y.getRotationTo(d/len));
            cables[side]->setScale(0.75f,len,0.75f);
        }
        rig.stairs.applied(version,progress);
    }

    void EnsureHosePart(VehicleVisualRig& rig,Ogre::SceneNode*& part,const char* mesh,const char* mat,float scale)
    {
        if(part) return;
        Ogre::SceneNode* node=RigPart(rig,rig.root,NULL,Ogre::Vector3::ZERO,scale);
        const size_t owned=rig.entities.size();
        try
        {
            ApplyEntityMaterial(AttachVisualEntity(rig,node,mesh),mat);
            node->setVisible(false);
            part=node;
        }
        catch(...)
        {
            try { rig.scene->destroySceneNode(node); } catch(...) {}
            if(rig.entities.size()>owned)
            {
                try { rig.scene->destroyEntity(rig.entities.back());rig.entities.pop_back(); } catch(...) {}
            }
            throw;
        }
    }

    void AnimateAirship(VehicleVisualRig& rig,Building* b,const std::vector<hand>& facilities,float dt,double speed,double vertical,float climbLoad,float power)
    {
        const bool parked=CurrentMooring(b) && (!FlightMotionActive() || g_altMooredAdjust);
        SyncStairVisuals(rig,b);
        rig.windAge+=dt;
        if(power<=0) rig.windAge=1;
        else if(rig.windAge>=.5f)
        {
            ShipWind(b,rig.windDirection,rig.windSpeed);
            rig.windAge=0;
        }
        rig.outboard.step(dt,speed,power,parked,rig.windDirection,power>0?rig.windSpeed:0,vertical,climbLoad);
        if(power>=1 && g_station.online() && !g_stationWaiting && rig.outboard.boom>=0.99f && rig.outboard.erect>=0.99f) PublishYield(rig.outboard.efficiency);
        else if(power>0 && g_station.online()) PublishYield(0.0f);
        const float armLen=144.0f,boomTravel=148.0f,pivotY=56.0f;
        const float theta=rig.outboard.erect*1.57079633f;
        const bool showMech=(rig.outboard.boom>0.01f || rig.outboard.erect>0.01f);
        for(int k=0;k<4;++k)
        {
            const float side=(k%2?1.0f:-1.0f),z=(k<2?-297.0f:297.0f);
            const float xAnchor=side*782.0f;
            const float xElbow=side*(822.0f+boomTravel*rig.outboard.boom);
            const float xHub=xElbow+side*armLen*cosf(theta);
            const float yHub=pivotY+armLen*sinf(theta);
            if(rig.booms[k])
            {
                rig.booms[k]->setVisible(showMech);
                if(showMech) rig.booms[k]->setScale(fabsf(xElbow-xAnchor),1.0f,1.0f);
            }
            if(rig.masts[k])
            {
                rig.masts[k]->setVisible(showMech);
                if(showMech)
                {
                    rig.masts[k]->setPosition(Ogre::Vector3(xElbow,pivotY,z));
                    const Ogre::Quaternion baseFlip=side<0.0f?Ogre::Quaternion(Ogre::Degree(180.0f),Ogre::Vector3::UNIT_Y):Ogre::Quaternion::IDENTITY;
                    rig.masts[k]->setOrientation(baseFlip*Ogre::Quaternion(Ogre::Radian(-(1.57079633f-theta)),Ogre::Vector3::UNIT_Z));
                    rig.masts[k]->setScale(1.0f,armLen,1.0f);
                }
            }
            if(rig.rams[k])
            {
                const bool showRam=showMech && rig.outboard.erect>0.005f;
                rig.rams[k]->setVisible(showRam);
                if(showRam)
                {
                    const Ogre::Vector3 ramBase(xElbow-side*52.0f,pivotY-14.0f,z);
                    const Ogre::Vector3 ramTip(xElbow+side*0.45f*armLen*cosf(theta),pivotY+0.45f*armLen*sinf(theta),z);
                    const Ogre::Vector3 rv=ramTip-ramBase;
                    const float rlen=rv.length();
                    if(rlen>1.0f)
                    {
                        rig.rams[k]->setPosition(ramBase);
                        rig.rams[k]->setOrientation(Ogre::Vector3::UNIT_Y.getRotationTo(rv/rlen));
                        rig.rams[k]->setScale(1.0f,rlen,1.0f);
                    }
                }
            }
            rig.gimbalNodes[k]->setPosition(Ogre::Vector3(xHub,yHub,z));
            rig.gimbalNodes[k]->setOrientation(Ogre::Quaternion(Ogre::Radian(rig.outboard.yaw),Ogre::Vector3::UNIT_Y)*
                Ogre::Quaternion(Ogre::Radian(-rig.outboard.pitch),Ogre::Vector3::UNIT_X));
            rig.props[k]->setOrientation(Ogre::Quaternion(Ogre::Radian((k%2?-1:1)*rig.outboard.phase+0.37f*k),Ogre::Vector3::UNIT_Z));
        }
        rig.extension=(std::max)(0.0f,(std::min)(1.0f,rig.extension+(parked?dt*0.75f:-dt*2.2f)));
        if(parked && g_mooringPose.mooring.valid) rig.mooringPlan=g_mooringPose.mooring;
        if(rig.extension>0.0f || rig.mooringVisualActive)
        {
            const float shoot=VehicleStation::Smooth(rig.extension/0.65f);
            const float settle=VehicleStation::Smooth((rig.extension-0.58f)/0.42f);
            const int segCount=VehicleAltitude::MOORING_CATENARY_SEGMENTS;
            for(int k=0;k<VehicleAltitude::MOORING_CABLE_COUNT;++k)
            {
                const VehicleAltitude::MooringCable& mc=rig.mooringPlan.cables[k];
                const bool show=mc.anchored && shoot>0.01f;
                if(!show)
                {
                    if(rig.cableAnchors[k]) rig.cableAnchors[k]->setVisible(false);
                    for(int s=0;s<segCount;++s) if(rig.cableSegs[k][s]) rig.cableSegs[k][s]->setVisible(false);
                    continue;
                }
                const Vector& winchV=mc.localWinch;
                const Vector groundV=(g_altMooredAdjust && g_altPhase!=ALT_IDLE)?
                    Vector(mc.localGround.x,mc.worldGroundY-static_cast<double>(b->pos.y),mc.localGround.z):
                    mc.localGround;
                const Vector tipV=winchV+(groundV-winchV)*static_cast<double>(shoot);
                const Vector diffV=tipV-winchV;
                const double curLen=sqrt(diffV.dot(diffV));
                const double sag=curLen*(0.015*shoot+0.065*settle);
                for(int s=0;s<segCount;++s)
                {
                    if(!rig.cableSegs[k][s]) continue;
                    const double t0=static_cast<double>(s)/segCount;
                    const double t1=static_cast<double>(s+1)/segCount;
                    const Vector p0=VehicleAltitude::CatenaryPoint(winchV,tipV,sag,t0);
                    const Vector p1=VehicleAltitude::CatenaryPoint(winchV,tipV,sag,t1);
                    const Ogre::Vector3 op0(static_cast<float>(p0.x),static_cast<float>(p0.y),static_cast<float>(p0.z));
                    const Ogre::Vector3 op1(static_cast<float>(p1.x),static_cast<float>(p1.y),static_cast<float>(p1.z));
                    const Ogre::Vector3 segD=op1-op0;
                    const float segLen=segD.length();
                    if(segLen<0.5f) { rig.cableSegs[k][s]->setVisible(false); continue; }
                    rig.cableSegs[k][s]->setVisible(true);
                    rig.cableSegs[k][s]->setPosition(op0);
                    rig.cableSegs[k][s]->setOrientation(Ogre::Vector3::UNIT_Y.getRotationTo(segD/segLen));
                    rig.cableSegs[k][s]->setScale(1.0f,segLen*1.03f,1.0f);
                }
                if(rig.cableAnchors[k])
                {
                    const float stakeFrac=VehicleStation::Smooth((shoot-0.85f)/0.15f);
                    rig.cableAnchors[k]->setVisible(stakeFrac>0.01f);
                    if(stakeFrac>0.01f)
                    {
                        rig.cableAnchors[k]->setPosition(Ogre::Vector3(
                            static_cast<float>(groundV.x),
                            static_cast<float>(groundV.y)-10.0f*(1.0f-stakeFrac),
                            static_cast<float>(groundV.z)));
                    }
                }
            }
            rig.mooringVisualActive=(rig.extension>0.0f);
        }
        // Moored Water Pump suction hoses extending from derrick reels down to terrain/water surface
        const bool pumpActive=(parked && rig.extension>0.25f);
        rig.pumpHoseDeploy=(std::max)(0.0f,(std::min)(1.0f,rig.pumpHoseDeploy+(pumpActive?dt*0.85f:-dt*2.0f)));
        const float hoseShoot=VehicleStation::Smooth(rig.pumpHoseDeploy);
        if(hoseShoot>0.01f || rig.hosesActive)
        {
            Building* pumps[VehicleVisualRig::MAX_PUMP_HOSES];
            int count=0;
            if(hoseShoot>0.01f)
            {
                for(size_t ci=0;ci<facilities.size() && count<VehicleVisualRig::MAX_PUMP_HOSES;++ci)
                {
                    Building* cb=VisualFacility(facilities[ci]);
                    GameData* data=cb?cb->getGameData():NULL;
                    if(data && VehicleCatalog::WaterPump(data->stringID)) pumps[count++]=cb;
                }
            }
            const int segCount=VehicleAltitude::MOORING_CATENARY_SEGMENTS;
            // Allocate one intake and its ten segments per actual pump, then reuse.
            while(rig.hosesBuilt<count)
            {
                const int hk=rig.hosesBuilt;
                if(rig.hoseFailure && GetTickCount()-rig.hoseFailure<2000UL) { count=hk;break; }
                try
                {
                    EnsureHosePart(rig,rig.pumpIntakes[hk],"FBSkyAnchor.mesh","FBSkyPaint",0.75f);
                    for(int s=0;s<segCount;++s)
                        EnsureHosePart(rig,rig.pumpHoseSegs[hk][s],"FBSkyCable.mesh","FBSkyIron",1.0f);
                    ++rig.hosesBuilt;rig.hoseFailure=0;
                }
                catch(...)
                {
                    rig.hoseFailure=GetTickCount();count=hk;
                    Record("VEHICLE_HOSE_VISUAL_WAIT uid="+VehicleUID(b));break;
                }
            }
            for(int hk=count;hk<rig.hosesActive;++hk)
            {
                rig.pumpIntakes[hk]->setVisible(false);
                for(int s=0;s<segCount;++s) rig.pumpHoseSegs[hk][s]->setVisible(false);
            }
            rig.hosesActive=count;
            if(count)
            {
                const Ogre::Quaternion invShip=b->getOrientation().Inverse();
                for(int hk=0;hk<count;++hk)
                {
                    Building* pb=pumps[hk];
                    const Ogre::Vector3 reelWorld=pb->pos+pb->getOrientation()*Ogre::Vector3(28.0f,15.0f,0.0f);
                    const Ogre::Vector3 reelLocal=invShip*(reelWorld-b->pos);
                    double gy=b->pos.y-120.0;
                    bool wet=false;
                    GroundSurface(Vector(reelWorld.x,reelWorld.y,reelWorld.z),gy,wet);
                    const Ogre::Vector3 groundWorld(reelWorld.x,static_cast<float>(gy),reelWorld.z);
                    const Ogre::Vector3 groundLocal=invShip*(groundWorld-b->pos);
                    const Vector aV(reelLocal.x,reelLocal.y,reelLocal.z);
                    const Vector bV(groundLocal.x,groundLocal.y,groundLocal.z);
                    const Vector tipV=aV+(bV-aV)*static_cast<double>(hoseShoot);
                    const Vector diffV=tipV-aV;
                    const double curLen=sqrt(diffV.dot(diffV));
                    const double sag=curLen*0.045;
                    for(int s=0;s<segCount;++s)
                    {
                        if(!rig.pumpHoseSegs[hk][s]) continue;
                        const double t0=static_cast<double>(s)/segCount;
                        const double t1=static_cast<double>(s+1)/segCount;
                        const Vector p0=VehicleAltitude::CatenaryPoint(aV,tipV,sag,t0);
                        const Vector p1=VehicleAltitude::CatenaryPoint(aV,tipV,sag,t1);
                        const Ogre::Vector3 op0(static_cast<float>(p0.x),static_cast<float>(p0.y),static_cast<float>(p0.z));
                        const Ogre::Vector3 op1(static_cast<float>(p1.x),static_cast<float>(p1.y),static_cast<float>(p1.z));
                        const Ogre::Vector3 segD=op1-op0;
                        const float segLen=segD.length();
                        if(segLen<0.5f) { rig.pumpHoseSegs[hk][s]->setVisible(false); continue; }
                        rig.pumpHoseSegs[hk][s]->setVisible(true);
                        rig.pumpHoseSegs[hk][s]->setPosition(op0);
                        rig.pumpHoseSegs[hk][s]->setOrientation(Ogre::Vector3::UNIT_Y.getRotationTo(segD/segLen));
                        rig.pumpHoseSegs[hk][s]->setScale(1.15f,segLen*1.03f,1.15f);
                    }
                    if(rig.pumpIntakes[hk])
                    {
                        const float intakeFrac=VehicleStation::Smooth((hoseShoot-0.75f)/0.25f);
                        rig.pumpIntakes[hk]->setVisible(intakeFrac>0.01f);
                        if(intakeFrac>0.01f)
                            rig.pumpIntakes[hk]->setPosition(Ogre::Vector3(groundLocal.x,groundLocal.y-6.0f*(1.0f-intakeFrac),groundLocal.z));
                    }
                }
            }
        }
    }
    void UpdateVehicleVisuals(float elapsed)
    {
        if(!WorldLive()) { ClearVehicleVisuals(); return; }
        if(ou->isLoadingFromASaveGame()) return;
        const float simDt=VehicleSimDt(elapsed);
        const DWORD visualNow=GetTickCount();
        ++g_visualFrame;
        for(std::map<TargetKey,DWORD>::iterator it=g_facilityFailures.begin();it!=g_facilityFailures.end();)
            if(visualNow-it->second>=2000UL) g_facilityFailures.erase(it++);else ++it;
        for(std::map<std::string,DWORD>::iterator it=g_rigFailures.begin();it!=g_rigFailures.end();)
            if(visualNow-it->second>=1000UL) g_rigFailures.erase(it++);else ++it;
        for(std::map<std::string, VehicleVisualRig>::iterator it=g_vehicleVisuals.begin();it!=g_vehicleVisuals.end();)
        {
            Building* b=it->second.target.getBuilding();
            if(!b || b->isDestroyed() || !b->isPhysical() || !b->rootNode || ListedVehicle(it->first)!=b || b->rootNode->getCreator()!=it->second.scene)
            {
                DestroyVisualRig(it->second);
                g_vehicleVisuals.erase(it++);
            }
            else ++it;
        }

        static std::vector<Building*> activeVehicles;
        activeVehicles.clear();
        Building* controlled=g_target.getBuilding();
        if(OwnVehicle(controlled) && controlled->isPhysical() && controlled->rootNode) activeVehicles.push_back(controlled);
        for(std::map<std::string, hand>::const_iterator it=g_vehicles.begin();it!=g_vehicles.end();++it)
        {
            Building* b=it->second.getBuilding();
            if(!b || b==controlled || !OwnVehicle(b) || !b->isPhysical() || !b->rootNode) continue;
            activeVehicles.push_back(b);
        }

        const Ogre::Quaternion upRot(Ogre::Degree(-90.0f), Ogre::Vector3::UNIT_X);
        for(size_t i=0;i<activeVehicles.size();++i)
        {
            Building* b=activeVehicles[i];
            const std::string uid=VehicleUID(b);
            if(uid.empty()) continue;
            std::map<std::string, VehicleVisualRig>::iterator found=g_vehicleVisuals.find(uid);
            if(found==g_vehicleVisuals.end())
            {
                if(g_rigFailures.count(uid)) continue;
                VehicleVisualRig created;
                if(!CreateVisualRig(b, uid, created))
                {
                    g_rigFailures[uid]=visualNow;
                    g_hullResourcesReady=false;
                    continue;
                }
                found=g_vehicleVisuals.insert(std::make_pair(uid, created)).first;
            }
            VehicleVisualRig& rig=found->second;
            if(!rig.root) continue;
            VehicleVisualUpdates::SyncRoot(rig.root,b->rootNode);
            const Vector motion=b==controlled?g_freeFlight.velocity():Vector();
            const Ogre::Vector3 bow=b->getOrientation()*Ogre::Vector3::UNIT_Z;
            const double vertSpeed=motion.y;
            float climbLoad=0.0f;
            if(b==controlled)
            {
                if(g_terrainFollowAction==VehicleTerrainFollow::CLIMB || g_terrainFollowThrottled)
                    climbLoad=g_terrainFollowClimbLoad;
                if(g_avoidanceClimb || g_freeFlight.evading() || (g_altPhase==ALT_MOVING && vertSpeed>0.5))
                {
                    const float manualLoad=(std::max)(0.35f,(std::min)(1.0f,static_cast<float>(vertSpeed/16.0)));
                    climbLoad=(std::max)(climbLoad,manualLoad);
                }
            }
            if(rig.large) AnimateAirship(rig,b,VisualFacilityHandles(b,visualNow),simDt,motion.x*bow.x+motion.z*bow.z,vertSpeed,climbLoad,
                uid==g_stationUID?g_station.fraction:0.0f);
            else AnimateAuxiliaryFans(rig,simDt,motion.x*bow.x+motion.z*bow.z,
                uid==g_stationUID?g_station.fraction:0.0f);
            if(rig.bladeCount>0 && simDt>0.0f)
            {
                TurbineDynamics::Input dynIn;
                if(b==controlled)
                {
                    const Vector vel=g_freeFlight.velocity();
                    const Ogre::Vector3 localVel=b->getOrientation().Inverse()*
                        Ogre::Vector3(static_cast<float>(vel.x), static_cast<float>(vel.y), static_cast<float>(vel.z));
                    dynIn.localFwd=localVel.z;
                    dynIn.localStrafe=localVel.x;
                    dynIn.localLift=localVel.y;
                    dynIn.climbLoad=climbLoad;
                    dynIn.braking=g_freeFlight.braking();
                    dynIn.maxSpeed=(std::max)(8.0, g_driveSpeed);
                    dynIn.liftSpeed=DeckCruise::LIFT_SPEED;
                    dynIn.yawRate=g_yaw.rate();
                    const Ogre::Aabb box=b->getAABB();
                    const double radius=ValidBounds(box)?std::sqrt(box.mHalfSize.x*box.mHalfSize.x+box.mHalfSize.z*box.mHalfSize.z):625.0;
                    dynIn.maxYawRate=(std::max)(0.05, DeckYaw::MaxRate(0.0, radius));
                }
                for(int k=0;k<rig.bladeCount;++k)
                {
                    TurbineDynamics::Step(rig.turbines[k], dynIn, rig.turbineSide[k], rig.bladeDir[k], simDt);
                    if(rig.gimbalNodes[k])
                    {
                        const Ogre::Quaternion tilt=
                            Ogre::Quaternion(Ogre::Radian(static_cast<float>(rig.turbines[k].pitchRad)), Ogre::Vector3::UNIT_X)*
                            Ogre::Quaternion(Ogre::Radian(static_cast<float>(rig.turbines[k].rollRad)), Ogre::Vector3::UNIT_Z);
                        rig.gimbalNodes[k]->setOrientation(tilt*upRot);
                    }
                    if(rig.bladeNodes[k])
                    {
                        rig.bladeNodes[k]->setOrientation(
                            Ogre::Quaternion(Ogre::Radian(static_cast<float>(rig.turbines[k].angleRad)), Ogre::Vector3::UNIT_Z));
                    }
                }
            }
        }

        // Distance-balanced 3D Waypoint Spatial Arrow, Horizontal Ring & Plumb-Line (Native Debug Queue 88)
        const bool previewWp=g_waypointPreviewActive && ShipCommandActive() && !GroundLocked() && !StationLocked();
        const bool cruiseWp=g_freeFlight.active() && g_freeFlight.mode()==DeckDrive::DESTINATION && !g_freeFlight.braking();
        const Vector wpGoal=previewWp?g_waypointPreviewGoal:g_freeFlight.goal();
        const double wpRemaining=controlled?DeckCruise::Length(Vector(wpGoal.x-controlled->pos.x,0,wpGoal.z-controlled->pos.z)):0.0;
        const bool showWp=controlled && controlled->rootNode && controlled->rootNode->getCreator() &&
            (previewWp || (cruiseWp && wpRemaining>8.0));
        if(showWp)
        {
            Ogre::SceneManager* scene=controlled->rootNode->getCreator();
            Ogre::SceneNode* dynRoot=scene?scene->getRootSceneNode(Ogre::SCENE_DYNAMIC):NULL;
            if(dynRoot)
            {
                if(!g_waypointHasSurface)
                {
                    double lazyGroundY=0.0;
                    if(ResolveWaypointGroundY(wpGoal.x,wpGoal.z,lazyGroundY))
                    {
                        g_waypointGroundPos=Vector(wpGoal.x,lazyGroundY,wpGoal.z);
                        g_waypointHasSurface=true;
                    }
                }
                const Vector anchorPos=VehicleViewport::SelectWaypointAnchor(wpGoal,g_waypointGroundPos,g_waypointHasSurface);
                const Ogre::Vector3 relOrigin=scene->getRelativeOrigin();
                const Ogre::Vector3 dynPos=dynRoot->getPosition();
                const Vector wpLocalV=VehicleViewport::WaypointLocalPosition(
                    anchorPos,
                    Vector(relOrigin.x, relOrigin.y, relOrigin.z),
                    Vector(dynPos.x, dynPos.y, dynPos.z));
                const Ogre::Vector3 wpNodePos(
                    static_cast<float>(wpLocalV.x),
                    static_cast<float>(wpLocalV.y),
                    static_cast<float>(wpLocalV.z));
                double camDist=wpRemaining;
                if(ou && ou->player && ou->player->camera && ou->player->camera->camera)
                {
                    const Ogre::Vector3 camRel=ou->player->camera->camera->getDerivedPosition();
                    const Ogre::Vector3 wpRel(
                        static_cast<float>(anchorPos.x)-relOrigin.x,
                        static_cast<float>(anchorPos.y)-relOrigin.y,
                        static_cast<float>(anchorPos.z)-relOrigin.z);
                    camDist=static_cast<double>((wpRel-camRel).length());
                }
                const double pulseAge=g_waypointSetStamp?static_cast<double>(static_cast<DWORD>(GetTickCount()-g_waypointSetStamp))/1000.0:10.0;
                const VehicleViewport::WaypointVisual vis=VehicleViewport::ComputeWaypointVisual(camDist,wpRemaining,pulseAge);
                if(vis.arrowAlpha<=0.01)
                {
                    if(g_wpArrowEnt) g_wpArrowEnt->setVisible(false);
                    if(g_wpRingEnt) g_wpRingEnt->setVisible(false);
                    if(g_wpBeamEnt) g_wpBeamEnt->setVisible(false);
                    if(g_wpNode) g_wpNode->setVisible(false, true);
                }
                else
                {
                    if(g_wpScene!=scene)
                    {
                        ClearWaypointBeacon();
                        try
                        {
                            EnsureSkyHullResourcePath();
                            g_wpScene=scene;
                            g_wpNode=dynRoot->createChildSceneNode(Ogre::SCENE_DYNAMIC, Ogre::Vector3::ZERO, Ogre::Quaternion::IDENTITY);
                            if(g_wpNode)
                            {
                                g_wpArrowNode=g_wpNode->createChildSceneNode(Ogre::SCENE_DYNAMIC, Ogre::Vector3::ZERO, Ogre::Quaternion::IDENTITY);
                                g_wpArrowEnt=scene->createEntity("FBSkyWaypointArrow.mesh",
                                    Ogre::ResourceGroupManager::AUTODETECT_RESOURCE_GROUP_NAME, Ogre::SCENE_DYNAMIC);
                                g_wpRingNode=g_wpNode->createChildSceneNode(Ogre::SCENE_DYNAMIC, Ogre::Vector3::ZERO, Ogre::Quaternion::IDENTITY);
                                g_wpRingEnt=scene->createEntity("FBSkyWaypointRing.mesh",
                                    Ogre::ResourceGroupManager::AUTODETECT_RESOURCE_GROUP_NAME, Ogre::SCENE_DYNAMIC);
                                g_wpBeamNode=g_wpNode->createChildSceneNode(Ogre::SCENE_DYNAMIC, Ogre::Vector3::ZERO, Ogre::Quaternion::IDENTITY);
                                g_wpBeamEnt=scene->createEntity("FBSkyCable.mesh",
                                    Ogre::ResourceGroupManager::AUTODETECT_RESOURCE_GROUP_NAME, Ogre::SCENE_DYNAMIC);
                            }
                        }
                        catch(const std::exception& e)
                        {
                            Record(std::string("VEHICLE_WAYPOINT_BEACON_ERROR ")+e.what());
                            ClearWaypointBeacon();
                        }
                        catch(...)
                        {
                            Record("VEHICLE_WAYPOINT_BEACON_ERROR unknown_create_exception");
                            ClearWaypointBeacon();
                        }
                        if(g_wpNode)
                        {
                            const bool arrowMatOk=EnsureWaypointMaterial("FBWaypointArrowMat",
                                Ogre::Vector4(0.30f, 0.94f, 1.0f, 1.0f),
                                Ogre::Vector4(0.24f, 0.85f, 1.0f, 0.32f),
                                false, true, g_wpArrowFpLit, g_wpArrowFpXray);
                            const bool ringMatOk=EnsureWaypointMaterial("FBWaypointRingMat",
                                Ogre::Vector4(0.22f, 0.86f, 0.98f, 0.92f),
                                Ogre::Vector4(0.18f, 0.78f, 0.95f, 0.24f),
                                false, true, g_wpRingFpLit, g_wpRingFpXray);
                            const bool beamMatOk=EnsureWaypointMaterial("FBWaypointBeamMat",
                                Ogre::Vector4(0.35f, 0.92f, 1.0f, 0.42f),
                                Ogre::Vector4(0.25f, 0.82f, 0.98f, 0.14f),
                                true, false, g_wpBeamFp, g_wpBeamFpXray);
                            if(g_wpArrowEnt && g_wpArrowNode)
                            {
                                g_wpArrowNode->attachObject(g_wpArrowEnt);
                                ApplyEntityMaterial(g_wpArrowEnt, arrowMatOk?"FBWaypointArrowMat":"debug_marker");
                                g_wpArrowEnt->setRenderQueueGroup(88);
                                g_wpArrowEnt->setCastShadows(false);
                                g_wpArrowEnt->setVisible(true);
                            }
                            if(g_wpRingEnt && g_wpRingNode)
                            {
                                g_wpRingNode->attachObject(g_wpRingEnt);
                                ApplyEntityMaterial(g_wpRingEnt, ringMatOk?"FBWaypointRingMat":"debug_marker");
                                g_wpRingEnt->setRenderQueueGroup(88);
                                g_wpRingEnt->setCastShadows(false);
                                g_wpRingEnt->setVisible(true);
                            }
                            if(g_wpBeamEnt && g_wpBeamNode)
                            {
                                g_wpBeamNode->attachObject(g_wpBeamEnt);
                                ApplyEntityMaterial(g_wpBeamEnt, beamMatOk?"FBWaypointBeamMat":"debug_marker");
                                g_wpBeamEnt->setRenderQueueGroup(88);
                                g_wpBeamEnt->setCastShadows(false);
                                g_wpBeamEnt->setVisible(true);
                            }
                            if(!g_wpBeaconLogged)
                            {
                                g_wpBeaconLogged=true;
                                const Ogre::Vector3 shipNodePos=controlled->rootNode->getPosition();
                                std::ostringstream ev;
                                ev<<"VEHICLE_WAYPOINT_BEACON created=1 rq=88"
                                  <<" arrowMat="<<(arrowMatOk?1:0)
                                  <<" ringMat="<<(ringMatOk?1:0)
                                  <<" beamMat="<<(beamMatOk?1:0)
                                  <<" fpLit="<<(!g_wpArrowFpLit.isNull()?1:0)
                                  <<" fpXray="<<(!g_wpArrowFpXray.isNull()?1:0)
                                  <<" dynPos=("<<dynPos.x<<','<<dynPos.y<<','<<dynPos.z<<')'
                                  <<" relOrigin=("<<relOrigin.x<<','<<relOrigin.y<<','<<relOrigin.z<<')'
                                  <<" wpPos=("<<wpNodePos.x<<','<<wpNodePos.y<<','<<wpNodePos.z<<')'
                                  <<" shipNodePos=("<<shipNodePos.x<<','<<shipNodePos.y<<','<<shipNodePos.z<<')'
                                  <<" camDist="<<camDist
                                  <<" bScale="<<vis.beaconScale;
                                Record(ev.str());
                            }
                        }
                    }
                    if(g_wpNode)
                    {
                        if(simDt>0.0f) g_wpSpin=fmodf(g_wpSpin+simDt*2.0f, 6.2831853f);
                        const float bScale=static_cast<float>(vis.beaconScale);
                        const float pulseF=static_cast<float>(vis.pulse);
                        const float aAlpha=static_cast<float>(vis.arrowAlpha);
                        const float bob=(0.35f+(0.5f+0.5f*sinf(g_wpSpin*2.2f))*1.35f)*bScale;
                        g_wpNode->setPosition(wpNodePos);
                        if(g_wpArrowNode)
                        {
                            g_wpArrowNode->setVisible(true, false);
                            g_wpArrowNode->setPosition(Ogre::Vector3(0.0f, bob, 0.0f));
                            g_wpArrowNode->setScale(bScale, bScale, bScale);
                            g_wpArrowNode->setOrientation(Ogre::Quaternion(Ogre::Radian(g_wpSpin*0.85f), Ogre::Vector3::UNIT_Y));
                            if(g_wpArrowEnt) g_wpArrowEnt->setVisible(true);
                            if(!g_wpArrowFpLit.isNull() && g_wpArrowFpLit->_findNamedConstantDefinition("colour", false))
                                g_wpArrowFpLit->setNamedConstant("colour", Ogre::Vector4(0.30f+0.42f*pulseF, 0.94f+0.05f*pulseF, 1.0f, aAlpha));
                            if(!g_wpArrowFpXray.isNull() && g_wpArrowFpXray->_findNamedConstantDefinition("colour", false))
                                g_wpArrowFpXray->setNamedConstant("colour", Ogre::Vector4(0.24f+0.28f*pulseF, 0.85f+0.10f*pulseF, 1.0f, 0.32f*aAlpha));
                        }
                        if(g_wpRingNode)
                        {
                            const float rScaleXZ=bScale*(1.0f+0.25f*pulseF);
                            g_wpRingNode->setVisible(true, false);
                            g_wpRingNode->setPosition(Ogre::Vector3(0.0f, 0.15f*(std::min)(bScale, 2.0f), 0.0f));
                            g_wpRingNode->setScale(rScaleXZ, bScale, rScaleXZ);
                            g_wpRingNode->setOrientation(Ogre::Quaternion(Ogre::Radian(-g_wpSpin*0.35f), Ogre::Vector3::UNIT_Y));
                            if(g_wpRingEnt) g_wpRingEnt->setVisible(true);
                            if(!g_wpRingFpLit.isNull() && g_wpRingFpLit->_findNamedConstantDefinition("colour", false))
                                g_wpRingFpLit->setNamedConstant("colour", Ogre::Vector4(0.22f+0.38f*pulseF, 0.86f+0.12f*pulseF, 1.0f, 0.92f*aAlpha));
                            if(!g_wpRingFpXray.isNull() && g_wpRingFpXray->_findNamedConstantDefinition("colour", false))
                                g_wpRingFpXray->setNamedConstant("colour", Ogre::Vector4(0.18f+0.22f*pulseF, 0.78f+0.12f*pulseF, 0.98f, 0.24f*aAlpha));
                        }
                        if(g_wpBeamNode)
                        {
                            const double beamH=VehicleViewport::ComputeBeaconHeight(anchorPos.y, wpGoal.y, controlled->pos.y);
                            const bool showPlumb=vis.beamAlpha>0.01;
                            g_wpBeamNode->setVisible(showPlumb, false);
                            if(g_wpBeamEnt) g_wpBeamEnt->setVisible(showPlumb);
                            if(showPlumb)
                            {
                                const float pRadius=static_cast<float>(vis.pillarRadius);
                                g_wpBeamNode->setPosition(Ogre::Vector3::ZERO);
                                g_wpBeamNode->setScale(pRadius, static_cast<float>(beamH), pRadius);
                                if(!g_wpBeamFp.isNull() && g_wpBeamFp->_findNamedConstantDefinition("colour", false))
                                    g_wpBeamFp->setNamedConstant("colour", Ogre::Vector4(0.35f+0.30f*pulseF, 0.92f+0.06f*pulseF, 1.0f, static_cast<float>(vis.beamAlpha)));
                                if(!g_wpBeamFpXray.isNull() && g_wpBeamFpXray->_findNamedConstantDefinition("colour", false))
                                    g_wpBeamFpXray->setNamedConstant("colour", Ogre::Vector4(0.25f+0.20f*pulseF, 0.82f+0.10f*pulseF, 0.98f, static_cast<float>(vis.beamAlpha)*0.38f));
                            }
                        }
                        g_wpNode->setVisible(true, false);
                    }
                }
            }
        }
        else if(g_wpNode)
        {
            if(g_wpArrowEnt) g_wpArrowEnt->setVisible(false);
            if(g_wpRingEnt) g_wpRingEnt->setVisible(false);
            if(g_wpBeamEnt) g_wpBeamEnt->setVisible(false);
            g_wpNode->setVisible(false, true);
        }

        // Sync & animate multi-material, glowing blue, rotating/pumping & steaming shipboard facility visuals
        for(std::map<hand, FacilityVisualRig>::iterator fit=g_facilityVisuals.begin();fit!=g_facilityVisuals.end();)
        {
            Building* cb=VisualFacility(fit->first);
            if(!cb || !cb->rootNode || cb->rootNode->getCreator()!=fit->second.scene)
            {
                DestroyFacilityVisual(fit->second);
                g_facilityVisuals.erase(fit++);
            }
            else ++fit;
        }
        if(simDt>0.0f && !g_facilityVisuals.empty())
        {
            g_blueGlowPulsePhase=fmodf(g_blueGlowPulsePhase+simDt*2.1f, 6.2831853f);
            SetEmissiveBrightness("FBSkyBlueGlow", 0.78f+0.18f*sinf(g_blueGlowPulsePhase));
        }
        for(size_t si=0;si<activeVehicles.size();++si)
        {
            Building* ship=activeVehicles[si];
            if(!ship || !ship->rootNode) continue;
            const std::vector<hand>& children=VisualFacilityHandles(ship,visualNow);
            for(size_t ci=0;ci<children.size();++ci)
            {
                Building* cb=VisualFacility(children[ci]);
                if(!cb || !cb->rootNode || !cb->rootNode->getCreator()) continue;
                GameData* data=cb->getGameData();
                if(!data) continue;
                const std::string& tmpl=data->stringID;
                const int fkind=VehicleCatalog::PowerCore(tmpl)?1:(VehicleCatalog::BatteryBay(tmpl)?2:(VehicleCatalog::WaterPump(tmpl)?3:0));
                if(fkind==0) continue;
                const hand ch=cb->getHandle();
                std::map<hand, FacilityVisualRig>::iterator ffound=g_facilityVisuals.find(ch);
                if(ffound==g_facilityVisuals.end())
                {
                    if(g_facilityFailures.count(TargetKey(ch))) continue;
                    Ogre::SceneManager* scene=cb->rootNode->getCreator();
                    Ogre::SceneNode* dynRoot=scene?scene->getRootSceneNode(Ogre::SCENE_DYNAMIC):NULL;
                    if(!dynRoot) continue;
                    FacilityVisualRig created;
                    created.target=ch;
                    created.scene=scene;
                    created.kind=fkind;
                    try
                    {
                        EnsureSkyHullResourcePath();
                        EnsureFacilityMaterials();
                        created.entities.reserve(15);
                        created.root=dynRoot->createChildSceneNode(Ogre::SCENE_DYNAMIC, cb->rootNode->getPosition(), cb->rootNode->getOrientation());
                        if(!created.root) throw std::runtime_error("facility root null");
                        const char* staticMeshes[4]={NULL,NULL,NULL,NULL};
                        const char* staticMats[4]={NULL,NULL,NULL,NULL};
                        int staticCount=0;
                        if(fkind==1)
                        {
                            staticMeshes[0]="FBSkyPowerPit.mesh";    staticMats[0]="FBSkyPitDark";
                            staticMeshes[1]="FBSkyPowerDetail.mesh"; staticMats[1]="FBSkyPaint";
                            staticMeshes[2]="FBSkyPowerCopper.mesh"; staticMats[2]="FBSkySheet";
                            staticCount=3;
                        }
                        else if(fkind==2)
                        {
                            staticMeshes[0]="FBSkyBatteryPit.mesh";    staticMats[0]="FBSkyPitDark";
                            staticMeshes[1]="FBSkyBatteryDetail.mesh"; staticMats[1]="FBSkyPaint";
                            staticMeshes[2]="FBSkyBatteryCopper.mesh"; staticMats[2]="FBSkySheet";
                            staticMeshes[3]="FBSkyBatteryGlow.mesh";   staticMats[3]="FBSkyBlueGlow";
                            staticCount=4;
                        }
                        else
                        {
                            staticMeshes[0]="FBSkyWaterPlate.mesh";  staticMats[0]="FBSkyPlate";
                            staticMeshes[1]="FBSkyWaterDetail.mesh"; staticMats[1]="FBSkyPaint";
                            staticMeshes[2]="FBSkyWaterCopper.mesh"; staticMats[2]="FBSkySheet";
                            staticCount=3;
                        }
                        for(int mk=0;mk<staticCount;++mk)
                        {
                            Ogre::Entity* ent=NewFacilityEntity(created,created.root,staticMeshes[mk]);
                            ApplyEntityMaterial(ent, staticMats[mk]);
                            created.root->attachObject(ent);
                            if(fkind==2 && mk==3) created.glowEnt=ent;
                        }
                        if(fkind==1)
                        {
                            for(int rk=0;rk<2;++rk)
                            {
                                const float rx=(rk==0)?-16.0f:16.0f;
                                created.rotors[rk]=created.root->createChildSceneNode(Ogre::SCENE_DYNAMIC, Ogre::Vector3(rx, 3.2f, -6.0f), Ogre::Quaternion::IDENTITY);
                                Ogre::Entity* ent=NewFacilityEntity(created,created.rotors[rk],"FBSkyCoreRotor.mesh");
                                ApplyEntityMaterial(ent, "FBSkySheet"); created.rotors[rk]->attachObject(ent);
                            }
                            const float pistonZ[4]={-19.0f, -10.0f, -1.0f, 8.0f};
                            for(int pk=0;pk<4;++pk)
                            {
                                created.pistons[pk]=created.root->createChildSceneNode(Ogre::SCENE_DYNAMIC, Ogre::Vector3(0.0f, 2.8f, pistonZ[pk]), Ogre::Quaternion::IDENTITY);
                                Ogre::Entity* ent=NewFacilityEntity(created,created.pistons[pk],"FBSkyCorePiston.mesh");
                                ApplyEntityMaterial(ent, "FBSkyIron"); created.pistons[pk]->attachObject(ent);
                            }
                            for(int sk=0;sk<6;++sk)
                            {
                                created.steam[sk]=created.root->createChildSceneNode(Ogre::SCENE_DYNAMIC, Ogre::Vector3(0.0f, 6.0f, 0.0f), Ogre::Quaternion::IDENTITY);
                                Ogre::Entity* ent=NewFacilityEntity(created,created.steam[sk],"FBSkySteamPuff.mesh");
                                ent->setRenderQueueGroup(83); ent->setCastShadows(false); ApplyEntityMaterial(ent, "FBSkySteam"); created.steam[sk]->attachObject(ent); created.steam[sk]->setVisible(false);
                            }
                        }
                        ffound=g_facilityVisuals.insert(std::make_pair(ch, created)).first;
                    }
                    catch(...)
                    {
                        DestroyFacilityVisual(created);
                        g_facilityFailures[TargetKey(ch)]=visualNow;
                        Record("VEHICLE_FACILITY_VISUAL_WAIT template="+tmpl);
                        continue;
                    }
                }
                FacilityVisualRig& frig=ffound->second;
                if(!frig.root) continue;
                VehicleVisualUpdates::SyncRoot(frig.root,cb->rootNode);
                UseableStuff* us=cb->getUseableStuff();
                if(frig.kind==1)
                {
                    const bool running=us && us->getPowerOutput()>0.5f;
                    if(!VehicleVisualUpdates::AnimateCore(frig.coreInitialized,simDt,running,frig.spinSpeed)) continue;
                    const float targetSpin=running?1.0f:0.0f;
                    if(simDt>0.0f)
                    {
                        const float step=simDt*(running?1.2f:0.8f);
                        if(frig.spinSpeed<targetSpin) frig.spinSpeed=(std::min)(targetSpin, frig.spinSpeed+step);
                        else frig.spinSpeed=(std::max)(targetSpin, frig.spinSpeed-step);
                        frig.phase=fmodf(frig.phase+simDt*5.8f*frig.spinSpeed, 6.2831853f);
                    }
                    for(int rk=0;rk<2;++rk)
                    {
                        if(frig.rotors[rk])
                            frig.rotors[rk]->setOrientation(Ogre::Quaternion(Ogre::Radian((rk==0?1.0f:-1.0f)*frig.phase), Ogre::Vector3::UNIT_Z));
                    }
                    const float pistonZ[4]={-19.0f, -10.0f, -1.0f, 8.0f};
                    for(int pk=0;pk<4;++pk)
                    {
                        if(frig.pistons[pk])
                            frig.pistons[pk]->setPosition(Ogre::Vector3(0.0f, 2.8f+1.05f*sinf(frig.phase*1.5f+pk*1.5707963f), pistonZ[pk]));
                    }
                    static const float steamXZ[6][2]={{-16.0f,-14.0f},{16.0f,-14.0f},{-12.0f,3.0f},{12.0f,3.0f},{-24.5f,20.8f},{24.5f,20.8f}};
                    for(int sk=0;sk<6;++sk)
                    {
                        if(!frig.steam[sk]) continue;
                        if(frig.spinSpeed<=0.08f) { frig.steam[sk]->setVisible(false); continue; }
                        if(simDt>0.0f) frig.steamAge[sk]=fmodf(frig.steamAge[sk]+simDt*0.42f*frig.spinSpeed, 1.0f);
                        const float age=frig.steamAge[sk];
                        const float env=sinf(age*3.1415926f);
                        const float puffScale=(5.0f+age*13.0f)*env;
                        if(puffScale<=0.5f) { frig.steam[sk]->setVisible(false); continue; }
                        const float baseH=(sk>=4)?14.0f:6.2f;
                        const float driftX=sinf(age*4.2f+sk*1.7f)*2.4f;
                        const float driftZ=cosf(age*3.1f+sk*2.3f)*1.8f;
                        frig.steam[sk]->setVisible(true);
                        frig.steam[sk]->setPosition(Ogre::Vector3(steamXZ[sk][0]+driftX, baseH+age*28.0f, steamXZ[sk][1]+driftZ));
                        frig.steam[sk]->setOrientation(Ogre::Quaternion(Ogre::Radian(age*2.0f+sk), Ogre::Vector3::UNIT_Y));
                        frig.steam[sk]->setScale(puffScale*0.72f, puffScale*1.45f, puffScale*0.72f);
                    }
                    frig.coreInitialized=true;
                }
                else if(frig.kind==2 && frig.glowEnt)
                {
                    const bool charged=!us || us->powerTimeStored>0.01f;
                    if(charged!=frig.glowActive)
                    {
                        frig.glowActive=charged;
                        ApplyEntityMaterial(frig.glowEnt, charged?"FBSkyBlueGlow":"FBSkyBlueGlowDim");
                    }
                }
            }
        }
        for(std::map<TargetKey,VisualFacilities>::iterator it=g_visualFacilities.begin();it!=g_visualFacilities.end();)
            if(it->second.frame!=g_visualFrame) g_visualFacilities.erase(it++);else ++it;
    }
