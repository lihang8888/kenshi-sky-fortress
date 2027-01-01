// SPDX-License-Identifier: GPL-3.0-or-later
// Exercise the runtime adapter with fake engine objects and the actual rigid
// movement and rollback helpers. No game, UI, AI simulation or save required.
#include "DeckChildMotion.h"
#include "DeckGroup.h"
#include <iostream>
#include <cstdlib>
using MovementControls::Vector;
using namespace DeckChildMotion;
static void Check(bool ok,const char* msg)
{
    if(!ok){std::cerr<<"FAIL DeckOccupant "<<msg<<"\n";std::exit(1);}
}
enum BuildingFunction { BF_BED,BF_SKELETON_BED,BF_CAGE,BF_CHAIR };
enum State { IN_NOTHING,IN_BED,IN_PRISON };
struct Character;
struct Building;
struct UseableStuff;
struct hand
{
    int id;
    Character* person;
    Building* site;
    Character* getCharacter() const {return person;}
    Building* getBuilding() const {return site;}
};
struct TargetKey
{
    int id;
    TargetKey():id(0){}
    explicit TargetKey(const hand& h):id(h.id){}
    bool operator==(const TargetKey& h)const{return id==h.id;}
};
struct Tasker {intptr_t vt;hand subject;unsigned char bytes[0xd0];};
namespace NativeDeckProbe {
    template<class T> T At(void* p,size_t n){T x;std::memcpy(&x,static_cast<char*>(p)+n,sizeof(T));return x;}
}
static bool DeckCaptureSpan(void* p,size_t){return p!=NULL;}
struct Body { Tasker* action;Tasker* getCurrentActionOrMessage(){return action;} };
struct AI {Body* body;};
struct Character
{
    hand identity,inWhat;
    bool dead,carried;
    State inSomething;
    AI ai;
    bool isDead(){return dead;}
    bool isBeingCarried(){return carried;}
    hand getHandle(){return identity;}
    AI* getAI(){return &ai;}
};
struct Building
{
    struct ConstructionState {bool isComplete,isDismantled;} state;
    BuildingFunction specialFunction;
    bool destroyed,physical;
    Vector pos;
    hand identity;
    UseableStuff* use;
    UseableStuff* getUseableStuff(){return use;}
    const ConstructionState* getBuildState(){return &state;}
    hand getHandle(){return identity;}
    bool isDestroyed(){return destroyed;}
    bool isPhysical(){return physical;}
};
struct UseableStuff: Building
{
    std::vector<hand> currentOperators;
    const hand& getOccupant()const{return currentOperators.front();}
};
static Vector PositionOf(Building* b){return b->pos;}
#include "DeckOccupantRuntime.inc"

const intptr_t base=0x100000;
struct Fixture
{
    UseableStuff site;
    Character c;
    Body body;
    Tasker task;
    Vector local;
    void init(BuildingFunction kind,int id,Vector p)
    {
        local=p;
        site.pos=p;site.specialFunction=kind;site.use=&site;site.physical=true;site.destroyed=false;
        site.state.isComplete=true;site.state.isDismantled=false;
        site.identity.id=id;site.identity.site=&site;site.identity.person=NULL;
        c.identity.id=100+id;c.identity.site=NULL;c.identity.person=&c;c.inWhat=site.identity;
        c.dead=c.carried=false;c.inSomething=kind==BF_CAGE?IN_PRISON:IN_BED;
        c.ai.body=&body;body.action=&task;
        site.currentOperators.assign(1,c.identity);
        std::memset(&task,0,sizeof(task));
        task.vt=base+(kind==BF_CAGE?0x16BFA78:0x16BF998);task.subject=site.identity;
        pose(p);
    }
    void pose(const Vector& p)
    {
        DeckLocalMotion::store((char*)&task+TASK_BED_POS_OFFSET,p);
        const float q[]={1,0,0,0};std::memcpy((char*)&task+TASK_BED_ROT_OFFSET,q,16);
    }
    Vector point(){return DeckLocalMotion::load((char*)&task+TASK_BED_POS_OFFSET);}
};
typedef DeckLocalMotion::Batch<TargetKey> Batch;
typedef DeckLocalMotion::Scope<TargetKey> Scope;
#include "DeckCrewBedPose.inc"
void crewRollback()
{
    const DeckRigid::Transform motion(Vector(),Vector(1,2,3),0.1);
    Fixture f;f.init(BF_BED,12,Vector(40,100,20));
    TaskPoseState ps;Check(CaptureTaskBedPose(&f.task,ps),"crew capture");
    CrewBedPose saved(&f.task,ps);
    std::vector<CrewBedPose*> index(2,&saved);
    std::sort(index.begin(),index.end(),CrewBedOrder());
    Tasker unrelated;
    Check(FindCrewBed(index,&f.task)==&saved && !FindCrewBed(index,&unrelated),"crew lookup");
    const Tasker original=f.task;
    const Vector edit(12,34,56);
    f.pose(edit);Check(!saved.unchanged(),"changed before publish");
    saved.restore();Check(DeckLocalMotion::same(edit,f.point()),"no crew write");
    f.task=original;Check(saved.unchanged(),"crew unchanged");
    saved.publish(motion,true,NULL);saved.restore();
    Check(!std::memcmp(&original,&f.task,sizeof(original)),"crew exact rollback");
    saved.publish(motion,true,NULL);f.pose(edit);saved.restore();
    Check(DeckLocalMotion::same(edit,f.point()),"crew native edit");
    f.task=original;saved.publish(motion,false,&edit);++f.task.subject.id;saved.restore();
    Check(DeckLocalMotion::same(edit,f.point()),"crew changed site");
    f.task=original;saved.publish(motion,false,&edit);++f.task.vt;saved.restore();
    Check(DeckLocalMotion::same(edit,f.point()),"crew changed type");
    std::cout<<"PASS crew rollback: no write, exact undo, native edit, new site, changed task type, duplicate lookup\n";
}
void negative()
{
    Fixture f;f.init(BF_CAGE,1,Vector(21,10,2));UseableStuff& site=f.site;
    Check(!OccupiedSiteAction(&site,base),"guard disabled");
    g_occupantPoseReady=true;
    Check(OccupiedSiteAction(&site,base)==&f.task,"occupied");
    f.c.inSomething=IN_NOTHING;Check(!OccupiedSiteAction(&site,base),"release");f.c.inSomething=IN_PRISON;
    ++f.c.inWhat.id;Check(!OccupiedSiteAction(&site,base),"other cage");--f.c.inWhat.id;
    ++f.task.subject.id;Check(!OccupiedSiteAction(&site,base),"other task");--f.task.subject.id;
    ++f.c.identity.id;Check(!OccupiedSiteAction(&site,base),"stale occupant");--f.c.identity.id;
    f.task.vt=base+0x16BF998;Check(!OccupiedSiteAction(&site,base),"wrong action");f.task.vt=base+0x16BFA78;
    f.c.carried=true;Check(!OccupiedSiteAction(&site,base),"carried");f.c.carried=false;
    f.c.dead=true;Check(!OccupiedSiteAction(&site,base),"dead");f.c.dead=false;
    f.body.action=NULL;Check(!OccupiedSiteAction(&site,base),"no current action");f.body.action=&f.task;
    site.state.isDismantled=true;Check(!OccupiedSiteAction(&site,base),"removed");site.state.isDismantled=false;
    site.state.isComplete=false;Check(!OccupiedSiteAction(&site,base),"unfinished");site.state.isComplete=true;
    site.currentOperators.push_back(f.c.identity);Check(!OccupiedSiteAction(&site,base),"ambiguous");site.currentOperators.pop_back();
    std::vector<Tasker*> crew(1,&f.task);
    Batch batch;Scope scope;
    const DeckRigid::Transform t(Vector(),Vector(1,2,3),0.1);
    DeckLocalMotion::Frame frame(t.before,0,t.after,t.angle);batch.begin(scope,frame);
    g_occupiedDeckSites.clear();CollectOccupiedSite(&site);
    ShiftUnlistedOccupants(base,t,true,frame,batch,true,crew);
    Check(!batch.size() && !g_occupiedDeckSites[0].written,"duplicate crew");
    crew.clear();f.pose(Vector());ShiftUnlistedOccupants(base,t,true,frame,batch,true,crew);
    Check(!batch.size(),"uninitialized");
    f.pose(Vector(21,65,2));ShiftUnlistedOccupants(base,t,true,frame,batch,true,crew);
    Check(!batch.size(),"wrong floor");
    f.pose(site.pos);ShiftUnlistedOccupants(base,t,true,frame,batch,false,crew);
    Check(DeckLocalMotion::same(f.point(),DeckLocalMotion::rounded(t.point(site.pos))),"direct motion");
    RestoreUnlistedOccupants(base);Check(DeckLocalMotion::same(f.point(),site.pos),"direct rollback");
    // A failed world commit must not restore an older occupant's pose over
    // a native edit or over a newly allocated action at the same address.
    ShiftUnlistedOccupants(base,t,true,frame,batch,false,crew);
    const Vector edit(22,12,5);f.pose(edit);
    RestoreUnlistedOccupants(base);
    Check(DeckLocalMotion::same(f.point(),edit),"native pose edit overwritten");
    f.pose(site.pos);
    ShiftUnlistedOccupants(base,t,true,frame,batch,false,crew);
    const Vector published=f.point();
    ++f.c.identity.id;site.currentOperators[0]=f.c.identity;
    RestoreUnlistedOccupants(base);
    Check(DeckLocalMotion::same(f.point(),published),"new occupant overwritten");
    --f.c.identity.id;site.currentOperators[0]=f.c.identity;
    f.pose(site.pos);
    ShiftUnlistedOccupants(base,t,true,frame,batch,false,crew);
    ++site.identity.id;f.task.subject=site.identity;f.c.inWhat=site.identity;
    RestoreUnlistedOccupants(base);
    Check(DeckLocalMotion::same(f.point(),published),"recycled site overwritten");
    std::cout<<"PASS preserve native edit, replacement occupant and recycled site during rollback\n";
    site.currentOperators.clear();g_occupiedDeckSites.clear();CollectOccupiedSite(&site);
    Check(g_occupiedDeckSites.empty(),"empty site");
    std::cout<<"PASS occupancy guards, wrong floor, crew deduplication, direct rollback\n";
}
static void mixed()
{
    g_occupantPoseReady=true;
    Fixture fixtures[96];
    Batch batch;Scope scope;
    std::vector<Tasker*> crew;
    Tasker queued[384];
    for(int i=0;i<384;++i)crew.push_back(&queued[i]);
    for(int i=0;i<96;++i){
        Fixture& f=fixtures[i];
        f.init(BuildingFunction(i%3),i+1,Vector(10*i-510,60+i%4*20,220));
        if(i%4==0) crew.push_back(&f.task);
        if(i%4==1) f.site.currentOperators.clear();
    }
    DeckGroup::UniquePointers(crew);
    Vector from(78000,2400,80000);
    double yaw=0;
    for(int i=0;i<96;++i)fixtures[i].pose(from+fixtures[i].local);
    double peak=0;int worst=0;int shifts=0,exited=0,reentered=0;
    for(int n=0;n<6000;++n){
        const double spin=n%2?0.003:-0.001;
        Vector to=from+Vector(-6.5,(n%20<10)?3.1:-3.1,2.2);
        DeckRigid::Transform motion(from,to,spin);
        DeckLocalMotion::Frame frame(from,yaw,to,yaw+spin);
        g_occupiedDeckSites.clear();
        Tasker before[96];
        for(int i=0;i<96;++i){
            Fixture& f=fixtures[i];f.site.pos=frame.toLocal.inverse().point(f.local);
            if(i%4==2){
                if(n%200==100){f.c.inSomething=IN_NOTHING;++exited;}
                if(n%200==0 && n){f.c.inSomething=i%3==2?IN_PRISON:IN_BED;f.pose(f.site.pos);++reentered;}
            }
            CollectOccupiedSite(&f.site);std::memcpy(&before[i],&f.task,sizeof(Tasker));
        }
        Check(g_occupiedDeckSites.size()==72,"empty sites filtered");
        batch.begin(scope,frame);
        ShiftUnlistedOccupants(base,motion,true,frame,batch,true,crew);
        for(int i=0;i<96;++i){
            Fixture& f=fixtures[i];
            if(i%4==3 || (i%4==2 && n%200<100)){
                Vector err=f.point()-frame.toWorld.point(f.local);
                if(err.dot(err)>peak){peak=err.dot(err);worst=n;}++shifts;
            }else Check(!std::memcmp(&f.task,&before[i],sizeof(Tasker)),"empty, crew or released touched");
        }
        batch.publish(frame);from=to;yaw+=spin;
    }
    Check(peak<0.0002,"mixed occupant drift");
    Check(shifts==216000 && exited==720 && reentered==696,"mixed event counts");
    std::cout<<"peak="<<sqrt(peak)<<" step="<<worst<<"\n";std::cout<<"PASS 6000 mixed flight steps, 96 sites, 384 unrelated tasks, 24 crew duplicates, shifted="<<shifts<<" exit="<<exited<<" reentry="<<reentered<<"\n";
}


int main()
{
    crewRollback();
    negative();
    mixed();
    const Vector start(80000,3200,-71100);
    Fixture f[3];
    f[0].init(BF_BED,1,Vector(617,71,-332));f[1].init(BF_SKELETON_BED,2,Vector(178,95,441));
    f[2].init(BF_CAGE,3,Vector(-506,32,479));
    for(int i=0;i<3;++i)f[i].pose(start+f[i].local);
    Batch batch;Scope scope;std::vector<Tasker*> crew;
    Vector from=start;double heading=0,peak=0,angleError=0;int rollbacks=0;
    for(int n=1;n<=108000;++n)
    {
        const double a=0.003*n;
        const Vector to=start+Vector(28000*sin(a*.1),1200*sin(a),18000*(cos(a*.12)-1));
        const double yaw=(n%5==0?0:(n/5000%2?-0.002:0.002));
        const DeckRigid::Transform t(from,to,yaw);
        const DeckLocalMotion::Frame frame(from,heading,to,heading+yaw);
        g_occupiedDeckSites.clear();
        Tasker originals[3];
        for(int i=0;i<3;++i)
        {
            f[i].site.pos=frame.toLocal.inverse().point(f[i].local)-Vector(0,2,0);
            CollectOccupiedSite(&f[i].site);std::memcpy(&originals[i],&f[i].task,sizeof(Tasker));
        }
        batch.begin(scope,frame);
        ShiftUnlistedOccupants(base,t,yaw!=0,frame,batch,true,crew);
        Check(batch.size()==3,"all three carried");
        if(n%97==0)
        {
            RestoreUnlistedOccupants(base);++rollbacks;
            for(int i=0;i<3;++i)Check(!std::memcmp(&originals[i],&f[i].task,sizeof(Tasker)),"exact rollback");
            batch.begin(scope,frame);ShiftUnlistedOccupants(base,t,yaw!=0,frame,batch,true,crew);
        }
        batch.publish(frame);heading+=yaw;from=to;
        for(int i=0;i<3;++i)
        {
            TaskPoseState ps;Check(CaptureTaskBedPose(&f[i].task,ps),"pose readable");
            const Vector diff=f[i].point()-frame.toWorld.point(f[i].local);
            peak=(std::max)(peak,sqrt(diff.dot(diff)));
            const double err=atan2(ps.orientation[2],ps.orientation[0])*2-heading;
            angleError=(std::max)(angleError,fabs(atan2(sin(err),cos(err))));
        }
    }
    std::cout<<"occupied steps=108000 sites=3 rollbacks="<<rollbacks<<" peakWorldUnits="<<peak<<" peakRadians="<<angleError<<"\n";
    Check(peak<0.01 && angleError<0.001,"long flight drift");
    for(int i=0;i<3;++i)
    {
        f[i].c.inSomething=IN_NOTHING;
        Check(!OccupiedSiteAction(&f[i].site,base),"wake or release");
    }
    std::cout<<"PASS bed, repair bed, cage turn, climb, descent, rollback and release\n";
}
