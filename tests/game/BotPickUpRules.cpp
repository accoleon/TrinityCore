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

#include "BotPickUpRules.h"
#include "ExtraAttackRules.h"

using BotPickUpRules::Before;
using BotPickUpRules::Loose;

TEST_CASE("Pick up: a creature about to swing comes before one on its way to the healer", "[botpickup]")
{
    Loose const swings{ .OnHealer = false, .VictimGapYd = 0.0f, .SwingShare = 0.2f, .TankYd = 25.0f };
    Loose const far{ .OnHealer = true, .VictimGapYd = 24.0f, .SwingShare = 0.2f, .TankYd = 6.0f };
    CHECK(Before(swings, far));
    CHECK_FALSE(Before(far, swings));
}

TEST_CASE("Pick up: of two that swing, the one that nearly kills, then the healer's, then the nearest", "[botpickup]")
{
    Loose heavy{ .OnHealer = false, .VictimGapYd = 1.0f, .SwingShare = 0.9f, .TankYd = 28.0f };
    Loose healer{ .OnHealer = true, .VictimGapYd = 0.0f, .SwingShare = 0.2f, .TankYd = 20.0f };
    Loose nearest{ .OnHealer = false, .VictimGapYd = 0.0f, .SwingShare = 0.2f, .TankYd = 5.0f };
    CHECK(Before(heavy, healer));
    CHECK(Before(healer, nearest));
    nearest.OnHealer = true;
    CHECK(Before(nearest, healer));
    // A heavy one that is still far off does not count as heavy.
    heavy.VictimGapYd = 30.0f;
    CHECK(Before(healer, heavy));
    CHECK_FALSE(Before(healer, healer));
}

TEST_CASE("Extra attacks: a kept swing falls away once its target is out of reach", "[extraattack]")
{
    using ExtraAttackRules::Lands;
    CHECK(Lands(true, true, true));
    CHECK_FALSE(Lands(true, true, false));
    CHECK_FALSE(Lands(false, true, true));
    CHECK_FALSE(Lands(true, false, true));
}
