// SPDX-License-Identifier: GPL-3.0-or-later
#include "DeckMoveIntent.h"
#include <stdexcept>
#include <cstdio>
#include <limits>
using namespace DeckMoveIntent;
void Check(bool b,const char* s) { if(!b) throw std::runtime_error(s); }
bool Near(const Vector& a,const Vector& b) { const Vector d=a-b; return d.dot(d)<1e-10; }
int main()
{
    try
    {
        const Vector base(-31115.5,1758.41,13853.2),goal(-31090,1805.93,13910);
        Intent intent; Vector result;
        Check(!intent.destination(base,result),"no cached destination is invented for idle characters");
        Check(intent.record(goal,base) && intent.matches(goal),"actual single player order captured");
        Check(intent.destination(base+Vector(90,40,-80),result) && Near(result,goal+Vector(90,40,-80)),"goal follows full platform translation");
        Check(intent.destination(base+Vector(20,10,0),result) && Near(result,goal+Vector(20,10,0)),"consecutive moves do not compound goal offset");
        Check(intent.record(goal+Vector(5,30,0),base+Vector(0,30,0)) && intent.destination(base+Vector(10,40,0),result) && Near(result,goal+Vector(15,40,0)),"latest command issued mid-transport uses platform pose at that instant");
        Check(!intent.matches(goal),"superseding native order prevents old goal replay");
        Check(CanResume(true,true,true,true),"all conditions allow one ordinary deck move");
        for(int i=0;i<4;++i)
        { bool b[4]={true,true,true,true}; b[i]=false; Check(!CanResume(b[0],b[1],b[2],b[3]),"stopped/replaced/job/unsupported orders must not resume"); }
        Check(!NeedsTeleport(goal,goal) && !NeedsTeleport(goal+Vector(0,0.005,0),goal),"verified final handoff does not stop an already positioned passenger again");
        Check(NeedsTeleport(goal-Vector(0,100,0),goal),"load recovery or displaced passenger still requires relocation");
        Check(Recent(3,0xFFFFFFFEU) && !Recent(6000,0),"short handoff window handles clock wrap and expires");
        intent.clear(); Check(!intent.matches(goal) && !intent.destination(base,result),"stop cancels intent");
        Check(!intent.record(Vector(0,std::numeric_limits<double>::infinity(),0),base),"invalid latest command cannot leave old intent active");
        std::puts("PASS: deck order rebasing, latest command, stop/replacement, strict resume eligibility, redundant teleport suppression and bounded handoff window.");
        return 0;
    }
    catch(const std::exception& e) { std::fprintf(stderr,"FAIL: %s\n",e.what()); return 1; }
}
