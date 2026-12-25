// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "MovementControls.h"
#include <vector>
#include <cmath>
namespace NavigationRebuild
{
    struct Cell { int x,z; Cell(int a,int b):x(a),z(b) {} };
    // Match native NavMesh::generate(Aabb): floor((coordinate-world)/cellSize).
    // Add endpoints separately, so distant moves never rebuild the swept area.
    inline bool Append(std::vector<Cell>& cells,const MovementControls::Vector& minimum,
        const MovementControls::Vector& maximum,double worldX,double worldZ,double size)
    {
        if(!minimum.finite() || !maximum.finite() || !_finite(worldX) || !_finite(worldZ) ||
            !_finite(size) || size<1 || minimum.x>maximum.x || minimum.z>maximum.z) return false;
        const double a=floor((minimum.x-worldX)/size),b=floor((maximum.x-worldX)/size);
        const double c=floor((minimum.z-worldZ)/size),d=floor((maximum.z-worldZ)/size);
        if(a< -1000000 || b>1000000 || c< -1000000 || d>1000000 || (b-a+1)*(d-c+1)>16) return false;
        std::vector<Cell> next=cells;
        for(int x=static_cast<int>(a);x<=static_cast<int>(b);++x)
            for(int z=static_cast<int>(c);z<=static_cast<int>(d);++z)
            {
                bool seen=false;
                for(size_t i=0;i<next.size();++i) if(next[i].x==x && next[i].z==z) seen=true;
                if(!seen) next.push_back(Cell(x,z));
                if(next.size()>16) return false;
            }
        cells.swap(next); return true;
    }

    // Only the main thread can arm or consume a cleanup. A second task in
    // any watched zone invalidates the observation, even after confirmation.
    struct PurgeJobs
    {
        unsigned int expected,seen;
        bool invalid;
        PurgeJobs():expected(0),seen(0),invalid(false) {}
        void begin(size_t count)
        {
            expected=count && count<=16?(1U<<count)-1:0;
            seen=0;invalid=false;
        }
        void finish(size_t index,bool filtered)
        {
            if(index>=16) { invalid=true;return; }
            const unsigned int bit=1U<<index;
            if(!(expected&bit) || (seen&bit) || !filtered) invalid=true;
            seen|=bit;
        }
        bool complete() const { return expected && !invalid && expected==seen; }
    };

    inline bool Contains(const std::vector<Cell>& list,const Cell& cell)
    {
        for(size_t i=0;i<list.size();++i)
            if(list[i].x==cell.x && list[i].z==cell.z) return true;
        return false;
    }
    // Reject a partial plan if even one omitted cell lacks proof. Cells
    // shared with the destination always remain in the rebuild.
    inline bool CanReuse(const std::vector<Cell>& all,const std::vector<Cell>& origin,
                         const std::vector<Cell>& destination,const PurgeJobs& proof)
    {
        if(!proof.complete() || origin.empty() || origin.size()>16 ||
           proof.expected!=(1U<<origin.size())-1 || destination.empty() ||
           destination.size()>=all.size()) return false;
        for(size_t i=0;i<all.size();++i)
            if(!Contains(destination,all[i]) && !Contains(origin,all[i])) return false;
        for(size_t i=0;i<destination.size();++i)
            if(!Contains(all,destination[i])) return false;
        return true;
    }
}
