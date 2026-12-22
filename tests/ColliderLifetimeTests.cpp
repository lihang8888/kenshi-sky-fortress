// SPDX-License-Identifier: GPL-3.0-or-later
#define WIN32_LEAN_AND_MEAN
#include "ColliderLifetime.h"
#include <cstdio>
#include <vector>
#include <stdexcept>
namespace C=ColliderLifetime;
static void Check(bool b,const char* text) { if(!b) throw std::runtime_error(text); }
static const void* Address(size_t n) { return reinterpret_cast<const void*>(0x10000+n*0x100); }
static C::Token* Make(size_t n,unsigned __int64 stamp)
{ const void* h=Address(n);const void* a=Address(n+10000);return new C::Token(stamp,&h,1,&a,1); }
static void ParkedReturn()
{
    const void* h[]={Address(140),Address(141),Address(142)};
    const void* a[]={Address(240),Address(241),Address(242)};
    C::Token normal(C::Stamp(),h,3,a,3);
    C::Token watched(C::Stamp(),h,3,a,3,NULL,0,true);
    { C::Mutation retire(h[1]); }
    { C::Mutation sameAddress(h[1]); }
    {
        C::Lock guard;
        Check(!watched.clean() && !watched.ownsActor(a[0]),"whole vessel token resurrected");
        Check(!normal.returnEligibleLocked(h[0],a[0]),"non-opt-in partial return");
        Check(!watched.returnEligibleLocked(h[1],a[1]),"retired hull ABA");
        Check(!watched.returnEligibleLocked(h[0],Address(555)),"foreign actor");
        Check(watched.returnEligibleLocked(h[0],a[0]) && watched.returnEligibleLocked(h[2],a[2]),"survivors missing");
    }
    const unsigned __int64 gap=C::Stamp();
    { C::Mutation retire(h[2]); }
    C::Token tooLate(gap,h,3,a,3,NULL,0,true);
    { C::Mutation sameAddress(h[1]); }
    {
        C::Lock guard;
        Check(!watched.returnEligibleLocked(h[2],a[2]),"second retirement ignored");
        Check(!tooLate.returnEligibleLocked(h[0],a[0]),"capture gap accepted");
        watched.invalidate();
        Check(!watched.returnEligibleLocked(h[0],a[0]),"global retirement bypass");
    }
    puts("PASS parked hull retirement: selective eligibility, multiple removals, ABA, opt-in and registration gap");
}
static void LocalAndABA()
{
    const void* hull=Address(1);const void* actor=Address(10001);
    C::Token token(C::Stamp(),&hull,1,&actor,1);
    for(size_t i=0;i<100000;++i) { C::Mutation elsewhere(Address(2)); }
    Check(token.clean(),"unrelated native loading invalidated a ready ship");
    { C::Mutation destroy(hull);Check(!token.clean(),"queued destruction not observed at entry"); }
    { C::Mutation reconstructAtSameAddress(hull); }
    Check(!token.matches(&hull,1,&actor,1),"same-address reconstruction resurrected old navigation");
    bool rejected=false;try { token.requireClean(); } catch(const std::exception&) { rejected=true; }
    Check(rejected,"dirty source permitted movement or physical rollback");
    C::Token fresh(C::Stamp(),&hull,1,&actor,1);Check(fresh.clean(),"fresh rebuild stayed dirty forever");
    const void* other=Address(10002);
    Check(!fresh.matches(&hull,1,&other,1),"actor replacement inside same collection/hull was missed");
    Check(!fresh.matches(&hull,1,&actor,1),"actor identity restored an already dirty token");
}
static void StationaryContainers()
{
    const void* h=Address(3000);const void* a=Address(13000);
    const void* extra[6]={Address(4000),Address(4001),Address(4002),Address(4003),Address(4004),Address(4005)};
    C::Token stable(C::Stamp(),&h,1,&a,1,extra,6);
    const unsigned __int64 beforeNull=C::Stamp();{ C::Mutation absent(NULL); }
    Check(C::Stamp()==beforeNull && stable.clean(),"null optional native collection invalidated every ship");
    for(size_t i=0;i<6;++i)
    {
        C::Token token(C::Stamp(),&h,1,&a,1,extra,6);
        { C::Mutation insertNewPartBeforeItsHullExists(extra[i]); }
        Check(!token.matches(&h,1,&a,1,extra,6),"stationary owner/container mutation missed because hull set stayed identical");
        C::Mutation inFlight(extra[i]);
        C::Token during(C::Stamp(),&h,1,&a,1,extra,6);
        Check(!during.clean(),"new token subscribed midway through an owner mutation");
    }
    C::Token removed(C::Stamp(),&h,1,&a,1,extra,6);
    Check(!removed.matches(&h,1,&a,1,extra,5),"removed collection/layout identity stayed valid");
    std::vector<const void*> all(C::EXTRA_LIMIT+1);for(size_t i=0;i<C::EXTRA_LIMIT+1;++i) all[i]=Address(50000+i);
    C::Token maximum(C::Stamp(),&h,1,&a,1,&all[0],C::EXTRA_LIMIT);
    Check(maximum.matches(&h,1,&a,1,&all[0],C::EXTRA_LIMIT),"full EXTRA_LIMIT owner watches rejected");
    bool rejected=false;
    try { C::Token oversized(C::Stamp(),&h,1,&a,1,&all[0],C::EXTRA_LIMIT+1); } catch(const std::exception&) { rejected=true; }
    Check(rejected,"owner watch overflow truncated");
    const void* duplicate[2]={extra[0],extra[0]};rejected=false;
    try { C::Token aliases(C::Stamp(),&h,1,&a,1,duplicate,2); } catch(const std::exception&) { rejected=true; }
    Check(rejected,"duplicate owner watch accepted");
    C::Token foreign(C::Stamp(),&h,1,&a,1,extra,6);
    for(size_t i=0;i<25000;++i) { C::Mutation otherShip(Address(4500)); }
    Check(foreign.clean(),"stationary unrelated construction dirtied ready ship");
}
static void InFlightAndRegistrationGap()
{
    const void* h=Address(3);const void* a=Address(10003);
    {
        C::Mutation outer(h);
        { C::Mutation inner(h); }
        C::Token during(C::Stamp(),&h,1,&a,1);
        Check(!during.clean(),"registration inside a nested in-flight mutation accepted");
    }
    const unsigned __int64 before=C::Stamp();
    { C::Mutation changedAndRestored(h); }
    C::Token gap(before,&h,1,&a,1);Check(!gap.clean(),"complete ABA between capture and registration missed");
    C::Token fresh(C::Stamp(),&h,1,&a,1);Check(fresh.clean(),"completed mutation poisoned later preparations");
    try { C::Mutation nativeException(h);throw std::runtime_error("native failed"); } catch(const std::exception&) {}
    C::Token afterException(C::Stamp(),&h,1,&a,1);Check(afterException.clean(),"native exception leaked in-flight mutation");
}
static void BudgetsAndRetirement()
{
    std::vector<const void*> h(C::SOURCE_LIMIT+1);std::vector<const void*> a(C::SOURCE_LIMIT+1);
    for(size_t i=0;i<C::SOURCE_LIMIT+1;++i) { h[i]=Address(500+i);a[i]=Address(200000+i); }
    { C::Token largeDeck(C::Stamp(),&h[0],1024,&a[0],1024);
      Check(largeDeck.ownsHull(h[0]) && largeDeck.ownsHull(h[1023]) && !largeDeck.ownsHull(h[1024]),"ownsHull accuracy at 1024 hulls");
      Check(largeDeck.matches(&h[0],1024,&a[0],1024),"1024 source capacity rejected");
      Check(!largeDeck.matches(&h[0],1023,&a[0],1024),"removed hull kept old navigation"); }
    { C::Token maximum(C::Stamp(),&h[0],C::SOURCE_LIMIT,&a[0],C::SOURCE_LIMIT);
      Check(maximum.matches(&h[0],C::SOURCE_LIMIT,&a[0],C::SOURCE_LIMIT),"full SOURCE_LIMIT capacity rejected");
      C::Mutation targeted(h[900]);
      Check(!maximum.clean() && !maximum.ownsHull(h[0]),"targeted invalidation missed at >512 hull index"); }
    bool rejected=false;try { C::Token tooMany(C::Stamp(),&h[0],C::SOURCE_LIMIT+1,&a[0],C::SOURCE_LIMIT); } catch(const std::exception&) { rejected=true; }
    Check(rejected,"source overflow silently truncated");
    const void* bad[2]={h[0],h[0]};
    rejected=false;try { C::Token duplicate(C::Stamp(),bad,2,&a[0],2); } catch(const std::exception&) { rejected=true; }
    Check(rejected,"duplicate native source accepted");
    C::Token* tokens[32];for(size_t i=0;i<32;++i) tokens[i]=Make(50+i,C::Stamp());
    rejected=false;try { C::Token* extra=Make(100,C::Stamp());delete extra; } catch(const std::exception&) { rejected=true; }
    Check(rejected,"registration overflow unbounded");
    for(size_t i=0;i<32;++i) delete tokens[i];
    // Issue more notifications after unregistering every heap-owned token.
    for(size_t i=0;i<32;++i) { C::Mutation afterRetirement(Address(50+i)); }
    std::vector<C::Mutation*> active;
    C::Token survivor(C::Stamp(),&h[0],1,&a[0],1);
    for(size_t i=0;i<65;++i) active.push_back(new C::Mutation(Address(1000+i)));
    Check(!survivor.clean(),"mutation journal overflow failed open");
    { C::Token overlapping(C::Stamp(),&h[0],1,&a[0],1);Check(!overlapping.clean(),"new token accepted during journal overflow"); }
    for(size_t i=0;i<active.size();++i) delete active[i];
    C::Token fresh(C::Stamp(),&h[0],1,&a[0],1);Check(fresh.clean(),"bounded journal did not recover after all exits");
    void* inaccessible=VirtualAlloc(NULL,4096,MEM_RESERVE|MEM_COMMIT,PAGE_NOACCESS);
    Check(inaccessible!=NULL,"guard-page allocation failed");
    const void* guard=inaccessible;
    { C::Token addressOnly(C::Stamp(),&guard,1,&a[0],1);C::Mutation notify(guard);Check(!addressOnly.clean(),"inaccessible source address missed"); }
    VirtualFree(inaccessible,0,MEM_RELEASE);
}
static HANDLE startEvent,enteredEvent,releaseEvent;
static DWORD WINAPI HeldMutation(void*)
{ C::Mutation held(Address(7));SetEvent(enteredEvent);WaitForSingleObject(releaseEvent,10000);return 0; }
static DWORD WINAPI Churn(void* argument)
{
    const size_t n=reinterpret_cast<size_t>(argument);
    WaitForSingleObject(startEvent,10000);
    for(size_t i=0;i<25000;++i) { C::Mutation native(Address(100+n)); }
    return 0;
}
static void Concurrent()
{
    enteredEvent=CreateEventW(NULL,TRUE,FALSE,NULL);releaseEvent=CreateEventW(NULL,TRUE,FALSE,NULL);
    Check(enteredEvent && releaseEvent,"mutation coordination events failed");
    HANDLE held=CreateThread(NULL,0,HeldMutation,NULL,0,NULL);
    Check(held && WaitForSingleObject(enteredEvent,10000)==WAIT_OBJECT_0,"foreign mutation never entered");
    C::Token* during=Make(7,C::Stamp());Check(!during->clean(),"foreign in-flight source accepted");delete during;
    SetEvent(releaseEvent);Check(WaitForSingleObject(held,10000)==WAIT_OBJECT_0,"foreign mutation hung");
    CloseHandle(held);CloseHandle(enteredEvent);CloseHandle(releaseEvent);
    startEvent=CreateEventW(NULL,TRUE,FALSE,NULL);Check(startEvent!=NULL,"start event failed");
    C::Token* independent=Make(8,C::Stamp());HANDLE threads[4];
    for(size_t i=0;i<4;++i) { threads[i]=CreateThread(NULL,0,Churn,reinterpret_cast<void*>(i),0,NULL);Check(threads[i]!=NULL,"churn thread failed"); }
    SetEvent(startEvent);
    for(size_t i=0;i<10000;++i)
    {
        C::Token* observed=Make(100+i%4,C::Stamp());
        // Initial capture may conservatively fail during any concurrent event.
        // It must still safely unregister while native notifications continue.
        delete observed;
    }
    Check(WaitForMultipleObjects(4,threads,TRUE,15000)==WAIT_OBJECT_0,"notification/registration lock inversion");
    Check(independent->clean(),"foreign ready ship affected by concurrent unrelated loads");delete independent;
    for(size_t i=0;i<4;++i) CloseHandle(threads[i]);CloseHandle(startEvent);
    Check(!C::registry.overflow && !C::registry.failed,"journal state leaked after concurrency");
}
int main()
{
    try
    {
        ParkedReturn();LocalAndABA();StationaryContainers();InFlightAndRegistrationGap();BudgetsAndRetirement();Concurrent();
        std::puts("PASS ColliderLifetime:100000 unrelated loads; queued retire/constructor ABA; actor and hull set changes; capture-registration gap; nested/foreign mutations; native exceptions; bounded overflow and recovery; inaccessible address callbacks;100000 concurrent mutations and10000 token retirements. 1536 watched owner/container identities; stationary insert before new hull; null optional sources ignored. No native memory pin claim.");return 0;
    }
    catch(const std::exception& e) { std::printf("FAIL ColliderLifetime: %s\n",e.what());return 1; }
}
