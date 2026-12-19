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
#include <random>
#include <vector>

using Trinity::RelocationNotifySchedule;

namespace
{
    // Runs the schedule over a stream of update diffs; for each phase, the clock times (end of the update) it was due.
    std::vector<std::vector<uint64>> DueTimes(uint32 period, std::vector<uint32> const& diffs)
    {
        RelocationNotifySchedule schedule;
        std::vector<std::vector<uint64>> due(period);
        uint64 now = 0;
        for (uint32 diff : diffs)
        {
            schedule.Advance(diff, period);
            now += diff;
            for (uint32 phase = 0; phase < period; ++phase)
                if (schedule.IsDue(phase))
                    due[phase].push_back(now);
        }
        return due;
    }
}

TEST_CASE("RelocationNotifySchedule: every phase is due once per period of clock time", "[relocation]")
{
    uint32 const period = 1000;
    std::mt19937 rng(1869);
    std::uniform_int_distribution<uint32> diffOf(0, 120);
    std::vector<uint32> diffs;
    uint64 total = 0;
    while (total < 100 * period)
    {
        diffs.push_back(diffOf(rng));
        total += diffs.back();
    }

    std::vector<std::vector<uint64>> due = DueTimes(period, diffs);
    for (uint32 phase = 0; phase < period; ++phase)
    {
        // the clock passes each phase once per period: at times phase, phase + period, ... (phase 0 at period, 2 period, ...)
        uint64 first = phase == 0 ? period : phase;
        uint64 expected = total >= first ? (total - first) / period + 1 : 0;
        REQUIRE(due[phase].size() == expected);
        // the update that passes the phase is the one due: never earlier than the crossing, at most one diff later
        for (std::size_t k = 0; k < due[phase].size(); ++k)
        {
            uint64 crossing = first + k * period;
            REQUIRE(due[phase][k] >= crossing);
            REQUIRE(due[phase][k] < crossing + 121);
        }
    }
}

TEST_CASE("RelocationNotifySchedule: a flagged object waits at most one period", "[relocation]")
{
    uint32 const period = 1000;
    std::vector<uint32> diffs(5000, 17);
    std::vector<std::vector<uint64>> due = DueTimes(period, diffs);
    for (uint32 phase = 0; phase < period; ++phase)
        for (std::size_t k = 1; k < due[phase].size(); ++k)
            REQUIRE(due[phase][k] - due[phase][k - 1] <= period + 17);
}

TEST_CASE("RelocationNotifySchedule: a diff of a period or more makes every phase due, a zero diff none", "[relocation]")
{
    RelocationNotifySchedule schedule;
    schedule.Advance(1000, 1000);
    for (uint32 phase = 0; phase < 1000; ++phase)
        REQUIRE(schedule.IsDue(phase));
    schedule.Advance(0, 1000);
    for (uint32 phase = 0; phase < 1000; ++phase)
        REQUIRE_FALSE(schedule.IsDue(phase));
    schedule.Advance(5000, 1000);
    REQUIRE(schedule.IsDue(0));
    REQUIRE(schedule.IsDue(999));
}

TEST_CASE("RelocationNotifySchedule: a changed period keeps the clock inside it", "[relocation]")
{
    RelocationNotifySchedule schedule;
    schedule.Advance(900, 1000);
    schedule.Advance(10, 400);   // clock 900 % 400 = 100 -> window (100, 110]
    CHECK(schedule.IsDue(105));
    CHECK_FALSE(schedule.IsDue(100));
    CHECK_FALSE(schedule.IsDue(111));
}

TEST_CASE("RelocationNotifySchedule: GUID counters spread evenly over the period", "[relocation]")
{
    uint32 const period = 1000;
    uint32 const slots = 20;
    std::vector<uint32> perSlot(slots);
    for (uint64 counter = 1; counter <= 20000; ++counter)
    {
        uint32 phase = RelocationNotifySchedule::PhaseOf(counter, period);
        REQUIRE(phase < period);
        ++perSlot[phase * slots / period];
    }
    // 1000 per 50 ms slot on average; no slot gets more than a quarter above it
    for (uint32 n : perSlot)
        CHECK(n < 1250);
}
