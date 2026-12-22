// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "MovementControls.h"
#include <algorithm>
#include <vector>
namespace VehicleStreaming
{
    using MovementControls::Vector;
    const size_t HOME_LIMIT=4,REQUEST_LIMIT=16;
    const unsigned int PERIOD_MS=250;
    const float LEASE_SECONDS=60;
    const float LOCAL_LEASE_SECONDS=8;
    struct Cell
    {
        int x,z;
        Cell(int a=0,int b=0):x(a),z(b) {}
        bool operator==(const Cell& other) const { return x==other.x && z==other.z; }
        bool valid() const { return x>=0 && x<64 && z>=0 && z<64; }
    };
    // Inverse of ZoneManager::getZoneMapFromBuildingHandle (64 x 64).
    // A reconstructed handle is a lookup hint, never proof of identity.
    inline unsigned int Container(const Cell& c)
    { return c.valid()?static_cast<unsigned int>(1+c.x+64*c.z):0U; }
    inline bool Append(std::vector<Cell>& out,const Cell& cell,size_t limit)
    {
        if(!cell.valid()) return false;
        for(size_t i=0;i<out.size();++i) if(out[i]==cell) return true;
        if(out.size()>=limit) return false;
        out.push_back(cell);return true;
    }
    inline float LeaseSeconds(const Cell& cell,const std::vector<Cell>& homes)
    {
        for(size_t i=0;i<homes.size();++i) if(homes[i]==cell) return LEASE_SECONDS;
        return LOCAL_LEASE_SECONDS;
    }
    // A short corridor around the current ship, never a remote goal-sized
    // rectangle. Velocity is included when braking or steering across momentum.
    inline Vector Lookahead(const Vector& position,const Vector& velocity,const Vector& intent)
    {
        const double speed=std::sqrt(velocity.x*velocity.x+velocity.z*velocity.z);
        Vector axis(intent.x,0,intent.z);
        if(axis.dot(axis)<1e-8) axis=Vector(velocity.x,0,velocity.z);
        const double length=std::sqrt(axis.dot(axis));
        if(length<1e-8 || !axis.finite() || !velocity.finite()) return position;
        const double distance=(std::min)(1200.0,(std::max)(400.0,speed*4+speed*speed/48));
        return position+axis*(distance/length);
    }
}
