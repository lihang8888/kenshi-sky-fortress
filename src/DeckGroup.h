// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <cstddef>
#include <vector>
#include <stdexcept>
#include <algorithm>
#include <functional>
namespace DeckGroup
{
    const unsigned int MAX_PASSENGERS=32;
    // Collect into retained vectors, then deduplicate once. Avoid both a
    // quadratic per-append search and per-frame tree-node allocations.
    template<class T> void UniquePointers(std::vector<T*>& pointers)
    {
        std::sort(pointers.begin(),pointers.end(),std::less<T*>());
        pointers.erase(std::unique(pointers.begin(),pointers.end()),pointers.end());
    }
    // One shared world/physics movement, followed by validation of EVERY
    // passenger before any passenger commits. Roll back all members on error.
    template<class World,class Member> void Apply(World& world,const std::vector<Member*>& members)
    {
        try
        {
            world.translate();
            for(size_t i=0;i<members.size();++i) members[i]->validate();
            for(size_t i=0;i<members.size();++i) members[i]->commit();
            world.commit();
        }
        catch(...)
        {
            bool restored=true;
            try { world.restore(); } catch(...) { restored=false; }
            for(size_t i=members.size();i>0;--i)
                try { members[i-1]->restore(); } catch(...) { restored=false; }
            if(!restored) throw std::runtime_error("group step rollback incomplete");
            throw;
        }
    }
}
