// SPDX-License-Identifier: GPL-3.0-or-later
#include "DeckProbe.h"
#include "fixtures/NativeDeck021.h"
#include <cstdio>
#include <stdexcept>
using namespace DeckProbe;
void Check(bool ok,const char* why) { if(!ok) throw std::runtime_error(why); }
int main()
{
    try
    {
        IndependentDeck::Mesh mesh;
        Check(IndependentDeck::Copy(NativeDeckFixture::Mesh(),NativeDeckFixture::Origin(),mesh),"real fixture parses");
        const Vector shift=DisjointShift(mesh);
        Check(shift.finite() && shift.x>400 && shift.y==50,"private move spans beyond the full deck bounds");
        Route path; path.status=1; path.startKey=10; path.goalKey=13;
        const Vector a(0,50,237),b(-74,48,-140);
        path.points.push_back(a); path.points.push_back(Vector(0,48,180)); path.points.push_back(b);
        path.valid=ValidateRoute(path,a,b);
        Check(path.valid,"native complete path must preserve start/end positions");
        Route moved=path;
        for(size_t i=0;i<moved.points.size();++i) moved.points[i]=moved.points[i]+shift;
        moved.valid=ValidateRoute(moved,a+shift,b+shift);
        Check(TranslatedRoute(path,moved,shift),"translated native query endpoints match actual instance shift");
        Check(!TranslatedRoute(path,path,shift),"unchanged path at old coordinates cannot certify instance movement");
        moved.points.back().y+=5; moved.valid=ValidateRoute(moved,a+shift,b+shift);
        Check(!moved.valid && !TranslatedRoute(path,moved,shift),"wrong floor or displaced endpoint fails native route acceptance");
        path.status=2; Check(!ValidateRoute(path,a,b),"partial native paths do not count as success");
        path.status=1; path.startKey=~0U; Check(!ValidateRoute(path,a,b),"missing native start face fails");
        path.startKey=10; path.points.clear(); path.corridorEdges=5;
        Check(!ValidateRoute(path,a,b),"native success with a corridor but no point output must not bypass endpoint verification");
        Check(State(true,false)==FAILED && State(false,false)==NOT_RUN && State(true,true)==PASSED,
            "failed first stage and skipped dependent stages must have distinct visible states");
        Check(State(false,true)==NOT_RUN,"a stale success flag cannot label an unexecuted stage as passed");
        Result result; result.requested=true; result.staticPaths=result.translatedQueries=result.restoredQueries=true;
        Check(result.queriesComplete() && !result.characterAttached,"private query success never implies actual character integration");
        result.error="native failure"; Check(!result.queriesComplete(),"native errors fail aggregate query result");
        std::puts("PASS: real fixture motion, native path status/endpoints, success-without-points rejection, skipped-vs-failed stages, translation, wrong floor, missing face and character-integration boundary."); return 0;
    }
    catch(const std::exception& e) { std::fprintf(stderr,"FAIL: %s\n",e.what()); return 1; }
}
