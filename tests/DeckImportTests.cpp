// SPDX-License-Identifier: GPL-3.0-or-later
#include "DeckImport.h"
#include "VehicleStreaming.h"
#include <fstream>

static void Check(bool ok,const char* message)
{ if(!ok) throw std::runtime_error(message); }

static std::string Read(const std::string& path)
{
    std::ifstream in(path.c_str(),std::ios::binary);
    Check(in.good(),"missing replay file");
    std::ostringstream bytes;bytes<<in.rdbuf();return bytes.str();
}

// Optional read-only replay against a local save. No game runtime required.
static void Replay(const std::string& folder)
{
    DeckSave::Snapshot s;
    const std::string file=folder+"/floating-base-movement-lab.state";
    Check(DeckSave::Decode(Read(file),s) && s.present,"source snapshot");
    const std::string before=DeckSave::Encode(s);
    const DeckZoneSave::ZoneIndex listed=DeckZoneSave::ReadIndex(Read(folder+"/quick.save"));
    const std::set<unsigned int> cells=DeckImport::Cells(s);
    DeckLoadIdentity::Index index;
    for(std::set<unsigned int>::const_iterator i=cells.begin();i!=cells.end();++i)
    {
        Check(listed.cells.count(*i)!=0,"unlisted saved cell");
        std::ostringstream path;path<<folder<<"/zone/zone."<<(*i-1)%64<<'.'<<(*i-1)/64<<".zone";
        index.read(Read(path.str()),*i);
    }
    DeckLoadIdentity::Links links;
    index.resolve(s,links);
    DeckSave::Snapshot after;
    Check(DeckSave::Decode(Read(file),after) && DeckImport::SameSource(before,after),"source changed");
    after.buildings.swap(s.buildings);
    DeckImport::Plan(true,62).apply(after);
    const DeckImport::Audit audit(after,index);
    std::printf("source cells=%u platform=%d buildings=%u/%u crossZone=%u passengers=%u\n",
        unsigned(cells.size()),int(audit.platform),unsigned(audit.children),unsigned(after.buildings.size()),
        unsigned(links.size()),unsigned(after.people.size()));
    Check(audit.platform && audit.children==after.buildings.size(),"unverified saved buildings");
}

int main(int argc,char** argv)
{
    try
    {
        using namespace DeckSave;
        Snapshot s;s.present=true;s.instanceID="ship";s.templateID="ship.mod";
        s.platform.container=1498;s.platform.index=250;s.platform.serial=7;
        s.homeX=25;s.homeZ=23;s.position=Vector(-81003.34375,1863,-36808.8125);
        s.seeds.push_back(Vector());
        Person p;p.identity.type=1;p.identity.index=1;p.identity.serial=123;p.templateID="crew";
        s.people.push_back(p);s.pilot=p.identity;s.hasPilot=true;
        BuildingRecord b;b.instanceID="turret";b.templateID="turret.mod";b.identity=s.platform;
        b.homeX=24;b.homeZ=23;b.identity.container=1497;s.buildings.push_back(b);
        const std::string before=Encode(s);
        Snapshot after;
        Check(Decode(before,after) && DeckImport::SameSource(before,after),"stable source");
        after.position.y+=10;
        Check(!DeckImport::SameSource(before,after) && !DeckImport::SameSource("",s) &&
              !DeckImport::SameSource(before,Snapshot()),"changed or absent source");
        DeckImport::Plan normal(false,0),loadReset(false,1),import(true,62);
        Check(normal.recover && normal.crew && !loadReset.recover,"ordinary load rules");
        Check(import.recover && import.crew,"import flags 62");
        after=s;import.apply(after);
        Check(Encode(after)==before,"full import keeps crew and pilot");
        const std::set<unsigned int> cells=DeckImport::Cells(after);
        Check(cells.size()==2 && cells.count(VehicleStreaming::Container(VehicleStreaming::Cell(25,23))) &&
            cells.count(VehicleStreaming::Container(VehicleStreaming::Cell(24,23))) &&
            !cells.count(VehicleStreaming::Container(VehicleStreaming::Cell(14,24))),"saved homes differ from physical sector");
        for(int flags=0;flags<64;++flags)
        {
            DeckImport::Plan plan(true,flags);after=s;plan.apply(after);
            Check(after.present==((flags&4)!=0),"building flag");
            Check(after.hasPilot==((flags&7)==6) && after.hasPilot==!after.people.empty(),"squad and reset flags");
            if(after.present) Check(after.buildings.size()==1 && after.seeds.size()==1,"building-only recovery");
        }
        DeckLoadIdentity::Evidence root;root.id=s.platform;root.uid=s.instanceID;root.model=s.templateID;
        root.owner="player";root.position=s.position;
        DeckLoadIdentity::Evidence child=root;child.id=b.identity;child.uid=b.instanceID;child.model=b.templateID;
        DeckLoadIdentity::Index index;index.add(root);
        Check(DeckImport::Audit(s,index).children==0,"missing zone");
        index.add(child);Check(DeckImport::Audit(s,index).children==1,"matching deck");
        index.add(child);Check(DeckImport::Audit(s,index).children==0,"ambiguous deck");
        if(argc==2) Replay(argv[1]);
        std::puts("PASS deck import flags, slot isolation, split zone identities");
        return 0;
    }
    catch(const std::exception& e) { std::fprintf(stderr,"FAIL %s\n",e.what());return 1; }
}
