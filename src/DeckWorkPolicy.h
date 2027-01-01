// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "MovementControls.h"
#include "DeckCharacterPolicy.h"
#include <algorithm>
#include <vector>

namespace DeckWork
{
    // Condition 90 only. The game's door, distance, inventory and actual
    // route checks still run even if this policy accepts the two faces.
    inline bool stationHit(const MovementControls::Vector& position,const MovementControls::Vector& hit)
    {
        const MovementControls::Vector d=position-hit;
        return d.finite() && fabs(d.y)<=4.0 && d.x*d.x+d.z*d.z<=144.0;
    }
    // Match the normal work route's 36-unit horizontal search limit, but
    // never use its vertical expansion to authorize a different floor.
    inline bool onStationFloor(const MovementControls::Vector& origin,const MovementControls::Vector& point)
    {
        const MovementControls::Vector d=point-origin;
        return d.finite() && fabs(d.y)<=4.0 && d.x*d.x+d.z*d.z<=1296.0;
    }
    inline bool workFaces(const std::vector<int>& parts,int section,unsigned int feet,unsigned int station)
    {
        return !parts.empty() && section>=0 && section<1023 &&
            int(feet>>22)==section && int(station>>22)==section &&
            DeckCharacterPolicy::FaceKeysConnected(parts,feet,station);
    }
    template<class Key> struct Assignments
    {
        enum { LIMIT=128, PICKS=8 };
        std::vector<Key> stations;
        Key selected[PICKS];
        unsigned int picks;
        bool mixed;
        Assignments():picks(0),mixed(false) {}
        static bool has(const std::vector<Key>& keys,const Key& id)
        { return std::find(keys.begin(),keys.end(),id)!=keys.end(); }
        void pick(const Key& id)
        {
            if(picks<PICKS && std::find(selected,selected+picks,id)==selected+picks) selected[picks++]=id;
        }
        bool related(const Key& target,bool executing,const Key& main) const
        {
            if(stations.empty()) return false;
            if(has(stations,target)) return true;
            // A planner can consider supplies for several jobs at once.
            // With an off-ship job, a pick alone cannot prove its origin.
            if(executing) return has(stations,main);
            return (!mixed || has(stations,main)) && std::find(selected,selected+picks,target)!=selected+picks;
        }
    };
    enum Trigger { ATTACH, START, STOP };
    enum Step { WAIT, REVIEW, OBSERVE };
    struct Cycle
    {
        bool active,moving;
        unsigned int phase;
        double age;
        Trigger cause;
        Cycle():active(false),moving(false),phase(0),age(0),cause(ATTACH) {}
        void cancel() { active=false;phase=0;age=0; }
        Step tick(bool newDeck,bool underway,bool paused,bool ready,double dt)
        {
            if(newDeck || !active || underway!=moving)
            {
                cause=(newDeck || !active)?ATTACH:(underway?START:STOP);
                active=true;moving=underway;phase=1;age=0;
            }
            if(!phase || paused || !ready || !_finite(dt) || dt<=0) return WAIT;
            age+=dt>0.25?0.25:dt;
            if(phase==1 && age>=1) { age=0;phase=2;return REVIEW; }
            if(phase==2 && age>=4) { phase=0;return OBSERVE; }
            return WAIT;
        }
    };

    enum Decision { SKIP, SCHEDULE, PLAN };
    struct Crew
    {
        bool enabled,assigned,ordered,moving,action,choosing,goal,planning,protectedState;
        Crew():enabled(false),assigned(false),ordered(false),moving(false),action(false),
            choosing(false),goal(false),planning(false),protectedState(false) {}
        Decision decide() const
        {
            if(!enabled || !assigned || ordered || moving || action || choosing || protectedState) return SKIP;
            // The native setNeedGOAP entry can clear the current goal.
            return goal || planning ? SCHEDULE : PLAN;
        }
    };

    // Sample once a second. Never pre-empt a worker on the first
    // observation or keep clearing a goal when supplies are unavailable.
    struct ConstructionWatch
    {
        unsigned int quiet,requests;
        ConstructionWatch():quiet(0),requests(0) {}
        bool tick(bool claimed)
        {
            if(claimed) { quiet=0;requests=0;return false; }
            if(quiet<60) ++quiet;
            return quiet>=(requests==0?2U:requests==1?8U:60U);
        }
        void sent() { quiet=0;if(requests<2) ++requests; }
    };
    inline bool reviewBuilder(const Crew& c,bool permanent,bool combat,bool seated)
    {
        return permanent && c.enabled && c.assigned && !combat && !c.ordered && !c.moving &&
            !c.choosing && !c.planning && !c.protectedState &&
            (seated || (!c.action && !c.goal));
    }

    using MovementControls::Vector;
    inline Vector local(const Vector& world,const Vector& origin,double forwardX,double forwardZ)
    {
        const Vector d=world-origin;
        return Vector(forwardZ*d.x-forwardX*d.z,d.y,forwardX*d.x+forwardZ*d.z);
    }
    // A failed expansion only rules out this exact point and connected
    // component. No route, projected point, engine object or face is reused.
    struct Miss
    {
        Vector at;
        int component;
        unsigned int frame;
        unsigned long stamp;
        Miss():component(-1),frame(0),stamp(0) {}
        void clear() { component=-1; }
        void record(const Vector& p,int comp,unsigned int shifts,unsigned long now)
        {
            at=p;component=comp;frame=shifts;stamp=now;
        }
        bool known(const Vector& p,int comp,unsigned int shifts,unsigned long now) const
        {
            return comp>=0 && component==comp && shifts==frame && p.x==at.x && p.y==at.y && p.z==at.z &&
                static_cast<unsigned long>(now-stamp)<350UL;
        }
    };

    struct IdleWatchdog
    {
        double idleSeconds,cooldownSeconds;
        IdleWatchdog():idleSeconds(0.0),cooldownSeconds(0.0) {}
        void reset() { idleSeconds=0.0;cooldownSeconds=0.0; }
        bool tick(bool eligible,bool hasFailures,double dt)
        {
            if(!_finite(dt) || dt<=0.0) return false;
            if(dt>0.5) dt=0.5;
            if(cooldownSeconds>0.0)
            {
                cooldownSeconds-=dt;
                if(cooldownSeconds<0.0) cooldownSeconds=0.0;
            }
            if(!eligible) { idleSeconds=0.0;return false; }
            idleSeconds+=dt;
            const double threshold=hasFailures?2.0:8.0;
            if(idleSeconds>=threshold && cooldownSeconds<=0.0)
            {
                idleSeconds=0.0;
                cooldownSeconds=hasFailures?10.0:30.0;
                return true;
            }
            return false;
        }
    };

    struct MovementStallWatchdog
    {
        Vector anchor;
        bool hasAnchor;
        double stallSeconds,cooldownSeconds;
        MovementStallWatchdog():hasAnchor(false),stallSeconds(0.0),cooldownSeconds(0.0) {}
        void reset() { hasAnchor=false;stallSeconds=0.0;cooldownSeconds=0.0; }
        void retrySoon(double delaySec=0.35)
        {
            cooldownSeconds=(_finite(delaySec) && delaySec>0.0)?delaySec:0.35;
            if(stallSeconds<1.5) stallSeconds=1.5;
        }
        struct FixedPeers
        {
            bool blocked;
            bool operator()() const { return blocked; }
        };
        bool tick(bool activeMove,const Vector& pos,double goalDistSq,double dt,bool peerBlocked=false,bool verticalTransition=false)
        {
            FixedPeers fixed={peerBlocked};
            return tickWithPeers(activeMove,pos,goalDistSq,dt,fixed,verticalTransition);
        }
        template<class Probe>
        bool tickWithPeers(bool activeMove,const Vector& pos,double goalDistSq,double dt,Probe& probe,bool verticalTransition)
        {
            if(!_finite(dt) || dt<=0.0 || !pos.finite()) return false;
            if(dt>0.5) dt=0.5;
            if(cooldownSeconds>0.0)
            {
                cooldownSeconds-=dt;
                if(cooldownSeconds<0.0) cooldownSeconds=0.0;
            }
            if(!activeMove || !_finite(goalDistSq) || goalDistSq<=144.0)
            {
                hasAnchor=false;
                stallSeconds=0.0;
                return false;
            }
            if(!hasAnchor)
            {
                anchor=pos;
                hasAnchor=true;
                stallSeconds=0.0;
                return false;
            }
            const Vector moved=pos-anchor;
            if(moved.dot(moved)>=2.25)
            {
                anchor=pos;
                stallSeconds=0.0;
                return false;
            }
            stallSeconds+=dt;
            // Earlier ticks cannot fire even with another crew member in the way.
            if(cooldownSeconds>0 || stallSeconds<(verticalTransition?0.55:1.0)) return false;
            const bool peerBlocked=probe();
            const double stallThreshold=verticalTransition?(peerBlocked?0.55:0.75):(peerBlocked?1.0:1.5);
            const double cooldownDuration=verticalTransition?(peerBlocked?1.5:2.0):(peerBlocked?3.5:5.0);
            if(stallSeconds>=stallThreshold && cooldownSeconds<=0.0)
            {
                stallSeconds=0.0;
                cooldownSeconds=cooldownDuration;
                return true;
            }
            return false;
        }
    };

    struct CorridorTarget
    {
        Vector point;
        unsigned int expectedFace;
        bool crossFace;
        CorridorTarget() : expectedFace(~0U), crossFace(false) {}
        CorridorTarget(const Vector& p, unsigned int f, bool cf)
            : point(p), expectedFace(f), crossFace(cf) {}
    };

    inline int SelectCorridorUnstuckTargets(
        const Vector& pos,const Vector& dest,unsigned int currentFace,
        const std::vector<Vector>& edgeMidpoints,
        const std::vector<unsigned int>& edgeFaces,
        int nextEdge,
        const std::vector<Vector>& peerPositions,
        CorridorTarget* outTargets,int maxOut,
        double minStep=2.0,double maxStep=28.0,double maxVert=24.0,
        double peerClearRadius=5.0)
    {
        if(!pos.finite() || !dest.finite() || edgeMidpoints.empty() || !outTargets || maxOut<=0)
            return 0;
        const int n=static_cast<int>(edgeMidpoints.size());
        int closestIdx=-1;
        double closestSq=1e30;
        for(int i=0;i<n;++i)
        {
            if(!edgeMidpoints[i].finite()) continue;
            const Vector d=edgeMidpoints[i]-pos;
            const double d2=d.dot(d);
            if(closestIdx<0 || d2<closestSq) { closestSq=d2; closestIdx=i; }
        }
        if(closestIdx<0) return 0;
        int anchor=closestIdx;
        if(nextEdge>=0 && nextEdge<n && edgeMidpoints[nextEdge].finite())
        {
            const Vector nd=edgeMidpoints[nextEdge]-pos;
            if(nd.dot(nd)<=784.0) anchor=nextEdge;
        }
        int firstValid=-1,lastValid=-1;
        for(int i=0;i<n;++i)
        {
            if(edgeMidpoints[i].finite())
            {
                if(firstValid<0) firstValid=i;
                lastValid=i;
            }
        }
        if(firstValid<0 || lastValid<0) return 0;
        const Vector dEnd=edgeMidpoints[lastValid]-dest;
        const Vector dStart=edgeMidpoints[firstValid]-dest;
        const int stepDir=(dEnd.dot(dEnd)<=dStart.dot(dStart))?1:-1;

        const bool wantsDown=(dest.y-pos.y)<-10.0;
        const bool wantsUp=(dest.y-pos.y)>10.0;
        const double minStepSq=minStep*minStep;
        const double maxStepSq=maxStep*maxStep;
        const double jumpMaxSq=52.0*52.0;
        const double fallbackMaxSq=36.0*36.0;
        const double peerClearSq=peerClearRadius*peerClearRadius;

        std::vector<CorridorTarget> bucket0Deep,bucket0Shallow,bucket1,bucket2;
        std::vector< std::pair<double,CorridorTarget> > bucket3;
        for(int k=0;k<32;++k)
        {
            const int idx=anchor+k*stepDir;
            if(idx<0 || idx>=n) break;
            if(!edgeMidpoints[idx].finite()) continue;

            Vector pts[2];
            unsigned int faces[2];
            int pCount=0;
            const int nextIdx=idx+stepDir;
            if(nextIdx>=0 && nextIdx<n && edgeMidpoints[nextIdx].finite())
            {
                pts[pCount]=(edgeMidpoints[idx]+edgeMidpoints[nextIdx])*0.5;
                const unsigned int nf=(nextIdx<static_cast<int>(edgeFaces.size()))?edgeFaces[static_cast<size_t>(nextIdx)]:~0U;
                const unsigned int cf=(idx<static_cast<int>(edgeFaces.size()))?edgeFaces[static_cast<size_t>(idx)]:~0U;
                faces[pCount]=(nf!=~0U)?nf:cf;
                ++pCount;
            }
            pts[pCount]=edgeMidpoints[idx];
            faces[pCount]=(idx<static_cast<int>(edgeFaces.size()))?edgeFaces[static_cast<size_t>(idx)]:~0U;
            ++pCount;

            for(int pi=0;pi<pCount;++pi)
            {
                const Vector& p=pts[pi];
                const unsigned int f=faces[pi];
                const bool crossFace=(currentFace==~0U) || (f!=~0U && f!=currentFace);
                if(!crossFace) continue;

                const Vector delta=p-pos;
                const double distSq=delta.dot(delta);
                const double dy=fabs(delta.y);
                double minPeerSq=1e30;
                for(size_t j=0;j<peerPositions.size();++j)
                {
                    if(!peerPositions[j].finite()) continue;
                    const Vector pd=p-peerPositions[j];
                    const double p2=pd.dot(pd);
                    if(p2<minPeerSq) minPeerSq=p2;
                }
                const bool peerClear=peerPositions.empty() || minPeerSq>=peerClearSq;
                const bool vertProgress=(wantsDown && p.y<pos.y-0.5) || (wantsUp && p.y>pos.y+0.5);
                const bool deepVertProgress=(wantsDown && p.y<pos.y-1.8) || (wantsUp && p.y>pos.y+1.8);
                const CorridorTarget cand(p,f,true);

                if(distSq>=minStepSq && distSq<=maxStepSq && dy<=maxVert)
                {
                    if(peerClear)
                    {
                        if(deepVertProgress && distSq>=16.0) bucket0Deep.push_back(cand);
                        else if(vertProgress) bucket0Shallow.push_back(cand);
                        else bucket1.push_back(cand);
                    }
                    else
                    {
                        bucket3.push_back(std::make_pair(minPeerSq,cand));
                    }
                }
                else if(distSq>maxStepSq && distSq<=jumpMaxSq && dy<=36.0 && peerClear)
                {
                    bucket2.push_back(cand);
                }
                else if(!peerClear && distSq>=minStepSq && distSq<=fallbackMaxSq && dy<=30.0)
                {
                    bucket3.push_back(std::make_pair(minPeerSq,cand));
                }
            }
        }

        // Sort bucket3 descending by minimum peer clearance.
        for(size_t a=0;a<bucket3.size();++a)
            for(size_t b=a+1;b<bucket3.size();++b)
                if(bucket3[b].first>bucket3[a].first) std::swap(bucket3[a],bucket3[b]);

        int written=0;
        const std::vector<CorridorTarget>* lists[4]={&bucket0Deep,&bucket0Shallow,&bucket1,&bucket2};
        for(int li=0;li<4 && written<maxOut;++li)
        {
            const std::vector<CorridorTarget>& lst=*lists[li];
            for(size_t i=0;i<lst.size() && written<maxOut;++i)
            {
                bool dup=false;
                for(int w=0;w<written;++w)
                {
                    const Vector d=lst[i].point-outTargets[w].point;
                    if(d.dot(d)<=1.0) { dup=true; break; }
                }
                if(!dup) outTargets[written++]=lst[i];
            }
        }
        for(size_t i=0;i<bucket3.size() && written<maxOut;++i)
        {
            bool dup=false;
            for(int w=0;w<written;++w)
            {
                const Vector d=bucket3[i].second.point-outTargets[w].point;
                if(d.dot(d)<=1.0) { dup=true; break; }
            }
            if(!dup) outTargets[written++]=bucket3[i].second;
        }
        return written;
    }

    inline int SelectCorridorUnstuckCandidates(
        const Vector& pos,const Vector& dest,
        const std::vector<Vector>& edgeMidpoints,int nextEdge,
        const std::vector<Vector>& peerPositions,
        int* outIndices,int maxOut,
        double minStep=3.0,double maxStep=26.0,double maxVert=18.0,
        double peerClearRadius=5.5)
    {
        if(!pos.finite() || !dest.finite() || edgeMidpoints.empty() || !outIndices || maxOut<=0)
            return 0;
        const int n=static_cast<int>(edgeMidpoints.size());
        int closestIdx=-1;
        double closestSq=1e30;
        for(int i=0;i<n;++i)
        {
            if(!edgeMidpoints[i].finite()) continue;
            const Vector d=edgeMidpoints[i]-pos;
            const double d2=d.dot(d);
            if(closestIdx<0 || d2<closestSq) { closestSq=d2; closestIdx=i; }
        }
        if(closestIdx<0) return 0;
        int anchor=closestIdx;
        if(nextEdge>=0 && nextEdge<n && edgeMidpoints[nextEdge].finite())
        {
            const Vector nd=edgeMidpoints[nextEdge]-pos;
            if(nd.dot(nd)<=784.0) anchor=nextEdge;
        }
        int firstValid=-1,lastValid=-1;
        for(int i=0;i<n;++i)
        {
            if(edgeMidpoints[i].finite())
            {
                if(firstValid<0) firstValid=i;
                lastValid=i;
            }
        }
        if(firstValid<0 || lastValid<0) return 0;
        const Vector dEnd=edgeMidpoints[lastValid]-dest;
        const Vector dStart=edgeMidpoints[firstValid]-dest;
        const int stepDir=(dEnd.dot(dEnd)<=dStart.dot(dStart))?1:-1;

        const double minStepSq=minStep*minStep;
        const double maxStepSq=maxStep*maxStep;
        const double jumpMaxSq=42.0*42.0;
        const double peerClearSq=peerClearRadius*peerClearRadius;

        std::vector<int> tier1,tier2;
        std::vector< std::pair<double,int> > tier3;
        for(int k=0;k<24;++k)
        {
            const int idx=anchor+k*stepDir;
            if(idx<0 || idx>=n) break;
            const Vector& p=edgeMidpoints[idx];
            if(!p.finite()) continue;
            const Vector delta=p-pos;
            const double distSq=delta.dot(delta);
            const double dy=fabs(delta.y);
            double minPeerSq=1e30;
            for(size_t j=0;j<peerPositions.size();++j)
            {
                if(!peerPositions[j].finite()) continue;
                const Vector pd=p-peerPositions[j];
                const double p2=pd.dot(pd);
                if(p2<minPeerSq) minPeerSq=p2;
            }
            const bool peerClear=peerPositions.empty() || minPeerSq>=peerClearSq;
            if(distSq>=minStepSq && distSq<=maxStepSq && dy<=maxVert)
            {
                if(peerClear) tier1.push_back(idx);
                else tier3.push_back(std::make_pair(minPeerSq,idx));
            }
            else if(distSq>maxStepSq && distSq<=jumpMaxSq && dy<=24.0 && peerClear)
            {
                tier2.push_back(idx);
            }
        }
        int written=0;
        for(size_t i=0;i<tier1.size() && written<maxOut;++i) outIndices[written++]=tier1[i];
        for(size_t i=0;i<tier2.size() && written<maxOut;++i) outIndices[written++]=tier2[i];
        if(written<maxOut && !tier3.empty())
        {
            // Sort descending by peer clearance so least-crowded fallback wins.
            for(size_t a=0;a<tier3.size();++a)
                for(size_t b=a+1;b<tier3.size();++b)
                    if(tier3[b].first>tier3[a].first) std::swap(tier3[a],tier3[b]);
            for(size_t i=0;i<tier3.size() && written<maxOut;++i) outIndices[written++]=tier3[i].second;
        }
        return written;
    }
}
