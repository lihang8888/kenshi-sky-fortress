// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "DeckRigid.h"
#include "ColliderLifetime.h"
#include <boost/shared_ptr.hpp>
#include <vector>
#include <cfloat>
#include <sstream>
#include <iomanip>

// All callers hold the ship physics gate. This adapter never simulates a scene,
// changes shape flags, or adopts fresh native poses over an established basis.
namespace NativeShapePose
{
    enum { ACTOR_LIMIT=32768, SHAPE_LIMIT=131072 };
    struct Point { float x,y,z; };
    struct Pose
    {
        DeckRigid::Matrix rotation;
        Point position;
        bool valid() const
        { return rotation.valid() && _finite(position.x) && _finite(position.y) && _finite(position.z); }
        bool matchesPose(const Pose& b) const
        {
            double r=0,p=0;
            for(unsigned int i=0;i<9;++i) { const double d=rotation.value[i]-b.rotation.value[i];r+=d*d; }
            const double x=position.x-b.position.x,y=position.y-b.position.y,z=position.z-b.position.z;
            p=x*x+y*y+z*z;
            return valid() && b.valid() && r<1e-6 && p<1e-6;
        }
    };
    typedef char PoseSize[(sizeof(Pose)==48)?1:-1];
    inline void Method(void* object,unsigned int slot)
    {
        if(!object) throw std::runtime_error("shape pose object missing");
        struct Checked { void* table;unsigned int slot; };
        static Checked checked[64];static unsigned int count=0;
        void** table=*reinterpret_cast<void***>(object);
        for(unsigned int i=0;i<count;++i) if(checked[i].table==table && checked[i].slot==slot) return;
        HMODULE module=NULL,core=GetModuleHandleW(L"PhysXCore64.dll");
        if(!core || !GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
            reinterpret_cast<LPCWSTR>(table[slot/8]),&module) || module!=core)
            throw std::runtime_error("shape pose method not in loaded PhysX core");
        if(count<64) { checked[count].table=table;checked[count++].slot=slot; }
    }
    inline Pose Local(void* shape)
    {
        Method(shape,0x50);Pose result;
        void* returned=reinterpret_cast<void*(*)(void*,void*)>((*reinterpret_cast<void***>(shape))[0x50/8])(shape,&result);
        if(returned!=&result || !result.valid()) throw std::runtime_error("shape local pose ABI or rigid basis rejected");
        return result;
    }
    inline void SetLocal(void* shape,const Pose& pose)
    {
        if(!pose.valid()) throw std::runtime_error("shape local pose input rejected");
        Method(shape,0x38);
        reinterpret_cast<void(*)(void*,const void*)>((*reinterpret_cast<void***>(shape))[0x38/8])(shape,&pose);
    }
    inline Pose Global(void* shape)
    {
        Method(shape,0x80);Pose result;
        void* returned=reinterpret_cast<void*(*)(void*,void*)>((*reinterpret_cast<void***>(shape))[0x80/8])(shape,&result);
        if(returned!=&result || !result.valid()) throw std::runtime_error("shape world pose ABI or rigid basis rejected");
        return result;
    }
    inline Pose ActorWorld(void* actor)
    {
        Method(actor,0x48);Pose p;
        void* returned=reinterpret_cast<void*(*)(void*,void*)>((*reinterpret_cast<void***>(actor))[0x48/8])(actor,&p);
        if(returned!=&p || !p.valid())throw std::runtime_error("shape actor world pose ABI rejected");return p;
    }
    inline Pose Compose(const Pose& actor,const Pose& local)
    {
        Pose out;
        for(unsigned int row=0;row<3;++row)for(unsigned int col=0;col<3;++col)
        {
            double v=0;for(unsigned int k=0;k<3;++k)v+=double(actor.rotation.value[row*3+k])*local.rotation.value[k*3+col];
            out.rotation.value[row*3+col]=static_cast<float>(v);
        }
        const float p[3]={local.position.x,local.position.y,local.position.z},a[3]={actor.position.x,actor.position.y,actor.position.z};float result[3];
        for(unsigned int row=0;row<3;++row)
        { double v=a[row];for(unsigned int k=0;k<3;++k)v+=double(actor.rotation.value[row*3+k])*p[k];result[row]=static_cast<float>(v); }
        out.position.x=result[0];out.position.y=result[1];out.position.z=result[2];return out;
    }
    inline double Spacing(float value)
    {
        value=static_cast<float>(fabs(value));unsigned int bits=0;std::memcpy(&bits,&value,4);
        if(!_finite(value) || bits>=0x7f7fffffU)return DBL_MAX;
        ++bits;float next=0;std::memcpy(&next,&bits,4);return double(next)-value;
    }
    inline double PositionError(const Pose& a,const Pose& b)
    { const double x=double(a.position.x)-b.position.x,y=double(a.position.y)-b.position.y,z=double(a.position.z)-b.position.z;return sqrt(x*x+y*y+z*z); }
    inline double RotationError(const Pose& a,const Pose& b)
    { double n=0;for(unsigned int i=0;i<9;++i){const double d=double(a.rotation.value[i])-b.rotation.value[i];n+=d*d;}return n; }
    // A static NxShape stores a world pose. Its local getter subtracts the
    // actor origin again: at 30k+ an ordinary float round trip can exceed 1mm.
    // Budget follows float spacing, never accumulates and respects an offset-scaled hard cap.
    inline double HardCap(const Pose& local)
    {
        const double radius=sqrt(double(local.position.x)*local.position.x+double(local.position.y)*local.position.y+double(local.position.z)*local.position.z);
        return (radius<=5000.0)?0.05:(std::min)(1.0,(std::max)(0.05,0.002+12.0*FLT_EPSILON*(1.0+radius)));
    }
    inline double ActorReadbackLimitSq(const MovementControls::Vector& p)
    {
        const double m=(std::max)(std::fabs(p.x),(std::max)(std::fabs(p.y),std::fabs(p.z)));
        const double tol=(m>5000.0)?(std::min)(0.5,0.05+m*2.0e-7):0.05;
        return tol*tol;
    }
    inline double PositionBudget(const Pose& actor,const Pose& local)
    {
        const Pose world=Compose(actor,local);const double x=Spacing(world.position.x),y=Spacing(world.position.y),z=Spacing(world.position.z);
        const double radius=sqrt(double(local.position.x)*local.position.x+double(local.position.y)*local.position.y+double(local.position.z)*local.position.z);
        return 0.001+1.5*sqrt(x*x+y*y+z*z)+8*FLT_EPSILON*(1+radius);
    }
    inline bool RoundTripMatches(const Pose& actual,const Pose& global,const Pose& wanted,const Pose& actor,double* budgetOut=NULL)
    {
        const double budget=PositionBudget(actor,wanted);if(budgetOut)*budgetOut=budget;
        const double hardCap=HardCap(wanted);
        return actor.valid() && wanted.valid() && actual.valid() && global.valid() && _finite(budget) && _finite(hardCap) && budget<=hardCap &&
            RotationError(actual,wanted)<1e-5 && RotationError(global,Compose(actor,wanted))<1e-5 &&
            PositionError(actual,wanted)<budget && PositionError(global,Compose(actor,wanted))<budget;
    }
    inline void PrintPose(std::ostream& out,const char* label,const Pose& p)
    {
        out<<' '<<label<<"P=("<<p.position.x<<','<<p.position.y<<','<<p.position.z<<") "<<label<<"R=(";
        for(unsigned int i=0;i<9;++i){if(i)out<<',';out<<p.rotation.value[i];}out<<')';
    }
    inline unsigned int Shapes(void* actor,void*const*& shapes)
    {
        Method(actor,0x98);Method(actor,0xA0);
        const unsigned int count=reinterpret_cast<unsigned int(*)(void*)>((*reinterpret_cast<void***>(actor))[0x98/8])(actor);
        if(!count || count>SHAPE_LIMIT) throw std::runtime_error("actor shape count missing or over budget");
        shapes=reinterpret_cast<void*const*(*)(void*)>((*reinterpret_cast<void***>(actor))[0xA0/8])(actor);
        if(!shapes) throw std::runtime_error("actor shape storage missing");return count;
    }
    inline bool Owned(void* shape,void* actor)
    {
        Method(shape,8);
        return reinterpret_cast<void*(*)(void*)>((*reinterpret_cast<void***>(shape))[1])(shape)==actor;
    }
    struct Shape { void* actor;void* native;Pose basis; };
    struct Actor { void* native;size_t start,count;bool nearPivot; };
    class References
    {
        boost::shared_ptr<ColliderLifetime::Token> token_;
        std::vector<Actor> actors_;
        std::vector<Shape> shapes_;
        DynamicPointerIndex index_;
        DynamicPointerIndex shapeIndex_;
        DynamicPointerIndex seen_;
        unsigned int precisionReports_;
        References(const References&);References& operator=(const References&);
    public:
        References():precisionReports_(0) {}
        void clear() { token_.reset();actors_.clear();shapes_.clear();index_.clear();shapeIndex_.clear();seen_.clear();precisionReports_=0; }
        const std::vector<Actor>& actors() const { return actors_; }
        const void* sourceToken() const { return token_.get(); }
        bool containsShape(const void* shape) const { return shapeIndex_.find(shape); }
        bool slot(const void* shape,size_t& index) const
        { return shape && shapeIndex_.find(shape,&index) && index<shapes_.size() && shapes_[index].native==shape; }
        const Actor* actorRange(const void* actor) const
        {
            size_t i=0;
            return index_.find(actor,&i) && i<actors_.size() ? &actors_[i] : NULL;
        }
        bool takePrecisionReport() { if(precisionReports_>=4)return false;++precisionReports_;return true; }
        bool prepared() const { return token_!=NULL; }
        void requireLive() const
        { if(!token_) throw std::runtime_error("shape pose source token missing");token_->requireClean(); }
        const std::vector<Shape>& shapes() const { return shapes_; }
        void bind(const std::vector<void*>& actors,const boost::shared_ptr<ColliderLifetime::Token>& token,bool verifyLayout=true)
        {
            if(!token || actors.empty() || actors.size()>ACTOR_LIMIT) throw std::runtime_error("shape pose source set unavailable");
            token->requireClean();
            if(!token_)
            {
                // Stage the entire basis before publishing. A failed prepare
                // cannot leave a partial set that later snapshots might accept.
                std::vector<Actor> captured;std::vector<Shape> values;
                DynamicPointerIndex index,shapeIndex;
                index.reserve(actors.size());
                shapeIndex.reserve(actors.size()*2);
                for(size_t i=0;i<actors.size();++i)
                {
                    token->requireClean();
                    if(!token->ownsActor(actors[i])) throw std::runtime_error("shape pose actor outside source token");
                    if(index.insert(actors[i],captured.size())!=DynamicPointerIndex::INSERTED)
                        throw std::runtime_error("shape pose duplicate actor");
                    void*const* shapes=NULL;const unsigned int count=Shapes(actors[i],shapes);
                    if(count>SHAPE_LIMIT-values.size()) throw std::runtime_error("ship shape pose budget exceeded");
                    Actor a;a.native=actors[i];a.start=values.size();a.count=count;a.nearPivot=count!=0;
                    for(unsigned int j=0;j<count;++j)
                    {
                        token->requireClean();
                        if(shapeIndex.insert(shapes[j],values.size())!=DynamicPointerIndex::INSERTED || !Owned(shapes[j],actors[i]))
                            throw std::runtime_error("shape pose owner or identity rejected");
                        Shape s;s.actor=actors[i];s.native=shapes[j];s.basis=Local(s.native);
                        const Point& p=s.basis.position;
                        if(double(p.x)*p.x+double(p.y)*p.y+double(p.z)*p.z>2500.*2500.) a.nearPivot=false;
                        s.basis.rotation=s.basis.rotation.orthonormalized();values.push_back(s);
                    }
                    captured.push_back(a);
                }
                token->requireClean();actors_.swap(captured);shapes_.swap(values);index_=index;shapeIndex_=shapeIndex;token_=token;
            }
            if(token_!=token || actors.size()!=actors_.size()) throw std::runtime_error("shape pose reference source changed");
            requireLive();
            if(!verifyLayout)
            {
                bool sameOrder=true;
                for(size_t i=0;i<actors.size();++i) if(actors[i]!=actors_[i].native) { sameOrder=false;break; }
                if(sameOrder) return;
            }
            seen_.clear();seen_.reserve(actors.size());
            for(size_t i=0;i<actors.size();++i)
            {
                requireLive();size_t at=0;
                if(seen_.insert(actors[i],i)!=DynamicPointerIndex::INSERTED || !index_.find(actors[i],&at))
                { token_->invalidate();throw std::runtime_error("shape pose actor set changed"); }
                const Actor& a=actors_[at];void*const* shapes=NULL;unsigned int count=0;
                try { count=Shapes(a.native,shapes); }
                catch(...) { token_->invalidate();throw; }
                if(count!=a.count) { token_->invalidate();throw std::runtime_error("shape pose count changed"); }
                // Order-independent identity matching is unnecessary for PhysX's
                // stable array: any native reorder requests a fresh preparation.
                for(unsigned int j=0;j<count;++j) if(shapes[j]!=shapes_[a.start+j].native)
                { token_->invalidate();throw std::runtime_error("shape pose identity changed"); }
            }
        }
    };
    class Snapshot
    {
        References* references_;
        const void* source_;
        size_t capturedCount_;
        void requireSnapshot() const
        {
            if(!references_ || references_->sourceToken()!=source_ || references_->shapes().size()!=capturedCount_)
                throw std::runtime_error("shape pose snapshot source changed");
            references_->requireLive();
        }
        std::vector<Pose> before_;
        void (*log_)(const std::string&);
        void check(References& refs,size_t index,const Pose& actual,const Pose& wanted,const Pose& actor,const char* phase) const
        {
            refs.requireLive();const Shape& shape=refs.shapes()[index];const Pose global=Global(shape.native);refs.requireLive();double budget=0;
            const bool matches=RoundTripMatches(actual,global,wanted,actor,&budget);
            const bool report=matches && !actual.matchesPose(wanted) && log_ && refs.takePrecisionReport();
            if(matches && !report)return;
            const double hardCap=HardCap(wanted);
            std::ostringstream out;out<<std::setprecision(12)<<(matches?"VEHICLE_SHAPE_PRECISION_ACCEPT":"native shape pose precision/world check differs")
                <<" phase="<<phase<<" index="<<index<<" actor="<<shape.actor<<" shape="<<shape.native<<" sourceToken="<<refs.sourceToken()
                <<" localPositionError="<<PositionError(actual,wanted)<<" positionBudget="<<budget<<" hardCap="<<hardCap<<" rotationSquared="<<RotationError(actual,wanted)
                <<" worldPositionError="<<PositionError(global,Compose(actor,wanted))<<" worldRotationSquared="<<RotationError(global,Compose(actor,wanted));
            PrintPose(out,"wantedLocal",wanted);PrintPose(out,"actualLocal",actual);PrintPose(out,"actorWorld",actor);PrintPose(out,"actualWorld",global);
            if(!matches)throw std::runtime_error(out.str());log_(out.str());
        }
    public:
        Snapshot():references_(NULL),source_(NULL),capturedCount_(0),log_(NULL) {}
        void clear() { references_=NULL;source_=NULL;capturedCount_=0;before_.clear();log_=NULL; }
        void capture(References& references,const std::vector<void*>& inputActors,const boost::shared_ptr<ColliderLifetime::Token>& token,void (*log)(const std::string&)=NULL,bool verifyReadback=true)
        {
            clear();log_=log;const bool firstBind=!references.prepared();
            references.bind(inputActors,token,firstBind || verifyReadback);const std::vector<Shape>& shapes=references.shapes();
            source_=references.sourceToken();capturedCount_=shapes.size();
            // The fast snapshot used to copy the immutable basis verbatim.
            // Rollback already requires this live reference and its exact token.
            if(!firstBind && !verifyReadback)
            { references.requireLive();references_=&references;return; }
            before_.reserve(shapes.size());
            const std::vector<Actor>& actors=references.actors();
            for(size_t a=0;a<actors.size();++a)
            {
                references.requireLive();
                const Pose actor=ActorWorld(actors[a].native);
                references.requireLive();
                for(size_t i=actors[a].start;i<actors[a].start+actors[a].count;++i)
                {
                    references.requireLive();const Pose p=Local(shapes[i].native);
                    try { check(references,i,p,shapes[i].basis,actor,"capture"); }
                    catch(...) { token->invalidate();throw; }
                    before_.push_back(p);
                }
            }
            references.requireLive();references_=&references;
        }
        bool captured() const { return references_!=NULL; }
        bool containsShape(const void* shape) const { return references_ && references_->containsShape(shape); }
        bool nearPivot(const void* actor) const
        {
            requireSnapshot();
            const Actor* a=references_->actorRange(actor);
            return a && a->nearPivot;
        }
        bool actorShapesWithinEnvelope(const void* actor,const Pose& actorBefore,const DeckRigid::Transform& t,double limitSq) const
        {
            if(!references_ || !actor) return false;
            const std::vector<Shape>& shapes=references_->shapes();
            const Actor* range=references_->actorRange(actor);
            if(!range || !range->count) return false;
            for(size_t i=range->start;i<range->start+range->count;++i)
            {
                if(shapes[i].actor!=actor) return false;
                const Pose global=Compose(actorBefore,shapes[i].basis);
                const MovementControls::Vector wp(global.position.x,global.position.y,global.position.z);
                const MovementControls::Vector sd=t.point(wp)-wp;
                if(!sd.finite() || sd.dot(sd)>limitSq) return false;
            }
            return true;
        }
        void apply(bool verifyReadback=true)
        {
            requireSnapshot();
            const std::vector<Shape>& shapes=references_->shapes();
            for(size_t i=0;i<shapes.size();++i)
            { references_->requireLive();SetLocal(shapes[i].native,shapes[i].basis); }
            if(verifyReadback) verify("apply");
        }
        void verify(const char* phase="verify") const
        {
            requireSnapshot();
            const std::vector<Shape>& shapes=references_->shapes();
            const std::vector<Actor>& actors=references_->actors();
            for(size_t a=0;a<actors.size();++a)
            {
                references_->requireLive();const Pose actor=ActorWorld(actors[a].native);references_->requireLive();
                for(size_t i=actors[a].start;i<actors[a].start+actors[a].count;++i)
                { references_->requireLive();check(*references_,i,Local(shapes[i].native),shapes[i].basis,actor,phase); }
            }
        }
        // Called AFTER actor rollback: actor setters themselves perturb shapes.
        void restore()
        {
            if(!references_) return;
            requireSnapshot();
            const std::vector<Shape>& shapes=references_->shapes();
            if(!before_.empty() && before_.size()!=shapes.size()) throw std::runtime_error("shape rollback snapshot count changed");
            bool ok=true;std::string firstFailure;
            for(size_t i=0;i<shapes.size();++i)
            {
                try
                {
                    references_->requireLive();
                    const Pose& saved=before_.empty()?shapes[i].basis:before_[i];
                    SetLocal(shapes[i].native,saved);
                    references_->requireLive();const Pose actor=ActorWorld(shapes[i].actor);references_->requireLive();
                    check(*references_,i,Local(shapes[i].native),saved,actor,"restore");
                }
                catch(const std::exception& e) { ok=false;if(firstFailure.empty())firstFailure=e.what(); }
                catch(...) { ok=false; }
            }
            if(!ok) throw std::runtime_error(std::string("native shape rollback incomplete ")+firstFailure);
        }
        size_t size() const { return references_?capturedCount_:0; }
    private:Snapshot(const Snapshot&);Snapshot& operator=(const Snapshot&);
    };
}
