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

/*
 * Omnium Folio runes (the Core Rune and the runes of the tiers below it).
 *
 * Every amount is the description variable chain of the client data
 * (SpellDescriptionVariables 971):
 *   basePoints  = Folio power aura 1288183 effect 0 / 100
 *   statsvalue  = Folio power aura 1288183 effect 2 / 100
 *   Core Rune damage  = basePoints * (damage spell effect 1)   (2931)
 *   Core Rune healing = basePoints * (heal spell effect 1)     (6153)
 *   Lingering         = basePoints * the Core Rune's damage / 1287665 effect 1 healing over 1287663 / 1287665's 8 s
 *   Self-Mending      = basePoints * 1287908 effect 1          (6153)
 *   Void-Tainted Shell= basePoints * 1287955 effect 1 absorb / effect 3 damage over 10 s
 *   stat runes        = statsvalue * buff effect 1             (170; 250 for Lynxlike Reflexes), 50 percent more with Empowerment
 *   Critical Mass     = basePoints * 1325140 / 1325431 / 1325540 effect 1 per blast, three of them, split among the units struck
 * The caster's versatility from auras (Mark of the Wild, a party boon) raises damage and healing, versatility rating does not.
 * The client data and logs of its version agree; logs of the versions before Critical Mass show a third of every basePoints amount.
 * 1288183's effects scale by RandPropPoints (scaling classes -9, -8, -7, -1) at the Folio item level.
 */

#include "ScriptMgr.h"
#include "Group.h"
#include "Log.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "SpellAuraEffects.h"
#include "Spell.h"
#include "SpellAuras.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "SpellScript.h"
#include "Unit.h"
#include <cmath>

namespace OmniumFolio
{
enum Spells : uint32
{
    SPELL_RUNE_UNLEASHED_FIRE        = 1279599,
    SPELL_RUNE_VOID_TOUCHED_ORBS     = 1279596,
    SPELL_VOID_TOUCHED_ORBS_STACK    = 1287425,
    SPELL_FOLIO_POWER                = 1288183,
    SPELL_UNLEASHED_FIRE_DAMAGE      = 1286970,
    SPELL_UNLEASHED_FIRE_HEAL        = 1263002,
    SPELL_VOID_ORB_DAMAGE            = 1286716,
    SPELL_VOID_ORB_HEAL              = 1286721,
    SPELL_RUNE_SELF_MENDING          = 1279603,
    SPELL_SELF_MENDING_HEAL          = 1287908,
    SPELL_RUNE_VOID_TAINTED_SHELL    = 1279604,
    SPELL_VOID_TAINTED_SHELL         = 1287955,
    SPELL_RUNE_LINGERING             = 1287555,
    SPELL_LINGERING_DAMAGE           = 1287663,
    SPELL_LINGERING_HEAL             = 1287665,
    SPELL_RUNE_CRITICAL_POWER        = 1279609,
    SPELL_CRITICAL_POWER             = 1287772,
    SPELL_RUNE_BURNING_HASTE         = 1279610,
    SPELL_BURNING_HASTE              = 1287774,
    SPELL_RUNE_MASTERFUL_CUNNING     = 1279612,
    SPELL_MASTERFUL_CUNNING          = 1287771,
    SPELL_RUNE_VERSATILE_WARRIOR     = 1279613,
    SPELL_VERSATILE_WARRIOR          = 1287770,
    SPELL_RUNE_LYNXLIKE_REFLEXES     = 1279605,
    SPELL_LYNXLIKE_REFLEXES          = 1287978,
    SPELL_RUNE_OVERLOAD              = 1279614,
    SPELL_RUNE_RESIDUAL_ENERGY       = 1279615,
    SPELL_RUNE_ECHOES                = 1279616,
    SPELL_ECHOES_CURSE               = 1289063,
    SPELL_ECHOES_DAMAGE              = 1303048,
    SPELL_ECHOES_HEAL                = 1303071,
    SPELL_RUNE_EMPOWERMENT           = 1324888,
    SPELL_RUNE_CRITICAL_MASS         = 1324904,
    SPELL_CRITICAL_MASS_FIRE         = 1325140,
    SPELL_CRITICAL_MASS_VOID         = 1325431,
    SPELL_CRITICAL_MASS_HEAL         = 1325540,
};

// The item level the Folio power aura scales at. The client data gives the scaling (RandPropPoints
// DamageSecondary * 0.7717 for basePoints) but not the item level; 289 is fitted to logged dungeon hits, where an
// unmodified Core Rune hit is 8236 (2931 * 2.81), and is SimulationCraft's value.
constexpr int32 FOLIO_ITEM_LEVEL = 289;

// The item level the stat runes' share of the power (effect 2) scales at, fitted to logged character sheets: one application gives
// 93 to 94 rating (0.55 * 170); RandPropPoints gives 0.55 at 306 and 307 only.
constexpr int32 FOLIO_RATING_ITEM_LEVEL = 306;

// The Core Rune and the Lingering spells search their targets within this radius (1286970 radius index 11).
constexpr float RUNE_RADIUS = 45.0f;

// Critical Mass, from logged volleys: the void rune calls down three orbs this far apart, the fire rune sends the three as one blast. Each unit
// struck beyond the first raises the whole by a share, up to the sixth unit, before it is split evenly.
constexpr int32 CRITICAL_MASS_BLASTS = 3;
constexpr Milliseconds CRITICAL_MASS_INTERVAL = 1400ms;
constexpr float CRITICAL_MASS_SHARE_PER_UNIT = 0.3f;
constexpr std::size_t CRITICAL_MASS_MAX_UNITS = 6;

double FolioValue(Unit const* unit, SpellEffIndex effIndex)
{
    if (AuraEffect const* power = unit->GetAuraEffect(SPELL_FOLIO_POWER, effIndex))
        return double(power->GetAmount()) / 100.0;
    return 0.0;
}

double SpellPoints(uint32 spellId, SpellEffIndex effIndex)
{
    return sSpellMgr->AssertSpellInfo(spellId, DIFFICULTY_NONE)->GetEffect(effIndex).CalcValue();
}

bool HasCoreRune(Unit const* unit)
{
    return unit->HasAura(SPELL_RUNE_UNLEASHED_FIRE) || unit->HasAura(SPELL_RUNE_VOID_TOUCHED_ORBS);
}

// The factor of the caster's versatility from rating alone. The runes' amounts are divided by it: logged hits are the described
// amount times (1 + all versatility) / (1 + versatility from rating).
double RatingVersatilityFactor(Unit const* caster, CombatRating rating)
{
    Player const* player = caster->ToPlayer();
    return player ? 1.0 + player->GetRatingBonusValue(rating) / 100.0 : 1.0;
}

// The versatility a spell that ignores the caster's modifiers still takes: the auras' share.
double AuraVersatilityFactor(Unit const* caster, CombatRating rating)
{
    double const fromRating = RatingVersatilityFactor(caster, rating);
    return (fromRating + caster->GetTotalAuraModifier(SPELL_AURA_MOD_VERSATILITY) / 100.0) / fromRating;
}

// One Core Rune hit: basePoints times the spell's effect 1, doubled by Overload.
int32 CoreRuneAmount(Unit const* caster, uint32 spellId)
{
    double amount = FolioValue(caster, EFFECT_0) * SpellPoints(spellId, EFFECT_1);
    if (AuraEffect const* overload = caster->GetAuraEffect(SPELL_RUNE_OVERLOAD, EFFECT_0))
        amount *= 1.0 + overload->GetAmount() / 100.0;
    bool const heal = spellId == SPELL_UNLEASHED_FIRE_HEAL || spellId == SPELL_VOID_ORB_HEAL;
    return int32(std::lround(amount / RatingVersatilityFactor(caster, heal ? CR_VERSATILITY_HEALING_DONE : CR_VERSATILITY_DAMAGE_DONE)));
}

bool IsRuneSpell(SpellInfo const* spellInfo)
{
    if (!spellInfo)
        return false;
    switch (spellInfo->Id)
    {
        case SPELL_UNLEASHED_FIRE_DAMAGE:
        case SPELL_UNLEASHED_FIRE_HEAL:
        case SPELL_VOID_ORB_DAMAGE:
        case SPELL_VOID_ORB_HEAL:
        case SPELL_SELF_MENDING_HEAL:
        case SPELL_VOID_TAINTED_SHELL:
        case SPELL_LINGERING_DAMAGE:
        case SPELL_LINGERING_HEAL:
        case SPELL_ECHOES_CURSE:
        case SPELL_ECHOES_DAMAGE:
        case SPELL_ECHOES_HEAL:
        case SPELL_CRITICAL_MASS_FIRE:
        case SPELL_CRITICAL_MASS_VOID:
        case SPELL_CRITICAL_MASS_HEAL:
            return true;
        default:
            return false;
    }
}

// The ally a healing Core Rune hits: the most injured living member of the caster's first raid subgroup (all
// members of a party, the caster alone without a group) within the rune radius, in the order the members joined the group; a tie keeps
// the first member. The caster when no member qualifies.
Unit* MostInjuredAlly(Unit* caster)
{
    Unit* best = nullptr;
    auto consider = [&](Unit* member)
    {
        if (!member || !member->IsAlive() || !member->IsInMap(caster) || !caster->IsWithinDistInMap(member, RUNE_RADIUS)
            || !caster->IsValidAssistTarget(member))
            return;
        if (!best || member->GetHealthPct() < best->GetHealthPct())
            best = member;
    };

    Player* player = caster->ToPlayer();
    Group* group = player ? player->GetGroup() : nullptr;
    if (!group)
        consider(caster);
    else
        for (Group::MemberSlot const& slot : group->GetMemberSlots())
            if (!group->isRaidGroup() || slot.group == 0)
                consider(ObjectAccessor::FindConnectedPlayer(slot.guid));
    return best ? best : caster;
}

// The enemy a damaging Core Rune hits: the target of the triggering spell, none for one that area damage does not reach. With Lingering the caster's own target, once it fights,
// is preferred over a triggering target that already carries the caster's Lingering, and no other enemy is searched:
// in the Nek'zali raid finder reference kill the rune and its Lingering land on the players' targets (Nek'zali 192
// and 201 times, Echo of Jawae 103 and 105) and almost never on the Restless Amani the raid fights beside them (4 and 3).
Unit* RuneEnemy(Unit* caster, Unit* hit)
{
    if (hit && (!hit->IsAlive() || !caster->IsValidAttackTarget(hit) || hit->GetSpellOtherImmunityMask().HasFlag(SpellOtherImmunity::AoETarget)))
        hit = nullptr;
    if (hit && caster->HasAura(SPELL_RUNE_LINGERING) && hit->HasAura(SPELL_LINGERING_DAMAGE, caster->GetGUID()))
        if (Unit* victim = caster->GetVictim())
            if (victim != hit && victim->IsAlive() && victim->IsInCombat() && caster->IsValidAttackTarget(victim) && caster->IsWithinDistInMap(victim, RUNE_RADIUS)
                && !victim->HasAura(SPELL_LINGERING_DAMAGE, caster->GetGUID())
                && !victim->GetSpellOtherImmunityMask().HasFlag(SpellOtherImmunity::AoETarget))
                return victim;
    return hit;
}

// The enemy the triggering spell acts on. A spell on the caster itself (a movement ability, a stance, a self buff) has none and
// sends no damaging rune: the caster's victim may stand far away and not be in the fight yet. Nor does a spell that deals the enemy no
// damage, at once or over time (an interrupt, a grip, a taunt).
Unit* StruckEnemy(Unit* caster, ProcEventInfo const& eventInfo)
{
    DamageInfo const* const damageInfo = eventInfo.GetDamageInfo();
    SpellInfo const* const spellInfo = eventInfo.GetSpellInfo();
    if ((!damageInfo || !damageInfo->GetOriginalDamage()) && !(spellInfo && spellInfo->HasAura(SPELL_AURA_PERIODIC_DAMAGE)))
        return nullptr;
    Unit* hostile = eventInfo.GetActionTarget();
    return hostile && caster->IsValidAttackTarget(hostile) ? hostile : nullptr;
}

// A stat rune's buff on the caster, its rating the Folio's stat share times the buff's effect 1. Empowerment raises the four core stats' runes.
void CastStatBuff(Unit* caster, uint32 buff)
{
    double amount = FolioValue(caster, EFFECT_2) * SpellPoints(buff, EFFECT_1);
    if (AuraEffect const* empowerment = caster->GetAuraEffect(SPELL_RUNE_EMPOWERMENT, EFFECT_0); empowerment && buff != SPELL_LYNXLIKE_REFLEXES)
        amount *= 1.0 + empowerment->GetAmount() / 100.0;
    int32 const rating = int32(std::lround(amount));
    TC_LOG_DEBUG("spells.item", "Omnium Folio {}: caster {} rating {}", buff, caster->GetName(), rating);
    caster->CastSpell(caster, buff, CastSpellExtraArgs(TRIGGERED_FULL_MASK).AddSpellMod(SPELLVALUE_BASE_POINT0, std::max(rating, 1)));
}

// The stat rune buffs a Core Rune activation casts on the caster.
void CastStatRunes(Unit* caster)
{
    static constexpr std::pair<uint32, uint32> StatRunes[] =
    {
        { SPELL_RUNE_CRITICAL_POWER,    SPELL_CRITICAL_POWER },
        { SPELL_RUNE_BURNING_HASTE,     SPELL_BURNING_HASTE },
        { SPELL_RUNE_MASTERFUL_CUNNING, SPELL_MASTERFUL_CUNNING },
        { SPELL_RUNE_VERSATILE_WARRIOR, SPELL_VERSATILE_WARRIOR },
    };

    for (auto const& [rune, buff] : StatRunes)
    {
        if (caster->HasAura(rune))
            CastStatBuff(caster, buff);
    }
}

// What one Core Rune activation adds beside its own hit: the stat rune buff (unless statBuff is false),
// Self-Mending and Lingering.
void Activate(Unit* caster, Unit* target, bool heal, bool statBuff = true)
{
    if (statBuff)
        CastStatRunes(caster);

    double const basePoints = FolioValue(caster, EFFECT_0);
    if (caster->HasAura(SPELL_RUNE_SELF_MENDING) && caster->HealthBelowPct(75))
        caster->CastSpell(caster, SPELL_SELF_MENDING_HEAL, CastSpellExtraArgs(TRIGGERED_FULL_MASK)
            .AddSpellMod(SPELLVALUE_BASE_POINT0, int32(std::lround(basePoints * SpellPoints(SPELL_SELF_MENDING_HEAL, EFFECT_1)
                / RatingVersatilityFactor(caster, CR_VERSATILITY_HEALING_DONE)))));

    if (target && caster->HasAura(SPELL_RUNE_LINGERING))
    {
        uint32 const spellId = heal ? SPELL_LINGERING_HEAL : SPELL_LINGERING_DAMAGE;
        SpellInfo const* spellInfo = sSpellMgr->AssertSpellInfo(spellId, DIFFICULTY_NONE);
        // 1287555's description: the Core Rune's damage or 1287665's healing per basePoints, over the aura's duration.
        double total = basePoints * SpellPoints(heal ? SPELL_LINGERING_HEAL : SPELL_UNLEASHED_FIRE_DAMAGE, EFFECT_1);
        if (AuraEffect const* residual = caster->GetAuraEffect(SPELL_RUNE_RESIDUAL_ENERGY, EFFECT_0))
            total *= 1.0 + residual->GetAmount() / 100.0;
        total *= AuraVersatilityFactor(caster, heal ? CR_VERSATILITY_HEALING_DONE : CR_VERSATILITY_DAMAGE_DONE);
        uint32 const ticks = std::max<uint32>(1, spellInfo->GetEffect(EFFECT_0).GetPeriodicTickCount());
        caster->CastSpell(target, spellId, CastSpellExtraArgs(TRIGGERED_FULL_MASK)
            .AddSpellMod(SPELLVALUE_BASE_POINT0, std::max(1, int32(std::lround(total / ticks)))));
    }
}

// The rune's chosen target travels as the cast's custom argument: the Unleashed Fire spells search an area from the
// caster (no explicit unit target), and the cast drops the unit it is given before the search.
void CastCoreRune(Unit* caster, Unit* target, uint32 spellId)
{
    caster->CastSpell(target, spellId, CastSpellExtraArgs(TRIGGERED_FULL_MASK)
        .AddSpellMod(SPELLVALUE_BASE_POINT0, std::max(1, CoreRuneAmount(caster, spellId)))
        .SetCustomArg(target->GetGUID()));
}

// Adds an Echoes share of a Core Rune or Lingering amount to the curse on the target. Only a Core Rune hit applies
// a new curse; a Lingering tick adds to a running one.
void Echo(Unit* caster, Unit* target, int32 amount, bool startsCurse)
{
    AuraEffect const* echoes = caster->GetAuraEffect(SPELL_RUNE_ECHOES, EFFECT_0);
    if (!echoes || !target || amount <= 0 || !target->IsAlive())
        return;

    int32 const share = int32(std::lround(amount * echoes->GetAmount() / 100.0));
    if (share <= 0)
        return;

    Aura* curse = target->GetAura(SPELL_ECHOES_CURSE, caster->GetGUID());
    if (!curse && !startsCurse)
        return;
    if (!curse)
    {
        caster->CastSpell(target, SPELL_ECHOES_CURSE, CastSpellExtraArgs(TRIGGERED_FULL_MASK).AddSpellMod(SPELLVALUE_BASE_POINT0, 0));
        curse = target->GetAura(SPELL_ECHOES_CURSE, caster->GetGUID());
    }
    if (curse)
        if (AuraEffect* stored = curse->GetEffect(EFFECT_0))
            stored->ChangeAmount(stored->GetAmount() + share, false, true);
}

// A Critical Mass blast round \a target worth \a blasts of the spell's effect 1; the split is the hit script's.
void CastCriticalMass(Unit* caster, Unit* target, uint32 spellId, int32 blasts)
{
    CombatRating const rating = spellId == SPELL_CRITICAL_MASS_HEAL ? CR_VERSATILITY_HEALING_DONE : CR_VERSATILITY_DAMAGE_DONE;
    double const amount = blasts * FolioValue(caster, EFFECT_0) * SpellPoints(spellId, EFFECT_1) / RatingVersatilityFactor(caster, rating);
    if (amount >= 1.0)
        caster->CastSpell(target, spellId, CastSpellExtraArgs(TRIGGERED_FULL_MASK).AddSpellMod(SPELLVALUE_BASE_POINT0, int32(std::lround(amount))));
}
}

using namespace OmniumFolio;

// 1288183 - [DNT] Generic Spell (the Folio power, linked by the Core Rune)
class spell_omnium_folio_power : public AuraScript
{
    void CalcAmount(AuraEffect const* aurEff, SpellEffectValue& amount, bool& canBeRecalculated) const
    {
        canBeRecalculated = false;
        int32 const itemLevel = aurEff->GetEffIndex() == EFFECT_2 ? FOLIO_RATING_ITEM_LEVEL : FOLIO_ITEM_LEVEL;
        amount = std::round(aurEff->GetSpellEffectInfo().CalcBaseValue(GetCaster(), nullptr, 0, itemLevel));
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_omnium_folio_power::CalcAmount, EFFECT_ALL, SPELL_AURA_DUMMY);
    }
};

// 1279599 - Rune of Unleashed Fire
class spell_omnium_folio_unleashed_fire : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_UNLEASHED_FIRE_DAMAGE, SPELL_UNLEASHED_FIRE_HEAL, SPELL_FOLIO_POWER });
    }

    bool CheckProc(ProcEventInfo& eventInfo)
    {
        return !IsRuneSpell(eventInfo.GetSpellInfo()) && GetTarget()->IsInCombat()
            && (eventInfo.GetHealInfo() || StruckEnemy(GetTarget(), eventInfo));
    }

    void HandleProc(AuraEffect* /*aurEff*/, ProcEventInfo& eventInfo)
    {
        PreventDefaultAction();
        Unit* caster = GetTarget();
        // A healing spell heals the most injured ally; any other spell sends the fire at the enemy it acts on.
        if (eventInfo.GetHealInfo())
        {
            if (Unit* ally = MostInjuredAlly(caster))
            {
                CastCoreRune(caster, ally, SPELL_UNLEASHED_FIRE_HEAL);
                Activate(caster, ally, true);
            }
            return;
        }

        if (Unit* enemy = RuneEnemy(caster, StruckEnemy(caster, eventInfo)))
        {
            CastCoreRune(caster, enemy, SPELL_UNLEASHED_FIRE_DAMAGE);
            Activate(caster, enemy, false);
        }
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_omnium_folio_unleashed_fire::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_omnium_folio_unleashed_fire::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 1287425 - Void-Touched Orbs (the stored orbs of Rune of Void-Touched Orbs)
class spell_omnium_folio_void_touched_orbs : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_VOID_ORB_DAMAGE, SPELL_VOID_ORB_HEAL, SPELL_FOLIO_POWER });
    }

    bool CheckProc(ProcEventInfo& eventInfo)
    {
        return !IsRuneSpell(eventInfo.GetSpellInfo()) && (eventInfo.GetHealInfo() || StruckEnemy(GetTarget(), eventInfo));
    }

    void HandleProc(AuraEffect* /*aurEff*/, ProcEventInfo& eventInfo)
    {
        PreventDefaultAction();
        Unit* caster = GetTarget();
        bool const heal = eventInfo.GetHealInfo() != nullptr;
        Unit* target = heal ? MostInjuredAlly(caster) : RuneEnemy(caster, StruckEnemy(caster, eventInfo));
        if (!target)
            return;

        // One release: each orb hits and adds Self-Mending and Lingering; the stat rune buff is cast once.
        uint8 const orbs = GetStackAmount();
        for (uint8 i = 0; i < orbs; ++i)
        {
            CastCoreRune(caster, target, heal ? SPELL_VOID_ORB_HEAL : SPELL_VOID_ORB_DAMAGE);
            Activate(caster, target, heal, false);
        }
        CastStatRunes(caster);
        Remove();
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_omnium_folio_void_touched_orbs::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_omnium_folio_void_touched_orbs::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 1286970 / 1263002 - Rune of Unleashed Fire (damage, heal), 1286716 / 1286721 - Rune of Void-Touched Orbs (damage, heal)
class spell_omnium_folio_core_rune_hit : public SpellScript
{
    // The Unleashed Fire spells search an area for one target: the rune picked it (the cast's custom argument), so
    // the search keeps that unit alone, and an area search with no picked unit hits nothing. A random enemy of the
    // 45 yd area would open combat on any creature in it, a boss the raid has not pulled included.
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        Unit* picked = nullptr;
        if (ObjectGuid const* guid = std::any_cast<ObjectGuid>(&GetSpell()->m_customArg))
            picked = ObjectAccessor::GetUnit(*GetCaster(), *guid);
        if (!picked)
            picked = GetExplTargetUnit();

        targets.clear();
        if (picked)
            targets.push_back(picked);
    }

    // The orb spells' Lingering trigger: Activate applies Lingering with its amount, only for a Lingering rune.
    void PreventLingeringTrigger(SpellEffIndex effIndex)
    {
        PreventHitDefaultEffect(effIndex);
    }

    void HandleAfterHit()
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        if (!caster || !target)
            return;
        Echo(caster, target, GetHitDamage() > 0 ? GetHitDamage() : GetHitHeal(), true);
    }

    void Register() override
    {
        if (m_scriptSpellId == SPELL_UNLEASHED_FIRE_DAMAGE)
            OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_omnium_folio_core_rune_hit::FilterTargets, EFFECT_ALL, TARGET_UNIT_SRC_AREA_ENEMY);
        if (m_scriptSpellId == SPELL_UNLEASHED_FIRE_HEAL)
            OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_omnium_folio_core_rune_hit::FilterTargets, EFFECT_ALL, TARGET_UNIT_SRC_AREA_ALLY);
        if (m_scriptSpellId == SPELL_VOID_ORB_DAMAGE || m_scriptSpellId == SPELL_VOID_ORB_HEAL)
        {
            OnEffectLaunchTarget += SpellEffectFn(spell_omnium_folio_core_rune_hit::PreventLingeringTrigger, EFFECT_2, SPELL_EFFECT_TRIGGER_SPELL);
            OnEffectHitTarget += SpellEffectFn(spell_omnium_folio_core_rune_hit::PreventLingeringTrigger, EFFECT_2, SPELL_EFFECT_TRIGGER_SPELL);
        }
        AfterHit += SpellHitFn(spell_omnium_folio_core_rune_hit::HandleAfterHit);
    }
};

// 1287663 / 1287665 - Rune of Lingering (damage, heal over time): Echoes keeps its share of each tick.
class spell_omnium_folio_lingering : public AuraScript
{
    void HandlePeriodic(AuraEffect const* aurEff)
    {
        if (Unit* caster = GetCaster())
            Echo(caster, GetTarget(), aurEff->GetAmount(), false);
    }

    void Register() override
    {
        if (m_scriptSpellId == SPELL_LINGERING_DAMAGE)
            OnEffectPeriodic += AuraEffectPeriodicFn(spell_omnium_folio_lingering::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DAMAGE);
        else
            OnEffectPeriodic += AuraEffectPeriodicFn(spell_omnium_folio_lingering::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_HEAL);
    }
};

// 1289063 - Rune of Echoes (curse): deals what it stored when it expires.
class spell_omnium_folio_echoes_curse : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_ECHOES_DAMAGE, SPELL_ECHOES_HEAL });
    }

    void HandleRemove(AuraEffect const* aurEff, AuraEffectHandleModes /*mode*/)
    {
        if (GetTargetApplication()->GetRemoveMode() != AURA_REMOVE_BY_EXPIRE)
            return;
        Unit* caster = GetCaster();
        Unit* target = GetTarget();
        int32 const stored = aurEff->GetAmount();
        if (!caster || stored <= 0 || !target->IsAlive())
            return;

        // The release is its own spell: 1303048 on an enemy, 1303071 on an ally.
        bool const hostile = caster->IsValidAttackTarget(target);
        SpellInfo const* curse = sSpellMgr->AssertSpellInfo(hostile ? SPELL_ECHOES_DAMAGE : SPELL_ECHOES_HEAL, DIFFICULTY_NONE);
        if (hostile)
        {
            SpellNonMeleeDamage log(caster, target, curse, SpellCastVisual{ curse->GetSpellVisual(caster), 0 }, curse->GetSchoolMask(), GetAura()->GetCastId());
            log.damage = uint32(stored);
            Unit::DealDamageMods(caster, target, log.damage, &log.absorb);
            caster->SendSpellNonMeleeDamageLog(&log);
            caster->DealSpellDamage(&log, false);
        }
        else
        {
            HealInfo heal(caster, target, uint32(stored), curse, curse->GetSchoolMask());
            Unit::DealHeal(heal);
            caster->SendHealSpellLog(heal);
        }
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_omnium_folio_echoes_curse::HandleRemove, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 1279605 - Rune of Lynxlike Reflexes: damage taken grants Speed.
class spell_omnium_folio_lynxlike_reflexes : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_LYNXLIKE_REFLEXES, EFFECT_1 } });
    }

    void HandleProc(AuraEffect* /*aurEff*/, ProcEventInfo& /*eventInfo*/)
    {
        PreventDefaultAction();
        CastStatBuff(GetTarget(), SPELL_LYNXLIKE_REFLEXES);
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_omnium_folio_lynxlike_reflexes::HandleProc, EFFECT_0, SPELL_AURA_PROC_TRIGGER_SPELL);
    }
};

// 1279604 - Rune of Void-Tainted Shell
class spell_omnium_folio_void_tainted_shell : public AuraScript
{
    bool CheckProc(AuraEffect const* aurEff, ProcEventInfo& eventInfo)
    {
        DamageInfo* damageInfo = eventInfo.GetDamageInfo();
        if (!damageInfo || IsRuneSpell(eventInfo.GetSpellInfo()))
            return false;
        uint32 const hit = damageInfo->GetDamage() + damageInfo->GetAbsorb();
        return hit > GetTarget()->CountPctFromMaxHealth(aurEff->GetAmount());
    }

    void HandleProc(AuraEffect* /*aurEff*/, ProcEventInfo& /*eventInfo*/)
    {
        PreventDefaultAction();
        Unit* target = GetTarget();
        double const basePoints = FolioValue(target, EFFECT_0);
        if (basePoints <= 0.0)
            return;

        SpellInfo const* shell = sSpellMgr->AssertSpellInfo(SPELL_VOID_TAINTED_SHELL, DIFFICULTY_NONE);
        uint32 const ticks = std::max<uint32>(1, shell->GetEffect(EFFECT_2).GetPeriodicTickCount());
        int32 const absorb = int32(std::lround(basePoints * SpellPoints(SPELL_VOID_TAINTED_SHELL, EFFECT_1)));
        int32 const tick = int32(std::lround(basePoints * SpellPoints(SPELL_VOID_TAINTED_SHELL, EFFECT_3) / ticks));
        target->CastSpell(target, SPELL_VOID_TAINTED_SHELL, CastSpellExtraArgs(TRIGGERED_FULL_MASK)
            .AddSpellMod(SPELLVALUE_BASE_POINT0, absorb)
            .AddSpellMod(SPELLVALUE_BASE_POINT2, tick));
    }

    void Register() override
    {
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_omnium_folio_void_tainted_shell::CheckProc, EFFECT_0, SPELL_AURA_DUMMY);
        OnEffectProc += AuraEffectProcFn(spell_omnium_folio_void_tainted_shell::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 1287955 - Rune of Void-Tainted Shell (shield and damage over time): the damage over time runs its full duration
// after the shield is spent, so the shield's remaining amount is kept here and the aura is not removed when it is.
class spell_omnium_folio_void_tainted_shell_buff : public AuraScript
{
    // The shield is the described amount with the versatility of auras: versatility rating and the wearer's mastery
    // (a Restoration shaman's Deep Healing) do not raise it.
    void CalcAmount(AuraEffect const* aurEff, SpellEffectValue& amount, bool& canBeRecalculated)
    {
        canBeRecalculated = false;
        Unit const* const wearer = GetUnitOwner();
        double const shield = double(aurEff->GetBaseAmount()) * AuraVersatilityFactor(wearer, CR_VERSATILITY_HEALING_DONE);
        _remaining = uint32(std::max(wearer->SpellAbsorbBonusTaken(GetCaster(), GetSpellInfo(), int32(std::lround(shield))), 0));
        amount = -1;
    }

    void Absorb(AuraEffect* /*aurEff*/, DamageInfo& dmgInfo, uint32& absorbAmount)
    {
        absorbAmount = std::min(_remaining, dmgInfo.GetDamage());
        _remaining -= absorbAmount;
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_omnium_folio_void_tainted_shell_buff::CalcAmount, EFFECT_0, SPELL_AURA_SCHOOL_ABSORB);
        OnEffectAbsorb += AuraEffectAbsorbFn(spell_omnium_folio_void_tainted_shell_buff::Absorb, EFFECT_0);
    }

    uint32 _remaining = 0;
};

// 1324904 - Rune of Critical Mass: the Core Rune's hits, at the aura's procs per minute, blast the area round their target.
class spell_omnium_folio_critical_mass : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_CRITICAL_MASS_FIRE, EFFECT_1 }, { SPELL_CRITICAL_MASS_VOID, EFFECT_1 }, { SPELL_CRITICAL_MASS_HEAL, EFFECT_1 } });
    }

    static bool IsHeal(uint32 spellId)
    {
        return spellId == SPELL_UNLEASHED_FIRE_HEAL || spellId == SPELL_VOID_ORB_HEAL;
    }

    bool CheckProc(ProcEventInfo& eventInfo)
    {
        SpellInfo const* const spellInfo = eventInfo.GetSpellInfo();
        return spellInfo && eventInfo.GetActionTarget() && eventInfo.GetActionTarget()->IsAlive()
            && (IsHeal(spellInfo->Id) || spellInfo->Id == SPELL_UNLEASHED_FIRE_DAMAGE || spellInfo->Id == SPELL_VOID_ORB_DAMAGE);
    }

    void HandleProc(AuraEffect* /*aurEff*/, ProcEventInfo& eventInfo)
    {
        PreventDefaultAction();
        Unit* const caster = GetTarget();
        Unit* const target = eventInfo.GetActionTarget();
        if (IsHeal(eventInfo.GetSpellInfo()->Id))
        {
            CastCriticalMass(caster, target, SPELL_CRITICAL_MASS_HEAL, CRITICAL_MASS_BLASTS);
            return;
        }
        if (eventInfo.GetSpellInfo()->Id == SPELL_UNLEASHED_FIRE_DAMAGE)
        {
            CastCriticalMass(caster, target, SPELL_CRITICAL_MASS_FIRE, CRITICAL_MASS_BLASTS);
            return;
        }
        CastCriticalMass(caster, target, SPELL_CRITICAL_MASS_VOID, 1);
        for (int32 blast = 1; blast < CRITICAL_MASS_BLASTS; ++blast)
            caster->m_Events.AddEventAtOffset([caster, struck = target->GetGUID()]()
            {
                // The later orbs fall on the caster's own target once the struck enemy is dead.
                Unit* enemy = ObjectAccessor::GetUnit(*caster, struck);
                if (!enemy || !enemy->IsAlive())
                    enemy = caster->GetVictim();
                if (caster->IsAlive() && enemy && enemy->IsAlive() && caster->IsValidAttackTarget(enemy) && caster->IsWithinDistInMap(enemy, RUNE_RADIUS))
                    CastCriticalMass(caster, enemy, SPELL_CRITICAL_MASS_VOID, 1);
            }, CRITICAL_MASS_INTERVAL * blast);
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_omnium_folio_critical_mass::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_omnium_folio_critical_mass::HandleProc, EFFECT_0, SPELL_AURA_PROC_TRIGGER_SPELL);
    }
};

// 1325140, 1325431 (damage), 1325540 (heal) - Rune of Critical Mass: the amount is split among the units struck.
class spell_omnium_folio_critical_mass_blast : public SpellScript
{
    // An enemy that nobody fights stays out of it: the rune draws no new creature.
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        if (m_scriptSpellId != SPELL_CRITICAL_MASS_HEAL)
            targets.remove_if([struck = GetExplTargetUnit()](WorldObject const* object)
            {
                Unit const* const unit = object->ToUnit();
                return !unit || (unit != struck && !unit->IsInCombat());
            });
        _units = std::max<std::size_t>(targets.size(), 1);
    }

    void Split(SpellEffectInfo const& /*spellEffectInfo*/, Unit const* /*victim*/, int32 const& /*amount*/, int32 const& /*flatMod*/, float& pctMod) const
    {
        pctMod *= (1.0f + CRITICAL_MASS_SHARE_PER_UNIT * float(std::min(_units, CRITICAL_MASS_MAX_UNITS) - 1)) / float(_units);
    }

    void Register() override
    {
        if (m_scriptSpellId == SPELL_CRITICAL_MASS_HEAL)
        {
            OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_omnium_folio_critical_mass_blast::FilterTargets, EFFECT_0, TARGET_UNIT_DEST_AREA_ALLY);
            CalcHealing += SpellCalcHealingFn(spell_omnium_folio_critical_mass_blast::Split);
        }
        else
        {
            OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_omnium_folio_critical_mass_blast::FilterTargets, EFFECT_0, TARGET_UNIT_DEST_AREA_ENEMY);
            CalcDamage += SpellCalcDamageFn(spell_omnium_folio_critical_mass_blast::Split);
        }
    }

    std::size_t _units = 1;
};

void AddSC_omnium_folio_spell_scripts()
{
    RegisterSpellScript(spell_omnium_folio_critical_mass);
    RegisterSpellScript(spell_omnium_folio_critical_mass_blast);
    RegisterSpellScript(spell_omnium_folio_power);
    RegisterSpellScript(spell_omnium_folio_unleashed_fire);
    RegisterSpellScript(spell_omnium_folio_void_touched_orbs);
    RegisterSpellScript(spell_omnium_folio_core_rune_hit);
    RegisterSpellScript(spell_omnium_folio_lingering);
    RegisterSpellScript(spell_omnium_folio_echoes_curse);
    RegisterSpellScript(spell_omnium_folio_lynxlike_reflexes);
    RegisterSpellScript(spell_omnium_folio_void_tainted_shell);
    RegisterSpellScript(spell_omnium_folio_void_tainted_shell_buff);
}
