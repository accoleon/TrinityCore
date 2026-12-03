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

#ifndef TRINITYCORE_CHALLENGE_MODE_RUN_H
#define TRINITYCORE_CHALLENGE_MODE_RUN_H

#include "Define.h"
#include "MythicPlusMgr.h"
#include "ObjectGuid.h"
#include <ctime>
#include <string>
#include <vector>

class Creature;
class InstanceMap;
class Item;
class Player;
struct MapChallengeModeEntry;

enum class ChallengeModeRunState : uint8
{
    Countdown   = 0,
    Running     = 1,
    Completed   = 2,
    Abandoned   = 3
};

// the world elapsed timer id the client's scenario tracker reads as the challenge mode timer (Enum.WorldElapsedTimerTypes.ChallengeMode)
static constexpr int32 CHALLENGE_MODE_ELAPSED_TIMER_ID = 1;
static constexpr uint32 CHALLENGE_MODE_COUNTDOWN_SECONDS = 10;
// Challenger's Might: effect 0 SPELL_AURA_MOD_INCREASE_HEALTH_PERCENT, effect 1 SPELL_AURA_MOD_DAMAGE_PERCENT_DONE (all schools)
static constexpr uint32 SPELL_CHALLENGERS_MIGHT = 206150;

/**
 * One keystone run in an instance that a Font of Power switched to Mythic Keystone difficulty.
 *
 * The run counts down CHALLENGE_MODE_COUNTDOWN_SECONDS, then runs the timer until the instance scenario completes.
 * A death adds MythicPlus.DeathPenalty seconds to the elapsed time (MythicPlus.DeathPenaltyFinalAffix while the run
 * carries the season's final affix). On completion the keystone owner's Mythic Keystone is upgraded by the levels the
 * time earned (MapChallengeMode CriteriaCount1-3) and moved to another season pool dungeon, or lowered by one level
 * when the run is over time; every party member in the instance gets a character_mythic_plus_run row.
 * Every hostile creature of the instance carries Challenger's Might for the run's level and affixes.
 */
class TC_GAME_API ChallengeModeRun
{
public:
    ChallengeModeRun(InstanceMap* map, MapChallengeModeEntry const* challengeMode, uint32 level, KeystoneAffixes const& affixes,
        ObjectGuid keystoneOwner, ObjectGuid keystoneItem);

    void Start();
    void Update(uint32 diff);

    void OnPlayerEnter(Player* player);
    void OnPlayerDeath(Player* player);
    void OnScenarioCompleted();
    void Abandon(Player* player);

    ChallengeModeRunState GetState() const { return _state; }
    bool IsActive() const { return _state == ChallengeModeRunState::Countdown || _state == ChallengeModeRunState::Running; }
    MapChallengeModeEntry const* GetChallengeMode() const { return _challengeMode; }
    uint32 GetLevel() const { return _level; }
    KeystoneAffixes const& GetAffixes() const { return _affixes; }
    ObjectGuid GetKeystoneOwner() const { return _keystoneOwner; }
    uint32 GetDeathCount() const { return _deathCount; }
    uint32 GetPenaltyMs() const { return _penaltyMs; }
    uint32 GetTimeLimitMs() const;
    uint32 GetElapsedMs() const;
    // moves the timer so that GetElapsedMs() returns elapsedMs (GM staging of over-time runs)
    void SetElapsedMs(uint32 elapsedMs);
    std::string GetDebugInfo() const;

    // the health and damage multiplier of a keystone level: 7% per level compounding up to +10, 10% per level above
    static double GetLevelMultiplier(uint32 level);
    bool HasAffix(int32 affixId) const;
    // gives a hostile creature of the instance Challenger's Might with the run's level scaling, Fortified on non-boss
    // and Tyrannical on boss creatures folded into its health (effect 0) and damage (effect 1) percentages
    void ApplyScaling(Creature* creature) const;
    // ApplyScaling through the creature's map when that map holds a keystone run
    static void ApplyScalingInRun(Creature* creature);

private:
    void BeginTimer();
    void SendStart(Player* receiver) const;
    void SendElapsedTimer(Player* receiver) const;
    void SendToPlayers(WorldPacket const* packet) const;
    uint32 GetDeathPenaltySeconds() const;
    uint32 ComputeUpgradeLevels(uint32 durationMs) const;
    void UpdateKeystone(int32 levelChange, bool changeDungeon, char const* reason);
    void SaveRuns(uint32 durationMs, bool inTime);

    InstanceMap* _map;
    MapChallengeModeEntry const* _challengeMode;
    uint32 _level;
    KeystoneAffixes _affixes;
    ObjectGuid _keystoneOwner;
    ObjectGuid _keystoneItem;
    ChallengeModeRunState _state;
    uint32 _countdownLeftMs;
    uint32 _timerStartMs;           // GameTime::GetGameTimeMS() when the timer started
    uint32 _penaltyMs;
    uint32 _deathCount;
    uint32 _finalDurationMs;
    time_t _startTime;
};

#endif // TRINITYCORE_CHALLENGE_MODE_RUN_H
