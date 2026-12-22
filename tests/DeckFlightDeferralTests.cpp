// SPDX-License-Identifier: GPL-3.0-or-later
#include "DeckFacilityIndex.h"
#include <cstdio>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

using namespace DeckFlightDeferral;
static void Check(bool ok, const char* why) { if(!ok) throw std::runtime_error(why); }

static void FacilityScale()
{
    Check(KeepNative(7,7) && KeepNative(8,16) && !KeepNative(9,9) && !KeepNative(1,17),"native budget");
    std::vector<PickBox> boxes;
    std::vector<PropInfo> props;
    std::vector<Vector> crew;
    for(size_t i=0;i<4096;++i)
    {
        double x=double(i%64)*12-384,z=double(i/64)*12-384,y=double(i%3)*5;
        if(i%17==1) { x-=12;y=props.back().bounds.maxY; }
        const Vector l(x,y,z),h(x+8,y+5,z+8);
        boxes.push_back(PickBox(l,h));
        PropInfo info;
        info.index=i*2;
        info.isPureFixtureClass=true;
        info.bounds=BoxInfo(l.x,h.x,l.y,h.y,l.z,h.z);
        props.push_back(info);
    }
    FacilityIndex index;
    index.build(boxes);
    std::vector<size_t> ids,expected;
    ids.reserve(boxes.size());
    size_t stackTests=0,visited=0,hitCount=0;
    for(size_t i=0;i<boxes.size();++i)
    {
        index.stackCandidates(props[i].bounds,ids);
        stackTests+=ids.size();
        Check(ShouldDeferFlightPhysics(props[i],props,crew,&ids)==ShouldDeferFlightPhysics(props[i],props,crew),
            "stack classification differed from full scan");
    }
    for(int i=0;i<1024;++i)
    {
        Vector origin((i%64)*12-381,80,((i*13)%64)*12-381);
        Vector dir(i%4==0?0.2:0,-1,i%7==0?-0.4:0);
        double limit=i%8==0?30:1000;
        if(i%16==1) { origin=Vector(-400,3,origin.z);dir=Vector(1,0,0); }
        if(i%16==2) origin.y=3;
        visited+=index.trace(origin,dir,limit,ids);
        hitCount+=ids.size();
        std::sort(ids.begin(),ids.end());
        expected.clear();
        for(size_t j=0;j<boxes.size();++j)
        {
            const RayHit hit=IntersectLocalRayBox(origin,dir,boxes[j].localMin,boxes[j].localMax);
            if(hit.hit && hit.distance<=limit) expected.push_back(j);
        }
        Check(expected==ids,"BVH culled a hit or emitted duplicate candidates");
    }
    Check(hitCount && visited<1024*256 && stackTests<4096*32,"sparse layout failed to prune");
    std::printf("Facility index: 4096 props, 1024 rays, %u node visits, %u candidates, %u stack candidates\n",
        unsigned(visited),unsigned(hitCount),unsigned(stackTests));
    index.clear();
    Check(!index.trace(Vector(),Vector(1,0,0),1000,ids) && ids.empty(),"old entries after flush");
    boxes.resize(1);boxes[0].localMin.x=boxes[0].localMax.x+1;
    bool rejected=false;
    try { index.build(boxes); } catch(const std::exception&) { rejected=true; }
    Check(rejected,"invalid box accepted");
}

int main()
{
    try
    {
        FacilityScale();
        std::vector<PropInfo> props;
        std::vector<Vector> crew;

        // 0: Overhanging gasbag catwalk / house (BUILDINGS / interior -> never deferred)
        PropInfo house;
        house.index = 0;
        house.bounds = BoxInfo(600, 760, 16, 80, -100, 100);
        house.hasInterior = true;
        house.isStructuralCategory = true;
        props.push_back(house);

        // 1: Pure battery bank sitting flat on deck with nothing above and no crew near
        PropInfo battery;
        battery.index = 1;
        battery.bounds = BoxInfo(10, 24, 16, 32, 10, 24);
        battery.isPureFixtureClass = true;
        props.push_back(battery);

        // 2: Hydroponic tray with another tray stacked right above it -> tray 2 stays load-bearing
        PropInfo lowerRack;
        lowerRack.index = 2;
        lowerRack.bounds = BoxInfo(-100, -70, 16, 28, -50, -20);
        lowerRack.isPureFixtureClass = true;
        props.push_back(lowerRack);

        PropInfo upperRack;
        upperRack.index = 3;
        upperRack.bounds = BoxInfo(-100, -70, 28, 40, -50, -20);
        upperRack.isPureFixtureClass = true;
        props.push_back(upperRack);

        // 4: Gangway winch -> never deferred
        PropInfo winch;
        winch.index = 4;
        winch.bounds = BoxInfo(-20, 20, 16, 90, 560, 600);
        winch.isGangwayWinch = true;
        winch.isPureFixtureClass = true;
        props.push_back(winch);

        // 5: Unknown structural prop / catwalk platform (isPureFixtureClass = false)
        PropInfo catwalk;
        catwalk.index = 5;
        catwalk.bounds = BoxInfo(520, 620, 14, 18, 200, 260);
        props.push_back(catwalk);

        // Crew standing near (-200, 16, 200)
        crew.push_back(Vector(-200, 16, 200));

        // 6: Fixture directly under crew's feet -> stays load-bearing
        PropInfo stoodOn;
        stoodOn.index = 6;
        stoodOn.bounds = BoxInfo(-210, -190, 14, 18, 190, 210);
        stoodOn.isPureFixtureClass = true;
        props.push_back(stoodOn);

        Check(!ShouldDeferFlightPhysics(props[0], props, crew), "interior house deferred");
        Check(ShouldDeferFlightPhysics(props[1], props, crew), "free battery not deferred");
        Check(!ShouldDeferFlightPhysics(props[2], props, crew), "stacked base deferred");
        Check(ShouldDeferFlightPhysics(props[3], props, crew), "top fixture not deferred");
        Check(!ShouldDeferFlightPhysics(props[4], props, crew), "gangway winch deferred");
        Check(!ShouldDeferFlightPhysics(props[5], props, crew), "unknown/catwalk platform deferred");
        Check(!ShouldDeferFlightPhysics(props[6], props, crew), "crew-supported prop deferred");

        // 1st-floor indoor machine inside an enclosing house shell and underneath 2nd-floor items (+40u above)
        {
            std::vector<PropInfo> indoorProps;
            std::vector<Vector> emptyCrew;

            PropInfo shell;
            shell.index = 0;
            shell.bounds = BoxInfo(-200, -100, 16, 96, -200, -100);
            shell.hasInterior = true;
            shell.isStructuralCategory = true;
            indoorProps.push_back(shell);

            PropInfo bench1F;
            bench1F.index = 1;
            bench1F.bounds = BoxInfo(-160, -140, 18, 28, -160, -140);
            bench1F.isPureFixtureClass = true;
            bench1F.isInsideBuilding = true;
            indoorProps.push_back(bench1F);

            PropInfo box2F;
            box2F.index = 2;
            box2F.bounds = BoxInfo(-160, -140, 68, 78, -160, -140);
            box2F.isPureFixtureClass = true;
            box2F.isInsideBuilding = true;
            indoorProps.push_back(box2F);

            PropInfo boxOnBench1F;
            boxOnBench1F.index = 3;
            boxOnBench1F.bounds = BoxInfo(-160, -140, 28, 36, -160, -140);
            boxOnBench1F.isPureFixtureClass = true;
            boxOnBench1F.isInsideBuilding = true;

            Check(ShouldDeferFlightPhysics(indoorProps[1], indoorProps, emptyCrew),
                "1F indoor machine blocked by enclosing shell or far 2F item");
            Check(ShouldDeferFlightPhysics(indoorProps[2], indoorProps, emptyCrew),
                "2F indoor machine should be deferred");

            indoorProps.push_back(boxOnBench1F);
            Check(!ShouldDeferFlightPhysics(indoorProps[1], indoorProps, emptyCrew),
                "direct item resting on 1F machine must still prevent deferral");
        }

        // Virtual Ray-OBB intersection tests
        {
            const Vector bmin(-5.0, -2.0, -4.0), bmax(5.0, 2.0, 4.0);
            const RayHit hitFront = IntersectLocalRayBox(Vector(0.0, 0.0, 15.0), Vector(0.0, 0.0, -1.0), bmin, bmax);
            Check(hitFront.hit && std::fabs(hitFront.distance - 11.0) < 1e-6 &&
                  std::fabs(hitFront.localNormal.z - 1.0) < 1e-6, "ray hit front +Z face mismatch");

            const RayHit hitSide = IntersectLocalRayBox(Vector(-10.0, 0.0, 0.0), Vector(2.0, 0.0, 0.0), bmin, bmax);
            Check(hitSide.hit && std::fabs(hitSide.distance - 5.0) < 1e-6 &&
                  std::fabs(hitSide.localNormal.x + 1.0) < 1e-6, "unnormalized ray hit -X face mismatch");

            const RayHit miss = IntersectLocalRayBox(Vector(0.0, 10.0, 15.0), Vector(0.0, 0.0, -1.0), bmin, bmax);
            Check(!miss.hit, "miss above box unexpectedly hit");

            const RayHit behind = IntersectLocalRayBox(Vector(0.0, 0.0, 15.0), Vector(0.0, 0.0, 1.0), bmin, bmax);
            Check(!behind.hit, "box behind ray unexpectedly hit");

            const RayHit inside = IntersectLocalRayBox(Vector(0.0, 0.0, 0.0), Vector(0.0, 1.0, 0.0), bmin, bmax);
            Check(inside.hit && std::fabs(inside.distance - 0.0) < 1e-6, "origin inside box should return t=0");
        }

        // Verify pose restoration across translation + 90-degree yaw rotation
        const DeckRigid::Transform shipDelta(Vector(100, 200, 300), Vector(500, 250, -100), 1.5707963267948966);
        DeckRigid::Matrix id;
        for(int i = 0; i < 9; ++i) id.value[i] = (i % 4 == 0) ? 1.0f : 0.0f;
        const Vector initPos(110, 216, 300); // ship + (10, 16, 0)
        Vector outPos;
        DeckRigid::Matrix outRot;
        RestoreWorldPose(shipDelta, initPos, id, outPos, outRot);
        // +90 deg yaw moves +X toward -Z in DeckRigid::Transform: (c*10 + s*0, 16, -s*10 + c*0) = (0, 16, -10)
        Check(std::fabs(outPos.x - 500.0) < 1e-4 && std::fabs(outPos.y - 266.0) < 1e-4 && std::fabs(outPos.z - (-110.0)) < 1e-4,
            "world pose restore mismatch");
        Check(outRot.valid(), "restored rotation matrix invalid");

        // Regression test for 0.0.46.64 landing abort bug:
        // Deck deferral collision cache invalidation must only bump proxyEpoch (InvalidateProxies),
        // never physicalEpoch (Invalidate), so NativeTerrainQuery::Capture::unchanged() does not cancel landing.
        {
            std::ifstream colSrc("src/NativeVehicleCollision.h", std::ios::binary);
            Check(colSrc.good(), "missing src/NativeVehicleCollision.h");
            std::ostringstream colBuf; colBuf << colSrc.rdbuf();
            const std::string colStr = colBuf.str();
            Check(colStr.find("static volatile LONG proxyEpoch=0;") != std::string::npos, "proxyEpoch missing");
            Check(colStr.find("inline void InvalidateProxies()") != std::string::npos, "InvalidateProxies missing");
            Check(colStr.find("proxyEpochCached == observedProxy") != std::string::npos ||
                  colStr.find("proxyEpochCached==observedProxy") != std::string::npos, "ProxyCache proxyEpoch check missing");

            std::ifstream labSrc("src/FloatingBaseMovementLab.cpp", std::ios::binary);
            Check(labSrc.good(), "missing src/FloatingBaseMovementLab.cpp");
            std::ostringstream labBuf; labBuf << labSrc.rdbuf();
            const std::string labStr = labBuf.str();
            const size_t fnPos = labStr.find("void InvalidateDeckCollisionCache");
            Check(fnPos != std::string::npos, "InvalidateDeckCollisionCache missing");
            const size_t fnEnd = labStr.find('}', fnPos);
            const std::string fnBody = labStr.substr(fnPos, fnEnd - fnPos);
            Check(fnBody.find("NativeVehicleCollision::InvalidateProxies();") != std::string::npos,
                "InvalidateDeckCollisionCache must call InvalidateProxies()");
            Check(fnBody.find("NativeVehicleCollision::Invalidate();") == std::string::npos,
                "InvalidateDeckCollisionCache must not call NativeVehicleCollision::Invalidate()");
            Check(labStr.find("FindBuildingPickInfo") != std::string::npos &&
                  labStr.find("item.group = pe.hitGroup;") != std::string::npos,
                "virtual Ray-OBB picking must populate PhysHitItem::group from actor userData hitGroup");
            Check(labStr.find("RejectFreeFlight(\"mounted_buildings\"") == std::string::npos,
                "mounted deck turrets/lights must not block takeoff");
            Check(labStr.find("combatMover2.movementTarget.isNull() || !person->isUsingTurret.isNull()") == std::string::npos,
                "gunners using turrets must not abort yaw steps");
        }

        std::puts("PASS DeckFlightDeferral: conservative load-bearing protection + pose restoration + landing proxyEpoch guard");
        return 0;
    }
    catch(const std::exception& e)
    {
        std::printf("FAIL DeckFlightDeferral: %s\n", e.what());
        return 1;
    }
}
