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
// BotRotationMgr: building the party timeline (scripted enemy casts, heal effects, kick danger and control names).

#include "BotRotationMgr.h"
#include "BotHealProjectMath.h"
#include "BotAI.h"
#include "BotEncounterBoss.h"
#include "BotGatherCapacity.h"
#include "BotPullApproachOrders.h"
#include "BotTakenDamage.h"
#include "ChainHealReach.h"
#include "ChallengeModeRun.h"
#include "SpellAuras.h"
#include "BotHazardMgr.h"
#include "BotHealPredict.h"
#include "BotLfgMgr.h"
#include "BotMgr.h"
#include "CellImpl.h"
#include "Config.h"
#include "DB2Stores.h"
#include "DisableMgr.h"
#include "Group.h"
#include "GroupMgr.h"
#include "GameTime.h"
#include "GridNotifiers.h"
#include "GridNotifiersImpl.h"
#include "InstanceBotInfo.h"
#include "Item.h"
#include "SpellAuraEffects.h"
#include "Log.h"
#include "MotionMaster.h"
#include "MoveSpline.h"
#include "ObjectAccessor.h"
#include "ObjectGuid.h"
#include "Player.h"
#include "CreatureAIImpl.h"
#include "ScriptedCreature.h"
#include "SmartAI.h"
#include "Map.h"
#include "SharedDefines.h"
#include "Spell.h"
#include "SpellHistory.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "StringFormat.h"
#include "ThreatManager.h"
#include "Timer.h"
#include <algorithm>
#include <limits>
#include <cmath>
#include <mutex>
#include <map>
#include <unordered_map>
#include <set>

#include "BotRotationMgrInternal.h"

using namespace BotRotationDetail;


namespace
{

    // ---- The party enemy ability timeline's builder and readers ----------------------------

    /// The circle a member carries, at the spot it brings it to when it gets there in time, else where it stands.
    struct CarriedCircle
    {
        ObjectGuid Bearer;
        uint32 SpellId = 0;
        float X = 0.0f;
        float Y = 0.0f;
        float Radius = 0.0f;

        static CarriedCircle Of(Player const* bearer, BotHazard::CarriedArea const& area, uint32 spellId)
        {
            CarriedCircle circle{ bearer->GetGUID(), spellId, bearer->GetPositionX(), bearer->GetPositionY(), area.Radius };
            float x = 0.0f, y = 0.0f;
            if (BotAI const* const ai = dynamic_cast<BotAI const*>(bearer->GetAI()); ai && ai->GetCarriedSpot(x, y)
                && bearer->GetExactDist2d(x, y) <= bearer->GetSpeed(MOVE_RUN) * float(std::max(area.RemainingMs, 0)) / 1000.0f + BotHazard::SPOT_ARRIVED_YD)
            {
                circle.X = x;
                circle.Y = y;
            }
            return circle;
        }
        bool Hits(Unit const* member) const
        {
            return member->GetGUID() == Bearer || BotHealProjectMath::InCircle(member->GetExactDist2d(X, Y), Radius, member->GetCombatReach());
        }
    };

    /// The time between two swings of \a enemy as its attack timers run: slowed or hastened, a second weapon's swings among them.
    uint32 SwingIntervalMs(Unit const* enemy)
    {
        auto const every = [enemy](WeaponAttackType type)
        {
            uint32 const ms = enemy->m_unitData->AttackRoundBaseTime[type];
            return ms ? ms : enemy->GetBaseAttackTime(type);
        };
        return BotHealProjectMath::SwingEveryMs(every(BASE_ATTACK), enemy->haveOffhandWeapon() ? every(OFF_ATTACK) : 0);
    }

    /// When \a enemy is dead at the rate it loses health now.
    uint32 DiesInMs(Unit const* enemy)
    {
        BotHealPredict::Window const window = sBotHealPredict->Read(enemy);
        return BotHealProjectMath::LifetimeMs(float(enemy->GetHealth()), float(window.Damage - std::min(window.Damage, window.FirstDamage)), window.CoveredMs);
    }

    bool IsPeriodicDamageEffect(SpellEffectInfo const& effect)
    {
        return effect.IsAura() && (effect.ApplyAuraName == SPELL_AURA_PERIODIC_DAMAGE || effect.ApplyAuraName == SPELL_AURA_PERIODIC_LEECH);
    }

    bool SpellHasAreaHit(Unit* caster, SpellInfo const* info)
    {
        for (SpellEffectInfo const& effect : info->GetEffects())
        {
            if (!CarriesDamage(effect))
                continue;
            for (SpellTargetIndex index : { SpellTargetIndex::TargetA, SpellTargetIndex::TargetB })
            {
                SpellImplicitTargetInfo const& target = index == SpellTargetIndex::TargetA ? effect.TargetA : effect.TargetB;
                if (IsAreaTarget(target) && effect.CalcRadius(caster, index).Max > 0.0f)
                    return true;
            }
        }
        return false;
    }

    // The kick danger of one spell from its effects alone (no spell list): 2 = it heals
    // (HEAL, HEAL_PCT, HEAL_MAX_HEALTH, a periodic heal or percent heal (OBS_MOD_HEALTH), a leech - HEALTH_LEECH and
    // PERIODIC_LEECH count as heals; one level of triggered spell), 3 = it puts a crowd-control aura on its target (stun, fear, confuse, polymorph,
    // charm, silence, pacify, root), 4 = anything else. Rank 1 (deadly) and the 4/5 split on damage are the
    // entry's. \a what names the effect that decided it.
    char const* HealEffectName(SpellInfo const* info, int depth)
    {
        for (SpellEffectInfo const& effect : info->GetEffects())
        {
            switch (effect.Effect)
            {
                case SPELL_EFFECT_HEAL:             return "HEAL";
                case SPELL_EFFECT_HEAL_PCT:         return "HEAL_PCT";
                case SPELL_EFFECT_HEAL_MAX_HEALTH:  return "HEAL_MAX_HEALTH";
                case SPELL_EFFECT_HEALTH_LEECH:     return "HEALTH_LEECH";
                default: break;
            }
            if (effect.IsAura(SPELL_AURA_PERIODIC_HEAL))
                return "PERIODIC_HEAL";
            if (effect.IsAura(SPELL_AURA_OBS_MOD_HEALTH))
                return "OBS_MOD_HEALTH";
            if (effect.IsAura(SPELL_AURA_PERIODIC_LEECH))
                return "PERIODIC_LEECH";
            if (depth < 1 && effect.TriggerSpell
                && (effect.Effect == SPELL_EFFECT_TRIGGER_SPELL || effect.Effect == SPELL_EFFECT_TRIGGER_MISSILE
                    || effect.IsAura(SPELL_AURA_PERIODIC_TRIGGER_SPELL)))
                if (SpellInfo const* const triggered = sSpellMgr->GetSpellInfo(effect.TriggerSpell, DIFFICULTY_NONE))
                    if (char const* const name = HealEffectName(triggered, depth + 1))
                        return name;
        }
        return nullptr;
    }

    // What a hostile spell does to the player it hits that takes control from it, from its effects, auras and
    // mechanics (no spell list): stun, disorient, fear, horror, polymorph, charm, sleep, incapacitate, silence,
    // pacify, root, slow (movement, melee, ranged or casting speed), knockback, pull, and a damage-over-time aura.
    // Returns the deciding name or nullptr.
    char const* ControlName(SpellInfo const* info)
    {
        for (SpellEffectInfo const& effect : info->GetEffects())
        {
            if (effect.IsEffect(SPELL_EFFECT_KNOCK_BACK) || effect.IsEffect(SPELL_EFFECT_KNOCK_BACK_DEST))
                return "KNOCKBACK";
            if (effect.IsEffect(SPELL_EFFECT_PULL_TOWARDS) || effect.IsEffect(SPELL_EFFECT_PULL_TOWARDS_DEST))
                return "PULL";
            if (!effect.IsAura())
                continue;
            if (effect.IsAura(SPELL_AURA_MOD_STUN))      return "STUN";
            if (effect.IsAura(SPELL_AURA_MOD_FEAR) || effect.IsAura(SPELL_AURA_MOD_FEAR_2)) return "FEAR";
            if (effect.IsAura(SPELL_AURA_MOD_CONFUSE))   return "CONFUSE";
            if (effect.IsAura(SPELL_AURA_MOD_CHARM) || effect.IsAura(SPELL_AURA_AOE_CHARM)) return "CHARM";
            if (effect.IsAura(SPELL_AURA_MOD_SILENCE))   return "SILENCE";
            if (effect.IsAura(SPELL_AURA_MOD_PACIFY) || effect.IsAura(SPELL_AURA_MOD_PACIFY_SILENCE)) return "PACIFY";
            if (effect.IsAura(SPELL_AURA_MOD_ROOT) || effect.IsAura(SPELL_AURA_MOD_ROOT_2)) return "ROOT";
            if (effect.IsAura(SPELL_AURA_TRANSFORM) && (effect.Mechanic == MECHANIC_POLYMORPH || info->Mechanic == MECHANIC_POLYMORPH))
                return "POLYMORPH";
        }
        // A mechanic on a hostile spell that holds, disorients, frightens, sleeps or incapacitates.
        for (SpellEffectInfo const& effect : info->GetEffects())
        {
            if (!effect.IsAura() || info->IsPositiveEffect(uint8(effect.EffectIndex)))
                continue;
            for (uint32 const mechanic : { uint32(effect.Mechanic), uint32(info->Mechanic) })
                switch (mechanic)
                {
                    case MECHANIC_CHARM:        return "MECHANIC_CHARM";
                    case MECHANIC_DISORIENTED:  return "MECHANIC_DISORIENTED";
                    case MECHANIC_FEAR:         return "MECHANIC_FEAR";
                    case MECHANIC_HORROR:       return "MECHANIC_HORROR";
                    case MECHANIC_SLEEP:        return "MECHANIC_SLEEP";
                    case MECHANIC_KNOCKOUT:     return "MECHANIC_INCAPACITATE";
                    case MECHANIC_SAPPED:       return "MECHANIC_SAPPED";
                    case MECHANIC_POLYMORPH:    return "MECHANIC_POLYMORPH";
                    case MECHANIC_BANISH:       return "MECHANIC_BANISH";
                    case MECHANIC_SHACKLE:      return "MECHANIC_SHACKLE";
                    case MECHANIC_STUN:         return "MECHANIC_STUN";
                    case MECHANIC_FREEZE:       return "MECHANIC_FREEZE";
                    case MECHANIC_ROOT:         return "MECHANIC_ROOT";
                    case MECHANIC_SILENCE:      return "MECHANIC_SILENCE";
                    case MECHANIC_TURN:         return "MECHANIC_TURN";
                    default: break;
                }
        }
        // Slows: a negative speed or haste aura on a hostile spell (attack and cast slows count).
        for (SpellEffectInfo const& effect : info->GetEffects())
        {
            if (!effect.IsAura() || info->IsPositiveEffect(uint8(effect.EffectIndex)))
                continue;
            switch (effect.ApplyAuraName)
            {
                case SPELL_AURA_MOD_DECREASE_SPEED:
                case SPELL_AURA_MOD_SPELL_SLOW_NO_STACK:
                case SPELL_AURA_MOD_MELEE_SLOW_NO_STACK:
                case SPELL_AURA_MOD_MELEE_RANGED_CASTING_SLOW_NO_STACK:
                case SPELL_AURA_MOD_CASTING_SLOW_NO_STACK:
                case SPELL_AURA_MOD_RANGED_SLOW_NO_STACK:
                    return effect.ApplyAuraName == SPELL_AURA_MOD_DECREASE_SPEED ? "SLOW" : "SLOW_HASTE";
                case SPELL_AURA_MOD_INCREASE_SPEED:
                case SPELL_AURA_MOD_SPEED_NOT_STACK:
                    if (effect.CalcValueAsInt() < 0)
                        return "SLOW";
                    break;
                case SPELL_AURA_MOD_MELEE_HASTE:
                case SPELL_AURA_MOD_RANGED_HASTE:
                case SPELL_AURA_MOD_MELEE_RANGED_HASTE:
                case SPELL_AURA_MOD_CASTING_SPEED:
                    if (effect.CalcValueAsInt() < 0)
                        return "SLOW_HASTE";
                    break;
                default: break;
            }
        }
        // A damage-over-time aura on the player (a leech is a heal, ranked before this).
        for (SpellEffectInfo const& effect : info->GetEffects())
        {
            if (effect.IsAura(SPELL_AURA_PERIODIC_DAMAGE))          return "DOT:PERIODIC_DAMAGE";
            if (effect.IsAura(SPELL_AURA_PERIODIC_DAMAGE_PERCENT))  return "DOT:PERIODIC_DAMAGE_PERCENT";
            if (effect.IsAura(SPELL_AURA_PERIODIC_LEECH))           return "DOT:PERIODIC_LEECH";
        }
        return nullptr;
    }

    // The danger rank of a spell on its own (2 heal, 3 crowd control, 4 otherwise) with the deciding effect.
    int SpellKickDanger(SpellInfo const* info, std::string& what)
    {
        if (char const* const heal = HealEffectName(info, 0))
        {
            what = std::string("heal:") + heal;
            return 2;
        }
        if (char const* const control = ControlName(info))
        {
            what = std::string("control:") + control;
            return 3;
        }
        what = "damage";
        return 4;
    }
}

namespace BotRotationDetail
{
    // An entry's danger rank (1 deadly, 2 heal, 3 crowd control, 4 damage on players, 5 the rest) and why.
    int EntryKickDanger(BotTimeline::Entry const& entry, SpellInfo const* info, std::string& reason)
    {
        if (entry.DeadlyIfUnkicked)
        {
            std::string names;
            for (BotTimeline::Target const& target : entry.Targets)
                if (target.DeadlyIfUnkicked)
                    names += (names.empty() ? "" : ",") + target.Name;
            reason = "deadly:" + names;
            return 1;
        }
        int const spellRank = SpellKickDanger(info, reason);
        if (spellRank < 4)
            return spellRank;
        for (BotTimeline::Target const& target : entry.Targets)
            if (target.HitDamage > 0.0f || target.Total > 0.0f)
            {
                reason = "damage";
                return 4;
            }
        reason = "other";
        return 5;
    }

    int OpenCastKickDanger(SpellInfo const* info, bool channel, std::string& reason)
    {
        int const spellRank = SpellKickDanger(info, reason);
        if (spellRank < 4)
            return spellRank;
        auto const damages = [](SpellInfo const* spell)
        {
            for (SpellEffectInfo const& effect : spell->GetEffects())
            {
                switch (effect.Effect)
                {
                    case SPELL_EFFECT_SCHOOL_DAMAGE:
                    case SPELL_EFFECT_WEAPON_DAMAGE:
                    case SPELL_EFFECT_WEAPON_DAMAGE_NOSCHOOL:
                    case SPELL_EFFECT_NORMALIZED_WEAPON_DMG:
                    case SPELL_EFFECT_WEAPON_PERCENT_DAMAGE:
                    case SPELL_EFFECT_HEALTH_LEECH:
                    case SPELL_EFFECT_ENVIRONMENTAL_DAMAGE:
                        return true;
                    default:
                        break;
                }
                if (effect.IsAura(SPELL_AURA_PERIODIC_DAMAGE) || effect.IsAura(SPELL_AURA_PERIODIC_DAMAGE_PERCENT) || effect.IsAura(SPELL_AURA_PERIODIC_LEECH))
                    return true;
            }
            return false;
        };
        bool hurts = damages(info);
        for (SpellEffectInfo const& effect : info->GetEffects())
            if (!hurts && effect.TriggerSpell)
                if (SpellInfo const* const triggered = sSpellMgr->GetSpellInfo(effect.TriggerSpell, DIFFICULTY_NONE))
                    hurts = damages(triggered);
        if (hurts && channel)
        {
            reason = "channel_damage";
            return 3;
        }
        reason = hurts ? "damage" : "other";
        return hurts ? 4 : 5;
    }

    bool IsCastBarSource(BotTimeline::Entry const& entry)
    {
        return std::string_view(entry.Source) == "cast_bar";
    }
} // namespace BotRotationDetail

namespace
{

    /// The members one effect of \a healer's \a info reaches: the cast's unit target for a single-target effect, the
    /// members inside the radius of the centre for an area effect (capped by the spell's target cap) and the chain's
    /// jumps (`ChainTargets`, each to the most injured within the reach of the one before, as `Spell::SearchChainTargets` picks them)
    /// for a chain effect. Chain jumps come in order, so the caller scales each by `ChainAmplitude`.
    std::vector<Player*> ResolveHealTargets(Player* healer, SpellInfo const* info, SpellEffectInfo const& effect, Unit* explicitTarget,
        std::vector<Player*> const& members)
    {
        std::vector<Player*> out;
        bool const useB = effect.TargetB.GetTarget() != 0;
        SpellImplicitTargetInfo const& pick = useB ? effect.TargetB : effect.TargetA;
        if (!pick.GetTarget())
            return out;
        SpellTargetIndex const index = useB ? SpellTargetIndex::TargetB : SpellTargetIndex::TargetA;
        bool const fromCaster = pick.GetReferenceType() == TARGET_REFERENCE_TYPE_CASTER
            || (useB && effect.TargetA.GetReferenceType() == TARGET_REFERENCE_TYPE_CASTER && !explicitTarget);
        Unit* const centre = fromCaster || !explicitTarget ? static_cast<Unit*>(healer) : explicitTarget;
        auto const isMember = [&](Unit* unit) -> Player*
        {
            for (Player* const member : members)
                if (member == unit)
                    return member;
            return nullptr;
        };
        switch (pick.GetSelectionCategory())
        {
            case TARGET_SELECT_CATEGORY_AREA:
            case TARGET_SELECT_CATEGORY_CONE:
            {
                float const radius = effect.CalcRadius(healer, index).Max;
                if (radius <= 0.0f)
                    return out;
                for (Player* const member : members)
                    if (centre->IsWithinDist(member, radius, true))
                        out.push_back(member);
                std::sort(out.begin(), out.end(), [centre, explicitTarget](Player* a, Player* b)
                {
                    if ((a == explicitTarget) != (b == explicitTarget))
                        return a == explicitTarget;
                    return centre->GetExactDistSq(a) < centre->GetExactDistSq(b);
                });
                if (info->MaxAffectedTargets && out.size() > info->MaxAffectedTargets)
                    out.resize(info->MaxAffectedTargets);
                return out;
            }
            default:
                break;
        }
        if (pick.GetTarget() == TARGET_UNIT_TARGET_CHAINHEAL_ALLY || effect.ChainTargets > 1)
        {
            {
                Player* current = isMember(explicitTarget);
                if (!current)
                    return out;
                float radius = ChainHealReach::JumpYd(info, pick.GetTarget() == TARGET_UNIT_TARGET_CHAINHEAL_ALLY);
                healer->ApplySpellMod(info, SpellModOp::ChainJumpDistance, radius);
                int32 count = std::max(1, effect.ChainTargets);
                healer->ApplySpellMod(info, SpellModOp::ChainTargets, count);
                out.push_back(current);
                while (int32(out.size()) < count)
                {
                    Player* next = nullptr;
                    uint64 most = 0;
                    for (Player* const member : members)
                    {
                        if (std::find(out.begin(), out.end(), member) != out.end())
                            continue;
                        uint64 const deficit = member->GetMaxHealth() - member->GetHealth();
                        if ((!next || deficit > most) && current->IsWithinDist(member, radius))
                        {
                            most = deficit;
                            next = member;
                        }
                    }
                    if (!next)
                        break;
                    out.push_back(next);
                    current = next;
                }
                return out;
            }
        }
        if (fromCaster)
        {
            if (Player* const self = isMember(healer))
                out.push_back(self);
        }
        else if (Player* const target = isMember(explicitTarget))
            out.push_back(target);
        return out;
    }

    bool IsHealEffect(SpellEffectInfo const& effect)
    {
        return effect.IsEffect(SPELL_EFFECT_HEAL) || effect.IsEffect(SPELL_EFFECT_HEAL_PCT);
    }
}

namespace BotRotationDetail
{
    bool SpellHealsOrShields(SpellInfo const* info, uint32 depth /*= 0*/)
    {
        for (SpellEffectInfo const& effect : info->GetEffects())
        {
            if (IsHealEffect(effect) || (effect.IsAura() && (effect.ApplyAuraName == SPELL_AURA_PERIODIC_HEAL || effect.ApplyAuraName == SPELL_AURA_SCHOOL_ABSORB)))
                return true;
            if (depth < 2 && effect.TriggerSpell
                && (effect.IsEffect(SPELL_EFFECT_TRIGGER_SPELL) || effect.IsEffect(SPELL_EFFECT_TRIGGER_SPELL_WITH_VALUE)
                    || (effect.IsAura() && effect.ApplyAuraName == SPELL_AURA_PERIODIC_TRIGGER_SPELL)))
                if (SpellInfo const* const triggered = sSpellMgr->GetSpellInfo(effect.TriggerSpell, DIFFICULTY_NONE))
                    if (SpellHealsOrShields(triggered, depth + 1))
                        return true;
        }
        return false;
    }

    /// What \a info, cast by \a healer on \a explicitTarget and landing \a landMs from now (\a remainingMs of a channel
    /// or cast bar left), does for the party: every heal effect on the members it reaches (a chain jump scaled by the
    /// chain amplitude), the hot ticks and shield an applied aura holds inside \a horizonMs, and what a triggered spell
    /// or a periodic trigger (a channel's tick) does in turn. \a chance scales a proc's expected amount.
    void CollectHealEffects(Player* healer, SpellInfo const* info, Unit* explicitTarget, std::vector<Player*> const& members,
        uint32 landMs, uint32 remainingMs, bool channeled, uint32 horizonMs, float chance, uint32 depth, std::vector<HealHit>& out)
    {
        for (SpellEffectInfo const& effect : info->GetEffects())
        {
            bool const hot = effect.IsAura() && effect.ApplyAuraName == SPELL_AURA_PERIODIC_HEAL;
            bool const shield = effect.IsAura() && effect.ApplyAuraName == SPELL_AURA_SCHOOL_ABSORB;
            bool const periodicTrigger = effect.IsAura() && effect.ApplyAuraName == SPELL_AURA_PERIODIC_TRIGGER_SPELL && effect.TriggerSpell;
            bool const trigger = effect.TriggerSpell && (effect.IsEffect(SPELL_EFFECT_TRIGGER_SPELL) || effect.IsEffect(SPELL_EFFECT_TRIGGER_SPELL_WITH_VALUE));
            if (periodicTrigger)
            {
                SpellInfo const* const triggered = depth < 2 ? sSpellMgr->GetSpellInfo(effect.TriggerSpell, DIFFICULTY_NONE) : nullptr;
                if (!triggered || !SpellHealsOrShields(triggered, depth + 1))
                    continue;
                uint32 const period = std::max<uint32>(1, effect.ApplyAuraPeriod);
                uint32 const span = channeled ? remainingMs : uint32(std::max<int32>(0, info->GetMaxDuration()));
                for (uint32 tick = period; tick <= span && landMs + tick <= horizonMs; tick += period)
                    CollectHealEffects(healer, triggered, explicitTarget, members, landMs + tick, 0, false, horizonMs, chance, depth + 1, out);
                continue;
            }
            if (trigger)
            {
                if (SpellInfo const* const triggered = depth < 2 ? sSpellMgr->GetSpellInfo(effect.TriggerSpell, DIFFICULTY_NONE) : nullptr)
                    if (SpellHealsOrShields(triggered, depth + 1))
                        CollectHealEffects(healer, triggered, explicitTarget, members, landMs, 0, false, horizonMs, chance, depth + 1, out);
                continue;
            }
            if (!IsHealEffect(effect) && !hot && !shield)
                continue;
            std::vector<Player*> const victims = ResolveHealTargets(healer, info, effect, explicitTarget, members);
            float const amplitude = effect.ChainAmplitude > 0.0f ? effect.CalcDamageMultiplier(healer) : 1.0f;
            float scale = 1.0f;
            SpellImplicitTargetInfo const& chainPick = effect.TargetB.GetTarget() ? effect.TargetB : effect.TargetA;
            bool const chain = chainPick.GetTarget() == TARGET_UNIT_TARGET_CHAINHEAL_ALLY || (effect.ChainTargets > 1 && !chainPick.IsArea());
            for (Player* const victim : victims)
            {
                float amount;
                if (effect.IsEffect(SPELL_EFFECT_HEAL_PCT))
                    amount = float(victim->CountPctFromMaxHealth(float(effect.CalcValue(healer))));
                else
                {
                    int32 value = healer->SpellHealingBonusDone(victim, info, effect.CalcValue(healer), hot ? DOT : HEAL, effect);
                    value = victim->SpellHealingBonusTaken(healer, info, value, hot ? DOT : HEAL);
                    amount = float(std::max(0, value));
                }
                amount *= scale * chance;
                if (chain)
                    scale *= amplitude;
                if (amount <= 0.0f)
                    continue;
                if (hot)
                {
                    uint32 const period = std::max<uint32>(1, effect.ApplyAuraPeriod);
                    uint32 const duration = uint32(std::max<int32>(0, info->GetMaxDuration()));
                    uint32 ticks = 0;
                    for (uint32 tick = period; tick <= duration && landMs + tick <= horizonMs; tick += period)
                        ++ticks;
                    if (ticks)
                        out.push_back({ victim, amount * float(ticks), landMs + period, false, ticks, info->Id, period });
                }
                else
                    out.push_back({ victim, amount, landMs, shield, 1, info->Id, 0 });
            }
        }
        if (depth)
            return;
        // The talent-added heals: an aura on the healer that procs a heal off this spell's family, as the
        // proc system would fire it, at the proc's chance.
        for (AuraType const type : { SPELL_AURA_PROC_TRIGGER_SPELL, SPELL_AURA_PROC_TRIGGER_SPELL_WITH_VALUE })
            for (AuraEffect const* const auraEffect : healer->GetAuraEffectsByType(type))
            {
                SpellProcEntry const* const proc = sSpellMgr->GetSpellProcEntry(auraEffect->GetSpellInfo());
                if (!proc || !proc->SpellFamilyName || proc->SpellFamilyName != info->SpellFamilyName || !(proc->SpellFamilyMask & info->SpellFamilyFlags))
                    continue;
                if (!(proc->ProcFlags & (PROC_FLAG_DEAL_HELPFUL_SPELL | PROC_FLAG_DEAL_HELPFUL_ABILITY | PROC_FLAG_DEAL_HELPFUL_PERIODIC)))
                    continue;
                if (!auraEffect->GetSpellEffectInfo().TriggerSpell)
                    continue;
                SpellInfo const* const triggered = sSpellMgr->GetSpellInfo(auraEffect->GetSpellEffectInfo().TriggerSpell, DIFFICULTY_NONE);
                if (!triggered || !SpellHealsOrShields(triggered))
                    continue;
                float const procChance = proc->Chance > 0.0f ? proc->Chance : float(auraEffect->GetSpellInfo()->ProcChance);
                float const factor = procChance > 0.0f ? std::min(procChance, 100.0f) / 100.0f : 1.0f;
                CollectHealEffects(healer, triggered, explicitTarget, members, landMs, 0, false, horizonMs, chance * factor, depth + 1, out);
            }
    }
} // namespace BotRotationDetail

namespace
{
    /// The damage \a caster takes for the members it protects with a redirect that stands (SPELL_AURA_SPLIT_DAMAGE_PCT), hit by hit, each a
    /// share of what lands on them (\a addDamage) while the aura lasts, until the redirect ends itself. An immune caster takes none.
    void AddHandedDamage(Player* caster, std::vector<Player*> const& members, std::function<void(Player*, std::vector<BotTimeline::PathEvent>&)> const& addDamage,
        std::vector<BotTimeline::PathEvent>& events)
    {
        if (!caster->IsAlive() || caster->IsImmunedToDamage(SPELL_SCHOOL_MASK_ALL))
            return;
        float taken = 0.0f;
        for (Player* const member : members)
        {
            if (member == caster)
                continue;
            for (AuraEffect const* const split : member->GetAuraEffectsByType(SPELL_AURA_SPLIT_DAMAGE_PCT))
            {
                if (split->GetCasterGUID() != caster->GetGUID())
                    continue;
                int32 const left = split->GetBase()->GetDuration();
                float const endPct = RedirectEndPct(caster, split->GetSpellInfo());
                std::vector<BotTimeline::PathEvent> hits;
                addDamage(member, hits);
                std::stable_sort(hits.begin(), hits.end(), [](BotTimeline::PathEvent const& a, BotTimeline::PathEvent const& b) { return a.Ms < b.Ms; });
                for (BotTimeline::PathEvent const& hit : hits)
                {
                    if (left >= 0 && hit.Ms > uint32(left))
                        break;
                    float const handed = BotHealProjectMath::HandedLeft(float(caster->GetHealth()), float(caster->GetMaxHealth()), endPct, taken,
                        hit.Amount * float(split->GetAmount()) / 100.0f);
                    if (handed <= 0.0f)
                        break;
                    taken += handed;
                    events.push_back({ hit.Ms, 0, handed, -1, 0 });
                }
            }
        }
    }

    /// One party's list on one map: the enemy casts in progress and predicted, the melee streams, and each member's
    /// survival projection. Built on the thread of \a anchor's map.
    std::shared_ptr<BotTimeline::List> BuildTimeline(Group const* group, Player* anchor, ObjectGuid key, uint64 mapKey)
    {
        using TL = BotTimeline;
        Map* const map = anchor->GetMap();
        uint32 const now = GameTime::GetGameTimeMS();
        auto list = std::make_shared<TL::List>();
        list->Key = key;
        list->MapId = map->GetId();
        list->MapKey = mapKey;
        list->InstanceId = map->GetInstanceId();
        list->BuiltMs = now;
        bool const periodicCounting = sBotTimeline->PeriodicCounting();
        bool const predict = sBotHealPredict->IsIncomingEnabled();

        std::vector<Player*> members;
        if (group)
        {
            for (GroupReference const& reference : group->GetMembers())
                if (Player* const partyMember = reference.GetSource())
                    if (partyMember->GetMap() == map && partyMember->IsAlive())
                        members.push_back(partyMember);
        }
        else if (anchor->IsAlive())
            members.push_back(anchor);

        // The farthest hit the list holds: the survival horizon and every look-ahead a reader asks.
        uint32 const horizonMs = std::max({ sBotTimeline->HorizonMs(), sBotHealPredict->GetPredictMs(),
            sBotHealPredict->GetLeadMs(BotHealPredict::Lead::Absorb), sBotHealPredict->GetLeadMs(BotHealPredict::Lead::External),
            sBotHealPredict->GetLeadMs(BotHealPredict::Lead::Heal) });
        list->HorizonMs = horizonMs;

        std::vector<Unit*> enemies;
        for (Player* const partyMember : members)
            for (Unit* attacker : partyMember->getAttackers())
                if (attacker && attacker->IsAlive() && attacker->GetMap() == map && std::find(enemies.begin(), enemies.end(), attacker) == enemies.end())
                    enemies.push_back(attacker);
        for (Player* const partyMember : members)
            AddTimelineCasters(partyMember, map, enemies);
        for (Player* const partyMember : members)
            for (Creature* const burner : BotAI::BurnersOf(partyMember, SIZE_OF_GRIDS))
                if (std::find(enemies.begin(), enemies.end(), burner) == enemies.end())
                    enemies.push_back(burner);

        int8 interruptReady = -1;
        auto const partyInterruptReady = [&]() -> bool
        {
            if (interruptReady < 0)
            {
                interruptReady = 0;
                if (group)
                    for (GroupReference const& reference : group->GetMembers())
                    {
                        Player* const partyMember = reference.GetSource();
                        if (partyMember && partyMember->IsAlive() && partyMember->GetMap() == map
                            && sBotMgr->IsBotLoggedIn(partyMember->GetGUID()) && sBotRotationMgr->InterruptKickReady(partyMember))
                        {
                            interruptReady = 1;
                            break;
                        }
                    }
            }
            return interruptReady == 1;
        };

        uint8 const difficulty = uint8(map->GetDifficultyID());

        // One enemy ability's damage on every member: the victim share, the direct hit and
        // the cast's whole damage with its periodic ticks and triggered hits.
        auto const fillTargets = [&](TL::Entry& entry, Unit* enemy, SpellInfo const* info, Spell* spell, uint32 landMs,
            int32 smartTarget, float maxDist, uint32 chance, uint32 channelRemainingMs, ObjectGuid unitTarget = ObjectGuid::Empty,
            float damageShare = 1.0f, uint32 randomTargets = 1, CarriedCircle const* carried = nullptr)
        {
            bool const castTime = info->CalcCastTime() > 0;
            bool hasHit = false;
            uint32 periodMs = 0;
            for (SpellEffectInfo const& effect : info->GetEffects())
            {
                hasHit = hasHit || IsHitDamageEffect(effect);
                if (IsPeriodicDamageEffect(effect) || PeriodicTriggerHit(effect))
                    periodMs = std::max<uint32>(periodMs, effect.ApplyAuraPeriod ? effect.ApplyAuraPeriod : 1000);
            }
            entry.PeriodMs = periodMs;
            double const damageFactor = ChallengeModeRun::GetDamageFactor(enemy);
            // The school of the hits, and whether area avoidance lowers them (`Spell::DoEffectOnLaunchTarget` applies it to an
            // area effect or an area attribute of the spell that hits: a periodic trigger's hit is its triggered spell's).
            entry.SchoolMask = info->GetSchoolMask();
            entry.Pierces = info->HasAttribute(SPELL_ATTR0_NO_IMMUNITIES);
            for (SpellEffectInfo const& effect : info->GetEffects())
            {
                SpellInfo const* const tickHit = PeriodicTriggerHit(effect);
                if (tickHit)
                {
                    entry.SchoolMask = tickHit->GetSchoolMask();
                    entry.Pierces = tickHit->HasAttribute(SPELL_ATTR0_NO_IMMUNITIES);
                }
                SpellInfo const* const hitInfo = tickHit ? tickHit : info;
                bool const areaEffect = !tickHit && CarriesDamage(effect) && (effect.IsTargetingArea() || effect.IsAreaAuraEffect());
                entry.AreaHit = entry.AreaHit || areaEffect || hitInfo->HasAttribute(SPELL_ATTR5_TREAT_AS_AREA_EFFECT)
                    || hitInfo->HasAttribute(SPELL_ATTR7_TREAT_AS_NPC_AOE);
            }
            if (Creature const* const creature = enemy->ToCreature())
                entry.Boss = creature->isWorldBoss() || BotDungeonDetail::IsEncounterBoss(creature);
            if (!members.empty())
                entry.Interruptible = info->CanBeInterrupted(members.front(), enemy);
            bool const area = SpellHasAreaHit(enemy, info);
            bool const unheld = !spell && ComingCastUnheld(enemy, info->Id);
            for (Player* const member : members)
            {
                uint32 splitOver = 1, damageSplit = 1;
                float share = carried && !info->HasAttribute(SPELL_ATTR0_CU_SHARE_DAMAGE) ? carried->Hits(member) ? 1.0f : 0.0f : IncomingShare(enemy, info, member, group,
                    spell ? spell->m_targets.GetUnitTargetGUID() : unitTarget,
                    spell && spell->m_targets.HasDst() ? spell->m_targets.GetDstPos() : nullptr, smartTarget, maxDist, splitOver, damageSplit,
                    randomTargets);
                if (unheld)
                    share = ShareWithJumps(enemy, info, member, group, smartTarget, share);
                if (share <= 0.0f)
                    continue;
                TL::Target target;
                target.Member = member->GetGUID();
                target.Name = member->GetName();
                target.Share = share;
                target.SplitOver = splitOver;
                target.LeaveMs = ConeLeaveMs(enemy, info, member, smartTarget, spell ? spell->m_targets.GetUnitTargetGUID() : unitTarget);
                if (!target.LeaveMs)
                    target.LeaveMs = ImpactLeaveMs(enemy, info, member);
                if (!target.LeaveMs)
                    target.LeaveMs = CasterCircleLeaveMs(enemy, info, member);
                if (!target.LeaveMs && !spell && smartTarget == PT_VICTIM)
                    target.LeaveMs = VictimCircleLeaveMs(enemy, info, member);
                WorldLocation const* const dest = spell && spell->m_targets.HasDst() ? spell->m_targets.GetDstPos() : nullptr;
                target.LaunchMs = landMs;
                target.ImpactMs = landMs + SpellHitDelayMs(enemy, info, member, dest);
                if (target.ImpactMs > horizonMs && !periodMs)
                    continue;
                bool learned = false;
                // The amounts are kept before the member's passing reductions; each hit takes those that stand when it is taken.
                float const scriptShare = ScriptShareLeft(member, info, damageShare, landMs);
                float const strike = UnreducedHitDamage(enemy, info, member, spell, learned, false, damageSplit);
                float const raw = strike * scriptShare;
                share = BotHealProjectMath::StruckShare(share, spell && CastGoesUnkicked(enemy, spell), raw / float(std::max<uint64>(1, member->GetMaxHealth())));
                target.Share = share;
                float const factor = share * (chance < 100 ? float(chance) / 100.0f : 1.0f);
                target.Halved = predict && !unheld && !CastGoesUnkicked(enemy, spell) && castTime && info->CanBeInterrupted(member, enemy) && partyInterruptReady();
                float const half = target.Halved ? 0.5f : 1.0f;
                target.HitUnreduced = raw * factor * half;
                target.HitDamage = target.HitUnreduced > 0.0f ? target.HitUnreduced
                    * BotTakenDamage::CurveOf(member, enemy, BotTakenDamage::KindOf(info, SPELL_DIRECT_DAMAGE), landMs, landMs).At(landMs) : 0.0f;
                target.Learned = learned;
                target.TotalUnreduced = target.HitUnreduced;
                target.Taken = BotTakenDamage::CurveOf(member, enemy, LearnedCastKind(enemy->GetEntry(), info->Id, map->GetDifficultyID()));
                target.Hits = 1.0f;
                target.TickStartMs = target.ImpactMs;

                float total = 0.0f, hits = 0.0f, duration = 0.0f;
                uint32 casts = 0;
                if (enemy->IsCreature() && sBotHealPredict->LearnedCast(enemy->GetEntry(), info->Id, difficulty, damageFactor, total, hits, duration, casts))
                {
                    if (channelRemainingMs && duration > 0.0f)
                    {
                        float const fraction = std::clamp(float(channelRemainingMs) / duration, 0.0f, 1.0f);
                        // The strike of a channel in progress has landed: its ticks are left.
                        if (hasHit && periodMs && hits >= 1.5f)
                        {
                            total = std::max(0.0f, total - strike);
                            hits -= 1.0f;
                        }
                        total *= fraction;
                        hits = std::max(1.0f, hits * fraction);
                        duration = float(channelRemainingMs);
                    }
                    // The average of a cast is that of the members it struck, mostly the tank in its armor: a cast of one hit deals this member its own hit, and
                    // no cast that hits deals less than that.
                    if (hasHit && !channelRemainingMs && strike > 0.0f)
                        total = !periodMs && hits < 1.5f ? strike : std::max(total, strike);
                    target.TotalUnreduced = total * scriptShare * factor * half;
                    target.Hits = std::max(1.0f, hits);
                    target.DurationMs = uint32(duration);
                    target.LearnedCast = true;
                    uint32 const interval = uint32(duration / target.Hits);
                    if (hasHit && periodMs && !channelRemainingMs)
                        target.StrikeUnreduced = target.HitUnreduced;
                    target.TickStartMs = channelRemainingMs ? interval : target.ImpactMs + (hasHit ? 0 : interval);
                }
                else if (periodMs)
                {
                    float const levelScale = enemy->GetDamageMultiplierForTarget(member);
                    float periodicTotal = 0.0f;
                    uint32 ticks = 0;
                    for (SpellEffectInfo const& effect : info->GetEffects())
                    {
                        SpellInfo const* const tickHit = PeriodicTriggerHit(effect);
                        if (!IsPeriodicDamageEffect(effect) && !tickHit)
                            continue;
                        uint32 const period = effect.ApplyAuraPeriod ? effect.ApplyAuraPeriod : 1000;
                        int32 const durationMs = channelRemainingMs ? int32(channelRemainingMs) : info->GetDuration();
                        if (durationMs <= 0)
                            continue;
                        uint32 const count = std::max<uint32>(1, uint32(durationMs) / period);
                        // A periodic trigger's tick is its triggered spell's hit (the learned average of that spell
                        // once it has landed, else its effects), cast by the aura's caster.
                        if (tickHit)
                        {
                            bool tickLearned = false;
                            periodicTotal += UnreducedHitDamage(enemy, tickHit, member, nullptr, tickLearned) * float(count);
                            ticks = std::max(ticks, count);
                            continue;
                        }
                        int32 const base = int32(spell ? spell->CalculateDamage(effect, member) : effect.CalcValue(enemy, nullptr, member));
                        periodicTotal += DamageTakenBy(member, enemy, info, effect,
                            float(enemy->SpellDamageBonusDone(member, info, base, DOT, effect, 1, spell)) * levelScale, DOT) * float(count);
                        ticks = std::max(ticks, count);
                    }
                    target.TotalUnreduced = (raw + periodicTotal) * factor * half;
                    if (hasHit)
                        target.StrikeUnreduced = target.HitUnreduced;
                    target.Hits = std::max(1.0f, float(ticks) + (raw > 0.0f ? 1.0f : 0.0f));
                    target.DurationMs = ticks * periodMs;
                    target.TickStartMs = channelRemainingMs ? periodMs : target.ImpactMs + (hasHit ? 0 : periodMs);
                }
                target.SumHits();
                // A channel's ticks on a member that carries its aura are counted from that aura (its own tick timer).
                target.OnAura = channelRemainingMs && CarriesHostilePeriodicAura(member, enemy, info->Id);
                entry.Targets.push_back(std::move(target));
                entry.Interruptible = entry.Interruptible || entry.Targets.back().Halved || info->CanBeInterrupted(member, enemy);
            }
            entry.Shape = area ? TL::Shape::Area : periodMs ? TL::Shape::Periodic : TL::Shape::Single;
            if (!area && !periodMs)
                for (TL::Target const& target : entry.Targets)
                    if (target.Hits >= 1.5f)
                        entry.Shape = TL::Shape::MultiHit;
        };

        for (Unit* enemy : enemies)
        {
            // (a) A cast in progress.
            for (CurrentSpellTypes type : { CURRENT_GENERIC_SPELL, CURRENT_CHANNELED_SPELL })
            {
                Spell* const spell = enemy->GetCurrentSpell(type);
                if (!spell)
                    continue;
                SpellState const state = spell->getState();
                if (state != SPELL_STATE_PREPARING && state != SPELL_STATE_CHANNELING)
                    continue;
                SpellInfo const* const info = spell->GetSpellInfo();
                uint32 const remaining = uint32(std::max<int32>(0, spell->GetTimer()));
                TL::Entry entry;
                entry.Caster = enemy->GetGUID();
                entry.CasterEntry = enemy->GetEntry();
                entry.CasterName = enemy->GetName();
                entry.SpellId = info->Id;
                entry.SpellName = (*info->SpellName)[LOCALE_enUS];
                entry.Source = "cast_bar";
                entry.DueMs = 0;
                entry.LandMs = remaining;
                entry.Channeled = type == CURRENT_CHANNELED_SPELL;
                // A channel's remaining time is its timer once it channels; while its cast time runs (`PREPARING`) the
                // timer is the cast time left, and the whole channel follows the cast.
                uint32 const channelMs = entry.Channeled && state == SPELL_STATE_CHANNELING ? remaining : 0;
                fillTargets(entry, enemy, info, spell, remaining, PT_CAST_BAR, 0.0f, 100, channelMs);
                bool damaging = false;
                for (TL::Target const& target : entry.Targets)
                    damaging = damaging || target.HitDamage > 0.0f || target.Total > 0.0f;
                // A boss's dummy cast whose script casts the damage as a second spell credited to it (Echoing Maul
                // 1242860) carries no unit target and no damage effect, so the cast bar alone shares it with nobody:
                // the learned per-cast damage lands where the boss script's cast call aims (its
                // `bot_boss_event_cast` target kind).
                if (!damaging)
                    if (Creature* const creature = enemy->ToCreature())
                        if (!creature->GetScriptName().empty() && LearnedCastTotal(creature, info->Id) > 0.0f)
                        {
                            BotHealPredict::BossTarget kind;
                            if (sBotHealPredict->BossSpellTarget(creature->GetScriptName(), info->Id, kind))
                            {
                                int32 const target = BossCastTarget(creature, info->Id, kind);
                                if (target != -2)
                                {
                                    entry.Targets.clear();
                                    fillTargets(entry, enemy, info, spell, remaining, target, 0.0f, 100, channelMs);
                                    for (TL::Target const& member : entry.Targets)
                                        damaging = damaging || member.HitDamage > 0.0f || member.Total > 0.0f;
                                }
                            }
                        }
                // An interruptible heal or crowd-control cast with no damage is an entry too, so
                // the kick assignment ranks it.
                std::string kickWhat;
                if (!damaging && sBotTimeline->KickAssign() && SpellKickDanger(info, kickWhat) <= 3 && info->CanBeInterrupted(anchor, enemy))
                {
                    entry.Interruptible = true;
                    damaging = true;
                }
                if (damaging)
                    list->Entries.push_back(std::move(entry));
            }

            // (c) The casts the enemy's scripts will start, and the circles of its auras on the members: each lands round its bearer as the aura ends.
            if (predict)
            {
                std::vector<PredictedCast> predicted;
                CollectPredictedCasts(enemy, horizonMs, predicted);
                std::vector<CarriedCircle> circles;
                for (Player* const bearer : members)
                {
                    std::vector<BotHazard::CarriedArea> areas = BotHazard::CarriedAurasOf(bearer);
                    // The circle its cast under way leaves at each member it has marked.
                    if (BotHazard::CarriedArea marked; BotHazard::GetCarriedArea(bearer, marked) && marked.Marked && marked.Caster == enemy->GetGUID() && marked.Row->AreaSpellId)
                        areas.push_back(marked);
                    for (BotHazard::CarriedArea const& area : areas)
                        if (area.Caster == enemy->GetGUID())
                            if (SpellInfo const* const hit = sSpellMgr->GetSpellInfo(area.Row->AreaSpellId, map->GetDifficultyID()))
                            {
                                circles.push_back(CarriedCircle::Of(bearer, area, hit->Id));
                                if (std::any_of(predicted.begin(), predicted.end(), [&](PredictedCast const& p) { return p.Unit == bearer->GetGUID() && p.Info->Id == hit->Id; }))
                                    continue;
                                for (uint32 const landMs : BotHealProjectMath::LandingsWithin(uint32(area.RemainingMs), area.PeriodMs, area.NextMs, horizonMs))
                                {
                                    PredictedCast cast;
                                    cast.Target = PT_CAST_BAR;
                                    cast.Info = hit;
                                    cast.DueMs = cast.LandMs = landMs;
                                    cast.Source = "carried";
                                    cast.Unit = bearer->GetGUID();
                                    predicted.push_back(cast);
                                }
                            }
                }
                // A strike at a point that a member stands in with no way out.
                for (Player* const member : members)
                    if (BotAI::StuckStrike const stuck = BotAI::StuckStrikeOf(member); stuck.SpellId && stuck.Caster == enemy->GetGUID())
                        if (SpellInfo const* const hit = sSpellMgr->GetSpellInfo(stuck.SpellId, map->GetDifficultyID()))
                        {
                            circles.push_back({ member->GetGUID(), hit->Id, member->GetPositionX(), member->GetPositionY(), 0.0f });
                            PredictedCast cast;
                            cast.Target = PT_CAST_BAR;
                            cast.Info = hit;
                            cast.DueMs = cast.LandMs = uint32(stuck.LandsAtMs - int64(GameTime::GetGameTimeMS()));
                            cast.Source = "stuck";
                            cast.Unit = member->GetGUID();
                            predicted.push_back(cast);
                        }
                for (PredictedCast const& p : predicted)
                {
                    TL::Entry entry;
                    entry.Caster = enemy->GetGUID();
                    entry.CasterEntry = enemy->GetEntry();
                    entry.CasterName = enemy->GetName();
                    entry.SpellId = p.Info->Id;
                    entry.SpellName = (*p.Info->SpellName)[LOCALE_enUS];
                    entry.Source = p.Source;
                    entry.EventId = p.EventId;
                    entry.TargetKind = p.Target;
                    entry.MaxDist = p.MaxDist;
                    entry.HpPct = p.HpPct;
                    entry.BandPct = p.BandPct;
                    entry.DrainPctPerSec = p.DrainPctPerSec;
                    entry.Chance = p.Chance;
                    entry.DueMs = p.DueMs;
                    entry.LandMs = p.LandMs;
                    auto const circle = std::find_if(circles.begin(), circles.end(), [&](CarriedCircle const& one) { return one.Bearer == p.Unit && one.SpellId == p.Info->Id; });
                    if (circle != circles.end())
                        entry.Bearer = circle->Bearer;
                    fillTargets(entry, enemy, p.Info, nullptr, p.LandMs, p.Target, p.MaxDist, p.Chance, 0, p.Unit, p.DamageShare, p.Targets,
                        circle != circles.end() ? &*circle : nullptr);
                    list->Entries.push_back(std::move(entry));
                }
            }

            // (d) The strikes on every member of a creature that burns the party, for as long as it lives, and the first strike of each one \a enemy's
            // script summons next: how long those live is told once they stand.
            Creature* const burner = predict ? enemy->ToCreature() : nullptr;
            auto const addStrikes = [&](SpellInfo const* aura, uint32 firstMs, uint32 periodMs, uint32 endMs, float onTank, float onOthers)
            {
                uint32 const strikes = BotHealProjectMath::StrikesWithin(firstMs, periodMs, endMs, horizonMs);
                if (!strikes)
                    return;
                TL::Entry entry;
                entry.Caster = enemy->GetGUID();
                entry.CasterEntry = enemy->GetEntry();
                entry.CasterName = enemy->GetName();
                entry.SpellId = aura->Id;
                entry.SpellName = (*aura->SpellName)[LOCALE_enUS];
                entry.Source = BotTimeline::BURN_SOURCE;
                entry.TargetKind = PT_AREA;
                entry.Shape = TL::Shape::Area;
                entry.DueMs = entry.LandMs = firstMs;
                entry.PeriodMs = entry.IntervalMs = periodMs;
                entry.EndMs = endMs;
                entry.SchoolMask = aura->GetSchoolMask();
                entry.AreaHit = true;
                for (Player* const member : members)
                {
                    TL::Target target;
                    target.Member = member->GetGUID();
                    target.Name = member->GetName();
                    target.Share = 1.0f;
                    target.ImpactMs = target.LaunchMs = target.TickStartMs = firstMs;
                    target.Hits = float(strikes);
                    target.DurationMs = strikes * periodMs;
                    target.HitUnreduced = sBotLfgMgr->IsPartyTank(member) ? onTank : onOthers;
                    target.TotalUnreduced = target.HitUnreduced * float(strikes);
                    target.Taken = BotTakenDamage::CurveOf(member, enemy, BotTakenDamage::KindOf(aura, SPELL_DIRECT_DAMAGE));
                    target.HitDamage = target.HitUnreduced * target.Taken.At(firstMs);
                    target.SumHits();
                    entry.Targets.push_back(std::move(target));
                }
                list->Entries.push_back(std::move(entry));
            };
            if (burner)
                if (std::optional<BotAI::BurnStrike> const strike = BotAI::BurnStrikeOf(burner))
                    addStrikes(strike->Aura, strike->NextMs, strike->PeriodMs, BotAI::BurnerDiesInMs(burner, members), strike->OnTank, strike->OnOthers);
            if (BotComingBurners coming; burner && burner->IsInCombat() && InstanceBotInfo::Of(burner->GetInstanceScript()).GetComingBurners(burner, coming))
            {
                InstanceMap const* const instance = map->ToInstanceMap();
                ChallengeModeRun const* const challenge = instance ? instance->GetChallengeModeRun() : nullptr;
                double tankPerSec = 0.0, othersPerSec = 0.0;
                SpellInfo const* const aura = sSpellMgr->GetSpellInfo(coming.aura, map->GetDifficultyID());
                uint32 periodMs = 0;
                if (aura)
                    for (SpellEffectInfo const& effect : aura->GetEffects())
                        periodMs = std::max(periodMs, effect.ApplyAuraPeriod);
                if (periodMs && BotGatherCapacity::TankIncoming(coming.entry, std::max<uint32>(challenge && challenge->GetState() == ChallengeModeRunState::Running ? challenge->GetLevel() : 2, 2), tankPerSec, &othersPerSec))
                {
                    uint32 const firstMs = coming.inMs + periodMs;
                    // The damage a second of a row on the others is that of the four beside the tank together.
                    constexpr uint32 MEMBERS_BESIDE_TANK = 4;
                    float const periodSec = float(periodMs) / 1000.0f;
                    for (uint32 i = 0; i < coming.count; ++i)
                        addStrikes(aura, firstMs, periodMs, firstMs + 1, float(tankPerSec) * periodSec, float(othersPerSec) * periodSec / float(MEMBERS_BESIDE_TANK));
                }
            }

            // (b) The melee swing stream on a member.
            Unit* const victim = enemy->GetVictim();
            Player* victimMember = nullptr;
            for (Player* const member : members)
                if (member == victim)
                    victimMember = member;
            uint32 swingDelayMs = 0;
            if (victimMember && enemy->IsEngaged() && MeleeSwingDelayMs(enemy, swingDelayMs))
            {
                TL::Entry entry;
                entry.Caster = enemy->GetGUID();
                entry.CasterEntry = enemy->GetEntry();
                entry.CasterName = enemy->GetName();
                entry.SpellId = 0;
                entry.SpellName = "melee";
                entry.SchoolMask = SPELL_SCHOOL_MASK_NORMAL;
                entry.Source = "melee";
                entry.DueMs = swingDelayMs;
                entry.LandMs = entry.DueMs;
                entry.IntervalMs = SwingIntervalMs(enemy);
                entry.EndMs = DiesInMs(enemy);
                entry.InRange = enemy->HasUnitState(UNIT_STATE_MELEE_ATTACKING) && enemy->IsWithinMeleeRange(victimMember);
                // Out of reach (walking in, or chasing a tank that brings a chained gather to its stand): when it arrives.
                // A creature chasing out of reach arrives after its walk and anything holding it (a cast, a stun, a root);
                // one that does not chase into melee reach (a caster at range, a creature standing still) never arrives.
                if (!entry.InRange)
                {
                    if (!ChasesIntoMelee(enemy, victimMember))
                        entry.ArriveMs = BotHealProjectMath::NEVER_MS;
                    else
                    {
                        uint32 const walkMs = sBotLfgMgr->IsPartyTank(victimMember) ? BotPullApproachOrders::StandWalkMs(victimMember) : 0;
                        uint32 const holdMs = MeleeHoldMs(enemy, true);
                        uint32 const arrive = BotHealProjectMath::ArrivalMs(enemy->GetExactDist(victimMember), enemy->GetMeleeRange(victimMember),
                            enemy->GetSpeed(MOVE_RUN), walkMs);
                        entry.ArriveMs = arrive == BotHealProjectMath::NEVER_MS || holdMs == BotHealProjectMath::NEVER_MS
                            ? BotHealProjectMath::NEVER_MS : uint32(std::min<uint64>(uint64(arrive) + holdMs, BotHealProjectMath::NEVER_MS - 1));
                    }
                }
                double const damageFactor = ChallengeModeRun::GetDamageFactor(enemy);
                TL::Target target;
                target.Member = victimMember->GetGUID();
                target.Name = victimMember->GetName();
                target.Share = 1.0f;
                target.ImpactMs = entry.DueMs;
                target.LaunchMs = entry.DueMs;
                target.TickStartMs = entry.DueMs;
                target.HitUnreduced = UnreducedSwingDamage(enemy, victimMember);
                target.Taken = BotTakenDamage::CurveOf(victimMember, enemy, BotTakenDamage::KindOf(nullptr, DIRECT_DAMAGE));
                float total = 0.0f, hits = 0.0f, duration = 0.0f;
                uint32 casts = 0;
                if (periodicCounting && enemy->IsCreature() && sBotHealPredict->LearnedCast(enemy->GetEntry(), 0, difficulty, damageFactor, total, hits, duration, casts))
                {
                    target.HitUnreduced = total;
                    target.LearnedCast = true;
                }
                // A landed swing on this victim (its armor and block taken from it, before absorbs) once ten landed, and every swing
                // is not a landed hit: the learned share of landed swings for this creature and victim.
                if (enemy->IsCreature())
                {
                    BotHealPredict::SwingVictim const of = BotHealPredict::SwingVictim::Of(victimMember);
                    float landed = 0.0f;
                    if (sBotHealPredict->LandedSwingDamage(enemy->GetEntry(), difficulty, of, damageFactor, landed))
                        target.HitUnreduced = landed;
                    target.LandedShare = sBotHealPredict->LandedShare(enemy->GetEntry(), difficulty, of);
                    target.HitUnreduced *= target.LandedShare;
                    target.HelplessMs = HelplessMs(victimMember);
                }
                target.TotalUnreduced = target.HitUnreduced * BotHealProjectMath::SwingShare(target.LandedShare, target.HelplessFromMs, target.HelplessMs, entry.DueMs);
                target.SumHits();
                target.HitDamage = target.Total;
                entry.Targets.push_back(std::move(target));
                list->Entries.push_back(std::move(entry));
            }
        }

        // (e) The spells on their way to a member: their casts are over, and their hits have taken the member's reductions as they left.
        if (predict)
            for (Player* const member : members)
                for (BotHealPredict::Thrown const& thrown : sBotHealPredict->ThrownAt(member->GetGUID()))
                {
                    SpellInfo const* const info = sSpellMgr->GetSpellInfo(thrown.Spell, map->GetDifficultyID());
                    Unit* const caster = ObjectAccessor::GetUnit(*member, thrown.Caster);
                    if (!info || !caster)
                        continue;
                    bool learned = false;
                    float const damage = UnreducedHitDamage(caster, info, member, nullptr, learned) * thrown.Share;
                    if (damage <= 0.0f)
                        continue;
                    TL::Entry entry;
                    entry.Caster = caster->GetGUID();
                    entry.CasterEntry = caster->GetEntry();
                    entry.CasterName = caster->GetName();
                    entry.SpellId = info->Id;
                    entry.SpellName = (*info->SpellName)[LOCALE_enUS];
                    entry.Source = TL::FLYING_SOURCE;
                    entry.TargetKind = PT_CAST_BAR;
                    entry.LandMs = thrown.LandMs - now;
                    entry.SchoolMask = info->GetSchoolMask();
                    entry.Pierces = info->HasAttribute(SPELL_ATTR0_NO_IMMUNITIES);
                    TL::Target target;
                    target.Member = member->GetGUID();
                    target.Name = member->GetName();
                    target.Share = 1.0f;
                    target.ImpactMs = target.TickStartMs = entry.LandMs;
                    target.HitDamage = target.HitUnreduced = target.TotalUnreduced = damage;
                    target.Learned = learned;
                    target.SumHits();
                    entry.Targets.push_back(std::move(target));
                    list->Entries.push_back(std::move(entry));
                }

        // The stun a cast under way lands on a member that cannot leave it: from then on it avoids no swing.
        std::map<ObjectGuid, std::pair<uint32, uint32>> stuns;
        for (Player* const member : members)
        {
            if (uint32 const heldMs = HelplessMs(member))
            {
                stuns[member->GetGUID()] = { 0, heldMs };
                continue;
            }
            for (TL::Entry const& entry : list->Entries)
            {
                bool const lands = entry.SpellId && entry.Chance >= 100 && !entry.Interruptible && (IsCastBarSource(entry) || std::string_view(entry.Source) == "stuck");
                SpellInfo const* const info = lands ? sSpellMgr->GetSpellInfo(entry.SpellId, map->GetDifficultyID()) : nullptr;
                if (!info || !info->HasAura(SPELL_AURA_MOD_STUN))
                    continue;
                auto const on = std::find_if(entry.Targets.begin(), entry.Targets.end(), [&](TL::Target const& target)
                    { return target.Member == member->GetGUID() && target.Share >= 1.0f && target.SplitOver <= 1 && !target.LeaveMs; });
                if (on == entry.Targets.end())
                    continue;
                Unit const* const caster = ObjectAccessor::GetUnit(*member, entry.Caster);
                for (SpellEffectInfo const& effect : info->GetEffects())
                    if (effect.IsAura(SPELL_AURA_MOD_STUN) && !member->IsImmunedToSpellEffect(info, effect, caster))
                        if (auto const [at, fresh] = stuns.try_emplace(member->GetGUID(), on->ImpactMs, on->ImpactMs + uint32(std::max(0, info->GetMaxDuration())));
                            !fresh && on->ImpactMs < at->second.first)
                            at->second = { on->ImpactMs, on->ImpactMs + uint32(std::max(0, info->GetMaxDuration())) };
            }
        }
        for (TL::Entry& entry : list->Entries)
            if (!entry.SpellId)
                for (TL::Target& target : entry.Targets)
                    if (auto const stun = stuns.find(target.Member); stun != stuns.end() && stun->second.first)
                    {
                        std::tie(target.HelplessFromMs, target.HelplessMs) = stun->second;
                        target.TotalUnreduced = target.HitUnreduced * BotHealProjectMath::SwingShare(target.LandedShare, target.HelplessFromMs, target.HelplessMs, entry.DueMs);
                        target.SumHits();
                        target.HitDamage = target.Total;
                    }

        // The survival projection of every member over the horizon.
        uint32 const survivalMs = sBotTimeline->HorizonMs();
        uint32 const windowMs = sBotTimeline->HealWindowMs();
        // A healer counts for a member while it is alive, inside its heal reach (`HealRange`), in line of sight, not
        // refused by a targeting-interference aura, and holds 10% mana.
        auto const canHeal = [](Player* healer, Player* member)
        {
            if (!healer->IsAlive() || !healer->IsWithinDistInMap(member, sBotRotationMgr->HealRange(healer)) || !healer->IsWithinLOSInMap(member)
                || InterferenceRefuses(healer, member))
                return false;
            int32 const maxMana = healer->GetMaxPower(POWER_MANA);
            return !maxMana || healer->GetPower(POWER_MANA) * 10 >= int32(maxMana);
        };

        // (a) Each party healer's heal cast in progress: the members it reaches and what it lands on each.
        struct CastHit { Player* Healer; HealHit Hit; SpellInfo const* Cast; };
        std::vector<CastHit> castHits;
        std::map<ObjectGuid, uint32> healerLandMs;      // the land time of each healer's heal cast in progress
        for (Player* const healer : members)
        {
            if (!sBotRotationMgr->IsPartyHealer(healer))
                continue;
            for (CurrentSpellTypes type : { CURRENT_GENERIC_SPELL, CURRENT_CHANNELED_SPELL })
            {
                Spell* const spell = healer->GetCurrentSpell(type);
                if (!spell)
                    continue;
                SpellState const state = spell->getState();
                if (state != SPELL_STATE_PREPARING && state != SPELL_STATE_CHANNELING)
                    continue;
                SpellInfo const* const info = spell->GetSpellInfo();
                if (!SpellHealsOrShields(info))
                    continue;
                uint32 const remaining = uint32(std::max<int32>(0, spell->GetTimer()));
                bool const channeled = type == CURRENT_CHANNELED_SPELL;
                uint32& landMs = healerLandMs[healer->GetGUID()];
                landMs = std::max(landMs, remaining);
                std::vector<HealHit> hits;
                CollectHealEffects(healer, info, spell->m_targets.GetUnitTarget(), members, channeled ? 0 : remaining, remaining, channeled,
                    survivalMs, 1.0f, 0, hits);
                for (HealHit const& hit : hits)
                    if (canHeal(healer, hit.Member))
                        castHits.push_back({ healer, hit, info });
            }
        }

        // The damage landing on a member, hit by hit at its land time.
        using Ev = TL::PathEvent;   // Kind: 0 damage, 1 heal, 2 shield
        auto const addDamage = [&](Player* member, std::vector<Ev>& events)
        {
            for (uint32 i = 0; i < list->Entries.size(); ++i)
            {
                TL::Entry const& entry = list->Entries[i];
                for (uint32 t = 0; t < entry.Targets.size(); ++t)
                {
                    TL::Target const& target = entry.Targets[t];
                    if (target.Member != member->GetGUID() || target.OnAura)
                        continue;
                    if (!entry.SpellId)
                    {
                        if (!entry.InRange || target.HitDamage <= 0.0f)
                            continue;
                        for (uint32 at = entry.DueMs; at <= survivalMs && at < entry.EndMs; at += std::max<uint32>(1, entry.IntervalMs))
                            events.push_back({ at, 0, target.SwingAt(at), int32(i), t });
                    }
                    else if (!periodicCounting)
                    {
                        if (target.ImpactMs <= survivalMs && target.HitDamage > 0.0f)
                            events.push_back({ target.ImpactMs, 0, target.HitDamage, int32(i), t });
                    }
                    else if (target.Hits < 1.5f)
                    {
                        if (target.ImpactMs <= survivalMs && target.Total > 0.0f)
                            events.push_back({ target.ImpactMs, 0, target.Total, int32(i), t });
                    }
                    else
                    {
                        for (uint32 k = 0; k < target.HitCount(); ++k)
                        {
                            uint32 const at = target.TickStartMs + k * target.HitIntervalMs();
                            if (at <= survivalMs && target.Total > 0.0f)
                                events.push_back({ at, 0, target.HitAt(k), int32(i), t });
                        }
                    }
                }
            }

            // The enemy periodic damage already on the member (bleeds, damage over time, a channel's aura), tick by tick; a
            // channel in progress names its cast-bar entry as the driver.
            if (periodicCounting)
            {
                std::vector<HostilePeriodicTick> ticks;
                CollectHostilePeriodicTicks(member, survivalMs, ticks);
                for (HostilePeriodicTick const& tick : ticks)
                {
                    int32 entryIndex = -1;
                    uint32 targetIndex = 0;
                    for (uint32 i = 0; i < list->Entries.size() && entryIndex < 0; ++i)
                    {
                        TL::Entry const& entry = list->Entries[i];
                        if (entry.SpellId != tick.Effect->GetId() || entry.Caster != tick.Caster->GetGUID() || !IsCastBarSource(entry))
                            continue;
                        for (uint32 t = 0; t < entry.Targets.size(); ++t)
                            if (entry.Targets[t].Member == member->GetGUID() && !entry.Targets[t].Halved)
                            {
                                entryIndex = int32(i);
                                targetIndex = t;
                                break;
                            }
                    }
                    for (uint32 k = 0; k < tick.Ticks; ++k)
                        events.push_back({ tick.TickMs(k), 0, tick.TickAt(k), entryIndex, targetIndex, tick.Schools });
                    if (tick.LastShare > 0.0f)
                        events.push_back({ tick.LastMs, 0, tick.LastTick(), entryIndex, targetIndex, tick.Schools });
                }
            }
        };

        for (Player* const member : members)
        {
            TL::Member projection;
            projection.Guid = member->GetGUID();
            projection.Name = member->GetName();
            projection.Health = member->GetHealth();
            projection.MaxHealth = std::max<uint64>(1, member->GetMaxHealth());
            projection.Passing = BotTakenDamage::PassingAuras(member);
            if (auto const stun = stuns.find(member->GetGUID()); stun != stuns.end())
                std::tie(projection.HelplessFromMs, projection.HelplessMs) = stun->second;

            // What the redirects the member put on others (Blessing of Sacrifice) hand it comes before its own hits of the same moment.
            std::vector<Ev> events;
            AddHandedDamage(member, members, addDamage, events);
            addDamage(member, events);

            auto const addPart = [&](char const* kind, std::string const& healer, uint32 spell, std::string const& name, float amount, uint32 at, uint32 ticks)
            {
                TL::HealPart part;
                part.Kind = kind;
                part.Healer = healer;
                part.SpellId = spell;
                part.SpellName = name;
                part.Amount = amount;
                part.AtMs = at;
                part.Ticks = ticks;
                projection.Healing += amount;
                projection.Parts.push_back(std::move(part));
            };
            float measuredPerMs = 0.0f;
            bool healed = false;            // a healer reaches the member
            std::vector<ObjectGuid> healersCounted;
            auto const countHealer = [&](Player* healer)
            {
                if (std::find(healersCounted.begin(), healersCounted.end(), healer->GetGUID()) == healersCounted.end())
                    healersCounted.push_back(healer->GetGUID());
            };

            // (a) casts in progress that reach the member
            for (CastHit const& castHit : castHits)
            {
                if (castHit.Hit.Member != member)
                    continue;
                std::string name = (*castHit.Cast->SpellName)[LOCALE_enUS];
                if (castHit.Hit.HealSpell != castHit.Cast->Id)
                    name += Trinity::StringFormat(" via {}", castHit.Hit.HealSpell);
                addPart(castHit.Hit.Shield ? "shield" : "cast", castHit.Healer->GetName(), castHit.Cast->Id, name, castHit.Hit.Amount, castHit.Hit.AtMs, castHit.Hit.Ticks);
                countHealer(castHit.Healer);
                if (castHit.Hit.Shield)
                    events.push_back({ castHit.Hit.AtMs, 2, castHit.Hit.Amount, -1, 0 });
                else
                    for (uint32 k = 0; k < castHit.Hit.Ticks; ++k)
                        events.push_back({ castHit.Hit.AtMs + k * castHit.Hit.PeriodMs, 1, castHit.Hit.Amount / float(castHit.Hit.Ticks), -1, 0 });
            }

            // (b) hot ticks and absorb shields already on the member
            for (AuraEffect const* const auraEffect : member->GetAuraEffectsByType(SPELL_AURA_PERIODIC_HEAL))
            {
                Player* caster = nullptr;
                for (Player* const candidate : members)
                    if (candidate->GetGUID() == auraEffect->GetCasterGUID())
                        caster = candidate;
                int32 const period = auraEffect->GetPeriod();
                if (!caster || period <= 0)
                    continue;
                int32 const duration = auraEffect->GetBase()->GetDuration();
                int32 value = caster->SpellHealingBonusDone(member, auraEffect->GetSpellInfo(), auraEffect->GetAmountAsInt(), DOT,
                    auraEffect->GetSpellEffectInfo(), auraEffect->GetBase()->GetStackAmount(), nullptr, auraEffect);
                value = member->SpellHealingBonusTaken(caster, auraEffect->GetSpellInfo(), value, DOT);
                if (value <= 0)
                    continue;
                // The aura's periodic timer counts the time since its last tick: the next one is due a period after it.
                uint32 ticks = 0, first = 0;
                for (int32 at = std::max(1, period - auraEffect->GetPeriodicTimer()); at <= int32(survivalMs) && (duration < 0 || at <= duration); at += period)
                {
                    if (!ticks)
                        first = uint32(at);
                    events.push_back({ uint32(at), 1, float(value), -1, 0 });
                    ++ticks;
                }
                float const lastShare = LastTickShareWithin(auraEffect, survivalMs);
                if (lastShare > 0.0f)
                {
                    if (!ticks)
                        first = uint32(duration);
                    events.push_back({ uint32(duration), 1, float(value) * lastShare, -1, 0 });
                }
                if (ticks || lastShare > 0.0f)
                    addPart("hot", caster->GetName(), auraEffect->GetId(), (*auraEffect->GetSpellInfo()->SpellName)[LOCALE_enUS],
                        float(value) * (float(ticks) + lastShare), first, ticks + (lastShare > 0.0f ? 1 : 0));
            }
            for (AuraEffect const* const auraEffect : member->GetAuraEffectsByType(SPELL_AURA_SCHOOL_ABSORB))
            {
                if (auraEffect->GetAmount() <= 0)
                    continue;
                Unit* const caster = auraEffect->GetCaster();
                addPart("shield", caster ? caster->GetName() : std::string("?"), auraEffect->GetId(), (*auraEffect->GetSpellInfo()->SpellName)[LOCALE_enUS],
                    float(auraEffect->GetAmount()), 0, 1);
                events.push_back({ 0, 2, float(auraEffect->GetAmount()), -1, 0 });
            }

            // (c) the member's measured healing from the party's healers, over the window, for the rest of the horizon
            for (Player* const healer : members)
            {
                if (!sBotRotationMgr->IsPartyHealer(healer) || !canHeal(healer, member))
                    continue;
                healed = true;
                uint64 amount = 0;
                if (!sBotTimeline->MeasuredHealing(healer->GetGUID(), member->GetGUID(), now, windowMs, amount))
                    continue;
                float const perMs = float(amount) / float(windowMs);
                measuredPerMs += perMs;
                constexpr uint32 STEP_MS = 250;
                // From the land time of the healer's own cast in progress (0 when it is not casting).
                auto const landItr = healerLandMs.find(healer->GetGUID());
                uint32 const fromMs = landItr != healerLandMs.end() ? landItr->second : 0;
                for (uint32 at = std::max(STEP_MS, (fromMs + STEP_MS - 1) / STEP_MS * STEP_MS); at <= survivalMs; at += STEP_MS)
                    events.push_back({ at, 1, perMs * float(STEP_MS), -1, 0 });
                addPart("measured", healer->GetName(), 0, "", perMs * float(survivalMs > fromMs ? survivalMs - fromMs : 0), fromMs, 1);
                countHealer(healer);
            }
            // (d) what the healers add between two hits of one cast, landed with the later one
            if (healed)
            {
                std::map<std::pair<ObjectGuid, uint32>, std::set<uint32>> hits;
                for (Ev const& ev : events)
                    if (ev.Kind == 0 && ev.Entry >= 0 && ev.Ms)
                        if (TL::Entry const& entry = list->Entries[uint32(ev.Entry)]; entry.SpellId)
                            hits[{ entry.Caster, entry.SpellId }].insert(ev.Ms);
                float between = 0.0f;
                std::set<uint32> healedAt;
                for (auto const& [cast, times] : hits)
                    for (auto later = std::next(times.begin()); later != times.end(); ++later)
                        if (float const amount = BotHealProjectMath::HealBetweenHits(float(projection.MaxHealth), *later - *std::prev(later), measuredPerMs);
                            amount > 0.0f && healedAt.insert(*later).second)
                        {
                            events.push_back({ *later - 1, 1, amount, -1, 0 });
                            between += amount;
                        }
                if (between > 0.0f)
                    addPart("between", "", 0, "", between, *healedAt.begin(), uint32(healedAt.size()));
            }
            projection.Healers = uint32(healersCounted.size());
            for (char const* kind : { "cast", "hot", "shield", "measured", "between" })
                for (TL::HealPart const& part : projection.Parts)
                    if (std::string_view(part.Kind) == kind)
                    {
                        projection.HealSource += projection.HealSource.empty() ? "" : "+";
                        projection.HealSource += kind;
                        break;
                    }
            if (projection.HealSource.empty())
                projection.HealSource = "none";

            // The path in time order: damage at each hit's land time, healing at its land/tick time, health capped at
            // the maximum at every step, shields absorbing before health.
            std::stable_sort(events.begin(), events.end(), [](Ev const& a, Ev const& b) { return a.Ms != b.Ms ? a.Ms < b.Ms : a.Kind == 0 && b.Kind != 0; });
            projection.Events = events;
            float const maxHealth = float(projection.MaxHealth);
            float const floorAbs = maxHealth * float(sBotTimeline->DeadlyFloorPct()) / 100.0f;
            // One walk of the path; \a unhalve doubles the halved damage of that entry (the
            // entry as it lands when its kick is not made), -1 walks the list as it is.
            struct Walk { float Health = 0.0f, Lowest = 0.0f, Damage = 0.0f; int32 Crossing = -1; uint32 CrossingTarget = 0; };
            auto const walk = [&](int32 unhalve)
            {
                Walk w;
                w.Health = float(projection.Health);
                w.Lowest = w.Health;
                float shield = 0.0f;
                for (Ev const& ev : events)
                {
                    if (ev.Kind == 2)
                        shield += ev.Amount;
                    else if (ev.Kind == 1)
                        w.Health = std::min(maxHealth, w.Health + ev.Amount);
                    else
                    {
                        float amount = ev.Amount;
                        if (unhalve >= 0 && ev.Entry == unhalve && list->Entries[uint32(ev.Entry)].Targets[ev.TargetIndex].Halved)
                            amount *= 2.0f;
                        w.Damage += amount;
                        float const absorbed = std::min(shield, amount);
                        shield -= absorbed;
                        w.Health -= amount - absorbed;
                        w.Lowest = std::min(w.Lowest, w.Health);
                        if (w.Crossing < 0 && w.Health < floorAbs)
                        {
                            w.Crossing = ev.Entry;
                            w.CrossingTarget = ev.TargetIndex;
                        }
                        if (w.Health <= 0.0f)
                            break;
                    }
                }
                return w;
            };
            Walk const base = walk(-1);
            projection.DamageWithinHorizon = base.Damage;
            projection.ProjectionPct = base.Health * 100.0f / maxHealth;
            projection.LowestPct = base.Lowest * 100.0f / maxHealth;
            projection.Deadly = base.Lowest < floorAbs && projection.Health > 0;
            if (projection.Deadly && base.Crossing >= 0)
            {
                projection.Drivers.push_back(uint32(base.Crossing));
                list->Entries[uint32(base.Crossing)].Targets[base.CrossingTarget].Deadly = true;
                list->Entries[uint32(base.Crossing)].Deadly = true;
            }
            // Deadly if unkicked: an entry with halved damage on this member, walked at its full damage.
            for (uint32 i = 0; i < list->Entries.size(); ++i)
            {
                TL::Entry& entry = list->Entries[i];
                for (uint32 t = 0; t < entry.Targets.size(); ++t)
                {
                    TL::Target& target = entry.Targets[t];
                    if (target.Member != member->GetGUID() || projection.Health == 0)
                        continue;
                    if (!target.Halved)
                    {
                        if (target.Deadly)
                            target.DeadlyIfUnkicked = entry.DeadlyIfUnkicked = true;
                        continue;
                    }
                    Walk const full = walk(int32(i));
                    if (full.Lowest < floorAbs && (!projection.Deadly || full.Crossing == int32(i)))
                        target.DeadlyIfUnkicked = entry.DeadlyIfUnkicked = true;
                }
            }
            list->Members.push_back(std::move(projection));
        }
        // The kick danger rank of each interruptible entry and why (`.bots timeline`, the kick assignment).
        for (TL::Entry& entry : list->Entries)
            if (entry.Interruptible && entry.SpellId)
                if (SpellInfo const* const info = sSpellMgr->GetSpellInfo(entry.SpellId, map->GetDifficultyID()))
                    entry.KickRank = uint8(EntryKickDanger(entry, info, entry.KickReason));
        // What the party's members really did against the casts that read the projection (the follow-ups).
        for (Player* const member : members)
            sBotTimeline->Observe(member->GetGUID(), member->GetHealthPct(), true, now);
        if (group)
            for (GroupReference const& reference : group->GetMembers())
                if (Player* const partyMember = reference.GetSource())
                    if (partyMember->GetMap() == map && !partyMember->IsAlive())
                        sBotTimeline->Observe(partyMember->GetGUID(), 0.0f, false, now);
        return list;
    }
}

namespace BotRotationDetail
{
    /// The fresh list of \a member's party on its map, built by the first reader of a refresh period.
    BotTimeline::ListPtr AcquireTimeline(Unit* member)
    {
        Player* const memberPlayer = member->ToPlayer();
        if (!memberPlayer || !member->GetMap())
            return nullptr;
        Group const* const group = memberPlayer->GetGroup();
        ObjectGuid const key = group ? group->GetGUID() : memberPlayer->GetGUID();
        uint64 const mapKey = (uint64(member->GetMap()->GetInstanceId()) << 32) | member->GetMap()->GetId();
        uint32 const now = GameTime::GetGameTimeMS();
        if (BotTimeline::ListPtr fresh = sBotTimeline->Fresh(key, mapKey, now))
            return fresh;
        std::shared_ptr<BotTimeline::List> list = BuildTimeline(group, memberPlayer, key, mapKey);
        sBotTimeline->Publish(list);
        return list;
    }
} // namespace BotRotationDetail
