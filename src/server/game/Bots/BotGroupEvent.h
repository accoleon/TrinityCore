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

#ifndef TRINITY_BOTGROUPEVENT_H
#define TRINITY_BOTGROUPEVENT_H

#include "Define.h"

class BotEvent;
class ObjectGuid;
class Player;

/**
 * The common fields of the structured log's Group events (item 833, docs/structured-log-design.md 'Events').
 *
 * `GroupInstanceBlock` writes the *instance block* the `finder.*` and `run.enter` / `run.end` / `run.leave`
 * rows carry: `lfg_dungeon` (LFGDungeons id), `map`, `instance_id` (0 before the instance exists),
 * `difficulty`, `instance_type` and `group_size`, plus the join key's `group`. `instance_type` is read from the
 * LFGDungeons DB2 row: a row with a `ScenarioID` is `scenario` (the framework models no scenario run, so the
 * DB2 row is the only source), a raid row (`LFGDungeonData::raid`: Subtype 2 or a raid map) `raid`, anything
 * else `dungeon`; an id the finder does not hold writes `unknown` and zeros.
 *
 * `GroupJoinKey` writes the join key every other Group event carries: `group` (the group guid string, "" for
 * none) and `instance_id`.
 */
TC_GAME_API BotEvent& GroupInstanceBlock(BotEvent& ev, uint32 lfgDungeonId, ObjectGuid const& group, uint32 instanceId);
TC_GAME_API BotEvent& GroupJoinKey(BotEvent& ev, ObjectGuid const& group, uint32 instanceId);

/// The instance id of the instance `bot` stands in when that map is `mapId` (0 = any instanceable map), else 0.
TC_GAME_API uint32 GroupInstanceIdOf(Player const* bot, uint32 mapId = 0);
/// The LFGDungeons map of a finder dungeon id (0 = not one the finder holds).
TC_GAME_API uint32 GroupDungeonMapOf(uint32 lfgDungeonId);
/// The finder dungeon id of a map and difficulty: the first LFGDungeons row the finder holds with that MapID and
/// DifficultyID (the specific dungeon, never a random entry: those carry MapID -1), 0 = none. For a row about a bot
/// that is on an instance map with no LFG record left (a parked bot, a bot sent out after its run).
TC_GAME_API uint32 GroupLfgDungeonOfMap(uint32 mapId, uint32 difficulty);

#endif
