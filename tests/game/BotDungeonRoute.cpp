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
#include "BotDungeonRoute.h"
#include <set>

using namespace BotDungeonRoute;

namespace
{
    Row R(uint32 map, uint32 diff, uint32 pull, uint32 ordinal, uint64 spawn, uint32 boss)
    {
        Row row;
        row.MapId = map;
        row.Difficulty = diff;
        row.Pull = pull;
        row.Ordinal = ordinal;
        row.SpawnId = spawn;
        row.BossEntry = boss;
        return row;
    }
}

TEST_CASE("BotDungeonRoute::PullsToFight ends the carry a walk has no way round", "[BotDungeonRoute]")
{
    // The Hoardmonger's two carried pulls: the way to an offering behind the first one leads through it.
    Row first = R(2825, 8, 13, 0, 11000564, 241812);
    first.IntoBoss = 241812;
    first.KeyMin = 20;
    Row second = R(2825, 8, 14, 0, 11000557, 241812);
    second.IntoBoss = 241812;
    second.KeyMin = 4;
    Routes const routes = Build({ R(2825, 8, 12, 0, 11000603, 241812), first, second });
    Route const& route = *routes.at({ 2825, 8, 0 });

    CHECK(PullsToFight(route, 24, {}).empty());
    CHECK(PullsToFight(route, 24, { { 11000564, 241812 } }) == std::set<uint32>{ 13 });
    // Fought where it stands, it is no carried pull any more; the other one still waits.
    Route const after = WithoutCarry(route, { 13 });
    CHECK(CarriedInto(*after.PullOfSpawn(11000564), 24) == 0);
    CHECK(CarriedInto(*after.PullOfSpawn(11000557), 24) == 241812);
    CHECK(PullsToFight(after, 24, { { 11000564, 241812 } }) == std::set<uint32>{ 14 });
    // A creature beside the carry, or a pull deferred behind it, waits until none of that carry is left.
    CHECK(PullsToFight(route, 24, { { 77, 241812 } }) == std::set<uint32>{ 13, 14 });
    CHECK(PullsToFight(route, 24, { { 11000603, 241812 } }) == std::set<uint32>{ 13, 14 });
    CHECK(PullsToFight(WithoutCarry(route), 24, { { 77, 241812 } }).empty());
}
