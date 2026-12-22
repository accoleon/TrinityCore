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
#include "BotAreaReach.h"

TEST_CASE("Area reach: an area that strikes at once is not widened as one that lasts", "[botareareach]")
{
    using namespace BotAreaReach;
    // Primal Wrath, 10 yd, and an unpulled Earthwhisper Tender 14 yd away with 1.5 yd reach.
    CHECK(CircleReaches(14.07f, 10.0f, 1.5f, MarginYd(false)));
    CHECK_FALSE(CircleReaches(14.07f, 10.0f, 1.5f, MarginYd(true)));
    CHECK(CircleReaches(12.4f, 10.0f, 1.5f, MarginYd(true)));
    CHECK(CircleReaches(11.4f, 10.0f, 1.5f, 0.0f));
    CHECK_FALSE(CircleReaches(11.6f, 10.0f, 1.5f, 0.0f));
}

TEST_CASE("Area reach: a cone spares what stands behind the caster, whichever way it turns with its target in front", "[botareareach]")
{
    using namespace BotAreaReach;
    CHECK(ConeReaches(110.0f, 0.0f, 9.0f, 1.5f, 1.0f));
    CHECK(ConeReaches(110.0f, 110.0f, 9.0f, 1.5f, 1.0f));
    CHECK(ConeReaches(110.0f, 134.0f, 9.0f, 1.5f, 1.0f));
    CHECK_FALSE(ConeReaches(110.0f, 150.0f, 9.0f, 1.5f, 1.0f));
    CHECK_FALSE(ConeReaches(110.0f, 180.0f, 5.0f, 1.5f, 1.0f));
    // It touches the caster.
    CHECK(ConeReaches(110.0f, 180.0f, 2.4f, 1.5f, 1.0f));
    // No angle in the client data, and a half circle and more that may turn: the whole circle.
    CHECK(ConeReaches(0.0f, 180.0f, 9.0f, 1.5f, 1.0f));
    CHECK(ConeReaches(180.0f, 180.0f, 9.0f, 1.5f, 1.0f));
}
