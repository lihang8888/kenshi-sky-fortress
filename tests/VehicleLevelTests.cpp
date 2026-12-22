// SPDX-License-Identifier: GPL-3.0-or-later
#include "VehicleLevel.h"
#include <cstdio>
#include <stdexcept>
#include <limits>
using namespace VehicleLevel;
static void Check(bool value,const char* message) { if(!value) throw std::runtime_error(message); }
static Rotation Multiply(const Rotation& a,const Rotation& b)
{ return Rotation(a.w*b.w-a.x*b.x-a.y*b.y-a.z*b.z,a.w*b.x+a.x*b.w+a.y*b.z-a.z*b.y,a.w*b.y-a.x*b.z+a.y*b.w+a.z*b.x,a.w*b.z+a.x*b.y-a.y*b.x+a.z*b.w); }
int main()
{
    try
    {
        for(int h=-180;h<=180;h+=5) for(int p=-85;p<=85;p+=5) for(int r=-90;r<=90;r+=15)
        {
            const double yaw=h*0.017453292519943295,pitch=p*0.017453292519943295,roll=r*0.017453292519943295;
            const Rotation input=Multiply(Multiply(Rotation(cos(yaw/2),0,sin(yaw/2),0),Rotation(cos(pitch/2),sin(pitch/2),0,0)),Rotation(cos(roll/2),0,0,sin(roll/2)));
            Rotation a,b;double heading=0,again=0;
            Check(Horizontal(input,a,heading),"tilted preview rejected");
            Check(a.x==0 && a.z==0 && fabs(a.w*a.w+a.y*a.y-1)<1e-12,"result not horizontal unit rotation");
            Check(fabs(sin(heading-yaw))<1e-9 && cos(heading-yaw)>0.999999,"heading changed with pitch/roll");
            Check(Horizontal(a,b,again) && fabs(a.w-b.w)+fabs(a.y-b.y)<1e-12,"repeated bounds drift heading");
            Check(Horizontal(Rotation(-input.w*2,-input.x*2,-input.y*2,-input.z*2),b,again) &&
                fabs(a.w-b.w)+fabs(a.y-b.y)<1e-10,"quaternion sign/scale changes heading");
        }
        Rotation q;double yaw=0;
        Check(Horizontal(Rotation(sqrt(0.5),sqrt(0.5),0,0),q,yaw) && fabs(yaw)<1e-9,"vertical fallback unstable");
        Check(!Horizontal(Rotation(0,0,0,0),q,yaw),"zero quaternion accepted");
        Check(!Horizontal(Rotation(std::numeric_limits<double>::infinity(),0,0,0),q,yaw),"nonfinite quaternion accepted");
        std::puts("PASS VehicleLevel: 33215 pitched/rolled headings; level/up and heading preserved; idempotence, sign/scale, vertical fallback and invalid input");return 0;
    }
    catch(const std::exception& e) { std::printf("FAIL VehicleLevel: %s\n",e.what());return 1; }
}
