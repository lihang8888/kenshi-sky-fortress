// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace NativeReference
{
    enum Status { UNCOUNTED, INVALID_COUNT, RELEASED, DELETED };
    struct Result
    {
        Status status;
        unsigned int before,after;
        Result(Status s,unsigned int a,unsigned int b) : status(s),before(a),after(b) {}
    };
    // Havok's native header is one atomic word at +8: upper 16 bits are
    // allocation flags, lower 16 bits are the intrusive reference count.
    // Reproduce the CAS loop in instance::init (D09EFD..D09F36), preserving
    // allocation flags and deleting through vtable+0x18 only at the LAST ref.
    // Access supplies atomic load/CAS and the native deleting callback.
    template<class Access> Result Release(Access& object)
    {
        unsigned int previous=object.load();
        for(;;)
        {
            if(!(previous&0xFFFF0000U)) return Result(UNCOUNTED,previous,previous);
            if(!(previous&0xFFFFU)) return Result(INVALID_COUNT,previous,previous);
            const unsigned int next=(previous&0xFFFF0000U)|((previous-1)&0xFFFFU);
            const unsigned int observed=object.compareExchange(next,previous);
            if(observed!=previous) { previous=observed; continue; }
            if(!(next&0xFFFFU))
            {
                object.deleteReferenced();
                return Result(DELETED,previous,next);
            }
            return Result(RELEASED,previous,next);
        }
    }
}
