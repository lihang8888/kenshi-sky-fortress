// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <cstddef>
#include <set>
#include <string>
#include <vector>

namespace DeckDiagnostics
{
    struct MissingBuildingEntry
    {
        std::string uid;
        std::string templateID;
        std::string sourceMod;
        double lx;
        double ly;
        double lz;
        MissingBuildingEntry() : lx(0.0), ly(0.0), lz(0.0) {}
    };

    struct UnsupportedChildEntry
    {
        std::string templateID;
        std::string reason;
        size_t count;
        UnsupportedChildEntry() : count(0) {}
    };

    struct State
    {
        enum { MAX_MISSING_ENTRIES = 64, MAX_UNSUPPORTED_ENTRIES = 64 };

        std::vector<MissingBuildingEntry> missing;
        size_t missingTotal;
        std::set<std::string> missingMods;
        bool backupCopied;
        std::vector<UnsupportedChildEntry> unsupported;
        size_t navCoverageMissing;
        bool warningDismissed;

        State()
            : missingTotal(0),
              backupCopied(false),
              navCoverageMissing(0),
              warningDismissed(false)
        {}

        void clear()
        {
            missing.clear();
            missingTotal = 0;
            missingMods.clear();
            backupCopied = false;
            unsupported.clear();
            navCoverageMissing = 0;
            warningDismissed = false;
        }

        void setLoadMissing(size_t total, const std::vector<MissingBuildingEntry>& items, bool copied)
        {
            missing.clear();
            missingMods.clear();
            missingTotal = total;
            backupCopied = copied;
            for(size_t i = 0; i < items.size(); ++i)
            {
                if(missing.size() < MAX_MISSING_ENTRIES)
                    missing.push_back(items[i]);
                if(!items[i].sourceMod.empty())
                    missingMods.insert(items[i].sourceMod);
            }
            if(total > 0) warningDismissed = false;
            else warningDismissed = false;
        }

        void recordUnsupported(const std::string& templateID, const std::string& reason)
        {
            for(size_t i = 0; i < unsupported.size(); ++i)
            {
                if(unsupported[i].templateID == templateID && unsupported[i].reason == reason)
                {
                    ++unsupported[i].count;
                    return;
                }
            }
            if(unsupported.size() >= MAX_UNSUPPORTED_ENTRIES) return;
            UnsupportedChildEntry entry;
            entry.templateID = templateID;
            entry.reason = reason;
            entry.count = 1;
            unsupported.push_back(entry);
        }

        void setNavCoverageMissing(size_t count)
        {
            navCoverageMissing = count;
        }

        void dismissWarning()
        {
            warningDismissed = true;
        }

        bool hasMissingWarning() const
        {
            return missingTotal > 0;
        }

        bool hasActiveAlert() const
        {
            return missingTotal > 0 && !warningDismissed;
        }

        bool hasAnyAbnormal() const
        {
            return missingTotal > 0 || !unsupported.empty() || navCoverageMissing > 0;
        }

        bool showExpandAlertBadge(bool drawerVisible) const
        {
            return !drawerVisible && hasActiveAlert();
        }
    };
}
