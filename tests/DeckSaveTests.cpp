// SPDX-License-Identifier: GPL-3.0-or-later
#include "DeckSave.h"
#include "DeckPlacementSnap.h"
#include <stdexcept>
#include <cstdio>
using namespace DeckSave;
void Check(bool ok,const char* text) { if(!ok) throw std::runtime_error(text); }
int main()
{
    try
    {
        {
            Identity old;old.container=1913;old.containerSerial=11111;old.index=1463;old.serial=2742675712U;
            Identity live=old;live.container=1912;live.index=5;live.serial=17;
            Identity unrelated=old;unrelated.serial++;
            Check(RebindGunOwner(old,old,old,live,false) && !RebindGunOwner(live,old,old,live,false) &&
                !RebindGunOwner(unrelated,old,old,live,false) && !RebindGunOwner(old,old,old,live,true),
                "gun node old/live/foreign identity");
            unrelated=old;unrelated.container++;
            Check(!RebindGunOwner(unrelated,old,old,live,false),"unrelated container");
            std::puts("PASS 218 mounted gun ownership after native container change");
        }
        Snapshot s; s.present=true; s.platform.type=6; s.platform.index=118; s.platform.serial=3695434496U;
        s.instanceID="building instance\n\xE4\xB8\xAD"; s.templateID="platform"; s.position=Vector(-31035.5,1767.42,13981.6);
        Person p; p.identity.type=1; p.identity.index=1; p.identity.serial=2008667008; p.templateID="human";
        p.localPosition=Vector(70.5,48.51,81.2); p.floor=0; s.people.push_back(p); s.seeds.push_back(p.localPosition);
        Snapshot out;
        const std::string encoded=Encode(s);
        Check(Decode(encoded,out) && out.people.size()==1 && out.instanceID==s.instanceID && out.platform.serial==s.platform.serial,"snapshot preserves full identity and arbitrary UTF-8 ID bytes");
        {
            Snapshot first=s;
            first.instanceID=LiveHullKey(first.platform);
            Identity other=first.platform; ++other.containerSerial;
            const std::string native="184-zone37.34-INGAME";
            Check(SameLandingHull(first.instanceID,first.instanceID,s.platform,false,"") &&
                SameLandingHull(first.instanceID,first.instanceID,s.platform,false,native) &&
                !SameLandingHull(first.instanceID,first.instanceID,other,true,native) &&
                !SameLandingHull(first.instanceID,native,s.platform,true,native) &&
                SameLandingHull(native,native,s.platform,true,native) &&
                !SameLandingHull(native,native,s.platform,false,native) &&
                !SameLandingHull(native,native,s.platform,true,"wrong") &&
                !SameLandingHull("","",s.platform,true,""),"landing identity across first save");
            std::puts("PASS landing before and after native UID assignment, reject stale hulls");
            Check(!CanPublish(first) && LiveHull(first.instanceID) &&
                LiveHullKey(other)!=first.instanceID,"unsaved host persisted or container collision");
            other=first.platform; ++other.serial;
            Check(!ResolveFirstSave(first,other,s.templateID,native,s.position,1,0,0,0) &&
                !ResolveFirstSave(first,s.platform,"different",native,s.position,1,0,0,0) &&
                !ResolveFirstSave(first,s.platform,s.templateID,"",s.position,1,0,0,0) &&
                !ResolveFirstSave(first,s.platform,s.templateID,native,Vector(),1,0,0,0) &&
                !CanPublish(first),"stale first save accepted");
            Check(ResolveFirstSave(first,s.platform,s.templateID,native,s.position,1,0,0,0) &&
                CanPublish(first) && Decode(Encode(first),out) && out.instanceID==native &&
                out.people.size()==1 && out.seeds.size()==1,"first native save lost crew");
            std::puts("PASS live ship identity before first save, reject stale handles and persist only native UID");
        }
        Snapshot drive=s;drive.hasDrive=true;drive.drive.speed=75;drive.drive.agl=653.39;
        drive.drive.camera=1;drive.drive.target=true;drive.drive.follow=false;drive.drive.cockpit=true;
        Check(Decode(Encode(drive),out) && out.hasDrive && out.drive.speed==75 && out.drive.target && !out.drive.follow &&
            out.drive.agl==653.39 && out.drive.camera==1 && out.drive.cockpit,"drive settings");
        drive.drive.ship=false;
        Check(!Decode(Encode(drive),out),"cockpit with squad control rejected");
        drive.drive.cockpit=false;
        Check(Decode(Encode(drive),out) && !out.drive.ship,"squad controls retained");
        drive.drive.speed=81;Check(!Decode(Encode(drive),out),"invalid speed");
        drive.drive.speed=20;drive.drive.camera=3;Check(!Decode(Encode(drive),out),"bad camera");
        Check(Decode(encoded,out) && !out.hasDrive && out.drive.speed==40,"legacy drive defaults");
        Snapshot power=s;power.station=true;power.stationLow=true;
        power.stationTown.type=13;power.stationTown.container=325;power.stationTown.containerSerial=37475584;
        Check(!out.station && Decode(Encode(power),out) && out.station && out.stationLow &&
            Same(power.stationTown,out.stationTown),"station on town 325, including zero town index");
        const std::string prefix=encoded.substr(0,encoded.size()-4);
        const std::string station="STATION 13 325 37475584 0 0 1\n";
        Snapshot empty=power;empty.remote=true;empty.people.clear();empty.moored=true;empty.hasDrive=true;
        Check(Decode(Encode(empty),out) && out.remote && !out.hasPilot && out.people.empty() &&
            out.seeds.size()==1 && out.moored && out.station && out.hasDrive,"uncrewed moored ship with power and remote");
        Check(!Decode(prefix+"REMOTE\nREMOTE\nEND\n",out),"duplicate remote");
        Check(!Decode(prefix+station+station+"END\n",out),"duplicate station");
        Check(!Decode(prefix+"STATION 0 325 37475584 0 0 1\nEND\n",out),"non-town handle");
        Check(!Decode(prefix+"STATION 13 325 37475584 0 0 2\nEND\n",out),"invalid outrigger");
        Check(Decode(encoded,out) && !out.station,"legacy slot does not inherit power");
        Snapshot home=s; home.homeX=23; home.homeZ=35;
        Check(out.homeX==-1 && Decode(Encode(home),out) && out.homeX==23 && out.homeZ==35,"home hint round trip and legacy default");
        home.homeZ=64; Check(!Decode(Encode(home),out),"invalid home");
        Check(!Decode(encoded.substr(0,encoded.size()-4)+"HOME 23 35\nHOME 24 35\nEND\n",out),"ambiguous home");
        UniqueCandidate<int> candidates;
        int stale=1,live=2,other=3;
        candidates.consider(&stale,PoseMatches(s,s.position+Vector(1500,900,0),1,0,0,0));
        Check(!candidates.result(),"wait on stale handle");
        candidates.consider(&live,PoseMatches(s,s.position,-1,0,0,0));
        candidates.consider(&live,true);
        Check(candidates.result()==&live,"fallback after handle swap with repeated query result");
        candidates.consider(&other,true);
        Check(!candidates.result(),"ambiguous exact match fails closed");
        const Vector world=out.position+out.people[0].localPosition;
        Check(fabs(world.y-1815.93)<1e-6,"load destination preserves airborne deck height");
        Check(Recoverable(world-Vector(0,110,0),world),"ground-snapped saved passenger remains eligible for early protection");
        Check(Recoverable(world,world),"passenger already on a saved stair remains at that exact height");
        Check(!Recoverable(world+Vector(513,0,0),world) && !Recoverable(world+Vector(0,6,0),world),"unrelated distant or higher passenger is never reclaimed");
        Check(PoseMatches(out,s.position,-1,0,0,0),"equivalent quaternion sign accepted");
        Check(!PoseMatches(out,s.position+Vector(0,30,0),1,0,0,0),"stale snapshot rejected after platform height changes");
        Check(!PoseMatches(out,s.position,0,0,1,0),"stale snapshot rejected after rotation changes");
        // Saving while the ordinary mesh is rebuilding must use the verified
        // protected destination, even if native ground snapping reports lower Y.
        Snapshot held=s;
        const Vector protectedWorld=world+Vector(0,50,0),transientGround=world-Vector(0,110,0);
        held.position=s.position+Vector(0,50,0);
        held.people[0].localPosition=protectedWorld-held.position;
        Snapshot heldOut;
        Check(Decode(Encode(held),heldOut) &&
            fabs((heldOut.position+heldOut.people[0].localPosition).y-protectedWorld.y)<1e-6 &&
            fabs((heldOut.position+heldOut.people[0].localPosition).y-transientGround.y)>100,
            "protected in-flight/sync snapshot lost height to transient ground position");
        Check(!Decode(encoded.substr(0,encoded.size()-5),out),"truncated file rejected");
        Check(!Decode(encoded+"garbage",out),"trailing data rejected");
        s.people.push_back(p); Check(!Decode(Encode(s),out),"duplicate passenger identity rejected"); s.people.pop_back();
        s.seeds.clear(); Check(!Decode(Encode(s),out),"cannot recover elevated platform without saved verified reference");
        s.present=false; Check(Decode(Encode(s),out) && !out.present,"empty snapshot clears previous save slot metadata");
        Check(Decode(encoded,out) && !out.hasPilot,"backwards compatible snapshot without PILOT line decodes hasPilot=false");
        Snapshot piloted=held; piloted.hasPilot=true; piloted.pilot=p.identity;
        const std::string pilotedEncoded=Encode(piloted);
        Check(Decode(pilotedEncoded,out) && out.hasPilot && Same(out.pilot,piloted.pilot),"snapshot preserves locked helm pilot identity across save/load");
        Check(!Decode("FLOATING_BASE_SAVE 1 0\nPILOT 1 0 0 1 2008667008\nEND\n",out),"PILOT rejected when snapshot not present");
        Snapshot badPilot=held; badPilot.hasPilot=true;
        Check(!Decode(Encode(badPilot),out),"zero-serial PILOT identity rejected");
        Check(!Decode(pilotedEncoded+"extra\n",out),"trailing data after PILOT/END rejected");
        Check(!Decode("FLOATING_BASE_SAVE 99 0\nEND\n",out),"unsupported version rejected");
        Check(!Decode(std::string(2097153,'x'),out),"oversized input rejected");
        {
            Snapshot withBld=piloted;
            BuildingRecord b1;
            b1.identity.type=6; b1.identity.index=501; b1.identity.serial=777111;
            b1.instanceID="storm-house-uid-1"; b1.templateID="3384-TwoStorey.mod";
            b1.localPosition=Vector(-245.5, 16.0, -180.25);
            b1.lw=1.0; b1.lx=0.0; b1.ly=0.0; b1.lz=0.0;
            b1.homeX=25; b1.homeZ=34;
            BuildingRecord b2;
            b2.identity.type=6; b2.identity.index=502; b2.identity.serial=777222;
            b2.instanceID="chest-uid-2"; b2.templateID="100-rebirth.mod";
            b2.localPosition=Vector(-210.0, 86.2, -160.0);
            b2.lw=0.70710678; b2.lx=0.0; b2.ly=0.70710678; b2.lz=0.0;
            b2.homeX=26; b2.homeZ=34;
            withBld.buildings.push_back(b1);
            withBld.buildings.push_back(b2);
            Check(TemplateSource("5007536-Forgotten Buildings.mod")=="Forgotten Buildings.mod" &&
                  TemplateSource("11750801-Flipped Buildings.mod")=="Flipped Buildings.mod" &&
                  TemplateSource("2-Foo-Bar.mod")=="Foo-Bar.mod" &&
                  TemplateSource("1-#invalid").empty(),"missing template attribution");
            BuildingIndex ids;
            BuildingRecord alt=b1;
            Check(ids.add(b1),"first identity");
            alt.instanceID=b2.instanceID;
            Check(!ids.add(alt) && ids.add(b2),"duplicate handle must not reserve new instance");
            alt.identity.serial+=1;
            Check(!ids.add(alt),"duplicate instance with new handle");
            alt.instanceID="unique";
            Check(ids.add(alt),"handle generation must remain distinct");
            Snapshot city=piloted;
            for(unsigned int i=1;i<=4096;++i)
            {
                BuildingRecord c=b1;
                std::ostringstream uid;uid<<"fixture-"<<i;
                c.instanceID=uid.str();c.identity.index=i;
                city.buildings.push_back(c);
            }
            Check(Decode(Encode(city),out) && out.buildings.size()==4096 &&
                  out.buildings.back().instanceID=="fixture-4096","4096-building ordered save roundtrip");
            for(int i=0;i<8;++i)
            {
                Snapshot guns=piloted;
                BuildingRecord gun=b1;
                const DeckPlacementSnap::GunRotation q(i);
                gun.localPosition=Vector(((i&1)?1:-1)*(i>=4?266:240),-48+SkyGunDeck::MountLift,(i&2)?-865.5:(i>=4?699.5:693.5));
                gun.lw=q.w;gun.lx=q.x;gun.ly=q.y;gun.lz=q.z;
                guns.buildings.push_back(gun);
                Check(Decode(Encode(guns),out) && out.buildings.size()==1 &&
                    ChildPoseMatches(gun.localPosition,q.w,q.x,q.y,q.z,out.buildings[0]) &&
                    !ChildPoseMatches(gun.localPosition,i<2?1:0,0,i>=2?1:0,0,out.buildings[0]),
                    "tilted gun save must retain full orientation");
            }
            const std::string bldEncoded=Encode(withBld);
            Check(Decode(bldEncoded,out) && out.hasPilot && out.buildings.size()==2 &&
                out.buildings[0].instanceID=="storm-house-uid-1" && out.buildings[1].homeX==26 && out.buildings[1].homeZ==34,
                "snapshot preserves pilot and multiple deck child building records across save/load");
            Check(ChildPoseMatches(b2.localPosition, -b2.lw, -b2.lx, -b2.ly, -b2.lz, out.buildings[1]),"ChildPoseMatches accepts sign-flipped equivalent quaternion");
            Check(!ChildPoseMatches(b2.localPosition+Vector(3.0,0,0), b2.lw, b2.lx, b2.ly, b2.lz, out.buildings[1]),"ChildPoseMatches rejects displaced building");
            Check(!ChildPoseMatches(b2.localPosition, 1, 0, 0, 0, out.buildings[1]),"ChildPoseMatches rejects rotated building");
            withBld.buildings.push_back(b1);
            Check(!Decode(Encode(withBld),out),"duplicate child building record rejected");
            withBld.buildings.pop_back();
            withBld.buildings[0].lw=0.0;
            Check(!Decode(Encode(withBld),out),"invalid quaternion norm on building rejected");
            withBld.buildings[0].lw=1.0; withBld.buildings[0].homeX=-2;
            Check(!Decode(Encode(withBld),out),"out-of-range building homeX rejected");
            Check(!Decode("FLOATING_BASE_SAVE 1 0\nBUILDINGS 0\nEND\n",out),"BUILDINGS rejected when snapshot not present or empty");
            Check(!Decode(bldEncoded.substr(0,bldEncoded.size()-10),out),"truncated BUILDINGS section rejected");
        }
        {
            Snapshot withMoor=piloted; withMoor.hasMoorAGL=true; withMoor.moorAGL=550.5;
            const std::string mEnc=Encode(withMoor);
            Check(Decode(mEnc,out) && out.hasMoorAGL && fabs(out.moorAGL-550.5)<1e-6, "snapshot preserves preferred MOOR_AGL");
            Snapshot badMoor=piloted; badMoor.hasMoorAGL=true; badMoor.moorAGL=999.0;
            Check(!Decode(Encode(badMoor),out), "out-of-range MOOR_AGL rejected");
            Snapshot highDrive=piloted; highDrive.hasDrive=true; highDrive.drive.agl=1800.0;
            Check(Decode(Encode(highDrive),out) && out.hasDrive && fabs(out.drive.agl-1800.0)<1e-6, "snapshot preserves raised cruise AGL");
        }
        {
            Identity saved1623; saved1623.type=0; saved1623.container=1623; saved1623.containerSerial=11111; saved1623.index=250; saved1623.serial=3360473600U;
            Identity expected1432=saved1623; expected1432.container=1432;
            Identity stern1624=saved1623; stern1624.container=1624; stern1624.index=12295; stern1624.serial=99887766U;
            Identity old1496=saved1623; old1496.container=1496; old1496.index=4256; old1496.serial=11223344U;
            Identity zeroIdx=saved1623; zeroIdx.index=0;
            Identity diffSerial=saved1623; diffSerial.serial+=1;
            Check(SameObjectIdentity(saved1623,expected1432), "SameObjectIdentity matches across zone container reassignment");
            Check(!SameObjectIdentity(saved1623,diffSerial) && !SameObjectIdentity(zeroIdx,zeroIdx), "SameObjectIdentity rejects mismatched or zero handle");

            const Vector shipPos(-42044.3, 372.0, -30939.5);
            const Vector sternPos=shipPos+Vector(350.0, 0.0, -500.0);
            const Vector staleZonePos(-38232.0, 1115.0, -41726.0);
            const Identity noLive;
            Check(!ShouldSkipStaleBuilding(saved1623,expected1432,1432,false,noLive,false,true,shipPos,shipPos),
                "SkyFortress_Rescue_4637: ship in new container 1623 at saved ship position must load");
            Check(!ShouldSkipStaleBuilding(stern1624,old1496,1432,false,noLive,false,true,shipPos,sternPos),
                "cross-zone stern building near saved ship position must load");
            Check(ShouldSkipStaleBuilding(old1496,old1496,1432,false,noLive,false,true,shipPos,staleZonePos),
                "stale duplicate >2048u away must skip even when container matches stale metadata");
            Check(ShouldSkipStaleBuilding(saved1623,saved1623,1623,true,saved1623,true,true,shipPos,shipPos),
                "already-loaded live instance must skip duplicates");
            Check(!ShouldSkipStaleBuilding(expected1432,expected1432,1432,false,noLive,false,true,shipPos,shipPos),
                "normal matching container at ship position must load");
        }
        std::puts("PASS: per-save deck metadata, full object identities, relative height, pose validation, corruption and stale-data rejection.");
        return 0;
    }
    catch(const std::exception& e) { std::fprintf(stderr,"FAIL: %s\n",e.what()); return 1; }
}
