// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "NativeTerrainAbi.h"
#include "NativeVehicleCollision.h"
#include "LandingGeometry.h"
// Read-only, per-request capture. No collision flags, terrain samples, scene
// registration, actors or global navigation are modified by this adapter.
namespace NativeTerrainQuery
{
    using MovementControls::Vector;
    static bool ready=false;
    static intptr_t coreBase=0;
    static bool (*readable)(const void*,size_t)=NULL;
    inline bool Install(bool (*matches)(intptr_t,size_t,unsigned int),bool (*span)(const void*,size_t),void (*log)(const std::string&))
    {
        coreBase=reinterpret_cast<intptr_t>(GetModuleHandleW(L"PhysXCore64.dll"));readable=span;ready=false;
        if(!coreBase || !span || !NativeVehicleCollision::terrainReady) return false;
        for(unsigned int i=0;i<sizeof(NativeTerrainAbi::contracts)/sizeof(NativeTerrainAbi::contracts[0]);++i)
        {
            const NativeTerrainAbi::Contract& c=NativeTerrainAbi::contracts[i];
            if(!matches(coreBase+c.rva,c.length,c.hash) ||
                *reinterpret_cast<const intptr_t*>(coreBase+NativeTerrainAbi::ShapeVtable+c.slot)!=coreBase+c.rva)
            { log("VEHICLE_TERRAIN_QUERY_DISABLED runtime vtable or body mismatch");return false; }
        }
        ready=true;log("VEHICLE_TERRAIN_QUERY_READY exactNativeTerrain=1 worldTriangles=1 callbackSlot180Verified=1 maxRegions16=1 maxTriangles16384=1 perFrame128=1 readonly=1");return true;
    }
    inline bool Shape(void* shape)
    { return shape && readable && readable(shape,sizeof(void*)) &&
        *reinterpret_cast<const intptr_t*>(shape)==coreBase+NativeTerrainAbi::ShapeVtable; }
    struct Region
    {
        int x,z;ZoneMap* zone;TerrainSector* sector;void* actor;void* shape;Vector position;
    };
    class Capture
    {
        std::vector<Region> regions;
        std::vector<LandingGeometry::Triangle> triangles;
        NativeTerrainAbi::Indices<LandingGeometry::TERRAIN_LIMIT> indices;
        NativeTerrainAbi::Bounds bounds;
        unsigned int regionIndex,triangleIndex;LONG epoch;bool queryStarted,complete;
        Capture(const Capture&);Capture& operator=(const Capture&);
    public:
        LandingGeometry::Terrain terrain;
        Capture():regionIndex(0),triangleIndex(0),epoch(-1),queryStarted(false),complete(false) {}
        void clear()
        {
            regions.clear();triangles.clear();terrain.clear();indices.count=0;indices.complete=true;
            regionIndex=triangleIndex=0;queryStarted=complete=false;epoch=-1;
        }
        void begin(const LandingGeometry::Bounds& footprint)
        {
            clear();
            if(!ready || !ou || !ou->zoneMgr || !ou->physics || !ou->physics->queuesAreClearMT() ||
                !_finite(footprint.x0) || !_finite(footprint.x1) || !_finite(footprint.z0) || !_finite(footprint.z1) ||
                footprint.x0>footprint.x1 || footprint.z0>footprint.z1 ||
                footprint.x1-footprint.x0>4000 || footprint.z1-footprint.z0>4000) throw std::runtime_error("landing terrain request invalid");
            bounds.minimum.x=static_cast<float>(footprint.x0-3);bounds.minimum.z=static_cast<float>(footprint.z0-3);bounds.minimum.y=-100000;
            bounds.maximum.x=static_cast<float>(footprint.x1+3);bounds.maximum.z=static_cast<float>(footprint.z1+3);bounds.maximum.y=100000;
            ZoneMap* a=ou->zoneMgr->getZoneMap(Ogre::Vector3(bounds.minimum.x,0,bounds.minimum.z));
            ZoneMap* b=ou->zoneMgr->getZoneMap(Ogre::Vector3(bounds.maximum.x,0,bounds.maximum.z));
            if(!a || !b) throw std::runtime_error("landing terrain regions unavailable");
            const int x0=(std::min)(a->coordinates.x,b->coordinates.x),x1=(std::max)(a->coordinates.x,b->coordinates.x),
                z0=(std::min)(a->coordinates.y,b->coordinates.y),z1=(std::max)(a->coordinates.y,b->coordinates.y);
            if(x1-x0>15 || z1-z0>15 || (x1-x0+1)*(z1-z0+1)>16) throw std::runtime_error("landing terrain region capacity");
            epoch=InterlockedCompareExchange(&NativeVehicleCollision::physicalEpoch,0,0);
            for(int x=x0;x<=x1;++x) for(int z=z0;z<=z1;++z)
            {
                Region r;r.x=x;r.z=z;r.zone=ou->zoneMgr->getZoneMap(x,z);
                if(!r.zone || !r.zone->isLoadedMT() || !r.zone->terrainCollision) throw std::runtime_error("landing terrain not fully loaded");
                r.sector=r.zone->terrainCollision;r.actor=NativeDeckProbe::At<void*>(r.sector,0x70);
                if(!r.actor) throw std::runtime_error("landing terrain actor unavailable");
                NativeVehicleCollision::Method(r.actor,0x98);NativeVehicleCollision::Method(r.actor,0xA0);
                const unsigned int count=reinterpret_cast<unsigned int(*)(void*)>((*reinterpret_cast<void***>(r.actor))[0x98/8])(r.actor);
                void*const* shapes=reinterpret_cast<void*const*(*)(void*)>((*reinterpret_cast<void***>(r.actor))[0xA0/8])(r.actor);
                if(count!=1 || !shapes || !Shape(shapes[0])) throw std::runtime_error("landing terrain concrete shape identity rejected");
                r.shape=shapes[0];NativeVehicleCollision::Candidates candidates;candidates.add(r.shape);
                NativeVehicleCollision::Narrow query(ou->physics,candidates);
                if(!query.terrain(0) || query.incomplete()) throw std::runtime_error("landing upright terrain proof failed");
                r.position=NativePlatformMotion::Position(r.actor);regions.push_back(r);
            }
        }
        bool unchanged() const
        {
            if(!ready || epoch!=InterlockedCompareExchange(&NativeVehicleCollision::physicalEpoch,0,0) || !ou || !ou->zoneMgr ||
                !ou->physics || !ou->physics->queuesAreClearMT()) return false;
            for(size_t i=0;i<regions.size();++i)
            {
                const Region& r=regions[i];ZoneMap* current=ou->zoneMgr->getZoneMap(r.x,r.z);
                if(current!=r.zone || !current->isLoadedMT() || current->terrainCollision!=r.sector ||
                    NativeDeckProbe::At<void*>(r.sector,0x70)!=r.actor || !Shape(r.shape) ||
                    !DeckCharacterPolicy::SamePlatformPose(r.position,NativePlatformMotion::Position(r.actor))) return false;
            }
            return !regions.empty();
        }
        bool owns(const void* shape) const
        { for(size_t i=0;i<regions.size();++i) if(regions[i].shape==shape) return true;return false; }
        bool done() const { return complete; }
        unsigned int count() const { return static_cast<unsigned int>(triangles.size()); }
        // Caller holds the existing physics gate. One region query and at most
        // 128 triangles per frame; every callback is bounded before copying.
        void advance()
        {
            if(complete) return;if(!unchanged()) throw std::runtime_error("landing terrain changed during capture");
            if(regionIndex>=regions.size())
            {
                terrain.assign(triangles);complete=true;return;
            }
            const Region& r=regions[regionIndex];
            if(!queryStarted)
            {
                indices.count=0;indices.complete=true;triangleIndex=0;
                reinterpret_cast<NativeTerrainAbi::Query>((*reinterpret_cast<void***>(r.shape))[NativeTerrainAbi::REPORT_SLOT/8])(
                    r.shape,bounds,NativeTerrainAbi::WORLD_SPACE,&indices);
                if(!indices.complete) throw std::runtime_error("landing terrain triangle report capacity");
                queryStarted=true;
            }
            for(unsigned int work=0;work<512 && triangleIndex<indices.count;++work,++triangleIndex)
            {
                NativeTerrainAbi::Triangle t;unsigned int flags=0;
                const unsigned int present=reinterpret_cast<NativeTerrainAbi::GetTriangle>(
                    (*reinterpret_cast<void***>(r.shape))[NativeTerrainAbi::TRIANGLE_SLOT/8])(
                        r.shape,t,NULL,&flags,indices.values[triangleIndex],true,true);
                if(!present) continue; // Native hole triangles have no solid surface.
                if(triangles.size()>=LandingGeometry::TERRAIN_LIMIT) throw std::runtime_error("landing total terrain triangle capacity");
                const LandingGeometry::Triangle value(Vector(t.vertices[0].x,t.vertices[0].y,t.vertices[0].z),
                    Vector(t.vertices[1].x,t.vertices[1].y,t.vertices[1].z),Vector(t.vertices[2].x,t.vertices[2].y,t.vertices[2].z));
                if(!LandingGeometry::Valid(value)) throw std::runtime_error("landing terrain output geometry invalid");
                triangles.push_back(value);
            }
            if(triangleIndex==indices.count) { ++regionIndex;queryStarted=false; }
        }
    };
    struct LandingQuery : NativeVehicleCollision::Narrow
    {
        const Capture* permit;const Capture* deckPermit;
        LandingQuery(PhysicsInterface* p,const NativeVehicleCollision::Candidates& c,const Capture* allowed=NULL,const Capture* deckAllowed=NULL)
            :NativeVehicleCollision::Narrow(p,c),permit(allowed),deckPermit(deckAllowed) {}
        bool overlap(unsigned int index,const VehicleCollision::Box& box)
        {
            if(index<candidates.count && ((permit && permit->owns(candidates.shapes[index])) || (deckPermit && deckPermit->owns(candidates.shapes[index])))) return false;
            return NativeVehicleCollision::Narrow::overlap(index,box);
        }
        bool sweep(unsigned int index,const VehicleCollision::Box& box,const Vector& motion)
        {
            if(permit && VehicleCollision::RisingOnly(motion*-1,0) && index<candidates.count && permit->owns(candidates.shapes[index])) return false;
            if(deckPermit && index<candidates.count && deckPermit->owns(candidates.shapes[index])) return false;
            return NativeVehicleCollision::Narrow::sweep(index,box,motion);
        }
    };
    // Optional long-range climb predictor cannot infer a terrain mountain from
    // the heightfield's whole-sector AABB. Actual deck-based hard/braking guards
    // below retain terrain protection; this filter grants no movement permit.
    struct ForecastQuery : NativeVehicleCollision::Narrow
    {
        ForecastQuery(PhysicsInterface* p,const NativeVehicleCollision::Candidates& c):NativeVehicleCollision::Narrow(p,c) {}
        bool overlap(unsigned int i,const VehicleCollision::Box& box)
        { if(terrain(i)) return false;return NativeVehicleCollision::Narrow::overlap(i,box); }
        bool sweep(unsigned int i,const VehicleCollision::Box& box,const Vector& motion)
        { if(terrain(i)) return false;return NativeVehicleCollision::Narrow::sweep(i,box,motion); }
    };
}
