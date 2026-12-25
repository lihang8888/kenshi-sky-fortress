// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "DeckCharacterPolicy.h"
#include "DeckChildMotion.h"
#include "DeckWorkPolicy.h"

// One context per passenger and private mesh. Only values survive a query.
// A projected endpoint is never a corridor or proof of clearance.
namespace DeckWorkRoute
{
    using MovementControls::Vector;
    using DeckCharacterPolicy::FaceKeyComponent;
    using DeckCharacterPolicy::FaceKeysConnected;
    inline bool exact(const Vector& a,const Vector& b)
    { return a.x==b.x && a.y==b.y && a.z==b.z; }
    inline bool nearPoint(const Vector& a,const Vector& b)
    { const Vector d=a-b; return d.dot(d)<=0.0025; }

    // The mesh is generated relative to its native instance origin. During
    // translation and yaw its vertical range and horizontal radius are invariant.
    // Include every polygon, not just the primary component or the probe seeds.
    struct Bounds
    {
        double low,high,radius;
        bool ready;
        Bounds():low(0),high(0),radius(0),ready(false) {}
        template<class Geometry> void build(const Geometry& geometry,const Vector& offset)
        {
            ready=false;
            double minY=1e30,maxY=-1e30,r2=0;
            for(size_t i=0;i<geometry.polygons.size();++i)
            {
                const std::vector<Vector>& v=geometry.polygons[i].vertices;
                if(v.size()<3) return;
                for(size_t j=0;j<v.size();++j)
                {
                    const Vector d=v[j]-offset;
                    if(!d.finite()) return;
                    if(d.y<minY) minY=d.y;
                    if(d.y>maxY) maxY=d.y;
                    if(d.x*d.x+d.z*d.z>r2) r2=d.x*d.x+d.z*d.z;
                }
            }
            if(minY>maxY || !_finite(r2)) return;
            // The largest endpoint snap permits +36/-10 in Y and 36 in XZ.
            // Leave eight more units for native float conversion and pose drift.
            low=minY-18;high=maxY+44;radius=std::sqrt(r2)+44;ready=true;
        }
        bool outside(const Vector& target,const Vector& meshOrigin) const
        {
            const Vector d=target-meshOrigin;
            return ready && d.finite() && (d.y<low || d.y>high || d.x*d.x+d.z*d.z>radius*radius);
        }
    };

    struct Pose
    {
        Vector origin;
        double x,z;
        unsigned int shifts;
        Pose(const Vector& p,double fx,double fz,unsigned int step):origin(p),x(fx),z(fz),shifts(step) {}
        bool valid() const
        { return origin.finite() && _finite(x) && _finite(z) && fabs(x*x+z*z-1)<0.0001; }
        Vector local(const Vector& p) const { return DeckWork::local(p,origin,x,z); }
        Vector world(const Vector& p) const { return origin+Vector(z*p.x+x*p.z,p.y,-x*p.x+z*p.z); }
    };

    struct Point
    {
        Vector position;
        unsigned int key;
        Point():key(~0U) {}
    };
    inline bool validKey(const std::vector<int>& comps,int section,unsigned int key)
    {
        return section>=0 && key!=~0U && (key>>22)==static_cast<unsigned int>(section) &&
            (comps.empty() || FaceKeyComponent(comps,key)>=0);
    }
    // This supplies only a component witness for the wall predicate. It
    // never changes the point the game chose or the actual walking route.
    enum StationSource { MISSING_FACE, USAGE_POINT, POSITION_MARKER, BUILDING_ORIGIN, SAME_FLOOR };
    struct Approach
    {
        int component;
        unsigned int face;
        StationSource source;
        Approach(int c,unsigned int k,StationSource s):component(c),face(k),source(s) {}
    };
    typedef std::vector<int> WorkAreas;
    inline void addArea(WorkAreas& areas,int component)
    {
        if(component>=0 && std::find(areas.begin(),areas.end(),component)==areas.end())
            areas.push_back(component);
    }
    // One verified, packed face per component. A nearer face on a different
    // island must neither authorize the worker nor hide their own approach.
    struct Approaches
    {
        std::vector<Approach> points;
        const Approach* find(int component) const
        {
            for(size_t i=0;i<points.size();++i)
                if(points[i].component==component) return &points[i];
            return NULL;
        }
        bool covers(const WorkAreas& areas) const
        {
            for(size_t i=0;i<areas.size();++i) if(!find(areas[i])) return false;
            return true;
        }
        unsigned int firstFace() const { return points.empty()?~0U:points.front().face; }
    };
    inline Vector ringOffset(int direction,double radius)
    {
        static const double axis[8]={1,.7071067811865475,0,-.7071067811865475,-1,-.7071067811865475,0,.7071067811865475};
        return Vector(axis[direction],0,axis[(direction+6)%8])*radius;
    }
    struct Station
    {
        Vector origin,marker;
        std::vector<Vector> nodes;
        Station(const Vector& p,const Vector& m):origin(p),marker(m) {}

        template<class Mesh> void sample(Mesh& mesh,const std::vector<int>& comps,
            const Vector& point,const Vector& extent,StationSource source,Approaches& out) const
        {
            if(!DeckWork::onStationFloor(origin,point)) return;
            Vector hit;
            const unsigned int key=mesh.closest(point,hit,extent);
            if(!DeckWork::workFaces(comps,mesh.runtimeIndex(),key,key) ||
               !DeckWork::onStationFloor(origin,hit) ||
               (source!=SAME_FLOOR && !DeckWork::stationHit(point,hit))) return;
            const int area=FaceKeyComponent(comps,key);
            if(!out.find(area)) out.points.push_back(Approach(area,key,source));
        }
        template<class Mesh> void project(Mesh& mesh,const std::vector<int>& comps,
            const WorkAreas& areas,Approaches& out) const
        {
            out.points.clear();
            if(areas.empty() || comps.empty() || !origin.finite()) return;
            const Vector nearBox(12,6,12);
            for(size_t i=0;i<nodes.size() && !out.covers(areas);++i)
                sample(mesh,comps,nodes[i],nearBox,USAGE_POINT,out);
            if(!out.covers(areas) && !exact(origin,marker))
                sample(mesh,comps,marker,nearBox,POSITION_MARKER,out);
            if(!out.covers(areas)) sample(mesh,comps,origin,nearBox,BUILDING_ORIGIN,out);
            if(!out.covers(areas)) sample(mesh,comps,origin,Vector(36,4,36),SAME_FLOOR,out);
            // Havok returns only the nearest face. Search from offsets as
            // well, keeping the same floor and radius relative to the site.
            static const double radii[3]={10,20,32};
            for(int i=0;i<3;++i)
                for(int j=0;j<8;++j)
                {
                    if(out.covers(areas)) return;
                    sample(mesh,comps,origin+ringOffset(j,radii[i]),Vector(8,4,8),SAME_FLOOR,out);
                }
        }
    };
    template<class Mesh> bool locate(Mesh& mesh,const std::vector<int>& comps,int section,const Vector& feet,
        Point& start,bool& projected)
    {
        projected=false;
        if(!feet.finite()) return false;
        start.key=mesh.closest(feet,start.position);
        if(validKey(comps,section,start.key) && DeckCharacterPolicy::OnSurface(feet,start.position)) return true;
        start.key=mesh.closest(feet,start.position,Vector(5,12,5));
        const Vector& p=start.position;
        projected=validKey(comps,section,start.key) &&
            DeckChildMotion::ElevatedTargetAccepted(feet.x,feet.y,feet.z,p.x,p.y,p.z,25,-12,12);
        return projected;
    }

    enum Status { UNREACHABLE, RECENT_MISS, RECENT_FAILURE, DIRECT, EXPANDED };
    struct Hint
    {
        int component;
        unsigned int shifts;
        unsigned long stamp;
        Vector input,localInput,localPoint;
        Point point;
        bool expanded;
        Hint():component(-1),shifts(0),stamp(0),expanded(false) {}
    };
    // AI callbacks can run off the physics thread. They ask for a check
    // and consume only a value published under this member's deck lock.
    struct Footing
    {
        bool pending,attempted;
        unsigned int shift;
        unsigned long requested,stamp;
        Vector feet;
        Point point;
        Footing():pending(false),attempted(false),shift(0),requested(0),stamp(0) {}
        void ask(unsigned long now) { pending=true;requested=now; }
        bool begin(unsigned long now)
        {
            if(!pending) return false;
            if(static_cast<unsigned long>(now-requested)>=350UL) { pending=false;return false; }
            if(attempted && point.key==~0U && static_cast<unsigned long>(now-stamp)<80UL) return false;
            pending=false;attempted=true;stamp=now;point.key=~0U;
            return true;
        }
        void publish(const Vector& from,const Point& p,unsigned int step)
        { feet=from;point=p;shift=step; }
        bool valid(const Vector& from,unsigned int step,unsigned long now) const
        {
            return point.key!=~0U && step==shift && static_cast<unsigned long>(now-stamp)<125UL &&
                   nearPoint(feet,from);
        }
    };
    struct RouteStats
    {
        unsigned int startMiss,goalMiss,cachedMiss,invalidGoal,nativeFail,assisted,checks,verified,vertical;
        RouteStats():startMiss(0),goalMiss(0),cachedMiss(0),invalidGoal(0),nativeFail(0),assisted(0),
                     checks(0),verified(0),vertical(0) {}
    };
    struct Cache
    {
        Footing footing;
        RouteStats stats;
        Hint hints[8];
        unsigned int next,searches,reused,reprojected,repeatMisses,misses,blocked,outside;
        Vector feet;
        Point standing;
        unsigned int standingShift;
        unsigned long standingTime;
        DeckWork::Miss miss;
        DeckCharacterPolicy::FailedGoalCache failures;
        Cache():next(0),searches(0),reused(0),reprojected(0),repeatMisses(0),misses(0),blocked(0),outside(0),standingShift(0),standingTime(0) {}
        void clear()
        {
            footing=Footing();next=0;miss.clear();failures.clear();standing.key=~0U;
            for(int i=0;i<8;++i) hints[i].component=-1;
        }
        template<class Mesh> bool locateStart(Mesh& mesh,const std::vector<int>& comps,const Vector& from,
            unsigned int shifts,unsigned long now,Point& start,bool& projected)
        {
            if(standing.key!=~0U && shifts==standingShift && static_cast<unsigned long>(now-standingTime)<350UL &&
                exact(from,feet) && validKey(comps,mesh.runtimeIndex(),standing.key) && mesh.sourceReady())
            { projected=false;start=standing;return true; }
            if(!locate(mesh,comps,mesh.runtimeIndex(),from,start,projected)) return false;
            if(!projected) { standing=start;feet=from;standingShift=shifts;standingTime=now; }
            return true;
        }
        void remember(const Vector& input,int comp,const Pose& pose,const Point& p,bool expanded,unsigned long now)
        {
            if(comp<0) return;
            Hint& h=hints[next++%8];h.component=comp;h.shifts=pose.shifts;h.stamp=now;
            h.input=input;h.localInput=pose.local(input);h.localPoint=pose.local(p.position);
            h.point=p;h.expanded=expanded;
        }
    };
    inline bool usable(const std::vector<int>& comps,unsigned int ka,const Vector& q,const Point& p)
    {
        const Vector& v=p.position;
        return validKey(comps,static_cast<int>(ka>>22),p.key) && FaceKeysConnected(comps,ka,p.key) &&
            DeckChildMotion::ElevatedTargetAccepted(q.x,q.y,q.z,v.x,v.y,v.z,1296,-10,36);
    }
    template<class Mesh> bool expand(Mesh& mesh,const std::vector<int>& comps,unsigned int ka,
        const Vector& q,Point& out)
    {
        static const double extents[3]={6,18,36};
        for(int pass=0;pass<2;++pass)
        {
            const double halfY=(pass==0)?8.0:36.0;
            for(int i=0;i<3;++i)
            {
                Point p;p.key=mesh.closest(q,p.position,Vector(extents[i],halfY,extents[i]));
                if(usable(comps,ka,q,p)) { out=p;return true; }
            }
        }
        static const double radii[3]={10,20,32};
        for(int i=0;i<3;++i)
        {
            double best=1e30;
            for(int j=0;j<8;++j)
            {
                const Vector at=q+ringOffset(j,radii[i]);
                Point p;p.key=mesh.closest(at,p.position,Vector(8,36,8));
                if(!usable(comps,ka,q,p))
                {
                    // A nearer floor in the tall query can hide a connected
                    // walkable face at the actual level of the workstation.
                    if(p.key==~0U || !p.position.finite() || fabs(p.position.y-q.y)<=4) continue;
                    p.key=mesh.closest(at,p.position,Vector(8,4,8));
                    if(!usable(comps,ka,q,p) || fabs(p.position.y-q.y)>4) continue;
                }
                const Vector d=p.position-q;
                const double distance=d.x*d.x+d.z*d.z+9.0*d.y*d.y;
                if(distance<best) { best=distance;out=p; }
            }
            if(best<1e30) return true;
        }
        return false;
    }

    template<class Mesh> Status resolve(Mesh& mesh,Cache& cache,const std::vector<int>& comps,
        const Point& start,const Vector& q,const Pose& pose,unsigned long now,Point& out)
    {
        out=Point();
        // locateStart has checked the source on this synchronous, locked
        // traversal. Every further closest() also checks the native arrays.
        if(!q.finite() || !pose.valid() ||
            !validKey(comps,mesh.runtimeIndex(),start.key)) return UNREACHABLE;
        const int comp=FaceKeyComponent(comps,start.key);
        const Vector local=pose.local(q);
        const Hint* hint=NULL;
        if(comp>=0)
        {
            if(cache.miss.known(q,comp,pose.shifts,now)) { ++cache.repeatMisses;return RECENT_MISS; }
            for(unsigned int i=0;i<8;++i)
            {
                const Hint& h=cache.hints[(cache.next-1-i)%8];
                if(h.component!=comp || static_cast<unsigned long>(now-h.stamp)>=1200UL ||
                   !validKey(comps,mesh.runtimeIndex(),h.point.key)) continue;
                if(h.shifts==pose.shifts && exact(q,h.input) && exact(local,h.localInput))
                {
                    out=h.point;
                    if(h.expanded && cache.failures.isRecentFailure(local,comp,now,1200UL,start.key))
                    { ++cache.blocked;return RECENT_FAILURE; }
                    ++cache.reused;return h.expanded?EXPANDED:DIRECT;
                }
                if(!hint && h.expanded && h.shifts!=pose.shifts && nearPoint(local,h.localInput)) hint=&h;
            }
        }
        ++cache.searches;
        out.key=mesh.closest(q,out.position);
        if(usable(comps,start.key,q,out) && DeckCharacterPolicy::OnSurface(q,out.position))
        { cache.remember(q,comp,pose,out,false,now);return DIRECT; }
        if(comp>=0 && cache.failures.isRecentFailure(local,comp,now,1200UL,start.key))
        { ++cache.blocked;return RECENT_FAILURE; }
        if(!usable(comps,start.key,q,out))
        {
            bool found=false;
            if(hint)
            {
                // A different ship pose invalidates world points. Reproject the
                // old local candidate, and require a fresh hit on the same face.
                const Vector prediction=pose.world(hint->localPoint);
                Point p;p.key=mesh.closest(prediction,p.position);
                if(p.key==hint->point.key && nearPoint(prediction,p.position) && usable(comps,start.key,q,p))
                { out=p;found=true;++cache.reprojected; }
            }
            if(!found && !expand(mesh,comps,start.key,q,out))
            {
                cache.miss.record(q,comp,pose.shifts,now);++cache.misses;return UNREACHABLE;
            }
        }
        cache.remember(q,comp,pose,out,true,now);return EXPANDED;
    }
}
