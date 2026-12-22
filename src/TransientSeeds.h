// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "MovementControls.h"
#include <vector>
#include <cstring>
#include <stdint.h>

namespace TransientSeeds
{
    // Native SSE unpack sequence preserves XYZ; Y is height. Geometry and seeds
    // use (world-taskOffset)*0.1. Do not swap Y and Z.
    inline MovementControls::Vector NavigationPoint(const MovementControls::Vector& world,
        const MovementControls::Vector& offset)
    {
        const MovementControls::Vector p = (world-offset)*0.1;
        return p;
    }

    struct Point4 { float values[4]; };
    struct NativeArray { Point4* data; int count, capacityAndFlags; };

    // The caller supplies the engine's allocator. Preserve all default/user seeds,
    // and never publish plugin-owned memory to Havok's growable settings array.
    template<class Allocator>
    bool Append(NativeArray& list, const std::vector<Point4>& extra, Allocator& allocator)
    {
        const int capacity = list.capacityAndFlags & 0x3FFFFFFF;
        if (list.count < 0 || list.count > 65536 || capacity < list.count || capacity > 1048576 ||
            (capacity && !list.data) || (reinterpret_cast<uintptr_t>(list.data)&15) || extra.size() > 8192) return false;
        if (extra.empty()) return true;
        const int needed = list.count + static_cast<int>(extra.size());
        if (capacity < needed)
        {
            int bytes = (needed+16)*sizeof(Point4);
            Point4* storage = static_cast<Point4*>(allocator.allocate(bytes));
            if (!storage) return false;
            if (bytes < needed*static_cast<int>(sizeof(Point4)) || bytes % sizeof(Point4) ||
                (reinterpret_cast<uintptr_t>(storage)&15))
            { allocator.release(storage,bytes); return false; }
            if (list.count) std::memcpy(storage,list.data,list.count*sizeof(Point4));
            if (list.data && !(list.capacityAndFlags & 0x80000000))
                allocator.release(list.data,capacity*sizeof(Point4));
            list.data = storage;
            list.capacityAndFlags = bytes/sizeof(Point4);
        }
        std::memcpy(list.data+list.count,&extra[0],extra.size()*sizeof(Point4));
        list.count = needed;
        return true;
    }

    inline bool InsideXZ(const MovementControls::Vector& point,
        const MovementControls::Vector& center, const MovementControls::Vector& half)
    {
        return point.finite() && center.finite() && half.finite() && half.x >= 0 && half.z >= 0 &&
            fabs(point.x-center.x) <= half.x && fabs(point.z-center.z) <= half.z;
    }

    // Publish only after all allocation/copying succeeds. The game reads this
    // temporary buffer during one generation call; restore its original storage
    // before our vector is destroyed, including on exceptions/nested calls.
    template<class Container, class Point>
    class Buffer
    {
        Container& m_list;
        Point* m_original;
        unsigned int m_count, m_max;
        std::vector<Point> m_shadow;
        Buffer(const Buffer&);
        Buffer& operator=(const Buffer&);
    public:
        Buffer(Container& list, const std::vector<Point>& extra) : m_list(list),
            m_original(list.stuff), m_count(list.count), m_max(list.maxSize)
        {
            m_shadow.reserve(m_count + extra.size());
            for (unsigned int i=0;i<m_count;++i) m_shadow.push_back(m_original[i]);
            for (size_t i=0;i<extra.size();++i)
            {
                bool duplicate=false;
                for(size_t j=0;j<m_shadow.size();++j)
                {
                    const double x=extra[i].x-m_shadow[j].x;
                    const double y=extra[i].y-m_shadow[j].y;
                    const double z=extra[i].z-m_shadow[j].z;
                    if(x*x+y*y+z*z<0.0625) { duplicate=true; break; }
                }
                if(!duplicate) m_shadow.push_back(extra[i]);
            }
            m_list.stuff = m_shadow.empty() ? NULL : &m_shadow[0];
            m_list.count = m_list.maxSize = static_cast<unsigned int>(m_shadow.size());
        }
        ~Buffer() { m_list.stuff=m_original; m_list.count=m_count; m_list.maxSize=m_max; }
    };
}
