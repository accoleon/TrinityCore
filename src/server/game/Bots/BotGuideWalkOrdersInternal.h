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

// What BotGuideWalkOrders.cpp and BotGuideWalkOrdersRoute.cpp share. Only they include this header.

#ifndef TRINITYCORE_BOT_GUIDE_WALK_ORDERS_INTERNAL_H
#define TRINITYCORE_BOT_GUIDE_WALK_ORDERS_INTERNAL_H

#include "Define.h"
#include "ObjectGuid.h"
#include <vector>

namespace BotGuideWalkDetail
{
    /// How close the puller has to be to a guide
    /// step's own point to count as "there" when the guide names no arrival
    /// tolerance of its own (Zygor writes one on most `|goto` lines - `< 8` - and
    /// a *floor change* carries a loose `< 200`).
    constexpr float BOT_DUNGEON_GUIDE_ARRIVE_RADIUS = 8.0f;
    // How long a guide step's resolved point height (GuideStepZ) is kept before it is resolved again.
    constexpr uint32 BOT_DUNGEON_GUIDE_Z_MS = 2000;
    /// How often the "walking to the guide's step N" line repeats while the walk
    /// lasts.
    constexpr uint32 BOT_DUNGEON_GUIDE_WALK_RELOG_MS = 20000;
    /// One `creature` spawn row of an instance map, for the runtime spawn-anchor
    /// fallback of. The live creature is resolved from the map's
    /// spawn store by id, so a dead, despawned or off-phase spawn simply does not
    /// resolve and is skipped.
    struct BotMapSpawnPoint
    {
        ObjectGuid::LowType SpawnId;
        uint32 Entry;
        float X;
        float Y;
    };

    /// The `creature` spawn table of \a mapId, grouped by map once from the
    /// ObjectMgr's in-memory spawn store (no per-map `WorldDatabase.Query` under a mutex on a map thread). The index
    /// is built whole on the first call (function-static init, thread-safe), each
    /// map's vector is in spawn-id order (as `ORDER BY guid` would give), and the index
    /// is immutable afterwards, so a reader holds a stable reference.
    std::vector<BotMapSpawnPoint> const& GetMapSpawnPoints(uint32 mapId);
}

#endif
