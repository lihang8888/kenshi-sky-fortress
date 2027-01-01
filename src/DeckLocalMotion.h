// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "DeckRigid.h"

namespace DeckLocalMotion
{
    using MovementControls::Vector;
    using DeckRigid::Transform;
    enum Channel { NONE, BUILDING, MARKER, USE_POINT, USE_CENTER, ACTOR, RENDER, GOAL, PATH_GOAL, NATIVE_GOAL, TASK_POINT, NATIVE_EDGE, OCCUPIED_POSE };
    inline bool same(const Vector& a,const Vector& b)
    { return a.x==b.x && a.y==b.y && a.z==b.z; }
    inline Vector rounded(const Vector& v)
    { return Vector(static_cast<float>(v.x),static_cast<float>(v.y),static_cast<float>(v.z)); }
    inline Vector load(const void* p)
    {
        float f[3];std::memcpy(f,p,sizeof(f));
        return Vector(f[0],f[1],f[2]);
    }
    inline void store(void* p,const Vector& v)
    {
        const float f[3]={float(v.x),float(v.y),float(v.z)};
        std::memcpy(p,f,sizeof(f));
    }
    template<class Key> struct Scope
    {
        Key ship;
        unsigned int voyage,children,nodes;
        Scope():ship(),voyage(0),children(0),nodes(0) {}
        bool operator==(const Scope& other) const
        {
            return ship==other.ship && voyage==other.voyage &&
                children==other.children && nodes==other.nodes;
        }
    };

    // Both simulation and renderer project from the same absolute heading.
    // Renderer positions use its floating origin, never the physics origin.
    struct Frame
    {
        Transform toLocal,toWorld;
        Vector origin;
        Frame(const Vector& before,double oldHeading,const Vector& after,double heading,
              const Vector& renderOrigin=Vector())
            :toLocal(before,Vector(),-oldHeading),toWorld(Vector(),after,heading),origin(renderOrigin) {}
    };

    // Ordered flat streams avoid a map lookup per point. A changed order is
    // just a cache miss. Tags are opaque identity values, never dereferenced.
    template<class Key> class Batch
    {
        struct Entry
        {
            Key owner;
            size_t tag;
            Channel channel;
            Vector local,expected;
        };
        std::vector<Entry> last,pending;
        // Normal frames use the ordered fast path. Build this secondary index
        // only if an occupied pose moved to a different slot in the task stream.
        typedef std::pair<size_t,size_t> PoseSlot;
        std::vector<PoseSlot> occupied;
        bool indexed;
        size_t previousPose(size_t tag)
        {
            if(!indexed)
            {
                occupied.clear();
                for(size_t j=0;j<last.size();++j)
                    if(last[j].channel==OCCUPIED_POSE) occupied.push_back(PoseSlot(last[j].tag,j));
                std::sort(occupied.begin(),occupied.end());
                indexed=true;
            }
            const size_t i=std::lower_bound(occupied.begin(),occupied.end(),PoseSlot(tag,0))-occupied.begin();
            if(i>=occupied.size() || occupied[i].first!=tag ||
                (i+1<occupied.size() && occupied[i+1].first==tag)) return last.size();
            return occupied[i].second;
        }
        Scope<Key> previous,next;
        Vector end,lastOrigin;
        bool ready,reuse;
        double endHeading;
    public:
        unsigned int reused,rebased,bypassed;
        Batch():indexed(false),ready(false),reuse(false),endHeading(0),reused(0),rebased(0),bypassed(0) {}
        void clear() { last.clear();pending.clear();occupied.clear();indexed=ready=reuse=false; }
        void begin(const Scope<Key>& scope,const Frame& frame)
        {
            pending.clear();indexed=false;
            reused=rebased=bypassed=0;
            next=scope;
            reuse=ready && previous==scope && same(end,frame.toLocal.before) &&
                same(lastOrigin,frame.origin) && fabs(endHeading+frame.toLocal.angle)<1e-6;
        }
        // A native edit wins, even a one-float change. Limit corrections to
        // sub-skin rounding error and never stabilize far-origin assets.
        Vector add(const Frame& frame,const Key& key,size_t tag,Channel channel,
                   const Vector& observed,const Vector& ordinary,bool allowReuse=true)
        {
            const size_t i=pending.size();
            const Vector world=observed+frame.origin;
            const Vector rel=world-frame.toLocal.before;
            // Reuse only a previously validated, exact native readback. The
            // bounded squared distances also reject NaN and infinite results.
            if(rel.dot(rel)<=2500.0*2500.0)
            {
                size_t slot=i;
                if(channel==OCCUPIED_POSE && reuse && allowReuse &&
                    (i>=last.size() || last[i].channel!=channel || last[i].tag!=tag))
                    slot=previousPose(tag);
                const bool cached=reuse && allowReuse && slot<last.size() && last[slot].channel==channel &&
                    last[slot].tag==tag && last[slot].owner==key && same(observed,last[slot].expected);
                const Vector local=cached?last[slot].local:frame.toLocal.point(world);
                const Vector p=frame.toWorld.point(local)-frame.origin;
                const Vector correction=p-ordinary;
                if(correction.dot(correction)<=0.02*0.02)
                {
                    if(cached) { pending.push_back(last[slot]);++reused; }
                    else
                    {
                        Entry e;e.owner=key;e.tag=tag;e.channel=channel;e.local=local;
                        pending.push_back(e);++rebased;
                    }
                    pending.back().expected=(channel==NATIVE_GOAL || channel==NATIVE_EDGE)?rounded(p*0.1)*10.0:rounded(p);
                    return p;
                }
            }
            Entry skipped;skipped.owner=key;skipped.tag=tag;skipped.channel=NONE;skipped.expected=ordinary;
            ++bypassed;pending.push_back(skipped);
            return ordinary;
        }
        const Vector& output(size_t i) const { return pending[i].expected; }
        size_t size() const { return pending.size(); }
        void invalidateLast()
        {
            if(!pending.empty()) pending.back().channel=NONE;
        }
        // Only after successful writes. On rollback the next begin() drops
        // the pending stream and the last good frame remains intact.
        void publish(const Frame& frame)
        {
            last.swap(pending);previous=next;end=frame.toWorld.after;
            endHeading=frame.toWorld.angle;lastOrigin=frame.origin;ready=true;
        }
    };
}
