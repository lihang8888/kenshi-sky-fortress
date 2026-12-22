// SPDX-License-Identifier: GPL-3.0-or-later
#include "DeckCargo.h"
#include "DeckSurface.h"
#include "DeckCrewFrame.h"
#include "DeckWorkPolicy.h"
#include <iostream>
#include <stdexcept>
#include <limits>
using MovementControls::Vector;
using DeckRigid::Transform;
static void check(bool ok,const char* why) { if(!ok) throw std::runtime_error(why); }
static Transform pose(int i)
{ return Transform(Vector(),Vector(-33621+i*.375,463+100*sin(i*.003),-38794+i*.1),i*.0013); }
static void ship()
{
    DeckCargo::Anchor object;
    DeckCrewFrame::Anchor member;
    const Transform first=pose(0);
    const Vector p=first.point(Vector(500,16,-480));
    Vector q=p,body=p+Vector(0,.125,0),node=p;
    check(!object.bind(first,p,body,node,false,.1) && !object.bind(first,p,body,node,true,10),"no airborne adoption");
    check(object.bind(first,p,body,node,true,.1),"onboard item");
    DeckCrewFrame::Feet f={p,p,p};f=f.rounded();
    const Vector basis=first.inverse().point(f.movement);
    double worst=0;
    for(int i=0;i<108000;++i)
    {
        const Transform a=pose(i),b=pose(i+1),delta(a.after,b.after,b.angle-a.angle);
        const DeckLocalMotion::Frame frame(a.after,a.angle,b.after,b.angle);
        check(member.stage(frame,delta,7,i,f,f.movement) && member.reused==(i!=0),"crew basis");
        if(i==1) check(member.stage(frame,delta,7,i,f,f.movement) && member.reused,"uncommitted retry");
        f=member.after;member.publish(7,i+1);
        Vector x,y,z;
        check(object.project(b,q,body,x,y,z),"cargo travel");
        object.expected=q=x;object.expectedActor=body=y;node=z;
        const Vector err=f.movement-b.point(basis);
        worst=(std::max)(worst,sqrt(err.dot(err)));
        check(DeckLocalMotion::same(q,f.movement) && worst<.006,"relative drift");
    }
    const Transform a=pose(108000),b=pose(108001),delta(a.after,b.after,b.angle-a.angle);
    const DeckLocalMotion::Frame frame(a.after,a.angle,b.after,b.angle);
    f.movement.x+=.25;f.native.x+=.25;
    check(member.stage(frame,delta,7,108000,f,f.movement) && !member.reused,"player edit");
    check(!member.stage(frame,delta,7,108000,f,p),"unrelated support");
    Vector x,y,z;
    check(!object.project(b,q+Vector(0,1,0),body,x,y,z),"item native change");
    check(!object.project(b,q,body+Vector(1,0,0),x,y,z),"actor native change");
    check(!object.project(first,q,body,x,y,z),"late warp");
    std::cout<<"crew and cargo: 108000 poses, max error "<<worst<<"\n";
}
static void save()
{
    DeckCargo::Record r;r.uid="water";r.type="1914-gamedata.base";r.quantity=839;
    r.local=Vector(4.125,16.625,9.75);r.id.type=1;r.id.index=10;r.id.serial=100;
    std::vector<DeckCargo::Record> rows(1,r),out;
    const std::string encoded=DeckCargo::encode("ship",rows);
    check(DeckCargo::decode("ship",encoded,out) && out.size()==1 && out[0].quantity==839 &&
        DeckLocalMotion::same(out[0].local,r.local),"stack round trip");
    check(!DeckCargo::decode("second",encoded,out) && out.empty(),"stale save");
    for(size_t i=0;i<encoded.size()-1;++i)
    {
        std::string changed=encoded;changed[i]^=7;
        check(!DeckCargo::decode("ship",changed,out),"corruption");
    }
    const Vector native(8,130,7),goal(8,120,7);
    check(DeckCargo::mayRestore(r,r.uid,r.type,839,native,goal) &&
        !DeckCargo::mayRestore(r,r.uid,r.type,838,native,goal) &&
        !DeckCargo::mayRestore(r,r.uid,"other",839,native,goal) &&
        !DeckCargo::mayRestore(r,"other",r.type,839,native,goal) &&
        !DeckCargo::mayRestore(r,r.uid,r.type,839,native,goal+Vector(1,0,0)) &&
        !DeckCargo::mayRestore(r,r.uid,r.type,839,native,goal+Vector(0,100,0)),
        "wrong stack, moved and picked-up cargo left native");
    rows.push_back(r);
    check(!DeckCargo::decode("ship",DeckCargo::encode("ship",rows),out),"ambiguous stack");
    rows.resize(1);rows[0].local.y=1e9;
    check(!DeckCargo::decode("ship",DeckCargo::encode("ship",rows),out),"unsafe position");
    rows.clear();check(DeckCargo::decode("ship",DeckCargo::encode("ship",rows),out) && out.empty(),"empty deck");
}
static void surfaces()
{
    using namespace DeckSurface;
    Surface a;a.kind=Surface::BOX;a.axes[0]=Vector(1,0,0);a.axes[1]=Vector(0,1,0);a.axes[2]=Vector(0,0,1);a.half=Vector(4,1,3);
    const Vector d(0,-1,0);
    for(int i=0;i<12;++i)
    {
        const Vector p(i*.2,5,0);bool inside=false;
        const RayHit h=a.cast(p,d,inside);
        check(h.hit && inside && !a.canUse(h,inside,8),"native calibration");
        a.observe(p,d,h,h);
    }
    bool inside=false;
    RayHit h=a.cast(Vector(0,5,0),d,inside);
    check(a.canUse(h,inside,8) && !a.canUse(h,inside,4.01),"occlusion");
    a.remember(Vector(0,5,0),d,h);
    RayHit second;
    check(a.repeat(Vector(0,5,0),d,second) && second.distance==4 &&
        !a.repeat(Vector(0,5,.001),d,second),"immutable exact ray");
    h=a.cast(Vector(3.999,5,0),d,inside);
    check(!inside && !a.canUse(h,inside,8),"silhouette");
    a.observe(Vector(0,5,0),d,h,RayHit());check(!a.ready(),"mismatch disables");
    Surface m;m.kind=Surface::MESH;
    check(m.append(Vector(),Vector(0,0,1),Vector(1,0,0)),"mesh");
    check(!m.cast(Vector(.75,5,.75),d,inside).hit,"empty corner of bounds");
    h=m.cast(Vector(.25,5,.25),d,inside);check(h.hit && h.distance==5 && !m.canUse(h,inside,8),"mesh stays native");
}
int main()
{
    try { ship();save();surfaces();std::cout<<"PASS DeckSpace: cargo, crew, surface and save boundaries\n";return 0; }
    catch(const std::exception& e) { std::cerr<<"FAIL DeckSpace "<<e.what()<<"\n";return 1; }
}
