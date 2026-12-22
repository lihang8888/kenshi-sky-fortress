// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "DeckLocalMotion.h"

// A path belongs to the native AI. Only its spatial components are projected.
// Store values and opaque tags, never a live edge pointer between transactions.
namespace DeckRouteFrame
{
    using MovementControls::Vector;
    template<class Key> struct Track
    {
        typedef DeckLocalMotion::Frame Frame;
        DeckLocalMotion::Batch<Key> points;
        unsigned int writes,unchanged;
        Track():writes(0),unchanged(0) {}
        void project(const Key& member,const Frame& f,const DeckRigid::Transform& delta,void* xyz,
                     bool native,DeckLocalMotion::Channel channel)
        {
            const Vector previous=DeckLocalMotion::load(xyz);
            const Vector p=native?previous*10.0:previous;
            const Vector target=points.add(f,member,reinterpret_cast<size_t>(xyz),channel,p,delta.point(p));
            const Vector next=DeckLocalMotion::rounded(native?target*0.1:target);
            if(DeckLocalMotion::same(previous,next)) { ++unchanged;return; }
            DeckLocalMotion::store(xyz,next);++writes;
        }
        template<class Array> void corridor(const Key& member,const Frame& f,const DeckRigid::Transform& delta,Array& edges)
        {
            for(int i=0;i<edges.m_size;++i)
            {
                project(member,f,delta,&edges.m_data[i].mLeft,true,DeckLocalMotion::NATIVE_EDGE);
                project(member,f,delta,&edges.m_data[i].mRight,true,DeckLocalMotion::NATIVE_EDGE);
            }
        }
        // Called under the member guard after support validation. A failed
        // group restores the native snapshot and does not publish this batch.
        template<class H> void apply(const DeckLocalMotion::Scope<Key>& scope,const Key& member,
            const Frame& f,const DeckRigid::Transform& delta,H& h,bool turning,bool feet,bool approach,
            void* destination,void* path)
        {
            if(!DeckTranslation::Ready(h) || !destination || !path)
                throw std::runtime_error("deck route storage changed");
            points.begin(scope,f);writes=unchanged=0;
            if(!feet)
            {
                if(turning) delta.raw(&h.position,true,0.1);
                else DeckTranslation::Point(&h.position,(delta.after-delta.before)*0.1);
            }
            if(turning)
            {
                delta.raw(&h.velocity,false);delta.raw(&h.waypointDirection,false);delta.raw(&h.directionMoved,false);
            }
            // Keep the corridor first: a task handoff must not invalidate
            // the local basis of unchanged edges on the same path.
            corridor(member,f,delta,h.currentPath);
            corridor(member,f,delta,h.boundary);
            project(member,f,delta,&h.boundaryPos,true,DeckLocalMotion::NATIVE_EDGE);
            project(member,f,delta,&h.cachedEdge.mLeft,true,DeckLocalMotion::NATIVE_EDGE);
            project(member,f,delta,&h.cachedEdge.mRight,true,DeckLocalMotion::NATIVE_EDGE);
            project(member,f,delta,&h.edgeCache.centre,true,DeckLocalMotion::NATIVE_EDGE);
            for(int i=0;i<h.edgeCache.edges.m_size;++i)
            {
                project(member,f,delta,&h.edgeCache.edges.m_data[i].a,true,DeckLocalMotion::NATIVE_EDGE);
                project(member,f,delta,&h.edgeCache.edges.m_data[i].b,true,DeckLocalMotion::NATIVE_EDGE);
            }
            if(!approach)
            {
                project(member,f,delta,&h.goal,true,DeckLocalMotion::NATIVE_GOAL);
                project(member,f,delta,destination,false,DeckLocalMotion::GOAL);
                project(member,f,delta,path,false,DeckLocalMotion::PATH_GOAL);
            }
        }
    };
}
