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

#include "ChallengeModeRun.h"
#include "WeeklyRewards.h"
#include "CharacterDatabase.h"
#include "Config.h"
#include "Creature.h"
#include "DatabaseEnv.h"
#include "DB2Stores.h"
#include "GameTime.h"
#include "InstanceScript.h"
#include "Group.h"
#include "Item.h"
#include "Log.h"
#include "Map.h"
#include "MiscPackets.h"
#include "MythicPlusPackets.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "Containers.h"
#include "Random.h"
#include "SpellAuraEffects.h"
#include "SpellAuras.h"
#include "SpellMgr.h"
#include "StringFormat.h"
#include "World.h"
#include "WorldSession.h"
#include <algorithm>
#include <cmath>

namespace
{
constexpr int32 KEYSTONE_AFFIX_TYRANNICAL = 9;
constexpr int32 KEYSTONE_AFFIX_FORTIFIED  = 10;

// KeystoneAffix.db2 text. Tyrannical: bosses +25% health, bosses and their minions +15% damage.
// Fortified: non-boss enemies (boss minions included) +20% health, +20% damage.
constexpr double TYRANNICAL_HEALTH = 1.25;
constexpr double TYRANNICAL_DAMAGE = 1.15;
constexpr double FORTIFIED_HEALTH  = 1.20;
constexpr double FORTIFIED_DAMAGE  = 1.20;
}

ChallengeModeRun::ChallengeModeRun(InstanceMap* map, MapChallengeModeEntry const* challengeMode, uint32 level, KeystoneAffixes const& affixes,
    ObjectGuid keystoneOwner, ObjectGuid keystoneItem) : _map(map), _challengeMode(challengeMode), _level(level), _affixes(affixes),
    _keystoneOwner(keystoneOwner), _keystoneItem(keystoneItem), _state(ChallengeModeRunState::Countdown),
    _countdownLeftMs(CHALLENGE_MODE_COUNTDOWN_SECONDS * IN_MILLISECONDS), _timerStartMs(0), _penaltyMs(0), _deathCount(0),
    _finalDurationMs(0), _startTime(GameTime::GetGameTime())
{
}

void ChallengeModeRun::Start()
{
    _map->DoOnPlayers([this](Player* player)
    {
        SendStart(player);

        WorldPackets::Misc::StartTimer startTimer;
        startTimer.Type = CountdownTimerType::ChallengeMode;
        startTimer.TotalTime = Seconds(CHALLENGE_MODE_COUNTDOWN_SECONDS);
        startTimer.TimeLeft = Seconds(CHALLENGE_MODE_COUNTDOWN_SECONDS);
        player->SendDirectMessage(startTimer.Write());
    });

    TC_LOG_INFO("server.mythicplus", "Mythic+: {} started keystone {} +{} in instance {} (map {}), affixes {} {} {} {}, {} players, countdown {} s",
        _keystoneOwner.ToString(), _challengeMode->ID, _level, _map->GetInstanceId(), _map->GetId(), _affixes[0], _affixes[1], _affixes[2], _affixes[3],
        _map->GetPlayersCountExceptGMs(), CHALLENGE_MODE_COUNTDOWN_SECONDS);
}

void ChallengeModeRun::Update(uint32 diff)
{
    if (_state != ChallengeModeRunState::Countdown)
        return;

    if (_countdownLeftMs > diff)
    {
        _countdownLeftMs -= diff;
        return;
    }

    _countdownLeftMs = 0;
    BeginTimer();
}

void ChallengeModeRun::BeginTimer()
{
    _state = ChallengeModeRunState::Running;
    _timerStartMs = GameTime::GetGameTimeMS();
    _startTime = GameTime::GetGameTime();

    _map->DoOnPlayers([this](Player* player)
    {
        SendElapsedTimer(player);
    });

    TC_LOG_INFO("server.mythicplus", "Mythic+: timer started for keystone {} +{} in instance {}, limit {} s", _challengeMode->ID, _level, _map->GetInstanceId(),
        GetTimeLimitMs() / IN_MILLISECONDS);
}

void ChallengeModeRun::OnPlayerEnter(Player* player)
{
    if (!IsActive())
        return;

    SendStart(player);
    if (_state == ChallengeModeRunState::Running)
        SendElapsedTimer(player);
}

void ChallengeModeRun::OnPlayerDeath(Player* player)
{
    if (_state != ChallengeModeRunState::Running)
        return;

    ++_deathCount;
    _penaltyMs += GetDeathPenaltySeconds() * IN_MILLISECONDS;

    WorldPackets::MythicPlus::ChallengeModeUpdateDeathCount deathCount;
    deathCount.NewDeathCount = _deathCount;
    SendToPlayers(deathCount.Write());

    _map->DoOnPlayers([this](Player* member)
    {
        SendElapsedTimer(member);
    });

    TC_LOG_INFO("server.mythicplus", "Mythic+: {} died in keystone {} +{} (instance {}): death count {}, penalty {} s, elapsed {} s",
        player->GetName(), _challengeMode->ID, _level, _map->GetInstanceId(), _deathCount, _penaltyMs / IN_MILLISECONDS, GetElapsedMs() / IN_MILLISECONDS);
}

void ChallengeModeRun::OnScenarioCompleted()
{
    if (_state != ChallengeModeRunState::Running)
        return;

    _finalDurationMs = GetElapsedMs();
    _state = ChallengeModeRunState::Completed;

    uint32 upgradeLevels = ComputeUpgradeLevels(_finalDurationMs);
    bool inTime = upgradeLevels > 0;

    WorldPackets::MythicPlus::StopElapsedTimer stopTimer;
    stopTimer.TimerID = CHALLENGE_MODE_ELAPSED_TIMER_ID;
    stopTimer.KeepTimer = true;
    SendToPlayers(stopTimer.Write());

    WorldPackets::MythicPlus::ChallengeModeComplete complete;
    complete.Run.MapChallengeModeID = _challengeMode->ID;
    complete.Run.Completed = inTime;
    complete.Run.Level = _level;
    complete.Run.DurationMs = _finalDurationMs;
    complete.Run.StartDate = _startTime;
    complete.Run.CompletionDate = GameTime::GetGameTime();
    complete.Run.Season = sMythicPlusMgr->GetSeasonNumber();
    for (std::size_t i = 0; i < MAX_KEYSTONE_AFFIXES; ++i)
        complete.Run.KeystoneAffixIDs[i] = _affixes[i];

    _map->DoOnPlayers([&](Player* player)
    {
        WorldPackets::MythicPlus::MythicPlusMember member;
        member.GUID = player->GetGUID();
        member.NativeRealmAddress = GetVirtualRealmAddress();
        member.VirtualRealmAddress = GetVirtualRealmAddress();
        member.ChrSpecializationID = AsUnderlyingType(player->GetPrimarySpecialization());
        member.RaceID = player->GetRace();
        member.ItemLevel = int32(player->GetAverageItemLevel());
        complete.Run.Members.push_back(member);

        WorldPackets::MythicPlus::ChallengeModeCompletionMember completionMember;
        completionMember.GUID = player->GetGUID();
        completionMember.Name = player->GetName();
        complete.Members.push_back(completionMember);
    });

    SendToPlayers(complete.Write());

    TC_LOG_INFO("server.mythicplus", "Mythic+: keystone {} +{} completed in instance {}: {} ms (limit {} ms, {} deaths, penalty {} ms), {} - {} upgrade level(s), {} members",
        _challengeMode->ID, _level, _map->GetInstanceId(), _finalDurationMs, GetTimeLimitMs(), _deathCount, _penaltyMs,
        inTime ? "in time" : "over time", upgradeLevels, complete.Members.size());

    SaveRuns(_finalDurationMs, inTime);

    // in time: up by the earned levels, another season dungeon; over time: down one level, another season dungeon
    UpdateKeystone(inTime ? int32(upgradeLevels) : -1, true, inTime ? "in time" : "over time");

    _map->DoOnPlayers([](Player* player)
    {
        player->GetSession()->SendMythicPlusAllMapStats();
    });
}

void ChallengeModeRun::Abandon(Player* player)
{
    if (!IsActive())
        return;

    _state = ChallengeModeRunState::Abandoned;

    WorldPackets::MythicPlus::StopElapsedTimer stopTimer;
    stopTimer.TimerID = CHALLENGE_MODE_ELAPSED_TIMER_ID;
    stopTimer.KeepTimer = false;
    SendToPlayers(stopTimer.Write());

    WorldPackets::MythicPlus::ChallengeModeReset reset;
    reset.MapID = _map->GetId();
    SendToPlayers(reset.Write());

    TC_LOG_INFO("server.mythicplus", "Mythic+: {} reset keystone {} +{} in instance {} after {} s", player ? player->GetName() : std::string("<server>"),
        _challengeMode->ID, _level, _map->GetInstanceId(), GetElapsedMs() / IN_MILLISECONDS);

    UpdateKeystone(-1, false, "reset");
}

uint32 ChallengeModeRun::GetTimeLimitMs() const
{
    return uint32(_challengeMode->CriteriaCount[0]) * IN_MILLISECONDS;
}

uint32 ChallengeModeRun::GetElapsedMs() const
{
    switch (_state)
    {
        case ChallengeModeRunState::Countdown:
            return 0;
        case ChallengeModeRunState::Completed:
            return _finalDurationMs;
        default:
            return getMSTimeDiff(_timerStartMs, GameTime::GetGameTimeMS()) + _penaltyMs;
    }
}

void ChallengeModeRun::SetElapsedMs(uint32 elapsedMs)
{
    if (_state != ChallengeModeRunState::Running)
        return;

    uint32 timerMs = elapsedMs > _penaltyMs ? elapsedMs - _penaltyMs : 0;
    _timerStartMs = GameTime::GetGameTimeMS() - timerMs;
    _startTime = GameTime::GetGameTime() - timerMs / IN_MILLISECONDS;

    _map->DoOnPlayers([this](Player* player)
    {
        SendElapsedTimer(player);
    });
}

std::string ChallengeModeRun::GetDebugInfo() const
{
    static char const* const StateNames[] = { "countdown", "running", "completed", "abandoned" };
    return Trinity::StringFormat("keystone {} +{} owner {} state {} elapsed {} s / {} s, deaths {} (penalty {} s), affixes {} {} {} {}",
        _challengeMode->ID, _level, _keystoneOwner.ToString(), StateNames[AsUnderlyingType(_state)], GetElapsedMs() / IN_MILLISECONDS,
        GetTimeLimitMs() / IN_MILLISECONDS, _deathCount, _penaltyMs / IN_MILLISECONDS, _affixes[0], _affixes[1], _affixes[2], _affixes[3]);
}

double ChallengeModeRun::GetLevelMultiplier(uint32 level)
{
    int32 compoundLevels = std::min<int32>(int32(level), 10) - 1;
    int32 highLevels = std::max<int32>(int32(level) - 10, 0);
    return std::pow(1.07, std::max(compoundLevels, 0)) * std::pow(1.10, highLevels);
}

bool ChallengeModeRun::HasAffix(int32 affixId) const
{
    return std::find(_affixes.begin(), _affixes.end(), affixId) != _affixes.end();
}

void ChallengeModeRun::ApplyScaling(Creature* creature) const
{
    if (_state == ChallengeModeRunState::Abandoned || !creature->IsInWorld() || !creature->IsAlive())
        return;

    if (creature->IsCritter() || creature->IsTotem() || creature->IsPet() || creature->IsControlledByPlayer() || creature->GetCharmerOrOwnerGUID().IsPlayer())
        return;

    FactionTemplateEntry const* faction = creature->GetFactionTemplateEntry();
    if (!faction || !faction->IsHostileToPlayers())
        return;

    SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(SPELL_CHALLENGERS_MIGHT, DIFFICULTY_NONE);
    if (!spellInfo)
        return;

    bool boss = creature->IsDungeonBoss() || creature->isWorldBoss();
    bool minion = false;
    if (InstanceScript const* instanceScript = creature->GetInstanceScript())
    {
        boss = boss || instanceScript->IsEncounterBoss(creature);
        minion = !boss && instanceScript->IsBossMinion(creature);
    }

    double health = GetLevelMultiplier(_level);
    double damage = health;
    if (HasAffix(KEYSTONE_AFFIX_TYRANNICAL))
    {
        if (boss)
            health *= TYRANNICAL_HEALTH;
        if (boss || minion)
            damage *= TYRANNICAL_DAMAGE;
    }
    if (!boss && HasAffix(KEYSTONE_AFFIX_FORTIFIED))
    {
        health *= FORTIFIED_HEALTH;
        damage *= FORTIFIED_DAMAGE;
    }

    std::array<SpellEffectValue, MAX_SPELL_EFFECTS> amounts = { };
    amounts[EFFECT_0] = std::round((health - 1.0) * 100.0);
    amounts[EFFECT_1] = std::round((damage - 1.0) * 100.0);

    // a refresh (respawn in place, evade) starts again from the creature's unscaled health
    creature->RemoveAurasDueToSpell(SPELL_CHALLENGERS_MIGHT);
    uint64 maxHealthBefore = creature->GetMaxHealth();

    // only the health and damage effects: the spell's other effects belong to retired affixes
    ObjectGuid castId = ObjectGuid::Create<HighGuid::Cast>(SPELL_CAST_SOURCE_NORMAL, _map->GetId(), SPELL_CHALLENGERS_MIGHT, _map->GenerateLowGuid<HighGuid::Cast>());
    AuraCreateInfo createInfo(castId, spellInfo, _map->GetDifficultyID(), (1 << EFFECT_0) | (1 << EFFECT_1), creature);
    createInfo.SetCaster(creature);
    createInfo.SetBaseAmount(amounts.data());
    Aura* aura = Aura::TryRefreshStackOrCreate(createInfo);
    if (!aura)
    {
        TC_LOG_ERROR("server.mythicplus", "Mythic+: Challenger's Might could not be applied to {}", creature->GetGUID().ToString());
        return;
    }
    aura->ApplyForTargets();

    AuraEffect const* healthEffect = aura->GetEffect(EFFECT_0);
    AuraEffect const* damageEffect = aura->GetEffect(EFFECT_1);
    TC_LOG_DEBUG("server.mythicplus", "Mythic+: Challenger's Might on {} ({} entry {} spawn {}) boss {} minion {}: keystone +{} instance {}, health {:+}% damage {:+}%, max health {} -> {}, health {}",
        creature->GetName(), creature->GetGUID().ToString(), creature->GetEntry(), creature->GetSpawnId(), boss ? 1 : 0, minion ? 1 : 0, _level, _map->GetInstanceId(),
        healthEffect ? healthEffect->GetAmount() : 0, damageEffect ? damageEffect->GetAmount() : 0, maxHealthBefore, creature->GetMaxHealth(), creature->GetHealth());
}

void ChallengeModeRun::ApplyScalingInRun(Creature* creature)
{
    InstanceMap* map = creature->GetMap()->ToInstanceMap();
    if (!map)
        return;

    if (ChallengeModeRun const* run = map->GetChallengeModeRun())
        run->ApplyScaling(creature);
}

void ChallengeModeRun::SendStart(Player* receiver) const
{
    WorldPackets::MythicPlus::ChallengeModeStart start;
    start.MapID = _map->GetId();
    start.ChallengeID = _challengeMode->ID;
    start.ChallengeLevel = _level;
    for (int32 affix : _affixes)
        if (affix)
            start.Affixes.push_back(affix);
    start.DeathCount = _deathCount;
    start.WasActiveKeystoneCharged = true;
    receiver->SendDirectMessage(start.Write());
}

void ChallengeModeRun::SendElapsedTimer(Player* receiver) const
{
    WorldPackets::MythicPlus::StartElapsedTimer timer;
    timer.TimerID = CHALLENGE_MODE_ELAPSED_TIMER_ID;
    timer.CurrentDuration = GetElapsedMs() / IN_MILLISECONDS;
    receiver->SendDirectMessage(timer.Write());
}

void ChallengeModeRun::SendToPlayers(WorldPacket const* packet) const
{
    _map->SendToPlayers(packet);
}

uint32 ChallengeModeRun::GetDeathPenaltySeconds() const
{
    int32 finalAffix = sMythicPlusMgr->GetFinalAffix();
    if (finalAffix && std::find(_affixes.begin(), _affixes.end(), finalAffix) != _affixes.end())
        return sConfigMgr->GetIntDefault("MythicPlus.DeathPenaltyFinalAffix", 15);

    return sConfigMgr->GetIntDefault("MythicPlus.DeathPenalty", 5);
}

uint32 ChallengeModeRun::ComputeUpgradeLevels(uint32 durationMs) const
{
    // CriteriaCount1-3: the +1, +2 and +3 time limits in seconds, the shortest last
    uint32 levels = 0;
    for (std::size_t i = 0; i < 3; ++i)
        if (_challengeMode->CriteriaCount[i] > 0 && durationMs <= uint32(_challengeMode->CriteriaCount[i]) * IN_MILLISECONDS)
            levels = i + 1;

    return levels;
}

void ChallengeModeRun::UpdateKeystone(int32 levelChange, bool changeDungeon, char const* reason)
{
    Player* owner = ObjectAccessor::FindConnectedPlayer(_keystoneOwner);
    if (!owner)
    {
        TC_LOG_ERROR("server.mythicplus", "Mythic+: keystone owner {} is offline, the keystone is not changed ({})", _keystoneOwner.ToString(), reason);
        return;
    }

    Item* keystone = owner->GetItemByGuid(_keystoneItem);
    if (!keystone)
        keystone = owner->GetItemByEntry(MYTHIC_KEYSTONE_ITEM_ID);
    if (!keystone)
    {
        TC_LOG_ERROR("server.mythicplus", "Mythic+: {} holds no Mythic Keystone, nothing to change ({})", owner->GetName(), reason);
        return;
    }

    uint32 newLevel = uint32(std::max<int32>(2, int32(_level) + levelChange));
    int32 newMap = _challengeMode->ID;
    if (changeDungeon)
    {
        std::vector<int32> candidates;
        for (int32 mapChallengeModeId : sMythicPlusMgr->GetSeasonMaps())
            if (mapChallengeModeId != int32(_challengeMode->ID))
                candidates.push_back(mapChallengeModeId);

        if (!candidates.empty())
            newMap = Trinity::Containers::SelectRandomContainerElement(candidates);
    }

    MythicPlusMgr::SetKeystone(keystone, owner, newMap, newLevel);

    TC_LOG_INFO("server.mythicplus", "Mythic+: {}'s keystone {} +{} -> {} +{} ({})", owner->GetName(), _challengeMode->ID, _level, newMap, newLevel, reason);
}

void ChallengeModeRun::SaveRuns(uint32 durationMs, bool inTime)
{
    time_t completionTime = GameTime::GetGameTime();
    int32 season = sMythicPlusMgr->GetSeasonNumber();

    CharacterDatabaseTransaction trans = CharacterDatabase.BeginTransaction();
    uint32 rows = 0;
    _map->DoOnPlayers([&](Player* player)
    {
        CharacterDatabasePreparedStatement* stmt = CharacterDatabase.GetPreparedStatement(CHAR_INS_CHARACTER_MYTHIC_PLUS_RUN);
        uint8 index = 0;
        stmt->setUInt64(index++, player->GetGUID().GetCounter());
        stmt->setInt32(index++, season);
        stmt->setInt32(index++, _challengeMode->ID);
        stmt->setUInt32(index++, _level);
        stmt->setInt32(index++, int32(durationMs));
        stmt->setInt64(index++, int64(_startTime));
        stmt->setInt64(index++, int64(completionTime));
        stmt->setUInt8(index++, inTime ? 1 : 0);
        for (std::size_t i = 0; i < MAX_KEYSTONE_AFFIXES; ++i)
            stmt->setInt32(index++, _affixes[i]);
        stmt->setFloat(index++, 0.0f);
        stmt->setUInt64(index++, player->GetGUID().GetCounter());
        trans->Append(stmt);
        ++rows;

        sWeeklyRewardMgr->OnKeystoneCompleted(player, _challengeMode, _level);
    });

    CharacterDatabase.DirectCommitTransaction(trans);

    TC_LOG_INFO("server.mythicplus", "Mythic+: saved {} character_mythic_plus_run rows for keystone {} +{} (season {}, {} ms, completedInTime {})",
        rows, _challengeMode->ID, _level, season, durationMs, inTime ? 1 : 0);
}
