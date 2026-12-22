// SPDX-License-Identifier: GPL-3.0-or-later
#include "PassengerTransfer.h"
#include <cstdio>
#include <limits>
#include <stdexcept>
using MovementControls::Vector;
void Check(bool c, const char* name) { if (!c) throw std::runtime_error(name); }
bool Near(const Vector& a, const Vector& b) { const Vector d=a-b; return d.dot(d)<1e-8; }
int main()
{
    try
    {
        Check(PassengerTransfer::Eligible(true,true,false,false,false), "standing player passenger accepted");
        Check(!PassengerTransfer::Eligible(true,false,false,false,false), "ground character below platform excluded");
        Check(!PassengerTransfer::Eligible(false,true,false,false,false), "non-player excluded");
        Check(!PassengerTransfer::Eligible(true,true,true,false,false), "dead excluded");
        Check(!PassengerTransfer::Eligible(true,true,false,true,false), "carried excluded");
        Check(!PassengerTransfer::Eligible(true,true,false,false,true), "ragdoll excluded");
        const Vector platform(-31035,1708,13933), person(-31020,1712,13940);
        Vector next;
        Check(PassengerTransfer::Destination(person,platform,platform+Vector(50,0,-100),next) &&
            Near(next,person+Vector(50,0,-100)), "horizontal transfer preserves local position");
        Check(PassengerTransfer::Destination(person,platform,platform+Vector(0,80,0),next) &&
            Near(next,person+Vector(0,80,0)), "airborne transfer uses full height delta");
        const Vector first=next;
        Check(PassengerTransfer::Destination(first,platform+Vector(0,80,0),platform,next) &&
            Near(next,person), "reset transfers back without accumulated offset");
        Check(PassengerTransfer::Destination(person,platform,platform,next) && Near(next,person), "no delta leaves passenger unchanged");
        Check(!PassengerTransfer::Dropped(person,person), "stable passenger is not a drop");
        Check(PassengerTransfer::Dropped(person-Vector(0,30,0),person), "detect post-release drop without correcting it");
        next=person;
        Check(!PassengerTransfer::Destination(person,platform,Vector(0,std::numeric_limits<double>::infinity(),0),next)
            && Near(next,person), "invalid destination leaves result unchanged");
        Check(PassengerTransfer::NavigationMatches(true,true,true,person,person), "accept verified platform navigation face");
        Check(PassengerTransfer::NavigationMatches(true,false,false,person,person), "accept nearby exterior walkable surface");
        Check(!PassengerTransfer::NavigationMatches(false,true,true,person,person), "cached support cannot substitute for valid navigation key");
        Check(!PassengerTransfer::NavigationMatches(true,false,true,person,person), "reject another building interior");
        Check(!PassengerTransfer::NavigationMatches(true,true,true,person,person-Vector(0,70,0)), "reject ground navigation below airborne deck");
        std::puts("PASS: passenger membership, relative offsets, reset, invalid input, drop detection and navigation evidence including airborne-ground rejection.");
        return 0;
    }
    catch(const std::exception& e) { std::fprintf(stderr,"FAIL: %s\n",e.what()); return 1; }
}
