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

#include "BotPullJail.h"

using namespace BotPullJail;

namespace
{
    /// The puller 50 yd from a jailer's pack, its three damage dealers 60 yd behind it.
    View Ahead()
    {
        View view;
        view.LegJails = true;
        view.LegYd = 50.0f;
        view.Dealers = 3;
        return view;
    }
}

TEST_CASE("BotPullJail: a leg without a jailer has no wait", "[bots][pulljail]")
{
    View view = Ahead();
    view.LegJails = false;
    view.LegYd = 20.0f;
    view.HazardMeets = true;
    CHECK(Decide(view) == Wait::None);
}

TEST_CASE("BotPullJail: the puller walks up to the jailer's pack and waits there for two damage dealers", "[bots][pulljail]")
{
    View view = Ahead();
    CHECK(Decide(view) == Wait::None);
    CHECK_FALSE(Settles(view));
    view.LegYd = HOLD_YD;
    CHECK(Decide(view) == Wait::Party);
    view.Near = 1;
    CHECK(Decide(view) == Wait::Party);
    view.Near = 2;
    CHECK(Decide(view) == Wait::None);
    CHECK(Settles(view));
    view.Near = 0;
    view.LegYd = HOLD_YD + 5.0f;            // the jailer's patrol walks off a little
    CHECK(Decide(view) == Wait::None);
    view.Waiting = true;
    CHECK(Decide(view) == Wait::Party);
    view.LegYd = HOLD_YD;
    view.PartyMs = PARTY_MS;
    CHECK(Decide(view) == Wait::None);
}

TEST_CASE("BotPullJail: fewer than two living damage dealers are waited for as far as there are any", "[bots][pulljail]")
{
    View view = Ahead();
    view.LegYd = 30.0f;
    view.Dealers = 1;
    CHECK(Decide(view) == Wait::Party);
    view.Near = 1;
    CHECK(Decide(view) == Wait::None);
    view.Dealers = view.Near = 0;
    CHECK(Decide(view) == Wait::None);
}

TEST_CASE("BotPullJail: an instance hazard on the way holds the leg at any distance, within the gather's bound", "[bots][pulljail]")
{
    View view = Ahead();
    view.Near = 3;
    view.HazardMeets = true;
    CHECK(Decide(view) == Wait::Hazard);
    view.HeldMs = HELD_MAX_MS;
    CHECK(Decide(view) == Wait::None);
}

TEST_CASE("BotPullJail: once the jailer fights, a far creature is drawn only with the party close, else left", "[bots][pulljail]")
{
    View view;
    view.JailerFights = true;
    view.Dealers = 3;
    view.LegYd = DRAW_YD;
    CHECK(Decide(view) == Wait::None);
    view.LegYd = 36.0f;
    view.Near = 3;
    CHECK(Decide(view) == Wait::Party);
    view.Close = 2;
    CHECK(Decide(view) == Wait::None);
    view.Close = 0;
    view.PartyMs = FOLLOW_MS;
    CHECK(Decide(view) == Wait::Leave);
}

TEST_CASE("BotPullJail: once the jailer fights, a creature beyond a short walk is left at once", "[bots][pulljail]")
{
    View view;
    view.JailerFights = true;
    view.Dealers = view.Near = view.Close = 3;
    view.LegYd = WALK_ON_YD;
    CHECK(Decide(view) == Wait::None);
    view.LegYd = 55.0f;
    CHECK(Decide(view) == Wait::Leave);
}
