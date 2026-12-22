// SPDX-License-Identifier: GPL-3.0-or-later
#include <cstddef>
#include "NativeColliderState.h"
#include <cstdio>
#include <stdexcept>
static void Require(bool ok,const char* reason) { if(!ok) throw std::runtime_error(reason); }
int main()
{
    try
    {
        NativeColliderState::LoadedArray hull;
        hull.staticCollider=true; hull.constructionPending=true;
        hull.capacity=10; hull.pointersAvailable=true;
        Require(hull.rejection()!=NULL,"unloaded construction admitted");
        // Simulate native successful load: actors populated, params consumed,
        // loaded flag published. This is the real lifetime missed in0.0.30.
        hull.count=5; hull.constructionPending=false; hull.loaded=true;
        Require(hull.rejection()==NULL,"native loaded collider rejected after params were freed");
        hull.constructionPending=true;
        Require(hull.rejection()!=NULL,"transitional retained parameters admitted");
        hull.constructionPending=false; hull.count=0;
        Require(hull.rejection()==NULL,"valid loaded zero-actor part rejected");
        hull.capacity=0; hull.pointersAvailable=false;
        Require(hull.rejection()==NULL,"empty unallocated array rejected");
        hull.count=1;
        Require(hull.rejection()!=NULL,"actor count beyond zero capacity admitted");
        hull.capacity=10;
        Require(hull.rejection()!=NULL,"nonempty array without storage admitted");
        hull.pointersAvailable=true; hull.count=11;
        Require(hull.rejection()!=NULL,"actor count beyond capacity admitted");
        hull.count=65; hull.capacity=100;
        Require(hull.rejection()!=NULL,"actor limit bypassed");
        hull.count=1; hull.capacity=65537;
        Require(hull.rejection()!=NULL,"invalid allocation capacity admitted");
        hull.capacity=10; hull.staticCollider=false;
        Require(hull.rejection()!=NULL,"dynamic collider admitted");
        hull.staticCollider=true; hull.loaded=false;
        Require(hull.rejection()!=NULL,"unloaded collider with actor storage admitted");
        std::puts("PASS: native load consumes parameters; loaded/empty actor arrays accepted, transitional/unloaded/dynamic/malformed states rejected");
    }
    catch(const std::exception& e) { std::puts(e.what()); return 1; }
    return 0;
}
