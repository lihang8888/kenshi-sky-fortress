// SPDX-License-Identifier: GPL-3.0-or-later
#include "DeckRouteFrame.h"
#include "DeckFixtureHull.h"
#include "DeckSurface.h"
#include <cstdio>
#include <stdexcept>
using MovementControls::Vector;
using DeckRigid::Transform;
using DeckLocalMotion::Frame;
using DeckLocalMotion::load;
using DeckLocalMotion::store;
static void check(bool b,const char* msg) { if(!b) throw std::runtime_error(msg); }
struct P { float x,y,z,w; };
struct Edge { P mLeft,mRight; int id; };
struct Pair { P a,b; };
template<class T> struct List { T* m_data;int m_size,m_capacityAndFlags; };
struct H
{
    P position,goal,boundaryPos,velocity,waypointDirection,directionMoved;
    List<Edge> currentPath,boundary;Edge cachedEdge;
    struct { P centre;List<Pair> edges; } edgeCache;
};
static double gap(const Vector& a,const Vector& b) { Vector d=a-b;return sqrt(d.dot(d)); }
static void route()
{
    DeckRouteFrame::Track<int> route;
    DeckLocalMotion::Scope<int> scope;scope.ship=2;scope.voyage=17;
    H h={};Edge edges[2]={};Pair cache={};
    h.currentPath.m_data=edges;h.currentPath.m_size=h.currentPath.m_capacityAndFlags=1;
    h.edgeCache.edges.m_data=&cache;h.edgeCache.edges.m_size=h.edgeCache.edges.m_capacityAndFlags=1;
    Vector start(-42123,705,-30321);
    Vector a=start+Vector(250,18,270),b=start+Vector(218,21,280);
    P destination={},path={};
    store(&destination,b);store(&path,b);
    store(&edges[0].mLeft,a*.1);store(&edges[0].mRight,b*.1);
    edges[0].id=127;edges[0].mLeft.w=971;edges[0].mRight.w=347;
    h.cachedEdge=edges[0];h.position=h.boundaryPos=cache.a=h.edgeCache.centre=edges[0].mLeft;
    h.goal=cache.b=edges[0].mRight;h.velocity.x=3;h.velocity.w=37;
    Vector p=start;double angle=0,peak=0;
    unsigned int reuse=0;
    for(int i=1;i<=108000;++i)
    {
        const double t=i*.001,heading=t*.5;
        const Vector q=DeckLocalMotion::rounded(start+Vector(sin(t)*900,100*cos(t)-100,cos(t)*320-320));
        const Frame f(p,angle,q,heading);
        Transform delta(p,q,heading-angle);
        const P feet=h.position;
        route.apply(scope,1,f,delta,h,true,true,false,&destination,&path);
        check(!memcmp(&feet,&h.position,sizeof(P)),"anchor double write");
        check(edges[0].id==127 && edges[0].mLeft.w==971 && edges[0].mRight.w==347 &&
            h.goal.w==347 && h.velocity.w==37,"native metadata");
        const Transform absolute(start,q,heading);
        peak=(std::max)(peak,gap(load(&edges[0].mLeft)*10,absolute.point(a)));
        peak=(std::max)(peak,gap(load(&h.goal)*10,absolute.point(b)));
        peak=(std::max)(peak,gap(load(&destination),absolute.point(b)));
        peak=(std::max)(peak,gap(load(&cache.b)*10,absolute.point(b)));
        reuse+=route.points.reused;
        route.points.publish(f);p=q;angle=heading;
    }
    check(peak<.01 && reuse>1000000,"route drift");
    DeckTranslation::Snapshot<H> snap(h);
    const Vector step(1,0,0);
    const Frame next(p,angle,p+step,angle);Transform translate(p,p+step,0);
    const P goal=h.goal,d=destination;
    route.apply(scope,1,next,translate,h,false,false,true,&destination,&path);
    check(!memcmp(&goal,&h.goal,sizeof(P)) && !memcmp(&d,&destination,sizeof(P)),"approach double write");
    snap.restore();
    const Vector edited=load(&h.goal)+Vector(0,0,1);
    store(&h.goal,edited);
    edges[1]=edges[0];h.currentPath.m_data=edges+1;
    route.apply(scope,1,next,translate,h,false,false,false,&destination,&path);
    check(route.points.rebased>=3 && route.points.reused>=4 &&
        gap(load(&h.goal),edited+step*.1)<.001,"native route edit, reallocation or rollback");
    ++scope.voyage;route.points.publish(next);
    const Frame still(p+step,angle,p+step,angle);
    route.apply(scope,1,still,Transform(p+step,p+step),h,false,false,false,&destination,&path);
    check(!route.points.reused && route.unchanged>=6,"lifecycle or write suppression");
    h.currentPath.m_size=2;bool rejected=false;
    try { route.apply(scope,1,still,translate,h,false,false,false,&destination,&path); }
    catch(const std::exception&) { rejected=true; }
    check(rejected,"invalid corridor");
    std::printf("PASS ship route: 108000 poses, max drift %.8f, reused %u, AI edit, rollback, lifetime\n",peak,reuse);
}
static void hull()
{
    using namespace VehicleCollision;
    DeckFixtureHull::Hull extras;
    const Vector p(-42210,700,-30020);
    Box main;main.half=Vector(500,12,600);main.center=p;
    Box left;left.center=Vector(-540,32,40);left.half=Vector(6,3,1);
    for(int i=-1;i<=1;++i) {
        const Vector c=p+left.center*i;
        check(extras.add(c-left.half,c+left.half,p),"capture");
    }
    check(!extras.add(p+Vector(1,0,0),p,p),"inverted hull");
    std::vector<Box> live(1,main);
    for(int i=0;i<4096;++i)
    {
        const double yaw=i*.003;
        const Vector q=p+Vector(100*cos(yaw),2*i*.01,7*sin(yaw));
        live[0]=RigidOBB(main,p,q,yaw);
        const std::vector<Box>& parts=extras.project(live,7,q,yaw);
        check(parts.size()==3,"enclosed parts not folded");
        const Box want=RigidOBB(left,Vector(),q,yaw);
        check(DeckFixtureHull::covered(parts[1],want) || DeckFixtureHull::covered(parts[2],want),"outboard clearance");
        for(int k=1;k<3;++k) check(!InPartMargin(q,parts[k],0),"filled gap between attachments");
    }
    live[0]=main;live[0].half=Vector(900,100,900);
    check(extras.project(live,8,p,0).size()==1,"new hull generation");
    extras.reset();live[0]=main;
    for(int i=0;i<1024;++i) {
        Vector q=p+Vector(510+i%31,40,i/31);
        check(extras.add(q-Vector(1,1,1),q+Vector(1,1,1),p),"stress add");
    }
    const std::vector<Box>& grouped=extras.project(live,9,p,0);
    check(grouped.size()==17,"unbounded attachment checks");
    const std::vector<Box>& detailed=extras.narrow(live,p,0);
    check(detailed.size()==PART_LIMIT,"dense refinement budget");
    for(int i=0;i<1024;++i) {
        Box want;want.center=p+Vector(510+i%31,40,i/31);want.half=Vector(1,1,1);
        bool ok=false;
        for(size_t j=1;j<grouped.size();++j) ok|=DeckFixtureHull::covered(grouped[j],want);
        check(ok,"omitted clustered attachment");
        ok=false;
        for(size_t j=1;j<detailed.size();++j) ok|=DeckFixtureHull::covered(detailed[j],want);
        check(ok,"dense fallback omitted attachment");
    }
    std::puts("PASS external clearance: 4096 poses, 1024 attachments, generation, gaps and limits");
}
struct Entry { int physxGroup; };
static void rays()
{
    using namespace DeckSurface;
    std::vector<Surface> a(2);
    std::vector<size_t> ids;ids.push_back(0);ids.push_back(1);
    std::vector<Entry> entries(2);entries[0].physxGroup=3;entries[1].physxGroup=7;
    const Vector start(0,30,0),d(0,-1,0),parked(500,-4000,23);
    for(int i=0;i<2;++i) {
        Surface& s=a[i];s.kind=i==0?Surface::SPHERE:Surface::CAPSULE;
        s.axes[0]=Vector(1,0,0);s.axes[1]=Vector(0,1,0);s.axes[2]=Vector(0,0,1);
        s.half=Vector(4,i?3:0,4);
        for(int j=0;j<12;++j)
        {
            const Vector o=start+Vector(.2*j,0,0);bool interior=false;
            const RayHit h=s.cast(o,d,interior);
            check(interior && fabs(h.distance-(30-s.half.y-sqrt(16-.04*j*j)))<1e-6,"curved hit");
            s.observe(o,d,h,h);
        }
        check(s.trusted(),"not calibrated");
    }
    LocalRay q;
    check(q.resolve(ids,entries,a,~0u,start,parked,d,100) && q.count==2 &&
        q.hits[1].distance==23 && q.hits[0].distance==26,"stack of shapes");
    check(q.resolve(ids,entries,a,8,start,parked,d,100) && q.count==1 && q.ids[0]==0,"collision group");
    check(!q.resolve(ids,entries,a,~0u,start,parked,d,23.01),"native foreground tie");
    check(!q.resolve(ids,entries,a,~0u,start+Vector(3.99,0,0),parked,d,100),"silhouette");
    a[1].center.y=-3;
    check(!q.resolve(ids,entries,a,~0u,start,parked,d,100),"tied surfaces");
    a[1].failed=true;
    check(!q.resolve(ids,entries,a,~0u,start,parked,d,100),"failed comparison cannot expose rear candidate");
    a[0].reused=4;
    check(!q.resolve(ids,entries,a,8,start,parked,d,100),"periodic native audit");
    std::puts("PASS local picker: round surfaces, groups, occlusion, threshold, mismatch and recheck");
}
struct Query
{
    bool containsShape(int* p) const { return *p==1; }
    bool ownActor(int* p) const { return *p==2; }
    bool intersects(int* p) const { return *p==4; }
};
static void query()
{
    using namespace VehicleCollision;
    Query q;BoundsEvidence stats;
    int values[]={1,2,3,4};int* items[36];
    for(int i=0;i<36;++i) items[i]=values+(i<2?i:2);
    check(VerifyBounds(items,3,36,q,q,stats)==2 && stats.actorMatches==1 && stats.external==1,"candidate separation");
    check(!VerifyBounds(items,35,36,q,q,stats) && stats.budget==1,"budget fallback");
    items[3]=values+3;
    check(!VerifyBounds(items,4,36,q,q,stats) && stats.blocked==1,"actual contact");
    items[3]=NULL;
    check(!VerifyBounds(items,4,36,q,q,stats) && stats.blocked==2,"missing candidate");
    check(!VerifyBounds(items,36,36,q,q,stats) && stats.overflow==1,"overflow");
    check(!VerifyBounds(items,0,36,q,q,stats) && stats.empty==1,"empty");
    std::puts("PASS exact candidate filter: rejection, bounds, true contact, separation and lifetime");
}
int main()
{
    try { route();hull();rays();query();return 0; }
    catch(const std::exception& e) { std::printf("FAIL integrated ship frame: %s\n",e.what());return 1; }
}
