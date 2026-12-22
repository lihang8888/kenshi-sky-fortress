// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "MovementControls.h"

namespace DeckMoveIntent
{
    using MovementControls::Vector;
    class Intent
    {
        bool m_valid;
        Vector m_original, m_local;
    public:
        Intent() : m_valid(false) {}
        void clear() { m_valid=false; }
        bool valid() const { return m_valid; }
        bool record(const Vector& world,const Vector& platform)
        {
            clear(); if(!world.finite() || !platform.finite()) return false;
            m_original=world; m_local=world-platform; m_valid=m_local.finite(); return m_valid;
        }
        bool matches(const Vector& currentTaskGoal) const
        { const Vector d=currentTaskGoal-m_original; return m_valid && currentTaskGoal.finite() && d.dot(d)<=0.25; }
        bool destination(const Vector& platform,Vector& result) const
        {
            if(!m_valid || !platform.finite()) return false;
            const Vector p=platform+m_local; if(!p.finite()) return false; result=p; return true;
        }
    };
    inline bool CanResume(bool plainSinglePlayerOrder,bool originalStillCurrent,bool memberEligible,bool verifiedDeckGoal)
    { return plainSinglePlayerOrder && originalStillCurrent && memberEligible && verifiedDeckGoal; }
    inline bool NeedsTeleport(const Vector& actual,const Vector& destination)
    { const Vector d=actual-destination; return !actual.finite() || !destination.finite() || d.dot(d)>0.0001; }
    inline bool Recent(unsigned int now,unsigned int start)
    { return static_cast<unsigned int>(now-start)<=5000U; }
}
