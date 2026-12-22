// SPDX-License-Identifier: GPL-3.0-or-later
#include "VehicleHotkeys.h"
#include <cstdio>
#include <stdexcept>

static void Check(bool ok, const char* msg) { if(!ok) throw std::runtime_error(msg); }

int main()
{
    try
    {
        using namespace VehicleHotkeys;
        Binding toggle = DefaultToggleDrive();
        Binding focus = DefaultFocusShip();
        Check(toggle.keyCode == 0x22 && toggle.vkCode == 0x47 && !toggle.ctrl && !toggle.shift && !toggle.alt && toggle.label == L"G", "default toggle");
        Check(focus.keyCode == 0x22 && focus.vkCode == 0x47 && focus.ctrl && !focus.shift && !focus.alt && focus.label == L"Ctrl+G", "default focus");

        // Exact modifier matching: Ctrl+G must NOT trigger bare G toggle!
        Check(Matches(toggle, true, false, false, false), "bare G matches toggle");
        Check(!Matches(toggle, true, true, false, false), "Ctrl+G leaked to bare G toggle");
        Check(Matches(focus, true, true, false, false), "Ctrl+G matches focus");
        Check(!Matches(focus, true, false, false, false), "bare G leaked to Ctrl+G focus");

        // Edge + sub-frame tap + modifier-release safety
        Check(ShouldTrigger(toggle, true, false, false, false, false, false), "held frame 1 triggers");
        Check(!ShouldTrigger(toggle, true, false, true, false, false, false), "held frame 2 suppressed");
        Check(ShouldTrigger(toggle, false, true, false, false, false, false), "sub-frame quick tap triggers once");
        Check(!ShouldTrigger(toggle, false, false, false, false, false, false), "idle background/non-tapped skipped");
        Check(!ShouldTrigger(toggle, true, false, true, false, false, false), "Ctrl+G releasing Ctrl first does not leak bare G");
        Check(ShouldTrigger(focus, true, false, false, true, false, false), "Ctrl+G held frame 1 triggers focus");

        Binding b;
        Check(Parse(L" ctrl + shift + k ", b) && b.keyCode == 0x25 && b.vkCode == 0x4B && b.ctrl && b.shift && !b.alt && b.label == L"Ctrl+Shift+K", "parse ctrl+shift+k");
        Check(Parse(L"alt+home", b) && b.keyCode == 0xC7 && b.vkCode == 0x24 && !b.ctrl && !b.shift && b.alt && b.label == L"Alt+Home", "parse alt+home");
        Check(Parse(L"F6", b) && b.keyCode == 0x40 && b.vkCode == 0x75 && b.label == L"F6", "parse F6");
        Check(Parse(L"backslash", b) && b.keyCode == 0x2B && b.vkCode == 0xDC && b.label == L"\\", "parse backslash");
        Check(Parse(L"]", b) && b.keyCode == 0x1B && b.vkCode == 0xDD && b.label == L"]", "parse bracket");
        Check(!Parse(L"", b) && !Parse(L"Win+G", b) && !Parse(L"Ctrl+", b) && !Parse(L"UnknownKey", b), "invalid inputs rejected");
        std::puts("PASS VehicleHotkeys: defaults, modifier exclusivity, parsing and invalid fallback");
        return 0;
    }
    catch(const std::exception& e)
    {
        std::printf("FAIL VehicleHotkeys: %s\n", e.what());
        return 1;
    }
}
