// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "DeckOrientation.h"

namespace DeckBodyFrame
{
    // The CPU-side vessel orientation is integrated in double. Only the
    // rounded projection enters the engine. Never infer sign from atan2
    // across the +/-pi seam. Native edits reset the heading reference.
    template<class Key> class Heading
    {
        struct State
        {
            Key ship;
            unsigned int voyage;
            double base[4],angle;
            float expected[4];
            State():ship(),voyage(0),angle(0)
            { std::memset(base,0,sizeof(base));std::memset(expected,0,sizeof(expected)); }
        } last,next;
        bool ready,staged;
    public:
        bool reused;
        Heading():ready(false),staged(false),reused(false) {}
        void clear() { ready=staged=reused=false; }
        bool stage(const Key& ship,unsigned int voyage,const float* q,double requested,double& effective)
        {
            staged=false;reused=false;effective=requested;
            if(!_finite(requested) || fabs(requested)>.1) return false;
            double norm=0;
            for(int i=0;i<4;++i) norm+=double(q[i])*q[i];
            if(!(fabs(norm-1)<1e-5)) return false;
            reused=ready && last.ship==ship && last.voyage==voyage && !std::memcmp(q,last.expected,16);
            if(reused) next=last;
            else
            {
                next.ship=ship;next.voyage=voyage;next.angle=0;
                for(int i=0;i<4;++i) next.base[i]=double(q[i])/sqrt(norm);
            }
            if(fabs(requested)<=1e-12)
            {
                std::memcpy(next.expected,q,16);effective=0;staged=true;return true;
            }
            const double period=12.56637061435917295385;
            next.angle+=requested;
            if(fabs(next.angle)>period) next.angle=fmod(next.angle,period);
            DeckOrientation::Turn turn;turn.set(next.angle);
            double out[4],dot=0;
            turn.apply(next.base,out);
            for(int i=0;i<4;++i)
            {
                next.expected[i]=float(out[i]);dot+=double(next.expected[i])*q[i];
            }
            const float* r=next.expected;
            const double y=double(r[2])*q[0]-double(r[0])*q[2]+double(r[1])*q[3]-double(r[3])*q[1];
            const double actual=2*atan2(y,dot);
            if(!(fabs(actual-requested)<1e-6)) return false;
            effective=actual;staged=true;return true;
        }
        const float* output() const { return next.expected; }
        void publish()
        {
            ready=staged;
            if(ready) last=next;
            staged=false;
        }
    };
}
