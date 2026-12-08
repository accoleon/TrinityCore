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

#ifndef TRINITYCORE_SEASON_CRESTS_H
#define TRINITYCORE_SEASON_CRESTS_H

#include "Define.h"
#include <vector>

class InstanceMap;
class Player;
struct DungeonEncounterEntry;
struct MapChallengeModeEntry;
enum class CurrencyGainSource : uint32;

enum class SeasonCrestSource : uint8
{
    Dungeon     = 1,    // Heroic or Mythic season pool dungeon, final encounter; range = Difficulty
    MythicPlus  = 2,    // completed keystone; range = keystone level
    Raid        = 3,    // season raid boss kill; range = Difficulty
    Delve       = 4     // completed delve; range = tier (1-based)
};

// The Mistcrest awards of the season's content, read from world.season_crest_reward
class TC_GAME_API SeasonCrestMgr
{
public:
    static SeasonCrestMgr* instance();

    void LoadFromDB();

    // the dungeon's final encounter (or the last boss) of a season pool map gives the crests to every player of the instance
    // not yet locked to the encounter; true once given. Both encounter hooks run before the instance lock update.
    bool OnDungeonEncounterDone(InstanceMap* map, DungeonEncounterEntry const* dungeonEncounter, bool allBossesDone);
    void OnRaidEncounterDone(InstanceMap* map, DungeonEncounterEntry const* dungeonEncounter);
    void OnKeystoneCompleted(Player* player, MapChallengeModeEntry const* challengeMode, uint32 level);
    void OnDelveCompleted(InstanceMap* map, uint32 tier);

private:
    SeasonCrestMgr() = default;

    struct Reward
    {
        uint32 MinValue;
        uint32 MaxValue;
        uint32 CurrencyID;
        uint32 Amount;
    };

    Reward const* FindReward(SeasonCrestSource source, uint32 value) const;
    void Award(Player* player, SeasonCrestSource source, uint32 value, uint32 mapId, CurrencyGainSource gainSource) const;

    std::vector<Reward> _rewards[5];
};

#define sSeasonCrestMgr SeasonCrestMgr::instance()

#endif // TRINITYCORE_SEASON_CRESTS_H
