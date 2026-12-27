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
#include "BotCasterEscort.h"

TEST_CASE("Caster escort: on a slope a member stands where its interrupt reaches the caster", "[botescort]")
{
    using namespace BotCasterEscort;
    CHECK(StandLevelYd(4.0f, 0.0f) == 4.0f);
    // The ramp before Nalorakk's door: 3.5 yd off on the flat and 3.6 yd below the caster is 5.02 yd, past a 5 yd interrupt.
    float const dz = 3.6f;
    CHECK(std::hypot(3.5f, dz) > 5.0f);
    CHECK(std::hypot(StandLevelYd(4.0f, dz), dz) <= 4.01f);
    CHECK(StandLevelYd(4.0f, -dz) == StandLevelYd(4.0f, dz));
    // Far above or below there is no such place: straight under it.
    CHECK(StandLevelYd(4.0f, 20.0f) == 1.0f);
}
