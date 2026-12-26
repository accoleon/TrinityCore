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
#include "Creature.h"
#include "CreatureMeleePlace.h"

using namespace CreatureMeleePlace;

TEST_CASE("A creature that lost its victim's reach swings half a second later, a player's own attack is asked again at once", "[CreatureMeleePlace]")
{
    CHECK(SwingRetryMs(true) == 500);
    CHECK(SwingRetryMs(false) == 100);
}

TEST_CASE("A creature steps apart from another one beside it", "[CreatureMeleePlace]")
{
    CHECK(StepChancePct(0.0f) == ON_TOP_CHANCE_PCT);
    CHECK(StepChancePct(ON_TOP_YD) == BESIDE_CHANCE_PCT);
    CHECK(StepChancePct(BESIDE_YD) == 0.0f);
    CHECK(StepChancePct(3.0f) == 0.0f);
    // One step at an ordinary distance clears the other's place.
    CHECK(3.5f * STEP_RADIANS > BESIDE_YD);
}

TEST_CASE("A creature runs on through a cast on itself that movement does not interrupt", "[CreatureMeleePlace]")
{
    CHECK_FALSE(Creature::StandsForCast(false, false, false));
    CHECK(Creature::StandsForCast(false, false, true));
    CHECK(Creature::StandsForCast(true, false, false));     // it faces its target
    CHECK(Creature::StandsForCast(false, true, false));
}
