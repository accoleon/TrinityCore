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
