// SPDX-License-Identifier: GPL-3.0-or-later
#include "PointerIndex.h"
#include <cstdio>
#include <stdexcept>
static void Check(bool value,const char* why) { if(!value) throw std::runtime_error(why); }
static const void* Actor(size_t n) { return reinterpret_cast<const void*>((n+1)*4096+0x100000000ULL); }
int main()
{
    try
    {
        PointerIndex<1024> index;
        Check(index.insert(NULL,0)==PointerIndex<1024>::INVALID && !index.find(NULL),"null native actor admitted");
        for(size_t i=0;i<512;++i)
        {
            Check(index.insert(Actor(i),i)==PointerIndex<1024>::INSERTED,"unique aligned/high-address actor rejected");
            Check(index.insert(Actor(i),999)==PointerIndex<1024>::PRESENT,"shared actor not deduplicated");
        }
        Check(index.size()==512 && index.insert(Actor(512),0)==PointerIndex<1024>::FULL,"combined actor limit not enforced");
        for(size_t i=0;i<512;++i)
        { size_t value=999;Check(index.find(Actor(i),&value) && value==i,"actor alias overwrites original pose index"); }
        Check(!index.find(Actor(512)),"unknown external obstacle classified as own actor");
        index.clear();Check(index.size()==0,"actor table not cleared");
        for(size_t i=0;i<512;++i) Check(!index.find(Actor(i)),"stale actor address retained after world reset");
        // 256 buildings sharing some physical hulls: a native body must move
        // once regardless of how many ownership lists reference it.
        double positions[300]={0};
        for(size_t building=0;building<256;++building)
        {
            const size_t ids[3]={building,building+1,building%16};
            for(int j=0;j<3;++j) if(index.insert(Actor(ids[j]),ids[j])==PointerIndex<1024>::INSERTED) positions[ids[j]]+=0.5;
        }
        Check(index.size()==257,"shared hull aggregate identity count incorrect");
        for(int i=0;i<257;++i) Check(positions[i]==0.5,"shared native actor translated twice");
        for(int frame=0;frame<1000;++frame)
        { index.clear();for(size_t i=0;i<128;++i) Check(index.insert(Actor(i+frame),i)==PointerIndex<1024>::INSERTED,"warmed capture reset fails"); }
        // Verify 4096-slot table matching NativePlatformMotion ACTOR_LIMIT (2048)
        PointerIndex<4096> fullTown;
        for(size_t i=0;i<2048;++i)
            Check(fullTown.insert(Actor(i),i)==PointerIndex<4096>::INSERTED,"4096 table accepts 2048 actors");
        Check(fullTown.insert(Actor(42),0)==PointerIndex<4096>::PRESENT,"4096 table deduplicates actors");
        Check(fullTown.find(Actor(2047)) && !fullTown.find(Actor(2048)),"4096 table O(1) find accurate");

        // DynamicPointerIndex scaling beyond fixed caps
        DynamicPointerIndex dyn;
        Check(dyn.insert(NULL,0)==DynamicPointerIndex::INVALID && !dyn.find(NULL),"dynamic index admits null");
        for(size_t i=0;i<5000;++i)
        {
            Check(dyn.insert(Actor(i),i)==DynamicPointerIndex::INSERTED,"dynamic index insert failed at 5000+");
            Check(dyn.insert(Actor(i),999)==DynamicPointerIndex::PRESENT,"dynamic index failed deduplication");
        }
        Check(dyn.size()==5000,"dynamic index count mismatch");
        for(size_t i=0;i<5000;++i)
        {
            size_t val=0;
            Check(dyn.find(Actor(i),&val) && val==i,"dynamic index value lookup mismatch");
        }
        Check(!dyn.find(Actor(5000)),"dynamic index false positive");
        dyn.clear();
        Check(dyn.size()==0 && !dyn.find(Actor(0)) && !dyn.find(Actor(4999)),"dynamic index clear leaves stale entry");
        Check(dyn.insert(Actor(12345),77)==DynamicPointerIndex::INSERTED,"dynamic index insert after clear failed");
        std::puts("PASS PointerIndex: bounded high-address/aligned identities, DynamicPointerIndex 5000+ scaling, shared hull deduplication, own-vs-external filtering, overflow rejection and 1000 lifecycle resets");return 0;
    }
    catch(const std::exception& error) { std::printf("FAIL PointerIndex: %s\n",error.what());return 1; }
}
