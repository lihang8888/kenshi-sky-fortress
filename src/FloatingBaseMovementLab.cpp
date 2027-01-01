// SPDX-License-Identifier: GPL-3.0-or-later
#define WIN32_LEAN_AND_MEAN
#include <Windows.h>
#include <Debug.h>
#include <core/Functions.h>
#include <kenshi/Globals.h>
#include <kenshi/GameWorld.h>
#include <kenshi/PlayerInterface.h>
#include <kenshi/CameraClass.h>
#include <kenshi/InputHandler.h>
#include <ois/OISMouse.h>
#include <ogre/OgreRay.h>
#include <ogre/OgreMatrix4.h>
#include <ogre/OgreVector4.h>
#include <kenshi/Building/Building.h>
#include <kenshi/gui/InventoryGUI.h>
#include <kenshi/Building/UseableStuff.h>
#include <kenshi/Building/LightBuilding.h>
#include <kenshi/Building/TurretBuilding.h>
class GunClassPersonal;
#include <kenshi/GunClass.h>
#include <kenshi/Building/RainCollectorBuilding.h>
#include <kenshi/Item.h>
#include <kenshi/Inventory.h>
#include <kenshi/Building/ProductionBuilding.h>
#include <kenshi/Character.h>
#include <kenshi/CharStats.h>
#include <kenshi/Town.h>
#include <intrin.h>
#include "VehicleStation.h"
#include <kenshi/Faction.h>
#include <kenshi/Platoon.h>
#include <kenshi/CharMovement.h>
#include <kenshi/Animation/AnimationClass.h>
#include <kenshi/HavokCharacter.h>
#include <kenshi/PhysicsActual.h>
#include <kenshi/NavMesh.h>
#include <kenshi/NavMeshGenerator.h>
#include <kenshi/ZoneManager.h>
#include <kenshi/SaveManager.h>
#include <kenshi/SaveFileSystem.h>
#include <kenshi/InstanceID.h>
#include <kenshi/GameSaveState.h>
#include <deque>
#include <kenshi/AI/AITaskSystem.h>
#include <kenshi/Tasker.h>
#include <kenshi/AI/AI.h>
#include <kenshi/CharBody.h>
#include <kenshi/util/UtilityT.h>
#include <kenshi/gui/LevelEditor.h>
#include <kenshi/gui/TitleScreen.h>
#include <kenshi/gui/DatapanelGUI.h>
#include <kenshi/gui/DataPanelLine.h>
#include <ogre/OgreSceneNode.h>
#include <ogre/OgreSceneManager.h>
#include <ogre/OgreLight.h>
#include <ogre/OgreEntity.h>
#include <ogre/OgreSubEntity.h>
#include <ogre/OgreMaterialManager.h>
#include <ogre/OgreTechnique.h>
#include <ogre/OgrePass.h>
#include <mygui/MyGUI_Gui.h>
#include <mygui/MyGUI_Window.h>
#include <mygui/MyGUI_Button.h>
#include <mygui/MyGUI_TextBox.h>
#include <mygui/MyGUI_EditBox.h>
#include <mygui/MyGUI_RenderManager.h>
#include <mygui/MyGUI_Delegate.h>
#include <mygui/MyGUI_InputManager.h>
#include <mygui/MyGUI_Colour.h>
#include "MovementControls.h"
#include "StationarySync.h"
#include "BuildingPlacement.h"
#include "PassengerTransfer.h"
#include "AutoSync.h"
#include "TransientSeeds.h"
#include "DeckGeometryDiagnostics.h"
#include "DeckSave.h"
#include "DeckRecoveryCopy.h"
#include "DeckZoneSave.h"
#include "DeckCrewRecovery.h"
#include "DeckImport.h"
#include "PassengerFollow.h"
#include "DeckMoveIntent.h"
#include "TrialFlight.h"
#include "DeckDrive.h"
#include "DeckCruise.h"
#include "DeckRigid.h"
#include "DeckCrewFrame.h"
#include "DeckMemberRecovery.h"
#include "DeckRouteFrame.h"
#include "DeckFacilityIndex.h"
#include "NativeFlightPick.h"
#include "DeckSceneProbe.h"
#include "DeckQueryWorld.h"
#include "DeckBodyFrame.h"
#include "DeckSupportLayer.h"
#include "DeckParkedReturn.h"
#include "DeckSurface.h"
#include "DeckCargo.h"
#include "DeckInteractionFrame.h"
#include "DeckApproach.h"
#include "DeckUsageValidation.h"
#include "SceneCoordinates.h"
#include "DeckMountFrame.h"
#include "DeckReadBatch.h"
#include "DeckYaw.h"
#include "VehicleGround.h"
#include "VehicleHudPolicy.h"
#include "DeckDiagnosticsPolicy.h"
#include "VehicleCatalog.h"
#include "VehicleLevel.h"
#include "DeckPlacementSnap.h"
#include "DeckGroundCoherence.h"
#include "DeckInteriorOwnership.h"
#include "VehicleSelection.h"
#include "VehicleInteraction.h"
#include "VehicleViewport.h"
#include "VehicleAnchors.h"
#include "VehicleStreaming.h"
#include "VehicleAltitude.h"
#include "VehicleDiscovery.h"
#include "VehicleVisualUpdates.h"
#include "VehicleDeckTerrain.h"
#include "VehicleAvoidance.h"
#include "VehicleTerrainFollow.h"
#include "VehicleHotkeys.h"
#include "VehicleStairTower.h"
#include "VehicleFreeCamera.h"
#include "VehicleFollowCamera.h"
#include "NativeVehicleCollision.h"
#include "DeckFixtureHull.h"
#include "NativeTerrainQuery.h"
#include "NativeBoardingNavigation.h"
#include <mygui/MyGUI_PointerManager.h>
#include <mygui/MyGUI_LayerManager.h>
#include "DeckCoverage.h"
#include "IndependentDeck.h"
#include "NavigationScratch.h"
#include "IndependentGeneration.h"
#include "NativeDeckProbe.h"
#include "NativeDeckCharacter.h"
#include "NativePlatformMotion.h"
#include "DeckCombat.h"
#include "DeckGroup.h"
#include "ContentGeometry.h"
#include "TurbineDynamics.h"
#include "VehicleBattery.h"
#include "NavigationRebuild.h"
#include "DeckAirShadow.h"
#include <boost/shared_ptr.hpp>
#include <boost/weak_ptr.hpp>
#include <cstdio>
#include <cwchar>
#include <exception>
#include <sstream>
#include <iomanip>
#include <vector>
#include <map>
#include <set>


namespace
{
    using MovementControls::Vector;
    MyGUI::Window* g_window = NULL;
    MyGUI::TextBox* g_selection = NULL;
    MyGUI::TextBox* g_controlled = NULL;
    MyGUI::TextBox* g_position = NULL;
    MyGUI::TextBox* g_status = NULL;
    MyGUI::EditBox* g_stepField = NULL;
    MyGUI::Button* g_undoButton = NULL;
    MyGUI::Button* g_releaseButton = NULL;
    MyGUI::Button* g_lockButton = NULL;
    MyGUI::Button* g_syncButton = NULL;
    MyGUI::Button* g_autoButton = NULL;
    MyGUI::Button* g_followButton = NULL;
    MyGUI::TextBox* g_syncStatus = NULL;
    MyGUI::TextBox* g_passengerStatus = NULL;
    MyGUI::Window* g_auditWindow = NULL;
    MyGUI::TextBox* g_auditText = NULL;
    bool g_auditVisible = false;
    float g_auditTime = 1;
    MyGUI::Window* g_scanWindow=NULL;
    MyGUI::TextBox* g_scanStatus=NULL;
    MyGUI::TextBox* g_scanCells[25]={NULL};
    MyGUI::Button* g_trialButton=NULL;
    MyGUI::Button* g_stopTrialButton=NULL;
    MyGUI::Button* g_loadProtectionButton=NULL;
    bool g_scanVisible=false;
    TrialFlight::Session g_trial;
    DeckCruise::Controller g_freeFlight;
    DeckYaw::Controller g_yaw;
    bool FlightMotionActive() { return g_freeFlight.active() || g_yaw.active(); }
    MyGUI::Button* g_yawLeftButton=NULL;
    MyGUI::Button* g_yawRightButton=NULL;
    DeckCruise::Clock g_cruiseClock;
    LARGE_INTEGER g_cruiseStamp={0};
    bool g_timeReady=false,g_cruiseLimited=false,g_cameraFollow=false;
    VehicleFollowCamera::MotionSwitch g_flightCamera;
    bool g_cameraAutoRear=false;
    DWORD g_cameraTurnStamp=0,g_cameraUpdateStamp=0;
    const volatile float* g_selectedGameSpeed=NULL;
    double g_gameMultiplier=1;
    bool g_streamReady=false,g_streamWaiting=false;
    DWORD g_streamStamp=0,g_streamReportStamp=0;
    std::map<std::string,hand> g_streamShips;
    std::map<std::string,std::vector<VehicleStreaming::Cell> > g_streamShipHomes;
    std::vector<VehicleStreaming::Cell> g_streamHomes,g_streamRequests;
    bool RetainVehicleHome(Building* b);
    void RefreshVehicleStreaming(bool force=false);
    bool RepairVehicleGrid(Building* b);
    void ResetVehicleStreaming();
    MyGUI::Button* g_cameraFollowButton=NULL;
    MyGUI::TextBox* g_waypointMarker=NULL;
    MyGUI::Widget* g_waypointBadge=NULL;
    MyGUI::Widget* g_waypointBadgeBg=NULL;
    Vector g_waypointGroundPos;
    bool g_waypointHasSurface=false;
    DWORD g_waypointSetStamp=0;
    bool g_waypointCaptionDirty=false;
    Vector g_waypointPreviewGoal;
    bool g_waypointPreviewActive=false;
    bool DeckReference(Building* b,Vector& world);
    bool GroundSurface(const Vector& point,double& ground,bool& water);
    bool RaycastVisualTerrain(const Ogre::Ray& ray,Vector& outPoint);
    bool ResolveWaypointGroundY(double x,double z,double& outY);
    Ogre::Quaternion g_groundRotation;
    bool g_groundReady=false,g_groundVisible=false,g_centerGroundKnown=false,g_centerWater=false;
    float g_centerGroundClock=1,g_groundPaintTime=1;
    double g_centerGroundHeight=0;
    Vector g_centerGroundPoint;
    std::string g_centerGroundUID,g_groundUID;
    VehicleGround::Survey g_groundSurvey;
    std::wstring g_groundMessage;
    MyGUI::Window* g_groundWindow=NULL;
    MyGUI::TextBox* g_groundText=NULL;
    MyGUI::TextBox* g_groundDetail=NULL;
    MyGUI::TextBox* g_groundCells[81]={NULL};
    void RefreshGroundSurvey(MyGUI::WidgetPtr);
    void ToggleGroundWindow(MyGUI::WidgetPtr);
    void ResetGroundSurvey();
    void UpdateGroundSurvey(float elapsed);
    void ToggleVehicleCameraFollow(MyGUI::WidgetPtr);
    static bool g_zoneHandleFallbackReady=false;
    MyGUI::Widget* g_driveWindow=NULL;
    MyGUI::Widget* g_hudBar=NULL;
    MyGUI::Widget* g_hudAccent=NULL;
    MyGUI::Button* g_hudModeBtn=NULL;
    MyGUI::TextBox* g_hudTelemetry=NULL;
    MyGUI::TextBox* g_hudHeadingText=NULL;
    MyGUI::TextBox* g_hudClimbText=NULL;
    MyGUI::TextBox* g_hudAltText=NULL;
    MyGUI::Button* g_hudSpeedBtn=NULL;
    MyGUI::Widget* g_hudSpeedMenu=NULL;
    MyGUI::Button* g_hudSpeedMenuBtns[3]={NULL,NULL,NULL};
    bool g_hudSpeedMenuVisible=false;
    MyGUI::Button* g_hudAltBtn=NULL;
    MyGUI::Widget* g_hudAltMenu=NULL;
    MyGUI::Button* g_hudAltMenuBtns[3]={NULL,NULL,NULL};
    MyGUI::Button* g_hudAltDownBtn=NULL,* g_hudAltUpBtn=NULL;
    bool g_hudAltMenuVisible=false;
    MyGUI::Button* g_hudBrakeBtn=NULL;
    MyGUI::Button* g_hudCamBtn=NULL;
    MyGUI::Button* g_hudExpandBtn=NULL;
    MyGUI::Button* g_advRebakeBtn=NULL,* g_advFleetBtn=NULL;
    MyGUI::Button* g_advTerrainFollowBtn=NULL;
    MyGUI::Button* g_advCamResetBtn=NULL,* g_advCamLockBtn=NULL,* g_advDiagBtn=NULL;
    MyGUI::Button* g_advDismantleBtn=NULL;
    MyGUI::Button* g_helmTurnLeftBtn=NULL,* g_helmForwardBtn=NULL,* g_helmStopBtn=NULL;
    MyGUI::Button* g_helmReverseBtn=NULL,* g_helmTurnRightBtn=NULL,* g_helmEscapeBtn=NULL,* g_crewRescueBtn=NULL;
    MyGUI::TextBox* g_advDiagText=NULL;
    bool g_shipCommandMode=false;
    DeckDiagnostics::State g_deckDiag;
    MyGUI::Window* g_diagStatusWindow=NULL;
    MyGUI::EditBox* g_diagStatusText=NULL;
    MyGUI::Button* g_diagDismissBtn=NULL,* g_diagAdvToggleBtn=NULL;
    bool g_diagStatusVisible=false;
    std::wstring g_diagBackupFolder;
    std::wstring g_diagLastRenderedText;
    MyGUI::TextBox* g_driveTarget=NULL;
    MyGUI::TextBox* g_driveStatus=NULL;
    MyGUI::TextBox* g_driveHelp=NULL;
    MyGUI::TextBox* g_driveModeText=NULL;
    struct DashboardFace { MyGUI::Widget* background;MyGUI::TextBox* label;bool isMarker;DashboardFace():background(NULL),label(NULL),isMarker(false) {} };
    std::map<MyGUI::TextBox*,DashboardFace> g_dashboardFaces;
    void StyleDashboardButton(MyGUI::Button*,bool isMarker=false);
    void PaintMarkerButton(MyGUI::Button*,bool active,bool preparing);
    void PaintDashboardButtons();
    void UpdateDashboardDock();
    MyGUI::Window* g_fleetWindow=NULL;
    bool g_fleetVisible=false;
    MyGUI::Button* g_takeoffButton=NULL;
    DWORD g_altPrepareWait=0,g_altPrepareStamp=0;bool g_altHeightWaiting=false;
    MyGUI::EditBox* g_altitudeField=NULL;
    enum AltPhase { ALT_IDLE,ALT_BRAKING,ALT_SAMPLING,ALT_MOVING,ALT_LANDING_TERRAIN,ALT_LANDING_PLAN };
    AltPhase g_altPhase=ALT_IDLE;
    bool g_altHeightRequest=false,g_altLanding=false,g_altAirborne=false;
    double g_altRequested=0,g_altTarget=0;
    Vector g_altPlanRoot;
    Ogre::Quaternion g_altPlanRotation;
    std::string g_altUID;
    std::wstring g_altNotice;
    VehicleAltitude::Survey g_altSurvey;
    void CancelAltitudeFlow(bool clear=false);
    bool MatchesCode(intptr_t address,size_t length,unsigned int expected);
    const NativeTerrainQuery::Capture* LandingDescentPermit(Building* b,const Vector& delta,double yaw);
    const NativeTerrainQuery::Capture* FlightTerrainPermit(Building* b,const Vector& delta,double yaw);
    const NativeTerrainQuery::Capture* FlightTerrainForecastPermit(Building* b,const Vector& motion);
    bool FlightDeckMinimumRoot(Building* b,double& minimum);
    bool FlightDeckReference(Building* b,Vector& reference);
    bool SkyReferenceGround(Building* b,const Vector& centerRef,double& outGround,bool& outWet);
    bool SurroundingPeakTerrain(Building* b,double& outPeakTerrain);
    bool FlightGroundHeight(const Vector& point,double& height);
    void UpdateFlightTerrain();
    void ClearFlightTerrain();
    Vector LandingForecastMotion(Building* b,const Vector& motion);
    void UpdateAltitude();
    void ToggleTakeoff(MyGUI::WidgetPtr);
    void ApplyAltitude(MyGUI::WidgetPtr);
    void AltitudeDown(MyGUI::WidgetPtr);void AltitudeUp(MyGUI::WidgetPtr);
    void AltitudeAccept(MyGUI::EditBox*);
    void ToggleFleetWindow(MyGUI::WidgetPtr);
    void RefreshDashboard();
    std::wstring g_driveNotice;
    MyGUI::EditBox* g_driveSpeedField=NULL;
    MyGUI::EditBox* g_driveX=NULL;
    MyGUI::EditBox* g_driveZ=NULL;
    MyGUI::Button* g_driveAttach=NULL;
    MyGUI::Button* g_driveGo=NULL;
    MyGUI::Button* g_drivePointButton=NULL;
    MyGUI::Button* g_driveDirections[6]={NULL};
    bool g_driveVisible=false;
    VehicleInteraction::Session g_vehicleControl;
    bool g_interactionReady=false,g_cameraReady=false,g_freeCameraHooksReady=false,g_cameraAnchor=false,g_vehicleRightConsumed=false;
    VehicleFreeCamera::State g_freeCamera;
    Vector g_cameraFollowOffset;
    int g_cameraRequest=0;
    MyGUI::Button* g_vehicleMarker=NULL;
    MyGUI::Button* g_fleetMarkers[32]={NULL};
    std::string g_fleetMarkerUID[32];
    MyGUI::Button* g_centerButton=NULL;
    MyGUI::Button* g_rearButton=NULL;
    void EnterVehicleControls(MyGUI::WidgetPtr);
    void ExitVehicleControls(MyGUI::WidgetPtr);
    void ToggleVehicleControls(MyGUI::WidgetPtr);
    void FocusVehicleControls(MyGUI::WidgetPtr);
    void ReturnVehicleCenter(MyGUI::WidgetPtr);
    void ReturnVehicleRear(MyGUI::WidgetPtr);
    float g_markerTextTime=1;
    void UpdateVehicleMarker(float elapsed);
    void HideVehicleMarkers();
    bool WorldLive();
    extern std::string g_stationUID;
    bool g_usagePoseReady=false;
    bool g_taskBedPoseReady=false;
    volatile LONG g_usageNodeCacheEpoch=0;
    volatile LONG g_usageNodesVehicleExempted=0;
    volatile LONG g_usageNodesBuildingsRescued=0;
    volatile LONG g_usageNodesForcePreserved=0;
    bool StationLocked();
    bool StationCancelRequested();
    void ToggleStation(MyGUI::WidgetPtr);
    void CaptureStation(DeckSave::Snapshot& snapshot);
    void RestoreStation(Building* b,const DeckSave::Snapshot& snapshot);
    void ResetStation();
    bool CurrentMooring(Building* b);
    bool MooringRestorePending(Building* b);
    extern bool g_altMooredAdjust;
    void ClearLandingAnchors();
    bool GroundLocked();
    bool GangwayBusy();
    bool GangwayOpen();
    bool GangwayRetracting();
    bool GangwayGlobalWalkable();
    Building* GangwayShip();
    unsigned long long GangwayGlobalNavFingerprint();
    bool TriggerGlobalDeckNavRebake(Building* b,unsigned long long newFp);
    bool AllowShipInPublicNavMesh();
    void RefreshPublicNavIsolation(Building* b);
    void ClearPublicNavIsolation();
    void ArmShipAirShadowFromBuilding(Building* b);
    float VehicleDeckMinY(Building* b);
    float VehicleDeckMaxY(Building* b);
    bool GangwayCrewBlockingRetract();
    void ToggleGangway(MyGUI::WidgetPtr);
    void CancelGangway(bool settle);
    void ToggleGangwayFromWinch(Building* winch);
    void UpdateGangway(float elapsed);
    MyGUI::Button* g_gangwayButton=NULL;
    std::string g_savedMooringUID;
    double g_preferredMoorAGL=VehicleAltitude::MOOR_DEFAULT_DECK_AGL;
    void ClearVehicleVisuals();
    void UpdateVehicleVisuals(float elapsed);
    bool ShipCommandActive();
    void ToggleShipCommandMode(MyGUI::WidgetPtr);
    void CycleDriveSpeed(MyGUI::WidgetPtr);
    void ToggleHudSpeedMenu(MyGUI::WidgetPtr);
    void SelectHudSpeedTier0(MyGUI::WidgetPtr);
    void SelectHudSpeedTier1(MyGUI::WidgetPtr);
    void SelectHudSpeedTier2(MyGUI::WidgetPtr);
    void CycleDriveAltitude(MyGUI::WidgetPtr);
    void ToggleHudAltMenu(MyGUI::WidgetPtr);
    void SelectHudAltTier0(MyGUI::WidgetPtr);
    void SelectHudAltTier1(MyGUI::WidgetPtr);
    void SelectHudAltTier2(MyGUI::WidgetPtr);
    void ApplyMoorPresetLow(MyGUI::WidgetPtr);
    void ApplyMoorPresetMid(MyGUI::WidgetPtr);
    void ApplyMoorPresetHigh(MyGUI::WidgetPtr);
    void ApplyAltitudePresetLow(MyGUI::WidgetPtr);
    void ApplyAltitudePresetMid(MyGUI::WidgetPtr);
    void ApplyAltitudePresetHigh(MyGUI::WidgetPtr);
    void ToggleTerrainFollow(MyGUI::WidgetPtr);
    void ToggleHelmSeatButton(MyGUI::WidgetPtr);
    void ForceDeckNavRebake(MyGUI::WidgetPtr);
    void ResetVehicleCamera(MyGUI::WidgetPtr);
    void ToggleFreeCameraHeightLock(MyGUI::WidgetPtr);
    void ToggleDiagnosticsWindow(MyGUI::WidgetPtr);
    void ToggleDiagStatusWindow(MyGUI::WidgetPtr);
    void DiagStatusWindowButton(MyGUI::Window*,const std::string&);
    void DismissDeckDiagAlert(MyGUI::WidgetPtr);
    void RefreshDiagStatusWindow();
    bool HelmPilotingActive();
    bool HelmRecovering();
    void RememberDrive(Building* b);
    void ApplyDrive(const std::string& uid,const DeckSave::DriveSettings& d);
    std::string g_driveMemoryUID;
    DeckSave::DriveSettings g_driveMemory;
    bool InBuildPreviewMode();
    void ClearBuildPreviewState();
    void UpdateDeckGunModels();
    void ReportDeckGunPose(Building* host,Building* gun,const char* phase);
    void ResetDeckBuildHeightOffset();
    bool ComputeVehicleDeckTopY(Building* b,const Ogre::Vector3& probeXZ,float& topY);
    double DeckBuildOuterMargin(Building* b);
    bool PointInsideVehicleDeckXZ(Building* b,const Ogre::Vector3& pt,double insetMargin);
    bool PointInsideVehicleBuildXZ(Building* b,const Ogre::Vector3& pt,double extraMargin=0.0);
    bool FindSupportingVehicleDeck(const Ogre::Vector3& pos,Building*& outHost,float& deckTopY,double insetMargin,bool allowMouseDeckRay);
    void ClearDeckChildBuildings();
    void RepairDeckChildUsageNodesY(Building* host,const std::vector<Building*>& children);
    void RegisterDeckChildBuilding(Building* host,Building* child);
    bool EnsureDeckChildPowerRegistration(Building* host,Building* child);
    size_t SyncDeckChildrenPowerGrid(Building* host);
    void CollectDeckChildBuildings(Building* host,intptr_t base,std::vector<Building*>& out);
    void CollectCompletedDeckNavBuildings(Building* host,intptr_t base,std::vector<Building*>& out);
    bool IsDeferredFlightBuilding(Building* cb);
    unsigned long long ComputeDeckNavChildFingerprint(Building* host,const std::vector<Building*>& completed);
    bool IsDuplicateVehicleClone(Building* host,Building* other);
    bool FollowEligible(Character* c);
    bool DeckCharacterSupported(Character* c,Building* b);
    bool IsDeckHostOrClone(Building* host,const hand& hitObject);
    bool IsDeckHostOrChild(Building* host,const hand& hitObject);
    bool DeckMemberNavMeshSupported(const NativeDeckProbe::World& deck,const Ogre::Vector3& p,Vector& hit,unsigned int& key);
    void ClearHelmSession();
    bool RemoteFor(const std::string& vehicleUID);
    void PauseHelmForSave();
    void RestoreHelmAfterLoad(Building* b);
    void UpdateHelm(float elapsed);
    void NotifyFreeCameraShipFocus(Building* b);
    void CreateHelmUI(MyGUI::Gui* gui, const MyGUI::IntSize& view);
    void LeaveHelmButton(MyGUI::WidgetPtr);
    void SafeDismantleDashboardBtn(MyGUI::WidgetPtr);
    extern bool g_allowSafeVehicleDismantle;
    void PickVehicleMarker(MyGUI::WidgetPtr);
    bool g_diagnostics=false;
    VehicleHotkeys::Binding g_hotkeyToggle=VehicleHotkeys::DefaultToggleDrive();
    VehicleHotkeys::Binding g_hotkeyFocus=VehicleHotkeys::DefaultFocusShip();
    VehicleSelection::Session g_vehicleSelection;
    std::map<std::string,hand> g_vehicles;
    MyGUI::Button* g_vehicleRows[3]={NULL};
    std::string g_vehicleRowUID[3];
    MyGUI::Button* g_vehiclePrevious=NULL;
    MyGUI::Button* g_vehicleNext=NULL;
    MyGUI::Button* g_vehiclePick=NULL;
    MyGUI::Button* g_driveLauncher=NULL;
    size_t g_vehiclePage=0;
    float g_vehicleDiscoverTime=1,g_vehiclePrepareWait=0;
    std::string TemplateID(RootObject* object);
    std::string VehicleUID(Building* b);
    std::string PersistentUID(Building* b);
    Faction* SafeBuildingFaction(Building* b);
    bool OwnVehicle(Building* b);
    Town* PlayerShipTown(Building* b);
    void TrackShipTown(Building* b,Town* t,bool force);
    void SyncShipTownPositionFast(Building* b);
    void Record(const std::string& message);
    void LoadPluginSettings(const wchar_t* path)
    {
        if(!path || !*path) return;
        g_diagnostics=GetPrivateProfileIntW(L"Interface",L"Diagnostics",0,path)!=0;
        wchar_t buf[128]={0};
        if(GetPrivateProfileStringW(L"Hotkeys",L"ToggleDrive",L"",buf,128,path)>0)
        {
            VehicleHotkeys::Binding parsed;
            if(VehicleHotkeys::Parse(buf,parsed)) g_hotkeyToggle=parsed;
        }
        buf[0]=0;
        if(GetPrivateProfileStringW(L"Hotkeys",L"FocusShip",L"",buf,128,path)>0)
        {
            VehicleHotkeys::Binding parsed;
            if(VehicleHotkeys::Parse(buf,parsed)) g_hotkeyFocus=parsed;
        }
        std::ostringstream ev;
        std::string t(g_hotkeyToggle.label.begin(),g_hotkeyToggle.label.end());
        std::string f(g_hotkeyFocus.label.begin(),g_hotkeyFocus.label.end());
        ev<<"VEHICLE_HOTKEYS toggle="<<t<<" focus="<<f<<" diagnostics="<<(g_diagnostics?1:0);
        Record(ev.str());
    }
    std::wstring VehicleSelectionCaption();
    void RefreshVehicleList();
    void CaptureDeckLooseItems(Building* b, bool force=false);
    void ClearLooseItemWatch();
    void PublishDeckCargo(Building* ship);
    void WriteDeckCargo(Building* ship,const DeckSave::Snapshot& snapshot);
    void ReadDeckCargo(const std::string& metadata);
    void RefreshDriver();
    void VehicleParkOrRetry(MyGUI::WidgetPtr);
    void RequestVehicle(Building* b);
    DWORD g_collisionForecastStamp=0;
    unsigned __int64 g_collisionForecastFrame=0;
    std::wstring g_collisionNotice;
    bool g_avoidanceClimb=false;double g_avoidanceTarget=0;
    bool g_terrainFollowEnabled=true,g_terrainFollowTargetSet=false,g_terrainFollowOwnsAltitude=false,g_terrainFollowThrottled=false;
    double g_terrainFollowTargetAGL=VehicleTerrainFollow::DEFAULT_CRUISE_AGL;
    VehicleTerrainFollow::Action g_terrainFollowAction=VehicleTerrainFollow::HOLD;
    float g_terrainFollowClock=1.0f;
    float g_terrainFollowDescentCooldown=0.0f;
    float g_canyonClimbHoldTimer=0.0f;
    DWORD g_canyonEscapeReverseUntil=0;
    DWORD g_routeLiftBurstStamp=0;
    int g_routeLiftBurstCount=0;
    int g_manualHelmGear=0;
    int g_manualSteerDir=0;
    bool g_manualHoldActive=false;
    int g_manualHoldKind=0;
    DWORD g_manualHoldStartMs=0;
    bool g_pendingTakeoffAfterPrep=false;
    void ReleaseManualHold(bool fromWidgetRelease);
    double g_terrainFollowAdvisedSpeed=0.0;
    float g_terrainFollowClimbLoad=0.0f;
    DWORD g_terrainFollowLogStamp=0;
    double VehicleSimulationMultiplier();
    float VehicleSimDt(float elapsed);
    void ResetTerrainFollowRuntime(bool resetTarget=false);
    void UpdateTerrainFollow(float elapsed);
    bool IsGameForeground()
    {
        DWORD process=0;const HWND window=GetForegroundWindow();
        return window && GetWindowThreadProcessId(window,&process) && process==GetCurrentProcessId();
    }
    bool IsOisKeyboardReady()
    {
        if(!key || !key->keyboard) return false;
        HMODULE found=NULL,ois=GetModuleHandleW(L"OIS64.dll");
        void* method=(*reinterpret_cast<void***>(key->keyboard))[0x38/8];
        return ois && GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
            reinterpret_cast<LPCWSTR>(method),&found) && found==ois;
    }
    Vector g_driveAxes;
    double g_driveSpeed=DeckCruise::DEFAULT_SPEED,g_driveInputClock=0;
    struct DriverPointMailbox
    {
        NativePlatformMotion::Gate gate;
        DeckDrive::PointInput input;
        bool fromMap;
        void clear() { NativeDeckCharacter::Guard lock(gate.mutex);input.clear(); }
        void block() { NativeDeckCharacter::Guard lock(gate.mutex);input.block(); }
        void release() { NativeDeckCharacter::Guard lock(gate.mutex);input.release(); }
        bool offer(const Vector& point) { NativeDeckCharacter::Guard lock(gate.mutex);if(!input.offer(point)) return false;fromMap=false;return true; }
        bool offerMap(const Vector& point)
        {
            NativeDeckCharacter::Guard lock(gate.mutex);
            input.clear();fromMap=true;return input.offer(point);
        }
        bool take(double now,Vector& point,bool& mapRoute)
        { NativeDeckCharacter::Guard lock(gate.mutex);mapRoute=fromMap;return input.take(now,point); }
        void counters(unsigned int& offered,unsigned int& dispatched,unsigned int& coalesced)
        { NativeDeckCharacter::Guard lock(gate.mutex);offered=input.offered;dispatched=input.dispatched;coalesced=input.coalesced; }
    private: DriverPointMailbox(const DriverPointMailbox&);DriverPointMailbox& operator=(const DriverPointMailbox&);
    public: DriverPointMailbox():fromMap(false) {}
    } g_drivePointInput;
    void ResetDriverInput()
    { g_avoidanceClimb=false;g_drivePointInput.clear();g_driveAxes=Vector();g_manualHelmGear=0;g_manualSteerDir=0;g_manualHoldActive=false;g_manualHoldKind=0;g_manualHoldStartMs=0;g_pendingTakeoffAfterPrep=false;g_waypointPreviewActive=false;g_waypointHasSurface=false;CancelAltitudeFlow(true);NativeVehicleCollision::Reset();g_collisionForecastStamp=0;g_collisionForecastFrame=0;g_collisionNotice.clear(); }
    std::string FormatStep(double value);
    std::wstring TargetName(Building* b);
    MyGUI::Button* g_freeButton=NULL;
    MyGUI::Button* g_freeStopButton=NULL;
    float g_freeReport=0;
    unsigned int g_interactionVoyage=0;
    bool g_firstInteractionSample=true;
    std::wstring g_freeNotice;
    float g_freeWait=0;
    bool g_freeStepQueueBusy=false;
    bool g_trialFirstStep=false;
    float g_trialLogTime=0;
    std::vector<MyGUI::Button*> g_moveButtons;
    MovementControls::Session g_session;
    hand g_target;
    bool g_resetNotice = false;
    bool g_frameError = false;
    float g_refreshTime = 1.0f;

    // Handles, not scene nodes or Building pointers, survive between frames.
    struct TargetKey
    {
        unsigned int values[5];
        TargetKey() { for (int i = 0; i < 5; ++i) values[i] = 0; }
        explicit TargetKey(const hand& h)
        { values[0] = h.type; values[1] = h.container; values[2] = h.containerSerial;
          values[3] = h.index; values[4] = h.serial; }
        bool operator<(const TargetKey& other) const
        {
            for (int i = 0; i < 5; ++i)
                if (values[i] != other.values[i]) return values[i] < other.values[i];
            return false;
        }
        bool operator==(const TargetKey& other) const
        { return !(*this < other) && !(other < *this); }
    };
    void GetCachedDeckChildBuildings(Building* host,intptr_t base,std::vector<Building*>& out,bool forceRefresh=false);
    bool IsCachedDeckChild(Building* host,const TargetKey& key);
    void InvalidateDeckChildCache();
    struct SpatialState
    {
        Ogre::Aabb bounds;
        Ogre::Vector3 position;
        bool dirty,displacedNavigation;
        Ogre::Aabb previousNavigationBounds;
        SpatialState() : position(Ogre::Vector3::ZERO), dirty(false),displacedNavigation(false) {}
    };
    std::map<TargetKey, SpatialState> g_spatial;
    std::vector<Vector> g_coverageLocal;
    TargetKey g_coverageTarget;
    size_t g_coverageMissing=0;
    bool g_coverageChecked=false;
    StationarySync::Flow g_sync;
    AutoSync::Scheduler g_auto;
    Ogre::Aabb g_oldBounds, g_newBounds;
    Ogre::Vector3 g_syncRequestedPosition;
    std::vector<NavigationRebuild::Cell> g_syncCells;
    DWORD g_syncStarted=0;
    bool g_hooksReady = false;
    struct Passenger
    {
        hand character;
        Vector source, destination;
        int floor;
        bool moved,fromNativeRoom;
        PassengerTransfer::RaisedWitness<TargetKey> raised;
        Passenger() : floor(-1), moved(false), fromNativeRoom(false) {}
    };
    std::vector<Passenger> g_passengers;
    // Independent of the ordinary roster refresh between review and activation.
    std::vector<Passenger> g_savedRejoins;
    TargetKey g_rejoinHost;
    bool g_reviewCrewHandoff=false;
    bool LiveDeckChild(Building* host,const hand& id);
    // Independent of the filtered transfer list, so a missing/unloaded member
    // remains observable throughout preparation, carry and final handoff.
    std::map<TargetKey,Passenger> g_auditRoster;
    std::map<TargetKey,std::string> g_auditLastState;
    Vector g_auditBase;
    size_t g_auditExpected=0, g_auditReady=0;
    bool g_auditHasPreflight=false;
    LONG g_auditCheckpoint=0;
    struct FollowingPassenger
    {
        Passenger passenger;
        Vector sourceNavigation;
        bool active;
        FollowingPassenger() : active(true) {}
    };
    std::vector<FollowingPassenger> g_followers;
    PassengerFollow::Session g_follow;
    bool g_followEnabled=false, g_followHookReady=false;
    float g_followLogTime=0;
    LONG g_followIntercepts=0, g_followCorrections=0;
    bool g_moveOrderHooksReady=false;
    struct MoveRecord
    {
        DeckMoveIntent::Intent intent;
        bool recentHandoff, tracing, motionObserved;
        DWORD releasedAt, requestAt;
        float activeTime, nextSample;
        Vector traceStart, goal;
        LONG revision;
        MoveRecord() : recentHandoff(false),tracing(false),motionObserved(false),releasedAt(0),requestAt(0),
            activeTime(0),nextSample(0),revision(0) {}
    };
    LONG g_moveRevision=0;
    float g_moveTraceTime=0;
    struct MoveRegistry
    {
        CRITICAL_SECTION mutex;
        std::map<TargetKey,MoveRecord> records;
        MoveRegistry() { InitializeCriticalSection(&mutex); }
        ~MoveRegistry() { DeleteCriticalSection(&mutex); }
        void clear() { EnterCriticalSection(&mutex); records.clear(); LeaveCriticalSection(&mutex); }
        bool get(const hand& h,MoveRecord& out)
        {
            EnterCriticalSection(&mutex);
            const std::map<TargetKey,MoveRecord>::const_iterator p=records.find(TargetKey(h));
            const bool found=p!=records.end(); if(found) out=p->second;
            LeaveCriticalSection(&mutex); return found;
        }
        void put(const hand& h,const MoveRecord& record)
        {
            EnterCriticalSection(&mutex);
            try { records[TargetKey(h)]=record; }
            catch(...) { LeaveCriticalSection(&mutex); throw; }
            LeaveCriticalSection(&mutex);
        }
        void snapshot(std::map<TargetKey,MoveRecord>& out)
        {
            EnterCriticalSection(&mutex);
            try { out=records; }
            catch(...) { LeaveCriticalSection(&mutex); throw; }
            LeaveCriticalSection(&mutex);
        }
        void updateTrace(const TargetKey& key,const MoveRecord& record)
        {
            EnterCriticalSection(&mutex);
            std::map<TargetKey,MoveRecord>::iterator p=records.find(key);
            if(p!=records.end() && p->second.revision==record.revision) p->second=record;
            LeaveCriticalSection(&mutex);
        }
    } g_moveRecords;

    struct HoldPosition
    {
        Vector destination;
        Vector platform;
        int floor;
        HoldPosition() : floor(-1) {}
    };
    // Native movement callbacks receive copies of value data only. No UI-owned
    // vector, raw Character pointer or lock is retained across the native call.
    struct FollowRegistry
    {
        CRITICAL_SECTION mutex;
        std::map<TargetKey,HoldPosition> positions;
        volatile LONG count;
        FollowRegistry() : count(0) { InitializeCriticalSection(&mutex); }
        ~FollowRegistry() { DeleteCriticalSection(&mutex); }
        void clear() { EnterCriticalSection(&mutex); positions.clear(); InterlockedExchange(&count,0); LeaveCriticalSection(&mutex); }
        void replace(std::map<TargetKey,HoldPosition>& next)
        { EnterCriticalSection(&mutex); positions.swap(next); InterlockedExchange(&count,static_cast<LONG>(positions.size())); LeaveCriticalSection(&mutex); }
        bool get(const hand& h,HoldPosition& out)
        {
            if(!count) return false;
            EnterCriticalSection(&mutex);
            const std::map<TargetKey,HoldPosition>::const_iterator p=positions.find(TargetKey(h));
            const bool found=p!=positions.end(); if(found) out=p->second;
            LeaveCriticalSection(&mutex); return found;
        }
    } g_followRegistry, g_loadHoldRegistry;
    bool g_loadProtectionEnabled=true;
    LONG g_loadIntercepts=0,g_loadCorrections=0;
    std::map<TargetKey,bool> g_loadSeen;
    bool g_observingPassengers = false;
    PassengerTransfer::Review g_passengerReview;
    StationarySync::CoverageReview g_syncCoverageReview;
    float g_rosterRefresh = 1;
    size_t g_navigationMissing = 0, g_lastDropped = 0;
    float g_deckNavWait = 0, g_nextDeckProbe = 0;
    bool g_deckNavReady = false;
    bool g_seedHooksReady = false;
    bool g_seedZonePending = false;
    bool g_geometryHooksReady = false;
    LONG g_geometryTaskSequence = 0;
    bool g_saveHooksReady = false;
    DeckSave::Snapshot g_loadSnapshot;
    std::vector<DeckCrewRecovery::Candidate> g_missingNativeCrew;
    std::map<TargetKey,hand> g_crewRoomRemaps;
    std::wstring g_loadMetadataNotice;
    bool g_loadRecoveryPending = false, g_loadRecoveryBound = false, g_loadRecoveryDispatched = false;
    bool g_inNativeLoad = false;
    float g_loadRecoveryTime = 0, g_loadRecoveryTick = 0, g_loadRecoveryQuiet = 0;
    float g_lateReconcileTick = 0;
    bool g_lateReconcileStopped = false;

    // GUI thread publishes immutable world positions; the generation worker takes
    // a copy and never reads GUI state, characters or building pointers.
    struct DeckSeeds
    {
        CRITICAL_SECTION mutex;
        std::vector<Vector> points;
        TargetKey target;
        Ogre::Aabb bounds;
        bool valid;
        VehicleAnchors::Registry<TargetKey> parked; // Protected by this same mutex.
        DeckSeeds() : valid(false) { InitializeCriticalSection(&mutex); }
        ~DeckSeeds() { DeleteCriticalSection(&mutex); }
        void clear()
        {
            EnterCriticalSection(&mutex); points.clear(); valid=false; LeaveCriticalSection(&mutex);
        }
        void clearAll()
        { EnterCriticalSection(&mutex);points.clear();valid=false;parked.clear();LeaveCriticalSection(&mutex); }
        bool preserveParked(const TargetKey& key)
        {
            EnterCriticalSection(&mutex);
            bool ok=false;
            try { ok=valid && target==key && !points.empty() && parked.remember(key,points[0]); }
            catch(...) { LeaveCriticalSection(&mutex);throw; }
            LeaveCriticalSection(&mutex);return ok;
        }
        void forgetParked(const TargetKey& key)
        { EnterCriticalSection(&mutex);parked.forget(key);LeaveCriticalSection(&mutex); }
        void appendParked(std::vector<Vector>& out,const Vector& center,const Vector& half)
        {
            EnterCriticalSection(&mutex);
            try { parked.appendWithin(out,center,half); }
            catch(...) { LeaveCriticalSection(&mutex);throw; }
            LeaveCriticalSection(&mutex);
        }
        void replace(std::vector<Vector>& replacement, const TargetKey& key, const Ogre::Aabb& box)
        {
            EnterCriticalSection(&mutex); points.swap(replacement); target=key; bounds=box; valid=true; LeaveCriticalSection(&mutex);
        }
        bool snapshot(std::vector<Vector>& out, TargetKey* key=NULL, Ogre::Aabb* box=NULL)
        {
            EnterCriticalSection(&mutex);
            try { out = points; }
            catch (...) { LeaveCriticalSection(&mutex); throw; }
            if (key) *key=target;
            if (box) *box=bounds;
            const bool result=valid;
            LeaveCriticalSection(&mutex);
            return result;
        }
    } g_deckSeeds;

    struct SeedTaskContext
    {
        NavMeshGenerator* generator;
        NavMeshGenerator::Task* task;
        std::vector<Vector> points;
        std::vector<TargetKey> contentTargets;
        std::vector<TargetKey> exteriorTargets;
        std::vector<TargetKey> excludeShipTargets;
        std::vector<Building*> contentBuildings;
        std::vector<hand> contentHandles;
        TargetKey target;
        bool injected, diagnostic, independentExterior, extractingExterior, useExteriorTargets;
        LONG sequence;
        unsigned int collisionQueries;
        int interiorCount;
        bool shipFiltered;
        DeckCharacterPolicy::InteriorGeometryEvidence interiorEvidence;
        SeedTaskContext() : generator(NULL), task(NULL), injected(false),diagnostic(false),independentExterior(false),extractingExterior(false),useExteriorTargets(false),sequence(0),collisionQueries(0),interiorCount(0),shipFiltered(false) {}
    };
    struct StairNavSeeds
    {
        CRITICAL_SECTION mutex;
        bool active;
        Vector minBounds, maxBounds;
        std::vector<Vector> points;
        std::vector<VehicleStairTower::BoxPart> slabs;
        StairNavSeeds() : active(false) { InitializeCriticalSection(&mutex); }
        ~StairNavSeeds() { DeleteCriticalSection(&mutex); }
        void set(const Vector& lo, const Vector& hi, const std::vector<Vector>& pts,
            const std::vector<VehicleStairTower::BoxPart>& slabBoxes)
        {
            EnterCriticalSection(&mutex);
            active = !pts.empty(); minBounds = lo; maxBounds = hi; points = pts; slabs = slabBoxes;
            LeaveCriticalSection(&mutex);
        }
        void clear()
        {
            EnterCriticalSection(&mutex);
            active = false; points.clear(); slabs.clear();
            LeaveCriticalSection(&mutex);
        }
        bool matchAndCopy(const Ogre::Aabb& taskBounds, std::vector<Vector>& out,
            std::vector<VehicleStairTower::BoxPart>& outSlabs)
        {
            EnterCriticalSection(&mutex);
            if(!active || points.empty()) { LeaveCriticalSection(&mutex); return false; }
            const Vector tLo(taskBounds.mCenter.x - taskBounds.mHalfSize.x, taskBounds.mCenter.y - taskBounds.mHalfSize.y, taskBounds.mCenter.z - taskBounds.mHalfSize.z);
            const Vector tHi(taskBounds.mCenter.x + taskBounds.mHalfSize.x, taskBounds.mCenter.y + taskBounds.mHalfSize.y, taskBounds.mCenter.z + taskBounds.mHalfSize.z);
            if(maxBounds.x < tLo.x || minBounds.x > tHi.x || maxBounds.z < tLo.z || minBounds.z > tHi.z)
            { LeaveCriticalSection(&mutex); return false; }
            out = points;
            outSlabs = slabs;
            LeaveCriticalSection(&mutex);
            return true;
        }
    } g_stairNavSeeds;

    __declspec(thread) SeedTaskContext* g_seedTask = NULL;
    struct SeedTaskScope
    {
        SeedTaskContext* previous;
        explicit SeedTaskScope(SeedTaskContext& context) : previous(g_seedTask) { g_seedTask = &context; }
        ~SeedTaskScope() { g_seedTask = previous; }
    };

    struct PublicNavExcludeRegistry
    {
        CRITICAL_SECTION mutex;
        std::vector<TargetKey> targets;
        TargetKey host;
        volatile LONG active;
        PublicNavExcludeRegistry() : active(0) { InitializeCriticalSection(&mutex); }
        ~PublicNavExcludeRegistry() { DeleteCriticalSection(&mutex); }
        void clear()
        {
            if(InterlockedCompareExchange(&active,0,0)==0) return;
            EnterCriticalSection(&mutex);
            targets.clear();
            host=TargetKey();
            InterlockedExchange(&active,0);
            LeaveCriticalSection(&mutex);
        }
        void set(const TargetKey& h,const std::vector<TargetKey>& list)
        {
            EnterCriticalSection(&mutex);
            host=h;
            targets=list;
            InterlockedExchange(&active,targets.empty()?0:1);
            LeaveCriticalSection(&mutex);
        }
        bool owns(const hand& h)
        {
            if(!active || h.isNull()) return false;
            const TargetKey key(h);
            EnterCriticalSection(&mutex);
            const bool found=active && (key==host || std::find(targets.begin(),targets.end(),key)!=targets.end());
            LeaveCriticalSection(&mutex);
            return found;
        }
        bool snapshot(std::vector<TargetKey>& out)
        {
            out.clear();
            if(InterlockedCompareExchange(&active,0,0)==0) return false;
            EnterCriticalSection(&mutex);
            if(targets.empty()) { LeaveCriticalSection(&mutex); return false; }
            out=targets;
            LeaveCriticalSection(&mutex);
            return true;
        }
    } g_publicNavExclude;
    bool g_publicNavPurgePending=false;

    // Only the fixed-size job ledger is shared with the generation worker.
    struct OriginJobs
    {
        CRITICAL_SECTION mutex;
        NavigationRebuild::PurgeJobs proof;
        TargetKey host;
        ZoneMap* zones[16];
        size_t count;
        OriginJobs():count(0) { InitializeCriticalSection(&mutex); }
        ~OriginJobs() { DeleteCriticalSection(&mutex); }
        void watch(const TargetKey& key,const std::vector<ZoneMap*>& list)
        {
            NativeDeckCharacter::Guard guard(mutex);
            host=key;count=list.size()<=16?list.size():0;
            for(size_t i=0;i<count;++i) zones[i]=list[i];
            proof.begin(count);
        }
        void finish(ZoneMap* zone,bool splice,const SeedTaskContext& context)
        {
            NativeDeckCharacter::Guard guard(mutex);
            for(size_t i=0;i<count;++i)
                if(zones[i]==zone) proof.finish(i,splice && context.shipFiltered &&
                    !context.excludeShipTargets.empty() && context.excludeShipTargets[0]==host);
        }
        NavigationRebuild::PurgeJobs snapshot()
        { NativeDeckCharacter::Guard guard(mutex);return proof; }
    } g_originJobs;

    struct ShipAirShadow
    {
        CRITICAL_SECTION mutex;
        volatile LONG active;
        DeckAirShadow::Bounds bounds;
        ShipAirShadow() : active(0)
        { InitializeCriticalSection(&mutex); }
        ~ShipAirShadow() { DeleteCriticalSection(&mutex); }
        bool isActive() const
        {
            return InterlockedCompareExchange(const_cast<LONG*>(&active),0,0)!=0;
        }
        void clear()
        {
            if(InterlockedCompareExchange(&active,0,0)==0) return;
            EnterCriticalSection(&mutex);
            bounds=DeckAirShadow::Bounds();
            InterlockedExchange(&active,0);
            LeaveCriticalSection(&mutex);
        }
        void update(const DeckAirShadow::Bounds& b)
        {
            if(!b.active) { clear(); return; }
            EnterCriticalSection(&mutex);
            bounds=b;
            InterlockedExchange(&active,1);
            LeaveCriticalSection(&mutex);
        }
        bool snapshot(DeckAirShadow::Bounds& out)
        {
            if(InterlockedCompareExchange(&active,0,0)==0) return false;
            EnterCriticalSection(&mutex);
            const bool isAct=(active!=0 && bounds.active);
            if(isAct) out=bounds;
            LeaveCriticalSection(&mutex);
            return isAct;
        }
        bool hitRoof(const Ogre::Vector3& origin,float result,float& outBottomY)
        {
            DeckAirShadow::Bounds snap;
            return snapshot(snap) && snap.hitRoof(origin.x,origin.y,origin.z,result,outBottomY);
        }
        bool clampProjectLimit(float ox,float oy,float oz,float limitHavok,float& outClampedLimit,float& outBottomY)
        {
            DeckAirShadow::Bounds snap;
            return snapshot(snap) && snap.clampProjectLimit(ox,oy,oz,limitHavok,outClampedLimit,outBottomY);
        }
        bool blocksVerticalJump(float ox,float oy,float oz,float destX,float destY,float destZ,float& outBottomY)
        {
            DeckAirShadow::Bounds snap;
            return snapshot(snap) && snap.blocksVerticalJump(ox,oy,oz,destX,destY,destZ,outBottomY);
        }
        bool safeClosestPointRadius(float ox,float oy,float oz,float radiusWorld,float& outSafeRadius,float& outBottomY)
        {
            DeckAirShadow::Bounds snap;
            return snapshot(snap) && snap.safeClosestPointRadius(ox,oy,oz,radiusWorld,outSafeRadius,outBottomY);
        }
    } g_shipAirShadow;

    typedef float (*GetFloorHeightAFn)(const Ogre::Vector3&,int,bool,bool);
    typedef float (*GetFloorHeightBFn)(const Ogre::Vector3&,bool,bool);
    typedef int (*ProjectToNavMeshFn)(NavMesh*,hkVector4f&,unsigned int&,float);
    typedef int (*GetClosestPointFn)(NavMesh*,const Ogre::Vector3&,float,float,hkaiSpatialQueryHitFilter*,Ogre::Vector3&,unsigned int&);
    GetFloorHeightAFn g_getFloorHeightAOriginal=NULL;
    GetFloorHeightBFn g_getFloorHeightBOriginal=NULL;
    bool g_floorGuardReady=false;
    bool g_navProjectGuardReady=false;
    bool g_navClosestGuardReady=false;
    static __declspec(thread) bool g_inFloorGuard=false;
    static __declspec(thread) bool g_inClosestPointGuard=false;

    void LogFloorGuardRedirect(const Ogre::Vector3& origin,float blockedY,float groundY)
    {
        static volatile LONG s_lastLogTick=0;
        const LONG now=static_cast<LONG>(GetTickCount());
        const LONG prev=InterlockedCompareExchange(&s_lastLogTick,0,0);
        if(!prev || static_cast<DWORD>(now-prev)>=2000UL)
        {
            if(InterlockedCompareExchange(&s_lastLogTick,now,prev)==prev)
            {
                std::ostringstream ev;
                ev<<"DECK_FLOOR_GUARD_REDIRECTED origin=("<<origin.x<<','<<origin.y<<','<<origin.z
                  <<") blockedDeckY="<<blockedY<<" groundY="<<groundY;
                Record(ev.str());
            }
        }
    }

    void LogNavProjectGuard(const char* action,float ox,float oy,float oz,float limit,float usedLimit,float resultY,float botY)
    {
        static volatile LONG s_lastLogTick=0;
        const LONG now=static_cast<LONG>(GetTickCount());
        const LONG prev=InterlockedCompareExchange(&s_lastLogTick,0,0);
        if(!prev || static_cast<DWORD>(now-prev)>=2000UL)
        {
            if(InterlockedCompareExchange(&s_lastLogTick,now,prev)==prev)
            {
                std::ostringstream ev;
                ev<<"DECK_NAV_PROJECT_GUARD action="<<action<<" origin=("<<ox<<','<<oy<<','<<oz
                  <<") origLimit="<<limit<<" usedLimit="<<usedLimit<<" resultY="<<resultY<<" botY="<<botY;
                Record(ev.str());
            }
        }
    }

    void LogNavClosestGuard(const Ogre::Vector3& origin,const Ogre::Vector3& blockedOut,
        float radius,float safeRadius,float botY,bool recovered,const Ogre::Vector3& finalOut)
    {
        static volatile LONG s_lastLogTick=0;
        const LONG now=static_cast<LONG>(GetTickCount());
        const LONG prev=InterlockedCompareExchange(&s_lastLogTick,0,0);
        if(!prev || static_cast<DWORD>(now-prev)>=2000UL)
        {
            if(InterlockedCompareExchange(&s_lastLogTick,now,prev)==prev)
            {
                std::ostringstream ev;
                ev<<"DECK_NAV_CLOSEST_GUARD origin=("<<origin.x<<','<<origin.y<<','<<origin.z
                  <<") blocked=("<<blockedOut.x<<','<<blockedOut.y<<','<<blockedOut.z
                  <<") radius="<<radius<<" safeRadius="<<safeRadius<<" botY="<<botY
                  <<" recovered="<<(recovered?1:0)<<" final=("<<finalOut.x<<','<<finalOut.y<<','<<finalOut.z<<')';
                Record(ev.str());
            }
        }
    }

    float GetFloorHeightBHook(const Ogre::Vector3& origin,bool withTerrain,bool furniture)
    {
        const float res=g_getFloorHeightBOriginal(origin,withTerrain,furniture);
        if(!g_inFloorGuard)
        {
            float botY=0.0f;
            if(g_shipAirShadow.hitRoof(origin,res,botY))
            {
                g_inFloorGuard=true;
                const float ground=g_getFloorHeightBOriginal(
                    Ogre::Vector3(origin.x,botY-2.0f,origin.z),withTerrain,furniture);
                g_inFloorGuard=false;
                LogFloorGuardRedirect(origin,res,ground);
                return ground;
            }
        }
        return res;
    }

    float GetFloorHeightAHook(const Ogre::Vector3& origin,int floorNum,bool withTerrain,bool furniture)
    {
        const float res=g_getFloorHeightAOriginal(origin,floorNum,withTerrain,furniture);
        if(!g_inFloorGuard && g_getFloorHeightBOriginal)
        {
            float botY=0.0f;
            if(g_shipAirShadow.hitRoof(origin,res,botY))
            {
                g_inFloorGuard=true;
                const float ground=g_getFloorHeightBOriginal(
                    Ogre::Vector3(origin.x,botY-2.0f,origin.z),withTerrain,furniture);
                g_inFloorGuard=false;
                LogFloorGuardRedirect(origin,res,ground);
                return ground;
            }
        }
        return res;
    }

    int ProjectToNavMeshHook(NavMesh* self,hkVector4f& point,unsigned int& key,float limit,ProjectToNavMeshFn orig)
    {
        if(!ou || self!=ou->navmesh)
            return orig(self,point,key,limit);
        float origH[4];
        std::memcpy(origH,&point.m_quad,sizeof(origH));
        const float origX=origH[0]*10.0f,origY=origH[1]*10.0f,origZ=origH[2]*10.0f;
        const hkVector4f savedPoint=point;
        float useLimit=limit,clampedLimit=limit,botY=0.0f;
        const bool clamped=g_shipAirShadow.clampProjectLimit(origX,origY,origZ,limit,clampedLimit,botY);
        if(clamped) useLimit=clampedLimit;
        const int ret=orig(self,point,key,useLimit);
        if(ret!=0)
        {
            float resH[4];
            std::memcpy(resH,&point.m_quad,sizeof(resH));
            const float resX=resH[0]*10.0f,resY=resH[1]*10.0f,resZ=resH[2]*10.0f;
            float jumpBotY=0.0f;
            if(g_shipAirShadow.blocksVerticalJump(origX,origY,origZ,resX,resY,resZ,jumpBotY))
            {
                point=savedPoint;
                key=~0U;
                LogNavProjectGuard("blocked",origX,origY,origZ,limit,useLimit,resY,jumpBotY);
                return 0;
            }
            if(clamped && limit>useLimit+5.0f)
                LogNavProjectGuard("clamped",origX,origY,origZ,limit,useLimit,resY,botY);
        }
        else if(clamped && limit>useLimit+5.0f)
        {
            LogNavProjectGuard("clamped",origX,origY,origZ,limit,useLimit,origY,botY);
        }
        return ret;
    }

    int GetClosestPointHook(NavMesh* self,const Ogre::Vector3& point,float radius,float inset,
        hkaiSpatialQueryHitFilter* filter,Ogre::Vector3& out,unsigned int& key,GetClosestPointFn orig)
    {
        int ret=orig(self,point,radius,inset,filter,out,key);
        if(ret!=0 && !g_inClosestPointGuard && ou && self==ou->navmesh)
        {
            float botY=0.0f;
            if(g_shipAirShadow.blocksVerticalJump(point.x,point.y,point.z,out.x,out.y,out.z,botY))
            {
                const Ogre::Vector3 blockedOut=out;
                float safeRadius=radius,safeBotY=botY;
                const bool hasSafe=g_shipAirShadow.safeClosestPointRadius(
                    point.x,point.y,point.z,radius,safeRadius,safeBotY);
                if(hasSafe && safeRadius<radius-0.5f)
                {
                    g_inClosestPointGuard=true;
                    ret=orig(self,point,safeRadius,inset,filter,out,key);
                    g_inClosestPointGuard=false;
                }
                else
                {
                    ret=0;
                }
                float retryBotY=0.0f;
                if(ret!=0 && g_shipAirShadow.blocksVerticalJump(point.x,point.y,point.z,out.x,out.y,out.z,retryBotY))
                    ret=0;
                if(ret==0)
                {
                    out=point;
                    key=~0U;
                }
                LogNavClosestGuard(point,blockedOut,radius,safeRadius,botY,ret!=0,out);
            }
        }
        return ret;
    }
    void (*g_generateTaskOriginal)(NavMeshGenerator*, NavMeshGenerator::Task*) = NULL;
    int (*g_adjacentSeedsOriginal)(NavMeshGenerator*, const ZoneMap*, const iVector2&) = NULL;
    int (*g_buildingMeshOriginal)(const NxBounds3&,hkGeometry*,const NxVec3&) = NULL;
    int (*g_interiorMeshOriginal)(Building*,hkGeometry*,hkaiPlaneVolume*,const NxVec3&,unsigned int) = NULL;
    int (*g_collisionShapesOriginal)(const NxBounds3&,unsigned int) = NULL;
    void (*g_carversOriginal)(const NxBounds3&,hkaiNavMeshGenerationSettings&,const NxVec3&) = NULL;

    // Physical lifecycle callbacks may run outside the GUI callback. Keep their
    // acknowledgement data synchronized and discard callbacks from an old world/job.
    struct CallbackState
    {
        CRITICAL_SECTION mutex;
        unsigned int generation;
        TargetKey target;
        bool active, destroyed, created, createFailed;
        CallbackState() : generation(1), active(false), destroyed(false),
            created(false), createFailed(false) { InitializeCriticalSection(&mutex); }
        ~CallbackState() { DeleteCriticalSection(&mutex); }
        void begin(const hand& h)
        {
            EnterCriticalSection(&mutex);
            ++generation; target = TargetKey(h); active = true;
            destroyed = created = createFailed = false;
            LeaveCriticalSection(&mutex);
        }
        void stop()
        {
            EnterCriticalSection(&mutex);
            active = false; ++generation;
            LeaveCriticalSection(&mutex);
        }
        unsigned int capture(const hand& h)
        {
            EnterCriticalSection(&mutex);
            const unsigned int token = active && target == TargetKey(h) ? generation : 0;
            LeaveCriticalSection(&mutex);
            return token;
        }
        void acknowledge(unsigned int token, bool creation, bool success)
        {
            if (!token) return;
            EnterCriticalSection(&mutex);
            if (active && token == generation)
            {
                if (creation) { created = success; createFailed = !success; }
                else if (success) destroyed = true;
            }
            LeaveCriticalSection(&mutex);
        }
        void observe(StationarySync::Observation& o)
        {
            EnterCriticalSection(&mutex);
            o.destroyed = destroyed; o.created = created; o.createFailed = createFailed;
            LeaveCriticalSection(&mutex);
        }
    } g_callbacks;

    // Physics can finish before the spatial index and player selection. Only
    // copy handles in callbacks, and resolve them later on the frame thread.
    struct CreatedVehicles
    {
        NativePlatformMotion::Gate gate;
        hand recent[32];
        unsigned int next;
        // Keep a new hull's live key stable across its first save. Only the
        // frame-thread discovery pass registers keys. Readers include physics.
        std::map<TargetKey,std::string> commissioned;
        volatile LONG hasKeys;
        volatile LONG revision;
        CreatedVehicles():next(0),hasKeys(0),revision(0) {}
        std::string lookup(const hand& h)
        {
            NativeDeckCharacter::Guard guard(gate.mutex);
            const std::map<TargetKey,std::string>::const_iterator it=commissioned.find(TargetKey(h));
            return it!=commissioned.end()?it->second:std::string();
        }
        bool commission(const hand& h,const std::string& key)
        {
            NativeDeckCharacter::Guard guard(gate.mutex);
            if(!commissioned.insert(std::make_pair(TargetKey(h),key)).second) return false;
            InterlockedExchange(&hasKeys,1);
            return true;
        }
        void add(const hand& h)
        {
            NativeDeckCharacter::Guard guard(gate.mutex);
            VehicleDiscovery::Remember<TargetKey>(recent,next,h);
            InterlockedIncrement(&revision);
        }
        void read(std::vector<hand>& result)
        {
            NativeDeckCharacter::Guard guard(gate.mutex);
            for(unsigned int i=0;i<next && i<32;++i) result.push_back(recent[i]);
        }
        void clear() { NativeDeckCharacter::Guard guard(gate.mutex);next=0;commissioned.clear();InterlockedExchange(&hasKeys,0);InterlockedIncrement(&revision); }
    } g_createdVehicles;
    struct LiveBuildingHandleKey
    {
        unsigned int container;
        unsigned int index;
        unsigned int serial;
        LiveBuildingHandleKey():container(0),index(0),serial(0) {}
        LiveBuildingHandleKey(unsigned int c,unsigned int i,unsigned int s):container(c),index(i),serial(s) {}
        bool operator<(const LiveBuildingHandleKey& o) const
        {
            if(container!=o.container) return container<o.container;
            if(index!=o.index) return index<o.index;
            return serial<o.serial;
        }
    };
    struct LiveBuildingHandleRegistry
    {
        NativePlatformMotion::Gate gate;
        std::map<LiveBuildingHandleKey,Building*> byHandle;
        std::map<Building*,LiveBuildingHandleKey> byPtr;
        void record(Building* b,const hand& h)
        {
            if(!b || h.type!=0 || h.container==0 || h.index==0) return;
            const LiveBuildingHandleKey key(h.container,h.index,h.serial);
            NativeDeckCharacter::Guard guard(gate.mutex);
            const std::map<Building*,LiveBuildingHandleKey>::iterator old=byPtr.find(b);
            if(old!=byPtr.end())
            {
                const std::map<LiveBuildingHandleKey,Building*>::iterator prev=byHandle.find(old->second);
                if(prev!=byHandle.end() && prev->second==b) byHandle.erase(prev);
            }
            byPtr[b]=key;
            byHandle[key]=b;
        }
        void erase(Building* b)
        {
            if(!b) return;
            NativeDeckCharacter::Guard guard(gate.mutex);
            const std::map<Building*,LiveBuildingHandleKey>::iterator it=byPtr.find(b);
            if(it==byPtr.end()) return;
            const std::map<LiveBuildingHandleKey,Building*>::iterator hit=byHandle.find(it->second);
            if(hit!=byHandle.end() && hit->second==b) byHandle.erase(hit);
            byPtr.erase(it);
        }
        Building* find(const hand& h)
        {
            if(h.type!=0 || h.container==0 || h.index==0) return NULL;
            const LiveBuildingHandleKey key(h.container,h.index,h.serial);
            NativeDeckCharacter::Guard guard(gate.mutex);
            const std::map<LiveBuildingHandleKey,Building*>::const_iterator it=byHandle.find(key);
            return it!=byHandle.end()?it->second:NULL;
        }
        void clear()
        {
            NativeDeckCharacter::Guard guard(gate.mutex);
            byHandle.clear();
            byPtr.clear();
        }
    } g_liveBuildingHandles;
    bool ReadableSpan(const void* data, size_t bytes);

    struct TrackedShipDeckScope
    {
        NativePlatformMotion::Gate gate;
        std::set<LiveBuildingHandleKey> keys;
        std::set<unsigned int> loadContainers;
        void addHandle(const hand& h)
        {
            if(h.type != 0 || h.container == 0 || h.index == 0) return;
            NativeDeckCharacter::Guard guard(gate.mutex);
            keys.insert(LiveBuildingHandleKey(h.container, h.index, h.serial));
        }
        void addLoadContainer(unsigned int container)
        {
            if(container == 0) return;
            NativeDeckCharacter::Guard guard(gate.mutex);
            loadContainers.insert(container);
        }
        void clearLoadContainers()
        {
            NativeDeckCharacter::Guard guard(gate.mutex);
            loadContainers.clear();
        }
        bool contains(const hand& h, bool allowLoadContainer)
        {
            if(h.type != 0 || h.container == 0 || h.index == 0) return false;
            const LiveBuildingHandleKey key(h.container, h.index, h.serial);
            NativeDeckCharacter::Guard guard(gate.mutex);
            if(keys.find(key) != keys.end()) return true;
            if(allowLoadContainer && loadContainers.find(h.container) != loadContainers.end()) return true;
            return false;
        }
        void clear()
        {
            NativeDeckCharacter::Guard guard(gate.mutex);
            keys.clear();
            loadContainers.clear();
        }
    } g_trackedShipDeckScope;

    bool IsTrackedShipOrDeckBuilding(Building* b, const hand& h)
    {
        if(!b || h.type != 0 || h.container == 0 || h.index == 0) return false;
        if(VehicleCatalog::Drivable(TemplateID(b)))
        {
            g_trackedShipDeckScope.addHandle(h);
            return true;
        }
        if(g_trackedShipDeckScope.contains(h, g_inNativeLoad || g_loadRecoveryPending))
            return true;
        if(!ReadableSpan(b, sizeof(Building))) return false;
        Building* parents[4];
        parents[0] = b->furnitureParentBuilding();
        parents[1] = b->doorParentBuilding();
        parents[2] = b->isInsideBuilding.getBuilding();
        parents[3] = b->getMountedBuilding().getBuilding();
        for(int i = 0; i < 4; ++i)
        {
            Building* p = parents[i];
            if(p && p != b && ReadableSpan(p, sizeof(Building)) &&
                g_trackedShipDeckScope.contains(p->getHandle(), g_inNativeLoad || g_loadRecoveryPending))
            {
                g_trackedShipDeckScope.addHandle(h);
                return true;
            }
        }
        return false;
    }

    bool IsSafeResolvedBuilding(Building* b, const hand& expected)
    {
        if(!b || !ReadableSpan(b, sizeof(Building)) || b->isDestroyed())
            return false;
        const hand lh = b->getHandle();
        if(lh.type != 0 || lh.container != expected.container || lh.index != expected.index || lh.serial != expected.serial)
            return false;
        if(b->imADoor || b->isDoor())
        {
            if(!ReadableSpan(b, 0x370)) return false;
            Building* doorParent = *reinterpret_cast<Building* const*>(reinterpret_cast<const char*>(b) + 0x368);
            if(!doorParent || !ReadableSpan(doorParent, sizeof(Building)) || doorParent->isDestroyed())
                return false;
        }
        return true;
    }

    static volatile LONG g_deckChildPhysicalEpoch = 0;
    static volatile LONG g_deckFlightChildEpoch = 0;
    bool ShouldBumpDeferredFlightChildEpoch(Building* self);
    bool (*g_createOriginal)(Building*) = NULL;
    void (*g_destroyOriginal)(Building*) = NULL;
    static void (*g_buildingDtorOriginal)(Building*) = NULL;
    static bool g_buildingDtorReady = false;
    void PrepareEarlyLightHeight(Building* b);
    bool CreatePhysicalHook(Building* self)
    {
        const unsigned int token = g_callbacks.capture(self->getHandle());
        try { PrepareEarlyLightHeight(self); } catch(...) { Record("DECK_LIGHT_HEIGHT_SKIPPED"); }
        const bool result = g_createOriginal(self);
        // A failed create can arrange object deletion. Do not touch self on failure.
        if (token) g_callbacks.acknowledge(token, true, result && self->isPhysical());
        if(result)
        {
            InterlockedIncrement(&g_deckChildPhysicalEpoch);
            if(ShouldBumpDeferredFlightChildEpoch(self))
                InterlockedIncrement(&g_deckFlightChildEpoch);
        }
        if(result && self->isPhysical())
        {
            const hand h=self->getHandle();
            if(IsTrackedShipOrDeckBuilding(self, h))
                g_liveBuildingHandles.record(self,h);
            if(VehicleCatalog::Drivable(TemplateID(self)))
            {
                // Visual discovery only needs the handle. Keep regional operations guarded.
                g_createdVehicles.add(h);
                if(!g_streamReady) { Record("VEHICLE_PHYSICAL_CREATE stream_disabled=1");return result; }
                g_trackedShipDeckScope.addHandle(h);
                if(OwnVehicle(self)) ArmShipAirShadowFromBuilding(self);
                std::ostringstream ev;ev<<"VEHICLE_PHYSICAL_CREATE target="<<self->pos<<" container="<<h.container
                    <<" index="<<h.index<<" physical="<<self->isPhysical();
                Record(ev.str());
            }
        }
        return result;
    }
    void DestroyPhysicalHook(Building* self)
    {
        InterlockedIncrement(&g_deckChildPhysicalEpoch);
        if(ShouldBumpDeferredFlightChildEpoch(self))
            InterlockedIncrement(&g_deckFlightChildEpoch);
        if(!g_buildingDtorReady) g_liveBuildingHandles.erase(self);
        if(g_streamReady && VehicleCatalog::Drivable(TemplateID(self)))
        {
            NativeVehicleCollision::Invalidate();
            // This callback may already hold native zone locks. Only inspect
            // the live object's own scalar fields; never acquire a zone lock
            // or read the main-thread residency map here.
            std::ostringstream event;event<<"VEHICLE_PHYSICAL_DESTROY target="<<self->pos<<" spatialKey="<<self->spacialKey
                <<" ownerContainer="<<self->getHandle().container<<" handle="<<self->getHandle().index<<':'<<self->getHandle().serial;Record(event.str());
        }
        const unsigned int token = g_callbacks.capture(self->getHandle());
        g_destroyOriginal(self);
        // The engine can defer destruction and enqueue this call again.
        if (token) g_callbacks.acknowledge(token, false, !self->isPhysical());
    }


    struct IndependentWork
    {
        hand target;
        NavMesh* owner;
        Ogre::Vector3 position;
        Ogre::Quaternion rotation;
        std::vector<Vector> samples;
        std::vector<int> cells;
        std::vector<TargetKey> contentTargets;
        std::vector<Building*> contentBuildings;
        std::vector<hand> contentHandles;
        std::vector<VehicleCollision::Box> contentBoxes;
        std::vector<IndependentDeck::Footprint> probeObstacles;
        std::vector<Vector> extraSeeds;
        unsigned long long navFingerprint;
        bool hotSwap,skyDeck;
        int interiorCount;
        int childSeedsCovered;
        int childSeedsConnected;
        IndependentDeck::Mesh mesh;
        IndependentDeck::LinkMetrics links;
        IndependentDeck::Result result;
        DeckProbe::Result probe;
        bool deckModeRequested;
        boost::shared_ptr<NativeDeckCharacter::Context> characterDeck;
        std::string error,phase,rawSnapshot;
        bool scratchCreated;
        DWORD requested, duration;
        int state; // 1 pending, 2 worker-owned, 3 completed
        bool cancelled;
        IndependentWork() : owner(NULL),navFingerprint(0),hotSwap(false),skyDeck(false),interiorCount(0),childSeedsCovered(0),childSeedsConnected(0),deckModeRequested(false),phase("pending"),scratchCreated(false),requested(GetTickCount()),duration(0),state(1),cancelled(false) {}
    };
    struct CriticalGuard
    {
        CRITICAL_SECTION& mutex;
        explicit CriticalGuard(CRITICAL_SECTION& m) : mutex(m) { EnterCriticalSection(&mutex); }
        ~CriticalGuard() { LeaveCriticalSection(&mutex); }
    private:
        CriticalGuard(const CriticalGuard&);
        CriticalGuard& operator=(const CriticalGuard&);
    };
    struct IndependentRegistry
    {
        CRITICAL_SECTION mutex;
        boost::shared_ptr<IndependentWork> work;
        IndependentRegistry() { InitializeCriticalSection(&mutex); }
        ~IndependentRegistry() { DeleteCriticalSection(&mutex); }
        bool busy() { CriticalGuard lock(mutex); return work && work->state!=3; }
        void cancel()
        {
            CriticalGuard lock(mutex);
            if(work) { work->cancelled=true; if(work->state!=2) work.reset(); }
        }
    } g_independent;
    bool g_independentReady=false;
    bool g_independentGenerationVerified=false;
    bool g_temporaryVolumeReady=false;
    MyGUI::Button* g_independentButton=NULL;
    MyGUI::Button* g_probeButton=NULL;
    bool g_probeReady=false;
    MyGUI::Button* g_characterButton=NULL;
    float g_characterReport=0;
    bool (*g_generatorUpdateOriginal)(NavMeshGenerator*)=NULL;
    typedef void* (__cdecl *NativeArrayAllocate)(size_t);
    typedef void (__cdecl *NativeArrayRelease)(void*);
    NativeArrayAllocate g_scratchAllocate=NULL;
    NativeArrayRelease g_scratchRelease=NULL;
    void** g_nativeScratchSlot=NULL;
    int* g_nativeScratchCapacity=NULL;
    struct NativeCollisionScratchAllocator
    {
        void* allocate(size_t bytes) { return g_scratchAllocate(bytes); }
        void release(void* buffer) { g_scratchRelease(buffer); }
    };

    void StopDeckCharacter(const char* reason,bool saving=false);
    Tasker* PlainDeckOrder(Character* c);
    void PublishPassengerFollow(Building* b);
    void FinishFreeFlight(const char* reason);
    void FreeFlightHandoff(const boost::shared_ptr<NativeDeckCharacter::Context>& context,const char* reason);
    bool ReadStep(double& step,bool normalize);
    bool DeckCharacterActive() { return NativeDeckCharacter::registry.get().get()!=NULL; }
    bool ControlsBlocked() { return DeckCharacterActive() || g_independent.busy() || g_trial.active() || g_loadRecoveryPending || g_sync.busy() || g_sync.phase() == StationarySync::FAILED; }

    bool PlacementOffset(const Ogre::Vector3& position, float& offset, float& ground)
    {
        ground = UtilityT::getTerrainWithWaterHeight(position.x, position.z);
        return BuildingPlacement::HeightAboveGround(position.y, ground, offset);
    }

    bool ValidBounds(const Ogre::Aabb& box)
    {
        for (int i = 0; i < 3; ++i)
            if (!_finite(box.mCenter[i]) || !_finite(box.mHalfSize[i]) ||
                box.mHalfSize[i] < 0 || box.mHalfSize[i] > 4096) return false;
        return box.mHalfSize.squaredLength() > 0.0001f;
    }

    bool RememberSpatialState(Building* b)
    {
        const TargetKey key(b->getHandle());
        if (g_spatial.find(key) != g_spatial.end()) return true;
        if (!b->isPhysical()) return false;
        SpatialState state;
        state.bounds = b->getAABB();
        state.position = b->pos;
        if (!ValidBounds(state.bounds)) return false;
        g_spatial.insert(std::make_pair(key, state));
        return true;
    }


    Vector PositionOf(Building* b) { return Vector(b->pos.x, b->pos.y, b->pos.z); }

    struct RecordGate
    {
        CRITICAL_SECTION mutex;
        RecordGate() { InitializeCriticalSection(&mutex); }
        ~RecordGate() { DeleteCriticalSection(&mutex); }
    };
    static RecordGate g_recordGate;
    struct RecordLock
    {
        RecordLock() { EnterCriticalSection(&g_recordGate.mutex); }
        ~RecordLock() { LeaveCriticalSection(&g_recordGate.mutex); }
    private:
        RecordLock(const RecordLock&);
        RecordLock& operator=(const RecordLock&);
    };

    wchar_t g_logFilePath[MAX_PATH] = {0};
    HANDLE g_logFileHandle = INVALID_HANDLE_VALUE;

    bool EnsureLogPath()
    {
        if(g_logFilePath[0]) return true;
        HMODULE module = NULL;
        if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
                GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                reinterpret_cast<LPCWSTR>(&EnsureLogPath), &module)) return false;
        wchar_t path[MAX_PATH];
        const DWORD length = GetModuleFileNameW(module, path, MAX_PATH);
        if (!length || length >= MAX_PATH) return false;
        wchar_t* filename = std::wcsrchr(path, L'\\');
        if (!filename) return false;
        ++filename;
        if (wcscpy_s(filename, MAX_PATH - (filename - path), L"movement-check.txt")) return false;
        if (wcscpy_s(g_logFilePath, MAX_PATH, path)) { g_logFilePath[0] = 0; return false; }
        return true;
    }

    void Record(const std::string& event)
    {
        RecordLock lock;
        const std::string message = event.substr(0, 1200);
        DebugLog(message.c_str());
        if (!EnsureLogPath()) return;
        if (g_logFileHandle == INVALID_HANDLE_VALUE)
        {
            g_logFileHandle = CreateFileW(g_logFilePath, FILE_APPEND_DATA, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL,
                OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
            if (g_logFileHandle == INVALID_HANDLE_VALUE) return;
        }
        SYSTEMTIME now;
        GetSystemTime(&now);
        char line[1536];
        const int size = sprintf_s(line, sizeof(line),
            "%04u-%02u-%02uT%02u:%02u:%02uZ %s\r\n",
            now.wYear, now.wMonth, now.wDay, now.wHour, now.wMinute,
            now.wSecond, message.c_str());
        if (size > 0)
        {
            DWORD written = 0;
            if (!WriteFile(g_logFileHandle, line, static_cast<DWORD>(size), &written, NULL))
            {
                CloseHandle(g_logFileHandle);
                g_logFileHandle = CreateFileW(g_logFilePath, FILE_APPEND_DATA, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL,
                    OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
                if (g_logFileHandle != INVALID_HANDLE_VALUE)
                    WriteFile(g_logFileHandle, line, static_cast<DWORD>(size), &written, NULL);
            }
        }
    }

    void RotateLogIfLarge()
    {
        RecordLock lock;
        if (g_logFileHandle != INVALID_HANDLE_VALUE) { CloseHandle(g_logFileHandle); g_logFileHandle = INVALID_HANDLE_VALUE; }
        if (!EnsureLogPath()) return;
        wchar_t prevPath[MAX_PATH];
        if (wcscpy_s(prevPath, MAX_PATH, g_logFilePath)) return;
        wchar_t* prevFn = std::wcsrchr(prevPath, L'\\');
        if (!prevFn) return;
        ++prevFn;
        if (wcscpy_s(prevFn, MAX_PATH - (prevFn - prevPath), L"movement-check.prev.txt")) return;
        WIN32_FILE_ATTRIBUTE_DATA info;
        if (!GetFileAttributesExW(g_logFilePath, GetFileExInfoStandard, &info)) return;
        const unsigned __int64 fileBytes = (static_cast<unsigned __int64>(info.nFileSizeHigh) << 32) | info.nFileSizeLow;
        if (fileBytes >= 8ULL * 1024ULL * 1024ULL)
            MoveFileExW(g_logFilePath, prevPath, MOVEFILE_REPLACE_EXISTING);
    }

    struct NativeSeedAllocator
    {
        hkContainerHeapAllocator heap;
        hkMemoryAllocator& allocator;
        NativeSeedAllocator() : allocator(heap.get(NULL)) {}
        void* allocate(int& bytes) { return allocator.bufAlloc(bytes); }
        void release(void* data, int bytes) { allocator.bufFree(data,bytes); }
    };

    bool ReadableSpan(const void* data,size_t bytes)
    {
        if (!bytes) return true;
        size_t cursor=reinterpret_cast<size_t>(data),end=cursor+bytes;
        if (!cursor || end<cursor) return false;
        while(cursor<end)
        {
            MEMORY_BASIC_INFORMATION memory;
            if (!VirtualQuery(reinterpret_cast<void*>(cursor),&memory,sizeof(memory)) ||
                memory.State!=MEM_COMMIT || (memory.Protect & (PAGE_GUARD|PAGE_NOACCESS))) return false;
            const size_t next=reinterpret_cast<size_t>(memory.BaseAddress)+memory.RegionSize;
            if (next<=cursor) return false;
            cursor=next;
        }
        return true;
    }

    bool DeckCaptureSpan(const void* data,size_t bytes)
    {
        return DeckReadBatch::current?DeckReadBatch::current->readable(data,bytes):ReadableSpan(data,bytes);
    }

    Faction* SafeBuildingFaction(Building* b)
    {
        if(!b || !ReadableSpan(b,sizeof(Building)) || b->isDestroyed()) return NULL;
        if(b->isDoor() || b->imADoor)
        {
            Building* parent=b->doorParentBuilding();
            if(!parent || parent==b || !ReadableSpan(parent,sizeof(Building)) || parent->isDestroyed() || parent->isDoor() || parent->imADoor)
                return NULL;
            return parent->getFaction();
        }
        return b->getFaction();
    }

    template<class T> bool ReadableArray(const DeckGeometryDiagnostics::Array<T>& array)
    {
        return DeckGeometryDiagnostics::Valid(array) && ReadableSpan(array.data,array.count*sizeof(T));
    }
    void GeometrySampleLog(const char* stage,size_t index,const DeckGeometryDiagnostics::Sample& sample,const Vector& offset)
    {
        if(!g_diagnostics) return;
        {
            std::ostringstream event;
            event << "NAV_DIAG_SURFACE task=" << g_seedTask->sequence << " stage=" << stage << " sample=" << index
                << " nearCount=" << sample.nearCount << " intersections=" << sample.intersections << " invalid=" << sample.invalid
                << " positiveYNormal=" << sample.positive << " negativeYNormal=" << sample.negative
                << " material0=" << sample.material0 << " material1=" << sample.material1 << " materialOther=" << sample.otherMaterial;
            const Vector query=TransientSeeds::NavigationPoint(g_seedTask->points[index],offset);
            event << " nativeQuery=(" << query.x << ',' << query.y << ',' << query.z << ") axes=XYZ_Y_UP";
            if(sample.intersections) event << " closestWorldY=" << offset.y+sample.height*10 << " gapWorld=" << sample.gap*10;
            Record(event.str());
        }
    }
    void InspectGeometry(const char* stage,hkGeometry* opaque,const NxVec3& nativeOffset,int firstTriangle=0)
    {
        using namespace DeckGeometryDiagnostics;
        SeedTaskContext* context=g_seedTask;
        if (!context || !context->diagnostic) return;
        if (!ReadableSpan(opaque,sizeof(Geometry))) { Record("NAV_DIAG_INPUT_UNREADABLE"); return; }
        const Geometry& geometry=*reinterpret_cast<const Geometry*>(opaque);
        if (!ReadableArray(geometry.vertices) || !ReadableArray(geometry.triangles))
        { Record("NAV_DIAG_INPUT_LAYOUT_REJECTED"); return; }
        std::ostringstream event;
        event << "NAV_DIAG_INPUT task=" << context->sequence << " stage=" << stage << " vertices=" << geometry.vertices.count
            << " triangles=" << geometry.triangles.count << " firstTriangle=" << firstTriangle
            << " offset=(" << nativeOffset.x << ',' << nativeOffset.y << ',' << nativeOffset.z << ')';
        Record(event.str());
        const Vector offset(nativeOffset.x,nativeOffset.y,nativeOffset.z);
        for(size_t i=0;i<context->points.size() && i<8;++i)
            GeometrySampleLog(stage,i,Scan(geometry,TransientSeeds::NavigationPoint(context->points[i],offset),firstTriangle),offset);
    }
    void InspectGeneratedMesh(SeedTaskContext& context)
    {
        using namespace DeckGeometryDiagnostics;
        if(!context.diagnostic) return;
        const Mesh* mesh=reinterpret_cast<const Mesh*>(context.task->mesh);
        if(!ReadableSpan(mesh,sizeof(Mesh)) || !ReadableArray(mesh->faces) ||
            !ReadableArray(mesh->edges) || !ReadableArray(mesh->vertices))
        { Record("NAV_DIAG_OUTPUT_NULL_OR_LAYOUT_REJECTED"); return; }
        std::ostringstream event;
        event << "NAV_DIAG_OUTPUT task=" << context.sequence << " faces=" << mesh->faces.count
            << " vertices=" << mesh->vertices.count << " edges=" << mesh->edges.count;
        Record(event.str());
        const Ogre::Vector3& o=context.task->offset;
        const Vector offset(o.x,o.y,o.z);
        for(size_t i=0;i<context.points.size() && i<8;++i)
            GeometrySampleLog("generated",i,Scan(*mesh,TransientSeeds::NavigationPoint(context.points[i],offset)),offset);
    }
    int BuildingMeshHook(const NxBounds3& bounds,hkGeometry* geometry,const NxVec3& offset)
    {
        int before=-1;
        try
        {
            InspectGeometry("terrain",geometry,offset);
            if(g_seedTask && g_seedTask->diagnostic && ReadableSpan(geometry,sizeof(DeckGeometryDiagnostics::Geometry)))
                before=reinterpret_cast<DeckGeometryDiagnostics::Geometry*>(geometry)->triangles.count;
        }
        catch(const std::exception& e) { Record(std::string("NAV_DIAG_ERROR: ")+e.what()); }
        const int result=g_buildingMeshOriginal(bounds,geometry,offset);
        try { InspectGeometry("buildings",geometry,offset,before<0?0:before); }
        catch(const std::exception& e) { Record(std::string("NAV_DIAG_ERROR: ")+e.what()); }
        return result;
    }
    struct ExteriorExtractionScope
    {
        SeedTaskContext& context;
        bool previous;
        explicit ExteriorExtractionScope(SeedTaskContext& c) : context(c),previous(c.extractingExterior)
        { c.extractingExterior=true; }
        ~ExteriorExtractionScope() { context.extractingExterior=previous; }
    };
    struct ExactPlatformShape
    {
        TargetKey target;
        const std::vector<TargetKey>* targets;
        explicit ExactPlatformShape(const TargetKey& t,const std::vector<TargetKey>* list=NULL) : target(t),targets(list) {}
        bool operator()(NxShape* shape) const
        {
            if(!ReadableSpan(shape,sizeof(void*))) return false;
            void* const* table=*reinterpret_cast<void* const* const*>(shape);
            if(!ReadableSpan(table,2*sizeof(void*)) || !table[1]) return false;
            // Both fingerprinted native exterior/interior collectors call
            // NxShape::getActor at vtable+8, then read actor.userData at +8.
            // Native userData is a hand, resolved through the global handle map.
            // Compare that entire handle instead of accepting nearby geometry.
            typedef void* (__fastcall *ActorGetter)(NxShape*);
            void* actor=reinterpret_cast<ActorGetter>(table[1])(shape);
            if(!ReadableSpan(actor,2*sizeof(void*))) return false;
            const hand* owner=*reinterpret_cast<const hand* const*>(reinterpret_cast<const char*>(actor)+8);
            if(!ReadableSpan(owner,sizeof(hand))) return false;
            const TargetKey ownerKey(*owner);
            if(targets && !targets->empty())
            {
                for(size_t i=0;i<targets->size();++i)
                    if((*targets)[i]==ownerKey) return true;
                return false;
            }
            return ownerKey==target;
        }
    };
    class TemporaryInteriorVolume
    {
        void* volume;
    public:
        explicit TemporaryInteriorVolume(const NativeDeckProbe::Api& api) : volume(NULL)
        {
            volume=api.construct(0xD35070,0x80);
        }
        ~TemporaryInteriorVolume()
        {
            if(volume)
            {
                NativeDeckProbe::ReferenceAccess access(volume);
                NativeReference::Release(access);
            }
        }
        hkaiPlaneVolume* get() const { return static_cast<hkaiPlaneVolume*>(volume); }
        hkGeometry* geometry() const { return reinterpret_cast<hkGeometry*>(static_cast<char*>(volume)+0x20); }
    private:
        TemporaryInteriorVolume(const TemporaryInteriorVolume&);
        TemporaryInteriorVolume& operator=(const TemporaryInteriorVolume&);
    };
    struct ExteriorTargetsScope
    {
        SeedTaskContext& context;
        bool previous;
        explicit ExteriorTargetsScope(SeedTaskContext& c) : context(c),previous(c.useExteriorTargets)
        { c.useExteriorTargets=true; }
        ~ExteriorTargetsScope() { context.useExteriorTargets=previous; }
    };
    int InteriorMeshHook(Building* building,hkGeometry* geometry,hkaiPlaneVolume* carver,const NxVec3& offset,unsigned int groups)
    {
        bool target=false;
        int before=-1;
        try
        {
            target=g_seedTask && g_seedTask->diagnostic && building && TargetKey(building->getHandle())==g_seedTask->target;
            if(target && ReadableSpan(geometry,sizeof(DeckGeometryDiagnostics::Geometry)))
                before=reinterpret_cast<DeckGeometryDiagnostics::Geometry*>(geometry)->triangles.count;
        }
        catch(const std::exception& e) { Record(std::string("NAV_DIAG_ERROR: ")+e.what()); }
        int result=0;
        const bool exterior=target && g_seedTask->independentExterior && !g_seedTask->extractingExterior;
        if(exterior)
        {
            ExteriorExtractionScope extracting(*g_seedTask);
            std::vector<TargetKey> interiorCollected;
            if(g_temporaryVolumeReady && g_seedTask->contentBuildings.size()>1 &&
                g_seedTask->contentHandles.size()==g_seedTask->contentBuildings.size())
            {
                using namespace DeckGeometryDiagnostics;
                Geometry* destGeo=reinterpret_cast<Geometry*>(geometry);
                if(!ReadableSpan(destGeo,sizeof(*destGeo)) || !ReadableArray(destGeo->vertices) ||
                    !ReadableArray(destGeo->triangles))
                    throw std::runtime_error("compound source geometry unreadable");
                const NativeDeckProbe::Api api(reinterpret_cast<intptr_t>(GetModuleHandleW(NULL)));
                NativeSeedAllocator allocator;
                for(size_t i=0;i<g_seedTask->contentBuildings.size();++i)
                {
                    Building* cb=g_seedTask->contentHandles[i].getBuilding();
                    if(!cb || cb!=g_seedTask->contentBuildings[i] || !ReadableSpan(cb,sizeof(Building)) ||
                        cb->isDestroyed() || !cb->isPhysical())
                        continue;
                    if(!cb->myInterior || !cb->hasInterior() || !ReadableSpan(cb->myInterior,0x168) ||
                        NativeDeckProbe::At<unsigned char>(cb->myInterior,0x2C))
                        continue;
                    TemporaryInteriorVolume volume(api),roomStorage(api);
                    if(g_interiorMeshOriginal(cb,roomStorage.geometry(),volume.get(),offset,0)!=0)
                        throw std::runtime_error("compound native enclosed geometry collector failed");
                    const Geometry& roomGeo=*reinterpret_cast<const Geometry*>(roomStorage.geometry());
                    if(!ReadableArray(roomGeo.vertices) || !ReadableArray(roomGeo.triangles) ||
                        !ContentGeometry::AppendGeometry(*destGeo,roomGeo,allocator))
                        throw std::runtime_error("compound interior geometry merge rejected");
                    interiorCollected.push_back(TargetKey(cb->getHandle()));
                    ++g_seedTask->interiorCount;
                    std::ostringstream mergeEv;
                    mergeEv<<"INDEPENDENT_DECK_COMPOUND_MERGE building="<<VehicleUID(cb)
                           <<" interiorTris="<<roomGeo.triangles.count<<" excludedFromExteriorPass=1";
                    Record(mergeEv.str());
                }
            }
            g_seedTask->exteriorTargets.clear();
            for(size_t i=0;i<g_seedTask->contentTargets.size();++i)
            {
                bool skip=false;
                for(size_t j=0;j<interiorCollected.size();++j)
                    if(g_seedTask->contentTargets[i]==interiorCollected[j]) { skip=true; break; }
                if(!skip) g_seedTask->exteriorTargets.push_back(g_seedTask->contentTargets[i]);
            }
            ExteriorTargetsScope exteriorScope(*g_seedTask);
            const Ogre::Aabb& box=g_seedTask->task->bounds;
            const Ogre::Vector3 minimum=box.mCenter-box.mHalfSize,maximum=box.mCenter+box.mHalfSize;
            __declspec(align(16)) float bounds[6]={minimum.x,minimum.y,minimum.z,maximum.x,maximum.y,maximum.z};
            // Reuse the native EXTERIOR classifier for host and non-interior children only;
            // buildings whose geometry came from g_interiorMeshOriginal are excluded to avoid duplicate coplanar triangles.
            result=g_buildingMeshOriginal(*reinterpret_cast<const NxBounds3*>(bounds),geometry,offset);
        }
        else result=g_interiorMeshOriginal(building,geometry,carver,offset,groups);
        if(target && g_seedTask->independentExterior && g_seedTask->extractingExterior && !exterior)
        {
            const int after=ReadableSpan(geometry,sizeof(DeckGeometryDiagnostics::Geometry))
                ?reinterpret_cast<DeckGeometryDiagnostics::Geometry*>(geometry)->triangles.count:-1;
            g_seedTask->interiorEvidence.observe(before,after,result);
        }
        try
        {
            if(target && before>=0)
            {
                std::ostringstream event;
                event << "NAV_DIAG_INTERIOR task=" << g_seedTask->sequence << " groups=" << groups << " result=" << result
                    <<" exteriorSource="<<exterior;
                Record(event.str());
                InspectGeometry(exterior?"independentExteriorAdded":"targetInteriorAdded",geometry,offset,before);
            }
        }
        catch(const std::exception& e) { Record(std::string("NAV_DIAG_ERROR: ")+e.what()); }
        return result;
    }
    int CollisionShapesHook(const NxBounds3& bounds,unsigned int groups)
    {
        int result=g_collisionShapesOriginal(bounds,groups);
        if(g_seedTask && g_seedTask->independentExterior && g_seedTask->extractingExterior)
        {
            NxShape** shapes=reinterpret_cast<NxShape**>(*g_nativeScratchSlot);
            if(result<0 || result>*g_nativeScratchCapacity || !ReadableSpan(shapes,result*sizeof(NxShape*)))
                throw std::runtime_error("independent exterior collision query rejected");
            const std::vector<TargetKey>& activeTargets=g_seedTask->useExteriorTargets?g_seedTask->exteriorTargets:g_seedTask->contentTargets;
            const int kept=IndependentGeneration::KeepOwned(shapes,result,ExactPlatformShape(g_seedTask->target,&activeTargets));
            if(kept<0) throw std::runtime_error("independent exterior shape isolation rejected");
            std::ostringstream event; event<<"INDEPENDENT_DECK_SHAPES candidates="<<result<<" retained="<<kept<<" groups="<<groups;
            Record(event.str()); result=kept;
        }
        else if(g_seedTask && !g_seedTask->independentExterior && !g_seedTask->excludeShipTargets.empty() &&
            g_nativeScratchSlot && g_nativeScratchCapacity)
        {
            try
            {
                NxShape** shapes=reinterpret_cast<NxShape**>(*g_nativeScratchSlot);
                if(result>0 && result<=*g_nativeScratchCapacity && ReadableSpan(shapes,result*sizeof(NxShape*)))
                {
                    const int kept=IndependentGeneration::ExcludeOwned(
                        shapes,result,ExactPlatformShape(g_seedTask->excludeShipTargets[0],&g_seedTask->excludeShipTargets));
                    if(kept>=0 && kept<result)
                    {
                        g_seedTask->shipFiltered=true;
                        const int removed=result-kept;
                        result=kept;
                        static DWORD s_lastExclLog=0;
                        const DWORD nowExcl=GetTickCount();
                        if(static_cast<DWORD>(nowExcl-s_lastExclLog)>=1000UL)
                        {
                            s_lastExclLog=nowExcl;
                            std::ostringstream event;
                            event<<"PUBLIC_NAV_SHIP_EXCLUDED removed="<<removed<<" remaining="<<kept<<" groups="<<groups;
                            Record(event.str());
                        }
                    }
                }
            }
            catch(...) {}
        }
        try
        {
            if(g_seedTask && g_seedTask->diagnostic && g_seedTask->collisionQueries++<12)
            {
                const float* box=reinterpret_cast<const float*>(&bounds);
                std::ostringstream event;
                event << "NAV_DIAG_COLLISION task=" << g_seedTask->sequence << " groups=" << groups << " count=" << result
                    << " min=(" << box[0] << ',' << box[1] << ',' << box[2] << ") max=(" << box[3] << ',' << box[4] << ',' << box[5] << ')';
                Record(event.str());
            }
        }
        catch(const std::exception& e) { Record(std::string("NAV_DIAG_ERROR: ")+e.what()); }
        return result;
    }
    void CarversHook(const NxBounds3& bounds,hkaiNavMeshGenerationSettings& settings,const NxVec3& offset)
    {
        g_carversOriginal(bounds,settings,offset);
        try
        {
            if(g_seedTask && g_seedTask->diagnostic)
            {
                // getInteriorCavers logs this count at settings+0xF8 in the
                // fingerprinted executable. Volumes are only counted, not edited.
                const int count=*reinterpret_cast<const int*>(reinterpret_cast<const char*>(&settings)+0xF8);
                std::ostringstream event;
                event << "NAV_DIAG_CARVERS task=" << g_seedTask->sequence << " count=" << count;
                Record(event.str());
            }
        }
        catch(const std::exception& e) { Record(std::string("NAV_DIAG_ERROR: ")+e.what()); }
    }

    int AdjacentSeedsHook(NavMeshGenerator* self, const ZoneMap* zone, const iVector2& direction)
    {
        const int result = g_adjacentSeedsOriginal(self,zone,direction);
        SeedTaskContext* context = g_seedTask;
        if (!context || context->generator != self || context->points.empty() || context->injected || !self->settings) return result;
        context->injected = true;
        try
        {
            std::vector<TransientSeeds::Point4> extra;
            for (size_t i=0;i<context->points.size();++i)
            {
                const Ogre::Vector3& o = context->task->offset;
                const Vector point = TransientSeeds::NavigationPoint(context->points[i],Vector(o.x,o.y,o.z));
                TransientSeeds::Point4 p = {{static_cast<float>(point.x),static_cast<float>(point.y),
                    static_cast<float>(point.z),0}};
                extra.push_back(p);
            }
            // Verified in this installation's generation and adjacent-seed code.
            // The byte fingerprints are checked BEFORE these hooks are installed.
            // This hook runs after terrain projection/default ground-seed setup,
            // and adds to their result rather than replacing the native seed map.
            TransientSeeds::NativeArray& seeds = *reinterpret_cast<TransientSeeds::NativeArray*>(
                reinterpret_cast<char*>(self->settings)+0xA0);
            NativeSeedAllocator allocator;
            const int before = seeds.count;
            const bool accepted = TransientSeeds::Append(seeds,extra,allocator);
            std::ostringstream event;
            event << "DECK_SEEDS_INJECTED accepted=" << accepted << " original=" << before
                << " added=" << extra.size() << " total=" << seeds.count;
            if (!context->points.empty()) event << " firstWorld=(" << context->points[0].x << ','
                << context->points[0].y << ',' << context->points[0].z << ')';
            if (!extra.empty()) event << " firstNative=(" << extra[0].values[0] << ',' << extra[0].values[1]
                << ',' << extra[0].values[2] << ") axes=XYZ_Y_UP";
            Record(event.str());
        }
        catch (const std::exception& e) { Record(std::string("DECK_SEEDS_ERROR: ")+e.what()); }
        return result;
    }

    #include "DeckInteriorOwnership.inc"

    void GenerateTaskHook(NavMeshGenerator* self, NavMeshGenerator::Task* task)
    {
        SeedTaskContext context;
        context.generator = self; context.task = task;
        try
        {
            if (task)
            {
                std::vector<Vector> published;
                Ogre::Aabb targetBounds;
                const bool valid=g_deckSeeds.snapshot(published,&context.target,&targetBounds);
                const Ogre::Aabb& b = task->bounds;
                const bool overlap=valid && TransientSeeds::InsideXZ(
                    Vector(b.mCenter.x,b.mCenter.y,b.mCenter.z),
                    Vector(targetBounds.mCenter.x,targetBounds.mCenter.y,targetBounds.mCenter.z),
                    Vector(b.mHalfSize.x+targetBounds.mHalfSize.x,0,b.mHalfSize.z+targetBounds.mHalfSize.z));
                context.diagnostic=g_diagnostics && g_geometryHooksReady && overlap;
                if(context.diagnostic) context.sequence=InterlockedIncrement(&g_geometryTaskSequence);
                if(AllowShipInPublicNavMesh())
                {
                    for (size_t i=0;i<published.size();++i)
                        if (TransientSeeds::InsideXZ(published[i],Vector(b.mCenter.x,b.mCenter.y,b.mCenter.z),
                                Vector(b.mHalfSize.x,b.mHalfSize.y,b.mHalfSize.z)))
                            context.points.push_back(published[i]);
                    g_deckSeeds.appendParked(context.points,Vector(b.mCenter.x,b.mCenter.y,b.mCenter.z),
                        Vector(b.mHalfSize.x,b.mHalfSize.y,b.mHalfSize.z));
                }
                else
                {
                    g_publicNavExclude.snapshot(context.excludeShipTargets);
                }
                if(context.diagnostic)
                {
                    std::ostringstream event;
                    event << "NAV_DIAG_TASK task=" << context.sequence << " type=" << (task->flags&7)
                        << " target=" << context.target.values[3] << ':' << context.target.values[4]
                        << " taskCenter=" << b.mCenter << " taskHalf=" << b.mHalfSize
                        << " targetCenter=" << targetBounds.mCenter << " targetHalf=" << targetBounds.mHalfSize
                        << " offset=" << task->offset << " referencePoints=" << context.points.size();
                    Record(event.str());
                    for(size_t i=0;i<context.points.size() && i<8;++i)
                    {
                        const Vector& p=context.points[i];
                        std::ostringstream pointEvent;
                        pointEvent << "NAV_DIAG_REFERENCE task=" << context.sequence << " sample=" << i
                            << " world=(" << p.x << ',' << p.y << ',' << p.z << ") insideTaskY="
                            << (fabs(p.y-b.mCenter.y)<=b.mHalfSize.y);
                        Record(pointEvent.str());
                    }
                }
            }
        }
        catch (const std::exception& e) { context.points.clear(); Record(std::string("DECK_SEEDS_SNAPSHOT_ERROR: ")+e.what()); }
        SeedTaskScope scope(context);
        ZoneMap* const zone=task?task->zone:NULL;
        const bool splice=task && (task->flags&7)==NavMeshGenerator::GENERATE_SPLICE;
        g_generateTaskOriginal(self,task);
        if(zone) g_originJobs.finish(zone,splice,context);
        try { InspectGeneratedMesh(context); }
        catch(const std::exception& e) { Record(std::string("NAV_DIAG_ERROR: ")+e.what()); }
        if (task && (task->flags&7)==NavMeshGenerator::GENERATE_ZONE && !context.points.empty() && !context.injected)
            Record("DECK_SEEDS_NOT_INJECTED: full exterior task did not reach seed collection.");
    }


    typedef intptr_t (__fastcall *GenerateKernel)(hkaiNavMeshGenerationSettings*,hkGeometry*,hkaiNavMesh*,void*);
    GenerateKernel g_generateKernelOriginal=NULL;
    intptr_t GenerateKernelHook(hkaiNavMeshGenerationSettings* settings,hkGeometry* geometry,hkaiNavMesh* mesh,void* extra)
    {
        SeedTaskContext* context=g_seedTask;
        if(!context || !context->independentExterior || !context->task ||
            context->task->mesh!=mesh || context->generator->settings!=settings)
        {
            if(context && context->task && context->generator && context->generator->settings==settings &&
               !context->independentExterior && !context->injected)
            {
                std::vector<Vector> stairPts;
                std::vector<VehicleStairTower::BoxPart> stairSlabs;
                if(g_stairNavSeeds.matchAndCopy(context->task->bounds, stairPts, stairSlabs))
                {
                    const Ogre::Vector3& o=context->task->offset;
                    unsigned int taggedCount=0;
                    if(!stairSlabs.empty() && geometry && ReadableSpan(geometry,sizeof(DeckGeometryDiagnostics::Geometry)))
                    {
                        const DeckGeometryDiagnostics::Geometry& g=*reinterpret_cast<const DeckGeometryDiagnostics::Geometry*>(geometry);
                        if(DeckGeometryDiagnostics::Valid(g.vertices) && DeckGeometryDiagnostics::Valid(g.triangles) &&
                            ReadableSpan(g.vertices.data,static_cast<size_t>(g.vertices.count)*sizeof(TransientSeeds::Point4)) &&
                            ReadableSpan(g.triangles.data,static_cast<size_t>(g.triangles.count)*sizeof(DeckGeometryDiagnostics::Triangle)))
                        {
                            DeckGeometryDiagnostics::Triangle* tris=const_cast<DeckGeometryDiagnostics::Triangle*>(g.triangles.data);
                            const Vector off(o.x,o.y,o.z);
                            for(int ti=0;ti<g.triangles.count;++ti)
                            {
                                DeckGeometryDiagnostics::Triangle& t=tris[ti];
                                if(t.a<0 || t.a>=g.vertices.count || t.b<0 || t.b>=g.vertices.count || t.c<0 || t.c>=g.vertices.count)
                                    continue;
                                const Vector va=DeckGeometryDiagnostics::Position(g.vertices.data[t.a])*10.0+off;
                                const Vector vb=DeckGeometryDiagnostics::Position(g.vertices.data[t.b])*10.0+off;
                                const Vector vc=DeckGeometryDiagnostics::Position(g.vertices.data[t.c])*10.0+off;
                                if(VehicleStairTower::TriangleBelongsToSlabs(stairSlabs,va,vb,vc,2.5))
                                {
                                    t.material=1;
                                    ++taggedCount;
                                }
                            }
                        }
                    }
                    std::vector<TransientSeeds::Point4> extraSeeds;
                    for(size_t i=0;i<stairPts.size();++i)
                    {
                        const Vector p=TransientSeeds::NavigationPoint(stairPts[i],Vector(o.x,o.y,o.z));
                        TransientSeeds::Point4 pt={{static_cast<float>(p.x),static_cast<float>(p.y),static_cast<float>(p.z),0}};
                        extraSeeds.push_back(pt);
                    }
                    TransientSeeds::NativeArray& array=*reinterpret_cast<TransientSeeds::NativeArray*>(reinterpret_cast<char*>(settings)+0xA0);
                    NativeSeedAllocator allocator;
                    if(TransientSeeds::Append(array,extraSeeds,allocator))
                    {
                        context->injected=true;
                        std::ostringstream sev; sev<<"VEHICLE_STAIR_SEEDS injected="<<extraSeeds.size()<<" material1="<<taggedCount;
                        Record(sev.str());
                    }
                }
            }
            return g_generateKernelOriginal(settings,geometry,mesh,extra);
        }
        if(!context->injected)
        {
            std::vector<TransientSeeds::Point4> seeds;
            const Ogre::Vector3& o=context->task->offset;
            for(size_t i=0;i<context->points.size();++i)
            {
                const Vector p=TransientSeeds::NavigationPoint(context->points[i],Vector(o.x,o.y,o.z));
                TransientSeeds::Point4 point={{static_cast<float>(p.x),static_cast<float>(p.y),static_cast<float>(p.z),0}};
                seeds.push_back(point);
            }
            TransientSeeds::NativeArray& array=*reinterpret_cast<TransientSeeds::NativeArray*>(reinterpret_cast<char*>(settings)+0xA0);
            NativeSeedAllocator allocator;
            if(!TransientSeeds::Append(array,seeds,allocator)) throw std::runtime_error("independent physical seed append failed");
            context->injected=true;
        }
        // The wrapper is an interior task for building-only bounds/ownership.
        // Its automatically added interior volume must not cut away an exterior
        // deck (an empty plane volume can contain the whole input). Hide the
        // carving array for this synchronous call, restoring references before
        // native revertSettings runs. This never affects normal generation.
        IndependentGeneration::Array& carvers=*reinterpret_cast<IndependentGeneration::Array*>(reinterpret_cast<char*>(settings)+0xF0);
        if(!IndependentGeneration::Valid(carvers)) throw std::runtime_error("independent carver array rejected");
        std::ostringstream event; event<<"INDEPENDENT_DECK_KERNEL physicalSeeds="<<context->points.size()
            <<" hiddenInteriorCarvers="<<carvers.count; Record(event.str());
        IndependentGeneration::WithoutCarvers noCarvers(carvers);
        return g_generateKernelOriginal(settings,geometry,mesh,extra);
    }

    // Release the producer's reference. The persistent character world can
    // still own this mesh through its instance and mediator after this scope.
    // Calling the scalar destructor bypasses those references and clears live
    // arrays: the confirmed 0.0.25 crash during the later main-thread query.
    struct TemporaryGeneratedMesh
    {
        NavMeshGenerator::Task& task;
        explicit TemporaryGeneratedMesh(NavMeshGenerator::Task& t) : task(t) {}
        ~TemporaryGeneratedMesh()
        {
            if(!task.mesh) return;
            NativeDeckProbe::ReferenceAccess mesh(task.mesh); task.mesh=NULL;
            const NativeReference::Result result=NativeReference::Release(mesh);
            try
            {
                std::ostringstream event; event<<"INDEPENDENT_DECK_MESH_RELEASE before="<<(result.before&0xFFFFU)
                    <<" after="<<(result.after&0xFFFFU)<<" deleted="<<(result.status==NativeReference::DELETED)
                    <<" status="<<result.status; Record(event.str());
            }
            catch(const std::exception&) {} // Never throw while unwinding generation.
        }
    };
    struct BorrowedTaskHandle
    {
        NavMeshGenerator::Task& task;
        hand value;
        hand* original;
        unsigned int count, capacity;
        BorrowedTaskHandle(NavMeshGenerator::Task& t,const hand& h) : task(t),value(h),
            original(t.buildings.stuff),count(t.buildings.count),capacity(t.buildings.maxSize)
        { task.buildings.stuff=&value; task.buildings.count=task.buildings.maxSize=1; }
        ~BorrowedTaskHandle()
        { task.buildings.stuff=original; task.buildings.count=count; task.buildings.maxSize=capacity; }
    };
    struct IndependentWorkerScope
    {
        NavMeshGenerator* generator;
        NavMeshGenerator::Task* previous;
        bool busy;
        IndependentWorkerScope(NavMeshGenerator* g,NavMeshGenerator::Task* task) : generator(g),previous(g->current),busy(g->doingStuff)
        { g->current=task; g->doingStuff=true; }
        ~IndependentWorkerScope() { generator->current=previous; generator->doingStuff=busy; }
    };
    static_assert(sizeof(NavMeshGenerator::Task)==0x68 && offsetof(NavMeshGenerator::Task,flags)==0x58,"verified native temporary task layout");
    struct ResetFailedGeneration
    {
        NavMeshGenerator* generator;
        bool completed;
        explicit ResetFailedGeneration(NavMeshGenerator* g) : generator(g),completed(false) {}
        ~ResetFailedGeneration() { if(!completed) generator->revertSettings(); }
    };
    bool GeneratorUpdateHook(NavMeshGenerator* self)
    {
        const bool original=g_generatorUpdateOriginal(self);
        boost::shared_ptr<IndependentWork> work;
        {
            CriticalGuard lock(g_independent.mutex);
            if(g_independent.work && g_independent.work->state==1 && !g_independent.work->cancelled &&
                g_independent.work->owner==self->navmesh && !self->current)
            { work=g_independent.work; work->state=2; }
        }
        if(!work) return original;
        const DWORD started=GetTickCount();
        try
        {
            work->phase="settings";
            if(!self->settings) throw std::runtime_error("native generation settings unavailable");
            work->phase="target";
            Building* b=work->target.getBuilding();
            if(!b || b->isDestroyed() || !b->isPhysical() || (b->pos-work->position).squaredLength()>0.0001f)
                throw std::runtime_error("platform changed before independent generation");
            const Ogre::Aabb bounds=b->getAABB();
            if(!ValidBounds(bounds)) throw std::runtime_error("invalid platform bounds");
            // Same native worker and settings as regular generation, after the
            // original update boundary. This task never enters queue/done, calls
            // stitch/setup/createInstance, or publishes navigation to the world.
            NavMeshGenerator::Task task;
            task.zone=ou->zoneMgr->getZoneMap(b->pos);
            if(!task.zone) throw std::runtime_error("platform zone unavailable");
            Ogre::Aabb taskBounds=bounds;
            if(!work->contentBoxes.empty())
            {
                const VehicleCollision::Box combined=ContentGeometry::Bounds(work->contentBoxes);
                taskBounds=Ogre::Aabb(
                    Ogre::Vector3(static_cast<float>(combined.center.x),static_cast<float>(combined.center.y),static_cast<float>(combined.center.z)),
                    Ogre::Vector3(static_cast<float>(combined.half.x),static_cast<float>(combined.half.y),static_cast<float>(combined.half.z)));
            }
            taskBounds.mCenter.y+=25.0f; taskBounds.mHalfSize.y+=35.0f; // -10..+60 world headroom for Havok extrusion/linking
            task.bounds=taskBounds; task.offset=taskBounds.mCenter-taskBounds.mHalfSize;
            task.flags=NavMeshGenerator::GENERATE_INTERIOR; task.hash=0;
            task.mesh=NULL; task.output=NULL; task.next=NULL;
            BorrowedTaskHandle borrowed(task,work->target);
            IndependentWorkerScope nativeBusy(self,&task);
            // updateBT frees scratch as soon as its queue becomes empty, even
            // after a successful sync. Provision an idle job's scratch with the
            // EXACT native new[]/delete[] used by updateBT/getCollisionShapes.
            // The helper also handles native reallocation of the published slot.
            work->phase="scratch";
            NativeCollisionScratchAllocator allocator;
            NavigationScratch::Scope<NativeCollisionScratchAllocator> scratch(*g_nativeScratchSlot,*g_nativeScratchCapacity,allocator);
            if(!scratch.ready()) throw std::runtime_error("independent collision scratch allocation or capacity rejected");
            work->scratchCreated=scratch.created();
            std::ostringstream scratchEvent; scratchEvent<<"INDEPENDENT_DECK_SCRATCH created="<<scratch.created()
                <<" capacity="<<*g_nativeScratchCapacity; Record(scratchEvent.str());
            TemporaryGeneratedMesh cleanup(task);
            SeedTaskContext shadow;
            shadow.generator=self; shadow.task=&task; shadow.diagnostic=true; shadow.independentExterior=true;
            shadow.target=TargetKey(work->target); shadow.sequence=InterlockedIncrement(&g_geometryTaskSequence);
            shadow.contentTargets=work->contentTargets;
            shadow.contentBuildings=work->contentBuildings;
            shadow.contentHandles=work->contentHandles;
            for(size_t i=0;i<work->samples.size();++i)
                shadow.points.push_back(work->samples[i]+Vector(work->position.x,work->position.y,work->position.z));
            for(size_t i=0;i<work->extraSeeds.size() && shadow.points.size()<4096;++i)
                shadow.points.push_back(work->extraSeeds[i]+Vector(work->position.x,work->position.y,work->position.z));
            SeedTaskScope scope(shadow); // Keep exterior seed hooks out of this job.
            work->phase="generation";
            Record("INDEPENDENT_DECK_WORKER: generating unregistered exterior deck; exact-root shapes, native exterior classification, physical seeds, interior carvers hidden only for temporary generation");
            ResetFailedGeneration resetOnFailure(self);
            g_generateTaskOriginal(self,&task);
            resetOnFailure.completed=true; // Native normal return already resets settings.
            work->interiorCount=shadow.interiorCount;
            InspectGeneratedMesh(shadow);
            if(!task.mesh || task.output) throw std::runtime_error("unexpected independent generation output");
            work->phase="arrays";
            const DeckGeometryDiagnostics::Mesh* native=reinterpret_cast<const DeckGeometryDiagnostics::Mesh*>(task.mesh);
            if(!ReadableSpan(native,sizeof(*native)) || !DeckGeometryDiagnostics::Valid(native->vertices) ||
                !DeckGeometryDiagnostics::Valid(native->faces) || !DeckGeometryDiagnostics::Valid(native->edges) ||
                native->vertices.count>131072 || native->faces.count>65536 || native->edges.count>524288 ||
                !ReadableSpan(native->vertices.data,native->vertices.count*sizeof(TransientSeeds::Point4)) ||
                !ReadableSpan(native->faces.data,native->faces.count*sizeof(DeckGeometryDiagnostics::Face)) ||
                !ReadableSpan(native->edges.data,native->edges.count*sizeof(DeckGeometryDiagnostics::Edge)))
                throw std::runtime_error("independent native mesh arrays rejected");
            std::ostringstream meshEvent; meshEvent<<"INDEPENDENT_DECK_MESH vertices="<<native->vertices.count
                <<" faces="<<native->faces.count<<" edges="<<native->edges.count; Record(meshEvent.str());
            const IndependentDeck::PruneMetrics stairPrune=IndependentDeck::PruneSteepSidePortals(*const_cast<DeckGeometryDiagnostics::Mesh*>(native));
            if(stairPrune.candidates || stairPrune.pruned)
            {
                std::ostringstream pruneEvent; pruneEvent<<"INDEPENDENT_DECK_STAIR_PRUNE candidates="<<stairPrune.candidates
                    <<" pruned="<<stairPrune.pruned; Record(pruneEvent.str());
            }
            const Ogre::Vector3 offset=task.offset-work->position;
            const Vector localOrigin(offset.x,offset.y,offset.z);
            if(g_diagnostics)
            {
                std::ostringstream raw;
                const bool fullSnapshot=IndependentDeck::Snapshot(*native,localOrigin,raw);
                work->rawSnapshot=raw.str();
                Record(fullSnapshot?"INDEPENDENT_DECK_RAW: complete native arrays captured before parser":"INDEPENDENT_DECK_RAW: bounded native snapshot truncated; full counts in export");
            }
            work->phase="geometry";
            std::string reason;
            if(!IndependentDeck::CopyGeometry(*native,localOrigin,work->mesh,&reason))
                throw std::runtime_error(reason);
            work->phase="topology";
            IndependentDeck::Mesh verified;
            const bool topology=IndependentDeck::Copy(*native,localOrigin,verified,&reason,&work->links);
            if(topology) work->mesh.polygons.swap(verified.polygons);
            else work->error=reason;
            std::ostringstream topologyEvent;
            topologyEvent<<"INDEPENDENT_DECK_TOPOLOGY accepted="<<topology<<" directedLinks="<<work->links.directedLinks
                <<" splitVertexLinks="<<work->links.splitVertexLinks<<" maxHorizontalGap="<<work->links.maxHorizontalGap
                <<" maxVerticalGap="<<work->links.maxVerticalGap<<" reason=\""<<reason<<'"'; Record(topologyEvent.str());
            if(topology) work->phase="coverage";
            work->result=IndependentDeck::Analyse(work->mesh,work->samples,topology);
            if(!work->result.valid) throw std::runtime_error("empty or invalid independent navigation");
            const size_t relocated=IndependentDeck::ResampleOccupied(work->mesh,work->probeObstacles,work->samples,work->result,work->skyDeck);
            if(relocated)
            {
                const size_t before=work->result.covered;
                work->result=IndependentDeck::Analyse(work->mesh,work->samples,topology);
                std::ostringstream e;e<<"DECK_PROBES_RELOCATED count="<<relocated<<" before="<<before
                    <<" after="<<work->result.covered<<" components="<<work->result.components;Record(e.str());
            }
            if(!work->result.complete() && work->result.valid && work->result.topologyVerified && !work->probeObstacles.empty())
            {
                const size_t beforeSamples=work->samples.size();
                const size_t beforeComponents=work->result.components;
                size_t primaryFaces=0; int primaryGroup=-1;
                const size_t dropped=IndependentDeck::PruneBuildingPartitionedProbes(
                    work->mesh,work->probeObstacles,work->samples,&work->cells,work->result,&primaryFaces,&primaryGroup);
                if(dropped)
                {
                    work->result=IndependentDeck::Analyse(work->mesh,work->samples,topology);
                    std::ostringstream e;
                    e<<"DECK_PROBES_FILTERED_BY_BUILDINGS kept="<<work->samples.size()<<" dropped="<<dropped
                     <<" beforeSamples="<<beforeSamples<<" beforeComponents="<<beforeComponents
                     <<" afterComponents="<<work->result.components<<" primaryGroup="<<primaryGroup
                     <<" primaryFaces="<<primaryFaces<<'/'<<work->mesh.polygons.size();
                    Record(e.str());
                }
            }
            work->childSeedsCovered=0;
            work->childSeedsConnected=0;
            if(work->result.complete() && !work->extraSeeds.empty() && !work->result.faces.empty() && work->result.faces[0]>=0)
            {
                const size_t polyCount=work->mesh.polygons.size();
                std::vector<unsigned char> reachable(polyCount,0);
                std::queue<int> visit;
                const int rootFace=work->result.faces[0];
                if(static_cast<size_t>(rootFace)<polyCount)
                {
                    reachable[rootFace]=1;
                    visit.push(rootFace);
                }
                while(!visit.empty())
                {
                    const int f=visit.front(); visit.pop();
                    const std::vector<int>& next=work->mesh.polygons[f].neighbours;
                    for(size_t ni=0;ni<next.size();++ni)
                    {
                        const int n=next[ni];
                        if(n>=0 && static_cast<size_t>(n)<polyCount && !reachable[n])
                        {
                            reachable[n]=1;
                            visit.push(n);
                        }
                    }
                }
                for(size_t si=0;si<work->extraSeeds.size();++si)
                {
                    const int sf=IndependentDeck::Locate(work->mesh,work->extraSeeds[si]);
                    if(sf>=0 && static_cast<size_t>(sf)<polyCount)
                    {
                        ++work->childSeedsCovered;
                        if(reachable[sf]) ++work->childSeedsConnected;
                    }
                }
            }
            if(g_diagnostics)
            {
                for(size_t i=0;i<work->samples.size();++i)
                {
                    const Vector& p=work->samples[i];
                    std::ostringstream event; event<<"INDEPENDENT_DECK_POINT cell="<<work->cells[i]
                        <<" local=("<<p.x<<','<<p.y<<','<<p.z<<") face="<<work->result.faces[i]<<" component="<<work->result.groups[i];
                    Record(event.str());
                }
            }
            if(work->probe.requested)
            {
                if(!work->result.complete()) { work->probe.phase="preflight"; work->probe.error="independent coverage/connectivity prerequisite failed"; }
                else
                {
                    Record("DECK_PROBE_BEGIN: private native queries with aligned vector output");
                    NativeDeckProbe::Run(NativeDeckProbe::Api(reinterpret_cast<intptr_t>(GetModuleHandleW(NULL))),
                        task.mesh,localOrigin,work->mesh,work->samples,work->probe);
                    Record("DECK_PROBE_FINISHED: stage results ready");
                }
                if(work->deckModeRequested && work->probe.queriesComplete())
                {
                    work->phase="character-private-world";
                    Record("DECK_CHARACTER_PREPARING: creating retained private world after one-shot probe");
                    const Vector actualOrigin=localOrigin+Vector(work->position.x,work->position.y,work->position.z);
                    work->characterDeck.reset(new NativeDeckCharacter::Context(reinterpret_cast<intptr_t>(GetModuleHandleW(NULL)),
                        task.mesh,actualOrigin,work->target,Vector(work->position.x,work->position.y,work->position.z),work->rotation,hand()));
                    work->characterDeck->shared->workBounds.build(work->mesh,localOrigin);
                    if(work->result.topologyVerified)
                    {
                        IndependentDeck::ComputeFaceComponents(work->mesh,work->characterDeck->shared->faceComponents);
                        const std::vector<int>& fc=work->characterDeck->shared->faceComponents;
                        if(!fc.empty())
                        {
                            std::vector<size_t> compCounts;
                            int bestComp=-1;
                            size_t bestCount=0;
                            for(size_t fi=0;fi<fc.size();++fi)
                            {
                                const int comp=fc[fi];
                                if(comp<0) continue;
                                if(static_cast<size_t>(comp)>=compCounts.size()) compCounts.resize(static_cast<size_t>(comp)+1,0);
                                const size_t count=++compCounts[static_cast<size_t>(comp)];
                                if(count>bestCount) { bestCount=count; bestComp=comp; }
                            }
                            work->characterDeck->shared->primaryComponent=bestComp;
                        }
                    }
                    work->characterDeck->interiorEvidence=shadow.interiorEvidence;
                    work->characterDeck->interiorIdentity=b->myInterior;
                    std::ostringstream interiorEvent; interiorEvent<<"DECK_INTERIOR_EVIDENCE present="<<(b->myInterior!=NULL)
                        <<" calls="<<shadow.interiorEvidence.calls<<" triangles="<<shadow.interiorEvidence.triangles
                        <<" valid="<<shadow.interiorEvidence.valid<<" emptyVerified="<<shadow.interiorEvidence.empty(); Record(interiorEvent.str());
                    {
                        NativeDeckCharacter::Scope privateQueries(*work->characterDeck);
                        const Vector point=work->samples.front()+Vector(work->position.x,work->position.y,work->position.z);
                        NativeDeckProbe::Buffer<16> nativePoint;
                        NativeDeckProbe::At<TransientSeeds::Point4>(nativePoint.data,0)=NativeDeckProbe::Point(point*0.1);
                        if(!NativeAlignedStorage::Aligned16(nativePoint.data)) throw std::runtime_error("private proxy vector alignment rejected");
                        unsigned int key=~0U;
                        NavMesh* proxy=work->characterDeck->proxy;
                        if(proxy->projectToNavMesh(*reinterpret_cast<hkVector4f*>(nativePoint.data),key,0.5f)!=1 ||
                            key==~0U || !proxy->validateFaceKey(key)) throw std::runtime_error("private character proxy projection rejected");
                        EdgeCache cache;
                        const int cacheResult=proxy->fillEdgeCache(key,*reinterpret_cast<hkVector4f*>(nativePoint.data),0.25f,cache);
                        if(cacheResult<0 || cache.edges.m_size<0 || cache.edges.m_size>4096)
                            throw std::runtime_error("private character proxy edge cache rejected");
                        std::ostringstream proxyEvent; proxyEvent<<"DECK_CHARACTER_PROXY_TEST face="<<key<<" cacheResult="<<cacheResult
                            <<" boundaryEdges="<<cache.edges.m_size<<" faceComponents="<<work->characterDeck->shared->faceComponents.size()
                            <<" originalWorldUnchanged=1"; Record(proxyEvent.str());
                    }
                    std::vector<Vector> worldSamples;
                    for(size_t i=0;i<work->samples.size();++i)
                        worldSamples.push_back(work->samples[i]+Vector(work->position.x,work->position.y,work->position.z));
                    NativeDeckCharacter::LiveShiftPreflight(*work->characterDeck,worldSamples);
                    NativeDeckCharacter::LiveRigidPreflight(*work->characterDeck,worldSamples);
                    Record("DECK_CHARACTER_PREPARED: retained private native mesh/world; original generated-mesh reference will be released; actual world unmodified");
                }
                const DeckProbe::Result& p=work->probe;
                std::ostringstream probeEvent;
                probeEvent<<"DECK_PROBE_RESULT phase="<<p.phase<<" staticPaths="<<p.staticPaths
                    <<" translatedQueries="<<p.translatedQueries<<" restoredQueries="<<p.restoredQueries
                    <<" attempted="<<p.staticAttempted<<'/'<<p.translationAttempted<<'/'<<p.restorationAttempted
                    <<" hits="<<p.staticHits<<'/'<<p.translatedHits<<'/'<<p.restoredHits<<" oldPositionHits="<<p.oldPositionHits
                    <<" characterAttached="<<p.characterAttached<<" actualWorldChanged=0 error=\""<<p.error<<'"'; Record(probeEvent.str());
                if(g_diagnostics)
                {
                    const std::vector<DeckProbe::Route>* stages[]={&p.before,&p.after,&p.restored};
                    for(int stage=0;stage<3;++stage) for(size_t i=0;i<stages[stage]->size();++i)
                    {
                        const DeckProbe::Route& r=(*stages[stage])[i];
                        std::ostringstream pathEvent;
                        pathEvent<<"DECK_PROBE_PATH stage="<<stage<<" start="<<r.start<<" goal="<<r.goal
                            <<" status="<<r.status<<" valid="<<r.valid<<" points="<<r.points.size()
                            <<" corridorEdges="<<r.corridorEdges<<" pointFlags="<<r.pointFlags
                            <<" startKey="<<r.startKey<<" goalKey="<<r.goalKey<<" failure="<<r.failure;
                        Record(pathEvent.str());
                    }
                }
            }
        }
        catch(const std::exception& e) { work->error=e.what(); }
        work->duration=GetTickCount()-started;
        if(work->error.empty()) work->phase="complete";
        std::ostringstream event;
        event<<"INDEPENDENT_DECK_RESULT complete="<<work->result.complete()<<" samples="<<work->samples.size()
            <<" covered="<<work->result.covered<<" components="<<work->result.components
            <<" polygons="<<work->mesh.polygons.size()<<" milliseconds="<<work->duration
            <<" topologyVerified="<<work->result.topologyVerified
            <<" insertedIntoWorld=0 phase="<<work->phase<<" scratchCreated="<<work->scratchCreated
            <<" scratchPresentAfter="<<(*g_nativeScratchSlot!=NULL)<<" error=\""<<work->error<<'"';
        Record(event.str());
        {
            CriticalGuard lock(g_independent.mutex);
            work->state=3; // Release/publish only after mesh cleanup has completed.
        }
        return true;
    }


    void SetText(MyGUI::TextBox* widget, const std::wstring& text)
    {
        if(widget && widget==g_status) g_driveNotice=text;
        const std::map<MyGUI::TextBox*,DashboardFace>::iterator face=g_dashboardFaces.find(widget);
        if(face!=g_dashboardFaces.end()) widget=face->second.label;
        if (widget && widget->getCaption().asWStr() != text)
            widget->setCaption(MyGUI::UString(text));
    }

    void Status(const wchar_t* caption, const std::string& event)
    {
        SetText(g_status, caption);
        Record(event);
    }

    std::string CharacterLogName(Character* c)
    {
        std::string name=c?c->getName():"unloaded";
        for(size_t i=0;i<name.size();++i)
            if(name[i]=='\r' || name[i]=='\n' || name[i]=='\"') name[i]=' ';
        return name;
    }

    std::wstring CharacterCaption(Character* c,const hand& h)
    {
        std::wstring name=c?MyGUI::UString(CharacterLogName(c)).asWStr():L"未加载人物";
        // MyGUI treats # as the start of a colour tag.
        std::wstring escaped;
        for(size_t i=0;i<name.size();++i) { escaped+=name[i]; if(name[i]==L'#') escaped+=L'#'; }
        std::wostringstream text; text<<escaped<<L" ["<<h.index<<L"]"; return text.str();
    }

    void ReportException(const std::exception& error)
    {
        ErrorLog(error.what());
        Status(L"操作未完成，请把窗口提示反馈给我。", std::string("EXCEPTION: ") + error.what());
    }

    bool WorldLive()
    {
        return ou && ou->initialized && ou->player && ou->player->getFaction();
    }

    bool InGame()
    {
        return WorldLive() && !ou->isLoadingFromASaveGame();
    }

    bool Ready()
    {
        static bool s_loggedBuildModeReject = false;
        if (!InGame()) { s_loggedBuildModeReject = false; Status(L"请先载入测试存档。", "Rejected: game not ready."); return false; }
        if (ou->player->isBuildMode() || (ou->player->levelEditor && ou->player->levelEditor->levelEditModeOn))
        {
            SetText(g_status, L"请退出建造和编辑模式，再使用控制面板。");
            if (!s_loggedBuildModeReject)
            {
                s_loggedBuildModeReject = true;
                Record("Rejected: build/editor mode.");
            }
            return false;
        }
        s_loggedBuildModeReject = false;
        return true;
    }


    void ClearPassengers()
    {
        g_observingPassengers = false;
        g_passengers.clear();
        g_passengerReview=PassengerTransfer::Review();
        g_rosterRefresh = 1;
        g_navigationMissing = g_lastDropped = 0;
        g_deckNavWait = g_nextDeckProbe = 0;
        g_deckNavReady = false;
        g_seedZonePending = false;
        SetText(g_passengerStatus, L"平台乘员：自动识别自有人物，无需选中。");
    }

    std::vector<hand> LoadedPlayerCharacters()
    {
        std::vector<hand> candidates;
        std::map<TargetKey, bool> seen;
        const lektor<Platoon*>* platoons = ou->player->getFaction()->getActivePlatoons();
        if (platoons) for (unsigned int i = 0; i < platoons->size(); ++i)
        {
            Platoon* platoon = (*platoons)[i];
            ActivePlatoon* active = platoon ? platoon->getActivePlatoon() : NULL;
            const lektor<RootObject*>* members = active ? active->getThings() : NULL;
            if (!members) continue;
            for (unsigned int j = 0; j < members->size(); ++j)
            {
                RootObject* member = (*members)[j];
                if (!member) continue;
                const hand h = member->getHandle();
                if (seen.insert(std::make_pair(TargetKey(h),true)).second) candidates.push_back(h);
            }
        }
        return candidates;
    }

    void CapturePassengers(const SpatialState& state, bool capture = true)
    {
        if (capture) ClearPassengers();
        std::vector<Passenger> found;
        const std::vector<hand> candidates=LoadedPlayerCharacters();
        for (size_t i = 0; i < candidates.size(); ++i)
        {
            Character* c = candidates[i].getCharacter();
            if (!c) continue;
            CharMovement* movement = c->getMovement();
            if (!movement) continue;
            const Ogre::Vector3 p = movement->getPosition();
            const Ogre::Vector3 relative = p - state.bounds.mCenter;
            if (fabs(relative.x) > state.bounds.mHalfSize.x + 5 ||
                p.y < state.bounds.mCenter.y - state.bounds.mHalfSize.y - 5 ||
                p.y > state.bounds.mCenter.y + state.bounds.mHalfSize.y + 200.0f ||
                fabs(relative.z) > state.bounds.mHalfSize.z + 5) continue;
            const hand support = movement->isStandingOnSomething();
            const physHit trace = movement->getLastGroundTraceResultMT();
            Building* host = g_target.getBuilding();
            const bool supportMatches = IsDeckHostOrChild(host, support);
            const bool traceMatches = trace.hit && !trace._traceWasAborted && IsDeckHostOrChild(host, trace.hitObject);
            const bool eligible = PassengerTransfer::Eligible(c->getFaction() == ou->player->getFaction(),
                supportMatches || traceMatches, c->isDead(), c->isBeingCarried(), c->isRagdoll());
            std::ostringstream event;
            event << "PASSENGER_CANDIDATE character=" << c->getHandle().index << ':' << c->getHandle().serial
                << " name=\"" << CharacterLogName(c) << '\"'
                << " support=" << support.index << ':' << support.serial
                << " groundHit=" << trace.hitObject.index << ':' << trace.hitObject.serial
                << " traceHit=" << trace.hit << " traceAborted=" << trace._traceWasAborted
                << " position=" << p << " eligible=" << eligible
                << " moving=" << movement->isCurrentlyMoving() << " speed=" << movement->getCurrentSpeed()
                << " motion=" << movement->getCurrentMotion() << " officiallyStopped=" << movement->officiallyStopped
                << " cachedPathDestination=" << movement->pathDestination;
            if (capture) Record(event.str());
            if (!eligible) continue;
            Passenger passenger;
            passenger.character = c->getHandle();
            passenger.source = Vector(p.x,p.y,p.z);
            if (!PassengerTransfer::Destination(passenger.source,
                    Vector(state.position.x,state.position.y,state.position.z),
                    Vector(g_syncRequestedPosition.x,g_syncRequestedPosition.y,g_syncRequestedPosition.z),
                    passenger.destination)) continue;
            passenger.floor = movement->getCurrentFloor();
            found.push_back(passenger);
        }
        std::wostringstream caption;
        caption << L"平台乘员：" << found.size() << L" 名自有人物（自动识别）。";
        if (!capture && g_navigationMissing) caption.str(L"甲板导航未证实，已停止相应人物搬运。");
        else if (!capture && g_lastDropped) caption << L" 上次落地 " << g_lastDropped << L" 名。";
        if (capture) g_passengers.swap(found);
        SetText(g_passengerStatus, caption.str());
    }

    struct NavigationProbe
    {
        unsigned int key;
        Ogre::Vector3 nearest;
        bool accepted, interior, sameBuilding;
        int result;
        NavigationProbe() : key(0xFFFFFFFF), nearest(Ogre::Vector3::ZERO),
            accepted(false), interior(false), sameBuilding(false), result(-1) {}
    };

    NavigationProbe ProbeNavigation(const Ogre::Vector3& position)
    {
        NavigationProbe p;
        if (!ou->navmesh) return p;
        p.result = ou->navmesh->getClosestPoint(position, 2.0f, 0.0f, false, p.nearest, p.key);
        const bool valid = p.key != 0xFFFFFFFF && ou->navmesh->validateFaceKey(p.key);
        if (valid)
        {
            p.interior = ou->navmesh->isInterior(p.key);
            const hand owner = ou->navmesh->getHandle(p.key);
            Building* host = g_target.getBuilding();
            p.sameBuilding = (TargetKey(owner) == TargetKey(g_target)) ||
                (host != NULL && IsDeckHostOrChild(host, owner));
        }
        p.accepted = PassengerTransfer::NavigationMatches(valid,p.sameBuilding,p.interior,
            Vector(position.x,position.y,position.z),Vector(p.nearest.x,p.nearest.y,p.nearest.z));
        return p;
    }

    const wchar_t* AuditPhase()
    {
        if(g_loadRecoveryPending) return L"读档恢复中";
        if(g_trial.active()) return L"短程试航中：固定乘员运输";
        if(g_sync.phase()==StationarySync::FAILED) return L"同步失败，请停止测试并反馈";
        if(g_sync.busy()) return L"碰撞 / 导航重建中";
        if(g_follow.active()) return L"随行中，人物暂时固定";
        const std::map<TargetKey,SpatialState>::const_iterator p=g_spatial.find(TargetKey(g_target));
        if(p!=g_spatial.end() && p->second.dirty) return L"等待同步";
        return L"静止检查，可测试甲板行走";
    }

    void ResetPassengerAudit()
    {
        g_auditRoster.clear(); g_auditLastState.clear();
        g_auditExpected=g_auditReady=0; g_auditHasPreflight=false; g_auditTime=1;
        SetText(g_auditText,L"锁定平台后，自动显示人物姓名、支撑和导航状态。");
    }

    void InspectPassengerAudit(bool checkpoint=false)
    {
        if(DeckCharacterActive() && !checkpoint)
        {
            // Reuse the live roster instead of independently raycasting and
            // probing global navigation for the whole squad behind a closed UI.
            if(!g_auditVisible) return;
            const std::vector<boost::shared_ptr<NativeDeckCharacter::Context> > members=NativeDeckCharacter::registry.all();
            std::wostringstream rows; rows<<L"甲板模式："<<members.size()<<L" 名乘员；详细支撑由航行校验负责。\n";
            for(size_t i=0;i<members.size();++i)
            {
                Character* c=members[i]->person.getCharacter();
                rows<<CharacterCaption(c,members[i]->person)<<L"：已接入；路径 "<<members[i]->accepted<<L" / "<<members[i]->rejected<<L"\n";
            }
            SetText(g_auditText,rows.str()); return;
        }
        Building* b=g_target.getBuilding();
        if(!b || !g_session.active()) return;
        const Ogre::Aabb bounds=b->getAABB();
        if(!ValidBounds(bounds)) return;
        std::vector<hand> people=LoadedPlayerCharacters();
        std::map<TargetKey,bool> seen;
        for(size_t i=0;i<people.size();++i) seen[TargetKey(people[i])]=true;
        for(std::map<TargetKey,Passenger>::const_iterator p=g_auditRoster.begin();p!=g_auditRoster.end();++p)
            if(seen.insert(std::make_pair(p->first,true)).second) people.push_back(p->second.character);
        if(checkpoint)
        {
            std::ostringstream event; event<<"PASSENGER_CHECKPOINT sequence="<<InterlockedIncrement(&g_auditCheckpoint)
                <<" phase="<<g_sync.phase()<<" following="<<g_follow.active()<<" paused="<<ou->isPaused()
                <<" platform="<<b->pos<<" preflightExpected="<<g_auditExpected<<" preflightReady="<<g_auditReady;
            Record(event.str());
        }
        size_t supported=0,navReady=0,heldCount=0,lower=0,shown=0;
        std::wostringstream rows;
        for(size_t i=0;i<people.size();++i)
        {
            const hand h=people[i]; const TargetKey key(h);
            const std::map<TargetKey,Passenger>::const_iterator member=g_auditRoster.find(key);
            const bool tracked=member!=g_auditRoster.end();
            Character* c=h.getCharacter(); CharMovement* m=c?c->getMovement():NULL;
            if(!m && !tracked) continue;
            Ogre::Vector3 position=Ogre::Vector3::ZERO;
            if(m) position=m->getPosition();
            const bool finite=Vector(position.x,position.y,position.z).finite();
            const Ogre::Vector3 relative=position-bounds.mCenter;
            if(!tracked && (!finite || fabs(relative.x)>bounds.mHalfSize.x+5 ||
                fabs(relative.y)>bounds.mHalfSize.y+5 || fabs(relative.z)>bounds.mHalfSize.z+5)) continue;
            ++shown;
            rows<<CharacterCaption(c,h)<<L"：";
            std::ostringstream state;
            state<<"loaded="<<(m!=NULL)<<" tracked="<<tracked<<" following="<<g_follow.active()<<" phase="<<g_sync.phase();
            std::ostringstream detail;
            if(!m)
                rows<<L"未加载；仍保留在本轮检查名单\n";
            else
            {
                const hand support=m->isStandingOnSomething();
                const physHit trace=m->getLastGroundTraceResultMT();
                const bool standing=TargetKey(support)==TargetKey(g_target) ||
                    (trace.hit && !trace._traceWasAborted && TargetKey(trace.hitObject)==TargetKey(g_target));
                const NavigationProbe nav=finite?ProbeNavigation(position):NavigationProbe();
                HoldPosition hold; const bool loadHeld=g_loadHoldRegistry.get(h,hold);
                const bool held=g_followRegistry.get(h,hold) || loadHeld;
                const bool eligible=PassengerTransfer::Eligible(c->getFaction()==ou->player->getFaction(),standing,
                    c->isDead(),c->isBeingCarried(),c->isRagdoll());
                const Vector expected=tracked?member->second.source+(PositionOf(b)-g_auditBase):Vector(position.x,position.y,position.z);
                const bool below=tracked && finite && PassengerTransfer::Dropped(Vector(position.x,position.y,position.z),expected);
                if(standing) ++supported;
                if(standing && nav.accepted && eligible) ++navReady;
                if(held) ++heldCount;
                if(below) ++lower;
                const char* reason=!finite?"invalid_position":(!eligible?(standing?"character_ineligible":"not_supported_by_platform"):
                    (!m->havokCharacter?"movement_controller_missing":(!nav.accepted?(nav.key==0xFFFFFFFF?"navigation_face_missing":
                    (nav.interior && !nav.sameBuilding?"navigation_wrong_building":"navigation_not_verified")):"ready")));
                rows<<(standing?L"甲板支撑":L"无甲板支撑")<<L" / "<<(nav.accepted?L"导航有效":L"导航未确认");
                if(held) rows<<(loadHeld?L" / 读档保护中":L" / 已随行");
                if(below) rows<<L" / 高度下降";
                if(!eligible && standing) rows<<L" / 当前状态不可随行";
                if(tracked && g_follow.active() && !held) rows<<L" / 未受随行保护";
                rows<<L"\n";
                if(finite && ou->zoneMgr)
                {
                    ZoneMap* zone=ou->zoneMgr->getZoneMap(position);
                    if(zone && ValidBounds(zone->bounds))
                    {
                        const Ogre::Vector3 d=position-zone->bounds.mCenter;
                        const float dx=zone->bounds.mHalfSize.x-static_cast<float>(fabs(d.x));
                        const float dz=zone->bounds.mHalfSize.z-static_cast<float>(fabs(d.z));
                        const float nearest=dx<dz?dx:dz;
                        rows<<L"  距分区边界约 "<<std::fixed<<std::setprecision(1)<<(nearest>0?nearest:0)<<L"；";
                        detail<<" zoneCenter="<<zone->bounds.mCenter<<" zoneHalf="<<zone->bounds.mHalfSize<<" boundaryDistance="<<nearest;
                    }
                }
                rows<<L"高度 "<<std::fixed<<std::setprecision(1)<<position.y<<L"\n";
                state<<" standing="<<standing<<" eligible="<<eligible<<" nav="<<nav.accepted<<" held="<<held<<" lower="<<below
                    <<" face="<<nav.key<<" movementFace="<<(m->havokCharacter?m->havokCharacter->_getFaceKey():0xFFFFFFFF)
                    <<" loadHeld="<<loadHeld<<" reason="<<reason;
                if(!nav.accepted && finite && ou->navmesh)
                {
                    Ogre::Vector3 wide; unsigned int wideKey=0xFFFFFFFF;
                    const int wideResult=ou->navmesh->getClosestPoint(position,8.0f,0.0f,false,wide,wideKey);
                    const unsigned int nativeKey=m->havokCharacter?m->havokCharacter->_getFaceKey():0xFFFFFFFF;
                    detail<<" wideResult="<<wideResult<<" wideKey="<<wideKey<<" widePoint="<<wide
                        <<" nativeFaceValid="<<(nativeKey!=0xFFFFFFFF && ou->navmesh->validateFaceKey(nativeKey));
                }
                detail<<" position="<<position<<" expectedY="<<expected.y<<" support="<<support.index<<':'<<support.serial
                    <<" traceObject="<<trace.hitObject.index<<':'<<trace.hitObject.serial<<" traceHit="<<trace.hit
                    <<" traceAborted="<<trace._traceWasAborted<<" navResult="<<nav.result<<" nearest="<<nav.nearest
                    <<" interior="<<nav.interior<<" sameBuilding="<<nav.sameBuilding;
            }
            const std::string value=state.str();
            if(checkpoint || g_auditLastState.find(key)==g_auditLastState.end() || g_auditLastState[key]!=value)
            {
                std::ostringstream event; event<<"PASSENGER_AUDIT character="<<h.index<<':'<<h.serial
                    <<" name=\""<<CharacterLogName(c)<<"\" "<<value<<detail.str(); Record(event.str());
                g_auditLastState[key]=value;
            }
        }
        std::wostringstream caption;
        caption<<L"阶段："<<AuditPhase()<<L"\n当前甲板 "<<supported<<L" 人；导航确认 "<<navReady<<L" 人；位置保护 "<<heldCount<<L" 人\n";
        if(g_trial.active()) caption<<L"短程试航："<<std::fixed<<std::setprecision(1)<<g_trial.travelled()<<L" / "<<g_trial.distance()<<L"，航行时暂不能走动\n";
        if(g_auditHasPreflight) caption<<L"上次移动检查：应带 "<<g_auditExpected<<L" 人，通过 "<<g_auditReady<<L" 人\n";
        if(lower) caption<<L"注意：本轮名单有 "<<lower<<L" 人低于预期高度，请记录检查点。\n";
        caption<<L"\n"<<(shown?rows.str():L"附近没有已加载的自有人物。\n")
            <<L"\n有甲板支撑但导航未确认：先记录检查点，暂缓移动。\n本轮检查名单保留未搬运的人；高度下降也可能来自主动下梯。";
        SetText(g_auditText,caption.str());
    }

    void AuditCheckpoint(MyGUI::WidgetPtr)
    {
        try
        {
            if(!Ready() || !g_session.active()) return;
            InspectPassengerAudit(true);
            SetText(g_status,L"已记录检查点：人物姓名、位置、支撑、导航和随行名单。");
        }
        catch(const std::exception& error) { ReportException(error); }
    }

    void TogglePassengerAudit(MyGUI::WidgetPtr)
    { g_auditVisible=!g_auditVisible; g_auditTime=1; }

    void HideDeckScan(MyGUI::WidgetPtr) { g_scanVisible=false; }

    Vector DeckSurfaceSample(Building* b,const Ogre::Aabb& bounds,int row,int col)
    {
        if(TemplateID(b)=="100005-FloatingBaseMovementLab.mod")
        {
            const Ogre::Quaternion q=b->getOrientation();
            Vector forward,right;
            if(MovementControls::HorizontalAxes(q.w,q.x,q.y,q.z,forward,right))
                return DeckCoverage::SkySample(PositionOf(b),right,forward,row,col);
        }
        return DeckCoverage::Sample(Vector(bounds.mCenter.x,bounds.mCenter.y,bounds.mCenter.z),
            Vector(bounds.mHalfSize.x,bounds.mHalfSize.y,bounds.mHalfSize.z),g_session.right(),g_session.forward(),row,col);
    }
    void ScanDeck(MyGUI::WidgetPtr)
    {
        try
        {
            if(!Ready() || !g_session.active()) return;
            Building* b=g_target.getBuilding();
            const std::map<TargetKey,SpatialState>::const_iterator state=g_spatial.find(TargetKey(g_target));
            if(!b || !b->isPhysical() || ControlsBlocked() || g_follow.active() ||
                state==g_spatial.end() || state->second.dirty)
            { SetText(g_status,L"请等平台停稳、同步或读档恢复完成后，再采样甲板。"); return; }
            if(g_scanWindow) g_scanWindow->setCaption(MyGUI::UString(L"甲板采样 · 前方朝上"));
            const Ogre::Aabb bounds=b->getAABB(); if(!ValidBounds(bounds)) return;

            size_t surfaces=0,ready=0;
            Record("DECK_SCAN_BEGIN: read-only 5x5 physical surface and navigation samples; no navigation mutation");
            for(int row=0;row<5;++row) for(int col=0;col<5;++col)
            {
                const Vector q=DeckSurfaceSample(b,bounds,row,col);
                const Ogre::Vector3 origin(static_cast<float>(q.x),bounds.mCenter.y+bounds.mHalfSize.y+10,static_cast<float>(q.z));
                physHit hit(true,true,bounds.mCenter.y-bounds.mHalfSize.y-10);
                UtilityT::traceFloorHeight(hit,origin,0);
                const bool onDeck=hit.hit && !hit._traceWasAborted && IsDeckHostOrClone(b,hit.hitObject);
                const NavigationProbe nav=onDeck?ProbeNavigation(hit.position):NavigationProbe();
                if(onDeck) ++surfaces;
                if(onDeck && nav.accepted) ++ready;
                SetText(g_scanCells[row*5+col],!onDeck?L"空":(nav.accepted?L"可":L"缺"));
                if(g_scanCells[row*5+col]) g_scanCells[row*5+col]->setTextColour(!onDeck?MyGUI::Colour(0.65f,0.65f,0.65f):
                    (nav.accepted?MyGUI::Colour(0.3f,1,0.4f):MyGUI::Colour(1,0.35f,0.25f)));
                std::ostringstream event; event<<"DECK_SCAN_POINT row="<<row<<" col="<<col<<" origin="<<origin
                    <<" onDeck="<<onDeck<<" hitObject="<<hit.hitObject.index<<':'<<hit.hitObject.serial<<" hit="<<hit.position
                    <<" nav="<<nav.accepted<<" result="<<nav.result<<" face="<<nav.key<<" nearest="<<nav.nearest;
                Record(event.str());
            }
            std::wostringstream caption; caption<<L"采到平台表面 "<<surfaces<<L" 点；导航确认 "<<ready<<L" 点。\n"
                <<L"可＝该点导航有效；缺＝有平台表面但导航未确认；空＝未命中本平台。\n"
                <<L"这是稀疏采样，不保证整块甲板或各点之间都可通行。";
            SetText(g_scanStatus,caption.str()); g_scanVisible=true;
            std::ostringstream event; event<<"DECK_SCAN_COMPLETE surfaces="<<surfaces<<" navigationReady="<<ready; Record(event.str());
        }
        catch(const std::exception& error) { ReportException(error); }
    }


    void TryAppendNavSeed(Building* host,const Vector& base,const Ogre::Vector3& probeStart,float minY,
        size_t maxExtra,std::vector<Vector>& extraSeeds,int floorLayer=0,ContentGeometry::SampleGrid* seedGrid=NULL)
    {
        if(extraSeeds.size()>=maxExtra) return;
        if(!Vector(probeStart.x,probeStart.y,probeStart.z).finite()) return;
        physHit hit(true,true,minY);
        UtilityT::traceFloorHeight(hit,probeStart,floorLayer);
        if(hit.hit && !hit._traceWasAborted && IsDeckHostOrChild(host,hit.hitObject))
        {
            const Vector localHit=Vector(hit.position.x,hit.position.y,hit.position.z)-base;
            if(extraSeeds.size()<maxExtra)
            {
                if(seedGrid) seedGrid->append(extraSeeds,localHit,maxExtra);
                else ContentGeometry::AppendSampleWithLimit(extraSeeds,localHit,maxExtra);
            }
        }
    }

    void RecordDeckSourceBounds(Building* building,const Ogre::Aabb& box,const char* action)
    {
        std::ostringstream ev;
        ev<<std::setprecision(9)<<"INDEPENDENT_DECK_BOUNDS action="<<action
          <<" uid="<<VehicleUID(building)<<" templateID=\""<<TemplateID(building)<<"\""
          <<" center="<<box.mCenter<<" half="<<box.mHalfSize;
        Record(ev.str());
    }

    bool StartIndependentDeckRequest(bool nativeProbe,bool attachGroup=false,bool hotSwap=false)
    {
        try
        {
            if(hotSwap)
            {
                if(!Ready() || !g_session.active() || !DeckCharacterActive() || FlightMotionActive() ||
                    g_independent.busy() || g_trial.active() || g_loadRecoveryPending ||
                    g_sync.busy() || g_sync.phase()==StationarySync::FAILED || g_follow.active()) return false;
            }
            else if(!Ready() || !g_session.active() || ControlsBlocked() || g_follow.active())
            {
                Record("INDEPENDENT_DECK_SKIPPED reason=controls_blocked_or_not_ready");
                return false;
            }
            if(attachGroup && !OwnVehicle(g_target.getBuilding())) { if(!hotSwap) { SetText(g_status,L"请选择专用浮空载具。"); Record("INDEPENDENT_DECK_SKIPPED reason=not_own_vehicle"); } return false; }
            if(!g_independentReady) { if(!hotSwap) { SetText(g_status,L"本机导航代码校验未通过，独立预检不可用。"); Record("INDEPENDENT_DECK_SKIPPED reason=independent_not_ready"); } return false; }
            if(nativeProbe && !g_probeReady) { if(!hotSwap) { SetText(g_status,L"原生路径实验接口校验未通过，详细原因已记入日志。"); Record("INDEPENDENT_DECK_SKIPPED reason=probe_not_ready"); } return false; }
            Building* b=g_target.getBuilding();
            const std::map<TargetKey,SpatialState>::const_iterator state=g_spatial.find(TargetKey(g_target));
            const bool spatialDirtyBlocked=!hotSwap && (state==g_spatial.end() || state->second.dirty);
            if(!b || !b->isPhysical() || spatialDirtyBlocked || g_auto.pending() ||
                !ou->physics->queuesAreClearMT() || ou->navmesh->isGenerating())
            {
                if(!hotSwap)
                {
                    SetText(g_status,L"请等平台停稳、同步完成后，再进行独立甲板预检。");
                    std::ostringstream skipEv;
                    skipEv<<"INDEPENDENT_DECK_SKIPPED reason=spatial_dirty_or_busy dirty="<<(state==g_spatial.end()?1:(state->second.dirty?1:0))
                          <<" autoPending="<<(g_auto.pending()?1:0);
                    Record(skipEv.str());
                }
                else
                {
                    static DWORD s_hotSwapSkipMs=0;
                    const DWORD skipNow=GetTickCount();
                    if(static_cast<DWORD>(skipNow-s_hotSwapSkipMs)>=3000UL)
                    {
                        s_hotSwapSkipMs=skipNow;
                        std::ostringstream skipEv;
                        skipEv<<"INDEPENDENT_DECK_HOTSWAP_SKIPPED dirty="<<(state==g_spatial.end()?1:(state->second.dirty?1:0))
                              <<" autoPending="<<(g_auto.pending()?1:0)
                              <<" physClear="<<(ou->physics->queuesAreClearMT()?1:0)
                              <<" navGen="<<(ou->navmesh->isGenerating()?1:0);
                        Record(skipEv.str());
                    }
                }
                return false;
            }
            const Ogre::Aabb bounds=b->getAABB(); if(!ValidBounds(bounds)) return false;
            boost::shared_ptr<IndependentWork> work(new IndependentWork);
            work->target=g_target; work->owner=ou->navmesh; work->position=b->pos; work->rotation=b->getOrientation();
            work->probe.requested=nativeProbe;
            work->deckModeRequested=attachGroup;
            work->hotSwap=hotSwap;
            work->skyDeck=TemplateID(b)=="100005-FloatingBaseMovementLab.mod";
            const Vector base(b->pos.x,b->pos.y,b->pos.z);
            for(int row=0;row<5;++row) for(int col=0;col<5;++col)
            {
                const Vector q=DeckSurfaceSample(b,bounds,row,col);
                physHit hit(true,true,bounds.mCenter.y-bounds.mHalfSize.y-10);
                UtilityT::traceFloorHeight(hit,Ogre::Vector3(static_cast<float>(q.x),bounds.mCenter.y+bounds.mHalfSize.y+10,static_cast<float>(q.z)),0);
                const bool onDeck=hit.hit && !hit._traceWasAborted && IsDeckHostOrClone(b,hit.hitObject);
                if(!hotSwap)
                {
                    SetText(g_scanCells[row*5+col],onDeck?L"待":L"空");
                    if(g_scanCells[row*5+col]) g_scanCells[row*5+col]->setTextColour(MyGUI::Colour(0.65f,0.65f,0.65f));
                }
                if(onDeck) { work->samples.push_back(Vector(hit.position.x,hit.position.y,hit.position.z)-base); work->cells.push_back(row*5+col); }
            }
            if(work->skyDeck)
            {
                int rim=0;
                for(size_t i=0;i<work->cells.size();++i)
                {
                    const int cell=work->cells[i];
                    if(cell<5 || cell>=20 || cell%5==0 || cell%5==4) ++rim;
                }
                std::ostringstream e;e<<"DECK_SKY_SURFACE samples="<<work->cells.size()<<" rim="<<rim<<"/16";Record(e.str());
            }
            if(work->samples.empty())
            {
                if(!hotSwap)
                {
                    SetText(g_status,L"没有采到当前平台表面，未启动预检。");
                    Record("INDEPENDENT_DECK_SKIPPED reason=no_deck_surface_samples");
                }
                return false;
            }
            const intptr_t nativeBase=reinterpret_cast<intptr_t>(GetModuleHandleW(NULL));
            std::vector<Building*> completed;
            CollectCompletedDeckNavBuildings(b,nativeBase,completed);
            work->navFingerprint=ComputeDeckNavChildFingerprint(b,completed);
            work->contentBuildings.reserve(1+completed.size());
            work->contentHandles.reserve(1+completed.size());
            work->contentTargets.reserve(1+completed.size());
            work->contentBoxes.reserve(1+completed.size());
            work->contentBuildings.push_back(b);
            work->contentHandles.push_back(b->getHandle());
            work->contentTargets.push_back(TargetKey(b->getHandle()));
            {
                VehicleCollision::Box hb;
                hb.center=Vector(bounds.mCenter.x,bounds.mCenter.y,bounds.mCenter.z);
                hb.half=Vector(bounds.mHalfSize.x,bounds.mHalfSize.y,bounds.mHalfSize.z);
                if(!VehicleCollision::Valid(hb)) RecordDeckSourceBounds(b,bounds,"reject_host");
                work->contentBoxes.push_back(hb);
            }
            size_t flatBoxes=0,rejectedBoxes=0;
            for(size_t ci=0;ci<completed.size();++ci)
            {
                Building* cb=completed[ci];
                if(!cb) continue;
                work->contentBuildings.push_back(cb);
                work->contentHandles.push_back(cb->getHandle());
                if(!cb->isDoor() && !cb->imADoor)
                    work->contentTargets.push_back(TargetKey(cb->getHandle()));
                const Ogre::Aabb cab=cb->getAABB();
                if(ValidBounds(cab))
                {
                    VehicleCollision::Box cbox;
                    cbox.center=Vector(cab.mCenter.x,cab.mCenter.y,cab.mCenter.z);
                    cbox.half=Vector(cab.mHalfSize.x,cab.mHalfSize.y,cab.mHalfSize.z);
                    const ContentGeometry::SourceKind kind=ContentGeometry::ClassifySource(cbox);
                    if(kind==ContentGeometry::SOURCE_FLAT && ++flatBoxes<=4)
                        RecordDeckSourceBounds(cb,cab,"merge_flat");
                    if(kind==ContentGeometry::SOURCE_REJECTED && ++rejectedBoxes<=4)
                        RecordDeckSourceBounds(cb,cab,"reject_child");
                    // Keep rejected entries for the worker to fail closed. A flat extent
                    // alone is not evidence that a coverage sample is obstructed.
                    work->contentBoxes.push_back(cbox);
                    if(kind==ContentGeometry::SOURCE_SOLID && !cb->isDoor() && !cb->imADoor)
                        work->probeObstacles.push_back(IndependentDeck::Footprint(cbox.center-base,cbox.half));
                }
            }
            const size_t remainingBudget=(work->samples.size()<4096)?(4096-work->samples.size()):0;
            const size_t maxExtra=(std::min)(static_cast<size_t>(3800),remainingBudget);
            const size_t maxPass1b=(std::min)(maxExtra,static_cast<size_t>(800));
            const float minSeedY=work->skyDeck?(b->pos.y-72.0f):(b->pos.y-16.0f);
            float deckTopY=b->pos.y+16.0f;
            ComputeVehicleDeckTopY(b,b->pos,deckTopY);
            ContentGeometry::SampleGrid extraSeedGrid(2.0,3.0);
            const float probeHeights[5]={2.0f,6.0f,14.0f,38.0f,65.0f};
            if(work->skyDeck)
            {
                const Ogre::Quaternion shipRot=b->getOrientation();
                static const float lgSeeds[13][3]={
                    {-335.0f, 16.0f, -610.0f}, {-335.0f, 16.0f, -644.0f}, {-335.0f, -16.0f, -693.0f}, {-335.0f, -48.0f, -742.0f},
                    { 335.0f, 16.0f, -610.0f}, { 335.0f, 16.0f, -644.0f}, { 335.0f, -16.0f, -693.0f}, { 335.0f, -48.0f, -742.0f},
                    {-350.0f, -48.0f, -760.0f}, {-180.0f, -48.0f, -730.0f}, {0.0f, -48.0f, -730.0f}, {180.0f, -48.0f, -730.0f}, {350.0f, -48.0f, -760.0f}
                };
                for(int si=0;si<13 && work->extraSeeds.size()<maxExtra;++si)
                {
                    const Ogre::Vector3 wp=b->pos+shipRot*Ogre::Vector3(lgSeeds[si][0],lgSeeds[si][1]+2.0f,lgSeeds[si][2]);
                    TryAppendNavSeed(b,base,wp,minSeedY,maxExtra,work->extraSeeds,0,&extraSeedGrid);
                }
            }
            // Pass 1: Onboard crew first so no character can ever be unseeded.
            {
                const std::vector<hand> crew = LoadedPlayerCharacters();
                for(size_t pi=0;pi<crew.size() && work->extraSeeds.size()<maxExtra;++pi)
                {
                    Character* c=crew[pi].getCharacter();
                    CharMovement* m=c?c->getMovement():NULL;
                    if(!c || !m || !FollowEligible(c) || !DeckCharacterSupported(c,b)) continue;
                    const Ogre::Vector3 cp=m->getPosition();
                    TryAppendNavSeed(b,base,cp+Ogre::Vector3(0.0f,2.0f,0.0f),minSeedY,maxExtra,work->extraSeeds,m->getCurrentFloor(),&extraSeedGrid);
                    if(work->extraSeeds.size()<maxExtra)
                        extraSeedGrid.append(work->extraSeeds,Vector(cp.x,cp.y,cp.z)-base,maxExtra);
                }
            }
            // Pass 1b: Doors, interiors, and elevated/gasbag buildings (> deckTopY + 6), capped so Pass 2 gets dedicated budget.
            for(size_t ci=0;ci<completed.size() && work->extraSeeds.size()<maxPass1b;++ci)
            {
                Building* cb=completed[ci];
                if(!cb) continue;
                const bool isDoor=(cb->isDoor() || cb->imADoor);
                const bool isElevated=(cb->pos.y>deckTopY+6.0f);
                const bool hasInt=(cb->myInterior!=NULL);
                if(!isDoor && !isElevated && !hasInt) continue;
                if(isDoor && ReadableSpan(cb,0x3EC))
                {
                    const size_t offsets[3]={0x3B0,0x3BC,0x3C8};
                    for(int oi=0;oi<3 && work->extraSeeds.size()<maxPass1b;++oi)
                    {
                        float dc[3];
                        std::memcpy(dc,reinterpret_cast<const char*>(cb)+offsets[oi],12);
                        TryAppendNavSeed(b,base,Ogre::Vector3(dc[0],dc[1]+2.0f,dc[2]),minSeedY,maxPass1b,work->extraSeeds,0,&extraSeedGrid);
                        TryAppendNavSeed(b,base,Ogre::Vector3(dc[0],dc[1]+2.0f,dc[2]),minSeedY,maxPass1b,work->extraSeeds,3,&extraSeedGrid);
                    }
                }
                for(int hi=0;hi<5 && work->extraSeeds.size()<maxPass1b;++hi)
                {
                    TryAppendNavSeed(b,base,cb->pos+Ogre::Vector3(0.0f,probeHeights[hi],0.0f),minSeedY,maxPass1b,work->extraSeeds,0,&extraSeedGrid);
                    if(hasInt) TryAppendNavSeed(b,base,cb->pos+Ogre::Vector3(0.0f,probeHeights[hi],0.0f),minSeedY,maxPass1b,work->extraSeeds,3,&extraSeedGrid);
                }
                if(isElevated || hasInt)
                {
                    const Ogre::Aabb cab=cb->getAABB();
                    if(ValidBounds(cab))
                    {
                        const float cabTop=cab.mCenter.y+cab.mHalfSize.y+4.0f;
                        const float qx=cab.mHalfSize.x*0.25f;
                        const float qz=cab.mHalfSize.z*0.25f;
                        const float ox[4]={-qx,qx,-qx,qx};
                        const float oz[4]={-qz,-qz,qz,qz};
                        for(int qi=0;qi<4 && work->extraSeeds.size()<maxPass1b;++qi)
                        {
                            const Ogre::Vector3 pt(cab.mCenter.x+ox[qi],cabTop,cab.mCenter.z+oz[qi]);
                            TryAppendNavSeed(b,base,pt,minSeedY,maxPass1b,work->extraSeeds,0,&extraSeedGrid);
                            if(hasInt) TryAppendNavSeed(b,base,pt,minSeedY,maxPass1b,work->extraSeeds,3,&extraSeedGrid);
                        }
                    }
                }
                if(Vector(cb->positionMarker.x,cb->positionMarker.y,cb->positionMarker.z).finite())
                    TryAppendNavSeed(b,base,cb->positionMarker+Ogre::Vector3(0.0f,2.0f,0.0f),minSeedY,maxPass1b,work->extraSeeds,0,&extraSeedGrid);
            }
            // Pass 2a: Guarantee 1 primary UsageNode/marker seed per completed building before adding surrounding offsets.
            for(size_t ci=0;ci<completed.size() && work->extraSeeds.size()<maxExtra;++ci)
            {
                Building* cb=completed[ci];
                if(!cb) continue;
                if(cb->usageNodes.count>0 && cb->usageNodes.count<=128 && cb->usageNodes.count<=cb->usageNodes.maxSize &&
                    ReadableSpan(cb->usageNodes.stuff,cb->usageNodes.count*sizeof(UsageNode*)))
                {
                    for(unsigned int ui=0;ui<cb->usageNodes.count && work->extraSeeds.size()<maxExtra;++ui)
                    {
                        UsageNode* u=cb->usageNodes[ui];
                        if(!u || !ReadableSpan(u,0x1B0)) continue;
                        if(NativeDeckProbe::At<intptr_t>(u,0)!=nativeBase+0x16C4B78) continue;
                        float uc[3];
                        const size_t offset=g_usagePoseReady && TargetKey(NativeDeckProbe::At<hand>(u,0xD0))==TargetKey(cb->getHandle())?0x48:0x174;
                        std::memcpy(uc,reinterpret_cast<const char*>(u)+offset,12);
                        TryAppendNavSeed(b,base,Ogre::Vector3(uc[0],uc[1]+2.0f,uc[2]),minSeedY,maxExtra,work->extraSeeds,0,&extraSeedGrid);
                        if(uc[1]>deckTopY+6.0f)
                            TryAppendNavSeed(b,base,Ogre::Vector3(uc[0],uc[1]+2.0f,uc[2]),minSeedY,maxExtra,work->extraSeeds,3,&extraSeedGrid);
                    }
                }
                if(Vector(cb->positionMarker.x,cb->positionMarker.y,cb->positionMarker.z).finite())
                    TryAppendNavSeed(b,base,cb->positionMarker+Ogre::Vector3(0.0f,2.0f,0.0f),minSeedY,maxExtra,work->extraSeeds,0,&extraSeedGrid);
            }
            // Pass 2b: Cardinal +/-6 offsets around main-deck UsageNodes with remaining budget.
            for(size_t ci=0;ci<completed.size() && work->extraSeeds.size()<maxExtra;++ci)
            {
                Building* cb=completed[ci];
                if(!cb || cb->usageNodes.count==0 || cb->usageNodes.count>128 || cb->usageNodes.count>cb->usageNodes.maxSize ||
                    !ReadableSpan(cb->usageNodes.stuff,cb->usageNodes.count*sizeof(UsageNode*))) continue;
                for(unsigned int ui=0;ui<cb->usageNodes.count && work->extraSeeds.size()<maxExtra;++ui)
                {
                    UsageNode* u=cb->usageNodes[ui];
                    if(!u || !ReadableSpan(u,0x1B0)) continue;
                    if(NativeDeckProbe::At<intptr_t>(u,0)!=nativeBase+0x16C4B78) continue;
                    float uc[3];
                    const size_t offset=g_usagePoseReady && TargetKey(NativeDeckProbe::At<hand>(u,0xD0))==TargetKey(cb->getHandle())?0x48:0x174;
                    std::memcpy(uc,reinterpret_cast<const char*>(u)+offset,12);
                    if(uc[1]<=deckTopY+6.0f)
                    {
                        static const float cardX[4]={-6.0f,6.0f,0.0f,0.0f};
                        static const float cardZ[4]={0.0f,0.0f,-6.0f,6.0f};
                        for(int ki=0;ki<4 && work->extraSeeds.size()<maxExtra;++ki)
                            TryAppendNavSeed(b,base,Ogre::Vector3(uc[0]+cardX[ki],uc[1]+2.0f,uc[2]+cardZ[ki]),minSeedY,maxExtra,work->extraSeeds,0,&extraSeedGrid);
                    }
                }
            }
            // Pass 3: Remaining general buildings up to maxExtra.
            for(size_t ci=0;ci<completed.size() && work->extraSeeds.size()<maxExtra;++ci)
            {
                Building* cb=completed[ci];
                if(!cb) continue;
                TryAppendNavSeed(b,base,cb->pos+Ogre::Vector3(0.0f,2.0f,0.0f),minSeedY,maxExtra,work->extraSeeds,0,&extraSeedGrid);
                const Ogre::Aabb cab=cb->getAABB();
                if(ValidBounds(cab))
                {
                    const float cabTop=cab.mCenter.y+cab.mHalfSize.y+4.0f;
                    const float qx=cab.mHalfSize.x*0.25f;
                    const float qz=cab.mHalfSize.z*0.25f;
                    const float ox[4]={-qx,qx,-qx,qx};
                    const float oz[4]={-qz,-qz,qz,qz};
                    for(int qi=0;qi<4 && work->extraSeeds.size()<maxExtra;++qi)
                        TryAppendNavSeed(b,base,Ogre::Vector3(cab.mCenter.x+ox[qi],cabTop,cab.mCenter.z+oz[qi]),minSeedY,maxExtra,work->extraSeeds,0,&extraSeedGrid);
                }
            }
            {
                CriticalGuard lock(g_independent.mutex);
                if(g_independent.work) { Record("INDEPENDENT_DECK_SKIPPED reason=work_already_active"); return false; }
                g_independent.work=work;
            }
            if(!hotSwap)
            {
                if(g_scanWindow) g_scanWindow->setCaption(MyGUI::UString(L"独立甲板预检 · 前方朝上"));
                SetText(g_scanStatus,L"正在单独生成本平台导航，请稍候。\n人物可继续行走；本次结果不接入游戏世界。");
                SetText(g_status,L"独立预检进行中，完成后恢复平台操作。"); g_scanVisible=true;
            }
            std::ostringstream event; event<<"INDEPENDENT_DECK_BEGIN target="<<g_target.index<<':'<<g_target.serial
                <<" position="<<b->pos<<" samples="<<work->samples.size()<<" childBuildings="<<completed.size()
                <<" childSeeds="<<work->extraSeeds.size()<<" hotSwap="<<(hotSwap?1:0)
                <<" flatBoxes="<<flatBoxes<<" rejectedBoxes="<<rejectedBoxes; Record(event.str());
            return true;
        }
        catch(const std::exception& error) { ReportException(error); return false; }
    }
    void StartIndependentDeck(MyGUI::WidgetPtr) { StartIndependentDeckRequest(false); }
    void StartNativeDeckProbe(MyGUI::WidgetPtr) { StartIndependentDeckRequest(true); }

    bool ExportIndependentDeck(const IndependentWork& work)
    {
        std::ostringstream out;
        out<<std::setprecision(9)<<"# Independent deck preflight 0.0.46.61; unregistered native generation\n"
            <<"# Coordinates: XYZ, Y up, relative to platform root; not a live path test\n"
            <<"# target "<<work.target.index<<':'<<work.target.serial<<" root "<<work.position.x<<' '<<work.position.y<<' '<<work.position.z<<"\n"
            <<"# covered "<<work.result.covered<<" samples "<<work.samples.size()<<" components "<<work.result.components
            <<" topology_verified "<<work.result.topologyVerified<<"\n";
        std::string error=work.error;
        for(size_t i=0;i<error.size();++i) if(error[i]=='\r' || error[i]=='\n') error[i]=' ';
        out<<"# phase "<<work.phase<<"\n# error "<<error<<"\n";
        out<<"# native_portals directed="<<work.links.directedLinks<<" split_vertices="<<work.links.splitVertexLinks
            <<" max_horizontal_gap="<<work.links.maxHorizontalGap<<" max_vertical_gap="<<work.links.maxVerticalGap<<"\n";
        out<<work.rawSnapshot;
        if(work.probe.requested)
        {
            const DeckProbe::Result& p=work.probe;
            out<<"# probe phase="<<p.phase<<" static="<<p.staticPaths<<" translated="<<p.translatedQueries
                <<" restored="<<p.restoredQueries<<" attempted="<<p.staticAttempted<<'/'<<p.translationAttempted<<'/'<<p.restorationAttempted
                <<" character_attached="<<p.characterAttached<<" error="<<p.error<<"\n";
            const std::vector<DeckProbe::Route>* stages[]={&p.before,&p.after,&p.restored};
            for(int stage=0;stage<3;++stage) for(size_t i=0;i<stages[stage]->size();++i)
            {
                const DeckProbe::Route& r=(*stages[stage])[i];
                out<<"# path stage="<<stage<<" start="<<r.start<<" goal="<<r.goal<<" status="<<r.status<<" valid="<<r.valid
                    <<" corridor_edges="<<r.corridorEdges<<" point_flags="<<r.pointFlags<<" failure="<<r.failure<<"\n";
                for(size_t j=0;j<r.points.size();++j) out<<"# path_point "<<stage<<' '<<i<<' '<<j<<' '<<r.points[j].x<<' '<<r.points[j].y<<' '<<r.points[j].z<<"\n";
            }
        }
        size_t vertex=1;
        for(size_t i=0;i<work.mesh.polygons.size();++i)
        {
            const IndependentDeck::Polygon& p=work.mesh.polygons[i];
            out<<"# polygon "<<i<<" neighbours";
            for(size_t n=0;n<p.neighbours.size();++n) out<<' '<<p.neighbours[n];
            out<<"\n";
            for(size_t j=0;j<p.vertices.size();++j) out<<"v "<<p.vertices[j].x<<' '<<p.vertices[j].y<<' '<<p.vertices[j].z<<"\n";
            out<<"f"; for(size_t j=0;j<p.vertices.size();++j) out<<' '<<vertex+j;
            out<<"\n"; vertex+=p.vertices.size();
        }
        for(size_t i=0;i<work.samples.size();++i)
        {
            const Vector& p=work.samples[i];
            out<<"# sample "<<work.cells[i]<<' '<<p.x<<' '<<p.y<<' '<<p.z;
            if(i<work.result.faces.size()) out<<" face "<<work.result.faces[i]<<" component "<<work.result.groups[i];
            out<<"\n";
        }
        HMODULE module=NULL;
        if(!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
            reinterpret_cast<LPCWSTR>(&Record),&module)) return false;
        wchar_t path[MAX_PATH]; const DWORD length=GetModuleFileNameW(module,path,MAX_PATH);
        if(!length || length>=MAX_PATH) return false;
        wchar_t* filename=std::wcsrchr(path,L'\\'); if(!filename) return false; ++filename;
        if(wcscpy_s(filename,MAX_PATH-(filename-path),L"independent-deck-check.obj")) return false;
        HANDLE file=CreateFileW(path,GENERIC_WRITE,FILE_SHARE_READ,NULL,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,NULL);
        if(file==INVALID_HANDLE_VALUE) return false;
        const std::string bytes=out.str(); DWORD written=0;
        const bool ok=WriteFile(file,bytes.data(),static_cast<DWORD>(bytes.size()),&written,NULL)!=FALSE && written==bytes.size();
        CloseHandle(file); return ok;
    }

    const wchar_t* ProbeStageCaption(bool attempted,bool passed)
    {
        const DeckProbe::StageState state=DeckProbe::State(attempted,passed);
        return state==DeckProbe::NOT_RUN?L"未执行":(state==DeckProbe::PASSED?L"通过":L"未通过");
    }

    void ActivateDeckCharacter(const boost::shared_ptr<NativeDeckCharacter::Context>& context);
    void SwapActiveDeckCharacter(const boost::shared_ptr<IndependentWork>& done);

    void UpdateIndependentDeck()
    {
        boost::shared_ptr<IndependentWork> done;
        {
            CriticalGuard lock(g_independent.mutex);
            if(g_independent.work && g_independent.work->state==1 && ou && ou->isPaused())
                g_independent.work->requested=GetTickCount();
            if(g_independent.work && g_independent.work->state==1 && GetTickCount()-g_independent.work->requested>10000)
            {
                done=g_independent.work; done->error="navigation worker did not accept request within ten seconds";
                done->state=3; Record("INDEPENDENT_DECK_TIMEOUT: pending request cancelled; no generation began");
            }
            if(g_independent.work && g_independent.work->state==3) { done=g_independent.work; g_independent.work.reset(); }
        }
        if(!done || done->cancelled || !(TargetKey(done->target)==TargetKey(g_target))) return;
        if(done->hotSwap)
        {
            if(g_diagnostics) ExportIndependentDeck(*done);
            SwapActiveDeckCharacter(done);
            return;
        }
        Building* b=g_target.getBuilding();
        if(!b || (b->pos-done->position).squaredLength()>0.0001f)
        { SetText(g_status,L"平台位置已经变化，已丢弃旧位置的预检结果。"); return; }
        if(g_diagnostics)
            Record(ExportIndependentDeck(*done)?"INDEPENDENT_DECK_EXPORTED: independent-deck-check.obj, bounded raw native arrays, surface polygons, topology status and sample references":"INDEPENDENT_DECK_EXPORT_FAILED: result remains in log");
        for(size_t i=0;i<done->cells.size();++i)
        {
            const bool valid=done->result.valid;
            const bool covered=valid && i<done->result.faces.size() && done->result.faces[i]>=0;
            const int cell=done->cells[i]; SetText(g_scanCells[cell],!valid?L"未":(covered?(done->result.topologyVerified?L"通":L"面"):L"缺"));
            if(g_scanCells[cell]) g_scanCells[cell]->setTextColour(!valid?MyGUI::Colour(1,0.8f,0.3f):
                (covered?MyGUI::Colour(0.35f,0.8f,1):MyGUI::Colour(1,0.35f,0.25f)));
        }
        std::wostringstream text;
        if(!done->error.empty())
        {
            if(done->phase=="scratch") text<<L"预检工作区分配失败，已记录容量和原因。\n";
            else if(done->phase=="settings") text<<L"导航生成参数未就绪，已记录原因。\n";
            else if(done->phase=="target") text<<L"平台状态已变化或表面未就绪，预检停止。\n";
            else if(done->phase=="topology" && done->result.valid)
                text<<L"表面覆盖 "<<done->result.covered<<L" / "<<done->samples.size()<<L"；连接校验未通过。\n";
            else if(done->phase=="geometry" || done->phase=="topology" || done->phase=="arrays") text<<L"生成网格的表面或数组校验失败。\n";
            else if(done->phase=="coverage") text<<L"独立导航未生成可用表面，已记录生成结果。\n";
            else if(done->phase=="pending") text<<L"导航线程未及时接收预检请求，已取消。\n";
            else text<<L"独立导航生成失败，详细原因已记入日志。\n";
            text<<(done->result.valid?L"“面”仅表示表面覆盖；原始连接数据已保存。\n":L"“未”表示没有得到有效检查结果。\n");
        }
        else text<<L"独立导航覆盖 "<<done->result.covered<<L" / "<<done->samples.size()<<L" 个甲板样点；样点分属 "
            <<done->result.components<<L" 个连通区域。\n";
        text<<L"蓝色“通”仅表示独立副本覆盖该点。\n这是移动导航的预检，尚未启用航行中行走。";
        if(done->probe.requested)
        {
            text.str(L""); text.clear();
            text<<L"覆盖 "<<done->result.covered<<L"/"<<done->samples.size()<<L"；连通区域 "<<done->result.components<<L"。\n"
                <<L"原生路径："<<ProbeStageCaption(done->probe.staticAttempted,done->probe.staticPaths)
                <<L"；实例移位："<<ProbeStageCaption(done->probe.translationAttempted,done->probe.translatedQueries)<<L"。\n"
                <<L"移回查询："<<ProbeStageCaption(done->probe.restorationAttempted,done->probe.restoredQueries)<<L"；人物接入：未启用。\n"
                <<L"本次只移动隔离导航副本。";
            if(!done->probe.error.empty()) text<<L"失败阶段已记录。";
        }
        SetText(g_scanStatus,text.str());
        SetText(g_status,done->result.complete() && done->error.empty()?L"独立副本覆盖和样点连通预检通过，请反馈结果。":L"独立导航预检有缺失或错误，请反馈窗口和日志。");
        if(done->probe.requested) SetText(g_status,done->probe.queriesComplete()?
            L"隔离原生路径、移位和移回查询通过；可点击全员接入开启甲板模式。":L"路径与移位实验未通过，失败阶段和原生路径结果已记录。");
        if(done->deckModeRequested)
        {
            std::ostringstream event; event<<"DECK_GROUP_ACTIVATION_HANDOFF requested=1 retainedWorld="<<(done->characterDeck.get()!=NULL)
                <<" preflightError=\""<<done->error<<"\" queriesComplete="<<done->probe.queriesComplete(); Record(event.str());
            if(done->error.empty() && done->characterDeck)
            {
                // Reuse the just-verified physical samples for ordinary-world
                // handoff and empty-deck saves; no second25-ray scan is needed.
                g_coverageLocal=done->samples;g_coverageTarget=TargetKey(g_target);
                g_coverageChecked=false;g_coverageMissing=0;
                std::vector<Vector> seeds;
                const Vector base(b->pos.x,b->pos.y,b->pos.z);
                for(size_t i=0;i<done->samples.size();++i) seeds.push_back(base+done->samples[i]);
                g_deckSeeds.replace(seeds,TargetKey(g_target),b->getAABB());
                done->characterDeck->shared->navChildFingerprint=done->navFingerprint;
                done->characterDeck->shared->workLayoutVerified=done->skyDeck;
                {
                    std::ostringstream readyEv;
                    readyEv<<"VEHICLE_DECK_NAVMESH_READY host="<<VehicleUID(b)
                           <<" buildings="<<done->contentBuildings.size()
                           <<" interiors="<<done->interiorCount
                           <<" faces="<<done->mesh.polygons.size()
                           <<" components="<<done->result.components
                           <<" childSeeds="<<done->extraSeeds.size()
                           <<" covered="<<done->childSeedsCovered
                           <<" connected="<<done->childSeedsConnected;
                    Record(readyEv.str());
                }
                ActivateDeckCharacter(done->characterDeck);
            }
            else
            {
                Record("DECK_GROUP_ACTIVATION_REJECTED reason=preflight_failed_or_retained_world_missing");
                SetText(g_status,L"全员接入的前置检查失败，原因已记录；未改变人物导航。");
                SetText(g_scanStatus,L"全员接入未完成：预检失败或没有保留独立世界。详细原因已记入日志。");
            }
        }
    }

    void CaptureDeckCoverage(Building* b,const SpatialState& state)
    {
        g_coverageLocal.clear(); g_coverageTarget=TargetKey(g_target);
        g_coverageMissing=0; g_coverageChecked=false;
        if(!b || !b->isPhysical() || !ValidBounds(state.bounds)) return;
        const Ogre::Aabb& bounds=state.bounds;
        const Vector base(state.position.x,state.position.y,state.position.z);
        for(int row=0;row<5;++row) for(int col=0;col<5;++col)
        {
            const Vector q=DeckSurfaceSample(b,bounds,row,col);
            const Ogre::Vector3 origin(static_cast<float>(q.x),bounds.mCenter.y+bounds.mHalfSize.y+10,static_cast<float>(q.z));
            physHit hit(true,true,bounds.mCenter.y-bounds.mHalfSize.y-10);
            UtilityT::traceFloorHeight(hit,origin,0);
            if(!hit.hit || hit._traceWasAborted || !IsDeckHostOrClone(b,hit.hitObject)) continue;
            // Seed evidence comes from the actual owned collision surface. Do
            // not ask existing navigation to discover the half that is missing.
            const Vector point(hit.position.x,hit.position.y,hit.position.z);
            if(DeckCoverage::Append(g_coverageLocal,point-base) && g_diagnostics)
            {
                std::ostringstream event; event<<"DECK_COVERAGE_SURFACE row="<<row<<" col="<<col<<" world="<<hit.position
                    <<" local=("<<point.x-base.x<<','<<point.y-base.y<<','<<point.z-base.z<<')'; Record(event.str());
            }
        }
        std::ostringstream event; event<<"DECK_COVERAGE_CAPTURE points="<<g_coverageLocal.size()
            <<" physicalBaseline="<<state.position<<" independentOfPassengerNavigation=1"; Record(event.str());
    }

    void AddCoverageSeeds(std::vector<Vector>& seeds,const Vector& position)
    {
        if(g_coverageTarget==TargetKey(g_target)) DeckCoverage::Translate(g_coverageLocal,position,seeds);
    }

    size_t InspectDeckCoverage(Building* b,std::vector<size_t>* missing=NULL)
    {
        g_coverageChecked=b && g_coverageTarget==TargetKey(g_target) && !g_coverageLocal.empty();
        g_coverageMissing=0;
        if(!g_coverageChecked) return 0;
        for(size_t i=0;i<g_coverageLocal.size();++i)
        {
            const Vector point=PositionOf(b)+g_coverageLocal[i];
            if(!ProbeNavigation(Ogre::Vector3(static_cast<float>(point.x),static_cast<float>(point.y),static_cast<float>(point.z))).accepted)
            {
                ++g_coverageMissing;
                if(missing) missing->push_back(i);
            }
        }
        return g_coverageMissing;
    }

    void PublishDeckSeeds(const SpatialState& state)
    {
        std::vector<Vector> seeds;
        AddCoverageSeeds(seeds,Vector(g_syncRequestedPosition.x,g_syncRequestedPosition.y,g_syncRequestedPosition.z));
        if (g_seedHooksReady) for (size_t i=0;i<g_passengers.size() && seeds.size()<32;++i)
        {
            const Vector& source = g_passengers[i].source;
            const NavigationProbe nav = ProbeNavigation(Ogre::Vector3(static_cast<float>(source.x),
                static_cast<float>(source.y),static_cast<float>(source.z)));
            if (!nav.accepted) continue;
            // Use the confirmed walkable surface, not a guessed model/deck height.
            const Vector point = Vector(nav.nearest.x,nav.nearest.y,nav.nearest.z) +
                Vector(g_syncRequestedPosition.x-state.position.x,g_syncRequestedPosition.y-state.position.y,
                    g_syncRequestedPosition.z-state.position.z);
            DeckCoverage::Append(seeds,point);
        }
        std::ostringstream event;
        event << "DECK_SEEDS_PUBLISHED count=" << seeds.size() << " compatibility=" << g_seedHooksReady
            <<" physicalCoverage="<<g_coverageLocal.size();
        Record(event.str());
        Ogre::Aabb targetBounds=state.bounds;
        targetBounds.mCenter+=g_syncRequestedPosition-state.position;
        g_deckSeeds.replace(seeds,TargetKey(g_target),targetBounds);
    }

    bool RequestDeckZoneGeneration()
    {
        if (!g_seedHooksReady || !ou->zoneMgr) return true;
        std::vector<Vector> points;
        g_deckSeeds.snapshot(points);
        std::vector<ZoneMap*> zones;
        for (size_t i=0;i<points.size();++i)
        {
            const Ogre::Vector3 point(static_cast<float>(points[i].x),static_cast<float>(points[i].y),static_cast<float>(points[i].z));
            ZoneMap* zone = ou->zoneMgr->getZoneMap(point);
            if (!zone || !zone->isLoadedMT()) return false;
            bool seen=false;
            for (size_t j=0;j<zones.size();++j) if (zones[j]==zone) seen=true;
            if (!seen)
            { if(zones.size()>=4) return false; zones.push_back(zone); }
        }
        // generate(zone) silently returns if another task for this zone exists.
        // Wait for the earlier bounds/interior jobs instead of losing this request.
        for (size_t i=0;i<zones.size();++i)
            if (ou->navmesh->generator->hasJob(zones[i])) return false;
        for (size_t i=0;i<zones.size();++i) ou->navmesh->generate(zones[i]);
        std::ostringstream event;
        event << "DECK_SEED_ZONE_REQUEST count=" << zones.size() << " referencePoints=" << points.size();
        Record(event.str());
        return true;
    }


#include "DeckOriginRuntime.inc"

    bool RequestSyncZones()
    {
        if(g_syncCells.empty()) { g_origin.reset();return RequestDeckZoneGeneration(); }
        std::vector<ZoneMap*> zones;
        for(size_t i=0;i<g_syncCells.size();++i)
        {
            ZoneMap* zone=ou->zoneMgr->getZoneMap(g_syncCells[i].x,g_syncCells[i].z);
            if(!zone || !zone->isLoadedMT() || ou->navmesh->generator->hasJob(zone)) return false;
            zones.push_back(zone);
        }
        if(g_origin.reserved)
        {
            std::vector<NavigationRebuild::Cell> destination;
            const bool reuse=g_origin.reusable(g_target.getBuilding(),destination);
            const size_t original=g_syncCells.size();
            if(reuse)
            {
                std::vector<ZoneMap*> retained;
                for(size_t i=0;i<zones.size();++i)
                    if(NavigationRebuild::Contains(destination,g_syncCells[i])) retained.push_back(zones[i]);
                if(retained.size()==destination.size())
                { zones.swap(retained);g_syncCells.swap(destination); }
            }
            std::ostringstream report;report<<"SYNC_ORIGIN_REUSE original="<<original
                <<" remaining="<<zones.size()<<" skipped="<<(original-zones.size());
            Record(report.str());g_origin.reset();
        }
        for(size_t i=0;i<zones.size();++i) ou->navmesh->generate(zones[i]);
        std::ostringstream event; event<<"SYNC_ZONE_BATCH_REQUEST zones="<<zones.size()<<" duplicateEndpointJobs=0 fullPassesPerZone=1"; Record(event.str());
        return true;
    }


    void RefreshPassengerRoster(float elapsed)
    {
        if (DeckCharacterActive() || g_loadRecoveryPending || g_follow.active() || g_sync.busy() || g_observingPassengers || !g_session.active()) return;
        g_rosterRefresh += elapsed > 0 ? elapsed : 0;
        if (g_rosterRefresh < 0.5f) return;
        g_rosterRefresh = 0;
        const std::map<TargetKey, SpatialState>::const_iterator state = g_spatial.find(TargetKey(g_target));
        if (state != g_spatial.end() && !state->second.dirty) CapturePassengers(state->second,false);
    }

    bool FollowEligible(Character* c)
    {
        return c && ou && ou->player && c->getFaction()==ou->player->getFaction() &&
            !c->isDead() && !c->isBeingCarried() && !c->isRagdoll();
    }

    bool PinFollowingMovement(CharMovement* movement,const HoldPosition& hold,bool loading=false)
    {
        if(!movement || !movement->havokCharacter || !FollowEligible(movement->getCharacter())) return false;
        const Ogre::Vector3 current=movement->getPosition();
        if(!Vector(current.x,current.y,current.z).finite()) return false;
        const Ogre::Vector3 destination(static_cast<float>(hold.destination.x),static_cast<float>(hold.destination.y),static_cast<float>(hold.destination.z));
        if(PassengerFollow::NeedsCorrection(Vector(current.x,current.y,current.z),hold.destination))
        {
            // This opt-in boarding hold deliberately suspends walking while the
            // actual deck surface is being rebuilt. Do not bind an old face key
            // at this unsupported destination. Verified navigation is bound only
            // by the normal final TransferPassengers step.
            movement->_setPositionAndTeleport(destination,hold.floor);
            InterlockedIncrement(loading?&g_loadCorrections:&g_followCorrections);
        }
        // Native CharMovement::update normally publishes this pose to the
        // animation system after ground resolution. Since that update is deferred,
        // explicitly publish the same display entry point, including while paused.
        if(movement->animation)
        {
            movement->animation->setAnimationMoveSpeed(0);
            movement->animation->setStrafeSpeed(0);
            movement->animation->setPosition(destination,movement->getFacingDirection());
        }
        return true;
    }


    // Public NPCs are never enrolled or moved onto private navigation here.
    // Query beneath the hull only after identifying an actual ship support.
    bool ResolvePublicGround(CharMovement* m,const char* phase)
    {
        if(!m || !m->havokCharacter || !g_publicNavExclude.active || !g_shipAirShadow.active ||
           g_inNativeLoad || g_loadRecoveryPending || !ou || !ou->physics) return false;
        const float y=NativeDeckProbe::At<TransientSeeds::Point4>(&m->havokCharacter->position,0).values[1]*10.f;
        const Ogre::Vector3 pos=m->pos;
        if(!(pos.y-y>96.f)) return false;
        DeckAirShadow::Bounds shadow;
        if(!g_shipAirShadow.snapshot(shadow) || !shadow.splitGround(pos.x,pos.z,pos.y,y)) return false;
        try
        {
            Character* c=m->getCharacter();
            if(!c || c->getMovement()!=m || c->isPlayerCharacter() || c->isBeingCarried() ||
               c->isDead() || c->isRagdoll() || GangwayOpen() || ou->isLoadingFromASaveGame() ||
               NativeDeckCharacter::registry.forCharacter(m->havokCharacter)) return false;
            NativePlatformMotion::TryLock lock;
            if(!lock.locked() || !ou->physics->queuesAreClearMT()) return false;
            bool owned=g_publicNavExclude.owns(m->building);
            if(!owned)
            {
                physHit upper(true,true,pos.y-4.f);
                UtilityT::traceFloorHeight(upper,pos+Ogre::Vector3(0,4,0),0);
                owned=upper.hit && !upper._traceWasAborted && fabs(upper.position.y-pos.y)<=3.f &&
                      g_publicNavExclude.owns(upper.hitObject);
            }
            if(!owned) return false;
            physHit lower(true,true,y-82.f);
            UtilityT::traceFloorHeight(lower,Ogre::Vector3(pos.x,shadow.bottomY-3.f,pos.z),0);
            const bool verified=lower.hit && shadow.verifiedLower(y,lower.position.y,lower.hit,
                lower._traceWasAborted,g_publicNavExclude.owns(lower.hitObject));
            if(verified)
            {
                m->pos.y=lower.position.y;
                m->building=lower.hitObject;m->floorGroup=lower.group();
                c->pos.y=m->pos.y;
                m->teleportCollisionHull(m->pos);
            }
            static volatile LONG fixed=0,missed=0;
            const LONG n=InterlockedIncrement(verified?&fixed:&missed);
            if(n<=16 || (n>0 && (n&(n-1))==0))
            {
                const hand& id=c->getHandle();
                std::ostringstream ev;ev<<"DECK_PUBLIC_GROUND phase="<<phase<<" corrected="<<verified
                    <<" count="<<n<<" character="<<id.index<<':'<<id.serial<<" before="<<pos
                    <<" navY="<<y<<" bottom="<<shadow.bottomY<<" afterY="<<m->pos.y;
                Record(ev.str());
            }
            return verified;
        }
        catch(const std::exception&) { return false; }
    }

    void (*g_movementUpdateOriginal)(CharMovement*,float)=NULL;
    void MovementUpdateHook(CharMovement* self,float elapsed)
    {
        if(g_loadHoldRegistry.count)
        {
            HoldPosition hold;
            try
            {
                if(g_loadHoldRegistry.get(self->getHandle(),hold) && PinFollowingMovement(self,hold,true))
                { InterlockedIncrement(&g_loadIntercepts); return; }
            }
            catch(const std::exception&) { /* Preserve native updates if the saved member is unavailable. */ }
        }
        // When disabled or idle this is one flag read; every native update runs.
        if(g_followRegistry.count)
        {
            HoldPosition hold;
            try
            {
                if(g_followRegistry.get(self->getHandle(),hold) && PinFollowingMovement(self,hold))
                {
                    InterlockedIncrement(&g_followIntercepts);
                    return; // Temporarily defer native locomotion/ground snapping.
                }
            }
            catch(const std::exception&) { /* Do not break native updates on a rejected hold. */ }
        }
        boost::shared_ptr<NativeDeckCharacter::Context> context=NativeDeckCharacter::registry.forCharacter(self->havokCharacter);
        if(context)
        {
            NativeDeckCharacter::Scope scope(*context);
            if(context->character==self->havokCharacter)
            {
                const Ogre::Vector3 before=self->getPosition();
                g_movementUpdateOriginal(self,elapsed);
                // Some native actions finish ground resolution outside Ground().
                if(NativeDeckCharacter::coherentGround && self->pos.y<before.y-12.0f)
                {
                    try { NativeDeckCharacter::coherentGround(*context,self); }
                    catch(const std::exception&) { /* Preserve the native result on a failed query. */ }
                }
                const Ogre::Vector3 after=self->getPosition();
                ++context->updates;
                const double moved=(after-before).length();
                if(moved>=0 && moved<100) context->distance+=moved;
                return;
            }
        }
        g_movementUpdateOriginal(self,elapsed);
        if(NativeDeckCharacter::publicGround) NativeDeckCharacter::publicGround(self,"update");
    }

    bool IsDeckHostOrClone(Building* host,const hand& hitObject)
    {
        if(!host || !hitObject.isValid()) return false;
        if(TargetKey(hitObject)==TargetKey(host->getHandle())) return true;
        Building* hitBuilding=hitObject.getBuilding();
        return hitBuilding && IsDuplicateVehicleClone(host,hitBuilding);
    }

    bool IsDeckHostOrChild(Building* host,const hand& hitObject)
    {
        if(!host || !hitObject.isValid()) return false;
        const TargetKey hitKey(hitObject);
        if(hitKey==TargetKey(host->getHandle())) return true;
        Building* hitBuilding=hitObject.getBuilding();
        if(!hitBuilding) return false;
        if(IsDuplicateVehicleClone(host,hitBuilding)) return true;
        if(hitBuilding->isInsideBuilding.getBuilding()==host || hitBuilding->furnitureParentBuilding()==host ||
            hitBuilding->doorParentBuilding()==host || hitBuilding->getMountedBuilding().getBuilding()==host)
            return true;
        return IsCachedDeckChild(host,hitKey);
    }

    double LocalHeading(const Ogre::Quaternion& rotation);
    bool MainDeckTopAt(Building* host,const Ogre::Vector3& pos,int floor,const DeckRigid::Transform* moved,Vector& top)
    {
        if(!host || floor!=0 || GangwayOpen() || TemplateID(host)!="100005-FloatingBaseMovementLab.mod") return false;
        // During validation the colliders have moved, but Building::pos is not committed yet.
        return DeckGroundCoherence::MainDeckProbe(Vector(pos.x,pos.y,pos.z),moved?moved->after:PositionOf(host),
            moved?moved->angle:LocalHeading(host->getOrientation()),top);
    }

    bool ExactMainDeckHit(Building* host,const physHit& probe,const Vector& top)
    {
        return probe.hit && !probe._traceWasAborted && probe.hitObject.isValid() &&
            DeckGroundCoherence::MainDeckHit(probe.hit,probe._traceWasAborted,
                TargetKey(probe.hitObject)==TargetKey(host->getHandle()),
                Vector(probe.position.x,probe.position.y,probe.position.z),top);
    }

    // Keep the original per-layer results. An empty bestHit alone cannot
    // distinguish a clean miss from a foreign hit or an aborted query.
    struct DeckFloorTrace
    {
        typedef DeckGroundCoherence::FloorLayer Result;
        Result rows[5];
        int count;
        bool seamBlocked;
        DeckFloorTrace():count(0),seamBlocked(false) {}
        static Result classify(int layer,const physHit& probe,bool owned)
        {
            Result r;r.layer=layer;
            r.status=probe._traceWasAborted?Result::Aborted:!probe.hit?Result::Miss:owned?Result::Ship:Result::Other;
            r.index=r.serial=0;r.y=0;
            if(probe.hit && !probe._traceWasAborted)
            { r.index=probe.hitObject.index;r.serial=probe.hitObject.serial;r.y=probe.position.y; }
            return r;
        }
        void describe(std::ostream& out,bool retry=false) const
        {
            if(retry) out<<" retryLayers=";
            else out<<" seamBlocked="<<seamBlocked<<" layers=";
            for(int i=0;i<count;++i)
            {
                const Result& r=rows[i];
                if(i) out<<',';
                out<<r.layer<<':'<<r.label()<<':'<<r.index<<':'<<r.serial<<':'<<r.y;
            }
        }
    };

    bool TraceDeckFloor(Building* host,const Ogre::Vector3& pos,int preferredFloor,physHit& bestHit,float maxGap,
        const DeckRigid::Transform* moved=NULL,bool* empty=NULL,DeckFloorTrace* trace=NULL)
    {
        if(empty) *empty=false;
        if(!host || !Vector(pos.x,pos.y,pos.z).finite()) return false;
        const int layers[5]={preferredFloor,3,2,1,0};
        const float probeMinY=pos.y-(std::max)(maxGap+4.0f,24.0f);
        const Ogre::Vector3 probeStart=pos+Ogre::Vector3(0.0f,4.0f,0.0f);
        bool found=false,cleanMiss=true;
        float bestGap=1e9f;
        for(int i=0;i<5;++i)
        {
            bool seen=false;
            for(int j=0;j<i;++j) if(layers[j]==layers[i]) { seen=true; break; }
            if(seen) continue;
            physHit probe(true,true,probeMinY);
            UtilityT::traceFloorHeight(probe,probeStart,layers[i]);
            if(probe.hit || probe._traceWasAborted) cleanMiss=false;
            const bool owned=probe.hit && !probe._traceWasAborted && IsDeckHostOrChild(host,probe.hitObject);
            if(trace) trace->rows[trace->count++]=DeckFloorTrace::classify(layers[i],probe,owned);
            if(!owned) continue;
            const float gap=fabs(probe.position.y-pos.y);
            if(!found || gap<bestGap)
            {
                bestHit=probe;
                bestGap=gap;
                found=true;
                if(i==0 && bestGap<=4.0f) break;
            }
        }
        if(found) return bestGap<=maxGap;
        if(empty) *empty=cleanMiss;
        if(cleanMiss && moved!=NULL)
        {
            static const float seamDx[4]={0.35f,-0.35f,0.0f,0.0f};
            static const float seamDz[4]={0.0f,0.0f,0.35f,-0.35f};
            const float seamMaxGap=(std::min)(maxGap,3.0f);
            bool seamFound=false;
            float seamBestGap=1e9f;
            physHit seamBestHit(true,true,probeMinY);
            for(int si=0;si<4;++si)
            {
                const Ogre::Vector3 offsetStart(pos.x+seamDx[si],pos.y+4.0f,pos.z+seamDz[si]);
                for(int li=0;li<2;++li)
                {
                    const int layer=(li==0)?preferredFloor:0;
                    if(li==1 && preferredFloor==0) continue;
                    physHit probe(true,true,probeMinY);
                    UtilityT::traceFloorHeight(probe,offsetStart,layer);
                    if(trace && (probe.hit || probe._traceWasAborted)) trace->seamBlocked=true;
                    if(!probe.hit || probe._traceWasAborted || !IsDeckHostOrChild(host,probe.hitObject)) continue;
                    const float gap=fabs(probe.position.y-pos.y);
                    if(gap<=seamMaxGap && (!seamFound || gap<seamBestGap))
                    {
                        seamBestHit=probe;
                        seamBestGap=gap;
                        seamFound=true;
                    }
                }
            }
            if(seamFound)
            {
                bestHit=seamBestHit;
                static DWORD s_lastSeamLog=0;
                const DWORD now=GetTickCount();
                if(!s_lastSeamLog || static_cast<DWORD>(now-s_lastSeamLog)>=1000)
                {
                    s_lastSeamLog=now;
                    std::ostringstream sev;
                    sev<<"DECK_SUPPORT_SEAM_RECOVERED feet="<<pos<<" floor="<<preferredFloor
                       <<" hit="<<bestHit.position<<" gap="<<seamBestGap;
                    Record(sev.str());
                }
                return true;
            }
        }
        Vector top;
        if(!cleanMiss || !MainDeckTopAt(host,pos,preferredFloor,moved,top) || top.y<probeStart.y-0.25 ||
            fabs(top.y-pos.y)>maxGap) return false;
        physHit retry(true,true,static_cast<float>(top.y-2.0));
        UtilityT::traceFloorHeight(retry,Ogre::Vector3(pos.x,static_cast<float>(top.y+2.0),pos.z),0);
        if(empty && (retry.hit || retry._traceWasAborted)) *empty=false;
        const bool verified=ExactMainDeckHit(host,retry,top) && fabs(retry.position.y-pos.y)<=maxGap;
        static DWORD lastRetry=0;
        const DWORD now=GetTickCount();
        if(!lastRetry || static_cast<DWORD>(now-lastRetry)>=1000)
        {
            lastRetry=now;
            std::ostringstream ev; ev<<"DECK_MAIN_SUPPORT_RETRY verified="<<verified<<" feet="<<pos
                <<" oldStartY="<<probeStart.y<<" topY="<<top.y<<" hit="<<retry.hit<<" aborted="<<retry._traceWasAborted
                <<" owner="<<retry.hitObject.index<<':'<<retry.hitObject.serial<<" physical="<<retry.position;
            Record(ev.str());
        }
        if(verified) bestHit=retry;
        return verified;
    }

    bool DeckCharacterSupported(Character* c,Building* b)
    {
        CharMovement* m=c?c->getMovement():NULL;
        if(!m || !b || !m->havokCharacter) return false;
        const Ogre::Vector3 p=m->getPosition();
        const Ogre::Aabb bounds=b->getAABB();
        if(!ValidBounds(bounds) || !Vector(p.x,p.y,p.z).finite()) return false;
        const bool inAabb=(fabs(p.x-bounds.mCenter.x)<=bounds.mHalfSize.x+2 &&
            fabs(p.z-bounds.mCenter.z)<=bounds.mHalfSize.z+2);
        if((!inAabb && !PointInsideVehicleBuildXZ(b,p,40.0)) ||
            p.y<bounds.mCenter.y-bounds.mHalfSize.y-120.0f || p.y>bounds.mCenter.y+bounds.mHalfSize.y+380.0f) return false;
        physHit hit(true,true,p.y-14.0f);
        return TraceDeckFloor(b,p,m->getCurrentFloor(),hit,10.0f);
    }

    typedef boost::shared_ptr<NativeDeckCharacter::Context> DeckContext;
    typedef std::vector<DeckContext> DeckMembers;
    struct MemberRecheck
    {
        boost::weak_ptr<NativeDeckCharacter::Context> owner,member;
        DeckMemberRecovery::Window window;
        unsigned int misses;
        bool pending,checked;
        MemberRecheck():misses(0),pending(false),checked(false) {}
        void clear() { owner.reset();member.reset();misses=0;pending=false; }
        void arm(const DeckContext& root,const DeckContext& passenger,unsigned int generation)
        {
            owner=root;member=passenger;misses=0;pending=true;checked=false;
            window.voyage=g_interactionVoyage;window.step=root->shifts;window.memberStep=passenger->shifts;
            window.epoch=generation;window.layout=root->shared->navChildFingerprint;window.stamp=GetTickCount();
        }
    } g_memberRecheck;
    bool FlushDeferredFlightPhysics(Building* ship, const char* reason, const DeckContext& owner = DeckContext());
    float g_deckMembershipTime=0;
    unsigned int g_deckDetailedReport=0;
    void ClearDeckStepCache(HavokCharacter* character=NULL);
    void ClearDeckCharacterPathFailures();

    struct DeckPerformance
    {
        const char* phase; unsigned int interval,samples;
        LARGE_INTEGER frequency;
        double totalMs,maxMs;
        size_t people,edges,snapshotBytes,capacityGrowth,snapshotCreates;
        DeckPerformance(const char* name,unsigned int period) : phase(name),interval(period),samples(0),totalMs(0),maxMs(0),
            people(0),edges(0),snapshotBytes(0),capacityGrowth(0),snapshotCreates(0) { QueryPerformanceFrequency(&frequency); }
        void record(const LARGE_INTEGER& begin)
        {
            LARGE_INTEGER end; QueryPerformanceCounter(&end);
            const double ms=(end.QuadPart-begin.QuadPart)*1000.0/frequency.QuadPart;
            totalMs+=ms; if(ms>maxMs) maxMs=ms;
            if(++samples<interval) return;
            if(g_diagnostics)
            {
                std::ostringstream event; event<<std::fixed<<std::setprecision(3)<<"DECK_PERF phase="<<phase
                    <<" samples="<<samples<<" avgMs="<<totalMs/samples<<" maxMs="<<maxMs<<" passengers="<<people
                    <<" pathEdges="<<edges<<" snapshotBytes="<<snapshotBytes<<" capacityGrowthBytes="<<capacityGrowth
                    <<" snapshotCreates="<<snapshotCreates<<" globalNavRebuilds=0"; Record(event.str());
            }
            samples=0;totalMs=maxMs=0;capacityGrowth=snapshotCreates=0;
        }
    };
    DeckPerformance g_deckStepPerformance("live-step",30),g_deckRosterPerformance("membership",4);
    struct DeckPerformanceScope
    {
        DeckPerformance& performance; LARGE_INTEGER begin;
        explicit DeckPerformanceScope(DeckPerformance& p):performance(p) { QueryPerformanceCounter(&begin); }
        ~DeckPerformanceScope() { performance.record(begin); }
    private: DeckPerformanceScope(const DeckPerformanceScope&); DeckPerformanceScope& operator=(const DeckPerformanceScope&);
    };

    void ClearDeckBuildingBadNodes(Building* host,bool logIfCleared=true)
    {
        static_assert(offsetof(Building,badNodes)==0x300,"Building::badNodes offset contract");
        if(!OwnVehicle(host) || !host->isPhysical()) return;
        std::vector<Building*> children;
        GetCachedDeckChildBuildings(host,reinterpret_cast<intptr_t>(GetModuleHandleW(NULL)),children,false);
        size_t clearedBuildings=0,clearedEntries=0;
        if(ReadableSpan(host,sizeof(Building)) && !host->isDestroyed() && !host->badNodes.empty())
        {
            clearedEntries+=host->badNodes.size();
            host->badNodes.clear();
            ++clearedBuildings;
        }
        for(size_t ci=0;ci<children.size();++ci)
        {
            Building* cb=children[ci];
            if(!cb || !ReadableSpan(cb,sizeof(Building)) || cb->isDestroyed() || cb->badNodes.empty()) continue;
            clearedEntries+=cb->badNodes.size();
            cb->badNodes.clear();
            ++clearedBuildings;
        }
        if(clearedBuildings && logIfCleared)
        {
            static DWORD lastBadNodeLog=0;
            const DWORD now=GetTickCount();
            if(!lastBadNodeLog || static_cast<DWORD>(now-lastBadNodeLog)>=2000UL)
            {
                lastBadNodeLog=now;
                std::ostringstream ev;ev<<"DECK_BAD_NODES_CLEARED buildings="<<clearedBuildings<<" entries="<<clearedEntries;
                Record(ev.str());
            }
        }
    }

    void ClearDeckCharacterPathFailures()
    {
        const std::vector<hand> people=LoadedPlayerCharacters();
        for(size_t i=0;i<people.size();++i)
        {
            Character* c=people[i].getCharacter();
            AI* ai=c?c->getAI():NULL;
            AITaskSytem* tasks=ai?ai->getTaskSystem():NULL;
            if(tasks) tasks->pathFailures.clear();
            CharMovement* m=c?c->getMovement():NULL;
            if(m) NativeDeckCharacter::ResetMovementFailureState(m,m->havokCharacter);
        }
        const DeckMembers members=NativeDeckCharacter::registry.all();
        for(size_t i=0;i<members.size();++i)
        {
            NativeDeckCharacter::Guard lock(members[i]->mutex);
            members[i]->routeIsland.cancel();
            members[i]->workRoute.clear();
        }
        ClearDeckBuildingBadNodes(g_target.getBuilding(),true);
    }

    float VehicleDeckMinY(Building* b)
    {
        if(!b) return -16.0f;
        return TemplateID(b)=="100005-FloatingBaseMovementLab.mod"?(b->pos.y-72.0f):(b->pos.y-16.0f);
    }

    float VehicleDeckMaxY(Building* b)
    {
        return b?(b->pos.y+380.0f):380.0f;
    }

    bool AllowShipInPublicNavMesh()
    {
        return (GangwayOpen() && !GangwayRetracting()) || g_loadRecoveryPending || g_sync.busy();
    }

    void ClearPublicNavIsolation()
    {
        g_publicNavExclude.clear();
        if(!g_inNativeLoad && !g_loadRecoveryPending)
            g_shipAirShadow.clear();
        g_publicNavPurgePending=false;
    }

    void ArmShipAirShadowFromPose(const std::string& templateId,const Ogre::Vector3& pos,
        const Ogre::Quaternion& rot,const std::vector<DeckSave::BuildingRecord>* savedBuildings=NULL)
    {
        if(!_finite(pos.x) || !_finite(pos.y) || !_finite(pos.z)) return;
        const Ogre::Vector3 axis=rot*Ogre::Vector3::UNIT_Z;
        const float heading=static_cast<float>(atan2(axis.x,axis.z));
        const float c=std::cos(heading),s=std::sin(heading);
        DeckAirShadow::LocalBounds lb=DeckAirShadow::BaseLocalBounds(
            templateId=="100005-FloatingBaseMovementLab.mod");
        if(savedBuildings)
        {
            for(size_t i=0;i<savedBuildings->size();++i)
            {
                const DeckSave::Vector& lp=(*savedBuildings)[i].localPosition;
                DeckAirShadow::ExpandLocal(lb,static_cast<float>(lp.x),static_cast<float>(lp.y),
                    static_cast<float>(lp.z),140.0f,16.0f);
            }
        }
        g_shipAirShadow.update(DeckAirShadow::Finalize(pos.x,pos.y,pos.z,c,s,lb));
    }

    void ArmShipAirShadowFromBuilding(Building* b)
    {
        if(!b || !OwnVehicle(b) || !b->isPhysical()) return;
        if(GangwayOpen() && !GangwayRetracting())
        {
            g_shipAirShadow.clear();
            return;
        }
        if(g_inNativeLoad && g_shipAirShadow.isActive())
            return;
        if(!_finite(b->pos.x) || !_finite(b->pos.y) || !_finite(b->pos.z)) return;
        const std::string tpl=TemplateID(b);
        const Ogre::Vector3 axis=b->getOrientation()*Ogre::Vector3::UNIT_Z;
        const float heading=static_cast<float>(atan2(axis.x,axis.z));
        const float c=std::cos(heading),s=std::sin(heading);
        DeckAirShadow::LocalBounds lb=DeckAirShadow::BaseLocalBounds(
            tpl=="100005-FloatingBaseMovementLab.mod");
        const Ogre::Aabb box=b->getAABB();
        if(ValidBounds(box))
        {
            const float bx0=box.mCenter.x-box.mHalfSize.x,bx1=box.mCenter.x+box.mHalfSize.x;
            const float bz0=box.mCenter.z-box.mHalfSize.z,bz1=box.mCenter.z+box.mHalfSize.z;
            const float by0=box.mCenter.y-box.mHalfSize.y;
            DeckAirShadow::ExpandWorld(lb,b->pos.x,b->pos.y,b->pos.z,c,s,bx0,by0,bz0,24.0f,4.0f);
            DeckAirShadow::ExpandWorld(lb,b->pos.x,b->pos.y,b->pos.z,c,s,bx0,by0,bz1,24.0f,4.0f);
            DeckAirShadow::ExpandWorld(lb,b->pos.x,b->pos.y,b->pos.z,c,s,bx1,by0,bz0,24.0f,4.0f);
            DeckAirShadow::ExpandWorld(lb,b->pos.x,b->pos.y,b->pos.z,c,s,bx1,by0,bz1,24.0f,4.0f);
        }
        if(g_loadRecoveryPending && !g_loadSnapshot.buildings.empty())
        {
            for(size_t si=0;si<g_loadSnapshot.buildings.size();++si)
            {
                const DeckSave::Vector& lp=g_loadSnapshot.buildings[si].localPosition;
                DeckAirShadow::ExpandLocal(lb,static_cast<float>(lp.x),static_cast<float>(lp.y),
                    static_cast<float>(lp.z),140.0f,16.0f);
            }
        }
        if(!g_inNativeLoad)
        {
            std::vector<Building*> children;
            GetCachedDeckChildBuildings(b,reinterpret_cast<intptr_t>(GetModuleHandleW(NULL)),children,false);
            for(size_t ci=0;ci<children.size();++ci)
            {
                Building* cb=children[ci];
                if(!cb || cb->isDestroyed()) continue;
                const Ogre::Aabb cbox=cb->getAABB();
                if(ValidBounds(cbox))
                {
                    const float cx0=cbox.mCenter.x-cbox.mHalfSize.x,cx1=cbox.mCenter.x+cbox.mHalfSize.x;
                    const float cz0=cbox.mCenter.z-cbox.mHalfSize.z,cz1=cbox.mCenter.z+cbox.mHalfSize.z;
                    const float cy0=cbox.mCenter.y-cbox.mHalfSize.y;
                    DeckAirShadow::ExpandWorld(lb,b->pos.x,b->pos.y,b->pos.z,c,s,cx0,cy0,cz0,24.0f,4.0f);
                    DeckAirShadow::ExpandWorld(lb,b->pos.x,b->pos.y,b->pos.z,c,s,cx0,cy0,cz1,24.0f,4.0f);
                    DeckAirShadow::ExpandWorld(lb,b->pos.x,b->pos.y,b->pos.z,c,s,cx1,cy0,cz0,24.0f,4.0f);
                    DeckAirShadow::ExpandWorld(lb,b->pos.x,b->pos.y,b->pos.z,c,s,cx1,cy0,cz1,24.0f,4.0f);
                }
                else if(_finite(cb->pos.x) && _finite(cb->pos.y) && _finite(cb->pos.z))
                {
                    DeckAirShadow::ExpandWorld(lb,b->pos.x,b->pos.y,b->pos.z,c,s,
                        cb->pos.x,cb->pos.y,cb->pos.z,140.0f,16.0f);
                }
            }
        }
        g_shipAirShadow.update(DeckAirShadow::Finalize(b->pos.x,b->pos.y,b->pos.z,c,s,lb));
    }

    void UpdateShipAirShadowOnly(Building* b)
    {
        if(!ou) return;
        if(b && OwnVehicle(b) && b->isPhysical())
        {
            ArmShipAirShadowFromBuilding(b);
            return;
        }
        if(!g_inNativeLoad && !g_loadRecoveryPending)
            g_shipAirShadow.clear();
    }

    void RefreshPublicNavIsolation(Building* b)
    {
        UpdateShipAirShadowOnly(b);
        if(!ou || ou->isLoadingFromASaveGame() || !OwnVehicle(b) || !DeckCharacterActive() || AllowShipInPublicNavMesh())
        {
            g_publicNavExclude.clear();
            if(GangwayOpen()) g_origin.reset();
            return;
        }
        std::vector<Building*> children;
        GetCachedDeckChildBuildings(b,reinterpret_cast<intptr_t>(GetModuleHandleW(NULL)),children,false);
        std::vector<TargetKey> list;
        list.reserve(1+children.size());
        list.push_back(TargetKey(b->getHandle()));
        for(size_t ci=0;ci<children.size();++ci)
        {
            Building* cb=children[ci];
            if(cb && !cb->isDestroyed()) list.push_back(TargetKey(cb->getHandle()));
        }
        g_publicNavExclude.set(TargetKey(b->getHandle()),list);
    }

    void TryRunPublicNavPurge(Building* b)
    {
        if(g_origin.pending) g_origin.confirm(b);
        if(!g_publicNavPurgePending || !ou || ou->isLoadingFromASaveGame() || ou->isPaused()) return;
        if(!OwnVehicle(b) || !DeckCharacterActive() || AllowShipInPublicNavMesh()) return;
        if(!ou->navmesh || ou->navmesh->isGenerating() || !ou->physics || !ou->physics->queuesAreClearMT()) return;
        RefreshPublicNavIsolation(b);
        const Ogre::Aabb box=b->getAABB();
        if(!ValidBounds(box)) return;
        const float minY=(std::min)(box.mCenter.y-box.mHalfSize.y-16.0f,VehicleDeckMinY(b)-16.0f);
        const float maxY=(std::max)(box.mCenter.y+box.mHalfSize.y+16.0f,VehicleDeckMaxY(b));
        Ogre::Vector3 lo(box.mCenter.x-box.mHalfSize.x-24.0f,minY,box.mCenter.z-box.mHalfSize.z-24.0f);
        Ogre::Vector3 hi(box.mCenter.x+box.mHalfSize.x+24.0f,maxY,box.mCenter.z+box.mHalfSize.z+24.0f);
        if(TemplateID(b)=="100005-FloatingBaseMovementLab.mod")
        {
            lo.x=(std::min)(lo.x,b->pos.x-860.0f); lo.z=(std::min)(lo.z,b->pos.z-860.0f);
            hi.x=(std::max)(hi.x,b->pos.x+860.0f); hi.z=(std::max)(hi.z,b->pos.z+860.0f);
        }
        const Ogre::Aabb purgeBounds((lo+hi)*0.5f,(hi-lo)*0.5f);
        if(!ValidBounds(purgeBounds)) { g_publicNavPurgePending=false; return; }
        g_origin.begin(b,purgeBounds);
        ou->navmesh->generate(purgeBounds);
        g_publicNavPurgePending=false;
        Record("PUBLIC_NAV_SHIP_PURGE_QUEUED uid="+VehicleUID(b));
    }

    void ClearPrivateCharacter(HavokCharacter* h,bool project)
    {
        if(!h) return;
        h->clearPath(); h->currentFace=h->startingFace=~0U;
        h->boundary.m_size=h->edgeCache.edges.m_size=0; h->edgeCache.radius=0;
        h->positionChanged=true;
        if(project && ou && ou->navmesh) ou->navmesh->projectToNavMesh(h->position,h->currentFace,0.5f);
    }

    void StopDeckCharacter(const char* reason,bool saving)
    {
        g_savedRejoins.clear();g_reviewCrewHandoff=false;
        if(saving && HelmRecovering() && DeckCharacterActive() && !GangwayOpen() && g_origin.confirmed)
            g_origin.reserved=true;
        else g_origin.reset();
        g_freeNotice.clear();g_streamWaiting=false; ResetDriverInput(); ClearPublicNavIsolation();
        DeckContext owner=NativeDeckCharacter::registry.get();
        if(!owner) return;
        NativeDeckCharacter::Guard lock(owner->mutex);
        const DeckMembers members=NativeDeckCharacter::registry.all();
        std::vector<HavokCharacter*> characters;
        for(size_t i=0;i<members.size();++i) characters.push_back(members[i]->character);
        g_freeFlight.stop();
        FlushDeferredFlightPhysics(owner->platform.getBuilding(), "stop_deck_character", owner);
        // Capture every passenger before clearing routing ownership. The owner
        // retains the shared native allocations through the entire handoff.
        FreeFlightHandoff(owner,reason);
        NativeDeckCharacter::registry.clear(); ClearDeckStepCache();
        for(size_t i=0;i<members.size();++i)
        {
            Character* c=members[i]->person.getCharacter(); CharMovement* m=c?c->getMovement():NULL;
            if(m && m->havokCharacter==characters[i]) ClearPrivateCharacter(characters[i],!g_follow.active() && !owner->shifts);
            const DeckWorkRoute::RouteStats& stats=members[i]->workRoute.stats;
            std::ostringstream event; event<<"DECK_CHARACTER_END reason="<<reason<<" character="<<members[i]->person.index<<':'<<members[i]->person.serial
                <<" requests="<<members[i]->requests<<" accepted="<<members[i]->accepted<<" rejected="<<members[i]->rejected
                <<" nativeUpdates="<<members[i]->updates<<" scopedQueries="<<members[i]->queries<<" staleMessages="<<members[i]->staleMessages
                <<" startMiss="<<stats.startMiss<<" goalMiss="<<stats.goalMiss<<" cachedMiss="<<stats.cachedMiss
                <<" invalidGoal="<<stats.invalidGoal<<" nativeFail="<<stats.nativeFail<<" supportedStart="<<stats.assisted
                <<" footingChecks="<<stats.checks<<" footingVerified="<<stats.verified<<" sameSpot="<<stats.vertical
                <<" distance="<<members[i]->distance; Record(event.str());
        }
        std::ostringstream event; event<<"DECK_GROUP_END reason="<<reason<<" passengers="<<members.size()<<" shifts="<<owner->shifts; Record(event.str());
        SetText(g_characterButton,L"全员接入（自动识别）");
    }

    bool DeckMemberNavMeshSupported(const NativeDeckProbe::World& deck,const Ogre::Vector3& p,Vector& hit,unsigned int& key)
    {
        const Vector vp(p.x,p.y,p.z);
        key=deck.closest(vp,hit);
        if(key!=~0U && DeckCharacterPolicy::OnSurface(vp,hit)) return true;
        key=deck.closest(vp,hit,Vector(8.0,36.0,8.0));
        if(key!=~0U && DeckChildMotion::ElevatedTargetAccepted(vp.x,vp.y,vp.z,hit.x,hit.y,hit.z,64.0,-16.0,36.0)) return true;
        key=deck.closest(vp,hit,Vector(18.0,24.0,18.0));
        return key!=~0U && fabs(vp.y-hit.y)<=24.0;
    }

    // Only after a normal navigation miss. Never move the character to this face.
    bool ConfirmedMainDeckFace(const DeckContext& owner,Building* b,const Ogre::Vector3& p,int floor,
        Vector& hit,unsigned int& key,const DeckRigid::Transform* moved=NULL,const physHit* support=NULL)
    {
        Vector top;
        if(!owner || !owner->proxy || !owner->shared || owner->shared->primaryComponent<0 ||
            owner->shared->faceComponents.empty() || !MainDeckTopAt(b,p,floor,moved,top) ||
            !(TargetKey(owner->platform)==TargetKey(b->getHandle()))) return false;
        if(support)
        {
            if(!ExactMainDeckHit(b,*support,top)) return false;
        }
        else
        {
            physHit probe(true,true,static_cast<float>(top.y-2.0));
            UtilityT::traceFloorHeight(probe,Ogre::Vector3(p.x,static_cast<float>(top.y+2.0),p.z),0);
            if(!ExactMainDeckHit(b,probe,top)) return false;
        }
        Vector candidate;
        const unsigned int face=owner->deck.closest(top,candidate,Vector(20.0,2.0,20.0));
        if(face==~0U || !DeckGroundCoherence::MainDeckFace(top,candidate) ||
            !NativeDeckCharacter::HasPrimaryComponent(owner->shared->faceComponents,owner->shared->primaryComponent,face) ||
            !owner->proxy->validateFaceKey(face)) return false;
        key=face; hit=candidate;
        static DWORD lastFace=0;
        const DWORD now=GetTickCount();
        if(!lastFace || static_cast<DWORD>(now-lastFace)>=1000)
        {
            lastFace=now;
            std::ostringstream ev; ev<<"DECK_MAIN_FACE_RECOVERED feet="<<p<<" topY="<<top.y<<" key="<<key
                <<" nearest=("<<hit.x<<','<<hit.y<<','<<hit.z<<") moving="<<(moved!=NULL);
            Record(ev.str());
        }
        return true;
    }

    bool SupportedPassengerFace(const DeckContext& owner,Building* b,CharMovement* m,const Ogre::Vector3& p,Vector& hit,unsigned int& key)
    {
        return DeckMemberNavMeshSupported(owner->deck,p,hit,key) ||
            ConfirmedMainDeckFace(owner,b,p,m->getCurrentFloor(),hit,key);
    }

    bool PointWithinShipAirborneEnvelope(Building* b,const Ogre::Vector3& p)
    {
        if(!b || !Vector(p.x,p.y,p.z).finite()) return false;
        if(p.y<b->pos.y-120.0f || p.y>b->pos.y+380.0f) return false;
        if(PointInsideVehicleBuildXZ(b,p,48.0)) return true;
        const Ogre::Aabb bounds=b->getAABB();
        return ValidBounds(bounds) &&
            fabs(p.x-bounds.mCenter.x)<=bounds.mHalfSize.x+8.0f &&
            fabs(p.z-bounds.mCenter.z)<=bounds.mHalfSize.z+8.0f;
    }

    bool DeckMemberSupportedOrRepaired(const DeckContext& member,Building* b,CharMovement* m,bool allowEnvelopeFallback,bool* missedDirect=NULL)
    {
        if(!member || !m || m->havokCharacter!=member->character) return false;
        HavokCharacter* h=m->havokCharacter;
        const Ogre::Vector3 p=m->getPosition();
        Vector hit; unsigned int hitKey=~0U;
        if(DeckMemberNavMeshSupported(member->deck,p,hit,hitKey)) return true;

        if(missedDirect) *missedDirect=true;
        // Do not gate Havok fallback on currentFace != ~0U / validateFaceKey:
        // during fast climbs/descents currentFace can transiently desync while havok is still squarely on private surface.
        try
        {
            const Vector hp=NativeDeckProbe::Value(NativeDeckProbe::At<TransientSeeds::Point4>(&h->position,0))*10.0;
            if(hp.finite())
            {
                const Ogre::Vector3 havokOgre(static_cast<float>(hp.x),static_cast<float>(hp.y),static_cast<float>(hp.z));
                if(DeckMemberNavMeshSupported(member->deck,havokOgre,hit,hitKey) && fabs(p.y-hp.y)<=36.0)
                {
                    if(hitKey!=~0U && (h->currentFace==~0U || !member->proxy->validateFaceKey(h->currentFace)))
                        h->currentFace=hitKey;
                    return true;
                }
            }
        }
        catch(...) {}

        if(allowEnvelopeFallback && PointWithinShipAirborneEnvelope(b,p))
        {
            const unsigned int repairKey=member->deck.closest(Vector(p.x,p.y,p.z),hit,Vector(36.0,48.0,36.0));
            if(repairKey!=~0U && (h->currentFace==~0U || !member->proxy->validateFaceKey(h->currentFace)))
                h->currentFace=repairKey;
            return true;
        }
        return false;
    }

    bool JoinDeckPassenger(const DeckContext& owner,Character* c,bool supportKnown=false,
                           unsigned int savedFloor=~0U)
    {
        CharMovement* m=c?c->getMovement():NULL; HavokCharacter* h=m?m->havokCharacter:NULL;
        if(!h || !FollowEligible(c) || (!supportKnown && !DeckCharacterSupported(c,owner->platform.getBuilding()))) return false;
        if(NativeDeckCharacter::registry.forCharacter(h)) return true;
        if(h->characterState==HavokCharacter::MANUAL) return false;
        const Ogre::Vector3 p=m->getPosition(),goal=m->destination; Vector hit; unsigned int key=~0U;
        if(savedFloor!=~0U) key=savedFloor;
        else if(!SupportedPassengerFace(owner,owner->platform.getBuilding(),m,p,hit,key)) return false;
        if(owner->shared && owner->shared->primaryComponent>=0 &&
            !NativeDeckCharacter::HasPrimaryComponent(owner->shared->faceComponents,owner->shared->primaryComponent,key))
        {
            Vector pHit; unsigned int pKey=~0U;
            if(NativeDeckCharacter::ProjectToPrimaryComponent(owner->deck,owner->shared->faceComponents,owner->shared->primaryComponent,
                Vector(p.x,p.y,p.z),pHit,pKey))
            { hit=pHit; key=pKey; }
        }
        const bool moving=m->isCurrentlyMoving() || h->pathState==HavokCharacter::WAITING || h->pathState==HavokCharacter::UPDATING;
        DeckContext member(new NativeDeckCharacter::Context(owner,c->getHandle())); member->character=h;
        // Allocate and publish before mutation; pending global replies are now
        // rejected. One conversion of the existing destination at boarding.
        NativeDeckCharacter::registry.add(member);
        NativeDeckCharacter::Scope scope(*member);
        h->clearPath(); h->currentFace=h->startingFace=key; h->pathState=HavokCharacter::NONE;
        NativeDeckCharacter::ResetMovementFailureState(m,h);
        h->boundary.m_size=h->edgeCache.edges.m_size=0; h->edgeCache.radius=0; h->positionChanged=true;
        if(moving) NativeDeckCharacter::Request(h,goal,2);
        std::ostringstream event; event<<"DECK_CHARACTER_ATTACHED character="<<member->person.index<<':'<<member->person.serial
            <<" name=\""<<CharacterLogName(c)<<"\" privateFace="<<key<<" passengers="<<NativeDeckCharacter::registry.count()
            <<" sharedWorld=1 existingMove="<<moving<<" originalUpdate=1 continuousCarry=0"; Record(event.str());
        return true;
    }


    bool ResolveDeckGround(NativeDeckCharacter::Context& c,CharMovement* m,bool mainThread);
    bool CoherentDeckGround(NativeDeckCharacter::Context& c,CharMovement* m)
    { return ResolveDeckGround(c,m,false); }
    bool PendingDeckSeparation(const DeckContext& member,Building* host,CharMovement* m);
    void DetachDeckPassenger(const DeckContext& member,const char* reason)
    {
        HavokCharacter* h=member->character;
        Character* c=member->person.getCharacter(); CharMovement* m=c?c->getMovement():NULL;
        std::ostringstream evidence;
        if(m && m->havokCharacter==h)
        {
            try
            {
                const Vector havok=NativeDeckProbe::Value(NativeDeckProbe::At<TransientSeeds::Point4>(&h->position,0))*10;
                Vector closest;const unsigned int key=member->deck.closest(havok,closest);
                evidence<<" movement="<<m->getPosition()<<" havok=("<<havok.x<<','<<havok.y<<','<<havok.z<<") privateFace="<<key;
                if(key!=~0U) evidence<<" privateFloor=("<<closest.x<<','<<closest.y<<','<<closest.z<<')';
                evidence<<" shifts="<<member->shifts;
            }
            catch(...) { evidence<<" diagnosticUnavailable=1"; }
        }
        NativeDeckCharacter::registry.remove(member); ClearDeckStepCache(h);
        if(m && m->havokCharacter==h) ClearPrivateCharacter(h,true);
        std::ostringstream event; event<<"DECK_CHARACTER_DETACHED character="<<member->person.index<<':'<<member->person.serial
            <<" reason="<<reason<<evidence.str()<<" groupRetained=1"; Record(event.str());
    }

    void SampleEnvelopeAnchor(NativeDeckCharacter::Context& c,Building* host,CharMovement* m,DWORD now);
#include "DeckRejoinRuntime.inc"

    bool RefreshDeckMembers(const DeckContext& owner,bool join)
    {
        if(GangwayGlobalWalkable())
        {
            const DeckMembers active=NativeDeckCharacter::registry.all();
            for(size_t i=0;i<active.size();++i) active[i]->flightFooting.clear();
            g_savedRejoins.clear();return true;
        }
        Building* b=owner->platform.getBuilding();
        const bool sealedShip=!GangwayOpen();
        const DWORD sampleTime=GetTickCount();
        const DeckMembers members=NativeDeckCharacter::registry.all();
        for(size_t i=0;i<members.size();++i)
        {
            Character* c=members[i]->person.getCharacter(); CharMovement* m=c?c->getMovement():NULL;
            if(!sealedShip) members[i]->flightFooting.clear();
            if(m && m->havokCharacter==members[i]->character) ResolveDeckGround(*members[i],m,true);
            try
            {
                if(c && c->inSomething==IN_NOTHING) SampleEnvelopeAnchor(*members[i],b,m,sampleTime);
                else members[i]->envelope.clear();
            }
            catch(...) { members[i]->envelope.clear(); }
            const Ogre::Vector3 p=m?m->getPosition():Ogre::Vector3::ZERO;
            bool navOk=false, floorOk=false;
            if(join && m && m->havokCharacter==members[i]->character)
            {
                navOk=DeckMemberSupportedOrRepaired(members[i],b,m,sealedShip);
                floorOk=DeckCharacterSupported(c,b);
                if(!floorOk && navOk)
                {
                    if(sealedShip) floorOk=PointWithinShipAirborneEnvelope(b,p);
                    if(!floorOk && b && ValidBounds(b->getAABB()))
                    {
                        const Ogre::Aabb bounds=b->getAABB();
                        const bool inAabb=(fabs(p.x-bounds.mCenter.x)<=bounds.mHalfSize.x+2.0f &&
                            fabs(p.z-bounds.mCenter.z)<=bounds.mHalfSize.z+2.0f);
                        floorOk=Vector(p.x,p.y,p.z).finite() &&
                            (inAabb || PointInsideVehicleBuildXZ(b,p,40.0)) &&
                            p.y>=bounds.mCenter.y-bounds.mHalfSize.y-120.0f &&
                            p.y<=bounds.mCenter.y+bounds.mHalfSize.y+380.0f;
                    }
                }
            }
            if(join && sealedShip && (!floorOk || !navOk) && FollowEligible(c) &&
               (PendingDeckSeparation(members[i],b,m) ||
                (g_memberRecheck.pending && g_memberRecheck.member.lock()==members[i] &&
                 m && m->havokCharacter==members[i]->character))) continue;
            if(!m || m->havokCharacter!=members[i]->character || !FollowEligible(c) || (join && (!floorOk || !navOk)))
                DetachDeckPassenger(members[i],"left verified deck or character lifecycle changed");
        }
        if(!join) return true;
        bool all=true;static DWORD lastUnattachedReport=0;const DWORD reportNow=GetTickCount();
        const bool reportUnattached=!lastUnattachedReport || static_cast<DWORD>(reportNow-lastUnattachedReport)>=1000;
        bool reportedUnattached=false;
        const std::vector<hand> candidates=LoadedPlayerCharacters();
        for(size_t i=0;i<candidates.size();++i)
        {
            Character* c=candidates[i].getCharacter();
            CharMovement* m=c?c->getMovement():NULL;
            if(m && NativeDeckCharacter::registry.forCharacter(m->havokCharacter)) continue;
            if(c && DeckCharacterSupported(c,b) && !JoinDeckPassenger(owner,c,true))
            {
                const bool transientManual=m && m->havokCharacter &&
                    DeckCharacterPolicy::DeferInitialJoinForManualState(
                        static_cast<int>(m->havokCharacter->characterState),
                        static_cast<int>(HavokCharacter::MANUAL));
                if(!transientManual) all=false;
                if(reportUnattached)
                {
                    if(transientManual)
                    {
                        std::ostringstream dev; dev<<"DECK_GROUP_DEFERRED_MANUAL character="<<candidates[i].index<<':'<<candidates[i].serial
                            <<" enrolled="<<NativeDeckCharacter::registry.count();
                        Record(dev.str());
                        reportedUnattached=true;
                        continue;
                    }
                    Vector diagHit; unsigned int diagKey=~0U; double diagDistSq=-1.0;
                    if(m)
                    {
                        const Ogre::Vector3 mp=m->getPosition();
                        const Vector vp(mp.x,mp.y,mp.z);
                        diagKey=owner->deck.closest(vp,diagHit,Vector(25.0,25.0,25.0));
                        if(diagKey!=~0U) diagDistSq=(vp-diagHit).dot(vp-diagHit);
                    }
                    std::ostringstream event; event<<"DECK_GROUP_UNATTACHED character="<<candidates[i].index<<':'<<candidates[i].serial
                    <<" eligible="<<FollowEligible(c)<<" enrolled="<<NativeDeckCharacter::registry.count()<<" unlimited=1"
                    <<" state="<<(m && m->havokCharacter?static_cast<int>(m->havokCharacter->characterState):-1)
                    <<" movement="<<(m?m->getPosition():Ogre::Vector3::ZERO)
                    <<" closestKey="<<diagKey<<" closestDistSq="<<diagDistSq;
                    if(diagKey!=~0U) event<<" closest=("<<diagHit.x<<','<<diagHit.y<<','<<diagHit.z<<')';
                    if(m && m->havokCharacter)
                    {
                        const Vector h=NativeDeckProbe::Value(NativeDeckProbe::At<TransientSeeds::Point4>(&m->havokCharacter->position,0))*10.0;
                        event<<" havok=("<<h.x<<','<<h.y<<','<<h.z<<") floor="<<m->getCurrentFloor();
                    }
                    Record(event.str());reportedUnattached=true;
                }
            }
        }
        if(reportedUnattached) lastUnattachedReport=reportNow;
        if(!g_savedRejoins.empty()) ReviewSavedRejoins(owner,b);
        return all;
    }

    void ActivateDeckCharacter(const DeckContext& owner)
    {
        g_freeNotice.clear();
        std::ostringstream attempt; attempt<<"DECK_GROUP_ACTIVATION_BEGIN owner="<<(owner.get()!=NULL)<<" nativeReady="<<NativeDeckCharacter::ready
            <<" gameReady="<<Ready()<<" following="<<g_follow.active()<<" syncBusy="<<g_sync.busy()
            <<" observing="<<g_observingPassengers<<" followHolds="<<g_followRegistry.count<<" loadHolds="<<g_loadHoldRegistry.count; Record(attempt.str());
        if(!owner || !NativeDeckCharacter::ready || !Ready() || g_follow.active() || g_sync.busy() ||
            g_observingPassengers || g_followRegistry.count || g_loadHoldRegistry.count)
        { Record("DECK_GROUP_ACTIVATION_REJECTED reason=game_interfaces_or_passenger_handoff_not_ready");
          SetText(g_status,L"接口或同步后的乘员检查尚未就绪，请稍候再接入。");
          SetText(g_scanStatus,L"全员接入未完成：仍有同步或乘员保护，或接口尚未就绪。原因已记录。"); return; }
        Building* b=g_target.getBuilding();
        if(!b || !owner->sameRotation(b->getOrientation()) || !(TargetKey(owner->platform)==TargetKey(g_target)) ||
            owner->proxy==ou->navmesh || !DeckCharacterPolicy::SamePlatformPose(owner->platformPosition,PositionOf(b)))
        { Record("DECK_GROUP_ACTIVATION_REJECTED reason=platform_pose_or_identity_changed");
          SetText(g_status,L"平台已经变化，请停稳后重新接入。"); SetText(g_scanStatus,L"全员接入未完成：平台位置或身份已变化。"); return; }
        std::ostringstream retained; retained<<"DECK_CHARACTER_RETAINED_CHECK ready="<<owner->deck.sourceReady()
            <<" references="<<owner->deck.sourceReferences()<<" phase=after-worker-cleanup"; Record(retained.str());
        if(!owner->deck.sourceReady())
        { Record("DECK_GROUP_ACTIVATION_REJECTED reason=retained_mesh_source_not_ready");
          SetText(g_status,L"独立网格生命周期检查未通过，未接入。请反馈日志。"); SetText(g_scanStatus,L"全员接入未完成：独立网格生命周期未通过。"); return; }
        NativeDeckCharacter::Guard lock(owner->mutex);
        NativeDeckCharacter::registry.publish(owner,DeckMembers());
        try
        {
            if(!RefreshDeckMembers(owner,true))
            {
                StopDeckCharacter("initial group contains unsupported passengers or exceeds capacity");
                Record("DECK_GROUP_ACTIVATION_REJECTED reason=unsupported_passengers_or_capacity");
                SetText(g_status,L"有乘员未能接入，请检查其支撑与移动状态；平台未移动。");
                SetText(g_scanStatus,L"全员接入未完成，已撤回本次接入；具体乘员见日志。"); return;
            }
        }
        catch(...) { StopDeckCharacter("group activation failed"); throw; }
        ClearDeckCharacterPathFailures();
        RefreshPublicNavIsolation(b);
        if(!AllowShipInPublicNavMesh()) g_publicNavPurgePending=true;
        g_characterReport=g_deckMembershipTime=0;
        std::ostringstream activated; activated<<"DECK_GROUP_ACTIVATED passengers="<<NativeDeckCharacter::registry.count()
            <<" runtime="<<owner->deck.runtimeIndex()<<" liveShiftVerified="<<owner->liveShiftVerified; Record(activated.str());
        SetText(g_characterButton,L"结束甲板模式");
        SetText(g_scanStatus,owner->liveShiftVerified
            ?L"多人甲板模式已接入，自动识别己方乘员。\n可群体跑动、改道，主面板六向按钮控制航行。\n空平台也可移动；支持不限人数。"
            :L"静止甲板模式可用；平移预检未通过，航行未开放。请反馈日志。");
        std::wostringstream status; status<<L"甲板模式已开启，已接入 "<<NativeDeckCharacter::registry.count()<<L" 名乘员。移动距离使用主面板步长。";
        SetText(g_status,status.str());
    }

    bool ShouldResetStaleDeckFloorState(Building* b, Character* c, CharMovement* m, bool allowFloorZeroCheck)
    {
        if(!b || !c || !m || c->inSomething!=IN_NOTHING) return false;
        const Ogre::Vector3 p = m->getPosition();
        const bool nearOpenDeckPlane =
            fabs(p.y - (b->pos.y + 16.0f)) <= 4.0f ||
            fabs(p.y - (b->pos.y - 48.0f)) <= 4.0f;
        if(!nearOpenDeckPlane) return false;
        const hand& inH = c->isIndoors();
        bool staleIndoors = false;
        if(!inH.isNull() && inH.isValid())
        {
            Building* inB = inH.getBuilding();
            staleIndoors = (!inB || !ReadableSpan(inB, sizeof(Building)) || inB->isDestroyed());
        }
        if(!allowFloorZeroCheck) return staleIndoors;
        return staleIndoors || (m->getCurrentFloor() != 0 && inH.isNull());
    }

    struct PendingSwapMember
    {
        DeckContext context;
        HavokCharacter* character;
        unsigned int key;
        bool moving;
        bool resetFloor;
        Ogre::Vector3 goal;
        Ogre::Vector3 resetPos;
    };

    // A rejected candidate did not update the live nav fingerprint. Throttle only
    // retries for this owner and layout, so changes can trigger a new bake.
    boost::weak_ptr<NativeDeckCharacter::Context> g_deferredBakeOwner;
    unsigned long long g_deferredBakeFingerprint=0;
    DWORD g_deferredBakeTime=0;

    void SwapActiveDeckCharacter(const boost::shared_ptr<IndependentWork>& done)
    {
        DeckContext currentOwner=NativeDeckCharacter::registry.get();
        Building* b=g_target.getBuilding();
        if(!done || done->cancelled || !done->error.empty() || !done->result.complete() ||
            !done->characterDeck || !done->characterDeck->deck.sourceReady())
        {
            if(currentOwner && currentOwner->shared && done && TargetKey(currentOwner->platform)==TargetKey(done->target))
            {
                // Never mark an unsuccessful replacement as the active
                // surface. The same layout can retry after the cooldown.
                g_deferredBakeOwner=currentOwner;
                g_deferredBakeFingerprint=done->navFingerprint;
                g_deferredBakeTime=GetTickCount();
            }
            std::ostringstream failEv;
            failEv<<"VEHICLE_DECK_NAVMESH_REBAKE_FAILED error=\""<<(done?done->error:std::string("null_work"))
                  <<"\" valid="<<(done?done->result.valid:0)
                  <<" components="<<(done?done->result.components:0);
            Record(failEv.str());
            return;
        }
        if(!DeckCharacterActive() || !currentOwner || FlightMotionActive() || !b || !OwnVehicle(b) ||
            !(TargetKey(done->target)==TargetKey(g_target)) || !(TargetKey(currentOwner->platform)==TargetKey(g_target)) ||
            (b->pos-done->position).squaredLength()>0.0001f || !currentOwner->sameRotation(b->getOrientation()) ||
            !ou || !ou->physics || !ou->physics->queuesAreClearMT() || (ou->navmesh && ou->navmesh->isGenerating()))
        {
            Record("VEHICLE_DECK_NAVMESH_REBAKE_SKIPPED reason=state_or_pose_busy");
            return;
        }
        std::vector<Building*> completed;
        CollectCompletedDeckNavBuildings(b,done->characterDeck->api.base,completed);
        if(ComputeDeckNavChildFingerprint(b,completed)!=done->navFingerprint)
        {
            Record("VEHICLE_DECK_NAVMESH_REBAKE_SKIPPED reason=fingerprint_changed");
            return;
        }

        const DeckContext newOwner=done->characterDeck;
        if(currentOwner->shared)
        {
            newOwner->shared->colliderLifetime=currentOwner->shared->colliderLifetime;
            newOwner->shared->shapePoses.clear();
            newOwner->shared->childFingerprint=currentOwner->shared->childFingerprint;
        }
        newOwner->shared->navChildFingerprint=done->navFingerprint;
        newOwner->shared->workLayoutVerified=done->skyDeck;
        newOwner->shifts=currentOwner->shifts;
        newOwner->liveShiftVerified=currentOwner->liveShiftVerified;
        newOwner->liveRigidVerified=currentOwner->liveRigidVerified;
        newOwner->actorPoseVerified=currentOwner->actorPoseVerified;
        InvalidateDeckChildCache();

        const DeckMembers oldMembers=NativeDeckCharacter::registry.all();
        DeckMembers newMembers;
        std::vector<PendingSwapMember> pending;
        newMembers.reserve(oldMembers.size());
        pending.reserve(oldMembers.size());
        for(size_t i=0;i<oldMembers.size();++i)
        {
            const DeckContext& oldM=oldMembers[i];
            Character* c=oldM->person.getCharacter();
            CharMovement* m=c?c->getMovement():NULL;
            HavokCharacter* h=m?m->havokCharacter:NULL;
            if(!h || h!=oldM->character || !FollowEligible(c)) continue;
            const Ogre::Vector3 p=m->getPosition();
            Vector hit; unsigned int key=~0U;
            const bool supported=DeckCharacterSupported(c,b);
            if(!supported || !SupportedPassengerFace(newOwner,b,m,p,hit,key) || key==~0U)
            {
                Vector top;
                if(MainDeckTopAt(b,p,m->getCurrentFloor(),NULL,top))
                {
                    g_deferredBakeOwner=currentOwner;
                    g_deferredBakeFingerprint=done->navFingerprint;
                    g_deferredBakeTime=GetTickCount();
                    std::ostringstream ev; ev<<"VEHICLE_DECK_NAVMESH_REBAKE_DEFERRED character="<<oldM->person.index<<':'<<oldM->person.serial
                        <<" physical="<<supported<<" movement="<<p<<" retained="<<oldMembers.size()<<" retryMs=15000";
                    Record(ev.str());
                    return;
                }
                continue;
            }
            if(newOwner->shared && newOwner->shared->primaryComponent>=0 &&
                !NativeDeckCharacter::HasPrimaryComponent(newOwner->shared->faceComponents,newOwner->shared->primaryComponent,key))
            {
                Vector pHit; unsigned int pKey=~0U;
                if(NativeDeckCharacter::ProjectToPrimaryComponent(newOwner->deck,newOwner->shared->faceComponents,
                    newOwner->shared->primaryComponent,Vector(p.x,p.y,p.z),pHit,pKey))
                { hit=pHit; key=pKey; }
            }
            PendingSwapMember item;
            item.context.reset(new NativeDeckCharacter::Context(newOwner,oldM->person));
            item.context->character=h;
            item.context->requests=oldM->requests;
            item.context->accepted=oldM->accepted;
            item.context->rejected=oldM->rejected;
            item.context->updates=oldM->updates;
            item.context->queries=oldM->queries;
            item.character=h;
            item.key=key;
            item.moving=m->isCurrentlyMoving() || h->pathState==HavokCharacter::WAITING || h->pathState==HavokCharacter::UPDATING;
            item.resetFloor=ShouldResetStaleDeckFloorState(b,c,m,true);
            item.goal=m->destination;
            item.resetPos=Ogre::Vector3(p.x,static_cast<float>(hit.y),p.z);
            newMembers.push_back(item.context);
            pending.push_back(item);
        }

        g_coverageLocal=done->samples;
        g_coverageTarget=TargetKey(g_target);
        g_coverageChecked=false;
        g_coverageMissing=0;
        {
            std::vector<Vector> seeds;
            const Vector base(b->pos.x,b->pos.y,b->pos.z);
            for(size_t i=0;i<done->samples.size();++i) seeds.push_back(base+done->samples[i]);
            g_deckSeeds.replace(seeds,TargetKey(g_target),b->getAABB());
        }

        NativeDeckCharacter::registry.publish(newOwner,newMembers);
        for(size_t i=0;i<pending.size();++i)
        {
            PendingSwapMember& item=pending[i];
            NativeDeckCharacter::Scope scope(*item.context);
            Character* sc=item.context->person.getCharacter();
            CharMovement* sm=sc?sc->getMovement():NULL;
            if(item.resetFloor && sc && sc->inSomething==IN_NOTHING)
            {
                sc->notifyIndoors(hand());
                if(sm) sm->_setPositionAndTeleport(item.resetPos,0);
            }
            item.character->clearPath();
            item.character->currentFace=item.character->startingFace=item.key;
            item.character->boundary.m_size=item.character->edgeCache.edges.m_size=0;
            item.character->edgeCache.radius=0;
            item.character->pathState=HavokCharacter::NONE;
            NativeDeckCharacter::ResetMovementFailureState(sm,item.character);
            item.character->positionChanged=true;
            if(item.moving) NativeDeckCharacter::Request(item.character,item.goal,2);
        }
        for(size_t i=0;i<oldMembers.size();++i)
        {
            Character* c=oldMembers[i]->person.getCharacter();
            CharMovement* m=c?c->getMovement():NULL;
            if(m && m->havokCharacter && !NativeDeckCharacter::registry.forCharacter(m->havokCharacter))
                ClearPrivateCharacter(m->havokCharacter,true);
        }

        ClearDeckCharacterPathFailures();
        std::ostringstream rebakeEv;
        rebakeEv<<"VEHICLE_DECK_NAVMESH_REBAKED host="<<VehicleUID(b)
                <<" buildings="<<done->contentBuildings.size()
                <<" interiors="<<done->interiorCount
                <<" faces="<<done->mesh.polygons.size()
                <<" components="<<done->result.components
                <<" childSeeds="<<done->extraSeeds.size()
                <<" covered="<<done->childSeedsCovered
                <<" connected="<<done->childSeedsConnected
                <<" passengers="<<pending.size();
        Record(rebakeEv.str());
    }

    void ToggleDeckCharacter(MyGUI::WidgetPtr)
    {
        if(DeckCharacterActive())
        {
            StopDeckCharacter("user ended deck mode");
            SetText(g_scanStatus,L"甲板模式已结束，正在交回普通世界导航。");
            SetText(g_status,L"已结束甲板模式，等待普通导航同步。"); return;
        }
        if(!NativeDeckCharacter::ready || !Ready())
        { SetText(g_status,L"人物接入接口未就绪，请反馈日志。"); return; }
        if(ControlsBlocked() || g_follow.active() || g_auto.pending()) return;
        if(g_observingPassengers || g_followRegistry.count || g_loadHoldRegistry.count)
        { SetText(g_status,L"请等待同步后的乘员检查完成，再接入。"); return; }
        // The request kind is independent of the current passenger count.
        StartIndependentDeckRequest(true,true);
    }

    void RefreshDeckChildrenPlacementOffsets(Building* host)
    {
        if(!host || !OwnVehicle(host) || !host->isPhysical()) return;
        std::vector<Building*> childBuildings;
        GetCachedDeckChildBuildings(host,reinterpret_cast<intptr_t>(GetModuleHandleW(NULL)),childBuildings,false);
        for(size_t ci=0;ci<childBuildings.size();++ci)
        {
            Building* cb=childBuildings[ci];
            if(!cb || cb->isDestroyed() || cb->isFurnitureOf || !cb->isInsideBuilding.isNull() || !cb->getMountedBuilding().isNull()) continue;
            float cOff=0.0f,cGnd=0.0f;
            if(PlacementOffset(cb->pos,cOff,cGnd)) cb->heightAboveGround=cOff;
        }
    }

    static bool g_virtualPickReady = false;
    static volatile LONG g_flightPickThread=0;
    // Native building callbacks can run off-thread. Publish only two packed
    // floats, never the deck state or a pointer to a Building.
    static __declspec(align(8)) volatile LONG64 g_flightCenter=0;
    static volatile LONG g_watchFlightCenter=0;
    void PublishFlightCenter(Building* ship)
    {
        const float xz[2]={ship->pos.x,ship->pos.z};
        LONG64 bits=0;
        std::memcpy(&bits,xz,sizeof(bits));
        InterlockedExchange64(&g_flightCenter,bits);
        InterlockedExchange(&g_watchFlightCenter,1);
    }
    unsigned int g_sceneChecks=0;
    struct DeferredFlightPhysicsState
    {
        struct ActorEntry : DeckParkedReturn::Saved
        {
            Building* building;
            hand owner;
        };
        struct PickEntry
        {
            Building* building;
            hand handle;
            hand hitHandle;
            int physxGroup;
            int hitGroup;
            void* shape;
        };
        struct PickResult
        {
            size_t entry;
            double distance;
            Vector normal;
        };
        bool active;
        hand host;
        LONG childEpoch;
        Vector capturedShipPos;
        Ogre::Quaternion capturedShipRot;
        boost::shared_ptr<ColliderLifetime::Token> lifetime;
        std::set<Building*> buildings;
        DynamicPointerIndex actorIndex;
        DynamicPointerIndex shapeIndex;
        std::vector<ActorEntry> entries;
        std::vector<PickEntry> pickEntries;
        DeckQueryWorld::Fixtures localWorld;
        DeckFixtureHull::Hull hull;
        DeckSceneProbe::Batch probe;
        unsigned int probeBusy;
        std::vector<size_t> candidates;
        std::vector<PickResult> results;
        unsigned int rays,shapeTests,hits,busy,localRays,convexPicks,localMisses;
        void accept(size_t id,const DeckFlightDeferral::RayHit& rh,const DeckRigid::Transform& toWorld,double limit)
        {
            if(!rh.hit || !(rh.distance>=0 && rh.distance<limit) || !rh.localNormal.finite()) return;
            const bool same=!results.empty() && pickEntries[results.back().entry].building==pickEntries[id].building;
            if(same && rh.distance>=results.back().distance) return;
            PickResult result={id,rh.distance,toWorld.direction(rh.localNormal)};
            if(same) results.back()=result;
            else results.push_back(result);
        }
        bool nativeOnly;
        bool current(Building* ship) const
        {
            return !active || (lifetime && lifetime->clean() && ship && TargetKey(host)==TargetKey(ship->getHandle()) &&
                childEpoch==InterlockedCompareExchange(&g_deckFlightChildEpoch,0,0));
        }
        void keepNative(Building* ship,LONG epoch)
        {
            resetData();
            host=ship->getHandle();
            childEpoch=epoch;
            nativeOnly=true;
            PublishFlightCenter(ship);
        }
        NativeShapePose::References shapeRefs;
        NativeShapePose::Snapshot shapeSnap;
        DeferredFlightPhysicsState()
            : active(false), childEpoch(-1), capturedShipRot(Ogre::Quaternion::IDENTITY),
              rays(0),shapeTests(0),hits(0),busy(0),localRays(0),convexPicks(0),localMisses(0),nativeOnly(false) {}
        void resetData()
        {
            InterlockedExchange(&g_flightPickThread,0);
            InterlockedExchange(&g_watchFlightCenter,0);
            active = nativeOnly = false;
            rays=shapeTests=hits=busy=localRays=convexPicks=localMisses=0;
            host = hand();
            childEpoch = -1;
            capturedShipPos = Vector();
            capturedShipRot = Ogre::Quaternion::IDENTITY;
            lifetime.reset();
            buildings.clear();
            actorIndex.clear();
            shapeIndex.clear();
            entries.clear();
            pickEntries.clear();localWorld.clear();
            hull.reset();probe.reset();probeBusy=0;
            candidates.clear();
            results.clear();
            shapeRefs.clear();
            shapeSnap.clear();
        }
    } g_deferredFlight;
    void PrepareDeckQueries()
    {
        DeferredFlightPhysicsState& f=g_deferredFlight;
        DeckQueryWorld::Fixtures& space=f.localWorld;
        if(!f.active || !space.pending() || f.pickEntries.size()!=space.surfaces.size() ||
           !f.lifetime || !f.lifetime->clean() || !ou || !ou->physics || ou->isLoadingFromASaveGame() ||
           f.childEpoch!=InterlockedCompareExchange(&g_deckFlightChildEpoch,0,0) ||
           static_cast<DWORD>(InterlockedCompareExchange(&g_flightPickThread,0,0))!=GetCurrentThreadId() ||
           !(TargetKey(f.host)==TargetKey(g_target))) return;
        LARGE_INTEGER begin,now,freq;
        if(!QueryPerformanceFrequency(&freq) || !QueryPerformanceCounter(&begin) || freq.QuadPart<=0) return;
        NativePlatformMotion::TryLock gate;
        if(!gate.locked() || !ou->physics->queuesAreClearMT()) return;
        const Vector pivot=f.capturedShipPos+DeckFlightDeferral::ParkOffset();
        for(unsigned int i=0;i<24 && space.pending();++i)
        {
            if(i && (!QueryPerformanceCounter(&now) || now.QuadPart-begin.QuadPart>=freq.QuadPart/8000)) break;
            size_t id=0;Vector start,d;
            const bool replay=space.waiting!=0;
            if(replay ? !space.take(id,start,d) : !space.next(id,start,d)) continue;
            DeckSurface::Surface& s=space.surfaces[id];
            DeckSurface::Detail detail;
            DeckSurface::RayHit hit;bool inside=false;
            if(!space.sample(s,start,d,hit,inside,detail,replay)) continue;
            ColliderLifetime::Lock sources;
            if(!f.lifetime->clean() || f.childEpoch!=InterlockedCompareExchange(&g_deckFlightChildEpoch,0,0)) return;
            const DeckSurface::RayHit native=NativeFlightPick::cast(f.pickEntries[id].shape,pivot+start,d);
            if(replay) ++space.replays;else ++space.samples;
            s.observe(start,d,hit,native,&detail,inside,replay);
        }
    }

    // Never create an SDK scene from the mouse hook. A bounded replay runs at the
    // frame boundary while native simulation is excluded by the existing gate.
    void CompareDeckScene()
    {
        DeferredFlightPhysicsState& f=g_deferredFlight;
        if(!f.probe.ready() || !f.active || !f.lifetime || !f.lifetime->clean() ||
           f.childEpoch!=InterlockedCompareExchange(&g_deckFlightChildEpoch,0,0) ||
           static_cast<DWORD>(InterlockedCompareExchange(&g_flightPickThread,0,0))!=GetCurrentThreadId() ||
           !(TargetKey(f.host)==TargetKey(g_target)) || !ou || !ou->physics || ou->isLoadingFromASaveGame()) return;
        DeckSceneProbe::Report report;const char* status="exception";
        LARGE_INTEGER start,end,freq;
        if(!QueryPerformanceFrequency(&freq) || !freq.QuadPart || !QueryPerformanceCounter(&start)) return;
        {
            NativePlatformMotion::TryLock gate;
            if(!gate.locked() || !ou->physics->queuesAreClearMT()) return;
            try
            {
                ColliderLifetime::Lock sources;
                if(!f.lifetime->clean() || f.pickEntries.size()!=f.probe.count ||
                    f.probe.count>DeckSceneProbe::MAX_SHAPES) return;
                DeckSceneProbe::Borrow shapes;
                shapes.pivot=f.capturedShipPos+DeckFlightDeferral::ParkOffset();
                for(size_t i=0;i<f.pickEntries.size();++i) shapes.shapes[i]=f.pickEntries[i].shape;
                status=DeckSceneProbe::Compare(f.probe,report,&shapes);
            }
            catch(...) { status="exception"; }
        }
        QueryPerformanceCounter(&end);
        const double us=double(end.QuadPart-start.QuadPart)*1e6/double(freq.QuadPart);
        if(!strcmp(status,"busy") && ++f.probeBusy<4) return;
        const bool ok=!strcmp(status,"compared");
        std::ostringstream ev;ev<<"DECK_LOCAL_SCENE status="<<status<<" boxes="<<f.probe.count
            <<" seen="<<f.probe.seen<<" rays="<<f.probe.n<<" positive="<<f.probe.positive<<" matched="<<report.matched
            <<" missing="<<report.missing<<" extra="<<report.extra<<" before="<<report.before<<" after="<<report.after
            <<" elapsedUs="<<us<<" mode=surface_audit cloned="<<report.cloned<<" exactRays="<<report.exactRays
            <<" exactHits="<<report.exactHits<<" exactMatches="<<report.exactMatches<<" normalMatches="<<report.normalMatches
            <<" requested="<<report.requested<<" cloneFailures="<<report.failed<<" skippedRays="<<report.skipped
            <<" failedType="<<(report.firstFailedType==~0u?-1:int(report.firstFailedType));
        ++g_sceneChecks;
        if(!ok || us>4000 || report.missing || report.extra) g_sceneChecks=2;
        f.probe.reset();
        Record(ev.str());
    }


    bool FindBuildingPickInfo(Building* cb,const NativeShapePose::Shape& source,
        DeferredFlightPhysicsState::PickEntry& pe)
    {
        void* shape=source.native;
        NativeVehicleCollision::Method(shape,NativeFlightPick::FLAGS);
        NativeVehicleCollision::Method(shape,NativeFlightPick::GROUP);
        NativeVehicleCollision::Method(shape,NativeFlightPick::BOUNDS);
        NativeVehicleCollision::Method(shape,NativeFlightPick::RAYCAST);
        if(NativeFlightPick::disabled(shape)) return false;
        pe.building=cb;
        pe.handle=cb->getHandle();
        pe.shape=shape;
        pe.physxGroup=NativeFlightPick::group(shape);
        void* ud=NativeDeckProbe::At<void*>(source.actor,8);
        if(!ud || !ReadableSpan(ud,0x24) || pe.physxGroup>=32) return false;
        const hand& h=NativeDeckProbe::At<hand>(ud,0);
        pe.hitGroup=NativeDeckProbe::At<int>(ud,0x20);
        if(h.isNull() || !(TargetKey(h)==TargetKey(pe.handle)) || pe.hitGroup<0 || pe.hitGroup>=32) return false;
        pe.hitHandle=h;
        return true;
    }

    bool IsDeferredFlightBuilding(Building* cb)
    {
        return g_deferredFlight.active && cb && g_deferredFlight.buildings.find(cb) != g_deferredFlight.buildings.end();
    }

    bool ShouldBumpDeferredFlightChildEpoch(Building* self)
    {
        if(!InterlockedCompareExchange(&g_watchFlightCenter,0,0) || !self || !ReadableSpan(self, sizeof(Building)))
            return false;
        if(VehicleCatalog::Drivable(TemplateID(self)))
            return true;
        const LONG64 bits=InterlockedCompareExchange64(&g_flightCenter,0,0);
        float xz[2];
        std::memcpy(xz,&bits,sizeof(bits));
        const double dx = static_cast<double>(self->pos.x) - xz[0];
        const double dz = static_cast<double>(self->pos.z) - xz[1];
        return (dx * dx + dz * dz) <= (1500.0 * 1500.0);
    }

    bool IsPureFixtureClassType(BuildingClassType bclass)
    {
        return bclass == BCTYPE_STORAGE || bclass == BCTYPE_PRODUCTION || bclass == BCTYPE_RESEARCH ||
               bclass == BCTYPE_CRAFTING || bclass == BCTYPE_ITEM_FURNACE || bclass == BCTYPE_LIGHT ||
               bclass == BCTYPE_FARM || bclass == BCTYPE_USABLE;
    }

    bool IsStructuralBuildingCategory(Building* cb)
    {
        if(!cb) return false;
        GameData* d = cb->data;
        if(!d || !ReadableSpan(d, sizeof(GameData))) return false;
        const boost::unordered::unordered_map<std::string, std::string, boost::hash<std::string>, std::equal_to<std::string>,
            Ogre::STLAllocator<std::pair<std::string const, std::string>, Ogre::GeneralAllocPolicy> >::const_iterator it =
            d->sdata.find("building category");
        if(it == d->sdata.end()) return false;
        const std::string& cat = it->second;
        return cat == "BUILDINGS" || cat == "WALLS" || cat == "DEFENCE" || cat == "DOORS" || cat == "EXTERIOR";
    }

    void InvalidateDeckCollisionCache(const DeckContext& owner)
    {
        if(!owner || !owner->shared) return;
        owner->shared->colliderLifetime.reset();
        owner->shared->shapePoses.clear();
        owner->shared->childFingerprint = 0;
        NativeVehicleCollision::InvalidateProxies();
    }

    // Reacquire through the current building. The only stored pointers used
    // during partial teardown are equality keys in the retirement journal.
    struct LiveParkedActor
    {
        Building* building;
        intptr_t base;
        bool farm;
        bool contains(PhysicsCollection* c,void* h) const
        {
            if(!c || !ReadableSpan(c,sizeof(PhysicsCollection))) return false;
            const lektor<SimplePhysXEntity*>& a=c->parts;
            if(!a.count || a.count>64 || a.count>a.maxSize || a.maxSize>65536 ||
               !a.stuff || !ReadableSpan(a.stuff,a.count*sizeof(void*))) return false;
            for(unsigned int i=0;i<a.count;++i) if(a.stuff[i]==h) return true;
            return false;
        }
        void* find(void* hull,void* actor) const
        {
            using NativeDeckProbe::At;
            if(!building || !ReadableSpan(building,sizeof(Building)) || !building->physical) return NULL;
            bool found=building->triggerVolume==hull || contains(building->physical,hull);
            if(!found && building->myInterior && ReadableSpan(building->myInterior,0x168) &&
               At<void*>(building->myInterior,0)==building)
                found=contains(At<PhysicsCollection*>(building->myInterior,0x10),hull);
            if(!found && farm && ReadableSpan(building,0x508)) found=At<void*>(building,0x500)==hull;
            bool door=false;
            if(!found || !ReadableSpan(hull,0x6C) ||
               !NativePlatformMotion::AcceptedHullVtable(At<intptr_t>(hull,0),base,door) || door) return NULL;
            NativeColliderState::LoadedArray a;
            a.loaded=At<unsigned char>(hull,0x11)!=0;a.staticCollider=At<unsigned char>(hull,0x68)!=0;
            a.constructionPending=At<void*>(hull,8)!=NULL;
            a.count=At<unsigned int>(hull,0x58);a.capacity=At<unsigned int>(hull,0x5C);
            void** list=At<void**>(hull,0x60);a.pointersAvailable=list!=NULL;
            if(a.rejection() || !a.count || !ReadableSpan(list,a.count*sizeof(void*))) return NULL;
            for(unsigned int i=0;i<a.count;++i)
                if(list[i]==actor && ReadableSpan(list[i],0x10)) return list[i];
            return NULL;
        }
    };

    size_t ReturnLiveFixtures(const DeckRigid::Transform& delta)
    {
        DeferredFlightPhysicsState& f=g_deferredFlight;
        if(!f.lifetime || !DeckSurface::Supported() || !ou || !ou->physics || ou->isLoadingFromASaveGame()) return 0;
        size_t restored=0;
        for(size_t i=0;i<f.entries.size();++i)
        {
            const DeferredFlightPhysicsState::ActorEntry& e=f.entries[i];
            try
            {
                Building* cb=e.owner.getBuilding();
                if(!cb || cb!=e.building || !ReadableSpan(cb,sizeof(Building)) || cb->isDestroyed() || !cb->isPhysical() ||
                   !(TargetKey(cb->getHandle())==TargetKey(e.owner))) continue;
                LiveParkedActor live={cb,reinterpret_cast<intptr_t>(GetModuleHandleW(NULL)),cb->getBuildingClass()==BCTYPE_FARM};
                if(DeckParkedReturn::restore(*f.lifetime,f.shapeRefs,e,delta,live)) ++restored;
            }
            catch(...) { /* An unavailable owner must not abandon the rest of the vessel. */ }
        }
        return restored;
    }

    bool FlushDeferredFlightPhysics(Building* ship, const char* reason, const DeckContext& owner)
    {
        if(g_deferredFlight.nativeOnly) { g_deferredFlight.resetData();return true; }
        if(!g_deferredFlight.active) return true;
        InterlockedExchange(&g_flightPickThread,0);
        // A switch of control must never restore parked actors onto another ship.
        ship=g_deferredFlight.host.getBuilding();
        std::ostringstream metrics;
        metrics<<" pickRays="<<g_deferredFlight.rays<<" shapeTests="<<g_deferredFlight.shapeTests
               <<" pickHits="<<g_deferredFlight.hits<<" pickBusy="<<g_deferredFlight.busy
               <<" localRays="<<g_deferredFlight.localRays<<" convexPicks="<<g_deferredFlight.convexPicks
               <<" localMisses="<<g_deferredFlight.localMisses
               <<" directNormals="<<g_deferredFlight.localWorld.directHits<<" warmRays="<<g_deferredFlight.localWorld.samples
               <<" replayRays="<<g_deferredFlight.localWorld.replays;
        unsigned int supported=0,compared=0,used=0,rejected=0,smoothCount=0;
        for(size_t j=0;j<g_deferredFlight.localWorld.surfaces.size();++j)
        {
            const DeckSurface::Surface& s=g_deferredFlight.localWorld.surfaces[j];
            supported+=s.kind!=DeckSurface::Surface::NONE;compared+=s.checks;
            used+=s.reused;rejected+=s.failed;smoothCount+=s.smooth;
        }
        metrics<<" localShapes="<<supported<<" preciseChecks="<<compared<<" preciseUsed="<<used
               <<" preciseDisabled="<<rejected<<" smoothNormals="<<smoothCount;
        size_t restored = 0,survivors=0;
        const size_t expected=g_deferredFlight.entries.size();
        bool staleLifetime = false;
        {
            NativePlatformMotion::Lock lock;
            if(g_deferredFlight.lifetime && ship && ReadableSpan(ship, sizeof(Building)) &&
               !ship->isDestroyed() && ship->isPhysical() && TargetKey(ship->getHandle())==TargetKey(g_deferredFlight.host))
            {
                const Ogre::Quaternion curRot = ship->getOrientation();
                const Ogre::Quaternion diff = curRot * g_deferredFlight.capturedShipRot.Inverse();
                const Ogre::Vector3 fwd = diff * Ogre::Vector3::UNIT_Z;
                const double deltaYaw = std::atan2(static_cast<double>(fwd.x), static_cast<double>(fwd.z));
                const DeckRigid::Transform shipDelta(g_deferredFlight.capturedShipPos, PositionOf(ship), deltaYaw);
                const bool rotating = std::fabs(deltaYaw) >= 1e-9;
                {
                    ColliderLifetime::Lock sources;
                    staleLifetime=!g_deferredFlight.lifetime->clean();
                    if(!staleLifetime)
                    {
                        for(size_t i=0;i<expected;++i)
                        {
                            const DeferredFlightPhysicsState::ActorEntry& e=g_deferredFlight.entries[i];
                            Vector worldPos;DeckRigid::Matrix worldRot;
                            DeckFlightDeferral::RestoreWorldPose(shipDelta,e.capturedPos,e.capturedRot,worldPos,worldRot);
                            if(rotating) NativePlatformMotion::SetOrientation(e.actor,worldRot);
                            NativePlatformMotion::SetPosition(e.actor,worldPos);
                            ++restored;
                        }
                        g_deferredFlight.shapeSnap.apply(false);
                    }
                }
                if(staleLifetime) restored=survivors=ReturnLiveFixtures(shipDelta);
            }
            else
            {
                staleLifetime = true;
            }
            g_deferredFlight.resetData();
        }
        InvalidateDeckCollisionCache(owner ? owner : NativeDeckCharacter::registry.get());
        std::ostringstream ev;
        ev << "DECK_FLIGHT_DEFERRAL_FLUSH reason=" << (reason ? reason : "unknown")
           << " restoredActors=" << restored << " survivors="<<survivors<<" notRestored="<<(expected-restored)<<" stale=" << (staleLifetime ? 1 : 0)<<metrics.str();
        Record(ev.str());
        return !staleLifetime && restored==expected;
    }

    void BeginDeferredFlightPhysics(const DeckContext& owner, Building* ship)
    {
        if(g_deferredFlight.active || !owner || !ship || !ship->isPhysical() || !NativeRigidApi::ready || !g_virtualPickReady) return;
        const LONG initialEpoch=InterlockedCompareExchange(&g_deckFlightChildEpoch,0,0);
        if(g_deferredFlight.nativeOnly && g_deferredFlight.childEpoch==initialEpoch &&
           TargetKey(g_deferredFlight.host)==TargetKey(ship->getHandle())) return;
        const LONG physicalEpoch=InterlockedCompareExchange(&g_deckChildPhysicalEpoch,0,0);
        std::vector<Building*> children;
        GetCachedDeckChildBuildings(ship, owner->api.base, children, false);
        if(children.empty()) { g_deferredFlight.keepNative(ship,initialEpoch);return; }

        std::vector<DeckFlightDeferral::PropInfo> props;
        props.reserve(children.size());
        for(size_t i = 0; i < children.size(); ++i)
        {
            Building* cb = children[i];
            if(!cb || cb->isDestroyed() || !cb->isPhysical()) continue;
            const Ogre::Aabb cab = cb->getAABB();
            if(!ValidBounds(cab)) continue;
            const std::string tmpl = TemplateID(cb);
            DeckFlightDeferral::PropInfo info;
            info.index = i;
            info.bounds = DeckFlightDeferral::BoxInfo(
                cab.mCenter.x - cab.mHalfSize.x, cab.mCenter.x + cab.mHalfSize.x,
                cab.mCenter.y - cab.mHalfSize.y, cab.mCenter.y + cab.mHalfSize.y,
                cab.mCenter.z - cab.mHalfSize.z, cab.mCenter.z + cab.mHalfSize.z);
            info.isHostVehicle = (cb == ship);
            info.isDrivable = VehicleCatalog::Drivable(tmpl);
            info.isGangwayWinch = VehicleCatalog::GangwayWinch(tmpl);
            const BuildingClassType bclass = cb->getBuildingClass();
            info.hasInterior = (cb->myInterior != NULL || cb->hasInterior() || cb->getNumInternalBuildings() > 0 || bclass == BCTYPE_SHELL_WITH_INTERIOR);
            info.isDoor = (cb->imADoor || cb->isDoor() || bclass == BCTYPE_DOOR || bclass == BCTYPE_GATEWAY);
            info.isTurret = (bclass == BCTYPE_TURRET);
            info.isFurnitureOf = (cb->isFurnitureOf != NULL);
            info.isInsideBuilding = !cb->isInsideBuilding.isNull();
            info.isPureFixtureClass = IsPureFixtureClassType(bclass);
            info.isStructuralCategory = IsStructuralBuildingCategory(cb);
            props.push_back(info);
        }
        std::vector<DeckFlightDeferral::Vector> crewPositions;
        const DeckMembers members = NativeDeckCharacter::registry.all();
        crewPositions.reserve(members.size());
        for(size_t i = 0; i < members.size(); ++i)
        {
            Character* c = members[i]->person.getCharacter();
            CharMovement* m = c ? c->getMovement() : NULL;
            if(!m) continue;
            const Ogre::Vector3 cp = m->getPosition();
            crewPositions.push_back(DeckFlightDeferral::Vector(cp.x, cp.y, cp.z));
        }

        std::vector<Building*> deferTargets;
        deferTargets.reserve(props.size());
        DeckFlightDeferral::FacilityIndex stacks;
        std::vector<size_t> nearby;
        if(props.size()>32)
        {
            std::vector<DeckFlightDeferral::PickBox> boxes;
            boxes.reserve(props.size());
            for(size_t i=0;i<props.size();++i)
            {
                const DeckFlightDeferral::BoxInfo& b=props[i].bounds;
                boxes.push_back(DeckFlightDeferral::PickBox(Vector(b.minX,b.minY,b.minZ),Vector(b.maxX,b.maxY,b.maxZ)));
            }
            stacks.build(boxes);
        }
        for(size_t i=0;i<props.size();++i)
        {
            if(props.size()>32) stacks.stackCandidates(props[i].bounds,nearby);
            if(DeckFlightDeferral::ShouldDeferFlightPhysics(props[i],props,crewPositions,props.size()>32?&nearby:NULL))
                deferTargets.push_back(children[props[i].index]);
        }
        if(deferTargets.empty()) { g_deferredFlight.keepNative(ship,initialEpoch);return; }

        NativePlatformMotion::TryLock lock;
        if(!lock.locked()) return;
        if(!NativePlatformMotion::lifetimeReady) return;

        try
        {
            // One retry on the strictly smaller, fully mapped subset. Keep
            // unsupported mod fixtures native without penalizing the whole town.
            for(int pass=0;pass<2;++pass)
            {
                NativePlatformMotion::Snapshot snap;
                snap.rotations=true;
                snap.captureStamp=ColliderLifetime::Stamp();
                std::vector<Building*> actorOwners;
                for(size_t i=0;i<deferTargets.size();++i)
                {
                    snap.captureAdditional(deferTargets[i],owner->api.base,NULL);
                    actorOwners.resize(snap.actors.size(),deferTargets[i]);
                }
                if(snap.actors.empty() || snap.hulls.empty()) { g_deferredFlight.keepNative(ship,initialEpoch);return; }
                if(snap.actors.size()<=8)
                {
                    size_t shapeCount=0;
                    for(size_t a=0;a<snap.actors.size();++a)
                    {
                        void*const* shapes=NULL;
                        shapeCount+=NativeShapePose::Shapes(snap.actors[a].native,shapes);
                    }
                    if(DeckFlightDeferral::KeepNative(snap.actors.size(),shapeCount))
                    {
                        g_deferredFlight.keepNative(ship,initialEpoch);
                        std::ostringstream ev;
                        ev<<"DECK_FLIGHT_NATIVE_INTERACTION actors="<<snap.actors.size()<<" shapes="<<shapeCount;
                        Record(ev.str());
                        return;
                    }
                }

                std::vector<const void*> hullPtrs(snap.hulls.size()), actorConstPtrs(snap.actors.size());
                std::vector<void*> actorPtrs(snap.actors.size());
                for(size_t i = 0; i < snap.hulls.size(); ++i) hullPtrs[i] = snap.hulls[i].hull;
                for(size_t i = 0; i < snap.actors.size(); ++i)
                {
                    actorConstPtrs[i] = snap.actors[i].native;
                    actorPtrs[i] = snap.actors[i].native;
                }
                boost::shared_ptr<ColliderLifetime::Token> tok(new ColliderLifetime::Token(
                    snap.captureStamp, &hullPtrs[0], hullPtrs.size(), &actorConstPtrs[0], actorConstPtrs.size(),NULL,0,true));
                g_deferredFlight.resetData();
                g_deferredFlight.lifetime = tok;
                g_deferredFlight.shapeSnap.capture(g_deferredFlight.shapeRefs, actorPtrs, tok, NULL, false);
                if(!tok->clean()) { g_deferredFlight.resetData(); return; }

                g_deferredFlight.host = ship->getHandle();
                g_deferredFlight.childEpoch = initialEpoch;
                g_deferredFlight.capturedShipPos = PositionOf(ship);
                g_deferredFlight.capturedShipRot = ship->getOrientation();
                const std::vector<NativeShapePose::Shape>& svec=g_deferredFlight.shapeRefs.shapes();
                const std::vector<NativeShapePose::Actor>& actors=g_deferredFlight.shapeRefs.actors();
                std::vector<DeckFlightDeferral::PickBox> boxes;
                boxes.reserve(svec.size());
                g_deferredFlight.pickEntries.reserve(svec.size());
                for(size_t i=0;i<actors.size();++i)
                {
                    Building* cb=actorOwners[i];
                    for(size_t j=actors[i].start;j<actors[i].start+actors[i].count;++j)
                    {
                        tok->requireClean();
                        // A non-pickable solid still matters to external clearance.
                        void* solid=svec[j].native;
                        if(!NativeVehicleCollision::Trigger(solid) && !NativeVehicleCollision::LooseItem(solid))
                        {
                            NativeVehicleCollision::Method(solid,NativeFlightPick::BOUNDS);
                            const DeckFlightDeferral::PickBox physical=NativeFlightPick::bounds(solid);
                            if(!g_deferredFlight.hull.add(physical.localMin,physical.localMax,g_deferredFlight.capturedShipPos,
                                cb->getHandle().index,cb->getHandle().serial))
                                throw std::runtime_error("deferred fixture bounds invalid");
                        }
                        DeferredFlightPhysicsState::PickEntry pe;
                        if(!FindBuildingPickInfo(cb,svec[j],pe)) continue;
                        DeckFlightDeferral::PickBox box=NativeFlightPick::bounds(pe.shape);
                        const Vector pad(0.1,0.1,0.1);
                        box.localMin=box.localMin-pad;
                        box.localMax=box.localMax+pad;
                        boxes.push_back(box);
                        g_deferredFlight.pickEntries.push_back(pe);
                        g_deferredFlight.buildings.insert(cb);
                    }
                }
                // Never hide a fixture with no verified picking path.
                if(g_deferredFlight.buildings.size()!=deferTargets.size())
                {
                    std::ostringstream ev;
                    ev<<"DECK_FLIGHT_NATIVE_FALLBACK targets="<<deferTargets.size()<<" mapped="<<g_deferredFlight.buildings.size();
                    Record(ev.str());
                    if(pass==0 && !g_deferredFlight.buildings.empty() && tok->clean() &&
                       physicalEpoch==InterlockedCompareExchange(&g_deckChildPhysicalEpoch,0,0))
                    {
                        std::vector<Building*> mapped;
                        for(size_t k=0;k<deferTargets.size();++k)
                            if(g_deferredFlight.buildings.count(deferTargets[k])) mapped.push_back(deferTargets[k]);
                        deferTargets.swap(mapped);
                        g_deferredFlight.resetData();
                        continue;
                    }
                    g_deferredFlight.keepNative(ship,initialEpoch);
                    return;
                }
                g_deferredFlight.localWorld.begin(boxes,g_deferredFlight.capturedShipPos);
                unsigned int faceBudget=32768;
                const bool surfaceSDK=DeckSurface::Supported();
                for(size_t j=0;surfaceSDK && j<boxes.size();++j)
                {
                    ColliderLifetime::Lock source;
                    tok->requireClean();
                    DeckSurface::Capture(g_deferredFlight.pickEntries[j].shape,g_deferredFlight.capturedShipPos,
                        g_deferredFlight.localWorld.surfaces[j],faceBudget);
                }
                if(g_sceneChecks<2)
                    g_deferredFlight.probe.begin(boxes,g_deferredFlight.capturedShipPos,LocalHeading(g_deferredFlight.capturedShipRot));
                g_deferredFlight.candidates.reserve(boxes.size());
                g_deferredFlight.results.reserve(deferTargets.size());
                g_deferredFlight.entries.reserve(snap.actors.size());
                for(size_t i = 0; i < snap.actors.size(); ++i)
                {
                    DeferredFlightPhysicsState::ActorEntry e;
                    e.building = actorOwners[i];e.owner=e.building->getHandle();e.hull=snap.actors[i].hull;
                    e.actor = snap.actors[i].native;
                    e.capturedPos = snap.actors[i].before;
                    e.capturedRot = snap.actors[i].rotation;
                    g_deferredFlight.entries.push_back(e);
                    g_deferredFlight.actorIndex.insert(e.actor, i);
                }
                for(size_t i=0;i<svec.size();++i)
                    g_deferredFlight.shapeIndex.insert(svec[i].native,i);
                tok->requireClean();
                if(physicalEpoch!=InterlockedCompareExchange(&g_deckChildPhysicalEpoch,0,0))
                { g_deferredFlight.resetData();return; }
                // Allocate, validate and index before the first physical write.
                PublishFlightCenter(ship);
                g_deferredFlight.active=true;
                {
                    ColliderLifetime::Lock sources;
                    tok->requireClean();
                    for(size_t i=0;i<snap.actors.size();++i)
                        NativePlatformMotion::SetPosition(snap.actors[i].native,snap.actors[i].before+DeckFlightDeferral::ParkOffset());
                    g_deferredFlight.shapeSnap.apply(false);
                }
                InterlockedExchange(&g_flightPickThread,static_cast<LONG>(GetCurrentThreadId()));
                break;
            }
        }
        catch(const std::exception& err)
        {
            FlushDeferredFlightPhysics(ship, "begin_deferral_exception", owner);
            if(physicalEpoch==InterlockedCompareExchange(&g_deckChildPhysicalEpoch,0,0))
                g_deferredFlight.keepNative(ship,initialEpoch);
            Record(std::string("DECK_FLIGHT_DEFERRAL_SKIPPED reason=\"") + err.what() + "\"");
            return;
        }

        InvalidateDeckCollisionCache(owner);
        std::ostringstream ev;
        ev << "DECK_FLIGHT_DEFERRAL_BEGIN deferredBuildings=" << g_deferredFlight.buildings.size()
           << " deferredActors=" << g_deferredFlight.entries.size()
           << " pickEntries=" << g_deferredFlight.pickEntries.size()
           << " totalChildren=" << children.size();
        if(!g_deferredFlight.pickEntries.empty())
            ev << " samplePhysxGroup=" << g_deferredFlight.pickEntries[0].physxGroup
               << " sampleHitGroup=" << g_deferredFlight.pickEntries[0].hitGroup;
        Record(ev.str());
    }

    void FinishFreeFlight(const char* reason)
    {
        g_memberRecheck.clear();
        g_avoidanceClimb=false;
        ResetTerrainFollowRuntime(false);
        CancelAltitudeFlow();
        const bool active=FlightMotionActive(); g_freeFlight.stop();g_yaw.stop();g_driveAxes=Vector();g_manualHelmGear=0;g_manualSteerDir=0;g_manualHoldActive=false;g_manualHoldKind=0;g_manualHoldStartMs=0;g_streamWaiting=false;g_waypointPreviewActive=false;g_waypointHasSurface=false;
        Building* ship = g_target.getBuilding();
        FlushDeferredFlightPhysics(ship, reason ? reason : "finish_free_flight");
        if(active)
        {
            RefreshDeckChildrenPlacementOffsets(ship);
            std::ostringstream event; event<<"FREE_FLIGHT_END reason="<<reason<<" travelled="<<g_freeFlight.travelled()
                <<" originalLocomotionRetained=1 privateRoutingRetained=1"; Record(event.str());
        }
    }

    void FreeFlightHandoff(const DeckContext& owner,const char* reason)
    {
        if(!InGame() || DeckCharacterPolicy::ShouldSkipHandoffForReason(reason)) return;
        Building* b=owner->platform.getBuilding(); if(!b) return;
        const DeckMembers members=NativeDeckCharacter::registry.all();
        g_followers.clear();
        for(size_t i=0;i<members.size();++i)
        {
            Character* c=members[i]->person.getCharacter(); CharMovement* m=c?c->getMovement():NULL;
            if(!m || !FollowEligible(c)) continue;
            const Ogre::Vector3 p=m->getPosition(); Vector hit,foot(p.x,p.y,p.z); unsigned int hitKey=~0U;
            const bool direct=DeckCharacterSupported(c,b) && SupportedPassengerFace(owner,b,m,p,hit,hitKey);
            if(!direct || fabs(hit.y-foot.y)>2)
            {
                Vector verified;
                if(InteriorCrewFloor(owner,b,m,foot,verified)) hit=verified;
                else if(!direct) continue;
            }
            FollowingPassenger member; member.passenger.character=members[i]->person; member.passenger.floor=m->getCurrentFloor();
            member.passenger.source=member.passenger.destination=foot; member.sourceNavigation=hit;
            g_followers.push_back(member);
        }
        if(!g_followers.empty() && g_follow.begin(PositionOf(b),g_followers.size(),g_followers.size())) PublishPassengerFollow(b);
        g_auto.moved();
        std::ostringstream event; event<<"FREE_FLIGHT_HANDOFF passengers="<<g_followers.size()
            <<" ordinaryWorldRebuild=1 currentPhysicalPoseRetained=1"; Record(event.str());
    }

    void FreeFlightNotice(const std::wstring& message)
    {
        g_freeNotice=message;
        SetText(g_scanStatus,message);
        SetText(g_status,message);
    }

    void RejectFreeFlight(const char* reason,const std::wstring& message)
    {
        Record(std::string("FREE_FLIGHT_REJECTED reason=")+reason);
        FinishFreeFlight("new drive command rejected");g_drivePointInput.block();
        FreeFlightNotice(message);
    }

    bool FreeFlightOrders(Character* c,std::vector<Tasker*>& plain)
    {
        OrdersReceiver* receiver=c?c->getOrdersReciever():NULL;
        if(!receiver) return true;
        if(receiver->orders.list.size()>256) return false;
        for(std::deque<Tasker*>::iterator i=receiver->orders.list.begin();i!=receiver->orders.list.end();++i)
            if(*i && (*i)->key()==MOVE_CUS_ORDERED && (*i)->subject.isNull()) plain.push_back(*i);
        // Object-target jobs retain their native target identity. Only local,
        // untargeted move coordinates are rebased. Task changes do not stop us.
        return true;
    }


    DeckCruise::RegionState DeckRegionState(Building* b,const Ogre::Vector3& destination,double radius)
    {
        if(!g_streamReady || !ou->zoneMgr || !b) return DeckCruise::StreamUnavailable;
        const Ogre::Aabb bounds=b->getAABB(); if(!ValidBounds(bounds)) return DeckCruise::InvalidBounds;
        const Ogre::Vector3 center=radius>0?destination:destination+bounds.mCenter-b->pos;
        const Ogre::Vector3 half=radius>0?Ogre::Vector3(static_cast<float>(radius),0,static_cast<float>(radius)):bounds.mHalfSize;
        ZoneMap* low=ou->zoneMgr->getZoneMap(center-Ogre::Vector3(half.x,0,half.z));
        ZoneMap* high=ou->zoneMgr->getZoneMap(center+Ogre::Vector3(half.x,0,half.z));
        if(!low || !high) return DeckCruise::OutsideMap;
        const int x0=(std::min)(low->coordinates.x,high->coordinates.x),x1=(std::max)(low->coordinates.x,high->coordinates.x);
        const int z0=(std::min)(low->coordinates.y,high->coordinates.y),z1=(std::max)(low->coordinates.y,high->coordinates.y);
        if((x1-x0+1)*(z1-z0+1)>static_cast<int>(VehicleStreaming::REQUEST_LIMIT)) return DeckCruise::RequestLimit;
        for(int x=x0;x<=x1;++x) for(int z=z0;z<=z1;++z)
        { ZoneMap* zone=ou->zoneMgr->getZoneMap(x,z);if(!zone || !zone->isLoadedMT()) return DeckCruise::ZonePending; }
        if(ou->zoneMgr->buildingGrid.getFullKey(destination)==~0U) return DeckCruise::GridPending;
        float offset=0,ground=0; return PlacementOffset(destination,offset,ground)?DeckCruise::RegionReady:DeckCruise::GroundPending;
    }

    bool DeckDestinationLoaded(Building* b,const Ogre::Vector3& destination,double radius=0)
    { return DeckRegionState(b,destination,radius)==DeckCruise::RegionReady; }

#include "DeckChildBuildingsRuntime.inc"

    static unsigned long g_colliderTokenRefreshLogStamp=0;
    void StabilizeDeckCollisionSnapshot(const DeckContext& owner,Building* host,NativePlatformMotion::Snapshot& collision,
        const std::vector<Building*>& children,bool turning,void (*log)(const std::string&),bool verifyReadback=true)
    {
        if(owner->shared->colliderLifetime && !owner->shared->colliderLifetime->clean())
        {
            owner->shared->colliderLifetime.reset();
            owner->shared->shapePoses.clear();
            InvalidateDeckChildCache();
            const unsigned long now=GetTickCount();
            if(static_cast<unsigned long>(now-g_colliderTokenRefreshLogStamp)>=3000UL)
            {
                g_colliderTokenRefreshLogStamp=now;
                Record("VEHICLE_COLLIDER_TOKEN_REFRESHED reason=stale_before_capture");
            }
        }
        for(int attempt=0;attempt<2;++attempt)
        {
            collision.capture(host,owner->api.base,attempt==0?log:NULL,turning,owner->shared->colliderLifetime);
            if(g_deferredFlight.active)
            {
                collision.extraActors=&g_deferredFlight.actorIndex;
                collision.extraShapes=&g_deferredFlight.shapeIndex;
            }
            SyncDeckChildColliders(owner,host,collision,children,true);
            try
            {
                collision.stabilize(owner->shared->colliderLifetime,owner->shared->shapePoses,attempt==0?log:NULL,verifyReadback);
                return;
            }
            catch(const std::exception&)
            {
                if(attempt==0 && owner->shared->colliderLifetime && !owner->shared->colliderLifetime->clean())
                {
                    owner->shared->colliderLifetime.reset();
                    owner->shared->shapePoses.clear();
                    collision.lifetime.reset();
                    continue;
                }
                throw;
            }
        }
    }

    bool LiveShipBow(Building* b,Vector& bow)
    {
        if(!b || !ReadableSpan(b,sizeof(Building)) || b->isDestroyed()) return false;
        const Ogre::Vector3 f=b->getOrientation()*Ogre::Vector3::UNIT_Z;
        const Vector flat(f.x,0.0,f.z);
        return DeckDrive::Unit(flat,bow);
    }
    double ManualHelmSpeed(int gear)
    {
        return gear<0?(std::min)(g_driveSpeed,DeckCruise::REVERSE_SPEED):g_driveSpeed;
    }
    bool g_startDeckBusyRetry=false;
    bool StartDeckCommand(DeckDrive::Mode mode,const Vector& axis,double distance,const Vector& target,bool turnOnly=false,bool validateOnly=false,bool mapRoute=false)
    {
        g_startDeckBusyRetry=false;
        if(StationLocked() && !(validateOnly && g_altMooredAdjust)) { FreeFlightNotice(L"请先退出停驻发电");return false; }
        if(!validateOnly && (GroundLocked() || g_altPhase!=ALT_IDLE))
        { g_drivePointInput.block();FreeFlightNotice(L"请先完成升空再航行");return false; }
        if(!validateOnly) { g_avoidanceClimb=false;ResetTerrainFollowRuntime(false);CancelAltitudeFlow();g_freeFlight.cancelAltitude();g_altNotice.clear(); }
        Record("FREE_FLIGHT_CLICK: checking group start conditions"); g_freeNotice.clear();g_collisionForecastStamp=0;g_collisionForecastFrame=0;g_collisionNotice.clear();
        try
        {
            DeckContext owner=NativeDeckCharacter::registry.get();
            if(!owner) { RejectFreeFlight("no_private_deck",L"请先开启全员甲板接入。"); return false; }
            if(!owner->liveShiftVerified || !NativePlatformMotion::ready || !g_timeReady || !NativeVehicleCollision::ready)
            { RejectFreeFlight("interfaces_or_shift_not_verified",L"连续平移或碰撞接口预检未通过，请反馈日志。"); return false; }
            if(!Ready()) { RejectFreeFlight("not_normal_gameplay",L"请退出建造和编辑模式再航行。"); return false; }
            NativeDeckCharacter::Guard guard(owner->mutex); owner->api.allocator();
            Building* b=owner->platform.getBuilding();
            if(!OwnVehicle(b) || g_vehicleSelection.phase()!=VehicleSelection::READY ||
                VehicleUID(b)!=g_vehicleSelection.selected() || !g_vehicleControl.active() ||
                g_vehicleControl.vehicle()!=VehicleUID(b))
            { RejectFreeFlight("vehicle_selection_not_ready",L"请等待当前专用载具准备完成。");return false; }
            g_deckSeeds.forgetParked(TargetKey(owner->platform));
            std::ostringstream gates; gates<<"FREE_FLIGHT_START_STATE passengers="<<NativeDeckCharacter::registry.count()
                <<" building="<<(b!=NULL)<<" syncBusy="<<g_sync.busy()<<" autoEnabled="<<g_auto.enabled()<<" autoPending="<<g_auto.pending()
                <<" physicsClear="<<(ou->physics && ou->physics->queuesAreClearMT())
                <<" generating="<<(ou->navmesh && ou->navmesh->isGenerating())
                <<" interior="<<(b && b->myInterior)<<" interiorTriangles="<<owner->interiorEvidence.triangles
                <<" internalBuildings="<<(b?b->getNumInternalBuildings():-1)<<" paused="<<ou->isPaused(); Record(gates.str());
            if(!b || !b->isPhysical() || !owner->sameRotation(b->getOrientation()) ||
                !DeckCharacterPolicy::SamePlatformPose(owner->platformPosition,PositionOf(b)))
            { RejectFreeFlight("platform_pose_changed",L"平台已变化，请重新接入。"); return false; }
            if(g_follow.active() || g_sync.busy() || g_auto.pending())
            { RejectFreeFlight("synchronization_pending",L"请等旧随行与普通导航同步完成后启航。"); return false; }
            if(!g_auto.enabled())
            { RejectFreeFlight("auto_sync_disabled",L"请结束甲板模式、开启自动同步后重新接入；交回普通导航需要自动同步。"); return false; }
            if(!ou->physics || !ou->physics->queuesAreClearMT() || !ou->navmesh || ou->navmesh->isGenerating())
            { g_startDeckBusyRetry=true; RejectFreeFlight("global_queues_busy",L"普通物理或导航暂时忙碌，请稍候重试。"); return false; }
            if(b->myInterior!=owner->interiorIdentity)
            { RejectFreeFlight("interior_lifecycle_changed",L"室内容器已变化，请重新接入。"); return false; }
            if(b->myInterior && !owner->interiorEvidence.empty())
            { RejectFreeFlight("interior_geometry_not_empty",L"检测到室内几何，或无法确认容器为空。完整室内尚未接入。"); return false; }
            if(b->getNumInternalBuildings()!=0)
            { RejectFreeFlight("platform_has_internal_buildings",L"平台内仍有家具或建筑，请先使用空平台。"); return false; }
            if(b->isDoor() || b->getDoor())
            { RejectFreeFlight("platform_has_door",L"本版仍使用无门空平台；门与室内尚未接入。"); return false; }
            DeckCruise::Controller candidate=g_freeFlight;
            if(!turnOnly && !validateOnly && !candidate.start(mode,PositionOf(b),axis,target,g_driveSpeed,distance,mapRoute))
            { RejectFreeFlight("invalid_route",L"方向、速度或航点无效。航速0.5–80；航点距离须在20000以内且不能与当前位置重合。"); return false; }
            if(mode==DeckDrive::DESTINATION && !turnOnly && !validateOnly &&
               g_canyonEscapeReverseUntil && static_cast<LONG>(GetTickCount()-g_canyonEscapeReverseUntil)<0)
            {
                Vector bow;
                if(LiveShipBow(b,bow))
                {
                    const Vector toGoal(candidate.goal().x-b->pos.x,0.0,candidate.goal().z-b->pos.z);
                    const double dist=DeckCruise::Length(toGoal);
                    if(dist>1e-4)
                    {
                        const double angle=fabs(DeckCruise::HeadingError(bow,toGoal*(1.0/dist)));
                        const Ogre::Aabb ab=b->getAABB();
                        double escRadius=std::sqrt((ab.mHalfSize.x+fabs(ab.mCenter.x-b->pos.x))*(ab.mHalfSize.x+fabs(ab.mCenter.x-b->pos.x))+
                            (ab.mHalfSize.z+fabs(ab.mCenter.z-b->pos.z))*(ab.mHalfSize.z+fabs(ab.mCenter.z-b->pos.z)));
                        if(TemplateID(b)=="100005-FloatingBaseMovementLab.mod" && escRadius<920.0) escRadius=920.0;
                        if(DeckCruise::PreferReverse(angle,dist,g_driveSpeed,escRadius,0.0,true))
                        {
                            candidate.forceReverse(true);
                            std::ostringstream revEv;
                            revEv<<"VEHICLE_SMART_REVERSE reason=canyon_window angle="<<angle<<" dist="<<dist<<" radius="<<escRadius;
                            Record(revEv.str());
                        }
                    }
                }
            }
            if(!RetainVehicleHome(b) || !RepairVehicleGrid(b))
            { RejectFreeFlight("residency_not_ready",L"载具原属区域尚未保活，或已达到4个原属区域上限；未启航。请反馈日志。");return false; }
            const Vector next=(turnOnly || validateOnly)?PositionOf(b):PositionOf(b)+candidate.direction()*0.5;
            if(!DeckDestinationLoaded(b,Ogre::Vector3(static_cast<float>(next.x),static_cast<float>(next.y),static_cast<float>(next.z))))
            { RejectFreeFlight("departure_not_loaded",L"载具附近区域正在加载，请稍候再启航；远处航点不要求预先完整加载。"); return false; }
            const bool warm=FlightMotionActive();
            // During a running voyage the shared transaction already verifies
            // all native actors/person caches each step and membership at4Hz.
            // Retargeting only updates intent; do not rescan the world at8Hz.
            if(!warm && !RefreshDeckMembers(owner,true))
            { RejectFreeFlight("unattached_passenger",L"乘员接入未完成，已保留航行停止状态。请检查未接入乘员；不等同于超过人数上限。"); return false; }
            if(!warm && !g_savedRejoins.empty())
            {
                Character* waiting=g_savedRejoins.front().character.getCharacter();
                std::ostringstream ev;ev<<"DECK_SAVE_REJOIN_HOLD count="<<g_savedRejoins.size()
                    <<" first="<<g_savedRejoins.front().character.index<<':'<<g_savedRejoins.front().character.serial;
                if(waiting) ev<<" name="<<CharacterLogName(waiting);
                Record(ev.str());
                RejectFreeFlight("saved_passenger_pending",L"保存后仍有乘员未接入，请稍候或让该乘员走回甲板再启航。");
                return false;
            }
            const size_t passengerCount=NativeDeckCharacter::registry.count();
            if(!warm)
            {
                const DeckMembers members=NativeDeckCharacter::registry.all();
                NativePlatformMotion::TryLock lock;
                if(!lock.locked()) { g_startDeckBusyRetry=true; FreeFlightNotice(L"物理更新暂忙，请稍候启航。");return false; }
                std::vector<Building*> children;CollectDeckChildBuildings(b,owner->api.base,children);
                NativePlatformMotion::Snapshot collision; collision.capture(b,owner->api.base,Record);
                SyncDeckChildColliders(owner,b,collision,children,false);
                for(size_t i=0;i<members.size();++i)
                    if(!DeckTranslation::Ready(*members[i]->character)) throw std::runtime_error("group character cache rejected");
                std::ostringstream event; event<<"FREE_FLIGHT_PREFLIGHT actors="<<collision.actors.size()<<" hulls="<<collision.hulls.size()
                    <<" privateRuntime="<<owner->deck.runtimeIndex()<<" passengers="<<members.size()<<" sharedWorld=1"; Record(event.str());
            }
            if(validateOnly && !turnOnly) return true;
            if(mode==DeckDrive::DESTINATION && !turnOnly && !validateOnly && owner->liveRigidVerified && NativeRigidApi::ready && !owner->actorPoseVerified)
            {
                const Ogre::Vector3 up=b->getOrientation()*Ogre::Vector3::UNIT_Y;
                if(up.dotProduct(Ogre::Vector3::UNIT_Y)>=0.99999f)
                {
                    try
                    {
                        NativePlatformMotion::TryLock lock;
                        if(lock.locked())
                        {
                            NativePlatformMotion::Snapshot collision;
                            std::vector<Building*> children;CollectDeckChildBuildings(b,owner->api.base,children);
                            StabilizeDeckCollisionSnapshot(owner,b,collision,children,true,Record);
                            collision.roundTrip();owner->actorPoseVerified=true;
                            Record("DECK_ACTOR_POSE_PREFLIGHT passed=1 noOpRoundTrip=1 realRotationDeferred=1 waypointInit=1");
                        }
                        else Record("WAYPOINT_YAW_DEFERRED reason=physics_busy");
                    }
                    catch(const std::exception& e)
                    {
                        Record(std::string("WAYPOINT_YAW_DEFERRED reason=")+e.what());
                    }
                }
            }
            if(turnOnly)
            {
                if(!owner->liveRigidVerified || !NativeRigidApi::ready)
                { FreeFlightNotice(L"私人导航转向预检未通过，平移功能保留；请反馈日志。");return false; }
                const Ogre::Vector3 up=b->getOrientation()*Ogre::Vector3::UNIT_Y;
                if(up.dotProduct(Ogre::Vector3::UNIT_Y)<0.99999f)
                { FreeFlightNotice(L"平台已有倾斜，本版只支持保持水平的转向。");return false; }
                if(!owner->actorPoseVerified)
                {
                    NativePlatformMotion::TryLock lock;
                    if(!lock.locked()) { FreeFlightNotice(L"转向预检正在等待物理更新。");return false; }
                    NativePlatformMotion::Snapshot collision;
                    std::vector<Building*> children;CollectDeckChildBuildings(b,owner->api.base,children);
                    StabilizeDeckCollisionSnapshot(owner,b,collision,children,true,Record);
                    collision.roundTrip();owner->actorPoseVerified=true;
                    Record("DECK_ACTOR_POSE_PREFLIGHT passed=1 noOpRoundTrip=1 realRotationDeferred=1");
                }
                return true;
            }
            g_driveAxes=Vector();
            g_manualHelmGear=0;
            g_freeFlight=candidate;
            g_waypointPreviewActive=false;
            if(!warm) { g_freeReport=g_freeWait=0;++g_interactionVoyage;g_firstInteractionSample=true; }
            if(mode==DeckDrive::DESTINATION && !g_terrainFollowTargetSet)
            {
                Vector tfRef;double tfGround=0;bool tfWet=false;
                if(DeckReference(b,tfRef) && SkyReferenceGround(b,tfRef,tfGround,tfWet))
                {
                    g_terrainFollowTargetAGL=VehicleTerrainFollow::ClampCruiseAGL(tfRef.y-tfGround);
                    g_terrainFollowTargetSet=true;
                }
            }
            std::wostringstream status;
            status<<(mode==DeckDrive::MANUAL?L"持续驾驶已开始":(mode==DeckDrive::DESTINATION?L"已开始前往航点":L"有限航段已开始"))
                <<L"，航速 "<<std::fixed<<std::setprecision(1)<<VehicleHudPolicy::SpeedToMph(g_driveSpeed)<<L" mph；"<<passengerCount<<L" 名乘员可继续行走。";
            FreeFlightNotice(status.str());
            const Vector& heading=candidate.direction();
            CaptureDeckLooseItems(g_target.getBuilding(), true);
            std::ostringstream event; event<<"FREE_FLIGHT_BEGIN distance="<<candidate.distance()<<" speed="<<g_driveSpeed<<" adaptiveStep=1 baseHz=30 passengers="<<passengerCount
                <<" axis=("<<heading.x<<','<<heading.y<<','<<heading.z<<") mode="<<mode<<" target=("<<candidate.goal().x<<','<<candidate.goal().y<<','<<candidate.goal().z
                <<") sharedWorld=1 fixedCarry=0 halt=0 pathReissue=0"; Record(event.str());
            return true;
        }
        catch(const std::exception& error)
        {
            Record(std::string("FREE_FLIGHT_START_EXCEPTION: ")+error.what());
            RejectFreeFlight("native_preflight_exception",L"驾驶检查异常，平台已停航，请反馈日志。"); return false;
        }
    }


    void BeginDeckRoute(const Vector& axis,double distance)
    { g_drivePointInput.block();StartDeckCommand(DeckDrive::DISTANCE,axis,distance,Vector()); }

    void StartFreeFlight(MyGUI::WidgetPtr)
    { double distance; if(ReadStep(distance,true)) BeginDeckRoute(g_session.forward(),distance); }

    void StopFreeFlight(MyGUI::WidgetPtr)
    {
        g_drivePointInput.block();g_driveAxes=Vector();g_manualHelmGear=0;g_manualSteerDir=0;g_manualHoldActive=false;g_manualHoldKind=0;g_manualHoldStartMs=0;g_waypointPreviewActive=false;g_waypointHasSurface=false;g_freeFlight.brake();g_yaw.brake();ResetTerrainFollowRuntime(false);
        FreeFlightNotice(L"正在平滑刹车；甲板导航与人物命令继续保持。");Record("VEHICLE_BRAKE: smooth deceleration; private deck retained");
    }
    void EmergencyStopFreeFlight(MyGUI::WidgetPtr)
    { g_drivePointInput.block();FinishFreeFlight("manual emergency stop");FreeFlightNotice(L"已立即停航，甲板导航保留。"); }

    double VehicleSimulationMultiplier()
    {
        if(!g_timeReady || !g_selectedGameSpeed || !ou) return -1;
        // Selected speed and frameSpeedMult were the SAME live value in0.0.40
        // logs (2/2 and5/5). Use the native simulation clock once, never square it.
        return DeckCruise::SimulationMultiplier(ou->getFrameSpeedMultiplier());
    }
    float VehicleSimDt(float elapsed)
    {
        if(!WorldLive() || ou->isPaused() || !_finite(elapsed) || elapsed<=0.0f) return 0.0f;
        const float base=(std::min)(elapsed,0.25f);
        double mult=g_timeReady?VehicleSimulationMultiplier():1.0;
        if(!_finite(mult) || mult<0.0) mult=1.0;
        if(mult>10.0) mult=10.0;
        return (std::min)(0.50f,static_cast<float>(base*mult));
    }

    bool DriverPlayable()
    {
        return InGame() && !ou->player->isBuildMode() &&
            !(ou->player->levelEditor && ou->player->levelEditor->levelEditModeOn);
    }
    bool DriverSpeedInput(double& speed)
    {
        if(!g_driveSpeedField) { speed=g_driveSpeed;return DeckCruise::Speed(speed); }
        if(!DeckDrive::Number(g_driveSpeedField->getOnlyText().asUTF8(),DeckCruise::MIN_SPEED,DeckCruise::MAX_SPEED,speed))
        { FreeFlightNotice(L"航速请输入0.5–80之间的数字，按回车应用。");return false; }
        g_driveSpeedField->setOnlyText(MyGUI::UString(FormatStep(speed)));return true;
    }
    void SetDriverSpeed(double speed)
    {
        if(!DeckCruise::Speed(speed) || g_driveSpeed==speed) return;
        g_terrainFollowThrottled=false;g_driveSpeed=speed;g_freeFlight.setSpeed(speed);
        std::ostringstream event;event<<"DRIVE_SPEED value="<<speed<<" active="<<g_freeFlight.active();Record(event.str());
    }
    void DriverSpeedAccept(MyGUI::EditBox*)
    { double speed;if(DriverSpeedInput(speed)) { SetDriverSpeed(speed);FreeFlightNotice(L"航速已更新，航行中也会立即应用。"); } }
    void AdjustDriverSpeed(bool increase)
    {
        double speed;if(!DriverSpeedInput(speed)) return;
        speed+=increase?4.0:-4.0;if(speed<DeckCruise::MIN_SPEED) speed=DeckCruise::MIN_SPEED;if(speed>DeckCruise::MAX_SPEED) speed=DeckCruise::MAX_SPEED;
        SetDriverSpeed(speed);g_driveSpeedField->setOnlyText(MyGUI::UString(FormatStep(speed)));
    }
    void DriverSlower(MyGUI::WidgetPtr) { AdjustDriverSpeed(false); }
    void DriverFaster(MyGUI::WidgetPtr) { AdjustDriverSpeed(true); }
    void DriverDirection(MovementControls::Direction direction)
    {
        const Vector axes=DeckDrive::ToggleAxis(g_driveAxes,direction);
        if(axes.dot(axes)<1e-12) { StopFreeFlight(NULL);return; }
        double speed;if(!DriverSpeedInput(speed)) return;SetDriverSpeed(speed);
        const Vector world=g_session.right()*axes.x+Vector(0,axes.y,0)+g_session.forward()*axes.z;
        g_drivePointInput.block();
        if(StartDeckCommand(DeckDrive::MANUAL,world,0,Vector())) g_driveAxes=axes;
    }
    void DriverTurn(int direction)
    {
        if(g_yaw.input()==direction) { g_yaw.brake();return; }
        if(!StartDeckCommand(DeckDrive::MANUAL,Vector(),0,Vector(),true)) return;
        g_yaw.steer(direction);g_drivePointInput.block();
        Record(direction>0?"DECK_YAW_BEGIN direction=left":"DECK_YAW_BEGIN direction=right");
        FreeFlightNotice(L"水平转向已开启；再次点击同方向停止转向，刹车会同时停止航行与转向。");
    }
    void DriverTurnLeft(MyGUI::WidgetPtr) { DriverTurn(1); }
    void DriverTurnRight(MyGUI::WidgetPtr) { DriverTurn(-1); }
    void DriverForward(MyGUI::WidgetPtr) { DriverDirection(MovementControls::FORWARD); }
    void DriverBack(MyGUI::WidgetPtr) { DriverDirection(MovementControls::BACKWARD); }
    void DriverLeft(MyGUI::WidgetPtr) { DriverDirection(MovementControls::LEFT); }
    void DriverRight(MyGUI::WidgetPtr) { DriverDirection(MovementControls::RIGHT); }
    void DriverUp(MyGUI::WidgetPtr) { DriverDirection(MovementControls::UP); }
    void DriverDown(MyGUI::WidgetPtr) { DriverDirection(MovementControls::DOWN); }
    void DriverFillPosition(MyGUI::WidgetPtr)
    {
        Building* b=g_target.getBuilding();if(!b || !g_driveX || !g_driveZ) return;
        g_driveX->setOnlyText(MyGUI::UString(FormatStep(b->pos.x)));g_driveZ->setOnlyText(MyGUI::UString(FormatStep(b->pos.z)));
    }
    void DriverGoto(MyGUI::WidgetPtr)
    {
        double x,z,speed;
        if(!g_driveX || !g_driveZ || !DeckDrive::Number(g_driveX->getOnlyText().asUTF8(),-1000000,1000000,x) ||
            !DeckDrive::Number(g_driveZ->getOnlyText().asUTF8(),-1000000,1000000,z))
        { FreeFlightNotice(L"航点X/Z请输入有效的世界坐标，可以为负数。");return; }
        if(!DriverSpeedInput(speed)) return;SetDriverSpeed(speed);g_drivePointInput.block();
        StartDeckCommand(DeckDrive::DESTINATION,Vector(),0,Vector(x,0,z));
    }
    void ToggleDriveWindow(MyGUI::WidgetPtr)
    {
        g_driveVisible=!g_driveVisible;
        if(g_driveVisible) DriverFillPosition(NULL);
        const bool show=InGame() && !InBuildPreviewMode() && (!g_vehicles.empty() || OwnVehicle(g_target.getBuilding()) || HelmPilotingActive() || HelmRecovering());
        if(g_driveWindow) g_driveWindow->setVisible(g_driveVisible && show);
        RefreshDriver();
    }
    void DriverAttach(MyGUI::WidgetPtr) { ToggleVehicleControls(NULL); }

    void UpdateDriverInput(float elapsed)
    {
        if(_finite(elapsed) && elapsed>0) g_driveInputClock+=elapsed>1?1:elapsed;
        if(g_manualHoldActive && !(GetAsyncKeyState(VK_LBUTTON) & 0x8000)) ReleaseManualHold(true);
        if(!DeckCharacterActive() || !DriverPlayable()) { ResetDriverInput();return; }
        MyGUI::InputManager* input=MyGUI::InputManager::getInstancePtr();
        if(!key || !key->mRight) g_drivePointInput.release();
        if(StationLocked() || GroundLocked() || g_altPhase!=ALT_IDLE) { g_drivePointInput.block();return; }
        if(!g_vehicleControl.active() || !input || input->isModalAny()) return;
        // Leave only the latest intent pending during transient engine work.
        if(!ou->physics || !ou->physics->queuesAreClearMT() || !ou->navmesh || ou->navmesh->isGenerating()) return;
        Vector goal;bool mapRoute=false;if(!g_drivePointInput.take(g_driveInputClock,goal,mapRoute)) return;
        if(g_driveX) g_driveX->setOnlyText(MyGUI::UString(FormatStep(goal.x)));
        if(g_driveZ) g_driveZ->setOnlyText(MyGUI::UString(FormatStep(goal.z)));
        unsigned int offered,dispatched,coalesced;g_drivePointInput.counters(offered,dispatched,coalesced);
        std::ostringstream event;event<<"DRIVE_POINT_DISPATCH offered="<<offered<<" dispatched="<<dispatched
            <<" coalesced="<<coalesced<<" target=("<<goal.x<<','<<goal.z<<')';Record(event.str());
        StartDeckCommand(DeckDrive::DESTINATION,Vector(),0,goal,false,false,mapRoute);
    }

    void RefreshLegacyDriver()
    {
        if(!g_driveWindow) return;
        const bool active=DeckCharacterActive(),playable=DriverPlayable();
        const bool enabled=active && playable && g_vehicleControl.active() && g_vehicleSelection.phase()==VehicleSelection::READY &&
            !g_sync.busy() && !g_loadRecoveryPending;
        if(g_driveAttach)
        {
            const bool retry=g_vehicleSelection.phase()==VehicleSelection::FAILED;
            g_driveAttach->setEnabled(playable && !g_vehicleSelection.selected().empty());
            SetText(g_driveAttach,retry?L"重试准备":(g_vehicleControl.active()?L"退出操控":L"接管飞艇"));
        }
        if(g_driveGo) g_driveGo->setEnabled(enabled);
        DeckContext deck=NativeDeckCharacter::registry.get();
        const bool yawReady=enabled && deck && deck->liveRigidVerified && NativeRigidApi::ready;
        if(g_yawLeftButton) { g_yawLeftButton->setEnabled(yawReady);g_yawLeftButton->setStateSelected(g_yaw.input()>0); }
        if(g_yawRightButton) { g_yawRightButton->setEnabled(yawReady);g_yawRightButton->setStateSelected(g_yaw.input()<0); }
        if(g_centerButton) g_centerButton->setEnabled(playable && g_cameraReady && active);
        if(g_rearButton) g_rearButton->setEnabled(playable && g_cameraReady && active);
        if(g_cameraFollowButton)
        { g_cameraFollowButton->setEnabled(playable && g_cameraReady && active && g_vehicleControl.active());SetText(g_cameraFollowButton,g_cameraFollow?L"随船镜头：开":L"随船镜头：关"); }
        if(g_drivePointButton) { g_drivePointButton->setEnabled(active && playable);SetText(g_drivePointButton,L"操控飞艇（右键设航点）"); }
        const bool selected[6]={g_driveAxes.z==1,g_driveAxes.z==-1,g_driveAxes.x==-1,g_driveAxes.x==1,g_driveAxes.y==1,g_driveAxes.y==-1};
        for(int i=0;i<6;++i) if(g_driveDirections[i]) { g_driveDirections[i]->setEnabled(enabled);g_driveDirections[i]->setStateSelected(selected[i]); }
        if(!g_driveVisible) return;
        RefreshVehicleList();SetText(g_driveTarget,VehicleSelectionCaption());
        g_driveTarget->setTextColour(MyGUI::Colour(0.3f,1,1));
        Building* b=g_target.getBuilding();std::wostringstream status;
        switch(g_vehicleSelection.phase())
        {
        case VehicleSelection::EMPTY: status<<L"在建造栏建造“原型浮空载具”或“泻湖浮空载具”。\n点击上方载具，即可自动准备驾驶。";break;
        case VehicleSelection::HANDOFF: status<<L"正在停泊原载具，等待乘员和导航交接。\n暂停时请恢复 1 倍速；切换完成后开放驾驶。";break;
        case VehicleSelection::WAITING: status<<L"正在准备载具，等待场景就绪。\n请退出建造 / 编辑模式，并恢复 1 倍速。";break;
        case VehicleSelection::GENERATING: status<<L"正在准备甲板与乘员，请稍候。\n暂停时请恢复 1 倍速；无需手动采样或同步。";break;
        case VehicleSelection::PARKED: status<<L"已停泊。载具选择仍保留，点击“开始驾驶”重新接管。";break;
        case VehicleSelection::FAILED: status<<L"载具准备未完成："<<(g_driveNotice.empty()?L"请点击重试准备；若仍失败，请反馈日志。":g_driveNotice.substr(0,44));break;
        case VehicleSelection::READY:
            status<<((g_streamWaiting || g_freeFlight.waitingForRegion())?L"等待区域加载":(g_freeFlight.braking()?L"刹车中":(g_yaw.active() && !g_freeFlight.active()?L"悬停转向":(g_freeFlight.active()?(g_freeFlight.continuous()?L"航行中":L"前往航点"):L"就绪 · 已停航"))))
                <<std::fixed<<std::setprecision(1)<<L"  实速 "<<VehicleHudPolicy::SpeedToMph(g_freeFlight.horizontalSpeed())<<L" / "<<VehicleHudPolicy::SpeedToMph(g_driveSpeed)<<L" mph"
                <<L"  升降 "<<g_freeFlight.verticalSpeed()<<L"  人 "<<NativeDeckCharacter::registry.count()<<L"/32";
            if(b)
            {
                const Ogre::Vector3 forward=b->getOrientation()*Ogre::Vector3::UNIT_Z;
                double heading=atan2(forward.x,forward.z)*180/3.141592653589793;if(heading<0) heading+=360;
                const Ogre::Aabb box=b->getAABB();
                status<<L"\n航向 "<<std::setprecision(0)<<heading<<L"°（+Z为0）"<<std::setprecision(1)
                    <<(g_yaw.active()?L" 转向中 ":L" ")<<L"顶部参考高 "<<(ValidBounds(box)?box.mCenter.y+box.mHalfSize.y:b->pos.y);
                if(g_centerGroundKnown && g_centerGroundUID==VehicleUID(b) &&
                    fabs(b->pos.x-g_centerGroundPoint.x)<10 && fabs(b->pos.z-g_centerGroundPoint.z)<10)
                    status<<L"\n中心地形 "<<g_centerGroundHeight<<L"  参考高差 "
                        <<(ValidBounds(box)?box.mCenter.y+box.mHalfSize.y:b->pos.y)-g_centerGroundHeight
                        <<(g_centerWater?L"（水域）":L"");
                else status<<L"\n中心地形：暂无有效数据";
            }
            status<<L"  倍速 "<<(g_timeReady?VehicleSimulationMultiplier():0)<<(g_cruiseLimited?L"（子步限速）":L"");
            if(!g_collisionNotice.empty()) status<<L"\n"<<g_collisionNotice;
            else if(g_freeFlight.active() && !g_freeFlight.continuous() && !g_freeFlight.braking()) status<<L"\n航点剩余 "<<g_freeFlight.remaining();
            else if(!g_driveNotice.empty()) status<<L"  "<<g_driveNotice.substr(0,26);
            else if(deck && !deck->liveRigidVerified) status<<L"\n转向预检未通过；平移可用，请反馈日志。";
            break;
        }
        SetText(g_driveStatus,status.str());
        const wchar_t* receiver=!g_vehicleControl.active()?L"普通操作":
            (g_vehicleControl.focus()==VehicleInteraction::VEHICLE?L"飞艇航点":
            (g_vehicleControl.focus()==VehicleInteraction::PEOPLE?L"人物命令":L"原版交互"));
        SetText(g_driveHelp,std::wstring(L"当前右键：")+receiver+L"；普通选择不停止航行。");
    }

    // A carried Havok point/private face and the asynchronous PhysX reply can
    // straddle different simulation frames during lift. Keep native locomotion
    // running, but publish one coherent height for an already enrolled actor.
    // A synchronous exact-owned floor trace is required before any repair;
    // neither a nearby hull nor a stale last-ground handle grants support.
    struct DeckEdgeSurface
    {
        NativeDeckCharacter::Context& member;
        Building* host;
        int layer;
        physHit centre;
        bool allowAttached;
        // Recovery is restricted to the current ship's registered children.
        const std::set<TargetKey>* enrolled;
        DeckEdgeSurface(NativeDeckCharacter::Context& c,Building* b,int floor,bool attached=false)
            :member(c),host(b),layer(floor),centre(true,true,0.0f),allowAttached(attached),enrolled(NULL) {}
        bool project(const Vector& p,double range,Vector& result,unsigned int& key)
        {
            key=member.deck.closest(p,result,Vector(range,3.0,range));
            return key!=~0U && member.proxy->validateFaceKey(key) &&
                DeckCharacterPolicy::FaceKeyComponent(member.shared->faceComponents,key)==member.shared->primaryComponent;
        }
        bool supported(const Vector& p,int index)
        {
            physHit test(true,true,static_cast<float>(p.y-3.0));
            UtilityT::traceFloorHeight(test,Ogre::Vector3(static_cast<float>(p.x),
                static_cast<float>(p.y+4.0),static_cast<float>(p.z)),layer);
            if(!test.hit || test._traceWasAborted || !(test.normal.y>=0.85f) || !test.hitObject.isValid() ||
                !(enrolled?enrolled->count(TargetKey(test.hitObject))!=0:
                    (allowAttached?IsDeckHostOrChild(host,test.hitObject):
                    TargetKey(test.hitObject)==TargetKey(host->getHandle()))) ||
                !DeckGroundCoherence::Confirmed(true,false,true,
                    Vector(test.position.x,test.position.y,test.position.z),p)) return false;
            if(index==0) centre=test;
            return test.group()==centre.group() && TargetKey(test.hitObject)==TargetKey(centre.hitObject);
        }
    };

    // Run once on the game thread after the last substep of a frame. A
    // background AI request never touches the physics world. All evidence
    // expires at the next ship step, rebake, boarding change or foot motion.
    void CheckDeckRouteStart(NativeDeckCharacter::Context& c)
    {
        NativeDeckCharacter::Guard guard(c.mutex);
        DeckWorkRoute::Footing& check=c.workRoute.footing;
        if(!check.pending) return;
        try
        {
            Character* person=c.person.getCharacter();
            CharMovement* m=person?person->getMovement():NULL;
            if(!c.liveShiftVerified || !c.proxy || !c.shared || c.shared->primaryComponent<0 ||
               !m || !c.character || m->havokCharacter!=c.character || !ou->physics ||
               GangwayOpen() || g_loadRecoveryPending || ou->isLoadingFromASaveGame()) return;
            Building* b=c.platform.getBuilding();
            if(!b || !b->isPhysical() || !OwnVehicle(b) ||
               !FollowEligible(person) || !c.sameRotation(b->getOrientation())) return;
            const Vector delta=PositionOf(b)-c.platformPosition;
            if(!delta.finite() || delta.dot(delta)>.0625) return;
            NativePlatformMotion::TryLock lock;
            if(!lock.locked() || !ou->physics->queuesAreClearMT()) return;
            const DWORD now=GetTickCount();
            if(!check.begin(now)) return;
            NativeDeckCharacter::Scope scope(c);
            const int layer=m->getCurrentFloor();
            if(layer<0 || layer>3) return;
            const Vector h=NativeDeckProbe::Value(NativeDeckProbe::At<TransientSeeds::Point4>(&c.character->position,0))*10.0;
            const Vector feet(m->pos.x,m->pos.y,m->pos.z);
            DeckEdgeSurface surface(c,b,layer,true);
            DeckWorkRoute::Point p;
            DeckWorkRoute::RouteStats& stats=c.workRoute.stats;
            ++stats.checks;
            const bool ok=DeckGroundCoherence::SupportedStart(surface,h,feet,p.position,p.key);
            if(ok) { check.publish(h,p,c.shifts);++stats.verified; }
            if(stats.checks<=2 || (ok && stats.verified==1) || stats.checks%120==0)
            {
                std::ostringstream ev;ev<<"DECK_FOOTING_PROBE character="<<c.person.index<<':'<<c.person.serial
                    <<" verified="<<ok<<" movement="<<m->pos<<" havok=("<<h.x<<','<<h.y<<','<<h.z
                    <<") floor="<<layer<<" currentFace="<<c.character->currentFace<<" face="<<p.key
                    <<" shifts="<<c.shifts<<" checks="<<stats.checks;
                Record(ev.str());
            }
        }
        catch(...) { check.point.key=~0U; }
    }

    // Main thread only. A private face is a reason to suspend departure,
    // never sufficient evidence to move someone off the ground.
    bool PendingDeckSeparation(const DeckContext& member,Building* host,CharMovement* m)
    {
        if(!member || !host || !m || !member->character || m->havokCharacter!=member->character ||
           member->platform.getBuilding()!=host || !member->liveShiftVerified || !member->proxy ||
           !member->shared || member->shared->primaryComponent<0 || !host->isPhysical() ||
           g_loadRecoveryPending || GangwayOpen() || !(m->pos.y<host->pos.y-60)) return false;
        NativeDeckCharacter::Scope scope(*member);
        const Vector h=NativeDeckProbe::Value(NativeDeckProbe::At<TransientSeeds::Point4>(&member->character->position,0))*10;
        const Vector feet(m->pos.x,m->pos.y,m->pos.z);
        const Ogre::Vector3 actor(static_cast<float>(h.x),static_cast<float>(h.y),static_cast<float>(h.z));
        if(member->flightFooting.protect(feet,h,PositionOf(host),true,
           PointWithinShipAirborneEnvelope(host,actor),member->shifts,GetTickCount())) return true;
        if(!DeckGroundCoherence::SplitAboveHull(feet,h,PositionOf(host),true)) return false;
        DeckEdgeSurface surface(*member,host,m->getCurrentFloor());
        Vector p;unsigned int key=~0U;
        return surface.project(h,1,p,key) && DeckCharacterPolicy::OnSurface(p,h);
    }

    bool RecoverAttachedLanding(DeckEdgeSurface& surface,HavokCharacter* actor,const Vector& h,
                                double radius,Vector& point,unsigned int& face,const char*& reason)
    {
        const std::map<std::string,std::set<TargetKey> >::const_iterator children=
            g_deckChildKeySet.find(VehicleUID(surface.host));
        if(children==g_deckChildKeySet.end() || children->second.empty()) return false;
        Vector source;unsigned int start=~0U;
        if(!surface.project(h,1,source,start) || !DeckCharacterPolicy::OnSurface(source,h)) return false;
        surface.enrolled=&children->second;
        const int original=surface.layer;
        const int layers[]={original,0,1,2,3};
        for(int i=0;i<5;++i)
        {
            if((i && layers[i]==original) || layers[i]<0 || layers[i]>3) continue;
            surface.layer=layers[i];
            if(DeckGroundCoherence::SameSpot(surface,h,radius,point,face))
            { reason="attached_vertical";return true; }
        }
        // Stairs often straddle several levels. Use only the adjacent
        // portals of this actor's active path, including their midpoints.
        if(actor->pathState==HavokCharacter::COMPLETE && DeckTranslation::ValidArray(actor->currentPath) &&
           actor->currentPath.m_size>0 && actor->nextEdge>=0 && actor->nextEdge<actor->currentPath.m_size)
        {
            const int begin=(std::max)(0,int(actor->nextEdge)-1);
            const int end=(std::min)(int(actor->currentPath.m_size),int(actor->nextEdge)+4);
            Vector previous;bool valid=false;
            for(int j=begin;j<end;++j)
            {
                const unsigned int portal=actor->currentPath.m_data[j].face;
                if(portal==~0U || !surface.member.proxy->validateFaceKey(portal) ||
                    !DeckCharacterPolicy::FaceKeysConnected(surface.member.shared->faceComponents,start,portal)) break;
                const Vector left=NativeDeckProbe::Value(NativeDeckProbe::At<TransientSeeds::Point4>(&actor->currentPath.m_data[j].mLeft,0));
                const Vector right=NativeDeckProbe::Value(NativeDeckProbe::At<TransientSeeds::Point4>(&actor->currentPath.m_data[j].mRight,0));
                const Vector edge=(left+right)*5.0;
                if(!edge.finite()) break;
                for(int k=0;k<(valid?2:1);++k)
                {
                    const Vector candidate=k?(edge+previous)*.5:edge;
                    for(int i=0;i<5;++i)
                    {
                        if((i && layers[i]==original) || layers[i]<0 || layers[i]>3) continue;
                        surface.layer=layers[i];
                        if(DeckGroundCoherence::PathLanding(surface,h,candidate,radius,point,face))
                        { reason="attached_corridor";return true; }
                    }
                }
                previous=edge;valid=true;
            }
        }
        surface.layer=original;surface.enrolled=NULL;
        return false;
    }

    unsigned int DeckChildGeneration()
    { return static_cast<unsigned int>(InterlockedCompareExchange(&g_deckFlightChildEpoch,0,0)); }

    bool LiveDeckChild(Building* host,const hand& id)
    {
        Building* child=id.getBuilding();
        if(!child || child==host || !child->isPhysical() || child->isDestroyed() ||
            !(TargetKey(child->getHandle())==TargetKey(id)) ||
            SafeBuildingFaction(child)!=SafeBuildingFaction(host)) return false;
        Building::ConstructionState* state=child->getBuildState();
        return !state || (state->isComplete && !state->isDismantled);
    }

#include "DeckEnvelopeRuntime.inc"
#include "DeckRampRuntime.inc"

    // Called after native ground resolution and before membership removal.
    // An invalid old face is expected here. Never re-use it after a rebake.
    bool RecoverDeckEdge(NativeDeckCharacter::Context& c,CharMovement* m,const Vector& h,bool mainThread)
    {
        const Ogre::Vector3 before=m->pos;
        if(!DeckGroundCoherence::EdgeDrop(Vector(before.x,before.y,before.z),h,!GangwayOpen()) ||
            !c.shared || !c.proxy || c.shared->primaryComponent<0 || !ou->physics ||
            g_loadRecoveryPending || ou->isLoadingFromASaveGame()) return false;
        Character* person=c.person.getCharacter();
        Building* b=c.platform.getBuilding();
        HavokCharacter* actor=c.character;
        if(!b || !b->isPhysical() || TemplateID(b)!="100005-FloatingBaseMovementLab.mod" ||
            !person || person->getMovement()!=m || !(actor->radius>0 && actor->radius<=0.8f) ||
            !c.sameRotation(b->getOrientation())) return false;
        const Vector poseDelta=PositionOf(b)-c.platformPosition;
        if(!poseDelta.finite() || poseDelta.dot(poseDelta)>0.0625) return false;
        NativeDeckCharacter::Scope scope(c);
        NativePlatformMotion::TryLock physics;
        if(!physics.locked() || !ou->physics->queuesAreClearMT()) return false;
        const int layer=m->getCurrentFloor();
        // A real floor at the new height wins, including a lower gallery or stairs.
        const bool belowHull=before.y<b->pos.y-60.0f;
        if(!belowHull)
        {
            physHit lower(true,true,before.y-4.0f);
            if(TraceDeckFloor(b,before,layer,lower,3.0f)) return false;
        }
        DeckEdgeSurface surface(c,b,layer);
        Vector point;
        unsigned int face=~0U;
        const double radius=(std::max)(4.0,10.0*actor->radius);
        DeckGroundCoherence::EdgeEvidence detail;
        bool sameSpot=belowHull && DeckGroundCoherence::SameSpot(surface,h,radius,point,face);
        if(sameSpot) { detail.reason="verified_vertical";detail.gap=0;++c.workRoute.stats.vertical; }
        bool recovered=sameSpot;
        if(!recovered && mainThread && actor->characterState!=HavokCharacter::MANUAL &&
           c.envelope.layer>=0 && h.y-before.y>48)
        {
            recovered=RestoreEnvelopeAnchor(surface,Vector(before.x,before.y,before.z),h,radius,point,face);
            if(recovered)
            {
                const Vector d=point-h;
                detail.reason="envelope_anchor";detail.gap=sqrt(d.x*d.x+d.z*d.z);
                std::ostringstream ev;
                ev<<"DECK_ENVELOPE_RECOVER character="<<c.person.index<<':'<<c.person.serial
                  <<" owner="<<c.envelopeOwner.index<<':'<<c.envelopeOwner.serial
                  <<" ageMs="<<DWORD(GetTickCount()-c.envelope.stamp)<<" gap="<<detail.gap
                  <<" fromY="<<before.y<<" havokY="<<h.y<<" landingY="<<point.y
                  <<" local=("<<c.envelope.local.x<<','<<c.envelope.local.y<<','<<c.envelope.local.z<<')';
                Record(ev.str());
            }
        }
        if(!recovered) recovered=DeckGroundCoherence::EdgeLanding(surface,h,radius,point,face,belowHull,&detail);
        if(!recovered && belowHull && mainThread && actor->characterState!=HavokCharacter::MANUAL &&
           DeckGroundCoherence::SplitAboveHull(Vector(before.x,before.y,before.z),h,PositionOf(b),true))
        {
            recovered=RecoverAttachedLanding(surface,actor,h,radius,point,face,detail.reason);
            if(recovered && !std::strcmp(detail.reason,"attached_vertical"))
            { sameSpot=true;++c.workRoute.stats.vertical; }
        }
        if(!recovered && belowHull)
        {
            const Ogre::Vector3 axis=b->getOrientation()*Ogre::Vector3::UNIT_Z;
            surface.layer=0; // Both gun galleries use the hull's exterior layer.
            recovered=DeckGroundCoherence::GunLanding(surface,Vector(before.x,before.y,before.z),h,
                PositionOf(b),std::atan2(double(axis.x),double(axis.z)),
                actor->currentFace==~0U || !c.proxy->validateFaceKey(actor->currentFace),
                radius,point,face,detail);
        }
        if(!recovered && belowHull && mainThread && actor->characterState!=HavokCharacter::MANUAL &&
           RestoreFlightFooting(surface,Vector(before.x,before.y,before.z),h,radius,point,face))
        {
            recovered=true;
            const Vector gap=point-h;
            detail.reason="committed_footing";detail.gap=sqrt(gap.x*gap.x+gap.z*gap.z);
            std::ostringstream ev;ev<<"DECK_FLIGHT_FOOTING_RECOVER character="<<c.person.index<<':'<<c.person.serial
                <<" shift="<<c.shifts<<" retry="<<c.flightFooting.retry<<" ageMs="<<DWORD(GetTickCount()-c.flightFooting.stamp)
                <<" fromY="<<before.y<<" havokY="<<h.y<<" landingY="<<point.y<<" gap="<<detail.gap;
            Record(ev.str());
        }
        if(recovered)
        {
            const Ogre::Vector3 dest(static_cast<float>(point.x),static_cast<float>(point.y),static_cast<float>(point.z));
            if(mainThread) { c.envelope.clear();c.flightFooting.clear(); }
            // Keep the native job, destination and corridor. Invalidate only
            // the boundary cache at the unsupported position.
            m->pos=dest;m->building=surface.centre.hitObject;m->floorGroup=surface.centre.group();
            person->pos=dest;
            NativeDeckProbe::At<TransientSeeds::Point4>(&actor->position,0)=NativeDeckProbe::Point(point*0.1);
            actor->currentFace=actor->startingFace=face;
            actor->boundary.m_size=actor->edgeCache.edges.m_size=0;
            actor->edgeCache.radius=0;actor->positionChanged=true;
            m->teleportCollisionHull(dest);
            c.workRoute.clear();
        }
        const DWORD now=GetTickCount();
        if(!c.edgeReported || c.edgeSuccess!=recovered || static_cast<DWORD>(now-c.lastEdgeReport)>=1000)
        {
            c.edgeReported=true;c.edgeSuccess=recovered;c.lastEdgeReport=now;
            std::ostringstream ev;
            ev<<(recovered?"DECK_EDGE_RECOVER":"DECK_EDGE_REJECT")<<" character="<<c.person.index<<':'<<c.person.serial
              <<" movement="<<before<<" havok=("<<h.x<<','<<h.y<<','<<h.z<<") floor="<<layer
              <<" state="<<static_cast<int>(actor->characterState)<<" shifts="<<c.shifts;
            if(recovered) ev<<" landing="<<m->pos<<" face="<<face<<" radius="<<radius
                <<" owner="<<surface.centre.hitObject.index<<':'<<surface.centre.hitObject.serial<<" layer="<<surface.layer;
            else ev<<" reason=no_verified_landing";
            ev<<" sameSpot="<<sameSpot<<" edgeGap="<<detail.gap<<" belowHull="<<belowHull<<" edgeCheck="<<detail.reason;
            Record(ev.str());
        }
        return recovered;
    }

    bool ResolveDeckGround(NativeDeckCharacter::Context& c,CharMovement* m,bool mainThread)
    {
        if(!NativeDeckCharacter::coherentGround || !m || !c.character || m->havokCharacter!=c.character ||
            !c.liveShiftVerified || !c.deck.sourceReady() || !c.proxy) return false;
        Character* person=c.person.getCharacter();
        if(!person || person->inSomething!=IN_NOTHING || !FollowEligible(person)) return false;
        const Vector h=NativeDeckProbe::Value(NativeDeckProbe::At<TransientSeeds::Point4>(&c.character->position,0))*10.0;
        if(h.y-m->pos.y>12.0 && RecoverDeckEdge(c,m,h,mainThread)) return true;
        if(c.character->currentFace==~0U || !c.proxy->validateFaceKey(c.character->currentFace)) return false;
        if(mainThread && m->pos.y-h.y>12.0 && ResolveChildFloor(c,m,h)) return true;
        Vector floor;const unsigned int face=c.deck.closest(h,floor);
        const Ogre::Vector3 before=m->pos;
        if(face==~0U || !DeckGroundCoherence::Candidate(Vector(before.x,before.y,before.z),h,floor)) return false;
        Building* b=c.platform.getBuilding();
        if(!b || !b->isPhysical() || !ou->physics || !ou->physics->queuesAreClearMT()) return false;
        NativePlatformMotion::Lock physics;
        physHit hit(true,true,static_cast<float>(floor.y-5));
        const Ogre::Vector3 floorProbe(static_cast<float>(floor.x),static_cast<float>(floor.y),static_cast<float>(floor.z));
        if(!TraceDeckFloor(b,floorProbe,m->getCurrentFloor(),hit,3.0f)) return false;
        if(!DeckGroundCoherence::Confirmed(hit.hit,hit._traceWasAborted,IsDeckHostOrChild(b,hit.hitObject),
            Vector(hit.position.x,hit.position.y,hit.position.z),floor)) return false;
        m->pos.y=static_cast<float>(floor.y);m->building=hit.hitObject;m->floorGroup=hit.group();
        // Exact walking coordinates, movement state, command, timers, corridor
        // and native velocity remain untouched. This is floor resolution, not
        // a replacement movement order or a post-flight protection interval.
        static DWORD lastReport=0;const DWORD now=GetTickCount();
        if(g_diagnostics && static_cast<DWORD>(now-lastReport)>=1000)
        {
            lastReport=now;std::ostringstream event;event<<"DECK_GROUND_COHERENT character="<<c.person.index<<':'<<c.person.serial
                <<" beforeY="<<before.y<<" privateY="<<floor.y<<" physicalY="<<hit.position.y<<" havokY="<<h.y
                <<" shifts="<<c.shifts<<" originalLocomotionRetained=1 synchronousOwnedSupport=1";Record(event.str());
        }
        return true;
    }


    void TranslateDeckTracer(CharMovement* m,Building* b,const Vector& delta)
    {
        if(!m->tracer) return;
        // ConstantTracerT uses two native 0x80-byte buffers. The main-thread
        // publication and physics-backthread accesses were audited together.
        for(int i=0;i<2;++i)
        {
            void* buffer=NativeDeckProbe::At<void*>(m->tracer,8+i*8);
            if(!buffer) continue;
            physHit& hit=NativeDeckProbe::At<physHit>(buffer,0);
            if(hit.hit && IsDeckHostOrChild(b,hit.hitObject)) DeckTranslation::Point(&hit.position,delta);
            DeckTranslation::Point(static_cast<unsigned char*>(buffer)+0x60,delta);
        }
    }

    void AppendDeckTask(std::vector<Tasker*>& out,Tasker* candidate,const Ogre::Vector3& goal)
    {
        if(!candidate || !candidate->subject.isNull() || (candidate->getLocation()-goal).squaredLength()>4) return;
        out.push_back(candidate);
    }

    bool IsDeckBedTask(Tasker* candidate,Building* ship,intptr_t nativeBase)
    {
        if(!g_taskBedPoseReady || !candidate || !ship || !nativeBase) return false;
        if(!DeckCaptureSpan(candidate,DeckChildMotion::TASK_BED_POSE_MIN_SPAN)) return false;
        const intptr_t vt=NativeDeckProbe::At<intptr_t>(candidate,0);
        if(vt!=nativeBase+0x16BF998 && vt!=nativeBase+0x16BFA78) return false;
        return !candidate->subject.isNull() && IsDeckHostOrChild(ship,candidate->subject);
    }

    void AppendRebaseableDeckTask(std::vector<Tasker*>& out,Tasker* candidate,Building* ship,const Ogre::Vector3& goal,bool current=false,intptr_t nativeBase=0)
    {
        if(!candidate || !DeckCaptureSpan(candidate,0x78)) return;
        const intptr_t resolvedBase=nativeBase?nativeBase:reinterpret_cast<intptr_t>(GetModuleHandleW(NULL));
        if(IsDeckBedTask(candidate,ship,resolvedBase)) { out.push_back(candidate); return; }
        const Ogre::Vector3 loc=candidate->getLocation();
        if(!Vector(loc.x,loc.y,loc.z).finite()) return;
        if(candidate->subject.isNull())
        {
            if((loc-goal).squaredLength()>4.0f && !PointWithinShipAirborneEnvelope(ship,loc)) return;
            out.push_back(candidate);
            return;
        }
        // A subject-only queued job has no ship point to write or roll back.
        // Keep the live action for endpoint matching. Cheaply accept positions
        // already in the envelope before resolving a cross-zone object.
        if(!current && DeckApproach::external(Vector(loc.x,loc.y,loc.z),PositionOf(ship))) return;
        if(PointWithinShipAirborneEnvelope(ship,loc) || IsDeckHostOrChild(ship,candidate->subject))
            out.push_back(candidate);
    }

    void AppendTaskLektor(std::vector<Tasker*>& out,const lektor<Tasker*>& lek,Building* ship,const Ogre::Vector3& goal,intptr_t nativeBase=0)
    {
        if(lek.count==0 || lek.count>256 || lek.count>lek.maxSize || !DeckCaptureSpan(lek.stuff,lek.count*sizeof(Tasker*))) return;
        for(unsigned int i=0;i<lek.count;++i)
            AppendRebaseableDeckTask(out,lek.stuff[i],ship,goal,false,nativeBase);
    }

#include "DeckCrewBedPose.inc"
    struct LiveStateSnapshot
    {
        DeckTranslation::Snapshot<HavokCharacter> native;
        CharMovement* movement;
        Character* ownerChar;
        AI* ai; AITaskSytem* tasks;
        Ogre::Vector3 position,destination,pathDestination,flocking,center,aiPosition,personPos,statePos;
        Ogre::Vector3 direction,motion,flockVector,desiredMotion,animationMotion,forcedWaypoint;
        std::vector<float> repulsion[2];
        bool rigidCaptured,hasStatePos;
        std::vector<Tasker*> taskPointers; std::vector<Ogre::Vector3> locations;
        std::vector<CrewBedPose> bedTaskPoses;
        std::vector<float> histories[2];
        void* traces[2]; NativeAlignedStorage::Buffer<0x80> traceBytes[2];
        explicit LiveStateSnapshot(CharMovement* m) : native(*m->havokCharacter),movement(m),ownerChar(NULL),ai(NULL),tasks(NULL),rigidCaptured(false),hasStatePos(false) {}
        size_t capacityBytes() const { return native.capacityBytes()+taskPointers.capacity()*sizeof(Tasker*)+locations.capacity()*sizeof(Ogre::Vector3)+bedTaskPoses.capacity()*sizeof(CrewBedPose); }
        void capture(Character* ch,AI* a,AITaskSytem* t,const std::vector<Tasker*>& liveTasks,bool rigid=false,Building* ship=NULL,intptr_t nativeBase=0)
        {
            native.capture(); ownerChar=ch; ai=a;tasks=t;
            direction=movement->direction;motion=movement->currentMotion;flockVector=movement->flockingVector;
            desiredMotion=movement->desiredMotion;animationMotion=movement->trackingAnimRelocationVector;forcedWaypoint=movement->combatMover.forcedWP;
            rigidCaptured=rigid;
            if(rigid)
            {
                repulsion[0].assign(movement->combatMover.flockFilterX.mHistoryBufferX.begin(),
                    movement->combatMover.flockFilterX.mHistoryBufferX.end());
                repulsion[1].assign(movement->combatMover.flockFilterZ.mHistoryBufferX.begin(),
                    movement->combatMover.flockFilterZ.mHistoryBufferX.end());
            }
            position=movement->pos; destination=movement->destination; pathDestination=movement->pathDestination; flocking=movement->flockingTools.currentPosition;
            center=ai?ai->centerOfMovement:Ogre::Vector3::ZERO; aiPosition=tasks?tasks->pos:Ogre::Vector3::ZERO;
            personPos=ch?ch->pos:Ogre::Vector3::ZERO;
            hasStatePos=(a && a->state && ReadableSpan(a->state,0xD4));
            if(hasStatePos) statePos=NativeDeckProbe::At<Ogre::Vector3>(a->state,0xC8);
            taskPointers.assign(liveTasks.begin(),liveTasks.end()); locations.clear(); locations.reserve(taskPointers.size());
            bedTaskPoses.clear();
            for(size_t i=0;i<taskPointers.size();++i)
            {
                locations.push_back(taskPointers[i]->getLocation());
                if(ship && nativeBase && IsDeckBedTask(taskPointers[i],ship,nativeBase))
                {
                    DeckChildMotion::TaskPoseState ps;
                    if(DeckChildMotion::CaptureTaskBedPose(taskPointers[i],ps))
                        bedTaskPoses.push_back(CrewBedPose(taskPointers[i],ps));
                }
            }
            for(int i=0;i<2;++i)
            {
                histories[i].assign(movement->positionSmoother.filters[i].mHistoryBufferX.begin(),
                    movement->positionSmoother.filters[i].mHistoryBufferX.end());
                traces[i]=movement->tracer?NativeDeckProbe::At<void*>(movement->tracer,8+i*8):NULL;
                if(traces[i]) std::memcpy(traceBytes[i].data,traces[i],0x80);
            }
        }
        void restore()
        {
            native.restore();
            movement->pos=position; movement->destination=destination; movement->pathDestination=pathDestination;
            movement->flockingTools.currentPosition=flocking;
            movement->direction=direction;movement->currentMotion=motion;movement->flockingVector=flockVector;
            movement->desiredMotion=desiredMotion;movement->trackingAnimRelocationVector=animationMotion;movement->combatMover.forcedWP=forcedWaypoint;
            if(rigidCaptured)
            {
                movement->combatMover.flockFilterX.mHistoryBufferX.assign(repulsion[0].begin(),repulsion[0].end());
                movement->combatMover.flockFilterZ.mHistoryBufferX.assign(repulsion[1].begin(),repulsion[1].end());
            }
            for(size_t i=0;i<taskPointers.size();++i) taskPointers[i]->setLocation(locations[i]);
            for(size_t i=0;i<bedTaskPoses.size();++i) bedTaskPoses[i].restore();
            if(ai) ai->centerOfMovement=center; if(tasks) tasks->pos=aiPosition;
            if(ownerChar) ownerChar->pos=personPos;
            if(hasStatePos && ai && ai->state && ReadableSpan(ai->state,0xD4))
                NativeDeckProbe::At<Ogre::Vector3>(ai->state,0xC8)=statePos;
            for(int i=0;i<2;++i)
            {
                movement->positionSmoother.filters[i].mHistoryBufferX.assign(histories[i].begin(),histories[i].end());
                if(traces[i]) std::memcpy(traces[i],traceBytes[i].data,0x80);
            }
            movement->teleportCollisionHull(position);
            if(movement->animation) movement->animation->setPosition(position,movement->getFacingDirection());
        }
    private: LiveStateSnapshot(const LiveStateSnapshot&); LiveStateSnapshot& operator=(const LiveStateSnapshot&);
    };
    NativePlatformMotion::Snapshot g_deckCollisionScratch;
    std::vector<Tasker*> g_deckTaskScratch;
    std::vector<CrewBedPose*> g_deckBedTasks;
    struct TaskProjection
    {
        TargetKey subject;
        Vector before,after;
        bool apply;
        TaskProjection():apply(false) {}
    };
    std::vector<TaskProjection> g_taskProjections;

    // Reused value snapshots: no coverage/seed vector allocation per warmed step.
    std::vector<Vector> g_rigidCoverageBefore,g_rigidSeedBefore,g_rigidSeedNext;
    struct DeckWorldChildStep
    {
        Building* building;Ogre::SceneNode* node;
        bool parentNodeMoves,hasDoorCache,hasTurretAim;
        Ogre::Vector3 oldNode,nextNode,oldMarker,nextMarker;
        Ogre::Quaternion oldRot,nextRot,oldNodeRot,nextNodeRot;
        Vector oldPos,nextPos;
        float oldHeight,newHeight;
        DeckChildMotion::DoorCacheState doorCache;
        DeckChildMotion::TurretAimState turretAim;
        size_t usageStart,usageCount;
        TargetKey usageOwner;
        bool completeUsage,localMotion;
        size_t localStart,angleStart;
        // A retained slot is private to this capture. Optional payloads are
        // consumed only under their reset flags, and recaptured before use.
        void resetCapture()
        {
            parentNodeMoves=hasDoorCache=hasTurretAim=completeUsage=localMotion=false;
            usageStart=usageCount=localStart=angleStart=0;
            usageOwner=TargetKey();
        }
        DeckWorldChildStep() : building(NULL),node(NULL),parentNodeMoves(false),hasDoorCache(false),hasTurretAim(false),
            oldNode(Ogre::Vector3::ZERO),nextNode(Ogre::Vector3::ZERO),
            oldMarker(Ogre::Vector3::ZERO),nextMarker(Ogre::Vector3::ZERO),
            oldRot(Ogre::Quaternion::IDENTITY),nextRot(Ogre::Quaternion::IDENTITY),
            oldNodeRot(Ogre::Quaternion::IDENTITY),nextNodeRot(Ogre::Quaternion::IDENTITY),
            oldHeight(0.0f),newHeight(0.0f),usageStart(0),usageCount(0),completeUsage(false),localMotion(false),localStart(0),angleStart(0) {}
    };
    std::vector<DeckWorldChildStep> g_deckWorldChildren;
    std::vector<DeckChildMotion::UsageNodeState> g_deckWorldUsageNodes;
    bool g_locationNodeReady=false;
    void SyncNodeVisualMarker(void* node,bool turning)
    {
        if(!g_locationNodeReady || !node || !ReadableSpan(node,0x148)) return;
        Ogre::MovableObject* marker=NativeDeckProbe::At<Ogre::MovableObject*>(node,0x140);
        if(!marker || !ReadableSpan(marker,0x80)) return;
        try
        {
            Ogre::SceneNode* sn=marker->getParentSceneNode();
            if(!sn || !ReadableSpan(sn,0x100)) return;
            sn->setPosition(NativeDeckProbe::At<Ogre::Vector3>(node,0x48));
            if(turning) sn->setOrientation(NativeDeckProbe::At<Ogre::Quaternion>(node,0xB0));
        }
        catch(...) {}
    }
    struct PreviewMountScope
    {
        DeckReadBatch::Counts stats;
        DeckReadBatch::Scope reads;
        PreviewMountScope():reads(stats,g_deckChildPhysicalEpoch,g_usageNodeCacheEpoch) {}
    };
#include "DeckMountRuntime.inc"
    DynamicPointerIndex g_deckMovedNodesIndex;
    std::vector<unsigned char> g_visualParentMoves;
    TargetKey g_visualParentHost;
    Ogre::SceneNode* g_visualParentRoot=NULL;
    Ogre::SceneManager* g_visualParentScene=NULL;
    LONG g_visualParentEpoch=-1;
    DynamicPointerIndex g_validatedUsageNodes;
    DynamicPointerIndex g_validatedUsageArrays;
    LONG g_validatedUsageChildEpoch=-1;
    LONG g_validatedUsageNodeEpoch=-1;
    TargetKey g_validatedUsageHost;
    // Independent windows by operation. No logging or allocation in the
    // measured scopes. A visual frame can contain multiple simulation steps.
    struct FlightCost
    {
        unsigned int n;
        LONGLONG total,peak;
        FlightCost():n(0),total(0),peak(0) {}
        void add(LONGLONG elapsed)
        {
            if(elapsed<0) return;
            ++n;total+=elapsed;if(elapsed>peak) peak=elapsed;
        }
        void emit(std::ostream& out,const char* name,double us)
        {
            out<<' '<<name<<"N="<<n<<' '<<name<<"AvgUs="<<(n?total*us/n:0)<<' '<<name<<"MaxUs="<<peak*us;
            *this=FlightCost();
        }
    };
    struct FlightTimer
    {
        FlightCost& dest;
        LARGE_INTEGER start;
        explicit FlightTimer(FlightCost& cost):dest(cost) { QueryPerformanceCounter(&start); }
        ~FlightTimer()
        {
            LARGE_INTEGER end;QueryPerformanceCounter(&end);
            dest.add(end.QuadPart-start.QuadPart);
        }
    };
    struct FlightCosts
    {
        FlightCost capture,collision,crewCapture,localMotion,physics,visual,pick,update,overlap,classify,mountVisual;
        FlightCost childLookup,colliderCapture,mountCapture,mountCommit;
        DeckReadBatch::Counts reads;
        VehicleCollision::BoundsPolicy boundsPolicy;
        VehicleCollision::BoundsEvidence boundsEvidence;
        unsigned int boundsFast,boundsFallback,boundsChecks;
        unsigned int supportFull,supportLearned,supportDirect,supportFallback,supportRecovered,supportMatched,supportConflict,supportAcquire;
        unsigned int angleReused,angleRebased,angleSkipped,rigidReused,rigidRebased,rigidSkipped;
        unsigned int routeReused,routeWrites,routeUnchanged,taskReused;
        unsigned int selfShapes,triggerShapes,otherShapes,incompleteQueries,sharedForecasts,anchoredFeet;
        unsigned int movedSteps,approachSteps,approachMembers,busyFrames,limitedFrames,crewPublished,crewSkipped,crewChanged,crewBasis;
        FlightCosts():boundsFast(0),boundsFallback(0),boundsChecks(0),supportFull(0),supportLearned(0),supportDirect(0),supportFallback(0),supportRecovered(0),supportMatched(0),supportConflict(0),supportAcquire(0),angleReused(0),angleRebased(0),angleSkipped(0),rigidReused(0),rigidRebased(0),rigidSkipped(0),routeReused(0),routeWrites(0),routeUnchanged(0),taskReused(0),selfShapes(0),triggerShapes(0),otherShapes(0),incompleteQueries(0),sharedForecasts(0),anchoredFeet(0),movedSteps(0),approachSteps(0),approachMembers(0),busyFrames(0),limitedFrames(0),crewPublished(0),crewSkipped(0),crewChanged(0),crewBasis(0) {}
        void report()
        {
            if(visual.n<240) return;
            LARGE_INTEGER hz;if(!QueryPerformanceFrequency(&hz) || hz.QuadPart<=0) return;
            const double us=1000000.0/hz.QuadPart;
            std::ostringstream out;out<<std::fixed<<std::setprecision(2)<<"DECK_FLIGHT_COST";
            capture.emit(out,"capture",us);collision.emit(out,"collision",us);
            childLookup.emit(out,"childLookup",us);colliderCapture.emit(out,"colliderCapture",us);
            mountCapture.emit(out,"mountCapture",us);mountCommit.emit(out,"mountCommit",us);
            out<<" spanChecks="<<reads.calls<<" spanQueries="<<reads.queries<<" spanHits="<<reads.hits;
            reads=DeckReadBatch::Counts();
            crewCapture.emit(out,"crewCapture",us);localMotion.emit(out,"localMotion",us);physics.emit(out,"physics",us);
            visual.emit(out,"visualGrid",us);pick.emit(out,"pick",us);
            update.emit(out,"update",us);
            // Nested timings. Classification is included in overlap, which
            // is included in collision. Mount drawing is in visualGrid.
            overlap.emit(out,"overlap",us);classify.emit(out,"classify",us);mountVisual.emit(out,"mountVisual",us);
            out<<" selfShapes="<<selfShapes<<" triggerShapes="<<triggerShapes<<" otherShapes="<<otherShapes
               <<" incompleteQueries="<<incompleteQueries<<" boundsFast="<<boundsFast<<" boundsFallback="<<boundsFallback
               <<" boundsChecks="<<boundsChecks<<" boundsDisabled="<<boundsPolicy.disabled;
            std::ostringstream detail;
            detail<<"DECK_LOCAL_COST boundsExternal="<<boundsEvidence.external<<" boundsBlocked="<<boundsEvidence.blocked
               <<" boundsOwner="<<boundsEvidence.actorMatches<<" boundsEmpty="<<boundsEvidence.empty
               <<" boundsOverflow="<<boundsEvidence.overflow<<" boundsBudget="<<boundsEvidence.budget;
            boundsEvidence=VehicleCollision::BoundsEvidence();
            boundsFast=boundsFallback=boundsChecks=0;
            detail<<" supportFull="<<supportFull<<" supportLearned="<<supportLearned
                <<" supportDirect="<<supportDirect<<" supportFallback="<<supportFallback;
            detail<<" supportRecovered="<<supportRecovered<<" supportMatched="<<supportMatched
                  <<" supportConflict="<<supportConflict<<" supportAcquire="<<supportAcquire;
            supportMatched=supportConflict=supportAcquire=0;
            supportFull=supportLearned=supportDirect=supportFallback=supportRecovered=0;
            detail<<" angleReused="<<angleReused<<" angleRebased="<<angleRebased<<" angleSkipped="<<angleSkipped;
            detail<<" rigidReused="<<rigidReused<<" rigidRebased="<<rigidRebased<<" rigidSkipped="<<rigidSkipped;
            angleReused=angleRebased=angleSkipped=rigidReused=rigidRebased=rigidSkipped=0;
            detail<<" routeReused="<<routeReused<<" routeWrites="<<routeWrites<<" routeUnchanged="<<routeUnchanged
               <<" taskReused="<<taskReused<<" steps="<<movedSteps<<" crewPublished="<<crewPublished
               <<" crewSkipped="<<crewSkipped<<" crewChanged="<<crewChanged<<" crewBasis="<<crewBasis;
            Record(detail.str());
            routeReused=routeWrites=routeUnchanged=taskReused=0;
            selfShapes=triggerShapes=otherShapes=incompleteQueries=0;
            out<<" movedSteps="<<movedSteps<<" approachSteps="<<approachSteps<<" approachMembers="<<approachMembers
               <<" anchoredFeet="<<anchoredFeet<<" sharedForecasts="<<sharedForecasts<<" busyFrames="<<busyFrames<<" limitedFrames="<<limitedFrames;
            crewPublished=crewSkipped=crewChanged=crewBasis=0;
            anchoredFeet=sharedForecasts=0;
            movedSteps=approachSteps=approachMembers=busyFrames=limitedFrames=0;
            Record(out.str());
        }
    } g_flightCosts;
    std::vector<Building*> g_stepChildScratch,g_visualChildScratch;
#include "DeckLocalMotionRuntime.inc"

    struct DeckDetachedLight
    {
        size_t childIndex;
        TargetKey ownerKey;
        Ogre::Light* light;
        Ogre::SceneNode* node;
        bool parentNodeMoves;
        DeckDetachedLight():childIndex(0),light(NULL),node(NULL),parentNodeMoves(false) {}
    };
    struct DeckWorldLightStep
    {
        Ogre::Light* light;
        Ogre::SceneNode* node;
        bool parentNodeMoves;
        Ogre::Vector3 oldPos,nextPos;
        Ogre::Quaternion oldRot,nextRot;
        DeckWorldLightStep():light(NULL),node(NULL),parentNodeMoves(false),
            oldPos(Ogre::Vector3::ZERO),nextPos(Ogre::Vector3::ZERO),
            oldRot(Ogre::Quaternion::IDENTITY),nextRot(Ogre::Quaternion::IDENTITY) {}
    };
    std::vector<DeckDetachedLight> g_visualDetachedLights,g_stepDetachedLights;
    std::vector<DeckWorldLightStep> g_deckWorldLights;

    void CollectBuildingLightEntriesFromCollection(
        Building* cb,size_t childIndex,const TargetKey& ownerKey,
        PhysicsCollection* col,Ogre::SceneNode* shipRoot,Ogre::SceneManager* sceneManager,
        DynamicPointerIndex& seenNodes,std::vector<DeckDetachedLight>& out)
    {
        if(!cb || !col || !sceneManager || !ReadableSpan(col,sizeof(PhysicsCollection))) return;
        if(col->lights.count==0 || col->lights.count>128 || col->lights.count>col->lights.maxSize || !col->lights.stuff) return;
        if(!ReadableSpan(col->lights.stuff,col->lights.count*sizeof(PhysicsCollection::LightEnt*))) return;
        for(unsigned int li=0;li<col->lights.count;++li)
        {
            PhysicsCollection::LightEnt* le=col->lights.stuff[li];
            if(!le || !ReadableSpan(le,sizeof(PhysicsCollection::LightEnt))) continue;
            Ogre::Light* light=le->light;
            if(!light || !ReadableSpan(light,sizeof(void*))) continue;
            Ogre::SceneNode* lnode=light->getParentSceneNode();
            if(!lnode || lnode->getCreator()!=sceneManager || seenNodes.find(lnode)) continue;
            if(lnode==shipRoot || (cb->rootNode && lnode==cb->rootNode)) continue;
            bool parentMoves=false;
            for(Ogre::SceneNode* anc=lnode->getParentSceneNode();anc!=NULL;anc=anc->getParentSceneNode())
            {
                if(anc==shipRoot || g_deckMovedNodesIndex.find(anc)) { parentMoves=true;break; }
            }
            seenNodes.insert(lnode,1);
            DeckDetachedLight entry;
            entry.childIndex=childIndex;
            entry.ownerKey=ownerKey;
            entry.light=light;
            entry.node=lnode;
            entry.parentNodeMoves=parentMoves;
            out.push_back(entry);
        }
    }

    void CollectDeckLights(Building* ship,const std::vector<Building*>& childBuildings,
        Ogre::SceneNode* shipRoot,Ogre::SceneManager* sceneManager,std::vector<DeckDetachedLight>& out)
    {
        out.clear();
        if(!sceneManager) return;
        DynamicPointerIndex seenNodes;
        for(size_t ci=0;ci<childBuildings.size();++ci)
        {
            Building* cb=childBuildings[ci];
            if(!cb || cb->isDestroyed()) continue;
            const TargetKey ownerKey(cb->getHandle());
            if(cb->isPhysical() && cb->physical)
                CollectBuildingLightEntriesFromCollection(cb,ci,ownerKey,cb->physical,shipRoot,sceneManager,seenNodes,out);
            if(cb->myInterior && ReadableSpan(cb->myInterior,0x168) && NativeDeckProbe::At<void*>(cb->myInterior,0)==cb)
            {
                PhysicsCollection* interiorPhys=NativeDeckProbe::At<PhysicsCollection*>(cb->myInterior,0x10);
                if(interiorPhys)
                    CollectBuildingLightEntriesFromCollection(cb,ci,ownerKey,interiorPhys,shipRoot,sceneManager,seenNodes,out);
            }
        }
        if(ship && !ship->isDestroyed())
        {
            const TargetKey shipKey(ship->getHandle());
            if(ship->isPhysical() && ship->physical)
                CollectBuildingLightEntriesFromCollection(ship,childBuildings.size(),shipKey,ship->physical,shipRoot,sceneManager,seenNodes,out);
            if(ship->myInterior && ReadableSpan(ship->myInterior,0x168) && NativeDeckProbe::At<void*>(ship->myInterior,0)==ship)
            {
                PhysicsCollection* shipInteriorPhys=NativeDeckProbe::At<PhysicsCollection*>(ship->myInterior,0x10);
                if(shipInteriorPhys)
                    CollectBuildingLightEntriesFromCollection(ship,childBuildings.size(),shipKey,shipInteriorPhys,shipRoot,sceneManager,seenNodes,out);
            }
        }
    }

#include "DeckOccupantRuntime.inc"

    struct DeckWorldStep
    {
        typedef DeckWorldChildStep ChildStep;
        DeckContext owner,retryMember;
        unsigned int bowMissFace;
        Building* building;Ogre::SceneNode* node;
        std::vector<ChildStep>& children;
        Vector delta,oldOrigin,oldPosition,nextPosition,sceneOrigin;
        Ogre::SceneManager* sceneManager;
        Ogre::Vector3 oldNode,nextNode;
        Ogre::Quaternion oldRotation,nextRotation,oldNodeRotation,nextNodeRotation;
        DeckRigid::Transform transform;
        NativeDeckProbe::Buffer<64> oldNavPose,nextNavPose;
        MovementControls::Session oldSession;
        float oldHeight,newHeight;
        SpatialState spatial;
        unsigned int oldShifts;
        bool turning,oldSeedValid,deferVisualAndGrid;
        bool sampleInteraction;
        LONG interactionChildEpoch,interactionNodeEpoch;
        DeckLocalMotion::Frame localFrame,bodyRenderFrame;
        TargetKey oldSeedTarget;Ogre::Aabb oldSeedBounds;
        NativePlatformMotion::Snapshot& collision;
        DeckWorldStep(const DeckContext& root,Building* b,const Vector& next,float height,double yaw,bool deferVisGrid=false)
            :owner(root),building(b),node(b->rootNode),children(g_deckWorldChildren),delta(next-PositionOf(b)),oldOrigin(root->deck.origin()),
             oldPosition(PositionOf(b)),nextPosition(next),oldNode(node->getPosition()),oldRotation(b->getOrientation()),
             nextRotation(Ogre::Quaternion(Ogre::Radian(static_cast<float>(yaw)),Ogre::Vector3::UNIT_Y)*oldRotation),
             oldNodeRotation(node->getOrientation()),transform(oldPosition,next,yaw),oldSession(g_session),
             oldHeight(b->heightAboveGround),newHeight(height),spatial(g_spatial.find(TargetKey(root->platform))->second),
             oldShifts(root->shifts),turning(fabs(yaw)>1e-12),deferVisualAndGrid(deferVisGrid),
             localFrame(oldPosition,LocalHeading(oldRotation),nextPosition,0),bodyRenderFrame(localFrame),collision(g_deckCollisionScratch),swept(false)
        {
            bowMissFace=~0U;
            if(!NativeRigidApi::sceneCoordinatesReady || !(sceneManager=node->getCreator()))
                throw std::runtime_error("native renderer coordinate contract unavailable");
            const Ogre::Vector3 origin=sceneManager->getRelativeOrigin();sceneOrigin=Vector(origin.x,origin.y,origin.z);
            const TargetKey hostIdentity(root->platform);
            const float observed[4]={oldRotation.w,oldRotation.x,oldRotation.y,oldRotation.z};
            if(g_localMotion.heading.stage(hostIdentity,g_interactionVoyage,observed,yaw,yaw))
            {
                const float* q=g_localMotion.heading.output();
                nextRotation=Ogre::Quaternion(q[0],q[1],q[2],q[3]);
                transform=DeckRigid::Transform(oldPosition,nextPosition,yaw);
                turning=fabs(yaw)>1e-12;
            }
            else nextRotation.normalise();
            const DeckRigid::Transform rendererMotion=SceneCoordinates::RendererMotion(transform,sceneOrigin);
            localFrame.toWorld=DeckRigid::Transform(Vector(),nextPosition,LocalHeading(nextRotation));
            LocalFacilityMotion::Scope rootScope;rootScope.ship=hostIdentity;rootScope.voyage=g_interactionVoyage;
            bodyRenderFrame.toWorld=localFrame.toWorld;bodyRenderFrame.origin=sceneOrigin;
            g_localMotion.bodyPoints.begin(rootScope,bodyRenderFrame);
            const Ogre::Vector3 worldNode=node->_getDerivedPositionUpdated();
            const Ogre::Quaternion worldOrientation=node->_getDerivedOrientationUpdated();
            const Vector nodePosition(worldNode.x,worldNode.y,worldNode.z);
            const Vector wanted=g_localMotion.bodyPoints.add(bodyRenderFrame,hostIdentity,reinterpret_cast<size_t>(node),
                DeckLocalMotion::RENDER,nodePosition,rendererMotion.point(nodePosition));
            const Ogre::Vector3 wantedWorld(static_cast<float>(wanted.x),static_cast<float>(wanted.y),static_cast<float>(wanted.z));
            Ogre::Quaternion wantedOrientation=Ogre::Quaternion(Ogre::Radian(static_cast<float>(yaw)),Ogre::Vector3::UNIT_Y)*worldOrientation;
            if(turning)
            {
                g_localMotion.bodyAngles.begin(rootScope,localFrame,yaw,1);
                LocalFacilityMotion::project(g_localMotion.bodyAngles,hostIdentity,reinterpret_cast<size_t>(node),
                    DeckOrientation::RENDER,worldOrientation,wantedOrientation);
            }
            Ogre::Node* parent=node->getParent();
            nextNode=parent?parent->convertWorldToLocalPosition(wantedWorld):wantedWorld;
            nextNodeRotation=parent && node->getInheritOrientation()?parent->convertWorldToLocalOrientation(wantedOrientation):wantedOrientation;
            validateSceneFrame();
            FlightTimer captureTimer(g_flightCosts.capture);
            std::vector<Building*>& childBuildings=g_stepChildScratch;
            {
                FlightTimer lookupTimer(g_flightCosts.childLookup);
                GetCachedDeckChildBuildings(b,root->api.base,childBuildings,false);
            }
            {
                FlightTimer colliderTimer(g_flightCosts.colliderCapture);
                DeckReadBatch::Scope reads(g_flightCosts.reads,g_deckChildPhysicalEpoch,g_usageNodeCacheEpoch,true);
                const bool verifyCapture=g_diagnostics || !root->shared->colliderLifetime || !root->shared->shapePoses.prepared();
                StabilizeDeckCollisionSnapshot(root,b,collision,childBuildings,turning,NULL,verifyCapture);
            }
            const Ogre::Quaternion dYawQ(Ogre::Radian(static_cast<float>(yaw)),Ogre::Vector3::UNIT_Y);
            // Deferred frames build this index once, in the visual commit.
            if(!deferVisualAndGrid)
            {
                g_deckMovedNodesIndex.clear();
                g_deckMovedNodesIndex.reserve(1+childBuildings.size());
                for(size_t ci=0;ci<childBuildings.size();++ci)
                {
                    Building* cb=childBuildings[ci];
                    if(cb && cb->rootNode && cb->rootNode->getCreator()==sceneManager)
                        g_deckMovedNodesIndex.insert(cb->rootNode,ci+1);
                }
            }
            const LONG curChildEpoch=InterlockedCompareExchange(&g_deckChildPhysicalEpoch,0,0);
            const LONG curUsageEpoch=InterlockedCompareExchange(&g_usageNodeCacheEpoch,0,0);
            sampleInteraction=g_firstInteractionSample || g_freeReport>=(g_diagnostics?0.5f:2.0f) || !FlightMotionActive();
            interactionChildEpoch=curChildEpoch;interactionNodeEpoch=curUsageEpoch;
            const TargetKey hostKey(root->platform);
            if(!(g_validatedUsageHost==hostKey) || g_validatedUsageChildEpoch!=curChildEpoch || g_validatedUsageNodeEpoch!=curUsageEpoch)
            {
                g_validatedUsageNodes.clear();
                g_validatedUsageArrays.clear();
                g_validatedUsageHost=hostKey;
                g_validatedUsageChildEpoch=curChildEpoch;
                g_validatedUsageNodeEpoch=curUsageEpoch;
            }
            {
                FlightTimer mountTimer(g_flightCosts.mountCapture);
                DeckReadBatch::Scope reads(g_flightCosts.reads,g_deckChildPhysicalEpoch,g_usageNodeCacheEpoch,true);
                CaptureDeckMounts(b,childBuildings,root->api.base,curChildEpoch,curUsageEpoch);
            }
            children.resize(childBuildings.size());
            size_t capturedCount=0;
            g_occupiedDeckSites.clear();
            g_deckWorldUsageNodes.clear();
            g_deckWorldLights.clear();
            if(!deferVisualAndGrid)
            {
                CollectDeckLights(b,childBuildings,node,sceneManager,g_stepDetachedLights);
                g_deckWorldLights.reserve(g_stepDetachedLights.size());
                for(size_t ldi=0;ldi<g_stepDetachedLights.size();++ldi)
                {
                    const DeckDetachedLight& dl=g_stepDetachedLights[ldi];
                    DeckWorldLightStep ls;
                    ls.light=dl.light;
                    ls.node=dl.node;
                    ls.parentNodeMoves=dl.parentNodeMoves;
                    ls.oldPos=dl.node->getPosition();
                    ls.oldRot=dl.node->getOrientation();
                    const Ogre::Vector3 lWorldNode=dl.node->_getDerivedPositionUpdated();
                    const Ogre::Quaternion lWorldOri=dl.node->_getDerivedOrientationUpdated();
                    const Vector lWanted=rendererMotion.point(Vector(lWorldNode.x,lWorldNode.y,lWorldNode.z));
                    const Ogre::Vector3 lWantedWorld(static_cast<float>(lWanted.x),static_cast<float>(lWanted.y),static_cast<float>(lWanted.z));
                    const Ogre::Quaternion lWantedOri=dYawQ*lWorldOri;
                    Ogre::Node* lParent=dl.node->getParent();
                    ls.nextPos=lParent?lParent->convertWorldToLocalPosition(lWantedWorld):lWantedWorld;
                    ls.nextRot=(lParent && dl.node->getInheritOrientation())?lParent->convertWorldToLocalOrientation(lWantedOri):lWantedOri;
                    g_deckWorldLights.push_back(ls);
                }
            }
            for(size_t ci=0;ci<childBuildings.size();++ci)
            {
                Building* cb=childBuildings[ci];
                if(!cb) continue;
                Ogre::SceneNode* cnode=(!deferVisualAndGrid && cb->rootNode && cb->rootNode->getCreator()==sceneManager)?cb->rootNode:NULL;
                ChildStep& cs=children[capturedCount++];
                cs.resetCapture();
                cs.building=cb;cs.node=cnode;
                cs.oldPos=PositionOf(cb);
                cs.nextPos=transform.point(cs.oldPos);
                cs.oldRot=cb->getOrientation();
                cs.nextRot=cs.oldRot;
                if(turning) { cs.nextRot=dYawQ*cs.oldRot;cs.nextRot.normalise(); }
                cs.oldHeight=cb->heightAboveGround;
                if(cb->isFurnitureOf || !cb->isInsideBuilding.isNull() || !cb->getMountedBuilding().isNull())
                    cs.newHeight=cs.oldHeight;
                else
                    cs.newHeight=cs.oldHeight+static_cast<float>(cs.nextPos.y-cs.oldPos.y);
                if(cnode && !deferVisualAndGrid)
                {
                    for(Ogre::SceneNode* anc=cnode->getParentSceneNode();anc!=NULL;anc=anc->getParentSceneNode())
                    {
                        if(anc==node || g_deckMovedNodesIndex.find(anc)) { cs.parentNodeMoves=true;break; }
                    }
                    cs.oldNode=cnode->getPosition();
                    cs.oldNodeRot=cnode->getOrientation();
                    const Ogre::Vector3 cWorldNode=cnode->_getDerivedPositionUpdated();
                    const Ogre::Quaternion cWorldOri=cnode->_getDerivedOrientationUpdated();
                    const Vector cWanted=rendererMotion.point(Vector(cWorldNode.x,cWorldNode.y,cWorldNode.z));
                    const Ogre::Vector3 cWantedWorld(static_cast<float>(cWanted.x),static_cast<float>(cWanted.y),static_cast<float>(cWanted.z));
                    const Ogre::Quaternion cWantedOri=dYawQ*cWorldOri;
                    Ogre::Node* cParent=cnode->getParent();
                    cs.nextNode=cParent?cParent->convertWorldToLocalPosition(cWantedWorld):cWantedWorld;
                    cs.nextNodeRot=cParent && cnode->getInheritOrientation()?cParent->convertWorldToLocalOrientation(cWantedOri):cWantedOri;
                }
                cs.oldMarker=cb->positionMarker;
                const Vector nextMarkerV=transform.point(Vector(cs.oldMarker.x,cs.oldMarker.y,cs.oldMarker.z));
                cs.nextMarker=Ogre::Vector3(static_cast<float>(nextMarkerV.x),static_cast<float>(nextMarkerV.y),static_cast<float>(nextMarkerV.z));
                cs.usageStart=g_deckWorldUsageNodes.size();
                cs.usageCount=0;
                if(!cb->usageNodes.count) { cs.usageOwner=TargetKey(cb->getHandle());cs.completeUsage=true; }
                else if(cb->usageNodes.count<=128 && cb->usageNodes.count<=cb->usageNodes.maxSize)
                {
                    const bool arraySafe=DeckUsageValidation::array(g_validatedUsageArrays,
                        cb->usageNodes.stuff,cb->usageNodes.count,ReadableSpan);
                    if(arraySafe)
                    {
                        cs.usageOwner=TargetKey(cb->getHandle());
                        for(unsigned int ui=0;ui<cb->usageNodes.count;++ui)
                        {
                            UsageNode* u=cb->usageNodes[ui];
                            if(!u) continue;
                            const bool known=DeckUsageValidation::owned(g_validatedUsageNodes,u,cb);
                            if(!known && (!g_usagePoseReady || !ReadableSpan(u,0x1B0))) continue;
                            // A recycled address can keep the same owner pointer while its serial changes.
                            if(NativeDeckProbe::At<intptr_t>(u,0)!=root->api.base+0x16C4B78 ||
                               !(TargetKey(NativeDeckProbe::At<hand>(u,0xD0))==cs.usageOwner)) continue;
                            if(!known) g_validatedUsageNodes.insert(u,reinterpret_cast<size_t>(cb),true);
                            DeckChildMotion::UsageNodeState us;
                            if(DeckChildMotion::CaptureUsageNode(u,us))
                            {
                                g_deckWorldUsageNodes.push_back(us);
                                ++cs.usageCount;
                            }
                        }
                        cs.completeUsage=cs.usageCount==cb->usageNodes.count;
                    }
                }
                if((cb->isDoor() || cb->imADoor) && ReadableSpan(cb,0x3EC))
                {
                    DeckChildMotion::CaptureDoorCache(cb,cs.doorCache);
                    cs.hasDoorCache=true;
                }
                if(cb->getBuildingClass()==BCTYPE_TURRET && ReadableSpan(cb,0x4B8))
                    cs.hasTurretAim=DeckChildMotion::CaptureTurretAim(cb,cs.turretAim);
                CollectOccupiedSite(cb);
            }
            children.resize(capturedCount);
            owner->deck.capturePose(oldNavPose);
            const Ogre::Quaternion difference=nextRotation*owner->initialPlatformRotation.Inverse();
            const Ogre::Vector3 forward=difference*Ogre::Vector3::UNIT_Z;
            const double absoluteYaw=atan2(forward.x,forward.z);
            const DeckRigid::Transform absolute(owner->initialPlatformPosition,nextPosition,absoluteYaw);
            std::memcpy(nextNavPose.data,owner->shared->initialPose.data,64);
            for(int i=0;i<3;++i) absolute.raw(nextNavPose.data+i*16,false);
            absolute.raw(nextNavPose.data+48,true,0.1);
            g_rigidCoverageBefore.assign(g_coverageLocal.begin(),g_coverageLocal.end());
            oldSeedValid=g_deckSeeds.snapshot(g_rigidSeedBefore,&oldSeedTarget,&oldSeedBounds);
        }
        void validateSceneFrame() const
        {
            if(!node || node->getCreator()!=sceneManager) throw std::runtime_error("ship renderer manager changed");
            const Ogre::Vector3 now=sceneManager->getRelativeOrigin();
            if(!SceneCoordinates::SameOrigin(sceneOrigin,Vector(now.x,now.y,now.z)))
                throw std::runtime_error("ship renderer origin changed during rigid step");
        }
        bool swept;
        void translate()
        {
            validateSceneFrame();
            FlightTimer physicalTimer(g_flightCosts.physics);
            const bool verifyStep=g_diagnostics;
            if(turning) { collision.rigid(transform,swept,verifyStep);owner->deck.setPose(nextNavPose); }
            else
            {
                collision.translate(delta,swept,verifyStep);
                owner->deck.translate(NativeDeckProbe::Value(NativeDeckProbe::At<TransientSeeds::Point4>(nextNavPose.data,48))*10.0-owner->deck.origin());
            }
        }
        void commit()
        {
            g_localMotion.tasks.begin(g_localMotion.staged,localFrame);
            for(size_t i=0;i<g_deckTaskScratch.size();++i)
            {
                Tasker* task=g_deckTaskScratch[i];
                // Only poses backed by a rollback snapshot can be written.
                if(CrewBedPose* saved=FindCrewBed(g_deckBedTasks,task))
                {
                    if(IsDeckBedTask(task,building,owner->api.base) && saved->unchanged())
                    {
                        const DeckChildMotion::TaskPoseState& ps=saved->before;
                        const Vector bedBefore=DeckLocalMotion::load(ps.position);
                        Vector bedAfter=transform.point(bedBefore);
                        if(deferVisualAndGrid)
                        {
                            // Distinct tag (+0xA4) so it never collides with Tasker::location in g_localMotion.tasks.
                            bedAfter=g_localMotion.tasks.add(localFrame,TargetKey(task->subject),
                                reinterpret_cast<size_t>(task)+DeckChildMotion::TASK_BED_POS_OFFSET,
                                DeckLocalMotion::OCCUPIED_POSE,bedBefore,bedAfter);
                        }
                        saved->publish(transform,turning,deferVisualAndGrid?&bedAfter:NULL);
                        static unsigned int s_bedShiftSamples=0;
                        if(++s_bedShiftSamples<=4 || !(s_bedShiftSamples&(s_bedShiftSamples-1)))
                        {
                            std::ostringstream ev;
                            ev<<"DECK_BED_TASK_SHIFTED count="<<s_bedShiftSamples
                              <<" subject="<<task->subject.index<<':'<<task->subject.serial
                              <<" turning="<<turning
                              <<" after=("<<bedAfter.x<<','<<bedAfter.y<<','<<bedAfter.z<<')';
                            Record(ev.str());
                        }
                    }
                }
                Ogre::Vector3 p=task->getLocation();
                if(!task->subject.isNull() && DeckApproach::external(Vector(p.x,p.y,p.z),oldPosition)) continue;
                if(i<g_taskProjections.size() && g_taskProjections[i].apply &&
                   g_taskProjections[i].subject==TargetKey(task->subject) &&
                   DeckLocalMotion::same(Vector(p.x,p.y,p.z),g_taskProjections[i].before))
                    DeckLocalMotion::store(&p,g_taskProjections[i].after);
                else if(deferVisualAndGrid)
                {
                    const Vector before(p.x,p.y,p.z);
                    const Vector after=g_localMotion.tasks.add(localFrame,TargetKey(task->subject),
                        reinterpret_cast<size_t>(task),DeckLocalMotion::TASK_POINT,before,transform.point(before));
                    DeckLocalMotion::store(&p,after);
                }
                else transform.raw(&p,true);
                task->setLocation(p);
            }
            ShiftUnlistedOccupants(owner->api.base,transform,turning,localFrame,g_localMotion.tasks,
                deferVisualAndGrid,g_deckTaskScratch);
            finishCommit();
        }
        void finishCommit()
        {
            collision.requireLive();
            validateSceneFrame();
            node->setPosition(nextNode);
            if(turning) node->setOrientation(nextNodeRotation);
            building->pos=Ogre::Vector3(static_cast<float>(nextPosition.x),static_cast<float>(nextPosition.y),static_cast<float>(nextPosition.z));
            building->rot=nextRotation;building->heightAboveGround=newHeight;
            building->notifyChange();node->getCreator()->notifyStaticDirty(node);building->recalculateWorldAABB();
            if(!RepairVehicleGrid(building)) throw std::runtime_error("vehicle spatial-grid commit rejected");
            for(size_t ci=0;ci<children.size();++ci)
            {
                ChildStep& cs=children[ci];
                if(!deferVisualAndGrid && cs.node)
                {
                    if(!cs.parentNodeMoves) cs.node->setPosition(cs.nextNode);
                    if(turning && (!cs.parentNodeMoves || !cs.node->getInheritOrientation())) cs.node->setOrientation(cs.nextNodeRot);
                }
                cs.building->pos=Ogre::Vector3(static_cast<float>(cs.nextPos.x),static_cast<float>(cs.nextPos.y),static_cast<float>(cs.nextPos.z));
                if(turning) cs.building->rot=cs.nextRot;
                if(cs.newHeight!=cs.oldHeight) cs.building->heightAboveGround=cs.newHeight;
                cs.building->positionMarker=cs.nextMarker;
                for(size_t ui=0;ui<cs.usageCount;++ui)
                {
                    const size_t at=cs.localStart+2*ui;
                    DeckChildMotion::ApplyUsageNode(g_deckWorldUsageNodes[cs.usageStart+ui],transform,turning,
                        cs.localMotion?&g_localMotion.simulation.output(at):NULL,
                        cs.localMotion?&g_localMotion.simulation.output(at+1):NULL,
                        cs.localMotion && turning?&g_localMotion.angles.output(cs.angleStart+ui):NULL);
                    if(!deferVisualAndGrid) SyncNodeVisualMarker(g_deckWorldUsageNodes[cs.usageStart+ui].node,turning);
                }
                if(cs.hasDoorCache)
                    DeckChildMotion::ApplyDoorCache(cs.building,cs.doorCache,transform);
                if(cs.hasTurretAim)
                    DeckChildMotion::ApplyTurretAim(cs.building,cs.turretAim,transform,turning);
                if(!deferVisualAndGrid)
                {
                    cs.building->notifyChange();
                    if(cs.node && cs.node->getCreator()) cs.node->getCreator()->notifyStaticDirty(cs.node);
                    cs.building->recalculateWorldAABB();
                    RepairVehicleGrid(cs.building);
                }
            }
            if(!deferVisualAndGrid)
            {
                for(size_t ldi=0;ldi<g_deckWorldLights.size();++ldi)
                {
                    const DeckWorldLightStep& ls=g_deckWorldLights[ldi];
                    if(!ls.light || !ls.node || ls.node->getCreator()!=sceneManager) continue;
                    if(!ls.parentNodeMoves) ls.node->setPosition(ls.nextPos);
                    if(turning && (!ls.parentNodeMoves || !ls.node->getInheritOrientation())) ls.node->setOrientation(ls.nextRot);
                    sceneManager->notifyStaticDirty(ls.node);
                    sceneManager->notifyStaticAabbDirty(ls.light);
                }
            }
            if(!g_deckWorldLocationNodes.empty())
            {
                FlightTimer mountTimer(g_flightCosts.mountCommit);
                DeckReadBatch::Scope reads(g_flightCosts.reads,g_deckChildPhysicalEpoch,g_usageNodeCacheEpoch,true);
                MountList liveMounts;
                if(!liveMounts.read()) g_mountDirty=true;
                else for(size_t lni=0;lni<g_deckWorldLocationNodes.size();++lni)
                {
                    MountStep& step=g_deckWorldLocationNodes[lni];
                    const MountEntry& e=g_cachedDeckLocationNodes[step.index];
                    if(!e.live(liveMounts,owner->api.base) || (e.child && (e.child>children.size() ||
                        !(TargetKey(children[e.child-1].building->getHandle())==e.owner))))
                    { g_mountDirty=true;continue; }
                    const Vector observed=DeckLocalMotion::load(step.position);
                    const Vector before=e.child?children[e.child-1].oldPos:oldPosition;
                    const Vector after=e.child?children[e.child-1].nextPos:nextPosition;
                    const bool projected=step.staged.project(e.basis,localFrame,g_interactionVoyage,before,after,
                        observed,transform.point(observed));
                    const DeckOrientation::Result* angle=NULL;
                    if(projected && turning && deferVisualAndGrid)
                        angle=&g_localMotion.angles.add(e.owner,reinterpret_cast<size_t>(step.node),
                            DeckOrientation::MOUNT,step.orientation);
                    DeckChildMotion::ApplyLocationNode(step,transform,turning,projected?&step.staged.expected:NULL,angle);
                    step.applied=true;
                    if(!deferVisualAndGrid) SyncImmediateMount(step.node,sceneManager,sceneOrigin);
                }
            }
            SpatialState& state=g_spatial.find(TargetKey(owner->platform))->second;
            if(!state.displacedNavigation) { state.previousNavigationBounds=state.bounds;state.displacedNavigation=true; }
            state.position=building->pos;state.bounds=building->getAABB();state.dirty=true;
            owner->platformPosition=PositionOf(building);owner->platformRotation=nextRotation;++owner->shifts;
            if(turning)
            {
                if(!g_session.orient(nextRotation.w,nextRotation.x,nextRotation.y,nextRotation.z)) throw std::runtime_error("vehicle heading update rejected");
                for(size_t i=0;i<g_coverageLocal.size();++i) g_coverageLocal[i]=transform.direction(g_coverageLocal[i]);
            }
            if(g_coverageTarget==TargetKey(owner->platform) && !g_coverageLocal.empty())
            {
                g_rigidSeedNext.clear();
                for(size_t i=0;i<g_coverageLocal.size();++i) g_rigidSeedNext.push_back(nextPosition+g_coverageLocal[i]);
                g_deckSeeds.replace(g_rigidSeedNext,TargetKey(owner->platform),state.bounds);
            }
            if(OwnVehicle(building)) SyncShipTownPositionFast(building);
        }
        void restore()
        {
            bool restored=true;
            try { RestoreUnlistedOccupants(owner->api.base); } catch(...) { restored=false; }
            try { collision.restore(); } catch(...) { restored=false; }
            try { if(turning) owner->deck.setPose(oldNavPose);else owner->deck.translate(oldOrigin-owner->deck.origin()); } catch(...) { restored=false; }
            owner->platformPosition=oldPosition;owner->platformRotation=oldRotation;owner->shifts=oldShifts;g_session=oldSession;
            g_spatial.find(TargetKey(owner->platform))->second=spatial;
            g_coverageLocal.assign(g_rigidCoverageBefore.begin(),g_rigidCoverageBefore.end());
            if(oldSeedValid) g_deckSeeds.replace(g_rigidSeedBefore,oldSeedTarget,oldSeedBounds);else g_deckSeeds.clear();
            try
            {
                building->pos=Ogre::Vector3(static_cast<float>(oldPosition.x),static_cast<float>(oldPosition.y),static_cast<float>(oldPosition.z));
                building->rot=oldRotation;building->heightAboveGround=oldHeight;node->setPosition(oldNode);node->setOrientation(oldNodeRotation);
                building->notifyChange();node->getCreator()->notifyStaticDirty(node);building->recalculateWorldAABB();
                if(!RepairVehicleGrid(building)) throw std::runtime_error("vehicle spatial-grid rollback rejected");
                for(size_t ci=0;ci<children.size();++ci)
                {
                    ChildStep& cs=children[ci];
                    cs.building->pos=Ogre::Vector3(static_cast<float>(cs.oldPos.x),static_cast<float>(cs.oldPos.y),static_cast<float>(cs.oldPos.z));
                    cs.building->rot=cs.oldRot;
                    cs.building->heightAboveGround=cs.oldHeight;
                    cs.building->positionMarker=cs.oldMarker;
                    for(size_t ui=0;ui<cs.usageCount;++ui)
                    {
                        DeckChildMotion::RestoreUsageNode(g_deckWorldUsageNodes[cs.usageStart+ui]);
                        SyncNodeVisualMarker(g_deckWorldUsageNodes[cs.usageStart+ui].node,true);
                    }
                    if(cs.hasDoorCache)
                        DeckChildMotion::RestoreDoorCache(cs.building,cs.doorCache);
                    if(cs.hasTurretAim)
                        DeckChildMotion::RestoreTurretAim(cs.building,cs.turretAim);
                    if(!deferVisualAndGrid)
                    {
                        if(cs.node)
                        {
                            if(!cs.parentNodeMoves) cs.node->setPosition(cs.oldNode);
                            if(!cs.parentNodeMoves || !cs.node->getInheritOrientation()) cs.node->setOrientation(cs.oldNodeRot);
                        }
                        cs.building->notifyChange();
                        if(cs.node && cs.node->getCreator()) cs.node->getCreator()->notifyStaticDirty(cs.node);
                        cs.building->recalculateWorldAABB();
                        RepairVehicleGrid(cs.building);
                    }
                }
                if(!deferVisualAndGrid)
                {
                    for(size_t ldi=0;ldi<g_deckWorldLights.size();++ldi)
                    {
                        const DeckWorldLightStep& ls=g_deckWorldLights[ldi];
                        if(!ls.light || !ls.node || ls.node->getCreator()!=sceneManager) continue;
                        if(!ls.parentNodeMoves) ls.node->setPosition(ls.oldPos);
                        if(!ls.parentNodeMoves || !ls.node->getInheritOrientation()) ls.node->setOrientation(ls.oldRot);
                        sceneManager->notifyStaticDirty(ls.node);
                        sceneManager->notifyStaticAabbDirty(ls.light);
                    }
                }
                MountList liveMounts;
                if(!g_deckWorldLocationNodes.empty()) liveMounts.read();
                for(size_t lni=0;lni<g_deckWorldLocationNodes.size();++lni)
                {
                    const MountStep& step=g_deckWorldLocationNodes[lni];
                    if(!step.applied) continue;
                    if(!g_cachedDeckLocationNodes[step.index].live(liveMounts,owner->api.base))
                    { g_mountDirty=true;restored=false;continue; }
                    DeckChildMotion::RestoreLocationNode(step);
                    if(!deferVisualAndGrid) SyncImmediateMount(step.node,sceneManager,sceneOrigin);
                }
                if(OwnVehicle(building)) SyncShipTownPositionFast(building);
            }
            catch(...) { restored=false; }
            if(!restored) { owner->liveShiftVerified=owner->liveRigidVerified=false;throw std::runtime_error("shared rigid platform rollback incomplete"); }
        }
    private: DeckWorldStep(const DeckWorldStep&);DeckWorldStep& operator=(const DeckWorldStep&);
    };

    unsigned __int64 g_crewFrameId=0;
#include "DeckSupportRuntime.inc"
    struct CrewVisual
    {
        unsigned __int64 frame;
        unsigned int shifts;
        enum Skip { Inactive, Changed, Basis } reason;
        AnimationClass* animation;
        Ogre::SceneNode* node;
        Ogre::Node* parent;
        Vector feet,display;
        CrewVisual():frame(0),shifts(0),animation(NULL),node(NULL),parent(NULL) {}
        static AnimationClass* active(Character* c,CharMovement* m)
        {
            AnimationClass* a=m?m->animation:NULL;
            return a && a->me==c && a->movement==m && a->isActivated && a->body && a->node &&
                !m->animationOverride && FollowEligible(c) ? a : NULL;
        }
        void capture(Character* c,CharMovement* m,unsigned int beforeShifts)
        {
            if(frame==g_crewFrameId) return;
            frame=g_crewFrameId;shifts=beforeShifts;node=NULL;reason=Inactive;
            animation=active(c,m);
            if(!animation) return;
            const Ogre::Vector3 p=animation->node->getPosition();
            feet=Vector(m->pos.x,m->pos.y,m->pos.z);
            display=Vector(p.x,p.y,p.z);
            parent=animation->node->getParent();
            node=animation->node;
        }
        bool publish(const DeckContext& member,Building* host,Ogre::SceneManager* scene,
                     const Vector& origin,const DeckRigid::Transform& delta)
        {
            if(!node || !parent || member->platform.getBuilding()!=host || member->shifts==shifts ||
                NativeDeckCharacter::registry.forCharacter(member->character)!=member) return false;
            Character* c=member->person.getCharacter();
            CharMovement* m=c?c->getMovement():NULL;
            if(!m || m->havokCharacter!=member->character || active(c,m)!=animation ||
                animation->node!=node || node->getCreator()!=scene || node->getParent()!=parent) return false;
            const Ogre::Vector3 p=node->getPosition();
            Vector wanted;
            reason=Changed;
            if(!DeckCrewFrame::project(delta,feet,display,Vector(m->pos.x,m->pos.y,m->pos.z),
                Vector(p.x,p.y,p.z),wanted)) return false;
            // Reject a moved ancestor or a non-world coordinate basis. Do not
            // add the displacement twice when the engine has published first.
            reason=Basis;
            const Ogre::Vector3 w=node->_getDerivedPositionUpdated();
            const Vector basis=Vector(w.x,w.y,w.z)+origin-display;
            if(!basis.finite() || DeckCrewFrame::squared(basis)>0.001) return false;
            const Ogre::Vector3 worldPoint(static_cast<float>(wanted.x-origin.x),static_cast<float>(wanted.y-origin.y),
                static_cast<float>(wanted.z-origin.z));
            const Ogre::Vector3 local=parent->convertWorldToLocalPosition(worldPoint);
            const Vector error=Vector(local.x,local.y,local.z)-wanted;
            if(!error.finite() || DeckCrewFrame::squared(error)>0.001) return false;
            node->setPosition(local);
            return true;
        }
    };

    struct TurnFaceQuery
    {
        NativeDeckCharacter::Context& member;
        explicit TurnFaceQuery(NativeDeckCharacter::Context& m):member(m) {}
        unsigned int closest(const Vector& p,Vector& hit,const Vector& half)
        { return member.deck.closest(p,hit,half); }
        bool primary(unsigned int key) const
        {
            return member.proxy->validateFaceKey(key) && member.shared->primaryComponent>=0 &&
                DeckCharacterPolicy::FaceKeyComponent(member.shared->faceComponents,key)==member.shared->primaryComponent;
        }
    };
    DeckCharacterPolicy::ContactRetryBudget g_contactRetry;
    struct DeckMemberStep
    {
        CrewVisual visual;
        MemberSupport floorContact;
        DeckCrewFrame::Anchor feetAnchor;
        DeckRouteFrame::Track<TargetKey> route;
        DeckCrewFrame::Feet readFeet() const
        {
            const DeckCrewFrame::Feet f={DeckLocalMotion::load(&movement->pos),DeckLocalMotion::load(&person->pos),
                DeckLocalMotion::load(&context->character->position)*10.0};
            return f;
        }
        DeckContext context;
        DeckWorldStep* world;
        Character* person; CharMovement* movement; AI* ai; AITaskSytem* tasks;
        std::vector<Tasker*> orders,locations;
        boost::shared_ptr<LiveStateSnapshot> snapshot;
        Vector oldPlatform,nextPerson;
        Ogre::Quaternion oldRotation;
        unsigned int oldShifts;
        DeckInteractionFrame::Track<TargetKey> interaction;
        bool hasInteraction,approachSeen;
        bool probeTurn,probedTurn;
        DeckCharacterPolicy::TurnContact beforeTurn;
        unsigned int turnWitness;
        TargetKey interactionSubject;
        Vector interactionTask;
        size_t actionTag,actionIndex;
        DeckApproach::Plan<TargetKey> approach;
        int validatedFloor;
        explicit DeckMemberStep(const DeckContext& member)
            : context(member),world(NULL),person(NULL),movement(NULL),ai(NULL),tasks(NULL),oldShifts(0),probeTurn(false),probedTurn(false),turnWitness(~0U) {}
        bool onSurface()
        {
            Character* c=context->person.getCharacter(); CharMovement* m=c?c->getMovement():NULL;
            if(!m || m->havokCharacter!=context->character) return false;
            ResolveDeckGround(*context,m,true);
            Building* b=context->platform.getBuilding();
            return DeckMemberSupportedOrRepaired(context,b,m,!GangwayOpen(),&probeTurn);
        }
        bool turnContact(const Vector& feet,int layer,const physHit& hit,DeckCharacterPolicy::TurnContact& out)
        {
            size_t slot=0;
            if(!hit.hit || hit._traceWasAborted || !hit.shape || !context->shared ||
                !IsDeckHostOrChild(world->building,hit.hitObject) ||
                !context->shared->shapePoses.slot(hit.shape,slot)) return false;
            return out.observe(slot,layer,feet,Vector(hit.position.x,hit.position.y,hit.position.z),hit.normal.y);
        }
        void capture(DeckWorldStep& platform)
        {
            world=&platform; person=context->person.getCharacter(); movement=person?person->getMovement():NULL;
            ai=person?person->getAI():NULL; tasks=ai?ai->getTaskSystem():NULL;
            oldPlatform=context->platformPosition;oldRotation=context->platformRotation;oldShifts=context->shifts;
            if(!movement || movement->havokCharacter!=context->character || !context->character || !DeckTranslation::Ready(*context->character))
                throw std::runtime_error("group member native cache invalid");
            DeckReadBatch::Scope taskReads(g_flightCosts.reads,g_deckChildPhysicalEpoch,g_usageNodeCacheEpoch,true);
            orders.clear(); locations.clear();
            if(!FreeFlightOrders(person,orders)) throw std::runtime_error("group member order queue exceeds 256 entries");
            const intptr_t nativeBase=world->owner?world->owner->api.base:0;
            for(size_t i=0;i<orders.size();++i) AppendRebaseableDeckTask(locations,orders[i],world->building,orders[i]->getLocation(),false,nativeBase);
            const Ogre::Vector3 goal=orders.empty()?movement->destination:orders.front()->getLocation();
            Tasker* action=(ai && ai->body)?ai->body->getCurrentActionOrMessage():NULL;
            const size_t beforeAction=locations.size();
            if(action) AppendRebaseableDeckTask(locations,action,world->building,goal,true,nativeBase);
            approach.prepared=false;approachSeen=false;
            hasInteraction=action && locations.size()>beforeAction && !action->subject.isNull();
            actionTag=hasInteraction?reinterpret_cast<size_t>(action):0;
            if(hasInteraction) interactionSubject=TargetKey(action->subject);
            if(tasks)
            {
                if(tasks->actions.list.size()>256) throw std::runtime_error("group member AI action queue exceeds 256 entries");
                for(std::deque<Tasker*>::iterator i=tasks->actions.list.begin();i!=tasks->actions.list.end();++i)
                    AppendRebaseableDeckTask(locations,*i,world->building,goal,false,nativeBase);
                if(tasks->actionsTryList.list.size()<=256)
                {
                    for(std::deque<Tasker*>::iterator i=tasks->actionsTryList.list.begin();i!=tasks->actionsTryList.list.end();++i)
                        AppendRebaseableDeckTask(locations,*i,world->building,goal,false,nativeBase);
                }
                AppendRebaseableDeckTask(locations,tasks->holdPositionOrders,world->building,goal,false,nativeBase);
                AppendTaskLektor(locations,tasks->jobs,world->building,goal,nativeBase);
                AppendTaskLektor(locations,tasks->permajobs,world->building,goal,nativeBase);
                for(int gi=0;gi<5;++gi) AppendTaskLektor(locations,tasks->goals[gi],world->building,goal,nativeBase);
            }
            DeckGroup::UniquePointers(locations);
            if(world->turning && (movement->movementMode!=MOVE_NORMAL || movement->animationOverride ||
                !movement->combatMover.combatTarget.isNull() || !movement->combatMover2.movementTarget.isNull() ||
                movement->combatMover.flockFilterX.mHistoryBufferX.size()!=movement->combatMover.flockFilterZ.mHistoryBufferX.size() ||
                movement->combatMover.flockFilterX.mHistoryBufferX.size()>256 ||
                !DeckRigid::PairedHistory(movement->positionSmoother.filters[0],movement->positionSmoother.filters[1])))
                {
                std::ostringstream detail;detail<<"yaw member mode="<<movement->movementMode<<" animationOverride="<<movement->animationOverride
                    <<" combatTarget="<<!movement->combatMover.combatTarget.isNull()<<" formationTarget="<<!movement->combatMover2.movementTarget.isNull()
                    <<" turret="<<!person->isUsingTurret.isNull()<<" repulsionHistory="<<movement->combatMover.flockFilterX.mHistoryBufferX.size()<<':'<<movement->combatMover.flockFilterZ.mHistoryBufferX.size()
                    <<" positionHistory="<<movement->positionSmoother.filters[0].mHistoryBufferX.size()<<':'<<movement->positionSmoother.filters[1].mHistoryBufferX.size()
                    <<" positionFlags="<<movement->positionSmoother.filters[0].isPositionsFilter<<':'<<movement->positionSmoother.filters[1].isPositionsFilter;
                throw std::runtime_error(detail.str());
            }
            // formation/enemyFormation are permanently allocated helper objects
            // in native create(), not proof of active formation movement.
            const size_t previousCapacity=snapshot?snapshot->capacityBytes():0;
            if(!snapshot) { snapshot.reset(new LiveStateSnapshot(movement)); ++g_deckStepPerformance.snapshotCreates; }
            snapshot->capture(person,ai,tasks,locations,world->turning,world->building,world->owner?world->owner->api.base:0);
            try { visual.capture(person,movement,oldShifts); } catch(...) { visual.node=NULL; }
            if(hasInteraction)
            {
                // Only use a validated current action, never a guessed queued job.
                const size_t at=std::lower_bound(locations.begin(),locations.end(),action,std::less<Tasker*>())-locations.begin();
                if(at>=snapshot->locations.size() || locations[at]!=action) hasInteraction=false;
                else
                {
                    const Ogre::Vector3& p=snapshot->locations[at];
                    interactionTask=Vector(p.x,p.y,p.z);
                }
            }
            g_deckStepPerformance.capacityGrowth+=snapshot->capacityBytes()-previousCapacity;
            g_deckStepPerformance.snapshotBytes+=snapshot->native.bytes();
            g_deckStepPerformance.edges+=context->character->currentPath.m_size;
            const Ogre::Vector3 p=movement->getPosition();
            const Vector feet(p.x,p.y,p.z);
            turnWitness=~0U;
            beforeTurn=DeckCharacterPolicy::TurnContact();
            probedTurn=world->turning && probeTurn && !GangwayOpen();
            if(probedTurn)
            {
                const int layer=movement->getCurrentFloor();
                physHit hit(true,true,p.y-24.0f);
                if(TraceDeckFloor(world->building,p,layer,hit,20.0f))
                    turnContact(feet,layer,hit,beforeTurn);
            }
            nextPerson=world->transform.point(feet);
            feetAnchor.prepared=false;
            if(person && movement->movementMode==MOVE_NORMAL && !movement->animationOverride &&
               feetAnchor.stage(world->localFrame,world->transform,g_interactionVoyage,oldShifts,readFeet(),feet))
                nextPerson=feetAnchor.after.movement;
            try
            {
                floorContact.prepare(*world,context,feet,oldShifts,context->character->currentFace,
                    movement->getCurrentFloor());
            }
            catch(...) { floorContact.reset(); }
            world->collision.requireLive();

        }
        void prepareApproach(const DeckWorldChildStep& child)
        {
            if(!child.localMotion || !child.usageCount || !hasInteraction || !(interactionSubject==child.usageOwner)) return;
            DeckApproach::Goals goals;
            goals.capture(interactionTask,&movement->destination,&movement->pathDestination,&context->character->goal);
            if(!approach.stage(g_localMotion.staged,world->localFrame,world->transform,interactionSubject,actionTag,
                &g_deckWorldUsageNodes[child.usageStart],child.usageCount,goals)) return;
            Tasker* action=reinterpret_cast<Tasker*>(actionTag);
            const size_t index=std::lower_bound(g_deckTaskScratch.begin(),g_deckTaskScratch.end(),action,
                std::less<Tasker*>())-g_deckTaskScratch.begin();
            if(index>=g_deckTaskScratch.size() || g_deckTaskScratch[index]!=action)
            { approach.prepared=false;return; }
            actionIndex=index;
            if(approach.writeTask && g_taskProjections.empty()) g_taskProjections.resize(g_deckTaskScratch.size());
        }
        struct BowQuery
        {
            Building* host;
            int count;
            DeckGroundCoherence::BowSample result;
            DeckFloorTrace samples;
            double feetY;
            const DeckFloorTrace* distantTrace;
            BowQuery(Building* b,double y,const DeckFloorTrace* distant):host(b),count(0),
                result(DeckGroundCoherence::BowMiss),feetY(y),distantTrace(distant) {}
            DeckGroundCoherence::BowSample sample(const Vector& top)
            {
                ++count;
                physHit probe(true,true,static_cast<float>(top.y-2));
                UtilityT::traceFloorHeight(probe,Ogre::Vector3(static_cast<float>(top.x),
                    static_cast<float>(top.y+6),static_cast<float>(top.z)),0);
                const bool valid=probe.hit && !probe._traceWasAborted;
                const bool owned=valid && probe.hitObject.isValid() &&
                    TargetKey(probe.hitObject)==TargetKey(host->getHandle());
                const DeckFloorTrace::Result row=DeckFloorTrace::classify(0,probe,owned);
                samples.rows[samples.count++]=row;
                // A ray through a mesh seam can also reach the ground. Still
                // require both lateral rays to hit the hull at deck height.
                if(distantTrace && DeckGroundCoherence::DistantCentreMiss(distantTrace->rows,
                    distantTrace->count,count,row,feetY,top.y)) return result=DeckGroundCoherence::BowMiss;
                if(row.background(feetY) && row.background(top.y))
                    return result=DeckGroundCoherence::BowMiss;
                result=DeckGroundCoherence::BowHit(probe.hit,probe._traceWasAborted,owned,
                    valid?Vector(probe.position.x,probe.position.y,probe.position.z):Vector(),
                    valid?probe.normal.y:0,top);
                return result;
            }
        };

        bool retryBowSupport(const Vector& point,int floor,unsigned int face,bool clean,const DeckFloorTrace& trace,bool recheckObject,bool& uncertain)
        {
            const DeckRigid::Transform& pose=world->localFrame.toWorld;
            Building* host=world->building;
            Vector top;
            if(floor!=0 || !DeckGroundCoherence::BowTop(point,pose.after,pose.c,pose.s,top) ||
                GangwayOpen() || TemplateID(host)!="100005-FloatingBaseMovementLab.mod" ||
                !context->shared || context->shared!=world->owner->shared ||
                !(TargetKey(context->platform)==TargetKey(host->getHandle()))) return false;

            const int primary=context->shared->primaryComponent;
            const std::vector<int>& components=context->shared->faceComponents;
            Vector nav;
            unsigned int key=~0U;
            const bool background=DeckGroundCoherence::BackgroundOnly(trace.rows,trace.count,point.y,top.y);
            const bool distant=recheckObject &&
                DeckGroundCoherence::DistantObjectOnly(trace.rows,trace.count,point.y,top.y);
            if((clean || background || distant) && !trace.seamBlocked && primary>=0 &&
               NativeDeckCharacter::HasPrimaryComponent(components,primary,face))
                key=context->deck.closest(top,nav,Vector(6,12,6));
            const bool sameDeck=key!=~0U && context->proxy->validateFaceKey(key) &&
                NativeDeckCharacter::HasPrimaryComponent(components,primary,key) &&
                DeckGroundCoherence::BowFace(top,point,nav,key==face);
            BowQuery query(host,point.y,distant?&trace:NULL);
            double offset=0;
            const bool verified=sameDeck && DeckGroundCoherence::BowSupport(query,point,
                pose.after,pose.c,pose.s,top,offset);
            if(query.result==DeckGroundCoherence::BowBlocked) uncertain=false;
            if(!verified && sameDeck && background && query.result==DeckGroundCoherence::BowMiss &&
               query.count>=2 && key==face && fabs(top.y-point.y)<=.5 &&
               fabs(top.y-pose.after.y-SkyGunDeck::BowY)<.01)
                world->bowMissFace=face;
            static DWORD lastSuccess=0;
            const DWORD now=GetTickCount();
            if(!verified || !lastSuccess || static_cast<DWORD>(now-lastSuccess)>=1000)
            {
                if(verified) lastSuccess=now;
                std::ostringstream ev;ev<<"VEHICLE_BOW_SUPPORT verified="<<verified
                    <<" character="<<context->person.index<<':'<<context->person.serial
                    <<" feetY="<<point.y<<" topY="<<top.y<<" gap="<<top.y-point.y
                    <<" face="<<face<<" navKey="<<key<<" navOK="<<sameDeck<<" clean="<<clean
                    <<" background="<<background<<" distantObject="<<distant<<" platePrepared="<<floorContact.bowReady<<" rays="<<query.count<<" result="<<static_cast<int>(query.result)
                    <<" offset="<<offset<<" navPoint=("<<nav.x<<','<<nav.y<<','<<nav.z<<')';
                trace.describe(ev);
                if(query.count) query.samples.describe(ev,true);
                Record(ev.str());
            }
            return verified;
        }

        void supportDiagnostic(const physHit& support)
        {
            try
            {
                std::ostringstream frame;frame<<"VEHICLE_MEMBER_SUPPORT_FRAME expected=("<<nextPerson.x<<','<<nextPerson.y<<','<<nextPerson.z
                    <<") nativePosition="<<movement->pos<<" nativeFloor="<<movement->getCurrentFloor()<<" rootPosition="<<world->building->pos
                    <<" rootRotation="<<world->building->rot<<" actors="<<world->collision.actors.size()<<" turning="<<world->turning;
                if(support.hit && !support._traceWasAborted) frame<<" hitPosition="<<support.position<<" hitNormal="<<support.normal<<" hitGroup="<<support.group();
                Record(frame.str());
                bool matched=false;
                if(support.hit && !support._traceWasAborted)
                {
                    const std::vector<NativeShapePose::Shape>& shapes=context->shared->shapePoses.shapes();
                    for(size_t i=0;i<shapes.size();++i) if(shapes[i].native==support.shape)
                    {
                        matched=true;world->collision.requireLive();
                        const NativeShapePose::Pose local=NativeShapePose::Local(shapes[i].native);
                        const NativeShapePose::Pose global=NativeShapePose::Global(shapes[i].native);
                        std::ostringstream detail;detail<<"VEHICLE_MEMBER_SUPPORT_SHAPE index="<<i<<" localMatchesBasis="<<local.matchesPose(shapes[i].basis)
                            <<" localPosition="<<local.position.x<<','<<local.position.y<<','<<local.position.z
                            <<" worldPosition="<<global.position.x<<','<<global.position.y<<','<<global.position.z<<" basisMatrix=";
                        for(int j=0;j<9;++j) detail<<(j?",":"")<<shapes[i].basis.rotation.value[j];
                        detail<<" localMatrix=";for(int j=0;j<9;++j) detail<<(j?",":"")<<local.rotation.value[j];
                        detail<<" worldMatrix=";for(int j=0;j<9;++j) detail<<(j?",":"")<<global.rotation.value[j];
                        Record(detail.str());break;
                    }
                }
                if(!matched) Record("VEHICLE_MEMBER_SUPPORT_SHAPE matched=0 unknownShapeNotDereferenced=1");
                if(!NativeRigidApi::ready) return;
                for(size_t i=0;i<world->collision.actors.size() && i<8;++i)
                {
                    const NativePlatformMotion::Actor& actor=world->collision.actors[i];
                    const Vector actual=NativePlatformMotion::Position(actor.native),expected=world->transform.point(actor.before);
                    const DeckRigid::Matrix rotation=NativePlatformMotion::Orientation(actor.native);
                    std::ostringstream pose;pose<<"VEHICLE_MEMBER_SUPPORT_ACTOR index="<<i<<" before=("<<actor.before.x<<','<<actor.before.y<<','<<actor.before.z
                        <<") expected=("<<expected.x<<','<<expected.y<<','<<expected.z<<") actual=("<<actual.x<<','<<actual.y<<','<<actual.z<<") matrix=";
                    for(int j=0;j<9;++j) pose<<(j?",":"")<<rotation.value[j];
                    if(world->turning) { pose<<" beforeMatrix=";for(int j=0;j<9;++j) pose<<(j?",":"")<<actor.rotation.value[j]; }
                    Record(pose.str());
                }
            }
            catch(...) { Record("VEHICLE_MEMBER_SUPPORT_DIAGNOSTIC_UNAVAILABLE originalFailureRetained=1"); }
        }
        void requestRecheck(DeckCharacterPolicy::RetryContact::Reason reason)
        {
            if(!GangwayOpen() && context->shared && context->shared==world->owner->shared &&
               g_contactRetry.available(g_interactionVoyage,world->oldShifts))
                throw DeckCharacterPolicy::RetryContact(reason);
        }
        void validate()
        {
            try
            {
            NativeDeckCharacter::Scope scope(*context);
            // onSurface() checked every member before the same rigid world
            // delta. Native shift preserves mesh shape, section and face keys.
            const Ogre::Vector3 nextOgre(static_cast<float>(nextPerson.x),static_cast<float>(nextPerson.y),static_cast<float>(nextPerson.z));
            if(!context->proxy->validateFaceKey(context->character->currentFace))
            {
                Vector repairPt; unsigned int repairKey=~0U;
                if(DeckMemberNavMeshSupported(context->deck,nextOgre,repairPt,repairKey) &&
                    context->proxy->validateFaceKey(repairKey))
                {
                    context->character->currentFace=repairKey;
                }
                else
                {
                    requestRecheck(DeckCharacterPolicy::RetryContact::LostFace);
                    throw std::runtime_error("group member shifted face key invalid");
                }
            }
            Vector navigationPoint; unsigned int rotKey=~0U;
            const int floor=movement->getCurrentFloor();
            validatedFloor=floor;
            const DeckRigid::Transform* moved=&world->localFrame.toWorld;
            physHit support(true,true,static_cast<float>(nextPerson.y-14));
            const Vector point(nextOgre.x,nextOgre.y,nextOgre.z);
            const unsigned int face=context->character->currentFace;
            const bool navOk=!world->turning || DeckMemberNavMeshSupported(context->deck,nextOgre,navigationPoint,rotKey);
            bool carried=false;
            try { carried=navOk && floorContact.confirm(*world,context,point,oldShifts,face,floor); }
            catch(...) { carried=false; }
            if(!carried)
            {
                if(floorContact.prepared) ++g_flightCosts.supportFallback;
                if(!floorContact.bowReady) floorContact.reset();
            }
            bool supportOk=false,uncertain=false;
            DeckFloorTrace trace;
            if(carried && !g_diagnostics && !floorContact.staged.due())
            {
                ++floorContact.staged.uses;
                ++g_flightCosts.supportDirect;
                supportOk=true;
            }
            else
            {
                ++g_flightCosts.supportFull;
                bool empty=false;
                supportOk=TraceDeckFloor(world->building,nextOgre,floor,support,12.0f,moved,&empty,&trace);
                const double topY=carried?world->nextPosition.y+floorContact.pending.y:point.y;
                const bool distant=DeckGroundCoherence::BackgroundOnly(trace.rows,trace.count,point.y,topY);
                uncertain=!supportOk && !support.hit && !trace.seamBlocked && (empty || distant);
                if(carried && supportOk && trace.count && trace.rows[0].status==DeckFloorTrace::Result::Ship &&
                   fabs(trace.rows[0].y-topY)<.025 && floorContact.sameObservation(*world,support))
                {
                    floorContact.staged.observe(g_crewFrameId);
                    ++g_flightCosts.supportMatched;
                }
                else if(carried && uncertain)
                {
                    // Both live shape casts, local geometry, navigation and
                    // pose agree. A missing scene result earns no audit credit.
                    supportOk=true;
                    floorContact.staged=DeckSupportLayer::Audit();
                    ++g_flightCosts.supportRecovered;
                    static DWORD last=0;
                    const DWORD now=GetTickCount();
                    if(!last || static_cast<DWORD>(now-last)>=1000)
                    {
                        last=now;
                        std::ostringstream ev;ev<<"VEHICLE_RIGID_SUPPORT character="<<context->person.index<<':'<<context->person.serial
                            <<" slot="<<floorContact.pending.id<<" floor="<<floor<<" face="<<face
                            <<" gap="<<topY-point.y<<" turning="<<world->turning<<" distant="<<distant;
                        trace.describe(ev);Record(ev.str());
                    }
                }
                else if(carried)
                {
                    ++g_flightCosts.supportConflict;
                    floorContact.reset();
                }
                if(!supportOk && navOk && uncertain && floorContact.bowReady)
                {
                    try { supportOk=floorContact.confirmBow(*world,context,point,face,floor); }
                    catch(...) { supportOk=false; }
                    static DWORD lastPlate=0;
                    const DWORD now=GetTickCount();
                    if(!supportOk || !lastPlate || DWORD(now-lastPlate)>=1000)
                    {
                        lastPlate=now;
                        std::ostringstream ev;
                        ev<<"VEHICLE_BOW_PLATE verified="<<supportOk<<" character="<<context->person.index
                          <<':'<<context->person.serial<<" slot="<<floorContact.bowSlot<<" face="<<face;
                        Record(ev.str());
                    }
                    if(supportOk) ++g_flightCosts.supportRecovered;
                }
                if(!supportOk && navOk && !support.hit)
                {
                    // A distant named body is not terrain or support. First roll
                    // back. On a repeated shift only verified hull hits can clear it.
                    const bool foreign=!trace.seamBlocked && !GangwayOpen() && floor==0 &&
                        DeckGroundCoherence::DistantObjectOnly(trace.rows,trace.count,point.y,topY);
                    if(foreign) uncertain=true;
                    const bool rechecking=foreign && g_contactRetry.voyage==g_interactionVoyage &&
                        g_contactRetry.shift==world->oldShifts && g_contactRetry.count>0;
                    if(!foreign || rechecking)
                        supportOk=retryBowSupport(point,floor,face,empty,trace,rechecking,uncertain);
                }
            }
            world->collision.requireLive();
            // Preserve the normal independent navigation fallback on straight
            // moves. A failed turning lookup must never grant support here.
            if(navOk && !supportOk && support.hit && !support._traceWasAborted && IsDeckHostOrChild(world->building,support.hitObject) &&
                support.position.y<=nextPerson.y+4.0f)
            {
                Vector navCheck; unsigned int navKey=~0U;
                supportOk=DeckMemberNavMeshSupported(context->deck,nextOgre,navCheck,navKey);
            }
            // The crew are still at the previous pose. Check a descent in
            // the proposed frame before a turn can reject the upper feet.
            if(!supportOk && floor==0 && support.hit && !support._traceWasAborted &&
               point.y-support.position.y>12 && support.normal.y>=.80f && support.normal.y<=.83f &&
               !GangwayOpen() && support.hitObject.isValid() &&
               TargetKey(support.hitObject)==TargetKey(context->platform) &&
               context->shared==world->owner->shared && floorContact.primary(context,face) &&
               TemplateID(world->building)=="100005-FloatingBaseMovementLab.mod")
            {
                const Vector physical(support.position.x,support.position.y,support.position.z);
                const Vector normal(support.normal.x,support.normal.y,support.normal.z);
                const Vector oldH=NativeDeckProbe::Value(NativeDeckProbe::At<TransientSeeds::Point4>(
                    &context->character->position,0))*10;
                const Vector h=world->transform.point(oldH);
                const DeckRigid::Transform basis=moved->inverse();
                Vector nav;
                const unsigned int key=context->deck.closest(physical,nav,Vector(2,6,2));
                const bool primary=floorContact.primary(context,key);
                const bool matched=primary && DeckGroundCoherence::BowDescent(
                    basis.point(point),basis.point(h),basis.point(physical),basis.direction(normal),
                    basis.point(nav),key==face);
                const bool retry=matched && g_contactRetry.available(g_interactionVoyage,world->oldShifts);
                std::ostringstream ev;ev<<(retry?"VEHICLE_BOW_DESCENT_RETRY":"VEHICLE_BOW_DESCENT_CHECK")
                  <<" character="<<context->person.index<<':'<<context->person.serial
                  <<" gap="<<point.y-physical.y<<" face="<<face<<" nav="<<key<<" shift="<<world->oldShifts
                  <<" turning="<<world->turning<<" matched="<<matched<<" rampGap="<<h.y-physical.y
                  <<" primary="<<primary<<" actorXZ="<<h.x-point.x<<','<<h.z-point.z;
                if(primary) ev<<" navGap="<<nav.y-physical.y;
                Record(ev.str());
                if(retry) throw DeckCharacterPolicy::RetryContact(DeckCharacterPolicy::RetryContact::Floor);
            }
            if(!supportOk)
            {
                // The colliders and private deck have shifted, the crew have
                // not. A matching child floor can only defer this failed transaction.
                if(support.hit && !support._traceWasAborted && point.y-support.position.y>12 &&
                   g_contactRetry.available(g_interactionVoyage,world->oldShifts) &&
                   floorContact.primary(context,face) && !GangwayOpen() &&
                   DeckGroundCoherence::RampLayers(trace.rows,trace.count,support.hitObject.index,
                       support.hitObject.serial,support.position.y))
                {
                    const Vector oldH=NativeDeckProbe::Value(NativeDeckProbe::At<TransientSeeds::Point4>(
                        &context->character->position,0))*10;
                    const Vector h=world->transform.point(oldH);
                    bool flat=false;
                    if(ChildFloorContact(world->building,point,h,support,flat))
                    {
                        std::ostringstream ev;ev<<(flat?"VEHICLE_CHILD_LANDING_RETRY character=":"VEHICLE_CHILD_RAMP_RETRY character=")<<context->person.index
                            <<':'<<context->person.serial<<" gap="<<point.y-support.position.y
                            <<" havokGap="<<h.y-support.position.y<<" shift="<<world->oldShifts;
                        Record(ev.str());
                        throw DeckCharacterPolicy::RetryContact(DeckCharacterPolicy::RetryContact::Floor);
                    }
                }
            }
            if(!navOk && !(supportOk && ConfirmedMainDeckFace(context,world->building,nextOgre,floor,navigationPoint,rotKey,moved,&support)))
            {
                DeckCharacterPolicy::TurnContact afterTurn;
                const bool owned=!GangwayOpen() && context->shared==world->owner->shared &&
                    turnContact(point,floor,support,afterTurn);
                if(owned && !probedTurn)
                {
                    // A before-pose ray cannot be taken after the world moved.
                    // Roll this entire step back and arm only this member.
                    probeTurn=true;
                    throw DeckCharacterPolicy::RetryContact();
                }
                if(owned && beforeTurn.matches(afterTurn))
                {
                    TurnFaceQuery query(*context);
                    turnWitness=DeckCharacterPolicy::NearbyTurnFace(query,point);
                }
                if(turnWitness==~0U)
                {
                    requestRecheck(DeckCharacterPolicy::RetryContact::TurnSurface);
                    std::ostringstream ev;ev<<"VEHICLE_TURN_CONTACT_REJECT character="<<context->person.index<<':'<<context->person.serial
                        <<" face="<<face<<" beforeValid="<<beforeTurn.valid<<" beforeGap="<<beforeTurn.gap
                        <<" afterValid="<<afterTurn.valid<<" afterGap="<<afterTurn.gap
                        <<" sameFloor="<<beforeTurn.matches(afterTurn);
                    Record(ev.str());supportDiagnostic(support);
                    throw std::runtime_error("rotated private deck does not support group member");
                }
                world->collision.requireLive();
                supportOk=true; // retain original face, feet, path and AI
            }
            if(!supportOk)
            {
                // Query uncertainty can defer a step, never commit one. The
                // retry budget is shared by all members and both failure paths.
                if(uncertain && !GangwayOpen() && floorContact.primary(context,face) &&
                   DeckMemberNavMeshSupported(context->deck,nextOgre,navigationPoint,rotKey) &&
                   floorContact.primary(context,rotKey) && fabs(navigationPoint.y-point.y)<=24.0 &&
                   g_contactRetry.available(g_interactionVoyage,world->oldShifts))
                {
                    std::ostringstream retry;retry<<"VEHICLE_SUPPORT_UNCERTAIN character="<<context->person.index<<':'<<context->person.serial
                        <<" face="<<face<<" floor="<<floor<<" shift="<<world->oldShifts;
                    trace.describe(retry);Record(retry.str());
                    throw DeckCharacterPolicy::RetryContact(DeckCharacterPolicy::RetryContact::Floor);
                }
                if(!support._traceWasAborted && !trace.seamBlocked &&
                   (!support.hit || IsDeckHostOrChild(world->building,support.hitObject)))
                    requestRecheck(DeckCharacterPolicy::RetryContact::FloorSurface);
                std::ostringstream event;event<<"VEHICLE_MEMBER_SUPPORT_REJECT character="<<context->person.index<<':'<<context->person.serial
                    <<" hit="<<support.hit<<" aborted="<<support._traceWasAborted<<" hitOwner="<<support.hitObject.index<<':'<<support.hitObject.serial
                    <<" root="<<context->platform.index<<':'<<context->platform.serial<<" expectedY="<<nextPerson.y<<" physical="<<support.position
                    <<" gap="<<support.position.y-nextPerson.y<<" privateFace="<<context->character->currentFace<<" yaw="<<world->transform.angle;
                const Vector hp=NativeDeckProbe::Value(NativeDeckProbe::At<TransientSeeds::Point4>(&context->character->position,0))*10;
                event<<" havok=("<<hp.x<<','<<hp.y<<','<<hp.z<<')';
                trace.describe(event);
                Record(event.str());supportDiagnostic(support);throw std::runtime_error("translated physical deck does not support group member");
            }
            }
            catch(const DeckCharacterPolicy::RetryContact&)
            {
                world->retryMember=context;
                throw;
            }
            catch(const std::exception& e)
            {
                std::ostringstream event; event<<"FREE_FLIGHT_MEMBER_REJECT character="<<context->person.index<<':'<<context->person.serial
                    <<" stage=validate next=("<<nextPerson.x<<','<<nextPerson.y<<','<<nextPerson.z<<") reason=\""<<e.what()<<'"'; Record(event.str()); throw;
            }
        }
        void commit()
        {
            NativeDeckCharacter::Scope scope(*context);
            if(approach.prepared)
            {
                Tasker* action=g_deckTaskScratch[actionIndex];
                const Ogre::Vector3 target=action->getLocation();
                if(!(TargetKey(action->subject)==interactionSubject) ||
                   !DeckLocalMotion::same(Vector(target.x,target.y,target.z),approach.before.task) ||
                   !approach.before.sameMovement(&movement->destination,&movement->pathDestination,
                       &context->character->goal)) approach.prepared=false;
            }
            if(feetAnchor.prepared && !feetAnchor.before.same(readFeet()))
                throw std::runtime_error("crew position changed after support validation");
            // Project endpoints only once. The validated feet and approach
            // plans below own their positions; everything else uses the route.
            route.apply(g_localMotion.staged,TargetKey(context->person),world->localFrame,world->transform,
                *context->character,world->turning,feetAnchor.prepared,approach.prepared,
                &movement->destination,&movement->pathDestination);
            // Keep the native velocity, corridor and state for every person.
            // No per-frame path reissue, halt, or locomotion protection window.
            if(!world->turning)
            {
                const Ogre::Vector3 d(static_cast<float>(world->delta.x),static_cast<float>(world->delta.y),static_cast<float>(world->delta.z));
                if(!feetAnchor.prepared) { movement->pos+=d;if(person) person->pos+=d; }
                movement->flockingTools.currentPosition+=d;
                if(ai && ai->centerOfMovementTarget.isNull()) ai->centerOfMovement+=d;if(tasks) tasks->pos+=d;
                if(ai && ai->state && ReadableSpan(ai->state,0xD4)) NativeDeckProbe::At<Ogre::Vector3>(ai->state,0xC8)+=d;
                for(int axis=0;axis<2;++axis)
                {
                    MedianFilter& filter=movement->positionSmoother.filters[axis];
                    if(filter.isPositionsFilter) for(std::deque<float>::iterator i=filter.mHistoryBufferX.begin();i!=filter.mHistoryBufferX.end();++i) *i+=axis?d.z:d.x;
                }
                TranslateDeckTracer(movement,world->building,world->delta);
            }
            else
            {
                const DeckRigid::Transform& t=world->transform;
                if(!feetAnchor.prepared) { t.raw(&movement->pos,true);if(person) t.raw(&person->pos,true); }
                t.raw(&movement->flockingTools.currentPosition,true);
                t.raw(&movement->direction,false);t.raw(&movement->currentMotion,false);t.raw(&movement->flockingVector,false);
                t.raw(&movement->desiredMotion,false);t.raw(&movement->trackingAnimRelocationVector,false);
                if(movement->combatMover.hasForcedWP) t.raw(&movement->combatMover.forcedWP,true);
                if(ai && ai->centerOfMovementTarget.isNull()) t.raw(&ai->centerOfMovement,true);if(tasks) t.raw(&tasks->pos,true);
                if(ai && ai->state && ReadableSpan(ai->state,0xD4)) t.raw(reinterpret_cast<unsigned char*>(ai->state)+0xC8,true);
                DeckRigid::History(movement->positionSmoother.filters[0],movement->positionSmoother.filters[1],t);
                std::deque<float>& x=movement->combatMover.flockFilterX.mHistoryBufferX;
                std::deque<float>& z=movement->combatMover.flockFilterZ.mHistoryBufferX;
                if(x.size()!=z.size() || x.size()>256) throw std::runtime_error("yaw repulsion histories are not paired");
                std::deque<float>::iterator a=x.begin(),b=z.begin();
                for(;a!=x.end();++a,++b) { const Vector q=t.direction(Vector(*a,0,*b));*a=static_cast<float>(q.x);*b=static_cast<float>(q.z); }
                if(movement->tracer) for(int i=0;i<2;++i)
                {
                    void* buffer=NativeDeckProbe::At<void*>(movement->tracer,8+i*8);if(!buffer) continue;
                    physHit& hit=NativeDeckProbe::At<physHit>(buffer,0);
                    if(hit.hit && TargetKey(hit.hitObject)==TargetKey(context->platform)) { t.raw(&hit.position,true);t.raw(&hit.normal,false); }
                    t.raw(static_cast<unsigned char*>(buffer)+0x60,true);
                }
            }
            if(approach.prepared)
            {
                // The original update owns the corridor and the fourth Havok float.
                DeckLocalMotion::store(&movement->destination,approach.after.destination);
                DeckLocalMotion::store(&movement->pathDestination,approach.after.path);
                DeckLocalMotion::store(&context->character->goal,approach.after.native*0.1);
                if(approach.writeTask)
                {
                    TaskProjection& task=g_taskProjections[actionIndex];
                    task.subject=interactionSubject;task.before=approach.before.task;
                    task.after=approach.after.task;task.apply=true;
                }
            }
            if(feetAnchor.prepared)
            {
                DeckLocalMotion::store(&movement->pos,feetAnchor.after.movement);
                DeckLocalMotion::store(&person->pos,feetAnchor.after.person);
                DeckLocalMotion::store(&context->character->position,feetAnchor.after.native*0.1);
            }
            movement->teleportCollisionHull(movement->pos);
            if(movement->animation) movement->animation->setPosition(movement->pos,movement->getFacingDirection());
            context->platformRotation=world->nextRotation;
            context->platformPosition=world->nextPosition; ++context->shifts;
        }
        void restore()
        {
            context->platformPosition=oldPlatform;context->platformRotation=oldRotation;context->shifts=oldShifts;
            try { snapshot->restore(); }
            catch(...) { world->owner->liveShiftVerified=false; throw; }
        }
    private: DeckMemberStep(const DeckMemberStep&); DeckMemberStep& operator=(const DeckMemberStep&);
    };

    // Main-thread scratch retains capacity between frames and releases person
    // references on each detach/save/load. No world reference survives a step.
    typedef std::map<HavokCharacter*,boost::shared_ptr<DeckMemberStep> > DeckStepCache;
    DeckStepCache g_deckStepCache;
    DeckMembers g_deckStepMembers;
    std::vector<DeckMemberStep*> g_deckSteps;
#include "DeckInteractionRuntime.inc"

    void ClearDeckStepCache(HavokCharacter* h)
    {
        if(h) g_deckStepCache.erase(h);
        else { g_deckStepCache.clear(); g_deckStepMembers.clear(); g_deckSteps.clear(); g_deckTaskScratch.clear();g_deckBedTasks.clear(); }
    }

    void ReleaseDeckMotionScratch()
    {
        g_memberRecheck.clear();
        ResetDriverInput();ResetTerrainFollowRuntime(false);g_freeFlight.stop();g_yaw.stop();g_cruiseClock.reset();g_cruiseStamp.QuadPart=0;
        ClearDeckStepCache();ClearFlightTerrain();
        g_stepChildScratch.clear();g_visualChildScratch.clear();g_flightCosts=FlightCosts();
        g_approachOwners.clear();g_localMotion.clear();g_supportWorld.clear();g_taskProjections.clear();
        g_occupiedDeckSites.clear();g_deckWorldChildren.clear();g_deckWorldUsageNodes.clear();g_deckWorldLocationNodes.clear();g_cachedDeckLocationNodes.clear();g_mountGaps.clear();
        g_deckMovedNodesIndex.clear();g_visualParentMoves.clear();g_visualParentRoot=NULL;g_visualParentScene=NULL;g_visualParentEpoch=-1;
        g_visualDetachedLights.clear();g_stepDetachedLights.clear();g_deckWorldLights.clear();
        g_validatedUsageNodes.clear();g_validatedUsageArrays.clear();
        g_validatedUsageChildEpoch=-1;g_validatedUsageNodeEpoch=-1;g_mountDirty=true;g_mountAnyMarkerObserved=false;g_mountList=MountList();
    }

#include "VehicleCollisionRuntime.inc"

    void CommitFreeFlightVisualAndGridFrame(Building* b,const Vector& frameStartPos,const Ogre::Quaternion& frameStartRot)
    {
        if(!b || !b->rootNode || !b->rootNode->getCreator()) return;
        Ogre::SceneManager* sceneManager=b->rootNode->getCreator();
        const Ogre::Vector3 origin=sceneManager->getRelativeOrigin();
        const Vector sceneOrigin(origin.x,origin.y,origin.z);
        const Ogre::Quaternion curRot=b->getOrientation();
        const Ogre::Quaternion diff=curRot*frameStartRot.Inverse();
        const Ogre::Vector3 fwd=diff*Ogre::Vector3::UNIT_Z;
        const double yaw=std::atan2(static_cast<double>(fwd.x),static_cast<double>(fwd.z));
        const DeckRigid::Transform frameTransform(frameStartPos,PositionOf(b),yaw);
        const DeckRigid::Transform rendererMotion=SceneCoordinates::RendererMotion(frameTransform,sceneOrigin);
        const Ogre::Quaternion dYawQ(Ogre::Radian(static_cast<float>(yaw)),Ogre::Vector3::UNIT_Y);
        const bool turning=std::fabs(yaw)>1e-12;

        std::vector<Building*>& childBuildings=g_visualChildScratch;
        GetCachedDeckChildBuildings(b,reinterpret_cast<intptr_t>(GetModuleHandleW(NULL)),childBuildings,false);
        const TargetKey hostVisualKey(b->getHandle());
        const LONG visualEpoch=InterlockedCompareExchange(&g_deckChildPhysicalEpoch,0,0);
        if(!(g_visualParentHost==hostVisualKey) || g_visualParentRoot!=b->rootNode ||
           g_visualParentScene!=sceneManager || g_visualParentEpoch!=visualEpoch ||
           g_visualParentMoves.size()!=childBuildings.size())
        {
            g_deckMovedNodesIndex.clear();
            g_deckMovedNodesIndex.reserve(1+childBuildings.size());
            for(size_t ci=0;ci<childBuildings.size();++ci)
            {
                Building* cb=childBuildings[ci];
                if(cb && cb->rootNode && cb->rootNode->getCreator()==sceneManager)
                    g_deckMovedNodesIndex.insert(cb->rootNode,ci+1);
            }
            g_visualParentMoves.assign(childBuildings.size(),0);
            for(size_t ci=0;ci<childBuildings.size();++ci)
            {
                Building* cb=childBuildings[ci];
                if(!cb || cb->isDestroyed() || !cb->rootNode || cb->rootNode->getCreator()!=sceneManager) continue;
                for(Ogre::SceneNode* anc=cb->rootNode->getParentSceneNode();anc!=NULL;anc=anc->getParentSceneNode())
                {
                    if(anc==b->rootNode || g_deckMovedNodesIndex.find(anc)) { g_visualParentMoves[ci]=1;break; }
                }
            }
            g_visualParentHost=hostVisualKey;
            g_visualParentRoot=b->rootNode;
            g_visualParentScene=sceneManager;
            g_visualParentEpoch=visualEpoch;
            CollectDeckLights(b,childBuildings,b->rootNode,sceneManager,g_visualDetachedLights);
        }

        const DeckLocalMotion::Frame renderFrame(frameStartPos,LocalHeading(frameStartRot),
            PositionOf(b),LocalHeading(curRot),sceneOrigin);
        const bool useLocal=g_localMotion.current(hostVisualKey);
        g_localMotion.render.begin(g_localMotion.active,renderFrame);
        if(turning) g_localMotion.visualAngles.begin(g_localMotion.active,renderFrame,yaw,childBuildings.size()+g_visualDetachedLights.size());
        size_t ownerIndex=0;
        // Pass 1: update all Ogre SceneNodes once per rendered frame.
        for(size_t ci=0;ci<childBuildings.size();++ci)
        {
            Building* cb=childBuildings[ci];
            if(!cb || cb->isDestroyed() || !cb->rootNode || cb->rootNode->getCreator()!=sceneManager) continue;
            Ogre::SceneNode* cnode=cb->rootNode;
            const bool parentNodeMoves=(ci<g_visualParentMoves.size() && g_visualParentMoves[ci]!=0);
            if(!parentNodeMoves)
            {
                const Ogre::Vector3 cWorldNode=cnode->_getDerivedPositionUpdated();
                const Vector observed(cWorldNode.x,cWorldNode.y,cWorldNode.z);
                Vector cWanted=rendererMotion.point(observed);
                while(ownerIndex<g_localMotion.owners.size() && g_localMotion.owners[ownerIndex].first<ci) ++ownerIndex;
                if(useLocal && ownerIndex<g_localMotion.owners.size() && g_localMotion.owners[ownerIndex].first==ci &&
                   g_localMotion.owners[ownerIndex].second==TargetKey(cb->getHandle()))
                {
                    cWanted=g_localMotion.render.add(renderFrame,g_localMotion.owners[ownerIndex].second,
                        reinterpret_cast<size_t>(cnode),DeckLocalMotion::RENDER,observed,cWanted);
                }
                const Ogre::Vector3 cWantedWorld(static_cast<float>(cWanted.x),static_cast<float>(cWanted.y),static_cast<float>(cWanted.z));
                Ogre::Node* cParent=cnode->getParent();
                cnode->setPosition(cParent?cParent->convertWorldToLocalPosition(cWantedWorld):cWantedWorld);
            }
            if(turning && (!parentNodeMoves || !cnode->getInheritOrientation()))
            {
                const Ogre::Quaternion cWorldOri=cnode->_getDerivedOrientationUpdated();
                Ogre::Quaternion cWantedOri=dYawQ*cWorldOri;
                if(useLocal && !parentNodeMoves && ownerIndex<g_localMotion.owners.size() &&
                    g_localMotion.owners[ownerIndex].first==ci && g_localMotion.owners[ownerIndex].second==TargetKey(cb->getHandle()))
                    LocalFacilityMotion::project(g_localMotion.visualAngles,g_localMotion.owners[ownerIndex].second,
                        reinterpret_cast<size_t>(cnode),DeckOrientation::RENDER,cWorldOri,cWantedOri);
                Ogre::Node* cParent=cnode->getParent();
                cnode->setOrientation((cParent && cnode->getInheritOrientation())?cParent->convertWorldToLocalOrientation(cWantedOri):cWantedOri);
            }
        }
        size_t lightOwnerIndex=0;
        for(size_t ldi=0;ldi<g_visualDetachedLights.size();++ldi)
        {
            const DeckDetachedLight& dl=g_visualDetachedLights[ldi];
            Building* ownerBld=(dl.childIndex<childBuildings.size())?childBuildings[dl.childIndex]:b;
            if(!ownerBld || ownerBld->isDestroyed() || !ownerBld->isPhysical()) continue;
            if(!dl.light || !dl.node || dl.node->getCreator()!=sceneManager) continue;
            if(dl.light->getParentSceneNode()!=dl.node) continue;
            while(lightOwnerIndex<g_localMotion.owners.size() && g_localMotion.owners[lightOwnerIndex].first<dl.childIndex)
                ++lightOwnerIndex;
            const bool localLightOwner=useLocal && !dl.parentNodeMoves &&
                lightOwnerIndex<g_localMotion.owners.size() &&
                g_localMotion.owners[lightOwnerIndex].first==dl.childIndex &&
                g_localMotion.owners[lightOwnerIndex].second==dl.ownerKey;
            if(!dl.parentNodeMoves)
            {
                const Ogre::Vector3 lWorldNode=dl.node->_getDerivedPositionUpdated();
                const Vector observed(lWorldNode.x,lWorldNode.y,lWorldNode.z);
                Vector lWanted=rendererMotion.point(observed);
                if(localLightOwner)
                {
                    lWanted=g_localMotion.render.add(renderFrame,dl.ownerKey,
                        reinterpret_cast<size_t>(dl.node),DeckLocalMotion::RENDER,observed,lWanted);
                }
                const Ogre::Vector3 lWantedWorld(static_cast<float>(lWanted.x),static_cast<float>(lWanted.y),static_cast<float>(lWanted.z));
                Ogre::Node* lParent=dl.node->getParent();
                dl.node->setPosition(lParent?lParent->convertWorldToLocalPosition(lWantedWorld):lWantedWorld);
            }
            if(turning && (!dl.parentNodeMoves || !dl.node->getInheritOrientation()))
            {
                const Ogre::Quaternion lWorldOri=dl.node->_getDerivedOrientationUpdated();
                Ogre::Quaternion lWantedOri=dYawQ*lWorldOri;
                if(localLightOwner)
                    LocalFacilityMotion::project(g_localMotion.visualAngles,dl.ownerKey,
                        reinterpret_cast<size_t>(dl.node),DeckOrientation::RENDER,lWorldOri,lWantedOri);
                Ogre::Node* lParent=dl.node->getParent();
                dl.node->setOrientation((lParent && dl.node->getInheritOrientation())?lParent->convertWorldToLocalOrientation(lWantedOri):lWantedOri);
            }
            sceneManager->notifyStaticDirty(dl.node);
            sceneManager->notifyStaticAabbDirty(dl.light);
        }
        // Pass 2: refresh bounds, static-dirty state, and spatial grid once per frame.
        for(size_t ci=0;ci<childBuildings.size();++ci)
        {
            Building* cb=childBuildings[ci];
            if(!cb || cb->isDestroyed()) continue;
            Ogre::SceneNode* cnode=(cb->rootNode && cb->rootNode->getCreator()==sceneManager)?cb->rootNode:NULL;
            cb->notifyChange();
            if(cnode && cnode->getCreator()) cnode->getCreator()->notifyStaticDirty(cnode);
            cb->recalculateWorldAABB();
            RepairVehicleGrid(cb);
        }
        for(DeckStepCache::iterator it=g_deckStepCache.begin();it!=g_deckStepCache.end();++it)
        {
            DeckMemberStep* step=it->second.get();
            if(!step || step->visual.frame!=g_crewFrameId) continue;
            bool moved=false;
            try { moved=step->visual.publish(step->context,b,sceneManager,sceneOrigin,frameTransform); }
            catch(...) { /* Retain native animation when a scene node is unavailable. */ }
            if(moved) ++g_flightCosts.crewPublished;
            else
            {
                ++g_flightCosts.crewSkipped;
                if(step->visual.reason==CrewVisual::Changed) ++g_flightCosts.crewChanged;
                if(step->visual.reason==CrewVisual::Basis) ++g_flightCosts.crewBasis;
            }
        }
        g_localMotion.render.publish(renderFrame);
        if(turning) g_localMotion.visualAngles.publish();
        FlightTimer mountTimer(g_flightCosts.mountVisual);
        DeckReadBatch::Scope reads(g_flightCosts.reads,g_deckChildPhysicalEpoch,g_usageNodeCacheEpoch);
        SyncDeckMountVisuals(b,childBuildings,false);
    }

#include "DeckMemberRecoveryRuntime.inc"

    bool UpdateFreeFlightSubstep(float elapsed,bool deferVisualAndGrid)
    {
        if((StationLocked() && !(g_altMooredAdjust && g_altPhase!=ALT_IDLE)) || (GroundLocked() && g_altPhase==ALT_IDLE))
        { FinishFreeFlight("station or mooring locked");return false; }
        if(!FlightMotionActive()) return false;
        DeckContext owner=NativeDeckCharacter::registry.get();
        if(!owner || !Ready()) { g_drivePointInput.block();FinishFreeFlight("private deck or game mode unavailable"); FreeFlightNotice(L"航行停止：甲板接入或游戏模式已变化。"); return false; }
        NativeDeckCharacter::Guard guard(owner->mutex);
        Building* b=owner->platform.getBuilding(); const char* stop=NULL;
        if(!b || !b->isPhysical()) stop="platform_unavailable";
        else if(!owner->sameRotation(b->getOrientation()) || !DeckCharacterPolicy::SamePlatformPose(owner->platformPosition,PositionOf(b))) stop="external_platform_pose_change";
        else if(b->myInterior!=owner->interiorIdentity || (b->myInterior && !owner->interiorEvidence.empty()) ||
            b->getNumInternalBuildings()!=0 || b->isDoor() || b->getDoor()) stop="platform_contents_changed";
        if(stop)
        { Record(std::string("FREE_FLIGHT_STOP_STATE reason=")+stop); g_drivePointInput.block();FinishFreeFlight(stop); FreeFlightNotice(L"航行停止：平台状态或内容变化，请反馈日志。"); return false; }
        if(!ou->physics || !ou->physics->queuesAreClearMT())
        {
            g_freeStepQueueBusy=true;
            const bool hadWaitLog=(g_freeWait>=0.25f);
            if(!ou->isPaused() && elapsed>0) g_freeWait+=elapsed>0.1f?0.1f:elapsed;
            if(g_diagnostics && !hadWaitLog && g_freeWait>0) Record("FREE_FLIGHT_WAIT: global physics queue busy; route time not advanced");
            else if(!hadWaitLog && g_freeWait>=0.25f) Record("FREE_FLIGHT_WAIT: global physics queue busy (>=0.25s); route time not advanced");
            if(g_freeWait>10) { g_drivePointInput.block();FinishFreeFlight("global_queues_busy_for_10_seconds"); FreeFlightNotice(L"航行停止：普通物理或导航持续忙碌，请反馈日志。"); }
            return false;
        }
        if(g_freeWait>0) { if(g_diagnostics || g_freeWait>=0.25f) Record("FREE_FLIGHT_WAIT_END: global queues ready; continuing same route"); g_freeWait=0; }
        if(!ou->isPaused() && elapsed>0) g_freeReport+=elapsed;
        if(g_avoidanceClimb && !g_freeFlight.altitudeActive())
        { g_avoidanceClimb=false;g_collisionNotice.clear();Record("VEHICLE_CLIMB_COMPLETE maintainWorldHeight=1 automaticDescent=0"); }
        if(g_freeFlight.waitingForRegion())
        {
            const Vector& v=g_freeFlight.corridor();
            const Ogre::Vector3 check(static_cast<float>(v.x),static_cast<float>(v.y),static_cast<float>(v.z));
            const DeckCruise::RegionState state=DeckRegionState(b,check,g_freeFlight.corridorRadius());
            if(DeckCruise::CanWait(state)) return false;
            if(!g_freeFlight.releaseRegion(state))
            {
                g_drivePointInput.block();FinishFreeFlight("braking corridor unavailable");
                FreeFlightNotice(L"前方区域不可用，已停航。请更改航线。");
                return false;
            }
            g_collisionForecastStamp=0;g_collisionForecastFrame=0;
            Record("VEHICLE_CORRIDOR_READY: original footprint loaded; rechecking route from rest");
        }
        const DeckCruise::Controller previousCruise=g_freeFlight;
        const DeckYaw::Controller previousYaw=g_yaw;
        const DeckDrive::Mode movingMode=g_freeFlight.mode();
        if(g_manualHelmGear!=0 && g_freeFlight.continuous())
        {
            Vector liveBow;
            if(LiveShipBow(b,liveBow))
                g_freeFlight.manualVelocity(PositionOf(b),liveBow*((g_manualHelmGear<0?-1.0:1.0)*ManualHelmSpeed(g_manualHelmGear)));
        }
        else if(g_driveAxes.dot(g_driveAxes)>0 && g_freeFlight.continuous())
            g_freeFlight.retargetDirection(g_session.right()*g_driveAxes.x+Vector(0,g_driveAxes.y,0)+g_session.forward()*g_driveAxes.z);
        const Vector current=PositionOf(b);Vector requested=current;
        const Ogre::Aabb bounds=b->getAABB();
        double radius=std::sqrt((bounds.mHalfSize.x+fabs(bounds.mCenter.x-b->pos.x))*(bounds.mHalfSize.x+fabs(bounds.mCenter.x-b->pos.x))+
            (bounds.mHalfSize.z+fabs(bounds.mCenter.z-b->pos.z))*(bounds.mHalfSize.z+fabs(bounds.mCenter.z-b->pos.z)));
        if(TemplateID(b)=="100005-FloatingBaseMovementLab.mod" && radius<920.0) radius=920.0;
        const bool waypointTurn=(g_freeFlight.mode()==DeckDrive::DESTINATION && !g_freeFlight.braking() &&
            owner->liveRigidVerified && owner->actorPoseVerified && NativeRigidApi::ready &&
            (b->getOrientation()*Ogre::Vector3::UNIT_Y).dotProduct(Ogre::Vector3::UNIT_Y)>=0.99999f);
        const Ogre::Vector3 f=b->getOrientation()*Ogre::Vector3::UNIT_Z;
        double yaw=0;unsigned int slices=0;
        if(!DeckCruise::Integrate(g_freeFlight,g_yaw,elapsed,current,Vector(f.x,0,f.z),waypointTurn,radius,requested,yaw,slices))
        {
            g_freeFlight=previousCruise;g_yaw=previousYaw;
            std::ostringstream ev;ev<<"VEHICLE_INTERVAL_REJECT dt="<<elapsed<<" slices="<<slices
                <<" radius="<<radius<<" vertical="<<previousCruise.verticalSpeed()
                <<" speed="<<previousCruise.horizontalSpeed()<<" yaw="<<yaw;
            Record(ev.str());
            FinishFreeFlight("invalid swept integration interval");return false;
        }
        const Ogre::Vector3 destination(static_cast<float>(requested.x),static_cast<float>(requested.y),static_cast<float>(requested.z));
        DeckPerformanceScope measuredStep(g_deckStepPerformance);
        // Cheap lifecycle checks per step; complete surface/membership scan4Hz.
        // Shifted native faces and physical support checked on every safe step.
        RefreshDeckMembers(owner,false);
        const Vector next(destination.x,destination.y,destination.z),before=PositionOf(b);
        bool committed=false;
        try
        {
            float offset=0,ground=0;
            if(!b->rootNode || !b->rootNode->getCreator()) throw std::runtime_error("group scene manager unavailable");
            if(!DeckDestinationLoaded(b,destination,fabs(yaw)>1e-12?radius:0) || !PlacementOffset(destination,offset,ground))
            {
                g_freeFlight=previousCruise;g_yaw=previousYaw;
                if(!g_streamWaiting) Record("VEHICLE_STREAM_WAIT: next local footprint unavailable; intent and deck retained; no transaction committed");
                g_streamWaiting=true;return false;
            }
            if(g_streamWaiting) { g_streamWaiting=false;Record("VEHICLE_STREAM_RESUME: local footprint loaded; same voyage continues"); }

            if(g_spatial.find(TargetKey(owner->platform))==g_spatial.end()) throw std::runtime_error("group spatial record missing");
            NativePlatformMotion::TryLock physicsLock;
            if(!physicsLock.locked() || !g_deferredFlight.current(b)) { g_freeStepQueueBusy=true;g_freeFlight=previousCruise;g_yaw=previousYaw;return false; }
            DeckReadBatch::Scope stepReads(g_flightCosts.reads,g_deckChildPhysicalEpoch,g_usageNodeCacheEpoch);
            DeckWorldStep world(owner,b,next,offset,yaw,deferVisualAndGrid);
            // No world, actor or person mutation has happened at this boundary.
            {
                FlightTimer queryTimer(g_flightCosts.collision);
                if(!CheckVehicleCollision(b,world.collision,next-current,radius,world.transform.angle,previousCruise))
                {
                    if(g_freeStepQueueBusy) { g_freeFlight=previousCruise;g_yaw=previousYaw; }
                    return false;
                }
            }
            LARGE_INTEGER crewStart;QueryPerformanceCounter(&crewStart);
            world.swept=true;
            NativeDeckCharacter::registry.snapshot(g_deckStepMembers);
            const DeckMembers& members=g_deckStepMembers;
            // The checked passenger must participate in the retried transaction,
            // even if the clock had no substep available on the recheck frame.
            const DeckContext required=g_memberRecheck.pending?g_memberRecheck.member.lock():DeckContext();
            if(g_memberRecheck.pending && (!g_memberRecheck.checked || !required || !owner->shared ||
               g_memberRecheck.owner.lock()!=owner || required->shared!=owner->shared || GangwayOpen() ||
               !g_memberRecheck.window.current(g_interactionVoyage,owner->shifts,required->shifts,
                   DeckChildGeneration(),owner->shared->navChildFingerprint,GetTickCount()) ||
               std::find(members.begin(),members.end(),required)==members.end()))
                throw std::runtime_error("passenger changed after rollback");
            g_deckSteps.clear(); g_deckSteps.reserve(members.size()); g_deckTaskScratch.clear();g_deckBedTasks.clear();
            g_deckStepPerformance.people=members.size(); g_deckStepPerformance.edges=g_deckStepPerformance.snapshotBytes=0;
            for(size_t i=0;i<members.size();++i)
            {
                try
                {
                    boost::shared_ptr<DeckMemberStep>& cached=g_deckStepCache[members[i]->character];
                    if(!cached || cached->context!=members[i]) cached.reset(new DeckMemberStep(members[i]));
                    if(!cached->onSurface())
                    {
                        Character* c=members[i]->person.getCharacter();
                        if(FollowEligible(c) && PendingDeckSeparation(members[i],b,c->getMovement()))
                        {
                            const bool retry=g_contactRetry.take(g_interactionVoyage,owner->shifts);
                            std::ostringstream ev;ev<<"DECK_SPLIT_HOLD character="<<members[i]->person.index<<':'
                                <<members[i]->person.serial<<" shift="<<owner->shifts<<" retry="<<retry
                                <<" afterRollback="<<members[i]->flightFooting.retry<<" retained="<<members.size()
                                <<" movement="<<c->getMovement()->pos;
                            Record(ev.str());
                            if(!retry) throw std::runtime_error("unresolved deck height separation");
                            g_freeFlight=previousCruise;g_yaw=previousYaw;
                            return false;
                        }
                        if(required==members[i]) throw std::runtime_error("passenger lost after rollback");
                        DetachDeckPassenger(members[i],"left independent surface before live step"); continue;
                    }
                    cached->capture(world); g_deckSteps.push_back(cached.get());
                    g_deckTaskScratch.insert(g_deckTaskScratch.end(),cached->locations.begin(),cached->locations.end());
                    std::vector<CrewBedPose>& poses=cached->snapshot->bedTaskPoses;
                    for(size_t j=0;j<poses.size();++j)
                        g_deckBedTasks.push_back(&poses[j]);
                }
                catch(const std::exception& e)
                {
                    std::ostringstream event; event<<"FREE_FLIGHT_MEMBER_REJECT character="<<members[i]->person.index<<':'<<members[i]->person.serial
                        <<" stage=snapshot reason=\""<<e.what()<<'"'; Record(event.str()); throw;
                }
            }
            g_deckStepPerformance.people=g_deckSteps.size();
            DeckGroup::UniquePointers(g_deckTaskScratch);
            std::sort(g_deckBedTasks.begin(),g_deckBedTasks.end(),CrewBedOrder());
            LARGE_INTEGER crewEnd;QueryPerformanceCounter(&crewEnd);
            g_flightCosts.crewCapture.add(crewEnd.QuadPart-crewStart.QuadPart);
            g_taskProjections.clear();
            if(deferVisualAndGrid)
            {
                FlightTimer localTimer(g_flightCosts.localMotion);
                g_localMotion.stage(world.localFrame,world.transform,TargetKey(owner->platform),world.interactionChildEpoch,
                    world.interactionNodeEpoch,world.collision,world.children,g_stepChildScratch,world.swept);
                PrepareDeckApproaches(world);
            }
            // If streaming replaced an attachment during preparation, retry
            // from the next frame's rebuilt index without publishing any pose.
            if(!g_deferredFlight.current(b))
            { g_freeStepQueueBusy=true;g_freeFlight=previousCruise;g_yaw=previousYaw;return false; }
            try { DeckGroup::Apply(world,g_deckSteps); }
            catch(const DeckCharacterPolicy::RetryContact& retry)
            {
                // Apply rethrows the original signal only after a complete
                // rollback. A rollback error follows the normal stop path.
                if(!owner->liveShiftVerified || !owner->liveRigidVerified || owner->shifts!=world.oldShifts ||
                    !owner->sameRotation(b->getOrientation()) ||
                    !DeckCharacterPolicy::SamePlatformPose(before,PositionOf(b)))
                    throw std::runtime_error("contact retry pose mismatch");
                if(world.retryMember) world.retryMember->flightFooting.retry=true;
                if(!g_contactRetry.take(g_interactionVoyage,owner->shifts))
                    throw std::runtime_error("turn contact retry limit");
                g_freeFlight=previousCruise;g_yaw=previousYaw;
                g_collisionForecastStamp=0;g_collisionForecastFrame=0;
                if(retry.reason==DeckCharacterPolicy::RetryContact::Floor)
                {
                    if(world.bowMissFace!=~0U && world.retryMember)
                    {
                        const hand& who=world.retryMember->person;
                        const double oldSpan=g_cruiseClock.bow.span(g_interactionVoyage);
                        g_cruiseClock.bow.rolledBack(g_interactionVoyage,owner->shifts,who.index,who.serial,world.bowMissFace);
                        const double span=g_cruiseClock.bow.span(g_interactionVoyage);
                        if(span!=oldSpan)
                        {
                            std::ostringstream ev;ev<<"VEHICLE_BOW_SWEEP character="<<who.index<<':'<<who.serial
                                <<" face="<<world.bowMissFace<<" shift="<<owner->shifts
                                <<" previous="<<oldSpan<<" span="<<span;
                            Record(ev.str());
                        }
                    }
                    std::ostringstream ev;ev<<"VEHICLE_SUPPORT_RETRY committed=0 previousPoseRestored=1 attempt="
                        <<g_contactRetry.count<<" shift="<<owner->shifts<<" failedDt="<<elapsed
                        <<" nextSpan="<<(std::min)(g_cruiseClock.bow.span(g_interactionVoyage),g_contactRetry.count==1?2.0:.5);
                    Record(ev.str());
                }
                else if(retry.reason==DeckCharacterPolicy::RetryContact::Turn)
                    Record("VEHICLE_TURN_CONTACT_RETRY committed=0 previousPoseRestored=1");
                else
                {
                    if(!world.retryMember || !owner->shared || world.retryMember->shared!=owner->shared)
                        throw std::runtime_error("recheck passenger unavailable");
                    g_memberRecheck.arm(owner,world.retryMember,DeckChildGeneration());
                    std::ostringstream ev;ev<<"DECK_MEMBER_RETRY character="<<world.retryMember->person.index<<':'
                       <<world.retryMember->person.serial<<" shift="<<owner->shifts<<" committed=0 restored=1 attempt="
                       <<g_contactRetry.count<<" reason="<<(retry.reason==DeckCharacterPolicy::RetryContact::LostFace?
                       "face":retry.reason==DeckCharacterPolicy::RetryContact::TurnSurface?"turn":"support");
                    Record(ev.str());
                }
                return false;
            }
            committed=true;
            if(g_memberRecheck.pending) g_memberRecheck.clear();
            g_cruiseClock.bow.committed(g_interactionVoyage,world.oldShifts);
            g_localMotion.heading.publish();
            g_localMotion.bodyPoints.publish(world.bodyRenderFrame);
            if(!g_occupiedDeckSites.empty())
            {
                static unsigned int samples[3]={0,0,0};
                for(size_t k=0;k<g_occupiedDeckSites.size();++k)
                {
                    const OccupiedDeckSite& site=g_occupiedDeckSites[k];
                    if(!site.written) continue;
                    const int kind=site.kind==BF_CAGE?2:(site.kind==BF_SKELETON_BED?1:0);
                    const unsigned int n=++samples[kind];
                    if(n<=4 || !(n&(n-1)))
                    {
                        std::ostringstream ev;ev<<"DECK_OCCUPANT_SHIFTED kind="<<(kind==2?"cage":kind?"repair":"bed")
                            <<" count="<<n<<" site="<<site.siteHandle.index<<" turning="<<world.turning;
                        Record(ev.str());
                    }
                }
            }
            if(world.turning) g_localMotion.bodyAngles.publish();
            PublishDeckMounts();
            // The substep still owns the native physics gate. Avoid a separate
            // frame-boundary race with simulation, saving and final braking.
            PublishDeckCargo(b);
            size_t localApproaches=0;
            const bool sealed=!GangwayOpen();
            const DWORD stamp=GetTickCount();
            const unsigned int generation=DeckChildGeneration();
            for(size_t i=0;i<g_deckSteps.size();++i)
            {
                DeckApproach::Plan<TargetKey>& plan=g_deckSteps[i]->approach;
                if(plan.prepared) ++localApproaches;
                plan.publish(world.localFrame);
                DeckMemberStep& m=*g_deckSteps[i];
                if(sealed && m.context->shared)
                    m.context->flightFooting.publish(m.nextPerson,m.validatedFloor,m.context->shifts,stamp,
                        generation,m.context->shared->navChildFingerprint);
                else m.context->flightFooting.clear();
                if(m.feetAnchor.prepared && m.feetAnchor.reused) ++g_flightCosts.anchoredFeet;
                m.feetAnchor.publish(g_interactionVoyage,m.context->shifts);
                m.floorContact.publish(m.context->shifts);
                if(world.turning) m.probeTurn=m.turnWitness!=~0U;
                if(m.turnWitness!=~0U)
                {
                    static DWORD lastReport=0;
                    const DWORD tick=GetTickCount();
                    if(!lastReport || static_cast<DWORD>(tick-lastReport)>=1000)
                    {
                        lastReport=tick;
                        std::ostringstream ev;ev<<"VEHICLE_TURN_CONTACT_VERIFIED character="<<m.context->person.index<<':'<<m.context->person.serial
                            <<" face="<<m.context->character->currentFace<<" nearbyPrimary="<<m.turnWitness
                            <<" floorSlot="<<m.beforeTurn.slot<<" gap="<<m.beforeTurn.gap<<" committed=1";
                        Record(ev.str());
                    }
                }
                m.route.points.publish(world.localFrame);
                g_flightCosts.routeReused+=m.route.points.reused;
                g_flightCosts.routeWrites+=m.route.writes;
                g_flightCosts.routeUnchanged+=m.route.unchanged;
            }
            if(g_contactRetry.voyage==g_interactionVoyage && g_contactRetry.count &&
               g_contactRetry.shift==world.oldShifts)
            {
                std::ostringstream ev;ev<<"VEHICLE_SUPPORT_RESUME committed=1 shift="<<world.oldShifts
                    <<" retries="<<g_contactRetry.count<<" dt="<<elapsed
                    <<" distance="<<DeckCruise::Length(next-before)<<" passengers="<<g_deckSteps.size();
                Record(ev.str());
            }
            ++g_flightCosts.movedSteps;
            if(localApproaches) ++g_flightCosts.approachSteps;
            g_flightCosts.approachMembers+=static_cast<unsigned int>(localApproaches);
            g_flightCosts.taskReused+=g_localMotion.tasks.reused;
            if(deferVisualAndGrid && world.turning)
            {
                g_flightCosts.angleReused+=g_localMotion.angles.reused;
                g_flightCosts.angleRebased+=g_localMotion.angles.rebased;
                g_flightCosts.angleSkipped+=g_localMotion.angles.bypassed;
                g_flightCosts.rigidReused+=g_localMotion.rigid.reused;
                g_flightCosts.rigidRebased+=g_localMotion.rigid.rebased;
                g_flightCosts.rigidSkipped+=g_localMotion.rigid.rejected;
                g_localMotion.angles.publish();
                g_localMotion.rigid.publish();
                g_localMotion.turnSource=world.collision.lifetime;
            }
            if(deferVisualAndGrid) g_localMotion.publish(world.localFrame,world.collision);
            else g_localMotion.clear();
            g_freeFlight.reconcile(PositionOf(b));
            if(world.sampleInteraction)
            {
                g_firstInteractionSample=false;
                ObserveDeckInteractions(world);
            }
            if(g_freeReport>=(g_diagnostics?0.5f:2.0f) || !FlightMotionActive())
            {
                g_freeReport=0;
                std::ostringstream event; event<<"FREE_FLIGHT_TICK travelled="<<g_freeFlight.travelled()<<" shifts="<<owner->shifts
                    <<" platform="<<b->pos<<" passengers="<<g_deckSteps.size()<<" actors="<<world.collision.actors.size()
                    <<" reverse="<<g_freeFlight.reversing()<<" yawRadians="<<yaw<<" yawRate="<<g_yaw.rate()<<" simMultiplier="<<g_gameMultiplier<<" dt="<<elapsed
                    <<" slices="<<slices<<" speed="<<g_freeFlight.horizontalSpeed()<<" setSpeed="<<g_driveSpeed<<" selectedGameSpeed="<<(g_selectedGameSpeed?*g_selectedGameSpeed:-1)<<" frameMultiplier="<<ou->getFrameSpeedMultiplier()
                    <<" collisionHardQueries="<<g_collisionHardQueries<<" collisionSweeps="<<g_collisionSweeps<<" collisionNarrowTests="<<g_collisionNarrowTests<<" collisionShapes="<<g_collisionShapes<<" collisionMaxMs="<<g_collisionMaxSeconds*1000
                    <<" bowSpan="<<g_cruiseClock.bow.span(g_interactionVoyage)<<" droppedSimSeconds="<<g_cruiseClock.dropped()<<" maxSubsteps="<<DeckCruise::MAX_SUBSTEPS
                    <<" localApproaches="<<localApproaches<<" localFacilities="<<g_localMotion.owners.size()<<" localActors="<<g_localMotion.actorCount
                    <<" localReused="<<g_localMotion.simulation.reused<<" localRebased="<<g_localMotion.simulation.rebased
                    <<" localBypassed="<<g_localMotion.simulation.bypassed
                    <<" worldShifts=1 rebasedTaskCopies="<<g_deckTaskScratch.size()<<" realSupport=1 privateSurface=1 locomotionDeferred=0"; Record(event.str());
            }
            if(!FlightMotionActive())
            {
                std::ostringstream event; event<<"FREE_FLIGHT_END reason="<<(movingMode==DeckDrive::DESTINATION?"destination reached":"brake or distance completed")<<" travelled="<<g_freeFlight.travelled()
                    <<" passengers="<<g_deckSteps.size()<<" originalLocomotionRetained=1 privateRoutingRetained=1"; Record(event.str());
                FreeFlightNotice(L"航段已完成，所有乘员的甲板导航继续保持。可继续跑动或发出新的航行指令。");
            }
        }
        catch(const std::exception& error)
        {
            FinishFreeFlight("group safety or native query exception");g_drivePointInput.block();
            std::ostringstream event; event<<"FREE_FLIGHT_STEP_FAILED committed="<<committed<<" passengers="<<NativeDeckCharacter::registry.count()
                <<" reason=\""<<error.what()<<'"'; Record(event.str());
            if(!owner->liveShiftVerified || (!committed && !DeckCharacterPolicy::SamePlatformPose(before,PositionOf(b))))
                StopDeckCharacter("partial group live step failed");
            const std::string failure(error.what());
            if(failure.find("shape")!=std::string::npos)
                FreeFlightNotice(L"航行停止：碰撞姿态同步异常，已尝试回滚。请反馈日志。");
            else if(failure=="unresolved deck height separation")
                FreeFlightNotice(L"已暂停航行，乘员高度异常，暂时无法确认安全落脚点。请检查楼梯和楼层。");
            else if(failure=="translated physical deck does not support group member")
                FreeFlightNotice(L"已停航，未能确认乘员脚下的甲板支撑。请检查乘员位置并反馈日志。");
            else if(failure=="rotated private deck does not support group member")
                FreeFlightNotice(L"已停航，转向时未找到乘员所在的甲板导航面。请检查乘员位置并反馈日志。");
            else FreeFlightNotice(L"航行停止：整组移动校验未通过，已尝试回滚。请反馈日志。");
        }
        return committed;
    }

    void UpdateFreeFlight(float elapsed)
    {
        LARGE_INTEGER now,frequency;
        if(!QueryPerformanceCounter(&now) || !QueryPerformanceFrequency(&frequency) || frequency.QuadPart<=0)
        { if(FlightMotionActive()) FinishFreeFlight("steady flight clock unavailable");return; }
        const double realElapsed=g_cruiseStamp.QuadPart?static_cast<double>(now.QuadPart-g_cruiseStamp.QuadPart)/frequency.QuadPart:0;
        g_cruiseStamp=now;
        if(!FlightMotionActive()) { g_memberRecheck.clear();g_cruiseClock.reset();g_cruiseLimited=false;FlushDeferredFlightPhysics(g_target.getBuilding(),"flight_inactive");return; }
        if(!g_timeReady) { FinishFreeFlight("simulation multiplier not verified");return; }
        if(ou->isPaused())
        {
            FlushDeferredFlightPhysics(g_target.getBuilding(),"game_paused");
            g_cruiseClock.begin(realElapsed,0,true);
            g_cruiseLimited=false;
            return;
        }
        // QPC is unscaled wall time. The effective native simulation multiplier
        // is applied once; the selected-speed alias is diagnostics only.
        // Native pause discards all fractional time debt.
        g_gameMultiplier=VehicleSimulationMultiplier();
        if(!_finite(g_gameMultiplier) || g_gameMultiplier<0 || g_gameMultiplier>100)
        { FinishFreeFlight("invalid native simulation multiplier");return; }
        g_cruiseClock.begin(realElapsed,g_gameMultiplier,ou->isPaused());
        Building* frameShip=g_target.getBuilding();
        if(g_memberRecheck.pending && g_memberRecheck.window.voyage!=g_interactionVoyage)
            g_memberRecheck.clear();
        if(g_memberRecheck.pending && !g_memberRecheck.checked)
        {
            // Never resurrect a stopped or replaced command. The clock loses
            // any waiting time, and the next step repeats all collision tests.
            const RecheckResult result=RecheckDeckMember(frameShip,g_memberRecheck,false);
            if(result==RecheckWait) { g_cruiseClock.discard();return; }
            std::ostringstream ev;ev<<"DECK_MEMBER_RECHECK shift="<<g_memberRecheck.window.step
                <<" proceed="<<(result==RecheckReady)<<" checks="<<g_memberRecheck.misses;
            Record(ev.str());
            g_memberRecheck.checked=result==RecheckReady;
            if(result==RecheckStop)
            {
                g_drivePointInput.block();FinishFreeFlight("unverified passenger after rollback");
                FreeFlightNotice(L"航行已停止，无法确认乘员的安全落脚点，请检查甲板和楼层。");
                return;
            }
        }
        if(frameShip && (g_deferredFlight.active || g_deferredFlight.nativeOnly)) PublishFlightCenter(frameShip);
        const LONG curChildEpoch=InterlockedCompareExchange(&g_deckFlightChildEpoch,0,0);
        if(g_deferredFlight.active && (g_deferredFlight.childEpoch!=curChildEpoch || !g_deferredFlight.lifetime || !g_deferredFlight.lifetime->clean() || !frameShip || !(TargetKey(g_deferredFlight.host)==TargetKey(frameShip->getHandle()))))
            FlushDeferredFlightPhysics(frameShip,"child_epoch_or_host_changed");
        if(!g_deferredFlight.active && frameShip && frameShip->isPhysical() && ou->physics && ou->physics->queuesAreClearMT())
        {
            if(DeckContext activeOwner=NativeDeckCharacter::registry.get())
                BeginDeferredFlightPhysics(activeOwner,frameShip);
        }
        ++g_crewFrameId;
        const DeckContext frameOwner=NativeDeckCharacter::registry.get();
        bool frameDirty=false;
        Vector frameStartPos;
        Ogre::Quaternion frameStartRot(Ogre::Quaternion::IDENTITY);
        while(FlightMotionActive())
        {
            Building* b=g_target.getBuilding();if(!b) { FinishFreeFlight("flight target unavailable");break; }
            const Ogre::Aabb box=b->getAABB();
            if(!ValidBounds(box)) { FinishFreeFlight("flight bounds unavailable");break; }
            const double x=box.mHalfSize.x+fabs(box.mCenter.x-b->pos.x),z=box.mHalfSize.z+fabs(box.mCenter.z-b->pos.z);
            const bool mayYaw=g_yaw.active() || (g_freeFlight.mode()==DeckDrive::DESTINATION && !g_freeFlight.braking());
            double yawRadius=std::sqrt(x*x+z*z);
            if(TemplateID(b)=="100005-FloatingBaseMovementLab.mod" && yawRadius<920.0) yawRadius=920.0;
            const double vRate=g_freeFlight.altitudeActive()?(std::max)(fabs(g_freeFlight.verticalSpeed()),DeckCruise::LIFT_SPEED):fabs(g_freeFlight.verticalSpeed());
            const unsigned int retries=frameOwner && g_contactRetry.voyage==g_interactionVoyage &&
                g_contactRetry.shift==frameOwner->shifts?g_contactRetry.count:0;
            const double dt=g_cruiseClock.takeFlight(g_freeFlight.horizontalSpeed(),g_yaw.rate(),yawRadius,mayYaw,vRate,retries,g_interactionVoyage);
            if(dt<=0) break;
            if(!frameDirty) { frameShip=b;frameStartPos=PositionOf(b);frameStartRot=b->getOrientation(); }
            g_freeStepQueueBusy=false;
            if(!UpdateFreeFlightSubstep(static_cast<float>(dt),true)) { if(g_freeStepQueueBusy) { ++g_flightCosts.busyFrames;g_cruiseClock.clampRemainder(0.05); } else g_cruiseClock.discard(); break; }
            frameDirty=true;
            LARGE_INTEGER end;QueryPerformanceCounter(&end);
            if(static_cast<double>(end.QuadPart-now.QuadPart)/frequency.QuadPart>=DeckCruise::FRAME_CPU_SECONDS)
            { g_cruiseClock.clampRemainder(0.08);break; }
        }
        if(frameDirty)
        {
            Building* commitShip=g_target.getBuilding();
            if(commitShip && commitShip==frameShip)
            {
                FlightTimer visualTimer(g_flightCosts.visual);
                CommitFreeFlightVisualAndGridFrame(commitShip,frameStartPos,frameStartRot);
            }
        }
        g_cruiseLimited=g_cruiseClock.limited();
        if(g_cruiseLimited) ++g_flightCosts.limitedFrames;
        // Active, unpaused UpdateFreeFlight wall time including queue-only
        // frames. This includes the above substeps, not rendering or game AI.
        LARGE_INTEGER finished;
        if(QueryPerformanceCounter(&finished)) g_flightCosts.update.add(finished.QuadPart-now.QuadPart);
        g_flightCosts.report();
    }

    void UpdateDeckCharacter(float elapsed)
    {
        DeckContext owner=NativeDeckCharacter::registry.get();
        if(g_characterButton) g_characterButton->setEnabled(owner || (!ControlsBlocked() && NativeDeckCharacter::ready));
        if(g_freeButton) g_freeButton->setEnabled(owner && owner->liveShiftVerified && NativePlatformMotion::ready);
        if(g_freeStopButton) g_freeStopButton->setEnabled(FlightMotionActive());
        if(!owner || !Ready()) return;
        NativeDeckCharacter::Guard lock(owner->mutex);
        Building* b=owner->platform.getBuilding();
        if(!b || !b->isPhysical() || !owner->sameRotation(b->getOrientation()) ||
            !DeckCharacterPolicy::SamePlatformPose(owner->platformPosition,PositionOf(b)))
        { StopDeckCharacter("platform lifecycle changed"); SetText(g_status,L"平台状态已变化，已结束甲板模式。"); return; }
        g_deckMembershipTime+=elapsed>0?elapsed:0;
        if(g_deckMembershipTime>=0.25f)
        {
            g_deckMembershipTime=0;
            RefreshPublicNavIsolation(b);
            DeckPerformanceScope measuredRoster(g_deckRosterPerformance);
            g_deckRosterPerformance.people=NativeDeckCharacter::registry.count();
            if(!RefreshDeckMembers(owner,true) && FlightMotionActive())
            { g_drivePointInput.block();FinishFreeFlight("new passenger could not attach"); FreeFlightNotice(L"新乘员未能接入，平台已停航。其他乘员导航保持，请处理后重试。"); }
        }
        {
            static float s_deckBadNodeScrubTime=0.0f;
            s_deckBadNodeScrubTime+=elapsed>0?elapsed:0;
            if(s_deckBadNodeScrubTime>=2.0f)
            {
                s_deckBadNodeScrubTime=0.0f;
                ClearDeckBuildingBadNodes(b,false);
                const DeckMembers scrubMembers=NativeDeckCharacter::registry.all();
                for(size_t mi=0;mi<scrubMembers.size();++mi)
                {
                    if(g_memberRecheck.pending && g_memberRecheck.member.lock()==scrubMembers[mi]) continue;
                    Character* mc=scrubMembers[mi]->person.getCharacter();
                    if(mc)
                    {
                        CharMovement* mm=mc->getMovement();
                        if(mm && mm->havokCharacter && ShouldResetStaleDeckFloorState(b,mc,mm,false))
                        {
                            Vector pHit; unsigned int pKey=~0U;
                            const Ogre::Vector3 mp=mm->getPosition();
                            if(DeckMemberNavMeshSupported(scrubMembers[mi]->deck,mp,pHit,pKey) && pKey!=~0U)
                            {
                                if(scrubMembers[mi]->shared && scrubMembers[mi]->shared->primaryComponent>=0 &&
                                    !NativeDeckCharacter::HasPrimaryComponent(scrubMembers[mi]->shared->faceComponents,
                                        scrubMembers[mi]->shared->primaryComponent,pKey))
                                {
                                    Vector primHit; unsigned int primKey=~0U;
                                    if(NativeDeckCharacter::ProjectToPrimaryComponent(scrubMembers[mi]->deck,
                                        scrubMembers[mi]->shared->faceComponents,
                                        scrubMembers[mi]->shared->primaryComponent,
                                        Vector(mp.x,mp.y,mp.z),primHit,primKey))
                                    { pHit=primHit; pKey=primKey; }
                                }
                                NativeDeckCharacter::Scope scrubScope(*scrubMembers[mi]);
                                mc->notifyIndoors(hand());
                                mm->_setPositionAndTeleport(Ogre::Vector3(mp.x,static_cast<float>(pHit.y),mp.z),0);
                                mm->havokCharacter->currentFace=mm->havokCharacter->startingFace=pKey;
                                mm->havokCharacter->positionChanged=true;
                                NativeDeckCharacter::ResetMovementFailureState(mm,mm->havokCharacter);
                                std::ostringstream ev; ev<<"DECK_FLOOR_SCRUBBED character="<<scrubMembers[mi]->person.index
                                    <<':'<<scrubMembers[mi]->person.serial<<" face="<<pKey;
                                Record(ev.str());
                            }
                        }
                        else if(!FlightMotionActive() && mm && mm->havokCharacter==scrubMembers[mi]->character &&
                            scrubMembers[mi]->shared && scrubMembers[mi]->shared->primaryComponent>=0 &&
                            !scrubMembers[mi]->shared->faceComponents.empty() && ReadableSpan(mc,0x300))
                        {
                            const int inSomething=NativeDeckProbe::At<int>(mc,0x2F8);
                            if(inSomething==0)
                            {
                                NativeDeckCharacter::Scope scrubScope(*scrubMembers[mi]);
                                HavokCharacter* mh=mm->havokCharacter;
                                const Ogre::Vector3 mp=mm->getPosition();
                                const std::vector<int>& comps=scrubMembers[mi]->shared->faceComponents;
                                const int primary=scrubMembers[mi]->shared->primaryComponent;
                                const bool curPrimary=(mh->currentFace!=~0U && scrubMembers[mi]->proxy &&
                                    scrubMembers[mi]->proxy->validateFaceKey(mh->currentFace) &&
                                    NativeDeckCharacter::HasPrimaryComponent(comps,primary,mh->currentFace));
                                if(!curPrimary)
                                {
                                    Vector nearHit;
                                    const unsigned int nearKey=scrubMembers[mi]->deck.closest(Vector(mp.x,mp.y,mp.z),nearHit);
                                    const bool nearPrimary=(nearKey!=~0U &&
                                        NativeDeckCharacter::HasPrimaryComponent(comps,primary,nearKey));
                                    if(DeckCharacterPolicy::ShouldRecoverStrandedIsland(
                                           FlightMotionActive(),inSomething,curPrimary,nearPrimary))
                                    {
                                        Vector primHit;
                                        unsigned int primKey=~0U;
                                        if(NativeDeckCharacter::ProjectToPrimaryComponent(
                                               scrubMembers[mi]->deck,comps,primary,
                                               Vector(mp.x,mp.y,mp.z),primHit,primKey,true) &&
                                           primKey!=~0U)
                                        {
                                            const unsigned int oldFace=mh->currentFace;
                                            mm->_setPositionAndTeleport(
                                                Ogre::Vector3(static_cast<float>(primHit.x),
                                                    static_cast<float>(primHit.y),
                                                    static_cast<float>(primHit.z)),
                                                mm->getCurrentFloor());
                                            mh->currentFace=mh->startingFace=primKey;
                                            mh->positionChanged=true;
                                            NativeDeckCharacter::ResetMovementFailureState(mm,mh);
                                            scrubMembers[mi]->workRoute.clear();
                                            std::ostringstream ev;
                                            ev<<"DECK_ISLAND_RECOVERED character="<<scrubMembers[mi]->person.index
                                              <<':'<<scrubMembers[mi]->person.serial
                                              <<" from=("<<mp.x<<','<<mp.y<<','<<mp.z<<")"
                                              <<" to=("<<primHit.x<<','<<primHit.y<<','<<primHit.z<<")"
                                              <<" oldFace="<<oldFace<<" newFace="<<primKey;
                                            Record(ev.str());
                                        }
                                    }
                                }
                            }
                        }
                    }
                    AI* mai=mc?mc->getAI():NULL;
                    AITaskSytem* mtasks=mai?mai->getTaskSystem():NULL;
                    if(!mtasks || !ReadableSpan(mtasks,sizeof(AITaskSytem)) || mtasks->pathFailures.empty()) continue;
                    size_t deckErased=0;
                    for(ogre_unordered_map<hand, float>::type::iterator fit=mtasks->pathFailures.begin();fit!=mtasks->pathFailures.end();)
                    {
                        ogre_unordered_map<hand, float>::type::iterator cur=fit++;
                        if(IsDeckHostOrChild(b,cur->first))
                        {
                            mtasks->pathFailures.erase(cur);
                            ++deckErased;
                        }
                    }
                    if(deckErased>0)
                    {
                        CharMovement* mm=mc->getMovement();
                        if(mm) NativeDeckCharacter::ResetMovementFailureState(mm,mm->havokCharacter);
                    }
                }
            }
        }
        g_characterReport+=elapsed>0?elapsed:0;
        if(g_characterReport<1) return; g_characterReport=0;
        const DeckMembers members=NativeDeckCharacter::registry.all();
        unsigned int updates=0,accepted=0,rejected=0; double distance=0;
        const bool detailed=++g_deckDetailedReport>=5; if(detailed) g_deckDetailedReport=0;
        for(size_t i=0;i<members.size();++i)
        {
            const DeckContext& member=members[i];
            Character* c=member->person.getCharacter(); CharMovement* m=c?c->getMovement():NULL;
            updates+=member->updates; accepted+=member->accepted; rejected+=member->rejected; distance+=member->distance;
            if(g_diagnostics && detailed) { std::ostringstream event; event<<"DECK_CHARACTER_TICK character="<<member->person.index<<':'<<member->person.serial
                <<" requests="<<member->requests<<" accepted="<<member->accepted<<" rejected="<<member->rejected
                <<" nativeUpdates="<<member->updates<<" scopedQueries="<<member->queries<<" distance="<<member->distance
                <<" state="<<(member->character?member->character->characterState:-1)<<" pathState="<<(member->character?member->character->pathState:-1)
                <<" position="<<(m?m->getPosition():Ogre::Vector3::ZERO)<<" shifts="<<member->shifts<<" cruising="<<g_freeFlight.active()
                <<" pathSolveSamples="<<member->pathMeasured<<" pathSolveTotalMs="<<member->pathTotalMs<<" pathSolveMaxMs="<<member->pathMaxMs; Record(event.str()); }
        }
        if(g_diagnostics)
        {
            std::wostringstream status; status<<L"多人甲板模式："<<members.size()<<L" 名乘员；共用一张导航。\n原生更新 "<<updates
                <<L" 次；路径 "<<accepted<<L" 成功 / "<<rejected<<L" 拒绝。\n累计走动 "<<std::fixed<<std::setprecision(1)<<distance
                <<L"；平台平移 "<<owner->shifts<<L" 次。\n"<<(g_freeFlight.active()?L"航行中：可群体跑动、改道。":L"停航中：导航继续保持，可立即走动。");
            SetText(g_scanStatus,g_freeNotice.empty()?status.str():g_freeNotice);
            std::wostringstream passengers; passengers<<L"甲板模式："<<members.size()<<L" 名乘员；可自由行走，自动识别上下平台。";
            SetText(g_passengerStatus,passengers.str());
        }
    }

    void StopPassengerFollow(const char* reason,bool preserveMoveTraces=false)
    {
        const bool wasActive=g_follow.active();
        g_followRegistry.clear(); g_follow.clear(); g_followers.clear(); g_followLogTime=0;
        if(!preserveMoveTraces) g_moveRecords.clear();
        if(wasActive)
        {
            std::ostringstream event; event<<"FOLLOW_END reason="<<reason
                <<" deferredMovementUpdates="<<InterlockedExchange(&g_followIntercepts,0)
                <<" positionCorrections="<<InterlockedExchange(&g_followCorrections,0);
            Record(event.str());
        }
    }

    Tasker* PlainDeckOrder(Character* c)
    {
        OrdersReceiver* receiver=c?c->getOrdersReciever():NULL;
        Tasker* task=receiver?receiver->getFirstOrder():NULL;
        return task && receiver->orders.isOnlyOne() && task->key()==MOVE_CUS_ORDERED && task->subject.isNull() ? task:NULL;
    }

    bool VerifiedDeckGoal(Character* c,const Ogre::Vector3& goal)
    {
        CharMovement* m=c?c->getMovement():NULL;
        Building* b=g_target.getBuilding();
        if(!m || !b || !b->isPhysical() || !Vector(goal.x,goal.y,goal.z).finite()) return false;
        const Ogre::Vector3 current=m->getPosition();
        if(fabs(goal.y-current.y)>2) return false;
        const Ogre::Aabb bounds=b->getAABB();
        if(!ValidBounds(bounds) || fabs(goal.x-bounds.mCenter.x)>bounds.mHalfSize.x+1 ||
            fabs(goal.z-bounds.mCenter.z)>bounds.mHalfSize.z+1) return false;
        if(!ProbeNavigation(goal).accepted || !ProbeNavigation(current).accepted) return false;
        physHit hit(true,true,goal.y-5);
        UtilityT::traceFloorHeight(hit,goal+Ogre::Vector3(0,2,0),m->getCurrentFloor());
        const bool accepted=hit.hit && !hit._traceWasAborted && TargetKey(hit.hitObject)==TargetKey(g_target) && fabs(hit.position.y-goal.y)<=3;
        if(!accepted)
        {
            std::ostringstream event; event<<"DECK_MOVE_SURFACE_REJECT character="<<c->getHandle().index<<':'<<c->getHandle().serial
                <<" goal="<<goal<<" floor="<<m->getCurrentFloor()<<" hit="<<hit.hit<<" aborted="<<hit._traceWasAborted
                <<" hitObject="<<hit.hitObject.index<<':'<<hit.hitObject.serial<<" hitPosition="<<hit.position;
            Record(event.str());
        }
        return accepted;
    }

    void CaptureDeckMove(Character* c,const Vector& platform)
    {
        if(!g_moveOrderHooksReady || !c) return;
        MoveRecord record; record.revision=InterlockedIncrement(&g_moveRevision);
        CharMovement* m=c->getMovement(); Tasker* task=PlainDeckOrder(c);
        bool captured=false;
        if(m && m->havokCharacter && task && !m->officiallyStopped && !c->isInCombatMode(true,true))
        {
            const Ogre::Vector3 goal=task->getLocation();
            const HavokCharacter::PathState path=m->havokCharacter->getPathState();
            const bool active=m->havokCharacter->getState()==HavokCharacter::FOLLOWING_PATH ||
                path==HavokCharacter::WAITING || path==HavokCharacter::UPDATING;
            if(active && VerifiedDeckGoal(c,goal))
                captured=record.intent.record(Vector(goal.x,goal.y,goal.z),platform);
        }
        g_moveRecords.put(c->getHandle(),record);
        std::ostringstream event; event<<"DECK_ORDER_CAPTURE character="<<c->getHandle().index<<':'<<c->getHandle().serial
            <<" plainSingle="<<(task!=NULL)<<" captured="<<captured;
        if(task) event<<" goal="<<task->getLocation();
        if(m && m->havokCharacter) event<<" stopped="<<m->officiallyStopped<<" movementState="<<m->havokCharacter->getState()<<" pathState="<<m->havokCharacter->getPathState();
        Record(event.str());
    }

    bool DispatchDeckMove(Character* c,const Ogre::Vector3& goal,MoveRecord& record,const char* origin)
    {
        if(!FollowEligible(c) || c->isInCombatMode(true,true) || !c->canTakePlayerOrdersAtThisTime())
        { Record(std::string("DECK_MOVE_REJECTED origin=")+origin+" reason=character_not_ready"); return false; }
        if(!VerifiedDeckGoal(c,goal))
        { Record(std::string("DECK_MOVE_REJECTED origin=")+origin+" reason=goal_surface_not_verified"); return false; }
        Tasker* task=PlainDeckOrder(c);
        if(!task) return false;
        const Ogre::Vector3 currentGoal=task->getLocation();
        const Ogre::Vector3 difference=currentGoal-goal;
        if(difference.squaredLength()>0.25f) return false;
        CharMovement* m=c->getMovement();
        if(!m || !m->havokCharacter) return false;
        const NavigationProbe standing=ProbeNavigation(m->getPosition());
        if(!standing.accepted) return false;
        // Keep the actual nearby standing key; a click arriving immediately after
        // handoff must not start from a key invalidated by an unnecessary teleport.
        const unsigned int currentKey=m->havokCharacter->_getFaceKey();
        const Ogre::Vector3 havokOffset=m->havokCharacter->getPosition()-m->getPosition();
        if(currentKey==0xFFFFFFFF || !ou->navmesh->validateFaceKey(currentKey) || havokOffset.squaredLength()>0.0001f)
            m->havokCharacter->setPosition(m->getPosition(),standing.key);
        record.tracing=true; record.motionObserved=false; record.requestAt=GetTickCount();
        record.activeTime=record.nextSample=0;
        const Ogre::Vector3 start=m->getPosition(); record.traceStart=Vector(start.x,start.y,start.z);
        record.goal=Vector(goal.x,goal.y,goal.z); record.revision=InterlockedIncrement(&g_moveRevision);
        m->setDestination(goal,HIGH_PRIORITY,false);
        std::ostringstream event; event<<"DECK_MOVE_DISPATCH origin="<<origin<<" character="<<c->getHandle().index<<':'<<c->getHandle().serial
            <<" revision="<<record.revision<<" tick="<<record.requestAt<<" goal="<<goal<<" standingFace="<<standing.key
            <<" movementState="<<m->havokCharacter->getState()<<" pathState="<<m->havokCharacter->getPathState()
            <<" stopped="<<m->officiallyStopped;
        Record(event.str()); return true;
    }

    void ResumeFollowingOrders()
    {
        if(!g_moveOrderHooksReady) return;
        Building* b=g_target.getBuilding(); if(!b) return;
        for(size_t i=0;i<g_passengers.size();++i)
        {
            const Passenger& p=g_passengers[i]; if(!p.moved) continue;
            Character* c=p.character.getCharacter(); if(!FollowEligible(c)) continue;
            MoveRecord record; g_moveRecords.get(p.character,record);
            record.recentHandoff=true; record.releasedAt=GetTickCount();
            Tasker* task=PlainDeckOrder(c); Vector goal;
            const Ogre::Vector3 taskGoal=task?task->getLocation():Ogre::Vector3::ZERO;
            const bool current=task && record.intent.matches(Vector(taskGoal.x,taskGoal.y,taskGoal.z));
            const bool hasGoal=record.intent.destination(PositionOf(b),goal);
            bool dispatched=false;
            bool goalVerified=false;
            if(current && hasGoal)
            {
                const Ogre::Vector3 world(static_cast<float>(goal.x),static_cast<float>(goal.y),static_cast<float>(goal.z));
                goalVerified=VerifiedDeckGoal(c,world);
                if(DeckMoveIntent::CanResume(task!=NULL,current,!c->isInCombatMode(true,true) && c->canTakePlayerOrdersAtThisTime(),goalVerified))
                {
                    // This is one location-only player order, with no queued jobs
                    // or target entity. Update its high-level location as well as
                    // requesting the new path, so AI does not pull toward old coordinates.
                    c->updateLastTask(NULL,MOVE_CUS_ORDERED,NULL,world);
                    dispatched=DispatchDeckMove(c,world,record,"resume");
                }
            }
            record.intent.clear(); g_moveRecords.put(p.character,record);
            std::ostringstream event; event<<"DECK_ORDER_HANDOFF character="<<p.character.index<<':'<<p.character.serial
                <<" originalStillCurrent="<<current<<" hasRelativeGoal="<<hasGoal<<" dispatched="<<dispatched;
            event<<" goalVerified="<<goalVerified;
            Record(event.str());
        }
    }

    void (*g_playerOrderOriginal)(Character*,Building*,RootObject*,const Ogre::Vector3&)=NULL;
    void PlayerOrderHook(Character* self,Building* destination,RootObject* subject,const Ogre::Vector3& location)
    {
        CharMovement* privateMovement=self?self->getMovement():NULL;
        boost::shared_ptr<NativeDeckCharacter::Context> privateDeck=NativeDeckCharacter::registry.forCharacter(privateMovement?privateMovement->havokCharacter:NULL);
        if(privateDeck)
        {
            NativeDeckCharacter::Scope scope(*privateDeck);
            g_playerOrderOriginal(self,destination,subject,location);
            const DWORD now=GetTickCount();
            if(now-privateDeck->lastPlayerOrderLog>=1000)
            {
                privateDeck->lastPlayerOrderLog=now;
                std::ostringstream event; event<<"DECK_CHARACTER_PLAYER_ORDER request="<<privateDeck->requests<<" shifts="<<privateDeck->shifts<<" goal="<<location<<" subject="<<(subject!=NULL); Record(event.str());
            }
            return;
        }
        g_playerOrderOriginal(self,destination,subject,location);
        try
        {
            if(!g_moveOrderHooksReady || !g_followEnabled || !FollowEligible(self)) return;
            HoldPosition hold; const bool held=g_followRegistry.get(self->getHandle(),hold);
            MoveRecord record; const bool known=g_moveRecords.get(self->getHandle(),record);
            if(!held && !(known && record.recentHandoff && DeckMoveIntent::Recent(GetTickCount(),record.releasedAt))) return;
            record.intent.clear(); record.tracing=false; record.revision=InterlockedIncrement(&g_moveRevision);
            Tasker* task=PlainDeckOrder(self);
            const Vector requested(location.x,location.y,location.z);
            const bool ownDeckDestination=!destination || TargetKey(destination->getHandle())==TargetKey(g_target);
            if(held && task && !subject && ownDeckDestination)
                record.intent.record(requested,hold.platform);
            bool dispatched=false;
            if(!held && task && !subject && ownDeckDestination)
                dispatched=DispatchDeckMove(self,location,record,"new_player_order");
            g_moveRecords.put(self->getHandle(),record);
            std::ostringstream event; event<<"DECK_PLAYER_ORDER character="<<self->getHandle().index<<':'<<self->getHandle().serial
                <<" tick="<<GetTickCount()<<" held="<<held<<" plainSingle="<<(task!=NULL)<<" queued="<<record.intent.valid()<<" dispatched="<<dispatched
                <<" goal="<<location<<" canTakeOrders="<<self->canTakePlayerOrdersAtThisTime();
            Record(event.str());
        }
        catch(const std::exception& e) { Record(std::string("DECK_PLAYER_ORDER_DIAGNOSTIC_FAILED: ")+e.what()); }
    }

    DWORD g_privateInputLog=0;
    void (*g_playerMoveOriginal)(PlayerInterface*,const Ogre::Vector3&,Building*)=NULL;
    void PlayerMoveHook(PlayerInterface* self,const Ogre::Vector3& location,Building* building)
    {
        if(g_vehicleRightConsumed && key && (key->mRight || key->mRDown || key->mRUp)) return;
        if(DeckCharacterActive())
        {
            const DWORD now=GetTickCount();
            if(now-g_privateInputLog<1000) { g_playerMoveOriginal(self,location,building);return; }
            g_privateInputLog=now;
        }
        try
        {
            lektor<RootObject*> selected; self->getAllSelectedObjects(selected,CHARACTER);
            for(unsigned int i=0;i<selected.size();++i)
            {
                Character* c=selected[i]?selected[i]->getHandle().getCharacter():NULL;
                if(!c) continue;
                CharMovement* movement=c->getMovement();
                boost::shared_ptr<NativeDeckCharacter::Context> privateDeck=NativeDeckCharacter::registry.forCharacter(movement?movement->havokCharacter:NULL);
                if(privateDeck)
                {
                    std::ostringstream event; event<<"DECK_CHARACTER_INPUT character="<<c->getHandle().index<<':'<<c->getHandle().serial<<" tick="<<GetTickCount()<<" goal="<<location<<" shifts="<<privateDeck->shifts; Record(event.str());
                }
                MoveRecord record; HoldPosition hold;
                const bool held=g_followRegistry.get(c->getHandle(),hold);
                const bool recent=g_moveRecords.get(c->getHandle(),record) && record.recentHandoff && DeckMoveIntent::Recent(GetTickCount(),record.releasedAt);
                if(held || recent)
                {
                    std::ostringstream event; event<<"DECK_MOVE_INPUT character="<<c->getHandle().index<<':'<<c->getHandle().serial
                        <<" tick="<<GetTickCount()<<" held="<<held<<" recentHandoff="<<recent<<" canTakeOrders="<<c->canTakePlayerOrdersAtThisTime()<<" goal="<<location;
                    if(recent) event<<" sinceReleaseMs="<<static_cast<DWORD>(GetTickCount()-record.releasedAt);
                    Record(event.str());
                }
            }
        }
        catch(const std::exception& e) { Record(std::string("DECK_MOVE_INPUT_DIAGNOSTIC_FAILED: ")+e.what()); }
        g_playerMoveOriginal(self,location,building);
    }

    void UpdateMoveTraces(float elapsed)
    {
        if(DeckCharacterActive()) return;
        if(ou->isPaused()) { g_moveTraceTime=0; return; }
        g_moveTraceTime+=elapsed>0?(elapsed>1?1:elapsed):0;
        if(g_moveTraceTime<0.05f) return;
        const float step=g_moveTraceTime; g_moveTraceTime=0;
        std::map<TargetKey,MoveRecord> records; g_moveRecords.snapshot(records);
        for(std::map<TargetKey,MoveRecord>::const_iterator it=records.begin();it!=records.end();++it)
        {
            MoveRecord record=it->second; if(!record.tracing) continue;
            const unsigned int* v=it->first.values;
            const hand h(v[3],v[4],static_cast<itemType>(v[0]),v[1],v[2]);
            Character* c=h.getCharacter(); CharMovement* m=c?c->getMovement():NULL;
            if(!m || !m->havokCharacter || !FollowEligible(c)) { record.tracing=false; g_moveRecords.updateTrace(it->first,record); continue; }
            record.activeTime+=step;
            const Ogre::Vector3 position=m->getPosition(); const Vector d=Vector(position.x,position.y,position.z)-record.traceStart;
            const bool began=!record.motionObserved && d.x*d.x+d.z*d.z>0.04 && m->getCurrentSpeed()>0.1f;
            if(began || record.activeTime>=record.nextSample)
            {
                std::ostringstream event; event<<(began?"DECK_MOVE_MOTION":"DECK_MOVE_SAMPLE")<<" character="<<h.index<<':'<<h.serial
                    <<" revision="<<record.revision<<" activeSeconds="<<record.activeTime<<" wallMs="<<static_cast<DWORD>(GetTickCount()-record.requestAt)
                    <<" position="<<position<<" speed="<<m->getCurrentSpeed()<<" stopped="<<m->officiallyStopped
                    <<" movementState="<<m->havokCharacter->getState()<<" pathState="<<m->havokCharacter->getPathState()
                    <<" face="<<m->havokCharacter->_getFaceKey();
                Record(event.str());
                record.nextSample=record.activeTime+(record.activeTime<0.5f?0.1f:0.5f);
            }
            if(began) record.motionObserved=true;
            if(record.activeTime>=5 || (record.motionObserved && record.activeTime>=1)) record.tracing=false;
            g_moveRecords.updateTrace(it->first,record);
        }
    }

    bool PreparePassengerFollow(const SpatialState& state)
    {
        if(!g_followEnabled || g_follow.active()) return true;
        if(!g_followHookReady || state.dirty)
        {
            Status(L"随行尚未就绪，平台未移动。请先完成当前位置同步。","FOLLOW_PREFLIGHT_BLOCKED reason=hook_or_baseline_not_ready");
            return false;
        }
        g_moveRecords.clear();
        CapturePassengers(state);
        CaptureDeckCoverage(g_target.getBuilding(),state);
        g_auditRoster.clear(); g_auditLastState.clear(); g_auditBase=Vector(state.position.x,state.position.y,state.position.z);
        g_auditExpected=g_passengers.size(); g_auditHasPreflight=true; g_auditTime=1;
        for(size_t i=0;i<g_passengers.size();++i) g_auditRoster[TargetKey(g_passengers[i].character)]=g_passengers[i];
        g_followers.clear();
        std::wstring rejected;
        for(size_t i=0;i<g_passengers.size();++i)
        {
            const Vector& source=g_passengers[i].source;
            const NavigationProbe nav=ProbeNavigation(Ogre::Vector3(static_cast<float>(source.x),static_cast<float>(source.y),static_cast<float>(source.z)));
            Character* c=g_passengers[i].character.getCharacter();
            CharMovement* m=c?c->getMovement():NULL;
            if(!nav.accepted || !m || !m->havokCharacter || !FollowEligible(c))
            {
                const char* reason=!m?"movement_missing":(!m->havokCharacter?"movement_controller_missing":
                    (!FollowEligible(c)?"character_ineligible":(nav.key==0xFFFFFFFF?"navigation_face_missing":"navigation_not_verified")));
                std::ostringstream event; event<<"FOLLOW_MEMBER_REJECTED character="<<g_passengers[i].character.index<<':'<<g_passengers[i].character.serial
                    <<" name=\""<<CharacterLogName(c)<<"\" reason="<<reason<<" source=("<<source.x<<','<<source.y<<','<<source.z
                    <<") navResult="<<nav.result<<" face="<<nav.key<<" nearest="<<nav.nearest
                    <<" interior="<<nav.interior<<" sameBuilding="<<nav.sameBuilding;
                Record(event.str());
                if(!rejected.empty()) rejected+=L"、";
                rejected+=CharacterCaption(c,g_passengers[i].character);
                continue;
            }
            FollowingPassenger passenger; passenger.passenger=g_passengers[i];
            passenger.sourceNavigation=Vector(nav.nearest.x,nav.nearest.y,nav.nearest.z);
            g_followers.push_back(passenger);
        }
        g_auditReady=g_followers.size();
        std::ostringstream preflight; preflight<<"FOLLOW_PREFLIGHT expected="<<g_auditExpected<<" ready="<<g_auditReady
            <<" accepted="<<(g_auditExpected==g_auditReady); Record(preflight.str());
        if(g_auditReady!=g_auditExpected)
        {
            g_followers.clear();
            ClearPassengers();
            std::wostringstream caption; caption<<L"平台未移动：应带 "<<g_auditExpected<<L" 人，只有 "<<g_auditReady
                <<L" 人通过随行检查。请打开乘员检查；未通过："<<rejected;
            Status(caption.str().c_str(),"FOLLOW_PREFLIGHT_BLOCKED reason=incomplete_roster; no platform transform or hold was started");
            g_auditVisible=g_diagnostics; InspectPassengerAudit(true);
            return false;
        }
        if(g_followers.empty()) return true;
        for(size_t i=0;i<g_followers.size();++i)
        {
            const FollowingPassenger& passenger=g_followers[i];
            const Vector& source=passenger.passenger.source;
            Character* c=passenger.passenger.character.getCharacter();
            CaptureDeckMove(c,Vector(state.position.x,state.position.y,state.position.z));
            std::ostringstream event; event<<"FOLLOW_MEMBER character="<<passenger.passenger.character.index<<':'<<passenger.passenger.character.serial
                <<" name=\""<<CharacterLogName(c)<<'\"'
                <<" source="<<Ogre::Vector3(static_cast<float>(source.x),static_cast<float>(source.y),static_cast<float>(source.z))
                <<" sourceNav=("<<passenger.sourceNavigation.x<<','<<passenger.sourceNavigation.y<<','<<passenger.sourceNavigation.z
                <<") floor="<<passenger.passenger.floor;
            Record(event.str());
        }
        if(!g_follow.begin(Vector(state.position.x,state.position.y,state.position.z),g_auditExpected,g_auditReady)) return false;
        InterlockedExchange(&g_followCorrections,0); InterlockedExchange(&g_followIntercepts,0);
        std::ostringstream event; event<<"FOLLOW_BEGIN passengers="<<g_followers.size()<<" maintenanceHz=30 locomotionDeferred=1";
        Record(event.str());
        return true;
    }


    void PublishPassengerFollow(Building* b)
    {
        if(!g_follow.active() || !g_follow.move(PositionOf(b))) return;
        std::map<TargetKey,HoldPosition> positions;
        std::vector<Vector> seeds;
        AddCoverageSeeds(seeds,PositionOf(b));
        std::vector<Passenger> passengers;
        for(size_t i=0;i<g_followers.size();++i)
        {
            FollowingPassenger& following=g_followers[i];
            if(!following.active) continue;
            Character* c=following.passenger.character.getCharacter();
            if(!FollowEligible(c) || !c->getMovement() || !c->getMovement()->havokCharacter)
            { following.active=false; continue; }
            Passenger& p=following.passenger;
            Vector seed;
            if(!g_follow.destination(p.source,p.destination) || !g_follow.destination(following.sourceNavigation,seed))
            { following.active=false; continue; }
            HoldPosition position; position.destination=p.destination; position.platform=PositionOf(b); position.floor=p.floor;
            positions.insert(std::make_pair(TargetKey(p.character),position));
            passengers.push_back(p);
            DeckCoverage::Append(seeds,seed);
        }
        g_passengers.swap(passengers);
        g_followRegistry.replace(positions);
        const SpatialState& state=g_spatial.find(TargetKey(g_target))->second;
        Ogre::Aabb bounds=state.bounds; bounds.mCenter+=b->pos-state.position;
        g_deckSeeds.replace(seeds,TargetKey(g_target),bounds);
    }

    void PinPassengerFollowNow()
    {
        for(size_t i=0;i<g_followers.size();++i)
        {
            FollowingPassenger& p=g_followers[i]; if(!p.active) continue;
            Character* c=p.passenger.character.getCharacter();
            HoldPosition hold; hold.destination=p.passenger.destination; hold.floor=p.passenger.floor;
            if(!PinFollowingMovement(c?c->getMovement():NULL,hold)) p.active=false;
        }
    }

    bool FindLoadFallbackNavigation(Building* host,const Ogre::Vector3& preferred,Ogre::Vector3& outPos,NavigationProbe& outNav)
    {
        double bestDistSq=1e30;
        bool found=false;
        if(host && !g_loadSnapshot.seeds.empty())
        {
            for(size_t i=0;i<g_loadSnapshot.seeds.size();++i)
            {
                const Vector sp=PositionOf(host)+g_loadSnapshot.seeds[i];
                const Ogre::Vector3 wp(static_cast<float>(sp.x),static_cast<float>(sp.y),static_cast<float>(sp.z));
                const NavigationProbe nav=ProbeNavigation(wp);
                if(!nav.accepted) continue;
                const double dx=wp.x-preferred.x,dy=wp.y-preferred.y,dz=wp.z-preferred.z;
                const double d2=dx*dx+dy*dy+dz*dz;
                if(!found || d2<bestDistSq)
                {
                    bestDistSq=d2;
                    outPos=nav.nearest;
                    outNav=nav;
                    found=true;
                }
            }
        }
        if(found) return true;
        if(host)
        {
            float deckTopY=host->pos.y+16.0f;
            ComputeVehicleDeckTopY(host,host->pos,deckTopY);
            const float offsets[5][2]={ {0.0f,0.0f},{8.0f,0.0f},{-8.0f,0.0f},{0.0f,8.0f},{0.0f,-8.0f} };
            for(int oi=0;oi<5;++oi)
            {
                const Ogre::Vector3 wp(host->pos.x+offsets[oi][0],deckTopY,host->pos.z+offsets[oi][1]);
                const NavigationProbe nav=ProbeNavigation(wp);
                if(nav.accepted)
                {
                    outPos=nav.nearest;
                    outNav=nav;
                    return true;
                }
            }
        }
        return false;
    }

    void TransferPassengers(bool allowUnverifiedFallback=false)
    {
        size_t moved = 0, noNavigation = 0;
        Building* host=g_target.getBuilding();
        for (size_t i = 0; i < g_passengers.size(); ++i)
        {
            Passenger& p = g_passengers[i];
            p.raised.samples=0;
            Character* c = p.character.getCharacter();
            if (!c || c->getFaction() != ou->player->getFaction() || c->isDead() || c->isBeingCarried() || c->isRagdoll())
            { Record("PASSENGER_SKIPPED: no longer a valid standing player character."); continue; }
            CharMovement* movement = c->getMovement();
            if (!movement) continue;
            Ogre::Vector3 destination(static_cast<float>(p.destination.x),
                static_cast<float>(p.destination.y),static_cast<float>(p.destination.z));
            NavigationProbe nav = ProbeNavigation(destination);
            if(p.fromNativeRoom && !nav.accepted)
            { ++noNavigation;Record("DECK_LOAD_CREW_REJECT reason=landing_changed");continue; }
            if (!nav.accepted)
            {
                Ogre::Vector3 fallbackPos;
                NavigationProbe fallbackNav;
                if (FindLoadFallbackNavigation(host,destination,fallbackPos,fallbackNav))
                {
                    destination=fallbackPos;
                    p.destination=Vector(fallbackPos.x,fallbackPos.y,fallbackPos.z);
                    nav=fallbackNav;
                    std::ostringstream fbEv;
                    fbEv<<"PASSENGER_TRANSFER_FALLBACK_SEED character="<<p.character.index<<':'<<p.character.serial
                        <<" pos="<<destination<<" face="<<nav.key;
                    Record(fbEv.str());
                }
            }
            std::ostringstream navEvent;
            navEvent << "DECK_NAV_PROBE character=" << p.character.index << ':' << p.character.serial
                << " destination=" << destination << " nearest=" << nav.nearest
                << " result=" << nav.result << " face=" << nav.key << " interior=" << nav.interior
                << " sameBuilding=" << nav.sameBuilding << " accepted=" << nav.accepted;
            Record(navEvent.str());
            if (!movement->havokCharacter)
            { ++noNavigation; Record("PASSENGER_SKIPPED: movement controller missing."); continue; }
            if (!nav.accepted && !allowUnverifiedFallback)
            { ++noNavigation; Record("PASSENGER_SKIPPED: destination navigation face not verified; no unsupported teleport."); continue; }
            const Ogre::Vector3 beforeTeleport=movement->getPosition();
            const bool movingBeforeTeleport=movement->isCurrentlyMoving();
            const bool teleport=!((g_follow.active() || g_loadHoldRegistry.count) && !DeckMoveIntent::NeedsTeleport(
                Vector(beforeTeleport.x,beforeTeleport.y,beforeTeleport.z),p.destination));
            if(teleport) movement->_setPositionAndTeleport(destination, p.floor);
            // Native teleport invalidates the face key. Bind the verified nearby
            // deck face once so subsequent movement does not start from an unknown face.
            if(nav.accepted) movement->havokCharacter->setPosition(destination, nav.key);
            else
            {
                std::ostringstream fbEv;
                fbEv<<"PASSENGER_TRANSFER_FALLBACK character="<<p.character.index<<':'<<p.character.serial
                    <<" pos="<<destination<<" reason=timeout_unverified_nav";
                Record(fbEv.str());
            }
            p.moved = true;
            ++moved;
            std::ostringstream event;
            event << "PASSENGER_TRANSFER character=" << p.character.index << ':' << p.character.serial
                << " original=(" << p.source.x << ',' << p.source.y << ',' << p.source.z << ')'
                << " requested=" << destination << " observed=" << movement->getPosition() << " floor=" << p.floor
                << " beforeTeleport=" << beforeTeleport << " movingBefore=" << movingBeforeTeleport
                << " relocated="<<teleport
                << " movingAfter=" << movement->isCurrentlyMoving() << " speed=" << movement->getCurrentSpeed()
                << " motion=" << movement->getCurrentMotion() << " officiallyStopped=" << movement->officiallyStopped
                << " cachedPathDestination=" << movement->pathDestination;
            Record(event.str());
        }
        g_savedRejoins.clear();g_rejoinHost=TargetKey(g_target);
        g_reviewCrewHandoff=!allowUnverifiedFallback &&
            ((g_follow.active() && HelmRecovering()) || (g_loadRecoveryPending && g_loadRecoveryBound));
        g_observingPassengers = moved > 0;
        g_passengerReview=PassengerTransfer::Review(moved && !allowUnverifiedFallback && !noNavigation &&
            moved==g_passengers.size() && OwnVehicle(host) && !GangwayOpen());
        std::wostringstream caption;
        caption << L"乘员：" << moved << L" 名已随动；正在复查承载。";
        if (!moved) caption.str(L"未搬运角色：当前没有可用的平台乘员。");
        if (noNavigation) caption.str(L"甲板导航未证实，已停止相应人物搬运。");
        g_navigationMissing = noNavigation;
        SetText(g_passengerStatus, caption.str());
    }

    void ObservePassengers(float elapsed)
    {
        if (!g_observingPassengers || ou->isPaused()) return;
        PassengerTransfer::Review& review=g_passengerReview;
        if(!review.due(elapsed)) return;
        const bool available=ou->navmesh && ou->navmesh->generator && ou->physics;
        const bool generating=available && ou->navmesh->isGenerating();
        const bool queued=available && !ou->physics->queuesAreClearMT();
        const bool open=GangwayOpen();
        const bool ready=available && !generating && !queued && !open;
        bool settled=available && !open;
        const bool fast=review.fast;
        const char* reason=!available?"unavailable":open?"gangway":"busy";
        size_t failed=g_passengers.size();
        size_t supported = 0, dropped = 0;
        for (size_t i = 0; i < g_passengers.size(); ++i)
        {
            Passenger& p = g_passengers[i];
            if (!p.moved) continue;
            Character* c = p.character.getCharacter();
            CharMovement* movement = c ? c->getMovement() : NULL;
            if (!movement)
            {
                p.raised.samples=0;
                if(settled) { failed=i;reason="missing";settled=false; }
                continue;
            }
            const Ogre::Vector3 actual = movement->getPosition();
            const hand support = movement->isStandingOnSomething();
            const bool onTarget = IsDeckHostOrChild(g_target.getBuilding(), support);
            const NavigationProbe nav = ProbeNavigation(actual);
            const bool fell = PassengerTransfer::Dropped(Vector(actual.x,actual.y,actual.z),p.destination);
            if(fast && settled && !ready)
            {
                // Even during a rebuild, a missing ship witness or an
                // unverified drop must not be hidden by a global busy flag.
                if(!PassengerTransfer::BusyWitness(onTarget,nav.accepted))
                { settled=false;failed=i;reason="passenger"; }
            }
            const unsigned int face=movement->havokCharacter?movement->havokCharacter->_getFaceKey():~0U;
            const bool live=ready && (g_reviewCrewHandoff || (fast && settled)) && face!=~0U &&
                ou->navmesh->validateFaceKey(face);
            if(fast && settled && ready)
            {
                // A stationary worker can have no standing handle. Verify a
                // real ship floor instead of accepting a nearby terrain face.
                const bool surface=onTarget || (nav.accepted && live && DeckCharacterSupported(c,g_target.getBuilding()));
                settled=PassengerTransfer::Settled(surface,nav.accepted,nav.sameBuilding,live,fell);
                if(!settled) { failed=i;reason="passenger"; }
            }
            if(g_reviewCrewHandoff)
                p.raised.observe(TargetKey(support),live && onTarget && !nav.accepted && support.isValid() &&
                    !movement->isCurrentlyMoving() && PassengerTransfer::RaisedAtTransfer(
                        p.destination,Vector(actual.x,actual.y,actual.z)));
            if (onTarget && nav.accepted) ++supported;
            if (fell) ++dropped;
            std::ostringstream event;
            event << "PASSENGER_OBSERVE t=" << review.elapsed << " character=" << p.character.index << ':' << p.character.serial
                << " actual=" << actual << " expectedY=" << p.destination.y << " support=" << support.index << ':' << support.serial
                << " onTarget=" << onTarget << " dropped=" << fell
                << " navAccepted=" << nav.accepted << " navPoint=" << nav.nearest << " face=" << nav.key
                << " movementFace=" << (movement->havokCharacter ? movement->havokCharacter->_getFaceKey() : 0xFFFFFFFF)
                << " moving=" << movement->isCurrentlyMoving() << " speed=" << movement->getCurrentSpeed()
                << " motion=" << movement->getCurrentMotion() << " officiallyStopped=" << movement->officiallyStopped
                << " cachedPathDestination=" << movement->pathDestination;
            Record(event.str());
        }
        review.observe(ready,settled);
        if(fast && (!review.fast || !ready))
        {
            std::ostringstream ev;
            ev<<(review.fast?"PASSENGER_REVIEW_BUSY":"PASSENGER_REVIEW_EXTENDED")
              <<" reason="<<(ready && settled?"window":reason)<<" t="<<review.elapsed
              <<" generating="<<generating<<" queued="<<queued<<" gangway="<<open<<" busy="<<review.busy;
            if(failed<g_passengers.size()) ev<<" character="<<g_passengers[failed].character.index
                <<':'<<g_passengers[failed].character.serial;
            Record(ev.str());
        }
        if(review.complete())
        {
            g_observingPassengers = false;
            g_lastDropped = dropped;
            if(g_reviewCrewHandoff)
                for(size_t i=0;i<g_passengers.size();++i)
                    if(g_passengers[i].moved && g_passengers[i].raised.ready())
                        g_savedRejoins.push_back(g_passengers[i]);
            g_reviewCrewHandoff=false;
            std::ostringstream ev;ev<<"PASSENGER_REVIEW_COMPLETE fast="<<review.fast
                <<" elapsed="<<review.elapsed<<" supported="<<supported<<" lowered="<<dropped
                <<" busy="<<review.busy<<" streak="<<review.streak<<" recheck="<<g_savedRejoins.size();
            Record(ev.str());
            std::wostringstream caption;
            caption << L"乘员复查：平台支撑 " << supported << L" 名；高度下降 " << dropped << L" 名。";
            SetText(g_passengerStatus, caption.str());
        }
    }

    Building* SelectedBuilding(Building** rawSelection = NULL)
    {
        if (!InGame()) return NULL;
        Building* b = ou->player->selectedObject.getBuilding();
        if (!b) b = ou->guiDisplayObject.getBuilding();
        if (rawSelection) *rawSelection = b;
        // Doors may be selected as separate Building objects. The control panel
        // moves the owning structure, not an independently selected door leaf.
        if (b && (b->isDoor() || b->imADoor))
        {
            Building* parent = b->doorParentBuilding();
            if (parent && ReadableSpan(parent, sizeof(Building)) && !parent->isDestroyed() && parent != b && !parent->isDoor() && !parent->imADoor)
                b = parent;
            else
                b = NULL;
        }
        return b;
    }

    std::wstring TargetName(Building* b)
    {
        if (!b) return L"无";
        std::wstring name;
        try { name = MyGUI::UString(b->getName()).asWStr(); }
        catch (const std::exception&) { name = L"名称不可读"; }
        if (name.empty()) name = L"未命名建筑";
        if (name.size() > 24) name = name.substr(0, 24) + L"…";
        std::wstring escaped;
        for (size_t i = 0; i < name.size(); ++i) { escaped += name[i]; if (name[i] == L'#') escaped += L'#'; }
        std::wostringstream out;
        out << escaped << L" [" << b->getHandle().index << L"]";
        return out.str();
    }

    bool ValidateTarget(Building* b)
    {
        if (!b) { Status(L"请先选择自己的专用浮空载具。", "Rejected: no building."); return false; }
        if(!VehicleCatalog::Drivable(TemplateID(b)))
        { Status(L"这不是可驾驶物。请建造“原型浮空载具”或“泻湖浮空载具”。", "VEHICLE_REJECTED: template is not a dedicated drivable record.");return false; }
        if (SafeBuildingFaction(b) != ou->player->getFaction())
        { Status(L"只能锁定自己的测试建筑。", "Rejected: target not player-owned."); return false; }
        if (b->isDestroyed() || !b->rootNode)
        { Status(L"目标的显示节点未就绪，请换一个测试建筑。", "Rejected: destroyed target or missing scene node."); return false; }
        if (!PositionOf(b).finite())
        { Status(L"目标坐标异常，未执行移动。", "Rejected: non-finite position."); return false; }
        if (b->isAnInteriorObject || b->isIndoors() || b->isFurnitureOf)
        { Status(L"这件设施在室内。请选独立室外设施或空房屋。", "Rejected: interior target."); return false; }
        if (b->getMountedBuilding())
        { Status(L"这件设施挂在其他建筑上，当前版本暂不移动它。", "Rejected: mounted target."); return false; }
        if (b->getNumInternalBuildings() > 0)
        { Status(L"房屋内有家具。请先选空房屋或独立室外设施。", "Rejected: interior furniture present."); return false; }
        const Building::ConstructionState* state = b->getBuildState();
        if (state && (!state->isComplete || state->isDismantled))
        { Status(L"请选已经完工的目标。", "Rejected: incomplete construction."); return false; }
        return true;
    }


    void ClearTarget()
    {
        StopDeckCharacter("target cleared or world reset");
        g_independent.cancel();
        g_coverageLocal.clear(); g_coverageMissing=0; g_coverageChecked=false;
        g_trial.stop(); g_scanVisible=false;
        ResetPassengerAudit();
        StopPassengerFollow("target cleared or world reset");
        g_deckSeeds.clear();
        g_auto.cancel();
        ClearPassengers();
        g_session.clear();
        g_target.setNull();
    }

    Building* ControlledBuilding()
    {
        if (!g_session.active()) return NULL;
        Building* b = g_target.getBuilding();
        if (!b || b->isDestroyed() || (!b->rootNode && !ControlsBlocked()) || SafeBuildingFaction(b) != ou->player->getFaction())
        {
            ClearTarget();
            Status(L"原目标已不可用，请重新选择并锁定。", "Target lost or unavailable; lock cleared.");
            return NULL;
        }
        return b;
    }

    const wchar_t* SyncCaption()
    {
        if(DeckCharacterActive()) return g_freeFlight.active()?L"自由行走试航中；可在甲板上改道。":L"人物已接入独立甲板；停航后可继续走动。";
        if(g_followEnabled && g_followHookReady && !g_moveOrderHooksReady && !g_sync.busy())
            return L"行走命令恢复未启用，请反馈此提示。";
        if(g_loadRecoveryPending) return ou && ou->isPaused()
            ? L"读档恢复已排队：请恢复 1 倍速，等待甲板导航和乘员恢复。"
            : L"正在恢复存档中的甲板导航与乘员，请稍候。";
        if(g_follow.active() && !g_sync.busy()) return ou && ou->isPaused()
            ? L"乘员已随行并暂时固定；恢复 1 倍速后完成同步。"
            : L"乘员暂时固定；停稳完成同步后恢复行走。";
        if(g_seedHooksReady && !g_saveHooksReady && !g_sync.busy())
            return L"本轮存读档恢复未启用，请反馈此提示。";
        if (g_seedHooksReady && !g_geometryHooksReady && !g_sync.busy())
            return L"本轮导航诊断未启用，请反馈此提示。";
        if (!g_seedHooksReady && !g_sync.busy())
            return L"本轮甲板导航实验未启用，请反馈此提示。";
        switch (g_sync.phase())
        {
            case StationarySync::DESTROYING: return L"1/4 清理旧碰撞；暂停时请恢复 1 倍速。";
            case StationarySync::CREATING: return L"2/4 在新位置创建碰撞，请稍候。";
            case StationarySync::PHYSICS: return L"3/4 等待物理更新，请保持 1 倍速。";
            case StationarySync::NAVIGATION: return L"4/4 等待甲板导航验证和乘员搬运，请保持运行。";
            case StationarySync::COMPLETE: return g_coverageChecked && g_coverageMissing
                ? L"仍有甲板采样点缺导航，请查看采样图并反馈。"
                : L"重建流程已结束；请实测站立和行走。";
            case StationarySync::FAILED: return L"同步未完成，已停止操作。请重载测试档。";
            default:
            {
                if (g_auto.pending()) return ou && ou->isPaused()
                    ? L"已排队：恢复运行并完成同步后搬运乘员。"
                    : L"已排队：停止移动后自动同步。";
                const std::map<TargetKey, SpatialState>::const_iterator state = g_spatial.find(TargetKey(g_target));
                return state != g_spatial.end() && state->second.dirty
                    ? L"位置已改变：承载与寻路尚待同步。"
                    : (g_auto.enabled() ? L"移动后自动同步；也可点“立即同步”。" : L"自动同步已关；移动后请点“立即同步”。");
            }
        }
    }

    void RequestPhysical(GameWorld::SysMessageEnum kind)
    {
        GameWorld::SysMessage message(kind, g_target, g_target, true, 0, NULL);
        ou->sysMessage_noDuplicates(message);
    }

    void FailSync(const char* reason)
    {
        g_trial.stop();
        StopPassengerFollow(reason);
        g_deckSeeds.clear();
        g_seedZonePending = false;
        g_auto.cancel();
        g_observingPassengers = false;
        g_sync.fail();g_origin.reset();
        g_callbacks.stop();
        Status(L"同步未完成。请重载测试档，再把结果反馈给我。", std::string("SYNC_FAILED: ") + reason);
        SetText(g_syncStatus, SyncCaption());
    }

    void UpdatePassengerFollow(float elapsed)
    {
        if(!g_follow.active()) return;
        const bool maintain=g_follow.tick(elapsed,ou->isPaused());
        g_followLogTime+=elapsed>0?(elapsed>1?1:elapsed):0;
        if(g_follow.expired()) { FailSync("passenger follow hold exceeded 90 active seconds"); return; }
        if(!maintain) return;
        Building* b=g_target.getBuilding();
        if(!b || b->isDestroyed() || SafeBuildingFaction(b)!=ou->player->getFaction() || !g_follow.matches(PositionOf(b)))
        { FailSync("passenger follow target lost or moved outside this session"); return; }
        PinPassengerFollowNow();
        PublishPassengerFollow(b);
        if(g_passengers.empty()) { StopPassengerFollow("no eligible followers remain"); return; }
        if(g_followLogTime>=1)
        {
            g_followLogTime=0;
            std::ostringstream event; event<<"FOLLOW_HOLD passengers="<<g_passengers.size()
                <<" phase="<<g_sync.phase()<<" paused="<<ou->isPaused()
                <<" deferredMovementUpdates="<<g_followIntercepts<<" positionCorrections="<<g_followCorrections;
            Record(event.str());
        }
    }

    void SyncTarget(MyGUI::WidgetPtr)
    {
        try
        {
            if (ControlsBlocked() || !Ready()) return;
            g_auto.cancel();
            Building* b = ControlledBuilding();
            if (!ValidateTarget(b)) return;
            if (!g_hooksReady || !ou->physics || !ou->navmesh || !ou->navmesh->generator)
            { Status(L"同步接口尚未就绪，本次未执行。", "SYNC_REJECTED: native subsystem unavailable."); return; }
            if (!RememberSpatialState(b))
            { Status(L"无法取得原碰撞范围，本次未执行。", "SYNC_REJECTED: invalid baseline bounds/physics."); return; }
            if (!b->isPhysical() || !ou->physics->queuesAreClearMT() || ou->navmesh->isGenerating())
            { Status(L"游戏正在更新空间数据，请恢复运行稍候再点。", "SYNC_REJECTED: physics/navigation currently busy."); return; }
            const SpatialState& state = g_spatial.find(TargetKey(g_target))->second;
            float offset, ground;
            if (!PlacementOffset(b->pos, offset, ground))
            { Status(L"目标位置的地面数据未就绪，未开始同步。", "SYNC_REJECTED: invalid destination ground/height offset."); return; }
            const float oldOffset = b->heightAboveGround;
            b->heightAboveGround = offset;
            b->notifyChange();
            g_oldBounds = state.displacedNavigation?state.previousNavigationBounds:state.bounds;
            g_syncRequestedPosition = b->pos;
            if(g_follow.active())
            {
                PublishPassengerFollow(b);
                Record("SYNC_FOLLOW_ROSTER: preserved pre-move members and verified source references.");
            }
            else
            {
                CapturePassengers(state);
                CaptureDeckCoverage(b,state);
                PublishDeckSeeds(state);
            }
            g_callbacks.begin(g_target);
            if (!g_sync.begin()) { g_callbacks.stop(); return; }
            g_syncCells.clear(); g_syncStarted=GetTickCount();
            g_syncCoverageReview.reset();g_deckNavReady=false;g_deckNavWait=g_nextDeckProbe=0;
            RequestPhysical(GameWorld::SYS_DESTROY_PHYSICAL);
            std::ostringstream event;
            event << "SYNC_BEGIN handle=" << g_target.index << ':' << g_target.serial
                << " oldCenter=" << state.bounds.mCenter << " oldHalfSize=" << state.bounds.mHalfSize
                << " originalPhysicalPosition=" << state.position << " requested=" << b->pos
                << " ground=" << ground << " oldHeightOffset=" << oldOffset << " newHeightOffset=" << offset;
            Status(L"已开始同步。请保持 1 倍速，等待下方进度结束。", event.str());
        }
        catch (const std::exception& error)
        {
            if (g_sync.busy()) FailSync(error.what());
            else ReportException(error);
        }
    }

    void ToggleAutoSync(MyGUI::WidgetPtr)
    {
        if (ControlsBlocked()) return;
        g_auto.enable(!g_auto.enabled());
        const std::map<TargetKey, SpatialState>::const_iterator state = g_spatial.find(TargetKey(g_target));
        if (g_auto.enabled() && state != g_spatial.end() && state->second.dirty) g_auto.moved();
        SetText(g_autoButton, g_auto.enabled() ? L"自动同步：开" : L"自动同步：关");
        Record(g_auto.enabled() ? "AUTO_SYNC enabled." : "AUTO_SYNC disabled; manual operation retained.");
    }

    void UpdateAutoSync(float elapsed)
    {
        if (!g_auto.pending() || ControlsBlocked()) return;
        const bool editor = ou->player->isBuildMode() ||
            (ou->player->levelEditor && ou->player->levelEditor->levelEditModeOn);
        const bool canRun = !editor && ou->physics && ou->physics->queuesAreClearMT() &&
            ou->navmesh && ou->navmesh->generator && !ou->navmesh->isGenerating();
        if (g_auto.tick(elapsed, ou->isPaused() || editor, canRun))
        {
            Record("AUTO_SYNC dispatch after movement quiet interval.");
            SyncTarget(NULL);
        }
    }

    void UpdateSync(float elapsed)
    {
        if (!g_sync.busy()) return;
        StationarySync::Observation o;
        g_callbacks.observe(o);
        // Resolve anew each frame: destroy/create may replace every scene node.
        Building* b = o.createFailed ? NULL : g_target.getBuilding();
        o.targetValid = b && !b->isDestroyed() && SafeBuildingFaction(b) == ou->player->getFaction();
        o.physicalReady = o.targetValid && b->rootNode && b->isPhysical();
        o.positionMatches = !o.targetValid || BuildingPlacement::Matches(PositionOf(b),
            Vector(g_syncRequestedPosition.x, g_syncRequestedPosition.y, g_syncRequestedPosition.z));
        o.physicsQuiet = ou->physics && ou->physics->queuesAreClearMT();
        o.navigationBusy = !ou->navmesh || !ou->navmesh->generator || ou->navmesh->isGenerating();
        o.paused = ou->isPaused();
        const StationarySync::Phase before = g_sync.phase();
        if (before == StationarySync::NAVIGATION && g_seedZonePending)
        {
            if (!o.paused && !o.navigationBusy && RequestSyncZones())
            {
                g_seedZonePending = false;
                g_deckNavReady = false;
                g_deckNavWait = g_nextDeckProbe = 0;
            }
            // Include both the queued follow-up and its dispatch frame in the
            // navigation wait; a momentary empty queue must not finish the flow.
            o.navigationBusy = true;
        }
        if (before == StationarySync::NAVIGATION && (!g_passengers.empty() || !g_coverageLocal.empty()))
        {
            const float activeTime = o.paused || elapsed < 0 ? 0 : elapsed;
            g_deckNavWait += activeTime;
            g_nextDeckProbe += activeTime;
            if(o.navigationBusy || !o.physicsQuiet || !o.physicalReady || o.paused)
            { g_syncCoverageReview.reset();g_deckNavReady=false; }
            else if (g_nextDeckProbe >= 0.25f)
            {
                g_nextDeckProbe = 0;
                g_deckNavReady = true;
                for (size_t i = 0; i < g_passengers.size(); ++i)
                {
                    const Vector& p = g_passengers[i].destination;
                    if (!ProbeNavigation(Ogre::Vector3(static_cast<float>(p.x),static_cast<float>(p.y),static_cast<float>(p.z))).accepted)
                    { g_deckNavReady = false; break; }
                }
                std::vector<size_t> missing;
                InspectDeckCoverage(b,&missing);
                if(!missing.empty())
                {
                    bool drained=!g_seedZonePending && !g_syncCells.empty() && ou->zoneMgr && OwnVehicle(b);
                    for(size_t i=0;drained && i<g_syncCells.size();++i)
                    {
                        ZoneMap* zone=ou->zoneMgr->getZoneMap(g_syncCells[i].x,g_syncCells[i].z);
                        drained=zone && zone->isLoadedMT() && !ou->navmesh->generator->hasJob(zone);
                    }
                    g_deckNavReady=g_syncCoverageReview.sample(g_coverageLocal.size(),missing,drained,
                        g_deckNavReady,!g_passengers.empty());
                    if(g_deckNavReady && g_syncCoverageReview.repeats==3)
                    {
                        std::ostringstream ok;ok<<"SYNC_COVERAGE_STABLE passengers="<<g_passengers.size()
                            <<" missing="<<missing.size()<<" elapsed="<<g_deckNavWait;
                        Record(ok.str());
                    }
                }
                else g_syncCoverageReview.reset();
            }
            // Allow queued native generation/application to catch up before the
            // final query. Missing surfaces remain a reported failure to carry,
            // never an excuse to repeatedly teleport a character into empty space.
            if (!g_deckNavReady && g_deckNavWait < 5) o.navigationBusy = true;
        }
        const StationarySync::Action action = g_sync.tick(o, elapsed);
        if (g_sync.phase() == StationarySync::FAILED)
        {
            if (o.created && o.physicalReady && !o.positionMatches)
            {
                std::ostringstream event;
                event << "SYNC_POSITION_MISMATCH requested=" << g_syncRequestedPosition << " actual=" << b->pos;
                Record(event.str());
                FailSync("native reconstruction changed requested position; navigation was not accepted as synchronized");
                SetText(g_status, L"重建后的位置被改变，未完成同步。请重载测试档。");
            }
            else FailSync(o.createFailed ? "native creation failed" : (!o.targetValid ? "target unavailable" : "phase timeout"));
            return;
        }
        if (action == StationarySync::REQUEST_CREATE)
        {
            // Teardown is complete. Prepare native placement data before creating
            // any new colliders, rather than forcing the visual position afterwards.
            float offset, ground;
            if (!PlacementOffset(g_syncRequestedPosition, offset, ground))
            { FailSync("destination ground unavailable before native creation"); return; }
            b->pos = g_syncRequestedPosition;
            b->heightAboveGround = offset;
            RequestPhysical(GameWorld::SYS_CREATE_PHYSICAL);
            Record("SYNC_DESTROY_ACK: physical teardown observed; queued native creation.");
        }
        else if (action == StationarySync::REQUEST_NAVIGATION)
        {
            if (!b || !o.physicalReady || !ou->navmesh || !ou->navmesh->generator)
            { FailSync("subsystem/target lost before navigation request"); return; }
            const SpatialState& old = g_spatial.find(TargetKey(g_target))->second;
            g_newBounds = old.bounds;
            g_newBounds.mCenter += b->pos - old.position;
            if (!ValidBounds(g_newBounds)) { FailSync("invalid destination bounds"); return; }
            const Ogre::Aabb cachedBounds = b->getAABB();
            b->recalculateWorldAABB();
            const Ogre::Aabb refreshedBounds = b->getAABB();
            // Geometry may still be finishing its render update. Do not replace
            // the translated endpoint with a finite but stale world-space box.
            if (ValidBounds(refreshedBounds) &&
                (refreshedBounds.mCenter - g_newBounds.mCenter).squaredLength() < 1.0f)
                g_newBounds = refreshedBounds;
            b->updateUsageNodes();
            // Regenerate both endpoints. Do not request one enormous region across
            // the whole travel path or guess the ordering of independent nav queues.
            g_seedZonePending = g_seedHooksReady && (!g_passengers.empty() || !g_coverageLocal.empty());
            // Full-zone rebuild already replaces both old and new geometry.
            // Deduplicate endpoint cells before dispatch, instead of generating
            // four cropped jobs and then regenerating the same zones again.
            if(g_seedZonePending && NativePlatformMotion::ready && ou->zoneMgr)
            {
                const Ogre::Vector3 oldMin=g_oldBounds.mCenter-g_oldBounds.mHalfSize,oldMax=g_oldBounds.mCenter+g_oldBounds.mHalfSize;
                const Ogre::Vector3 newMin=g_newBounds.mCenter-g_newBounds.mHalfSize,newMax=g_newBounds.mCenter+g_newBounds.mHalfSize;
                NavMesh* nav=ou->navmesh;
                if(!NavigationRebuild::Append(g_syncCells,Vector(oldMin.x,oldMin.y,oldMin.z),Vector(oldMax.x,oldMax.y,oldMax.z),nav->worldX,nav->worldY,nav->cellSize) ||
                    !NavigationRebuild::Append(g_syncCells,Vector(newMin.x,newMin.y,newMin.z),Vector(newMax.x,newMax.y,newMax.z),nav->worldX,nav->worldY,nav->cellSize))
                    g_syncCells.clear();
                for(size_t i=0;i<g_syncCells.size();++i)
                {
                    ZoneMap* zone=ou->zoneMgr->getZoneMap(g_syncCells[i].x,g_syncCells[i].z);
                    if(!zone || !zone->isLoadedMT()) { g_syncCells.clear(); break; }
                }
            }
            if(g_syncCells.empty())
            { ou->navmesh->generate(g_oldBounds); ou->navmesh->generate(g_newBounds); }
            if (b->myInterior) ou->navmesh->generate(g_target);
            const Ogre::Aabb observed = b->getAABB();
            std::ostringstream event;
            event << "SYNC_CREATE_ACK/NAV_REQUESTED actualPosition=" << b->pos
                << " requested=" << g_syncRequestedPosition << " newCenter=" << g_newBounds.mCenter
                << " observedCenter=" << observed.mCenter << " cachedCenter=" << cachedBounds.mCenter
                << " refreshedHalfSize=" << refreshedBounds.mHalfSize << " interior=" << (b->myInterior != NULL)
                <<" batchedZones="<<g_syncCells.size()<<" elapsedMs="<<static_cast<DWORD>(GetTickCount()-g_syncStarted);
            Record(event.str());
            // Position is checked before advancing here. Never force the visual
            // transform back after creation: that would desynchronize colliders.
        }
        if (before != g_sync.phase())
        {
            std::ostringstream event;
            event << "SYNC_PHASE " << before << " -> " << g_sync.phase()
                << " destroyed=" << o.destroyed << " created=" << o.created
                << " physical=" << o.physicalReady << " physicsQuiet=" << o.physicsQuiet;
            Record(event.str());
        }
        SetText(g_syncStatus, SyncCaption());
        if (g_sync.phase() == StationarySync::COMPLETE)
        {
            SpatialState& state = g_spatial.find(TargetKey(g_target))->second;
            state.bounds = g_newBounds;
            state.position = b->pos;
            state.dirty = false;
            state.displacedNavigation=false;g_origin.reset();
            g_callbacks.stop();
            b->recalculateWorldAABB();
            std::ostringstream boundsEvent;
            boundsEvent << "SYNC_BOUNDS_FINAL center=" << b->getAABB().mCenter
                << " halfSize=" << b->getAABB().mHalfSize << " navEndpoint=" << g_newBounds.mCenter
                <<" elapsedMs="<<static_cast<DWORD>(GetTickCount()-g_syncStarted)<<" batchedZones="<<g_syncCells.size();
            Record(boundsEvent.str());
            InspectDeckCoverage(b);
            std::ostringstream coverageEvent; coverageEvent<<"DECK_COVERAGE_RESULT samples="<<g_coverageLocal.size()
                <<" checked="<<g_coverageChecked<<" missing="<<g_coverageMissing; Record(coverageEvent.str());
            TransferPassengers();
            if(g_follow.active() && !g_navigationMissing) ResumeFollowingOrders();
            StopPassengerFollow(g_navigationMissing?"sync finished without verified navigation":"verified deck bound; native locomotion resumed",!g_navigationMissing);
            if (g_navigationMissing)
                Status(L"目标甲板导航未确认，已记录诊断；相应乘员未搬运。", "SYNC_IDLE_MISSING_DECK_NAV: reconstruction finished but target surface was not verified.");
            else if(g_coverageChecked && g_coverageMissing)
                Status(L"乘员交接完成，但部分甲板采样点仍缺导航，请查看采样图。","SYNC_IDLE_INCOMPLETE_COVERAGE: passenger positions do not establish whole-deck traversability");
            else
                Status(L"同步流程结束。现在可以测试人物行走。", "SYNC_IDLE_OBSERVED: requests submitted; traversability NOT yet verified.");
        }
    }

    DeckSave::Identity SaveIdentity(const hand& h)
    {
        DeckSave::Identity id;
        id.type=h.type; id.container=h.container; id.containerSerial=h.containerSerial;
        id.index=h.index; id.serial=h.serial; return id;
    }

    hand SavedHandle(const DeckSave::Identity& id)
    { return hand(id.index,id.serial,static_cast<itemType>(id.type),id.container,id.containerSerial); }

    std::string TemplateID(RootObject* object)
    { GameData* data=object?object->getGameData():NULL; return data?data->stringID:std::string(); }

    void AddSavedSeed(DeckSave::Snapshot& snapshot,const Ogre::Vector3& world)
    {
        const Vector local=Vector(world.x,world.y,world.z)-snapshot.position;
        for(size_t i=0;i<snapshot.seeds.size();++i)
        { const Vector delta=local-snapshot.seeds[i]; if(delta.dot(delta)<0.0625) return; }
        if(snapshot.seeds.size()<32) snapshot.seeds.push_back(local);
    }

    std::string g_saveCaptureReason;
    DeckSave::Snapshot EmptyDeckSave(const char* reason)
    {
        g_saveCaptureReason=reason; Record(std::string("DECK_SAVE_CAPTURE_EMPTY reason=")+reason);
        return DeckSave::Snapshot();
    }

    bool CaptureChildRecord(Building* b,Building* cb,const Ogre::Quaternion& invHost,
        const std::string& cuid,const std::string& ctmpl,DeckSave::BuildingRecord& rec)
    {
        rec.identity=SaveIdentity(cb->getHandle());
        rec.instanceID=cuid; rec.templateID=ctmpl;
        const Ogre::Vector3 relPos=invHost*(cb->pos-b->pos);
        rec.localPosition=Vector(relPos.x,relPos.y,relPos.z);
        Ogre::Quaternion relRot=invHost*cb->getOrientation(); relRot.normalise();
        rec.lw=relRot.w; rec.lx=relRot.x; rec.ly=relRot.y; rec.lz=relRot.z;
        ZoneMap* home=ou->zoneMgr?ou->zoneMgr->getZoneMapFromBuildingHandle(cb->getHandle()):NULL;
        rec.homeX=home?home->coordinates.x:-1; rec.homeZ=home?home->coordinates.y:-1;
        return DeckSave::BuildingRecordValid(rec);
    }

    DeckSave::Snapshot CaptureDeckSave()
    {
        // A save made while recovery is waiting must retain the original deck
        // references, while refreshing bound platform/child handles to the live zone.
        if(g_loadRecoveryPending)
        {
            DeckSave::Snapshot out=g_loadSnapshot;
            if(g_loadRecoveryBound)
            {
                Building* livePlat=g_target.getBuilding();
                if(OwnVehicle(livePlat))
                {
                    out.platform=SaveIdentity(livePlat->getHandle());
                    if(ou && ou->zoneMgr)
                    {
                        ZoneMap* home=ou->zoneMgr->getZoneMapFromBuildingHandle(livePlat->getHandle());
                        if(home) { out.homeX=home->coordinates.x; out.homeZ=home->coordinates.y; }
                    }
                    std::map<std::pair<std::string,std::string>,Building*> liveByKey;
                    std::vector<Building*> liveChildren;
                    CollectDeckChildBuildings(livePlat,reinterpret_cast<intptr_t>(GetModuleHandleW(NULL)),liveChildren);
                    for(size_t ci=0;ci<liveChildren.size();++ci)
                    {
                        Building* cb=liveChildren[ci];
                        if(!cb || cb->isDestroyed()) continue;
                        const std::string cuid=VehicleUID(cb),ctmpl=TemplateID(cb);
                        if(!cuid.empty() && !ctmpl.empty()) liveByKey[std::make_pair(cuid,ctmpl)]=cb;
                    }
                    const std::map<std::string,std::vector<hand> >::const_iterator childIt=g_deckChildHandles.find(out.instanceID);
                    if(childIt!=g_deckChildHandles.end())
                    {
                        for(size_t ci=0;ci<childIt->second.size();++ci)
                        {
                            Building* cb=childIt->second[ci].getBuilding();
                            if(!cb || cb->isDestroyed()) continue;
                            const std::string cuid=VehicleUID(cb),ctmpl=TemplateID(cb);
                            if(!cuid.empty() && !ctmpl.empty()) liveByKey[std::make_pair(cuid,ctmpl)]=cb;
                        }
                    }
                    for(size_t bi=0;bi<out.buildings.size();++bi)
                    {
                        DeckSave::BuildingRecord& rec=out.buildings[bi];
                        const std::map<std::pair<std::string,std::string>,Building*>::const_iterator found=liveByKey.find(std::make_pair(rec.instanceID,rec.templateID));
                        Building* cb=(found!=liveByKey.end())?found->second:NULL;
                        if(cb && !cb->isDestroyed() && VehicleUID(cb)==rec.instanceID && TemplateID(cb)==rec.templateID)
                        {
                            rec.identity=SaveIdentity(cb->getHandle());
                            if(ou && ou->zoneMgr)
                            {
                                ZoneMap* home=ou->zoneMgr->getZoneMapFromBuildingHandle(cb->getHandle());
                                if(home) { rec.homeX=home->coordinates.x; rec.homeZ=home->coordinates.y; }
                            }
                        }
                    }
                }
            }
            g_saveCaptureReason="load_recovery_snapshot";
            return out;
        }
        DeckSave::Snapshot s;
        if(!InGame()) return EmptyDeckSave("not_in_game");
        if(!g_session.active()) return EmptyDeckSave("no_locked_platform");
        if(g_sync.phase()==StationarySync::FAILED || !g_seedHooksReady) return EmptyDeckSave("sync_failed_or_seed_interface_unavailable");
        Building* b=ControlledBuilding();
        if(!b) return EmptyDeckSave("platform_unavailable");
        const bool protectedMove=g_follow.active() && g_follow.matches(PositionOf(b)) && !g_followers.empty();
        if((!b->isPhysical() || g_sync.busy()) && !protectedMove) return EmptyDeckSave("unprotected_sync_or_collision_not_ready");
        const std::map<TargetKey,SpatialState>::const_iterator state=g_spatial.find(TargetKey(g_target));
        boost::shared_ptr<NativeDeckCharacter::Context> privateDeck=NativeDeckCharacter::registry.get();
        if(state==g_spatial.end() || (state->second.dirty && !(privateDeck && privateDeck->shifts) && !protectedMove))
            return EmptyDeckSave("unsynchronized_platform_without_verified_passenger_hold");
        const std::string liveKey=VehicleUID(b);
        if(liveKey.empty()) return EmptyDeckSave("platform_identity_missing");
        if(OwnVehicle(b))
        {
            ZoneMap* home=ou->zoneMgr?ou->zoneMgr->getZoneMapFromBuildingHandle(b->getHandle()):NULL;
            if(home) { s.homeX=home->coordinates.x; s.homeZ=home->coordinates.y; }
            TrackShipTown(b,PlayerShipTown(b),true);
        }
        s.platform=SaveIdentity(g_target); s.instanceID=liveKey; s.templateID=TemplateID(b); s.position=PositionOf(b);
        const Ogre::Quaternion q=b->getOrientation(); s.w=q.w; s.x=q.x; s.y=q.y; s.z=q.z;
        const std::vector<hand> candidates=LoadedPlayerCharacters();
        size_t reconciled=0,unresolved=0;
        for(size_t i=0;i<candidates.size() && s.people.size()<8192;++i)
        {
            Character* c=candidates[i].getCharacter(); CharMovement* m=c?c->getMovement():NULL;
            if(!m || !FollowEligible(c)) continue;
            HoldPosition hold;
            const bool held=protectedMove && g_followRegistry.get(candidates[i],hold) &&
                BuildingPlacement::Matches(hold.platform,s.position);
            if(protectedMove && !held) continue;
            const physHit trace=m->getLastGroundTraceResultMT();
            const bool support=IsDeckHostOrChild(b,m->isStandingOnSomething()) ||
                (trace.hit && !trace._traceWasAborted && IsDeckHostOrChild(b,trace.hitObject));
            if(!held && !PassengerTransfer::Eligible(true,support,c->isDead(),c->isBeingCarried(),c->isRagdoll())) continue;
            const Ogre::Vector3 position=held?Ogre::Vector3(static_cast<float>(hold.destination.x),static_cast<float>(hold.destination.y),static_cast<float>(hold.destination.z)):m->getPosition();
            NavigationProbe nav;
            if(held)
            {
                // Source references were verified before movement. Global
                // navigation is stale while rebuilding and cannot validate Y.
                for(size_t j=0;j<g_followers.size();++j)
                    if(g_followers[j].active && TargetKey(g_followers[j].passenger.character)==TargetKey(candidates[i]))
                    {
                        Vector seed;
                        if(g_follow.destination(g_followers[j].sourceNavigation,seed))
                        { nav.accepted=true; nav.nearest=Ogre::Vector3(static_cast<float>(seed.x),static_cast<float>(seed.y),static_cast<float>(seed.z)); }
                        break;
                    }
            }
            else nav=ProbeNavigation(position);
            const DeckContext privateMember=NativeDeckCharacter::registry.forCharacter(m->havokCharacter);
            if(!held && privateMember)
            {
                NativeDeckCharacter::Guard lock(privateMember->mutex); Vector hit;
                nav.accepted=DeckCharacterSupported(c,b) && SupportedPassengerFace(privateMember,b,m,position,hit,nav.key);
                if(nav.accepted) nav.nearest=Ogre::Vector3(static_cast<float>(hit.x),static_cast<float>(hit.y),static_cast<float>(hit.z));
            }
            Vector foot(position.x,position.y,position.z);
            // A private navigation mesh can intentionally be absent from the
            // public world. Reconcile physically present workers even when
            // the initial admission scan did not put them in the registry.
            if(!held && (!nav.accepted || fabs(nav.nearest.y-foot.y)>2))
            {
                Vector verified;
                bool ok=false;
                if(privateDeck)
                {
                    NativeDeckCharacter::Guard lock(privateDeck->mutex);
                    ok=InteriorCrewFloor(privateDeck,b,m,foot,verified);
                }
                else ok=InteriorCrewFloor(privateDeck,b,m,foot,verified);
                if(ok)
                {
                    nav.nearest=Ogre::Vector3(static_cast<float>(verified.x),static_cast<float>(verified.y),
                        static_cast<float>(verified.z));
                    nav.accepted=true;++reconciled;
                }
            }
            if(!nav.accepted || fabs(foot.y-position.y)>2)
            {
                std::ostringstream ev;ev<<"DECK_SAVE_CREW_FLOOR character="<<candidates[i].index<<':'<<candidates[i].serial
                    <<" enrolled="<<(privateMember.get()!=NULL)<<" verified="<<nav.accepted
                    <<" currentY="<<position.y<<" footY="<<foot.y;Record(ev.str());
            }
            if(!nav.accepted) { ++unresolved;continue; }
            DeckSave::Person person; person.identity=SaveIdentity(candidates[i]); person.templateID=TemplateID(c);
            person.localPosition=foot-s.position; person.floor=held?hold.floor:m->getCurrentFloor();
            s.people.push_back(person); AddSavedSeed(s,nav.nearest);
        }
        if(privateDeck)
        {
            NativeDeckCharacter::Guard lock(privateDeck->mutex);
            for(size_t i=0;i<g_coverageLocal.size();++i)
            {
                const Vector world=s.position+g_coverageLocal[i]; Vector hit;
                if(privateDeck->deck.closest(world,hit)!=~0U && DeckCharacterPolicy::OnSurface(world,hit))
                    AddSavedSeed(s,Ogre::Vector3(static_cast<float>(hit.x),static_cast<float>(hit.y),static_cast<float>(hit.z)));
            }
        }
        // Keep known walkable references even when everyone has disembarked.
        std::vector<Vector> seeds; TargetKey seedTarget;
        if(g_deckSeeds.snapshot(seeds,&seedTarget) && seedTarget==TargetKey(g_target))
            for(size_t i=0;i<seeds.size();++i)
            {
                if(protectedMove)
                { AddSavedSeed(s,Ogre::Vector3(static_cast<float>(seeds[i].x),static_cast<float>(seeds[i].y),static_cast<float>(seeds[i].z))); continue; }
                const NavigationProbe nav=ProbeNavigation(Ogre::Vector3(static_cast<float>(seeds[i].x),static_cast<float>(seeds[i].y),static_cast<float>(seeds[i].z)));
                if(nav.accepted) AddSavedSeed(s,nav.nearest);
            }
        s.present=!s.seeds.empty();
        if(s.present)
        {
            s.remote=RemoteFor(s.instanceID);
            std::vector<Building*> savedChildren;
            CollectDeckChildBuildings(b,reinterpret_cast<intptr_t>(GetModuleHandleW(NULL)),savedChildren);
            const Ogre::Quaternion invHost=b->getOrientation().Inverse();
            DeckSave::BuildingIndex savedIndex;
            for(size_t ci=0;ci<savedChildren.size() && s.buildings.size()<16384;++ci)
            {
                Building* cb=savedChildren[ci];
                if(!cb || cb->isDestroyed() || IsDuplicateVehicleClone(b,cb)) continue;
                const std::string cuid=VehicleUID(cb),ctmpl=TemplateID(cb);
                if(cuid.empty() || ctmpl.empty()) continue;
                DeckSave::BuildingRecord rec;
                if(!CaptureChildRecord(b,cb,invHost,cuid,ctmpl,rec)) continue;
                if(savedIndex.add(rec)) s.buildings.push_back(rec);
                if(cb->getBuildingClass()==BCTYPE_TURRET) ReportDeckGunPose(b,cb,"save");
            }
        }
        // Run the same strict validation used on load before publishing a file.
        DeckSave::Snapshot checked;
        if(!DeckSave::Decode(DeckSave::Encode(s),checked)) return EmptyDeckSave("snapshot_validation_failed");
        if(!s.present) return EmptyDeckSave("no_verified_deck_reference_points");
        g_saveCaptureReason=protectedMove?"verified_hold_destinations":(privateDeck?"private_deck":"ordinary_deck");
        std::ostringstream audit;audit<<"DECK_SAVE_CREW_AUDIT saved="<<s.people.size()
            <<" enrolled="<<NativeDeckCharacter::registry.count()<<" reconciled="<<reconciled<<" unresolved="<<unresolved;
        Record(audit.str());
        Record(std::string("DECK_SAVE_CAPTURE source=")+g_saveCaptureReason);
        return s;
    }

    const char* const DECK_SAVE_FILE="floating-base-movement-lab.state";
    std::wstring NativeSavePath(const std::string& path)
    {
        if(path.empty() || path.find('\0')!=std::string::npos) return std::wstring();
        UINT codepage=CP_UTF8;
        int count=MultiByteToWideChar(codepage,MB_ERR_INVALID_CHARS,path.c_str(),-1,NULL,0);
        if(!count) { codepage=CP_ACP; count=MultiByteToWideChar(codepage,0,path.c_str(),-1,NULL,0); }
        if(!count) return std::wstring();
        std::vector<wchar_t> buffer(count);
        if(!MultiByteToWideChar(codepage,0,path.c_str(),-1,&buffer[0],count)) return std::wstring();
        return std::wstring(&buffer[0]);
    }

    bool WriteDeckBytes(const char* name,const std::string& bytes)
    {
        SaveFileSystem* fs=SaveFileSystem::getSingleton();
        if(!fs) return false;
        // Register through Kenshi's own copy-on-write filesystem before native
        // saveGame queues its copies. Direct writes into slot folders would race
        // its asynchronous save worker and break autosave slot isolation.
        const std::wstring path=NativeSavePath(fs->writeFile(name));
        if(path.empty()) return false;
        const std::wstring temporary=path+L".writing";
        HANDLE file=CreateFileW(temporary.c_str(),GENERIC_WRITE,0,NULL,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,NULL);
        if(file==INVALID_HANDLE_VALUE) return false;
        DWORD written=0;
        const bool ok=WriteFile(file,bytes.data(),static_cast<DWORD>(bytes.size()),&written,NULL)!=FALSE && written==bytes.size() && FlushFileBuffers(file)!=FALSE;
        CloseHandle(file);
        if(ok && MoveFileExW(temporary.c_str(),path.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)) return true;
        DeleteFileW(temporary.c_str()); return false;
    }

    bool WriteDeckSave(const DeckSave::Snapshot& snapshot)
    { return DeckSave::CanPublish(snapshot) && WriteDeckBytes(DECK_SAVE_FILE,DeckSave::Encode(snapshot)); }

    bool ReadDeckBytes(const std::wstring& path,std::string& bytes,std::string& reason)
    {
        if(path.empty()) { reason="metadata_path_invalid"; return false; }
        HANDLE file=CreateFileW(path.c_str(),GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,NULL);
        if(file==INVALID_HANDLE_VALUE) { reason="metadata_open_failed"; return false; }
        const DWORD length=GetFileSize(file,NULL);
        if(length==INVALID_FILE_SIZE || length>2097152) { CloseHandle(file); reason="metadata_size_invalid"; return false; }
        bytes.assign(length,'\0'); DWORD read=0;
        const bool ok=length && ReadFile(file,&bytes[0],length,&read,NULL)!=FALSE && read==length;
        CloseHandle(file);
        if(!ok) { reason="metadata_read_failed"; return false; }
        return true;
    }

    bool ReadDeckFile(const std::wstring& path,DeckSave::Snapshot& snapshot,std::string& reason)
    {
        std::string bytes;
        if(!ReadDeckBytes(path,bytes,reason)) return false;
        if(!DeckSave::Decode(bytes,snapshot)) { reason="metadata_decode_failed"; return false; }
        reason=snapshot.present?"record_available":"empty_record"; return true;
    }

    bool ReadDeckSave(DeckSave::Snapshot& snapshot,std::string& reason)
    {
        SaveFileSystem* fs=SaveFileSystem::getSingleton();
        if(!fs) { reason="save_filesystem_unavailable"; return false; }
        if(!fs->fileExists(DECK_SAVE_FILE)) { reason="metadata_file_missing"; return false; }
        return ReadDeckFile(NativeSavePath(fs->readFile(DECK_SAVE_FILE)),snapshot,reason);
    }

    // A building factory callback can run inside native loading. Do not
    // re-enter SaveFileSystem there. Only prefetch a named local slot when
    // the caller supplied an absolute directory. Re-read after native return.
    std::wstring g_deckSourceFolder,g_deckLossNotice;
    bool g_deckSourceCopied=false;
    size_t g_loadMissingBuildingsCount=0;
    bool PrefetchDeckRooms(const std::string& location,const std::string& name,DeckSave::Snapshot& snapshot,std::wstring& sourceFolder)
    {
        std::wstring folder=NativeSavePath(location),slot=NativeSavePath(name);
        if(folder.size()<3 || folder[1]!=L':' || (folder[2]!=L'\\' && folder[2]!=L'/') ||
            slot.empty() || slot==L"." || slot==L".." || slot.find_first_of(L"/\\:")!=std::wstring::npos) return false;
        while(folder.size()>2 && (folder[folder.size()-1]==L'\\' || folder[folder.size()-1]==L'/')) folder.resize(folder.size()-1);
        const size_t sep=folder.find_last_of(L"/\\");
        if(sep==std::wstring::npos || folder.substr(sep+1)!=slot) folder+=L"/"+slot;
        if(GetFileAttributesW((folder+L"/quick.save").c_str())==INVALID_FILE_ATTRIBUTES) return false;
        std::string reason;
        if(!ReadDeckFile(folder+L"/"+NativeSavePath(DECK_SAVE_FILE),snapshot,reason) || !snapshot.present) return false;
        sourceFolder=folder;
        return true;
    }

#include "DeckZoneSaveRuntime.inc"
#include "DeckRoomLoadRuntime.inc"
    void PrepareEarlyLightHeight(Building* b)
    {
        if(!g_roomLoad.active() || !b || (b->classType!=BCTYPE_LIGHT && b->classType!=BCTYPE_TURRET) ||
            b->imADoor || !b->getMountedBuilding().isNull() || !b->isInsideBuilding.isNull()) return;
        DeckRoomLoad::EarlyLight e;
        if(!g_roomLoad.earlyLight(reinterpret_cast<uintptr_t>(&b->getMountedBuilding()),e) ||
           TemplateID(b)!=e.model || !e.world.finite()) return;
        const double dx=b->pos.x-e.world.x,dz=b->pos.z-e.world.z;
        if(!_finite(dx) || !_finite(dz) || dx*dx+dz*dz>0.25) return;
        const float ground=UtilityT::getTerrainWithWaterHeight(b->pos.x,b->pos.z);
        float offset=0;
        if(!DeckLoadIdentity::LightOffset(e.world.y,ground,offset)) return;
        const float old=b->heightAboveGround;
        b->heightAboveGround=offset;
        std::ostringstream ev;ev<<"DECK_LIGHT_HEIGHT uid="<<e.uid<<" savedY="<<e.world.y
            <<" ground="<<ground<<" oldOffset="<<old<<" interim="<<offset;
        Record(ev.str());
    }
    std::string g_deckSourceMetadata;
    // No writes or filesystem callbacks during factory creation. Only inspect
    // cells explicitly listed by quick.save and identified by saved handles.
    void ReadDeckIdentityEvidence(const std::wstring& folder,DeckSave::Snapshot& s,DeckLoadIdentity::Links& links)
    {
        if(s.buildings.empty()) return;
        size_t budget=134217728;
        std::string bytes;
        if(!ReadZoneBytes(folder+L"/quick.save",bytes,budget)) return;
        const DeckZoneSave::ZoneIndex listed=DeckZoneSave::ReadIndex(bytes);
        const std::set<unsigned int> cells=DeckImport::Cells(s);
        DeckLoadIdentity::Index index;
        for(std::set<unsigned int>::const_iterator it=cells.begin();it!=cells.end();++it)
        {
            if(!*it || *it>4096 || !listed.cells.count(*it)) continue;
            std::wostringstream path;path<<folder<<L"/zone/zone."<<(*it-1)%64<<L"."<<(*it-1)/64<<L".zone";
            if(!ReadZoneBytes(path.str(),bytes,budget)) continue;
            index.read(bytes,*it);
        }
        DeckSave::Snapshot trial=s;
        DeckLoadIdentity::Links verified;
        const size_t fixed=index.resolve(trial,verified);
        DeckSave::Snapshot checked;
        if(!DeckSave::Decode(DeckSave::Encode(trial),checked)) return;
        for(size_t j=0;j<s.buildings.size();++j)
            if(s.buildings[j].instanceID!=trial.buildings[j].instanceID)
                Record("DECK_LOAD_REKEY old="+s.buildings[j].instanceID+" native="+trial.buildings[j].instanceID+
                    " template="+trial.buildings[j].templateID);
        s.buildings.swap(trial.buildings);links.swap(verified);
        std::ostringstream ev;ev<<"DECK_LOAD_EVIDENCE rekeyed="<<fixed<<" crossZone="<<links.size();
        Record(ev.str());
    }

    int (*g_saveGameOriginal)(SaveManager*,const std::string&,const std::string&)=NULL;
    int (*g_loadGameOriginal)(SaveManager*,const std::string&,const std::string&)=NULL;
    int (*g_importGameOriginal)(SaveManager*,const std::string&,const std::string&,int)=NULL;

    void AuditImportedDeck(const DeckSave::Snapshot& s)
    {
        SaveFileSystem* fs=SaveFileSystem::getSingleton();
        if(!fs) return;
        const std::set<unsigned int> cells=DeckImport::Cells(s);
        DeckLoadIdentity::Index index;
        size_t budget=134217728,read=0;
        for(std::set<unsigned int>::const_iterator i=cells.begin();i!=cells.end();++i)
        {
            if(!*i || *i>4096) continue;
            std::ostringstream key;key<<"zone/zone."<<(*i-1)%64<<'.'<<(*i-1)/64<<".zone";
            std::string bytes;
            if(!fs->fileExists(key.str()) || !ReadZoneBytes(NativeSavePath(fs->readFile(key.str())),bytes,budget)) continue;
            index.read(bytes,*i);
            ++read;
        }
        const DeckImport::Audit audit(s,index);
        std::ostringstream ev;ev<<"DECK_IMPORT_ZONES read="<<read<<" expected="<<cells.size()
            <<" platform="<<audit.platform<<" buildings="<<audit.children<<" total="<<s.buildings.size();
        Record(ev.str());
    }

    bool BackupLoadedDeck()
    {
        if(g_deckSourceCopied) return true;
        if(g_deckSourceFolder.empty() || !EnsureLogPath()) return false;
        DeckSave::Snapshot original;
        std::string why;
        if(!ReadDeckFile(g_deckSourceFolder+L"/"+NativeSavePath(DECK_SAVE_FILE),original,why) ||
           !original.present || DeckSave::Encode(original)!=g_deckSourceMetadata) return false;
        const std::wstring logPath=g_logFilePath;
        const std::wstring root=logPath.substr(0,logPath.find_last_of(L"\\/")+1)+L"deck-recovery";
        std::wstring id;
        size_t files=0;
        if(!DeckRecoveryCopy::Save(g_deckSourceFolder,root,id,files)) return false;
        g_deckSourceCopied=true;
        g_diagBackupFolder=L"deck-recovery/"+id;
        std::ostringstream ev;
        ev<<"DECK_RECOVERY_COPY folder=deck-recovery/"<<std::string(id.begin(),id.end())
          <<" files="<<files<<" buildings="<<original.buildings.size();
        Record(ev.str());
        return true;
    }

    void ProtectLoadedDeck()
    {
        try { if(BackupLoadedDeck()) return; } catch(...) {}
        Record("DECK_RECOVERY_COPY_FAILED original slot unavailable, changed, or could not be copied");
    }

    int SaveGameHook(SaveManager* self,const std::string& location,const std::string& name)
    {
        if((g_loadRecoveryPending || g_loadMissingBuildingsCount) && !g_loadSnapshot.buildings.empty() && !g_deckSourceCopied)
            ProtectLoadedDeck();
        PublishDeckCargo(g_target.getBuilding());
        CancelGangway(true);
        DeckSave::Snapshot liveSnapshot;
        Building* docked=g_target.getBuilding();
        const std::string moored=OwnVehicle(docked) && CurrentMooring(docked) &&
            TemplateID(docked)=="100005-FloatingBaseMovementLab.mod"?VehicleUID(docked):g_savedMooringUID;
        if(!g_loadRecoveryPending) { RememberDrive(docked); if(OwnVehicle(docked) && docked->isPhysical()) RefreshDeckChildrenPlacementOffsets(docked); }
        if(DeckCharacterActive()) { FinishFreeFlight("before save"); liveSnapshot=CaptureDeckSave(); }
        FlushDeferredFlightPhysics(docked,"before_save");
        PauseHelmForSave();
        StopDeckCharacter("before save; private face keys are runtime only",true);
        g_vehicleControl.leave();
        if(!HelmRecovering()) { g_cameraAnchor=g_cameraFollow=g_cameraAutoRear=false;g_cameraRequest=0; }
        ResetGroundSurvey();
        g_vehicleSelection.resume();g_independent.cancel();
        bool prepared=false; size_t savedPeople=0; bool present=false;
        try
        {
            if(!liveSnapshot.present) liveSnapshot=CaptureDeckSave();
            if(liveSnapshot.present && !g_loadRecoveryPending)
            {
                liveSnapshot.moored=!moored.empty() && moored==liveSnapshot.instanceID;
                liveSnapshot.moorAGL=g_preferredMoorAGL; liveSnapshot.hasMoorAGL=true;
                CaptureStation(liveSnapshot);
                if(!g_driveMemoryUID.empty() && liveSnapshot.instanceID==g_driveMemoryUID && g_driveMemory.valid())
                { liveSnapshot.drive=g_driveMemory;liveSnapshot.hasDrive=true; }
            }
            // The first native save assigns the ID between this point and
            // CommitShipHook. Stage an empty record so stale metadata cannot leak.
            if(DeckSave::LiveHull(liveSnapshot.instanceID)) ResolveLiveHull(liveSnapshot);
            const DeckSave::Snapshot& snapshot=liveSnapshot;
            const DeckSave::Snapshot empty;
            const bool waitForID=DeckSave::LiveHull(snapshot.instanceID);
            if(!WriteDeckSave(waitForID?empty:snapshot))
            {
                // Never let an older metadata record silently travel with a new
                // save if creating the replacement failed.
                SaveFileSystem* fs=SaveFileSystem::getSingleton(); if(fs) fs->deleteFile(DECK_SAVE_FILE);
                Record("DECK_SAVE_FAILED: metadata write failed; native save continues without passenger recovery.");
                SetText(g_status,L"本次平台恢复记录保存失败，请把日志反馈给我。");
            }
            else
            {
                prepared=true; savedPeople=snapshot.people.size(); present=snapshot.present;
                try { WriteDeckCargo(docked,waitForID?empty:snapshot); } catch(...) { Record("DECK_CARGO_SAVE unavailable=1"); }
                std::ostringstream event; event<<"DECK_SAVE_PREPARED slot="<<name<<" present="<<snapshot.present
                    <<" passengers="<<snapshot.people.size()<<" seeds="<<snapshot.seeds.size()
                    <<" buildings="<<snapshot.buildings.size()<<" captureReason="<<g_saveCaptureReason; Record(event.str());
                for(size_t i=0;i<snapshot.people.size();++i)
                {
                    const DeckSave::Person& p=snapshot.people[i]; const hand h=SavedHandle(p.identity);
                    const Vector world=snapshot.position+p.localPosition; float offset=0,ground=0;
                    const bool groundKnown=PlacementOffset(Ogre::Vector3(static_cast<float>(world.x),static_cast<float>(world.y),static_cast<float>(world.z)),offset,ground);
                    std::ostringstream member; member<<"DECK_SAVE_MEMBER character="<<h.index<<':'<<h.serial
                        <<" name=\""<<CharacterLogName(h.getCharacter())<<"\" position=("<<world.x<<','<<world.y<<','<<world.z
                        <<") floor="<<p.floor<<" terrainKnown="<<groundKnown<<" terrainY="<<ground<<" heightAboveTerrain="<<world.y-ground;
                    Record(member.str());
                }
            }
        }
        catch(const std::exception& e)
        {
            SaveFileSystem* fs=SaveFileSystem::getSingleton(); if(fs) fs->deleteFile(DECK_SAVE_FILE);
            Record(std::string("DECK_SAVE_FAILED: ")+e.what());
        }
        ZoneCommitScope zoneCommit(prepared && present && !g_loadRecoveryPending &&
            VehicleCatalog::Drivable(liveSnapshot.templateID)?&liveSnapshot:NULL);
        const int result=g_saveGameOriginal(self,location,name);
        if(present && DeckSave::LiveHull(liveSnapshot.instanceID))
        {
            present=false;
            Record("DECK_FIRST_SAVE_UNRESOLVED no runtime key written");
        }
        if(result==0) g_roomLoad.begin(false);
        std::ostringstream event; event<<"DECK_NATIVE_SAVE_RETURN result="<<result<<" slot="<<name; Record(event.str());
        if(result==0 && prepared)
        {
            std::wostringstream caption;
            if(present) caption<<L"本次存档已记录平台与 "<<savedPeople<<L" 名乘员，供读档后恢复。";
            else caption<<L"本次存档没有平台恢复记录：请保持目标锁定，等同步完成且人物上甲板后再保存。";
            SetText(g_status,caption.str());
        }
        return result;
    }

    void ReleaseLoadProtection(const char* reason)
    {
        const LONG held=g_loadHoldRegistry.count; g_loadHoldRegistry.clear();
        const LONG updates=InterlockedExchange(&g_loadIntercepts,0),corrections=InterlockedExchange(&g_loadCorrections,0);
        if(held || updates || corrections)
        {
            std::ostringstream event; event<<"DECK_LOAD_PROTECTION_RELEASED reason="<<reason<<" held="<<held
                <<" deferredUpdates="<<updates<<" corrections="<<corrections; Record(event.str());
        }
    }

    void ToggleLoadProtection(MyGUI::WidgetPtr)
    {
        g_loadProtectionEnabled=!g_loadProtectionEnabled;
        SetText(g_loadProtectionButton,g_loadProtectionEnabled?L"读档保护：开":L"读档保护：关");
        if(!g_loadProtectionEnabled) ReleaseLoadProtection("disabled by player");
        SetText(g_status,g_loadProtectionEnabled?L"读档保护已开：确认平台后尽早恢复并固定乘员，导航完成后放行。":
            L"读档保护已关：采用等待导航后再恢复乘员的原流程。");
        Record(g_loadProtectionEnabled?"DECK_LOAD_PROTECTION_ENABLED":"DECK_LOAD_PROTECTION_DISABLED");
    }

    bool g_loadPartialLogged=false,g_loadBuildingsLogged=false,g_loadJobsRemapped=false;
    struct NativeLoadScope
    {
        bool& flag;
        bool prior;
        explicit NativeLoadScope(bool& target):flag(target),prior(target) { flag=true; }
        ~NativeLoadScope() { flag=prior; }
    private:
        NativeLoadScope(const NativeLoadScope&);
        NativeLoadScope& operator=(const NativeLoadScope&);
    };

    void ClearLoadRecovery()
    {
        g_missingNativeCrew.clear();g_crewRoomRemaps.clear();
        if(!g_inNativeLoad) g_roomLoad.begin(false);
        ReleaseLoadProtection("world/load reset"); g_loadSeen.clear();
        g_loadRecoveryPending=g_loadRecoveryBound=g_loadRecoveryDispatched=g_loadPartialLogged=g_loadBuildingsLogged=g_loadJobsRemapped=false;
        g_loadRecoveryTime=g_loadRecoveryTick=g_loadRecoveryQuiet=0; g_loadSnapshot=DeckSave::Snapshot(); g_loadMissingBuildingsCount=0;
        g_lateReconcileTick=0; g_lateReconcileStopped=false;
        g_deckSourceFolder.clear();g_deckSourceMetadata.clear();g_deckLossNotice.clear();g_deckSourceCopied=false;
        g_deckDiag.clear();g_diagBackupFolder.clear();g_diagLastRenderedText.clear();
        g_trackedShipDeckScope.clearLoadContainers();
    }

    void ReadMissingCrew(const std::wstring& folder,const DeckSave::Snapshot& snapshot);

    int LoadDeckWorld(SaveManager* self,const std::string& location,const std::string& name,bool importing,int flags)
    {
        const DWORD loadStart=GetTickCount();
        const DeckImport::Plan plan(importing,flags);
        if(importing)
        {
            std::ostringstream ev;ev<<"DECK_IMPORT_ENTER slot="<<name<<" flags="<<flags
                <<" buildings="<<plan.recover<<" crew="<<plan.crew;Record(ev.str());
        }
        ClearLandingAnchors();g_savedMooringUID.clear();
        g_sceneChecks=0;
        Record("DECK_LOAD_ENTER slot="+name);
        g_loadMetadataNotice.clear();
        CancelGangway(false);ClearHelmSession();g_driveMemoryUID.clear();g_driveMemory=DeckSave::DriveSettings();
        g_shipCommandMode=false;g_hudSpeedMenuVisible=false;if(g_hudSpeedMenu) g_hudSpeedMenu->setVisible(false);g_hudAltMenuVisible=false;if(g_hudAltMenu) g_hudAltMenu->setVisible(false);
        g_vehicleControl.reset();g_flightCamera.reset();g_freeCamera.reset();g_cameraAnchor=g_cameraFollow=g_cameraAutoRear=false;g_cameraRequest=0;g_cameraFollowOffset=Vector();g_vehicleRightConsumed=false;ResetGroundSurvey();
        g_vehicleSelection.clear();g_vehicles.clear();g_createdVehicles.clear();g_liveBuildingHandles.clear();g_trackedShipDeckScope.clear();g_vehiclePage=0;g_deckSeeds.clearAll();ResetVehicleStreaming();
        StopDeckCharacter("before load"); ClearPublicNavIsolation();
        g_deferredFlight.resetData();
        g_independent.cancel();
        ClearDeckChildBuildings();ResetStation();ClearLooseItemWatch();
        g_deferredFlight.resetData();
        ApplyDrive(std::string(),DeckSave::DriveSettings());
        const bool resetPositions=plan.reset;
        ClearLoadRecovery();
        // ResetHook can run inside either native entry. Preserve the source on
        // the stack until the post-load metadata has been verified.
        std::wstring sourceFolder;
        std::string prefetchedMetadata;
        DeckSave::Snapshot early;
        const bool recover=plan.recover && g_seedHooksReady;
        g_roomLoad.begin(recover);
        if(g_roomLoad.active() || (importing && recover))
        {
            try
            {
                if(PrefetchDeckRooms(location,name,early,sourceFolder))
                {
                    g_trackedShipDeckScope.addHandle(SavedHandle(early.platform));
                    g_trackedShipDeckScope.addLoadContainer(early.platform.container);
                    for(size_t i=0;i<early.buildings.size();++i)
                    {
                        g_trackedShipDeckScope.addHandle(SavedHandle(early.buildings[i].identity));
                        g_trackedShipDeckScope.addLoadContainer(early.buildings[i].identity.container);
                    }
                    prefetchedMetadata=DeckSave::Encode(early);
                    DeckLoadIdentity::Links links;
                    try { ReadDeckIdentityEvidence(sourceFolder,early,links); }
                    catch(...) { Record("DECK_LOAD_EVIDENCE_SKIPPED native metadata retained"); }
                    g_roomLoad.publish(early,&links);
                    if(early.present && DeckSave::PositionValid(early.position))
                    {
                        const Ogre::Vector3 prePos(static_cast<float>(early.position.x),
                            static_cast<float>(early.position.y),static_cast<float>(early.position.z));
                        const Ogre::Quaternion preRot(static_cast<float>(early.w),
                            static_cast<float>(early.x),static_cast<float>(early.y),static_cast<float>(early.z));
                        ArmShipAirShadowFromPose(early.templateID,prePos,preRot,&early.buildings);
                        DeckAirShadow::Bounds preBounds;
                        g_shipAirShadow.snapshot(preBounds);
                        std::ostringstream fp;
                        fp<<"DECK_FLOOR_GUARD_PRELOAD armed=1 pos=("<<prePos.x<<','<<prePos.y<<','<<prePos.z
                          <<") hx="<<preBounds.halfX<<" hz="<<preBounds.halfZ<<" botY="<<preBounds.bottomY;
                        Record(fp.str());
                    }
                }
            }
            catch(...) { Record("DECK_LOAD_PREFETCH_SKIPPED"); }
        }
        {
            std::ostringstream trace;trace<<"DECK_LOAD_NATIVE_BEGIN slot="<<name<<" reset="<<resetPositions
                <<" prefetched="<<g_roomLoad.isChecked()<<" elapsedMs="<<(GetTickCount()-loadStart);Record(trace.str());
        }
        int result=-1;
        {
            NativeLoadScope nativeLoad(g_inNativeLoad);
            result=importing ? g_importGameOriginal(self,location,name,flags) : g_loadGameOriginal(self,location,name);
        }
        {
            std::ostringstream trace;trace<<"DECK_LOAD_NATIVE_END result="<<result
                <<" roomActive="<<g_roomLoad.active()<<" roomChecked="<<g_roomLoad.isChecked()
                <<" elapsedMs="<<(GetTickCount()-loadStart);
            Record(trace.str());
        }
        try
        {
            DeckSave::Snapshot snapshot;
            std::string metadataReason="native_load_failed";
            bool parsed=false;
            if(result==0 && !plan.recover) metadataReason=importing?"import_buildings_off":"reset_positions";
            else if(result==0 && !g_seedHooksReady) metadataReason="seed_hooks_unavailable";
            else if(result==0 && importing)
            {
                // The temporary import world contains selected native files only.
                // Re-read the original slot without writing into either world.
                metadataReason="import_source_unavailable";
                if(!sourceFolder.empty() && ReadDeckFile(sourceFolder+L"/"+NativeSavePath(DECK_SAVE_FILE),snapshot,metadataReason))
                {
                    parsed=DeckImport::SameSource(prefetchedMetadata,snapshot);
                    metadataReason=parsed?"import_source_verified":"import_source_changed";
                }
            }
            else if(result==0) parsed=ReadDeckSave(snapshot,metadataReason);
            Record("DECK_LOAD_METADATA reason="+metadataReason);
            if(parsed && snapshot.present)
            {
                g_trackedShipDeckScope.addHandle(SavedHandle(snapshot.platform));
                g_trackedShipDeckScope.addLoadContainer(snapshot.platform.container);
                for(size_t i=0;i<snapshot.buildings.size();++i)
                {
                    g_trackedShipDeckScope.addHandle(SavedHandle(snapshot.buildings[i].identity));
                    g_trackedShipDeckScope.addLoadContainer(snapshot.buildings[i].identity.container);
                }
                g_deckSourceMetadata=DeckSave::Encode(snapshot);
                if(!importing)
                {
                    try { ReadDeckCargo(g_deckSourceMetadata); } catch(...) { Record("DECK_CARGO_LOAD unavailable=1"); }
                }
                if(!prefetchedMetadata.empty() && g_deckSourceMetadata==prefetchedMetadata)
                    snapshot.buildings.swap(early.buildings);
                else if(!prefetchedMetadata.empty())
                {
                    g_roomLoad.begin(true);
                    Record("DECK_LOAD_EVIDENCE_RESET source changed during load");
                }
                if(importing)
                {
                    plan.apply(snapshot);
                    try { AuditImportedDeck(snapshot); } catch(...) { Record("DECK_IMPORT_ZONES audit_unavailable=1"); }
                }
                if(!importing && !resetPositions && !prefetchedMetadata.empty() &&
                   g_deckSourceMetadata==prefetchedMetadata)
                {
                    try { ReadMissingCrew(sourceFolder,snapshot); }
                    catch(...) { g_missingNativeCrew.clear();Record("DECK_LOAD_CREW_AUDIT unsupported=1"); }
                }
                g_roomLoad.publish(snapshot);
                g_deckSourceFolder.swap(sourceFolder);
                g_loadSnapshot=snapshot; g_loadRecoveryPending=true;g_loadRecoveryTick=0.25f;
                ResetPassengerAudit(); g_auditBase=snapshot.position;
                for(size_t i=0;i<snapshot.people.size();++i)
                {
                    Passenger p; p.character=SavedHandle(snapshot.people[i].identity); p.floor=snapshot.people[i].floor;
                    p.source=p.destination=snapshot.position+snapshot.people[i].localPosition;
                    g_auditRoster[TargetKey(p.character)]=p;
                }
                std::ostringstream event; event<<"DECK_LOAD_QUEUED slot="<<name<<" passengers="<<snapshot.people.size()
                    <<" seeds="<<snapshot.seeds.size()<<" buildings="<<snapshot.buildings.size()<<" pilot="<<snapshot.hasPilot<<" drive="<<snapshot.hasDrive; Record(event.str());
            }
            else
            {
                g_roomLoad.begin(false);
                std::ostringstream event; event<<"DECK_LOAD_NO_RECOVERY result="<<result<<" resetPositions="<<resetPositions
                    <<" slot="<<name<<" metadataParsed="<<parsed<<" reason="<<metadataReason; Record(event.str());
                if(importing) g_shipAirShadow.clear();
                if(result==0 && plan.recover)
                {
                    g_loadMetadataNotice=importing ? L"导入时未能核对原存档的平台记录，请保留原档并检查日志。" :
                        L"此存档没有可用的平台乘员恢复记录，无法自动还原高度。\n重新锁定平台、让人物上甲板后保存新档，再验证读档。";
                    SetText(g_status,g_loadMetadataNotice);
                }
            }
        }
        catch(const std::exception& e) { g_roomLoad.begin(false);ClearLoadRecovery(); Record(std::string("DECK_LOAD_FAILED: ")+e.what()); }
        return result;
    }

    int LoadGameHook(SaveManager* self,const std::string& location,const std::string& name)
    { return LoadDeckWorld(self,location,name,false,self->flags); }

    int ImportGameHook(SaveManager* self,const std::string& location,const std::string& name,int flags)
    { return LoadDeckWorld(self,location,name,true,flags); }

    bool SavedPlatformMatches(Building* b)
    {
        if(!b || b->isDestroyed() || SafeBuildingFaction(b)!=ou->player->getFaction() || TemplateID(b)!=g_loadSnapshot.templateID) return false;
        InstanceID* instance=b->getInstanceID();
        return instance && instance->uid==g_loadSnapshot.instanceID;
    }

    bool SavedPoseMatches(Building* b)
    {
        if(!SavedPlatformMatches(b) || !b->rootNode) return false;
        const Ogre::Quaternion q=b->getOrientation();
        return DeckSave::PoseMatches(g_loadSnapshot,PositionOf(b),q.w,q.x,q.y,q.z);
    }

    Building* AtSavedSector(const DeckSave::Identity& identity,const Ogre::Vector3& at)
    {
        if(!g_streamReady || identity.type!=0 || !ou->zoneMgr) return NULL;
        ZoneMap* zone=ou->zoneMgr->getZoneMap(at);
        if(!zone || !zone->isLoadedMT()) return NULL;
        const unsigned int container=VehicleStreaming::Container(VehicleStreaming::Cell(zone->coordinates.x,zone->coordinates.y));
        if(!container || container==identity.container) return NULL;
        hand h=SavedHandle(identity); h.container=container;
        return h.getBuilding();
    }

    DWORD g_lastLoadProbe=0;
    void ReportBindingWait(const char* reason)
    {
        const DWORD now=GetTickCount();
        if(g_lastLoadProbe && now-g_lastLoadProbe<2000) return;
        g_lastLoadProbe=now;
        Record(std::string("DECK_LOAD_WAIT reason=")+reason);
    }

    Building* ResolveSpatialBuilding(RootObject* object)
    {
        if(!object) return NULL;
        const hand h=object->getHandle();
        Building* b=h.getBuilding();
        if(b) return b;
        if(h.type==0 && h.container!=0 && h.index!=0 && object->getDataType()==BUILDING)
        {
            Building* raw=static_cast<Building*>(object);
            if(ReadableSpan(raw,sizeof(Building)) && !raw->isDestroyed() &&
                IsTrackedShipOrDeckBuilding(raw,h) && IsSafeResolvedBuilding(raw,h))
            {
                g_liveBuildingHandles.record(raw,h);
                return raw;
            }
        }
        return NULL;
    }

    Building* FindSavedPlatform(Building* hint)
    {
        DeckSave::UniqueCandidate<Building> pick;
        pick.consider(hint,SavedPoseMatches(hint));
        lektor<RootObject*> results;
        const Vector& p=g_loadSnapshot.position;
        // A stale handle may point into a different zone. Search at the
        // committed pose, never around the hinted object.
        const Ogre::Vector3 center(static_cast<float>(p.x),static_cast<float>(p.y),static_cast<float>(p.z));
        Building* sector=AtSavedSector(g_loadSnapshot.platform,center);
        pick.consider(sector,SavedPoseMatches(sector));
        std::vector<hand> created;
        g_createdVehicles.read(created);
        for(size_t i=0;i<created.size();++i)
        {
            Building* b=created[i].getBuilding();
            pick.consider(b,SavedPoseMatches(b));
        }
        ou->getObjectsWithinBox(results,center,Ogre::Vector3(1024,1024,1024),Ogre::Quaternion::IDENTITY,BUILDING,16384,NULL);
        if(results.size()>=16384) { ReportBindingWait("query_limit");return NULL; }
        for(unsigned int i=0;i<results.size();++i)
        {
            Building* b=ResolveSpatialBuilding(results[i]);
            pick.consider(b,SavedPoseMatches(b));
        }
        if(!pick.result() && (!g_lastLoadProbe || GetTickCount()-g_lastLoadProbe>=2000))
        {
            g_lastLoadProbe=GetTickCount();
            std::ostringstream ev;ev<<"DECK_LOAD_SCAN expected="<<center<<" uid="<<g_loadSnapshot.instanceID
                <<" hint="<<(hint!=NULL)<<" sector="<<(sector!=NULL)<<" created="<<created.size()
                <<" nearby="<<results.size()<<" ambiguous="<<pick.ambiguous;
            for(size_t i=0;i<created.size() && i<6;++i)
            {
                Building* b=created[i].getBuilding();
                if(!b)
                {
                    ev<<" createdUnresolved="<<created[i].container<<':'<<created[i].index<<':'<<created[i].serial;
                    continue;
                }
                if(b->isDestroyed())
                {
                    ev<<" createdDestroyed="<<created[i].container<<':'<<created[i].index;
                    continue;
                }
                ev<<" candidate="<<VehicleUID(b)<<" pos="<<b->pos<<" player="<<(SafeBuildingFaction(b)==ou->player->getFaction())
                  <<" scene="<<(b->rootNode!=NULL)<<" physical="<<b->isPhysical()<<" pose="<<SavedPoseMatches(b);
            }
            Record(ev.str());
        }
        return pick.result();
    }

    bool SavedChildMatches(Building* c,Building* host,const Ogre::Quaternion& inv,const DeckSave::BuildingRecord& rec)
    {
        Faction* hostFaction=SafeBuildingFaction(host);
        if(!c || !c->rootNode || c->isDestroyed() || !hostFaction || SafeBuildingFaction(c)!=hostFaction ||
            VehicleUID(c)!=rec.instanceID || TemplateID(c)!=rec.templateID) return false;
        const Ogre::Vector3 p=inv*(c->pos-host->pos);
        const Ogre::Quaternion q=inv*c->getOrientation();
        return DeckSave::ChildPoseMatches(Vector(p.x,p.y,p.z),q.w,q.x,q.y,q.z,rec);
    }

    struct GunRekey
    {
        TargetKey host,former,current;
    };
    GunRekey g_gunRekeys[SkyBattery::End];

    void UsageNodeValidateHook(UsageNode* self);
    extern bool g_usageNodeHooksReady;
    void RepairMountedGunOwners(Building* host,Building* gun,const DeckSave::BuildingRecord& rec,
                                const DeckSave::Identity& previous,const DeckSave::Identity& live)
    {
        if(!g_usagePoseReady || !g_usageNodeHooksReady || !host || !gun ||
           TemplateID(host)!="100005-FloatingBaseMovementLab.mod" ||
           gun->getMountedBuilding().getBuilding()!=host || gun->getHandle().getBuilding()!=gun ||
           !DeckSave::Same(SaveIdentity(gun->getHandle()),live)) return;
        const Vector& p=rec.localPosition;
        const int slot=DeckPlacementSnap::OccupiedGunSocket(p.x,p.y,p.z);
        if(slot<0) return;
        const intptr_t base=reinterpret_cast<intptr_t>(GetModuleHandleW(NULL));
        const unsigned int count=gun->usageNodes.count;
        if(!count || count>128 || count>gun->usageNodes.maxSize ||
           !ReadableSpan(gun->usageNodes.stuff,count*sizeof(UsageNode*))) return;
        for(unsigned int i=0;i<count;++i)
        {
            UsageNode* node=gun->usageNodes[i];
            if(!node || !ReadableSpan(node,0x1B0) || NativeDeckProbe::At<intptr_t>(node,0)!=base+0x16C4B78) continue;
            hand& owner=NativeDeckProbe::At<hand>(node,0xD0);
            const DeckSave::Identity old=SaveIdentity(owner);
            if(DeckSave::Same(old,live)) continue;
            Building* other=owner.getBuilding();
            if(!DeckSave::RebindGunOwner(old,rec.identity,previous,live,other && other!=gun)) continue;
            DeckChildMotion::UsageNodeState pose;
            if(!DeckChildMotion::CaptureUsageNode(node,pose)) continue;
            const Ogre::Vector3 offset=Ogre::Vector3(pose.position[0],pose.position[1],pose.position[2])-gun->pos;
            if(offset.x*offset.x+offset.z*offset.z>24*24) continue;
            owner=gun->getHandle();
            InterlockedIncrement(&g_usageNodeCacheEpoch);
            std::ostringstream ev;ev<<"DECK_GUN_NODE_REBOUND slot="<<slot<<" node="<<i
                <<" old="<<old.container<<':'<<old.index<<" live="<<live.container<<':'<<live.index;
            Record(ev.str());
        }
    }

    void RepairDeckChildUsageNodesY(Building* host,const std::vector<Building*>& children)
    {
        if(!g_usagePoseReady || !OwnVehicle(host) || !host->isPhysical()) return;
        const intptr_t nativeBase=reinterpret_cast<intptr_t>(GetModuleHandleW(NULL));
        size_t auditBuildings=0,zeroNodes=0,totalNodes=0;
        for(size_t ci=0;ci<children.size();++ci)
        {
            Building* cb=children[ci];
            if(!cb || cb->isDestroyed() || cb->pos.y<VehicleDeckMinY(host)) continue;
            ++auditBuildings;
            int socket=-1;
            if(cb->getBuildingClass()==BCTYPE_TURRET)
            {
                ReportDeckGunPose(host,cb,"bind");
                const Ogre::Vector3 p=host->getOrientation().Inverse()*(cb->pos-host->pos);
                if(cb->getMountedBuilding().getBuilding()==host && TemplateID(host)=="100005-FloatingBaseMovementLab.mod")
                    socket=DeckPlacementSnap::OccupiedGunSocket(p.x,p.y,p.z);
            }
            if(cb->usageNodes.count==0) { ++zeroNodes; continue; }
            if(cb->usageNodes.count>128 || cb->usageNodes.count>cb->usageNodes.maxSize ||
                !ReadableSpan(cb->usageNodes.stuff,cb->usageNodes.count*sizeof(UsageNode*)))
                continue;
            totalNodes+=cb->usageNodes.count;
            const TargetKey cbKey(cb->getHandle());
            unsigned int owned=0,valid=0,checked=0;
            for(unsigned int ui=0;ui<cb->usageNodes.count;++ui)
            {
                UsageNode* u=cb->usageNodes[ui];
                if(!u || !ReadableSpan(u,0x1B0)) continue;
                if(NativeDeckProbe::At<intptr_t>(u,0)!=nativeBase+0x16C4B78) continue;
                if(!(TargetKey(NativeDeckProbe::At<hand>(u,0xD0))==cbKey)) continue;
                ++owned;
                float pos[3],obb[3];
                std::memcpy(pos,reinterpret_cast<const char*>(u)+0x48,12);
                std::memcpy(obb,reinterpret_cast<const char*>(u)+0x174,12);
                if(!_finite(pos[0]) || !_finite(pos[1]) || !_finite(pos[2]) || !_finite(obb[1])) continue;
                if(pos[1]<cb->pos.y-35.0f && pos[1]<VehicleDeckMinY(host)-20.0f)
                {
                    const float oldY=pos[1];
                    float off=0.0f,gh=0.0f;
                    float dy=cb->pos.y-pos[1];
                    if(PlacementOffset(Ogre::Vector3(pos[0],pos[1],pos[2]),off,gh) && fabs(pos[1]-gh)<=15.0f)
                        dy=cb->pos.y-gh;
                    pos[1]+=dy;
                    obb[1]+=dy;
                    std::memcpy(reinterpret_cast<char*>(u)+0x48,pos,12);
                    std::memcpy(reinterpret_cast<char*>(u)+0x174,obb,12);
                    std::ostringstream ev;
                    ev<<"DECK_USAGE_NODE_REPAIRED uid="<<VehicleUID(cb)<<" idx="<<ui
                      <<" oldY="<<oldY<<" newY="<<pos[1]<<" buildingY="<<cb->pos.y;
                    Record(ev.str());
                }
                if(socket>=0)
                {
                    // Only re-run native validation of an existing invalid station.
                    // The normal validation hook still rejects unrelated obstacles.
                    if(!NativeDeckProbe::At<unsigned char>(u,0x170) && g_usageNodeHooksReady &&
                       cb->isPhysical() && ou && ou->physics && ou->physics->queuesAreClearMT() &&
                       fabs(pos[1]-cb->pos.y)<12 && fabs(pos[0]-cb->pos.x)<24 && fabs(pos[2]-cb->pos.z)<24)
                    {
                        UsageNodeValidateHook(u);++checked;
                        InterlockedIncrement(&g_usageNodeCacheEpoch);
                    }
                    if(NativeDeckProbe::At<unsigned char>(u,0x170)) ++valid;
                }
            }
            if(socket>=0)
            {
                std::ostringstream ev;ev<<"DECK_GUN_ACCESS slot="<<socket<<" building="<<cbKey.values[3]<<':'<<cbKey.values[4]
                    <<" nodes="<<cb->usageNodes.count<<" owned="<<owned<<" valid="<<valid<<" rechecked="<<checked;
                Record(ev.str());
            }
        }
        static TargetKey s_lastAuditHost;
        static size_t s_lastAuditBuildings=~0U;
        const TargetKey hostKey(host->getHandle());
        if(!(s_lastAuditHost==hostKey) || s_lastAuditBuildings!=auditBuildings)
        {
            s_lastAuditHost=hostKey;
            s_lastAuditBuildings=auditBuildings;
            std::ostringstream audit;
            audit<<"DECK_USAGE_NODES_AUDIT buildings="<<auditBuildings<<" zeroNodes="<<zeroNodes
                <<" totalNodes="<<totalNodes<<" exempted="<<InterlockedCompareExchange(&g_usageNodesVehicleExempted,0,0)
                <<" rescued="<<InterlockedCompareExchange(&g_usageNodesBuildingsRescued,0,0)
                <<" forced="<<InterlockedCompareExchange(&g_usageNodesForcePreserved,0,0);
            Record(audit.str());
        }
    }

    bool RestoreLateLight(Building* host,const Ogre::Quaternion& inv,const DeckSave::Snapshot& snapshot,
        const DeckSave::BuildingRecord& child,const DeckSave::Identity& parent,Building*& restored)
    {
        restored=NULL;
        DeckSave::Identity liveChild,liveParent;
        if(!g_roomLoad.lookupLive(child.instanceID,child.templateID,liveChild)) return false;
        Building* c=SavedHandle(liveChild).getBuilding();
        Building* p=NULL;
        std::string parentUid;
        if(DeckSave::Same(parent,snapshot.platform))
        {
            p=host;
            liveParent=SaveIdentity(host->getHandle());
            parentUid=VehicleUID(host);
        }
        else
        {
            const DeckSave::BuildingRecord* rec=DeckZoneSave::MountParent(snapshot.buildings,child.identity,parent);
            if(!rec || !g_roomLoad.lookupLive(rec->instanceID,rec->templateID,liveParent)) return false;
            p=SavedHandle(liveParent).getBuilding();
            if(!SavedChildMatches(p,host,inv,*rec)) return false;
            parentUid=rec->instanceID;
        }
        if(!SavedChildMatches(c,host,inv,child) || !p ||
            !DeckSave::Same(SaveIdentity(c->getHandle()),liveChild) ||
            !DeckSave::Same(SaveIdentity(p->getHandle()),liveParent) ||
            (c->getBuildingClass()!=BCTYPE_LIGHT && c->getBuildingClass()!=BCTYPE_TURRET) ||
            !c->isPhysical() || !p->isPhysical()) return false;
        float mountedOffset=0;
        if(!DeckLoadIdentity::LightOffset(c->pos.y,p->pos.y,mountedOffset)) return false;
        const bool isTurret=(c->getBuildingClass()==BCTYPE_TURRET);
        if(c->getMountedBuilding().isNull())
        {
            if(isTurret) static_cast<TurretBuilding*>(c)->setMountedBuilding(p);
            else static_cast<LightBuilding*>(c)->setMountedBuilding(p);
        }
        // TurretBuilding::setMountedBuilding can re-register the child in
        // the parent's container. The pre-mount handle is no longer proof.
        const DeckSave::Identity after=SaveIdentity(c->getHandle());
        const DeckSave::Identity mounted=SaveIdentity(c->getMountedBuilding());
        if(!DeckSave::Same(mounted,liveParent) || !DeckSave::Same(SaveIdentity(p->getHandle()),liveParent) ||
            !SavedChildMatches(c,host,inv,child) || !c->isPhysical() || !p->isPhysical() ||
            !g_roomLoad.finishLight(child,parent,liveChild,after,liveParent,mounted))
        {
            std::ostringstream ev;
            ev<<"DECK_MOUNT_RECHECK_FAILED uid="<<child.instanceID<<" before="<<liveChild.container<<":"<<liveChild.index
              <<" after="<<after.container<<":"<<after.index<<" mounted="<<mounted.container<<":"<<mounted.index
              <<" expected="<<liveParent.container<<":"<<liveParent.index<<" pos="<<c->pos
              <<" physical="<<c->isPhysical()<<" poseAndIdentity="<<SavedChildMatches(c,host,inv,child);
            Record(ev.str());
            return false;
        }
        if(isTurret)
        {
            const Vector& p=child.localPosition;
            const int slot=DeckPlacementSnap::OccupiedGunSocket(p.x,p.y,p.z);
            if(slot>=0 && !DeckSave::Same(liveChild,after))
            {
                GunRekey& change=g_gunRekeys[slot];
                change.host=TargetKey(host->getHandle());
                change.former=TargetKey(SavedHandle(liveChild));
                change.current=TargetKey(c->getHandle());
            }
            RepairMountedGunOwners(host,c,child,liveChild,after);
        }
        c->heightAboveGround=mountedOffset;
        EnsureDeckChildPowerRegistration(host,c);
        restored=c;
        std::ostringstream ev;
        ev<<(isTurret?"DECK_TURRET_RESTORED uid=":"DECK_LIGHT_RESTORED uid=")<<child.instanceID<<" parent="<<parentUid
          <<" before="<<liveChild.container<<":"<<liveChild.index<<" after="<<after.container<<":"<<after.index
          <<" rekeyed="<<!DeckSave::Same(liveChild,after);
        Record(ev.str());
        return true;
    }

    void MarkZoneUnloadedIfNotReady(const DeckSave::BuildingRecord& rec,const Ogre::Vector3& expected,
        const DeckSave::Identity* extraContainer,bool* outZoneUnloaded)
    {
        if(!outZoneUnloaded || !ou || !ou->zoneMgr) return;
        if(rec.homeX>=0 && rec.homeZ>=0)
        {
            ZoneMap* hz=ou->zoneMgr->getZoneMap(rec.homeX,rec.homeZ);
            if(hz && !hz->isLoadedMT()) *outZoneUnloaded=true;
        }
        ZoneMap* ez=ou->zoneMgr->getZoneMap(expected);
        if(ez && !ez->isLoadedMT()) *outZoneUnloaded=true;
        if(extraContainer && extraContainer->container>=1 && extraContainer->container<=4096)
        {
            const unsigned int c=extraContainer->container-1;
            ZoneMap* pz=ou->zoneMgr->getZoneMap(static_cast<int>(c%64),static_cast<int>(c/64));
            if(pz && !pz->isLoadedMT()) *outZoneUnloaded=true;
        }
    }

    void RestoreSavedDeckBuildings(Building* host,const DeckSave::Snapshot& snap,size_t& outBound,size_t& outPending,
        std::vector<DeckSave::BuildingRecord>* outMissing=NULL,bool* outZoneUnloaded=NULL,std::map<TargetKey,hand>* outRemapped=NULL)
    {
        outBound=0; outPending=0;
        if(outMissing) outMissing->clear();
        if(outZoneUnloaded) *outZoneUnloaded=false;
        if(outRemapped) outRemapped->clear();
        if(!host || !OwnVehicle(host) || snap.buildings.empty()) return;
        const Ogre::Quaternion hostRot=host->getOrientation(),inv=hostRot.Inverse();
        bool scannedDeckChildren=false;
        std::vector<Building*> deckChildren;
        ZoneMap* hostZone=(ou && ou->zoneMgr)?ou->zoneMgr->getZoneMap(host->pos):NULL;
        for(size_t i=0;i<snap.buildings.size();++i)
        {
            const DeckSave::BuildingRecord& rec=snap.buildings[i];
            const Ogre::Vector3 expected=host->pos+hostRot*Ogre::Vector3(
                static_cast<float>(rec.localPosition.x),static_cast<float>(rec.localPosition.y),static_cast<float>(rec.localPosition.z));
            DeckSave::Identity lateParent;
            Building* restored=NULL;
            if(g_roomLoad.pendingLight(rec.identity,lateParent) && !RestoreLateLight(host,inv,snap,rec,lateParent,restored))
            {
                MarkZoneUnloadedIfNotReady(rec,expected,&lateParent,outZoneUnloaded);
                ++outPending;
                if(outMissing) outMissing->push_back(rec);
                continue;
            }
            const hand savedH=SavedHandle(rec.identity);
            Building* hint=restored?restored:savedH.getBuilding();
            if(SavedChildMatches(hint,host,inv,rec))
            {
                RepairVehicleGrid(hint);
                RegisterDeckChildBuilding(host,hint); ++outBound;
                if(outRemapped && !(TargetKey(savedH)==TargetKey(hint->getHandle()))) (*outRemapped)[TargetKey(savedH)]=hint->getHandle();
                continue;
            }
            DeckSave::Identity liveId;
            if(g_roomLoad.lookupLive(rec.instanceID,rec.templateID,liveId))
            {
                Building* liveB=SavedHandle(liveId).getBuilding();
                if(SavedChildMatches(liveB,host,inv,rec))
                {
                    RepairVehicleGrid(liveB);
                    RegisterDeckChildBuilding(host,liveB); ++outBound;
                    if(outRemapped && !(TargetKey(savedH)==TargetKey(liveB->getHandle()))) (*outRemapped)[TargetKey(savedH)]=liveB->getHandle();
                    continue;
                }
            }
            Building* sector=AtSavedSector(rec.identity,expected);
            if(SavedChildMatches(sector,host,inv,rec))
            {
                RepairVehicleGrid(sector);
                RegisterDeckChildBuilding(host,sector); ++outBound;
                if(outRemapped && !(TargetKey(savedH)==TargetKey(sector->getHandle()))) (*outRemapped)[TargetKey(savedH)]=sector->getHandle();
                continue;
            }
            // Cross-zone parent attachment can re-containerize a roof/interior
            // building into the parent's sector (e.g., across a zone border).
            Building* neighborMatch=NULL;
            if(g_streamReady && rec.identity.type==0 && ou && ou->zoneMgr)
            {
                if(hostZone && hostZone->isLoadedMT())
                {
                    const unsigned int hc=VehicleStreaming::Container(VehicleStreaming::Cell(hostZone->coordinates.x,hostZone->coordinates.y));
                    if(hc && hc!=rec.identity.container)
                    {
                        hand nh=savedH; nh.container=hc;
                        Building* cand=nh.getBuilding();
                        if(SavedChildMatches(cand,host,inv,rec)) neighborMatch=cand;
                    }
                }
                ZoneMap* expZone=ou->zoneMgr->getZoneMap(expected);
                if(!neighborMatch && expZone)
                {
                    const int cx=expZone->coordinates.x,cz=expZone->coordinates.y;
                    for(int dz=-1;dz<=1 && !neighborMatch;++dz)
                    {
                        for(int dx=-1;dx<=1 && !neighborMatch;++dx)
                        {
                            if(dx==0 && dz==0) continue;
                            const VehicleStreaming::Cell cell(cx+dx,cz+dz);
                            if(!cell.valid()) continue;
                            ZoneMap* nz=ou->zoneMgr->getZoneMap(cell.x,cell.z);
                            if(!nz || !nz->isLoadedMT()) continue;
                            const unsigned int nc=VehicleStreaming::Container(cell);
                            if(!nc || nc==rec.identity.container) continue;
                            hand nh=savedH; nh.container=nc;
                            Building* cand=nh.getBuilding();
                            if(SavedChildMatches(cand,host,inv,rec)) neighborMatch=cand;
                        }
                    }
                }
            }
            if(neighborMatch)
            {
                RepairVehicleGrid(neighborMatch);
                RegisterDeckChildBuilding(host,neighborMatch); ++outBound;
                if(outRemapped && !(TargetKey(savedH)==TargetKey(neighborMatch->getHandle())))
                    (*outRemapped)[TargetKey(savedH)]=neighborMatch->getHandle();
                continue;
            }
            DeckSave::UniqueCandidate<Building> pick;
            lektor<RootObject*> nearby;
            ou->getObjectsWithinBox(nearby,expected,Ogre::Vector3(4,4,4),Ogre::Quaternion::IDENTITY,BUILDING,256,NULL);
            for(unsigned int j=0;j<nearby.size();++j)
            {
                Building* c=ResolveSpatialBuilding(nearby[j]);
                pick.consider(c,SavedChildMatches(c,host,inv,rec));
            }
            if(!pick.result())
            {
                if(!scannedDeckChildren)
                {
                    scannedDeckChildren=true;
                    CollectDeckChildBuildings(host,reinterpret_cast<intptr_t>(GetModuleHandleW(NULL)),deckChildren);
                }
                for(size_t j=0;j<deckChildren.size();++j)
                    pick.consider(deckChildren[j],SavedChildMatches(deckChildren[j],host,inv,rec));
            }
            if(pick.result())
            {
                RepairVehicleGrid(pick.result());
                RegisterDeckChildBuilding(host,pick.result()); ++outBound;
                if(outRemapped && !(TargetKey(savedH)==TargetKey(pick.result()->getHandle())))
                    (*outRemapped)[TargetKey(savedH)]=pick.result()->getHandle();
                continue;
            }
            MarkZoneUnloadedIfNotReady(rec,expected,NULL,outZoneUnloaded);
            ++outPending;
            if(outMissing) outMissing->push_back(rec);
        }
        const size_t reboundPower=SyncDeckChildrenPowerGrid(host);
        if(reboundPower>0)
        {
            std::ostringstream pev;
            pev<<"DECK_POWER_GRID_REBOUND uid="<<VehicleUID(host)<<" source=restore count="<<reboundPower;
            Record(pev.str());
        }
    }

    bool RemapTaskHandle(hand& h,const std::map<TargetKey,hand>& remapped)
    {
        if(h.isNull()) return false;
        const std::map<TargetKey,hand>::const_iterator it=remapped.find(TargetKey(h));
        if(it==remapped.end()) return false;
        h=it->second;
        return true;
    }


    size_t RemapTaskerPointer(Tasker* t,const std::map<TargetKey,hand>& remapped)
    {
        if(!t || !ReadableSpan(t,0x78)) return 0;
        size_t changed=0;
        if(RemapTaskHandle(t->subject,remapped))
        {
            if(Building* lb=t->subject.getBuilding()) t->setLocation(lb->pos);
            ++changed;
        }
        if(RemapTaskHandle(t->currentSubTarget,remapped)) ++changed;
        return changed;
    }

    void RemapTaskerLektor(const lektor<Tasker*>& lek,const std::map<TargetKey,hand>& remapped,size_t& outChanged)
    {
        if(lek.count==0 || lek.count>512 || lek.count>lek.maxSize || !DeckCaptureSpan(lek.stuff,lek.count*sizeof(Tasker*))) return;
        for(unsigned int i=0;i<lek.count;++i)
            outChanged+=RemapTaskerPointer(lek.stuff[i],remapped);
    }

    void RemapTaskerDeque(const std::deque<Tasker*>& q,const std::map<TargetKey,hand>& remapped,size_t& outChanged)
    {
        if(q.size()>512) return;
        for(std::deque<Tasker*>::const_iterator it=q.begin();it!=q.end();++it)
            outChanged+=RemapTaskerPointer(*it,remapped);
    }

    void RemapSavedDeckCharacterJobs(Building* host,const std::map<TargetKey,hand>& remapped)
    {
        const std::vector<hand> crew=LoadedPlayerCharacters();
        size_t charsTouched=0,tasksUpdated=0,goalsUpdated=0,failuresCleared=0;
        for(size_t ci=0;ci<crew.size();++ci)
        {
            Character* c=crew[ci].getCharacter();
            if(!c) continue;
            size_t beforeChar=tasksUpdated+goalsUpdated;
            OrdersReceiver* recv=c->getOrdersReciever();
            if(recv && ReadableSpan(recv,0x210))
            {
                RemapTaskerLektor(recv->permajobs,remapped,tasksUpdated);
                RemapTaskerLektor(recv->jobs,remapped,tasksUpdated);
                RemapTaskerDeque(recv->orders.list,remapped,tasksUpdated);
                for(int gi=0;gi<5;++gi) RemapTaskerLektor(recv->goals[gi],remapped,tasksUpdated);
                tasksUpdated+=RemapTaskerPointer(recv->holdPositionOrders,remapped);
            }
            AI* ai=c->getAI();
            AITaskSytem* tasks=ai?ai->getTaskSystem():NULL;
            if(tasks && ReadableSpan(tasks,sizeof(AITaskSytem)))
            {
                if(!remapped.empty())
                {
                    RemapTaskerLektor(tasks->permajobs,remapped,tasksUpdated);
                    RemapTaskerLektor(tasks->jobs,remapped,tasksUpdated);
                    RemapTaskerDeque(tasks->orders.list,remapped,tasksUpdated);
                    for(int gi=0;gi<5;++gi) RemapTaskerLektor(tasks->goals[gi],remapped,tasksUpdated);
                    RemapTaskerDeque(tasks->actions.list,remapped,tasksUpdated);
                    RemapTaskerDeque(tasks->actionsTryList.list,remapped,tasksUpdated);
                    tasksUpdated+=RemapTaskerPointer(tasks->holdPositionOrders,remapped);
                }
                TaskMatch& goal=const_cast<TaskMatch&>(tasks->getCurrentGoal());
                if(RemapTaskHandle(goal.subject,remapped)) ++goalsUpdated;
                if(RemapTaskHandle(goal.subtarget,remapped)) ++goalsUpdated;
                if(!tasks->pathFailures.empty())
                {
                    failuresCleared+=tasks->pathFailures.size();
                    tasks->pathFailures.clear();
                }
            }
            if(tasksUpdated+goalsUpdated>beforeChar) ++charsTouched;
        }
        std::ostringstream jev;
        jev<<"DECK_LOAD_JOBS_REMAPPED bindings="<<remapped.size()<<" characters="<<charsTouched
           <<" tasks="<<tasksUpdated<<" goals="<<goalsUpdated<<" failuresCleared="<<failuresCleared;
        Record(jev.str());
        ClearDeckBuildingBadNodes(host,true);
    }

#include "DeckCrewRecoveryRuntime.inc"

    void RefreshLoadProtection(Building* b)
    {
        // The caller has verified the persistent platform, ownership, template
        // and saved pose. Never arm protection using the character handle alone.
        std::map<TargetKey,HoldPosition> holds;
        for(size_t i=0;i<g_loadSnapshot.people.size();++i)
        {
            const DeckSave::Person& saved=g_loadSnapshot.people[i]; const hand h=SavedHandle(saved.identity);
            Character* c=h.getCharacter(); CharMovement* m=c?c->getMovement():NULL;
            if(!m || !m->havokCharacter || !FollowEligible(c) || TemplateID(c)!=saved.templateID) continue;
            const Vector expected=PositionOf(b)+saved.localPosition;
            const Ogre::Vector3 before=m->getPosition(); const Vector actual(before.x,before.y,before.z);
            if(!DeckSave::Recoverable(actual,expected)) continue;
            if(g_loadSeen.insert(std::make_pair(TargetKey(h),true)).second)
            {
                const hand support=m->isStandingOnSomething(); const NavigationProbe nav=ProbeNavigation(before);
                std::ostringstream event; event<<"DECK_LOAD_FIRST_SEEN character="<<h.index<<':'<<h.serial
                    <<" name=\""<<CharacterLogName(c)<<"\" actual="<<before<<" saved=("<<expected.x<<','<<expected.y<<','<<expected.z
                    <<") alreadyAtSavedPosition="<<(!DeckMoveIntent::NeedsTeleport(actual,expected))<<" platformPhysical="<<b->isPhysical()
                    <<" support="<<support.index<<':'<<support.serial<<" nav="<<nav.accepted<<" face="<<nav.key
                    <<" nativeFace="<<m->havokCharacter->_getFaceKey()<<" protectionEnabled="<<g_loadProtectionEnabled;
                Record(event.str());
            }
            if(g_loadProtectionEnabled && g_followHookReady)
            {
                HoldPosition hold; hold.destination=expected; hold.platform=PositionOf(b); hold.floor=saved.floor;
                holds[TargetKey(h)]=hold;
            }
        }
        g_loadHoldRegistry.replace(holds);
        // Publish display coordinates in this same GUI frame, including pause;
        // native movement updates keep them held between GUI maintenance calls.
        for(size_t i=0;i<g_loadSnapshot.people.size();++i)
        {
            const hand h=SavedHandle(g_loadSnapshot.people[i].identity); HoldPosition hold;
            Character* c=h.getCharacter();
            if(c && g_loadHoldRegistry.get(h,hold)) PinFollowingMovement(c->getMovement(),hold,true);
        }
    }

    void StopLoadRecovery(const wchar_t* message,const char* reason)
    {
        ReleaseLoadProtection(reason);
        g_loadRecoveryPending=false;
        SetText(g_status,message); SetText(g_passengerStatus,message);
        Record(std::string("DECK_LOAD_STOPPED: ")+reason);
    }

    void PublishLoadMissingDiagnostics(size_t pendingBuildings,const std::vector<DeckSave::BuildingRecord>& missingBuildings)
    {
        if(!pendingBuildings)
        {
            std::vector<DeckDiagnostics::MissingBuildingEntry> empty;
            g_deckDiag.setLoadMissing(0,empty,g_deckSourceCopied);
            g_deckLossNotice.clear();
            return;
        }
        std::set<std::string> sources;
        std::vector<DeckDiagnostics::MissingBuildingEntry> missingEntries;
        for(size_t k=0;k<missingBuildings.size();++k)
        {
            const std::string source=DeckSave::TemplateSource(missingBuildings[k].templateID);
            if(!source.empty()) sources.insert(source);
            DeckDiagnostics::MissingBuildingEntry entry;
            entry.uid=missingBuildings[k].instanceID;
            entry.templateID=missingBuildings[k].templateID;
            entry.sourceMod=source;
            entry.lx=missingBuildings[k].localPosition.x;
            entry.ly=missingBuildings[k].localPosition.y;
            entry.lz=missingBuildings[k].localPosition.z;
            missingEntries.push_back(entry);
        }
        g_deckDiag.setLoadMissing(pendingBuildings,missingEntries,g_deckSourceCopied);
        std::wostringstream detail;
        detail<<L"缺 "<<pendingBuildings<<L" 栋 · "<<(g_deckSourceCopied?L"已备份":L"未备份，请另存");
        for(std::set<std::string>::const_iterator it=sources.begin();it!=sources.end();++it)
        {
            std::wstring label=NativeSavePath(*it);
            if(DeckRecoveryCopy::EndsWith(label,L".mod")) label.resize(label.size()-4);
            if(detail.str().size()+label.size()>59) { detail<<L" …";break; }
            detail<<L" · "<<label;
        }
        g_deckLossNotice=detail.str();
    }

    void UpdateLoadRecovery(float elapsed)
    {
        if(!g_loadRecoveryPending) return;
        SetText(g_syncStatus,SyncCaption());
        const float dt=elapsed>0?(elapsed>1?1:elapsed):0;
        // Allow binding while paused so the interface identifies the platform,
        // but generation/timeout only progress while simulation is running.
        if(!ou->isPaused()) g_loadRecoveryTime+=dt;
        g_loadRecoveryTick+=dt;
        const bool timedOut=(g_loadRecoveryTime>=12.0f);
        if(timedOut && !g_loadRecoveryBound)
        {
            Record("DECK_LOAD_RECOVERY_TIMEOUT: platform unbound after 12s; releasing load protection.");
            StopLoadRecovery(L"读档恢复等待超时，未强行搬运人物；请反馈日志。","world, navigation or passengers unavailable for 12 active seconds");
            return;
        }
        bool boundNow=false;
        if(!g_loadRecoveryBound)
        {
            Building* hint=SavedHandle(g_loadSnapshot.platform).getBuilding();
            static DWORD lastSearch=0;
            const DWORD now=GetTickCount();
            if(g_loadRecoveryTick<0.20f && lastSearch && now-lastSearch<200UL) return;
            lastSearch=now;
            Building* b=FindSavedPlatform(hint);
            if(!b)
            {
                g_loadRecoveryTick=0;
                ReleaseLoadProtection("waiting for unique platform matching saved pose");
                return;
            }
            const Ogre::Quaternion q=b->getOrientation();
            RefreshLoadProtection(b);
            if(!b->isPhysical()) { ReportBindingWait("physics");g_loadRecoveryTick=0;return; }
            if(OwnVehicle(b) && !RetainVehicleHome(b)) { ReportBindingWait("owner_zone");g_loadRecoveryTick=0;return; }
            if(!g_session.begin(PositionOf(b),q.w,q.x,q.y,q.z)) { ReportBindingWait("session");return; }
            g_target=b->getHandle(); g_auto.cancel(); g_sync.clear(); ClearPassengers();
            if(!RememberSpatialState(b)) { ReportBindingWait("spatial");return; }
            CaptureDeckCoverage(b,g_spatial.find(TargetKey(g_target))->second);
            std::vector<Vector> seeds;
            AddCoverageSeeds(seeds,PositionOf(b));
            for(size_t i=0;i<g_loadSnapshot.seeds.size();++i) DeckCoverage::Append(seeds,PositionOf(b)+g_loadSnapshot.seeds[i]);
            g_deckSeeds.replace(seeds,TargetKey(g_target),b->getAABB());
            if(OwnVehicle(b))
            {
                TrackShipTown(b,PlayerShipTown(b),true);
                if(g_loadSnapshot.hasDrive) ApplyDrive(g_loadSnapshot.instanceID,g_loadSnapshot.drive);
                if(g_loadSnapshot.moored) g_savedMooringUID=g_loadSnapshot.instanceID;
                if(g_loadSnapshot.hasMoorAGL) g_preferredMoorAGL=VehicleAltitude::ClampMoorDeckAGL(g_loadSnapshot.moorAGL);
                RestoreStation(b,g_loadSnapshot);
                std::ostringstream ev; ev<<"DECK_LOAD_IDENTITY uid="<<VehicleUID(b)<<" hintMatched="<<(b==hint)
                    <<" savedContainer="<<g_loadSnapshot.platform.container<<" liveContainer="<<b->getHandle().container;
                Record(ev.str());
            }
            g_loadRecoveryBound=true;
            boundNow=true; g_auditVisible=g_diagnostics;
            SetText(g_status,L"已找到存档平台，请恢复 1 倍速，等待甲板和乘员恢复。");
            Record("DECK_LOAD_BOUND: persistent instance, template, ownership and saved pose match; deck references published.");
        }
        Building* b=g_target.getBuilding();
        if(!SavedPlatformMatches(b))
        { StopLoadRecovery(L"读档恢复目标已不可用，已停止搬运。","platform became unavailable"); return; }
        const Ogre::Quaternion q=b->getOrientation();
        if(!DeckSave::PoseMatches(g_loadSnapshot,PositionOf(b),q.w,q.x,q.y,q.z))
        { StopLoadRecovery(L"恢复期间平台位置变化，已停止搬运。","platform pose changed during recovery"); return; }
        if(!timedOut && !boundNow && g_loadRecoveryTick<0.25f) return;
        const float interval=g_loadRecoveryTick; g_loadRecoveryTick=0;
        if(!g_loadSnapshot.buildings.empty())
        {
            size_t boundBuildings=0,pendingBuildings=0;
            std::vector<DeckSave::BuildingRecord> missingBuildings;
            std::map<TargetKey,hand> remappedBuildings;
            bool zoneUnloaded=false;
            RestoreSavedDeckBuildings(b,g_loadSnapshot,boundBuildings,pendingBuildings,&missingBuildings,&zoneUnloaded,&remappedBuildings);
            const float waitLimit=zoneUnloaded?11.0f:8.0f;
            if((!g_loadBuildingsLogged || !g_loadJobsRemapped) && (pendingBuildings==0 || timedOut || g_loadRecoveryTime>=waitLimit))
            {
                g_loadBuildingsLogged=true;
                g_loadMissingBuildingsCount=pendingBuildings;
                if(pendingBuildings)
                    ProtectLoadedDeck();
                PublishLoadMissingDiagnostics(pendingBuildings,missingBuildings);
                std::vector<Building*> boundChildren;
                GetCachedDeckChildBuildings(b,reinterpret_cast<intptr_t>(GetModuleHandleW(NULL)),boundChildren,true);
                RepairDeckChildUsageNodesY(b,boundChildren);
                if(!g_loadJobsRemapped)
                {
                    g_loadJobsRemapped=true;
                    const hand savedPlatform=SavedHandle(g_loadSnapshot.platform);
                    if(!(TargetKey(savedPlatform)==TargetKey(b->getHandle())))
                        remappedBuildings[TargetKey(savedPlatform)]=b->getHandle();
                    if(!g_missingNativeCrew.empty()) g_crewRoomRemaps=remappedBuildings;
                    RemapSavedDeckCharacterJobs(b,remappedBuildings);
                }
                std::ostringstream bev;
                bev<<"DECK_LOAD_BUILDINGS bound="<<boundBuildings<<" pending="<<pendingBuildings<<" total="<<g_loadSnapshot.buildings.size();
                Record(bev.str());
                for(size_t mi=0;mi<missingBuildings.size() && mi<128;++mi)
                {
                    const DeckSave::BuildingRecord& mrec=missingBuildings[mi];
                    std::ostringstream mev;
                    DeckSave::Identity parent,live;
                    if(g_roomLoad.pendingLight(mrec.identity,parent))
                    {
                        const bool registered=g_roomLoad.lookupLive(mrec.instanceID,mrec.templateID,live);
                        Building* lamp=registered?SavedHandle(live).getBuilding():NULL;
                        std::ostringstream detail;detail<<"DECK_LIGHT_PENDING uid="<<mrec.instanceID<<" registered="<<registered
                            <<" live="<<(lamp!=NULL)<<" expectedY="<<DeckLoadIdentity::SavedWorld(g_loadSnapshot,mrec.localPosition).y;
                        if(lamp && !lamp->isDestroyed() && VehicleUID(lamp)==mrec.instanceID)
                            detail<<" physical="<<lamp->isPhysical()<<" actual="<<lamp->pos<<" class="<<int(lamp->classType)
                                <<" mounted="<<!lamp->getMountedBuilding().isNull();
                        Record(detail.str());
                    }
                    mev<<"DECK_LOAD_BUILDING_MISSING uid="<<mrec.instanceID<<" template="<<mrec.templateID
                       <<" saved="<<mrec.identity.container<<":"<<mrec.identity.index
                       <<" local=("<<mrec.localPosition.x<<","<<mrec.localPosition.y<<","<<mrec.localPosition.z<<")"
                       <<" rotation=("<<mrec.lw<<","<<mrec.lx<<","<<mrec.ly<<","<<mrec.lz<<")";
                    Record(mev.str());
                }
            }
            if(!timedOut && pendingBuildings>0 && g_loadRecoveryTime<waitLimit) { RefreshLoadProtection(b); return; }
        }
        if(!boundNow && !timedOut) RefreshLoadProtection(b);
        const bool quiet=ou->physics && ou->physics->queuesAreClearMT() && ou->navmesh && ou->navmesh->generator && !ou->navmesh->isGenerating();
        if(!timedOut)
        {
            if(ou->isPaused() || !quiet || !b->isPhysical()) { g_loadRecoveryQuiet=0; return; }
            if(!g_loadRecoveryDispatched)
            {
                const bool boundShip=!boundNow && OwnVehicle(b) && g_loadBuildingsLogged &&
                    g_loadJobsRemapped && !g_loadMissingBuildingsCount;
                if(g_loadRecoveryTime<(boundShip?.25f:1.0f) || !RequestDeckZoneGeneration()) return;
                g_loadRecoveryDispatched=true; g_loadRecoveryQuiet=0;
                Record("DECK_LOAD_NAV_REQUESTED: native full-zone rebuild queued with saved elevated references."); return;
            }
            size_t passedSeeds=0;
            for(size_t i=0;i<g_loadSnapshot.seeds.size();++i)
            {
                const Vector p=PositionOf(b)+g_loadSnapshot.seeds[i];
                if(ProbeNavigation(Ogre::Vector3(static_cast<float>(p.x),static_cast<float>(p.y),static_cast<float>(p.z))).accepted)
                    ++passedSeeds;
            }
            if(!g_loadSnapshot.seeds.empty())
            {
                if(passedSeeds==0) { g_loadRecoveryQuiet=0; return; }
                if(passedSeeds<g_loadSnapshot.seeds.size() && !g_loadPartialLogged)
                {
                    g_loadPartialLogged=true;
                    std::ostringstream pev;
                    pev<<"DECK_LOAD_SEEDS_PARTIAL passed="<<passedSeeds<<" total="<<g_loadSnapshot.seeds.size();
                    Record(pev.str());
                }
            }
            g_loadRecoveryQuiet+=interval;
            if(g_loadRecoveryQuiet<0.5f) return;
        }
        else
        {
            Record("DECK_LOAD_RECOVERY_TIMEOUT: forcing best-effort passenger transfer and releasing load protection.");
        }
        std::vector<Passenger> passengers;
        size_t skipped=0,unloaded=0;
        for(size_t i=0;i<g_loadSnapshot.people.size();++i)
        {
            const DeckSave::Person& saved=g_loadSnapshot.people[i];
            const hand h=SavedHandle(saved.identity); Character* c=h.getCharacter();
            if(!c || !c->getMovement()) { ++unloaded; continue; }
            if(c->getFaction()!=ou->player->getFaction() || TemplateID(c)!=saved.templateID || c->isDead() || c->isBeingCarried() || c->isRagdoll())
            { ++skipped; continue; }
            Passenger p; p.character=h; p.floor=saved.floor;
            const Ogre::Vector3 current=c->getMovement()->getPosition(); p.source=Vector(current.x,current.y,current.z);
            p.destination=PositionOf(b)+saved.localPosition;
            // The saved member may have been snapped onto a lower surface. Do
            // not reclaim a member who has since travelled far away or above it.
            if(!DeckSave::Recoverable(p.source,p.destination))
            {
                // A raised idle pose can also be present at the first load
                // check. Wait until the public room has been rebuilt and
                // require the original floor before admitting this exception.
                Vector foot,nav;
                if(timedOut || !PassengerTransfer::RaisedAtTransfer(p.destination,p.source) ||
                   !InteriorCrewFloor(DeckContext(),b,c->getMovement(),foot,nav) ||
                   !DeckCharacterPolicy::OnSurface(foot,p.destination))
                { ++skipped; continue; }
                p.destination=foot;
                Record("DECK_LOAD_CREW_RAISED verified=1");
            }
            const Ogre::Vector3 dest(static_cast<float>(p.destination.x),static_cast<float>(p.destination.y),static_cast<float>(p.destination.z));
            if(!ProbeNavigation(dest).accepted)
            {
                Ogre::Vector3 fallbackPos;
                NavigationProbe fallbackNav;
                if(FindLoadFallbackNavigation(b,dest,fallbackPos,fallbackNav))
                    p.destination=Vector(fallbackPos.x,fallbackPos.y,fallbackPos.z);
                else if(!timedOut)
                { g_loadRecoveryQuiet=0; return; }
            }
            passengers.push_back(p);
        }
        if(!timedOut && unloaded && g_loadRecoveryTime<8.0f) return;
        if(!timedOut && !g_missingNativeCrew.empty())
        {
            try { RecoverMissingCrew(b,passengers); }
            catch(...) { Record("DECK_LOAD_CREW_REJECT reason=unavailable"); }
        }
        g_missingNativeCrew.clear();g_crewRoomRemaps.clear();
        g_passengers.swap(passengers);
        TransferPassengers(timedOut); // Exactly once, after navigation is verified (or timeout fallback).
        InspectDeckCoverage(b);
        g_deckDiag.setNavCoverageMissing(g_coverageMissing);
        std::ostringstream coverageEvent; coverageEvent<<"DECK_LOAD_COVERAGE_RESULT samples="<<g_coverageLocal.size()
            <<" checked="<<g_coverageChecked<<" missing="<<g_coverageMissing; Record(coverageEvent.str());
        ReleaseLoadProtection(timedOut?"load recovery timeout fallback; native locomotion resumed":"verified deck bound; native locomotion resumed");
        g_loadRecoveryPending=false;
        RefreshPublicNavIsolation(b);
        if(!AllowShipInPublicNavMesh()) g_publicNavPurgePending=true;
        if((g_loadSnapshot.hasPilot || g_loadSnapshot.remote || g_loadSnapshot.moored) && OwnVehicle(b))
            RestoreHelmAfterLoad(b);
        std::ostringstream event; event<<"DECK_LOAD_COMPLETE passengers="<<g_passengers.size()<<" skipped="<<skipped<<" unloaded="<<unloaded<<" timedOut="<<(timedOut?1:0); Record(event.str());
        std::wostringstream caption; caption<<L"读档恢复完成：已恢复 "<<g_passengers.size()<<L" 名乘员；请测试甲板行走。";
        if(skipped || unloaded) caption<<L" 另有 "<<(skipped+unloaded)<<L" 名未恢复。";
        if(g_coverageMissing) caption<<L" 仍有 "<<g_coverageMissing<<L" 个甲板采样点缺导航，请查看采样图。";
        if(g_loadMissingBuildingsCount>0)
            caption<<L" 警告："<<g_loadMissingBuildingsCount<<L" 栋甲板建筑未绑定，请打开【诊断】面板或核对日志。";
        SetText(g_status,caption.str());
    }

    void ReconcileLateDeckBuildings(float elapsed)
    {
        if(g_loadRecoveryPending || g_lateReconcileStopped || g_loadMissingBuildingsCount==0 || g_loadSnapshot.buildings.empty()) return;
        const float dt=elapsed>0?(elapsed>1?1:elapsed):0;
        g_lateReconcileTick+=dt;
        if(g_lateReconcileTick<0.5f) return;
        g_lateReconcileTick=0;
        if(FlightMotionActive() || g_sync.busy()) return;
        Building* b=g_target.getBuilding();
        if(!SavedPlatformMatches(b) || !b->isPhysical()) return;
        const Ogre::Quaternion q=b->getOrientation();
        if(!DeckSave::PoseMatches(g_loadSnapshot,PositionOf(b),q.w,q.x,q.y,q.z))
        {
            g_lateReconcileStopped=true;
            return;
        }
        size_t boundBuildings=0,pendingBuildings=0;
        std::vector<DeckSave::BuildingRecord> missingBuildings;
        std::map<TargetKey,hand> remappedBuildings;
        bool zoneUnloaded=false;
        RestoreSavedDeckBuildings(b,g_loadSnapshot,boundBuildings,pendingBuildings,&missingBuildings,&zoneUnloaded,&remappedBuildings);
        if(pendingBuildings<g_loadMissingBuildingsCount)
        {
            const size_t recovered=g_loadMissingBuildingsCount-pendingBuildings;
            g_loadMissingBuildingsCount=pendingBuildings;
            PublishLoadMissingDiagnostics(pendingBuildings,missingBuildings);
            std::vector<Building*> boundChildren;
            GetCachedDeckChildBuildings(b,reinterpret_cast<intptr_t>(GetModuleHandleW(NULL)),boundChildren,true);
            RepairDeckChildUsageNodesY(b,boundChildren);
            if(!remappedBuildings.empty())
                RemapSavedDeckCharacterJobs(b,remappedBuildings);
            std::ostringstream ev;
            ev<<"DECK_LOAD_LATE_RECONCILED recovered="<<recovered<<" bound="<<boundBuildings
              <<" pending="<<pendingBuildings<<" total="<<g_loadSnapshot.buildings.size();
            Record(ev.str());
            if(pendingBuildings==0)
            {
                Record("DECK_LOAD_MISSING_CLEARED all deck buildings recovered after late zone stream");
                SetText(g_status,L"晚到区块建筑已全部恢复绑定，缺楼告警已解除。");
            }
        }
    }

    void Refresh()
    {
        if (!InGame()) return;
        ControlledBuilding();RefreshDriver();
        if(!g_diagnostics) return;
        SetText(g_selection, L"当前选中（候选）：\n" + TargetName(SelectedBuilding()));
        Building* b = ControlledBuilding();
        SetText(g_controlled, b ? L"正在控制（已锁定）：\n" + TargetName(b) : L"正在控制：未锁定\n先选择建筑，再点“锁定选中目标”。");
        const bool enabled = b && !ControlsBlocked();
        if(g_independentButton) g_independentButton->setEnabled(enabled && g_independentReady && !g_follow.active());
        if(g_probeButton) g_probeButton->setEnabled(enabled && g_independentReady && g_probeReady && !g_follow.active());
        const bool deckControls=b && DeckCharacterActive() && Ready() && !g_sync.busy() && !g_loadRecoveryPending && !g_independent.busy();
        for (size_t i = 0; i < g_moveButtons.size(); ++i) g_moveButtons[i]->setEnabled(enabled || deckControls);
        if (g_undoButton) g_undoButton->setEnabled(enabled && g_session.canUndo());
        if (g_releaseButton) g_releaseButton->setEnabled(enabled && !g_follow.active());
        if (g_lockButton) g_lockButton->setEnabled(!ControlsBlocked() && !g_follow.active());
        if (g_syncButton) g_syncButton->setEnabled(enabled && g_hooksReady);
        if (g_autoButton) g_autoButton->setEnabled(!ControlsBlocked());
        if(g_followButton) g_followButton->setEnabled(g_followHookReady && !ControlsBlocked() && !g_follow.active());
        if(g_follow.active())
        {
            std::wostringstream text; text<<L"随行乘员："<<g_passengers.size()<<L" 名；暂时固定，同步结束后可走动。";
            SetText(g_passengerStatus,text.str());
        }
        if(g_trialButton) g_trialButton->setEnabled(enabled && !g_follow.active());
        if(g_stopTrialButton) g_stopTrialButton->setEnabled(g_trial.active());
        SetText(g_syncStatus, SyncCaption());
        if (b)
        {
            const Vector delta = PositionOf(b) - g_session.origin();
            std::wostringstream text;
            text << std::fixed << std::setprecision(1) << L"相对起点：前 " << delta.dot(g_session.forward())
                << L"  右 " << delta.dot(g_session.right()) << L"  上 " << delta.y;
            SetText(g_position, text.str());
        }
        else SetText(g_position, L"相对起点：尚未锁定目标");
    }

#include "VehicleStreamingRuntime.inc"
#include "VehicleRuntime.inc"
#include "VehicleInteractionRuntime.inc"
#include "VehicleGroundRuntime.inc"
#include "VehicleAltitudeRuntime.inc"
#include "VehicleTerrainFlightRuntime.inc"
#include "VehicleGangwayRuntime.inc"
    bool ShouldUsePrivateDeckPoint(const Ogre::Vector3& p)
    {
        if(!WorldLive() || ou->isLoadingFromASaveGame() || GangwayGlobalWalkable()) return false;
        if(InterlockedCompareExchange(&NativeDeckCharacter::registry.enabled,0,0)==0) return false;
        if(!Vector(p.x,p.y,p.z).finite()) return false;
        Building* b=g_target.getBuilding();
        if(!OwnVehicle(b)) return false;
        return PointInsideVehicleBuildXZ(b,p,160.0) && p.y>=VehicleDeckMinY(b) && p.y<=VehicleDeckMaxY(b);
    }
    int GlobalDeckPathExistsFallback(NavMesh* n,HavokCharacter* h,const Ogre::Vector3& goal)
    {
        try
        {
            if(!n || !ou || n!=ou->navmesh || !h || h->currentFace==0xFFFFFFFF || ou->navmesh->isGenerating())
                return 0;
            if(!Vector(goal.x,goal.y,goal.z).finite()) return 0;
            Building* b=g_target.getBuilding();
            if(!OwnVehicle(b)) return 0;
            if(!PointInsideVehicleBuildXZ(b,goal,160.0) || goal.y<VehicleDeckMinY(b) || goal.y>VehicleDeckMaxY(b))
                return 0;
            if(!n->validateFaceKey(h->currentFace)) return 0;
            Ogre::Vector3 nearPt=goal;
            unsigned int goalKey=0xFFFFFFFF;
            n->getClosestPoint(goal,18.0f,0.0f,false,nearPt,goalKey);
            if(goalKey==0xFFFFFFFF || !n->validateFaceKey(goalKey)) return 0;
            if(fabs(nearPt.y-goal.y)>36.0f) return 0;
            const float dx=nearPt.x-goal.x, dz=nearPt.z-goal.z;
            if(dx*dx+dz*dz>1296.0f) return 0;
            NavPathExistsFn fn=ResolveNavPathExists();
            return (fn && fn(n,h->currentFace,goalKey))?1:0;
        }
        catch(...) { return 0; }
    }
    void ResetTerrainFollowRuntime(bool resetTarget)
    {
        if(g_terrainFollowOwnsAltitude && g_freeFlight.altitudeActive()) g_freeFlight.cancelAltitude();
        if(g_terrainFollowThrottled) { g_freeFlight.setSpeed(g_driveSpeed);g_terrainFollowThrottled=false; }
        g_terrainFollowOwnsAltitude=false;g_terrainFollowAction=VehicleTerrainFollow::HOLD;g_terrainFollowClock=1.0f;
        g_terrainFollowDescentCooldown=0.0f;g_terrainFollowAdvisedSpeed=0.0;g_terrainFollowClimbLoad=0.0f;
        if(resetTarget) { g_canyonClimbHoldTimer=0.0f;g_canyonEscapeReverseUntil=0;g_routeLiftBurstStamp=0;g_routeLiftBurstCount=0;g_terrainFollowTargetSet=false;g_terrainFollowTargetAGL=VehicleTerrainFollow::DEFAULT_CRUISE_AGL; }
    }
    void UpdateTerrainFollow(float elapsed)
    {
        const bool eligible=g_terrainFollowEnabled && InGame() && !ou->isPaused() &&
            g_altPhase==ALT_IDLE && !g_avoidanceClimb &&
            g_collisionNotice.empty() && g_freeFlight.active() &&
            g_freeFlight.mode()==DeckDrive::DESTINATION && !g_freeFlight.braking();
        if(!eligible)
        {
            if(g_terrainFollowThrottled) { g_freeFlight.setSpeed(g_driveSpeed);g_terrainFollowThrottled=false; }
            if(!g_terrainFollowEnabled && g_terrainFollowOwnsAltitude && g_freeFlight.altitudeActive()) g_freeFlight.cancelAltitude();
            g_terrainFollowOwnsAltitude=false;g_terrainFollowAction=VehicleTerrainFollow::HOLD;g_terrainFollowClock=1.0f;
            g_terrainFollowAdvisedSpeed=0.0;g_terrainFollowClimbLoad=0.0f;
            return;
        }
        const float simDt=VehicleSimDt(elapsed);
        if(g_terrainFollowDescentCooldown>0.0f && simDt>0.0f)
            g_terrainFollowDescentCooldown=(std::max)(0.0f,g_terrainFollowDescentCooldown-simDt);
        if(g_canyonClimbHoldTimer>0.0f && simDt>0.0f)
            g_canyonClimbHoldTimer=(std::max)(0.0f,g_canyonClimbHoldTimer-simDt);
        g_terrainFollowClock+=simDt;
        if(g_terrainFollowClock<0.10f) return;
        g_terrainFollowClock=0;

        Building* b=g_target.getBuilding();
        if(!OwnVehicle(b) || !b->isPhysical()) return;
        Vector ref;
        if(!DeckReference(b,ref)) return;
        const Vector toGoal(g_freeFlight.goal().x-b->pos.x,0,g_freeFlight.goal().z-b->pos.z);
        const double rem=DeckCruise::Length(toGoal);
        if(rem<15.0)
        {
            if(g_terrainFollowThrottled) { g_freeFlight.setSpeed(g_driveSpeed);g_terrainFollowThrottled=false; }
            g_terrainFollowAction=VehicleTerrainFollow::HOLD;
            g_terrainFollowAdvisedSpeed=0.0;g_terrainFollowClimbLoad=0.0f;
            return;
        }
        const Vector goalDir=toGoal*(1.0/rem);
        Vector headingDir=goalDir;
        {
            const Vector curVel(g_freeFlight.velocity().x,0,g_freeFlight.velocity().z);
            const double spd=DeckCruise::Length(curVel);
            if(spd>2.0) headingDir=curVel*(1.0/spd);
            else
            {
                const Ogre::Vector3 bow=b->getOrientation()*Ogre::Vector3::UNIT_Z;
                const Vector bowH(bow.x,0,bow.z);
                const double bowLen=DeckCruise::Length(bowH);
                if(bowLen>1e-4)
                {
                    Vector unit=bowH*(1.0/bowLen);
                    if(g_freeFlight.reversing()) unit=unit*(-1.0);
                    headingDir=unit;
                }
            }
        }
        const bool dualDir=(headingDir.x*goalDir.x+headingDir.z*goalDir.z<0.94);
        const Vector rightGoal(-goalDir.z,0,goalDir.x);
        const Vector rightHead(-headingDir.z,0,headingDir.x);
        const bool skyFortress=TemplateID(b)=="100005-FloatingBaseMovementLab.mod";
        const Ogre::Aabb box=b->getAABB();
        const double hullBottomOffset=skyFortress?VehicleAltitude::SKY_BELLY_OFFSET
            :(ValidBounds(box)?(box.mCenter.y-box.mHalfSize.y-b->pos.y):0.0);
        const double deckOffset=ref.y-b->pos.y;
        const double halfW=ValidBounds(box)?(std::min)(90.0,(std::max)(25.0,(std::max)(static_cast<double>(box.mHalfSize.x),static_cast<double>(box.mHalfSize.z)))):40.0;
        const double clampedAGL=VehicleTerrainFollow::ClampCruiseAGL(g_terrainFollowTargetAGL);

        std::vector<VehicleTerrainFollow::ProfileSample> profile;
        profile.reserve(48);
        if(skyFortress)
        {
            double minimum=0;
            if(FlightDeckMinimumRoot(b,minimum))
                profile.push_back(VehicleTerrainFollow::ProfileSample(0.0,VehicleDeckTerrain::SkyPeakFromMinimum(minimum)));
        }

        const double hullStart=skyFortress?-480.0:0.0;
        const double bowReach=skyFortress?638.0:halfW;
        const double lookahead=VehicleTerrainFollow::DenseLookahead(g_driveSpeed);
        const double endLead=(std::min)(lookahead,rem+80.0);
        const int lanes=skyFortress?2:1;

        for(double lead=hullStart;lead<=endLead+1.0;)
        {
            const double cappedLead=(lead<=0.0)?lead:(std::min)(lead,endLead);
            const double along=bowReach+cappedLead;
            double maxH=-1e18;
            bool sampleValid=false;
            for(int lat=-lanes;lat<=lanes;++lat)
            {
                const double lateral=skyFortress?VehicleTerrainFollow::SkyLateral(lat):(lat*halfW);
                const Vector p=Vector(b->pos.x,0,b->pos.z)+goalDir*along+rightGoal*lateral;
                double h=0;bool wet=false;
                if(GroundSurface(p,h,wet) && (!sampleValid || h>maxH)) { maxH=h;sampleValid=true; }
                if(dualDir && cappedLead>=-160.0 && cappedLead<=480.0)
                {
                    const Vector p2=Vector(b->pos.x,0,b->pos.z)+headingDir*along+rightHead*lateral;
                    double h2=0;bool wet2=false;
                    if(GroundSurface(p2,h2,wet2) && (!sampleValid || h2>maxH)) { maxH=h2;sampleValid=true; }
                }
            }
            if(sampleValid)
                profile.push_back(VehicleTerrainFollow::ProfileSample(cappedLead,maxH));
            if(cappedLead>=endLead-0.5 && lead>0.0) break;
            lead+=(lead<0.0)?160.0:80.0;
        }
        if(profile.empty()) return;

        VehicleTerrainFollow::ProfileInput pin;
        pin.rootY=b->pos.y;
        pin.deckOffsetY=deckOffset;
        pin.hullBottomOffsetY=hullBottomOffset;
        pin.targetDeckAGL=clampedAGL;
        pin.nominalSpeed=g_driveSpeed;
        pin.currentSpeed=g_freeFlight.horizontalSpeed();
        pin.previousAdvisedSpeed=g_terrainFollowAdvisedSpeed>0.0?g_terrainFollowAdvisedSpeed:g_driveSpeed;
        pin.remainingDistance=rem;
        pin.descentHoldRemaining=g_terrainFollowDescentCooldown;
        pin.samples=&profile[0];
        pin.sampleCount=profile.size();

        const VehicleTerrainFollow::Plan plan=VehicleTerrainFollow::EvaluateProfile(pin);
        g_terrainFollowAdvisedSpeed=plan.advisedSpeed;
        g_terrainFollowClimbLoad=plan.climbLoad;

        if(plan.speedThrottled)
        {
            g_freeFlight.setSpeed(plan.advisedSpeed);
            g_terrainFollowThrottled=true;
        }
        else if(g_terrainFollowThrottled)
        {
            g_freeFlight.setSpeed(g_driveSpeed);
            g_terrainFollowThrottled=false;
        }

        if(plan.action==VehicleTerrainFollow::CLIMB)
            g_terrainFollowDescentCooldown=static_cast<float>(VehicleTerrainFollow::DESCENT_HOLD_SECONDS);

        if((g_freeFlight.holdClearance() || g_canyonClimbHoldTimer>0.0f) && plan.action==VehicleTerrainFollow::DESCEND)
        {
            if(g_terrainFollowOwnsAltitude && g_freeFlight.altitudeActive()) g_freeFlight.cancelAltitude();
            g_terrainFollowOwnsAltitude=false;g_terrainFollowAction=VehicleTerrainFollow::HOLD;return;
        }
        if(plan.action==VehicleTerrainFollow::CLIMB || plan.action==VehicleTerrainFollow::DESCEND)
        {
            const bool userManualAlt=g_freeFlight.altitudeActive() && !g_terrainFollowOwnsAltitude;
            if(userManualAlt && !(plan.action==VehicleTerrainFollow::CLIMB && plan.targetRootY>g_freeFlight.altitudeGoal()+3.0))
                return;
            if(!g_freeFlight.altitudeActive() || !g_terrainFollowOwnsAltitude ||
                fabs(g_freeFlight.altitudeGoal()-plan.targetRootY)>3.0 || g_terrainFollowAction!=plan.action)
            {
                if(g_freeFlight.setAltitude(PositionOf(b),plan.targetRootY,plan.verticalRate,false,false,true))
                {
                    const bool changed=(g_terrainFollowAction!=plan.action);
                    g_terrainFollowOwnsAltitude=true;
                    g_terrainFollowAction=plan.action;
                    const DWORD now=GetTickCount();
                    if((changed && g_diagnostics) || static_cast<DWORD>(now-g_terrainFollowLogStamp)>=(g_diagnostics?2000UL:5000UL))
                    {
                        g_terrainFollowLogStamp=now;
                        double maxTerrain=-1e18;
                        for(size_t si=0;si<profile.size();++si) if(profile[si].terrainY>maxTerrain) maxTerrain=profile[si].terrainY;
                        std::ostringstream ev;
                        ev<<"VEHICLE_TERRAIN_FOLLOW action="<<plan.action<<" targetRootY="<<plan.targetRootY
                          <<" maxTerrain="<<maxTerrain<<" rootY="<<pin.rootY<<" deckGoal="<<pin.targetDeckAGL
                          <<" actualSpeed="<<pin.currentSpeed<<" rate="<<plan.verticalRate
                          <<" speed="<<plan.advisedSpeed<<" throttled="<<(plan.speedThrottled?1:0)
                          <<" climbLoad="<<plan.climbLoad;
                        Record(ev.str());
                    }
                }
            }
        }
        else
        {
            if(g_terrainFollowOwnsAltitude && !g_freeFlight.altitudeActive()) g_terrainFollowOwnsAltitude=false;
            g_terrainFollowAction=VehicleTerrainFollow::HOLD;
        }
    }
#include "VehicleStationRuntime.inc"
    volatile LONG g_batteryTurns=0;
#include "DeckWorkRuntime.inc"
#include "DeckCrewRescue.inc"
#include "VehicleDashboardRuntime.inc"
#include "VehicleVisualsRuntime.inc"

    void LockTarget(MyGUI::WidgetPtr)
    {
        try { RequestVehicle(SelectedBuilding()); }
        catch(const std::exception& error) { ReportException(error); }
    }

    void ReleaseTarget(MyGUI::WidgetPtr)
    {
        if (ControlsBlocked() || g_follow.active()) return;
        ClearTarget();
        g_sync.clear();
        Status(L"已解除锁定。再次锁定时，会重新记录起点。", "UNLOCK; current position retained.");
        Refresh();
    }

    std::string FormatStep(double value)
    {
        std::ostringstream text;
        text << std::setprecision(6) << value;
        return text.str();
    }

    bool ReadStep(double& step, bool normalize)
    {
        if (!g_stepField || !MovementControls::ParseStep(g_stepField->getOnlyText().asUTF8(), step))
        { Status(L"步长请输入 0.1～100 之间的数字。", "Rejected: invalid step input."); return false; }
        if (normalize) g_stepField->setOnlyText(MyGUI::UString(FormatStep(step)));
        return true;
    }


    void StepAccept(MyGUI::EditBox*)
    {
        double step;
        if (ReadStep(step, true)) Status(L"步长已更新，下一次移动立即使用。", "STEP " + FormatStep(step));
    }

    void AdjustStep(bool increase)
    {
        double step;
        if (!ReadStep(step, false)) return;
        step += (increase ? 1 : -1) * (step < 1.0 ? 0.1 : 1.0);
        if (step < MovementControls::MIN_STEP) step = MovementControls::MIN_STEP;
        if (step > MovementControls::MAX_STEP) step = MovementControls::MAX_STEP;
        g_stepField->setOnlyText(MyGUI::UString(FormatStep(step)));
        Status(L"步长已更新。也可以直接在输入框里填写数字。", "STEP " + FormatStep(step));
    }
    void StepDown(MyGUI::WidgetPtr) { AdjustStep(false); }
    void StepUp(MyGUI::WidgetPtr) { AdjustStep(true); }

    void TogglePassengerFollow(MyGUI::WidgetPtr)
    {
        if(!g_followHookReady || ControlsBlocked() || g_follow.active()) return;
        const std::map<TargetKey,SpatialState>::const_iterator state=g_spatial.find(TargetKey(g_target));
        if(state!=g_spatial.end() && state->second.dirty)
        { Status(L"请先完成当前位置的同步，再切换随行实验。","FOLLOW_TOGGLE_REJECTED: platform has unsynchronized edits."); return; }
        g_followEnabled=!g_followEnabled;
        SetText(g_followButton,g_followEnabled?L"随行实验：开":L"随行实验：关");
        Status(g_followEnabled?L"随行实验已开：移动时暂时固定乘员，停稳同步后恢复行走。":L"随行实验已关：使用同步完成后的一次搬运。",
            g_followEnabled?"FOLLOW_ENABLED: immediate transfer and temporary locomotion hold; not free walking during travel.":"FOLLOW_DISABLED: original one-time transfer retained.");
    }

    bool ApplyPosition(Building* b, const Vector& to, const char* action, bool remember,bool flightStep=false)
    {
        if(GroundLocked() || StationLocked()) return false;
        const bool flightAllowed=flightStep && !g_loadRecoveryPending && !g_sync.busy() && g_sync.phase()!=StationarySync::FAILED;
        if ((ControlsBlocked() && !flightAllowed) || !b || !b->rootNode) return false;
        if (!RememberSpatialState(b))
        { Status(L"原碰撞数据尚未就绪，请稍候再移动。", "MOVE_REJECTED: no valid spatial baseline."); return false; }
        const Vector before = PositionOf(b);
        const Ogre::Vector3 destination(static_cast<float>(to.x), static_cast<float>(to.y), static_cast<float>(to.z));
        if (!_finite(destination.x) || !_finite(destination.y) || !_finite(destination.z))
        { Status(L"移动后的坐标超出范围，未执行。", "Rejected: destination not finite."); return false; }
        float offset, ground;
        if (!PlacementOffset(destination, offset, ground))
        { Status(L"目标位置的地面高度未就绪，未执行移动。", "MOVE_REJECTED: invalid destination ground/height offset."); return false; }
        const float offsetBefore = b->heightAboveGround;
        Ogre::SceneNode* node = b->rootNode;
        Ogre::SceneManager* scene = node->getCreator();
        if (!scene)
        { Status(L"目标的场景管理器未就绪，未执行移动。", "Rejected: missing scene manager."); return false; }
        const Ogre::Vector3 nodeBefore = node->getPosition();
        const bool wasStatic = node->isStatic();
        const SpatialState& baseline=g_spatial.find(TargetKey(g_target))->second;
        const Ogre::Vector3 previousRequest=g_syncRequestedPosition;
        g_syncRequestedPosition=destination;
        if(g_followEnabled && !PreparePassengerFollow(baseline))
        { g_syncRequestedPosition=previousRequest; return false; }
        if (remember) g_session.remember(before);
        if(!g_follow.active()) ClearPassengers();
        // Movement updates graphics immediately. The explicit sync button rebuilds
        // collision/navigation once the user finishes positioning the structure.
        node->translate(destination - b->pos, Ogre::Node::TS_WORLD);
        b->pos = destination;
        b->heightAboveGround = offset;
        b->notifyChange();
        // Ogre 2.x does not update static transforms/instance batches each frame.
        // Use the documented SceneManager entry point, which cascades through
        // descendants and invalidates their bounds and static render batches.
        // This updates render data, not Kenshi's PhysX actors or navigation.
        scene->notifyStaticDirty(node);
        g_spatial.find(TargetKey(g_target))->second.dirty = true;
        g_sync.clear();
        g_auto.moved();
        if(g_follow.active())
        {
            PublishPassengerFollow(b);
            PinPassengerFollowNow();
            std::ostringstream followEvent; followEvent<<"FOLLOW_STEP passengers="<<g_passengers.size()<<" platform="<<b->pos;
            if(!flightStep) Record(followEvent.str());
        }
        const Ogre::Vector3 nodeAfter = node->getPosition();
        unsigned int instanceCount = 0;
        if (b->physical)
            for (unsigned int i = 0; i < b->physical->staticEnts.size(); ++i)
                if (b->physical->staticEnts[i] && b->physical->staticEnts[i]->instanced) ++instanceCount;
        std::ostringstream event;
        event << std::fixed << std::setprecision(4) << action << " name=" << b->getName()
            << " handle=" << g_target.index << ':' << g_target.serial
            << " before=(" << before.x << ',' << before.y << ',' << before.z << ") after=("
            << b->pos.x << ',' << b->pos.y << ',' << b->pos.z << ')'
            << " nodeBefore=(" << nodeBefore.x << ',' << nodeBefore.y << ',' << nodeBefore.z << ')'
            << " nodeAfter=(" << nodeAfter.x << ',' << nodeAfter.y << ',' << nodeAfter.z << ')'
            << " rootStatic=" << wasStatic << " instancedParts=" << instanceCount
            << " staticRefresh=1 ground=" << ground << " heightOffsetBefore=" << offsetBefore
            << " heightOffsetAfter=" << offset;
        if(!flightStep) Record(event.str());
        return true;
    }


    void FinishTrialFlight(const char* reason,bool synchronize)
    {
        g_trial.stop();
        std::ostringstream event; event<<"TRIAL_FLIGHT_END reason="<<reason<<" travelled="<<g_trial.travelled(); Record(event.str());
        const std::map<TargetKey,SpatialState>::const_iterator state=g_spatial.find(TargetKey(g_target));
        if(synchronize && state!=g_spatial.end() && state->second.dirty)
        {
            // Queue through the existing scheduler: a direct SyncTarget call
            // would cancel this request if native physics/navigation is busy.
            g_auto.moved();
            SetText(g_status,L"试航已停止，已排队同步甲板；请保持 1 倍速，完成后恢复行走。");
        }
    }

    void StopTrialFlight(MyGUI::WidgetPtr)
    {
        try { if(g_trial.active()) FinishTrialFlight("manual stop",true); }
        catch(const std::exception& error) { FailSync(error.what()); }
    }

    void StartTrialFlight(MyGUI::WidgetPtr)
    {
        try
        {
            if(GroundLocked() || StationLocked() || ControlsBlocked() || !Ready() || !g_session.active()) return;
            Building* b=ControlledBuilding(); if(!ValidateTarget(b)) return;
            const std::map<TargetKey,SpatialState>::const_iterator state=g_spatial.find(TargetKey(g_target));
            if(!g_followEnabled || !g_followHookReady || !g_auto.enabled() || g_follow.active() ||
                state==g_spatial.end() || state->second.dirty)
            { SetText(g_status,L"先开启随行实验和自动同步，等平台停稳后再开始试航。"); return; }
            if(!g_trial.begin(PositionOf(b),g_session.forward(),10,50)) return;
            g_trialFirstStep=true; g_trialLogTime=0;
            SetText(g_status,L"短程前航 50，速度 10；乘员暂时固定。可随时点“停航并同步”。");
            Record("TRIAL_FLIGHT_BEGIN distance=50 speed=10 visualHz=30 fixedPassengers=1; free walking during travel is not implemented");
        }
        catch(const std::exception& error) { ReportException(error); }
    }

    void UpdateTrialFlight(float elapsed)
    {
        if(!g_trial.active()) return;
        Building* b=g_target.getBuilding();
        if(!b || b->isDestroyed() || g_loadRecoveryPending || g_sync.busy())
        { FinishTrialFlight("target or reconstruction changed",false); return; }
        if(g_follow.active())
        {
            for(size_t i=0;i<g_followers.size();++i)
                if(!g_followers[i].active || !FollowEligible(g_followers[i].passenger.character.getCharacter()))
                { FinishTrialFlight("passenger state changed",true); return; }
        }
        Vector destination;
        if(!ou->isPaused()) g_trialLogTime+=elapsed>0?(elapsed>1?1:elapsed):0;
        if(!g_trial.tick(elapsed,ou->isPaused(),destination)) return;
        if(!ApplyPosition(b,destination,"TRIAL_FLIGHT_STEP",g_trialFirstStep,true))
        { FinishTrialFlight("movement rejected",false); return; }
        g_trialFirstStep=false;
        // Tick count is not a click count; cruise logs stay bounded independently
        // of GUI frame rate and retain endpoints and periodic progress only.
        if(g_trialLogTime>=0.25f || !g_trial.active())
        {
            g_trialLogTime=0;
            std::ostringstream event; event<<"TRIAL_FLIGHT_SAMPLE travelled="<<g_trial.travelled()<<" platform="<<b->pos
                <<" passengers="<<g_passengers.size(); Record(event.str());
        }
        if(!g_trial.active()) FinishTrialFlight("route complete",true);
    }

    void Move(MovementControls::Direction direction, const wchar_t* name, const char* eventName)
    {
        try
        {
            if (!Ready()) return;
            Building* b = ControlledBuilding();
            if(DeckCharacterActive())
            {
                double distance; Vector next;
                if(b && ReadStep(distance,true) && g_session.destination(PositionOf(b),direction,distance,next))
                { const Vector delta=next-PositionOf(b); const double length=std::sqrt(delta.dot(delta)); if(length>0) BeginDeckRoute(delta*(1.0/length),length); }
                return;
            }
            if(ControlsBlocked()) return;
            if (!g_session.active()) { Status(L"请先点“锁定选中目标”。", "Rejected: no locked target."); return; }
            if (!ValidateTarget(b)) return;
            double step;
            if (!ReadStep(step, true)) return;
            Vector destination;
            if (!g_session.destination(PositionOf(b), direction, step, destination))
            { Status(L"无法计算这次移动，未执行。", "Rejected: invalid destination."); return; }
            if (!ApplyPosition(b, destination, eventName, true)) return;
            SetText(g_status, std::wstring(L"已向") + name + (g_auto.enabled() ? L"移动，停止操作后自动同步。" : L"移动，请点“立即同步”。"));
            Refresh();
        }
        catch (const std::exception& error) { ReportException(error); }
    }
    void Forward(MyGUI::WidgetPtr) { Move(MovementControls::FORWARD, L"前", "MOVE_FORWARD"); }
    void Backward(MyGUI::WidgetPtr) { Move(MovementControls::BACKWARD, L"后", "MOVE_BACKWARD"); }
    void Left(MyGUI::WidgetPtr) { Move(MovementControls::LEFT, L"左", "MOVE_LEFT"); }
    void Right(MyGUI::WidgetPtr) { Move(MovementControls::RIGHT, L"右", "MOVE_RIGHT"); }
    void Up(MyGUI::WidgetPtr) { Move(MovementControls::UP, L"上", "MOVE_UP"); }
    void Down(MyGUI::WidgetPtr) { Move(MovementControls::DOWN, L"下", "MOVE_DOWN"); }

    void ResetPosition(MyGUI::WidgetPtr)
    {
        try
        {
            if(!Ready()) return;
            if(DeckCharacterActive())
            {
                Building* b=ControlledBuilding(); if(!b) return;
                const Vector delta=g_session.origin()-PositionOf(b); const double length=std::sqrt(delta.dot(delta));
                if(length<0.001) { g_drivePointInput.block();FinishFreeFlight("already at origin"); FreeFlightNotice(L"平台已在锁定起点。"); }
                else BeginDeckRoute(delta*(1.0/length),length);
                return;
            }
            if (ControlsBlocked()) return;
            Building* b = ControlledBuilding();
            if (!g_session.active() || !ValidateTarget(b)) return;
            const Vector delta = PositionOf(b) - g_session.origin();
            if (delta.dot(delta) < 1e-8)
            { Status(L"目标已经在本次锁定的起点。", "RESET: already at origin."); return; }
            if (!ApplyPosition(b, g_session.origin(), "RESET_TO_LOCK_ORIGIN", true)) return;
            Status(L"已回到起点，按自动同步开关更新承载。", "Reset completed; spatial sync scheduled according to auto preference.");
            Refresh();
        }
        catch (const std::exception& error) { ReportException(error); }
    }

    void Undo(MyGUI::WidgetPtr)
    {
        try
        {
            if (ControlsBlocked() || !Ready() || !g_session.canUndo()) return;
            Building* b = ControlledBuilding();
            if (!g_session.active() || !ValidateTarget(b)) return;
            const Vector previous = g_session.previous();
            if (!ApplyPosition(b, previous, "UNDO_LAST_STEP", false)) return;
            g_session.finishUndo();
            Status(L"已撤销上一步，按自动同步开关更新承载。", "Undo completed; spatial sync scheduled according to auto preference.");
            Refresh();
        }
        catch (const std::exception& error) { ReportException(error); }
    }

#include "DeckCargoRuntime.inc"
    std::vector<hand> g_watchedLooseItems;
    DWORD g_looseItemCaptureStamp=0;
    DWORD g_looseItemDropStamp=0;
    bool g_looseItemMotionWasActive=false;

    void ClearLooseItemWatch()
    {
        g_watchedLooseItems.clear();g_deckCargo.clear();g_cargoRecovery.clear();
        g_looseItemCaptureStamp=0;
        g_looseItemDropStamp=0;
        g_looseItemMotionWasActive=false;
    }

    bool LooseItemTerrainY(const Ogre::Vector3& pos,double& outTerrainY)
    {
        if(ou && ou->zoneMgr)
        {
            ZoneMap* zone=ou->zoneMgr->getZoneMap(pos);
            if(zone && zone->isLoadedMT() && zone->terrainCollision)
            {
                const double h=zone->getTerrainHeight(pos.x,pos.z);
                if(_finite(h) && h>-100000.0 && h<100000.0) { outTerrainY=h;return true; }
            }
        }
        bool water=false;
        return GroundSurface(Vector(pos.x,0.0,pos.z),outTerrainY,water);
    }

    bool LooseItemSupportedByAnyShip(const Ogre::Vector3& itemPos)
    {
        Building* controlled=g_target.getBuilding();
        if(OwnVehicle(controlled) && controlled->isPhysical())
        {
            float topY=controlled->pos.y+16.0f;
            ComputeVehicleDeckTopY(controlled,itemPos,topY);
            if(PointInsideVehicleBuildXZ(controlled,itemPos,20.0) &&
                itemPos.y>=topY-12.0f && itemPos.y<=topY+160.0f) return true;
        }
        for(std::map<std::string,hand>::const_iterator it=g_vehicles.begin();it!=g_vehicles.end();++it)
        {
            Building* ship=it->second.getBuilding();
            if(!ship || ship==controlled || !OwnVehicle(ship) || !ship->isPhysical()) continue;
            float topY=ship->pos.y+16.0f;
            ComputeVehicleDeckTopY(ship,itemPos,topY);
            if(PointInsideVehicleBuildXZ(ship,itemPos,20.0) &&
                itemPos.y>=topY-12.0f && itemPos.y<=topY+160.0f) return true;
        }
        return false;
    }

    void CaptureDeckLooseItems(Building* b, bool force)
    {
        if(!OwnVehicle(b) || !b->isPhysical() || !InGame() || !ou || !ou->zoneMgr) return;
        const DWORD now=GetTickCount();
        if(!force && g_looseItemCaptureStamp && static_cast<DWORD>(now-g_looseItemCaptureStamp)<800UL) return;
        g_looseItemCaptureStamp=now;
        lektor<RootObject*> found;
        const float radius=(TemplateID(b)=="100005-FloatingBaseMovementLab.mod")?1120.0f:340.0f;
        ou->zoneMgr->itemGrid.getObjects(b->pos,radius,found,256);
        float deckTopY=b->pos.y+16.0f;
        ComputeVehicleDeckTopY(b,b->pos,deckTopY);
        for(unsigned int i=0;i<found.size() && g_watchedLooseItems.size()<512;++i)
        {
            RootObject* ro=found[i];
            if(!ro) continue;
            const hand h=ro->getHandle();
            Item* item=h.getItem();
            if(!item || !item->onGround() || item->isInInventory || item->itemGroup!=NULL ||
                !item->_isPhysical || item->creatingPhysical) continue;
            if(!PointInsideVehicleBuildXZ(b,item->pos,20.0)) continue;
            if(item->pos.y<deckTopY-12.0f || item->pos.y>deckTopY+160.0f) continue;
            double terrY=0.0;
            if(!LooseItemTerrainY(item->pos,terrY) || item->pos.y<=terrY+4.0) continue;
            bool dup=false;
            const TargetKey k(h);
            for(size_t j=0;j<g_watchedLooseItems.size();++j)
                if(TargetKey(g_watchedLooseItems[j])==k) { dup=true;break; }
            if(g_deckCargo.size()<256 && !g_deckCargo.count(k)) TryBindDeckCargo(b,h);
            if(!dup)
            {
                // Old terrain fallback is limited to items positively seen on
                // this deck. An arbitrary airborne stack is not our passenger.
                if(!g_deckCargo.count(k))
                {
                    NativePlatformMotion::TryLock gate;
                    if(!gate.locked() || !ou->physics || !ou->physics->queuesAreClearMT()) continue;
                    physHit floor(true,true,item->pos.y-5);
                    if(!TraceDeckFloor(b,item->pos,0,floor,3.0f) || !floor.hit || floor._traceWasAborted ||
                       !IsDeckHostOrChild(b,floor.hitObject) || floor.normal.y<0.5f) continue;
                }
                g_watchedLooseItems.push_back(h);
            }
        }
    }

    void UpdateDeckLooseItemDrops()
    {
        if(!WorldLive() || ou->isLoadingFromASaveGame() || ou->isPaused() || !ou->zoneMgr) return;
        if(!g_cargoRecovery.empty()) RecoverDeckCargo();
        const bool movingNow=(FlightMotionActive() || g_altPhase==ALT_MOVING || g_altPhase==ALT_LANDING_PLAN || g_yaw.active());
        if(movingNow)
            CaptureDeckLooseItems(g_target.getBuilding(), !g_looseItemMotionWasActive);
        if(!movingNow && !g_deckCargo.empty())
        {
            PublishDeckCargo(g_target.getBuilding());
            g_deckCargo.clear();
        }
        g_looseItemMotionWasActive=movingNow;
        if(g_watchedLooseItems.empty()) return;
        const DWORD now=GetTickCount();
        if(g_looseItemDropStamp && static_cast<DWORD>(now-g_looseItemDropStamp)<300UL) return;
        g_looseItemDropStamp=now;
        size_t droppedCount=0;
        for(size_t i=0;i<g_watchedLooseItems.size();)
        {
            Item* item=g_watchedLooseItems[i].getItem();
            if(!item || !item->onGround() || item->isInInventory || item->itemGroup!=NULL ||
                !item->_isPhysical || item->creatingPhysical)
            {
                g_watchedLooseItems.erase(g_watchedLooseItems.begin()+i);
                continue;
            }
            if(g_deckCargo.count(TargetKey(g_watchedLooseItems[i]))) { ++i;continue; }
            if(LooseItemSupportedByAnyShip(item->pos))
            {
                if(!movingNow) g_watchedLooseItems.erase(g_watchedLooseItems.begin()+i);
                else ++i;
                continue;
            }
            double terrY=0.0;
            if(LooseItemTerrainY(item->pos,terrY) && item->pos.y>terrY+3.0)
            {
                try
                {
                    const Ogre::Vector3 dropPos(item->pos.x,static_cast<float>(terrY+0.5),item->pos.z);
                    const Ogre::Quaternion rot=item->rot;
                    const YesNoMaybe bare(item->existAsBareWeapon?YesNoMaybe::YES:YesNoMaybe::NO);
                    item->deactivate();
                    item->setIsInsideBuilding(hand());
                    item->activate(true,dropPos,rot,true,bare,false);
                    ++droppedCount;
                }
                catch(...) {}
            }
            g_watchedLooseItems.erase(g_watchedLooseItems.begin()+i);
        }
        if(droppedCount>0)
        {
            std::ostringstream ev;
            ev<<"DECK_LOOSE_ITEMS_DROPPED count="<<droppedCount;
            Record(ev.str());
        }
    }

    void UpdateDeckNavAutoRebake()
    {
        static DWORD s_lastNavRebakeCheckMs=0;
        static unsigned long long s_pendingFp=0;
        static DWORD s_pendingSince=0;
        const DWORD now=GetTickCount();
        if(static_cast<DWORD>(now-s_lastNavRebakeCheckMs)<500UL) return;
        s_lastNavRebakeCheckMs=now;
        if(!InGame() || ou->isPaused() || ou->player->isBuildMode() ||
            (ou->player->levelEditor && ou->player->levelEditor->levelEditModeOn)) return;
        if(FlightMotionActive() || g_follow.active() || g_sync.busy() ||
            g_auto.pending() || g_trial.active() || g_loadRecoveryPending || g_observingPassengers ||
            g_followRegistry.count || g_loadHoldRegistry.count) return;
        if(!ou->physics || !ou->physics->queuesAreClearMT() || !ou->navmesh || ou->navmesh->isGenerating()) return;

        UpdateDeckGunModels();
        const bool globalMode=GangwayGlobalWalkable();
        if(globalMode)
        {
            Building* host=GangwayShip();
            if(!OwnVehicle(host) || host!=g_target.getBuilding()) return;
            std::vector<Building*> completed;
            CollectCompletedDeckNavBuildings(host,reinterpret_cast<intptr_t>(GetModuleHandleW(NULL)),completed);
            const unsigned long long currentNavFp=ComputeDeckNavChildFingerprint(host,completed);
            if(currentNavFp!=GangwayGlobalNavFingerprint())
            {
                if(s_pendingFp!=currentNavFp)
                {
                    InvalidateDeckChildCache();
                    s_pendingFp=currentNavFp;
                    s_pendingSince=now;
                    return;
                }
                if(static_cast<DWORD>(now-s_pendingSince)<1000UL) return;
                if(TriggerGlobalDeckNavRebake(host,currentNavFp)) s_pendingFp=0;
            }
            else s_pendingFp=0;
            return;
        }

        if(GangwayOpen()) return;
        if(!DeckCharacterActive() || !g_independentReady || !g_probeReady || !NativeDeckCharacter::ready) return;
        if(g_independent.busy()) return;
        const DeckContext owner=NativeDeckCharacter::registry.get();
        Building* host=owner?owner->platform.getBuilding():NULL;
        if(!OwnVehicle(host) || host!=g_target.getBuilding() || !owner->shared ||
            !owner->sameRotation(host->getOrientation()) ||
            !DeckCharacterPolicy::SamePlatformPose(owner->platformPosition,PositionOf(host))) return;
        std::vector<Building*> completed;
        CollectCompletedDeckNavBuildings(host,owner->api.base,completed);
        const unsigned long long currentNavFp=ComputeDeckNavChildFingerprint(host,completed);
        if(currentNavFp!=owner->shared->navChildFingerprint)
        {
            if(currentNavFp==g_deferredBakeFingerprint && static_cast<DWORD>(now-g_deferredBakeTime)<15000UL &&
                g_deferredBakeOwner.lock()==owner) return;
            if(s_pendingFp!=currentNavFp)
            {
                InvalidateDeckChildCache();
                s_pendingFp=currentNavFp;
                s_pendingSince=now;
                return;
            }
            if(static_cast<DWORD>(now-s_pendingSince)<1000UL) return;
            if(StartIndependentDeckRequest(true,true,true)) s_pendingFp=0;
        }
        else s_pendingFp=0;
    }

    void OnFrame(float elapsed)
    {
        try
        {
            const bool worldLive = WorldLive();
            const bool inGame = worldLive && !ou->isLoadingFromASaveGame();
            const bool hasShip = inGame && (!g_vehicles.empty() || OwnVehicle(g_target.getBuilding()) || HelmPilotingActive() || HelmRecovering());
            const bool showHud = hasShip && !InBuildPreviewMode();
            if (g_window) g_window->setVisible(inGame && g_diagnostics);
            if (g_diagStatusWindow) g_diagStatusWindow->setVisible(inGame && g_diagStatusVisible);
            if (g_auditWindow) g_auditWindow->setVisible(inGame && g_diagnostics && g_session.active() && g_auditVisible);
            if (g_scanWindow) g_scanWindow->setVisible(inGame && g_diagnostics && g_session.active() && g_scanVisible);
            if (g_hudBar) g_hudBar->setVisible(showHud);
            if (g_hudSpeedMenu) g_hudSpeedMenu->setVisible(showHud && g_hudSpeedMenuVisible);
            if (g_hudAltMenu) g_hudAltMenu->setVisible(showHud && g_hudAltMenuVisible);
            if (g_driveWindow) g_driveWindow->setVisible(showHud && g_driveVisible);
            if(g_fleetWindow) g_fleetWindow->setVisible(false);
            if(g_driveLauncher) g_driveLauncher->setVisible(false);
            if (!worldLive) { g_savedRejoins.clear();g_reviewCrewHandoff=false;g_origin.reset();ClearPublicNavIsolation();g_flightCamera.reset();ClearLandingAnchors();CancelGangway(false);ResetStation();ClearLooseItemWatch();g_shipCommandMode=false;g_hudSpeedMenuVisible=false;if(g_hudSpeedMenu) g_hudSpeedMenu->setVisible(false);g_hudAltMenuVisible=false;if(g_hudAltMenu) g_hudAltMenu->setVisible(false);g_diagStatusVisible=false;g_deckDiag.clear();g_diagBackupFolder.clear();g_diagLastRenderedText.clear();if(g_diagStatusWindow) g_diagStatusWindow->setVisible(false);ResetTerrainFollowRuntime(true);if(g_fleetWindow) g_fleetWindow->setVisible(false);HideVehicleMarkers();ClearVehicleVisuals();ClearHelmSession();g_cameraFollowOffset=Vector();if(g_groundWindow) g_groundWindow->setVisible(false);return; }
            if (!inGame) { if(g_fleetWindow) g_fleetWindow->setVisible(false);if(g_groundWindow) g_groundWindow->setVisible(false);if(g_diagStatusWindow) g_diagStatusWindow->setVisible(false);return; }
            UpdateHelm(elapsed);
            UpdateIndependentDeck();
            UpdateDeckNavAutoRebake();
            UpdateDeckLooseItemDrops();
            RefreshVehicleStreaming();
            UpdateVehicleSelection(elapsed);
            UpdateFlightTerrain();
            UpdateDriverInput(elapsed);
            UpdateAltitude();
            UpdateGangway(elapsed);
            UpdateTerrainFollow(elapsed);
            if(!ou->isPaused()) CheckRouteIslands();
            UpdateFreeFlight(elapsed);
            if(!ou->isPaused() && InterlockedExchange(&NativeDeckCharacter::pendingFooting,0))
            {
                const DeckMembers waiting=NativeDeckCharacter::registry.all();
                for(size_t wi=0;wi<waiting.size();++wi) CheckDeckRouteStart(*waiting[wi]);
            }
            UpdateShipAirShadowOnly(g_target.getBuilding());
            TryRunPublicNavPurge(g_target.getBuilding());
            ApplyFlightCameraChange();
            PrepareDeckQueries();
            CompareDeckScene();
            UpdateBuildMountVisuals();
            if(g_cameraReady && (g_cameraAnchor || g_cameraFollow) && ou && ou->player && ou->player->camera)
                SyncFollowedVehicleCamera(ou->player->camera,g_target.getBuilding(),false,Ogre::Vector3::ZERO,0.0,GetTickCount());
            UpdateDeckCharacter(elapsed);
            UpdateStairWork(elapsed);
            UpdateDeckWork(elapsed);
            UpdateLoadRecovery(elapsed);
            ReconcileLateDeckBuildings(elapsed);
            UpdateTrialFlight(elapsed);
            UpdatePassengerFollow(elapsed);
            UpdateSync(elapsed);
            UpdateMoveTraces(elapsed);
            UpdateAutoSync(elapsed);
            ObservePassengers(elapsed);
            UpdateVehicleMarker(elapsed);
            UpdateStation(elapsed);
            UpdateVehicleVisuals(elapsed);
            UpdateGroundSurvey(elapsed);
            RefreshPassengerRoster(elapsed);
            g_auditTime+=elapsed>0?(elapsed>1?1:elapsed):0;
            if(g_auditTime>=0.5f) { g_auditTime=0;if(g_diagnostics && g_auditVisible) InspectPassengerAudit(); }
            if (g_resetNotice)
            {
                if(!g_loadRecoveryPending && !g_session.active())
                    SetText(g_status,g_loadMetadataNotice.empty()?L"已载入存档，请重新选择并锁定目标。":g_loadMetadataNotice);
                g_resetNotice = false;
                g_refreshTime = 1.0f;
            }
            g_refreshTime += elapsed;
            if (g_refreshTime >= 0.2f) { Refresh(); g_refreshTime = 0; }
            g_frameError = false;
        }
        catch (const std::exception& error)
        {
            g_drivePointInput.block();
            if(FlightMotionActive()) FinishFreeFlight("frame exception");
            if(g_loadRecoveryPending) StopLoadRecovery(L"读档恢复遇到错误，已停止搬运，请反馈日志。",error.what());
            if (g_sync.busy() || g_follow.active()) FailSync(error.what());
            if (!g_frameError) { ErrorLog(error.what()); Record("UI refresh failed; see debug log."); }
            g_frameError = true;
        }
    }

    MyGUI::TextBox* Label(MyGUI::Widget* client, float y, float height, const wchar_t* caption)
    {
        MyGUI::EditBox* label = client->createWidgetReal<MyGUI::EditBox>(
            "Kenshi_WordWrapEmpty", 0.04f, y, 0.92f, height, MyGUI::Align::Default);
        label->setEditReadOnly(true);
        label->setEditStatic(true);
        label->setEditMultiLine(true);
        label->setEditWordWrap(true);
        label->setTextAlign(MyGUI::Align::Left | MyGUI::Align::Top);
        label->setCaption(MyGUI::UString(caption));
        return label;
    }

    typedef void (*ClickHandler)(MyGUI::WidgetPtr);
    MyGUI::Button* Button(MyGUI::Widget* client, float x, float y, float width,
        const wchar_t* caption, ClickHandler handler)
    {
        MyGUI::Button* button = client->createWidgetReal<MyGUI::Button>(
            "Kenshi_Button1", x, y, width, 0.062f, MyGUI::Align::Default);
        button->setCaption(MyGUI::UString(caption));button->setNeedKeyFocus(false);
        button->eventMouseButtonClick += MyGUI::newDelegate(handler);
        return button;
    }

    MyGUI::EditBox* DriverField(MyGUI::Widget* client,float x,float y,float width,const char* initial)
    {
        MyGUI::EditBox* field=client->createWidgetReal<MyGUI::EditBox>("Kenshi_EditBox",x,y,width,0.062f,MyGUI::Align::Default);
        field->setEditMultiLine(false);field->setMaxTextLength(32);field->setOnlyText(MyGUI::UString(initial));return field;
    }
    void DriverLabel(MyGUI::Widget* client,float x,float y,float width,const wchar_t* text)
    {
        MyGUI::TextBox* label=client->createWidgetReal<MyGUI::TextBox>("Kenshi_TextboxStandardText",x,y,width,0.062f,MyGUI::Align::Default);
        SetText(label,text);
    }
    MyGUI::Button* VehicleButton(MyGUI::Widget* client,float x,float y,float width,const wchar_t* text,ClickHandler handler)
    {
        MyGUI::Button* button=Button(client,x,y,width,text,handler);
        button->setSize(button->getWidth(),static_cast<int>(client->getHeight()*0.05f));return button;
    }
#include "VehicleDashboardUI.inc"
#include "VehicleHelmRuntime.inc"

    void CreateDriveWindow(MyGUI::Gui* gui,const MyGUI::IntSize& view)
    {
        CreateVehicleDashboard(gui,view);
        for(int i=0;i<32;++i)
        {
            std::ostringstream name;name<<"FloatingBaseVehicleMarker"<<i;
            g_fleetMarkers[i]=gui->createWidget<MyGUI::Button>("PanelEmpty",20,80,280,36,
                MyGUI::Align::Default,"Window",name.str());
            StyleDashboardButton(g_fleetMarkers[i],true);
            g_fleetMarkers[i]->setNeedKeyFocus(false);
            g_fleetMarkers[i]->eventMouseButtonClick+=MyGUI::newDelegate(PickVehicleMarker);
            g_fleetMarkers[i]->setVisible(false);
        }
        g_vehicleMarker=g_fleetMarkers[0];
        g_waypointBadge=gui->createWidget<MyGUI::Widget>("PanelEmpty",20,80,190,26,
            MyGUI::Align::Default,"Window","FloatingBaseWaypointBadge");
        g_waypointBadge->setNeedMouseFocus(false);g_waypointBadge->setNeedKeyFocus(false);g_waypointBadge->setVisible(false);
        g_waypointBadgeBg=g_waypointBadge->createWidgetReal<MyGUI::Widget>("WhiteSkin",0,0,1,1,MyGUI::Align::Stretch);
        g_waypointBadgeBg->setColour(MyGUI::Colour(0.06f,0.11f,0.15f));
        g_waypointBadgeBg->setAlpha(0.76f);
        g_waypointBadgeBg->setNeedMouseFocus(false);g_waypointBadgeBg->setNeedKeyFocus(false);
        g_waypointMarker=g_waypointBadge->createWidgetReal<MyGUI::TextBox>("Kenshi_TextboxStandardText",0.04f,0.08f,0.92f,0.84f,
            MyGUI::Align::Stretch);
        g_waypointMarker->setFontHeight(15);
        g_waypointMarker->setTextAlign(MyGUI::Align::Center);
        g_waypointMarker->setTextColour(MyGUI::Colour(0.45f,0.96f,1.0f));
        g_waypointMarker->setNeedMouseFocus(false);g_waypointMarker->setNeedKeyFocus(false);
        const int gw=view.width>550?520:view.width-40,gh=view.height>680?640:view.height-40;
        g_groundWindow=gui->createWidget<MyGUI::Window>("Kenshi_WindowCX",20,20,gw,gh,
            MyGUI::Align::Default,"Window","FloatingBaseGroundWindow");
        g_groundWindow->setCaption(MyGUI::UString(L"地面预检 · 只检查，不下降"));
        g_groundWindow->setMinSize(gw,gh);g_groundWindow->setMaxSize(gw,gh);
        MyGUI::Widget* groundClient=g_groundWindow->getClientWidget();
        g_groundText=Label(groundClient,0.02f,0.15f,L"刹停后可检查整个平台占地。");
        for(int row=0;row<9;++row) for(int col=0;col<9;++col)
        {
            MyGUI::TextBox* cell=groundClient->createWidgetReal<MyGUI::TextBox>("Kenshi_TextboxStandardText",0.035f+col*0.104f,
                0.20f+row*0.038f,0.10f,0.035f,MyGUI::Align::Default);
            cell->setTextAlign(MyGUI::Align::Center);cell->setNeedMouseFocus(false);g_groundCells[row*9+col]=cell;
        }
        g_groundDetail=Label(groundClient,0.56f,0.27f,L"仅地形估算，自动下降未开放。");
        VehicleButton(groundClient,0.04f,0.86f,0.44f,L"重新检查",RefreshGroundSurvey);
        VehicleButton(groundClient,0.52f,0.86f,0.44f,L"关闭",ToggleGroundWindow);
        g_groundWindow->setVisible(false);
        Record("DRIVE_UI_READY: dedicated fleet selection, automatic navigation/passengers, safe switching, driver default; continuous6-axis and retained native walking");
    }

    void CreateLabWindow()
    {
        MyGUI::Gui* gui = MyGUI::Gui::getInstancePtr();
        if (!gui || g_window) return;
        HMODULE module=NULL;
        if(GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
            reinterpret_cast<LPCWSTR>(&CreateLabWindow),&module))
        {
            wchar_t path[MAX_PATH];const DWORD length=GetModuleFileNameW(module,path,MAX_PATH);
            if(length && length<MAX_PATH)
            {
                wchar_t* name=std::wcsrchr(path,L'\\');
                if(name && !wcscpy_s(name+1,MAX_PATH-(name+1-path),L"settings.ini"))
                    LoadPluginSettings(path);
            }
        }
        MyGUI::RenderManager* renderer = MyGUI::RenderManager::getInstancePtr();
        const MyGUI::IntSize view = renderer ? renderer->getViewSize() : MyGUI::IntSize(1280, 720);
        const int width = view.width > 600 ? 540 : view.width - 40;
        const int height = view.height > 700 ? 640 : view.height - 40;
        g_window = gui->createWidget<MyGUI::Window>("Kenshi_WindowCX",
            view.width - width - 20, 20, width, height, MyGUI::Align::Default,
            "Window", "FloatingBaseMovementLabWindow");
        g_window->setCaption(MyGUI::UString(L"悬浮基地 · 移动控制 0.0.46.239"));
        g_window->setMinSize(width, height);
        g_window->setMaxSize(width, height);
        MyGUI::Widget* client = g_window->getClientWidget();
        g_selection = Label(client, 0.018f, 0.084f, L"当前选中（候选）：\n无");
        g_controlled = Label(client, 0.11f, 0.084f, L"正在控制：未锁定\n先选择建筑，再锁定目标。");
        g_lockButton = Button(client, 0.04f, 0.206f, 0.40f, L"锁定选中目标", LockTarget);
        g_releaseButton = Button(client, 0.46f, 0.206f, 0.24f, L"解除锁定", ReleaseTarget);
        Button(client,0.72f,0.206f,0.24f,L"驾驶台",ToggleDriveWindow);
        MyGUI::TextBox* stepLabel = client->createWidgetReal<MyGUI::TextBox>(
            "Kenshi_TextboxStandardText", 0.04f, 0.294f, 0.23f, 0.06f, MyGUI::Align::Default);
        stepLabel->setCaption(MyGUI::UString(L"移动步长"));
        Button(client, 0.29f, 0.288f, 0.10f, L"−", StepDown);
        g_stepField = client->createWidgetReal<MyGUI::EditBox>(
            "Kenshi_EditBox", 0.41f, 0.288f, 0.39f, 0.062f, MyGUI::Align::Default);
        g_stepField->setEditMultiLine(false);
        g_stepField->setMaxTextLength(32);
        g_stepField->setOnlyText(MyGUI::UString("10"));
        g_stepField->eventEditSelectAccept += MyGUI::newDelegate(StepAccept);
        Button(client, 0.82f, 0.288f, 0.14f, L"+", StepUp);
        Label(client, 0.353f, 0.035f, L"范围 0.1～100；方向以锁定时朝向为准。");
        g_followButton=Button(client,0.04f,0.395f,0.28f,L"随行实验：关",TogglePassengerFollow);
        Button(client,0.68f,0.395f,0.28f,L"乘员检查",TogglePassengerAudit);
        g_moveButtons.push_back(Button(client, 0.36f, 0.395f, 0.28f, L"前", Forward));
        g_moveButtons.push_back(Button(client, 0.04f, 0.460f, 0.28f, L"左", Left));
        g_moveButtons.push_back(Button(client, 0.36f, 0.460f, 0.28f, L"后", Backward));
        g_moveButtons.push_back(Button(client, 0.68f, 0.460f, 0.28f, L"右", Right));
        g_moveButtons.push_back(Button(client, 0.20f, 0.525f, 0.28f, L"上", Up));
        g_moveButtons.push_back(Button(client, 0.52f, 0.525f, 0.28f, L"下", Down));
        g_moveButtons.push_back(Button(client, 0.04f, 0.590f, 0.44f, L"重置到起点", ResetPosition));
        g_undoButton = Button(client, 0.52f, 0.590f, 0.44f, L"撤销上一步", Undo);
        g_syncButton = Button(client, 0.04f, 0.655f, 0.44f, L"立即同步", SyncTarget);
        g_autoButton = Button(client, 0.52f, 0.655f, 0.44f, L"自动同步：开", ToggleAutoSync);
        g_position = Label(client, 0.725f, 0.04f, L"相对起点：尚未锁定目标");
        g_passengerStatus = Label(client, 0.770f, 0.05f, L"平台乘员：自动识别自有人物，无需选中。");
        g_syncStatus = Label(client, 0.825f, 0.055f, SyncCaption());
        g_status = Label(client, 0.890f, 0.10f, L"随行实验默认关闭。开启后移动时暂固定乘员，\n完成甲板同步后恢复行走。");
        for (size_t i = 0; i < g_moveButtons.size(); ++i) g_moveButtons[i]->setEnabled(false);
        g_undoButton->setEnabled(false);
        g_releaseButton->setEnabled(false);
        g_syncButton->setEnabled(false);
        gui->eventFrameStart += MyGUI::newDelegate(OnFrame);
        g_window->setVisible(false);
        const int auditWidth=view.width>1100?470:(view.width>600?420:view.width-40);
        const int auditHeight=view.height>700?600:view.height-40;
        g_auditWindow=gui->createWidget<MyGUI::Window>("Kenshi_WindowCX",20,20,auditWidth,auditHeight,
            MyGUI::Align::Default,"Window","FloatingBasePassengerAuditWindow");
        g_auditWindow->setCaption(MyGUI::UString(L"乘员检查 · 0.0.46.239"));
        g_auditWindow->setMinSize(auditWidth,auditHeight); g_auditWindow->setMaxSize(auditWidth,auditHeight);
        MyGUI::Widget* auditClient=g_auditWindow->getClientWidget();
        MyGUI::EditBox* auditBody=auditClient->createWidgetReal<MyGUI::EditBox>("Kenshi_WordWrapEmpty",
            0.04f,0.025f,0.92f,0.65f,MyGUI::Align::Default);
        auditBody->setEditReadOnly(true); auditBody->setEditMultiLine(true); auditBody->setEditWordWrap(true);
        auditBody->setTextAlign(MyGUI::Align::Left|MyGUI::Align::Top); g_auditText=auditBody;
        SetText(g_auditText,L"锁定平台后显示人物姓名、支撑和导航状态。\n可滚动查看；用记录检查点保存当前状态。");
        Button(auditClient,0.04f,0.70f,0.58f,L"记录检查点",AuditCheckpoint);
        Button(auditClient,0.66f,0.70f,0.30f,L"甲板采样",ScanDeck);
        g_trialButton=Button(auditClient,0.04f,0.79f,0.58f,L"固定随行前航 50",StartTrialFlight);
        g_stopTrialButton=Button(auditClient,0.66f,0.79f,0.30f,L"停航并同步",StopTrialFlight);
        g_stopTrialButton->setEnabled(false);
        g_loadProtectionButton=Button(auditClient,0.04f,0.88f,0.58f,L"读档保护：开",ToggleLoadProtection);
        Button(auditClient,0.66f,0.88f,0.30f,L"收起",TogglePassengerAudit);
        g_auditWindow->setVisible(false);
        const int scanWidth=view.width>600?400:view.width-40;
        const int scanHeight=view.height>650?550:view.height-40;
        g_scanWindow=gui->createWidget<MyGUI::Window>("Kenshi_WindowCX",(view.width-scanWidth)/2,40,
            scanWidth,scanHeight,MyGUI::Align::Default,"Window","FloatingBaseDeckScanWindow");
        g_scanWindow->setCaption(MyGUI::UString(L"甲板采样 · 前方朝上"));
        g_scanWindow->setMinSize(scanWidth,scanHeight); g_scanWindow->setMaxSize(scanWidth,scanHeight);
        MyGUI::Widget* scanClient=g_scanWindow->getClientWidget();
        for(int row=0;row<5;++row) for(int col=0;col<5;++col)
        {
            MyGUI::TextBox* cell=scanClient->createWidgetReal<MyGUI::TextBox>("Kenshi_TextboxStandardText",
                0.08f+col*0.17f,0.04f+row*0.09f,0.15f,0.08f,MyGUI::Align::Default);
            cell->setTextAlign(MyGUI::Align::Center); SetText(cell,L"·"); g_scanCells[row*5+col]=cell;
        }
        g_scanStatus=Label(scanClient,0.53f,0.18f,L"平台停稳后采样。图中每格代表一个实际表面检查点。");
        g_independentButton=Button(scanClient,0.04f,0.72f,0.44f,L"独立甲板预检",StartIndependentDeck);
        g_probeButton=Button(scanClient,0.52f,0.72f,0.44f,L"路径与移位实验",StartNativeDeckProbe);
        g_characterButton=Button(scanClient,0.04f,0.79f,0.92f,L"全员接入（自动识别）",ToggleDeckCharacter);
        g_freeButton=Button(scanClient,0.04f,0.86f,0.58f,L"前航（按步长）",StartFreeFlight);
        g_freeStopButton=Button(scanClient,0.66f,0.86f,0.30f,L"平滑刹车",StopFreeFlight);
        g_freeButton->setEnabled(false); g_freeStopButton->setEnabled(false);
        Button(scanClient,0.04f,0.93f,0.58f,L"重新采样",ScanDeck);
        Button(scanClient,0.66f,0.93f,0.30f,L"收起",HideDeckScan);
        g_scanWindow->setVisible(false);
        CreateDriveWindow(gui,view);
        Record("UI 0.0.46.37 created: shared multiplayer deck world; unlimited automatic own passenger membership; six-axis live routes from step; all-member validation/rollback; stop retains routing.");
    }

    TitleScreen* (*g_titleOriginal)(TitleScreen*) = NULL;
    TitleScreen* TitleHook(TitleScreen* self)
    {
        TitleScreen* result = g_titleOriginal(self);
        try { CreateLabWindow(); }
        catch (const std::exception& error) { ErrorLog(error.what()); Record("Could not create experiment UI."); }
        return result;
    }

    void (*g_resetOriginal)(PlayerInterface*) = NULL;
    void ResetHook(PlayerInterface* self)
    {
        CancelGangway(false);
        ClearLoadRecovery();
        ClearPublicNavIsolation();
        ClearVehicleVisuals();
        ClearHelmSession();
        ClearDeckChildBuildings();ResetStation();ClearLooseItemWatch();
        g_deferredFlight.resetData();
        ClearBuildPreviewState();
        ResetDeckBuildHeightOffset();
        g_shipCommandMode=false;g_hudSpeedMenuVisible=false;if(g_hudSpeedMenu) g_hudSpeedMenu->setVisible(false);g_hudAltMenuVisible=false;if(g_hudAltMenu) g_hudAltMenu->setVisible(false);
        g_vehicleControl.reset();g_flightCamera.reset();g_freeCamera.reset();g_cameraAnchor=g_cameraFollow=g_cameraAutoRear=false;g_cameraRequest=0;g_cameraFollowOffset=Vector();g_vehicleRightConsumed=false;ResetGroundSurvey();
        g_vehicleSelection.clear();g_vehicles.clear();g_createdVehicles.clear();g_liveBuildingHandles.clear();g_trackedShipDeckScope.clear();g_vehiclePage=0;g_deckSeeds.clearAll();ResetVehicleStreaming();g_vehicleDiscoverTime=1;
        g_callbacks.stop();
        g_sync.clear();
        g_spatial.clear();
        ClearTarget();
        g_resetNotice = true;
        g_resetOriginal(self);
        g_shipInteriors.clear();
    }

    template<typename T>
    intptr_t ResolveGameMethod(T method, const char* name)
    {
        void* stub = *reinterpret_cast<void**>(&method);
        HMODULE owner = NULL;
        const HMODULE kenshiLib = GetModuleHandleW(L"KenshiLib.dll");
        if (!kenshiLib || !GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
                GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                reinterpret_cast<LPCWSTR>(stub), &owner) || owner != kenshiLib)
        { Record(std::string("REFUSED invalid function stub: ") + name); return 0; }
        const intptr_t result = KenshiLib::GetRealAddress(stub);
        Record(std::string("RESOLVED ") + name);
        return result;
    }

    bool MatchesCode(intptr_t address, size_t length, unsigned int expected)
    {
        MEMORY_BASIC_INFORMATION memory;
        if (!address || !VirtualQuery(reinterpret_cast<void*>(address),&memory,sizeof(memory)) ||
            memory.State != MEM_COMMIT || (memory.Protect & (PAGE_GUARD | PAGE_NOACCESS)) ||
            reinterpret_cast<size_t>(memory.BaseAddress)+memory.RegionSize < static_cast<size_t>(address)+length)
            return false;
        unsigned int hash = 2166136261U;
        const unsigned char* bytes = reinterpret_cast<const unsigned char*>(address);
        for (size_t i=0;i<length;++i) hash=(hash^bytes[i])*16777619U;
        return hash==expected;
    }

    void InstallNativeDeckProbe()
    {
        const intptr_t base=reinterpret_cast<intptr_t>(GetModuleHandleW(NULL));
        size_t count=0; const NativeDeckProbe::Address* signatures=NativeDeckProbe::Addresses(count);
        for(size_t i=0;i<count;++i)
            if(!MatchesCode(base+signatures[i].rva,signatures[i].length,signatures[i].hash))
            {
                std::ostringstream event; event<<"DECK_PROBE_DISABLED native fingerprint mismatch rva="<<std::hex<<signatures[i].rva;
                Record(event.str()); return;
            }
        if(!ReadableSpan(reinterpret_cast<void*>(base+0x21369C8),sizeof(DWORD)))
        { Record("DECK_PROBE_DISABLED native TLS slot unavailable"); return; }
        g_probeReady=true;
        Record("DECK_PROBE_READY: private native world, real path requests, same-instance unload/translate/reload and stale-position exclusion; character routing not enabled");
    }

    void InstallSeedHooks()
    {
        const intptr_t generation = ResolveGameMethod(&NavMeshGenerator::generateTaskBT,"NavMesh generation task");
        const intptr_t adjacent = ResolveGameMethod(&NavMeshGenerator::getSeedPointsFromAdjacentZone,"NavMesh adjacent seeds");
        // Current local ReKenshi-compatible executable, not an assumed version
        // number. Reject other code before reading the settings array at +0xA0.
        if (!MatchesCode(generation,0x100,0xC783A31CU) || !MatchesCode(adjacent,0x440,0x823E58AAU))
        { Record("DECK_SEEDS_DISABLED: native code fingerprint differs; existing movement experiment remains available."); return; }
        g_independentGenerationVerified=MatchesCode(generation,0x21D0,0x43213AFDU);
        if (KenshiLib::SUCCESS != KenshiLib::AddHook(adjacent,AdjacentSeedsHook,&g_adjacentSeedsOriginal))
        { Record("DECK_SEEDS_DISABLED: could not hook adjacent seed collection."); return; }
        if (KenshiLib::SUCCESS != KenshiLib::AddHook(generation,GenerateTaskHook,&g_generateTaskOriginal))
        { Record("DECK_SEEDS_DISABLED: could not hook generation task."); return; }
        g_seedHooksReady=true;
        Record("DECK_SEEDS_READY: verified native settings layout; additive elevated references after default seed collection.");
    }

    void InstallGeometryHooks()
    {
        if(!g_seedHooksReady) return;
        const intptr_t building=ResolveGameMethod(&NavMeshGenerator::generateBuildingMesh,"NavMesh building geometry");
        const intptr_t interior=ResolveGameMethod(&NavMeshGenerator::generateInteriorMesh,"NavMesh interior geometry");
        const intptr_t collision=ResolveGameMethod(&NavMeshGenerator::getCollisionShapes,"NavMesh collision collection");
        const intptr_t carvers=ResolveGameMethod(&NavMeshGenerator::getInteriorCavers,"NavMesh interior carvers");
        if(!MatchesCode(building,0x3B3,0x4B536B73U) || !MatchesCode(interior,0x600,0x6A0C154AU) ||
            !MatchesCode(collision,0x1A3,0xC7B3DF12U) || !MatchesCode(carvers,0x183,0x58CFF4A7U))
        { Record("NAV_DIAG_DISABLED: geometry code fingerprint differs; opaque native layouts will not be read."); return; }
        if(KenshiLib::SUCCESS!=KenshiLib::AddHook(building,BuildingMeshHook,&g_buildingMeshOriginal) ||
            KenshiLib::SUCCESS!=KenshiLib::AddHook(interior,InteriorMeshHook,&g_interiorMeshOriginal) ||
            KenshiLib::SUCCESS!=KenshiLib::AddHook(collision,CollisionShapesHook,&g_collisionShapesOriginal) ||
            KenshiLib::SUCCESS!=KenshiLib::AddHook(carvers,CarversHook,&g_carversOriginal))
        { Record("NAV_DIAG_DISABLED: geometry hook installation incomplete."); return; }
        g_geometryHooksReady=true;
        Record("NAV_DIAG_READY: read-only task bounds, collision collection, geometry surface samples, carver counts and generated mesh samples.");
    }


    void InstallIndependentDeckHook()
    {
        if(!g_seedHooksReady || !g_geometryHooksReady) return;
        InstallInteriorOwnership();
        const intptr_t worker=ResolveGameMethod(&NavMeshGenerator::updateBT,"independent deck worker boundary");
        // Check the entire direct generation function before relying on it
        // returning an owned mesh without setup/stitch/world insertion.
        // Its entry detour is already installed here; use the full-function
        // check captured immediately before that detour was installed.
        const intptr_t generate=ResolveGameMethod(&NavMeshGenerator::generateTaskBT,"independent deck generation");
        // The full original was verified before InstallSeedHooks patched its entry.
        if(!g_independentGenerationVerified || !MatchesCode(worker,0x2B3,0x44DA34FBU) || !generate)
        { Record("INDEPENDENT_DECK_DISABLED: native worker/generation fingerprint differs"); return; }
        // Derive all scratch locations/callees from the fingerprinted original
        // worker, including its end-of-queue FREE branch. No CRT allocator is
        // substituted, and no raw data RVA is guessed from a header comment.
        g_scratchAllocate=reinterpret_cast<NativeArrayAllocate>(worker+0xA8+5+*reinterpret_cast<const int*>(worker+0xA9));
        g_scratchRelease=reinterpret_cast<NativeArrayRelease>(worker+0x28C+5+*reinterpret_cast<const int*>(worker+0x28D));
        g_nativeScratchSlot=reinterpret_cast<void**>(worker+0xAD+7+*reinterpret_cast<const int*>(worker+0xB0));
        g_nativeScratchCapacity=reinterpret_cast<int*>(worker+0x8B+7+*reinterpret_cast<const int*>(worker+0x8E));
        if(!ReadableSpan(g_nativeScratchSlot,sizeof(void*)) || !ReadableSpan(g_nativeScratchCapacity,sizeof(int)) ||
            !ReadableSpan(reinterpret_cast<const void*>(g_scratchAllocate),6) ||
            !ReadableSpan(reinterpret_cast<const void*>(g_scratchRelease),6))
        { Record("INDEPENDENT_DECK_DISABLED: verified native scratch addresses unreadable"); return; }
        // The direct generation call is located inside the already verified
        // full wrapper, well beyond its entry detour. Validate the actual Havok
        // kernel before temporarily detaching its carver/adding physical seeds.
        const intptr_t kernel=generate+0x1F5C+5+*reinterpret_cast<const int*>(generate+0x1F5D);
        const intptr_t addCarver=generate+0x532+5+*reinterpret_cast<const int*>(generate+0x533);
        if(!MatchesCode(kernel,0x100,0x61FB8C6FU) || !MatchesCode(addCarver,0x100,0x4F8AEA11U))
        { Record("INDEPENDENT_DECK_DISABLED: generation kernel fingerprint differs"); return; }
        if(KenshiLib::SUCCESS!=KenshiLib::AddHook(kernel,GenerateKernelHook,&g_generateKernelOriginal))
        { Record("INDEPENDENT_DECK_DISABLED: could not hook independent generation kernel"); return; }
        if(KenshiLib::SUCCESS!=KenshiLib::AddHook(worker,GeneratorUpdateHook,&g_generatorUpdateOriginal))
        { Record("INDEPENDENT_DECK_DISABLED: could not hook generation worker boundary"); return; }
        {
            const intptr_t base=reinterpret_cast<intptr_t>(GetModuleHandleW(NULL));
            g_temporaryVolumeReady=MatchesCode(base+0xD35070,0x7C,0xB9C6E5D1U);
            std::ostringstream cev;
            cev<<"VEHICLE_COMPOUND_NAV_READY volume="<<(g_temporaryVolumeReady?1:0);
            Record(cev.str());
        }
        g_independentReady=true;
        Record("INDEPENDENT_DECK_READY: explicit unregistered building-only native generation on existing worker; idle scratch provisioned with native array allocator and cleaned on worker; native exterior shape classification, exact-root isolation and scoped kernel seeds/carvers; fixed transport remains separate");
    }

    void InstallSaveHooks()
    {
        const intptr_t save=ResolveGameMethod(&SaveManager::saveGame,"SaveManager saveGame");
        const intptr_t load=ResolveGameMethod(&SaveManager::loadGame,"SaveManager loadGame");
        // The checked native functions use 0 for success. Check the executable
        // before relying on that convention or the generated flags declaration.
        if(!MatchesCode(save,0x100,0x8E8A18DAU) || !MatchesCode(load,0x100,0x204E3122U))
        { Record("DECK_SAVE_DISABLED: save/load code fingerprint differs."); return; }
        if(KenshiLib::SUCCESS!=KenshiLib::AddHook(save,SaveGameHook,&g_saveGameOriginal) ||
            KenshiLib::SUCCESS!=KenshiLib::AddHook(load,LoadGameHook,&g_loadGameOriginal))
        { Record("DECK_SAVE_DISABLED: save/load hook installation incomplete."); return; }
        const intptr_t base=reinterpret_cast<intptr_t>(GetModuleHandleW(NULL));
        const intptr_t importGame=ResolveGameMethod(&SaveManager::importGame,"SaveManager importGame");
        if(importGame==base+0x3788F0 && SaveManager::RESET_POSITION==DeckImport::ResetPosition &&
            SaveManager::IMPORT_SQUAD==DeckImport::Squad && SaveManager::IMPORT_BUILDINGS==DeckImport::Buildings &&
            MatchesCode(importGame,0x1563,0x7BD8E270U) &&
            KenshiLib::SUCCESS==KenshiLib::AddHook(importGame,ImportGameHook,&g_importGameOriginal))
            Record("DECK_IMPORT_READY sourceSlot=1 respectsBuildingAndSquadFlags=1");
        else Record("DECK_IMPORT_DISABLED: import signature or hook mismatch; ordinary load retained.");
        const intptr_t commit=ResolveGameMethod(&SaveFileSystem::saveGame,"save filesystem commit");
        g_commitCaller=reinterpret_cast<void*>(base+0x37650A);
        if(save==base+0x375220 && commit==base+0x473380 && offsetof(SaveFileSystem,fileSystem)==0x88 &&
            offsetof(SaveFileSystem,currentMutex)==0x1A0 && offsetof(SaveFileSystem,currentPathIndex)==0x198 &&
            offsetof(SaveFileSystem,paths)==0xF0 && MatchesCode(base+0x376505,5,0x7AF75ABDU) &&
            MatchesCode(base+0x2FABD,5,0xC4404A36U) &&
            MatchesCode(base+0x473380,0x4FD,0x243A3082U) && MatchesCode(base+0x471970,0xBB,0x784145E0U) &&
            MatchesCode(base+0x36E310,0x71,0x281EEE02U) && MatchesCode(base+0x471460,0x1D8,0x5592B2A1U) &&
            ResolveGameMethod(&SaveFileSystem::deleteFile,"exclude inherited save file")==base+0x471460 &&
            KenshiLib::SUCCESS==KenshiLib::AddHook(commit,CommitShipHook,&g_commitOriginal))
            Record("DECK_ZONE_READY: verified pre-copy save boundary.");
        else Record("DECK_ZONE_DISABLED: save boundary or filesystem layout mismatch.");
        g_savePlayerSlot=reinterpret_cast<PlayerInterface**>(base+0x2133630);
        const intptr_t writer=ResolveGameMethod(&Building::_NV_serialise,"deck native building state");
        if(save==base+0x375220 && writer==base+0x551890 && offsetof(PlayerInterface,levelEditor)==0x298 &&
            offsetof(Building,myInterior)==0x1F0 && offsetof(LevelEditor,levelEditModeOn)==0 &&
            MatchesCode(base+0x551890,0x840,0x5CAAB87DU) && MatchesCode(base+0x551DA1,0x15,0x538A16FEU) &&
            MatchesCode(base+0x36C8A0,0x192,0xE5E689D1U) &&
            KenshiLib::SUCCESS==KenshiLib::AddHook(writer,ShipBuildingSaveHook,&g_shipBuildingWriter))
            Record("DECK_INTERIOR_READY: normal native layout writer for saved player deck parents.");
        else Record("DECK_INTERIOR_DISABLED: building save signature or layout mismatch.");
        g_saveHooksReady=true;
        Record("DECK_SAVE_READY: per-slot native save filesystem; full handles, persistent platform identity, verified seeds and one-time post-load passenger restoration; reset positions respected.");
    }

    void InstallPassengerFollowHook()
    {
        if(!g_hooksReady || !g_seedHooksReady) return;
        const intptr_t update=ResolveGameMethod(&CharMovement::_NV_update,"CharMovement update for temporary passenger hold");
        if(!MatchesCode(update,0x100,0xD69C1B86U))
        { Record("FOLLOW_UNAVAILABLE: native movement update code fingerprint differs; original mode retained."); return; }
        if(KenshiLib::SUCCESS!=KenshiLib::AddHook(update,MovementUpdateHook,&g_movementUpdateOriginal))
        { Record("FOLLOW_UNAVAILABLE: could not hook movement update; original mode retained."); return; }
        g_followHookReady=true;
        Record("FOLLOW_READY: opt-in only; immediate passenger placement, 30 Hz maintenance, temporary native locomotion deferral and verified deck handoff. Full reconstruction frequency unchanged.");
    }

#include "VehicleInteractionInstall.inc"
#include "VehicleStationInstall.inc"
#include "VehicleExtensionsInstall.inc"
#include "VehicleDrivingInstall.inc"
#include "VehicleWaterPumpRuntime.inc"
#include "VehicleBatteryRuntime.inc"
#include "SkyBatteryRuntime.inc"
#include "VehicleLevelRuntime.inc"
#include "TownLoadGuardRuntime.inc"
#include "DeckUsageNodeRuntime.inc"

    static intptr_t g_zoneHandleBase = 0;
    static Building* (*g_zoneHandleGetObjectOriginal)(void*, const hand&) = NULL;
    static UseableStuff* (*g_zoneHandleGetUseableStuffOriginal)(void*, const hand&) = NULL;
    bool g_zoneUseableHandleFallbackReady = false;
    static DWORD g_lastZoneHandleFallbackLog = 0;
    static DWORD g_lastLiveRegistryFallbackLog = 0;
    static unsigned int g_lastLiveDrivableContainer = 0;
    static unsigned int g_lastLiveDrivableIndex = 0;
    static unsigned int g_lastLiveDrivableSerial = 0;

    void BuildingDtorHook(Building* self)
    {
        g_liveBuildingHandles.erase(self);
        InterlockedIncrement(&g_usageNodeCacheEpoch);
        g_buildingDtorOriginal(self);
    }

    Building* ResolveTrackedZoneBuildingFallback(const hand& h, const char* kind)
    {
        // Scope fallback strictly to tracked player ship/deck handles (or saved deck containers during recovery).
        // Never resurrect arbitrary NPC town buildings in deactivating world zones (e.g., Blister Hill).
        if(!g_trackedShipDeckScope.contains(h, g_inNativeLoad || g_loadRecoveryPending))
            return NULL;
        if(ou && ou->zoneMgr && g_zoneHandleBase)
        {
            ZoneMap* zm = ou->zoneMgr->getZoneMapFromBuildingHandle(h);
            if(zm && ReadableSpan(zm, sizeof(void*)))
            {
                void* zmc = *reinterpret_cast<void* const*>(zm);
                if(zmc && ReadableSpan(zmc, 0xA0))
                {
                    void* bList = *reinterpret_cast<void* const*>(reinterpret_cast<const char*>(zmc) + 0x98);
                    if(bList && ReadableSpan(bList, 0x50))
                    {
                        void* const* vt = *reinterpret_cast<void* const* const*>(bList);
                        if(vt && ReadableSpan(vt, 5 * sizeof(void*)))
                        {
                            typedef Building* (*HandleListGetFn)(void*, const hand&);
                            HandleListGetFn getFn = reinterpret_cast<HandleListGetFn>(vt[4]); // vtable + 0x20
                            if(getFn)
                            {
                                Building* resolved = getFn(bList, h);
                                void* invalidPtr = *reinterpret_cast<void* const*>(g_zoneHandleBase + 0x2132F10);
                                if(resolved && resolved != invalidPtr && IsSafeResolvedBuilding(resolved, h))
                                {
                                    const DWORD now = GetTickCount();
                                    if(!g_lastZoneHandleFallbackLog || static_cast<DWORD>(now - g_lastZoneHandleFallbackLog) >= 5000UL)
                                    {
                                        g_lastZoneHandleFallbackLog = now;
                                        std::ostringstream ev;
                                        ev << "DECK_ZONE_HANDLE_FALLBACK source=zone_list kind=" << (kind ? kind : "building")
                                           << " container=" << h.container << " index=" << h.index << " serial=" << h.serial;
                                        Record(ev.str());
                                    }
                                    return resolved;
                                }
                            }
                        }
                    }
                }
            }
        }
        Building* live = g_liveBuildingHandles.find(h);
        if(live)
        {
            if(IsSafeResolvedBuilding(live, h))
            {
                const DWORD now = GetTickCount();
                const bool drivable = VehicleCatalog::Drivable(TemplateID(live));
                const bool newDrivable = drivable &&
                    (h.container != g_lastLiveDrivableContainer || h.index != g_lastLiveDrivableIndex || h.serial != g_lastLiveDrivableSerial);
                if(newDrivable || !g_lastLiveRegistryFallbackLog || static_cast<DWORD>(now - g_lastLiveRegistryFallbackLog) >= 5000UL)
                {
                    g_lastLiveRegistryFallbackLog = now;
                    if(drivable)
                    {
                        g_lastLiveDrivableContainer = h.container;
                        g_lastLiveDrivableIndex = h.index;
                        g_lastLiveDrivableSerial = h.serial;
                    }
                    std::ostringstream ev;
                    ev << "DECK_ZONE_HANDLE_FALLBACK source=live_registry kind=" << (kind ? kind : "building")
                       << " container=" << h.container << " index=" << h.index << " serial=" << h.serial;
                    Record(ev.str());
                }
                return live;
            }
            g_liveBuildingHandles.erase(live);
        }
        return NULL;
    }

    Building* ZoneHandleGetObjectHook(void* self, const hand& h)
    {
        Building* b = g_zoneHandleGetObjectOriginal(self, h);
        if(b || h.type != 0 || h.container == 0 || h.index == 0)
            return b;
        return ResolveTrackedZoneBuildingFallback(h, "building");
    }

    UseableStuff* ZoneHandleGetUseableStuffHook(void* self, const hand& h)
    {
        UseableStuff* u = g_zoneHandleGetUseableStuffOriginal(self, h);
        if(u || h.type != 0 || h.container == 0 || h.index == 0)
            return u;
        Building* b = ResolveTrackedZoneBuildingFallback(h, "useable");
        return b ? b->getUseableStuff() : NULL;
    }

    void InstallZoneHandleFallback()
    {
        const intptr_t base = reinterpret_cast<intptr_t>(GetModuleHandleW(NULL));
        g_zoneHandleBase = base;
        const bool dtorSig = MatchesCode(base + 0x562290, 0x40, 0x65A08545U);
        if(dtorSig && KenshiLib::SUCCESS == KenshiLib::AddHook(base + 0x562290, BuildingDtorHook, &g_buildingDtorOriginal))
            g_buildingDtorReady = true;
        const bool sig = MatchesCode(base + 0x9F8050, 0x40, 0x28B360B1U);
        if(sig && KenshiLib::SUCCESS == KenshiLib::AddHook(base + 0x9F8050, ZoneHandleGetObjectHook, &g_zoneHandleGetObjectOriginal))
        {
            g_zoneHandleFallbackReady = true;
            std::ostringstream ev;
            ev << "DECK_ZONE_HANDLE_FALLBACK_READY rva=0x9F8050 dtorHook=" << (g_buildingDtorReady ? 1 : 0);
            Record(ev.str());
        }
        else
        {
            std::ostringstream ev;
            ev << "DECK_ZONE_HANDLE_FALLBACK_DISABLED sig=" << (sig ? 1 : 0) << " dtorHook=" << (g_buildingDtorReady ? 1 : 0);
            Record(ev.str());
        }
        const bool useableSig = MatchesCode(base + 0x9F8330, 0x40, 0x898AC648U);
        if(useableSig && KenshiLib::SUCCESS == KenshiLib::AddHook(base + 0x9F8330, ZoneHandleGetUseableStuffHook, &g_zoneHandleGetUseableStuffOriginal))
        {
            g_zoneUseableHandleFallbackReady = true;
            Record("DECK_ZONE_USEABLE_HANDLE_FALLBACK_READY rva=0x9F8330");
        }
        else
        {
            std::ostringstream ev;
            ev << "DECK_ZONE_USEABLE_HANDLE_FALLBACK_DISABLED sig=" << (useableSig ? 1 : 0);
            Record(ev.str());
        }
    }

    void InstallMoveOrderHooks()
    {
        if(!g_followHookReady) return;
        const intptr_t order=ResolveGameMethod(&Character::_NV_playerMoveOrderDefault,"Character player move order");
        const intptr_t input=ResolveGameMethod(&PlayerInterface::playerMove,"PlayerInterface player move input");
        if(!MatchesCode(order,0x100,0x23CF9715U) || !MatchesCode(input,0x100,0x61DA0E6BU))
        { Record("DECK_MOVE_UNAVAILABLE: player order code fingerprint differs; follow mode retained without move retention."); return; }
        if(KenshiLib::SUCCESS!=KenshiLib::AddHook(order,PlayerOrderHook,&g_playerOrderOriginal) ||
            KenshiLib::SUCCESS!=KenshiLib::AddHook(input,PlayerMoveHook,&g_playerMoveOriginal))
        { Record("DECK_MOVE_UNAVAILABLE: player input/order hooks incomplete."); return; }
        g_moveOrderHooksReady=true;
        Record("DECK_MOVE_READY: retain one location-only deck move; validate native order and real supporting surface, rebase goal at handoff, request native path once; direct dispatch of new deck orders for five seconds and input/path/motion timing.");
    }
    struct NativePhysHitItem
    {
        hand object;
        int group;
        float distance;
    };
    typedef char CheckNativePhysHitItemSize[(sizeof(NativePhysHitItem) == 40) ? 1 : -1];
    struct NativeLektorPhysHit
    {
        void* vtable;
        unsigned int count;
        unsigned int maxSize;
        NativePhysHitItem* stuff;
    };
    struct NativePhysHitCloser
    {
        bool operator()(const NativePhysHitItem& a, const NativePhysHitItem& b) const
        {
            return a.distance < b.distance;
        }
    };
    static __declspec(thread) int g_mouseScanDepth = 0;
    static __declspec(thread) bool g_seenPlayerScan=false;
    struct MouseScanScope
    {
        MouseScanScope() { ++g_mouseScanDepth; }
        ~MouseScanScope() { if(g_mouseScanDepth > 0) --g_mouseScanDepth; }
    };
    static void (__fastcall *g_mouseScanOriginal)(PlayerInterface*) = NULL;
    static void (__fastcall *g_mouseTraceAllOriginal)(NativeLektorPhysHit*, unsigned int) = NULL;
    static void (__fastcall *g_rayTraceOriginal)(physHit*, const Ogre::Ray*, unsigned int) = NULL;
    static void (__fastcall *g_physHitPushBack)(NativeLektorPhysHit*, const NativePhysHitItem*) = NULL;

    void __fastcall MouseScanHook(PlayerInterface* self)
    {
        MouseScanScope scope;
        g_seenPlayerScan=true;
        g_mouseScanOriginal(self);
    }

    bool OnFlightPickThread()
    {
        return static_cast<DWORD>(InterlockedCompareExchange(&g_flightPickThread,0,0))==GetCurrentThreadId();
    }

    bool TraceDeferredFacilities(const Ogre::Ray& ray,unsigned int mask,double limit,const NativeLektorPhysHit* mouse=NULL)
    {
        FlightTimer pickTimer(g_flightCosts.pick);
        DeferredFlightPhysicsState& f=g_deferredFlight;
        if(!f.active || !f.lifetime || !f.lifetime->clean() ||
           f.childEpoch!=InterlockedCompareExchange(&g_deckFlightChildEpoch,0,0)) return false;
        // The two identical handles otherwise repeat the same cross-zone lookup on every ray.
        if(!(TargetKey(f.host)==TargetKey(g_target))) return false;
        Building* ship=f.host.getBuilding();
        if(!ship || !ship->isPhysical() || ship->isDestroyed() ||
           !(TargetKey(f.host)==TargetKey(ship->getHandle()))) return false;
        const Ogre::Vector3& start=ray.getOrigin();
        const Ogre::Vector3& d=ray.getDirection();
        const Vector world(start.x,start.y,start.z),dir(d.x,d.y,d.z);
        const double len=dir.dot(dir);
        const Vector now=PositionOf(ship);
        if(!world.finite() || !now.finite() || !_finite(len) || len<1e-12 || !_finite(limit) || limit<=0) return false;
        const Ogre::Vector3 forward=(ship->getOrientation()*f.capturedShipRot.Inverse())*Ogre::Vector3::UNIT_Z;
        const double yaw=std::atan2(double(forward.x),double(forward.z));
        if(!_finite(yaw)) return false;
        const DeckRigid::Transform toCapture(now,f.capturedShipPos,-yaw);
        const Vector origin=toCapture.point(world);
        const Vector direction=toCapture.direction(dir*(1.0/sqrt(len)));
        ++f.rays;
        f.localWorld.index.trace(origin-f.capturedShipPos,direction,limit,f.candidates);
        if(f.probe.count && !f.probe.ready())
            f.probe.sample(world,dir*(1.0/sqrt(len)),limit,now,LocalHeading(ship->getOrientation()),f.candidates);
        if(f.candidates.empty()) return false;
        // Capture order groups all shapes of a building together. Emit only
        // its nearest accepted face, even on a compound machine.
        std::sort(f.candidates.begin(),f.candidates.end());
        f.results.clear();
        const Vector parked=origin+DeckFlightDeferral::ParkOffset();
        const DeckRigid::Transform toWorld=toCapture.inverse();
        DeckSurface::LocalRay local;
        DeckSurface::MouseDistances list;
        if(mouse)
        {
            list.count=mouse->count;
            if(list.count && (list.count>DeckSurface::MouseDistances::MAX_HITS || list.count>mouse->maxSize ||
                !ReadableSpan(mouse->stuff,sizeof(NativePhysHitItem)*list.count)))
                list.count=DeckSurface::MouseDistances::MAX_HITS+1;
            else for(unsigned int j=0;j<list.count;++j) list.distances[j]=mouse->stuff[j].distance;
        }
        if(local.resolve(f.candidates,f.pickEntries,f.localWorld.surfaces,mask,origin-f.capturedShipPos,parked,direction,limit,mouse?&list:NULL))
        {
            if(local.count) ++f.localRays;
            f.localWorld.directHits+=local.normalHits;
            f.convexPicks+=local.convex;f.localMisses+=local.misses;
            for(unsigned int i=0;i<local.count;++i)
            {
                f.localWorld.schedule(local.ids[i],origin-f.capturedShipPos,direction);
                f.accept(local.ids[i],local.hits[i],toWorld,limit);
            }
        }
        else
        {
            NativePlatformMotion::TryLock gate;
            if(!gate.locked() || !ou || !ou->physics || !ou->physics->queuesAreClearMT())
            { ++f.busy;return false; }
            for(size_t i=0;i<f.candidates.size();++i)
            {
                const size_t id=f.candidates[i];
                const DeferredFlightPhysicsState::PickEntry& pe=f.pickEntries[id];
                if(!(mask & (1u<<pe.physxGroup))) continue;
                DeckFlightDeferral::RayHit rh;
                DeckSurface::Surface& surface=f.localWorld.surfaces[id];
                // Recheck distance and vertex-normal interpolation separately.
                DeckSurface::Detail details;
                const bool compare=surface.audit();
                bool interior=false;
                const Vector startLocal=origin-f.capturedShipPos;
                const bool repeated=surface.repeat(parked,direction,rh);
                if(compare && !repeated) rh=surface.cast(startLocal,direction,interior,&details);
                if(!repeated)
                {
                    // Exclude the start of a watched hull mutation between token
                    // validation and the direct shape read. No engine callbacks.
                    ColliderLifetime::Lock guard;
                    if(!f.lifetime->clean()) return false;
                    ++f.shapeTests;
                    const DeckFlightDeferral::RayHit native=NativeFlightPick::cast(pe.shape,parked,direction);
                    if(compare) surface.observe(startLocal,direction,rh,native,&details,interior);
                    else ++surface.uncompared;
                    surface.remember(parked,direction,native);
                    rh=native;
                }
                f.localWorld.schedule(id,startLocal,direction);
                f.accept(id,rh,toWorld,limit);
            }
        }
        if(!f.lifetime->clean() || f.childEpoch!=InterlockedCompareExchange(&g_deckFlightChildEpoch,0,0)) return false;
        f.hits+=static_cast<unsigned int>(f.results.size());
        return !f.results.empty();
    }

    Building* ResolveLiveDeferredPickBuilding(const DeferredFlightPhysicsState::PickEntry& pe)
    {
        Building* cb=pe.handle.getBuilding();
        if(!cb || cb!=pe.building || !ReadableSpan(cb,sizeof(Building)) || cb->isDestroyed() || !cb->isPhysical() ||
           !(TargetKey(cb->getHandle())==TargetKey(pe.handle))) return NULL;
        return cb;
    }

#include "DeckGunPickRuntime.inc"

    void __fastcall MouseTraceAllHook(NativeLektorPhysHit* result, unsigned int group)
    {
        g_mouseTraceAllOriginal(result,group);
        if(!result || !g_physHitPushBack || (!OnFlightPickThread() &&
           (!g_seenPlayerScan || !(group & (1U<<9)) || !InGame() || !DeckCharacterActive()))) return;
        const Ogre::Ray ray=UtilityT::getMouseRay();
        const unsigned int count=result->count;
        if(OnFlightPickThread() && TraceDeferredFacilities(ray,group,FLT_MAX,result))
        {
            for(size_t i=0;i<g_deferredFlight.results.size();++i)
            {
                const DeferredFlightPhysicsState::PickResult& r=g_deferredFlight.results[i];
                const DeferredFlightPhysicsState::PickEntry& pe=g_deferredFlight.pickEntries[r.entry];
                if(!ResolveLiveDeferredPickBuilding(pe)) continue;
                NativePhysHitItem item;
                item.object=pe.hitHandle;
                item.group = pe.hitGroup;
                item.distance=static_cast<float>(r.distance);
                g_physHitPushBack(result,&item);
            }
        }
        if(g_seenPlayerScan) AddGunMouseHit(result,ray,group);
        if(result->count>count && result->stuff && result->count>1)
            std::sort(result->stuff,result->stuff+result->count,NativePhysHitCloser());
    }

    void __fastcall RayTraceHook(physHit* hit,const Ogre::Ray* ray,unsigned int group)
    {
        g_rayTraceOriginal(hit,ray,group);
        if(g_mouseScanDepth<=0 || !hit || !ray) return;
        double best=hit->hit?double(hit->distance):FLT_MAX;
        if(OnFlightPickThread() && TraceDeferredFacilities(*ray,group,best))
        {
            for(size_t i=0;i<g_deferredFlight.results.size();++i)
            {
                const DeferredFlightPhysicsState::PickResult& r=g_deferredFlight.results[i];
                if(r.distance>=best) continue;
                const DeferredFlightPhysicsState::PickEntry& pe=g_deferredFlight.pickEntries[r.entry];
                Building* cb=ResolveLiveDeferredPickBuilding(pe);
                if(!cb) continue;
                best=r.distance;
                hit->hit=true;
                hit->_traceWasAborted=false;
                hit->distance=static_cast<float>(best);
                hit->position=ray->getOrigin()+ray->getDirection().normalisedCopy()*hit->distance;
                hit->normal=Ogre::Vector3(float(r.normal.x),float(r.normal.y),float(r.normal.z));
                hit->hitObject=pe.hitHandle;
                hit->_group=static_cast<unsigned short>(pe.hitGroup);
                hit->_hitObjectUnsafePtr=cb;
                hit->shape=NULL;
            }
        }
        if(!hit->_traceWasAborted) AddGunMouseHit(hit,*ray,group);
    }

    void InstallVirtualPickHooks()
    {
        const intptr_t base = reinterpret_cast<intptr_t>(GetModuleHandleW(NULL));
        const bool sig =
            MatchesCode(base + 0x7FF6B0, 32, 0xFD45E434U) &&
            MatchesCode(base + 0x9B2A40, 32, 0xF675839BU) &&
            MatchesCode(base + 0x9B6490, 32, 0x1784642DU) &&
            MatchesCode(base + 0x9BC250, 32, 0x6BDEFD54U);
        if(!sig)
        {
            Record("DECK_VIRTUAL_PICK_DISABLED signature mismatch");
            return;
        }
        g_physHitPushBack = reinterpret_cast<void (__fastcall *)(NativeLektorPhysHit*, const NativePhysHitItem*)>(base + 0x9BC250);
        if(KenshiLib::SUCCESS == KenshiLib::AddHook(base + 0x7FF6B0, MouseScanHook, &g_mouseScanOriginal) &&
           KenshiLib::SUCCESS == KenshiLib::AddHook(base + 0x9B2A40, MouseTraceAllHook, &g_mouseTraceAllOriginal) &&
           KenshiLib::SUCCESS == KenshiLib::AddHook(base + 0x9B6490, RayTraceHook, &g_rayTraceOriginal))
        {
            g_virtualPickReady = true;
            Record("DECK_VIRTUAL_PICK_READY mouseScan=1 mouseTraceAll=1 rayTrace=1");
        }
        else
        {
            Record("DECK_VIRTUAL_PICK_DISABLED hook install failed");
        }
    }

    bool g_allowSafeVehicleDismantle=false;
    bool (__fastcall *g_canDismantleOriginal)(const Building*)=NULL;
    void (__fastcall *g_dismantleButtonOriginal)(Building*, DataPanelLine*)=NULL;
    void (__fastcall *g_getGUIDestroyButtonOriginal)(Building*, DatapanelGUI*, int)=NULL;
    bool __fastcall CanDismantleHook(const Building* self)
    {
        if(!g_allowSafeVehicleDismantle && self && VehicleCatalog::Drivable(TemplateID(const_cast<Building*>(self))))
            return false;
        return g_canDismantleOriginal(self);
    }
    void __fastcall DismantleButtonHook(Building* self, DataPanelLine* line)
    {
        if(!g_allowSafeVehicleDismantle && self && VehicleCatalog::Drivable(TemplateID(self)))
        {
            const std::wstring notice=L"浮空基地已禁用原生拆除；请使用左下角【安全拆解】进行三次确认拆解。";
            g_altNotice=notice; FreeFlightNotice(notice);
            Record("VEHICLE_DISMANTLE_BLOCKED native dismantle suppressed");
            return;
        }
        g_dismantleButtonOriginal(self,line);
        InvalidateDeckChildCache();
    }
    void OnBuildingPanelTakeover(DataPanelLine* line)
    {
        if(!line || !InGame() || HelmRecovering()) return;
        Building* b=line->getUserData().getBuilding();
        if(!OwnVehicle(b)) return;
        DataPanelLine_Button* btn=static_cast<DataPanelLine_Button*>(line);
        if(HelmPilotingActive() && ResolveHelmVehicle()==b)
        {
            LeaveHelmSeat("user clicked building panel exit");
            if(btn && btn->button) btn->button->setCaption(MyGUI::UString(L"接管飞艇"));
        }
        else
        {
            StartHelmDrive(b);
            if(btn && btn->button)
            {
                const bool active=(HelmPilotingActive() && ResolveHelmVehicle()==b);
                btn->button->setCaption(MyGUI::UString(active?L"退出操控":L"操控同步中"));
            }
        }
        RefreshDriver();
    }
    void OnBuildingPanelSafeDismantle(DataPanelLine* line)
    {
        if(!line || !InGame()) return;
        Building* b=line->getUserData().getBuilding();
        if(!OwnVehicle(b)) return;
        BeginSafeDismantle(b);
    }
    void OnBuildingPanelGangway(DataPanelLine* line)
    {
        if(!line || !InGame() || !ou || !ou->player) return;
        Building* w=line->getUserData().getBuilding();
        if(!w || w->isDestroyed() || SafeBuildingFaction(w)!=ou->player->getFaction()) return;
        if(!VehicleCatalog::GangwayWinch(TemplateID(w))) return;
        ToggleGangwayFromWinch(w);
        if(DataPanelLine_Button* btn=static_cast<DataPanelLine_Button*>(line))
        {
            if(btn->button)
                btn->button->setCaption(MyGUI::UString(GangwayBusy()?L"舷梯收放中…":(GangwayOpen()?L"收回舷梯":L"放下舷梯")));
        }
        RefreshDriver();
    }
    void __fastcall GetGUIDestroyButtonHook(Building* self, DatapanelGUI* panel, int category)
    {
        g_getGUIDestroyButtonOriginal(self, panel, category);
        if(self && panel && !self->isDestroyed() && OwnVehicle(self))
        {
            const bool recovering=HelmRecovering();
            const bool helmHere=(HelmPilotingActive() && ResolveHelmVehicle()==self);
            const wchar_t* cap=recovering?L"操控同步中":(helmHere?L"退出操控":L"接管飞艇");
            DataPanelLine_Button* btnTake=panel->setLineButton("FloatingBaseTakeover", MyGUI::UString(cap).asUTF8(), category);
            if(btnTake)
            {
                btnTake->userData=self->getHandle();
                btnTake->callback=MyGUI::newDelegate(OnBuildingPanelTakeover);
                btnTake->setEnabled(!recovering);
            }
            DataPanelLine_Button* btnDis=panel->setLineButton("FloatingBaseSafeDismantle", MyGUI::UString(L"安全拆解").asUTF8(), category);
            if(btnDis)
            {
                btnDis->userData=self->getHandle();
                btnDis->callback=MyGUI::newDelegate(OnBuildingPanelSafeDismantle);
            }
        }
        else if(self && panel && !self->isDestroyed() && ou && ou->player &&
            SafeBuildingFaction(self)==ou->player->getFaction() && VehicleCatalog::GangwayWinch(TemplateID(self)))
        {
            const bool busy=GangwayBusy();
            const wchar_t* cap=busy?L"舷梯收放中…":(GangwayOpen()?L"收回舷梯":L"放下舷梯");
            DataPanelLine_Button* btnGw=panel->setLineButton("FloatingBaseGangwayToggle", MyGUI::UString(cap).asUTF8(), category);
            if(btnGw)
            {
                const Building::ConstructionState* bstate=self->getBuildState();
                const bool built=!bstate || (bstate->isComplete && !bstate->isDismantled);
                btnGw->userData=self->getHandle();
                btnGw->callback=MyGUI::newDelegate(OnBuildingPanelGangway);
                btnGw->setEnabled(!busy && built);
            }
        }
    }
    void InstallVehicleDismantleGuard()
    {
        const intptr_t canAddr=ResolveGameMethod(&Building::_NV_canDismantle, "Building canDismantle");
        const intptr_t btnAddr=ResolveGameMethod(&Building::_NV_dismantleButton, "Building dismantleButton");
        if(canAddr && btnAddr &&
            KenshiLib::SUCCESS==KenshiLib::AddHook(canAddr, CanDismantleHook, &g_canDismantleOriginal) &&
            KenshiLib::SUCCESS==KenshiLib::AddHook(btnAddr, DismantleButtonHook, &g_dismantleButtonOriginal))
            Record("VEHICLE_DISMANTLE_GUARD_READY blockedNative=1");
        else
            Record("VEHICLE_DISMANTLE_GUARD_DISABLED resolve or hook failed");
        const intptr_t base=reinterpret_cast<intptr_t>(GetModuleHandleW(NULL));
        const intptr_t guiDestroy=ResolveGameMethod(&Building::_NV_getGUIDestroyButton, "Building getGUIDestroyButton");
        const bool panelHooked=(guiDestroy==base+0x2FE9D0 && MatchesCode(base+0x2FE9D0, 0x40, 0xDBA76454U) &&
            KenshiLib::SUCCESS==KenshiLib::AddHook(guiDestroy, GetGUIDestroyButtonHook, &g_getGUIDestroyButtonOriginal));
        Record(panelHooked?"VEHICLE_BUILDING_PANEL_READY takeover=1 safeDismantle=1":"VEHICLE_BUILDING_PANEL_DISABLED signature or hook failed");
    }

    #include "DeckCombatRuntime.inc"

    void InstallFloorHeightGuard(intptr_t base)
    {
        const intptr_t addrA=ResolveGameMethod(static_cast<GetFloorHeightAFn>(&UtilityT::getFloorHeight),"UtilityT::getFloorHeight(floor)");
        const intptr_t addrB=ResolveGameMethod(static_cast<GetFloorHeightBFn>(&UtilityT::getFloorHeight),"UtilityT::getFloorHeight(flat)");
        const bool verified=addrA==base+0x9B2F40 && addrB==base+0x9B3010 &&
            MatchesCode(base+0x9B2F40,0xBF,0x8C841014U) && MatchesCode(base+0x9B3010,0x40,0x008D47FDU);
        const bool hookedB=verified && KenshiLib::SUCCESS==KenshiLib::AddHook(addrB,GetFloorHeightBHook,&g_getFloorHeightBOriginal);
        const bool hookedA=hookedB && KenshiLib::SUCCESS==KenshiLib::AddHook(addrA,GetFloorHeightAHook,&g_getFloorHeightAOriginal);
        g_floorGuardReady=hookedA && hookedB;

        const bool projectGuard=(NativeDeckCharacter::projectOriginal!=NULL);
        const bool closestGuard=(NativeDeckCharacter::closestOriginal!=NULL);
        if(projectGuard) NativeDeckCharacter::publicProjectGuard=ProjectToNavMeshHook;
        if(closestGuard) NativeDeckCharacter::publicClosestGuard=GetClosestPointHook;
        g_navProjectGuardReady=projectGuard;
        g_navClosestGuardReady=closestGuard;

        std::ostringstream ev;
        ev<<"DECK_FLOOR_GUARD ready="<<g_floorGuardReady<<" verified="<<verified<<" hookedA="<<hookedA<<" hookedB="<<hookedB
          <<" projectGuard="<<projectGuard<<" closestGuard="<<closestGuard;
        Record(ev.str());
    }
}

__declspec(dllexport) void startPlugin()
{
    RotateLogIfLarge();
    NativePlatformMotion::ReadableCallback()=DeckCaptureSpan;
    NativeDeckCharacter::releaseMotionScratch=ReleaseDeckMotionScratch;
    Record("FloatingBaseMovementLab 0.0.46.239 loaded; shared multiplayer deck navigation, unlimited automatic membership and empty deck; XYZ live translation with atomic group rollback and native locomotion; native preflight required.");
    const intptr_t titleAddress = ResolveGameMethod(&TitleScreen::_CONSTRUCTOR, "TitleScreen constructor");
    const intptr_t resetAddress = ResolveGameMethod(&PlayerInterface::clearAndReset, "PlayerInterface reset");
    const intptr_t createAddress = ResolveGameMethod(&Building::_NV_createPhysical, "Building createPhysical");
    const intptr_t destroyAddress = ResolveGameMethod(&Building::_NV_destroyPhysical, "Building destroyPhysical");
    if (!titleAddress || !resetAddress || !createAddress || !destroyAddress)
    { Record("Required method unavailable; experiment disabled."); return; }
    if (KenshiLib::SUCCESS != KenshiLib::AddHook(resetAddress, ResetHook, &g_resetOriginal))
    { Record("Could not hook player reset; experiment disabled."); return; }
    if (KenshiLib::SUCCESS != KenshiLib::AddHook(createAddress, CreatePhysicalHook, &g_createOriginal))
    { Record("Could not hook physical creation; experiment disabled."); return; }
    if (KenshiLib::SUCCESS != KenshiLib::AddHook(destroyAddress, DestroyPhysicalHook, &g_destroyOriginal))
    { Record("Could not hook physical destruction; experiment disabled."); return; }
    g_hooksReady = true;
    InstallSeedHooks();
    InstallGeometryHooks();
    InstallIndependentDeckHook();
    InstallNativeDeckProbe();
    InstallSaveHooks();
    InstallTownLoadGuard();
    InstallPassengerFollowHook();
    if(g_probeReady && g_followHookReady && g_saveHooksReady) NativePlatformMotion::Install(reinterpret_cast<intptr_t>(GetModuleHandleW(NULL)),MatchesCode,Record);
    // Public boarding validates the original closest/key bodies before our
    // character routing hooks detour those same entries.
    NativeBoardingNavigation::Install(reinterpret_cast<intptr_t>(GetModuleHandleW(NULL)),MatchesCode,Record);
    if(g_probeReady && g_followHookReady && g_saveHooksReady && NativeDeckCharacter::Install(reinterpret_cast<intptr_t>(GetModuleHandleW(NULL)),MatchesCode,Record))
    {
        InstallDeckWorkReview(reinterpret_cast<intptr_t>(GetModuleHandleW(NULL)));
        NativeDeckCharacter::globalPathExistsFallback=GlobalDeckPathExistsFallback;
        NativeDeckCharacter::privateDeckPointFilter=ShouldUsePrivateDeckPoint;
        Record("DECK_CHARACTER_PATH_EXISTS pathExistsFix=1 privateConnectedCheck=1 globalFallback=1");
    }
    InstallMoveOrderHooks();
    NativeRigidApi::Install(reinterpret_cast<intptr_t>(GetModuleHandleW(NULL)),MatchesCode,Record);
    InstallVehicleExtensions();
    InstallVehicleLevel();
    InstallZoneHandleFallback();
    InstallVehicleDismantleGuard();
    InstallVehicleInteraction();
    InstallVirtualPickHooks();
    InstallStationAndMap();
    const intptr_t usageBase=reinterpret_cast<intptr_t>(GetModuleHandleW(NULL));
    g_usagePoseReady=MatchesCode(usageBase+0x3899B0,0x323,0x7D2ACDD9U) &&
        MatchesCode(usageBase+0x3893F0,0xC6,0xD7426B6BU) && MatchesCode(usageBase+0x3889A0,0x191,0x8A37F21BU);
    Record(g_usagePoseReady?"DECK_USAGE_POSE_READY position=1 orientation=1 bounds=1":"DECK_USAGE_POSE_DISABLED native signature mismatch");
    g_locationNodeReady=MatchesCode(usageBase+0x38A5E0,32,0x4A3F20CEU) &&
        MatchesCode(usageBase+0x389920,0x48,0x636AA633U) &&
        MatchesCode(usageBase+0x3987F5,0x61,0x69DFBF1EU) &&
        MatchesCode(usageBase+0x398973,0xC,0xC524B482U) &&
        MatchesCode(usageBase+0x38A736,0x41,0x73E458CEU) &&
        MatchesCode(usageBase+0x388A28,0x56,0x6598F267U);
    Record(g_locationNodeReady?"DECK_MOUNT_NODES_READY locationNode=1 marker=1 ownerMap=1":"DECK_MOUNT_NODES_DISABLED native signature mismatch");
    g_taskBedPoseReady=MatchesCode(usageBase+0x347810,0x9B,0x370A35A7U) &&
        MatchesCode(usageBase+0x3478F0,0x1D3,0x253F6E6CU) &&
        MatchesCode(usageBase+0x357CA0,0x29A,0x837D91F7U) &&
        MatchesCode(usageBase+0x348280,0x28,0x4C33AE39U);
    Record(g_taskBedPoseReady?"DECK_TASK_BED_POSE_READY bed=1 cage=1":"DECK_TASK_BED_POSE_DISABLED native signature mismatch");
    static_assert(offsetof(Character,inSomething)==0x2F8 && offsetof(Character,inWhat)==0x300 &&
        offsetof(UseableStuff,currentOperators)==0x3D0 && offsetof(Building,specialFunction)==0x158,
        "verified occupant layout");
    g_occupantPoseReady=g_taskBedPoseReady &&
        MatchesCode(usageBase+0x28C8B0,0x21,0x9A2200F7U) &&
        MatchesCode(usageBase+0x50BB90,5,0xE204A372U) &&
        MatchesCode(usageBase+0x32E2B0,0xB5,0x9199BFDDU) &&
        MatchesCode(usageBase+0x3305C0,0x152,0x10497F6FU);
    Record(g_occupantPoseReady?"DECK_OCCUPANT_POSE_READY":"DECK_OCCUPANT_POSE_DISABLED native signature mismatch");
    InstallDeckUsageNodeHooks(usageBase);
    if(g_vehicleLevelReady)
    {
        NativeDeckCharacter::coherentGround=CoherentDeckGround;
        NativeDeckCharacter::publicGround=ResolvePublicGround;
    }
    InstallVehicleDriving();
    InstallVehicleWaterPumpHook();
    InstallVehicleBatteryHook();
    NativeTerrainQuery::Install(MatchesCode,ReadableSpan,Record);
    ShipCombat::Install(usageBase);
    BatteryHooks::Install(usageBase);
    InstallFloorHeightGuard(usageBase);
    if (KenshiLib::SUCCESS != KenshiLib::AddHook(titleAddress, TitleHook, &g_titleOriginal))
    { Record("Could not hook title screen; UI unavailable."); return; }
    Record("VEHICLE_READY: dedicated records only; explicit independent fleet selection; automatic preparation and safe passenger handoff.");
}
