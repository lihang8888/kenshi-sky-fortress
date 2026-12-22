// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace DeckCombat
{
    // Only reject gross separation. Not a weapon reach model. Hull ramps,
    // uneven floors, actors on the same ship and untrusted data stay native.
    inline bool height(float y) { return y>=-100000.f && y<=100000.f; }
    inline bool apart(bool a,bool b,float ay,float by)
    {
        return a!=b && height(ay) && height(by) && (ay-by>96.f || by-ay>96.f);
    }
    inline int lineOfSightFallback(bool clear,bool sameWorld,float ay,float by,int rayResult)
    {
        if(!clear) return 1;
        if(sameWorld) return rayResult;
        return (!height(ay) || !height(by) || ay-by>96.f || by-ay>96.f) ? 1 : rayResult;
    }
    inline bool outside(float y,float center,float x,float h,float z)
    {
        // L1 encloses every orientation of the native OBB. Leave another
        // 32 world units for the actor's body above/below its movement origin.
        const float radius=x+h+z+32.f;
        return height(center) && height(y) && x>=0 && h>=0 && z>=0 &&
            (y-center>radius || center-y>radius);
    }

    template<class T,class Test>
    unsigned int filter(T** list,unsigned int count,Test& reject)
    {
        unsigned int out=0;
        for(unsigned int i=0;i<count;++i)
            if(!list[i] || !reject(list[i])) list[out++]=list[i];
        return out;
    }
}
