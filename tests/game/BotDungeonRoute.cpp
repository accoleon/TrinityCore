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
    Route const& key = *routes.at({ 2825, 8, 0 });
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
    CHECK(routes.at({ 2825, 23, 0 })->Pulls.size() == 1);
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
    Route const* route = routes.at({ 1, 8, 0 }).get();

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
    Route const& route = *routes.at({ 1, 8, 0 });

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

    // asked for those that wait: a pull that fights whole is passed over and takes no place among the pulls looked at
    dead.clear();
    std::set<uint64> const fighting{ 10, 20 };
    auto const waits = [&](uint64 spawn) { return isAlive(spawn) && !fighting.count(spawn); };
    CHECK(Pending(route, isReached, waits, 2) == std::vector<std::size_t>{ 1, 2 });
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
    Route const& route = *routes.at({ 2825, 8, 0 });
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

TEST_CASE("BotDungeonRoute::WholePulls adds the rest of the route pulls a chain holds a spawn of", "[BotDungeonRoute]")
{
    Row carried = R(2825, 8, 4, 0, 40, 241812);
    carried.IntoBoss = 241812;
    Row carriedMate = R(2825, 8, 4, 1, 41, 241812);
    carriedMate.IntoBoss = 241812;
    Routes const routes = Build({ R(2825, 8, 1, 0, 10, 0), R(2825, 8, 1, 1, 11, 0), R(2825, 8, 2, 0, 20, 0), R(2825, 8, 2, 1, 21, 0), R(2825, 8, 3, 0, 30, 0),
        carried, carriedMate });
    Route const& route = *routes.at({ 2825, 8, 0 });

    // The chain's own order first, the added spawns in route order; a pull it holds no spawn of adds none.
    CHECK(WholePulls(route, 24, { 21, 10 }) == std::vector<uint64>{ 21, 10, 11, 20 });
    CHECK(WholePulls(route, 24, { 30 }) == std::vector<uint64>{ 30 });
    // A spawn off the route stays, a carried pull adds none.
    CHECK(WholePulls(route, 24, { 99, 40 }) == std::vector<uint64>{ 99, 40 });
    CHECK(WholePulls(route, 24, {}).empty());
}

TEST_CASE("BotDungeonRoute::GoesOnTo takes the next route pulls the gather's bound holds", "[BotDungeonRoute]")
{
    Row carried = R(2825, 8, 5, 0, 50, 7);
    carried.IntoBoss = 7;
    Routes const routes = Build({ R(2825, 8, 1, 0, 10, 7), R(2825, 8, 1, 1, 11, 7), R(2825, 8, 2, 0, 20, 7), R(2825, 8, 2, 1, 21, 7), R(2825, 8, 3, 0, 30, 7),
        carried, R(2825, 8, 6, 0, 60, 9) });
    Route const& route = *routes.at({ 2825, 8, 0 });
    auto const all = [](uint64) { return true; };
    auto const near = [](Pull const&, std::vector<uint64> const&) { return true; };

    // In route order after the gather's last pull, whole, up to the bound; the first that does not fit ends it.
    CHECK(GoesOnTo(route, 24, { 11, 10 }, 10, all, near) == std::vector<uint64>{ 20, 21, 30 });
    CHECK(GoesOnTo(route, 24, { 10, 11 }, 4, all, near) == std::vector<uint64>{ 20, 21 });
    CHECK(GoesOnTo(route, 24, { 10, 11 }, 3, all, near).empty());
    CHECK(GoesOnTo(route, 24, { 10, 11 }, 0, all, near).empty());
    // Only living creatures count, a dead pull is passed over.
    CHECK(GoesOnTo(route, 24, { 10, 11 }, 3, [](uint64 spawn) { return spawn != 20 && spawn != 21; }, near) == std::vector<uint64>{ 30 });
    // One that does not join ends it, asked with what the gather holds by then.
    CHECK(GoesOnTo(route, 24, { 10, 11 }, 10, all, [](Pull const& pull, std::vector<uint64> const& gather)
        { return pull.Number != 3 || gather.size() != 4; }) == std::vector<uint64>{ 20, 21 });
    // A pull carried into a boss and one behind another boss are never taken; no spawn on the route, nothing to go on from.
    CHECK(GoesOnTo(route, 24, { 30 }, 10, all, near).empty());
    CHECK(GoesOnTo(route, 24, { 50 }, 10, all, near).empty());
    CHECK(GoesOnTo(route, 24, { 99 }, 10, all, near).empty());
}

TEST_CASE("BotDungeonRoute::WithoutWalkedPast leaves the creatures off the route out of a gather", "[BotDungeonRoute]")
{
    Routes const routes = Build({ R(2825, 8, 21, 0, 71, 244100), R(2825, 8, 21, 1, 72, 244100) });
    Route const& route = *routes.at({ 2825, 8, 0 });
    auto const none = [](uint64) { return false; };

    CHECK(WithoutWalkedPast(&route, { 79, 72, 80, 71 }, none) == std::vector<uint64>{ 72, 71 });
    // One off the route that the party fights, or an encounter boss, stays in its place.
    CHECK(WithoutWalkedPast(&route, { 79, 72, 80, 71 }, [](uint64 spawn) { return spawn == 80; }) == std::vector<uint64>{ 72, 80, 71 });
    CHECK(WithoutWalkedPast(&route, { 79, 80 }, none).empty());
    CHECK(WithoutWalkedPast(nullptr, { 79, 72 }, none) == std::vector<uint64>{ 79, 72 });
}

TEST_CASE("BotDungeonRoute::Compose adds and leaves out packs of a run's route", "[BotDungeonRoute]")
{
    Row carried = R(2825, 8, 14, 0, 40, 241812);
    carried.IntoBoss = 241812;
    Routes const routes = Build({ R(2825, 8, 1, 0, 10, 241812), R(2825, 8, 1, 1, 11, 241812), R(2825, 8, 2, 0, 20, 241812), carried,
        R(2825, 8, 16, 0, 60, 244100), R(2825, 8, 17, 0, 70, 244100) });
    Route const& base = *routes.at({ 2825, 8, 0 });
    auto const numbers = [](Route const& route)
    {
        std::vector<uint32> out;
        for (Pull const& pull : route.Pulls)
            out.push_back(pull.Number);
        return out;
    };

    CHECK(numbers(Compose(base, {}, {}, 24)) == std::vector<uint32>{ 1, 2, 14, 16, 17 });

    Route const before = Compose(base, { { 1001, 0, 17, 244100, { 90, 91 } } }, {}, 24);
    CHECK(numbers(before) == std::vector<uint32>{ 1, 2, 14, 16, 1001, 17 });
    CHECK(before.Holds(90));
    CHECK(before.PullOfSpawn(91)->Added);
    CHECK(before.PullOfSpawn(91)->Place() == 16);
    CHECK(before.PullOfSpawn(70)->Number == 17);

    // The last pull before a boss comes before the pulls carried into it, or after the boss's own ones.
    CHECK(numbers(Compose(base, { { 1001, 0, 0, 241812, { 90 } } }, {}, 24)) == std::vector<uint32>{ 1, 2, 1001, 14, 16, 17 });
    CHECK(numbers(Compose(base, { { 1001, 0, 0, 244100, { 90 } } }, {}, 24)) == std::vector<uint32>{ 1, 2, 14, 16, 17, 1001 });

    Route const into = Compose(base, { { 1001, 2, 0, 241812, { 90 } } }, {}, 24);
    CHECK(numbers(into) == std::vector<uint32>{ 1, 2, 14, 16, 17 });
    CHECK(into.PullOfSpawn(90)->Spawns == std::vector<uint64>{ 20, 90 });

    // A pull left out is gone; a spawn the party left behind moves to its new place.
    CHECK(numbers(Compose(base, {}, { 20, 10 }, 24)) == std::vector<uint32>{ 1, 14, 16, 17 });
    Route const moved = Compose(base, { { 1001, 0, 17, 244100, { 20 } } }, { 11 }, 24);
    CHECK(numbers(moved) == std::vector<uint32>{ 1, 14, 16, 1001, 17 });
    CHECK_FALSE(moved.Holds(11));
}

TEST_CASE("BotDungeonRoute::WithoutCarry fights a carried pull where it stands", "[BotDungeonRoute]")
{
    Row carried = R(2825, 8, 22, 0, 79, 244100);
    carried.IntoBoss = 244100;
    Routes const routes = Build({ R(2825, 8, 21, 0, 71, 244100), carried });
    Route const route = WithoutCarry(*routes.at({ 2825, 8, 0 }));
    auto const open = [](uint32) { return false; };

    CHECK(CarriedInto(route.Pulls.back(), 24) == 0);
    CHECK(route.Holds(79));
    CHECK(WithoutCarried(&route, { 71, 79 }, 24, open) == std::vector<uint64>{ 71, 79 });
    CHECK(WithoutCarried(routes.at({ 2825, 8, 0 }).get(), { 71, 79 }, 24, open) == std::vector<uint64>{ 71 });
}

TEST_CASE("BotDungeonRoute::PullsToFight ends the carry a walk has no way round", "[BotDungeonRoute]")
{
    // The Hoardmonger's two carried pulls: the way to an offering behind the first one leads through it.
    Row first = R(2825, 8, 13, 0, 11000564, 241812);
    first.IntoBoss = 241812;
    first.KeyMin = 20;
    Row second = R(2825, 8, 14, 0, 11000557, 241812);
    second.IntoBoss = 241812;
    second.KeyMin = 4;
    Routes const routes = Build({ R(2825, 8, 12, 0, 11000603, 241812), first, second });
    Route const& route = *routes.at({ 2825, 8, 0 });

    CHECK(PullsToFight(route, 24, {}).empty());
    CHECK(PullsToFight(route, 24, { { 11000564, 241812 } }) == std::set<uint32>{ 13 });
    // Fought where it stands, it is no carried pull any more; the other one still waits.
    Route const after = WithoutCarry(route, { 13 });
    CHECK(CarriedInto(*after.PullOfSpawn(11000564), 24) == 0);
    CHECK(CarriedInto(*after.PullOfSpawn(11000557), 24) == 241812);
    CHECK(PullsToFight(after, 24, { { 11000564, 241812 } }) == std::set<uint32>{ 14 });
    // A creature beside the carry, or a pull deferred behind it, waits until none of that carry is left.
    CHECK(PullsToFight(route, 24, { { 77, 241812 } }) == std::set<uint32>{ 13, 14 });
    CHECK(PullsToFight(route, 24, { { 11000603, 241812 } }) == std::set<uint32>{ 13, 14 });
    CHECK(PullsToFight(WithoutCarry(route), 24, { { 77, 241812 } }).empty());
}

TEST_CASE("BotDungeonRoute::WithoutCarried and CarryIsNext leave a carried pull for its boss", "[BotDungeonRoute]")
{
    Row carried = R(2825, 8, 22, 0, 79, 244100);
    carried.IntoBoss = 244100;
    carried.KeyMin = 21;
    Row beside = carried;
    beside.Ordinal = 1;
    beside.SpawnId = 80;
    Routes const routes = Build({ R(2825, 8, 21, 0, 71, 244100), carried, beside, R(2825, 8, 23, 0, 90, 246404) });
    Route const& route = *routes.at({ 2825, 8, 0 });
    auto const no = [](uint32) { return false; };
    auto const yes = [](uint32) { return true; };

    CHECK(WithoutCarried(&route, { 71, 79, 80, 5 }, 24, no) == std::vector<uint64>{ 71, 5 });
    CHECK(WithoutCarried(&route, { 71, 79, 80, 5 }, 20, no) == std::vector<uint64>{ 71, 79, 80, 5 });
    CHECK(WithoutCarried(&route, { 71, 79 }, 24, yes) == std::vector<uint64>{ 71, 79 });
    CHECK(WithoutCarried(nullptr, { 71, 79 }, 24, no) == std::vector<uint64>{ 71, 79 });

    CHECK_FALSE(CarryIsNext(route, 244100, 24, [](uint64 spawn) { return spawn == 71 || spawn == 79; }));
    CHECK(CarryIsNext(route, 244100, 24, [](uint64 spawn) { return spawn != 71; }));
    CHECK(CarryIsNext(route, 244100, 24, [](uint64 spawn) { return spawn == 90; }));
}

TEST_CASE("BotDungeonRoute::Build keeps the named routes of a difficulty apart", "[BotDungeonRoute]")
{
    Row named = R(2825, 8, 1, 0, 20, 241812);
    named.Route = 1;
    Row second = R(2825, 8, 2, 0, 11, 241812);
    second.Route = 1;
    uint32 dropped = 99;
    Routes const routes = Build({ named, R(2825, 8, 1, 0, 11, 241812), second, R(2825, 8, 1, 1, 12, 241812) }, &dropped);

    CHECK(dropped == 0);
    REQUIRE(routes.size() == 2);
    CHECK(routes.at({ 2825, 8, 0 })->Pulls.size() == 1);
    Route const& other = *routes.at({ 2825, 8, 1 });
    REQUIRE(other.Pulls.size() == 2);
    CHECK(other.PullOfSpawn(11)->Number == 2);
    CHECK_FALSE(other.Holds(12));
}

TEST_CASE("BotDungeonRoute::RouteFor gives the tank specialization's route, else the guide's own", "[BotDungeonRoute]")
{
    auto const nobody = [](uint32) { return false; };
    std::vector<Named> const routes{ { 1, "first", 250 }, { 2, "second", 104 }, { 3, "third", 0 } };
    CHECK(RouteFor(routes, 250, nobody) == 1);
    CHECK(RouteFor(routes, 104, nobody) == 2);
    CHECK(RouteFor(routes, 268, nobody) == 0);
    CHECK(RouteFor(routes, 0, nobody) == 0);
    CHECK(RouteFor({}, 250, nobody) == 0);
}

TEST_CASE("BotDungeonRoute::RouteFor takes the quickest route the party can walk", "[BotDungeonRoute]")
{
    auto const nobody = [](uint32) { return false; };
    auto const rogue = [](uint32 spell) { return spell == 114018; };
    std::vector<Named> const routes{ { 1, "slow", 250, 1900, {} }, { 2, "quick", 250, 1800, { { 114018 } } }, { 3, "unknown", 250, 0, {} }, { 4, "other", 104, 100, {} } };
    CHECK(RouteFor(routes, 250, rogue) == 2);
    CHECK(RouteFor(routes, 250, nobody) == 1);
    // One of the spells opens a passage; each passage needs its own.
    CHECK(RouteFor({ { 5, "either", 250, 10, { { 1, 114018 } } } }, 250, rogue) == 5);
    CHECK(RouteFor({ { 5, "both", 250, 10, { { 1 }, { 114018 } } } }, 250, rogue) == 0);
    // A passage nothing opens beforehand.
    CHECK(RouteFor({ { 5, "closed", 250, 10, { {} } } }, 250, rogue) == 0);
    // Without projections the first.
    CHECK(RouteFor({ { 7, "a", 250 }, { 8, "b", 250 } }, 250, nobody) == 7);
    CHECK(RouteFor({ { 7, "a", 250 }, { 8, "b", 250, 5, {} } }, 250, nobody) == 8);
}

TEST_CASE("BotDungeonRoute::PullsToTry walks to an earlier pull out of range before a later one is taken", "[BotDungeonRoute]")
{
    using Tries = std::vector<std::size_t>;
    // After a run back the next pull waits 233 yd away and the one behind it 120 yd.
    CHECK(PullsToTry({ { 233.0f, false }, { 120.0f, false } }, 200.0f, 60.0f, 2) == Tries{ 0, 1 });
    CHECK(PullsToTry({ { 40.0f, false }, { 90.0f, false }, { 50.0f, false } }, 200.0f, 60.0f, 2) == Tries{ 0, 1 });
    // None in range: the guide's walk leads on. A far pull behind the last one tried is not asked.
    CHECK(PullsToTry({ { 233.0f, false }, { 250.0f, false } }, 200.0f, 60.0f, 2).empty());
    CHECK(PullsToTry({ { 40.0f, false }, { 250.0f, false } }, 200.0f, 60.0f, 2) == Tries{ 0 });
    // A pull the run added is taken where it is near, never walked back to.
    CHECK(PullsToTry({ { 90.0f, true }, { 120.0f, false } }, 200.0f, 60.0f, 2) == Tries{ 1 });
    CHECK(PullsToTry({ { 50.0f, true }, { 120.0f, false } }, 200.0f, 60.0f, 2) == Tries{ 0, 1 });
}
