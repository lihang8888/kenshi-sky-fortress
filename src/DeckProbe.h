// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "IndependentDeck.h"

namespace DeckProbe
{
    using MovementControls::Vector;
    enum StageState { NOT_RUN, FAILED, PASSED };
    inline StageState State(bool attempted,bool passed) { return !attempted?NOT_RUN:(passed?PASSED:FAILED); }
    // Proven by the native path routine: input+0x81 bit 0 gates point output.
    // Kenshi's own wrapper clears it because it consumes the edge corridor.
    const size_t PATH_POINT_FLAGS_OFFSET=0x81;
    const unsigned char PATH_POINTS_ENABLED=1;
    struct Route
    {
        int start,goal,status;
        int corridorEdges,pointFlags;
        unsigned int startKey,goalKey;
        std::vector<Vector> points;
        bool valid;
        std::string failure;
        Route() : start(-1),goal(-1),status(0),corridorEdges(0),pointFlags(0),startKey(~0U),goalKey(~0U),valid(false) {}
    };
    struct Result
    {
        bool requested,staticPaths,translatedQueries,restoredQueries;
        bool staticAttempted,translationAttempted,restorationAttempted;
        bool characterAttached;
        size_t staticHits,translatedHits,oldPositionHits,restoredHits;
        Vector shift;
        std::vector<Route> before,after,restored;
        std::string phase,error;
        Result() : requested(false),staticPaths(false),translatedQueries(false),restoredQueries(false),
            staticAttempted(false),translationAttempted(false),restorationAttempted(false),characterAttached(false),
            staticHits(0),translatedHits(0),oldPositionHits(0),restoredHits(0),phase("not-requested") {}
        bool queriesComplete() const { return requested && error.empty() && staticPaths && translatedQueries && restoredQueries; }
    };
    inline Vector DisjointShift(const IndependentDeck::Mesh& mesh)
    {
        double low=DBL_MAX,high=-DBL_MAX;
        for(size_t i=0;i<mesh.polygons.size();++i)
            for(size_t j=0;j<mesh.polygons[i].vertices.size();++j)
            {
                const double x=mesh.polygons[i].vertices[j].x;
                low=(std::min)(low,x); high=(std::max)(high,x);
            }
        return Vector(low<=high?high-low+100.0:1000.0,50,0);
    }
    inline bool ValidateRoute(const Route& route,const Vector& start,const Vector& goal,double tolerance=2.0)
    {
        if(route.status!=1 || route.startKey==~0U || route.goalKey==~0U || route.points.size()<2 || route.points.size()>4096)
            return false;
        for(size_t i=0;i<route.points.size();++i) if(!route.points[i].finite()) return false;
        const Vector a=route.points.front()-start,b=route.points.back()-goal;
        return a.dot(a)<=tolerance*tolerance && b.dot(b)<=tolerance*tolerance;
    }
    inline bool TranslatedRoute(const Route& a,const Route& b,const Vector& shift,double tolerance=0.25)
    {
        // The corridor can change at equal-cost seams; endpoints must agree.
        if(!a.valid || !b.valid || a.points.size()<2 || b.points.size()<2) return false;
        const Vector first=b.points.front()-a.points.front()-shift,last=b.points.back()-a.points.back()-shift;
        return first.dot(first)<=tolerance*tolerance && last.dot(last)<=tolerance*tolerance;
    }
}
