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

#ifndef TRINITYCORE_BOT_GATE_SPAWN_H
#define TRINITYCORE_BOT_GATE_SPAWN_H

#include "Define.h"

/// A spawn the party uses: a dungeon gate's (`BotGateOrders`, `UseIdx` its use) or a boon's (key = type << 56 | spawn id).
struct BotGateSpawn
{
    uint64 Key = 0;
    uint8 Type = 0;
    uint32 Entry = 0;
    uint32 UseIdx = 0;
    float X = 0;
    float Y = 0;
    float Z = 0;
};

#endif // TRINITYCORE_BOT_GATE_SPAWN_H
