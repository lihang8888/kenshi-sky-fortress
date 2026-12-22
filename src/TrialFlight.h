// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "MovementControls.h"

namespace TrialFlight
{
    using MovementControls::Vector;
    // A bounded straight-line transport trial. Navigation is rebuilt at stop,
    // never on every visual step. Slow frames do not replay a catch-up burst.
    class Session
    {
        bool m_active;
        Vector m_origin,m_axis;
        double m_distance,m_speed,m_travelled,m_accumulator;
    public:
        Session() : m_active(false),m_distance(0),m_speed(0),m_travelled(0),m_accumulator(0) {}
        bool active() const { return m_active; }
        double travelled() const { return m_travelled; }
        double distance() const { return m_distance; }
        void stop() { m_active=false; m_accumulator=0; }
        bool begin(const Vector& origin,const Vector& axis,double speed,double distance,bool spatial=false)
        {
            if(m_active || !origin.finite() || !axis.finite() || !_finite(speed) || !_finite(distance) ||
                speed<=0 || speed>20 || distance<=0 || distance>(spatial?1000:50) || (!spatial && fabs(axis.y)>0.0001) || axis.dot(axis)<0.99 || axis.dot(axis)>1.01) return false;
            m_origin=origin; m_axis=axis; m_speed=speed; m_distance=distance;
            m_travelled=m_accumulator=0; m_active=true; return true;
        }
        bool tick(double elapsed,bool paused,Vector& destination)
        {
            if(!m_active || paused || !_finite(elapsed) || elapsed<=0) return false;
            m_accumulator+=elapsed>0.1?0.1:elapsed;
            if(m_accumulator<1.0/30.0) return false;
            const double dt=m_accumulator>0.1?0.1:m_accumulator;
            m_accumulator=0; m_travelled+=m_speed*dt;
            if(m_travelled>=m_distance) { m_travelled=m_distance; m_active=false; }
            destination=m_origin+m_axis*m_travelled; return true;
        }
    };
}
