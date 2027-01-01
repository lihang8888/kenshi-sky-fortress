// SPDX-License-Identifier: GPL-3.0-or-later
#include "DeckChildMotion.h"
#include "DeckSurface.h"
#include <cstdio>
using MovementControls::Vector;
using namespace DeckOrientation;
static void check(bool ok,const char* s) { if(!ok) throw std::runtime_error(s); }
static void angles()
{
    BasisRotation shared;
    const double values[]={0,.2,.2,.20000000000001,-.4,0,3.14,-3.14};
    for(int k=0;k<8;++k)
    {
        const DeckRigid::Transform ref(Vector(),Vector(),values[k]);
        const DeckRigid::Transform& actual=shared.get(values[k]);
        check(actual.angle==ref.angle && actual.c==ref.c && actual.s==ref.s,"shared angle precision");
    }
    Batch<int> batch;
    DeckLocalMotion::Scope<int> id;id.ship=1;id.voyage=12;
    unsigned char node[512]={};
    const float original[]={.8f,.6f,0,0};
    const float identity[]={1,0,0,0,1,0,0,0,1};
    memcpy(node+0xB0,original,16);memcpy(node+0x18C,identity,36);
    double peak=0,heading=0;
    unsigned int reuse=0;
    for(int i=0;i<108000;++i)
    {
        const double step=i<60000?.0023145:-.002061;
        const double next=atan2(sin(heading+step),cos(heading+step));
        Frame f(Vector(),heading,Vector(),next);
        DeckRigid::Transform t(Vector(),Vector(),step);
        DeckChildMotion::UsageNodeState ns;
        check(DeckChildMotion::CaptureUsageNode(node,ns),"bad orientation");
        for(int pass=(i%1024==0)?0:1;pass<2;++pass)
        {
            batch.begin(id,f,step,2);
            const Result& r=batch.add(3,4,USAGE,ns.orientation,ns.rotation);
            check(r.valid && r.hasAxes && batch.reused==unsigned(i!=0),"failed projected node");
            const Result& m=batch.add(3,2,MOUNT,ns.orientation);
            check(m.valid && !memcmp(m.q,r.q,16),"mount disagreement");
            DeckChildMotion::ApplyUsageNode(ns,t,true,NULL,NULL,&r);
            if(!pass) { DeckChildMotion::RestoreUsageNode(ns);continue; }
            float q[4],a[9];memcpy(q,node+0xB0,16);memcpy(a,node+0x18C,36);
            double dot=0;
            for(int j=0;j<4;++j) dot+=double(ns.orientation[j])*q[j];
            check(dot>.99999,"hemisphere changed");
            const double sign=q[0]<0?-1:1;
            peak=(std::max)(peak,fabs(q[0]*sign-.8*cos(.5*next)));
            peak=(std::max)(peak,fabs(q[2]*sign-.8*sin(.5*next)));
            peak=(std::max)(peak,fabs(a[2]-sin(next)));
            peak=(std::max)(peak,fabs(a[0]-cos(next)));
            reuse+=batch.reused;batch.publish();
        }
        heading=next;
    }
    check(peak<2e-7,"orientation drift");
    Frame f(Vector(),heading,Vector(),heading+.001);
    batch.begin(id,f,.001,1);
    check(batch.add(3,4,USAGE,original,identity).valid && batch.rebased==1,"native edit");
    float invalid[4]={0};
    check(!batch.add(3,2,MOUNT,invalid).valid,"zero quaternion");
    float actual[4];memcpy(actual,node+0xB0,16);
    ++id.voyage;batch.begin(id,f,.001,1);batch.add(3,4,USAGE,actual,node+0x18C);
    check(batch.rebased==1 && !batch.reused,"voyage isolation");
    --id.voyage;batch.begin(id,f,.001,1);batch.add(3,5,USAGE,actual,node+0x18C);
    check(!batch.reused,"node replacement");
    batch.begin(id,f,.08,1);
    check(!batch.add(3,4,USAGE,actual,node+0x18C).valid,"inconsistent turn");
    printf("PASS anchored rotations: 108000 turns, %u reused, peak %.10g, edit, rollback and wrap\n",reuse,peak);
}
static void physical()
{
    RigidBatch<int> batch;
    DeckLocalMotion::Scope<int> scope;scope.ship=1;
    const float identity[]={1,0,0,0,1,0,0,0,1};
    DeckRigid::Matrix current,next;memcpy(current.value,identity,36);
    double heading=0,peak=0;
    unsigned int total=0;
    for(int i=0;i<108000;++i)
    {
        const double step=.002061;
        const double after=atan2(sin(heading+step),cos(heading+step));
        Frame f(Vector(),heading,Vector(),after);
        const DeckRigid::Transform delta(Vector(),Vector(),step);
        if(i%253==0)
        {
            batch.begin(scope,f,true,1);
            check(batch.project(0,3,5,current,delta,next),"discarded turn");
        }
        batch.begin(scope,f,true,1);
        check(batch.project(0,3,5,current,delta,next),"physical projection");
        total+=batch.reused;
        batch.publish();current=next;
        peak=(std::max)(peak,fabs(next.value[2]-sin(after)));heading=after;
    }
    check(total==107999 && peak<1e-7,"physical drift");
    Frame f(Vector(),heading,Vector(),heading+.001);
    const DeckRigid::Transform delta(Vector(),Vector(),.001);
    batch.begin(scope,f,false,1);
    check(batch.project(0,3,5,current,delta,next) && !batch.reused,"source replaced");
    batch.begin(scope,f,true,1);
    check(batch.project(0,3,6,current,delta,next) && !batch.reused,"actor replaced");
    batch.begin(scope,f,true,1);
    check(!batch.project(0,3,5,current,DeckRigid::Transform(),next),"angle budget");
    printf("PASS anchored physical rotation: %u reused, peak %.10g and token checks\n",total,peak);
}
struct Entry { unsigned int physxGroup; };
static void mouse()
{
    using namespace DeckSurface;
    Surface s;s.kind=Surface::HULL;
    check(s.append(Vector(),Vector(0,0,30),Vector(30,0,0)),"face");
    const Vector p(2,20,3),d(0,-1,0);
    for(int i=0;i<12;++i)
    {
        const Vector o=p+Vector(i,0,0);bool in=false;
        RayHit h=s.cast(o,d,in),smoothed=h;smoothed.localNormal=Vector(.6,.8,0);
        check(h.hit && in,"hull");s.observe(o,d,h,smoothed);
    }
    check(s.smooth==12 && s.trusted(),"convex calibration");
    std::vector<size_t> ids(1,0);std::vector<Surface> shapes(1,s);std::vector<Entry> entries(1);
    entries[0].physxGroup=8;
    MouseDistances list;LocalRay q;
    check(!q.resolve(ids,entries,shapes,256,p,p,d,100),"synthetic normal");
    list.count=1;list.distances[0]=19.99f;
    check(!q.resolve(ids,entries,shapes,256,p,p,d,100,&list),"external tie");
    list.distances[0]=2;
    check(q.resolve(ids,entries,shapes,256,p,p,d,100,&list) && q.convex==1,"mouse distance");
    const Vector edge(.001,20,3);
    check(!q.resolve(ids,entries,shapes,256,edge,edge,d,100,&list),"edge");
    Surface& m=shapes[0];m.kind=Surface::MESH;m.checks=24;m.reused=8;
    RayHit h;h.hit=true;h.distance=20;
    m.remember(p,d,h);
    check(!m.audit() && !m.peek(p,d,h),"audit gate");
    ++m.uncompared;m.remember(p,d,h);
    check(m.repeat(p,d,h),"capped geometry cache froze");
    m=Surface();m.kind=Surface::BOX;m.half=Vector(1,1,1);m.checks=12;m.hits=5;
    m.axes[0]=Vector(1,0,0);m.axes[1]=Vector(0,1,0);m.axes[2]=Vector(0,0,1);
    check(q.resolve(ids,entries,shapes,256,p,p,d,100) && q.misses==1 && !q.hits[0].hit,"clear miss");
    check(!m.separated(Vector(1.01,20,0),d),"grazing miss");
    m.axes[1]=m.axes[0];check(!m.separated(p,d),"invalid basis");
    puts("PASS mouse depth, normal separation, grazing, cached audit and external tie");
}
int main()
{
    try { angles();physical();mouse();return 0; }
    catch(const std::exception& ex) { printf("FAIL rotation test: %s\n",ex.what());return 1; }
}
