// SPDX-License-Identifier: GPL-3.0-or-later
#include "StationarySync.h"
#include "BuildingPlacement.h"
#include <cstdio>
#include <limits>
#include <stdexcept>

using namespace StationarySync;
void Check(bool condition, const char* name) { if (!condition) throw std::runtime_error(name); }

int main()
{
    try
    {
        CoverageReview review;
        std::vector<size_t> gap(1,7);
        Check(!review.sample(14,gap,true,true,true) && !review.sample(14,gap,true,true,true) &&
            review.sample(14,gap,true,true,true),"207 / 204 stable peripheral gap");
        Check(!review.sample(14,gap,false,true,true) && !review.sample(14,gap,true,true,true),
            "pending zone must restart review");
        Check(!review.sample(14,gap,true,false,true) && !review.sample(14,gap,true,true,false),
            "unverified destination or empty passenger set");
        for(size_t k=0;k<8;++k)
        {
            gap[0]=k;
            Check(!review.sample(14,gap,true,true,true),"moving gap");
        }
        gap.resize(4);
        for(int i=0;i<5;++i) Check(!review.sample(14,gap,true,true,true),"major coverage gaps");
        std::puts("PASS stable coverage review: small gap, changing samples, batch still running and missing passenger");
        // Regression: native outdoor creation derives Y from ground + saved offset.
        // The 0.0.5 trace requested 1708.4104 but recreated at 2508.4104.
        const double requestedY = 1708.4104;
        const double groundY = 1700.0;
        float offset = static_cast<float>(2508.4104 - groundY);
        const MovementControls::Vector requested(-31035.4648, requestedY, 13933.2402);
        MovementControls::Vector rebuilt(requested.x, groundY + offset, requested.z);
        Check(!BuildingPlacement::Matches(rebuilt, requested), "reproduce stale-offset rebound from game trace");
        Check(BuildingPlacement::HeightAboveGround(requestedY, groundY, offset), "prepare native creation offset");
        rebuilt.y = groundY + offset;
        Check(BuildingPlacement::Matches(rebuilt, requested), "creation preserves requested altitude after correction");
        const double slopes[] = { 1730.0, 1660.0, 100.0, groundY };
        for (int i = 0; i < 4; ++i)
        {
            Check(BuildingPlacement::HeightAboveGround(requestedY, slopes[i], offset), "prepare destination on changed ground/water level");
            rebuilt.y = slopes[i] + offset;
            Check(BuildingPlacement::Matches(rebuilt, requested), "horizontal movement preserves altitude across slopes");
        }
        Check(BuildingPlacement::HeightAboveGround(2508.4104, groundY, offset), "prepare reset altitude");
        rebuilt.y = groundY + offset;
        Check(BuildingPlacement::Matches(rebuilt, MovementControls::Vector(requested.x,2508.4104,requested.z)), "reset restores native height as well as graphics");
        offset = 7;
        Check(!BuildingPlacement::HeightAboveGround(requestedY, std::numeric_limits<double>::infinity(), offset) && offset == 7,
            "invalid terrain leaves placement state unchanged");
        Check(!BuildingPlacement::HeightAboveGround(std::numeric_limits<double>::quiet_NaN(), groundY, offset), "reject invalid height");
        Check(!BuildingPlacement::HeightAboveGround(1e300, groundY, offset), "reject unrepresentable offset");
        Check(!BuildingPlacement::Matches(requested, MovementControls::Vector(requested.x+1,requested.y,requested.z)), "detect horizontal reconstruction displacement too");

        Flow flow;
        Observation o;
        Check(flow.begin(), "begin reconstruction position regression");
        o.destroyed = o.physicsQuiet = true;
        Check(flow.tick(o,0.1) == REQUEST_CREATE, "submit reconstruction for position regression");
        o.created = o.physicalReady = true; o.positionMatches = false;
        Check(flow.tick(o,0.1) == NONE && flow.phase() == FAILED && !flow.begin(),
            "wrong-position creation fails instead of generating navigation/reporting completion");
        flow.clear(); o = Observation();
        Check(flow.begin() && !flow.begin(), "no overlapping rebuilds");
        Check(flow.tick(o, 0.1) == NONE && flow.phase() == DESTROYING, "wait for actual destroy callback");
        o.destroyed = true;
        Check(flow.tick(o, 0.1) == NONE, "wait for physics queue before creating");
        o.physicsQuiet = true;
        Check(flow.tick(o, 0.1) == REQUEST_CREATE && flow.phase() == CREATING, "request creation once after destruction");
        Check(flow.tick(o, 0.1) == NONE, "do not enqueue creation twice");
        o.created = o.physicalReady = true;
        Check(flow.tick(o, 0.1) == NONE && flow.phase() == PHYSICS, "wait after creation");
        o.physicsQuiet = false;
        for (int i=0; i<5; ++i) Check(flow.tick(o, 0.1) == NONE, "do not generate against pending colliders");
        o.physicsQuiet = true;
        Check(flow.tick(o, 0.1) == REQUEST_NAVIGATION && flow.phase() == NAVIGATION, "submit navigation after physics settles");
        o.navigationBusy = true;
        for (int i=0; i<30; ++i) Check(flow.tick(o, 0.1) == NONE && flow.busy(), "wait while generation active");
        o.navigationBusy = false;
        for (int i=0; i<8; ++i) flow.tick(o, 0.1);
        Check(flow.phase() == COMPLETE && !flow.busy(), "finish after observed idle interval");
        Check(flow.begin(), "can explicitly rebuild again after completion");

        flow.clear(); o = Observation(); flow.begin();
        o.created = o.physicalReady = o.physicsQuiet = true;
        Check(flow.tick(o, 1) == NONE && flow.phase() == DESTROYING,
            "creation without teardown acknowledgement does not advance");
        o.destroyed = true;
        flow.tick(o, 0.1);
        flow.tick(o, 0.1); flow.tick(o, 0.1);
        Check(flow.phase() == NAVIGATION, "reach navigation for pause/timeout test");
        o.paused = true;
        for (int i=0; i<100; ++i) flow.tick(o, 1);
        Check(flow.phase() == NAVIGATION, "paused idle interval cannot report completion");
        o.paused = false; o.physicalReady = false;
        for (int i=0; i<91; ++i) flow.tick(o, 1);
        Check(flow.phase() == FAILED, "lost physical readiness cannot silently complete");

        flow.clear(); o = Observation(); o.paused = true;
        Check(flow.begin(), "start paused test");
        for (int i=0; i<100; ++i) flow.tick(o, 1);
        Check(flow.phase() == DESTROYING, "paused simulation does not cause timeout");
        o.destroyed = o.created = o.physicalReady = o.physicsQuiet = true;
        Check(flow.tick(o, 0.1) == NONE && flow.phase() == PHYSICS, "accept engine auto-recreation without duplicate request");

        flow.clear(); o=Observation(); flow.begin(); o.createFailed=true;
        flow.tick(o,0.1);
        Check(flow.phase()==FAILED && !flow.begin(), "failed creation blocks blind retries");
        flow.clear(); o=Observation(); flow.begin(); o.targetValid=false;
        flow.tick(o,0.1);
        Check(flow.phase()==FAILED, "invalidated target aborts instead of using cached pointer");
        flow.clear(); o=Observation(); flow.begin();
        for (int i=0;i<31;++i) flow.tick(o,1);
        Check(flow.phase()==FAILED && flow.tick(o,1)==NONE, "bounded timeout and no late actions");
        flow.clear(); Check(flow.begin(), "world reset clears failure latch");
        std::puts("PASS: native height reconstruction regression, slopes/water/reset, position rejection, staged sync, queues, pause, timeout and retry rules.");
        return 0;
    }
    catch (const std::exception& e) { std::fprintf(stderr,"FAIL: %s\n",e.what()); return 1; }
}
