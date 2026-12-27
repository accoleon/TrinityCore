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
#include "BotHealProjectMath.h"
#include "BotTimeline.h"
#include "SharedDefines.h"

TEST_CASE("Timeline: the walk out of a cone goes square to its nearer edge or past its end", "[bottimeline]")
{
    using BotHealProjectMath::ConeLeaveMs;
    float const cone = 2.0943951f;
    // On the middle line 14 yd out: 12.1 yd to the edge and one past it, at 7 yd a second.
    CHECK(ConeLeaveMs(cone, 0.0f, 14.0f, 40.0f, 7.0f) == Catch::Approx(1874.0 + BotTurn::LengthMs()).margin(5.0));
    CHECK(ConeLeaveMs(cone, 0.9f, 14.0f, 40.0f, 7.0f) < 1000);
    CHECK(ConeLeaveMs(cone, 0.0f, 38.0f, 40.0f, 7.0f) == Catch::Approx(428.0 + BotTurn::LengthMs()).margin(5.0));
    CHECK(ConeLeaveMs(cone, 1.2f, 14.0f, 40.0f, 7.0f) == 0);
    CHECK(ConeLeaveMs(cone, 0.0f, 41.0f, 40.0f, 7.0f) == 0);
}
