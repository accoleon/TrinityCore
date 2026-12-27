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
 * You should have received a copy of the GNU General Public License along with
 * this program. If not, see <http://www.gnu.org/licenses/>.
 */

#include "BotDb.h"
#include "BotEncounter.h"
#include "BotConfig.h"
#include "BotEventLog.h"
#include "BotHealPredict.h"
#include "BotHealProjectMath.h"
#include "BotTakenDamage.h"
#include "BotGatherCapacity.h"
#include "BotLfgMgr.h"
#include "ChallengeModeRun.h"
#include "DatabaseEnv.h"
#include "GameTime.h"
#include "Log.h"
#include "Map.h"
#include "MotionMaster.h"
#include <cmath>
#include "Creature.h"
#include "Player.h"
#include "ObjectAccessor.h"
#include "Spell.h"
#include "SpellAuraDefines.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "StringFormat.h"
#include "Unit.h"
#include <algorithm>
#include <string_view>
#include <vector>

namespace
{
    // The learned store's write-back period, and the hit count after which the moving
    // average stops being the plain mean (each new hit then weighs 1/20).
    constexpr uint32 LEARNED_FLUSH_MS = 60 * IN_MILLISECONDS;
    constexpr uint32 LEARNED_WINDOW_HITS = 20;
    constexpr std::size_t OWN_HITS_KEPT = 8;

    // Whether the keystone's damage factor of the attacker is the one its hit was dealt at. Challenger's Might goes with the
    // creature's death, while a hit in flight keeps the factor of its launch.
    bool FactorKnown(Unit const* attacker)
    {
        InstanceMap const* const map = attacker->GetMap()->ToInstanceMap();
        return attacker->IsAlive() || !map || !map->GetChallengeModeRun();
    }
}

BotHealPredict* BotHealPredict::instance()
{
    static BotHealPredict instance;
    return &instance;
}

void BotHealPredict::Load()
{
    int32 const value = sBotConfig->Heal.PredictMs;
    _predictMs = value > 0 ? uint32(value) : 0;
    BotEvent("Debug", "startup", "heal_predict").By("framework").UInt("predict_ms", _predictMs).Bool("on", _predictMs != 0).Emit();

    // The predicted enemy casts and their lead times per heal action type.
    _incoming = sBotConfig->Heal.IncomingPredict;
    _leadMs[uint8(Lead::Absorb)] = uint32(std::max(0, sBotConfig->Heal.LeadMs.Absorb));
    _leadMs[uint8(Lead::External)] = uint32(std::max(0, sBotConfig->Heal.LeadMs.External));
    _leadMs[uint8(Lead::Heal)] = uint32(std::max(0, sBotConfig->Heal.LeadMs.Heal));
    BotEvent("Debug", "startup", "heal_incoming").By("framework").Bool("on", IsIncomingEnabled()).UInt("lead_absorb_ms", _leadMs[0])
        .UInt("lead_external_ms", _leadMs[1]).UInt("lead_heal_ms", _leadMs[2]).Emit();
}

void BotHealPredict::OnDamage(Unit const* victim, uint64 damage, uint64 absorbed, bool selfTick, bool physical)
{
    if (!IsEnabled() || !victim || (!damage && !absorbed))
        return;
    // A creature's window is only the drain rate a HEALTH_PCT prediction reads.
    if (!victim->IsPlayer() && !IsIncomingEnabled())
        return;
    if (selfTick)
        Add(victim, damage, 0);
    else
        Add(victim, damage, 0, damage, victim->IsPlayer() ? absorbed : 0, physical ? SHARE_PHYSICAL : SHARE_OTHER);
    // The damage a forecast of the player is scored against.
    if (victim->IsPlayer() && damage)
    {
        uint32 const now = GameTime::GetGameTimeMS();
        std::lock_guard<std::mutex> lock(_lock);
        std::vector<std::pair<uint32, uint64>>& landed = _entries[victim->GetGUID()].Landed[uint8(selfTick ? Scored::Own : Scored::Hits)];
        std::erase_if(landed, [now](auto const& hit) { return now - hit.first > SCORED_KEEP_MS; });
        landed.emplace_back(now, damage);
    }
}

void BotHealPredict::OnEnemySpellHit(Unit const* attacker, Unit const* victim, SpellInfo const* spell, uint64 amount)
{
    if (!IsIncomingEnabled() || !attacker || !victim || !spell || !amount || !attacker->IsCreature()
        || attacker->IsControlledByPlayer() || !victim->IsPlayer() || !attacker->GetMap() || !FactorKnown(attacker))
        return;

    double const unreduced = BotTakenRule::Unreduced(double(amount),
        BotTakenDamage::ShareNow(victim, attacker, BotTakenDamage::KindOf(spell, SPELL_DIRECT_DAMAGE)));
    if (unreduced <= 0.0)
        return;
    BotLearnedDamage const hit = BotLearnedDamage::FromHit(unreduced, ChallengeModeRun::GetDamageFactor(attacker),
        ChallengeModeRun::IsDamageScaled(spell, false));
    LearnedKey const key(attacker->GetEntry(), spell->Id, uint8(attacker->GetMap()->GetDifficultyID()));
    {
        std::lock_guard<std::mutex> ownLock(_lock);
        std::vector<float>& own = _ownHits[victim->GetGUID()][{ attacker->GetEntry(), spell->Id }];
        if (own.size() >= OWN_HITS_KEPT)
            own.erase(own.begin());
        own.push_back(float(hit.Total));
    }
    std::unique_lock<std::shared_mutex> lock(_learnedLock);
    LearnedRow& row = _learned[key];
    ++row.Hits;
    row.Average.Average(hit, double(std::min(row.Hits, LEARNED_WINDOW_HITS)));
    row.Dirty = true;
}

namespace
{
    thread_local Spell const* tlHitSpell = nullptr;
    constexpr uint32 CAST_ROOT_KEEP_MS = 30000;
    // A creature's last cast of a spell is kept this long (one fight and its reset).
    constexpr uint32 LAST_CAST_KEEP_MS = 600000;

    // The period of the spell's periodic damage aura (0: none).
    uint32 PeriodicDamagePeriodMs(SpellInfo const* info)
    {
        uint32 period = 0;
        for (SpellEffectInfo const& effect : info->GetEffects())
            if (effect.IsAura() && (effect.ApplyAuraName == SPELL_AURA_PERIODIC_DAMAGE || effect.ApplyAuraName == SPELL_AURA_PERIODIC_LEECH
                || effect.ApplyAuraName == SPELL_AURA_PERIODIC_DAMAGE_PERCENT))
                period = std::max<uint32>(period, effect.ApplyAuraPeriod ? effect.ApplyAuraPeriod : 1000);
        return period;
    }
}

void BotHealPredict::SetHitSpell(Spell const* spell)
{
    tlHitSpell = spell;
}

void BotHealPredict::NoteCastBegin(Spell const* spell)
{
    Unit const* const caster = spell && spell->GetCaster() ? spell->GetCaster()->ToUnit() : nullptr;
    if (!caster || !caster->IsCreature() || caster->IsControlledByPlayer() || spell->IsTriggered() || spell->GetCastTime() <= 0
        || !caster->GetMap()->IsDungeon())
        return;
    // Where the caster stands against the players it fights: the nearest, its victim, and how far it is from its home (a
    // caster that came to the party or one that casts from its spawn).
    Player const* nearest = nullptr;
    float nearestYd = 0.0f;
    caster->GetMap()->DoOnPlayers([&](Player const* player)
    {
        if (!player->IsAlive() || !caster->IsInCombatWith(player))
            return;
        float const yd = caster->GetExactDist(player);
        if (!nearest || yd < nearestYd)
        {
            nearest = player;
            nearestYd = yd;
        }
    });
    Unit const* const victim = caster->GetVictim();
    Position const home = caster->ToCreature()->GetHomePosition();
    BotEvent ev("Combat", "timeline", "enemy_cast_begin");
    ev.By("framework").UInt("caster_entry", caster->GetEntry())
        .UInt("caster_guid", caster->GetGUID().GetCounter()).UInt("spell", spell->GetSpellInfo()->Id)
        .UInt("cast_id", spell->m_castId.GetCounter()).UInt("cast_ms", uint32(spell->GetCastTime())).UInt("map", caster->GetMapId())
        .UInt("instance_id", caster->GetInstanceId()).Real("caster_x", caster->GetPositionX()).Real("caster_y", caster->GetPositionY())
        .Real("home_yd", caster->GetExactDist2d(home.GetPositionX(), home.GetPositionY()))
        .UInt("motion", uint32(caster->GetMotionMaster()->GetCurrentMovementGeneratorType()))
        .Bool("rooted", caster->HasUnitState(UNIT_STATE_ROOT | UNIT_STATE_STUNNED));
    if (nearest)
        ev.Str("nearest", nearest->GetName()).Real("nearest_yd", nearestYd);
    if (victim)
        ev.Str("victim", victim->GetName()).Real("victim_yd", caster->GetExactDist(victim));
    ev.Emit();
}

void BotHealPredict::NoteCastCut(Spell const* spell, ObjectGuid by)
{
    Unit const* const caster = spell->GetCaster() ? spell->GetCaster()->ToUnit() : nullptr;
    if (!caster || !caster->IsCreature() || caster->IsControlledByPlayer() || spell->IsTriggered() || spell->GetCastTime() <= 0
        || !caster->IsInWorld() || !caster->GetMap()->IsDungeon())
        return;
    BotEvent("Combat", "timeline", "enemy_cast_end").By("framework").UInt("caster_entry", caster->GetEntry())
        .UInt("caster_guid", caster->GetGUID().GetCounter()).UInt("spell", spell->GetSpellInfo()->Id).UInt("cast_id", spell->m_castId.GetCounter())
        .UInt("left_ms", uint32(std::max<int32>(0, spell->GetRemainingCastTime()))).UInt("by_guid", by.GetCounter())
        .Bool("held", caster->HasUnitState(UNIT_STATE_CONTROLLED)).Bool("dead", !caster->IsAlive()).UInt("instance_id", caster->GetInstanceId()).Emit();
}

void BotHealPredict::NoteCast(Spell const* spell)
{
    if (!spell)
        return;
    Unit const* const caster = spell->GetCaster() ? spell->GetCaster()->ToUnit() : nullptr;
    // The player's own casts are the ones its own heals are credited to.
    if (caster && caster->IsPlayer() && !spell->IsTriggered() && IsEnabled() && caster->IsInCombat())
    {
        std::lock_guard<std::mutex> lock(_lock);
        _entries[caster->GetGUID()].OwnCasts.Cast(spell->GetSpellInfo()->Id, GameTime::GetGameTimeMS());
        return;
    }
    if (!caster || !caster->IsCreature() || caster->IsControlledByPlayer())
        return;
    // A dungeon creature's cast with a cast bar that went off (it was not interrupted): the casts the kick orders let through.
    if (!spell->IsTriggered() && spell->GetCastTime() > 0 && caster->GetMap()->IsDungeon())
        BotEvent("Combat", "timeline", "enemy_cast").By("framework").UInt("caster_entry", caster->GetEntry())
            .UInt("caster_guid", caster->GetGUID().GetCounter()).UInt("spell", spell->GetSpellInfo()->Id)
            .UInt("cast_id", spell->m_castId.GetCounter()).UInt("cast_ms", uint32(spell->GetCastTime())).UInt("map", caster->GetMapId())
            .UInt("instance_id", caster->GetInstanceId()).Emit();
    if (!IsIncomingEnabled())
        return;
    uint32 const now = GameTime::GetGameTimeMS();
    uint32 root = spell->GetSpellInfo()->Id;
    if (SpellInfo const* const aura = spell->GetTriggeredByAuraSpell())
        root = aura->Id;
    // The cast a raid cooldown window counts from (`BotEncounter::RaidCooldownWindow` reads this stamp).
    if (BotEncounter::IsRaidCooldownCast(spell->GetSpellInfo()->Id))
        BotEvent("Combat", "encounter", "raid_cooldown_cast").By("framework").UInt("caster_entry", caster->GetEntry())
            .UInt("caster_guid", caster->GetGUID().GetCounter()).UInt("spell", spell->GetSpellInfo()->Id)
            .UInt("map", caster->GetMapId()).UInt("instance_id", caster->GetInstanceId()).Bool("triggered", spell->IsTriggered()).Emit();
    std::lock_guard<std::mutex> lock(_rootLock);
    if (!spell->m_originalCastId.IsEmpty() && spell->m_originalCastId != spell->m_castId)
        if (auto const parent = _roots.find(spell->m_originalCastId); parent != _roots.end())
            root = parent->second.first;
    if (_roots.size() > 256)
        std::erase_if(_roots, [now](auto const& e) { return now - e.second.second > CAST_ROOT_KEEP_MS; });
    _roots[spell->m_castId] = { root, now };
    if (_lastCasts.size() > 1024)
        std::erase_if(_lastCasts, [now](auto const& e) { return now - e.second > LAST_CAST_KEEP_MS; });
    _lastCasts[{ caster->GetGUID(), caster->GetInstanceId(), spell->GetSpellInfo()->Id }] = now;
}

void BotHealPredict::NoteEnemyHeal(Unit const* healer, Unit const* target, SpellInfo const* spell, uint32 heal, uint32 gain)
{
    if (!healer || !target || !healer->IsCreature() || healer->IsControlledByPlayer() || !healer->GetMap()->IsDungeon())
        return;
    BotEvent("Combat", "timeline", "enemy_heal").By("framework").UInt("caster_entry", healer->GetEntry())
        .UInt("caster_guid", healer->GetGUID().GetCounter()).UInt("spell", spell ? spell->Id : 0)
        .UInt("target_entry", target->GetEntry()).UInt("heal", heal).UInt("gain", gain)
        .UInt("map", healer->GetMapId()).UInt("instance_id", healer->GetInstanceId()).Emit();
}

uint32 BotHealPredict::LastCastMs(WorldObject const* caster, uint32 spellId) const
{
    if (!caster)
        return 0;
    std::lock_guard<std::mutex> lock(_rootLock);
    auto const found = _lastCasts.find({ caster->GetGUID(), caster->GetInstanceId(), spellId });
    if (found == _lastCasts.end() || GameTime::GetGameTimeMS() - found->second > LAST_CAST_KEEP_MS)
        return 0;
    return found->second;
}

uint32 BotHealPredict::RootOf(Spell const* spell) const
{
    if (!spell)
        return 0;
    if (SpellInfo const* const aura = spell->GetTriggeredByAuraSpell())
        return aura->Id;
    std::lock_guard<std::mutex> lock(_rootLock);
    auto const found = _roots.find(spell->m_castId);
    return found != _roots.end() ? found->second.first : spell->GetSpellInfo()->Id;
}

void BotHealPredict::NoteGatherIncoming(Unit const* attacker, Unit const* victim, SpellInfo const* spell, int32 damageType, uint64 amount) const
{
    BotGatherCapacity::NoteIncoming(attacker, victim, amount, !spell ? 0 : damageType == SPELL_DIRECT_DAMAGE && tlHitSpell
        && tlHitSpell->GetSpellInfo() == spell ? RootOf(tlHitSpell) : spell->Id);
}

void BotHealPredict::OnEnemyHitAbsorbed(Unit const* attacker, Unit const* victim, SpellInfo const* spell, int32 damageType, uint64 absorbed) const
{
    if (!IsIncomingEnabled() || !attacker || !victim || !absorbed || !attacker->IsCreature() || attacker->IsControlledByPlayer() || !victim->IsPlayer())
        return;
    NoteGatherIncoming(attacker, victim, spell, damageType, absorbed);
    // A swing the shields took whole landed as any other: left out, the mean of the rest is too high.
    if (damageType == DIRECT_DAMAGE && !spell && attacker->GetMap() && FactorKnown(attacker))
        if (double const unreduced = BotTakenRule::Unreduced(double(absorbed), BotTakenDamage::ShareNow(victim, attacker, BotTakenDamage::KindOf(nullptr, DIRECT_DAMAGE)));
            unreduced > 0.0)
            NoteSwingDamage(attacker, victim, BotLearnedDamage::FromHit(unreduced, ChallengeModeRun::GetDamageFactor(attacker), ChallengeModeRun::IsDamageScaled(nullptr, false)).Total);
}

void BotHealPredict::OnEnemyDamage(Unit const* attacker, Unit const* victim, SpellInfo const* spell, int32 damageType, uint64 amount)
{
    if (!IsIncomingEnabled() || !attacker || !victim || !amount || !attacker->IsCreature() || attacker->IsControlledByPlayer()
        || !victim->IsPlayer() || !attacker->GetMap())
        return;
    NoteGatherIncoming(attacker, victim, spell, damageType, amount);
    NoteStruck(attacker, victim, spell, damageType, amount);
    if (damageType == SPELL_DIRECT_DAMAGE && spell)
        NoteDummyTick(attacker, victim, spell);
    if (!FactorKnown(attacker))
        return;

    // The spell this damage is credited to: 0 = a melee swing.
    uint32 credit = 0;
    bool buildsUp = false;      // the cast can hit again (a periodic aura, a triggered hit)
    uint32 periodMs = 0;
    if (damageType == DIRECT_DAMAGE && !spell)
        credit = 0;
    else if (damageType == DOT && spell)
    {
        credit = spell->Id;
        buildsUp = true;
        periodMs = PeriodicDamagePeriodMs(spell);
    }
    else if (damageType == SPELL_DIRECT_DAMAGE && spell)
    {
        credit = tlHitSpell && tlHitSpell->GetSpellInfo() == spell ? RootOf(tlHitSpell) : spell->Id;
        SpellInfo const* const root = credit == spell->Id ? spell : sSpellMgr->GetSpellInfo(credit, attacker->GetMap()->GetDifficultyID());
        periodMs = root ? PeriodicDamagePeriodMs(root) : 0;
        buildsUp = credit != spell->Id || periodMs;
    }
    else
        return;

    double const unreduced = BotTakenRule::Unreduced(double(amount), BotTakenDamage::ShareNow(victim, attacker,
        BotTakenDamage::KindOf(damageType == DIRECT_DAMAGE ? nullptr : spell, DamageEffectType(damageType))));
    if (unreduced <= 0.0)
        return;
    BotLearnedDamage const hit = BotLearnedDamage::FromHit(unreduced, ChallengeModeRun::GetDamageFactor(attacker),
        ChallengeModeRun::IsDamageScaled(spell, damageType == DOT));
    uint32 const now = GameTime::GetGameTimeMS();
    uint8 const difficulty = uint8(attacker->GetMap()->GetDifficultyID());
    // A melee swing as the victim took it, per victim (`LandedSwingDamage`).
    if (!credit && damageType == DIRECT_DAMAGE)
        NoteSwingDamage(attacker, victim, hit.Total);
    if (!buildsUp)
    {
        // One swing or one direct hit is a whole cast.
        CastInstance single;
        single.Entry = attacker->GetEntry();
        single.CasterGuid = attacker->GetGUID().GetCounter();
        single.VictimGuid = victim->GetGUID().GetCounter();
        single.SpellId = credit;
        single.Difficulty = difficulty;
        single.FirstMs = single.LastMs = now;
        single.Hits = 1;
        single.Damage = amount;
        single.Unreduced = unreduced;
        single.Learned = hit;
        single.HitSpell = spell ? spell->Id : 0;
        std::unique_lock<std::shared_mutex> lock(_learnedLock);
        CloseInstance(single);
        return;
    }

    InstanceKey const key(attacker->GetGUID(), credit, victim->GetGUID());
    std::unique_lock<std::shared_mutex> lock(_learnedLock);
    CastInstance& instance = _instances[key];
    if (instance.Hits && now - instance.LastMs > instance.IdleMs)
    {
        CloseInstance(instance);
        instance = CastInstance();
    }
    if (!instance.Hits)
    {
        instance.Entry = attacker->GetEntry();
        instance.CasterGuid = attacker->GetGUID().GetCounter();
        instance.VictimGuid = victim->GetGUID().GetCounter();
        instance.SpellId = credit;
        instance.Difficulty = difficulty;
        instance.FirstMs = now;
        instance.PeriodMs = periodMs;
        instance.IdleMs = std::max<uint32>(2500, periodMs + periodMs / 2 + 500);
    }
    instance.LastMs = now;
    ++instance.Hits;
    instance.Damage += amount;
    instance.Unreduced += unreduced;
    instance.Learned += hit;
    if (unreduced > instance.HardestHit)
    {
        instance.HardestHit = unreduced;
        instance.HitSpell = spell->Id;
        instance.HitPeriodic = damageType == DOT;
    }
}

void BotHealPredict::CloseInstance(CastInstance const& instance)
{
    // Under _learnedLock.
    LearnedRow& row = _learned[LearnedKey(instance.Entry, instance.SpellId, instance.Difficulty)];
    ++row.Casts;
    double const weight = double(std::min(row.Casts, LEARNED_WINDOW_HITS));
    // A periodic cast lasts to the end of its last period.
    double const duration = double(instance.LastMs - instance.FirstMs) + (instance.Hits > 1 ? double(instance.PeriodMs) : 0.0);
    row.CastDamage.Average(instance.Learned, weight);
    row.CastHits += (double(instance.Hits) - row.CastHits) / weight;
    row.CastMs += (duration - row.CastMs) / weight;
    row.HitSpell = instance.HitSpell;
    row.HitPeriodic = instance.HitPeriodic;
    row.Dirty = true;
    if (instance.SpellId)       // a melee swing is a cast of one hit: not an event per swing
    BotEvent("Combat", "heal", "learn_cast").By("framework").UInt("entry", instance.Entry).UInt("caster_guid", instance.CasterGuid)
        .UInt("victim_guid", instance.VictimGuid).UInt("spell", instance.SpellId).UInt("total", instance.Damage)
        .Real("unreduced", instance.Unreduced).UInt("hits", instance.Hits)
        .Real("duration_ms", duration).UInt("first_ms", instance.FirstMs).UInt("casts", row.Casts).Real("avg_cast_damage", row.CastDamage.Total)
        .Real("avg_cast_scaled", row.CastDamage.Scaled).Emit();
}

void BotHealPredict::SweepCasts()
{
    if (!IsIncomingEnabled())
        return;
    uint32 const now = GameTime::GetGameTimeMS();
    std::unique_lock<std::shared_mutex> lock(_learnedLock);
    for (auto it = _instances.begin(); it != _instances.end();)
    {
        if (now - it->second.LastMs > it->second.IdleMs)
        {
            CloseInstance(it->second);
            it = _instances.erase(it);
        }
        else
            ++it;
    }
}

void BotHealPredict::OnEnemySwing(Unit const* attacker, Unit const* victim, int32 hitOutcome)
{
    if (!IsIncomingEnabled() || !attacker || !victim || !attacker->IsCreature() || attacker->IsControlledByPlayer()
        || !victim->IsPlayer() || !attacker->GetMap())
        return;
    bool landed;
    switch (hitOutcome)
    {
        case MELEE_HIT_NORMAL: case MELEE_HIT_CRIT: case MELEE_HIT_GLANCING: case MELEE_HIT_CRUSHING: case MELEE_HIT_BLOCK:
            landed = true;
            break;
        default:
            landed = false;
            break;
    }
    SwingVictim const of = SwingVictim::Of(victim->ToPlayer());
    std::lock_guard<std::mutex> lock(_swingLock);
    for (uint32 const key : { of.RoleKey(), of.SpecKey() })
    {
        SwingRow& row = _swings[{ attacker->GetEntry(), uint8(attacker->GetMap()->GetDifficultyID()), key }];
        row.Landed += landed ? 1 : 0;
        ++row.Total;
        if (of.SpecKey() == of.RoleKey())
            break;
    }
}

BotHealPredict::SwingVictim BotHealPredict::SwingVictim::Of(Player const* player)
{
    return { sBotLfgMgr->IsPartyTank(player), uint32(player->GetPrimarySpecialization()) };
}

void BotHealPredict::NoteSwingDamage(Unit const* attacker, Unit const* victim, double damage) const
{
    SwingVictim const of = SwingVictim::Of(victim->ToPlayer());
    std::lock_guard<std::mutex> lock(_swingLock);
    for (uint32 const key : { of.RoleKey(), of.SpecKey() })
    {
        SwingRow& row = _swings[{ attacker->GetEntry(), uint8(attacker->GetMap()->GetDifficultyID()), key }];
        ++row.DamageHits;
        row.Damage += damage;
        if (of.SpecKey() == of.RoleKey())
            break;
    }
}

BotHealPredict::SwingRow const* BotHealPredict::SwingRowOf(uint32 entry, uint8 difficulty, SwingVictim victim, uint32 SwingRow::* count) const
{
    constexpr uint32 LEAST_SWINGS = 10;
    for (uint32 const key : { victim.SpecKey(), victim.RoleKey() })
        if (auto const itr = _swings.find({ entry, difficulty, key }); itr != _swings.end() && itr->second.*count >= LEAST_SWINGS)
            return &itr->second;
    return nullptr;
}

bool BotHealPredict::LandedSwingDamage(uint32 entry, uint8 difficulty, SwingVictim victim, double factor, float& average) const
{
    std::lock_guard<std::mutex> lock(_swingLock);
    SwingRow const* const row = SwingRowOf(entry, difficulty, victim, &SwingRow::DamageHits);
    if (!row)
        return false;
    average = float(row->Damage / double(row->DamageHits) * factor);
    return true;
}

void BotHealPredict::NoteForecast(ObjectGuid guid, Scored kind, uint32 lookAheadMs, float amount)
{
    uint32 const now = GameTime::GetGameTimeMS();
    std::lock_guard<std::mutex> lock(_lock);
    auto const itr = _entries.find(guid);
    if (itr == _entries.end())
        return;
    std::vector<Entry::Forecast>& forecasts = itr->second.Forecasts[uint8(kind)];
    if (!forecasts.empty() && now - forecasts.back().AtMs < 250)
        return;
    std::erase_if(forecasts, [now](Entry::Forecast const& f) { return now - f.AtMs > SCORED_KEEP_MS; });
    forecasts.push_back({ now, lookAheadMs, amount });
}

bool BotHealPredict::ForecastScale(ObjectGuid guid, Scored kind, float& scale) const
{
    uint32 const now = GameTime::GetGameTimeMS();
    std::lock_guard<std::mutex> lock(_lock);
    auto const itr = _entries.find(guid);
    if (itr == _entries.end())
        return false;
    std::vector<std::pair<uint32, uint64>> const& landedEvents = itr->second.Landed[uint8(kind)];
    double landed = 0.0, forecast = 0.0;
    uint32 scored = 0;
    for (Entry::Forecast const& f : itr->second.Forecasts[uint8(kind)])
    {
        uint32 const endMs = f.AtMs + f.LookAheadMs;
        if (endMs > now || now - endMs > FORECAST_SCORE_MS)
            continue;
        // The hits are noted as they land, so those of the forecast's time stand together.
        for (auto hit = std::ranges::upper_bound(landedEvents, f.AtMs, {}, &std::pair<uint32, uint64>::first); hit != landedEvents.end() && hit->first <= endMs; ++hit)
            landed += double(hit->second);
        forecast += double(f.Amount);
        ++scored;
    }
    if (scored < 4 || forecast <= 0.0)
        return false;
    scale = float(landed / forecast);
    return true;
}

float BotHealPredict::LandedShare(uint32 entry, uint8 difficulty, SwingVictim victim) const
{
    std::lock_guard<std::mutex> lock(_swingLock);
    SwingRow const* const row = SwingRowOf(entry, difficulty, victim, &SwingRow::Total);
    return row ? float(row->Landed) / float(row->Total) : 1.0f;
}

bool BotHealPredict::LearnedCast(uint32 entry, uint32 spellId, uint8 difficulty, double factor, float& total, float& hits, float& durationMs,
    uint32& casts) const
{
    std::shared_lock<std::shared_mutex> lock(_learnedLock);
    auto const itr = _learned.find(LearnedKey(entry, spellId, difficulty));
    if (itr == _learned.end() || !itr->second.Casts)
        return false;
    total = float(itr->second.CastDamage.At(factor));
    hits = float(itr->second.CastHits);
    durationMs = float(itr->second.CastMs);
    casts = itr->second.Casts;
    return true;
}

void BotHealPredict::NoteStruck(Unit const* attacker, Unit const* victim, SpellInfo const* spell, int32 damageType, uint64 amount)
{
    SpellInfo const* const aura = damageType == DOT ? spell : tlHitSpell && spell && tlHitSpell->GetSpellInfo() == spell ? tlHitSpell->GetTriggeredByAuraSpell() : nullptr;
    uint32 const now = GameTime::GetGameTimeMS();
    // An aura the member does not bear itself says nothing of when its strikes end.
    uint32 const ofAura = aura && victim->HasAura(aura->Id, attacker->GetGUID()) ? aura->Id : 0;
    std::lock_guard<std::mutex> lock(_lock);
    std::vector<Struck>& struck = _struck[victim->GetGUID()];
    std::erase_if(struck, [now](Struck const& other) { return now - other.Ms > STRUCK_KEEP_MS; });
    struck.push_back({ now, attacker->GetGUID(), ofAura, amount, spell && damageType == SPELL_DIRECT_DAMAGE && !ofAura, spell ? spell->Id : 0 });
}

std::vector<BotHealPredict::Struck> BotHealPredict::StruckOf(ObjectGuid member, uint32 windowMs) const
{
    uint32 const now = GameTime::GetGameTimeMS();
    std::vector<Struck> out;
    std::lock_guard<std::mutex> lock(_lock);
    if (auto const struck = _struck.find(member); struck != _struck.end())
        std::ranges::copy_if(struck->second, std::back_inserter(out), [&](Struck const& hit) { return now - hit.Ms <= windowMs; });
    return out;
}

uint32 BotHealPredict::DummyTickSpell(uint32 aura) const
{
    std::shared_lock<std::shared_mutex> lock(_learnedLock);
    auto const itr = _dummyTicks.find(aura);
    return itr != _dummyTicks.end() ? itr->second : 0;
}

void BotHealPredict::NoteDummyTick(Unit const* attacker, Unit const* victim, SpellInfo const* hit)
{
    SpellInfo const* const aura = tlHitSpell && tlHitSpell->GetSpellInfo() == hit ? tlHitSpell->GetTriggeredByAuraSpell() : nullptr;
    // A member beside the bearer is struck by the same tick: only the bearer's hit is the aura's own loss.
    if (!aura || !aura->HasAura(SPELL_AURA_PERIODIC_DUMMY) || !victim->HasAura(aura->Id, attacker->GetGUID()) || DummyTickSpell(aura->Id))
        return;
    std::unique_lock<std::shared_mutex> lock(_learnedLock);
    _dummyTicks.try_emplace(aura->Id, hit->Id);
}

bool BotHealPredict::LearnedCastHit(uint32 entry, uint32 spellId, uint8 difficulty, uint32& hitSpell, bool& periodic) const
{
    std::shared_lock<std::shared_mutex> lock(_learnedLock);
    auto const itr = _learned.find(LearnedKey(entry, spellId, difficulty));
    if (itr == _learned.end() || !itr->second.HitSpell)
        return false;
    hitSpell = itr->second.HitSpell;
    periodic = itr->second.HitPeriodic;
    return true;
}

bool BotHealPredict::Learned(uint32 entry, uint32 spellId, uint8 difficulty, double factor, float& average, uint32& hits) const
{
    std::shared_lock<std::shared_mutex> lock(_learnedLock);
    auto const itr = _learned.find(LearnedKey(entry, spellId, difficulty));
    if (itr == _learned.end() || !itr->second.Hits)
        return false;
    average = float(itr->second.Average.At(factor));
    hits = itr->second.Hits;
    return true;
}

void BotHealPredict::LoadLearned()
{
    uint32 count = 0;
    {
        std::unique_lock<std::shared_mutex> lock(_learnedLock);
        _learned.clear();
        if (QueryResult result = CharacterDatabase.Query("SELECT entry, spell_id, difficulty, avg_damage, hits, avg_cast_damage, avg_cast_hits, avg_cast_ms, casts, "
            "avg_scaled, avg_cast_scaled FROM bot_enemy_spell_damage"))
        {
            do
            {
                Field* const fields = result->Fetch();
                LearnedRow& row = _learned[LearnedKey(fields[0].GetUInt32(), fields[1].GetUInt32(), fields[2].GetUInt8())];
                row.Average = { fields[3].GetDouble(), fields[9].GetDouble() };
                row.Hits = fields[4].GetUInt32();
                row.CastDamage = { fields[5].GetDouble(), fields[10].GetDouble() };
                row.CastHits = fields[6].GetDouble();
                row.CastMs = fields[7].GetDouble();
                row.Casts = fields[8].GetUInt32();
                ++count;
            } while (result->NextRow());
        }
    }
    BotEvent("Debug", "startup", "heal_learned_load").By("framework").UInt("rows", count).Emit();
}

void BotHealPredict::LoadBossEvents()
{
    uint32 count = 0;
    {
        std::unique_lock<std::shared_mutex> lock(_bossLock);
        _bossEvents.clear();
        _bossSpells.clear();
        if (QueryResult result = CharacterDatabase.Query("SELECT script_name, event_id, spell_id, site, CAST(target_kind AS CHAR) FROM bot_boss_event_cast"))
        {
            do
            {
                Field* const fields = result->Fetch();
                std::string const kindName = fields[4].GetString();
                static constexpr std::array<std::string_view, 6> kinds = { "victim", "random", "aoe", "self", "spellinfo", "other" };
                auto const kind = std::find(kinds.begin(), kinds.end(), kindName);
                if (kind == kinds.end())
                    continue;
                _bossEvents[fields[0].GetString()][fields[1].GetUInt32()].push_back({ fields[2].GetUInt32(), fields[3].GetUInt8(), BossTarget(kind - kinds.begin()) });
                _bossSpells[fields[0].GetString()].try_emplace(fields[2].GetUInt32(), BossTarget(kind - kinds.begin()));
                ++count;
            } while (result->NextRow());
        }
    }
    TC_LOG_INFO("bots", "Bot heal prediction: loaded {} boss event cast rows (bot_boss_event_cast)", count);
    BotEvent("Debug", "startup", "boss_event_load").By("framework").UInt("rows", count).Emit();
}

std::vector<BotHealPredict::BossCast> const* BotHealPredict::BossEventCasts(std::string const& scriptName, uint32 eventId) const
{
    // The table is replaced only at boot, before any rotation tick.
    std::shared_lock<std::shared_mutex> lock(_bossLock);
    auto const script = _bossEvents.find(scriptName);
    if (script == _bossEvents.end())
        return nullptr;
    auto const event = script->second.find(eventId);
    return event == script->second.end() ? nullptr : &event->second;
}

bool BotHealPredict::BossSpellTarget(std::string const& scriptName, uint32 spellId, BossTarget& target) const
{
    std::shared_lock<std::shared_mutex> lock(_bossLock);
    auto const script = _bossSpells.find(scriptName);
    if (script == _bossSpells.end())
        return false;
    auto const spell = script->second.find(spellId);
    if (spell == script->second.end())
        return false;
    target = spell->second;
    return true;
}

void BotHealPredict::FlushLearned(bool direct)
{
    std::vector<std::pair<LearnedKey, LearnedRow>> dirty;
    {
        std::unique_lock<std::shared_mutex> lock(_learnedLock);
        if (direct)
        {
            // The cast instances still open are closed before the shutdown write.
            for (auto const& [instanceKey, instance] : _instances)
                CloseInstance(instance);
            _instances.clear();
        }
        for (auto& [key, row] : _learned)
            if (row.Dirty)
            {
                dirty.emplace_back(key, row);
                row.Dirty = false;
            }
    }
    if (dirty.empty())
        return;

    CharacterDatabaseTransaction trans = CharacterDatabase.BeginTransaction();
    for (auto const& [key, row] : dirty)
        trans->Append(Trinity::StringFormat(
            "INSERT INTO bot_enemy_spell_damage (entry, spell_id, difficulty, avg_damage, hits, avg_cast_damage, avg_cast_hits, avg_cast_ms, casts, "
            "avg_scaled, avg_cast_scaled) VALUES ({}, {}, {}, {:.2f}, {}, {:.2f}, {:.3f}, {:.1f}, {}, {:.2f}, {:.2f}) "
            "ON DUPLICATE KEY UPDATE avg_damage = VALUES(avg_damage), hits = VALUES(hits), avg_cast_damage = VALUES(avg_cast_damage), "
            "avg_cast_hits = VALUES(avg_cast_hits), avg_cast_ms = VALUES(avg_cast_ms), casts = VALUES(casts), "
            "avg_scaled = VALUES(avg_scaled), avg_cast_scaled = VALUES(avg_cast_scaled)",
            std::get<0>(key), std::get<1>(key), uint32(std::get<2>(key)), row.Average.Total, row.Hits, row.CastDamage.Total, row.CastHits,
            row.CastMs, row.Casts, row.Average.Scaled, row.CastDamage.Scaled).c_str());
    // The rows are full values: in the order they were taken, the last one stays. `BotMgr::Shutdown` finishes the queue.
    BotDb::Commit(trans);
    BotEvent("Debug", "heal", "learned_flush").By("framework").UInt("rows", dirty.size()).Bool("shutdown", direct).Emit();
}

void BotHealPredict::Update(uint32 diff)
{
    // A creature a player or pet hits gets a window entry; one whose last event is older
    // than the window carries nothing the projection reads, so the entry is erased.
    if (IsEnabled())
    {
        _pruneTimer += diff;
        if (_pruneTimer >= PRUNE_MS)
        {
            _pruneTimer = 0;
            uint32 const now = GameTime::GetGameTimeMS();
            size_t pruned = 0;
            size_t kept = 0;
            {
                std::lock_guard<std::mutex> lock(_lock);
                auto const idle = [now](auto const& entry) { return now - entry.second.LastMs > WINDOW_MS; };
                pruned = std::erase_if(_entries, idle) + std::erase_if(_creatureEntries, idle);
                kept = _entries.size() + _creatureEntries.size();
            }
            if (pruned)
                BotEvent("Debug", "heal", "prune").By("framework").UInt("pruned", pruned).UInt("idle_ms", uint32(WINDOW_MS)).UInt("kept", kept).Emit();
        }
    }

    if (!IsIncomingEnabled())
        return;
    _sweepTimer += diff;
    if (_sweepTimer >= 1000)
    {
        _sweepTimer = 0;
        SweepCasts();
    }
    _flushTimer += diff;
    if (_flushTimer < LEARNED_FLUSH_MS)
        return;
    _flushTimer = 0;
    FlushLearned(false);
}

void BotHealPredict::OnHeal(Unit const* target, uint64 heal, bool own, bool record)
{
    if (!IsEnabled() || !target || !target->IsPlayer() || !heal)
        return;
    Add(target, 0, heal, 0, 0, SHARE_PHYSICAL, own, record);
}

void BotHealPredict::OnOwnHeal(Player const* player, uint64 amount, uint32 spell)
{
    if (!IsEnabled() || !player || !amount)
        return;
    std::lock_guard<std::mutex> lock(_lock);
    if (auto const entry = _entries.find(player->GetGUID()); entry != _entries.end())
        entry->second.OwnCasts.Heal(double(amount), GameTime::GetGameTimeMS(), spell);
}

std::vector<BotTankRules::OwnHeals::Row> BotHealPredict::OwnHealsOf(ObjectGuid guid)
{
    std::lock_guard<std::mutex> lock(_lock);
    auto const entry = _entries.find(guid);
    return entry != _entries.end() ? entry->second.OwnCasts.Read(GameTime::GetGameTimeMS()) : std::vector<BotTankRules::OwnHeals::Row>();
}

void BotHealPredict::Add(Unit const* unit, uint64 damage, uint64 heal, uint64 shareApplied, uint64 absorbed, uint8 shareKind,
    bool ownHeal, bool recordHeal)
{
    uint32 const now = GameTime::GetGameTimeMS();
    uint32 const slot = now / BUCKET_MS;
    uint32 const index = slot % BUCKETS;

    std::lock_guard<std::mutex> lock(_lock);
    Entry& entry = unit->IsPlayer() ? _entries[unit->GetGUID()] : _creatureEntries[{ unit->GetInstanceId(), unit->GetGUID() }];

    // 5 s without an event: the window starts over, so its covered time is counted from this event.
    if (!entry.LastMs || now - entry.LastMs > WINDOW_MS)
    {
        // The longer share history outlives the window.
        Entry fresh;
        fresh.ShareLongApplied = entry.ShareLongApplied;
        fresh.ShareLongAbsorbed = entry.ShareLongAbsorbed;
        fresh.ShareLongMs = entry.ShareLongMs;
        fresh.Landed = std::move(entry.Landed);
        fresh.Forecasts = std::move(entry.Forecasts);
        fresh.OwnCasts = std::move(entry.OwnCasts);
        entry = fresh;
        entry.FirstMs = now;
    }
    if (shareApplied || absorbed)
    {
        double const decay = entry.ShareLongMs ? std::exp(-double(now - entry.ShareLongMs) / double(SHARE_LONG_MS)) : 0.0;
        for (uint8 kind : { SHARE_PHYSICAL, SHARE_OTHER })
        {
            entry.ShareLongApplied[kind] *= decay;
            entry.ShareLongAbsorbed[kind] *= decay;
        }
        entry.ShareLongApplied[shareKind] += double(shareApplied);
        entry.ShareLongAbsorbed[shareKind] += double(absorbed);
        entry.ShareLongMs = now;
    }
    // The events of the window's first moment: every amount added in the first event's
    // millisecond is the opening hit.
    if (entry.FirstMs == now)
    {
        entry.FirstDamage += damage;
        entry.FirstHeal += heal;
        entry.FirstOwnHeal += ownHeal ? heal : 0;
        entry.FirstRecordHeal += recordHeal ? heal : 0;
    }

    if (entry.Slot[index] != slot)
    {
        entry.Slot[index] = slot;
        entry.Damage[index] = 0;
        entry.Heal[index] = 0;
        entry.OwnHeal[index] = 0;
        entry.RecordHeal[index] = 0;
        entry.Hits[index] = 0;
        entry.ShareApplied[index] = { };
        entry.Absorbed[index] = { };
    }

    entry.ShareApplied[index][shareKind] += shareApplied;
    entry.Absorbed[index][shareKind] += absorbed;
    entry.Damage[index] += damage;
    entry.Heal[index] += heal;
    entry.OwnHeal[index] += ownHeal ? heal : 0;
    entry.RecordHeal[index] += recordHeal ? heal : 0;
    if (damage)
        ++entry.Hits[index];
    entry.LastMs = now;
}

void BotHealPredict::Forget(ObjectGuid guid)
{
    std::lock_guard<std::mutex> lock(_lock);
    _entries.erase(guid);
    _ownHits.erase(guid);
    _thrown.erase(guid);
    _struck.erase(guid);
}

std::size_t BotHealPredict::CountBotState(ObjectGuid guid, std::size_t& kept) const
{
    kept = 0;
    std::lock_guard<std::mutex> lock(_lock);
    return _entries.count(guid) + _ownHits.count(guid) + _thrown.count(guid) + _struck.count(guid);
}

float BotHealPredict::MemberHitShare(ObjectGuid member, uint32 entry, uint32 spellId, uint8 difficulty) const
{
    float shared = 0.0f;
    {
        std::shared_lock<std::shared_mutex> lock(_learnedLock);
        if (auto const row = _learned.find(LearnedKey(entry, spellId, difficulty)); row != _learned.end() && row->second.Hits)
            shared = float(row->second.Average.Total);
    }
    if (shared <= 0.0f)
        return 1.0f;
    std::lock_guard<std::mutex> lock(_lock);
    if (auto const hits = _ownHits.find(member); hits != _ownHits.end())
        if (auto const own = hits->second.find({ entry, spellId }); own != hits->second.end())
            return BotHealProjectMath::MemberMean(shared, own->second) / shared;
    return 1.0f;
}

float BotHealPredict::HardestRollShare(ObjectGuid member, uint32 entry, uint32 spellId, uint8 difficulty) const
{
    float shared = 0.0f;
    {
        std::shared_lock<std::shared_mutex> lock(_learnedLock);
        if (auto const row = _learned.find(LearnedKey(entry, spellId, difficulty)); row != _learned.end() && row->second.Hits)
            shared = float(row->second.Average.Total);
    }
    if (shared <= 0.0f)
        return BotHealProjectMath::HIT_ROLL_SPREAD;
    std::lock_guard<std::mutex> lock(_lock);
    if (auto const hits = _ownHits.find(member); hits != _ownHits.end())
        if (auto const own = hits->second.find({ entry, spellId }); own != hits->second.end())
            return BotHealProjectMath::HardestRoll(shared, own->second) / BotHealProjectMath::MemberMean(shared, own->second);
    return BotHealProjectMath::HIT_ROLL_SPREAD;
}

void BotHealPredict::NoteThrown(Unit const* caster, Unit const* member, SpellInfo const* spell, uint32 flightMs)
{
    if (!IsIncomingEnabled() || !caster || !member || !spell || !caster->IsCreature() || caster->IsControlledByPlayer() || !member->IsPlayer())
        return;
    uint32 const now = GameTime::GetGameTimeMS();
    float const share = float(BotTakenDamage::ShareNow(member, caster, BotTakenDamage::KindOf(spell, SPELL_DIRECT_DAMAGE)));
    std::lock_guard<std::mutex> lock(_lock);
    std::vector<Thrown>& thrown = _thrown[member->GetGUID()];
    std::erase_if(thrown, [now](Thrown const& other) { return int32(other.LandMs - now) <= 0; });
    thrown.push_back({ caster->GetGUID(), spell->Id, now + flightMs, share });
}

std::vector<BotHealPredict::Thrown> BotHealPredict::ThrownAt(ObjectGuid member) const
{
    uint32 const now = GameTime::GetGameTimeMS();
    std::vector<Thrown> out;
    std::lock_guard<std::mutex> lock(_lock);
    if (auto const thrown = _thrown.find(member); thrown != _thrown.end())
        std::ranges::copy_if(thrown->second, std::back_inserter(out), [now](Thrown const& hit) { return int32(hit.LandMs - now) > 0; });
    return out;
}

BotHealPredict::Window BotHealPredict::Read(ObjectGuid guid) const
{
    std::lock_guard<std::mutex> lock(_lock);
    auto const itr = _entries.find(guid);
    return itr == _entries.end() ? Window() : ReadEntry(itr->second);
}

BotHealPredict::Window BotHealPredict::Read(Unit const* unit) const
{
    if (unit->IsPlayer())
        return Read(unit->GetGUID());
    std::lock_guard<std::mutex> lock(_lock);
    auto const itr = _creatureEntries.find({ unit->GetInstanceId(), unit->GetGUID() });
    return itr == _creatureEntries.end() ? Window() : ReadEntry(itr->second);
}

BotHealPredict::Window BotHealPredict::ReadEntry(Entry const& entry)
{
    Window window;
    uint32 const now = GameTime::GetGameTimeMS();
    uint32 const slot = now / BUCKET_MS;

    // The longer share history, decayed to now (it is read even when the window is empty).
    if (entry.ShareLongMs)
    {
        double const decay = std::exp(-double(now - entry.ShareLongMs) / double(SHARE_LONG_MS));
        for (uint8 kind : { SHARE_PHYSICAL, SHARE_OTHER })
        {
            window.ShareLongApplied[kind] = entry.ShareLongApplied[kind] * decay;
            window.ShareLongAbsorbed[kind] = entry.ShareLongAbsorbed[kind] * decay;
        }
    }
    if (!entry.LastMs || now - entry.LastMs > WINDOW_MS)
        return window;

    for (uint32 i = 0; i < BUCKETS; ++i)
    {
        // A bucket counts while its slot is one of the last ten (the current one included).
        if (entry.Slot[i] > slot || slot - entry.Slot[i] >= BUCKETS)
            continue;
        window.Damage += entry.Damage[i];
        window.Heal += entry.Heal[i];
        window.OwnHeal += entry.OwnHeal[i];
        window.RecordHeal += entry.RecordHeal[i];
        window.Hits += entry.Hits[i];
        for (uint8 kind : { SHARE_PHYSICAL, SHARE_OTHER })
        {
            window.ShareApplied[kind] += entry.ShareApplied[i][kind];
            window.Absorbed[kind] += entry.Absorbed[i][kind];
        }
    }

    // The window covers from its first event, or from the oldest bucket still counted.
    uint32 const oldest = slot >= BUCKETS - 1 ? (slot - (BUCKETS - 1)) * BUCKET_MS : 0;
    uint32 const start = std::max(entry.FirstMs, oldest);
    window.CoveredMs = now > start ? now - start : 0;
    window.FromFirstEvent = entry.FirstMs >= oldest;
    if (window.FromFirstEvent)
    {
        window.FirstDamage = std::min(entry.FirstDamage, window.Damage);
        window.FirstHeal = std::min(entry.FirstHeal, window.Heal);
        window.FirstOwnHeal = std::min(entry.FirstOwnHeal, window.OwnHeal);
        window.FirstRecordHeal = std::min(entry.FirstRecordHeal, window.RecordHeal);
    }
    return window;
}
