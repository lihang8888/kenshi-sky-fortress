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
}
