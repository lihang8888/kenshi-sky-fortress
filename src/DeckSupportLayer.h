// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "DeckSurface.h"
#include "DeckRigid.h"
#include <map>

namespace DeckSupportLayer
{
    using MovementControls::Vector;
    using DeckSurface::RayHit;
    // Positions and planes are local. Never retain the SDK's NxRaycastHit,
    // its shape pointer, or the object referenced by its user data.
    struct Floor
    {
        DeckSurface::Surface geometry;
        // Captured once per shape generation. The native shape has to stay
        // rigidly attached to this same ship-local basis throughout a step.
        Vector center;
        DeckRigid::Matrix axes;
        double heading;
        unsigned int group;
        bool usable;
        Floor():heading(0),group(0),usable(false) {}
        bool poseMatches(const Vector& localCenter,const DeckRigid::Matrix& localAxes) const
        {
            const Vector d=localCenter-center;
            if(!usable || !(d.dot(d)<.05*.05) || !localAxes.valid()) return false;
            double error=0;
            for(int k=0;k<9;++k)
            {
                const double e=localAxes.value[k]-axes.value[k];error+=e*e;
            }
            return error<1e-6;
        }
        bool sample(const Vector& feet,double& height) const
        {
            if(!usable || (geometry.kind!=DeckSurface::Surface::BOX && geometry.kind!=DeckSurface::Surface::MESH &&
               geometry.kind!=DeckSurface::Surface::HULL) || !feet.finite() || feet.dot(feet)>2500.*2500.) return false;
            const DeckRigid::Transform basis(Vector(),Vector(),heading);
            const Vector start=basis.direction(feet)+Vector(0,14,0),d(0,-1,0);
            bool inside=false;
            RayHit hit;
            if(geometry.primitive()) hit=geometry.cast(start,d,inside);
            else
            {
                DeckSurface::Detail detail;
                size_t faces=96,visits=512;
                if(!geometry.indexedCast(start,d,hit,inside,detail,faces,visits)) return false;
            }
            if(!inside || !hit.hit || !(hit.localNormal.y>=.70) || !(fabs(hit.distance-14)<=12.0)) return false;
            height=start.y-hit.distance;
            return _finite(height)!=0;
        }
    };
    struct Atlas
    {
        enum { MAX_FLOORS=96,MAX_FACES=32768 };
        std::map<size_t,Floor> floors;
        unsigned int remaining,generation,voyage;
        Atlas():remaining(MAX_FACES),generation(1),voyage(0) {}
        void reset(unsigned int trip)
        {
            floors.clear();remaining=MAX_FACES;voyage=trip;
            if(!++generation) ++generation;
        }
        Floor* find(size_t id)
        {
            std::map<size_t,Floor>::iterator it=floors.find(id);
            return it!=floors.end()?&it->second:NULL;
        }
    };
    // The navmesh and collision mesh need to describe the same surface.
    // They need not have the same vertical offset relative to the animation.
    inline bool navigable(const Vector& top,const Vector& nav)
    {
        const Vector d=nav-top;
        return top.finite() && nav.finite() && d.x*d.x+d.z*d.z<=36.0 && fabs(d.y)<=6.0;
    }

    struct Contact
    {
        size_t id;
        unsigned int generation,shift,face;
        int floor;
        Vector feet;
        double y;
        Contact():id(0),generation(0),shift(0),face(~0U),floor(-1),y(0) {}
        bool current(const Atlas& a,unsigned int before,unsigned int key,int layer) const
        {
            return generation==a.generation && shift==before && face==key && key!=~0U &&
                layer==floor && layer>=0 && layer<=3;
        }
        bool unchanged(const Vector& p) const
        {
            const Vector d=p-feet;
            return d.dot(d)<.02*.02;
        }
        bool agrees(double next,double real) const
        { return fabs(y-next)<.025 && fabs(next-real)<.025 && fabs(y-real)<.025; }
    };

    // Only independent scene comparisons earn direct checks. A recovered
    // miss cannot renew trust. Stage this with the contact until group commit.
    struct Audit
    {
        unsigned __int64 frame;
        unsigned int matches,uses;
        Audit():frame(0),matches(0),uses(0) {}
        bool due() const { return matches<2 || uses>=7; }
        void observe(unsigned __int64 now)
        {
            if(now!=frame && matches<2) ++matches;
            frame=now;uses=0;
        }
    };
}
