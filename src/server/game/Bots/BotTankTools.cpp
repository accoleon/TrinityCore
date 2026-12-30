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

// BotTankTools: a tank's own tools, read from its rotation, its spells' data and what its casts did.

#include "BotTankTools.h"
#include "BotHealPredict.h"
#include "BotRotationMgr.h"
#include "BotRotationMgrInternal.h"
#include "BotTankRules.h"
#include "Creature.h"
#include "DB2Stores.h"
#include "Map.h"
#include "Player.h"
#include "SpellAuraEffects.h"
#include "SpellAuras.h"
#include "SpellHistory.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include <algorithm>
#include <bit>
#include <set>
#include <string>
#include <unordered_set>

namespace
{
    /// Whether \a node is true only while the tank walks a gather: `pull_gather == 1` itself or a part every branch of an `and` needs.
    bool NeedsGatherWalk(BotRotationDsl::Expr const* node)
    {
        using Kind = BotRotationDsl::Expr::Kind;
        if (!node)
            return false;
        if (node->Type == Kind::And)
            return std::ranges::any_of(node->Args, NeedsGatherWalk);
        return node->Type == Kind::Cmp && node->Op == BotRotationDsl::OpEq && node->Args.size() == 2
            && node->Args[0]->Type == Kind::Gate && node->Args[0]->Gate == BotRotationDsl::G_PullGather
            && node->Args[1]->Type == Kind::Number && node->Args[1]->Number == 1;
    }

    char const* EnglishName(SpellInfo const* info)
    {
        return info->SpellName ? (*info->SpellName)[LOCALE_enUS] : "";
    }

    /// The names of the spells that taunt.
    std::unordered_set<std::string> const& TauntNames()
    {
        static std::unordered_set<std::string> const names = []
        {
            std::unordered_set<std::string> found;
            sSpellMgr->ForEachSpellInfoWithEffect({ SPELL_EFFECT_ATTACK_ME }, [&](SpellInfo const* info)
            {
                if (info->HasEffect(SPELL_EFFECT_ATTACK_ME))
                    if (char const* const name = EnglishName(info); name && *name)
                        found.insert(name);
            });
            return found;
        }();
        return names;
    }

    /// Whether \a info only runs a script on a chosen target and shares its name with a spell that taunts.
    bool TauntsByScript(SpellInfo const* info)
    {
        if (info->GetEffects().size() != 1 || !info->GetEffect(EFFECT_0).IsEffect(SPELL_EFFECT_DUMMY)
            || !(info->GetEffect(EFFECT_0).GetProvidedTargetMask() & TARGET_FLAG_UNIT_MASK))
            return false;
        char const* const name = EnglishName(info);
        return name && TauntNames().contains(name);
    }

    bool CanPay(Player const* player, SpellInfo const* info)
    {
        for (SpellPowerCost const& cost : info->CalcPowerCost(player, info->GetSchoolMask()))
        {
            if (cost.Amount <= 0)
                continue;
            if (cost.Power == POWER_HEALTH || cost.Power >= MAX_POWERS)
                return false;
            int32 const has = cost.Power == POWER_RUNES ? int32(std::popcount(player->GetRunesState())) : int32(player->GetPower(cost.Power));
            if (has < cost.Amount)
                return false;
        }
        return true;
    }

    uint32 RecoveryMs(Player const* player, SpellInfo const* info)
    {
        SpellHistory const* const history = player->GetSpellHistory();
        return BotTankRules::EffectiveRecoveryMs(std::max(info->RecoveryTime, info->CategoryRecoveryTime),
            uint32(std::max(0, history->GetChargeRecoveryTime(info->ChargeCategoryId))),
            uint32(std::max(0, history->GetMaxCharges(info->ChargeCategoryId))));
    }

    struct LineRow
    {
        uint32 Ability;
        BotTankTools::ScriptedLine Line;
    };
    // Overwhelming Force (`TriggerOverwhelmingForce`): Tiger Palm and Blackout Kick strike a line.
    constexpr LineRow SCRIPTED_LINES[] =
    {
        { 100780, { 451024, 452333 } },
        { 205523, { 451024, 452333 } },
    };

    struct BandRow
    {
        uint32 Ability;
        BotTankTools::ScriptedBand Band;
    };
    // Glacial Advance (`spell_dk_glacial_advance_damage`), Frostwyrm's Fury and its recall (`spell_dk_frostwyrms_fury`).
    constexpr BandRow SCRIPTED_BANDS[] =
    {
        { 194913, { 195975, 30.0f, 8.0f } },
        { 279302, { 279303, 40.0f, 8.0f } },
        { 1265384, { 279303, 40.0f, 8.0f } },
    };
}

namespace
{
    /// The first ability of \a kind the tank knows among its rotation's rules for a gather walk, and its range: one at an enemy, or one without
    /// a target (\a untargeted).
    BotTankTools::Tag FirstOfGather(Player* tank, BotRotationDsl::ActionKind kind, bool untargeted = false)
    {
        BotTankTools::Tag tag;
        BotRotationDsl::Program const* const program = tank
            ? sBotRotationMgr->ResolveRotationProgram(tank, uint32(tank->GetPrimarySpecialization())) : nullptr;
        if (!program)
            return tag;
        for (BotRotationDsl::Rule const& rule : program->Rules())
        {
            BotRotationDsl::Action const& action = rule.Action;
            bool const atEnemy = action.Target == BotRotationDsl::TargetKind::Victim || action.TargetExpr;
            if (action.Kind != kind || !action.SpellId || !tank->HasSpell(action.SpellId)
                || (untargeted ? atEnemy || action.Target != BotRotationDsl::TargetKind::None : !atEnemy)
                || !NeedsGatherWalk(rule.Guard))
                continue;
            SpellInfo const* const info = sSpellMgr->GetSpellInfo(action.SpellId, DIFFICULTY_NONE);
            if (!info)
                continue;
            tag.Spell = action.SpellId;
            tag.RangeYd = info->GetMaxRange(false, tank);
            break;
        }
        return tag;
    }
}

BotTankTools::Tag BotTankTools::GatherTag(Player* tank)
{
    return FirstOfGather(tank, BotRotationDsl::ActionKind::Cast);
}

BotTankTools::Tag BotTankTools::GatherArea(Player* tank)
{
    return FirstOfGather(tank, BotRotationDsl::ActionKind::CastAt);
}

bool BotTankTools::HasGatherSweep(Player* tank)
{
    return FirstOfGather(tank, BotRotationDsl::ActionKind::Cast, true).Spell || GatherArea(tank).Spell;
}

bool BotTankTools::CanCast(Player* tank, uint32 spell)
{
    SpellInfo const* const info = spell ? sSpellMgr->GetSpellInfo(spell, tank->GetMap()->GetDifficultyID()) : nullptr;
    return info && tank->GetSpellHistory()->IsReady(info) && !tank->GetSpellHistory()->HasGlobalCooldown(info) && CanPay(tank, info);
}

float BotTankTools::RecoverySec(Player* tank, uint32 spell)
{
    SpellInfo const* const info = spell ? sSpellMgr->GetSpellInfo(spell, tank->GetMap()->GetDifficultyID()) : nullptr;
    return info ? RecoveryMs(tank, info) / 1000.0f : 0.0f;
}

float BotTankTools::RemainingSec(Player* tank, uint32 spell)
{
    SpellInfo const* const info = spell ? sSpellMgr->GetSpellInfo(spell, tank->GetMap()->GetDifficultyID()) : nullptr;
    if (!info)
        return 0.0f;
    SpellHistory* const history = tank->GetSpellHistory();
    int64 const charge = info->ChargeCategoryId ? int64(history->GetNextChargeRemaining(info->ChargeCategoryId).count()) : 0;
    return float(std::max({ int64(0), int64(history->GetRemainingCooldown(info).count()), charge })) / 1000.0f;
}

namespace
{
    // Death Grip: its pull is done by scripts, so its data names none.
    constexpr uint32 PULLS[] = { 49576 };
}

bool BotTankTools::IsPull(uint32 spell)
{
    return std::ranges::find(PULLS, spell) != std::ranges::end(PULLS);
}

float BotTankTools::PullRangeYd(Player* tank)
{
    float yd = 0.0f;
    for (uint32 const spell : PULLS)
        if (SpellInfo const* const info = tank->HasSpell(spell) ? sSpellMgr->GetSpellInfo(spell, tank->GetMap()->GetDifficultyID()) : nullptr;
            info && tank->GetSpellHistory()->IsReady(info))
            yd = std::max(yd, info->GetMaxRange(false, tank));
    return yd;
}

uint32 BotTankTools::ReadyPull(Player* tank, Creature const* creature, bool cooldown)
{
    if (!creature || !creature->IsAlive() || creature->IsSessile() || creature->IsDungeonBoss() || creature->HasUnitState(UNIT_STATE_ROOT)
        || tank->HasUnitState(UNIT_STATE_JUMPING) || tank->HasUnitMovementFlag(MOVEMENTFLAG_FALLING))
        return 0;
    for (uint32 const spell : PULLS)
    {
        SpellInfo const* const info = tank->HasSpell(spell) ? sSpellMgr->GetSpellInfo(spell, tank->GetMap()->GetDifficultyID()) : nullptr;
        if (info && tank->GetSpellHistory()->IsReady(info) && !(cooldown && tank->GetSpellHistory()->HasGlobalCooldown(info))
            && tank->IsWithinDistInMap(creature, info->GetMaxRange(false, tank)) && tank->IsWithinLOSInMap(creature)
            && !creature->IsImmunedToSpell(info, MAX_EFFECT_MASK, tank))
            return spell;
    }
    return 0;
}

uint32 BotTankTools::ClassTaunt(Player* bot)
{
    int32 const classBit = int32(1) << (bot->GetClass() - 1);

    // A row without a class mask takes its class from its skill line, so the class's skill lines come from the rows that do
    // carry the mask.
    std::set<uint16> classSkillLines;
    for (SkillLineAbilityEntry const* ability : sSkillLineAbilityStore)
        if (ability->ClassMask & classBit)
            classSkillLines.insert(ability->SkillLine);

    // The lowest id wins, so the pick is stable across builds and rows.
    uint32 direct = 0;
    uint32 scripted = 0;
    for (SkillLineAbilityEntry const* ability : sSkillLineAbilityStore)
    {
        if (!ability->Spell || (!(ability->ClassMask & classBit) && (ability->ClassMask || !classSkillLines.contains(ability->SkillLine))))
            continue;
        SpellInfo const* const info = sSpellMgr->GetSpellInfo(uint32(ability->Spell), DIFFICULTY_NONE);
        if (!info || info->IsPassive() || info->BaseLevel > bot->GetLevel() || !bot->HasSpell(info->Id))
            continue;
        if (info->HasEffect(SPELL_EFFECT_ATTACK_ME))
            direct = direct ? std::min(direct, info->Id) : info->Id;
        else if (!direct && TauntsByScript(info))
            scripted = scripted ? std::min(scripted, info->Id) : info->Id;
    }
    return direct ? direct : scripted;
}

bool BotTankTools::DefersDamage(Unit const* unit)
{
    return unit && unit->HasAura(DEFER_AURA);
}

int64 BotTankTools::DeferredPool(Unit const* unit)
{
    // Light, Moderate and Heavy Stagger: effect 1 is what is left.
    for (uint32 tier : { 124275u, 124274u, 124273u })
        if (AuraEffect const* const total = unit->GetAuraEffect(tier, EFFECT_1))
            return int64(total->GetAmount());
    return 0;
}

BotTankTools::OwnHeal BotTankTools::ReadyHeal(Player* tank)
{
    OwnHeal best;
    if (!tank || DefersDamage(tank) || tank->HasUnitState(UNIT_STATE_LOST_CONTROL))
        return best;
    if (float const pct = RecordHealPct(tank); pct > 0.0f)
        best = { RECORD_STRIKE, pct, true };
    double const maxHealth = double(std::max<uint64>(1, tank->GetMaxHealth()));
    for (BotTankRules::OwnHeals::Row const& row : sBotHealPredict->OwnHealsOf(tank->GetGUID()))
    {
        if (row.Spell == RECORD_STRIKE)
            continue;
        float const pct = float(row.Heal * 100.0 / maxHealth);
        if (pct <= best.Pct || !tank->HasSpell(row.Spell))
            continue;
        SpellInfo const* const info = sSpellMgr->GetSpellInfo(row.Spell, DIFFICULTY_NONE);
        if (!info || !BotTankRules::CountsAsOwnHeal(pct, RecoveryMs(tank, info)) || !tank->GetSpellHistory()->IsReady(info) || !CanPay(tank, info))
            continue;
        best = { row.Spell, pct };
    }
    return best;
}

float BotTankTools::RecordHealPct(Player* tank)
{
    constexpr uint32 RECORD = 89832;
    SpellInfo const* const strike = tank->HasSpell(RECORD_STRIKE) ? sSpellMgr->GetSpellInfo(RECORD_STRIKE, DIFFICULTY_NONE) : nullptr;
    SpellInfo const* const heal = strike ? sSpellMgr->GetSpellInfo(RECORD_HEAL, DIFFICULTY_NONE) : nullptr;
    AuraEffect* const taken = heal ? tank->GetAuraEffect(RECORD, EFFECT_0, tank->GetGUID()) : nullptr;
    if (!taken || !tank->GetSpellHistory()->IsReady(strike) || !CanPay(tank, strike))
        return 0.0f;
    // With its victim out of reach it strikes one of those that follow it.
    auto const inReach = [&](Unit const* unit) { return unit && unit->IsAlive() && tank->IsWithinMeleeRange(unit); };
    if (!inReach(tank->GetVictim()) && std::ranges::none_of(tank->getAttackers(), inReach))
        return 0.0f;
    double const maxHealth = double(std::max<uint64>(1, tank->GetMaxHealth()));
    double const fromRecord = double(taken->CalculateAmount(tank)) * double(strike->GetEffect(EFFECT_1).CalcValue(tank)) / 100.0;
    double const least = maxHealth * double(strike->GetEffect(EFFECT_2).CalcValue(tank)) / 100.0;
    return float(double(tank->SpellHealingBonusTaken(tank, heal, int32(std::max(fromRecord, least)), HEAL)) * 100.0 / maxHealth);
}

void BotTankTools::BuildTauntNames()
{
    TauntNames();
}

BotTankTools::OwnShield BotTankTools::LiveShield(Unit const* tank)
{
    OwnShield shield;
    if (!tank || DefersDamage(tank))
        return shield;
    float const perHealth = 100.0f / float(std::max<uint64>(1, tank->GetMaxHealth()));
    for (AuraEffect const* const absorb : tank->GetAuraEffectsByType(SPELL_AURA_SCHOOL_ABSORB))
    {
        // A passive's absorb is a script's hook, not a shield with an amount left.
        if (absorb->GetCasterGUID() != tank->GetGUID() || absorb->GetSpellInfo()->IsPassive() || absorb->GetAmount() <= 0
            || !(absorb->GetMiscValue() & SPELL_SCHOOL_MASK_NORMAL))
            continue;
        float const pct = float(absorb->GetAmount()) * perHealth;
        if (absorb->GetMiscValue() == SPELL_SCHOOL_MASK_NORMAL)
            shield.PhysicalPct += pct;
        else
            shield.AnyPct += pct;
    }
    return shield;
}

BotTankTools::ScriptedLine BotTankTools::LineOf(Unit const* caster, uint32 ability)
{
    for (LineRow const& row : SCRIPTED_LINES)
        if (row.Ability == ability && caster->HasAura(row.Line.Talent))
            return row.Line;
    return {};
}

BotTankTools::ScriptedBand BotTankTools::BandOf(uint32 ability)
{
    for (BandRow const& row : SCRIPTED_BANDS)
        if (row.Ability == ability)
            return row.Band;
    return {};
}
