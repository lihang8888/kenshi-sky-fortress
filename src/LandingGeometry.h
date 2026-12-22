// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "DeckGeometryDiagnostics.h"
#include <vector>
#include <algorithm>
#include <stdexcept>
namespace LandingGeometry
{
    using MovementControls::Vector;
    const unsigned int FLOOR_LIMIT=32768,TERRAIN_LIMIT=16384,ENTRY_LIMIT=128;
    const unsigned int PEAK_VISIT_LIMIT=4096;
    const double FLOOR_GAP=0.25,ENTRY_STEP=2.0;
    struct Triangle { Vector a,b,c;Triangle() {} Triangle(const Vector& x,const Vector& y,const Vector& z):a(x),b(y),c(z) {} };
    inline double Cross(const Vector& a,const Vector& b) { return a.x*b.z-a.z*b.x; }
    inline double Area(const Triangle& t) { return Cross(t.b-t.a,t.c-t.a); }
    inline bool Valid(const Triangle& t)
    { return t.a.finite() && t.b.finite() && t.c.finite() && _finite(Area(t)) && fabs(Area(t))>1e-9; }
    inline double Height(const Triangle& t,const Vector& p)
    {
        const Vector u=t.b-t.a,v=t.c-t.a,d=p-t.a;const double det=Cross(u,v);
        if(!Valid(t)) throw std::runtime_error("landing plane invalid");
        return t.a.y+Cross(d,v)/det*u.y+Cross(u,d)/det*v.y;
    }
    inline bool Contains(const Triangle& t,const Vector& p)
    {
        const double sign=Area(t)>0?1.0:-1.0;
        return Cross(t.b-t.a,p-t.a)*sign>=-1e-7 && Cross(t.c-t.b,p-t.b)*sign>=-1e-7 && Cross(t.a-t.c,p-t.c)*sign>=-1e-7;
    }
    struct Bounds
    {
        double x0,z0,x1,z1;
        Bounds():x0(DBL_MAX),z0(DBL_MAX),x1(-DBL_MAX),z1(-DBL_MAX) {}
        void add(const Vector& p) { x0=(std::min)(x0,p.x);x1=(std::max)(x1,p.x);z0=(std::min)(z0,p.z);z1=(std::max)(z1,p.z); }
        void add(const Bounds& b) { x0=(std::min)(x0,b.x0);x1=(std::max)(x1,b.x1);z0=(std::min)(z0,b.z0);z1=(std::max)(z1,b.z1); }
        bool intersects(const Bounds& b) const { return x0<=b.x1+1e-7 && x1>=b.x0-1e-7 && z0<=b.z1+1e-7 && z1>=b.z0-1e-7; }
        bool contains(const Vector& p) const { return p.x>=x0-1e-7 && p.x<=x1+1e-7 && p.z>=z0-1e-7 && p.z<=z1+1e-7; }
    };
    inline Bounds Box(const Triangle& t) { Bounds b;b.add(t.a);b.add(t.b);b.add(t.c);return b; }
    // Exact minimum gap over the overlapping horizontal projections. Both
    // heights are affine, so the minimum occurs at a clipped polygon vertex.
    // Sampling corners alone misses a narrow terrain peak inside a large deck.
    inline bool MinimumGap(const Triangle& floor,const Triangle& ground,double& result)
    {
        if(!Valid(floor) || !Valid(ground)) throw std::runtime_error("landing triangle invalid");
        Vector points[10],next[10];unsigned int n=3;points[0]=ground.a;points[1]=ground.b;points[2]=ground.c;
        const Vector edges[3]={floor.a,floor.b,floor.c};const double sign=Area(floor)>0?1.0:-1.0;
        for(unsigned int side=0;side<3 && n;++side)
        {
            const Vector a=edges[side],edge=edges[(side+1)%3]-a;unsigned int count=0;
            Vector previous=points[n-1];double before=Cross(edge,previous-a)*sign;bool oldInside=before>=-1e-8;
            for(unsigned int i=0;i<n;++i)
            {
                const Vector current=points[i];const double after=Cross(edge,current-a)*sign;const bool inside=after>=-1e-8;
                if(inside!=oldInside)
                {
                    const double denominator=before-after;
                    if(fabs(denominator)<1e-20) throw std::runtime_error("landing clip unstable");
                    if(count>=10) throw std::runtime_error("landing clip capacity");
                    next[count++]=previous+(current-previous)*(before/denominator);
                }
                if(inside) { if(count>=10) throw std::runtime_error("landing clip capacity");next[count++]=current; }
                previous=current;before=after;oldInside=inside;
            }
            n=count;for(unsigned int i=0;i<n;++i) points[i]=next[i];
        }
        if(!n) return false;
        result=DBL_MAX;
        for(unsigned int i=0;i<n;++i) result=(std::min)(result,Height(floor,points[i])-Height(ground,points[i]));
        return _finite(result)!=0;
    }
    class Terrain
    {
        struct Node { Bounds bounds;unsigned int begin,end,left,right;double peak;Node():begin(0),end(0),left(~0U),right(~0U),peak(-DBL_MAX) {} };
        struct ByAxis
        {
            const std::vector<Triangle>& triangles;bool z;
            ByAxis(const std::vector<Triangle>& t,bool axis):triangles(t),z(axis) {}
            bool operator()(unsigned int a,unsigned int b) const
            {
                const Triangle& p=triangles[a];const Triangle& q=triangles[b];
                const double x=z?p.a.z+p.b.z+p.c.z:p.a.x+p.b.x+p.c.x;
                const double y=z?q.a.z+q.b.z+q.c.z:q.a.x+q.b.x+q.c.x;
                return x==y?a<b:x<y;
            }
        };
        std::vector<Triangle> triangles;std::vector<unsigned int> order;std::vector<Node> nodes;
        unsigned int build(unsigned int begin,unsigned int end,unsigned int depth)
        {
            if(depth>32) throw std::runtime_error("landing terrain tree depth");
            const unsigned int index=static_cast<unsigned int>(nodes.size());nodes.push_back(Node());
            nodes[index].begin=begin;nodes[index].end=end;Bounds bounds;
            for(unsigned int i=begin;i<end;++i)
            {
                const Triangle& t=triangles[order[i]];bounds.add(Box(t));
                nodes[index].peak=(std::max)(nodes[index].peak,(std::max)(t.a.y,(std::max)(t.b.y,t.c.y)));
            }
            nodes[index].bounds=bounds;
            if(end-begin>8)
            {
                const bool z=bounds.z1-bounds.z0>bounds.x1-bounds.x0;const unsigned int middle=begin+(end-begin)/2;
                std::nth_element(order.begin()+begin,order.begin()+middle,order.begin()+end,ByAxis(triangles,z));
                const unsigned int a=build(begin,middle,depth+1),b=build(middle,end,depth+1);
                nodes[index].left=a;nodes[index].right=b;
            }
            return index;
        }
        void gap(unsigned int node,const Triangle& floor,const Bounds& box,double& minimum,bool& found,unsigned int& tested) const
        {
            const Node& n=nodes[node];if(!n.bounds.intersects(box)) return;
            if(n.left!=~0U) { gap(n.left,floor,box,minimum,found,tested);gap(n.right,floor,box,minimum,found,tested);return; }
            for(unsigned int i=n.begin;i<n.end;++i)
            {
                const Triangle& t=triangles[order[i]];if(!Box(t).intersects(box)) continue;
                ++tested;double value=0;if(MinimumGap(floor,t,value)) { minimum=(std::min)(minimum,value);found=true; }
            }
        }
        void sample(unsigned int node,const Vector& point,double& height,bool& found) const
        {
            const Node& n=nodes[node];if(!n.bounds.contains(point)) return;
            if(n.left!=~0U) { sample(n.left,point,height,found);sample(n.right,point,height,found);return; }
            for(unsigned int i=n.begin;i<n.end;++i)
            {
                const Triangle& t=triangles[order[i]];
                if(Contains(t,point)) { height=(std::max)(height,Height(t,point));found=true; }
            }
        }
        bool peak(unsigned int node,const Bounds& area,double& output,bool& found,unsigned int& visited) const
        {
            if(++visited>PEAK_VISIT_LIMIT) return false;const Node& n=nodes[node];if(!n.bounds.intersects(area)) return true;
            if(area.x0<=n.bounds.x0 && area.x1>=n.bounds.x1 && area.z0<=n.bounds.z0 && area.z1>=n.bounds.z1)
            { output=(std::max)(output,n.peak);found=true;return true; }
            if(n.left!=~0U) return peak(n.left,area,output,found,visited) && peak(n.right,area,output,found,visited);
            for(unsigned int i=n.begin;i<n.end;++i)
            {
                if(++visited>PEAK_VISIT_LIMIT) return false;const Triangle& t=triangles[order[i]];if(!Box(t).intersects(area)) continue;
                output=(std::max)(output,(std::max)(t.a.y,(std::max)(t.b.y,t.c.y)));found=true;
            }
            return true;
        }
    public:
        void clear() { triangles.clear();order.clear();nodes.clear(); }
        unsigned int size() const { return static_cast<unsigned int>(triangles.size()); }
        void assign(const std::vector<Triangle>& input)
        {
            clear();if(input.empty() || input.size()>TERRAIN_LIMIT) throw std::runtime_error("landing terrain triangle capacity");
            triangles=input;order.resize(input.size());nodes.reserve(input.size()*2);
            for(unsigned int i=0;i<input.size();++i) { if(!Valid(input[i])) throw std::runtime_error("landing terrain triangle invalid");order[i]=i; }
            build(0,static_cast<unsigned int>(input.size()),0);
        }
        bool minimumGap(const Triangle& floor,double& minimum,unsigned int& tested) const
        {
            if(nodes.empty() || !Valid(floor)) return false;minimum=DBL_MAX;bool found=false;
            gap(0,floor,Box(floor),minimum,found,tested);return found;
        }
        bool height(const Vector& point,double& output) const
        {
            if(nodes.empty() || !point.finite()) return false;output=-DBL_MAX;bool found=false;
            sample(0,point,output,found);return found && _finite(output);
        }
        bool maximumHeight(const Bounds& area,double& output,unsigned int& visited) const
        {
            output=-DBL_MAX;visited=0;bool found=false;
            return !nodes.empty() && peak(0,area,output,found,visited) && found && _finite(output);
        }
    };
    struct Entry { Vector point,inside,outside,left,right;unsigned int face; };
    struct Deck { std::vector<Triangle> floors;std::vector<Entry> entries;Bounds bounds; };
    inline Vector World(const TransientSeeds::Point4& v,const float* pose)
    {
        const Vector p=DeckGeometryDiagnostics::Position(v);
        return Vector(pose[0]*p.x+pose[4]*p.y+pose[8]*p.z+pose[12],
            pose[1]*p.x+pose[5]*p.y+pose[9]*p.z+pose[13],
            pose[2]*p.x+pose[6]*p.y+pose[10]*p.z+pose[14])*10;
    }
    inline bool Extract(const DeckGeometryDiagnostics::Mesh& mesh,const float* pose,Deck& out)
    {
        using namespace DeckGeometryDiagnostics;out=Deck();
        if(!pose || !Valid(mesh.faces) || !Valid(mesh.edges) || !Valid(mesh.vertices) ||
            mesh.faces.count>32768 || mesh.edges.count>262144 || mesh.vertices.count>131072) return false;
        for(unsigned int i=0;i<16;++i) if(!_finite(pose[i])) return false;
        const Vector x(pose[0],pose[1],pose[2]),y(pose[4],pose[5],pose[6]),z(pose[8],pose[9],pose[10]);
        if(fabs(x.dot(x)-1)+fabs(z.dot(z)-1)+fabs(x.dot(z))>1e-4 ||
            fabs(y.x)+fabs(y.y-1)+fabs(y.z)+fabs(x.y)+fabs(z.y)>1e-5 || Cross(x,z)<0.9999) return false;
        std::vector<Entry> candidates;double lowest=DBL_MAX;
        for(int i=0;i<mesh.faces.count;++i)
        {
            const Face& f=mesh.faces.data[i];if(f.edgeCount<3 || f.edgeCount>64 || f.startEdge<0 || f.startEdge>mesh.edges.count-f.edgeCount) return false;
            Vector vertices[64],center;
            for(unsigned int j=0;j<f.edgeCount;++j)
            {
                const Edge& e=mesh.edges.data[f.startEdge+j];
                if(!Index(e.a,mesh.vertices.count) || !Index(e.b,mesh.vertices.count) || e.b!=mesh.edges.data[f.startEdge+(j+1)%f.edgeCount].a) return false;
                if(e.oppositeFace!=-1 || e.oppositeEdge!=-1)
                {
                    if(!Index(e.oppositeFace,mesh.faces.count) || !Index(e.oppositeEdge,mesh.edges.count)) return false;
                    const Face& other=mesh.faces.data[e.oppositeFace];const Edge& reverse=mesh.edges.data[e.oppositeEdge];
                    if(other.startEdge<0 || other.startEdge>mesh.edges.count-other.edgeCount ||
                        e.oppositeEdge<other.startEdge || e.oppositeEdge>=other.startEdge+other.edgeCount ||
                        reverse.oppositeFace!=i || reverse.oppositeEdge!=f.startEdge+static_cast<int>(j)) return false;
                }
                vertices[j]=World(mesh.vertices.data[e.a],pose);if(!vertices[j].finite()) return false;
                center=center+vertices[j];out.bounds.add(vertices[j]);
            }
            center=center*(1.0/f.edgeCount);Triangle plane;bool planeFound=false;
            for(unsigned int j=1;j+1<f.edgeCount;++j)
            {
                const Triangle t(vertices[0],vertices[j],vertices[j+1]);if(!Valid(t)) continue;
                if(out.floors.size()>=FLOOR_LIMIT) return false;out.floors.push_back(t);plane=t;planeFound=true;
            }
            if(!planeFound) return false;
            for(unsigned int j=0;j<f.edgeCount;++j)
            {
                const Edge& e=mesh.edges.data[f.startEdge+j];
                if(e.oppositeFace!=-1 || e.oppositeEdge!=-1) continue;
                const Vector a=vertices[j],b=vertices[(j+1)%f.edgeCount];
                const Vector along(b.x-a.x,0,b.z-a.z);const double length=std::sqrt(along.dot(along));
                if(length<2 || fabs(a.y-b.y)>0.5) continue;
                Entry entry;entry.face=static_cast<unsigned int>(i);entry.point=(a+b)*0.5;
                Vector direction(-along.z/length,0,along.x/length);
                if(direction.dot(entry.point-center)<0) direction=direction*-1;
                entry.inside=entry.point-direction*0.5;entry.inside.y=Height(plane,entry.inside);
                entry.outside=entry.point+direction*2.5;
                const Vector width=along*((std::min)(length*0.4,1.0)/length);
                entry.left=entry.point-width;entry.right=entry.point+width;
                entry.left.y=Height(plane,entry.left);entry.right.y=Height(plane,entry.right);
                lowest=(std::min)(lowest,entry.point.y);candidates.push_back(entry);
            }
        }
        for(size_t i=0;i<candidates.size();++i) if(candidates[i].point.y<=lowest+1.0)
        { if(out.entries.size()>=ENTRY_LIMIT) return false;out.entries.push_back(candidates[i]); }
        return !out.floors.empty(); // Stairless decks still have a valid clearance surface.
    }
    enum Rejection { ACCEPTED,NO_TERRAIN,ENTRY_ROUGH,DECK_BURIED,INVALID,SAFE_MOORING };
    struct Plan
    {
        Rejection result,boardingFailure;unsigned int entry,triangleTests;double rootY,minimumRoot,entryGap;
        Plan():result(INVALID),boardingFailure(INVALID),entry(~0U),triangleTests(0),rootY(0),minimumRoot(-DBL_MAX),entryGap(0) {}
    };
    class Planner
    {
        const Deck* deck;const Terrain* terrain;double originalRoot,best;unsigned int floorIndex,entryIndex;bool finished;
        Plan plan;bool excluded[ENTRY_LIMIT];
    public:
        Planner():deck(NULL),terrain(NULL),originalRoot(0),best(DBL_MAX),floorIndex(0),entryIndex(0),finished(true) {}
        void begin(const Deck& d,const Terrain& t,double root)
        {
            deck=&d;terrain=&t;originalRoot=root;best=DBL_MAX;floorIndex=entryIndex=0;plan=Plan();
            std::fill(excluded,excluded+ENTRY_LIMIT,false);
            finished=!_finite(root) || d.floors.empty() || d.floors.size()>FLOOR_LIMIT || d.entries.size()>ENTRY_LIMIT || !t.size();
        }
        bool done() const { return finished; }
        const Plan& result() const { return plan; }
        unsigned int checkedFloors() const { return floorIndex; }
        void excludeEntry(unsigned int index)
        {
            if(!deck || index>=deck->entries.size() || floorIndex!=deck->floors.size()) throw std::runtime_error("landing excluded entry invalid");
            excluded[index]=true;entryIndex=0;best=DBL_MAX;plan.entry=~0U;plan.rootY=plan.entryGap=0;plan.result=NO_TERRAIN;finished=false;
        }
        void advance(unsigned int floorBudget=4,unsigned int entryBudget=2)
        {
            if(finished) return;
            for(unsigned int work=0;work<floorBudget && floorIndex<deck->floors.size();++work,++floorIndex)
            {
                double gap=0;
                if(!terrain->minimumGap(deck->floors[floorIndex],gap,plan.triangleTests))
                { plan.result=NO_TERRAIN;finished=true;return; }
                plan.minimumRoot=(std::max)(plan.minimumRoot,originalRoot+FLOOR_GAP-gap);
            }
            if(floorIndex<deck->floors.size()) return;
            if(entryIndex==0) plan.result=NO_TERRAIN;
            for(unsigned int work=0;work<entryBudget && entryIndex<deck->entries.size();++work,++entryIndex)
            {
                if(excluded[entryIndex]) continue;
                const Entry& e=deck->entries[entryIndex];const Vector points[4]={e.point,e.left,e.right,e.outside};double height[4];bool known=true;
                for(int j=0;j<4;++j) if(!terrain->height(points[j],height[j])) { known=false;break; }
                if(!known) continue;
                const double baseTarget=originalRoot+(std::max)(height[0]-points[0].y,(std::max)(height[1]-points[1].y,height[2]-points[2].y))+FLOOR_GAP;
                const double target=(std::max)(baseTarget,plan.minimumRoot);
                const double gap=e.point.y+target-originalRoot-height[0];
                if(!_finite(target) || !_finite(gap) || fabs(target)>100000) { plan.result=INVALID;continue; }
                if(gap>ENTRY_STEP || fabs(e.point.y+target-originalRoot-height[3])>ENTRY_STEP || fabs(height[1]-height[2])>ENTRY_STEP)
                { if(baseTarget<plan.minimumRoot-1e-5) plan.result=DECK_BURIED;else if(plan.result==NO_TERRAIN) plan.result=ENTRY_ROUGH;continue; }
                if(target<best) { best=target;plan.rootY=target;plan.entry=entryIndex;plan.entryGap=gap;plan.result=ACCEPTED; }
            }
            if(entryIndex==deck->entries.size())
            {
                // Later rejected alternatives must not overwrite an accepted entrance.
                if(plan.entry!=~0U) plan.result=ACCEPTED;
                else if(_finite(plan.minimumRoot) && fabs(plan.minimumRoot)<100000 && plan.result!=INVALID)
                {
                    // A rough/buried/missing stair is not a main-deck collision.
                    // Moor safely without claiming an entrance or public route.
                    plan.boardingFailure=plan.result;plan.result=SAFE_MOORING;plan.rootY=plan.minimumRoot;
                }
                finished=true;
            }
        }
    };
    inline Plan Solve(const Deck& deck,const Terrain& terrain,double originalRoot)
    { Planner solver;solver.begin(deck,terrain,originalRoot);while(!solver.done()) solver.advance();return solver.result(); }
}
