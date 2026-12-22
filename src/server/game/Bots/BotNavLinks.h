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

#ifndef TRINITYCORE_BOT_NAV_LINKS_H
#define TRINITYCORE_BOT_NAV_LINKS_H

#include "Define.h"
#include <memory>
#include <string>
#include <vector>

/// The authored traversal links (`characters.bot_nav_link`, `verified = 1`): the crossings the navmesh does not join. The
/// instance's crossing lane (`BotCrossOrders`), the open-world crossing (`BotSteer`), the travel and guide planners, the stage
/// placement and `.bots navlinks` read it from map update threads and the world thread, so the table is swapped whole and a
/// reader keeps the links it took.
class TC_GAME_API BotNavLinks
{
public:
    /// One authored traversal link, loaded from
    /// `characters.bot_nav_link`. Only rows the author confirmed in-game
    /// (`verified = 1`) are ever loaded, so no unvalidated row can steer a bot.
    /// `A` is `from_*`, `B` is `to_*`, `Radius` is the 3D reach of a mouth, and
    /// `Kind` is the author's `jump`/`walk`/`drop`/`climb`/`swim` label (`walk`, `drop` and
    /// `swim` shape the hop: `swim` rises from a pool's bed to the surface above mouth A, then crosses to B).
    struct Link
    {
        uint32 Id = 0;
        uint32 MapId = 0;
        float Ax = 0.0f;
        float Ay = 0.0f;
        float Az = 0.0f;
        float Bx = 0.0f;
        float By = 0.0f;
        float Bz = 0.0f;
        float Radius = 0.0f;
        bool Bidirectional = false;
        std::string Kind;
        /// Kind `use` - the object the crossing uses near mouth A (`UseType` 1 gameobject, 2 creature, 0 =
        /// a physical link), with the gossip option to choose when `HasGossip`. Kind `drop` with a gameobject - the
        /// object near mouth A whose use grants the slow fall the drop needs (BotSteer's open-world crossing).
        uint8 UseType = 0;
        uint32 UseEntry = 0;
        bool HasGossip = false;
        uint32 GossipMenu = 0;
        uint32 GossipOption = 0;
    };
    using Links = std::vector<Link>;

    /// (Re)load the table: at world init (`BotMgr::Initialize`) and by `.bots navlinks reload`.
    static void Load(bool reload = false);
    /// The links of \a mapId, shared: never null, empty when the map has none.
    static std::shared_ptr<Links const> Of(uint32 mapId);
    /// A copy of the links of \a mapId.
    static Links Copy(uint32 mapId);
    /// Every map with at least one link, in ascending order.
    static std::vector<uint32> Maps();
};

#endif // TRINITYCORE_BOT_NAV_LINKS_H
