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

#include "BotSpawnIndex.h"
#include "BotEventLog.h"
#include "ObjectMgr.h"
#include <chrono>

namespace BotSpawnIndex
{
namespace
{
    Table s_creatures;
    Table s_gameObjects;

    template <typename Rows>
    void Fill(Table& table, Rows const& rows)
    {
        table = Table();
        for (auto const& [spawnId, data] : rows)
        {
            Spawn spawn;
            spawn.Map = data.mapId;
            data.spawnPoint.GetPosition(spawn.X, spawn.Y, spawn.Z);
            spawn.SpawnId = spawnId;
            table.Add(data.id, spawn);
        }
        table.ShrinkToFit();
    }
}

void Build()
{
    auto const start = std::chrono::steady_clock::now();
    Fill(s_creatures, sObjectMgr->GetAllCreatureData());
    Fill(s_gameObjects, sObjectMgr->GetAllGameObjectData());
    BotEvent("Debug", "startup", "spawn_index").By("framework").UInt("creatures", sObjectMgr->GetAllCreatureData().size())
        .UInt("gameobjects", sObjectMgr->GetAllGameObjectData().size())
        .Int("us", std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - start).count()).Emit();
}

Table const& Creatures() { return s_creatures; }
Table const& GameObjects() { return s_gameObjects; }
}
