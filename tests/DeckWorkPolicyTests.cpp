// SPDX-License-Identifier: GPL-3.0-or-later
#include "DeckWorkPolicy.h"
#include "DeckCharacterPolicy.h"
#include "DeckRigid.h"
#include <iostream>
#include <limits>
using namespace DeckWork;
static void check(bool cond,const char* reason)
{
    if(!cond) { std::cerr<<"FAIL DeckWork "<<reason<<std::endl;std::exit(1); }
}
struct CountPeers
{
    int calls;
    bool blocked;
    CountPeers():calls(0),blocked(false) {}
    bool operator()() { ++calls;return blocked; }
};
int main()
{
    {
        MovementStallWatchdog stall;
        CountPeers peers;
        const Vector pos(1,2,3);
        for(int i=0;i<600;++i)
            check(!stall.tickWithPeers(false,pos,500,.1,peers,false),"idle member");
        for(int i=0;i<600;++i)
            check(!stall.tickWithPeers(true,Vector(i*2,2,3),500,.1,peers,false),"moving member");
        check(peers.calls==0,"idle or moving crew should not scan peers");
        stall.reset();
        peers.blocked=true;
        for(int i=0;i<6;++i)
            check(!stall.tickWithPeers(true,pos,500,.1,peers,true),"early vertical check");
        check(peers.calls==0 && stall.tickWithPeers(true,pos,500,.1,peers,true) && peers.calls==1,
            "vertical stuck threshold");
        for(int i=0;i<12;++i)
            check(!stall.tickWithPeers(true,pos,500,.1,peers,true),"cooldown");
        check(peers.calls==1,"cooldown skips scans");
        std::cout<<"PASS lazy peer checks: 1200 idle/moving samples, vertical threshold and cooldown"<<std::endl;
    }
    {
        ConstructionWatch site;
        check(!site.tick(false) && site.tick(false),"quiet construction site");
        site.sent();
        for(int i=0;i<7;++i) check(!site.tick(false),"no rapid reselection");
        check(site.tick(false) && !site.tick(true) && !site.tick(false),"claim resets the timer");
        Crew worker;
        worker.assigned=worker.enabled=true;
        check(reviewBuilder(worker,true,false,false),"idle builder");
        worker.action=worker.goal=true;
        check(!reviewBuilder(worker,true,false,false) && reviewBuilder(worker,true,false,true),"only chair rest");
        check(!reviewBuilder(worker,false,false,true) && !reviewBuilder(worker,true,true,true),"job and combat");
        worker.ordered=true;check(!reviewBuilder(worker,true,false,true),"manual order");
        worker.ordered=false;worker.moving=true;check(!reviewBuilder(worker,true,false,true),"moving");
        worker.moving=false;worker.protectedState=true;check(!reviewBuilder(worker,true,false,true),"protected");
        worker.protectedState=false;worker.choosing=true;check(!reviewBuilder(worker,true,false,true),"choosing");
        worker.choosing=false;worker.planning=true;check(!reviewBuilder(worker,true,false,true),"already planning");
        worker.planning=false;worker.enabled=false;check(!reviewBuilder(worker,true,false,true),"jobs off");
    }
    {
        std::vector<int> parts(4,0);parts[2]=1;parts[3]=-1;
        const unsigned int face=7U<<22;
        check(workFaces(parts,7,face,face+1),"private work station");
        check(!workFaces(parts,7,face,face+2) && !workFaces(parts,7,face+3,face+3),"separate or unknown island");
        check(!workFaces(parts,7,face,face+4) && !workFaces(parts,7,face,~0U),"invalid station");
        check(!workFaces(parts,7,0,face) && !workFaces(parts,7,face,0) && !workFaces(parts,8,face,face),"foreign section");
        check(!workFaces(std::vector<int>(),7,face,face) && !workFaces(parts,1023,0xFFC00000U,0xFFC00001U),"no topology");
        const Vector station(-80819.4,1929.34,-36868.1);
        check(stationHit(station,station+Vector(6,-.14,2)),"near work surface");
        check(!stationHit(station,station+Vector(0,-50,0)) && !stationHit(station,station+Vector(10,0,10)) &&
            !stationHit(station,Vector(0,std::numeric_limits<double>::quiet_NaN(),0)),"wrong floor, distance or NaN");
        typedef std::pair<unsigned int,unsigned int> Key;
        const Key stove(207,1),other(207,2),water(1008,2);
        Assignments<Key> jobs;
        jobs.pick(water);
        check(!jobs.related(water,false,stove),"no automatic station");
        jobs.stations.push_back(stove);
        check(jobs.related(stove,false,other) && !jobs.related(other,false,stove),"exact station identity");
        check(jobs.related(water,false,other) && !jobs.related(water,true,other) &&
            jobs.related(water,true,stove),"selection and execution scopes");
        jobs.mixed=true;
        check(jobs.related(stove,false,other) && !jobs.related(other,false,stove),"mixed exact ship station");
        check(!jobs.related(water,false,other) && jobs.related(water,false,stove) &&
            !jobs.related(water,true,other) && jobs.related(water,true,stove),"mixed supply needs ship goal");
        jobs.mixed=false;
        for(unsigned int n=0;n<24;++n) { jobs.pick(water);jobs.pick(Key(n,1)); }
        check(jobs.picks==8 && jobs.related(Key(6,1),false,other) && !jobs.related(Key(7,1),false,other),"selection bound");
        Assignments<Key> later;later.stations.push_back(stove);
        check(!later.related(water,false,stove),"selections expire after chooseGoal");
    }
    Cycle tick;
    for(int i=0;i<700;++i) check(tick.tick(i==0,false,true,true,.1)==WAIT,"paused");
    for(int i=0;i<30;++i) check(tick.tick(false,false,false,false,.25)==WAIT,"busy");
    for(int phase=0;phase<3;++phase)
    {
        const bool moving=phase==1;
        int reviews=0,observations=0;
        for(int i=0;i<500;++i)
        {
            Step s=tick.tick(false,moving,false,true,.25);
            if(s==REVIEW) { ++reviews;check(i==3,"delay"); }
            if(s==OBSERVE) { ++observations;check(i==19,"observation"); }
        }
        check(reviews==1 && observations==1 && static_cast<int>(tick.cause)==phase,"bounded transition");
    }
    tick.cancel();
    check(tick.tick(false,false,false,true,999)==WAIT && tick.cause==ATTACH,"retract or reload");
    check(tick.tick(false,true,false,true,.25)==WAIT && tick.cause==START,"restart on motion");
    check(tick.tick(true,true,false,true,.25)==WAIT && tick.cause==ATTACH,"replace surface");
    check(tick.tick(false,true,false,true,std::numeric_limits<double>::quiet_NaN())==WAIT,"bad time");
    for(int i=0;i<512;++i)
    {
        Crew c;
        c.enabled=(i&1)!=0;c.assigned=(i&2)!=0;c.ordered=(i&4)!=0;c.moving=(i&8)!=0;
        c.action=(i&16)!=0;c.choosing=(i&32)!=0;c.goal=(i&64)!=0;c.planning=(i&128)!=0;c.protectedState=(i&256)!=0;
        check(c.decide()==(i==3?PLAN:(i==67 || i==131 || i==195)?SCHEDULE:SKIP),"job eligibility");
    }
    const Vector goal(-30939.1,602.836,-42134),ship(-30903.6,492,-41917.6);
    Miss miss;miss.record(goal,1,52,0xffffff80UL);
    check(miss.known(goal,1,52,1),"wrapped tick");
    check(!miss.known(goal,1,52,222) && !miss.known(goal,1,53,1) && !miss.known(goal,2,52,1),"invalidate");
    check(!miss.known(goal+Vector(0,.01,0),1,52,1),"exact goal only");
    miss.clear();check(!miss.known(goal,1,52,1),"review clears");
    const Vector point=goal-ship;
    DeckCharacterPolicy::FailedGoalCache cache;cache.recordFailure(point,1,3000);
    for(int i=0;i<4096;++i)
    {
        const double a=.003*i;
        const Vector pos=ship+Vector(1000+i,70,-50);
        const DeckRigid::Transform pose(Vector(),pos,a);
        const Vector now=local(pose.point(point),pos,sin(a),cos(a));
        check((now-point).dot(now-point)<1e-14 && cache.isRecentFailure(now,1,3100,1200),"same station");
        check(!cache.isRecentFailure(local(goal,pos,sin(a),cos(a)),1,3100,1200),"old world cell");
    }
    IdleWatchdog idle;
    for(int i=0;i<15;++i) check(!idle.tick(true,false,0.5),"idle < 8s should not trigger");
    check(idle.tick(true,false,0.5),"idle >= 8s should trigger");
    for(int i=0;i<59;++i) check(!idle.tick(true,false,0.5),"30s cooldown suppresses repeat normal idle trigger");
    check(idle.tick(true,true,0.5),"triggers once 30s cooldown expires while remaining eligible");
    for(int i=0;i<19;++i) check(!idle.tick(true,true,0.5),"10s failure cooldown suppresses repeat trigger");
    check(idle.tick(true,true,0.5),"10s failure cooldown expires");
    for(int i=0;i<20;++i) check(!idle.tick(false,false,0.5),"ineligible resets idle timer and drains 10s cooldown");
    for(int i=0;i<3;++i) check(!idle.tick(true,true,0.5),"after reset hasFailures waits < 2s");
    check(idle.tick(true,true,0.5),"after reset hasFailures triggers at 2s");

    MovementStallWatchdog stall;
    const Vector corner(-302.68,16.0,-597.0);
    for(int i=0;i<3;++i) check(!stall.tick(true,corner,400.0,0.5),"stall anchor + < 1.5s");
    check(stall.tick(true,corner,400.0,0.5),"stall >= 1.5s triggers");
    for(int i=0;i<9;++i) check(!stall.tick(true,corner,400.0,0.5),"stall 5s cooldown active");
    check(stall.tick(true,corner,400.0,0.5),"stall re-triggers after 5s cooldown");
    stall.retrySoon(0.35);
    check(!stall.tick(true,corner,400.0,0.25),"retrySoon waits 0.35s before retrying");
    check(stall.tick(true,corner,400.0,0.25),"retrySoon triggers on next 0.25s step");
    check(!stall.tick(true,corner+Vector(2.0,0.0,0.0),400.0,0.5),"progress >= 1.5m resets stall");
    check(!stall.tick(true,corner+Vector(2.0,0.0,0.0),16.0,10.0),"near destination (dist=4) does not stall");
    check(!stall.tick(true,corner+Vector(2.0,0.0,0.0),100.0,10.0),"workstation range (dist=10 <= 12) does not stall");

    // Vertical-transition (stair) watchdog uses tighter stall/cooldown (0.75s/2.0s solo, 0.55s/1.5s peerBlocked).
    {
        MovementStallWatchdog stairStall;
        check(!stairStall.tick(true,corner,400.0,0.5,false,true),"stair solo anchor");
        check(!stairStall.tick(true,corner,400.0,0.5,false,true),"stair solo < 0.75s");
        check(stairStall.tick(true,corner,400.0,0.3,false,true),"stair solo triggers at >= 0.75s");
        for(int i=0;i<3;++i) check(!stairStall.tick(true,corner,400.0,0.5,false,true),"stair solo 2.0s cooldown");
        check(stairStall.tick(true,corner,400.0,0.6,false,true),"stair solo re-triggers after 2.0s");

        MovementStallWatchdog stairPeerStall;
        check(!stairPeerStall.tick(true,corner,400.0,0.3,true,true),"stair peer anchor");
        check(!stairPeerStall.tick(true,corner,400.0,0.3,true,true),"stair peer < 0.55s");
        check(stairPeerStall.tick(true,corner,400.0,0.3,true,true),"stair peer triggers at >= 0.55s");
        for(int i=0;i<2;++i) check(!stairPeerStall.tick(true,corner,400.0,0.5,true,true),"stair peer 1.5s cooldown");
        check(stairPeerStall.tick(true,corner,400.0,0.6,true,true),"stair peer re-triggers after 1.5s");
    }

    // Stationhouse stair-lip regression: skip shallow 3.1u landing lip (face 720, dY=-1.56) in favor of deeper stair ramp (face 721, dY=-4.63).
    {
        std::vector<Vector> edges;
        std::vector<unsigned int> faces;
        edges.push_back(Vector(0.0,112.632,0.0)); faces.push_back(904U);
        edges.push_back(Vector(3.1,111.067,0.0)); faces.push_back(720U); // shallow lip dY=-1.565, dist=3.1 < 4
        edges.push_back(Vector(9.0,108.000,0.0)); faces.push_back(721U); // deeper stair ramp dY=-4.632, dist=9.0
        std::vector<Vector> peers;
        CorridorTarget out[4];
        const int count=SelectCorridorUnstuckTargets(
            Vector(0.0,112.632,0.0),Vector(40.0,16.0,0.0),904U,edges,faces,0,peers,out,4);
        check(count>=2 && out[0].expectedFace==721U,"skips shallow lip 720 and prioritizes deep stair ramp 721");

        // Fallback to shallow lip 720 when peers block deeper ramp 721 or no deeper ramp exists.
        peers.push_back(Vector(6.5,109.5,0.0));
        peers.push_back(Vector(9.0,108.0,0.0));
        const int fbCount=SelectCorridorUnstuckTargets(
            Vector(0.0,112.632,0.0),Vector(40.0,16.0,0.0),904U,edges,faces,0,peers,out,4);
        check(fbCount>=1 && out[0].expectedFace==720U,"falls back to shallow lip 720 when deeper ramp is peer-blocked");
    }

    // Peer-blocked watchdog triggers at 1.0s and has 3.5s cooldown.
    MovementStallWatchdog peerStall;
    for(int i=0;i<2;++i) check(!peerStall.tick(true,corner,400.0,0.5,true),"peerBlocked anchor + < 1.0s");
    check(peerStall.tick(true,corner,400.0,0.5,true),"peerBlocked triggers at 1.0s");
    for(int i=0;i<6;++i) check(!peerStall.tick(true,corner,400.0,0.5,true),"peerBlocked 3.5s cooldown active");
    check(peerStall.tick(true,corner,400.0,0.5,true),"peerBlocked re-triggers once 3.5s cooldown expires");

    // Cross-face convex-polygon stair unstuck: must reject same-face roof points (818)
    // and pick convex interior center on first descending stair face (900).
    {
        std::vector<Vector> edges;
        std::vector<unsigned int> faces;
        edges.push_back(Vector(0,100,0));    faces.push_back(818U);
        edges.push_back(Vector(12,100,0));   faces.push_back(818U); // still on same flat roof 818!
        edges.push_back(Vector(16,96,0));    faces.push_back(900U); // stair face 900 entry
        edges.push_back(Vector(24,88,0));    faces.push_back(901U); // lower stair face 901
        std::vector<Vector> peers;
        CorridorTarget out[4];
        const int count=SelectCorridorUnstuckTargets(
            Vector(0,100,0),Vector(40,40,0),818U,edges,faces,0,peers,out,4);
        check(count>=2,"cross-face targets returned");
        check(out[0].expectedFace==900U && out[0].crossFace && out[0].point.y<99.5,
              "first candidate crosses off face 818 onto descending stair face 900");
        for(int ti=0;ti<count;++ti)
            check(out[ti].expectedFace!=818U,"never emits same face 818");
    }
    // Crowded stairwell: peers block faces 900/901 -> jumps to Bucket 2 clear landing (face 905, ~34u).
    {
        std::vector<Vector> edges;
        std::vector<unsigned int> faces;
        edges.push_back(Vector(0,100,0));    faces.push_back(818U);
        edges.push_back(Vector(8,95,0));     faces.push_back(900U);
        edges.push_back(Vector(16,90,0));    faces.push_back(901U);
        edges.push_back(Vector(24,85,0));    faces.push_back(902U);
        edges.push_back(Vector(34,78,0));    faces.push_back(905U);
        std::vector<Vector> peers;
        peers.push_back(Vector(8,95,0));
        peers.push_back(Vector(16,90,0));
        peers.push_back(Vector(24,85,0));
        CorridorTarget out[4];
        const int count=SelectCorridorUnstuckTargets(
            Vector(0,100,0),Vector(60,40,0),818U,edges,faces,0,peers,out,4);
        check(count>=1 && out[0].expectedFace==905U,"crowded stair jumps to clear face 905 past blocked peers");
    }
    // All nearby faces occupied by peers -> falls back to Bucket 3 cross-face target maximizing peer clearance.
    {
        std::vector<Vector> edges;
        std::vector<unsigned int> faces;
        edges.push_back(Vector(0,100,0));    faces.push_back(818U);
        edges.push_back(Vector(6,96,0));     faces.push_back(900U);
        edges.push_back(Vector(12,92,0));    faces.push_back(901U);
        edges.push_back(Vector(18,88,0));    faces.push_back(902U);
        std::vector<Vector> peers;
        peers.push_back(Vector(6,96,0));
        peers.push_back(Vector(10,93,0));
        CorridorTarget out[4];
        const int count=SelectCorridorUnstuckTargets(
            Vector(0,100,0),Vector(40,40,0),818U,edges,faces,0,peers,out,4);
        check(count>=1 && out[0].expectedFace==902U && out[0].expectedFace!=818U,
              "bucket 3 fallback still avoids face 818 and picks furthest-from-peers face 902");
    }

    // Forward-ordered corridor selecting first peer-clear step past blocked stair mouth.
    {
        std::vector<Vector> edges;
        edges.push_back(Vector(0,0,0));
        edges.push_back(Vector(4,1,0));
        edges.push_back(Vector(10,3,0));
        edges.push_back(Vector(18,6,0));
        std::vector<Vector> peers;
        peers.push_back(Vector(1,0,0));
        peers.push_back(Vector(4.5,1,0));
        int out[4]={-1,-1,-1,-1};
        const int count=SelectCorridorUnstuckCandidates(Vector(0,0,0),Vector(40,12,0),edges,0,peers,out,4);
        check(count>=2 && out[0]==2 && out[1]==3,"forward corridor skips peer-blocked edge 1 and picks edge 2 first");
    }
    // Reverse-ordered corridor (n-1 -> 0) advancing toward dest.
    {
        std::vector<Vector> edges;
        edges.push_back(Vector(30,10,0));
        edges.push_back(Vector(18,6,0));
        edges.push_back(Vector(10,3,0));
        edges.push_back(Vector(2,0,0));
        std::vector<Vector> peers;
        peers.push_back(Vector(9,3,0));
        int out[4]={-1,-1,-1,-1};
        const int count=SelectCorridorUnstuckCandidates(Vector(0,0,0),Vector(35,10,0),edges,3,peers,out,4);
        check(count>=1 && out[0]==1,"reverse corridor steps toward dest past peer");
    }
    // Crowded stair queue (all <=26u blocked by peers) falls back cleanly to Tier 2 jump onto clear landing (~32u).
    {
        std::vector<Vector> edges;
        edges.push_back(Vector(0,0,0));
        edges.push_back(Vector(8,3,0));
        edges.push_back(Vector(16,6,0));
        edges.push_back(Vector(24,9,0));
        edges.push_back(Vector(32,12,0));
        std::vector<Vector> peers;
        peers.push_back(Vector(8,3,0));
        peers.push_back(Vector(16,6,0));
        peers.push_back(Vector(24,9,0));
        int out[4]={-1,-1,-1,-1};
        const int count=SelectCorridorUnstuckCandidates(Vector(0,0,0),Vector(60,15,0),edges,0,peers,out,4);
        check(count>=1 && out[0]==4,"crowded stair queue jumps to Tier 2 clear landing at ~32u");
    }
    std::cout<<"PASS DeckWorkPolicy: 512 crew states, 4096 poses, bounded motion/stop/reload lifecycle, repeated misses, idle & stall watchdogs, corridor unstuck"<<std::endl;
    return 0;
}
