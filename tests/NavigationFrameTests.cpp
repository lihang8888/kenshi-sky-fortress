// SPDX-License-Identifier: GPL-3.0-or-later
#define WIN32_LEAN_AND_MEAN
#include "NavigationFrame.h"
#include "fixtures/NavigationNative0062.h"
#include <vector>
#include <cstdio>
#include <cstring>
#include <stdexcept>
using namespace NavigationFrame;
static void Check(bool v,const char* message) { if(!v) throw std::runtime_error(message); }
static void ReleaseTest(void* p) { InterlockedDecrement(static_cast<volatile LONG*>(p)); }
static unsigned int randomState=846217;
static unsigned int Random() { randomState=randomState*1664525+1013904223;return randomState; }
int main()
{
    try
    {
        // Wrap the actual native inline fragment with only RSI preservation
        // and a RET. All its original internal branches/bytes are unchanged.
        std::vector<unsigned char> bytes;bytes.push_back(0x56);bytes.push_back(0x48);bytes.push_back(0x89);bytes.push_back(0xCE);
        bytes.insert(bytes.end(),NativeReadAcquire,NativeReadAcquire+sizeof(NativeReadAcquire));bytes.push_back(0x5E);bytes.push_back(0xC3);
        void* executable=VirtualAlloc(NULL,bytes.size(),MEM_COMMIT|MEM_RESERVE,PAGE_EXECUTE_READWRITE);
        Check(executable!=NULL,"native fragment allocation");std::memcpy(executable,&bytes[0],bytes.size());FlushInstructionCache(GetCurrentProcess(),executable,bytes.size());
        typedef bool (*NativeTry)(volatile LONG*);NativeTry native=reinterpret_cast<NativeTry>(executable);
        for(unsigned int i=0;i<200000;++i)
        {
            const unsigned int bits=i<8192?i:Random();volatile LONG original=static_cast<LONG>(bits),port=original;
            const bool a=native(&original),b=TryRead(&port);
            Check(a==b && original==port,"try-read differs from actual native code");
        }
        VirtualFree(executable,0,MEM_RELEASE);
        volatile LONG state=0;
        { Read first(const_cast<LONG*>(&state),ReleaseTest);Check(first.locked() && state==1,"first reader");
          { Read second(const_cast<LONG*>(&state),ReleaseTest);Check(second.locked() && state==2,"nested nonblocking reader"); }
          Check(state==1,"nested release"); }
        Check(state==0,"scope releases native lock");
        state=static_cast<LONG>(0x80000000U);{ Read blocked(const_cast<LONG*>(&state),ReleaseTest);Check(!blocked.locked(),"writer must defer"); }
        Check(static_cast<unsigned int>(state)==0x80000000U,"failed scope does not unlock writer");
        for(int i=0;i<10000;++i)
        {
            Frame f;f.world=reinterpret_cast<void*>(1);f.shiftSource=reinterpret_cast<void*>(2);f.filter=reinterpret_cast<void*>(3);
            // Include nonzero Y shifts and cancellation at million-unit origins.
            const Vector origin((static_cast<int>(Random()%2000000)-1000000)*1.0,static_cast<int>(Random()%1000),
                (static_cast<int>(Random()%2000000)-1000000)*1.0);
            f.shift=Vector(static_cast<float>(-origin.x*0.1),static_cast<float>(-origin.y*0.1),static_cast<float>(-origin.z*0.1));
            const Vector point=origin+Vector(12.5,80.25,-27.5);const Vector round=f.worldPoint(f.native(point));
            const Vector error=round-point;Check(error.dot(error)<0.02,"public world shift roundtrip");
            Frame changed=f;Check(f.same(changed),"identical captured frame");
            changed.shift.x+=1;Check(!f.same(changed),"shift invalidates frame");
            changed=f;changed.world=reinterpret_cast<void*>(4);Check(!f.same(changed),"world replacement invalidates keys");
            changed=f;changed.filter=NULL;Check(!f.same(changed),"missing edge filter rejects proof");
            changed=f;changed.shiftSource=reinterpret_cast<void*>(4);Check(!f.same(changed),"shift storage replacement");
        }
        std::puts("NavigationFrameTests passed: 200000 actual native lock comparisons; scope ownership/writer deferral; 10000 shifted coordinate/frame lifetimes.");return 0;
    }
    catch(const std::exception& e) { std::fprintf(stderr,"FAIL: %s\n",e.what());return 1; }
}
