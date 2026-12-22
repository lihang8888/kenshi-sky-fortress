// SPDX-License-Identifier: GPL-3.0-or-later
#include "DeckReadBatch.h"
#include <cstdio>
#include <stdexcept>

using namespace DeckReadBatch;
static void Check(bool result,const char* what)
{
    if(!result) throw std::runtime_error(what);
}
static DWORD WINAPI OtherThread(void*) { return current==NULL?0:1; }
int main()
{
    SYSTEM_INFO si;GetSystemInfo(&si);
    const size_t page=si.dwPageSize;
    char* data=static_cast<char*>(VirtualAlloc(NULL,page*4,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE));
    if(!data) return 1;
    volatile LONG physical=0,nodes=0;
    try
    {
        Counts stats;
        DWORD previous=0;
        {
            Scope batch(stats,physical,nodes);
            Check(current==&batch,"missing scope");
            Check(!batch.readable(NULL,1) && batch.readable(NULL,0),"null span");
            Check(!batch.readable(reinterpret_cast<void*>(size_t(-4)),8),"overflow");
            Check(batch.readable(data,16) && batch.readable(data+page+25,300),"committed region");
            Check(stats.queries==1 && stats.hits==1,"reuse failed");
            HANDLE t=CreateThread(NULL,0,OtherThread,NULL,0,NULL);
            DWORD result=1;
            Check(t && WaitForSingleObject(t,5000)==WAIT_OBJECT_0 && GetExitCodeThread(t,&result) && !result,"cross thread scope");
            CloseHandle(t);
            Check(VirtualProtect(data+page,page,PAGE_NOACCESS,&previous)!=0,"protect");
            InterlockedIncrement(&physical);
            Check(!batch.readable(data+page-2,4),"unreadable tail accepted");
            Check(VirtualProtect(data+page,page,PAGE_READONLY,&previous)!=0,"readable");
            InterlockedIncrement(&nodes);
            Check(batch.readable(data+page-2,4),"readable region boundary");
            Check(VirtualProtect(data+page,page,PAGE_READWRITE|PAGE_GUARD,&previous)!=0,"guard");
            InterlockedIncrement(&nodes);
            Check(!batch.readable(data+page,4),"guard accepted");
            {
                Scope inner(stats,physical,nodes);
                Check(current==&inner && inner.readable(data,1),"nested scope");
            }
            const unsigned int before=stats.queries;
            Check(current==&batch && batch.readable(data,1) && stats.queries==before+1,"outer stale range");
            {
                Scope reused(stats,physical,nodes,true);
                Check(current==&batch && current->readable(data,1),"reuseExisting preserves outer scope");
            }
            const unsigned int beforeReuse=stats.queries;
            Check(current==&batch && batch.readable(data,1) && stats.queries==beforeReuse,"reuseExisting keeps outer cache warm");
        }
        Check(!current,"scope leaked");
        {
            Scope standalone(stats,physical,nodes,true);
            Check(current==&standalone && standalone.readable(data,1),"reuseExisting activates when no outer scope");
        }
        Check(!current,"standalone reuseExisting leaked");
        Check(VirtualProtect(data,page,PAGE_NOACCESS,&previous)!=0,"retire");
        {
            Scope next(stats,physical,nodes);
            Check(!next.readable(data,1),"stale across steps");
        }
        Check(VirtualProtect(data,4*page,PAGE_READWRITE,&previous)!=0,"restore");
        Counts repeats;
        for(int frame=0;frame<1000;++frame)
        {
            Scope capture(repeats,physical,nodes);
            for(int n=0;n<90;++n) Check(capture.readable(data+((n*131)%page),128),"heap replay");
        }
        Check(repeats.calls==90000 && repeats.queries==1000,"synthetic heap query count");
        std::printf("PASS DeckReadBatch: %u checks in one contiguous allocation, %u VirtualQuery calls over 1000 scopes; epoch, thread, page, guard and overflow checks\n",repeats.calls,repeats.queries);
    }
    catch(const std::exception& e)
    {
        std::printf("FAIL DeckReadBatch: %s\n",e.what());
        VirtualFree(data,0,MEM_RELEASE);
        return 1;
    }
    VirtualFree(data,0,MEM_RELEASE);
    return 0;
}
