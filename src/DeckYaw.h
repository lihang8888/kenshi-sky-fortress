// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "MovementControls.h"
#include <algorithm>
#include <cmath>
namespace DeckYaw
{
    const double MAX_HOVER_RATE=0.45;
    const double ACCEL=0.80;
    const double SPEED_SCALE=24.0;
    inline double EffectiveAccel(double radius)
    {
        if(!_finite(radius) || radius<=120.0) return ACCEL;
        return (std::max)(0.045,ACCEL*std::pow(120.0/radius,1.6));
    }
    inline double MaxRate(double speed,double radius=0.0)
    {
        if(!_finite(speed) || speed<0) return 0;
        double base=MAX_HOVER_RATE;
        if(_finite(radius) && radius>120.0)
            base=(std::max)(0.12,MAX_HOVER_RATE*std::pow(120.0/radius,0.65));
        return base/(1.0+fabs(speed)/SPEED_SCALE);
    }
    class Controller
    {
        int m_input;double m_rate;
    public:
        Controller():m_input(0),m_rate(0) {}
        bool active() const { return m_input!=0 || fabs(m_rate)>1e-8; }
        int input() const { return m_input; }
        double rate() const { return m_rate; }
        void steer(int input) { m_input=input<0?-1:(input>0?1:0); }
        void brake() { m_input=0; }
        void stop() { m_input=0;m_rate=0; }
        double tick(double dt,double speed,double radius,double translation)
        {
            if(!_finite(dt) || dt<=0 || !_finite(speed) || !_finite(radius) || radius<0 || !_finite(translation) || translation<0) return 0;
            dt=(std::min)(dt,1.0/30.0);
            // Smooth hover turns; megastructures (>120u) spool up and coast down gradually with heavy rotational inertia.
            const double target=m_input*MaxRate(speed,radius);
            const double change=EffectiveAccel(radius)*dt;
            m_rate+=(std::max)(-change,(std::min)(change,target-m_rate));
            const double room=(std::max)(0.0,0.8-translation);
            const double limit=radius>1e-6?(std::min)(0.02,room/radius):0.02;
            const double angle=(std::max)(-limit,(std::min)(limit,m_rate*dt));
            m_rate=angle/dt;
            if(!m_input && fabs(m_rate)<1e-8) m_rate=0;
            return angle;
        }
        double tickToward(double angleError,double dt,double speed,double radius,double translation)
        {
            if(!_finite(angleError) || !_finite(dt) || dt<=0 || !_finite(speed) || speed<0 || !_finite(radius) || radius<0 || !_finite(translation) || translation<0) return 0;
            dt=(std::min)(dt,1.0/30.0);
            m_input=0;
            if(fabs(angleError)<0.008 && fabs(m_rate)<0.02) { m_rate=0;return 0; }
            const double cap=MaxRate(speed,radius);
            const double effAccel=EffectiveAccel(radius);
            const double mag=fabs(angleError);
            const double brakeRate=std::sqrt(1.6*effAccel*mag);
            const double desiredMag=(std::min)(cap,(std::min)(mag*2.2,brakeRate));
            const double target=(angleError<0?-desiredMag:desiredMag);
            const double change=effAccel*dt;
            m_rate+=(std::max)(-change,(std::min)(change,target-m_rate));
            const double room=(std::max)(0.0,0.8-translation);
            const double limit=radius>1e-6?(std::min)(0.02,room/radius):0.02;
            double angle=(std::max)(-limit,(std::min)(limit,m_rate*dt));
            if(angleError>0 && angle>angleError) angle=angleError;
            else if(angleError<0 && angle<angleError) angle=angleError;
            m_rate=angle/dt;
            return angle;
        }
    };
}
