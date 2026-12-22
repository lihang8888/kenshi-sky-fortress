// SPDX-License-Identifier: GPL-3.0-or-later
// Compile the production cache and marker update against small fake scene
// services. This checks scheduling and ownership, not the live Ogre ABI.
#include "DeckMountFrame.h"
#include "DeckChildMotion.h"
#include <map>
#include <set>
#include <sstream>
#include <iostream>
using MovementControls::Vector;
typedef long LONG;
typedef unsigned long DWORD;
struct hand
{
    void* table;
    unsigned int type,container,containerSerial,index,serial;
    hand(int id=0):table(NULL),type(0),container(1561),containerSerial(11111),index(id),serial(3000000000U+id) {}
};
struct TargetKey
{
    unsigned int values[5];
    TargetKey(int id=0){ *this=TargetKey(hand(id)); }
    explicit TargetKey(const hand& h)
    { values[0]=h.type;values[1]=h.container;values[2]=h.containerSerial;values[3]=h.index;values[4]=h.serial; }
    bool operator<(const TargetKey& b) const
    { for(int i=0;i<5;++i) if(values[i]!=b.values[i]) return values[i]<b.values[i];return false; }
    bool operator==(const TargetKey& b) const {return !(*this<b) && !(b<*this);}
};
static DWORD now=1;
static DWORD GetTickCount(){ return now; }
static void* GetModuleHandleW(const wchar_t*){ return NULL; }
static LONG InterlockedCompareExchange(LONG* n,int,int){ return *n; }
static bool ReadableSpan(const void* p,size_t){ return p!=NULL; }
static bool DeckCaptureSpan(const void* p,size_t n){return ReadableSpan(p,n);}
static void Record(const std::string&) {}
namespace NativeDeckProbe
{
    template<class T> T& At(void* p,size_t offset)
    { return *reinterpret_cast<T*>(static_cast<unsigned char*>(p)+offset); }
}
namespace Ogre
{
    struct Vector3
    {
        float x,y,z;
        Vector3(float a=0,float b=0,float c=0):x(a),y(b),z(c){}
        Vector3 operator-(const Vector3& v)const { return Vector3(x-v.x,y-v.y,z-v.z); }
        float length()const { return sqrt(x*x+y*y+z*z); }
    };
    struct Quaternion
    {
        float w,x,y,z;
        Quaternion(float a=1,float b=0,float c=0,float d=0):w(a),x(b),y(c),z(d){}
        float Norm()const { return Dot(*this); }
        float Dot(const Quaternion& q)const { return w*q.w+x*q.x+y*q.y+z*q.z; }
    };
    struct SceneManager;
    struct SceneNode;
    struct MovableObject
    {
        SceneNode* sn;
        SceneNode* getParentSceneNode(){return sn;}
    };
    enum Type { SCENE_DYNAMIC,SCENE_STATIC };
    struct SceneNode
    {
        SceneManager* scene;SceneNode* parent;MovableObject* object;int count;
        Vector3 pos;Quaternion q;
        SceneNode():scene(NULL),parent(NULL),object(NULL),count(1){}
        SceneManager* getCreator(){return scene;}
        SceneNode* getParentSceneNode(){return parent;}
        int numAttachedObjects(){return count;}
        MovableObject* getAttachedObject(int){return object;}
        bool getInheritOrientation(){return true;}
        Vector3 convertWorldToLocalPosition(Vector3 v){return v-pos;}
        Quaternion convertWorldToLocalOrientation(Quaternion r){return r;}
        Vector3 getPosition(){return pos;}
        Quaternion getOrientation(){return q;}
        void setPosition(Vector3 v){pos=v;}
        void setOrientation(Quaternion r){q=r;}
    };
    struct SceneManager
    {
        SceneNode roots[2]; Vector3 origin;int dirty;
        SceneManager():dirty(0){}
        SceneNode* getRootSceneNode(Type i){return roots+i;}
        Vector3 getRelativeOrigin(){return origin;}
        void notifyStaticDirty(SceneNode*){++dirty;}
    };
}
struct Building
{
    int key;Ogre::SceneNode* rootNode;
    bool isDestroyed(){return false;}
    bool isPhysical(){return true;}
    int getHandle(){return key;}
};
struct Player {bool buildMode; Player():buildMode(true){} bool isBuildMode(){return buildMode;}} player;
struct World {unsigned char data[0x4b8];void* list;Player* player;} world,*ou=&world;
struct Target {Building* b;Building* getBuilding(){return b;}} g_target;
static std::vector<Building*> family;
static LONG g_deckChildPhysicalEpoch=1,g_usageNodeCacheEpoch=1;
static bool g_locationNodeReady=true;
static bool FlightMotionActive(){return false;}
static bool InBuildPreviewMode(){return false;}
static bool OwnVehicle(Building* b){return b!=NULL;}
static void GetCachedDeckChildBuildings(Building*,intptr_t,std::vector<Building*>& out,bool){out=family;}
struct PreviewMountScope { PreviewMountScope() {} };
static std::ostream& operator<<(std::ostream& out,const Ogre::Vector3& p)
{ return out<<p.x<<','<<p.y<<','<<p.z; }
#include "DeckMountRuntime.inc"
#define CHECK(x) if(!(x)) {std::cerr<<"FAIL mount line "<<__LINE__<<std::endl;return 1;}
int main()
{
    using NativeDeckProbe::At;
    Ogre::SceneManager scene;Ogre::SceneNode root,sn;
    root.scene=sn.scene=&scene;sn.parent=scene.roots;
    Ogre::MovableObject marker={&sn};sn.object=&marker;
    Building ship={1,&root},child={2,&root};
    family.push_back(&child);g_target.b=&ship;
    unsigned char node[0x148]={0},list[0xa8]={0},replacement[0x148]={0};
    world.list=list;world.player=&player;
    unsigned char head[0x60]={0},branch[0x60]={0},bucket[0x60]={0};
    At<void*>(list,8)=head;At<size_t>(list,0x10)=2;
    At<unsigned char>(head,0x59)=1;At<void*>(head,8)=branch;
    At<hand>(branch,0x18)=1;At<void*>(branch,0)=head;At<void*>(branch,0x10)=bucket;
    At<hand>(bucket,0x18)=2;At<void*>(bucket,0)=At<void*>(bucket,0x10)=head;
    void* entries[]={node,node};
    At<void**>(bucket,0x38)=entries;At<void**>(bucket,0x40)=At<void**>(bucket,0x48)=entries+2;
    // The unrelated usage vector must never be read as a mount source.
    At<void**>(list,0x90)=entries;At<void**>(list,0x98)=entries+2;
    At<intptr_t>(node,0)=0x16C43F8;At<hand>(node,0xd0)=2;
    At<Ogre::Vector3>(node,0x48)=Ogre::Vector3(-31000,467,45000);
    At<Ogre::Quaternion>(node,0xb0)=Ogre::Quaternion(0,0,1,0);
    scene.origin=Ogre::Vector3(-30000,0,43000);
    scene.roots[0].pos=Ogre::Vector3(1,2,3);
    CaptureDeckMounts(&ship,family,0,1,1);
    CHECK(g_deckWorldLocationNodes.size()==1);
    SyncDeckMountVisuals(&ship,family,false);
    CHECK(!scene.dirty);
    UpdateBuildMountVisuals();
    At<Ogre::MovableObject*>(node,0x140)=&marker;
    now+=199;UpdateBuildMountVisuals();CHECK(!scene.dirty);
    ++now;UpdateBuildMountVisuals();
    CHECK(scene.dirty==1 && sn.pos.x==-1001 && sn.pos.y==465 && sn.pos.z==1997 && sn.q.y==1);
    SyncDeckMountVisuals(&ship,family,false);CHECK(scene.dirty==1);
    scene.origin.x+=10;sn.count=2;
    SyncDeckMountVisuals(&ship,family,false);CHECK(scene.dirty==1);
    sn.count=1;sn.parent=&root;
    SyncDeckMountVisuals(&ship,family,false);CHECK(scene.dirty==1);
    sn.parent=scene.roots;
    SyncDeckMountVisuals(&ship,family,false);CHECK(scene.dirty==2 && sn.pos.x==-1011);
    At<hand>(node,0xd0)=99;scene.origin.x+=5;
    SyncDeckMountVisuals(&ship,family,false);CHECK(scene.dirty==2);
    CaptureDeckMounts(&ship,family,0,1,1);CHECK(g_deckWorldLocationNodes.empty());
    At<hand>(node,0xd0)=2;
    // A missing owner becomes valid at the same slot without changing list length.
    now+=2100;UpdateBuildMountVisuals();CHECK(scene.dirty==3 && sn.pos.x==-1016);
    CaptureDeckMounts(&ship,family,0,1,2);CHECK(g_deckWorldLocationNodes.size()==1);
    g_cachedDeckLocationNodes[0].basis.valid=true;
    g_cachedDeckLocationNodes[0].basis.local=Vector(4,5,6);
    g_mountDirty=true;
    CaptureDeckMounts(&ship,family,0,1,2);
    CHECK(g_cachedDeckLocationNodes[0].basis.valid && g_cachedDeckLocationNodes[0].basis.local.z==6);
    std::memcpy(replacement,node,sizeof(node));entries[0]=entries[1]=replacement;
    CaptureDeckMounts(&ship,family,0,1,2);
    CHECK(g_deckWorldLocationNodes.size()==1 && g_deckWorldLocationNodes[0].node==replacement);
    CHECK(!g_cachedDeckLocationNodes[0].basis.valid);
    // Grow an already cached owner's vector without changing tree size.
    entries[1]=node;
    CaptureDeckMounts(&ship,family,0,1,2);CHECK(g_deckWorldLocationNodes.size()==2);
    At<void**>(bucket,0x40)=entries+1;
    CaptureDeckMounts(&ship,family,0,1,2);CHECK(g_deckWorldLocationNodes.size()==1);
    At<void**>(bucket,0x40)=entries+2;
    CaptureDeckMounts(&ship,family,0,1,2);CHECK(g_deckWorldLocationNodes.size()==2);
    sn.count=2;sn.pos=Ogre::Vector3(10,20,30);
    SyncImmediateMount(node,&scene,Vector(-30000,0,43000));CHECK(sn.pos.x==10);
    sn.count=1;SyncImmediateMount(node,&scene,Vector(-30000,0,43000));CHECK(sn.pos.x==-1001);
    entries[1]=replacement;
    At<void**>(bucket,0x40)=entries;
    CaptureDeckMounts(&ship,family,0,1,2);CHECK(g_deckWorldLocationNodes.empty());
    At<void**>(bucket,0x40)=entries+2;
    now+=2100;UpdateBuildMountVisuals();
    CaptureDeckMounts(&ship,family,0,1,2);CHECK(g_deckWorldLocationNodes.size()==1);
    MountList traversal;CHECK(traversal.read());
    CHECK(!traversal.select(TargetKey(9)));
    At<hand>(bucket,0x18).serial++;
    CHECK(!traversal.select(TargetKey(2)));
    At<hand>(bucket,0x18)=2;
    At<void**>(bucket,0x48)=entries+1;
    CHECK(!traversal.select(TargetKey(2)));
    At<void**>(bucket,0x48)=entries+2;
    At<void*>(branch,0x10)=branch;
    CHECK(!traversal.select(TargetKey(2)));
    At<void*>(branch,0x10)=bucket;
    At<hand>(branch,0x18)=3;At<void*>(branch,0)=bucket;At<void*>(branch,0x10)=head;
    CHECK(traversal.select(TargetKey(2)));
    At<unsigned char>(head,0x59)=0;
    CHECK(!traversal.read() && !traversal.select(TargetKey(2)));
    At<unsigned char>(head,0x59)=1;
    At<void*>(head,8)=head;At<size_t>(list,0x10)=0;
    CaptureDeckMounts(&ship,family,0,1,2);CHECK(g_deckWorldLocationNodes.empty());
    // Fast-skip check when not in build mode and no markers were observed; resumes in build mode.
    entries[0]=entries[1]=node;
    At<hand>(branch,0x18)=1;At<void*>(branch,0)=head;At<void*>(branch,0x10)=bucket;
    At<void*>(head,8)=branch;At<size_t>(list,0x10)=2;
    At<Ogre::MovableObject*>(node,0x140)=NULL;
    g_mountDirty=true;
    CaptureDeckMounts(&ship,family,0,1,2);
    CHECK(!g_mountDirty && !g_mountAnyMarkerObserved);
    player.buildMode=false;
    const int dirtyBeforeSkip=scene.dirty;
    SyncDeckMountVisuals(&ship,family,false);
    CHECK(scene.dirty==dirtyBeforeSkip);
    MountList cachedLookup;CHECK(cachedLookup.read());
    CHECK(cachedLookup.select(TargetKey(2)) && cachedLookup.cachedBucketCount==1);
    CHECK(!cachedLookup.select(TargetKey(9)) && cachedLookup.select(TargetKey(2)));
    player.buildMode=true;
    At<Ogre::MovableObject*>(node,0x140)=&marker;
    now+=2100;UpdateBuildMountVisuals();
    CHECK(g_mountAnyMarkerObserved);
    std::cout<<"PASS DeckMountRuntime: native owner tree, stale keys, bounds, cycle, late preview, deduplication, origin, parent transforms, dirty writes, shared nodes, ownership and slot replacement"<<std::endl;
    return 0;
}
