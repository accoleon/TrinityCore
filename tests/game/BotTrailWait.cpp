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
#include "BotTrailWait.h"
#include "BotWayRules.h"

namespace
{
    using namespace BotTrailWait;

    /// A creature 45 yd behind whose run to a place farther on leads past one nobody has pulled.
    View Trailing()
    {
        View view;
        view.Carries = true;
        view.BehindYd = 45.0f;
        view.CutsOn = true;
        return view;
    }
}

TEST_CASE("Trail wait: the puller stands before a creature behind it would cut past an unpulled one", "[bottrailwait]")
{
    View view = Trailing();
    CHECK(Waits(view));
    // Its run stays clear, or leads past one already: standing keeps nothing off it.
    view.CutsOn = false;
    CHECK_FALSE(Waits(view));
    view = Trailing();
    view.CutsHere = true;
    CHECK_FALSE(Waits(view));
    // It follows in the puller's steps, or carries nothing that sets off a strike.
    view = Trailing();
    view.BehindYd = BEHIND_YD - 1.0f;
    CHECK_FALSE(Waits(view));
    view = Trailing();
    view.Carries = false;
    CHECK_FALSE(Waits(view));
}

TEST_CASE("Trail wait: the wait ends with the creature near, dead or late, and with a hurt puller", "[bottrailwait]")
{
    View view = Trailing();
    view.Waiting = true;
    view.CutsOn = false;    // the wait does not ask again
    view.WaitMs = 2000;
    CHECK(Waits(view));
    view.BehindYd = CLOSED_YD;
    CHECK_FALSE(Waits(view));
    view.BehindYd = 45.0f;
    view.WaitMs = WAIT_MS;
    CHECK_FALSE(Waits(view));
    view.WaitMs = 2000;
    view.WaitsMs = WAITS_MS - 2000;
    CHECK_FALSE(Waits(view));
    view.WaitsMs = 0;
    view.PullerPct = PULLER_PCT - 1.0f;
    CHECK_FALSE(Waits(view));
    view.PullerPct = 100.0f;
    view.Carries = false;
    CHECK_FALSE(Waits(view));
}

TEST_CASE("Trail wait: the puller walks between two waits and waits only so long a gather", "[bottrailwait]")
{
    View view = Trailing();
    view.SinceMs = AGAIN_MS - 1;
    CHECK_FALSE(Waits(view));
    view.SinceMs = AGAIN_MS;
    CHECK(Waits(view));
    view.WaitsMs = WAITS_MS;
    CHECK_FALSE(Waits(view));
}

TEST_CASE("Trail wait: a short run past a patrol counts, the same run past a creature that stands does not", "[bottrailwait]")
{
    using namespace BotWayRules;
    std::vector<Step> const run{ { 0.0f, 0.0f, 0.0f }, { 60.0f, 0.0f, 0.0f } };
    Body patrol;
    patrol.Places = { { 30.0f, 10.0f, 0.0f, 0.0f }, { 30.0f, 11.0f, 60.0f, 0.0f } };
    Body stands;
    stands.Places = { { 30.0f, 10.0f, 0.0f, 0.0f } };
    CHECK(StruckOnWay(run, 8.0f, { patrol }, 14.0f, STRUCK_SEC, PATROL_STRUCK_SEC) == 0);
    CHECK(StruckOnWay(run, 8.0f, { stands }, 14.0f, STRUCK_SEC, PATROL_STRUCK_SEC) < 0);
    CHECK(StruckOnWay(run, 8.0f, { patrol }, 14.0f, STRUCK_SEC) < 0);
}
