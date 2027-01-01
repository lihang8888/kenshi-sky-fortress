// SPDX-License-Identifier: GPL-3.0-or-later
// Steam 1.0.65 only. Scoring and firing borrow native arguments. Joint changes
// run only in the existing turret scene update.
namespace BatteryHooks
{
    using namespace SkyBattery;
    typedef float (*ScoreFn)(GunClassTurret*,Character*,Character*);
    typedef float (*AimFn)(GunClassTurret*);
    ScoreFn originalScore=NULL;
    AimFn originalAim=NULL;
    TurretBuilding* custom(GunClassTurret* gun)
    {
        TurretBuilding* t=gun->turretBuilding;
        GameData* data=t?t->getGameData():NULL;
        return data && record(data->stringID)?t:NULL;
    }
    float Rank(GunClassTurret* gun,Character* user,Character* enemy)
    {
        const float native=originalScore(gun,user,enemy);
        TurretBuilding* t=custom(gun);
        if(!t) return native;
        if(t->gunClass!=gun || !enemy || gun->isOutOfPower()) return 0;
        const Ogre::Vector3 diff=enemy->getPosition()-t->pos;
        return score(native,diff.x,diff.y+drop(t->getGameData()->stringID),diff.z);
    }
    float AimError(GunClassTurret* gun)
    {
        const float native=originalAim(gun);
        TurretBuilding* t=custom(gun);
        if(!t) return native;
        const Ogre::Vector3 diff=t->aimTargetPos-t->pos;
        if(t->gunClass!=gun || !t->gunPart || !t->hingePart ||
           !_finite(native) || native<0 || gun->isOutOfPower() || !below(diff.x,diff.y+drop(t->getGameData()->stringID),diff.z,false))
            return 180.0f;
        return native;
    }
    // The collection has no owner pointer. Borrow it only during the
    // matching building update, including nested updates on the same thread.
    typedef void (*UpdateFn)(TurretBuilding*);
    typedef float (*TraverseFn)(PhysicsCollection*,float,const Ogre::Vector3&);
    UpdateFn originalUpdate=NULL;
    TraverseFn originalTraverse=NULL;
    static __declspec(thread) TurretBuilding* updating=NULL;
    const float* frameStep=NULL;
    const unsigned char* suspended=NULL;
    struct UpdateScope
    {
        TurretBuilding* previous;
        explicit UpdateScope(TurretBuilding* t):previous(updating) { updating=t; }
        ~UpdateScope(){ updating=previous; }
    };
    void Update(TurretBuilding* t)
    {
        UpdateScope scope(t);
        originalUpdate(t);
    }
    float Traverse(PhysicsCollection* parts,float speed,const Ogre::Vector3& nativeTarget)
    {
        TurretBuilding* t=updating;
        if(!t || t->physical!=parts || !t->gunClass || custom(t->gunClass)!=t || *suspended)
            return originalTraverse(parts,speed,nativeTarget);
        PhysicsCollection::RotatingEnt *a=NULL,*b=NULL;
        if(!parts || !findJoints(parts->staticEnts,ROTATION_TARGET,a,b) || !a->ent || !b->ent)
            return originalTraverse(parts,speed,nativeTarget);
        Ogre::SceneNode *ring=a->ent->getParentSceneNode(),*tilt=b->ent->getParentSceneNode();
        if(!ring || !tilt || tilt->getParentSceneNode()!=ring || !tilt->getInheritOrientation())
            return originalTraverse(parts,speed,nativeTarget);
        Ogre::SceneNode* base=ring->getParentSceneNode();
        if(!base || !ring->getInheritOrientation()) return originalTraverse(parts,speed,nativeTarget);
        if(t->gunClass->isOutOfPower()) return 180.f;
        Ogre::Vector3 delta=t->aimTargetPos-t->pos;
        delta.y+=static_cast<float>(drop(t->getGameData()->stringID));
        // The original update has subtracted the previous muzzle vector.
        // Our six tubes are centred on +Z, so aim from their common pivot.
        const Ogre::Vector3 to=base->_getDerivedOrientationUpdated().Inverse()*delta;
        const Ogre::Quaternion yaw=ring->getOrientation(),pitch=tilt->getOrientation();
        const Ogre::Vector3 f=(yaw*pitch)*Ogre::Vector3::UNIT_Z,h=yaw*Ogre::Vector3::UNIT_Z;
        Turn out;
        if(!track(MovementControls::Vector(h.x,h.y,h.z),MovementControls::Vector(f.x,f.y,f.z),
                  MovementControls::Vector(to.x,to.y,to.z),double(speed)*(*frameStep),out)) return 180.f;
        InterlockedIncrement(&g_batteryTurns);
        ring->setOrientation(Ogre::Quaternion(Ogre::Radian(float(out.yaw)),Ogre::Vector3::UNIT_Y));
        tilt->setOrientation(Ogre::Quaternion(Ogre::Radian(float(out.pitch)),Ogre::Vector3::UNIT_X));
        return float(out.remaining);
    }
    bool guided=false;
    bool ready=false;
    void Install(intptr_t base)
    {
        static_assert(offsetof(GunClassTurret,turretBuilding)==0x128 && offsetof(TurretBuilding,gunClass)==0x440 &&
            offsetof(TurretBuilding,aimTargetPos)==0x4A8 && offsetof(TurretBuilding,mountedBuilding)==0x478,"turret layout");
        ready=MatchesCode(base+0x434540,279,0xFA35AFBFU) && MatchesCode(base+0x434B80,16,0x76441E7BU) &&
            KenshiLib::SUCCESS==KenshiLib::AddHook(base+0x434B80,AimError,&originalAim) &&
            KenshiLib::SUCCESS==KenshiLib::AddHook(base+0x434540,Rank,&originalScore);
        static_assert(offsetof(TurretBuilding,physical)==0x228 && offsetof(TurretBuilding,gunPart)==0x4A0 &&
                      offsetof(PhysicsCollection::RotatingEnt,rotAxis)==0x40,"tracking layout");
        // Steam RotatingEnt::updateAim multiplies speed by this frame step.
        frameStep=reinterpret_cast<const float*>(base+0x2132734);
        suspended=reinterpret_cast<const unsigned char*>(base+0x2133969);
        guided=ready && MatchesCode(base+0x4347D0,415,0xD40F714AU) &&
            MatchesCode(base+0x4CB640,169,0x7DAE3714U) && MatchesCode(base+0x549000,446,0x2CCEE5E9U) &&
            KenshiLib::SUCCESS==KenshiLib::AddHook(base+0x4347D0,Update,&originalUpdate) &&
            KenshiLib::SUCCESS==KenshiLib::AddHook(base+0x4CB640,Traverse,&originalTraverse);
        Record(!ready?"SKY_BATTERY_DISABLED binding unavailable":guided?
            "SKY_BATTERY_READY concentric=1 steepGain=1.25 nativeLight=1":
            "SKY_BATTERY_READY concentric=0 nativeAim=1 nativeLight=1");
    }
}
