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
#include "StaggerRules.h"

using Catch::Matchers::WithinAbs;

namespace
{
    // The logged Brewmaster at a +24 keystone: 2520 agility, Stagger's 113 with Shuffle (243%) and one rank of High
    // Tolerance (10%), creatures with armor constant 3430 x 1.321, Zen State. The expected shares are the log's.
    StaggerRules::Hit LoggedHit(double missingHealth, bool reducedByArmor = true)
    {
        StaggerRules::Hit hit;
        hit.Agility = 2520.0;
        hit.RatingPct = 113.0 * 3.43 * 1.1;
        hit.ArmorConstant = 3430.0 * 1.321;
        hit.ZenState = true;
        hit.MissingHealth = missingHealth;
        hit.ReducedByArmor = reducedByArmor;
        hit.UnarmoredPct = 58.0;
        return hit;
    }

    double Ratio(double share) { return share / (1.0 - share); }
}

TEST_CASE("Stagger share of a swing", "[Stagger]")
{
    CHECK_THAT(StaggerRules::Share(LoggedHit(0.0)), WithinAbs(0.7033, 0.001));
    // staggered / not staggered, by missing health
    CHECK_THAT(Ratio(StaggerRules::Share(LoggedHit(0.130))), WithinAbs(2.617, 0.005));
    CHECK_THAT(Ratio(StaggerRules::Share(LoggedHit(0.267))), WithinAbs(2.878, 0.005));
    CHECK_THAT(Ratio(StaggerRules::Share(LoggedHit(0.418))), WithinAbs(3.164, 0.005));
}

TEST_CASE("Stagger share without Shuffle", "[Stagger]")
{
    StaggerRules::Hit hit = LoggedHit(0.0);
    hit.RatingPct = 113.0 * 1.1;
    CHECK_THAT(StaggerRules::Share(hit), WithinAbs(0.409, 0.001));
}

TEST_CASE("Stagger share of a hit armor does not reduce", "[Stagger]")
{
    CHECK_THAT(StaggerRules::Share(LoggedHit(0.0, false)), WithinAbs(0.408, 0.001));
    CHECK_THAT(StaggerRules::Share(LoggedHit(0.0, false)), WithinAbs(StaggerRules::Share(LoggedHit(0.0)) * 0.58, 1e-9));
}

TEST_CASE("Stagger share limits", "[Stagger]")
{
    StaggerRules::Hit hit = LoggedHit(0.0);
    hit.ZenState = false;
    double const full = StaggerRules::Share(hit);
    hit.MissingHealth = 0.9;
    CHECK(StaggerRules::Share(hit) == full);
    hit.ArmorConstant = 0.0;
    CHECK(StaggerRules::Share(hit) == 0.99);
    hit.Agility = 0.0;
    CHECK(StaggerRules::Share(hit) == 0.0);
}

TEST_CASE("Elevated Stagger: the pool against its average of the last five seconds", "[StaggerRules]")
{
    StaggerRules::PoolHistory pool;
    REQUIRE_FALSE(pool.IsElevated(1000, 500.0));      // no tick yet

    for (std::uint32_t t = 0; t <= 5000; t += 500)
        pool.NoteTick(1000 + t, 100.0);
    REQUIRE_FALSE(pool.IsElevated(6000, 139.0));
    REQUIRE(pool.IsElevated(6000, 140.0));

    // ticks older than the window do not count
    REQUIRE_FALSE(pool.IsElevated(20000, 1000.0));
    pool.NoteTick(20000, 1000.0);
    REQUIRE(pool.Ticks.size() == 1);
    REQUIRE_FALSE(pool.IsElevated(20100, 1200.0));

    // the clock wraps
    StaggerRules::PoolHistory wrap;
    wrap.NoteTick(0xFFFFFF00u, 100.0);
    REQUIRE(wrap.IsElevated(0x00000100u, 140.0));
}

TEST_CASE("A Shuffle grant adds to what is left, up to 15 seconds", "[Stagger]")
{
    REQUIRE(StaggerRules::ShuffleAfterGrant(0, 5000, 5000) == 5000);        // Keg Smash
    REQUIRE(StaggerRules::ShuffleAfterGrant(4200, 3000, 5000) == 7200);     // Blackout Kick with Shuffle up
    REQUIRE(StaggerRules::ShuffleAfterGrant(13000, 5000, 5000) == 15000);
    std::int32_t left = 0;
    for (int spin = 0; spin < 4; ++spin)                                    // Spinning Crane Kick: 1 s a spin, 500 ms apart
        left = StaggerRules::ShuffleAfterGrant(left - (spin ? 500 : 0), 1000, 5000);
    REQUIRE(left == 2500);
}

TEST_CASE("Staggering Strikes clears more at low health", "[Stagger]")
{
    REQUIRE(StaggerRules::StaggeringStrikes(6000.0, 750.0, 200.0, 0.0) == 45000.0);
    REQUIRE(StaggerRules::StaggeringStrikes(6000.0, 750.0, 200.0, 0.5) == 90000.0);
}

TEST_CASE("An Ox Stance charge staggers more of the hit", "[Stagger]")
{
    StaggerRules::Hit hit = LoggedHit(0.0);
    double const without = Ratio(StaggerRules::Share(hit));
    hit.OxStance = true;
    REQUIRE(Ratio(StaggerRules::Share(hit)) / without == Catch::Approx(1.4));
}
