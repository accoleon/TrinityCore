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
#include "BotStrikeWalk.h"

using namespace BotStrikeWalk;

TEST_CASE("Strike walk: a dealer ordered on a creature out of its reach walks to it and strikes from there", "[botstrikewalk]")
{
    View view;
    CHECK(Next(view) == Step::None);
    view.Ordered = true;
    CHECK(Next(view) == Step::Walk);
    // The gather's wait point holds it: it stays where it strikes until the order ends, then goes back.
    view.Held = true;
    CHECK(Next(view) == Step::Walk);
    view.Strikes = true;
    CHECK(Next(view) == Step::Strike);
    view.Ordered = false;
    CHECK(Next(view) == Step::None);
    // Nothing holds it: its own rules fight on from there.
    view.Ordered = true;
    view.Held = false;
    CHECK(Next(view) == Step::None);
}

TEST_CASE("Strike walk: a member that is chased or hurt stays with the party", "[botstrikewalk]")
{
    View view;
    view.Ordered = true;
    view.Chased = true;
    CHECK(Next(view) == Step::None);
    view.Chased = false;
    view.HealthPct = 45.0f;
    CHECK(Next(view) == Step::None);
    // On the way already it goes on.
    view.Walking = true;
    CHECK(Next(view) == Step::Walk);
    view.HealthPct = 25.0f;
    CHECK(Next(view) == Step::None);
}

TEST_CASE("Strike walk: an area aura is carried to the thick of the pack", "[botstrikewalk]")
{
    // At the pack's rim, or with the pack out of reach: it walks in.
    CHECK(StormWalks(2, 17, false));
    CHECK(StormWalks(0, 1, false));
    // One or two more are not worth the steps.
    CHECK_FALSE(StormWalks(11, 13, false));
    CHECK_FALSE(StormWalks(0, 0, false));
    // On the way it goes on until all but one stand in reach.
    CHECK(StormWalks(11, 13, true));
    CHECK_FALSE(StormWalks(12, 13, true));
}

TEST_CASE("Strike walk: the way ends at the first look that sees the creature in reach", "[botstrikewalk]")
{
    // 34 yd off and in reach, behind a rise that hides it for the first 11 yd.
    CHECK(WalkYd(34.0f, 37.0f, [](float walked) { return walked >= 11.0f; }) == 12.0f);
    CHECK(WalkYd(34.0f, 37.0f, [](float) { return true; }) == 0.0f);
    CHECK(WalkYd(50.0f, 37.0f, [](float) { return true; }) == 13.0f);
    // Seen from nowhere on the way: up to it.
    CHECK(WalkYd(34.0f, 37.0f, [](float) { return false; }) == 34.0f);
}
