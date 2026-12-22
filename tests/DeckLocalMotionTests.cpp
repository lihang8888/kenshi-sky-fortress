// SPDX-License-Identifier: GPL-3.0-or-later
#include "DeckApproach.h"
#include "DeckMountFrame.h"
#include <iostream>
#include <limits>
#include <new>
using namespace DeckLocalMotion;
using DeckInteractionFrame::gap;
using DeckChildMotion::UsageNodeState;
static void check(bool ok,const char* message)
{
    if(!ok) { std::cerr<<"FAIL DeckLocalMotion "<<message<<std::endl;std::exit(1); }
}
static Transform pose(int i)
{
    const double a=i*.0023;
    Vector origin(-30359.1+740*sin(a*.46),1840.14+130*sin(a*.21),13553.8+640*cos(a*.46));
    return Transform(Vector(),rounded(origin),atan2(sin(a),cos(a)));
}
static Frame frame(const Transform& a,const Transform& b,const Vector& origin=Vector())
{ return Frame(a.after,a.angle,b.after,b.angle,origin); }

static void invalidation()
{
    Scope<int> scope;Batch<int> batch;
    const Vector a(30000,5,-12000),b=a+Vector(.5,0,1),c=b+Vector(1,2,3);
    Frame first(a,0,b,.03),next(b,.03,c,.06);
    Vector p=a+Vector(128,3,87);
    batch.begin(scope,first);
    batch.add(first,3,11,BUILDING,p,Transform(a,b,.03).point(p));
    p=batch.output(0);batch.publish(first);
    Vector ordinary=Transform(b,c,.03).point(p);
    batch.begin(scope,next);batch.add(next,3,11,BUILDING,p,ordinary);
    check(batch.reused==1,"normal reuse");
    // Simulate a failed flight step. No publish. Native input returns to p.
    batch.begin(scope,next);batch.add(next,3,11,BUILDING,p,ordinary);
    check(batch.reused==1,"rollback preserved last committed basis");
    for(int i=0;i<7;++i) {
        Scope<int> edited=scope;
        if(i==0) ++edited.ship;
        if(i==1) ++edited.voyage;
        if(i==2) ++edited.children;
        if(i==3) ++edited.nodes;
        batch.begin(edited,next);
        batch.add(next,i==4?4:3,i==5?12:11,i==6?MARKER:BUILDING,p,ordinary);
        check(batch.rebased==1,"invalidated owner / epoch / channel");
    }
    Vector edit=p+Vector(1./512,0,0);
    batch.begin(scope,next);batch.add(next,3,11,BUILDING,edit,Transform(b,c,.03).point(edit));
    check(batch.rebased==1 && same(batch.output(0),rounded(Transform(b,c,.03).point(edit))),"one float edit wins");
    batch.begin(scope,next);batch.add(next,3,11,BUILDING,p,ordinary,false);
    check(batch.rebased==1,"changed native lifetime");
    batch.begin(scope,next);
    check(same(batch.add(next,3,11,BUILDING,p,ordinary+Vector(3,0,0)),ordinary+Vector(3,0,0)) &&
          batch.bypassed==1,"correction limit");
    batch.add(next,3,12,ACTOR,b+Vector(5000,0,0),ordinary);
    check(batch.bypassed==2 && same(batch.output(1),ordinary),"far actor fallback");
    batch.add(next,3,13,ACTOR,Vector(std::numeric_limits<double>::quiet_NaN(),0,0),ordinary);
    batch.add(next,3,14,ACTOR,p,Vector(std::numeric_limits<double>::infinity(),0,0));
    check(batch.bypassed==4,"nonfinite samples never cached");
    batch.clear();batch.begin(scope,next);batch.add(next,3,11,BUILDING,p,ordinary);
    check(!batch.reused,"release clears state");
}

// Recreate both legal alignments of the VS100 x64 result slot. Also
// check the 12-byte native inputs at offsets not aligned to a double.
static void goalAlignment()
{
    using DeckApproach::Goals;
    unsigned char bytes[sizeof(Goals)+64];
    const size_t offset=16-(reinterpret_cast<size_t>(bytes)&15);
    const Vector task(-43210.625,688.25,-30411.5);
    for(size_t k=0;k<=8;k+=8)
    {
        std::memset(bytes,0x5a,sizeof(bytes));
        unsigned char* p=bytes+offset+k;
        Goals* g=new(p) Goals;
        check((reinterpret_cast<size_t>(g)&15)==k,"goal test alignment");
        float points[11]={0,1,2,3,4,5,6,7,8,9,0};
        float* d=points+1;float* path=d+3;float* native=path+3;
        g->capture(task,d,path,native);
        check(same(g->task,task) && same(g->destination,Vector(1,2,3)) &&
            same(g->path,Vector(4,5,6)) && same(g->native,Vector(70,80,90)) &&
            g->sameMovement(d,path,native),"goal capture and direct commit");
        for(int i=1;i<=9;++i) {
            points[i]+=1;
            check(!g->sameMovement(d,path,native),"late movement edit");
            points[i]-=1;
        }
        check(p[-1]==0x5a && p[sizeof(Goals)]==0x5a,"goal capture bounds");
        g->~Goals();
    }
    std::cout<<"PASS goal capture and commit at 0 and 8 mod 16"<<std::endl;
}

static void conflict()
{
    DeckApproach::Plan<int> plan;DeckApproach::Goals g;
    Scope<int> scope;Transform d;Frame f=frame(d,d);
    UsageNodeState n[2];n[0].node=&n[0];n[1].node=&n[1];
    const Vector left(-2,0,0),right(2,0,0);
    store(n[0].position,left);store(n[1].position,right);
    g.task=g.destination=g.path=g.native=left;
    check(plan.stage(scope,f,d,1,1,n,2,g),"consistent endpoints");
    DeckApproach::Goals edited=g;edited.path=right;
    float dest[3],path[3],native[3];
    store(dest,edited.destination);store(path,edited.path);store(native,edited.native*0.1);
    check(!plan.before.sameMovement(dest,path,native),"late path edit");
    check(!plan.stage(scope,f,d,1,1,n,2,edited),"conflicting path");
    edited=g;edited.task=Vector();
    check(!plan.stage(scope,f,d,1,1,n,2,edited),"ambiguous task");
    edited=g;edited.native=Vector(100,0,0);
    check(!plan.stage(scope,f,d,1,1,n,2,edited),"remote native goal");
    check(!plan.stage(scope,f,d,1,0,n,2,g),"no current action");
    edited=g;edited.destination.y=std::numeric_limits<double>::infinity();
    check(!plan.stage(scope,f,d,1,1,n,2,edited),"nonfinite destination");
    const Vector base(-33621,463,-38794);
    const Frame ship(base,0,base+Vector(2,1,3),0.25);
    const Transform move(base,base+Vector(2,1,3),0.25);
    store(n[0].position,base+left);store(n[1].position,base+right);
    g.destination=g.path=g.native=base+left;
    g.task=Vector();
    check(plan.stage(scope,ship,move,1,1,n,2,g) && !plan.writeTask &&
        same(plan.after.task,Vector()) && gap(plan.after.destination,move.point(g.destination))<0.005,
        "remote object task keeps original location; navigation follows deck");
    g.task=base+right;
    check(!plan.stage(scope,ship,move,1,1,n,2,g),"conflicting onboard task remains native");
    g.task=Vector();g.native=base+right;
    check(!plan.stage(scope,ship,move,1,1,n,2,g),"remote task cannot override conflicting nav");
    g.native=g.destination;g.task.x=std::numeric_limits<double>::quiet_NaN();
    check(!plan.stage(scope,ship,move,1,1,n,2,g),"invalid task cannot stand in for object");
}

static void voyage()
{
    const Vector bench(327.75,14.25,-294.5),seat=bench-Vector(2,0,0),center=seat+Vector(0,1,.25);
    const Vector prop=bench+Vector(.5,2,1),mesh=bench+Vector(.125,.25,0);
    const Vector task=seat+Vector(.5,0,0),goal=seat+Vector(-.25,0,.125);
    const Vector path=seat+Vector(-.5,0,0),nav=seat+Vector(0,0,.25);
    const Transform initial=pose(0);
    Vector building=rounded(initial.point(bench)),actor=rounded(initial.point(prop));
    Vector origin(-30000,0,13000),rendered=rounded(initial.point(mesh)-origin);
    unsigned char raw[0x1B0]={};
    store(raw+0x48,initial.point(seat));store(raw+0x174,initial.point(center));
    const float q[4]={1,0,0,0},r[9]={1,0,0,0,1,0,0,0,1};
    std::memcpy(raw+0xB0,q,sizeof(q));std::memcpy(raw+0x18C,r,sizeof(r));
    DeckApproach::Plan<int> plan;DeckApproach::Goals g;
    g.task=rounded(initial.point(task));g.destination=rounded(initial.point(goal));
    g.path=rounded(initial.point(path));g.native=rounded(initial.point(nav)*.1)*10;
    Scope<int> scope;Batch<int> sim,visual;
    double pair=0,collider=0,render=0,approach=0,box=0;
    int renders=0;
    for(int i=1;i<=108000;++i) {
        const Transform a=pose(i-1),b=pose(i),delta(a.after,b.after,.0023);
        Frame f=frame(a,b);sim.begin(scope,f);
        UsageNodeState n;check(DeckChildMotion::CaptureUsageNode(raw,n),"capture");
        const Vector p=load(n.position),ob=load(n.center);
        sim.add(f,1,11,BUILDING,building,delta.point(building));
        sim.add(f,1,12,USE_POINT,p,delta.point(p));
        sim.add(f,1,12,USE_CENTER,ob,delta.point(ob));
        sim.add(f,1,13,ACTOR,actor,delta.point(actor));
        check(!sim.bypassed && (i==1 || sim.reused==4),"continuous simulation reuse");
        check(plan.stage(scope,f,delta,1,22,&n,1,g),"approach");
        DeckChildMotion::ApplyUsageNode(n,delta,true,&sim.output(1),&sim.output(2));
        building=sim.output(0);actor=sim.output(3);g=plan.after;
        float havok[4]={0,0,0,417.5f};store(havok,g.native*.1);
        check(havok[3]==417.5f && same(load(havok)*10,g.native),"Havok units and fourth float");
        sim.publish(f);plan.publish(f);
        const Vector actual=load(raw+0x48);
        pair=(std::max)(pair,gap(actual-building,b.direction(seat-bench)));
        box=(std::max)(box,gap(load(raw+0x174)-actual,b.direction(center-seat)));
        collider=(std::max)(collider,gap(actor-building,b.direction(prop-bench)));
        approach=(std::max)(approach,gap(g.destination-actual,b.direction(goal-seat)));
        approach=(std::max)(approach,gap(g.native-actual,b.direction(nav-seat)));
        approach=(std::max)(approach,gap(g.path-actual,b.direction(path-seat)));
        approach=(std::max)(approach,gap(g.task-actual,b.direction(task-seat)));
        if(i%4==0) {
            if(i==54000) { Vector old=origin;origin=Vector(-29700,0,14000);rendered=rounded(rendered+old-origin); }
            const Transform start=pose(i-4);
            const Frame vf=frame(start,b,origin);
            Transform rd(start.after-origin,b.after-origin,.0023*4);
            visual.begin(scope,vf);visual.add(vf,1,44,RENDER,rendered,rd.point(rendered));
            check(!visual.bypassed && (i==4 || i==54000?visual.rebased==1:visual.reused==1),"renderer origin");
            rendered=visual.output(0);visual.publish(vf);++renders;
            render=(std::max)(render,gap(rendered+origin-building,b.direction(mesh-bench)));
        }
    }
    std::cout<<"LOCAL_MOTION steps=108000 renders="<<renders<<" maxPair="<<pair<<" maxBox="<<box
        <<" maxActor="<<collider<<" maxVisual="<<render<<" maxApproach="<<approach<<std::endl;
    check(pair<.004 && box<.004 && collider<.004 && render<.004 && approach<.006,"long voyage coherence");
}
static void mounts()
{
    DeckMountFrame::Anchor committed;
    Vector building=rounded(pose(0).point(Vector(210,16,147)));
    Vector incremental=rounded(building+Vector(18.25,23.5,-31.75));
    const Vector offset=incremental-building;
    unsigned char raw[0x148]={0};
    store(raw+0x48,incremental);
    const float w=1;std::memcpy(raw+0xB0,&w,4);
    double oldPeak=0,peak=0,renderPeak=0;
    Vector origin;
    for(int i=1;i<=108000;++i)
    {
        const Transform a=pose(i-1),b=pose(i);
        const Transform delta(a.after,b.after,.0023);
        const Frame f=frame(a,b);
        const Vector next=rounded(delta.point(building));
        incremental=rounded(delta.point(incremental));
        const Vector ideal=b.direction(offset);
        oldPeak=(std::max)(oldPeak,gap(incremental-next,ideal));
        DeckChildMotion::LocationNodeState state;
        check(DeckChildMotion::CaptureLocationNode(raw,state),"read mount");
        const Vector p=load(state.position);
        DeckMountFrame::Anchor staged;
        check(staged.project(committed,f,1,building,next,p,delta.point(p)),"mount projection");
        if(i==54000)
        {
            unsigned char before[sizeof(raw)];std::memcpy(before,raw,sizeof(raw));
            DeckChildMotion::ApplyLocationNode(state,delta,true,&staged.expected);
            DeckChildMotion::RestoreLocationNode(state);
            check(!std::memcmp(before,raw,sizeof(raw)) && same(committed.expected,p),"mount rollback");
            origin=Vector(-30400,0,13000);
        }
        DeckChildMotion::ApplyLocationNode(state,delta,true,&staged.expected);
        committed=staged;
        building=next;
        const Vector point=load(raw+0x48);
        peak=(std::max)(peak,gap(point-building,ideal));
        if(i%4==0)
        {
            Vector marker;
            check(DeckMountFrame::rendererPoint(point,origin,marker),"marker readback");
            renderPeak=(std::max)(renderPeak,gap(marker+origin-building,ideal));
        }
    }
    check(peak<.004 && renderPeak<.004 && oldPeak>peak,"bounded mount offset drift");
    const Transform last=pose(108000);
    const Frame stationary=frame(last,last);
    const Vector edit=load(raw+0x48)+Vector(1,0,0);
    DeckMountFrame::Anchor fresh;
    check(fresh.project(committed,stationary,1,building,building,edit,edit) &&
        same(fresh.expected,edit),"native edit wins");
    check(!fresh.project(committed,stationary,1,building,building,edit,edit+Vector(.03,0,0)),
        "excessive correction blocked");
    Vector out;
    check(!DeckMountFrame::rendererPoint(edit,Vector(0,std::numeric_limits<double>::quiet_NaN(),0),out),
        "invalid origin");
    std::cout<<"MOUNT_FRAME steps=108000 frames=27000 incrementalPeak="<<oldPeak
        <<" projectedPeak="<<peak<<" renderPeak="<<renderPeak<<std::endl;
}
int main()
{
    goalAlignment();invalidation();conflict();voyage();mounts();
    std::cout<<"PASS DeckLocalMotionTests"<<std::endl;
    return 0;
}
