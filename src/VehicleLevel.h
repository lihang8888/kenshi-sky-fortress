// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <cmath>
#include <float.h>
namespace VehicleLevel
{
    struct Rotation
    {
        double w,x,y,z;
        Rotation(double a=1,double b=0,double c=0,double d=0):w(a),x(b),y(c),z(d) {}
    };
    // Project the actual forward direction onto the horizontal plane. At a
    // vertical heading the horizontal right axis supplies a stable fallback.
    // A quaternion sign/scale change must not change the chosen heading.
    inline bool Horizontal(const Rotation& input,Rotation& result,double& yaw)
    {
        if(!_finite(input.w) || !_finite(input.x) || !_finite(input.y) || !_finite(input.z)) return false;
        const double n=input.w*input.w+input.x*input.x+input.y*input.y+input.z*input.z;
        if(!_finite(n) || n<1e-12 || n>1e12) return false;
        const double s=1/std::sqrt(n),w=input.w*s,x=input.x*s,y=input.y*s,z=input.z*s;
        double forwardX=2*(x*z+w*y),forwardZ=1-2*(x*x+y*y);
        if(forwardX*forwardX+forwardZ*forwardZ<1e-10)
        { forwardX=-2*(x*z-w*y);forwardZ=1-2*(y*y+z*z); }
        if(forwardX*forwardX+forwardZ*forwardZ<1e-10) return false;
        yaw=std::atan2(forwardX,forwardZ);
        result=Rotation(std::cos(yaw*0.5),0,std::sin(yaw*0.5),0);return true;
    }
}
