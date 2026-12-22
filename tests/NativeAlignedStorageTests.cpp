// SPDX-License-Identifier: GPL-3.0-or-later
#include "NativeAlignedStorage.h"
#include <xmmintrin.h>
#include <cstdio>
#include <stdexcept>
using NativeAlignedStorage::Buffer;
static void Check(bool ok,const char* message) { if(!ok) throw std::runtime_error(message); }
// Real aligned SSE load/store, matching the access that faulted at C8B432.
__declspec(noinline) void NativeWrite(void* p) { _mm_store_ps(static_cast<float*>(p),_mm_set_ps(4,3,2,1)); }
__declspec(noinline) float NativeRead(const void* p)
{
    const __m128 v=_mm_load_ps(static_cast<const float*>(p));
    const __m128 pair=_mm_add_ps(v,_mm_shuffle_ps(v,v,_MM_SHUFFLE(1,0,3,2)));
    return _mm_cvtss_f32(_mm_add_ss(pair,_mm_shuffle_ps(pair,pair,_MM_SHUFFLE(1,1,1,1))));
}
struct MixedFrame { unsigned char prefix[8]; Buffer<16> hit; double suffix; };
static_assert(offsetof(MixedFrame,hit)==16 && __alignof(MixedFrame)==16,"mixed frame must pad vector member");
__declspec(noinline) void CheckFrame(int seed)
{
    volatile double unrelated[5]={double(seed),2,3,4,5};
    Buffer<16> input; MixedFrame frame; Buffer<0x60> query;
    Check(NativeAlignedStorage::Aligned16(input.data) && NativeAlignedStorage::Aligned16(frame.hit.data) &&
        NativeAlignedStorage::Aligned16(query.data),"stack/member alignment lost");
    NativeWrite(input.data); NativeWrite(frame.hit.data);
    Check(NativeRead(input.data)==10 && NativeRead(frame.hit.data)==10,"native SSE boundary read/write failed");
    const float* out=reinterpret_cast<const float*>(frame.hit.data);
    Check(out[0]==1 && out[1]==2 && out[2]==3 && out[3]==4,"output vector corrupted");
    // The exact misalignment found in the dump: output address ends in 0x...388.
    Check(!NativeAlignedStorage::Aligned16(query.data+8),"eight-byte-aligned output was accepted");
    Check(!NativeAlignedStorage::Aligned16(NULL),"null vector accepted");
    Check(unrelated[0]==seed,"unrelated frame storage clobbered");
}
int main()
{
    try
    {
        for(int i=0;i<32;++i) CheckFrame(i);
        Buffer<16> many[7];
        for(int i=0;i<7;++i) { Check(NativeAlignedStorage::Aligned16(many[i].data),"array stride loses alignment"); NativeWrite(many[i].data); }
        MixedFrame* heap=new MixedFrame;
        const bool aligned=NativeAlignedStorage::Aligned16(heap->hit.data);
        if(aligned) NativeWrite(heap->hit.data);
        const bool valid=aligned && NativeRead(heap->hit.data)==10;
        delete heap;
        Check(valid,"heap wrapper loses native vector alignment");
        std::puts("PASS: actual SSE aligned load/store on mixed stack frames, nested buffers and arrays; eight-byte-offset and null output rejected");
    }
    catch(const std::exception& e) { std::puts(e.what()); return 1; }
    return 0;
}
