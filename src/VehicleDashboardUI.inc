// SPDX-License-Identifier: GPL-3.0-or-later
    const float DASH_WIDTH=1060.0f,DASH_HEIGHT=172.0f;
    void StyleDashboardButton(MyGUI::Button* button,bool isMarker)
    {
        // An empty native button keeps event/focus behavior. Its visible solid
        // background and independent label have no inherited button-text states.
        DashboardFace face;
        face.background=button->createWidgetReal<MyGUI::Widget>("WhiteSkin",0,0,1,1,MyGUI::Align::Stretch);
        face.background->setColour(MyGUI::Colour(0.10f,0.23f,0.30f));face.background->setNeedMouseFocus(false);face.background->setNeedKeyFocus(false);
        face.label=button->createWidgetReal<MyGUI::TextBox>("Kenshi_TextboxStandardText",0.03f,0.08f,0.94f,0.84f,MyGUI::Align::Stretch);
        face.label->setFontHeight(18);face.label->setTextColour(MyGUI::Colour(0.96f,0.98f,1));face.label->setTextAlign(MyGUI::Align::Center);
        face.label->setNeedMouseFocus(false);face.label->setNeedKeyFocus(false);button->setNeedKeyFocus(false);
        face.isMarker=isMarker;
        g_dashboardFaces[button]=face;
    }
    void PaintMarkerButton(MyGUI::Button* button,bool active,bool preparing)
    {
        std::map<MyGUI::TextBox*,DashboardFace>::iterator i=g_dashboardFaces.find(button);
        if(i==g_dashboardFaces.end()) return;
        if(active)
        {
            i->second.background->setColour(MyGUI::Colour(0.06f,0.28f,0.34f));
            i->second.label->setTextColour(MyGUI::Colour(0.35f,0.96f,1.0f));
        }
        else if(preparing)
        {
            i->second.background->setColour(MyGUI::Colour(0.24f,0.19f,0.08f));
            i->second.label->setTextColour(MyGUI::Colour(1.0f,0.84f,0.40f));
        }
        else
        {
            i->second.background->setColour(MyGUI::Colour(0.13f,0.14f,0.16f));
            i->second.label->setTextColour(MyGUI::Colour(0.74f,0.78f,0.82f));
        }
    }
    void PaintDashboardButtons()
    {
        MyGUI::InputManager* input=MyGUI::InputManager::getInstancePtr();
        MyGUI::Widget* hover=input?input->getMouseFocusWidget():NULL;
        for(std::map<MyGUI::TextBox*,DashboardFace>::iterator i=g_dashboardFaces.begin();i!=g_dashboardFaces.end();++i)
        {
            if(i->second.isMarker) continue;
            MyGUI::Button* button=i->first->castType<MyGUI::Button>(false);if(!button) continue;
            const bool enabled=button->getEnabled(),selected=button->getStateSelected();
            i->second.background->setColour(!enabled?MyGUI::Colour(0.11f,0.13f,0.15f):((selected || hover==button)?MyGUI::Colour(0.12f,0.32f,0.38f):MyGUI::Colour(0.10f,0.23f,0.30f)));
            i->second.label->setTextColour(enabled?MyGUI::Colour(0.96f,0.98f,1):MyGUI::Colour(0.72f,0.76f,0.80f));
        }
    }
    MyGUI::Widget* DashPanel(MyGUI::Widget* parent,int x,int y,int width,int height,const MyGUI::Colour& color)
    {
        MyGUI::Widget* panel=parent->createWidgetReal<MyGUI::Widget>("WhiteSkin",x/DASH_WIDTH,y/DASH_HEIGHT,width/DASH_WIDTH,height/DASH_HEIGHT,MyGUI::Align::Default);
        panel->setColour(color);panel->setNeedMouseFocus(false);panel->setNeedKeyFocus(false);return panel;
    }
    MyGUI::TextBox* DashText(MyGUI::Widget* parent,int x,int y,int width,int height,const wchar_t* text,int font,const MyGUI::Colour& color)
    {
        MyGUI::TextBox* label=parent->createWidgetReal<MyGUI::TextBox>("Kenshi_TextboxStandardText",x/DASH_WIDTH,y/DASH_HEIGHT,width/DASH_WIDTH,height/DASH_HEIGHT,MyGUI::Align::Default);
        SetText(label,text);label->setFontHeight(font);label->setTextColour(color);
        label->setTextAlign(MyGUI::Align::Left|MyGUI::Align::Top);label->setNeedMouseFocus(false);label->setNeedKeyFocus(false);return label;
    }
    MyGUI::Button* DashButton(MyGUI::Widget* parent,int x,int y,int width,const wchar_t* text,ClickHandler handler)
    {
        MyGUI::Button* button=parent->createWidgetReal<MyGUI::Button>("PanelEmpty",x/DASH_WIDTH,y/DASH_HEIGHT,width/DASH_WIDTH,34/DASH_HEIGHT,MyGUI::Align::Default);
        StyleDashboardButton(button);SetText(button,text);button->eventMouseButtonClick+=MyGUI::newDelegate(handler);return button;
    }
    std::wstring DashboardSettingsPath()
    {
        HMODULE module=NULL;wchar_t path[MAX_PATH];
        if(!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
            reinterpret_cast<LPCWSTR>(&Record),&module)) return L"";
        const DWORD n=GetModuleFileNameW(module,path,MAX_PATH);if(!n || n>=MAX_PATH) return L"";
        wchar_t* name=std::wcsrchr(path,L'\\');if(!name || wcscpy_s(name+1,MAX_PATH-(name+1-path),L"settings.ini")) return L"";
        return path;
    }
    MyGUI::Widget* HudPanel(MyGUI::Widget* parent,int x,int y,int width,int height,const MyGUI::Colour& color)
    {
        MyGUI::Widget* panel=parent->createWidget<MyGUI::Widget>("WhiteSkin",x,y,width,height,MyGUI::Align::Default);
        panel->setColour(color);panel->setNeedMouseFocus(false);panel->setNeedKeyFocus(false);return panel;
    }
    MyGUI::TextBox* HudText(MyGUI::Widget* parent,int x,int y,int width,int height,const wchar_t* text,int font,const MyGUI::Colour& color)
    {
        MyGUI::TextBox* label=parent->createWidget<MyGUI::TextBox>("Kenshi_TextboxStandardText",x,y,width,height,MyGUI::Align::Default);
        SetText(label,text);label->setFontHeight(font);label->setTextColour(color);
        label->setTextAlign(MyGUI::Align::Left|MyGUI::Align::VCenter);label->setNeedMouseFocus(false);label->setNeedKeyFocus(false);return label;
    }
    MyGUI::Button* HudButton(MyGUI::Widget* parent,int x,int y,int width,int height,const wchar_t* text,ClickHandler handler,bool isMarker=false)
    {
        MyGUI::Button* button=parent->createWidget<MyGUI::Button>("PanelEmpty",x,y,width,height,MyGUI::Align::Default);
        StyleDashboardButton(button,isMarker);SetText(button,text);button->eventMouseButtonClick+=MyGUI::newDelegate(handler);return button;
    }
    void SetHudButtonFont(MyGUI::Button* button,int fontHeight)
    {
        const std::map<MyGUI::TextBox*,DashboardFace>::iterator i=g_dashboardFaces.find(button);
        if(i!=g_dashboardFaces.end() && i->second.label) i->second.label->setFontHeight(fontHeight);
    }
    void UpdateDashboardDock()
    {
        // Minimalist Bridge HUD docks automatically top-center via screen size.
    }
    void CreateVehicleDashboard(MyGUI::Gui* gui,const MyGUI::IntSize& view)
    {
        const VehicleHudPolicy::BridgeLayout hud(view.width);
        const int barW=hud.width,barH=hud.height;
        const int drawerW=(std::min)(868,view.width-16),drawerX=(view.width-drawerW)/2;
        const int barX=(std::max)(8,(view.width-barW)/2),barY=8;
        const MyGUI::Colour background(0.055f,0.075f,0.095f),card(0.09f,0.12f,0.15f),white(0.96f,0.98f,1),muted(0.73f,0.8f,0.85f);

        // Layer 1: Compact top-center Bridge Pill (always available when own ship exists)
        g_hudBar=gui->createWidget<MyGUI::Widget>("WhiteSkin",barX,barY,barW,barH,MyGUI::Align::Default,"Window","FloatingBaseBridgePill");
        g_hudBar->setColour(background);
        g_hudAccent=HudPanel(g_hudBar,0,0,barW,3,MyGUI::Colour(0.25f,0.34f,0.40f));
        g_hudModeBtn=HudButton(g_hudBar,hud.mode,6,108,30,L"○ 接管飞艇",ToggleShipCommandMode,true);
        SetHudButtonFont(g_hudModeBtn,15);
        g_hudTelemetry=HudText(g_hudBar,hud.speed,8,hud.SpeedWidth,26,L"0.0mph",15,white);
        g_hudTelemetry->setTextAlign(MyGUI::Align::Center);
        HudPanel(g_hudBar,hud.heading-7,13,1,16,MyGUI::Colour(0.24f,0.34f,0.42f));
        g_hudHeadingText=HudText(g_hudBar,hud.heading,8,hud.HeadingWidth,26,L"000°",15,white);
        g_hudHeadingText->setTextAlign(MyGUI::Align::Center);
        HudPanel(g_hudBar,hud.trend-7,13,1,16,MyGUI::Colour(0.24f,0.34f,0.42f));
        g_hudClimbText=HudText(g_hudBar,hud.trend,8,hud.TrendWidth,26,VehicleHudPolicy::TrendLabel(0),15,muted);
        g_hudClimbText->setTextAlign(MyGUI::Align::Center);
        g_hudAltText=HudText(g_hudBar,hud.alt,8,hud.AltWidth,26,L"—",15,white);
        g_hudAltText->setTextAlign(MyGUI::Align::Left|MyGUI::Align::VCenter);
        g_takeoffButton=HudButton(g_hudBar,hud.controls+0,hud.buttonY,68,30,L"升空",ToggleTakeoff);
        SetHudButtonFont(g_takeoffButton,15);
        g_gangwayButton=HudButton(g_hudBar,hud.controls+72,hud.buttonY,92,30,L"放下舷梯",ToggleGangway);
        SetHudButtonFont(g_gangwayButton,15);
        g_gangwayButton->setVisible(false);
        g_hudSpeedBtn=HudButton(g_hudBar,hud.controls+72,hud.buttonY,92,30,L"巡航8.9 ▾",ToggleHudSpeedMenu);
        SetHudButtonFont(g_hudSpeedBtn,15);
        g_hudAltBtn=HudButton(g_hudBar,hud.controls+168,hud.buttonY,88,30,L"中空55m ▾",ToggleHudAltMenu);
        SetHudButtonFont(g_hudAltBtn,15);
        g_hudBrakeBtn=HudButton(g_hudBar,hud.controls+260,hud.buttonY,50,30,L"刹车",DashboardBrake);
        SetHudButtonFont(g_hudBrakeBtn,15);
        g_hudCamBtn=HudButton(g_hudBar,hud.controls+314,hud.buttonY,84,30,L"自由镜头",ToggleVehicleCameraFollow);
        SetHudButtonFont(g_hudCamBtn,15);
        g_cameraFollowButton=g_hudCamBtn;
        g_centerButton=HudButton(g_hudBar,hud.controls+402,hud.buttonY,50,30,L"回中",DashboardCenter);
        SetHudButtonFont(g_centerButton,15);
        g_hudExpandBtn=HudButton(g_hudBar,hud.controls+456,hud.buttonY,72,30,L"更多 ▾",ToggleDriveWindow);
        SetHudButtonFont(g_hudExpandBtn,15);
        g_hudBar->setVisible(false);

        // Layer 2: Unified Secondary Drawer (Left: 4-way fine-control D-pad, Right: 2 feature rows)
        const int dashY=barY+barH+4,dashH=152;
        const int dx=(std::max)(0,(drawerW-820)/2);
        g_driveWindow=gui->createWidget<MyGUI::Widget>("WhiteSkin",drawerX,dashY,drawerW,dashH,MyGUI::Align::Default,"Window","FloatingBaseDriverWindow");
        g_driveWindow->setColour(background);
        HudPanel(g_driveWindow,0,0,drawerW,2,MyGUI::Colour(0.14f,0.30f,0.38f));

        // Left zone: 4-way fine-control D-pad + center brake
        HudPanel(g_driveWindow,8+dx,8,206,104,card);
        g_helmForwardBtn=g_driveWindow->createWidget<MyGUI::Button>("PanelEmpty",76+dx,12,70,30,MyGUI::Align::Default);
        StyleDashboardButton(g_helmForwardBtn);SetText(g_helmForwardBtn,L"▲ 前进");SetHudButtonFont(g_helmForwardBtn,14);
        g_helmForwardBtn->eventMouseButtonPressed+=MyGUI::newDelegate(DashboardManualForwardPress);
        g_helmForwardBtn->eventMouseButtonReleased+=MyGUI::newDelegate(DashboardManualHoldRelease);

        g_helmTurnLeftBtn=g_driveWindow->createWidget<MyGUI::Button>("PanelEmpty",12+dx,45,60,30,MyGUI::Align::Default);
        StyleDashboardButton(g_helmTurnLeftBtn);SetText(g_helmTurnLeftBtn,L"↺ 左");SetHudButtonFont(g_helmTurnLeftBtn,14);
        g_helmTurnLeftBtn->eventMouseButtonPressed+=MyGUI::newDelegate(DashboardManualTurnLeftPress);
        g_helmTurnLeftBtn->eventMouseButtonReleased+=MyGUI::newDelegate(DashboardManualHoldRelease);

        g_helmStopBtn=HudButton(g_driveWindow,76+dx,45,70,30,L"■ 停",DashboardBrake);
        SetHudButtonFont(g_helmStopBtn,14);

        g_helmTurnRightBtn=g_driveWindow->createWidget<MyGUI::Button>("PanelEmpty",150+dx,45,60,30,MyGUI::Align::Default);
        StyleDashboardButton(g_helmTurnRightBtn);SetText(g_helmTurnRightBtn,L"右 ↻");SetHudButtonFont(g_helmTurnRightBtn,14);
        g_helmTurnRightBtn->eventMouseButtonPressed+=MyGUI::newDelegate(DashboardManualTurnRightPress);
        g_helmTurnRightBtn->eventMouseButtonReleased+=MyGUI::newDelegate(DashboardManualHoldRelease);

        g_helmReverseBtn=g_driveWindow->createWidget<MyGUI::Button>("PanelEmpty",76+dx,78,70,30,MyGUI::Align::Default);
        StyleDashboardButton(g_helmReverseBtn);SetText(g_helmReverseBtn,L"▼ 倒挡");SetHudButtonFont(g_helmReverseBtn,14);
        g_helmReverseBtn->eventMouseButtonPressed+=MyGUI::newDelegate(DashboardManualReversePress);
        g_helmReverseBtn->eventMouseButtonReleased+=MyGUI::newDelegate(DashboardManualHoldRelease);

        // Right zone Row 1: Flight & Mooring
        g_advTerrainFollowBtn=HudButton(g_driveWindow,224+dx,10,84,34,L"随地:开",ToggleTerrainFollow);
        SetHudButtonFont(g_advTerrainFollowBtn,14);
        g_stationButton=HudButton(g_driveWindow,314+dx,10,86,34,L"停驻发电",ToggleStation);
        SetHudButtonFont(g_stationButton,14);
        g_helmEscapeBtn=HudButton(g_driveWindow,406+dx,10,86,34,L"拔高脱困",DashboardVerticalEscape);
        SetHudButtonFont(g_helmEscapeBtn,14);
        g_crewRescueBtn=HudButton(g_driveWindow,498+dx,10,86,34,L"船员脱困",DashboardCrewRescue);
        SetHudButtonFont(g_crewRescueBtn,14);
        HudText(g_driveWindow,592+dx,15,54,24,L"离地(m)",13,muted);
        g_altitudeField=g_driveWindow->createWidget<MyGUI::EditBox>("Kenshi_EditBox",648+dx,12,72,30,MyGUI::Align::Default);
        g_altitudeField->setEditMultiLine(false);g_altitudeField->setMaxTextLength(12);g_altitudeField->setOnlyText("50");
        g_altitudeField->setFontHeight(16);g_altitudeField->setTextColour(white);g_altitudeField->eventEditSelectAccept+=MyGUI::newDelegate(AltitudeAccept);
        g_driveGo=HudButton(g_driveWindow,726+dx,10,86,34,L"执行高度",ApplyAltitude);
        SetHudButtonFont(g_driveGo,14);

        // Right zone Row 2: Camera & System
        g_advCamLockBtn=HudButton(g_driveWindow,224+dx,52,102,34,L"视角锁高:关",ToggleFreeCameraHeightLock);
        SetHudButtonFont(g_advCamLockBtn,14);
        g_advCamResetBtn=HudButton(g_driveWindow,332+dx,52,82,34,L"重置镜头",ResetVehicleCamera);
        SetHudButtonFont(g_advCamResetBtn,14);
        g_advFleetBtn=HudButton(g_driveWindow,420+dx,52,82,34,L"多船切换",ToggleFleetWindow);
        SetHudButtonFont(g_advFleetBtn,14);
        g_advRebakeBtn=HudButton(g_driveWindow,508+dx,52,82,34,L"重建导航",ForceDeckNavRebake);
        SetHudButtonFont(g_advRebakeBtn,14);
        g_driveAttach=HudButton(g_driveWindow,596+dx,52,82,34,L"退出操控",ToggleHelmSeatButton);
        SetHudButtonFont(g_driveAttach,14);
        g_advDiagBtn=HudButton(g_driveWindow,684+dx,52,54,34,L"诊断",ToggleDiagStatusWindow);
        SetHudButtonFont(g_advDiagBtn,14);
        g_advDismantleBtn=HudButton(g_driveWindow,744+dx,52,68,34,L"拆解",SafeDismantleDashboardBtn,true);
        SetHudButtonFont(g_advDismantleBtn,14);
        {
            const std::map<MyGUI::TextBox*,DashboardFace>::iterator dit=g_dashboardFaces.find(g_advDismantleBtn);
            if(dit!=g_dashboardFaces.end() && dit->second.background)
                dit->second.background->setColour(MyGUI::Colour(0.36f,0.10f,0.10f));
        }
        g_advDiagText=HudText(g_driveWindow,224+dx,92,588,18,L"甲板与视角状态",12,muted);

        // Footer strip
        HudPanel(g_driveWindow,8,116,drawerW-16,1,MyGUI::Colour(0.16f,0.26f,0.34f));
        g_driveStatus=HudText(g_driveWindow,10,121,drawerW-320,24,(L"按 "+g_hotkeyToggle.label+L" 接管飞艇 · "+g_hotkeyFocus.label+L" 回到飞艇").c_str(),14,white);
        g_driveHelp=HudText(g_driveWindow,drawerW-308,123,300,20,(g_hotkeyToggle.label+L" 切换指令 · "+g_hotkeyFocus.label+L" 返回飞艇").c_str(),12,muted);
        g_driveHelp->setTextAlign(MyGUI::Align::Right|MyGUI::Align::VCenter);
        g_driveWindow->setVisible(false);
        g_driveLauncher=NULL;

        const int fy=(std::min)(view.height-320,dashY+dashH+12);
        g_fleetWindow=gui->createWidget<MyGUI::Window>("Kenshi_WindowCX",(std::max)(16,(view.width-400)/2),(std::max)(16,fy),400,300,MyGUI::Align::Default,"Window","FloatingBaseFleetWindow");
        g_fleetWindow->setCaption(MyGUI::UString(L"选择飞艇"));MyGUI::Widget* fleet=g_fleetWindow->getClientWidget();
        MyGUI::Widget* base=fleet->createWidgetReal<MyGUI::Widget>("WhiteSkin",0,0,1,1,MyGUI::Align::Default);
        base->setColour(background);base->setNeedMouseFocus(false);
        for(int i=0;i<3;++i) g_vehicleRows[i]=fleet->createWidgetReal<MyGUI::Button>("PanelEmpty",0.04f,0.07f+i*0.18f,0.92f,0.14f,MyGUI::Align::Default);
        for(int i=0;i<3;++i) { StyleDashboardButton(g_vehicleRows[i]);g_vehicleRows[i]->eventMouseButtonClick+=MyGUI::newDelegate(PickVehicleRow); }
        g_vehiclePrevious=fleet->createWidgetReal<MyGUI::Button>("PanelEmpty",0.04f,0.64f,0.44f,0.14f,MyGUI::Align::Default);
        g_vehicleNext=fleet->createWidgetReal<MyGUI::Button>("PanelEmpty",0.52f,0.64f,0.44f,0.14f,MyGUI::Align::Default);
        g_vehiclePick=fleet->createWidgetReal<MyGUI::Button>("PanelEmpty",0.04f,0.82f,0.58f,0.14f,MyGUI::Align::Default);
        MyGUI::Button* closeFleet=fleet->createWidgetReal<MyGUI::Button>("PanelEmpty",0.66f,0.82f,0.30f,0.14f,MyGUI::Align::Default);
        MyGUI::Button* fleetButtons[4]={g_vehiclePrevious,g_vehicleNext,g_vehiclePick,closeFleet};
        ClickHandler fleetHandlers[4]={VehiclePrevious,VehicleNext,PickNativeVehicle,ToggleFleetWindow};
        const wchar_t* fleetCaptions[4]={L"上一页",L"下一页",L"接管选中载具",L"关闭"};
        for(int i=0;i<4;++i) { StyleDashboardButton(fleetButtons[i]);SetText(fleetButtons[i],fleetCaptions[i]);fleetButtons[i]->eventMouseButtonClick+=MyGUI::newDelegate(fleetHandlers[i]); }
        g_fleetWindow->eventWindowButtonPressed+=MyGUI::newDelegate(DashboardWindowButton);g_fleetWindow->setVisible(false);

        // Layer 2b: Dedicated Ship Status & Abnormal Diagnostics Window
        const int diagW=(std::min)(540,view.width-24),diagH=(std::min)(430,view.height-40);
        const int diagX=(std::max)(12,(view.width-diagW)/2);
        const int diagY=(std::min)(view.height-diagH-12,dashY+dashH+12);
        g_diagStatusWindow=gui->createWidget<MyGUI::Window>("Kenshi_WindowCX",diagX,diagY,diagW,diagH,
            MyGUI::Align::Default,"Window","FloatingBaseDiagStatusWindow");
        g_diagStatusWindow->setCaption(MyGUI::UString(L"船体状态与异常诊断 · 0.0.46.239"));
        g_diagStatusWindow->setMinSize(diagW,diagH);
        g_diagStatusWindow->setMaxSize(diagW,diagH);
        MyGUI::Widget* diagClient=g_diagStatusWindow->getClientWidget();
        MyGUI::Widget* diagBg=diagClient->createWidgetReal<MyGUI::Widget>("WhiteSkin",0,0,1,1,MyGUI::Align::Stretch);
        diagBg->setColour(background);diagBg->setNeedMouseFocus(false);
        g_diagStatusText=diagClient->createWidgetReal<MyGUI::EditBox>("Kenshi_WordWrapEmpty",0.03f,0.03f,0.94f,0.80f,MyGUI::Align::Default);
        g_diagStatusText->setEditReadOnly(true);
        g_diagStatusText->setEditMultiLine(true);
        g_diagStatusText->setEditWordWrap(true);
        g_diagStatusText->setFontHeight(14);
        g_diagStatusText->setTextColour(white);
        g_diagStatusText->setTextAlign(MyGUI::Align::Left|MyGUI::Align::Top);
        g_diagDismissBtn=diagClient->createWidgetReal<MyGUI::Button>("PanelEmpty",0.03f,0.86f,0.30f,0.11f,MyGUI::Align::Default);
        StyleDashboardButton(g_diagDismissBtn);
        SetText(g_diagDismissBtn,L"忽略提醒");
        SetHudButtonFont(g_diagDismissBtn,14);
        g_diagDismissBtn->eventMouseButtonClick+=MyGUI::newDelegate(DismissDeckDiagAlert);
        g_diagAdvToggleBtn=diagClient->createWidgetReal<MyGUI::Button>("PanelEmpty",0.35f,0.86f,0.34f,0.11f,MyGUI::Align::Default);
        StyleDashboardButton(g_diagAdvToggleBtn);
        SetText(g_diagAdvToggleBtn,L"高级调试:关");
        SetHudButtonFont(g_diagAdvToggleBtn,14);
        g_diagAdvToggleBtn->eventMouseButtonClick+=MyGUI::newDelegate(ToggleDiagnosticsWindow);
        MyGUI::Button* diagCloseBtn=diagClient->createWidgetReal<MyGUI::Button>("PanelEmpty",0.71f,0.86f,0.26f,0.11f,MyGUI::Align::Default);
        StyleDashboardButton(diagCloseBtn);
        SetText(diagCloseBtn,L"关闭");
        SetHudButtonFont(diagCloseBtn,14);
        diagCloseBtn->eventMouseButtonClick+=MyGUI::newDelegate(ToggleDiagStatusWindow);
        g_diagStatusWindow->eventWindowButtonPressed+=MyGUI::newDelegate(DiagStatusWindowButton);
        g_diagStatusWindow->setVisible(false);
        // Layer 1a: Explicit Speed Tier Dropdown (created last so it paints above all drawers)
        g_hudSpeedMenu=gui->createWidget<MyGUI::Widget>("WhiteSkin",barX+hud.controls+59,barY+barH+2,118,104,MyGUI::Align::Default,"Window","FloatingBaseSpeedMenu");
        g_hudSpeedMenu->setColour(background);
        HudPanel(g_hudSpeedMenu,0,0,118,2,MyGUI::Colour(0.18f,0.62f,0.78f));
        ClickHandler speedHandlers[3]={SelectHudSpeedTier0,SelectHudSpeedTier1,SelectHudSpeedTier2};
        const wchar_t* speedDefaults[3]={L"慢速 4.5 mph",L"巡航 8.9 mph",L"全速 16.8 mph"};
        for(int i=0;i<3;++i)
        {
            g_hudSpeedMenuBtns[i]=HudButton(g_hudSpeedMenu,5,5+i*32,108,28,speedDefaults[i],speedHandlers[i]);
            SetHudButtonFont(g_hudSpeedMenuBtns[i],15);
        }
        g_hudSpeedMenu->setVisible(false);
        g_hudSpeedMenuVisible=false;
        // Layer 1b: Explicit Altitude Tier Dropdown + ±5m Fine Nudge (created last so it paints above all drawers)
        g_hudAltMenu=gui->createWidget<MyGUI::Widget>("WhiteSkin",barX+hud.controls+154,barY+barH+2,116,104,MyGUI::Align::Default,"Window","FloatingBaseAltMenu");
        g_hudAltMenu->setColour(background);
        HudPanel(g_hudAltMenu,0,0,116,2,MyGUI::Colour(0.18f,0.62f,0.78f));
        ClickHandler menuHandlers[3]={SelectHudAltTier0,SelectHudAltTier1,SelectHudAltTier2};
        const wchar_t* menuDefaults[3]={L"低空 30m",L"中空 55m",L"高空 90m"};
        for(int i=0;i<3;++i)
        {
            g_hudAltMenuBtns[i]=HudButton(g_hudAltMenu,5,5+i*32,106,28,menuDefaults[i],menuHandlers[i]);
            SetHudButtonFont(g_hudAltMenuBtns[i],15);
        }
        g_hudAltDownBtn=HudButton(g_hudBar,hud.down,6,hud.NudgeWidth,30,L"-5m",AltitudeDown);
        SetHudButtonFont(g_hudAltDownBtn,14);
        g_hudAltUpBtn=HudButton(g_hudBar,hud.up,6,hud.NudgeWidth,30,L"+5m",AltitudeUp);
        SetHudButtonFont(g_hudAltUpBtn,14);
        g_hudAltMenu->setVisible(false);
        g_hudAltMenuVisible=false;
        CreateHelmUI(gui,view);
        PaintDashboardButtons();Record("DRIVE_DASHBOARD_READY flat2Layer=1 bridgePill=1 unifiedDrawer=1 dpad4Way=1");
    }
