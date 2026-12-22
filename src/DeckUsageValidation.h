// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "PointerIndex.h"

namespace DeckUsageValidation
{
    // Only remember a span we have actually checked. If an array grows in
    // place recheck the entire new extent before caching it.
    template<class Readable>
    bool array(DynamicPointerIndex& cache,const void* base,size_t count,Readable readable)
    {
        if(!base || !count || count>128) return false;
        size_t verified=0;
        const bool known=cache.find(base,&verified);
        if(known && verified>=count) return true;
        if(!readable(base,count*sizeof(void*))) return false;
        cache.insert(base,count,true);
        return true;
    }

    // A node seen under another owner needs the full native handle check.
    // Keep the cached identity only within one host/child/node epoch.
    inline bool owned(const DynamicPointerIndex& cache,const void* node,const void* owner)
    {
        size_t previous=0;
        return owner && cache.find(node,&previous) && previous==reinterpret_cast<size_t>(owner);
    }
}
