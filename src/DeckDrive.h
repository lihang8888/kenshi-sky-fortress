// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "MovementControls.h"

namespace DeckDrive
{
    using MovementControls::Vector;
    const double MIN_SPEED=0.5,MAX_SPEED=8.0,MAX_DESTINATION=1000.0;
    enum Mode { STOPPED,DISTANCE,MANUAL,DESTINATION };
    inline bool Speed(double value) { return _finite(value) && value>=MIN_SPEED && value<=MAX_SPEED; }
    inline bool Number(const std::string& text,double minimum,double maximum,double& output)
    {
        const char* first=text.c_str();char* end=NULL;errno=0;
        const double value=std::strtod(first,&end);
        if(end==first || errno==ERANGE || !_finite(value)) return false;
        while(*end && std::isspace(static_cast<unsigned char>(*end))) ++end;
        if(*end || value<minimum || value>maximum) return false;
        output=value;return true;
    }
    inline bool Unit(const Vector& input,Vector& output)
    {
        if(!input.finite()) return false;
        const double n=input.dot(input); if(!_finite(n) || n<1e-12) return false;
        output=input*(1.0/std::sqrt(n)); return true;
    }
    // Constant-space intent/integration only. Native world motion is committed
    // separately by the all-passenger transaction. No AI path requests here.
    class Controller
    {
        Mode m_mode;
        Vector m_position,m_goal,m_direction;
        double m_speed,m_distance,m_travelled,m_accumulator;
    public:
        Controller():m_mode(STOPPED),m_speed(3),m_distance(0),m_travelled(0),m_accumulator(0) {}
        Mode mode() const { return m_mode; }
        bool active() const { return m_mode!=STOPPED; }
        bool continuous() const { return m_mode==MANUAL; }
        double speed() const { return m_speed; }
        double distance() const { return m_distance; }
        double travelled() const { return m_travelled; }
        const Vector& goal() const { return m_goal; }
        const Vector& direction() const { return m_direction; }
        double remaining() const { const Vector d=m_goal-m_position; return m_mode==MANUAL?0:std::sqrt(d.dot(d)); }
        void stop() { m_mode=STOPPED;m_accumulator=0; }
        bool setSpeed(double value) { if(!Speed(value)) return false; m_speed=value; return true; }
        bool start(Mode mode,const Vector& origin,const Vector& axis,const Vector& target,double speed,double distance)
        {
            if(!origin.finite() || !Speed(speed) || (mode!=DISTANCE && mode!=MANUAL && mode!=DESTINATION)) return false;
            Vector direction,goal;
            if(mode==DESTINATION)
            {
                if(!target.finite()) return false;
                goal=Vector(target.x,origin.y,target.z); const Vector d=goal-origin;
                distance=std::sqrt(d.dot(d));
                if(!_finite(distance) || distance<0.01 || distance>MAX_DESTINATION || !Unit(d,direction)) return false;
            }
            else
            {
                if(!Unit(axis,direction)) return false;
                if(mode==DISTANCE && (!_finite(distance) || distance<=0 || distance>MAX_DESTINATION)) return false;
                goal=mode==MANUAL?origin:origin+direction*distance;
            }
            if(!goal.finite()) return false;
            m_mode=mode;m_position=origin;m_goal=goal;m_direction=direction;m_speed=speed;
            m_distance=mode==MANUAL?0:distance;m_travelled=m_accumulator=0;return true;
        }
        // Compatibility for the existing finite six-direction/return controls.
        bool begin(const Vector& origin,const Vector& axis,double speed,double distance,bool spatial=true)
        { if(!spatial && fabs(axis.y)>0.0001) return false; return start(DISTANCE,origin,axis,Vector(),speed,distance); }
        bool tick(double elapsed,bool paused,Vector& next)
        {
            if(!active() || !_finite(elapsed) || elapsed<=0) return false;
            if(paused) { m_accumulator=0;return false; }
            m_accumulator+=elapsed>0.1?0.1:elapsed;
            if(m_accumulator<1.0/30.0) return false;
            const double dt=m_accumulator>0.1?0.1:m_accumulator;m_accumulator=0;
            double step=m_speed*dt;
            if(m_mode!=MANUAL && step>=remaining())
            { step=remaining();m_position=m_goal;m_mode=STOPPED; }
            else m_position=m_position+m_direction*step;
            m_travelled+=step;next=m_position;return true;
        }
    };

    inline Vector ToggleAxis(const Vector& current,MovementControls::Direction direction)
    {
        Vector out=current;
        switch(direction)
        {
        case MovementControls::FORWARD:out.z=current.z==1?0:1;break;
        case MovementControls::BACKWARD:out.z=current.z==-1?0:-1;break;
        case MovementControls::LEFT:out.x=current.x==-1?0:-1;break;
        case MovementControls::RIGHT:out.x=current.x==1?0:1;break;
        case MovementControls::UP:out.y=current.y==1?0:1;break;
        case MovementControls::DOWN:out.y=current.y==-1?0:-1;break;
        }
        return out;
    }

    // Bounded latest-wins mouse intent. At most eight dispatches/second, no
    // per-event allocation/preflight. Stop blocks held Ctrl until its release.
    class PointInput
    {
        Vector m_latest,m_last;
        bool m_pending,m_haveLast,m_blocked;
        double m_next;
    public:
        unsigned int offered,dispatched,coalesced;
        PointInput():m_pending(false),m_haveLast(false),m_blocked(false),m_next(0),offered(0),dispatched(0),coalesced(0) {}
        void clear() { m_pending=m_haveLast=m_blocked=false;m_next=0; }
        void block() { clear();m_blocked=true; }
        void release() { m_blocked=false; }
        bool blocked() const { return m_blocked; }
        bool offer(const Vector& point)
        {
            if(m_blocked || !point.finite()) return false;
            ++offered;if(m_pending) ++coalesced;m_latest=point;m_pending=true;return true;
        }
        bool take(double now,Vector& point)
        {
            if(!m_pending || m_blocked || !_finite(now) || now<m_next) return false;
            m_pending=false;
            const double dx=m_latest.x-m_last.x,dz=m_latest.z-m_last.z;
            if(m_haveLast && dx*dx+dz*dz<0.01) { ++coalesced;return false; }
            point=m_latest;m_last=m_latest;m_haveLast=true;m_next=now+0.125;++dispatched;return true;
        }
    };
}
