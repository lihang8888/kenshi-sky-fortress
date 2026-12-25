// SPDX-License-Identifier: GPL-3.0-or-later
// Only sample in a committed ship pose on the main thread. Recovery uses
// the same private-world lock and live physics gate as RecoverDeckEdge.
    void SampleEnvelopeAnchor(NativeDeckCharacter::Context& c,Building* host,CharMovement* m,DWORD now)
    {
        DeckEnvelope::Anchor& a=c.envelope;
        HavokCharacter* actor=c.character;
        if(!host || !actor || !m || m->havokCharacter!=actor || !c.liveShiftVerified ||
           !c.proxy || !c.shared || c.shared->primaryComponent<0 || !c.deck.sourceReady() ||
           actor->characterState==HavokCharacter::MANUAL || !(actor->radius>0 && actor->radius<=.8f) ||
           GangwayOpen() || g_loadRecoveryPending || g_follow.active() || g_sync.busy())
        { a.clear();return; }
        // In particular, don't run a body fan on every fast-flight substep.
        if(c.envelopeChecked && DWORD(now-c.envelopeChecked)<50UL) return;
        c.envelopeChecked=now;
        NativeDeckCharacter::Scope scope(c);
        const Vector h=NativeDeckProbe::Value(NativeDeckProbe::At<TransientSeeds::Point4>(&actor->position,0))*10;
        const Vector offset=h-c.platformPosition;
        if(offset.x*offset.x+offset.z*offset.z<560*560)
        { a.clear();return; }
        const DeckRigid::Transform ship(Vector(),c.platformPosition,LocalHeading(c.platformRotation));
        const Vector local=ship.inverse().point(h);
        double cap=0;
        if(!DeckEnvelope::roof(local,cap) || local.y< -50 || local.y>380)
        { a.clear();return; }
        if(!host->isPhysical() || !c.sameRotation(host->getOrientation()) ||
           !DeckCharacterPolicy::SamePlatformPose(c.platformPosition,PositionOf(host)) ||
           !FollowEligible(c.person.getCharacter()) || ou->isLoadingFromASaveGame())
        { a.clear();return; }
        const unsigned int epoch=DeckChildGeneration();
        if(!a.current(now,epoch,c.shared->navChildFingerprint) || !a.withinReach(local)) a.clear();
        const Vector delta=local-a.local;
        if(a.layer>=0 && delta.dot(delta)<1 && DWORD(now-a.stamp)<350UL) return;
        const Vector feet(m->pos.x,m->pos.y,m->pos.z);
        if(!DeckCharacterPolicy::OnSurface(feet,h) || !ou->physics ||
           TemplateID(host)!="100005-FloatingBaseMovementLab.mod") return;
        const std::map<std::string,std::set<TargetKey> >::const_iterator children=
            g_deckChildKeySet.find(VehicleUID(host));
        if(children==g_deckChildKeySet.end() || children->second.empty()) return;
        NativePlatformMotion::TryLock gate;
        if(!gate.locked() || !ou->physics->queuesAreClearMT()) return;
        const int original=m->getCurrentFloor();
        DeckEdgeSurface surface(c,host,original);
        surface.enrolled=&children->second;
        const double radius=(std::max)(4.0,10.0*actor->radius);
        const int layers[]={original,0,1,2,3};
        for(int i=0;i<5;++i)
        {
            if((i && layers[i]==original) || layers[i]<0 || layers[i]>3) continue;
            surface.layer=layers[i];
            Vector point;unsigned int face=~0U;
            if(!DeckEnvelope::verify(surface,ship,h,radius,point,face)) continue;
            if(!LiveDeckChild(host,surface.centre.hitObject) || epoch!=DeckChildGeneration()) return;
            const bool first=!a.sampled;
            c.envelopeOwner=surface.centre.hitObject;
            a.local=ship.inverse().point(point);a.stamp=now;a.epoch=epoch;
            a.layout=c.shared->navChildFingerprint;a.group=surface.centre.group();a.layer=surface.layer;
            a.sampled=true;
            if(first)
            {
                std::ostringstream ev;
                ev<<"DECK_ENVELOPE_ANCHOR character="<<c.person.index<<':'<<c.person.serial
                  <<" owner="<<c.envelopeOwner.index<<':'<<c.envelopeOwner.serial<<" layer="<<a.layer
                  <<" local=("<<a.local.x<<','<<a.local.y<<','<<a.local.z<<") roof="<<cap;
                Record(ev.str());
            }
            return;
        }
    }

    bool RestoreEnvelopeAnchor(DeckEdgeSurface& surface,const Vector& feet,const Vector& h,
        double radius,Vector& point,unsigned int& face)
    {
        NativeDeckCharacter::Context& c=surface.member;
        Building* host=surface.host;
        const DeckEnvelope::Anchor& a=c.envelope;
        if(!a.current(GetTickCount(),DeckChildGeneration(),c.shared->navChildFingerprint) ||
           g_follow.active() || g_sync.busy() || c.platform.getBuilding()!=host) return false;
        const DeckRigid::Transform ship(Vector(),c.platformPosition,LocalHeading(c.platformRotation));
        const DeckRigid::Transform local=ship.inverse();
        if(!a.crossed(local.point(feet),local.point(h),!GangwayOpen())) return false;
        // A walker straddling the lip can be just outside the one-unit
        // search used for exact vertical repair. Do not use this wider
        // projection itself as a destination.
        Vector source;unsigned int key=~0U;
        const bool nearby=surface.project(h,3,source,key) && DeckEnvelope::NearSource(h,source);
        const std::map<std::string,std::set<TargetKey> >::const_iterator children=
            g_deckChildKeySet.find(VehicleUID(host));
        if(children==g_deckChildKeySet.end() || !children->second.count(TargetKey(c.envelopeOwner)) ||
           !LiveDeckChild(host,c.envelopeOwner)) return false;
        DeckEdgeSurface landing(c,host,a.layer);
        landing.enrolled=&children->second;
        if(!nearby)
        {
            // No private face under the actor. Require an actual contact
            // with the very same building and floor as a fresh anchor.
            if(!DeckEnvelope::RecentFloor(a,local.point(h),GetTickCount()) ||
               !landing.supported(h,0) || landing.centre.group()!=a.group ||
               !(TargetKey(landing.centre.hitObject)==TargetKey(c.envelopeOwner))) return false;
        }
        if(!DeckEnvelope::verify(landing,ship,ship.point(a.local),radius,point,face) ||
           !(TargetKey(landing.centre.hitObject)==TargetKey(c.envelopeOwner)) ||
           landing.centre.group()!=a.group || a.epoch!=DeckChildGeneration()) return false;
        surface.centre=landing.centre;surface.layer=a.layer;
        return true;
    }

    // Recheck the previous committed feet at the restored ship pose.
    // No remembered collision pointer, face or floor hit is trusted.
    bool RestoreFlightFooting(DeckEdgeSurface& surface,const Vector& feet,const Vector& h,
                              double radius,Vector& point,unsigned int& face)
    {
        NativeDeckCharacter::Context& c=surface.member;
        Building* host=surface.host;
        const DeckEnvelope::FlightFooting& last=c.flightFooting;
        if(g_follow.active() || g_sync.busy() ||
           !last.candidate(feet,h,c.platformPosition,!GangwayOpen(),c.shifts,GetTickCount(),
                           DeckChildGeneration(),c.shared->navChildFingerprint)) return false;
        const DeckRigid::Transform ship(Vector(),c.platformPosition,LocalHeading(c.platformRotation));
        DeckEdgeSurface landing(c,host,last.layer,true);
        if(!DeckEnvelope::verify(landing,ship,last.point,radius,point,face)) return false;
        const hand& id=landing.centre.hitObject;
        if(!(TargetKey(id)==TargetKey(c.platform)) && !LiveDeckChild(host,id)) return false;
        if(last.epoch!=DeckChildGeneration()) return false;
        surface.centre=landing.centre;surface.layer=last.layer;
        return true;
    }
