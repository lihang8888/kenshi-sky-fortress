// SPDX-License-Identifier: GPL-3.0-or-later
#include "ContentGeometry.h"
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <limits>
#include <malloc.h>
#include <map>

namespace
{
    void Require(bool condition, const char* message)
    {
        if(!condition)
        {
            std::cerr << "FAIL ContentGeometry: " << message << '\n';
            std::exit(1);
        }
    }

    bool Near(double a, double b, double eps = 1e-6)
    {
        return std::fabs(a - b) <= eps;
    }

    bool RejectsBounds(const std::vector<VehicleCollision::Box>& boxes)
    {
        try { ContentGeometry::Bounds(boxes); }
        catch(const std::runtime_error&) { return true; }
        return false;
    }

    struct MockHavokAllocator
    {
        std::map<void*, int> live;
        int allocCalls;
        int freeCalls;
        bool failNext;

        MockHavokAllocator() : allocCalls(0), freeCalls(0), failNext(false) {}

        void* allocate(int& bytes)
        {
            if(failNext)
            {
                failNext = false;
                return NULL;
            }
            const int rounded = (bytes + 15) & ~15;
            void* p = _aligned_malloc(static_cast<size_t>(rounded), 16);
            if(p)
            {
                bytes = rounded;
                live[p] = rounded;
                ++allocCalls;
            }
            return p;
        }

        void release(void* data, int bytes)
        {
            if(!data) return;
            const std::map<void*, int>::iterator it = live.find(data);
            Require(it != live.end(), "allocator release on unknown block");
            Require(it->second == bytes, "allocator release byte size mismatch");
            live.erase(it);
            _aligned_free(data);
            ++freeCalls;
        }
    };

    DeckGeometryDiagnostics::Point4 MakePt(float x, float y, float z)
    {
        DeckGeometryDiagnostics::Point4 p = { { x, y, z, 0.0f } };
        return p;
    }

    DeckGeometryDiagnostics::Triangle MakeTri(int a, int b, int c, int material)
    {
        DeckGeometryDiagnostics::Triangle t;
        t.a = a;
        t.b = b;
        t.c = c;
        t.material = material;
        return t;
    }
}

int main()
{
    using MovementControls::Vector;
    const double nanVal = std::numeric_limits<double>::quiet_NaN();

    // 1. ContentGeometry::Bounds
    {
        std::vector<VehicleCollision::Box> boxes;
        VehicleCollision::Box host;
        host.center = Vector(100.0, 10.0, 200.0);
        host.half = Vector(400.0, 8.0, 480.0);
        VehicleCollision::Box child1;
        child1.center = Vector(150.0, 25.0, 220.0);
        child1.half = Vector(20.0, 12.0, 25.0);
        VehicleCollision::Box child2;
        child2.center = Vector(-310.0, 20.0, 100.0);
        child2.half = Vector(10.0, 5.0, 10.0);
        boxes.push_back(host);
        boxes.push_back(child1);
        boxes.push_back(child2);

        const VehicleCollision::Box merged = ContentGeometry::Bounds(boxes);
        Require(Near(merged.center.x, 90.0) && Near(merged.half.x, 410.0), "Bounds X union");
        Require(Near(merged.center.y, 19.5) && Near(merged.half.y, 17.5), "Bounds Y union");
        Require(Near(merged.center.z, 200.0) && Near(merged.half.z, 480.0), "Bounds Z union");

        std::vector<VehicleCollision::Box> empty;
        bool threw = false;
        try { ContentGeometry::Bounds(empty); }
        catch(const std::runtime_error&) { threw = true; }
        Require(threw, "Bounds rejects empty");

        boxes[1].center.y = nanVal;
        threw = false;
        try { ContentGeometry::Bounds(boxes); }
        catch(const std::runtime_error&) { threw = true; }
        Require(threw, "Bounds rejects non-finite");
    }

    // Session-sized synthetic preflight. Flat sources extend all three extrema,
    // but must not turn into solid collision boxes or inflate the union.
    {
        VehicleCollision::Box host;
        host.center = Vector(-33621,463,-38794);
        host.half = Vector(500,8,600);
        VehicleCollision::Box child;
        child.center = host.center;
        child.half = Vector(1,2,3);
        std::vector<VehicleCollision::Box> boxes(98,child);
        boxes[0]=host;
        boxes[1].center.x-=520; boxes[1].half.x=0;
        boxes[45].center.y+=65; boxes[45].half.y=0;
        boxes[96].center.z+=620; boxes[96].half.z=0;
        boxes[97].half=Vector(0,2,0);
        Require(!VehicleCollision::Valid(boxes[1]) && !VehicleCollision::Valid(boxes[45]) &&
                !VehicleCollision::Valid(boxes[96]) && !VehicleCollision::Valid(boxes[97]),
                "flat child remains invalid for collision");
        const VehicleCollision::Box merged=ContentGeometry::Bounds(boxes);
        const Vector delta=merged.center-host.center;
        Require(Near(delta.x,-10) && Near(delta.y,28.5) && Near(delta.z,10) &&
                Near(merged.half.x,510) && Near(merged.half.y,36.5) && Near(merged.half.z,610),
                "host plus 97 children preserve exact flat extrema");
        boxes[0]=boxes[1];
        Require(RejectsBounds(boxes),"flat host rejected");
        boxes[0]=host;
        const Vector bad[]={Vector(),Vector(0,-1,1),Vector(nanVal,0,1),
            Vector(0,1,std::numeric_limits<double>::infinity()),Vector(2000,0,1),
            Vector(1,4000,0),Vector(0,1,2000),Vector(2001,1,1)};
        for(size_t i=0;i<sizeof(bad)/sizeof(bad[0]);++i)
        {
            boxes[97].half=bad[i];
            Require(RejectsBounds(boxes),"point, negative, nonfinite and oversized child rejected");
        }
        boxes[97].half=Vector(0,1,1);
        boxes[97].yaw=nanVal;
        Require(RejectsBounds(boxes),"flat child with invalid yaw rejected");
        boxes[97].yaw=0;
        boxes[97].center.z=nanVal;
        Require(RejectsBounds(boxes),"flat child with invalid center rejected");
        boxes[97].center=host.center+Vector(3500,0,0);
        Require(RejectsBounds(boxes),"flat child cannot bypass combined budget");
    }

    // 2. ContentGeometry::AppendSample
    {
        std::vector<Vector> samples;
        Require(ContentGeometry::AppendSample(samples, Vector(10.0, 20.0, 30.0)), "first sample accepted");
        Require(!ContentGeometry::AppendSample(samples, Vector(10.1, 20.1, 30.1)), "duplicate within 0.25 radius rejected");
        Require(samples.size() == 1, "duplicate did not grow samples");
        Require(ContentGeometry::AppendSample(samples, Vector(10.0, 20.26, 30.0)), "stacked floor at same XZ accepted");
        Require(samples.size() == 2, "stacked floor increased sample count");

        for(int i = 2; i < ContentGeometry::SAMPLE_LIMIT; ++i)
        {
            Require(ContentGeometry::AppendSample(samples, Vector(10.0 + i * 2.0, 20.0, 30.0)), "distinct sample up to SAMPLE_LIMIT accepted");
        }
        Require(samples.size() == ContentGeometry::SAMPLE_LIMIT, "reached SAMPLE_LIMIT=384");
        Require(!ContentGeometry::AppendSample(samples, Vector(500.0, 20.0, 30.0)), "over-limit sample returns false");
        Require(samples.size() == ContentGeometry::SAMPLE_LIMIT, "SAMPLE_LIMIT capped at 384");

        bool threw = false;
        try { ContentGeometry::AppendSample(samples, Vector(nanVal, 0.0, 0.0)); }
        catch(const std::runtime_error&) { threw = true; }
        Require(threw, "AppendSample rejects non-finite");
    }

    // 3. ContentGeometry::AppendGeometry
    {
        using namespace DeckGeometryDiagnostics;
        MockHavokAllocator alloc;

        // Borrowed initial buffer (0x80000000U flag must NOT be freed by AppendGeometry)
        Point4 borrowedVerts[3] = {
            MakePt(0.0f, 0.0f, 0.0f),
            MakePt(1.0f, 0.0f, 0.0f),
            MakePt(0.0f, 0.0f, 1.0f)
        };
        Triangle borrowedTris[1] = { MakeTri(0, 1, 2, 0) };

        Geometry dst;
        std::memset(&dst, 0, sizeof(dst));
        dst.vertices.data = borrowedVerts;
        dst.vertices.count = 3;
        dst.vertices.capacityAndFlags = static_cast<int>(0x80000000U | 3U);
        dst.triangles.data = borrowedTris;
        dst.triangles.count = 1;
        dst.triangles.capacityAndFlags = static_cast<int>(0x80000000U | 1U);

        Point4 room1Verts[3] = {
            MakePt(5.0f, 1.0f, 5.0f),
            MakePt(6.0f, 1.0f, 5.0f),
            MakePt(5.0f, 1.0f, 6.0f)
        };
        Triangle room1Tris[2] = {
            MakeTri(0, 1, 2, 1),
            MakeTri(2, 1, 0, 2)
        };
        Geometry room1;
        std::memset(&room1, 0, sizeof(room1));
        room1.vertices.data = room1Verts;
        room1.vertices.count = 3;
        room1.vertices.capacityAndFlags = static_cast<int>(0x80000000U | 3U);
        room1.triangles.data = room1Tris;
        room1.triangles.count = 2;
        room1.triangles.capacityAndFlags = static_cast<int>(0x80000000U | 2U);

        Require(ContentGeometry::AppendGeometry(dst, room1, alloc), "AppendGeometry room1 on borrowed dst");
        Require(alloc.freeCalls == 0, "borrowed 0x80000000 buffers not freed");
        Require(!(dst.vertices.capacityAndFlags & 0x80000000U), "dst vertices now allocator-owned");
        Require(!(dst.triangles.capacityAndFlags & 0x80000000U), "dst triangles now allocator-owned");
        Require(dst.vertices.count == 6 && dst.triangles.count == 3, "room1 merged counts");
        Require(dst.triangles.data[0].a == 0 && dst.triangles.data[0].material == 0, "dst original triangle preserved");
        Require(dst.triangles.data[1].a == 3 && dst.triangles.data[1].b == 4 && dst.triangles.data[1].c == 5 &&
            dst.triangles.data[1].material == 1, "room1 tri 0 rebased + material 1 preserved");
        Require(dst.triangles.data[2].a == 5 && dst.triangles.data[2].b == 4 && dst.triangles.data[2].c == 3 &&
            dst.triangles.data[2].material == 2, "room1 tri 1 rebased + material 2 preserved");
        Require(Near(dst.vertices.data[3].values[0], 5.0) && Near(dst.vertices.data[3].values[1], 1.0), "room1 vertex copied");

        // Force capacity growth on allocator-owned buffers -> old blocks must be freed
        std::vector<Point4> bigVerts(16, MakePt(9.0f, 2.0f, 9.0f));
        std::vector<Triangle> bigTris(16, MakeTri(0, 1, 2, 3));
        Geometry room2;
        std::memset(&room2, 0, sizeof(room2));
        room2.vertices.data = &bigVerts[0];
        room2.vertices.count = 16;
        room2.vertices.capacityAndFlags = static_cast<int>(0x80000000U | 16U);
        room2.triangles.data = &bigTris[0];
        room2.triangles.count = 16;
        room2.triangles.capacityAndFlags = static_cast<int>(0x80000000U | 16U);

        // Allocation failure must return false cleanly without corrupting dst
        alloc.failNext = true;
        Require(!ContentGeometry::AppendGeometry(dst, room2, alloc), "AppendGeometry fails cleanly on alloc failure");
        Require(dst.vertices.count == 6 && dst.triangles.count == 3, "dst unchanged on alloc failure");

        const int freesBefore = alloc.freeCalls;
        Require(ContentGeometry::AppendGeometry(dst, room2, alloc), "AppendGeometry room2 with growth");
        Require(alloc.freeCalls == freesBefore + 2, "old allocator-owned vertex+triangle blocks freed on growth");
        Require(dst.vertices.count == 22 && dst.triangles.count == 19, "room2 merged counts");
        Require(dst.triangles.data[3].a == 6 && dst.triangles.data[3].b == 7 && dst.triangles.data[3].c == 8 &&
            dst.triangles.data[3].material == 3, "room2 rebased + material 3 preserved");

        // Invalid inputs
        Require(!ContentGeometry::AppendGeometry(dst, dst, alloc), "reject self-append");
        Triangle badTri = MakeTri(0, 99, 2, 0);
        room1.triangles.data = &badTri;
        room1.triangles.count = 1;
        Require(!ContentGeometry::AppendGeometry(dst, room1, alloc), "reject out-of-range source triangle index");

        // Cleanup dst native-style allocations
        alloc.release(const_cast<Point4*>(dst.vertices.data),
            (dst.vertices.capacityAndFlags & 0x3FFFFFFF) * static_cast<int>(sizeof(Point4)));
        alloc.release(const_cast<Triangle*>(dst.triangles.data),
            (dst.triangles.capacityAndFlags & 0x3FFFFFFF) * static_cast<int>(sizeof(Triangle)));
        Require(alloc.live.empty(), "zero leaked blocks");
    }

    {
        std::vector<Vector> largeSamples;
        for (int i = 0; i < 800; ++i)
        {
            const double x = static_cast<double>((i % 40) * 10);
            const double z = static_cast<double>((i / 40) * 10);
            ContentGeometry::AppendSampleWithLimit(largeSamples, Vector(x, 100.0, z), 700);
        }
        Require(largeSamples.size() == 700, "AppendSampleWithLimit expands beyond 384 up to custom limit 700");
    }

    // 4. Scaled Bounds (512+ boxes) and SampleGrid (4000+ seeds)
    {
        std::vector<VehicleCollision::Box> manyBoxes;
        for(int i = 0; i < 512; ++i)
        {
            VehicleCollision::Box b;
            b.center = Vector(static_cast<double>(i * 2), 20.0 + (i % 5), static_cast<double>((i % 32) * 3));
            b.half = Vector(1.0, 2.0, 1.0);
            manyBoxes.push_back(b);
        }
        const VehicleCollision::Box merged = ContentGeometry::Bounds(manyBoxes);
        Require(Near(merged.center.x, 511.0) && Near(merged.half.x, 512.0), "Bounds merges 512+ buildings cleanly");

        ContentGeometry::SampleGrid grid(2.0, 3.0);
        std::vector<Vector> gridSamples;
        for(int i = 0; i < 4500; ++i)
        {
            const double x = static_cast<double>((i % 90) * 3);
            const double y = 10.0 + static_cast<double>((i % 3) * 4);
            const double z = static_cast<double>((i / 90) * 3);
            grid.append(gridSamples, Vector(x, y, z), 4096);
            // Duplicate within same cell should be rejected cleanly
            Require(!grid.append(gridSamples, Vector(x + 0.2, y + 0.1, z + 0.2), 4096), "SampleGrid rejects cell duplicate");
        }
        Require(gridSamples.size() == 4096 && grid.size() == 4096, "SampleGrid accepts up to 4096 distinct 3D seeds");
    }

    std::cout << "PASS ContentGeometry: Bounds union/guards (512+), flat child preflight (97), AppendSample dedup/stacked-floor/cap384/limit700, SampleGrid 4096, AppendGeometry rebase/materials/ownership\n";
    return 0;
}
