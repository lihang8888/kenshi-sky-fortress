// SPDX-License-Identifier: GPL-3.0-or-later
#include <cassert>
#include <iostream>
#include "DeckDiagnosticsPolicy.h"

int main()
{
    DeckDiagnostics::State state;
    assert(!state.hasMissingWarning());
    assert(!state.hasActiveAlert());
    assert(!state.hasAnyAbnormal());
    assert(!state.showExpandAlertBadge(false));
    assert(!state.showExpandAlertBadge(true));

    // Recording non-fatal unsupported child collider informs abnormal diagnostics without raising HUD alert.
    state.recordUnsupported("12840-nodes_otto.mod", "collider_not_loaded");
    state.recordUnsupported("12840-nodes_otto.mod", "collider_not_loaded");
    state.recordUnsupported("5433-lights_otto.mod", "collider_not_loaded");
    assert(state.unsupported.size() == 2);
    assert(state.unsupported[0].count == 2);
    assert(state.unsupported[1].count == 1);
    assert(state.hasAnyAbnormal());
    assert(!state.hasMissingWarning());
    assert(!state.hasActiveAlert());
    assert(!state.showExpandAlertBadge(false));

    // Missing buildings after load trigger active alert and collapsed-bar badge.
    std::vector<DeckDiagnostics::MissingBuildingEntry> items;
    DeckDiagnostics::MissingBuildingEntry a;
    a.uid = "3346-zone22.25-INGAME";
    a.templateID = "5000358-Forgotten Buildings.mod";
    a.sourceMod = "Forgotten Buildings.mod";
    a.lx = 516.0; a.ly = 14.5; a.lz = 616.0;
    items.push_back(a);
    DeckDiagnostics::MissingBuildingEntry b = a;
    b.uid = "3348-zone22.25-INGAME";
    items.push_back(b);

    state.setLoadMissing(3, items, true);
    assert(state.missingTotal == 3);
    assert(state.missing.size() == 2);
    assert(state.missingMods.size() == 1);
    assert(state.backupCopied);
    assert(state.hasMissingWarning());
    assert(state.hasActiveAlert());
    assert(state.hasAnyAbnormal());
    assert(state.showExpandAlertBadge(false));
    assert(!state.showExpandAlertBadge(true));

    // Dismissing silences HUD alert badge while preserving abnormal details for the diagnostics window.
    state.dismissWarning();
    assert(!state.hasActiveAlert());
    assert(!state.showExpandAlertBadge(false));
    assert(state.hasMissingWarning());
    assert(state.hasAnyAbnormal());

    // Reconciling down to zero missing buildings clears warning, alert, mod list and dismissed flag.
    std::vector<DeckDiagnostics::MissingBuildingEntry> emptyItems;
    state.setLoadMissing(0, emptyItems, true);
    assert(state.missingTotal == 0);
    assert(state.missing.empty());
    assert(state.missingMods.empty());
    assert(!state.warningDismissed);
    assert(!state.hasMissingWarning());
    assert(!state.hasActiveAlert());
    assert(!state.showExpandAlertBadge(false));
    assert(!state.hasAnyAbnormal());

    // Coverage gap marks abnormal without triggering missing-building alert.
    state.clear();
    assert(!state.hasAnyAbnormal());
    state.setNavCoverageMissing(4);
    assert(state.hasAnyAbnormal());
    assert(!state.hasActiveAlert());

    state.clear();
    assert(!state.hasAnyAbnormal());
    assert(!state.hasMissingWarning());
    assert(!state.hasActiveAlert());

    std::cout << "PASS: DeckDiagnosticsPolicyTests\n";
    return 0;
}
