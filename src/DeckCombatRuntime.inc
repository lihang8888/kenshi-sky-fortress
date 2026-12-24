// SPDX-License-Identifier: GPL-3.0-or-later
// Included beside MatchesCode. Native callbacks may run off the UI thread.
// Only borrow live arguments. Never resolve character handles or rebuild
// ship/world geometry from combat code.
namespace ShipCombat
{
    using NativeDeckProbe::At;
    typedef bool (*Distance)(void*);
    typedef void (*Box)(GameWorld*,lektor<RootObject*>&,const Ogre::Vector3&,const Ogre::Vector3&,const Ogre::Quaternion&,itemType,int,RootObject*);
    static Distance distance=NULL;
    static Box box=NULL;
    static intptr_t boxCaller=0;
    static volatile LONG active=0;
    static volatile LONG checks=0,rejected=0,contacts=0;

    inline bool enabled() { return active && NativeDeckCharacter::registry.enabled; }

    struct Actor
    {
        Character* who;
        CharMovement* movement;
        HavokCharacter* nav;
        bool aboard;
        explicit Actor(Character* c):who(c),movement(c?c->getMovement():NULL),
            nav(movement?movement->havokCharacter:NULL),aboard(false)
        {
            if(!nav) return;
            const DeckContext member=NativeDeckCharacter::registry.forCharacter(nav);
            aboard=member && TargetKey(member->person)==TargetKey(c->getHandle());
        }
        float navY() const
        { return At<TransientSeeds::Point4>(&nav->position,0).values[1]*10.f; }
        void describe(std::ostream& out,const char* role) const
        {
            if(!who) {out<<" "<<role<<"=none";return;}
            const hand& h=who->getHandle();
            out<<" "<<role<<"="<<h.index<<':'<<h.serial<<" "<<role<<"Deck="<<aboard;
            if(movement) out<<" "<<role<<"Pos="<<movement->getPosition();
            if(nav) out<<" "<<role<<"NavY="<<navY();
        }
    };
    bool falseBoarding(const Actor& a,const Actor& b)
    {
        if(!a.nav || !b.nav || a.aboard==b.aboard || !g_publicNavExclude.active) return false;
        const Actor& ground=a.aboard?b:a;
        const Actor& deck=a.aboard?a:b;
        const Ogre::Vector3 pos=ground.movement->getPosition();
        const float y=ground.navY();
        if(!(pos.y-y>96.f)) return false;
        DeckAirShadow::Bounds bounds;
        return g_shipAirShadow.snapshot(bounds) &&
            DeckCombat::falseBoarding(bounds.splitGround(pos.x,pos.z,pos.y,y),
                y,deck.navY(),deck.movement->getPosition().y) &&
            !ground.who->isBeingCarried() && !ground.who->isPlayerCharacter();
    }
    bool apart(const Actor& a,const Actor& b)
    {
        if(!a.nav || !b.nav || a.aboard==b.aboard) return false;
        const float ay=a.movement->getPosition().y,by=b.movement->getPosition().y;
        if(!DeckCombat::apart(a.aboard,b.aboard,ay,by)) return false;
        // A stale render pose alone must not deny an otherwise valid attack.
        const float ac=a.who->getPosition().y,bc=b.who->getPosition().y;
        return DeckCombat::apart(a.aboard,b.aboard,ac,bc) && (ay>by)==(ac>bc);
    }

    bool sample(LONG n) { return n<=16 || (n>0 && (n&(n-1))==0); }
    bool InRange(void* combat)
    {
        if(enabled() && combat)
        {
            Actor a(At<Character*>(combat,0x188)),b(At<Character*>(combat,0x290));
            const bool split=falseBoarding(a,b);
            if(split || apart(a,b))
            {
                const LONG n=InterlockedIncrement(&checks);
                if(sample(n))
                {
                    std::ostringstream out;out<<"DECK_COMBAT_RANGE denied="<<n<<" split="<<split;
                    a.describe(out,"from");b.describe(out,"to");Record(out.str());
                }
                return false;
            }
        }
        return distance(combat);
    }

    struct Candidates
    {
        Actor attacker;
        const Ogre::Vector3& center;
        const Ogre::Vector3& half;
        Candidates(Character* c,const Ogre::Vector3& p,const Ogre::Vector3& h):attacker(c),center(p),half(h){}
        bool operator()(RootObject* target)
        {
            // getObjectsWithinBox already type-checked every result.
            Actor victim(static_cast<Character*>(target));
            if(!attacker.aboard && !victim.aboard) return false;
            const bool split=falseBoarding(attacker,victim);
            const bool deny=split || (apart(attacker,victim) &&
                DeckCombat::outside(victim.movement->getPosition().y,center.y,half.x,half.y,half.z));
            const LONG n=InterlockedIncrement(deny?&rejected:&contacts);
            if(sample(n))
            {
                std::ostringstream out;out<<"DECK_COMBAT_BOX blocked="<<deny<<" count="<<n
                    <<" split="<<split<<" center="<<center<<" half="<<half;
                attacker.describe(out,"from");victim.describe(out,"to");Record(out.str());
            }
            return deny;
        }
    };
    __declspec(noinline) void Query(GameWorld* world,lektor<RootObject*>& result,const Ogre::Vector3& center,
        const Ogre::Vector3& half,const Ogre::Quaternion& q,itemType type,int limit,RootObject* owner)
    {
        const intptr_t caller=reinterpret_cast<intptr_t>(_ReturnAddress());
        box(world,result,center,half,q,type,limit,owner);
        if(caller!=boxCaller || type!=CHARACTER || limit!=20 || !owner || !enabled() ||
            !result.stuff || !result.count || result.count>20 || result.count>result.maxSize) return;
        Candidates test(static_cast<Character*>(owner),center,half);
        result.count=DeckCombat::filter(result.stuff,result.count,test);
    }

    void Install(intptr_t base)
    {
        const bool known=MatchesCode(base+0x60BBE0,0x1C7,0x15221E32U) &&
            MatchesCode(base+0x7857A0,0x2E7,0xB9A86049U) &&
            MatchesCode(base+0x608204,0x3F,0xB88F31C9U);
        boxCaller=base+0x608243;
        const bool ready=known &&
            KenshiLib::SUCCESS==KenshiLib::AddHook(base+0x7857A0,Query,&box) &&
            KenshiLib::SUCCESS==KenshiLib::AddHook(base+0x60BBE0,InRange,&distance);
        if(ready) InterlockedExchange(&active,1);
        std::ostringstream out;out<<"DECK_COMBAT ready="<<ready<<" known="<<known;
        Record(out.str());
    }
}
