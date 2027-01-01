// SPDX-License-Identifier: GPL-3.0-or-later
#include "DeckInteractionFrame.h"
#include "DeckUsageValidation.h"
#include <iostream>
#include <limits>
using namespace DeckInteractionFrame;
static void expect(bool ok,const char* msg)
{ if(!ok) { std::cerr<<"FAIL interaction "<<msg<<std::endl;std::exit(1); } }
static size_t allowed=0,calls=0;
static bool readable(const void*,size_t n) { ++calls;return n<=allowed; }
static void cacheTests()
{
    DynamicPointerIndex a,b;
    void* slots[4]={};int one=1,two=2;
    allowed=sizeof(void*);
    expect(DeckUsageValidation::array(a,slots,1,readable),"short valid span");
    expect(!DeckUsageValidation::array(a,slots,4,readable),"growth denied");
    expect(DeckUsageValidation::array(a,slots,1,readable) && calls==2,"cached short span");
    allowed=sizeof(slots);
    expect(DeckUsageValidation::array(a,slots,4,readable) &&
           DeckUsageValidation::array(a,slots,4,readable) && calls==3,"growth revalidated once");
    expect(!DeckUsageValidation::array(a,slots,129,readable) &&
           !DeckUsageValidation::array(a,NULL,1,readable),"invalid array");
    b.insert(slots,reinterpret_cast<size_t>(&one));
    expect(DeckUsageValidation::owned(b,slots,&one) && !DeckUsageValidation::owned(b,slots,&two),"owner changed");
    b.insert(slots,reinterpret_cast<size_t>(&two),true);
    expect(!DeckUsageValidation::owned(b,slots,&one) && DeckUsageValidation::owned(b,slots,&two),"same address new owner");
    b.clear();expect(!DeckUsageValidation::owned(b,slots,&two),"expired");
}
static void writePosition(float* a,Vector v)
{ a[0]=float(v.x);a[1]=float(v.y);a[2]=float(v.z); }
static Vector quantize(Vector v) { return Vector(float(v.x),float(v.y),float(v.z)); }
static void slotTests()
{
    UsageNodeState n[3];
    Vector a(-2,4,0),b(2,4,0),c(-2,14,0),mid(0,4,0),far(20,4,0);
    writePosition(n[0].position,a);writePosition(n[1].position,b);writePosition(n[2].position,c);
    expect(choose(n,3,a,a)==0 && choose(n,3,mid,b)==1 && choose(n,3,c,c)==2,"side and floor");
    expect(choose(n,3,mid,mid)==AMBIGUOUS && choose(n,3,a,b)==AMBIGUOUS,"ambiguous / conflict");
    expect(choose(n,3,far,far)==UNKNOWN && choose(n,0,a,a)==INVALID,"out of range / empty");
    expect(choose(n,3,Vector(std::numeric_limits<double>::infinity(),0,0),a)==INVALID,"nonfinite");
    Track<int> track;Identity<int> key;key.count=2;
    Measurement m;Vector p;
    Transform t;
    expect(track.sample(key,t,a,b,c,a,a,a,m) && !m.continued,"initial");
    expect(track.sample(key,t,a,b,c,a,a,a,m) && m.continued,"continuity");
    for(int i=0;i<8;++i) {
        Identity<int> changed=key;
        switch(i) {
        case 0: ++changed.ship;break;
        case 1: ++changed.person;break;
        case 2: ++changed.building;break;
        case 3: ++changed.voyage;break;
        case 4: ++changed.children;break;
        case 5: ++changed.nodes;break;
        case 6: ++changed.count;break;
        case 7: ++changed.slot;break;
        }
        expect(!track.project(changed,t,p),"rejected stale identity");
    }
    expect(track.sample(key,t,a+Vector(1,0,0),b+Vector(1,0,0),c,a,a,a,m) &&
           m.drift==1 && m.relativeDrift==0,"whole facility drift");
    expect(track.sample(key,t,a+Vector(1,0,0),b,c,a,a,a,m) && m.relativeDrift==1,"node drift");
    track.clear();expect(!track.project(key,t,p),"cancelled");
}
static Transform pose(int i)
{
    const double a=i*.0023;
    Vector origin(-30359.1+740*sin(a*.46),1840.14+130*sin(a*.21),13553.8+640*cos(a*.46));
    return Transform(Vector(),quantize(origin),atan2(sin(a),cos(a)));
}
static void replay()
{
    const Vector seat(325.75,14.25,-294.5),bench=seat+Vector(2,0,0);
    unsigned char buf[0x1B0]={};
    const Transform start=pose(0);
    Vector building=quantize(start.point(bench));
    float xyz[3];writePosition(xyz,start.point(seat));
    std::memcpy(buf+0x48,xyz,12);std::memcpy(buf+0x174,xyz,12);
    const float q[4]={1,0,0,0},r[9]={1,0,0,0,1,0,0,0,1};
    std::memcpy(buf+0xB0,q,16);std::memcpy(buf+0x18C,r,36);
    Track<int> track;Identity<int> k;k.count=1;
    Measurement m;
    double drift=0,relative=0,absolute=0,paired=0,buildingDrift=0,buildingProjected=0,oneSided=0;
    int samples=0;
    for(int i=0;i<=108000;++i) {
        Transform t=pose(i);
        UsageNodeState node;
        expect(DeckChildMotion::CaptureUsageNode(buf,node),"live pose");
        if(i%120==0) {
            Vector goal=quantize(t.point(seat)),person=quantize(t.point(seat+Vector(0,0,(std::max)(0.,30.-i*.02))));
            expect(choose(&node,1,goal,goal)==0,"matched same target");
            expect(track.sample(k,t,point(node),building,person,goal,goal,goal,m) && m.continued==(i>0),"replay identity");
            ++samples;
            drift=(std::max)(drift,m.drift);relative=(std::max)(relative,m.relativeDrift);
            Vector target,facility;
            expect(track.projectPair(k,t,target,facility),"project both");
            const Vector rounded=quantize(target),partner=quantize(facility);
            absolute=(std::max)(absolute,gap(rounded,t.point(seat)));
            buildingDrift=(std::max)(buildingDrift,gap(building,t.point(bench)));
            buildingProjected=(std::max)(buildingProjected,gap(partner,t.point(bench)));
            paired=(std::max)(paired,gap(rounded-partner,t.direction(seat-bench)));
            oneSided=(std::max)(oneSided,gap(rounded-building,t.direction(seat-bench)));
        }
        if(i==108000) break;
        Transform next=pose(i+1),delta(t.after,next.after,.0023);
        if(i%1024==0) {
            unsigned char before[sizeof(buf)];std::memcpy(before,buf,sizeof(buf));
            DeckChildMotion::ApplyUsageNode(node,delta,true);
            DeckChildMotion::RestoreUsageNode(node);
            expect(std::memcmp(before,buf,sizeof(buf))==0,"rollback native bytes");
        }
        DeckChildMotion::ApplyUsageNode(node,delta,true);
        building=quantize(delta.point(building));
    }
    std::cout<<"INTERACTION_REPLAY steps=108000 samples="<<samples<<" maxNodeDrift="<<drift
             <<" maxRelativeDrift="<<relative<<" maxProjectedError="<<absolute<<std::endl;
    std::cout<<"INTERACTION_PAIR maxFacilityDrift="<<buildingDrift<<" maxFacilityProjectedError="<<buildingProjected
             <<" maxSeatOnlyRelativeError="<<oneSided<<" maxPairRelativeError="<<paired<<std::endl;
    expect(samples==901 && absolute<.003 && m.personGap<4 && paired<.004 && buildingProjected<.003,"bounded local reconstruction");
}
struct Worker
{
    int interactionSubject,slot;
    bool approachSeen;
    struct State { bool prepared; } approach;
    Worker(int key):interactionSubject(key),slot(-1),approachSeen(false) { approach.prepared=false; }
    void prepareApproach(const int& index) { slot=index;approach.prepared=true; }
};
struct CollidingHash { size_t operator()(int)const { return 1; } };
static void ownerTests()
{
    OwnerIndex<int,CollidingHash> index;
    typedef std::pair<size_t,int> Row;
    std::vector<Row> rows;
    int slots[1000];
    for(int i=0;i<1000;++i) { slots[i]=i;if(i%7) rows.push_back(Row(i,1000-i)); }
    expect(index.sync(rows) && !index.sync(rows),"reuse identical layout");
    Worker first(999),other(999),missing(993);
    index.prepare(first,slots);index.prepare(other,slots);index.prepare(missing,slots);
    expect(first.slot==1 && other.slot==1 && !missing.approachSeen,"multiple workers or missing child");
    rows[0].second=998;
    expect(index.sync(rows),"same count replacement");
    Worker duplicate(998),stale(999);
    index.prepare(duplicate,slots);index.prepare(stale,slots);
    expect(duplicate.approachSeen && !duplicate.approach.prepared && !stale.approachSeen,"ambiguous or stale");
    rows.erase(rows.begin());
    expect(index.sync(rows),"removal");
    rows[0].first=0;
    expect(index.sync(rows),"changed slot");
    Worker moved(998);index.prepare(moved,slots);
    expect(moved.slot==0 && moved.approach.prepared,"new child index");
    index.clear();expect(index.sync(rows),"reset");
    rows.clear();expect(index.sync(rows),"empty deck");
    Worker empty(998);index.prepare(empty,slots);expect(!empty.approachSeen,"empty stale");
    std::cout<<"PASS approach index: 1000 slots, shared subjects, gaps, duplicates, replacement, removal and reset\n";
}
int main()
{
    ownerTests();cacheTests();slotTests();replay();
    std::cout<<"PASS DeckInteractionFrameTests"<<std::endl;
    return 0;
}
