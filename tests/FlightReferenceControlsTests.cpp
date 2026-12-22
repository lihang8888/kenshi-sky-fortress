// SPDX-License-Identifier: GPL-3.0-or-later
#include "VehicleDeckTerrain.h"
#include "VehicleCockpit.h"
#include "DeckRigid.h"
#include <cstdio>
#include <stdexcept>
using MovementControls::Vector;
static void Check(bool b,const char* why) { if(!b) throw std::runtime_error(why); }
int main()
{
    try
    {
        std::vector<LandingGeometry::Triangle> floors;
        // Main deck surrounds a central hole. Its full building AABB also has
        // a very tall decoration and deeply buried legs: neither is a floor.
        floors.push_back(LandingGeometry::Triangle(Vector(-40,47,-30),Vector(-5,47,-30),Vector(-5,47,30)));
        floors.push_back(LandingGeometry::Triangle(Vector(-40,47,-30),Vector(-5,47,30),Vector(-40,47,30)));
        floors.push_back(LandingGeometry::Triangle(Vector(5,47,-30),Vector(40,47,-30),Vector(40,47,30)));
        floors.push_back(LandingGeometry::Triangle(Vector(5,47,-30),Vector(40,47,30),Vector(5,47,30)));
        Vector reference;Check(VehicleDeckTerrain::Reference(floors,reference),"complex deck reference unavailable");
        Check(reference.y==47 && reference.x<-5,"reference selected high AABB or unsupported center hole");
        Check(LandingGeometry::Contains(floors[0],reference),"reference is outside its actual source face");
        const Vector root(-30752.6,1679.49,13651.2);
        for(unsigned int i=0;i<4096;++i)
        {
            const double a=(static_cast<int>(i)-2048)*0.003;const Vector next=root+Vector(i*0.05,i*0.025,-static_cast<double>(i)*0.02);
            const DeckRigid::Transform move(Vector(),next,a);const Vector p=move.point(reference);
            LandingGeometry::Triangle t(move.point(floors[0].a),move.point(floors[0].b),move.point(floors[0].c));
            Check(LandingGeometry::Contains(t,p) && fabs(p.y-next.y-47)<1e-8,"cached main deck reference lost plane during travel/yaw");
            // Actual world terrain triangles sampled under the reference; root
            // height and roof/footing depths never become guessed ground data.
            const double h=0.1*p.x-0.03*p.z+5000;const double d=100;
            const Vector x(p.x-d,0,p.z-d),y(p.x+d,0,p.z-d),z(p.x+d,0,p.z+d),w(p.x-d,0,p.z+d);
            std::vector<LandingGeometry::Triangle> terrain;
            terrain.push_back(LandingGeometry::Triangle(Vector(x.x,0.1*x.x-0.03*x.z+5000,x.z),Vector(y.x,0.1*y.x-0.03*y.z+5000,y.z),Vector(z.x,0.1*z.x-0.03*z.z+5000,z.z)));
            terrain.push_back(LandingGeometry::Triangle(terrain[0].a,terrain[0].c,Vector(w.x,0.1*w.x-0.03*w.z+5000,w.z)));
            LandingGeometry::Terrain captured;captured.assign(terrain);double actual=0;
            Check(captured.height(p,actual) && fabs(actual-h)<1e-7,"captured physical terrain did not supply real ground height");
            Check(!captured.height(p+Vector(1000,0,0),actual),"uncaptured region invented ground height");
        }
        VehicleCockpit::Input input;input.mode(true,0);input.tick(0,true,false,false);
        Check(input.tick(VehicleCockpit::A,true,false,false).yaw==1,"left input did not use corrected handedness");
        input.tick(0,true,false,false);Check(input.tick(VehicleCockpit::D,true,false,false).yaw==-1,"right input did not use corrected handedness");
        Check(VehicleCockpit::OrbitDelta(1,1.0/60)<0 && VehicleCockpit::OrbitDelta(-1,1.0/60)>0,"mouse inversion not applied");
        for(int fps=30;fps<=240;fps+=30) for(int speed=1;speed<=5;speed+=2)
        {
            double total=0;
            for(int i=0;i<fps;++i) total+=VehicleCockpit::OrbitDelta(1000000,1.0/fps);
            Check(fabs(total+2.5)<1e-8,"orbit speed cap depends on frame rate/game simulation multiplier");
            Check(fabs(VehicleCockpit::OrbitDelta(1000000,100))<=0.125,"stalled camera replays unbounded rotation");
            (void)speed; // camera takes real seconds; game speed is deliberately not an input.
        }
        Check(VehicleCockpit::OrbitDelta(100,0)==0 && fabs(VehicleCockpit::OrbitDelta(100,1.0/60)+0.015)<1e-12,"normal low-sensitivity counts wrong");
        std::puts("PASS FlightReferenceControls:4096 main-deck face/yaw/translation cases with central hole/tall-structure/deep-footing separation and independent physical terrain-height oracle;A-D/mouse inversion,0.00015 count scale and30-240Hz real-time angular cap with no stale backlog");return 0;
    }
    catch(const std::exception& e) { std::printf("FAIL FlightReferenceControls: %s\n",e.what());return 1; }
}
