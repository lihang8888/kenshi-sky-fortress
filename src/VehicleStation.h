// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <cmath>
#include <float.h>
#include <algorithm>

namespace VehicleStation
{
    const float OUTPUT=2000.0f;
    struct State
    {
        bool requested;
        float fraction;
        State():requested(false),fraction(0) {}
        bool locked() const { return requested || fraction>0; }
        bool online() const { return requested && fraction>=1; }
        bool toggle(bool idle)
        {
            if(!locked() && idle) { requested=true;return true; }
            if(requested) { requested=false;return true; }
            return false;
        }
        void tick(float dt)
        {
            if(!_finite(dt) || dt<=0) return;
            fraction=(std::max)(0.0f,(std::min)(1.0f,fraction+(requested?dt:-dt)/4.2f));
        }
    };
    enum Link { CONNECT, WAIT, DISCONNECT };
    inline Link Binding(bool wrongShip,bool wrongTown,bool ready,float waited)
    {
        if(wrongShip || wrongTown) return DISCONNECT;
        if(ready) return CONNECT;
        return _finite(waited) && waited<30.0f?WAIT:DISCONNECT;
    }
    inline float Smooth(float x)
    {
        x=(std::max)(0.0f,(std::min)(1.0f,x));
        return x*x*(3-2*x);
    }
    inline float PropellerRate(double longitudinal)
    {
        if(!_finite(longitudinal) || fabs(longitudinal)<0.03) return 0;
        return static_cast<float>((longitudinal<0?-1:1)*(std::min)(9.0,(std::min)(fabs(longitudinal)*0.60,0.9+fabs(longitudinal)*0.18)));
    }
    struct Outboard
    {
        float pitch,rate,phase,yaw,efficiency,boom,erect;
        Outboard():pitch(1.57079633f),rate(0),phase(0),yaw(0),efficiency(0),boom(0),erect(0) {}
        void step(float dt,double forward,float generation,bool grounded,float direction=0,float speed=0,double vertical=0,float climbLoad=0)
        {
            if(!_finite(dt) || dt<=0 || !_finite(forward) || !_finite(generation)) return;
            if(!_finite(vertical)) vertical=0;
            if(!_finite(climbLoad) || climbLoad<0) climbLoad=0;
            if(climbLoad>1) climbLoad=1;
            dt=(std::min)(dt,0.50f);
            const float drive=Smooth(static_cast<float>(fabs(forward))/16.0f);
            const float wind=Smooth(generation);
            const float targetBoom=generation>0.01f?Smooth((std::min)(1.0f,generation/0.34f)):0.0f;
            const bool deployingArm=generation>=0.34f;
            const float targetErect=generation>=0.72f?1.0f:(deployingArm?Smooth((generation-0.34f)/0.38f):0.0f);
            const bool yawUnlocked=generation>=0.72f && boom>=0.99f && erect>=0.99f;
            // Strict mechanical interlock:
            // Deploy: extend horizontal boom -> pivot mast upright -> unlock yaw.
            // Retract: center yaw to 0 -> fold mast down -> retract boom inside.
            if(generation<0.72f && fabs(yaw)>0.08f)
            {
                // Hold boom and mast while yaw returns to neutral.
            }
            else if(targetErect>erect || erect<=0.02f)
            {
                const float boomStep=dt*1.65f;
                boom+=(std::max)(-boomStep,(std::min)(boomStep,targetBoom-boom));
                boom=(std::max)(0.0f,(std::min)(1.0f,boom));
                if(boom>=0.98f || targetErect<erect)
                {
                    const float erectStep=dt*1.45f;
                    erect+=(std::max)(-erectStep,(std::min)(erectStep,targetErect-erect));
                    erect=(std::max)(0.0f,(std::min)(1.0f,erect));
                }
            }
            else
            {
                const float erectStep=dt*1.45f;
                erect+=(std::max)(-erectStep,(std::min)(erectStep,targetErect-erect));
                erect=(std::max)(0.0f,(std::min)(1.0f,erect));
            }
            const float baseTarget=1.57079633f*(1-drive);
            float flightTarget=baseTarget;
            if(!grounded && (vertical>0.1 || climbLoad>0.01f))
            {
                const float liftComponent=(std::max)(0.0f,static_cast<float>(vertical))*2.8f+climbLoad*28.0f;
                const float fwdComponent=(std::max)(1.0f,static_cast<float>(fabs(forward))*0.85f);
                const float climbPitch=atan2f(liftComponent,fwdComponent);
                flightTarget=(std::max)(baseTarget,climbPitch);
            }
            const float target=flightTarget*(1-wind);
            if(!_finite(direction) || !_finite(speed)) { direction=0;speed=0; }
            const float desiredYaw=yawUnlocked?(speed>0.01f?direction:yaw):0.0f;
            const float delta=atan2f(sinf(desiredYaw-yaw),cosf(desiredYaw-yaw));
            yaw+=(std::max)(-dt*1.55f,(std::min)(dt*1.55f,delta));
            yaw=atan2f(sinf(yaw),cosf(yaw));
            const float hover=grounded?0.0f:1.65f;
            const double climbBoost=(std::max)(0.0,vertical)*3.0+static_cast<double>(climbLoad)*32.0;
            const double totalDemand=sqrt(forward*forward+climbBoost*climbBoost);
            const bool climbActive=(!grounded && (vertical>0.5 || climbLoad>0.05f));
            const float rateCap=climbActive?14.5f:9.0f;
            const float baseThrust=(forward<-0.5 && climbBoost<2.0)?PropellerRate(forward):
                static_cast<float>((std::min)(static_cast<double>(rateCap),totalDemand*0.60));
            const float thrust=(totalDemand<0.03)?0.0f:
                ((baseThrust<0?-1.0f:1.0f)*(std::max)(2.5f,static_cast<float>(fabs(baseThrust)))+(climbActive?climbLoad*3.2f:0.0f));
            const float thrustDrive=grounded?drive:(std::max)(drive,climbLoad);
            const float pitchRate=(!grounded && (climbActive || fabs(target-pitch)>0.2f))?2.4f:1.25f;
            pitch+=(std::max)(-dt*pitchRate,(std::min)(dt*pitchRate,target-pitch));
            const float incidence=yawUnlocked?(std::max)(0.0f,cosf(direction-yaw)*cosf(pitch)):0.0f;
            efficiency=yawUnlocked?(std::min)(1.0f,(std::max)(0.0f,speed/100.0f))*incidence*incidence:0.0f;
            const float desired=(hover*(1-thrustDrive)+thrust*thrustDrive)*(1-wind)+(yawUnlocked?wind*efficiency*8.0f:0.0f);
            const float rateAccel=climbActive?9.5f:6.0f;
            rate+=(std::max)(-dt*rateAccel,(std::min)(dt*rateAccel,desired-rate));
            phase=fmodf(phase+dt*rate,6.2831853f);
        }
    };
    inline bool Supply(bool authorized,bool sameTown,bool distributionPass,float& current,float& capacity,float fraction=1.0f)
    {
        if(!authorized || !sameTown || !distributionPass) return false;
        if(!_finite(fraction) || fraction<0 || fraction>1) return false;
        current+=OUTPUT*fraction;capacity+=OUTPUT;return true;
    }
}
