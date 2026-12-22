// SPDX-License-Identifier: GPL-3.0-or-later
// Read-only bounded terrain survey. No building/physics/navigation mutation.
    bool GroundSurface(const Vector& point,double& ground,bool& water)
    {
        if(!g_groundReady || !InGame() || !ou->zoneMgr || !point.finite()) return false;
        if(FlightGroundHeight(point,ground))
        { water=UtilityT::getPositionInWater(static_cast<float>(point.x),static_cast<float>(point.z));return true; }
        const Ogre::Vector3 p(static_cast<float>(point.x),0,static_cast<float>(point.z));
        ZoneMap* zone=ou->zoneMgr->getZoneMap(p);
        if(!zone || !zone->isLoadedMT() || !zone->terrainCollision) return false;
        // Direct loaded-zone height avoids the renderer fallback in UtilityT.
        ground=zone->getTerrainHeight(p.x,p.z);
        if(!_finite(ground) || ground<=-100000 || ground>=100000) return false;
        water=UtilityT::getPositionInWater(p.x,p.z);return true;
    }

    struct NativeTerrainHit
    {
        bool hit;
        unsigned char level;
        unsigned char pad[2];
        Ogre::Vector3 point;
        Ogre::Vector3 normal;
        NativeTerrainHit() : hit(false), level(0), point(Ogre::Vector3::ZERO), normal(Ogre::Vector3::UNIT_Y) { pad[0]=pad[1]=0; }
    };
    typedef char NativeTerrainHitSizeCheck[sizeof(NativeTerrainHit)==28?1:-1];
    typedef NativeTerrainHit* (__fastcall *NativeTerrainIntersectFn)(const void*, NativeTerrainHit*, const Ogre::Ray*);
    typedef NativeTerrainHit* (__fastcall *NativeTerrainHeightFn)(const void*, NativeTerrainHit*, const Ogre::Vector3*);

    inline const void* ResolveLiveTerrainPtr()
    {
        static const void* const* s_terrainSlot=NULL;
        static bool s_probed=false;
        if(!s_probed)
        {
            s_probed=true;
            const HMODULE kenshiLib=GetModuleHandleW(L"KenshiLib.dll");
            if(kenshiLib)
            {
                void* stub=reinterpret_cast<void*>(GetProcAddress(kenshiLib,
                    "?getApproxTerrainHeightFromRenderer@UtilityT@@SAMAEBVVector3@Ogre@@AEAV23@@Z"));
                if(!stub)
                    stub=reinterpret_cast<void*>(GetProcAddress(kenshiLib,
                        "?getTerrainHeightFromRenderer@UtilityT@@SAMAEBVVector3@Ogre@@_NH@Z"));
                if(stub)
                {
                    const intptr_t realFn=KenshiLib::GetRealAddress(stub);
                    if(realFn)
                    {
                        MEMORY_BASIC_INFORMATION mbi;
                        if(VirtualQuery(reinterpret_cast<const void*>(realFn),&mbi,sizeof(mbi)) &&
                           mbi.State==MEM_COMMIT && !(mbi.Protect & (PAGE_GUARD|PAGE_NOACCESS)) &&
                           reinterpret_cast<size_t>(mbi.BaseAddress)+mbi.RegionSize>=static_cast<size_t>(realFn)+64)
                        {
                            const unsigned char* p=reinterpret_cast<const unsigned char*>(realFn);
                            for(int i=0;i<=57;++i)
                            {
                                if(p[i]==0x48 && p[i+1]==0x8B && p[i+2]==0x0D)
                                {
                                    int disp=0;
                                    std::memcpy(&disp,p+i+3,4);
                                    const void* const* cand=reinterpret_cast<const void* const*>(realFn+i+7+static_cast<intptr_t>(disp));
                                    MEMORY_BASIC_INFORMATION smbi;
                                    if(VirtualQuery(cand,&smbi,sizeof(smbi)) &&
                                       smbi.State==MEM_COMMIT && !(smbi.Protect & (PAGE_GUARD|PAGE_NOACCESS)) &&
                                       reinterpret_cast<size_t>(smbi.BaseAddress)+smbi.RegionSize>=reinterpret_cast<size_t>(cand)+sizeof(void*))
                                    {
                                        s_terrainSlot=cand;
                                        break;
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
        if(!s_terrainSlot) return NULL;
        const void* t=*s_terrainSlot;
        if(!t) return NULL;
        MEMORY_BASIC_INFORMATION tmbi;
        if(!VirtualQuery(t,&tmbi,sizeof(tmbi)) || tmbi.State!=MEM_COMMIT || (tmbi.Protect & (PAGE_GUARD|PAGE_NOACCESS)) ||
           reinterpret_cast<size_t>(tmbi.BaseAddress)+tmbi.RegionSize<reinterpret_cast<size_t>(t)+0x30)
            return NULL;
        return t;
    }

    inline void ResolveTerrainPluginFns(
        NativeTerrainIntersectFn& outIntersect,
        NativeTerrainHeightFn& outHeight,
        NativeTerrainHeightFn& outApprox)
    {
        static bool s_done=false;
        static NativeTerrainIntersectFn s_intersect=NULL;
        static NativeTerrainHeightFn s_height=NULL;
        static NativeTerrainHeightFn s_approx=NULL;
        if(!s_done)
        {
            const HMODULE terrMod=GetModuleHandleW(L"Plugin_Terrain_x64.dll");
            if(terrMod)
            {
                s_done=true;
                s_intersect=reinterpret_cast<NativeTerrainIntersectFn>(
                    GetProcAddress(terrMod,"?intersect@Terrain@@QEBA?AUHit@1@AEBVRay@Ogre@@@Z"));
                s_height=reinterpret_cast<NativeTerrainHeightFn>(
                    GetProcAddress(terrMod,"?getHeight@Terrain@@QEBA?AUHit@1@AEBVVector3@Ogre@@@Z"));
                s_approx=reinterpret_cast<NativeTerrainHeightFn>(
                    GetProcAddress(terrMod,"?getApproximateHeight@Terrain@@QEBA?AUHit@1@AEBVVector3@Ogre@@@Z"));
            }
        }
        outIntersect=s_intersect;
        outHeight=s_height;
        outApprox=s_approx;
    }

    bool RaycastVisualTerrain(const Ogre::Ray& ray,Vector& outPoint)
    {
        if(!InGame()) return false;
        const void* terrain=ResolveLiveTerrainPtr();
        if(!terrain) return false;
        NativeTerrainIntersectFn intersectFn=NULL;
        NativeTerrainHeightFn heightFn=NULL,approxFn=NULL;
        ResolveTerrainPluginFns(intersectFn,heightFn,approxFn);
        if(!intersectFn) return false;
        NativeTerrainHit th;
        intersectFn(terrain,&th,&ray);
        if(!th.hit) return false;
        const Vector pt(static_cast<double>(th.point.x),static_cast<double>(th.point.y),static_cast<double>(th.point.z));
        if(!pt.finite()) return false;
        outPoint=pt;
        return true;
    }

    bool ResolveWaypointGroundY(double x,double z,double& outY)
    {
        if(!InGame() || !_finite(x) || !_finite(z)) return false;
        double ground=0.0;bool wet=false;
        if(GroundSurface(Vector(x,0.0,z),ground,wet))
        {
            outY=(wet && ground<100.0)?100.0:ground;
            return true;
        }
        const void* terrain=ResolveLiveTerrainPtr();
        if(!terrain) return false;
        NativeTerrainIntersectFn intersectFn=NULL;
        NativeTerrainHeightFn heightFn=NULL,approxFn=NULL;
        ResolveTerrainPluginFns(intersectFn,heightFn,approxFn);
        const Ogre::Vector3 probe(static_cast<float>(x),0.0f,static_cast<float>(z));
        if(heightFn)
        {
            NativeTerrainHit th;
            heightFn(terrain,&th,&probe);
            if(th.hit && _finite(th.point.y) && th.point.y>-50000.0f && th.point.y<50000.0f)
            {
                const double y=static_cast<double>(th.point.y);
                outY=(std::max)(y,100.0);
                return true;
            }
        }
        if(approxFn)
        {
            NativeTerrainHit th;
            approxFn(terrain,&th,&probe);
            if(th.hit && _finite(th.point.y) && th.point.y>-50000.0f && th.point.y<50000.0f)
            {
                const double y=static_cast<double>(th.point.y);
                outY=(std::max)(y,100.0);
                return true;
            }
        }
        return false;
    }

    bool GroundPose(Building* b,Vector& root,Vector& center,Vector& half)
    {
        if(!OwnVehicle(b) || !b->isPhysical()) return false;
        const Ogre::Aabb box=b->getAABB();if(!ValidBounds(box)) return false;
        root=PositionOf(b);center=Vector(box.mCenter.x,box.mCenter.y,box.mCenter.z);
        half=Vector(box.mHalfSize.x,box.mHalfSize.y,box.mHalfSize.z);return true;
    }

    void RefreshGroundSurvey(MyGUI::WidgetPtr)
    {
        g_groundSurvey.clear();g_groundUID.clear();g_groundPaintTime=1;
        Building* b=g_target.getBuilding();Vector root,center,half;
        if(!DriverPlayable() || !g_groundReady || !GroundPose(b,root,center,half))
        { g_groundMessage=L"载具或地形接口未就绪。";return; }
        if(FlightMotionActive()) { g_groundMessage=L"请先刹停，再检查完整占地；航行中仪表仍更新中心高度。";return; }
        if(!g_groundSurvey.start(root,center,half)) { g_groundMessage=L"载具占地无效，未开始检查。";return; }
        g_groundUID=VehicleUID(b);g_groundRotation=b->getOrientation();g_groundMessage.clear();
        Record("VEHICLE_GROUND_BEGIN uid="+g_groundUID+" grid=9x9 budget=9/frame aabbOnly=1 automaticDescent=0");
    }
    void ToggleGroundWindow(MyGUI::WidgetPtr)
    {
        g_groundVisible=!g_groundVisible;
        if(g_groundVisible) RefreshGroundSurvey(NULL);
        if(g_groundWindow) g_groundWindow->setVisible(g_groundVisible && InGame());
    }
    void ResetGroundSurvey()
    {
        g_groundSurvey.clear();g_groundUID.clear();g_groundMessage.clear();g_groundVisible=false;
        g_centerGroundKnown=false;g_centerGroundClock=1;
        if(g_groundWindow) g_groundWindow->setVisible(false);
    }
    void UpdateGroundSurvey(float elapsed)
    {
        try
        {
        Building* b=g_target.getBuilding();
        g_centerGroundClock+=elapsed>0?(elapsed>1?1:elapsed):0;
        if((g_driveVisible || HelmPilotingActive() || OwnVehicle(b)) && g_centerGroundClock>=0.5f)
        {
            g_centerGroundClock=0;g_centerGroundKnown=false;
            if(OwnVehicle(b))
            {
                g_centerGroundUID=VehicleUID(b);g_centerGroundPoint=PositionOf(b);
                g_centerGroundKnown=GroundSurface(g_centerGroundPoint,g_centerGroundHeight,g_centerWater);
            }
        }
        if(g_groundWindow) g_groundWindow->setVisible(InGame() && g_groundVisible);
        if(!g_groundVisible || !g_groundText) return;
        Vector root,center,half;
        const bool pose=GroundPose(b,root,center,half);
        if(g_groundSurvey.report().status!=VehicleGround::EMPTY &&
            (!pose || VehicleUID(b)!=g_groundUID || fabs(g_groundRotation.Dot(b->getOrientation()))<0.999999f || !g_groundSurvey.matches(root,center,half)))
        {
            g_groundSurvey.clear();g_groundUID.clear();
            g_groundMessage=L"平台位置、形状或目标已变化；请刹停后重新检查。";
        }
        const bool changing=g_groundSurvey.pending();
        if(changing)
        {
            for(unsigned int k=0;k<VehicleGround::PER_FRAME && g_groundSurvey.pending();++k)
            {
                const Vector point=g_groundSurvey.sample(g_groundSurvey.next()).position;
                double ground=0;bool water=false;const bool found=GroundSurface(point,ground,water);
                g_groundSurvey.add(found,found,ground,water);
            }
            if(!g_groundSurvey.pending())
            {
                const VehicleGround::Report& r=g_groundSurvey.report();std::ostringstream event;
                event<<"VEHICLE_GROUND_RESULT uid="<<g_groundUID<<" status="<<r.status<<" valid="<<r.valid<<"/81 wet="<<r.wet
                    <<" terrainRange="<<r.minimum<<':'<<r.maximum<<" aabbClearance="<<r.clearance
                    <<" suggestedRoot="<<r.suggestedRoot<<" sampleGap="<<r.maxGap<<" obstaclesVerified=0 boardingVerified=0 landingAllowed=0";
                Record(event.str());
            }
        }
        g_groundPaintTime+=elapsed>0?(elapsed>1?1:elapsed):0;
        if(!changing && g_groundPaintTime<0.25f) return;
        g_groundPaintTime=0;
        const VehicleGround::Report& r=g_groundSurvey.report();std::wostringstream header,detail;
        header<<L"地面预检 · "<<VehicleName(b)<<L"\n";
        if(r.status==VehicleGround::EMPTY) header<<g_groundMessage;
        else header<<L"占地采样 "<<r.checked<<L" / 81；有效 "<<r.valid<<L"；水面 "<<r.wet<<L"\n世界坐标：上方 +Z，右方 +X";
        SetText(g_groundText,header.str());
        if(r.status==VehicleGround::SAMPLING) detail<<L"正在分帧检查，平台姿态变化会使结果失效。";
        else if(r.status==VehicleGround::INCOMPLETE) detail<<L"数据不完整：部分地形未加载或没有有效高度。";
        else if(r.complete())
        {
            detail<<std::fixed<<std::setprecision(1)
                <<L"地形高度 "<<r.minimum<<L" ～ "<<r.maximum<<L"；高差 "<<r.maximum-r.minimum
                <<L"\n包围盒底部估算净空 "<<r.clearance<<L"；采样间隔 "<<r.maxGap;
            if(r.status==VehicleGround::WATER) detail<<L"\n含水面：不适用陆地停泊建议。";
            else if(r.status==VehicleGround::ROUGH) detail<<L"\n地形高差或采样间隔过大：不提供停泊建议。";
            else detail<<L"\n地形筛查通过；包围盒参考高度 "<<r.suggestedRoot
                <<(r.descent>=0?L"；预计可降 ":L"；需升高 ")<<fabs(r.descent);
            detail<<L"\n仅地形估算；障碍、真实船底和上下船通道待核验。";
        }
        else detail<<L"保持水平，只检查不移动；本版不自动下降。";
        SetText(g_groundDetail,detail.str());
        for(unsigned int row=0;row<9;++row) for(unsigned int col=0;col<9;++col)
        {
            const unsigned int index=(8-row)*9+col;MyGUI::TextBox* cell=g_groundCells[row*9+col];if(!cell) continue;
            const VehicleGround::Sample& s=g_groundSurvey.sample(index);std::wostringstream caption;
            MyGUI::Colour color(0.6f,0.6f,0.6f);
            if(index>=r.checked || r.status==VehicleGround::EMPTY) caption<<L"·";
            else if(!s.valid) { caption<<L"×";color=MyGUI::Colour(1,0.4f,0.4f); }
            else
            {
                caption<<std::fixed<<std::setprecision(0)<<s.ground;
                color=s.water?MyGUI::Colour(0.3f,0.7f,1):
                    (r.maximum-s.ground<0.5?MyGUI::Colour(1,0.8f,0.3f):MyGUI::Colour(0.5f,1,0.6f));
            }
            SetText(cell,caption.str());cell->setTextColour(color);
        }
        }
        catch(const std::exception& e)
        {
            g_groundSurvey.clear();g_centerGroundKnown=false;
            g_groundMessage=L"地形检查异常，已停止检查；航行未改变。";
            Record(std::string("VEHICLE_GROUND_ERROR: ")+e.what());
            SetText(g_groundText,g_groundMessage);
        }
    }
