// SPDX-License-Identifier: GPL-3.0-or-later
#include "VehicleVisualUpdates.h"
#include <cstdio>
using namespace VehicleVisualUpdates;
struct Pose { float x,y,z,w; };
struct Node
{
    Pose pos,rot;
    int positions,rotations;
    Pose getPosition()const{return pos;}
    Pose getOrientation()const{return rot;}
    void setPosition(Pose p){pos=p;++positions;}
    void setOrientation(Pose p){rot=p;++rotations;}
};
int main()
{
    StairState ships[32];
    unsigned int rebuild=0,animate=0,hide=0;
    for(int frame=0;frame<6000;++frame)
    {
        const int owner=frame<3000?3:(frame<5000?29:-1);
        const unsigned int version=frame<4000?1:2;
        const float progress=frame<100?frame*0.01f:(frame>=4900 && frame<5000?(5000-frame)*0.01f:1);
        for(int i=0;i<32;++i)
        {
            StairState& s=ships[i];
            const StairAction op=s.action(i==owner,version,progress);
            if(op==Rebuild || op==Animate)
            {
                if(op==Rebuild) ++rebuild;else ++animate;
                s.applied(version,progress);
            }
            if(op==Hide) {++hide;s=StairState();}
            if(s.visible!=(i==owner) || (s.visible && (s.progress!=progress || s.version!=version))) return 1;
        }
    }
    if(rebuild!=3 || hide!=2 || animate!=199) return 2;
    Node src={},dst={};
    src.rot.w=1;
    for(int i=0;i<6000;++i)
    {
        if(i==101) src.pos.y+=0.00001f;
        if(i==500) dst.pos.x=22;
        if(i==600) dst.rot.z=1;
        if(i>=1000) { src.pos.x+=1; src.rot.y+=0.000001f; }
        SyncRoot(&dst,&src);
        if(dst.pos.x!=src.pos.x || dst.pos.y!=src.pos.y || dst.rot.y!=src.rot.y || dst.rot.z!=src.rot.z) return 3;
    }
    if(dst.positions!=5002 || dst.rotations!=5002) return 4;
    if(!AnimateCore(false,0,false,0) || AnimateCore(true,1,false,0) ||
       AnimateCore(true,0,true,1) || !AnimateCore(true,1,true,0) ||
       !AnimateCore(true,1,false,.001f)) return 5;
    std::puts("PASS visual updates: 32 ships, deploy/retract, handoff, rebuild, 6000 root poses, external edits, idle and coast");
    return 0;
}
