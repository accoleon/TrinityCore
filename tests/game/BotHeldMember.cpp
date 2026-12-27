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
#include "BotHeldMember.h"
#include "BotPullJail.h"
#include <string_view>

using namespace BotHeldMember;

TEST_CASE("Held member: the puller does not walk away from one", "[botheldmember]")
{
    View view{ .Draws = true, .Held = true, .PullerYd = 6.0f, .GoalYd = 20.0f };
    CHECK_FALSE(Waits(view));
    // the next creature, or the stand, lies farther off
    view.GoalYd = 60.0f;
    CHECK(Waits(view));
    // it has left it behind already
    view.GoalYd = 20.0f;
    view.PullerYd = 45.0f;
    CHECK(Waits(view));
    // no heal reaches it
    view.PullerYd = 12.0f;
    view.Reached = false;
    CHECK(Waits(view));
    view.Draws = false;
    CHECK_FALSE(Waits(view));
}

TEST_CASE("Held member: the wait goes on until it is near again", "[botheldmember]")
{
    View view{ .Draws = true, .Waiting = true, .PullerYd = 45.0f, .GoalYd = 90.0f };
    CHECK(Waits(view));
    view.PullerYd = CLOSED_YD;
    CHECK_FALSE(Waits(view));
    // a member that is only far off begins none
    view.PullerYd = 45.0f;
    view.Waiting = false;
    CHECK_FALSE(Waits(view));
}

TEST_CASE("Held member: every wait ends", "[botheldmember]")
{
    View view{ .Draws = true, .Waiting = true, .Held = true, .PullerYd = 45.0f, .WaitMs = WAIT_MS - 1 };
    CHECK(Waits(view));
    view.WaitMs = WAIT_MS;
    CHECK_FALSE(Waits(view));
    view.WaitMs = 0;
    view.WaitsMs = WAITS_MS;
    CHECK_FALSE(Waits(view));
    view.WaitsMs = 0;
    view.PullerPct = PULLER_PCT - 1.0f;
    CHECK_FALSE(Waits(view));
    CHECK(std::string_view(BotPullJail::WaitName(BotPullJail::Wait::Member)) == "member");
}

TEST_CASE("Held member: the next pull waits for one, with a bound", "[botheldmember]")
{
    CHECK_FALSE(KeepsPull(false, 0));
    CHECK(KeepsPull(true, PULL_WAIT_MS - 1));
    CHECK_FALSE(KeepsPull(true, PULL_WAIT_MS));
    CHECK_FALSE(Apart(true, APART_YD));
    CHECK(Apart(true, APART_YD + 1.0f));
    CHECK(Apart(false, 5.0f));
}
