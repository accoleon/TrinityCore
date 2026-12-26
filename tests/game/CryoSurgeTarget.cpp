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

#include "../../src/server/scripts/QuelThalas/DenOfNalorakk/cryo_surge_target.h"

using Catch::Approx;
using namespace CryoSurgeTarget;

TEST_CASE("Cryo Surge goes round the party", "[CryoSurge]")
{
    CHECK(Weight(false, std::nullopt) == Approx(1.0));
    CHECK(Weight(false, 0) == Approx(RecentVictimWeight));
    CHECK(Weight(false, SpreadMs - 1) == Approx(RecentVictimWeight));
    CHECK(Weight(false, SpreadMs) == Approx(FadingVictimWeight));
    CHECK(Weight(false, FadeMs) == Approx(1.0));
    // the Revenant's own previous victim is spared too, and one another Revenant has just picked no less for being it
    CHECK(Weight(true, std::nullopt) == Approx(OwnVictimWeight));
    CHECK(Weight(true, SpreadMs) == Approx(OwnVictimWeight));
    CHECK(Weight(true, 0) == Approx(RecentVictimWeight));
    // one of four candidates another Revenant has just picked gets the second aura as rarely as in the logs
    CHECK(Weight(false, 0) / (Weight(false, 0) + 3.0) < 0.03);
    // with every candidate spared none is out of the pick
    CHECK(Weight(true, 0) > 0.0);
}

TEST_CASE("A burst of Cryo Surge strikes by the player's centre", "[CryoSurge]")
{
    CHECK(Strikes(0.0f));
    CHECK(Strikes(4.0f));
    CHECK_FALSE(Strikes(4.1f));
    CHECK_FALSE(Strikes(5.4f));     // within the radius and the combat reach
}
