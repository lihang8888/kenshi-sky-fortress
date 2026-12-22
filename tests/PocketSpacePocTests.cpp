// SPDX-License-Identifier: GPL-3.0-or-later
#include "PocketSpaceMath.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <vector>

using namespace PocketSpaceMath;

namespace
{
    struct MockNode
    {
        MockNode* parent;
        explicit MockNode(MockNode* p = NULL) : parent(p) {}
        MockNode* getParent() const { return parent; }
    };

    double MaxDiff(const Vec3& a, const Vec3& b)
    {
        const double dx = std::fabs(a.x - b.x);
        const double dy = std::fabs(a.y - b.y);
        const double dz = std::fabs(a.z - b.z);
        double m = dx > dy ? dx : dy;
        return m > dz ? m : dz;
    }

    void TestRigidRoundTrip()
    {
        const Aabb bounds(Vec3(-41000.0, 100.0, -43000.0), Vec3(-39000.0, 500.0, -41000.0));
        double maxErr = 0.0;
        for (int i = 0; i < 4096; ++i)
        {
            const double yaw = (double(i) / 4096.0) * 6.283185307179586;
            const Vec3 p0(-40000.0 + (i % 64) * 3.1, 250.0 + (i % 17), -42000.0 - (i % 37) * 2.7);
            const Vec3 vis(-35000.0 + (i % 29) * 19.3, 1200.0 - (i % 13) * 4.5, -39000.0 + (i % 41) * 7.2);
            const Frame f(p0, vis, yaw, bounds);
            const Vec3 pt(p0.x + ((i * 17) % 500) - 250.0, p0.y + ((i * 7) % 80), p0.z + ((i * 13) % 500) - 250.0);
            const Vec3 v = f.toVisualPoint(pt);
            const Vec3 back = f.toPocketPoint(v);
            const double err = MaxDiff(pt, back);
            if (err > maxErr) maxErr = err;
            assert(err < 1e-9);
        }
        std::printf("[PASS] TestRigidRoundTrip (4096 poses, maxErr=%.3e)\n", maxErr);
    }

    void TestQuatDirectionConsistency()
    {
        double maxErr = 0.0;
        for (int i = 0; i < 512; ++i)
        {
            const double yaw = -3.14159265 + (double(i) / 512.0) * 6.283185307;
            const Frame f(Vec3(0, 0, 0), Vec3(0, 0, 0), yaw, Aabb());
            const Vec3 probe(13.7, -4.2, -9.1);
            const Vec3 byFrame = f.toVisualDir(probe);
            const Vec3 byQuat = Quat::fromYaw(yaw).rotateVec(probe);
            const double err = MaxDiff(byFrame, byQuat);
            if (err > maxErr) maxErr = err;
            assert(err < 1e-12);

            // Also verify composed orientation rotates local forward identically
            const Quat base = Quat::fromYaw(0.73);
            const Quat combined = f.toVisualQuat(base);
            const Vec3 a = f.toVisualDir(base.rotateVec(probe));
            const Vec3 b = combined.rotateVec(probe);
            assert(MaxDiff(a, b) < 1e-12);
        }
        std::printf("[PASS] TestQuatDirectionConsistency (512 angles, maxErr=%.3e)\n", maxErr);
    }

    void TestRayIsometry()
    {
        const Aabb bounds(Vec3(-100, -100, -100), Vec3(100, 100, 100));
        double maxDistErr = 0.0;
        for (int i = 0; i < 1024; ++i)
        {
            const double yaw = (double(i) / 1024.0) * 6.2831853;
            const Frame f(Vec3(-37000, 1100, -42000), Vec3(-12000, 2400, 18000), yaw, bounds);
            const Vec3 pocketTarget(-37000 + (i % 19) * 3.0, 1100 + (i % 7) * 2.0, -42000 - (i % 23) * 1.5);
            const Vec3 visTarget = f.toVisualPoint(pocketTarget);

            // Visual ray origin & unit dir aiming through visTarget
            const Vec3 visOrigin = visTarget + Vec3(100.0 + (i % 11), 50.0 + (i % 5), -80.0 + (i % 13));
            const Vec3 rawDir = visTarget - visOrigin;
            const double visDist = std::sqrt(rawDir.lengthSq());
            const Vec3 visDir = rawDir * (1.0 / visDist);

            // Inverse transform ray to pocket space
            const Vec3 localOrigin = f.toPocketPoint(visOrigin);
            const Vec3 localDir = f.toPocketDir(visDir);
            assert(std::fabs(std::sqrt(localDir.lengthSq()) - 1.0) < 1e-12);

            const Vec3 reconstructed = localOrigin + localDir * visDist;
            const double err = MaxDiff(reconstructed, pocketTarget);
            if (err > maxDistErr) maxDistErr = err;
            assert(err < 1e-9);
        }
        std::printf("[PASS] TestRayIsometry (1024 rays, maxErr=%.3e)\n", maxDistErr);
    }

    void TestRelativeOriginCompensation()
    {
        const Vec3 pocketPos(-37080.0, 1145.0, -42410.0);
        const Vec3 originAtShift(-37000.0, 0.0, -42000.0);
        const Vec3 originAtRestore(-27000.0, 0.0, -32000.0);
        const Frame f(Vec3(-37080.0, 1145.0, -42410.0), Vec3(-36780.0, 1295.0, -42410.0), 0.5, Aabb());

        // Root-child case: node local position == world - originAtShift
        const Vec3 savedLocal = pocketPos - originAtShift;
        const Vec3 derivedAtShift = pocketPos - originAtShift;
        const Vec3 shiftedDerived = f.ogreWorldToVisualDerived(derivedAtShift, originAtShift);
        assert(MaxDiff(shiftedDerived, f.visualOrigin - originAtShift) < 1e-10);

        // Even if RelativeOrigin changed before restore, restoring adjusts so new_local + originAtRestore == pocketPos
        const Vec3 restoredLocal = f.ogreRestoreLocalPos(savedLocal, originAtShift, originAtRestore, true);
        const Vec3 restoredWorld = restoredLocal + originAtRestore;
        assert(MaxDiff(restoredWorld, pocketPos) < 1e-10);

        // Non-root child case: local position relative to shifted parent does not compensate RelativeOrigin
        const Vec3 childLocal(12.5, 4.0, -8.25);
        assert(MaxDiff(f.ogreRestoreLocalPos(childLocal, originAtShift, originAtRestore, false), childLocal) < 1e-12);
        std::printf("[PASS] TestRelativeOriginCompensation\n");
    }

    void TestBoundsAndDeduplication()
    {
        Aabb box;
        box.expand(Vec3(10.0, 20.0, 30.0), 5.0);
        box.expand(Vec3(20.0, 25.0, 40.0), 5.0);
        assert(box.contains(Vec3(15.0, 22.0, 35.0)));
        assert(!box.contains(Vec3(4.9, 22.0, 35.0)));
        assert(!box.contains(Vec3(15.0, 31.0, 35.0)));

        MockNode root;
        MockNode ship(&root);
        MockNode wall(&ship);
        MockNode lamp(&wall);
        MockNode outside(&root);

        std::set<MockNode*> shifted;
        shifted.insert(&ship);
        assert(!HasShiftedAncestor(&ship, shifted));
        assert(HasShiftedAncestor(&wall, shifted));
        assert(HasShiftedAncestor(&lamp, shifted));
        assert(!HasShiftedAncestor(&outside, shifted));
        std::printf("[PASS] TestBoundsAndDeduplication\n");
    }

    void TestModeFrames()
    {
        const Vec3 anchor(100.0, 50.0, -200.0);
        const Aabb b(Vec3(0.0, 0.0, 0.0), Vec3(200.0, 100.0, -100.0));
        const Frame f1 = ComputeModeFrame(MODE_STATIC_OFFSET, anchor, b, 0.0);
        assert(MaxDiff(f1.visualOrigin, anchor + Vec3(300.0, 150.0, 0.0)) < 1e-12);
        const Frame f2a = ComputeModeFrame(MODE_ORBIT_ROTATE, anchor, b, 0.0);
        const Frame f2b = ComputeModeFrame(MODE_ORBIT_ROTATE, anchor, b, 2.0);
        assert(MaxDiff(f2a.visualOrigin, f2b.visualOrigin) > 10.0);
        assert(std::fabs(f2b.yaw - 0.5) < 1e-12);
        const Frame f3 = ComputeModeFrame(MODE_DISTANT_5000, anchor, b, 10.0);
        assert(MaxDiff(f3.visualOrigin, anchor + Vec3(5000.0, 200.0, 0.0)) < 1e-12);
        std::printf("[PASS] TestModeFrames\n");
    }
}

int main()
{
    TestRigidRoundTrip();
    TestQuatDirectionConsistency();
    TestRayIsometry();
    TestRelativeOriginCompensation();
    TestBoundsAndDeduplication();
    TestModeFrames();
    std::printf("ALL_POCKET_SPACE_POC_TESTS_PASSED\n");
    return 0;
}
