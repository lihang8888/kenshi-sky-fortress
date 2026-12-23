// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "DeckZoneSave.h"

namespace DeckLoadIdentity
{
    using namespace DeckSave;
    struct Evidence
    {
        std::string uid,model,owner;
        Identity id,mounted;
        Vector position;
        double w,x,y,z;
        Evidence():w(1),x(0),y(0),z(0) {}
        bool matches(const Snapshot& ship,const BuildingRecord& rec) const
        {
            if(!Same(id,rec.identity) || model!=rec.templateID || uid.empty() || owner.empty()) return false;
            const Vector d=position-ship.position;
            const double a=ship.w,b=-ship.x,c=-ship.y,e=-ship.z;
            const Vector t(2*(c*d.z-e*d.y),2*(e*d.x-b*d.z),2*(b*d.y-c*d.x));
            const Vector local=d+t*a+Vector(c*t.z-e*t.y,e*t.x-b*t.z,b*t.y-c*t.x);
            return ChildPoseMatches(local,a*w-b*x-c*y-e*z,a*x+b*w+c*z-e*y,
                a*y-b*z+c*w+e*x,a*z+b*y-c*x+e*w,rec,0.25);
        }
        bool matchesPlatform(const Snapshot& ship) const
        {
            return ship.present && Same(id,ship.platform) && model==ship.templateID &&
                uid==ship.instanceID && !uid.empty() && !owner.empty() &&
                PoseMatches(ship,position,w,x,y,z);
        }
    };
    // Read referenced, non-destroyed building states including unfinished
    // blueprints (is complete == 0). The middle component of the building
    // list is terrain-relative, so use the state's world Y.
    inline bool ReadEvidence(const std::string& raw,const DeckZoneSave::ZoneItemSpan& span,Evidence& out)
    {
        using namespace DeckZoneSave;
        if(!span.stateStart || span.stateKey!=span.uid+"-S23") return false;
        Reader r(raw);r.pos=span.itemStart;
        Evidence item;item.uid=r.str();item.model=r.str();
        item.position.x=r.real();r.skip(4);item.position.z=r.real();
        item.w=r.real();item.x=r.real();item.y=r.real();item.z=r.real();
        r.pos=span.stateStart;r.number();if(r.number()!=35) return false;
        r.number();r.str();if(r.str()!=span.stateKey) return false;r.number();
        bool alive=false,height=false;
        for(int section=0;section<7;++section)
        {
            for(unsigned int n=r.count();n;--n)
            {
                const std::string field=r.str();
                if(section==0)
                {
                    r.skip(1);
                    if(field=="destroyed") alive=raw[r.pos-1]==0;
                }
                else if(section==1)
                {
                    const float v=r.real();
                    if(field=="world Y pos") { item.position.y=v;height=true; }
                }
                else if(section==2)
                {
                    const unsigned int v=r.number();
                    if(!field.compare(0,7,"mounted")) IdentityField(item.mounted,field.substr(7),v);
                }
                else if(section<5) r.skip(4*section);
                else
                {
                    const std::string v=r.str();
                    if(section==5 && field=="owner faction ID") item.owner=v;
                }
            }
        }
        if(!height || !alive || item.owner.empty() || r.pos>span.stateEnd) return false;
        item.id=span.id;out=item;return true;
    }

    // During cross-zone loading, the native routine uses terrain+offset
    // until the parent becomes available, then parent.y+offset.
    inline bool LightOffset(double worldY,double baseY,float& offset)
    {
        const double v=worldY-baseY;
        if(!_finite(worldY) || !_finite(baseY) || fabs(worldY)>100000 || fabs(baseY)>100000 || fabs(v)>8192) return false;
        offset=static_cast<float>(v);
        return true;
    }
    inline Vector SavedWorld(const Snapshot& s,const Vector& p)
    {
        const Vector t(2*(s.y*p.z-s.z*p.y),2*(s.z*p.x-s.x*p.z),2*(s.x*p.y-s.y*p.x));
        return s.position+p+t*s.w+Vector(s.y*t.z-s.z*t.y,s.z*t.x-s.x*t.z,s.x*t.y-s.y*t.x);
    }
    typedef std::map<Identity,Identity,IdentityLess> Links;
    // A native setter can move the very same physical object into its
    // parent's zone, allocating a new index. Only replace a known mapping
    // while its verified edge is still pending in this load.
    inline bool CommitMount(Links& waiting,const Identity& savedChild,const Identity& savedParent,
        const Identity& before,const Identity& after,const Identity& parent,const Identity& mounted,
        Identity& registered)
    {
        Links::iterator edge=waiting.find(savedChild);
        if(edge==waiting.end() || !Same(edge->second,savedParent) ||
           !Same(mounted,parent) || Same(after,parent) || after.type!=0 ||
           !after.container || !after.serial || !Same(registered,before)) return false;
        registered=after;
        waiting.erase(edge);
        return true;
    }
    struct Index
    {
        typedef std::map<Identity,Evidence,IdentityLess> Items;
        Items items;
        std::set<Identity,IdentityLess> ambiguous;
        std::map<std::string,size_t> names;
        void add(const Evidence& item)
        {
            ++names[item.uid];
            if(!items.insert(std::make_pair(item.id,item)).second) ambiguous.insert(item.id);
        }
        void read(const std::string& raw,unsigned int cell)
        {
            DeckZoneSave::ZoneSummary summary;
            DeckZoneSave::InspectZoneBuildings(raw,summary,true);
            for(size_t i=0;i<summary.items.size();++i)
            {
                const DeckZoneSave::ZoneItemSpan& s=summary.items[i];
                if(s.id.container!=cell || s.id.type || !s.id.index) continue;
                Evidence item;
                if(ReadEvidence(raw,s,item)) add(item);
            }
        }
        size_t resolve(Snapshot& ship,Links& late) const
        {
            late.clear();
            std::set<std::string> reserved;
            reserved.insert(ship.instanceID);
            for(size_t i=0;i<ship.buildings.size();++i) reserved.insert(ship.buildings[i].instanceID);
            std::set<Identity,IdentityLess> verified;
            size_t changed=0;
            if(ship.present)
            {
                Items::const_iterator pit=items.find(ship.platform);
                if(pit!=items.end() && !ambiguous.count(ship.platform) && pit->second.matchesPlatform(ship))
                    verified.insert(ship.platform);
            }
            for(size_t i=0;i<ship.buildings.size();++i)
            {
                BuildingRecord& b=ship.buildings[i];
                Items::const_iterator it=items.find(b.identity);
                if(it==items.end() || ambiguous.count(b.identity) || !it->second.matches(ship,b)) continue;
                const std::string& actual=it->second.uid;
                if(actual!=b.instanceID)
                {
                    if(names.find(actual)->second!=1 || !reserved.insert(actual).second) continue;
                    b.instanceID=actual;++changed;
                }
                verified.insert(b.identity);
            }
            for(std::set<Identity,IdentityLess>::const_iterator i=verified.begin();i!=verified.end();++i)
            {
                const Evidence& child=items.find(*i)->second;
                if(child.mounted.container!=child.id.container && verified.count(child.mounted) &&
                    items.find(child.mounted)->second.owner==child.owner) late[child.id]=child.mounted;
            }
            return changed;
        }
    };
}
