// SPDX-License-Identifier: GPL-3.0-or-later
#include "DeckCoverage.h"
#include <cstdio>
#include <limits>
#include <stdexcept>
using namespace DeckCoverage;
void Check(bool v,const char* msg) { if(!v) throw std::runtime_error(msg); }
int main()
{
    try
    {
        const Vector platform(-30995.5,1788.41,13853.2),center(-30995.5,1787.42,13901.6),half(184.287,64.8444,235.759);
        for(int deg=0;deg<360;++deg)
        {
            const double a=deg*0.017453292519943;
            const Vector right(cos(a),0,-sin(a)),forward(sin(a),0,cos(a));
            int rim=0;
            for(int row=0;row<5;++row) for(int col=0;col<5;++col)
            {
                const Vector d=SkySample(platform,right,forward,row,col)-platform;
                const double x=fabs(d.dot(right)),z=fabs(d.dot(forward));
                Check(x<500 && z<600,"rotated sky coverage left the slab");
                if(x>400 || z>480) ++rim;
            }
            Check(rim==16,"expanded strip omitted");
        }
        const Vector south=Sample(center,half,Vector(1,0,0),Vector(0,0,1),3,2);
        Check(fabs(south.z-13807.2964)<0.001 && south.z<13824,"regression: sampled real deck extends into the zone omitted by north-only passenger seeds");
        std::vector<Vector> local,world;
        Append(local,Vector(south.x,1835.93,south.z)-platform);
        Append(local,Vector(-30995.5,1835.93,13901.6)-platform);
        const Vector moved=platform+Vector(-60,10,0); Translate(local,moved,world);
        Check(world.size()==2 && world[0].z<13824 && world[1].z>13824,"both physical deck regions survive translation, independent of passenger location");
        Check(fabs(world[0].y-1845.93)<0.0001 && fabs(world[0].x+31055.5)<0.0001,"body-relative coverage follows lift and translation without terrain projection");
        Check(!Append(world,world[0]+Vector(0,0.01,0)) && world.size()==2,"nearby passenger and physical samples deduplicate");
        for(int i=0;i<100;++i) Append(world,Vector(i*10,100,0));
        Check(world.size()==32 && world[0].z<13824 && world[1].z>13824,"coverage inserted first cannot be crowded out by many passenger seeds");
        Check(!Append(world,Vector(0,std::numeric_limits<double>::infinity(),0)),"invalid geometry point is rejected");
        std::puts("PASS: missing-half zone regression, independent physical coverage, translation/lift, duplicate suppression and bounded seed priority.");
        return 0;
    }
    catch(const std::exception& e) { std::fprintf(stderr,"FAIL: %s\n",e.what()); return 1; }
}
