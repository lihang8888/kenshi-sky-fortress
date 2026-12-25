// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "DeckGroundCoherence.h"
#include "DeckRigid.h"

// The canvas is only a detector. It is never a floor, collider or navmesh.
namespace DeckEnvelope
{
    using MovementControls::Vector;

    // build_sky_hull_mesh.py::sack: 19 sections and 40 vertices per ring.
    // Interpolate the section scale and the chords of the upper half-ring.
    inline bool roof(const Vector& local,double& top)
    {
        if(!local.finite()) return false;
        const double dx=fabs(fabs(local.x)-677.0);
        if(dx>117 || local.z< -712 || local.z>720) return false;
        static const double sections[][2]={
            {-712,.095},{-690,.30},{-650,.48},{-588,.654},{-510,.80},
            {-414,.898},{-306,.957},{-186,.989},{-64,1},{64,1},{186,.996},
            {306,.978},{414,.94},{510,.868},{588,.761},{650,.616},
            {690,.432},{714,.20},{720,.105}
        };
        size_t j=1;
        while(j+1<sizeof(sections)/sizeof(sections[0]) && local.z>sections[j][0]) ++j;
        const double* a=sections[j-1];const double* b=sections[j];
        const double scale=a[1]+(b[1]-a[1])*(local.z-a[0])/(b[0]-a[0]);
        if(dx>117*scale) return false;
        static const double arc[]={0,.156434465,.309016994,.453990500,.587785252,
            .707106781,.809016994,.891006524,.951056516,.987688341,1};
        const double x=dx/(117*scale);
        int i=1;
        while(i<10 && x>arc[i]) ++i;
        const double t=(x-arc[i-1])/(arc[i]-arc[i-1]);
        top=-24+106*scale*(arc[11-i]+t*(arc[10-i]-arc[11-i]));
        return true;
    }

    // One per live private-deck context. No SDK pointers or saved face keys.
    struct Anchor
    {
        Vector local;
        unsigned int stamp,epoch,group;
        unsigned long long layout;
        int layer;
        bool sampled;
        Anchor():stamp(0),epoch(0),group(0),layout(0),layer(-1),sampled(false) {}
        void clear() { layer=-1; }
        bool current(unsigned int now,unsigned int generation,unsigned long long fingerprint) const
        {
            return layer>=0 && layer<=3 && unsigned(now-stamp)<=1250 &&
                generation==epoch && fingerprint==layout;
        }
        bool withinReach(const Vector& h) const
        {
            const Vector d=h-local;
            return h.finite() && local.finite() && local.x*h.x>0 &&
                fabs(d.y)<=20 && d.x*d.x+d.z*d.z<=48*48;
        }
        bool crossed(const Vector& feet,const Vector& h,bool sealed) const
        {
            double cap=0;
            if(layer<0 || !DeckGroundCoherence::EdgeDrop(feet,h,sealed) ||
               !withinReach(h) || !roof(h,cap)) return false;
            // A building can be partially embedded in the skin. Require
            // both an implausible split and a drop below this exact section.
            const Vector delta=h-local;
            const double dxz=delta.x*delta.x+delta.z*delta.z;
            // Reject a different storey directly above or below the old
            // point, while allowing a nearby stair transition.
            return h.y>=-50 && h.y<=380 && feet.y<h.y-48 && feet.y<cap-12 &&
                (fabs(delta.y)<=3 || dxz>=.49*delta.y*delta.y);
        }
    };

    // One committed ship step, in its final world pose. The next attempt
    // can roll back repeatedly without replacing this witness. A hold does
    // not grant support and only a fresh split can authorize a landing.
    struct FlightFooting
    {
        Vector point;
        unsigned int step,stamp,epoch;
        unsigned long long layout;
        int layer;
        bool retry,held;
        FlightFooting():step(0),stamp(0),epoch(0),layout(0),layer(-1),retry(false),held(false) {}
        void clear() { layer=-1;retry=held=false; }
        void publish(const Vector& p,int floor,unsigned int shift,unsigned int now,
                     unsigned int generation,unsigned long long fingerprint)
        {
            clear();
            if(!p.finite() || floor<0 || floor>3) return;
            point=p;layer=floor;step=shift;stamp=now;epoch=generation;layout=fingerprint;
        }
        bool recentXZ(const Vector& p,unsigned int shift,unsigned int now) const
        {
            if(layer<0 || step!=shift || unsigned(now-stamp)>1250 || !p.finite()) return false;
            const Vector d=p-point;
            return d.x*d.x+d.z*d.z<=48*48;
        }
        bool protect(const Vector& feet,const Vector& h,const Vector& pivot,bool sealed,
                     bool aboard,unsigned int shift,unsigned int now)
        {
            if(!sealed) { clear();return false; }
            if(!feet.finite() || !pivot.finite() || !(feet.y<pivot.y-60)) return false;
            // A failed retry can outlive both the face and the high Havok
            // sample. Retain membership, never lift from two ground samples.
            if((retry && recentXZ(feet,shift,now)) ||
               (Split(feet,h,pivot) && (aboard || recentXZ(h,shift,now)))) held=true;
            return held;
        }
        static bool Split(const Vector& feet,const Vector& h,const Vector& pivot)
        {
            return DeckGroundCoherence::SplitAboveHull(feet,h,pivot,true) && h.y-feet.y>48;
        }
        bool candidate(const Vector& feet,const Vector& h,const Vector& pivot,bool sealed,
                       unsigned int shift,unsigned int now,unsigned int generation,
                       unsigned long long fingerprint) const
        {
            if(!sealed || epoch!=generation || layout!=fingerprint ||
               !recentXZ(h,shift,now) || !Split(feet,h,pivot)) return false;
            const Vector d=h-point;
            return fabs(d.y)<=20 && (fabs(d.y)<=3 || d.x*d.x+d.z*d.z>=.49*d.y*d.y);
        }
    };

    // Source evidence for a split at a navmesh lip. The landing is still
    // validated separately using its live owner, group and full footprint.
    inline bool NearSource(const Vector& h,const Vector& nav)
    {
        const Vector d=nav-h;
        return h.finite() && nav.finite() && d.x*d.x+d.z*d.z<=9 && fabs(d.y)<=2.0;
    }
    inline bool RecentFloor(const Anchor& a,const Vector& local,unsigned int now)
    {
        const Vector d=local-a.local;
        return a.layer>=0 && unsigned(now-a.stamp)<=350 && local.finite() && a.local.finite() &&
            d.x*d.x+d.z*d.z<=12*12 && fabs(d.y)<=2.0;
    }

    // Always derive the footprint axes from the ship, including after yaw.
    // Each support query must identify the same registered building and group.
    template<class Surface>
    bool verify(Surface& surface,const DeckRigid::Transform& ship,const Vector& feet,
                double radius,Vector& point,unsigned int& face)
    {
        if(!feet.finite() || !(radius>=4 && radius<=8)) return false;
        Vector nav;unsigned int key=~0U;
        if(!surface.project(feet,1,nav,key) || key==~0U || !nav.finite()) return false;
        const Vector error=feet-nav;
        if(fabs(error.y)>2 || error.x*error.x+error.z*error.z>.0625) return false;
        const Vector p(feet.x,nav.y,feet.z);
        if(!DeckGroundCoherence::Footprint(surface,p,ship.direction(Vector(radius,0,0)),
            ship.direction(Vector(0,0,radius)))) return false;
        point=p;face=key;return true;
    }
}
