// SPDX-License-Identifier: GPL-3.0-or-later
#include <cstddef>
#include "DeckGroup.h"
#include "DeckCharacterPolicy.h"
#include <cstdio>
#include <limits>
#include "DeckMemberRecovery.h"
struct World
{
    int shifts,commits,position; bool failRestore,failTranslate,failCommit;
    World():shifts(0),commits(0),position(0),failRestore(false),failTranslate(false),failCommit(false) {}
    void translate() { ++shifts; position=10; if(failTranslate) throw std::runtime_error("world shift failed"); }
    void commit() { ++commits; if(failCommit) throw std::runtime_error("world commit failed"); }
    void restore() { position=0; if(failRestore) throw std::runtime_error("world rollback failed"); }
};
struct Member
{
    World& world; int position,validations,restores,original; bool failValidate,failCommit,failRestore,needsProbe;
    Member(World& w,int p):world(w),position(p),validations(0),restores(0),original(p),failValidate(false),failCommit(false),failRestore(false),needsProbe(false),reason(DeckCharacterPolicy::RetryContact::Turn) {}
    DeckCharacterPolicy::RetryContact::Reason reason;
    void validate() { if(needsProbe) throw DeckCharacterPolicy::RetryContact(reason); ++validations; if(world.position!=10 || failValidate) throw std::runtime_error("bad support"); }
    void commit() { position+=10; if(failCommit) throw std::runtime_error("commit fault"); }
    void restore() { position=original; ++restores; if(failRestore) throw std::runtime_error("member rollback failed"); }
private: Member& operator=(const Member&);
};
static void Check(bool ok,const char* why) { if(!ok) throw std::runtime_error(why); }
using MovementControls::Vector;
struct RecoveryFloor
{
    Vector flat;
    bool occupied,primary;
    int hole,calls;
    double offset,patch;
    explicit RecoveryFloor(Vector p):flat(p),occupied(false),primary(true),hole(-1),calls(0),offset(0),patch(4.3) {}
    bool project(const Vector& q,double,Vector& nav,unsigned int& key)
    {
        ++calls;
        const Vector delta=q-flat;
        if(!primary || delta.dot(delta)>patch*patch) return false;
        nav=q;nav.y=flat.y+offset;key=1664;return true;
    }
    bool supported(const Vector&,int i) { return i!=hole; }
    bool clear(const Vector&,double) { return !occupied; }
};
struct HullPath
{
    int gap,calls;
    explicit HullPath(int at):gap(at),calls(0) {}
    bool supported(const Vector&,int) { return ++calls!=gap; }
};
static void TestRouteIsland()
{
    using namespace DeckMemberRecovery;
    const Vector first(87607.4,3561.89,122867),second(87602.1,3561.89,122867),origin(87599.7,3561.89,122867);
    RouteIsland signal;
    Check(!signal.reject(530,20,0,0,first,12,231522) && !signal.pending,"one miss");
    // 148 was cached, 149 was the next actual failed projection.
    Check(signal.reject(530,20,0,0,second,12,231553) && signal.pending &&
          signal.matches(530,origin,12,231620),"two actual work requests");
    Check(!signal.matches(530,origin,13,231620) && !signal.matches(530,origin,12,232304) &&
          !signal.matches(531,origin,12,231620) && !signal.matches(530,origin+Vector(0,3,0),12,231620) &&
          !signal.matches(530,origin+Vector(19,0,0),12,231620),"stale or changed source");
    signal.consume(231620);
    Check(!signal.reject(530,20,0,0,first,12,231630) && !signal.reject(530,20,0,0,first,12,233619),
          "repeated scan during cooldown");
    Check(!signal.reject(530,20,0,0,first,12,233620) && signal.reject(530,20,0,0,second,12,233640),
          "cooldown never reset");
    signal.cancel();
    Check(!signal.pending && !signal.reject(530,20,0,0,first,12,233650),"stale after success");
    Check(!signal.reject(530,20,20,0,first,12,233660) && !signal.reject(530,0,0,0,first,12,233670) &&
          !signal.reject(530,-1,0,0,first,12,233680) && !signal.reject(530,20,-1,0,first,12,233690) &&
          !signal.reject(~0U,20,0,0,first,12,233700),"invalid or same-component failure");
    Check(!signal.reject(530,20,0,0,first,12,~0U-10) && signal.reject(530,20,0,0,first,12,10),"tick wrap");
    const Vector target(87553.4,3561.89,122823);
    HullPath ok(-1);Check(continuousFloor(ok,origin,target) && ok.calls==11,"hull samples");
    for(int j=1;j<12;++j) { HullPath hole(j);Check(!continuousFloor(hole,origin,target),"bridged floor gap"); }
    int sparse=0,dense=0;Vector out;unsigned int key=~0U;
    for(int deg=0;deg<360;++deg)
    {
        const double t=deg*.017453292519943295;
        const Vector d=target-origin;
        RecoveryFloor floor(origin+Vector(d.x*cos(t)-d.z*sin(t),0,d.x*sin(t)+d.z*cos(t)));
        floor.patch=10;
        Check(!find(floor,origin,4,true,out,key,false,true),"extended indoor search");
        if(find(floor,origin,4,true,out,key,true,false)) ++sparse;
        if(find(floor,origin,4,true,out,key,true,true)) ++dense;
        floor.occupied=true;Check(!find(floor,origin,4,true,out,key,true,true),"occupied outer ring");
        floor.occupied=false;floor.offset=2.1;Check(!find(floor,origin,4,true,out,key,true,true),"cross-layer search");
    }
    RecoveryFloor absent(target);absent.primary=false;
    Check(!find(absent,origin,4,true,out,key,true,true) && absent.calls==209,"unbounded extended search");
    Check(sparse<dense && dense==360 && !landing(origin,origin+Vector(73,0,0),true,true),"angular coverage");
    std::printf("PASS 224 island 530: sparse=%d dense=%d / 360 synthetic headings, height, gap, occupancy, expiry and cooldown guards\n",sparse,dense);
}
static void TestRecheck()
{
    using namespace DeckMemberRecovery;
    Window w;w.voyage=8;w.step=1041;w.memberStep=900;w.epoch=11;w.layout=65;w.stamp=~0U-100;
    Check(w.current(8,1041,900,11,65,1399) && !w.current(8,1041,900,11,65,1400),"tick wrap or expiration");
    Check(!w.current(9,1041,900,11,65,0) && !w.current(8,1042,900,11,65,0) &&
          !w.current(8,1041,901,11,65,0) && !w.current(8,1041,900,12,65,0) &&
          !w.current(8,1041,900,11,66,0),"reused stale voyage, shift or layout");
    Check(isolated(false,3,0,false) && !isolated(false,-1,0,false) && !isolated(false,0,0,false) &&
          !isolated(true,3,0,false) && !isolated(false,3,0,true),"invalid face alone authorized lateral repair");
    Check(sameFloor(false,true,false,1,true,true,-7.34) &&
          !sameFloor(false,true,false,.292495,true,true,0) &&
          !sameFloor(false,true,false,1,true,false,0) && !sameFloor(false,true,false,1,true,true,21) &&
          !sameFloor(false,false,false,1,true,true,0) && !sameFloor(false,true,true,1,false,false,0) &&
          sameFloor(true,false,true,1,false,false,0),"steep source, floor owner, layer or stale interior");
    const Vector h(108108,5664.88,130470),target(108135,5664.88,130443);
    Check(sameColumn(Vector(h.x,5677.65,h.z),h) && sameColumn(Vector(h.x,5658.42,h.z),h) &&
          !sameColumn(h+Vector(2,0,0),h) && !sameColumn(h+Vector(0,21,0),h),"foot column mismatch");
    Vector out;unsigned int key=~0U;
    RecoveryFloor floor(target);
    Check(!find(floor,h,4,false,out,key) && floor.calls==1,"ordinary correction moved sideways");
    Check(find(floor,h,4,true,out,key) && key==1664 && (out-target).dot(out-target)<.1,"1041 same-layer diagonal");
    floor.occupied=true;Check(!find(floor,h,4,true,out,key),"occupied recovery point");
    floor.occupied=false;floor.primary=false;floor.calls=0;
    Check(!find(floor,h,4,true,out,key) && floor.calls==49,"unbounded search or wrong component");
    floor.primary=true;floor.flat=h;
    for(int i=0;i<5;++i) { floor.hole=i; Check(!find(floor,h,4,false,out,key),"accepted missing centre or rim"); }
    floor.hole=-1;floor.offset=2.1;Check(!find(floor,h,4,true,out,key),"crossed floor");
    floor.offset=0;Check(find(floor,h,4,false,out,key) && key==1664,"exact key repair failed");
    Check(!landing(h,h+Vector(49,0,0),true) && !landing(h,h+Vector(0,3,0),true) &&
          !find(floor,h,8.1,true,out,key) &&
          !find(floor,Vector(std::numeric_limits<double>::quiet_NaN(),0,0),4,true,out,key),"invalid coordinates or radius");
    typedef DeckCharacterPolicy::RetryContact Retry;
    const Retry::Reason reasons[]={Retry::LostFace,Retry::TurnSurface,Retry::FloorSurface};
    DeckCharacterPolicy::ContactRetryBudget budget;
    for(int i=0;i<3;++i)
    {
        World world;Member a(world,1),b(world,8);b.needsProbe=true;b.reason=reasons[i];
        std::vector<Member*> crew;crew.push_back(&a);crew.push_back(&b);
        bool rolled=false;
        try { DeckGroup::Apply(world,crew); } catch(const Retry& e) { rolled=e.reason==reasons[i]; }
        Check(rolled && !world.commits && !world.position && a.restores==1 && b.restores==1,"partial rollback");
        Check(budget.take(8,1041)==(i<2),"each reason received an independent retry budget");
        world.failRestore=true;bool stopped=false;
        try { DeckGroup::Apply(world,crew); } catch(const std::runtime_error&) { stopped=true; }
        Check(stopped && a.restores==2 && b.restores==2,"rechecked incomplete world rollback");
        world.failRestore=false;b.needsProbe=false;DeckGroup::Apply(world,crew);
        Check(world.commits==1 && a.position==11 && b.position==18,"duplicated crew displacement");
    }
    std::puts("PASS 223 member recovery, shift 1041 same-layer landing, bounded rollback and command invalidation");
}
int main()
{
    try
    {
        {
            TestRouteIsland();
            TestRecheck();
            World test;Member first(test,1),second(test,42);first.original=1;second.original=42;
            std::vector<Member*> members;members.push_back(&first);members.push_back(&second);
            second.needsProbe=true;bool retry=false;
            try { DeckGroup::Apply(test,members); } catch(const DeckCharacterPolicy::RetryContact&) { retry=true; }
            Check(retry && test.position==0 && test.commits==0 && first.restores==1 && second.restores==1,"retry before full rollback");
            second.reason=DeckCharacterPolicy::RetryContact::Floor;
            DeckCharacterPolicy::ContactRetryBudget limit;
            for(int i=0;i<2;++i)
            {
                bool rolled=false;
                try { DeckGroup::Apply(test,members); }
                catch(const DeckCharacterPolicy::RetryContact& e)
                { rolled=e.reason==DeckCharacterPolicy::RetryContact::Floor && limit.take(4,8); }
                Check(rolled && !test.commits && !test.position && first.position==1 &&
                    second.position==42,"floor retry advanced the route");
            }
            Check(!limit.available(4,8) && limit.available(4,9),"unbounded floor retry");
            second.needsProbe=false;DeckGroup::Apply(test,members);
            Check(test.commits==1 && first.position==11 && second.position==52,"replayed shift twice");
            test=World();second.needsProbe=true;first.failRestore=true;bool failed=false;
            try { DeckGroup::Apply(test,members); } catch(const std::runtime_error&) { failed=true; }
            Check(failed,"unsafe retry on incomplete restore");
        }
        World world; std::vector<Member*> group;
        Member a(world,1),b(world,5),c(world,9); a.original=1;b.original=5;c.original=9;
        group.push_back(&a);group.push_back(&b);group.push_back(&c);
        DeckGroup::Apply(world,group);
        Check(world.shifts==1 && world.commits==1 && a.position==11 && b.position==15 && c.position==19,"shared world shifted per passenger or group offsets lost");
        world=World(); a.position=1;b.position=5;c.position=9; b.failValidate=true;
        bool rejected=false; try { DeckGroup::Apply(world,group); } catch(...) { rejected=true; }
        Check(rejected && world.position==0 && world.commits==0 && a.position==1 && b.position==5 && c.position==9,"one unsupported passenger partially moved group");
        b.failValidate=false;b.failCommit=true; rejected=false;
        try { DeckGroup::Apply(world,group); } catch(...) { rejected=true; }
        Check(rejected && world.position==0 && a.position==1 && b.position==5 && c.position==9,"mid-group commit failure lost all-member rollback");
        b.failCommit=false;world.failRestore=true;b.failValidate=true;const int restored=c.restores;
        try { DeckGroup::Apply(world,group); } catch(...) {}
        Check(c.restores==restored+1 && a.position==1,"world rollback fault prevented member restoration");
        world=World(); b.failValidate=false; world.failCommit=true; rejected=false;
        try { DeckGroup::Apply(world,group); } catch(...) { rejected=true; }
        Check(rejected && world.position==0 && a.position==1 && b.position==5 && c.position==9,"platform commit failure did not roll back completed passengers");
        world=World(); world.failTranslate=true; rejected=false;
        try { DeckGroup::Apply(world,group); } catch(...) { rejected=true; }
        Check(rejected && world.position==0 && a.position==1 && b.position==5 && c.position==9,"partial shared-world shift was not rolled back");
        world=World();b.failValidate=true;c.failRestore=true; const int firstRestores=a.restores;
        try { DeckGroup::Apply(world,group); } catch(...) {}
        Check(a.restores==firstRestores+1,"one member rollback exception skipped other passengers");
        world=World();group.clear();DeckGroup::Apply(world,group);
        Check(world.position==10 && world.shifts==1,"empty platform cannot move independently");
        world=World(); std::vector<Member*> capacity;
        for(unsigned int i=0;i<DeckGroup::MAX_PASSENGERS;++i) capacity.push_back(new Member(world,i));
        DeckGroup::Apply(world,capacity);
        Check(world.shifts==1 && world.commits==1,"32 people caused 32 world shifts");
        for(size_t i=0;i<capacity.size();++i) { Check(capacity[i]->position==static_cast<int>(i)+10,"32-person relative offsets lost"); delete capacity[i]; }
        int taskA=0,taskB=0; std::vector<int*> tasks;
        for(int i=0;i<256;++i) { tasks.push_back(&taskA); tasks.push_back(&taskB); }
        const size_t reserved=tasks.capacity(); DeckGroup::UniquePointers(tasks);
        Check(tasks.size()==2 && tasks.capacity()==reserved,"task deduplication lost warm storage or left aliases");
        for(size_t i=0;i<tasks.size();++i) ++*tasks[i];
        Check(taskA==1 && taskB==1,"shared task coordinates translated once per owner instead of once per task");
        std::puts("PASS: one shared world, all-member precommit validation, partial commit rollback, best-effort restoration and empty deck motion");
    }
    catch(const std::exception& e) { std::puts(e.what()); return 1; }
    return 0;
}
