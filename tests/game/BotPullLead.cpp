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
#include "BotPullLead.h"

using namespace BotPullLead;

TEST_CASE("Pull lead: the puller stands for a healer that lost it", "[botpulllead]")
{
    View view{ .Healer = true, .HealerYd = 30.0f, .ApartYdS = 9.0f };
    CHECK_FALSE(Waits(view));
    view.Hurt = true;
    CHECK(Waits(view));
    // a healer that closes up is not waited for at the same distance
    view.ApartYdS = -2.0f;
    CHECK_FALSE(Waits(view));
    view.HealerYd = 37.0f;
    CHECK(Waits(view));
    view.Hurt = false;
    CHECK_FALSE(Waits(view));
    view.HealerYd = 49.0f;
    CHECK(Waits(view));
    // near, and it stands for a cast while the puller runs
    view.HealerYd = 27.0f;
    view.ApartYdS = 27.0f;
    CHECK_FALSE(Waits(view));
    view.HealerYd = 91.0f;
    CHECK_FALSE(Waits(view));
    view.HealerYd = 49.0f;
    view.Healer = false;
    CHECK_FALSE(Waits(view));
}

TEST_CASE("Pull lead: the wait ends with the healer near, with its time, or with the puller hurt", "[botpulllead]")
{
    View view{ .Healer = true, .Waiting = true, .HealerYd = 27.0f, .WaitMs = 2000 };
    CHECK(Waits(view));
    view.HealerYd = 25.0f;
    CHECK_FALSE(Waits(view));
    view.HealerYd = 60.0f;
    view.WaitMs = WAIT_MS;
    CHECK_FALSE(Waits(view));
    view.WaitMs = 2000;
    view.WaitsMs = WAITS_MS - 2000;
    CHECK_FALSE(Waits(view));
    view.WaitsMs = 0;
    view.PullerPct = 50.0f;
    CHECK_FALSE(Waits(view));
}

TEST_CASE("Pull lead: after a wait the puller walks, and the last yards to the stand are walked", "[botpulllead]")
{
    View view{ .Healer = true, .HealerYd = 60.0f, .Hurt = true, .WaitsMs = 6000, .SinceMs = 1000 };
    CHECK_FALSE(Waits(view));
    view.SinceMs = AGAIN_MS;
    CHECK(Waits(view));
    view.StandYd = 20.0f;
    CHECK_FALSE(Waits(view));
    view.StandYd = 40.0f;
    CHECK(Waits(view));
    CHECK(SpendsSpeed(20.0f));
    CHECK_FALSE(SpendsSpeed(30.0f));
}
