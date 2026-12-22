// SPDX-License-Identifier: GPL-3.0-or-later
#include "VehicleInteraction.h"
#include "DeckDrive.h"
#include <cstdio>
#include <stdexcept>
using namespace VehicleInteraction;
static void Check(bool ok,const char* why) { if(!ok) throw std::runtime_error(why); }
int main()
{
    try
    {
        Session s;RightAction a=s.right(true,true,false,true,true);
        Check(!a.consume && !a.waypoint,"inactive click hijacked");s.right(false,false,true,true,true);
        s.enter("ship A");Check(!s.maySwitch("ship B"),"active ship replaced by ordinary selection");
        Check(s.driving(),"selected vehicle badge not active");
        a=s.right(true,true,false,true,true);Check(a.consume && a.waypoint,"no-person waypoint not captured");
        s.nativeSelection(PEOPLE);a=s.right(true,false,false,true,true);
        Check(!s.driving() && s.active(),"ordinary person selection exits voyage instead of deactivating badge");
        Check(a.consume && !a.waypoint && s.vehicle()=="ship A","mid-gesture person selection leaks or retargets");
        a=s.right(false,false,true,true,true);Check(a.consume && !a.waypoint,"vehicle release leaks to native context order");
        a=s.right(true,true,false,true,true);Check(!a.consume && !a.waypoint,"person commands blocked");
        s.vehicleFocus();a=s.right(true,false,false,true,true);Check(!a.consume,"held native press stolen by vehicle UI");
        Check(s.driving(),"clicking inactive badge fails to restore ship input");
        s.right(false,false,true,true,true);s.nativeSelection(OBJECTS);
        a=s.right(true,true,false,true,true);Check(!a.consume,"building interaction blocked");s.right(false,false,true,true,true);
        s.vehicleFocus();a=s.right(true,true,false,false,true);Check(!a.consume && !a.waypoint,"UI click becomes world waypoint");
        a=s.right(true,false,false,true,true);Check(!a.consume,"UI hold becomes world waypoint after moving mouse");s.right(false,false,true,true,true);
        a=s.right(true,true,false,true,false);Check(a.consume && !a.waypoint,"unready vehicle forwards person command or queues future move");
        a=s.right(true,false,false,true,true);Check(a.consume && !a.waypoint,"preparation completion replays old click");
        s.leave();a=s.right(false,false,true,true,true);Check(a.consume,"exit leaks release of old vehicle press");
        Check(s.maySwitch("ship B"),"explicit exit does not permit switch");
        s.enter("ship B",true);a=s.right(true,false,false,true,true);Check(!a.waypoint,"entry acquires held press");
        s.right(false,false,true,true,true);a=s.right(false,true,true,true,true);Check(a.consume && a.waypoint,"fast down/up gesture lost");
        DeckDrive::PointInput pending;
        pending.offer(MovementControls::Vector(20,90,30));s.nativeSelection(PEOPLE);
        MovementControls::Vector goal;Check(pending.take(1,goal) && goal.x==20,"accepted vehicle goal lost when people selected");
        s.reset();Check(!s.active() && s.vehicle().empty(),"load reset retains input capture");
        std::puts("VehicleInteraction: PASS (exclusive press/release, no-character click, native selection, UI, pause/preparation, exit/lifecycle)");return 0;
    }
    catch(const std::exception& e) { std::printf("FAIL: %s\n",e.what());return 1; }
}
