// SPDX-License-Identifier: GPL-3.0-or-later
#include "DeckWorkRoute.h"
#include "IndependentDeck.h"
#include "fixtures/NativeDeck021.h"
#include <cstdio>
#include <limits>
using namespace DeckWorkRoute;
static void check(bool ok,const char* reason) { if(!ok) throw std::runtime_error(reason); }
static unsigned int face(unsigned int i) { return (3U<<22)|i; }
struct Surface
{
    unsigned int calls,key;
    Vector center;
    bool live,ring;
    int multiFloor;
    Surface():calls(0),key(face(1)),live(true),ring(false),multiFloor(0) {}
    int runtimeIndex() const { return 3; }
    bool sourceReady() const { return live; }
    unsigned int closest(const Vector& q,Vector& out,const Vector& box=Vector(2,2,2))
    {
        ++calls;
        if(!live) throw std::runtime_error("expired source");
        if(multiFloor==1)
        {
            if(box.y<=8.5 && box.x>=18.0) { out=Vector(8,-24,0);return face(2); }
            if(box.y>=30.0 && box.x>=6.0) { out=Vector(0,-14.5,0);return face(1); }
            return ~0U;
        }
        if(multiFloor==2)
        {
            if(box.x==8 && box.y==36)
            {
                if(q.x>9) { out=Vector(8,-24,0);return face(2); }
                if(q.x<-9) { out=Vector(-2,-14.5,0);return face(1); }
                return ~0U;
            }
            return ~0U;
        }
        if(ring)
        {
            if(box.x!=8) return ~0U;
            if(q.x>center.x+9) { out=center+Vector(10,0,0);return face(1); }
            if(q.x<center.x-9) { out=center-Vector(5,0,0);return face(2); }
            return ~0U;
        }
        Vector d=q-center;
        if(fabs(d.x)>box.x || fabs(d.y)>box.y || fabs(d.z)>box.z) return ~0U;
        out=center;return key;
    }
};
static void exerciseBounds()
{
    IndependentDeck::Mesh geometry;
    const Vector off=NativeDeckFixture::Origin();
    check(IndependentDeck::Copy(NativeDeckFixture::Mesh(),off,geometry),"native polygons");
    Bounds bounds;bounds.build(geometry,off);
    check(bounds.ready,"fixture bounds");
    for(int i=0;i<64;++i)
    {
        DeckRigid::Transform motion(Vector(),Vector(-30903.6+i*15,492+i,-41917.6),.1*i);
        const Vector origin=motion.point(off);
        for(size_t j=0;j<geometry.polygons.size();++j)
        {
            const std::vector<Vector>& v=geometry.polygons[j].vertices;
            for(size_t k=0;k<v.size();++k)
            {
                Vector at=motion.point(v[k]);
                check(!bounds.outside(at+Vector(36,36,0),origin) && !bounds.outside(at-Vector(0,10,36),origin),
                    "every legal snap inside bounds");
            }
        }
        check(bounds.outside(origin+Vector(0,bounds.high+1,0),origin),"far above");
        check(bounds.outside(origin+Vector(bounds.radius+1,0,0),origin),"far outside");
    }
    geometry.polygons.clear();bounds.build(geometry,off);
    check(!bounds.outside(Vector(0,5000,0),Vector()),"no rejection without geometry");
}
int main()
{
    try
    {
        exerciseBounds();
        std::vector<int> comps(4,1);comps[3]=2;
        Surface s;
        Cache cache;
        const Pose pose(Vector(),0,1,0);
        Point start,out;
        bool projected=false;
        check(cache.locateStart(s,comps,Vector(),0,10,start,projected) && start.key==face(1) && !projected,"packed section");
        check(cache.locateStart(s,comps,Vector(),0,20,start,projected) && s.calls==1,"stationary start");
        check(cache.locateStart(s,comps,Vector(0,5,0),0,21,start,projected) && projected,"height recovery");
        check(!cache.locateStart(s,comps,Vector(0,13,0),0,22,start,projected),"unverified start");
        s.key=1;
        check(!cache.locateStart(s,comps,Vector(),1,23,start,projected),"foreign section rejected");
        s.key=face(1);
        check(cache.locateStart(s,comps,Vector(),1,24,start,projected),"start repaired");
        s.live=false;
        bool expired=false;
        try { cache.locateStart(s,comps,Vector(),1,25,start,projected); }
        catch(const std::runtime_error&) { expired=true; }
        check(expired,"cached start still validates source");
        s.live=true;
        check(cache.locateStart(s,comps,Vector(),1,26,start,projected),"restored source");
        s.ring=true;s.calls=0;
        check(resolve(s,cache,comps,start,Vector(),pose,30,out)==EXPANDED &&
            out.key==face(2) && out.position.x==-5 && s.calls==15,"nearest in first ring");
        check(resolve(s,cache,comps,start,Vector(),pose,31,out)==EXPANDED && s.calls==15 && cache.reused==1,"reuse projection only");
        cache.failures.recordFailure(Vector(),1,32,start.key);
        check(resolve(s,cache,comps,start,Vector(),pose,33,out)==RECENT_FAILURE,"no stale positive after path failure");
        start.key=face(2);
        check(resolve(s,cache,comps,start,Vector(),pose,34,out)==EXPANDED,"different approach face");
        start.key=face(1);
        check(resolve(s,cache,comps,start,Vector(),pose,1232,out)==EXPANDED,"cooldown expires");
        cache.clear();s.ring=false;s.key=face(3);s.calls=0;
        check(resolve(s,cache,comps,start,Vector(),pose,1300,out)==UNREACHABLE && s.calls==31,"disconnected");
        check(resolve(s,cache,comps,start,Vector(),pose,1301,out)==RECENT_MISS && s.calls==31,"repeat miss");
        s.key=face(1);
        check(resolve(s,cache,comps,start,Vector(),Pose(Vector(),0,1,2),1302,out)==DIRECT,"invalidate miss after movement");
        check(resolve(s,cache,comps,start,Vector(0,37,0),pose,1303,out)==UNREACHABLE,"above maximum");
        check(resolve(s,cache,comps,start,Vector(0,-11,0),pose,1304,out)==UNREACHABLE,"below minimum");
        check(resolve(s,cache,comps,start,Vector(0,36,0),pose,1305,out)==EXPANDED,"upper bound");
        check(resolve(s,cache,comps,start,Vector(0,-10,0),pose,1306,out)==EXPANDED,"lower bound");
        check(resolve(s,cache,comps,start,Vector(),Pose(Vector(),0,0,0),1307,out)==UNREACHABLE,"invalid basis");
        cache.clear();s.calls=0;
        const Vector station(35,26,-70),endpoint(24,2,-70);
        for(unsigned int i=0;i<4096;++i)
        {
            const double yaw=i*.012;
            const Pose moving(Vector(-30903.6+i,492+sin(yaw),-41917.6),sin(yaw),cos(yaw),i);
            s.center=moving.world(endpoint);
            const Vector q=moving.world(station);
            const unsigned int before=s.calls;
            check(resolve(s,cache,comps,start,q,moving,1400+i,out)==EXPANDED && exact(out.position,s.center),"live local endpoint");
            check(s.calls-before==(i?2U:6U),"one validation after direct miss");
            const unsigned int after=s.calls;
            check(resolve(s,cache,comps,start,q,moving,1400+i,out)==EXPANDED && s.calls==after,"request shares precheck");
        }
        check(cache.reprojected==4095,"fresh hit after every shift");
        check(s.calls==8196,"budget for paired work queries");
        cache.clear();s.ring=true;s.multiFloor=1;
        Point lowerOut;
        check(expand(s,comps,face(1),Vector(0,-24,0),lowerOut) && lowerOut.key==face(2) && fabs(lowerOut.position.y+24.0)<1e-6,
            "same-floor box pass beats closer overhead deck face");
        s.multiFloor=2;
        Point lowerRing;
        check(expand(s,comps,face(1),Vector(0,-24,0),lowerRing) && lowerRing.key==face(2) && fabs(lowerRing.position.y+24.0)<1e-6,
            "same-floor ring candidate beats closer overhead deck face");
        s.multiFloor=0;s.ring=false;
        const unsigned int total=s.calls;
        const Pose last(Vector(1,2,3),0,1,4096);
        s.center=last.world(endpoint);s.key=face(3);
        check(resolve(s,cache,comps,start,last.world(station),last,5497,out)==UNREACHABLE,"new face cannot reuse hint");
        std::printf("PASS DeckWorkRoute: packed sections, real fixture bounds, nearest ring, invalidations, 4096 poses / %u goal probes\n",total);
        return 0;
    }
    catch(const std::exception& e) { std::fprintf(stderr,"FAIL DeckWorkRoute: %s\n",e.what());return 1; }
}
