// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "NativeDeckProbe.h"
#include "PointerIndex.h"
#include "NativeColliderState.h"
#include "NativeShapePose.h"
#include "DeckSurface.h"
#include "NativeUpdateBarrier.h"
#include "DeckChildMotion.h"
#include <kenshi/Building/Building.h>
#include <kenshi/PhysicsCollection.h>
#include <kenshi/PhysicsActual.h>
#include <vector>
#include <sstream>

// Steam 1.0.65 only. Offsets and NxActor calls are verified against the native
// SimplePhysXEntity update and DoorPhysXEntity position application routines.
namespace NativePlatformMotion
{
    using NativeDeckProbe::At;
    using MovementControls::Vector;
    struct Gate
    {
        CRITICAL_SECTION mutex;
        Gate() { InitializeCriticalSection(&mutex); }
        ~Gate() { DeleteCriticalSection(&mutex); }
    };
    static Gate physicsGate;
    struct Lock
    {
        Lock() { EnterCriticalSection(&physicsGate.mutex); }
        ~Lock() { LeaveCriticalSection(&physicsGate.mutex); }
    private: Lock(const Lock&); Lock& operator=(const Lock&);
    };
    struct TryLock
    {
        bool held;TryLock():held(TryEnterCriticalSection(&physicsGate.mutex)!=FALSE) {}
        ~TryLock() { if(held) LeaveCriticalSection(&physicsGate.mutex); }
        bool locked() const { return held; }
    private:TryLock(const TryLock&);TryLock& operator=(const TryLock&);
    };
    static bool ready=false;
    enum { HULL_LIMIT=32768,ACTOR_LIMIT=32768 };
    typedef bool (*ReadableFn)(const void*,size_t);
    inline ReadableFn& ReadableCallback() { static ReadableFn fn=NULL; return fn; }
    inline bool IsReadable(const void* p,size_t n) { return p && (!ReadableCallback() || ReadableCallback()(p,n)); }
    static void (*physicsOriginal)(PhysicsActual*,float,bool)=NULL;
    inline void PhysicsUpdate(PhysicsActual* p,float dt,bool ownTimers)
    { Lock guard; physicsOriginal(p,dt,ownTimers); }
    #include "NativeColliderLifetime.inc"
    struct Point3 { float x,y,z; };
    inline Vector Position(void* actor)
    {
        Point3 out;
        // Native member ABI uses RCX=this,RDX=return storage (NxVec3).
        void* returned=reinterpret_cast<void*(*)(void*,void*)>((*reinterpret_cast<void***>(actor))[0x50/8])(actor,&out);
        if(returned!=&out) throw std::runtime_error("native actor position ABI rejected");
        Vector result(out.x,out.y,out.z);
        if(!result.finite()) throw std::runtime_error("non-finite native actor position");
        return result;
    }
    inline void SetPosition(void* actor,const Vector& p)
    {
        Point3 value={static_cast<float>(p.x),static_cast<float>(p.y),static_cast<float>(p.z)};
        reinterpret_cast<void(*)(void*,const void*)>((*reinterpret_cast<void***>(actor))[0x30/8])(actor,&value);
    }
    inline DeckRigid::Matrix Orientation(void* actor)
    {
        DeckRigid::Matrix out;
        void* returned=reinterpret_cast<void*(*)(void*,void*)>((*reinterpret_cast<void***>(actor))[0x58/8])(actor,&out);
        if(returned!=&out || !out.valid()) throw std::runtime_error("native actor orientation ABI or orthonormal basis rejected");
        return out;
    }
    inline void SetOrientation(void* actor,const DeckRigid::Matrix& rotation)
    {
        // PhysX2.8 NxActor order: setGlobalOrientation(NxMat33) at0x38;
        // getter0x58 hidden result buffer is also used by native Simple update.
        reinterpret_cast<void(*)(void*,const void*)>((*reinterpret_cast<void***>(actor))[0x38/8])(actor,&rotation);
    }
    inline void VerifyPoseModule(void* actor)
    {
        struct Checked { void* table; };
        static Checked verified[32];
        static unsigned int verifiedCount=0;
        void** table=*reinterpret_cast<void***>(actor);
        for(unsigned int i=0;i<verifiedCount;++i) if(verified[i].table==table) return;
        const HMODULE core=GetModuleHandleW(L"PhysXCore64.dll");
        HMODULE getter=NULL,setter=NULL;
        if(!core || !GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
            reinterpret_cast<LPCWSTR>(table[0x58/8]),&getter) || !GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
            reinterpret_cast<LPCWSTR>(table[0x38/8]),&setter) || getter!=core || setter!=core)
            throw std::runtime_error("actor rigid pose methods do not belong to the loaded PhysX core");
        if(DeckSurface::Supported()) NativeShapePose::Method(actor,0x28); // NxActor::setGlobalPose
        if(verifiedCount<32) { verified[verifiedCount++].table=table; }
    }
    struct Actor
    {
        void* hull; void* native; Vector before; DeckRigid::Matrix rotation;
        size_t childSlot;
        bool projected,oriented;
        Vector target;
        DeckRigid::Matrix targetRotation;
        Actor():childSlot(size_t(-1)),projected(false),oriented(false) { std::memset(targetRotation.value,0,36); }
        Vector destination(const Vector& ordinary) const { return projected?target:ordinary; }
    };
    struct Hull { void* hull; };
    struct PointerTable
    {
        DynamicPointerIndex* table;
        PointerTable() : table(NULL) {}
        PointerTable(const PointerTable& other) : table(other.table ? new DynamicPointerIndex(*other.table) : NULL) {}
        PointerTable& operator=(const PointerTable& other)
        {
            if(this!=&other)
            {
                DynamicPointerIndex* next=other.table ? new DynamicPointerIndex(*other.table) : NULL;
                delete table;
                table=next;
            }
            return *this;
        }
        ~PointerTable() { delete table; }
        void clear() { if(table) table->clear(); }
        bool find(const void* p) const { return table ? table->find(p) : false; }
        void insert(const void* p,size_t idx)
        {
            if(!table) table=new DynamicPointerIndex();
            table->insert(p,idx);
        }
    };
    inline bool AcceptedHullVtable(intptr_t table,intptr_t base,bool& isDoor)
    {
        if(table==base+0x16DDAE8) { isDoor=true;return true; }
        isDoor=false;
        return table==base+0x16DD9E8 || table==base+0x1687368;
    }
    struct Snapshot
    {
        std::vector<Actor> actors;
        std::vector<Hull> hulls;
        std::vector<DeckChildMotion::DoorHullPoints> doorHulls;
        NativeShapePose::Snapshot shapes;
        std::vector<void*> shapeActors;
        std::vector<const void*> hullAddresses;
        PointerTable actorIndex,hullIndex;
        const DynamicPointerIndex* extraActors;
        const DynamicPointerIndex* extraShapes;
        boost::shared_ptr<ColliderLifetime::Token> lifetime;
        bool containsActor(const void* actor) const { return actorIndex.find(actor) || (extraActors && extraActors->find(actor)); }
        bool containsShape(const void* shape) const { return shapes.containsShape(shape) || (extraShapes && extraShapes->find(shape)); }
        void requireLive() const { if(lifetime) lifetime->requireClean(); }
        void stabilize(boost::shared_ptr<ColliderLifetime::Token>& token,NativeShapePose::References& references,void (*log)(const std::string&)=NULL,bool verifyReadback=true)
        {
            if(!lifetimeReady) throw std::runtime_error("collision source observers unavailable");
            if(hulls.empty() || actors.empty() || hulls.size()>HULL_LIMIT || actors.size()>ACTOR_LIMIT)
                throw std::runtime_error("collision shape source budget rejected");
            // Reuse both address lists. The lifetime API takes const void* const*
            // and cannot mutate the actor array also used for shape capture.
            hullAddresses.resize(hulls.size());
            shapeActors.resize(actors.size());
            for(size_t i=0;i<hulls.size();++i) hullAddresses[i]=hulls[i].hull;
            for(size_t i=0;i<actors.size();++i) shapeActors[i]=actors[i].native;
            if(!token) token.reset(new ColliderLifetime::Token(captureStamp,&hullAddresses[0],hulls.size(),&shapeActors[0],actors.size()));
            if(!token->matches(&hullAddresses[0],hulls.size(),&shapeActors[0],actors.size())) throw std::runtime_error("collision source set changed; reprepare deck");
            lifetime=token;requireLive();const bool first=!references.prepared();
            shapes.capture(references,shapeActors,lifetime,log,first || verifyReadback);requireLive();
            if(first && log)
            { std::ostringstream event;event<<"VEHICLE_SHAPE_POSE_READY actors="<<actors.size()<<" shapes="<<shapes.size()
                <<" immutableLocalBasis=1 sourceTokenBound=1 rollbackAfterActor=1 extraSimulation=0";log(event.str()); }
        }
        unsigned __int64 captureStamp;
        bool rotations;
        Snapshot():extraActors(NULL),extraShapes(NULL),rotations(false) {}
        void captureHull(void* hull,intptr_t base,const char* kind,unsigned int index,void (*log)(const std::string&))
        {
            requireLive();
            if(!hull || hullIndex.find(hull)) return;
            if(hulls.size()>=HULL_LIMIT) throw std::runtime_error("deck collision source budget exceeded");
            const bool verifiedLiveHull=(!log && lifetime && lifetime->clean() && lifetime->ownsHull(hull));
            if(!verifiedLiveHull && !IsReadable(hull,0x6C)) throw std::runtime_error("platform collider unreadable");
            bool isDoor=false;
            if(!AcceptedHullVtable(At<intptr_t>(hull,0),base,isDoor))
                throw std::runtime_error("platform collider is not a verified loaded static SimplePhysXEntity");
            NativeColliderState::LoadedArray state;
            state.loaded=At<unsigned char>(hull,0x11)!=0; state.staticCollider=At<unsigned char>(hull,0x68)!=0;
            state.constructionPending=At<void*>(hull,8)!=NULL;
            state.count=At<unsigned int>(hull,0x58); state.capacity=At<unsigned int>(hull,0x5C);
            void** pointers=At<void**>(hull,0x60); state.pointersAvailable=pointers!=NULL;
            const char* rejected=state.rejection(isDoor);
            // The 30Hz capture has no diagnostic sink. Format only on explicit
            // preflight logging or error, avoiding stream allocations per hull.
            if(log || rejected)
            {
                std::ostringstream detail; detail<<"kind="<<kind<<" index="<<index<<" loaded="<<state.loaded
                    <<" static="<<state.staticCollider<<" paramsPresent="<<state.constructionPending
                    <<" actors="<<state.count<<" capacity="<<state.capacity<<" storage="<<state.pointersAvailable;
                if(log) log(std::string("FREE_FLIGHT_COLLIDER ")+detail.str());
                if(rejected) throw std::runtime_error(std::string("platform collider rejected: ")+rejected+' '+detail.str());
            }
            if(isDoor)
            {
                if(!verifiedLiveHull && !IsReadable(hull,0x8C)) throw std::runtime_error("door collider queue unreadable");
                DeckChildMotion::DoorHullPoints queued;
                queued.capture(hull);
                doorHulls.push_back(queued);
            }
            Hull entry; entry.hull=hull;
            hulls.push_back(entry);
            hullIndex.insert(hull,hulls.size()-1);
            if(state.count && !verifiedLiveHull && !IsReadable(pointers,state.count*sizeof(void*)))
                throw std::runtime_error("platform native actor storage unreadable");
            for(unsigned int j=0;j<state.count;++j)
            {
                requireLive();void* actor=pointers[j]; if(!actor) throw std::runtime_error("platform native actor unavailable");
                if(actorIndex.find(actor)) continue;
                if(actors.size()>=ACTOR_LIMIT) throw std::runtime_error("deck collision source budget exceeded");
                Actor a; a.hull=hull; a.native=actor; a.before=Position(actor);std::memset(&a.rotation,0,sizeof(a.rotation));
                if(rotations) { VerifyPoseModule(actor);a.rotation=Orientation(actor); }
                actors.push_back(a);
                actorIndex.insert(actor,actors.size()-1);
            }
        }
        void captureCollection(PhysicsCollection* collection,intptr_t base,const char* kind,void (*log)(const std::string&))
        {
            requireLive();
            if(!collection) return;
            if(!IsReadable(collection,sizeof(PhysicsCollection)))
                throw std::runtime_error("building collision collection unreadable");
            const lektor<SimplePhysXEntity*>& parts=collection->parts;
            if(parts.count>64 || parts.count>parts.maxSize || parts.maxSize>65536 ||
                (parts.count && !IsReadable(parts.stuff,parts.count*sizeof(SimplePhysXEntity*))))
                throw std::runtime_error("building collision part array unavailable or over budget");
            for(unsigned int i=0;i<parts.count;++i) captureHull(parts[i],base,kind,i,log);
        }
        void captureBuilding(Building* b,intptr_t base,const char* partKind,const char* interiorKind,const char* triggerKind,
            void (*log)(const std::string&))
        {
            captureCollection(b->physical,base,partKind,log);
            if(b->myInterior)
            {
                if(!IsReadable(b->myInterior,0x168) || At<void*>(b->myInterior,0)!=b)
                    throw std::runtime_error("building interior unreadable or owner mismatch");
                PhysicsCollection* interiorPhys=At<PhysicsCollection*>(b->myInterior,0x10);
                if(interiorPhys) captureCollection(interiorPhys,base,interiorKind,log);
            }
            captureHull(b->triggerVolume,base,triggerKind,0,log);
            if(b->getBuildingClass()==BCTYPE_FARM && IsReadable(b,0x508))
            {
                void* farmHull=*reinterpret_cast<void* const*>(reinterpret_cast<const char*>(b)+0x500);
                bool unusedDoor=false;
                if(farmHull && IsReadable(farmHull,sizeof(intptr_t)) && AcceptedHullVtable(At<intptr_t>(farmHull,0),base,unusedDoor))
                    captureHull(farmHull,base,"farmClick",0,log);
            }
        }
        void capture(Building* b,intptr_t base,void (*log)(const std::string&)=NULL,bool orientation=false,
            const boost::shared_ptr<ColliderLifetime::Token>& token=boost::shared_ptr<ColliderLifetime::Token>())
        {
            shapes.clear();shapeActors.clear();hullAddresses.clear();actorIndex.clear();hullIndex.clear();extraActors=NULL;extraShapes=NULL;lifetime=token;requireLive();captureStamp=ColliderLifetime::Stamp();
            actors.clear(); hulls.clear(); doorHulls.clear(); rotations=orientation;
            if(!ready || !b || !b->physical || !b->isPhysical()) throw std::runtime_error("live physics prerequisites unavailable");
            captureBuilding(b,base,"part","interiorPart","trigger",log);
            if(actors.empty()) throw std::runtime_error("platform has no verified native collision actors");
        }
        void captureAdditional(Building* child,intptr_t base,void (*log)(const std::string&)=NULL,size_t slot=size_t(-1))
        {
            requireLive();
            if(!child || !child->physical || !child->isPhysical()) return;
            const size_t first=actors.size();
            captureBuilding(child,base,"childPart","childInteriorPart","childTrigger",log);
            if(slot!=size_t(-1)) for(size_t i=first;i<actors.size();++i) actors[i].childSlot=slot;
        }
        void restore()
        {
            requireLive();bool restored=true;std::string failureDetail;
            for(size_t i=0;i<doorHulls.size();++i)
            {
                try { requireLive();doorHulls[i].restore(); }
                catch(const std::exception& e) { restored=false; if(failureDetail.empty()) failureDetail=e.what(); }
                catch(...) { restored=false; if(failureDetail.empty()) failureDetail="door hull restore failed"; }
            }
            for(size_t i=0;i<actors.size();++i)
            {
                try
                {
                    requireLive();if(rotations) SetOrientation(actors[i].native,actors[i].rotation);requireLive();SetPosition(actors[i].native,actors[i].before);
                    const Vector error=Position(actors[i].native)-actors[i].before;
                    if(error.dot(error)>NativeShapePose::ActorReadbackLimitSq(actors[i].before) || (rotations && !Orientation(actors[i].native).matches(actors[i].rotation)))
                    { restored=false; if(failureDetail.empty()) failureDetail="actor readback mismatch"; }
                }
                catch(const std::exception& e) { restored=false; if(failureDetail.empty()) failureDetail=e.what(); }
                catch(...) { restored=false; if(failureDetail.empty()) failureDetail="actor restore exception"; }
            }
            try { requireLive();shapes.restore(); }
            catch(const std::exception& e) { restored=false; if(failureDetail.empty()) failureDetail=e.what(); }
            catch(...) { restored=false; if(failureDetail.empty()) failureDetail="shape restore exception"; }
            if(!restored) throw std::runtime_error(std::string("native actor rollback incomplete: ")+failureDetail);
        }
        void rigid(const DeckRigid::Transform& t,bool swept=false,bool verifyReadback=true)
        {
            requireLive();
            if(!shapes.captured()) throw std::runtime_error("rigid collision shape basis unavailable");
            if(!rotations || !NativeRigidApi::ready) throw std::runtime_error("actor orientation snapshot unavailable");
            const double limitSq=swept?256.0:1.01;
            const double maxShipBound=swept?16.05:1.005;
            for(size_t i=0;i<actors.size();++i)
            {
                const Vector nextP=actors[i].destination(t.point(actors[i].before));
                const Vector d=nextP-actors[i].before;
                if(!d.finite()) throw std::runtime_error("native actor rigid step exceeds verified envelope");
                if(d.dot(d)>limitSq)
                {
                    const Vector rel=actors[i].before-t.before;
                    const bool farOrigin=(rel.dot(rel)>2500.0*2500.0);
                    NativeShapePose::Pose actorBefore;
                    actorBefore.rotation=actors[i].rotation;
                    actorBefore.position.x=static_cast<float>(actors[i].before.x);
                    actorBefore.position.y=static_cast<float>(actors[i].before.y);
                    actorBefore.position.z=static_cast<float>(actors[i].before.z);
                    if(!farOrigin || t.bound(960.0)>maxShipBound ||
                        !shapes.actorShapesWithinEnvelope(actors[i].native,actorBefore,t,limitSq))
                        throw std::runtime_error("native actor rigid step exceeds verified envelope");
                }
            }
            for(size_t i=0;i<doorHulls.size();++i) { requireLive();doorHulls[i].apply(t); }
            const bool rotating=std::fabs(t.angle)>=1e-9;
            const bool combined=rotating && DeckSurface::Supported();
            for(size_t i=0;i<actors.size();++i)
            {
                const Vector target=actors[i].destination(t.point(actors[i].before));
                if(combined)
                {
                    requireLive();
                    if(actors[i].oriented) DeckRigid::SetActorPose(actors[i].native,actors[i].targetRotation,target);
                    else DeckRigid::SetActorPose(actors[i].native,actors[i].rotation.rotated(t),target);
                }
                else
                {
                    if(rotating) { requireLive();SetOrientation(actors[i].native,actors[i].rotation.rotated(t)); }
                    requireLive();SetPosition(actors[i].native,target);
                }
            }
            requireLive();shapes.apply(verifyReadback);
            if(verifyReadback) verify(t);
        }
        void verify(const DeckRigid::Transform& t)
        {
            const bool combined=fabs(t.angle)>=1e-9 && DeckSurface::Supported();
            for(size_t i=0;i<actors.size();++i)
            {
                requireLive();
                const Vector expected=actors[i].destination(t.point(actors[i].before));
                const Vector error=Position(actors[i].native)-expected;
                const DeckRigid::Matrix actual=Orientation(actors[i].native);
                const bool same=actors[i].oriented && combined?actual.matches(actors[i].targetRotation):
                    actual.matches(actors[i].rotation.rotated(t));
                if(error.dot(error)>NativeShapePose::ActorReadbackLimitSq(expected) || !same)
                    throw std::runtime_error("native actor rigid pose readback differs");
            }
        }
        void roundTrip()
        {
            if(!rotations) throw std::runtime_error("actor pose roundtrip needs orientation capture");
            try { rigid(DeckRigid::Transform());restore();verify(DeckRigid::Transform()); }
            catch(...) { restore();throw; }
        }
        void translate(const Vector& delta,bool swept=false,bool verifyReadback=true)
        {
            if(!delta.finite() || delta.dot(delta)>(swept?256.0:1.01))
                throw std::runtime_error("live physics step exceeds verified translation limit");
            try
            {
                requireLive();
                if(!shapes.captured()) throw std::runtime_error("translation collision shape basis unavailable");
                for(size_t i=0;i<doorHulls.size();++i) { requireLive();doorHulls[i].translate(delta); }
                for(size_t i=0;i<actors.size();++i)
                {
                    requireLive();
                    const Vector target=actors[i].destination(actors[i].before+delta);
                    if(actors[i].projected && (!target.finite() || (target-actors[i].before).dot(target-actors[i].before)>(swept?256.0:1.01)))
                        throw std::runtime_error("local actor translation exceeds verified envelope");
                    SetPosition(actors[i].native,target);
                }
                requireLive();shapes.apply(verifyReadback);
                if(verifyReadback)
                {
                    for(size_t i=0;i<actors.size();++i)
                    { requireLive();const Vector expected=actors[i].destination(actors[i].before+delta);const Vector error=Position(actors[i].native)-expected;
                      if(error.dot(error)>NativeShapePose::ActorReadbackLimitSq(expected)) throw std::runtime_error("native actor did not accept translation"); }
                }
            }
            catch(...) { restore(); throw; }
        }
    };
    // Fingerprints are generated after the call-site/RTTI audit, before hook installation.
    #include "NativePlatformMotionSignatures.inc"
}
