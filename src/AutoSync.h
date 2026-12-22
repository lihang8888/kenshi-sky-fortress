// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace AutoSync
{
    class Scheduler
    {
        bool m_enabled, m_pending;
        double m_quiet;
    public:
        Scheduler() : m_enabled(true), m_pending(false), m_quiet(0) {}
        bool enabled() const { return m_enabled; }
        bool pending() const { return m_pending; }
        void cancel() { m_pending = false; m_quiet = 0; }
        void enable(bool on) { m_enabled = on; cancel(); }
        void moved() { if (m_enabled) { m_pending = true; m_quiet = 0; } }
        bool tick(double elapsed, bool paused, bool canRun)
        {
            if (!m_enabled || !m_pending || paused) return false;
            if (elapsed > 0) m_quiet += elapsed > 1 ? 1 : elapsed;
            if (m_quiet < 0.8 || !canRun) return false;
            cancel();
            return true;
        }
    };
}
