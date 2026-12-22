// SPDX-License-Identifier: GPL-3.0-or-later
#include "DeckChildMotion.h"
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <limits>

namespace
{
    void Require(bool condition, const char* message)
    {
        if(!condition)
        {
            std::cerr << "FAIL DeckChildMotion: " << message << '\n';
            std::exit(1);
        }
    }

    void WriteVec3(unsigned char* base, size_t offset, float x, float y, float z)
    {
        const float v[3] = { x, y, z };
        std::memcpy(base + offset, v, sizeof(v));
    }

    void ReadVec3(const unsigned char* base, size_t offset, float out[3])
    {
        std::memcpy(out, base + offset, 12);
    }

    bool NearVec3(const unsigned char* base, size_t offset, double ex, double ey, double ez, double eps = 1e-4)
    {
        float v[3];
        ReadVec3(base, offset, v);
        return std::fabs(v[0] - ex) <= eps &&
            std::fabs(v[1] - ey) <= eps &&
            std::fabs(v[2] - ez) <= eps;
    }

    bool NearMat33(const unsigned char* base, size_t offset, const float expected[9], double eps = 1e-4)
    {
        float m[9];
        std::memcpy(m, base + offset, sizeof(m));
        for(int i = 0; i < 9; ++i)
        {
            if(std::fabs(m[i] - expected[i]) > eps)
                return false;
        }
        return true;
    }
}

int main()
{
    using MovementControls::Vector;
    const double piOver2 = 1.5707963267948966;
    const DeckRigid::Transform rigid(Vector(100.0, 10.0, 200.0), Vector(115.0, 18.0, 190.0), piOver2);
    const double nanVal = std::numeric_limits<double>::quiet_NaN();
    const float nanFloat = std::numeric_limits<float>::quiet_NaN();
    const double infVal = std::numeric_limits<double>::infinity();

    // 1. DoorStuff cache transform & rollback (doorComesOut != 0.0f: axisF rotated)
    {
        unsigned char doorBuf[0x400];
        std::memset(doorBuf, 0xA5, sizeof(doorBuf));
        const float comesOut = 2.5f;
        std::memcpy(doorBuf + 0x394, &comesOut, sizeof(comesOut));
        WriteVec3(doorBuf, 0x398, 1.25f, 2.5f, -3.75f); // nodeClosedPosition (local, must stay untouched)
        WriteVec3(doorBuf, 0x3A4, 102.0f, 12.0f, 200.0f); // closedPos
        WriteVec3(doorBuf, 0x3B0, 100.0f, 12.0f, 204.0f); // openPos
        WriteVec3(doorBuf, 0x3BC, 101.0f, 14.0f, 201.0f); // nodePosition
        WriteVec3(doorBuf, 0x3C8, 100.0f, 10.0f, 200.0f); // hingePos
        WriteVec3(doorBuf, 0x3D4, 1.0f, 0.0f, 0.0f);      // axisH
        WriteVec3(doorBuf, 0x3E0, 0.0f, 0.0f, 1.0f);      // axisF

        unsigned char original[0x400];
        std::memcpy(original, doorBuf, sizeof(doorBuf));

        DeckChildMotion::DoorCacheState state;
        DeckChildMotion::CaptureDoorCache(doorBuf, state);
        Require(state.forward, "doorComesOut != 0 sets forward=true");

        DeckChildMotion::ApplyDoorCache(doorBuf, state, rigid);
        // For yaw=+pi/2 around (100,10,200) -> (115,18,190): direction(dx,dy,dz) = (dz, dy, -dx)
        Require(NearVec3(doorBuf, 0x3A4, 115.0, 20.0, 188.0), "door closedPos rigid transformed");
        Require(NearVec3(doorBuf, 0x3B0, 119.0, 20.0, 190.0), "door openPos rigid transformed");
        Require(NearVec3(doorBuf, 0x3BC, 116.0, 22.0, 189.0), "door nodePosition rigid transformed");
        Require(NearVec3(doorBuf, 0x3C8, 115.0, 18.0, 190.0), "door hingePos rigid transformed");
        Require(NearVec3(doorBuf, 0x3D4, 0.0, 0.0, -1.0), "door axisH rotated");
        Require(NearVec3(doorBuf, 0x3E0, 1.0, 0.0, 0.0), "door axisF rotated when forward=true");
        Require(NearVec3(doorBuf, 0x398, 1.25, 2.5, -3.75), "door nodeClosedPosition untouched");
        Require(std::memcmp(doorBuf, original, 0x3A4) == 0, "door pre-anchor bytes untouched");
        Require(std::memcmp(doorBuf + 0x3EC, original + 0x3EC, sizeof(doorBuf) - 0x3EC) == 0, "door post-axes bytes untouched");

        DeckChildMotion::RestoreDoorCache(doorBuf, state);
        Require(std::memcmp(doorBuf, original, sizeof(doorBuf)) == 0, "door exact byte rollback after rigid apply");
    }

    // 2. DoorStuff cache transform & rollback (doorComesOut == 0.0f: axisF untouched even if NaN)
    {
        unsigned char doorBuf[0x400];
        std::memset(doorBuf, 0xA5, sizeof(doorBuf));
        const float comesOutZero = 0.0f;
        std::memcpy(doorBuf + 0x394, &comesOutZero, sizeof(comesOutZero));
        WriteVec3(doorBuf, 0x398, -0.5f, 1.5f, 2.5f);
        WriteVec3(doorBuf, 0x3A4, 102.0f, 12.0f, 200.0f);
        WriteVec3(doorBuf, 0x3B0, 103.0f, 12.0f, 201.0f);
        WriteVec3(doorBuf, 0x3BC, 104.0f, 13.0f, 202.0f);
        WriteVec3(doorBuf, 0x3C8, 100.0f, 10.0f, 200.0f);
        WriteVec3(doorBuf, 0x3D4, 0.0f, 0.0f, 1.0f);
        WriteVec3(doorBuf, 0x3E0, nanFloat, 7.0f, -9.0f); // non-finite axisF allowed & untouched when forward=false

        unsigned char original[0x400];
        std::memcpy(original, doorBuf, sizeof(doorBuf));

        DeckChildMotion::DoorCacheState state;
        DeckChildMotion::CaptureDoorCache(doorBuf, state);
        Require(!state.forward, "doorComesOut == 0 sets forward=false");

        DeckChildMotion::ApplyDoorCache(doorBuf, state, rigid);
        Require(NearVec3(doorBuf, 0x3D4, 1.0, 0.0, 0.0), "door axisH rotated when forward=false");
        Require(std::memcmp(doorBuf + 0x3E0, original + 0x3E0, 12) == 0, "door axisF bytes untouched when forward=false");
        Require(std::memcmp(doorBuf + 0x398, original + 0x398, 12) == 0, "door nodeClosedPosition untouched on forward=false");

        DeckChildMotion::TranslateDoorCache(doorBuf, state, Vector(5.0, -2.0, 9.0));
        Require(NearVec3(doorBuf, 0x3A4, 107.0, 10.0, 209.0), "door TranslateDoorCache closedPos");
        Require(NearVec3(doorBuf, 0x3B0, 108.0, 10.0, 210.0), "door TranslateDoorCache openPos");
        Require(NearVec3(doorBuf, 0x3BC, 109.0, 11.0, 211.0), "door TranslateDoorCache nodePosition");
        Require(NearVec3(doorBuf, 0x3C8, 105.0, 8.0, 209.0), "door TranslateDoorCache hingePos");
        Require(NearVec3(doorBuf, 0x3D4, 0.0, 0.0, 1.0), "door TranslateDoorCache keeps axisH");
        Require(std::memcmp(doorBuf + 0x3E0, original + 0x3E0, 12) == 0, "door TranslateDoorCache keeps axisF");

        DeckChildMotion::RestoreDoorCache(doorBuf, state);
        Require(std::memcmp(doorBuf, original, sizeof(doorBuf)) == 0, "door exact rollback after TranslateDoorCache");

        // Reject non-finite comesOut
        std::memcpy(doorBuf + 0x394, &nanFloat, sizeof(nanFloat));
        bool threw = false;
        try { DeckChildMotion::CaptureDoorCache(doorBuf, state); }
        catch(const std::runtime_error&) { threw = true; }
        Require(threw, "CaptureDoorCache rejects non-finite doorComesOut");
    }

    // 3. DoorPhysXEntity queued world points (+0x74, +0x80)
    {
        unsigned char hullBuf[0x100];
        std::memset(hullBuf, 0x5A, sizeof(hullBuf));
        WriteVec3(hullBuf, 0x74, 103.0f, 15.0f, 201.0f);
        WriteVec3(hullBuf, 0x80, 98.0f, 16.0f, 205.0f);

        unsigned char original[0x100];
        std::memcpy(original, hullBuf, sizeof(hullBuf));

        DeckChildMotion::DoorHullPoints points;
        points.capture(hullBuf);

        points.apply(rigid);
        Require(NearVec3(hullBuf, 0x74, 116.0, 23.0, 187.0), "DoorHullPoints +0x74 rigid apply");
        Require(NearVec3(hullBuf, 0x80, 120.0, 24.0, 192.0), "DoorHullPoints +0x80 rigid apply");
        Require(std::memcmp(hullBuf, original, 0x74) == 0, "DoorHullPoints pre-+0x74 bytes untouched");
        Require(std::memcmp(hullBuf + 0x8C, original + 0x8C, sizeof(hullBuf) - 0x8C) == 0, "DoorHullPoints post-+0x80 bytes untouched");

        points.restore();
        Require(std::memcmp(hullBuf, original, sizeof(hullBuf)) == 0, "DoorHullPoints exact rollback after rigid apply");

        points.translate(Vector(-4.0, 3.5, 12.0));
        Require(NearVec3(hullBuf, 0x74, 99.0, 18.5, 213.0), "DoorHullPoints +0x74 translate");
        Require(NearVec3(hullBuf, 0x80, 94.0, 19.5, 217.0), "DoorHullPoints +0x80 translate");

        points.restore();
        Require(std::memcmp(hullBuf, original, sizeof(hullBuf)) == 0, "DoorHullPoints exact rollback after translate");

        WriteVec3(hullBuf, 0x80, nanFloat, 0.0f, 0.0f);
        bool threw = false;
        try { points.capture(hullBuf); }
        catch(const std::runtime_error&) { threw = true; }
        Require(threw, "DoorHullPoints capture rejects non-finite queued position");
    }

    // 4. UsageNode OBB transform & rollback (+0x174 center, +0x18C NxMat33)
    {
        unsigned char nodeBuf[0x200];
        std::memset(nodeBuf, 0x3C, sizeof(nodeBuf));
        WriteVec3(nodeBuf, 0x48, 103.0f,24.0f,195.0f);
        const float quat[4]={1,0,0,0};
        std::memcpy(nodeBuf+0xB0,quat,sizeof(quat));
        WriteVec3(nodeBuf, 0x174, 102.0f, 25.0f, 196.0f);
        const float identity[9] = {
            1.0f, 0.0f, 0.0f,
            0.0f, 1.0f, 0.0f,
            0.0f, 0.0f, 1.0f
        };
        std::memcpy(nodeBuf + 0x18C, identity, sizeof(identity));

        unsigned char original[0x200];
        std::memcpy(original, nodeBuf, sizeof(nodeBuf));

        DeckChildMotion::UsageNodeState us;
        Require(DeckChildMotion::CaptureUsageNode(nodeBuf, us), "CaptureUsageNode valid");

        // Translation-only
        const DeckRigid::Transform translateOnly(Vector(), Vector(7.0, -3.0, 4.0));
        DeckChildMotion::ApplyUsageNode(us, translateOnly, false);
        Require(NearVec3(nodeBuf, 0x174, 109.0, 22.0, 200.0), "UsageNode translate center");
        Require(std::memcmp(nodeBuf + 0x18C, original + 0x18C, 36) == 0, "UsageNode rotation untouched when turning=false");
        Require(NearVec3(nodeBuf,0x48,110,21,199),"AI approach translated");
        Require(!std::memcmp(nodeBuf,original,0x48) && !std::memcmp(nodeBuf+0x54,original+0x54,0x174-0x54),"node flags, parent, occupant and heading preserved");
        Require(std::memcmp(nodeBuf + 0x180, original + 0x180, 0x18C - 0x180) == 0, "UsageNode gap bytes untouched");
        Require(std::memcmp(nodeBuf + 0x1B0, original + 0x1B0, sizeof(nodeBuf) - 0x1B0) == 0, "UsageNode post-rotation bytes untouched");

        DeckChildMotion::RestoreUsageNode(us);
        Require(std::memcmp(nodeBuf, original, sizeof(nodeBuf)) == 0, "UsageNode exact rollback after translate");

        // Rigid turn
        DeckChildMotion::ApplyUsageNode(us, rigid, true);
        Require(NearVec3(nodeBuf, 0x174, 111.0, 33.0, 188.0), "UsageNode rigid center");
        const float expectedRot[9] = {
            0.0f, 0.0f, 1.0f,
            0.0f, 1.0f, 0.0f,
            -1.0f, 0.0f, 0.0f
        };
        Require(NearVec3(nodeBuf,0x48,110,32,187),"AI approach turned around ship");
        Require(NearVec3(nodeBuf,0xB0,0.70710678,0,0.70710678),"interaction heading turned");
        Require(!std::memcmp(nodeBuf+0xC0,original+0xC0,0x174-0xC0),"occupancy and linkage untouched");
        Require(NearMat33(nodeBuf, 0x18C, expectedRot), "UsageNode rotated NxMat33");
        Require(std::memcmp(nodeBuf + 0x180, original + 0x180, 0x18C - 0x180) == 0, "UsageNode gap bytes untouched on turn");

        DeckChildMotion::RestoreUsageNode(us);
        Require(std::memcmp(nodeBuf, original, sizeof(nodeBuf)) == 0, "UsageNode exact rollback after rigid turn");

        // Both rejected native goals were on opposite sides of bed 31.
        const Vector before(-35021.0859375,1423.3524169921875,17037.501953125);
        const Vector after(-34583.26171875,1545.4638671875,16789.115234375);
        const double yaw=2*(atan2(-0.850212395,-0.526439845)-atan2(-0.962363958,-0.27176392));
        const DeckRigid::Transform flight(before,after,yaw);
        for(int side=0;side<2;++side)
        {
            WriteVec3(nodeBuf,0x48,side?-34757.5f:-34770.9f,1509.72f,side?17023.6f:17046.7f);
            Require(DeckChildMotion::CaptureUsageNode(nodeBuf,us),"bed node capture");
            DeckChildMotion::ApplyUsageNode(us,flight,true);
            float point[3];ReadVec3(nodeBuf,0x48,point);
            const Vector d=Vector(point[0],point[1],point[2])-Vector(-34363.9375,1631.83069,16923.271484);
            Require(fabs(d.y)<0.01 && d.dot(d)>160 && d.dot(d)<205,"4629 goal is now beside the moved bed on its floor");
            DeckChildMotion::RestoreUsageNode(us);
        }
        std::memset(nodeBuf+0xB0,0,16);
        Require(!DeckChildMotion::CaptureUsageNode(nodeBuf,us),"invalid pose rejected");
        std::memcpy(nodeBuf+0xB0,quat,sizeof(quat));
        Require(!DeckChildMotion::CaptureUsageNode(NULL, us), "CaptureUsageNode rejects NULL");
        WriteVec3(nodeBuf, 0x174, nanFloat, 0.0f, 0.0f);
        Require(!DeckChildMotion::CaptureUsageNode(nodeBuf, us), "CaptureUsageNode rejects non-finite center");
    }

    // 5. ElevatedTargetAccepted policy
    {
        Require(DeckChildMotion::ElevatedTargetAccepted(10.0, 200.0, 20.0, 10.0, 200.0, 20.0, 9.0, -6.0, 18.0), "exact match accepted");
        Require(DeckChildMotion::ElevatedTargetAccepted(10.0, 194.0, 20.0, 10.0, 200.0, 20.0, 9.0, -6.0, 18.0), "dy=-6 accepted");
        Require(DeckChildMotion::ElevatedTargetAccepted(10.0, 218.0, 20.0, 10.0, 200.0, 20.0, 9.0, -6.0, 18.0), "dy=+18 accepted");
        Require(DeckChildMotion::ElevatedTargetAccepted(13.0, 208.0, 20.0, 10.0, 200.0, 20.0, 9.0, -6.0, 18.0), "horiz=3 boundary accepted");
        Require(DeckChildMotion::ElevatedTargetAccepted(12.0, 208.0, 22.0, 10.0, 200.0, 20.0, 9.0, -6.0, 18.0), "horizSq=8 <= 9 accepted");

        Require(!DeckChildMotion::ElevatedTargetAccepted(10.0, 193.99, 20.0, 10.0, 200.0, 20.0, 9.0, -6.0, 18.0), "dy < -6 rejected");
        Require(!DeckChildMotion::ElevatedTargetAccepted(10.0, 150.0, 20.0, 10.0, 200.0, 20.0, 9.0, -6.0, 18.0), "ground target dy=-50 rejected");
        Require(!DeckChildMotion::ElevatedTargetAccepted(10.0, -1747.0, 20.0, 10.0, 200.0, 20.0, 9.0, -6.0, 18.0), "ground target dy=-1947 rejected");
        Require(!DeckChildMotion::ElevatedTargetAccepted(10.0, 218.01, 20.0, 10.0, 200.0, 20.0, 9.0, -6.0, 18.0), "dy > +18 rejected");
        Require(!DeckChildMotion::ElevatedTargetAccepted(13.01, 205.0, 20.0, 10.0, 200.0, 20.0, 9.0, -6.0, 18.0), "horiz > 3 rejected");
        Require(!DeckChildMotion::ElevatedTargetAccepted(12.2, 205.0, 22.2, 10.0, 200.0, 20.0, 9.0, -6.0, 18.0), "diagonal horizSq > 9 rejected");

        Require(!DeckChildMotion::ElevatedTargetAccepted(nanVal, 200.0, 20.0, 10.0, 200.0, 20.0, 9.0, -6.0, 18.0), "NaN rawX rejected");
        Require(!DeckChildMotion::ElevatedTargetAccepted(10.0, infVal, 20.0, 10.0, 200.0, 20.0, 9.0, -6.0, 18.0), "Inf rawY rejected");
        Require(!DeckChildMotion::ElevatedTargetAccepted(10.0, 200.0, 20.0, 10.0, nanVal, 20.0, 9.0, -6.0, 18.0), "NaN projY rejected");
        Require(!DeckChildMotion::ElevatedTargetAccepted(10.0, 200.0, 20.0, 10.0, 200.0, 20.0, nanVal, -6.0, 18.0), "NaN maxHorizSq rejected");
    }

    // 6. ClampDeckBuildHeightOffset & StepDeckBuildHeightOffset
    {
        const float infFloat = std::numeric_limits<float>::infinity();
        Require(std::fabs(DeckChildMotion::ClampDeckBuildHeightOffset(0.0f)) < 1e-6f, "ClampDeckBuildHeightOffset preserves 0");
        Require(std::fabs(DeckChildMotion::ClampDeckBuildHeightOffset(12.5f) - 12.5f) < 1e-6f, "ClampDeckBuildHeightOffset preserves +12.5");
        Require(std::fabs(DeckChildMotion::ClampDeckBuildHeightOffset(-17.25f) + 17.25f) < 1e-6f, "ClampDeckBuildHeightOffset preserves -17.25");
        Require(std::fabs(DeckChildMotion::ClampDeckBuildHeightOffset(-45.0f) + 45.0f) < 1e-6f, "ClampDeckBuildHeightOffset preserves -45");
        Require(std::fabs(DeckChildMotion::ClampDeckBuildHeightOffset(-75.0f) + 64.0f) < 1e-6f, "ClampDeckBuildHeightOffset clamps -75 to -64");
        Require(std::fabs(DeckChildMotion::ClampDeckBuildHeightOffset(45.0f) - 45.0f) < 1e-6f, "ClampDeckBuildHeightOffset preserves +45");
        Require(std::fabs(DeckChildMotion::ClampDeckBuildHeightOffset(66.0f) - 66.0f) < 1e-6f, "ClampDeckBuildHeightOffset preserves +66 gasbag crown");
        Require(std::fabs(DeckChildMotion::ClampDeckBuildHeightOffset(95.0f) - 80.0f) < 1e-6f, "ClampDeckBuildHeightOffset clamps +95 to +80");
        Require(std::fabs(DeckChildMotion::ClampDeckBuildHeightOffset(nanFloat)) < 1e-6f, "ClampDeckBuildHeightOffset maps NaN to 0");
        Require(std::fabs(DeckChildMotion::ClampDeckBuildHeightOffset(infFloat)) < 1e-6f, "ClampDeckBuildHeightOffset maps Inf to 0");

        // Normal speed: 12.0f/s, fine speed: 3.0f/s
        Require(std::fabs(DeckChildMotion::StepDeckBuildHeightOffset(0.0f, 1, false, 0.025f) - 0.30f) < 1e-5f, "Step normal up 0.025s -> +0.30");
        Require(std::fabs(DeckChildMotion::StepDeckBuildHeightOffset(0.0f, -1, false, 0.025f) + 0.30f) < 1e-5f, "Step normal down 0.025s -> -0.30");
        Require(std::fabs(DeckChildMotion::StepDeckBuildHeightOffset(0.0f, 1, true, 0.02f) - 0.06f) < 1e-5f, "Step fine up 0.02s -> +0.06");
        Require(std::fabs(DeckChildMotion::StepDeckBuildHeightOffset(0.0f, -1, true, 0.02f) + 0.06f) < 1e-5f, "Step fine down 0.02s -> -0.06");

        // dt clamped to [0.004f, 0.05f]
        Require(std::fabs(DeckChildMotion::StepDeckBuildHeightOffset(0.0f, 1, false, 0.0005f) - 0.048f) < 1e-5f, "Step clamps min dt to 0.004");
        Require(std::fabs(DeckChildMotion::StepDeckBuildHeightOffset(0.0f, 1, false, 1.0f) - 0.60f) < 1e-5f, "Step clamps max dt to 0.05");

        // Zero direction or non-finite dt preserves clamped current
        Require(std::fabs(DeckChildMotion::StepDeckBuildHeightOffset(5.5f, 0, false, 0.02f) - 5.5f) < 1e-5f, "Step direction 0 preserves current");
        Require(std::fabs(DeckChildMotion::StepDeckBuildHeightOffset(5.5f, 1, false, nanFloat) - 5.5f) < 1e-5f, "Step NaN dt preserves current");

        // Boundary clamp
        Require(std::fabs(DeckChildMotion::StepDeckBuildHeightOffset(79.8f, 1, false, 0.05f) - 80.0f) < 1e-5f, "Step clamps at +80");
        Require(std::fabs(DeckChildMotion::StepDeckBuildHeightOffset(-63.8f, -1, false, 0.05f) + 64.0f) < 1e-5f, "Step clamps at -64");
    }

    // 7. SkyFortressCollisionBottomOffset & ClampSkyFortressBroadphaseMinY
    {
        Require(std::fabs(DeckChildMotion::SkyFortressCollisionBottomOffset()) < 1e-6f, "SkyFortressCollisionBottomOffset == 0");
        Require(std::fabs(DeckChildMotion::ClampSkyFortressBroadphaseMinY(236.0, 300.0) - 298.0) < 1e-6, "ClampSkyFortressBroadphaseMinY clamps rootY-64 to rootY-2");
        Require(std::fabs(DeckChildMotion::ClampSkyFortressBroadphaseMinY(298.0, 300.0) - 298.0) < 1e-6, "ClampSkyFortressBroadphaseMinY keeps rootY-2");
        Require(std::fabs(DeckChildMotion::ClampSkyFortressBroadphaseMinY(299.5, 300.0) - 299.5) < 1e-6, "ClampSkyFortressBroadphaseMinY preserves above rootY-2");
        Require(std::fabs(DeckChildMotion::ClampSkyFortressBroadphaseMinY(nanVal, 300.0) - 300.0) < 1e-6, "ClampSkyFortressBroadphaseMinY NaN meshMinY -> rootY");
        Require(std::fabs(DeckChildMotion::ClampSkyFortressBroadphaseMinY(infVal, 300.0) - 300.0) < 1e-6, "ClampSkyFortressBroadphaseMinY Inf meshMinY -> rootY");
    }

    // 8. LocationNode mount point rigid transform & rollback
    {
        unsigned char locBuf[0x150];
        std::memset(locBuf, 0x5A, sizeof(locBuf));
        WriteVec3(locBuf, 0x48, 102.0f, 15.0f, 200.0f);
        const float qId[4] = { 1.0f, 0.0f, 0.0f, 0.0f };
        std::memcpy(locBuf + 0xB0, qId, 16);
        unsigned char orig[0x150];
        std::memcpy(orig, locBuf, sizeof(locBuf));

        DeckChildMotion::LocationNodeState lns;
        Require(DeckChildMotion::CaptureLocationNode(locBuf, lns), "CaptureLocationNode valid");
        DeckChildMotion::ApplyLocationNode(lns, rigid, true);
        Require(NearVec3(locBuf, 0x48, 115.0, 23.0, 188.0), "LocationNode pos rigid transformed");
        float qOut[4];
        std::memcpy(qOut, locBuf + 0xB0, 16);
        const double invSqrt2 = 0.7071067811865476;
        Require(std::fabs(qOut[0] - invSqrt2) < 1e-4 && std::fabs(qOut[2] - invSqrt2) < 1e-4, "LocationNode orientation +90 deg yaw");
        DeckChildMotion::RestoreLocationNode(lns);
        Require(std::memcmp(locBuf, orig, sizeof(locBuf)) == 0, "LocationNode exact byte rollback");
    }

    // 9. TurretAim rigid transform & rollback
    {
        unsigned char turBuf[0x4C0];
        std::memset(turBuf, 0x3C, sizeof(turBuf));
        WriteVec3(turBuf, 0x44C, 1.0f, 0.0f, 0.0f);     // curAimDir
        WriteVec3(turBuf, 0x458, 0.0f, 0.0f, 1.0f);     // rootAimDir
        WriteVec3(turBuf, 0x468, 104.0f, 12.0f, 200.0f); // curAimTarget
        WriteVec3(turBuf, 0x4A8, 100.0f, 14.0f, 206.0f); // aimTargetPos
        unsigned char orig[0x4C0];
        std::memcpy(orig, turBuf, sizeof(turBuf));

        DeckChildMotion::TurretAimState tas;
        Require(DeckChildMotion::CaptureTurretAim(turBuf, tas), "CaptureTurretAim valid");
        DeckChildMotion::ApplyTurretAim(turBuf, tas, rigid, true);
        Require(NearVec3(turBuf, 0x44C, 0.0, 0.0, -1.0), "turret curAimDir rotated");
        Require(NearVec3(turBuf, 0x458, 1.0, 0.0, 0.0), "turret rootAimDir rotated");
        Require(NearVec3(turBuf, 0x468, 115.0, 20.0, 186.0), "turret curAimTarget transformed");
        Require(NearVec3(turBuf, 0x4A8, 121.0, 22.0, 190.0), "turret aimTargetPos transformed");
        DeckChildMotion::RestoreTurretAim(turBuf, tas);
        Require(std::memcmp(turBuf, orig, sizeof(turBuf)) == 0, "TurretAim exact byte rollback");
    }

    // 10. Task_UseBed / Task_UseCage cached pose (+0xA4 / +0xB0) rigid transform & rollback
    {
        unsigned char bedBuf[DeckChildMotion::TASK_BED_POSE_MIN_SPAN];
        std::memset(bedBuf, 0x2B, sizeof(bedBuf));
        const float qId[4] = { 1.0f, 0.0f, 0.0f, 0.0f };
        std::memcpy(bedBuf + DeckChildMotion::TASK_BED_ROT_OFFSET, qId, 16);

        DeckChildMotion::TaskPoseState tps;
        Require(!DeckChildMotion::CaptureTaskBedPose(NULL, tps), "CaptureTaskBedPose rejects NULL");

        // Zero position means uninitialized Task_UseBed; must NOT shift
        WriteVec3(bedBuf, DeckChildMotion::TASK_BED_POS_OFFSET, 0.0f, 0.0f, 0.0f);
        Require(!DeckChildMotion::CaptureTaskBedPose(bedBuf, tps), "CaptureTaskBedPose rejects uninitialized ZERO pose");

        // Non-finite position/orientation rejected
        WriteVec3(bedBuf, DeckChildMotion::TASK_BED_POS_OFFSET, nanFloat, 1200.0f, -42499.0f);
        Require(!DeckChildMotion::CaptureTaskBedPose(bedBuf, tps), "CaptureTaskBedPose rejects NaN position");
        WriteVec3(bedBuf, DeckChildMotion::TASK_BED_POS_OFFSET, -37110.3f, 1200.11f, -42499.2f);
        const float qZero[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
        std::memcpy(bedBuf + DeckChildMotion::TASK_BED_ROT_OFFSET, qZero, 16);
        Require(!DeckChildMotion::CaptureTaskBedPose(bedBuf, tps), "CaptureTaskBedPose rejects zero quaternion");
        const float qTwo[4] = { 1.0f, 1.0f, 0.0f, 0.0f };
        std::memcpy(bedBuf + DeckChildMotion::TASK_BED_ROT_OFFSET, qTwo, 16);
        Require(!DeckChildMotion::CaptureTaskBedPose(bedBuf, tps), "CaptureTaskBedPose rejects non-unit quaternion");

        // Vertical descent regression (-18.37 matching 11383:481689440)
        std::memcpy(bedBuf + DeckChildMotion::TASK_BED_ROT_OFFSET, qId, 16);
        WriteVec3(bedBuf, DeckChildMotion::TASK_BED_POS_OFFSET, -37110.3f, 1200.11f, -42499.2f);
        unsigned char orig[DeckChildMotion::TASK_BED_POSE_MIN_SPAN];
        std::memcpy(orig, bedBuf, sizeof(orig));

        Require(DeckChildMotion::CaptureTaskBedPose(bedBuf, tps), "CaptureTaskBedPose accepts valid initialized pose");
        const DeckRigid::Transform descend(Vector(), Vector(0.0, -18.37, 0.0));
        DeckChildMotion::ApplyTaskBedPose(tps, descend, false);
        Require(NearVec3(bedBuf, DeckChildMotion::TASK_BED_POS_OFFSET, -37110.3f, 1200.11f - 18.37f, -42499.2f, 1e-3),
            "TaskBedPose descent translated");
        Require(std::memcmp(bedBuf + DeckChildMotion::TASK_BED_ROT_OFFSET, orig + DeckChildMotion::TASK_BED_ROT_OFFSET, 16) == 0,
            "TaskBedPose orientation untouched when turning=false");
        Require(std::memcmp(bedBuf, orig, DeckChildMotion::TASK_BED_POS_OFFSET) == 0, "TaskBedPose prefix untouched");
        Require(std::memcmp(bedBuf + 0xC0, orig + 0xC0, sizeof(bedBuf) - 0xC0) == 0, "TaskBedPose suffix untouched");
        DeckChildMotion::RestoreTaskBedPose(tps);
        Require(std::memcmp(bedBuf, orig, sizeof(bedBuf)) == 0, "TaskBedPose exact rollback after descent");

        // Turning +90 deg yaw + optional local-motion projected position
        WriteVec3(bedBuf, DeckChildMotion::TASK_BED_POS_OFFSET, 102.0f, 15.0f, 200.0f);
        std::memcpy(bedBuf + DeckChildMotion::TASK_BED_ROT_OFFSET, qId, 16);
        std::memcpy(orig, bedBuf, sizeof(orig));
        Require(DeckChildMotion::CaptureTaskBedPose(bedBuf, tps), "CaptureTaskBedPose valid before turn");
        const Vector projPos(115.5, 23.25, 188.75);
        DeckChildMotion::ApplyTaskBedPose(tps, rigid, true, &projPos);
        Require(NearVec3(bedBuf, DeckChildMotion::TASK_BED_POS_OFFSET, 115.5, 23.25, 188.75), "TaskBedPose uses projectedPosition when provided");
        float qOut[4];
        std::memcpy(qOut, bedBuf + DeckChildMotion::TASK_BED_ROT_OFFSET, 16);
        const double invSqrt2 = 0.7071067811865476;
        Require(std::fabs(qOut[0] - invSqrt2) < 1e-4 && std::fabs(qOut[2] - invSqrt2) < 1e-4, "TaskBedPose orientation +90 deg yaw");
        Require(std::memcmp(bedBuf, orig, DeckChildMotion::TASK_BED_POS_OFFSET) == 0, "TaskBedPose prefix untouched on turn");
        Require(std::memcmp(bedBuf + 0xC0, orig + 0xC0, sizeof(bedBuf) - 0xC0) == 0, "TaskBedPose suffix untouched on turn");
        DeckChildMotion::RestoreTaskBedPose(tps);
        Require(std::memcmp(bedBuf, orig, sizeof(bedBuf)) == 0, "TaskBedPose exact rollback after turn");
    }

    std::cout << "PASS DeckChildMotion: DoorCache forward/non-forward + rollback, DoorHullPoints, UsageNode OBB, ElevatedTargetAccepted, BuildHeightOffset, SkyFortressBroadphase, TaskBedPose\n";
    return 0;
}
