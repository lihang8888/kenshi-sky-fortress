// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "VehicleCollision.h"
#include "NativePlatformMotion.h"
#include <map>
// Tiny ABI adapters, not a bundled PhysX SDK. See pinned SDK research and
// Steam1.0.65 boxTrace's actual NxScene call at9B63B3 (slot3B8).
namespace NativeVehicleCollision
{
    using MovementControls::Vector;
    struct Point { float x,y,z; };
    struct Box { Point center,half;float rotation[9]; };
    struct Hit { float t;void* shape;void* sweptShape;void* data;unsigned int internalFace,face;Point point,normal; };
    typedef char BoxSize[(sizeof(Box)==60)?1:-1];
    typedef char HitSize[(sizeof(Hit)==64)?1:-1];
    static bool ready=false,terrainReady=false;
    static volatile LONG physicalEpoch=0;
    static volatile LONG proxyEpoch=0;
    inline void Invalidate() { InterlockedIncrement(&physicalEpoch); }
    inline void InvalidateProxies() { InterlockedIncrement(&proxyEpoch); }
    inline Point Value(const Vector& v) { Point p={static_cast<float>(v.x),static_cast<float>(v.y),static_cast<float>(v.z)};return p; }
    inline void Method(void* object,unsigned int slot)
    {
        if(!object) throw std::runtime_error("collision query object unavailable");
        struct Verified { void* table;unsigned int slot; };
        static Verified verified[32];static unsigned int count=0;
        void** table=*reinterpret_cast<void***>(object);
        for(unsigned int i=0;i<count;++i) if(verified[i].table==table && verified[i].slot==slot) return;
        HMODULE found=NULL,core=GetModuleHandleW(L"PhysXCore64.dll");
        void* address=table[slot/8];
        if(!core || !GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
            reinterpret_cast<LPCWSTR>(address),&found) || found!=core)
            throw std::runtime_error("collision query ABI module mismatch");
        // Only vtable identities, never scene/shape instance pointers, survive.
        if(count<32) { verified[count].table=table;verified[count].slot=slot;++count; }
    }
    inline Box Value(const VehicleCollision::Box& source)
    {
        if(!VehicleCollision::Valid(source)) throw std::runtime_error("collision envelope invalid or too large");
        Box box;box.center=Value(source.center);box.half=Value(source.half);
        const float c=static_cast<float>(std::cos(source.yaw)),s=static_cast<float>(std::sin(source.yaw));
        std::memset(box.rotation,0,sizeof(box.rotation));
        box.rotation[0]=c;box.rotation[2]=s;box.rotation[4]=1;box.rotation[6]=-s;box.rotation[8]=c;
        return box;
    }
    inline bool Own(void* actor,const NativePlatformMotion::Snapshot& own)
    { return own.containsActor(actor); }
    struct Candidates
    {
        std::vector<void*> shapes;unsigned int count;
        Candidates():count(0) { shapes.reserve(64); }
        void add(void* shape)
        { for(unsigned int i=0;i<count;++i) if(shapes[i]==shape) return;if(count<VehicleCollision::HIT_MAX_LIMIT) { shapes.push_back(shape);count=static_cast<unsigned int>(shapes.size()); } }
    };
    inline bool Trigger(void* shape)
    {
        Method(shape,0x30);void** table=*reinterpret_cast<void***>(shape);
        const unsigned int flags[4]={1,2,4,0x10};
        for(int i=0;i<4;++i) if(reinterpret_cast<bool(*)(void*,unsigned int)>(table[6])(shape,flags[i])) return true;
        return false;
    }
    // Kenshi loose world items (ItemEntityCallback) occupy collision groups 28..31 (0x1C + floor).
    static const unsigned int SOLID_GROUPS_MASK = 0x0FFFFFFFU;
    inline bool LooseItem(void* shape)
    {
        Method(shape,0x18);
        return reinterpret_cast<unsigned short(*)(void*)>((*reinterpret_cast<void***>(shape))[0x18/8])(shape) >= 28;
    }
    inline bool Classify(VehicleCollision::Hits& result,void* shape,double fraction,const NativePlatformMotion::Snapshot& own)
    {
        if(!shape) { result.incomplete=true;return false; }
        if(own.containsShape(shape)) { result.add(true,false,fraction);return false; }
        Method(shape,8);Method(shape,0x30);
        void** table=*reinterpret_cast<void***>(shape);
        void* actor=reinterpret_cast<void*(*)(void*)>(table[1])(shape);
        if(Own(actor,own)) { result.add(true,false,fraction);return false; }
        const bool nonBlocking=Trigger(shape) || LooseItem(shape);
        result.add(false,nonBlocking,fraction);return !nonBlocking;
    }

    inline void* Scene(PhysicsInterface* physics,unsigned int method)
    {
        if(!ready || !physics || !physics->queuesAreClearMT()) throw std::runtime_error("collision query not ready");
        void* scene=NativeDeckProbe::At<void*>(physics,0xE8);Method(scene,method);return scene;
    }
    inline unsigned int DynamicHitCapacity(const NativePlatformMotion::Snapshot& own)
    {
        unsigned int cap=(std::max)(VehicleCollision::HIT_LIMIT,static_cast<unsigned int>(own.actors.size()*4));
        if(cap>VehicleCollision::HIT_MAX_LIMIT) cap=VehicleCollision::HIT_MAX_LIMIT;
        return cap;
    }
    // All static hits, never nearest-only: the nearest hit can be our own hull.
    // A full fixed buffer is incomplete and blocks motion even if all entries
    // observed so far are self/trigger. No collider flags are ever modified.
    inline VehicleCollision::Hits Sweep(PhysicsInterface* physics,const VehicleCollision::Box& envelope,
        const Vector& motion,const NativePlatformMotion::Snapshot& own,Candidates* candidates=NULL)
    {
        VehicleCollision::Hits result;if(!motion.finite()) { result.incomplete=true;return result; }
        if(motion.dot(motion)<1e-10) return result;
        Box box=Value(envelope);Point delta=Value(motion);
        static std::vector<Hit> hits;
        void* scene=Scene(physics,0x3B8);
        typedef unsigned int (*Call)(void*,const Box&,const Point&,unsigned int,void*,unsigned int,Hit*,void*,unsigned int,const void*);
        unsigned int cap=DynamicHitCapacity(own);
        unsigned int n=0;
        for(;;)
        {
            if(hits.size()<cap) hits.resize(cap);
            n=reinterpret_cast<Call>((*reinterpret_cast<void***>(scene))[0x3B8/8])(
                scene,box,delta,9,NULL,cap,&hits[0],NULL,SOLID_GROUPS_MASK,NULL);
            if(n<cap || cap>=VehicleCollision::HIT_MAX_LIMIT) break;
            cap=(std::min)(VehicleCollision::HIT_MAX_LIMIT,cap*2);
        }
        result.complete(n,cap);
        for(unsigned int i=0;i<(std::min)(n,cap);++i) if(Classify(result,hits[i].shape,hits[i].t,own) && candidates) candidates->add(hits[i].shape);
        return result;
    }
    // Use the same NxScene::overlapOBBShapes entry, static mask and lock
    // as Overlap. accurateCollision=false tests the shape AABBs only.
    struct BoundsQuery
    {
        const NativePlatformMotion::Snapshot& own;
        const Box& padded;
        bool ownActor(void* s) const
        {
            Method(s,8);
            void* actor=reinterpret_cast<void*(*)(void*)>((*reinterpret_cast<void***>(s))[1])(s);
            return actor && Own(actor,own);
        }
        bool intersects(void* s) const
        {
            Method(s,0x100);
            return reinterpret_cast<bool(*)(void*,const Box&)>((*reinterpret_cast<void***>(s))[0x100/8])(s,padded);
        }
    };
    inline unsigned int SelfBounds(PhysicsInterface* physics,const VehicleCollision::Box& expanded,
        const NativePlatformMotion::Snapshot& own,LONGLONG& classifyTicks,VehicleCollision::BoundsEvidence& stats)
    {
        const Box box=Value(expanded);
        void* scene=Scene(physics,0x398);
        typedef unsigned int (*Call)(void*,const Box&,int,unsigned int,void**,void*,unsigned int,const void*,bool);
        void* shapes[VehicleCollision::HIT_LIMIT];
        const unsigned int n=reinterpret_cast<Call>((*reinterpret_cast<void***>(scene))[0x398/8])(
            scene,box,1,VehicleCollision::HIT_LIMIT,shapes,NULL,SOLID_GROUPS_MASK,NULL,false);
        LARGE_INTEGER begin,end;
        const bool timed=QueryPerformanceCounter(&begin)!=0;
        BoundsQuery query={own,box};
        const unsigned int self=VehicleCollision::VerifyBounds(shapes,n,VehicleCollision::HIT_LIMIT,own,query,stats);
        if(timed && QueryPerformanceCounter(&end)) classifyTicks=end.QuadPart-begin.QuadPart;
        own.requireLive();
        return self;
    }
    inline VehicleCollision::Hits Overlap(PhysicsInterface* physics,const VehicleCollision::Box& envelope,
        const NativePlatformMotion::Snapshot& own,Candidates* candidates=NULL,LONGLONG* classifyTicks=NULL)
    {
        VehicleCollision::Hits result;Box box=Value(envelope);
        static std::vector<void*> shapes;
        void* scene=Scene(physics,0x398);
        typedef unsigned int (*Call)(void*,const Box&,int,unsigned int,void**,void*,unsigned int,const void*,bool);
        unsigned int cap=DynamicHitCapacity(own);
        unsigned int n=0;
        for(;;)
        {
            if(shapes.size()<cap) shapes.resize(cap);
            n=reinterpret_cast<Call>((*reinterpret_cast<void***>(scene))[0x398/8])(
                scene,box,1,cap,&shapes[0],NULL,SOLID_GROUPS_MASK,NULL,true);
            if(n<cap || cap>=VehicleCollision::HIT_MAX_LIMIT) break;
            cap=(std::min)(VehicleCollision::HIT_MAX_LIMIT,cap*2);
        }
        result.complete(n,cap);
        LARGE_INTEGER begin,end;
        const bool timed=classifyTicks && QueryPerformanceCounter(&begin);
        for(unsigned int i=0;i<(std::min)(n,cap);++i) if(Classify(result,shapes[i],0,own) && candidates) candidates->add(shapes[i]);
        if(timed && QueryPerformanceCounter(&end)) *classifyTicks=end.QuadPart-begin.QuadPart;
        return result;
    }
    struct ShapeRef
    { void* actor;void* shape;VehicleCollision::Box initial; };
    struct ProxyCache
    {
        Building* building;hand identity;Vector origin;Ogre::Quaternion rotation;
        std::vector<ShapeRef> rawParts,refs;
        std::vector<VehicleCollision::Box> parts,current;
        std::map<void*,Vector> shapeTightHalf;
        unsigned long generation;LONG epoch,proxyEpochCached;
        const void* cachedToken;
        size_t cachedActorCount;
        ProxyCache():building(NULL),generation(0),epoch(-1),proxyEpochCached(-1),cachedToken(NULL),cachedActorCount(0) {}
        void reset() { building=NULL;rawParts.clear();refs.clear();parts.clear();current.clear();shapeTightHalf.clear();cachedToken=NULL;cachedActorCount=0; }
        void update(Building* b,const NativePlatformMotion::Snapshot& own,bool skyDeck)
        {
            const hand h=b->getHandle();
            const LONG observed=InterlockedCompareExchange(&physicalEpoch,0,0);
            const LONG observedProxy=InterlockedCompareExchange(&proxyEpoch,0,0);
            const bool tokenFastPath=epoch==observed && proxyEpochCached==observedProxy && building==b && cachedToken && own.lifetime &&
                cachedToken==own.lifetime.get() && own.lifetime->clean() && cachedActorCount==own.actors.size() &&
                !parts.empty() && identity.type==h.type && identity.container==h.container &&
                identity.containerSerial==h.containerSerial && identity.index==h.index && identity.serial==h.serial;
            if(!tokenFastPath)
            {
                refs.clear();
                for(size_t i=0;i<own.actors.size();++i)
                {
                    void* actor=own.actors[i].native;Method(actor,0x98);Method(actor,0xA0);
                    void** table=*reinterpret_cast<void***>(actor);
                    const unsigned int n=reinterpret_cast<unsigned int(*)(void*)>(table[0x98/8])(actor);
                    void*const* shapes=reinterpret_cast<void*const*(*)(void*)>(table[0xA0/8])(actor);
                    if(n>65536 || (n && !shapes)) throw std::runtime_error("collision shape array rejected");
                    for(unsigned int j=0;j<n;++j)
                    {
                        if(!shapes[j]) throw std::runtime_error("collision shape unavailable");
                        if(Trigger(shapes[j])) continue;
                        if(refs.size()>=65536) throw std::runtime_error("collision component limit exceeded");
                        ShapeRef ref;ref.actor=actor;ref.shape=shapes[j];refs.push_back(ref);
                    }
                }
                if(refs.empty()) throw std::runtime_error("no solid collision components");
                bool same=epoch==observed && proxyEpochCached==observedProxy && building==b && identity.type==h.type && identity.container==h.container && identity.containerSerial==h.containerSerial &&
                    identity.index==h.index && identity.serial==h.serial && rawParts.size()==refs.size();
                if(same) for(size_t i=0;i<refs.size();++i) if(rawParts[i].actor!=refs[i].actor || rawParts[i].shape!=refs[i].shape) { same=false;break; }
                if(!same)
                {
                    const bool samePhysicalOwner=(epoch==observed && building==b &&
                        identity.type==h.type && identity.container==h.container &&
                        identity.containerSerial==h.containerSerial && identity.index==h.index &&
                        identity.serial==h.serial);
                    if(!samePhysicalOwner) shapeTightHalf.clear();
                    origin=Vector(b->pos.x,b->pos.y,b->pos.z);rotation=b->getOrientation();
                    for(size_t i=0;i<refs.size();++i)
                    {
                        struct __declspec(align(16)) Bounds { Point minimum,maximum; } bounds;
                        Method(refs[i].shape,0x20);
                        reinterpret_cast<void(*)(void*,void*)>((*reinterpret_cast<void***>(refs[i].shape))[0x20/8])(refs[i].shape,&bounds);
                        const Vector low(bounds.minimum.x,bounds.minimum.y,bounds.minimum.z),high(bounds.maximum.x,bounds.maximum.y,bounds.maximum.z);
                        refs[i].initial.center=(low+high)*0.5;refs[i].initial.half=(high-low)*0.5;
                        const Vector& half=refs[i].initial.half;
                        if(half.x<0 || half.y<0 || half.z<0 || !VehicleCollision::Valid(VehicleCollision::Protected(refs[i].initial)))
                            throw std::runtime_error("native component bounds invalid");
                    }
                    const Ogre::Vector3 axis=rotation*Ogre::Vector3::UNIT_Z;
                    const double heading=atan2(axis.x,axis.z);
                    const bool uprightSky=skyDeck && (rotation*Ogre::Vector3::UNIT_Y).y>=0.999999f;
                    if(uprightSky)
                        VehicleCollision::FitSkyDeck(refs[0].initial,origin,heading);
                    parts.clear();
                    parts.push_back(refs[0].initial);
                    // Partition deck-built child shapes into 32 tight local cells
                    // (4x4 XZ by 2 Y layers) without re-inflating rotated AABBs.
                    if(refs.size()>1)
                    {
                        const double c=cos(heading),s=sin(heading),ca=fabs(c),sa=fabs(s);
                        bool hasCell[32];
                        std::memset(hasCell,0,sizeof(hasCell));
                        Vector cMin[32],cMax[32];
                        for(size_t i=1;i<refs.size();++i)
                        {
                            if(uprightSky && (VehicleCollision::FitSkyGunDeck(refs[i].initial,origin,heading) ||
                                VehicleCollision::FitBowStair(refs[i].initial,origin,heading)))
                            {
                                parts.push_back(refs[i].initial);
                                continue;
                            }
                            const Vector d=refs[i].initial.center-origin;
                            const double lx=c*d.x-s*d.z,lz=s*d.x+c*d.z;
                            const Vector& hBox=refs[i].initial.half;
                            Vector lHalf(ca*hBox.x+sa*hBox.z,hBox.y,sa*hBox.x+ca*hBox.z);
                            std::map<void*,Vector>::iterator it=shapeTightHalf.find(refs[i].shape);
                            if(it!=shapeTightHalf.end())
                            {
                                lHalf.x=(std::min)(lHalf.x,it->second.x);
                                lHalf.y=(std::min)(lHalf.y,it->second.y);
                                lHalf.z=(std::min)(lHalf.z,it->second.z);
                                it->second=lHalf;
                            }
                            else
                            {
                                shapeTightHalf.insert(std::make_pair(refs[i].shape,lHalf));
                            }
                            const Vector lo(lx-lHalf.x,d.y-lHalf.y,lz-lHalf.z);
                            const Vector hi(lx+lHalf.x,d.y+lHalf.y,lz+lHalf.z);
                            const int cell=VehicleCollision::LocalCellIndex(lx,d.y,lz);
                            if(!hasCell[cell]) { hasCell[cell]=true;cMin[cell]=lo;cMax[cell]=hi; }
                            else
                            {
                                cMin[cell].x=(std::min)(cMin[cell].x,lo.x);cMin[cell].y=(std::min)(cMin[cell].y,lo.y);cMin[cell].z=(std::min)(cMin[cell].z,lo.z);
                                cMax[cell].x=(std::max)(cMax[cell].x,hi.x);cMax[cell].y=(std::max)(cMax[cell].y,hi.y);cMax[cell].z=(std::max)(cMax[cell].z,hi.z);
                            }
                        }
                        for(int cell=0;cell<32;++cell)
                        {
                            if(!hasCell[cell]) continue;
                            const Vector lCenter=(cMin[cell]+cMax[cell])*0.5;
                            VehicleCollision::Box cellBox;
                            cellBox.center=origin+Vector(c*lCenter.x+s*lCenter.z,lCenter.y,-s*lCenter.x+c*lCenter.z);
                            cellBox.half=(cMax[cell]-cMin[cell])*0.5;
                            cellBox.yaw=heading;
                            if(VehicleCollision::Valid(VehicleCollision::Protected(cellBox))) parts.push_back(cellBox);
                        }
                    }
                    rawParts.assign(refs.begin(),refs.end());identity=h;building=b;epoch=observed;proxyEpochCached=observedProxy;++generation;
                }
                cachedToken=(own.lifetime && own.lifetime->clean())?own.lifetime.get():NULL;
                cachedActorCount=own.actors.size();
            }
            const Ogre::Quaternion difference=b->getOrientation()*rotation.Inverse();
            const Ogre::Vector3 forward=difference*Ogre::Vector3::UNIT_Z;
            const double yaw=atan2(forward.x,forward.z);const Vector position(b->pos.x,b->pos.y,b->pos.z);
            current.resize(parts.size());
            for(size_t i=0;i<parts.size();++i) current[i]=VehicleCollision::RigidOBB(parts[i],origin,position,yaw);
        }
    };
    static ProxyCache proxies;
    inline void Reset() { proxies.reset(); }
    struct Narrow
    {
        PhysicsInterface* physics;const Candidates& candidates;unsigned int calls,boundsCalls;bool exhausted;double fraction;
        std::vector<unsigned char> terrainKnown,terrainValue;
        std::vector<unsigned char> boundsKnown;std::vector<VehicleCollision::Box> shapeBounds;
        Narrow(PhysicsInterface* p,const Candidates& c):physics(p),candidates(c),calls(0),boundsCalls(0),exhausted(false),fraction(1),
            terrainKnown(c.count,0),terrainValue(c.count,0),boundsKnown(c.count,0),shapeBounds(c.count) {}
        bool incomplete() const { return exhausted; }
        unsigned int tests() const { return calls; }
        double lastFraction() const { return fraction; }
        bool boundsBudget(unsigned int index)
        { if(index>=candidates.count || boundsCalls>=VehicleCollision::BOUNDS_LIMIT) { exhausted=true;return false; }++boundsCalls;return true; }
        bool bounds(unsigned int index,VehicleCollision::Box& out)
        {
            if(index>=candidates.count) { exhausted=true;return false; }
            if(!boundsKnown[index])
            {
                if(!boundsBudget(index)) return false;
                struct __declspec(align(16)) Bounds { Point minimum,maximum; } b;
                void* shape=candidates.shapes[index];Method(shape,0x20);
                reinterpret_cast<void(*)(void*,void*)>((*reinterpret_cast<void***>(shape))[0x20/8])(shape,&b);
                const Vector low(b.minimum.x,b.minimum.y,b.minimum.z),high(b.maximum.x,b.maximum.y,b.maximum.z);
                if(!low.finite() || !high.finite() || high.x<low.x || high.y<low.y || high.z<low.z) { exhausted=true;return false; }
                shapeBounds[index].center=(low+high)*0.5;shapeBounds[index].half=(high-low)*0.5;boundsKnown[index]=1;
            }
            out=shapeBounds[index];return true;
        }
        bool overlapsCandidateAABB(unsigned int index,const VehicleCollision::Box& queryBox)
        {
            VehicleCollision::Box candBox;
            if(!bounds(index,candBox)) return true;
            Vector qMin,qMax;
            VehicleCollision::WorldAABB(queryBox,qMin,qMax);
            return VehicleCollision::AABBOverlap(qMin,qMax,candBox.center-candBox.half,candBox.center+candBox.half);
        }
        bool overlapRaw(unsigned int index,const VehicleCollision::Box& source)
        {
            Box box=Value(source);void* shape=candidates.shapes[index];Method(shape,0x100);
            return reinterpret_cast<bool(*)(void*,const Box&)>((*reinterpret_cast<void***>(shape))[0x100/8])(shape,box);
        }
        bool budget(unsigned int index)
        { if(index>=candidates.count || calls>=VehicleCollision::NARROW_LIMIT) { exhausted=true;return false; }++calls;return true; }
        unsigned int type(unsigned int index)
        {
            if(!budget(index)) return ~0U;void* shape=candidates.shapes[index];Method(shape,0xB8);
            return reinterpret_cast<unsigned int(*)(void*)>((*reinterpret_cast<void***>(shape))[0xB8/8])(shape);
        }
        unsigned int group(unsigned int index)
        {
            if(!budget(index)) return ~0U;void* shape=candidates.shapes[index];Method(shape,0x18);
            return reinterpret_cast<unsigned short(*)(void*)>((*reinterpret_cast<void***>(shape))[0x18/8])(shape);
        }
        bool terrain(unsigned int index)
        {
            if(index>=candidates.count) { exhausted=true;return false; }
            if(terrainKnown[index]) return terrainValue[index];terrainKnown[index]=true;
            if(!terrainReady || !ou || !ou->zoneMgr || type(index)!=7 || group(index)!=2) return false;
            if(!budget(index)) return false;
            void* shape=candidates.shapes[index];Method(shape,0x90);DeckRigid::Matrix orientation;
            void* returned=reinterpret_cast<void*(*)(void*,void*)>((*reinterpret_cast<void***>(shape))[0x90/8])(shape,&orientation);
            if(returned!=&orientation || !orientation.valid() || fabs(orientation.value[1])+fabs(orientation.value[7])>1e-5 || orientation.value[4]<0.99999) return false;
            if(!budget(index) || !budget(index)) return false;
            Method(shape,8);void* actor=reinterpret_cast<void*(*)(void*)>((*reinterpret_cast<void***>(shape))[1])(shape);
            const Vector origin=NativePlatformMotion::Position(actor);
            // Native terrain actor is at a zone corner. Try both sides of that
            // boundary, comparing the exact loaded TerrainSector actor pointer.
            for(int i=0;i<4;++i)
            {
                const Ogre::Vector3 point(static_cast<float>(origin.x+((i&1)?1:-1)),0,static_cast<float>(origin.z+((i&2)?1:-1)));
                ZoneMap* zone=ou->zoneMgr->getZoneMap(point);
                if(zone && zone->isLoadedMT() && zone->terrainCollision &&
                    NativeDeckProbe::At<void*>(zone->terrainCollision,0x70)==actor) { terrainValue[index]=true;return true; }
            }
            return false;
        }
        bool overlap(unsigned int index,const VehicleCollision::Box& source)
        {
            if(!overlapsCandidateAABB(index,source)) return false;
            if(exhausted) return true;
            if(!budget(index)) return true;
            return overlapRaw(index,source);
        }
        bool sweep(unsigned int index,const VehicleCollision::Box& source,const Vector& motion)
        {
            fraction=1;
            const VehicleCollision::Box sweptBox=VehicleCollision::Swept(source,motion,0,0);
            if(!VehicleCollision::Valid(sweptBox)) { fraction=0;exhausted=true;return true; }
            if(!overlapsCandidateAABB(index,sweptBox)) return false;
            if(exhausted) { fraction=0;return true; }
            if(motion.dot(motion)<1e-10) { fraction=0;return overlap(index,source); }
            fraction=0;
            if(!budget(index)) return true;
            // A source overlap is already a contact at t=0. Some native
            // initial-overlap replies leave t unspecified; establish it with
            // the explicit shape overlap before requesting a sweep fraction.
            if(overlapRaw(index,source)) return true;
            void* scene=Scene(physics,0x3C0);Box box=Value(source);Point delta=Value(motion);Hit hit;
            std::memset(&hit,0,sizeof(hit));hit.t=-1;
            typedef bool (*Call)(void*,const Box&,const void*,const Point&,Hit&);
            const bool result=reinterpret_cast<Call>((*reinterpret_cast<void***>(scene))[0x3C0/8])(scene,box,candidates.shapes[index],delta,hit);
            if(result)
            {
                if(_finite(hit.t) && hit.t>=0 && hit.t<=1) { fraction=hit.t;return true; }
                // Complex static meshes (type=5) can report hit.t outside [0,1].
                // Confirm with exact swept-box overlap instead of stalling on incomplete=1.
                if(!overlapRaw(index,sweptBox)) { fraction=1;return false; }
                fraction=0;
                return true;
            }
            return result;
        }
    };
}
