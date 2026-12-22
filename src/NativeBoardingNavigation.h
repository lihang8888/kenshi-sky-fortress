// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "NavigationFrame.h"
#include "NativeDeckProbe.h"
namespace NativeBoardingNavigation
{
    #include "NativeBoardingContracts.inc"
    static bool ready=false;
    inline bool Install(intptr_t base,bool (*matches)(intptr_t,size_t,unsigned int),void (*log)(const std::string&))
    {
        ready=false;
        if(offsetof(NavMesh,world)!=0x88 || offsetof(NavMesh,worldShift)!=0x1D8 ||
            offsetof(NavMesh,changeMutex)!=0x200 || offsetof(NavMesh,edgeFilter)!=0x288)
        { log("VEHICLE_BOARDING_API_DISABLED declaration offset mismatch");return false; }
        for(unsigned int i=0;i<sizeof(contracts)/sizeof(contracts[0]);++i)
            if(!matches(base+contracts[i].rva,contracts[i].length,contracts[i].hash))
            { log("VEHICLE_BOARDING_API_DISABLED native read/shift/filter contract mismatch");return false; }
        ready=true;log("VEHICLE_BOARDING_API_READY publicWorldShift=1 tryReadChangeMutex=1 nativeRelease=1 nativeEdgeFilter=1 bidirectional=1");return true;
    }
    inline NavigationFrame::Frame Capture(NavMesh* nav)
    {
        NavigationFrame::Frame frame;if(!nav || !nav->world || !nav->worldShift || !nav->edgeFilter) return frame;
        frame.world=nav->world;frame.shiftSource=nav->worldShift;frame.filter=nav->edgeFilter;
        frame.shift=NativeDeckProbe::Value(*reinterpret_cast<const TransientSeeds::Point4*>(nav->worldShift));return frame;
    }
    // Called only inside the outer changeMutex read scope and after native key
    // validation. getHandle treats section userData <= 0xFFFF as exterior; read
    // that proof directly so a nested try-lock failure cannot look like ground.
    inline unsigned int SectionUID(NavMesh* nav,unsigned int key)
    {
        if(!nav || !nav->world || key==~0U) return ~0U;
        void* collection=NativeDeckProbe::At<void*>(nav->world,0x20);
        const unsigned int section=key>>22;
        const int count=NativeDeckProbe::At<int>(collection,0x28);
        if(count<0 || section>=static_cast<unsigned int>(count)) return ~0U;
        void* array=NativeDeckProbe::At<void*>(collection,0x20);
        void* instance=NativeDeckProbe::At<void*>(array,section*0x30);
        return instance?NativeDeckProbe::At<unsigned int>(instance,0x1A0):~0U;
    }
}
