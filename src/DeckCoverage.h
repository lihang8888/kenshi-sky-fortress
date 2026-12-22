// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "MovementControls.h"
#include <vector>

namespace DeckCoverage
{
    using MovementControls::Vector;
    const size_t MAX_POINTS=32;
    inline bool Append(std::vector<Vector>& points,const Vector& point)
    {
        if(!point.finite()) return false;
        for(size_t i=0;i<points.size();++i)
        { const Vector d=points[i]-point; if(d.dot(d)<0.0625) return false; }
        if(points.size()>=MAX_POINTS) return false;
        points.push_back(point); return true;
    }
    inline void Translate(const std::vector<Vector>& local,const Vector& platform,std::vector<Vector>& world)
    {
        if(!platform.finite()) return;
        for(size_t i=0;i<local.size();++i) Append(world,platform+local[i]);
    }
    // Fixed local coordinates keep the outer ring inside the physical edge
    // at every heading, including after a save/load or a turn in place.
    inline Vector SkySample(const Vector& root,const Vector& right,const Vector& forward,int row,int col)
    {
        return root+right*((col-2)*224.0)+forward*((2-row)*274.0);
    }
    inline Vector Sample(const Vector& center,const Vector& half,const Vector& right,const Vector& forward,int row,int col)
    {
        const double r=fabs(right.x)*half.x+fabs(right.z)*half.z;
        const double f=fabs(forward.x)*half.x+fabs(forward.z)*half.z;
        return center+right*((col-2)*0.4*r)+forward*((2-row)*0.4*f);
    }
}
