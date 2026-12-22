// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "VehicleCollision.h"
#include "DeckGeometryDiagnostics.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <set>
#include <stdexcept>
#include <vector>
#include <stdint.h>

// Compound geometry helpers for building+interior private Havok generation.
namespace ContentGeometry
{
    enum { SAMPLE_LIMIT = 384, VERTEX_LIMIT = 1048576, TRIANGLE_LIMIT = 2097152 };

    // A child can contribute a plane or a line to a world AABB union.
    // Do not pad it into a collider. The host (first entry) and result must be solids.
    enum SourceKind { SOURCE_SOLID, SOURCE_FLAT, SOURCE_REJECTED };
    inline SourceKind ClassifySource(const VehicleCollision::Box& b)
    {
        if(!VehicleCollision::WithinBoxBudget(b) || b.half.x<0 || b.half.y<0 || b.half.z<0)
            return SOURCE_REJECTED;
        if(b.half.x>0 && b.half.y>0 && b.half.z>0) return SOURCE_SOLID;
        return b.half.x>0 || b.half.y>0 || b.half.z>0 ? SOURCE_FLAT : SOURCE_REJECTED;
    }

    inline VehicleCollision::Box Bounds(const std::vector<VehicleCollision::Box>& sources)
    {
        if(sources.empty() || sources.size() > 65536)
            throw std::runtime_error("compound geometry building count rejected");
        if(!VehicleCollision::Valid(sources[0]))
            throw std::runtime_error("compound geometry source bounds invalid");
        MovementControls::Vector lo = sources[0].center - sources[0].half;
        MovementControls::Vector hi = sources[0].center + sources[0].half;
        for(size_t i = 1; i < sources.size(); ++i)
        {
            if(ClassifySource(sources[i])==SOURCE_REJECTED)
                throw std::runtime_error("compound geometry source bounds invalid");
            const MovementControls::Vector slo = sources[i].center - sources[i].half;
            const MovementControls::Vector shi = sources[i].center + sources[i].half;
            lo = MovementControls::Vector((std::min)(lo.x, slo.x), (std::min)(lo.y, slo.y), (std::min)(lo.z, slo.z));
            hi = MovementControls::Vector((std::max)(hi.x, shi.x), (std::max)(hi.y, shi.y), (std::max)(hi.z, shi.z));
        }
        VehicleCollision::Box result;
        result.center = (lo + hi) * 0.5;
        result.half = (hi - lo) * 0.5;
        if(!VehicleCollision::Valid(result))
            throw std::runtime_error("compound geometry combined bounds exceed local budget");
        return result;
    }

    inline bool AppendSampleWithLimit(std::vector<MovementControls::Vector>& samples, const MovementControls::Vector& p, size_t limit)
    {
        if(!p.finite()) throw std::runtime_error("compound geometry sample nonfinite");
        for(size_t i = 0; i < samples.size(); ++i)
        {
            const MovementControls::Vector d = samples[i] - p;
            if(d.dot(d) < 0.0625) return false; // Full XYZ: stacked floors stay distinct.
        }
        if(samples.size() >= limit) return false;
        samples.push_back(p);
        return true;
    }

    inline bool AppendSample(std::vector<MovementControls::Vector>& samples, const MovementControls::Vector& p)
    {
        return AppendSampleWithLimit(samples, p, SAMPLE_LIMIT);
    }

    struct SampleGrid
    {
        double cellXZ, cellY;
        std::set<uint64_t> occupied;

        explicit SampleGrid(double xz = 2.0, double y = 3.0)
            : cellXZ(xz > 0.01 ? xz : 0.01), cellY(y > 0.01 ? y : 0.01) {}

        void clear() { occupied.clear(); }
        size_t size() const { return occupied.size(); }

        static uint64_t Pack(const MovementControls::Vector& p, double cellXZ, double cellY)
        {
            long long gx = static_cast<long long>(std::floor(p.x / cellXZ));
            long long gy = static_cast<long long>(std::floor(p.y / cellY));
            long long gz = static_cast<long long>(std::floor(p.z / cellXZ));
            if(gx < -500000LL) gx = -500000LL; else if(gx > 500000LL) gx = 500000LL;
            if(gy < -500000LL) gy = -500000LL; else if(gy > 500000LL) gy = 500000LL;
            if(gz < -500000LL) gz = -500000LL; else if(gz > 500000LL) gz = 500000LL;
            return (static_cast<uint64_t>(gx + 524288LL) << 42) |
                   (static_cast<uint64_t>(gy + 524288LL) << 21) |
                   static_cast<uint64_t>(gz + 524288LL);
        }

        bool append(std::vector<MovementControls::Vector>& samples, const MovementControls::Vector& p, size_t limit)
        {
            if(!p.finite()) throw std::runtime_error("compound geometry sample nonfinite");
            if(samples.size() >= limit) return false;
            const uint64_t key = Pack(p, cellXZ, cellY);
            if(!occupied.insert(key).second) return false;
            samples.push_back(p);
            return true;
        }
    };

    template<class Allocator> struct Allocation
    {
        Allocator& allocator;
        void* data;
        int bytes;
        explicit Allocation(Allocator& a) : allocator(a), data(NULL), bytes(0) {}
        ~Allocation() { if(data) allocator.release(data, bytes); }
        bool reserve(int required)
        {
            bytes = required;
            data = allocator.allocate(bytes);
            return data && bytes >= required && !(bytes & 15) && !(reinterpret_cast<uintptr_t>(data) & 15);
        }
    private:
        Allocation(const Allocation&);
        Allocation& operator=(const Allocation&);
    };

    // Collect each enclosed interior into an EMPTY native geometry, then merge
    // linearly while preserving native hkArray ownership and triangle material tags.
    template<class Allocator> bool AppendGeometry(DeckGeometryDiagnostics::Geometry& destination,
        const DeckGeometryDiagnostics::Geometry& source, Allocator& allocator)
    {
        using namespace DeckGeometryDiagnostics;
        if(&destination == &source || !Valid(destination.vertices) || !Valid(destination.triangles) ||
            !Valid(source.vertices) || !Valid(source.triangles) ||
            destination.vertices.count > VERTEX_LIMIT - source.vertices.count ||
            destination.triangles.count > TRIANGLE_LIMIT - source.triangles.count ||
            (source.vertices.count && source.vertices.data == destination.vertices.data) ||
            (source.triangles.count && source.triangles.data == destination.triangles.data))
            return false;
        for(int i = 0; i < source.triangles.count; ++i)
        {
            const Triangle& t = source.triangles.data[i];
            if(!Index(t.a, source.vertices.count) || !Index(t.b, source.vertices.count) || !Index(t.c, source.vertices.count))
                return false;
        }
        const int oldVertices = destination.vertices.count, oldTriangles = destination.triangles.count;
        const int nv = oldVertices + source.vertices.count, nt = oldTriangles + source.triangles.count;
        const int vc = destination.vertices.capacityAndFlags & 0x3FFFFFFF;
        const int tc = destination.triangles.capacityAndFlags & 0x3FFFFFFF;
        if(vc > VERTEX_LIMIT * 2 || tc > TRIANGLE_LIMIT * 2 || (vc && !destination.vertices.data) ||
            (tc && !destination.triangles.data))
            return false;
        Allocation<Allocator> vertices(allocator), triangles(allocator);
        if(nv > vc && !vertices.reserve((std::max)(nv, (std::min)(static_cast<int>(VERTEX_LIMIT), vc * 2)) * static_cast<int>(sizeof(Point4))))
            return false;
        if(nt > tc && !triangles.reserve((std::max)(nt, (std::min)(static_cast<int>(TRIANGLE_LIMIT), tc * 2)) * static_cast<int>(sizeof(Triangle))))
            return false;
        Point4* v = vertices.data ? static_cast<Point4*>(vertices.data) : const_cast<Point4*>(destination.vertices.data);
        Triangle* t = triangles.data ? static_cast<Triangle*>(triangles.data) : const_cast<Triangle*>(destination.triangles.data);
        if(vertices.data && oldVertices) std::memcpy(v, destination.vertices.data, oldVertices * sizeof(Point4));
        if(triangles.data && oldTriangles) std::memcpy(t, destination.triangles.data, oldTriangles * sizeof(Triangle));
        if(source.vertices.count) std::memcpy(v + oldVertices, source.vertices.data, source.vertices.count * sizeof(Point4));
        for(int i = 0; i < source.triangles.count; ++i)
        {
            const Triangle& in = source.triangles.data[i];
            Triangle& out = t[oldTriangles + i];
            out.a = in.a + oldVertices;
            out.b = in.b + oldVertices;
            out.c = in.c + oldVertices;
            out.material = in.material;
        }
        if(vertices.data)
        {
            if(destination.vertices.data && !(destination.vertices.capacityAndFlags & 0x80000000U))
                allocator.release(const_cast<Point4*>(destination.vertices.data), vc * sizeof(Point4));
            destination.vertices.data = v;
            destination.vertices.capacityAndFlags = vertices.bytes / sizeof(Point4);
            vertices.data = NULL;
        }
        if(triangles.data)
        {
            if(destination.triangles.data && !(destination.triangles.capacityAndFlags & 0x80000000U))
                allocator.release(const_cast<Triangle*>(destination.triangles.data), tc * sizeof(Triangle));
            destination.triangles.data = t;
            destination.triangles.capacityAndFlags = triangles.bytes / sizeof(Triangle);
            triangles.data = NULL;
        }
        destination.vertices.count = nv;
        destination.triangles.count = nt;
        return true;
    }
}
