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
#include "BotDbQueue.h"
#include <atomic>
#include <chrono>
#include <thread>
#include <vector>

TEST_CASE("bot database queue: jobs run in the order given and a stop runs them all", "[Bots]")
{
    std::vector<int> ran;
    BotDbQueue queue;
    queue.Start();
    for (int i = 0; i < 1000; ++i)
        queue.Give([&ran, i] { ran.push_back(i); });
    queue.Stop();

    REQUIRE(ran.size() == 1000);
    for (int i = 0; i < 1000; ++i)
        CHECK(ran[i] == i);
}

TEST_CASE("bot database queue: a job that waits does not hold the caller", "[Bots]")
{
    std::atomic<bool> release = false;
    std::atomic<int> ran = 0;
    BotDbQueue queue;
    queue.Start();
    queue.Give([&] { while (!release) std::this_thread::sleep_for(std::chrono::milliseconds(1)); ++ran; });
    queue.Give([&] { ++ran; });
    CHECK(ran == 0);
    release = true;
    queue.Stop();
    CHECK(ran == 2);
}

TEST_CASE("bot database queue: without its thread a job runs at once", "[Bots]")
{
    int ran = 0;
    BotDbQueue queue;
    queue.Give([&] { ++ran; });
    CHECK(ran == 1);
    queue.Start();
    queue.Stop();
    queue.Give([&] { ++ran; });
    CHECK(ran == 2);
}
