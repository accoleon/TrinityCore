B='src/server/game/Bots/'
def sub(f,a,b,n=1):
    s=open(f).read(); assert s.count(a)>=1,(f,a[:70],s.count(a)); open(f,'w').write(s.replace(a,b,n))
# timeline
sub(B+'BotTimeline.h','''    /// Claims on \\a member (all of the party's when empty), stale ones dropped.''','''    /// One ability of \\a list that hits the party as `PartyHitMs` counts it: its first damage and the end of its last hit, ms from now.
    struct PartyHit
    {
        ObjectGuid Caster;
        uint32 SpellId = 0;
        uint32 InMs = 0;
        uint32 EndInMs = 0;
        bool Casting = false;           // its cast bar or its ticks run: it lands when it says, a cast still to begin may slide
    };
    static std::vector<PartyHit> PartyHits(List const& list, float pct, std::vector<ObjectGuid> const& tanks, uint32 nowMs);

    /// Claims on \\a member (all of the party's when empty), stale ones dropped.''')
f=B+'BotTimeline.cpp'
s=open(f).read()
a=s.index('int32 BotTimeline::PartyHitMs('); b=s.index('BotTimeline::View BotTimeline::Evaluate(')
s=s[:a]+'''std::vector<BotTimeline::PartyHit> BotTimeline::PartyHits(List const& list, float pct, std::vector<ObjectGuid> const& tanks, uint32 nowMs)
{
    int32 const age = int32(nowMs - list.BuiltMs);
    std::vector<PartyHit> hits;
    for (Entry const& entry : list.Entries)
    {
        if (!entry.SpellId)
            continue;
        uint32 members = 0;
        int32 first = std::numeric_limits<int32>::max();
        int32 end = 0;
        bool ticking = false;
        for (Target const& target : entry.Targets)
        {
            if (target.SplitOver > 1 || std::find(tanks.begin(), tanks.end(), target.Member) != tanks.end())
                continue;
            auto const member = std::find_if(list.Members.begin(), list.Members.end(), [&](Member const& of) { return of.Guid == target.Member; });
            if (member == list.Members.end() || target.TotalUnreduced * 100.0f < pct * float(std::max<uint64>(1, member->MaxHealth)))
                continue;
            ++members;
            int32 const landMs = int32(target.HitDamage > 0.0f ? target.ImpactMs : target.TickStartMs) - age;
            first = std::min(first, target.OnAura ? 0 : std::max(0, landMs));
            end = std::max(end, std::max(0, landMs + int32(target.DurationMs)));
            ticking = ticking || target.OnAura;
        }
        if (members >= 2)
            hits.push_back({ entry.Caster, entry.SpellId, uint32(first), uint32(std::max(first, end)),
                ticking || entry.Source == std::string_view("cast_bar") });
    }
    return hits;
}

int32 BotTimeline::PartyHitMs(List const& list, float pct, std::vector<ObjectGuid> const& tanks, uint32 nowMs)
{
    int32 next = -1;
    for (PartyHit const& hit : PartyHits(list, pct, tanks, nowMs))
        if (next < 0 || int32(hit.InMs) < next)
            next = int32(hit.InMs);
    return next;
}

'''+s[b:]
open(f,'w').write(s)
# rotation mgr: shared tanks
sub(B+'BotRotationMgr.h','''    int32 PartyHitMs(Player* bot, float pct) const;
''','''    int32 PartyHitMs(Player* bot, float pct) const;
    /// The abilities on the bot's party's timeline that hit two or more members other than its tanks for \\a pct percent of their
    /// maximum health (`BotTimeline::PartyHits`).
    std::vector<BotTimeline::PartyHit> PartyHits(Player* bot, float pct) const;
''')
f=B+'BotRotationMgrTimeline.cpp'
s=open(f).read(); a=s.index('int32 BotRotationMgr::PartyHitMs('); b=s.index('void BotRotationMgr::NoteDefensiveSkippedForExternal')
s=s[:a]+'''std::vector<BotTimeline::PartyHit> BotRotationMgr::PartyHits(Player* bot, float pct) const
{
    Group const* const group = bot->GetGroup();
    if (!group || !bot->IsInCombat())
        return {};
    BotTimeline::ListPtr const list = AcquireTimeline(bot);
    if (!list)
        return {};
    std::vector<ObjectGuid> tanks;
    for (GroupReference const& reference : group->GetMembers())
        if (Player const* const member = reference.GetSource())
            if (member->GetMap() == bot->GetMap() && sBotLfgMgr->IsPartyTank(member))
                tanks.push_back(member->GetGUID());
    return BotTimeline::PartyHits(*list, pct, tanks, GameTime::GetGameTimeMS());
}

int32 BotRotationMgr::PartyHitMs(Player* bot, float pct) const
{
    int32 next = -1;
    for (BotTimeline::PartyHit const& hit : PartyHits(bot, pct))
        if (next < 0 || int32(hit.InMs) < next)
            next = int32(hit.InMs);
    return next;
}

'''+s[b:]
open(f,'w').write(s)
# planner
h=B+'BotCooldownPlanner.h'
sub(h,'''        bool Overwhelmed = false;       // the party''','''        bool Strike = false;            // a hit on the whole party (`PartyStrike`): it is answered before a projection, out of the reserve too
        bool Overwhelmed = false;       // the party''')
sub(h,'''        bool Held = false;              // the sequence''','''        bool Reserved = false;          // left for later in the fight (`KeptInReserve`): only a `Strike` takes it
        bool Held = false;              // the sequence''')
sub(h,'''    /// The healing one member other than the tank receives a second, its own''','''    /// One hit on the whole party outside a boss encounter's plan (game time): a creature of a gather casts an ability that costs
    /// each member most of its health, and casts it again while it lives.
    struct PartyStrike
    {
        ObjectGuid Caster;
        uint32 Spell = 0;
        uint32 SinceMs = 0;             // when it was first due: its key, stable while its landing is read again
        uint32 LandMs = 0;
        uint32 EndMs = 0;

        uint64 Key() const { return (uint64(SinceMs) << 24) | (Spell & 0xFFFFFF); }
        /// It lands within \\a leadMs or its hits still fall.
        bool Due(uint32 nowMs, uint32 leadMs) const { return !After(LandMs, nowMs + leadMs) && After(EndMs, nowMs); }
    };

    /// Notes a hit read from the timeline: the one of the same caster and spell that is still due or falling moves with it, any
    /// other is a new one.
    void NoteStrike(std::vector<PartyStrike>& strikes, ObjectGuid caster, uint32 spell, uint32 landMs, uint32 endMs);

    /// Whether a party's last ready group cooldown (\\a ready of them left) is kept for the next hit on the whole party: a creature that
    /// dealt one lives (\\a striker), none is due now, and neither two members nor one at `LastLowPct` or less die without it.
    constexpr float LastLowPct = 20.0f;
    bool KeepsLast(uint32 ready, bool striker, Pressure const& pressure);

    /// The healing one member other than the tank receives a second, its own''')
c=B+'BotCooldownPlanner.cpp'
sub(c,'''    // ---- Planner ----''','''    void NoteStrike(std::vector<PartyStrike>& strikes, ObjectGuid caster, uint32 spell, uint32 landMs, uint32 endMs)
    {
        for (PartyStrike& strike : strikes)
            if (strike.Caster == caster && strike.Spell == spell && !After(landMs, strike.EndMs))
            {
                strike.LandMs = After(strike.LandMs, landMs) ? landMs : strike.LandMs;
                strike.EndMs = After(endMs, strike.EndMs) ? endMs : strike.EndMs;
                return;
            }
        strikes.push_back({ caster, spell, landMs, landMs, endMs });
    }

    bool KeepsLast(uint32 ready, bool striker, Pressure const& pressure)
    {
        return striker && ready <= 1 && pressure.Dying < ReserveDying && pressure.LowPct > LastLowPct;
    }

    // ---- Planner ----''')
sub(c,'''                return a->Kind == WindowKind::RaidCooldown;
''','''                return a->Kind == WindowKind::RaidCooldown;
            if (a->Strike != b->Strike)
                return a->Strike;
''')
sub(c,'''                    if (!fits || cooldown.ReadyInMs)
''','''                    if (!fits || cooldown.ReadyInMs || (cooldown.Reserved && !window->Strike))
''')
sub(B+'BotInstanceController.h','''    std::map<ObjectGuid, std::vector<BotCooldownPlan::PlanEntry>> Later;           // bot-state: owner BotCooldownBoard
''','''    std::map<ObjectGuid, std::vector<BotCooldownPlan::PlanEntry>> Later;           // bot-state: owner BotCooldownBoard
    /// Keyed by party: the hits on the whole party its gather's living creatures dealt or cast (`BotCooldownPlan::PartyStrike`).
    std::map<ObjectGuid, std::vector<BotCooldownPlan::PartyStrike>> Strikes;       // bot-state: owner BotCooldownBoard
    /// The parties whose last ready group cooldown is kept for the next such hit (`BotCooldownPlan::KeepsLast`).
    std::set<ObjectGuid> LastKept;                                                 // bot-state: owner BotCooldownBoard
''')
o=B+'BotRotationMgrCooldownOrders.cpp'
sub(o,'''    constexpr uint32 BOT_COOLDOWN_DEFAULT_EFFECT_MS = 6000;
''','''    constexpr uint32 BOT_COOLDOWN_DEFAULT_EFFECT_MS = 6000;
    /// An ability that costs two or more members this share of their maximum health is a hit on the whole party (`PartyStrike`); its
    /// group cooldown is ordered this long before it lands.
    constexpr float BOT_COOLDOWN_STRIKE_PCT = 80.0f;
    constexpr uint32 BOT_COOLDOWN_STRIKE_LEAD_MS = 1000;
''')
sub(o,'''            // A projection of a gather whose damage has not landed opens no window.
            std::optional<BotCooldownPlan::Pressure> const pressure = GatherPressure(group, map);
''','''            // A projection of a gather whose damage has not landed opens no window.
            std::optional<BotCooldownPlan::Pressure> const pressure = GatherPressure(group, map);
            // A hit on the whole party does: every one of a gather's creature gets one group cooldown as it lands.
            bool struck = false;
            std::vector<BotCooldownPlan::PartyStrike>& strikes = cooldowns.Strikes[groupGuid];
            std::erase_if(strikes, [&](BotCooldownPlan::PartyStrike const& strike)
            {
                Creature const* const caster = map->GetCreature(strike.Caster);
                return !pressure || !caster || !caster->IsAlive() || !caster->IsInCombat();
            });
            if (pressure && anchor)
            {
                for (BotTimeline::PartyHit const& hit : PartyHits(anchor, BOT_COOLDOWN_STRIKE_PCT))
                    if (hit.Casting && hit.Caster.IsCreature())
                        BotCooldownPlan::NoteStrike(strikes, hit.Caster, hit.SpellId, now + hit.InMs, now + hit.EndInMs);
                for (BotCooldownPlan::PartyStrike const& strike : strikes)
                    if (strike.Due(now, BOT_COOLDOWN_STRIKE_LEAD_MS))
                    {
                        BotCooldownPlan::Window window;
                        window.Key = strike.Key();
                        window.Party = groupGuid;
                        window.Kind = BotCooldownPlan::WindowKind::GroupDeadly;
                        window.DriverSpell = strike.Spell;
                        window.StartMs = strike.LandMs;
                        window.EndMs = strike.EndMs;
                        window.Strike = true;
                        snapshot.Windows.push_back(window);
                        struck = true;
                    }
            }
''')
sub(o,'''                window.Overwhelmed = pressure && BotCooldownPlan::Overwhelmed(*pressure);
                snapshot.Windows.push_back(window);
            }
''','''                window.Overwhelmed = pressure && BotCooldownPlan::Overwhelmed(*pressure);
                snapshot.Windows.push_back(window);
            }
            uint32 readyCooldowns = 0;
''')
sub(o,'''                        if (!cooldown.ReadyInMs && pressure && BotCooldownPlan::KeptInReserve(board, agent.Bot, *pressure, now))
                            cooldown.ReadyInMs = 1;
''','''                        cooldown.Reserved = !cooldown.ReadyInMs && pressure && BotCooldownPlan::KeptInReserve(board, agent.Bot, *pressure, now);
                        if (!cooldown.ReadyInMs && cooldown.Deadly && agent.Alive)
                            ++readyCooldowns;
''')
sub(o,'''                snapshot.Agents.push_back(std::move(agent));
            }
''','''                snapshot.Agents.push_back(std::move(agent));
            }
            cooldowns.LastKept.erase(groupGuid);
            if (pressure && BotCooldownPlan::KeepsLast(readyCooldowns, !strikes.empty(), *pressure))
            {
                if (!struck)
                    cooldowns.LastKept.insert(groupGuid);
                std::erase_if(snapshot.Windows, [&](BotCooldownPlan::Window const& window)
                    { return window.Party == groupGuid && window.Kind == BotCooldownPlan::WindowKind::GroupDeadly && !window.Strike; });
            }
            else if (pressure && BotCooldownPlan::Overwhelmed(*pressure))
                for (BotCooldownPlan::Window& window : snapshot.Windows)
                    if (window.Party == groupGuid && window.Strike)
                        window.Overwhelmed = true;
''')
sub(o,'''        auto const sequence = controller->CooldownBoard().Sequence.find(party);
''','''        // The party's last one waits for the next hit on all of it.
        if (pressure && controller->CooldownBoard().LastKept.contains(party))
            return true;
        auto const sequence = controller->CooldownBoard().Sequence.find(party);
''')
sub('tests/game/BotTimelineClaims.cpp','''TEST_CASE("Timeline: a cone the member still has the time to leave is no''','''TEST_CASE("Timeline: a hit on the whole party names its caster, its span and whether it is being cast", "[bottimeline]")
{
    BotTimeline::List list;
    list.BuiltMs = Now;
    BotTimeline::Entry cast;
    cast.Caster = Guid(500);
    cast.SpellId = Feast;
    cast.Source = "cast_bar";
    for (uint64 low = 1; low <= 3; ++low)
    {
        BotTimeline::Member member;
        member.Guid = Guid(low);
        member.Health = member.MaxHealth = 1000;
        list.Members.push_back(member);
        BotTimeline::Target target;
        target.Member = member.Guid;
        target.TickStartMs = 2500;
        target.DurationMs = 5000;
        target.TotalUnreduced = 1150.0f;
        cast.Targets.push_back(target);
    }
    list.Entries.push_back(cast);
    std::vector<BotTimeline::PartyHit> hits = BotTimeline::PartyHits(list, 80.0f, { Guid(1) }, Now + 500);
    REQUIRE(hits.size() == 1);
    CHECK(hits[0].Caster == Guid(500));
    CHECK(hits[0].SpellId == Feast);
    CHECK(hits[0].InMs == 2000);
    CHECK(hits[0].EndInMs == 7000);
    CHECK(hits[0].Casting);
    // A cast its caster has still to begin may slide.
    list.Entries[0].Source = "update_ic";
    CHECK_FALSE(BotTimeline::PartyHits(list, 80.0f, { Guid(1) }, Now)[0].Casting);
    CHECK(BotTimeline::PartyHits(list, 120.0f, { Guid(1) }, Now).empty());
}

TEST_CASE("Timeline: a cone the member still has the time to leave is no''')
sub('tests/game/BotCooldownSequence.cpp','''TEST_CASE("Member healing: the healing of a hurt party''','''TEST_CASE("Gather: every hit on the whole party gets a group cooldown", "[botcooldownplan]")
{
    constexpr uint32 Feast = 700;
    constexpr uint32 SpiritLink = 98008;
    std::vector<BotCooldownPlan::PartyStrike> strikes;
    BotCooldownPlan::NoteStrike(strikes, Guid(500), Feast, Now + 1500, Now + 6500);
    uint64 const first = strikes[0].Key();
    // Read again while it is cast and while it falls it is the same hit; the caster's next one is another.
    BotCooldownPlan::NoteStrike(strikes, Guid(500), Feast, Now + 1600, Now + 6600);
    BotCooldownPlan::NoteStrike(strikes, Guid(500), Feast, Now + 3000, Now + 6600);
    REQUIRE(strikes.size() == 1);
    CHECK(strikes[0].Key() == first);
    CHECK_FALSE(strikes[0].Due(Now, 1000));
    CHECK(strikes[0].Due(Now + 500, 1000));
    CHECK(strikes[0].Due(Now + 6500, 1000));
    CHECK_FALSE(strikes[0].Due(Now + 6600, 1000));
    BotCooldownPlan::NoteStrike(strikes, Guid(500), Feast, Now + 26000, Now + 31000);
    REQUIRE(strikes.size() == 2);
    CHECK(strikes[1].Key() != first);

    // The healer cast its other group cooldown 20 s ago: a projection leaves this one in reserve, the hit takes it.
    BotOrder::Board board;
    BotCooldownPlan::State state;
    BotCooldownPlan::Lane lane(board, state);
    lane.Fire(Guid(1), "Shaman", Raid, 108280, 12000, Now + 6000);
    BotCooldownPlan::Snapshot snapshot;
    snapshot.NowMs = Now + 26000;
    snapshot.Parties = { Raid };
    snapshot.Agents = { Healer(1, "Shaman", SpiritLink, 180000) };
    snapshot.Agents[0].Cooldowns[0].Deadly = true;
    snapshot.Agents[0].Cooldowns[0].Reserved = true;
    BotCooldownPlan::Window window;
    window.Key = 1;
    window.Party = Raid;
    window.Kind = BotCooldownPlan::WindowKind::GroupDeadly;
    window.StartMs = Now + 20000;
    window.EndMs = Now + 60000;
    snapshot.Windows = { window };
    std::vector<std::pair<ObjectGuid, uint64>> none;
    CHECK(BotCooldownPlan::PlanCooldowns(snapshot, lane, BotCooldownPlan::Config(), none).empty());
    window.Key = strikes[1].Key();
    window.StartMs = strikes[1].LandMs;
    window.Strike = true;
    snapshot.Windows.push_back(window);
    none.clear();
    std::vector<BotOrder::Order> const orders = BotCooldownPlan::PlanCooldowns(snapshot, lane, BotCooldownPlan::Config(), none);
    REQUIRE(orders.size() == 1);
    CHECK(orders[0].Cooldown.WindowKey == strikes[1].Key());

    // The last one ready is kept while the creature lives, not from a party that dies.
    BotCooldownPlan::Pressure hurt;
    hurt.Add(120.0f, 45.0f);
    CHECK(BotCooldownPlan::KeepsLast(1, true, hurt));
    CHECK_FALSE(BotCooldownPlan::KeepsLast(2, true, hurt));
    CHECK_FALSE(BotCooldownPlan::KeepsLast(1, false, hurt));
    BotCooldownPlan::Pressure dying = hurt;
    dying.Add(90.0f, 15.0f);
    CHECK_FALSE(BotCooldownPlan::KeepsLast(1, true, dying));
}

TEST_CASE("Member healing: the healing of a hurt party''')
