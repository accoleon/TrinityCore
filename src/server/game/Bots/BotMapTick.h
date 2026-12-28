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

#ifndef TRINITYCORE_BOT_MAP_TICK_H
#define TRINITYCORE_BOT_MAP_TICK_H

#include "Define.h"

/// Which world updates run the maps (`MapUpdateInterval`). The world updates more often than its maps, and nothing a bot
/// does on a map moves on between two map updates: a walk over all bots that settles what the maps left behind has work only in the
/// world update whose maps run next, or in the next one when a bot's teleport waits for its acknowledgement. World thread only, but `AskSettle`.
namespace BotMapTick
{
    /// The start of a world update of \a diff ms: whether its maps run. Never false for one whose maps do.
    bool Begin(uint32 diff);

    /// `MapManager::Update` runs the maps.
    void Ran();

    /// Any thread: the next world update settles the bots whether its maps run or not.
    void AskSettle();
    /// Whether that was asked for since the last call.
    bool TakeSettle();
}

#endif // TRINITYCORE_BOT_MAP_TICK_H
