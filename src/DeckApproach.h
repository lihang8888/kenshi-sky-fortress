// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "DeckInteractionFrame.h"

namespace DeckApproach
{
    using MovementControls::Vector;
    struct Goals
    {
        Vector task,destination,path,native;
        // Goals has 8-byte alignment. VS100 /GL can emit MOVAPS to a hidden
        // return slot at 8 mod 16. Fill an existing object, never return it.
#ifdef _MSC_VER
        __declspec(noinline)
#endif
        void capture(const Vector& point,const void* dest,const void* route,const void* havok)
        {
            task.x=point.x;task.y=point.y;task.z=point.z;
            destination=DeckLocalMotion::load(dest);
            path=DeckLocalMotion::load(route);
            native=DeckLocalMotion::load(havok)*10.0;
        }
        bool sameMovement(const void* dest,const void* route,const void* havok) const
        {
            return DeckLocalMotion::same(destination,DeckLocalMotion::load(dest)) &&
                DeckLocalMotion::same(path,DeckLocalMotion::load(route)) &&
                DeckLocalMotion::same(native,DeckLocalMotion::load(havok)*10.0);
        }
    };
    inline bool external(const Vector& task,const Vector& ship)
    {
        const Vector delta=task-ship;
        return task.finite() && ship.finite() && delta.dot(delta)>2500.0*2500.0;
    }
    // Require independent evidence from all three navigation endpoints.
    // Compare and transform each original point; never redirect to a slot.
    template<class Key> class Plan
    {
        DeckLocalMotion::Batch<Key> batch;
        size_t previousTask,previousNode,pendingTask,pendingNode;
    public:
        Goals before,after;
        bool prepared,writeTask;
        Plan():previousTask(0),previousNode(0),pendingTask(0),pendingNode(0),prepared(false),writeTask(false) {}
        bool stage(const DeckLocalMotion::Scope<Key>& scope,const DeckLocalMotion::Frame& frame,
            const DeckRigid::Transform& delta,const Key& owner,size_t taskId,
            const DeckChildMotion::UsageNodeState* nodes,size_t count,const Goals& current)
        {
            using namespace DeckInteractionFrame;
            prepared=writeTask=false;
            if(!taskId) return false;
            const int slot=nearest(nodes,count,current.destination);
            if(slot<0 || nearest(nodes,count,current.path)!=slot || nearest(nodes,count,current.native)!=slot)
                return false;
            const int taskSlot=nearest(nodes,count,current.task);
            // Object actions may have no onboard location. Only the three mutually
            // consistent endpoints are projected then. Never synthesize a task.
            writeTask=taskSlot==slot;
            if(!nodes[slot].node || (!writeTask && (taskSlot!=UNKNOWN ||
                !external(current.task,frame.toLocal.before)))) return false;
            before=current;
            pendingTask=taskId;pendingNode=reinterpret_cast<size_t>(nodes[slot].node);
            const bool reuse=previousTask==taskId && previousNode==pendingNode;
            batch.begin(scope,frame);
            batch.add(frame,owner,pendingNode,DeckLocalMotion::GOAL,current.destination,delta.point(current.destination),reuse);
            batch.add(frame,owner,pendingNode,DeckLocalMotion::PATH_GOAL,current.path,delta.point(current.path),reuse);
            batch.add(frame,owner,pendingNode,DeckLocalMotion::NATIVE_GOAL,current.native,delta.point(current.native),reuse);
            if(writeTask) batch.add(frame,owner,pendingNode,DeckLocalMotion::TASK_POINT,current.task,delta.point(current.task),reuse);
            if(batch.bypassed) return false;
            after.destination=batch.output(0);after.path=batch.output(1);
            after.native=batch.output(2);after.task=writeTask?batch.output(3):current.task;
            prepared=true;
            return true;
        }
        void publish(const DeckLocalMotion::Frame& frame)
        {
            if(!prepared) { batch.clear();previousTask=previousNode=0;return; }
            batch.publish(frame);previousTask=pendingTask;previousNode=pendingNode;
        }
    };
}
