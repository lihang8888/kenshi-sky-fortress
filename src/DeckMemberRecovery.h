// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "DeckCharacterPolicy.h"
#include "DeckCrewFrame.h"

namespace DeckMemberRecovery
{
    using MovementControls::Vector;
    // An observation is only valid in one committed pose. No drive command
    // or actor pointer is saved here. Never start a new voyage from a retry.
    struct Window
    {
        unsigned int voyage,step,memberStep,epoch,stamp;
        unsigned long long layout;
        Window():voyage(0),step(0),memberStep(0),epoch(0),stamp(0),layout(0) {}
        bool current(unsigned int trip,unsigned int shift,unsigned int memberShift,
                     unsigned int generation,unsigned long long mesh,unsigned int now) const
        {
            return voyage==trip && step==shift && memberStep==memberShift &&
                epoch==generation && layout==mesh && unsigned(now-stamp)<=1500;
        }
    };

    // AI callbacks publish value evidence only, under the shared deck lock.
    // Neither cached rejections nor path-existence probes constitute evidence.
    struct RouteIsland
    {
        unsigned int face,stamp,lastAttempt;
        unsigned long long layout;
        Vector local;
        bool pending,cooling;
        RouteIsland():face(~0U),stamp(0),lastAttempt(0),layout(0),pending(false),cooling(false) {}
        void cancel() { face=~0U;pending=false; }
        bool matches(unsigned int key,const Vector& p,unsigned long long mesh,unsigned int now) const
        {
            const Vector d=local-p;
            return key!=~0U && key==face && mesh==layout && unsigned(now-stamp)<=750 &&
                p.finite() && fabs(d.y)<=2 && d.x*d.x+d.z*d.z<=12*12;
        }
        bool reject(unsigned int key,int component,int goal,int primary,
                    const Vector& p,unsigned long long mesh,unsigned int now)
        {
            if(key==~0U || primary<0 || component<0 || component==primary || goal!=primary ||
               !p.finite() || (cooling && unsigned(now-lastAttempt)<2000))
            { cancel();return false; }
            cooling=false;
            const bool repeated=matches(key,p,mesh,now);
            if(!repeated || !pending) { face=key;local=p;stamp=now;layout=mesh; }
            pending=repeated;
            return pending;
        }
        void consume(unsigned int now) { cancel();cooling=true;lastAttempt=now; }
    };

    inline bool isolated(bool stale,int component,int primary,bool nearPrimary)
    {
        return !stale && primary>=0 && component>=0 && component!=primary && !nearPrimary;
    }

    inline bool sameFloor(bool isHost,bool liveChild,bool hostOnly,double normalY,
                          bool lateral,bool sourceMatches,double sourceGap)
    {
        return (isHost || (!hostOnly && liveChild)) && normalY>=.95 && normalY<=1.001 &&
               (!lateral || (sourceMatches && fabs(sourceGap)<=20));
    }

    inline bool sameColumn(const Vector& feet,const Vector& actor)
    {
        const Vector d=feet-actor;
        return feet.finite() && actor.finite() && fabs(d.y)<=20 && d.x*d.x+d.z*d.z<=1;
    }

    inline bool landing(const Vector& from,const Vector& p,bool island,bool wide=false)
    {
        const Vector d=p-from;
        // An invalid face alone can only be rebound at the existing feet.
        return from.finite() && p.finite() && fabs(d.y)<=2 &&
            d.x*d.x+d.z*d.z<=(island?(wide?72.*72.:48.*48.):.25*.25);
    }

    // Only search the current layer. Check centre and rim on BOTH the
    // primary component and the same physical floor. Never accept a wall.
    template<class Surface>
    bool verify(Surface& surface,const Vector& from,const Vector& query,double radius,
                bool island,Vector& out,unsigned int& face,bool wide=false)
    {
        if(!(radius>=4 && radius<=8) || !landing(from,query,island,wide)) return false;
        const Vector offsets[]={Vector(),Vector(radius,0,0),Vector(-radius,0,0),
                                Vector(0,0,radius),Vector(0,0,-radius)};
        Vector centre;
        unsigned int key=~0U;
        for(int i=0;i<5;++i)
        {
            const Vector q=i?centre+offsets[i]:query;
            Vector nav;unsigned int k=~0U;
            if(!surface.project(q,2,nav,k) || k==~0U ||
               !DeckCrewFrame::nearSurface(q,nav,1.5) || !surface.supported(nav,i)) return false;
            if(!i)
            {
                if(!landing(from,nav,island,wide) || !surface.clear(nav,radius)) return false;
                centre=nav;key=k;
            }
        }
        out=centre;face=key;return true;
    }

    template<class Surface>
    bool continuousFloor(Surface& deck,const Vector& origin,const Vector& dest)
    {
        if(!landing(origin,dest,true,true)) return false;
        const Vector delta=dest-origin;
        for(int i=1;i<12;++i)
            if(!deck.supported(origin+delta*(i/12.),1)) return false;
        return true;
    }

    template<class Surface>
    bool find(Surface& surface,const Vector& from,double radius,bool island,Vector& out,unsigned int& face,
              bool wide=false,bool dense=false)
    {
        if(verify(surface,from,from,radius,island,out,face)) return true;
        if(!island) return false;
        const double radii[]={5.5,10,16,26,38,46,56,64,71};
        // Only the exposed hull can use the outer rings, with additional
        // physical samples between the stranded actor and the destination.
        const int counts[]={8,8,8,16,24,32,32,40,40};
        for(int r=0;r<(wide?9:6);++r)
        {
            // Keep the eight cheap directions first. Fill each angular gap
            // only on a route island, never on a normal flight rollback.
            const int n=dense?counts[r]:8;
            for(int k=0;k<n;++k)
            {
                const int slot=(k%8)*(n/8)+k/8;
                const double t=slot*(6.283185307179586/n);
                const Vector q=from+Vector(cos(t)*radii[r],0,sin(t)*radii[r]);
                if(verify(surface,from,q,radius,true,out,face,wide)) return true;
            }
        }
        return false;
    }
}
