// SPDX-License-Identifier: GPL-3.0-or-later
#define WIN32_LEAN_AND_MEAN
#include <Windows.h>
#include "SceneCoordinates.h"
#include "NativeSceneOriginEvidence.inc"
#include <cstdio>
#include <limits>
using MovementControls::Vector;
static void Check(bool ok,const char* why) { if(!ok) throw std::runtime_error(why); }
static bool Near(const Vector& a,const Vector& b,double e=1e-6) { const Vector d=a-b;return d.dot(d)<e*e; }
static int NativeFault(EXCEPTION_POINTERS* fault)
{
    std::printf("Scene coordinate test fault code=%lX rip=%llX rcx=%llX rdx=%llX r8=%llX address=%llX\n",
        fault->ExceptionRecord->ExceptionCode,fault->ContextRecord->Rip,fault->ContextRecord->Rcx,
        fault->ContextRecord->Rdx,fault->ContextRecord->R8,fault->ExceptionRecord->ExceptionInformation[1]);
    std::printf("test module base=%p\n",GetModuleHandleW(NULL));std::fflush(stdout);return EXCEPTION_EXECUTE_HANDLER;
}
static void* NativeCall(void* code,void* manager,void* out)
{
    __try { return reinterpret_cast<void*(*)(void*,void*)>(code)(manager,out); }
    __except(NativeFault(GetExceptionInformation())) { return NULL; }
}
struct NativeGetter
{
    void* memory;
    NativeGetter():memory(NULL)
    {
        HANDLE file=CreateFileW(L"E:\\steam\\steamapps\\common\\Kenshi\\OgreMain_x64.dll",GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,NULL);
        Check(file!=INVALID_HANDLE_VALUE,"installed Ogre unavailable for origin ABI test");
        unsigned char code[ORIGIN_BYTES];DWORD got=0;LARGE_INTEGER offset;offset.QuadPart=ORIGIN_FILE_OFFSET;
        const bool read=SetFilePointerEx(file,offset,NULL,FILE_BEGIN)!=0 && ReadFile(file,code,sizeof(code),&got,NULL)!=0 && got==sizeof(code);
        CloseHandle(file);Check(read,"native origin leaf read incomplete");
        unsigned int hash=2166136261U;for(size_t i=0;i<sizeof(code);++i) hash=(hash^code[i])*16777619U;
        Check(hash==ORIGIN_HASH,"native origin leaf contract changed");
        memory=VirtualAlloc(NULL,4096,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE);Check(memory!=NULL,"origin ABI executable allocation failed");
        std::memcpy(memory,code,sizeof(code));
        // This one RIP-relative read is the audited float sign bit, not a
        // function/global object. Keep the relocated constant on the same page.
        const unsigned int sign=0x80000000U;std::memcpy(static_cast<char*>(memory)+512,&sign,4);
        const int displacement=512-ORIGIN_RIP_NEXT;
        std::memcpy(static_cast<char*>(memory)+ORIGIN_RIP_DISPLACEMENT,&displacement,4);
        DWORD old=0;
        if(!VirtualProtect(memory,4096,PAGE_EXECUTE_READ,&old) || !FlushInstructionCache(GetCurrentProcess(),memory,4096))
        { VirtualFree(memory,0,MEM_RELEASE);memory=NULL;throw std::runtime_error("origin ABI executable protection failed"); }
    }
    ~NativeGetter() { if(memory) VirtualFree(memory,0,MEM_RELEASE); }
    void run(void* manager,void* out) { Check(NativeCall(memory,manager,out)==out,"origin getter hidden return ABI differs"); }
private:NativeGetter(const NativeGetter&);NativeGetter& operator=(const NativeGetter&);
};
static void ActualNativeGetter()
{
    NativeGetter getter;
    for(unsigned int repeat=0;repeat<2500;++repeat) for(unsigned char lane=0;lane<4;++lane)
    {
        unsigned char manager[0x600],node[0x90],beforeManager[0x600],beforeNode[0x90];float positions[12],beforePositions[12],out[5];
        std::memset(manager,0xA5,sizeof(manager));std::memset(node,0xA5,sizeof(node));
        for(int i=0;i<12;++i) positions[i]=static_cast<float>(i*713-32000+repeat);
        void* np=node;void* pp=positions;std::memcpy(manager+0x5F0,&np,8);std::memcpy(node+0x50,&pp,8);node[0x38]=lane;
        std::memcpy(beforeManager,manager,sizeof(manager));std::memcpy(beforeNode,node,sizeof(node));std::memcpy(beforePositions,positions,sizeof(positions));
        out[0]=12345;out[4]=-12345;
        getter.run(manager,out+1);
        Check(out[1]==-positions[lane] && out[2]==-positions[4+lane] && out[3]==-positions[8+lane],"actual native origin sign/lane disagrees with scene model");
        Check(out[0]==12345 && out[4]==-12345,"native origin getter exceeded12-byte result");
        Check(!std::memcmp(manager,beforeManager,sizeof(manager)) && !std::memcmp(node,beforeNode,sizeof(node)) && !std::memcmp(positions,beforePositions,sizeof(positions)),"origin getter mutated scene state");
    }
}

static Vector FloatPoint(const Vector& p) { return Vector(static_cast<float>(p.x),static_cast<float>(p.y),static_cast<float>(p.z)); }
static void RootScenario(const Vector& origin,double angle,double parentYaw,const Vector& scale)
{
    const Vector pivot(-30554.6,1781.01,13810.5),after=pivot+Vector(0.2,0.1,0.3);
    const DeckRigid::Transform world(pivot,after,angle),parent(Vector(),Vector(12,4,-17)-origin,parentYaw);
    const Vector before=pivot+Vector(-17,47.46,9),derived=before-origin;
    const DeckRigid::Transform renderer=SceneCoordinates::RendererMotion(world,origin);
    const Vector wanted=renderer.point(derived);
    const Vector unscaled=parent.inverse().point(wanted);
    const Vector local=FloatPoint(Vector(unscaled.x/scale.x,unscaled.y/scale.y,unscaled.z/scale.z));
    const Vector result=parent.point(Vector(local.x*scale.x,local.y*scale.y,local.z*scale.z))+origin;
    Check(Near(result,world.point(before),0.012),"root model/physical position diverged after yaw/parent conversion");
    Check(Near(renderer.inverse().point(wanted),derived),"root inverse did not recover renderer point");
    const Vector unscaledBefore=parent.inverse().point(derived);
    const Vector oldLocal(unscaledBefore.x/scale.x,unscaledBefore.y/scale.y,unscaledBefore.z/scale.z);
    Check(Near(parent.point(Vector(oldLocal.x*scale.x,oldLocal.y*scale.y,oldLocal.z*scale.z))+origin,before),"saved local rollback changed world pose");
}
static void ContinuousVoyage()
{
    Vector pivot(-30554.6,1781.01,13810.5),person=pivot+Vector(-22,47.46,9),origin(-30685.1,0,13953.9);
    Vector render=person-origin;
    for(int i=0;i<12000;++i)
    {
        if(i%240==0) { const Vector nextOrigin=pivot+Vector(50,0,-30);render=render+origin-nextOrigin;origin=nextOrigin; }
        const Vector next=pivot+Vector(0.1,0.002,0.2);const double yaw=(i%400<200?1:-1)*0.00018;
        const DeckRigid::Transform step(pivot,next,yaw);
        render=FloatPoint(SceneCoordinates::RendererMotion(step,origin).point(render));person=step.point(person);pivot=next;
        Check(Near(render+origin,person,0.05),"long-flight renderer/physical passenger drift");
    }
}
static int Run()
{
    try
    {
        ActualNativeGetter();
        const Vector origins[]={Vector(),Vector(-30685.1,0,13953.9),Vector(70000,1200,-90000),Vector(1000000,-5000,-2000000)};
        const Vector scales[]={Vector(1,1,1),Vector(-2,1.2,0.7)};
        for(int o=0;o<4;++o) for(int a=0;a<32;++a) for(int p=0;p<8;++p) for(int sc=0;sc<2;++sc)
            RootScenario(origins[o],(a-16)*0.08,p*0.2,scales[sc]);
        ContinuousVoyage();
        const Vector origin(-30685.1,0,13953.9),pivot(-30554.6,1781.01,13810.5);
        const DeckRigid::Transform old(pivot,pivot,0.02);
        Check(!Near(old.point(pivot-origin)+origin,pivot,500),"real-origin old-code regression not reproduced");
        Check(SceneCoordinates::SameOrigin(origin,origin) && !SceneCoordinates::SameOrigin(origin,origin+Vector(0,0.001,0)),"changed renderer frame accepted");
        const Vector bad(std::numeric_limits<double>::quiet_NaN(),0,0);bool rejected=false;
        try { SceneCoordinates::RendererMotion(old,bad); } catch(const std::exception&) { rejected=true; }
        Check(rejected && !SceneCoordinates::SameOrigin(bad,bad),"invalid renderer frame accepted");
        std::puts("PASS FlightSceneCoordinates:2048 root/parent scale-yaw-origin cases;12000 consecutive flight steps with renderer rebases;real-location old-code error reproduced;10000 actual Ogre getter executions offline");return 0;
    }
    catch(const std::exception& e) { std::printf("FAIL FlightSceneCoordinates: %s\n",e.what());return 1; }
}
int main() { __try { return Run(); } __except(NativeFault(GetExceptionInformation())) { return 1; } }
