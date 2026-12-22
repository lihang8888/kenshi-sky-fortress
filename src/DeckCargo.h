// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "DeckLocalMotion.h"
#include "DeckSave.h"

namespace DeckCargo
{
    using MovementControls::Vector;
    struct Anchor
    {
        Vector item,actor,node,expected,expectedActor;
        bool bind(const DeckRigid::Transform& ship,const Vector& record,const Vector& physical,
            const Vector& visual,bool supported,double floorGap)
        {
            const Vector a=physical-record,v=visual-record;
            if(!supported || !_finite(floorGap) || floorGap<-.5 || floorGap>3.0 ||
                !record.finite() || !physical.finite() || !visual.finite() ||
                a.dot(a)>9 || v.dot(v)>9) return false;
            const DeckRigid::Transform local=ship.inverse();
            item=local.point(record);actor=local.point(physical);node=local.point(visual);
            expected=record;expectedActor=physical;
            return item.dot(item)<=1500.0*1500.0;
        }
        bool project(const DeckRigid::Transform& ship,const Vector& record,const Vector& physical,
            Vector& target,Vector& body,Vector& visual) const
        {
            if(!DeckLocalMotion::same(record,expected) ||
                !DeckLocalMotion::same(physical,expectedActor)) return false;
            target=DeckLocalMotion::rounded(ship.point(item));body=DeckLocalMotion::rounded(ship.point(actor));
            visual=ship.point(node);
            const Vector step=target-record;
            return step.dot(step)<=64*64 && visual.finite() && body.finite();
        }
    };
    struct Record
    {
        DeckSave::Identity id;
        std::string uid,type;
        int quantity;
        Vector local;
        bool valid() const
        {
            return !uid.empty() && !type.empty() && uid.size()<=512 && type.size()<=512 &&
                quantity>0 && local.finite() && local.dot(local)<=1500.0*1500.0;
        }
    };
    inline bool mayRestore(const Record& saved,const std::string& uid,const std::string& type,
        int quantity,const Vector& actual,const Vector& target)
    {
        const Vector d=target-actual;
        return saved.valid() && uid==saved.uid && type==saved.type && quantity==saved.quantity &&
            d.finite() && d.x*d.x+d.z*d.z<=0.25 && fabs(d.y)<=63 && fabs(d.y)>=0.05;
    }
    inline unsigned __int64 fingerprint(const std::string& text)
    {
        unsigned __int64 h=14695981039346656037ULL;
        for(size_t i=0;i<text.size();++i) h=(h^static_cast<unsigned char>(text[i]))*1099511628211ULL;
        return h;
    }
    inline std::string encode(const std::string& metadata,const std::vector<Record>& cargo)
    {
        std::ostringstream out;out.imbue(std::locale::classic());
        out<<std::setprecision(17)<<"DECK_CARGO 1 "<<fingerprint(metadata)<<' '<<cargo.size()<<'\n';
        for(size_t i=0;i<cargo.size();++i)
        {
            const Record& r=cargo[i];
            DeckSave::WriteIdentity(out,r.id);
            out<<DeckSave::Hex(r.uid)<<' '<<DeckSave::Hex(r.type)<<' '<<r.quantity<<' ';
            DeckSave::WriteVector(out,r.local);out<<'\n';
        }
        const std::string body=out.str();
        out<<"END "<<fingerprint(body)<<'\n';return out.str();
    }
    inline bool decode(const std::string& metadata,const std::string& text,std::vector<Record>& out)
    {
        out.clear();
        if(text.size()>1048576) return false;
        std::istringstream in(text);in.imbue(std::locale::classic());
        std::string tag;unsigned int count,version;unsigned __int64 hash;
        if(!(in>>tag>>version>>hash>>count) || tag!="DECK_CARGO" || version!=1 ||
            hash!=fingerprint(metadata) || count>256) return false;
        std::set<std::string> ids;
        std::set<DeckSave::Identity,DeckSave::IdentityLess> handles;
        std::vector<Record> rows(count);
        for(size_t i=0;i<rows.size();++i)
        {
            Record& r=rows[i];
            if(!DeckSave::ReadIdentity(in,r.id) || !DeckSave::ReadString(in,r.uid) ||
                !DeckSave::ReadString(in,r.type) || !(in>>r.quantity) ||
                !DeckSave::ReadVector(in,r.local) || !r.valid() ||
                !ids.insert(r.uid).second || !handles.insert(r.id).second) return false;
        }
        if(!(in>>tag>>hash) || tag!="END" || hash!=fingerprint(text.substr(0,text.rfind("END ")))) return false;
        in>>std::ws;if(!in.eof()) return false;
        out.swap(rows);return true;
    }
    // Called only for a verified single-actor item under the native physics gate.
    bool SettledItem(void* actor,bool dynamic);
    void RestoreSleep(void* actor);
}
