// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <cstring>
namespace NativeTerrainAbi
{
    struct Point { float x,y,z; };
    struct Bounds { Point minimum,maximum; };
    struct Triangle { Point vertices[3]; };
    struct Report
    {
        virtual bool onEvent(unsigned int count,unsigned int* indices)=0;
        // NxUserEntityReport has no virtual destructor. Never add a slot here.
    };
    typedef bool (*Query)(const void*,const Bounds&,unsigned int,Report*);
    typedef unsigned int (*GetTriangle)(const void*,Triangle&,Triangle*,unsigned int*,unsigned int,bool,bool);
    typedef char Layout[(sizeof(Point)==12 && sizeof(Bounds)==24 && sizeof(Triangle)==36 && sizeof(Report)==sizeof(void*))?1:-1];
    enum { TRIANGLE_SLOT=0x178,REPORT_SLOT=0x180,WORLD_SPACE=1 };
    // The shipped binary uses callback-first ordering here; do not infer these
    // two slots from the order of overload declarations in a downloaded SDK.
    #include "NativeTerrainContracts.inc"
    template<unsigned int Capacity> struct Indices : Report
    {
        unsigned int values[Capacity],count;bool complete;
        Indices():count(0),complete(true) {}
        virtual bool onEvent(unsigned int size,unsigned int* input)
        {
            if(!complete) return false;
            if((size && !input) || size>Capacity-count) { complete=false;return false; }
            if(size) { std::memcpy(values+count,input,size*sizeof(unsigned int));count+=size; }
            return true;
        }
    };
}
