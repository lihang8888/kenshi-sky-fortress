// SPDX-License-Identifier: GPL-3.0-or-later
#include <cstddef>
#include "DeckGroup.h"
#include "DeckCharacterPolicy.h"
#include <cstdio>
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
    Member(World& w,int p):world(w),position(p),validations(0),restores(0),original(p),failValidate(false),failCommit(false),failRestore(false),needsProbe(false) {}
    void validate() { if(needsProbe) throw DeckCharacterPolicy::RetryTurnContact(); ++validations; if(world.position!=10 || failValidate) throw std::runtime_error("bad support"); }
    void commit() { position+=10; if(failCommit) throw std::runtime_error("commit fault"); }
    void restore() { position=original; ++restores; if(failRestore) throw std::runtime_error("member rollback failed"); }
private: Member& operator=(const Member&);
};
static void Check(bool ok,const char* why) { if(!ok) throw std::runtime_error(why); }
int main()
{
    try
    {
        {
            World test;Member first(test,1),second(test,42);first.original=1;second.original=42;
            std::vector<Member*> members;members.push_back(&first);members.push_back(&second);
            second.needsProbe=true;bool retry=false;
            try { DeckGroup::Apply(test,members); } catch(const DeckCharacterPolicy::RetryTurnContact&) { retry=true; }
            Check(retry && test.position==0 && test.commits==0 && first.restores==1 && second.restores==1,"retry before full rollback");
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
