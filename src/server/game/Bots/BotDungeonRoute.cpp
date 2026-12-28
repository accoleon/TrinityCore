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
#include "BotHypot.h"
#include <algorithm>
#include <cmath>
#include <iterator>
#include <tuple>

namespace BotDungeonRoute
{
    Routes Build(std::vector<Row> rows, uint32* dropped)
    {
        std::sort(rows.begin(), rows.end(), [](Row const& a, Row const& b)
        {
            return std::tie(a.MapId, a.Difficulty, a.Route, a.Pull, a.Ordinal) < std::tie(b.MapId, b.Difficulty, b.Route, b.Pull, b.Ordinal);
        });

        std::map<std::tuple<uint32, uint32, uint32>, Route> building;
        uint32 bad = 0;
        for (Row const& row : rows)
        {
            if (!row.Pull || !row.SpawnId)
            {
                ++bad;
                continue;
            }
            Route& route = building[{ row.MapId, row.Difficulty, row.Route }];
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

    uint32 RouteFor(std::vector<Named> const& routes, uint32 tankSpec, std::function<bool(uint32)> const& hasSpell)
    {
        Named const* best = nullptr;
        for (Named const& route : routes)
        {
            if (!tankSpec || route.TankSpec != tankSpec || !std::all_of(route.Needs.begin(), route.Needs.end(),
                [&](std::vector<uint32> const& spells) { return std::any_of(spells.begin(), spells.end(), hasSpell); }))
                continue;
            if (!best || (route.Seconds && (!best->Seconds || route.Seconds < best->Seconds)))
                best = &route;
        }
        return best ? best->Id : 0;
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

    Route WithoutCarry(Route route)
    {
        for (Pull& pull : route.Pulls)
            pull.IntoBoss = 0;
        return route;
    }

    Route WithoutCarry(Route route, std::set<uint32> const& pulls)
    {
        for (Pull& pull : route.Pulls)
            if (pulls.count(pull.Number))
                pull.IntoBoss = 0;
        return route;
    }

    std::set<uint32> PullsToFight(Route const& route, uint32 keyLevel, std::vector<Blocker> const& blockers)
    {
        std::set<uint32> out;
        for (Blocker const& blocker : blockers)
        {
            Pull const* const own = route.PullOfSpawn(blocker.Spawn);
            if (own && CarriedInto(*own, keyLevel))
            {
                out.insert(own->Number);
                continue;
            }
            for (Pull const& pull : route.Pulls)
                if (blocker.Boss && CarriedInto(pull, keyLevel) == blocker.Boss)
                    out.insert(pull.Number);
        }
        return out;
    }

    std::vector<uint64> WholePulls(Route const& route, uint32 keyLevel, std::vector<uint64> spawns)
    {
        std::unordered_set<uint64> const held(spawns.begin(), spawns.end());
        for (Pull const& pull : route.Pulls)
        {
            if (CarriedInto(pull, keyLevel) || std::none_of(pull.Spawns.begin(), pull.Spawns.end(), [&](uint64 spawn) { return held.count(spawn) != 0; }))
                continue;
            for (uint64 const spawn : pull.Spawns)
                if (!held.count(spawn))
                    spawns.push_back(spawn);
        }
        return spawns;
    }

    std::vector<uint64> GoesOnTo(Route const& route, uint32 keyLevel, std::vector<uint64> const& spawns, uint32 maxCreatures,
        std::function<bool(uint64)> const& alive, std::function<bool(Pull const&, std::vector<uint64> const&)> const& joins)
    {
        std::vector<uint64> out;
        std::size_t last = route.Pulls.size();
        for (uint64 const spawn : spawns)
            if (auto const it = route.PullOf.find(spawn); it != route.PullOf.end() && (last == route.Pulls.size() || it->second > last))
                last = it->second;
        std::vector<uint64> gather = spawns;
        std::size_t living = std::size_t(std::count_if(spawns.begin(), spawns.end(), alive));
        for (std::size_t i = last + 1; i < route.Pulls.size(); ++i)
        {
            Pull const& pull = route.Pulls[i];
            std::size_t const more = std::size_t(std::count_if(pull.Spawns.begin(), pull.Spawns.end(), alive));
            if (!more)
                continue;
            if (living + more > maxCreatures || CarriedInto(pull, keyLevel) || pull.BossEntry != route.Pulls[last].BossEntry || !joins(pull, gather))
                break;
            living += more;
            out.insert(out.end(), pull.Spawns.begin(), pull.Spawns.end());
            gather.insert(gather.end(), pull.Spawns.begin(), pull.Spawns.end());
        }
        return out;
    }

    std::vector<uint64> WithoutCarried(Route const* route, std::vector<uint64> spawns, uint32 keyLevel,
        std::function<bool(uint32)> const& done)
    {
        if (route)
            std::erase_if(spawns, [&](uint64 spawn)
            {
                Pull const* const pull = route->PullOfSpawn(spawn);
                uint32 const boss = pull ? CarriedInto(*pull, keyLevel) : 0;
                return boss && !done(boss);
            });
        return spawns;
    }

    std::vector<uint64> WithoutWalkedPast(Route const* route, std::vector<uint64> spawns, std::function<bool(uint64)> const& stays)
    {
        if (route)
            std::erase_if(spawns, [&](uint64 spawn) { return !route->Holds(spawn) && !stays(spawn); });
        return spawns;
    }

    Route Compose(Route const& base, std::vector<Addition> const& additions, std::unordered_set<uint64> const& leftOut, uint32 keyLevel)
    {
        std::unordered_set<uint64> moved(leftOut);
        for (Addition const& addition : additions)
            moved.insert(addition.Spawns.begin(), addition.Spawns.end());

        Route out;
        for (Pull pull : base.Pulls)
        {
            std::erase_if(pull.Spawns, [&](uint64 spawn) { return moved.count(spawn) != 0; });
            for (Addition const& addition : additions)
                if (addition.Into && addition.Into == pull.Number)
                    pull.Spawns.insert(pull.Spawns.end(), addition.Spawns.begin(), addition.Spawns.end());
            out.Pulls.push_back(std::move(pull));
        }
        for (Addition const& addition : additions)
        {
            if (addition.Into)
                continue;
            auto at = std::find_if(out.Pulls.begin(), out.Pulls.end(), [&](Pull const& pull)
            {
                return addition.Before ? pull.Number == addition.Before
                    : pull.BossEntry == addition.BossEntry && CarriedInto(pull, keyLevel) == addition.BossEntry;
            });
            if (at == out.Pulls.end())
            {
                auto const last = std::find_if(out.Pulls.rbegin(), out.Pulls.rend(), [&](Pull const& pull) { return pull.BossEntry == addition.BossEntry; });
                at = last == out.Pulls.rend() ? out.Pulls.end() : last.base();
            }
            Pull added;
            added.Number = addition.Number;
            added.BossEntry = addition.BossEntry;
            added.Spawns = addition.Spawns;
            added.Added = true;
            added.After = at == out.Pulls.begin() ? 0 : std::prev(at)->Place();
            out.Pulls.insert(at, std::move(added));
        }
        std::erase_if(out.Pulls, [](Pull const& pull) { return pull.Spawns.empty(); });
        for (std::size_t i = 0; i < out.Pulls.size(); ++i)
            for (uint64 const spawn : out.Pulls[i].Spawns)
            {
                out.Spawns.insert(spawn);
                out.PullOf[spawn] = i;
            }
        return out;
    }

    bool CarryIsNext(Route const& route, uint32 boss, uint32 keyLevel, std::function<bool(uint64)> const& alive)
    {
        for (Pull const& pull : route.Pulls)
        {
            uint32 const into = CarriedInto(pull, keyLevel);
            if (into == boss)
                return true;
            if (!into && std::any_of(pull.Spawns.begin(), pull.Spawns.end(), alive))
                return false;
        }
        return true;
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

    std::vector<std::size_t> PullsToTry(std::vector<Waiting> const& waits, float rangeYd, float addedYd, std::size_t tries)
    {
        std::vector<std::size_t> out, passed;
        for (std::size_t k = 0; k < waits.size() && tries; ++k)
        {
            if (waits[k].Yd > (waits[k].Added ? addedYd : rangeYd))
            {
                if (!waits[k].Added)
                    passed.push_back(k);
                continue;
            }
            out.insert(out.end(), passed.begin(), passed.end());
            passed.clear();
            out.push_back(k);
            --tries;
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
            if (BotHypot(fromX + t * dx - threat.X, fromY + t * dy - threat.Y) <= threat.Radius)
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
            float const d = BotHypot(targets[i].first - fromX, targets[i].second - fromY);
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
