// Exact installed Steam 1.0.65/ReKenshi code, independently checked by verifier.
inline bool Install(intptr_t base,bool (*matches)(intptr_t,size_t,unsigned int),Logger log)
{
    logger=log;
    if(!matches(base+0x880B10,0x3A0,0xCC4D18FAU)) { Log("DECK_CHARACTER_DISABLED signature: proxyConstructor"); return false; }
    if(!matches(base+0x880EC0,0x370,0x3E369747U)) { Log("DECK_CHARACTER_DISABLED signature: proxyDestructor"); return false; }
    if(!matches(base+0x3A9F20,0x20E,0x0DBABF1AU)) { Log("DECK_CHARACTER_DISABLED signature: createEdgePath"); return false; }
    if(!matches(base+0x3A1F70,0x40,0xF73A6B63U)) { Log("DECK_CHARACTER_DISABLED signature: Project"); return false; }
    if(!matches(base+0x3A1F10,0x40,0x6C3C0076U)) { Log("DECK_CHARACTER_DISABLED signature: Validate"); return false; }
    if(!matches(base+0x3A21C0,0x40,0xC3025BD7U)) { Log("DECK_CHARACTER_DISABLED signature: Closest"); return false; }
    if(!matches(base+0x3A4E90,0x40,0x82E9C1EFU)) { Log("DECK_CHARACTER_DISABLED signature: Fill"); return false; }
    if(!matches(base+0x3A2AF0,0x40,0x5929BCC2U)) { Log("DECK_CHARACTER_DISABLED signature: Boundary"); return false; }
    if(!matches(base+0x3A4D40,0x40,0x0A549567U)) { Log("DECK_CHARACTER_DISABLED signature: Stuck"); return false; }
    if(!matches(base+0x3AA140,0x40,0x3D84ADD3U)) { Log("DECK_CHARACTER_DISABLED signature: Edges"); return false; }
    if(!matches(base+0x3A2870,0x40,0xC8323C70U)) { Log("DECK_CHARACTER_DISABLED signature: Connected"); return false; }
    if(!matches(base+0x3A1D60,0x40,0x88F924DEU)) { Log("DECK_CHARACTER_DISABLED signature: Water"); return false; }
    if(!matches(base+0x3A33F0,0x40,0xE321ACB5U)) { Log("DECK_CHARACTER_DISABLED signature: Gate"); return false; }
    if(!matches(base+0x3A1CB0,0x40,0xF55ADA38U)) { Log("DECK_CHARACTER_DISABLED signature: Face"); return false; }
    if(!matches(base+0x3A5320,0x40,0xFF8266B4U)) { Log("DECK_CHARACTER_DISABLED signature: Collision"); return false; }
    if(!matches(base+0x144C90,0x40,0x21D6E01DU)) { Log("DECK_CHARACTER_DISABLED signature: SetPath"); return false; }
    if(!matches(base+0x145CB0,0x40,0x9BF1B289U)) { Log("DECK_CHARACTER_DISABLED signature: Request"); return false; }
    if(!matches(base+0x147F90,0x40,0x2A0D9B7EU)) { Log("DECK_CHARACTER_DISABLED signature: Update"); return false; }
    if(!matches(base+0x148A80,0x40,0xE76A123BU)) { Log("DECK_CHARACTER_DISABLED signature: Along"); return false; }
    if(!matches(base+0x146A20,0x40,0x7EA0CF6BU)) { Log("DECK_CHARACTER_DISABLED signature: PathVector"); return false; }
    if(!matches(base+0x1472E0,0x40,0x0DF41B08U)) { Log("DECK_CHARACTER_DISABLED signature: Future"); return false; }
    if(!matches(base+0x144500,0x40,0xB5777EA5U)) { Log("DECK_CHARACTER_DISABLED signature: Cache"); return false; }
    if(!matches(base+0x146210,0x40,0xFA6469E5U)) { Log("DECK_CHARACTER_DISABLED signature: Resolve"); return false; }
    if(!matches(base+0x1452E0,0x40,0xADF3BFECU)) { Log("DECK_CHARACTER_DISABLED signature: Handle"); return false; }
    if(!matches(base+0x3A5D40,0x40,0xD57544E8U)) { Log("DECK_CHARACTER_DISABLED signature: Exists"); return false; }
    if(!matches(base+0x3A17F0,0x40,0x9DED7E90U)) { Log("DECK_CHARACTER_DISABLED signature: Shutdown"); return false; }
    if(!matches(base+0x6607E0,0x880,0x0CB6B215U)) { Log("DECK_CHARACTER_DISABLED signature: Destination"); return false; }
    if(!matches(base+0x65E6D0,0x790,0xE08F3A79U)) { Log("DECK_CHARACTER_DISABLED signature: Ground"); return false; }
    if(!matches(base+0x3A55A0,0x1B2,0xEC85115EU)) { Log("DECK_CHARACTER_DISABLED signature: SightPair"); return false; }
    if(!matches(base+0x3A5760,0x2B0,0x606DAC35U)) { Log("DECK_CHARACTER_DISABLED signature: Sight"); return false; }
    if(KenshiLib::SUCCESS!=KenshiLib::AddHook(base+0x3A1F70,Project,&projectOriginal)) { Log("DECK_CHARACTER_DISABLED hook: Project"); return false; }
    if(KenshiLib::SUCCESS!=KenshiLib::AddHook(base+0x3A1F10,Validate,&validateOriginal)) { Log("DECK_CHARACTER_DISABLED hook: Validate"); return false; }
    if(KenshiLib::SUCCESS!=KenshiLib::AddHook(base+0x3A21C0,Closest,&closestOriginal)) { Log("DECK_CHARACTER_DISABLED hook: Closest"); return false; }
    if(KenshiLib::SUCCESS!=KenshiLib::AddHook(base+0x3A4E90,Fill,&fillOriginal)) { Log("DECK_CHARACTER_DISABLED hook: Fill"); return false; }
    if(KenshiLib::SUCCESS!=KenshiLib::AddHook(base+0x3A2AF0,Boundary,&boundaryOriginal)) { Log("DECK_CHARACTER_DISABLED hook: Boundary"); return false; }
    if(KenshiLib::SUCCESS!=KenshiLib::AddHook(base+0x3A4D40,Stuck,&stuckOriginal)) { Log("DECK_CHARACTER_DISABLED hook: Stuck"); return false; }
    if(KenshiLib::SUCCESS!=KenshiLib::AddHook(base+0x3AA140,Edges,&edgesOriginal)) { Log("DECK_CHARACTER_DISABLED hook: Edges"); return false; }
    if(KenshiLib::SUCCESS!=KenshiLib::AddHook(base+0x3A2870,Connected,&connectedOriginal)) { Log("DECK_CHARACTER_DISABLED hook: Connected"); return false; }
    if(KenshiLib::SUCCESS!=KenshiLib::AddHook(base+0x3A1D60,Water,&waterOriginal)) { Log("DECK_CHARACTER_DISABLED hook: Water"); return false; }
    if(KenshiLib::SUCCESS!=KenshiLib::AddHook(base+0x3A33F0,Gate,&gateOriginal)) { Log("DECK_CHARACTER_DISABLED hook: Gate"); return false; }
    if(KenshiLib::SUCCESS!=KenshiLib::AddHook(base+0x3A1CB0,Face,&faceOriginal)) { Log("DECK_CHARACTER_DISABLED hook: Face"); return false; }
    if(KenshiLib::SUCCESS!=KenshiLib::AddHook(base+0x3A5320,Collision,&collisionOriginal)) { Log("DECK_CHARACTER_DISABLED hook: Collision"); return false; }
    if(KenshiLib::SUCCESS!=KenshiLib::AddHook(base+0x144C90,SetPath,&setPathOriginal)) { Log("DECK_CHARACTER_DISABLED hook: SetPath"); return false; }
    if(KenshiLib::SUCCESS!=KenshiLib::AddHook(base+0x145CB0,Request,&requestOriginal)) { Log("DECK_CHARACTER_DISABLED hook: Request"); return false; }
    if(KenshiLib::SUCCESS!=KenshiLib::AddHook(base+0x147F90,Update,&updateOriginal)) { Log("DECK_CHARACTER_DISABLED hook: Update"); return false; }
    if(KenshiLib::SUCCESS!=KenshiLib::AddHook(base+0x148A80,Along,&alongOriginal)) { Log("DECK_CHARACTER_DISABLED hook: Along"); return false; }
    if(KenshiLib::SUCCESS!=KenshiLib::AddHook(base+0x146A20,PathVector,&vectorOriginal)) { Log("DECK_CHARACTER_DISABLED hook: PathVector"); return false; }
    if(KenshiLib::SUCCESS!=KenshiLib::AddHook(base+0x1472E0,Future,&futureOriginal)) { Log("DECK_CHARACTER_DISABLED hook: Future"); return false; }
    if(KenshiLib::SUCCESS!=KenshiLib::AddHook(base+0x144500,Cache,&cacheOriginal)) { Log("DECK_CHARACTER_DISABLED hook: Cache"); return false; }
    if(KenshiLib::SUCCESS!=KenshiLib::AddHook(base+0x146210,Resolve,&resolveOriginal)) { Log("DECK_CHARACTER_DISABLED hook: Resolve"); return false; }
    if(KenshiLib::SUCCESS!=KenshiLib::AddHook(base+0x1452E0,Handle,&handleOriginal)) { Log("DECK_CHARACTER_DISABLED hook: Handle"); return false; }
    if(KenshiLib::SUCCESS!=KenshiLib::AddHook(base+0x3A5D40,Exists,&existsOriginal)) { Log("DECK_CHARACTER_DISABLED hook: Exists"); return false; }
    if(KenshiLib::SUCCESS!=KenshiLib::AddHook(base+0x3A17F0,Shutdown,&shutdownOriginal)) { Log("DECK_CHARACTER_DISABLED hook: Shutdown"); return false; }
    if(KenshiLib::SUCCESS!=KenshiLib::AddHook(base+0x6607E0,Destination,&destinationOriginal)) { Log("DECK_CHARACTER_DISABLED hook: Destination"); return false; }
    if(KenshiLib::SUCCESS!=KenshiLib::AddHook(base+0x65E6D0,Ground,&groundOriginal)) { Log("DECK_CHARACTER_DISABLED hook: Ground"); return false; }
    if(KenshiLib::SUCCESS!=KenshiLib::AddHook(base+0x3A55A0,SightPair,&sightPairOriginal)) { Log("DECK_CHARACTER_DISABLED hook: SightPair"); return false; }
    if(KenshiLib::SUCCESS!=KenshiLib::AddHook(base+0x3A5760,Sight,&sightOriginal)) { Log("DECK_CHARACTER_DISABLED hook: Sight"); return false; }
    bool closestOnlyHooked=false;
    if(matches(base+0x3A3980,0x31,0x0C1077AEU) &&
        KenshiLib::SUCCESS==KenshiLib::AddHook(base+0x3A3980,ClosestPointOnly,&closestPointOnlyOriginal))
        closestOnlyHooked=true;
    bool notifyImpossibleHooked=false;
    if(matches(base+0x796330,0x40,0xF44AE560U) &&
        KenshiLib::SUCCESS==KenshiLib::AddHook(base+0x796330,NotifyPathImpossible,&notifyPathImpossibleOriginal))
        notifyImpossibleHooked=true;
    bool setPositionHooked=false;
    if(matches(base+0x145E10,0x40,0xF1F1619AU) &&
        KenshiLib::SUCCESS==KenshiLib::AddHook(base+0x145E10,SetPosition,&setPositionOriginal))
        setPositionHooked=true;
    {
        std::ostringstream uev;
        uev<<"DECK_CHARACTER_UNSCOPED_NAV closestPointOnly="<<(closestOnlyHooked?1:0)
           <<" notifyPathImpossible="<<(notifyImpossibleHooked?1:0)
           <<" setPosition="<<(setPositionHooked?1:0);
        Log(uev.str());
    }
    ready=true; Log("DECK_CHARACTER_READY: shared platform native world; per-passenger scoped navigation and live shift; default OFF"); return true;
}
