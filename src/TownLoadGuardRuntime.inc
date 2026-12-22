// SPDX-License-Identifier: GPL-3.0-or-later
// Guards vanilla TownBase::loadState (Steam 1.0.65 RVA 0x36FAF0) against an
// infinite loop at 0x36FF5F/0x36FF73 where |centerZone - zz| > 2 jumps back
// to the loop header without incrementing esi. Airship towns moving >2 zones
// across saves trigger this loop unless out-of-range zone entries are clamped.
    typedef char TownBasePosOffsetCheck[(offsetof(TownBase, pos) == 0x48) ? 1 : -1];
    typedef char TownBaseDisplayNameOffsetCheck[(offsetof(TownBase, displayName) == 0x18) ? 1 : -1];
    typedef char GameDataIdataOffsetCheck[(offsetof(GameData, idata) == 0x178) ? 1 : -1];

    typedef boost::unordered::unordered_map<std::string, int, boost::hash<std::string>, std::equal_to<std::string>, Ogre::STLAllocator<std::pair<std::string const, int>, Ogre::GeneralAllocPolicy> > GameDataIdataMap;

    bool g_townLoadGuardReady = false;
    void (__fastcall *g_townBaseLoadStateOriginal)(TownBase* self, GameData* state) = NULL;

    void __fastcall TownBaseLoadStateHook(TownBase* self, GameData* state)
    {
        if (self && state && ou && ou->zoneMgr)
        {
            const iVector2 center = ou->zoneMgr->getMapSector(self->pos.x, self->pos.z);
            int fixedZz = 0;
            for (int i = 0; i < 256; ++i)
            {
                std::ostringstream sx;
                sx << "zzX" << i;
                const GameDataIdataMap::iterator itX = state->idata.find(sx.str());
                if (itX == state->idata.end())
                    break;
                std::ostringstream sy;
                sy << "zzY" << i;
                const GameDataIdataMap::iterator itY = state->idata.find(sy.str());
                if (itY != state->idata.end())
                {
                    if (DeckPlacementSnap::SanitizeTownZoneEntry(center.x, center.y, itX->second, itY->second))
                        ++fixedZz;
                }
            }

            int fixedEditor = 0;
            const GameDataIdataMap::const_iterator itCount = state->idata.find("zones_count");
            if (itCount != state->idata.end() && itCount->second > 0)
            {
                const int limit = (itCount->second < 256) ? itCount->second : 256;
                for (int i = 0; i < limit; ++i)
                {
                    std::ostringstream sx, sy;
                    sx << "zone_x_" << i;
                    sy << "zone_y_" << i;
                    const GameDataIdataMap::iterator itX = state->idata.find(sx.str());
                    const GameDataIdataMap::iterator itY = state->idata.find(sy.str());
                    if (itX != state->idata.end() && itY != state->idata.end())
                    {
                        if (DeckPlacementSnap::SanitizeTownZoneEntry(center.x, center.y, itX->second, itY->second))
                            ++fixedEditor;
                    }
                }
            }

            if (fixedZz > 0 || fixedEditor > 0)
            {
                std::ostringstream ev;
                ev << "TOWN_LOAD_GUARD_SANITIZED name=" << self->displayName
                   << " center=(" << center.x << ',' << center.y << ')'
                   << " zzFixed=" << fixedZz
                   << " editorFixed=" << fixedEditor;
                Record(ev.str());
            }
        }
        g_townBaseLoadStateOriginal(self, state);
    }

    void InstallTownLoadGuard()
    {
        const intptr_t base = reinterpret_cast<intptr_t>(GetModuleHandleW(NULL));
        const bool sigEntry = MatchesCode(base + 0x36FAF0, 0x40, 0x0D45783AU);
        const bool sigLoop = MatchesCode(base + 0x36FF51, 0x66, 0x667A07F6U);
        if (sigEntry && sigLoop &&
            KenshiLib::SUCCESS == KenshiLib::AddHook(base + 0x36FAF0, TownBaseLoadStateHook, &g_townBaseLoadStateOriginal))
        {
            g_townLoadGuardReady = true;
            Record("TOWN_LOAD_GUARD_READY rva=0x36FAF0");
        }
        else
        {
            std::ostringstream ev;
            ev << "TOWN_LOAD_GUARD_DISABLED sigEntry=" << (sigEntry ? 1 : 0)
               << " sigLoop=" << (sigLoop ? 1 : 0);
            Record(ev.str());
        }
    }
