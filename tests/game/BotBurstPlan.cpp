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
    REQUIRE(Gathers({ true, 14, 18, 0, 18, 1.0 }, CONFIG) == PackIs::Away);
    REQUIRE(Gathers({ true, 15, 18, 0, 18, 0.95 }, CONFIG) == PackIs::Gathered);
    // The tank walks on with them.
    REQUIRE(Gathers({ false, 18, 18, 0, 18, 1.0 }, CONFIG) == PackIs::Away);
    // The rest is dead, or what is left has little health.
    REQUIRE(Gathers({ true, 1, 1, 0, 18, 1.0 }, CONFIG) == PackIs::Few);
    REQUIRE(Gathers({ true, 9, 9, 0, 18, 0.45 }, CONFIG) == PackIs::Gathered);
    REQUIRE(Gathers({ true, 15, 18, 0, 18, 0.44 }, CONFIG) == PackIs::Worn);
    REQUIRE(Gathers({ true, 0, 0, 0, 0, 0.0 }, CONFIG) == PackIs::Away);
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

    REQUIRE(DeadlineOf(1000, 0, CONFIG) == 1000 + CONFIG.TryMs);
    REQUIRE(DeadlineOf(1000, 8500, CONFIG) == 8500 + CONFIG.AfterMs);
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
