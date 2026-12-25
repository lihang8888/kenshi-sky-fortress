// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <cstddef>
#include <vector>

// A moving building keeps its handle when crossing sector boundaries.
// There may be several list entries but only one native allocation.
namespace DeckInteriorOwnership
{
    struct Location
    {
        int x,z;
        Location(int a=-1,int b=-1):x(a),z(b) {}
        bool matches(const Location& b) const { return x==b.x && z==b.z; }
    };
    struct Registration
    {
        Location home,destination;
        Registration() {}
        Registration(Location a,Location b):home(a),destination(b) {}
    };
    template<class List> struct Sector
    {
        Location at;
        List* entries;
        Sector(Location a,List* l):at(a),entries(l) {}
    };
    // Keep the handle's home when present: native unloadBuilding looks
    // there. When no such entry exists require the current destination.
    // Never create, dereference or delete an instance here.
    template<class List,class Instance>
    size_t reconcile(const std::vector<Sector<List> >& sectors,const Registration& r,
                     Instance* target,Location& kept)
    {
        if(!target) return 0;
        List* home=NULL;List* dest=NULL;
        size_t hits=0;
        for(size_t i=0;i<sectors.size();++i)
        {
            List* list=sectors[i].entries;
            if(!list || list->count>list->maxSize || (list->count && !list->stuff)) return 0;
            for(unsigned j=0;j<list->count;++j)
            {
                if(list->stuff[j]!=target) continue;
                ++hits;
                if(sectors[i].at.matches(r.home)) home=list;
                if(sectors[i].at.matches(r.destination)) dest=list;
            }
        }
        List* owner=home?home:dest;
        if(hits<2 || !owner) return 0;
        kept=home?r.home:r.destination;
        size_t removed=0;
        for(size_t i=0;i<sectors.size();++i)
        {
            List& list=*sectors[i].entries;
            bool retain=owner==&list;
            unsigned write=0;
            for(unsigned j=0;j<list.count;++j)
            {
                if(list.stuff[j]==target)
                {
                    if(!retain) { ++removed;continue; }
                    retain=false;
                }
                if(write!=j) list.stuff[write]=list.stuff[j];
                ++write;
            }
            if(write!=list.count) list.count=write;
        }
        return removed;
    }
}
