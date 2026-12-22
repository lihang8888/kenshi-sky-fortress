// SPDX-License-Identifier: GPL-3.0-or-later
#include "DeckCrewFrame.h"
#include "DeckCharacterPolicy.h"
#include "DeckSceneProbe.h"
#include <iostream>
#include <limits>
using namespace DeckCrewFrame;
static void check(bool ok,const char* msg)
{
    if(!ok) { std::cerr<<"FAIL CrewFrame "<<msg<<std::endl;std::exit(1); }
}
int main()
{
    const Vector ship(-32920.63,358,-36864.348),feet(-33170.3,480.768,-36294.7);
    const Vector peer(-33091.8,469.062,-36275),offset(-.43,-1.2,.75);
    Vector out;
    for(int i=0;i<4096;++i)
    {
        const DeckRigid::Transform t(ship,ship+Vector(.6,-.4,.05),i*.00001);
        const Vector display=feet+offset;
        check(project(t,feet,display,t.point(feet),display,out),"translation and yaw");
        check(squared(out-t.point(display))<1e-16,"pose offset");
        check(!project(t,feet,display,t.point(feet),out,out),"native publication wins");
        check(!project(t,feet,display,t.point(feet)+Vector(0,1,0),display,out),"changed feet");
    }
    check(!project(DeckRigid::Transform(),feet,peer,feet,peer,out),"wrong basis");
    check(neighbour(feet,peer,1,1) && !neighbour(feet,peer,1,0),"same storey");
    check(!neighbour(peer,feet,1,1) && !neighbour(feet,peer+Vector(0,-40,0),1,1),"no wall or lower level");
    check(!neighbour(feet,peer+Vector(300,0,0),1,1),"too far");
    check(!clearOf(peer,peer+Vector(1,0,0),10) && clearOf(peer,peer+Vector(12,0,0),10),"no overlap");
    check(nearSurface(peer,peer+Vector(.2,.1,.3),1.5) && !nearSurface(peer,peer+Vector(0,3,0),1.5),"support");
    check(!nearSurface(peer,Vector(std::numeric_limits<double>::quiet_NaN(),0,0),1.5),"NaN");
    using DeckCharacterPolicy::UnsafeRaisedSnap;
    check(UnsafeRaisedSnap(true,true,469,469,477),"raised retry");
    check(!UnsafeRaisedSnap(true,true,469,480,480) && !UnsafeRaisedSnap(true,true,480,469,477) &&
          !UnsafeRaisedSnap(false,true,469,469,477) && !UnsafeRaisedSnap(true,false,469,469,477),"ordinary paths");
    DeckSceneProbe::Batch batch;
    std::vector<DeckFlightDeferral::PickBox> boxes(1);
    boxes[0].localMin=ship;boxes[0].localMax=ship+Vector(3,3,3);
    std::vector<size_t> ids;
    const Vector dir(0,-1,0);
    check(batch.begin(boxes,ship,0),"setup");
    for(int i=0;i<1500;++i) batch.sample(peer,dir,20,ship,0,ids);
    check(!batch.ready() && batch.n==8,"empty picks wait");
    ids.push_back(0);batch.sample(ship+Vector(1,10,1),dir,20,ship,0,ids);
    check(batch.ready() && batch.positive==1,"late hit");
    batch.begin(boxes,ship,0);
    for(int i=0;i<400;++i) batch.sample(ship+Vector(1,10,1),dir,20,ship,0,ids);
    check(batch.n==1 && !batch.ready(),"duplicate hit");
    for(int i=0;i<3;++i) batch.sample(ship+Vector(1,10,1.5+.2*i),dir,20,ship,0,ids);
    check(batch.ready() && batch.positive==4,"distinct rays");
    std::cout<<"PASS DeckCrewFrameTests"<<std::endl;
    return 0;
}
