// SPDX-License-Identifier: GPL-3.0-or-later
// Cursor queries only. Never add a physics shape or change ballistic traces.
    struct GunMouseHit
    {
        Building* gun;
        int slot;
        float distance;
        Ogre::Vector3 normal;
        bool remap;
        GunMouseHit():gun(NULL),slot(-1),distance(FLT_MAX),normal(Ogre::Vector3::UNIT_Y),remap(false) {}
    };

    bool FindGunMouseHit(const Ogre::Ray& ray,unsigned int mask,double limit,const hand* existing,GunMouseHit& out)
    {
        if(!(mask & (1U<<9)) || !g_seenPlayerScan || !ou || !InGame() ||
           g_loadRecoveryPending || ShipCommandActive() || InBuildPreviewMode() ||
           !_finite(limit) || limit<=0 || !DeckCharacterActive()) return false;
        Building* host=g_target.getBuilding();
        if(!host || !host->isPhysical() || host->isDestroyed() || !OwnVehicle(host)) return false;
        const Ogre::Vector3 dir=ray.getDirection().normalisedCopy();
        const TargetKey hostId(host->getHandle());
        const Ogre::Quaternion inverse=host->getOrientation().Inverse();
        const Ogre::Vector3 start=inverse*(ray.getOrigin()-host->pos);
        const Ogre::Vector3 axis=inverse*dir;
        bool upper=true,lower=true;
        if(fabs(axis.y)>1e-6f)
        {
            const float top=(static_cast<float>(SkyBattery::Desk)+5-start.y)/axis.y;
            const Ogre::Vector3 at=start+axis*top;
            const float extra=8.0f/fabs(axis.y);
            upper=top>=-extra && top<=limit+extra &&
                ((fabs(fabs(at.z)-470)<=extra && fabs(at.x)<=355+extra) ||
                 (fabs(fabs(at.x)-385)<=extra && fabs(fabs(at.z)-180)<=extra));
            // Guns occupy a small band below the main deck. Skip long handle
            // lookups for rays that never reach either battery.
            const float d=(-50.0f-start.y)/axis.y;
            if(d< -20.0f/fabs(axis.y) || d>limit+20.0f/fabs(axis.y)) lower=false;
            const Ogre::Vector3 p=start+axis*d;
            if(fabs(fabs(p.x)-253)>26+20.0f/fabs(axis.y) ||
               (fabs(p.z-696)>16+20.0f/fabs(axis.y) && fabs(p.z+865)>16+20.0f/fabs(axis.y))) lower=false;
            if(!upper && !lower) return false;
        }
        for(int slot=lower?0:SkyBattery::First;slot<(upper?SkyBattery::End:SkyBattery::First);++slot)
        {
            const MountedGunPick& bind=g_mountedGunPicks[slot];
            if(!bind.bound || !(TargetKey(bind.host)==hostId)) continue;
            Building* gun=bind.gun.getBuilding();
            if(!gun || !ReadableSpan(gun,sizeof(Building)) || gun->isDestroyed() || !gun->isPhysical() ||
               !(TargetKey(gun->getHandle())==TargetKey(bind.gun)) || gun->getBuildingClass()!=BCTYPE_TURRET ||
               !(TargetKey(gun->getMountedBuilding())==hostId) || DeckGunSlot(host,gun->pos)!=slot) continue;
            const GunRekey& ids=g_gunRekeys[slot];
            const bool stale=existing && ids.host==hostId && ids.current==TargetKey(bind.gun) &&
                ids.former==TargetKey(*existing) && !existing->getBuilding();
            const Ogre::Quaternion inv=gun->getOrientation().Inverse();
            const Ogre::Vector3 o=inv*(ray.getOrigin()-gun->pos),v=inv*dir;
            double d=0,centre=0;
            if(!DeckPlacementSnap::GunMouseDistance(o.x,o.y,o.z,v.x,v.y,v.z,stale?limit+16:limit,d,centre)) continue;
            if(existing && TargetKey(*existing)==TargetKey(bind.gun)) return false;
            if(stale && fabs(d-limit)>16) continue;
            if(stale) d=limit;
            if(d>=out.distance) continue;
            const Ogre::Vector3 n=o+v*static_cast<float>(d)-Ogre::Vector3(0,static_cast<float>(centre),0);
            out.gun=gun;out.slot=slot;out.distance=static_cast<float>(d);out.remap=stale;
            out.normal=gun->getOrientation()*n.normalisedCopy();
        }
        return out.gun!=NULL;
    }

    void LogGunMouse(const GunMouseHit& hit,const char* source)
    {
        static int lastSlot=-1;
        static DWORD stamp=0;
        const DWORD now=GetTickCount();
        if(hit.slot==lastSlot && DWORD(now-stamp)<2000) return;
        stamp=now;lastSlot=hit.slot;
        std::ostringstream ev;ev<<"DECK_GUN_MOUSE slot="<<hit.slot<<" source="<<source
            <<" building="<<hit.gun->getHandle().index<<':'<<hit.gun->getHandle().serial
            <<" stale="<<hit.remap<<" distance="<<hit.distance;
        Record(ev.str());
    }

    void AddGunMouseHit(NativeLektorPhysHit* list,const Ogre::Ray& ray,unsigned int mask)
    {
        if(list->count>list->maxSize || list->count>4096 || (list->count &&
           (!list->stuff || !ReadableSpan(list->stuff,list->count*sizeof(NativePhysHitItem))))) return;
        NativePhysHitItem* first=NULL;
        for(unsigned int i=0;i<list->count;++i)
            if(!first || list->stuff[i].distance<first->distance) first=&list->stuff[i];
        GunMouseHit hit;
        if(!FindGunMouseHit(ray,mask,first?first->distance:FLT_MAX,first?&first->object:NULL,hit)) return;
        const hand live=hit.gun->getHandle();
        if(hit.remap && first) first->object=live;
        else
        {
            for(unsigned int i=0;i<list->count;++i)
                if(TargetKey(list->stuff[i].object)==TargetKey(live)) return;
            NativePhysHitItem item;
            item.object=live;item.group=9;item.distance=hit.distance;
            g_physHitPushBack(list,&item);
        }
        LogGunMouse(hit,"all");
    }

    void AddGunMouseHit(physHit* result,const Ogre::Ray& ray,unsigned int mask)
    {
        if(!(mask & (1U<<9))) return;
        const Ogre::Ray mouse=UtilityT::getMouseRay();
        if((mouse.getOrigin()-ray.getOrigin()).squaredLength()>.01f ||
           (mouse.getDirection()-ray.getDirection()).squaredLength()>1e-8f) return;
        GunMouseHit hit;
        if(!FindGunMouseHit(ray,mask,result->hit?result->distance:FLT_MAX,result->hit?&result->hitObject:NULL,hit)) return;
        if(!hit.remap)
        {
            result->hit=true;result->distance=hit.distance;
            result->position=ray.getOrigin()+ray.getDirection().normalisedCopy()*hit.distance;
            result->normal=hit.normal;result->_group=9;result->shape=NULL;
        }
        result->hitObject=hit.gun->getHandle();
        result->_hitObjectUnsafePtr=hit.gun;
        LogGunMouse(hit,"nearest");
    }
