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

#include "BotDungeonRoute.h"
#include <algorithm>
#include <tuple>

namespace BotDungeonRoute
{
    Routes Build(std::vector<Row> rows, uint32* dropped)
    {
        std::sort(rows.begin(), rows.end(), [](Row const& a, Row const& b)
        {
            return std::tie(a.MapId, a.Difficulty, a.Pull, a.Ordinal) < std::tie(b.MapId, b.Difficulty, b.Pull, b.Ordinal);
        });

        std::map<std::pair<uint32, uint32>, Route> building;
        uint32 bad = 0;
        for (Row const& row : rows)
        {
            if (!row.Pull || !row.SpawnId)
            {
                ++bad;
                continue;
            }
            Route& route = building[{ row.MapId, row.Difficulty }];
            if (!route.Spawns.insert(row.SpawnId).second)
            {
                ++bad;
                continue;
            }
            if (route.Pulls.empty() || route.Pulls.back().Number != row.Pull)
            {
                route.Pulls.emplace_back();
                route.Pulls.back().Number = row.Pull;
                route.Pulls.back().BossEntry = row.BossEntry;
            }
            route.Pulls.back().Spawns.push_back(row.SpawnId);
        }

        if (dropped)
            *dropped = bad;
        Routes out;
        for (auto& [key, route] : building)
            out.emplace(key, std::make_shared<Route const>(std::move(route)));
        return out;
    }

    uint32 RunDifficulty(bool challengeMode, uint32 mapDifficulty)
    {
        return challengeMode ? KEYSTONE_DIFFICULTY : mapDifficulty;
    }

    bool WalksPast(Route const* route, uint64 spawnId, bool encounterBoss, bool fightingParty)
    {
        return route && spawnId && !encounterBoss && !fightingParty && !route->Holds(spawnId);
    }

    std::vector<std::size_t> Pending(Route const& route, std::function<bool(uint32)> const& reached,
        std::function<bool(uint64)> const& alive, std::size_t max)
    {
        std::vector<std::size_t> out;
        for (std::size_t i = 0; i < route.Pulls.size(); ++i)
        {
            Pull const& pull = route.Pulls[i];
            if (pull.BossEntry && !reached(pull.BossEntry))
                continue;
            if (std::none_of(pull.Spawns.begin(), pull.Spawns.end(), alive))
                continue;
            out.push_back(i);
            if (max && out.size() >= max)
                break;
        }
        return out;
    }
}
