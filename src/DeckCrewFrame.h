// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "DeckRigid.h"
#include "DeckLocalMotion.h"

namespace DeckCrewFrame
{
    using MovementControls::Vector;
    inline double squared(const Vector& v) { return v.dot(v); }

    struct Feet
    {
        Vector movement,person,native;
        bool same(const Feet& b) const
        {
            return DeckLocalMotion::same(movement,b.movement) && DeckLocalMotion::same(person,b.person) &&
                   DeckLocalMotion::same(native,b.native);
        }
        Feet projected(const DeckRigid::Transform& pose) const
        {
            Feet out={pose.point(movement),pose.point(person),pose.point(native)};
            return out;
        }
        Feet rounded() const
        {
            Feet out={DeckLocalMotion::rounded(movement),DeckLocalMotion::rounded(person),
                DeckLocalMotion::rounded(native*0.1)*10.0};
            return out;
        }
        bool withinError(const Feet& b,double limit) const
        {
            return squared(movement-b.movement)<=limit && squared(person-b.person)<=limit &&
                squared(native-b.native)<=limit;
        }
    };
    // Reuse the local triple only if ALL native copies still match the last
    // successful commit. Player or AI movement supersedes any cached basis.
    struct Anchor
    {
        Feet local,expected,pending,before,after;
        unsigned int voyage,step;
        bool ready,prepared,reused;
        Anchor():voyage(0),step(0),ready(false),prepared(false),reused(false) {}
        bool stage(const DeckLocalMotion::Frame& frame,const DeckRigid::Transform& delta,
            unsigned int trip,unsigned int shifts,const Feet& f,const Vector& support)
        {
            prepared=reused=false;
            if(!(squared(f.movement-support)<=0.000001 && squared(f.person-f.movement)<=16 &&
               squared(f.native-f.movement)<=16 && squared(f.movement-frame.toLocal.before)<=2500.0*2500.0)) return false;
            before=f;
            reused=ready && voyage==trip && step==shifts && f.same(expected);
            pending=reused?local:f.projected(frame.toLocal);
            after=pending.projected(frame.toWorld).rounded();
            prepared=after.withinError(f.projected(delta),0.02*0.02);
            return prepared;
        }
        void publish(unsigned int trip,unsigned int shifts)
        {
            ready=prepared;
            if(ready) { local=pending;expected=after;voyage=trip;step=shifts; }
        }
    };

    // Only the ship's rigid displacement belongs to the renderer bridge.
    // Preserve the original offset for foot placement, leaning and walking.
    inline bool project(const DeckRigid::Transform& delta,const Vector& feet,const Vector& node,
                        const Vector& currentFeet,const Vector& currentNode,Vector& out)
    {
        if(!feet.finite() || !node.finite() || !currentFeet.finite() || !currentNode.finite()) return false;
        const Vector offset=node-feet;
        if(offset.x*offset.x+offset.z*offset.z>16 || fabs(offset.y)>12 ||
            squared(currentNode-node)>1e-8 || squared(currentFeet-delta.point(feet))>0.0625) return false;
        out=currentFeet+delta.direction(offset);
        return out.finite() && squared(out-currentNode)>1e-8;
    }

    // A crew member on the same storey provides a known reachable reference.
    // Only search nearby, never jump up onto another ledge or down a storey.
    inline bool neighbour(const Vector& from,const Vector& other,int floor,int otherFloor)
    {
        const Vector d=other-from;
        return floor>=0 && floor==otherFloor && from.finite() && other.finite() &&
            d.y>=-18 && d.y<=2 && d.x*d.x+d.z*d.z<=180*180;
    }
    inline bool nearSurface(const Vector& desired,const Vector& candidate,double gap)
    {
        const Vector d=candidate-desired;
        return desired.finite() && candidate.finite() && fabs(d.y)<=gap && d.x*d.x+d.z*d.z<=1;
    }
    inline bool clearOf(const Vector& p,const Vector& other,double clearance)
    {
        const Vector d=other-p;
        return other.finite() && p.finite() && (fabs(d.y)>18 || d.x*d.x+d.z*d.z>=clearance*clearance);
    }
}
