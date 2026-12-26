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

#ifndef TRINITY_BOTSPAWNINDEX_H
#define TRINITY_BOTSPAWNINDEX_H

#include "Define.h"
#include <algorithm>
#include <cmath>
#include <optional>
#include <unordered_map>
#include <vector>

/**
 * BotSpawnIndex: the creature and gameobject spawn rows by entry, built once at startup and immutable afterwards. The
 * spawn stores hold every spawn of the world; walking one for a single entry takes tens of milliseconds on a map thread.
 */
namespace BotSpawnIndex
{
    struct Spawn
    {
        uint32 Map = 0;
        float X = 0.0f, Y = 0.0f, Z = 0.0f;
        uint64 SpawnId = 0;
        uint32 Order = 0;       // position in the store it came from
    };

    class Table
    {
    public:
        void Add(uint32 entry, Spawn spawn)
        {
            spawn.Order = _count++;
            _byEntry[entry].push_back(spawn);
        }

        /// Returns the room the lists grew beyond their spawns; called once all are added.
        void ShrinkToFit()
        {
            for (auto& [entry, spawns] : _byEntry)
                spawns.shrink_to_fit();
        }

        std::vector<Spawn> const& Of(uint32 entry) const
        {
            static std::vector<Spawn> const none;
            auto const itr = _byEntry.find(entry);
            return itr == _byEntry.end() ? none : itr->second;
        }

        /// The spawn of one of `entries` on `map` nearest (x, y) in 2D within `range`; of equally near ones the last in
        /// store order.
        std::optional<Spawn> Nearest(std::vector<uint32> const& entries, uint32 map, float x, float y, float range) const
        {
            std::optional<Spawn> best;
            float bestYd = range;
            for (uint32 entry : entries)
                for (Spawn const& spawn : Of(entry))
                {
                    if (spawn.Map != map)
                        continue;
                    float const yd = std::hypot(spawn.X - x, spawn.Y - y);
                    if (yd < bestYd || (yd == bestYd && (!best || spawn.Order > best->Order)))
                    {
                        bestYd = yd;
                        best = spawn;
                    }
                }
            return best;
        }

    private:
        std::unordered_map<uint32, std::vector<Spawn>> _byEntry;
        uint32 _count = 0;
    };

    /// World thread, at startup, after the spawn rows are loaded.
    void Build();

    Table const& Creatures();
    Table const& GameObjects();
}

#endif
