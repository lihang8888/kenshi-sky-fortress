// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "NativeDeckProbe.h"
#include "DeckCharacterPolicy.h"
#include "DeckEnvelopeSafety.h"
#include "DeckWorkRoute.h"
#include "DeckMemberRecovery.h"
#include "DeckChildMotion.h"
#include "DeckTranslation.h"
#include "NativeShapePose.h"
#include <kenshi/NavMesh.h>
#include <kenshi/HavokCharacter.h>
#include <boost/shared_ptr.hpp>
#include <sstream>
#include <map>

// One platform world shared by its passengers. Native locomotion always runs.
// No global NavMesh pointer swap, world registration, waypoint teleporting,
// movement halt, or saved private face keys. Native queries are redirected only
// inside a thread-local scope for the explicitly attached character.
namespace NativeDeckCharacter
{
    using NativeDeckProbe::At;
    using NativeDeckProbe::Point;
    using NativeDeckProbe::Value;
    using MovementControls::Vector;
    typedef void (*Logger)(const std::string&);
    static Logger logger=NULL;
    inline void Log(const std::string& s) { if(logger) logger(s); }
    struct Guard
    {
        CRITICAL_SECTION& mutex;
        explicit Guard(CRITICAL_SECTION& m) : mutex(m) { EnterCriticalSection(&mutex); }
        ~Guard() { LeaveCriticalSection(&mutex); }
    private: Guard(const Guard&); Guard& operator=(const Guard&);
    };
    struct SharedDeck
    {
        boost::shared_ptr<ColliderLifetime::Token> colliderLifetime;
        NativeShapePose::References shapePoses;
        NativeDeckProbe::Api api;
        NativeDeckProbe::World deck;
        NativeDeckProbe::Buffer<0x2C0> proxyStorage;
        NativeDeckProbe::Buffer<0x10> shift;
        NativeDeckProbe::Buffer<64> initialPose;
        NavMesh* proxy;
        CRITICAL_SECTION mutex;
        LARGE_INTEGER frequency;
        bool constructed,workLayoutVerified;
        unsigned __int64 childFingerprint;
        unsigned long long navChildFingerprint;
        std::vector<int> faceComponents;
        DeckWorkRoute::Bounds workBounds;
        int primaryComponent;
        SharedDeck(intptr_t base,void* mesh,const Vector& origin)
            : api(base),deck(api),proxy(reinterpret_cast<NavMesh*>(proxyStorage.data)),constructed(false),workLayoutVerified(false),childFingerprint(0),navChildFingerprint(0),primaryComponent(-1)
        {
            InitializeCriticalSection(&mutex);
            QueryPerformanceFrequency(&frequency);
            try
            {
                deck.create(mesh,origin);
                deck.capturePose(initialPose);
                // Constructor initializes the native mutexes, maps and empty
                // queues, but starts no threads and does not own a world.
                api.fn<void*(*)(void*)>(0x880B10)(proxyStorage.data); constructed=true;
                proxy->world=reinterpret_cast<hkaiWorld*>(deck.nativeWorld());
                proxy->worldShift=reinterpret_cast<hkVector4f*>(shift.data);
                proxy->worldShiftEnabled=false; proxy->running=false;
                proxy->edgeFilter=NULL; proxy->generator=NULL;
            }
            catch(...) { DeleteCriticalSection(&mutex); throw; }
        }
        ~SharedDeck()
        {
            if(constructed)
            {
                proxy->world=NULL; proxy->worldShift=NULL;
                // Exact non-deleting destructor: no cross-module delete and no
                // shutdownHavok/global singleton reset or generator threads.
                api.fn<void(*)(void*)>(0x880EC0)(proxyStorage.data);
            }
            DeleteCriticalSection(&mutex);
        }
    private: SharedDeck(const SharedDeck&); SharedDeck& operator=(const SharedDeck&);
    };
    // One lifetime per private deck attachment. AI workers only update
    // counters. The game thread samples them together with the route totals.
    struct WorkTrace
    {
        volatile LONG choices,goals,sources,found,stores,selected,walks,walkDenied,
            walls,wallDenied,execution,executionDenied,lastWalkTarget,lastGoalTarget,
            wallLocal,lastWallLocal,wallNoLayout,wallJobs,wallUnrelated,wallDisconnected,wallErrors,
            wallNoFace,wallBadFeet,wallSplit,wallMixedLocal,wallSameFloor,wallOutside,wallMixedUnknown,
            lastWallTarget,lastWallFeet,lastWallFace,lastWallUnrelated;
        WorkTrace():choices(0),goals(0),sources(0),found(0),stores(0),selected(0),
            walks(0),walkDenied(0),walls(0),wallDenied(0),execution(0),executionDenied(0),
            lastWalkTarget(0),lastGoalTarget(0),wallLocal(0),lastWallLocal(0),wallNoLayout(0),wallJobs(0),
            wallUnrelated(0),wallDisconnected(0),wallErrors(0),wallNoFace(0),wallBadFeet(0),wallSplit(0),
            wallMixedLocal(0),wallSameFloor(0),wallOutside(0),wallMixedUnknown(0),
            lastWallTarget(0),lastWallFeet(-1),lastWallFace(-1),lastWallUnrelated(0) {}
        void append(std::ostringstream& ev) const
        {
            ev<<" choices="<<choices<<" goals="<<goals<<" lastGoalTarget="<<lastGoalTarget
              <<" sources="<<sources<<" found="<<found<<" stores="<<stores<<" selected="<<selected
              <<" walkChecks="<<walks<<" walkDenied="<<walkDenied<<" lastWalkTarget="<<lastWalkTarget
              <<" wallChecks="<<walls<<" wallDenied="<<wallDenied
              <<" wallLocal="<<wallLocal<<" lastWallLocal="<<lastWallLocal<<" wallNoLayout="<<wallNoLayout<<" wallJobs="<<wallJobs
              <<" wallUnrelated="<<wallUnrelated<<" wallDisconnected="<<wallDisconnected<<" wallErrors="<<wallErrors
              <<" wallNoFace="<<wallNoFace<<" wallBadFeet="<<wallBadFeet<<" wallSplit="<<wallSplit
              <<" wallMixedLocal="<<wallMixedLocal<<" wallSameFloor="<<wallSameFloor
              <<" wallOutside="<<wallOutside<<" wallMixedUnknown="<<wallMixedUnknown<<" lastWallTarget="<<lastWallTarget
              <<" lastWallFeet="<<lastWallFeet<<" lastWallFace="<<lastWallFace<<" lastWallUnrelated="<<lastWallUnrelated
              <<" execution="<<execution<<" executionDenied="<<executionDenied;
        }
    };
    struct Context
    {
        boost::shared_ptr<SharedDeck> shared;
        NativeDeckProbe::Api& api;
        NativeDeckProbe::World& deck;
        NavMesh* proxy;
        CRITICAL_SECTION& mutex;
        hand platform,person;
        Vector platformPosition;
        Ogre::Quaternion platformRotation;
        HavokCharacter* character;
        bool liveShiftVerified,liveRigidVerified,actorPoseVerified;
        DeckCharacterPolicy::InteriorGeometryEvidence interiorEvidence;
        DeckWorkRoute::Cache workRoute;
        DeckMemberRecovery::RouteIsland routeIsland;
        WorkTrace workTrace;
        DeckEnvelope::Anchor envelope;
        DeckEnvelope::FlightFooting flightFooting; // main thread only
        hand envelopeOwner;
        unsigned int envelopeChecked;
        void* interiorIdentity;
        Vector initialPlatformPosition,initialDeckOrigin;
        Ogre::Quaternion initialPlatformRotation;
        unsigned int shifts,requests,accepted,rejected,updates,queries,staleMessages;
        unsigned int pathMeasured,lastRejectionLog,suppressedRejections,lastAcceptedLog,lastPlayerOrderLog;
        bool edgeReported,edgeSuccess;
        DWORD lastEdgeReport;
        double distance,pathTotalMs,pathMaxMs;
        Context(intptr_t base,void* mesh,const Vector& origin,const hand& target,const Vector& position,const Ogre::Quaternion& rotation,const hand& passenger)
            : shared(new SharedDeck(base,mesh,origin)),api(shared->api),deck(shared->deck),proxy(shared->proxy),mutex(shared->mutex),
            platform(target),person(passenger),platformPosition(position),platformRotation(rotation),character(NULL),liveShiftVerified(false),liveRigidVerified(false),actorPoseVerified(false),
            envelopeChecked(0),interiorIdentity(NULL),initialPlatformPosition(position),initialDeckOrigin(deck.origin()),initialPlatformRotation(rotation),shifts(0),requests(0),accepted(0),rejected(0),updates(0),queries(0),staleMessages(0),pathMeasured(0),lastRejectionLog(0),suppressedRejections(0),lastAcceptedLog(0),lastPlayerOrderLog(0),edgeReported(false),edgeSuccess(false),lastEdgeReport(0),distance(0),pathTotalMs(0),pathMaxMs(0) {}
        Context(const boost::shared_ptr<Context>& group,const hand& passenger)
            : shared(group->shared),api(shared->api),deck(shared->deck),proxy(shared->proxy),mutex(shared->mutex),
            platform(group->platform),person(passenger),platformPosition(group->platformPosition),platformRotation(group->platformRotation),character(NULL),
            liveShiftVerified(group->liveShiftVerified),liveRigidVerified(group->liveRigidVerified),actorPoseVerified(group->actorPoseVerified),interiorEvidence(group->interiorEvidence),envelopeChecked(0),interiorIdentity(group->interiorIdentity),
            initialPlatformPosition(group->initialPlatformPosition),initialDeckOrigin(group->initialDeckOrigin),initialPlatformRotation(group->initialPlatformRotation),shifts(group->shifts),
            requests(0),accepted(0),rejected(0),updates(0),queries(0),staleMessages(0),pathMeasured(0),lastRejectionLog(0),suppressedRejections(0),lastAcceptedLog(0),lastPlayerOrderLog(0),edgeReported(false),edgeSuccess(false),lastEdgeReport(0),distance(0),pathTotalMs(0),pathMaxMs(0) {}
        bool sameRotation(const Ogre::Quaternion& rotation) const
        {
            const double dot=platformRotation.w*rotation.w+platformRotation.x*rotation.x+
                platformRotation.y*rotation.y+platformRotation.z*rotation.z;
            return std::fabs(dot)>0.999999;
        }
    private: Context(const Context&); Context& operator=(const Context&);
    };
    struct RequestTimer
    {
        Context& context; LARGE_INTEGER begin;
        explicit RequestTimer(Context& c):context(c) { QueryPerformanceCounter(&begin); }
        ~RequestTimer()
        {
            LARGE_INTEGER end; QueryPerformanceCounter(&end);
            const double ms=(end.QuadPart-begin.QuadPart)*1000.0/context.shared->frequency.QuadPart;
            ++context.pathMeasured; context.pathTotalMs+=ms; if(ms>context.pathMaxMs) context.pathMaxMs=ms;
        }
    private: RequestTimer(const RequestTimer&); RequestTimer& operator=(const RequestTimer&);
    };
    static __declspec(thread) Context* current=NULL;
    struct Scope
    {
        Context* previous;
        Context& context;
        explicit Scope(Context& c) : previous(current),context(c)
        { EnterCriticalSection(&context.mutex); current=&c; }
        ~Scope() { current=previous; LeaveCriticalSection(&context.mutex); }
    private: Scope(const Scope&); Scope& operator=(const Scope&);
    };
    struct Registry
    {
        CRITICAL_SECTION mutex;
        typedef std::map<HavokCharacter*,boost::shared_ptr<Context> > Members;
        Members live;
        boost::shared_ptr<Context> owner;
        volatile LONG enabled;
        Registry() : enabled(0) { InitializeCriticalSection(&mutex); }
        ~Registry() { live.clear(); owner.reset(); DeleteCriticalSection(&mutex); }
        boost::shared_ptr<Context> get() { Guard lock(mutex); return owner; }
        size_t count() { Guard lock(mutex); return live.size(); }
        void snapshot(std::vector<boost::shared_ptr<Context> >& out)
        { Guard lock(mutex); out.clear(); out.reserve(live.size()); for(Members::iterator i=live.begin();i!=live.end();++i) out.push_back(i->second); }
        std::vector<boost::shared_ptr<Context> > all() { std::vector<boost::shared_ptr<Context> > out; snapshot(out); return out; }
        boost::shared_ptr<Context> forCharacter(HavokCharacter* h)
        {
            if(!enabled || !h) return boost::shared_ptr<Context>(); Guard lock(mutex);
            const Members::iterator i=live.find(h);
            return i==live.end()?boost::shared_ptr<Context>():i->second;
        }
        void publish(const boost::shared_ptr<Context>& root,const std::vector<boost::shared_ptr<Context> >& group)
        { Guard lock(mutex); owner=root; live.clear(); for(size_t i=0;i<group.size();++i) live[group[i]->character]=group[i]; InterlockedExchange(&enabled,live.empty()?0:1); }
        void add(const boost::shared_ptr<Context>& c)
        { Guard lock(mutex); live[c->character]=c; InterlockedExchange(&enabled,1); }
        void remove(const boost::shared_ptr<Context>& c)
        {
            Guard lock(mutex);
            const Members::iterator i=live.find(c->character);
            if(i!=live.end() && i->second==c) { c->character=NULL; live.erase(i); }
            InterlockedExchange(&enabled,live.empty()?0:1);
        }
        void clear()
        { Guard lock(mutex); InterlockedExchange(&enabled,0); for(Members::iterator i=live.begin();i!=live.end();++i) i->second->character=NULL; live.clear(); owner.reset(); }
    };
    static Registry registry;
    static bool ready=false;
    static void (*releaseMotionScratch)()=NULL;
    struct CharacterScope
    {
        boost::shared_ptr<Context> owned;
        Context* previous;
        bool locked;
        explicit CharacterScope(HavokCharacter* h) : previous(current),locked(false)
        {
            if(current && current->character==h) return;
            current=NULL; owned=registry.forCharacter(h);
            if(owned)
            {
                EnterCriticalSection(&owned->mutex); locked=true;
                if(owned->character==h) current=owned.get();
            }
        }
        ~CharacterScope() { current=previous; if(locked) LeaveCriticalSection(&owned->mutex); }
    private: CharacterScope(const CharacterScope&); CharacterScope& operator=(const CharacterScope&);
    };
    inline NavMesh* Redirect(NavMesh* self)
    { if(current) { ++current->queries; return current->proxy; } return self; }

    inline bool LiveShiftPreflight(Context& c,const std::vector<Vector>& samples)
    {
        if(samples.size()<2) return false;
        Scope scope(c);
        const Vector origin=c.deck.origin();
        const int runtime=c.deck.runtimeIndex();
        std::vector<DeckProbe::Route> before; size_t hits=0;
        if(!NativeDeckProbe::Paths(c.deck,samples,before,hits)) return false;
        bool valid=true;
        try
        {
            // Exercise both a disjoint shift (exposes stale spatial bounds)
            // and repeated small steps before permitting a real passenger.
            for(int step=0;step<42;++step)
            {
                const Vector shift=step==0?Vector(1000,30,0):Vector(step*0.125,0,step*0.25);
                c.deck.translate(origin+shift-c.deck.origin());
                std::vector<Vector> moved; for(size_t i=0;i<samples.size();++i) moved.push_back(samples[i]+shift);
                std::vector<DeckProbe::Route> after; size_t movedHits=0;
                bool passed=NativeDeckProbe::Paths(c.deck,moved,after,movedHits) && c.deck.runtimeIndex()==runtime;
                if(step==0)
                    for(size_t i=0;i<samples.size();++i) { Vector oldHit; if(c.deck.closest(samples[i],oldHit)!=~0U) passed=false; }
                for(size_t i=0;i<before.size() && i<after.size();++i)
                    passed=passed && c.proxy->validateFaceKey(before[i].startKey) && c.proxy->validateFaceKey(before[i].goalKey) &&
                        DeckProbe::TranslatedRoute(before[i],after[i],shift);
                if(!passed) { valid=false; break; }
            }
        }
        catch(const std::exception& e) { valid=false; Log(std::string("DECK_LIVE_SHIFT_PREFLIGHT error=\"")+e.what()+"\""); }
        c.deck.translate(origin-c.deck.origin());
        std::vector<DeckProbe::Route> restored; size_t restoredHits=0;
        if(!NativeDeckProbe::Paths(c.deck,samples,restored,restoredHits) || c.deck.runtimeIndex()!=runtime)
            throw std::runtime_error("live native shift did not restore private navigation");
        c.liveShiftVerified=valid;
        std::ostringstream event; event<<"DECK_LIVE_SHIFT_PREFLIGHT passed="<<valid<<" runtime="<<runtime
            <<" samples="<<samples.size()<<" repeatedSteps=42 restored=1 unloadReload=0 actualWorldChanged=0"; Log(event.str());
        return valid;
    }

    inline bool LiveRigidPreflight(Context& c,const std::vector<Vector>& samples)
    {
        if(!NativeRigidApi::ready || samples.size()<2) return false;
        Scope scope(c);NativeDeckProbe::Buffer<64> original;c.deck.capturePose(original);
        const int index=c.deck.runtimeIndex();bool valid=true;
        std::vector<DeckProbe::Route> before;size_t hits=0;
        if(!NativeDeckProbe::Paths(c.deck,samples,before,hits)) return false;
        unsigned int completed=0;
        try
        {
            // Each query starts from the saved pose. Disjoint translated yaw
            // also proves the broadphase is following, not just the basis data.
            const double angles[]={0.7853981633974483,-1.5707963267948966,3.141592653589793,0.013,-0.013};
            for(int step=0;step<5;++step)
            {
                c.deck.setPose(original);
                const DeckRigid::Transform t(c.platformPosition,c.platformPosition+Vector(1000+step*50,20,500),angles[step]);
                c.deck.rigid(t);std::vector<Vector> moved;
                for(size_t i=0;i<samples.size();++i) moved.push_back(t.point(samples[i]));
                std::vector<DeckProbe::Route> after;size_t found=0;
                bool pass=NativeDeckProbe::Paths(c.deck,moved,after,found) && c.deck.runtimeIndex()==index && after.size()==before.size();
                for(size_t i=0;i<after.size() && i<before.size();++i)
                    pass=pass && after[i].startKey==before[i].startKey && after[i].goalKey==before[i].goalKey &&
                        c.proxy->validateFaceKey(before[i].startKey) && c.proxy->validateFaceKey(before[i].goalKey);
                for(size_t i=0;i<samples.size();++i) { Vector old;if(c.deck.closest(samples[i],old)!=~0U) pass=false; }
                if(!pass) { valid=false;break; }++completed;
            }
        }
        catch(const std::exception& e) { valid=false;Log(std::string("DECK_RIGID_PREFLIGHT_ERROR: ")+e.what()); }
        c.deck.setPose(original);std::vector<DeckProbe::Route> restored;size_t restoredHits=0;
        if(!NativeDeckProbe::Paths(c.deck,samples,restored,restoredHits) || c.deck.runtimeIndex()!=index)
            throw std::runtime_error("rigid preflight failed to restore private navigation");
        c.liveRigidVerified=valid;
        std::ostringstream event;event<<"DECK_RIGID_PREFLIGHT passed="<<valid<<" transforms="<<completed<<" samples="<<samples.size()
            <<" runtime="<<index<<" restored=1 actualWorldChanged=0";Log(event.str());return valid;
    }

    typedef hkArray<EdgePathNode,hkContainerHeapAllocator> EdgeArray;
    typedef int (*PublicProjectGuardFn)(NavMesh*,hkVector4f&,unsigned int&,float,int (*)(NavMesh*,hkVector4f&,unsigned int&,float));
    typedef int (*PublicClosestGuardFn)(NavMesh*,const Ogre::Vector3&,float,float,hkaiSpatialQueryHitFilter*,Ogre::Vector3&,unsigned int&,int (*)(NavMesh*,const Ogre::Vector3&,float,float,hkaiSpatialQueryHitFilter*,Ogre::Vector3&,unsigned int&));
    static PublicProjectGuardFn publicProjectGuard=NULL;
    static PublicClosestGuardFn publicClosestGuard=NULL;
    // Match the signature, including every reference/float stack argument.
    static int (*projectOriginal)(NavMesh*,hkVector4f&,unsigned int&,float)=NULL;
    inline int Project(NavMesh* n,hkVector4f& p,unsigned int& k,float limit)
    {
        NavMesh* target=Redirect(n);
        if(!current && publicProjectGuard && target==n)
            return publicProjectGuard(n,p,k,limit,projectOriginal);
        return projectOriginal(target,p,k,limit);
    }
    static bool (*validateOriginal)(const NavMesh*,unsigned int)=NULL;
    inline bool Validate(const NavMesh* n,unsigned int k) { return validateOriginal(Redirect(const_cast<NavMesh*>(n)),k); }
    static int (*closestOriginal)(NavMesh*,const Ogre::Vector3&,float,float,hkaiSpatialQueryHitFilter*,Ogre::Vector3&,unsigned int&)=NULL;
    inline int Closest(NavMesh* n,const Ogre::Vector3& p,float r,float inset,hkaiSpatialQueryHitFilter* f,Ogre::Vector3& out,unsigned int& k)
    {
        NavMesh* target=Redirect(n);
        if(!current && publicClosestGuard && target==n)
            return publicClosestGuard(n,p,r,inset,f,out,k,closestOriginal);
        return closestOriginal(target,p,r,inset,f,out,k);
    }
    static int (*fillOriginal)(NavMesh*,unsigned int,const hkVector4f&,float,EdgeCache&)=NULL;
    inline int Fill(NavMesh* n,unsigned int k,const hkVector4f& p,float r,EdgeCache& c) { return fillOriginal(Redirect(n),k,p,r,c); }
    static int (*boundaryOriginal)(NavMesh*,unsigned int,const hkVector4f&,float,EdgePathNode&)=NULL;
    inline int Boundary(NavMesh* n,unsigned int k,const hkVector4f& p,float r,EdgePathNode& e) { return boundaryOriginal(Redirect(n),k,p,r,e); }
    static bool (*stuckOriginal)(const NavMesh*,const hkVector4f&,unsigned int,float,float)=NULL;
    inline bool Stuck(const NavMesh* n,const hkVector4f& p,unsigned int k,float r,float t) { return stuckOriginal(Redirect(const_cast<NavMesh*>(n)),p,k,r,t); }
    static int (*edgesOriginal)(NavMesh*,unsigned int,int,unsigned int,EdgeArray&)=NULL;
    inline int Edges(NavMesh* n,unsigned int e,int s,unsigned int k,EdgeArray& a) { return edgesOriginal(Redirect(n),e,s,k,a); }
    static int (*connectedOriginal)(NavMesh*,const EdgePathNode&,const EdgePathNode&,int)=NULL;
    inline int Connected(NavMesh* n,const EdgePathNode& a,const EdgePathNode& b,int s) { return connectedOriginal(Redirect(n),a,b,s); }
    static int (*waterOriginal)(NavMesh*,const EdgeArray&,int,int)=NULL;
    inline int Water(NavMesh* n,const EdgeArray& a,int start,int end) { return waterOriginal(Redirect(n),a,start,end); }
    static int (*gateOriginal)(NavMesh*,const HavokCharacter*)=NULL;
    inline int Gate(NavMesh* n,const HavokCharacter* h)
    { CharacterScope scope(const_cast<HavokCharacter*>(h)); return current?0:gateOriginal(n,h); } // Exterior deck has no gates.
    static unsigned int (*faceOriginal)(const NavMesh*,const hkVector4f&,float)=NULL;
    inline unsigned int Face(const NavMesh* n,const hkVector4f& p,float t) { return faceOriginal(Redirect(const_cast<NavMesh*>(n)),p,t); }
    static int (*collisionOriginal)(NavMesh*,unsigned int,hkVector4f&,hkVector4f&,float&,unsigned int&)=NULL;
    inline int Collision(NavMesh* n,unsigned int k,hkVector4f& p,hkVector4f& m,float& out,unsigned int& outKey)
    { return collisionOriginal(Redirect(n),k,p,m,out,outKey); }

    static void (*setPathOriginal)(HavokCharacter*,HavokCharacterMessage*)=NULL;
    inline void SetPath(HavokCharacter* h,HavokCharacterMessage* message)
    {
        boost::shared_ptr<Context> c=registry.forCharacter(h);
        if(c && current!=c.get()) { Guard lock(c->mutex); ++c->staleMessages; return; }
        setPathOriginal(h,message);
    }
    // These entry points can also be called outside CharMovement::update,
    // for example animation-driven lookahead. Scope the actual owner instead
    // of ever interpreting its private face key in the global navigation world.
    static void (*updateOriginal)(HavokCharacter*,float)=NULL;
    inline void Update(HavokCharacter* h,float dt) { CharacterScope scope(h); updateOriginal(h,dt); }
    static bool (*alongOriginal)(HavokCharacter*,float)=NULL;
    inline bool Along(HavokCharacter* h,float dt) { CharacterScope scope(h); return alongOriginal(h,dt); }
    static int (*vectorOriginal)(HavokCharacter*,hkVector4f&,hkVector4f&,bool)=NULL;
    inline int PathVector(HavokCharacter* h,hkVector4f& out,hkVector4f& slow,bool pull)
    { CharacterScope scope(h); return vectorOriginal(h,out,slow,pull); }
    static int (*futureOriginal)(HavokCharacter*,float,hkVector4f&,hkVector4f&,bool)=NULL;
    inline int Future(HavokCharacter* h,float distance,hkVector4f& out,hkVector4f& dir,bool stop)
    { CharacterScope scope(h); return futureOriginal(h,distance,out,dir,stop); }
    static bool (*cacheOriginal)(HavokCharacter*,const hkVector4f&,float)=NULL;
    inline bool Cache(HavokCharacter* h,const hkVector4f& p,float r) { CharacterScope scope(h); return cacheOriginal(h,p,r); }
    static void (*resolveOriginal)(HavokCharacter*)=NULL;
    inline void Resolve(HavokCharacter* h) { CharacterScope scope(h); resolveOriginal(h); }
    static bool (*handleOriginal)(HavokCharacter*)=NULL;
    inline bool Handle(HavokCharacter* h) { CharacterScope scope(h); return handleOriginal(h); }
    static int (*existsOriginal)(NavMesh*,HavokCharacter*,const Ogre::Vector3&)=NULL;
    static int (*globalPathExistsFallback)(NavMesh*,HavokCharacter*,const Ogre::Vector3&)=NULL;
    static bool (*privateDeckPointFilter)(const Ogre::Vector3&)=NULL;
    static int (*closestPointOnlyOriginal)(NavMesh*,const Ogre::Vector3&,float,float,bool,Ogre::Vector3&)=NULL;
    static void (*notifyPathImpossibleOriginal)(void*,const hand&,const Ogre::Vector3&)=NULL;
    inline bool HasPrimaryComponent(const std::vector<int>& comps,int primary,unsigned int key)
    {
        return primary<0 || comps.empty() || DeckCharacterPolicy::FaceKeyComponent(comps,key)==primary;
    }
    inline void ResetMovementFailureState(CharMovement* m,HavokCharacter* h)
    {
        if(m)
        {
            At<int>(m,0x368)=0;
            At<unsigned char>(m,0x370)=0;
            At<int>(m,0x378)=0;
        }
        if(h && h->pathState==HavokCharacter::FAILED)
            h->pathState=HavokCharacter::NONE;
    }
    inline bool ProjectToPrimaryComponent(NativeDeckProbe::World& deck,const std::vector<int>& comps,int primary,
        const Vector& pos,Vector& outHit,unsigned int& outKey,bool allowVerticalFallback=false)
    {
        if(primary<0 || comps.empty() || !pos.finite()) return false;
        Vector hit;
        unsigned int key=deck.closest(pos,hit);
        if(key!=~0U && HasPrimaryComponent(comps,primary,key) && fabs(hit.y-pos.y)<=10.0)
        { outHit=hit; outKey=key; return true; }
        key=deck.closest(pos,hit,Vector(6.0,12.0,6.0));
        if(key!=~0U && HasPrimaryComponent(comps,primary,key) && fabs(hit.y-pos.y)<=10.0)
        { outHit=hit; outKey=key; return true; }
        static const double cosDir[8]={1.0,0.7071067811865475,0.0,-0.7071067811865475,-1.0,-0.7071067811865475,0.0,0.7071067811865475};
        static const double sinDir[8]={0.0,0.7071067811865475,1.0,0.7071067811865475,0.0,-0.7071067811865475,-1.0,-0.7071067811865475};
        static const double tightRadii[3]={2.5,5.5,9.5};
        for(int ri=0;ri<3;++ri)
        {
            double bestDistSq=1e30;
            Vector bestHit;
            unsigned int bestKey=~0U;
            for(int dir=0;dir<8;++dir)
            {
                const Vector probe(pos.x+cosDir[dir]*tightRadii[ri],pos.y,pos.z+sinDir[dir]*tightRadii[ri]);
                Vector cand;
                const unsigned int candKey=deck.closest(probe,cand,Vector(4.0,12.0,4.0));
                if(candKey==~0U || !HasPrimaryComponent(comps,primary,candKey)) continue;
                if(fabs(cand.y-pos.y)>10.0) continue;
                const double dx=cand.x-pos.x,dz=cand.z-pos.z;
                const double dSq=dx*dx+dz*dz;
                if(dSq<bestDistSq) { bestDistSq=dSq; bestHit=cand; bestKey=candKey; }
            }
            if(bestKey!=~0U) { outHit=bestHit; outKey=bestKey; return true; }
        }
        static const double wideRadii[3]={16.0,26.0,40.0};
        for(int ri=0;ri<3;++ri)
        {
            double bestDistSq=1e30;
            Vector bestHit;
            unsigned int bestKey=~0U;
            for(int dir=0;dir<8;++dir)
            {
                const Vector probe(pos.x+cosDir[dir]*wideRadii[ri],pos.y,pos.z+sinDir[dir]*wideRadii[ri]);
                Vector cand;
                const unsigned int candKey=deck.closest(probe,cand,Vector(6.0,12.0,6.0));
                if(candKey==~0U || !HasPrimaryComponent(comps,primary,candKey)) continue;
                if(fabs(cand.y-pos.y)>12.0) continue;
                const double dx=cand.x-pos.x,dz=cand.z-pos.z;
                const double dSq=dx*dx+dz*dz;
                if(dSq<bestDistSq) { bestDistSq=dSq; bestHit=cand; bestKey=candKey; }
            }
            if(bestKey!=~0U) { outHit=bestHit; outKey=bestKey; return true; }
        }
        if(allowVerticalFallback)
        {
            double bestScore=1e30;
            Vector bestHit;
            unsigned int bestKey=~0U;
            key=deck.closest(pos,hit,Vector(24.0,72.0,24.0));
            if(key!=~0U && HasPrimaryComponent(comps,primary,key) && fabs(hit.y-pos.y)<=72.0)
            {
                const double score=DeckCharacterPolicy::PrimaryRecoveryScore(pos.x,pos.y,pos.z,hit.x,hit.y,hit.z);
                if(score<bestScore) { bestScore=score; bestHit=hit; bestKey=key; }
                if(fabs(hit.y-pos.y)<=16.0) { outHit=hit; outKey=key; return true; }
            }
            static const double vertRadii[4]={10.0,22.0,38.0,56.0};
            for(int ri=0;ri<4;++ri)
            {
                for(int dir=0;dir<8;++dir)
                {
                    const Vector probe(pos.x+cosDir[dir]*vertRadii[ri],pos.y,pos.z+sinDir[dir]*vertRadii[ri]);
                    Vector cand;
                    const unsigned int candKey=deck.closest(probe,cand,Vector(12.0,72.0,12.0));
                    if(candKey==~0U || !HasPrimaryComponent(comps,primary,candKey)) continue;
                    if(fabs(cand.y-pos.y)>72.0) continue;
                    const double score=DeckCharacterPolicy::PrimaryRecoveryScore(pos.x,pos.y,pos.z,cand.x,cand.y,cand.z);
                    if(score<bestScore) { bestScore=score; bestHit=cand; bestKey=candKey; }
                }
            }
            if(bestKey!=~0U) { outHit=bestHit; outKey=bestKey; return true; }
        }
        return false;
    }

    static void (*setPositionOriginal)(HavokCharacter*,const Ogre::Vector3&,unsigned int)=NULL;
    inline void SetPosition(HavokCharacter* h,const Ogre::Vector3& pos,unsigned int faceKey)
    {
        CharacterScope scope(h);
        if(setPositionOriginal) setPositionOriginal(h,pos,faceKey);
        if(!h || !current || current->character!=h || !current->proxy || !current->shared || !current->deck.sourceReady())
            return;
        const Vector req(pos.x,pos.y,pos.z);
        if(!req.finite()) return;
        const Vector actual=Value(At<TransientSeeds::Point4>(&h->position,0))*10.0;
        const std::vector<int>& comps=current->shared->faceComponents;
        const int primary=current->shared->primaryComponent;
        const unsigned int oldFace=h->currentFace;
        const bool validFace=(oldFace!=~0U && current->proxy->validateFaceKey(oldFace));
        const bool inPrimary=validFace && HasPrimaryComponent(comps,primary,oldFace);
        if(!DeckCharacterPolicy::NeedsSetPositionFloorGuard(req.y,actual.y,validFace,inPrimary))
            return;
        try
        {
            Vector safeHit;
            unsigned int safeKey=~0U;
            if(ProjectToPrimaryComponent(current->deck,comps,primary,req,safeHit,safeKey,true) && safeKey!=~0U)
            {
                At<TransientSeeds::Point4>(&h->position,0)=Point(safeHit*0.1);
                h->currentFace=h->startingFace=safeKey;
                h->positionChanged=true;
                if(h->characterState!=HavokCharacter::FOLLOWING_PATH)
                    At<TransientSeeds::Point4>(h,0x40)=At<TransientSeeds::Point4>(&h->position,0);
                static DWORD lastSetPosGuardLog=0;
                const DWORD now=GetTickCount();
                if(static_cast<DWORD>(now-lastSetPosGuardLog)>=1000UL)
                {
                    lastSetPosGuardLog=now;
                    std::ostringstream ev;
                    ev<<"DECK_SETPOS_GUARD character="<<current->person.index<<':'<<current->person.serial
                      <<" req=("<<req.x<<','<<req.y<<','<<req.z<<")"
                      <<" actual=("<<actual.x<<','<<actual.y<<','<<actual.z<<")"
                      <<" safe=("<<safeHit.x<<','<<safeHit.y<<','<<safeHit.z<<")"
                      <<" oldFace="<<oldFace<<" safeKey="<<safeKey;
                    Log(ev.str());
                }
            }
        }
        catch(...) {}
    }
    inline void NotifyPathImpossible(void* aiTaskSystem,const hand& subj,const Ogre::Vector3& goal)
    {
        if(InterlockedCompareExchange(&registry.enabled,0,0)!=0 && aiTaskSystem)
        {
            Character* ch=At<Character*>(aiTaskSystem,0x278);
            CharMovement* m=ch?ch->getMovement():NULL;
            HavokCharacter* h=m?m->havokCharacter:NULL;
            boost::shared_ptr<Context> member=registry.forCharacter(h);
            if(member)
            {
                static DWORD lastLog=0;
                const DWORD now=GetTickCount();
                if(static_cast<DWORD>(now-lastLog)>=500UL)
                {
                    lastLog=now;
                    const uintptr_t retAddr=reinterpret_cast<uintptr_t>(_ReturnAddress());
                    const uintptr_t baseAddr=static_cast<uintptr_t>(member->api.base);
                    const uintptr_t callerRva=(retAddr>=baseAddr)?(retAddr-baseAddr):0;
                    const int failCount=m?At<int>(m,0x368):-1;
                    std::ostringstream ev;
                    ev<<"DECK_AI_PATH_IMPOSSIBLE character="<<member->person.index<<':'<<member->person.serial
                      <<" caller=0x"<<std::hex<<callerRva<<std::dec
                      <<" pathState="<<(h?static_cast<int>(h->pathState):-1)
                      <<" failCount="<<failCount
                      <<" subject="<<static_cast<int>(subj.type)<<':'<<subj.index<<':'<<subj.serial
                      <<" target=("<<goal.x<<','<<goal.y<<','<<goal.z<<") deckMembers="<<registry.count();
                    Log(ev.str());
                }
            }
        }
        if(notifyPathImpossibleOriginal) notifyPathImpossibleOriginal(aiTaskSystem,subj,goal);
    }
    inline bool ResolveDeckClosestPoint(Context& ctx,const Ogre::Vector3& p,float r,float inset,Ogre::Vector3& out,bool wasScoped)
    {
        if(!ctx.proxy || !ctx.shared || !ctx.deck.sourceReady() || !closestOriginal) return false;
        const Vector rawTarget(p.x,p.y,p.z);
        if(!rawTarget.finite()) return false;
        try
        {
            const std::vector<int>& comps=ctx.shared->faceComponents;
            const int primary=ctx.shared->primaryComponent;
            const bool hasTopology=(primary>=0 && !comps.empty());
            const float tightR=(std::min)((std::max)(r,4.0f),16.0f);
            float tryInsets[3];
            int tryCount=0;
            tryInsets[tryCount++]=inset;
            if(inset>0.6f) { tryInsets[tryCount++]=0.6f; tryInsets[tryCount++]=0.0f; }
            else if(inset>0.0f) { tryInsets[tryCount++]=0.0f; }

            Ogre::Vector3 firstOut=out;
            bool haveFirst=false;
            for(int ti=0;ti<tryCount;++ti)
            {
                unsigned int tmpKey=~0U;
                Ogre::Vector3 candOut=out;
                if(closestOriginal(ctx.proxy,p,tightR,tryInsets[ti],NULL,candOut,tmpKey)!=0 && tmpKey!=~0U)
                {
                    const Vector cv(candOut.x,candOut.y,candOut.z);
                    if(cv.finite())
                    {
                        if(!haveFirst) { firstOut=candOut; haveFirst=true; }
                        if(DeckCharacterPolicy::AcceptDeckClosestCandidate(
                               rawTarget.x,rawTarget.y,rawTarget.z,cv.x,cv.y,cv.z,
                               HasPrimaryComponent(comps,primary,tmpKey),12.0,256.0))
                        {
                            out=candOut;
                            return true;
                        }
                    }
                }
            }

            Vector hit;
            unsigned int hitKey=~0U;
            if(ProjectToPrimaryComponent(ctx.deck,comps,primary,rawTarget,hit,hitKey,false) ||
               ProjectToPrimaryComponent(ctx.deck,comps,primary,rawTarget,hit,hitKey,true))
            {
                out=Ogre::Vector3(static_cast<float>(hit.x),static_cast<float>(hit.y),static_cast<float>(hit.z));
                static DWORD lastClosestGuardLog=0;
                const DWORD now=GetTickCount();
                if((r>32.0f || fabs(out.y-p.y)>12.0f) && static_cast<DWORD>(now-lastClosestGuardLog)>=1000UL)
                {
                    lastClosestGuardLog=now;
                    std::ostringstream ev;
                    ev<<"DECK_CLOSEST_ONLY_GUARD character="<<ctx.person.index<<':'<<ctx.person.serial
                      <<" scoped="<<(wasScoped?1:0)
                      <<" req=("<<p.x<<','<<p.y<<','<<p.z<<")"
                      <<" out=("<<out.x<<','<<out.y<<','<<out.z<<")"
                      <<" key="<<hitKey<<" r="<<r<<" inset="<<inset;
                    Log(ev.str());
                }
                return true;
            }
            if(!hasTopology && haveFirst)
            {
                out=firstOut;
                return true;
            }
        }
        catch(...) {}
        return false;
    }

    inline int ClosestPointOnly(NavMesh* n,const Ogre::Vector3& p,float r,float inset,bool water,Ogre::Vector3& out)
    {
        if(current && current->proxy && current->shared && current->deck.sourceReady() && closestOriginal)
        {
            if(ResolveDeckClosestPoint(*current,p,r,inset,out,true))
                return 1;
            if(current->shared->primaryComponent>=0 && !current->shared->faceComponents.empty())
                return 0;
        }
        else if(!current && privateDeckPointFilter && privateDeckPointFilter(p))
        {
            boost::shared_ptr<Context> owner=registry.get();
            if(owner && owner->proxy && owner->shared && owner->deck.sourceReady() && closestOriginal)
            {
                Scope scope(*owner);
                if(ResolveDeckClosestPoint(*owner,p,r,inset,out,false))
                    return 1;
            }
        }
        return closestPointOnlyOriginal(n,p,r,inset,water,out);
    }
    static volatile LONG pendingFooting=0,pendingIsland=0;
    struct WorkRoute
    {
        DeckWorkRoute::Point start,end;
        Vector localGoal;
        unsigned int initialFace;
        int component;
        bool projected,assisted;
        enum Failure { INVALID_GOAL, START_MISSING, GOAL_MISSING, CACHED, NATIVE };
        Failure stage;
        DeckWorkRoute::Status status;
        WorkRoute():initialFace(~0U),component(-1),projected(false),assisted(false),stage(INVALID_GOAL),status(DeckWorkRoute::UNREACHABLE) {}
        bool find(Context& owner,const Vector& feet,const Vector& goal)
        {
            const std::vector<int>& comps=owner.shared->faceComponents;
            if(!goal.finite() || !feet.finite()) return false;
            if(owner.shared->workBounds.outside(goal,owner.deck.origin()))
            { ++owner.workRoute.outside;return false; }
            const unsigned long now=GetTickCount();
            stage=START_MISSING;
            if(!owner.workRoute.locateStart(owner.deck,comps,feet,owner.shifts,now,start,projected))
            {
                DeckWorkRoute::Footing& support=owner.workRoute.footing;
                if(!support.valid(feet,owner.shifts,now) || !owner.proxy || !owner.deck.sourceReady() ||
                   !DeckWorkRoute::validKey(comps,owner.deck.runtimeIndex(),support.point.key) ||
                   !owner.proxy->validateFaceKey(support.point.key) || owner.shared->primaryComponent<0 ||
                   !HasPrimaryComponent(comps,owner.shared->primaryComponent,support.point.key))
                { support.ask(now);InterlockedExchange(&pendingFooting,1);return false; }
                start=support.point;projected=assisted=true;
            }
            initialFace=start.key;
            const int primary=owner.shared->primaryComponent;
            if(primary>=0 && !HasPrimaryComponent(comps,primary,start.key))
            {
                DeckWorkRoute::Point main;
                if(ProjectToPrimaryComponent(owner.deck,comps,primary,feet,main.position,main.key))
                { start=main;projected=true; }
            }
            component=DeckCharacterPolicy::FaceKeyComponent(comps,start.key);
            const Ogre::Vector3 f=owner.platformRotation*Ogre::Vector3::UNIT_Z;
            const DeckWorkRoute::Pose pose(owner.platformPosition,f.x,f.z,owner.shifts);
            localGoal=pose.local(goal);
            status=DeckWorkRoute::resolve(owner.deck,owner.workRoute,comps,start,goal,pose,now,end);
            if(status==DeckWorkRoute::DIRECT || status==DeckWorkRoute::EXPANDED)
            { stage=NATIVE;return true; }
            stage=(status==DeckWorkRoute::RECENT_MISS || status==DeckWorkRoute::RECENT_FAILURE)?CACHED:GOAL_MISSING;
            return false;
        }
    };

    inline int Exists(NavMesh* n,HavokCharacter* h,const Ogre::Vector3& goal)
    {
        CharacterScope scope(h);
        if(current && h)
        {
            try
            {
                const Vector feet=Value(At<TransientSeeds::Point4>(&h->position,0))*10.0;
                WorkRoute route;
                if(route.find(*current,feet,Vector(goal.x,goal.y,goal.z))) return 1;
                if(route.status==DeckWorkRoute::RECENT_MISS || route.status==DeckWorkRoute::RECENT_FAILURE) return 0;
                const unsigned int ka=route.start.key,kb=route.end.key;
                static DWORD lastExistsMissLog=0;
                const DWORD nowMs=GetTickCount();
                if(static_cast<DWORD>(nowMs-lastExistsMissLog)>=1000UL)
                {
                    lastExistsMissLog=nowMs;
                    std::ostringstream me;
                    me<<"DECK_CHARACTER_EXISTS_MISS character="<<current->person.index<<':'<<current->person.serial
                      <<" ka="<<ka<<" goal=("<<goal.x<<','<<goal.y<<','<<goal.z<<") kb="<<kb;
                    Log(me.str());
                }
                return 0;
            }
            catch(...) { return 0; }
        }
        const int native=existsOriginal(n,h,goal);
        if(native!=0) return native;
        if(globalPathExistsFallback && h) return globalPathExistsFallback(n,h,goal);
        return 0;
    }
    static int (*sightOriginal)(NavMesh*,HavokCharacter*,const Ogre::Vector3&)=NULL;
    inline int Sight(NavMesh* n,HavokCharacter* h,const Ogre::Vector3& goal)
    { CharacterScope scope(h); return sightOriginal(Redirect(n),h,goal); }
    static int (*sightPairOriginal)(NavMesh*,HavokCharacter*,HavokCharacter*)=NULL;
    inline int SightPair(NavMesh* n,HavokCharacter* a,HavokCharacter* b)
    {
        if(!a || !b) return sightPairOriginal(n,a,b);
        boost::shared_ptr<Context> da=registry.forCharacter(a);
        boost::shared_ptr<Context> db=registry.forCharacter(b);
        if(!da && !db) return sightPairOriginal(n,a,b);
        if(da && db && da->shared==db->shared)
        {
            CharacterScope scope(a);
            return sightPairOriginal(Redirect(n),a,b);
        }
        HavokCharacter* deckChar=da?a:b;
        HavokCharacter* otherChar=da?b:a;
        const Vector deckPos=Value(At<TransientSeeds::Point4>(&deckChar->position,0))*10.0;
        const Vector otherPos=Value(At<TransientSeeds::Point4>(&otherChar->position,0))*10.0;
        if(!deckPos.finite() || !otherPos.finite() || fabs(deckPos.y-otherPos.y)>96.0)
            return 1;
        CharacterScope scope(deckChar);
        if(!current || !current->proxy || !sightOriginal) return 1;
        if(!current->proxy->validateFaceKey(deckChar->currentFace)) return -1;
        return sightOriginal(current->proxy,deckChar,
            Ogre::Vector3(static_cast<float>(otherPos.x),static_cast<float>(otherPos.y),static_cast<float>(otherPos.z)));
    }
    // Destination setup and ground resolution also run outside update (AI,
    // paused updates and body actions). Keep their private keys in this world.
    inline void Request(HavokCharacter* h,const Ogre::Vector3& goal,int priority);
    static void (*destinationOriginal)(CharMovement*,const Ogre::Vector3&,UpdatePriority,bool)=NULL;
    inline void Destination(CharMovement* m,const Ogre::Vector3& p,UpdatePriority priority,bool vertical)
    {
        HavokCharacter* h=m?m->havokCharacter:NULL;
        CharacterScope scope(h);
        if(current && m && h)
        {
            const int failCount=At<int>(m,0x368);
            if(h->pathState==HavokCharacter::FAILED || failCount>=1)
                ResetMovementFailureState(m,h);
        }
        destinationOriginal(m,p,priority,vertical);
        if(current && m && h && privateDeckPointFilter && privateDeckPointFilter(p))
        {
            if(At<unsigned char>(m,0x370)!=0)
            {
                ResetMovementFailureState(m,h);
                if(h->pathState!=HavokCharacter::COMPLETE)
                    Request(h,p,2);
            }
        }
    }
    static bool (*groundOriginal)(CharMovement*)=NULL;
    static bool (*coherentGround)(Context&,CharMovement*)=NULL;
    static bool (*publicGround)(CharMovement*,const char*)=NULL;
    inline bool Ground(CharMovement* m)
    {
        CharacterScope scope(m->havokCharacter);
        const bool native=groundOriginal(m);
        if(current && coherentGround)
        {
            try { return coherentGround(*current,m) || native; }
            catch(const std::exception&) { return native; }
        }
        if(!current && publicGround && publicGround(m,"ground")) return true;
        return native;
    }
    static void (*shutdownOriginal)(NavMesh*)=NULL;
    inline void Shutdown(NavMesh* n)
    {
        // Release private Havok allocations before the game's navigation memory
        // router is torn down, including exiting without returning to the menu.
        boost::shared_ptr<Context> context=registry.get();
        if(context)
        {
            { Guard lock(context->mutex); if(releaseMotionScratch) releaseMotionScratch(); registry.clear(); }
            context.reset();
            Log("DECK_CHARACTER_WORLD_SHUTDOWN: private world released before native navigation shutdown");
        }
        shutdownOriginal(n);
    }
    struct Message
    {
        const NativeDeckProbe::Api& api;
        NativeDeckProbe::Buffer<0xA0> storage;
        explicit Message(const NativeDeckProbe::Api& a) : api(a)
        { At<int>(storage.data,0x8C)=static_cast<int>(0x80000000U); }
        ~Message()
        {
            NativeDeckProbe::Array<EdgePathNode>& array=At<NativeDeckProbe::Array<EdgePathNode> >(storage.data,0x80);
            if(array.capacity>=0 && array.data)
            {
                // Native hkArray uses the global container heap, not the TLS
                // object allocator. setPath copies; it does not steal the array.
                hkMemoryAllocator& heap=*reinterpret_cast<hkMemoryAllocator*>(api.base+0x21044D8);
                heap.bufFree(array.data,(array.capacity&0x3FFFFFFF)*sizeof(EdgePathNode));
            }
        }
    private: Message(const Message&); Message& operator=(const Message&);
    };
    static_assert(sizeof(NavMesh)==0x2C0 && sizeof(EdgePathNode)==0x40 && sizeof(HavokCharacter)==0x190,"verified native routing layouts");
    static_assert(__alignof(hkVector4f)==16 && __alignof(EdgePathNode)==16 && __alignof(EdgeCache)==16,
        "native character vector and edge-cache alignment");
    inline void RunNativePath(const Context& c,const Vector& a,const Vector& b,unsigned int ka,unsigned int kb,
        float diameter,NativeDeckProbe::NativeOutput& out)
    {
        NativeDeckProbe::NativeInput input(c.api,1);
        void* raw=input.storage.data;
        At<TransientSeeds::Point4>(raw,0x10)=Point(a*0.1);
        *At<TransientSeeds::Point4*>(raw,0x20)=Point(b*0.1);
        At<unsigned int>(raw,0x30)=ka;
        *At<unsigned int*>(raw,0x38)=kb;
        At<int>(raw,0x48)=100000;
        At<float>(raw,0x4C)=diameter;
        At<TransientSeeds::Point4>(raw,0x60)=Point(Vector(0,1,0));
        At<unsigned char>(raw,0x81)|=1;
        At<unsigned char>(raw,0x82)=3;
        At<unsigned char>(raw,0x83)=0;
        c.api.fn<void(*)(const void*,const void*,void*)>(0xCE56D0)(At<void*>(c.deck.nativeWorld(),0x20),raw,&out.output);
    }
    static void (*requestOriginal)(HavokCharacter*,const Ogre::Vector3&,int)=NULL;
    inline void Request(HavokCharacter* h,const Ogre::Vector3& goal,int priority)
    {
        // A callback can arrive after individual disembarkation, or be nested
        // inside a different passenger's update. Scope the actual owner first.
        CharacterScope routing(h);
        boost::shared_ptr<Context> c=registry.forCharacter(h);
        if(!c || current!=c.get() || c->character!=h) { requestOriginal(h,goal,priority); return; }
        Scope scope(*c);
        RequestTimer measured(*c);
        ++c->requests;
        const Vector start=Value(At<TransientSeeds::Point4>(&h->position,0))*10.0;
        const Vector rawTarget(goal.x,goal.y,goal.z);
        Vector target=rawTarget,routeStart=start;
        Vector a,b; unsigned int ka=~0U,kb=~0U; int nativeStatus=-1,nativePoints=-1;
        WorkRoute route;
        try
        {
            const bool found=route.find(*c,start,rawTarget);
            a=route.start.position;ka=route.start.key;b=route.end.position;kb=route.end.key;
            if(route.initialFace!=~0U)
            {
                const std::vector<int>& comps=c->shared->faceComponents;
                const int startComp=route.component;
                const Vector& localTarget=route.localGoal;
                if(!found)
                {
                    if(route.status==DeckWorkRoute::RECENT_MISS || route.status==DeckWorkRoute::RECENT_FAILURE)
                        throw std::runtime_error("endpoint cached unreachable on deck");
                    if(priority>0 && route.stage==WorkRoute::GOAL_MISSING)
                    {
                        const Ogre::Vector3 f=c->platformRotation*Ogre::Vector3::UNIT_Z;
                        const DeckWorkRoute::Pose pose(c->platformPosition,f.x,f.z,c->shifts);
                        const bool valid=pose.valid() && ka==h->currentFace && ka==route.initialFace &&
                            DeckWorkRoute::validKey(comps,c->deck.runtimeIndex(),kb) &&
                            DeckCharacterPolicy::OnSurface(start,a) && DeckCharacterPolicy::OnSurface(rawTarget,b);
                        if(valid && c->routeIsland.reject(ka,startComp,DeckCharacterPolicy::FaceKeyComponent(comps,kb),
                            c->shared->primaryComponent,pose.local(start),c->shared->navChildFingerprint,GetTickCount()))
                            InterlockedExchange(&pendingIsland,1);
                        if(!valid) c->routeIsland.cancel();
                    }
                    throw std::runtime_error("endpoint outside independent deck");
                }
                if(route.projected) routeStart=a;
                if(route.initialFace!=ka)
                {
                    static DWORD lastEscapeLog=0;
                    const DWORD nowMs=GetTickCount();
                    if(static_cast<DWORD>(nowMs-lastEscapeLog)>=1000UL)
                    {
                        lastEscapeLog=nowMs;
                        std::ostringstream eev;
                        eev<<"DECK_CHARACTER_ISLAND_ESCAPE character="<<c->person.index<<':'<<c->person.serial
                           <<" oldKey="<<route.initialFace<<" newKey="<<ka;
                        Log(eev.str());
                    }
                }
                const bool usedExpandedSnap=route.status==DeckWorkRoute::EXPANDED;
                if(usedExpandedSnap) target=b;
                if(!(h->radius>0 && h->radius<10)) throw std::runtime_error("character native radius rejected");
                c->api.allocator(); // Reject an AI/UI thread without a native Havok router before calling native constructors.
                NativeDeckProbe::NativeOutput output(c->api),gentleInsetOutput(c->api),midInsetOutput(c->api),
                    wideInsetOutput(c->api),gentleStartInsetOutput(c->api),startInsetOutput(c->api),gentleRetryOutput(c->api),
                    retryOutput(c->api),gentleZeroOutput(c->api),zeroOutput(c->api),insetOutput(c->api);
                NativeDeckProbe::NativeOutput* activeOutput=&output;
                bool usedInset=false,usedZeroRadius=false;
                // 1) Full radius at perimeter point b first so workers stand close enough for AI::isWithinChoppingRange.
                RunNativePath(*c,a,b,ka,kb,h->radius,output);
                // 2) Try tiered interior insets at full radius before shrinking radius below h->radius.
                bool haveGentleInset=false;
                Vector gentleB=b;
                unsigned int gentleKey=kb;
                if(activeOutput->output.status!=1 && closestOriginal && c->proxy)
                {
                    struct InsetTier { float searchR,inset,maxShiftSq; };
                    static const InsetTier kTiers[3]={{3.5f,0.60f,9.0f},{7.0f,2.50f,36.0f},{10.0f,4.20f,81.0f}};
                    NativeDeckProbe::NativeOutput* tierOutputs[3]={&gentleInsetOutput,&midInsetOutput,&wideInsetOutput};
                    const Ogre::Vector3 queryPos(static_cast<float>(b.x),static_cast<float>(b.y),static_cast<float>(b.z));
                    for(int ti=0;ti<3;++ti)
                    {
                        Ogre::Vector3 insetOut=queryPos;
                        unsigned int insetKey=~0U;
                        if(closestOriginal(c->proxy,queryPos,kTiers[ti].searchR,kTiers[ti].inset,NULL,insetOut,insetKey)==0 ||
                            insetKey==~0U || !DeckCharacterPolicy::FaceKeysConnected(comps,ka,insetKey)) continue;
                        const Vector iv(insetOut.x,insetOut.y,insetOut.z);
                        if(!iv.finite() || (iv-b).dot(iv-b)>kTiers[ti].maxShiftSq || fabs(iv.y-b.y)>6.0 ||
                            !DeckChildMotion::ElevatedTargetAccepted(rawTarget.x,rawTarget.y,rawTarget.z,iv.x,iv.y,iv.z,1296.0,-10.0,36.0))
                            continue;
                        if(!haveGentleInset) { gentleB=iv; gentleKey=insetKey; haveGentleInset=true; }
                        RunNativePath(*c,a,iv,ka,insetKey,h->radius,*tierOutputs[ti]);
                        if(tierOutputs[ti]->output.status==1)
                        {
                            b=iv; kb=insetKey; target=iv; activeOutput=tierOutputs[ti]; usedInset=true;
                            break;
                        }
                    }
                    // If b insets still fail at full radius, try 2-tier start insets at full radius before shrinking radius.
                    if(activeOutput->output.status!=1)
                    {
                        struct StartInsetTier { float searchR,inset,maxShiftSq,maxDy; };
                        static const StartInsetTier kStartTiers[2]={{3.5f,0.60f,9.0f,1.5f},{6.0f,2.50f,25.0f,2.5f}};
                        NativeDeckProbe::NativeOutput* startOutputs[2]={&gentleStartInsetOutput,&startInsetOutput};
                        const Ogre::Vector3 startQueryPos(static_cast<float>(a.x),static_cast<float>(a.y),static_cast<float>(a.z));
                        const Vector& dst=haveGentleInset?gentleB:b;
                        const unsigned int dstKey=haveGentleInset?gentleKey:kb;
                        for(int si=0;si<2;++si)
                        {
                            Ogre::Vector3 insetAOut=startQueryPos;
                            unsigned int insetAKey=~0U;
                            if(closestOriginal(c->proxy,startQueryPos,kStartTiers[si].searchR,kStartTiers[si].inset,NULL,insetAOut,insetAKey)!=0 &&
                                insetAKey!=~0U && DeckCharacterPolicy::FaceKeysConnected(comps,ka,insetAKey))
                            {
                                const Vector ia(insetAOut.x,insetAOut.y,insetAOut.z);
                                if(ia.finite() && (ia-a).dot(ia-a)<=kStartTiers[si].maxShiftSq && fabs(ia.y-a.y)<=kStartTiers[si].maxDy)
                                {
                                    RunNativePath(*c,ia,dst,insetAKey,dstKey,h->radius,*startOutputs[si]);
                                    if(startOutputs[si]->output.status==1)
                                    {
                                        a=ia; ka=insetAKey; routeStart=ia;
                                        if(haveGentleInset) { b=gentleB; kb=gentleKey; target=gentleB; usedInset=true; }
                                        activeOutput=startOutputs[si];
                                        break;
                                    }
                                }
                            }
                        }
                    }
                }
                // 3) Reduced radius 0.15f at gentle inset (preferred) or b.
                if(activeOutput->output.status!=1 && h->radius>0.15f)
                {
                    if(haveGentleInset)
                    {
                        RunNativePath(*c,a,gentleB,ka,gentleKey,0.15f,gentleRetryOutput);
                        if(gentleRetryOutput.output.status==1)
                        {
                            b=gentleB; kb=gentleKey; target=gentleB; activeOutput=&gentleRetryOutput; usedInset=true;
                        }
                    }
                    if(activeOutput->output.status!=1)
                    {
                        RunNativePath(*c,a,b,ka,kb,0.15f,retryOutput);
                        if(retryOutput.output.status==1) activeOutput=&retryOutput;
                    }
                }
                // 4) Zero-radius fallback at gentle inset (preferred) or b.
                if(activeOutput->output.status!=1)
                {
                    if(haveGentleInset)
                    {
                        RunNativePath(*c,a,gentleB,ka,gentleKey,0.0f,gentleZeroOutput);
                        if(gentleZeroOutput.output.status==1)
                        {
                            b=gentleB; kb=gentleKey; target=gentleB; activeOutput=&gentleZeroOutput; usedInset=true; usedZeroRadius=true;
                        }
                    }
                    if(activeOutput->output.status!=1)
                    {
                        RunNativePath(*c,a,b,ka,kb,0.0f,zeroOutput);
                        if(zeroOutput.output.status==1) { activeOutput=&zeroOutput; usedZeroRadius=true; }
                    }
                }
                // 5) Wider 1.25f interior inset fallback for expanded snaps.
                if(activeOutput->output.status!=1 && usedExpandedSnap && closestOriginal && c->proxy)
                {
                    const float insetWorld=1.25f;
                    const Ogre::Vector3 queryPos(static_cast<float>(b.x),static_cast<float>(b.y),static_cast<float>(b.z));
                    Ogre::Vector3 insetOut=queryPos;
                    unsigned int insetKey=~0U;
                    if(closestOriginal(c->proxy,queryPos,4.0f,insetWorld,NULL,insetOut,insetKey)!=0 &&
                        insetKey!=~0U && DeckCharacterPolicy::FaceKeysConnected(comps,ka,insetKey))
                    {
                        const Vector iv(insetOut.x,insetOut.y,insetOut.z);
                        if(iv.finite() && (iv-b).dot(iv-b)<=64.0 &&
                            DeckChildMotion::ElevatedTargetAccepted(rawTarget.x,rawTarget.y,rawTarget.z,iv.x,iv.y,iv.z,1296.0,-10.0,36.0))
                        {
                            RunNativePath(*c,a,iv,ka,insetKey,0.0f,insetOutput);
                            if(insetOutput.output.status==1)
                            {
                                b=iv; kb=insetKey; target=iv; activeOutput=&insetOutput; usedInset=true;
                            }
                        }
                    }
                }
                DeckProbe::Route validation; validation.startKey=ka; validation.goalKey=kb; validation.status=activeOutput->output.status;
                const NativeDeckProbe::Array<NativeDeckProbe::PathPoint>& points=activeOutput->output.points;
                nativeStatus=activeOutput->output.status; nativePoints=points.count;
                if(points.count<0 || points.count>4096 || points.count>(points.capacity&0x3FFFFFFF) || (points.count && !points.data))
                {
                    c->workRoute.failures.recordFailure(localTarget,startComp,static_cast<unsigned long>(GetTickCount()),ka);
                    throw std::runtime_error("path point count rejected");
                }
                for(int i=0;i<points.count;++i) validation.points.push_back(Value(points.data[i].position)*10.0);
                if(!DeckProbe::ValidateRoute(validation,routeStart,target))
                {
                    c->workRoute.failures.recordFailure(localTarget,startComp,static_cast<unsigned long>(GetTickCount()),ka);
                    throw std::runtime_error("private native path rejected");
                }
                if(DeckCharacterPolicy::UnsafeRaisedSnap(usedExpandedSnap,usedZeroRadius,start.y,rawTarget.y,b.y))
                {
                    c->workRoute.failures.recordFailure(localTarget,startComp,static_cast<unsigned long>(GetTickCount()),ka);
                    throw std::runtime_error("zero radius snap above both endpoints");
                }
                Message message(c->api); void* raw=message.storage.data;
                At<int>(raw,0x28)=2; At<unsigned int>(raw,0x38)=ka;
                At<TransientSeeds::Point4>(raw,0x40)=Point(a*0.1); At<TransientSeeds::Point4>(raw,0x50)=Point(b*0.1);
                // Same native edge conversion as the game worker. HavokCharacter
                // consumes corridor edges and its separate goal, not path points.
                c->proxy->createEdgePath(ka,*reinterpret_cast<hkArray<unsigned int,hkContainerHeapAllocator>*>(&activeOutput->output.edges),
                    At<EdgeArray>(raw,0x80));
                h->currentFace=ka;
                setPathOriginal(h,reinterpret_cast<HavokCharacterMessage*>(raw));
                if(h->pathState!=HavokCharacter::COMPLETE) throw std::runtime_error("native character refused corridor");
                if(priority>0 || startComp==c->shared->primaryComponent || ka!=kb) c->routeIsland.cancel();
                ++c->accepted;
                if(route.assisted) ++c->workRoute.stats.assisted;
                const DWORD now=GetTickCount();
                if(c->accepted<=3 || now-c->lastAcceptedLog>=1000)
                {
                    c->lastAcceptedLog=now;
                    std::ostringstream event; event<<"DECK_CHARACTER_PATH accepted=1 character="<<c->person.index<<':'<<c->person.serial
                        <<" requests="<<c->requests<<" edges="<<h->currentPath.m_size<<" points="<<points.count
                        <<" radiusNative="<<h->radius<<" startKey="<<ka<<" goalKey="<<kb<<" priority="<<priority
                        <<" startY="<<start.y<<" requestedY="<<rawTarget.y<<" surfaceY="<<b.y
                        <<" component="<<startComp<<" supportedStart="<<route.assisted<<" goalSearches="<<c->workRoute.searches
                        <<" goalReused="<<c->workRoute.reused<<" goalReprojected="<<c->workRoute.reprojected<<" outside="<<c->workRoute.outside
                        <<" snapped="<<(usedExpandedSnap?1:0)<<" inset="<<(usedInset?1:0)<<" zeroRadius="<<(usedZeroRadius?1:0);
                    Log(event.str());
                }
            }
            else
            {
                throw std::runtime_error(route.stage==WorkRoute::START_MISSING?
                    "start outside independent deck":"invalid or external goal");
            }
        }
        catch(const std::exception& e)
        {
            if(route.stage!=WorkRoute::GOAL_MISSING && route.stage!=WorkRoute::CACHED) c->routeIsland.cancel();
            DeckWorkRoute::RouteStats& stats=c->workRoute.stats;
            switch(route.stage)
            {
            case WorkRoute::START_MISSING: ++stats.startMiss;break;
            case WorkRoute::GOAL_MISSING: ++stats.goalMiss;break;
            case WorkRoute::CACHED: ++stats.cachedMiss;break;
            case WorkRoute::INVALID_GOAL: ++stats.invalidGoal;break;
            default: ++stats.nativeFail;break;
            }
            ++c->rejected; h->clearPath(); h->pathState=HavokCharacter::FAILED;
            // Failed external jobs may retry every frame. Keep exact counters,
            // but limit detailed formatting/writes after the first failures.
            const DWORD now=GetTickCount();
            if(c->rejected>3 && now-c->lastRejectionLog<1000) { ++c->suppressedRejections; return; }
            c->lastRejectionLog=now;
            std::ostringstream event; event<<"DECK_CHARACTER_PATH accepted=0 character="<<c->person.index<<':'<<c->person.serial
                <<" request="<<c->requests<<" priority="<<priority<<" start=("<<start.x<<','<<start.y<<','<<start.z
                <<") goal=("<<target.x<<','<<target.y<<','<<target.z<<") startKey="<<ka<<" goalKey="<<kb
                <<" currentFace="<<h->currentFace<<" supportedStart="<<route.assisted
                <<" startProjectionError="<<(ka==~0U?-1:(start-a).dot(start-a))
                <<" goalProjectionError="<<(kb==~0U?-1:(target-b).dot(target-b))
                <<" nativeStatus="<<nativeStatus<<" points="<<nativePoints<<" shifts="<<c->shifts<<" suppressed="<<c->suppressedRejections<<" reason=\""<<e.what()<<'"'; Log(event.str());
            c->suppressedRejections=0;
        }
    }
    #include "NativeDeckCharacterSignatures.inc"
}
