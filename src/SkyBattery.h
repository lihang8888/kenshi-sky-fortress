// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "VehicleCollision.h"
#include <cmath>
#include <float.h>
#include <string>
namespace SkyBattery
{
    enum { First=8, Count=12, End=First+Count };
    inline bool ball(int slot) { return slot>=First && slot<End; }
    inline bool platform(const std::string& id) { return id=="100120-FloatingBaseMovementLab.mod"; }
    inline bool record(const std::string& id) { return id=="100110-FloatingBaseMovementLab.mod" || platform(id); }
    inline bool floorAt(double x,double z,bool low)
    {
        if(low) return VehicleCollision::OnGunDeck(x,z) ||
            (fabs(x)<=420 && z>=-810 && z<=-646 &&
             !(fabs(x)>=300 && fabs(x)<=370 && z>=-738));
        return fabs(x)<=496 && fabs(z)<=596 &&
            !(z>=SkyGunDeck::BowEntry && fabs(fabs(x)-SkyGunDeck::Offset)<SkyGunDeck::StairHalf);
    }
    inline bool place(double x,double z,double dx,double dz,bool low)
    {
        // Check both the pedestal and the gunner behind it, including corners.
        if(!(fabs(dx*dx+dz*dz-1)<.01)) return false;
        for(int i=0;i<2;++i)
        {
            const double px=x-(i?11.8531*dx+.256218*dz:0.);
            const double pz=z-(i?11.8531*dz-.256218*dx:0.);
            if(!floorAt(px,pz,low)) return false;
            for(int a=-1;a<=1;a+=2) for(int b=-1;b<=1;b+=2)
                if(!floorAt(px+a*4,pz+b*4,low)) return false;
        }
        return true;
    }
    inline bool lowerSaved(const std::string& id,double x,double y,double z)
    { return platform(id) && fabs(y+48)<=6 && floorAt(x,z,true); }
    // Retain old socket identities only for 234 saves and cursor repair.
    const double Floor=16.0, Desk=17.11277, Pivot=-118.0, Drop=Floor-Pivot;
    inline double drop(const std::string& id) { return platform(id)?22.:Drop; }
    // The build UI inspects indoorsOK and isIndoors even on a failed
    // verification. Never short-circuit the native field initialization.
    template<class Preview,class Verify>
    inline bool verifyExterior(Preview* p,Verify verify,bool allowed)
    {
        p->isIndoors=NULL;
        const bool nativeOK=verify(p);
        if(!allowed || !nativeOK || !p->indoorsOK || p->isIndoors)
        {
            // This is an exterior-only item. Do not leave a room reference
            // for the build-window error path on a rejected preview.
            p->isIndoors=NULL;
            p->nodesOk=false;
            return false;
        }
        return true;
    }
    // During setVisualPosition, a non-null snappedTo causes Kenshi to
    // overwrite yaw with the host heading and possibly apply another turn.
    // Keep the exact deck height, but defer the support to verifyMounted.
    template<class Preview>
    inline void beginVisual(Preview* p)
    {
        p->snappedTo=NULL;
        p->isCurrentlySnapped=true;
        p->floorNum=0;
        p->matchSlope=false;
    }
    inline bool cursorPoint(const MovementControls::Vector& origin,const MovementControls::Vector& dir,
                            double height,const MovementControls::Vector& previous,MovementControls::Vector& point)
    {
        if(!origin.finite() || !dir.finite() || !_finite(height) || dir.y>=-1e-4) return false;
        const double t=(height-origin.y)/dir.y;
        if(!(t>0 && t<5000)) return false;
        const MovementControls::Vector target(origin.x+t*dir.x,height,origin.z+t*dir.z);
        if(!target.finite()) return false;
        const MovementControls::Vector diff=target-previous;
        // Ignore sub-millimetre ray noise and float rounding at large
        // coordinates. Compare to the displayed point, never a moving average.
        point=previous.finite() && previous.y==height && diff.dot(diff)<.04*.04 ? previous : target;
        return true;
    }
    // PreviewBuilding_Snapping has its own collision callback. Supply its
    // support pointer before the native footprint and material checks.
    template<class Preview,class Host>
    inline void support(Preview* p,Host* host)
    {
        p->snappedTo=host;
        p->isCurrentlySnapped=host!=NULL;
        if(host) p->floorNum=0;
    }
    template<class Preview,class Verify,class Host>
    inline bool verifyMounted(Preview* p,Verify verify,Host* host,bool allowed)
    {
        support(p,allowed?host:static_cast<Host*>(NULL));
        const bool checked=verifyExterior(p,verify,allowed && host!=NULL);
        // placementVerification_recurse returns the vertical clearance flag.
        // Actual red previews can still return true with collisionOK=false.
        if(!checked || !p->collisionOK || !p->isCurrentlySnapped || p->snappedTo!=host)
        {
            support(p,static_cast<Host*>(NULL));
            return false;
        }
        return true;
    }
    struct Mount
    {
        double x,z,dx,dz;
        explicit Mount(int slot)
        {
            const int n=slot-First;
            if(n<8)
            {
                const double row[4]={-355,-130,130,355};
                x=row[n&3];dx=0;dz=n<4?1:-1;z=470*dz;
            }
            else
            {
                dx=n<10?-1:1;dz=0;x=385*dx;z=(n&1)?-180:180;
            }
        }
    };
    inline int find(double x,double y,double z)
    {
        if(!(fabs(y-Desk)<=.5)) return -1;
        for(int i=First;i<End;++i)
        {
            const Mount m(i);
            const double a=x-m.x,b=y-Desk,c=z-m.z;
            if(a*a+b*b+c*c<=.25) return i;
        }
        return -1;
    }
    // Input is the world displacement from the level, under-deck pivot.
    // Never promote a target rejected by the original game.
    inline bool below(double x,double y,double z,bool autoPick)
    {
        const double d2=x*x+y*y+z*z;
        // The outer envelopes dip below this pivot. Keep the line of aim
        // at least eight degrees down without atan or a per-frame mesh query.
        const double slope=0.140540834702391; // tan(8 degrees)
        return _finite(d2) && y<(autoPick?-16.0:0.0) && d2>16.8*16.8 &&
            y*y>=(x*x+z*z)*slope*slope;
    }
    // gunPart is the last rotating entity, which may be the Z-axis rotor.
    // Match the two target-driven joints independent of loading order.
    template<class Parts,class Joint>
    inline bool findJoints(Parts& parts,int targetMode,Joint*& yaw,Joint*& pitch)
    {
        yaw=pitch=NULL;
        const unsigned int n=static_cast<unsigned int>(parts.size());
        if(n>64) return false;
        for(unsigned int i=0;i<n;++i)
        {
            if(!parts[i] || !parts[i]->isRotatingEnt()) continue;
            Joint* j=static_cast<Joint*>(parts[i]);
            if(j->rotationFunction!=targetMode) continue;
            if(fabs(j->rotAxis.y)>.99 && !yaw) yaw=j;
            else if(fabs(j->rotAxis.x)>.99 && !pitch) pitch=j;
            else return false;
        }
        return yaw && pitch;
    }
    struct Turn
    {
        double yaw,pitch,remaining;
    };
    // Both pivots are concentric. Limit the angular change of the barrel
    // itself; yaw becomes poorly conditioned close to straight down.
    inline bool track(const MovementControls::Vector& bearing,const MovementControls::Vector& forward,
                      const MovementControls::Vector& to,double nativeStep,Turn& result)
    {
        using MovementControls::Vector;
        if(!bearing.finite() || !forward.finite() || !to.finite() ||
           !_finite(nativeStep) || nativeStep<=0 || !below(to.x,to.y,to.z,false)) return false;
        const double f2=forward.dot(forward);
        if(fabs(f2-1)>.01 || fabs(bearing.x*bearing.x+bearing.z*bearing.z-1)>.01) return false;
        const Vector f=forward*(1/sqrt(f2)),target=to*(1/sqrt(to.dot(to)));
        const double dot=f.dot(target);
        const Vector tangent=target-f*dot;
        const double len=sqrt(tangent.dot(tangent)),angle=atan2(len,dot);
        // Only assist steep dives, with a continuous ramp from 60 to 90 degrees.
        const double steep=(std::max)(0.,(-target.y-.866025403784439)/.133974596215561);
        const double step=nativeStep*(1.+.25*steep);
        Vector next=target;
        if(angle>step)
        {
            Vector u=tangent;
            if(len<1e-8)
            {
                u=Vector(0,-1,0)+f*f.y;
                if(u.dot(u)<1e-12) u=bearing;
            }
            next=f*cos(step)+u*(sin(step)/sqrt(u.dot(u)));
        }
        const double flat=sqrt(next.x*next.x+next.z*next.z);
        const bool reverse=next.x*bearing.x+next.z*bearing.z<0;
        result.yaw=flat<1e-7?atan2(bearing.x,bearing.z):
            (reverse?atan2(-next.x,-next.z):atan2(next.x,next.z));
        result.pitch=atan2(-next.y,reverse?-flat:flat);
        result.remaining=(std::max)(0.,angle-step)*57.29577951308232;
        return _finite(result.pitch) && _finite(result.yaw) && _finite(result.remaining);
    }
    inline float score(float nativeScore,double x,double y,double z)
    {
        // Native rear candidates receive 0.1 instead of 1. A full traverse
        // mount has no preferred forward sector. Preserve all hard rejections.
        return nativeScore>0 && _finite(nativeScore) && below(x,y,z,true)?1.0f:0.0f;
    }
}
