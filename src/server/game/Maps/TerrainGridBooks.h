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

#ifndef TRINITY_TERRAIN_GRID_BOOKS_H
#define TRINITY_TERRAIN_GRID_BOOKS_H

#include "Define.h"
#include <array>
#include <map>
#include <optional>
#include <set>
#include <utility>

namespace Trinity
{
    // One pass over a terrain's loaded grids that hands out the unreferenced ones one at a time, so their unloading
    // can be spread over updates. A grid is judged when the pass reaches it, not when the pass starts.
    template <std::size_t Size>
    class UnreferencedGridSweep
    {
    public:
        void Start() { _next = 0; }
        bool IsDone() const { return _next >= Size * Size; }

        // loaded[x] has bit y set when grid (x, y) is loaded; isReferenced(x, y) tells whether a map holds it.
        template <typename IsReferenced>
        std::optional<std::pair<int32, int32>> Next(std::array<uint64, Size> const& loaded, IsReferenced&& isReferenced)
        {
            while (!IsDone())
            {
                std::size_t const x = _next / Size, y = _next % Size;
                if (!loaded[x])
                {
                    _next = (x + 1) * Size;
                    continue;
                }
                ++_next;
                if ((loaded[x] & (UI64LIT(1) << y)) && !isReferenced(int32(x), int32(y)))
                    return std::pair(int32(x), int32(y));
            }
            return {};
        }

    private:
        std::size_t _next = Size * Size;
    };

    // The navmesh loads a terrain has done for its maps, replayed for a child terrain that comes into use later.
    class NavMeshLoadBook
    {
    public:
        void AddInstance(uint32 mapId, uint32 instanceId) { _instances.emplace(mapId, instanceId); }

        // The instance's tiles stay booked for the mesh all instances share, under instance 0.
        void RemoveInstance(uint32 mapId, uint32 instanceId)
        {
            _instances.erase({ mapId, instanceId });
            if (!instanceId || IsLive(instanceId))
                return;
            for (auto& [grid, instances] : _tiles)
                if (instances.erase(instanceId))
                    instances.insert(0);
        }

        void AddTile(uint32 instanceId, int32 gx, int32 gy) { _tiles[{ gx, gy }].insert(instanceId); }
        void RemoveTile(int32 gx, int32 gy) { _tiles.erase({ gx, gy }); }

        template <typename Fn>
        void ForEachInstance(Fn&& fn) const
        {
            for (auto const& [mapId, instanceId] : _instances)
                fn(mapId, instanceId);
        }

        // meshPerInstance: the child keeps one mesh per instance, so only live instances' tiles are loaded.
        template <typename Fn>
        void ForEachTile(bool meshPerInstance, Fn&& fn) const
        {
            for (auto const& [grid, instances] : _tiles)
                for (uint32 instanceId : instances)
                    if (!meshPerInstance || IsLive(instanceId))
                        fn(instanceId, grid.first, grid.second);
        }

    private:
        bool IsLive(uint32 instanceId) const
        {
            for (auto const& instance : _instances)
                if (instance.second == instanceId)
                    return true;
            return false;
        }

        std::set<std::pair<uint32, uint32>> _instances;                 // map id, instance id
        std::map<std::pair<int32, int32>, std::set<uint32>> _tiles;     // grid -> the instances that loaded it
    };
}

#endif
