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

#include "RelocationNotifySchedule.h"
#include "SimulationReach.h"
#include <random>

using Trinity::HeldUpdateTime;
using Trinity::RelocationNotifySchedule;
using Trinity::SimulationReach;

TEST_CASE("Simulation reach covers by the real distance to the nearest player", "[SimulationReach]")
{
    SimulationReach reach;
    Position const creature(100.0f, 0.0f, 0.0f);

    CHECK_FALSE(reach.Covers(creature)); // no player

    reach.AddPoint(Position(100.0f - SimulationReach::ACTION_DISTANCE - 0.5f, 0.0f, 0.0f));
    CHECK_FALSE(reach.Covers(creature));

    SECTION("any player is enough")
    {
        reach.AddPoint(Position(100.0f, SimulationReach::ACTION_DISTANCE - 0.5f, 0.0f));
        CHECK(reach.Covers(creature));
        reach.Clear();
        CHECK_FALSE(reach.Covers(creature));
    }

    SECTION("height counts")
    {
        reach.AddPoint(Position(100.0f, 0.0f, SimulationReach::ACTION_DISTANCE + 0.5f));
        CHECK_FALSE(reach.Covers(creature));
        reach.AddPoint(Position(100.0f, 0.0f, SimulationReach::ACTION_DISTANCE - 0.5f));
        CHECK(reach.Covers(creature));
    }
}

TEST_CASE("A near object gets each update's own time", "[SimulationReach]")
{
    HeldUpdateTime time;
    for (uint32 given : { 10u, 0u, 25u })
    {
        uint32 diff = given;
        CHECK(time.Take(diff, true));
        CHECK(diff == given);
    }
}

TEST_CASE("Held time is given whole when the object is updated again", "[SimulationReach]")
{
    HeldUpdateTime time;
    uint32 diff = 30;
    CHECK_FALSE(time.Take(diff, false));
    diff = 45;
    CHECK_FALSE(time.Take(diff, false));
    CHECK(time.GetHeld() == 75);
    diff = 10; // a player comes near
    CHECK(time.Take(diff, true));
    CHECK(diff == 85);
    CHECK(time.GetHeld() == 0);
}

TEST_CASE("No distant object loses or gains time, whatever the updates and the moves in and out of reach", "[SimulationReach]")
{
    std::mt19937 random(1914);
    std::uniform_int_distribution<uint32> diffs(0, 120);
    RelocationNotifySchedule schedule;
    std::vector<HeldUpdateTime> times(200);
    std::vector<uint64> received(times.size(), 0);
    std::vector<uint32> updates(times.size(), 0);
    uint64 clock = 0;
    uint32 longest = 0;

    for (uint32 step = 0; step < 5000; ++step)
    {
        uint32 const diff = diffs(random);
        clock += diff;
        schedule.Advance(diff, SimulationReach::DISTANT_UPDATE_PERIOD);
        for (std::size_t i = 0; i < times.size(); ++i)
        {
            bool const near = i % 2 && random() % 50 == 0;
            uint32 given = diff;
            if (times[i].Take(given, near || schedule.IsDue(schedule.PhaseOfCounter(i))))
            {
                received[i] += given;
                ++updates[i];
                longest = std::max(longest, given);
            }
            REQUIRE(received[i] + times[i].GetHeld() == clock);
        }
    }

    // one update a period, held for at most a period and the update that crosses it
    CHECK(longest <= SimulationReach::DISTANT_UPDATE_PERIOD + 120);
    CHECK(updates[0] <= clock / SimulationReach::DISTANT_UPDATE_PERIOD + 1);
    CHECK(updates[0] + 1 >= clock / SimulationReach::DISTANT_UPDATE_PERIOD);
}

TEST_CASE("An idle creature in reach is updated by every update of a server that updates its maps once per idle period", "[SimulationReach]")
{
    RelocationNotifySchedule schedule;
    for (uint32 diff : { SimulationReach::IDLE_UPDATE_PERIOD, SimulationReach::IDLE_UPDATE_PERIOD + 13, 500u })
    {
        schedule.Advance(diff, SimulationReach::IDLE_UPDATE_PERIOD);
        for (uint64 counter = 0; counter < 100; ++counter)
            CHECK(schedule.IsDue(schedule.PhaseOfCounter(counter)));
    }
}

TEST_CASE("The moment a distant creature is updated is one in which an idle one is looked at", "[SimulationReach]")
{
    std::mt19937 random(80);
    std::uniform_int_distribution<uint32> diffs(0, 90);
    RelocationNotifySchedule idle, distant;
    uint32 distantDue = 0;
    for (uint32 step = 0; step < 2000; ++step)
    {
        uint32 const diff = diffs(random);
        idle.Advance(diff, SimulationReach::IDLE_UPDATE_PERIOD);
        distant.Advance(diff, SimulationReach::DISTANT_UPDATE_PERIOD);
        for (uint64 counter = 0; counter < 50; ++counter)
            if (distant.IsDue(distant.PhaseOfCounter(counter)))
            {
                ++distantDue;
                REQUIRE(idle.IsDue(idle.PhaseOfCounter(counter)));
            }
    }
    CHECK(distantDue > 0);
}
