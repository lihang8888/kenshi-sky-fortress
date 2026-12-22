// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <Windows.h>
#include <kenshi/Havok.h>
#include "DeckProbe.h"
#include "NativeReference.h"
#include "NativeAlignedStorage.h"
#include "DeckRigid.h"
#include "NativeRigidApi.h"
#include <stdexcept>
#include <cstring>

// Synchronous, private Havok world on the existing navigation generation worker.
// Never call Kenshi's setupHavok(): it starts threads and changes global state.
namespace NativeDeckProbe
{
    using MovementControls::Vector;
    using TransientSeeds::Point4;
    using NativeAlignedStorage::Buffer;
    template<class T> T& At(void* p,size_t offset) { return *reinterpret_cast<T*>(static_cast<unsigned char*>(p)+offset); }
    inline Point4 Point(const Vector& p) { Point4 out={{static_cast<float>(p.x),static_cast<float>(p.y),static_cast<float>(p.z),0}}; return out; }
    inline Vector Value(const Point4& p) { return Vector(p.values[0],p.values[1],p.values[2]); }
    struct Address { unsigned int rva,length,hash; };
    struct ReferenceAccess
    {
        void* object;
        explicit ReferenceAccess(void* p) : object(p) {}
        volatile LONG* header() const { return reinterpret_cast<volatile LONG*>(static_cast<unsigned char*>(object)+8); }
        unsigned int load() const { return static_cast<unsigned int>(InterlockedCompareExchange(header(),0,0)); }
        unsigned int compareExchange(unsigned int next,unsigned int expected) const
        { return static_cast<unsigned int>(InterlockedCompareExchange(header(),static_cast<LONG>(next),static_cast<LONG>(expected))); }
        void deleteReferenced() const
        { reinterpret_cast<void(*)(void*)>((*reinterpret_cast<void***>(object))[3])(object); }
    };
    // Defined from the checked local executable; verifier also checks call-site
    // links and TLS operand. A mismatch disables this entire experiment.
    #include "NativeDeckSignatures.inc"
    struct Api
    {
        intptr_t base;
        explicit Api(intptr_t b) : base(b) {}
        template<class F> F fn(unsigned int rva) const { return reinterpret_cast<F>(base+rva); }
        hkMemoryAllocator& allocator() const
        {
            const DWORD slot=*reinterpret_cast<const DWORD*>(base+0x21369C8);
            void* router=TlsGetValue(slot);
            if(!router) throw std::runtime_error("private Havok memory router unavailable on navigation worker");
            hkMemoryAllocator* heap=At<hkMemoryAllocator*>(router,0x58);
            if(!heap) throw std::runtime_error("private Havok native heap unavailable");
            return *heap;
        }
        void destroy(void* p,unsigned int freeMemory=1) const
        {
            if(p) reinterpret_cast<void(*)(void*,unsigned int)>((*reinterpret_cast<void***>(p))[0])(p,freeMemory);
        }
        void* construct(unsigned int rva,int bytes) const
        {
            hkMemoryAllocator& heap=allocator(); void* p=heap.blockAlloc(bytes);
            if(!p) throw std::bad_alloc();
            if(!NativeAlignedStorage::Aligned16(p)) { heap.blockFree(p,bytes); throw std::runtime_error("native object allocation alignment rejected"); }
            try { fn<void*(*)(void*)>(rva)(p); }
            catch(...) { heap.blockFree(p,bytes); throw; }
            return p;
        }
    };
    // These stack query structures mirror instructions in getClosestPoint and
    // findPath, with compile-time offset/stride checks rather than SDK guesses.
    struct __declspec(align(16)) SpatialQuery
    {
        int flags,mask; void* userdata; void* filter; void* cost; void* extra; void* padding;
        Point4 point,extent; void* tail; void* tailPadding;
        SpatialQuery() { std::memset(this,0,sizeof(*this)); mask=-1; }
    };
    struct PathPoint { Point4 position; unsigned char metadata[32]; };
    template<class T> struct Array { T* data; int count,capacity; };
    struct __declspec(align(16)) PathOutput
    {
        void* vtable; unsigned int referenced,padding;
        Array<unsigned int> edges;
        Array<PathPoint> points;
        unsigned int iterations; int goal; float cost; unsigned char status,tail[3];
        explicit PathOutput(intptr_t base)
        {
            std::memset(this,0,sizeof(*this)); vtable=reinterpret_cast<void*>(base+0x16B81B8);
            referenced=0xFFFF0001; edges.capacity=points.capacity=static_cast<int>(0x80000000U); goal=-1;
        }
    };
    static_assert(sizeof(SpatialQuery)==0x60 && offsetof(SpatialQuery,point)==0x30 && offsetof(SpatialQuery,extent)==0x40,"native spatial query layout");
    static_assert(sizeof(PathPoint)==0x30 && sizeof(PathOutput)==0x40 && offsetof(PathOutput,status)==0x3C,"native path output layout");
    struct NativeInput
    {
        const Api& api; Buffer<0xD0> storage; bool constructed;
        NativeInput(const Api& a,int goals) : api(a),constructed(false)
        { api.fn<void*(*)(void*,int)>(0xCE4360)(storage.data,goals); constructed=true; }
        ~NativeInput() { if(constructed) api.destroy(storage.data,0); }
    };
    struct NativeOutput
    {
        const Api& api; PathOutput output;
        explicit NativeOutput(const Api& a) : api(a),output(a.base) {}
        ~NativeOutput() { api.destroy(&output,0); }
    };
    static_assert(__alignof(NativeInput)==16 && __alignof(NativeOutput)==16 && __alignof(SpatialQuery)==16,
        "native input, output and query wrapper alignment");
    class World
    {
        const Api& api;
        void* world; void* instance; void* mediator; void* source;
        void* arrays[3]; int counts[3];
        bool loaded;
        World(const World&);
        World& operator=(const World&);
    public:
        explicit World(const Api& a) : api(a),world(NULL),instance(NULL),mediator(NULL),source(NULL),loaded(false)
        { std::memset(arrays,0,sizeof(arrays)); std::memset(counts,0,sizeof(counts)); }
        void* nativeWorld() const { return world; }
        const void* sourceMesh() const { return sourceReady()?source:NULL; }
        bool sourceReady() const
        {
            MEMORY_BASIC_INFORMATION memory;
            if(!source || !VirtualQuery(source,&memory,sizeof(memory)) || memory.State!=MEM_COMMIT ||
                (memory.Protect&(PAGE_GUARD|PAGE_NOACCESS)) ||
                reinterpret_cast<size_t>(memory.BaseAddress)+memory.RegionSize<reinterpret_cast<size_t>(source)+0x40) return false;
            if((At<unsigned int>(source,8)&0xFFFFU)==0) return false;
            for(int i=0;i<3;++i)
                if(!arrays[i] || counts[i]<=0 || At<void*>(source,0x10+i*0x10)!=arrays[i] || At<int>(source,0x18+i*0x10)!=counts[i]) return false;
            return true;
        }
        unsigned int sourceReferences() const { return sourceReady()?(At<unsigned int>(source,8)&0xFFFFU):0; }
        ~World()
        {
            if(loaded) api.fn<void(*)(void*,void*,void*)>(0xCEE9B0)(world,instance,NULL);
            api.destroy(world); api.destroy(instance); api.destroy(mediator);
        }
        void create(void* mesh,const Vector& origin)
        {
            source=mesh;
            for(int i=0;i<3;++i) { arrays[i]=At<void*>(mesh,0x10+i*0x10); counts[i]=At<int>(mesh,0x18+i*0x10); }
            if(!sourceReady()) throw std::runtime_error("private source mesh missing before world creation");
            Buffer<0x1E0> info;
            api.fn<void*(*)(void*)>(0xCEEF90)(info.data);
            // Native default is Z-up; Kenshi overrides to Y-up.
            At<Point4>(info.data,0)=Point(Vector(0,1,0));
            hkMemoryAllocator& heap=api.allocator(); void* allocation=heap.blockAlloc(0x2B0);
            if(!allocation) throw std::bad_alloc();
            if(!NativeAlignedStorage::Aligned16(allocation))
            {
                heap.blockFree(allocation,0x2B0); api.destroy(info.data+0x130,0); api.destroy(info.data+0x60,0);
                throw std::runtime_error("private world allocation alignment rejected");
            }
            try { api.fn<void*(*)(void*,const void*)>(0xCEF040)(allocation,info.data); world=allocation; }
            catch(...) { heap.blockFree(allocation,0x2B0); api.destroy(info.data+0x130,0); api.destroy(info.data+0x60,0); throw; }
            api.destroy(info.data+0x130,0); api.destroy(info.data+0x60,0);
            mediator=api.fn<void*(*)(void*,int)>(0xCF3550)(mesh,0);
            if(!mediator) throw std::runtime_error("private native mesh mediator allocation failed");
            instance=api.construct(0xD0AC50,0x1C0);
            api.fn<void(*)(void*,void*,unsigned int)>(0xD09EB0)(instance,mesh,0x7F000001U);
            transform(origin);
            load();
        }
        void transform(const Vector& worldOrigin)
        {
            if(loaded) throw std::runtime_error("private instance transform requires unloaded private broadphase");
            if(!worldOrigin.finite()) throw std::runtime_error("invalid private instance origin");
            // Native instance constructor installs an identity basis. Only its
            // translation changes; the same object/mesh are kept throughout.
            At<Point4>(instance,0xA0)=Point(worldOrigin*0.1);
        }
        void load()
        {
            api.fn<void(*)(void*,void*,void*,void*)>(0xCEE8F0)(world,instance,mediator,NULL);
            loaded=true;
            const int runtime=At<int>(instance,0x1A4);
            if(runtime<0 || runtime>=1023) throw std::runtime_error("private runtime section index rejected");
        }
        void move(const Vector& origin)
        {
            api.fn<void(*)(void*,void*,void*)>(0xCEE9B0)(world,instance,NULL); loaded=false;
            transform(origin); load();
        }
        int runtimeIndex() const { return instance?At<int>(instance,0x1A4):-1; }
        Vector origin() const { return Value(At<Point4>(instance,0xA0))*10.0; }
        void capturePose(Buffer<64>& out) const
        { if(!loaded || !instance) throw std::runtime_error("private pose capture requires loaded instance");std::memcpy(out.data,static_cast<unsigned char*>(instance)+0x70,64); }
        void setPose(const Buffer<64>& pose)
        {
            if(!NativeRigidApi::ready || !loaded || !sourceReady()) throw std::runtime_error("private rigid transform prerequisite failed");
            const int index=runtimeIndex();api.allocator();
            api.fn<void(*)(void*,void*,const void*)>(0xD0E6B0)(At<void*>(world,0x20),instance,pose.data);
            if(runtimeIndex()!=index) throw std::runtime_error("private rigid transform changed section identity");
            // Readback verifies the loaded instance, not merely the submitted buffer.
            const float* actual=reinterpret_cast<const float*>(static_cast<unsigned char*>(instance)+0x70);
            const float* expected=reinterpret_cast<const float*>(pose.data);
            for(int i=0;i<16;++i) if(!_finite(actual[i]) || fabs(actual[i]-expected[i])>0.0001f)
                throw std::runtime_error("private rigid transform readback failed");
        }
        void rigid(const DeckRigid::Transform& transform)
        {
            Buffer<64> pose;capturePose(pose);
            for(int i=0;i<3;++i) transform.raw(pose.data+i*16,false);
            transform.raw(pose.data+48,true,0.1);
            setPose(pose);
        }
        void translate(const Vector& delta)
        {
            if(!loaded || !sourceReady() || !delta.finite()) throw std::runtime_error("live private world shift prerequisite failed");
            api.allocator(); // A collection/broadphase update may use native TLS allocation.
            const int key=runtimeIndex();
            Buffer<16> shift; At<Point4>(shift.data,0)=Point(delta*0.1);
            // hkaiWorld::shiftWorldSpace, called by Kenshi NavMesh::shiftWorld.
            // Updates transforms, section bounds and spatial mediators in place;
            // does not unload sections or assign new packed face keys.
            api.fn<void(*)(void*,const void*)>(0xCEEB40)(world,shift.data);
            if(runtimeIndex()!=key) throw std::runtime_error("live private shift changed section identity");
        }
        unsigned int closest(const Vector& point,Vector& output,const Vector& worldHalfExtent) const
        {
            // Detect a broken producer/consumer lifetime before entering Havok.
            // This check supplements ownership; it does not retain the mesh.
            if(!sourceReady()) throw std::runtime_error("private source mesh lifetime/arrays rejected before query");
            SpatialQuery query; query.point=Point(point*0.1); query.extent=Point(worldHalfExtent*0.1);
            void* q=api.fn<void*(*)(void*)>(0xCEED20)(world);
            if(!q) throw std::runtime_error("private world spatial mediator unavailable");
            Buffer<16> hit;
            if(!NativeAlignedStorage::Aligned16(&query) || !NativeAlignedStorage::Aligned16(hit.data))
                throw std::runtime_error("private spatial query vector alignment rejected");
            const unsigned int key=reinterpret_cast<unsigned int(*)(const void*,const SpatialQuery*,Point4*)>((*reinterpret_cast<void***>(q))[4])
                (q,&query,reinterpret_cast<Point4*>(hit.data));
            if(key!=~0U)
            {
                if((key>>22)!=static_cast<unsigned int>(At<int>(instance,0x1A4)))
                    throw std::runtime_error("spatial query returned a foreign section key");
                output=Value(At<Point4>(hit.data,0))*10.0;
            }
            return key;
        }
        unsigned int closest(const Vector& point,Vector& output) const
        {
            return closest(point,output,Vector(2.0,2.0,2.0));
        }
        DeckProbe::Route path(const std::vector<Vector>& samples,int start,int goal) const
        {
            DeckProbe::Route route; route.start=start; route.goal=goal;
            Vector a,b; route.startKey=closest(samples[start],a); route.goalKey=closest(samples[goal],b);
            if(route.startKey==~0U || route.goalKey==~0U) { route.failure="endpoint-not-found"; return route; }
            NativeInput input(api,1); NativeOutput output(api);
            void* raw=input.storage.data;
            At<Point4>(raw,0x10)=Point(a*0.1);
            *At<Point4*>(raw,0x20)=Point(b*0.1);
            At<unsigned int>(raw,0x30)=route.startKey;
            *At<unsigned int*>(raw,0x38)=route.goalKey;
            At<int>(raw,0x48)=10000;
            At<float>(raw,0x4C)=0.1f; // One game unit of character radius.
            At<Point4>(raw,0x60)=Point(Vector(0,1,0));
            // Unlike Kenshi's corridor-only wrapper, this experiment consumes
            // actual path points. Preserve native smoothing flags and request
            // point output; clearing this byte yields status=1 with zero points.
            At<unsigned char>(raw,DeckProbe::PATH_POINT_FLAGS_OFFSET)|=DeckProbe::PATH_POINTS_ENABLED;
            route.pointFlags=At<unsigned char>(raw,DeckProbe::PATH_POINT_FLAGS_OFFSET);
            At<unsigned char>(raw,0x82)=3; At<unsigned char>(raw,0x83)=0;
            api.fn<void(*)(const void*,const void*,void*)>(0xCE56D0)(At<void*>(world,0x20),raw,&output.output);
            route.status=output.output.status;
            route.corridorEdges=output.output.edges.count;
            const Array<PathPoint>& points=output.output.points;
            if(points.count<0 || points.count>4096 || points.count>(points.capacity&0x3FFFFFFF) || (points.count && !points.data))
                throw std::runtime_error("native private path output count rejected");
            for(int i=0;i<points.count;++i) route.points.push_back(Value(points.data[i].position)*10.0);
            route.valid=DeckProbe::ValidateRoute(route,samples[start],samples[goal]);
            if(!route.valid) route.failure=route.status!=1?"native-status":(route.points.empty()?"no-path-points":"path-endpoints-or-coordinates");
            return route;
        }
    };
    inline bool Paths(World& world,const std::vector<Vector>& samples,std::vector<DeckProbe::Route>& routes,size_t& hits)
    {
        hits=0;
        for(size_t i=0;i<samples.size();++i) { Vector hit; if(world.closest(samples[i],hit)!=~0U) ++hits; }
        if(samples.size()<2) return false;
        // Includes ramp/flat transitions in the observed platform fixture and
        // both directions; not just two points inside the large flat face.
        routes.push_back(world.path(samples,0,static_cast<int>(samples.size()-1)));
        routes.push_back(world.path(samples,static_cast<int>(samples.size()-1),0));
        routes.push_back(world.path(samples,1,static_cast<int>(samples.size()-1)));
        bool valid=hits==samples.size();
        for(size_t i=0;i<routes.size();++i) valid=valid && routes[i].valid;
        return valid;
    }
    inline void Run(const Api& api,void* nativeMesh,const Vector& origin,const IndependentDeck::Mesh& mesh,
        const std::vector<Vector>& samples,DeckProbe::Result& result)
    {
        result=DeckProbe::Result(); result.requested=true;
        try
        {
            result.phase="private-world"; World world(api); world.create(nativeMesh,origin);
            result.phase="native-paths"; result.staticAttempted=true;
            result.staticPaths=Paths(world,samples,result.before,result.staticHits);
            if(!result.staticPaths) throw std::runtime_error("private native path query or endpoint/clearance verification failed");
            result.phase="instance-translation"; result.translationAttempted=true; result.shift=DeckProbe::DisjointShift(mesh);
            world.move(origin+result.shift);
            std::vector<Vector> translated;
            for(size_t i=0;i<samples.size();++i) translated.push_back(samples[i]+result.shift);
            result.translatedQueries=Paths(world,translated,result.after,result.translatedHits);
            for(size_t i=0;i<samples.size();++i) { Vector hit; if(world.closest(samples[i],hit)!=~0U) ++result.oldPositionHits; }
            result.translatedQueries=result.translatedQueries && result.oldPositionHits==0 && result.before.size()==result.after.size();
            for(size_t i=0;i<result.before.size() && i<result.after.size();++i)
                result.translatedQueries=result.translatedQueries && DeckProbe::TranslatedRoute(result.before[i],result.after[i],result.shift);
            if(!result.translatedQueries) throw std::runtime_error("translated private instance query or old-position exclusion failed");
            result.phase="instance-restoration"; result.restorationAttempted=true; world.move(origin);
            result.restoredQueries=Paths(world,samples,result.restored,result.restoredHits);
            if(!result.restoredQueries) throw std::runtime_error("restored private instance query failed");
            result.phase="character-routing-required";
            // Do not substitute fixed transport for live character integration.
            // Actual async path routing and moving collision are not enabled.
        }
        catch(const std::exception& e) { result.error=e.what(); }
    }
}
