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
#include "SeasonCrests.h"
#include "WeeklyRewards.h"
#include "XalatathBargain.h"
#include "BotKeystoneEvents.h"
#include "CriteriaHandler.h"
#include "DeathPenaltyAffix.h"
#include "InstanceScenario.h"
#include "CharacterDatabase.h"
#include "Config.h"
#include "Creature.h"
#include "DatabaseEnv.h"
#include "DB2Stores.h"
#include "GameObject.h"
#include "GameTime.h"
#include "InstanceScript.h"
#include "Group.h"
#include "Item.h"
#include "KeystoneAffixScaling.h"
#include "Log.h"
#include "Loot.h"
#include "LootMgr.h"
#include "Map.h"
#include "MiscPackets.h"
#include "MythicPlusPackets.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "PathGenerator.h"
#include "PhasingHandler.h"
#include "Player.h"
#include "QueryCallback.h"
#include "Transaction.h"
#include "CombatManager.h"
#include "Containers.h"
#include "MotionMaster.h"
#include "TemporarySummon.h"
#include "Random.h"
#include "SpellAuraEffects.h"
#include "Spell.h"
#include "SpellAuras.h"
#include "SpellHistory.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "StringFormat.h"
#include "World.h"
#include "WorldSession.h"
#include <algorithm>
#include <cmath>
#include <fmt/ranges.h>
#include <limits>
#include <unordered_map>

namespace
{
constexpr int32 KEYSTONE_AFFIX_TYRANNICAL = 9;
constexpr int32 KEYSTONE_AFFIX_FORTIFIED  = 10;

// The spell category the combat potions share (SpellCategories Category of Light's Potential 1236616, Liquid Luster 1295132).
// Retail players drink one during the countdown and another at their first pull, inside its 300 s cooldown.
constexpr uint32 SPELL_CATEGORY_COMBAT_POTION = 4;

// Xal'atath's Bargain: Pulsar. The 15 s orbit (spell 1216858 duration), the 4 s cast (1216815) and the 60 s between casts
// (the shortest interval in Warcraft Logs keystone runs with affix 162) are retail facts; the orbit radius and period and the
// contact radius are not published.
constexpr uint32 VOID_PULSAR_INTERVAL_MS     = 60 * IN_MILLISECONDS;
constexpr uint32 VOID_PULSAR_LIFETIME_MS     = 15 * IN_MILLISECONDS;
constexpr uint32 VOID_PULSAR_MOVE_STEP_MS    = 250;
constexpr float  VOID_PULSAR_ORBIT_RADIUS    = 5.0f;
constexpr float  VOID_PULSAR_ORBIT_PERIOD_S  = 8.0f;
constexpr float  VOID_PULSAR_CONTACT_RADIUS  = 2.0f;

// how far from the final boss the end chest stands in a dungeon whose chest position is not known
constexpr float END_CHEST_BOSS_DISTANCE = 8.0f;

// a point on the floor in front of the object that a walk from it reaches, else the floor under the object; it faces the object
Position GetPositionBeside(WorldObject* origin)
{
    Position floor = origin->GetPosition();
    origin->UpdateGroundPositionZ(floor.GetPositionX(), floor.GetPositionY(), floor.m_positionZ);

    Position pos = origin->GetFirstCollisionPosition(END_CHEST_BOSS_DISTANCE, 0.0f);
    PathGenerator path(origin);
    if (!path.CalculatePath(floor.GetPositionX(), floor.GetPositionY(), floor.GetPositionZ(), pos.GetPositionX(), pos.GetPositionY(), pos.GetPositionZ())
        || path.GetPathType() != PATHFIND_NORMAL)
        return floor;

    G3D::Vector3 const& end = path.GetActualEndPosition();
    pos.Relocate(end.x, end.y, end.z);
    origin->UpdateGroundPositionZ(end.x, end.y, pos.m_positionZ);
    pos.SetOrientation(pos.GetAbsoluteAngle(origin));
    return pos;
}
}

ChallengeModeRun::ChallengeModeRun(InstanceMap* map, MapChallengeModeEntry const* challengeMode, uint32 level, KeystoneAffixes const& affixes,
    ObjectGuid keystoneOwner, ObjectGuid keystoneItem) : _map(map), _challengeMode(challengeMode), _level(level), _affixes(affixes),
    _keystoneOwner(keystoneOwner), _keystoneItem(keystoneItem), _state(ChallengeModeRunState::Countdown),
    _countdownLeftMs(CHALLENGE_MODE_COUNTDOWN_SECONDS * IN_MILLISECONDS), _timerStartMs(0), _penaltyMs(0), _deathCount(0),
    _finalDurationMs(0), _startTime(GameTime::GetGameTime()), _pulsarCombatMs(0), _pulsarCastLeftMs(0), _pulsarMoveMs(0)
{
}

ChallengeModeRun::~ChallengeModeRun()
{
    static char const* const StateNames[] = { "countdown", "running", "completed", "abandoned" };
    TC_LOG_INFO("server.mythicplus", "Mythic+: keystone run {} +{} of instance {} destroyed (state {}); its keystone change does not depend on it",
        _challengeMode->ID, _level, _map->GetInstanceId(), StateNames[AsUnderlyingType(_state)]);
}

void ChallengeModeRun::Start()
{
    _map->RestartPatrols();
    CloseStartDoor();

    _map->DoOnPlayers([this](Player* player)
    {
        SendStart(player);
        ApplyBurden(player);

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
    if (_state == ChallengeModeRunState::Running)
    {
        UpdatePulsar(diff);
        if (_bargain)
            _bargain->Update(diff);
        return;
    }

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
    OpenStartDoor();

    if (InstanceScript* instanceScript = _map->GetInstanceScript())
        instanceScript->StartKeystoneCombatResurrections();

    _map->DoOnPlayers([this](Player* player)
    {
        SendElapsedTimer(player);
        // The timer's start ends the potion cooldown: a potion drunk during the countdown leaves the next one usable
        player->GetSpellHistory()->ResetCooldowns([](SpellHistory::CooldownEntry const& cooldown)
        {
            return cooldown.CategoryId == SPELL_CATEGORY_COMBAT_POTION;
        }, true);
    });

    if (InstanceScenario* scenario = _map->GetInstanceScenario())
        scenario->GetProgressBar(_forces, _forcesNeeded);

    BotKeystoneEvents::Started(_map, { _challengeMode->ID, _level }, GetTimeLimitMs());

    TC_LOG_INFO("server.mythicplus", "Mythic+: timer started for keystone {} +{} in instance {}, limit {} s", _challengeMode->ID, _level, _map->GetInstanceId(),
        GetTimeLimitMs() / IN_MILLISECONDS);

    TC_LOG_INFO("server.mythicplus", "Mythic+: Xal'atath's Bargain: Pulsar ({}) {} in keystone {} +{} (instance {}), affixes {} {} {} {}",
        KEYSTONE_AFFIX_XALATATHS_BARGAIN_PULSAR, HasAffix(KEYSTONE_AFFIX_XALATATHS_BARGAIN_PULSAR) ? "active" : "not active",
        _challengeMode->ID, _level, _map->GetInstanceId(), _affixes[0], _affixes[1], _affixes[2], _affixes[3]);

    _bargain = XalatathBargain::Create(this, _map);
    if (_bargain)
        TC_LOG_INFO("server.mythicplus", "Mythic+: Xal'atath's Bargain: {} ({}) active in keystone {} +{} (instance {})", _bargain->GetName(), _bargain->GetAffixId(),
            _challengeMode->ID, _level, _map->GetInstanceId());
}

void ChallengeModeRun::UpdatePulsar(uint32 diff)
{
    if (!HasAffix(KEYSTONE_AFFIX_XALATATHS_BARGAIN_PULSAR))
        return;

    UpdateVoidPulsars(diff);

    if (_pulsarCastLeftMs)
    {
        if (_pulsarCastLeftMs > diff)
        {
            _pulsarCastLeftMs -= diff;
            return;
        }

        _pulsarCastLeftMs = 0;
        SpawnVoidPulsars();
        return;
    }

    // the bargain runs while the party fights: only combat time counts towards the next cast
    Player* fighter = nullptr;
    _map->DoOnPlayers([&fighter](Player* player)
    {
        if (!fighter && player->IsAlive() && player->IsInCombat() && !player->IsGameMaster())
            fighter = player;
    });
    if (!fighter)
        return;

    _pulsarCombatMs += diff;
    if (_pulsarCombatMs < VOID_PULSAR_INTERVAL_MS)
        return;

    _pulsarCombatMs = 0;
    Creature* xalatath = SummonXalatath(fighter);
    SpellInfo const* castInfo = sSpellMgr->GetSpellInfo(SPELL_VOID_PULSAR_CAST, DIFFICULTY_NONE);
    _pulsarCastLeftMs = std::max<uint32>(castInfo ? castInfo->CalcCastTime() : 0, 1);
    SpellCastResult result = SPELL_FAILED_ERROR;
    if (xalatath)
        result = xalatath->CastSpell(xalatath, SPELL_VOID_PULSAR_CAST, CastSpellExtraArgs());

    TC_LOG_INFO("server.mythicplus", "Mythic+: Xal'atath casts Void Pulsar ({}) in keystone {} +{} (instance {}) near {}: cast result {}, pulsars in {} ms",
        SPELL_VOID_PULSAR_CAST, _challengeMode->ID, _level, _map->GetInstanceId(), fighter->GetName(), uint32(result), _pulsarCastLeftMs);
}

Creature* ChallengeModeRun::SummonXalatath(Player* near)
{
    Position pos = near->GetPosition();
    near->MovePositionToFirstCollision(pos, 4.0f, float(M_PI));
    pos.SetOrientation(pos.GetAbsoluteAngle(near));

    if (Creature* xalatath = _map->GetCreature(_xalatath))
    {
        if (xalatath->IsInWorld())
        {
            xalatath->NearTeleportTo(pos);
            return xalatath;
        }
    }

    TempSummon* xalatath = near->SummonCreature(NPC_XALATATH_HARBINGER, pos, TEMPSUMMON_MANUAL_DESPAWN);
    if (!xalatath)
    {
        TC_LOG_ERROR("server.mythicplus", "Mythic+: Xal'atath ({}) could not be summoned in instance {}", NPC_XALATATH_HARBINGER, _map->GetInstanceId());
        return nullptr;
    }

    xalatath->SetUninteractible(true);
    xalatath->SetImmuneToAll(true);
    _xalatath = xalatath->GetGUID();
    return xalatath;
}

void ChallengeModeRun::SpawnVoidPulsars()
{
    Creature* xalatath = _map->GetCreature(_xalatath);
    uint32 now = GameTime::GetGameTimeMS();
    _map->DoOnPlayers([&](Player* player)
    {
        if (!player->IsAlive() || player->IsGameMaster())
            return;

        float angle = player->GetOrientation();
        Position pos(player->GetPositionX() + VOID_PULSAR_ORBIT_RADIUS * std::cos(angle), player->GetPositionY() + VOID_PULSAR_ORBIT_RADIUS * std::sin(angle),
            player->GetPositionZ(), angle);
        TempSummon* pulsar = player->SummonCreature(NPC_VOID_PULSAR, pos, TEMPSUMMON_MANUAL_DESPAWN);
        if (!pulsar)
        {
            TC_LOG_ERROR("server.mythicplus", "Mythic+: Void Pulsar ({}) could not be summoned for {}", NPC_VOID_PULSAR, player->GetName());
            return;
        }

        pulsar->SetUninteractible(true);
        pulsar->SetImmuneToAll(true);
        pulsar->SetDisableGravity(true);
        Unit* caster = xalatath ? static_cast<Unit*>(xalatath) : static_cast<Unit*>(player);
        caster->AddAura(SPELL_VOID_PULSAR_ORBIT, player);
        _voidPulsars.push_back({ pulsar->GetGUID(), player->GetGUID(), now + VOID_PULSAR_LIFETIME_MS, angle, false });

        TC_LOG_INFO("server.mythicplus", "Mythic+: Void Pulsar {} summoned for {} in keystone {} +{} (instance {}): Void Pulsar {} on {}: {}, releases in {} s",
            pulsar->GetGUID().ToString(), player->GetName(), _challengeMode->ID, _level, _map->GetInstanceId(), SPELL_VOID_PULSAR_ORBIT, player->GetName(),
            player->HasAura(SPELL_VOID_PULSAR_ORBIT) ? 1 : 0, VOID_PULSAR_LIFETIME_MS / IN_MILLISECONDS);
    });
}

void ChallengeModeRun::UpdateVoidPulsars(uint32 diff)
{
    if (_voidPulsars.empty())
        return;

    _pulsarMoveMs += diff;
    bool move = _pulsarMoveMs >= VOID_PULSAR_MOVE_STEP_MS;
    float stepSeconds = _pulsarMoveMs / 1000.0f;
    if (move)
        _pulsarMoveMs = 0;

    uint32 now = GameTime::GetGameTimeMS();
    for (std::size_t i = 0; i < _voidPulsars.size();)
    {
        VoidPulsar& pulsar = _voidPulsars[i];
        Creature* pulsarCreature = _map->GetCreature(pulsar.Pulsar);
        Player* owner = ObjectAccessor::GetPlayer(_map, pulsar.Owner);
        if (!pulsarCreature || !owner || !owner->IsAlive())
        {
            TC_LOG_INFO("server.mythicplus", "Mythic+: Void Pulsar {} dropped in instance {}: {}", pulsar.Pulsar.ToString(), _map->GetInstanceId(),
                !pulsarCreature ? "the pulsar is gone" : !owner ? "its player left" : "its player died");
            if (pulsarCreature)
                pulsarCreature->DespawnOrUnsummon();
            if (owner)
                owner->RemoveAurasDueToSpell(SPELL_VOID_PULSAR_ORBIT);
            _voidPulsars.erase(_voidPulsars.begin() + i);
            continue;
        }

        // only another player intercepts a pulsar: its owner's contact does not remove it
        Player* soaker = nullptr;
        bool ownerTouches = false;
        _map->DoOnPlayers([&](Player* player)
        {
            if (soaker || !player->IsAlive() || player->IsGameMaster() || player->GetExactDist2d(pulsarCreature) > VOID_PULSAR_CONTACT_RADIUS
                || std::abs(player->GetPositionZ() - pulsarCreature->GetPositionZ()) > 5.0f)
                return;
            if (player->GetGUID() == pulsar.Owner)
                ownerTouches = true;
            else
                soaker = player;
        });

        if (ownerTouches && !soaker && !pulsar.OwnerTouchLogged)
        {
            pulsar.OwnerTouchLogged = true;
            TC_LOG_INFO("server.mythicplus", "Mythic+: Void Pulsar {} touched by its owner {} in instance {}: not removed (only another player intercepts it)",
                pulsar.Pulsar.ToString(), owner->GetName(), _map->GetInstanceId());
        }

        if (soaker)
        {
            SoakVoidPulsar(pulsar, pulsarCreature, soaker);
            _voidPulsars.erase(_voidPulsars.begin() + i);
            continue;
        }

        if (int32(now - pulsar.ExpireMs) >= 0)
        {
            ReleaseVoidPulsar(pulsar, pulsarCreature);
            _voidPulsars.erase(_voidPulsars.begin() + i);
            continue;
        }

        if (move)
        {
            pulsar.Angle = Position::NormalizeOrientation(pulsar.Angle + float(2 * M_PI) * stepSeconds / VOID_PULSAR_ORBIT_PERIOD_S);
            Position dest(owner->GetPositionX() + VOID_PULSAR_ORBIT_RADIUS * std::cos(pulsar.Angle),
                owner->GetPositionY() + VOID_PULSAR_ORBIT_RADIUS * std::sin(pulsar.Angle), owner->GetPositionZ());
            float speed = std::clamp(pulsarCreature->GetExactDist(dest) / std::max(stepSeconds, 0.05f), 1.0f, 40.0f);
            pulsarCreature->GetMotionMaster()->MovePoint(0, dest, false, {}, speed);
        }
        ++i;
    }
}

void ChallengeModeRun::SoakVoidPulsar(VoidPulsar const& pulsar, Creature* pulsarCreature, Player* soaker)
{
    if (Player* owner = ObjectAccessor::GetPlayer(_map, pulsar.Owner))
        owner->RemoveAurasDueToSpell(SPELL_VOID_PULSAR_ORBIT);

    uint32 empowered = 0;
    _map->DoOnPlayers([&empowered](Player* player)
    {
        if (player->IsAlive() && player->AddAura(SPELL_VOID_PULSAR_EMPOWER, player))
            ++empowered;
    });

    Aura const* empower = soaker->GetAura(SPELL_VOID_PULSAR_EMPOWER);
    TC_LOG_INFO("server.mythicplus", "Mythic+: Void Pulsar {} soaked by {} in instance {}, {} ms before release: Void Pulsar {} on {} players, {} has {} stack(s)",
        pulsar.Pulsar.ToString(), soaker->GetName(), _map->GetInstanceId(), int32(pulsar.ExpireMs - GameTime::GetGameTimeMS()), SPELL_VOID_PULSAR_EMPOWER,
        empowered, soaker->GetName(), empower ? uint32(empower->GetStackAmount()) : 0);

    pulsarCreature->DespawnOrUnsummon();
}

void ChallengeModeRun::ReleaseVoidPulsar(VoidPulsar const& pulsar, Creature* pulsarCreature)
{
    // the energy goes to the creatures fighting the party
    std::vector<Creature*> creatures;
    _map->DoOnPlayers([&creatures](Player* player)
    {
        for (auto const& [guid, ref] : player->GetCombatManager().GetPvECombatRefs())
        {
            Creature* creature = ref->GetOther(player)->ToCreature();
            if (creature && creature->IsAlive() && std::find(creatures.begin(), creatures.end(), creature) == creatures.end())
                creatures.push_back(creature);
        }
    });

    std::vector<std::string> gifted;
    for (Creature* creature : creatures)
        if (Aura const* gift = creature->AddAura(SPELL_XALATATHS_GIFT_PULSAR, creature))
            gifted.push_back(Trinity::StringFormat("{} x{}", creature->GetName(), uint32(gift->GetStackAmount())));

    if (Player* owner = ObjectAccessor::GetPlayer(_map, pulsar.Owner))
        owner->RemoveAurasDueToSpell(SPELL_VOID_PULSAR_ORBIT);

    TC_LOG_INFO("server.mythicplus", "Mythic+: Void Pulsar {} released in instance {}: Xal'atath's Gift {} on {} creature(s) in combat{}{}",
        pulsar.Pulsar.ToString(), _map->GetInstanceId(), SPELL_XALATATHS_GIFT_PULSAR, gifted.size(), gifted.empty() ? "" : ": ",
        fmt::format("{}", fmt::join(gifted, ", ")));

    pulsarCreature->DespawnOrUnsummon();
}

Creature* ChallengeModeRun::FindVoidPulsar(Player* player, bool own) const
{
    for (VoidPulsar const& pulsar : _voidPulsars)
        if ((pulsar.Owner == player->GetGUID()) == own)
            if (Creature* pulsarCreature = _map->GetCreature(pulsar.Pulsar))
                return pulsarCreature;
    return nullptr;
}

void ChallengeModeRun::DespawnVoidPulsars()
{
    for (VoidPulsar const& pulsar : _voidPulsars)
    {
        if (Creature* pulsarCreature = _map->GetCreature(pulsar.Pulsar))
            pulsarCreature->DespawnOrUnsummon();
        if (Player* owner = ObjectAccessor::GetPlayer(_map, pulsar.Owner))
            owner->RemoveAurasDueToSpell(SPELL_VOID_PULSAR_ORBIT);
    }
    _voidPulsars.clear();
    _pulsarCastLeftMs = 0;

    if (Creature* xalatath = _map->GetCreature(_xalatath))
        xalatath->DespawnOrUnsummon();
    _xalatath.Clear();
}

void ChallengeModeRun::OnPlayerEnter(Player* player)
{
    if (!IsActive())
        return;

    SendStart(player);
    ApplyBurden(player);
    if (_state == ChallengeModeRunState::Running)
        SendElapsedTimer(player);
}

void ChallengeModeRun::OnPlayerLeave(Player* player)
{
    player->RemoveAurasDueToSpell(SPELL_CHALLENGERS_BURDEN);
    MailEndChestLoot(player);
}

void ChallengeModeRun::ApplyBurden(Player* player) const
{
    SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(SPELL_CHALLENGERS_BURDEN, DIFFICULTY_NONE);
    if (!spellInfo)
        return;

    std::array<SpellEffectValue, MAX_SPELL_EFFECTS> amounts = { };
    amounts[EFFECT_0] = GetDeathPenaltySeconds();

    // only the death penalty effect: the spell's other effects belong to retired affixes (effect 2 cuts threat by 40%)
    player->RemoveAurasDueToSpell(SPELL_CHALLENGERS_BURDEN);
    ObjectGuid castId = ObjectGuid::Create<HighGuid::Cast>(SPELL_CAST_SOURCE_NORMAL, _map->GetId(), SPELL_CHALLENGERS_BURDEN, _map->GenerateLowGuid<HighGuid::Cast>());
    AuraCreateInfo createInfo(castId, spellInfo, _map->GetDifficultyID(), 1 << EFFECT_0, player);
    createInfo.SetCaster(player);
    createInfo.SetBaseAmount(amounts.data());
    Aura* aura = Aura::TryRefreshStackOrCreate(createInfo);
    if (!aura)
    {
        TC_LOG_ERROR("server.mythicplus", "Mythic+: Challenger's Burden could not be applied to {}", player->GetName());
        return;
    }
    aura->ApplyForTargets();

    AuraEffect const* penaltyEffect = aura->GetEffect(EFFECT_0);
    TC_LOG_INFO("server.mythicplus", "Mythic+: Challenger's Burden {} on {} in keystone {} +{} (instance {}): {} s per death",
        SPELL_CHALLENGERS_BURDEN, player->GetName(), _challengeMode->ID, _level, _map->GetInstanceId(), penaltyEffect ? penaltyEffect->GetAmount() : 0);
}

void ChallengeModeRun::OnPlayerDeath(Player* player)
{
    if (_state != ChallengeModeRunState::Running)
        return;

    uint32 timeLimitMs = GetTimeLimitMs();
    uint32 elapsedBeforeMs = GetElapsedMs();
    uint32 deathPenaltyMs = GetNextDeathPenaltyMs();
    char const* penaltyRule = HasAffix(KEYSTONE_AFFIX_LINDORMIS_GUIDANCE) ? "Lindormi's Guidance"
        : (sMythicPlusMgr->GetFinalAffix() && HasAffix(sMythicPlusMgr->GetFinalAffix())) ? "Xal'atath's Guile, not below the final minute" : "base";
    ++_deathCount;
    _penaltyMs += deathPenaltyMs;

    WorldPackets::MythicPlus::ChallengeModeUpdateDeathCount deathCount;
    deathCount.NewDeathCount = _deathCount;
    SendToPlayers(deathCount.Write());

    _map->DoOnPlayers([this](Player* member)
    {
        SendElapsedTimer(member);
    });

    TC_LOG_INFO("server.mythicplus", "Mythic+: {} died in keystone {} +{} (instance {}): death count {}, penalty {} s, this death {:.1f} s ({}), time left {:.1f} s -> {:.1f} s, elapsed {} s",
        player->GetName(), _challengeMode->ID, _level, _map->GetInstanceId(), _deathCount, _penaltyMs / IN_MILLISECONDS, deathPenaltyMs / 1000.0, penaltyRule,
        (int32(timeLimitMs) - int32(elapsedBeforeMs)) / 1000.0, (int32(timeLimitMs) - int32(GetElapsedMs())) / 1000.0, GetElapsedMs() / IN_MILLISECONDS);

    BotKeystoneEvents::Penalty(_map, { _challengeMode->ID, _level }, player,
        { deathPenaltyMs, _penaltyMs, _deathCount, GetDeathPenaltyAffix(), GetElapsedMs() });
}

void ChallengeModeRun::OnScenarioProgress(Criteria const* criteria)
{
    if (_state != ChallengeModeRunState::Running)
        return;

    InstanceScenario* scenario = _map->GetInstanceScenario();
    uint64 forces = 0, needed = 0;
    if (!scenario || !scenario->GetProgressBar(forces, needed) || forces == _forces)
        return;

    int64 added = int64(forces) - int64(_forces);
    _forces = forces;
    _forcesNeeded = needed;

    uint32 entry = CriteriaType(criteria->Entry->Type) == CriteriaType::KillCreature ? uint32(criteria->Entry->Asset.CreatureID) : 0;
    BotKeystoneEvents::Forces(_map, { _challengeMode->ID, _level }, { _forces, added, _forcesNeeded, criteria->ID, entry, GetElapsedMs() });
}

void ChallengeModeRun::OnScenarioCompleted()
{
    if (_state != ChallengeModeRunState::Running)
        return;

    _finalDurationMs = GetElapsedMs();
    _state = ChallengeModeRunState::Completed;
    _completedMs = GameTime::GetGameTimeMS();
    DespawnVoidPulsars();
    if (_bargain)
        _bargain->Despawn("completion");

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

    std::vector<Player*> players;
    _map->DoOnPlayers([&](Player* player)
    {
        players.push_back(player);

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
        completionMember.IsEligibleForScore = true;
        complete.Members.push_back(completionMember);
    });

    float runScore = sMythicPlusMgr->ComputeRunScore(_level, _finalDurationMs, GetTimeLimitMs());
    complete.Run.RunScore = runScore;

    TC_LOG_INFO("server.mythicplus", "Mythic+: keystone {} +{} completed in instance {}: {} ms (limit {} ms, {} deaths, penalty {} ms), {} - {} upgrade level(s), {} members, run score {:.1f}",
        _challengeMode->ID, _level, _map->GetInstanceId(), _finalDurationMs, GetTimeLimitMs(), _deathCount, _penaltyMs,
        inTime ? "in time" : "over time", upgradeLevels, complete.Members.size(), runScore);

    BotKeystoneEvents::Completed(_map, { _challengeMode->ID, _level },
        { _finalDurationMs, GetTimeLimitMs(), inTime, upgradeLevels, _deathCount, _penaltyMs, _forces, _forcesNeeded });

    // each member gets its own new rating; the client reads the old rating from its DungeonScore update field, which changes
    // after the packet
    for (Player* player : players)
    {
        float oldRating = sMythicPlusMgr->GetPlayerRating(player);
        float previousBest = sMythicPlusMgr->AddPlayerRun(player, complete.Run, runScore);
        float newDungeonScore = sMythicPlusMgr->GetPlayerMapScore(player, _challengeMode->ID);
        float newRating = sMythicPlusMgr->GetPlayerRating(player);

        WorldPackets::MythicPlus::ChallengeModeComplete memberComplete;
        memberComplete.Run = complete.Run;
        memberComplete.Members = complete.Members;
        memberComplete.NewDungeonScore = newRating;
        memberComplete.IsMapRecord = runScore > previousBest;
        player->SendDirectMessage(memberComplete.Write());

        TC_LOG_INFO("server.mythicplus", "Mythic+: score of {} for keystone {} +{}: {}, elapsed {} ms / limit {} ms, run score {:.1f}, previous dungeon best {:.1f}, "
            "new dungeon score {:.1f}, rating {:.1f} -> {:.1f}", player->GetName(), _challengeMode->ID, _level, inTime ? "in time" : "over time",
            _finalDurationMs, GetTimeLimitMs(), runScore, previousBest, newDungeonScore, oldRating, newRating);
    }

    std::vector<MythicPlusLootResult> loot = sMythicPlusMgr->SelectEndOfRunLoot(players, _challengeMode, _level, inTime);
    if (!SpawnEndChest(players, loot))
        for (MythicPlusLootResult& item : loot)
            if (Player* player = ObjectAccessor::GetPlayer(_map, item.PlayerGuid))
                sMythicPlusMgr->GiveEndOfRunItem(player, _challengeMode, item);

    // the keystone and the clients' map stats change once the run's rows are committed
    // in time: up by the earned levels, another season dungeon; over time: down one level, another season dungeon
    ChallengeModeKeystoneChange change = MakeKeystoneChange(inTime ? int32(upgradeLevels) : -1, true, inTime ? "in time" : "over time");
    std::vector<ObjectGuid> members;
    for (Player* player : players)
        members.push_back(player->GetGUID());
    SaveRuns(_finalDurationMs, inTime, runScore, [change, members = std::move(members)]()
    {
        UpdateKeystone(change);

        for (ObjectGuid const& member : members)
            if (Player* player = ObjectAccessor::FindConnectedPlayer(member))
                player->GetSession()->SendMythicPlusAllMapStats();
    });
}

GameObject* ChallengeModeRun::AddGameObject(uint32 entry, Position const& pos, Player const* phaseOf) const
{
    std::unique_ptr<GameObject> object(GameObject::CreateGameObject(entry, _map, pos, QuaternionData::fromEulerAnglesZYX(pos.GetOrientation(), 0.0f, 0.0f),
        InitialPhaseShift(phaseOf), 255, GO_STATE_READY));
    if (object)
    {
        object->SetSpawnedByDefault(false);
        object->SetRespawnTime(0);
        if (_map->AddToMap(object.get()))
            return object.release();
    }

    TC_LOG_ERROR("server.mythicplus", "Mythic+: gameobject {} of keystone {} could not be created at {}", entry, _challengeMode->ID, pos.ToString());
    return nullptr;
}

void ChallengeModeRun::CloseStartDoor()
{
    MythicPlusStartDoor const* startDoor = sMythicPlusMgr->GetStartDoor(_challengeMode->ID);
    if (!startDoor)
        return;

    Player const* phaseOf = nullptr;
    _map->DoOnPlayers([&phaseOf](Player const* player)
    {
        if (!phaseOf)
            phaseOf = player;
    });
    if (!phaseOf)
        return;

    GameObject* door = AddGameObject(startDoor->GameObjectId, startDoor->Pos, phaseOf);
    if (!door)
        return;

    // the template has no lock: a selectable door opens for the player who clicks it
    door->SetFlag(GO_FLAG_NOT_SELECTABLE);
    _startDoor = door->GetGUID();
    TC_LOG_INFO("server.mythicplus", "Mythic+: start door {} closed in instance {} at {}", startDoor->GameObjectId, _map->GetInstanceId(), startDoor->Pos.ToString());
}

void ChallengeModeRun::OpenStartDoor() const
{
    if (GameObject* door = _map->GetGameObject(_startDoor))
    {
        door->SetGoState(GO_STATE_ACTIVE);
        TC_LOG_INFO("server.mythicplus", "Mythic+: start door {} opened in instance {}", door->GetEntry(), _map->GetInstanceId());
    }
}

void ChallengeModeRun::RemoveStartDoor()
{
    if (GameObject* door = _map->GetGameObject(_startDoor))
    {
        door->Delete();
        TC_LOG_INFO("server.mythicplus", "Mythic+: start door {} removed from instance {}", door->GetEntry(), _map->GetInstanceId());
    }
    _startDoor.Clear();
}

bool ChallengeModeRun::SpawnEndChest(std::vector<Player*> const& players, std::vector<MythicPlusLootResult> const& loot)
{
    MythicPlusEndChest const* endChest = sMythicPlusMgr->GetEndChest(_challengeMode->ID);
    if (!endChest || players.empty())
        return false;

    uint32 dungeonEncounterId = sObjectMgr->GetGameObjectTemplate(endChest->GameObjectId)->chest.DungeonEncounter;
    Position pos;
    if (endChest->Pos)
        pos = *endChest->Pos;
    else
    {
        // the final boss's place, a member's when the boss is gone
        WorldObject* origin = players.front();
        if (InstanceScript* script = _map->GetInstanceScript())
            for (uint32 i = 0; i < script->GetEncounterCount(); ++i)
                if (DungeonEncounterEntry const* encounter = script->GetBossDungeonEncounter(i); encounter && encounter->ID == dungeonEncounterId)
                    if (Creature* boss = script->GetCreature(i))
                        origin = boss;
        pos = GetPositionBeside(origin);
    }

    GameObject* chest = AddGameObject(endChest->GameObjectId, pos, players.front());
    if (!chest)
        return false;

    // a chest that is not ready clears its loot when it becomes ready
    chest->SetLootState(GO_READY);

    GuidUnorderedSet owners;
    for (Player* player : players)
    {
        std::unique_ptr<Loot> personalLoot = std::make_unique<Loot>(_map, chest->GetGUID(), LOOT_CHEST, nullptr);
        personalLoot->SetItemContext(ItemContext::MythicPlus_End_of_Run);
        personalLoot->SetDungeonEncounterId(dungeonEncounterId);
        for (MythicPlusLootResult const& result : loot)
        {
            if (result.PlayerGuid != player->GetGUID())
                continue;

            LootItem item(LootStoreItem(result.ItemId, LootStoreItem::Type::Item, 100.0f, false, LOOT_MODE_DEFAULT, 0, 1, 1));
            item.context = ItemContext::MythicPlus_End_of_Run;
            item.count = 1;
            item.LootListId = personalLoot->items.size();
            item.BonusListIDs = result.BonusListIDs;
            personalLoot->items.push_back(std::move(item));
        }
        personalLoot->FillNotNormalLootFor(player);
        chest->m_personalLoot[player->GetGUID()] = std::move(personalLoot);
        owners.insert(player->GetGUID());
    }
    chest->SetTapList(std::move(owners));
    chest->UpdateDynamicFlagsForNearbyPlayers();

    _endChest = chest->GetGUID();
    TC_LOG_INFO("server.mythicplus", "Mythic+: end chest {} of keystone {} +{} (instance {}) at {}: {} items for {} members",
        _endChest.ToString(), _challengeMode->ID, _level, _map->GetInstanceId(), pos.ToString(), loot.size(), players.size());
    return true;
}

void ChallengeModeRun::MailEndChestLoot(Player* player)
{
    GameObject* chest = _endChest.IsEmpty() ? nullptr : _map->GetGameObject(_endChest);
    Loot* loot = chest ? chest->GetLootForPlayer(player) : nullptr;
    if (!loot)
        return;

    for (LootItem& item : loot->items)
    {
        if (item.is_looted || !item.HasAllowedLooter(player->GetGUID()))
            continue;

        MythicPlusLootResult result;
        result.ItemId = item.itemid;
        result.BonusListIDs = item.BonusListIDs;
        if (!sMythicPlusMgr->MailEndOfRunItem(player, _challengeMode, result))
            continue;

        loot->NotifyItemRemoved(item.LootListId, _map);
        item.is_looted = true;
        --loot->unlootedCount;
        TC_LOG_INFO("server.mythicplus", "Mythic+: item {} that {} has left in the end chest of instance {} is mailed", result.ItemId, player->GetName(), _map->GetInstanceId());
    }
}

uint32 ChallengeModeRun::GetMsSinceCompletion() const
{
    return _state == ChallengeModeRunState::Completed ? getMSTimeDiff(_completedMs, GameTime::GetGameTimeMS()) : 0;
}

void ChallengeModeRun::Abandon(Player* player)
{
    if (!IsActive())
        return;

    BotKeystoneEvents::Abandoned(_map, GetElapsedMs());
    _state = ChallengeModeRunState::Abandoned;
    RemoveStartDoor();
    DespawnVoidPulsars();
    if (_bargain)
        _bargain->Despawn("reset");
    _map->DoOnPlayers([](Player* member)
    {
        member->RemoveAurasDueToSpell(SPELL_CHALLENGERS_BURDEN);
    });

    WorldPackets::MythicPlus::StopElapsedTimer stopTimer;
    stopTimer.TimerID = CHALLENGE_MODE_ELAPSED_TIMER_ID;
    stopTimer.KeepTimer = false;
    SendToPlayers(stopTimer.Write());

    WorldPackets::MythicPlus::ChallengeModeReset reset;
    reset.MapID = _map->GetId();
    SendToPlayers(reset.Write());

    TC_LOG_INFO("server.mythicplus", "Mythic+: {} reset keystone {} +{} in instance {} after {} s", player ? player->GetName() : std::string("<server>"),
        _challengeMode->ID, _level, _map->GetInstanceId(), GetElapsedMs() / IN_MILLISECONDS);

    UpdateKeystone(MakeKeystoneChange(-1, false, "reset"));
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

    // Every enemy of the players: a hostile faction, or a neutral one players can attack (a neutral beast that joins its
    // pack's fight). A faction friendly to players, and a creature players cannot attack, keep their own stats.
    FactionTemplateEntry const* faction = creature->GetFactionTemplateEntry();
    bool const attackableNeutral = faction && !faction->IsHostileToPlayers() && !(faction->FriendGroup & FACTION_MASK_PLAYER)
        && !creature->HasUnitFlag(UnitFlags(UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_UNINTERACTIBLE));
    if (!faction || (!faction->IsHostileToPlayers() && !attackableNeutral))
    {
        if (TempSummon const* summon = creature->ToTempSummon(); summon && summon->GetSummonerGUID().IsCreature())
            TC_LOG_INFO("server.mythicplus", "Mythic+: summon {} ({} entry {}) of {} in keystone +{} instance {}: not scaled, faction {} is not an enemy of players",
                creature->GetName(), creature->GetGUID().ToString(), creature->GetEntry(), summon->GetSummonerGUID().ToString(), _level, _map->GetInstanceId(), creature->GetFaction());
        return;
    }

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

    KeystoneAffixScaling::EnemyKind kind = KeystoneAffixScaling::EnemyKind::Other;
    if (boss)
        kind = KeystoneAffixScaling::EnemyKind::Boss;
    else if (minion)
        kind = KeystoneAffixScaling::EnemyKind::BossMinion;
    else if (creature->GetInstanceScript() && creature->GetInstanceScript()->IsUnaffectedByKeystoneAffixes(creature))
        kind = KeystoneAffixScaling::EnemyKind::Unaffected;

    KeystoneAffixScaling::Multipliers affixes = KeystoneAffixScaling::Get(kind, HasAffix(KEYSTONE_AFFIX_TYRANNICAL), HasAffix(KEYSTONE_AFFIX_FORTIFIED));
    double health = GetLevelMultiplier(_level) * affixes.Health;
    double damage = GetLevelMultiplier(_level) * affixes.Damage;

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
    if (TempSummon const* summon = creature->ToTempSummon())
    {
        Creature const* summoner = summon->GetSummonerGUID().IsCreature() ? _map->GetCreature(summon->GetSummonerGUID()) : nullptr;
        TC_LOG_INFO("server.mythicplus", "Mythic+: Challenger's Might on summon {} ({} entry {}) of {} (entry {}, content tuning {}, level {}): keystone +{} instance {}, "
            "health modifier {:.2f} content tuning {} level {}, health {:+}% damage {:+}%, max health {} -> {}, health {}",
            creature->GetName(), creature->GetGUID().ToString(), creature->GetEntry(), summon->GetSummonerGUID().ToString(), summoner ? summoner->GetEntry() : 0,
            summoner ? int32(summoner->m_unitData->ContentTuningID) : 0, summoner ? summoner->GetLevel() : 0, _level, _map->GetInstanceId(),
            creature->GetCreatureDifficulty()->HealthModifier, int32(creature->m_unitData->ContentTuningID), creature->GetLevel(),
            healthEffect ? healthEffect->GetAmount() : 0, damageEffect ? damageEffect->GetAmount() : 0, maxHealthBefore, creature->GetMaxHealth(), creature->GetHealth());
        return;
    }
    TC_LOG_DEBUG("server.mythicplus", "Mythic+: Challenger's Might on {} ({} entry {} spawn {}) boss {} minion {}: keystone +{} instance {}, health {:+}% damage {:+}%, max health {} -> {}, health {}",
        creature->GetName(), creature->GetGUID().ToString(), creature->GetEntry(), creature->GetSpawnId(), boss ? 1 : 0, minion ? 1 : 0, _level, _map->GetInstanceId(),
        healthEffect ? healthEffect->GetAmount() : 0, damageEffect ? damageEffect->GetAmount() : 0, maxHealthBefore, creature->GetMaxHealth(), creature->GetHealth());
}

double ChallengeModeRun::GetDamageFactor(Unit const* caster)
{
    if (caster->IsTotem())
        if (Unit const* owner = caster->GetOwner())
            caster = owner;

    double factor = 1.0;
    for (AuraEffect const* effect : caster->GetAuraEffectsByType(SPELL_AURA_MOD_DAMAGE_PERCENT_DONE))
        switch (effect->GetId())
        {
            case SPELL_CHALLENGERS_MIGHT:
            case SPELL_XALATATHS_GIFT_PULSAR:
            case SPELL_XALATATHS_GIFT_ASCENDANT:
            case SPELL_XALATATHS_GIFT_VOIDBOUND:
            case SPELL_XALATATHS_GIFT_DEVOUR:
                factor *= 1.0 + effect->GetAmount() / 100.0;
                break;
            default:
                break;
        }
    return factor > 0.0 ? factor : 1.0;
}

bool ChallengeModeRun::IsDamageScaled(SpellInfo const* spellInfo, bool periodic)
{
    if (!spellInfo)
        return true;

    bool const ignoreModifiers = spellInfo->HasAttribute(SPELL_ATTR3_IGNORE_CASTER_MODIFIERS);
    bool const ignoreDamageModifiers = spellInfo->HasAttribute(SPELL_ATTR6_IGNORE_CASTER_DAMAGE_MODIFIERS);
    return std::ranges::any_of(spellInfo->GetEffects(), [&](SpellEffectInfo const& effect)
    {
        KeystoneAffixScaling::DamageSource source = KeystoneAffixScaling::DamageSource::Other;
        if (periodic)
        {
            if (effect.IsAura(SPELL_AURA_PERIODIC_DAMAGE) || effect.IsAura(SPELL_AURA_PERIODIC_LEECH))
                source = KeystoneAffixScaling::DamageSource::SpellPoints;
            else if (effect.IsAura(SPELL_AURA_PERIODIC_WEAPON_PERCENT_DAMAGE))
                source = KeystoneAffixScaling::DamageSource::Weapon;
        }
        else if (effect.IsEffect(SPELL_EFFECT_SCHOOL_DAMAGE) || effect.IsEffect(SPELL_EFFECT_HEALTH_LEECH))
            source = KeystoneAffixScaling::DamageSource::SpellPoints;
        else if (effect.IsEffect(SPELL_EFFECT_WEAPON_DAMAGE) || effect.IsEffect(SPELL_EFFECT_WEAPON_DAMAGE_NOSCHOOL)
            || effect.IsEffect(SPELL_EFFECT_NORMALIZED_WEAPON_DMG) || effect.IsEffect(SPELL_EFFECT_WEAPON_PERCENT_DAMAGE))
            source = KeystoneAffixScaling::DamageSource::Weapon;
        return KeystoneAffixScaling::TakesDamageDone(source, ignoreModifiers, ignoreDamageModifiers);
    });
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

int32 ChallengeModeRun::GetDeathPenaltyAffix() const
{
    return SelectDeathPenaltyAffix(_affixes, sMythicPlusMgr->GetFinalAffix(), KEYSTONE_AFFIX_LINDORMIS_GUIDANCE);
}

uint32 ChallengeModeRun::GetDeathPenaltySeconds() const
{
    int32 affix = GetDeathPenaltyAffix();
    if (affix == KEYSTONE_AFFIX_LINDORMIS_GUIDANCE)
        return 0;

    if (affix)
        return sConfigMgr->GetIntDefault("MythicPlus.DeathPenaltyFinalAffix", 15);

    return sConfigMgr->GetIntDefault("MythicPlus.DeathPenalty", 5);
}

uint32 ChallengeModeRun::GetNextDeathPenaltyMs() const
{
    uint32 penaltyMs = GetDeathPenaltySeconds() * IN_MILLISECONDS;
    int32 finalAffix = sMythicPlusMgr->GetFinalAffix();
    if (!finalAffix || !HasAffix(finalAffix) || HasAffix(KEYSTONE_AFFIX_LINDORMIS_GUIDANCE))
        return penaltyMs;

    // Xal'atath's Guile: a death takes time until the final minute of the run, never below it
    uint32 elapsedMs = GetElapsedMs();
    uint32 timeLeftMs = GetTimeLimitMs() > elapsedMs ? GetTimeLimitMs() - elapsedMs : 0;
    uint32 aboveFinalMinuteMs = timeLeftMs > KEYSTONE_GUILE_FINAL_MINUTE_MS ? timeLeftMs - KEYSTONE_GUILE_FINAL_MINUTE_MS : 0;
    return std::min(penaltyMs, aboveFinalMinuteMs);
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

ChallengeModeKeystoneChange ChallengeModeRun::MakeKeystoneChange(int32 levelChange, bool changeDungeon, char const* reason) const
{
    ChallengeModeKeystoneChange change;
    change.Owner = _keystoneOwner;
    change.Item = _keystoneItem;
    change.ChallengeMode = _challengeMode;
    change.Level = _level;
    change.LevelChange = levelChange;
    change.ChangeDungeon = changeDungeon;
    change.Reason = reason;
    return change;
}

void ChallengeModeRun::UpdateKeystone(ChallengeModeKeystoneChange const& change)
{
    if (change.LevelChange >= 0 || change.Level < KEYSTONE_RESILIENCE_MIN_LEVEL || sMythicPlusMgr->GetSeasonMaps().empty())
    {
        ChangeKeystone(change, {});
        return;
    }

    // Resilient Keystones (spell 1220643): a failed keystone of level 12 or higher does not drop below the lowest of the
    // owner's best in-time levels over every season dungeon
    CharacterDatabasePreparedStatement* stmt = CharacterDatabase.GetPreparedStatement(CHAR_SEL_CHARACTER_MYTHIC_PLUS_BEST_IN_TIME);
    stmt->setUInt64(0, change.Owner.GetCounter());
    stmt->setInt32(1, sMythicPlusMgr->GetSeasonNumber());
    sMythicPlusMgr->GetQueryProcessor().AddCallback(CharacterDatabase.AsyncQuery(stmt).WithPreparedCallback([change](PreparedQueryResult result)
    {
        ChangeKeystone(change, ComputeResilientLevel(result));
    }));
}

void ChallengeModeRun::ChangeKeystone(ChallengeModeKeystoneChange const& change, std::optional<uint32> resilientLevel)
{
    Player* owner = ObjectAccessor::FindConnectedPlayer(change.Owner);
    if (!owner)
    {
        TC_LOG_ERROR("server.mythicplus", "Mythic+: keystone owner {} is offline, the keystone is not changed ({})", change.Owner.ToString(), change.Reason);
        return;
    }

    Item* keystone = owner->GetItemByGuid(change.Item);
    if (!keystone)
        keystone = owner->GetItemByEntry(MYTHIC_KEYSTONE_ITEM_ID);
    if (!keystone)
    {
        TC_LOG_ERROR("server.mythicplus", "Mythic+: {} holds no Mythic Keystone, nothing to change ({})", owner->GetName(), change.Reason);
        return;
    }

    uint32 newLevel = uint32(std::max<int32>(2, int32(change.Level) + change.LevelChange));
    if (resilientLevel)
    {
        uint32 floorLevel = std::min(*resilientLevel, change.Level);
        TC_LOG_INFO("server.mythicplus", "Mythic+: {}'s resilient keystone level is +{} ({} pool dungeons): keystone +{} {} -> +{} ({})",
            owner->GetName(), *resilientLevel, sMythicPlusMgr->GetSeasonMaps().size(), change.Level, floorLevel > newLevel ? "kept by Resilient Keystones" : "not resilient",
            std::max(floorLevel, newLevel), change.Reason);
        newLevel = std::max(floorLevel, newLevel);
    }
    int32 newMap = change.ChallengeMode->ID;
    if (change.ChangeDungeon)
    {
        std::vector<int32> candidates;
        for (int32 mapChallengeModeId : sMythicPlusMgr->GetSeasonMaps())
            if (mapChallengeModeId != int32(change.ChallengeMode->ID))
                candidates.push_back(mapChallengeModeId);

        if (!candidates.empty())
            newMap = Trinity::Containers::SelectRandomContainerElement(candidates);
    }

    MythicPlusMgr::SetKeystone(keystone, owner, newMap, newLevel);

    TC_LOG_INFO("server.mythicplus", "Mythic+: {}'s keystone {} +{} -> {} +{} ({})", owner->GetName(), change.ChallengeMode->ID, change.Level, newMap, newLevel, change.Reason);
}

uint32 ChallengeModeRun::GetResilientLevel(ObjectGuid::LowType guid)
{
    std::vector<int32> const& seasonMaps = sMythicPlusMgr->GetSeasonMaps();
    if (seasonMaps.empty())
        return 0;

    CharacterDatabasePreparedStatement* stmt = CharacterDatabase.GetPreparedStatement(CHAR_SEL_CHARACTER_MYTHIC_PLUS_BEST_IN_TIME);
    stmt->setUInt64(0, guid);
    stmt->setInt32(1, sMythicPlusMgr->GetSeasonNumber());

    return ComputeResilientLevel(CharacterDatabase.Query(stmt));
}

uint32 ChallengeModeRun::ComputeResilientLevel(PreparedQueryResult const& result)
{
    std::vector<int32> const& seasonMaps = sMythicPlusMgr->GetSeasonMaps();
    if (seasonMaps.empty())
        return 0;

    std::unordered_map<int32, uint32> best;
    if (result)
    {
        do
        {
            Field* fields = result->Fetch();
            best[fields[0].GetInt32()] = fields[1].GetUInt32();
        } while (result->NextRow());
    }

    uint32 lowest = std::numeric_limits<uint32>::max();
    for (int32 mapChallengeModeId : seasonMaps)
    {
        auto itr = best.find(mapChallengeModeId);
        if (itr == best.end())
            return 0;
        lowest = std::min(lowest, itr->second);
    }
    return lowest;
}

void ChallengeModeRun::SaveRuns(uint32 durationMs, bool inTime, float runScore, std::function<void()> afterSave)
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
        stmt->setFloat(index++, runScore);
        stmt->setUInt64(index++, player->GetGUID().GetCounter());
        trans->Append(stmt);
        ++rows;

        sWeeklyRewardMgr->OnKeystoneCompleted(player, _challengeMode, _level);
        sSeasonCrestMgr->OnKeystoneCompleted(player, _challengeMode, _level);
    });

    sMythicPlusMgr->GetTransactionProcessor().AddCallback(CharacterDatabase.AsyncCommitTransaction(trans)).AfterComplete(
        [rows, season, durationMs, inTime, challengeModeId = _challengeMode->ID, level = _level, afterSave = std::move(afterSave)](bool success)
    {
        TC_LOG_INFO("server.mythicplus", "Mythic+: saved {} character_mythic_plus_run rows for keystone {} +{} (season {}, {} ms, completedInTime {}){}",
            rows, challengeModeId, level, season, durationMs, inTime ? 1 : 0, success ? "" : ": the commit failed");
        if (afterSave)
            afterSave();
    });
}
