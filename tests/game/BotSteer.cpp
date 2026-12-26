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
#include "Position.h"
#include "BotSteer.h"
#include <G3D/Vector3.h>

TEST_CASE("A walked path that runs to and fro between two points goes on at once", "[BotSteer]")
{
    using G3D::Vector3;
    Movement::PointsArray path{ Vector3(4234.3f, -5200.8f, 100.0f) };
    for (int i = 0; i < 17; ++i)
    {
        path.push_back(Vector3(4235.2f, -5200.9f, 100.0f));
        path.push_back(Vector3(4232.2f, -5200.6f, 100.0f));
    }
    path.push_back(Vector3(4238.4f, -5219.4f, 101.0f));
    path.push_back(Vector3(4251.6f, -5241.6f, 109.0f));
    CHECK(BotSteer::CutLoops(path) > 90.0f);
    REQUIRE(path.size() == 5);
    CHECK(path.front() == Vector3(4234.3f, -5200.8f, 100.0f));
    CHECK(path.back() == Vector3(4251.6f, -5241.6f, 109.0f));
}

TEST_CASE("A walked path without a loop is not changed", "[BotSteer]")
{
    using G3D::Vector3;
    // The two floors of a stair lie over each other.
    Movement::PointsArray const path{ Vector3(0, 0, 0), Vector3(10, 0, 3), Vector3(10, 4, 3), Vector3(0, 0, 6) };
    Movement::PointsArray same = path;
    CHECK(BotSteer::CutLoops(same) == 0.0f);
    CHECK(same.size() == path.size());
    // A path that ends where it begins stays a path.
    Movement::PointsArray round{ Vector3(0, 0, 0), Vector3(5, 0, 0), Vector3(0, 0, 0) };
    CHECK(BotSteer::CutLoops(round) == 0.0f);
    CHECK(round.size() == 3);
}

TEST_CASE("BotSteer: a halt ends the walk, the chase and the follow, no jump and no push", "[bots][steer]")
{
    CHECK(BotSteer::EndsMove(CHASE_MOTION_TYPE, false));
    CHECK(BotSteer::EndsMove(POINT_MOTION_TYPE, false));
    CHECK(BotSteer::EndsMove(FOLLOW_MOTION_TYPE, false));
    CHECK_FALSE(BotSteer::EndsMove(POINT_MOTION_TYPE, true));
    CHECK_FALSE(BotSteer::EndsMove(EFFECT_MOTION_TYPE, false));
}
