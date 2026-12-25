// SPDX-License-Identifier: GPL-3.0-or-later
#include "DeckPlacementSnap.h"
#include "VehicleCollision.h"
#include <cstdio>
#include <map>
#include <limits>
#include <stdexcept>

using namespace DeckPlacementSnap;

static void Check(bool value, const char* message)
{
    if (!value)
        throw std::runtime_error(message);
}

struct GunRecord
{
    int ship,slot;
    GunRecord(int id=0,int s=-1):ship(id),slot(s) {}
    int owner() const {return ship;}
};
static void TestGunBatch()
{
    const double old[][3]={{-243.14,16,692.08},{231.13,16,690.65},
                           {-306.54,16,-825.86},{156.42,16,-830.60}};
    for(int i=0;i<4;++i)
        Check(GunSocket(old[i][0],old[i][1],old[i][2])<0,"accepted 198 misplaced turret");
    std::map<int,GunRecord> previews;
    for(int i=0;i<8;++i)
    {
        Check(!GunSocketBusy(previews,i,7,i),"unused slot refused");
        previews[i]=GunRecord(7,i);
        Check(!GunSocketBusy(previews,i,7,i) && GunSocketBusy(previews,9,7,i) &&
              !GunSocketBusy(previews,9,8,i),"preview reservation identity");
    }
    MountNodeCandidate twins[2]={{240,0,500},{266,0,500}};
    Check(PickMountNodeAlongRay(241,0,0,0,0,1,twins,2,5000)==0 &&
          PickMountNodeAlongRay(265,0,0,0,0,1,twins,2,5000)==1,"adjacent gun selection");
    const int order[]={6,2,0,5,3,4,7,1};
    for(int degree=0;degree<360;++degree) for(int j=0;j<8;++j)
    {
        const int i=order[j];
        const double yaw=degree*3.141592653589793/180.0;
        const bool aft=(i&2)!=0;
        const double x=((i&1)?1:-1)*(i>=4?266.0:240.0),z=aft?-865.5:(i>=4?699.5:693.5);
        const double y=-48+SkyGunDeck::MountLift,dir=aft?-1.0:1.0;
        const GunRotation q(i);
        const double cy=cos(yaw*0.5),sy=sin(yaw*0.5);
        const float ww=float(cy*q.w-sy*q.y),wx=float(cy*q.x+sy*q.z);
        const float wy=float(cy*q.y+sy*q.w),wz=float(cy*q.z-sy*q.x);
        const double a=cy*ww+sy*wy,b=cy*wx-sy*wz,c=cy*wy-sy*ww,d=cy*wz+sy*wx;
        const double tilt=15*3.141592653589793/180;
        Check(fabs(2*(c*d-a*b)+sin(tilt))<1e-5 &&
              fabs(1-2*(b*b+c*c)-dir*cos(tilt))<1e-5,"wrong outboard pitch");
        const PointXZ w=LocalToWorldXZ(53187.6914,-92378.17969,yaw,x,z);
        const PointXZ p=WorldToLocalXZ(53187.6914,-92378.17969,yaw,float(w.x),float(w.z));
        Check(GunPoseValid(previews[i].slot,p.x,y,p.z,a,b,c,d,true) &&
              GunPoseValid(i,p.x,y,p.z,-a,-b,-c,-d,true),"mixed turret batch");
        Check(OccupiedGunSocket(p.x,-46.9,p.z)==(i<4?i:-1) && GunSocket(p.x,-46.9,p.z)==-1,
              "legacy turret reserves slot but cannot snap");
        Check(GunCommitMatch(i,GunSocket(p.x,y,p.z),float(w.x)-w.x,float(w.z)-w.z) &&
              !GunCommitMatch(i,-1,0,0) && !GunCommitMatch(i,i^1,0,0) && !GunCommitMatch(i,i,.45,.45),
              "frozen gun confirmation after preview release");
        Check(!GunPoseValid(i,p.x,16,p.z,a,b,c,d,true) && !GunPoseValid(i,p.x,y,p.z,a,-b,c,-d,true) &&
            !GunPoseValid(i,p.x,y,p.z,a,b,c,d,false) && !GunPoseValid(i^1,p.x,y,p.z,a,b,c,d,true) &&
            !GunPoseValid(i,p.x,y,p.z,aft?0:1,0,aft?1:0,0,true),
            "bad elevation, facing, attachment or wrong preview");
    }
    previews.erase(2);
    Check(!GunSocketBusy(previews,9,7,2) && GunSocketBusy(previews,9,7,6),"release only cancelled slot");
    Check(GunSocket(240,std::numeric_limits<double>::infinity(),693.5)==-1,"non-finite socket");
    std::puts("PASS gun sockets: logged misplaced batch, 360 headings x 4, reservations, release and facing");
}

static void TestGunMouse()
{
    const double coords[][3]={{-265.953,-49.9929,699.535},{-239.978,-49.9929,693.57},
        {239.772,-49.9929,693.475},{265.733,-49.9929,699.428}};
    for(int i=0;i<4;++i)
    {
        const double* p=coords[i];
        Check(GunUsageSlot(p[0],p[1],p[2],true,true) && !GunUsageSlot(p[0],p[1],p[2],false,true) &&
            !GunUsageSlot(p[0],p[1],p[2],true,false) && !GunUsageSlot(p[0],p[1]+12,p[2],true,true),
            "217 lowered gun socket filter");
    }
    for(int i=0;i<360;++i)
    {
        const double a=i*3.141592653589793/180.,dx=sin(a),dz=cos(a);
        double distance=0,c=0;
        Check(GunMouseDistance(-100*dx,7,-100*dz,dx,0,dz,101,distance,c) &&
            fabs(distance-96.5)<1e-6 && c==7,"gun receiver selection");
        Check(GunMouseDistance(-100*dx,2.5,-100*dz,dx,0,dz,101,distance,c) &&
            fabs(distance-97.5)<1e-6 && c==2.5,"gun base selection");
        Check(!GunMouseDistance(-100*dx,7,-100*dz,dx,0,dz,96,distance,c) &&
            !GunMouseDistance(100*dx,7,100*dz,dx,0,dz,999,distance,c),"wall and behind camera");
    }
    double d=0,h=0;
    Check(GunMouseDistance(0,100,0,0,-1,0,120,d,h) && fabs(d-89.5)<.001 &&
        !GunMouseDistance(26,100,6,0,-1,0,200,d,h) && !GunMouseDistance(0,100,0,0,0,0,100,d,h),
        "overhead, neighbouring turret and invalid ray");
    std::puts("PASS 218 gun mouse: four saved mounts, 360 directions, occlusion and adjacent guns");
}

int main()
{
    try
    {
        TestGunBatch();
        TestGunMouse();
        // 1. WorldToLocalXZ / LocalToWorldXZ round-trip and agreement with VehicleCollision::InPartMargin.
        const double yaws[4] = { 0.0, 0.7853981633974483, -1.2, 3.1415926535897932 };
        const double cx = -2842.5;
        const double cz = 23808.25;
        for (int yi = 0; yi < 4; ++yi)
        {
            const double yaw = yaws[yi];
            VehicleCollision::Box box;
            box.center = VehicleCollision::Vector(cx, 612.0, cz);
            box.half = VehicleCollision::Vector(500.0, 24.0, 600.0);
            box.yaw = yaw;

            const double testLocalX[4] = { 0.0, 499.0, -501.0, 569.0 };
            const double testLocalZ[4] = { 0.0, -599.0, 605.0, -650.0 };
            for (int pi = 0; pi < 4; ++pi)
            {
                const PointXZ world = LocalToWorldXZ(cx, cz, yaw, testLocalX[pi], testLocalZ[pi]);
                const PointXZ back = WorldToLocalXZ(cx, cz, yaw, world.x, world.z);
                Check(std::fabs(back.x - testLocalX[pi]) < 1e-8 && std::fabs(back.z - testLocalZ[pi]) < 1e-8,
                    "WorldToLocalXZ/LocalToWorldXZ round-trip mismatch");

                const bool insideLocal = (std::fabs(testLocalX[pi]) <= 500.0 + 70.0) &&
                    (std::fabs(testLocalZ[pi]) <= 600.0 + 70.0);
                const bool insidePart = VehicleCollision::InPartMargin(
                    VehicleCollision::Vector(world.x, 628.0, world.z), box, 70.0);
                Check(insideLocal == insidePart, "WorldToLocalXZ disagrees with VehicleCollision::InPartMargin");
            }
        }

        // 2. ClampToDeckEdgeXZ on unrotated and rotated SkyFortress (500 x 600, stickyExtra = 140).
        {
            double outX = 0.0, outZ = 0.0;
            // Inside deck: unchanged.
            Check(ClampToDeckEdgeXZ(cx, cz, 0.0, 500.0, 600.0, 0.0, 140.0, cx + 120.0, cz - 250.0, outX, outZ),
                "inside deck rejected");
            Check(std::fabs(outX - (cx + 120.0)) < 1e-9 && std::fabs(outZ - (cz - 250.0)) < 1e-9,
                "inside deck position altered");

            // Just outside side rim: clamped onto +500 edge while preserving Z.
            Check(ClampToDeckEdgeXZ(cx, cz, 0.0, 500.0, 600.0, 0.0, 140.0, cx + 540.0, cz + 100.0, outX, outZ),
                "near side rim rejected");
            Check(std::fabs(outX - (cx + 500.0)) < 1e-9 && std::fabs(outZ - (cz + 100.0)) < 1e-9,
                "near side rim not clamped onto deck edge");

            // Corner outside rim within sticky band: clamped to (-500, +600).
            Check(ClampToDeckEdgeXZ(cx, cz, 0.0, 500.0, 600.0, 0.0, 140.0, cx - 610.0, cz + 700.0, outX, outZ),
                "near corner within sticky band rejected");
            Check(std::fabs(outX - (cx - 500.0)) < 1e-9 && std::fabs(outZ - (cz + 600.0)) < 1e-9,
                "near corner not clamped cleanly");

            // Beyond sticky band: release to ground.
            Check(!ClampToDeckEdgeXZ(cx, cz, 0.0, 500.0, 600.0, 0.0, 140.0, cx + 650.0, cz, outX, outZ),
                "point beyond sticky band did not release");

            // Rotated deck sticky clamp & round-trip.
            const double yaw = 0.65;
            const PointXZ edgeProbe = LocalToWorldXZ(cx, cz, yaw, 550.0, -320.0);
            Check(ClampToDeckEdgeXZ(cx, cz, yaw, 500.0, 600.0, 0.0, 140.0, edgeProbe.x, edgeProbe.z, outX, outZ),
                "rotated near rim rejected");
            const PointXZ clampedLocal = WorldToLocalXZ(cx, cz, yaw, outX, outZ);
            Check(std::fabs(clampedLocal.x - 500.0) < 1e-8 && std::fabs(clampedLocal.z - (-320.0)) < 1e-8,
                "rotated near rim local clamp incorrect");

            // Non-finite input must fail cleanly.
            const double inf = std::numeric_limits<double>::infinity();
            Check(!ClampToDeckEdgeXZ(cx, cz, yaw, 500.0, 600.0, 0.0, 140.0, inf, cz, outX, outZ),
                "non-finite input accepted");

            // SkyFortress extended gasbag build envelope (800 x 720, stickyExtra = 100) at live save pose.
            const double liveShipX = -4685.14;
            const double liveShipZ = 28350.5;
            const double liveYaw = -1.19416;
            VehicleCollision::Box gasbagBuildBox;
            gasbagBuildBox.center = VehicleCollision::Vector(liveShipX, 428.778, liveShipZ);
            gasbagBuildBox.half = VehicleCollision::Vector(800.0, 24.0, 720.0);
            gasbagBuildBox.yaw = liveYaw;
            // Live id=12-zone30.38-INGAME at local (-627.4, +181.7) on port gasbag.
            const PointXZ gasbagBuilding = LocalToWorldXZ(liveShipX, liveShipZ, liveYaw, -627.4, 181.7);
            Check(VehicleCollision::InPartMargin(VehicleCollision::Vector(gasbagBuilding.x, 444.778, gasbagBuilding.z), gasbagBuildBox, 0.0),
                "port gasbag building must be inside 800x720 build envelope");
            Check(ClampToDeckEdgeXZ(liveShipX, liveShipZ, liveYaw, 800.0, 720.0, 0.0, 100.0, gasbagBuilding.x, gasbagBuilding.z, outX, outZ) &&
                std::fabs(outX - gasbagBuilding.x) < 1e-8 && std::fabs(outZ - gasbagBuilding.z) < 1e-8,
                "gasbag building position unexpectedly clamped");
            // Outer gasbag rim sticky clamp (lx = -840) clamps to -800; past -910 releases.
            const PointXZ gasbagRimProbe = LocalToWorldXZ(liveShipX, liveShipZ, liveYaw, -840.0, 200.0);
            Check(ClampToDeckEdgeXZ(liveShipX, liveShipZ, liveYaw, 800.0, 720.0, 0.0, 100.0, gasbagRimProbe.x, gasbagRimProbe.z, outX, outZ),
                "gasbag rim within sticky band rejected");
            const PointXZ gasbagRimLocal = WorldToLocalXZ(liveShipX, liveShipZ, liveYaw, outX, outZ);
            Check(std::fabs(gasbagRimLocal.x - (-800.0)) < 1e-8 && std::fabs(gasbagRimLocal.z - 200.0) < 1e-8,
                "gasbag rim sticky clamp incorrect");
            const PointXZ gasbagFarProbe = LocalToWorldXZ(liveShipX, liveShipZ, liveYaw, -910.0, 200.0);
            Check(!ClampToDeckEdgeXZ(liveShipX, liveShipZ, liveYaw, 800.0, 720.0, 0.0, 100.0, gasbagFarProbe.x, gasbagFarProbe.z, outX, outZ),
                "probe beyond gasbag sticky band failed to release");
        }

        // 3. SanitizeTownZoneEntry (vanilla infinite-loop threshold |center - zz| > 2).
        {
            // Valid entries within <= 2 in both axes must stay untouched.
            int zx = 28, zy = 37;
            Check(!SanitizeTownZoneEntry(30, 37, zx, zy) && zx == 28 && zy == 37,
                "distance-2 X entry wrongly modified");
            zx = 30; zy = 35;
            Check(!SanitizeTownZoneEntry(30, 37, zx, zy) && zx == 30 && zy == 35,
                "distance-2 Y entry wrongly modified");

            // Exact SkyFortress_Rescue_4637 hanging case: center (31,37), entry (28,36), |dx|=3 > 2.
            zx = 28; zy = 36;
            Check(SanitizeTownZoneEntry(31, 37, zx, zy) && zx == 31 && zy == 37,
                "Rescue_4637 out-of-range zone not sanitized");

            // Exact SkyFortress_Rescue_4636 hanging case: center (32,37), entry (28,37), |dx|=4 > 2.
            zx = 28; zy = 37;
            Check(SanitizeTownZoneEntry(32, 37, zx, zy) && zx == 32 && zy == 37,
                "Rescue_4636 out-of-range zone not sanitized");

            // Negative / Y-axis out-of-range |dy|=3 > 2.
            zx = 10; zy = 13;
            Check(SanitizeTownZoneEntry(10, 10, zx, zy) && zx == 10 && zy == 10,
                "Y out-of-range zone not sanitized");
        }

        // 4. PickMountNodeAlongRay (hull belly searchlight node snapping & occlusion).
        {
            MountNodeCandidate cands[4] = {
                { 0.0, 0.0, 500.0 },    // front port/center-ish node
                { 18.0, 0.0, 500.0 },   // off-axis within 24u..90u tol at t=500 (tol=27.5)
                { 60.0, 0.0, 500.0 },   // outside tol
                { 2.0, 0.0, 1100.0 }    // far-side hull node behind closer front node
            };
            // Exact hit on candidate 0 beats closer-ratio tie vs far node 3
            Check(PickMountNodeAlongRay(0.0, 0.0, 0.0, 0.0, 0.0, 1.0, cands, 4, 5000.0) == 0,
                "exact front mount node should beat far-side node");
            // Ray aimed at (18, 0, 500) within tol picks candidate 1
            Check(PickMountNodeAlongRay(20.0, 0.0, 0.0, 0.0, 0.0, 1.0, cands, 4, 5000.0) == 1,
                "off-axis within tolerance should match candidate 1");
            // Ray far off at x=95 misses all nodes within tolerance
            Check(PickMountNodeAlongRay(95.0, 0.0, 0.0, 0.0, 0.0, 1.0, cands, 4, 5000.0) == -1,
                "ray outside tolerance should return -1");
            // Behind camera (dz=-1) returns -1
            Check(PickMountNodeAlongRay(0.0, 0.0, 0.0, 0.0, 0.0, -1.0, cands, 4, 5000.0) == -1,
                "node behind camera must not match");
            // Occlusion (deck house wall closer at t=300 < node at 500) returns -1
            Check(PickMountNodeAlongRay(0.0, 0.0, 0.0, 0.0, 0.0, 1.0, cands, 4, 300.0) == -1,
                "occluded mount node beyond maxRayDist must not match");
            // Front-vs-far tie-break when both are closely aligned within 8% ratio delta
            MountNodeCandidate sym[2] = {
                { 1.5, 0.0, 1200.0 },   // far node (tol=66, ratio=0.0227)
                { 1.0, 0.0, 400.0 }     // near node (tol=24, ratio=0.0417, delta=0.019 < 0.08)
            };
            Check(PickMountNodeAlongRay(0.0, 0.0, 0.0, 0.0, 0.0, 1.0, sym, 2, 5000.0) == 1,
                "near front-facing node should win close ratio tie over far-side node");
        }

        // 5. ResolveDeckTerrainRendererHeight (out-of-scope placed-preview usageNode revalidation).
        {
            double outH = 0.0;
            // Main deck usageNode right on deck (active or inactive scope).
            Check(ResolveDeckTerrainRendererHeight(1056.0, 1055.0, true, outH) && std::fabs(outH - 1055.0) < 1e-9,
                "in-scope deck usageNode not snapped to deckTopY");
            Check(ResolveDeckTerrainRendererHeight(1056.0, 1055.0, false, outH) && std::fabs(outH - 1055.0) < 1e-9,
                "out-of-scope deck usageNode not snapped to deckTopY");

            // Lowered build offset (-20u): snapped to 1055 (within native 40u usageNode check).
            Check(ResolveDeckTerrainRendererHeight(1036.0, 1055.0, false, outH) && std::fabs(outH - 1055.0) < 1e-9,
                "lowered deck offset usageNode not kept valid");

            // Hull belly mount (~66u below main deck): stays at own posY within -80 lower bound.
            Check(ResolveDeckTerrainRendererHeight(989.0, 1055.0, false, outH) && std::fabs(outH - 989.0) < 1e-9,
                "hull belly mount outside renderer height band");

            // Elevated roof/turret (~100u above deck): stays at own posY within +180 upper bound.
            Check(ResolveDeckTerrainRendererHeight(1155.0, 1055.0, false, outH) && std::fabs(outH - 1155.0) < 1e-9,
                "elevated turret/roof outside renderer height band");

            // Far ground below sky ship and far sky above ship must reject to native terrain.
            Check(!ResolveDeckTerrainRendererHeight(600.0, 1055.0, false, outH),
                "ground height far below sky ship wrongly intercepted");
            Check(!ResolveDeckTerrainRendererHeight(1300.0, 1055.0, false, outH),
                "far above ship wrongly intercepted");

            const double inf = std::numeric_limits<double>::infinity();
            Check(!ResolveDeckTerrainRendererHeight(inf, 1055.0, false, outH),
                "non-finite posY accepted");
            Check(!ResolveDeckTerrainRendererHeight(1055.0, inf, false, outH),
                "non-finite deckTopY accepted");
        }

        std::puts("PASS DeckPlacementSnap: world/local deck transforms, sticky edge clamping, town zone sanitization, mount node ray snap, and renderer height resolution");
        return 0;
    }
    catch (const std::exception& e)
    {
        std::printf("FAIL DeckPlacementSnap: %s\n", e.what());
        return 1;
    }
}
