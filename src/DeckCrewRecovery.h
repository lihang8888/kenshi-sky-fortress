// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "DeckZoneSave.h"
#include "PassengerTransfer.h"

// Read-only cross-check of native type 15 saves. Only a linked player
// character instance can nominate a missing crew member, never a squad
// filename left behind in a reused slot, a position or a display name.
namespace DeckCrewRecovery
{
    using DeckZoneSave::Reader;
    using DeckZoneSave::Require;
    using DeckSave::Vector;
    struct Candidate
    {
        DeckSave::Identity actor,room;
        std::string model;
        Vector world;
        int floor;
        Candidate():floor(-1) {}
    };
    struct Squad
    {
        std::string name;
        DeckSave::Identity id;
    };
    struct Instance
    {
        Vector world;
        std::string model;
        std::vector<std::string> refs;
    };
    inline bool SafeName(const std::string& name)
    {
        return !name.empty() && name.size()<=192 && name.find("..")==std::string::npos &&
            name.find_first_of("/\\:*?\"<>|")==std::string::npos && name.find('\0')==std::string::npos &&
            name[0]!='.' && name[name.size()-1]!=' ' && name[name.size()-1]!='.';
    }
    struct Scan
    {
        std::vector<Squad> squads;
        std::map<std::string,Candidate> states;
        std::vector<Instance> actors;
        void parse(const std::string& bytes,bool index)
        {
            Reader r(bytes);
            Require(r.number()==15);r.number();
            unsigned int lists=0;
            for(unsigned int left=r.count();left;--left)
            {
                r.number();const unsigned int type=r.number();r.number();
                r.skip(r.count());const std::string uid=r.str();r.number();
                const bool person=!index && type==36,squad=index && type==34;
                Candidate item;
                std::string faction,name;
                const unsigned int widths[]={1,4,4,12,16};
                std::set<std::string> fields;
                for(unsigned int field=0;field<7;++field)
                    for(unsigned int n=r.count();n;--n)
                    {
                        if(!(person || squad) || (field!=2 && field!=5))
                        { r.skip(r.count());r.skip(field<5?widths[field]:r.count());continue; }
                        const std::string k=r.str();
                        if(field==2)
                        {
                            const unsigned int value=r.number();
                            if(k.compare(0,6,"handle")==0 || k.compare(0,9,"isindoors")==0 || k=="floor")
                            {
                                Require(fields.insert(k).second);
                                if(k=="floor") item.floor=static_cast<int>(value);
                                else if(k[0]=='h') DeckZoneSave::IdentityField(item.actor,k.substr(6),value);
                                else DeckZoneSave::IdentityField(item.room,k.substr(9),value);
                            }
                        }
                        else
                        {
                            const std::string value=r.str();
                            if(k==(person?"owner faction ID":"faction stringID"))
                            { Require(fields.insert(k).second);faction=value; }
                            if(k=="platoon stringID") { Require(fields.insert(k).second);name=value; }
                        }
                    }
                if(faction=="204-gamedata.base")
                {
                    if(squad)
                    {
                        Require(name==uid && SafeName(name) && squads.size()<128);
                        Squad a;a.name=name;a.id=item.actor;squads.push_back(a);
                    }
                    if(person) Require(states.size()<8192 && states.insert(std::make_pair(uid,item)).second);
                }
                for(unsigned int cat=r.count();cat;--cat)
                {
                    r.skip(r.count());
                    for(unsigned int n=r.count();n;--n) { r.skip(r.count());r.skip(12); }
                }
                const bool roster=!index && type==30;
                if(roster) Require(++lists==1);
                for(unsigned int n=r.count();n;--n)
                {
                    r.skip(r.count());
                    if(!roster)
                    {
                        r.skip(r.count());r.skip(28);
                        for(unsigned int j=r.count();j;--j) r.skip(r.count());
                        continue;
                    }
                    Require(actors.size()<8192);
                    Instance row;row.model=r.str();
                    row.world.x=r.real();row.world.y=r.real();row.world.z=r.real();r.skip(16);
                    for(unsigned int j=r.count();j;--j)
                    { Require(j<=512);row.refs.push_back(r.str()); }
                    actors.push_back(row);
                }
            }
            while(r.pos<bytes.size()) r.skip(4*r.count());
            Require(index || lists==1);
        }
        void append(const Squad& squad,std::vector<Candidate>& all) const
        {
            for(size_t i=0;i<actors.size();++i)
            {
                const Instance& row=actors[i];const Candidate* hit=NULL;
                for(size_t j=0;j<row.refs.size();++j)
                {
                    std::map<std::string,Candidate>::const_iterator it=states.find(row.refs[j]);
                    if(it!=states.end()) { Require(!hit);hit=&it->second; }
                }
                if(!hit) continue;
                Candidate c=*hit;
                if(squad.id.type!=34 || !squad.id.container || !squad.id.containerSerial ||
                   c.actor.type!=1 || !c.actor.index || !c.actor.serial ||
                   c.actor.container!=squad.id.container || c.actor.containerSerial!=squad.id.containerSerial) continue;
                c.world=row.world;c.model=row.model;
                Require(all.size()<8192);all.push_back(c);
            }
        }
    };
    inline bool MissingInterior(const DeckSave::Snapshot& s,const Candidate& c)
    {
        if(!s.present || c.actor.type!=1 || !c.actor.serial || !c.actor.index ||
           c.room.type!=0 || !c.room.container || !c.room.index || !c.room.serial ||
           c.model.empty() || c.floor<0 || c.floor>3 || !DeckSave::PositionValid(c.world)) return false;
        const Vector d=c.world-s.position;
        if(d.y< -90 || d.y>400 || d.x*d.x+d.z*d.z>1500*1500) return false;
        for(size_t i=0;i<s.people.size();++i)
            if(DeckSave::Same(c.actor,s.people[i].identity)) return false;
        size_t matches=0;
        for(size_t i=0;i<s.buildings.size();++i)
            if(DeckSave::Same(c.room,s.buildings[i].identity)) ++matches;
        return matches==1;
    }
    inline bool SameColumn(const Vector& current,const Vector& saved)
    {
        const Vector d=current-saved;
        return current.finite() && saved.finite() && d.x*d.x+d.z*d.z<=4 && d.y<=2;
    }
    inline bool Landing(const Vector& saved,const Vector& hit,const Vector& nav,double up)
    {
        const Vector d=hit-saved,n=hit-nav;
        return saved.finite() && hit.finite() && nav.finite() && up>=.7 && up<=1.01 &&
            d.x*d.x+d.z*d.z<=.0625 && d.y>=-12 && d.y<=2 && n.dot(n)<=4;
    }
}
