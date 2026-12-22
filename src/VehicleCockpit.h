// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <cmath>
#include <float.h>
namespace VehicleCockpit
{
    const double ORBIT_RADIANS_PER_PIXEL=0.00015;
    enum { W=1,S=2,A=4,D=8,LSHIFT=16,LCTRL=32,RSHIFT=64,RCTRL=128,ALL=255 };
    struct Axes { int throttle,yaw,lift;Axes():throttle(0),yaw(0),lift(0) {} };
    // Keys held on entering, Alt, focus/menu/edit/pause transitions, emergency
    // stop or obstacle stop must be released before they can drive again.
    class Input
    {
        bool m_mode,m_capture;unsigned int m_blocked,m_last;
    public:
        Input():m_mode(false),m_capture(false),m_blocked(ALL),m_last(0) {}
        bool mode() const { return m_mode; }bool captured() const { return m_capture; }
        void mode(bool enabled,unsigned int held) { m_mode=enabled;m_capture=false;m_blocked=held;m_last=held; }
        void disarm(unsigned int held) { m_blocked|=held;m_capture=false; }
        Axes tick(unsigned int held,bool available,bool alt,bool paused)
        {
            held&=ALL;m_last=held;m_blocked&=held;Axes axes;
            const bool capture=m_mode && available && !alt;
            if(capture && !m_capture) m_blocked|=held;
            m_capture=capture;
            if(!m_capture || paused) { m_blocked|=held;return axes; }
            const unsigned int usable=held&~m_blocked;
            axes.throttle=((usable&W)?1:0)-((usable&S)?1:0);
            axes.yaw=((usable&A)?1:0)-((usable&D)?1:0);
            axes.lift=((usable&(LSHIFT|RSHIFT))?1:0)-((usable&(LCTRL|RCTRL))?1:0);return axes;
        }
        unsigned int held() const { return m_last; }
    };
    inline double OrbitDelta(double pixels,double realSeconds)
    {
        if(!_finite(pixels) || !_finite(realSeconds) || realSeconds<=0) return 0;
        const double dt=realSeconds>0.05?0.05:realSeconds;
        const double requested=-pixels*ORBIT_RADIANS_PER_PIXEL;
        const double limit=2.5*dt;
        return requested<-limit?-limit:(requested>limit?limit:requested);
    }
    inline double Pitch(double current,double delta)
    {
        if(!_finite(current) || !_finite(delta)) return 0.55;
        const double value=current+delta;return value<-0.15?-0.15:(value>1.35?1.35:value);
    }
    inline double Zoom(double distance,int wheel,double minimum,double maximum)
    {
        if(!_finite(distance) || distance<minimum) distance=minimum;
        const double change=wheel<-1200?-1200:(wheel>1200?1200:wheel);
        const double next=distance*std::exp(-change*0.001);
        return next<minimum?minimum:(next>maximum?maximum:next);
    }
}
