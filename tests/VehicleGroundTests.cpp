// SPDX-License-Identifier: GPL-3.0-or-later
#include "VehicleGround.h"
#include <stdexcept>
#include <cstdio>
#include <limits>
using namespace VehicleGround;
static void Check(bool ok,const char* text) { if(!ok) throw std::runtime_error(text); }
int main()
{
    try
    {
        Survey survey;const Vector root(100,80,200),center(102,90,203),half(20,15,30);
        Check(survey.start(root,center,half),"valid survey rejected");
        Check(survey.sample(0).position.x==82 && survey.sample(0).position.z==173 &&
            survey.sample(80).position.x==122 && survey.sample(80).position.z==233,"footprint misses edges or root offset");
        for(unsigned int i=0;i<SAMPLES;++i) survey.add(true,true,i==80?13:10,false);
        const Report& r=survey.report();
        Check(r.status==TERRAIN_ONLY && r.complete() && r.clearance==62 && r.suggestedRoot==18.5 && r.descent==61.5,"landing estimate uses center height rather than worst-case footprint");
        Check(survey.matches(root,center,half) && !survey.matches(root+Vector(0,0.1,0),center,half),"moving survey incorrectly remains fresh");
        survey.start(root,center,half);
        for(unsigned int i=0;i<SAMPLES;++i) survey.add(i!=20,true,10,false);
        Check(survey.report().status==INCOMPLETE && survey.report().valid==80,"unloaded point falsely permits descent");
        survey.start(root,center,half);
        for(unsigned int i=0;i<SAMPLES;++i) survey.add(true,true,10,i==40);
        Check(survey.report().status==WATER,"single submerged edge ignored");
        survey.start(root,center,half);
        for(unsigned int i=0;i<SAMPLES;++i) survey.add(true,true,i==0?30:10,false);
        Check(survey.report().status==ROUGH,"cliff is accepted");
        survey.start(root,center,Vector(200,15,200));
        for(unsigned int i=0;i<SAMPLES;++i) survey.add(true,true,10,false);
        Check(survey.report().status==ROUGH,"sparse huge grid presented as adequate");
        survey.start(root,center,half);
        for(unsigned int i=0;i<SAMPLES;++i) survey.add(true,true,std::numeric_limits<double>::quiet_NaN(),false);
        Check(survey.report().status==INCOMPLETE,"nonfinite terrain accepted");
        survey.clear();Check(!survey.pending() && survey.report().status==EMPTY,"world reset retains survey");
        std::puts("PASS VehicleGround: whole footprint, edge peak, conservative bottom envelope, unloaded/water/cliff/density rejection, pose freshness");return 0;
    }
    catch(const std::exception& e) { std::printf("FAIL VehicleGround: %s\n",e.what());return 1; }
}
