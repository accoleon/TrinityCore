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
#include <cmath>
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
                route.Pulls.back().IntoBoss = row.IntoBoss;
                route.Pulls.back().KeyMin = row.KeyMin;
                route.Pulls.back().KeyMax = row.KeyMax;
            }
            route.Pulls.back().Spawns.push_back(row.SpawnId);
            route.PullOf[row.SpawnId] = route.Pulls.size() - 1;
        }

        if (dropped)
            *dropped = bad;
        Routes out;
        for (auto& [key, route] : building)
            out.emplace(key, std::make_shared<Route const>(std::move(route)));
        return out;
    }

    uint32 CarriedInto(Pull const& pull, uint32 keyLevel)
    {
        if (!pull.IntoBoss)
            return 0;
        if (!pull.KeyMin && !pull.KeyMax)
            return pull.IntoBoss;
        if (!keyLevel || keyLevel < pull.KeyMin || (pull.KeyMax && keyLevel > pull.KeyMax))
            return 0;
        return pull.IntoBoss;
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

    uint32 ApproachCost(float fromX, float fromY, float toX, float toY, std::vector<Threat> const& threats)
    {
        float const dx = toX - fromX;
        float const dy = toY - fromY;
        float const len2 = dx * dx + dy * dy;
        uint32 cost = 0;
        for (Threat const& threat : threats)
        {
            float t = len2 > 0.0f ? ((threat.X - fromX) * dx + (threat.Y - fromY) * dy) / len2 : 0.0f;
            t = std::clamp(t, 0.0f, 1.0f);
            if (std::hypot(fromX + t * dx - threat.X, fromY + t * dy - threat.Y) <= threat.Radius)
                cost += threat.Weight;
        }
        return cost;
    }

    std::size_t PickApproach(float fromX, float fromY, std::vector<std::pair<float, float>> const& targets,
        std::vector<Threat> const& threats, uint32* cost)
    {
        std::size_t best = targets.size();
        uint32 bestCost = 0;
        float bestDist = 0.0f;
        for (std::size_t i = 0; i < targets.size(); ++i)
        {
            uint32 const c = ApproachCost(fromX, fromY, targets[i].first, targets[i].second, threats);
            float const d = std::hypot(targets[i].first - fromX, targets[i].second - fromY);
            if (best == targets.size() || c < bestCost || (c == bestCost && d < bestDist))
            {
                best = i;
                bestCost = c;
                bestDist = d;
            }
        }
        if (cost)
            *cost = bestCost;
        return best;
    }
}
