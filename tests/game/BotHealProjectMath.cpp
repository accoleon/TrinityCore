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

using namespace BotHealProjectMath;

TEST_CASE("A cone strikes the units inside its angle", "[BotHealProjectMath]")
{
    float const deg = 3.14159265f / 180.0f;
    CHECK(BotHealProjectMath::InCone(120.0f * deg, 0.0f));
    CHECK(BotHealProjectMath::InCone(120.0f * deg, 59.0f * deg));
    CHECK(BotHealProjectMath::InCone(120.0f * deg, -59.0f * deg));
    CHECK_FALSE(BotHealProjectMath::InCone(120.0f * deg, 61.0f * deg));
    CHECK_FALSE(BotHealProjectMath::InCone(120.0f * deg, 180.0f * deg));
    CHECK(BotHealProjectMath::InCone(120.0f * deg, 350.0f * deg));       // ten degrees off, the long way round
    CHECK_FALSE(BotHealProjectMath::InCone(120.0f * deg, -200.0f * deg));
    CHECK(BotHealProjectMath::InCone(0.0f, 180.0f * deg));               // no angle: the radius alone decides
}

TEST_CASE("Heal projection: a circle reaches the edge of a member's body", "[bothealproject]")
{
    CHECK(InCircle(7.4f, 6.5f, 1.5f));
    CHECK_FALSE(InCircle(8.1f, 6.5f, 1.5f));
}
