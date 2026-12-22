// SPDX-License-Identifier: GPL-3.0-or-later
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <Windows.h>
#include "NxPhysicsSDK.h"
#include "NxScene.h"
#include "NxSceneDesc.h"
#include "NxActor.h"
#include "NxShape.h"
#include "NxBoxShapeDesc.h"
#include "NxRay.h"
#include "DeckSceneProbe.h"
#include "DeckSurface.h"
#include "DeckCargo.h"
#include "NxBoxShape.h"
#include "NxSphereShape.h"
#include "NxSphereShapeDesc.h"
#include "NxCapsuleShape.h"
#include "NxCapsuleShapeDesc.h"
#include "NxConvexShape.h"
#include "NxConvexMesh.h"
#include "NxTriangleMeshShape.h"
#include "NxTriangleMesh.h"
#include "NxTriangleMeshShapeDesc.h"
#include "NxConvexShapeDesc.h"
#include "NativeFlightPick.h"

void DeckRigid::SetActorPose(void* actor,const Matrix& rotation,const Vector& position)
{
    NxMat34 pose;
    pose.M.setRowMajor(rotation.value);
    pose.t=NxVec3(float(position.x),float(position.y),float(position.z));
    static_cast<NxActor*>(actor)->setGlobalPose(pose);
}

void DeckCargo::RestoreSleep(void* native)
{
    NxActor* actor=static_cast<NxActor*>(native);
    // isSleeping() still reports the previous fetchResults after setGlobalPose.
    // Only called immediately after our write to a previously sleeping body.
    if(actor && actor->isDynamic()) actor->putToSleep();
}

bool DeckCargo::SettledItem(void* native,bool dynamic)
{
    if(!DeckSurface::Supported()) return false;
    NxActor* actor=static_cast<NxActor*>(native);
    if(!actor || actor->isDynamic()!=dynamic ||
       (dynamic && (actor->readBodyFlag(NX_BF_KINEMATIC) || !actor->isSleeping())) || !actor->getNbShapes() || actor->getNbShapes()>64) return false;
    NxShape*const* shapes=actor->getShapes();
    for(unsigned int i=0;i<actor->getNbShapes();++i)
        if(!shapes[i] || shapes[i]->getGroup()<28 || shapes[i]->getGroup()>31) return false;
    return true;
}

namespace DeckSurface
{
    static Vector vec(const NxVec3& p) { return Vector(p.x,p.y,p.z); }
    template<class Mesh> bool ReadMesh(const Mesh& mesh,const NxMat34& pose,const Vector& pivot,
        Surface& out,unsigned int& remaining)
    {
        const unsigned int n=mesh.getCount(0,NX_ARRAY_TRIANGLES),vertices=mesh.getCount(0,NX_ARRAY_VERTICES);
        if(!n || n>1024 || n>remaining || !vertices || vertices>65536 ||
            mesh.getFormat(0,NX_ARRAY_VERTICES)!=NX_FORMAT_FLOAT) return false;
        const NxInternalFormat format=mesh.getFormat(0,NX_ARRAY_TRIANGLES);
        const unsigned int width=format==NX_FORMAT_INT?4:(format==NX_FORMAT_SHORT?2:(format==NX_FORMAT_BYTE?1:0));
        const unsigned int stride=mesh.getStride(0,NX_ARRAY_TRIANGLES),step=mesh.getStride(0,NX_ARRAY_VERTICES);
        const unsigned char* triangles=static_cast<const unsigned char*>(mesh.getBase(0,NX_ARRAY_TRIANGLES));
        const unsigned char* pts=static_cast<const unsigned char*>(mesh.getBase(0,NX_ARRAY_VERTICES));
        if(!width || stride<3*width || stride>64 || step<12 || step>64 || !triangles || !pts) return false;
        remaining-=n;
        out.faces.reserve(n);
        const bool vertexNormals=mesh.getCount(0,NX_ARRAY_NORMALS)==vertices &&
            mesh.getFormat(0,NX_ARRAY_NORMALS)==NX_FORMAT_FLOAT;
        const unsigned int strideN=vertexNormals?mesh.getStride(0,NX_ARRAY_NORMALS):0;
        const unsigned char* normals=strideN>=12 && strideN<=64?
            static_cast<const unsigned char*>(mesh.getBase(0,NX_ARRAY_NORMALS)):NULL;
        if(normals) out.normals.reserve(n);
        const Vector translation=vec(pose.t)-pivot;
        for(unsigned int i=0;i<n;++i)
        {
            Vector points[3],normal[3];
            for(unsigned int j=0;j<3;++j)
            {
                unsigned int index=0;
                std::memcpy(&index,triangles+i*stride+j*width,width);
                if(index>=vertices) return false;
                float v[3];std::memcpy(v,pts+step*index,sizeof(v));
                points[j]=translation+vec(pose.M*NxVec3(v[0],v[1],v[2]));
                if(normals)
                {
                    std::memcpy(v,normals+strideN*index,sizeof(v));
                    normal[j]=vec(pose.M*NxVec3(v[0],v[1],v[2]));
                    if(!(fabs(normal[j].dot(normal[j])-1)<.01)) { normals=NULL;out.normals.clear(); }
                }
            }
            if(!out.append(points[0],points[1],points[2])) return false;
            if(normals)
            { FaceNormals row={normal[0],normal[1],normal[2]};out.normals.push_back(row); }
        }
        return true;
    }
    bool Capture(void* native,const Vector& pivot,Surface& out,unsigned int& remaining)
    {
        if(!native || !pivot.finite() || out.kind!=Surface::NONE || !out.faces.empty()) return false;
        try
        {
            NxShape& s=*static_cast<NxShape*>(native);
            const NxMat34 pose=s.getGlobalPose();
            if(!pose.isFinite()) return false;
            if(NxBoxShape* box=s.isBox())
            {
                out.center=vec(pose.t)-pivot;out.half=vec(box->getDimensions());
                if(!out.half.finite() || out.half.x<=0 || out.half.y<=0 || out.half.z<=0 ||
                    out.half.dot(out.half)>1e8 || out.center.dot(out.center)>1e8) return false;
                out.axes[0]=vec(pose.M*NxVec3(1,0,0));out.axes[1]=vec(pose.M*NxVec3(0,1,0));
                out.axes[2]=vec(pose.M*NxVec3(0,0,1));out.kind=Surface::BOX;
            }
            else if(s.isSphere() || s.isCapsule())
            {
                const double radius=s.isSphere()?s.isSphere()->getRadius():s.isCapsule()->getRadius();
                const double half=s.isSphere()?0.0:double(s.isCapsule()->getHeight())*.5;
                out.center=vec(pose.t)-pivot;
                if(!out.center.finite() || out.center.dot(out.center)>1e8 ||
                   !(radius>0 && radius<2500 && half>=0 && half<2500)) return false;
                out.half=Vector(radius,half,radius);
                out.axes[0]=vec(pose.M*NxVec3(1,0,0));out.axes[1]=vec(pose.M*NxVec3(0,1,0));
                out.axes[2]=vec(pose.M*NxVec3(0,0,1));
                out.kind=s.isSphere()?Surface::SPHERE:Surface::CAPSULE;
            }
            else if(NxConvexShape* hull=s.isConvexMesh())
            {
                if(!ReadMesh(hull->getConvexMesh(),pose,pivot,out,remaining)) return false;
                out.kind=Surface::HULL;
            }
            else if(NxTriangleMeshShape* tri=s.isTriangleMesh())
            {
                if(!ReadMesh(tri->getTriangleMesh(),pose,pivot,out,remaining)) return false;
                out.kind=Surface::MESH;
            }
            out.buildIndex();
            return out.ready();
        }
        catch(...) { return false; }
    }
}

namespace DeckSceneProbe
{
    static bool Image(HMODULE h,DWORD stamp,DWORD size)
    {
        if(!h) return false;
        const IMAGE_DOS_HEADER* dos=reinterpret_cast<const IMAGE_DOS_HEADER*>(h);
        if(dos->e_magic!=IMAGE_DOS_SIGNATURE || dos->e_lfanew<0 || dos->e_lfanew>4096) return false;
        const IMAGE_NT_HEADERS64* nt=reinterpret_cast<const IMAGE_NT_HEADERS64*>(
            reinterpret_cast<const char*>(h)+dos->e_lfanew);
        return nt->Signature==IMAGE_NT_SIGNATURE && nt->FileHeader.Machine==IMAGE_FILE_MACHINE_AMD64 &&
            nt->FileHeader.TimeDateStamp==stamp && nt->OptionalHeader.SizeOfImage==size;
    }
    static bool SupportedSDK()
    {
        return Image(GetModuleHandleW(L"PhysXLoader64.dll"),0x4E13DFE1,0x15000) &&
            Image(GetModuleHandleW(L"PhysXCore64.dll"),0x4E13E0C6,0x45B000);
    }
    struct Hits : NxUserRaycastReport
    {
        unsigned int bits[MAX_SHAPES/32],count;
        bool valid;
        explicit Hits(unsigned int size):count(size),valid(true) { std::memset(bits,0,sizeof(bits)); }
        virtual bool onHit(const NxRaycastHit& hit)
        {
            if(!hit.shape || !(hit.flags&NX_RAYCAST_SHAPE)) { valid=false;return false; }
            const size_t id=reinterpret_cast<size_t>(hit.shape->getActor().userData)-1;
            if(id>=count) { valid=false;return false; }
            bits[id/32]|=1u<<(id%32);
            return true;
        }
    };
    static NxVec3 point(const Vector& p) { return NxVec3(float(p.x),float(p.y),float(p.z)); }
    static const char* Query(NxScene& scene,const Batch& input,Report& out,bool* verified)
    {
        NxMat33 rotation;rotation.rotY(float(input.rotation));
        for(unsigned int i=0;i<input.count;++i)
        {
            NxBoxShapeDesc box;box.dimensions=point(input.boxes[i].half);
            NxActorDesc a;a.globalPose.t=point(input.boxes[i].center);a.globalPose.M=rotation;
            a.shapes.pushBack(&box);a.userData=reinterpret_cast<void*>(size_t(i+1));
            if(!a.isValid() || !scene.createActor(a)) return "actor_failed";
        }
        for(unsigned int i=0;i<input.n;++i)
        {
            const Ray& r=input.rays[i];
            Hits hits(input.count);
            NxVec3 d=point(r.direction);d.normalize();
            scene.raycastAllShapes(NxRay(point(r.start),d),hits,NX_STATIC_SHAPES,0xffffffffu,
                float(r.limit),NX_RAYCAST_SHAPE|NX_RAYCAST_DISTANCE);
            if(!hits.valid) return "invalid_report";
            bool same=true;
            for(unsigned int j=0;j<input.count;++j)
            {
                const unsigned int bit=1u<<(j%32);
                if((r.expected[j/32]^hits.bits[j/32])&bit)
                {
                    same=false;
                    if(r.expected[j/32]&bit) ++out.missing;else ++out.extra;
                }
            }
            verified[i]=same;
            if(same) ++out.matched;
        }
        return "compared";
    }
    // Compare the nearest unobstructed fixture among all captured shapes.
    // This is a geometry audit, independent of the mouse's group mask.
    static void CompareSurfaces(NxScene& scene,const Batch& input,const Borrow& src,Report& out,const bool* verified)
    {
        for(unsigned int i=0;i<input.count && scene.getNbActors();++i)
            scene.releaseActor(*scene.getActors()[0]);
        if(scene.getNbActors()) { out.skipped=input.n;return; }
        // A shape outside every agreed bounds hit cannot win any of these
        // rays. Preserve original indices even for sparse candidate sets.
        unsigned int needed[MAX_SHAPES/32]={},missing[MAX_SHAPES/32]={};
        for(unsigned int r=0;r<input.n;++r) if(verified[r])
            for(unsigned int w=0;w<MAX_SHAPES/32;++w) needed[w]|=input.rays[r].expected[w];
        NxMat33 toLocal;toLocal.rotY(float(input.rotation));
        const DeckRigid::Transform inverse(Vector(),src.pivot,-input.rotation);
        for(unsigned int i=0;i<input.count;++i)
        {
            const unsigned int bit=1u<<(i%32);
            if(!(needed[i/32]&bit)) continue;
            ++out.requested;
            NxShape* shape=static_cast<NxShape*>(src.shapes[i]);
            if(!shape) { missing[i/32]|=bit;++out.failed;continue; }
            NxBoxShapeDesc box;NxConvexShapeDesc hull;NxTriangleMeshShapeDesc mesh;
            NxSphereShapeDesc sphere;NxCapsuleShapeDesc capsule;
            NxActorDesc actor;
            if(NxBoxShape* b=shape->isBox())
            { box.dimensions=b->getDimensions();actor.shapes.pushBack(&box); }
            else if(NxConvexShape* c=shape->isConvexMesh())
            { hull.meshData=&c->getConvexMesh();actor.shapes.pushBack(&hull); }
            else if(NxTriangleMeshShape* t=shape->isTriangleMesh())
            { mesh.meshData=&t->getTriangleMesh();actor.shapes.pushBack(&mesh); }
            else if(NxSphereShape* s=shape->isSphere())
            { sphere.radius=s->getRadius();actor.shapes.pushBack(&sphere); }
            else if(NxCapsuleShape* c=shape->isCapsule())
            { capsule.radius=c->getRadius();capsule.height=c->getHeight();actor.shapes.pushBack(&capsule); }
            const NxMat34 p=shape->getGlobalPose();
            actor.globalPose.t=toLocal*(p.t-point(src.pivot));
            actor.globalPose.M=toLocal*p.M;
            actor.userData=reinterpret_cast<void*>(size_t(i+1));
            if(!actor.shapes.size() || !actor.globalPose.isFinite() || !actor.isValid() || !scene.createActor(actor))
            {
                missing[i/32]|=bit;
                if(out.firstFailedType==~0u) out.firstFailedType=shape->getType();
                ++out.failed;continue;
            }
            ++out.cloned;
        }
        for(unsigned int i=0;i<input.n;++i)
        {
            const Ray& r=input.rays[i];
            bool complete=verified[i];
            for(unsigned int w=0;w<MAX_SHAPES/32;++w)
                if(missing[w]&r.expected[w]) complete=false;
            // Never score an incomplete ray as a hit or a miss, even when
            // another valid shape is visible behind the absent candidate.
            if(!complete) { ++out.skipped;continue; }
            const Vector start=inverse.point(r.start),dir=inverse.direction(r.direction);
            DeckSurface::RayHit nearest;nearest.distance=r.limit;
            size_t winner=0;
            for(unsigned int j=0;j<input.count;++j)
            {
                if(!(r.expected[j/32]&(1u<<(j%32)))) continue;
                const DeckSurface::RayHit h=NativeFlightPick::cast(src.shapes[j],start,dir);
                if(h.hit && h.distance<nearest.distance) { winner=j+1;nearest=h; }
            }
            NxRaycastHit local={};
            NxVec3 d=point(r.direction);d.normalize();
            NxShape* shape=scene.raycastClosestShape(NxRay(point(r.start),d),NX_STATIC_SHAPES,local,
                0xffffffffu,float(r.limit),NX_RAYCAST_SHAPE|NX_RAYCAST_DISTANCE|NX_RAYCAST_NORMAL);
            ++out.exactRays;
            if(winner) ++out.exactHits;
            if(!shape && !winner) { ++out.exactMatches;continue; }
            if(shape && winner==reinterpret_cast<size_t>(shape->getActor().userData) &&
                (local.flags&NX_RAYCAST_DISTANCE) && fabs(nearest.distance-local.distance)<=0.025)
            {
                ++out.exactMatches;
                if((local.flags&NX_RAYCAST_NORMAL) &&
                   nearest.localNormal.dot(inverse.direction(DeckSurface::vec(local.worldNormal)))>=0.999)
                    ++out.normalMatches;
            }
        }
    }
    // Borrow the already loaded SDK only. No ownership of game scenes,
    // simulation, callbacks into AI, SDK release or state across frames.
    const char* Compare(const Batch& input,Report& out,const Borrow* borrowed)
    {
        out=Report();
        if(!input.count || !input.n || input.count>MAX_SHAPES || input.n>MAX_RAYS) return "invalid_input";
        HMODULE loader=GetModuleHandleW(L"PhysXLoader64.dll");
        if(!Image(loader,0x4E13DFE1,0x15000) ||
           !Image(GetModuleHandleW(L"PhysXCore64.dll"),0x4E13E0C6,0x45B000)) return "unsupported_sdk";
        typedef NxPhysicsSDK* (__cdecl* GetSDK)();
        GetSDK get=reinterpret_cast<GetSDK>(GetProcAddress(loader,"NxGetPhysicsSDK"));
        NxPhysicsSDK* sdk=get?get():NULL;
        if(!sdk) return "no_sdk";
        out.before=sdk->getNbScenes();
        if(!out.before || out.before>32) return "scene_count";
        for(unsigned int i=0;i<out.before;++i)
        {
            NxScene* s=sdk->getScene(i);
            if(!s || !s->isWritable()) return "busy";
        }
        NxSceneDesc desc;desc.simType=NX_SIMULATION_SW;desc.gravity=NxVec3(0,0,0);
        desc.flags&=~NX_SF_SIMULATE_SEPARATE_THREAD;
        if(!desc.isValid()) return "invalid_desc";
        NxScene* local=sdk->createScene(desc);
        if(!local) return "scene_failed";
        const char* result="query_failed";
        try
        {
            bool verified[MAX_RAYS]={};
            result=Query(*local,input,out,verified);
            if(borrowed && !std::strcmp(result,"compared"))
            {
                CompareSurfaces(*local,input,*borrowed,out,verified);
                if(out.skipped || out.exactRays!=input.n) result="partial";
            }
        }
        catch(...) { result="query_failed"; }
        sdk->releaseScene(*local);
        out.after=sdk->getNbScenes();
        return out.after==out.before?result:"scene_count_changed";
    }
}
bool DeckSurface::Supported() { return DeckSceneProbe::SupportedSDK(); }
