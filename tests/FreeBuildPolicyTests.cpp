// SPDX-License-Identifier: GPL-3.0-or-later
#include <cassert>
#include <cmath>
#include <iostream>
#include <limits>
#include "FreeBuildPolicy.h"

int main()
{
    FreeBuildPolicy::Config defCfg;
    assert(defCfg.unlockAllBuildings);
    assert(defCfg.unlockAllTechLevels);
    assert(defCfg.unlockAllResearch);
    assert(defCfg.zeroResearchCost);
    assert(defCfg.zeroBuildMaterials);
    assert(fabs(defCfg.buildSpeedMult - 5.0f) < 1e-6f);
    assert(defCfg.logEnabled);

    assert(fabs(FreeBuildPolicy::SanitizeBuildSpeedMult(-1.0f) - 5.0f) < 1e-6f);
    assert(fabs(FreeBuildPolicy::SanitizeBuildSpeedMult(0.0f) - 5.0f) < 1e-6f);
    assert(fabs(FreeBuildPolicy::SanitizeBuildSpeedMult(0.01f) - 0.1f) < 1e-6f);
    assert(fabs(FreeBuildPolicy::SanitizeBuildSpeedMult(120.0f) - 50.0f) < 1e-6f);
    assert(fabs(FreeBuildPolicy::SanitizeBuildSpeedMult(std::numeric_limits<float>::quiet_NaN()) - 5.0f) < 1e-6f);
    assert(fabs(FreeBuildPolicy::SanitizeBuildSpeedMult(8.5f) - 8.5f) < 1e-6f);

    assert(!FreeBuildPolicy::IsPlayerBuildable(true, true, true, false));
    assert(!FreeBuildPolicy::IsPlayerBuildable(true, true, false, true));
    assert(!FreeBuildPolicy::IsPlayerBuildable(false, false, false, false));
    assert(FreeBuildPolicy::IsPlayerBuildable(true, false, false, false));
    assert(FreeBuildPolicy::IsPlayerBuildable(false, true, false, false));

    assert(FreeBuildPolicy::ShouldForceHammerConstruction(true, 0, true));
    assert(!FreeBuildPolicy::ShouldForceHammerConstruction(false, 0, true));
    assert(!FreeBuildPolicy::ShouldForceHammerConstruction(true, 1, true));
    assert(!FreeBuildPolicy::ShouldForceHammerConstruction(true, 0, false));

    assert(!FreeBuildPolicy::ShouldZeroResearchLevel(true));
    assert(FreeBuildPolicy::ShouldZeroResearchLevel(false));
    assert(FreeBuildPolicy::ComputeMaxTechLevel(0, false, 0) == 6);
    assert(FreeBuildPolicy::ComputeMaxTechLevel(6, true, 5) == 6);
    assert(FreeBuildPolicy::ComputeMaxTechLevel(6, true, 7) == 8);
    assert(FreeBuildPolicy::ComputeMaxTechLevel(6, false, 12) == 6);
    assert(FreeBuildPolicy::EffectiveTechLevel(1, 6, true) == 6);
    assert(FreeBuildPolicy::EffectiveTechLevel(8, 6, true) == 8);
    assert(FreeBuildPolicy::EffectiveTechLevel(1, 6, false) == 1);

    assert(FreeBuildPolicy::ShouldAutoCompleteResearch(true, false));
    assert(!FreeBuildPolicy::ShouldAutoCompleteResearch(true, true));
    assert(!FreeBuildPolicy::ShouldAutoCompleteResearch(false, false));
    assert(!FreeBuildPolicy::ShouldAutoCompleteResearch(false, true));

    FreeBuildPolicy::Config parsed;
    const std::string ini =
        "\xEF\xBB\xBF# comment\n"
        "[General]\n"
        "UnlockAllBuildings = 0\n"
        "UnlockAllTechLevels = false\n"
        "UnlockAllResearch = 0\n"
        "ZeroResearchCost = true\n"
        "ZeroBuildMaterials = yes\n"
        "BuildSpeedMult = 12.5\n"
        "LogEnabled = off\n";
    FreeBuildPolicy::ParseSettingsText(ini, parsed);
    assert(!parsed.unlockAllBuildings);
    assert(!parsed.unlockAllTechLevels);
    assert(!parsed.unlockAllResearch);
    assert(parsed.zeroResearchCost);
    assert(parsed.zeroBuildMaterials);
    assert(fabs(parsed.buildSpeedMult - 12.5f) < 1e-6f);
    assert(!parsed.logEnabled);

    FreeBuildPolicy::ParseSettingsText("UnlockAllResearch = 1\n", parsed);
    assert(parsed.unlockAllResearch);

    std::cout << "PASS: FreeBuildPolicy\n";
    return 0;
}
