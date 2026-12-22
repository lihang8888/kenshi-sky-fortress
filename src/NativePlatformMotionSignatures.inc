// Audited local Steam 1.0.65 physics, tracer and task call sites.
inline bool Install(intptr_t base,bool (*matches)(intptr_t,size_t,unsigned int),void (*log)(const std::string&))
{
    if(!matches(base+0x7DC4C0,0x15B,0x7B8A4457U)) { log("FREE_FLIGHT_DISABLED signature: physicsBackthread"); return false; }
    if(!matches(base+0x4CD3A0,0x117,0xEF9C646BU)) { log("FREE_FLIGHT_DISABLED signature: simpleConstructor"); return false; }
    if(!matches(base+0x4CC680,0x3CC,0x9E0C2780U)) { log("FREE_FLIGHT_DISABLED signature: actorGetPositionCall"); return false; }
    if(!matches(base+0x4CB6F0,0xF8,0x504B876AU)) { log("FREE_FLIGHT_DISABLED signature: actorSetPositionCall"); return false; }
    if(!matches(base+0x4CE100,0x1D,0x0049FC25U)) { log("FREE_FLIGHT_DISABLED signature: clickHullPosition"); return false; }
    if(!matches(base+0x32DE60,0xB,0x896E9339U)) { log("FREE_FLIGHT_DISABLED signature: taskLocation"); return false; }
    if(!matches(base+0x65F2D0,0x10F,0xDD9299F2U)) { log("FREE_FLIGHT_DISABLED signature: groundTraceCopy"); return false; }
    if(!matches(base+0x65E6D0,0x720,0x5CC071BDU)) { log("FREE_FLIGHT_DISABLED signature: groundResolution"); return false; }
    if(!matches(base+0x598EE0,0xAB,0x28471F00U)) { log("FREE_FLIGHT_DISABLED signature: aiCenterStorage"); return false; }
    if(!matches(base+0x268700,0x5,0x117AA5FAU)) { log("FREE_FLIGHT_DISABLED signature: aiTaskSystemAccessor"); return false; }
    if(!matches(base+0x50BB90,0x5,0xE204A372U)) { log("FREE_FLIGHT_DISABLED signature: bodyActionAccessor"); return false; }
    if(!matches(base+0x33A280,0x15,0xBFC27B69U)) { log("FREE_FLIGHT_DISABLED signature: internalBuildingCount"); return false; }
    if(!matches(base+0x4CCA60,0x1AF,0xB4E5F2B2U)) { log("FREE_FLIGHT_DISABLED signature: simpleLoadConsumesParams"); return false; }
    if(!matches(base+0x3A6580,0x110,0x8EF91064U)) { log("FREE_FLIGHT_DISABLED signature: endpointGrid"); return false; }
    if(!matches(base+0xA07C10,0x80,0x1998F2ABU)) { log("FREE_FLIGHT_DISABLED signature: zoneGridLookup"); return false; }
    if(!matches(base+0x3AB700,0x150,0x99021372U)) { log("FREE_FLIGHT_DISABLED signature: wholeZoneGeneration"); return false; }
    if(KenshiLib::SUCCESS!=KenshiLib::AddHook(base+0x7DC4C0,PhysicsUpdate,&physicsOriginal))
    { log("FREE_FLIGHT_DISABLED physics backthread guard hook"); return false; }
    if(!InstallHullLifetime(base,matches,log)) return false;
    ready=true; log("FREE_FLIGHT_READY: native collision translation with simulation exclusion; opt-in single character only"); return true;
}
