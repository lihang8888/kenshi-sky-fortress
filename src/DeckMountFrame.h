// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "DeckLocalMotion.h"

namespace DeckMountFrame
{
    using MovementControls::Vector;

    // The parent building may still move by incremental single-precision
    // updates. Follow its actual rounded position, not an ideal ship pivot.
    struct Anchor
    {
        Vector local,expected,parent;
        double heading;
        unsigned int voyage;
        bool valid;
        Anchor():heading(0),voyage(0),valid(false) {}
        bool project(const Anchor& committed,const DeckLocalMotion::Frame& frame,
            unsigned int currentVoyage,const Vector& oldParent,const Vector& newParent,
            const Vector& observed,const Vector& ordinary)
        {
            using namespace DeckLocalMotion;
            valid=false;
            const Vector offset=observed-oldParent;
            if(!offset.finite() || offset.dot(offset)>2500.0*2500.0) return false;
            const bool reuse=committed.valid && committed.voyage==currentVoyage &&
                same(committed.expected,observed) && same(committed.parent,oldParent) &&
                fabs(committed.heading+frame.toLocal.angle)<1e-6;
            local=reuse?committed.local:frame.toLocal.direction(offset);
            parent=rounded(newParent);
            const Vector projected=parent+frame.toWorld.direction(local);
            const Vector diff=projected-ordinary;
            if(!diff.finite() || diff.dot(diff)>0.02*0.02) return false;
            expected=rounded(projected);
            heading=frame.toWorld.angle;
            voyage=currentVoyage;
            valid=true;
            return true;
        }
    };

    inline bool rendererPoint(const Vector& world,const Vector& origin,Vector& out)
    {
        if(!world.finite() || !origin.finite()) return false;
        out=DeckLocalMotion::rounded(world-origin);
        return out.finite();
    }
}
