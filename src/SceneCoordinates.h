// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "DeckRigid.h"

// Ogre derived positions are renderer coordinates. Physics, Building::pos and
// the ship pivot remain in world coordinates; vectors and rotations do not
// include either origin. Conjugate the rigid transform before solving locals.
namespace SceneCoordinates
{
    inline DeckRigid::Transform RendererMotion(const DeckRigid::Transform& world,const MovementControls::Vector& origin)
    {
        if(!origin.finite()) throw std::runtime_error("scene renderer origin unavailable");
        return DeckRigid::Transform(world.before-origin,world.after-origin,world.angle);
    }
    inline bool SameOrigin(const MovementControls::Vector& a,const MovementControls::Vector& b)
    { return a.finite() && b.finite() && a.x==b.x && a.y==b.y && a.z==b.z; }
}
