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
#include "BotForcesRules.h"
#include <cmath>

using namespace BotForcesRules;

namespace
{
    /// Places on one line, by their yards along it: the party, the stops, the pack.
    Way Line(std::vector<double> at)
    {
        return [at = std::move(at)](std::size_t a, std::size_t b) { return std::fabs(at[a] - at[b]); };
    }

    Pack Of(uint32 forces, uint32 section, double fightSec)
    {
        Pack pack;
        pack.Forces = forces;
        pack.Section = section;
        pack.FightSec = fightSec;
        pack.Fits = true;
        return pack;
    }
}

TEST_CASE("BotForcesRules::Reading compares what the run will have with its need", "[BotForcesRules]")
{
    CHECK(Reading{ 100, 729, 594, 35 }.Short() == 0);
    CHECK(Reading{ 100, 729, 594, 35 }.Surplus() == 0);
    CHECK(Reading{ 100, 729, 587, 35 }.Short() == 7);
    CHECK(Reading{ 100, 729, 604, 35 }.Surplus() == 10);
    // Nothing is short once the need is had.
    CHECK(Reading{ 730, 729, 0, 0 }.Short() == 0);
}

TEST_CASE("BotForcesRules::PlaceOf fetches a pack where the party passes it", "[BotForcesRules]")
{
    std::vector<Stop> const stops{ { 0, false }, { 0, false }, { 0, true } };

    // Ahead, between the two pulls: no way added.
    Place const ahead = PlaceOf(Of(7, 0, 20.0), stops, Line({ 0, 70, 210, 280, 140 }), 7.0, 350.0);
    CHECK(ahead.Possible);
    CHECK(ahead.Before == 1);
    CHECK_FALSE(ahead.Joins);
    CHECK(ahead.CostSec == Catch::Approx(20.0));
    // Behind: there and back, before the party goes farther.
    Place const behind = PlaceOf(Of(7, 0, 20.0), stops, Line({ 0, 70, 210, 280, -70 }), 7.0, 350.0);
    CHECK(behind.Before == 0);
    CHECK(behind.CostSec == Catch::Approx(40.0));
    // Past the last boss: before it, never after.
    CHECK(PlaceOf(Of(7, 0, 20.0), stops, Line({ 0, 70, 210, 280, 350 }), 7.0, 350.0).Before == 2);
    // Too long a walk from everywhere.
    Place const far = PlaceOf(Of(7, 0, 20.0), stops, Line({ 0, 70, 210, 280, 900 }), 7.0, 350.0);
    CHECK_FALSE(far.Possible);
    CHECK(far.Far);
}

TEST_CASE("BotForcesRules::PlaceOf keeps a pack in its part of the route and out of other areas", "[BotForcesRules]")
{
    std::vector<Stop> const stops{ { 0, false }, { 0, true }, { 1, false }, { 1, true } };
    // On the way to the first boss by the navmesh, but of the second part: a door is between.
    Place const later = PlaceOf(Of(7, 1, 20.0), stops, Line({ 0, 70, 140, 210, 280, 35 }), 7.0, 350.0);
    CHECK(later.Possible);
    CHECK(later.Before == 2);
    // The second part is reached by a portal only: a pack of the first is fetched before it.
    std::vector<double> const at{ 0, 70, 140, 0, 70, 140 };
    auto const portal = [&](std::size_t a, std::size_t b) { return (a == 3 || a == 4) != (b == 3 || b == 4) ? NO_WAY : std::fabs(at[a] - at[b]); };
    CHECK(PlaceOf(Of(7, 0, 20.0), stops, portal, 7.0, 350.0).Before == 1);
    // With only the second part left there is no way to it.
    std::vector<Stop> const last{ { 1, false }, { 1, true } };
    auto const none = [](std::size_t a, std::size_t b) { return a == 3 || b == 3 ? NO_WAY : 10.0; };
    Place const gone = PlaceOf(Of(7, 0, 20.0), last, none, 7.0, 350.0);
    CHECK_FALSE(gone.Possible);
    CHECK_FALSE(gone.Far);
    // In and back out where the way on is no walk.
    CHECK(Detour([](std::size_t a, std::size_t b) { return a == 0 && b == 3 ? 30.0 : NO_WAY; }, 0, 3, 1) == Catch::Approx(60.0));
}

TEST_CASE("BotForcesRules::PlaceOf joins a pull whose fight it lengthens least, and counts danger", "[BotForcesRules]")
{
    std::vector<Stop> const stops{ { 0, false }, { 0, false }, { 0, true } };
    Way const way = Line({ 0, 70, 140, 280, 75 });
    Pack pack = Of(7, 0, 20.0);
    pack.Joins = { { 0, 6.0, true }, { 1, 4.0, false } };
    Place const joined = PlaceOf(pack, stops, way, 7.0, 350.0);
    CHECK(joined.Joins);
    CHECK(joined.Before == 0);
    CHECK(joined.FightSec == Catch::Approx(6.0));
    // The party does not live through both: apart.
    pack.Joins = { { 0, 6.0, false } };
    CHECK_FALSE(PlaceOf(pack, stops, way, 7.0, 350.0).Joins);
    // A linked pack comes with its pull either way.
    pack.Linked = true;
    Place const linked = PlaceOf(pack, stops, way, 7.0, 350.0);
    CHECK(linked.Joins);
    CHECK(linked.CostSec >= DEADLY_SEC);
    // Damage the healing needs longer for than the fight lasts costs the rest.
    Pack hurts = Of(7, 0, 20.0);
    hurts.LostSec = 32.0;
    CHECK(PlaceOf(hurts, stops, way, 7.0, 350.0).CostSec == Catch::Approx(32.0));
}

TEST_CASE("BotForcesRules::Cover takes the cheapest packs that reach the need", "[BotForcesRules]")
{
    std::vector<Candidate> const items{ { 5, 30.0 }, { 15, 45.0 }, { 18, 41.0 }, { 0, 0.0 } };
    CHECK(Cover(items, 0).empty());
    CHECK(Cover(items, 4) == std::vector<std::size_t>{ 0 });
    CHECK(Cover(items, 7) == std::vector<std::size_t>{ 2 });
    CHECK(Cover(items, 20) == std::vector<std::size_t>{ 0, 2 });
    CHECK(Cover(items, 24) == std::vector<std::size_t>{ 1, 2 });
    CHECK(Cover(items, 38).size() == 3);
    CHECK(Cover(items, 39).empty());
}

TEST_CASE("BotForcesRules::Reading keeps a reserve before a pack is left out", "[BotForcesRules]")
{
    Reading now;
    now.Need = 729;
    now.Have = 165;
    now.Pulls = 529;
    now.Bosses = 35;
    CHECK(now.Surplus() == 0);
    CHECK(now.Spare() == 0);
    now.Pulls += RESERVE;
    CHECK(now.Surplus() == RESERVE);
    CHECK(now.Spare() == 0);
    // A creature off the route that was fought on the way.
    now.Have += 25;
    CHECK(now.Spare() == 25);
}

TEST_CASE("BotForcesRules::LeaveOut spends the surplus on the packs that save the most", "[BotForcesRules]")
{
    std::vector<Candidate> const items{ { 5, 7.0 }, { 15, 29.0 }, { 18, 25.0 }, { 23, 42.0 }, { 2, 3.0 } };
    CHECK(LeaveOut(items, 0).empty());
    CHECK(LeaveOut(items, 4).empty());
    CHECK(LeaveOut(items, 17) == std::vector<std::size_t>{ 1 });
    CHECK(LeaveOut(items, 38) == std::vector<std::size_t>{ 1, 3 });
    CHECK(LeaveOut({ { 20, 50.0 } }, 19).empty());
}

TEST_CASE("BotForcesRules::Ways chains short walks", "[BotForcesRules]")
{
    Edges const edges{ { { 0, 1 }, 10.0 }, { { 1, 2 }, 10.0 }, { { 0, 2 }, 50.0 }, { { 2, 3 }, NO_WAY } };
    std::vector<double> const ways = Ways(4, edges, 0);
    CHECK(ways[2] == Catch::Approx(20.0));
    CHECK(ways[3] == NO_WAY);
    CHECK(Ways(4, edges, 0, [](std::size_t a, std::size_t b) { return a == 1 && b == 2; })[2] == Catch::Approx(50.0));
}

TEST_CASE("BotForcesRules::WayRest: the first pack fought may open the way, the others leave the pull", "[BotForcesRules]")
{
    // Nobody fights yet: all stay.
    CHECK(WayRest({ { 0, false }, { 0, false }, { 1, false } }).empty());
    CHECK(WayRest({ { 0, false }, { 1, true }, { 1, false }, { 0, false } }) == std::vector<std::size_t>{ 0, 3 });
    CHECK(WayRest({ { 0, true }, { 1, true } }).empty());
    CHECK(WayRest({ { 0, true }, { 0, false } }).empty());
    CHECK(WayRest({}).empty());
}
