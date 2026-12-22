// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <Windows.h>
#include "MovementControls.h"

namespace NavigationFrame
{
    using MovementControls::Vector;
    // Matches the actual getClosestPoint try-read block. Bounded acquisition:
    // never wait for a writer on the main thread. Release uses the game's own
    // function so its waiting readers/writers and semaphore handles are honored.
    inline bool TryRead(volatile LONG* state)
    {
        if(!state) return false;
        LONG old=InterlockedCompareExchange(state,0,0);
        for(unsigned int i=0;i<32;++i)
        {
            if((static_cast<unsigned int>(old)&0x80400000U) || (old&0x7FF)==0x7FF) return false;
            const LONG next=(old&~0x7FF)|((old+1)&0x7FF);
            const LONG actual=InterlockedCompareExchange(state,next,old);
            if(actual==old) return true;
            old=actual;
        }
        return false;
    }
    class Read
    {
        void* mutex;void (*release)(void*);bool owned;
        Read(const Read&);Read& operator=(const Read&);
    public:
        Read(void* m,void (*end)(void*)):mutex(m),release(end),owned(end && TryRead(static_cast<volatile LONG*>(m))) {}
        ~Read() { if(owned) release(mutex); }
        bool locked() const { return owned; }
    };
    struct Frame
    {
        const void* world;const void* shiftSource;const void* filter;Vector shift;
        Frame():world(NULL),shiftSource(NULL),filter(NULL) {}
        bool valid() const { return world && shiftSource && filter && shift.finite(); }
        bool same(const Frame& other) const
        { return valid() && other.valid() && world==other.world && shiftSource==other.shiftSource && filter==other.filter &&
            shift.x==other.shift.x && shift.y==other.shift.y && shift.z==other.shift.z; }
        Vector native(const Vector& worldPoint) const
        {
            // Native query rounds to float before/after adding its float shift.
            return Vector(static_cast<float>(static_cast<float>(worldPoint.x*0.1)+static_cast<float>(shift.x)),
                static_cast<float>(static_cast<float>(worldPoint.y*0.1)+static_cast<float>(shift.y)),
                static_cast<float>(static_cast<float>(worldPoint.z*0.1)+static_cast<float>(shift.z)));
        }
        Vector worldPoint(const Vector& nativePoint) const
        { return Vector(static_cast<float>(nativePoint.x-shift.x)*10.0,static_cast<float>(nativePoint.y-shift.y)*10.0,
            static_cast<float>(nativePoint.z-shift.z)*10.0); }
    };
}
