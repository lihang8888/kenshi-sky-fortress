// SPDX-License-Identifier: GPL-3.0-or-later
#include "DeckCharacterPolicy.h"
#include "DeckChildMotion.h"
#include <cstdio>
#include <limits>
#include <stdexcept>
static void Require(bool ok,const char* message) { if(!ok) throw std::runtime_error(message); }
struct TurnQuery
{
    typedef MovementControls::Vector V;
    V candidate;
    unsigned int calls;
    bool onMain;
    TurnQuery(const V& point):candidate(point),calls(0),onMain(true) {}
    unsigned int closest(const V& origin,V& hit,const V& extent)
    {
        ++calls;
        if(calls==1) { hit=origin;return 844; } // island hides the nearby primary face
        const V diff=candidate-origin;
        hit=candidate;
        return fabs(diff.x)<=extent.x && fabs(diff.y)<=extent.y && fabs(diff.z)<=extent.z?262:~0U;
    }
    bool primary(unsigned int key) { return onMain && key==262; }
};
static void CheckTurnSupport()
{
    using namespace DeckCharacterPolicy;
    using MovementControls::Vector;
    // Recorded after-pose heights from 194/195. Previous contacts and
    // private faces are synthetic; neither was captured by those builds.
    const double y[]={2813.04,2566.78,2161.64};
    const double h[]={2793.99,2547.70,2144.06};
    for(unsigned int i=0;i<3;++i)
    {
        const Vector p(-78272,y[i],-43849.3),floor(p.x,h[i],p.z);
        TurnContact a,b;
        Require(!a.matches(b),"empty evidence");
        Require(a.observe(161,0,p,floor,1),"observed valid deck ray");
        const Vector d(6.3,-2.5,7);
        Require(b.observe(161,0,p+d,floor+d+Vector(0,.02,0),.99) && a.matches(b),"rigid contact lost");
        b.observe(162,0,p,floor,1);Require(!a.matches(b),"wrong shape");
        b.observe(161,1,p,floor,1);Require(!a.matches(b),"wrong layer");
        b.observe(161,0,p,floor+Vector(0,1,0),1);Require(!a.matches(b),"changed relative height");
        Require(!b.observe(161,0,p,floor,.8),"wall allowed");
        Require(!b.observe(161,0,p,p-Vector(0,21,0),1),"wrong deck below");
        Require(!b.observe(161,0,p,p+Vector(0,3,0),1),"overhead allowed");
        Require(!b.observe(161,0,p,floor+Vector(.3,0,0),1),"side hit");
        Require(!b.observe(161,0,p,Vector(std::numeric_limits<double>::quiet_NaN(),h[i],p.z),1),"invalid hit");
        TurnQuery q(p+Vector(-1.7,1.32,25.7));
        Require(NearbyTurnFace(q,p)==262 && q.calls<=9,"primary face across island missed");
        q.onMain=false;Require(NearbyTurnFace(q,p)==~0U,"wrong component");
        TurnQuery far(p+Vector(0,0,33)),high(p+Vector(0,4.1,26));
        Require(NearbyTurnFace(far,p)==~0U && far.calls==9,"out-of-range face");
        Require(NearbyTurnFace(high,p)==~0U,"wrong level");
    }
    ContactRetryBudget budget;
    Require(budget.take(1,8) && budget.take(1,8) && !budget.take(1,8),"retry loop");
    Require(budget.take(1,9) && budget.take(1,9) && budget.take(2,9),"new step or trip");
}
int main()
{
    using namespace DeckCharacterPolicy;
    using MovementControls::Vector;
    try
    {
        // A pending native response must never be allowed to apply a global
        // face/corridor after the character has joined a private navigation world.
        for(int state=0;state<=3;++state) for(int path=0;path<=6;++path)
        {
            const bool allowed=CanAttach(true,true,state,path);
            if(path==4 || path==5 || state==2 || state==3)
                Require(!allowed,"unsafe asynchronous/moving character attached");
        }
        Require(CanAttach(true,true,0,0),"idle character rejected");
        Require(CanAttach(true,true,1,1),"finished native path rejected");
        Require(!CanAttach(false,true,0,0),"dead/carried/enemy character attached");
        Require(!CanAttach(true,false,0,0),"unsupported character attached");
        Require(!CanAttach(true,true,0,-1) && !CanAttach(true,true,0,7),"invalid native path enum admitted");
        const Vector origin(47000,500,53000);
        Require(SamePlatformPose(origin,origin),"stable platform rejected");
        Require(!SamePlatformPose(origin,origin+Vector(0,0.02,0)),"elevated platform moved without teardown");
        Require(!SamePlatformPose(origin,origin+Vector(5,0,0)),"translated platform moved without teardown");
        Require(OnSurface(origin+Vector(0,0.25,0),origin),"standing height tolerance rejected");
        Require(!OnSurface(origin-Vector(0,40,0),origin),"fallen character treated as standing");
        Require(!OnSurface(origin+Vector(3,0,0),origin),"off-edge command admitted");
        const double nan=std::numeric_limits<double>::quiet_NaN();
        Require(!OnSurface(Vector(nan,0,0),origin),"NaN command admitted");
        Require(!SamePlatformPose(Vector(nan,0,0),origin),"NaN platform admitted");
        Require(CanRebaseOrders(0,0),"arrival's empty order queue stops platform");
        Require(CanRebaseOrders(1,1) && CanRebaseOrders(2,2),"simple redirect queue stops platform");
        Require(!CanRebaseOrders(2,1) && !CanRebaseOrders(33,33),"unsupported or unbounded orders admitted");
        InteriorGeometryEvidence empty;
        Require(!empty.empty(),"missing native interior collection treated as empty");
        empty.observe(108,108,0);
        Require(empty.empty(),"verified empty interior container rejected");
        empty.observe(108,108,0);
        Require(empty.empty(),"repeated empty collection rejected");
        InteriorGeometryEvidence geometry; geometry.observe(108,112,0);
        Require(!geometry.empty() && geometry.triangles==4,"interior geometry admitted despite zero native result");
        geometry.observe(112,112,0);
        Require(!geometry.empty(),"later empty collection erased earlier interior evidence");
        InteriorGeometryEvidence nativeResult; nativeResult.observe(108,108,1);
        Require(!nativeResult.empty(),"nonempty native return admitted");
        InteriorGeometryEvidence invalid; invalid.observe(-1,108,0); invalid.observe(108,108,0);
        Require(!invalid.empty(),"invalid earlier geometry observation forgotten");
        InteriorGeometryEvidence shrunk; shrunk.observe(108,0,0);
        Require(!shrunk.empty(),"geometry reset treated as absence of interior geometry");
        InteriorGeometryEvidence excessive; excessive.observe(0,1048577,0);
        Require(!excessive.empty(),"out-of-range geometry count admitted");
        InteriorGeometryEvidence unbounded;
        for(int sample=0;sample<65;++sample) unbounded.observe(0,0,0);
        Require(!unbounded.empty(),"unbounded collection sequence admitted");

        // Connected-component check & packed Havok section key masking
        {
            std::vector<int> comps(5,0);
            comps[3]=1; comps[4]=1;
            const unsigned int packedA=(2U<<22)|1U;
            const unsigned int packedB=(2U<<22)|2U;
            const unsigned int packedPocket=(2U<<22)|3U;
            Require(FaceKeyComponent(comps,packedA)==0 && FaceKeyComponent(comps,packedPocket)==1,
                "FaceKeyComponent masks Havok section bits cleanly");
            Require(FaceKeysConnected(comps,packedA,packedB),"same-component packed keys connected");
            Require(!FaceKeysConnected(comps,packedA,packedPocket),"disconnected pocket rejected");
            Require(!FaceKeysConnected(comps,packedA,~0U),"invalid goal key rejected");
            std::vector<int> emptyComps;
            Require(FaceKeysConnected(emptyComps,packedA,packedPocket),"empty components falls back safely");
        }

        // Negative-goal cooldown cache
        {
            FailedGoalCache cache;
            const Vector wellPos(-7780.3,509.3,24025.8);
            Require(!cache.isRecentFailure(wellPos,0,1000UL,1200UL),"unseen goal not cached");
            cache.recordFailure(wellPos,0,1000UL);
            Require(cache.isRecentFailure(wellPos+Vector(0.01,0.0,0.01),0,1500UL,1200UL),"same slot within float tolerance");
            Require(!cache.isRecentFailure(wellPos+Vector(0.5,0.0,0.5),0,1500UL,1200UL),"nearby work slot stays available");
            Require(!cache.isRecentFailure(wellPos,1,1500UL,1200UL),"different start component not cached");
            Require(!cache.isRecentFailure(wellPos,0,2500UL,1200UL),"expired TTL not cached");
            for(int i=0;i<16;++i) cache.recordFailure(Vector(i*20.0,500.0,0.0),0,3000UL+i);
            Require(cache.isRecentFailure(Vector(15*20.0,500.0,0.0),0,3100UL,1200UL),"ring eviction keeps newest");
        }

        // Expanded auto-work building snap (Well III 23.5u, Water Tank 23.4u, +24.18u elevated items)
        {
            Require(DeckChildMotion::ElevatedTargetAccepted(23.5,510.0,0.0,0.0,509.0,0.0,1296.0,-10.0,36.0),
                "Well III 23.5u building-center snap accepted");
            Require(DeckChildMotion::ElevatedTargetAccepted(16.5,509.5,16.6,0.0,509.0,0.0,1296.0,-10.0,36.0),
                "Water Tank 23.4u diagonal snap accepted");
            Require(DeckChildMotion::ElevatedTargetAccepted(-8008.03,533.582,23994.5,-8008.0,509.405,23994.5,1296.0,-10.0,36.0),
                "elevated deck machine/item (+24.18u) snap accepted");
            Require(!DeckChildMotion::ElevatedTargetAccepted(0.0,490.0,0.0,0.0,509.0,0.0,1296.0,-10.0,36.0),
                "ground target 19u below deck rejected");
            Require(!DeckChildMotion::ElevatedTargetAccepted(0.0,559.0,0.0,0.0,509.0,0.0,1296.0,-10.0,36.0),
                "distant upper floor (+50u) rejected under 36u limit");
            Require(!DeckChildMotion::ElevatedTargetAccepted(40.0,509.0,0.0,0.0,509.0,0.0,1296.0,-10.0,36.0),
                "distant 40u off-deck target rejected");
        }

        // Deferred MANUAL join and failed-activation handoff skip
        {
            Require(DeferInitialJoinForManualState(3,3),"MANUAL state deferred during group activation");
            Require(!DeferInitialJoinForManualState(0,3),"normal navigation state not deferred");
            Require(ShouldSkipHandoffForReason(NULL),"null reason skips handoff");
            Require(ShouldSkipHandoffForReason("before load"),"before load skips handoff");
            Require(ShouldSkipHandoffForReason("world reset"),"world reset skips handoff");
            Require(ShouldSkipHandoffForReason("initial group contains unsupported passengers or exceeds capacity"),
                "failed initial activation skips handoff and world sync");
            Require(ShouldSkipHandoffForReason("group activation failed"),"activation exception skips handoff");
            Require(!ShouldSkipHandoffForReason("flight step"),"normal flight handoff allowed");
        }

        // HavokCharacter::setPosition floor guard, closestPointOnly guard, primary recovery score, stranded island recovery
        {
            Require(!NeedsSetPositionFloorGuard(1751.2,1751.0,true,true),"valid same-floor primary pose accepted");
            Require(NeedsSetPositionFloorGuard(1751.2,1696.26,true,true),"55-unit bed floor drop triggers setPosition guard");
            Require(NeedsSetPositionFloorGuard(1751.2,1751.0,true,false),"non-primary island triggers setPosition guard");
            Require(NeedsSetPositionFloorGuard(1751.2,1751.0,false,true),"invalid face triggers setPosition guard");
            Require(NeedsSetPositionFloorGuard(nan,1751.0,true,true),"NaN requested Y triggers setPosition guard");

            Require(AcceptDeckClosestCandidate(-38815.4,1751.2,-42060.1,-38812.0,1751.9,-42058.0,true,12.0,256.0),
                "same-floor primary closest candidate within bounds accepted");
            Require(!AcceptDeckClosestCandidate(-38815.4,1751.2,-42060.1,-38815.4,1751.2,-42060.1,false,12.0,256.0),
                "non-primary island rejected even at distance 0");
            Require(!AcceptDeckClosestCandidate(-38815.4,1751.2,-42060.1,-38815.4,1696.26,-42060.1,true,12.0,256.0),
                "-55u lower-floor jump from resolveStuck rejected");
            Require(!AcceptDeckClosestCandidate(-38815.4,1751.2,-42060.1,-38835.4,1751.2,-42060.1,true,12.0,256.0),
                "distant horizontal jump (>16u) rejected");
            Require(!AcceptDeckClosestCandidate(-38815.4,1751.2,-42060.1,nan,1751.2,-42060.1,true,12.0,256.0),
                "NaN candidate rejected");

            const double horiz15=PrimaryRecoveryScore(0,1751.2,0,15,1751.2,0);
            const double vert12=PrimaryRecoveryScore(0,1751.2,0,0,1739.2,0);
            const double vert55=PrimaryRecoveryScore(0,1751.2,0,0,1696.2,0);
            Require(horiz15<vert12,"same-floor 15u horizontal offset beats 12u vertical jump");
            Require(vert12<vert55,"smaller vertical drop beats larger vertical drop");

            Require(ShouldRecoverStrandedIsland(false,0,false,false),"stationary out-of-bed stranded member recovers");
            Require(!ShouldRecoverStrandedIsland(false,1,false,false),"in-bed member must not trigger stranded recovery");
            Require(!ShouldRecoverStrandedIsland(false,2,false,false),"in-cage member must not trigger stranded recovery");
            Require(!ShouldRecoverStrandedIsland(true,0,false,false),"mid-flight member must not trigger stranded recovery");
            Require(!ShouldRecoverStrandedIsland(false,0,true,false),"member with primary currentFace does not recover");
            Require(!ShouldRecoverStrandedIsland(false,0,false,true),"member whose nearest face is already primary does not recover");
        }

        CheckTurnSupport();
        std::puts("PASS turn contacts: measured heights, shape, layer, slope, primary face, gaps, invalid hits and retry bound");
        std::puts("PASS: empty interior requires native collection evidence; geometry, nonzero results, invalid counts and incomplete evidence reject");
        std::puts("DeckCharacterPolicyTests passed: pending paths, actor eligibility, moved platform, fallen/off-edge and nonfinite endpoints");
    }
    catch(const std::exception& e) { std::puts(e.what()); return 1; }
    return 0;
}
