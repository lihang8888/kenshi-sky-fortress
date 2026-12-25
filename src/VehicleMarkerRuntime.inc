// SPDX-License-Identifier: GPL-3.0-or-later
// A fixed-size widget pool; no GUI allocation or whole-world search per frame.
    void HideVehicleMarkers()
    {
        for(int i=0;i<32;++i) if(g_fleetMarkers[i]) g_fleetMarkers[i]->setVisible(false);
        if(g_waypointBadge) g_waypointBadge->setVisible(false);
        if(g_waypointMarker) g_waypointMarker->setVisible(false);
    }
    void UpdateVehicleMarker(float elapsed)
    {
        HideVehicleMarkers();
        if(!g_vehicleMarker || !InGame() || !g_cameraReady || !ou->player || !ou->player->camera) return;
        if(!ShipCommandActive()) return;
        CameraClass* camera=ou->player->camera;if(!camera->camera) return;
        MyGUI::RenderManager* render=MyGUI::RenderManager::getInstancePtr();if(!render) return;
        const MyGUI::IntSize screen=render->getViewSize();
        const Ogre::Matrix4& viewMatrix=camera->camera->getViewMatrix();
        const Ogre::Matrix4& projection=camera->camera->getProjectionMatrix();
        g_markerTextTime+=elapsed>0?(elapsed>1?1:elapsed):0;
        const bool captionDue=g_markerTextTime>=0.2f;if(captionDue) g_markerTextTime=0;
        Building* controlled=g_target.getBuilding();
        if(!OwnVehicle(controlled) || !controlled->rootNode || !controlled->isPhysical()) return;
        Ogre::SceneManager* scene=controlled->rootNode->getCreator();if(!scene) return;
        const Ogre::Vector3 origin=scene->getRelativeOrigin();
        const Vector relativeOrigin(origin.x,origin.y,origin.z);

        const bool previewing=g_waypointPreviewActive && !GroundLocked() && !StationLocked();
        const bool cruising=g_freeFlight.active() && g_freeFlight.mode()==DeckDrive::DESTINATION && !g_freeFlight.braking();
        if(!previewing && !cruising) return;

        const Vector goal=previewing?g_waypointPreviewGoal:g_freeFlight.goal();
        const double remaining=DeckCruise::Length(Vector(goal.x-controlled->pos.x,0,goal.z-controlled->pos.z));
        if(!previewing && remaining<=8.0) return;

        const Vector projWorld=VehicleViewport::SelectWaypointAnchor(goal,g_waypointGroundPos,g_waypointHasSurface);
        const Ogre::Vector3 camRel=camera->camera->getDerivedPosition();
        const Ogre::Vector3 wpRel(
            static_cast<float>(projWorld.x)-origin.x,
            static_cast<float>(projWorld.y)-origin.y,
            static_cast<float>(projWorld.z)-origin.z);
        const double camDist=static_cast<double>((wpRel-camRel).length());
        const double pulseAge=g_waypointSetStamp?static_cast<double>(static_cast<DWORD>(GetTickCount()-g_waypointSetStamp))/1000.0:10.0;
        const VehicleViewport::WaypointVisual vis=VehicleViewport::ComputeWaypointVisual(camDist,remaining,pulseAge);

        VehicleViewport::Marker target;
        if(!VehicleViewport::ProjectWorld(projWorld,relativeOrigin,viewMatrix,projection,target)) return;
        const int sx=static_cast<int>(target.x*screen.width+0.5);
        const int sy=static_cast<int>(target.y*screen.height+0.5);

        if(g_waypointBadge && g_waypointMarker)
        {
            const int bw=190,bh=26;
            const int bx=(std::max)(4,(std::min)(screen.width-bw-4,sx-bw/2));
            int by=target.edge?(sy-bh/2):(sy-40);
            if(!target.edge && by<4) by=sy+18;
            by=(std::max)(4,(std::min)(screen.height-bh-4,by));
            g_waypointBadge->setCoord(bx,by,bw,bh);
            g_waypointBadge->setVisible(true);
            g_waypointMarker->setVisible(true);
            if(captionDue || g_waypointCaptionDirty)
            {
                g_waypointCaptionDirty=false;
                const double etaSpeed=cruising
                    ?(std::max)(g_freeFlight.horizontalSpeed(),g_freeFlight.routeSpeed())
                    :g_driveSpeed;
                const int eta=VehicleTerrainFollow::VoyageEtaSeconds(remaining,etaSpeed);
                const std::wstring etaText=VehicleTerrainFollow::FormatEta(eta);
                const wchar_t* prefix=target.edge
                    ?VehicleViewport::DirectionArrow(target.direction)
                    :(vis.distanceTier==2?L"◈":(vis.distanceTier==1?L"◎":L"▼"));
                std::wostringstream caption;
                caption<<prefix<<L" "<<VehicleViewport::FormatDistance(VehicleAltitude::ToMeters(remaining));
                if(!etaText.empty() && (vis.distanceTier>=1 || target.edge)) caption<<L" · "<<etaText;
                if(g_streamWaiting || g_freeFlight.waitingForRegion()) caption<<L" · 加载中";
                SetText(g_waypointMarker,caption.str());
                if(g_waypointBadgeBg)
                {
                    g_waypointBadgeBg->setColour(target.edge
                        ?MyGUI::Colour(0.14f,0.12f,0.06f)
                        :MyGUI::Colour(0.06f,0.11f,0.15f));
                }
                g_waypointMarker->setTextColour(target.edge
                    ?MyGUI::Colour(1.0f,0.88f,0.38f)
                    :(vis.pulse>0.1
                        ?MyGUI::Colour(0.75f,0.99f,1.0f)
                        :MyGUI::Colour(0.45f,0.96f,1.0f)));
            }
        }
    }
