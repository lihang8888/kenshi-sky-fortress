// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <vector>
#include <cstddef>

namespace StationarySync
{
    enum Phase { IDLE, DESTROYING, CREATING, PHYSICS, NAVIGATION, COMPLETE, FAILED };
    enum Action { NONE, REQUEST_CREATE, REQUEST_NAVIGATION };

    struct Observation
    {
        bool targetValid, destroyed, created, createFailed, physicalReady;
        bool physicsQuiet, navigationBusy, paused, positionMatches;
        Observation() : targetValid(true), destroyed(false), created(false),
            createFailed(false), physicalReady(false), physicsQuiet(false),
            navigationBusy(false), paused(false), positionMatches(true) {}
    };

    // Coverage samples outside passenger destinations are diagnostic. Only
    // tolerate a small, reproducible gap after the requested zones drain.
    struct CoverageReview
    {
        std::vector<size_t> missing;
        unsigned int repeats;
        CoverageReview():repeats(0) {}
        void reset() { missing.clear();repeats=0; }
        bool sample(size_t total,const std::vector<size_t>& gaps,bool zonesIdle,
                    bool allPassengers,bool hasPassengers)
        {
            if(!zonesIdle || !allPassengers || !hasPassengers || gaps.empty() ||
               total<4 || gaps.size()>total/4)
            { reset();return false; }
            if(missing!=gaps) { missing=gaps;repeats=0; }
            return ++repeats>=3;
        }
    };

    class Flow
    {
        Phase m_phase;
        double m_elapsed, m_quiet;
        unsigned int m_frames;
        void enter(Phase phase) { m_phase = phase; m_elapsed = m_quiet = 0; m_frames = 0; }
    public:
        Flow() : m_phase(IDLE), m_elapsed(0), m_quiet(0), m_frames(0) {}
        Phase phase() const { return m_phase; }
        bool busy() const { return m_phase >= DESTROYING && m_phase <= NAVIGATION; }
        bool begin()
        {
            if (busy() || m_phase == FAILED) return false;
            enter(DESTROYING);
            return true;
        }
        void clear() { enter(IDLE); }
        void fail() { enter(FAILED); }
        Action tick(const Observation& o, double elapsed)
        {
            if (!busy()) return NONE;
            if (!o.targetValid || o.createFailed ||
                (o.created && o.physicalReady && !o.positionMatches))
            { fail(); return NONE; }
            const double dt = o.paused || elapsed < 0 ? 0 : (elapsed > 1 ? 1 : elapsed);
            m_elapsed += dt;
            ++m_frames;
            const double limit = m_phase == NAVIGATION ? 90 : 30;
            if (m_elapsed > limit) { fail(); return NONE; }
            switch (m_phase)
            {
                case DESTROYING:
                    if (o.destroyed && o.physicsQuiet)
                    {
                        if (o.created && o.physicalReady) enter(PHYSICS);
                        else { enter(CREATING); return REQUEST_CREATE; }
                    }
                    break;
                case CREATING:
                    if (o.created && o.physicalReady) enter(PHYSICS);
                    break;
                case PHYSICS:
                    if (m_frames >= 2 && o.physicalReady && o.physicsQuiet)
                    { enter(NAVIGATION); return REQUEST_NAVIGATION; }
                    break;
                case NAVIGATION:
                    if (o.navigationBusy || !o.physicsQuiet || !o.physicalReady) m_quiet = 0;
                    else m_quiet += dt;
                    // This observes queue idleness, not proof that a character can walk.
                    if (m_frames >= 4 && m_elapsed >= 1.0 && m_quiet >= 0.5) enter(COMPLETE);
                    break;
                default: break;
            }
            return NONE;
        }
    };
}
