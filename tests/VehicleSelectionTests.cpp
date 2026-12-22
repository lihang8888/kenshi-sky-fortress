// SPDX-License-Identifier: GPL-3.0-or-later
#include "VehicleSelection.h"
#include "VehicleCatalog.h"
#include <cstdio>
#include <stdexcept>
using namespace VehicleSelection;
static void Check(bool ok,const char* why) { if(!ok) throw std::runtime_error(why); }
int main()
{
    try
    {
        Session s;Observation o;o.canPrepare=true;
        Check(!s.choose("") && s.tick(o)==NONE,"empty selection accepted");
        Check(s.choose("A") && s.tick(o)==BIND,"first select must bind before preparing");
        o.bound="A";Check(s.tick(o)==PREPARE,"no automatic preparation");
        o.workBusy=true;Check(s.tick(o)==NONE && s.phase()==GENERATING,"duplicate work during generation");
        Check(!s.choose("A"),"reselect restarts valid work");
        o.workBusy=false;o.active=true;Check(s.tick(o)==NONE && s.phase()==READY,"activation not ready");
        Check(s.choose("B") && s.tick(o)==RELEASE,"switch binds over live old passenger world");
        o.active=false;o.handoffBusy=true;Check(s.tick(o)==NONE && s.phase()==HANDOFF,"switch ignores passenger handoff");
        Check(s.choose("C") && s.tick(o)==NONE,"rapid retarget bypasses old handoff");
        o.handoffBusy=false;Check(s.tick(o)==BIND && s.selected()=="C","latest vehicle selection lost");
        o.bound="C";Check(s.tick(o)==PREPARE,"new vehicle not prepared");
        Check(s.tick(o)==NONE && s.phase()==FAILED,"failed activation retried every frame");
        Check(s.choose("C") && s.tick(o)==PREPARE,"explicit retry rejected");
        o.active=true;s.tick(o);s.park();Check(s.tick(o)==RELEASE,"park retains private routing");
        o.active=false;o.handoffBusy=true;Check(s.tick(o)==NONE,"park ignores handoff");
        o.handoffBusy=false;s.tick(o);Check(s.phase()==PARKED && s.selected()=="C","park loses selection");
        s.choose("C");s.tick(o);o.active=true;s.tick(o);
        s.resume();o.active=false;o.handoffBusy=true;Check(s.tick(o)==NONE,"save resume bypasses handoff");
        o.handoffBusy=false;Check(s.tick(o)==PREPARE,"save resume never prepares again");
        s.clear();Check(s.selected().empty() && s.tick(o)==NONE,"load/world reset leaks selection");
        s.choose("A");o.bound="C";o.syncFailed=true;Check(s.tick(o)==NONE && s.phase()==FAILED,"failed old sync permits rebinding");
        Check(VehicleCatalog::Drivable("100005-FloatingBaseMovementLab.mod") &&
            !VehicleCatalog::Drivable("100001-FloatingBaseMovementLab.mod"),"missing dedicated sky fortress or obsolete test vehicle still drivable");
        Check(VehicleCatalog::GangwayWinch("100007-FloatingBaseMovementLab.mod") &&
            VehicleCatalog::PowerCore("100009-FloatingBaseMovementLab.mod") &&
            VehicleCatalog::BatteryBay("100012-FloatingBaseMovementLab.mod") &&
            VehicleCatalog::WaterPump("100014-FloatingBaseMovementLab.mod") &&
            VehicleCatalog::ShipFacility("100014-FloatingBaseMovementLab.mod") &&
            !VehicleCatalog::Drivable("100007-FloatingBaseMovementLab.mod") &&
            !VehicleCatalog::Drivable("100014-FloatingBaseMovementLab.mod"),"facility catalog classification mismatch");
        Check(!VehicleCatalog::Drivable("5229-TwoStorey.mod") && !VehicleCatalog::Drivable("56728-Newwworld.mod") &&
            !VehicleCatalog::Drivable("100005-FloatingBaseMovementLab.mod.fake"),"ordinary building accepted");
        std::puts("VehicleSelection: PASS (switch/handoff, rapid selection, failure/retry, park, save/load, dedicated IDs)");
        s.clear();s.choose("A");o=Observation();o.bound="A";o.active=true;s.tick(o);
        o.available=false;Check(s.tick(o)==NONE && s.phase()==FAILED,"unloaded ship triggers fake handoff/rebind instead of clear failure");
        for(int i=0;i<20;++i) Check(s.tick(o)==NONE && s.selected()=="A","lost ship retargets or retries every frame");
        return 0;
    }
    catch(const std::exception& e) { std::printf("FAIL: %s\n",e.what());return 1; }
}
