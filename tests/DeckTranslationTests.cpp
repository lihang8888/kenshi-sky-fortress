// SPDX-License-Identifier: GPL-3.0-or-later
#include "DeckTranslation.h"
#include <cstdio>
#include <cstring>
#include <new>
#include <cstdlib>
static size_t allocations=0;
void* operator new(size_t bytes) { ++allocations; void* p=std::malloc(bytes?bytes:1); if(!p) throw std::bad_alloc(); return p; }
void operator delete(void* p) { std::free(p); }
void* operator new[](size_t bytes) { return ::operator new(bytes); }
void operator delete[](void* p) { ::operator delete(p); }
struct P { float x,y,z,w; };
struct E { P mLeft,mRight; unsigned int face,edge; float clearance; };
template<class T> struct A { T* m_data; int m_size,m_capacityAndFlags; };
struct CE { P a,b; };
struct H
{
    P position,goal,boundaryPos,velocity,waypointDirection,directionMoved;
    A<E> currentPath,boundary; E cachedEdge;
    struct { P centre; A<CE> edges; float radius; } edgeCache;
    unsigned int currentFace,startingFace; int nextEdge,pathState,characterState;
};
static void Check(bool ok,const char* text) { if(!ok) throw std::runtime_error(text); }
static P Point(float x,float y,float z,float metadata) { P p={x,y,z,metadata}; return p; }
int main()
{
    try
    {
        H h; std::memset(&h,0,sizeof(h));
        E path[2],boundary[1]; CE cache[1]; std::memset(path,0,sizeof(path)); std::memset(boundary,0,sizeof(boundary)); std::memset(cache,0,sizeof(cache));
        h.position=Point(-3100,180,1400,19); h.goal=Point(-3090,180,1410,23);
        h.velocity=Point(1,2,3,9); h.waypointDirection=Point(4,5,6,8); h.directionMoved=Point(7,8,9,7);
        h.currentPath.m_data=path; h.currentPath.m_size=h.currentPath.m_capacityAndFlags=2;
        h.boundary.m_data=boundary; h.boundary.m_size=h.boundary.m_capacityAndFlags=1;
        h.edgeCache.edges.m_data=cache; h.edgeCache.edges.m_size=h.edgeCache.edges.m_capacityAndFlags=1;
        for(int i=0;i<2;++i) { path[i].mLeft=Point(-3100+i,180,1400+i,123); path[i].mRight=Point(-3100+i,180,1402+i,456); path[i].face=13; path[i].edge=77; path[i].clearance=0.4f; }
        boundary[0]=path[0]; h.cachedEdge=path[1]; h.edgeCache.centre=h.position; h.boundaryPos=h.position;
        cache[0].a=path[0].mLeft; cache[0].b=path[0].mRight;
        h.currentFace=13; h.startingFace=10; h.nextEdge=1; h.pathState=1; h.characterState=2; h.edgeCache.radius=0.8f;
        const H before=h; const float width=path[0].mRight.z-path[0].mLeft.z,goalOffset=h.goal.x-h.position.x;
        DeckTranslation::Snapshot<H> saved(h);
        for(int i=0;i<120;++i) DeckTranslation::Character(h,MovementControls::Vector(0.125,0,0.25));
        Check(fabs(h.position.x-(-3098.5f))<0.04 && fabs(h.position.z-1403.0f)<0.04,"native/game scale or repeated translation drift");
        Check(fabs((h.goal.x-h.position.x)-goalOffset)<0.001,"goal no longer relative to character");
        Check(path[0].mRight.z-path[0].mLeft.z==width && path[0].face==13 && path[0].edge==77 && path[0].clearance==0.4f,"corridor geometry/keys/clearance changed");
        Check(h.position.w==19 && h.goal.w==23 && path[0].mLeft.w==123 && path[0].mRight.w==456,"native vector W metadata corrupted");
        Check(std::memcmp(&h.velocity,&before.velocity,sizeof(P))==0 && std::memcmp(&h.waypointDirection,&before.waypointDirection,sizeof(P))==0 && std::memcmp(&h.directionMoved,&before.directionMoved,sizeof(P))==0,"direction/velocity translated as position");
        Check(h.currentFace==13 && h.startingFace==10 && h.nextEdge==1 && h.pathState==1 && h.characterState==2 && h.edgeCache.radius==0.8f,"native locomotion state interrupted");
        Check(fabs(h.boundaryPos.x-h.position.x)<0.001 && fabs(cache[0].a.x-path[0].mLeft.x)<0.001 && fabs(h.cachedEdge.mLeft.x-path[1].mLeft.x)<0.001,"boundary/cached edges were left behind");
        saved.restore();
        Check(std::memcmp(&before,&h,sizeof(h))==0 && path[0].mLeft.x==-3100 && boundary[0].mRight.z==1402 && cache[0].a.x==-3100,"failed-step rollback left a translated state/cache");
        DeckTranslation::Character(h,MovementControls::Vector(0,10,0));
        Check(h.position.y==181 && h.goal.y==181 && path[0].mLeft.y==181 && boundary[0].mRight.y==181 && cache[0].a.y==181,"lift leaves a path or support cache at old height");
        Check(h.currentFace==before.currentFace && h.characterState==before.characterState && h.position.w==before.position.w && std::memcmp(&h.velocity,&before.velocity,sizeof(P))==0,"lift changes native face/state/velocity metadata");
        DeckTranslation::Character(h,MovementControls::Vector(0,-10,0));
        Check(std::memcmp(&before,&h,sizeof(h))==0 && path[0].mLeft.y==180 && cache[0].a.y==180,"lift/descent loses original corridor");
        // A reused snapshot must follow a native corridor allocation change,
        // and roll back to THIS frame rather than the initial boarding pose.
        E replacement[2]; std::memcpy(replacement,path,sizeof(path));
        h.currentPath.m_data=replacement; h.position.x+=3; replacement[0].mLeft.x+=3;
        const size_t warmed=saved.capacityBytes(); saved.capture(); const H recent=h;
        Check(saved.capacityBytes()==warmed,"same-size corridor replacement reallocates warmed snapshot bytes");
        DeckTranslation::Character(h,MovementControls::Vector(2,5,3)); saved.restore();
        Check(std::memcmp(&recent,&h,sizeof(h))==0 && replacement[0].mLeft.x==-3097 && path[0].mLeft.x==-3100,"reused snapshot restored stale path pointers or old boarding pose");
        const size_t warmAllocations=allocations;
        for(int i=0;i<1000;++i) { saved.capture(); DeckTranslation::Character(h,MovementControls::Vector(0.1,0.1,0.1)); saved.restore(); }
        Check(allocations==warmAllocations,"warmed native rollback snapshots allocate on every frame");
        std::puts("PASS: 1000 warmed snapshot capture/translate/restore cycles perform zero new allocations; replaced native corridor pointers roll back to latest frame");
        const P previous=h.position; h.boundary.m_size=2; bool rejected=false;
        try { DeckTranslation::Character(h,MovementControls::Vector(1,0,0)); } catch(const std::exception&) { rejected=true; }
        Check(rejected && std::memcmp(&previous,&h.position,sizeof(P))==0,"invalid native cache partially mutated character");
        h.boundary.m_size=1; h.edgeCache.edges.m_data=NULL; rejected=false;
        try { DeckTranslation::Character(h,MovementControls::Vector(1,0,0)); } catch(const std::exception&) { rejected=true; }
        Check(rejected && std::memcmp(&previous,&h.position,sizeof(P))==0,"null live array partially mutated character");
        std::puts("PASS: repeated live translation preserves local goals/corridors, native keys/state, speed/directions, W metadata, cache geometry and units; invalid arrays reject before mutation");
    }
    catch(const std::exception& e) { std::puts(e.what()); return 1; }
    return 0;
}
