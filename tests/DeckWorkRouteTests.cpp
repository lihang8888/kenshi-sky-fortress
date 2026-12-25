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
        if(multiFloor==3)
        {
            if(box.x!=8 || q.x<9) return ~0U;
            if(box.y==4) { out=Vector(11,0,0);return face(2); }
            out=Vector(10,8,0);return face(3);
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
static StationSource projectFirst(const Station& station,Surface& deck,const std::vector<int>& comps,unsigned int& key)
{
    Approaches found;
    station.project(deck,comps,WorkAreas(1,0),found);
    const Approach* first=found.find(0);
    key=first?first->face:~0U;
    return first?first->source:MISSING_FACE;
}
static void exerciseStation()
{
    std::vector<int> comps(4,0);comps[3]=1;
    unsigned int key=0;
    Surface deck;
    const Vector p(-80835.3,1879,-36904.4);
    deck.center=p+Vector(24,0,0);
    Station tank(p,p);
    check(projectFirst(tank,deck,comps,key)==SAME_FLOOR && key==face(1),"tank occludes center");
    tank.marker=deck.center;
    check(projectFirst(tank,deck,comps,key)==POSITION_MARKER && key==face(1),"marker on rim");
    tank.nodes.push_back(p+Vector(23,0,0));
    check(projectFirst(tank,deck,comps,key)==USAGE_POINT,"prefer actual approach");
    tank.nodes[0]=p+Vector(23,50,0);
    deck.center=p+Vector(0,50,0);
    tank.marker=Vector(std::numeric_limits<double>::quiet_NaN(),0,0);
    check(projectFirst(tank,deck,comps,key)==MISSING_FACE,"wrong floor and invalid marker");
    deck.center=p;
    check(projectFirst(tank,deck,comps,key)==BUILDING_ORIGIN,"existing direct projection");
    deck.center=p+Vector(30,0,30);
    check(projectFirst(tank,deck,comps,key)==MISSING_FACE,"outside circular radius");
    deck.center=p+Vector(0,5,0);
    check(projectFirst(tank,deck,comps,key)==MISSING_FACE,"vertical limit");
    deck.center=p;deck.key=1;
    check(projectFirst(tank,deck,comps,key)==MISSING_FACE,"foreign section");
    deck.key=face(1);
    check(projectFirst(tank,deck,std::vector<int>(),key)==MISSING_FACE,"no topology");
    for(int i=0;i<64;++i)
    {
        const double a=i*0.098174770424681;
        deck.center=p+Vector(31*cos(a),1.6,31*sin(a));
        Station rack(p,p);
        check(projectFirst(rack,deck,comps,key)==SAME_FLOOR,"storage rack approach");
        rack.nodes.push_back(deck.center);
        check(projectFirst(rack,deck,comps,key)==USAGE_POINT,"storage rack verified node");
    }
}
struct Islands
{
    Vector primary,secondary;
    int runtimeIndex() const { return 3; }
    unsigned int closest(const Vector& q,Vector& hit,const Vector& box)
    {
        unsigned int result=~0U;
        double best=1e30;
        for(int i=0;i<2;++i)
        {
            const Vector p=i?secondary:primary;
            const Vector d=q-p;
            if(fabs(d.x)>box.x || fabs(d.y)>box.y || fabs(d.z)>box.z || d.dot(d)>=best) continue;
            best=d.dot(d);hit=p;result=face(i?1600:16);
        }
        return result;
    }
};
static void exerciseStationChanges()
{
    // Replay the reported component sizes with synthetic facility poses.
    std::vector<int> parts(1782,1);
    std::fill(parts.begin(),parts.begin()+1503,0);
    const Vector p(-80835,1879,-36904);
    WorkAreas areas;
    addArea(areas,0);addArea(areas,0);addArea(areas,-1);
    check(areas.size()==1,"deduplicate areas");
    Approaches found;
    Islands deck;
    deck.secondary=p+Vector(1,0,0);
    Station rack(p,p);
    for(int n=0;n<64;++n)
    {
        const double a=n*0.098174770424681;
        deck.primary=p+Vector(20*cos(a),1.5,20*sin(a));
        rack.project(deck,parts,areas,found);
        check(found.find(0) && found.find(0)->source==SAME_FLOOR &&
            found.find(0)->face==face(16),"nearer foreign island does not hide primary approach");
        check(found.find(1) && found.find(1)->face==face(1600),"nearest approach retained separately");
    }
    rack.nodes.push_back(deck.primary);
    rack.project(deck,parts,areas,found);
    check(found.find(0) && !found.find(1),"skip unneeded expansion");
    addArea(areas,1);
    check(!found.covers(areas),"new crew area requests projection");
    rack.nodes.push_back(deck.secondary);
    rack.project(deck,parts,areas,found);
    check(found.covers(areas) && found.find(0)->source==USAGE_POINT &&
        found.find(1)->source==USAGE_POINT,"different nodes on different islands");
    deck.primary=p+Vector(0,50,0);
    rack.project(deck,parts,areas,found);
    check(!found.find(0) && found.find(1),"cannot use another island or wrong floor");
    rack.origin=p+Vector(100,0,0);
    rack.project(deck,parts,areas,found);
    check(found.points.empty(),"moved station cannot retain old faces");
    deck.primary=rack.origin+Vector(15,0,0);
    rack.project(deck,parts,areas,found);
    check(found.find(0) && !found.find(1),"new layout acquires fresh approach");
    parts[16]=2;
    rack.project(deck,parts,areas,found);
    check(!found.find(0) && found.find(2),"rebake reassigns face components");
}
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
        exerciseStation();
        exerciseStationChanges();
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
        s.multiFloor=3;
        check(expand(s,comps,face(1),Vector(),lowerRing) && lowerRing.key==face(2) &&
              lowerRing.position.y==0,"disconnected overhead face masks same-level ring");
        s.multiFloor=0;s.ring=false;
        Footing& request=cache.footing;
        request.ask(100);
        check(!request.begin(450),"expire abandoned request");
        request.ask(500);
        check(request.begin(501) && !request.valid(Vector(),7,501),"no implicit support");
        request.ask(520);
        check(!request.begin(520) && request.begin(581),"throttle failed probe");
        request.publish(Vector(),lowerRing,7);
        check(request.valid(Vector(),7,582) && !request.valid(Vector(),7,706) &&
            !request.valid(Vector(),8,583) && !request.valid(Vector(0,.1,0),7,584),"invalidate time shift motion");
        cache.clear();
        check(!request.valid(Vector(),7,582),"invalidate on rebuild");
        std::puts("PASS footing lifetime and occluded same-floor goal");
        const unsigned int total=s.calls;
        const Pose last(Vector(1,2,3),0,1,4096);
        s.center=last.world(endpoint);s.key=face(3);
        check(resolve(s,cache,comps,start,last.world(station),last,5497,out)==UNREACHABLE,"new face cannot reuse hint");
        std::printf("PASS DeckWorkRoute: packed sections, real fixture bounds, nearest ring, invalidations, 4096 poses / %u goal probes\n",total);
        return 0;
    }
    catch(const std::exception& e) { std::fprintf(stderr,"FAIL DeckWorkRoute: %s\n",e.what());return 1; }
}
