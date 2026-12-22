// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "MovementControls.h"
#include <cstddef>

namespace PassengerFollow
{
    using MovementControls::Vector;
    // A short boarding hold, not a replacement for navigation. Its coordinates
    // stay relative to one immutable physical baseline across repeated edits.
    class Session
    {
        bool m_active;
        Vector m_base, m_platform;
        double m_elapsed, m_accumulator;
    public:
        Session() : m_active(false),m_elapsed(0),m_accumulator(0) {}
        bool active() const { return m_active; }
        void clear() { m_active=false; m_elapsed=m_accumulator=0; }
        bool begin(const Vector& platform, std::size_t expected, std::size_t ready)
        {
            // Never start a partial roster: omitted standing passengers would
            // continue native ground resolution while their platform moves away.
            if(m_active || !platform.finite() || !expected || ready!=expected) return false;
            m_base=m_platform=platform; m_active=true; m_elapsed=m_accumulator=0; return true;
        }
        bool move(const Vector& platform)
        { if(!m_active || !platform.finite()) return false; m_platform=platform; return true; }
        bool destination(const Vector& source,Vector& result) const
        {
            if(!m_active || !source.finite()) return false;
            const Vector p=source+(m_platform-m_base);
            if(!p.finite()) return false;
            result=p; return true;
        }
        bool matches(const Vector& actual) const
        { const Vector d=actual-m_platform; return actual.finite() && d.dot(d)<=0.25; }
        bool expired() const { return m_active && m_elapsed>90; }
        bool tick(double elapsed,bool paused)
        {
            if(!m_active || !_finite(elapsed) || elapsed<=0) return false;
            const double dt=elapsed>1?1:elapsed;
            if(!paused) m_elapsed+=dt;
            m_accumulator+=dt;
            if(m_accumulator<1.0/30.0) return false;
            // Coalesce a slow frame; never replay a burst of old corrections.
            m_accumulator=0; return true;
        }
    };
    inline bool NeedsCorrection(const Vector& actual,const Vector& destination)
    {
        const Vector delta=actual-destination;
        return actual.finite() && destination.finite() && delta.dot(delta)>0.000001;
    }
}
