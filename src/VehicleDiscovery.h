// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

namespace VehicleDiscovery
{
    // Newest entry last. A physics rebuild must not evict a different ship.
    template<class Key,class Handle,unsigned int Capacity>
    void Remember(Handle (&items)[Capacity],unsigned int& size,const Handle& h)
    {
        const Key key(h);
        unsigned int i=0;
        while(i<size && !(Key(items[i])==key)) ++i;
        if(i==size)
        {
            if(size<Capacity) { items[size++]=h;return; }
            i=0;
        }
        for(;i+1<size;++i) items[i]=items[i+1];
        items[size-1]=h;
    }

    // Revisit the bounded creation list even when simulation time is frozen.
    struct RetryClock
    {
        unsigned long eventAt,passAt;
        RetryClock():eventAt(0),passAt(0) {}
        bool refresh(unsigned long now,bool full,bool changed)
        {
            if(changed) eventAt=now;
            if(!changed && !full && now-passAt<1000UL) return false;
            passAt=now;
            return true;
        }
        bool recent(unsigned long now) const { return now-eventAt<2000UL; }
    };

    inline bool RefreshFacilities(bool valid,unsigned long age,bool geometryChanged)
    {
        return !valid || age>=4000UL || (geometryChanged && age>=250UL);
    }
}
