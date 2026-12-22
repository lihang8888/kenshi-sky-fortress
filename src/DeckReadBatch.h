// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <Windows.h>

namespace DeckReadBatch
{
    // Positive VirtualQuery results for one synchronous traversal only.
    // No object pointers, ownership or object contents are cached here.
    struct Counts
    {
        unsigned int calls,queries,hits;
        Counts():calls(0),queries(0),hits(0) {}
    };
    class Scope;
    static __declspec(thread) Scope* current=NULL;
    class Scope
    {
        struct Range { size_t begin,end; };
        enum { CAPACITY=128 };
        Range ranges[CAPACITY];
        unsigned int count,replace,lastHit;
        bool active;
        volatile LONG *physical,*nodes;
        LONG physicalStamp,nodeStamp;
        Counts& stats;
        Scope* previous;
        static LONG epoch(volatile LONG* value) { return InterlockedCompareExchange(value,0,0); }
        Scope(const Scope&);
        Scope& operator=(const Scope&);
    public:
        Scope(Counts& c,volatile LONG& a,volatile LONG& b,bool reuseExisting=false)
            :count(0),replace(0),lastHit(0),active(true),physical(&a),nodes(&b),physicalStamp(epoch(&a)),nodeStamp(epoch(&b)),
             stats(c),previous(NULL)
        {
            if(reuseExisting && current!=NULL)
            {
                active=false;
                return;
            }
            previous=current;
            current=this;
        }
        ~Scope()
        {
            if(!active) return;
            current=previous;
            if(previous) { previous->count=previous->replace=previous->lastHit=0; }
        }
        bool readable(const void* ptr,size_t bytes)
        {
            if(!bytes) return true;
            size_t cursor=reinterpret_cast<size_t>(ptr);
            const size_t end=cursor+bytes;
            if(!cursor || end<cursor) return false;
            ++stats.calls;
            const LONG a=epoch(physical),b=epoch(nodes);
            if(a!=physicalStamp || b!=nodeStamp)
            { count=replace=lastHit=0;physicalStamp=a;nodeStamp=b; }
            while(cursor<end)
            {
                size_t next=cursor;
                if(count && lastHit<count && cursor>=ranges[lastHit].begin && cursor<ranges[lastHit].end)
                { next=ranges[lastHit].end;++stats.hits; }
                else
                {
                    for(unsigned int i=0;i<count;++i)
                        if(cursor>=ranges[i].begin && cursor<ranges[i].end)
                        { next=ranges[i].end;lastHit=i;++stats.hits;break; }
                }
                if(next==cursor)
                {
                    MEMORY_BASIC_INFORMATION m;
                    ++stats.queries;
                    if(!VirtualQuery(reinterpret_cast<const void*>(cursor),&m,sizeof(m)) ||
                       m.State!=MEM_COMMIT || (m.Protect & (PAGE_GUARD|PAGE_NOACCESS))) return false;
                    const size_t begin=reinterpret_cast<size_t>(m.BaseAddress);
                    next=begin+m.RegionSize;
                    if(begin>cursor || next<=cursor) return false;
                    const unsigned int at=count<CAPACITY?count++:(replace++%CAPACITY);
                    ranges[at].begin=begin;ranges[at].end=next;
                    lastHit=at;
                }
                cursor=next;
            }
            return true;
        }
    };
}
