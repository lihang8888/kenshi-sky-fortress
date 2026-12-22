// SPDX-License-Identifier: GPL-3.0-or-later
#include "AutoSync.h"
#include <cstdio>
#include <stdexcept>
void Check(bool c, const char* message) { if (!c) throw std::runtime_error(message); }
int main()
{
    try
    {
        AutoSync::Scheduler s;
        Check(s.enabled() && !s.pending(), "enabled by default without unsolicited rebuild");
        s.moved(); Check(!s.tick(0.5,false,true), "wait for quiet interval");
        s.moved(); Check(!s.tick(0.5,false,true), "subsequent clicks restart interval");
        Check(s.tick(0.31,false,true) && !s.pending(), "coalesce moves into one dispatch");
        Check(!s.tick(1,false,true), "no repeated rebuild without new movement");
        s.moved();
        for(int i=0;i<100;++i) Check(!s.tick(1,true,true), "paused adjustments do not start reconstruction");
        Check(s.pending() && !s.tick(0.5,false,true), "wait after resuming");
        Check(!s.tick(0.4,false,false) && s.pending(), "busy engine retains request");
        Check(s.tick(0.01,false,true), "dispatch once engine is ready");
        s.moved(); s.cancel(); Check(!s.tick(1,false,true), "manual sync or target reset cancels duplicate");
        s.enable(false); s.moved(); Check(!s.pending() && !s.tick(1,false,true), "disabled mode remains manual");
        s.enable(true); Check(!s.tick(1,false,true), "enabling does not rebuild unmodified target");
        s.moved(); s.cancel(); Check(s.enabled(), "world reset clears queue but preserves preference");
        std::puts("PASS: automatic sync debounce, paused edits, engine busy gate, single dispatch, manual cancel and toggle.");
        return 0;
    }
    catch(const std::exception& e) { std::fprintf(stderr,"FAIL: %s\n",e.what()); return 1; }
}
