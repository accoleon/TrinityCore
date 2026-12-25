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
#include "BotStrikeOrder.h"
#include <set>

namespace
{
    using namespace BotStrikeOrder;

    constexpr uint32 SPIRIT = 245855, MATRIARCH = 241808, GATHERER = 241813, TENDER = 241814;

    struct Fight
    {
        BotStrikeOrder::Order Plan;
        Progress At;
        std::set<uint32> Lives{ MATRIARCH, GATHERER, TENDER };
        std::set<uint32> Near{ MATRIARCH, GATHERER, TENDER };

        uint32 Next(uint32 elapsedMs, bool onLives = true)
        {
            return Advance(Plan, At, elapsedMs, onLives, [this](uint32 entry) { return Lives.count(entry) != 0; }, [this](uint32 entry) { return Near.count(entry) != 0; });
        }
    };
}

TEST_CASE("BotStrikeOrder: a member turns when its step has lasted or its kind is dead", "[bots][strike]")
{
    Fight fight{ { 1, 8, { { GATHERER, 30000 }, { MATRIARCH, 20000 }, { TENDER, 5000 } } }, {} };
    CHECK(fight.Next(0) == GATHERER);
    CHECK(fight.Next(29000) == GATHERER);
    CHECK(fight.Next(1000) == MATRIARCH);
    // The kind's death ends its step before its time, and the step never comes back.
    fight.Lives.erase(MATRIARCH);
    fight.Near.erase(MATRIARCH);
    CHECK(fight.Next(500) == TENDER);
    // The last step lasts for as long as the kind lives.
    CHECK(fight.Next(60000) == TENDER);
    fight.Lives.erase(TENDER);
    fight.Near.erase(TENDER);
    CHECK(fight.Next(500) == 0);
}

TEST_CASE("BotStrikeOrder: a kind on its way to the stack keeps its step", "[bots][strike]")
{
    Fight fight{ { 1, 8, { { TENDER, 10000 }, { GATHERER, 10000 } } }, {} };
    fight.Near.erase(TENDER);
    CHECK(fight.Next(0) == GATHERER);
    CHECK(fight.At.At == 0);
    fight.Near.insert(TENDER);
    CHECK(fight.Next(500) == TENDER);
}

TEST_CASE("BotStrikeOrder: a summoner's steps are behind a member that struck it", "[bots][strike]")
{
    Fight fight{ { 1, 8, { { SPIRIT, 10000 }, { GATHERER, 7000 }, { SPIRIT, 11000 }, { TENDER, 15000 }, { GATHERER, 20000 } } }, {} };
    Past(fight.Plan, fight.At, SPIRIT);
    CHECK(fight.At.At == 3);
    Past(fight.Plan, fight.At, SPIRIT);
    CHECK(fight.At.At == 3);
    CHECK(fight.Next(0) == TENDER);
    CHECK(Ahead(fight.Plan, fight.At) == std::vector<uint32>{ TENDER, GATHERER });
}

TEST_CASE("BotStrikeOrder: another gather or a fight long over begins the order anew", "[bots][strike]")
{
    BotStrikeOrder::Order const first{ 1, 8, { { GATHERER, 30000 }, { MATRIARCH, 20000 } } };
    BotStrikeOrder::Order const second{ 9, 11, { { TENDER, 30000 } } };
    Progress progress;
    CHECK(Begin(first, progress, 1000) == 0);
    progress.At = 1;
    CHECK(Begin(first, progress, 1500) == 500);
    CHECK(progress.At == 1);
    CHECK(Begin(first, progress, 1500 + GAP_MS + 1) == 0);
    CHECK(progress.At == 0);
    progress.At = 1;
    CHECK(Begin(second, progress, 8000) == 0);
    CHECK(progress.At == 0);
}

TEST_CASE("BotStrikeOrder: a step to the death goes on past its time while its creature lives, twice as long at most", "[bots][strike]")
{
    Fight fight{ { 1, 5, { { TENDER, 20000, true }, { GATHERER, 15000 } } }, {} };
    CHECK(fight.Next(0) == TENDER);
    CHECK(fight.Next(25000) == TENDER);
    CHECK(fight.Next(500, false) == GATHERER);      // another Tender lives, the one it struck does not
    Fight slow{ { 1, 5, { { TENDER, 20000, true }, { GATHERER, 15000 } } }, {} };
    CHECK(slow.Next(39000) == TENDER);
    CHECK(slow.Next(1000) == GATHERER);
}

TEST_CASE("BotStrikeOrder: a creature that renews its shield is struck past its step's time", "[bots][strike]")
{
    auto const next = [](Fight& fight, uint32 elapsedMs, bool renewsWard, bool onLives = true)
    {
        return Advance(fight.Plan, fight.At, elapsedMs, onLives, [&fight](uint32 entry) { return fight.Lives.count(entry) != 0; },
            [&fight](uint32 entry) { return fight.Near.count(entry) != 0; }, renewsWard);
    };
    Fight warded{ { 1, 8, { { GATHERER, 15000 }, { MATRIARCH, 20000 } } }, {} };
    CHECK(next(warded, 0, true) == GATHERER);
    CHECK(next(warded, 29000, true) == GATHERER);
    CHECK(next(warded, 1000, true) == MATRIARCH);
    // Without a shield, or once the one struck is dead, the step's own time holds.
    Fight plain{ { 1, 8, { { GATHERER, 15000 }, { MATRIARCH, 20000 } } }, {} };
    CHECK(next(plain, 15000, false) == MATRIARCH);
    Fight dead{ { 1, 8, { { GATHERER, 15000 }, { MATRIARCH, 20000 } } }, {} };
    CHECK(next(dead, 15000, true, false) == MATRIARCH);
}
