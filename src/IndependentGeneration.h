// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <cstddef>

namespace IndependentGeneration
{
    // hkArray header only: retain all original ownership and references while a
    // synchronous generation call sees no interior carving volumes.
    struct Array { void* data; int count, capacityAndFlags; };
    inline bool Valid(const Array& array)
    {
        const int capacity=array.capacityAndFlags&0x3fffffff;
        return array.count>=0 && array.count<=65536 && capacity>=array.count &&
            capacity<=1048576 && (!capacity || array.data);
    }
    class WithoutCarvers
    {
        Array& live;
        Array saved;
        WithoutCarvers(const WithoutCarvers&);
        WithoutCarvers& operator=(const WithoutCarvers&);
    public:
        explicit WithoutCarvers(Array& a) : live(a),saved(a)
        { live.data=NULL; live.count=0; live.capacityAndFlags=static_cast<int>(0x80000000U); }
        ~WithoutCarvers() { live=saved; }
    };
    // Compact ONLY the scratch query result. Never remove shapes from PhysX.
    template<class Shape,class Owned> int KeepOwned(Shape** shapes,int count,Owned owned)
    {
        if(count<0 || count>1048576 || (count && !shapes)) return -1;
        int kept=0;
        for(int i=0;i<count;++i) if(shapes[i] && owned(shapes[i])) shapes[kept++]=shapes[i];
        return kept;
    }
    template<class Shape,class Owned> int ExcludeOwned(Shape** shapes,int count,Owned owned)
    {
        if(count<0 || count>1048576 || (count && !shapes)) return -1;
        int kept=0;
        for(int i=0;i<count;++i) if(shapes[i] && !owned(shapes[i])) shapes[kept++]=shapes[i];
        return kept;
    }
}
