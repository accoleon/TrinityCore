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

#include "BotBlowHeal.h"
#include "BotHealProjectMath.h"

using namespace BotBlowHeal;

namespace
{
    Config const CONFIG;
}

TEST_CASE("BotBlowHeal: what a member misses before a blow", "[BotBlowHeal]")
{
    // 716k of 1100k with poison under way, a blow of 848k.
    Standing standing = StandingOf({ 716.0f, 1100.0f, 0.0f, 848.0f, 100.0f, 0.0f }, CONFIG);
    REQUIRE(standing.Before == 616.0f);
    REQUIRE(standing.Short == Catch::Approx(881.0f - 616.0f));
    REQUIRE(!standing.Beyond);

    // Absorbs take the poison first, then the blow.
    standing = StandingOf({ 716.0f, 1100.0f, 300.0f, 848.0f, 100.0f, 0.0f }, CONFIG);
    REQUIRE(standing.Before == 716.0f);
    REQUIRE(standing.Need == Catch::Approx(681.0f));
    REQUIRE(standing.Short == 0.0f);

    // Healing fills no more than the maximum health.
    standing = StandingOf({ 1000.0f, 1100.0f, 0.0f, 1200.0f, 0.0f, 500.0f }, CONFIG);
    REQUIRE(standing.Beyond);
    REQUIRE(standing.Before == 1100.0f);
    REQUIRE(standing.Short == 0.0f);
}

TEST_CASE("BotBlowHeal: the cheaper of the heals that leave nobody short", "[BotBlowHeal]")
{
    std::vector<float> const shorts = { 100.0f };
    Heal const large{ 1, 0, 1000, { 100.0f }, false, 0.0f, 23625.0f };
    Heal const small{ 2, 0, 1500, { 100.0f }, false, 0.0f, 1500.0f };
    REQUIRE(Pick(shorts, { large, small }, 4000, CONFIG) == 1u);

    // A cheap heal that leaves the member short does not keep it alive.
    Heal const partial{ 3, 0, 0, { 90.0f }, false, 0.0f, 500.0f };
    REQUIRE(Pick(shorts, { partial, large }, 4000, CONFIG) == 1u);

    // One that would land after the blow is no choice at any price.
    REQUIRE(Pick(shorts, { small, large }, 1200, CONFIG) == 1u);

    // On a member that stands low the heal that fills the most goes first.
    Heal const largeOnLow{ 1, 0, 1000, { 100.0f }, false, 500.0f, 23625.0f };
    Heal const smallOnLow{ 2, 0, 1500, { 100.0f }, false, 200.0f, 1500.0f };
    REQUIRE(Pick(shorts, { smallOnLow, largeOnLow }, 4000, CONFIG) == 1u);
}
