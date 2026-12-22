// SPDX-License-Identifier: GPL-3.0-or-later
    typedef std::pair<TargetKey,size_t> InteractionEntry;
    std::vector<InteractionEntry> g_interactionIndex;

    // Index the much smaller set of current actions. Keep the deck order
    // and native task ordering unchanged. A duplicate owner is inconclusive.
    void PrepareDeckApproaches(DeckWorldStep& world)
    {
        g_interactionIndex.clear();
        for(size_t i=0;i<g_deckSteps.size();++i)
            if(g_deckSteps[i]->hasInteraction)
                g_interactionIndex.push_back(InteractionEntry(g_deckSteps[i]->interactionSubject,i));
        if(g_interactionIndex.empty()) return;
        std::sort(g_interactionIndex.begin(),g_interactionIndex.end());
        for(size_t i=0;i<g_localMotion.stagedOwners.size();++i)
        {
            const LocalFacilityMotion::VisualOwner& owner=g_localMotion.stagedOwners[i];
            size_t j=std::lower_bound(g_interactionIndex.begin(),g_interactionIndex.end(),
                InteractionEntry(owner.second,0))-g_interactionIndex.begin();
            for(;j<g_interactionIndex.size() && g_interactionIndex[j].first==owner.second;++j)
            {
                DeckMemberStep& m=*g_deckSteps[g_interactionIndex[j].second];
                if(m.approachSeen) { m.approach.prepared=false;continue; }
                m.approachSeen=true;
                m.prepareApproach(world.children[owner.first]);
            }
        }
    }

    Vector InteractionVector(const Ogre::Vector3& p) { return Vector(p.x,p.y,p.z); }

    // Only observe PRE-step copies after a successful group commit.
    void ObserveDeckInteractions(const DeckWorldStep& world)
    {
        try
        {
            using namespace DeckInteractionFrame;
            const bool valid=world.interactionChildEpoch==InterlockedCompareExchange(&g_deckChildPhysicalEpoch,0,0) &&
                world.interactionNodeEpoch==InterlockedCompareExchange(&g_usageNodeCacheEpoch,0,0);
            size_t active=0,matched=0,continued=0,ambiguous=0,unresolved=0,unmapped=0;
            for(size_t i=0;i<g_deckSteps.size();++i)
            {
                DeckMemberStep& m=*g_deckSteps[i];
                if(!valid || !m.hasInteraction) m.interaction.clear();
                else ++active;
            }
            if(!active && !g_diagnostics) return;
            const Ogre::Vector3 bow=world.oldRotation*Ogre::Vector3::UNIT_Z;
            const Transform frame(Vector(),world.oldPosition,atan2(double(bow.x),double(bow.z)));
            g_interactionIndex.clear();
            if(active)
            {
                for(size_t i=0;i<world.children.size();++i)
                {
                    const DeckWorldChildStep& c=world.children[i];
                    if(c.completeUsage) g_interactionIndex.push_back(InteractionEntry(c.usageOwner,i));
                }
                std::sort(g_interactionIndex.begin(),g_interactionIndex.end());
            }
            Measurement worst;
            Identity<TargetKey> evidence;
            double maxAnchor=0,maxFacility=0;
            for(size_t i=0;valid && i<g_deckSteps.size();++i)
            {
                DeckMemberStep& m=*g_deckSteps[i];
                if(!m.hasInteraction) continue;
                const TargetKey& subject=m.interactionSubject;
                const size_t j=std::lower_bound(g_interactionIndex.begin(),g_interactionIndex.end(),
                    InteractionEntry(subject,0))-g_interactionIndex.begin();
                if(j==g_interactionIndex.size() || !(g_interactionIndex[j].first==subject))
                { m.interaction.clear();++unmapped;continue; }
                if(j+1<g_interactionIndex.size() && g_interactionIndex[j+1].first==subject)
                { m.interaction.clear();++ambiguous;continue; }
                const DeckWorldChildStep& c=world.children[g_interactionIndex[j].second];
                const LiveStateSnapshot& snap=*m.snapshot;
                const Vector goal=InteractionVector(snap.destination);
                if(!c.usageCount || c.usageStart>=g_deckWorldUsageNodes.size() ||
                   c.usageCount>g_deckWorldUsageNodes.size()-c.usageStart)
                { m.interaction.clear();++unresolved;continue; }
                const UsageNodeState* nodes=&g_deckWorldUsageNodes[c.usageStart];
                const int slot=choose(nodes,c.usageCount,m.interactionTask,goal);
                if(slot<0)
                {
                    m.interaction.clear();
                    if(slot==AMBIGUOUS) ++ambiguous;else ++unresolved;
                    continue;
                }
                Identity<TargetKey> key;
                key.ship=TargetKey(m.context->platform);key.person=TargetKey(m.context->person);
                key.building=subject;key.voyage=g_interactionVoyage;
                key.children=world.interactionChildEpoch;key.nodes=world.interactionNodeEpoch;
                key.count=static_cast<unsigned int>(c.usageCount);key.slot=slot;
                Measurement sample;
                if(!m.interaction.sample(key,frame,point(nodes[slot]),c.oldPos,
                    InteractionVector(snap.position),m.interactionTask,goal,
                    InteractionVector(snap.pathDestination),sample))
                { ++unresolved;continue; }
                if(!matched || sample.relativeDrift>worst.relativeDrift) { worst=sample;evidence=key; }
                maxAnchor=(std::max)(maxAnchor,sample.drift);
                maxFacility=(std::max)(maxFacility,sample.facilityDrift);
                ++matched;if(sample.continued) ++continued;
            }
            if(!matched && !ambiguous && !unresolved && !g_diagnostics) return;
            std::ostringstream line;
            line<<"DECK_INTERACTION_COMPARE valid="<<valid<<" activeSubjects="<<active
                <<" matched="<<matched<<" continued="<<continued<<" ambiguous="<<ambiguous
                <<" unresolved="<<unresolved<<" unmapped="<<unmapped
                <<" maxAnchorDrift="<<maxAnchor<<" maxFacilityDrift="<<maxFacility
                <<" maxFacilityRelativeDrift="<<worst.relativeDrift;
            if(matched)
                line<<" samplePerson="<<evidence.person.values[3]<<':'<<evidence.person.values[4]
                    <<" building="<<evidence.building.values[3]<<':'<<evidence.building.values[4]
                    <<" slot="<<evidence.slot<<" nodeDrift="<<worst.drift<<" personGap="<<worst.personGap
                    <<" destinationGap="<<worst.goalGap<<" pathGap="<<worst.pathGap<<" taskGap="<<worst.taskGap;
            Record(line.str());
        }
        catch(...)
        {
            // Observation failure must not cancel an already committed step.
            for(size_t i=0;i<g_deckSteps.size();++i) g_deckSteps[i]->interaction.clear();
        }
    }
