// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "VehicleCollision.h"
#include <vector>
namespace VehicleAltitude
{
    using MovementControls::Vector;
    const unsigned int PER_FRAME=9;
    const double UNITS_PER_METER=10.0;
    const double SKY_BELLY_OFFSET=-132.0; // SkyFortressHull/FBSkyEnvelope bottom Y relative to rootY
    inline double ToMeters(double worldUnits) { return worldUnits/UNITS_PER_METER; }
    inline double FromMeters(double meters) { return meters*UNITS_PER_METER; }
    const double TAKEOFF_GAP=30,DOCK_GAP=1.5,LANDING_RELIEF=5,HULL_TAKEOFF_GAP=15.0;
    // The armoured belly ends at -82. Keep a short piston stroke even
    // at the highest contact. Feet sample independent terrain elevations.
    inline double SkyMoorRoot(double minimumSlabRoot) { return minimumSlabRoot+103.0; }
    inline bool SkyCanDescend(double root,double minimumSlabRoot)
    { return _finite(root) && _finite(minimumSlabRoot) && root>SkyMoorRoot(minimumSlabRoot)+2.0; }
    // Decorative gas cells do not veto contact. Use a few belly samples
    // to suggest up to 32 units of extra height; ignore isolated side peaks.
    template<class Surface> double OutsideMinimum(const Vector& root,double heading,Surface ground,double slab)
    {
        const Vector f(sin(heading),0,cos(heading)),right(f.z,0,-f.x);
        double y=slab;
        for(int side=-1;side<=1;side+=2) for(int i=-1;i<=1;++i)
        {
            double h=0;bool wet=false;
            if(ground(root+right*(side*677.0)+f*(i*355.0),h,wet) && _finite(h))
                y=(std::max)(y,(std::min)(slab+32,h+133));
        }
        return y;
    }
    inline double LegX(int i) { return (i&1)?435.0:-435.0; }
    inline double LegZ(int i) { return -471.0+314.0*(i/2); }
    const int MOORING_CABLE_COUNT=4;
    const int MOORING_CATENARY_SEGMENTS=10;
    const double MOORING_MAX_LENGTH=960.0;
    const double MOOR_MIN_DECK_AGL=220.0;
    const double MOOR_LOW_DECK_AGL=260.0;
    const double MOOR_DEFAULT_DECK_AGL=380.0;
    const double MOOR_HIGH_DECK_AGL=550.0;
    const double MOOR_MAX_DECK_AGL=650.0;
    inline double ClampMoorDeckAGL(double agl)
    {
        if(!_finite(agl)) return MOOR_DEFAULT_DECK_AGL;
        return (std::max)(MOOR_MIN_DECK_AGL,(std::min)(MOOR_MAX_DECK_AGL,agl));
    }
    enum MoorTier { MOOR_TIER_LOW=0, MOOR_TIER_MID=1, MOOR_TIER_HIGH=2 };
    inline MoorTier TierOfMoorDeckAGL(double agl)
    {
        if(!_finite(agl) || agl<320.0) return MOOR_TIER_LOW;
        if(agl<465.0) return MOOR_TIER_MID;
        return MOOR_TIER_HIGH;
    }
    inline double NextMoorDeckAGL(double currentAgl)
    {
        if(!_finite(currentAgl) || currentAgl<320.0) return MOOR_DEFAULT_DECK_AGL;
        if(currentAgl<465.0) return MOOR_HIGH_DECK_AGL;
        return MOOR_LOW_DECK_AGL;
    }
    inline double MooringWinchX(int i) { return (i&1)?460.0:-460.0; }
    inline double MooringWinchY(int) { return -44.0; }
    inline double MooringWinchZ(int i) { return (i<2)?-440.0:440.0; }
    struct MooringCable
    {
        bool anchored;
        Vector localWinch,localGround;
        double length,worldGroundY;
        MooringCable():anchored(false),length(0),worldGroundY(0) {}
    };
    struct MooringPlan
    {
        MooringCable cables[MOORING_CABLE_COUNT];
        int anchoredCount;
        bool valid;
        MooringPlan():anchoredCount(0),valid(false) {}
    };
    inline Vector CatenaryPoint(const Vector& a,const Vector& b,double sag,double t)
    {
        const double u=(t<0.0)?0.0:((t>1.0)?1.0:t);
        return a+(b-a)*u-Vector(0.0,4.0*sag*u*(1.0-u),0.0);
    }
    template<class Surface> inline MooringPlan PlanMooring(const Vector& root,double heading,Surface ground)
    {
        MooringPlan out;
        if(!root.finite() || !_finite(heading)) return out;
        out.valid=true;
        const Vector forward(sin(heading),0.0,cos(heading)),right(forward.z,0.0,-forward.x);
        const double reaches[2]={180.0,95.0};
        for(int i=0;i<MOORING_CABLE_COUNT;++i)
        {
            MooringCable& cable=out.cables[i];
            cable.localWinch=Vector(MooringWinchX(i),MooringWinchY(i),MooringWinchZ(i));
            const Vector worldWinch=root+right*cable.localWinch.x+Vector(0.0,cable.localWinch.y,0.0)+forward*cable.localWinch.z;
            const double dirX=(i&1)?0.72:-0.72;
            const double dirZ=(i<2)?-0.69:0.69;
            for(int r=0;r<2;++r)
            {
                const double reach=reaches[r];
                const Vector anchorXZ=worldWinch+right*(dirX*reach)+forward*(dirZ*reach);
                double h=0.0;bool wet=false;
                if(!ground(anchorXZ,h,wet) || wet || !_finite(h)) continue;
                if(worldWinch.y-h<8.0) continue;
                const Vector lg(cable.localWinch.x+dirX*reach,h-root.y,cable.localWinch.z+dirZ*reach);
                const Vector diff=lg-cable.localWinch;
                const double len=sqrt(diff.dot(diff));
                if(len<=MOORING_MAX_LENGTH)
                {
                    cable.anchored=true;
                    cable.localGround=lg;
                    cable.length=len;
                    cable.worldGroundY=h;
                    ++out.anchoredCount;
                    break;
                }
            }
        }
        return out;
    }
    struct Gear
    {
        double length[8];unsigned int count,quadrants,missing,wet,shortStroke,overReach;
        Gear():count(0),quadrants(0),missing(0),wet(0),shortStroke(0),overReach(0)
        { for(int i=0;i<8;++i) length[i]=0; }
        // Gas cells carry the weight. Opposed anchors can hold a mooring
        // on a bank even with one pair of legs suspended over a ravine.
        bool supported() const
        {
            return count>=3 && (quadrants&5) && (quadrants&10) && (quadrants&3) && (quadrants&12);
        }
    };
    template<class Surface> Gear FitGear(const Vector& root,double heading,Surface ground)
    {
        Gear out;
        if(!root.finite() || !_finite(heading)) return out;
        const Vector f(sin(heading),0,cos(heading)),right(f.z,0,-f.x);
        for(int i=0;i<8;++i)
        {
            const Vector p=root+right*LegX(i)+f*LegZ(i);
            double h=0;bool wet=false;
            if(!ground(p,h,wet) || !_finite(h)) { ++out.missing;continue; }
            if(wet) { ++out.wet;continue; }
            const double distance=root.y-h;
            if(distance<92) { ++out.shortStroke;continue; }
            if(distance>1024) { ++out.overReach;continue; }
            out.length[i]=distance;++out.count;
            out.quadrants|=1U<<((i&1)+(i>=4?2:0));
        }
        return out;
    }
    // Independent ramp siting is advisory. Lack of a path never vetoes a
    // supported landing. Allow offset exits, variable length and crossfall.
    struct RampSite
    {
        Vector lip,foot;double run;
        RampSite():run(0) {}
    };
    template<class Surface,class Accept> RampSite SurveySternWhere(const Vector& root,double heading,Surface ground,double sill,Accept accept)
    {
        RampSite site;
        if(!root.finite() || !_finite(heading)) return site;
        const Vector aft(-sin(heading),0,-cos(heading)),right(cos(heading),0,-sin(heading));
        const double offsets[5]={0,-122,122,-244,244};
        for(int len=224;len<=(sill>0?1120:736);len+=64) for(int bay=0;bay<5;++bay)
        {
            const Vector start=root+Vector(0,16,0)+aft*(600+sill)+right*offsets[bay];
            const Vector end=start+aft*len;
            double level=0;bool water=false;
            if(!ground(end,level,water) || water || !_finite(level)) continue;
            const double drop=start.y-level;
            if(drop<2 || drop>(sill>0?.57:.45)*len) continue;
            bool clear=true;
            for(int row=sill>0?14:17;row>=1 && clear;row-=sill>0?2:1)
            {
                const double t=(row==17?1:row/16.0);
                const Vector p=start+aft*(len*t+(row==17?10:0));
                for(int col=sill>0?0:-1;col<=(sill>0?0:1);++col)
                {
                    double h=0;
                    if(!ground(p+right*(col*14.0),h,water) || water || !_finite(h) ||
                        (row>=16?fabs(level-h)>5.0:h+(sill>0?-4.0:1.0)>start.y-drop*t))
                    { clear=false;break; }
                }
            }
            if(clear)
                {
                    site.lip=start;site.foot=Vector(end.x,level,end.z);site.run=len;
                    if(accept(site)) return site;
                    site.run=0;
                }
        }
        return site;
    }
    struct AnySite { bool operator()(const RampSite&) const { return true; } };
    template<class Surface> RampSite SurveyStern(const Vector& root,double heading,Surface ground,double sill=0)
    { return SurveySternWhere(root,heading,ground,sill,AnySite()); }
    // Sloped centreline with a level sill extending past the hull lip.
    inline Vector RampPoint(const Vector& deck,const Vector& hinge,const Vector& foot,double distance)
    {
        const Vector a=hinge-deck,b=foot-hinge;
        const double first=sqrt(a.dot(a)),second=sqrt(b.dot(b));
        if(distance<=0) return deck;
        if(distance<first) return deck+a*(distance/first);
        if(distance>=first+second) return foot;
        return hinge+b*((distance-first)/second);
    }
    struct Point { Vector world;double bottomOffset; };
    struct Survey
    {
        std::vector<Point> points;unsigned int checked;
        double requiredRoot,minTerrain,maxTerrain;
        bool valid,water;
        Survey():checked(0),requiredRoot(-1e9),minTerrain(1e9),maxTerrain(-1e9),valid(false),water(false) {}
        void begin(const std::vector<VehicleCollision::Box>& parts,const Vector& root)
        {
            points.clear();checked=0;requiredRoot=-1e9;minTerrain=1e9;maxTerrain=-1e9;valid=!parts.empty();water=false;
            if(parts.size()>VehicleCollision::PART_LIMIT) { valid=false;return; }
            for(size_t i=0;i<parts.size();++i)
            {
                const VehicleCollision::Box& b=parts[i];
                for(int j=0;j<5;++j)
                {
                    Point p;p.world=b.center;
                    if(j) { p.world.x+=((j-1)&1)?b.half.x:-b.half.x;p.world.z+=((j-1)&2)?b.half.z:-b.half.z; }
                    p.bottomOffset=b.center.y-b.half.y-root.y;points.push_back(p);
                }
            }
        }
        bool pending() const { return valid && checked<points.size(); }
        void add(bool found,double height,bool wet)
        {
            if(!pending()) return;
            const Point& p=points[checked++];
            if(!found || !_finite(height)) { valid=false;return; }
            requiredRoot=(std::max)(requiredRoot,height-p.bottomOffset);
            minTerrain=(std::min)(minTerrain,height);maxTerrain=(std::max)(maxTerrain,height);water=water||wet;
        }
        bool complete() const { return valid && !points.empty() && checked==points.size(); }
        bool landable() const { return complete() && !water && maxTerrain-minTerrain<=LANDING_RELIEF; }
        double clearance(double rootY) const { return rootY-requiredRoot; }
    };
    inline bool LandingRequested(bool moored,bool airborne,bool entryKnown,double entryGap,double root,double safeRoot)
    { return !moored && (airborne || (entryKnown && entryGap>5) || ((!entryKnown || entryGap<-2) && root-safeRoot>TAKEOFF_GAP)); }
    inline bool TakeoffRoot(double current,double minimum,double& target)
    {
        if(!_finite(current) || !_finite(minimum)) return false;
        target=(std::max)(current,minimum)+TAKEOFF_GAP;
        return _finite(target) && fabs(target)<100000;
    }
    inline bool TakeoffRootWithHullBottom(double current,double minimum,double hullBottomOffset,double ground,double& target)
    {
        double deckTarget=0;
        if(!TakeoffRoot(current,minimum,deckTarget)) return false;
        if(!_finite(hullBottomOffset) || !_finite(ground)) { target=deckTarget;return true; }
        const double hullTarget=ground-hullBottomOffset+HULL_TAKEOFF_GAP;
        if(!_finite(hullTarget) || fabs(hullTarget)>=100000) return false;
        target=(std::max)(deckTarget,hullTarget);
        return _finite(target) && fabs(target)<100000;
    }
    inline bool RootForDeckHeight(double deckOffset,double terrain,double requested,double& root)
    {
        if(!_finite(deckOffset) || !_finite(terrain) || !_finite(requested) || requested<0 || requested>10000) return false;
        root=terrain+requested-deckOffset;return _finite(root) && fabs(root)<100000;
    }
    inline bool ClampDescentTarget(double currentRoot,double requestedRoot,double minimumRoot,double& outTarget,bool& outClamped)
    {
        outClamped=false;
        if(!_finite(currentRoot) || !_finite(requestedRoot) || !_finite(minimumRoot)) return false;
        if(requestedRoot>=minimumRoot) { outTarget=requestedRoot;return true; }
        if(currentRoot<=minimumRoot+2.0) return false;
        outTarget=minimumRoot;
        outClamped=true;
        return true;
    }
}
