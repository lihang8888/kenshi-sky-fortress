// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <string>
namespace NativeRigidApi
{
    static bool ready=false;
    static bool sceneCoordinatesReady=false;
    inline bool Install(intptr_t base,bool (*matches)(intptr_t,size_t,unsigned int),void (*log)(const std::string&))
    {
        if(!matches(base+0xD0E6B0,0xB,0x80616042U)) { log("DECK_RIGID_DISABLED signature: collectionTransform");return false; }
        if(!matches(base+0xD0E050,0x105,0xFCB790D7U)) { log("DECK_RIGID_DISABLED signature: collectionTransformBody");return false; }
        if(!matches(base+0xD092B0,0x2E,0x27943840U)) { log("DECK_RIGID_DISABLED signature: instanceBounds");return false; }
        if(!matches(base+0xC819B0,0x260,0x56972F88U)) { log("DECK_RIGID_DISABLED signature: broadphaseUpdate");return false; }
        if(!matches(base+0x4CC71D,0x12,0x6604AE12U)) { log("DECK_RIGID_DISABLED signature: actorOrientationGetterCall");return false; }
        if(!matches(base+0x1A9E60,0x50,0x7E46822EU)) { log("DECK_RIGID_DISABLED signature: actorOrientationSetterContext");return false; }
        if(!matches(base+0xFA0BD0,0xC3,0xB9029FABU)) { log("DECK_RIGID_DISABLED signature: rigidBoundsMath");return false; }
        ready=true;log("DECK_RIGID_READY: native loaded transform chain checked; actual nav rotation and actor pose roundtrip still required per deck");return true;
    }
}
