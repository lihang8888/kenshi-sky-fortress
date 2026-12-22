// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "DeckSurface.h"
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
        double heading;
        unsigned int group;
        bool usable;
        Floor():heading(0),group(0),usable(false) {}
        bool sample(const Vector& feet,double& height) const
        {
            if(!usable || !feet.finite() || feet.dot(feet)>2500.*2500.) return false;
            const DeckRigid::Transform basis(Vector(),Vector(),heading);
            const Vector start=basis.direction(feet)+Vector(0,4,0),d(0,-1,0);
            bool inside=false;
            RayHit hit;
            if(geometry.primitive()) hit=geometry.cast(start,d,inside);
            else
            {
                DeckSurface::Detail detail;
                size_t faces=96,visits=512;
                if(!geometry.indexedCast(start,d,hit,inside,detail,faces,visits)) return false;
            }
            if(!inside || !hit.hit || !(hit.localNormal.y>.995) || !(fabs(hit.distance-4)<1.5)) return false;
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
    // A full world floor probe starts every render frame. Reuse its selection
    // only between committed substeps with no locomotion or floor transition.
    struct Contact
    {
        unsigned __int64 frame;
        size_t id;
        unsigned int generation,shift,face;
        int floor;
        Vector feet;
        double y;
        Contact():frame(0),id(0),generation(0),shift(0),face(~0U),floor(-1),y(0) {}
        bool matches(const Atlas& a,unsigned __int64 now,unsigned int before,unsigned int key,int layer,
                     const Vector& p) const
        {
            const Vector d=p-feet;
            return generation==a.generation && frame==now && shift==before && face==key && key!=~0U &&
                layer==floor && layer>=0 && layer<=3 && d.dot(d)<.02*.02;
        }
        bool agrees(double next,double real) const
        { return fabs(y-next)<.025 && fabs(next-real)<.025 && fabs(y-real)<.025; }
    };
}
