// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "DeckSurface.h"

// The layout stays still for a voyage. Coordinates are distances from the
// vessel pivot along the axes at capture. No actor or SDK resources owned.
namespace DeckQueryWorld
{
    using MovementControls::Vector;
    using DeckSurface::Surface;
    using DeckSurface::RayHit;
    typedef DeckFlightDeferral::PickBox Box;
    struct Fixtures
    {
        DeckFlightDeferral::FacilityIndex index;
        std::vector<Surface> surfaces;
        size_t cursor;
        unsigned int pass,samples,directHits,replays;
        // At most one outstanding comparison per captured shape. Reuse is
        // still forbidden while due, even if this queue cannot be serviced.
        struct Review
        {
            Vector start,d;
            unsigned int serial;
            bool queued;
            Review():queued(false) {}
        };
        std::vector<Review> reviews;
        std::vector<size_t> queue;
        size_t head,waiting;
        enum { ROUNDS=16 };
        Fixtures():cursor(0),pass(0),samples(0),directHits(0),replays(0),head(0),waiting(0) {}
        void clear()
        {
            index.clear();surfaces.clear();reviews.clear();queue.clear();
            head=waiting=cursor=pass=samples=directHits=replays=0;
        }
        void begin(const std::vector<Box>& boxes,const Vector& pivot)
        {
            clear();
            std::vector<Box> local;local.reserve(boxes.size());
            for(size_t i=0;i<boxes.size();++i)
                local.push_back(Box(boxes[i].localMin-pivot,boxes[i].localMax-pivot));
            index.build(local);
            surfaces.resize(boxes.size());reviews.resize(boxes.size());queue.resize(boxes.size());
        }
        bool pending() const { return waiting || (!surfaces.empty() && pass<ROUNDS); }
        void schedule(size_t id,const Vector& start,const Vector& d)
        {
            if(id>=reviews.size() || id>=surfaces.size()) return;
            const Surface& s=surfaces[id];
            if(s.remainingUses()>2 || !s.trusted() || !(s.primitive() || s.indexedHull()) ||
               !start.finite() || !d.finite() || !(fabs(d.dot(d)-1)<1e-5)) return;
            Review& r=reviews[id];
            if(!r.queued)
            {
                if(waiting>=queue.size()) return;
                queue[(head+waiting)%queue.size()]=id;
                ++waiting;r.queued=true;
            }
            r.serial=s.serial();
            r.start=start;r.d=d;
        }
        bool take(size_t& id,Vector& start,Vector& d)
        {
            if(!waiting) return false;
            id=queue[head];head=(head+1)%queue.size();--waiting;
            Review& r=reviews[id];r.queued=false;
            const Surface& s=surfaces[id];
            if(s.remainingUses()>2 || !s.trusted() || r.serial!=s.serial()) return false;
            start=r.start;d=r.d;return true;
        }
        // Round-robin so a complex prop cannot starve the others. No command,
        // cursor, or native result cache is changed by a calibration ray.
        bool next(size_t& id,Vector& start,Vector& d)
        {
            if(surfaces.empty() || pass>=ROUNDS) return false;
            id=cursor;const unsigned int k=pass;
            if(++cursor==surfaces.size()) { ++pass;cursor=0; }
            const Surface& s=surfaces[id];
            if(!s.ready() || (s.trusted() && (!s.indexedHull() || s.direct() || s.badNormals))) return false;
            if(s.primitive())
            {
                const int i=k%3,j=(i+1)%3;
                const double u=(k%2)?.28:-.28;
                const Vector extent=s.kind==Surface::BOX?s.half:Vector(s.half.x,s.half.y+s.half.x,s.half.x);
                const double e[]={extent.x,extent.y,extent.z};
                d=s.axes[i]*((k/3)%2?1.0:-1.0);
                start=s.center-d*(e[i]+2)+s.axes[j]*(e[j]*u);
            }
            else if(s.indexedHull())
            {
                const DeckSurface::Triangle& t=s.faces[(k*s.faces.size()/ROUNDS+k)%s.faces.size()];
                const Vector n=DeckSurface::cross(t.u,t.v);
                const double len=sqrt(n.dot(n));
                if(!(len>.01)) return false;
                d=n*(-1/len);start=t.a+(t.u+t.v)*(1./3.)-d*2;
            }
            else return false;
            return start.finite() && d.finite() && fabs(d.dot(d)-1)<1e-5;
        }
        static bool sample(const Surface& s,const Vector& start,const Vector& d,RayHit& hit,
                           bool& inside,DeckSurface::Detail& detail,bool replay=false)
        {
            if(s.primitive()) hit=s.cast(start,d,inside);
            else
            {
                size_t budget=128,visits=512;
                if(!s.indexedCast(start,d,hit,inside,detail,budget,visits)) return false;
            }
            return replay || (hit.hit && inside);
        }
    };
}
