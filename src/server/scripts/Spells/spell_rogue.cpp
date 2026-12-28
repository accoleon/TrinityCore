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
 * Scripts for spells with SPELLFAMILY_ROGUE and SPELLFAMILY_GENERIC spells used by rogue players.
 * Ordered alphabetically using scriptname.
 * Scriptnames of files in this file should be prefixed with "spell_rog_".
 */

#include "ScriptMgr.h"
#include "CellImpl.h"
#include "CombatManager.h"
#include "Containers.h"
#include "GameTime.h"
#include "GridNotifiersImpl.h"
#include "Log.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "Spell.h"
#include "SpellAuraEffects.h"
#include "SpellHistory.h"
#include "SpellMgr.h"
#include "SpellScript.h"
#include "SubtletyRules.h"

enum RogueSpells
{
    SPELL_ROGUE_ADRENALINE_RUSH                     = 13750,
    SPELL_ROGUE_AIRBORNE_IRRITANT                   = 200733,
    SPELL_ROGUE_AMPLIFYING_POISON                   = 381664,
    SPELL_ROGUE_AMPLIFYING_POISON_DEBUFF            = 383414,
    SPELL_ROGUE_ATROPHIC_POISON                     = 381637,
    SPELL_ROGUE_ATROPHIC_POISON_DEBUFF              = 392388,
    SPELL_ROGUE_BETWEEN_THE_EYES                    = 199804,
    SPELL_ROGUE_BLACKJACK_TALENT                    = 379005,
    SPELL_ROGUE_BLACKJACK                           = 394119,
    SPELL_ROGUE_BLADE_FLURRY                        = 13877,
    SPELL_ROGUE_BLADE_FLURRY_EXTRA_ATTACK           = 22482,
    SPELL_ROGUE_BLIND_AREA                          = 427773,
    SPELL_ROGUE_BROADSIDE                           = 193356,
    SPELL_ROGUE_BURIED_TREASURE                     = 199600,
    SPELL_ROGUE_CHEAT_DEATH_DUMMY                   = 31231,
    SPELL_ROGUE_CHEATED_DEATH                       = 45181,
    SPELL_ROGUE_CHEATING_DEATH                      = 45182,
    SPELL_ROGUE_CLOAKED_IN_SHADOWS_TALENT           = 382515,
    SPELL_ROGUE_CLOAKED_IN_SHADOWS_ABSORB           = 386165,
    SPELL_ROGUE_CRIPPLING_POISON                    = 3408,
    SPELL_ROGUE_CUT_TO_THE_CHASE                    = 51667,
    SPELL_ROGUE_CRIPPLING_POISON_DEBUFF             = 3409,
    SPELL_ROGUE_DEADLY_POISON                       = 2823,
    SPELL_ROGUE_DEADLY_POISON_DEBUFF                = 2818,
    SPELL_ROGUE_DEADLY_POISON_INSTANT_DAMAGE        = 113780,
    SPELL_ROGUE_GRAND_MELEE                         = 193358,
    SPELL_ROGUE_GRAPPLING_HOOK                      = 195457,
    SPELL_ROGUE_GRAPPLING_HOOK_PULL                 = 227180,
    SPELL_ROGUE_IMPROVED_GARROTE_AFTER_STEALTH      = 392401,
    SPELL_ROGUE_IMPROVED_GARROTE_STEALTH            = 392403,
    SPELL_ROGUE_IMPROVED_GARROTE_TALENT             = 381632,
    SPELL_ROGUE_IMPROVED_SHIV                       = 319032,
    SPELL_ROGUE_INSTANT_POISON                      = 315584,
    SPELL_ROGUE_INSTANT_POISON_DAMAGE               = 315585,
    SPELL_ROGUE_KILLING_SPREE                       = 51690,
    SPELL_ROGUE_KILLING_SPREE_TELEPORT              = 57840,
    SPELL_ROGUE_KILLING_SPREE_WEAPON_DMG            = 57841,
    SPELL_ROGUE_KILLING_SPREE_DMG_BUFF              = 61851,
    SPELL_ROGUE_LEECHING_POISON_TALENT              = 280716,
    SPELL_ROGUE_LEECHING_POISON_AURA                = 108211,
    SPELL_ROGUE_MARKED_FOR_DEATH                    = 137619,
    SPELL_ROGUE_MAIN_GAUCHE                         = 86392,
    SPELL_ROGUE_NIGHT_TERRORS                       = 277953,
    SPELL_ROGUE_NUMBING_POISON                      = 5761,
    SPELL_ROGUE_NUMBING_POISON_DEBUFF               = 5760,
    SPELL_ROGUE_PREMEDITATION_PASSIVE               = 343160,
    SPELL_ROGUE_PREMEDITATION_AURA                  = 343173,
    SPELL_ROGUE_PREMEDITATION_ENERGIZE              = 343170,
    SPELL_ROGUE_PREY_ON_THE_WEAK_TALENT             = 131511,
    SPELL_ROGUE_PREY_ON_THE_WEAK                    = 255909,
    SPELL_ROGUE_RUTHLESS_PRECISION                  = 193357,
    SPELL_ROGUE_SANCTUARY                           = 98877,
    SPELL_ROGUE_SKULL_AND_CROSSBONES                = 199603,
    SPELL_ROGUE_SHADOW_DANCE                        = 185313,
    SPELL_ROGUE_SHADOW_FOCUS                        = 108209,
    SPELL_ROGUE_SHADOW_FOCUS_EFFECT                 = 112942,
    SPELL_ROGUE_SHADOWS_GRASP                       = 206760,
    SPELL_ROGUE_SHIV_NATURE_DAMAGE                  = 319504,
    SPELL_ROGUE_SHOT_IN_THE_DARK_TALENT             = 257505,
    SPELL_ROGUE_SHOT_IN_THE_DARK_BUFF               = 257506,
    SPELL_ROGUE_SHURIKEN_STORM_DAMAGE               = 197835,
    SPELL_ROGUE_SHURIKEN_STORM_ENERGIZE             = 212743,
    SPELL_ROGUE_SLICE_AND_DICE                      = 315496,
    SPELL_ROGUE_SPRINT                              = 2983,
    SPELL_ROGUE_SOOTHING_DARKNESS_TALENT            = 393970,
    SPELL_ROGUE_SOOTHING_DARKNESS_HEAL              = 393971,
    SPELL_ROGUE_STEALTH                             = 1784,
    SPELL_ROGUE_STEALTH_STEALTH_AURA                = 158185,
    SPELL_ROGUE_STEALTH_SHAPESHIFT_AURA             = 158188,
    SPELL_ROGUE_SYMBOLS_OF_DEATH_CRIT_AURA          = 227151,
    SPELL_ROGUE_SYMBOLS_OF_DEATH_RANK2              = 328077,
    SPELL_ROGUE_TRUE_BEARING                        = 193359,
    SPELL_ROGUE_TURN_THE_TABLES_BUFF                = 198027,
    SPELL_ROGUE_VANISH                              = 1856,
    SPELL_ROGUE_VANISH_AURA                         = 11327,
    SPELL_ROGUE_TRICKS_OF_THE_TRADE                 = 57934,
    SPELL_ROGUE_TRICKS_OF_THE_TRADE_PROC            = 59628,
    SPELL_ROGUE_HONOR_AMONG_THIEVES_ENERGIZE        = 51699,
    SPELL_ROGUE_T5_2P_SET_BONUS                     = 37169,
    SPELL_ROGUE_VENOMOUS_WOUNDS                     = 79134,
    SPELL_ROGUE_WOUND_POISON                        = 8679,
    SPELL_ROGUE_WOUND_POISON_DEBUFF                 = 8680,
};

static constexpr std::array<std::pair<uint32 /*poisonAura*/, uint32 /*triggeredPoisonSpell*/>, 7> PoisonAuraToDebuff
{{
    { SPELL_ROGUE_WOUND_POISON,      SPELL_ROGUE_WOUND_POISON_DEBUFF      },
    { SPELL_ROGUE_DEADLY_POISON,     SPELL_ROGUE_DEADLY_POISON_DEBUFF     },
    { SPELL_ROGUE_AMPLIFYING_POISON, SPELL_ROGUE_AMPLIFYING_POISON_DEBUFF },
    { SPELL_ROGUE_CRIPPLING_POISON,  SPELL_ROGUE_CRIPPLING_POISON_DEBUFF  },
    { SPELL_ROGUE_NUMBING_POISON,    SPELL_ROGUE_NUMBING_POISON_DEBUFF    },
    { SPELL_ROGUE_INSTANT_POISON,    SPELL_ROGUE_INSTANT_POISON_DAMAGE    },
    { SPELL_ROGUE_ATROPHIC_POISON,   SPELL_ROGUE_ATROPHIC_POISON_DEBUFF   }
}};

/* Returns true if the spell is a finishing move.
 * A finishing move is a spell that cost combo points */
Optional<int32> GetFinishingMoveCPCost(Spell const* spell)
{
    if (!spell)
        return { };

    return spell->GetPowerTypeCostAmount(POWER_COMBO_POINTS);
}

/* Return true if the spell is a finishing move.
 * A finishing move is a spell that cost combo points */
bool IsFinishingMove(Spell const* spell)
{
    return GetFinishingMoveCPCost(spell).has_value();
}

// The combo points a finisher acts for: Effective counts the maximum of a free Dispatch, a supercharged combo point's bonus and
// Coup de Grace's own; WithoutFree leaves out the points a free finisher did not spend. The finishers that can differ from
// their cost store it on their spell in BeforeCast, before Restless Blades and Ruthlessness proc.
struct FinisherComboPoints
{
    int32 Effective = 0;
    int32 WithoutFree = 0;
};

static Optional<FinisherComboPoints> GetFinisherComboPoints(Spell const* spell)
{
    if (!spell)
        return { };
    if (FinisherComboPoints const* stored = std::any_cast<FinisherComboPoints>(&spell->m_customArg))
        return *stored;
    if (Optional<int32> cost = GetFinishingMoveCPCost(spell))
        return FinisherComboPoints{ .Effective = *cost, .WithoutFree = *cost };
    return { };
}

// One proc per finisher for Restless Blades and Ruthlessness: Between the Eyes 315341 also hits the rogue with its bonus aura, ahead
// of its shot, and only the hit on the enemy counts.
static bool IsFinisherProc(ProcEventInfo& eventInfo, Unit const* rogue)
{
    SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
    return spellInfo && GetFinisherComboPoints(eventInfo.GetProcSpell())
        && (spellInfo->Id != 315341 || eventInfo.GetActionTarget() != rogue);
}

static constexpr bool IsLethalPoison(uint32 spellId)
{
    switch (spellId)
    {
        case SPELL_ROGUE_DEADLY_POISON:
        case SPELL_ROGUE_WOUND_POISON:
        case SPELL_ROGUE_INSTANT_POISON:
        case SPELL_ROGUE_AMPLIFYING_POISON:
            return true;
        default:
            return false;
    }
}

// A dealt hit before its target's armor.
static float DamageBeforeArmor(Unit* rogue, Unit* victim, SpellInfo const* spellInfo, uint32 schoolMask, WeaponAttackType attackType, float dealt)
{
    if (!victim || !Unit::IsDamageReducedByArmor(SpellSchoolMask(schoolMask), spellInfo))
        return dealt;
    constexpr uint32 probe = 1000000;
    uint32 const reduced = Unit::CalcArmorReducedDamage(rogue, victim, probe, spellInfo, attackType);
    return reduced ? dealt * float(probe) / float(reduced) : dealt;
}

// Assassination's shared mechanics: the poisons and bleeds on an enemy, Deathstalker's Mark, and what counts them.
namespace RogueAssassination
{
    static constexpr uint32 Garrote = 703;
    static constexpr uint32 Rupture = 1943;
    static constexpr uint32 Envenom = 32645;
    static constexpr uint32 Shadowstep = 36554;
    static constexpr uint32 MutilateMainHand = 5374;
    static constexpr uint32 MutilateOffHand = 27576;
    static constexpr uint32 FanOfKnives = 51723;
    static constexpr uint32 FanOfKnivesEnergize = 234278;
    static constexpr uint32 ThrownPrecision = 381629;
    static constexpr uint32 Deathmark = 360194;
    static constexpr uint32 FinishTheJobTalent = 1249809;
    static constexpr uint32 FinishTheJob = 1249810;
    static constexpr uint32 LingeringDarknessTalent = 457056;
    static constexpr uint32 LingeringDarkness = 457273;
    static constexpr uint32 Kingsbane = 385627;
    static constexpr uint32 KingsbaneRamp = 394095;
    static constexpr uint32 ImplacableEnergy = 1265385;
    static constexpr uint32 ImplacableEnergize = 1298870;
    static constexpr uint32 ImplacableStrikesTalent = 1265387;
    static constexpr uint32 ImplacableStrikes = 1265787;
    static constexpr uint32 ImplacableStrikeNature = 1265794;
    static constexpr uint32 ImplacableStrikePhysical = 1265795;
    static constexpr uint32 InspiringStrike = 1250036;
    static constexpr uint32 EnvenomSet = 1296590;
    static constexpr uint32 PoisonSet = 1296591;
    static constexpr uint32 PoisonBombTalent = 255544;
    static constexpr uint32 PoisonBombPool = 255545;
    static constexpr uint32 PoisonBombDamage = 255546;
    static constexpr uint32 LethalDose = 381640;
    static constexpr uint32 ZoldyckRecipe = 381798;
    static constexpr uint32 ScentOfBloodTalent = 381799;
    static constexpr uint32 ScentOfBlood = 394080;
    static constexpr uint32 ShroudedSuffocation = 385478;
    static constexpr uint32 DragonTemperedBlades = 381801;
    static constexpr uint32 CausticSpatterTalent = 421975;
    static constexpr uint32 CausticSpatter = 421976;
    static constexpr uint32 CausticSpatterDamage = 421979;
    static constexpr uint32 DeathstalkersMarkTalent = 457052;
    static constexpr uint32 DeathstalkersMark = 457129;
    static constexpr uint32 MarkForDeathEnabler = 1293579;
    static constexpr uint32 DeathstalkersMarkDamage = 457157;
    static constexpr uint32 QuietusCeleris = 1273017;
    static constexpr uint32 UnshakeableDriveTalent = 1248774;
    static constexpr uint32 UnshakeableDrive = 1248775;
    static constexpr uint32 MassCasualtyTalent = 1273035;
    static constexpr uint32 MassCasualty = 1273061;
    static constexpr uint32 Shadewalker = 457057;
    static constexpr uint32 DarkestNightTalent = 457058;
    static constexpr uint32 DarkestNight = 457280;
    static constexpr uint32 HuntThemDownDamage = 457193;
    static constexpr uint32 SingularFocusDamage = 457236;

    static constexpr std::array<uint32, 3> LethalPoisonEffects = { SPELL_ROGUE_DEADLY_POISON_DEBUFF, SPELL_ROGUE_AMPLIFYING_POISON_DEBUFF, SPELL_ROGUE_WOUND_POISON_DEBUFF };
    static constexpr std::array<uint32, 3> NonLethalPoisonEffects = { SPELL_ROGUE_ATROPHIC_POISON_DEBUFF, SPELL_ROGUE_CRIPPLING_POISON_DEBUFF, SPELL_ROGUE_NUMBING_POISON_DEBUFF };
    static constexpr std::array<uint32, 4> DamageOverTimeEffects = { Garrote, Rupture, Deathmark, Kingsbane };

    // On the cast of a poison that is applied by another application of it, or by an effect that applies poisons without a chance: Deathmark does
    // not repeat it.
    struct UnrepeatedPoison { };

    static float AuraAmount(Unit const* caster, uint32 spellId, SpellEffIndex effect)
    {
        AuraEffect const* aurEff = caster->GetAuraEffect(spellId, effect);
        return aurEff ? float(aurEff->GetAmount()) : 0.0f;
    }

    static std::size_t CountAuras(Unit const* target, ObjectGuid caster, std::span<uint32 const> spells)
    {
        return std::ranges::count_if(spells, [&](uint32 spellId) { return target->HasAura(spellId, caster); });
    }

    static bool IsPoisoned(Unit const* target, ObjectGuid caster)
    {
        return CountAuras(target, caster, LethalPoisonEffects) || CountAuras(target, caster, NonLethalPoisonEffects);
    }

    // The units the rogue fights that carry an aura of the rogue's.
    static std::vector<Unit*> EnemiesWith(Unit* rogue, uint32 spellId)
    {
        std::vector<Unit*> enemies;
        auto add = [&](CombatReference const* ref)
        {
            if (Unit* enemy = ref->GetOther(rogue); enemy->HasAura(spellId, rogue->GetGUID()))
                enemies.push_back(enemy);
        };
        for (auto const& [guid, ref] : rogue->GetCombatManager().GetPvECombatRefs())
            add(ref);
        for (auto const& [guid, ref] : rogue->GetCombatManager().GetPvPCombatRefs())
            add(ref);
        return enemies;
    }

    // Scent of Blood 381799: EFFECT_0 percent Agility per enemy with the rogue's Rupture, a stack of 394080 each, for as long as the longest runs.
    static void UpdateScentOfBlood(Unit* rogue)
    {
        float const perEnemy = AuraAmount(rogue, ScentOfBloodTalent, EFFECT_0);
        int32 enemies = 0;
        int32 duration = 0;
        if (perEnemy > 0.0f)
            for (Unit const* enemy : EnemiesWith(rogue, Rupture))
            {
                ++enemies;
                duration = std::max(duration, enemy->GetAura(Rupture, rogue->GetGUID())->GetDuration());
            }
        SpellInfo const* buffInfo = sSpellMgr->AssertSpellInfo(ScentOfBlood, DIFFICULTY_NONE);
        int32 const stacks = std::min(int32(enemies * perEnemy), int32(buffInfo->StackAmount));
        if (stacks <= 0 || duration <= 0)
        {
            rogue->RemoveAurasDueToSpell(ScentOfBlood);
            return;
        }
        Aura* buff = rogue->GetAura(ScentOfBlood);
        if (!buff)
        {
            rogue->CastSpell(rogue, ScentOfBlood, CastSpellExtraArgs(TRIGGERED_FULL_MASK));
            buff = rogue->GetAura(ScentOfBlood);
        }
        if (!buff)
            return;
        if (buff->GetStackAmount() != stacks)
            buff->SetStackAmount(uint8(stacks));
        buff->SetMaxDuration(std::max(duration, buff->GetMaxDuration()));
        buff->SetDuration(duration);
    }

    // Venomous Wounds 79134: EFFECT_0 energy for a bleed, divided by the bleeds that share it to the power of EFFECT_2 percent.
    static float VenomousWoundsEnergy(Unit const* rogue, float bleeds)
    {
        return AuraAmount(rogue, SPELL_ROGUE_VENOMOUS_WOUNDS, EFFECT_0) / std::pow(std::max(1.0f, bleeds), AuraAmount(rogue, SPELL_ROGUE_VENOMOUS_WOUNDS, EFFECT_2) / 100.0f);
    }

    // Lethal Dose 381640: EFFECT_0 percent for each of the rogue's lethal poisons and damage over time effects on the target.
    static float LethalDoseFactor(Unit const* rogue, Unit const* target)
    {
        float const pct = AuraAmount(rogue, LethalDose, EFFECT_0);
        if (pct <= 0.0f)
            return 1.0f;
        return 1.0f + pct / 100.0f * float(CountAuras(target, rogue->GetGUID(), LethalPoisonEffects) + CountAuras(target, rogue->GetGUID(), DamageOverTimeEffects));
    }

    // Zoldyck Recipe 381798: EFFECT_0 percent against a target below EFFECT_1 percent health.
    static float ZoldyckRecipeFactor(Unit const* rogue, Unit const* target)
    {
        float const pct = AuraAmount(rogue, ZoldyckRecipe, EFFECT_0);
        return pct > 0.0f && target->HealthBelowPct(int32(AuraAmount(rogue, ZoldyckRecipe, EFFECT_1))) ? 1.0f + pct / 100.0f : 1.0f;
    }

    // Lethal Dose is for the weapon poisons and the Nature and Bleed damage over time abilities; Zoldyck Recipe also for the other Nature damage.
    static constexpr bool HasLethalDose(uint32 spellId)
    {
        switch (spellId)
        {
            case Envenom:
            case ImplacableStrikeNature:
            case DeathstalkersMarkDamage:
            case MassCasualty:
            case HuntThemDownDamage:
                return false;
            default:
                return true;
        }
    }

    static float TargetFactor(Unit const* rogue, Unit const* target, uint32 spellId)
    {
        return ZoldyckRecipeFactor(rogue, target) * (HasLethalDose(spellId) ? LethalDoseFactor(rogue, target) : 1.0f);
    }

    // Applies the weapon poisons the rogue carries without a chance.
    static void ApplyWeaponPoisons(Unit* rogue, Unit* target, bool lethalOnly)
    {
        for (auto const& [poison, effect] : PoisonAuraToDebuff)
            if ((!lethalOnly || IsLethalPoison(poison)) && target->IsAlive() && rogue->HasAura(poison))
                rogue->CastSpell(target, effect, CastSpellExtraArgs(TRIGGERED_FULL_MASK).SetCustomArg(UnrepeatedPoison{}));
    }

    static void SpatterCaustic(Unit* rogue, Unit* target)
    {
        if (rogue->HasAura(CausticSpatterTalent))
            rogue->CastSpell(target, CausticSpatter, CastSpellExtraArgs(TRIGGERED_FULL_MASK));
    }

    static Unit* MarkedEnemy(Unit* rogue)
    {
        std::vector<Unit*> const marked = EnemiesWith(rogue, DeathstalkersMark);
        return marked.empty() ? nullptr : marked.front();
    }

    static void GainDarkestNight(Unit* rogue)
    {
        if (rogue->IsAlive() && rogue->HasAura(DarkestNightTalent))
            rogue->CastSpell(rogue, DarkestNight, CastSpellExtraArgs(TRIGGERED_FULL_MASK));
    }

    // Takes an application of Deathstalker's Mark off the target: its damage, Unshakeable Drive, Mass Casualty, Shadewalker, and Darkest Night
    // with the last one.
    static void ConsumeMark(Unit* rogue, Unit* target)
    {
        Aura* mark = target->GetAura(DeathstalkersMark, rogue->GetGUID());
        if (!mark)
            return;
        bool const last = mark->GetStackAmount() <= 1;
        mark->ModStackAmount(-1);
        CastSpellExtraArgs const args(TRIGGERED_FULL_MASK);
        if (last)
            GainDarkestNight(rogue);
        if (rogue->HasAura(UnshakeableDriveTalent))
            rogue->CastSpell(rogue, UnshakeableDrive, args);
        if (AuraEffect const* shadewalker = rogue->GetAuraEffect(Shadewalker, EFFECT_0))
            if (SpellInfo const* shadowstep = sSpellMgr->GetSpellInfo(Shadowstep, DIFFICULTY_NONE))
            {
                Milliseconds const change(shadewalker->GetAmountAsInt());
                if (shadowstep->ChargeCategoryId)
                    rogue->GetSpellHistory()->ModifyChargeRecoveryTime(shadowstep->ChargeCategoryId, change);
                else
                    rogue->GetSpellHistory()->ModifyCooldown(shadowstep, change);
            }
        if (rogue->HasAura(MassCasualtyTalent))
            rogue->CastSpell(rogue, MassCasualty, CastSpellExtraArgs(TRIGGERED_FULL_MASK).SetCustomArg(target->GetGUID()));
        if (target->IsAlive())
            rogue->CastSpell(target, DeathstalkersMarkDamage, args);
    }

    static void CastMark(Unit* rogue, Unit* target, int32 stacks)
    {
        rogue->CastSpell(target, DeathstalkersMark, CastSpellExtraArgs(TRIGGERED_FULL_MASK).AddSpellMod(SPELLVALUE_AURA_STACK, stacks)
            .AddSpellMod(SPELLVALUE_DURATION, -1));
    }

    // Marks the target while the rogue has no mark on an enemy. Quietus Celeris 1273017: EFFECT_0 in EFFECT_1 to consume an application at once.
    static void ApplyMarks(Unit* rogue, Unit* target, int32 stacks)
    {
        if (stacks <= 0 || !target->IsAlive() || !rogue->HasAura(DeathstalkersMarkTalent) || MarkedEnemy(rogue))
            return;
        CastMark(rogue, target, stacks);
        if (float const of = AuraAmount(rogue, QuietusCeleris, EFFECT_1); of > 0.0f && roll_chance(AuraAmount(rogue, QuietusCeleris, EFFECT_0) / of * 100.0f))
            ConsumeMark(rogue, target);
    }

    // The poisons of a class the weapons carry: one, and Dragon-Tempered Blades 381801's EFFECT_0 more. The one that ends first makes room.
    static void TrimWeaponPoisons(Unit* rogue, bool lethal, uint32 newest)
    {
        std::vector<Aura*> others;
        for (auto const& [poison, effect] : PoisonAuraToDebuff)
            if (poison != newest && IsLethalPoison(poison) == lethal)
                if (Aura* aura = rogue->GetAura(poison))
                    others.push_back(aura);
        std::ranges::sort(others, { }, [](Aura const* aura) { return aura->GetDuration(); });
        std::size_t const limit = 1 + std::size_t(AuraAmount(rogue, DragonTemperedBlades, EFFECT_0)) - (newest ? 1 : 0);
        for (std::size_t i = 0; i + limit < others.size(); ++i)
            others[i]->Remove();
    }
}

// Called by 2094 - Blind
class spell_rog_airborne_irritant : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_ROGUE_AIRBORNE_IRRITANT, SPELL_ROGUE_BLIND_AREA });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_ROGUE_AIRBORNE_IRRITANT);
    }

    void HandleHit(SpellEffIndex /*effIndex*/) const
    {
        GetCaster()->CastSpell(GetHitUnit(), SPELL_ROGUE_BLIND_AREA, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell()
        });
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_rog_airborne_irritant::HandleHit, EFFECT_0, SPELL_EFFECT_APPLY_AURA);
    }
};

// 427773 - Blind
class spell_rog_airborne_irritant_target_selection : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets) const
    {
        targets.remove(GetExplTargetWorldObject());
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_rog_airborne_irritant_target_selection::FilterTargets, EFFECT_ALL, TARGET_UNIT_DEST_AREA_ENEMY);
    }
};

// 53 - Backstab
class spell_rog_backstab : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_3 } });
    }

    void HandleHitDamage(SpellEffIndex /*effIndex*/)
    {
        Unit* hitUnit = GetHitUnit();
        if (!hitUnit)
            return;

        Unit* caster = GetCaster();
        if (hitUnit->isInBack(caster))
        {
            float currDamage = float(GetHitDamage());
            float newDamage = AddPct(currDamage, GetEffectInfo(EFFECT_3).CalcValue(caster));
            SetHitDamage(newDamage);
        }
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_rog_backstab::HandleHitDamage, EFFECT_1, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 379005 - Blackjack
// Called by Sap - 6770 and Blind - 2094
class spell_rog_blackjack : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_ROGUE_BLACKJACK_TALENT, SPELL_ROGUE_BLACKJACK });
    }

    void EffectRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/) const
    {
        if (Unit* caster = GetCaster())
            if (caster->HasAura(SPELL_ROGUE_BLACKJACK_TALENT))
                caster->CastSpell(GetTarget(), SPELL_ROGUE_BLACKJACK, true);
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectApplyFn(spell_rog_blackjack::EffectRemove, EFFECT_0, SPELL_AURA_ANY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 13877, 33735, (check 51211, 65956) - Blade Flurry
// 13877 (Outlaw): an Outlaw ability (SpellFamilyFlags[1] 0x400000, poisons excepted) or a melee swing that damages one
// target also strikes up to EFFECT_2 other enemies within melee range (plus Dancing Steel 272026's EFFECT_2) for EFFECT_1
// percent of the hit before armor (22482; the Grand Melee talent 1259469 raises EFFECT_1). The source hit already carries
// the rogue's Versatility, so the copy adds none; it keeps Grand Melee 193358's EFFECT_1 and the percent modifiers on spell
// label 2941 that a buff carries (Flawless Form's EFFECT_2 with Nimble Flurry, Adrenaline Rush's EFFECT_4). Deft Maneuvers
// 381878's label 2941 modifier is for Blade Flurry's own strike 331850 and does not raise the copy. 22482 itself ignores
// caster modifiers, so the script applies them. Blade Flurry's own strikes and Blade Rush's area strike do not copy. The
// older ids copy the whole hit to one nearby enemy.
class spell_rog_blade_flurry : public AuraScript
{
    static constexpr uint32 DancingSteel = 272026;
    static constexpr uint32 GrandMelee = 193358;
    static constexpr uint32 BladeFlurryStrike = 331850;
    static constexpr uint32 BladeFlurryStrikeAlt = 429951;
    static constexpr uint32 BladeRushDamage = 271881;
    static constexpr int32 BladeFlurryLabel = 2941;
    static constexpr uint32 DeftManeuvers = 381878;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_ROGUE_BLADE_FLURRY_EXTRA_ATTACK });
    }

    static bool IsOutlawSource(DamageInfo const* damageInfo)
    {
        SpellInfo const* spellInfo = damageInfo->GetSpellInfo();
        if (!spellInfo)
            return damageInfo->GetDamageType() == DIRECT_DAMAGE;
        switch (spellInfo->Id)
        {
            case SPELL_ROGUE_BLADE_FLURRY_EXTRA_ATTACK:
            case BladeFlurryStrike:
            case BladeFlurryStrikeAlt:
            case BladeRushDamage:
                return false;
            default:
                break;
        }
        return spellInfo->SpellFamilyName == SPELLFAMILY_ROGUE && (spellInfo->SpellFamilyFlags[1] & 0x400000)
            && spellInfo->Dispel != DISPEL_POISON;
    }

    bool CheckProc(ProcEventInfo& eventInfo)
    {
        DamageInfo* damageInfo = eventInfo.GetDamageInfo();
        if (!damageInfo || !damageInfo->GetDamage())
            return false;
        if (damageInfo->GetSpellInfo() && damageInfo->GetSpellInfo()->Id == SPELL_ROGUE_BLADE_FLURRY_EXTRA_ATTACK)
            return false;
        if (m_scriptSpellId == SPELL_ROGUE_BLADE_FLURRY)
            return IsOutlawSource(damageInfo);
        _procTarget = GetTarget()->SelectNearbyTarget(eventInfo.GetActionTarget());
        return _procTarget != nullptr;
    }

    void HandleProc(AuraEffect* aurEff, ProcEventInfo& eventInfo)
    {
        PreventDefaultAction();

        if (DamageInfo* damageInfo = eventInfo.GetDamageInfo())
        {
            CastSpellExtraArgs args(aurEff);
            args.AddSpellBP0(damageInfo->GetDamage());
            GetTarget()->CastSpell(_procTarget, SPELL_ROGUE_BLADE_FLURRY_EXTRA_ATTACK, args);
        }
    }

    // The source hit before the primary target's armor and absorbs, critical strike included.
    static float PreArmorDamage(Unit* rogue, DamageInfo const* damageInfo)
    {
        float dealt = float(damageInfo->GetDamage() + damageInfo->GetAbsorb() + damageInfo->GetResist() + damageInfo->GetBlock());
        return DamageBeforeArmor(rogue, damageInfo->GetVictim(), damageInfo->GetSpellInfo(), damageInfo->GetSchoolMask(), damageInfo->GetAttackType(), dealt);
    }

    void HandleOutlawProc(AuraEffect* aurEff, ProcEventInfo& eventInfo)
    {
        PreventDefaultAction();

        DamageInfo* damageInfo = eventInfo.GetDamageInfo();
        Unit* rogue = GetTarget();
        if (!damageInfo)
            return;
        int32 const percent = GetEffect(EFFECT_1) ? GetEffect(EFFECT_1)->GetAmount() : 0;
        float damage = CalculatePct(PreArmorDamage(rogue, damageInfo), percent);
        // Grand Melee 193358 (a Roll the Bones result): EFFECT_1 percent more Blade Flurry damage.
        float grandMelee = 0.0f;
        if (AuraEffect const* grandMeleeEff = rogue->GetAuraEffect(GrandMelee, EFFECT_1))
            grandMelee = float(grandMeleeEff->GetAmount());
        AddPct(damage, grandMelee);
        float labelMod = 1.0f;
        for (AuraEffect const* labelEff : rogue->GetAuraEffectsByType(SPELL_AURA_ADD_PCT_MODIFIER_BY_SPELL_LABEL))
            if (labelEff->GetMiscValueB() == BladeFlurryLabel && labelEff->GetMiscValue() == int32(SpellModOp::HealingAndDamage)
                && labelEff->GetId() != DeftManeuvers)
                AddPct(labelMod, float(labelEff->GetAmount()));
        damage *= labelMod;
        if (damage < 1.0f)
            return;
        int32 maxTargets = GetSpellInfo()->GetEffects().size() > EFFECT_2 ? GetSpellInfo()->GetEffect(EFFECT_2).CalcValue(rogue) : 4;
        if (AuraEffect const* dancingSteel = rogue->GetAuraEffect(DancingSteel, EFFECT_2))
            maxTargets += dancingSteel->GetAmount();

        std::list<Unit*> targets;
        Trinity::AnyUnfriendlyUnitInObjectRangeCheck check(rogue, rogue, NOMINAL_MELEE_RANGE);
        Trinity::UnitListSearcher<Trinity::AnyUnfriendlyUnitInObjectRangeCheck> searcher(rogue, targets, check);
        Cell::VisitAllObjects(rogue, searcher, NOMINAL_MELEE_RANGE);
        Unit* const primary = eventInfo.GetActionTarget();
        targets.remove_if([rogue, primary](Unit* unit)
        {
            return unit == primary || !unit->IsInCombat() || !rogue->IsWithinLOSInMap(unit) || unit->IsTotem() || unit->IsCritter();
        });
        if (int32(targets.size()) > maxTargets)
            Trinity::Containers::RandomResize(targets, maxTargets);
        if (targets.empty())
            return;

        int32 const copy = int32(damage);
        TC_LOG_DEBUG("spells.rogue", "Blade Flurry 13877: {} copies {} ({} dealt, {} before armor) x{}% grand melee {} label x{:.2f} -> {} to {} targets",
            rogue->GetName(), damageInfo->GetSpellInfo() ? damageInfo->GetSpellInfo()->Id : 0, damageInfo->GetDamage(),
            int32(PreArmorDamage(rogue, damageInfo)), percent, grandMelee, labelMod, copy, targets.size());
        for (Unit* target : targets)
        {
            CastSpellExtraArgs args(aurEff);
            args.AddSpellBP0(copy);
            rogue->CastSpell(target, SPELL_ROGUE_BLADE_FLURRY_EXTRA_ATTACK, args);
        }
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_rog_blade_flurry::CheckProc);
        if (m_scriptSpellId == SPELL_ROGUE_BLADE_FLURRY)
            OnEffectProc += AuraEffectProcFn(spell_rog_blade_flurry::HandleOutlawProc, EFFECT_0, SPELL_AURA_DUMMY);
        else
            OnEffectProc += AuraEffectProcFn(spell_rog_blade_flurry::HandleProc, EFFECT_0, SPELL_AURA_MOD_MELEE_HASTE);
    }

    Unit* _procTarget = nullptr;
};

// 22482 - Blade Flurry (the copy)
// Each copy strikes the one enemy it is cast at: DB2 gives the effect 25 chain targets at full damage, which the copy script
// does not use (it picks the targets and casts once per target), so the chain list is emptied.
class spell_rog_blade_flurry_copy : public SpellScript
{
    void ClearChain(std::list<WorldObject*>& targets)
    {
        targets.clear();
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_rog_blade_flurry_copy::ClearChain, EFFECT_0, TARGET_UNIT_TARGET_ENEMY);
    }
};

// 31230 - Cheat Death
class spell_rog_cheat_death : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ SPELL_ROGUE_CHEAT_DEATH_DUMMY, SPELL_ROGUE_CHEATED_DEATH, SPELL_ROGUE_CHEATING_DEATH })
            && ValidateSpellEffect({ { spellInfo->Id, EFFECT_1 } });
    }

    void HandleAbsorb(AuraEffect const* /*aurEff*/, DamageInfo const& /*dmgInfo*/, uint32& absorbAmount)
    {
        Unit* target = GetTarget();
        if (target->HasAura(SPELL_ROGUE_CHEATED_DEATH))
        {
            absorbAmount = 0;
            return;
        }

        PreventDefaultAction();

        target->CastSpell(target, SPELL_ROGUE_CHEAT_DEATH_DUMMY, TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR);
        target->CastSpell(target, SPELL_ROGUE_CHEATED_DEATH, TRIGGERED_DONT_REPORT_CAST_ERROR);
        target->CastSpell(target, SPELL_ROGUE_CHEATING_DEATH, TRIGGERED_DONT_REPORT_CAST_ERROR);

        target->SetHealth(target->CountPctFromMaxHealth(GetEffectInfo(EFFECT_1).CalcValue(target)));
    }

    void Register() override
    {
        OnEffectAbsorb += AuraEffectAbsorbOverkillFn(spell_rog_cheat_death::HandleAbsorb, EFFECT_0);
    }
};

// 382515 - Cloaked in Shadows (attached to 1856 - Vanish)
class spell_rog_cloaked_in_shadows : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_ROGUE_CLOAKED_IN_SHADOWS_ABSORB })
            && ValidateSpellEffect({ { SPELL_ROGUE_CLOAKED_IN_SHADOWS_TALENT, EFFECT_0 } });
    }

    bool Load() override
    {
        return GetCaster()->HasAuraEffect(SPELL_ROGUE_CLOAKED_IN_SHADOWS_TALENT, EFFECT_0);
    }

    void HandleCloakedInShadows() const
    {
        Unit* caster = GetCaster();

        AuraEffect const* cloakedInShadows = caster->GetAuraEffect(SPELL_ROGUE_CLOAKED_IN_SHADOWS_TALENT, EFFECT_0);
        if (!cloakedInShadows)
            return;

        SpellEffectValue amount = caster->CountPctFromMaxHealth(cloakedInShadows->GetAmount());

        caster->CastSpell(caster, SPELL_ROGUE_CLOAKED_IN_SHADOWS_ABSORB, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell(),
            .SpellValueOverrides = { { SPELLVALUE_BASE_POINT0, amount } }
        });
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_rog_cloaked_in_shadows::HandleCloakedInShadows);
    }
};

// 2818 - Deadly Poison
class spell_rog_deadly_poison : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_ROGUE_DEADLY_POISON_INSTANT_DAMAGE });
    }

    void HandleInstantDamage(SpellEffIndex /*effIndex*/) const
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        if (target->HasAura(GetSpellInfo()->Id, caster->GetGUID()))
            // the application is named as the trigger: without it the hit is a strike of its own, which applies the weapon poisons again
            caster->CastSpell(target, SPELL_ROGUE_DEADLY_POISON_INSTANT_DAMAGE, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
                .TriggeringSpell = GetSpell()
            });
    }

    void Register() override
    {
        OnEffectLaunchTarget += SpellEffectFn(spell_rog_deadly_poison::HandleInstantDamage, EFFECT_0, SPELL_EFFECT_APPLY_AURA);
    }
};

// 51667 - Cut to the Chase (called by 196819 Eviscerate, 32645 Envenom, 2098 Dispatch and 441776 Coup de Grace)
// The finisher extends Slice and Dice by effect 0 seconds per combo point spent, or applies it for that long when it
// is down (SimulationCraft `trigger_cut_to_the_chase` -> `extend_duration_or_trigger`), capped at the pandemic
// limit of a full-length cast: (max combo points + 1) x Slice and Dice's base duration x 1.3.
static void TriggerCutToTheChase(Unit* caster, Spell const* spell, Optional<int32> comboPointsOverride = {})
{
    if (!caster)
        return;
    AuraEffect const* cutToTheChase = caster->GetAuraEffect(SPELL_ROGUE_CUT_TO_THE_CHASE, EFFECT_0);
    if (!cutToTheChase)
        return;
    int32 const comboPoints = comboPointsOverride ? *comboPointsOverride : GetFinishingMoveCPCost(spell).value_or(0);
    if (comboPoints <= 0)
        return;
    SpellInfo const* sliceAndDiceInfo = sSpellMgr->GetSpellInfo(SPELL_ROGUE_SLICE_AND_DICE, DIFFICULTY_NONE);
    if (!sliceAndDiceInfo)
        return;

    int32 const extendMs = cutToTheChase->GetAmountAsInt() * comboPoints * IN_MILLISECONDS;
    int32 const capMs = int32(float((caster->GetMaxPower(POWER_COMBO_POINTS) + 1) * sliceAndDiceInfo->GetDuration()) * 1.3f);
    Aura* sliceAndDice = caster->GetAura(SPELL_ROGUE_SLICE_AND_DICE);
    int32 const beforeMs = sliceAndDice ? sliceAndDice->GetDuration() : 0;
    int32 const afterMs = std::min(beforeMs + extendMs, capMs);
    if (sliceAndDice)
    {
        if (afterMs > sliceAndDice->GetMaxDuration())
            sliceAndDice->SetMaxDuration(afterMs);
        sliceAndDice->SetDuration(afterMs);
    }
    else
    {
        CastSpellExtraArgs args;
        args.TriggerFlags = TRIGGERED_FULL_MASK;
        args.AddSpellMod(SPELLVALUE_DURATION, afterMs);
        caster->CastSpell(caster, SPELL_ROGUE_SLICE_AND_DICE, args);
    }
    Aura const* after = caster->GetAura(SPELL_ROGUE_SLICE_AND_DICE);
    TC_LOG_DEBUG("spells.rogue", "Cut to the Chase: caster '{}' spell {} combo_points {} per_point_s {} snd_before_ms {} snd_after_ms {} cap_ms {} applied {}",
        caster->GetName(), spell->GetSpellInfo()->Id, comboPoints, cutToTheChase->GetAmountAsInt(), beforeMs,
        after ? after->GetDuration() : 0, capMs, sliceAndDice ? "extend" : "trigger");
}

// 32645 - Envenom
// Its damage and its buff's duration count the combo points. Amplifying Poison 381664: EFFECT_1 stacks on the target are consumed for EFFECT_0
// percent damage. Applied while it runs, Inspiring Strike 1250036 raises the buff's all damage effects; the class set 1296590 does so always.
class spell_rog_envenom : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        using namespace RogueAssassination;
        return ValidateSpellInfo({ ImplacableEnergize, PoisonBombPool, PoisonBombDamage, CausticSpatter })
            && ValidateSpellEffect({ { spellInfo->Id, EFFECT_9 }, { SPELL_ROGUE_AMPLIFYING_POISON, EFFECT_1 }, { PoisonBombPool, EFFECT_0 } });
    }

    int32 ComboPoints() const
    {
        return GetSpell()->GetPowerTypeCostAmount(POWER_COMBO_POINTS).value_or(0);
    }

    Aura* AmplifyingPoison(Unit const* target) const
    {
        Aura* aura = target->GetAura(SPELL_ROGUE_AMPLIFYING_POISON_DEBUFF, GetCaster()->GetGUID());
        SpellInfo const* poison = sSpellMgr->AssertSpellInfo(SPELL_ROGUE_AMPLIFYING_POISON, DIFFICULTY_NONE);
        return aura && aura->GetStackAmount() >= poison->GetEffect(EFFECT_1).CalcValueAsInt() ? aura : nullptr;
    }

    void HandleBeforeCast()
    {
        _wasActive = GetCaster()->HasAura(GetSpellInfo()->Id);
    }

    void CalculateDamage(SpellEffectInfo const& /*spellEffectInfo*/, Unit* victim, int32& /*damage*/, int32& flatMod, float& pctMod) const
    {
        pctMod *= ComboPoints();
        if (AmplifyingPoison(victim))
            AddPct(pctMod, sSpellMgr->AssertSpellInfo(SPELL_ROGUE_AMPLIFYING_POISON, DIFFICULTY_NONE)->GetEffect(EFFECT_0).CalcValue());

        if (AuraEffect const* t5 = GetCaster()->GetAuraEffect(SPELL_ROGUE_T5_2P_SET_BONUS, EFFECT_0))
            flatMod += t5->GetAmountAsInt();
    }

    void HandleHit()
    {
        using namespace RogueAssassination;
        Unit* target = GetHitUnit();
        if (!target || target == GetCaster())
            return;
        _target = target;
        if (Aura* amplifying = AmplifyingPoison(target))
            amplifying->ModStackAmount(-sSpellMgr->AssertSpellInfo(SPELL_ROGUE_AMPLIFYING_POISON, DIFFICULTY_NONE)->GetEffect(EFFECT_1).CalcValueAsInt());
        SpatterCaustic(GetCaster(), target);
    }

    void HandleAfterCast()
    {
        using namespace RogueAssassination;
        Unit* caster = GetCaster();
        int32 const comboPoints = ComboPoints();
        TriggerCutToTheChase(caster, GetSpell());

        if (Aura* buff = caster->GetAura(GetSpellInfo()->Id, caster->GetGUID()))
        {
            buff->SetMaxDuration(comboPoints * IN_MILLISECONDS);
            buff->SetDuration(comboPoints * IN_MILLISECONDS);
            float const allDamage = (_wasActive ? AuraAmount(caster, InspiringStrike, EFFECT_0) : 0.0f) + AuraAmount(caster, EnvenomSet, EFFECT_1);
            for (SpellEffIndex effect : { EFFECT_7, EFFECT_8, EFFECT_9 })
                if (AuraEffect* aurEff = buff->GetEffect(effect))
                    aurEff->ChangeAmount(allDamage);
        }

        if (!_target)
            return;
        if (int32 const energy = int32(AuraAmount(caster, ImplacableEnergy, EFFECT_1)) * comboPoints; energy > 0)
            caster->CastSpell(caster, ImplacableEnergize, CastSpellExtraArgs(TRIGGERED_FULL_MASK).AddSpellBP0(energy));
        BreakPoisonBomb(caster, comboPoints);
    }

    // Poison Bomb 255544: EFFECT_0 tenths of a percent per combo point for a pool at the target that strikes EFFECT_1 times over 255545's duration.
    void BreakPoisonBomb(Unit* caster, int32 comboPoints) const
    {
        using namespace RogueAssassination;
        if (!roll_chance(AuraAmount(caster, PoisonBombTalent, EFFECT_0) / 10.0f * comboPoints))
            return;
        int32 const pulses = int32(AuraAmount(caster, PoisonBombTalent, EFFECT_1));
        Milliseconds const duration(sSpellMgr->AssertSpellInfo(PoisonBombPool, DIFFICULTY_NONE)->GetDuration());
        for (int32 pulse = 1; pulse <= pulses; ++pulse)
            caster->m_Events.AddEventAtOffset([caster, center = _target->GetPosition()]()
            {
                if (caster->IsAlive())
                    caster->CastSpell(center, PoisonBombDamage, CastSpellExtraArgs(TRIGGERED_FULL_MASK));
            }, duration * pulse / pulses);
    }

    void Register() override
    {
        BeforeCast += SpellCastFn(spell_rog_envenom::HandleBeforeCast);
        CalcDamage += SpellCalcDamageFn(spell_rog_envenom::CalculateDamage);
        OnHit += SpellHitFn(spell_rog_envenom::HandleHit);
        AfterCast += SpellCastFn(spell_rog_envenom::HandleAfterCast);
    }

    Unit* _target = nullptr;
    bool _wasActive = false;
};

// 198031 - Honor Among Thieves
/// 7.1.5
class spell_rog_honor_among_thieves : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_ROGUE_HONOR_AMONG_THIEVES_ENERGIZE });
    }

    void HandleProc(AuraEffect* aurEff, ProcEventInfo& /*eventInfo*/)
    {
        PreventDefaultAction();

        Unit* target = GetTarget();
        target->CastSpell(target, SPELL_ROGUE_HONOR_AMONG_THIEVES_ENERGIZE, aurEff);
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_rog_honor_among_thieves::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// Called by 1784 - Stealth, 11327 - Vanish
class spell_rog_improved_garrote : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo
        ({
            SPELL_ROGUE_IMPROVED_GARROTE_AFTER_STEALTH,
            SPELL_ROGUE_IMPROVED_GARROTE_STEALTH,
            SPELL_ROGUE_IMPROVED_GARROTE_TALENT,
        });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_ROGUE_IMPROVED_GARROTE_TALENT);
    }

    void HandleBuff(uint32 spellToCast, uint32 auraToRemove) const
    {
        Unit* target = GetTarget();

        target->RemoveAurasDueToSpell(auraToRemove);
        target->CastSpell(target, spellToCast, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR
        });

    }

    void HandleEffectApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/) const
    {
        HandleBuff(SPELL_ROGUE_IMPROVED_GARROTE_STEALTH, SPELL_ROGUE_IMPROVED_GARROTE_AFTER_STEALTH);
    }

    void HandleEffectRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/) const
    {
        // Vanish that runs out goes over into Stealth.
        if (GetTarget()->HasAura(m_scriptSpellId == SPELL_ROGUE_VANISH_AURA ? SPELL_ROGUE_STEALTH : SPELL_ROGUE_VANISH_AURA))
            return;
        HandleBuff(SPELL_ROGUE_IMPROVED_GARROTE_AFTER_STEALTH, SPELL_ROGUE_IMPROVED_GARROTE_STEALTH);
    }

    void Register() override
    {
        SpellEffIndex const effect = m_scriptSpellId == SPELL_ROGUE_VANISH_AURA ? EFFECT_0 : EFFECT_1;
        AfterEffectApply += AuraEffectApplyFn(spell_rog_improved_garrote::HandleEffectApply, effect, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
        AfterEffectRemove += AuraEffectRemoveFn(spell_rog_improved_garrote::HandleEffectRemove, effect, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 703 - Garrote
class spell_rog_improved_garrote_damage : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo
        ({
            SPELL_ROGUE_IMPROVED_GARROTE_AFTER_STEALTH,
            SPELL_ROGUE_IMPROVED_GARROTE_STEALTH,
            SPELL_ROGUE_IMPROVED_GARROTE_TALENT,
        });
    }

    void CalculateBonus(AuraEffect const* /*aurEff*/, SpellEffectValue& /*amount*/, bool& /*canBeRecalculated*/)
    {
        _pctMod = 1.0f;
        Unit* caster = GetCaster();
        if (!caster)
            return;

        if (AuraEffect const* improvedGarroteStealth = caster->GetAuraEffect(SPELL_ROGUE_IMPROVED_GARROTE_AFTER_STEALTH, EFFECT_1))
            AddPct(_pctMod, improvedGarroteStealth->GetAmount());
        else if (AuraEffect const* improvedGarroteAfterStealth = caster->GetAuraEffect(SPELL_ROGUE_IMPROVED_GARROTE_STEALTH, EFFECT_1))
            AddPct(_pctMod, improvedGarroteAfterStealth->GetAmount());
    }

    void CalculateDamage(AuraEffect const* /*aurEff*/, Unit const* /*victim*/, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
    {
        pctMod *= _pctMod;
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_rog_improved_garrote_damage::CalculateBonus, EFFECT_0, SPELL_AURA_PERIODIC_DAMAGE);
        DoEffectCalcDamageAndHealing += AuraEffectCalcDamageFn(spell_rog_improved_garrote_damage::CalculateDamage, EFFECT_0, SPELL_AURA_PERIODIC_DAMAGE);
    }

public:
    // Crimson Tempest's copy keeps the bonus of the Garrote it repeats.
    float GetBonus() const { return _pctMod; }
    void SetBonus(float bonus) { _pctMod = bonus; }

private:
    float _pctMod = 1.0f;
};

// 5938 - Shiv
class spell_rog_improved_shiv : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_ROGUE_SHIV_NATURE_DAMAGE });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_ROGUE_IMPROVED_SHIV);
    }

    void HandleDummy(SpellEffIndex /*effIndex*/) const
    {
        GetCaster()->CastSpell(GetHitUnit(), SPELL_ROGUE_SHIV_NATURE_DAMAGE, CastSpellExtraArgs()
            .SetTriggerFlags(TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR)
            .SetTriggeringSpell(GetSpell()));
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_rog_improved_shiv::HandleDummy, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 2823 - Deadly Poison
// 8679 - Wound Poison
// 315584 - Instant Poison
// 381664 - Amplifying Poison
class spell_rog_leeching_poison : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_ROGUE_LEECHING_POISON_TALENT, SPELL_ROGUE_LEECHING_POISON_AURA });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_ROGUE_LEECHING_POISON_TALENT);
    }

    void HandleOnApply(AuraEffect const* aurEff, AuraEffectHandleModes /*mode*/)
    {
        GetTarget()->CastSpell(GetTarget(), SPELL_ROGUE_LEECHING_POISON_AURA, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringAura = aurEff
        });
    }

    void HandleOnRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        bool hasLethalPoisonActive = GetTarget()->HasAura([](Aura const* aura) -> bool
        {
            return IsLethalPoison(aura->GetId());
        });

        if (!hasLethalPoisonActive)
            GetTarget()->RemoveAurasDueToSpell(SPELL_ROGUE_LEECHING_POISON_AURA);
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_rog_leeching_poison::HandleOnApply, EFFECT_0, SPELL_AURA_ANY, AURA_EFFECT_HANDLE_REAL);
        AfterEffectRemove += AuraEffectRemoveFn(spell_rog_leeching_poison::HandleOnRemove, EFFECT_0, SPELL_AURA_ANY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 76806 - Mastery: Main Gauche
class spell_rog_mastery_main_gauche : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_ROGUE_MAIN_GAUCHE });
    }

    // Main Gauche comes from main-hand melee swings and the main-hand strikes: Sinister Strike and its extra strike,
    // Ambush, Dispatch, Coup de Grace, Unseen Blade, Blade Rush and Killing Spree's main-hand strike. Off-hand swings,
    // Pistol Shot, Between the Eyes, poisons, Blade Flurry's copies and Main Gauche itself do not.
    bool HandleCheckProc(ProcEventInfo& eventInfo)
    {
        DamageInfo const* damageInfo = eventInfo.GetDamageInfo();
        if (!damageInfo || !damageInfo->GetVictim())
            return false;
        SpellInfo const* spellInfo = damageInfo->GetSpellInfo();
        if (!spellInfo)
            return damageInfo->GetDamageType() == DIRECT_DAMAGE && damageInfo->GetAttackType() == BASE_ATTACK;
        switch (spellInfo->Id)
        {
            case 193315: // Sinister Strike
            case 197834: // Sinister Strike (extra strike)
            case 8676:   // Ambush
            case 2098:   // Dispatch
            case 462140: // Coup de Grace
            case 462239:
            case 462240:
            case 441144: // Unseen Blade
            case 271881: // Blade Rush
            case 57841:  // Killing Spree (main hand)
                return true;
            default:
                return false;
        }
    }

    void HandleProc(AuraEffect* aurEff, ProcEventInfo& procInfo)
    {
        if (Unit* target = GetTarget())
            target->CastSpell(procInfo.GetDamageInfo()->GetVictim(), SPELL_ROGUE_MAIN_GAUCHE, aurEff);
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_rog_mastery_main_gauche::HandleCheckProc);
        OnEffectProc += AuraEffectProcFn(spell_rog_mastery_main_gauche::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 277953 - Night Terrors (attached to 197835 - Shuriken Storm)
class spell_rog_night_terrors : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo ({ SPELL_ROGUE_NIGHT_TERRORS, SPELL_ROGUE_SHADOWS_GRASP });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_ROGUE_NIGHT_TERRORS);
    }

    void HandleEnergize(SpellEffIndex /*effIndex*/) const
    {
        GetCaster()->CastSpell(GetHitUnit(), SPELL_ROGUE_SHADOWS_GRASP, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell()
        });
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_rog_night_terrors::HandleEnergize, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

class spell_rog_pickpocket : public SpellScript
{
    SpellCastResult CheckCast()
    {
        if (!GetExplTargetUnit() || !GetCaster()->IsValidAttackTarget(GetExplTargetUnit(), GetSpellInfo()))
            return SPELL_FAILED_BAD_TARGETS;

        return SPELL_CAST_OK;
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_rog_pickpocket::CheckCast);
    }
};

// 185565 - Poisoned Knife
class spell_rog_poisoned_knife : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo
        ({
            SPELL_ROGUE_WOUND_POISON,
            SPELL_ROGUE_WOUND_POISON_DEBUFF,
            SPELL_ROGUE_DEADLY_POISON,
            SPELL_ROGUE_DEADLY_POISON_DEBUFF,
            SPELL_ROGUE_AMPLIFYING_POISON,
            SPELL_ROGUE_AMPLIFYING_POISON_DEBUFF,
            SPELL_ROGUE_CRIPPLING_POISON,
            SPELL_ROGUE_CRIPPLING_POISON_DEBUFF,
            SPELL_ROGUE_NUMBING_POISON,
            SPELL_ROGUE_NUMBING_POISON_DEBUFF,
            SPELL_ROGUE_INSTANT_POISON,
            SPELL_ROGUE_INSTANT_POISON_DAMAGE,
            SPELL_ROGUE_ATROPHIC_POISON,
            SPELL_ROGUE_ATROPHIC_POISON_DEBUFF
        });
    }

    void HandleHit(SpellEffIndex /*effIndex*/) const
    {
        Unit* caster = GetCaster();
        for (auto const& [poisonAura, debuffSpellId] : PoisonAuraToDebuff)
            if (caster->HasAura(poisonAura))
                caster->CastSpell(GetHitUnit(), debuffSpellId, CastSpellExtraArgsInit{
                    .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
                    .TriggeringSpell = GetSpell()
                });
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_rog_poisoned_knife::HandleHit, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// Called by 1784 - Stealth
class spell_rog_premeditation : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_ROGUE_PREMEDITATION_PASSIVE, SPELL_ROGUE_PREMEDITATION_AURA });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_ROGUE_PREMEDITATION_PASSIVE);
    }

    void HandleEffectApply(AuraEffect const* aurEff, AuraEffectHandleModes /*mode*/)
    {
        GetCaster()->CastSpell(GetCaster(), SPELL_ROGUE_PREMEDITATION_AURA, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringAura = aurEff
        });
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_rog_premeditation::HandleEffectApply, EFFECT_1, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 343173 - Premeditation (proc)
class spell_rog_premeditation_proc : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_ROGUE_PREMEDITATION_ENERGIZE });
    }

    void HandleProc(AuraEffect* aurEff, ProcEventInfo& /*procInfo*/)
    {
        GetCaster()->CastSpell(GetCaster(), SPELL_ROGUE_PREMEDITATION_ENERGIZE, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringAura = aurEff
        });
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_rog_premeditation_proc::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 131511 - Prey on the Weak
// Called by Cheap Shot - 1833 and Kidney Shot - 408
class spell_rog_prey_on_the_weak : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_ROGUE_PREY_ON_THE_WEAK_TALENT, SPELL_ROGUE_PREY_ON_THE_WEAK });
    }

    void OnApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/) const
    {
        if (Unit* caster = GetCaster())
            if (caster->HasAura(SPELL_ROGUE_PREY_ON_THE_WEAK_TALENT))
                caster->CastSpell(GetTarget(), SPELL_ROGUE_PREY_ON_THE_WEAK, true);
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_rog_prey_on_the_weak::OnApply, EFFECT_0, SPELL_AURA_MOD_STUN, AURA_EFFECT_HANDLE_REAL);
    }
};

// 470347 - Supercharger
// Adrenaline Rush and Shadow Dance supercharge EFFECT_0 combo points; a damaging finisher consumes one to act as if it spent
// EFFECT_1 (+ Forced Induction 470668's EFFECT_0) more combo points. Each supercharged point is an aura of its own on the rogue,
// the last one is consumed first.
class spell_rog_supercharger : public AuraScript
{
    static constexpr std::array<uint32, 7> SuperchargedPoints = { 470398, 470406, 470409, 470412, 470414, 470415, 470416 };

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo(SuperchargedPoints);
    }

public:
    void Charge()
    {
        std::size_t const points = GetEffect(EFFECT_0) ? std::max(GetEffect(EFFECT_0)->GetAmountAsInt(), 0) : 0;
        for (std::size_t i = 0; i < std::min(points, SuperchargedPoints.size()); ++i)
            GetUnitOwner()->CastSpell(GetUnitOwner(), SuperchargedPoints[i], CastSpellExtraArgs(TRIGGERED_FULL_MASK));
    }

    int32 Consume()
    {
        Unit* owner = GetUnitOwner();
        auto const last = std::find_if(SuperchargedPoints.rbegin(), SuperchargedPoints.rend(), [owner](uint32 spellId) { return owner->HasAura(spellId); });
        if (last == SuperchargedPoints.rend())
            return 0;
        owner->RemoveAurasDueToSpell(*last);
        int32 bonus = GetEffect(EFFECT_1) ? GetEffect(EFFECT_1)->GetAmountAsInt() : 0;
        if (AuraEffect const* forcedInduction = owner->GetAuraEffect(470668, EFFECT_0))
            bonus += forcedInduction->GetAmountAsInt();
        return bonus;
    }

    int32 Charged() const
    {
        Unit const* owner = GetUnitOwner();
        return int32(std::count_if(SuperchargedPoints.begin(), SuperchargedPoints.end(), [owner](uint32 spellId) { return owner->HasAura(spellId); }));
    }

    void Register() override { }
};

// The extra combo points a damaging finisher acts as if it spent, consuming one supercharged combo point.
static int32 ConsumeSupercharge(Unit* caster)
{
    Aura* talent = caster ? caster->GetAura(470347) : nullptr;
    spell_rog_supercharger* script = talent ? talent->GetScript<spell_rog_supercharger>() : nullptr;
    if (!script)
        return 0;
    int32 const bonus = script->Consume();
    if (bonus > 0)
        TC_LOG_DEBUG("spells.rogue", "Supercharger 470347: {} finisher +{} combo points, {} supercharged left", caster->GetName(), bonus, script->Charged());
    return bonus;
}

// Gravedigger 1265862: a Dispatch or Coup de Grace that spent at least EFFECT_0 combo points strikes its target with Scoundrel
// Strike 1265918.
static void TriggerScoundrelStrike(Unit* caster, Unit* target, int32 spentComboPoints, Spell const* triggeringSpell)
{
    AuraEffect const* gravedigger = caster->GetAuraEffect(1265862, EFFECT_0);
    if (!gravedigger || !target || !target->IsAlive() || spentComboPoints < gravedigger->GetAmount())
        return;
    caster->CastSpell(target, 1265918, CastSpellExtraArgs(TRIGGERED_FULL_MASK).SetTriggeringSpell(triggeringSpell));
    TC_LOG_DEBUG("spells.rogue", "Gravedigger 1265862: {} finisher {} at {} combo points -> Scoundrel Strike on {}", caster->GetName(),
        triggeringSpell ? triggeringSpell->GetSpellInfo()->Id : 0, spentComboPoints, target->GetName());
}

// Gravedigger 1265863: a Dispatch or Coup de Grace has EFFECT_0 percent per combo point to add a Palmed Bullets 1265931 stack; at
// its stack amount (EFFECT_0 MiscValue) the caster gains Gravedigger 1265935.
static int32 PalmedBulletsStacks()
{
    if (SpellInfo const* info = sSpellMgr->GetSpellInfo(1265931, DIFFICULTY_NONE))
        if (int32 const amount = info->GetEffect(EFFECT_0).MiscValue; amount > 0)
            return amount;
    return 6;
}

static void TriggerPalmedBullets(Unit* caster, int32 comboPoints, Spell const* triggeringSpell)
{
    AuraEffect const* gravedigger = caster->GetAuraEffect(1265863, EFFECT_0);
    if (!gravedigger || !roll_chance(gravedigger->GetAmount() * comboPoints))
        return;
    caster->CastSpell(caster, 1265931, CastSpellExtraArgs(TRIGGERED_FULL_MASK).SetTriggeringSpell(triggeringSpell));
    Aura const* bullets = caster->GetAura(1265931);
    uint8 const stacks = bullets ? bullets->GetStackAmount() : 0;
    if (stacks >= PalmedBulletsStacks() && !caster->HasAura(1265935))
        caster->CastSpell(caster, 1265935, CastSpellExtraArgs(TRIGGERED_FULL_MASK).SetTriggeringSpell(triggeringSpell));
    TC_LOG_DEBUG("spells.rogue", "Gravedigger 1265863: {} finisher {} at {} combo points, Palmed Bullets {}", caster->GetName(),
        triggeringSpell ? triggeringSpell->GetSpellInfo()->Id : 0, comboPoints, stacks);
}

// 79096 - Restless Blades
class spell_rog_restless_blades : public AuraScript
{
    // The tooltip's list: Adrenaline Rush, Between the Eyes 315341, Blade Flurry, Blade Rush 271877, Grappling Hook,
    // Keep It Rolling 381989, Killing Spree, Roll the Bones 1214909 and Sprint. Every id must exist in the client data:
    // one missing id fails Validate() and leaves the aura without its script.
    static uint32 constexpr Spells[] = { SPELL_ROGUE_ADRENALINE_RUSH, 315341, SPELL_ROGUE_BLADE_FLURRY, 271877,
        SPELL_ROGUE_GRAPPLING_HOOK, 381989, SPELL_ROGUE_KILLING_SPREE, 1214909, SPELL_ROGUE_SPRINT };

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo(Spells);
    }

    // The aura has a 100 ms proc cooldown: a hit that is no finisher must not start it.
    bool CheckProc(ProcEventInfo& eventInfo)
    {
        return IsFinisherProc(eventInfo, GetTarget());
    }

    void HandleProc(AuraEffect* aurEff, ProcEventInfo& procInfo)
    {
        if (Optional<FinisherComboPoints> comboPoints = GetFinisherComboPoints(procInfo.GetProcSpell()))
        {
            // EFFECT_0 is tenths of a second per combo point. Triple Threat 1214935 and Jackpot 1214937 (three or more Roll the
            // Bones sets) raise it by their EFFECT_3 percent, read here because the passive's amount is fixed when it is learned.
            float perComboPoint = float(aurEff->GetSpellEffectInfo().CalcBaseValue(GetTarget(), nullptr, 0, -1)) * 0.1f;
            for (uint32 set : { 1214935u, 1214937u })
                if (AuraEffect const* bonus = GetTarget()->GetAuraEffect(set, EFFECT_3))
                {
                    AddPct(perComboPoint, bonus->GetAmount());
                    break;
                }
            Milliseconds cdExtra = -duration_cast<Milliseconds>(FloatSeconds(perComboPoint * comboPoints->Effective));

            SpellHistory* history = GetTarget()->GetSpellHistory();
            for (uint32 spellId : Spells)
                history->ModifyCooldown(spellId, cdExtra, true);

            TC_LOG_DEBUG("spells.rogue", "Restless Blades 79096: {} acts for {} combo points on {}, cooldowns {} ms",
                GetTarget()->GetName(), comboPoints->Effective, procInfo.GetProcSpell()->GetSpellInfo()->Id, cdExtra.count());
        }
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_rog_restless_blades::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_rog_restless_blades::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 315508 - Roll the Bones
class spell_rog_roll_the_bones : public SpellScript
{
    static uint32 constexpr Spells[] = { SPELL_ROGUE_SKULL_AND_CROSSBONES, SPELL_ROGUE_GRAND_MELEE, SPELL_ROGUE_RUTHLESS_PRECISION,
        SPELL_ROGUE_TRUE_BEARING, SPELL_ROGUE_BURIED_TREASURE, SPELL_ROGUE_BROADSIDE };

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo(Spells);
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        int32 currentDuration = 0;
        for (uint32 spellId : Spells)
        {
            if (Aura* aura = GetCaster()->GetAura(spellId))
            {
                currentDuration = aura->GetDuration();
                GetCaster()->RemoveAura(aura);
            }
        }

        std::vector<uint32> possibleBuffs(std::begin(Spells), std::end(Spells));
        Trinity::Containers::RandomShuffle(possibleBuffs);

        // https://www.icy-veins.com/wow/outlaw-rogue-pve-dps-rotation-cooldowns-abilities
        // 1 Roll the Bones buff  : 100.0 % chance;
        // 2 Roll the Bones buffs : 19 % chance;
        // 5 Roll the Bones buffs : 1 % chance.
        int32 chance = irand(1, 100);
        int32 numBuffs = 1;
        if (chance <= 1)
            numBuffs = 5;
        else if (chance <= 20)
            numBuffs = 2;

        for (int32 i = 0; i < numBuffs; ++i)
        {
            uint32 spellId = possibleBuffs[i];
            CastSpellExtraArgs args;
            args.TriggerFlags = TRIGGERED_FULL_MASK;
            args.AddSpellMod(SPELLVALUE_DURATION, GetSpellInfo()->GetDuration() + currentDuration);
            GetCaster()->CastSpell(GetCaster(), spellId, args);
        }
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_rog_roll_the_bones::HandleDummy, EFFECT_0, SPELL_EFFECT_APPLY_AURA);
    }
};

// 1943 - Rupture
class spell_rog_rupture : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_ROGUE_VENOMOUS_WOUNDS });
    }

    void OnEffectRemoved(AuraEffect const* aurEff, AuraEffectHandleModes /*mode*/)
    {
        if (GetTargetApplication()->GetRemoveMode() != AURA_REMOVE_BY_DEATH)
            return;

        Aura* aura = GetAura();
        Unit* caster = aura->GetCaster();
        if (!caster)
            return;

        Aura* auraVenomousWounds = caster->GetAura(SPELL_ROGUE_VENOMOUS_WOUNDS);
        if (!auraVenomousWounds)
            return;

        // Venomous Wounds: the energy of the ticks the Rupture of a dying unit had left, at the rate of half the bleeds on poisoned enemies.
        using namespace RogueAssassination;
        if (aurEff->GetPeriod() <= 0)
            return;
        float bleeds = GetTarget()->HasAura(Garrote, caster->GetGUID()) ? 2.0f : 1.0f;
        for (uint32 bleed : { Garrote, Rupture })
            for (Unit const* enemy : EnemiesWith(caster, bleed))
                if (enemy != GetTarget() && IsPoisoned(enemy, caster->GetGUID()))
                    bleeds += 1.0f;
        caster->ModifyPower(POWER_ENERGY, int32(aura->GetDuration() / aurEff->GetPeriod() * VenomousWoundsEnergy(caster, bleeds / 2.0f)));
    }

    void HandleScentOfBlood(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (Unit* caster = GetCaster())
            RogueAssassination::UpdateScentOfBlood(caster);
    }

    void Register() override
    {
        OnEffectRemove += AuraEffectRemoveFn(spell_rog_rupture::OnEffectRemoved, EFFECT_0, SPELL_AURA_PERIODIC_DAMAGE, AURA_EFFECT_HANDLE_REAL);
        AfterEffectApply += AuraEffectApplyFn(spell_rog_rupture::HandleScentOfBlood, EFFECT_0, SPELL_AURA_PERIODIC_DAMAGE, AURA_EFFECT_HANDLE_REAL_OR_REAPPLY_MASK);
        AfterEffectRemove += AuraEffectRemoveFn(spell_rog_rupture::HandleScentOfBlood, EFFECT_0, SPELL_AURA_PERIODIC_DAMAGE, AURA_EFFECT_HANDLE_REAL);
    }
};

// 14161 - Ruthlessness
// EFFECT_0's PointsPerResource percent per combo point to grant a combo point; the part above 100 percent rolls for a second.
class spell_rog_ruthlessness : public AuraScript
{
    bool CheckProc(ProcEventInfo& eventInfo)
    {
        return IsFinisherProc(eventInfo, GetTarget());
    }

    void HandleProc(AuraEffect* aurEff, ProcEventInfo& procInfo)
    {
        Unit* target = GetTarget();

        Optional<FinisherComboPoints> comboPoints = GetFinisherComboPoints(procInfo.GetProcSpell());
        if (!comboPoints || comboPoints->WithoutFree <= 0)
            return;
        float const chance = aurEff->GetSpellEffectInfo().PointsPerResource * comboPoints->WithoutFree;
        int32 granted = chance >= 100.0f ? 1 : 0;
        if (roll_chance(chance - granted * 100.0f))
            ++granted;
        if (granted)
            target->ModifyPower(POWER_COMBO_POINTS, granted);
        TC_LOG_DEBUG("spells.rogue", "Ruthlessness 14161: {} spell {} for {} combo points ({:.0f}%), +{}", target->GetName(),
            procInfo.GetSpellInfo()->Id, comboPoints->WithoutFree, chance, granted);
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_rog_ruthlessness::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_rog_ruthlessness::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 185438 - Shadowstrike
class spell_rog_shadowstrike : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_ROGUE_PREMEDITATION_AURA, SPELL_ROGUE_SLICE_AND_DICE, SPELL_ROGUE_PREMEDITATION_PASSIVE })
            && ValidateSpellEffect({ { SPELL_ROGUE_PREMEDITATION_PASSIVE, EFFECT_0 } });
    }

    SpellCastResult HandleCheckCast()
    {
        // Because the premeditation aura is removed when we're out of stealth,
        // when we reach HandleEnergize the aura won't be there, even if it was when player launched the spell
        _hasPremeditationAura = GetCaster()->HasAura(SPELL_ROGUE_PREMEDITATION_AURA);
        return SPELL_FAILED_SUCCESS;
    }

    void HandleEnergize(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        if (_hasPremeditationAura)
        {
            if (caster->HasAura(SPELL_ROGUE_SLICE_AND_DICE))
                if (Aura* premeditationPassive = caster->GetAura(SPELL_ROGUE_PREMEDITATION_PASSIVE))
                    if (AuraEffect const* auraEff = premeditationPassive->GetEffect(EFFECT_1))
                        SetHitDamage(GetHitDamage() + auraEff->GetAmountAsInt());

            // Grant 10 seconds of slice and dice
            int32 duration = sSpellMgr->AssertSpellInfo(SPELL_ROGUE_PREMEDITATION_PASSIVE, DIFFICULTY_NONE)->GetEffect(EFFECT_0).CalcValueAsInt(GetCaster());

            CastSpellExtraArgs args;
            args.TriggerFlags = TRIGGERED_FULL_MASK;
            args.AddSpellMod(SPELLVALUE_DURATION, duration * IN_MILLISECONDS);
            caster->CastSpell(caster, SPELL_ROGUE_SLICE_AND_DICE, args);
        }
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_rog_shadowstrike::HandleCheckCast);
        OnEffectHitTarget += SpellEffectFn(spell_rog_shadowstrike::HandleEnergize, EFFECT_1, SPELL_EFFECT_ENERGIZE);
    }

private:
    bool _hasPremeditationAura = false;
};

// 8676 - Ambush, 185438 - Shadowstrike
// Both are allowed in Stealth, so that their cast does not end it, and Stealth's proc flags have no melee ability: the strike itself ends it.
class spell_rog_strike_ends_stealth : public SpellScript
{
    void HandleAfterHit()
    {
        if (GetHitUnit() && GetHitUnit() != GetCaster())
            GetCaster()->RemoveAurasDueToSpell(SPELL_ROGUE_STEALTH);
    }

    void Register() override
    {
        AfterHit += SpellHitFn(spell_rog_strike_ends_stealth::HandleAfterHit);
    }
};

// Called by 1784 - Stealth and 185313 - Shadow Dance
class spell_rog_shadow_focus : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_ROGUE_SHADOW_FOCUS, SPELL_ROGUE_SHADOW_FOCUS_EFFECT });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_ROGUE_SHADOW_FOCUS);
    }

    void HandleEffectApply(AuraEffect const* aurEff, AuraEffectHandleModes /*mode*/)
    {
        GetTarget()->CastSpell(GetTarget(), SPELL_ROGUE_SHADOW_FOCUS_EFFECT, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringAura = aurEff
        });
    }

    void HandleEffectRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        GetTarget()->RemoveAurasDueToSpell(SPELL_ROGUE_SHADOW_FOCUS_EFFECT);
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_rog_shadow_focus::HandleEffectApply, EFFECT_1, SPELL_AURA_ANY, AURA_EFFECT_HANDLE_REAL);
        AfterEffectRemove += AuraEffectRemoveFn(spell_rog_shadow_focus::HandleEffectRemove, EFFECT_1, SPELL_AURA_ANY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 257505 - Shot in the Dark (attached to 1784 - Stealth and 185313 - Shadow Dance)
class spell_rog_shot_in_the_dark : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_ROGUE_SHOT_IN_THE_DARK_TALENT, SPELL_ROGUE_SHOT_IN_THE_DARK_BUFF });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_ROGUE_SHOT_IN_THE_DARK_TALENT);
    }

    void HandleAfterCast() const
    {
        Unit* caster = GetCaster();
        caster->CastSpell(caster, SPELL_ROGUE_SHOT_IN_THE_DARK_BUFF, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell()
        });
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_rog_shot_in_the_dark::HandleAfterCast);
    }
};

// 257506 - Shot in the Dark (attached to 185422 - Shadow Dance and 158185 - Stealth)
class spell_rog_shot_in_the_dark_buff : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_ROGUE_SHOT_IN_THE_DARK_BUFF });
    }

    void HandleEffectRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/) const
    {
        GetTarget()->RemoveAurasDueToSpell(SPELL_ROGUE_SHOT_IN_THE_DARK_BUFF);
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_rog_shot_in_the_dark_buff::HandleEffectRemove, EFFECT_0, SPELL_AURA_ANY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 197835 - Shuriken Storm
class spell_rog_shuriken_storm : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo ({ SPELL_ROGUE_SHURIKEN_STORM_ENERGIZE });
    }

    void HandleEnergize(SpellEffIndex effIndex) const
    {
        GetCaster()->CastSpell(GetCaster(), SPELL_ROGUE_SHURIKEN_STORM_ENERGIZE, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell(),
            .SpellValueOverrides = { { SPELLVALUE_BASE_POINT0, static_cast<SpellEffectValue>(GetUnitTargetCountForEffect(effIndex))  } }
        });
    }

    void Register() override
    {
        OnEffectHit += SpellEffectFn(spell_rog_shuriken_storm::HandleEnergize, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 277925 - Shuriken Tornado
class spell_rog_shuriken_tornado : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_ROGUE_SHURIKEN_STORM_DAMAGE });
    }

    void HandlePeriodicEffect(AuraEffect const* aurEff) const
    {
        GetTarget()->CastSpell(nullptr, SPELL_ROGUE_SHURIKEN_STORM_DAMAGE, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_GCD | TRIGGERED_IGNORE_POWER_COST | TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringAura = aurEff
        });
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_rog_shuriken_tornado::HandlePeriodicEffect, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL);
    }
};

// Called by 1856 - Vanish
class spell_rog_soothing_darkness : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_ROGUE_SOOTHING_DARKNESS_TALENT, SPELL_ROGUE_SOOTHING_DARKNESS_HEAL });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_ROGUE_SOOTHING_DARKNESS_TALENT);
    }

    void Heal() const
    {
        GetCaster()->CastSpell(GetCaster(), SPELL_ROGUE_SOOTHING_DARKNESS_HEAL, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell()
        });
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_rog_soothing_darkness::Heal);
    }
};

// 1784 - Stealth
class spell_rog_stealth : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo(
        {
            SPELL_ROGUE_SANCTUARY,
            SPELL_ROGUE_STEALTH_STEALTH_AURA,
            SPELL_ROGUE_STEALTH_SHAPESHIFT_AURA
        });
    }

    void HandleEffectApply(AuraEffect const* aurEff, AuraEffectHandleModes /*mode*/)
    {
        Unit* target = GetTarget();

        target->CastSpell(target, SPELL_ROGUE_SANCTUARY, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringAura = aurEff
        });
        target->CastSpell(target, SPELL_ROGUE_STEALTH_STEALTH_AURA, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringAura = aurEff
        });
        target->CastSpell(target, SPELL_ROGUE_STEALTH_SHAPESHIFT_AURA, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringAura = aurEff
        });
    }

    void HandleEffectRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        Unit* target = GetTarget();

        target->RemoveAurasDueToSpell(SPELL_ROGUE_STEALTH_STEALTH_AURA);
        if (!target->HasAura(SPELL_ROGUE_SHADOW_DANCE))
            target->RemoveAurasDueToSpell(SPELL_ROGUE_STEALTH_SHAPESHIFT_AURA);
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_rog_stealth::HandleEffectApply, EFFECT_1, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
        AfterEffectRemove += AuraEffectRemoveFn(spell_rog_stealth::HandleEffectRemove, EFFECT_1, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 381988 - Swift Slasher
class spell_rog_swift_slasher : public AuraScript
{
    void CalcAmount(AuraEffect const* /*aurEff*/, SpellEffectValue& amount, bool const& /*canBeRecalculated*/) const
    {
        if (AuraEffect const* amountHolder = GetEffect(EFFECT_1))
            amount = CalculatePct((1.0f / GetUnitOwner()->m_unitData->ModHasteRegen - 1.0f) * 100.0f, amountHolder->GetAmount());
    }

    void UpdatePeriodic(AuraEffect const* aurEff) const
    {
        if (AuraEffect* bonus = GetEffect(EFFECT_0))
            bonus->RecalculateAmount(aurEff);

        if (AuraEffect* sliceAndDice = GetUnitOwner()->GetAuraEffect(SPELL_ROGUE_SLICE_AND_DICE, EFFECT_0))
            sliceAndDice->RecalculateAmount(aurEff);
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_rog_swift_slasher::CalcAmount, EFFECT_0, SPELL_AURA_ADD_FLAT_MODIFIER);
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_rog_swift_slasher::UpdatePeriodic, EFFECT_1, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 212283 - Symbols of Death
class spell_rog_symbols_of_death : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_ROGUE_SYMBOLS_OF_DEATH_RANK2, SPELL_ROGUE_SYMBOLS_OF_DEATH_CRIT_AURA });
    }

    void HandleEffectHitTarget(SpellEffIndex /*effIndex*/)
    {
        if (GetCaster()->HasAura(SPELL_ROGUE_SYMBOLS_OF_DEATH_RANK2))
            GetCaster()->CastSpell(GetCaster(), SPELL_ROGUE_SYMBOLS_OF_DEATH_CRIT_AURA, true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_rog_symbols_of_death::HandleEffectHitTarget, EFFECT_0, SPELL_EFFECT_APPLY_AURA);
    }
};

// 57934, 1224098 (So Tricky 441403) - Tricks of the Trade
class spell_rog_tricks_of_the_trade_aura : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_ROGUE_TRICKS_OF_THE_TRADE_PROC });
    }

    void OnRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (GetTargetApplication()->GetRemoveMode() != AURA_REMOVE_BY_DEFAULT || !GetTarget()->HasAura(SPELL_ROGUE_TRICKS_OF_THE_TRADE_PROC))
            GetTarget()->GetThreatManager().UnregisterRedirectThreat(GetId());
    }

    void HandleProc(AuraEffect* aurEff, ProcEventInfo& /*eventInfo*/)
    {
        PreventDefaultAction();

        Unit* rogue = GetTarget();
        if (Unit* target = ObjectAccessor::GetUnit(*rogue, _redirectTarget))
        {
            rogue->CastSpell(rogue, SPELL_ROGUE_TRICKS_OF_THE_TRADE_PROC, aurEff);
            // the target's mark ends with the rogue's
            if (target != rogue)
                target->RemoveAurasDueToSpell(GetId(), rogue->GetGUID());
        }
        Remove(AURA_REMOVE_BY_DEFAULT);
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_rog_tricks_of_the_trade_aura::OnRemove, EFFECT_1, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
        OnEffectProc += AuraEffectProcFn(spell_rog_tricks_of_the_trade_aura::HandleProc, EFFECT_1, SPELL_AURA_DUMMY);
    }

    ObjectGuid _redirectTarget;
public:
    void SetRedirectTarget(ObjectGuid guid) { _redirectTarget = guid; }
};

// 57934 - Tricks of the Trade
class spell_rog_tricks_of_the_trade : public SpellScript
{
    void DoAfterHit()
    {
        if (Aura* aura = GetHitAura())
            if (spell_rog_tricks_of_the_trade_aura* script = aura->GetScript<spell_rog_tricks_of_the_trade_aura>())
            {
                if (Unit* explTarget = GetExplTargetUnit())
                    script->SetRedirectTarget(explTarget->GetGUID());
                else
                    script->SetRedirectTarget(ObjectGuid::Empty);
            }
    }

    void Register() override
    {
        AfterHit += SpellHitFn(spell_rog_tricks_of_the_trade::DoAfterHit);
    }
};

// 59628 - Tricks of the Trade (Proc)
class spell_rog_tricks_of_the_trade_proc : public AuraScript
{
    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        for (uint32 tricks : { uint32(SPELL_ROGUE_TRICKS_OF_THE_TRADE), 1224098u })
            GetTarget()->GetThreatManager().UnregisterRedirectThreat(tricks);
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_rog_tricks_of_the_trade_proc::HandleRemove, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 198020 - Turn the Tables (PvP Talent)
class spell_rog_turn_the_tables : public AuraScript
{
    bool CheckForStun(AuraEffect const* /*aurEff*/, ProcEventInfo& eventInfo)
    {
        return eventInfo.GetProcSpell() && eventInfo.GetProcSpell()->GetSpellInfo()->HasAura(SPELL_AURA_MOD_STUN);
    }

    void Register() override
    {
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_rog_turn_the_tables::CheckForStun, EFFECT_0, SPELL_AURA_PROC_TRIGGER_SPELL);
    }
};

// 198023 - Turn the Tables (periodic)
class spell_rog_turn_the_tables_periodic_check : public AuraScript
{
    bool Validate(SpellInfo const*) override
    {
        return ValidateSpellInfo({ SPELL_ROGUE_TURN_THE_TABLES_BUFF });
    }

    void CheckForStun(AuraEffect const* aurEff)
    {
        Unit* target = GetTarget();
        if (!target->HasAuraType(SPELL_AURA_MOD_STUN))
        {
            target->CastSpell(target, SPELL_ROGUE_TURN_THE_TABLES_BUFF, aurEff);
            PreventDefaultAction();
            Remove();
        }
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_rog_turn_the_tables_periodic_check::CheckForStun, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 1856 - Vanish - SPELL_ROGUE_VANISH
class spell_rog_vanish : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_ROGUE_VANISH_AURA, SPELL_ROGUE_STEALTH_SHAPESHIFT_AURA });
    }

    void OnLaunchTarget(SpellEffIndex effIndex)
    {
        PreventHitDefaultEffect(effIndex);

        Unit* target = GetHitUnit();

        target->RemoveAurasByType(SPELL_AURA_MOD_STALKED);
        // "Also breaks movement impairing effects."
        target->RemoveMovementImpairingAuras(true);
        if (target->GetTypeId() != TYPEID_PLAYER)
            return;

        if (target->HasAura(SPELL_ROGUE_VANISH_AURA))
            return;

        target->CastSpell(target, SPELL_ROGUE_VANISH_AURA, TRIGGERED_FULL_MASK);
        target->CastSpell(target, SPELL_ROGUE_STEALTH_SHAPESHIFT_AURA, TRIGGERED_FULL_MASK);
    }

    void Register() override
    {
        OnEffectLaunchTarget += SpellEffectFn(spell_rog_vanish::OnLaunchTarget, EFFECT_1, SPELL_EFFECT_TRIGGER_SPELL);
    }
};

// 11327 - Vanish
class spell_rog_vanish_aura : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_ROGUE_STEALTH });
    }

    void HandleEffectRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        // An attack out of Vanish ends the stealth.
        if (GetTargetApplication()->GetRemoveMode() != AURA_REMOVE_BY_EXPIRE)
            return;
        GetTarget()->CastSpell(GetTarget(), SPELL_ROGUE_STEALTH, TRIGGERED_FULL_MASK);
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_rog_vanish_aura::HandleEffectRemove, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 79134 - Venomous Wounds
// A tick of Garrote or Rupture on a poisoned target; the energy is shared by the same bleed on every poisoned enemy, and its fractions are kept.
class spell_rog_venomous_wounds : public AuraScript
{
    bool CheckProc(ProcEventInfo& eventInfo)
    {
        return eventInfo.GetSpellInfo() && eventInfo.GetActionTarget() && RogueAssassination::IsPoisoned(eventInfo.GetActionTarget(), GetTarget()->GetGUID());
    }

    void HandleProc(AuraEffect* /*aurEff*/, ProcEventInfo& eventInfo)
    {
        using namespace RogueAssassination;
        Unit* rogue = GetTarget();
        std::vector<Unit*> const enemies = EnemiesWith(rogue, eventInfo.GetSpellInfo()->Id);
        _energy += VenomousWoundsEnergy(rogue, float(std::ranges::count_if(enemies, [rogue](Unit const* enemy) { return IsPoisoned(enemy, rogue->GetGUID()); })));
        int32 const energy = int32(_energy);
        _energy -= energy;
        if (energy > 0)
            rogue->ModifyPower(POWER_ENERGY, energy);
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_rog_venomous_wounds::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_rog_venomous_wounds::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }

    float _energy = 0.0f;
};

// 2098 - Dispatch
// 315341 - Between the Eyes
// The damage effect's value is the per combo point amount: the finisher multiplies it by the combo points it spends.
// A Dispatch cast with the Outlaw 12.1 class set 4-piece's 1301405 deals damage as if it spent the maximum combo points.
// Ace Up Your Sleeve 381828: a Between the Eyes hit has EFFECT_0 percent per combo point spent to grant 394120's combo
// points and reset its cooldown.
// Gravedigger 1265863: a Dispatch hit has EFFECT_0 percent per combo point spent to add a Palmed Bullets 1265931 stack; at
// its stack amount (EFFECT_0 MiscValue, SPELL_AURA_TRIGGER_SPELL_ON_STACK_AMOUNT) the caster gains Gravedigger 1265935,
// which makes the next Between the Eyes free. That Between the Eyes deals damage for the combo points held, grants
// 1279356's combo points, resets its cooldown and spends the stacks.
// Gravedigger 1265861: a Between the Eyes hit has EFFECT_0 percent to apply a second stack of its damage bonus.
// Cut to the Chase 51667: Dispatch grants Slice and Dice for the combo points it spends.
class spell_rog_finisher_combo_point_damage : public SpellScript
{
    static constexpr uint32 FreeDispatch = 1301405;
    static constexpr uint32 Dispatch = 2098;
    static constexpr uint32 BetweenTheEyes = 315341;
    static constexpr uint32 AceUpYourSleeve = 381828;
    static constexpr uint32 AceUpYourSleeveEnergize = 394120;
    static constexpr uint32 PalmedBullets = 1265931;
    static constexpr uint32 GravediggerBuff = 1265935;
    static constexpr uint32 GravediggerEnergize = 1279356;
    static constexpr uint32 GravediggerDoubleStack = 1265861;

    void HandleBeforeCast()
    {
        Unit* caster = GetCaster();
        _maxComboPoints = GetSpellInfo()->Id == Dispatch && caster->HasAura(FreeDispatch);
        if (_maxComboPoints)
            TC_LOG_INFO("spells.cast", "TierSet: Outlaw 4pc {} free Dispatch at {} combo points", caster->GetName(), caster->GetMaxPower(POWER_COMBO_POINTS));
        _gravediggerComboPoints = 0;
        if (GetSpellInfo()->Id == BetweenTheEyes && caster->HasAura(GravediggerBuff))
            _gravediggerComboPoints = caster->GetPower(POWER_COMBO_POINTS);
        _superchargeBonus = (GetSpellInfo()->Id == Dispatch || GetSpellInfo()->Id == BetweenTheEyes) ? ConsumeSupercharge(caster) : 0;
        GetSpell()->m_customArg = FinisherComboPoints{ .Effective = EffectiveComboPoints(),
            .WithoutFree = _maxComboPoints ? _superchargeBonus : EffectiveComboPoints() };
    }

    int32 SpentComboPoints() const
    {
        if (_gravediggerComboPoints > 0)
            return _gravediggerComboPoints;
        return GetSpell()->GetPowerTypeCostAmount(POWER_COMBO_POINTS).value_or(0);
    }

    int32 EffectiveComboPoints() const
    {
        return (_maxComboPoints ? GetCaster()->GetMaxPower(POWER_COMBO_POINTS) : SpentComboPoints()) + _superchargeBonus;
    }

    void CalculateDamage(SpellEffectInfo const& /*spellEffectInfo*/, Unit* /*victim*/, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
    {
        pctMod *= std::max(1, EffectiveComboPoints());
    }

    // The damage bonus aura lands on the caster: its hit is the one that can add the second stack. Each cast is its own
    // stack with its own combo point duration ("multiple instances of this bonus can overlap": SpellMgr gives 315341
    // separate stack durations). A supercharged combo point's bonus counts for the duration as it does for the damage, past
    // the duration's own maximum. Adding a stack sets the duration without combo points, so the cast's duration is set last.
    void HandleBonusStack()
    {
        Unit* caster = GetCaster();
        if (GetSpellInfo()->Id != BetweenTheEyes || GetHitUnit() != caster)
            return;
        Aura* bonus = caster->GetAura(BetweenTheEyes, caster->GetGUID());
        SpellDurationEntry const* durationEntry = GetSpellInfo()->DurationEntry;
        if (!bonus || !durationEntry)
            return;
        AuraEffect const* twoStacks = caster->GetAuraEffect(GravediggerDoubleStack, EFFECT_0);
        bool const second = twoStacks && roll_chance(twoStacks->GetAmount());
        if (second)
            bonus->ModStackAmount(1);
        int32 const duration = GetSpellInfo()->GetDuration() + durationEntry->DurationPerResource * EffectiveComboPoints();
        bonus->SetMaxDuration(duration);
        bonus->SetDuration(duration);
        TC_LOG_DEBUG("spells.rogue", "Between the Eyes 315341: {} spent {} combo points (+{} supercharged), {} for {} ms, bonus {} stacks, {} ms left [{} ms]",
            caster->GetName(), SpentComboPoints(), _superchargeBonus, second ? "2 stacks" : "1 stack", duration, bonus->GetStackAmount(), bonus->GetDuration(), GameTime::GetGameTimeMS());
    }

    void HandleAfterHit()
    {
        HandleBonusStack();
        if (_hitHandled || GetHitUnit() == GetCaster())
            return;
        _hitHandled = true;

        Unit* caster = GetCaster();
        int32 const spent = SpentComboPoints();
        if (GetSpellInfo()->Id == BetweenTheEyes)
        {
            if (AuraEffect const* ace = caster->GetAuraEffect(AceUpYourSleeve, EFFECT_0))
            {
                // The chance counts a supercharged combo point's bonus, as the finisher's damage does.
                if (roll_chance(ace->GetAmount() * (spent + _superchargeBonus)))
                {
                    caster->CastSpell(caster, AceUpYourSleeveEnergize, CastSpellExtraArgs(TRIGGERED_FULL_MASK).SetTriggeringSpell(GetSpell()));
                    caster->GetSpellHistory()->ResetCooldown(BetweenTheEyes, true);
                    TC_LOG_DEBUG("spells.rogue", "Ace Up Your Sleeve 381828: {} Between the Eyes at {} combo points resets its cooldown", caster->GetName(), spent);
                }
            }

            if (_gravediggerComboPoints > 0 || caster->HasAura(GravediggerBuff))
            {
                caster->CastSpell(caster, GravediggerEnergize, CastSpellExtraArgs(TRIGGERED_FULL_MASK).SetTriggeringSpell(GetSpell()));
                caster->GetSpellHistory()->ResetCooldown(BetweenTheEyes, true);
                if (Aura* bullets = caster->GetAura(PalmedBullets))
                    bullets->ModStackAmount(-PalmedBulletsStacks(), AURA_REMOVE_BY_EXPIRE);
                caster->RemoveAurasDueToSpell(GravediggerBuff);
                TC_LOG_DEBUG("spells.rogue", "Gravedigger 1265863: {} free Between the Eyes at {} combo points", caster->GetName(), spent);
            }
        }
        else if (GetSpellInfo()->Id == Dispatch)
        {
            TriggerScoundrelStrike(caster, GetHitUnit(), EffectiveComboPoints(), GetSpell());
            TriggerPalmedBullets(caster, EffectiveComboPoints(), GetSpell());
        }
    }

    // Cut to the Chase 51667: Dispatch grants Slice and Dice for the combo points it spends.
    void HandleAfterCast()
    {
        if (GetSpellInfo()->Id != Dispatch)
            return;
        TriggerCutToTheChase(GetCaster(), GetSpell(), EffectiveComboPoints());
    }

    void Register() override
    {
        BeforeCast += SpellCastFn(spell_rog_finisher_combo_point_damage::HandleBeforeCast);
        CalcDamage += SpellCalcDamageFn(spell_rog_finisher_combo_point_damage::CalculateDamage);
        AfterHit += SpellHitFn(spell_rog_finisher_combo_point_damage::HandleAfterHit);
        AfterCast += SpellCastFn(spell_rog_finisher_combo_point_damage::HandleAfterCast);
    }

    bool _maxComboPoints = false;
    int32 _gravediggerComboPoints = 0;
    int32 _superchargeBonus = 0;
    bool _hitHandled = false;
};

namespace RollTheBonesSets
{
    // One of a Kind, Double Trouble, Triple Threat, Jackpot: the set auras of the 1214909 roll, lowest first.
    static constexpr std::array<uint32, 4> Sets = { 1214933, 1214934, 1214935, 1214937 };
    static constexpr uint32 SleightOfHand = 381839;
    static constexpr uint32 LoadedDiceBuff = 256171;
}

// 1214909 - Roll the Bones
// "Roll the dice of fate, providing a combat enhancement of random power": the roll lands on one of four set auras with
// 56/28/12/4 percent odds, Sleight of Hand scaling the odds of the upper three by its EFFECT_0 percent; the Loaded Dice
// buff from Adrenaline Rush raises the result by one level and is consumed. A new roll replaces the current set and keeps
// its remaining time on top of the new duration.
class spell_rog_roll_the_bones_sets : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ RollTheBonesSets::Sets[0], RollTheBonesSets::Sets[1], RollTheBonesSets::Sets[2], RollTheBonesSets::Sets[3] });
    }

    void HandleRoll(SpellEffIndex /*effIndex*/) const
    {
        Unit* caster = GetCaster();
        int32 remaining = 0;
        for (uint32 setId : RollTheBonesSets::Sets)
        {
            if (Aura* set = caster->GetAura(setId))
            {
                remaining = std::max(remaining, set->GetDuration());
                caster->RemoveAura(set);
            }
        }

        // 56/28/12/4 percent for one to four (SimulationCraft's random_roll from mass log analysis); Sleight of Hand raises
        // the odds of results 2-4 by its EFFECT_0 percent of their own value and lowers result 1 by the same total
        std::array<float, 4> odds = { 56.0f, 28.0f, 12.0f, 4.0f };
        if (AuraEffect const* sleight = caster->GetAuraEffect(RollTheBonesSets::SleightOfHand, EFFECT_0))
        {
            for (std::size_t i = 1; i < odds.size(); ++i)
            {
                float const shift = odds[i] * sleight->GetAmountAsInt() / 100.0f;
                odds[i] += shift;
                odds[0] -= shift;
            }
        }
        float const roll = frand(0.0f, 100.0f);
        uint32 level = 1;
        for (float aggregate = odds[0]; level < odds.size() && roll >= aggregate; ++level)
            aggregate += odds[level];
        if (caster->HasAura(RollTheBonesSets::LoadedDiceBuff))
        {
            ++level;
            caster->RemoveAurasDueToSpell(RollTheBonesSets::LoadedDiceBuff);
        }
        level = std::min<uint32>(level, RollTheBonesSets::Sets.size());

        CastSpellExtraArgs args(TRIGGERED_FULL_MASK);
        args.AddSpellMod(SPELLVALUE_DURATION, GetSpellInfo()->GetMaxDuration() + remaining);
        caster->CastSpell(caster, RollTheBonesSets::Sets[level - 1], args);
        TC_LOG_INFO("spells.cast", "RogueOutlaw: Roll the Bones 1214909 of {} rolled set {} ({})", caster->GetName(), level,
            RollTheBonesSets::Sets[level - 1]);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_rog_roll_the_bones_sets::HandleRoll, EFFECT_0, SPELL_EFFECT_APPLY_AURA);
    }
};

// 381989 - Keep It Rolling
// "Increase the remaining duration of your active Roll the Bones combat enhancement by ${$s1/1000} sec": the set aura and the aura of the
// roll itself.
class spell_rog_keep_it_rolling : public SpellScript
{
    static constexpr uint32 RollTheBones = 1214909;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ RollTheBones, RollTheBonesSets::Sets[0], RollTheBonesSets::Sets[1], RollTheBonesSets::Sets[2], RollTheBonesSets::Sets[3] });
    }

    void HandleDummy(SpellEffIndex /*effIndex*/) const
    {
        Unit* caster = GetCaster();
        auto const extend = [&](uint32 spellId)
        {
            Aura* const aura = caster->GetAura(spellId, caster->GetGUID());
            if (!aura || aura->IsPermanent())
                return;
            int32 const duration = aura->GetDuration() + GetEffectValueAsInt();
            aura->SetMaxDuration(std::max(duration, aura->GetMaxDuration()));
            aura->SetDuration(duration);
        };
        extend(RollTheBones);
        for (uint32 setId : RollTheBonesSets::Sets)
            extend(setId);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_rog_keep_it_rolling::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

namespace OutlawOpportunity
{
    static constexpr uint32 OpportunityTalent = 279876;
    static constexpr uint32 OpportunityBuff = 195627;
    static constexpr uint32 SinisterStrikeExtra = 197834;
    static constexpr uint32 PistolShot = 185763;
    static constexpr uint32 FanTheHammer = 381846;
    static constexpr uint32 QuickDraw = 196938;
    static constexpr uint32 QuickDrawEnergize = 1254567;
}

// 193315 - Sinister Strike
// Opportunity 279876: "Sinister Strike has a $s1% chance to hit an additional time and grant Opportunity." A Roll the Bones set
// adds its EFFECT_0 to the chance. The extra strike is 197834; Opportunity 195627 gains one charge plus Fan the Hammer's
// EFFECT_0 additional charges, capped at Fan the Hammer's EFFECT_1 + 1.
class spell_rog_sinister_strike_opportunity : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ OutlawOpportunity::OpportunityBuff, OutlawOpportunity::SinisterStrikeExtra });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(OutlawOpportunity::OpportunityTalent);
    }

    void HandleHit(SpellEffIndex /*effIndex*/) const
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        if (!target || GetHitUnit() != GetExplTargetUnit())
            return;

        AuraEffect const* talent = caster->GetAuraEffect(OutlawOpportunity::OpportunityTalent, EFFECT_0);
        if (!talent)
            return;
        int32 chance = talent->GetAmountAsInt();
        for (uint32 setId : RollTheBonesSets::Sets)
            if (AuraEffect const* set = caster->GetAuraEffect(setId, EFFECT_0))
                chance += set->GetAmountAsInt();
        if (!roll_chance(chance))
            return;

        caster->CastSpell(target, OutlawOpportunity::SinisterStrikeExtra, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringSpell = GetSpell()
        });

        uint8 gain = 1;
        uint8 maxCharges = 1;
        if (AuraEffect const* fan = caster->GetAuraEffect(OutlawOpportunity::FanTheHammer, EFFECT_0))
        {
            gain += uint8(std::max(0, fan->GetAmountAsInt()));
            if (AuraEffect const* fanCap = caster->GetAuraEffect(OutlawOpportunity::FanTheHammer, EFFECT_1))
                maxCharges = uint8(std::max(1, fanCap->GetAmountAsInt() + 1));
        }

        uint8 current = 0;
        if (Aura const* existing = caster->GetAura(OutlawOpportunity::OpportunityBuff))
            current = existing->GetCharges();
        else
            caster->CastSpell(caster, OutlawOpportunity::OpportunityBuff, CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK });

        if (Aura* buff = caster->GetAura(OutlawOpportunity::OpportunityBuff))
        {
            buff->SetCharges(std::min<uint8>(maxCharges, current + gain));
            buff->RefreshDuration();
            TC_LOG_INFO("spells.cast", "RogueOutlaw: Opportunity 195627 of {} now {} charges (Sinister Strike)", caster->GetName(), buff->GetCharges());
        }
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_rog_sinister_strike_opportunity::HandleHit, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 195627 - Opportunity
// The charges are spent by the Pistol Shot script, not by the proc system.
class spell_rog_opportunity_buff : public AuraScript
{
    bool CheckProc(ProcEventInfo& /*eventInfo*/) const
    {
        return false;
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_rog_opportunity_buff::CheckProc);
    }
};

// 185763 - Pistol Shot
// With Opportunity up, the cast spends one charge plus up to Fan the Hammer's EFFECT_0 more, each extra charge firing one
// more triggered Pistol Shot that deals Fan the Hammer's EFFECT_2 percent less damage. Quick Draw gives 1254567's combo
// point per charge spent.
class spell_rog_pistol_shot_opportunity : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ OutlawOpportunity::OpportunityBuff, OutlawOpportunity::QuickDrawEnergize });
    }

    void CalculateDamage(SpellEffectInfo const& /*spellEffectInfo*/, Unit* /*victim*/, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
    {
        if (!GetSpell()->IsTriggered())
            return;
        if (AuraEffect const* fan = GetCaster()->GetAuraEffect(OutlawOpportunity::FanTheHammer, EFFECT_2))
            pctMod *= std::max(0.0f, 1.0f - fan->GetAmountAsInt() / 100.0f);
    }

    void HandleAfterCast() const
    {
        if (GetSpell()->IsTriggered())
            return;

        Unit* caster = GetCaster();
        Aura* buff = caster->GetAura(OutlawOpportunity::OpportunityBuff);
        if (!buff)
            return;

        uint8 const available = std::max<uint8>(uint8(1), buff->GetCharges());
        uint8 extra = 0;
        if (AuraEffect const* fan = caster->GetAuraEffect(OutlawOpportunity::FanTheHammer, EFFECT_0))
            extra = uint8(std::min<int32>(std::max(0, fan->GetAmountAsInt()), available - 1));

        Unit* target = GetExplTargetUnit();
        for (uint8 i = 0; i < extra && target; ++i)
            caster->CastSpell(target, OutlawOpportunity::PistolShot, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_FULL_MASK,
                .TriggeringSpell = GetSpell()
            });

        uint8 const spent = 1 + extra;
        if (caster->HasAura(OutlawOpportunity::QuickDraw))
            for (uint8 i = 0; i < spent; ++i)
                caster->CastSpell(caster, OutlawOpportunity::QuickDrawEnergize, CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK });

        TC_LOG_INFO("spells.cast", "RogueOutlaw: Pistol Shot of {} spent {} of {} Opportunity charges ({} extra shots)", caster->GetName(), spent,
            available, extra);
        if (spent >= buff->GetCharges())
            buff->Remove();
        else
            buff->SetCharges(buff->GetCharges() - spent);
    }

    void Register() override
    {
        CalcDamage += SpellCalcDamageFn(spell_rog_pistol_shot_opportunity::CalculateDamage);
        AfterCast += SpellCastFn(spell_rog_pistol_shot_opportunity::HandleAfterCast);
    }
};

// 1296589 - Outlaw 12.1 class set 4-piece: the spell_proc row limits the proc to Sinister Strike and Ambush at effect 0
// percent; the triggered 1301405 makes the next Dispatch free.
class spell_rog_outlaw_tier_set_4pc : public AuraScript
{
    void HandleProc(AuraEffect const* /*aurEff*/, ProcEventInfo& eventInfo) const
    {
        TC_LOG_INFO("spells.cast", "TierSet: Outlaw 4pc {} spell {} granted a free Dispatch", GetTarget()->GetName(),
            eventInfo.GetSpellInfo() ? eventInfo.GetSpellInfo()->Id : 0);
    }

    void Register() override
    {
        AfterEffectProc += AuraEffectProcFn(spell_rog_outlaw_tier_set_4pc::HandleProc, EFFECT_0, SPELL_AURA_PROC_TRIGGER_SPELL);
    }
};

// 441146 - Unseen Blade
// Holds Disorienting Strikes' strikes of Unseen Blade that ignore its cooldown: Killing Spree grants them, they end with
// the talent aura.
class spell_rog_unseen_blade : public AuraScript
{
public:
    void GrantFreeStrikes(int32 count) { _freeStrikes = std::max(0, count); }

    bool TakeFreeStrike()
    {
        if (_freeStrikes <= 0)
            return false;
        --_freeStrikes;
        return true;
    }

    void Register() override { }

private:
    int32 _freeStrikes = 0;
};

namespace RogueTrickster
{
    static constexpr uint32 UnseenBladeTalent = 441146;
    static constexpr uint32 UnseenBladeDamage = 441144;
    static constexpr uint32 UnseenBladeCooldown = 459485;
    static constexpr uint32 Fazed = 441224;
    static constexpr uint32 FlawlessFormTalent = 441321;
    static constexpr uint32 FlawlessForm = 441326;
    static constexpr uint32 CoupDeGraceTalent = 441423;
    static constexpr uint32 EscalatingBlade = 441786;
    static constexpr uint32 CoupDeGraceReady = 462127;
    static constexpr uint32 CoupDeGraceReadySubtlety = 462128;
    static constexpr uint32 SubtletyRogue = 137035;
    static constexpr std::array<uint32, 3> CoupDeGraceDamage = { 462140, 462239, 462240 };
    static constexpr std::array<Milliseconds, 3> CoupDeGraceDelay = { 0ms, 300ms, 1000ms };
    static constexpr uint32 DisorientingStrikesTalent = 441274;
    static constexpr uint32 FlashingSteelTalent = 1276630;
    static constexpr uint32 CleverCombatantTalent = 1276679;
    static constexpr uint32 PistolShot = 185763;

    // One Unseen Blade strike: its damage, Fazed on the target, a Flawless Form stack and an Escalating Blade stack; at
    // Escalating Blade's maximum stacks the next Dispatch becomes Coup de Grace (462127 overrides 2098 with 441776), for Subtlety the
    // next Eviscerate (462128 overrides 196819).
    static void Strike(Unit* caster, Unit* target)
    {
        CastSpellExtraArgs const args(TRIGGERED_FULL_MASK);
        caster->CastSpell(target, UnseenBladeDamage, args);
        caster->CastSpell(target, Fazed, args);
        if (caster->HasAura(FlawlessFormTalent))
            caster->CastSpell(caster, FlawlessForm, args);
        uint32 const ready = caster->HasAura(SubtletyRogue) ? CoupDeGraceReadySubtlety : CoupDeGraceReady;
        if (caster->HasAura(CoupDeGraceTalent) && !caster->HasAura(ready))
        {
            caster->CastSpell(caster, EscalatingBlade, args);
            Aura const* escalating = caster->GetAura(EscalatingBlade);
            if (escalating && escalating->GetStackAmount() >= escalating->GetSpellInfo()->StackAmount)
                caster->CastSpell(caster, ready, args);
        }
    }

    // Flawless Form 441321: Killing Spree and Secret Technique grant a stack. Disorienting Strikes 441274: they let the next EFFECT_1
    // strikes of Unseen Blade ignore its cooldown.
    static void HandleFinisherTalents(Unit* caster)
    {
        if (caster->HasAura(FlawlessFormTalent))
            caster->CastSpell(caster, FlawlessForm, CastSpellExtraArgs(TRIGGERED_FULL_MASK));
        if (AuraEffect const* disorienting = caster->GetAuraEffect(DisorientingStrikesTalent, EFFECT_1))
            if (Aura* unseenBlade = caster->GetAura(UnseenBladeTalent))
                if (spell_rog_unseen_blade* script = unseenBlade->GetScript<spell_rog_unseen_blade>())
                    script->GrantFreeStrikes(disorienting->GetAmountAsInt());
    }

    // Unseen Blade 441146: Sinister Strike, Ambush and (with Clever Combatant) Pistol Shot also strike with an Unseen
    // Blade, once per 459485's duration; the talent's proc cooldown spaces two triggers of one cast. Flashing Steel's
    // EFFECT_1 is the chance to strike twice.
    static void TriggerUnseenBlade(Unit* caster, Unit* target)
    {
        if (!caster || !target || caster == target || !caster->HasAura(UnseenBladeTalent))
            return;
        SpellHistory* history = caster->GetSpellHistory();
        if (history->HasCooldown(UnseenBladeTalent))
            return;
        bool freeStrike = false;
        if (caster->HasAura(UnseenBladeCooldown))
        {
            if (Aura* talent = caster->GetAura(UnseenBladeTalent))
                if (spell_rog_unseen_blade* script = talent->GetScript<spell_rog_unseen_blade>())
                    freeStrike = script->TakeFreeStrike();
            if (!freeStrike)
                return;
        }
        SpellInfo const* talent = sSpellMgr->AssertSpellInfo(UnseenBladeTalent, DIFFICULTY_NONE);
        history->AddCooldown(UnseenBladeTalent, 0, Milliseconds(std::max<uint32>(talent->ProcCooldown, 1)));

        Strike(caster, target);
        bool twice = false;
        if (AuraEffect const* flashingSteel = caster->GetAuraEffect(FlashingSteelTalent, EFFECT_1))
        {
            twice = roll_chance(flashingSteel->GetAmount());
            if (twice)
                Strike(caster, target);
        }
        if (!freeStrike)
            caster->CastSpell(caster, UnseenBladeCooldown, CastSpellExtraArgs(TRIGGERED_FULL_MASK));

        Aura const* escalating = caster->GetAura(EscalatingBlade);
        TC_LOG_DEBUG("spells.rogue", "Unseen Blade 441146: {} strikes {}{}{} escalating {} coup_ready {}", caster->GetName(),
            target->GetName(), twice ? " twice" : "", freeStrike ? " (Disorienting Strikes)" : "",
            escalating ? escalating->GetStackAmount() : 0, caster->HasAura(CoupDeGraceReady) || caster->HasAura(CoupDeGraceReadySubtlety) ? 1 : 0);
    }
}

// Subtlety's shared mechanics (SimulationCraft midnight sc_rogue.cpp): stored combo points, Shadow Clones and the hits that repeat a
// part of another hit's damage.
namespace RogueSubtlety
{
    static constexpr uint32 SubtletyRogue = 137035;
    static constexpr uint32 Backstab = 53;
    static constexpr uint32 Shadowstrike = 185438;
    static constexpr uint32 ShurikenStorm = 197835;
    static constexpr uint32 ShurikenToss = 114014;
    static constexpr uint32 CheapShot = 1833;
    static constexpr uint32 KidneyShot = 408;
    static constexpr uint32 GoremawsBite = 426591;
    static constexpr uint32 Eviscerate = 196819;
    static constexpr uint32 EviscerateBonus = 328082;
    static constexpr uint32 BlackPowder = 319175;
    static constexpr uint32 BlackPowderBonus = 319190;
    static constexpr uint32 CoupDeGrace = 441776;
    static constexpr std::array<uint32, 3> CoupDeGraceStrikes = { 462241, 462242, 462243 };
    static constexpr std::array<uint32, 3> CoupDeGraceBonus = { 462244, 462247, 462248 };
    static constexpr uint32 SecretTechnique = 280719;
    static constexpr uint32 SecretTechniqueStrike = 280720;
    static constexpr uint32 SecretTechniqueClone = 282449;
    static constexpr std::array<uint32, 2> SecretTechniqueCloneMissiles = { 282438, 282439 };
    static constexpr uint32 CloneBackstab = 1269209;
    static constexpr uint32 CloneShadowstrike = 1269336;
    static constexpr uint32 CloneShurikenStorm = 1269340;
    static constexpr uint32 CloneShurikenToss = 1269343;
    static constexpr uint32 CloneGoremawsBite = 1269217;
    static constexpr uint32 CloneEviscerate = 1269205;
    static constexpr uint32 CloneBlackPowder = 1269565;
    static constexpr uint32 CloneSecretTechnique = 1269560;
    static constexpr uint32 AncientArtsMissile = 1269579;
    static constexpr uint32 AncientArtsClones = 1268932;
    static constexpr uint32 AncientArtsTechniques = 1268936;
    static constexpr uint32 AncientArtsFinisher = 1268939;
    static constexpr uint32 AncientArtsReady = 1269163;
    static constexpr uint32 UmbralEdge = 1281468;
    static constexpr uint32 ShadowTechniques = 196911;
    static constexpr uint32 ShadowTechniquesTalent = 196912;
    static constexpr uint32 Shadowcraft = 426594;
    static constexpr uint32 FindWeaknessTalent = 91023;
    static constexpr uint32 FindWeakness = 1264521;
    static constexpr uint32 PerforatedVeins = 382518;
    static constexpr uint32 ImprovedBackstab = 319949;
    static constexpr uint32 ImprovedShurikenStorm = 319951;
    static constexpr uint32 ShurikenStormRank2 = 1279401;
    static constexpr uint32 ShadowedFinishers = 382511;
    static constexpr uint32 PotentPowder = 1265952;
    static constexpr uint32 Executioner = 76808;
    static constexpr uint32 ShadowBlades = 121471;
    static constexpr uint32 ShadowBladesStrike = 279043;
    static constexpr uint32 DeeperDaggers = 382517;
    static constexpr uint32 DarkBrew = 382504;
    static constexpr uint32 LingeringShadow = 385960;
    static constexpr uint32 LingeringShadowTalent = 382524;
    static constexpr uint32 LingeringShadowStrike = 386081;
    static constexpr uint32 LingeringFinishersSet = 1296593;
    static constexpr uint32 GoremawsBiteBleed = 426593;
    static constexpr uint32 GoremawsBiteBuff = 1309274;
    static constexpr uint32 GoremawsBiteEcho = 1309309;
    static constexpr uint32 NimbleFlurryTalent = 441367;
    static constexpr uint32 NimbleFlurry = 459497;
    static constexpr uint32 DeviousDistractions = 441263;
    static constexpr uint32 DanseMacabre = 382528;
    static constexpr uint32 DanseMacabreBuff = 393969;
    static constexpr uint32 LasheMacabre = 1264397;
    static constexpr uint32 RelentlessStrikes = 58423;
    static constexpr uint32 RelentlessStrikesEnergize = 98440;
    static constexpr uint32 SilentStormTalent = 385722;
    static constexpr uint32 SilentStorm = 385727;
    static constexpr uint32 MasterOfShadowsTalent = 196976;
    static constexpr uint32 MasterOfShadows = 196980;
    static constexpr uint32 FadeToNothingTalent = 382514;
    static constexpr uint32 FadeToNothing = 386237;
    static constexpr uint32 ShadowDanceStance = 185422;
    static constexpr uint32 PlannedExecution = 382508;
    static constexpr uint32 WarningSigns = 426555;

    static constexpr Milliseconds CloneDelay = 200ms;
    static constexpr Milliseconds FinisherCloneDelay = 400ms;
    static constexpr Milliseconds RestoreDelay = 100ms;
    // Goremaw's Bite's echo follows a finisher's strike, not the strikes that land with it: Shadowed Finishers' part, Secret Technique's second clone.
    static constexpr Milliseconds EchoInterval = 150ms;
    static constexpr float NimbleFlurryRange = 10.0f;

    // The strikes proc like the attack they belong to; what they may proc is their attribute's say (SPELL_ATTR3_NOT_A_PROC).
    static constexpr TriggerCastFlags StrikeFlags = TriggerCastFlags(TRIGGERED_FULL_MASK & ~TRIGGERED_DISALLOW_PROC_EVENTS);

    // What a triggered strike needs of the attack it belongs to.
    struct Strike
    {
        int32 ComboPoints = 0;
        ObjectGuid Primary;
        bool RepeatsCoupDeGrace = false;
    };

    static float AuraPct(Unit const* caster, uint32 spellId, SpellEffIndex effect)
    {
        AuraEffect const* aurEff = caster->GetAuraEffect(spellId, effect);
        return aurEff ? float(aurEff->GetAmount()) : 0.0f;
    }

    static bool InShadowDance(Unit const* caster)
    {
        return caster->HasAura(SPELL_ROGUE_SHADOW_DANCE);
    }

    static bool HasStealthStance(Unit const* caster)
    {
        return InShadowDance(caster) || caster->HasStealthAura();
    }

    // The unit a delayed strike is cast at. Black Powder's clone strikes round the rogue. Secret Technique's and Shuriken Storm's clones
    // strike the place their target stood at: one that died in the meantime is replaced by the living enemy nearest to it in the strike's radius.
    static Unit* DelayedStrikeTarget(Unit* caster, ObjectGuid primary, uint32 spellId)
    {
        if (spellId == CloneBlackPowder)
            return caster;
        Unit* target = ObjectAccessor::GetUnit(*caster, primary);
        if (!target || target->IsAlive())
            return target;
        if (spellId != SecretTechniqueClone && spellId != CloneSecretTechnique && spellId != CloneShurikenStorm)
            return nullptr;
        SpellInfo const* strike = sSpellMgr->AssertSpellInfo(spellId, DIFFICULTY_NONE);
        float distance = strike->GetEffect(EFFECT_0).CalcRadius(caster, SpellTargetIndex::TargetB).Max;
        Unit* nearest = nullptr;
        for (auto const& [guid, ref] : caster->GetCombatManager().GetPvECombatRefs())
            if (Unit* enemy = ref->GetOther(caster); enemy->IsAlive() && enemy->GetExactDist(target) <= distance && caster->IsValidAttackTarget(enemy))
            {
                distance = enemy->GetExactDist(target);
                nearest = enemy;
            }
        return nearest;
    }

    static void CastStrike(Unit* caster, Unit* target, uint32 spellId, int32 comboPoints, Milliseconds delay = 0ms, bool repeatsCoupDeGrace = false)
    {
        Strike const strike{ .ComboPoints = comboPoints, .Primary = target->GetGUID(), .RepeatsCoupDeGrace = repeatsCoupDeGrace };
        if (delay == 0ms)
        {
            caster->CastSpell(target, spellId, CastSpellExtraArgs(StrikeFlags).SetCustomArg(strike));
            return;
        }
        caster->m_Events.AddEventAtOffset([caster, spellId, strike]()
        {
            if (!caster->IsAlive())
                return;
            if (Unit* victim = DelayedStrikeTarget(caster, strike.Primary, spellId))
                caster->CastSpell(victim, spellId, CastSpellExtraArgs(StrikeFlags).SetCustomArg(strike));
        }, delay);
    }

    static uint32 CloneOf(uint32 spellId)
    {
        switch (spellId)
        {
            case Backstab: return CloneBackstab;
            case Shadowstrike: return CloneShadowstrike;
            case ShurikenStorm: return CloneShurikenStorm;
            case ShurikenToss: return CloneShurikenToss;
            case GoremawsBite: return CloneGoremawsBite;
            case Eviscerate:
            case CoupDeGrace: return CloneEviscerate;
            case BlackPowder: return CloneBlackPowder;
            case SecretTechnique: return CloneSecretTechnique;
            default: return 0;
        }
    }

    static bool IsClone(uint32 spellId)
    {
        switch (spellId)
        {
            case CloneBackstab:
            case CloneShadowstrike:
            case CloneShurikenStorm:
            case CloneShurikenToss:
            case CloneGoremawsBite:
            case CloneEviscerate:
            case CloneBlackPowder:
            case CloneSecretTechnique:
                return true;
            default:
                return false;
        }
    }

    static bool IsShadowedFinisher(uint32 spellId)
    {
        return spellId == EviscerateBonus || spellId == BlackPowderBonus || std::ranges::find(CoupDeGraceBonus, spellId) != CoupDeGraceBonus.end();
    }

    // The combo points' factor on a finisher's damage.
    static float FinisherFactor(Unit const* caster, uint32 spellId, int32 comboPoints)
    {
        if (spellId != BlackPowder && spellId != BlackPowderBonus && spellId != CloneBlackPowder)
            return float(std::max(1, comboPoints));
        return SubtletyRules::BlackPowderFactor(comboPoints, AuraPct(caster, Executioner, EFFECT_0), AuraPct(caster, PotentPowder, EFFECT_0),
            int32(AuraPct(caster, PotentPowder, EFFECT_1)));
    }

    // Shadow Techniques 196911: stored combo points and its energy.
    static void StoreComboPoints(Unit* caster, int32 points)
    {
        CastSpellExtraArgs args(TRIGGERED_FULL_MASK);
        if (points > 1)
            args.AddSpellMod(SPELLVALUE_AURA_STACK, points);
        caster->CastSpell(caster, ShadowTechniques, args);
    }

    // What a white hit or a Shadow Clone stores: one combo point, two with Shadowcraft in Shadow Dance.
    static void StoreComboPoint(Unit* caster)
    {
        AuraEffect const* shadowcraft = InShadowDance(caster) ? caster->GetAuraEffect(Shadowcraft, EFFECT_1) : nullptr;
        StoreComboPoints(caster, 1 + (shadowcraft ? shadowcraft->GetAmountAsInt() : 0));
    }

    // Moves stored combo points to the bar and returns how many. Shadow Techniques is cast again a moment later, which stores the
    // next point and brings its energy.
    static int32 TakeStoredComboPoints(Unit* caster)
    {
        Aura* stored = caster->GetAura(ShadowTechniques);
        if (!stored)
            return 0;
        int32 const taken = SubtletyRules::StoredPointsTaken(stored->GetStackAmount(), caster->GetPower(POWER_COMBO_POINTS), caster->GetMaxPower(POWER_COMBO_POINTS));
        if (taken <= 0)
            return 0;
        caster->EnergizeBySpell(caster, stored->GetSpellInfo(), taken, POWER_COMBO_POINTS);
        stored->ModStackAmount(-taken);
        if (int32 const again = SubtletyRules::StoredPointsAfterTake(taken))
            caster->m_Events.AddEventAtOffset([caster, again]
            {
                if (caster->IsAlive() && caster->HasAura(ShadowTechniquesTalent))
                    StoreComboPoints(caster, again);
            }, RestoreDelay);
        return taken;
    }

    // Ancient Arts 1268932: EFFECT_0 percent per stored combo point taken for a Shadow Clone to repeat the attack.
    static void RollShadowClone(Unit* caster, Unit* target, uint32 spellId, int32 taken, int32 comboPoints, Milliseconds delay)
    {
        uint32 const clone = CloneOf(spellId);
        if (clone && taken > 0 && roll_chance(AuraPct(caster, AncientArtsClones, EFFECT_0) * taken))
            CastStrike(caster, target, clone, comboPoints, delay, spellId == CoupDeGrace);
    }

    static Milliseconds MissileDelay(uint32 spellId)
    {
        SpellInfo const* missile = sSpellMgr->GetSpellInfo(spellId, DIFFICULTY_NONE);
        return FinisherCloneDelay + (missile ? duration_cast<Milliseconds>(FloatSeconds(missile->Speed)) : 0ms);
    }

    // Shadow damage talents on a repeated part of a hit of another school: the repeat takes no caster modifiers of its own.
    static float ShadowRepeatFactor(Unit const* caster, SpellInfo const* source)
    {
        if (source && (source->GetSchoolMask() & SPELL_SCHOOL_MASK_SHADOW))
            return 1.0f;
        return (1.0f + AuraPct(caster, DeeperDaggers, EFFECT_0) / 100.0f) * (1.0f + AuraPct(caster, DarkBrew, EFFECT_1) / 100.0f)
            * (1.0f + AuraPct(caster, AncientArtsTechniques, EFFECT_1) / 100.0f);
    }

    static void CastRepeat(Unit* caster, Unit* target, uint32 spellId, float damage)
    {
        if (damage >= 1.0f)
            caster->CastSpell(target, spellId, CastSpellExtraArgs(TRIGGERED_FULL_MASK).AddSpellBP0(int32(damage)));
    }

    // Shadow Blades 121471: EFFECT_0 percent of the hit again as Shadow.
    static void RepeatInShadowBlades(Unit* caster, Unit* victim, SpellInfo const* source, uint32 damage)
    {
        if (float const pct = AuraPct(caster, ShadowBlades, EFFECT_0); pct > 0.0f && victim->IsAlive())
            CastRepeat(caster, victim, ShadowBladesStrike, damage * pct / 100.0f * ShadowRepeatFactor(caster, source));
    }

    // Lingering Shadow 385960: a percent per stack again as Shadow, for Backstab, Shuriken Storm and their Shadow Clones; with the class set 1296593 at its
    // EFFECT_0 percent for Eviscerate, Coup de Grace and Black Powder.
    static float LingeringEffectiveness(Unit const* caster, uint32 spellId)
    {
        switch (spellId)
        {
            case Backstab:
            case CloneBackstab:
            case ShurikenStorm:
            case CloneShurikenStorm:
                return 1.0f;
            case Eviscerate:
            case EviscerateBonus:
            case CloneEviscerate:
            case BlackPowder:
            case BlackPowderBonus:
            case CloneBlackPowder:
                return AuraPct(caster, LingeringFinishersSet, EFFECT_0) / 100.0f;
            default:
                if (std::ranges::find(CoupDeGraceStrikes, spellId) != CoupDeGraceStrikes.end() || std::ranges::find(CoupDeGraceBonus, spellId) != CoupDeGraceBonus.end())
                    return AuraPct(caster, LingeringFinishersSet, EFFECT_0) / 100.0f;
                return 0.0f;
        }
    }

    // Nimble Flurry 441367: with Flawless Form up an auto attack, Unseen Blade and Coup de Grace, its repeat by a Shadow Clone included,
    // also strike up to EFFECT_1 enemies near the target for EFFECT_2 percent, more by Shadow Blades' EFFECT_0 percent. The copy meets
    // each enemy's own armor and Fazed, and passes one that area damage does not reach.
    static void SpreadNimbleFlurry(Unit* caster, Unit* victim, SpellInfo const* source, uint32 schoolMask, WeaponAttackType attackType, uint32 damage)
    {
        Aura const* talent = caster->GetAura(NimbleFlurryTalent);
        if (!talent || !talent->GetEffect(EFFECT_1) || !caster->HasAura(RogueTrickster::FlawlessForm))
            return;
        auto fazedFactor = [caster](Unit const* unit)
        {
            AuraEffect const* fazed = unit->GetAuraEffect(RogueTrickster::Fazed, EFFECT_0, caster->GetGUID());
            return fazed ? 1.0f + float(fazed->GetAmount()) / 100.0f : 1.0f;
        };
        float const base = DamageBeforeArmor(caster, victim, source, schoolMask, attackType, float(damage)) / fazedFactor(victim)
            * AuraPct(caster, NimbleFlurryTalent, EFFECT_2) / 100.0f * (1.0f + AuraPct(caster, ShadowBlades, EFFECT_0) / 100.0f);

        std::list<Unit*> targets;
        Trinity::AnyUnfriendlyUnitInObjectRangeCheck check(victim, caster, NimbleFlurryRange);
        Trinity::UnitListSearcher<Trinity::AnyUnfriendlyUnitInObjectRangeCheck> searcher(victim, targets, check);
        Cell::VisitAllObjects(victim, searcher, NimbleFlurryRange);
        targets.remove_if([caster, victim](Unit* unit)
        {
            return unit == victim || !unit->IsInCombat() || !caster->IsValidAttackTarget(unit) || !caster->IsWithinLOSInMap(unit) || unit->IsTotem() || unit->IsCritter()
                || unit->GetSpellOtherImmunityMask().HasFlag(SpellOtherImmunity::AoETarget);
        });
        if (std::size_t const limit = talent->GetEffect(EFFECT_1)->GetAmountAsInt(); targets.size() > limit)
            Trinity::Containers::RandomResize(targets, limit);
        for (Unit* target : targets)
            CastRepeat(caster, target, NimbleFlurry, base * fazedFactor(target));
    }

    static void EchoGoremawsBite(Unit* caster, float damage, bool firstHit);

    // Every damaging Subtlety ability hit; comboPoints is 0 for one that is no finisher's, firstHit marks the first one of its strike.
    static void HandleHit(Unit* caster, Unit* victim, SpellInfo const* spellInfo, uint32 damage, int32 comboPoints, bool firstHit = false)
    {
        if (!damage || victim == caster || !caster->HasAura(SubtletyRogue))
            return;
        RepeatInShadowBlades(caster, victim, spellInfo, damage);

        if (Aura const* lingering = caster->GetAura(LingeringShadow))
            if (float const effectiveness = LingeringEffectiveness(caster, spellInfo->Id); effectiveness > 0.0f && victim->IsAlive())
                CastRepeat(caster, victim, LingeringShadowStrike, damage * lingering->GetStackAmount() / 100.0f * effectiveness * ShadowRepeatFactor(caster, spellInfo));

        // Goremaw's Bite: EFFECT_0 percent of what a finisher dealt, after the target's armor and Fazed, again as Shadow.
        if (comboPoints > 0)
            if (float const pct = AuraPct(caster, GoremawsBiteBuff, EFFECT_0); pct > 0.0f)
                EchoGoremawsBite(caster, damage * pct / 100.0f * ShadowRepeatFactor(caster, spellInfo), firstHit);
    }

    // Shadowed Finishers 382511: with Find Weakness up a finisher strikes again as Shadow.
    static bool HasShadowedFinishers(Unit const* caster)
    {
        return caster->HasAura(ShadowedFinishers) && caster->HasAura(FindWeakness);
    }

    static void StrikeDanseMacabre(Unit* caster, Unit* target, uint32 spellId);

    // What every finisher that hit does after its cast. comboPoints counts a supercharged combo point's bonus and Coup de Grace's own.
    static void HandleFinisher(Unit* caster, Unit* target, uint32 spellId, int32 comboPoints)
    {
        if (comboPoints <= 0 || !caster->HasAura(SubtletyRogue))
            return;
        if (caster->HasAura(RelentlessStrikes))
            if (SpellInfo const* energize = sSpellMgr->GetSpellInfo(RelentlessStrikesEnergize, DIFFICULTY_NONE))
                caster->CastSpell(caster, RelentlessStrikesEnergize, CastSpellExtraArgs(TRIGGERED_FULL_MASK)
                    .AddSpellBP0(energize->GetEffect(EFFECT_0).CalcValueAsInt(caster) * comboPoints));

        // Ancient Arts 1269163: a damaging finisher fills the bar again with the stored combo points.
        if (CloneOf(spellId) && caster->HasAura(AncientArtsReady))
            if (int32 const taken = TakeStoredComboPoints(caster))
            {
                RollShadowClone(caster, target, spellId, taken, comboPoints, MissileDelay(AncientArtsMissile));
                caster->RemoveAurasDueToSpell(AncientArtsReady);
            }
        StrikeDanseMacabre(caster, target, spellId);
    }

    static void StrikeCoupDeGrace(Unit* caster, Unit* target, int32 comboPoints)
    {
        for (std::size_t i = 0; i < CoupDeGraceStrikes.size(); ++i)
            CastStrike(caster, target, CoupDeGraceStrikes[i], comboPoints, RogueTrickster::CoupDeGraceDelay[i]);
    }

    // Shadow Dance, Stealth and Vanish.
    static void HandleStealthStart(Unit* rogue)
    {
        CastSpellExtraArgs const args(TRIGGERED_FULL_MASK);
        for (auto const& [talent, buff] : { std::pair(SilentStormTalent, SilentStorm), std::pair(MasterOfShadowsTalent, MasterOfShadows),
            std::pair(FadeToNothingTalent, FadeToNothing) })
            if (rogue->HasAura(talent))
                rogue->CastSpell(rogue, buff, args);
    }
}

// 193315 - Sinister Strike
// 8676 - Ambush
// 53 - Backstab
// 185438 - Shadowstrike
// 185763 - Pistol Shot, 197835 - Shuriken Storm (with Clever Combatant 1276679)
class spell_rog_unseen_blade_trigger : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        using namespace RogueTrickster;
        return ValidateSpellInfo({ UnseenBladeTalent, UnseenBladeDamage, UnseenBladeCooldown, Fazed, FlawlessForm, EscalatingBlade,
            CoupDeGraceReady });
    }

    void HandleAfterHit()
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        if (_done || !target || target == caster)
            return;
        _done = true;
        if ((GetSpellInfo()->Id == RogueTrickster::PistolShot || GetSpellInfo()->Id == SPELL_ROGUE_SHURIKEN_STORM_DAMAGE)
            && !caster->HasAura(RogueTrickster::CleverCombatantTalent))
            return;
        RogueTrickster::TriggerUnseenBlade(caster, target);
    }

    void Register() override
    {
        AfterHit += SpellHitFn(spell_rog_unseen_blade_trigger::HandleAfterHit);
    }

    bool _done = false;
};

// 441776 - Coup de Grace (Dispatch at Escalating Blade's maximum stacks)
// Strikes three times (462140 now, 462239 after 300 ms, 462240 after 1 s) as a finisher that spent the combo points
// (the maximum with the class set's 1301405, which spends none) plus the talent's EFFECT_2; on a target Fazed by the caster it grants the talent's EFFECT_1 stacks of Flawless Form.
// It grants Cut to the Chase's Slice and Dice and spends Escalating Blade.
class spell_rog_coup_de_grace : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        using namespace RogueTrickster;
        return ValidateSpellInfo({ CoupDeGraceTalent, FlawlessForm, EscalatingBlade, CoupDeGraceReady, Fazed })
            && ValidateSpellInfo(CoupDeGraceDamage);
    }

    static constexpr uint32 FreeDispatch = 1301405;

    void HandleBeforeCast()
    {
        Unit* caster = GetCaster();
        bool const free = caster->HasAura(FreeDispatch);
        int32 const superchargeBonus = ConsumeSupercharge(caster);
        int32 talentBonus = 0;
        if (AuraEffect const* bonus = caster->GetAuraEffect(RogueTrickster::CoupDeGraceTalent, EFFECT_2))
            talentBonus = bonus->GetAmountAsInt();
        int32 const base = free ? caster->GetMaxPower(POWER_COMBO_POINTS) : GetSpell()->GetPowerTypeCostAmount(POWER_COMBO_POINTS).value_or(0);
        _gravediggerComboPoints = base + superchargeBonus;
        _comboPoints = _gravediggerComboPoints + talentBonus;
        GetSpell()->m_customArg = FinisherComboPoints{ .Effective = _comboPoints,
            .WithoutFree = free ? superchargeBonus + talentBonus : _comboPoints };
    }

    void HandleHit(SpellEffIndex /*effIndex*/)
    {
        using namespace RogueTrickster;
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        if (!target)
            return;
        int32 const comboPoints = _comboPoints;
        // Gravedigger's effects leave out the talent's bonus combo points.
        TriggerScoundrelStrike(caster, target, _gravediggerComboPoints, GetSpell());
        TriggerPalmedBullets(caster, _gravediggerComboPoints, GetSpell());
        int32 flawlessStacks = 0;
        if (target->HasAura(Fazed, caster->GetGUID()))
            if (AuraEffect const* stacks = caster->GetAuraEffect(CoupDeGraceTalent, EFFECT_1))
                flawlessStacks = stacks->GetAmount();
        for (int32 i = 0; i < flawlessStacks; ++i)
            caster->CastSpell(caster, FlawlessForm, CastSpellExtraArgs(TRIGGERED_FULL_MASK));

        _target = target;
        bool const subtlety = caster->HasAura(SubtletyRogue);
        if (subtlety)
            RogueSubtlety::StrikeCoupDeGrace(caster, target, comboPoints);
        ObjectGuid const targetGuid = target->GetGUID();
        for (std::size_t i = 0; !subtlety && i < CoupDeGraceDamage.size(); ++i)
        {
            uint32 const spellId = CoupDeGraceDamage[i];
            if (CoupDeGraceDelay[i] == 0ms)
            {
                caster->CastSpell(target, spellId, CastSpellExtraArgs(TRIGGERED_FULL_MASK).SetTriggeringSpell(GetSpell()).SetCustomArg(comboPoints));
                continue;
            }
            caster->m_Events.AddEventAtOffset([caster, targetGuid, spellId, comboPoints]()
            {
                if (Unit* victim = ObjectAccessor::GetUnit(*caster, targetGuid))
                    if (victim->IsAlive())
                        caster->CastSpell(victim, spellId, CastSpellExtraArgs(TRIGGERED_FULL_MASK).SetCustomArg(comboPoints));
            }, CoupDeGraceDelay[i]);
        }

        TriggerCutToTheChase(caster, GetSpell(), comboPoints);
        caster->RemoveAurasDueToSpell(EscalatingBlade);
        caster->RemoveAurasDueToSpell(CoupDeGraceReady);
        caster->RemoveAurasDueToSpell(CoupDeGraceReadySubtlety);
        TC_LOG_DEBUG("spells.rogue", "Coup de Grace 441776: {} on {} at {} combo points, Flawless Form +{}", caster->GetName(),
            target->GetName(), comboPoints, flawlessStacks);
    }

    void HandleAfterCast()
    {
        if (_target)
            RogueSubtlety::HandleFinisher(GetCaster(), _target, GetSpellInfo()->Id, _comboPoints);
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_rog_coup_de_grace::HandleAfterCast);
        BeforeCast += SpellCastFn(spell_rog_coup_de_grace::HandleBeforeCast);
        OnEffectHitTarget += SpellEffectFn(spell_rog_coup_de_grace::HandleHit, EFFECT_0, SPELL_EFFECT_DUMMY);
    }

    Unit* _target = nullptr;
    int32 _comboPoints = 0;
    int32 _gravediggerComboPoints = 0;
};

// 462140, 462239, 462240 - Dispatch (Coup de Grace): the damage effect is per combo point of the Coup de Grace.
class spell_rog_coup_de_grace_damage : public SpellScript
{
    void CalculateDamage(SpellEffectInfo const& /*spellEffectInfo*/, Unit* /*victim*/, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
    {
        if (int32 const* comboPoints = std::any_cast<int32>(&GetSpell()->m_customArg))
            pctMod *= std::max(1, *comboPoints);
    }

    void Register() override
    {
        CalcDamage += SpellCalcDamageFn(spell_rog_coup_de_grace_damage::CalculateDamage);
    }
};

namespace OutlawSpells
{
    static constexpr uint32 KillingSpree = 51690;
    static constexpr uint32 KillingSpreeStrike = 57841;
    static constexpr uint32 KillingSpreeOffHandStrike = 57842;
    static constexpr uint32 KillingSpreeComboPoint = 1235074;
    static constexpr uint32 DeeperStratagem = 193531;
    static constexpr uint32 DeviousStratagem = 394321;
    static constexpr uint32 DeviousDistractions = 441263;
    static constexpr uint32 BladeRush = 271877;
    static constexpr uint32 BladeRushCharge = 271878;
    static constexpr uint32 BladeRushDamage = 271881;
    static constexpr uint32 BladeRushEnergy = 271896;
    static constexpr uint32 BladeFlurryStrike = 331850;
    static constexpr uint32 BladeFlurryStrikeDeft = 429951;
    static constexpr uint32 DeftManeuvers = 381878;
    static constexpr uint32 DeftManeuversEnergize = 426586;
    static constexpr uint32 DancingSteel = 272026;
    static constexpr uint32 ImprovedAdrenalineRush = 395422;
    static constexpr uint32 Supercharger = 470347;
    static constexpr uint32 BetweenTheEyes = 315341;
    static constexpr uint32 CloudCoverTalent = 441429;
    static constexpr uint32 CloudCoverCloud = 441587;
    static constexpr uint32 Smokescreen = 441640;
}

// 193539 - Alacrity
// EFFECT_0 is in tenths of a percent: "Haste increased by ${$s1/10}.1%".
class spell_rog_alacrity : public AuraScript
{
    void CalculateAmount(AuraEffect const* /*aurEff*/, SpellEffectValue& amount, bool& /*canBeRecalculated*/) const
    {
        amount /= 10;
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_rog_alacrity::CalculateAmount, EFFECT_0, SPELL_AURA_MOD_MELEE_RANGED_CASTING_HASTE);
    }
};

// 35551 - Fatal Flourish
// Off-hand swings, Pistol Shots (Fan the Hammer's included) and Main Gauche have EFFECT_0 percent to restore 35546's Energy; the
// chance of an off-hand swing is scaled by the weapon's speed over 2.6 seconds (SimulationCraft trigger_fatal_flourish).
class spell_rog_fatal_flourish : public AuraScript
{
    static constexpr float NormalizedSpeedMs = 2600.0f;

    bool CheckProc(ProcEventInfo& eventInfo)
    {
        DamageInfo const* damageInfo = eventInfo.GetDamageInfo();
        AuraEffect const* flourish = GetEffect(EFFECT_0);
        if (!damageInfo || !flourish)
            return false;
        float chance = float(flourish->GetAmount());
        if (SpellInfo const* spellInfo = damageInfo->GetSpellInfo())
        {
            if (spellInfo->Id != RogueTrickster::PistolShot && spellInfo->Id != SPELL_ROGUE_MAIN_GAUCHE)
                return false;
        }
        else
        {
            if (damageInfo->GetDamageType() != DIRECT_DAMAGE || damageInfo->GetAttackType() != OFF_ATTACK)
                return false;
            chance *= GetTarget()->GetBaseAttackTime(OFF_ATTACK) / NormalizedSpeedMs;
        }
        bool const procs = roll_chance(chance);
        TC_LOG_DEBUG("spells.rogue", "Fatal Flourish 35551: {} spell {} at {:.1f}% -> {}", GetTarget()->GetName(),
            damageInfo->GetSpellInfo() ? damageInfo->GetSpellInfo()->Id : 0, chance, procs ? "energy" : "no");
        return procs;
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_rog_fatal_flourish::CheckProc);
    }
};

// 441640 - Smokescreen (Cloud Cover)
// While it lasts every attack applies Fazed; its EFFECT_1 raises Fazed's maximum stacks. A Fazed applied from the cloud lasts the
// cloud's duration, not its own (SimulationCraft trigger_fazed).
class spell_rog_smokescreen : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ RogueTrickster::Fazed, OutlawSpells::CloudCoverCloud });
    }

    bool CheckProc(ProcEventInfo& eventInfo)
    {
        DamageInfo const* damageInfo = eventInfo.GetDamageInfo();
        return damageInfo && damageInfo->GetVictim() && damageInfo->GetVictim()->IsAlive() && damageInfo->GetVictim() != GetTarget()
            && damageInfo->GetDamageType() != DOT;
    }

    void HandleProc(AuraEffect* /*aurEff*/, ProcEventInfo& eventInfo)
    {
        Unit* rogue = GetTarget();
        Unit* victim = eventInfo.GetDamageInfo()->GetVictim();
        int32 const duration = sSpellMgr->AssertSpellInfo(OutlawSpells::CloudCoverCloud, DIFFICULTY_NONE)->GetDuration();
        rogue->CastSpell(victim, RogueTrickster::Fazed, CastSpellExtraArgs(TRIGGERED_FULL_MASK).AddSpellMod(SPELLVALUE_DURATION, duration));
        if (Aura const* fazed = victim->GetAura(RogueTrickster::Fazed, rogue->GetGUID()))
            TC_LOG_DEBUG("spells.rogue", "Smokescreen 441640: {} Fazed {} at {} of {} stacks (+{}), {} ms", rogue->GetName(), victim->GetName(),
                fazed->GetStackAmount(), fazed->CalcMaxStackAmount(), GetEffect(EFFECT_1) ? GetEffect(EFFECT_1)->GetAmountAsInt() : -1,
                fazed->GetDuration());
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_rog_smokescreen::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_rog_smokescreen::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 51690 - Killing Spree
// Finisher: the aura lasts one period per combo point spent (SpellDuration 1319: DurationPerResource 500, MaxDuration 3500), the
// 500 ms period is shortened by the rogue's haste and by Adrenaline Rush's EFFECT_7, and it
// fires a main-hand (57841) and an off-hand (57842) strike, each at an enemy within 10 yards that favours the rogue's
// target, on application and on each tick (combo points + 1 pairs),
// each tick restoring 1235074's combo point. Each combo point spent above 5 (6 with Deeper or Devious Stratagem, 7 with
// both) raises the strikes' damage by EFFECT_3 percent. Devious Distractions 441263 Fazes each main-hand strike's target.
// Trickster: Flawless Form 441321 grants a Flawless Form stack; Disorienting Strikes 441274 lets the next EFFECT_1
// strikes of Unseen Blade ignore its cooldown.
class spell_rog_killing_spree_aura : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        using namespace OutlawSpells;
        return ValidateSpellInfo({ KillingSpreeStrike, KillingSpreeOffHandStrike, KillingSpreeComboPoint, RogueTrickster::Fazed })
            && ValidateSpellEffect({ { KillingSpree, EFFECT_3 } });
    }

public:
    void Strike() const
    {
        using namespace OutlawSpells;
        Unit* rogue = GetUnitOwner();
        std::list<Unit*> targets;
        float const range = 10.0f;
        Trinity::AnyUnfriendlyUnitInObjectRangeCheck check(rogue, rogue, range);
        Trinity::UnitListSearcher<Trinity::AnyUnfriendlyUnitInObjectRangeCheck> searcher(rogue, targets, check);
        Cell::VisitAllObjects(rogue, searcher, range);
        targets.remove_if([rogue](Unit* unit)
        {
            return !unit->IsInCombat() || !rogue->IsValidAttackTarget(unit) || !rogue->IsWithinLOSInMap(unit) || unit->IsTotem() || unit->IsCritter();
        });
        if (targets.empty())
            return;
        Unit* const primary = rogue->GetVictim();
        bool const primaryInRange = primary && std::find(targets.begin(), targets.end(), primary) != targets.end();
        // Each strike prefers the rogue's target: (1 + 1 / enemies) / 3, otherwise any enemy in range.
        auto pick = [&]() -> Unit*
        {
            if (primaryInRange && (targets.size() == 1 || roll_chance(100.0f * (1.0f + 1.0f / float(targets.size())) / 3.0f)))
                return primary;
            return Trinity::Containers::SelectRandomContainerElement(targets);
        };
        Unit* victim = pick();
        rogue->CastSpell(victim, KillingSpreeStrike, CastSpellExtraArgs(TRIGGERED_FULL_MASK).SetCustomArg(_damageMultiplier));
        if (rogue->HasAura(DeviousDistractions))
            rogue->CastSpell(victim, RogueTrickster::Fazed, CastSpellExtraArgs(TRIGGERED_FULL_MASK));
        rogue->CastSpell(pick(), KillingSpreeOffHandStrike, CastSpellExtraArgs(TRIGGERED_FULL_MASK).SetCustomArg(_damageMultiplier));
    }

    // The aura ticks as it is applied (SPELL_ATTR5_EXTRA_INITIAL_PERIOD): that strike gives no combo point back.
    void HandlePeriodic(AuraEffect const* aurEff)
    {
        Strike();
        if (aurEff->GetTickNumber() > 1)
            GetTarget()->CastSpell(GetTarget(), OutlawSpells::KillingSpreeComboPoint, CastSpellExtraArgs(TRIGGERED_FULL_MASK));
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_rog_killing_spree_aura::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }

    void SetDamageMultiplier(float multiplier) { _damageMultiplier = multiplier; }

private:
    float _damageMultiplier = 1.0f;
};

class spell_rog_killing_spree : public SpellScript
{
    void HandleBeforeCast()
    {
        _comboPoints = GetSpell()->GetPowerTypeCostAmount(POWER_COMBO_POINTS).value_or(0);
        _bonus = ConsumeSupercharge(GetCaster());
        GetSpell()->m_customArg = FinisherComboPoints{ .Effective = _comboPoints + _bonus, .WithoutFree = _comboPoints + _bonus };
    }

    void HandleAfterHit()
    {
        using namespace OutlawSpells;
        Unit* caster = GetCaster();
        Aura* aura = GetHitAura();
        if (!aura || GetHitUnit() != caster)
            return;

        int32 const effective = std::max(1, _comboPoints + _bonus);
        int32 threshold = 5;
        if (caster->HasAura(DeeperStratagem))
            ++threshold;
        if (caster->HasAura(DeviousStratagem))
            ++threshold;

        // A supercharged combo point's bonus counts for the number of strikes up to the most a finisher spends, and past it
        // raises the damage: Warcraft Logs shows the same eight strikes for six supercharged points as for seven.
        AuraEffect const* strikes = aura->GetEffect(EFFECT_0);
        int32 const durationMs = strikes ? strikes->GetPeriod() * std::min(effective, threshold) : aura->GetMaxDuration();
        aura->SetMaxDuration(durationMs);
        aura->SetDuration(durationMs);

        float multiplier = 1.0f;
        if (effective > threshold)
            multiplier += (effective - threshold) * GetEffectInfo(EFFECT_3).CalcValue(caster) / 100.0f;
        if (spell_rog_killing_spree_aura* script = aura->GetScript<spell_rog_killing_spree_aura>())
            script->SetDamageMultiplier(multiplier);

        RogueTrickster::HandleFinisherTalents(caster);

        TriggerCutToTheChase(caster, GetSpell(), effective);
        TC_LOG_DEBUG("spells.rogue", "Killing Spree 51690: {} at {} combo points (+{} supercharged), {} ms, damage x{:.2f}",
            caster->GetName(), _comboPoints, _bonus, durationMs, multiplier);
    }

    void Register() override
    {
        BeforeCast += SpellCastFn(spell_rog_killing_spree::HandleBeforeCast);
        AfterHit += SpellHitFn(spell_rog_killing_spree::HandleAfterHit);
    }

    int32 _comboPoints = 0;
    int32 _bonus = 0;
};

// 57841, 57842 - Killing Spree (main-hand and off-hand strikes): Killing Spree's combo point bonus multiplies the damage.
class spell_rog_killing_spree_strike : public SpellScript
{
    void CalculateDamage(SpellEffectInfo const& /*spellEffectInfo*/, Unit* /*victim*/, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
    {
        if (float const* multiplier = std::any_cast<float>(&GetSpell()->m_customArg))
            pctMod *= *multiplier;
    }

    void Register() override
    {
        CalcDamage += SpellCalcDamageFn(spell_rog_killing_spree_strike::CalculateDamage);
    }
};

// 271877 - Blade Rush
// Charges the target (271878), strikes it and the enemies around it (271881) and grants 271896's energy.
class spell_rog_blade_rush : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        using namespace OutlawSpells;
        return ValidateSpellInfo({ BladeRushCharge, BladeRushDamage, BladeRushEnergy });
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        using namespace OutlawSpells;
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        if (!target)
            return;
        CastSpellExtraArgs const args = CastSpellExtraArgs(TRIGGERED_FULL_MASK).SetTriggeringSpell(GetSpell());
        if (!caster->IsWithinMeleeRange(target))
            caster->CastSpell(target, BladeRushCharge, args);
        caster->CastSpell(target, BladeRushDamage, args);
        caster->CastSpell(caster, BladeRushEnergy, args);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_rog_blade_rush::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 271881 - Blade Rush (damage)
// The primary target takes EFFECT_1 percent of the strike; with Blade Flurry up the other targets take Blade Rush 271877's
// EFFECT_0 percent more. Damage is reduced beyond EFFECT_2 targets (square root scaling).
class spell_rog_blade_rush_damage : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_2 }, { OutlawSpells::BladeRush, EFFECT_0 } });
    }

    void CountTargets(std::list<WorldObject*>& targets)
    {
        _targetCount = int32(targets.size());
    }

    void CalculateDamage(SpellEffectInfo const& /*spellEffectInfo*/, Unit* victim, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
    {
        Unit* caster = GetCaster();
        if (victim == GetExplTargetUnit())
            pctMod *= GetEffectInfo(EFFECT_1).CalcValue(caster) / 100.0f;
        else if (caster->HasAura(SPELL_ROGUE_BLADE_FLURRY))
            pctMod *= 1.0f + sSpellMgr->AssertSpellInfo(OutlawSpells::BladeRush, DIFFICULTY_NONE)->GetEffect(EFFECT_0).CalcValue(caster) / 100.0f;
        int32 const cap = GetEffectInfo(EFFECT_2).CalcValue(caster);
        if (cap > 0 && _targetCount > cap)
            pctMod *= std::sqrt(float(cap) / float(_targetCount));
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_rog_blade_rush_damage::CountTargets, EFFECT_0, TARGET_UNIT_DEST_AREA_ENEMY);
        CalcDamage += SpellCalcDamageFn(spell_rog_blade_rush_damage::CalculateDamage);
    }

    int32 _targetCount = 0;
};

// 13877 - Blade Flurry (cast)
// The cast strikes nearby enemies with 331850, or with 429951 when the rogue has Deft Maneuvers 381878 (SimulationCraft
// blade_flurry_t: deft_maneuvers ? 429951 : 331850; 429951 also carries Deadly Precision's spell label 3052).
class spell_rog_blade_flurry_cast : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ OutlawSpells::BladeFlurryStrike, OutlawSpells::BladeFlurryStrikeDeft });
    }

    void HandleAfterCast()
    {
        Unit* caster = GetCaster();
        uint32 const strike = caster->HasAura(OutlawSpells::DeftManeuvers) ? OutlawSpells::BladeFlurryStrikeDeft : OutlawSpells::BladeFlurryStrike;
        caster->CastSpell(caster, strike, CastSpellExtraArgs(TRIGGERED_FULL_MASK).SetTriggeringSpell(GetSpell()));
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_rog_blade_flurry_cast::HandleAfterCast);
    }
};

// 331850, 429951 - Blade Flurry (initial strike)
// Strikes up to 5 enemies (8 with Dancing Steel 272026). Deft Maneuvers 381878: EFFECT_1 combo points per target struck
// (426586) and the energy cost rises by EFFECT_2 per target, up to EFFECT_3.
class spell_rog_blade_flurry_strike : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ OutlawSpells::DeftManeuversEnergize })
            && ValidateSpellEffect({ { OutlawSpells::DeftManeuvers, EFFECT_3 } });
    }

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        Unit* caster = GetCaster();
        targets.remove_if([caster](WorldObject* object)
        {
            Unit* unit = object->ToUnit();
            return !unit || unit->IsTotem() || unit->IsCritter() || !caster->IsWithinLOSInMap(unit);
        });
        std::size_t const maxTargets = caster->HasAura(OutlawSpells::DancingSteel) ? 8 : 5;
        if (targets.size() > maxTargets)
            Trinity::Containers::RandomResize(targets, maxTargets);
        _struck = int32(targets.size());
    }

    void HandleAfterCast()
    {
        using namespace OutlawSpells;
        Unit* caster = GetCaster();
        if (_struck <= 0 || !caster->HasAura(DeftManeuvers))
            return;
        SpellInfo const* deft = sSpellMgr->AssertSpellInfo(DeftManeuvers, DIFFICULTY_NONE);
        int32 const comboPoints = deft->GetEffect(EFFECT_1).CalcValue(caster) * _struck;
        int32 const energy = std::min(deft->GetEffect(EFFECT_2).CalcValue(caster) * _struck, deft->GetEffect(EFFECT_3).CalcValue(caster));
        CastSpellExtraArgs args(TRIGGERED_FULL_MASK);
        args.SetTriggeringSpell(GetSpell());
        args.AddSpellMod(SPELLVALUE_BASE_POINT0, comboPoints);
        args.AddSpellMod(SPELLVALUE_BASE_POINT1, 0);
        caster->CastSpell(caster, DeftManeuversEnergize, args);
        caster->ModifyPower(POWER_ENERGY, -energy);
        TC_LOG_DEBUG("spells.rogue", "Deft Maneuvers 381878: {} Blade Flurry struck {}, +{} combo points, -{} energy", caster->GetName(), _struck, comboPoints, energy);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_rog_blade_flurry_strike::FilterTargets, EFFECT_0, TARGET_UNIT_DEST_AREA_ENEMY);
        AfterCast += SpellCastFn(spell_rog_blade_flurry_strike::HandleAfterCast);
    }

    int32 _struck = 0;
};

// 13750 - Adrenaline Rush
// Improved Adrenaline Rush 395422: fills the combo points. Supercharger 470347: supercharges its EFFECT_0 combo points.
class spell_rog_adrenaline_rush : public SpellScript
{
    void HandleAfterCast()
    {
        using namespace OutlawSpells;
        Unit* caster = GetCaster();
        if (caster->HasAura(ImprovedAdrenalineRush))
            caster->SetPower(POWER_COMBO_POINTS, caster->GetMaxPower(POWER_COMBO_POINTS));
        if (Aura* talent = caster->GetAura(Supercharger))
            if (spell_rog_supercharger* script = talent->GetScript<spell_rog_supercharger>())
                script->Charge();
        // Cloud Cover: Adrenaline Rush's smoke cloud lasts 441587's duration and its Smokescreen EFFECT_0 ms more after leaving
        // it. The rogue is taken as staying in the cloud: the client data gives areatrigger 32665 no size.
        if (AuraEffect const* cloudCover = caster->GetAuraEffect(CloudCoverTalent, EFFECT_0))
            if (SpellInfo const* cloud = sSpellMgr->GetSpellInfo(CloudCoverCloud, DIFFICULTY_NONE))
                caster->CastSpell(caster, Smokescreen, CastSpellExtraArgs(TRIGGERED_FULL_MASK)
                    .AddSpellMod(SPELLVALUE_DURATION, cloud->GetDuration() + cloudCover->GetAmountAsInt()));
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_rog_adrenaline_rush::HandleAfterCast);
    }
};

// 13750 - Adrenaline Rush
// EFFECT_2 is a flat global cooldown modifier with no amount of its own: while Adrenaline Rush is up the global cooldown
// recovers faster by the rogue's haste, up to 200 ms at 25% haste (SimulationCraft rogue_action_t::gcd); the EFFECT_6
// periodic dummy recalculates it every second as the haste changes.
class spell_rog_adrenaline_rush_aura : public AuraScript
{
    static constexpr float MaxReductionMs = 200.0f;
    static constexpr float HasteCap = 0.25f;

    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_6 } });
    }

    static int32 GlobalCooldownReduction(Unit const* owner)
    {
        float const haste = owner->m_unitData->ModSpellHaste;
        if (haste <= 0.0f)
            return 0;
        float const share = std::clamp(1.0f / haste - 1.0f, 0.0f, HasteCap) / HasteCap;
        return -int32(MaxReductionMs * share);
    }

    void CalculateAmount(AuraEffect const* /*aurEff*/, SpellEffectValue& amount, bool& canBeRecalculated) const
    {
        amount = GlobalCooldownReduction(GetUnitOwner());
        canBeRecalculated = true;
    }

    void HandlePeriodic(AuraEffect const* /*aurEff*/)
    {
        if (AuraEffect* gcd = GetEffect(EFFECT_2))
            gcd->RecalculateAmount();
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_rog_adrenaline_rush_aura::CalculateAmount, EFFECT_2, SPELL_AURA_ADD_FLAT_MODIFIER);
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_rog_adrenaline_rush_aura::HandlePeriodic, EFFECT_6, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 1277933 - Preparation
class spell_rog_preparation : public SpellScript
{
    static constexpr std::array<uint32, 5> Spells = { SPELL_ROGUE_ADRENALINE_RUSH, OutlawSpells::BetweenTheEyes,
        SPELL_ROGUE_BLADE_FLURRY, OutlawSpells::BladeRush, OutlawSpells::KillingSpree };

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        SpellHistory* history = GetCaster()->GetSpellHistory();
        for (uint32 spellId : Spells)
            history->ResetCooldown(spellId, true);
    }

    void Register() override
    {
        OnEffectHit += SpellEffectFn(spell_rog_preparation::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 381623 - Thistle Tea
// The drink Thistle Tea 469779 triggers when the energy falls below its threshold uses a charge, as a cast does.
class spell_rog_thistle_tea : public SpellScript
{
    SpellCastResult CheckCharge()
    {
        if (!GetSpell()->IsTriggered())
            return SPELL_CAST_OK;
        uint32 const category = GetSpellInfo()->ChargeCategoryId;
        if (category && !GetCaster()->GetSpellHistory()->HasCharge(category))
            return SPELL_FAILED_NO_CHARGES_REMAIN;
        return SPELL_CAST_OK;
    }

    void HandleAfterCast()
    {
        if (!GetSpell()->IsTriggered())
            return;
        if (uint32 const category = GetSpellInfo()->ChargeCategoryId)
            GetCaster()->GetSpellHistory()->ConsumeCharge(category);
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_rog_thistle_tea::CheckCharge);
        AfterCast += SpellCastFn(spell_rog_thistle_tea::HandleAfterCast);
    }
};

// 1267220 - Danger Sense
// EFFECT_1 percent of the hits taken are reduced by EFFECT_2 percent.
class spell_rog_danger_sense : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_2 } });
    }

    void CalculateAmount(AuraEffect const* /*aurEff*/, SpellEffectValue& amount, bool& /*canBeRecalculated*/)
    {
        amount = -1;
    }

    void HandleAbsorb(AuraEffect* /*aurEff*/, DamageInfo& dmgInfo, uint32& absorbAmount)
    {
        absorbAmount = 0;
        AuraEffect const* chance = GetEffect(EFFECT_1);
        AuraEffect const* reduction = GetEffect(EFFECT_2);
        if (chance && reduction && roll_chance(chance->GetAmountAsInt()))
            absorbAmount = CalculatePct(dmgInfo.GetDamage(), reduction->GetAmountAsInt());
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_rog_danger_sense::CalculateAmount, EFFECT_0, SPELL_AURA_SCHOOL_ABSORB);
        OnEffectAbsorb += AuraEffectAbsorbFn(spell_rog_danger_sense::HandleAbsorb, EFFECT_0);
    }
};

// 315496 - Slice and Dice
// Recuperator 378996: "Slice and Dice heals you for up to $s1% of your maximum health per $426605t sec". Effect 1 names the
// periodic heal 426605, whose amount comes from the talent's modifier; the heal lasts as long as Slice and Dice.
class spell_rog_slice_and_dice_recuperator : public AuraScript
{
    static constexpr uint32 Recuperator = 378996;
    static constexpr uint32 RecuperatorHeal = 426605;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ Recuperator, RecuperatorHeal });
    }

    void HandleApply(AuraEffect const* aurEff, AuraEffectHandleModes /*mode*/) const
    {
        Unit* rogue = GetTarget();
        if (rogue->HasAura(Recuperator) && !rogue->HasAura(RecuperatorHeal))
            rogue->CastSpell(rogue, RecuperatorHeal, CastSpellExtraArgs(aurEff).SetTriggerFlags(TRIGGERED_FULL_MASK));
    }

    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/) const
    {
        GetTarget()->RemoveAurasDueToSpell(RecuperatorHeal);
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_rog_slice_and_dice_recuperator::HandleApply, EFFECT_1, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL_OR_REAPPLY_MASK);
        AfterEffectRemove += AuraEffectRemoveFn(spell_rog_slice_and_dice_recuperator::HandleRemove, EFFECT_1, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 441346 - Thousand Cuts
// "Slice and Dice ... gives your auto-attacks a chance to refresh your opportunity to strike with Unseen Blade": at the talent's
// procs per minute an auto-attack ends Unseen Blade's cooldown aura.
class spell_rog_thousand_cuts : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_ROGUE_SLICE_AND_DICE, RogueTrickster::UnseenBladeCooldown });
    }

    bool CheckProc(ProcEventInfo& /*eventInfo*/)
    {
        return GetTarget()->HasAura(SPELL_ROGUE_SLICE_AND_DICE);
    }

    void HandleProc(ProcEventInfo& /*eventInfo*/)
    {
        bool const waiting = GetTarget()->HasAura(RogueTrickster::UnseenBladeCooldown);
        GetTarget()->RemoveAurasDueToSpell(RogueTrickster::UnseenBladeCooldown);
        TC_LOG_DEBUG("spells.rogue", "Thousand Cuts 441346: {} refreshes Unseen Blade (cooldown was {})", GetTarget()->GetName(),
            waiting ? "running" : "ready");
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_rog_thousand_cuts::CheckProc);
        OnProc += AuraProcFn(spell_rog_thousand_cuts::HandleProc);
    }
};

// 382245 - Cold Blooded Killer
// Procs on a critical strike of an ability that generates combo points
class spell_rog_cold_blooded_killer : public AuraScript
{
    bool CheckProc(ProcEventInfo& eventInfo)
    {
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        // Shuriken Storm's, Fan of Knives' and Mutilate's combo points come from another spell than the strike.
        using namespace RogueAssassination;
        return spellInfo && (spellInfo->Id == SPELL_ROGUE_SHURIKEN_STORM_DAMAGE || spellInfo->Id == FanOfKnives || spellInfo->Id == MutilateMainHand
            || spellInfo->Id == MutilateOffHand || std::ranges::any_of(spellInfo->GetEffects(), [](SpellEffectInfo const& effect)
        {
            return effect.IsEffect(SPELL_EFFECT_ENERGIZE) && effect.MiscValue == POWER_COMBO_POINTS && effect.BasePoints > 0.0f;
        }));
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_rog_cold_blooded_killer::CheckProc);
    }
};

// 382528 - Danse Macabre
// In Shadow Dance each different attack that generates or spends combo points strikes its target with Lashe Macabre, at most once per
// the talent's proc cooldown; an attack inside the cooldown counts as not used yet.
class spell_rog_danse_macabre : public AuraScript
{
public:
    bool Take(uint32 spellId)
    {
        TimePoint const now = GameTime::Now();
        if (now < _ready || std::ranges::find(_used, spellId) != _used.end())
            return false;
        _used.push_back(spellId);
        _ready = now + Milliseconds(GetSpellInfo()->ProcCooldown);
        return true;
    }

    void Clear() { _used.clear(); }

    void Register() override { }

private:
    std::vector<uint32> _used;
    TimePoint _ready;
};

void RogueSubtlety::StrikeDanseMacabre(Unit* caster, Unit* target, uint32 spellId)
{
    if (!InShadowDance(caster) || !target->IsAlive())
        return;
    if (Aura* talent = caster->GetAura(DanseMacabre))
        if (spell_rog_danse_macabre* script = talent->GetScript<spell_rog_danse_macabre>())
            if (script->Take(spellId))
                CastStrike(caster, target, LasheMacabre, 0);
}

// 53 - Backstab, 185438 - Shadowstrike, 197835 - Shuriken Storm, 114014 - Shuriken Toss, 5938 - Shiv, 1833 - Cheap Shot, 426591 - Goremaw's Bite
// Find Weakness 1264521: a Shadowstrike or Cheap Shot with the talent, a critical Backstab from behind and a critical Shuriken Storm. After
// the cast the attack takes the combo points Shadow Techniques stored; Ancient Arts 1268939 readies the next finisher at EFFECT_0 stacks left.
class spell_rog_subtlety_generator : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        using namespace RogueSubtlety;
        return ValidateSpellInfo({ FindWeakness, ShadowTechniques, AncientArtsReady, CloneShadowstrike });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(RogueSubtlety::SubtletyRogue);
    }

    void CalculateDamage(SpellEffectInfo const& /*spellEffectInfo*/, Unit* /*victim*/, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
    {
        using namespace RogueSubtlety;
        if (GetSpellInfo()->Id == ShurikenStorm && HasStealthStance(GetCaster()))
            AddPct(pctMod, AuraPct(GetCaster(), ShurikenStormRank2, EFFECT_0));
    }

    void HandleAfterHit()
    {
        using namespace RogueSubtlety;
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        if (!target || target == caster)
            return;
        if (!_target)
            _target = target;
        uint32 const spellId = GetSpellInfo()->Id;
        if (((spellId == Shadowstrike || spellId == CheapShot) && caster->HasAura(FindWeaknessTalent))
            || (IsHitCrit() && spellId == Backstab && caster->HasAura(ImprovedBackstab) && target->isInBack(caster))
            || (IsHitCrit() && spellId == ShurikenStorm && caster->HasAura(ImprovedShurikenStorm)))
            caster->CastSpell(caster, FindWeakness, CastSpellExtraArgs(TRIGGERED_FULL_MASK));
        HandleHit(caster, target, GetSpellInfo(), std::max(GetHitDamage(), 0), 0);
        if (GetSpellInfo()->Speed > 0.0f)
            FinishAttack();
    }

    // Shurikens travel: their attack is finished at the first hit, the others' after the cast.
    void HandleAfterCast()
    {
        if (GetSpellInfo()->Speed <= 0.0f)
            FinishAttack();
    }

    void FinishAttack()
    {
        using namespace RogueSubtlety;
        Unit* caster = GetCaster();
        if (!_target || _finished)
            return;
        _finished = true;
        uint32 const spellId = GetSpellInfo()->Id;
        RollShadowClone(caster, _target, spellId, TakeStoredComboPoints(caster), 0, CloneDelay);
        if (AuraEffect const* ancientArts = caster->GetAuraEffect(AncientArtsFinisher, EFFECT_0))
            if (Aura const* stored = caster->GetAura(ShadowTechniques); stored && stored->GetStackAmount() >= ancientArts->GetAmount())
                caster->CastSpell(caster, AncientArtsReady, CastSpellExtraArgs(TRIGGERED_FULL_MASK));
        if (spellId == ShurikenStorm)
            caster->RemoveAurasDueToSpell(SilentStorm);
        if (spellId == CheapShot && caster->HasAura(UmbralEdge))
            CastStrike(caster, _target, CloneShadowstrike, 0, CloneDelay);
        if (spellId != GoremawsBite)
            StrikeDanseMacabre(caster, _target, spellId);
    }

    void Register() override
    {
        // Goremaw's Bite and Cheap Shot build combo points without a damage effect of their own.
        if (m_scriptSpellId != RogueSubtlety::GoremawsBite && m_scriptSpellId != RogueSubtlety::CheapShot)
            CalcDamage += SpellCalcDamageFn(spell_rog_subtlety_generator::CalculateDamage);
        AfterHit += SpellHitFn(spell_rog_subtlety_generator::HandleAfterHit);
        AfterCast += SpellCastFn(spell_rog_subtlety_generator::HandleAfterCast);
    }

    Unit* _target = nullptr;
    bool _finished = false;
};

// 196819 - Eviscerate, 319175 - Black Powder, 280719 - Secret Technique, 408 - Kidney Shot, 315496 - Slice and Dice
// The damaging ones consume a supercharged combo point and deal damage per combo point. Secret Technique strikes with the rogue at once
// (280720) and with two shadow clones (282449) 400 ms plus their missile's delay later, both at the Ancient Arts clone's time when that
// one comes along. Umbral Edge 1281468: Kidney Shot lets a Shadow Clone Eviscerate the target.
class spell_rog_subtlety_finisher : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        using namespace RogueSubtlety;
        return ValidateSpellInfo({ SecretTechniqueStrike, SecretTechniqueClone, AncientArtsMissile, BlackPowderBonus, EviscerateBonus, CloneEviscerate })
            && ValidateSpellInfo(SecretTechniqueCloneMissiles);
    }

    bool Load() override
    {
        // A rogue without a specialization has Eviscerate too.
        return GetSpellInfo()->Id == RogueSubtlety::Eviscerate || GetCaster()->HasAura(RogueSubtlety::SubtletyRogue);
    }

    void HandleBeforeCast()
    {
        _comboPoints = GetSpell()->GetPowerTypeCostAmount(POWER_COMBO_POINTS).value_or(0);
        if (_comboPoints > 0 && RogueSubtlety::CloneOf(GetSpellInfo()->Id))
            _comboPoints += ConsumeSupercharge(GetCaster());
        GetSpell()->m_customArg = FinisherComboPoints{ .Effective = _comboPoints, .WithoutFree = _comboPoints };
    }

    void CalculateDamage(SpellEffectInfo const& /*spellEffectInfo*/, Unit* /*victim*/, int32& /*damage*/, int32& flatMod, float& pctMod) const
    {
        pctMod *= RogueSubtlety::FinisherFactor(GetCaster(), GetSpellInfo()->Id, _comboPoints);
        if (GetSpellInfo()->Id == RogueSubtlety::Eviscerate)
            if (AuraEffect const* t5 = GetCaster()->GetAuraEffect(SPELL_ROGUE_T5_2P_SET_BONUS, EFFECT_0))
                flatMod += t5->GetAmountAsInt();
    }

    void HandleAfterHit()
    {
        using namespace RogueSubtlety;
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        if (!target || (target == caster && GetSpellInfo()->Id != SPELL_ROGUE_SLICE_AND_DICE))
            return;
        bool const firstHit = !_target;
        if (firstHit)
            _target = target;
        HandleHit(caster, target, GetSpellInfo(), std::max(GetHitDamage(), 0), _comboPoints, firstHit);
    }

    void HandleAfterCast()
    {
        using namespace RogueSubtlety;
        Unit* caster = GetCaster();
        if (!_target)
            return;
        switch (GetSpellInfo()->Id)
        {
            case Eviscerate:
                if (HasShadowedFinishers(caster) && _target->IsAlive())
                    CastStrike(caster, _target, EviscerateBonus, _comboPoints);
                TriggerCutToTheChase(caster, GetSpell(), _comboPoints);
                break;
            case BlackPowder:
                if (HasShadowedFinishers(caster))
                    CastStrike(caster, caster, BlackPowderBonus, _comboPoints);
                break;
            case SecretTechnique:
            {
                bool const ancientArts = caster->HasAura(AncientArtsReady);
                CastStrike(caster, _target, SecretTechniqueStrike, _comboPoints);
                for (uint32 missile : SecretTechniqueCloneMissiles)
                    CastStrike(caster, _target, SecretTechniqueClone, _comboPoints, MissileDelay(ancientArts ? AncientArtsMissile : missile));
                RogueTrickster::HandleFinisherTalents(caster);
                break;
            }
            case KidneyShot:
                if (caster->HasAura(UmbralEdge))
                    CastStrike(caster, _target, CloneEviscerate, _comboPoints, CloneDelay);
                break;
            default:
                break;
        }
        HandleFinisher(caster, _target, GetSpellInfo()->Id, _comboPoints);
    }

    void Register() override
    {
        BeforeCast += SpellCastFn(spell_rog_subtlety_finisher::HandleBeforeCast);
        if (m_scriptSpellId == RogueSubtlety::Eviscerate || m_scriptSpellId == RogueSubtlety::BlackPowder)
            CalcDamage += SpellCalcDamageFn(spell_rog_subtlety_finisher::CalculateDamage);
        AfterHit += SpellHitFn(spell_rog_subtlety_finisher::HandleAfterHit);
        AfterCast += SpellCastFn(spell_rog_subtlety_finisher::HandleAfterCast);
    }

    Unit* _target = nullptr;
    int32 _comboPoints = 0;
};

// 280720, 282449 - Secret Technique, 328082 - Eviscerate, 319190 - Black Powder, 462241 to 462248 - Eviscerate (Coup de Grace), 1269205
// to 1269565 - the Shadow Clones' attacks, 426592 - Goremaw's Bite, 441144 - Unseen Blade, 1264397 - Lashe Macabre
// The strikes another Subtlety attack triggers: the combo points of their finisher, a Shadow Clone's share (Ancient Arts 1268932
// EFFECT_1), Shadowed Finishers' share, Secret Technique's share on the other targets. A Shadow Clone, Secret Technique's included, has
// Ancient Arts 1268936's EFFECT_0 percent to store a combo point.
class spell_rog_subtlety_strike : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        using namespace RogueSubtlety;
        return ValidateSpellInfo({ AncientArtsClones, ShadowTechniques, RogueTrickster::Fazed })
            && ValidateSpellEffect({ { SecretTechnique, EFFECT_5 } });
    }

    bool Load() override
    {
        if (RogueSubtlety::Strike const* strike = std::any_cast<RogueSubtlety::Strike>(&GetSpell()->m_customArg))
            _strike = *strike;
        return GetCaster()->HasAura(RogueSubtlety::SubtletyRogue);
    }

    void CalculateDamage(SpellEffectInfo const& /*spellEffectInfo*/, Unit* victim, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
    {
        using namespace RogueSubtlety;
        Unit const* caster = GetCaster();
        uint32 const spellId = GetSpellInfo()->Id;
        if (_strike.ComboPoints > 0)
            pctMod *= FinisherFactor(caster, spellId, _strike.ComboPoints);
        if (IsClone(spellId))
            pctMod *= sSpellMgr->AssertSpellInfo(AncientArtsClones, DIFFICULTY_NONE)->GetEffect(EFFECT_1).CalcValue(caster) / 100.0f
                * (_strike.RepeatsCoupDeGrace ? SubtletyRules::CoupDeGraceCloneFactor : 1.0f);
        else if (IsShadowedFinisher(spellId))
            pctMod *= AuraPct(caster, ShadowedFinishers, EFFECT_0) / 100.0f;
        if (spellId == CloneShurikenStorm && HasStealthStance(caster))
            AddPct(pctMod, AuraPct(caster, ShurikenStormRank2, EFFECT_0));
        if (spellId == SecretTechniqueStrike || spellId == SecretTechniqueClone || spellId == CloneSecretTechnique)
        {
            SpellInfo const* finisher = sSpellMgr->AssertSpellInfo(SecretTechnique, DIFFICULTY_NONE);
            pctMod *= SubtletyRules::SecretTechniqueShare(victim->GetGUID() == _strike.Primary, uint32(GetUnitTargetCountForEffect(EFFECT_0)),
                spellId == CloneSecretTechnique ? 100.0f : float(finisher->GetEffect(EFFECT_2).CalcValue(caster)),
                spellId == SecretTechniqueClone ? 0 : finisher->GetEffect(EFFECT_5).CalcValueAsInt(caster));
        }
    }

    void HandleAfterHit()
    {
        using namespace RogueSubtlety;
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        if (!target || target == caster)
            return;
        uint32 const spellId = GetSpellInfo()->Id;
        uint32 const damage = uint32(std::max(GetHitDamage(), 0));
        bool const secretTechnique = spellId == SecretTechniqueStrike || spellId == SecretTechniqueClone || spellId == CloneSecretTechnique;
        std::size_t const coupDeGrace = std::ranges::find(CoupDeGraceStrikes, spellId) - CoupDeGraceStrikes.begin();
        HandleHit(caster, target, GetSpellInfo(), damage, _strike.ComboPoints, !_done);
        if (damage && (spellId == RogueTrickster::UnseenBladeDamage || coupDeGrace < CoupDeGraceStrikes.size() || _strike.RepeatsCoupDeGrace
            || std::ranges::find(CoupDeGraceBonus, spellId) != CoupDeGraceBonus.end()))
            SpreadNimbleFlurry(caster, target, GetSpellInfo(), GetSpellInfo()->GetSchoolMask(), BASE_ATTACK, damage);
        if (coupDeGrace < CoupDeGraceStrikes.size() && HasShadowedFinishers(caster) && target->IsAlive())
            CastStrike(caster, target, CoupDeGraceBonus[coupDeGrace], _strike.ComboPoints);
        if (secretTechnique && caster->HasAura(DeviousDistractions))
            caster->CastSpell(target, RogueTrickster::Fazed, CastSpellExtraArgs(TRIGGERED_FULL_MASK));
        if (_done)
            return;
        _done = true;
        if (spellId == SecretTechniqueClone || spellId == CloneSecretTechnique || spellId == CloneBlackPowder)
            StrikeDanseMacabre(caster, target, spellId);
        if ((IsClone(spellId) || spellId == SecretTechniqueClone) && roll_chance(AuraPct(caster, AncientArtsTechniques, EFFECT_0)))
            StoreComboPoint(caster);
    }

    void Register() override
    {
        CalcDamage += SpellCalcDamageFn(spell_rog_subtlety_strike::CalculateDamage);
        AfterHit += SpellHitFn(spell_rog_subtlety_strike::HandleAfterHit);
    }

    RogueSubtlety::Strike _strike;
    bool _done = false;
};

// 195457 - Grappling Hook
class spell_rog_grappling_hook : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_ROGUE_GRAPPLING_HOOK_PULL });
    }

    SpellCastResult CheckCast()
    {
        if (GetCaster()->HasUnitMovementFlag(MOVEMENTFLAG_ROOT))
            return SPELL_FAILED_ROOTED;
        return GetExplTargetDest() ? SPELL_CAST_OK : SPELL_FAILED_NO_VALID_TARGETS;
    }

    // The hook has landed: it pulls the rogue to it.
    void HandleHook(SpellEffIndex /*effIndex*/)
    {
        if (WorldLocation const* dest = GetHitDest())
            GetCaster()->CastSpell(dest->GetPosition(), SPELL_ROGUE_GRAPPLING_HOOK_PULL, CastSpellExtraArgs(TRIGGERED_FULL_MASK)
                .SetTriggeringSpell(GetSpell()));
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_rog_grappling_hook::CheckCast);
        OnEffectHit += SpellEffectFn(spell_rog_grappling_hook::HandleHook, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 1264521 - Find Weakness: effect 2, the damage of the attacks that generate combo points, is the talent Perforated Veins 382518.
class spell_rog_find_weakness : public AuraScript
{
    void CalcPerforatedVeins(AuraEffect const* /*aurEff*/, SpellEffectValue& amount, bool const& /*canBeRecalculated*/) const
    {
        Unit const* rogue = GetCaster();
        if (!rogue || !rogue->HasAura(RogueSubtlety::PerforatedVeins))
            amount = 0;
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_rog_find_weakness::CalcPerforatedVeins, EFFECT_2, SPELL_AURA_ADD_PCT_MODIFIER);
    }
};

// 426593 - Goremaw's Bite: the bleed's critical chance leaves out the rogue's critical strike rating, it has the base chance and the
// percents of its passives and talents.
class spell_rog_goremaws_bite_bleed : public AuraScript
{
    void CalcCritChance(AuraEffect const* /*aurEff*/, Unit const* /*victim*/, float& critChance)
    {
        if (Unit const* rogue = GetCaster())
            critChance = BaseCritPct + rogue->GetTotalAuraModifier(SPELL_AURA_MOD_CRIT_PCT);
    }

    void Register() override
    {
        DoEffectCalcCritChance += AuraEffectCalcCritChanceFn(spell_rog_goremaws_bite_bleed::CalcCritChance, EFFECT_ALL, SPELL_AURA_PERIODIC_DAMAGE);
    }

    static constexpr float BaseCritPct = 5.0f;
};

// 1309274 - Goremaw's Bite: the echo gathers what the finishers' hits add, and goes out whole at the first hit of a strike, at most once per
// EchoInterval. What the hits after the last echo added ends with the buff.
class spell_rog_goremaws_bite_pool : public AuraScript
{
public:
    float Add(float damage, bool release)
    {
        _pool += damage;
        TimePoint const now = GameTime::Now();
        if (!release || now < _next)
            return 0.0f;
        _next = now + RogueSubtlety::EchoInterval;
        return std::exchange(_pool, 0.0f);
    }

private:
    void Register() override { }

    float _pool = 0.0f;
    TimePoint _next;
};

void RogueSubtlety::EchoGoremawsBite(Unit* caster, float damage, bool firstHit)
{
    if (Aura* buff = caster->GetAura(GoremawsBiteBuff))
        if (spell_rog_goremaws_bite_pool* pool = buff->GetScript<spell_rog_goremaws_bite_pool>())
            CastRepeat(caster, caster, GoremawsBiteEcho, pool->Add(damage, firstHit));
}

// 1309309 - Goremaw's Bite: split evenly over the enemies that carry the rogue's bleed.
class spell_rog_goremaws_bite_echo : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        ObjectGuid const rogue = GetCaster()->GetGUID();
        targets.remove_if([rogue](WorldObject* object)
        {
            Unit* unit = object->ToUnit();
            return !unit || !unit->HasAura(RogueSubtlety::GoremawsBiteBleed, rogue);
        });
        _count = std::max<int32>(1, int32(targets.size()));
    }

    void HandleDamage(SpellEffIndex /*effIndex*/)
    {
        SetHitDamage(GetHitDamage() / _count);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_rog_goremaws_bite_echo::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
        OnEffectHitTarget += SpellEffectFn(spell_rog_goremaws_bite_echo::HandleDamage, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }

    int32 _count = 1;
};

// 459497 - Nimble Flurry: the talent's script casts one copy at each target, the chain in the client data does not jump again.
class spell_rog_nimble_flurry_copy : public SpellScript
{
    void ClearChain(std::list<WorldObject*>& targets)
    {
        targets.clear();
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_rog_nimble_flurry_copy::ClearChain, EFFECT_0, TARGET_UNIT_TARGET_ENEMY);
    }
};

// 315584 - Instant Poison: "Each strike has a $h% chance". The copies and shares of a strike are none: Nimble Flurry and Shadowed
// Finishers' part of a finisher.
class spell_rog_instant_poison : public AuraScript
{
    bool CheckProc(ProcEventInfo& eventInfo)
    {
        DamageInfo const* damageInfo = eventInfo.GetDamageInfo();
        SpellInfo const* spellInfo = damageInfo ? damageInfo->GetSpellInfo() : nullptr;
        return !spellInfo || (spellInfo->Id != RogueSubtlety::NimbleFlurry && !RogueSubtlety::IsShadowedFinisher(spellInfo->Id));
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_rog_instant_poison::CheckProc);
    }
};

// 441367 - Nimble Flurry (the auto attacks; the abilities' hits come from their own scripts)
class spell_rog_nimble_flurry : public AuraScript
{
    bool CheckProc(ProcEventInfo& eventInfo)
    {
        DamageInfo const* damageInfo = eventInfo.GetDamageInfo();
        return damageInfo && damageInfo->GetDamage() && !damageInfo->GetSpellInfo() && GetTarget()->HasAura(RogueSubtlety::SubtletyRogue);
    }

    void HandleProc(ProcEventInfo& eventInfo)
    {
        DamageInfo const* damageInfo = eventInfo.GetDamageInfo();
        RogueSubtlety::SpreadNimbleFlurry(GetTarget(), damageInfo->GetVictim(), nullptr, damageInfo->GetSchoolMask(), damageInfo->GetAttackType(), damageInfo->GetDamage());
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_rog_nimble_flurry::CheckProc);
        OnProc += AuraProcFn(spell_rog_nimble_flurry::HandleProc);
    }
};

// 315585 - Instant Poison
// Shadow Blades 121471 repeats the poison's hits.
class spell_rog_instant_poison_damage : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ RogueSubtlety::ShadowBladesStrike });
    }

    void HandleAfterHit() const
    {
        Unit* target = GetHitUnit();
        if (int32 const damage = GetHitDamage(); target && damage > 0)
            RogueSubtlety::RepeatInShadowBlades(GetCaster(), target, GetSpellInfo(), damage);
    }

    void Register() override
    {
        AfterHit += SpellHitFn(spell_rog_instant_poison_damage::HandleAfterHit);
    }
};

// 121471 - Shadow Blades (the auto attacks and Goremaw's Bite's bleed; the abilities' hits come from their own scripts)
// Cloud Cover 441429: its smoke cloud lasts 441587's duration and its Smokescreen EFFECT_1 ms more.
class spell_rog_shadow_blades : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ RogueSubtlety::ShadowBladesStrike, OutlawSpells::Smokescreen, OutlawSpells::CloudCoverCloud });
    }

    bool CheckProc(ProcEventInfo& eventInfo)
    {
        DamageInfo const* damageInfo = eventInfo.GetDamageInfo();
        return damageInfo && damageInfo->GetDamage() && (!damageInfo->GetSpellInfo() || damageInfo->GetSpellInfo()->Id == RogueSubtlety::GoremawsBiteBleed);
    }

    void HandleProc(ProcEventInfo& eventInfo)
    {
        DamageInfo const* damageInfo = eventInfo.GetDamageInfo();
        RogueSubtlety::RepeatInShadowBlades(GetTarget(), damageInfo->GetVictim(), damageInfo->GetSpellInfo(), damageInfo->GetDamage());
    }

    void HandleApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        using namespace OutlawSpells;
        Unit* rogue = GetTarget();
        if (AuraEffect const* cloudCover = rogue->GetAuraEffect(CloudCoverTalent, EFFECT_1))
            rogue->CastSpell(rogue, Smokescreen, CastSpellExtraArgs(TRIGGERED_FULL_MASK)
                .AddSpellMod(SPELLVALUE_DURATION, sSpellMgr->AssertSpellInfo(CloudCoverCloud, DIFFICULTY_NONE)->GetDuration() + cloudCover->GetAmountAsInt()));
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_rog_shadow_blades::CheckProc);
        OnProc += AuraProcFn(spell_rog_shadow_blades::HandleProc);
        AfterEffectApply += AuraEffectApplyFn(spell_rog_shadow_blades::HandleApply, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL_OR_REAPPLY_MASK);
    }
};

// 196912 - Shadow Techniques
// Counts the white hits that land; the stored combo points are 196911's stacks and its proc cooldown spaces two of them.
class spell_rog_shadow_techniques : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ RogueSubtlety::ShadowTechniques });
    }

    bool CheckProc(ProcEventInfo& eventInfo)
    {
        return eventInfo.GetDamageInfo() && !eventInfo.GetDamageInfo()->GetSpellInfo();
    }

    void HandleProc(ProcEventInfo& /*eventInfo*/)
    {
        Unit* rogue = GetTarget();
        bool const shadowcraft = RogueSubtlety::InShadowDance(rogue) && rogue->HasAura(RogueSubtlety::Shadowcraft);
        if (!SubtletyRules::StoresComboPoint(++_whiteHits, shadowcraft, roll_chance(50.0f)))
            return;
        TimePoint const now = GameTime::Now();
        if (now < _ready)
            return;
        _whiteHits = 0;
        _ready = now + Milliseconds(sSpellMgr->AssertSpellInfo(RogueSubtlety::ShadowTechniques, DIFFICULTY_NONE)->ProcCooldown);
        RogueSubtlety::StoreComboPoint(rogue);
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_rog_shadow_techniques::CheckProc);
        OnProc += AuraProcFn(spell_rog_shadow_techniques::HandleProc);
    }

    uint32 _whiteHits = 0;
    TimePoint _ready;
};

// 385960 - Lingering Shadow: the stacks fade over the duration.
class spell_rog_lingering_shadow : public AuraScript
{
    void HandlePeriodic(AuraEffect const* aurEff)
    {
        int32 const stacks = SubtletyRules::LingeringStacks(aurEff->GetTickNumber(), int32(GetSpellInfo()->StackAmount), uint32(GetMaxDuration() / IN_MILLISECONDS));
        if (stacks > 0)
            SetStackAmount(uint8(stacks));
        else
            Remove();
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_rog_lingering_shadow::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 1271702 - Deepening Shadows: Shadow Dance lasts EFFECT_2 percent of the rogue's Haste stat longer.
class spell_rog_deepening_shadows : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_2 } });
    }

    void CalculateAmount(AuraEffect const* /*aurEff*/, SpellEffectValue& amount, bool& canBeRecalculated) const
    {
        canBeRecalculated = true;
        if (Player const* rogue = GetUnitOwner()->ToPlayer())
            amount = rogue->GetRatingBonusValue(CR_HASTE_MELEE) * GetEffectInfo(EFFECT_2).CalcValue(rogue) / 100.0f;
    }

    void HandlePeriodic(AuraEffect const* /*aurEff*/) const
    {
        if (AuraEffect* duration = GetEffect(EFFECT_0))
            duration->RecalculateAmount();
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_rog_deepening_shadows::CalculateAmount, EFFECT_0, SPELL_AURA_ADD_PCT_MODIFIER);
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_rog_deepening_shadows::HandlePeriodic, EFFECT_2, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 1784 - Stealth, 11327 - Vanish
// Silent Storm 385722, Master of Shadows 196976 and Fade to Nothing 382514
class spell_rog_stealth_talents : public AuraScript
{
    void HandleApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        RogueSubtlety::HandleStealthStart(GetTarget());
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_rog_stealth_talents::HandleApply, EFFECT_1, SPELL_AURA_ANY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 428486 - Exhilarating Execution: what the rogue's finishing moves deal is gathered and each second effect 0 percent of it heals the
// rogue through 428487; what is over the rogue's missing health adds to a shield 428488 of up to effect 1 percent of its maximum health.
class spell_rog_exhilarating_execution : public AuraScript
{
    static constexpr uint32 Heal   = 428487;
    static constexpr uint32 Shield = 428488;

    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ Heal, Shield }) && ValidateSpellEffect({ { spellInfo->Id, EFFECT_1 } });
    }

    static bool CheckProc(AuraScript const&, ProcEventInfo& eventInfo)
    {
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        if (!spellInfo || !eventInfo.GetDamageInfo() || !eventInfo.GetDamageInfo()->GetDamage())
            return false;
        if (std::ranges::any_of(spellInfo->PowerCosts, [](SpellPowerEntry const* cost) { return cost && cost->PowerType == POWER_COMBO_POINTS; }))
            return true;
        Spell const* spell = eventInfo.GetProcSpell();
        RogueSubtlety::Strike const* strike = spell ? std::any_cast<RogueSubtlety::Strike>(&spell->m_customArg) : nullptr;
        return strike && strike->ComboPoints > 0;
    }

    void HandleProc(ProcEventInfo& eventInfo)
    {
        _damage += eventInfo.GetDamageInfo()->GetDamage();
    }

    void HandlePeriodic(AuraEffect const* aurEff)
    {
        PreventDefaultAction();
        uint64 const damage = std::exchange(_damage, 0);
        Unit* rogue = GetTarget();
        uint32 const amount = uint32(CalculatePct(double(damage), aurEff->GetAmount()));
        if (!amount || !rogue->IsAlive())
            return;

        uint32 const heal = uint32(std::min<uint64>(amount, rogue->GetMaxHealth() - rogue->GetHealth()));
        if (heal)
            rogue->CastSpell(rogue, Heal, CastSpellExtraArgs(TRIGGERED_FULL_MASK).AddSpellBP0(int32(heal)));
        uint32 const over = amount - heal;
        if (!over)
            return;
        AuraEffect const* shield = rogue->GetAuraEffect(Shield, EFFECT_0);
        double const most = CalculatePct(double(rogue->GetMaxHealth()), GetEffectInfo(EFFECT_1).CalcValue(rogue));
        rogue->CastSpell(rogue, Shield, CastSpellExtraArgs(TRIGGERED_FULL_MASK)
            .AddSpellBP0(int32(std::min(most, double(over) + (shield ? shield->GetAmount() : 0)))));
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_rog_exhilarating_execution::CheckProc);
        OnProc += AuraProcFn(spell_rog_exhilarating_execution::HandleProc);
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_rog_exhilarating_execution::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }

    uint64 _damage = 0;
};

// 185313 - Shadow Dance
// Grants the stealth stance (158188's shapeshift form with 185422) for its duration, the talents of entering stealth, Premeditation
// and Supercharger 470347's combo point. Its end starts Lingering Shadow 382524.
class spell_rog_shadow_dance : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ RogueSubtlety::ShadowDanceStance, SPELL_ROGUE_STEALTH_SHAPESHIFT_AURA, RogueSubtlety::LingeringShadow,
            SPELL_ROGUE_PREMEDITATION_PASSIVE, SPELL_ROGUE_PREMEDITATION_AURA });
    }

    static void ClearDanseMacabre(Unit* rogue)
    {
        if (Aura* danseMacabre = rogue->GetAura(RogueSubtlety::DanseMacabre))
            if (spell_rog_danse_macabre* script = danseMacabre->GetScript<spell_rog_danse_macabre>())
                script->Clear();
    }

    // Effect 7 is the attack speed of Warning Signs.
    void CalcWarningSigns(AuraEffect const* /*aurEff*/, SpellEffectValue& amount, bool const& /*canBeRecalculated*/) const
    {
        Unit const* rogue = GetCaster();
        if (!rogue || !rogue->HasAura(RogueSubtlety::WarningSigns))
            amount = 0;
    }

    // Effect 8 is the critical strike damage of Planned Execution.
    void CalcPlannedExecution(AuraEffect const* /*aurEff*/, SpellEffectValue& amount, bool const& /*canBeRecalculated*/) const
    {
        Unit const* rogue = GetCaster();
        if (!rogue || !rogue->HasAura(RogueSubtlety::PlannedExecution))
            amount = 0;
    }

    void HandleApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        Unit* rogue = GetTarget();
        CastSpellExtraArgs const args(TRIGGERED_FULL_MASK);
        rogue->CastSpell(rogue, RogueSubtlety::ShadowDanceStance, args);
        rogue->CastSpell(rogue, SPELL_ROGUE_STEALTH_SHAPESHIFT_AURA, args);
        if (rogue->HasAura(SPELL_ROGUE_PREMEDITATION_PASSIVE))
            rogue->CastSpell(rogue, SPELL_ROGUE_PREMEDITATION_AURA, args);
        if (Aura* supercharger = rogue->GetAura(OutlawSpells::Supercharger))
            if (spell_rog_supercharger* script = supercharger->GetScript<spell_rog_supercharger>())
                script->Charge();
        ClearDanseMacabre(rogue);
        // Danse Macabre's buff on the attacks that generate or spend combo points: one stack for as long as the Dance lasts
        if (rogue->HasAura(RogueSubtlety::DanseMacabre) && !rogue->HasAura(RogueSubtlety::DanseMacabreBuff))
            rogue->CastSpell(rogue, RogueSubtlety::DanseMacabreBuff, args);
        RogueSubtlety::HandleStealthStart(rogue);
    }

    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        Unit* rogue = GetTarget();
        rogue->RemoveAurasDueToSpell(RogueSubtlety::ShadowDanceStance);
        rogue->RemoveAurasDueToSpell(RogueSubtlety::DanseMacabreBuff);
        if (!rogue->HasAura(SPELL_ROGUE_STEALTH) && !rogue->HasAura(SPELL_ROGUE_VANISH_AURA))
            rogue->RemoveAurasDueToSpell(SPELL_ROGUE_STEALTH_SHAPESHIFT_AURA);
        ClearDanseMacabre(rogue);
        if (!rogue->IsAlive() || !rogue->HasAura(RogueSubtlety::LingeringShadowTalent))
            return;
        rogue->RemoveAurasDueToSpell(RogueSubtlety::LingeringShadow);
        rogue->CastSpell(rogue, RogueSubtlety::LingeringShadow, CastSpellExtraArgs(TRIGGERED_FULL_MASK)
            .AddSpellMod(SPELLVALUE_AURA_STACK, sSpellMgr->AssertSpellInfo(RogueSubtlety::LingeringShadow, DIFFICULTY_NONE)->StackAmount));
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_rog_shadow_dance::HandleApply, EFFECT_1, SPELL_AURA_ANY, AURA_EFFECT_HANDLE_REAL_OR_REAPPLY_MASK);
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_rog_shadow_dance::CalcWarningSigns, EFFECT_7, SPELL_AURA_ANY);
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_rog_shadow_dance::CalcPlannedExecution, EFFECT_8, SPELL_AURA_ADD_PCT_MODIFIER);
        AfterEffectRemove += AuraEffectRemoveFn(spell_rog_shadow_dance::HandleRemove, EFFECT_1, SPELL_AURA_ANY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 115834 - Shroud of Concealment: the shroud on a member of the rogue's group, which the rogue's own (114018) lays every half second on
// the members in its radius. It leaves a member that walked out of the radius, and everyone when the rogue's ends.
class spell_rog_shroud_of_concealment : public AuraScript
{
    static constexpr uint32 Shroud = 114018;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ Shroud });
    }

    void HandlePeriodic(AuraEffect const* /*aurEff*/)
    {
        Unit const* rogue = GetCaster();
        if (!rogue || !rogue->HasAura(Shroud)
            || !rogue->IsWithinDist(GetTarget(), GetEffectInfo(EFFECT_0).CalcRadius(GetCaster(), SpellTargetIndex::TargetA).Max))
            Remove();
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_rog_shroud_of_concealment::HandlePeriodic, EFFECT_2, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 703 - Garrote
// Shrouded Suffocation 385478: EFFECT_1 more combo points from Stealth. Deathstalker's Mark 457052: EFFECT_0 applications on the target.
class spell_rog_garrote : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        using namespace RogueAssassination;
        return ValidateSpellInfo({ DeathstalkersMark, DeathstalkersMarkDamage, UnshakeableDrive, MassCasualty, DarkestNight })
            && ValidateSpellEffect({ { ShroudedSuffocation, EFFECT_1 } });
    }

    bool Load() override
    {
        // The cast itself ends Stealth.
        Unit const* caster = GetCaster();
        _stealthed = caster->HasAura(SPELL_ROGUE_STEALTH) || caster->HasAura(SPELL_ROGUE_VANISH_AURA) || caster->HasStealthAura();
        return true;
    }

    void HandleAfterHit()
    {
        using namespace RogueAssassination;
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        if (!target || target == caster)
            return;
        if (_stealthed && caster->HasAura(ShroudedSuffocation))
        {
            SpellInfo const* talent = sSpellMgr->AssertSpellInfo(ShroudedSuffocation, DIFFICULTY_NONE);
            caster->EnergizeBySpell(caster, talent, talent->GetEffect(EFFECT_1).CalcValueAsInt(caster), POWER_COMBO_POINTS);
        }
        ApplyMarks(caster, target, int32(AuraAmount(caster, DeathstalkersMarkTalent, EFFECT_0)));
    }

    void Register() override
    {
        AfterHit += SpellHitFn(spell_rog_garrote::HandleAfterHit);
    }

    bool _stealthed = false;
};

// 1943 - Rupture
// The spell's own duration ends at five combo points; each one above adds its share too.
class spell_rog_rupture_duration : public SpellScript
{
    void HandleBeforeHit(SpellMissInfo /*missInfo*/)
    {
        if (Unit const* target = GetHitUnit())
            if (Aura const* running = target->GetAura(GetSpellInfo()->Id, GetCaster()->GetGUID()))
                _remaining = running->GetDuration();
    }

    void HandleAfterHit()
    {
        Aura* aura = GetHitAura();
        int32 const comboPoints = GetSpell()->GetPowerTypeCostAmount(POWER_COMBO_POINTS).value_or(0);
        SpellDurationEntry const* entry = GetSpellInfo()->DurationEntry;
        if (!aura || !entry)
            return;
        if (int32 const duration = entry->Duration + entry->DurationPerResource * comboPoints; duration > entry->MaxDuration)
        {
            // A refresh keeps up to three tenths of the new duration.
            int32 const refreshed = duration + std::min(_remaining, CalculatePct(duration, 30));
            aura->SetMaxDuration(refreshed);
            aura->SetDuration(refreshed);
        }
        // Scent of Blood lasts as long as the Rupture, whose duration is final now.
        RogueAssassination::UpdateScentOfBlood(GetCaster());
    }

    void Register() override
    {
        BeforeHit += BeforeSpellHitFn(spell_rog_rupture_duration::HandleBeforeHit);
        AfterHit += SpellHitFn(spell_rog_rupture_duration::HandleAfterHit);
    }

    int32 _remaining = 0;
};

// 1329 - Mutilate, 8676 - Ambush
// Unshakeable Drive 1248775: both strikes of a cast use one stack.
class spell_rog_unshakeable_drive : public SpellScript
{
    void HandleBeforeCast()
    {
        _driven = GetCaster()->HasAura(RogueAssassination::UnshakeableDrive);
    }

    void HandleAfterCast()
    {
        if (_driven)
            if (Aura* drive = GetCaster()->GetAura(RogueAssassination::UnshakeableDrive))
                drive->ModStackAmount(-1);
    }

    void Register() override
    {
        BeforeCast += SpellCastFn(spell_rog_unshakeable_drive::HandleBeforeCast);
        AfterCast += SpellCastFn(spell_rog_unshakeable_drive::HandleAfterCast);
    }

    bool _driven = false;
};

// 51723 - Fan of Knives
// One combo point per cast. Thrown Precision 381629: a critical strike applies the weapon poisons, besides their own chance.
class spell_rog_fan_of_knives : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ RogueAssassination::FanOfKnivesEnergize });
    }

    void HandleAfterHit()
    {
        using namespace RogueAssassination;
        Unit* target = GetHitUnit();
        if (target && IsHitCrit() && GetCaster()->HasAura(ThrownPrecision))
            ApplyWeaponPoisons(GetCaster(), target, false);
    }

    void HandleAfterCast()
    {
        if (GetUnitTargetCountForEffect(EFFECT_0) > 0)
            GetCaster()->CastSpell(GetCaster(), RogueAssassination::FanOfKnivesEnergize, CastSpellExtraArgs(TRIGGERED_FULL_MASK));
    }

    void Register() override
    {
        AfterHit += SpellHitFn(spell_rog_fan_of_knives::HandleAfterHit);
        AfterCast += SpellCastFn(spell_rog_fan_of_knives::HandleAfterCast);
    }
};

// 1247227 - Crimson Tempest
// Copies the longest Rupture and the longest Garrote among the enemies hit onto the EFFECT_1 of them that have the least of it left.
class spell_rog_crimson_tempest : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ RogueAssassination::Garrote, RogueAssassination::Rupture }) && ValidateSpellEffect({ { spellInfo->Id, EFFECT_1 } });
    }

    void HandleAfterHit()
    {
        if (Unit* target = GetHitUnit(); target && target != GetCaster() && target->IsAlive())
            _targets.push_back(target);
    }

    void CopyBleed(uint32 spellId)
    {
        Unit* caster = GetCaster();
        auto remaining = [spellId, rogue = caster->GetGUID()](Unit const* target)
        {
            Aura const* aura = target->GetAura(spellId, rogue);
            return aura ? aura->GetDuration() : 0;
        };
        std::ranges::stable_sort(_targets, { }, remaining);
        Aura const* source = _targets.back()->GetAura(spellId, caster->GetGUID());
        if (!source)
            return;
        std::size_t const copies = std::min(_targets.size() - 1, std::size_t(GetEffectInfo(EFFECT_1).CalcValueAsInt(caster)));
        for (std::size_t i = 0; i < copies; ++i)
        {
            Unit* target = _targets[i];
            if (!target->IsAlive())
                continue;
            Aura* copy = target->GetAura(spellId, caster->GetGUID());
            if (!copy)
                copy = caster->AddAura(spellId, target);
            if (!copy)
                continue;
            copy->SetMaxDuration(source->GetMaxDuration());
            copy->SetDuration(source->GetDuration());
            auto const* sourceBonus = source->GetScript<spell_rog_improved_garrote_damage>();
            if (auto* copyBonus = copy->GetScript<spell_rog_improved_garrote_damage>(); sourceBonus && copyBonus)
                copyBonus->SetBonus(sourceBonus->GetBonus());
        }
    }

    void HandleAfterCast()
    {
        if (_targets.size() < 2)
            return;
        CopyBleed(RogueAssassination::Rupture);
        CopyBleed(RogueAssassination::Garrote);
        RogueAssassination::UpdateScentOfBlood(GetCaster());
    }

    void Register() override
    {
        AfterHit += SpellHitFn(spell_rog_crimson_tempest::HandleAfterHit);
        AfterCast += SpellCastFn(spell_rog_crimson_tempest::HandleAfterCast);
    }

    std::vector<Unit*> _targets;
};

// 385627 - Kingsbane
// Implacable 1265387: 1265787 names the number of strikes and the time between them; each one applies the lethal poisons on the weapons.
class spell_rog_kingsbane_strike : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        using namespace RogueAssassination;
        return ValidateSpellInfo({ CausticSpatter, ImplacableStrikeNature, ImplacableStrikePhysical }) && ValidateSpellEffect({ { ImplacableStrikes, EFFECT_1 } });
    }

    void HandleHit()
    {
        if (Unit* target = GetHitUnit(); target && target != GetCaster())
            RogueAssassination::SpatterCaustic(GetCaster(), target);
    }

    void HandleAfterHit()
    {
        using namespace RogueAssassination;
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        if (!target || target == caster || !caster->HasAura(ImplacableStrikesTalent))
            return;
        caster->CastSpell(target, ImplacableStrikes, CastSpellExtraArgs(TRIGGERED_FULL_MASK));
        SpellInfo const* strikes = sSpellMgr->AssertSpellInfo(ImplacableStrikes, DIFFICULTY_NONE);
        int32 const count = strikes->GetEffect(EFFECT_0).CalcValueAsInt(caster);
        for (int32 strike = 1; strike <= count; ++strike)
            caster->m_Events.AddEventAtOffset([caster, victim = target->GetGUID()]()
            {
                Unit* target = ObjectAccessor::GetUnit(*caster, victim);
                if (!caster->IsAlive() || !target || !target->IsAlive())
                    return;
                caster->CastSpell(target, ImplacableStrikeNature, CastSpellExtraArgs(TRIGGERED_FULL_MASK));
                caster->CastSpell(target, ImplacableStrikePhysical, CastSpellExtraArgs(TRIGGERED_FULL_MASK));
                ApplyWeaponPoisons(caster, target, true);
            }, Milliseconds(strikes->GetEffect(EFFECT_1).ApplyAuraPeriod) * strike);
    }

    void Register() override
    {
        OnHit += SpellHitFn(spell_rog_kingsbane_strike::HandleHit);
        AfterHit += SpellHitFn(spell_rog_kingsbane_strike::HandleAfterHit);
    }
};

// 385627 - Kingsbane
class spell_rog_kingsbane_aura : public AuraScript
{
    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (Unit* caster = GetCaster())
            caster->RemoveAurasDueToSpell(RogueAssassination::KingsbaneRamp);
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_rog_kingsbane_aura::HandleRemove, EFFECT_3, SPELL_AURA_PERIODIC_DAMAGE, AURA_EFFECT_HANDLE_REAL);
    }
};

// 2818 - Deadly Poison, 8680 - Wound Poison, 383414 - Amplifying Poison, 315585 - Instant Poison
// An application on a target with the rogue's Kingsbane raises its damage (394095); one on a target with the rogue's Deathmark is applied
// again. The class set 1296591 strikes a second time with Wound Poison.
class spell_rog_lethal_poison_application : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ RogueAssassination::KingsbaneRamp });
    }

    void HandleAfterHit()
    {
        using namespace RogueAssassination;
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        if (!target || target == caster)
            return;
        if (target->HasAura(Kingsbane, caster->GetGUID()))
            caster->CastSpell(caster, KingsbaneRamp, CastSpellExtraArgs(TRIGGERED_FULL_MASK));
        if (std::any_cast<UnrepeatedPoison>(&GetSpell()->m_customArg))
            return;
        int32 const again = (target->HasAura(Deathmark, caster->GetGUID()) ? 1 : 0)
            + (GetSpellInfo()->Id == SPELL_ROGUE_WOUND_POISON_DEBUFF && caster->HasAura(PoisonSet) ? 1 : 0);
        for (int32 i = 0; i < again && target->IsAlive(); ++i)
            caster->CastSpell(target, GetSpellInfo()->Id, CastSpellExtraArgs(TRIGGERED_FULL_MASK).SetCustomArg(UnrepeatedPoison{}));
    }

    void Register() override
    {
        AfterHit += SpellHitFn(spell_rog_lethal_poison_application::HandleAfterHit);
    }
};

// 360194 - Deathmark
// Its EFFECT_2 energy comes in equal parts with the ticks. Finish the Job 1249810 lasts as long as it does, Lingering Darkness 457273 follows it.
class spell_rog_deathmark : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        using namespace RogueAssassination;
        return ValidateSpellInfo({ FinishTheJob, LingeringDarkness }) && ValidateSpellEffect({ { spellInfo->Id, EFFECT_2 } });
    }

    void HandleApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        using namespace RogueAssassination;
        if (Unit* caster = GetCaster(); caster && caster->HasAura(FinishTheJobTalent))
            caster->CastSpell(caster, FinishTheJob, CastSpellExtraArgs(TRIGGERED_FULL_MASK));
    }

    void HandlePeriodic(AuraEffect const* aurEff)
    {
        Unit* caster = GetCaster();
        AuraEffect const* energy = GetEffect(EFFECT_2);
        if (caster && energy && aurEff->GetTotalTicks())
            caster->EnergizeBySpell(caster, GetSpellInfo(), energy->GetAmountAsInt() / int32(aurEff->GetTotalTicks()), POWER_ENERGY);
    }

    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        using namespace RogueAssassination;
        Unit* caster = GetCaster();
        if (!caster)
            return;
        caster->RemoveAurasDueToSpell(FinishTheJob);
        if (caster->IsAlive() && caster->HasAura(LingeringDarknessTalent))
            caster->CastSpell(caster, LingeringDarkness, CastSpellExtraArgs(TRIGGERED_FULL_MASK));
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_rog_deathmark::HandleApply, EFFECT_0, SPELL_AURA_PERIODIC_DAMAGE, AURA_EFFECT_HANDLE_REAL_OR_REAPPLY_MASK);
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_rog_deathmark::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DAMAGE);
        AfterEffectRemove += AuraEffectRemoveFn(spell_rog_deathmark::HandleRemove, EFFECT_0, SPELL_AURA_PERIODIC_DAMAGE, AURA_EFFECT_HANDLE_REAL);
    }
};

// 113780 - Deadly Poison, 8680 - Wound Poison, 383414 - Amplifying Poison, 315585 - Instant Poison, 32645 - Envenom, 385627 - Kingsbane,
// 255546 - Poison Bomb, 1265794 - Implacable, 457157 - Deathstalker's Mark, 457193 - Hunt Them Down, 1273061 - Mass Casualty
// Lethal Dose 381640 and Zoldyck Recipe 381798
class spell_rog_assassination_target_damage : public SpellScript
{
    void CalculateDamage(SpellEffectInfo const& /*spellEffectInfo*/, Unit* victim, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
    {
        pctMod *= RogueAssassination::TargetFactor(GetCaster(), victim, GetSpellInfo()->Id);
    }

    void Register() override
    {
        CalcDamage += SpellCalcDamageFn(spell_rog_assassination_target_damage::CalculateDamage);
    }
};

// 703 - Garrote, 1943 - Rupture, 2818 - Deadly Poison, 360194 - Deathmark, 385627 - Kingsbane
// Lethal Dose 381640 and Zoldyck Recipe 381798
class spell_rog_assassination_target_periodic_damage : public AuraScript
{
    void CalculateDamage(AuraEffect const* /*aurEff*/, Unit const* victim, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
    {
        if (Unit const* caster = GetCaster())
            pctMod *= RogueAssassination::TargetFactor(caster, victim, GetId());
    }

    void Register() override
    {
        DoEffectCalcDamageAndHealing += AuraEffectCalcDamageFn(spell_rog_assassination_target_periodic_damage::CalculateDamage,
            m_scriptSpellId == RogueAssassination::Kingsbane ? EFFECT_3 : EFFECT_0, SPELL_AURA_PERIODIC_DAMAGE);
    }
};

// 14190 - Seal Fate
// The attacks that generate combo points; Mutilate's points belong to its cast and Fan of Knives' to their own spell, but their strikes count.
class spell_rog_seal_fate : public AuraScript
{
    bool CheckProc(ProcEventInfo& eventInfo)
    {
        using namespace RogueAssassination;
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        if (!spellInfo || spellInfo->Id == 185565) // Poisoned Knife
            return false;
        return spellInfo->Id == MutilateMainHand || spellInfo->Id == MutilateOffHand || spellInfo->Id == FanOfKnives
            || std::ranges::any_of(spellInfo->GetEffects(), [](SpellEffectInfo const& effect)
            {
                return effect.IsEffect(SPELL_EFFECT_ENERGIZE) && effect.MiscValue == POWER_COMBO_POINTS && effect.BasePoints > 0.0f;
            });
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_rog_seal_fate::CheckProc);
    }
};

// 421976 - Caustic Spatter
// EFFECT_0 percent of the rogue's Nature damage on the target splashes to the enemies near it.
class spell_rog_caustic_spatter : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ RogueAssassination::CausticSpatterDamage });
    }

    bool CheckProc(ProcEventInfo& eventInfo)
    {
        using namespace RogueAssassination;
        DamageInfo const* damageInfo = eventInfo.GetDamageInfo();
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        return damageInfo && spellInfo && damageInfo->GetDamage() && (damageInfo->GetSchoolMask() & SPELL_SCHOOL_MASK_NATURE)
            && eventInfo.GetActor() && eventInfo.GetActor()->GetGUID() == GetCasterGUID()
            && spellInfo->Id != CausticSpatterDamage && spellInfo->Id != SingularFocusDamage;
    }

    void HandleProc(AuraEffect* aurEff, ProcEventInfo& eventInfo)
    {
        if (int32 const splash = int32(CalculatePct(float(eventInfo.GetDamageInfo()->GetDamage()), float(aurEff->GetAmount()))); splash > 0)
            eventInfo.GetActor()->CastSpell(GetTarget(), RogueAssassination::CausticSpatterDamage, CastSpellExtraArgs(TRIGGERED_FULL_MASK).AddSpellBP0(splash));
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_rog_caustic_spatter::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_rog_caustic_spatter::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 421979 - Caustic Spatter
class spell_rog_caustic_spatter_damage : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets) const
    {
        targets.remove(GetExplTargetWorldObject());
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_rog_caustic_spatter_damage::FilterTargets, EFFECT_0, TARGET_UNIT_DEST_AREA_ENEMY);
    }
};

// 2823 - Deadly Poison, 8679 - Wound Poison, 315584 - Instant Poison, 381664 - Amplifying Poison
// 3408 - Crippling Poison, 5761 - Numbing Poison, 381637 - Atrophic Poison
class spell_rog_weapon_poison : public SpellScript
{
    void HandleAfterCast()
    {
        RogueAssassination::TrimWeaponPoisons(GetCaster(), IsLethalPoison(GetSpellInfo()->Id), GetSpellInfo()->Id);
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_rog_weapon_poison::HandleAfterCast);
    }
};

// 381801 - Dragon-Tempered Blades
class spell_rog_dragon_tempered_blades : public AuraScript
{
    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        for (bool lethal : { true, false })
            RogueAssassination::TrimWeaponPoisons(GetTarget(), lethal, 0);
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_rog_dragon_tempered_blades::HandleRemove, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 32645 - Envenom, 1943 - Rupture, 408 - Kidney Shot
// Deathstalker's Mark 457052: a finisher of EFFECT_1 or more combo points consumes an application on its target, none while Darkest Night
// 457280 waits. Envenom with that many uses Darkest Night: a critical strike with EFFECT_1 percent damage that marks the target anew.
class spell_rog_deathstalker_finisher : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        using namespace RogueAssassination;
        return ValidateSpellInfo({ DeathstalkersMark, DeathstalkersMarkDamage, UnshakeableDrive, MassCasualty })
            && ValidateSpellEffect({ { DarkestNight, EFFECT_3 }, { DeathstalkersMarkTalent, EFFECT_1 } });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(RogueAssassination::DeathstalkersMarkTalent);
    }

    void HandleBeforeCast()
    {
        using namespace RogueAssassination;
        _spendsEnough = GetSpell()->GetPowerTypeCostAmount(POWER_COMBO_POINTS).value_or(0) >= int32(AuraAmount(GetCaster(), DeathstalkersMarkTalent, EFFECT_1));
        _darkestNight = GetCaster()->HasAura(DarkestNight);
    }

    bool UsesDarkestNight() const { return _darkestNight && _spendsEnough && GetSpellInfo()->Id == RogueAssassination::Envenom; }

    void CalculateDamage(SpellEffectInfo const& /*spellEffectInfo*/, Unit* /*victim*/, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
    {
        if (UsesDarkestNight())
            AddPct(pctMod, RogueAssassination::AuraAmount(GetCaster(), RogueAssassination::DarkestNight, EFFECT_1));
    }

    void CalculateCrit(Unit const* /*victim*/, float& critChance)
    {
        if (UsesDarkestNight())
            critChance += RogueAssassination::AuraAmount(GetCaster(), RogueAssassination::DarkestNight, EFFECT_3);
    }

    void HandleAfterHit()
    {
        if (Unit* target = GetHitUnit(); target && target != GetCaster())
            _target = target;
    }

    void HandleAfterCast()
    {
        using namespace RogueAssassination;
        Unit* caster = GetCaster();
        if (!_target || !_spendsEnough)
            return;
        if (UsesDarkestNight())
        {
            int32 const stacks = int32(AuraAmount(caster, DarkestNight, EFFECT_2));
            caster->RemoveAurasDueToSpell(DarkestNight);
            ApplyMarks(caster, _target, stacks);
        }
        else if (!_darkestNight)
            ConsumeMark(caster, _target);
    }

    void Register() override
    {
        BeforeCast += SpellCastFn(spell_rog_deathstalker_finisher::HandleBeforeCast);
        if (m_scriptSpellId == RogueAssassination::Envenom)
        {
            CalcDamage += SpellCalcDamageFn(spell_rog_deathstalker_finisher::CalculateDamage);
            OnCalcCritChance += SpellOnCalcCritChanceFn(spell_rog_deathstalker_finisher::CalculateCrit);
        }
        AfterHit += SpellHitFn(spell_rog_deathstalker_finisher::HandleAfterHit);
        AfterCast += SpellCastFn(spell_rog_deathstalker_finisher::HandleAfterCast);
    }

    Unit* _target = nullptr;
    bool _spendsEnough = false;
    bool _darkestNight = false;
};

// 457129 - Deathstalker's Mark
class spell_rog_deathstalkers_mark : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ RogueAssassination::DarkestNight, RogueAssassination::MarkForDeathEnabler });
    }

    // Mark for Death 1293340 is castable while the rogue has this aura: a mark stands on an enemy.
    void HandleApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (Unit* caster = GetCaster())
            caster->CastSpell(caster, RogueAssassination::MarkForDeathEnabler, CastSpellExtraArgs(TRIGGERED_FULL_MASK));
    }

    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (Unit* caster = GetCaster())
            caster->RemoveAurasDueToSpell(RogueAssassination::MarkForDeathEnabler);
        if (GetTargetApplication()->GetRemoveMode() == AURA_REMOVE_BY_DEATH)
            if (Unit* caster = GetCaster())
                RogueAssassination::GainDarkestNight(caster);
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_rog_deathstalkers_mark::HandleApply, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
        AfterEffectRemove += AuraEffectRemoveFn(spell_rog_deathstalkers_mark::HandleRemove, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 1293340 - Mark for Death
class spell_rog_mark_for_death : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ RogueAssassination::DeathstalkersMark });
    }

    SpellCastResult CheckMark()
    {
        Unit const* marked = RogueAssassination::MarkedEnemy(GetCaster());
        return marked && marked != GetExplTargetUnit() ? SPELL_CAST_OK : SPELL_FAILED_BAD_TARGETS;
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        using namespace RogueAssassination;
        Unit* caster = GetCaster();
        Unit* marked = MarkedEnemy(caster);
        if (!marked || marked == GetHitUnit())
            return;
        int32 const stacks = marked->GetAura(DeathstalkersMark, caster->GetGUID())->GetStackAmount();
        marked->RemoveAurasDueToSpell(DeathstalkersMark, caster->GetGUID());
        CastMark(caster, GetHitUnit(), stacks);
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_rog_mark_for_death::CheckMark);
        OnEffectHitTarget += SpellEffectFn(spell_rog_mark_for_death::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 1273061 - Mass Casualty
// EFFECT_0 percent of the mark's damage on the other enemies with the rogue's Rupture.
class spell_rog_mass_casualty : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets) const
    {
        ObjectGuid const* marked = std::any_cast<ObjectGuid>(&GetSpell()->m_customArg);
        targets.remove_if([marked, rogue = GetCaster()->GetGUID()](WorldObject const* object)
        {
            Unit const* unit = object->ToUnit();
            return !unit || (marked && unit->GetGUID() == *marked) || !unit->HasAura(RogueAssassination::Rupture, rogue);
        });
    }

    void CalculateDamage(SpellEffectInfo const& /*spellEffectInfo*/, Unit* /*victim*/, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
    {
        pctMod *= RogueAssassination::AuraAmount(GetCaster(), RogueAssassination::MassCasualtyTalent, EFFECT_0) / 100.0f;
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_rog_mass_casualty::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
        CalcDamage += SpellCalcDamageFn(spell_rog_mass_casualty::CalculateDamage);
    }
};

// 457054 - Hunt Them Down
class spell_rog_hunt_them_down : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ RogueAssassination::HuntThemDownDamage });
    }

    bool CheckProc(ProcEventInfo& eventInfo)
    {
        return eventInfo.GetActionTarget() && eventInfo.GetActionTarget()->HasAura(RogueAssassination::DeathstalkersMark, GetTarget()->GetGUID());
    }

    void HandleProc(AuraEffect* /*aurEff*/, ProcEventInfo& eventInfo)
    {
        GetTarget()->CastSpell(eventInfo.GetActionTarget(), RogueAssassination::HuntThemDownDamage, CastSpellExtraArgs(TRIGGERED_FULL_MASK));
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_rog_hunt_them_down::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_rog_hunt_them_down::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 457055 - Singular Focus
// Auto attacks, Caustic Spatter and Hunt Them Down send none: no logged Singular Focus hit follows one of them.
class spell_rog_singular_focus : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ RogueAssassination::SingularFocusDamage });
    }

    bool CheckProc(ProcEventInfo& eventInfo)
    {
        using namespace RogueAssassination;
        DamageInfo const* damageInfo = eventInfo.GetDamageInfo();
        return damageInfo && damageInfo->GetDamage() && eventInfo.GetActionTarget() && eventInfo.GetActionTarget() != GetTarget()
            && eventInfo.GetSpellInfo() && eventInfo.GetSpellInfo()->Id != SingularFocusDamage && eventInfo.GetSpellInfo()->Id != CausticSpatterDamage
            && eventInfo.GetSpellInfo()->Id != HuntThemDownDamage
            && !eventInfo.GetActionTarget()->HasAura(DeathstalkersMark, GetTarget()->GetGUID());
    }

    void HandleProc(AuraEffect* aurEff, ProcEventInfo& eventInfo)
    {
        using namespace RogueAssassination;
        Unit* marked = MarkedEnemy(GetTarget());
        if (!marked || !marked->IsAlive())
            return;
        if (int32 const damage = int32(CalculatePct(float(eventInfo.GetDamageInfo()->GetDamage()), float(aurEff->GetAmount()))); damage > 0)
            GetTarget()->CastSpell(marked, SingularFocusDamage, CastSpellExtraArgs(TRIGGERED_FULL_MASK).AddSpellBP0(damage));
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_rog_singular_focus::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_rog_singular_focus::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

void AddSC_rogue_spell_scripts()
{
    RegisterSpellScript(spell_rog_garrote);
    RegisterSpellScript(spell_rog_rupture_duration);
    RegisterSpellScript(spell_rog_unshakeable_drive);
    RegisterSpellScript(spell_rog_fan_of_knives);
    RegisterSpellScript(spell_rog_crimson_tempest);
    RegisterSpellScript(spell_rog_kingsbane_strike);
    RegisterSpellScript(spell_rog_kingsbane_aura);
    RegisterSpellScript(spell_rog_lethal_poison_application);
    RegisterSpellScript(spell_rog_deathmark);
    RegisterSpellScript(spell_rog_assassination_target_damage);
    RegisterSpellScript(spell_rog_assassination_target_periodic_damage);
    RegisterSpellScript(spell_rog_seal_fate);
    RegisterSpellScript(spell_rog_caustic_spatter);
    RegisterSpellScript(spell_rog_caustic_spatter_damage);
    RegisterSpellScript(spell_rog_weapon_poison);
    RegisterSpellScript(spell_rog_dragon_tempered_blades);
    RegisterSpellScript(spell_rog_deathstalker_finisher);
    RegisterSpellScript(spell_rog_deathstalkers_mark);
    RegisterSpellScript(spell_rog_mark_for_death);
    RegisterSpellScript(spell_rog_mass_casualty);
    RegisterSpellScript(spell_rog_hunt_them_down);
    RegisterSpellScript(spell_rog_singular_focus);
    RegisterSpellScript(spell_rog_shroud_of_concealment);
    RegisterSpellScript(spell_rog_danse_macabre);
    RegisterSpellScript(spell_rog_subtlety_generator);
    RegisterSpellScript(spell_rog_subtlety_finisher);
    RegisterSpellScript(spell_rog_subtlety_strike);
    RegisterSpellScript(spell_rog_find_weakness);
    RegisterSpellScript(spell_rog_goremaws_bite_bleed);
    RegisterSpellScript(spell_rog_goremaws_bite_pool);
    RegisterSpellScript(spell_rog_goremaws_bite_echo);
    RegisterSpellScript(spell_rog_nimble_flurry_copy);
    RegisterSpellScript(spell_rog_nimble_flurry);
    RegisterSpellScript(spell_rog_instant_poison);
    RegisterSpellScript(spell_rog_instant_poison_damage);
    RegisterSpellScript(spell_rog_shadow_blades);
    RegisterSpellScript(spell_rog_shadow_techniques);
    RegisterSpellScript(spell_rog_lingering_shadow);
    RegisterSpellScript(spell_rog_deepening_shadows);
    RegisterSpellScript(spell_rog_stealth_talents);
    RegisterSpellScript(spell_rog_shadow_dance);
    RegisterSpellScript(spell_rog_exhilarating_execution);
    RegisterSpellScript(spell_rog_cold_blooded_killer);
    RegisterSpellScript(spell_rog_slice_and_dice_recuperator);
    RegisterSpellScript(spell_rog_thousand_cuts);
    RegisterSpellScript(spell_rog_finisher_combo_point_damage);
    RegisterSpellScript(spell_rog_outlaw_tier_set_4pc);
    RegisterSpellScript(spell_rog_roll_the_bones_sets);
    RegisterSpellScript(spell_rog_keep_it_rolling);
    RegisterSpellScript(spell_rog_sinister_strike_opportunity);
    RegisterSpellScript(spell_rog_opportunity_buff);
    RegisterSpellScript(spell_rog_pistol_shot_opportunity);
    RegisterSpellScript(spell_rog_airborne_irritant);
    RegisterSpellScript(spell_rog_airborne_irritant_target_selection);
    RegisterSpellScript(spell_rog_backstab);
    RegisterSpellScript(spell_rog_blackjack);
    RegisterSpellScript(spell_rog_blade_flurry);
    RegisterSpellScript(spell_rog_cheat_death);
    RegisterSpellScript(spell_rog_cloaked_in_shadows);
    RegisterSpellScript(spell_rog_deadly_poison);
    RegisterSpellScript(spell_rog_envenom);
    RegisterSpellScript(spell_rog_grappling_hook);
    RegisterSpellScript(spell_rog_honor_among_thieves);
    RegisterSpellScript(spell_rog_improved_garrote);
    RegisterSpellScript(spell_rog_improved_garrote_damage);
    RegisterSpellScript(spell_rog_improved_shiv);
    RegisterSpellScript(spell_rog_leeching_poison);
    RegisterSpellScript(spell_rog_mastery_main_gauche);
    RegisterSpellScript(spell_rog_night_terrors);
    RegisterSpellScript(spell_rog_pickpocket);
    RegisterSpellScript(spell_rog_poisoned_knife);
    RegisterSpellScript(spell_rog_premeditation);
    RegisterSpellScript(spell_rog_premeditation_proc);
    RegisterSpellScript(spell_rog_prey_on_the_weak);
    RegisterSpellScript(spell_rog_restless_blades);
    RegisterSpellScript(spell_rog_roll_the_bones);
    RegisterSpellScript(spell_rog_rupture);
    RegisterSpellScript(spell_rog_ruthlessness);
    RegisterSpellScript(spell_rog_shadowstrike);
    RegisterSpellScript(spell_rog_strike_ends_stealth);
    RegisterSpellScript(spell_rog_shadow_focus);
    RegisterSpellScript(spell_rog_shot_in_the_dark);
    RegisterSpellScript(spell_rog_shot_in_the_dark_buff);
    RegisterSpellScript(spell_rog_shuriken_storm);
    RegisterSpellScript(spell_rog_shuriken_tornado);
    RegisterSpellScript(spell_rog_soothing_darkness);
    RegisterSpellScript(spell_rog_stealth);
    RegisterSpellScript(spell_rog_swift_slasher);
    RegisterSpellScript(spell_rog_symbols_of_death);
    RegisterSpellAndAuraScriptPair(spell_rog_tricks_of_the_trade, spell_rog_tricks_of_the_trade_aura);
    RegisterSpellScript(spell_rog_tricks_of_the_trade_proc);
    RegisterSpellScript(spell_rog_turn_the_tables);
    RegisterSpellScript(spell_rog_turn_the_tables_periodic_check);
    RegisterSpellScript(spell_rog_vanish);
    RegisterSpellScript(spell_rog_vanish_aura);
    RegisterSpellScript(spell_rog_venomous_wounds);
    RegisterSpellScript(spell_rog_unseen_blade_trigger);
    RegisterSpellScript(spell_rog_coup_de_grace);
    RegisterSpellScript(spell_rog_coup_de_grace_damage);
    RegisterSpellAndAuraScriptPair(spell_rog_killing_spree, spell_rog_killing_spree_aura);
    RegisterSpellScript(spell_rog_alacrity);
    RegisterSpellScript(spell_rog_fatal_flourish);
    RegisterSpellScript(spell_rog_smokescreen);
    RegisterSpellScript(spell_rog_killing_spree_strike);
    RegisterSpellScript(spell_rog_unseen_blade);
    RegisterSpellScript(spell_rog_supercharger);
    RegisterSpellScript(spell_rog_blade_rush);
    RegisterSpellScript(spell_rog_blade_rush_damage);
    RegisterSpellScript(spell_rog_blade_flurry_cast);
    RegisterSpellScript(spell_rog_blade_flurry_strike);
    RegisterSpellScript(spell_rog_blade_flurry_copy);
    RegisterSpellAndAuraScriptPair(spell_rog_adrenaline_rush, spell_rog_adrenaline_rush_aura);
    RegisterSpellScript(spell_rog_preparation);
    RegisterSpellScript(spell_rog_thistle_tea);
    RegisterSpellScript(spell_rog_danger_sense);
}
