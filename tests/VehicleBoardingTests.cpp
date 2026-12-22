// SPDX-License-Identifier: GPL-3.0-or-later
#include "VehicleBoarding.h"
#include <iostream>
#include <vector>

namespace
{
    void Require(bool condition, const char* message)
    {
        if(!condition)
        {
            std::cerr << "FAIL VehicleBoarding: " << message << '\n';
            std::exit(1);
        }
    }
}

int main()
{
    using VehicleBoarding::Vector;
    // 1. Axis-aligned footprint margin
    VehicleCollision::Box hull;
    hull.center = Vector(1000, 200, -500);
    hull.half = Vector(400, 8, 480);
    hull.yaw = 0.0;
    Require(VehicleBoarding::InFootprintMargin(Vector(1000, 10, -500), &hull, 1, 100.0), "center under ship in range");
    Require(VehicleBoarding::InFootprintMargin(Vector(1499, 10, -500), &hull, 1, 100.0), "just inside +X margin");
    Require(!VehicleBoarding::InFootprintMargin(Vector(1505, 10, -500), &hull, 1, 100.0), "outside +X margin");
    Require(VehicleBoarding::InFootprintMargin(Vector(1000, 10, 79), &hull, 1, 100.0), "just inside +Z margin");
    Require(!VehicleBoarding::InFootprintMargin(Vector(1000, 10, 85), &hull, 1, 100.0), "outside +Z margin");

    // 2. 45-degree oriented OBB footprint check (corner must not bloat like AABB)
    VehicleCollision::Box angled = hull;
    angled.half = Vector(100, 8, 400);
    angled.yaw = 0.7853981633974483; // pi/4
    // Point along rotated +Z axis (sin(45)=cos(45)=0.7071): d = (0.7071*450, 0.7071*450)
    const double s45 = 0.7071067811865475;
    Require(VehicleBoarding::InFootprintMargin(angled.center + Vector(s45 * 450, 0, s45 * 450), &angled, 1, 100.0), "along rotated bow");
    // Point perpendicular to rotated +X axis at offset 250 (> half.x 100 + 100 = 200), yet inside unrotated AABB!
    Require(!VehicleBoarding::InFootprintMargin(angled.center + Vector(s45 * 250, 0, -s45 * 250), &angled, 1, 100.0), "outside rotated side margin");
    // Invalid inputs
    const double zero = 0.0, nanValue = zero / zero;
    Require(!VehicleBoarding::InFootprintMargin(Vector(nanValue, 0, 0), &angled, 1, 100.0), "reject NaN point");
    Require(!VehicleBoarding::InFootprintMargin(Vector(1000, 0, -500), NULL, 1, 100.0), "reject NULL parts");

    // 3. Multi-part union (hull + stern ramp)
    VehicleCollision::Box parts[2];
    parts[0] = hull;
    parts[1].center = Vector(1000, 200, -1002);
    parts[1].half = Vector(35, 6, 22);
    parts[1].yaw = 0.0;
    Require(VehicleBoarding::InFootprintMargin(Vector(1000, 0, -1120), parts, 2, 100.0), "near stern ramp in range");
    Require(!VehicleBoarding::InFootprintMargin(Vector(1200, 0, -1120), parts, 2, 100.0), "beside empty ramp corner out of range");

    // 4. 32 non-overlapping slot offsets
    std::vector<Vector> slots;
    for(unsigned int i = 0; i < 32; ++i)
    {
        const Vector p = VehicleBoarding::SlotOffset(i, 8.0);
        Require(p.finite(), "slot finite");
        for(size_t j = 0; j < slots.size(); ++j)
        {
            const Vector d = p - slots[j];
            Require(d.x * d.x + d.z * d.z >= 63.99, "slots must be pairwise distinct by spacing");
        }
        slots.push_back(p);
    }
    Require(slots[0].x == 0 && slots[0].z == 0, "slot 0 at center");

    // 5. Drop spiral offsets
    const Vector d0 = VehicleBoarding::DropSpiralOffset(0);
    Require(d0.x == 0 && d0.z == 0, "drop offset 0 at center");
    std::vector<Vector> drops;
    for(unsigned int i = 0; i < VehicleBoarding::DROP_SEARCH_LIMIT; ++i)
    {
        const Vector p = VehicleBoarding::DropSpiralOffset(i);
        Require(p.finite(), "drop offset finite");
        for(size_t j = 0; j < drops.size(); ++j)
        {
            const Vector d = p - drops[j];
            Require(d.x * d.x + d.z * d.z >= 143.99, "drop spiral offsets distinct");
        }
        drops.push_back(p);
    }

    std::cout << "PASS VehicleBoarding: OBB/multi-part footprint checks, invalid input guards, 32 crew slots, 25 ground drop spiral offsets\n";
    return 0;
}
