// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "MovementControls.h"
#include <sstream>
#include <iomanip>
#include <locale>
#include <vector>
#include <set>

namespace DeckSave
{
    using MovementControls::Vector;
    struct Identity
    {
        unsigned int type, container, containerSerial, index, serial;
        Identity() : type(0),container(0),containerSerial(0),index(0),serial(0) {}
    };
    struct Person
    {
        Identity identity;
        std::string templateID;
        Vector localPosition;
        int floor;
        Person() : floor(-1) {}
    };
    struct BuildingRecord
    {
        Identity identity;
        std::string instanceID, templateID;
        Vector localPosition;
        double lw, lx, ly, lz;
        int homeX, homeZ;
        BuildingRecord() : lw(1), lx(0), ly(0), lz(0), homeX(-1), homeZ(-1) {}
    };
    struct IdentityLess
    {
        bool operator()(const Identity& a,const Identity& b) const
        {
            if(a.type!=b.type) return a.type<b.type;
            if(a.container!=b.container) return a.container<b.container;
            if(a.containerSerial!=b.containerSerial) return a.containerSerial<b.containerSerial;
            if(a.index!=b.index) return a.index<b.index;
            return a.serial<b.serial;
        }
    };
    struct BuildingIndex
    {
        std::set<Identity,IdentityLess> handles;
        std::set<std::string> ids;
        bool add(const BuildingRecord& b)
        {
            if(handles.count(b.identity) || ids.count(b.instanceID)) return false;
            handles.insert(b.identity);
            ids.insert(b.instanceID);
            return true;
        }
    };
    inline std::string TemplateSource(const std::string& id)
    {
        // Template suffixes can refer to core data, not just disabled mods.
        const size_t dash=id.find('-');
        if(dash==std::string::npos || dash==0 || dash+1>=id.size()) return std::string();
        const std::string source=id.substr(dash+1);
        if(source.size()>128 || source.find_first_of("\r\n\t#")!=std::string::npos) return std::string();
        return source;
    }
    struct DriveSettings
    {
        double speed,agl;
        bool target,follow,ship,cockpit;
        int camera;
        DriveSettings():speed(40),agl(500),target(false),follow(true),ship(true),cockpit(false),camera(0) {}
        bool valid() const
        {
            return _finite(speed) && speed>=0.5 && speed<=80 && _finite(agl) && agl>=40 && agl<=2500 &&
                camera>=0 && camera<=2 && (!cockpit || ship);
        }
    };
    struct Snapshot
    {
        bool present,remote,hasPilot,station,stationLow,moored,hasMoorAGL;
        double moorAGL;
        Identity stationTown;
        DriveSettings drive;
        bool hasDrive;
        Identity platform,pilot;
        std::string instanceID, templateID;
        Vector position;
        double w,x,y,z;
        std::vector<Person> people;
        std::vector<Vector> seeds;
        std::vector<BuildingRecord> buildings;
        int homeX,homeZ;
        Snapshot() : present(false),remote(false),hasPilot(false),station(false),stationLow(false),moored(false),hasMoorAGL(false),moorAGL(190.0),hasDrive(false),w(1),x(0),y(0),z(0),homeX(-1),homeZ(-1) {}
    };
    inline bool Same(const Identity& a,const Identity& b)
    { return a.type==b.type && a.container==b.container && a.containerSerial==b.containerSerial && a.index==b.index && a.serial==b.serial; }
    // Native buildings can go an entire play session without an instance UID.
    // The full handle (including both serials) is only a live lookup key.
    inline std::string LiveHullKey(const Identity& h)
    {
        std::ostringstream out; out.imbue(std::locale::classic());
        out<<"@live-hull/"<<h.type<<'/'<<h.container<<'/'<<h.containerSerial<<'/'<<h.index<<'/'<<h.serial;
        return out.str();
    }
    inline bool LiveHull(const std::string& key) { return key.compare(0,11,"@live-hull/")==0; }
    inline bool SameLandingHull(const std::string& key,const std::string& current,const Identity& handle,
        bool sameInstance,const std::string& persistent)
    {
        if(key.empty() || current!=key) return false;
        if(LiveHull(key)) return key==LiveHullKey(handle);
        return sameInstance && key==persistent;
    }
    inline bool CanPublish(const Snapshot& s)
    {
        if(!s.present) return true;
        if(s.instanceID.empty() || LiveHull(s.instanceID)) return false;
        for(size_t i=0;i<s.buildings.size();++i)
            if(LiveHull(s.buildings[i].instanceID)) return false;
        return true;
    }
    // Only a node still owned by this exact pre-mount building may follow
    // the native container change. A reused index or a live third owner vetoes.
    inline bool RebindGunOwner(const Identity& node,const Identity& saved,const Identity& before,
                               const Identity& after,bool otherLive)
    {
        return !otherLive && node.index && node.serial && after.index && after.serial &&
            before.type==after.type && saved.type==after.type &&
            !Same(node,after) && (Same(node,before) || Same(node,saved));
    }
    inline bool SameObjectIdentity(const Identity& a,const Identity& b)
    { return a.type==b.type && a.index==b.index && a.serial==b.serial && a.index!=0 && a.serial!=0; }
    inline bool PositionValid(const Vector& p)
    { return p.finite() && fabs(p.x)<10000000 && fabs(p.y)<10000000 && fabs(p.z)<10000000; }
    inline bool NearSavedShipXZ(const Vector& shipPos,const Vector& candidatePos,double maxDist=2048.0)
    {
        if(!PositionValid(shipPos) || !PositionValid(candidatePos) || !_finite(maxDist) || maxDist<=0) return false;
        const double dx=candidatePos.x-shipPos.x,dz=candidatePos.z-shipPos.z;
        return dx*dx+dz*dz<=maxDist*maxDist;
    }
    // Authoritative duplicate filter during zone load:
    // 1. If a live instance is already loaded in memory, always skip duplicates.
    // 2. When saved ship world position and candidate world position are known:
    //    - Never skip a building within 2048u XZ of the saved ship position (even if
    //      its zone container changed, e.g. save during load recovery).
    //    - Always skip stale copies sitting >2048u away in older zones.
    // 3. Fallback when position is unavailable: original container-match rule.
    inline bool ShouldSkipStaleBuilding(const Identity& savedId,const Identity& expectedId,
        unsigned int platContainer,bool hasLive,const Identity& liveId,bool liveExists,
        bool hasShipPos,const Vector& shipPos,const Vector& candidatePos)
    {
        if(hasLive && liveExists) return true;
        if(hasShipPos && PositionValid(shipPos) && PositionValid(candidatePos))
            return !NearSavedShipXZ(shipPos,candidatePos);
        const bool matchesSaved=Same(savedId,expectedId) || (hasLive && Same(savedId,liveId));
        return !matchesSaved && platContainer!=0 && savedId.container!=platContainer;
    }
    inline bool BuildingRecordValid(const BuildingRecord& b)
    {
        if(b.instanceID.empty() || b.templateID.empty() || !PositionValid(b.localPosition)) return false;
        if(fabs(b.localPosition.x)>8192 || fabs(b.localPosition.y)>8192 || fabs(b.localPosition.z)>8192) return false;
        if(!_finite(b.lw) || !_finite(b.lx) || !_finite(b.ly) || !_finite(b.lz)) return false;
        const double qn=b.lw*b.lw+b.lx*b.lx+b.ly*b.ly+b.lz*b.lz;
        return qn>0.99 && qn<1.01 && b.homeX>=-1 && b.homeX<=256 && b.homeZ>=-1 && b.homeZ<=256;
    }
    inline bool ChildPoseMatches(const Vector& actualLocal,double aw,double ax,double ay,double az,
        const BuildingRecord& saved,double maxPosDistSq=4.0)
    {
        if(!PositionValid(actualLocal) || !BuildingRecordValid(saved)) return false;
        const Vector delta=actualLocal-saved.localPosition;
        if(delta.dot(delta)>maxPosDistSq || !_finite(aw) || !_finite(ax) || !_finite(ay) || !_finite(az)) return false;
        const double an=aw*aw+ax*ax+ay*ay+az*az;
        const double bn=saved.lw*saved.lw+saved.lx*saved.lx+saved.ly*saved.ly+saved.lz*saved.lz;
        const double dot=aw*saved.lw+ax*saved.lx+ay*saved.ly+az*saved.lz;
        return an>0.99 && an<1.01 && bn>0.99 && bn<1.01 && dot*dot/(an*bn)>0.999;
    }
    inline bool Recoverable(const Vector& actual,const Vector& expected)
    {
        if(!PositionValid(actual) || !PositionValid(expected)) return false;
        const Vector d=actual-expected;
        return d.x*d.x+d.z*d.z<=512.0*512.0 && actual.y<=expected.y+5;
    }
    inline bool PoseMatches(const Snapshot& s,const Vector& p,double w,double x,double y,double z)
    {
        const Vector delta=p-s.position;
        if(!PositionValid(p) || delta.dot(delta)>0.25 || !_finite(w) || !_finite(x) || !_finite(y) || !_finite(z)) return false;
        const double a=s.w*s.w+s.x*s.x+s.y*s.y+s.z*s.z,b=w*w+x*x+y*y+z*z;
        const double dot=s.w*w+s.x*x+s.y*y+s.z*z;
        return a>0.99 && a<1.01 && b>0.99 && b<1.01 && dot*dot/(a*b)>0.99999;
    }
    inline bool ResolveFirstSave(Snapshot& s,const Identity& handle,const std::string& model,
                                  const std::string& uid,const Vector& pos,double w,double x,double y,double z)
    {
        if(!s.present || !Same(s.platform,handle) || s.instanceID!=LiveHullKey(handle) ||
           model!=s.templateID || uid.empty() || LiveHull(uid) || !PoseMatches(s,pos,w,x,y,z)) return false;
        s.instanceID=uid;
        return true;
    }
    // Handles are reusable hints. Count distinct pose-verified objects only.
    template<class T> struct UniqueCandidate
    {
        T* match;
        bool ambiguous;
        UniqueCandidate() : match(NULL),ambiguous(false) {}
        void consider(T* candidate,bool verified)
        {
            if(!candidate || !verified) return;
            if(match && candidate!=match) ambiguous=true;
            else match=candidate;
        }
        T* result() const { return ambiguous?NULL:match; }
    };
    inline std::string Hex(const std::string& s)
    {
        if(s.empty()) return "-";
        const char* digits="0123456789abcdef"; std::string out;
        for(size_t i=0;i<s.size();++i) { const unsigned char c=s[i]; out+=digits[c>>4]; out+=digits[c&15]; }
        return out;
    }
    inline int Digit(char c)
    { return c>='0'&&c<='9'?c-'0':(c>='a'&&c<='f'?c-'a'+10:-1); }
    inline bool ReadString(std::istream& in,std::string& out)
    {
        std::string token; if(!(in>>token) || token.size()>8192) return false;
        out.clear(); if(token=="-") return true;
        if(token.size()%2) return false;
        for(size_t i=0;i<token.size();i+=2)
        { const int a=Digit(token[i]),b=Digit(token[i+1]); if(a<0||b<0) return false; out+=static_cast<char>(a*16+b); }
        return out.find('\0')==std::string::npos;
    }
    inline void WriteIdentity(std::ostream& out,const Identity& h)
    { out<<h.type<<' '<<h.container<<' '<<h.containerSerial<<' '<<h.index<<' '<<h.serial<<' '; }
    inline bool ReadIdentity(std::istream& in,Identity& h,bool town=false)
    {
        unsigned long long v[5];
        for(int i=0;i<5;++i) if(!(in>>v[i]) || v[i]>0xFFFFFFFFULL) return false;
        h.type=static_cast<unsigned int>(v[0]); h.container=static_cast<unsigned int>(v[1]);
        h.containerSerial=static_cast<unsigned int>(v[2]); h.index=static_cast<unsigned int>(v[3]); h.serial=static_cast<unsigned int>(v[4]);
        // Town handles use a container identity and may have zero index/serial.
        if(town) return h.type==13 && h.container!=0 && h.containerSerial!=0;
        return h.type<256 && h.index!=0 && h.serial!=0;
    }
    inline void WriteVector(std::ostream& out,const Vector& p) { out<<p.x<<' '<<p.y<<' '<<p.z<<' '; }
    inline bool ReadVector(std::istream& in,Vector& p)
    { return !!(in>>p.x>>p.y>>p.z) && PositionValid(p); }
    inline std::string Encode(const Snapshot& s)
    {
        std::ostringstream out; out.imbue(std::locale::classic()); out<<std::setprecision(17);
        out<<"FLOATING_BASE_SAVE 1 "<<s.present<<'\n';
        if(s.present)
        {
            WriteIdentity(out,s.platform); out<<Hex(s.instanceID)<<' '<<Hex(s.templateID)<<'\n';
            WriteVector(out,s.position); out<<s.w<<' '<<s.x<<' '<<s.y<<' '<<s.z<<'\n';
            out<<s.people.size()<<' '<<s.seeds.size()<<'\n';
            for(size_t i=0;i<s.people.size();++i)
            { const Person& p=s.people[i]; WriteIdentity(out,p.identity); out<<Hex(p.templateID)<<' '; WriteVector(out,p.localPosition); out<<p.floor<<'\n'; }
            for(size_t i=0;i<s.seeds.size();++i) { WriteVector(out,s.seeds[i]); out<<'\n'; }
            if(s.homeX!=-1 || s.homeZ!=-1) out<<"HOME "<<s.homeX<<' '<<s.homeZ<<'\n';
            if(s.moored) out<<"MOORED\n";
            if(s.hasMoorAGL) out<<"MOOR_AGL "<<s.moorAGL<<'\n';
            if(s.hasDrive) out<<"DRIVE "<<s.drive.speed<<' '<<s.drive.agl<<' '<<s.drive.target<<' '<<s.drive.follow
                <<' '<<s.drive.ship<<' '<<s.drive.camera<<' '<<s.drive.cockpit<<'\n';
            if(s.station) { out<<"STATION ";WriteIdentity(out,s.stationTown);out<<(s.stationLow?1:0)<<'\n'; }
            if(s.remote) out<<"REMOTE\n";
            if(s.hasPilot) { out<<"PILOT "; WriteIdentity(out,s.pilot); out<<'\n'; }
            if(!s.buildings.empty())
            {
                out<<"BUILDINGS "<<s.buildings.size()<<'\n';
                for(size_t i=0;i<s.buildings.size();++i)
                {
                    const BuildingRecord& b=s.buildings[i];
                    WriteIdentity(out,b.identity);
                    out<<Hex(b.instanceID)<<' '<<Hex(b.templateID)<<' ';
                    WriteVector(out,b.localPosition);
                    out<<b.lw<<' '<<b.lx<<' '<<b.ly<<' '<<b.lz<<' '<<b.homeX<<' '<<b.homeZ<<'\n';
                }
            }
        }
        out<<"END\n"; return out.str();
    }
    inline bool Decode(const std::string& bytes,Snapshot& result)
    {
        if(bytes.size()>2097152) return false;
        std::istringstream in(bytes); in.imbue(std::locale::classic()); Snapshot s;
        std::string magic,end; int version=0,present=-1;
        if(!(in>>magic>>version>>present) || magic!="FLOATING_BASE_SAVE" || version!=1 || (present!=0&&present!=1)) return false;
        s.present=present!=0;
        if(s.present)
        {
            if(!ReadIdentity(in,s.platform) || !ReadString(in,s.instanceID) || !ReadString(in,s.templateID) || s.instanceID.empty() || s.templateID.empty() ||
                !ReadVector(in,s.position) || !(in>>s.w>>s.x>>s.y>>s.z) || !PoseMatches(s,s.position,s.w,s.x,s.y,s.z)) return false;
            unsigned int people=0,seeds=0;
            if(!(in>>people>>seeds) || people>8192 || seeds==0 || seeds>32) return false;
            for(unsigned int i=0;i<people;++i)
            {
                Person p;
                if(!ReadIdentity(in,p.identity) || !ReadString(in,p.templateID) || p.templateID.empty() || !ReadVector(in,p.localPosition) ||
                    !(in>>p.floor) || p.floor< -1 || p.floor>100 || fabs(p.localPosition.x)>8192 || fabs(p.localPosition.y)>8192 || fabs(p.localPosition.z)>8192) return false;
                for(size_t j=0;j<s.people.size();++j) if(Same(s.people[j].identity,p.identity)) return false;
                s.people.push_back(p);
            }
            for(unsigned int i=0;i<seeds;++i)
            { Vector p; if(!ReadVector(in,p) || fabs(p.x)>8192 || fabs(p.y)>8192 || fabs(p.z)>8192) return false; s.seeds.push_back(p); }
        }
        bool seenPilot=false,seenBuildings=false;
        if(!(in>>end)) return false;
        while(s.present && end!="END")
        {
            if(end=="HOME" && s.homeX==-1)
            {
                if(!(in>>s.homeX>>s.homeZ) || s.homeX<0 || s.homeX>=64 || s.homeZ<0 || s.homeZ>=64) return false;
            }
            else if(end=="REMOTE" && !s.remote && !seenPilot) s.remote=true;
            else if(end=="MOORED" && !s.moored) s.moored=true;
            else if(end=="MOOR_AGL" && !s.hasMoorAGL)
            {
                if(!(in>>s.moorAGL) || !_finite(s.moorAGL) || s.moorAGL<100.0 || s.moorAGL>700.0) return false;
                s.hasMoorAGL=true;
            }
            else if(end=="DRIVE" && !s.hasDrive)
            {
                DriveSettings& d=s.drive;
                if(!(in>>d.speed>>d.agl>>d.target>>d.follow>>d.ship>>d.camera>>d.cockpit) || !d.valid()) return false;
                s.hasDrive=true;
            }
            else if(end=="STATION" && !s.station)
            {
                int low=-1;
                if(!ReadIdentity(in,s.stationTown,true) || !(in>>low) || (low!=0 && low!=1)) return false;
                s.station=true;s.stationLow=low!=0;
            }
            else if(end=="PILOT" && !s.remote && !seenPilot)
            {
                if(!ReadIdentity(in,s.pilot)) return false;
                s.hasPilot=true; seenPilot=true;
            }
            else if(end=="BUILDINGS" && !seenBuildings)
            {
                unsigned int count=0;
                if(!(in>>count) || count==0 || count>16384) return false;
                BuildingIndex index;
                s.buildings.reserve(count);
                for(unsigned int i=0;i<count;++i)
                {
                    BuildingRecord b;
                    if(!ReadIdentity(in,b.identity) || !ReadString(in,b.instanceID) || !ReadString(in,b.templateID) ||
                        !ReadVector(in,b.localPosition) || !(in>>b.lw>>b.lx>>b.ly>>b.lz>>b.homeX>>b.homeZ) ||
                        !BuildingRecordValid(b)) return false;
                    if(!index.add(b)) return false;
                    s.buildings.push_back(b);
                }
                seenBuildings=true;
            }
            else return false;
            if(!(in>>end)) return false;
        }
        if(end!="END") return false;
        in>>std::ws; if(!in.eof()) return false;
        result=s; return true;
    }
}
