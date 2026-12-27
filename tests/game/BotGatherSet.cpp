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
#include "BotGatherSet.h"

using namespace BotGatherSet;

TEST_CASE("BotGatherSet: the packs of a pull rank along the walk, not from where the puller decides", "[bots][gather]")
{
    using BotGatherSet::InWalkOrder;
    using BotGatherSet::Place;
    // The snow field's last pull: the patrolling Avatar, three Frostfangs, two Frigid Maulers.
    std::vector<std::vector<Place>> const packs{ { { 4478.2f, -5497.8f } }, { { 4475.8f, -5519.9f }, { 4481.1f, -5523.3f }, { 4478.2f, -5521.6f } },
        { { 4500.8f, -5537.2f }, { 4504.2f, -5540.9f } } };
    // From the pack before it the Frostfangs come first, though the Avatar is nearer to the puller in the valley.
    Place at{ 4439.7f, -5520.3f };
    REQUIRE(InWalkOrder(packs, at) == std::vector<std::size_t>{ 1, 0, 2 });
    REQUIRE(at == Place{ 4500.8f, -5537.2f });
    Place valley{ 4231.0f, -5454.0f };
    REQUIRE(InWalkOrder(packs, valley).front() == 0);
    // Without packs the walk stays where it is.
    Place none{ 1.0f, 2.0f };
    REQUIRE(InWalkOrder({}, none).empty());
    REQUIRE(none == Place{ 1.0f, 2.0f });
}
