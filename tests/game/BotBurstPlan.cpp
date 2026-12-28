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

TEST_CASE("BotBurstPlan: the opening of a boss holds what the logged members pressed late for want of its cooldown", "[BotBurstPlan]")
{
    constexpr uint32 TANK = 250;
    constexpr uint32 DANCE = 185313;
    Plan plan;
    plan.Windows.push_back({ 1, Anchor::Boss, BOSS, 2000, { { TANK, 1, Action::Spell, 49028, 4000 }, { ROGUE, 1, Action::Spell, DANCE, 1000 } } });
    plan.Windows.push_back({ 2, Anchor::Boss, BOSS, 12000, { { TANK, 1, Action::Spell, 46585, 1000 }, { ROGUE, 1, Action::Spell, BLADES, 5400 }, { ROGUE, 2, Action::Spell, DANCE, 6400 } } });
    plan.Windows.push_back({ 3, Anchor::Boss, BOSS, 42000, { { ROGUE, 1, Action::Trinket, 0, 1000 } } });
    LayOpenings(plan, [](Step const& step) { return step.Spec != TANK; }, CONFIG);

    // Shadow Blades join the opening right behind its Dance; the second Dance, the tank's presses and a later trinket stay where they are.
    REQUIRE(plan.Windows[0].Steps.size() == 3);
    REQUIRE(plan.Windows[0].Steps[0].OffsetMs == 4000);
    REQUIRE(plan.Windows[0].Steps[1].OffsetMs == 0);
    REQUIRE(plan.Windows[0].Steps[2].Spell == BLADES);
    REQUIRE(plan.Windows[0].Steps[2].Number == 2);
    REQUIRE(plan.Windows[0].Steps[2].OffsetMs == CONFIG.StepGapMs);
    REQUIRE(plan.Windows[1].Steps.size() == 2);
    REQUIRE(plan.Windows[1].Steps[1].Spell == DANCE);
    REQUIRE(plan.Windows[2].Steps.size() == 1);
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

TEST_CASE("BotBurstPlan: the later windows of a stand hang on any pull of its gather", "[BotBurstPlan]")
{
    Plan plan;
    plan.Windows.push_back({ 1, Anchor::Stand, 25, 0, { { ROGUE, 1, Action::Spell, BLADES, 0 } } });
    plan.Windows.push_back({ 2, Anchor::Stand, 21, 3000, { { 264, 1, Action::RaidHaste, 0, 6000 } } });
    plan.Windows.push_back({ 3, Anchor::Stand, 23, 35000, { { ROGUE, 1, Action::Spell, 185313, 800 } } });
    plan.Windows.push_back({ 4, Anchor::Stand, 24, 0, { { ROGUE, 1, Action::Spell, BLADES, 0 } } });

    // The whole gather stands at once and is gathered 2 s later.
    std::vector<Progress> progress;
    Facts facts = Fight(10000);
    facts.WaitsForPack = true;
    for (uint32 const pull : { 21, 23, 24, 25 })
        facts.Stands[pull] = 10000;
    Advance(plan, progress, facts, CONFIG);
    CHECK(progress[3].At == Phase::Over);       // another stand's opening: the first one's was it
    facts.NowMs = 12000;
    facts.Gathered = true;
    facts.Remains = PackIs::Gathered;
    Advance(plan, progress, facts, CONFIG);
    CHECK(progress[0].At == Phase::Open);
    CHECK(progress[1].At == Phase::Anchored);
    facts.NowMs = 15000;
    Advance(plan, progress, facts, CONFIG);
    CHECK(progress[1].At == Phase::Open);
    CHECK(progress[2].At == Phase::Anchored);
    facts.NowMs = 47000;
    Advance(plan, progress, facts, CONFIG);
    CHECK(progress[2].At == Phase::Open);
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
    // A stand with the raid haste is an opening to keep cooldowns for; one without it, and a later window of it, are not.
    Step const haste{ 264, 1, Action::RaidHaste, 0, 700 };
    CHECK((Window{ 5, Anchor::Stand, 38, 0, { haste } }).OpensOnHaste());
    CHECK_FALSE((Window{ 6, Anchor::Stand, 38, 30000, { haste } }).OpensOnHaste());
    CHECK_FALSE((Window{ 7, Anchor::Stand, 38, 0, {} }).OpensOnHaste());

    // A pack gathered later than the logged one: what is behind goes out with it.
    std::map<uint32, uint32> const late = PackMoments(window, ROGUE, 11500, CONFIG);
    CHECK(late.at(1) == 11000);
    CHECK(late.at(2) == 11400);
    CHECK(late.at(4) == 11600);
    CHECK(late.at(5) == 14600);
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
