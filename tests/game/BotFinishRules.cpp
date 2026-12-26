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
#include "BotFinishRules.h"
#include <limits>

using namespace BotFinish;
using Catch::Approx;

namespace
{
    Hand Of(double perSec, std::vector<bool> reaches, int on = -1) { return { perSec, std::move(reaches), on }; }
}

TEST_CASE("BotFinish: as few members end a creature as it needs, the strongest first", "[bots][finish]")
{
    // 0.3M health: one member that deals 0.12M a second ends it within 4 s.
    CHECK(Plan({ { 0.3e6, 1.0, 0.0 } }, { Of(0.08e6, { true }), Of(0.12e6, { true }), Of(0.1e6, { true }) }) == std::vector<int>{ -1, 0, -1 });
    // 0.8M: two of them.
    CHECK(Plan({ { 0.8e6, 1.0, 0.0 } }, { Of(0.1e6, { true }), Of(0.12e6, { true }), Of(0.1e6, { true }) }) == std::vector<int>{ 0, 0, -1 });
    // The area damage counts where it stands in the pack.
    CHECK(Plan({ { 0.8e6, 1.0, 0.1e6 } }, { Of(0.1e6, { true }), Of(0.12e6, { true }), Of(0.1e6, { true }) }) == std::vector<int>{ -1, 0, -1 });
    // One the area damage ends at once gets nobody, nor does one that all of them do not end soon.
    CHECK(Plan({ { 0.2e6, 1.0, 0.1e6 } }, { Of(0.1e6, { true }) }) == std::vector<int>{ -1 });
    CHECK(Plan({ { 9.0e6, 1.0, 0.0 } }, { Of(0.1e6, { true }), Of(0.12e6, { true }) }) == std::vector<int>{ -1, -1 });
}

TEST_CASE("BotFinish: the hardest hitting creature is ended before the others", "[bots][finish]")
{
    std::vector<Left> const left = { { 0.3e6, 0.2, 0.0 }, { 0.35e6, 0.9, 0.0 } };
    CHECK(Plan(left, { Of(0.1e6, { true, true }) }) == std::vector<int>{ 1 });
    CHECK(Plan(left, { Of(0.1e6, { true, true }), Of(0.09e6, { true, true }) }) == std::vector<int>{ 1, 0 });
    // A member that does not reach the first takes the next.
    CHECK(Plan(left, { Of(0.1e6, { true, false }) }) == std::vector<int>{ 0 });
    // Alike in what they deal: the one with less health.
    CHECK(Plan({ { 0.3e6, 0.5, 0.0 }, { 0.2e6, 0.5, 0.0 } }, { Of(0.1e6, { true, true }) }) == std::vector<int>{ 1 });
}

TEST_CASE("BotFinish: a member stays on the creature it ends", "[bots][finish]")
{
    CHECK(Plan({ { 0.3e6, 1.0, 0.0 } }, { Of(0.12e6, { true }), Of(0.1e6, { true }, 0) }) == std::vector<int>{ -1, 0 });
}

TEST_CASE("BotFinish: the end of what is left at the damage of those who stay", "[bots][finish]")
{
    CHECK(EndSec({ 4.0e6 }, 0.4e6, 0.6) == Approx(10.0));
    // Two of 1M each share 2^0.5 times the damage on one.
    CHECK(EndSec({ 1.0e6, 1.0e6 }, 0.5e6, 0.5) == Approx(2.0e6 / (0.5e6 * std::sqrt(2.0))));
    // The rest of the larger one is struck alone.
    CHECK(EndSec({ 3.0e6, 1.0e6 }, 0.5e6, 0.5) == Approx(2.0e6 / (0.5e6 * std::sqrt(2.0)) + 4.0));
    CHECK(EndSec({}, 0.0, 0.6) == 0.0);
    CHECK(EndSec({ 1.0 }, 0.0, 0.6) == std::numeric_limits<double>::infinity());
}

TEST_CASE("BotFinish: a pack is fetched when what is left is dead before it stands at the party", "[bots][finish]")
{
    CHECK(EndsBeforePack(9.0, 5.0));
    CHECK_FALSE(EndsBeforePack(11.0, 5.0));
    CHECK_FALSE(EndsBeforePack(std::numeric_limits<double>::infinity(), 60.0));
}

TEST_CASE("BotFinish: a boss waits for what is left, not for the pack brought to him", "[bots][finish]")
{
    CHECK(BossWaits(0, 1));
    CHECK_FALSE(BossWaits(0, 0));
    CHECK_FALSE(BossWaits(3, 0));
    CHECK_FALSE(BossWaits(3, 1));
    CHECK(SettledMs(12000, true) == 0);
    CHECK(SettledMs(12000, false) == 12000);
    CHECK(SettledMs(SETTLE_LONG_MS, true) == SETTLE_LONG_MS);
}

TEST_CASE("BotFinish: the last creature of a fight does not hold the puller", "[bots][finish]")
{
    using BotFinish::EndSec;
    using BotFinish::LeavesLastOne;
    // One creature lives: nothing else is to end.
    CHECK(LeavesLastOne(EndSec({ }, 10.0, 1.0)));
    CHECK(LeavesLastOne(EndSec({ 20.0 }, 10.0, 1.0)));
    CHECK(LeavesLastOne(EndSec({ 30.0 }, 10.0, 1.0)));
    CHECK_FALSE(LeavesLastOne(EndSec({ 50.0 }, 10.0, 1.0)));
    CHECK_FALSE(LeavesLastOne(EndSec({ 5.0 }, 0.0, 1.0)));
}
