// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <cctype>
#include <cstdlib>
#include <string>

namespace FreeBuildPolicy
{
    struct Config
    {
        bool unlockAllBuildings;
        bool unlockAllTechLevels;
        bool unlockAllResearch;
        bool zeroResearchCost;
        bool zeroBuildMaterials;
        float buildSpeedMult;
        bool logEnabled;

        Config()
            : unlockAllBuildings(true)
            , unlockAllTechLevels(true)
            , unlockAllResearch(true)
            , zeroResearchCost(true)
            , zeroBuildMaterials(true)
            , buildSpeedMult(5.0f)
            , logEnabled(true)
        {
        }
    };

    inline bool IsFiniteFloat(float v)
    {
        return v == v && (v - v) == 0.0f;
    }

    inline float SanitizeBuildSpeedMult(float v)
    {
        if(!IsFiniteFloat(v) || v <= 0.0f) return 5.0f;
        if(v < 0.1f) return 0.1f;
        if(v > 50.0f) return 50.0f;
        return v;
    }

    inline bool IsPlayerBuildable(bool hasNonEmptyCategory, bool referencedByResearch, bool isNode, bool isDoor)
    {
        if(isNode || isDoor) return false;
        return hasNonEmptyCategory || referencedByResearch;
    }

    inline bool ShouldForceHammerConstruction(bool wasZeroedByMod, unsigned int matsCount, bool isComplete)
    {
        return wasZeroedByMod && matsCount == 0 && isComplete;
    }

    inline bool ShouldZeroResearchLevel(bool isLevelUpgrade)
    {
        return !isLevelUpgrade;
    }

    inline bool ShouldAutoCompleteResearch(bool unlockAllResearch, bool isRemoved)
    {
        return unlockAllResearch && !isRemoved;
    }

    inline int ComputeMaxTechLevel(int currentMax, bool isLevelUpgrade, int researchLevel)
    {
        int out = currentMax < 6 ? 6 : currentMax;
        if(isLevelUpgrade && researchLevel >= 0 && researchLevel < 100 && researchLevel + 1 > out)
            out = researchLevel + 1;
        return out;
    }

    inline int EffectiveTechLevel(int currentLevel, int maxUnlockedLevel, bool unlockAllTechLevels)
    {
        return (unlockAllTechLevels && maxUnlockedLevel > currentLevel) ? maxUnlockedLevel : currentLevel;
    }

    inline std::string TrimAscii(const std::string& s)
    {
        size_t a = 0;
        while(a < s.size() && (s[a] == ' ' || s[a] == '\t' || s[a] == '\r' || s[a] == '\n')) ++a;
        size_t b = s.size();
        while(b > a && (s[b - 1] == ' ' || s[b - 1] == '\t' || s[b - 1] == '\r' || s[b - 1] == '\n')) --b;
        return s.substr(a, b - a);
    }

    inline std::string LowerAscii(const std::string& s)
    {
        std::string out(s);
        for(size_t i = 0; i < out.size(); ++i)
            out[i] = static_cast<char>(std::tolower(static_cast<unsigned char>(out[i])));
        return out;
    }

    inline bool ParseBoolValue(const std::string& v, bool fallback)
    {
        const std::string lv = LowerAscii(TrimAscii(v));
        if(lv == "1" || lv == "true" || lv == "yes" || lv == "on") return true;
        if(lv == "0" || lv == "false" || lv == "no" || lv == "off") return false;
        return fallback;
    }

    inline void ParseSettingsText(const std::string& text, Config& cfg)
    {
        size_t start = 0;
        // Strip optional UTF-8 BOM
        if(text.size() >= 3 &&
            static_cast<unsigned char>(text[0]) == 0xEF &&
            static_cast<unsigned char>(text[1]) == 0xBB &&
            static_cast<unsigned char>(text[2]) == 0xBF)
            start = 3;

        while(start < text.size())
        {
            size_t end = text.find('\n', start);
            if(end == std::string::npos) end = text.size();
            std::string line = TrimAscii(text.substr(start, end - start));
            start = (end < text.size()) ? (end + 1) : text.size();

            if(line.empty() || line[0] == '#' || line[0] == ';' || line[0] == '[') continue;
            const size_t eq = line.find('=');
            if(eq == std::string::npos) continue;
            const std::string key = LowerAscii(TrimAscii(line.substr(0, eq)));
            const std::string val = TrimAscii(line.substr(eq + 1));

            if(key == "unlockallbuildings") cfg.unlockAllBuildings = ParseBoolValue(val, cfg.unlockAllBuildings);
            else if(key == "unlockalltechlevels") cfg.unlockAllTechLevels = ParseBoolValue(val, cfg.unlockAllTechLevels);
            else if(key == "unlockallresearch") cfg.unlockAllResearch = ParseBoolValue(val, cfg.unlockAllResearch);
            else if(key == "zeroresearchcost") cfg.zeroResearchCost = ParseBoolValue(val, cfg.zeroResearchCost);
            else if(key == "zerobuildmaterials") cfg.zeroBuildMaterials = ParseBoolValue(val, cfg.zeroBuildMaterials);
            else if(key == "buildspeedmult")
            {
                const float parsed = static_cast<float>(std::atof(val.c_str()));
                if(parsed > 0.0f) cfg.buildSpeedMult = SanitizeBuildSpeedMult(parsed);
            }
            else if(key == "logenabled") cfg.logEnabled = ParseBoolValue(val, cfg.logEnabled);
        }
    }
}
