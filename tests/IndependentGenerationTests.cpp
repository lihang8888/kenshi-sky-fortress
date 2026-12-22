// SPDX-License-Identifier: GPL-3.0-or-later
#include "IndependentGeneration.h"
#include <cstdio>
#include <stdexcept>
using namespace IndependentGeneration;
void Check(bool value,const char* message) { if(!value) throw std::runtime_error(message); }
struct Shape { int root; };
struct Owned { bool operator()(Shape* s) const { return s->root==118; } };
int main()
{
    try
    {
        Shape deck={118},ramp={118},terrain={0},house={201},character={9};
        Shape* shapes[]={&terrain,&deck,&house,NULL,&ramp,&character};
        Check(KeepOwned(shapes,6,Owned())==2 && shapes[0]==&deck && shapes[1]==&ramp,
            "keep all exact-root deck/ramp shapes; exclude terrain, neighbouring buildings and characters");
        Check(terrain.root==0 && house.root==201 && character.root==9,"filter does not mutate physical objects");
        Check(KeepOwned<Shape,Owned>(NULL,0,Owned())==0 && KeepOwned<Shape,Owned>(NULL,3,Owned())==-1,
            "empty query accepted; invalid storage rejected");
        Shape* publicShapes[]={&terrain,&deck,&house,NULL,&ramp,&character};
        Check(ExcludeOwned(publicShapes,6,Owned())==3 && publicShapes[0]==&terrain && publicShapes[1]==&house && publicShapes[2]==&character,
            "exclude all owned deck/ramp shapes from public navmesh query while retaining terrain, houses and characters");
        Check(ExcludeOwned<Shape,Owned>(NULL,0,Owned())==0 && ExcludeOwned<Shape,Owned>(NULL,3,Owned())==-1,
            "empty exclude query accepted; invalid exclude storage rejected");
        void* carvers[2]={&deck,&house}; Array array={carvers,2,8};
        Check(Valid(array),"native carver header valid");
        {
            WithoutCarvers scope(array); Check(!array.data && array.count==0,"generation cannot see interior carvers");
            { WithoutCarvers nested(array); Check(array.count==0,"nested scopes remain empty"); }
            Check(array.count==0,"inner scope does not restore outer native array early");
        }
        Check(array.data==carvers && array.count==2 && array.capacityAndFlags==8 && carvers[1]==&house,
            "restore original storage, count, capacity and references after generation");
        try { WithoutCarvers scope(array); throw std::runtime_error("generation failure"); }
        catch(const std::runtime_error&) {}
        Check(array.data==carvers && array.count==2 && array.capacityAndFlags==8,"exception restores original native settings");
        Array invalid={NULL,2,8}; Check(!Valid(invalid),"reject carver metadata with missing storage");
        std::puts("PASS: exact-root deck/ramp isolation, terrain/neighbour exclusion, query bounds, temporary carver detachment, nested/exception restoration and unchanged native references.");
        return 0;
    }
    catch(const std::exception& error) { std::fprintf(stderr,"FAIL: %s\n",error.what()); return 1; }
}
