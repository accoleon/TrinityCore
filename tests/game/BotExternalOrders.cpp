/*
 * This file is part of the TrinityCore Project. See AUTHORS file for Copyright information
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the
 * Free Software Foundation; either version 2 of the License, or (at your
 * option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for
 * more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program. If not, see <http://www.gnu.org/licenses/>.
 */


#include "tc_catch2.h"
#include "BotExternalPlanner.h"
#include "BotHealProjectMath.h"
#include "BotOrderBoard.h"
#include "BotTimeline.h"
#include "SharedDefines.h"
#include "../../src/server/scripts/Spells/spell_paladin_sacrifice.h"
#include <array>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>

namespace
{
    using namespace BotExternalPlan;

    ObjectGuid Guid(uint64 low)
    {
        ObjectGuid guid;
        guid.SetRawValue(1, low);
        return guid;
    }

    constexpr uint32 Now = 100000;
    constexpr uint32 Sacrifice = 6940;
    constexpr uint32 Protection = 1022;
    constexpr uint32 LayOnHands = 633;
    constexpr uint32 EchoingMaul = 1242887;
    constexpr uint32 VolatileCone = 1;
    constexpr float FloorPct = 10.0f;
    ObjectGuid const Party = Guid(900);
    ObjectGuid const Paladin = Guid(1);
    ObjectGuid const Hurt = Guid(2);
    ObjectGuid const Other = Guid(3);

    struct Fight
    {
        BotOrder::Board Orders;
        State LaneState;
        Lane Externals{ Orders, LaneState };
        Config Settings;
        std::vector<Need> Needs;

        std::vector<Order> Tick(Snapshot const& snapshot)
        {
            Externals.Sweep(snapshot, Settings);
            Needs = FindNeeds(snapshot, Externals, Settings);
            std::vector<Order> orders = PlanExternals(snapshot, Externals, Settings, Needs);
            Externals.Commit(snapshot, orders, Needs);
            return orders;
        }
    };

    External ReadyExternal(uint32 spell, uint32 recoveryMs, std::vector<Effect> effects)
    {
        External external;
        external.Spell = spell;
        external.RecoveryMs = recoveryMs;
        external.SelfOk = spell != Sacrifice;
        external.TankOk = spell != Protection;
        external.FullHeal = spell == LayOnHands;
        external.Effects = std::move(effects);
        return external;
    }

    Member Falling(ObjectGuid guid, uint32 inMs, float lowestPct)
    {
        Member member;
        member.Guid = guid;
        member.Name = "member";
        member.Party = Party;
        member.Deadly = member.DeadlyAny = true;
        member.DriverSpell = EchoingMaul;
        member.CrossMs = Now + inMs;
        member.ProjectedPct = lowestPct;
        return member;
    }

    Snapshot With(std::vector<Member> members, std::vector<External> externals)
    {
        Snapshot snapshot;
        snapshot.NowMs = Now;
        snapshot.Parties = { Party };
        Agent agent;
        agent.Bot = Paladin;
        agent.Name = "paladin";
        agent.Party = Party;
        agent.Externals = std::move(externals);
        for (Member const& member : members)
            agent.InReach.push_back(member.Guid);
        snapshot.Agents = { agent };
        snapshot.Members = std::move(members);
        return snapshot;
    }
}

// A maul for 108 % of the pool on a member at full health, 2.3 s ahead: the redirect of 30 % keeps it alive.
TEST_CASE("External orders: a hit the member stays in gets the external that answers it", "[botexternal]")
{
    Fight fight;
    std::vector<Order> const orders = fight.Tick(With({ Falling(Hurt, 2300, -8.0f) }, { ReadyExternal(Sacrifice, 120000, { { Hurt, 24.4f, true, false } }) }));
    REQUIRE(orders.size() == 1);
    CHECK(orders[0].Spell == Sacrifice);
    CHECK(orders[0].External.Answers);
    CHECK(orders[0].External.DriverSpell == EchoingMaul);
    CHECK(orders[0].External.CrossMs == Now + 2300);
}

TEST_CASE("External orders: a cone the member walks out of is no need, the same cone too late to leave is", "[botexternal]")
{
    BotTimeline::List list;
    list.BuiltMs = Now;
    BotTimeline::Entry entry;
    entry.Caster = Guid(500);
    entry.SpellId = VolatileCone;
    entry.DueMs = 0;
    entry.LandMs = 4000;
    entry.Boss = true;
    BotTimeline::Target target;
    target.Member = Hurt;
    target.LeaveMs = 2500;
    entry.Targets.push_back(target);
    list.Entries.push_back(entry);
    BotTimeline::Member member;
    member.Guid = Hurt;
    member.Health = member.MaxHealth = 1000;
    member.Events.push_back({ 4000, 0, 1200.0f, 0, 0 });
    list.Members.push_back(member);

    for (uint32 const after : { 0u, 1000u, 2000u })
    {
        BotTimeline::View const view = sBotTimeline->Evaluate(list, 0, Now + after, nullptr, {});
        Member falling = Falling(Hurt, view.StayingCrossMs, view.StayingLowestPct);
        falling.Deadly = falling.DeadlyAny = view.DeadlyStaying;
        Snapshot snapshot = With({ falling }, { ReadyExternal(Sacrifice, 120000, { { Hurt, 16.0f, true, false } }) });
        snapshot.NowMs = Now + after;
        Fight fight;
        CHECK(view.DeadlyClaimed);
        CHECK(fight.Tick(snapshot).size() == (after == 2000 ? 1u : 0u));
        if (after == 2000)
            CHECK(view.StayingCrossMs == 4000);
    }
}

TEST_CASE("External orders: the own defensive, the heal and the group cooldown go first while there is time", "[botexternal]")
{
    std::vector<External> const externals = { ReadyExternal(Sacrifice, 120000, { { Hurt, 24.0f, true, false } }) };
    auto const ordered = [&](uint32 inMs, auto&& change)
    {
        Snapshot snapshot = With({ Falling(Hurt, inMs, -8.0f) }, externals);
        change(snapshot);
        Fight fight;
        std::vector<Order> const orders = fight.Tick(snapshot);
        return std::pair(orders.size(), fight.Needs[0].Why);
    };
    auto const own = [](Snapshot& s) { s.Members[0].OwnAnswers = true; };
    auto const heal = [](Snapshot& s) { s.Members[0].HealAnswers = true; };
    auto const group = [](Snapshot& s) { s.GroupOrdered = { Party }; };
    CHECK(ordered(4000, own) == std::pair(std::size_t(0), Wait::Own));
    CHECK(ordered(1000, own) == std::pair(std::size_t(1), Wait::None));
    CHECK(ordered(4000, heal) == std::pair(std::size_t(0), Wait::Heal));
    CHECK(ordered(2000, heal) == std::pair(std::size_t(1), Wait::None));
    CHECK(ordered(4000, group) == std::pair(std::size_t(0), Wait::Group));
    CHECK(ordered(1000, group) == std::pair(std::size_t(1), Wait::None));

    // A hit that kills through the cover needs a second answer; one the cover answers does not.
    auto const covered = [&](bool through)
    {
        Snapshot snapshot = With({ Falling(Hurt, 3000, -8.0f) }, externals);
        snapshot.Members[0].CoverEndMs = Now + 8000;
        snapshot.Members[0].ThroughCover = through;
        Fight fight;
        return fight.Tick(snapshot).size();
    };
    CHECK(covered(false) == 0);
    CHECK(covered(true) == 1);
}

TEST_CASE("External orders: a member the projection no longer kills gets none, however old the need", "[botexternal]")
{
    Fight fight;
    Effect const saves{ Hurt, 40.0f, true, false };
    Member hurt = Falling(Hurt, 0, -5.0f);
    hurt.CrossMs = 0;
    hurt.OwnAnswers = true;
    // Its own defensive answers: the external waits.
    REQUIRE(fight.Tick(With({ hurt }, { ReadyExternal(Sacrifice, 120000, { saves }) })).empty());
    REQUIRE(fight.Needs.size() == 1);
    // A second later it is out of danger; the need is still kept, and orders nothing.
    Member safe = hurt;
    safe.Deadly = safe.DeadlyAny = safe.OwnAnswers = false;
    safe.ProjectedPct = 81.0f;
    Snapshot later = With({ safe }, { ReadyExternal(Sacrifice, 120000, { saves }) });
    later.NowMs = Now + 1000;
    REQUIRE(fight.Tick(later).empty());
    REQUIRE(fight.Needs.size() == 1);
    // In danger again within that time it is served, the wait counted from the first sight.
    hurt.OwnAnswers = false;
    Snapshot again = With({ hurt }, { ReadyExternal(Sacrifice, 120000, { saves }) });
    again.NowMs = Now + 1500;
    REQUIRE(fight.Tick(again).size() == 1);
}

TEST_CASE("External orders: the external that answers, on a member that can take it, from a caster that lives", "[botexternal]")
{
    Member low = Falling(Hurt, 2000, -40.0f);
    low.HealthPct = 60.0f;
    Effect const sacrifice{ Hurt, -10.0f, false, false };
    Effect const protection{ Hurt, 60.0f, true, false };
    auto const spent = [&](Member const& member, std::vector<External> externals)
    {
        Fight fight;
        std::vector<Order> const orders = fight.Tick(With({ member }, std::move(externals)));
        return orders.empty() ? 0u : orders[0].Spell;
    };
    // The shorter recovery loses to the one that keeps the member alive.
    CHECK(spent(low, { ReadyExternal(Sacrifice, 120000, { sacrifice }), ReadyExternal(Protection, 300000, { protection }) }) == Protection);
    // Forbearance.
    External barred = ReadyExternal(Protection, 300000, { protection });
    barred.Barred = { Hurt };
    CHECK(spent(low, { ReadyExternal(Sacrifice, 120000, { sacrifice }), barred }) == Sacrifice);
    CHECK(spent(low, { barred }) == 0);
    // An immunity takes the enemies off a tank.
    Member tank = low;
    tank.Tank = true;
    CHECK(spent(tank, { ReadyExternal(Protection, 300000, { protection }) }) == 0);
    // Nothing off the hit: Blessing of Protection against a nature hit.
    CHECK(spent(low, { ReadyExternal(Protection, 300000, { { Hurt, -40.0f, false, false } }) }) == 0);
    // Lay on Hands is for a member already low.
    CHECK(spent(low, { ReadyExternal(LayOnHands, 600000, { protection }) }) == 0);
    low.HealthPct = 23.0f;
    CHECK(spent(low, { ReadyExternal(LayOnHands, 600000, { protection }) }) == LayOnHands);

    Fight fight;
    CHECK(fight.Tick(With({ low }, { ReadyExternal(Sacrifice, 120000, { { Hurt, 20.0f, true, true } }) })).empty());
    CHECK(fight.Needs[0].Why == Wait::Caster);
    CHECK_FALSE(fight.Needs[0].NoCandidate);
}

TEST_CASE("External orders: of two falling members the one the external saves is served", "[botexternal]")
{
    Fight fight;
    std::vector<Order> const orders = fight.Tick(With({ Falling(Hurt, 2000, -110.0f), Falling(Other, 2000, -8.0f) },
        { ReadyExternal(Sacrifice, 120000, { { Hurt, -47.0f, false, false }, { Other, 24.0f, true, false } }) }));
    REQUIRE(orders.size() == 1);
    CHECK(orders[0].Target == Other);
}

TEST_CASE("Blessing of Sacrifice ends where a redirected hit would take the paladin under its share", "[botexternal]")
{
    // A paladin at full health takes the hit and the blessing stays; one the hit takes under 20 % does not take it.
    CHECK_FALSE(BlessingOfSacrifice::Ends(1000, 1000, 300, 0, 20.0f));
    CHECK_FALSE(BlessingOfSacrifice::Ends(500, 1000, 300, 0, 20.0f));
    CHECK(BlessingOfSacrifice::Ends(499, 1000, 300, 0, 20.0f));
    // What its shields take is no loss: at 7 % a hit wholly absorbed does not end it, a larger one does.
    CHECK_FALSE(BlessingOfSacrifice::Ends(70, 1000, 18, 18, 20.0f));
    CHECK(BlessingOfSacrifice::Ends(70, 1000, 300, 18, 20.0f));
    // The share it was given never counts as a budget over several hits.
    CHECK_FALSE(BlessingOfSacrifice::Ends(1000, 1000, 799, 0, 20.0f));

    CHECK(CasterFalls(60.0f, 35.0f, 30.0f, 20.0f, FloorPct));           // 30 % left of the hit, then the paladin's own damage kills
    CHECK_FALSE(CasterFalls(100.0f, 90.0f, 30.0f, 20.0f, FloorPct));
    CHECK_FALSE(CasterFalls(40.0f, 35.0f, 30.0f, 20.0f, FloorPct));     // the blessing ends without the damage
    CHECK(CasterFalls(37.0f, 22.0f, 30.0f, 20.0f, FloorPct));           // what it hands until it ends and the paladin's own damage kill together
    CHECK(CasterFalls(100.0f, -17.0f, 25.0f, 20.0f, FloorPct));         // marked itself: it keeps its health for its own hit
    CHECK_FALSE(CasterFalls(100.0f, -17.0f, 0.0f, 20.0f, FloorPct));    // one that hands it nothing costs it nothing
}

TEST_CASE("Timeline claims: an immunity does not take a hit that ignores immunities, a full heal starts from full", "[botexternal]")
{
    BotTimeline::List list;
    list.BuiltMs = Now;
    BotTimeline::Entry entry;
    entry.SpellId = 1;
    entry.SchoolMask = SPELL_SCHOOL_MASK_NORMAL;
    BotTimeline::Target target;
    target.Member = Hurt;
    entry.Targets.push_back(target);
    list.Entries.push_back(entry);
    BotTimeline::Member member;
    member.Guid = Hurt;
    member.Health = 230;
    member.MaxHealth = 1000;
    member.Events.push_back({ 1500, 0, 600.0f, 0, 0 });
    list.Members.push_back(member);
    BotTimeline::ExternalClaim immune;
    immune.EffectEndMs = Now + 10000;
    immune.ReducePhysicalPct = 1.0f;
    immune.Immunity = true;
    CHECK_FALSE(sBotTimeline->Evaluate(list, 0, Now, nullptr, { immune }).DeadlyStaying);
    list.Entries[0].Pierces = true;
    CHECK(sBotTimeline->Evaluate(list, 0, Now, nullptr, { immune }).DeadlyStaying);

    BotTimeline::ExternalClaim heal;
    heal.EffectEndMs = Now;
    heal.FullHeal = true;
    CHECK(sBotTimeline->Evaluate(list, 0, Now, nullptr, { heal }).StayingLowestPct == 40.0f);
}

TEST_CASE("External orders: a full heal whose effect nothing weighed goes by the health of the member", "[botexternal]")
{
    Member low = Falling(Hurt, 900, 0.0f);
    low.HealthPct = 35.0f;
    CHECK(Fight().Tick(With({ low }, { ReadyExternal(LayOnHands, 600000, { }) })).size() == 1);
    low.HealthPct = 60.0f;
    CHECK(Fight().Tick(With({ low }, { ReadyExternal(LayOnHands, 600000, { }) })).empty());
    // Weighed, it has to answer the hit.
    low.HealthPct = 35.0f;
    CHECK(Fight().Tick(With({ low }, { ReadyExternal(LayOnHands, 600000, { { Hurt, 5.0f, false, false } }) })).empty());
}

// Plays the projections stored by our runs through the planner: the file BOT_EXTERNAL_REPLAY names (docs/evidence readers write it).
TEST_CASE("External orders: replay of stored projections", "[.][externalreplay]")
{
    char const* const path = std::getenv("BOT_EXTERNAL_REPLAY");
    REQUIRE(path);
    std::ifstream file(path);
    REQUIRE(file.good());
    std::string line;
    std::cout << "kind\trun\tt\tparty\tclass\tdriver\toutcome\torder\tneed\tahead_ms\tanswers\n";
    while (std::getline(file, line))
    {
        if (line.empty() || line[0] == '#')
            continue;
        std::istringstream in(line);
        std::string kind, run, t, party, cls, outcome, killer;
        int32 tank = 0, aheadMs = 0, byAbility = 0, sac = 0, bop = 0, crossMs = 0;
        uint32 driver = 0, school = 0;
        float hp = 0, before = 0, split = 0, paladinHp = 0, driverPct = 0, distance = 0, radius = 0;
        uint32 leftMs = 0;
        std::string after, path;
        int32 loh = 0;
        in >> kind >> run >> t >> party >> cls >> tank >> aheadMs >> hp >> before >> after >> split >> byAbility >> driver >> crossMs >> outcome
            >> sac >> bop >> school >> paladinHp >> driverPct >> distance >> radius >> leftMs >> loh >> path;
        REQUIRE(in);
        // A throw drawn among the members other than the victim is off the victim's projection.
        bool const drawnElsewhere = kind == "cast" && driver == 1297699;
        // A cast bar's circle it has the time to walk out of is not its hit; it stays so while it walks.
        uint32 const leaveMs = BotHealProjectMath::CircleLeaveMs(distance, radius, 7.0f);
        bool const leaves = radius > 0.0f && leaveMs && leftMs >= leaveMs;
        float lowest = drawnElsewhere || leaves ? before + driverPct : before;
        uint32 const endMs = crossMs > 0 ? uint32(crossMs) : 6000;

        Member member = Falling(Hurt, endMs, lowest);
        member.Tank = tank != 0;
        member.HealthPct = hp;
        member.DeadlyAny = lowest < FloorPct && outcome != "not_projected";
        member.Deadly = member.DeadlyAny && (!member.Tank || (byAbility && !drawnElsewhere));
        // A tank's row asks for one at 30 % projected health.
        bool const asks = member.Tank && lowest <= 30.0f;
        auto const weigh = [&]()
        {
            float const keptPct = (hp - lowest) * split / 100.0f;
            std::vector<External> externals;
            if (sac)
                externals.push_back(ReadyExternal(Sacrifice, 120000, { { Hurt, lowest + keptPct, lowest + keptPct >= FloorPct,
                    CasterFalls(paladinHp, paladinHp, keptPct, 20.0f, FloorPct) } }));
            if (bop && (school & SPELL_SCHOOL_MASK_NORMAL))
                externals.push_back(ReadyExternal(Protection, 300000, { { Hurt, hp, true, false } }));
            if (loh)
            {
                float const healed = 100.0f - (hp - lowest);
                externals.push_back(ReadyExternal(LayOnHands, 600000, { { Hurt, healed, healed >= FloorPct, false } }));
            }
            return externals;
        };
        // The later health and projections of the member, as they were stored.
        std::vector<std::array<float, 3>> samples;
        if (path != "-")
        {
            std::istringstream parts(path);
            for (std::string part; std::getline(parts, part, ';');)
            {
                std::array<float, 3> sample{};
                char colon = 0;
                std::istringstream(part) >> sample[0] >> colon >> sample[1] >> colon >> sample[2];
                samples.push_back(sample);
            }
        }

        Fight fight;
        std::vector<Order> orders;
        uint32 at = 0;
        for (; at < endMs && orders.empty(); at += 200)
        {
            for (std::array<float, 3> const& sample : samples)
                if (sample[0] <= float(at))
                {
                    hp = member.HealthPct = sample[1];
                    lowest = member.ProjectedPct = sample[2];
                }
            member.AskedMs = asks ? Now + at : 0;
            Snapshot snapshot = With({ member }, weigh());
            snapshot.NowMs = Now + at;
            orders = fight.Tick(snapshot);
        }
        std::cout << kind << '\t' << run << '\t' << t << '\t' << party << '\t' << cls << '\t' << driver << '\t' << outcome << '\t'
            << (orders.empty() ? "-" : std::to_string(orders[0].Spell)) << '\t'
            << (orders.empty() ? "-" : orders[0].External.Need == BotOrder::NeedKind::Deadly ? (byAbility && !drawnElsewhere && !leaves ? "driver" : "other_damage") : "asked_melee")
            << '\t' << (orders.empty() ? 0 : endMs - (at - 200)) << '\t' << (orders.empty() ? 0 : int(orders[0].External.Answers)) << '\n';
    }
}

namespace
{
    constexpr uint32 PhysicalSchool = 1;

    External WindowExternal(uint32 spell, uint32 recoveryMs, uint32 schools, bool redirects, uint32 readyInMs = 0)
    {
        External external;
        external.Spell = spell;
        external.RecoveryMs = recoveryMs;
        external.ReadyInMs = readyInMs;
        external.DurationMs = 10000;
        external.SchoolMask = schools;
        external.Redirects = redirects;
        external.SelfOk = !redirects;
        return external;
    }

    RaidTurn TurnAt(uint32 inMs, std::vector<ObjectGuid> const& members)
    {
        RaidTurn turn;
        turn.LandMs = Now + inMs;
        turn.SchoolMask = PhysicalSchool;
        for (ObjectGuid const& member : members)
            turn.Members.push_back({ member, false });
        return turn;
    }

    Agent PaladinWith(std::vector<External> externals)
    {
        Agent agent;
        agent.Bot = Paladin;
        agent.Party = Party;
        agent.Externals = std::move(externals);
        agent.InReach = { Paladin, Hurt, Other };
        return agent;
    }
}

TEST_CASE("Raid damage windows: the externals go to the members nothing of their own answers", "[BotExternalOrders]")
{
    std::vector<Agent> const agents = { PaladinWith({ WindowExternal(Sacrifice, 120000, 127, true), WindowExternal(Protection, 240000, PhysicalSchool, false) }) };
    std::vector<RaidUse> const uses = PlanRaidTurns(agents, { TurnAt(40000, {}), TurnAt(80000, { Hurt, Other }), TurnAt(120000, { Other }), TurnAt(200000, { Hurt }) }, Now, 500);
    REQUIRE(uses.size() == 3);
    CHECK(uses[0].LandMs == Now + 80000);
    CHECK(uses[0].Spell == Sacrifice);
    CHECK(uses[1].LandMs == Now + 80000);
    CHECK(uses[1].Spell == Protection);
    CHECK(uses[1].Target == Other);
    CHECK(uses[2].LandMs == Now + 200000);
    CHECK(uses[2].Spell == Sacrifice);
    // two open members of one window get one each
    std::vector<RaidUse> const both = PlanRaidTurns(agents, { TurnAt(80000, { Hurt, Other }) }, Now, 500);
    REQUIRE(both.size() == 2);
    CHECK(both[0].Target != both[1].Target);
    CHECK(uses[0].FireMs + 1500 == uses[0].LandMs);
    // the Sacrifice is kept for the window at 80 s and free again once a cast now is back for it
    CHECK(KeptForTurn(uses, Paladin, Sacrifice, Now) == Now + 80000);
    CHECK(KeptForTurn(uses, Hurt, Sacrifice, Now) == 0);
    CHECK(KeptForTurn({ { Paladin, Sacrifice, Hurt, Now + 200000, 120000, Now + 198500 } }, Paladin, Sacrifice, Now) == 0);
}

TEST_CASE("Raid damage windows: an external that answers touch circles goes out as early as it still covers the window", "[BotExternalOrders]")
{
    RaidUse use;
    use.LandMs = Now + 11500;
    CHECK_FALSE(GoesForTouches(use, 12000, Now));
    CHECK(GoesForTouches(use, 12000, Now + 500));
    CHECK_FALSE(GoesForTouches(use, 8000, Now + 500));
    CHECK_FALSE(GoesForTouches(use, 12000, Now + 11500));
}

TEST_CASE("Raid damage windows: an external that does not answer the hit or would hurt its caster is not planned", "[BotExternalOrders]")
{
    // the caster has nothing of its own in that window: it does not take another member's damage
    CHECK(PlanRaidTurns({ PaladinWith({ WindowExternal(Sacrifice, 120000, 127, true) }) }, { TurnAt(40000, { Paladin, Hurt }) }, Now, 500).empty());
    // immune to magic, a physical hit
    CHECK(PlanRaidTurns({ PaladinWith({ WindowExternal(204018, 240000, 126, false) }) }, { TurnAt(40000, { Hurt }) }, Now, 500).empty());
    // not back in time
    CHECK(PlanRaidTurns({ PaladinWith({ WindowExternal(Protection, 240000, PhysicalSchool, false, 60000) }) }, { TurnAt(40000, { Hurt }) }, Now, 500).empty());
    // as many windows as the cooldown allows, of those the first
    std::vector<RaidUse> const uses = PlanRaidTurns({ PaladinWith({ WindowExternal(Sacrifice, 120000, 127, true) }) },
        { TurnAt(40000, { Hurt }), TurnAt(80000, { Hurt }), TurnAt(120000, { Hurt }), TurnAt(200000, { Hurt }) }, Now, 500);
    REQUIRE(uses.size() == 2);
    CHECK(uses[0].LandMs == Now + 40000);
    CHECK(uses[1].LandMs == Now + 200000);
    // the next window is served wherever the fight is expected to end
    for (uint32 windows = 1; windows <= 10; ++windows)
    {
        std::vector<RaidTurn> turns;
        for (uint32 i = 0; i < windows; ++i)
            turns.push_back(TurnAt(5000 + i * 40100, { Hurt }));
        std::vector<RaidUse> const next = PlanRaidTurns({ PaladinWith({ WindowExternal(Sacrifice, 120000, 127, true) }) }, turns, Now, 500);
        CHECK(next.size() == (windows + 2) / 3);
        CHECK(next.front().LandMs == Now + 5000);
    }
    // a member that strikes takes one that pacifies it last
    External pacifies = WindowExternal(Protection, 240000, PhysicalSchool, false);
    pacifies.Pacifies = true;
    RaidTurn turn = TurnAt(40000, { Hurt, Other });
    turn.Members[0].Strikes = true;
    std::vector<RaidUse> const one = PlanRaidTurns({ PaladinWith({ pacifies }) }, { turn }, Now, 500);
    REQUIRE(one.size() == 1);
    CHECK(one[0].Target == Other);
}

TEST_CASE("Raid damage windows: the pull's first one and a kept external", "[BotExternalOrders]")
{
    Snapshot snapshot;
    snapshot.NowMs = Now;
    snapshot.Parties = { Party };
    External protection = WindowExternal(Protection, 240000, PhysicalSchool, false);
    protection.Effects.push_back({ Hurt, 100.0f, true, false });
    snapshot.Agents = { PaladinWith({ protection }) };
    Member hurt;
    hurt.Guid = Hurt;
    hurt.Party = Party;
    hurt.Deadly = true;
    hurt.ProjectedPct = 5.0f;
    hurt.CrossMs = Now + 5800;
    hurt.FirstHit = true;
    snapshot.Members = { hurt };
    CHECK(Fight().Tick(snapshot).empty());
    snapshot.Members[0].HealthPct = 60.0f;
    CHECK(Fight().Tick(snapshot).size() == 1);

    snapshot.Members[0].FirstHit = false;
    snapshot.Agents[0].Externals[0].KeptForMs = Now + 40000;
    Fight kept;
    CHECK(kept.Tick(snapshot).empty());
    CHECK(kept.Needs[0].Why == Wait::Kept);
    CHECK_FALSE(kept.Needs[0].NoCandidate);
    // a member that falls within a cast of the caster's own gets it, and so does the member it is planned for
    snapshot.Members[0].CrossMs = Now + 2400;
    CHECK(Fight().Tick(snapshot).size() == 1);
    snapshot.Members[0].CrossMs = Now + 5800;
    snapshot.Members[0].Deadly = false;
    snapshot.Members[0].PlannedBot = Paladin;
    snapshot.Members[0].PlannedSpell = Protection;
    std::vector<Order> const orders = Fight().Tick(snapshot);
    REQUIRE(orders.size() == 1);
    CHECK(orders[0].Spell == Protection);
}

TEST_CASE("External orders: a caster its own hit kills takes over no other member's damage", "[botexternal]")
{
    Snapshot snapshot;
    snapshot.NowMs = Now;
    snapshot.Parties = { Party };
    snapshot.Agents = { PaladinWith({ WindowExternal(Sacrifice, 120000, 127, true) }) };
    Member asked;
    asked.Guid = Hurt;
    asked.Party = Party;
    asked.ProjectedPct = 44.0f;
    asked.AskedMs = Now;
    snapshot.Members = { asked };
    // Asked for at full health, with no blow named: the redirect waits.
    CHECK(Fight().Tick(snapshot).empty());
    snapshot.Members[0].HealthPct = 60.0f;
    CHECK(Fight().Tick(snapshot).size() == 1);
    snapshot.Agents[0].Falls = true;
    Fight kept;
    CHECK(kept.Tick(snapshot).empty());
    CHECK(kept.Needs[0].Why == Wait::Caster);
    // Nor for a member it is planned for.
    snapshot.Members[0].PlannedBot = Paladin;
    snapshot.Members[0].PlannedSpell = Sacrifice;
    CHECK(Fight().Tick(snapshot).empty());
    // Nor when the hit is one the caster outlives without the damage it would take over.
    snapshot.Agents[0].Falls = false;
    CHECK(Fight().Tick(snapshot).size() == 1);
    snapshot.Agents[0].Externals[0].Effects = { { Hurt, 60.0f, true, true } };
    CHECK(Fight().Tick(snapshot).empty());
    snapshot.Agents[0].Falls = true;
    // One that hands it nothing goes out.
    snapshot.Agents[0].Externals = { WindowExternal(Protection, 240000, PhysicalSchool, false) };
    snapshot.Members[0].PlannedSpell = Protection;
    CHECK(Fight().Tick(snapshot).size() == 1);
}

TEST_CASE("Raid damage windows: a member with nothing goes before one behind a shield of the whole party", "[BotExternalOrders]")
{
    auto const guarded = [](uint32 inMs, std::vector<ObjectGuid> const& members)
    {
        RaidTurn turn = TurnAt(inMs, members);
        for (RaidTurn::Open& member : turn.Members)
            member.Guarded = true;
        return turn;
    };
    std::vector<Agent> const agents = { PaladinWith({ WindowExternal(Sacrifice, 120000, 127, true) }) };
    // the first and the last window are shielded: the two that are not get it
    std::vector<RaidUse> const uses = PlanRaidTurns(agents, { guarded(40000, { Hurt }), TurnAt(80000, { Hurt }), guarded(160000, { Hurt }), TurnAt(200000, { Hurt }), guarded(240000, { Hurt }) }, Now, 500);
    REQUIRE(uses.size() == 2);
    CHECK(uses[0].LandMs == Now + 80000);
    CHECK(uses[1].LandMs == Now + 200000);
    // with nothing else to answer the shielded one gets it, but not from a caster with no more than that shield for its own hit
    CHECK(PlanRaidTurns(agents, { guarded(40000, { Hurt }) }, Now, 500).size() == 1);
    CHECK(PlanRaidTurns(agents, { guarded(40000, { Paladin, Hurt }) }, Now, 500).empty());
    // the guarded use keeps the cooldown from the open one
    CHECK(PlanRaidTurns(agents, { guarded(40000, { Hurt }), TurnAt(80000, { Hurt }) }, Now, 500).size() == 1);
}

TEST_CASE("Raid damage windows: the members nothing is planned for in the next one", "[BotExternalOrders]")
{
    RaidTurn next = TurnAt(40000, { Paladin, Hurt, Other });
    next.Members[0].Guarded = true;
    std::map<ObjectGuid, uint32> const open = OpenAtNext({ TurnAt(80000, { Paladin }), next }, { { Paladin, Protection, Hurt, Now + 40000, 240000, Now + 38500 } });
    REQUIRE(open.size() == 1);
    CHECK(open.at(Other) == Now + 40000);
    CHECK(OpenAtNext({}, {}).empty());
}

TEST_CASE("External orders: a healer busy with another order keeps its external for its own turn", "[botexternal]")
{
    std::vector<External> const externals = { ReadyExternal(Sacrifice, 120000, { { Hurt, 24.0f, true, false } }) };
    auto const busy = [&](uint32 inMs)
    {
        Fight fight;
        Order dispel;
        dispel.Kind = BotOrder::OrderKind::Dispel;
        dispel.Party = Party;
        dispel.Bot = Paladin;
        dispel.Target = Other;
        dispel.Spell = 4987;
        fight.Orders.Issue(std::move(dispel), Now);
        std::size_t const orders = fight.Tick(With({ Falling(Hurt, inMs, -8.0f) }, externals)).size();
        return std::pair(orders, fight.Needs[0].Why);
    };
    CHECK(busy(5000) == std::pair(std::size_t(0), Wait::Busy));
    // The member falls now: the external does not wait for the dispel.
    CHECK(busy(1000) == std::pair(std::size_t(1), Wait::None));
}

TEST_CASE("External orders: Blessing of Sacrifice waits until the member's fall is near", "[botexternal]")
{
    External sacrifice = ReadyExternal(Sacrifice, 120000, { { Hurt, 24.0f, true, false } });
    sacrifice.Redirects = true;
    // A fall in a second, met at full health, by a named blow or by swings.
    CHECK(Fight().Tick(With({ Falling(Hurt, 1000, -8.0f) }, { sacrifice })).size() == 1);
    Member struck = Falling(Hurt, 1000, -8.0f);
    struck.DriverSpell = 0;
    CHECK(Fight().Tick(With({ struck }, { sacrifice })).size() == 1);
    // One that heals may still answer, at low health too; then it comes near.
    struck = Falling(Hurt, 3500, -8.0f);
    struck.HealthPct = 55.0f;
    Fight fight;
    CHECK(fight.Tick(With({ struck }, { sacrifice })).empty());
    REQUIRE(fight.Needs.size() == 1);
    CHECK(fight.Needs[0].Why == Wait::Blow);
    CHECK_FALSE(fight.Needs[0].NoCandidate);
    struck.CrossMs = Now + 1000;
    CHECK(fight.Tick(With({ struck }, { sacrifice })).size() == 1);
    // With no time known for the fall its health decides.
    Config const config;
    struck.CrossMs = 0;
    CHECK_FALSE(RedirectWaits(struck, Now, config));
    struck.HealthPct = 90.0f;
    CHECK(RedirectWaits(struck, Now, config));
    // So it does for a tank that only its pack's strength puts in need.
    Member tank = Falling(Hurt, 1000, 95.0f);
    tank.Tank = tank.Relief = true;
    CHECK(RedirectWaits(tank, Now, config));
    tank.HealthPct = 65.0f;
    CHECK_FALSE(RedirectWaits(tank, Now, config));
    // The whole-fight plan names its moment itself.
    Member planned = Falling(Hurt, 5000, -8.0f);
    planned.PlannedBot = Paladin;
    planned.PlannedSpell = Sacrifice;
    CHECK(Fight().Tick(With({ planned }, { sacrifice })).size() == 1);
    // One that takes nothing on its caster goes as before.
    External protection = ReadyExternal(Protection, 300000, { { Hurt, 24.0f, true, false } });
    CHECK(Fight().Tick(With({ Falling(Hurt, 5000, -8.0f) }, { protection })).size() == 1);
}

TEST_CASE("BotExternalPlan::PressFells holds a redirect whose caster falls by it", "[BotExternalPlan]")
{
    using BotExternalPlan::PressFells;
    CHECK(PressFells(52.0f, -28.0f, 24.0f, 20.0f, 10.0f));        // its own next hit fells it already
    CHECK(PressFells(100.0f, 25.0f, 24.0f, 20.0f, 10.0f));        // the share it takes does
    CHECK_FALSE(PressFells(100.0f, 60.0f, 24.0f, 20.0f, 10.0f));
    CHECK_FALSE(PressFells(30.0f, 30.0f, 24.0f, 20.0f, 10.0f));   // the redirect ends before that
    CHECK_FALSE(PressFells(52.0f, -28.0f, 0.0f, 20.0f, 10.0f));   // nothing is handed over
}

TEST_CASE("BotExternalPlan::CasterFalls weighs all that is expected at the caster while its redirect stands", "[BotExternalPlan]")
{
    using BotExternalPlan::CasterFalls;
    // At full health with 75 % of it to come, 30 % handed over would leave nothing.
    CHECK(CasterFalls(100.0f, 25.0f, 30.0f, 20.0f, 10.0f));
    CHECK_FALSE(CasterFalls(100.0f, 45.0f, 30.0f, 20.0f, 10.0f));
}

TEST_CASE("External orders: a member across the edge of an aura that bars targeting gets no order from there", "[botexternal]")
{
    External const lay = ReadyExternal(Protection, 300000, { { Hurt, 24.0f, true, false } });
    Snapshot snapshot = With({ Falling(Hurt, 500, -8.0f) }, { lay });
    CHECK(Fight().Tick(snapshot).size() == 1);
    // The healer stays free for a member it reaches, and the wait is named.
    for (Agent& agent : snapshot.Agents)
    {
        std::erase(agent.InReach, Hurt);
        agent.Across = { Hurt };
    }
    Fight fight;
    CHECK(fight.Tick(snapshot).empty());
    REQUIRE(fight.Needs.size() == 1);
    CHECK(fight.Needs.front().Why == Wait::Edge);
    CHECK_FALSE(fight.Needs.front().NoCandidate);
}
