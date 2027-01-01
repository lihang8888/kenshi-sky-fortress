// SPDX-License-Identifier: GPL-3.0-or-later
#include "DeckPlacementSnap.h"
#include <cstdio>
#include <vector>
#include <limits>
#include <stdexcept>
static void check(bool ok) { if(!ok) throw std::runtime_error("battery policy"); }
struct MockJoint
{
    int rotationFunction;
    MovementControls::Vector rotAxis;
    MockJoint(int f,double x,double y):rotationFunction(f),rotAxis(x,y,0){}
    bool isRotatingEnt(){return rotationFunction!=0;}
};
struct MockPreview { void* isIndoors; bool indoorsOK,nodesOk; int calls; bool result,room; };
static bool nativeVerify(MockPreview* p)
{
    check(!p->isIndoors);
    ++p->calls;
    p->nodesOk=true;
    p->indoorsOK=!p->room;
    if(p->room) p->isIndoors=p;
    return p->result;
}
struct MockMount:MockPreview
{
    int* snappedTo;
    int* contact;
    int floorNum;
    bool isCurrentlySnapped,collisionOK,matchSlope;
    double x,z,yaw;
};
static bool nativeMount(MockMount* p)
{
    ++p->calls;
    p->indoorsOK=p->nodesOk=true;
    p->collisionOK=p->isCurrentlySnapped && p->snappedTo==p->contact;
    return true; // native vertical clearance is independent of collisionOK
}
int main(){
 using namespace SkyBattery;
 using namespace DeckPlacementSnap;
 MockJoint ring(5,0,1),tilt(5,1,0),rotor(1,0,0),lamp(0,0,0);
 MockJoint *parts[]={&ring,&tilt,&lamp,&rotor},*a=NULL,*b=NULL;
 int order[]={0,1,2,3};
 do {
    std::vector<MockJoint*> list;
    for(int j=0;j<4;++j) list.push_back(parts[order[j]]);
    check(findJoints(list,5,a,b) && a==&ring && b==&tilt);
    list.push_back(&ring);
    check(!findJoints(list,5,a,b));
 }while(std::next_permutation(order,order+4));
 std::puts("PASS independent barrel rotor: 24 part orders and duplicate joint rejection");
 // Sweep through the nadir at every vessel heading, then reverse.
 double worst=0;
 for(int k=0;k<360;++k){
    const double heading=k*.017453292519943295;
    using MovementControls::Vector;
    const Vector h(sin(heading),0,cos(heading));
    Vector axis=h,f=h;
    Turn out;
    for(int j=0;j<=400;++j){
        const double z=fabs(200.-j)-100.;
        const Vector target=h*z+Vector(0,-320,0);
        check(track(axis,f,target,j?.01:2.,out));
        axis=Vector(sin(out.yaw),0,cos(out.yaw));
        check(axis.dot(h)>.999999 && out.remaining<.00001);
        f=axis*cos(out.pitch)+Vector(0,-sin(out.pitch),0);
        const Vector diff=f-target*(1./sqrt(target.dot(target)));
        worst=(std::max)(worst,diff.dot(diff));
    }
 }
 check(worst<1e-12);
 {
    using MovementControls::Vector;
    Vector f(0,0,1);
    Turn out;
    check(!track(f,f,Vector(0,1,300),.2,out) && !track(f,f,Vector(0,-100,0),0,out));
    check(track(f,f,Vector(0,-320,0),.1,out) && fabs(out.pitch-.125)<.00001 && out.remaining>82);
    check(track(f,f,Vector(0,-320,320),.1,out) && fabs(out.pitch-.1)<.00001);
    // Three observed 236 aim positions relative to the logged gun pivot.
    const Vector points[]={Vector(-2,-322.33,8.9),Vector(3.5,-323.149,17.5),Vector(-5.4,-321.92,17)};
    Vector h=f;
    for(int i=0;i<3;++i){
        check(track(h,f,points[i],i?.03:2.,out) && out.remaining<1e-6);
        h=Vector(sin(out.yaw),0,cos(out.yaw));
        f=h*cos(out.pitch)+Vector(0,-sin(out.pitch),0);
    }
 }
 std::printf("PASS concentric tracking: 144360 poses, peak vector error %.3g, steep gain and 236 sampled targets with synthetic steps\n",sqrt(worst));
 int ship=1,other=2;
 MockMount m; m.calls=0;m.isCurrentlySnapped=false;m.snappedTo=NULL;
 m.contact=&ship;
 check(verifyExterior(&m,nativeMount,true) && !m.collisionOK); // 237: ok=1 col=0 snap=0
 for(int j=0;j<360;++j){
    m.yaw=j*.017453292519943295;
    m.x=100*cos(m.yaw);m.z=100*sin(m.yaw);
    const double x=m.x,z=m.z,yaw=m.yaw;
    check(place(x,z,sin(yaw),cos(yaw),false));
    m.contact=&ship;
    check(verifyMounted(&m,nativeMount,&ship,true) && m.collisionOK && m.snappedTo==&ship);
    check(m.x==x && m.z==z && m.yaw==yaw);
    m.contact=&other;
    check(!verifyMounted(&m,nativeMount,&ship,true) && !m.collisionOK && !m.snappedTo);
    check(!verifyMounted(&m,nativeMount,&ship,false) && !m.isCurrentlySnapped && !m.nodesOk);
    check(!verifyMounted(&m,nativeMount,(int*)NULL,false) && !m.snappedTo);
    check(verifyMounted(&m,nativeMount,&other,true) && m.snappedTo==&other);
 }
 check(m.calls==1801);
 {
    using MovementControls::Vector;
    Vector pt,previous;
    m.contact=&ship;
    for(int layer=0;layer<2;++layer){
        double top=layer?1347:1411;
        Vector camera(53576.6,top+300,-92996.5),ray(0,-.6,.8);
        previous=Vector();
        m.yaw=34;
        for(int frame=0;frame<2400;++frame){
            if(frame==1000) m.yaw+=35;
            const double userYaw=m.yaw;
            Vector noisy=ray;
            noisy.x=(frame%2?1:-1)*.00001;
            if(frame==1800) camera.x+=6;
            if(frame==900) check(!verifyMounted(&m,nativeMount,&ship,false));
            check(cursorPoint(camera,noisy,top,previous,pt));
            if(frame && frame!=1800) check(pt.x==previous.x && pt.z==previous.z);
            if(frame==1800) check(fabs(pt.x-previous.x-6)<.02);
            check(pt.y==top && fabs(pt.z+92596.5)<.001);
            beginVisual(&m);
            check(!m.matchSlope && m.isCurrentlySnapped && !m.snappedTo);
            if(m.isCurrentlySnapped && m.snappedTo) m.yaw=173;
            if(m.snappedTo) m.yaw+=90;
            check(m.yaw==userYaw);
            check(verifyMounted(&m,nativeMount,&ship,true) && m.snappedTo==&ship && m.yaw==userYaw);
            previous=pt;
        }
        check(!cursorPoint(camera,Vector(1,0,0),top,previous,pt));
        check(!cursorPoint(camera,Vector(0,1,0),top,previous,pt));
    }
    std::puts("PASS 4800 console frames: both heights, noisy ray, stationary yaw, explicit rotation, move, rebind and invalid rays");
 }
 std::puts("PASS 237 red preview reproduction; 1800 free deck verification cases: host, obstruction, edge, lost host, retry; yaw preserved");
 MockPreview p={NULL,false,false,0,false,false};
 for(int i=0;i<8000;++i){
    p.isIndoors=&p; p.indoorsOK=false;
    p.room=(i&1)!=0;p.result=(i&2)!=0;
    bool allowed=(i&4)!=0;
    bool ok=verifyExterior(&p,nativeVerify,allowed);
    check(p.calls==i+1 && ok==(allowed && !p.room && p.result));
    check(!p.isIndoors && p.nodesOk==ok);
 }
 std::puts("PASS exterior preview: 8000 stale room / invalid surface / native rejection / retry transitions");
 int sides[4]={};
 for(int i=First;i<End;++i){
    Mount m(i);GunRotation q(i);
    ++sides[m.dz>0?0:m.dz<0?1:m.dx<0?2:3];
    check(GunPoseValid(i,m.x,Desk,m.z,q.w,q.x,q.y,q.z,true));
    check(fabs(2*q.w*q.y-m.dx)<1e-8 && fabs(1-2*q.y*q.y-m.dz)<1e-8);
    check(OccupiedGunSocket(m.x,Desk,m.z)==i && GunSocket(m.x,Desk+1,m.z)<0);
    for(int k=0;k<360;++k){
        PointXZ p=LocalToWorldXZ(71000,-86000,k*.01745329252,m.x,m.z);
        PointXZ r=WorldToLocalXZ(71000,-86000,k*.01745329252,float(p.x),float(p.z));
        check(GunCommitMatch(i,GunSocket(r.x,Desk,r.z),r.x-m.x,r.z-m.z));
    }
 }
 check(sides[0]==4 && sides[1]==4 && sides[2]==2 && sides[3]==2);
 check(score(1,0,-200,0)==1 && score(.1f,200,-40,0)==1 && score(0,4,-200,0)==0);
 check(!score(1,0,-16,50) && !score(1,0,1,200) && !score(1,0,-16.5,0));
 check(!score(1,std::numeric_limits<double>::quiet_NaN(),-30,0));
 check(!score(1,250,-17,0) && !below(0,-17,250,false));
 check(score(1,250,-38,0)==1 && below(0,-38,250,false));
 check(!below(1,0,300,false) && below(0,-20,0,false));
 for(int k=0;k<360;++k){
    double dx=sin(k*.01745329252),dz=cos(k*.01745329252);
    check(place(37,100,dx,dz,false));
    check(place(-240,663,dx,dz,true) && place(240,663,dx,dz,true));
    check(place(-240,-835,dx,dz,true) && place(240,-835,dx,dz,true));
    check(score(.1f,300*dx,-50,300*dz)==1);
 }
 check(!place(-240,663,0,1,false) && !place(0,0,0,1,true));
 check(!place(240,643,0,1,true) && !place(240,580,0,1,false));
 check(!place(418,-700,0,1,true) && !place(325,-700,0,1,true));
 check(place(0,-700,0,1,true) && lowerSaved("100120-FloatingBaseMovementLab.mod",240,-48,663));
 check(!place(490,0,-1,0,false) && !place(0,661,0,1,true));
 check(drop("100120-FloatingBaseMovementLab.mod")==22 && drop("100110-FloatingBaseMovementLab.mod")==134);
 std::puts("PASS free placement: 1800 headings across upper deck and four platforms, operator edges, 360 rear scoring, two drops");
 std::puts("PASS legacy battery 4+4+2+2, 4320 poses, identity, upper and near exclusions, native rejection retained");
}
