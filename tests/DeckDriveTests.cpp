// SPDX-License-Identifier: GPL-3.0-or-later
#include "DeckDrive.h"
#include <cstdio>
#include <stdexcept>
#include <limits>
using namespace DeckDrive;
static void Check(bool condition,const char* message) { if(!condition) throw std::runtime_error(message); }
static bool Near(const Vector& a,const Vector& b) { const Vector d=a-b;return d.dot(d)<1e-8; }
int main()
{
    try
    {
        Controller c;Vector p(10,70,20),out=p;
        Check(c.start(MANUAL,p,Vector(1,1,1),Vector(),8,0),"diagonal continuous drive starts");
        Check(c.tick(10,false,out) && (out-p).dot(out-p)<=0.64001,"slow frame/diagonal exceeds shared collision step budget");
        const Vector beforePause=out;Check(!c.tick(500,true,out) && Near(out,beforePause),"pause moves continuous driver");
        for(int i=0;i<2000;++i) c.tick(0.1,false,out);
        Check(c.active() && c.travelled()>1000,"manual driving still has old finite route limit");
        c.stop();const Vector stopped=out;Check(!c.tick(1,false,out) && Near(stopped,out),"stop leaves pending motion");
        Check(c.start(DESTINATION,p,Vector(),Vector(13,-500,24),3,0),"destination starts");
        Check(c.goal().y==70 && c.distance()==5,"destination uses ground height or incorrect XZ distance");
        c.tick(0.1,false,out);Check(c.setSpeed(8),"live speed adjustment rejected");
        for(int i=0;i<100 && c.active();++i) c.tick(0.1,false,out);
        Check(!c.active() && Near(out,Vector(13,70,24)),"destination overshot or altitude changed");
        Check(c.start(MANUAL,out,Vector(0,1,0),Vector(),3,0),"lift starts at current pose");
        c.tick(0.1,false,out);const Vector redirected=out;
        Check(c.start(DESTINATION,out,Vector(),out+Vector(-10,90,10),3,0),"moving platform retarget rejected");
        c.tick(0.1,false,out);Check(out.x<redirected.x && out.z>redirected.z && out.y==redirected.y,"retarget jumped to old origin or changed flight height");
        const Mode valid=c.mode();
        Check(!c.start(DESTINATION,p,Vector(),p+Vector(1001,0,0),3,0) && c.mode()==valid,"invalid command corrupted active route");
        Check(!c.setSpeed(0) && !c.setSpeed(9) && !c.setSpeed(std::numeric_limits<double>::infinity()),"invalid speed accepted");
        Check(!c.start(MANUAL,p,Vector(),Vector(),3,0),"zero-axis continuous motion accepted");
        Vector axes=ToggleAxis(Vector(),MovementControls::FORWARD);axes=ToggleAxis(axes,MovementControls::RIGHT);
        Check(axes.x==1 && axes.z==1,"manual controls cannot combine diagonal axes");
        axes=ToggleAxis(axes,MovementControls::BACKWARD);Check(axes.x==1 && axes.z==-1,"opposite direction stacks instead of replacing axis");
        axes=ToggleAxis(axes,MovementControls::BACKWARD);Check(axes.z==0 && axes.x==1,"second click fails to disable only its own axis");
        Controller finite;Check(finite.begin(p,Vector(0,-1,0),3,5),"existing finite six-way control rejected");
        for(int i=0;i<100 && finite.active();++i) finite.tick(0.1,false,out);
        Check(Near(out,p+Vector(0,-5,0)),"finite descent compatibility lost");
        PointInput input;Vector point;
        for(int i=0;i<1000;++i) input.offer(Vector(i,999,i*2));
        Check(input.take(0,point) && point.x==999 && input.dispatched==1 && input.coalesced==999,"high-frequency input not coalesced to one latest goal");
        input.offer(Vector(1000,0,2000));Check(!input.take(0.1,point) && input.take(0.125,point),"input dispatcher exceeds8Hz or loses pending goal");
        input.offer(Vector(1000,900,2000));Check(!input.take(1,point),"same horizontal goal repeatedly restarts preflight due to target height");
        input.offer(p);input.block();Check(!input.take(2,point) && !input.offer(p),"held Ctrl revives command after emergency stop");
        input.release();Check(input.offer(p) && input.take(2,point),"released Ctrl cannot accept next explicit command");
        input.offer(p+Vector(1,0,1));input.clear();Check(!input.take(3,point),"save/reset leaves stale destination intent");
        double number=123;
        Check(Number(" -3.1e4 ",-1000000,1000000,number) && number==-31000,"signed world coordinate rejected");
        Check(!Number("nan",0.5,8,number) && !Number("3 junk",0.5,8,number) && !Number("1e999",0.5,8,number) && number==-31000,"invalid number mutated parsed value");
        std::puts("PASS: bounded continuous/diagonal motion, pause, live speed, precise horizontal destination/retarget, finite compatibility,8Hz latest input, deduplication and stop/reset precedence");
        return 0;
    }
    catch(const std::exception& e) { std::printf("FAIL: %s\n",e.what());return 1; }
}
