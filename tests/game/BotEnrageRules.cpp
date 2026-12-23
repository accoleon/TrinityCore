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

#include "BotEnrageRules.h"
#include "BotGatherProjection.h"

using namespace BotEnrageRules;

namespace
{
    std::vector<Remover> Two(double secondReady = 0.0) { return { { 0.0, 30.0, 0, { 0, 1, 2 } }, { secondReady, 30.0, 1, { 0, 1, 2 } } }; }
    std::size_t Used(std::vector<std::size_t> const& taken) { return std::size_t(std::count_if(taken.begin(), taken.end(), [](std::size_t b) { return b != NOBODY; })); }
}

TEST_CASE("BotEnrageRules: a removal waits for the deaths that are near", "[bots][enrage]")
{
    CHECK_FALSE(Due({ 1.0, 60.0, { 2.0, 3.0, 5.0 } }, 30.0));
    CHECK(Due({ 6.0, 60.0, {} }, 30.0));
    CHECK_FALSE(Due({ 0.0, 60.0, { 2.0 } }, 30.0));
}

TEST_CASE("BotEnrageRules: a removal does not wait for a death far off", "[bots][enrage]")
{
    CHECK(Due({ 5.0, 60.0, { 25.0 } }, 30.0));
    CHECK(Due({ 1.0, 60.0, { 40.0 } }, 30.0));
    // The enraged enemy is dead before the next stack.
    CHECK(Due({ 1.0, 4.0, { 8.0 } }, 30.0));
}

TEST_CASE("BotEnrageRules: two enraged enemies are taken by two members, the most enraged first", "[bots][enrage]")
{
    std::vector<Bearer> const bearers = { { 3.0, 40.0, {} }, { 6.0, 40.0, {} } };
    CHECK(Assign(bearers, Two()) == std::vector<std::size_t>{ 1, 0 });
    CHECK(Assign(bearers, Two(12.0)) == std::vector<std::size_t>{ 1, NOBODY });
}

TEST_CASE("BotEnrageRules: a removal reaches only what its member reaches", "[bots][enrage]")
{
    std::vector<Bearer> const bearers = { { 6.0, 40.0, {} } };
    std::vector<Remover> removers = Two();
    removers[0].Reach.clear();
    CHECK(Assign(bearers, removers) == std::vector<std::size_t>{ NOBODY, 0 });
}

TEST_CASE("BotEnrageRules: a removal to spare goes at the first stacks", "[bots][enrage]")
{
    std::vector<Bearer> const one = { { 1.0, 60.0, { 2.0, 4.0 } } };
    CHECK(Used(Assign(one, Two())) == 1);
    CHECK(Used(Assign(one, Two(20.0))) == 0);
    std::vector<Bearer> const two = { { 1.0, 60.0, { 2.0, 4.0 } }, { 1.0, 60.0, { 2.0, 4.0 } } };
    CHECK(Used(Assign(two, Two())) == 0);
}

TEST_CASE("BotEnrageRules: a stop leaves the removals the enrages need", "[bots][enrage]")
{
    std::vector<Bearer> const bearers = { { 0.0, 60.0, { 5.0 } }, { 1.0, 60.0, { 5.0 } } };
    CHECK(Kept(bearers, 2));
    CHECK_FALSE(Kept(bearers, 3));
    CHECK_FALSE(Kept({}, 0));
}

TEST_CASE("BotEnrageRules: a tank cooldown sees the stacks of the enemies on it ahead", "[bots][enrage]")
{
    // Three bearers, each death a stack of half their damage for every one of them.
    Bearer const bearer{ 0.0, 70.0, { 18.0, 12.0, 15.0 }, 1.0, 0.5 };
    CHECK(SurgeSec({ bearer, bearer, bearer }, 2.0) == 15.0);
    CHECK(SurgeSec({ bearer }, 2.0) < 0.0);
    CHECK(SurgeSec({ bearer }, 1.5) == 18.0);
    CHECK(SurgeSec({ { 4.0, 70.0, {}, 1.0, 0.5 } }, 2.0) == 0.0);
    // A bearer dead before the stacks come gives none.
    CHECK(SurgeSec({ bearer, { 0.0, 10.0, { 12.0, 15.0, 18.0 }, 1.0, 0.5 } }, 2.0) < 0.0);
    CHECK(SurgeSec({}, 2.0) < 0.0);
}

TEST_CASE("BotEnrageRules: a projected fight counts what a death gives until it is taken off", "[bots][enrage]")
{
    using namespace BotGatherProjection;
    Target strong{ 60e6, 1, 100e3, 0.0, 0.0, 0.0 };
    Target young{ 5e6, 2, 20e3, 0.0, 0.0, 0.0 };
    young.Enrages.push_back({ 9, 0.5, 40.0, { 1 } });
    Fight fight;
    fight.DrawSec = 2.0;
    fight.D1 = 1e6;
    fight.AoeExp = 0.45;
    fight.Heal = 300e3;
    auto const deaths = [&](std::vector<Remover> removers, SimResult* result)
    {
        fight.Removers = std::move(removers);
        std::vector<Body> bodies = { { true, 1.5e6, 1.5e6, 1.0, 1.0, { 1.0, 1.0, 0.0, 0.0, 0.0, 0.9 } }, { false, 1e6, 1e6, 0.25 } };
        Step(fight, { strong, young, young, young }, bodies, result);
        return bodies[0].Deaths;
    };
    SimResult with, without;
    double const taken = deaths(Two(), &with), left = deaths({}, &without);
    CHECK(taken < left);
    CHECK(without.Stacks == 3.0);
    // Another entry gets nothing.
    young.Enrages[0].Entries = { 7 };
    CHECK(deaths({}, &without) <= taken);
    CHECK(without.Stacks == 0.0);
}
