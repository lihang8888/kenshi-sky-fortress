// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "DeckFacilityIndex.h"
#include <vector>

// Geometry relative to the ship at capture. Never retain an SDK pointer.
// The flight index selects candidates; the fine test sees the same normalized ray.
namespace DeckSurface
{
    using MovementControls::Vector;
    using DeckFlightDeferral::RayHit;
    inline Vector cross(const Vector& a,const Vector& b)
    { return Vector(a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x); }
    struct Triangle { Vector a,u,v; };
    struct FaceNormals { Vector a,b,c; };
    struct Detail
    {
        Vector smooth;
        bool valid,clear;
        Detail():valid(false),clear(false) {}
    };
    struct Surface
    {
        enum Kind { NONE, BOX, HULL, MESH, SPHERE, CAPSULE };
        Kind kind;
        Vector center,axes[3],half;
        std::vector<Triangle> faces;
        std::vector<FaceNormals> normals;
        DeckFlightDeferral::FacilityIndex triangles;
        size_t indexed;
        unsigned int matchedNormals;
        bool badNormals;
        Vector normalPoint;
        unsigned int checks,hits,reused,smooth,uncompared,reviewAt;
        bool failed;
        Vector lastImpact;
        Vector lastOrigin,lastDirection;
        RayHit lastNative;
        bool cached;
        Surface():kind(NONE),indexed(0),matchedNormals(0),badNormals(false),checks(0),hits(0),reused(0),smooth(0),uncompared(0),reviewAt(0),failed(false),cached(false) {}
        bool ready() const { return !failed && kind!=NONE; }
        bool primitive() const { return kind==BOX || kind==SPHERE || kind==CAPSULE; }
        bool trusted() const { return ready() && checks>=12 && hits>=5; }
        bool smallHull() const { return kind==HULL && !faces.empty() && faces.size()<=256; }
        bool indexedHull() const { return kind==HULL && indexed && indexed==faces.size(); }
        bool direct() const { return indexedHull() && !badNormals && matchedNormals>=5 && trusted(); }
        unsigned int serial() const { return checks+reused+uncompared; }
        unsigned int remainingUses() const { return (reviewAt-serial())&15u; }
        bool due() const { return !remainingUses(); }
        bool audit() const { return ready() && (primitive() || checks<24 || ((smallHull() || indexedHull()) && due())); }
        Vector local(const Vector& v) const
        { return Vector(v.dot(axes[0]),v.dot(axes[1]),v.dot(axes[2])); }
        bool append(const Vector& a,const Vector& b,const Vector& c)
        {
            Triangle t={a,b-a,c-a};
            if(!a.finite() || !b.finite() || !c.finite() ||
               a.dot(a)>1e8 || b.dot(b)>1e8 || c.dot(c)>1e8) return false;
            faces.push_back(t);return true;
        }
        void buildIndex()
        {
            indexed=0;triangles.clear();
            if((kind!=HULL && kind!=MESH) || faces.empty() || faces.size()>4096) return;
            std::vector<DeckFlightDeferral::PickBox> boxes;
            boxes.reserve(faces.size());
            for(size_t i=0;i<faces.size();++i)
            {
                const Triangle& f=faces[i];
                const Vector b=f.a+f.u,c=f.a+f.v;
                const Vector lo((std::min)(f.a.x,(std::min)(b.x,c.x)),(std::min)(f.a.y,(std::min)(b.y,c.y)),
                    (std::min)(f.a.z,(std::min)(b.z,c.z)));
                const Vector hi((std::max)(f.a.x,(std::max)(b.x,c.x)),(std::max)(f.a.y,(std::max)(b.y,c.y)),
                    (std::max)(f.a.z,(std::max)(b.z,c.z)));
                const Vector pad(.125,.125,.125);
                boxes.push_back(DeckFlightDeferral::PickBox(lo-pad,hi+pad));
            }
            triangles.build(boxes);indexed=faces.size();
        }
        // A line/edge separating plane has normal perpendicular to the ray.
        // Require the entire triangle to clear that plane by a float margin.
        static bool apart(const Vector& n,const Vector& p,const Vector& q)
        {
            const double len=n.dot(n),a=n.dot(p),b=n.dot(q);
            return len>1e-16 && a*b>0 && (std::min)(a*a,b*b)>.125*.125*len;
        }
        static bool excludes(const Triangle& f,const Vector& o,const Vector& d)
        {
            const Vector p=f.a-o;
            return apart(cross(d,f.u),p,p+f.v) || apart(cross(d,f.v),p,p+f.u) ||
                apart(cross(d,f.u-f.v),p+f.u,p);
        }
        // Ray in the capsule's orthonormal basis. Only front-face entries
        // away from tangencies can replace a calibrated native hit.
        void roundHit(const Vector& start,const Vector& direction,RayHit& hit,bool& interior) const
        {
            const Vector o=local(start-center),d=local(direction);
            const double r=half.x,h=half.y,len=d.dot(d);
            if(!(r>0 && h>=0 && fabs(len-1)<1e-5)) return;
            const double y=o.y-(std::max)(-h,(std::min)(h,o.y));
            if(o.x*o.x+o.z*o.z+y*y<=r*r) return;
            double best=DBL_MAX;Vector normal;
            if(h>0)
            {
                const double a=d.x*d.x+d.z*d.z,b=o.x*d.x+o.z*d.z;
                const double disc=b*b-a*(o.x*o.x+o.z*o.z-r*r);
                if(a>1e-12 && disc>0)
                {
                    const double t=(-b-sqrt(disc))/a;
                    if(t>0 && fabs(o.y+d.y*t)<=h)
                    { best=t;normal=Vector(o.x+d.x*t,0,o.z+d.z*t); }
                }
            }
            for(int sign=-1;sign<=1;sign+=2)
            {
                const Vector q=o-Vector(0,h*sign,0);
                const double b=q.dot(d),disc=b*b-len*(q.dot(q)-r*r);
                if(disc<=0) continue;
                const double t=(-b-sqrt(disc))/len;
                if(t>0 && t<best && (h==0 || sign*(q.y+d.y*t)>=0))
                { best=t;normal=q+d*t; }
            }
            if(best==DBL_MAX || !(normal.dot(normal)>1e-10)) return;
            const Vector n=normal*(1.0/sqrt(normal.dot(normal)));
            hit.localNormal=axes[0]*n.x+axes[1]*n.y+axes[2]*n.z;
            hit.hit=true;hit.distance=best;
            interior=best>.05 && -n.dot(d)>.35 && r>.25;
        }
        RayHit cast(const Vector& start,const Vector& direction,bool& interior,Detail* detail=NULL,
            const size_t* subset=NULL,size_t n=0) const
        {
            if(detail) { detail->valid=false;detail->clear=false; }
            RayHit out;interior=false;
            if(!ready() || !start.finite() || !direction.finite() || fabs(direction.dot(direction)-1)>1e-5) return out;
            if(kind==SPHERE || kind==CAPSULE)
            { roundHit(start,direction,out,interior);return out; }
            if(kind==BOX)
            {
                const Vector o=local(start-center),d=local(direction);
                out=DeckFlightDeferral::IntersectLocalRayBox(o,d,half*(-1),half);
                if(out.hit)
                {
                    const Vector n=out.localNormal,q=o+d*out.distance;
                    interior=out.distance>0.05 && fabs(d.dot(n))>0.35 &&
                        (n.x!=0 || fabs(q.x)<half.x-0.04) && (n.y!=0 || fabs(q.y)<half.y-0.04) &&
                        (n.z!=0 || fabs(q.z)<half.z-0.04);
                    out.localNormal=axes[0]*n.x+axes[1]*n.y+axes[2]*n.z;
                }
                return out;
            }
            if(detail) detail->clear=true;
            for(size_t j=0;j<(subset?n:faces.size());++j)
            {
                const size_t i=subset?subset[j]:j;
                const Triangle& f=faces[i];
                if(detail && detail->clear && !excludes(f,start,direction)) detail->clear=false;
                const Vector p=cross(direction,f.v);
                const double det=f.u.dot(p);
                if(det<=1e-10) continue;
                const Vector s=start-f.a;
                const double u=s.dot(p)/det;
                if(u<0 || u>1) continue;
                const Vector q=cross(s,f.u);
                const double v=direction.dot(q)/det;
                if(v<0 || u+v>1) continue;
                const double t=f.v.dot(q)/det;
                if(t<=0 || (out.hit && t>=out.distance)) continue;
                const Vector n=cross(f.u,f.v);
                const double len=sqrt(n.dot(n));
                if(len<1e-9) continue;
                out.hit=true;out.distance=t;out.localNormal=n*(1.0/len);
                if(detail && normals.size()==faces.size())
                {
                    const FaceNormals& nrm=normals[i];
                    const Vector interpolated=nrm.a*(1-u-v)+nrm.b*u+nrm.c*v;
                    const double n2=interpolated.dot(interpolated);
                    detail->valid=n2>.01 && n2<1.01;
                    if(detail->valid) detail->smooth=interpolated*(1/sqrt(n2));
                }
                const Vector edge=f.v-f.u;
                const double longest=sqrt((std::max)(edge.dot(edge),(std::max)(f.u.dot(f.u),f.v.dot(f.v))));
                interior=t>0.05 && det/len>0.1 && (std::min)(1-u-v,(std::min)(u,v))*len>0.04*longest;
            }
            return out;
        }
        bool indexedCast(const Vector& start,const Vector& d,RayHit& out,bool& inside,Detail& details,
            size_t& remaining,size_t& visits) const
        {
            if(!indexed || indexed!=faces.size() || !ready() || !start.finite() || !d.finite() ||
               !(fabs(d.dot(d)-1)<1e-5)) return false;
            size_t ids[128],n=0;
            if(!triangles.line(start,d,ids,(std::min)(remaining,size_t(128)),n,visits)) return false;
            remaining-=n;
            out=cast(start,d,inside,&details,ids,n);
            return true;
        }
        // Only certify a miss if the entire ray clears an inflated outer
        // box. This cannot reject an inside start, grazing face or bad basis.
        bool separated(const Vector& start,const Vector& direction) const
        {
            if(!primitive() || !trusted() || due() || !center.finite() || !half.finite()) return false;
            for(int i=0;i<3;++i)
                if(!(fabs(axes[i].dot(axes[i])-1)<1e-6 && fabs(axes[i].dot(axes[(i+1)%3]))<1e-6)) return false;
            const Vector o=local(start-center),d=local(direction);
            if(!(o.dot(o)<8192.*8192. && fabs(d.dot(d)-1)<1e-5)) return false;
            const Vector size=kind==BOX?half:Vector(half.x,half.y+half.x,half.x);
            if(!(size.x>0 && size.y>0 && size.z>0 && size.dot(size)<4096.*4096.)) return false;
            const Vector extent=size+Vector(.125,.125,.125);
            return !DeckFlightDeferral::IntersectLocalRayBox(o,d,extent*(-1),extent).hit;
        }
        // A convex face normal cannot stand in for a smoothed SDK normal.
        // Only the mouse list consumes distance alone.
        bool distanceHit(const RayHit& h,const Vector& direction,bool interior,double limit) const
        {
            return (smallHull() || indexedHull()) && trusted() && !due() && h.hit && interior &&
                h.distance<4096 && h.distance+.1<limit && -h.localNormal.dot(direction)>.5;
        }
        bool canUse(const RayHit& localHit,bool interior,double limit) const
        {
            return trusted() && primitive() && localHit.hit && interior && localHit.distance<8192 &&
                localHit.distance+0.05<limit &&
                !due();
        }
        // Only reuse an identical normalized ray for this immutable shape.
        // Distance limits and group masks are checked by the caller every time.
        bool repeat(const Vector& start,const Vector& direction,RayHit& out)
        {
            if(!peek(start,direction,out)) return false;
            ++reused;return true;
        }
        bool peek(const Vector& start,const Vector& direction,RayHit& out) const
        {
            if(!cached || kind==NONE || !ready() || checks<1 || due() ||
               start.x!=lastOrigin.x || start.y!=lastOrigin.y || start.z!=lastOrigin.z ||
               direction.x!=lastDirection.x || direction.y!=lastDirection.y || direction.z!=lastDirection.z) return false;
            out=lastNative;return true;
        }
        void remember(const Vector& start,const Vector& direction,const RayHit& native)
        {
            lastOrigin=start;lastDirection=direction;lastNative=native;cached=true;
        }
        void observe(const Vector& start,const Vector& dir,const RayHit& a,const RayHit& b,const Detail* detail=NULL,bool interior=false,bool replay=false)
        {
            // A shallow hit on both paths can be arbitrarily far apart after
            // converting the SDK ray origin to float. Such incidences cannot
            // qualify for acceleration or earn calibration credit.
            if(a.hit && b.hit && (primitive() || kind==HULL) &&
                -a.localNormal.dot(dir)<=(kind==HULL?.5:.35))
            { ++uncompared;return; }
            ++checks;
            if(a.hit!=b.hit || (a.hit && !(fabs(a.distance-b.distance)<=0.025))) { failed=true;return; }
            if(a.hit && !(a.localNormal.dot(b.localNormal)>=0.999))
            {
                // PhysX smooths convex normals. Never substitute face normals.
                ++smooth;
                if(primitive()) { failed=true;return; }
            }
            if(a.hit)
            {
                const Vector point=start+dir*a.distance,d=point-lastImpact;
                if(detail && interior && detail->valid && indexedHull())
                {
                    if(!(detail->smooth.dot(b.localNormal)>=.999)) badNormals=true;
                    else if(!badNormals && (!matchedNormals || (point-normalPoint).dot(point-normalPoint)>.01))
                    { ++matchedNormals;normalPoint=point; }
                }
                if(!hits || d.dot(d)>0.01) { ++hits;lastImpact=point; }
            }
            // Only an actual comparison can move the next deadline. The
            // comparison counts as one of the 16 samples, leaving 15 uses.
            if(replay) reviewAt=(serial()-1u)&15u;
        }
    };
    // Resolve the WHOLE mask-filtered set before returning any result.
    // No access to a native shape, actor or physics scene in this function.
    struct MouseDistances
    {
        enum { MAX_HITS=64 };
        float distances[MAX_HITS];
        unsigned int count;
        MouseDistances():count(0) {}
        bool clear(double t) const
        {
            if(count>MAX_HITS) return false;
            for(unsigned int i=0;i<count;++i)
                if(!(fabs(double(distances[i])-t)>.1)) return false;
            return true;
        }
    };
    struct LocalRay
    {
        enum { MAX_LOCAL=32 };
        size_t ids[MAX_LOCAL];
        RayHit hits[MAX_LOCAL];
        unsigned int count,convex,misses,normalHits;
        LocalRay():count(0),convex(0),misses(0),normalHits(0) {}
        template<class Entry> bool resolve(const std::vector<size_t>& candidates,const std::vector<Entry>& entries,
            std::vector<Surface>& surfaces,unsigned int mask,const Vector& origin,
            const Vector& parked,const Vector& direction,double limit,const MouseDistances* list=NULL)
        {
            count=convex=misses=normalHits=0;
            size_t remaining=512,visits=2048;
            if(candidates.size()>MAX_LOCAL || !origin.finite() || !parked.finite() ||
                !_finite(limit) || limit<=0 || fabs(direction.dot(direction)-1)>1e-5 || !direction.finite()) return false;
            for(size_t i=0;i<candidates.size();++i)
            {
                const size_t id=candidates[i];
                if(id>=entries.size() || id>=surfaces.size() || unsigned(entries[id].physxGroup)>=32) return false;
                if(!(mask&(1u<<entries[id].physxGroup))) continue;
                Surface& s=surfaces[id];RayHit& h=hits[count];bool inside=false;
                if(!s.peek(parked,direction,h))
                {
                    if(!s.trusted() || s.due() ||
                        fabs(parked.x)>65536 || fabs(parked.y)>65536 || fabs(parked.z)>65536) return false;
                    if(s.primitive())
                    {
                        h=s.cast(origin,direction,inside);
                        if(!h.hit && s.separated(origin,direction)) ++misses;
                        else if(!s.canUse(h,inside,limit)) return false;
                    }
                    else
                    {
                        Detail details;
                        if(s.indexedHull())
                        {
                            if(!s.indexedCast(origin,direction,h,inside,details,remaining,visits)) return false;
                        }
                        else
                        {
                            if(!list || !s.smallHull() || s.faces.size()>remaining) return false;
                            remaining-=s.faces.size();
                            h=s.cast(origin,direction,inside);
                        }
                        if(!h.hit && details.clear && origin.dot(origin)<8192.*8192.) ++misses;
                        else
                        {
                            if(!s.distanceHit(h,direction,inside,limit)) return false;
                            if(!list)
                            {
                                if(!s.direct() || !details.valid) return false;
                                h.localNormal=details.smooth;++normalHits;
                            }
                            ++convex;
                        }
                    }
                    if(h.hit && list && !list->clear(h.distance)) return false;
                }
                if(h.hit && h.distance<limit)
                    for(unsigned int j=0;j<count;++j)
                        if(hits[j].hit && fabs(hits[j].distance-h.distance)<0.1) return false;
                ids[count++]=id;
            }
            for(unsigned int i=0;i<count;++i) ++surfaces[ids[i]].reused;
            return true;
        }
    };
    // Only during guarded capture, before the shapes are parked.
    bool Supported();
    bool Capture(void* native,const Vector& pivot,Surface& out,unsigned int& remaining);
}
