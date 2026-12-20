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
#include "BotDungeonRoute.h"
#include <set>

using namespace BotDungeonRoute;

namespace
{
    Row R(uint32 map, uint32 diff, uint32 pull, uint32 ordinal, uint64 spawn, uint32 boss)
    {
        Row row;
        row.MapId = map;
        row.Difficulty = diff;
        row.Pull = pull;
        row.Ordinal = ordinal;
        row.SpawnId = spawn;
        row.BossEntry = boss;
        return row;
    }
}

TEST_CASE("BotDungeonRoute::Build groups rows into ordered pulls per map and difficulty", "[BotDungeonRoute]")
{
    uint32 dropped = 99;
    Routes const routes = Build({
        R(2825, 8, 2, 1, 21, 241812), R(2825, 8, 1, 1, 12, 241812), R(2825, 8, 2, 0, 20, 241812), R(2825, 8, 1, 0, 11, 241812),
        R(2825, 8, 3, 0, 30, 244100), R(2825, 23, 1, 0, 11, 0), R(2825, 8, 3, 1, 11, 244100), R(2825, 8, 0, 0, 40, 0),
        R(2825, 8, 4, 0, 0, 0) }, &dropped);

    REQUIRE(routes.size() == 2);
    Route const& key = *routes.at({ 2825, 8 });
    REQUIRE(key.Pulls.size() == 3);
    CHECK(key.Pulls[0].Number == 1);
    CHECK(key.Pulls[0].Spawns == std::vector<uint64>{ 11, 12 });
    CHECK(key.Pulls[1].Spawns == std::vector<uint64>{ 20, 21 });
    CHECK(key.Pulls[2].Number == 3);
    CHECK(key.Pulls[2].BossEntry == 244100);
    // spawn 11 already belongs to pull 1: the second listing is dropped; pull 0 and spawn 0 are dropped
    CHECK(key.Pulls[2].Spawns == std::vector<uint64>{ 30 });
    CHECK(dropped == 3);
    CHECK(key.Holds(21));
    CHECK_FALSE(key.Holds(40));
    CHECK(routes.at({ 2825, 23 })->Pulls.size() == 1);
}

TEST_CASE("BotDungeonRoute::RunDifficulty is Mythic Keystone while a challenge mode exists", "[BotDungeonRoute]")
{
    CHECK(RunDifficulty(true, 23) == KEYSTONE_DIFFICULTY);
    CHECK(RunDifficulty(false, 23) == 23);
    CHECK(RunDifficulty(false, 1) == 1);
}

TEST_CASE("BotDungeonRoute::WalksPast skips only spawned off-route creatures", "[BotDungeonRoute]")
{
    Routes const routes = Build({ R(1, 8, 1, 0, 100, 0) });
    Route const* route = routes.at({ 1, 8 }).get();

    CHECK_FALSE(WalksPast(nullptr, 200, false, false));   // no route: every pack as before
    CHECK_FALSE(WalksPast(route, 100, false, false));     // on the route
    CHECK(WalksPast(route, 200, false, false));           // off the route
    CHECK_FALSE(WalksPast(route, 0, false, false));       // a summoned creature (no spawn id)
    CHECK_FALSE(WalksPast(route, 200, true, false));      // an encounter boss
    CHECK_FALSE(WalksPast(route, 200, false, true));      // already fighting the party
}

TEST_CASE("BotDungeonRoute::Pending gives the reached pulls with a living spawn, in order", "[BotDungeonRoute]")
{
    Routes const routes = Build({
        R(1, 8, 1, 0, 10, 500), R(1, 8, 2, 0, 20, 500), R(1, 8, 2, 1, 21, 500), R(1, 8, 3, 0, 30, 600), R(1, 8, 4, 0, 40, 0) });
    Route const& route = *routes.at({ 1, 8 });

    std::set<uint64> dead;
    std::set<uint32> reached{ 500 };
    auto const isReached = [&](uint32 boss) { return reached.count(boss) != 0; };
    auto const isAlive = [&](uint64 spawn) { return !dead.count(spawn); };

    // boss 600 not reached: pull 3 waits; pull 4 (no boss) is always open
    CHECK(Pending(route, isReached, isAlive) == std::vector<std::size_t>{ 0, 1, 3 });
    CHECK(Pending(route, isReached, isAlive, 1) == std::vector<std::size_t>{ 0 });

    // pull 1 dead; pull 2 keeps one living spawn
    dead = { 10, 20 };
    CHECK(Pending(route, isReached, isAlive, 2) == std::vector<std::size_t>{ 1, 3 });

    // every spawn of pull 2 dead, boss 600 reached
    dead = { 10, 20, 21 };
    reached.insert(600);
    CHECK(Pending(route, isReached, isAlive) == std::vector<std::size_t>{ 2, 3 });

    dead = { 10, 20, 21, 30, 40 };
    CHECK(Pending(route, isReached, isAlive).empty());
}

TEST_CASE("BotDungeonRoute::ApproachCost counts the threats whose aggro radius reaches the walk", "[BotDungeonRoute]")
{
    std::vector<Threat> const threats = { { 50.0f, 10.0f, 12.0f, 1 }, { 50.0f, 30.0f, 12.0f, 2 }, { 120.0f, 0.0f, 15.0f, 1 } };
    REQUIRE(ApproachCost(0.0f, 0.0f, 100.0f, 0.0f, threats) == 1);    // the first reaches the line, the third is past its end
    REQUIRE(ApproachCost(0.0f, 0.0f, 110.0f, 0.0f, threats) == 2);    // the walk's end comes within the third's radius
    REQUIRE(ApproachCost(0.0f, 0.0f, 0.0f, 100.0f, threats) == 0);
    REQUIRE(ApproachCost(50.0f, 30.0f, 50.0f, 30.0f, threats) == 2);  // a standing spot inside the second's radius only
}

TEST_CASE("BotDungeonRoute::PickApproach takes the cheapest approach, the nearest among equal costs", "[BotDungeonRoute]")
{
    std::vector<Threat> const threats = { { 20.0f, 0.0f, 10.0f, 2 } };
    std::vector<std::pair<float, float>> const targets = { { 30.0f, 0.0f }, { 0.0f, 80.0f }, { 0.0f, 60.0f } };
    uint32 cost = 99;
    REQUIRE(PickApproach(0.0f, 0.0f, targets, threats, &cost) == 2);
    REQUIRE(cost == 0);
    REQUIRE(PickApproach(0.0f, 0.0f, targets, {}) == 0);
    REQUIRE(PickApproach(0.0f, 0.0f, {}, threats) == 0);
}

TEST_CASE("BotDungeonRoute::Build keeps a pull's carry and the pull of each spawn", "[BotDungeonRoute]")
{
    Row a = R(2825, 8, 13, 0, 564, 241812);
    a.IntoBoss = 241812;
    a.KeyMin = 15;
    Row b = R(2825, 8, 13, 1, 592, 241812);
    b.IntoBoss = 241812;
    b.KeyMin = 15;
    Row c = R(2825, 8, 12, 0, 594, 241812);
    Routes const routes = Build({ a, b, c });
    Route const& route = *routes.at({ 2825, 8 });
    REQUIRE(route.Pulls.size() == 2);
    CHECK(route.Pulls[0].IntoBoss == 0);
    CHECK(route.Pulls[1].IntoBoss == 241812);
    CHECK(route.Pulls[1].KeyMin == 15);
    REQUIRE(route.PullOfSpawn(592) != nullptr);
    CHECK(route.PullOfSpawn(592)->Number == 13);
    CHECK(route.PullOfSpawn(594)->Number == 12);
    CHECK(route.PullOfSpawn(1) == nullptr);
}

TEST_CASE("BotDungeonRoute::CarriedInto holds the carry to its keystone levels", "[BotDungeonRoute]")
{
    Pull pull;
    CHECK(CarriedInto(pull, 24) == 0);
    pull.IntoBoss = 241812;
    CHECK(CarriedInto(pull, 0) == 241812);
    CHECK(CarriedInto(pull, 2) == 241812);
    pull.KeyMin = 4;
    CHECK(CarriedInto(pull, 0) == 0);
    CHECK(CarriedInto(pull, 2) == 0);
    CHECK(CarriedInto(pull, 4) == 241812);
    CHECK(CarriedInto(pull, 24) == 241812);
    pull.KeyMax = 9;
    CHECK(CarriedInto(pull, 9) == 241812);
    CHECK(CarriedInto(pull, 10) == 0);
}
