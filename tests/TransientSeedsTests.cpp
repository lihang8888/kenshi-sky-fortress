// SPDX-License-Identifier: GPL-3.0-or-later
#include "TransientSeeds.h"
#include <cstdio>
#include <stdexcept>
#include <malloc.h>
#include <xmmintrin.h>
using MovementControls::Vector;
struct List { unsigned int count,maxSize; Vector* stuff; };
void Check(bool c,const char* msg) { if(!c) throw std::runtime_error(msg); }
struct Allocator
{
    bool fail;
    int allocations, releases;
    Allocator() : fail(false), allocations(0), releases(0) {}
    void* allocate(int& bytes) { if(fail) return NULL; ++allocations; return _aligned_malloc(bytes,16); }
    void release(void* p,int) { ++releases; _aligned_free(p); }
};
int main()
{
    try
    {
        // Replay the inspected executable's UNPCKLPS sequence at 0x1403CCC97:
        // unpack(unpack(x,z),unpack(y,0)) produces [x,y,z,0], NOT [x,z,y,0].
        const __m128 nativePoint=_mm_unpacklo_ps(
            _mm_unpacklo_ps(_mm_set_ss(93.57f),_mm_set_ss(93.68f)),
            _mm_unpacklo_ps(_mm_set_ss(175.593f),_mm_setzero_ps()));
        float nativeValues[4]; _mm_storeu_ps(nativeValues,nativePoint);
        const Vector regression=TransientSeeds::NavigationPoint(Vector(-31064.3,1755.93,13936.8),Vector(-32000,0,13000));
        Check(fabs(regression.x-nativeValues[0])<0.001 && fabs(regression.y-nativeValues[1])<0.001 &&
            fabs(regression.z-nativeValues[2])<0.001,"match native SSE seed coordinate sequence (Y remains height)");
        Vector originals[]={Vector(1,100,1),Vector(4,200,4)};
        List list={2,8,originals};
        std::vector<Vector> extra; extra.push_back(Vector(2,1755.93,2)); extra.push_back(extra[0]);
        {
            TransientSeeds::Buffer<List,Vector> outer(list,extra);
            Check(list.count==3 && list.stuff!=originals && list.stuff[2].y==1755.93,
                "append one elevated seed without flattening altitude");
            Check(originals[0].y==100 && originals[1].y==200,"preserve original user seed storage");
            Vector* outerStorage=list.stuff;
            { TransientSeeds::Buffer<List,Vector> inner(list,extra); Check(list.count==3,"nested retries deduplicate seeds"); }
            Check(list.stuff==outerStorage && list.count==3,"nested scope restores outer buffer");
        }
        Check(list.stuff==originals && list.count==2 && list.maxSize==8,"restore native pointer/count/capacity");
        try { TransientSeeds::Buffer<List,Vector> scope(list,extra); throw std::runtime_error("simulated generation failure"); }
        catch(const std::runtime_error&) {}
        Check(list.stuff==originals && list.count==2 && list.maxSize==8,"restore on generation exception");
        List empty={0,0,NULL};
        { TransientSeeds::Buffer<List,Vector> scope(empty,extra); Check(empty.count==1,"support zone with no existing seed list"); }
        Check(empty.stuff==NULL && empty.count==0 && empty.maxSize==0,"restore empty zone list");
        Check(TransientSeeds::InsideXZ(Vector(2,1755,2),Vector(0,0,0),Vector(5,0,5)),"zone filter preserves airborne height");
        Check(!TransientSeeds::InsideXZ(Vector(20,1755,2),Vector(0,0,0),Vector(5,0,5)),"exclude unrelated zones");
        const Vector converted=TransientSeeds::NavigationPoint(Vector(-31064.3,1755.93,13936.8),Vector(-32000,0,13000));
        Check(fabs(converted.x-93.57)<0.001 && fabs(converted.y-175.593)<0.001 && fabs(converted.z-93.68)<0.001,
            "navigation seed retains Y altitude with task offset, XYZ order and native 0.1 scale");
        const Vector observed=TransientSeeds::NavigationPoint(Vector(-30943.8,1725.89,13880.3),Vector(-32256,0,13824));
        Check(fabs(observed.x-131.22)<0.001 && fabs(observed.y-172.589)<0.001 && fabs(observed.z-5.63)<0.001,
            "regression for successful applied-world navigation query from 0.0.10 log");
        Allocator allocator;
        TransientSeeds::NativeArray native={NULL,0,static_cast<int>(0x80000000U)};
        std::vector<TransientSeeds::Point4> additions;
        TransientSeeds::Point4 first={{1,3,2,0}},second={{4,175.593f,5,0}};
        additions.push_back(first);
        Check(TransientSeeds::Append(native,additions,allocator) && native.count==1,"create array through engine allocator");
        TransientSeeds::Point4* storage=native.data;
        additions[0]=second;
        Check(TransientSeeds::Append(native,additions,allocator) && native.count==2 && native.data==storage,
            "append preserves default seeds and uses spare native capacity");
        Check(native.data[0].values[1]==3 && native.data[1].values[1]>175,"do not flatten elevated seed Y");
        additions.resize(32,second);
        allocator.fail=true;
        Check(!TransientSeeds::Append(native,additions,allocator) && native.data==storage && native.count==2,
            "allocation failure preserves native pointer and count");
        allocator.fail=false;
        Check(TransientSeeds::Append(native,additions,allocator) && native.count==34 && allocator.releases==1,
            "growth frees only engine-owned old storage");
        allocator.release(native.data,0);
        __declspec(align(16)) TransientSeeds::Point4 external[1]={first};
        TransientSeeds::NativeArray borrowed={external,1,static_cast<int>(0x80000001U)};
        Check(TransientSeeds::Append(borrowed,additions,allocator) && external[0].values[1]==3 && allocator.releases==2,
            "preserve borrowed storage without freeing it");
        allocator.release(borrowed.data,0);
        TransientSeeds::NativeArray invalid={NULL,5,2};
        Check(!TransientSeeds::Append(invalid,additions,allocator),"reject inconsistent native array");
        {
            TransientSeeds::NativeArray bulk={NULL,0,static_cast<int>(0x80000000U)};
            std::vector<TransientSeeds::Point4> many(700,second);
            Check(TransientSeeds::Append(bulk,many,allocator) && bulk.count==700,"accept 700 physical nav seeds without failing cap");
            allocator.release(bulk.data,0);
        }
        std::puts("PASS: airborne seed conversion, native/default seed preservation, growth, allocation failure, borrowed storage, transient restoration and zone filtering.");
        return 0;
    }
    catch(const std::exception& e) { std::fprintf(stderr,"FAIL: %s\n",e.what()); return 1; }
}
