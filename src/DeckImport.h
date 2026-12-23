// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "DeckLoadIdentity.h"

namespace DeckImport
{
    // These bits are checked against SaveManager when the import hook is installed.
    enum { ResetPosition=1, Squad=2, Buildings=4 };
    struct Plan
    {
        bool importing,reset,recover,crew;
        Plan(bool isImport,int flags):importing(isImport),reset((flags&ResetPosition)!=0)
        {
            recover=importing ? (flags&Buildings)!=0 : !reset;
            crew=recover && !reset && (!importing || (flags&Squad)!=0);
        }
        void apply(DeckSave::Snapshot& s) const
        {
            if(!recover) { s=DeckSave::Snapshot();return; }
            if(crew) return;
            s.people.clear();
            s.hasPilot=s.remote=false;
            s.pilot=DeckSave::Identity();
        }
    };

    // Import creates an independent filesystem. Accept only the named source
    // that was read before reset, never a sidecar left in another world.
    inline bool SameSource(const std::string& before,const DeckSave::Snapshot& after)
    { return after.present && !before.empty() && DeckSave::Encode(after)==before; }

    inline std::set<unsigned int> Cells(const DeckSave::Snapshot& s)
    {
        std::set<unsigned int> cells;
        if(s.present && s.platform.container) cells.insert(s.platform.container);
        for(size_t i=0;i<s.buildings.size();++i) cells.insert(s.buildings[i].identity.container);
        return cells;
    }

    // Diagnostic only. Authoritative binding still uses the live player-owned
    // objects and their poses, even if the import writer changed record IDs.
    struct Audit
    {
        bool platform;
        size_t children;
        Audit(const DeckSave::Snapshot& s,const DeckLoadIdentity::Index& index):platform(false),children(0)
        {
            typedef DeckLoadIdentity::Index::Items::const_iterator Iterator;
            const Iterator root=index.items.find(s.platform);
            platform=root!=index.items.end() && !index.ambiguous.count(s.platform) && root->second.matchesPlatform(s);
            for(size_t i=0;i<s.buildings.size();++i)
            {
                const DeckSave::BuildingRecord& b=s.buildings[i];
                const Iterator it=index.items.find(b.identity);
                if(it!=index.items.end() && !index.ambiguous.count(b.identity) &&
                   it->second.uid==b.instanceID && it->second.matches(s,b) &&
                   (!platform || it->second.owner==root->second.owner)) ++children;
            }
        }
    };
}
