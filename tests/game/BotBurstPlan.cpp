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

#include "BotBurstPlan.h"
#include <algorithm>

using namespace BotBurstPlan;

namespace
{
    constexpr Config CONFIG;
    constexpr uint32 ROGUE = 261;
    constexpr uint32 BLADES = 121471;
    constexpr uint32 BOSS = 241812;

    Plan Example()
    {
        Plan plan;
        plan.Windows.push_back({ 1, Anchor::Stand, 4, 0, { { ROGUE, 1, Action::Spell, BLADES, 2000 }, { ROGUE, 2, Action::DamagePotion, 0, 3000 } } });
        plan.Windows.push_back({ 2, Anchor::Stand, 7, 0, { { ROGUE, 1, Action::Spell, BLADES, 3000 } } });
        plan.Windows.push_back({ 3, Anchor::Boss, BOSS, 0, { { ROGUE, 1, Action::Spell, BLADES, 2000 } } });
        plan.Windows.push_back({ 4, Anchor::Boss, BOSS, 92000, { { ROGUE, 1, Action::Spell, BLADES, 3000 } } });
        plan.Windows.push_back({ 5, Anchor::Stand, 14, 0, { { ROGUE, 1, Action::Spell, BLADES, 0 } } });
        return plan;
    }

    Facts Fight(uint32 nowMs)
    {
        Facts facts;
        facts.NowMs = nowMs;
        facts.Fighting = true;
        return facts;
    }

    bool Is(std::vector<Change> const& changes, std::size_t at, std::size_t window, Event what)
    {
        return at < changes.size() && changes[at].Window == window && changes[at].What == what;
    }
}

TEST_CASE("BotBurstPlan: a window opens with its anchor's stand", "[BotBurstPlan]")
{
    Plan const plan = Example();
    std::vector<Progress> progress;
    REQUIRE(Advance(plan, progress, Fight(1000), CONFIG).empty());

    Facts facts = Fight(5000);
    facts.Stands[4] = 4500;
    std::vector<Change> const changes = Advance(plan, progress, facts, CONFIG);
    REQUIRE(changes.size() == 1);
    REQUIRE(Is(changes, 0, 0, Event::Opened));
    REQUIRE(progress[0].StartMs == 4500);
    REQUIRE(Advance(plan, progress, facts, CONFIG).empty());
}

TEST_CASE("BotBurstPlan: a later anchor passes the windows before it", "[BotBurstPlan]")
{
    Plan const plan = Example();
    std::vector<Progress> progress;
    Facts facts = Fight(5000);
    facts.Stands[7] = 5000;
    std::vector<Change> const changes = Advance(plan, progress, facts, CONFIG);
    REQUIRE(changes.size() == 2);
    REQUIRE(Is(changes, 0, 0, Event::Passed));
    REQUIRE(Is(changes, 1, 1, Event::Opened));
}

TEST_CASE("BotBurstPlan: a boss's windows run from his first blow and end with him", "[BotBurstPlan]")
{
    Plan const plan = Example();
    std::vector<Progress> progress;
    Facts facts = Fight(10000);
    facts.Bosses[BOSS] = 10000;
    std::vector<Change> changes = Advance(plan, progress, facts, CONFIG);
    REQUIRE(Is(changes, changes.size() - 1, 2, Event::Opened));
    REQUIRE(progress[3].At == Phase::Anchored);

    facts.NowMs = 101999;
    REQUIRE(Advance(plan, progress, facts, CONFIG).empty());

    SECTION("he lives")
    {
        facts.NowMs = 102000;
        changes = Advance(plan, progress, facts, CONFIG);
        REQUIRE(changes.size() == 1);
        REQUIRE(Is(changes, 0, 3, Event::Opened));
        REQUIRE(progress[3].StartMs == 102000);
    }
    SECTION("he dies before it")
    {
        facts.Killed.insert(BOSS);
        facts.NowMs = 102000;
        changes = Advance(plan, progress, facts, CONFIG);
        REQUIRE(changes.size() == 2);
        REQUIRE(Is(changes, 0, 2, Event::BossDead));
        REQUIRE(Is(changes, 1, 3, Event::BossDead));
        REQUIRE(progress[4].At == Phase::Ahead);
    }
}

TEST_CASE("BotBurstPlan: a wipe gives the window back", "[BotBurstPlan]")
{
    Plan const plan = Example();
    std::vector<Progress> progress;
    Facts facts = Fight(5000);

    SECTION("a stand's opens at the next stand, whichever that is")
    {
        facts.Stands[4] = 5000;
        Advance(plan, progress, facts, CONFIG);
        Facts wipe = Fight(9000);
        wipe.Wiped = true;
        std::vector<Change> changes = Advance(plan, progress, wipe, CONFIG);
        REQUIRE(changes.size() == 1);
        REQUIRE(Is(changes, 0, 0, Event::Again));

        Facts next = Fight(60000);
        next.Stands[5] = 60000;
        changes = Advance(plan, progress, next, CONFIG);
        REQUIRE(changes.size() == 1);
        REQUIRE(Is(changes, 0, 0, Event::Opened));
        REQUIRE(progress[0].Openings == 2);
    }
    SECTION("a boss's open with his next first blow")
    {
        facts.Bosses[BOSS] = 5000;
        Advance(plan, progress, facts, CONFIG);
        Facts wipe = Fight(9000);
        wipe.Wiped = true;
        Advance(plan, progress, wipe, CONFIG);
        REQUIRE(progress[2].At == Phase::Ahead);
        REQUIRE(progress[3].At == Phase::Ahead);

        facts.NowMs = 80000;
        facts.Bosses[BOSS] = 80000;
        std::vector<Change> const changes = Advance(plan, progress, facts, CONFIG);
        REQUIRE(Is(changes, changes.size() - 1, 2, Event::Opened));
        REQUIRE(progress[3].AnchoredMs == 80000);
    }
}

TEST_CASE("BotBurstPlan: an open window ends with its fight", "[BotBurstPlan]")
{
    Plan const plan = Example();
    std::vector<Progress> progress;
    Facts facts = Fight(5000);
    facts.Stands[4] = 5000;
    Advance(plan, progress, facts, CONFIG);
    facts = Fight(30000);
    facts.Fighting = false;
    std::vector<Change> const changes = Advance(plan, progress, facts, CONFIG);
    REQUIRE(changes.size() == 1);
    REQUIRE(Is(changes, 0, 0, Event::FightOver));
}

TEST_CASE("BotBurstPlan: a cooldown is kept only when it would not be back", "[BotBurstPlan]")
{
    Step const step{ ROGUE, 1, Action::Spell, BLADES, 3000 };
    Cooldown blades{ 90.0, 1, 1, 0.0 };
    REQUIRE(Keeps(step, 60.0, blades, CONFIG));
    REQUIRE(Keeps(step, 82.0, blades, CONFIG));
    REQUIRE_FALSE(Keeps(step, 83.0, blades, CONFIG));       // back within the tries of its step

    // Two uses: the second one serves the window. The last one does when the charge on its way is back.
    REQUIRE_FALSE(Keeps(step, 5.0, { 40.0, 2, 2, 0.0 }, CONFIG));
    REQUIRE(Keeps(step, 5.0, { 40.0, 2, 1, 20.0 }, CONFIG));
    REQUIRE_FALSE(Keeps(step, 18.0, { 40.0, 2, 1, 20.0 }, CONFIG));
}

TEST_CASE("BotBurstPlan: the time to a window", "[BotBurstPlan]")
{
    Plan const plan = Example();
    Progress progress;
    REQUIRE(StartsInSec(plan.Windows[0], progress, -1.0, 0) == 0.0);
    REQUIRE(StartsInSec(plan.Windows[3], progress, 100.0, 0) == Catch::Approx(192.0));
    progress.At = Phase::Anchored;
    progress.AnchoredMs = 10000;
    REQUIRE(StartsInSec(plan.Windows[3], progress, -1.0, 50000) == Catch::Approx(52.0));
}

TEST_CASE("BotBurstPlan: a pack is gathered with its creatures at the tank, alive and most of them left", "[BotBurstPlan]")
{
    // 18 creatures, 13 in the fight, 4 of them at the tank.
    REQUIRE(Gathers({ true, 4, 13, 5, 18, 1.0 }, CONFIG) == PackIs::Away);
    // All that fight are at the tank and a part is still to be drawn.
    REQUIRE(Gathers({ true, 13, 13, 5, 18, 1.0 }, CONFIG) == PackIs::Away);
    // The last four walk up.
    REQUIRE(Gathers({ true, 14, 18, 0, 18, 1.0, 0, 4 }, CONFIG) == PackIs::Away);
    REQUIRE(Gathers({ true, 15, 18, 0, 18, 0.95 }, CONFIG) == PackIs::Gathered);
    // The tank walks on with them.
    REQUIRE(Gathers({ false, 18, 18, 0, 18, 1.0 }, CONFIG) == PackIs::Away);
    // The rest is dead, or what is left has little health.
    REQUIRE(Gathers({ true, 1, 1, 0, 18, 1.0 }, CONFIG) == PackIs::Few);
    REQUIRE(Gathers({ true, 9, 9, 0, 18, 0.45 }, CONFIG) == PackIs::Gathered);
    REQUIRE(Gathers({ true, 15, 18, 0, 18, 0.44 }, CONFIG) == PackIs::Worn);
    REQUIRE(Gathers({ true, 0, 0, 0, 0, 0.0 }, CONFIG) == PackIs::Away);
}

TEST_CASE("BotBurstPlan: a boss at the tank is worth the burst though the pack before it was larger", "[BotBurstPlan]")
{
    // The fight went on from a pack of ten to the boss without a pause.
    REQUIRE(Gathers({ true, 1, 1, 0, 10, 0.98, 87000, 0, false }, CONFIG) == PackIs::Few);
    REQUIRE(Gathers({ true, 1, 1, 0, 10, 0.98, 87000, 0, true }, CONFIG) == PackIs::Gathered);
    // It still has to be at the tank with most of what fights, and to have health left.
    REQUIRE(Gathers({ true, 1, 6, 0, 10, 0.98, 87000, 0, true }, CONFIG) == PackIs::Away);
    REQUIRE(Gathers({ true, 1, 1, 0, 10, 0.2, 87000, 0, true }, CONFIG) == PackIs::Worn);
}

TEST_CASE("BotBurstPlan: the burst waits for the creatures that are about to arrive, not for the ones far off", "[BotBurstPlan]")
{
    // Six of eight are at the tank. Two walk up and are there in a moment.
    REQUIRE(Gathers({ true, 6, 8, 0, 8, 0.95, 60000, 2 }, CONFIG) == PackIs::Away);
    // One of them is far off, or stands and casts: six of seven come to be there.
    REQUIRE(Gathers({ true, 6, 8, 0, 8, 0.95, 0, 1 }, CONFIG) == PackIs::Gathered);
    REQUIRE(Gathers({ true, 6, 8, 0, 8, 0.95, 0, 0 }, CONFIG) == PackIs::Gathered);
    // Five of eight are not worth it, however long the stand lasts.
    REQUIRE(Gathers({ true, 5, 8, 0, 8, 0.95, 60000, 0 }, CONFIG) == PackIs::Away);
    // A part of the gather is still to be drawn: the tank is not done.
    REQUIRE(Gathers({ true, 6, 6, 2, 8, 0.95, 60000, 0 }, CONFIG) == PackIs::Away);
    REQUIRE(Gathers({ false, 6, 8, 0, 8, 0.95, 60000, 0 }, CONFIG) == PackIs::Away);

    float const seconds = float(CONFIG.PackSoonMs) / 1000.0f;
    REQUIRE(ComesSoon(8.0f + 6.0f * seconds, 6.0f, 8.0f, CONFIG));
    REQUIRE_FALSE(ComesSoon(8.5f + 6.0f * seconds, 6.0f, 8.0f, CONFIG));
    REQUIRE_FALSE(ComesSoon(8.0f + 6.0f * seconds, 3.0f, 8.0f, CONFIG));    // slowed
    REQUIRE_FALSE(ComesSoon(10.0f, 0.0f, 8.0f, CONFIG));
}

TEST_CASE("BotBurstPlan: the raid haste is tried longer than a member's own cooldown", "[BotBurstPlan]")
{
    REQUIRE(DeadlineOf(Action::Spell, 1000, 0, CONFIG) == 1000 + CONFIG.TryMs);
    REQUIRE(DeadlineOf(Action::Spell, 1000, 20000, CONFIG) == 20000 + CONFIG.AfterMs);
    REQUIRE(DeadlineOf(Action::RaidHaste, 1000, 0, CONFIG) == 1000 + CONFIG.HasteTryMs);
    REQUIRE(DeadlineOf(Action::RaidHaste, 1000, 90000, CONFIG) == 1000 + CONFIG.HasteTryMs);
}

TEST_CASE("BotBurstPlan: a stand's window opens once with the pack gathered", "[BotBurstPlan]")
{
    Plan const plan = Example();
    std::vector<Progress> progress;
    Facts facts = Fight(5000);
    facts.WaitsForPack = true;
    facts.Stands[4] = 5000;
    std::vector<Change> changes = Advance(plan, progress, facts, CONFIG);
    REQUIRE(changes.size() == 1);
    REQUIRE(Is(changes, 0, 0, Event::Stood));
    REQUIRE(progress[0].At == Phase::Anchored);
    REQUIRE(PackFirst(plan.Windows[0], progress[0], 5000, CONFIG));
    REQUIRE_FALSE(PackFirst(plan.Windows[0], progress[0], 5000 + CONFIG.ComeMs, CONFIG));

    SECTION("a part of the gather is still drawn")
    {
        facts.NowMs = 90000;
        REQUIRE(Advance(plan, progress, facts, CONFIG).empty());
        REQUIRE(progress[0].Openings == 0);
    }
    SECTION("the pack is complete: the steps count from that moment")
    {
        facts.NowMs = 14000;
        facts.Gathered = true;
        changes = Advance(plan, progress, facts, CONFIG);
        REQUIRE(changes.size() == 1);
        REQUIRE(Is(changes, 0, 0, Event::Opened));
        REQUIRE(progress[0].StartMs == 14000);
        REQUIRE(PackFirst(plan.Windows[0], progress[0], 14000, CONFIG));
        REQUIRE_FALSE(PackFirst(plan.Windows[0], progress[0], 14000 + 3000 + CONFIG.TryMs, CONFIG));
        facts.Gathered = false;
        facts.NowMs = 15000;
        REQUIRE(Advance(plan, progress, facts, CONFIG).empty());
        facts.Gathered = true;
        REQUIRE(Advance(plan, progress, facts, CONFIG).empty());
        REQUIRE(progress[0].Openings == 1);
    }
    SECTION("the pack never completes: the window is ahead again after the fight")
    {
        Facts over = facts;
        over.NowMs = 60000;
        over.Fighting = false;
        over.Stands.clear();
        changes = Advance(plan, progress, over, CONFIG);
        REQUIRE(changes.size() == 1);
        REQUIRE(Is(changes, 0, 0, Event::NotGathered));
        REQUIRE(progress[0].At == Phase::Ahead);

        // The second stand of the same gather.
        facts.NowMs = 80000;
        facts.Stands[4] = 80000;
        facts.Gathered = true;
        changes = Advance(plan, progress, facts, CONFIG);
        REQUIRE(changes.size() == 2);
        REQUIRE(Is(changes, 0, 0, Event::Stood));
        REQUIRE(Is(changes, 1, 0, Event::Opened));
        REQUIRE(progress[0].StartMs == 80000);
        REQUIRE(progress[0].Openings == 1);
    }
    SECTION("the tank stands a second time in one fight")
    {
        facts.NowMs = 40000;
        facts.Gathered = true;
        changes = Advance(plan, progress, facts, CONFIG);
        REQUIRE(changes.size() == 1);
        REQUIRE(Is(changes, 0, 0, Event::Opened));
        REQUIRE(progress[0].StartMs == 40000);
    }
    SECTION("the next gather stands before that: its window takes the burst")
    {
        facts.NowMs = 50000;
        facts.Stands[7] = 50000;
        facts.Gathered = true;
        changes = Advance(plan, progress, facts, CONFIG);
        REQUIRE(Is(changes, 0, 0, Event::Passed));
        REQUIRE(Is(changes, 1, 1, Event::Stood));
        REQUIRE(Is(changes, 2, 1, Event::Opened));
        REQUIRE(changes.size() == 3);
    }
}

TEST_CASE("BotBurstPlan: windows of one stand keep their distance from the gathered pack", "[BotBurstPlan]")
{
    Plan plan;
    plan.Windows.push_back({ 1, Anchor::Stand, 5, 0, { { ROGUE, 1, Action::Spell, BLADES, 0 } } });
    plan.Windows.push_back({ 2, Anchor::Stand, 5, 17000, { { ROGUE, 1, Action::Spell, 185313, 0 } } });
    plan.Windows.push_back({ 3, Anchor::Boss, BOSS, 0, { { ROGUE, 1, Action::Spell, BLADES, 0 } } });
    std::vector<Progress> progress;
    Facts facts = Fight(1000);
    facts.WaitsForPack = true;
    facts.Stands[5] = 1000;
    REQUIRE(Advance(plan, progress, facts, CONFIG).size() == 1);
    facts.NowMs = 9000;
    facts.Gathered = true;
    REQUIRE(Is(Advance(plan, progress, facts, CONFIG), 0, 0, Event::Opened));
    facts.NowMs = 25999;
    std::vector<Change> changes = Advance(plan, progress, facts, CONFIG);
    REQUIRE(changes.size() == 1);
    REQUIRE(Is(changes, 0, 1, Event::Stood));
    facts.NowMs = 26000;
    changes = Advance(plan, progress, facts, CONFIG);
    REQUIRE(changes.size() == 1);
    REQUIRE(Is(changes, 0, 1, Event::Opened));

    // A boss's window asks for no pack.
    facts.NowMs = 60000;
    facts.Gathered = false;
    facts.Bosses[BOSS] = 60000;
    REQUIRE(Is(Advance(plan, progress, facts, CONFIG), 0, 2, Event::Opened));
}

TEST_CASE("BotBurstPlan: the opening of a boss waits for the creatures carried to him", "[BotBurstPlan]")
{
    Plan plan;
    plan.Windows.push_back({ 1, Anchor::Boss, BOSS, 0, { { ROGUE, 1, Action::Spell, BLADES, 1300 }, { ROGUE, 2, Action::Spell, 185313, 2300 } } });
    plan.Windows.push_back({ 2, Anchor::Boss, BOSS, 20000, { { ROGUE, 1, Action::Spell, BLADES, 200 } } });
    SetLeads(plan, [](Step const&) { return true; }, CONFIG);
    REQUIRE(plan.Windows[0].LeadMs == 1300);
    REQUIRE(plan.Windows[1].LeadMs == 0);

    Facts facts = Fight(10000);
    facts.WaitsForPack = true;
    facts.Bosses[BOSS] = 10000;

    // The pack is with him: the logged times.
    std::vector<Progress> progress;
    std::vector<Change> changes = Advance(plan, progress, facts, CONFIG);
    REQUIRE(Is(changes, 0, 0, Event::Opened));
    REQUIRE(changes[0].StartMs == 10000);

    // It comes six seconds later: the first step goes out then, the next at its distance to it.
    progress.clear();
    facts.BossPackAway = true;
    REQUIRE(Advance(plan, progress, facts, CONFIG).empty());
    REQUIRE(StartsInSec(plan.Windows[0], progress[0], -1.0, 10000) == 0.0);
    facts.NowMs = 16000;
    facts.BossPackAway = false;
    changes = Advance(plan, progress, facts, CONFIG);
    REQUIRE(Is(changes, 0, 0, Event::Opened));
    REQUIRE(changes[0].StartMs == 14700);

    // An opening the log begins two seconds after the first blow waits too, and its first step goes out with the pack.
    Plan late;
    late.Windows.push_back({ 1, Anchor::Boss, BOSS, 2000, { { ROGUE, 1, Action::Spell, BLADES, 300 }, { ROGUE, 2, Action::Spell, 185313, 1300 } } });
    SetLeads(late, [](Step const&) { return true; }, CONFIG);
    REQUIRE(late.Windows[0].LeadMs == 2300);
    std::vector<Progress> begun;
    facts.NowMs = 12000;
    facts.BossPackAway = true;
    REQUIRE(Advance(late, begun, facts, CONFIG).empty());
    facts.NowMs = 17000;
    facts.BossPackAway = false;
    changes = Advance(late, begun, facts, CONFIG);
    REQUIRE(Is(changes, 0, 0, Event::Opened));
    REQUIRE(changes[0].StartMs == 16700);

    // It never comes: the window opens all the same.
    progress.clear();
    facts.NowMs = 10000;
    facts.BossPackAway = true;
    REQUIRE(Advance(plan, progress, facts, CONFIG).empty());
    facts.NowMs = 10000 + CONFIG.BossPackMs;
    REQUIRE(Is(Advance(plan, progress, facts, CONFIG), 0, 0, Event::Opened));
}

TEST_CASE("BotBurstPlan: the creatures carried to a boss are away until most of them are at the tank", "[BotBurstPlan]")
{
    Pack pack;
    pack.Stands = true;
    pack.Fighting = 6;
    pack.Bosses = 1;
    pack.At = 1;
    pack.Most = 6;
    pack.Health = 0.9;
    pack.Boss = true;
    REQUIRE(BossPackAway(pack, CONFIG));
    pack.At = 5;
    REQUIRE_FALSE(BossPackAway(pack, CONFIG));
    // A worn pack is there too, a boss alone waits for nobody, and a pack without a boss is a stand's.
    pack.Health = 0.2;
    REQUIRE_FALSE(BossPackAway(pack, CONFIG));
    pack.Fighting = 1;
    pack.At = 0;
    REQUIRE_FALSE(BossPackAway(pack, CONFIG));
    pack.Fighting = 6;
    pack.Bosses = 0;
    REQUIRE_FALSE(BossPackAway(pack, CONFIG));
}

TEST_CASE("BotBurstPlan: a boss a pack is carried to is as near as the way to him", "[BotBurstPlan]")
{
    REQUIRE(BossInSec(74.0, 6.0) == 6.0);
    REQUIRE(BossInSec(74.0, -1.0) == 74.0);
    REQUIRE(BossInSec(-1.0, 6.0) == 6.0);
    REQUIRE(BossInSec(-1.0, -1.0) < 0.0);
}

TEST_CASE("BotBurstPlan: the steps count from the gathered pack without the time the logged one gathered", "[BotBurstPlan]")
{
    constexpr uint32 TANK = 250;
    auto const waits = [](Step const& step) { return step.Spec != TANK; };
    Plan plan;
    plan.Windows.push_back({ 1, Anchor::Stand, 5, 4000, { { TANK, 1, Action::Spell, 49028, 0 }, { ROGUE, 1, Action::DamagePotion, 0, 2000 },
        { ROGUE, 2, Action::Spell, BLADES, 3600 }, { ROGUE, 3, Action::Spell, 185313, 5000 } } });
    plan.Windows.push_back({ 2, Anchor::Stand, 5, 17000, { { ROGUE, 1, Action::Spell, 185313, 1000 } } });
    // Its first press waited for a cooldown, not for the pack.
    plan.Windows.push_back({ 3, Anchor::Stand, 6, 15000, { { ROGUE, 1, Action::Spell, BLADES, 1600 } } });
    plan.Windows.push_back({ 4, Anchor::Boss, BOSS, 3000, { { ROGUE, 1, Action::Spell, BLADES, 0 } } });
    SetLeads(plan, waits, CONFIG);
    REQUIRE(plan.Windows[0].LeadMs == 7600);
    REQUIRE(plan.Windows[1].LeadMs == 7600);
    REQUIRE(plan.Windows[2].LeadMs == 0);
    REQUIRE(plan.Windows[3].LeadMs == 3000);

    auto const begin = [&](std::vector<Progress>& progress)
    {
        Facts facts = Fight(10000);
        facts.WaitsForPack = true;
        facts.Stands[5] = 10000;
        REQUIRE(Advance(plan, progress, facts, CONFIG).empty());
        return facts;
    };

    // Gathered after the tank's steps: the first press goes out at once, the next one its logged distance after it.
    std::vector<Progress> progress;
    Facts facts = begin(progress);
    REQUIRE(PackFirst(plan.Windows[0], progress[0], 10000, CONFIG));
    REQUIRE_FALSE(PackFirst(plan.Windows[1], progress[1], 10000, CONFIG));
    facts.NowMs = 14000;
    std::vector<Change> changes = Advance(plan, progress, facts, CONFIG);
    REQUIRE(changes.size() == 1);
    REQUIRE(Is(changes, 0, 0, Event::Stood));
    REQUIRE(changes[0].StartMs == 14000);
    facts.NowMs = 18000;
    facts.Gathered = true;
    changes = Advance(plan, progress, facts, CONFIG);
    REQUIRE(changes.size() == 1);
    REQUIRE(Is(changes, 0, 0, Event::Opened));
    REQUIRE(changes[0].StartMs + 3600 == 18000);
    REQUIRE(StartsInSec(plan.Windows[1], progress[1], -1.0, 18000) == 9.4);
    // The second window of the pull keeps its distance to the first.
    facts.NowMs = 27399;
    changes = Advance(plan, progress, facts, CONFIG);
    REQUIRE(std::none_of(changes.begin(), changes.end(), [](Change const& change) { return change.What == Event::Opened; }));
    facts.NowMs = 27400;
    changes = Advance(plan, progress, facts, CONFIG);
    REQUIRE(changes.back().What == Event::Opened);
    REQUIRE(changes.back().StartMs == 27400);

    // Gathered before the tank's steps: they keep their own time.
    progress.clear();
    facts = begin(progress);
    facts.NowMs = 11000;
    facts.Gathered = true;
    changes = Advance(plan, progress, facts, CONFIG);
    REQUIRE(changes.size() == 2);
    REQUIRE(Is(changes, 0, 0, Event::Stood));
    REQUIRE(changes[0].StartMs == 14000);
    REQUIRE(Is(changes, 1, 0, Event::Opened));
    REQUIRE(changes[1].StartMs + 3600 == 11000);
}

TEST_CASE("BotBurstPlan: a cooldown goes out before a boss that is far away", "[BotBurstPlan]")
{
    Window boss;
    boss.At = Anchor::Boss;
    Cooldown blades;
    blades.Ready = 1;
    blades.Sec = 90.0;
    REQUIRE(GoesBeforeBoss(boss, 80.0, blades));
    REQUIRE_FALSE(GoesBeforeBoss(boss, 40.0, blades));

    Cooldown away = blades;
    away.Ready = 0;
    REQUIRE_FALSE(GoesBeforeBoss(boss, 80.0, away));

    Window stand = boss;
    stand.At = Anchor::Stand;
    REQUIRE_FALSE(GoesBeforeBoss(stand, 80.0, blades));

    Step haste;
    haste.What = Action::RaidHaste;
    boss.Steps.push_back(haste);
    REQUIRE_FALSE(GoesBeforeBoss(boss, 80.0, blades));
}

TEST_CASE("BotBurstPlan: Secret Technique and its cooldowns wait for Ancient Arts", "[BotBurstPlan]")
{
    for (uint32 const spell : { 280719, 426591, 121471, 185313 })
        REQUIRE(WaitsForAncientArts(spell));
    REQUIRE_FALSE(WaitsForAncientArts(107574));
}

TEST_CASE("BotBurstPlan: Goremaw's Bite readies the finisher itself with enough points stored", "[BotBurstPlan]")
{
    REQUIRE(ReadiesAncientArts(426591, 5, 0));
    REQUIRE(ReadiesAncientArts(426591, 9, 3));
    REQUIRE_FALSE(ReadiesAncientArts(426591, 7, 3));        // the bar takes three of them
    REQUIRE_FALSE(ReadiesAncientArts(280719, 14, 0));       // a finisher readies none
}

TEST_CASE("BotBurstPlan: a step waits for a builder that readies the finisher, not for points that are not stored", "[BotBurstPlan]")
{
    REQUIRE(AncientArtsWaitMs(8, 0) > AncientArtsWaitMs(2, 0));
    REQUIRE(AncientArtsWaitMs(8, 6) == AncientArtsWaitMs(0, 0));
    REQUIRE(AncientArtsWaitMs(0, 0) <= 1000);
}

TEST_CASE("BotBurstPlan: once a Subtlety Rogue's burst has begun nothing keeps the rest of it", "[BotBurstPlan]")
{
    REQUIRE(BurstBegun(Action::Trinket, 0, true, false, false, 0, 5000));
    REQUIRE(BurstBegun(Action::DamagePotion, 0, true, false, false, 0, 5000));
    REQUIRE_FALSE(BurstBegun(Action::Trinket, 0, false, true, true, 0, 5000));       // both go out with Shadow Blades
    for (uint32 const spell : { 280719, 185313, 426591 })
    {
        REQUIRE(BurstBegun(Action::Spell, spell, true, false, false, 0, 5000));
        REQUIRE_FALSE(BurstBegun(Action::Spell, spell, false, false, false, 0, 5000));
    }
    REQUIRE(BurstBegun(Action::Spell, 185313, false, true, false, 0, 5000));
    REQUIRE(BurstBegun(Action::Spell, 280719, false, false, true, 0, 5000));
    REQUIRE(BurstBegun(Action::Spell, 121471, false, true, false, 3000, 5000));
    REQUIRE_FALSE(BurstBegun(Action::Spell, 121471, false, true, true, 30000, 5000));  // kept for a larger stand
    REQUIRE_FALSE(BurstBegun(Action::Spell, 121471, false, false, false, 0, 5000));
    REQUIRE_FALSE(BurstBegun(Action::RaidHaste, 0, true, true, true, 0, 5000));
}

TEST_CASE("BotBurstPlan: Shadow Dance waits for what its finishers need", "[BotBurstPlan]")
{
    REQUIRE(OpensFinishers(185313));
    REQUIRE_FALSE(OpensFinishers(121471));
    REQUIRE_FALSE(OpensFinishers(280719));
}

TEST_CASE("BotBurstPlan: Power Infusion goes to the damage dealer", "[BotBurstPlan]")
{
    REQUIRE(GoesToDamageDealer(10060));
    REQUIRE_FALSE(GoesToDamageDealer(121471));
}

TEST_CASE("BotBurstPlan: a cooldown the guides press whenever it is ready is no plan's", "[BotBurstPlan]")
{
    for (uint32 const spell : { 167105, 107574, 227847 })
        REQUIRE(GoesOnCooldown(71, Action::Spell, spell));
    REQUIRE(GoesOnCooldown(250, Action::Spell, 49028));
    REQUIRE(GoesOnCooldown(250, Action::Spell, 46585));
    REQUIRE_FALSE(GoesOnCooldown(250, Action::Spell, 55233));
    REQUIRE_FALSE(GoesOnCooldown(261, Action::Spell, 121471));
}

TEST_CASE("BotBurstPlan: a step waits for the cooldown it is pressed with", "[BotBurstPlan]")
{
    constexpr uint32 BLOOD_FURY = 20572;
    constexpr uint32 AVATAR = 107574;
    std::optional<Partner> const avatar = PartnerOf(71, Action::Spell, BLOOD_FURY);
    REQUIRE(avatar.has_value());
    REQUIRE(avatar->Spell == AVATAR);
    REQUIRE_FALSE(PartnerOf(71, Action::Trinket, 0).has_value());
    REQUIRE_FALSE(PartnerOf(62, Action::Spell, BLOOD_FURY).has_value());
    REQUIRE(WaitsForPartner(*avatar, false, 0));
    REQUIRE(WaitsForPartner(*avatar, false, 60000));
    REQUIRE_FALSE(WaitsForPartner(*avatar, true, 90000));

    std::optional<Partner> const incarnation = PartnerOf(104, Action::Trinket, 0);
    REQUIRE(incarnation.has_value());
    REQUIRE(incarnation->Spell == 102558);
    REQUIRE(WaitsForPartner(*incarnation, false, 30000));
    REQUIRE_FALSE(WaitsForPartner(*incarnation, false, 60001));

    // Blood Fury ahead of its Avatar is left out and lets Avatar go first; with Avatar up it goes out itself.
    std::vector<Pending> pending = { { 1, Action::Spell, BLOOD_FURY, 1000, 9000, 0, true }, { 2, Action::Spell, AVATAR, 1100, 9100 } };
    REQUIRE(Due(pending, 2000, CONFIG).size() == 1);
    REQUIRE(Due(pending, 2000, CONFIG).front()->Id == 2);
    pending[0].Alone = false;
    REQUIRE(Due(pending, 2000, CONFIG).front()->Id == 1);
}

TEST_CASE("BotBurstPlan: a step waits for the spell before it", "[BotBurstPlan]")
{
    std::vector<Pending> const pending =
    {
        { 1, Action::DamagePotion, 0, 1000, 9000 },
        { 2, Action::Spell, 426591, 1200, 9200 },
        { 3, Action::Spell, BLADES, 1500, 9500 }
    };
    REQUIRE(Due(pending, 500, CONFIG).empty());
    std::vector<Pending const*> const due = Due(pending, 2000, CONFIG);
    REQUIRE(due.size() == 2);
    REQUIRE(due[0]->Id == 1);
    REQUIRE(due[1]->Id == 2);

    // A spell on cooldown is left out and holds nobody up.
    std::vector<Pending> away = pending;
    away[1].ReadyInMs = 5000;
    std::vector<Pending const*> const without = Due(away, 2000, CONFIG);
    REQUIRE(without.size() == 2);
    REQUIRE(without[1]->Id == 3);
    away[1].ReadyInMs = CONFIG.SoonMs;
    REQUIRE(Due(away, 2000, CONFIG)[1]->Id == 2);

    REQUIRE(DeadlineOf(Action::Spell, 1000, 0, CONFIG) == 1000 + CONFIG.TryMs);
    REQUIRE(DeadlineOf(Action::Spell, 1000, 8500, CONFIG) == 8500 + CONFIG.AfterMs);
}

TEST_CASE("BotBurstPlan: a part of a gather is its stand once the party waits no more for the rest", "[BotBurstPlan]")
{
    // The gather holds the route pulls 1 to 5, the window hangs on 4, and only 1 and 2 were drawn.
    Standing standing;
    standing.Fighting = { 1, 2 };
    standing.Gather = { 1, 2, 3, 4, 5 };
    standing.RestMaxMs = 20000;
    REQUIRE(StandingPulls(standing).empty());

    standing.Stands = true;
    standing.RestMs = 19999;
    REQUIRE(StandingPulls(standing) == std::set<uint32>{ 1, 2 });
    standing.RestMs = 20000;
    REQUIRE(StandingPulls(standing) == standing.Gather);
    standing.RestMs = 0;
    REQUIRE(StandingPulls(standing) == standing.Gather);

    Plan const plan = Example();
    std::vector<Progress> progress;
    Facts facts = Fight(30000);
    for (uint32 const pull : StandingPulls(standing))
        (standing.Fighting.count(pull) ? facts.Stands : facts.Parts)[pull] = 30000;
    std::vector<Change> const changes = Advance(plan, progress, facts, CONFIG);
    REQUIRE(changes.size() == 1);
    REQUIRE(Is(changes, 0, 0, Event::Opened));

    // The pull itself in the fight at a held stand opens it at once.
    standing.Stands = false;
    standing.Held = true;
    standing.Fighting = { 4 };
    REQUIRE(StandingPulls(standing) == std::set<uint32>{ 4 });
}

TEST_CASE("BotBurstPlan: two pulls of a gather have a window each", "[BotBurstPlan]")
{
    Plan plan;
    plan.Windows.push_back({ 1, Anchor::Stand, 21, 0, { { ROGUE, 1, Action::Spell, BLADES, 0 } } });
    plan.Windows.push_back({ 2, Anchor::Stand, 21, 17000, { { ROGUE, 1, Action::Spell, 185313, 0 } } });
    plan.Windows.push_back({ 3, Anchor::Stand, 23, 0, { { ROGUE, 1, Action::Spell, BLADES, 0 } } });
    plan.Windows.push_back({ 4, Anchor::Stand, 24, 70000, { { ROGUE, 1, Action::Spell, BLADES, 0 } } });
    std::vector<Progress> progress;
    Facts facts = Fight(1000);

    SECTION("they stand together: the first one's is the stand's")
    {
        facts.Stands = { { 21, 1000 }, { 23, 1000 }, { 24, 1000 } };
        std::vector<Change> const changes = Advance(plan, progress, facts, CONFIG);
        REQUIRE(changes.size() == 2);
        REQUIRE(Is(changes, 0, 2, Event::Passed));
        REQUIRE(Is(changes, 1, 0, Event::Opened));
        REQUIRE(progress[1].At == Phase::Anchored);
        REQUIRE(progress[3].At == Phase::Anchored);
    }
    SECTION("the second comes later: its window waits for it")
    {
        facts.Stands[20] = 1000;
        facts.Parts = { { 21, 1000 }, { 23, 1000 } };
        std::vector<Change> changes = Advance(plan, progress, facts, CONFIG);
        REQUIRE(changes.size() == 1);
        REQUIRE(Is(changes, 0, 0, Event::Opened));
        REQUIRE(progress[2].At == Phase::Ahead);

        facts.NowMs = 18000;
        changes = Advance(plan, progress, facts, CONFIG);
        REQUIRE(changes.size() == 1);
        REQUIRE(Is(changes, 0, 1, Event::Opened));      // while the first one is still open
        REQUIRE(progress[0].At == Phase::Open);

        facts.NowMs = 90000;
        facts.Stands[23] = 90000;
        changes = Advance(plan, progress, facts, CONFIG);
        REQUIRE(changes.size() == 1);
        REQUIRE(Is(changes, 0, 2, Event::Opened));
    }
}

TEST_CASE("BotBurstPlan: a window before its anchor opens by the anchor's projected time", "[BotBurstPlan]")
{
    Plan plan;
    plan.Windows.push_back({ 1, Anchor::Stand, 4, -10000, { { ROGUE, 1, Action::Spell, BLADES, 1000 } } });
    std::vector<Progress> progress;
    Facts facts = Fight(1000);
    facts.Coming[0] = 12000;
    REQUIRE(Advance(plan, progress, facts, CONFIG).empty());
    facts.NowMs = 2000;
    REQUIRE(Is(Advance(plan, progress, facts, CONFIG), 0, 0, Event::Opened));
    REQUIRE(progress[0].Early);
    REQUIRE(progress[0].StartMs == 2000);

    SECTION("no fight yet does not close it")
    {
        facts.Coming.clear();
        facts.Fighting = false;
        facts.NowMs = 5000;
        REQUIRE(Advance(plan, progress, facts, CONFIG).empty());
    }
    SECTION("its anchor makes it a window like any other")
    {
        facts.Coming.clear();
        facts.NowMs = 12500;
        facts.Stands[4] = 12500;
        REQUIRE(Is(Advance(plan, progress, facts, CONFIG), 0, 0, Event::Reached));
        REQUIRE(!progress[0].Early);
        REQUIRE(progress[0].StartMs == 2500);
        REQUIRE(progress[0].Openings == 1);
        REQUIRE(Advance(plan, progress, facts, CONFIG).empty());
    }
    SECTION("it starts by its anchor's projected time as that moves")
    {
        facts.Coming[0] = 20000;
        facts.NowMs = 3000;
        REQUIRE(Is(Advance(plan, progress, facts, CONFIG), 0, 0, Event::Moved));
        REQUIRE(progress[0].StartMs == 10000);
        REQUIRE(Advance(plan, progress, facts, CONFIG).empty());
    }
    SECTION("an anchor that never comes ends it")
    {
        facts.Coming.clear();
        facts.Fighting = false;
        facts.NowMs = 12000 + CONFIG.EarlyOpenMs;
        REQUIRE(Is(Advance(plan, progress, facts, CONFIG), 0, 0, Event::FightOver));
    }
}

TEST_CASE("BotBurstPlan: a press breaks its member's cast only once the wait costs its moment", "[BotBurstPlan]")
{
    REQUIRE(!BreaksCast(0, 0, false));
    REQUIRE(!BreaksCast(0, 1500, false));
    REQUIRE(BreaksCast(0, 1501, false));
    REQUIRE(BreaksCast(1000, 600, false));
    REQUIRE(!BreaksCast(1000, 2500, true));
}

TEST_CASE("BotBurstPlan: the member that takes a guard step over", "[BotBurstPlan]")
{
    std::vector<StandIn> const others = { { false, 0, false, 1000 }, { true, 5000, false, 1000 }, { true, 0, true, 60000 }, { true, 0, false, 180000 }, { true, 1000, false, 120000 } };
    REQUIRE(StandInOf(Cover::Party, others, 2000) == 4);
    REQUIRE(StandInOf(Cover::Member, { others[0], others[1], others[2] }, 2000) == 2);
    REQUIRE(!StandInOf(Cover::Member, { others[0], others[1] }, 2000));
    REQUIRE(!StandInOf(Cover::Self, others, 2000));
}

TEST_CASE("BotBurstPlan: a cooldown as it stood before its use", "[BotBurstPlan]")
{
    // One of two charges went: the other was left for the window, so the use was free.
    Cooldown const second{ 20.0, 2, 1, 20.0 };
    REQUIRE(!BackAfterUse(second, 10.0, CONFIG));
    REQUIRE(BackAfterUse(BeforeUse(second), 10.0, CONFIG));
    REQUIRE(BeforeUse(second).Ready == 2);
    REQUIRE(BeforeUse(second).NextSec == 0.0);
    // The last of two: the charge under way comes too late for the window.
    REQUIRE(!BackAfterUse(BeforeUse({ 20.0, 2, 0, 15.0 }), 10.0, CONFIG));
    // One charge that comes back sooner than its nominal cooldown says was free for a window past that time, and kept for a nearer one.
    REQUIRE(BackAfterUse(BeforeUse({ 27.0, 1, 0, 120.0 }), 40.0, CONFIG));
    REQUIRE(!BackAfterUse(BeforeUse({ 27.0, 1, 0, 120.0 }), 10.0, CONFIG));
}

TEST_CASE("BotBurstPlan: a fight is safe without the cooldown kept for a larger gather", "[BotBurstPlan]")
{
    // Its last creatures are, whatever the projection of the whole gather said.
    REQUIRE(SafeWithout(3, 8, false));
    REQUIRE(SafeWithout(4, 8, false));
    REQUIRE(!SafeWithout(5, 8, false));
    // A larger rest is with a projection that passes.
    REQUIRE(SafeWithout(7, 8, true));
    REQUIRE(!SafeWithout(7, 8, false));
}

TEST_CASE("BotBurstPlan: a member's cooldowns begin with the gathered pack", "[BotBurstPlan]")
{
    constexpr uint32 WARRIOR = 71, DANCE = 185313, STRIKE = 280719, BITE = 426591;
    Window const window{ 2, Anchor::Stand, 11, 0, { { WARRIOR, 1, Action::Spell, 107574, 0 }, { ROGUE, 1, Action::Spell, BITE, 11000 }, { ROGUE, 2, Action::Spell, BLADES, 11400 },
        { ROGUE, 3, Action::Trinket, 0, 11400 }, { ROGUE, 4, Action::Spell, DANCE, 11600 }, { ROGUE, 5, Action::Spell, STRIKE, 18000 }, { ROGUE, 6, Action::Spell, DANCE, 21600 } } };

    // The rogue's burst waited for its cooldown behind the warrior's: with it ready it begins at the pack.
    std::map<uint32, uint32> const rogue = PackMoments(window, ROGUE, 0, CONFIG);
    CHECK(rogue.at(1) == 0);
    CHECK(rogue.at(2) == 400);
    CHECK(rogue.at(3) == 400);
    CHECK(rogue.at(4) == 600);
    CHECK(rogue.at(5) == 600 + CONFIG.StepGapMs);
    CHECK(rogue.at(6) == 10600);     // the second Shadow Dance as long after the first as in the log
    CHECK(PackMoments(window, WARRIOR, 0, CONFIG).at(1) == 0);
    CHECK(PackMoments(window, 62, 0, CONFIG).empty());

    // A boss's first window opens with the pack at him: what the logged party held back for its own pack follows the first press.
    Window const boss{ 3, Anchor::Boss, 246404, 2000, { { ROGUE, 1, Action::Spell, BITE, 100 }, { ROGUE, 2, Action::Spell, BLADES, 7700 }, { WARRIOR, 1, Action::Spell, 107574, 8900 } } };
    CHECK(boss.OpensOnPack());
    CHECK(PackMoments(boss, ROGUE, 0, CONFIG).at(1) == 0);
    CHECK(PackMoments(boss, ROGUE, 0, CONFIG).at(2) == CONFIG.StepGapMs);
    CHECK(PackMoments(boss, WARRIOR, 0, CONFIG).at(1) == 0);
    // A later window of the boss keeps the plan's moments.
    CHECK_FALSE((Window{ 4, Anchor::Boss, 246404, 41000, {} }).OpensOnPack());

    // A pack gathered later than the logged one: what is behind goes out with it.
    std::map<uint32, uint32> const late = PackMoments(window, ROGUE, 11500, CONFIG);
    CHECK(late.at(1) == 11000);
    CHECK(late.at(2) == 11400);
    CHECK(late.at(4) == 11600);
    CHECK(late.at(5) == 14600);
}

TEST_CASE("BotBurstPlan: a saving guard step is a permission", "[BotBurstPlan]")
{
    CHECK(!Presses({ .Saving = true }));
    CHECK(Presses({ .Saving = true, .Endangered = true }));
    CHECK(Presses({ .Saving = true, .BossMoment = true }));                     // a known hit keeps its moment
    CHECK(Presses({}));                                                         // so does what saves nobody
    CHECK(!Presses({ .Saving = true, .Stands = true, .Endangered = true }));    // not over its own aura
}

TEST_CASE("An immunity a boss's circle needs is kept while a use now would leave the member without it", "[BotBurstPlan]")
{
    CHECK(KeptForCircle(true, -1.0, 240.0));        // the boss is fought
    CHECK(KeptForCircle(false, 0.0, 240.0));
    CHECK(KeptForCircle(false, 180.0, 240.0));      // he comes before it is back
    CHECK(!KeptForCircle(false, 240.0, 240.0));     // it is back by then
    CHECK(!KeptForCircle(false, -1.0, 240.0));      // he lies behind the party
}

TEST_CASE("BotBurstPlan: a member with a press due on the pack goes to no cast away from it", "[BotBurstPlan]")
{
    STATIC_REQUIRE(BotBurstPlan::StaysForBurst(0, false));
    STATIC_REQUIRE(BotBurstPlan::StaysForBurst(-5000, false));
    STATIC_REQUIRE(BotBurstPlan::StaysForBurst(BotBurstPlan::BURST_NEAR_MS, false));
    STATIC_REQUIRE_FALSE(BotBurstPlan::StaysForBurst(BotBurstPlan::BURST_NEAR_MS + 1, false));
    STATIC_REQUIRE_FALSE(BotBurstPlan::StaysForBurst(0, true));                 // the caster stands in the pack
    STATIC_REQUIRE_FALSE(BotBurstPlan::StaysForBurst(std::nullopt, false));
}

TEST_CASE("BotBurstPlan: a later window of a stand asks for what is left of the pack, not for its health", "[BotBurstPlan]")
{
    Pack pack;
    pack.Stands = true;
    pack.Most = 8;
    pack.Fighting = 5;
    pack.At = 5;
    pack.Health = 0.2;
    REQUIRE(Gathers(pack, CONFIG) == PackIs::Worn);
    REQUIRE(Remains(pack, CONFIG) == PackIs::Gathered);
    SECTION("they are on their way to the tank")
    {
        pack.At = 1;
        REQUIRE(Remains(pack, CONFIG) == PackIs::Away);
    }
    SECTION("only the last ones fight")
    {
        pack.Fighting = 2;
        pack.At = 2;
        REQUIRE(Remains(pack, CONFIG) == PackIs::Few);
        pack.Undrawn = 3;
        REQUIRE(Remains(pack, CONFIG) == PackIs::Away);
    }
    SECTION("a boss is enough alone")
    {
        pack.Boss = true;
        pack.Fighting = 1;
        pack.At = 1;
        REQUIRE(Remains(pack, CONFIG) == PackIs::Gathered);
    }
}

TEST_CASE("BotBurstPlan: the second window of a stand opens on the worn pack and is passed for its last creatures", "[BotBurstPlan]")
{
    Plan plan;
    plan.Windows.push_back({ 1, Anchor::Stand, 5, 0, { { ROGUE, 1, Action::Spell, BLADES, 0 } } });
    plan.Windows.push_back({ 2, Anchor::Stand, 5, 17000, { { ROGUE, 1, Action::Spell, 185313, 0 } } });
    std::vector<Progress> progress;
    Facts facts = Fight(1000);
    facts.WaitsForPack = true;
    facts.Stands[5] = 1000;
    // Before the first window was played the pack has to be gathered for the second one too.
    facts.Remains = PackIs::Gathered;
    facts.NowMs = 30000;
    std::vector<Change> changes = Advance(plan, progress, facts, CONFIG);
    REQUIRE(std::none_of(changes.begin(), changes.end(), [](Change const& change) { return change.What == Event::Opened; }));
    facts.Gathered = true;
    changes = Advance(plan, progress, facts, CONFIG);
    REQUIRE(std::any_of(changes.begin(), changes.end(), [](Change const& change) { return change.Window == 0 && change.What == Event::Opened; }));
    facts.Gathered = false;
    SECTION("at its time, with the pack worn")
    {
        facts.NowMs = 46999;
        REQUIRE(Advance(plan, progress, facts, CONFIG).empty());
        facts.NowMs = 47000;
        changes = Advance(plan, progress, facts, CONFIG);
        REQUIRE(changes.size() == 1);
        REQUIRE(Is(changes, 0, 1, Event::Opened));
    }
    SECTION("the rest is on its way")
    {
        facts.NowMs = 50000;
        facts.Remains = PackIs::Away;
        REQUIRE(Advance(plan, progress, facts, CONFIG).empty());
    }
    SECTION("the last creatures")
    {
        facts.NowMs = 40000;
        facts.Remains = PackIs::Few;
        changes = Advance(plan, progress, facts, CONFIG);
        REQUIRE(changes.size() == 1);
        REQUIRE(Is(changes, 0, 1, Event::Passed));
    }
}

TEST_CASE("BotBurstPlan: a creature that comes to a fight long under way is the next pack once the first is dead", "[BotBurstPlan]")
{
    // The tank stood at 10 s. The rest of its pack came before that and a little after it.
    CHECK_FALSE(Follows(4000, 10000, CONFIG));
    CHECK_FALSE(Follows(10000 + CONFIG.GapMs - 1, 10000, CONFIG));
    // The one that is drawn from the pack's last creatures on.
    CHECK(Follows(80000, 10000, CONFIG));
    CHECK_FALSE(Follows(80000, 0, CONFIG));     // nothing stood yet: the gather goes on
    CHECK_FALSE(Follows(0, 10000, CONFIG));     // nothing fights
    // Counted by itself it is worth the burst, counted with the dead ones it is not.
    REQUIRE(Gathers({ true, 1, 1, 0, 10, 0.98 }, CONFIG) == PackIs::Few);
    REQUIRE(Gathers({ true, 1, 1, 0, 1, 0.98 }, CONFIG) == PackIs::Gathered);
}

TEST_CASE("BotBurstPlan: the guides' cooldowns are no steps of a plan", "[BotBurstPlan]")
{
    REQUIRE(GoesOnCooldown(262, Action::Spell, 114050));
    REQUIRE(GoesOnCooldown(262, Action::Trinket, 0));
    REQUIRE(GoesOnCooldown(262, Action::DamagePotion, 0));
    REQUIRE_FALSE(GoesOnCooldown(262, Action::RaidHaste, 2825));
    REQUIRE(GoesOnCooldown(65, Action::Spell, 31884));
    REQUIRE_FALSE(GoesOnCooldown(65, Action::Trinket, 0));
    REQUIRE_FALSE(GoesOnCooldown(65, Action::Spell, 633));
    REQUIRE_FALSE(GoesOnCooldown(ROGUE, Action::Spell, BLADES));
}
