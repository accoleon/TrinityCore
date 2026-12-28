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

#include "DatabaseEnvFwd.h"
#include "Define.h"
#include "MythicPlusMgr.h"
#include "ObjectGuid.h"
#include <ctime>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <vector>

class Creature;
class GameObject;
class InstanceMap;
class Item;
class Player;
class SpellInfo;
class Unit;
class WorldPacket;
class XalatathBargain;
struct Criteria;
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
// Challenger's Burden: effect 0 SPELL_AURA_DUMMY, the seconds a death adds. The client's C_ChallengeMode.GetDeathCount()
// returns the death count times this aura's effect 0 amount (its DB2 base points, 5, when the player has no aura)
static constexpr uint32 SPELL_CHALLENGERS_BURDEN = 206151;

// Xal'atath's Bargain: Pulsar (KeystoneAffix 162)
static constexpr int32 KEYSTONE_AFFIX_XALATATHS_BARGAIN_PULSAR = 162;
static constexpr uint32 NPC_XALATATH_HARBINGER       = 236933;   // summoned by spell 1217019 Xal'atath's Bargain: Pulsar
static constexpr uint32 NPC_VOID_PULSAR              = 257809;
static constexpr uint32 SPELL_VOID_PULSAR_CAST       = 1216815;  // Xal'atath's 4 s cast
static constexpr uint32 SPELL_VOID_PULSAR_ORBIT      = 1216858;  // 15 s: a void pulsar orbits the player
static constexpr uint32 SPELL_VOID_PULSAR_EMPOWER    = 1216943;  // players: 4% mastery, 2% leech, 30 s, 5 stacks
static constexpr uint32 SPELL_XALATATHS_GIFT_PULSAR  = 1216944;  // creatures: +10% damage done, -20% damage taken, 20 s, 5 stacks
// Resilient Keystones: an over-time or reset keystone of this level or higher does not drop below the owner's resilient level
static constexpr uint32 KEYSTONE_RESILIENCE_MIN_LEVEL = 12;
// Xal'atath's Guile: a death costs MythicPlus.DeathPenaltyFinalAffix seconds, never taking the time left below the final minute
static constexpr uint32 KEYSTONE_GUILE_FINAL_MINUTE_MS = 60 * 1000;

// the keystone a finished or reset run changes: everything the change needs, so that it does not depend on the run object
struct ChallengeModeKeystoneChange
{
    ObjectGuid Owner;
    ObjectGuid Item;
    MapChallengeModeEntry const* ChallengeMode = nullptr;
    uint32 Level = 0;
    int32 LevelChange = 0;
    bool ChangeDungeon = false;
    char const* Reason = "";
};

/**
 * One keystone run in an instance that a Font of Power switched to Mythic Keystone difficulty.
 *
 * The run counts down CHALLENGE_MODE_COUNTDOWN_SECONDS, then runs the timer until the instance scenario completes.
 * During the countdown the dungeon's start door closes the way out of the start area; it opens when the timer starts.
 * A death adds MythicPlus.DeathPenalty seconds to the elapsed time (MythicPlus.DeathPenaltyFinalAffix while the run
 * carries the season's final affix). On completion the keystone owner's Mythic Keystone is upgraded by the levels the
 * time earned (MapChallengeMode CriteriaCount1-3) and moved to another season pool dungeon, or lowered by one level
 * when the run is over time; every party member in the instance gets a character_mythic_plus_run row.
 * Every hostile creature of the instance carries Challenger's Might for the run's level and affixes; every player in the
 * instance carries Challenger's Burden with the run's death penalty.
 * No creature drops loot in the run; the end-of-run loot lies in the dungeon's chest, which appears at the completion. An item
 * its owner leaves in it is mailed when the owner leaves the instance.
 * The run reads and writes character_mythic_plus_run asynchronously; its callbacks capture what they need by value and run on
 * the MythicPlusMgr's processors (World::Update), so a run destroyed before they complete (map unload) still changes the keystone.
 */
class TC_GAME_API ChallengeModeRun
{
public:
    ChallengeModeRun(InstanceMap* map, MapChallengeModeEntry const* challengeMode, uint32 level, KeystoneAffixes const& affixes,
        ObjectGuid keystoneOwner, ObjectGuid keystoneItem);
    ~ChallengeModeRun();

    // the death penalty of the next death in milliseconds: 0 under Lindormi's Guidance, MythicPlus.DeathPenaltyFinalAffix seconds
    // under the season's final affix clamped so that the time left does not drop below KEYSTONE_GUILE_FINAL_MINUTE_MS,
    // MythicPlus.DeathPenalty seconds otherwise
    uint32 GetNextDeathPenaltyMs() const;

    void Start();
    void Update(uint32 diff);

    void OnPlayerEnter(Player* player);
    void OnPlayerLeave(Player* player);
    void OnPlayerDeath(Player* player);
    void OnScenarioCompleted();
    // the instance scenario's criteria progress changed: a change of the Enemy Forces total is logged
    void OnScenarioProgress(Criteria const* criteria);
    void Abandon(Player* player);
    // mails the player the items it has left in the end chest
    void MailEndChestLoot(Player* player);

    ChallengeModeRunState GetState() const { return _state; }
    /// The time left of the countdown before the timer starts, 0 outside the countdown.
    uint32 GetCountdownLeftMs() const { return _state == ChallengeModeRunState::Countdown ? _countdownLeftMs : 0; }
    bool IsActive() const { return _state == ChallengeModeRunState::Countdown || _state == ChallengeModeRunState::Running; }
    MapChallengeModeEntry const* GetChallengeMode() const { return _challengeMode; }
    uint32 GetLevel() const { return _level; }
    KeystoneAffixes const& GetAffixes() const { return _affixes; }
    ObjectGuid GetKeystoneOwner() const { return _keystoneOwner; }
    uint32 GetDeathCount() const { return _deathCount; }
    uint32 GetPenaltyMs() const { return _penaltyMs; }
    // the chest with the end-of-run loot, empty before the completion or in a dungeon without one
    ObjectGuid GetEndChest() const { return _endChest; }
    uint32 GetMsSinceCompletion() const;
    uint32 GetTimeLimitMs() const;
    uint32 GetElapsedMs() const;
    // moves the timer so that GetElapsedMs() returns elapsedMs (GM staging of over-time runs)
    void SetElapsedMs(uint32 elapsedMs);
    std::string GetDebugInfo() const;
    // GM staging of an instance unload in the same server tick as the completion, before the run's database callbacks
    // complete: the instance destroys the run right after OnScenarioCompleted
    void SetDiscardAtCompletion(bool discard) { _discardAtCompletion = discard; }
    bool IsDiscardAtCompletion() const { return _discardAtCompletion; }

    // the health and damage multiplier of a keystone level: 7% per level compounding up to +10, 10% per level above
    static double GetLevelMultiplier(uint32 level);
    bool HasAffix(int32 affixId) const;
    // gives a hostile creature of the instance Challenger's Might with the run's level scaling, Fortified on non-boss
    // and Tyrannical on boss creatures folded into its health (effect 0) and damage (effect 1) percentages
    void ApplyScaling(Creature* creature) const;
    // the factor the keystone puts on the damage a creature does now: Challenger's Might's damage effect (level, Fortified,
    // Tyrannical) and every Xal'atath's Gift on it, on its owner for a totem (whose spells take the owner's damage-done auras);
    // 1 without them
    static double GetDamageFactor(Unit const* caster);
    // whether that factor is in a hit of the spell (nullptr: a melee swing): not in a share of the target's health, an amount a
    // script sets, or a spell that ignores its caster's modifiers
    static bool IsDamageScaled(SpellInfo const* spellInfo, bool periodic);
    // ApplyScaling through the creature's map when that map holds a keystone run
    static void ApplyScalingInRun(Creature* creature);

    // the lowest of the character's best in-time keystone levels over every season pool dungeon this season (0 when a pool
    // dungeon has no in-time run): the level its keystones keep after a failed run of KEYSTONE_RESILIENCE_MIN_LEVEL or higher
    // (a synchronous read for the GM commands; a run reads it asynchronously)
    static uint32 GetResilientLevel(ObjectGuid::LowType guid);
    // the resilient level from the rows of CHAR_SEL_CHARACTER_MYTHIC_PLUS_BEST_IN_TIME
    static uint32 ComputeResilientLevel(PreparedQueryResult const& result);
    // the player's own Void Pulsar (own) or the first Void Pulsar of another player (GM staging of a contact)
    Creature* FindVoidPulsar(Player* player, bool own) const;
    // the run's Xal'atath's Bargain: Ascendant, Voidbound or Devour, nullptr before the timer starts or without one
    XalatathBargain* GetBargain() const { return _bargain.get(); }

private:
    struct VoidPulsar
    {
        ObjectGuid Pulsar;
        ObjectGuid Owner;
        uint32 ExpireMs;    // GameTime::GetGameTimeMS() when the pulsar releases its energy to the creatures
        float Angle;
        bool OwnerTouchLogged;
    };

    void BeginTimer();
    void UpdatePulsar(uint32 diff);
    Creature* SummonXalatath(Player* near);
    void SpawnVoidPulsars();
    void UpdateVoidPulsars(uint32 diff);
    void SoakVoidPulsar(VoidPulsar const& pulsar, Creature* pulsarCreature, Player* soaker);
    void ReleaseVoidPulsar(VoidPulsar const& pulsar, Creature* pulsarCreature);
    void DespawnVoidPulsars();
    // puts a gameobject that does not respawn into the instance, visible to the player's phase; nullptr when it cannot be created
    GameObject* AddGameObject(uint32 entry, Position const& pos, Player const* phaseOf) const;
    void CloseStartDoor();
    void OpenStartDoor() const;
    void RemoveStartDoor();
    void SendStart(Player* receiver) const;
    void SendElapsedTimer(Player* receiver) const;
    void SendToPlayers(WorldPacket const* packet) const;
    // the end chest with each owner's items as its personal loot; false when the dungeon has none
    bool SpawnEndChest(std::vector<Player*> const& players, std::vector<MythicPlusLootResult> const& loot);
    void ApplyBurden(Player* player) const;
    int32 GetDeathPenaltyAffix() const;
    uint32 GetDeathPenaltySeconds() const;
    uint32 ComputeUpgradeLevels(uint32 durationMs) const;
    ChallengeModeKeystoneChange MakeKeystoneChange(int32 levelChange, bool changeDungeon, char const* reason) const;
    // a failed keystone of KEYSTONE_RESILIENCE_MIN_LEVEL or higher reads the owner's resilient level first, asynchronously
    static void UpdateKeystone(ChallengeModeKeystoneChange const& change);
    static void ChangeKeystone(ChallengeModeKeystoneChange const& change, std::optional<uint32> resilientLevel);
    // commits the party's character_mythic_plus_run rows asynchronously, then calls afterSave
    void SaveRuns(uint32 durationMs, bool inTime, float runScore, std::function<void()> afterSave);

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
    uint32 _completedMs = 0;        // GameTime::GetGameTimeMS() at the completion
    ObjectGuid _endChest;
    ObjectGuid _startDoor;
    time_t _startTime;
    bool _discardAtCompletion = false;
    // the scenario's Enemy Forces total and the amount it needs, as last read while the step that holds them was current
    uint64 _forces = 0;
    uint64 _forcesNeeded = 0;

    // Xal'atath's Bargain: Pulsar
    ObjectGuid _xalatath;
    uint32 _pulsarCombatMs;         // combat time since the last Void Pulsar cast
    uint32 _pulsarCastLeftMs;       // the running Void Pulsar cast, 0 when none
    uint32 _pulsarMoveMs;
    std::vector<VoidPulsar> _voidPulsars;
    std::unique_ptr<XalatathBargain> _bargain;
};

#endif // TRINITYCORE_CHALLENGE_MODE_RUN_H
