// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <Windows.h>
#include <stdexcept>

// Native aim/pose/publication entrances may run independently of CharBody.
// Readers retain the original update and its exact arguments. A ship step is
// the sole writer and only TRIES, after owning the existing physics gate. It
// never waits for a reader which might itself need the ship/physics locks.
// TLS makes nested native calls safe despite the nonrecursive Windows SRW lock.
namespace NativeUpdateBarrier
{
    static SRWLOCK gate=SRWLOCK_INIT;
    static volatile LONG callbackEpoch=0;
    static __declspec(thread) unsigned int readers=0,writers=0;
    inline bool Writing() { return writers!=0; }
    class Read
    {
        bool owned;
        Read(const Read&);Read& operator=(const Read&);
    public:
        Read():owned(false)
        {
            if(writers) InterlockedIncrement(&callbackEpoch);
            else if(!readers) { AcquireSRWLockShared(&gate);owned=true; }
            ++readers;
        }
        ~Read() { --readers;if(owned) ReleaseSRWLockShared(&gate); }
    };
    class TryWrite
    {
        bool owned;LONG epoch;
        TryWrite(const TryWrite&);TryWrite& operator=(const TryWrite&);
    public:
        TryWrite():owned(false),epoch(0)
        {
            if(!readers && !writers && TryAcquireSRWLockExclusive(&gate))
            { owned=true;++writers;epoch=InterlockedCompareExchange(&callbackEpoch,0,0); }
        }
        ~TryWrite() { if(owned) { --writers;ReleaseSRWLockExclusive(&gate); } }
        bool locked() const { return owned; }
        bool clean() const { return owned && epoch==InterlockedCompareExchange(&callbackEpoch,0,0); }
        void requireClean() const
        { if(!clean()) throw std::runtime_error("native update callback reentered ship movement"); }
    };
}
