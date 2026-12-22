// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <cstddef>

namespace NavigationScratch
{
    // Native generation may resize the published array using its own allocator.
    // Own only an initially empty slot, and release its FINAL pointer. Borrowed
    // native storage remains owned by the native queue, including after growth.
    template<class Allocator> class Scope
    {
        void*& slot;
        Allocator& allocator;
        bool owned, available;
        Scope(const Scope&);
        Scope& operator=(const Scope&);
    public:
        Scope(void*& published,int capacity,Allocator& a) : slot(published),allocator(a),owned(false),available(false)
        {
            if(capacity<=0 || capacity>1048576) return;
            if(slot) { available=true; return; }
            void* buffer=allocator.allocate(static_cast<size_t>(capacity)*sizeof(void*));
            if(!buffer) return;
            slot=buffer; owned=available=true;
        }
        ~Scope()
        {
            if(owned)
            {
                if(slot) allocator.release(slot);
                slot=NULL;
            }
        }
        bool ready() const { return available; }
        bool created() const { return owned; }
    };
}
