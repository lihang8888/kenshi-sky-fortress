// SPDX-License-Identifier: GPL-3.0-or-later
#include "VehicleCollision.h"
#include <cstdio>
#include <stdexcept>
#include <vector>
using namespace VehicleCollision;
static void Check(bool ok,const char* why) { if(!ok) throw std::runtime_error(why); }
static Box Make(double x,double y,double z,double hx,double hy,double hz)
{ Box b;b.center=Vector(x,y,z);b.half=Vector(hx,hy,hz);return b; }
static bool Intersects(const Box& a,const Box& b)
{ const Vector d=a.center-b.center;return fabs(d.x)<=a.half.x+b.half.x && fabs(d.y)<=a.half.y+b.half.y && fabs(d.z)<=a.half.z+b.half.z; }
struct Oracle
{
    std::vector<Box> obstacles;unsigned int calls;bool failed;bool ground;
    Oracle():calls(0),failed(false),ground(false) {}
    bool bounds(unsigned int i,Box& out) const { if(i>=obstacles.size()) return false; out=obstacles[i]; return true; }
    bool terrain(unsigned int) const { return ground; }
    bool incomplete() const { return failed; }unsigned int tests() const { return calls; }
    bool overlap(unsigned int i,const Box& b)
    { if(calls++>=NARROW_LIMIT) { failed=true;return true; }return Intersects(b,obstacles[i]); }
    bool sweep(unsigned int i,const Box& b,const Vector& d) { return overlap(i,Swept(b,d,0,0)); }
};
struct BoundedOracle
{
    std::vector<Box> obstacles;unsigned int calls,boundsCalls;bool failed;
    BoundedOracle():calls(0),boundsCalls(0),failed(false) {}
    bool bounds(unsigned int i,Box& out) const { if(i>=obstacles.size()) return false; out=obstacles[i]; return true; }
    bool terrain(unsigned int) const { return false; }
    bool incomplete() const { return failed; }unsigned int tests() const { return calls; }
    bool aabbHit(unsigned int i,const Box& q)
    {
        ++boundsCalls;
        Vector qMin,qMax;WorldAABB(q,qMin,qMax);
        const Box& c=obstacles[i];
        return AABBOverlap(qMin,qMax,c.center-c.half,c.center+c.half);
    }
    bool overlap(unsigned int i,const Box& b)
    {
        if(!aabbHit(i,b)) return false;
        if(calls++>=NARROW_LIMIT) { failed=true;return true; }
        return Intersects(b,obstacles[i]);
    }
    bool sweep(unsigned int i,const Box& b,const Vector& d)
    {
        const Box s=Swept(b,d,0,0);
        if(!aabbHit(i,s)) return false;
        if(calls++>=NARROW_LIMIT) { failed=true;return true; }
        return Intersects(s,obstacles[i]);
    }
};
int main()
{
    try
    {
        Box parts[3]={Make(-20,100,0,2,100,2),Make(20,100,0,2,100,2),Make(0,202,0,25,2,10)};
        Oracle gap;gap.obstacles.push_back(Make(0,60,0,5,5,5));
        Check(Refine(parts,3,Vector(),Vector(0,0.00333405,0),0,1,false,gap).clear(),"empty space between long lagoon legs blocks takeoff");
        Oracle floor;floor.obstacles.push_back(Make(0,-1,0,1000,1,1000));
        Detail up=Refine(parts,3,Vector(),Vector(0,0.00333405,0),0,1,false,floor);
        Check(up.clear() && up.released==2,"existing lower contact cannot separate upward");
        Oracle deep;deep.ground=true;deep.obstacles.push_back(Make(0,125,0,1000,125,1000));
        Check(Refine(parts,3,Vector(),Vector(0,0.4,0),0,1,false,deep).clear(),"deeply buried native terrain still blocks vertical separation");
        Oracle deepSolid;deepSolid.obstacles=deep.obstacles;
        Check(!Refine(parts,3,Vector(),Vector(0,0.4,0),0,1,false,deepSolid).clear(),"deep terrain exception leaks into an unverified solid obstacle");
        Oracle newTerrain;newTerrain.ground=true;newTerrain.obstacles.push_back(Make(0,280,0,1000,1,1000));
        Check(Refine(parts,3,Vector(),Vector(0,80,0),0,1,false,newTerrain).clear(),"terrain surface from initially buried support prevents pure vertical escape");
        Oracle terrainRoof;terrainRoof.ground=false;terrainRoof.obstacles=newTerrain.obstacles;
        Check(!Refine(parts,3,Vector(),Vector(0,80,0),0,1,false,terrainRoof).clear(),"unknown overhead object granted heightfield escape");
        Oracle terrainSide;terrainSide.ground=true;terrainSide.obstacles=deep.obstacles;
        Check(!Refine(parts,3,Vector(),Vector(0.2,0.4,0),0,1,false,terrainSide).clear(),"monotone terrain exemption permits lateral penetration");
        Oracle horizontal;horizontal.obstacles=floor.obstacles;
        Check(!Refine(parts,3,Vector(),Vector(0.5,0,0),0,1,false,horizontal).clear(),"ground exemption leaks into lateral movement");
        Oracle down;down.obstacles=floor.obstacles;
        Check(!Refine(parts,3,Vector(),Vector(0,-0.1,0),0,1,false,down).clear(),"ground exemption permits descent into terrain");
        Oracle turn;turn.obstacles=floor.obstacles;
        Check(!Refine(parts,3,Vector(),Vector(0,0.01,0),0.001,1,false,turn).clear(),"ground exemption permits simultaneous rotation");
        Oracle roof;roof.obstacles=floor.obstacles;roof.obstacles.push_back(Make(0,210.3,0,100,0.01,100));
        Check(!Refine(parts,3,Vector(),Vector(0,0.1,0),0,2,false,roof).clear(),"ceiling swallowed by initial terrain contact allowance");
        Oracle ahead;ahead.obstacles.push_back(Make(0,214,0,100,0.1,100));
        Check(!Refine(parts,3,Vector(),Vector(0,12,0),0,1,true,ahead).clear(),"upward braking sweep misses future ceiling");
        Oracle release;release.obstacles=floor.obstacles;
        Check(Refine(parts,3,Vector(),Vector(0,12,0),0,1,true,release).clear(),"forecast cancels valid takeoff because feet touch ground");
        Oracle dense;for(unsigned int i=0;i<NARROW_LIMIT;++i) dense.obstacles.push_back(Make(300+i,600,0,1,1,1));
        Check(Refine(parts,3,Vector(),Vector(0,1,0),0,NARROW_LIMIT,false,dense).incomplete,"narrow phase budget exhaustion silently allows flight");
        Box shipParts[5]={Make(0,16,0,500,8,600),Make(-250,40,-250,150,20,200),Make(250,40,-250,150,20,200),Make(-250,40,250,150,20,200),Make(250,40,250,150,20,200)};
        BoundedOracle crowded;
        for(unsigned int i=0;i<200;++i) crowded.obstacles.push_back(Make(-600+static_cast<double>(i)*6,-260,0,5,5,5));
        Detail descent=Refine(shipParts,5,Vector(0,0,0),Vector(0,-20,0),0,200,true,crowded);
        Check(descent.clear() && !descent.incomplete && descent.tests==0,"AABB prefilter failed to skip 200 disjoint below-deck obstacles");
        crowded.obstacles[100]=Make(0,-8,0,20,6,20);
        Detail blockedDescent=Refine(shipParts,5,Vector(0,0,0),Vector(0,-20,0),0,200,true,crowded);
        Check(blockedDescent.blocked && !blockedDescent.incomplete && blockedDescent.tests==1,"AABB prefilter missed real obstacle during 5-part sweep");
        const Box initial=Make(11,25,-8,2,7,4);const Vector origin(4,2,1),next(-120,100,40);const double a=0.7;
        const Box transformed=RigidBox(initial,origin,next,a);
        for(int j=0;j<8;++j)
        {
            Vector p=initial.center+Vector((j&1)?2:-2,(j&2)?7:-7,(j&4)?4:-4)-origin;
            p=next+Vector(cos(a)*p.x+sin(a)*p.z,p.y,-sin(a)*p.x+cos(a)*p.z);
            const Vector error=p-transformed.center;
            Check(fabs(error.x)<=transformed.half.x+1e-8 && fabs(error.z)<=transformed.half.z+1e-8,"cached local component bounds lose a rotated corner");
        }
        const Box obb=RigidOBB(initial,origin,next,a);
        Check(fabs(obb.half.x-2)<1e-9 && fabs(obb.half.y-7)<1e-9 && fabs(obb.half.z-4)<1e-9 && fabs(obb.yaw-a)<1e-9,"RigidOBB bloated half extents or lost yaw");
        Box grazeParts[1]={Make(0,10,0,10,5,10)};
        Oracle graze;graze.obstacles.push_back(Make(15,10,0,5,5,5));
        Check(Refine(grazeParts,1,Vector(),Vector(-0.5,0,0),0,1,false,graze).clear(),"horizontal step moving away from grazing obstacle remained blocked");
        Check(!Refine(grazeParts,1,Vector(),Vector(0.5,0,0),0,1,false,graze).clear(),"horizontal step deeper into grazing obstacle was allowed");
        Box cliffParts[1]={Make(0,10,0,15,5,10)};
        Oracle cliff;cliff.obstacles.push_back(Make(20,10,0,14.75,5,10));
        Check(Refine(cliffParts,1,Vector(),Vector(-0.5,0,0),0,1,false,cliff).clear(),"deep cliff overlap could not back out");
        Check(!Refine(cliffParts,1,Vector(),Vector(0.5,0,0),0,1,false,cliff).clear(),"deep cliff overlap allowed pushing deeper");
        Oracle cliffSlope;cliffSlope.obstacles.push_back(Make(20,4.0,0,14.75,9.25,10));
        Check(Refine(cliffParts,1,Vector(),Vector(0,1.0,0),0,1,false,cliffSlope).clear(),"pure climb separating upper half from lower cliff slope remained blocked");
        Box yawPart[1]={Make(0,10,-500,15,5,10)};
        Oracle yawCliff;yawCliff.obstacles.push_back(Make(20,10,-500,14.75,5,10));
        Check(Refine(yawPart,1,Vector(),Vector(),0.01,1,false,yawCliff).clear(),"unwinding yaw away from off-center cliff remained blocked");
        Check(!Refine(yawPart,1,Vector(),Vector(),-0.01,1,false,yawCliff).clear(),"yawing deeper into off-center cliff was allowed");
        bool seenCell[32]={false};
        const double xs[4]={-350.0,-100.0,100.0,350.0};
        const double zs[4]={-400.0,-120.0,120.0,400.0};
        const double ys[2]={16.0,105.0};
        for(int iy=0;iy<2;++iy) for(int iz=0;iz<4;++iz) for(int ix=0;ix<4;++ix)
        {
            const int c=LocalCellIndex(xs[ix],ys[iy],zs[iz]);
            Check(c>=0 && c<32 && !seenCell[c],"LocalCellIndex did not assign distinct cell per band and floor");
            seenCell[c]=true;
        }
        std::puts("PASS VehicleHullRefinement: lagoon leg gaps, current lower-contact upward separation, ceiling/new/lateral/down/yaw blocking, cliff separation/yaw, 32-cell partition, escape-to-clear, forecast and bounded narrow queries, rigid OBB bounds");return 0;
    }
    catch(const std::exception& e) { std::printf("FAIL VehicleHullRefinement: %s\n",e.what());return 1; }
}
