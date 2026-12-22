// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <string>

// Selection is independent of native building/character selection. The native
// adapter must retain its OLD bound platform until RELEASE/handoff completes.
namespace VehicleSelection
{
    enum Phase { EMPTY, HANDOFF, WAITING, GENERATING, READY, PARKED, FAILED };
    enum Action { NONE, RELEASE, BIND, PREPARE };
    struct Observation
    {
        std::string bound;
        bool active, workBusy, handoffBusy, syncFailed, canPrepare,available;
        Observation() : active(false),workBusy(false),handoffBusy(false),syncFailed(false),canPrepare(false),available(true) {}
    };
    class Session
    {
        std::string m_selected;
        bool m_wanted,m_issued;
        Phase m_phase;
    public:
        Session() : m_wanted(false),m_issued(false),m_phase(EMPTY) {}
        const std::string& selected() const { return m_selected; }
        bool wanted() const { return m_wanted; }
        Phase phase() const { return m_phase; }
        void clear() { m_selected.clear();m_wanted=m_issued=false;m_phase=EMPTY; }
        bool choose(const std::string& uid)
        {
            if(uid.empty()) return false;
            if(uid==m_selected && m_wanted && m_phase!=FAILED) return false;
            m_selected=uid;m_wanted=true;m_issued=false;m_phase=HANDOFF;return true;
        }
        void park() { m_wanted=m_issued=false;if(!m_selected.empty()) m_phase=HANDOFF; }
        void resume() { if(!m_selected.empty() && m_wanted) { m_issued=false;m_phase=HANDOFF; } }
        void fail() { m_phase=FAILED; }
        Action tick(const Observation& o)
        {
            if(m_selected.empty() || m_phase==FAILED) return NONE;
            if(m_wanted && !o.available) { fail();return NONE; }
            if(o.active && (!m_wanted || o.bound!=m_selected)) { m_phase=HANDOFF;return RELEASE; }
            if(o.workBusy) { m_phase=(m_issued && o.bound==m_selected)?GENERATING:HANDOFF;return NONE; }
            if(o.handoffBusy) { m_phase=HANDOFF;return NONE; }
            if(o.syncFailed) { fail();return NONE; }
            if(!m_wanted) { m_phase=PARKED;return NONE; }
            if(o.bound!=m_selected) { m_phase=WAITING;return BIND; }
            if(o.active) { m_phase=READY;return NONE; }
            // A failed or externally stopped activation must not retry forever.
            if(m_issued) { fail();return NONE; }
            m_phase=WAITING;
            if(!o.canPrepare) return NONE;
            m_issued=true;m_phase=GENERATING;return PREPARE;
        }
    };
}
