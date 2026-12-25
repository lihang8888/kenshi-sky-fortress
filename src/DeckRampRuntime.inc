// SPDX-License-Identifier: GPL-3.0-or-later
// Caller holds the private world and physics gates.
    bool ChildFloorContact(Building* host,const Vector& feet,const Vector& h,const physHit& centre,bool& flat)
    {
        if(!centre.hit || centre._traceWasAborted || !centre.hitObject.isValid() ||
           !host || TemplateID(host)!="100005-FloatingBaseMovementLab.mod") return false;
        const Vector hit(centre.position.x,centre.position.y,centre.position.z);
        const Vector n(centre.normal.x,centre.normal.y,centre.normal.z);
        flat=DeckGroundCoherence::LandingContact(feet,h,hit,n);
        if(!flat && !DeckGroundCoherence::RampContact(feet,h,hit,n,DeckGroundCoherence::RampProbeDepth(feet,h))) return false;
        const std::map<std::string,std::set<TargetKey> >::const_iterator children=
            g_deckChildKeySet.find(VehicleUID(host));
        return children!=g_deckChildKeySet.end() && children->second.count(TargetKey(centre.hitObject)) &&
            LiveDeckChild(host,centre.hitObject);
    }

    struct ChildRampSurface
    {
        physHit& centre;
        int layer;
        ChildRampSurface(physHit& hit,int floor):centre(hit),layer(floor) {}
        bool rampPoint(const Vector& p,const Vector& n)
        {
            physHit test(true,true,static_cast<float>(p.y-2));
            UtilityT::traceFloorHeight(test,Ogre::Vector3(static_cast<float>(p.x),
                static_cast<float>(p.y+2),static_cast<float>(p.z)),layer);
            return test.hit && !test._traceWasAborted && test.hitObject.isValid() &&
                TargetKey(test.hitObject)==TargetKey(centre.hitObject) && test.group()==centre.group() &&
                DeckGroundCoherence::RampSample(p,n,Vector(test.position.x,test.position.y,test.position.z),
                    Vector(test.normal.x,test.normal.y,test.normal.z));
        }
    };

    // Resolve only in the last committed pose, before the group snapshot.
    // Never change a path, horizontal position or Havok state here.
    bool ResolveChildFloor(NativeDeckCharacter::Context& c,CharMovement* m,const Vector& h)
    {
        const Vector feet(m->pos.x,m->pos.y,m->pos.z);
        const double depth=DeckGroundCoherence::RampProbeDepth(feet,h);
        if(!DeckGroundCoherence::RampSplit(feet,h,depth) || !c.shared || c.shared->primaryComponent<0 ||
           m->movementMode!=MOVE_NORMAL || m->animationOverride ||
           c.character->characterState==HavokCharacter::MANUAL ||
           !(c.character->radius>0 && c.character->radius<=.8f) ||
           g_loadRecoveryPending || g_sync.busy() || g_follow.active() || GangwayOpen() ||
           !ou->physics || ou->isLoadingFromASaveGame()) return false;
        Building* host=c.platform.getBuilding();
        if(!host || !host->isPhysical() || !c.sameRotation(host->getOrientation()) ||
           !DeckCharacterPolicy::SamePlatformPose(c.platformPosition,PositionOf(host))) return false;
        NativeDeckCharacter::Scope scope(c);
        if(DeckCharacterPolicy::FaceKeyComponent(c.shared->faceComponents,c.character->currentFace)
            !=c.shared->primaryComponent) return false;
        const int layer=m->getCurrentFloor();
        if(layer<0 || layer>3) return false;
        const unsigned int epoch=DeckChildGeneration();
        NativePlatformMotion::TryLock gate;
        if(!gate.locked() || !ou->physics->queuesAreClearMT()) return false;
        // Cast from the original feet so a valid upper floor always wins.
        DeckFloorTrace trace;
        physHit hit(true,true,static_cast<float>(feet.y-depth-4));
        bool flat=false;
        if(!TraceDeckFloor(host,m->pos,layer,hit,static_cast<float>(depth),NULL,NULL,&trace) ||
           !ChildFloorContact(host,feet,h,hit,flat) ||
           !DeckGroundCoherence::RampLayers(trace.rows,trace.count,hit.hitObject.index,
               hit.hitObject.serial,hit.position.y)) return false;
        const Vector contact(hit.position.x,hit.position.y,hit.position.z);
        const Vector normal(hit.normal.x,hit.normal.y,hit.normal.z);
        Vector nav;
        unsigned int key=c.deck.closest(h,nav,Vector(2,5,2));
        if(flat && (key==~0U || DeckCharacterPolicy::FaceKeyComponent(c.shared->faceComponents,key)!=c.shared->primaryComponent))
        {
            if(!NativeDeckCharacter::ProjectToPrimaryComponent(c.deck,c.shared->faceComponents,
                c.shared->primaryComponent,h,nav,key)) return false;
        }
        if(key==~0U || !c.proxy->validateFaceKey(key) ||
           DeckCharacterPolicy::FaceKeyComponent(c.shared->faceComponents,key)!=c.shared->primaryComponent ||
           !(flat?DeckGroundCoherence::LandingNavigation(h,contact,nav):
              DeckGroundCoherence::RampNavigation(h,contact,normal,nav))) return false;
        ChildRampSurface surface(hit,layer);
        const double radius=(std::max)(2.0,5.0*c.character->radius);
        if(!(flat?DeckGroundCoherence::LandingFootprint(surface,contact,normal,radius):
                  DeckGroundCoherence::RampFootprint(surface,contact,normal,radius)) ||
           epoch!=DeckChildGeneration()) return false;
        m->pos.y=static_cast<float>(nav.y);m->building=hit.hitObject;m->floorGroup=hit.group();
        std::ostringstream ev;ev<<(flat?"DECK_CHILD_LANDING_COHERENT character=":"DECK_CHILD_RAMP_COHERENT character=")<<c.person.index<<':'<<c.person.serial
            <<" owner="<<hit.hitObject.index<<':'<<hit.hitObject.serial<<" beforeY="<<feet.y
            <<" havokY="<<h.y<<" privateY="<<nav.y<<" physicalY="<<contact.y
            <<" face="<<key<<" shifts="<<c.shifts<<" probeDepth="<<depth;
        Record(ev.str());
        return true;
    }
