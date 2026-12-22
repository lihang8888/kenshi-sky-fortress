// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "VehicleCollision.h"
#include <vector>

namespace DeckFixtureHull
{
    using VehicleCollision::Box;
    using MovementControls::Vector;
    // Test the complete oriented box, including roof and bottom. Identical
    // skin/headroom is added later to each part by the original guard.
    inline bool covered(const Box& outer,const Box& inner)
    {
        const double c=cos(outer.yaw),s=sin(outer.yaw);
        const double a=fabs(cos(inner.yaw-outer.yaw)),b=fabs(sin(inner.yaw-outer.yaw));
        const Vector d=inner.center-outer.center;
        return fabs(c*d.x-s*d.z)+a*inner.half.x+b*inner.half.z+.02<=outer.half.x &&
               fabs(d.y)+inner.half.y+.02<=outer.half.y &&
               fabs(s*d.x+c*d.z)+b*inner.half.x+a*inner.half.z+.02<=outer.half.z;
    }
    struct Hull
    {
        std::vector<Box> captured,exposed,combined;
        unsigned long generation;
        bool ready;
        Hull():generation(0),ready(false) {}
        void reset() { captured.clear();exposed.clear();combined.clear();ready=false; }
        bool add(const Vector& low,const Vector& high,const Vector& pivot)
        {
            if(!low.finite() || !high.finite() || !pivot.finite() ||
                high.x<low.x || high.y<low.y || high.z<low.z) return false;
            Box b;b.center=(low+high)*.5-pivot;b.half=(high-low)*.5+Vector(.05,.05,.05);
            if(!VehicleCollision::Valid(VehicleCollision::Protected(b)) || b.center.dot(b.center)>2500.*2500.)
                return false;
            captured.push_back(b);ready=false;return true;
        }
        // Split only exposed shapes. Keep separated projections separate
        // for normal loads. For dense builds bound the number of parts.
        void split(std::vector<Box>& v,size_t lo,size_t hi,unsigned int levels)
        {
            if(lo>=hi) return;
            Vector low=v[lo].center-v[lo].half,high=v[lo].center+v[lo].half;
            for(size_t i=lo+1;i<hi;++i)
            {
                const Vector l=v[i].center-v[i].half,h=v[i].center+v[i].half;
                low.x=(std::min)(low.x,l.x);low.y=(std::min)(low.y,l.y);low.z=(std::min)(low.z,l.z);
                high.x=(std::max)(high.x,h.x);high.y=(std::max)(high.y,h.y);high.z=(std::max)(high.z,h.z);
            }
            if(hi-lo==1 || !levels)
            {
                Box b;b.center=(low+high)*.5;b.half=(high-low)*.5;
                if(!VehicleCollision::Valid(VehicleCollision::Protected(b))) throw std::runtime_error("fixture envelope exceeds budget");
                exposed.push_back(b);return;
            }
            const Vector span=high-low;
            const size_t mid=lo+(hi-lo)/2;
            const int axis=span.x>=span.z && span.x>=span.y?0:(span.y>span.z?1:2);
            std::nth_element(v.begin()+lo,v.begin()+mid,v.begin()+hi,[axis](const Box& a,const Box& b) {
                return axis==0?a.center.x<b.center.x:(axis==1?a.center.y<b.center.y:a.center.z<b.center.z);
            });
            split(v,lo,mid,levels-1);split(v,mid,hi,levels-1);
        }
        const std::vector<Box>& project(const std::vector<Box>& live,unsigned long epoch,const Vector& pivot,double angle)
        {
            if(!pivot.finite() || !_finite(angle) || live.empty()) throw std::runtime_error("invalid live deck");
            if(!ready || generation!=epoch)
            {
                ready=false;exposed.clear();
                std::vector<Box> remaining;
                for(size_t i=0;i<captured.size();++i)
                {
                    const Box item=VehicleCollision::RigidOBB(captured[i],Vector(),pivot,angle);
                    bool inside=false;
                    for(size_t j=0;j<live.size();++j) if(covered(live[j],item)) { inside=true;break; }
                    if(!inside) remaining.push_back(captured[i]);
                }
                split(remaining,0,remaining.size(),4);
                generation=epoch;ready=true;
            }
            if(exposed.empty()) return live;
            if(live.size()+exposed.size()>VehicleCollision::PART_LIMIT) throw std::runtime_error("fixture part limit");
            combined.assign(live.begin(),live.end());
            for(size_t i=0;i<exposed.size();++i)
                combined.push_back(VehicleCollision::RigidOBB(exposed[i],Vector(),pivot,angle));
            return combined;
        }
    };
}
