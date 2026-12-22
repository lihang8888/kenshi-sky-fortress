// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "MovementControls.h"
#include <cstring>
#include <stdexcept>
#include <vector>

// Position-only translation. Never change vector W (often native metadata),
// velocities, steering directions, face keys, corridor indices or path states.
namespace DeckTranslation
{
    using MovementControls::Vector;
    inline void Point(void* p,const Vector& nativeDelta)
    {
        float xyz[3]; std::memcpy(xyz,p,sizeof(xyz));
        xyz[0]+=static_cast<float>(nativeDelta.x); xyz[1]+=static_cast<float>(nativeDelta.y); xyz[2]+=static_cast<float>(nativeDelta.z);
        std::memcpy(p,xyz,sizeof(xyz));
    }
    template<class Array> bool ValidArray(const Array& a)
    { return a.m_size>=0 && a.m_size<=4096 && a.m_size<=(a.m_capacityAndFlags&0x3FFFFFFF) && (!a.m_size || a.m_data); }
    template<class Array> void Edges(Array& a,const Vector& nativeDelta)
    {
        for(int i=0;i<a.m_size;++i) { Point(&a.m_data[i].mLeft,nativeDelta); Point(&a.m_data[i].mRight,nativeDelta); }
    }
    template<class H> bool Ready(const H& h)
    { return ValidArray(h.currentPath) && ValidArray(h.boundary) && ValidArray(h.edgeCache.edges); }
    // The live step holds the character lock throughout. Capture before any
    // native mutation; restoration copies into the same arrays without invoking
    // a position setter, changing ownership, allocating or clearing a path.
    template<class H> class Snapshot
    {
        H& character;
        std::vector<unsigned char> object,paths,boundaries,cache;
        void* pathData; void* boundaryData; void* cacheData;
        static void Copy(std::vector<unsigned char>& out,const void* p,size_t bytes)
        { out.resize(bytes); if(bytes) std::memcpy(&out[0],p,bytes); }
    public:
        explicit Snapshot(H& h) : character(h),pathData(NULL),boundaryData(NULL),cacheData(NULL) { capture(); }
        // Reuse the byte buffers, but refresh native pointers on EVERY step:
        // native path replacement can reallocate its corridor between frames.
        void capture()
        {
            H& h=character;
            if(!Ready(h)) throw std::runtime_error("invalid live character snapshot");
            pathData=h.currentPath.m_data; boundaryData=h.boundary.m_data; cacheData=h.edgeCache.edges.m_data;
            Copy(object,&h,sizeof(h));
            Copy(paths,pathData,h.currentPath.m_size*sizeof(*h.currentPath.m_data));
            Copy(boundaries,boundaryData,h.boundary.m_size*sizeof(*h.boundary.m_data));
            Copy(cache,cacheData,h.edgeCache.edges.m_size*sizeof(*h.edgeCache.edges.m_data));
        }
        size_t bytes() const { return object.size()+paths.size()+boundaries.size()+cache.size(); }
        size_t capacityBytes() const { return object.capacity()+paths.capacity()+boundaries.capacity()+cache.capacity(); }
        void restore()
        {
            std::memcpy(&character,&object[0],object.size());
            if(!paths.empty()) std::memcpy(pathData,&paths[0],paths.size());
            if(!boundaries.empty()) std::memcpy(boundaryData,&boundaries[0],boundaries.size());
            if(!cache.empty()) std::memcpy(cacheData,&cache[0],cache.size());
        }
    private: Snapshot(const Snapshot&); Snapshot& operator=(const Snapshot&);
    };
    template<class H> void Character(H& h,const Vector& gameDelta)
    {
        if(!gameDelta.finite() || !Ready(h)) throw std::runtime_error("live character translation rejected before mutation");
        const Vector d=gameDelta*0.1;
        Point(&h.position,d); Point(&h.goal,d); Point(&h.boundaryPos,d);
        Edges(h.currentPath,d); Edges(h.boundary,d);
        Point(&h.cachedEdge.mLeft,d); Point(&h.cachedEdge.mRight,d); Point(&h.edgeCache.centre,d);
        for(int i=0;i<h.edgeCache.edges.m_size;++i)
        { Point(&h.edgeCache.edges.m_data[i].a,d); Point(&h.edgeCache.edges.m_data[i].b,d); }
    }
}
