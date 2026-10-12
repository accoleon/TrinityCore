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

// Item 427: the Delves subset of the fork's ScriptHelpers (stefalwow @ 33d5265bc037).
#ifndef SC_SCRIPTHELPERS_H
#define SC_SCRIPTHELPERS_H

#include "Define.h"
#include "ObjectGuid.h"
#include <string>
#include <vector>

class Player;

namespace ScriptHelpers
{
    // Simplified gossip option structure for scripts to avoid needing NPCPackets.h
    struct GossipOptionData
    {
        int32 GossipOptionID;
        uint32 OrderIndex;
        std::string Text;
        uint32 SpellID;
        uint8 Status; // GossipOptionStatus enum value
    };

    struct TreasureItemData
    {
        uint32 ItemID;
        uint32 Quantity;
        uint32 ItemContext;
    };

    TC_GAME_API void SendGossipMessage(Player* player, ObjectGuid gossipGUID, uint32 gossipID, uint32 lfgDungeonsID,
                                        uint32 broadcastTextID, std::vector<GossipOptionData> const& options,
                                        std::vector<std::vector<TreasureItemData>> const& treasureItems);

    TC_GAME_API void SendShowDelvesCompanionConfigurationUI(Player* player, uint32 companionConfigValue);
}

#endif
