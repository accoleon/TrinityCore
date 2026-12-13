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

TEST_CASE("Sequence plan: other parties, non-healers and cooldowns without a raid row are left out", "[botcooldownplan]")
{
    BotCooldownPlan::Agent other = Healer(1, "Elsewhere", Tranquility, 180000);
    other.Party = Guid(901);
    BotCooldownPlan::Agent dps = Healer(2, "Warrior", 97462, 180000);
    dps.Healer = false;
    BotCooldownPlan::Agent deadlyOnly = Healer(3, "Shaman", 98008, 180000);
    deadlyOnly.Cooldowns[0].Raid = false;
    deadlyOnly.Cooldowns[0].Deadly = true;
    CHECK(BotCooldownPlan::PlanSequence({ Window(1, 10000) }, { other, dps, deadlyOnly }, Now, Lead).empty());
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
