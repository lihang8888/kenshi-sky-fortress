// SPDX-License-Identifier: GPL-3.0-or-later
#include "VehicleViewport.h"
#include "VehicleFollowCamera.h"
#include <cstdio>
#include <stdexcept>
#include <limits>
static void Check(bool ok,const char* why) { if(!ok) throw std::runtime_error(why); }
int main()
{
    try
    {
        {
            using namespace VehicleFollowCamera;
            MotionSwitch camera;
            Check(camera.update(true,false)==KEEP_VIEW,"idle load must preserve view");
            Check(camera.update(true,true)==START_FOLLOW_FREE,"departure follow");
            for(int j=0;j<100;++j) Check(camera.update(true,true)==KEEP_VIEW,"manual override or retarget lost");
            Check(camera.update(true,false)==STOP_TO_FREE,"arrival camera not free");
            Check(camera.update(true,false)==KEEP_VIEW,"manual parked view lost");
            Check(camera.update(true,true)==START_FOLLOW_FREE,"second departure");
            Check(camera.update(false,true)==KEEP_VIEW && camera.update(false,false)==KEEP_VIEW,"camera taken without control");
            Check(camera.update(true,true)==START_FOLLOW_FREE,"reacquired active ship");
            camera.reset();Check(camera.update(true,false)==KEEP_VIEW,"load resets previous movement");
        }
        VehicleViewport::Marker m;
        Check(VehicleViewport::Project(0,0,1,m) && !m.edge && m.x==0.5 && m.y==0.5,"visible target misprojected");
        Check(VehicleViewport::Project(10,2,1,m) && m.edge && m.x>0.9 && m.x<1,"right offscreen target lost");
        Check(VehicleViewport::Project(-10,2,-1,m) && m.edge && m.x<0.1,"behind target points to wrong side");
        Check(VehicleViewport::Project(0,0,0,m) && m.edge && m.y<1,"near-plane projection invalid");
        Check(!VehicleViewport::Project(std::numeric_limits<double>::infinity(),0,1,m),"nonfinite camera projection accepted");
        for(int x=-100;x<=100;++x) for(int y=-100;y<=100;++y)
            Check(VehicleViewport::Project(x,y,-0.1,m) && m.x>=0 && m.x<=1 && m.y>=0 && m.y<=1,"edge marker escapes viewport");
        typedef MovementControls::Vector V;
        const double view[4][4]={{0,0,1,-10},{0,1,0,-3},{-1,0,0,20},{0,0,0,1}};
        const double projection[4][4]={{1.5,0,0,0},{0,2,0,0},{0,0,-1,-2},{0,0,-1,0}};
        VehicleViewport::Marker expected;
        Check(VehicleViewport::ProjectWorld(V(120,3,10),V(),view,projection,expected) && !expected.edge &&
            fabs(expected.x-0.5)<1e-9 && fabs(expected.y-0.5)<1e-9,"rotated and translated camera not centered");
        const V origins[]={V(-30000,1800,12000),V(100000,-900,200000),V(-200000,6000,-400000)};
        for(int k=0;k<3;++k)
        {
            const V shift=origins[k];
            Check(VehicleViewport::ProjectWorld(V(120,3,10)+shift,shift,view,projection,m) &&
                m.edge==expected.edge && fabs(m.x-expected.x)<1e-9 && fabs(m.y-expected.y)<1e-9,
                "marker jumps when renderer origin changes in distant world coordinates");
            Check(VehicleViewport::ProjectWorld(V(-20,3,10)+shift,shift,view,projection,m) && m.edge,
                "behind-camera marker loses homogeneous W after rebase");
        }
        const double radius=VehicleViewport::HullRadius(40,10,80);
        Check(radius>91 && radius<92,"roof pivot framing omits lower hull");
        const double fovy=0.7853981634,wide=VehicleViewport::FrameDistance(radius,fovy,16.0/9,1);
        const double narrow=VehicleViewport::FrameDistance(radius,fovy,0.5,1);
        Check(wide>radius && narrow>wide,"narrow viewport fails to pull camera back");
        Check(asin(radius/wide)<fovy/2 && asin(radius/narrow)<atan(tan(fovy/2)*0.5),
            "reset sphere does not fit inside viewport");
        Check(VehicleViewport::FrameDistance(0,0,0,0)>=80,"small vehicle reset keeps character close-up");
        const double pi=3.14159265358979323846;
        Check(VehicleViewport::RearCorrection(pi-0.01,-pi+0.01,0.016)>0,"rear camera takes long way across north");
        Check(VehicleViewport::RearCorrection(-pi+0.01,pi-0.01,0.016)<0,"rear camera wrap reverses shortest direction");
        Check(fabs(VehicleViewport::RearCorrection(0,pi,5))<0.079,"camera resumes a stalled frame with a snap");
        Check(VehicleViewport::RearCorrection(0,pi,0)==0,"zero-time camera turns");
        {
            Check(VehicleFollowCamera::MaxHorizontalRadius(true,400.0)==900.0,"sky fortress horizontal pan radius");
            Check(VehicleFollowCamera::MaxHorizontalRadius(false,250.0)==350.0,"non-sky horizontal pan radius scales with hull");
            double lx=0.0,ly=300.0,lz=0.0;
            VehicleFollowCamera::ApplyWorldPan(100.0,0.0,pi*0.5,lx,lz,900.0);
            Check(fabs(lx)<1e-6 && fabs(lz-100.0)<1e-6,"world +X pan maps to local +Z at yaw pi/2");
            lx=800.0;lz=800.0;
            VehicleFollowCamera::ClampOffset(lx,ly,lz,900.0,-40.0,240.0);
            Check(fabs(std::sqrt(lx*lx+lz*lz)-900.0)<1e-6,"horizontal offset clamped to max radius");
            Check(ly==240.0,"vertical offset clamped to max height");
            ly=-100.0;
            VehicleFollowCamera::ClampOffset(lx,ly,lz,900.0,-40.0,240.0);
            Check(ly==-40.0,"vertical offset clamped to min height");
        }
        {
            const VehicleViewport::WaypointVisual nearV=VehicleViewport::ComputeWaypointVisual(200.0,300.0,1.0);
            const VehicleViewport::WaypointVisual midV=VehicleViewport::ComputeWaypointVisual(2000.0,2000.0,1.0);
            const VehicleViewport::WaypointVisual farV=VehicleViewport::ComputeWaypointVisual(7000.0,7000.0,1.0);
            const VehicleViewport::WaypointVisual ultraV=VehicleViewport::ComputeWaypointVisual(15000.0,15000.0,1.0);
            Check(fabs(nearV.beaconScale-0.66)<1e-9 && fabs(nearV.pillarRadius-0.28)<1e-9 && nearV.arrowAlpha==1.0 && nearV.distanceTier==0 && nearV.reticleSizePx==0,"near waypoint compact profile bounds");
            Check(midV.beaconScale>nearV.beaconScale && midV.pillarRadius>nearV.pillarRadius && midV.arrowAlpha==1.0 && midV.distanceTier==1 && midV.reticleSizePx==0,"mid waypoint scaling and tier");
            Check(farV.beaconScale>midV.beaconScale && farV.arrowAlpha==1.0 && farV.beamAlpha>0.0 && farV.beamAlpha<midV.beamAlpha && farV.distanceTier==2,"far keeps crisp compact 3D arrow and tall beacon spire");
            Check(fabs(ultraV.beaconScale-7.5)<1e-9 && fabs(ultraV.pillarRadius-2.2)<1e-9 && ultraV.arrowAlpha==1.0 && ultraV.beamAlpha>0.25 && ultraV.distanceTier==2,"ultra-far clamps compact scale and keeps spire visible");

            const VehicleViewport::WaypointVisual arr0=VehicleViewport::ComputeWaypointVisual(200.0,5.0,1.0);
            const VehicleViewport::WaypointVisual arrMid=VehicleViewport::ComputeWaypointVisual(200.0,18.0,1.0);
            Check(arr0.arrowAlpha==0.0 && arr0.beamAlpha==0.0 && arrMid.arrowAlpha>0.0 && arrMid.arrowAlpha<nearV.arrowAlpha && arrMid.beamAlpha>0.0 && arrMid.beamAlpha<nearV.beamAlpha,"arrival fades arrow and beam before reaching 8m");

            const VehicleViewport::WaypointVisual pulseHot=VehicleViewport::ComputeWaypointVisual(1000.0,1000.0,0.05);
            const VehicleViewport::WaypointVisual pulseIdle=VehicleViewport::ComputeWaypointVisual(1000.0,1000.0,0.6);
            Check(pulseHot.pulse>0.7 && pulseIdle.pulse==0.0 && pulseHot.beaconScale>pulseIdle.beaconScale && pulseHot.beamAlpha>pulseIdle.beamAlpha,"click pulse boosts 3D arrow scale and beam");

            // Underwater hits project back along the view ray onto water level Y=100.0
            const V waterHit=VehicleViewport::ClampHitToWaterPlane(V(0,300,0),V(1,-1,0),V(250,50,0),100.0);
            Check(fabs(waterHit.y-100.0)<1e-9 && fabs(waterHit.x-200.0)<1e-9 && fabs(waterHit.z)<1e-9,"underwater ray hit projects onto Y=100 water surface");
            const V landHit=VehicleViewport::ClampHitToWaterPlane(V(0,300,0),V(1,-1,0),V(180,120,0),100.0);
            Check(fabs(landHit.x-180.0)<1e-9 && fabs(landHit.y-120.0)<1e-9,"above-water hit preserved untouched");

            // Vertical beacon spire always reaches above ship/goal cruise altitude and stays >=240u
            Check(fabs(VehicleViewport::ComputeBeaconHeight(120.0,200.0,220.0)-240.0)<1e-9,"low cruise keeps minimum 240u beacon spire");
            Check(fabs(VehicleViewport::ComputeBeaconHeight(137.0,2400.0,2200.0)-(2400.0+80.0-137.0))<1e-9,"high cruise spire rises above cruise altitude");
            Check(fabs(VehicleViewport::ComputeBeaconHeight(0.0,6000.0,6000.0)-4500.0)<1e-9,"spire clamps at 4500u");

            Check(VehicleViewport::DirectionArrow(0)==std::wstring(L"→") &&
                  VehicleViewport::DirectionArrow(2)==std::wstring(L"↓") &&
                  VehicleViewport::DirectionArrow(4)==std::wstring(L"←") &&
                  VehicleViewport::DirectionArrow(6)==std::wstring(L"↑"),"direction arrow mapping");
            Check(VehicleViewport::FormatDistance(850.0)==std::wstring(L"850m") &&
                  VehicleViewport::FormatDistance(3400.0)==std::wstring(L"3.4km"),"distance formatting m vs km");

            // SelectWaypointAnchor preserves flight-plane goal when hasSurface==false (even at 5km loaded terrain),
            // uses exact clickSurface when hasSurface==true within 30u XZ, and ignores stale surface >30u away.
            const V goal5k(-40608.9,2159.0,-29972.1);
            const V terrain5k(-40608.9,150.0,-29972.1);
            const V staleSurface(-42000.0,150.0,-29972.1);
            const V aHit=VehicleViewport::SelectWaypointAnchor(goal5k,terrain5k,true);
            const V aPlane=VehicleViewport::SelectWaypointAnchor(goal5k,terrain5k,false);
            const V aStale=VehicleViewport::SelectWaypointAnchor(goal5k,staleSurface,true);
            Check(fabs(aHit.y-150.0)<1e-9,"real terrain click preserves exact surface point");
            Check(fabs(aPlane.y-2159.0)<1e-9,"flight-plane click must stay at goal.y and never snap to terrain");
            Check(fabs(aStale.y-2159.0)<1e-9,"stale surface outside 30u falls back to goal");

            // WaypointLocalPosition must be mode-invariant across Kenshi's propagate=false
            // (dynRootPos == -relOrigin) and propagate=true (dynRootPos == 0) modes.
            const V relOrig(-42101.8,0.0,-30966.5);
            const V anchorW(-43130.8,455.145,-29800.6);
            const V dynNonProp(-relOrig.x,-relOrig.y,-relOrig.z);
            const V locNonProp=VehicleViewport::WaypointLocalPosition(anchorW,relOrig,dynNonProp);
            const V derivedNonProp=dynNonProp+locNonProp;
            const V expectedDerived=anchorW-relOrig;
            Check(fabs(locNonProp.x-anchorW.x)<1e-6 && fabs(locNonProp.y-anchorW.y)<1e-6 && fabs(locNonProp.z-anchorW.z)<1e-6,
                "non-propagated dynRoot expects world coords without double subtraction");
            Check(fabs(derivedNonProp.x-expectedDerived.x)<1e-6 && fabs(derivedNonProp.y-expectedDerived.y)<1e-6 && fabs(derivedNonProp.z-expectedDerived.z)<1e-6,
                "non-propagated derived position must equal anchorWorld - relOrigin");

            const V locProp=VehicleViewport::WaypointLocalPosition(anchorW,relOrig,V());
            const V derivedProp=locProp;
            Check(fabs(derivedProp.x-expectedDerived.x)<1e-6 && fabs(derivedProp.y-expectedDerived.y)<1e-6 && fabs(derivedProp.z-expectedDerived.z)<1e-6,
                "propagated dynRoot derived position must also equal anchorWorld - relOrigin");
        }
        std::puts("VehicleViewport: PASS (rebased world/camera projection, behind/edge markers, hull/FOV/aspect framing, bounded follow camera pan, waypoint scaling)");return 0;
    }
    catch(const std::exception& e) { std::printf("FAIL: %s\n",e.what());return 1; }
}
