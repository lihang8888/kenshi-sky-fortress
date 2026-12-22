// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <string>

namespace VehicleInteraction
{
    enum Focus { VEHICLE, PEOPLE, OBJECTS };
    struct RightAction
    {
        bool consume, waypoint;
        RightAction(bool c=false,bool w=false) : consume(c),waypoint(w) {}
    };
    class Session
    {
        std::string m_vehicle;
        bool m_active,m_held,m_owned;
        Focus m_focus;
    public:
        Session() : m_active(false),m_held(false),m_owned(false),m_focus(VEHICLE) {}
        bool active() const { return m_active; }
        bool driving() const { return m_active && m_focus==VEHICLE; }
        Focus focus() const { return m_focus; }
        const std::string& vehicle() const { return m_vehicle; }
        void enter(const std::string& uid,bool rightHeld=false)
        {
            if(uid.empty()) return;
            m_vehicle=uid;m_active=true;m_focus=VEHICLE;
            // Clicking UI must not acquire an already-held native gesture.
            m_held=rightHeld;
        }
        void leave() { m_active=false; } // Keep ownership through physical release.
        void reset() { m_vehicle.clear();m_active=m_held=m_owned=false;m_focus=VEHICLE; }
        void nativeSelection(Focus focus) { if(m_active) m_focus=focus; }
        void vehicleFocus() { if(m_active) m_focus=VEHICLE; }
        bool maySwitch(const std::string& uid) const { return !m_active || uid==m_vehicle; }
        RightAction right(bool held,bool pressed,bool released,bool world,bool ready)
        {
            const bool fresh=(pressed || held) && !m_held;
            if(fresh) m_owned=m_active && m_focus==VEHICLE && world;
            RightAction action(m_owned,m_owned && fresh && ready);
            // Only this press is dispatched, never a delayed click after a UI,
            // pause, preparation or selection transition.
            if(released || !held) m_owned=false;
            m_held=held;
            return action;
        }
    };
}
