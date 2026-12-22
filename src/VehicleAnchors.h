// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "MovementControls.h"
#include "TransientSeeds.h"
#include <map>

namespace VehicleAnchors
{
    // A prepared parked deck has one verified sampled component. Retain one
    // representative seed per deck, plus up to32 full current-deck seeds. The
    // existing native append budget stays64, regardless of the fleet's size.
    template<class Key> class Registry
    {
        std::map<Key,MovementControls::Vector> m_points;
    public:
        bool remember(const Key& key,const MovementControls::Vector& point)
        {
            if(!point.finite() || (m_points.size()>=32 && !m_points.count(key))) return false;
            m_points[key]=point;return true;
        }
        void forget(const Key& key) { m_points.erase(key); }
        void clear() { m_points.clear(); }
        size_t size() const { return m_points.size(); }
        void appendWithin(std::vector<MovementControls::Vector>& out,const MovementControls::Vector& center,
                          const MovementControls::Vector& half) const
        {
            for(typename std::map<Key,MovementControls::Vector>::const_iterator it=m_points.begin();it!=m_points.end();++it)
                if(out.size()<64 && TransientSeeds::InsideXZ(it->second,center,half)) out.push_back(it->second);
        }
    };
}
