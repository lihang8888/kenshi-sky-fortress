// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "DeckChildMotion.h"

// Read-only evidence. A Tasker subject identifies a building, not a seat.
// Never infer occupancy or write an AI destination from a spatial match.
namespace DeckInteractionFrame
{
    using MovementControls::Vector;
    using DeckRigid::Transform;
    using DeckChildMotion::UsageNodeState;

    // Only keep values, never native pointers. Match every slot and full
    // handle before reuse, including non-contiguous indices and duplicates.
    template<class Key,class Hash> class OwnerIndex
    {
        typedef std::pair<size_t,Key> Owner;
        std::vector<Owner> order;
        // One-based links, zero ends a chain. Reverse insertion preserves
        // capture order even when multiple facilities share a hash bucket.
        std::vector<size_t> heads,links;
        bool valid;
        size_t bucket(const Key& key) const { return Hash()(key)&(heads.size()-1); }
    public:
        OwnerIndex():valid(false) {}
        void clear() { valid=false;order.clear();heads.clear();links.clear(); }
        bool sync(const std::vector<Owner>& current)
        {
            if(valid && order==current) return false;
            valid=false;
            size_t capacity=8;
            while(capacity<current.size()*2) capacity*=2;
            heads.assign(capacity,0);
            links.resize(current.size());
            order=current;
            for(size_t i=order.size();i>0;--i)
            {
                size_t& head=heads[bucket(order[i-1].second)];
                links[i-1]=head;
                head=i;
            }
            valid=true;
            return true;
        }
        template<class Member,class Steps> void prepare(Member& member,const Steps& steps) const
        {
            if(!valid) return;
            const Key& key=member.interactionSubject;
            for(size_t it=heads[bucket(key)];it;it=links[it-1])
            {
                const Owner& owner=order[it-1];
                if(!(owner.second==key)) continue;
                if(member.approachSeen) { member.approach.prepared=false;return; }
                member.approachSeen=true;
                member.prepareApproach(steps[owner.first]);
            }
        }
    };

    inline Vector point(const UsageNodeState& n)
    { return Vector(n.position[0],n.position[1],n.position[2]); }
    inline double gap(const Vector& a,const Vector& b)
    { const Vector d=a-b;return std::sqrt(d.dot(d)); }

    enum { UNKNOWN=-1, AMBIGUOUS=-2, INVALID=-3 };
    // Diagnostic gates in game units, independent of native usage range.
    inline int nearest(const UsageNodeState* nodes,size_t count,const Vector& goal)
    {
        if(!nodes || !count || count>128 || !goal.finite()) return INVALID;
        double first=DBL_MAX,second=DBL_MAX;
        int slot=UNKNOWN;
        for(size_t i=0;i<count;++i)
        {
            const Vector p=point(nodes[i]);
            if(!p.finite()) return INVALID;
            const double d=gap(p,goal);
            if(d<first) { second=first;first=d;slot=int(i); }
            else if(d<second) second=d;
        }
        if(first>4.0) return UNKNOWN;
        return second-first<0.25?AMBIGUOUS:slot;
    }

    inline int choose(const UsageNodeState* nodes,size_t count,const Vector& task,const Vector& destination)
    {
        const int a=nearest(nodes,count,task),b=nearest(nodes,count,destination);
        if(a==INVALID || b==INVALID) return INVALID;
        if(a>=0 && b>=0 && a!=b) return AMBIGUOUS;
        if(b>=0) return b;
        if(a>=0) return a;
        return (a==AMBIGUOUS || b==AMBIGUOUS)?AMBIGUOUS:UNKNOWN;
    }

    template<class Key> struct Identity
    {
        Key ship,person,building;
        unsigned int voyage,children,nodes,count,slot;
        Identity():voyage(0),children(0),nodes(0),count(0),slot(0) {}
        bool operator==(const Identity& b) const
        {
            return ship==b.ship && person==b.person && building==b.building &&
                voyage==b.voyage && children==b.children && nodes==b.nodes &&
                count==b.count && slot==b.slot;
        }
    };

    struct Measurement
    {
        Vector expected;
        double drift,facilityDrift,relativeDrift,personGap,goalGap,taskGap,pathGap;
        bool continued;
        Measurement():drift(0),facilityDrift(0),relativeDrift(0),personGap(0),goalGap(0),taskGap(0),pathGap(0),continued(false) {}
    };

    // Keep only copied values across committed steps. Reproject the original
    // double-precision anchor once, never rotate yesterday's rounded result.
    template<class Key> class Track
    {
        Identity<Key> id;
        Vector anchor,offset;
        bool live;
    public:
        Track():live(false) {}
        void clear() { live=false; }
        bool project(const Identity<Key>& key,const Transform& frame,Vector& result) const
        {
            if(!live || !(id==key)) return false;
            result=frame.point(anchor);
            return result.finite();
        }
        bool projectPair(const Identity<Key>& key,const Transform& frame,Vector& node,Vector& building) const
        {
            if(!project(key,frame,node)) return false;
            building=frame.point(anchor-offset);
            return building.finite();
        }
        bool sample(const Identity<Key>& key,const Transform& frame,const Vector& node,
                    const Vector& building,const Vector& person,const Vector& task,
                    const Vector& destination,const Vector& path,Measurement& out)
        {
            if(!key.count || key.count>128 || key.slot>=key.count || !node.finite() ||
               !building.finite() || !person.finite() || !task.finite() ||
               !destination.finite() || !path.finite()) { clear();return false; }
            out.continued=project(key,frame,out.expected);
            if(!out.continued)
            {
                id=key;
                const Transform inverse=frame.inverse();
                anchor=inverse.point(node);
                offset=inverse.direction(node-building);
                live=true;
                out.expected=node;
            }
            out.drift=gap(node,out.expected);
            out.facilityDrift=gap(building,frame.point(anchor-offset));
            out.relativeDrift=gap(node-building,frame.direction(offset));
            out.personGap=gap(node,person);
            out.goalGap=gap(node,destination);
            out.taskGap=gap(node,task);
            out.pathGap=gap(node,path);
            if(!_finite(out.drift+out.facilityDrift+out.relativeDrift+out.personGap+out.goalGap+out.taskGap+out.pathGap))
            { clear();return false; }
            return true;
        }
    };
}
