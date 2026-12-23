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

#ifndef TRINITYCORE_BOT_KEYSTONE_EVENTS_H
#define TRINITYCORE_BOT_KEYSTONE_EVENTS_H

#include "Define.h"

class InstanceMap;
class Player;

/**
 * The structured log's rows about a keystone run (docs/bot-events.md): `Group.run.keystone_complete`, `keystone_forces` and
 * `keystone_penalty`, written by `ChallengeModeRun` from its own state, once per party with a bot in the instance.
 * The party's own rows of the start and the end are `Group.run.keystone` (`running`) and `Group.run.end`. The run as one row,
 * from its timer's start to its end, is `keystone_run` (BotInstanceLog).
 */
namespace BotKeystoneEvents
{
    struct Key
    {
        uint32 ChallengeMode = 0;
        uint32 Level = 0;
    };

    struct Completion
    {
        uint32 ElapsedMs = 0;           // with the death penalties
        uint32 LimitMs = 0;
        bool InTime = false;
        uint32 UpgradeLevels = 0;
        uint32 Deaths = 0;
        uint32 PenaltyMs = 0;
        uint64 Forces = 0;
        uint64 ForcesNeeded = 0;
    };

    struct ForcesChange
    {
        uint64 Total = 0;
        int64 Added = 0;
        uint64 Needed = 0;
        uint32 Criteria = 0;
        uint32 Entry = 0;               // the creature of a KillCreature criteria, 0 otherwise
        uint32 ElapsedMs = 0;
    };

    struct DeathPenalty
    {
        uint32 AddedMs = 0;
        uint32 TotalMs = 0;
        uint32 Deaths = 0;
        int32 Affix = 0;                // the affix that sets the penalty, 0 for the base penalty
        uint32 ElapsedMs = 0;           // with this death's penalty
    };

    /// The timer starts: the run's `keystone_run` row and its members' `keystone_member` rows.
    TC_GAME_API void Started(InstanceMap* map, Key const& key, uint32 limitMs);
    /// The run is reset before its end, \a elapsedMs after its start.
    TC_GAME_API void Abandoned(InstanceMap* map, uint32 elapsedMs);
    TC_GAME_API void Completed(InstanceMap* map, Key const& key, Completion const& completion);
    TC_GAME_API void Forces(InstanceMap* map, Key const& key, ForcesChange const& change);
    TC_GAME_API void Penalty(InstanceMap* map, Key const& key, Player const* died, DeathPenalty const& penalty);
}

#endif // TRINITYCORE_BOT_KEYSTONE_EVENTS_H
