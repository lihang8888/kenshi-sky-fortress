// SPDX-License-Identifier: GPL-3.0-or-later
#include "DeckZoneSave.h"
#include "DeckLoadIdentity.h"
#include <fstream>
#include <cstdio>
using namespace DeckZoneSave;
static void Check(bool ok,const char* message) { if(!ok) throw std::runtime_error(message); }
static std::string File(const std::string& path)
{
    std::ifstream f(path.c_str(),std::ios::binary);
    Check(f.good(),"fixture unavailable");
    std::ostringstream out; out<<f.rdbuf();return out.str();
}
static bool Rejected(const std::string& data,const DeckSave::Snapshot& s)
{
    try { Inspect(data,s); } catch(const std::runtime_error&) { return true; }
    return false;
}
static void Replay(const std::string& source,const std::string& rescue)
{
    DeckSave::Snapshot s;
    Check(DeckSave::Decode(File(source+"/floating-base-movement-lab.state"),s) &&
        s.hasPilot && s.people.size()==6 && s.buildings.size()==1,"native rescue metadata");
    const std::string a="/zone/zone.23.35.zone",b="/zone/zone.24.35.zone";
    const ZoneIndex before=ReadIndex(File(source+"/quick.save")),first=ReadIndex(File(rescue+"/quick.save"));
    Check(before.cells.size()==6 && before.contains(a.substr(1)) && !before.contains(b.substr(1)) &&
        first.cells==before.cells,"4626 still has an unlisted zone");
    const std::string original=File(source+b);
    const Entry current=Inspect(File(source+a),s),old=Inspect(original,s);
    Check(current.current && !current.standalone && CanRetire(current,old),"historical duplicate");
    Check(Retire(original,current,old)==File(rescue+b),"exact native bytes including allocator tail");
    {
        std::set<std::string> stale;stale.insert(s.instanceID);
        size_t removed=0;
        Check(RetireByUIDs(original,stale,removed)==File(rescue+b) && removed==1,"RetireByUIDs exact parity");
    }
    Check(Inspect(File(rescue+a),s).current,"repaired save is canonical");
    for(size_t i=0;i<original.size();i+=17)
    {
        if(!Rejected(original.substr(0,i),s))
        {
            Entry truncated=Inspect(original.substr(0,i),s);
            Check(truncated.itemEnd<=i && truncated.stateEnd<=i,"no reads past end");
        }
    }
    std::string corrupt=original;
    corrupt[11]=127;Check(Rejected(corrupt,s),"invalid count");
    s.position.x+=100;
    Check(!Inspect(File(source+a),s).current,"wrong pose");
    s.templateID+="other";Check(Rejected(original,s),"wrong template");
    std::puts("PASS archived conflicting save and byte-exact retired zone");
}
int main(int argc,char** argv)
{
    try
    {
        Check(IsZoneKey("zone/zone.1.2.zone") && IsZoneKey("zone\\zone.23.35.zone"),"native filenames");
        Check(!IsZoneKey("zone/zone.64.0.zone") && !IsZoneKey("zone/zone.2.4.zoneX") &&
            !IsZoneKey("../zone.23.35.zone"),"untrusted filename");
        int owner=1,other=2;
        int* editor=&owner;
        try
        {
            GameSaveView<int> view(editor);Check(!editor,"native normal game scope");
            { GameSaveView<int> nested(editor);Check(!editor,"nested furniture"); }
            throw 1;
        }
        catch(int) {}
        Check(editor==&owner,"editor restored after exception");
        { GameSaveView<int> view(editor);editor=&other; }
        Check(editor==&other,"preserve replacement");
        InteriorRecord rec;
        rec.field("internalbuildings-12I",42);
        rec.field("internalbuildings-12S",101);
        rec.field("isInsideBuildingI",10);rec.field("isInsideBuilding0I",22);
        Check(rec.children["12"].index==42 && rec.children["12"].serial==101 && rec.parent.index==10,"parent and child fields");
        LoadedRoom room;
        room.saved.container=2264;room.saved.containerSerial=11111;room.saved.index=5;room.saved.serial=3476928768U;
        room.live=room.saved;room.live.container=2265;
        DeckSave::Identity child=room.live;child.index=58;child.serial=2130493184U;
        {
            ListedBuildings rows;
            ZoneItemSpan parentRow,childRow;
            parentRow.id=room.saved;parentRow.uid="house";parentRow.model="shell";
            parentRow.stateKey="house-S23";parentRow.stateStart=100;
            childRow.id=child;childRow.parent=room.saved;childRow.uid="chair";childRow.model="seat";
            childRow.stateKey="chair-S23";childRow.stateStart=200;
            InteriorAudit links;
            links.links[child]=room.saved;links.expected=1;
            rows.add(childRow,true);
            Check(!rows.resolve(links) && !links.matched,"missing room");
            rows.add(parentRow,true);
            Check(rows.resolve(links)==1 && links.matched==1,"child zone read before room");
            ++links.links[child].serial;
            Check(!rows.resolve(links) && !links.matched,"stale parent serial");
            links.links[child]=room.saved;
            links.repeated.insert(child);
            Check(!rows.resolve(links) && !links.matched,"multiple room claims");
            links.repeated.clear();
            rows.add(childRow,false);
            Check(!rows.resolve(links) && !links.matched,"duplicate saved child");
        }
        room.children.push_back(child);
        std::vector<LoadedRoom> rooms(1,room);
        Check(RoomFor(rooms,room.saved,child) && RoomFor(rooms,room.saved,child)->live.container==2265,"cross-sector parent");
        Check(!RoomFor(rooms,room.live,child),"wrong saved parent");
        ++child.serial;Check(!RoomFor(rooms,room.saved,child),"reused child index");--child.serial;
        rooms.push_back(room);Check(!RoomFor(rooms,room.saved,child),"ambiguous room");
        rooms.resize(1);rooms[0].children.push_back(child);Check(!RoomFor(rooms,room.saved,child),"duplicate child");
        Entry a,b;
        a.current=true; a.id.container=2264;a.id.index=2227;a.id.serial=3360473600U;
        a.owner="player"; b=a;b.current=false;b.standalone=true;b.id.container=2265;
        Check(CanRetire(a,b) && !CanRetire(b,a),"canonical and old");
        b.id.index++;Check(!CanRetire(a,b),"different instance");b.id.index--;
        b.id.serial++;Check(!CanRetire(a,b),"different serial");b.id.serial--;
        b.standalone=false;Check(!CanRetire(a,b),"other objects in old zone");b.standalone=true;
        b.owner="other";Check(!CanRetire(a,b),"different faction");b.owner=a.owner;
        b.current=true;Check(!CanRetire(a,b),"ambiguous");b.current=false;
        b.id.container=a.id.container;Check(!CanRetire(a,b),"same container");
        if(argc==2)
        {
            const std::string root=std::string(argv[1])+"/";
            DeckSave::Snapshot snap;
            Check(DeckSave::Decode(File(root+"floating-base-movement-lab.state"),snap),"210 metadata");
            InteriorAudit audit;ListedBuildings listed;
            audit.tracked.push_back(snap.platform);
            for(size_t i=0;i<snap.buildings.size();++i) audit.tracked.push_back(snap.buildings[i].identity);
            const char* files[]={"zone.44.5.zone","zone.50.8.zone","zone.51.8.zone"};
            for(int i=0;i<3;++i)
            {
                std::string bytes=File(root+files[i]);
                Inspect(bytes,snap,&audit,bytes.find(snap.instanceID)==std::string::npos);
                ZoneSummary z;InspectZoneBuildings(bytes,z,true);
                for(size_t j=0;j<z.items.size();++j) listed.add(z.items[j],true);
            }
            std::printf("210 native expected=%u local=%u ",unsigned(audit.expected),unsigned(audit.matched));
            const size_t across=listed.resolve(audit);
            std::printf("cross=%u matched=%u\n",unsigned(across),unsigned(audit.matched));
            Check(audit.expected==200 && audit.matched==200 && across==2,"210 furniture replay");
        }
        if(argc>=3) Replay(argv[1],argv[2]);
        if(argc>=4)
        {
            const std::string dir=argv[3];
            DeckSave::Snapshot s;
            Check(DeckSave::Decode(File(dir+"/floating-base-movement-lab.state"),s) && s.platform.container==2265 &&
                s.homeX==24 && s.homeZ==35 && s.hasPilot && s.people.size()==6 && s.buildings.size()==1 &&
                s.buildings[0].identity.container==2264 && s.buildings[0].homeX==23,"split zone save");
            const ZoneIndex after=ReadIndex(File(dir+"/quick.save"));
            Check(after.cells.size()==7 && after.contains("zone/zone.23.35.zone") && after.contains("zone/zone.24.35.zone"),
                "native region manifest");
            Check(Inspect(File(dir+"/zone/zone.24.35.zone"),s).current &&
                File(dir+"/zone/zone.23.35.zone").find(s.instanceID)==std::string::npos,"single current ship");
            std::puts("PASS 4627 native index, relocated ship, house, crew and pilot");
        }
        if(argc>=5)
        {
            DeckSave::Snapshot s;
            Check(DeckSave::Decode(File(std::string(argv[4])+"/floating-base-movement-lab.state"),s),"deck save");
            InteriorAudit audit;
            for(size_t j=0;j<s.buildings.size();++j) audit.tracked.push_back(s.buildings[j].identity);
            Inspect(File(std::string(argv[4])+"/zone/zone.23.35.zone"),s,&audit,true);
            Inspect(File(std::string(argv[4])+"/zone/zone.24.35.zone"),s,&audit);
            Check(audit.parents==2 && !audit.marked && audit.expected==4 && !audit.matched,"four missing items from failed save");
            InteriorAudit baseline;
            DeckSave::Identity h;h.container=2202;h.containerSerial=11111;h.index=160;h.serial=3163330048U;
            baseline.tracked.push_back(h);
            Inspect(File(std::string(argv[3])+"/zone/zone.25.34.zone"),s,&baseline,true);
            Check(baseline.marked==1 && baseline.expected==17 && baseline.matched==17,"intact native layout");
            std::puts("PASS interior replay: detected 0/4 missing save and 17/17 intact layout");
        }
        if(argc>=7)
        {
            for(int i=5;i<=6;++i)
            {
                const std::string path=argv[i];
                DeckSave::Snapshot s;
                Check(DeckSave::Decode(File(path+"/floating-base-movement-lab.state"),s) && s.hasPilot &&
                    s.people.size()==6 && s.buildings.size()==2 && s.buildings[0].identity.container==(i==5?2264U:2265U),"room metadata");
                const ZoneIndex index=ReadIndex(File(path+"/quick.save"));
                Check(index.contains("zone/zone.23.35.zone") && index.contains("zone/zone.24.35.zone"),"registered native zones");
                InteriorAudit audit;
                for(size_t j=0;j<s.buildings.size();++j) audit.tracked.push_back(s.buildings[j].identity);
                Inspect(File(path+"/zone/zone.23.35.zone"),s,&audit,true);
                Check(Inspect(File(path+"/zone/zone.24.35.zone"),s,&audit).current,"one current platform");
                Check(audit.parents==2 && audit.expected==5 && audit.matched==5,"real storm house records");
            }
            std::puts("PASS 4628/4629 storm house with 5/5 intact beds across zone migration");
        }
        if(argc>=9)
        {
            DeckSave::Snapshot old,current,reload;
            const std::string prev=argv[7],added=argv[8];
            Check(DeckSave::Decode(File(prev+"/floating-base-movement-lab.state"),old) && !old.station,"4629 original");
            Check(DeckSave::Decode(File(added+"/floating-base-movement-lab.state"),current) && current.station &&
                current.stationLow && current.stationTown.container==325 && current.stationTown.containerSerial==37475584 &&
                current.stationTown.index==0 && current.stationTown.serial==0,"4630 power binding");
            Check(DeckSave::Decode(DeckSave::Encode(current),reload) && reload.station && !reload.hasPilot &&
                reload.people.size()==6 && reload.buildings.size()==7 && DeckSave::Same(reload.stationTown,current.stationTown),"4630 resave");
            current.station=false;
            Check(DeckSave::Encode(current)==DeckSave::Encode(old),"other metadata preserved");
            InteriorAudit audit;
            for(size_t j=0;j<reload.buildings.size();++j) audit.tracked.push_back(reload.buildings[j].identity);
            Check(Inspect(File(added+"/zone/zone.24.35.zone"),reload,&audit).current && audit.expected==5 && audit.matched==5,"4630 room replay");
            std::puts("PASS 4630 station reload, re-save, retraction and five original beds");
        }
        if(argc>=11)
        {
            DeckSave::Snapshot prior,cur,reload;
            Check(DeckSave::Decode(File(std::string(argv[9])+"/floating-base-movement-lab.state"),prior) && !prior.hasDrive,"4630 legacy drive");
            Check(DeckSave::Decode(File(std::string(argv[10])+"/floating-base-movement-lab.state"),cur) && cur.hasDrive,"4631 settings");
            Check(DeckSave::Decode(DeckSave::Encode(cur),reload) && reload.hasDrive && reload.drive.speed==75 &&
                reload.drive.target && reload.drive.agl==653.39 && reload.drive.follow && reload.drive.ship &&
                !reload.drive.cockpit && reload.drive.camera==1 && reload.hasPilot && !reload.station &&
                reload.people.size()==6 && reload.buildings.size()==7,"4631 helm and cruise");
            cur.hasDrive=false;
            Check(DeckSave::Encode(cur)==DeckSave::Encode(prior),"only settings changed");
            std::puts("PASS 4631 original pilot, deck and drive settings round trip");
        }
        if(argc>=12)
        {
            const std::string live=argv[11];
            DeckSave::Snapshot saved,again;
            Check(DeckSave::Decode(File(live+"/floating-base-movement-lab.state"),saved) &&
                  DeckSave::Decode(DeckSave::Encode(saved),again) && again.hasPilot && again.station && !again.stationLow &&
                  again.hasDrive && again.drive.camera==2 && again.drive.speed==75 && again.drive.follow &&
                  again.drive.agl>416.75 && again.drive.agl<416.76 && again.people.size()==6 &&
                  again.buildings.size()==7,"4631 player flight with station");
            InteriorAudit audit;
            for(size_t j=0;j<again.buildings.size();++j) audit.tracked.push_back(again.buildings[j].identity);
            Check(Inspect(File(live+"/zone/zone.24.35.zone"),again,&audit).current &&
                  audit.expected==5 && audit.matched==5,"4631 player room replay");
            std::puts("PASS 4631 after player flight, six crew, station, five beds and cruise");
        }
        if(argc>=13)
        {
            const std::string src=argv[11],path=argv[12];
            DeckSave::Snapshot old,s;
            Check(DeckSave::Decode(File(src+"/floating-base-movement-lab.state"),old) &&
                  DeckSave::Decode(File(path+"/floating-base-movement-lab.state"),s) &&
                  s.homeX==28 && s.homeZ==36 && s.platform.container==2333 && s.platform.index==250 &&
                  s.buildings.size()==7 && s.buildings.size()==old.buildings.size(),"4633 home");
            const ZoneIndex index=ReadIndex(File(path+"/quick.save"));
            Check(index.contains("zone/zone.24.35.zone") && index.contains("zone/zone.28.36.zone"),"both zones registered");
            InteriorAudit audit;
            for(size_t i=0;i<s.buildings.size();++i)
            {
                Check(s.buildings[i].identity.container==2333 && s.buildings[i].homeX==28 && s.buildings[i].homeZ==36,"child container");
                audit.tracked.push_back(s.buildings[i].identity);
                old.buildings[i].identity.container=2333;old.buildings[i].identity.index=s.buildings[i].identity.index;
                old.buildings[i].homeX=28;old.buildings[i].homeZ=36;
            }
            old.homeX=28;old.homeZ=36;old.platform.container=2333;old.platform.index=250;
            Check(DeckSave::Encode(old)==DeckSave::Encode(s),"4633 only changed addresses");
            const Entry moved=Inspect(File(path+"/zone/zone.28.36.zone"),s,&audit);
            Check(moved.current && !moved.standalone && audit.parents==7 && audit.matched==5 && audit.expected==5 &&
                  Rejected(File(path+"/zone/zone.24.35.zone"),s),"4633 unique ship and rooms");
            std::puts("PASS 4633 mixed destination, one ship, 5/5 beds, pilot, station, controls and crew unchanged");
        }
        if(argc>=15)
        {
            const std::string src=argv[13],path=argv[14];
            DeckSave::Snapshot old,s,reload;
            Check(DeckSave::Decode(File(src+"/floating-base-movement-lab.state"),old) &&
                  DeckSave::Decode(File(path+"/floating-base-movement-lab.state"),s) && s.moored && !s.station &&
                  s.hasPilot && s.people.size()==6 && s.homeX==29 && s.homeZ==37 && s.platform.container==2398 &&
                  s.buildings.size()==7 && old.buildings.size()==7 && DeckSave::Decode(DeckSave::Encode(s),reload) &&
                  reload.moored,"4634 control, crew and mooring");
            const ZoneIndex index=ReadIndex(File(path+"/quick.save"));
            Check(index.contains("zone/zone.29.37.zone") && index.contains("zone/zone.28.36.zone"),"4634 zones");
            InteriorAudit audit;
            for(size_t i=0;i<s.buildings.size();++i)
            {
                audit.tracked.push_back(s.buildings[i].identity);
                old.buildings[i].identity.container=2398;
                old.buildings[i].homeX=29;old.buildings[i].homeZ=37;
            }
            old.moored=true;old.homeX=29;old.homeZ=37;old.platform.container=2398;
            Check(DeckSave::Encode(old)==DeckSave::Encode(s),"4634 only changed addresses and mooring");
            Check(Inspect(File(path+"/zone/zone.29.37.zone"),s,&audit).current && audit.matched==5 && audit.expected==5 &&
                  Rejected(File(path+"/zone/zone.28.36.zone"),s),"4634 unique ship and rooms");
            std::puts("PASS 4634, moored, one ship, 5/5 beds, six crew, pilot, controls, generation off");
        }
        if(argc>=17)
        {
            const std::string src=argv[15],path=argv[16];
            DeckSave::Snapshot old,s,reload;
            Check(DeckSave::Decode(File(src+"/floating-base-movement-lab.state"),old) &&
                  DeckSave::Decode(File(path+"/floating-base-movement-lab.state"),s) && !s.moored && !s.station &&
                  s.hasPilot && s.people.size()==6 && s.homeX==30 && s.homeZ==37 && s.platform.container==2399 &&
                  s.buildings.size()==7 && old.buildings.size()==7 && DeckSave::Decode(DeckSave::Encode(s),reload) &&
                  !reload.moored,"4635 control, crew and mooring");
            const ZoneIndex index=ReadIndex(File(path+"/quick.save"));
            Check(index.contains("zone/zone.30.37.zone") && index.contains("zone/zone.29.37.zone"),"4635 zones");
            InteriorAudit audit;
            for(size_t i=0;i<s.buildings.size();++i)
            {
                audit.tracked.push_back(s.buildings[i].identity);
                old.buildings[i].identity.container=2399;
                old.buildings[i].homeX=30;old.buildings[i].homeZ=37;
            }
            old.homeX=30;old.homeZ=37;old.platform.container=2399;
            Check(DeckSave::Encode(old)==DeckSave::Encode(s),"4635 only changed addresses");
            Check(Inspect(File(path+"/zone/zone.30.37.zone"),s,&audit).current && audit.matched==5 && audit.expected==5 &&
                  Rejected(File(path+"/zone/zone.29.37.zone"),s),"4635 unique ship and rooms");
            std::puts("PASS 4635, airborne, one ship, 5/5 beds, six crew, pilot, controls, generation off");
        }
        if(argc>=19)
        {
            const std::string src=argv[17],path=argv[18];
            DeckSave::Snapshot old,s,reload;
            Check(DeckSave::Decode(File(src+"/floating-base-movement-lab.state"),old) &&
                  DeckSave::Decode(File(path+"/floating-base-movement-lab.state"),s) && !s.moored && !s.station &&
                  old.hasPilot && !s.hasPilot && s.remote && s.people.size()==6 && s.homeX==32 && s.homeZ==37 &&
                  s.platform.container==2401 && s.buildings.size()==7 && old.buildings.size()==7 &&
                  DeckSave::Decode(DeckSave::Encode(s),reload) && reload.remote,"4636 control and crew");
            const ZoneIndex index=ReadIndex(File(path+"/quick.save"));
            Check(index.contains("zone/zone.30.37.zone") && index.contains("zone/zone.31.37.zone") &&
                  index.contains("zone/zone.32.37.zone"),"4636 zones");
            InteriorAudit audit;
            for(size_t i=0;i<s.buildings.size();++i)
            {
                audit.tracked.push_back(s.buildings[i].identity);
                const bool west=old.buildings[i].identity.index==243;
                old.buildings[i].identity.container=west?2400:2401;
                old.buildings[i].homeX=west?31:32;
            }
            old.homeX=32;old.platform.container=2401;old.remote=true;old.hasPilot=false;
            Check(DeckSave::Encode(old)==DeckSave::Encode(s),"4636 only changed addresses and pilot");
            Inspect(File(path+"/zone/zone.31.37.zone"),s,&audit,true);
            Check(audit.parents==1 && Inspect(File(path+"/zone/zone.32.37.zone"),s,&audit).current &&
                  audit.parents==7 && audit.matched==5 && audit.expected==5 &&
                  Rejected(File(path+"/zone/zone.30.37.zone"),s) && Rejected(File(path+"/zone/zone.31.37.zone"),s),
                  "4636 unique ship and rooms");
            std::puts("PASS 4636, two active zones, one ship, 5/5 beds, six crew, remote, controls, generation off");
        }
        if(argc>=20)
        {
            const std::string src=argv[17],path=argv[19];
            DeckSave::Snapshot old,s;
            Check(DeckSave::Decode(File(src+"/floating-base-movement-lab.state"),old) &&
                  DeckSave::Decode(File(path+"/floating-base-movement-lab.state"),s) &&
                  old.hasPilot && s.remote && !s.hasPilot && s.people.size()==6 && s.buildings.size()==7 &&
                  old.buildings.size()==7,"4637 control and crew");
            const ZoneIndex index=ReadIndex(File(path+"/quick.save"));
            Check(index.contains("zone/zone.30.37.zone") && index.contains("zone/zone.31.37.zone") &&
                  !index.contains("zone/zone.32.37.zone"),"4637 single destination");
            InteriorAudit audit;
            for(size_t i=0;i<s.buildings.size();++i)
            {
                audit.tracked.push_back(s.buildings[i].identity);
                old.buildings[i].identity.container=2400;
                old.buildings[i].homeX=31;
            }
            old.platform.container=2400;old.homeX=31;old.position.x-=1280;old.hasPilot=false;old.remote=true;
            Check(DeckSave::Encode(old)==DeckSave::Encode(s),"4637 settings and relative poses");
            Check(Inspect(File(path+"/zone/zone.31.37.zone"),s,&audit).current && audit.parents==7 &&
                  audit.matched==5 && audit.expected==5 && Rejected(File(path+"/zone/zone.30.37.zone"),s),
                  "4637 unique ship and rooms");
            std::puts("PASS 4637 single owner, six crew, two houses, 5/5 beds, remote controls");
        }
        {
            LoadedRoom rescueRoom;
            rescueRoom.uid="22-zone31.38-INGAME";
            rescueRoom.model="4028-TwoStorey.mod";
            rescueRoom.saved.container=2464;rescueRoom.saved.containerSerial=11111;
            rescueRoom.saved.index=38;rescueRoom.saved.serial=3344726528U;
            rescueRoom.live.container=2399;rescueRoom.live.containerSerial=11111;
            rescueRoom.live.index=90;rescueRoom.live.serial=12345U;
            for(unsigned int i=0;i<40;++i)
            {
                DeckSave::Identity bat;
                bat.container=2399;bat.containerSerial=11111;
                bat.index=127+i;bat.serial=500000U+i*13U;
                rescueRoom.children.push_back(bat);
            }
            std::vector<LoadedRoom> rescueRooms(1,rescueRoom);
            for(unsigned int i=0;i<40;++i)
            {
                const DeckSave::Identity& bat=rescueRoom.children[i];
                const LoadedRoom* factoryHit=RoomFor(rescueRooms,rescueRoom.saved,bat);
                const LoadedRoom* stateHit=RoomFor(rescueRooms,rescueRoom.saved,bat);
                Check(factoryHit && stateHit &&
                    factoryHit->live.container==2399 && factoryHit->live.index==90 && factoryHit->live.serial==12345U &&
                    stateHit->live.container==2399 && stateHit->live.index==90 && stateHit->live.serial==12345U,
                    "40-battery factory and state room rebind");
                Check(!RoomFor(rescueRooms,rescueRoom.live,bat),"no double rebind after live parent assigned");
            }
            DeckSave::Identity unrelated=rescueRoom.live;unrelated.index=167;unrelated.serial=999999U;
            Check(!RoomFor(rescueRooms,rescueRoom.saved,unrelated),"unrelated furniture handle rejected");
        }
        {
            struct Writer
            {
                std::string buf;
                void u32(unsigned int v) { buf.append(reinterpret_cast<const char*>(&v),4); }
                void str(const std::string& s) { u32(static_cast<unsigned int>(s.size()));buf.append(s); }
                void zeros(size_t n) { buf.append(n,'\0'); }
                void state(const std::string& key,unsigned int hC,unsigned int hI,unsigned int hS,
                    unsigned int pC,unsigned int pI,unsigned int pS)
                {
                    u32(0);u32(35);u32(0);str("Name");str(key);u32(0);
                    for(int sec=0;sec<7;++sec)
                    {
                        if(sec!=2) { u32(0);continue; }
                        const unsigned int fields=(pI!=0)?6U:3U;
                        u32(fields);
                        str("handleC");u32(hC);str("handleI");u32(hI);str("handleS");u32(hS);
                        if(pI!=0) { str("isInsideBuildingC");u32(pC);str("isInsideBuildingI");u32(pI);str("isInsideBuildingS");u32(pS); }
                    }
                    u32(0);u32(0);
                }
            } w;
            w.u32(15);w.u32(1);w.u32(5); // 1 buildinglist + 4 state records
            w.u32(0);w.u32(30);w.u32(0);w.str("");w.str("0-buildinglist");w.u32(0);
            for(int sec=0;sec<7;++sec) w.u32(0);
            w.u32(0);w.u32(4); // 4 items: vanilla, movedHouse, bat1, bat2
            w.str("1-vanilla");w.str("modA");w.zeros(28);w.u32(1);w.str("1-vanilla-S23");
            w.str("22-moved");w.str("4028-TwoStorey.mod");w.zeros(28);w.u32(1);w.str("22-moved-S23");
            w.str("71-bat");w.str("1855-gamedata.base");w.zeros(28);w.u32(1);w.str("71-bat-S23");
            w.str("73-bat");w.str("1855-gamedata.base");w.zeros(28);w.u32(1);w.str("73-bat-S23");
            w.state("1-vanilla-S23",2399,1,111,0,0,0);
            w.state("22-moved-S23",2464,38,3344726528U,0,0,0);
            w.state("71-bat-S23",2399,127,5001U,2464,38,3344726528U);
            w.state("73-bat-S23",2399,128,5002U,2464,38,3344726528U);
            // Allocator tail
            w.u32(2);w.u32(77);w.u32(88);w.u32(0);
            const std::string tail=w.buf.substr(w.buf.size()-16);

            ZoneSummary beforeSum,afterSum;
            InspectZoneBuildings(w.buf,beforeSum);
            Check(beforeSum.recordCount==5 && beforeSum.itemCount==4 && beforeSum.items.size()==4,"mixed zone parsed");

            std::set<std::string> stale;stale.insert("22-moved");
            size_t removed=0;
            const std::string cleaned=RetireByUIDs(w.buf,stale,removed);
            Check(removed==3,"moved house + 2 interior batteries retired");
            Check(cleaned.size()>=16 && cleaned.substr(cleaned.size()-16)==tail,"allocator tail preserved verbatim");
            InspectZoneBuildings(cleaned,afterSum);
            Check(afterSum.recordCount==2 && afterSum.itemCount==1 && afterSum.items.size()==1 &&
                afterSum.items[0].uid=="1-vanilla" && afterSum.items[0].id.index==1,"vanilla house and state untouched");

            size_t noopRemoved=99;
            Check(RetireByUIDs(cleaned,stale,noopRemoved)==cleaned && noopRemoved==0,"no-op on clean zone");
        }
        {
            std::vector<DeckSave::BuildingRecord> deck(2);
            deck[0].instanceID="79-zone24.24-INGAME";deck[0].templateID="5363-gamedata.base";
            deck[1].instanceID="14-zone31.37-INGAME";deck[1].templateID="4030-TwoStorey.mod";
            DeckSave::Identity child,parent;
            child.container=parent.container=1561;child.containerSerial=parent.containerSerial=11111;
            child.index=25;child.serial=2979248128U;parent.index=15;parent.serial=2410766592U;
            deck[0].identity=child;deck[1].identity=parent;
            Check(MountParent(deck,child,parent)==&deck[1],"mounted light not resolved");
            Check(!MountParent(deck,child,child),"self mounted");
            DeckSave::Identity stale=parent; ++stale.serial;
            Check(!MountParent(deck,child,stale),"reused parent slot");
            stale=child;++stale.containerSerial;
            Check(!MountParent(deck,stale,parent),"stale child");
            deck.push_back(deck[1]);
            Check(!MountParent(deck,child,parent),"ambiguous parent");
            deck.pop_back();deck.push_back(deck[0]);
            Check(!MountParent(deck,child,parent),"ambiguous child");
            deck.pop_back();deck[1].instanceID=deck[0].instanceID;
            Check(!MountParent(deck,child,parent),"duplicate uid");
            deck.pop_back();
            Check(!MountParent(deck,child,parent),"untracked parent");
        }
        {
            using namespace DeckLoadIdentity;
            Snapshot ship;ship.present=true;ship.instanceID="ship";
            BuildingRecord b;b.instanceID="old";b.templateID="house";b.identity.container=1434;
            b.identity.containerSerial=11111;b.identity.index=4256;b.identity.serial=668823232;
            ship.buildings.push_back(b);
            Evidence e;e.owner="player";e.uid="native";e.model=b.templateID;e.id=b.identity;
            Links links;
            float offset=0;
            Check(LightOffset(410.7357483,100,offset) && fabs(100+offset-410.7357483)<0.001,"terrain interim offset");
            Check(LightOffset(410.7357483,360.2442627,offset) && fabs(offset-50.4914856)<0.001,"remount offset");
            Check(!LightOffset(410.7,-1000000,offset),"invalid terrain");
            {
                Identity turret,host;
                turret.container=1487;turret.containerSerial=11111;turret.index=1024;turret.serial=1160156288U;
                host.container=1551;host.containerSerial=11111;host.index=250;host.serial=3360473600U;
                Identity assigned=turret;assigned.container=host.container;assigned.index=700;
                Identity registered=turret,wrongHost=host; ++wrongHost.serial;
                Links pending;pending[turret]=host;
                Check(!CommitMount(pending,turret,host,turret,assigned,host,wrongHost,registered),"wrong parent");
                Check(!CommitMount(pending,turret,wrongHost,turret,assigned,host,host,registered),"wrong saved edge");
                Check(!CommitMount(pending,turret,host,turret,host,host,host,registered),"self mount");
                Check(!CommitMount(pending,turret,host,turret,Identity(),host,host,registered),"empty new identity");
                Check(!CommitMount(pending,turret,host,assigned,turret,host,host,registered),"stale live mapping");
                Check(pending.size()==1 && Same(registered,turret),"failed commit consumed pending or changed ID");
                Check(CommitMount(pending,turret,host,turret,assigned,host,host,registered) &&
                    pending.empty() && Same(registered,assigned),"migrated turret lost after mount");
                Check(!CommitMount(pending,turret,host,assigned,turret,host,host,registered),"repeated commit");
                pending[turret]=host;
                Check(CommitMount(pending,turret,host,assigned,assigned,host,host,registered) &&
                    Same(registered,assigned),"unchanged live handle");
            }
            Index valid;valid.add(e);Snapshot test=ship;
            Check(valid.resolve(test,links)==1 && test.buildings[0].instanceID=="native","native renumber missed");
            Check(valid.resolve(test,links)==0,"alias not idempotent");
            test=ship;valid.add(e);Check(!valid.resolve(test,links),"ambiguous identity");
            Index wrong;Evidence other=e;other.model="different";wrong.add(other);
            Check(!wrong.resolve(test,links),"wrong template");
            other=e;++other.id.serial;Index stale;stale.add(other);Check(!stale.resolve(test,links),"reused handle");
            other=e;other.position.x+=0.1;test=ship;Index driftSmall;driftSmall.add(other);Check(driftSmall.resolve(test,links)==1,"small position drift accepted");
            other=e;other.position.x+=0.4;test=ship;Index driftHalf;driftHalf.add(other);Check(driftHalf.resolve(test,links)==1,"moderate position drift accepted");
            other=e;other.position.x+=0.6;test=ship;Index far06;far06.add(other);Check(!far06.resolve(test,links),"wrong position 0.6u");
            other=e;other.position.x+=1.0;test=ship;Index far;far.add(other);Check(!far.resolve(test,links),"wrong position 1.0u");
            test=ship;valid.resolve(test,links);
            other=e;other.w=0;other.y=1;Index turn;turn.add(other);Check(!turn.resolve(test,links),"wrong rotation");
            other=e;other.uid=ship.instanceID;Index collision;collision.add(other);
            Check(!collision.resolve(test,links),"duplicate platform ID");
            BuildingRecord c=b;c.instanceID="lamp";c.templateID="light";c.identity.container=1498;
            test.buildings.push_back(c);other=e;other.uid=c.instanceID;other.model=c.templateID;
            other.id=c.identity;other.mounted=e.id;
            Index cross;cross.add(e);cross.add(other);
            Check(cross.resolve(test,links)==1 && links.size()==1,"cross-zone mount evidence");
            other.owner="foreign";Index foreign;foreign.add(e);foreign.add(other);
            foreign.resolve(test,links);Check(links.empty(),"foreign mount linked");

            // Direct cross-zone light/turret mounted on ship.platform must enter crossZone links.
            Snapshot platShip;platShip.present=true;platShip.instanceID="ship-plat";platShip.templateID="100005-FloatingBaseMovementLab.mod";
            platShip.platform.container=1433;platShip.platform.containerSerial=22222;platShip.platform.index=250;platShip.platform.serial=99887766;
            BuildingRecord bellyLamp;bellyLamp.instanceID="belly-lamp";bellyLamp.templateID="5363-gamedata.base";
            bellyLamp.identity.container=1496;bellyLamp.identity.containerSerial=33333;bellyLamp.identity.index=237;bellyLamp.identity.serial=44556677;
            platShip.buildings.push_back(bellyLamp);
            Evidence platEv;platEv.owner="player";platEv.uid=platShip.instanceID;platEv.model=platShip.templateID;platEv.id=platShip.platform;
            Evidence lampEv;lampEv.owner="player";lampEv.uid=bellyLamp.instanceID;lampEv.model=bellyLamp.templateID;lampEv.id=bellyLamp.identity;lampEv.mounted=platShip.platform;
            Index platCross;platCross.add(platEv);platCross.add(lampEv);
            Snapshot platTrial=platShip;Links platLinks;
            Check(platCross.resolve(platTrial,platLinks)==0 && platLinks.size()==1 && Same(platLinks[bellyLamp.identity],platShip.platform),
                "cross-zone child mounted directly on platform missed");

            // Same-zone child mounted directly on ship.platform must NOT enter crossZone links.
            Evidence sameZoneLamp=lampEv;sameZoneLamp.id.container=platShip.platform.container;
            Snapshot samePlatShip=platShip;samePlatShip.buildings[0].identity.container=platShip.platform.container;
            Index platSame;platSame.add(platEv);platSame.add(sameZoneLamp);Links samePlatLinks;
            platSame.resolve(samePlatShip,samePlatLinks);
            Check(samePlatLinks.empty(),"same-zone platform mount wrongly flagged cross-zone");

            // Reject platform link on foreign owner, wrong pose, wrong uid, or ambiguous platform handle.
            Evidence foreignLamp=lampEv;foreignLamp.owner="foreign";
            Index platForeign;platForeign.add(platEv);platForeign.add(foreignLamp);Links dummyLinks;
            platForeign.resolve(platTrial,dummyLinks);Check(dummyLinks.empty(),"foreign platform mount linked");
            Evidence badPosePlat=platEv;badPosePlat.position.x+=1.0;
            Index platBadPose;platBadPose.add(badPosePlat);platBadPose.add(lampEv);
            platBadPose.resolve(platTrial,dummyLinks);Check(dummyLinks.empty(),"pose-mismatched platform linked");
            Evidence badUidPlat=platEv;badUidPlat.uid="other-ship";
            Index platBadUid;platBadUid.add(badUidPlat);platBadUid.add(lampEv);
            platBadUid.resolve(platTrial,dummyLinks);Check(dummyLinks.empty(),"uid-mismatched platform linked");
            Index platAmbig;platAmbig.add(platEv);platAmbig.add(platEv);platAmbig.add(lampEv);
            platAmbig.resolve(platTrial,dummyLinks);Check(dummyLinks.empty(),"ambiguous platform linked");

            // ReadEvidence must accept unfinished blueprints (is complete == 0) while still rejecting destroyed objects.
            struct BlueprintZoneWriter
            {
                std::string buf;
                void u32(unsigned int v) { buf.append(reinterpret_cast<const char*>(&v),4); }
                void f32(float v) { buf.append(reinterpret_cast<const char*>(&v),4); }
                void u8(unsigned char v) { buf.push_back(static_cast<char>(v)); }
                void str(const std::string& s) { u32(static_cast<unsigned int>(s.size()));buf.append(s); }
                void item(const std::string& uid,const std::string& model,float x,float relY,float z)
                {
                    str(uid);str(model);
                    f32(x);f32(relY);f32(z);
                    f32(1.0f);f32(0.0f);f32(0.0f);f32(0.0f);
                    u32(1);str(uid+"-S23");
                }
                void state(const std::string& uid,unsigned int hC,unsigned int hI,unsigned int hS,
                    unsigned int mC,unsigned int mI,unsigned int mS,
                    float worldY,bool complete,bool destroyed,const std::string& owner)
                {
                    u32(0);u32(35);u32(0);str("Name");str(uid+"-S23");u32(0);
                    u32(2);str("is complete");u8(complete?1:0);str("destroyed");u8(destroyed?1:0);
                    u32(1);str("world Y pos");f32(worldY);
                    const unsigned int idFields=(mI!=0)?6U:3U;
                    u32(idFields);
                    str("handleC");u32(hC);str("handleI");u32(hI);str("handleS");u32(hS);
                    if(mI!=0) { str("mountedC");u32(mC);str("mountedI");u32(mI);str("mountedS");u32(mS); }
                    u32(0);u32(0);
                    u32(1);str("owner faction ID");str(owner);
                    u32(0);
                    u32(0);u32(0);
                }
            };
            // Case A: unfinished cross-zone mounted light on unfinished parent house; destroyed neighbor rejected.
            BlueprintZoneWriter zParent,zChild;
            zParent.u32(15);zParent.u32(1);zParent.u32(2);
            zParent.u32(0);zParent.u32(30);zParent.u32(0);zParent.str("");zParent.str("0-buildinglist");zParent.u32(0);
            for(int sec=0;sec<7;++sec) zParent.u32(0);
            zParent.u32(0);zParent.u32(1);
            zParent.item("bp-house","house",0.0f,10.0f,0.0f);
            zParent.state("bp-house",1434U,10U,1001U,0,0,0,10.0f,false,false,"player");
            zParent.u32(0);

            zChild.u32(15);zChild.u32(1);zChild.u32(3);
            zChild.u32(0);zChild.u32(30);zChild.u32(0);zChild.str("");zChild.str("0-buildinglist");zChild.u32(0);
            for(int sec=0;sec<7;++sec) zChild.u32(0);
            zChild.u32(0);zChild.u32(2);
            zChild.item("bp-turret","turret",2.0f,15.0f,3.0f);
            zChild.item("dead-lamp","light",4.0f,15.0f,3.0f);
            zChild.state("bp-turret",1498U,20U,2002U,1434U,10U,1001U,15.0f,false,false,"player");
            zChild.state("dead-lamp",1498U,21U,2003U,1434U,10U,1001U,15.0f,true,true,"player");
            zChild.u32(0);

            Index bpIndex;
            bpIndex.read(zParent.buf,1434U);
            bpIndex.read(zChild.buf,1498U);
            Check(bpIndex.items.size()==2,"blueprint accepted and destroyed rejected");
            Snapshot bpShip;bpShip.present=true;bpShip.instanceID="bp-ship";
            BuildingRecord bpHouse,bpTurret,deadLamp;
            bpHouse.instanceID="bp-house";bpHouse.templateID="house";
            bpHouse.identity.container=1434U;bpHouse.identity.index=10U;bpHouse.identity.serial=1001U;
            bpHouse.localPosition=Vector(0,10,0);
            bpTurret.instanceID="bp-turret";bpTurret.templateID="turret";
            bpTurret.identity.container=1498U;bpTurret.identity.index=20U;bpTurret.identity.serial=2002U;
            bpTurret.localPosition=Vector(2,15,3);
            deadLamp.instanceID="dead-lamp";deadLamp.templateID="light";
            deadLamp.identity.container=1498U;deadLamp.identity.index=21U;deadLamp.identity.serial=2003U;
            deadLamp.localPosition=Vector(4,15,3);
            bpShip.buildings.push_back(bpHouse);bpShip.buildings.push_back(bpTurret);bpShip.buildings.push_back(deadLamp);
            Links bpLinks;
            bpIndex.resolve(bpShip,bpLinks);
            Check(bpLinks.size()==1 && Same(bpLinks[bpTurret.identity],bpHouse.identity) && !bpLinks.count(deadLamp.identity),
                "unfinished cross-zone blueprint linked while destroyed object excluded");
        }
        std::puts("PASS native zone retirement eligibility");
        return 0;
    }
    catch(const std::exception& e) { std::fprintf(stderr,"FAIL %s\n",e.what());return 1; }
}
