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
