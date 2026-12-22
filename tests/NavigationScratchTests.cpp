// SPDX-License-Identifier: GPL-3.0-or-later
#include "NavigationScratch.h"
#include <cstdio>
#include <cstdlib>
#include <set>
#include <stdexcept>
void Check(bool v,const char* message) { if(!v) throw std::runtime_error(message); }
struct Allocator
{
    std::set<void*> live;
    int allocations, releases;
    bool fail;
    Allocator() : allocations(0),releases(0),fail(false) {}
    void* allocate(size_t bytes)
    {
        if(fail) return NULL;
        void* p=std::malloc(bytes); if(!p) throw std::bad_alloc();
        live.insert(p); ++allocations; return p;
    }
    void release(void* p)
    {
        Check(live.erase(p)==1,"releasing storage not owned by allocator");
        ++releases; std::free(p);
    }
};
int main()
{
    try
    {
        Allocator allocator; void* slot=NULL;
        // Regression: the native queue freed its scratch at the end of each
        // batch. Every idle preflight must provision and clean its own array.
        for(int i=0;i<3;++i)
        {
            { NavigationScratch::Scope<Allocator> scope(slot,512,allocator);
              Check(scope.ready() && scope.created() && slot,"idle preflight provisions absent native scratch"); }
            Check(!slot && allocator.live.empty(),"idle preflight returns slot to empty after cleanup");
        }
        Check(allocator.allocations==3 && allocator.releases==3,"repeated checks have balanced lifetime");
        {
            NavigationScratch::Scope<Allocator> scope(slot,512,allocator);
            allocator.release(slot); slot=allocator.allocate(1024*sizeof(void*));
        }
        Check(!slot && allocator.live.empty(),"native growth frees final pointer, without freeing old pointer twice");
        slot=allocator.allocate(512*sizeof(void*));
        {
            NavigationScratch::Scope<Allocator> scope(slot,512,allocator);
            Check(scope.ready() && !scope.created(),"existing native buffer is borrowed");
            allocator.release(slot); slot=allocator.allocate(2048*sizeof(void*));
        }
        Check(slot && allocator.live.size()==1,"borrowed resized storage remains owned by native queue");
        allocator.release(slot); slot=NULL;
        try
        {
            NavigationScratch::Scope<Allocator> scope(slot,512,allocator);
            throw std::runtime_error("generation failure");
        }
        catch(const std::runtime_error&) {}
        Check(!slot && allocator.live.empty(),"generation exception cleans scratch");
        allocator.fail=true;
        { NavigationScratch::Scope<Allocator> scope(slot,512,allocator); Check(!scope.ready() && !slot,"allocation failure refuses generation"); }
        allocator.fail=false; const int calls=allocator.allocations;
        { NavigationScratch::Scope<Allocator> zero(slot,0,allocator),negative(slot,-1,allocator),large(slot,1048577,allocator);
          Check(!zero.ready() && !negative.ready() && !large.ready(),"invalid capacities rejected"); }
        Check(allocator.allocations==calls && !slot,"invalid requests never allocate or publish");
        std::puts("PASS: idle-after-native-cleanup regression, repeated preflight, native buffer growth, borrowed ownership, exception cleanup, allocation failure and capacity bounds.");
        return 0;
    }
    catch(const std::exception& e) { std::fprintf(stderr,"FAIL: %s\n",e.what()); return 1; }
}
