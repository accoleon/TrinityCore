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
    constexpr float FloorPct = 10.0f;
    ObjectGuid const Party = Guid(900);
    ObjectGuid const Paladin = Guid(1);
    ObjectGuid const Hurt = Guid(2);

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

TEST_CASE("A redirect planned for a raid damage window does not go early for touch circles", "[botexternal]")
{
    constexpr uint32 SchoolMask = 127;
    constexpr uint32 DurationMs = 12000;
    auto const usesOf = [&](uint32 spell, bool redirects)
    {
        External external = ReadyExternal(spell, 60000, {});
        external.SchoolMask = SchoolMask;
        external.Redirects = redirects;
        Snapshot const snapshot = With({ Falling(Hurt, 0, 0.0f) }, { external });
        RaidTurn turn;
        turn.LandMs = Now + 10000;
        turn.SchoolMask = SchoolMask;
        turn.Members.push_back({ Hurt });
        return PlanRaidTurns(snapshot.Agents, { turn }, Now, 1500);
    };

    // The caster's health when the window strikes both of them is not known this far ahead: the blessing waits for its usual lead.
    std::vector<RaidUse> const blessing = usesOf(Sacrifice, true);
    REQUIRE(blessing.size() == 1);
    CHECK(blessing[0].Redirects);
    CHECK(blessing[0].FireMs == Now + 10000 - RaidUseLeadMs);
    CHECK_FALSE(GoesForTouches(blessing[0], DurationMs, Now));

    // One that costs its caster nothing goes as soon as it stands through the window.
    std::vector<RaidUse> const protection = usesOf(Protection, false);
    REQUIRE(protection.size() == 1);
    CHECK(GoesForTouches(protection[0], DurationMs, Now));
    CHECK_FALSE(GoesForTouches(protection[0], 10500, Now));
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

TEST_CASE("External orders: recorded deaths by the ticks of Razor Dive get Blessing of Sacrifice at the first forecast", "[botexternal]")
{
    // An Elemental Shaman at 86 percent, below zero in 3375 ms, while Blessing of Sacrifice is kept for a raid damage window.
    External sacrifice = ReadyExternal(Sacrifice, 120000, { { Hurt, 24.0f, true, false } });
    sacrifice.Redirects = true;
    sacrifice.KeptForMs = Now + 20000;
    Member bleeding = Falling(Hurt, 3375, -0.7f);
    bleeding.HealthPct = 86.0f;
    bleeding.Drained = true;
    CHECK(Fight().Tick(With({ bleeding }, { sacrifice })).size() == 1);

    // An Arms Warrior at 52 percent, 5961 ms from its fall, beside a paladin the redirect takes below the floor and leaves alive.
    bleeding = Falling(Hurt, 5961, -36.9f);
    bleeding.HealthPct = 52.0f;
    bleeding.Drained = true;
    sacrifice.KeptForMs = 0;
    sacrifice.Effects = { { Hurt, 24.0f, true, true, false } };
    Snapshot low = With({ bleeding }, { sacrifice });
    low.Agents[0].Falls = true;
    CHECK(Fight().Tick(low).size() == 1);
    // One that dies of its own hits keeps it.
    low.Agents[0].Dies = true;
    CHECK(Fight().Tick(low).empty());
}
