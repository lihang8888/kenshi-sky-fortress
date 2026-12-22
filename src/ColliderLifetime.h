// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <Windows.h>
#include "PointerIndex.h"
#include <stdexcept>

// Address-only notifications. No native object is read or owned here. This is
// invalidation, NOT a lock that makes native memory safe to dereference.
namespace ColliderLifetime
{
    enum { SOURCE_LIMIT=32768,TOKEN_LIMIT=32,MUTATION_LIMIT=64,EXTRA_LIMIT=65536 };
    class Token;
    struct Registry
    {
        SRWLOCK mutex;
        Token* tokens[TOKEN_LIMIT];
        struct Active { const void* address;unsigned int depth; } active[MUTATION_LIMIT];
        unsigned __int64 serial;
        unsigned int overflow;
        bool failed;
        Registry():serial(0),overflow(0),failed(false)
        { InitializeSRWLock(&mutex);ZeroMemory(tokens,sizeof(tokens));ZeroMemory(active,sizeof(active)); }
    };
    static Registry registry;
    struct Lock
    {
        Lock() { AcquireSRWLockExclusive(&registry.mutex); }
        ~Lock() { ReleaseSRWLockExclusive(&registry.mutex); }
    private:Lock(const Lock&);Lock& operator=(const Lock&);
    };
    inline unsigned __int64 Stamp() { Lock lock;return registry.serial; }
    class Token
    {
        DynamicPointerIndex hulls,actors;
        DynamicPointerIndex watched;
        // Optional per-hull retirement evidence for returning parked actors.
        // Normal navigation, movement, queries and rollback always use clean().
        // 1 is a witnessed local mutation. 2 prevents any selective return.
        std::vector<unsigned char> retired;
        volatile LONG dirty;
        void retireLocked(const void* address)
        {
            size_t i=0;
            if(!address || !hulls.find(address,&i) || i>=retired.size()) { invalidate();return; }
            retired[i]=1;
            InterlockedCompareExchange(&dirty,1,0);
        }
        int slot;
        Token(const Token&);Token& operator=(const Token&);
        friend void NotifyLocked(const void*);
    public:
        // Capture must START after stamp was read. Changes anywhere during
        // this short initial capture are conservatively rejected; established
        // tokens are invalidated only for one of their own hull/owner/container addresses.
        Token(unsigned __int64 stamp,const void*const* h,size_t hn,const void*const* a,size_t an,
            const void*const* extra=NULL,size_t en=0,bool trackReturns=false)
            :dirty(0),slot(-1)
        {
            if(!hn || hn>SOURCE_LIMIT || !an || an>SOURCE_LIMIT || en>EXTRA_LIMIT || (en && !extra)) throw std::runtime_error("collider lifetime source budget rejected");
            if(trackReturns && !en) retired.resize(hn,0);
            hulls.reserve(hn);actors.reserve(an);watched.reserve(hn+en);
            for(size_t i=0;i<hn;++i) if(hulls.insert(h[i],i)!=DynamicPointerIndex::INSERTED)
                throw std::runtime_error("collider lifetime duplicate/null hull");
            for(size_t i=0;i<an;++i) if(actors.insert(a[i],i)!=DynamicPointerIndex::INSERTED)
                throw std::runtime_error("collider lifetime duplicate/null actor");
            for(size_t i=0;i<hn;++i) if(watched.insert(h[i],i)!=DynamicPointerIndex::INSERTED)
                throw std::runtime_error("collider lifetime hull watch unavailable");
            for(size_t i=0;i<en;++i) if(watched.insert(extra[i],hn+i)!=DynamicPointerIndex::INSERTED)
                throw std::runtime_error("collider lifetime duplicate/null owner watch");
            Lock lock;
            for(int i=0;i<TOKEN_LIMIT;++i) if(!registry.tokens[i]) { slot=i;break; }
            if(slot<0) throw std::runtime_error("collider lifetime registration budget exceeded");
            if(stamp!=registry.serial || registry.overflow || registry.failed) dirty=2;
            for(int i=0;i<MUTATION_LIMIT;++i)
                if(registry.active[i].depth && watched.find(registry.active[i].address)) dirty=2;
            registry.tokens[slot]=this;
        }
        ~Token() { Lock lock;if(slot>=0) registry.tokens[slot]=NULL; }
        bool clean() const { return InterlockedCompareExchange(const_cast<volatile LONG*>(&dirty),0,0)==0; }
        bool ownsHull(const void* hull) const { return clean() && hulls.find(hull); }
        bool ownsActor(const void* actor) const { return clean() && actors.find(actor); }
        void invalidate() { InterlockedExchange(&dirty,2); }
        // Caller holds Lock from this check until the last direct SDK access.
        // This is only eligibility, never authorizes a stale pointer by itself.
        bool returnEligibleLocked(const void* hull,const void* actor) const
        {
            size_t i=0;
            return InterlockedCompareExchange(const_cast<volatile LONG*>(&dirty),0,0)==1 &&
                !registry.failed && !registry.overflow && hulls.find(hull,&i) &&
                i<retired.size() && !retired[i] && actors.find(actor);
        }
        void requireClean() const { if(!clean()) throw std::runtime_error("ship collider source retired or rebuilt"); }
        bool matches(const void*const* h,size_t hn,const void*const* a,size_t an,
            const void*const* extra=NULL,size_t en=0)
        {
            if(!clean()) return false;
            bool equal=hn==hulls.size() && an==actors.size() && en<=EXTRA_LIMIT && hn+en==watched.size() && (!en || extra);
            // Input snapshot arrays have already been de-duplicated. This
            // comparison does not turn an invalidated token clean again.
            for(size_t i=0;equal && i<hn;++i) equal=hulls.find(h[i]);
            for(size_t i=0;equal && i<an;++i) equal=actors.find(a[i]);
            for(size_t i=0;equal && i<en;++i) equal=!hulls.find(extra[i]) && watched.find(extra[i]);
            if(!equal) invalidate();
            return equal && clean();
        }
    };
    inline void NotifyLocked(const void* address)
    {
        if(++registry.serial==0) registry.failed=true;
        for(int i=0;i<TOKEN_LIMIT;++i)
        {
            Token* token=registry.tokens[i];
            if(!token) continue;
            if(registry.failed || !address) token->invalidate();
            else if(token->watched.find(address)) token->retireLocked(address);
        }
    }
    class Mutation
    {
        const void* address;
        int slot;
        Mutation(const Mutation&);Mutation& operator=(const Mutation&);
    public:
        explicit Mutation(const void* p):address(p),slot(-1)
        {
            if(!address) return;
            Lock lock;NotifyLocked(address);
            for(int i=0;i<MUTATION_LIMIT;++i)
                if(registry.active[i].depth && registry.active[i].address==address) { slot=i;break; }
            if(slot<0) for(int i=0;i<MUTATION_LIMIT;++i)
                if(!registry.active[i].depth) { slot=i;registry.active[i].address=address;break; }
            if(slot<0) { ++registry.overflow;NotifyLocked(NULL); }
            else if(++registry.active[slot].depth==0) { registry.failed=true;NotifyLocked(NULL); }
        }
        ~Mutation()
        {
            if(!address) return;
            Lock lock;NotifyLocked(address);
            if(slot>=0) { if(!--registry.active[slot].depth) registry.active[slot].address=NULL; }
            else --registry.overflow;
        }
    };
}
