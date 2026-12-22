// SPDX-License-Identifier: GPL-3.0-or-later
#include "DeckGroundCoherence.h"
#include <cstdio>
#include <stdexcept>
using namespace DeckGroundCoherence;
static void Check(bool value,const char* message) { if(!value) throw std::runtime_error(message); }
int main()
{
    try
    {
        const Vector pivot(-31298.5,483.472,-40195.9),feet(-31099.4,495.4,-40472.8);
        const double yaw=2*atan2(0.548487,0.836159);
        Vector top;
        Check(MainDeckProbe(feet,pivot,yaw,top) && fabs(top.y-(feet.y+4)-0.072)<1e-6,"logged probe origin");
        Check(MainDeckHit(true,false,true,top,top),"verified roof");
        Check(!MainDeckHit(false,false,true,top,top),"hole");
        Check(!MainDeckHit(true,true,true,top,top),"interrupted");
        Check(!MainDeckHit(true,false,false,top,top),"other vessel");
        Check(!MainDeckHit(true,false,true,top+Vector(0,1,0),top),"different storey");
        Check(!MainDeckHit(true,false,true,top+Vector(0.3,0,0),top),"lateral hit");
        Check(MainDeckFace(top,top+Vector(sqrt(334.091),0,0)),"nearby same-level face");
        Check(!MainDeckFace(top,top+Vector(18,0,18)),"diagonal too far");
        Check(!MainDeckFace(top,top+Vector(0,2.1,0)),"upper floor");
        Check(!MainDeckProbe(pivot+Vector(0,-48,-680),pivot,0,top),"lower gallery");
        Check(!MainDeckProbe(pivot+Vector(0,9.9,0),pivot,0,top),"below allowed band");
        Check(!MainDeckProbe(pivot+Vector(498,16,0),pivot,0,top),"rim");
        for(int i=0;i<360;++i)
        {
            const double a=i*0.0174532925199433;
            Check(MainDeckProbe(pivot+Vector(590*sin(a),16,590*cos(a)),pivot,a,top),"rotated interior");
            Check(!MainDeckProbe(pivot+Vector(510*cos(a),16,-510*sin(a)),pivot,a,top),"rotated side");
        }
        // Simulate 32 people walking in different directions at 30 Hz while
        // their deck rises at 12 units/s. Cached floor replies lag one frame.
        for(int frame=0;frame<3000;++frame) for(int person=0;person<32;++person)
        {
            const Vector floor(-20000+frame*0.03+person,350+frame*0.4,20000-person*0.2);
            const Vector havok=floor+Vector(0,0.15,0);
            const Vector cached=floor-Vector(0,0.4,0);
            Check(Candidate(cached,havok,floor),"verified moving passenger not eligible for coherent floor");
            Check(Confirmed(true,false,true,cached,floor),"same ship delayed physical floor rejected");
            Check(!Candidate(floor,havok,floor),"already coherent position performs another repair");
            Check(!Candidate(cached,floor-Vector(0,3,0),floor),"fallen Havok actor gets snapped back aboard");
            Check(!Candidate(cached+Vector(1,0,0),havok,floor),"independent horizontal movement overwritten");
            Check(!Candidate(cached+Vector(1,0,0),havok+Vector(1,0,0),floor),"actor beyond deck edge held above empty space");
            Check(!Confirmed(true,false,false,cached,floor),"nearby different boat grants support");
            Check(!Confirmed(true,true,true,cached,floor),"aborted trace grants support");
            Check(!Confirmed(false,false,true,cached,floor),"missing physical floor grants support");
            Check(!Confirmed(true,false,true,floor-Vector(0,5,0),floor),"ground far below grants support");
        }
        std::puts("PASS DeckGroundCoherence: 4672 probe replay, 360 headings, bounded faces, 96000 walking/lifting frames, rejected foreign/aborted/missing support");return 0;
    }
    catch(const std::exception& e) { std::printf("FAIL DeckGroundCoherence: %s\n",e.what());return 1; }
}
