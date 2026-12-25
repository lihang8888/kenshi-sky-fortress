// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "DeckSave.h"
#include <cstring>
#include <cstdio>
#include <set>
#include <map>
#include <algorithm>
#include <stdexcept>

// Strict, bounded reader for native little-endian type 15 zones. Never
// re-encode unrelated native fields. Only a standalone old ship can be cut.
namespace DeckZoneSave
{
    inline void Require(bool ok) { if(!ok) throw std::runtime_error("unsupported zone record"); }
    inline bool IsZoneKey(const std::string& name)
    {
        if(name.size()<18 || name.size()>20 ||
           (name.compare(0,10,"zone/zone.") && name.compare(0,10,"zone\\zone."))) return false;
        int x=-1,z=-1;
        if(sscanf_s(name.c_str()+10,"%d.%d",&x,&z)!=2 || x<0 || z<0 || x>=64 || z>=64) return false;
        std::ostringstream key;key<<name.substr(0,10)<<x<<'.'<<z<<".zone";
        return name==key.str();
    }
    // The native building writer tests the editor pointer itself, even when
    // the editor window has been closed. Limit the normal-game view to one
    // synchronous native call and never overwrite a newly assigned pointer.
    template<class T> class GameSaveView
    {
        T*& field;
        T* previous;
        GameSaveView(const GameSaveView&);
        GameSaveView& operator=(const GameSaveView&);
    public:
        explicit GameSaveView(T*& value):field(value),previous(value) { field=NULL; }
        ~GameSaveView() { if(!field) field=previous; }
    };
    struct Reader
    {
        const std::string& bytes;
        size_t pos;
    private:
        Reader& operator=(const Reader&);
    public:
        Reader(const std::string& b):bytes(b),pos(0) {}
        void skip(size_t n) { Require(n<=bytes.size()-pos); pos+=n; }
        unsigned int number() { unsigned int n; skip(4); memcpy(&n,bytes.data()+pos-4,4); return n; }
        float real() { float f; skip(4); memcpy(&f,bytes.data()+pos-4,4); return f; }
        unsigned int count() { unsigned int n=number(); Require(n<=1000000); return n; }
        std::string str() { unsigned int n=count(); skip(n); return bytes.substr(pos-n,n); }
    };
    // The native type 56 "zones" collection is authoritative. A directory
    // listing also contains files inherited from an older use of a save slot.
    struct ZoneIndex
    {
        std::set<unsigned int> cells;
        bool contains(const std::string& name) const
        {
            int x=0,z=0;
            return IsZoneKey(name) && sscanf_s(name.c_str()+10,"%d.%d",&x,&z)==2 &&
                cells.count(1+x+64*z)!=0;
        }
    };
    inline ZoneIndex ReadIndex(const std::string& raw)
    {
        Reader r(raw);ZoneIndex index;
        Require(r.number()==15);r.number();
        bool found=false;
        for(unsigned int remaining=r.count();remaining;--remaining)
        {
            r.number();const unsigned int type=r.number();r.number();
            r.skip(r.count());r.skip(r.count());r.number();
            const unsigned int widths[]={1,4,4,12,16};
            for(unsigned int field=0;field<7;++field)
                for(unsigned int n=r.count();n;--n)
                { r.skip(r.count());r.skip(field<5?widths[field]:r.count()); }
            for(unsigned int cat=r.count();cat;--cat)
            {
                const bool zones=r.str()=="zones" && type==56;
                if(zones) { Require(!found);found=true; }
                for(unsigned int n=r.count();n;--n)
                {
                    r.skip(r.count());
                    const unsigned int x=r.number(),z=r.number(),active=r.number();
                    if(zones)
                    {
                        Require(x<64 && z<64 && active==1);
                        Require(index.cells.insert(1+x+64*z).second);
                    }
                }
            }
            for(unsigned int n=r.count();n;--n)
            {
                r.skip(r.count());r.skip(r.count());r.skip(28);
                for(unsigned int j=r.count();j;--j) r.skip(r.count());
            }
        }
        Require(found && !index.cells.empty() && r.pos<raw.size());
        while(r.pos<raw.size()) r.skip(4*r.count());
        return index;
    }
    struct Entry
    {
        DeckSave::Identity id;
        std::string owner;
        bool current,standalone;
        size_t stateStart,stateEnd,countOffset,itemEnd;
        Entry():current(false),standalone(false),stateStart(0),stateEnd(0),countOffset(0),itemEnd(0) {}
    };
    typedef std::map<std::string,DeckSave::Identity> ChildRefs;
    inline void IdentityField(DeckSave::Identity& id,const std::string& name,unsigned int value)
    {
        if(name=="C") id.container=value;
        else if(name=="CS") id.containerSerial=value;
        else if(name=="I") id.index=value;
        else if(name=="S") id.serial=value;
        else if(name=="TYPE") id.type=value;
    }
    struct InteriorRecord
    {
        DeckSave::Identity handle,parent;
        ChildRefs children;
        bool serialized;
        InteriorRecord():serialized(false) {}
        void field(const std::string& k,unsigned int v)
        {
            if(k=="serialised interior") serialized=v==1;
            else if(!k.compare(0,6,"handle")) IdentityField(handle,k.substr(6),v);
            else if(!k.compare(0,16,"isInsideBuilding")) IdentityField(parent,k.substr(16),v);
            else if(!k.compare(0,18,"internalbuildings-"))
            {
                const size_t end=k.find_first_not_of("0123456789",18);
                if(end!=std::string::npos && end>18) IdentityField(children[k.substr(18,end-18)],k.substr(end),v);
            }
        }
    };
    // Match both ends of an original native interior relationship. Never
    // infer a parent from just a nearby building, a zone or a recycled index.
    struct LoadedRoom
    {
        DeckSave::Identity saved,live;
        std::string uid,model;
        std::vector<DeckSave::Identity> children;
        bool owns(const DeckSave::Identity& parent,const DeckSave::Identity& child) const
        {
            if(parent.type || child.type || live.type || !live.container || !live.index ||
                !child.container || !child.index || !DeckSave::Same(saved,parent)) return false;
            size_t n=0;
            for(size_t i=0;i<children.size();++i) if(DeckSave::Same(children[i],child)) ++n;
            return n==1;
        }
    };
    inline const LoadedRoom* RoomFor(const std::vector<LoadedRoom>& rooms,
        const DeckSave::Identity& parent,const DeckSave::Identity& child)
    {
        const LoadedRoom* result=NULL;
        for(size_t i=0;i<rooms.size();++i) if(DeckSave::Same(rooms[i].saved,parent))
        {
            if(result || !rooms[i].owns(parent,child)) return NULL;
            result=&rooms[i];
        }
        return result;
    }
    // Mounted lights only store the parent on the child. Require both
    // identities from the same deck snapshot, never just a slot or a UID.
    inline const DeckSave::BuildingRecord* MountParent(
        const std::vector<DeckSave::BuildingRecord>& deck,
        const DeckSave::Identity& child,const DeckSave::Identity& parent)
    {
        if(child.type || parent.type || !child.container || !parent.container ||
            !child.index || !parent.index || DeckSave::Same(child,parent)) return NULL;
        const DeckSave::BuildingRecord* a=NULL;
        const DeckSave::BuildingRecord* b=NULL;
        for(size_t i=0;i<deck.size();++i)
        {
            if(DeckSave::Same(deck[i].identity,child))
            { if(a) return NULL; a=&deck[i]; }
            if(DeckSave::Same(deck[i].identity,parent))
            { if(b) return NULL; b=&deck[i]; }
        }
        if(!a || !b || a->instanceID.empty() || b->instanceID.empty() ||
            a->templateID.empty() || b->templateID.empty() || a->instanceID==b->instanceID) return NULL;
        return b;
    }
    struct InteriorAudit
    {
        std::vector<DeckSave::Identity> tracked;
        typedef std::map<DeckSave::Identity,DeckSave::Identity,DeckSave::IdentityLess> Links;
        Links links;
        std::set<DeckSave::Identity,DeckSave::IdentityLess> repeated;
        size_t parents,marked,expected,matched;
        InteriorAudit():parents(0),marked(0),expected(0),matched(0) {}
        bool watches(const DeckSave::Identity& id) const
        {
            for(size_t i=0;i<tracked.size();++i) if(DeckSave::Same(tracked[i],id)) return true;
            return false;
        }
        void check(const std::map<std::string,InteriorRecord>& records,const std::set<std::string>& references)
        {
            typedef std::map<std::string,InteriorRecord>::const_iterator It;
            for(It it=records.begin();it!=records.end();++it)
            {
                const InteriorRecord& r=it->second;
                if(!watches(r.handle) || !references.count(it->first)) continue;
                ++parents;if(r.serialized) ++marked;
                for(ChildRefs::const_iterator c=r.children.begin();c!=r.children.end();++c)
                {
                    ++expected;
                    if(!links.insert(std::make_pair(c->second,r.handle)).second) repeated.insert(c->second);
                    for(It obj=records.begin();obj!=records.end();++obj)
                        if(DeckSave::Same(c->second,obj->second.handle) && DeckSave::Same(r.handle,obj->second.parent) &&
                           references.count(obj->first)) { ++matched;break; }
                }
            }
        }
    };
    inline Entry Inspect(const std::string& raw,const DeckSave::Snapshot& s,InteriorAudit* audit=NULL,bool auditOnly=false)
    {
        Reader r(raw); Entry e;
        std::map<std::string,InteriorRecord> interiors;
        std::set<std::string> references;
        Require(s.present && !s.instanceID.empty() && r.number()==15);
        r.number(); const unsigned int records=r.count();
        const std::string stateID=s.instanceID+"-S23";
        bool hasHeight=false,complete=false,alive=false;
        float height=0,x=0,z=0,w=0,qx=0,qy=0,qz=0;
        for(unsigned int i=0;i<records;++i)
        {
            const size_t start=r.pos;
            const unsigned int refs=r.number(), type=r.number();
            r.number(); r.str(); const std::string key=r.str(); r.number();
            const bool state=!auditOnly && key==stateID;
            InteriorRecord* house=audit && type==35?&interiors[key]:NULL;
            if(state) { Require(type==35 && refs==0 && !e.stateStart); e.stateStart=start; }
            for(int section=0;section<7;++section)
            {
                for(unsigned int left=r.count();left;--left)
                {
                    const std::string field=r.str();
                    if(section==0)
                    {
                        r.skip(1);
                        if(state && field=="is complete") complete=raw[r.pos-1]==1;
                        if(state && field=="destroyed") alive=raw[r.pos-1]==0;
                    }
                    else if(section==1)
                    {
                        const float value=r.real();
                        if(state && field=="world Y pos") { Require(!hasHeight); height=value;hasHeight=true; }
                    }
                    else if(section==2)
                    {
                        const unsigned int v=r.number();
                        if(house) house->field(field,v);
                        if(!state) continue;
                        if(field=="handleTYPE") e.id.type=v;
                        if(field=="handleC") e.id.container=v;
                        if(field=="handleCS") e.id.containerSerial=v;
                        if(field=="handleI") e.id.index=v;
                        if(field=="handleS") e.id.serial=v;
                    }
                    else if(section==3 || section==4) r.skip(section*4);
                    else
                    {
                        const std::string value=r.str();
                        if(state && section==5 && field=="owner faction ID") e.owner=value;
                    }
                }
            }
            const unsigned int extra=r.count();
            Require(!state || extra==0);
            for(unsigned int j=0;j<extra;++j)
            {
                r.str();
                for(unsigned int left=r.count();left;--left) { r.str(); r.skip(12); }
            }
            const size_t countPos=r.pos;
            const unsigned int items=r.count();
            Require(!state || !items);
            for(unsigned int j=0;j<items;++j)
            {
                const std::string uid=r.str(),model=r.str();
                if(auditOnly || uid!=s.instanceID)
                {
                    r.skip(28);
                    for(unsigned int left=r.count();left;--left)
                    {
                        const std::string ref=r.str();
                        Require(auditOnly || ref!=stateID);
                        if(audit && type==30) references.insert(ref);
                    }
                    continue;
                }
                Require(!e.countOffset && model==s.templateID && type==30 && key=="0-buildinglist" && refs==0);
                x=r.real();r.skip(4);z=r.real(); // middle component is terrain relative
                w=r.real();qx=r.real();qy=r.real();qz=r.real();
                Require(r.count()==1 && r.str()==stateID);
                if(audit) references.insert(stateID);
                e.countOffset=countPos;e.itemEnd=r.pos;
                e.standalone=records==2 && items==1 && !extra;
            }
            if(state) e.stateEnd=r.pos;
        }
        // A truncated file ending at the last record is not a valid zone.
        Require(r.pos<raw.size());
        while(r.pos<raw.size()) r.skip(4*r.count());
        if(audit) audit->check(interiors,references);
        if(auditOnly) return e;
        Require(e.stateStart && e.countOffset && hasHeight && alive && complete && !e.owner.empty() &&
            e.id.container && e.id.containerSerial && e.id.index && e.id.serial && e.id.type==s.platform.type);
        e.current=DeckSave::Same(e.id,s.platform) &&
            DeckSave::PoseMatches(s,DeckSave::Vector(x,height,z),w,qx,qy,qz);
        return e;
    }
    inline bool CanRetire(const Entry& current,const Entry& old)
    {
        return current.current && !old.current && old.standalone && current.owner==old.owner &&
            current.id.container!=old.id.container && current.id.index==old.id.index &&
            current.id.serial==old.id.serial && current.id.type==old.id.type;
    }
    inline std::string Retire(const std::string& bytes,const Entry& current,const Entry& old)
    {
        Require(CanRetire(current,old));
        std::string out=bytes;
        // Both counts are little-endian 32-bit. Native allocator tail stays intact.
        out[8]=1;
        out[old.countOffset]=0;
        if(old.stateStart>old.countOffset) out.erase(old.stateStart,old.stateEnd-old.stateStart);
        out.erase(old.countOffset+4,old.itemEnd-old.countOffset-4);
        if(old.stateStart<old.countOffset) out.erase(old.stateStart,old.stateEnd-old.stateStart);
        return out;
    }
    struct ZoneItemSpan
    {
        std::string uid,model,stateKey;
        size_t itemStart,itemEnd,stateStart,stateEnd;
        DeckSave::Identity id,parent;
        ZoneItemSpan():itemStart(0),itemEnd(0),stateStart(0),stateEnd(0) {}
    };
    struct ZoneSummary
    {
        unsigned int recordCount,itemCount;
        size_t countOffset;
        std::vector<ZoneItemSpan> items;
        ZoneSummary():recordCount(0),itemCount(0),countOffset(0) {}
    };
    namespace Detail
    {
        struct StateSpan
        {
            size_t start,end;
            DeckSave::Identity id,parent;
            StateSpan():start(0),end(0) {}
        };
        struct EraseSpan
        {
            size_t start,end;
        };
        struct SpanDesc
        {
            bool operator()(const EraseSpan& a,const EraseSpan& b) const
            { return a.start>b.start; }
        };
        inline bool OverlapsRange(const EraseSpan& span,size_t lo,size_t hi)
        { return lo<span.end && span.start<hi; }
    }
    inline void InspectZoneBuildings(const std::string& raw,ZoneSummary& out,bool loadEvidence=false)
    {
        out=ZoneSummary();
        Reader r(raw);
        Require(r.number()==15);r.number();
        const unsigned int records=r.count();
        out.recordCount=records;
        std::map<std::string,Detail::StateSpan> states;
        for(unsigned int i=0;i<records;++i)
        {
            const size_t start=r.pos;
            const unsigned int refs=r.number(),type=r.number();
            r.number();r.str();const std::string key=r.str();r.number();
            InteriorRecord rec;
            for(int section=0;section<7;++section)
            {
                for(unsigned int left=r.count();left;--left)
                {
                    const std::string field=r.str();
                    if(section==0) r.skip(1);
                    else if(section==1) r.skip(4);
                    else if(section==2) { const unsigned int v=r.number(); if(type==35) rec.field(field,v); }
                    else if(section==3 || section==4) r.skip(section*4);
                    else r.str();
                }
            }
            const unsigned int extra=r.count();
            for(unsigned int j=0;j<extra;++j)
            {
                r.str();
                for(unsigned int left=r.count();left;--left) { r.str();r.skip(12); }
            }
            const size_t countPos=r.pos;
            const unsigned int items=r.count();
            const bool buildingList=(type==30 && key=="0-buildinglist");
            if(buildingList) { Require(!out.countOffset);out.countOffset=countPos;out.itemCount=items; }
            for(unsigned int j=0;j<items;++j)
            {
                const size_t itemStart=r.pos;
                const std::string uid=r.str(),model=r.str();
                r.skip(28);
                const unsigned int refCount=r.count();
                std::string firstRef;
                for(unsigned int left=0;left<refCount;++left)
                {
                    const std::string ref=r.str();
                    if(loadEvidence)
                    {
                        if(buildingList && ref==uid+"-S23") { Require(firstRef.empty());firstRef=ref; }
                    }
                    else if(left==0) firstRef=ref;
                }
                if(buildingList)
                {
                    ZoneItemSpan span;
                    span.uid=uid;span.model=model;span.stateKey=firstRef;
                    span.itemStart=itemStart;span.itemEnd=r.pos;
                    out.items.push_back(span);
                }
            }
            if(type==35)
            {
                Detail::StateSpan st;st.start=start;st.end=r.pos;st.id=rec.handle;st.parent=rec.parent;
                if(loadEvidence) Require(!states.count(key));
                states[key]=st;
            }
        }
        Require(r.pos<raw.size());
        while(r.pos<raw.size()) r.skip(4*r.count());
        for(size_t i=0;i<out.items.size();++i)
        {
            if(out.items[i].stateKey.empty()) continue;
            const std::map<std::string,Detail::StateSpan>::const_iterator it=states.find(out.items[i].stateKey);
            if(it!=states.end())
            {
                out.items[i].stateStart=it->second.start;
                out.items[i].stateEnd=it->second.end;
                out.items[i].id=it->second.id;
                out.items[i].parent=it->second.parent;
            }
        }
    }
    // Join only listed native building lists, independent of the order in
    // which the save filesystem returned the parent and child zones.
    struct ListedBuildings
    {
        struct Item
        {
            DeckSave::Identity parent;
            std::string uid,model;
            bool fresh;
        };
        typedef std::map<DeckSave::Identity,Item,DeckSave::IdentityLess> Items;
        Items items;
        std::set<DeckSave::Identity,DeckSave::IdentityLess> duplicate;
        std::set<std::string> seen,ambiguous;
        void add(const ZoneItemSpan& row,bool fresh)
        {
            if(!seen.insert(row.uid).second) ambiguous.insert(row.uid);
            if(row.id.type || !row.id.container || !row.id.index || !row.id.serial ||
               !row.id.containerSerial || row.uid.empty() || row.model.empty() ||
               !row.stateStart || row.stateKey!=row.uid+"-S23") return;
            Item item;
            item.parent=row.parent;item.uid=row.uid;item.model=row.model;item.fresh=fresh;
            if(!items.insert(std::make_pair(row.id,item)).second) duplicate.insert(row.id);
        }
        const Item* unique(const DeckSave::Identity& id) const
        {
            Items::const_iterator it=items.find(id);
            return it==items.end() || duplicate.count(id) || ambiguous.count(it->second.uid)?NULL:&it->second;
        }
        bool linked(const InteriorAudit& audit,const DeckSave::Identity& child) const
        {
            InteriorAudit::Links::const_iterator it=audit.links.find(child);
            const Item* row=unique(child);
            return row && it!=audit.links.end() && !audit.repeated.count(child) &&
                !DeckSave::Same(it->second,child) && unique(it->second) && DeckSave::Same(it->second,row->parent);
        }
        size_t resolve(InteriorAudit& audit) const
        {
            size_t across=0;
            audit.matched=0;
            for(InteriorAudit::Links::const_iterator it=audit.links.begin();it!=audit.links.end();++it)
                if(linked(audit,it->first))
                {
                    ++audit.matched;
                    if(it->first.container!=it->second.container) ++across;
                }
            return across;
        }
    };
    inline std::string RetireByUIDs(const std::string& bytes,const std::set<std::string>& staleUIDs,size_t& removedOut)
    {
        removedOut=0;
        ZoneSummary summary;
        InspectZoneBuildings(bytes,summary);
        if(staleUIDs.empty() || summary.items.empty()) return bytes;
        std::vector<bool> retire(summary.items.size(),false);
        size_t removedItems=0;
        for(size_t i=0;i<summary.items.size();++i)
        {
            if(staleUIDs.count(summary.items[i].uid)) { retire[i]=true;++removedItems; }
        }
        bool addedChild=true;
        while(addedChild)
        {
            addedChild=false;
            for(size_t c=0;c<summary.items.size();++c)
            {
                if(retire[c] || !summary.items[c].parent.container || !summary.items[c].parent.index) continue;
                for(size_t p=0;p<summary.items.size();++p)
                {
                    if(!retire[p] || !summary.items[p].id.container || !summary.items[p].id.index) continue;
                    if(DeckSave::Same(summary.items[c].parent,summary.items[p].id))
                    {
                        retire[c]=true;++removedItems;addedChild=true;break;
                    }
                }
            }
        }
        if(!removedItems) return bytes;
        Require(summary.countOffset && summary.itemCount>=removedItems);
        std::set<std::string> keepStates;
        for(size_t i=0;i<summary.items.size();++i)
        {
            if(!retire[i] && !summary.items[i].stateKey.empty()) keepStates.insert(summary.items[i].stateKey);
        }
        std::vector<Detail::EraseSpan> spans;
        spans.reserve(removedItems*2);
        std::set<std::string> retiredStates;
        for(size_t i=0;i<summary.items.size();++i)
        {
            if(!retire[i]) continue;
            Detail::EraseSpan is;is.start=summary.items[i].itemStart;is.end=summary.items[i].itemEnd;
            Require(is.start<is.end);
            spans.push_back(is);
            const std::string& sk=summary.items[i].stateKey;
            if(!sk.empty() && summary.items[i].stateStart<summary.items[i].stateEnd &&
                !keepStates.count(sk) && retiredStates.insert(sk).second)
            {
                Detail::EraseSpan ss;ss.start=summary.items[i].stateStart;ss.end=summary.items[i].stateEnd;
                spans.push_back(ss);
            }
        }
        const unsigned int removedStates=static_cast<unsigned int>(retiredStates.size());
        Require(summary.recordCount>=removedStates);
        std::sort(spans.begin(),spans.end(),Detail::SpanDesc());
        for(size_t i=0;i<spans.size();++i)
        {
            Require(!Detail::OverlapsRange(spans[i],8,12));
            Require(!Detail::OverlapsRange(spans[i],summary.countOffset,summary.countOffset+4));
            if(i>0) Require(spans[i].end<=spans[i-1].start);
        }
        std::string out=bytes;
        const unsigned int newRecords=summary.recordCount-removedStates;
        const unsigned int newItems=summary.itemCount-static_cast<unsigned int>(removedItems);
        std::memcpy(&out[8],&newRecords,4);
        std::memcpy(&out[summary.countOffset],&newItems,4);
        for(size_t i=0;i<spans.size();++i)
            out.erase(spans[i].start,spans[i].end-spans[i].start);
        removedOut=removedItems;
        return out;
    }
}
