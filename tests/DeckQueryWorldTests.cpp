// SPDX-License-Identifier: GPL-3.0-or-later
#include "DeckQueryWorld.h"
#include "DeckBodyFrame.h"
#include "DeckCruise.h"
#include "DeckSupportLayer.h"
#include <cstdio>

using namespace DeckSurface;
using namespace DeckQueryWorld;
static void check(bool ok,const char* text)
{ if(!ok) throw std::runtime_error(text); }
struct Entry { unsigned int physxGroup; };
static void LocalWorld()
{
    Fixtures world;
    const Vector pivot(-42000,713,-35000);
    std::vector<Box> src;
    for(int i=0;i<64;++i)
        src.push_back(Box(pivot+Vector(i*10.-4,-3,-4),pivot+Vector(i*10.+4,3,4)));
    world.begin(src,pivot);
    for(int i=0;i<64;++i)
    {
        Surface& s=world.surfaces[i];
        s.kind=Surface::BOX;s.center=Vector(10.*i,0,0);s.half=Vector(4,3,4);
        s.axes[0]=Vector(1,0,0);s.axes[1]=Vector(0,1,0);s.axes[2]=Vector(0,0,1);
    }
    size_t id=0;Vector o,d;int count=0;
    while(world.pending())
    {
        if(!world.next(id,o,d)) continue;
        RayHit h;bool inside=false;Detail detail;
        Surface& s=world.surfaces[id];
        check(world.sample(s,o,d,h,inside,detail),"box warm up");
        s.observe(o,d,h,h,&detail,inside);
        check(++count<=1024,"round budget");
    }
    check(count==12*64,"fair sampling");
    const Vector down(0,-1,0);
    std::vector<size_t> ray;
    std::vector<Entry> entries(64);
    LocalRay q;
    for(int i=0;i<64;++i)
    {
        entries[i].physxGroup=3;
        const Vector start(i*10.,20,0);
        world.index.trace(start,down,60,ray);
        check(ray.size()==1 && ray[0]==i && world.surfaces[i].trusted(),"translated index");
        check(q.resolve(ray,entries,world.surfaces,8,start,start+pivot,down,60) &&
            q.count==1 && q.hits[0].distance==17,"first pick");
    }
    for(int i=0;i<64;++i)
    {
        const Vector start(i*10.,20,0);
        world.index.trace(start,down,60,ray);
        for(int k=0;k<3;++k)
        {
            check(q.resolve(ray,entries,world.surfaces,8,start,start+pivot,down,60),"pre-review");
            world.schedule(i,start,down);world.schedule(i,start,down);
        }
        check(!q.resolve(ray,entries,world.surfaces,8,start,start+pivot,down,60),"due while gate unavailable");
    }
    check(world.waiting==64 && world.pending(),"bounded FIFO");
    world.surfaces[4].uncompared++; // current native result got there first
    world.surfaces[7].failed=true;
    for(int i=0;i<64;++i)
    {
        const bool ok=world.take(id,o,d);
        check(id==i && ok==(i!=4 && i!=7),"no stale work");
        if(!ok) continue;
        Surface& s=world.surfaces[id];
        RayHit h;bool inside=false;Detail detail;
        check(world.sample(s,o,d,h,inside,detail,true) && h.hit && h.distance==17,"review geometry");
        RayHit native=h;
        if(i==9) native.hit=false;
        s.observe(o,d,h,native,&detail,inside);
        check(s.failed==(i==9) && !s.due(),"review verdict");
    }
    check(!world.pending(),"reviews drained");
    Surface& probe=world.surfaces[1];
    probe.reused+=13;
    world.schedule(1,Vector(10,20,0),down);
    check(probe.remainingUses()==2 && world.take(id,o,d) && id==1,"advance review");
    RayHit h;bool in=false;Detail detail;
    check(world.sample(probe,o,d,h,in,detail,true),"advance cast");
    probe.observe(o,d,h,h,&detail,in,true);
    check(probe.remainingUses()==15,"early review resets budget");
    for(int k=0;k<15;++k) {check(!probe.due(),"early deadline");++probe.reused;}
    check(probe.due(),"hard deadline");
    world.schedule(1,Vector(10,20,0),down);
    check(world.pending() && world.waiting==1,"ring reuse");
    world.clear();
    check(!world.take(id,o,d),"stale after reset");
    std::puts("PASS frame-end pick review: blocked, bounded, coalesced, obsolete, mismatch, reset");
    world.index.trace(Vector(0,10,0),down,60,ray);
    check(!world.pending() && ray.empty() && world.surfaces.empty(),"reset");
}
static void Calibrated()
{
    Surface s;s.kind=Surface::HULL;
    const Vector d(0,-1,0),p(2,10,2);
    for(int i=0;i<640;++i)
    {
        const double x=10.*i;
        check(s.append(Vector(x,0,0),Vector(x,0,8),Vector(x+8,0,0)),"mesh geometry");
        FaceNormals n={Vector(0,1,0),Vector(0,.8,.6),Vector(.6,.8,0)};
        s.normals.push_back(n);
    }
    s.buildIndex();
    check(s.indexedHull() && !s.direct(),"no inferred trust");
    for(int i=0;i<12;++i)
    {
        const Vector start=p+Vector(.2*i,0,0);
        Detail detail;RayHit hit;bool in=false;size_t budget=8,visits=128;
        check(s.indexedCast(start,d,hit,in,detail,budget,visits) && in && detail.valid && budget==7,"local hierarchy");
        RayHit native=hit;native.localNormal=detail.smooth;
        s.observe(start,d,hit,native,&detail,in);
    }
    check(s.direct(),"not calibrated");
    std::vector<size_t> ids(1,0);std::vector<Entry> entries(1);entries[0].physxGroup=7;
    std::vector<Surface> objects(1,s);LocalRay q;
    check(q.resolve(ids,entries,objects,128,p,p,d,50) && q.normalHits==1 &&
          q.hits[0].localNormal.z>.15,"normal not interpolated");
    const Vector miss(7,10,7),edge(4,10,4.01);
    check(q.resolve(ids,entries,objects,128,miss,miss,d,50) && q.misses==1,"clear line");
    check(!q.resolve(ids,entries,objects,128,edge,edge,d,50),"edge was accepted");
    size_t budget=0,visits=1024;Detail detail;RayHit h;bool in=false;
    check(!s.indexedCast(p,d,h,in,detail,budget,visits),"face truncation");
    budget=128;visits=0;
    check(!s.indexedCast(p,d,h,in,detail,budget,visits),"node truncation");
    budget=128;visits=512;
    check(s.indexedCast(p,d,h,in,detail,budget,visits),"query failed");
    s.observe(p,d,h,h,&detail,in);
    check(s.badNormals && !s.direct() && s.trusted(),"bad normals");
    objects[0]=s;
    check(!q.resolve(ids,entries,objects,128,p,p,d,50),"bad normal leaked");
    MouseDistances order;
    check(q.resolve(ids,entries,objects,128,p,p,d,50,&order),"distance lost");
}
// A pitched floor is sampled at the current foot XZ. Navigation is
// compared with the actual surface, independent of animation lag.
static void RigidFloor()
{
    DeckSupportLayer::Floor floor;
    floor.usable=true;floor.geometry.kind=Surface::MESH;
    const Vector a(-40,16,536),b(-40,-48,626),c(40,16,536),d(40,-48,626);
    check(floor.geometry.append(a,b,c) && floor.geometry.append(b,d,c),"ramp triangles");
    floor.geometry.buildIndex();
    const Vector feet(-20.66,-45.07,608.55);
    double y=0;
    check(floor.sample(feet,y) && fabs(y+35.594)<.01,"ramp under animation offset");
    const Vector top(feet.x,y,feet.z);
    check(DeckSupportLayer::navigable(top,top+Vector(1.4,3.1,-1.1)) &&
        !DeckSupportLayer::navigable(top,top+Vector(0,20,0)) &&
        !DeckSupportLayer::navigable(top,top+Vector(7,0,0)),"live navigation layer");
    check(!floor.sample(Vector(41,-45,608),y) && !floor.sample(feet-Vector(0,220,0),y) &&
        !floor.sample(feet+Vector(0,40,0),y),"unsupported or wrong floor");
    DeckRigid::Matrix unit={{1,0,0,0,1,0,0,0,1}};
    floor.axes=unit;
    check(floor.poseMatches(Vector(),unit) && !floor.poseMatches(Vector(0,1,0),unit) &&
        !floor.poseMatches(Vector(),unit.rotated(DeckRigid::Transform(Vector(),Vector(),.1))),"shape slip");
    floor.usable=false;check(!floor.sample(feet,y),"retired collider");
    puts("PASS rigid floor: stairs, height separation, edge, drift and invalidation");
}
static void Floors()
{
    DeckSupportLayer::Atlas a;DeckSupportLayer::Contact c;
    a.reset(88);c.generation=a.generation;c.face=3;c.shift=4;c.floor=2;
    c.feet=Vector(10,2,4);c.y=2;
    check(c.current(a,4,3,2) && c.unchanged(c.feet) && c.agrees(2.01,2.005),"support");
    check(!c.current(a,5,3,2),"step mismatch");
    check(!c.current(a,4,4,2) && !c.current(a,4,3,1) &&
        !c.unchanged(c.feet+Vector(.05,0,0)) && !c.agrees(2.02,1.98),"face, layer, motion or error");
    a.reset(89);check(!c.current(a,4,3,2),"stale token");
    DeckSupportLayer::Audit audit;
    audit.observe(1);audit.observe(1);check(audit.due(),"same frame promoted");
    audit.observe(2);check(!audit.due(),"independent observation not counted");
    audit.uses=7;check(audit.due(),"expired audit");
    audit=DeckSupportLayer::Audit();check(audit.due(),"credit after disagreement");
}
static void vessel()
{
    DeckBodyFrame::Heading<int> body;
    float q[4]={1,0,0,0};
    double requested=0,peak=0,step=0;
    for(int i=0;i<180000;++i)
    {
        const double command=(i%21==0)?0:(i<120000?.0011527:-.00129);
        if(i%32==0)
            check(body.stage(1,33,q,.005,step),"rejected transaction");
        check(body.stage(1,33,q,command,step) && body.reused==(i!=0),"body rebase");
        requested+=command;
        check(fabs(step-command)<1e-6,"turn correction");
        std::memcpy(q,body.output(),16);body.publish();
        peak=(std::max)(peak,fabs(q[0]-cos(.5*requested)));
        peak=(std::max)(peak,fabs(q[2]-sin(.5*requested)));
    }
    check(peak<1e-7 && body.stage(1,34,q,.001,step) && !body.reused,"absolute wrap");
    body.publish();
    q[0]=1;q[2]=0;
    check(body.stage(1,34,q,.001,step) && !body.reused,"external change");
    q[2]=1;
    check(!body.stage(1,34,q,.001,step),"nonunit quaternion");
    DeckCruise::Controller live,exact;
    const Vector start(-42000,1250,-38800),axis(.33,0,1);
    Vector p=start,t=start,tmp;
    check(live.start(DeckDrive::MANUAL,start,axis,Vector(),20,0),"manual controls");
    exact=live;
    check(live.setAltitude(start,1300,.04,false) && exact.setAltitude(start,1300,.04,false),"low lift");
    for(int i=0;i<50000;++i)
    {
        live.manualVelocity(p,axis*.13);exact.manualVelocity(t,axis*.13);
        check(live.tick(.0015,false,tmp) && exact.tick(.0015,false,t),"manual tick");
        p=DeckLocalMotion::rounded(tmp);live.reconcile(p);
    }
    const Vector err=p-t;
    check(err.dot(err)<.003*.003 && fabs(t.y-1253)<1e-7,"low-speed drift");
    live.reconcile(start);live.tick(.0015,false,p);
    check((p-start).dot(p-start)<.001,"external warp ignored");
    printf("PASS vessel pose: 180000 turns peak %.10g, 50000 low speed steps error %.8f, rejection and native edit\n",peak,sqrt(err.dot(err)));
}
int main()
{
    try { LocalWorld();Calibrated();Floors();RigidFloor();vessel();puts("PASS ship query world: 64 fixtures, 640 facets, normals, occlusion, budgets, support and invalidation");return 0; }
    catch(const std::exception& e) { printf("FAIL local scene: %s\n",e.what());return 1; }
}
