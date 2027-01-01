// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "DeckLocalMotion.h"
#include <cstring>
#include <vector>

namespace DeckOrientation
{
    using DeckLocalMotion::Frame;
    enum Kind { BUILDING, USAGE, MOUNT, RENDER };
    struct Turn
    {
        double c,s;
        void set(double a) { c=cos(.5*a);s=sin(.5*a); }
        void apply(const double* q,double* out) const
        {
            out[0]=c*q[0]-s*q[2];out[1]=c*q[1]+s*q[3];
            out[2]=c*q[2]+s*q[0];out[3]=c*q[3]-s*q[1];
        }
    };
    // Adjacent usage bases usually share the same original heading. The
    // exact angle is the entire key. Never quantize a small turn.
    struct BasisRotation
    {
        DeckRigid::Transform cached;
        const DeckRigid::Transform& get(double angle)
        {
            if(cached.angle!=angle)
                cached=DeckRigid::Transform(MovementControls::Vector(),MovementControls::Vector(),angle);
            return cached;
        }
    };
    struct Result
    {
        float q[4];
        DeckRigid::Matrix axes;
        bool valid,hasAxes;
        Result():valid(false),hasAxes(false) { std::memset(q,0,16);std::memset(axes.value,0,36); }
    };
    // Separate streams for simulation and Ogre. Tags are never dereferenced.
    // A changed native rotation or OBB invalidates the pair, including changes
    // while going straight. Failed commits leave the last good stream intact.
    template<class Key> class Batch
    {
        struct Entry
        {
            Key owner;
            size_t tag;
            Kind kind;
            double local[4];
            DeckRigid::Matrix basis;
            double initialHeading;
            Result wrote;
            Entry():owner(),tag(0),kind(BUILDING),initialHeading(0) { std::memset(local,0,sizeof(local));std::memset(basis.value,0,36); }
        };
        std::vector<Entry> last,pending;
        BasisRotation basisRotation;
        DeckLocalMotion::Scope<Key> previous,next;
        bool ready,reuse;
        double end,start,heading;
        Turn from,to,delta;
    public:
        unsigned int reused,rebased,bypassed;
        Batch():ready(false),reuse(false),end(0),reused(0),rebased(0),bypassed(0) {}
        void clear() { last.clear();pending.clear();ready=reuse=false; }
        void begin(const DeckLocalMotion::Scope<Key>& scope,const Frame& f,double angle,size_t count)
        {
            pending.clear();pending.reserve(count);next=scope;
            reused=rebased=bypassed=0;
            start=-f.toLocal.angle;heading=f.toWorld.angle;
            reuse=ready && previous==scope && fabs(end-start)<1e-6;
            from.set(-start);to.set(heading);delta.set(angle);
        }
        size_t size() const { return pending.size(); }
        const Result& output(size_t i) const { return pending[i].wrote; }
        const Result& add(const Key& owner,size_t tag,Kind kind,const float* q,const void* axes=NULL)
        {
            const size_t i=pending.size();
            pending.push_back(Entry());Entry& e=pending.back();
            e.owner=owner;e.tag=tag;e.kind=kind;
            const Entry* p=(reuse && i<last.size())?&last[i]:NULL;
            Result& r=e.wrote;
            double raw[4],len=0;
            for(int j=0;j<4;++j) { raw[j]=q[j];len+=raw[j]*raw[j]; }
            if(!(fabs(len-1)<.01)) { ++bypassed;return r; }
            DeckRigid::Matrix m;
            if(axes) { std::memcpy(m.value,axes,36);r.hasAxes=m.valid(); }
            const bool cached=p && p->kind==kind && p->tag==tag && p->owner==owner && p->wrote.valid &&
                !std::memcmp(p->wrote.q,q,16) && p->wrote.hasAxes==r.hasAxes &&
                (!r.hasAxes || !std::memcmp(p->wrote.axes.value,axes,36));
            if(cached) std::memcpy(e.local,p->local,sizeof(e.local));
            else
            {
                const double inv=1/sqrt(len);
                for(int j=0;j<4;++j) raw[j]*=inv;
                from.apply(raw,e.local);
            }
            double ordinary[4],projected[4],dot=0,err=0;
            delta.apply(raw,ordinary);to.apply(e.local,projected);
            // Heading wraps at +/-pi. Keep the same quaternion hemisphere as
            // the game's incremental turn, even for a negative input sign.
            for(int j=0;j<4;++j) dot+=ordinary[j]*projected[j];
            for(int j=0;j<4;++j)
            {
                const double v=dot<0?-projected[j]:projected[j];
                const double diff=v-ordinary[j];err+=diff*diff;r.q[j]=float(v);
            }
            if(!(err<1e-10)) { ++bypassed;return r; }
            if(r.hasAxes)
            {
                e.basis=cached?p->basis:m;e.initialHeading=cached?p->initialHeading:start;
                r.axes=e.basis.rotated(basisRotation.get(heading-e.initialHeading));
                if(!r.axes.valid()) { ++bypassed;return r; }
            }
            r.valid=true;
            if(cached) ++reused;else ++rebased;
            return r;
        }
        void publish()
        { last.swap(pending);previous=next;end=heading;ready=true; }
    };

    // The source token is checked by the caller. The actor array is indexed
    // independently of the building array, which can change on streaming.
    template<class Key> class RigidBatch
    {
        struct Entry
        {
            Key owner;
            size_t tag;
            DeckRigid::Matrix base,expected;
            double heading;
            bool valid;
            Entry():owner(),tag(0),heading(0),valid(false) { std::memset(base.value,0,36);std::memset(expected.value,0,36); }
        };
        std::vector<Entry> last,pending;
        BasisRotation basisRotation;
        DeckLocalMotion::Scope<Key> previous,next;
        bool ready,reuse;
        double start,heading,end;
    public:
        unsigned int reused,rebased,rejected;
        RigidBatch():ready(false),reuse(false),end(0),reused(0),rebased(0),rejected(0) {}
        void clear() { last.clear();pending.clear();ready=reuse=false; }
        void begin(const DeckLocalMotion::Scope<Key>& scope,const Frame& frame,bool sameSource,size_t count)
        {
            next=scope;start=-frame.toLocal.angle;heading=frame.toWorld.angle;
            reused=rebased=rejected=0;
            reuse=ready && sameSource && previous==scope && fabs(end-start)<1e-6;
            pending.clear();pending.resize(count);
        }
        bool project(size_t index,const Key& owner,size_t tag,const DeckRigid::Matrix& observed,
            const DeckRigid::Transform& delta,DeckRigid::Matrix& target)
        {
            if(index>=pending.size()) return false;
            Entry& e=pending[index];
            const Entry* p=(reuse && index<last.size())?&last[index]:NULL;
            const bool cached=p && p->valid && p->tag==tag && p->owner==owner &&
                !std::memcmp(observed.value,p->expected.value,36);
            e.owner=owner;e.tag=tag;
            e.base=cached?p->base:observed;e.heading=cached?p->heading:start;
            e.expected=e.base.rotated(basisRotation.get(heading-e.heading));
            const DeckRigid::Matrix ordinary=observed.rotated(delta);
            double d2=0;
            for(unsigned int j=0;j<9;++j)
            {
                const double d=double(e.expected.value[j])-ordinary.value[j];d2+=d*d;
            }
            // At the supported maximum lever arm of 2500 the change is
            // bounded by 0.005 world units. Remote pivots keep native motion.
            if(!(d2<=4e-12) || !e.expected.valid()) { ++rejected;return false; }
            target=e.expected;e.valid=true;
            if(cached) ++reused;else ++rebased;
            return true;
        }
        void publish() { last.swap(pending);previous=next;end=heading;ready=true; }
    };
}
