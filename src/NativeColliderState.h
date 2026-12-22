// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <cstddef>
namespace NativeColliderState
{
    struct LoadedArray
    {
        bool loaded,staticCollider,constructionPending,pointersAvailable;
        unsigned int count,capacity;
        LoadedArray() : loaded(false),staticCollider(false),constructionPending(false),
            pointersAvailable(false),count(0),capacity(0) {}
        const char* rejection(bool allowDynamic=false) const
        {
            if(!loaded) return "collider_not_loaded";
            if(!staticCollider && !allowDynamic) return "collider_not_static";
            // Native successful load deletes PhysFileParams, NULLs hull+8,
            // then sets loaded+11. Never read/write that consumed allocation.
            if(constructionPending) return "construction_parameters_not_consumed";
            if(count>64 || count>capacity || capacity>65536) return "actor_count_or_capacity_invalid";
            if(capacity && !pointersAvailable) return "actor_storage_missing";
            return NULL;
        }
    };
}
