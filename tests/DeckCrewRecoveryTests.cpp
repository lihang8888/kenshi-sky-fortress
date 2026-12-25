// SPDX-License-Identifier: GPL-3.0-or-later
#include "DeckCrewRecovery.h"
#include <fstream>
#include <cstdio>
using namespace DeckCrewRecovery;
static void Check(bool valid,const char* why) { if(!valid) throw std::runtime_error(why); }
static std::string File(const std::string& path)
{
    std::ifstream in(path.c_str(),std::ios::binary);
    Check(in.good(),"fixture unavailable");std::ostringstream data;data<<in.rdbuf();return data.str();
}
int main(int argc,char** argv)
{
    try
    {
        Check(!SafeName("../a") && !SafeName("c:bad") && !SafeName("a/b") && SafeName("squad_1"),"unsafe name");
        const Vector feet(110084.90625,1122.9143,-13224.47),hit(feet.x,1112.34,feet.z),nav(110085,1112.04,-13225.3);
        Check(SameColumn(Vector(feet.x,100,feet.z),feet) && !SameColumn(feet+Vector(3,0,0),feet) &&
            !SameColumn(feet+Vector(0,3,0),feet),"moved since loading");
        Check(Landing(feet,hit,nav,1) && !Landing(feet,hit,feet,1) && !Landing(feet,hit,nav,.5) &&
            !Landing(feet,hit-Vector(0,4,0),nav,1),"wrong floor or slope");
        for(size_t n=0;n<12;++n)
        {
            bool rejected=false;
            try { Scan a;a.parse(std::string(n,0),false); } catch(const std::exception&) { rejected=true; }
            Check(rejected,"truncated header");
        }
        DeckSave::Snapshot sample;sample.present=true;sample.position=Vector(110401,1046,-12798);
        Candidate worker;worker.actor.type=1;worker.actor.index=6;worker.actor.serial=99;
        worker.floor=1;worker.world=feet;worker.model="actor";
        worker.room.container=19;worker.room.index=52;worker.room.serial=12;
        DeckSave::BuildingRecord room;room.identity=worker.room;
        Check(!MissingInterior(sample,worker),"unregistered building");
        sample.buildings.push_back(room);
        Check(MissingInterior(sample,worker),"verified missing candidate");
        sample.buildings.push_back(room);
        Check(!MissingInterior(sample,worker),"ambiguous room");
        sample.buildings.pop_back();
        worker.world.y=100;
        Check(!MissingInterior(sample,worker),"native ground position");
        worker.world=feet;
        DeckSave::Person already;already.identity=worker.actor;sample.people.push_back(already);
        Check(!MissingInterior(sample,worker),"never duplicate registered passengers");
        if(argc==2)
        {
            const std::string root=std::string(argv[1])+"/";
            DeckSave::Snapshot snap;
            Check(DeckSave::Decode(File(root+"floating-base-movement-lab.state"),snap),"metadata");
            Scan index;index.parse(File(root+"quick.save"),true);
            std::vector<Candidate> all,missing;
            for(size_t i=0;i<index.squads.size();++i)
            {
                const Squad& squad=index.squads[i];Scan file;
                const std::string bytes=File(root+"squad"+squad.name.substr(squad.name.rfind('_'))+".platoon");
                file.parse(bytes,false);file.append(squad,all);
                Squad stale=squad;++stale.id.containerSerial;
                std::vector<Candidate> wrong;file.append(stale,wrong);Check(wrong.empty(),"reused squad");
            }
            for(size_t i=0;i<all.size();++i) if(MissingInterior(snap,all[i])) missing.push_back(all[i]);
            std::printf("215 native=%u deck=%u omitted=%u\n",unsigned(all.size()),unsigned(snap.people.size()),unsigned(missing.size()));
            Check(all.size()==29 && snap.people.size()==28 && missing.size()==1,"215 roster mismatch");
            Candidate c=missing[0];
            Check(c.actor.serial==1633789056U && c.room.index==5229 && c.room.serial==1300781312U &&
                c.floor==1 && (c.world-feet).dot(c.world-feet)<.01 && c.model=="15258-Dialogue.mod","wrong actor");
            ++c.room.serial;Check(!MissingInterior(snap,c),"wrong room");
            c=missing[0];DeckSave::Person p;p.identity=c.actor;p.templateID=c.model;p.floor=c.floor;
            p.localPosition=hit-snap.position;snap.people.push_back(p);
            DeckSave::Snapshot restored;
            Check(DeckSave::Decode(DeckSave::Encode(snap),restored) && !MissingInterior(restored,c) &&
                restored.people.size()==29 && restored.buildings.size()==311,"216 roundtrip");
            std::puts("PASS 215 fixture: actor 6:1633789056 room 5229, 29 crew and 311 buildings on roundtrip");
        }
        std::puts("PASS DeckCrewRecovery: native identity, position and landing guards");
    } catch(const std::exception& e) {std::puts(e.what());return 1;}
    return 0;
}
