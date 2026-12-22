// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "DeckFlightDeferral.h"

namespace DeckFlightDeferral
{
    inline bool KeepNative(size_t actors,size_t shapes)
    {
        // A compound fixture can cost many more writes than a single box.
        return actors<=8 && shapes<=16;
    }

    inline Vector ParkOffset() { return Vector(0,-4000,0); }

    // A stackless median BVH. A leaf's id indexes the original input array.
    // No game pointers, native queries or per-ray tree updates.
    class FacilityIndex
    {
        struct Node
        {
            PickBox box;
            size_t id,end;
        };
        struct Less
        {
            int axis;
            double center(const Node& n) const
            {
                const Vector c=n.box.localMin+n.box.localMax;
                return axis==0?c.x:(axis==1?c.y:c.z);
            }
            bool operator()(const Node& a,const Node& b) const
            {
                const double x=center(a),y=center(b);
                return x==y?a.id<b.id:x<y;
            }
        };
        std::vector<Node> nodes;
        void split(std::vector<Node>& items,size_t lo,size_t hi)
        {
            const size_t at=nodes.size();
            Node n=items[lo];
            for(size_t i=lo+1;i<hi;++i)
            {
                const PickBox& b=items[i].box;
                Vector& l=n.box.localMin;
                Vector& h=n.box.localMax;
                l.x=(std::min)(l.x,b.localMin.x); h.x=(std::max)(h.x,b.localMax.x);
                l.y=(std::min)(l.y,b.localMin.y); h.y=(std::max)(h.y,b.localMax.y);
                l.z=(std::min)(l.z,b.localMin.z); h.z=(std::max)(h.z,b.localMax.z);
            }
            nodes.push_back(n);
            if(hi-lo>1)
            {
                const Vector d=n.box.localMax-n.box.localMin;
                Less less={d.x>=d.y && d.x>=d.z?0:(d.y>=d.z?1:2)};
                const size_t mid=lo+(hi-lo)/2;
                std::nth_element(items.begin()+lo,items.begin()+mid,items.begin()+hi,less);
                split(items,lo,mid);
                split(items,mid,hi);
            }
            nodes[at].end=nodes.size();
        }
    public:
        void clear() { nodes.clear(); }
        void build(const std::vector<PickBox>& boxes)
        {
            clear();
            if(boxes.empty()) return;
            std::vector<Node> items;
            items.reserve(boxes.size());
            for(size_t i=0;i<boxes.size();++i)
            {
                const Vector& l=boxes[i].localMin;
                const Vector& h=boxes[i].localMax;
                if(!l.finite() || !h.finite() || l.x>h.x || l.y>h.y || l.z>h.z)
                    throw std::runtime_error("invalid facility bounds");
                Node n={boxes[i],i,0};
                items.push_back(n);
            }
            nodes.reserve(2*items.size()-1);
            split(items,0,items.size());
        }
        size_t trace(const Vector& o,const Vector& d,double limit,std::vector<size_t>& hits) const
        {
            hits.clear();
            size_t visited=0;
            for(size_t i=0;i<nodes.size();)
            {
                const Node& n=nodes[i];
                ++visited;
                const RayHit r=IntersectLocalRayBox(o,d,n.box.localMin,n.box.localMax);
                if(!r.hit || r.distance>limit) { i=n.end;continue; }
                if(n.end==i+1) hits.push_back(n.id);
                ++i;
            }
            return visited;
        }
        // A bounded walk for per-surface triangles. A truncated set is never
        // treated as a miss. The caller chooses a strict per-ray work budget.
        bool line(const Vector& o,const Vector& d,size_t* out,size_t capacity,size_t& count,size_t& visits) const
        {
            count=0;
            for(size_t i=0;i<nodes.size();)
            {
                if(!visits) return false;
                --visits;
                const Node& n=nodes[i];
                if(!IntersectLocalRayBox(o,d,n.box.localMin,n.box.localMax).hit) { i=n.end;continue; }
                if(n.end==i+1)
                {
                    if(count>=capacity) return false;
                    out[count++]=n.id;
                }
                ++i;
            }
            return true;
        }
        void stackCandidates(const BoxInfo& b,std::vector<size_t>& ids) const
        {
            ids.clear();
            for(size_t i=0;i<nodes.size();)
            {
                const Node& n=nodes[i];
                const Vector& l=n.box.localMin;
                const Vector& h=n.box.localMax;
                if(l.x>b.maxX+2 || h.x+2<b.minX || l.z>b.maxZ+2 || h.z+2<b.minZ ||
                   l.y>b.maxY+8 || h.y<b.maxY-4) { i=n.end;continue; }
                if(n.end==i+1) ids.push_back(n.id);
                ++i;
            }
        }
    };
}
