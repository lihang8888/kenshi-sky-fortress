// Included within NativePlatformMotion. Concrete primary-this entrances only.
static bool lifetimeReady=false;
static void* (*hullConstructorOriginal)(void*,void*,void*,bool,void*)=NULL;
static void (*hullDestroyRequestOriginal)(void*)=NULL;
static void (*hullDestructorOriginal)(void*)=NULL;
static bool (*hullLoadOriginal)(void*)=NULL;
static bool (*boxLoadOriginal)(void*)=NULL;
inline void HullMutationReentry()
{
    // Do not acquire the native read barrier here. A native lifetime caller
    // can own a zone lock subsequently needed by the ship writer.
    if(NativeUpdateBarrier::Writing()) InterlockedIncrement(&NativeUpdateBarrier::callbackEpoch);
}
inline void* HullConstructorHook(void* self,void* entity,void* params,bool isStatic,void* fifth)
{
    ColliderLifetime::Mutation mutation(self);HullMutationReentry();
    return hullConstructorOriginal(self,entity,params,isStatic,fifth);
}
inline void HullDestroyRequestHook(void* self)
{
    ColliderLifetime::Mutation mutation(self);HullMutationReentry();
    hullDestroyRequestOriginal(self);
}
inline void HullDestructorHook(void* self)
{
    ColliderLifetime::Mutation mutation(self);HullMutationReentry();
    hullDestructorOriginal(self);
}
inline bool HullLoadHook(void* self)
{
    // Already-loaded native calls are no-ops, not geometry changes. The
    // actual count read belongs to this live native call, never a callback
    // dereference of a retired token address.
    if(At<unsigned int>(self,0x58)) return hullLoadOriginal(self);
    ColliderLifetime::Mutation mutation(self);HullMutationReentry();
    return hullLoadOriginal(self);
}
inline bool BoxLoadHook(void* self)
{
    if(At<unsigned int>(self,0x58)) return boxLoadOriginal(self);
    ColliderLifetime::Mutation mutation(self);HullMutationReentry();
    return boxLoadOriginal(self);
}
inline bool InstallHullLifetime(intptr_t base,bool (*matches)(intptr_t,size_t,unsigned int),void (*log)(const std::string&))
{
    // All checks precede ALL lifetime detours, including the split-unwind
    // StaticBox function through its actual return, not just19-byte prologue.
    if(!matches(base+0x4CD3A0,0x117,0xEF9C646BU) ||
       !matches(base+0x7DC170,0x6F,0x14167411U) ||
       !matches(base+0x7DC240,0x153,0x2304E59CU) ||
       !matches(base+0x4CCA60,0x1C3,0x2F63C0D0U) ||
       !matches(base+0x4CC4B0,0x104,0xFAF119DEU) ||
       !matches(base+0x4CBB90,0x520,0x70FA546CU))
    { log("COLLIDER_LIFETIME_DISABLED native entrance fingerprint");return false; }
    if(KenshiLib::SUCCESS!=KenshiLib::AddHook(base+0x4CD3A0,HullConstructorHook,&hullConstructorOriginal) ||
       KenshiLib::SUCCESS!=KenshiLib::AddHook(base+0x7DC170,HullDestroyRequestHook,&hullDestroyRequestOriginal) ||
       KenshiLib::SUCCESS!=KenshiLib::AddHook(base+0x7DC240,HullDestructorHook,&hullDestructorOriginal) ||
       KenshiLib::SUCCESS!=KenshiLib::AddHook(base+0x4CCA60,HullLoadHook,&hullLoadOriginal) ||
       KenshiLib::SUCCESS!=KenshiLib::AddHook(base+0x4CC4B0,BoxLoadHook,&boxLoadOriginal))
    { log("COLLIDER_LIFETIME_DISABLED native entrance detour");return false; }
    lifetimeReady=true;
    log("COLLIDER_LIFETIME_READY: local source tokens; ctor/destroy request/destructor/simple+box load; address-only callbacks, no native memory pin claim");return true;
}
