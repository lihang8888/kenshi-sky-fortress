// SPDX-License-Identifier: GPL-3.0-or-later
#define WIN32_LEAN_AND_MEAN
#include <Windows.h>
#include <core/Functions.h>
#include <kenshi/Globals.h>
#include <kenshi/GameWorld.h>
#include <kenshi/GameData.h>
#include <kenshi/GameDataManager.h>
#include <kenshi/PlayerInterface.h>
#include <kenshi/Building/Building.h>
#include <kenshi/Enums.h>
#include <kenshi/util/lektor.h>
#include "FreeBuildPolicy.h"
#include <cstdio>
#include <cstring>
#include <fstream>
#include <set>
#include <sstream>
#include <string>

namespace
{
    typedef void (*PostProcessDatasFn)(GameDataManager* self);
    typedef void (*ConstructionSetupFn)(Building::ConstructionState* self, GameData* buildingdata);
    typedef void (*PlayerResetFn)(PlayerInterface* self);
    typedef void (__fastcall *ResearchVoidFn)(void* self);
    typedef void (__fastcall *ResearchLoadFn)(void* self, GameData* data);
    typedef void (__fastcall *ResearchDataFn)(void* self, GameData* data);
    typedef void* (__fastcall *FinishedSetInsertFn)(void* setPtr, void* outPair, GameData** keyPtr, GameData*** argPtr);
    typedef int (__fastcall *ResearchNeedsBenchFn)(void* self, GameData* data);
    typedef bool (__fastcall *ResearchIsFinishedFn)(void* self, GameData* data);

    PostProcessDatasFn g_postProcessOriginal = NULL;
    ConstructionSetupFn g_constructionSetupOriginal = NULL;
    PlayerResetFn g_playerResetOriginal = NULL;
    ResearchVoidFn g_researchResetOriginal = NULL;
    ResearchVoidFn g_researchSetupOriginal = NULL;
    ResearchLoadFn g_researchLoadOriginal = NULL;
    ResearchVoidFn g_researchRefreshTechOriginal = NULL;
    ResearchNeedsBenchFn g_researchNeedsBenchOriginal = NULL;
    ResearchIsFinishedFn g_researchIsFinishedOriginal = NULL;
    ResearchVoidFn g_researchUpdateAllListFn = NULL;
    ResearchDataFn g_researchUpgradeShitFn = NULL;
    ResearchVoidFn g_researchCleanupQueueFn = NULL;
    ResearchVoidFn g_researchUpdateEnabledItemsFn = NULL;
    FinishedSetInsertFn g_finishedSetInsertFn = NULL;

    CRITICAL_SECTION g_lock;
    bool g_lockReady = false;
    bool g_patchedOnce = false;
    bool g_batchUnlockingResearch = false;
    int g_hammerLogCount = 0;
    int g_maxTechLevel = 6;
    FreeBuildPolicy::Config g_cfg;
    std::set<GameData*> g_zeroedBuildings;
    std::set<GameData*> g_levelUpgradeResearches;
    std::wstring g_modDir;
    std::wstring g_logPath;

    struct ScopeLock
    {
        explicit ScopeLock() { if(g_lockReady) EnterCriticalSection(&g_lock); }
        ~ScopeLock() { if(g_lockReady) LeaveCriticalSection(&g_lock); }
    };

    std::wstring GetModuleDirectory()
    {
        HMODULE mod = NULL;
        wchar_t path[MAX_PATH] = {0};
        if(GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
            reinterpret_cast<LPCWSTR>(&GetModuleDirectory), &mod) && mod &&
            GetModuleFileNameW(mod, path, MAX_PATH) > 0)
        {
            std::wstring full(path);
            const size_t slash = full.find_last_of(L"\\/");
            if(slash != std::wstring::npos) return full.substr(0, slash);
        }
        return L".";
    }

    void LogLine(const std::string& msg)
    {
        if(!g_cfg.logEnabled || g_logPath.empty()) return;
        FILE* fp = NULL;
        if(_wfopen_s(&fp, g_logPath.c_str(), L"a") == 0 && fp)
        {
            SYSTEMTIME st;
            GetLocalTime(&st);
            std::fprintf(fp, "%04u-%02u-%02u %02u:%02u:%02u.%03u | %s\n",
                st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond, st.wMilliseconds, msg.c_str());
            std::fclose(fp);
        }
    }

    void LoadConfig()
    {
        const std::wstring iniPath = g_modDir + L"\\settings.ini";
        std::ifstream in(iniPath.c_str(), std::ios::binary);
        if(!in) return;
        std::ostringstream buf;
        buf << in.rdbuf();
        FreeBuildPolicy::ParseSettingsText(buf.str(), g_cfg);
        g_cfg.buildSpeedMult = FreeBuildPolicy::SanitizeBuildSpeedMult(g_cfg.buildSpeedMult);
    }

    template<typename MemberPtr>
    intptr_t ResolveMethod(MemberPtr ptr, const char* label)
    {
        const intptr_t addr = KenshiLib::GetRealAddress(ptr);
        if(!addr)
        {
            std::ostringstream ev;
            ev << "ERROR: Failed to resolve method " << label;
            LogLine(ev.str());
        }
        return addr;
    }

    bool IsReadableRange(intptr_t addr, size_t len)
    {
        if(!addr || !len) return false;
        MEMORY_BASIC_INFORMATION mbi;
        if(!VirtualQuery(reinterpret_cast<const void*>(addr), &mbi, sizeof(mbi))) return false;
        if(mbi.State != MEM_COMMIT || (mbi.Protect & (PAGE_GUARD | PAGE_NOACCESS))) return false;
        const uintptr_t end = reinterpret_cast<uintptr_t>(mbi.BaseAddress) + mbi.RegionSize;
        return static_cast<uintptr_t>(addr) + len <= end;
    }

    bool VerifyCodeBytes(intptr_t addr, const unsigned char* expected, size_t len)
    {
        if(!expected || !IsReadableRange(addr, len)) return false;
        return std::memcmp(reinterpret_cast<const void*>(addr), expected, len) == 0;
    }

    intptr_t ResolveKenshiLibSymbol(HMODULE kenshiLib, const char* mangledName, const char* label)
    {
        if(!kenshiLib || !mangledName) return 0;
        void* stub = reinterpret_cast<void*>(GetProcAddress(kenshiLib, mangledName));
        if(!stub)
        {
            std::ostringstream ev;
            ev << "ERROR: Failed GetProcAddress for " << label << " (" << mangledName << ")";
            LogLine(ev.str());
            return 0;
        }
        const intptr_t addr = KenshiLib::GetRealAddress(stub);
        if(!addr)
        {
            std::ostringstream ev;
            ev << "ERROR: Failed GetRealAddress for " << label;
            LogLine(ev.str());
        }
        return addr;
    }

    bool GetBoolFlag(GameData* d, const std::string& key)
    {
        boost::unordered::unordered_map<std::string, bool, boost::hash<std::string>, std::equal_to<std::string>,
            Ogre::STLAllocator<std::pair<std::string const, bool>, Ogre::GeneralAllocPolicy> >::const_iterator it =
            d->bdata.find(key);
        return it != d->bdata.end() && it->second;
    }

    bool HasNonEmptyString(GameData* d, const std::string& key)
    {
        boost::unordered::unordered_map<std::string, std::string, boost::hash<std::string>, std::equal_to<std::string>,
            Ogre::STLAllocator<std::pair<std::string const, std::string>, Ogre::GeneralAllocPolicy> >::const_iterator it =
            d->sdata.find(key);
        return it != d->sdata.end() && !it->second.empty();
    }

    int GetIntField(GameData* d, const std::string& key, int fallback)
    {
        boost::unordered::unordered_map<std::string, int, boost::hash<std::string>, std::equal_to<std::string>,
            Ogre::STLAllocator<std::pair<std::string const, int>, Ogre::GeneralAllocPolicy> >::const_iterator it =
            d->idata.find(key);
        return (it != d->idata.end()) ? it->second : fallback;
    }

    void SetIntField(GameData* d, const std::string& key, int value)
    {
        boost::unordered::unordered_map<std::string, int, boost::hash<std::string>, std::equal_to<std::string>,
            Ogre::STLAllocator<std::pair<std::string const, int>, Ogre::GeneralAllocPolicy> >::iterator it =
            d->idata.find(key);
        if(it != d->idata.end())
            it->second = value;
        else
            d->add(key, value, std::string(), false);
    }

    void SetFloatField(GameData* d, const std::string& key, float value)
    {
        boost::unordered::unordered_map<std::string, float, boost::hash<std::string>, std::equal_to<std::string>,
            Ogre::STLAllocator<std::pair<std::string const, float>, Ogre::GeneralAllocPolicy> >::iterator it =
            d->fdata.find(key);
        if(it != d->fdata.end())
            it->second = value;
        else
            d->add(key, value, std::string(), false, false);
    }

    void CollectListIds(GameData* d, const std::string& listName, std::set<std::string>& out)
    {
        const Ogre::vector<GameDataReference>::type* refs = d->getReferenceListIfExists(listName);
        if(!refs) return;
        for(size_t i = 0; i < refs->size(); ++i)
            out.insert((*refs)[i].sid);
    }

    void ApplyUnlockedTechLevel(void* researchObj, const char* trigger, bool refreshList, bool quietIfUnchanged)
    {
        if(!g_cfg.unlockAllTechLevels || !researchObj) return;

        int maxLevel = 6;
        size_t levelUpgradeCount = 0;
        {
            ScopeLock guard;
            maxLevel = g_maxTechLevel;
            levelUpgradeCount = g_levelUpgradeResearches.size();
        }

        int* theoreticalPtr = reinterpret_cast<int*>(reinterpret_cast<char*>(researchObj) + 0x08);
        int* deskPtr = reinterpret_cast<int*>(reinterpret_cast<char*>(researchObj) + 0x170);
        const int prevTheoretical = *theoreticalPtr;
        const int prevDesk = *deskPtr;
        const int nextTheoretical = FreeBuildPolicy::EffectiveTechLevel(prevTheoretical, maxLevel, true);
        const int nextDesk = FreeBuildPolicy::EffectiveTechLevel(prevDesk, maxLevel, true);
        *theoreticalPtr = nextTheoretical;
        *deskPtr = nextDesk;

        if(refreshList && g_researchUpdateAllListFn)
            g_researchUpdateAllListFn(researchObj);

        const bool changed = (nextTheoretical != prevTheoretical) || (nextDesk != prevDesk);
        if(!quietIfUnchanged || changed)
        {
            std::ostringstream ev;
            ev << "FREE_BUILD_TECH_UNLOCKED trigger=" << (trigger ? trigger : "unknown")
               << " maxLevel=" << maxLevel
               << " theoretical=" << prevTheoretical << "->" << nextTheoretical
               << " desk=" << prevDesk << "->" << nextDesk
               << " levelUpgrades=" << levelUpgradeCount;
            LogLine(ev.str());
        }
    }

    void UnlockAllResearches(void* researchObj, const char* trigger)
    {
        if(!g_cfg.unlockAllResearch || !researchObj || !ou || !g_finishedSetInsertFn || !g_researchUpgradeShitFn || !g_researchIsFinishedOriginal || g_batchUnlockingResearch)
            return;

        lektor<GameData*> researches;
        ou->gamedata.getDataOfType(researches, RESEARCH);
        if(researches.size() == 0) return;

        size_t newlyCompleted = 0;
        size_t alreadyFinished = 0;
        size_t skippedRemoved = 0;
        g_batchUnlockingResearch = true;
        for(unsigned int i = 0; i < researches.size(); ++i)
        {
            GameData* r = researches[i];
            if(!r) continue;
            if(!FreeBuildPolicy::ShouldAutoCompleteResearch(true, GetBoolFlag(r, "REMOVED")))
            {
                ++skippedRemoved;
                continue;
            }
            if(g_researchIsFinishedOriginal(researchObj, r))
            {
                ++alreadyFinished;
                continue;
            }
            GameData* key = r;
            GameData** arg = &key;
            void* outPair[4] = {NULL, NULL, NULL, NULL};
            g_finishedSetInsertFn(reinterpret_cast<char*>(researchObj) + 0xF0, outPair, &key, &arg);
            g_researchUpgradeShitFn(researchObj, r);
            ++newlyCompleted;
        }
        g_batchUnlockingResearch = false;

        if(newlyCompleted > 0)
        {
            if(g_researchCleanupQueueFn)
                g_researchCleanupQueueFn(researchObj);
            if(g_researchRefreshTechOriginal)
                g_researchRefreshTechOriginal(researchObj);
            ApplyUnlockedTechLevel(researchObj, trigger, false, false);
            if(g_researchUpdateAllListFn)
                g_researchUpdateAllListFn(researchObj);
            if(g_researchUpdateEnabledItemsFn)
                g_researchUpdateEnabledItemsFn(researchObj);

            std::ostringstream ev;
            ev << "FREE_BUILD_RESEARCH_ALL_UNLOCKED trigger=" << (trigger ? trigger : "unknown")
               << " total=" << researches.size()
               << " newlyCompleted=" << newlyCompleted
               << " alreadyFinished=" << alreadyFinished
               << " skippedRemoved=" << skippedRemoved;
            LogLine(ev.str());
        }
    }

    bool PatchAllGameData(GameDataManager* mgr, const char* trigger)
    {
        if(!mgr || !ou || mgr != &ou->gamedata) return false;

        lektor<GameData*> buildings;
        mgr->getDataOfType(buildings, BUILDING);
        if(buildings.size() == 0) return false;

        lektor<GameData*> researches;
        mgr->getDataOfType(researches, RESEARCH);

        std::set<std::string> researchEnabled;
        std::set<GameData*> levelUpgrades;
        int maxTechLevel = 6;
        for(unsigned int i = 0; i < researches.size(); ++i)
        {
            GameData* r = researches[i];
            if(!r) continue;
            CollectListIds(r, "enable buildings", researchEnabled);
            const bool isLevelUpgrade = GetBoolFlag(r, "is level upgrade");
            if(isLevelUpgrade)
            {
                levelUpgrades.insert(r);
                const int rLevel = GetIntField(r, "level", -1);
                maxTechLevel = FreeBuildPolicy::ComputeMaxTechLevel(maxTechLevel, true, rLevel);
            }
        }

        size_t researchesPatched = 0;
        if(g_cfg.zeroResearchCost)
        {
            for(unsigned int i = 0; i < researches.size(); ++i)
            {
                GameData* r = researches[i];
                if(!r) continue;
                const bool isLevelUpgrade = levelUpgrades.find(r) != levelUpgrades.end();
                if(FreeBuildPolicy::ShouldZeroResearchLevel(isLevelUpgrade))
                    SetIntField(r, "level", 0);
                SetIntField(r, "time", 0);
                SetIntField(r, "money", 0);
                r->clearList("cost");
                r->clearList("requirements");
                ++researchesPatched;
            }
        }

        GameData* startRes[2];
        startRes[0] = mgr->getData("5359-gamedata.base", RESEARCH);
        startRes[1] = mgr->getData("46044-rebirth.mod", RESEARCH);
        std::set<std::string> startEnabled[2];
        for(int si = 0; si < 2; ++si)
        {
            if(startRes[si]) CollectListIds(startRes[si], "enable buildings", startEnabled[si]);
        }

        std::set<GameData*> zeroed;
        size_t buildableSeen = 0;
        size_t buildingsZeroed = 0;
        size_t buildingsUnlocked = 0;

        for(unsigned int i = 0; i < buildings.size(); ++i)
        {
            GameData* b = buildings[i];
            if(!b || b->stringID.empty()) continue;

            const bool hasCat = HasNonEmptyString(b, "building category");
            const bool refByRes = researchEnabled.find(b->stringID) != researchEnabled.end();
            const bool isNode = GetBoolFlag(b, "is node");
            const bool isDoor = GetBoolFlag(b, "is door");
            if(!FreeBuildPolicy::IsPlayerBuildable(hasCat, refByRes, isNode, isDoor))
                continue;

            ++buildableSeen;
            if(g_cfg.zeroBuildMaterials)
            {
                b->clearList("construction");
                SetIntField(b, "build materials", 0);
                SetFloatField(b, "build speed mult", g_cfg.buildSpeedMult);
                zeroed.insert(b);
                ++buildingsZeroed;
            }

            if(g_cfg.unlockAllBuildings)
            {
                bool added = false;
                for(int si = 0; si < 2; ++si)
                {
                    if(!startRes[si]) continue;
                    if(startEnabled[si].find(b->stringID) == startEnabled[si].end())
                    {
                        startRes[si]->addToList("enable buildings", b->stringID, 0, 0, 0);
                        startEnabled[si].insert(b->stringID);
                        added = true;
                    }
                }
                if(added) ++buildingsUnlocked;
            }
        }

        {
            ScopeLock guard;
            g_zeroedBuildings.swap(zeroed);
            g_levelUpgradeResearches.swap(levelUpgrades);
            g_maxTechLevel = maxTechLevel;
            g_patchedOnce = true;
        }

        mgr->preLoadAllReferencePtrs();

        if(ou && ou->player && ou->player->technology)
        {
            UnlockAllResearches(ou->player->technology, trigger);
            ApplyUnlockedTechLevel(ou->player->technology, trigger, false, false);
        }

        std::ostringstream ev;
        ev << "FREE_BUILD_PATCHED trigger=" << (trigger ? trigger : "unknown")
           << " buildable=" << buildableSeen
           << " zeroed=" << buildingsZeroed
           << " unlocked=" << buildingsUnlocked
           << " researches=" << researchesPatched
           << " maxTechLevel=" << maxTechLevel
           << " levelUpgrades=" << g_levelUpgradeResearches.size()
           << " buildSpeedMult=" << g_cfg.buildSpeedMult
           << " startRes0=" << (startRes[0] ? 1 : 0)
           << " startRes1=" << (startRes[1] ? 1 : 0);
        LogLine(ev.str());
        return true;
    }

    void EnsurePatched(const char* trigger)
    {
        {
            ScopeLock guard;
            if(g_patchedOnce) return;
        }
        if(ou != NULL)
            PatchAllGameData(&ou->gamedata, trigger);
    }

    void PostProcessDatasHook(GameDataManager* self)
    {
        g_postProcessOriginal(self);
        if(ou && self == &ou->gamedata)
        {
            {
                ScopeLock guard;
                g_patchedOnce = false;
            }
            PatchAllGameData(self, "postProcessingTheDatas");
        }
    }

    void PlayerResetHook(PlayerInterface* self)
    {
        EnsurePatched("PlayerInterface::clearAndReset");
        g_playerResetOriginal(self);
        if(self && self->technology)
        {
            UnlockAllResearches(self->technology, "PlayerInterface::clearAndReset");
            ApplyUnlockedTechLevel(self->technology, "PlayerInterface::clearAndReset", false, false);
        }
    }

    void __fastcall ResearchResetHook(void* self)
    {
        g_researchResetOriginal(self);
        ApplyUnlockedTechLevel(self, "Research::_reset", false, false);
    }

    void __fastcall ResearchSetupHook(void* self)
    {
        EnsurePatched("Research::_setup");
        g_researchSetupOriginal(self);
        UnlockAllResearches(self, "Research::_setup");
        ApplyUnlockedTechLevel(self, "Research::_setup", false, false);
    }

    void __fastcall ResearchLoadHook(void* self, GameData* data)
    {
        EnsurePatched("Research::load");
        g_researchLoadOriginal(self, data);
        UnlockAllResearches(self, "Research::load");
        ApplyUnlockedTechLevel(self, "Research::load", true, false);
    }

    void __fastcall ResearchRefreshTechHook(void* self)
    {
        g_researchRefreshTechOriginal(self);
        if(!g_batchUnlockingResearch)
            ApplyUnlockedTechLevel(self, "Research::refreshTheoreticalTechLevel", false, true);
    }

    int __fastcall ResearchNeedsBenchHook(void* self, GameData* data)
    {
        if(g_cfg.unlockAllTechLevels || g_cfg.unlockAllResearch) return 0;
        return g_researchNeedsBenchOriginal(self, data);
    }

    bool __fastcall ResearchIsFinishedHook(void* self, GameData* data)
    {
        if(g_cfg.unlockAllResearch && data && !GetBoolFlag(data, "REMOVED"))
            return true;
        if(g_cfg.unlockAllTechLevels && data)
        {
            ScopeLock guard;
            if(g_levelUpgradeResearches.find(data) != g_levelUpgradeResearches.end())
                return true;
        }
        return g_researchIsFinishedOriginal(self, data);
    }

    void ConstructionStateSetupHook(Building::ConstructionState* self, GameData* buildingdata)
    {
        EnsurePatched("ConstructionState::setup");
        g_constructionSetupOriginal(self, buildingdata);
        if(!g_cfg.zeroBuildMaterials || !self || !buildingdata) return;

        bool wasZeroed = false;
        int logIdx = -1;
        {
            ScopeLock guard;
            wasZeroed = g_zeroedBuildings.find(buildingdata) != g_zeroedBuildings.end();
            if(wasZeroed && FreeBuildPolicy::ShouldForceHammerConstruction(true, self->mats.count, self->isComplete) && g_hammerLogCount < 10)
            {
                logIdx = g_hammerLogCount;
                ++g_hammerLogCount;
            }
        }
        if(FreeBuildPolicy::ShouldForceHammerConstruction(wasZeroed, self->mats.count, self->isComplete))
        {
            // Keep 0-material cost while forcing a short character hammering phase (~2-3s at 1x when speed=5.0)
            self->isComplete = false;
            self->constructionProgress = 0.0f;
            self->totalMats = 1.0f;
            self->buildTimeMult = g_cfg.buildSpeedMult;
            if(logIdx >= 0)
            {
                std::ostringstream ev;
                ev << "FREE_BUILD_SETUP_HAMMER sid=" << buildingdata->stringID
                   << " speedMult=" << g_cfg.buildSpeedMult;
                LogLine(ev.str());
            }
        }
    }
}

__declspec(dllexport) void startPlugin()
{
    InitializeCriticalSection(&g_lock);
    g_lockReady = true;
    g_modDir = GetModuleDirectory();
    g_logPath = g_modDir + L"\\free-build-test.log";
    LoadConfig();

    std::ostringstream head;
    head << "FreeBuildTest 0.1.4 loaded | unlockAll=" << (g_cfg.unlockAllBuildings ? 1 : 0)
         << " unlockTechLevels=" << (g_cfg.unlockAllTechLevels ? 1 : 0)
         << " unlockAllRes=" << (g_cfg.unlockAllResearch ? 1 : 0)
         << " zeroResearch=" << (g_cfg.zeroResearchCost ? 1 : 0)
         << " zeroMats=" << (g_cfg.zeroBuildMaterials ? 1 : 0)
         << " buildSpeedMult=" << g_cfg.buildSpeedMult;
    LogLine(head.str());

    const intptr_t postAddr = ResolveMethod(&GameDataManager::postProcessingTheDatas, "GameDataManager::postProcessingTheDatas");
    const intptr_t setupAddr = ResolveMethod(&Building::ConstructionState::setup, "Building::ConstructionState::setup");
    const intptr_t resetAddr = ResolveMethod(&PlayerInterface::clearAndReset, "PlayerInterface::clearAndReset");
    if(!postAddr || !setupAddr) return;

    if(KenshiLib::SUCCESS != KenshiLib::AddHook(postAddr, PostProcessDatasHook, &g_postProcessOriginal))
        LogLine("ERROR: Failed to hook GameDataManager::postProcessingTheDatas");
    if(KenshiLib::SUCCESS != KenshiLib::AddHook(setupAddr, ConstructionStateSetupHook, &g_constructionSetupOriginal))
        LogLine("ERROR: Failed to hook Building::ConstructionState::setup");
    if(resetAddr && KenshiLib::SUCCESS != KenshiLib::AddHook(resetAddr, PlayerResetHook, &g_playerResetOriginal))
        LogLine("ERROR: Failed to hook PlayerInterface::clearAndReset");

    HMODULE kenshiLib = GetModuleHandleW(L"KenshiLib.dll");
    bool hResReset = false, hResSetup = false, hResLoad = false, hResRefresh = false, hResBench = false, hResFinished = false;
    if(kenshiLib)
    {
        const intptr_t addrResReset = ResolveKenshiLibSymbol(kenshiLib, "?_reset@Research@@QEAAXXZ", "Research::_reset");
        const intptr_t addrResSetup = ResolveKenshiLibSymbol(kenshiLib, "?_setup@Research@@QEAAXXZ", "Research::_setup");
        const intptr_t addrResLoad = ResolveKenshiLibSymbol(kenshiLib, "?load@Research@@QEAAXPEAVGameData@@@Z", "Research::load");
        const intptr_t addrResRefresh = ResolveKenshiLibSymbol(kenshiLib, "?refreshTheoreticalTechLevel@Research@@QEAAXXZ", "Research::refreshTheoreticalTechLevel");
        const intptr_t addrResBench = ResolveKenshiLibSymbol(kenshiLib, "?needsATechBench@Research@@QEAAHPEAVGameData@@@Z", "Research::needsATechBench");
        const intptr_t addrResFinished = ResolveKenshiLibSymbol(kenshiLib, "?isFinished@Research@@QEAA_NPEAVGameData@@@Z", "Research::isFinished");
        const intptr_t addrResUpdateAll = ResolveKenshiLibSymbol(kenshiLib, "?_updateTheAllList@Research@@QEAAXXZ", "Research::_updateTheAllList");
        const intptr_t addrResUpgradeShit = ResolveKenshiLibSymbol(kenshiLib, "?upgradeShit@Research@@QEAAXPEAVGameData@@@Z", "Research::upgradeShit");
        const intptr_t addrResCleanupQueue = ResolveKenshiLibSymbol(kenshiLib, "?cleanupQueue@Research@@QEAAXXZ", "Research::cleanupQueue");
        const intptr_t addrResUpdateEnabled = ResolveKenshiLibSymbol(kenshiLib, "?_updateTheEnabledItemsList@Research@@QEAAXXZ", "Research::_updateTheEnabledItemsList");
        const intptr_t addrResComplete = ResolveKenshiLibSymbol(kenshiLib, "?completeResearch@Research@@QEAAXPEAVGameData@@@Z", "Research::completeResearch");
        if(addrResUpdateAll)
            g_researchUpdateAllListFn = reinterpret_cast<ResearchVoidFn>(addrResUpdateAll);
        if(addrResUpgradeShit)
            g_researchUpgradeShitFn = reinterpret_cast<ResearchDataFn>(addrResUpgradeShit);
        if(addrResCleanupQueue)
            g_researchCleanupQueueFn = reinterpret_cast<ResearchVoidFn>(addrResCleanupQueue);
        if(addrResUpdateEnabled)
            g_researchUpdateEnabledItemsFn = reinterpret_cast<ResearchVoidFn>(addrResUpdateEnabled);
        if(addrResComplete)
        {
            static const unsigned char kInsertCallPrefix[24] = {
                0x49, 0x8D, 0x8C, 0x24, 0xF0, 0x00, 0x00, 0x00,
                0x4C, 0x8D, 0x4C, 0x24, 0x28,
                0x4C, 0x8D, 0x44, 0x24, 0x20,
                0x48, 0x8D, 0x54, 0x24, 0x38,
                0xE8
            };
            if(VerifyCodeBytes(addrResComplete + 0x102, kInsertCallPrefix, sizeof(kInsertCallPrefix)) &&
               IsReadableRange(addrResComplete + 0x11A, sizeof(int)))
            {
                const int rel32 = *reinterpret_cast<const int*>(addrResComplete + 0x11A);
                g_finishedSetInsertFn = reinterpret_cast<FinishedSetInsertFn>(addrResComplete + 0x11E + static_cast<intptr_t>(rel32));
            }
            else
            {
                LogLine("ERROR: Research::completeResearch finishedResearch.insert signature mismatch");
            }
        }
        if(addrResReset)
            hResReset = (KenshiLib::SUCCESS == KenshiLib::AddHook(addrResReset, ResearchResetHook, &g_researchResetOriginal));
        if(addrResSetup)
            hResSetup = (KenshiLib::SUCCESS == KenshiLib::AddHook(addrResSetup, ResearchSetupHook, &g_researchSetupOriginal));
        if(addrResLoad)
            hResLoad = (KenshiLib::SUCCESS == KenshiLib::AddHook(addrResLoad, ResearchLoadHook, &g_researchLoadOriginal));
        if(addrResRefresh)
            hResRefresh = (KenshiLib::SUCCESS == KenshiLib::AddHook(addrResRefresh, ResearchRefreshTechHook, &g_researchRefreshTechOriginal));
        if(addrResBench)
            hResBench = (KenshiLib::SUCCESS == KenshiLib::AddHook(addrResBench, ResearchNeedsBenchHook, &g_researchNeedsBenchOriginal));
        if(addrResFinished)
            hResFinished = (KenshiLib::SUCCESS == KenshiLib::AddHook(addrResFinished, ResearchIsFinishedHook, &g_researchIsFinishedOriginal));
    }
    else
    {
        LogLine("ERROR: GetModuleHandleW(KenshiLib.dll) returned NULL");
    }

    std::ostringstream techHooks;
    techHooks << "FREE_BUILD_TECH_HOOKS reset=" << (hResReset ? 1 : 0)
              << " setup=" << (hResSetup ? 1 : 0)
              << " load=" << (hResLoad ? 1 : 0)
              << " refresh=" << (hResRefresh ? 1 : 0)
              << " bench=" << (hResBench ? 1 : 0)
              << " finished=" << (hResFinished ? 1 : 0)
              << " updateList=" << (g_researchUpdateAllListFn ? 1 : 0)
              << " insert=" << (g_finishedSetInsertFn ? 1 : 0)
              << " upgrade=" << (g_researchUpgradeShitFn ? 1 : 0)
              << " enabledList=" << (g_researchUpdateEnabledItemsFn ? 1 : 0)
              << " cleanup=" << (g_researchCleanupQueueFn ? 1 : 0);
    LogLine(techHooks.str());

    EnsurePatched("startPlugin");
}
