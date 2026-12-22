// SPDX-License-Identifier: GPL-3.0-or-later
#include "DeckRigid.h"
#include "NativeShapePose.h"
#include <cstdio>
struct P { float x,y,z,w; };
struct E { P mLeft,mRight;unsigned int face,edge;float clearance; };
template<class T> struct A { T* m_data;int m_size,m_capacityAndFlags; };
struct CE { P a,b; };
struct H
{
    P position,goal,boundaryPos,velocity,waypointDirection,directionMoved;
    A<E> currentPath,boundary;E cachedEdge;
    struct { P centre;A<CE> edges;float radius; } edgeCache;
    unsigned int currentFace;int state;
};
struct Filter { bool isPositionsFilter;std::deque<float> mHistoryBufferX; };
static void Check(bool p,const char* text) { if(!p) throw std::runtime_error(text); }
static bool Near(const MovementControls::Vector& a,const MovementControls::Vector& b,double epsilon=0.001)
{ const MovementControls::Vector d=a-b;return d.dot(d)<epsilon*epsilon; }
int main()
{
    using namespace DeckRigid;
    try
    {
        const Vector pivot(100,80,-200),next(101,83,-198);const Transform t(pivot,next,1.5707963267948966);
        Check(Near(t.point(pivot+Vector(0,0,10)),next+Vector(10,0,0)),"right yaw sign or pivot wrong");
        Check(Near(t.direction(Vector(0,0,3)),Vector(3,0,0)),"direction includes translation");
        Check(Near(t.inverse().point(t.point(pivot+Vector(11,7,-12))),pivot+Vector(11,7,-12)),"inverse fails");
        P p={10,8,-19,12345};t.raw(&p,true,0.1);
        Check(fabs(p.x-11.1)<0.001 && fabs(p.y-8.3)<0.001 && fabs(p.z+19.8)<0.001 && p.w==12345,"native units or W metadata lost");
        H h;std::memset(&h,0,sizeof(h));E corridor[1];CE cache[1];std::memset(corridor,0,sizeof(corridor));std::memset(cache,0,sizeof(cache));
        h.position=P();h.position.x=10;h.position.y=8;h.position.z=-20;h.position.w=77;
        h.goal=h.position;h.goal.z+=2;h.velocity.z=3;h.velocity.w=91;h.waypointDirection.z=1;h.directionMoved.z=0.1f;
        h.currentPath.m_data=corridor;h.currentPath.m_size=h.currentPath.m_capacityAndFlags=1;
        h.edgeCache.edges.m_data=cache;h.edgeCache.edges.m_size=h.edgeCache.edges.m_capacityAndFlags=1;
        corridor[0].mLeft=h.position;corridor[0].mRight=h.goal;corridor[0].face=123;corridor[0].edge=456;
        corridor[0].clearance=0.5f;h.cachedEdge=corridor[0];cache[0].a=h.position;cache[0].b=h.goal;
        h.currentFace=123;h.state=2;h.edgeCache.centre=h.position;h.boundaryPos=h.position;
        const H before=h;const E oldEdge=corridor[0];const CE oldCache=cache[0];DeckTranslation::Snapshot<H> saved(h);
        Character(h,t);
        Check(fabs(h.velocity.x-3)<0.001 && fabs(h.velocity.z)<0.001 && h.velocity.w==91,"running velocity not rotated");
        Check(fabs(h.goal.x-h.position.x-2)<0.001 && fabs(h.goal.z-h.position.z)<0.001,"live goal offset lost");
        Check(corridor[0].face==123 && corridor[0].edge==456 && corridor[0].clearance==0.5f && h.currentFace==123 && h.state==2,"path identity/state changed");
        saved.restore();
        Check(std::memcmp(&h,&before,sizeof(h))==0 && std::memcmp(corridor,&oldEdge,sizeof(oldEdge))==0 && std::memcmp(cache,&oldCache,sizeof(oldCache))==0,"rigid rollback not byte exact");
        Filter x,z;x.isPositionsFilter=z.isPositionsFilter=true;x.mHistoryBufferX.push_back(100);z.mHistoryBufferX.push_back(-190);
        History(x,z,t);Check(fabs(x.mHistoryBufferX[0]-111)<0.001 && fabs(z.mHistoryBufferX[0]+198)<0.001,"paired histories use sequentially modified X/Z");
        z.mHistoryBufferX.push_back(3);Check(!PairedHistory(x,z),"mismatched filter lengths accepted");
        Matrix identity={{1,0,0,0,1,0,0,0,1}};const Matrix rotated=identity.rotated(t);
        Check(identity.valid() && rotated.valid() && fabs(rotated.value[2]-1)<0.001 && fabs(rotated.value[6]+1)<0.001,"PhysX row-major orientation wrong");
        Check(rotated.rotated(t.inverse()).matches(identity),"collision orientation inverse fails");
        const Transform smallStep(pivot,pivot+Vector(0.5,0,0),0.003);
        for(int i=0;i<360;++i)
        { const double a=i*0.017453292519943;const Vector edge=pivot+Vector(cos(a)*100,0,sin(a)*100);Check(std::sqrt((smallStep.point(edge)-edge).dot(smallStep.point(edge)-edge))<=smallStep.bound(100)+1e-8,"edge displacement bound underestimated"); }
        // 50,000-step repeated yaw rotation drift test on tilted Storm House actor matrix
        {
            Matrix tilted={{-0.59849286f,0.78826672f,-0.14293574f,-0.29992494f,-0.05501918f,0.95237488f,0.74286497f,0.61284578f,0.26934615f}};
            tilted=tilted.orthonormalized();
            const Transform tiny(Vector(),Vector(),0.00037);
            for(int step=0;step<50000;++step) tilted=tilted.rotated(tiny);
            Check(tilted.valid(),"50k-step rotated tilted matrix invalid");
            const Vector cx(tilted.value[0],tilted.value[3],tilted.value[6]);
            const Vector cy(tilted.value[1],tilted.value[4],tilted.value[7]);
            const Vector cz(tilted.value[2],tilted.value[5],tilted.value[8]);
            Check(fabs(cx.dot(cx)-1.0)<1e-5 && fabs(cy.dot(cy)-1.0)<1e-5 && fabs(cz.dot(cz)-1.0)<1e-5,"50k-step column unit length drifted");
            Check(fabs(cx.dot(cy))<1e-5 && fabs(cx.dot(cz))<1e-5 && fabs(cy.dot(cz))<1e-5,"50k-step orthogonality drifted");
            const double det=cx.x*(cy.y*cz.z-cy.z*cz.y)-cy.x*(cx.y*cz.z-cx.z*cz.y)+cz.x*(cx.y*cy.z-cx.z*cy.y);
            Check(fabs(det-1.0)<1e-5,"50k-step determinant drifted");
        }
        {
            using namespace NativeShapePose;
            Pose smallLocal={{{1,0,0,0,1,0,0,0,1}},{10.0f,16.0f,-25.0f}};
            Check(fabs(HardCap(smallLocal)-0.05)<1e-12,"small local offset keeps 0.05 hard cap");
            Pose hugeActor={{{-0.30594197f,0.64929676f,0.69628549f,0.0f,-0.73135376f,0.68199843f,0.95205033f,0.20865193f,0.22375178f}},{267613.5625f,13547.4775391f,109428.78125f}};
            Pose hugeLocal={{{1,0,0,0,1,0,0,0,1}},{3763.390625f,-186721.828125f,-219331.15625f}};
            double budget=0;
            Check(HardCap(hugeLocal)>0.25 && HardCap(hugeLocal)<=1.0,"large mod offset scales hard cap within bounds");
            Pose global=Compose(hugeActor,hugeLocal);
            global.position.x+=0.04f;
            Check(RoundTripMatches(hugeLocal,global,hugeLocal,hugeActor,&budget) && budget>0.05,"large mod offset round trip within scaled budget accepted");
            Pose badGlobal=global; badGlobal.position.x+=0.6f;
            Check(!RoundTripMatches(hugeLocal,badGlobal,hugeLocal,hugeActor,&budget),"world error exceeding scaled budget still rejected");
            Pose badRot=hugeLocal; badRot.rotation.value[1]+=0.01f;
            Check(!RoundTripMatches(badRot,global,hugeLocal,hugeActor,&budget),"rotation drift on large offset still rejected");
            Check(fabs(ActorReadbackLimitSq(Vector(100,50,200))-0.0025)<1e-12,"normal coordinates keep 0.0025 readback tolerance");
            const double farTolSq=ActorReadbackLimitSq(Vector(267613.56,13577.48,109428.78));
            Check(farTolSq>0.0025 && farTolSq<=0.25,"far actor origin readback tolerance scales within 0.25");
            const Transform shipYaw(Vector(-7644.04,444.25,24242.71),Vector(-7643.5,444.25,24242.5),0.001);
            const Vector actorOrigin(hugeActor.position.x,hugeActor.position.y,hugeActor.position.z);
            const Vector actorStep=shipYaw.point(actorOrigin)-actorOrigin;
            const Vector shapeWorld(global.position.x,global.position.y,global.position.z);
            const Vector shapeStep=shipYaw.point(shapeWorld)-shapeWorld;
            Check(actorStep.dot(actorStep)>64.0 && shapeStep.dot(shapeStep)<64.0,"far-origin shape stays within 64 while actor origin sweeps wide");
        }
        std::puts("PASS DeckRigid: pivot/direction/native units/W, rotated live velocity and corridors, exact rollback, paired history, collision matrix and edge budget");return 0;
    }
    catch(const std::exception& e) { std::printf("FAIL DeckRigid: %s\n",e.what());return 1; }
}
