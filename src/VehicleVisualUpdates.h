// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace VehicleVisualUpdates
{
    enum StairAction { Keep,Hide,Rebuild,Animate };
    struct StairState
    {
        unsigned int version;
        float progress;
        bool visible;
        StairState():version(0),progress(0),visible(false) {}
        StairAction action(bool owner,unsigned int next,float amount) const
        {
            if(!owner) return visible?Hide:Keep;
            if(!visible || version!=next) return Rebuild;
            return progress==amount?Keep:Animate;
        }
        void applied(unsigned int next,float amount)
        { version=next; progress=amount; visible=true; }
    };

    // Compare actual local transforms so origin shifts and external edits are
    // observed even when the ship has not moved in world coordinates.
    template<class Node>
    void SyncRoot(Node* target,Node* source)
    {
        const auto p=source->getPosition();
        const auto old=target->getPosition();
        if(p.x!=old.x || p.y!=old.y || p.z!=old.z) target->setPosition(p);
        const auto q=source->getOrientation();
        const auto prev=target->getOrientation();
        if(q.w!=prev.w || q.x!=prev.x || q.y!=prev.y || q.z!=prev.z) target->setOrientation(q);
    }

    inline bool AnimateCore(bool initialized,float dt,bool running,float spin)
    {
        return !initialized || (dt>0 && (running || spin>0));
    }
}
