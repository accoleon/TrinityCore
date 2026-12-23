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
#include "BotCooldownPlanner.h"
#include "BotResourcePlanner.h"
#include <algorithm>
#include <map>
#include <set>

namespace
{
    ObjectGuid Guid(uint64 low)
    {
        ObjectGuid guid;
        guid.SetRawValue(1, low);
        return guid;
    }

    ObjectGuid const Raid = Guid(900);
    constexpr uint32 Now = 100000;
    constexpr uint32 Lead = 2000;
    constexpr uint32 Tranquility = 740;
    constexpr uint32 DivineHymn = 64843;
    constexpr uint32 Barrier = 62618;
    constexpr uint32 Revival = 115310;

    BotCooldownPlan::Agent Healer(uint64 low, char const* name, uint32 spell, uint32 recoveryMs, uint32 readyInMs = 0)
    {
        BotCooldownPlan::Agent agent;
        agent.Bot = Guid(low);
        agent.Name = name;
        agent.Party = Raid;
        agent.Healer = true;
        BotCooldownPlan::Cooldown cooldown;
        cooldown.Spell = spell;
        cooldown.RecoveryMs = recoveryMs;
        cooldown.ReadyInMs = readyInMs;
        cooldown.EffectMs = 8000;
        cooldown.Raid = true;
        agent.Cooldowns.push_back(cooldown);
        return agent;
    }

    BotCooldownPlan::UpcomingWindow Window(uint64 key, uint32 startInMs, float weight = 1.0f)
    {
        BotCooldownPlan::UpcomingWindow window;
        window.Key = key;
        window.Party = Raid;
        window.DriverSpell = 1288772;
        window.StartMs = Now + startInMs;
        window.EndMs = Now + startInMs + 8000;
        window.Weight = weight;
        return window;
    }

    std::map<uint64, BotCooldownPlan::PlanRow> ByWindow(std::vector<BotCooldownPlan::PlanRow> const& rows)
    {
        std::map<uint64, BotCooldownPlan::PlanRow> out;
        for (BotCooldownPlan::PlanRow const& row : rows)
        {
            REQUIRE(out.count(row.WindowKey) == 0);
            out[row.WindowKey] = row;
        }
        return out;
    }
}

TEST_CASE("Sequence plan: three windows, four healers with different recoveries", "[botcooldownplan]")
{
    std::vector<BotCooldownPlan::Agent> agents = {
        Healer(1, "Druid", Tranquility, 180000),
        Healer(2, "Priest", DivineHymn, 180000),
        Healer(3, "Disc", Barrier, 120000),
        Healer(4, "Monk", Revival, 90000),
    };
    std::vector<BotCooldownPlan::UpcomingWindow> windows = { Window(1, 10000), Window(2, 40000), Window(3, 80000) };
    auto const rows = BotCooldownPlan::PlanSequence(windows, agents, Now, Lead);
    REQUIRE(rows.size() == 3);
    std::set<ObjectGuid> bots;
    for (BotCooldownPlan::PlanRow const& row : rows)
        bots.insert(row.Bot);
    // In turn across the healers: three different healers for three windows.
    CHECK(bots.size() == 3);
    // Rows come back in window order.
    CHECK(rows[0].WindowKey == 1);
    CHECK(rows[1].WindowKey == 2);
    CHECK(rows[2].WindowKey == 3);
    // Equal weights: the earliest window takes the strongest cooldown first (the longest recovery, then the name).
    CHECK(rows[0].Spell == Tranquility);
    CHECK(rows[0].BotName == "Druid");
}

TEST_CASE("Sequence plan: a cooldown not ready for a window is not planned into it", "[botcooldownplan]")
{
    // The only healer's Tranquility comes back in 30 s: the window in 10 s gets nothing, the one in 60 s gets it.
    std::vector<BotCooldownPlan::Agent> agents = { Healer(1, "Druid", Tranquility, 180000, 30000) };
    auto const rows = BotCooldownPlan::PlanSequence({ Window(1, 10000), Window(2, 60000) }, agents, Now, Lead);
    REQUIRE(rows.size() == 1);
    CHECK(rows[0].WindowKey == 2);

    // Ready exactly at the order's issue time (window start minus the lead): planned.
    auto const atLead = BotCooldownPlan::PlanSequence({ Window(1, 32000) }, agents, Now, Lead);
    REQUIRE(atLead.size() == 1);
    CHECK(atLead[0].WindowKey == 1);

    // One cooldown is not planned twice within its recovery.
    std::vector<BotCooldownPlan::Agent> one = { Healer(1, "Druid", Tranquility, 180000) };
    auto const twice = BotCooldownPlan::PlanSequence({ Window(1, 10000), Window(2, 70000), Window(3, 200000) }, one, Now, Lead);
    REQUIRE(twice.size() == 2);
    CHECK(twice[0].WindowKey == 1);
    CHECK(twice[1].WindowKey == 3);
}

TEST_CASE("Sequence plan: a re-plan after a healer dies gives its windows to the living", "[botcooldownplan]")
{
    std::vector<BotCooldownPlan::Agent> agents = {
        Healer(1, "Druid", Tranquility, 180000),
        Healer(2, "Priest", DivineHymn, 180000),
        Healer(3, "Disc", Barrier, 180000),
        Healer(4, "Monk", Revival, 180000),
    };
    std::vector<BotCooldownPlan::UpcomingWindow> windows = { Window(1, 10000), Window(2, 40000), Window(3, 80000) };
    auto const before = ByWindow(BotCooldownPlan::PlanSequence(windows, agents, Now, Lead));
    REQUIRE(before.size() == 3);
    ObjectGuid const dead = before.at(2).Bot;
    for (BotCooldownPlan::Agent& agent : agents)
        if (agent.Bot == dead)
            agent.Alive = false;
    // The first window's order is already issued: it holds its cooldown and is not planned again.
    std::vector<BotCooldownPlan::PlanRow> fixed = { before.at(1) };
    REQUIRE(before.at(1).Bot != dead);
    auto const after = BotCooldownPlan::PlanSequence(windows, agents, Now, Lead, fixed);
    REQUIRE(after.size() == 2);
    for (BotCooldownPlan::PlanRow const& row : after)
    {
        CHECK(row.Bot != dead);
        CHECK(row.WindowKey != 1);
    }
    // The fixed row's healer spent its cooldown on the first window: the two windows go to the other living healers.
    CHECK(after[0].Bot != before.at(1).Bot);
    CHECK(after[1].Bot != before.at(1).Bot);
    CHECK(after[0].Bot != after[1].Bot);
}

TEST_CASE("Sequence plan: never two cooldowns in one window", "[botcooldownplan]")
{
    std::vector<BotCooldownPlan::Agent> agents = {
        Healer(1, "Druid", Tranquility, 180000),
        Healer(2, "Priest", DivineHymn, 180000),
        Healer(3, "Disc", Barrier, 120000),
        Healer(4, "Monk", Revival, 90000),
        Healer(5, "Paladin", 31821, 180000),
    };
    // More healers than windows, and a window already held by a fixed row.
    std::vector<BotCooldownPlan::UpcomingWindow> windows = { Window(1, 10000), Window(2, 30000) };
    auto const rows = BotCooldownPlan::PlanSequence(windows, agents, Now, Lead);
    CHECK(rows.size() == 2);
    ByWindow(rows);
    auto const held = BotCooldownPlan::PlanSequence(windows, agents, Now, Lead, { rows[0] });
    REQUIRE(held.size() == 1);
    CHECK(held[0].WindowKey == rows[1].WindowKey);
}

TEST_CASE("Sequence plan: the heaviest window gets the strongest cooldown", "[botcooldownplan]")
{
    std::vector<BotCooldownPlan::Agent> agents = {
        Healer(1, "Monk", Revival, 90000),
        Healer(2, "Disc", Barrier, 120000),
        Healer(3, "Druid", Tranquility, 180000),
    };
    // The middle window is three times heavier.
    std::vector<BotCooldownPlan::UpcomingWindow> windows = { Window(1, 10000, 1.0f), Window(2, 40000, 3.0f), Window(3, 70000, 2.0f) };
    auto const rows = ByWindow(BotCooldownPlan::PlanSequence(windows, agents, Now, Lead));
    REQUIRE(rows.size() == 3);
    CHECK(rows.at(2).Spell == Tranquility);
    CHECK(rows.at(3).Spell == Barrier);
    CHECK(rows.at(1).Spell == Revival);
}

TEST_CASE("Sequence plan: other parties and cooldowns without a raid row are left out, a healer goes before a non-healer", "[botcooldownplan]")
{
    BotCooldownPlan::Agent other = Healer(1, "Elsewhere", Tranquility, 180000);
    other.Party = Guid(901);
    BotCooldownPlan::Agent dps = Healer(2, "Warrior", 97462, 180000);
    dps.Healer = false;
    BotCooldownPlan::Agent deadlyOnly = Healer(3, "Shaman", 98008, 180000);
    deadlyOnly.Cooldowns[0].Raid = false;
    deadlyOnly.Cooldowns[0].Deadly = true;
    CHECK(BotCooldownPlan::PlanSequence({ Window(1, 10000) }, { other, deadlyOnly }, Now, Lead).empty());
    std::vector<BotCooldownPlan::PlanRow> rows = BotCooldownPlan::PlanSequence({ Window(1, 10000) }, { other, dps, deadlyOnly }, Now, Lead);
    REQUIRE(rows.size() == 1);
    CHECK(rows[0].Bot == dps.Bot);
    rows = BotCooldownPlan::PlanSequence({ Window(1, 10000) }, { dps, Healer(4, "Druid", Tranquility, 180000) }, Now, Lead);
    REQUIRE(rows.size() == 1);
    CHECK(rows[0].Bot == Guid(4));
}

TEST_CASE("Sequence plan: a bot holding two accepted orders of one spell lands the one its outcome marked", "[botcooldownplan]")
{
    BotOrder::Board board;
    BotCooldownPlan::State state;
    BotCooldownPlan::Lane lane(board, state);
    ObjectGuid const healer = Guid(1);
    auto issue = [&](uint64 window)
    {
        BotCooldownPlan::Order order;
        order.Kind = BotCooldownPlan::OrderKind::GroupCooldown;
        order.Party = Raid;
        order.Bot = healer;
        order.BotName = "healer";
        order.Spell = Tranquility;
        order.Cooldown.WindowKey = window;
        return board.Issue(std::move(order), Now).Id;
    };
    uint64 const reactive = issue(77);
    uint64 const planned = issue(77);
    REQUIRE(board.Ack(reactive, BotCooldownPlan::Reason::None, Now + 10));
    REQUIRE(board.Ack(planned, BotCooldownPlan::Reason::None, Now + 10));

    // The aura applies inside the cast call, before the rotation reports the cast.
    lane.Outcome(healer, Now + 20);
    uint64 const fired = lane.Fire(healer, "healer", Raid, Tranquility, 8000, Now + 20);
    REQUIRE(fired == planned);
    REQUIRE(lane.Find(planned)->State == BotCooldownPlan::OrderState::Landed);
    REQUIRE(lane.Find(reactive)->State == BotCooldownPlan::OrderState::Accepted);

    // No fired order of the bot is left to close missed{no_outcome}.
    BotCooldownPlan::Snapshot snapshot;
    snapshot.NowMs = Now + 3000;
    lane.Sweep(snapshot, BotCooldownPlan::Config{});
    for (BotCooldownPlan::Order const& order : lane.Orders())
        REQUIRE(order.State != BotCooldownPlan::OrderState::Missed);
}

TEST_CASE("Sequence plan: overlapping windows take one cooldown", "[botcooldownplan]")
{
    std::vector<BotCooldownPlan::Agent> agents = {
        Healer(1, "Druid", Tranquility, 180000),
        Healer(3, "Disc", Barrier, 180000),
    };
    // A guide rule's window 28-40 s and a follow-up hit 34-40 s of the same boss event: one row, on the heavier.
    BotCooldownPlan::UpcomingWindow rule = Window(1, 28000, 1.0f);
    rule.EndMs = Now + 40000;
    BotCooldownPlan::UpcomingWindow hit = Window(2, 34000, 3.0f);
    hit.EndMs = Now + 40000;
    auto const rows = BotCooldownPlan::PlanSequence({ rule, hit }, agents, Now, Lead);
    REQUIRE(rows.size() == 1);
    CHECK(rows[0].WindowKey == 2);

    // A window that starts inside a fixed row's cooldown effect (fired at 26 s, 8 s) gets no row; a later one does.
    BotCooldownPlan::UpcomingWindow inEffect = Window(3, 33000);
    BotCooldownPlan::UpcomingWindow later = Window(4, 60000);
    BotCooldownPlan::PlanRow fixedRow;
    fixedRow.WindowKey = 9;
    fixedRow.Party = Raid;
    fixedRow.StartMs = Now + 28000;
    fixedRow.EndMs = Now + 30000;
    fixedRow.Bot = Guid(1);
    fixedRow.Spell = Tranquility;
    fixedRow.RecoveryMs = 180000;
    fixedRow.EffectMs = 8000;
    auto const next = BotCooldownPlan::PlanSequence({ inEffect, later }, agents, Now, Lead, { fixedRow });
    REQUIRE(next.size() == 1);
    CHECK(next[0].WindowKey == 4);
}

TEST_CASE("Window weight: the expected damage on one member inside the window", "[botcooldownplan]")
{
    using Spell = BotCooldownPlan::WindowSpell;
    auto const cast = [](float total, float durationMs) { Spell spell; spell.HasCast = true; spell.Total = total; spell.DurationMs = durationMs; return spell; };
    auto const hit = [](float average) { Spell spell; spell.HasHit = true; spell.Average = average; return spell; };

    // A stacking damage over time whose learned cast lasts 45 s counts only its share inside an 8 s window: Soulcoil Rite's
    // 156031 over 45277 ms is about 27569, not the cast's damage times its hits per cast.
    Spell rite = cast(156031.0f, 45277.0f);
    Spell invoke;
    invoke.Cast = true;
    CHECK(BotCooldownPlan::WindowDamage({ invoke, rite }, 8000) == Catch::Approx(156031.0f * 8000.0f / 45277.0f));

    // A cast that ends inside the window counts whole; a hit with no learned cast counts one hit.
    Spell barrageCast;
    barrageCast.Cast = true;
    CHECK(BotCooldownPlan::WindowDamage({ barrageCast, cast(53654.0f, 0.0f) }, 6000) == Catch::Approx(53654.0f));
    CHECK(BotCooldownPlan::WindowDamage({ barrageCast, hit(37389.0f) }, 8000) == Catch::Approx(37389.0f));

    // The cast's learned cast holds the hits it triggers: Stir the Depths (1290956, its 1292806 hits credited to it) counts
    // once, not once more for the hit spell's per-hit average.
    Spell stir = cast(120649.0f, 4180.0f);
    stir.Cast = true;
    CHECK(BotCooldownPlan::WindowDamage({ stir, hit(37389.0f) }, 8000) == Catch::Approx(120649.0f));
    // A hit spell cast on its own (its own learned cast) still counts beside it.
    CHECK(BotCooldownPlan::WindowDamage({ stir, cast(2666.0f, 0.0f) }, 8000) == Catch::Approx(120649.0f + 2666.0f));

    // Nothing learned: no weight (the caller's floor of 1).
    CHECK(BotCooldownPlan::WindowDamage({ barrageCast }, 8000) == 0.0f);
}

TEST_CASE("Sequence plan: a heavier window later in the pull keeps a cooldown from the lighter ones", "[botcooldownplan]")
{
    // The Twin Fangs: Venomous Emergence (light) at 43 s, Stir the Depths at 58.5 s and Vile Flood at 170 s planned at the
    // pull with four 180 s cooldowns; at 76 s the second set's Emergence and Stir appear with the first two rows fired.
    std::vector<BotCooldownPlan::Agent> agents = {
        Healer(1, "DruidA", Tranquility, 180000),
        Healer(2, "DruidB", Tranquility, 180000),
        Healer(3, "Disc", Barrier, 180000),
        Healer(4, "Paladin", 31821, 180000),
    };
    auto const pull = ByWindow(BotCooldownPlan::PlanSequence({ Window(1, 43000, 38600.0f), Window(2, 58500, 120649.0f),
        Window(3, 170000, 161925.0f) }, agents, Now, Lead));
    REQUIRE(pull.size() == 3);

    // At 76 s: the first two rows fired; their cooldowns are on recovery.
    uint32 const later = Now + 76000;
    std::vector<BotCooldownPlan::PlanRow> fixed = { pull.at(1), pull.at(2) };
    for (BotCooldownPlan::Agent& agent : agents)
        for (BotCooldownPlan::PlanRow const& row : fixed)
            if (agent.Bot == row.Bot)
                agent.Cooldowns[0].ReadyInMs = 180000 - (76000 - (row.StartMs - Now - Lead));
    BotCooldownPlan::UpcomingWindow emergence = Window(4, 119000, 38600.0f), stir = Window(5, 134500, 120649.0f), flood = Window(3, 170000, 161925.0f);
    auto const replan = ByWindow(BotCooldownPlan::PlanSequence({ emergence, stir, flood }, agents, later, Lead, fixed));
    // Two cooldowns are left: Vile Flood and Stir the Depths take them, the light Emergence gets none.
    CHECK(replan.count(3) == 1);
    CHECK(replan.count(5) == 1);
    CHECK(replan.count(4) == 0);
}

TEST_CASE("Own cooldowns: a healer's planned row holds its own casts while the cooldown would not be back for it", "[botcooldownplan]")
{
    auto entry = [](uint64 bot, uint32 startInMs, BotCooldownPlan::PlanStatus status)
    {
        BotCooldownPlan::PlanEntry planned;
        planned.Row.Bot = Guid(bot);
        planned.Row.Spell = Tranquility;
        planned.Row.RecoveryMs = 180000;
        planned.Row.StartMs = Now + startInMs;
        planned.Status = status;
        return planned;
    };
    std::vector<BotCooldownPlan::PlanEntry> const sequence = { entry(1, 8000, BotCooldownPlan::PlanStatus::Planned) };
    // A cast now leaves Tranquility recovering at the row's order 6 s later: held.
    CHECK(BotCooldownPlan::HoldsOwnCooldowns(sequence, Guid(1), Tranquility, Now, Lead));
    CHECK(BotCooldownPlan::HoldsOwnCooldowns(sequence, Guid(1), 0, Now, Lead));
    // Another group cooldown of the same healer is not the planned one: its own cast spends nothing the row needs.
    CHECK_FALSE(BotCooldownPlan::HoldsOwnCooldowns(sequence, Guid(1), Tranquility + 1, Now, Lead));
    // Another healer holds no row: its own casts are free.
    CHECK_FALSE(BotCooldownPlan::HoldsOwnCooldowns(sequence, Guid(2), Tranquility, Now, Lead));
    // The row is further away than the recovery: a cast now is back in time.
    CHECK_FALSE(BotCooldownPlan::HoldsOwnCooldowns({ entry(1, 190000, BotCooldownPlan::PlanStatus::Planned) }, Guid(1), Tranquility, Now, Lead));
    // An issued, fired or closed row holds nothing: the order or the re-plan answers it.
    for (BotCooldownPlan::PlanStatus status : { BotCooldownPlan::PlanStatus::Issued, BotCooldownPlan::PlanStatus::Fired,
        BotCooldownPlan::PlanStatus::Replanned, BotCooldownPlan::PlanStatus::Cancelled })
        CHECK_FALSE(BotCooldownPlan::HoldsOwnCooldowns({ entry(1, 8000, status) }, Guid(1), Tranquility, Now, Lead));
}

TEST_CASE("Reactive window: held through a window met at full health unless a member would die now", "[botcooldownplan]")
{
    std::vector<std::pair<uint32, uint32>> const fresh = { { 7000, 17000 } };
    CHECK(BotCooldownPlan::ReactiveHeld(fresh, 80.0f, 25.0f, 5000));       // ahead
    CHECK(BotCooldownPlan::ReactiveHeld(fresh, 26.0f, 25.0f, 10500));      // running
    CHECK(!BotCooldownPlan::ReactiveHeld(fresh, 25.0f, 25.0f, 10500));     // a member would die now
    CHECK(!BotCooldownPlan::ReactiveHeld(fresh, 80.0f, 25.0f, 17000));     // over
    CHECK(!BotCooldownPlan::ReactiveHeld({}, 80.0f, 25.0f, 10500));
}

TEST_CASE("Gather: a group cooldown waits until health is really lost", "[botcooldownplan]")
{
    auto party = [](std::initializer_list<std::pair<float, float>> members)     // lost in 5 s, health
    {
        BotCooldownPlan::Pressure pressure;
        for (auto const& [lost, health] : members)
            pressure.Add(lost, health);
        return pressure;
    };
    // The pack has just met the tank: everything is projected, nothing is lost.
    CHECK_FALSE(BotCooldownPlan::DamageLanded(party({ { 0, 100 }, { 0, 100 }, { 0, 100 }, { 0, 96 }, { 0, 100 } })));
    // Much is lost and healed again: no member is low.
    CHECK_FALSE(BotCooldownPlan::DamageLanded(party({ { 120, 90 }, { 20, 84 }, { 20, 95 }, { 0, 100 }, { 0, 100 } })));
    // One member is hurt, the party loses little.
    CHECK_FALSE(BotCooldownPlan::DamageLanded(party({ { 40, 80 }, { 35, 60 }, { 0, 100 }, { 0, 100 }, { 0, 100 } })));
    // The losses of all members count together.
    CHECK(BotCooldownPlan::DamageLanded(party({ { 80, 74 }, { 40, 85 }, { 30, 90 }, { 0, 100 }, { 0, 100 } })));
    // A member near death is loss enough.
    CHECK(BotCooldownPlan::DamageLanded(party({ { 0, 100 }, { 60, 40 }, { 0, 100 }, { 0, 100 }, { 0, 100 } })));
    CHECK_FALSE(BotCooldownPlan::DamageLanded(BotCooldownPlan::Pressure()));
}

TEST_CASE("Gather: a healer's second group cooldown is left for later", "[botcooldownplan]")
{
    BotOrder::Board board;
    BotCooldownPlan::State state;
    BotCooldownPlan::Lane lane(board, state);
    BotCooldownPlan::Pressure hurt;
    hurt.Add(180.0f, 35.0f);
    hurt.Add(100.0f, 60.0f);
    CHECK_FALSE(BotCooldownPlan::KeptInReserve(lane, Guid(1), hurt, Now));
    lane.Fire(Guid(1), "a", Raid, Tranquility, 8000, Now);
    CHECK(BotCooldownPlan::KeptInReserve(lane, Guid(1), hurt, Now + 10000));
    CHECK(BotCooldownPlan::KeptInReserve(lane, Guid(1), hurt, Now + BotCooldownPlan::ReserveMs - 1));
    CHECK_FALSE(BotCooldownPlan::KeptInReserve(lane, Guid(1), hurt, Now + BotCooldownPlan::ReserveMs));
    // Another member's cooldown is its own.
    CHECK_FALSE(BotCooldownPlan::KeptInReserve(lane, Guid(2), hurt, Now + 10000));
    // Two members near death need both.
    hurt.Add(80.0f, 20.0f);
    CHECK_FALSE(BotCooldownPlan::KeptInReserve(lane, Guid(1), hurt, Now + 10000));
}

TEST_CASE("Gather: a party that dies through its running group cooldown gets the next one", "[botcooldownplan]")
{
    auto pressure = [](float lost, float low)
    {
        BotCooldownPlan::Pressure p;
        p.Add(lost, low);
        p.Add(0.0f, 70.0f);
        return p;
    };
    CHECK(BotCooldownPlan::Overwhelmed(pressure(311.0f, 19.0f)));
    CHECK(BotCooldownPlan::Overwhelmed(pressure(306.0f, 34.0f)));
    CHECK_FALSE(BotCooldownPlan::Overwhelmed(pressure(299.0f, 34.0f)));     // one cooldown holds this
    CHECK_FALSE(BotCooldownPlan::Overwhelmed(pressure(356.0f, 46.0f)));     // much lost, healed again
    CHECK_FALSE(BotCooldownPlan::Overwhelmed(BotCooldownPlan::Pressure()));

    BotOrder::Board board;
    BotCooldownPlan::State state;
    BotCooldownPlan::Lane lane(board, state);
    constexpr uint32 SpiritLink = 98008;
    BotCooldownPlan::Snapshot snapshot;
    snapshot.NowMs = Now;
    snapshot.Parties = { Raid };
    snapshot.Agents = { Healer(1, "Shaman", SpiritLink, 180000) };
    snapshot.Agents[0].Cooldowns[0].Deadly = true;
    BotCooldownPlan::Window window;
    window.Key = 1;
    window.Party = Raid;
    window.Kind = BotCooldownPlan::WindowKind::GroupDeadly;
    window.StartMs = Now;
    window.EndMs = Now + 60000;
    snapshot.Windows = { window };
    auto const ordered = [&](uint32 now, bool overwhelmed)
    {
        snapshot.NowMs = now;
        snapshot.Windows[0].Overwhelmed = overwhelmed;
        std::vector<std::pair<ObjectGuid, uint64>> none;
        return BotCooldownPlan::PlanCooldowns(snapshot, lane, BotCooldownPlan::Config(), none).size();
    };
    REQUIRE(ordered(Now, false) == 1);
    // Healing Tide lasts 12 s, cast by the same healer.
    lane.Fire(Guid(1), "Shaman", Raid, 108280, 12000, Now);
    CHECK(ordered(Now + 6000, false) == 0);
    CHECK(ordered(Now + 4999, true) == 0);
    CHECK(ordered(Now + 5000, true) == 1);
    CHECK(BotCooldownPlan::KeptInReserve(lane, Guid(1), pressure(311.0f, 19.0f), Now + 4999));
    CHECK_FALSE(BotCooldownPlan::KeptInReserve(lane, Guid(1), pressure(311.0f, 19.0f), Now + 27000));
    CHECK(BotCooldownPlan::KeptInReserve(lane, Guid(1), pressure(234.0f, 36.0f), Now + 27000));

    // The window's own order fired: it is served for a party its cooldown holds, open again for one that still dies.
    std::vector<std::pair<ObjectGuid, uint64>> none;
    snapshot.NowMs = Now + 30000;
    snapshot.Windows[0].Overwhelmed = false;
    lane.Commit(snapshot, BotCooldownPlan::PlanCooldowns(snapshot, lane, BotCooldownPlan::Config(), none), none);
    CHECK(lane.WindowServed(Raid, 1));
    CHECK(lane.WindowServed(Raid, 1, true));     // the order is still open
    CHECK(ordered(Now + 30100, true) == 0);
    for (BotOrder::Order& order : board.Of(BotOrder::OrderKind::GroupCooldown))
        if (order.Spell == SpiritLink)
            board.SetState(order, BotOrder::OrderState::Accepted, BotOrder::Reason::None, Now + 30100);
    lane.Fire(Guid(1), "Shaman", Raid, SpiritLink, 6000, Now + 30200);
    lane.Outcome(Guid(1), Now + 30300);
    CHECK(lane.WindowServed(Raid, 1));
    CHECK_FALSE(lane.WindowServed(Raid, 1, true));
    CHECK(ordered(Now + 40000, false) == 0);
    CHECK(ordered(Now + 40000, true) == 1);
}

TEST_CASE("Gather: every hit on the whole party gets a group cooldown", "[botcooldownplan]")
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
    // Its cast runs: the projections wait until its own window opens.
    CHECK(strikes[0].Ahead(Now, 1000));
    CHECK_FALSE(strikes[0].Ahead(Now + 500, 1000));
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
    // A hit answered by a running cooldown takes no second one for the loss alone.
    BotCooldownPlan::Pressure heavy;
    heavy.Add(320.0f, 38.0f);
    CHECK(BotCooldownPlan::Overwhelmed(heavy));
    CHECK_FALSE(BotCooldownPlan::NeedsSecond(heavy));
    CHECK(BotCooldownPlan::NeedsSecond(dying));
}

TEST_CASE("Member healing: the healing of a hurt party per living member, the others' own healing on top", "[botcooldownplan]")
{
    // 245k/s from one another over five living members is 49k/s a member; the four others heal themselves 108k/s together.
    CHECK(BotCooldownPlan::MemberHealPerSec(245000.0, 108000.0, 5) == Catch::Approx(76000.0f));
    CHECK(BotCooldownPlan::MemberHealPerSec(500000.0, 0.0, 5) == Catch::Approx(100000.0f));
    CHECK(BotCooldownPlan::MemberHealPerSec(0.0, 108000.0, 5) == Catch::Approx(27000.0f));
    CHECK(BotCooldownPlan::MemberHealPerSec(500000.0, 100000.0, 0) == 0.0f);
}

TEST_CASE("Healing counts against a window's damage only while the hits land", "[botcooldownplan]")
{
    // Overwhelming Onslaught at +24: 1445k in three hits within 2 s of a 4 s window, on 1152k mean health.
    auto const project = [](int32 damageMs, float healPerSec)
    {
        std::vector<BotCooldownPlan::UpcomingWindow> windows = { Window(1, 9000, 1445000.0f) };
        windows[0].EndMs = windows[0].StartMs + 4000;
        windows[0].DamageMs = damageMs;
        BotCooldownPlan::ProjectWindows(windows, 1152000.0f, 1152000.0f, healPerSec, Now, false, 0.95f, 0.6f);
        return windows.front();
    };
    CHECK(project(-1, 89000.0f).Fresh);
    CHECK_FALSE(project(2000, 89000.0f).Fresh);
    CHECK_FALSE(project(2000, 130000.0f).Fresh);
    CHECK_FALSE(project(0, 1000000.0f).Fresh);
    // The replanned window keeps it.
    std::vector<BotCooldownPlan::UpcomingWindow> const windows = { project(2000, 89000.0f) };
    std::vector<BotCooldownPlan::PlanRow> const rows = BotCooldownPlan::PlanSequence(windows, { Healer(1, "A", Tranquility, 180000) }, Now, Lead, {});
    REQUIRE(rows.size() == 1);
    CHECK(rows[0].DamageMs == 2000);
}

TEST_CASE("A window met at full health is held through only when the members outlive it", "[botcooldownplan]")
{
    auto const project = [](float weight, float health, float healPerSec, bool met)
    {
        std::vector<BotCooldownPlan::UpcomingWindow> windows = { Window(1, 9000, weight) };
        BotCooldownPlan::ProjectWindows(windows, health, 1000.0f, healPerSec, Now, met, 0.95f, 0.6f);
        return windows.front();
    };
    // Heavy but outlived: no raid cooldown. A window has 8 s.
    CHECK(project(700.0f, 1000.0f, 0.0f, false).Fresh);
    // More than a full health: it needs one, unless the healing while it runs makes up the difference.
    CHECK_FALSE(project(1200.0f, 1000.0f, 0.0f, false).Fresh);
    CHECK(project(1200.0f, 1000.0f, 50.0f, false).Fresh);
    CHECK_FALSE(project(1200.0f, 1000.0f, 20.0f, false).Fresh);
    // Met hurt, or after the pull's first window: never held through.
    CHECK_FALSE(project(700.0f, 800.0f, 0.0f, false).Fresh);
    CHECK_FALSE(project(700.0f, 1000.0f, 0.0f, true).Fresh);

    // The members' absorbs add to their health, their ready defensives take their share away.
    auto const guarded = [](float weight, BotCooldownPlan::OwnGuard const& guard)
    {
        std::vector<BotCooldownPlan::UpcomingWindow> windows = { Window(1, 9000, weight) };
        BotCooldownPlan::ProjectWindows(windows, 1000.0f, 1000.0f, 0.0f, Now, false, 0.95f, 0.6f, guard);
        return windows.front().Fresh;
    };
    CHECK_FALSE(guarded(1400.0f, {}));
    CHECK(guarded(1400.0f, { 450.0f, 0.0f }));
    CHECK(guarded(1400.0f, { 0.0f, 0.3f }));
    CHECK_FALSE(guarded(2000.0f, { 450.0f, 0.2f }));
    // The healing of a hurt party counts for the 8 s the damage lands, and not for hits that land at once.
    CHECK(guarded(1700.0f, { 0.0f, 0.0f, 100.0f }));
    CHECK_FALSE(guarded(1900.0f, { 0.0f, 0.0f, 100.0f }));
    std::vector<BotCooldownPlan::UpcomingWindow> burst = { Window(1, 9000, 1200.0f) };
    burst[0].DamageMs = 1500;
    BotCooldownPlan::ProjectWindows(burst, 1000.0f, 1000.0f, 0.0f, Now, false, 0.95f, 0.6f, { 0.0f, 0.0f, 100.0f });
    CHECK_FALSE(burst[0].Fresh);

    // The plan gives the lethal first window a raid cooldown.
    std::vector<BotCooldownPlan::UpcomingWindow> windows = { Window(1, 9000, 1200.0f) };
    BotCooldownPlan::ProjectWindows(windows, 1000.0f, 1000.0f, 0.0f, Now, false, 0.95f, 0.6f);
    CHECK_FALSE(BotCooldownPlan::PlanSequence(windows, { Healer(1, "A", Tranquility, 180000) }, Now, Lead, {}).empty());
}

TEST_CASE("The declared damage of a cast counts its hits and what its protection leaves", "[BotCooldownSequence]")
{
    // Overwhelming Onslaught at +24: three hits of 2409k, 20% left behind the barrier.
    REQUIRE(std::abs(BotCooldownPlan::DeclaredDamage(2409000.0f, 0.2f, 3) - 1445400.0f) < 10.0f);
    REQUIRE(BotCooldownPlan::DeclaredDamage(0.0f, 1.0f, 1) == 1.0f);
}

TEST_CASE("A party-wide hit is weighed on a living member that is not the tank", "[botcooldownplan]")
{
    using BotCooldownPlan::HitMember;
    CHECK(HitMember({ { true, true }, { false, false }, { true, false }, { true, false } }) == std::optional<std::size_t>(2));
    CHECK_FALSE(HitMember({ { true, true }, { false, false } }));
    CHECK_FALSE(HitMember({}));
}

TEST_CASE("A hit aimed at one member is weighed on that member", "[botcooldownplan]")
{
    using BotCooldownPlan::HitMember;
    // The boss's victim, the tank included; a named unit that is not the tank.
    CHECK(HitMember({ { true, false }, { true, true, true } }) == std::optional<std::size_t>(1));
    CHECK(HitMember({ { true, true }, { true, false }, { true, false, true } }) == std::optional<std::size_t>(2));
    // A dead one leaves the hit to the party's member.
    CHECK(HitMember({ { false, true, true }, { true, false } }) == std::optional<std::size_t>(1));
}

TEST_CASE("Sequence plan: seven windows to the kill, the first cooldown spent is back for the last window", "[botcooldownplan]")
{
    constexpr uint32 SpiritLinkTotem = 98008;
    constexpr uint32 HealingTideTotem = 108280;
    constexpr uint32 RallyingCry = 97462;
    BotCooldownPlan::Agent shaman = Healer(1, "Shaman", SpiritLinkTotem, 174000);
    shaman.Cooldowns.push_back(shaman.Cooldowns.front());
    shaman.Cooldowns.back().Spell = HealingTideTotem;
    shaman.Cooldowns.back().RecoveryMs = 133000;
    BotCooldownPlan::Agent warrior = Healer(2, "Warrior", RallyingCry, 180000);
    warrior.Healer = false;

    std::vector<uint32> const starts = { 20000, 45000, 85000, 110000, 150000, 175000, 215000 };
    std::vector<BotCooldownPlan::UpcomingWindow> windows;
    for (uint32 i = 0; i < starts.size(); ++i)
        windows.push_back(Window(i + 1, starts[i]));

    auto const rows = BotCooldownPlan::PlanSequence(windows, { shaman, warrior }, Now, Lead);
    // Four rows are the most these recoveries give at one a window: only a cooldown spent on the first window is back by the last.
    std::map<uint64, BotCooldownPlan::PlanRow> const plan = ByWindow(rows);
    CHECK(plan.size() == 4);
    REQUIRE(plan.count(1));
    REQUIRE(plan.count(7));
    CHECK(plan.at(1).Spell == plan.at(7).Spell);
}

TEST_CASE("The repeat of a boss event is read from its due times", "[botcooldownplan]")
{
    BotCooldownPlan::EventRepeat repeat;
    BotCooldownPlan::NoteEventDue(repeat, Now + 6000, Now, 5000);
    CHECK(repeat.EveryMs == 0);
    // Pushed back while still ahead, and a cast in progress that delays it a little: the same turn.
    BotCooldownPlan::NoteEventDue(repeat, Now + 16000, Now + 1000, 5000);
    BotCooldownPlan::NoteEventDue(repeat, Now + 17000, Now + 16500, 5000);
    CHECK(repeat.EveryMs == 0);
    BotCooldownPlan::NoteEventDue(repeat, Now + 57000, Now + 41000, 5000);
    CHECK(repeat.EveryMs == 40000);
    CHECK(repeat.DueMs == Now + 57000);
}

TEST_CASE("The time a boss lives is read from its health loss", "[botcooldownplan]")
{
    CHECK(BotCooldownPlan::FightLeftMs(800, 200, 30000, 15000) == 120000);
    CHECK(BotCooldownPlan::FightLeftMs(800, 200, 10000, 15000) == 0);
    CHECK(BotCooldownPlan::FightLeftMs(800, 0, 30000, 15000) == 0);
}

TEST_CASE("The later turns of a window end with the boss", "[botcooldownplan]")
{
    BotCooldownPlan::UpcomingWindow window = Window(1, 16000, 700.0f);
    window.Fresh = true;
    std::vector<BotCooldownPlan::UpcomingWindow> const turns = BotCooldownPlan::ExpectedRepeats(window, 40000, 184000, Now);
    REQUIRE(turns.size() == 4);
    CHECK(BotCooldownPlan::ExpectedRepeats(window, 40000, 183000, Now).size() == 3);
    CHECK(turns.front().StartMs == Now + 56000);
    CHECK(turns.back().StartMs == Now + 176000);
    CHECK(turns.back().EndMs == Now + 184000);
    CHECK(turns.front().Weight == 700.0f);
    CHECK(turns.front().Expected);
    CHECK_FALSE(turns.front().Fresh);
    CHECK(BotCooldownPlan::ExpectedRepeats(window, 0, 180000, Now).empty());
    CHECK(BotCooldownPlan::ExpectedRepeats(window, 8000, 180000, Now).empty());
    CHECK(BotCooldownPlan::ExpectedRepeats(window, 40000, 0, Now).empty());
    CHECK(BotCooldownPlan::ExpectedRepeats(window, 10000, 100000000, Now).size() == BotCooldownPlan::MaxExpectedRepeats);
}

TEST_CASE("Sequence plan: a party's three raid cooldowns over the whole fight", "[botcooldownplan]")
{
    // The Hoardmonger's bellows 40 s apart, planned as the second is scheduled; Healing Tide Totem, Spirit Link Totem and Rallying Cry.
    BotCooldownPlan::Agent shaman = Healer(1, "Shaman", 108280, 120000);
    shaman.Cooldowns.push_back(shaman.Cooldowns.front());
    shaman.Cooldowns.back().Spell = 98008;
    shaman.Cooldowns.back().RecoveryMs = 180000;
    BotCooldownPlan::Agent warrior = Healer(2, "Warrior", 97462, 180000);
    warrior.Healer = false;
    auto const plan = [&](uint32 leftMs, float health)
    {
        BotCooldownPlan::UpcomingWindow const next = Window(2, 16000, 900.0f);
        std::vector<BotCooldownPlan::UpcomingWindow> windows = { next };
        uint64 key = 3;
        for (BotCooldownPlan::UpcomingWindow& turn : BotCooldownPlan::ExpectedRepeats(next, 40000, leftMs, Now))
        {
            turn.Key = key++;
            windows.push_back(turn);
        }
        BotCooldownPlan::ProjectWindows(windows, health, 1000.0f, 150.0f, Now, true, 0.95f, 0.6f);
        return BotCooldownPlan::PlanSequence(windows, { shaman, warrior }, Now, Lead);
    };
    // Five windows left: the totem back after 120 s serves two of them, so only the last one has none.
    auto const five = ByWindow(plan(190000, 1000.0f));
    REQUIRE(five.size() == 4);
    CHECK(five.count(6) == 0);
    CHECK(five.at(2).Spell == 108280);
    CHECK(five.at(5).Spell == 108280);
    // The boss dies after two more: the next window takes one now.
    auto const three = ByWindow(plan(110000, 1000.0f));
    REQUIRE(three.size() == 3);
    CHECK(three.count(2) == 1);
    // Seven windows left: the totem serves three, the two others one of the next two each, and one of them stacks on the last.
    auto const seven = plan(270000, 1000.0f);
    CHECK(seven.size() == 6);
    CHECK(std::count_if(seven.begin(), seven.end(), [](BotCooldownPlan::PlanRow const& row) { return row.Spell == 108280; }) == 3);
    CHECK(std::count_if(seven.begin(), seven.end(), [](BotCooldownPlan::PlanRow const& row) { return row.WindowKey == 8; }) == 2);
    for (uint64 key : { 2, 3, 4, 5 })
        CHECK(std::any_of(seven.begin(), seven.end(), [&](BotCooldownPlan::PlanRow const& row) { return row.WindowKey == key; }));
}

TEST_CASE("Sequence plan: a heavy window's second cooldown never leaves another window without one", "[botcooldownplan]")
{
    std::vector<BotCooldownPlan::Agent> agents = { Healer(1, "Druid", Tranquility, 180000), Healer(2, "Priest", DivineHymn, 180000) };
    BotCooldownPlan::UpcomingWindow heavy = Window(1, 10000, 3.0f);
    heavy.Need = 2;
    std::vector<BotCooldownPlan::PlanRow> rows = BotCooldownPlan::PlanSequence({ heavy, Window(2, 60000) }, agents, Now, Lead);
    REQUIRE(rows.size() == 2);
    CHECK(rows[0].WindowKey == 1);
    CHECK(rows[1].WindowKey == 2);
    // With a third healer it stacks.
    agents.push_back(Healer(3, "Disc", Barrier, 180000));
    rows = BotCooldownPlan::PlanSequence({ heavy, Window(2, 60000) }, agents, Now, Lead);
    REQUIRE(rows.size() == 3);
    CHECK(rows[1].WindowKey == 1);
    CHECK(rows[0].Bot != rows[1].Bot);
}

TEST_CASE("Sequence plan: windows the members guard themselves come after the others, a late cooldown still serves", "[botcooldownplan]")
{
    // Bellows 40.1 s apart, each more than a full health; the members' own two minute defensives stand at the first, fourth and seventh.
    BotCooldownPlan::Agent shaman = Healer(1, "Shaman", 108280, 120000);
    shaman.Cooldowns.push_back(shaman.Cooldowns.front());
    shaman.Cooldowns.back().Spell = 98008;
    shaman.Cooldowns.back().RecoveryMs = 180000;
    BotCooldownPlan::Agent warrior = Healer(2, "Warrior", 97462, 180000);
    warrior.Healer = false;
    std::vector<BotCooldownPlan::UpcomingWindow> windows;
    for (uint32 turn = 2; turn <= 7; ++turn)
    {
        BotCooldownPlan::UpcomingWindow window = Window(turn, 16000 + (turn - 2) * 40100, 2500.0f);
        window.Projected = 1000.0f - 100.0f * float(turn);
        window.Expected = turn > 2;
        window.Cover = turn == 4 || turn == 7 ? 0.4f : 0.1f;
        windows.push_back(window);
    }
    auto const plan = ByWindow(BotCooldownPlan::PlanSequence(windows, { shaman, warrior }, Now, Lead));
    for (uint64 key : { 2, 3, 5, 6 })
        CHECK(plan.count(key) == 1);
    CHECK(plan.count(4) == 0);
    // The totem back after 120 s serves two of them.
    CHECK(std::count_if(plan.begin(), plan.end(), [](auto const& row) { return row.second.Spell == 108280; }) == 2);

    // Back 2.9 s after the window's start: it still serves it; 3.1 s after, it does not.
    CHECK(BotCooldownPlan::PlanSequence({ Window(1, 10000) }, { Healer(1, "A", Tranquility, 180000, 12900) }, Now, Lead).size() == 1);
    CHECK(BotCooldownPlan::PlanSequence({ Window(1, 10000) }, { Healer(1, "A", Tranquility, 180000, 13100) }, Now, Lead).empty());
}

TEST_CASE("Sequence plan: a cooldown that would miss a worse later window waits, one that is back for it does not", "[botcooldownplan]")
{
    auto const turn = [](uint64 key, uint32 inMs, float cover, float projected = 1000.0f)
    {
        BotCooldownPlan::UpcomingWindow window = Window(key, inMs, 2000.0f);
        window.Projected = projected;
        window.Cover = cover;
        window.Expected = key > 1;
        return window;
    };
    // Both kill, the later one by more: the members' own defensives stand at the first.
    std::vector<BotCooldownPlan::UpcomingWindow> const windows = { turn(1, 10000, 0.4f), turn(2, 90000, 0.0f) };
    auto const slow = ByWindow(BotCooldownPlan::PlanSequence(windows, { Healer(1, "A", Tranquility, 180000) }, Now, Lead));
    CHECK(slow.size() == 1);
    CHECK(slow.count(2) == 1);
    CHECK(BotCooldownPlan::PlanSequence(windows, { Healer(1, "A", Tranquility, 60000) }, Now, Lead).size() == 2);
    // The same with less health left at the later one, and nothing else between them.
    CHECK(ByWindow(BotCooldownPlan::PlanSequence({ turn(1, 10000, 0.0f), turn(2, 90000, 0.0f, 500.0f) }, { Healer(1, "A", Tranquility, 180000) },
        Now, Lead)).count(2) == 1);
    // As dangerous within a tenth: the party has to live through the earlier one first.
    CHECK(ByWindow(BotCooldownPlan::PlanSequence({ turn(1, 10000, 0.02f), turn(2, 90000, 0.0f) }, { Healer(1, "A", Tranquility, 180000) },
        Now, Lead)).count(1) == 1);
}

TEST_CASE("Sequence plan: a window left with none has the cooldowns dealt again", "[botcooldownplan]")
{
    // Two are ready, the third is back for the last window only. The worst two windows come first and would take both ready ones.
    std::vector<BotCooldownPlan::UpcomingWindow> windows;
    for (uint32 at = 0; at < 3; ++at)
    {
        BotCooldownPlan::UpcomingWindow window = Window(5 + at, 43000 + at * 40100, 2500.0f);
        window.Projected = 1100.0f;
        window.Cover = 0.3f - 0.1f * float(at);
        window.Expected = true;
        windows.push_back(window);
    }
    BotCooldownPlan::Agent shaman = Healer(1, "Shaman", 108280, 120000);
    shaman.Cooldowns.push_back(shaman.Cooldowns.front());
    shaman.Cooldowns.back().Spell = 98008;
    shaman.Cooldowns.back().RecoveryMs = 180000;
    shaman.Cooldowns.back().ReadyInMs = 97000;
    BotCooldownPlan::Agent warrior = Healer(2, "Warrior", 97462, 180000);
    warrior.Healer = false;
    auto const plan = ByWindow(BotCooldownPlan::PlanSequence(windows, { shaman, warrior }, Now, Lead));
    REQUIRE(plan.size() == 3);
    CHECK(plan.at(7).Spell == 98008);
    // The third not back in time either: no deal serves all three, the two worst keep theirs.
    shaman.Cooldowns.back().ReadyInMs = 170000;
    auto const two = ByWindow(BotCooldownPlan::PlanSequence(windows, { shaman, warrior }, Now, Lead));
    CHECK(two.size() == 2);
    CHECK(two.count(5) == 0);
}

TEST_CASE("A held cooldown is ordered only when no other one is ready", "[botcooldownplan]")
{
    BotCooldownPlan::Snapshot snapshot;
    snapshot.NowMs = Now;
    BotCooldownPlan::Window deadly;
    deadly.Key = 1;
    deadly.Party = Healer(1, "A", Tranquility, 180000).Party;
    deadly.Kind = BotCooldownPlan::WindowKind::GroupDeadly;
    deadly.StartMs = Now;
    deadly.EndMs = Now + 5000;
    snapshot.Windows = { deadly };
    snapshot.Agents = { Healer(1, "A", Tranquility, 180000), Healer(2, "B", DivineHymn, 180000) };
    for (BotCooldownPlan::Agent& agent : snapshot.Agents)
        agent.Cooldowns[0].Deadly = true;
    snapshot.Agents[0].Cooldowns[0].Held = true;
    BotOrder::Board board;
    BotCooldownPlan::State state;
    BotCooldownPlan::Lane const lane(board, state);
    std::vector<std::pair<ObjectGuid, uint64>> none;
    auto orders = BotCooldownPlan::PlanCooldowns(snapshot, lane, {}, none);
    REQUIRE(orders.size() == 1);
    CHECK(orders[0].Spell == DivineHymn);
    snapshot.Agents.pop_back();
    orders = BotCooldownPlan::PlanCooldowns(snapshot, lane, {}, none);
    REQUIRE(orders.size() == 1);
    CHECK(orders[0].Spell == Tranquility);
}

TEST_CASE("A cooldown given back to the plan is ordered again when the member dies after all, one refused otherwise is not", "[botcooldownplan]")
{
    auto const orderedAgain = [](BotCooldownPlan::Reason why)
    {
        BotCooldownPlan::Snapshot snapshot;
        snapshot.NowMs = Now;
        BotCooldownPlan::Window deadly;
        deadly.Key = 1;
        deadly.Party = Healer(1, "A", Tranquility, 180000).Party;
        deadly.Kind = BotCooldownPlan::WindowKind::GroupDeadly;
        deadly.StartMs = Now;
        deadly.EndMs = Now + 5000;
        snapshot.Windows = { deadly };
        snapshot.Agents = { Healer(1, "A", Tranquility, 180000) };
        snapshot.Agents[0].Cooldowns[0].Deadly = true;
        snapshot.Agents[0].Cooldowns[0].Held = true;
        BotOrder::Board board;
        BotCooldownPlan::State state;
        BotCooldownPlan::Lane lane(board, state);
        std::vector<std::pair<ObjectGuid, uint64>> none;
        lane.Commit(snapshot, BotCooldownPlan::PlanCooldowns(snapshot, lane, {}, none), none);
        auto placed = lane.Orders();
        REQUIRE(placed.begin() != placed.end());
        board.Ack((*placed.begin()).Id, why, Now + 100);
        snapshot.NowMs = Now + 500;
        return BotCooldownPlan::PlanCooldowns(snapshot, lane, {}, none).size() == 1;
    };
    CHECK(orderedAgain(BotCooldownPlan::Reason::Held));
    CHECK_FALSE(orderedAgain(BotCooldownPlan::Reason::Busy));
}

TEST_CASE("A hit that kills one marked member takes the raid cooldown held for a later window", "[botcooldownplan]")
{
    // An Echoing Maul of 111 % on a healer at full health with 2 % of absorb: Rallying Cry's 15 % save it, Devotion Aura's 9 % do too.
    using BotCooldownPlan::SavesMarked;
    CHECK(SavesMarked(100.0f, 2.0f, 111.0f, { 0.0f, 15.0f }));
    CHECK_FALSE(SavesMarked(100.0f, 2.0f, 111.0f, { 0.0f, 10.0f }));
    CHECK(SavesMarked(100.0f, 2.0f, 108.0f, { 0.09f, 0.0f }));
    CHECK_FALSE(SavesMarked(100.0f, 2.0f, 111.0f, {}));
    CHECK_FALSE(SavesMarked(100.0f, 15.0f, 111.0f, { 0.0f, 15.0f }));      // it lives without
    CHECK_FALSE(SavesMarked(60.0f, 0.0f, 111.0f, { 0.0f, 15.0f }));        // it dies with it

    BotCooldownPlan::Snapshot snapshot;
    snapshot.NowMs = Now;
    snapshot.Agents = { Healer(1, "A", Tranquility, 180000), Healer(2, "B", DivineHymn, 180000) };
    for (BotCooldownPlan::Agent& agent : snapshot.Agents)
        agent.Cooldowns[0].Raid = agent.Cooldowns[0].Deadly = true;
    snapshot.Agents[0].Cooldowns[0].Held = true;
    snapshot.Agents[0].Cooldowns[0].ReadyInMs = 1;
    BotCooldownPlan::Window marked;
    marked.Key = 1;
    marked.Party = snapshot.Agents[0].Party;
    marked.Kind = BotCooldownPlan::WindowKind::GroupDeadly;
    marked.StartMs = Now + 900;
    marked.EndMs = Now + 1900;
    marked.Strike = marked.Marked = true;
    marked.Savers = { { Guid(1), Tranquility } };
    snapshot.Windows = { marked };
    BotOrder::Board board;
    BotCooldownPlan::State state;
    BotCooldownPlan::Lane const lane(board, state);
    std::vector<std::pair<ObjectGuid, uint64>> none;
    // Only the cooldown the member outlives the hit under, though the plan holds it and another is free.
    auto orders = BotCooldownPlan::PlanCooldowns(snapshot, lane, {}, none);
    REQUIRE(orders.size() == 1);
    CHECK(orders[0].Spell == Tranquility);
    // It goes before a raid damage event's window open at the same moment.
    BotCooldownPlan::Window event = marked;
    event.Key = 2;
    event.Kind = BotCooldownPlan::WindowKind::RaidCooldown;
    event.StartMs = Now;
    event.Marked = false;
    event.Savers.clear();
    snapshot.Windows = { event, marked };
    orders = BotCooldownPlan::PlanCooldowns(snapshot, lane, {}, none);
    REQUIRE(orders.size() == 1);
    CHECK(orders[0].Cooldown.WindowKey == 1);
    snapshot.Windows = { marked };
    // One the bursts of the fight need stays theirs, one still recovering is none.
    snapshot.Agents[0].Cooldowns[0].Reserved = true;
    CHECK(BotCooldownPlan::PlanCooldowns(snapshot, lane, {}, none).empty());
    snapshot.Agents[0].Cooldowns[0].Reserved = snapshot.Agents[0].Cooldowns[0].Held = false;
    snapshot.Agents[0].Cooldowns[0].ReadyInMs = 5000;
    CHECK(BotCooldownPlan::PlanCooldowns(snapshot, lane, {}, none).empty());
}

TEST_CASE("A turn past the projected end of the fight counts by its chance", "[botcooldownplan]")
{
    CHECK(BotCooldownPlan::TurnChance(90000, 100000) == 1.0f);
    CHECK(BotCooldownPlan::TurnChance(100000, 100000) == 1.0f);
    CHECK(std::abs(BotCooldownPlan::TurnChance(120000, 100000) - 0.5f) < 0.01f);
    CHECK(BotCooldownPlan::TurnChance(140000, 100000) == 0.0f);
    CHECK(BotCooldownPlan::TurnChance(1000, 0) == 0.0f);
}

TEST_CASE("The soonest turn a boss declares is met, a later one as far as the fight lasts", "[botcooldownplan]")
{
    CHECK(BotCooldownPlan::DeclaredTurnChance(true, 45000, 30000) == 1.0f);
    CHECK(BotCooldownPlan::DeclaredTurnChance(false, 45000, 30000) == 0.0f);
    CHECK(BotCooldownPlan::DeclaredTurnChance(false, 45000, 60000) == 1.0f);
    CHECK(BotCooldownPlan::DeclaredTurnChance(false, 45000, 0) == 1.0f);
}

TEST_CASE("The turns past the projected end are planned with slack only", "[botcooldownplan]")
{
    BotCooldownPlan::UpcomingWindow const window = Window(1, 10000, 700.0f);
    auto const turns = BotCooldownPlan::ExpectedRepeats(window, 40000, 100000, Now, true);
    REQUIRE(turns.size() == 3);
    CHECK_FALSE(turns[1].PastEnd);
    CHECK(turns[2].PastEnd);
    CHECK(BotCooldownPlan::ExpectedRepeats(window, 40000, 100000, Now).size() == 2);
}

TEST_CASE("Sequence plan: a turn past the projected end is served by which cooldown goes first", "[botcooldownplan]")
{
    // The turns after the first one, 40.1 s apart; two minutes, three minutes and three minutes of cooldown, all ready.
    auto const planned = [](uint32 turns, bool past, float firstCover)
    {
        std::vector<BotCooldownPlan::UpcomingWindow> windows;
        for (uint32 at = 0; at < turns; ++at)
        {
            BotCooldownPlan::UpcomingWindow window = Window(2 + at, 3000 + at * 40100, 2500.0f);
            window.Projected = 1100.0f;
            window.Cover = at == 0 ? firstCover : at == 2 ? 0.2f : 0.1f;
            window.Expected = at > 0;
            window.PastEnd = past && at + 1 == turns;
            windows.push_back(window);
        }
        BotCooldownPlan::Agent shaman = Healer(1, "Shaman", 108280, 120000);
        shaman.Cooldowns.push_back(shaman.Cooldowns.front());
        shaman.Cooldowns.back().Spell = 98008;
        shaman.Cooldowns.back().RecoveryMs = 180000;
        BotCooldownPlan::Agent warrior = Healer(2, "Warrior", 97462, 180000);
        warrior.Healer = false;
        return ByWindow(BotCooldownPlan::PlanSequence(windows, { shaman, warrior }, Now, Lead));
    };
    // Up to the projected end the short one goes first; with one more turn possible a long one does, and the last turn has one too.
    auto const known = planned(5, false, 0.1f);
    CHECK(known.at(2).Spell == 108280);
    auto const slack = planned(6, true, 0.1f);
    CHECK(slack.size() == 5);
    CHECK(slack.at(2).Spell != 108280);
    CHECK(slack.count(4) == 0);
    CHECK(slack.count(7) == 1);
    // The first and the last left with none: the least dangerous one of the others is left out for both.
    auto const traded = planned(6, true, 0.4f);
    CHECK(traded.size() == 5);
    CHECK(traded.count(2) == 1);
    CHECK(traded.count(7) == 1);
}

TEST_CASE("Only the pull's first window is met at full health", "[botcooldownplan]")
{
    std::vector<BotCooldownPlan::UpcomingWindow> windows = { Window(2, 49000, 700.0f), Window(1, 9000, 700.0f) };
    BotCooldownPlan::ProjectWindows(windows, 1000.0f, 1000.0f, 100.0f, Now, false, 0.95f, 0.6f);
    CHECK(windows[1].Fresh);
    CHECK_FALSE(windows[0].Fresh);
}

TEST_CASE("An open window is answered by the plan's row of the same moment, whichever spell the boss took", "[botcooldownplan]")
{
    ObjectGuid const boss = Guid(1), other = Guid(2);
    auto entry = [&](uint32 startMs, BotCooldownPlan::PlanStatus status)
    {
        BotCooldownPlan::PlanEntry planned;
        planned.Row.Caster = boss;
        planned.Row.StartMs = startMs;
        planned.Status = status;
        return planned;
    };
    CHECK(BotCooldownPlan::AnsweredByPlan({ entry(89200, BotCooldownPlan::PlanStatus::Planned) }, boss, 89200, 5000));
    CHECK(BotCooldownPlan::AnsweredByPlan({ entry(89200, BotCooldownPlan::PlanStatus::Fired) }, boss, 90100, 5000));      // served: no second one
    CHECK_FALSE(BotCooldownPlan::AnsweredByPlan({ entry(89200, BotCooldownPlan::PlanStatus::Fired) }, boss, 129300, 5000));
    CHECK_FALSE(BotCooldownPlan::AnsweredByPlan({ entry(89200, BotCooldownPlan::PlanStatus::Cancelled) }, boss, 89200, 5000));
    CHECK_FALSE(BotCooldownPlan::AnsweredByPlan({}, boss, 89200, 5000));
    // Another creature's window at the same moment is not the one the row answers.
    CHECK_FALSE(BotCooldownPlan::AnsweredByPlan({ entry(89200, BotCooldownPlan::PlanStatus::Planned) }, other, 89200, 5000));
}

namespace
{
    /// The bellows without a raid cooldown or the own defensives of most members, in a pull whose bellows land at \a landMs (after the
    /// pull) and whose plan is made as the boss schedules a turn and as one lands. \a inFlight: the own defensives' plan knows the
    /// turn being cast.
    std::vector<uint32> UncoveredTurns(std::vector<uint32> const& landMs, bool inFlight)
    {
        constexpr uint32 Pull = 1000000, CastMs = 3000, FireLeadMs = 1500, SameEventMs = 5000;
        struct Raid { uint32 Spell; uint32 RecoveryMs; uint64 Holder; uint32 ReadyMs = 0; };
        std::vector<Raid> raid = { { 108280, 120000, 1 }, { 98008, 180000, 1 }, { 97462, 180000, 2 } };
        // Restoration, Arms, Feral, Outlaw: a two minute defensive each for the first two, the Feral's two, Feint every time.
        struct Own { uint32 Spell; uint32 RecoveryMs; float Share; uint32 ReadyMs = 0; };
        std::vector<std::vector<Own>> members = { { { 108271, 120000, 0.4f } }, { { 118038, 120000, 0.3f } },
            { { 61336, 180000, 0.5f }, { 22812, 60000, 0.2f } }, { { 1966, 15000, 0.4f } } };
        std::vector<uint32> land;
        for (uint32 const at : landMs)
            land.push_back(Pull + at);
        std::vector<uint32> raidAt(land.size(), 0), ownAt(land.size(), 0);
        std::map<std::size_t, uint32> rows;                 // turn -> the planned raid cooldown
        auto const fightOf = [&](std::vector<Own> const& own, uint32 now)
        {
            std::vector<BotDefensivePlan::Defensive> defensives;
            for (Own const& mine : own)
                defensives.push_back({ mine.Spell, mine.ReadyMs > now ? mine.ReadyMs - now : 0, 8000, mine.RecoveryMs, 0, mine.Share });
            std::vector<BotDefensivePlan::BurstWindow> turns;
            for (uint32 const at : land)
                if (at - CastMs > now || (inFlight && BotCooldownPlan::StillLanding(at - CastMs, at, {}, now, SameEventMs)))
                    turns.push_back({ at, at + 10000 });
            return BotDefensivePlan::PlanFight({}, defensives, now, 500, turns);
        };
        for (uint32 now = Pull; now < land.back() + 4000; now += 100)
        {
            bool replan = now == Pull;
            for (uint32 const at : land)
                replan |= now == (at - CastMs) / 100 * 100 || now == at / 100 * 100 + 200;
            if (replan)
            {
                std::vector<BotCooldownPlan::UpcomingWindow> windows;
                for (std::size_t turn = 1; turn < land.size(); ++turn)
                {
                    if (land[turn] - CastMs <= now && !rows.count(turn))
                        continue;       // being cast with no row: the plan cannot give it one
                    if (raidAt[turn] || land[turn] + BotCooldownPlan::ServeLateMs <= now)
                        continue;
                    BotCooldownPlan::UpcomingWindow window = Window(turn, 0, 2500.0f);
                    window.StartMs = land[turn];
                    window.EndMs = land[turn] + 10000;
                    window.Projected = 1100.0f;
                    window.Expected = windows.size() > 0;
                    for (std::vector<Own> const& own : members)
                        for (BotDefensivePlan::FightUse const& use : fightOf(own, now))
                            if (use.StartMs == land[turn])
                                for (Own const& mine : own)
                                    if (mine.Spell == use.Spell)
                                        window.Cover += mine.Share / float(members.size());
                    windows.push_back(window);
                }
                BotCooldownPlan::Agent shaman = Healer(1, "Shaman", 108280, 120000), warrior = Healer(2, "Warrior", 97462, 180000);
                shaman.Cooldowns.push_back(shaman.Cooldowns.front());
                warrior.Healer = false;
                auto const ready = [&](Raid const& of) { return of.ReadyMs > now ? of.ReadyMs - now : 0; };
                shaman.Cooldowns[0].ReadyInMs = ready(raid[0]);
                shaman.Cooldowns[1].Spell = 98008;
                shaman.Cooldowns[1].RecoveryMs = 180000;
                shaman.Cooldowns[1].ReadyInMs = ready(raid[1]);
                warrior.Cooldowns[0].ReadyInMs = ready(raid[2]);
                rows.clear();
                for (BotCooldownPlan::PlanRow const& row : BotCooldownPlan::PlanSequence(windows, { shaman, warrior }, now, Lead))
                    rows.emplace(std::size_t(row.WindowKey), row.Spell);
            }
            for (std::size_t turn = 0; turn < land.size(); ++turn)
            {
                if (now + FireLeadMs >= land[turn] && now < land[turn] && !ownAt[turn])
                {
                    ownAt[turn] = 1;
                    uint32 used = 0;
                    for (std::vector<Own>& own : members)
                        for (BotDefensivePlan::FightUse const& use : fightOf(own, now - 100))
                            if (use.StartMs == land[turn])
                                for (Own& mine : own)
                                    if (mine.Spell == use.Spell && mine.ReadyMs <= now)
                                    {
                                        mine.ReadyMs = now + mine.RecoveryMs;
                                        ++used;
                                    }
                    ownAt[turn] = used * 2 > members.size() ? 2 : 1;
                }
                if (auto const row = rows.find(turn); row != rows.end() && !raidAt[turn] && now + Lead >= land[turn]
                    && now < land[turn] + BotCooldownPlan::ServeLateMs)
                    for (Raid& of : raid)
                        if (of.Spell == row->second && of.ReadyMs <= now)
                        {
                            raidAt[turn] = of.Spell;
                            of.ReadyMs = now + of.RecoveryMs;
                        }
            }
        }
        std::vector<uint32> none;
        for (std::size_t turn = 1; turn < land.size(); ++turn)
            if (!raidAt[turn] && ownAt[turn] != 2)
                none.push_back(uint32(turn) + 1);
        return none;
    }
}

TEST_CASE("Replay: every bellow after the first has a raid cooldown or the members' own defensives", "[botcooldownplan]")
{
    std::vector<uint32> const recorded[] = {
        { 9000, 49100, 89200, 129300, 169400, 209500, 249600 },
        { 9000, 51400, 91500, 131600, 171700, 211800, 252100 },
        { 9000, 49100, 92500, 132600, 175900, 216000, 256100 },
        { 9000, 52900, 93000, 133100, 173200, 213400, 253500 } };
    for (std::vector<uint32> const& pull : recorded)
    {
        CHECK(UncoveredTurns(pull, true) == std::vector<uint32>{});
        CHECK(UncoveredTurns(pull, false) != std::vector<uint32>{});
    }
}

namespace
{
    /// Which raid cooldown each window of a Nalorakk pull gets: the plan is made at the pull and as each cast begins, over the casts
    /// of the next cycle and, with \a every, over the later turns until the boss dies \a killMs after the pull.
    struct NalorakkPull
    {
        uint32 KillMs = 0;
        bool Mauls = false;         // Echoing Maul has a `raid_cooldown` line
        bool Struck = true;         // a Maul counts on three of the five members, else on all
        bool Every = false;         // the script declares its cycle
        float Maul = 670000.0f;     // one hit on a marked member
        float Onslaught = 750000.0f;
        float MeanMax = 1245000.0f;
        float HealPerSec = 75000.0f;
        uint32 AuraMasteryMs = 0;   // each cooldown is ready so long after the pull
        uint32 RallyingCryMs = 0;
    };

    /// The window's landing after the pull, in seconds -> the cooldowns cast for it.
    std::map<uint32, std::vector<uint32>> DealNalorakk(NalorakkPull const& pull)
    {
        constexpr uint32 Pull = 1000000, Cycle = 65000, AuraMastery = 31821, RallyingCry = 97462;
        struct Cast { uint32 DueMs; uint32 StartMs; uint32 EndMs; bool Maul; };
        std::vector<Cast> casts;
        for (uint32 cycle = 0; cycle < 6; ++cycle)
            for (Cast const& cast : { Cast{ 5000, 9000, 10000, true }, Cast{ 13000, 20000, 24000, false }, Cast{ 30000, 34000, 35000, true }, Cast{ 38000, 45000, 49000, false } })
                if (!cast.Maul || pull.Mauls)
                    casts.push_back({ Pull + cycle * Cycle + cast.DueMs, Pull + cycle * Cycle + cast.StartMs, Pull + cycle * Cycle + cast.EndMs, cast.Maul });
        std::map<uint32, uint32> readyMs = { { AuraMastery, Pull + pull.AuraMasteryMs }, { RallyingCry, Pull + pull.RallyingCryMs } };
        std::map<uint32, std::vector<uint32>> dealt;
        std::vector<BotCooldownPlan::PlanRow> rows;
        uint32 const firstMs = casts.front().StartMs;
        for (uint32 now = Pull + 100; now < Pull + pull.KillMs; now += 100)
        {
            if (now == Pull + 100 || std::any_of(casts.begin(), casts.end(), [&](Cast const& cast) { return cast.DueMs + 100 == now; }))
            {
                // The boss loses its health evenly; its death is projected once 15 s are watched.
                uint32 const leftMs = now < Pull + 15000 ? 3 * Cycle : Pull + pull.KillMs - now;
                std::vector<BotCooldownPlan::UpcomingWindow> windows;
                for (Cast const& cast : casts)
                {
                    bool const pending = cast.DueMs > now && cast.DueMs <= now + Cycle;
                    bool const running = cast.DueMs <= now && cast.StartMs > now && (cast.StartMs >= now + Lead
                        || std::any_of(rows.begin(), rows.end(), [&](BotCooldownPlan::PlanRow const& row) { return row.WindowKey == cast.StartMs; }));
                    if (dealt.count((cast.StartMs - Pull) / 1000) || (!pending && !running && (!pull.Every || cast.DueMs <= now + Cycle)))
                        continue;
                    BotCooldownPlan::UpcomingWindow window;
                    window.Key = cast.StartMs;
                    window.Party = Raid;
                    window.Caster = Guid(500);
                    window.StartMs = cast.StartMs;
                    window.EndMs = cast.EndMs;
                    window.Weight = cast.Maul ? pull.Maul : pull.Onslaught;
                    window.Struck = cast.Maul && pull.Struck ? 0.6f : 1.0f;
                    window.DamageMs = cast.Maul ? 0 : 2000;
                    window.Expected = !pending && !running;
                    window.PastEnd = window.Expected && cast.EndMs > now + leftMs;
                    if (window.PastEnd && BotCooldownPlan::TurnChance(cast.EndMs - now, leftMs) <= 0.0f)
                        continue;
                    windows.push_back(window);
                }
                bool const met = firstMs <= now || std::none_of(windows.begin(), windows.end(), [&](BotCooldownPlan::UpcomingWindow const& window) { return window.StartMs == firstMs; });
                BotCooldownPlan::OwnGuard guard;
                guard.Cover = 0.2f;
                guard.HealPerSec = 0.1f * pull.MeanMax;
                BotCooldownPlan::ProjectWindows(windows, now < Pull + 9000 ? 0.92f * pull.MeanMax : 0.8f * pull.MeanMax, pull.MeanMax, pull.HealPerSec, now, met, 0.95f, 0.6f, guard);
                auto const ready = [&](uint32 spell) { return readyMs[spell] > now ? readyMs[spell] - now : 0; };
                BotCooldownPlan::Agent paladin = Healer(1, "Paladin", AuraMastery, 180000, ready(AuraMastery));
                BotCooldownPlan::Agent warrior = Healer(2, "Warrior", RallyingCry, 180000, ready(RallyingCry));
                warrior.Healer = false;
                warrior.Cooldowns.front().EffectMs = 10000;
                rows = BotCooldownPlan::PlanSequence(windows, { paladin, warrior }, now, Lead);
            }
            for (BotCooldownPlan::PlanRow const& row : rows)
                if (row.StartMs <= now + Lead && BotCooldownPlan::After(BotCooldownPlan::ServedUntil(row.StartMs, row.EndMs), now) && readyMs[row.Spell] <= now)
                {
                    dealt[(row.StartMs - Pull) / 1000].push_back(row.Spell);
                    readyMs[row.Spell] = now + 180000;
                }
        }
        return dealt;
    }

    uint32 MaulsServed(std::map<uint32, std::vector<uint32>> const& dealt)
    {
        return uint32(std::count_if(dealt.begin(), dealt.end(), [](auto const& window) { return window.first % 65 == 9 || window.first % 65 == 34; }));
    }
}

TEST_CASE("Replay: Nalorakk's Echoing Mauls and Overwhelming Onslaughts share a party's raid cooldowns by projected danger", "[botcooldownplan]")
{
    for (uint32 const killMs : { 175000u, 190700u, 174900u, 243000u, 300000u })
        for (float const key : { 1.0f, 1.46f })
        {
            NalorakkPull pull{ .KillMs = killMs, .Mauls = true, .Every = true };
            pull.Maul *= key;
            pull.Onslaught *= key;
            auto const dealt = DealNalorakk(pull);
            CAPTURE(killMs, key);
            // The first Onslaught meets a party a Maul has just struck. Every cooldown falls on an Onslaught.
            CHECK(dealt.count(20) == 1);
            CHECK(MaulsServed(dealt) == 0);
            CHECK(dealt.size() >= 2);
        }
}

TEST_CASE("Replay: Nalorakk's first Onslaught gets the one raid cooldown that is ready", "[botcooldownplan]")
{
    constexpr uint32 AuraMastery = 31821, RallyingCry = 97462;
    for (uint32 const killMs : { 175000u, 243000u, 300000u })
        for (float const key : { 1.0f, 1.46f })
            for (uint32 const backMs : { 30000u, 60000u, 120000u, 170000u })
            {
                NalorakkPull pull{ .KillMs = killMs, .Mauls = true, .Every = true };
                pull.Maul *= key;
                pull.Onslaught *= key;
                CAPTURE(killMs, key, backMs);
                // Spent on the way to the boss, the other one takes it: neither a Maul nor the next Onslaught.
                pull.RallyingCryMs = backMs;
                auto const aura = DealNalorakk(pull);
                REQUIRE(aura.count(20) == 1);
                CHECK(aura.at(20) == std::vector<uint32>{ AuraMastery });
                pull.RallyingCryMs = 0;
                pull.AuraMasteryMs = backMs;
                auto const cry = DealNalorakk(pull);
                REQUIRE(cry.count(20) == 1);
                CHECK(cry.at(20) == std::vector<uint32>{ RallyingCry });
                // Both spent: the first Onslaught is left to the members' own defensives, the barrier and the healer; back in time for
                // another cycle, both meet a later window.
                pull.RallyingCryMs = backMs;
                auto const none = DealNalorakk(pull);
                CHECK(none.count(20) == 0);
                if (backMs <= 60000)
                    CHECK(none.size() >= 2);
            }
}

TEST_CASE("A window that strikes three of five members lowers the party's mean health by their share", "[botcooldownplan]")
{
    std::vector<BotCooldownPlan::UpcomingWindow> windows = { Window(1, 4000, 500.0f), Window(2, 15000, 500.0f) };
    windows[0].Struck = 0.6f;
    BotCooldownPlan::ProjectWindows(windows, 1000.0f, 1000.0f, 0.0f, Now, true, 0.95f, 0.6f);
    CHECK(windows[0].Projected == 1000.0f);
    CHECK(windows[1].Projected == 700.0f);
}

TEST_CASE("A cooldown against magic alone is not ordered into physical damage", "[botcooldownplan]")
{
    BotOrder::Board board;
    BotCooldownPlan::State state;
    BotCooldownPlan::Lane lane(board, state);
    BotCooldownPlan::Agent knight = Healer(1, "Knight", 51052, 240000);
    knight.Healer = false;
    knight.Cooldowns.front().Deadly = true;
    knight.Cooldowns.front().MagicOnly = true;
    BotCooldownPlan::Window window;
    window.Key = 1;
    window.Party = Raid;
    window.Kind = BotCooldownPlan::WindowKind::GroupDeadly;
    window.StartMs = Now;
    window.EndMs = Now + 3000;
    auto const ordered = [&](float magicShare, bool magicOnly)
    {
        window.MagicShare = magicShare;
        knight.Cooldowns.front().MagicOnly = magicOnly;
        BotCooldownPlan::Snapshot const snapshot{ Now, { Raid }, { knight }, { window } };
        std::vector<std::pair<ObjectGuid, uint64>> none;
        std::vector<BotCooldownPlan::Order> const orders = BotCooldownPlan::PlanCooldowns(snapshot, lane, BotCooldownPlan::Config{}, none);
        CHECK(orders.empty() == !none.empty());
        lane.Commit(snapshot, {}, none);
        return !orders.empty();
    };
    CHECK_FALSE(ordered(0.0f, true));
    CHECK(lane.OpenOnlyPhysical(Raid));
    CHECK(ordered(0.7f, true));
    CHECK_FALSE(lane.OpenOnlyPhysical(Raid));
    CHECK(ordered(0.0f, false));
}

TEST_CASE("Raid damage windows within a tenth of each other, counted from the worst, take the earliest", "[botcooldownplan]")
{
    // One cooldown for three windows: 795,000 and 871,000 of damage, met by a party projected at 1,212,000 to 1,216,000.
    constexpr float Hit = 795000.0f;
    std::vector<BotCooldownPlan::UpcomingWindow> windows = { Window(1, 11000, Hit), Window(2, 36000, Hit), Window(3, 76000, Hit) };
    windows[2].Expected = true;
    windows[2].Projected = Hit + 900000.0f;
    BotCooldownPlan::Agent const paladin = Healer(1, "Paladin", Tranquility, 180000);
    // What the worse window leaves moves over every border of a tenth of the fullest health; the pair stays 60,000 apart.
    for (float left = 100000.0f; left < 500000.0f; left += 10000.0f)
    {
        CAPTURE(left);
        windows[0].Projected = Hit + left + 60000.0f;
        windows[1].Projected = Hit + left;
        std::map<uint64, BotCooldownPlan::PlanRow> const rows = ByWindow(BotCooldownPlan::PlanSequence(windows, { paladin }, Now, Lead));
        CHECK(rows.count(1) == 1);
        CHECK(rows.count(2) == 0);
    }
    // One clearly worse still goes first.
    windows[0].Projected = Hit + 500000.0f;
    windows[1].Projected = Hit + 200000.0f;
    CHECK(ByWindow(BotCooldownPlan::PlanSequence(windows, { paladin }, Now, Lead)).count(2) == 1);
}

TEST_CASE("Among raid damage windows as dangerous as each other a hit on every member goes before one on a part of them", "[botcooldownplan]")
{
    // An Onslaught, a Maul on three of five and the next Onslaught, as a party with one cooldown ready met them.
    std::vector<BotCooldownPlan::UpcomingWindow> windows = { Window(1, 15000, 795000.0f), Window(2, 29000, 871000.0f), Window(3, 40000, 795000.0f), Window(4, 80000, 795000.0f) };
    windows[0].Projected = 1216000.0f;
    windows[1].Projected = 1216000.0f;
    windows[1].Struck = 0.6f;
    windows[2].Projected = 1212000.0f;
    windows[3].Projected = 1245000.0f;
    windows[3].Expected = true;
    BotCooldownPlan::Agent const paladin = Healer(1, "Paladin", Tranquility, 180000);
    auto const served = [&](std::vector<BotCooldownPlan::UpcomingWindow> const& ahead)
    {
        std::map<uint64, BotCooldownPlan::PlanRow> const rows = ByWindow(BotCooldownPlan::PlanSequence(ahead, { paladin }, Now, Lead));
        CHECK(rows.size() == 1);
        return rows.empty() ? uint64(0) : rows.begin()->first;
    };
    CHECK(served(windows) == 1);
    // Of the two hits on every member the earlier goes first, a tenth of it taken by the members' own defensives too.
    windows[0].Cover = 0.1f;
    CHECK(served({ windows[0], windows[2], windows[3] }) == 1);
    // Clearly deadlier, the hit on three goes first.
    windows[1].Weight = 1150000.0f;
    CHECK(ByWindow(BotCooldownPlan::PlanSequence(windows, { paladin }, Now, Lead)).count(2) == 1);
}

TEST_CASE("A raid cooldown that comes back after a window's end is not planned into it", "[botcooldownplan]")
{
    BotCooldownPlan::UpcomingWindow window = Window(1, 10000);
    window.EndMs = window.StartMs + 1000;
    CHECK(BotCooldownPlan::ServedUntil(window.StartMs, window.EndMs) == window.EndMs);
    CHECK(BotCooldownPlan::ServedUntil(window.StartMs, window.StartMs + 8000) == window.StartMs + BotCooldownPlan::ServeLateMs);
    // Its order would be closed at the window's end; the next window takes the cooldown.
    std::vector<BotCooldownPlan::UpcomingWindow> const windows = { window, Window(2, 22000) };
    std::map<uint64, BotCooldownPlan::PlanRow> const late = ByWindow(BotCooldownPlan::PlanSequence(windows, { Healer(1, "Warrior", Revival, 180000, 12000) }, Now, Lead));
    CHECK(late.count(1) == 0);
    CHECK(late.count(2) == 1);
    CHECK(ByWindow(BotCooldownPlan::PlanSequence({ window }, { Healer(1, "Warrior", Revival, 180000, 10500) }, Now, Lead)).count(1) == 1);
}

TEST_CASE("A window whose cast is in progress stays in the plan until its damage is too near", "[botcooldownplan]")
{
    constexpr uint32 SameEvent = 5000;
    std::vector<BotCooldownPlan::DueWindow> running;
    BotCooldownPlan::DueWindow const cast{ Window(1, 7000), Now };
    BotCooldownPlan::DueWindow const later{ Window(2, 30000), Now + 23000 };
    // Pending: the boss event lists it.
    BotCooldownPlan::KeepRunning(running, {}, { cast, later }, Now - 100, Lead, SameEvent);
    CHECK(running.empty());
    // The cast began: the event is gone, or is its next turn.
    BotCooldownPlan::DueWindow const next{ Window(1, 72000), Now + 65000 };
    BotCooldownPlan::KeepRunning(running, { cast, later }, { later, next }, Now + 100, Lead, SameEvent);
    REQUIRE(running.size() == 1);
    CHECK(running.front().Window.StartMs == cast.Window.StartMs);
    BotCooldownPlan::KeepRunning(running, { later, next }, { later, next }, Now + 4000, Lead, SameEvent);
    CHECK(running.size() == 1);
    BotCooldownPlan::KeepRunning(running, { later, next }, { later, next }, Now + 5100, Lead, SameEvent);
    CHECK(running.empty());
    // An event the boss drops before it is due (a phase change) is no cast.
    BotCooldownPlan::KeepRunning(running, { later }, {}, Now + 1000, Lead, SameEvent);
    CHECK(running.empty());
    // A cast put off is pending again.
    BotCooldownPlan::KeepRunning(running, { cast }, {}, Now + 100, Lead, SameEvent);
    REQUIRE(running.size() == 1);
    BotCooldownPlan::DueWindow const putOff{ Window(1, 9000), Now + 2000 };
    BotCooldownPlan::KeepRunning(running, {}, { putOff }, Now + 200, Lead, SameEvent);
    CHECK(running.empty());
}

TEST_CASE("A raid damage window of physical hits beside a deadly physical one leaves no reason for a cooldown against magic", "[botcooldownplan]")
{
    BotOrder::Board board;
    BotCooldownPlan::State state;
    BotCooldownPlan::Lane lane(board, state);
    BotCooldownPlan::Window deadly;
    deadly.Key = 1;
    deadly.Party = Raid;
    deadly.Kind = BotCooldownPlan::WindowKind::GroupDeadly;
    deadly.StartMs = Now;
    deadly.EndMs = Now + 3000;
    deadly.MagicShare = 0.0f;
    BotCooldownPlan::Window raid = deadly;
    raid.Key = 2;
    raid.Kind = BotCooldownPlan::WindowKind::RaidCooldown;
    for (float const share : { 0.0f, 1.0f })
    {
        raid.MagicShare = share;
        lane.Commit(BotCooldownPlan::Snapshot{ Now, { Raid }, {}, { deadly, raid } }, {}, {});
        CHECK(lane.OpenOnlyPhysical(Raid) == (share == 0.0f));
    }
}

TEST_CASE("The cast that opens a boss event is the one its script declares, of several at the same site", "[botcooldownplan]")
{
    constexpr uint32 Ravenous = 1234681, Hearty = 1235125;
    std::vector<BotCooldownPlan::EventCast> const bellow = { { Ravenous, 0 }, { Hearty, 0 } };
    CHECK(BotCooldownPlan::OpeningCast(bellow, 0) == 0u);
    CHECK(BotCooldownPlan::OpeningCast(bellow, Ravenous) == 0u);
    CHECK(BotCooldownPlan::OpeningCast(bellow, Hearty) == 1u);
    // A declared spell of a later site, or a follow-up hit, does not open the event.
    CHECK(BotCooldownPlan::OpeningCast({ { 1, 0, false }, { 2, 2 }, { 3, 1 } }, 2) == 2u);
    CHECK(!BotCooldownPlan::OpeningCast({ { 1, 0, false } }, 1));
}

TEST_CASE("A projection that no longer holds gets no group cooldown order", "[botcooldownplan]")
{
    auto const orders = [](uint32 leftMs, bool strike)
    {
        BotCooldownPlan::Snapshot snapshot;
        snapshot.NowMs = Now;
        BotCooldownPlan::Window deadly;
        deadly.Key = 1;
        deadly.Party = Raid;
        deadly.Kind = BotCooldownPlan::WindowKind::GroupDeadly;
        deadly.StartMs = Now - 1800;
        deadly.EndMs = Now + leftMs;
        deadly.Strike = strike;
        snapshot.Windows = { deadly };
        snapshot.Agents = { Healer(1, "A", Tranquility, 180000) };
        snapshot.Agents[0].Cooldowns[0].Deadly = true;
        BotOrder::Board board;
        BotCooldownPlan::State state;
        BotCooldownPlan::Lane const lane(board, state);
        std::vector<std::pair<ObjectGuid, uint64>> none;
        return BotCooldownPlan::PlanCooldowns(snapshot, lane, {}, none).size();
    };
    CHECK(orders(1500, false) == 1);
    CHECK(orders(800, false) == 0);
    CHECK(orders(800, true) == 1);
}

TEST_CASE("Sequence plan: a window most members have nothing in keeps its cooldown from two the members answer themselves", "[botcooldownplan]")
{
    using namespace BotCooldownPlan;
    // Seven windows 40.1 s apart, one cooldown back after three minutes. The members answer all but the sixth themselves.
    auto const servedOf = [](float sixth, uint32 readyInMs = 0)
    {
        std::vector<UpcomingWindow> windows;
        for (uint32 turn = 1; turn < 8; ++turn)
        {
            UpcomingWindow window;
            window.Key = turn;
            window.Party = Guid(900);
            window.StartMs = 100000 + turn * 40100;
            window.EndMs = window.StartMs + 10000;
            window.Weight = 2290000.0f;
            window.Projected = 1140000.0f;
            window.Cover = turn == 6 ? sixth : 0.5f;
            window.Expected = turn > 1;
            windows.push_back(window);
        }
        Agent agent;
        agent.Bot = Guid(1);
        agent.Name = "warrior";
        agent.Party = Guid(900);
        agent.Cooldowns.push_back({ 97462, readyInMs, 180000, 10000, true, true });
        std::set<uint64> served;
        for (PlanRow const& row : PlanSequence(windows, { agent }, 100000, 2000))
            served.insert(row.WindowKey);
        return served;
    };
    CHECK(servedOf(0.125f) == std::set<uint64>{ 1, 6 });
    // with every window answered alike: the earliest, and again when it is back
    CHECK(servedOf(0.5f) == std::set<uint64>{ 1, 6 });
    // back only for the second window: that one and the seventh would be two, the sixth alone is worth more
    CHECK(servedOf(0.125f, 70000) == std::set<uint64>{ 6 });
    CHECK(servedOf(0.5f, 70000) == std::set<uint64>{ 2, 7 });
}

TEST_CASE("Group cooldown: the controller's order is cast although a forced pull lies ahead", "[botcooldownplan]")
{
    using BotCooldownPlan::KeptForForced;
    // The forced pull is a minute away, the cooldown recovers in three.
    CHECK(KeptForForced(63000, 180000, false, false));
    CHECK_FALSE(KeptForForced(63000, 180000, false, true));
    CHECK_FALSE(KeptForForced(63000, 180000, true, false));
    // It is back by then.
    CHECK_FALSE(KeptForForced(190000, 180000, false, false));
}
