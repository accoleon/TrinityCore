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
#include "BotWayRules.h"
#include <cmath>

namespace
{
    using namespace BotWayRules;

    auto const Always = [](Body const&, BotPatrolRules::TrackPoint const&, Step const&) { return true; };

    Body Standing(uint64 id, float x, float y, float radius)
    {
        return { id, radius, { { x, y, 0.0f, 0.0f } } };
    }

    /// The Spirit of Hunger 245855, spawn 11000518, of the second gather in Den of Nalorakk, and the way from the first gate's spawn.
    Body const Spirit = Standing(11000518, 4253.9f, -5072.6f, 10.5f);
}

TEST_CASE("Way: a walk meets the creature it comes near and no other", "[botway]")
{
    std::vector<Step> const way{ { 4281.0f, -5084.0f, 0.0f }, { 4219.0f, -5063.0f, 0.0f } };
    std::vector<Body> const bodies{ Standing(1, 4270.0f, -5120.0f, 10.5f), Spirit };
    Meeting const meeting = FirstMeeting(way, 7.0f, bodies, Always);
    REQUIRE(meeting.Body == 1);
    CHECK(std::hypot(meeting.Member.X - 4253.9f, meeting.Member.Y + 5072.6f) < 10.5f);
    // The tank's way, 13 yd off it.
    CHECK(FirstMeeting({ { 4280.0f, -5060.0f, 0.0f }, { 4240.0f, -5059.0f, 0.0f } }, 7.0f, bodies, Always).Body < 0);
    // On another floor, or out of its sight.
    CHECK(FirstMeeting({ { 4281.0f, -5084.0f, 20.0f }, { 4219.0f, -5063.0f, 20.0f } }, 7.0f, bodies, Always).Body < 0);
    CHECK(FirstMeeting(way, 7.0f, bodies, [](auto const&, auto const&, auto const&) { return false; }).Body < 0);
}

TEST_CASE("Way: a member in reach of a creature that waits leaves it by the shortest way", "[botway]")
{
    // Nalorakk and the places members stood at while the tank drew the last gather.
    std::vector<Body> const bodies{ Standing(11000646, 5012.4f, -4857.3f, 18.5f) };
    for (Step const& here : { Step{ 5002.6f, -4848.0f, 0.0f }, Step{ 5008.3f, -4845.0f, 0.0f }, Step{ 4997.9f, -4846.4f, 0.0f } })
    {
        REQUIRE(InReachOf(bodies, here, Always) == 0);
        std::vector<Step> const out = WaysOut(bodies, here);
        REQUIRE(!out.empty());
        float const from = std::hypot(here.X - 5012.4f, here.Y + 4857.3f);
        CHECK(std::hypot(out[0].X - here.X, out[0].Y - here.Y) <= 18.5f - from + OUT_SLACK_YD + 2.0f * STEP_YD);
        CHECK(InReachOf(bodies, out[0], Always) < 0);
        // No step of it comes nearer.
        CHECK(FirstMeeting({ here, out[0] }, 7.0f, bodies, Always).Body < 0);
    }
    CHECK(InReachOf(bodies, { 4985.0f, -4850.0f, 0.0f }, Always) < 0);
    CHECK(InReachOf(bodies, { 5002.6f, -4848.0f, 30.0f }, Always) < 0);
    CHECK(InReachOf(bodies, { 5002.6f, -4848.0f, 0.0f }, [](auto const&, auto const&, auto const&) { return false; }) < 0);
}
