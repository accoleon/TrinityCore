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
 * Scripts for spells with SPELLFAMILY_DRUID and SPELLFAMILY_GENERIC spells used by druid players.
 * Ordered alphabetically using scriptname.
 * Scriptnames of files in this file should be prefixed with "spell_dru_".
 */

#include "AreaTrigger.h"
#include "AreaTriggerAI.h"
#include "ScriptMgr.h"
#include "CellImpl.h"
#include "Containers.h"
#include "DB2Stores.h"
#include "FluidFormRules.h"
#include "G3DPosition.hpp"
#include "GameTime.h"
#include "GridNotifiersImpl.h"
#include "Group.h"
#include "Log.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "Spell.h"
#include "SpellAuraEffects.h"
#include "SpellDamageRules.h"
#include "SpellHistory.h"
#include "SpellMgr.h"
#include "ScriptedCreature.h"
#include "SpellScript.h"
#include "TaskScheduler.h"

enum DruidCreatures
{
    NPC_DRUID_EFFLORESCENCE                    = 47649,
};

enum DruidSpells
{
    SPELL_DRUID_ABUNDANCE                      = 207383,
    SPELL_DRUID_BERSERK_CAT                    = 106951,
    SPELL_DRUID_SAVAGE_FURY_TALENT             = 449645,
    SPELL_DRUID_DREADFUL_WOUND_TALENT          = 441809,
    SPELL_DRUID_DREADFUL_WOUND                 = 441812,
    SPELL_DRUID_TWIN_CLAW_CAT                  = 1271636,
    SPELL_DRUID_TIGERS_FURY                    = 5217,
    SPELL_DRUID_OVERFLOWING_POWER              = 405189,
    SPELL_DRUID_COILED_TO_SPRING               = 449537,
    SPELL_DRUID_COILED_TO_SPRING_BUFF          = 449538,
    SPELL_DRUID_RAMPANT_FEROCITY_TALENT        = 391709,
    SPELL_DRUID_RAMPANT_FEROCITY               = 391710,
    SPELL_DRUID_SABERTOOTH_TALENT              = 202031,
    SPELL_DRUID_SABERTOOTH                     = 391722,
    SPELL_DRUID_SAVAGE_FURY                    = 449646,
    SPELL_DRUID_FERAL_FRENZY_STRIKE            = 274838,
    SPELL_DRUID_KILLING_STRIKES                = 441824,
    SPELL_DRUID_KILLING_STRIKES_COMBAT         = 441827,
    SPELL_DRUID_PRIMAL_WRATH                   = 285381,
    SPELL_DRUID_FEROCIOUS_BITE                 = 22568,
    SPELL_DRUID_RAVAGE_CAT                     = 441591,
    SPELL_DRUID_RIP                            = 1079,
    SPELL_DRUID_SOUL_OF_THE_FOREST_CAT         = 158476,
    SPELL_DRUID_SOUL_OF_THE_FOREST_ENERGIZE    = 114113,
    SPELL_DRUID_LIMB_FROM_LIMB                 = 1271540,
    SPELL_DRUID_MOMENT_OF_CLARITY              = 236068,
    SPELL_DRUID_RAVAGE_FEROCIOUS_BITE_OVERRIDE = 441585,
    SPELL_DRUID_ABUNDANCE_EFFECT               = 207640,
    SPELL_DRUID_ASTRAL_COMMUNION_ENERGIZE      = 450599,
    SPELL_DRUID_ASTRAL_COMMUNION_TALENT        = 450598,
    SPELL_DRUID_ASTRAL_SMOLDER_DAMAGE          = 394061,
    SPELL_DRUID_BALANCE_T10_BONUS              = 70718,
    SPELL_DRUID_BALANCE_T10_BONUS_PROC         = 70721,
    SPELL_DRUID_BARKSKIN                       = 22812,
    SPELL_DRUID_BEAR_FORM                      = 5487,
    SPELL_DRUID_BLESSING_OF_CENARIUS           = 40452,
    SPELL_DRUID_BLESSING_OF_ELUNE              = 40446,
    SPELL_DRUID_BLESSING_OF_REMULOS            = 40445,
    SPELL_DRUID_BLESSING_OF_THE_CLAW           = 28750,
    SPELL_DRUID_BERSERK_BEAR                   = 50334,
    SPELL_DRUID_INCARNATION_GUARDIAN           = 102558,
    SPELL_DRUID_BLOOD_FRENZY_RAGE_GAIN         = 203961,
    SPELL_DRUID_BRAMBLES_DAMAGE_AURA           = 213709,
    SPELL_DRUID_BRAMBLES_PASSIVE               = 203953,
    SPELL_DRUID_BRAMBLES_REFLECT               = 203958,
    SPELL_DRUID_BRISTLING_FUR_GAIN_RAGE        = 204031,
    SPELL_DRUID_CAT_FORM                       = 768,
    SPELL_DRUID_CRASHING_STAR_TALENT           = 468978,
    SPELL_DRUID_CRASHING_STAR_DAMAGE           = 468981,
    SPELL_DRUID_CULTIVATION                    = 200390,
    SPELL_DRUID_CULTIVATION_HEAL               = 200389,
    SPELL_DRUID_CURIOUS_BRAMBLEPATCH           = 330670,
    SPELL_DRUID_DREAMSTATE                     = 450346,
    SPELL_DRUID_DREAM_OF_CENARIUS              = 372152,
    SPELL_DRUID_DREAM_OF_CENARIUS_COOLDOWN     = 372523,
    SPELL_DRUID_EARTHWARDEN_AURA               = 203975,
    SPELL_DRUID_ECLIPSE_DUMMY                  = 79577,
    SPELL_DRUID_ECLIPSE_LUNAR_AURA             = 48518,
    SPELL_DRUID_ECLIPSE_LUNAR_SPELL_CNT        = 326055,
    SPELL_DRUID_ECLIPSE_OOC                    = 329910,
    SPELL_DRUID_ECLIPSE_SOLAR_AURA             = 48517,
    SPELL_DRUID_ECLIPSE_SOLAR_SPELL_CNT        = 326053,
    SPELL_DRUID_ECLIPSE_VISUAL_LUNAR           = 93431,
    SPELL_DRUID_ECLIPSE_VISUAL_SOLAR           = 93430,
    SPELL_DRUID_EFFLORESCENCE_AURA             = 81262,
    SPELL_DRUID_EFFLORESCENCE_HEAL             = 81269,
    SPELL_DRUID_ELUNES_FAVORED                 = 370586,
    SPELL_DRUID_ELUNES_FAVORED_PROC            = 370588,
    SPELL_DRUID_ELUNES_FAVORED_HEAL            = 370602,
    SPELL_DRUID_EMBRACE_OF_THE_DREAM_EFFECT    = 392146,
    SPELL_DRUID_EMBRACE_OF_THE_DREAM_HEAL      = 392147,
    SPELL_DRUID_ENTANGLING_ROOTS               = 339,
    SPELL_DRUID_EXHILARATE                     = 28742,
    SPELL_DRUID_FORM_AQUATIC_PASSIVE           = 276012,
    SPELL_DRUID_FORM_AQUATIC                   = 1066,
    SPELL_DRUID_FORM_FLIGHT                    = 33943,
    SPELL_DRUID_FORM_STAG                      = 165961,
    SPELL_DRUID_FORM_SWIFT_FLIGHT              = 40120,
    SPELL_DRUID_FORMS_TRINKET_BEAR             = 37340,
    SPELL_DRUID_FORMS_TRINKET_CAT              = 37341,
    SPELL_DRUID_FORMS_TRINKET_MOONKIN          = 37343,
    SPELL_DRUID_FORMS_TRINKET_NONE             = 37344,
    SPELL_DRUID_FORMS_TRINKET_TREE             = 37342,
    SPELL_DRUID_FLOWER_WALK                    = 439901,
    SPELL_DRUID_FLOWER_WALK_HEAL               = 439902,
    SPELL_DRUID_FULL_MOON                      = 274283,
    SPELL_DRUID_FURY_OF_ELUNE                  = 202770,
    SPELL_DRUID_FURY_OF_ELUNE_DAMAGE           = 211545,
    SPELL_DRUID_THE_LIGHT_OF_ELUNE             = 428655,
    SPELL_DRUID_BOUNDLESS_MOONLIGHT            = 424058,
    SPELL_DRUID_BOUNDLESS_MOONLIGHT_FLASH      = 428682,
    SPELL_DRUID_GUARDIAN_PASSIVE               = 137010,
    SPELL_DRUID_GALACTIC_GUARDIAN_AURA         = 213708,
    SPELL_DRUID_GERMINATION                    = 155675,
    SPELL_DRUID_GLYPH_OF_STARS                 = 114301,
    SPELL_DRUID_GLYPH_OF_STARS_VISUAL          = 114302,
    SPELL_DRUID_GORE_PROC                      = 93622,
    SPELL_DRUID_GROWL                          = 6795,
    SPELL_DRUID_GUARDIAN_OF_ELUNE_AURA         = 213680,
    SPELL_DRUID_HALF_MOON                      = 274282,
    SPELL_DRUID_HALF_MOON_OVERRIDE             = 274297,
    SPELL_DRUID_HARMONIOUS_BLOOMING            = 392256,
    SPELL_DRUID_IDOL_OF_FERAL_SHADOWS          = 34241,
    SPELL_DRUID_IDOL_OF_WORSHIP                = 60774,
    SPELL_DRUID_INCARNATION                    = 117679,
    SPELL_DRUID_INCARNATION_KING_OF_THE_JUNGLE = 102543,
    SPELL_DRUID_INCARNATION_TREE_OF_LIFE       = 33891,
    SPELL_DRUID_INNER_PEACE                    = 197073,
    SPELL_DRUID_INNERVATE                      = 29166,
    SPELL_DRUID_INNERVATE_RANK_2               = 326228,
    SPELL_DRUID_INFUSION                       = 37238,
    SPELL_DRUID_LANGUISH                       = 71023,
    SPELL_DRUID_LIFEBLOOM_FINAL_HEAL           = 33778,
    SPELL_DRUID_LIFETREADING                   = 1217941,
    SPELL_DRUID_LIFETREADING_EFFLORESCENCE     = 1232285,
    SPELL_DRUID_LUNAR_BEAM_HEAL                = 204069,
    SPELL_DRUID_LUNATION                       = 429539,
    SPELL_DRUID_LUNAR_BEAM_DAMAGE              = 414613,
    SPELL_DRUID_LUNAR_INSPIRATION_OVERRIDE     = 155627,
    SPELL_DRUID_LUNAR_WRATH                    = 1253600,
    SPELL_DRUID_MAIM_STUN                      = 203123,
    SPELL_DRUID_MANGLE                         = 33917,
    SPELL_DRUID_MANGLE_TALENT                  = 231064,
    SPELL_DRUID_MASS_ENTANGLEMENT              = 102359,
    SPELL_DRUID_MATTED_FUR                     = 385786,
    SPELL_DRUID_MOONFIRE                       = 8921,
    SPELL_DRUID_MOONFIRE_DAMAGE                = 164812,
    SPELL_DRUID_MOONLESS_NIGHT                 = 400278,
    SPELL_DRUID_MOONLESS_NIGHT_DAMAGE          = 400360,
    SPELL_DRUID_NATURES_GRACE_TALENT           = 450347,
    SPELL_DRUID_NEW_MOON                       = 274281,
    SPELL_DRUID_NEW_MOON_OVERRIDE              = 274295,
    SPELL_DRUID_ORBIT_BREAKER                  = 383197,
    SPELL_DRUID_ORBIT_BREAKER_STACKS           = 1303480,
    SPELL_DRUID_ORBITAL_STRIKE_AREATRIGGER     = 390381,
    SPELL_DRUID_ORBITAL_STRIKE_DAMAGE          = 361237,
    SPELL_DRUID_POWER_OF_THE_ARCHDRUID         = 392302,
    SPELL_DRUID_PROWL                          = 5215,
    SPELL_DRUID_PULVERIZE                      = 80313,
    SPELL_DRUID_RAKE_STUN                      = 163505,
    SPELL_DRUID_RED_MOON                       = 1252871,
    SPELL_DRUID_REGROWTH                       = 8936,
    SPELL_DRUID_REJUVENATION                   = 774,
    SPELL_DRUID_REJUVENATION_GERMINATION       = 155777,
    SPELL_DRUID_REJUVENATION_T10_PROC          = 70691,
    SPELL_DRUID_RESTORATION_T10_2P_BONUS       = 70658,
    SPELL_DRUID_SAVAGE_ROAR                    = 62071,
    SPELL_DRUID_SHOOTING_STARS                 = 202342,
    SPELL_DRUID_SHOOTING_STARS_DAMAGE          = 202497,
    SPELL_DRUID_SOLSTICE_BUFF                  = 343648,
    SPELL_DRUID_SKULL_BASH_CHARGE              = 221514,
    SPELL_DRUID_SKULL_BASH_INTERRUPT           = 93985,
    SPELL_DRUID_SPRING_BLOSSOMS                = 207385,
    SPELL_DRUID_SPRING_BLOSSOMS_HEAL           = 207386,
    SPELL_DRUID_STAR_BURST                     = 356474,
    SPELL_DRUID_STELLAR_FLARE                  = 202347,
    SPELL_DRUID_SUNFIRE_DAMAGE                 = 164815,
    SPELL_DRUID_SURVIVAL_INSTINCTS             = 50322,
    SPELL_DRUID_TRAVEL_FORM                    = 783,
    SPELL_DRUID_TRAVEL_FORM_RANK_2             = 159456,
    SPELL_DRUID_TREE_OF_LIFE                   = 33891,
    SPELL_DRUID_THRASH_BEAR                    = 77758,
    SPELL_DRUID_THRASH_BEAR_BLEED              = 192090,
    SPELL_DRUID_THRASH_CAT                     = 106830,
    SPELL_DRUID_THRASH_CAT_BLEED               = 405233,
    SPELL_DRUID_THRASH_PULVERIZE_TRIGGER       = 158790,
    SPELL_DRUID_TWIN_MOONS                     = 279620,
    SPELL_DRUID_TWIN_MOONFIRE                  = 372567,
    SPELL_DRUID_UMBRAL_EMBRACE                 = 393763,
    SPELL_DRUID_UMBRAL_INSPIRATION_TALENT      = 450418,
    SPELL_DRUID_UMBRAL_INSPIRATION_AURA        = 450419,
    SPELL_DRUID_URSOCS_FURY_SHIELD             = 372505,
    SPELL_DRUID_YSERAS_GIFT_HEAL_PARTY         = 145110,
    SPELL_DRUID_YSERAS_GIFT_HEAL_SELF          = 145109
};

// The combo points a Cat Form finisher counts for: those it spent, or 5 for the free Ferocious Bite 22568 or Ravage 441591 of
// Apex Predator's Craving 391882, which spends none; 0 for any other spell.
static int32 GetFinisherComboPoints(Spell const* spell)
{
    if (int32 spent = spell->GetPowerTypeCostAmount(POWER_COMBO_POINTS).value_or(0); spent > 0)
        return spent;

    switch (spell->GetSpellInfo()->Id)
    {
        case SPELL_DRUID_FEROCIOUS_BITE:
        case SPELL_DRUID_RAVAGE_CAT:
            return 5;
        default:
            return 0;
    }
}

// 774 - Rejuvenation
// 155777 - Rejuvenation (Germination)
class spell_dru_abundance : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DRUID_ABUNDANCE, SPELL_DRUID_ABUNDANCE_EFFECT });
    }

    void HandleOnApplyOrReapply(AuraEffect const* aurEff, AuraEffectHandleModes mode) const
    {
        Unit* caster = GetCaster();
        if (!caster || !caster->HasAura(SPELL_DRUID_ABUNDANCE))
            return;

        // Note: caster only casts Abundance when first applied on the target, otherwise that given stack is refreshed.
        if (mode & AURA_EFFECT_HANDLE_REAL)
            caster->CastSpell(caster, SPELL_DRUID_ABUNDANCE_EFFECT, CastSpellExtraArgs().SetTriggeringAura(aurEff));
        else if (Aura* abundanceAura = caster->GetAura(SPELL_DRUID_ABUNDANCE_EFFECT))
            abundanceAura->RefreshDuration();
    }

    void HandleOnRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/) const
    {
        Unit* caster = GetCaster();
        if (!caster)
            return;

        if (Aura* abundanceEffect = caster->GetAura(SPELL_DRUID_ABUNDANCE_EFFECT))
            abundanceEffect->ModStackAmount(-1);
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_dru_abundance::HandleOnApplyOrReapply, EFFECT_0, SPELL_AURA_PERIODIC_HEAL, AURA_EFFECT_HANDLE_REAL_OR_REAPPLY_MASK);
        AfterEffectRemove += AuraEffectRemoveFn(spell_dru_abundance::HandleOnRemove, EFFECT_0, SPELL_AURA_PERIODIC_HEAL, AURA_EFFECT_HANDLE_REAL);
    }
};

// 102560 - Incarnation: Chosen of Elune
// 194223 - Celestial Alignment
// 383410 - Celestial Alignment
// 390414 - Incarnation: Chosen of Elune
class spell_dru_astral_communion_celestial_alignment : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DRUID_ASTRAL_COMMUNION_TALENT, SPELL_DRUID_ASTRAL_COMMUNION_ENERGIZE });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_DRUID_ASTRAL_COMMUNION_TALENT);
    }

    void Energize() const
    {
        GetCaster()->CastSpell(GetCaster(), SPELL_DRUID_ASTRAL_COMMUNION_ENERGIZE, CastSpellExtraArgs()
            .SetTriggeringSpell(GetSpell())
            .SetTriggerFlags(TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR));
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_dru_astral_communion_celestial_alignment::Energize);
    }
};

// 394058 - Astral Smolder
class spell_dru_astral_smolder : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_DRUID_ASTRAL_SMOLDER_DAMAGE, EFFECT_0 } })
            && sSpellMgr->AssertSpellInfo(SPELL_DRUID_ASTRAL_SMOLDER_DAMAGE, DIFFICULTY_NONE)->GetEffect(EFFECT_0).GetPeriodicTickCount() > 0;
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo const& eventInfo)
    {
        PreventDefaultAction();

        SpellEffectInfo const& astralSmolderDmg = sSpellMgr->AssertSpellInfo(SPELL_DRUID_ASTRAL_SMOLDER_DAMAGE, GetCastDifficulty())->GetEffect(EFFECT_0);
        SpellEffectValue pct = aurEff->GetAmount();

        SpellEffectValue amount = CalculatePct(eventInfo.GetDamageInfo()->GetDamage(), pct) / astralSmolderDmg.GetPeriodicTickCount();

        CastSpellExtraArgs args(aurEff);
        args.AddSpellMod(SPELLVALUE_BASE_POINT0, amount);
        GetTarget()->CastSpell(eventInfo.GetActionTarget(), SPELL_DRUID_ASTRAL_SMOLDER_DAMAGE, args);
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_dru_astral_smolder::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

class spell_dru_base_transformer : public SpellScript
{
protected:
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ GetShapeshiftFormSpell() });
    }

    void HandleOnCast()
    {
        // Change into cat form
        if (GetCaster()->GetShapeshiftForm() != GetShapeshiftForm())
            GetCaster()->CastSpell(GetCaster(), GetShapeshiftFormSpell(), true);
    }

    void Register() override
    {
        BeforeCast += SpellCastFn(spell_dru_base_transformer::HandleOnCast);
    }

    virtual bool ToCatForm() const = 0;

    ShapeshiftForm GetShapeshiftForm() const { return ToCatForm() ? FORM_CAT_FORM : FORM_BEAR_FORM; }
    uint32 GetShapeshiftFormSpell() const { return ToCatForm() ? SPELL_DRUID_CAT_FORM : SPELL_DRUID_BEAR_FORM; }
};

// 22812 - Barkskin
class spell_dru_barkskin : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DRUID_BRAMBLES_PASSIVE });
    }

    void HandlePeriodic(AuraEffect const* /*aurEff*/)
    {
        Unit* target = GetTarget();
        if (target->HasAura(SPELL_DRUID_BRAMBLES_PASSIVE))
            target->CastSpell(target, SPELL_DRUID_BRAMBLES_DAMAGE_AURA, true);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_dru_barkskin::HandlePeriodic, EFFECT_2, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 50334 - Berserk
// 102558 - Incarnation: Guardian of Ursoc
// With rank 3 of Wild Guardian (1269619) the cast makes Wild Guardian 1269658 available through 1269616.
class spell_dru_berserk : public spell_dru_base_transformer
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        if (!spell_dru_base_transformer::Validate(spellInfo))
            return false;

        return ValidateSpellInfo({ SPELL_DRUID_MANGLE, SPELL_DRUID_THRASH_BEAR, SPELL_DRUID_GROWL });
    }

    void ResetCooldowns()
    {
        GetCaster()->GetSpellHistory()->ResetCooldown(SPELL_DRUID_MANGLE);
        GetCaster()->GetSpellHistory()->ResetCooldown(SPELL_DRUID_THRASH_BEAR);
        GetCaster()->GetSpellHistory()->ResetCooldown(SPELL_DRUID_GROWL);
    }

    void HandleWildGuardian() const
    {
        constexpr uint32 WildGuardianRank3     = 1269619;
        constexpr uint32 WildGuardianAvailable = 1269616;
        Unit* caster = GetCaster();
        if (caster->HasAura(WildGuardianRank3))
            caster->CastSpell(caster, WildGuardianAvailable, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_FULL_MASK,
                .TriggeringSpell = GetSpell()
            });
    }

    void Register() override
    {
        spell_dru_base_transformer::Register();
        AfterCast += SpellCastFn(spell_dru_berserk::ResetCooldowns);
        AfterCast += SpellCastFn(spell_dru_berserk::HandleWildGuardian);
    }

protected:
    bool ToCatForm() const override { return false; }
};

// 78674 - Starsurge
// 191034 - Starfall
class spell_dru_starweaver : public SpellScript
{
    static constexpr uint32 SPELL_DRUID_STARWEAVER = 393940;
    static constexpr uint32 SPELL_DRUID_STARWEAVERS_WARP = 393942;
    static constexpr uint32 SPELL_DRUID_STARWEAVERS_WEFT = 393944;
    static constexpr uint32 SPELL_DRUID_STARSURGE_BALANCE = 78674;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_DRUID_STARWEAVER, EFFECT_1 } })
            && ValidateSpellInfo({ SPELL_DRUID_STARWEAVERS_WARP, SPELL_DRUID_STARWEAVERS_WEFT });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_DRUID_STARWEAVER);
    }

    void HandleProc()
    {
        Unit* caster = GetCaster();
        AuraEffect const* chance = caster->GetAuraEffect(SPELL_DRUID_STARWEAVER,
            GetSpellInfo()->Id == SPELL_DRUID_STARSURGE_BALANCE ? EFFECT_0 : EFFECT_1);
        if (!chance || !roll_chance(chance->GetAmount()))
            return;

        caster->CastSpell(caster, GetSpellInfo()->Id == SPELL_DRUID_STARSURGE_BALANCE ? SPELL_DRUID_STARWEAVERS_WARP : SPELL_DRUID_STARWEAVERS_WEFT,
            CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR, .TriggeringSpell = GetSpell() });
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_dru_starweaver::HandleProc);
    }
};

// 203953 - Brambles - SPELL_DRUID_BRAMBLES_PASSIVE
class spell_dru_brambles : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DRUID_BRAMBLES_REFLECT, SPELL_DRUID_BRAMBLES_DAMAGE_AURA });
    }

    void HandleAbsorb(AuraEffect* /*aurEff*/, DamageInfo& /*dmgInfo*/, uint32& /*absorbAmount*/)
    {
        // Prevent Removal
        PreventDefaultAction();
    }

    void HandleAfterAbsorb(AuraEffect* /*aurEff*/, DamageInfo& dmgInfo, uint32& absorbAmount)
    {
        // reflect back damage to the attacker
        Unit* target = GetTarget();
        if (Unit* attacker = dmgInfo.GetAttacker())
            target->CastSpell(attacker, SPELL_DRUID_BRAMBLES_REFLECT, CastSpellExtraArgs(TRIGGERED_FULL_MASK).AddSpellMod(SPELLVALUE_BASE_POINT0, absorbAmount));
    }

    void Register() override
    {
        OnEffectAbsorb += AuraEffectAbsorbFn(spell_dru_brambles::HandleAbsorb, EFFECT_0);
        AfterEffectAbsorb += AuraEffectAbsorbFn(spell_dru_brambles::HandleAfterAbsorb, EFFECT_0);
    }
};

// 155835 - Bristling Fur
class spell_dru_bristling_fur : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DRUID_BRISTLING_FUR_GAIN_RAGE });
    }

    void HandleProc(AuraEffect* /*aurEff*/, ProcEventInfo& eventInfo)
    {
        // BristlingFurRage = 100 * Damage / MaxHealth.
        if (DamageInfo* damageInfo = eventInfo.GetDamageInfo())
        {
            Unit* target = GetTarget();
            uint32 rage = target->GetMaxPower(POWER_RAGE) * (float)damageInfo->GetDamage() / (float)target->GetMaxHealth();
            if (rage > 0)
                target->CastSpell(target, SPELL_DRUID_BRISTLING_FUR_GAIN_RAGE, CastSpellExtraArgs(TRIGGERED_FULL_MASK).AddSpellMod(SPELLVALUE_BASE_POINT0, rage));
        }
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_dru_bristling_fur::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 768 - CatForm - SPELL_DRUID_CAT_FORM
class spell_dru_cat_form : public AuraScript
{
    static constexpr uint32 LycarasTeachingsTalent = 378988;
    static constexpr uint32 LycarasInspirationTalent = 1232897;
    static constexpr uint32 LycarasCat = 378990;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DRUID_PROWL }) && ValidateSpellEffect({ { LycarasCat, EFFECT_1 } });
    }

    // Lycara's Teachings 378988 (effect 0 percent critical strike) and Lycara's Inspiration 1232897 (378990's effect 1 percent
    // Stamina) while in the form, through 378990
    void HandleAfterApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/) const
    {
        Unit* target = GetTarget();
        AuraEffect const* teachings = target->GetAuraEffect(LycarasTeachingsTalent, EFFECT_0);
        bool const inspiration = target->HasAura(LycarasInspirationTalent);
        if (!teachings && !inspiration)
            return;

        SpellInfo const* catBuff = sSpellMgr->AssertSpellInfo(LycarasCat, DIFFICULTY_NONE);
        target->CastSpell(target, LycarasCat, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .SpellValueOverrides = {
                { SPELLVALUE_BASE_POINT0, teachings ? teachings->GetAmount() : SpellEffectValue(0) },
                { SPELLVALUE_BASE_POINT1, inspiration ? SpellEffectValue(catBuff->GetEffect(EFFECT_1).CalcValue(target)) : SpellEffectValue(0) } }
        });
    }

    void HandleAfterRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        GetTarget()->RemoveOwnedAura(SPELL_DRUID_PROWL);
        GetTarget()->RemoveAurasDueToSpell(LycarasCat);
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_dru_cat_form::HandleAfterApply, EFFECT_0, SPELL_AURA_MOD_SHAPESHIFT, AURA_EFFECT_HANDLE_REAL_OR_REAPPLY_MASK);
        AfterEffectRemove += AuraEffectRemoveFn(spell_dru_cat_form::HandleAfterRemove, EFFECT_0, SPELL_AURA_MOD_SHAPESHIFT, AURA_EFFECT_HANDLE_REAL);
    }
};

// 102560 - Incarnation: Chosen of Elune
// 194223 - Celestial Alignment
// 383410 - Celestial Alignment
// 390414 - Incarnation: Chosen of Elune
class spell_dru_celestial_alignment : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo(
        {
            SPELL_DRUID_ECLIPSE_SOLAR_AURA,
            SPELL_DRUID_ECLIPSE_LUNAR_AURA,
            SPELL_DRUID_ECLIPSE_VISUAL_SOLAR,
            SPELL_DRUID_ECLIPSE_VISUAL_LUNAR,
        });
    }

    void TriggerEclipses() const
    {
        Unit* caster = GetCaster();
        CastSpellExtraArgs args;
        args.SetTriggeringSpell(GetSpell());
        args.SetTriggerFlags(TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR);

        caster->CastSpell(caster, SPELL_DRUID_ECLIPSE_SOLAR_AURA, args);
        caster->CastSpell(caster, SPELL_DRUID_ECLIPSE_LUNAR_AURA, args);
        caster->CastSpell(caster, SPELL_DRUID_ECLIPSE_VISUAL_SOLAR, args);
        caster->CastSpell(caster, SPELL_DRUID_ECLIPSE_VISUAL_LUNAR, args);

        // "grants both Eclipses ... Lasts $d": the Eclipses last as long as the form, not their own 15 s.
        Aura const* form = caster->GetAura(GetSpellInfo()->Id, caster->GetGUID());
        if (!form)
            return;
        for (uint32 eclipseId : { SPELL_DRUID_ECLIPSE_SOLAR_AURA, SPELL_DRUID_ECLIPSE_LUNAR_AURA,
                                  SPELL_DRUID_ECLIPSE_VISUAL_SOLAR, SPELL_DRUID_ECLIPSE_VISUAL_LUNAR })
        {
            if (Aura* eclipse = caster->GetAura(eclipseId, caster->GetGUID()))
            {
                if (eclipse->GetDuration() >= form->GetDuration())
                    continue;
                eclipse->SetMaxDuration(form->GetDuration());
                eclipse->SetDuration(form->GetDuration());
            }
        }
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_dru_celestial_alignment::TriggerEclipses);
    }
};

// 774 - Rejuvenation
// 155777 - Rejuventation (Germination)
class spell_dru_cultivation : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DRUID_CULTIVATION_HEAL })
            && ValidateSpellEffect({ { SPELL_DRUID_CULTIVATION, EFFECT_0 } });
    }

    void HandleOnTick(AuraEffect const* aurEff) const
    {
        Unit* caster = GetCaster();
        if (!caster)
            return;

        Unit* target = GetTarget();
        if (AuraEffect const* cultivationEffect = caster->GetAuraEffect(SPELL_DRUID_CULTIVATION, EFFECT_0))
            if (target->HealthBelowPct(cultivationEffect->GetAmount()))
                caster->CastSpell(target, SPELL_DRUID_CULTIVATION_HEAL, CastSpellExtraArgs().SetTriggeringAura(aurEff));
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_dru_cultivation::HandleOnTick, EFFECT_0, SPELL_AURA_PERIODIC_HEAL);
    }
};

// 391528 - Convoke the Spirits
// EFFECT_0 ticks every 250 ms over the 4 s duration (EFFECT_1: 16 spells), each tick casting one druid spell "on appropriate
// nearby targets, favoring your current shapeshift form": Starsurge, Starfall in Moonkin Form or as Balance; Ferocious Bite,
// Shred in Cat Form; Mangle, Ironfur in Bear Form; else Wild Growth, Swiftmend; with Moonfire, Wrath, Regrowth, Rejuvenation,
// Rake and Thrash. The heals go to the most injured group members within 40 yd, the damage to the druid's enemy.
class spell_dru_convoke_the_spirits : public AuraScript
{
    static constexpr float Range = 40.0f;
    static constexpr uint32 MaxWildGrowths = 3;

    enum : uint32
    {
        WildGrowth      = 48438,
        Swiftmend       = 18562,
        Moonfire        = 8921,
        MoonfireDamage  = 164812,
        Wrath           = 5176,
        BalanceWrath    = 190984,
        Starsurge       = 78674,
        Starfall        = 191034,
        Mangle          = 33917,
        Ironfur         = 192081,
        BearThrash      = 77758,
        CatThrash       = 106830,
        Rake            = 1822,
        Shred           = 5221,
        FerociousBite   = 22568,
        MoonkinForm     = 24858
    };

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DRUID_REGROWTH, SPELL_DRUID_REJUVENATION, WildGrowth, Swiftmend, Moonfire, MoonfireDamage, Wrath,
            BalanceWrath, Starsurge, Starfall, Mangle, Ironfur, BearThrash, CatThrash, Rake, Shred, FerociousBite });
    }

    // Injured group members (the druid alone without a group) within range and line of sight, the lowest health percentage first.
    static std::vector<Unit*> InjuredMembers(Unit* druid)
    {
        std::vector<Unit*> injured;
        auto consider = [&](Unit* member)
        {
            if (member && member->IsAlive() && member->IsInMap(druid) && !member->IsFullHealth() && druid->IsWithinDistInMap(member, Range)
                && druid->IsWithinLOSInMap(member))
                injured.push_back(member);
        };
        Player* player = druid->ToPlayer();
        Group* group = player ? player->GetGroup() : nullptr;
        if (!group)
            consider(druid);
        else
            for (GroupReference const& ref : group->GetMembers())
                consider(ref.GetSource());
        std::sort(injured.begin(), injured.end(), [](Unit const* a, Unit const* b) { return a->GetHealthPct() < b->GetHealthPct(); });
        return injured;
    }

    // The druid's victim (else its selection) within range, in line of sight and in front: the triggered casts keep the druid's facing.
    Unit* Enemy(Unit* druid) const
    {
        Unit* enemy = druid->GetVictim();
        if (!enemy)
            enemy = ObjectAccessor::GetUnit(*druid, druid->GetTarget());
        if (!enemy || !enemy->IsAlive() || !druid->IsValidAttackTarget(enemy) || !druid->IsWithinDistInMap(enemy, Range) || !druid->IsWithinLOSInMap(enemy)
            || !druid->isInFront(enemy))
            return nullptr;
        return enemy;
    }

    // A restoring spell on the most injured members: Wild Growth (at most MaxWildGrowths a cast), Swiftmend on a member carrying
    // the druid's Rejuvenation or Regrowth, Regrowth, Rejuvenation on the first member without it.
    std::pair<uint32, Unit*> PickHeal(Unit* druid, std::vector<Unit*> const& injured, bool favourGroupHeals)
    {
        Unit* lowest = injured.front();
        uint32 const roll = urand(0, 99);
        if (favourGroupHeals && roll < 20 && _wildGrowths < MaxWildGrowths)
        {
            ++_wildGrowths;
            return { WildGrowth, lowest };
        }
        if (favourGroupHeals && roll < 35)
            for (Unit* member : injured)
                if (member->HasAura(SPELL_DRUID_REJUVENATION, druid->GetGUID()) || member->HasAura(SPELL_DRUID_REGROWTH, druid->GetGUID()))
                    return { Swiftmend, member };
        if (roll < 65)
            return { SPELL_DRUID_REGROWTH, lowest };
        for (Unit* member : injured)
            if (!member->HasAura(SPELL_DRUID_REJUVENATION, druid->GetGUID()))
                return { SPELL_DRUID_REJUVENATION, member };
        return { SPELL_DRUID_REGROWTH, lowest };
    }

    void HandleTick(AuraEffect const* /*aurEff*/)
    {
        Unit* druid = GetTarget();
        Unit* enemy = Enemy(druid);
        std::vector<Unit*> const injured = InjuredMembers(druid);
        ShapeshiftForm const form = druid->GetShapeshiftForm();
        Player const* player = druid->ToPlayer();
        bool const balance = druid->HasAura(MoonkinForm) || (player && player->GetPrimarySpecialization() == ChrSpecialization::DruidBalance);

        std::pair<uint32, Unit*> pick = { 0, nullptr };
        if (form == FORM_CAT_FORM && enemy && druid->IsWithinMeleeRange(enemy) && (injured.empty() || roll_chance(80)))
        {
            uint32 const roll = urand(0, 99);
            if (roll < 35)
                pick = { Shred, enemy };
            else if (roll < 55)
                pick = { druid->GetPower(POWER_COMBO_POINTS) >= 4 ? FerociousBite : Shred, enemy };
            else if (roll < 75)
                pick = { Rake, enemy };
            else if (roll < 90)
                pick = { CatThrash, enemy };
            else
                pick = { Moonfire, enemy };
        }
        else if (form == FORM_BEAR_FORM && enemy && (injured.empty() || roll_chance(80)))
        {
            uint32 const roll = urand(0, 99);
            if (roll < 35 && druid->IsWithinMeleeRange(enemy))
                pick = { Mangle, enemy };
            else if (roll < 55)
                pick = { Ironfur, druid };
            else if (roll < 80 && druid->IsWithinMeleeRange(enemy))
                pick = { BearThrash, enemy };
            else
                pick = { Moonfire, enemy };
        }
        else if (balance && enemy && (injured.empty() || roll_chance(85)))
        {
            uint32 const roll = urand(0, 99);
            if (roll < 30)
                pick = { Starsurge, enemy };
            else if (roll < 50)
                pick = { Starfall, druid };
            else if (roll < 65 && !enemy->HasAura(MoonfireDamage, druid->GetGUID()))
                pick = { Moonfire, enemy };
            else
                pick = { BalanceWrath, enemy };
        }
        else if (!injured.empty() && (!enemy || roll_chance(80)))
            pick = PickHeal(druid, injured, form == FORM_NONE || form == FORM_TREE_OF_LIFE);
        else if (enemy)
            pick = { enemy->HasAura(MoonfireDamage, druid->GetGUID()) ? Wrath : Moonfire, enemy };

        if (!pick.first || !pick.second)
            return;

        SpellCastResult const result = druid->CastSpell(pick.second, pick.first, CastSpellExtraArgs(TRIGGERED_FULL_MASK));
        TC_LOG_INFO("spells.cast", "DruidConvoke: Convoke the Spirits of {} casts {} on {} ({:.1f}% health): result {}", druid->GetName(), pick.first,
            pick.second->GetName(), pick.second->GetHealthPct(), uint32(result));
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_dru_convoke_the_spirits::HandleTick, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }

    uint32 _wildGrowths = 0;
};

// 1850 - Dash
class spell_dru_dash : public AuraScript
{
    void CalculateAmount(AuraEffect const* /*aurEff*/, SpellEffectValue& amount, bool& /*canBeRecalculated*/)
    {
        // do not set speed if not in cat form
        if (GetUnitOwner()->GetShapeshiftForm() != FORM_CAT_FORM)
            amount = 0;
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_dru_dash::CalculateAmount, EFFECT_0, SPELL_AURA_MOD_INCREASE_SPEED);
    }
};

// 372119 - Dream of Cenarius (Guardian)
class spell_dru_dream_of_cenarius_guardian : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DRUID_DREAM_OF_CENARIUS, SPELL_DRUID_DREAM_OF_CENARIUS_COOLDOWN });
    }

    bool CheckEffectProc(AuraEffect const* /*aurEff*/, ProcEventInfo const& /*eventInfo*/) const
    {
        if (GetUnitOwner()->HasAura(SPELL_DRUID_DREAM_OF_CENARIUS_COOLDOWN))
            return false;

        return roll_chance(GetUnitOwner()->GetUnitCriticalChanceDone(BASE_ATTACK));
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo const& /*procInfo*/) const
    {
        Unit* target = GetTarget();
        CastSpellExtraArgs args;
        args.SetTriggeringAura(aurEff);
        args.SetTriggerFlags(TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR);

        target->CastSpell(target, SPELL_DRUID_DREAM_OF_CENARIUS, args);
        target->CastSpell(target, SPELL_DRUID_DREAM_OF_CENARIUS_COOLDOWN, args);
    }

    void Register() override
    {
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_dru_dream_of_cenarius_guardian::CheckEffectProc, EFFECT_0, SPELL_AURA_DUMMY);
        OnEffectProc += AuraEffectProcFn(spell_dru_dream_of_cenarius_guardian::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 203974 - Earthwarden
class spell_dru_earthwarden : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DRUID_THRASH_CAT, SPELL_DRUID_THRASH_BEAR, SPELL_DRUID_EARTHWARDEN_AURA });
    }

    void HandleProc(AuraEffect* /*aurEff*/, ProcEventInfo& /*eventInfo*/)
    {
        Unit* target = GetTarget();
        target->CastSpell(target, SPELL_DRUID_EARTHWARDEN_AURA, true);
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_dru_earthwarden::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

class spell_dru_eclipse_common
{
public:
    static void SetSpellCount(Unit* unitOwner, uint32 spellId, uint32 amount)
    {
        Aura* aura = unitOwner->GetAura(spellId);
        if (!aura)
            unitOwner->CastSpell(unitOwner, spellId, CastSpellExtraArgs(TRIGGERED_FULL_MASK).AddSpellMod(SPELLVALUE_AURA_STACK, amount));
        else
            aura->SetStackAmount(amount);
    }
};

// 48517 Eclipse (Solar) + 48518 Eclipse (Lunar)
class spell_dru_eclipse_aura : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DRUID_ECLIPSE_LUNAR_SPELL_CNT, SPELL_DRUID_ECLIPSE_SOLAR_SPELL_CNT, SPELL_DRUID_ECLIPSE_DUMMY });
    }

    void HandleRemoved(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        AuraEffect const* auraEffDummy = GetTarget()->GetAuraEffect(SPELL_DRUID_ECLIPSE_DUMMY, EFFECT_0);
        if (!auraEffDummy)
            return;

        uint32 spellId = GetSpellInfo()->Id == SPELL_DRUID_ECLIPSE_SOLAR_AURA ? SPELL_DRUID_ECLIPSE_LUNAR_SPELL_CNT : SPELL_DRUID_ECLIPSE_SOLAR_SPELL_CNT;
        spell_dru_eclipse_common::SetSpellCount(GetTarget(), spellId, auraEffDummy->GetAmountAsInt());
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_dru_eclipse_aura::HandleRemoved, EFFECT_0, SPELL_AURA_ADD_PCT_MODIFIER, AURA_EFFECT_HANDLE_REAL);
    }
};

// 79577 - Eclipse - SPELL_DRUID_ECLIPSE_DUMMY
class spell_dru_eclipse_dummy : public AuraScript
{
    class InitializeEclipseCountersEvent : public BasicEvent
    {
    public:
        InitializeEclipseCountersEvent(Unit* owner, uint32 count) : BasicEvent(), _owner(owner), _count(count) { }

        bool Execute(uint64, uint32) override
        {
            spell_dru_eclipse_common::SetSpellCount(_owner, SPELL_DRUID_ECLIPSE_SOLAR_SPELL_CNT, _count);
            spell_dru_eclipse_common::SetSpellCount(_owner, SPELL_DRUID_ECLIPSE_LUNAR_SPELL_CNT, _count);
            return true;
        }

    private:
        Unit* _owner;
        uint32 _count;
    };

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo(
        {
            SPELL_DRUID_ECLIPSE_SOLAR_SPELL_CNT,
            SPELL_DRUID_ECLIPSE_LUNAR_SPELL_CNT,
            SPELL_DRUID_ECLIPSE_SOLAR_AURA,
            SPELL_DRUID_ECLIPSE_LUNAR_AURA,
            SPELL_DRUID_ASTRAL_COMMUNION_TALENT,
            SPELL_DRUID_ASTRAL_COMMUNION_ENERGIZE
        });
    }

    void HandleProc(ProcEventInfo& eventInfo)
    {
        if (SpellInfo const* spellInfo = eventInfo.GetSpellInfo())
        {
            if (spellInfo->SpellFamilyFlags & flag128(0x4, 0x0, 0x0, 0x0)) // Starfire
                OnSpellCast(SPELL_DRUID_ECLIPSE_SOLAR_SPELL_CNT, SPELL_DRUID_ECLIPSE_LUNAR_SPELL_CNT, SPELL_DRUID_ECLIPSE_SOLAR_AURA);
            else if (spellInfo->SpellFamilyFlags & flag128(0x1, 0x0, 0x0, 0x0)) // Wrath
                OnSpellCast(SPELL_DRUID_ECLIPSE_LUNAR_SPELL_CNT, SPELL_DRUID_ECLIPSE_SOLAR_SPELL_CNT, SPELL_DRUID_ECLIPSE_LUNAR_AURA);
        }
    }

    void HandleApply(AuraEffect const* aurEff, AuraEffectHandleModes /*mode*/)
    {
        // counters are applied with a delay
        GetTarget()->m_Events.AddEventAtOffset(new InitializeEclipseCountersEvent(GetTarget(), aurEff->GetAmountAsInt()), 1s);
    }

    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        GetTarget()->RemoveAura(SPELL_DRUID_ECLIPSE_SOLAR_SPELL_CNT);
        GetTarget()->RemoveAura(SPELL_DRUID_ECLIPSE_LUNAR_SPELL_CNT);
    }

    void OnOwnerOutOfCombat(bool isNowInCombat)
    {
        if (!isNowInCombat)
            GetTarget()->CastSpell(GetTarget(), SPELL_DRUID_ECLIPSE_OOC, TRIGGERED_FULL_MASK);
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_dru_eclipse_dummy::HandleApply, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
        AfterEffectRemove += AuraEffectApplyFn(spell_dru_eclipse_dummy::HandleRemove, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
        OnProc += AuraProcFn(spell_dru_eclipse_dummy::HandleProc);
        OnEnterLeaveCombat += AuraEnterLeaveCombatFn(spell_dru_eclipse_dummy::OnOwnerOutOfCombat);
    }

private:
    void OnSpellCast(uint32 cntSpellId, uint32 otherCntSpellId, uint32 eclipseAuraSpellId)
    {
        Unit* target = GetTarget();
        if (Aura* aura = target->GetAura(cntSpellId))
        {
            uint32 remaining = aura->GetStackAmount();
            if (remaining == 0)
                return;

            if (remaining > 1)
                aura->SetStackAmount(remaining - 1);
            else
            {
                // cast eclipse
                target->CastSpell(target, eclipseAuraSpellId, TRIGGERED_FULL_MASK);

                if (target->HasAura(SPELL_DRUID_ASTRAL_COMMUNION_TALENT))
                    target->CastSpell(target, SPELL_DRUID_ASTRAL_COMMUNION_ENERGIZE, true);

                // Remove stacks from other one as well
                // reset remaining power on other spellId
                target->RemoveAura(cntSpellId);
                target->RemoveAura(otherCntSpellId);
            }
        }
    }
};

// 329910 - Eclipse out of combat - SPELL_DRUID_ECLIPSE_OOC
class spell_dru_eclipse_ooc : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DRUID_ECLIPSE_DUMMY, SPELL_DRUID_ECLIPSE_SOLAR_SPELL_CNT, SPELL_DRUID_ECLIPSE_LUNAR_SPELL_CNT });
    }

    void Tick(AuraEffect const* /*aurEff*/)
    {
        Unit* owner = GetTarget();
        AuraEffect const* auraEffDummy = owner->GetAuraEffect(SPELL_DRUID_ECLIPSE_DUMMY, EFFECT_0);
        if (!auraEffDummy)
            return;

        if (!owner->IsInCombat() && (!owner->HasAura(SPELL_DRUID_ECLIPSE_SOLAR_SPELL_CNT) || !owner->HasAura(SPELL_DRUID_ECLIPSE_LUNAR_SPELL_CNT)))
        {
            // Restore 2 stacks to each spell when out of combat
            spell_dru_eclipse_common::SetSpellCount(owner, SPELL_DRUID_ECLIPSE_SOLAR_SPELL_CNT, auraEffDummy->GetAmountAsInt());
            spell_dru_eclipse_common::SetSpellCount(owner, SPELL_DRUID_ECLIPSE_LUNAR_SPELL_CNT, auraEffDummy->GetAmountAsInt());
        }
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_dru_eclipse_ooc::Tick, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 145205 - Efflorescence
// 1232285 - Efflorescence (Lifetreading)
class spell_dru_efflorescence : public SpellScript
{
    void RemoveOldAreaTrigger(SpellEffIndex /*effIndex*/) const
    {
        // if caster has any Efflorescence areatrigger, we remove it.
        GetCaster()->RemoveAreaTrigger(GetSpellInfo()->Id);
    }

    // The summon that heals from the previous Efflorescence goes before effect 1 makes the new one (Limit 1).
    void RemoveOldSummon(SpellEffIndex /*effIndex*/) const
    {
        GetCaster()->RemoveAllMinionsByEntry(NPC_DRUID_EFFLORESCENCE);
    }

    // The summon (effect 1, made at launch) is in the execute log only until the launch phase sends it
    // (Spell::HandleLaunchPhase -> FinishTargetProcessing clears the log before AfterCast), so its periodic heal aura is
    // given at effect 2's launch.
    void InitSummon(SpellEffIndex /*effIndex*/)
    {
        for (SpellLogEffectGenericVictimParams const& summonedObject : GetSpell()->GetExecuteLogEffectTargets(SPELL_EFFECT_SUMMON, &SpellLogEffect::GenericVictimTargets))
            if (Unit* summon = ObjectAccessor::GetCreature(*GetCaster(), summonedObject.Victim))
                summon->CastSpell(summon, SPELL_DRUID_EFFLORESCENCE_AURA,
                    CastSpellExtraArgs().SetTriggeringSpell(GetSpell()));
    }

    void Register() override
    {
        OnEffectLaunch += SpellEffectFn(spell_dru_efflorescence::RemoveOldSummon, EFFECT_1, SPELL_EFFECT_SUMMON);
        OnEffectLaunch += SpellEffectFn(spell_dru_efflorescence::RemoveOldAreaTrigger, EFFECT_2, SPELL_EFFECT_CREATE_AREATRIGGER);
        OnEffectLaunch += SpellEffectFn(spell_dru_efflorescence::InitSummon, EFFECT_2, SPELL_EFFECT_CREATE_AREATRIGGER);
    }
};

// 81262 - Efflorescence (Dummy)
class spell_dru_efflorescence_dummy : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DRUID_EFFLORESCENCE_HEAL });
    }

    void HandlePeriodicDummy(AuraEffect const* /*aurEff*/) const
    {
        Unit* target = GetTarget();
        Unit* summoner = target->GetOwner();
        if (!summoner)
            return;

        summoner->CastSpell(target, SPELL_DRUID_EFFLORESCENCE_HEAL, TRIGGERED_DONT_REPORT_CAST_ERROR);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_dru_efflorescence_dummy::HandlePeriodicDummy, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 81269 - Efflorescence (Heal)
class spell_dru_efflorescence_heal : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets) const
    {
        Trinity::SelectRandomInjuredTargets(targets, 3, true, GetCaster());
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_dru_efflorescence_heal::FilterTargets, EFFECT_0, TARGET_UNIT_DEST_AREA_ALLY);
    }
};

// 370586 - Elune's Favored (attached to 5487 - Bear Form)
class spell_dru_elunes_favored : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DRUID_ELUNES_FAVORED_PROC });
    }

    void HandleApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/) const
    {
        Unit* caster = GetTarget();
        caster->CastSpell(caster, SPELL_DRUID_ELUNES_FAVORED_PROC, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .OriginalCastId = GetAura()->GetCastId()
        });
    }

    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/) const
    {
        GetTarget()->RemoveAurasDueToSpell(SPELL_DRUID_ELUNES_FAVORED_PROC);
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_dru_elunes_favored::HandleApply, EFFECT_0, SPELL_AURA_MOD_SHAPESHIFT, AURA_EFFECT_HANDLE_REAL_OR_REAPPLY_MASK);
        AfterEffectRemove += AuraEffectRemoveFn(spell_dru_elunes_favored::HandleRemove, EFFECT_0, SPELL_AURA_MOD_SHAPESHIFT, AURA_EFFECT_HANDLE_REAL);
    }
};

// 5487 - Bear Form
// Entering the form casts 17057, which gives its effect 0 Rage and keeps Rage from decaying while it lasts
class spell_dru_bear_form_rage : public AuraScript
{
    static constexpr uint32 BearFormRage = 17057;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ BearFormRage });
    }

    void HandleApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/) const
    {
        GetTarget()->CastSpell(GetTarget(), BearFormRage, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .OriginalCastId = GetAura()->GetCastId()
        });
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_dru_bear_form_rage::HandleApply, EFFECT_0, SPELL_AURA_MOD_SHAPESHIFT, AURA_EFFECT_HANDLE_REAL);
    }
};

// 5487 - Bear Form: Fury of Nature's Arcane damage buff and Lycara's Teachings' Versatility while in the form
class spell_dru_bear_form_talent_buffs : public AuraScript
{
    static constexpr uint32 FuryOfNatureTalent      = 370695;
    static constexpr uint32 FuryOfNatureBuff        = 370701;
    static constexpr uint32 LycarasTeachingsTalent  = 378988;
    static constexpr uint32 LycarasTeachingsBear    = 378991;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ FuryOfNatureBuff, LycarasTeachingsBear });
    }

    void HandleApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/) const
    {
        Unit* target = GetTarget();
        if (target->HasAura(FuryOfNatureTalent))
            target->CastSpell(target, FuryOfNatureBuff, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_FULL_MASK,
                .OriginalCastId = GetAura()->GetCastId()
            });
        if (AuraEffect const* teachings = target->GetAuraEffect(LycarasTeachingsTalent, EFFECT_0))
        {
            CastSpellExtraArgs args(TRIGGERED_FULL_MASK);
            args.AddSpellBP0(teachings->GetAmount());
            target->CastSpell(target, LycarasTeachingsBear, args);
        }
    }

    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/) const
    {
        GetTarget()->RemoveAurasDueToSpell(FuryOfNatureBuff);
        GetTarget()->RemoveAurasDueToSpell(LycarasTeachingsBear);
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_dru_bear_form_talent_buffs::HandleApply, EFFECT_0, SPELL_AURA_MOD_SHAPESHIFT, AURA_EFFECT_HANDLE_REAL_OR_REAPPLY_MASK);
        AfterEffectRemove += AuraEffectRemoveFn(spell_dru_bear_form_talent_buffs::HandleRemove, EFFECT_0, SPELL_AURA_MOD_SHAPESHIFT, AURA_EFFECT_HANDLE_REAL);
    }
};

// 370588 - Elune's Favored (Proc)
class spell_dru_elunes_favored_proc : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DRUID_ELUNES_FAVORED_HEAL })
            && ValidateSpellEffect({ { SPELL_DRUID_ELUNES_FAVORED, EFFECT_0 } });
    }

    void HandleProc(ProcEventInfo const& eventInfo)
    {
        _arcaneDamage += eventInfo.GetDamageInfo()->GetDamage();
    }

    void HandlePeriodic(AuraEffect const* aurEff)
    {
        Unit* caster = GetTarget();
        if (!_arcaneDamage)
            return;

        AuraEffect const* elunesFavored = caster->GetAuraEffect(SPELL_DRUID_ELUNES_FAVORED, EFFECT_0);
        if (!elunesFavored)
            return;

        SpellEffectValue heal = CalculatePct(_arcaneDamage, elunesFavored->GetAmount());

        caster->CastSpell(caster, SPELL_DRUID_ELUNES_FAVORED_HEAL, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringAura = aurEff,
            .SpellValueOverrides = { { SPELLVALUE_BASE_POINT0, heal } }
        });

        _arcaneDamage = 0;
    }

    void Register() override
    {
        OnProc += AuraProcFn(spell_dru_elunes_favored_proc::HandleProc);
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_dru_elunes_favored_proc::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }

    uint32 _arcaneDamage{};
};

// 392124 - Embrace of the Dream
class spell_dru_embrace_of_the_dream : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo ({ SPELL_DRUID_EMBRACE_OF_THE_DREAM_EFFECT })
            && ValidateSpellEffect({ { spellInfo->Id, EFFECT_2 } });
    }

    bool CheckProc(AuraEffect const* /*aurEff*/, ProcEventInfo const& /*eventInfo*/) const
    {
        return roll_chance(GetEffectInfo(EFFECT_2).CalcValue(GetCaster()));
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo const& eventInfo) const
    {
        GetTarget()->CastSpell(GetTarget(), SPELL_DRUID_EMBRACE_OF_THE_DREAM_EFFECT,
            CastSpellExtraArgs(TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR)
            .SetTriggeringAura(aurEff)
            .SetTriggeringSpell(eventInfo.GetProcSpell()));
    }

    void Register() override
    {
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_dru_embrace_of_the_dream::CheckProc, EFFECT_0, SPELL_AURA_DUMMY);
        OnEffectProc += AuraEffectProcFn(spell_dru_embrace_of_the_dream::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 392146 - Embrace of the Dream (Selector)
class spell_dru_embrace_of_the_dream_effect : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo
        ({
            SPELL_DRUID_EMBRACE_OF_THE_DREAM_HEAL,
            SPELL_DRUID_REGROWTH,
            SPELL_DRUID_REJUVENATION,
            SPELL_DRUID_REJUVENATION_GERMINATION
        });
    }

    void FilterTargets(std::list<WorldObject*>& targets) const
    {
        targets.remove_if([&](WorldObject const* target)
        {
            Unit const* unitTarget = target->ToUnit();
            return !unitTarget || !unitTarget->GetAuraEffect(SPELL_AURA_PERIODIC_HEAL, SPELLFAMILY_DRUID, flag128(0x50, 0, 0, 0), GetCaster()->GetGUID());
        });
    }

    void HandleEffect(SpellEffIndex /*effIndex*/) const
    {
        GetCaster()->CastSpell(GetHitUnit(), SPELL_DRUID_EMBRACE_OF_THE_DREAM_HEAL,
            CastSpellExtraArgs(TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR)
            .SetTriggeringSpell(GetSpell()));
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_dru_embrace_of_the_dream_effect::FilterTargets, EFFECT_0, TARGET_UNIT_DEST_AREA_ALLY);
        OnEffectHitTarget += SpellEffectFn(spell_dru_embrace_of_the_dream_effect::HandleEffect, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 339 - Entangling Roots
// 102359 - Mass Entanglement
class spell_dru_entangling_roots : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DRUID_CURIOUS_BRAMBLEPATCH });
    }

    void HandleCuriousBramblepatch(WorldObject*& target)
    {
        if (!GetCaster()->HasAura(SPELL_DRUID_CURIOUS_BRAMBLEPATCH))
            target = nullptr;
    }

    void HandleCuriousBramblepatchAOE(std::list<WorldObject*>& targets)
    {
        if (!GetCaster()->HasAura(SPELL_DRUID_CURIOUS_BRAMBLEPATCH))
            targets.clear();
    }

    void Register() override
    {
        OnObjectTargetSelect += SpellObjectTargetSelectFn(spell_dru_entangling_roots::HandleCuriousBramblepatch, EFFECT_1, TARGET_UNIT_TARGET_ENEMY);
        if (m_scriptSpellId == SPELL_DRUID_MASS_ENTANGLEMENT)
            OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_dru_entangling_roots::HandleCuriousBramblepatchAOE, EFFECT_1, TARGET_UNIT_DEST_AREA_ENEMY);
    }
};

class spell_dru_entangling_roots_aura : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DRUID_ENTANGLING_ROOTS, SPELL_DRUID_MASS_ENTANGLEMENT });
    }

    bool CheckProc(ProcEventInfo& eventInfo)
    {
        if (SpellInfo const* spellInfo = eventInfo.GetSpellInfo())
        {
            // dont subtract dmg caused by roots from dmg required to break root
            if (spellInfo->Id == SPELL_DRUID_ENTANGLING_ROOTS || spellInfo->Id == SPELL_DRUID_MASS_ENTANGLEMENT)
                return false;
        }
        return true;
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_dru_entangling_roots_aura::CheckProc);
    }
};

// 441583 - Ravage (Druid of the Claw)
// a Feral druid's auto attack has a 5% chance (Limb from Limb 1271540 raises it by its effect 0 percent) to make the next
// Ferocious Bite Ravage 441591 through Ravage 441585
class spell_dru_ravage : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DRUID_RAVAGE_FEROCIOUS_BITE_OVERRIDE });
    }

    bool CheckProc(ProcEventInfo& /*eventInfo*/) const
    {
        float chance = 5.0f;
        if (AuraEffect const* limbFromLimb = GetTarget()->GetAuraEffect(SPELL_DRUID_LIMB_FROM_LIMB, EFFECT_0))
            AddPct(chance, limbFromLimb->GetAmount());
        return roll_chance(chance);
    }

    void HandleProc(AuraEffect* aurEff, ProcEventInfo& /*eventInfo*/) const
    {
        GetTarget()->CastSpell(GetTarget(), SPELL_DRUID_RAVAGE_FEROCIOUS_BITE_OVERRIDE, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringAura = aurEff
        });
        TC_LOG_DEBUG("spells.druid", "Ravage 441583: {} auto attack -> Ravage 441585", GetTarget()->GetName());
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_dru_ravage::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_dru_ravage::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 441591 - Ravage (the Ferocious Bite it replaces)
// spends Ravage 441585, whose override aura cannot proc off its own charge
class spell_dru_ravage_consume : public SpellScript
{
    void HandleAfterCast() const
    {
        GetCaster()->RemoveAurasDueToSpell(SPELL_DRUID_RAVAGE_FEROCIOUS_BITE_OVERRIDE);
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_dru_ravage_consume::HandleAfterCast);
    }
};

// 285381 - Primal Wrath
// a finisher: each enemy hit takes the direct damage times (1 + combo points spent) and gets Rip 1079 for
// effect 1 seconds times (1 + combo points spent); the duration the triggered Rip computes for itself (its 4 s base plus
// 4 s per combo point its own cost reads from the druid) is scaled to that. Circle of Life and Death 400320 shortens both effect 1
// and Rip, so the scale divides by Rip's modified duration: the talent counts once. Rip goes on every enemy the 10 yd strike hit,
// behind the druid and beyond Rip's own 5 yd too.
class spell_dru_primal_wrath : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ SPELL_DRUID_RIP })
            && ValidateSpellEffect({ { spellInfo->Id, EFFECT_1 } });
    }

    int32 ComboPoints() const
    {
        return GetSpell()->GetPowerTypeCostAmount(POWER_COMBO_POINTS).value_or(0);
    }

    void CalculateDamage(SpellEffectInfo const& /*spellEffectInfo*/, Unit* /*victim*/, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
    {
        pctMod *= float(1 + ComboPoints());
    }

    void HandleHit(SpellEffIndex /*effIndex*/) const
    {
        Unit* caster = GetCaster();
        SpellInfo const* rip = sSpellMgr->AssertSpellInfo(SPELL_DRUID_RIP, GetCastDifficulty());
        std::vector<SpellPowerCost> const ripCost = rip->CalcPowerCost(caster, rip->GetSchoolMask());
        int32 const ripMs = Aura::CalcMaxDuration(rip, caster, &ripCost);
        if (ripMs <= 0)
            return;

        int32 durationMs = int32(GetEffectInfo(EFFECT_1).CalcValue(caster) * 1000.0) * (1 + ComboPoints());
        caster->CastSpell(GetHitUnit(), SPELL_DRUID_RIP, CastSpellExtraArgsInit{
            .TriggerFlags = TriggerCastFlags(TRIGGERED_FULL_MASK | TRIGGERED_IGNORE_RANGE),
            .TriggeringSpell = GetSpell(),
            .SpellValueOverrides = { { SPELLVALUE_DURATION_PCT, SpellEffectValue(100.0 * durationMs / ripMs) } }
        });
    }

    void Register() override
    {
        CalcDamage += SpellCalcDamageFn(spell_dru_primal_wrath::CalculateDamage);
        OnEffectHitTarget += SpellEffectFn(spell_dru_primal_wrath::HandleHit, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// Incarnation: Avatar of Ashamane 102543 "grants all of your known Berserk effects": a druid in it is in Berserk 106951
// for every Berserk check, though the Berserk aura itself is not applied.
static bool IsInCatBerserk(Unit const* druid)
{
    return druid->HasAura(SPELL_DRUID_BERSERK_CAT) || druid->HasAura(SPELL_DRUID_INCARNATION_KING_OF_THE_JUNGLE);
}

// Overflowing Power 405189 (Berserk 106951): the combo points a druid in Berserk generates past the cap are stored as its stacks.
// Coiled to Spring 449537: a combo point that neither the druid nor Overflowing Power can hold grants 449538.
static void StoreOverflowingPower(Unit* druid, int32 gained)
{
    int32 over = druid->GetPower(POWER_COMBO_POINTS) + gained - druid->GetMaxPower(POWER_COMBO_POINTS);
    if (gained <= 0 || over <= 0)
        return;

    if (IsInCatBerserk(druid))
    {
        int32 const stackCap = std::max(int32(sSpellMgr->AssertSpellInfo(SPELL_DRUID_OVERFLOWING_POWER, DIFFICULTY_NONE)->StackAmount), 1);
        int32 const room = std::max(stackCap - int32(druid->GetAuraCount(SPELL_DRUID_OVERFLOWING_POWER)), 0);
        for (int32 i = 0; i < std::min(over, stackCap); ++i)
            druid->CastSpell(druid, SPELL_DRUID_OVERFLOWING_POWER, TRIGGERED_FULL_MASK);
        over -= room;
    }

    if (over > 0 && druid->HasAura(SPELL_DRUID_COILED_TO_SPRING))
        druid->CastSpell(druid, SPELL_DRUID_COILED_TO_SPRING_BUFF, TRIGGERED_FULL_MASK);
}

// 343216 - Berserk (its periodic combo point), 16953 - Primal Fury
// a combo point past the cap during Berserk is stored by Overflowing Power 405189
class spell_dru_overflowing_power_store : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DRUID_OVERFLOWING_POWER, SPELL_DRUID_BERSERK_CAT });
    }

    void HandleEnergize(SpellEffIndex /*effIndex*/) const
    {
        if (GetEffectInfo().MiscValue == POWER_COMBO_POINTS)
            StoreOverflowingPower(GetCaster(), int32(GetEffectValue()));
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_dru_overflowing_power_store::HandleEnergize, EFFECT_ALL, SPELL_EFFECT_ENERGIZE);
    }
};

// 158476 - Soul of the Forest (Feral)
// registered on the Cat Form finishers (Ferocious Bite, Ravage, Rip, Primal Wrath, Maim): the druid gains
// effect 0 Energy per combo point the finisher counts for (5 for a free bite), through Soul of the Forest 114113; the finisher
// also restores the combo points Overflowing Power 405189 stored
class spell_dru_soul_of_the_forest_cat : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DRUID_SOUL_OF_THE_FOREST_ENERGIZE })
            && ValidateSpellEffect({ { SPELL_DRUID_SOUL_OF_THE_FOREST_CAT, EFFECT_0 } });
    }

    void HandleAfterCast() const
    {
        Unit* caster = GetCaster();
        int32 comboPoints = GetFinisherComboPoints(GetSpell());
        if (comboPoints <= 0)
            return;

        // Overflowing Power 405189: a finisher that spends combo points restores those stored past the cap
        if (GetSpell()->GetPowerTypeCostAmount(POWER_COMBO_POINTS).value_or(0) > 0)
        {
            if (Aura* overflowing = caster->GetAura(SPELL_DRUID_OVERFLOWING_POWER))
            {
                caster->EnergizeBySpell(caster, overflowing->GetSpellInfo(), int32(overflowing->GetStackAmount()), POWER_COMBO_POINTS);
                overflowing->Remove();
            }
        }

        AuraEffect const* soul = caster->GetAuraEffect(SPELL_DRUID_SOUL_OF_THE_FOREST_CAT, EFFECT_0);
        if (!soul)
            return;

        caster->CastSpell(caster, SPELL_DRUID_SOUL_OF_THE_FOREST_ENERGIZE, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringSpell = GetSpell(),
            .SpellValueOverrides = { { SPELLVALUE_BASE_POINT0, soul->GetAmount() * comboPoints } }
        });
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_dru_soul_of_the_forest_cat::HandleAfterCast);
    }
};

// 5221 - Shred, 1822 - Rake, 106785 - Swipe, 202028 - Brutal Slash, 155625 - Moonfire (Cat Form)
// Berserk 106951 effect 1: a combo point generator the druid casts (not a triggered one) generates that many
// more combo points; the points past the cap go to Overflowing Power 405189. A Swipe that strikes nobody generates none
// (Rq8vjW6TXLaMwYPA#1: 221 of 221 Swipes with a hit give a point, the one without gives none)
class spell_dru_berserk_combo_generator : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_DRUID_BERSERK_CAT, EFFECT_1 } });
    }

    void HandleEnergize(SpellEffIndex /*effIndex*/)
    {
        if (GetEffectInfo().MiscValue != POWER_COMBO_POINTS || GetEffectValue() <= 0)
            return;

        if (GetSpellInfo()->Id == Swipe && GetUnitTargetCountForEffect(EFFECT_2) <= 0)
        {
            PreventHitDefaultEffect(GetEffectInfo().EffectIndex);
            return;
        }

        if (!GetSpell()->IsTriggered())
        {
            if (AuraEffect const* berserk = GetCaster()->GetAuraEffect(SPELL_DRUID_BERSERK_CAT, EFFECT_1))
                SetEffectValue(GetEffectValue() + berserk->GetAmount());
            else if (GetCaster()->HasAura(SPELL_DRUID_INCARNATION_KING_OF_THE_JUNGLE))
                SetEffectValue(GetEffectValue() + sSpellMgr->AssertSpellInfo(SPELL_DRUID_BERSERK_CAT, DIFFICULTY_NONE)->GetEffect(EFFECT_1).CalcValue(GetCaster()));
        }

        StoreOverflowingPower(GetCaster(), int32(GetEffectValue()));
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_dru_berserk_combo_generator::HandleEnergize, EFFECT_ALL, SPELL_EFFECT_ENERGIZE);
    }

    static constexpr uint32 Swipe = 106785;
};

// 159286 - Primal Fury
// in Cat Form, a critical strike (spell_proc HitMask) of a combo point generator the druid cast generates one more
// combo point; a periodic tick, a finisher or a triggered strike does not
class spell_dru_primal_fury : public AuraScript
{
    bool CheckProc(ProcEventInfo& eventInfo) const
    {
        if (GetTarget()->GetShapeshiftForm() != FORM_CAT_FORM)
            return false;

        Spell const* procSpell = eventInfo.GetProcSpell();
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        if (!procSpell || !spellInfo || procSpell->IsTriggered())
            return false;

        if (procSpell->GetPowerTypeCostAmount(POWER_COMBO_POINTS))
            return false;

        return std::ranges::any_of(spellInfo->GetEffects(), [](SpellEffectInfo const& effect)
        {
            return effect.IsEffect(SPELL_EFFECT_ENERGIZE) && effect.MiscValue == POWER_COMBO_POINTS && effect.BasePoints > 0.0f;
        });
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_dru_primal_fury::CheckProc);
    }
};

// 441824 - Killing Strikes (Druid of the Claw)
// Ravage 441591 grants Killing Strikes 441825 (effect 0's trigger); entering combat arms 441827, and the first
// Tiger's Fury after it makes the next Ferocious Bite Ravage
class spell_dru_killing_strikes : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DRUID_KILLING_STRIKES_COMBAT, SPELL_DRUID_RAVAGE_CAT });
    }

    bool CheckProc(ProcEventInfo& eventInfo) const
    {
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        return spellInfo && spellInfo->Id == SPELL_DRUID_RAVAGE_CAT;
    }

    void HandleEnterLeaveCombat(bool isNowInCombat) const
    {
        Unit* target = GetTarget();
        if (isNowInCombat)
            target->CastSpell(target, SPELL_DRUID_KILLING_STRIKES_COMBAT, CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK });
        else
            target->RemoveAurasDueToSpell(SPELL_DRUID_KILLING_STRIKES_COMBAT);
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_dru_killing_strikes::CheckProc);
        OnEnterLeaveCombat += AuraEnterLeaveCombatFn(spell_dru_killing_strikes::HandleEnterLeaveCombat);
    }
};

// 391875 - Frantic Momentum, 384667 - Sudden Ambush
// a finishing move procs it with effect 0 percent per combo point it counts for (5 for a free bite). Ferocious Bite and Ravage
// roll on each enemy they hit, Primal Wrath once per cast
class spell_dru_finisher_chance_per_combo_point : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_0 } });
    }

    bool CheckProc(AuraEffect const* aurEff, ProcEventInfo& eventInfo)
    {
        Spell const* procSpell = eventInfo.GetProcSpell();
        if (!procSpell)
            return false;

        int32 comboPoints = GetFinisherComboPoints(procSpell);
        if (comboPoints <= 0)
            return false;

        if (procSpell->GetSpellInfo()->Id == SPELL_DRUID_PRIMAL_WRATH)
        {
            if (procSpell->m_castId == _lastPrimalWrath)
                return false;
            _lastPrimalWrath = procSpell->m_castId;
        }
        return roll_chance(float(aurEff->GetAmount() * comboPoints));
    }

    void Register() override
    {
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_dru_finisher_chance_per_combo_point::CheckProc, EFFECT_0, SPELL_AURA_PROC_TRIGGER_SPELL);
    }

    ObjectGuid _lastPrimalWrath;
};

// 441835 - Claw Rampage (Druid of the Claw)
// during Berserk 106951 (or Incarnation 102543), Shred, Swipe and Brutal Slash have effect 0 percent chance to make the next
// Ferocious Bite Ravage
class spell_dru_claw_rampage : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DRUID_BERSERK_CAT, SPELL_DRUID_RAVAGE_FEROCIOUS_BITE_OVERRIDE });
    }

    bool CheckProc(AuraEffect const* aurEff, ProcEventInfo& eventInfo) const
    {
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        if (!spellInfo || !IsInCatBerserk(GetTarget()))
            return false;

        switch (spellInfo->Id)
        {
            case 5221:   // Shred
            case 106785: // Swipe
            case 202028: // Brutal Slash
                return roll_chance(float(aurEff->GetAmount()));
            default:
                return false;
        }
    }

    void HandleProc(AuraEffect* aurEff, ProcEventInfo& eventInfo) const
    {
        GetTarget()->CastSpell(GetTarget(), SPELL_DRUID_RAVAGE_FEROCIOUS_BITE_OVERRIDE, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringAura = aurEff
        });
        TC_LOG_DEBUG("spells.druid", "Claw Rampage 441835: {} {} -> Ravage 441585", GetTarget()->GetName(),
            eventInfo.GetSpellInfo() ? eventInfo.GetSpellInfo()->Id : 0);
    }

    void Register() override
    {
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_dru_claw_rampage::CheckProc, EFFECT_0, SPELL_AURA_DUMMY);
        OnEffectProc += AuraEffectProcFn(spell_dru_claw_rampage::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// The bite's Rampant Ferocity 391710 strike: the combo points spent, the extra-Energy bonus and the enemies struck.
struct RampantFerocityArgs
{
    int32 ComboPoints = 0;
    float EnergyBonus = 0.0f;
    int32 Targets = 1;
};

// 22568 - Ferocious Bite, 441591 - Ravage
// on the primary target: Sabertooth 202031 puts 391722 on it (effect 1 percent more bleed damage from the druid per combo
// point spent), and Rampant Ferocity 391709 strikes every other enemy within 8 yd of it with 391710 times the combo points;
// a free bite (Apex Predator's Craving) counts as 5 combo points. Rampant Ferocity's EFFECT_1: the extra Energy the bite
// spends (its share of the power burn's maximum, as spell_dru_ferocious_bite_talents) raises the strike by up to that
// percent, never on a free bite (SimulationCraft rampant_ferocity_t); past EFFECT_0 enemies each strike is reduced by
// sqrt(EFFECT_0 / enemies).
class spell_dru_ferocious_bite_secondary : public SpellScript
{
    static constexpr uint32 ApexPredatorsCravingBuff = 391882;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DRUID_SABERTOOTH, SPELL_DRUID_RAMPANT_FEROCITY })
            && ValidateSpellEffect({ { SPELL_DRUID_SABERTOOTH_TALENT, EFFECT_1 } });
    }

    void HandleBeforeCast()
    {
        _free = GetCaster()->HasAura(ApexPredatorsCravingBuff);
    }

    void HandleLaunch(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        double maxExtra = GetEffectInfo().CalcValue(caster);
        if (AuraEffect const* incarnation = caster->GetAuraEffect(SPELL_DRUID_INCARNATION_KING_OF_THE_JUNGLE, EFFECT_2))
            maxExtra *= 1.0 + incarnation->GetAmount() / 100.0;
        _energyShare = maxExtra > 0.0 ? float(std::min<double>(caster->GetPower(POWER_ENERGY), maxExtra) / maxExtra) : 0.0f;
    }

    void HandleHit(SpellEffIndex /*effIndex*/) const
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        if (!target || target != GetExplTargetUnit() || GetHitDamage() <= 0)
            return;

        int32 comboPoints = GetSpell()->GetPowerTypeCostAmount(POWER_COMBO_POINTS).value_or(0);
        if (comboPoints <= 0)
            comboPoints = 5;

        if (AuraEffect const* sabertooth = caster->GetAuraEffect(SPELL_DRUID_SABERTOOTH_TALENT, EFFECT_1))
        {
            int32 amount = sabertooth->GetAmount() * comboPoints;
            caster->CastSpell(target, SPELL_DRUID_SABERTOOTH, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_FULL_MASK,
                .TriggeringSpell = GetSpell(),
                .SpellValueOverrides = { { SPELLVALUE_BASE_POINT0, amount }, { SPELLVALUE_BASE_POINT1, amount }, { SPELLVALUE_BASE_POINT2, amount } }
            });
        }

        if (!caster->HasAura(SPELL_DRUID_RAMPANT_FEROCITY_TALENT))
            return;

        std::list<Unit*> enemies;
        Trinity::AnyUnfriendlyUnitInObjectRangeCheck check(target, caster, 8.0f);
        Trinity::UnitListSearcher searcher(target, enemies, check);
        Cell::VisitAllObjects(target, searcher, 8.0f);
        enemies.remove_if([caster, target](Unit* enemy) { return enemy == target || !enemy->IsAlive() || !caster->IsValidAttackTarget(enemy); });
        if (enemies.empty())
            return;

        RampantFerocityArgs strike;
        strike.ComboPoints = comboPoints;
        strike.Targets = int32(enemies.size());
        if (AuraEffect const* bonus = caster->GetAuraEffect(SPELL_DRUID_RAMPANT_FEROCITY_TALENT, EFFECT_1); bonus && !_free)
            strike.EnergyBonus = _energyShare * float(bonus->GetAmount()) / 100.0f;
        TC_LOG_DEBUG("spells.druid", "Rampant Ferocity 391710: {} bite {} at {} combo points, energy share {:.2f}{} -> x{:.2f}, {} enemies",
            caster->GetName(), GetSpellInfo()->Id, comboPoints, _energyShare, _free ? " (free)" : "", 1.0f + strike.EnergyBonus, strike.Targets);
        for (Unit* enemy : enemies)
            caster->CastSpell(enemy, SPELL_DRUID_RAMPANT_FEROCITY, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_FULL_MASK,
                .TriggeringSpell = GetSpell(),
                .CustomArg = strike
            });
    }

    void Register() override
    {
        BeforeCast += SpellCastFn(spell_dru_ferocious_bite_secondary::HandleBeforeCast);
        OnEffectLaunchTarget += SpellEffectFn(spell_dru_ferocious_bite_secondary::HandleLaunch, EFFECT_1, SPELL_EFFECT_POWER_BURN);
        OnEffectHitTarget += SpellEffectFn(spell_dru_ferocious_bite_secondary::HandleHit, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }

    bool _free = false;
    float _energyShare = 0.0f;
};

// 391710 - Rampant Ferocity
// damage times the combo points of the bite that cast it, its extra-Energy bonus and the square-root reduction past
// Rampant Ferocity 391709 EFFECT_0 enemies
class spell_dru_rampant_ferocity : public SpellScript
{
    void CalculateDamage(SpellEffectInfo const& /*spellEffectInfo*/, Unit* /*victim*/, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
    {
        RampantFerocityArgs const* strike = std::any_cast<RampantFerocityArgs>(&GetSpell()->m_customArg);
        if (!strike)
            return;
        pctMod *= float(strike->ComboPoints) * (1.0f + strike->EnergyBonus);
        if (AuraEffect const* cap = GetCaster()->GetAuraEffect(SPELL_DRUID_RAMPANT_FEROCITY_TALENT, EFFECT_0))
            if (int32 const limit = cap->GetAmountAsInt(); limit > 0 && strike->Targets > limit)
                pctMod *= std::sqrt(float(limit) / float(strike->Targets));
    }

    void Register() override
    {
        CalcDamage += SpellCalcDamageFn(spell_dru_rampant_ferocity::CalculateDamage);
    }
};

// 441591 - Ravage
// Dreadful Wound 441809: each enemy Ravage strikes bleeds with 441812
class spell_dru_ravage_dreadful_wound : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DRUID_DREADFUL_WOUND });
    }

    void HandleHit(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        if (!target || !caster->HasAura(SPELL_DRUID_DREADFUL_WOUND_TALENT) || !_struck.insert(target->GetGUID()).second)
            return;

        caster->CastSpell(target, SPELL_DRUID_DREADFUL_WOUND, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringSpell = GetSpell()
        });
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_dru_ravage_dreadful_wound::HandleHit, EFFECT_ALL, SPELL_EFFECT_SCHOOL_DAMAGE);
    }

    GuidUnorderedSet _struck;
};

// 441591 - Ravage: EFFECT_2's arc "hits all other enemies in front of you"; the cone also holds the primary target, which
// EFFECT_0 already strikes.
class spell_dru_ravage_arc : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_2 } });
    }

    void FilterTargets(std::list<WorldObject*>& targets) const
    {
        if (Unit* primary = GetExplTargetUnit())
            targets.remove(primary);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_dru_ravage_arc::FilterTargets, EFFECT_2, TARGET_UNIT_CONE_CASTER_TO_DEST_ENEMY);
    }
};

// 441829 - Aggravate Wounds (Druid of the Claw)
// each cast of an attack with an Energy cost extends the caster's Dreadful Wounds 441812 by effect 1 milliseconds (the cat
// value), up to effect 2 seconds past the wound's own duration
class spell_dru_aggravate_wounds : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_2 } }) && ValidateSpellInfo({ SPELL_DRUID_DREADFUL_WOUND });
    }

    bool CheckProc(ProcEventInfo& eventInfo) const
    {
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        if (!spellInfo)
            return false;

        return std::ranges::any_of(spellInfo->PowerCosts, [](SpellPowerEntry const* cost)
        {
            return cost && cost->PowerType == POWER_ENERGY && cost->ManaCost > 0;
        });
    }

    void HandleProc(AuraEffect* /*aurEff*/, ProcEventInfo& /*eventInfo*/) const
    {
        Unit* caster = GetTarget();
        int32 const extendMs = GetEffect(EFFECT_1)->GetAmount();
        int32 const capMs = GetEffect(EFFECT_2)->GetAmount() * int32(IN_MILLISECONDS);
        if (extendMs <= 0)
            return;

        std::list<Unit*> enemies;
        Trinity::AnyUnfriendlyUnitInObjectRangeCheck check(caster, caster, WoundSearchYd);
        Trinity::UnitListSearcher searcher(caster, enemies, check);
        Cell::VisitAllObjects(caster, searcher, WoundSearchYd);
        for (Unit* enemy : enemies)
        {
            Aura* wound = enemy->GetAura(SPELL_DRUID_DREADFUL_WOUND, caster->GetGUID());
            if (!wound)
                continue;

            int32 const room = wound->GetSpellInfo()->GetMaxDuration() + capMs - wound->GetMaxDuration();
            int32 const add = std::min(extendMs, room);
            if (add <= 0)
                continue;

            wound->SetMaxDuration(wound->GetMaxDuration() + add);
            wound->SetDuration(wound->GetDuration() + add);
        }
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_dru_aggravate_wounds::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_dru_aggravate_wounds::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }

    static constexpr float WoundSearchYd = 50.0f;
};

// 1271635 - Twin Claw
// a single target melee ability has effect 0 percent chance (the cat value) to follow up with Twin Claw 1271636 on its target
class spell_dru_twin_claw : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DRUID_TWIN_CLAW_CAT });
    }

    bool CheckProc(AuraEffect const* aurEff, ProcEventInfo& eventInfo) const
    {
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        if (!spellInfo || spellInfo->Id == SPELL_DRUID_TWIN_CLAW_CAT || spellInfo->DmgClass != SPELL_DAMAGE_CLASS_MELEE
            || spellInfo->IsAffectingArea() || !eventInfo.GetActionTarget())
            return false;

        return roll_chance(float(aurEff->GetAmount()));
    }

    void HandleProc(AuraEffect* /*aurEff*/, ProcEventInfo& eventInfo) const
    {
        GetTarget()->CastSpell(eventInfo.GetActionTarget(), SPELL_DRUID_TWIN_CLAW_CAT, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringSpell = eventInfo.GetProcSpell()
        });
    }

    void Register() override
    {
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_dru_twin_claw::CheckProc, EFFECT_0, SPELL_AURA_DUMMY);
        OnEffectProc += AuraEffectProcFn(spell_dru_twin_claw::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 1079 - Rip, 155722 - Rake, 405233 - Thrash, 441812 - Dreadful Wound, 274838 - Feral Frenzy, 1244079 - Frantic Frenzy
// a bleed applied or refreshed during Tiger's Fury 5217 keeps Tiger's Fury's periodic bonus (its effect 2) for its full duration,
// and a Tiger's Fury that starts after the bleed's application leaves its ticks alone. "If a Dreadful Wound benefiting from Tiger's
// Fury is re-applied, the new Dreadful Wound deals damage as if Tiger's Fury was active": its bonus stays while the wound does.
class spell_dru_tigers_fury_bleed_snapshot : public AuraScript
{
    static float TigersFuryPeriodicPct(Unit const* caster)
    {
        AuraEffect const* tigersFury = caster ? caster->GetAuraEffect(SPELL_DRUID_TIGERS_FURY, EFFECT_2) : nullptr;
        return tigersFury ? float(tigersFury->GetAmount()) : 0.0f;
    }

    void Snapshot(AuraEffect const* /*aurEff*/, SpellEffectValue& /*amount*/, bool& /*canBeRecalculated*/)
    {
        float const nowPct = TigersFuryPeriodicPct(GetCaster());
        _snapshotPct = GetId() == SPELL_DRUID_DREADFUL_WOUND ? std::max(_snapshotPct, nowPct) : nowPct;
    }

    void CalcTick(AuraEffect const* /*aurEff*/, Unit* /*victim*/, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
    {
        float const nowPct = TigersFuryPeriodicPct(GetCaster());
        if (nowPct != _snapshotPct)
            pctMod *= (100.0f + _snapshotPct) / (100.0f + nowPct);
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_dru_tigers_fury_bleed_snapshot::Snapshot, EFFECT_ALL, SPELL_AURA_PERIODIC_DAMAGE);
        DoEffectCalcDamageAndHealing += AuraEffectCalcDamageFn(spell_dru_tigers_fury_bleed_snapshot::CalcTick, EFFECT_ALL, SPELL_AURA_PERIODIC_DAMAGE);
    }

    float _snapshotPct = 0.0f;
};

// 441812 - Dreadful Wound
// its effects 2 (Rip, Rake, Thrash and Frantic Frenzy by class mask) and 3 (Unseen Slash by label) raise the damage the enemy takes
// from the druid's bleeds: the talent Exacerbating Wounds 1271839, without which they carry no amount
class spell_dru_dreadful_wound_exacerbate : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_3 } }) && ValidateSpellInfo({ ExacerbatingWounds });
    }

    void CalcAmount(AuraEffect const* /*aurEff*/, SpellEffectValue& amount, bool& /*canBeRecalculated*/) const
    {
        Unit const* caster = GetCaster();
        if (!caster || !caster->HasAura(ExacerbatingWounds))
            amount = 0;
    }

    static constexpr uint32 ExacerbatingWounds = 1271839;

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_dru_dreadful_wound_exacerbate::CalcAmount, EFFECT_2, SPELL_AURA_MOD_SPELL_DAMAGE_FROM_CASTER);
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_dru_dreadful_wound_exacerbate::CalcAmount, EFFECT_3, SPELL_AURA_MOD_SPELL_DAMAGE_FROM_CASTER_BY_LABEL);
    }
};

// 449864 - Predator
// effect 0 (the combo point generators' direct damage) holds effect 1 percent of the druid's haste, read each period; ModHaste is
// the melee attack-time multiplier (1 / (1 + haste))
class spell_dru_predator_haste_damage : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_1 } });
    }

    void UpdateBonus(AuraEffect const* aurEff) const
    {
        AuraEffect* bonus = GetEffect(EFFECT_0);
        float const modHaste = GetTarget()->m_unitData->ModHaste;
        if (!bonus || modHaste <= 0.0f)
            return;

        float const hastePct = std::max((1.0f / modHaste - 1.0f) * 100.0f, 0.0f);
        SpellEffectValue const amount = CalculatePct(hastePct, aurEff->GetAmount());
        if (bonus->GetAmount() != amount)
            bonus->ChangeAmount(amount);
    }

    void HandleApply(AuraEffect const* aurEff, AuraEffectHandleModes /*mode*/) const
    {
        UpdateBonus(aurEff);
    }

    void HandlePeriodic(AuraEffect const* aurEff) const
    {
        UpdateBonus(aurEff);
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_dru_predator_haste_damage::HandleApply, EFFECT_1, SPELL_AURA_PERIODIC_DUMMY, AURA_EFFECT_HANDLE_REAL);
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_dru_predator_haste_damage::HandlePeriodic, EFFECT_1, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 5217 - Tiger's Fury
// Savage Fury 449645 grants 449646; spends Killing Strikes 441827 for Ravage 441585
class spell_dru_tigers_fury_killing_strikes : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DRUID_KILLING_STRIKES_COMBAT, SPELL_DRUID_RAVAGE_FEROCIOUS_BITE_OVERRIDE, SPELL_DRUID_SAVAGE_FURY });
    }

    void HandleAfterCast() const
    {
        Unit* caster = GetCaster();
        if (caster->HasAura(SPELL_DRUID_SAVAGE_FURY_TALENT))
            caster->CastSpell(caster, SPELL_DRUID_SAVAGE_FURY, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_FULL_MASK,
                .TriggeringSpell = GetSpell()
            });

        if (!caster->HasAura(SPELL_DRUID_KILLING_STRIKES_COMBAT))
            return;

        caster->RemoveAurasDueToSpell(SPELL_DRUID_KILLING_STRIKES_COMBAT);
        caster->CastSpell(caster, SPELL_DRUID_RAVAGE_FEROCIOUS_BITE_OVERRIDE, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringSpell = GetSpell()
        });
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_dru_tigers_fury_killing_strikes::HandleAfterCast);
    }
};

namespace FeralTalents
{
    constexpr uint32 RipAndTear = 391347;
    constexpr uint32 Tear = 391356;
    constexpr uint32 TasteForBlood = 384665;
    constexpr uint32 BloodSpattered = 1244532;
    constexpr uint32 ApexPredatorsCravingBuff = 391882;
    constexpr uint32 UnseenPredator = 1263657;          // rank 1: Ferocious Bite's chance per combo point
    constexpr uint32 UnseenPredatorTigersFury = 1263660; // rank 3: Tiger's Fury arms Stalking Predator
    constexpr uint32 StalkingPredator = 1263962;
    constexpr uint32 UnseenSlash = 1263890;
    constexpr uint32 UnseenSlashBleed = 1271863;
    constexpr uint32 UnseenSwipe = 1263908;
    constexpr uint32 FranticFrenzyStrike = 1244079;
    constexpr uint32 FranticFrenzyEnergize = 1278969;
    constexpr uint32 UnseenPredatorCraving = 1263658;   // rank 2: Unseen Attacks grant Unseen Predator's Craving
    constexpr uint32 UnseenPredatorsCravingBuff = 1263939;

    constexpr float UnseenSwipeRadius = 8.0f;
    constexpr std::size_t UnseenSwipeMinTargets = 4; // more than 3 enemies around the target make it Unseen Swipe

    // Unseen Predator rank 2 1263658: an Unseen Attack grants Unseen Predator's Craving 1263939 (damage done, periodic damage and
    // auto attack damage by the talent's effect 0 percent, the trait rank's value) for its duration per combo point spent to
    // trigger it; a running buff is extended by that time, as SimulationCraft's EXTEND refresh
    void GrantUnseenPredatorsCraving(Unit* caster, int32 comboPoints)
    {
        AuraEffect const* talent = caster->GetAuraEffect(UnseenPredatorCraving, EFFECT_0);
        if (!talent || talent->GetAmount() <= 0 || comboPoints <= 0)
            return;

        SpellInfo const* buffInfo = sSpellMgr->GetSpellInfo(UnseenPredatorsCravingBuff, DIFFICULTY_NONE);
        if (!buffInfo)
            return;

        int32 const added = std::max(buffInfo->GetDuration(), 0) * comboPoints;
        if (Aura* buff = caster->GetAura(UnseenPredatorsCravingBuff, caster->GetGUID()))
        {
            int32 const duration = buff->GetDuration() + added;
            buff->SetMaxDuration(std::max(buff->GetMaxDuration(), duration));
            buff->SetDuration(duration);
            TC_LOG_DEBUG("spells.druid", "Unseen Predator's Craving: {} extended by {} ms to {} ms", caster->GetName(), added, duration);
            return;
        }

        SpellEffectValue const pct = talent->GetAmount();
        caster->CastSpell(caster, UnseenPredatorsCravingBuff, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .SpellValueOverrides = {
                { SPELLVALUE_BASE_POINT0, pct },
                { SPELLVALUE_BASE_POINT1, pct },
                { SPELLVALUE_BASE_POINT2, pct },
                { SPELLVALUE_DURATION, added } }
        });
        TC_LOG_DEBUG("spells.druid", "Unseen Predator's Craving: {} gains {}% for {} ms", caster->GetName(), float(pct), added);
    }

    std::list<Unit*> EnemiesAround(Unit* caster, WorldObject* center, float radius)
    {
        std::list<Unit*> enemies;
        Trinity::AnyUnfriendlyUnitInObjectRangeCheck check(center, caster, radius);
        Trinity::UnitListSearcher searcher(center, enemies, check);
        Cell::VisitAllObjects(center, searcher, radius);
        enemies.remove_if([caster](Unit* enemy) { return !enemy->IsAlive() || !caster->IsValidAttackTarget(enemy); });
        return enemies;
    }

    // Unseen Predator: an Unseen Attack at a random enemy in combat with the druid within the talent's effect 1 yards: Unseen Swipe
    // when more than 3 enemies stand around it, else Unseen Slash and its bleed; the damage is scaled by combo points / 5 times the
    // share of the extra Energy the bite spent (1 for a free bite and for Stalking Predator), as SimulationCraft's unseen_attack_t
    void TriggerUnseenAttack(Unit* caster, Unit* preferred, int32 comboPoints, float energyMod)
    {
        AuraEffect const* talent = caster->GetAuraEffect(UnseenPredator, EFFECT_1);
        float const range = talent ? float(talent->GetAmount()) : 30.0f;

        std::list<Unit*> enemies = EnemiesAround(caster, caster, range);
        enemies.remove_if([caster](Unit* enemy) { return !enemy->IsInCombatWith(caster); });
        Unit* target = !enemies.empty() ? Trinity::Containers::SelectRandomContainerElement(enemies) : preferred;
        if (!target || !target->IsAlive() || !caster->IsValidAttackTarget(target))
            return;

        float const multiplier = std::clamp(float(comboPoints) / 5.0f, 0.0f, 1.0f) * std::clamp(energyMod, 0.0f, 1.0f);
        if (multiplier <= 0.0f)
            return;

        bool const swipe = EnemiesAround(caster, target, UnseenSwipeRadius).size() >= UnseenSwipeMinTargets;
        TC_LOG_DEBUG("spells.druid", "Unseen Predator: {} {} at {} for {} combo points, energy share {:.2f}",
            caster->GetName(), swipe ? "Unseen Swipe" : "Unseen Slash", target->GetName(), comboPoints, energyMod);

        if (swipe)
            caster->CastSpell(target, UnseenSwipe, CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK, .CustomArg = multiplier });
        else
        {
            caster->CastSpell(target, UnseenSlash, CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK, .CustomArg = multiplier });
            // The tick is the base points plus the effect's attack power share, which the core adds with the caster's modifiers: the
            // base points hold the multiplier's change to that share. The bleed is a rolling periodic aura, so the core carries what
            // the running bleed has left into the new one.
            float const apTick = sSpellMgr->AssertSpellInfo(UnseenSlashBleed, DIFFICULTY_NONE)->GetEffect(EFFECT_0).BonusCoefficientFromAP
                * caster->GetTotalAttackPowerValue(BASE_ATTACK);
            caster->CastSpell(target, UnseenSlashBleed, CastSpellExtraArgs(TRIGGERED_FULL_MASK)
                .AddSpellMod(SPELLVALUE_BASE_POINT0, SpellEffectValue((multiplier - 1.0f) * apTick)));
        }

        GrantUnseenPredatorsCraving(caster, comboPoints);
    }
}

// 22568 - Ferocious Bite, 441591 - Ravage
// Taste for Blood 384665 (effect 1 percent more during Tiger's Fury), Blood Spattered 1244532 (effect 0 percent per enemy with
// the druid's Rip, up to effect 1, on the primary target) and Unseen Predator 1263657 (effect 0 percent per combo point spent to
// deliver an Unseen Attack scaled by the combo points and the extra Energy spent), as SimulationCraft's ferocious_bite_base_t
class spell_dru_ferocious_bite_talents : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_1 } });
    }

    void HandleBeforeCast()
    {
        _free = GetCaster()->HasAura(FeralTalents::ApexPredatorsCravingBuff);
    }

    // the Energy the power burn effect consumes past the base cost, as the share of its maximum (spell_dru_ferocious_bite's rule)
    void HandleLaunch(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        double maxExtra = GetEffectInfo().CalcValue(caster);
        if (AuraEffect const* incarnation = caster->GetAuraEffect(SPELL_DRUID_INCARNATION_KING_OF_THE_JUNGLE, EFFECT_2))
            maxExtra *= 1.0 + incarnation->GetAmount() / 100.0;

        _energyMod = _free ? 1.0f : (maxExtra > 0.0 ? float(std::min<double>(caster->GetPower(POWER_ENERGY), maxExtra) / maxExtra) : 0.0f);
    }

    int32 ComboPoints() const
    {
        int32 comboPoints = GetSpell()->GetPowerTypeCostAmount(POWER_COMBO_POINTS).value_or(0);
        return comboPoints > 0 ? comboPoints : 5;
    }

    void CalculateDamage(SpellEffectInfo const& /*spellEffectInfo*/, Unit* victim, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
    {
        Unit* caster = GetCaster();
        if (AuraEffect const* tasteForBlood = caster->GetAuraEffect(FeralTalents::TasteForBlood, EFFECT_1))
            if (caster->HasAura(SPELL_DRUID_TIGERS_FURY))
                AddPct(pctMod, tasteForBlood->GetAmount());

        if (victim != GetExplTargetUnit())
            return;

        AuraEffect const* spatteredPct = caster->GetAuraEffect(FeralTalents::BloodSpattered, EFFECT_0);
        AuraEffect const* spatteredCap = caster->GetAuraEffect(FeralTalents::BloodSpattered, EFFECT_1);
        if (!spatteredPct || !spatteredCap)
            return;

        std::list<Unit*> enemies = FeralTalents::EnemiesAround(caster, caster, BleedSearchYd);
        int32 const ripped = int32(std::ranges::count_if(enemies, [caster](Unit* enemy) { return enemy->HasAura(SPELL_DRUID_RIP, caster->GetGUID()); }));
        int32 const counted = std::min<int32>(ripped, int32(spatteredCap->GetAmount()));
        if (counted > 0)
            AddPct(pctMod, spatteredPct->GetAmount() * counted);
    }

    void HandleHit(SpellEffIndex /*effIndex*/) const
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        if (!target || target != GetExplTargetUnit())
            return;

        AuraEffect const* unseen = caster->GetAuraEffect(FeralTalents::UnseenPredator, EFFECT_0);
        if (!unseen)
            return;

        int32 const comboPoints = ComboPoints();
        if (roll_chance(float(unseen->GetAmount() * comboPoints)))
            FeralTalents::TriggerUnseenAttack(caster, target, comboPoints, _energyMod);
    }

    void Register() override
    {
        BeforeCast += SpellCastFn(spell_dru_ferocious_bite_talents::HandleBeforeCast);
        OnEffectLaunchTarget += SpellEffectFn(spell_dru_ferocious_bite_talents::HandleLaunch, EFFECT_1, SPELL_EFFECT_POWER_BURN);
        CalcDamage += SpellCalcDamageFn(spell_dru_ferocious_bite_talents::CalculateDamage);
        OnEffectHitTarget += SpellEffectFn(spell_dru_ferocious_bite_talents::HandleHit, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }

    static constexpr float BleedSearchYd = 50.0f;
    bool _free = false;
    float _energyMod = 0.0f;
};

// 1263890 - Unseen Slash, 1263908 - Unseen Swipe
// damage times the multiplier the Unseen Attack was cast with
class spell_dru_unseen_attack : public SpellScript
{
    void CalculateDamage(SpellEffectInfo const& /*spellEffectInfo*/, Unit* /*victim*/, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
    {
        if (float const* multiplier = std::any_cast<float>(&GetSpell()->m_customArg))
            pctMod *= *multiplier;
    }

    void Register() override
    {
        CalcDamage += SpellCalcDamageFn(spell_dru_unseen_attack::CalculateDamage);
    }
};

// 5217 - Tiger's Fury
// Unseen Predator 1263660 (rank 3) arms Stalking Predator 1263962 at its full stacks: the next combo point generators perform an
// Unseen Attack for maximum damage, one stack each
class spell_dru_tigers_fury_stalking_predator : public SpellScript
{
    void HandleAfterCast() const
    {
        Unit* caster = GetCaster();
        if (!caster->HasAura(FeralTalents::UnseenPredatorTigersFury))
            return;

        caster->CastSpell(caster, FeralTalents::StalkingPredator, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringSpell = GetSpell()
        });
        if (Aura* stalking = caster->GetAura(FeralTalents::StalkingPredator))
            stalking->SetStackAmount(std::max<uint8>(uint8(stalking->GetSpellInfo()->StackAmount), 1));
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_dru_tigers_fury_stalking_predator::HandleAfterCast);
    }
};

// 5221 - Shred, 1822 - Rake, 106785 - Swipe, 202028 - Brutal Slash
// a combo point generator the druid casts spends one Stalking Predator 1263962 stack for an Unseen Attack at maximum damage
class spell_dru_stalking_predator_consume : public SpellScript
{
    void HandleAfterCast() const
    {
        Unit* caster = GetCaster();
        if (GetSpell()->IsTriggered())
            return;

        Aura* stalking = caster->GetAura(FeralTalents::StalkingPredator);
        if (!stalking)
            return;

        stalking->ModStackAmount(-1);
        FeralTalents::TriggerUnseenAttack(caster, GetExplTargetUnit(), 5, 1.0f);
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_dru_stalking_predator_consume::HandleAfterCast);
    }
};

// 1263962 - Stalking Predator, 1263660 - Unseen Predator (rank 3)
// the scripts above apply and spend Stalking Predator; the client proc rows do not
class spell_dru_no_proc : public AuraScript
{
    bool CheckProc(ProcEventInfo& /*eventInfo*/) const
    {
        return false;
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_dru_no_proc::CheckProc);
    }
};

// 391872 - Tiger's Tenacity
// effect 1 grants Tiger's Tenacity 391873 on Tiger's Fury only
class spell_dru_tigers_tenacity : public AuraScript
{
    bool CheckProc(AuraEffect const* /*aurEff*/, ProcEventInfo& eventInfo) const
    {
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        return spellInfo && spellInfo->Id == SPELL_DRUID_TIGERS_FURY;
    }

    void Register() override
    {
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_dru_tigers_tenacity::CheckProc, EFFECT_1, SPELL_AURA_PROC_TRIGGER_SPELL);
    }
};

// 391873 - Tiger's Tenacity
// each of its charges restores 391874's combo point on a finishing move the druid casts, a free bite included
class spell_dru_tigers_tenacity_finisher : public AuraScript
{
    bool CheckProc(ProcEventInfo& eventInfo) const
    {
        Spell const* procSpell = eventInfo.GetProcSpell();
        bool const finisher = procSpell && !procSpell->IsTriggered() && GetFinisherComboPoints(procSpell) > 0;
        if (finisher)
            TC_LOG_DEBUG("spells.druid", "Tiger's Tenacity: {} {} restores a combo point", GetTarget()->GetName(), procSpell->GetSpellInfo()->Id);
        return finisher;
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_dru_tigers_tenacity_finisher::CheckProc);
    }
};

// 1079 - Rip
// Rip and Tear 391347: applying Rip also applies Tear 391356, dealing effect 0 percent of the new Rip's damage over Tear's duration;
// a Tear still running adds what it had left, over the one tick more its refresh runs for (the kept tick)
class spell_dru_rip_and_tear : public SpellScript
{
    void HandleAfterHit() const
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        AuraEffect const* talent = caster->GetAuraEffect(FeralTalents::RipAndTear, EFFECT_0);
        if (!target || !talent)
            return;

        AuraEffect const* rip = target->GetAuraEffect(SPELL_DRUID_RIP, EFFECT_0, caster->GetGUID());
        if (!rip)
            return;

        SpellInfo const* tear = sSpellMgr->AssertSpellInfo(FeralTalents::Tear, GetCastDifficulty());
        int32 const period = tear->GetEffect(EFFECT_0).ApplyAuraPeriod;
        int32 const tearTicks = period > 0 ? std::max(tear->GetMaxDuration() / period, 1) : 1;

        // Rip's tick with the caster's damage done bonuses (the aura amount holds no attack power share); Tear deals it as is
        SpellEffectValue const ripTick = rip->GetEstimatedAmount().value_or(rip->GetAmount());
        SpellEffectValue total = CalculatePct(ripTick * rip->GetTotalTicks(), talent->GetAmount());
        int32 ticks = tearTicks;
        if (AuraEffect const* old = target->GetAuraEffect(FeralTalents::Tear, EFFECT_0, caster->GetGUID()))
        {
            total += old->GetAmount() * old->GetRemainingTicks();
            ++ticks;
        }

        TC_LOG_DEBUG("spells.druid", "Rip and Tear: {} Rip on {} ({:.0f} per tick x {} ticks): Tear {:.0f} per tick over {} ticks",
            caster->GetName(), target->GetName(), ripTick, rip->GetTotalTicks(), total / ticks, ticks);
        caster->CastSpell(target, FeralTalents::Tear, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringSpell = GetSpell(),
            .SpellValueOverrides = { { SPELLVALUE_BASE_POINT0, total / ticks } }
        });
    }

    void Register() override
    {
        AfterHit += SpellHitFn(spell_dru_rip_and_tear::HandleAfterHit);
    }
};

// 391356 - Tear
// the tick is the amount Rip and Tear set, already carrying the caster's damage done bonuses
class spell_dru_tear : public AuraScript
{
    void CalcTick(AuraEffect const* aurEff, Unit* /*victim*/, int32& damage, int32& flatMod, float& pctMod) const
    {
        damage = aurEff->GetAmountAsInt();
        flatMod = 0;
        pctMod = 1.0f;
    }

    void Register() override
    {
        DoEffectCalcDamageAndHealing += AuraEffectCalcDamageFn(spell_dru_tear::CalcTick, EFFECT_0, SPELL_AURA_PERIODIC_DAMAGE);
    }
};

/// What a Rake cast from stealth hands its bleed.
struct RakeStealthBonus
{
    float Pct = 0.0f;
};

// 155722 - Rake (bleed)
// Pouncing Strikes 390772: a Rake from stealth deals 1822's effect 3 percent more damage for the bleed's full duration; the next Rake sets it anew
class spell_dru_rake_bleed_aura : public AuraScript
{
public:
    void SetStealthPct(float pct) { _stealthPct = pct; }

private:
    void CalcTick(AuraEffect const* /*aurEff*/, Unit* /*victim*/, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
    {
        AddPct(pctMod, _stealthPct);
    }

    void Register() override
    {
        DoEffectCalcDamageAndHealing += AuraEffectCalcDamageFn(spell_dru_rake_bleed_aura::CalcTick, EFFECT_0, SPELL_AURA_PERIODIC_DAMAGE);
    }

    float _stealthPct = 0.0f;
};

class spell_dru_rake_bleed : public SpellScript
{
    void HandleAfterHit() const
    {
        Aura* bleed = GetHitAura();
        spell_dru_rake_bleed_aura* script = bleed ? bleed->GetScript<spell_dru_rake_bleed_aura>() : nullptr;
        if (!script)
            return;

        RakeStealthBonus const* bonus = std::any_cast<RakeStealthBonus>(&GetSpell()->m_customArg);
        script->SetStealthPct(bonus ? bonus->Pct : 0.0f);
    }

    void Register() override
    {
        AfterHit += SpellHitFn(spell_dru_rake_bleed::HandleAfterHit);
    }
};

// 1822 - Rake
// Double-Clawed Rake 391700: Rake strikes effect 0 more enemies within 8 yd of the target, those without its bleed 155722 first, and the
// bleed goes on them too (SimulationCraft rake_t: aoe = 1 + effect 0; the logs hold two Rake hits a cast)
class spell_dru_double_clawed_rake : public SpellScript
{
    void SelectOthers(WorldObject*& object)
    {
        Unit* caster = GetCaster();
        Unit* target = object ? object->ToUnit() : nullptr;
        AuraEffect const* talent = caster->GetAuraEffect(DoubleClawedRake, EFFECT_0);
        if (!target || !talent || GetSpell()->IsTriggered())
            return;

        std::list<Unit*> enemies = FeralTalents::EnemiesAround(caster, target, 8.0f);
        enemies.remove(target);
        std::vector<Unit*> others(enemies.begin(), enemies.end());
        std::ranges::stable_partition(others, [caster](Unit* enemy) { return !enemy->HasAura(RakeBleed, caster->GetGUID()); });
        int32 const extra = std::min<int32>(int32(talent->GetAmount()), int32(others.size()));
        for (int32 i = 0; i < extra; ++i)
        {
            AddUnitTarget(others[i], 1 << EFFECT_0);
            _others.insert(others[i]->GetGUID());
        }
    }

    void HandleAfterHit() const
    {
        Unit* target = GetHitUnit();
        if (!target || !_others.contains(target->GetGUID()))
            return;

        CastSpellExtraArgs args(TRIGGERED_FULL_MASK);
        args.SetTriggeringSpell(GetSpell());
        args.SetCustomArg(GetSpell()->m_customArg);
        GetCaster()->CastSpell(target, RakeBleed, args);
    }

    void Register() override
    {
        OnObjectTargetSelect += SpellObjectTargetSelectFn(spell_dru_double_clawed_rake::SelectOthers, EFFECT_0, TARGET_UNIT_TARGET_ENEMY);
        AfterHit += SpellHitFn(spell_dru_double_clawed_rake::HandleAfterHit);
    }

    static constexpr uint32 DoubleClawedRake = 391700;
    static constexpr uint32 RakeBleed = 155722;

    GuidUnorderedSet _others;
};

// 1126 - Mark of the Wild
// Gift of the Wild 1262034: effect 0 percent more Versatility on the druid itself
class spell_dru_mark_of_the_wild_gift : public AuraScript
{
    void CalculateAmount(AuraEffect const* /*aurEff*/, SpellEffectValue& amount, bool& /*canBeRecalculated*/) const
    {
        Unit* caster = GetCaster();
        if (!caster || caster != GetUnitOwner())
            return;

        if (AuraEffect const* gift = caster->GetAuraEffect(GiftOfTheWild, EFFECT_0))
            AddPct(amount, gift->GetAmount());
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_dru_mark_of_the_wild_gift::CalculateAmount, EFFECT_0, SPELL_AURA_MOD_VERSATILITY);
    }

    static constexpr uint32 GiftOfTheWild = 1262034;
};

// 396425 - Well-Honed Instincts (Well-Honed Instincts 377847's effect 1 casts it below its health percent)
// casts Frenzied Regeneration 22842, at most once per 377847's effect 0 seconds
class spell_dru_well_honed_instincts : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ FrenziedRegeneration }) && ValidateSpellEffect({ { WellHonedInstincts, EFFECT_0 } });
    }

    void HandleDummy(SpellEffIndex /*effIndex*/) const
    {
        Unit* caster = GetCaster();
        AuraEffect const* talent = caster->GetAuraEffect(WellHonedInstincts, EFFECT_0);
        if (!talent || caster->GetSpellHistory()->HasCooldown(GetSpellInfo()->Id))
            return;

        caster->GetSpellHistory()->AddCooldown(GetSpellInfo()->Id, 0, Seconds(talent->GetAmountAsInt()));
        caster->CastSpell(caster, FrenziedRegeneration, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringSpell = GetSpell()
        });
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_dru_well_honed_instincts::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }

    static constexpr uint32 WellHonedInstincts = 377847;
    static constexpr uint32 FrenziedRegeneration = 22842;
};

// 1243807 - Frantic Frenzy
// the druid flickers effect 0 times, 200 ms apart, to the enemies in front of it (the cast target when the cone holds none),
// clawing each with Frantic Frenzy 1244079 (a hit and a bleed on every enemy within 8 yd of it) and gaining 1278969's combo point
class spell_dru_frantic_frenzy : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ FeralTalents::FranticFrenzyStrike, FeralTalents::FranticFrenzyEnergize });
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        if (Unit* target = GetHitUnit())
            _targets.push_back(target->GetGUID());
    }

    void HandleAfterCast()
    {
        Unit* caster = GetCaster();
        if (Unit* explicitTarget = GetExplTargetUnit())
            if (std::ranges::find(_targets, explicitTarget->GetGUID()) == _targets.end())
                _targets.insert(_targets.begin(), explicitTarget->GetGUID());

        if (_targets.empty())
            return;

        int32 const strikes = std::max(GetEffectInfo(EFFECT_0).CalcValueAsInt(caster), 1);
        TC_LOG_DEBUG("spells.druid", "Frantic Frenzy: {} strikes {} times over {} targets", caster->GetName(), strikes, _targets.size());
        for (int32 i = 0; i < strikes; ++i)
        {
            ObjectGuid preferred = _targets[i % _targets.size()];
            caster->m_Events.AddEventAtOffset([caster, preferred, targets = _targets]()
            {
                Unit* target = ObjectAccessor::GetUnit(*caster, preferred);
                if (!target || !target->IsAlive() || !caster->IsValidAttackTarget(target))
                {
                    target = nullptr;
                    for (ObjectGuid const& guid : targets)
                    {
                        Unit* other = ObjectAccessor::GetUnit(*caster, guid);
                        if (other && other->IsAlive() && caster->IsValidAttackTarget(other))
                        {
                            target = other;
                            break;
                        }
                    }
                }

                if (!target || !caster->IsAlive())
                    return;

                caster->CastSpell(target, FeralTalents::FranticFrenzyStrike, CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK });
                caster->CastSpell(caster, FeralTalents::FranticFrenzyEnergize, CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK });
            }, Milliseconds(StrikeIntervalMs * i));
        }
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_dru_frantic_frenzy::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
        AfterCast += SpellCastFn(spell_dru_frantic_frenzy::HandleAfterCast);
    }

    static constexpr int32 StrikeIntervalMs = 200;
    std::vector<ObjectGuid> _targets;
};

// 1244079 - Frantic Frenzy (strike), 1271863 - Unseen Slash (bleed)
// a periodic damage effect with no target of its own is the tooltip's copy of the bleed: the core applies it to the cast target
// beside the real one, so its ticks deal nothing
class spell_dru_tooltip_bleed_copy : public AuraScript
{
    void HandlePeriodic(AuraEffect const* aurEff)
    {
        if (!aurEff->GetSpellEffectInfo().TargetA.GetTarget() && !aurEff->GetSpellEffectInfo().TargetB.GetTarget())
            PreventDefaultAction();
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_dru_tooltip_bleed_copy::HandlePeriodic, EFFECT_ALL, SPELL_AURA_PERIODIC_DAMAGE);
    }
};

// 474530 - Circle of the Wild, 474541 - Circle of the Heavens: "$?a137012[$s3][$s1]%" - Restoration takes EFFECT_2/EFFECT_3,
// every other spec EFFECT_0/EFFECT_1. 1270592 - Patient Custodian: Feral takes EFFECT_0/EFFECT_1, every other spec
// EFFECT_2/EFFECT_3. 1271839 - Exacerbating Wounds: "$?c2[$s2][$s3]%" - Feral EFFECT_1, Guardian EFFECT_2. 441845 - Strike for the
// Heart: Feral EFFECT_0 to EFFECT_2, Guardian EFFECT_3 and EFFECT_4.
// The effects of the other spec carry no amount (SimulationCraft's register_passive_effect_mask).
class spell_dru_spec_split_passive : public AuraScript
{
    static constexpr uint32 CircleOfTheWild = 474530;
    static constexpr uint32 CircleOfTheHeavens = 474541;
    static constexpr uint32 StrikeForTheHeart = 441845;

    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_2 } });
    }

    bool Load() override
    {
        return GetUnitOwner()->IsPlayer();
    }

    void CalculateAmount(AuraEffect const* aurEff, SpellEffectValue& amount, bool& /*canBeRecalculated*/) const
    {
        ChrSpecialization const spec = GetUnitOwner()->ToPlayer()->GetPrimarySpecialization();
        bool const firstPart = GetId() == CircleOfTheWild || GetId() == CircleOfTheHeavens
            ? spec != ChrSpecialization::DruidRestoration
            : spec == ChrSpecialization::DruidFeral;
        bool const effectInFirstPart = aurEff->GetEffIndex() <= (GetId() == StrikeForTheHeart ? EFFECT_2 : EFFECT_1);
        if (firstPart != effectInFirstPart)
            amount = 0;
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_dru_spec_split_passive::CalculateAmount, EFFECT_ALL, SPELL_AURA_ANY);
    }
};

// 22568 - Ferocious Bite
class spell_dru_ferocious_bite : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_DRUID_INCARNATION_KING_OF_THE_JUNGLE, EFFECT_2 } });
    }

    // the hit reads the effect's value from the spell data again: the Energy to take is the one found at launch
    void HandleHitTargetBurn(SpellEffIndex /*effIndex*/)
    {
        SetEffectValue(_extraEnergy);
    }

    void HandleHitTargetDmg(SpellEffIndex /*effIndex*/)
    {
        int32 newValue = int32(float(GetHitDamage()) * (1.0f + _damageMultiplier));
        SetHitDamage(newValue);
    }

    void HandleLaunchTarget(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();

        SpellEffectValue maxExtraConsumedPower = GetEffectValue();

        // "consumes up to ${$s2*(1+$102543s3/100)} additional Energy": Incarnation's effect 2 (its Energy cost reduction) scales it.
        if (AuraEffect* auraEffect = caster->GetAuraEffect(SPELL_DRUID_INCARNATION_KING_OF_THE_JUNGLE, EFFECT_2))
        {
            SpellEffectValue multiplier = 1.0 + auraEffect->GetAmount() / 100.0;
            maxExtraConsumedPower = maxExtraConsumedPower * multiplier;
        }

        // Apex Predator's Craving 391882: the free bite deals the maximum damage and takes no Energy
        if (_apex)
        {
            _damageMultiplier = 1.0f;
            _extraEnergy = 0.0;
            return;
        }

        SpellEffectValue const extra = std::min<SpellEffectValue>(caster->GetPower(POWER_ENERGY), maxExtraConsumedPower);
        _damageMultiplier = extra / maxExtraConsumedPower;
        _extraEnergy = std::round(extra);
    }

    void HandleBeforeCast()
    {
        _apex = GetCaster()->HasAura(FeralTalents::ApexPredatorsCravingBuff);
    }

    void Register() override
    {
        BeforeCast += SpellCastFn(spell_dru_ferocious_bite::HandleBeforeCast);
        OnEffectLaunchTarget += SpellEffectFn(spell_dru_ferocious_bite::HandleLaunchTarget, EFFECT_1, SPELL_EFFECT_POWER_BURN);
        OnEffectHitTarget += SpellEffectFn(spell_dru_ferocious_bite::HandleHitTargetBurn, EFFECT_1, SPELL_EFFECT_POWER_BURN);
        OnEffectHitTarget += SpellEffectFn(spell_dru_ferocious_bite::HandleHitTargetDmg, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }

private:
    float _damageMultiplier = 0.0f;
    SpellEffectValue _extraEnergy = 0.0;
    bool _apex = false;
};

// 274837 - Feral Frenzy
// effect 1's periodic dummy aura on the druid: each tick strikes the enemy the spell was cast at with
// Feral Frenzy 274838 (a hit, a bleed and a combo point)
class spell_dru_feral_frenzy_aura : public AuraScript
{
public:
    void SetTarget(ObjectGuid target) { _target = target; }

private:
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DRUID_FERAL_FRENZY_STRIKE });
    }

    void HandlePeriodic(AuraEffect const* /*aurEff*/) const
    {
        Unit* caster = GetTarget();
        Unit* target = ObjectAccessor::GetUnit(*caster, _target);
        if (!target || !target->IsAlive() || !caster->IsValidAttackTarget(target))
            return;

        caster->CastSpell(target, SPELL_DRUID_FERAL_FRENZY_STRIKE, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringAura = GetEffect(EFFECT_1),
            .CustomArg = StrikeMultiplier(caster)
        });
    }

    // Heart of the Wild's Cat Form Feral Frenzy 1261868 strikes for Heart of the Wild 1261867 effect 1 percent
    float StrikeMultiplier(Unit* caster) const
    {
        if (GetId() != HeartOfTheWildCat)
            return 1.0f;
        SpellInfo const* heart = sSpellMgr->GetSpellInfo(HeartOfTheWild, DIFFICULTY_NONE);
        if (!heart || heart->GetEffects().size() <= EFFECT_1)
            return 1.0f;
        return float(heart->GetEffect(EFFECT_1).CalcValue(caster) / 100.0);
    }

    static constexpr uint32 HeartOfTheWild = 1261867;
    static constexpr uint32 HeartOfTheWildCat = 1261868;

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_dru_feral_frenzy_aura::HandlePeriodic, EFFECT_1, SPELL_AURA_PERIODIC_DUMMY);
    }

    ObjectGuid _target;
};

class spell_dru_feral_frenzy : public SpellScript
{
    void HandleAfterCast() const
    {
        Unit* target = GetExplTargetUnit();
        if (!target)
            return;

        if (Aura* aura = GetCaster()->GetAura(GetSpellInfo()->Id, GetCaster()->GetGUID()))
            if (spell_dru_feral_frenzy_aura* script = aura->GetScript<spell_dru_feral_frenzy_aura>())
                script->SetTarget(target->GetGUID());
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_dru_feral_frenzy::HandleAfterCast);
    }
};

// 439901 - Flower Walk
// Triggered by 22812 - Barkskin
class spell_dru_flower_walk : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ SPELL_DRUID_FLOWER_WALK_HEAL })
            && ValidateSpellEffect({ { spellInfo->Id, EFFECT_2 } });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_DRUID_FLOWER_WALK);
    }

    void HandlePeriodic(AuraEffect const* /*aurEff*/)
    {
        Unit* target = GetTarget();
        target->CastSpell(target, SPELL_DRUID_FLOWER_WALK_HEAL, TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR | TRIGGERED_SUPPRESS_CASTER_ANIM);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_dru_flower_walk::HandlePeriodic, EFFECT_2, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 439902 - Flower Walk (Heal)
class spell_dru_flower_walk_heal : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_1 } });
    }

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        Unit* caster = GetCaster();
        int32 maxTargets = GetEffectInfo(EFFECT_1).CalcValueAsInt(caster);

        if (targets.size() > 1)
            targets.remove(caster);

        Trinity::SelectRandomInjuredTargets(targets, maxTargets, true, caster);

        if (targets.empty())
            targets.push_back(caster);
    }

    void PreventEffect(WorldObject*& target)
    {
        if (target->ToUnit() == GetCaster())
            target = nullptr;
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_dru_flower_walk_heal::FilterTargets, EFFECT_0, TARGET_UNIT_DEST_AREA_ALLY);
        OnObjectTargetSelect += SpellObjectTargetSelectFn(spell_dru_flower_walk_heal::PreventEffect, EFFECT_0, TARGET_UNIT_TARGET_ALLY);
    }
};

// 37336 - Druid Forms Trinket
class spell_dru_forms_trinket : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo(
        {
            SPELL_DRUID_FORMS_TRINKET_BEAR,
            SPELL_DRUID_FORMS_TRINKET_CAT,
            SPELL_DRUID_FORMS_TRINKET_MOONKIN,
            SPELL_DRUID_FORMS_TRINKET_NONE,
            SPELL_DRUID_FORMS_TRINKET_TREE
        });
    }

    bool CheckProc(ProcEventInfo& eventInfo)
    {
        Unit* target = eventInfo.GetActor();

        switch (target->GetShapeshiftForm())
        {
            case FORM_BEAR_FORM:
            case FORM_DIRE_BEAR_FORM:
            case FORM_CAT_FORM:
            case FORM_MOONKIN_FORM:
            case FORM_NONE:
            case FORM_TREE_OF_LIFE:
                return true;
            default:
                break;
        }

        return false;
    }

    void HandleProc(AuraEffect* aurEff, ProcEventInfo& eventInfo)
    {
        PreventDefaultAction();
        Unit* target = eventInfo.GetActor();
        uint32 triggerspell = 0;

        switch (target->GetShapeshiftForm())
        {
            case FORM_BEAR_FORM:
            case FORM_DIRE_BEAR_FORM:
                triggerspell = SPELL_DRUID_FORMS_TRINKET_BEAR;
                break;
            case FORM_CAT_FORM:
                triggerspell = SPELL_DRUID_FORMS_TRINKET_CAT;
                break;
            case FORM_MOONKIN_FORM:
                triggerspell = SPELL_DRUID_FORMS_TRINKET_MOONKIN;
                break;
            case FORM_NONE:
                triggerspell = SPELL_DRUID_FORMS_TRINKET_NONE;
                break;
            case FORM_TREE_OF_LIFE:
                triggerspell = SPELL_DRUID_FORMS_TRINKET_TREE;
                break;
            default:
                return;
        }

        target->CastSpell(target, triggerspell, aurEff);
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_dru_forms_trinket::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_dru_forms_trinket::HandleProc, EFFECT_0, SPELL_AURA_PROC_TRIGGER_SPELL);
    }
};

// The enemy a Moonfire at hitUnit also strikes with Twin Moonfire 372567: one without the druid's Moonfire first, the nearest of those,
// else the one whose Moonfire ends first
Unit* FindTwinMoonfireTarget(Unit* caster, Unit* hitUnit)
{
    Difficulty const difficulty = caster->GetMap()->GetDifficultyID();
    SpellInfo const* moonfireSpellInfo = sSpellMgr->AssertSpellInfo(SPELL_DRUID_MOONFIRE_DAMAGE, difficulty);
    float maxRange = sSpellMgr->AssertSpellInfo(SPELL_DRUID_TWIN_MOONS, difficulty)->GetEffect(EFFECT_0).CalcValue(caster);

    std::list<Unit*> targets;
    Trinity::WorldObjectSpellAreaTargetCheck check({ .Max = maxRange }, hitUnit, caster, caster, moonfireSpellInfo, TARGET_CHECK_ENEMY, nullptr, TARGET_OBJECT_TYPE_UNIT);
    Trinity::UnitListSearcher searcher(hitUnit, targets, check);
    Cell::VisitAllObjects(hitUnit, searcher, maxRange);

    targets.remove_if([hitUnit](Unit* target) -> bool
    {
        return !target || target == hitUnit || target->HasBreakableByDamageCrowdControlAura() || !target->IsInCombat();
    });

    if (targets.empty())
        return nullptr;

    return *std::ranges::min_element(targets, [caster, hitUnit](Unit const* lhs, Unit const* rhs) -> bool
    {
        Aura* auraA = lhs->GetAura(SPELL_DRUID_MOONFIRE_DAMAGE, caster->GetGUID());
        Aura* auraB = rhs->GetAura(SPELL_DRUID_MOONFIRE_DAMAGE, caster->GetGUID());

        if (!auraA)
            return auraB || hitUnit->GetExactDist(lhs) < hitUnit->GetExactDist(rhs);

        return auraB && auraA->GetDuration() < auraB->GetDuration();
    });
}

// marks the free Moonfire of Galactic Guardian 203964
struct FreeMoonfire { };

// 203964 - Galactic Guardian
class spell_dru_galactic_guardian : public AuraScript
{
    static constexpr uint32 MoonGuardian     = 429520;
    static constexpr uint32 MoonGuardianRage = 430581;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DRUID_GALACTIC_GUARDIAN_AURA, SPELL_DRUID_LUNAR_WRATH, SPELL_DRUID_RED_MOON, MoonGuardianRage,
            SPELL_DRUID_MOONFIRE, SPELL_DRUID_MOONFIRE_DAMAGE, SPELL_DRUID_TWIN_MOONFIRE, SPELL_DRUID_TWIN_MOONS });
    }

    // The chance is rolled for the whole aura: an effect-level roll on effect 0 lets the other dummy effects pass,
    // which starts the proc cooldown on every damage event whether or not the roll succeeded.
    bool CheckProc(ProcEventInfo& /*eventInfo*/) const
    {
        AuraEffect const* chance = GetEffect(EFFECT_0);
        return chance && roll_chance(chance->GetAmount());
    }

    static void HandleProc(AuraScript const&, AuraEffect const* /*aurEff*/, ProcEventInfo const& eventInfo)
    {
        Unit* caster = eventInfo.GetActor();
        Unit* target = eventInfo.GetActionTarget();

        // free automatic moonfire on target; the bonus of a Galactic Guardian already on the druid is for its second target only
        caster->CastSpell(target, SPELL_DRUID_MOONFIRE_DAMAGE, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK | TRIGGERED_SUPPRESS_CASTER_ANIM,
            .CustomArg = FreeMoonfire{}
        });
        if (caster->HasAura(SPELL_DRUID_TWIN_MOONFIRE))
            if (Unit* second = FindTwinMoonfireTarget(caster, target))
                caster->CastSpell(second, SPELL_DRUID_MOONFIRE, TRIGGERED_FULL_MASK | TRIGGERED_SUPPRESS_CASTER_ANIM);

        // Moon Guardian 429520: the free Moonfire generates Rage
        if (caster->HasAura(MoonGuardian))
            caster->CastSpell(caster, MoonGuardianRage, TRIGGERED_FULL_MASK);

        // Cast aura
        caster->CastSpell(target, caster->HasSpell(SPELL_DRUID_RED_MOON) ? SPELL_DRUID_LUNAR_WRATH : SPELL_DRUID_GALACTIC_GUARDIAN_AURA, true);
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_dru_galactic_guardian::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_dru_galactic_guardian::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 429532 - Atmospheric Exposure: enemies damaged by Lunar Beam or Fury of Elune take more damage from the druid
class spell_dru_atmospheric_exposure : public AuraScript
{
    static constexpr uint32 AtmosphericExposureDebuff = 430589;
    static constexpr uint32 LunarBeamTargetDamage     = 1270292;
    static constexpr uint32 FuryOfEluneDamage         = 211545;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ AtmosphericExposureDebuff });
    }

    bool CheckProc(ProcEventInfo& eventInfo) const
    {
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        if (!spellInfo || !eventInfo.GetActionTarget())
            return false;
        switch (spellInfo->Id)
        {
            case LunarBeamTargetDamage:
            case SPELL_DRUID_LUNAR_BEAM_DAMAGE:
            case FuryOfEluneDamage:
                return true;
            default:
                return false;
        }
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo& eventInfo) const
    {
        eventInfo.GetActor()->CastSpell(eventInfo.GetActionTarget(), AtmosphericExposureDebuff, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringAura = aurEff
        });
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_dru_atmospheric_exposure::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_dru_atmospheric_exposure::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 428655 - The Light of Elune: Moonfire damage calls down Fury of Elune on its target for the talent's duration
class spell_dru_the_light_of_elune : public AuraScript
{
    static constexpr uint32 FuryOfElune = 202770;

    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ FuryOfElune }) && ValidateSpellEffect({ { spellInfo->Id, EFFECT_1 } });
    }

    bool CheckProc(ProcEventInfo& eventInfo) const
    {
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        return spellInfo && spellInfo->Id == SPELL_DRUID_MOONFIRE_DAMAGE && eventInfo.GetActionTarget();
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo& eventInfo) const
    {
        int32 const duration = GetEffect(EFFECT_1) ? GetEffect(EFFECT_1)->GetAmount() : 0;
        CastSpellExtraArgs args(aurEff);
        args.TriggerFlags = TRIGGERED_FULL_MASK;
        if (duration > 0)
            args.AddSpellMod(SPELLVALUE_DURATION, duration);
        eventInfo.GetActor()->CastSpell(eventInfo.GetActionTarget(), FuryOfElune, args);
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_dru_the_light_of_elune::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_dru_the_light_of_elune::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

namespace GuardianWildGuardian
{
    static constexpr uint32 AnsweredCalling = 1308647;
    static constexpr uint32 SpiritsWrath    = 1308093;
    static constexpr uint32 SpiritsRage     = 1308125;
    static constexpr uint32 Thrash          = 77758;
    static constexpr uint32 Mangle          = 33917;
    static constexpr uint32 Rank3           = 1269619;
    static constexpr uint32 ViciousBrambles = 1270065;
    static constexpr uint32 Available       = 1269616;
    static constexpr uint32 DreamConduit    = 1308176;
    static constexpr flag128 MaulClassMask  = { 0x800, 0x0, 0x0, 0x0 }; // Maul, Raze and Ravage
}

// A random enemy in the druid's fight inside `range` yards that a bear ability may strike; crowd control that damage breaks is left alone.
static Unit* SelectRandomBearTarget(Unit* caster, float range, SpellInfo const* spellInfo)
{
    std::list<Unit*> targets;
    Trinity::WorldObjectSpellAreaTargetCheck check({ .Max = range }, caster, caster, caster, spellInfo, TARGET_CHECK_ENEMY, nullptr, TARGET_OBJECT_TYPE_UNIT);
    Trinity::UnitListSearcher searcher(caster, targets, check);
    Cell::VisitAllObjects(caster, searcher, range);
    targets.remove_if([](Unit const* target) { return !target->IsAlive() || !target->IsInCombat() || target->HasBreakableByDamageCrowdControlAura(); });
    return targets.empty() ? nullptr : Trinity::Containers::SelectRandomContainerElement(targets);
}

// 1269614 - Wild Guardian: spending Rage has a chance to awaken a guardian spirit (Answered Calling 1308647) unless one is with the
// druid; a Maul, Raze or Ravage under Dream Conduit 1308176 always awakens it. With rank 3 (1269619) the awakening resets Thrash and
// Mangle and the spirit's company raises their damage.
class spell_dru_wild_guardian : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ GuardianWildGuardian::AnsweredCalling, GuardianWildGuardian::DreamConduit }) && ValidateSpellEffect({ { spellInfo->Id, EFFECT_1 } });
    }

    bool CheckProc(ProcEventInfo& eventInfo)
    {
        Spell const* spell = eventInfo.GetProcSpell();
        if (!spell)
            return false;
        _conduit = spell->GetSpellInfo()->SpellFamilyFlags & GuardianWildGuardian::MaulClassMask && GetTarget()->HasAura(GuardianWildGuardian::DreamConduit);
        if (_conduit)
            return true;
        if (GetTarget()->HasAura(GuardianWildGuardian::AnsweredCalling))
            return false;
        bool const spentRage = std::ranges::any_of(spell->GetPowerCost(), [](SpellPowerCost const& cost)
        {
            return cost.Power == POWER_RAGE && cost.Amount > 0;
        });
        AuraEffect const* chance = GetEffect(EFFECT_1);
        return spentRage && chance && roll_chance(chance->GetAmount());
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo& /*eventInfo*/)
    {
        PreventDefaultAction();
        Unit* target = GetTarget();
        if (_conduit)
            target->RemoveAuraFromStack(GuardianWildGuardian::DreamConduit);

        bool const empowered = target->HasAura(GuardianWildGuardian::Rank3);
        CastSpellExtraArgs args(TRIGGERED_FULL_MASK);
        args.SetTriggeringAura(aurEff);
        if (!empowered)
        {
            args.AddSpellMod(SPELLVALUE_BASE_POINT0, 0);
            args.AddSpellMod(SPELLVALUE_BASE_POINT1, 0);
        }
        target->CastSpell(target, GuardianWildGuardian::AnsweredCalling, args);
        if (empowered)
        {
            target->GetSpellHistory()->ResetCooldown(GuardianWildGuardian::Thrash, true);
            target->GetSpellHistory()->ResetCooldown(GuardianWildGuardian::Mangle, true);
        }
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_dru_wild_guardian::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_dru_wild_guardian::HandleProc, EFFECT_0, SPELL_AURA_PROC_TRIGGER_SPELL);
    }

    bool _conduit = false;
};

// 1269617 - Wild Guardian (rank 2): Mangle, Maul, Raze and Ravage deal effect 1 percent of their damage again as Vicious Brambles 1270065
class spell_dru_wild_guardian_vicious_brambles : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ GuardianWildGuardian::ViciousBrambles });
    }

    static void HandleProc(AuraScript const&, AuraEffect const* aurEff, ProcEventInfo const& eventInfo)
    {
        DamageInfo const* damageInfo = eventInfo.GetDamageInfo();
        if (!damageInfo || !damageInfo->GetDamage() || !eventInfo.GetActionTarget())
            return;

        SpellInfo const* brambles = sSpellMgr->AssertSpellInfo(GuardianWildGuardian::ViciousBrambles, DIFFICULTY_NONE);
        uint32 const ticks = std::max<uint32>(brambles->GetMaxDuration() / std::max<uint32>(brambles->GetEffect(EFFECT_0).ApplyAuraPeriod, 1), 1);
        eventInfo.GetActor()->CastSpell(eventInfo.GetActionTarget(), GuardianWildGuardian::ViciousBrambles, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringAura = aurEff,
            .SpellValueOverrides = { { SPELLVALUE_BASE_POINT0, CalculatePct(SpellEffectValue(damageInfo->GetDamage()), aurEff->GetAmount()) / ticks } }
        });
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_dru_wild_guardian_vicious_brambles::HandleProc, EFFECT_1, SPELL_AURA_DUMMY);
    }
};

// 1269658 - Wild Guardian: the cast uses the availability (1269616) Berserk or Incarnation gave
class spell_dru_wild_guardian_cast : public SpellScript
{
    void HandleAfterCast() const
    {
        GetCaster()->RemoveAuraFromStack(GuardianWildGuardian::Available);
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_dru_wild_guardian_cast::HandleAfterCast);
    }
};

// 77758 - Thrash, 33917 - Mangle: the awakened spirit (Answered Calling) attacks a random nearby enemy with Spirit's Wrath and, with
// rank 3 of Wild Guardian, grants Rage
class spell_dru_wild_guardian_spirit_attack : public SpellScript
{
    static constexpr float SpiritRange = 10.0f;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ GuardianWildGuardian::SpiritsWrath, GuardianWildGuardian::SpiritsRage });
    }

    void HandleAfterCast() const
    {
        Unit* caster = GetCaster();
        if (!caster->HasAura(GuardianWildGuardian::AnsweredCalling, caster->GetGUID()))
            return;
        Unit* target = SelectRandomBearTarget(caster, SpiritRange, sSpellMgr->AssertSpellInfo(GuardianWildGuardian::SpiritsWrath, GetCastDifficulty()));
        if (!target)
            target = GetExplTargetUnit() ? GetExplTargetUnit() : caster->GetVictim();
        if (!target || !caster->IsValidAttackTarget(target))
            return;
        CastSpellExtraArgs args(TRIGGERED_FULL_MASK);
        args.SetTriggeringSpell(GetSpell());
        caster->CastSpell(target, GuardianWildGuardian::SpiritsWrath, args);
        if (caster->HasAura(GuardianWildGuardian::Rank3))
            caster->CastSpell(caster, GuardianWildGuardian::SpiritsRage, args);
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_dru_wild_guardian_spirit_attack::HandleAfterCast);
    }
};

// 50334 - Berserk, 102558 - Incarnation: Guardian of Ursoc
// Thrash with the class set's 4 pieces (1296608) lengthens the aura by the bonus' effect 0 milliseconds, by at most its effect 1 a use
class spell_dru_berserk_extension : public AuraScript
{
    void HandleApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        _extended = 0;
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_dru_berserk_extension::HandleApply, EFFECT_0, SPELL_AURA_ADD_PCT_MODIFIER, AURA_EFFECT_HANDLE_REAL_OR_REAPPLY_MASK);
    }

    int32 _extended = 0;

public:
    void Extend(int32 amount, int32 limit)
    {
        amount = std::min(amount, limit - _extended);
        if (amount <= 0)
            return;
        _extended += amount;
        SetMaxDuration(GetMaxDuration() + amount);
        SetDuration(GetDuration() + amount);
    }
};

namespace GuardianThrash
{
    static constexpr uint32 SetBonus2P         = 1296607;
    static constexpr uint32 GorestainedClaws   = 1301286;
    static constexpr uint32 SetBonus4P         = 1296608;
    static constexpr uint32 RampantThornDriver = 1310213;
    static constexpr uint32 RampantThorn       = 1301157;
    static constexpr uint32 FlashingClaws      = 393427;
    static constexpr uint32 StarCascade        = 1271206;
    static constexpr uint32 Starsurge          = 197626;
    static constexpr float Range               = 10.0f;
}

// 77758 - Thrash (Bear Form): the class set's Gorestained Claws and Rampant Thorn, Flashing Claws' additional Thrash and Star Cascade's
// Starsurge (from a Thrash the druid cast)
class spell_dru_thrash_guardian_procs : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ GuardianThrash::GorestainedClaws, GuardianThrash::RampantThornDriver, GuardianThrash::Starsurge })
            && ValidateSpellEffect({ { GuardianThrash::SetBonus4P, EFFECT_1 }, { GuardianThrash::StarCascade, EFFECT_3 } });
    }

    void CollectTarget(SpellEffIndex /*effIndex*/)
    {
        _targets.push_back(GetHitUnit()->GetGUID());
    }

    void HandleAfterCast() const
    {
        Unit* caster = GetCaster();
        CastSpellExtraArgs args(TRIGGERED_FULL_MASK);
        args.SetTriggeringSpell(GetSpell());

        if (AuraEffect const* chance = caster->GetAuraEffect(GuardianThrash::SetBonus2P, EFFECT_0); chance && roll_chance(chance->GetAmount()))
            caster->CastSpell(caster, GuardianThrash::GorestainedClaws, args);

        if (Aura const* setBonus = caster->GetAura(GuardianThrash::SetBonus4P))
        {
            caster->CastSpell(caster, GuardianThrash::RampantThornDriver, args);
            AuraEffect const* extension = setBonus->GetEffect(EFFECT_0);
            AuraEffect const* limit = setBonus->GetEffect(EFFECT_1);
            for (uint32 berserk : { SPELL_DRUID_BERSERK_BEAR, SPELL_DRUID_INCARNATION_GUARDIAN })
                if (Aura* aura = caster->GetAura(berserk, caster->GetGUID()); aura && extension && limit)
                    if (spell_dru_berserk_extension* script = aura->GetScript<spell_dru_berserk_extension>())
                        script->Extend(extension->GetAmountAsInt(), limit->GetAmountAsInt());
        }

        if (AuraEffect const* chance = caster->GetAuraEffect(GuardianThrash::FlashingClaws, EFFECT_0); chance && roll_chance(chance->GetAmount()))
        {
            caster->m_Events.AddEventAtOffset([caster]
            {
                if (caster->IsAlive() && caster->GetShapeshiftForm() == FORM_BEAR_FORM)
                    caster->CastSpell(caster, SPELL_DRUID_THRASH_BEAR, TRIGGERED_FULL_MASK);
            }, 500ms);
        }

        if (GetSpell()->IsTriggered() || _targets.empty())
            return;
        if (AuraEffect const* chance = caster->GetAuraEffect(GuardianThrash::StarCascade, EFFECT_1); chance && roll_chance(chance->GetAmount()))
        {
            if (Unit* target = ObjectAccessor::GetUnit(*caster, Trinity::Containers::SelectRandomContainerElement(_targets)); target && target->IsAlive())
                caster->CastSpell(target, GuardianThrash::Starsurge, CastSpellExtraArgsInit{
                    .TriggerFlags = TRIGGERED_FULL_MASK,
                    .TriggeringSpell = GetSpell(),
                    .CustomArg = uint32(GuardianThrash::StarCascade)
                });
        }
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_dru_thrash_guardian_procs::CollectTarget, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
        AfterCast += SpellCastFn(spell_dru_thrash_guardian_procs::HandleAfterCast);
    }

    std::vector<ObjectGuid> _targets;
};

// 197626 - Starsurge: launched by Star Cascade 1271206 from Thrash it deals the talent's effect 3 percent
class spell_dru_star_cascade_guardian_starsurge : public SpellScript
{
    bool Load() override
    {
        uint32 const* tag = std::any_cast<uint32>(&GetSpell()->m_customArg);
        return tag && *tag == GuardianThrash::StarCascade;
    }

    void CalculateDamage(SpellEffectInfo const& /*effectInfo*/, Unit* /*victim*/, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
    {
        if (AuraEffect const* effectiveness = GetCaster()->GetAuraEffect(GuardianThrash::StarCascade, EFFECT_3))
            pctMod *= effectiveness->GetAmount() / 100.0f;
    }

    void Register() override
    {
        CalcDamage += SpellCalcDamageFn(spell_dru_star_cascade_guardian_starsurge::CalculateDamage);
    }
};

// 1310213 - Rampant Thorn: each tick impales a random nearby enemy with 1301157
class spell_dru_rampant_thorn_driver : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ GuardianThrash::RampantThorn });
    }

    void HandlePeriodic(AuraEffect const* aurEff)
    {
        PreventDefaultAction();
        Unit* caster = GetTarget();
        if (Unit* target = SelectRandomBearTarget(caster, GuardianThrash::Range, sSpellMgr->AssertSpellInfo(GuardianThrash::RampantThorn, GetCastDifficulty())))
            caster->CastSpell(target, GuardianThrash::RampantThorn, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_FULL_MASK,
                .TriggeringAura = aurEff
            });
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_dru_rampant_thorn_driver::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL);
    }
};

// 1301157 - Rampant Thorn: effect 1 strikes up to the class set's effect 3 enemies near the impaled one, not that enemy again
class spell_dru_rampant_thorn : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { GuardianThrash::SetBonus4P, EFFECT_3 } });
    }

    void FilterTargets(std::list<WorldObject*>& targets) const
    {
        targets.remove(GetExplTargetUnit());
        int32 const maxTargets = sSpellMgr->AssertSpellInfo(GuardianThrash::SetBonus4P, DIFFICULTY_NONE)->GetEffect(EFFECT_3).CalcValueAsInt();
        if (maxTargets > 0)
            Trinity::Containers::RandomResize(targets, maxTargets);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_dru_rampant_thorn::FilterTargets, EFFECT_1, TARGET_UNIT_DEST_AREA_ENEMY);
    }
};

// 203962 - Blood Frenzy: each pulse gives Rage (203961) for every enemy that carries the druid's Thrash bleed, up to effect 0 enemies
class spell_dru_blood_frenzy : public AuraScript
{
    static constexpr float BleedRange = 40.0f;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DRUID_BLOOD_FRENZY_RAGE_GAIN, SPELL_DRUID_THRASH_BEAR_BLEED });
    }

    void HandlePeriodic(AuraEffect const* aurEff)
    {
        PreventDefaultAction();
        Unit* druid = GetTarget();
        if (!druid->IsInCombat())
            return;

        std::list<Unit*> bleeding;
        Trinity::AnyUnfriendlyUnitInObjectRangeCheck check(druid, druid, BleedRange);
        Trinity::UnitListSearcher searcher(druid, bleeding, check);
        Cell::VisitAllObjects(druid, searcher, BleedRange);
        int32 left = aurEff->GetAmountAsInt();
        for (Unit const* enemy : bleeding)
        {
            if (left <= 0)
                break;
            if (!enemy->HasAura(SPELL_DRUID_THRASH_BEAR_BLEED, druid->GetGUID()))
                continue;
            --left;
            druid->CastSpell(druid, SPELL_DRUID_BLOOD_FRENZY_RAGE_GAIN, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_FULL_MASK,
                .TriggeringAura = aurEff
            });
        }
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_dru_blood_frenzy::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL);
    }
};

// 1178 - Bear Form (Passive): a melee attack taken gives effect 2 Rage through 195707
class spell_dru_bear_form_melee_rage : public AuraScript
{
    static constexpr uint32 MeleeAttackRage = 195707;

    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ MeleeAttackRage }) && ValidateSpellEffect({ { spellInfo->Id, EFFECT_2 } });
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo const& /*eventInfo*/) const
    {
        AuraEffect const* rage = GetEffect(EFFECT_2);
        if (!rage || rage->GetAmountAsInt() <= 0)
            return;
        // Rage is stored as ten times the Rage shown
        GetTarget()->CastSpell(GetTarget(), MeleeAttackRage, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringAura = aurEff,
            .SpellValueOverrides = { { SPELLVALUE_BASE_POINT0, rage->GetAmount() * 10 } }
        });
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_dru_bear_form_melee_rage::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 393414 - Ursoc's Guidance: every effect 4 Rage spent takes a second off the cooldown of Berserk or Incarnation: Guardian of Ursoc,
// in proportion to the Rage spent
class spell_dru_ursocs_guidance : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ SPELL_DRUID_BERSERK_BEAR, SPELL_DRUID_INCARNATION_GUARDIAN }) && ValidateSpellEffect({ { spellInfo->Id, EFFECT_4 } });
    }

    bool CheckProc(ProcEventInfo& eventInfo)
    {
        _spent = 0;
        if (Spell const* spell = eventInfo.GetProcSpell())
            for (SpellPowerCost const& cost : spell->GetPowerCost())
                if (cost.Power == POWER_RAGE && cost.Amount > 0)
                    _spent += cost.Amount;
        return _spent > 0;
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo const& /*eventInfo*/) const
    {
        if (aurEff->GetAmount() <= 0)
            return;
        // Rage costs are stored as ten times the Rage shown
        Milliseconds const reduction(int32(_spent * 100 / aurEff->GetAmount()));
        GetTarget()->GetSpellHistory()->ModifyCooldown(SPELL_DRUID_BERSERK_BEAR, -reduction);
        GetTarget()->GetSpellHistory()->ModifyCooldown(SPELL_DRUID_INCARNATION_GUARDIAN, -reduction);
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_dru_ursocs_guidance::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_dru_ursocs_guidance::HandleProc, EFFECT_4, SPELL_AURA_DUMMY);
    }

    int32 _spent = 0;
};

// 425217 - Boundless Moonlight: while Lunar Beam stands, effect 0 percent of the damage the druid deals to enemies inside it heals the
// druid each second through 425206
class spell_dru_boundless_moonlight : public AuraScript
{
    static constexpr uint32 LunarBeam = 204066;
    static constexpr uint32 Heal      = 425206;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ Heal });
    }

    bool CheckProc(ProcEventInfo& eventInfo) const
    {
        DamageInfo const* damage = eventInfo.GetDamageInfo();
        AreaTrigger const* beam = GetTarget()->GetAreaTrigger(LunarBeam);
        return damage && damage->GetDamage() && beam && beam->GetInsideUnits().contains(damage->GetVictim()->GetGUID());
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo const& eventInfo)
    {
        _stored += CalculatePct(double(eventInfo.GetDamageInfo()->GetDamage()), aurEff->GetAmount());
    }

    void HandlePeriodic(AuraEffect const* aurEff)
    {
        if (_stored < 1.0)
            return;
        GetTarget()->CastSpell(GetTarget(), Heal, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringAura = aurEff,
            .SpellValueOverrides = { { SPELLVALUE_BASE_POINT0, _stored } }
        });
        _stored = 0.0;
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_dru_boundless_moonlight::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_dru_boundless_moonlight::HandleProc, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_dru_boundless_moonlight::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }

    double _stored = 0.0;
};

namespace GuardianDreamGuide
{
    static constexpr uint32 Charges  = 1278914;
    static constexpr uint32 Regrowth = 8936;
}

// 1292031 - Dream Guide: cast by the member that fell below the health percent; a charge of the druid's Dream Guide 1278914 becomes a
// Regrowth on that member at the aura's effect 1 percent more healing
class spell_dru_dream_guide : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ GuardianDreamGuide::Regrowth }) && ValidateSpellEffect({ { GuardianDreamGuide::Charges, EFFECT_1 } });
    }

    void HandleDummy(SpellEffIndex /*effIndex*/) const
    {
        Unit* member = GetHitUnit();
        Aura* charges = member->GetAura(GuardianDreamGuide::Charges);
        Unit* druid = charges ? charges->GetCaster() : nullptr;
        if (!druid || !member->IsAlive())
            return;

        AuraEffect const* bonus = charges->GetEffect(EFFECT_1);
        druid->CastSpell(member, GuardianDreamGuide::Regrowth, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .CustomArg = 1.0f + float(bonus ? bonus->GetBaseAmount() : 0) / 100.0f
        });
        charges->ModStackAmount(-1);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_dru_dream_guide::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

class spell_dru_dream_guide_regrowth_aura : public AuraScript
{
    void CalculateHealing(AuraEffect const* /*aurEff*/, Unit const* /*victim*/, int32& /*healing*/, int32& /*flatMod*/, float& pctMod) const
    {
        pctMod *= _multiplier;
    }

    void Register() override
    {
        DoEffectCalcDamageAndHealing += AuraEffectCalcHealingFn(spell_dru_dream_guide_regrowth_aura::CalculateHealing, EFFECT_1, SPELL_AURA_PERIODIC_HEAL);
    }

    float _multiplier = 1.0f;

public:
    void SetMultiplier(float multiplier) { _multiplier = multiplier; }
};

// 8936 - Regrowth: the multiplier Dream Guide names in the cast's argument
class spell_dru_dream_guide_regrowth : public SpellScript
{
    void CalculateHealing(SpellEffectInfo const& /*effectInfo*/, Unit* /*victim*/, int32& /*healing*/, int32& /*flatMod*/, float& pctMod) const
    {
        if (float const* multiplier = std::any_cast<float>(&GetSpell()->m_customArg))
            pctMod *= *multiplier;
    }

    void HandleAfterHit() const
    {
        float const* multiplier = std::any_cast<float>(&GetSpell()->m_customArg);
        Aura* aura = GetHitAura();
        if (spell_dru_dream_guide_regrowth_aura* script = aura ? aura->GetScript<spell_dru_dream_guide_regrowth_aura>() : nullptr)
            script->SetMultiplier(multiplier ? *multiplier : 1.0f);
    }

    void Register() override
    {
        CalcHealing += SpellCalcHealingFn(spell_dru_dream_guide_regrowth::CalculateHealing);
        AfterHit += SpellHitFn(spell_dru_dream_guide_regrowth::HandleAfterHit);
    }
};

// 5487 - Bear Form: Persistence 1251406 leaves the form's Stamina and armor behind as four stacks of 1251407 that fall off one by one
class spell_dru_persistence : public AuraScript
{
    static constexpr uint32 Talent          = 1251406;
    static constexpr uint32 Buff            = 1251407;
    static constexpr uint32 BearFormPassive = 1178;

    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ Buff }) && ValidateSpellEffect({ { spellInfo->Id, EFFECT_2 }, { BearFormPassive, EFFECT_1 }, { Buff, EFFECT_1 } });
    }

    void HandleApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/) const
    {
        GetTarget()->RemoveAurasDueToSpell(Buff);
    }

    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/) const
    {
        Unit* target = GetTarget();
        if (!target->HasAura(Talent) || !target->IsAlive())
            return;
        int32 const stacks = std::max<int32>(sSpellMgr->AssertSpellInfo(Buff, DIFFICULTY_NONE)->StackAmount, 1);
        CastSpellExtraArgs args(TRIGGERED_FULL_MASK);
        args.AddSpellMod(SPELLVALUE_AURA_STACK, stacks);
        args.AddSpellMod(SPELLVALUE_BASE_POINT0, sSpellMgr->AssertSpellInfo(BearFormPassive, DIFFICULTY_NONE)->GetEffect(EFFECT_1).CalcValue(target) / stacks);
        args.AddSpellMod(SPELLVALUE_BASE_POINT1, GetSpellInfo()->GetEffect(EFFECT_2).CalcValue(target) / stacks);
        target->CastSpell(target, Buff, args);
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_dru_persistence::HandleApply, EFFECT_0, SPELL_AURA_MOD_SHAPESHIFT, AURA_EFFECT_HANDLE_REAL);
        AfterEffectRemove += AuraEffectRemoveFn(spell_dru_persistence::HandleRemove, EFFECT_0, SPELL_AURA_MOD_SHAPESHIFT, AURA_EFFECT_HANDLE_REAL);
    }
};

// 1251407 - Persistence: one stack falls off each tick
class spell_dru_persistence_buff : public AuraScript
{
    void HandlePeriodic(AuraEffect const* /*aurEff*/)
    {
        ModStackAmount(-1);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_dru_persistence_buff::HandlePeriodic, EFFECT_2, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 5487 - Bear Form, 204066 - Lunar Beam, 50334 - Berserk, 102558 - Incarnation: Guardian of Ursoc, 164812 - Moonfire
// Effects these spells carry for a talent do nothing without it; Scintillating Moonlight 238049 gives Moonfire its damage reduction.
// The 25 percent damage and 15 percent leech of Berserk and Incarnation (effects 5 to 8) are in neither tooltip and in no logged fight; SimulationCraft
// leaves them out.
class spell_dru_talent_effects : public AuraScript
{
    void CalculateAmount(AuraEffect const* aurEff, SpellEffectValue& amount, bool& /*canBeRecalculated*/) const
    {
        struct TalentEffect { uint32 Spell; uint32 FirstEffect; uint32 LastEffect; uint32 Talent; };
        static constexpr TalentEffect TalentEffects[] =
        {
            { 5487,   EFFECT_10, EFFECT_11, 429533  }, // Glistening Fur
            { 204066, EFFECT_5,  EFFECT_7,  1271261 }, // Penumbral Swell
            { 102558, EFFECT_13, EFFECT_16, 429536  }, // Astral Insight
            { 164812, EFFECT_7,  EFFECT_7,  429538  }, // Moondust
        };
        static constexpr uint32 ScintillatingMoonlight = 238049;

        if ((GetId() == SPELL_DRUID_BERSERK_BEAR || GetId() == SPELL_DRUID_INCARNATION_GUARDIAN)
            && aurEff->GetEffIndex() >= EFFECT_5 && aurEff->GetEffIndex() <= EFFECT_8)
        {
            amount = 0;
            return;
        }

        // "Mangle hits up to 3 targets" counts the primary target, which a chain target modifier adds to
        if (GetId() == SPELL_DRUID_INCARNATION_GUARDIAN && aurEff->GetEffIndex() == EFFECT_11)
        {
            amount = std::max<SpellEffectValue>(amount - 1, 0);
            return;
        }

        Unit const* caster = GetCaster();
        if (!caster)
            return;

        for (TalentEffect const& talentEffect : TalentEffects)
            if (talentEffect.Spell == GetId() && aurEff->GetEffIndex() >= talentEffect.FirstEffect && aurEff->GetEffIndex() <= talentEffect.LastEffect
                && !caster->HasAura(talentEffect.Talent))
                amount = 0;

        if (GetId() == SPELL_DRUID_MOONFIRE_DAMAGE && aurEff->GetEffIndex() == EFFECT_5)
            if (AuraEffect const* reduction = caster->GetAuraEffect(ScintillatingMoonlight, EFFECT_0))
                amount = -std::abs(reduction->GetAmount());
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_dru_talent_effects::CalculateAmount, EFFECT_ALL, SPELL_AURA_ANY);
    }
};

// 370701 - Fury of Nature: the talent's rank (370695) gives the value; effects 1 and 2 are Thrash's, which is Arcane only with Lunar
// Calling 429523
class spell_dru_fury_of_nature : public AuraScript
{
    static constexpr uint32 Talent       = 370695;
    static constexpr uint32 LunarCalling = 429523;

    void CalculateAmount(AuraEffect const* aurEff, SpellEffectValue& amount, bool& /*canBeRecalculated*/) const
    {
        AuraEffect const* talent = GetUnitOwner()->GetAuraEffect(Talent, EFFECT_0);
        if (!talent)
            return;
        bool const isThrash = aurEff->GetEffIndex() == EFFECT_1 || aurEff->GetEffIndex() == EFFECT_2;
        amount = isThrash && !GetUnitOwner()->HasAura(LunarCalling) ? 0 : talent->GetAmount();
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_dru_fury_of_nature::CalculateAmount, EFFECT_ALL, SPELL_AURA_ANY);
    }
};

// 370695 - Fury of Nature, 429533 - Glistening Fur (talents)
// Bear Form 5487 and Fury of Nature 370701 can be on the druid before the talent is (they are loaded first at login): their effects
// that read a talent are computed again when the talent comes or goes
class spell_dru_bear_form_talent_change : public AuraScript
{
    void HandleChange(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/) const
    {
        for (uint32 spellId : { uint32(SPELL_DRUID_BEAR_FORM), 370701u })
            if (Aura* aura = GetTarget()->GetAura(spellId, GetTarget()->GetGUID()))
                for (AuraEffect* effect : aura->GetAuraEffects())
                    effect->RecalculateAmount();
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_dru_bear_form_talent_change::HandleChange, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
        AfterEffectRemove += AuraEffectRemoveFn(spell_dru_bear_form_talent_change::HandleChange, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 192081 - Ironfur: the mastery of 1251877 comes with Gift of an Ancient Guardian 1251876
class spell_dru_ironfur_gift : public AuraScript
{
    static constexpr uint32 GiftOfAnAncientGuardian = 1251876;

    void HandleApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (!GetTarget()->HasAura(GiftOfAnAncientGuardian))
            PreventDefaultAction();
    }

    void Register() override
    {
        OnEffectApply += AuraEffectApplyFn(spell_dru_ironfur_gift::HandleApply, EFFECT_1, SPELL_AURA_LINKED_2, AURA_EFFECT_HANDLE_REAL);
    }
};

// The absorbs Ursoc's Fury and Natural Resilience build up hold at most this share of the druid's maximum health
static constexpr float GuardianShieldMaxHealthPct = 30.0f;

// 372505 - Ursoc's Fury, 1278800 - Natural Resilience
// Every application adds its own amount to what is left of the shield. The amount is final: the druid's absorb bonuses do not change it.
class spell_dru_guardian_running_shield : public AuraScript
{
    void CalculateAmount(AuraEffect const* aurEff, SpellEffectValue& amount, bool& canBeRecalculated) const
    {
        canBeRecalculated = false;
        SpellEffectValue const left = std::max<SpellEffectValue>(aurEff->GetAmount(), 0);
        amount = std::min<SpellEffectValue>(left + aurEff->GetBaseAmount(), CalculatePct(double(GetUnitOwner()->GetMaxHealth()), GuardianShieldMaxHealthPct));
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_dru_guardian_running_shield::CalculateAmount, EFFECT_0, SPELL_AURA_SCHOOL_ABSORB);
    }
};

// 22842 - Frenzied Regeneration
// Innate Resolve 377811: the healing is raised by up to effect 0 percent, by the share of health missing when it is cast.
// Natural Resilience 1278789: effect 0 percent of a tick's healing above maximum health becomes an absorb (1278800); the tick that
// starts the absorb is raised by the mastery.
class spell_dru_frenzied_regeneration_guardian : public AuraScript
{
    static constexpr uint32 InnateResolve           = 377811;
    static constexpr uint32 NaturalResilience       = 1278789;
    static constexpr uint32 NaturalResilienceAbsorb = 1278800;
    static constexpr uint32 NaturesGuardian         = 155783;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ InnateResolve, NaturalResilience, NaturalResilienceAbsorb });
    }

    void CalculateAmount(AuraEffect const* /*aurEff*/, SpellEffectValue& amount, bool& canBeRecalculated) const
    {
        Unit const* target = GetUnitOwner();
        if (AuraEffect const* resolve = target->GetAuraEffect(InnateResolve, EFFECT_0))
        {
            AddPct(amount, resolve->GetAmount() * (100.0f - target->GetHealthPct()) / 100.0f);
            canBeRecalculated = false;
        }
    }

    void HandlePeriodic(AuraEffect const* aurEff)
    {
        Unit* target = GetTarget();
        AuraEffect const* resilience = target->GetAuraEffect(NaturalResilience, EFFECT_0);
        if (!resilience || !target->IsAlive())
            return;

        uint32 const tick = uint32(CalculatePct(double(target->GetMaxHealth()), std::max<SpellEffectValue>(aurEff->GetAmount(), 0)));
        double const healing = target->SpellHealingBonusTaken(GetCaster(), GetSpellInfo(), tick, DOT);
        double const excess = healing - double(target->GetMaxHealth() - target->GetHealth());
        if (excess <= 0.0)
            return;

        double absorb = CalculatePct(excess, resilience->GetAmount());
        if (!target->HasAura(NaturalResilienceAbsorb))
            if (AuraEffect const* mastery = target->GetAuraEffect(NaturesGuardian, EFFECT_0))
                AddPct(absorb, mastery->GetAmount());
        target->CastSpell(target, NaturalResilienceAbsorb, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringAura = resilience,
            .SpellValueOverrides = { { SPELLVALUE_BASE_POINT0, absorb } }
        });
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_dru_frenzied_regeneration_guardian::CalculateAmount, EFFECT_0, SPELL_AURA_OBS_MOD_HEALTH);
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_dru_frenzied_regeneration_guardian::HandlePeriodic, EFFECT_0, SPELL_AURA_OBS_MOD_HEALTH);
    }
};

namespace GuardianAfterTheWildfire
{
    static constexpr uint32 Tracker = 400734; // effect 0: the Rage still to spend before the next burst
    static constexpr uint32 Heal    = 371982;
}

// 371905 - After the Wildfire: every effect 1 Rage spent heals up to effect 2 allies near the druid
class spell_dru_after_the_wildfire : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ GuardianAfterTheWildfire::Heal }) && ValidateSpellEffect({ { spellInfo->Id, EFFECT_2 } });
    }

    bool CheckProc(ProcEventInfo& eventInfo)
    {
        Spell const* spell = eventInfo.GetProcSpell();
        if (!spell)
            return false;
        _spent = 0;
        for (SpellPowerCost const& cost : spell->GetPowerCost())
            if (cost.Power == POWER_RAGE && cost.Amount > 0)
                _spent += cost.Amount / 10; // Rage costs are stored as ten times the Rage shown
        return _spent > 0;
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo& /*eventInfo*/)
    {
        PreventDefaultAction();
        int32 const threshold = GetEffect(EFFECT_1) ? GetEffect(EFFECT_1)->GetAmountAsInt() : 0;
        if (threshold <= 0)
            return;

        _accumulated += _spent;
        Unit* target = GetTarget();
        while (_accumulated >= threshold)
        {
            _accumulated -= threshold;
            CastSpellExtraArgs args(TRIGGERED_FULL_MASK);
            args.SetTriggeringAura(aurEff);
            if (AuraEffect const* targets = GetEffect(EFFECT_2))
                args.AddSpellMod(SPELLVALUE_MAX_TARGETS, targets->GetAmountAsInt());
            target->CastSpell(target, GuardianAfterTheWildfire::Heal, args);
        }

        if (AuraEffect* tracker = target->GetAuraEffect(GuardianAfterTheWildfire::Tracker, EFFECT_0, target->GetGUID()))
            tracker->ChangeAmount(threshold - _accumulated);
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_dru_after_the_wildfire::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_dru_after_the_wildfire::HandleProc, EFFECT_0, SPELL_AURA_LINKED_2);
    }

    int32 _spent = 0;
    int32 _accumulated = 0;
};

// 371982 - After the Wildfire (heal): the burst goes to the injured allies in reach first
class spell_dru_after_the_wildfire_heal : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets) const
    {
        uint32 maxTargets = 5;
        if (AuraEffect const* talent = GetCaster()->GetAuraEffect(371905, EFFECT_2))
            maxTargets = std::max(1, talent->GetAmountAsInt());
        Trinity::SelectRandomInjuredTargets(targets, maxTargets, true, GetCaster());
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_dru_after_the_wildfire_heal::FilterTargets, EFFECT_0, TARGET_UNIT_DEST_AREA_ALLY);
    }
};

namespace GuardianNaturesGuardian
{
    static constexpr uint32 Heal = 227034;
}

// 155783 - Mastery: Nature's Guardian: healing the druid receives is raised by the mastery percent, as a separate heal
class spell_dru_natures_guardian : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ GuardianNaturesGuardian::Heal });
    }

    bool CheckProc(ProcEventInfo& eventInfo) const
    {
        HealInfo const* heal = eventInfo.GetHealInfo();
        if (!heal || heal->GetHeal() == 0)
            return false;
        SpellInfo const* spell = heal->GetSpellInfo();
        return !spell || spell->Id != GuardianNaturesGuardian::Heal;
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo& eventInfo)
    {
        PreventDefaultAction();
        int32 const amount = int32(CalculatePct(float(eventInfo.GetHealInfo()->GetHeal()), aurEff->GetAmount()));
        if (amount <= 0)
            return;
        Unit* target = GetTarget();
        CastSpellExtraArgs args(TRIGGERED_FULL_MASK);
        args.SetTriggeringAura(aurEff);
        args.AddSpellMod(SPELLVALUE_BASE_POINT0, amount);
        target->CastSpell(target, GuardianNaturesGuardian::Heal, args);
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_dru_natures_guardian::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_dru_natures_guardian::HandleProc, EFFECT_0, SPELL_AURA_MOD_INCREASE_HEALTH_PERCENT);
    }
};

// 213708 - Galactic Guardian (attached to 164812 - Moonfire)
class spell_dru_galactic_guardian_moonfire : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_DRUID_GALACTIC_GUARDIAN_AURA, EFFECT_2 } });
    }

    bool Load() override
    {
        return GetCaster()->HasAuraEffect(SPELL_DRUID_GALACTIC_GUARDIAN_AURA, EFFECT_2)
            && !std::any_cast<FreeMoonfire>(&GetSpell()->m_customArg);
    }

    void CalculateDamage(SpellEffectInfo const& /*effectInfo*/, Unit* /*victim*/, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
    {
        if (AuraEffect const* galactic = GetCaster()->GetAuraEffect(SPELL_DRUID_GALACTIC_GUARDIAN_AURA, EFFECT_2))
            AddPct(pctMod, galactic->GetAmount());
    }

    void Register() override
    {
        CalcDamage += SpellCalcDamageFn(spell_dru_galactic_guardian_moonfire::CalculateDamage);
    }
};

// 213708 - Galactic Guardian: the Moonfire the druid casts ends it (spell_dru_moonfire), after both of its targets were struck
class spell_dru_galactic_guardian_buff : public AuraScript
{
    static bool CheckProc(AuraScript const&, ProcEventInfo const& /*eventInfo*/)
    {
        return false;
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_dru_galactic_guardian_buff::CheckProc);
    }
};

// 774 - Rejuvenation
class spell_dru_germination : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DRUID_REJUVENATION, SPELL_DRUID_GERMINATION, SPELL_DRUID_REJUVENATION_GERMINATION });
    }

    void PickRejuvenationVariant(WorldObject*& target) const
    {
        Unit* caster = GetCaster();

        // Germination talent.
        if (caster->HasAura(SPELL_DRUID_GERMINATION))
        {
            Unit* unitTarget = target->ToUnit();
            Aura* rejuvenationAura = unitTarget->GetAura(SPELL_DRUID_REJUVENATION, caster->GetGUID());
            Aura* germinationAura = unitTarget->GetAura(SPELL_DRUID_REJUVENATION_GERMINATION, caster->GetGUID());

            // if target doesn't have Rejuventation, cast passes through.
            if (!rejuvenationAura)
                return;

            // if target has Rejuvenation, but not Germination, or Germination has lower remaining duration than Rejuvenation, then cast Germination
            if (germinationAura && germinationAura->GetDuration() >= rejuvenationAura->GetDuration())
                return;

            caster->CastSpell(target, SPELL_DRUID_REJUVENATION_GERMINATION,
                CastSpellExtraArgs(TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR)
                .SetTriggeringSpell(GetSpell()));

            // prevent aura refresh (but cast must still happen to consume mana)
            target = nullptr;
        }
    }

    void Register() override
    {
        OnObjectTargetSelect += SpellObjectTargetSelectFn(spell_dru_germination::PickRejuvenationVariant, EFFECT_0, TARGET_UNIT_TARGET_ALLY);
    }
};

// 24858 - Moonkin Form
class spell_dru_glyph_of_stars : public AuraScript
{
    bool Validate(SpellInfo const* /*spell*/) override
    {
        return ValidateSpellInfo({ SPELL_DRUID_GLYPH_OF_STARS, SPELL_DRUID_GLYPH_OF_STARS_VISUAL });
    }

    void OnApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        Unit* target = GetTarget();
        if (target->HasAura(SPELL_DRUID_GLYPH_OF_STARS))
            target->CastSpell(target, SPELL_DRUID_GLYPH_OF_STARS_VISUAL, true);
    }

    void OnRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        GetTarget()->RemoveAurasDueToSpell(SPELL_DRUID_GLYPH_OF_STARS_VISUAL);
    }

    void Register() override
    {
        OnEffectApply += AuraEffectApplyFn(spell_dru_glyph_of_stars::OnApply, EFFECT_1, SPELL_AURA_MOD_SHAPESHIFT, AURA_EFFECT_HANDLE_REAL);
        OnEffectRemove += AuraEffectRemoveFn(spell_dru_glyph_of_stars::OnRemove, EFFECT_1, SPELL_AURA_MOD_SHAPESHIFT, AURA_EFFECT_HANDLE_REAL);
    }
};

// 210706 - Gore
class spell_dru_gore : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DRUID_GORE_PROC, SPELL_DRUID_MANGLE });
    }

    bool CheckEffectProc(AuraEffect const* aurEff, ProcEventInfo& /*eventInfo*/)
    {
        return roll_chance(aurEff->GetAmount());
    }

    void HandleProc(AuraEffect* /*aurEff*/, ProcEventInfo& /*procInfo*/)
    {
        Unit* owner = GetTarget();
        owner->CastSpell(owner, SPELL_DRUID_GORE_PROC);
        owner->GetSpellHistory()->ResetCooldown(SPELL_DRUID_MANGLE, true);
    }

    void Register() override
    {
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_dru_gore::CheckEffectProc, EFFECT_0, SPELL_AURA_DUMMY);
        OnEffectProc += AuraEffectProcFn(spell_dru_gore::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 213680 - Guardian of Elune
// Triggered by 22842 - Frenzied Regeneration
class spell_dru_guardian_of_elune_healing : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_DRUID_GUARDIAN_OF_ELUNE_AURA, EFFECT_1 } });
    }

    void CalculateAmount(AuraEffect const* /*aurEff*/, SpellEffectValue& amount, bool& canBeRecalculated)
    {
        canBeRecalculated = false;

        Unit* caster = GetCaster();
        if (!caster)
            return;

        if (AuraEffect* guardianOfElune = caster->GetAuraEffect(SPELL_DRUID_GUARDIAN_OF_ELUNE_AURA, EFFECT_1))
            AddPct(amount, guardianOfElune->GetAmount());
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_dru_guardian_of_elune_healing::CalculateAmount, EFFECT_0, SPELL_AURA_OBS_MOD_HEALTH);
    }
};

// 99 - Incapacitating Roar
class spell_dru_incapacitating_roar : public spell_dru_base_transformer
{
protected:
    bool ToCatForm() const override { return false; }
};

// 29166 - Innervate
class spell_dru_innervate : public SpellScript
{
    SpellCastResult CheckCast()
    {
        Player* target = Object::ToPlayer(GetExplTargetUnit());
        if (!target)
            return SPELL_FAILED_BAD_TARGETS;

        ChrSpecializationEntry const* spec = target->GetPrimarySpecializationEntry();
        if (!spec || spec->GetRole() != ChrSpecializationRole::Healer)
            return SPELL_FAILED_BAD_TARGETS;

        return SPELL_CAST_OK;
    }

    void HandleRank2()
    {
        Unit* caster = GetCaster();
        if (caster != GetHitUnit())
            if (AuraEffect const* innervateR2 = caster->GetAuraEffect(SPELL_DRUID_INNERVATE_RANK_2, EFFECT_0))
                caster->CastSpell(caster, SPELL_DRUID_INNERVATE,
                    CastSpellExtraArgs(TRIGGERED_IGNORE_SPELL_AND_CATEGORY_CD | TRIGGERED_IGNORE_CAST_IN_PROGRESS)
                    .SetTriggeringSpell(GetSpell())
                    .AddSpellMod(SPELLVALUE_BASE_POINT0, -innervateR2->GetAmount()));

    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_dru_innervate::CheckCast);
        OnHit += SpellHitFn(spell_dru_innervate::HandleRank2);
    }
};

// 117679 - Incarnation (Passive)
class spell_dru_incarnation : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DRUID_INCARNATION_TREE_OF_LIFE });
    }

    void OnRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/) const
    {
        GetTarget()->RemoveAurasDueToSpell(SPELL_DRUID_INCARNATION_TREE_OF_LIFE);
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_dru_incarnation::OnRemove, EFFECT_0, SPELL_AURA_IGNORE_SPELL_COOLDOWN, AURA_EFFECT_HANDLE_REAL);
    }
};

// 33891 - Incarnation: Tree of Life (Talent, Shapeshift)
class spell_dru_incarnation_tree_of_life : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DRUID_INCARNATION });
    }

    void AfterApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/) const
    {
        if (!GetTarget()->HasAura(SPELL_DRUID_INCARNATION))
            GetTarget()->CastSpell(GetTarget(), SPELL_DRUID_INCARNATION, true);
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_dru_incarnation_tree_of_life::AfterApply, EFFECT_2, SPELL_AURA_PERIODIC_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 740 - Tranquility (aura): "Roots form around you while channeling, absorbing up to $s6% of your health in damage". The absorb
// effect has no base points in DB2; without its amount the first hit on the druid breaks the shield and ends the raid heal with it.
class spell_dru_tranquility_aura : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_5 } });
    }

    void CalculateAbsorb(AuraEffect const* /*aurEff*/, SpellEffectValue& amount, bool& /*canBeRecalculated*/) const
    {
        if (Unit* caster = GetCaster())
            amount = CalculatePct(double(caster->GetMaxHealth()), GetEffectInfo(EFFECT_5).CalcValue(caster));
    }

    void AfterRemove(AuraEffect const* aurEff, AuraEffectHandleModes /*mode*/) const
    {
        Unit* target = GetTarget();
        if (GetTargetApplication()->GetRemoveMode() == AURA_REMOVE_BY_EXPIRE || GetCasterGUID() != target->GetGUID())
            return;
        TC_LOG_INFO("spells.cast", "Tranquility 740 of {} ended after {} ms of {}: remove mode {}, ticks {}",
            target->GetName(), GetMaxDuration() - GetDuration(), GetMaxDuration(), uint32(GetTargetApplication()->GetRemoveMode()),
            aurEff->GetTickNumber());
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_dru_tranquility_aura::CalculateAbsorb, EFFECT_4, SPELL_AURA_SCHOOL_ABSORB);
        AfterEffectRemove += AuraEffectRemoveFn(spell_dru_tranquility_aura::AfterRemove, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL, AURA_EFFECT_HANDLE_REAL);
    }
};

// 40442 - Druid Tier 6 Trinket
class spell_dru_item_t6_trinket : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo(
        {
            SPELL_DRUID_BLESSING_OF_REMULOS,
            SPELL_DRUID_BLESSING_OF_ELUNE,
            SPELL_DRUID_BLESSING_OF_CENARIUS
        });
    }

    void HandleProc(AuraEffect* aurEff, ProcEventInfo& eventInfo)
    {
        PreventDefaultAction();
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        if (!spellInfo)
            return;

        uint32 spellId;
        int32 chance;

        // Starfire
        if (spellInfo->SpellFamilyFlags[0] & 0x00000004)
        {
            spellId = SPELL_DRUID_BLESSING_OF_REMULOS;
            chance = 25;
        }
        // Rejuvenation
        else if (spellInfo->SpellFamilyFlags[0] & 0x00000010)
        {
            spellId = SPELL_DRUID_BLESSING_OF_ELUNE;
            chance = 25;
        }
        // Mangle (Bear) and Mangle (Cat)
        else if (spellInfo->SpellFamilyFlags[1] & 0x00000440)
        {
            spellId = SPELL_DRUID_BLESSING_OF_CENARIUS;
            chance = 40;
        }
        else
            return;

        if (roll_chance(chance))
            eventInfo.GetActor()->CastSpell(nullptr, spellId, aurEff);
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_dru_item_t6_trinket::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 33763 - Lifebloom
class spell_dru_lifebloom : public AuraScript
{
    bool Validate(SpellInfo const* /*spell*/) override
    {
        return ValidateSpellInfo({ SPELL_DRUID_LIFEBLOOM_FINAL_HEAL, SPELL_DRUID_LIFETREADING, SPELL_DRUID_LIFETREADING_EFFLORESCENCE });
    }

    void AfterRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        // Final heal only on duration end
        if (GetTargetApplication()->GetRemoveMode() == AURA_REMOVE_BY_EXPIRE || GetTargetApplication()->GetRemoveMode() == AURA_REMOVE_BY_ENEMY_SPELL)
            GetCaster()->CastSpell(GetUnitOwner(), SPELL_DRUID_LIFEBLOOM_FINAL_HEAL, true);
    }

    // Lifetreading (1217941) replaces the Efflorescence button with a passive: Efflorescence grows beneath the Lifebloom
    // target's feet - when Lifebloom lands on a target standing outside the druid's Efflorescence, and whenever the druid
    // has none (it lasts 30 s, so a Lifebloom kept up grows one every 30 s).
    void GrowEfflorescence(AuraEffect const* aurEff, bool landed) const
    {
        Unit* caster = GetCaster();
        Unit* target = GetTarget();
        if (!caster || !target->IsAlive() || !caster->HasAura(SPELL_DRUID_LIFETREADING))
            return;

        if (AreaTrigger const* efflorescence = caster->GetAreaTrigger(SPELL_DRUID_LIFETREADING_EFFLORESCENCE))
            if (!landed || target->GetExactDist2d(efflorescence) <= efflorescence->GetMaxSearchRadius())
                return;

        caster->CastSpell(target->GetPosition(), SPELL_DRUID_LIFETREADING_EFFLORESCENCE, CastSpellExtraArgs(aurEff));
    }

    void AfterApply(AuraEffect const* aurEff, AuraEffectHandleModes /*mode*/) const
    {
        GrowEfflorescence(aurEff, true);
    }

    void OnPeriodic(AuraEffect const* aurEff) const
    {
        GrowEfflorescence(aurEff, false);
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_dru_lifebloom::AfterApply, EFFECT_0, SPELL_AURA_PERIODIC_HEAL, AURA_EFFECT_HANDLE_REAL);
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_dru_lifebloom::OnPeriodic, EFFECT_0, SPELL_AURA_PERIODIC_HEAL);
        AfterEffectRemove += AuraEffectRemoveFn(spell_dru_lifebloom::AfterRemove, EFFECT_0, SPELL_AURA_PERIODIC_HEAL, AURA_EFFECT_HANDLE_REAL);
    }
};

namespace RestorationBlooms
{
enum : uint32
{
    SPELL_LIFEBLOOM                 = 33763,
    SPELL_LIFEBLOOM_BLOOM           = 33778,
    SPELL_REGROWTH                  = 8936,
    SPELL_WILD_GROWTH               = 48438,
    SPELL_EFFLORESCENCE_HEAL        = 81269,
    SPELL_SWIFTMEND                 = 18562,
    SPELL_EVERBLOOM_SPLASH_TALENT   = 1244331,
    SPELL_EVERBLOOM_SPLASH          = 1244341,
    SPELL_EVERBLOOM_FRENZY_TALENT   = 1244470,
    SPELL_THRIVING_GROWTH           = 439528,
    SPELL_SYMBIOTIC_BLOOMS          = 439530,
    SPELL_GREEN_THUMB               = 1270565,
    SPELL_TWIN_SPROUTS              = 440117,
    SPELL_IMPLANT                   = 440118,
    SPELL_BURSTING_GROWTH_TALENT    = 440120,
    SPELL_BURSTING_GROWTH_HEAL      = 440121,
    SPELL_RAMPANCY                  = 1270586,
};

// The caster's living group members in its map (the caster alone without a group).
std::vector<Unit*> GroupMembers(Unit* caster)
{
    std::vector<Unit*> members;
    Player* player = caster->ToPlayer();
    Group* group = player ? player->GetGroup() : nullptr;
    if (!group)
    {
        members.push_back(caster);
        return members;
    }

    for (GroupReference const& ref : group->GetMembers())
        if (Player* member = ref.GetSource())
            if (member->IsInMap(caster) && member->IsAlive())
                members.push_back(member);
    return members;
}

// Grows one Symbiotic Bloom on the target; Twin Sprouts grows a second one on another injured member nearby.
void GrowSymbioticBloom(Unit* caster, Unit* target, bool twin = true)
{
    if (!target || !target->IsAlive())
        return;

    caster->CastSpell(target, SPELL_SYMBIOTIC_BLOOMS, CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK });

    if (!twin)
        return;
    AuraEffect const* twinSprouts = caster->GetAuraEffect(SPELL_TWIN_SPROUTS, EFFECT_0);
    if (!twinSprouts || !roll_chance(twinSprouts->GetAmountAsInt()))
        return;

    std::vector<Unit*> candidates;
    for (Unit* member : GroupMembers(caster))
        if (member != target && member->IsWithinDistInMap(target, 40.0f) && !member->IsFullHealth())
            candidates.push_back(member);
    if (!candidates.empty())
        GrowSymbioticBloom(caster, Trinity::Containers::SelectRandomContainerElement(candidates), false);
}

// Bursting Growth 440120: flowers grow around the target, healing it and up to $440121s2 nearby allies.
void BurstingGrowth(Unit* caster, Unit* target, int32 effectivenessPct = 100)
{
    if (!target || !caster->HasAura(SPELL_BURSTING_GROWTH_TALENT))
        return;

    CastSpellExtraArgs args(TRIGGERED_FULL_MASK);
    args.SetOriginalCaster(caster->GetGUID());
    if (effectivenessPct != 100)
        if (SpellInfo const* heal = sSpellMgr->GetSpellInfo(SPELL_BURSTING_GROWTH_HEAL, caster->GetMap()->GetDifficultyID()))
            args.AddSpellMod(SPELLVALUE_BASE_POINT0, CalculatePct(heal->GetEffect(EFFECT_0).CalcValue(caster), effectivenessPct));
    caster->CastSpell(target, SPELL_BURSTING_GROWTH_HEAL, args);
}
}

// 439528 - Thriving Growth (Restoration): Wild Growth, Regrowth and Efflorescence healing grows Symbiotic Blooms 439530 on the
// healed target. DB2 carries only the growth accumulator's inputs, not the chance it gives; the chance per heal event is the one
// retail Warcraft Logs show for these heals with Green Thumb 1270565 taken (blooms applied on the healed target at the heal, per
// heal event of that spell), and Green Thumb's rate bonus scales it.
class spell_dru_thriving_growth : public AuraScript
{
    static constexpr float WildGrowthChance = 2.66f;
    static constexpr float RegrowthChance = 2.02f;
    static constexpr float EfflorescenceChance = 2.87f;
    static constexpr float MeasuredGreenThumbPct = 20.0f;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ RestorationBlooms::SPELL_SYMBIOTIC_BLOOMS });
    }

    bool CheckProc(ProcEventInfo& eventInfo)
    {
        HealInfo const* healInfo = eventInfo.GetHealInfo();
        if (!healInfo || !healInfo->GetSpellInfo() || !eventInfo.GetActionTarget())
            return false;
        switch (healInfo->GetSpellInfo()->Id)
        {
            case RestorationBlooms::SPELL_WILD_GROWTH:
            case RestorationBlooms::SPELL_REGROWTH:
            case RestorationBlooms::SPELL_EFFLORESCENCE_HEAL:
                return true;
            default:
                return false;
        }
    }

    void HandleProc(ProcEventInfo& eventInfo)
    {
        Unit* caster = GetTarget();
        float chance = EfflorescenceChance;
        switch (eventInfo.GetHealInfo()->GetSpellInfo()->Id)
        {
            case RestorationBlooms::SPELL_WILD_GROWTH: chance = WildGrowthChance; break;
            case RestorationBlooms::SPELL_REGROWTH: chance = RegrowthChance; break;
            default: break;
        }
        float greenThumbPct = 0.0f;
        if (AuraEffect const* greenThumb = caster->GetAuraEffect(RestorationBlooms::SPELL_GREEN_THUMB, EFFECT_1))
            greenThumbPct = float(greenThumb->GetAmount());
        chance *= (100.0f + greenThumbPct) / (100.0f + MeasuredGreenThumbPct);
        if (roll_chance(chance))
            RestorationBlooms::GrowSymbioticBloom(caster, eventInfo.GetActionTarget());
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_dru_thriving_growth::CheckProc);
        OnProc += AuraProcFn(spell_dru_thriving_growth::HandleProc);
    }
};

// 439530 - Symbiotic Blooms: Rampancy 1270586 gives each 2 s tick a $s2% chance to trigger Bursting Growth at $s4% effectiveness;
// Bursting Growth 440120 grows its flowers when the bloom expires.
class spell_dru_symbiotic_blooms : public AuraScript
{
    void HandlePeriodic(AuraEffect const* /*aurEff*/) const
    {
        Unit* caster = GetCaster();
        if (!caster)
            return;
        if (AuraEffect const* rampancy = caster->GetAuraEffect(RestorationBlooms::SPELL_RAMPANCY, EFFECT_1))
            if (roll_chance(rampancy->GetAmountAsInt()))
                if (AuraEffect const* effectiveness = caster->GetAuraEffect(RestorationBlooms::SPELL_RAMPANCY, EFFECT_3))
                    RestorationBlooms::BurstingGrowth(caster, GetTarget(), effectiveness->GetAmountAsInt());
    }

    void AfterRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/) const
    {
        if (GetTargetApplication()->GetRemoveMode() != AURA_REMOVE_BY_EXPIRE)
            return;
        if (Unit* caster = GetCaster())
            RestorationBlooms::BurstingGrowth(caster, GetTarget());
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_dru_symbiotic_blooms::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_HEAL);
        AfterEffectRemove += AuraEffectRemoveFn(spell_dru_symbiotic_blooms::AfterRemove, EFFECT_0, SPELL_AURA_PERIODIC_HEAL, AURA_EFFECT_HANDLE_REAL);
    }
};

// 440121 - Bursting Growth: the target and up to $s2 injured allies within the radius.
class spell_dru_bursting_growth_heal : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets) const
    {
        WorldObject* primary = GetExplTargetUnit();
        int32 const others = GetEffectInfo(EFFECT_1).CalcValueAsInt(GetCaster());
        if (primary)
            targets.remove(primary);
        Trinity::SelectRandomInjuredTargets(targets, others, true, GetCaster());
        if (primary)
            targets.push_back(primary);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_dru_bursting_growth_heal::FilterTargets, EFFECT_0, TARGET_UNIT_DEST_AREA_ALLY);
    }
};

// 774 - Rejuvenation: cast on a target carrying the druid's Symbiotic Blooms, Bursting Growth 440120 grows its flowers.
class spell_dru_rejuvenation_bursting_growth : public SpellScript
{
    bool Load() override
    {
        return GetCaster()->HasAura(RestorationBlooms::SPELL_BURSTING_GROWTH_TALENT);
    }

    void HandleHit(SpellEffIndex /*effIndex*/) const
    {
        Unit* target = GetHitUnit();
        if (target && target->HasAura(RestorationBlooms::SPELL_SYMBIOTIC_BLOOMS, GetCaster()->GetGUID()))
            RestorationBlooms::BurstingGrowth(GetCaster(), target);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_dru_rejuvenation_bursting_growth::HandleHit, EFFECT_0, SPELL_EFFECT_APPLY_AURA);
    }
};

// 18562 - Swiftmend: Everbloom 1244470 makes the druid's Lifebloom bloom $1244470s1 times; Implant 440118 grows a Symbiotic Bloom
// on the target.
class spell_dru_swiftmend_blooms : public SpellScript
{
    void HandleAfterCast() const
    {
        Unit* caster = GetCaster();
        if (AuraEffect const* frenzy = caster->GetAuraEffect(RestorationBlooms::SPELL_EVERBLOOM_FRENZY_TALENT, EFFECT_0))
        {
            std::vector<Unit*> lifebloomTargets;
            for (Aura const* aura : caster->GetSingleCastAuras())
                if (aura->GetId() == RestorationBlooms::SPELL_LIFEBLOOM && aura->GetUnitOwner() && aura->GetUnitOwner()->IsAlive())
                    lifebloomTargets.push_back(aura->GetUnitOwner());
            for (Unit* target : lifebloomTargets)
                for (int32 i = 0; i < frenzy->GetAmountAsInt(); ++i)
                    caster->CastSpell(target, RestorationBlooms::SPELL_LIFEBLOOM_BLOOM, CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK });
        }

        if (caster->HasAura(RestorationBlooms::SPELL_IMPLANT))
            if (Unit* target = GetExplTargetUnit())
                RestorationBlooms::GrowSymbioticBloom(caster, target);
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_dru_swiftmend_blooms::HandleAfterCast);
    }
};

// 48438 - Wild Growth: Implant 440118 grows a Symbiotic Bloom on the target.
class spell_dru_wild_growth_implant : public SpellScript
{
    bool Load() override
    {
        return GetCaster()->HasAura(RestorationBlooms::SPELL_IMPLANT);
    }

    void HandleAfterCast() const
    {
        if (Unit* target = GetExplTargetUnit())
            RestorationBlooms::GrowSymbioticBloom(GetCaster(), target);
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_dru_wild_growth_implant::HandleAfterCast);
    }
};

// 33763 - Lifebloom: refreshed or re-applied with 30 percent or less of its duration left, it blooms (33778) first.
class spell_dru_lifebloom_refresh : public SpellScript
{
    void HandleBeforeHit(SpellMissInfo missInfo) const
    {
        Unit* target = GetHitUnit();
        if (missInfo != SPELL_MISS_NONE || !target)
            return;
        Aura const* lifebloom = target->GetAura(RestorationBlooms::SPELL_LIFEBLOOM, GetCaster()->GetGUID());
        if (!lifebloom || lifebloom->GetMaxDuration() <= 0 || lifebloom->GetDuration() * 10 > lifebloom->GetMaxDuration() * 3)
            return;
        GetCaster()->CastSpell(target, RestorationBlooms::SPELL_LIFEBLOOM_BLOOM, CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK });
    }

    void Register() override
    {
        BeforeHit += BeforeSpellHitFn(spell_dru_lifebloom_refresh::HandleBeforeHit);
    }
};

// 33778 - Lifebloom (bloom): Everbloom 1244331 heals up to $1244331s3 injured allies within $1244341a1 yd of the target for
// $1244331s2 percent of the bloom (Everbloom 1244341), the most injured first.
class spell_dru_lifebloom_bloom_everbloom : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { RestorationBlooms::SPELL_EVERBLOOM_SPLASH_TALENT, EFFECT_2 } })
            && ValidateSpellInfo({ RestorationBlooms::SPELL_EVERBLOOM_SPLASH });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(RestorationBlooms::SPELL_EVERBLOOM_SPLASH_TALENT);
    }

    void HandleAfterHit() const
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        AuraEffect const* pct = caster->GetAuraEffect(RestorationBlooms::SPELL_EVERBLOOM_SPLASH_TALENT, EFFECT_1);
        AuraEffect const* count = caster->GetAuraEffect(RestorationBlooms::SPELL_EVERBLOOM_SPLASH_TALENT, EFFECT_2);
        int32 const bloom = GetHitHeal();
        if (!target || !pct || !count || bloom <= 0)
            return;
        SpellInfo const* splash = sSpellMgr->GetSpellInfo(RestorationBlooms::SPELL_EVERBLOOM_SPLASH, caster->GetMap()->GetDifficultyID());
        if (!splash)
            return;
        float const radius = splash->GetEffect(EFFECT_0).CalcRadius(caster, SpellTargetIndex::TargetB).Max;

        std::vector<Unit*> injured;
        for (Unit* member : RestorationBlooms::GroupMembers(caster))
            if (member != target && !member->IsFullHealth() && member->IsWithinDistInMap(target, radius))
                injured.push_back(member);
        std::sort(injured.begin(), injured.end(), [](Unit const* a, Unit const* b) { return a->GetHealthPct() < b->GetHealthPct(); });
        if (injured.size() > size_t(std::max(count->GetAmountAsInt(), 0)))
            injured.resize(count->GetAmountAsInt());

        uint32 const amount = uint32(CalculatePct(bloom, pct->GetAmount()));
        for (Unit* ally : injured)
        {
            HealInfo healInfo(caster, ally, amount, splash, splash->GetSchoolMask());
            caster->HealBySpell(healInfo);
        }
    }

    void Register() override
    {
        AfterHit += SpellHitFn(spell_dru_lifebloom_bloom_everbloom::HandleAfterHit);
    }
};

namespace KeeperOfTheGrove
{
enum : uint32
{
    SPELL_SWIFTMEND                 = 18562,
    SPELL_GROVE_GUARDIANS_TALENT    = 1226140,
    SPELL_GROVE_GUARDIANS_SUMMON    = 102693,
    SPELL_DREAM_SURGE               = 433831,
    SPELL_POWER_OF_THE_DREAM        = 434220,
    SPELL_DREAM_BLOOM               = 434141,
    SPELL_HARMONY_OF_THE_GROVE      = 428731,
    SPELL_HARMONY_OF_THE_GROVE_BUFF = 428737,
    SPELL_TREANT_SWIFTMEND          = 142421,
    SPELL_TREANT_NOURISH            = 422090,
    SPELL_SYLVAN_BECKONING_EMPOWER  = 1264680,
    SPELL_SYLVAN_BECKONING_DRYAD    = 1264618,
    SPELL_DRYAD_TRANQUILITY         = 1264659,
    SPELL_DRYAD_REGROWTH            = 1264664,
};

// "${$1236573s1*5} over $d": the Dryad's Tranquility heals five times.
constexpr uint32 DryadTranquilityTicks = 5;
constexpr Milliseconds DryadTranquilityInterval = 1s;

// A heal a Grove Guardian or Dryad casts for its druid: the druid is the original caster, so the heal scales with the druid's
// spell power, critical strike, versatility and healing modifiers.
CastSpellExtraArgs OwnerHealArgs(Unit const* owner, TriggerCastFlags flags = TRIGGERED_FULL_MASK)
{
    CastSpellExtraArgs args(flags);
    args.SetOriginalCaster(owner->GetGUID());
    return args;
}

// Grove Guardians 1226140: "Casting Swiftmend or Wild Growth summons a Treant"; Dream Surge 433831: "When Grove Guardians are
// summoned, they grow Dream Petals on your target" (Dream Bloom 434141).
void SummonGroveGuardian(Unit* caster, Unit* target)
{
    if (!target || !target->IsAlive() || !caster->HasAura(SPELL_GROVE_GUARDIANS_TALENT))
        return;

    caster->CastSpell(target, SPELL_GROVE_GUARDIANS_SUMMON, CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK });
    if (caster->HasAura(SPELL_DREAM_SURGE))
        caster->CastSpell(target, SPELL_DREAM_BLOOM, CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK });
}
}

// 18562 - Swiftmend
// 48438 - Wild Growth
// Grove Guardians 1226140 summons a Treant on the spell's target; a Swiftmend empowered by Sylvan Beckoning 1264680 also summons a
// Dryad (1264618) and spends one empowerment.
class spell_dru_grove_guardians : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ KeeperOfTheGrove::SPELL_GROVE_GUARDIANS_SUMMON, KeeperOfTheGrove::SPELL_DREAM_BLOOM,
            KeeperOfTheGrove::SPELL_SYLVAN_BECKONING_DRYAD });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(KeeperOfTheGrove::SPELL_GROVE_GUARDIANS_TALENT)
            || GetCaster()->HasAura(KeeperOfTheGrove::SPELL_SYLVAN_BECKONING_EMPOWER);
    }

    void HandleAfterCast() const
    {
        Unit* caster = GetCaster();
        KeeperOfTheGrove::SummonGroveGuardian(caster, GetExplTargetUnit());

        if (GetSpellInfo()->Id != KeeperOfTheGrove::SPELL_SWIFTMEND)
            return;
        if (Aura* empower = caster->GetAura(KeeperOfTheGrove::SPELL_SYLVAN_BECKONING_EMPOWER))
        {
            caster->CastSpell(caster, KeeperOfTheGrove::SPELL_SYLVAN_BECKONING_DRYAD, CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK });
            empower->ModStackAmount(-1);
        }
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_dru_grove_guardians::HandleAfterCast);
    }
};

// 434141 - Dream Bloom: up to Dream Surge's $433831s2 allies near the target, plus Power of the Dream's $434220s2, the injured first.
class spell_dru_dream_bloom : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { KeeperOfTheGrove::SPELL_DREAM_SURGE, EFFECT_1 }, { KeeperOfTheGrove::SPELL_POWER_OF_THE_DREAM, EFFECT_1 } });
    }

    void FilterTargets(std::list<WorldObject*>& targets) const
    {
        Unit* caster = GetCaster();
        int32 count = sSpellMgr->AssertSpellInfo(KeeperOfTheGrove::SPELL_DREAM_SURGE, DIFFICULTY_NONE)->GetEffect(EFFECT_1).CalcValueAsInt();
        if (AuraEffect const* powerOfTheDream = caster->GetAuraEffect(KeeperOfTheGrove::SPELL_POWER_OF_THE_DREAM, EFFECT_1))
            count += powerOfTheDream->GetAmountAsInt();
        Trinity::SelectRandomInjuredTargets(targets, std::max(count, 1), true, caster);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_dru_dream_bloom::FilterTargets, EFFECT_0, TARGET_UNIT_DEST_AREA_ALLY);
    }
};

// 422090 - Nourish (Grove Guardian)
// 142421 - Swiftmend (Grove Guardian)
// 1264664 - Regrowth (Dryad)
// "Heals a friendly target": the single druid's group member with the lowest health percentage in the spell's radius.
class spell_dru_grove_single_heal : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets) const
    {
        Unit const* owner = GetOriginalCaster();
        if (!owner)
            owner = GetCaster()->ToUnit() ? GetCaster()->ToUnit()->GetCharmerOrOwnerOrSelf() : nullptr;

        WorldObject* lowest = nullptr;
        float lowestPct = 101.0f;
        for (WorldObject* target : targets)
        {
            Unit* unit = target->ToUnit();
            if (!unit || !unit->IsAlive() || !unit->IsPlayer() || (owner && !unit->IsInRaidWith(owner)))
                continue;
            if (unit->GetHealthPct() < lowestPct)
            {
                lowest = unit;
                lowestPct = unit->GetHealthPct();
            }
        }

        targets.clear();
        if (lowest)
            targets.push_back(lowest);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_dru_grove_single_heal::FilterTargets, EFFECT_0, TARGET_UNIT_DEST_AREA_ALLY);
    }
};

// 1264659 - Tranquility (Dryad): "Heals all allies within $a2 yards": the druid's group members, not their pets and guardians.
class spell_dru_dryad_tranquility : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets) const
    {
        Unit const* owner = GetOriginalCaster();
        targets.remove_if([owner](WorldObject const* target)
        {
            Unit const* unit = target->ToUnit();
            return !unit || !unit->IsPlayer() || (owner && !unit->IsInRaidWith(owner));
        });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_dru_dryad_tranquility::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ALLY);
    }
};

// 1264614 - Sylvan Beckoning (Restoration): "Your periodic heals have a chance to empower your next Swiftmend" (1264680). The
// chance is the talent's DB2 procs per minute (SpellProcsPerMinute 86: 1, hasted) on the druid's periodic heals.
class spell_dru_sylvan_beckoning : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ KeeperOfTheGrove::SPELL_SYLVAN_BECKONING_EMPOWER });
    }

    bool CheckProc(ProcEventInfo& eventInfo) const
    {
        Player const* druid = GetTarget()->ToPlayer();
        return eventInfo.GetHealInfo() && druid && druid->GetPrimarySpecialization() == ChrSpecialization::DruidRestoration;
    }

    void HandleProc(AuraEffect* aurEff, ProcEventInfo& /*eventInfo*/) const
    {
        GetTarget()->CastSpell(GetTarget(), KeeperOfTheGrove::SPELL_SYLVAN_BECKONING_EMPOWER, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK, .TriggeringAura = aurEff });
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_dru_sylvan_beckoning::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_dru_sylvan_beckoning::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 455797 - Cenarius' Might: "$?a137013[Entering Eclipse increases your haste by $455801s1%][Swiftmend healing is increased by $s2%]".
// The haste (EFFECT_0, 455801) is the Balance Druid 137013 half of the talent; another druid gets only the Swiftmend modifier.
class spell_dru_cenarius_might : public AuraScript
{
    static constexpr uint32 SPELL_BALANCE_DRUID = 137013;

    bool CheckEffectProc(AuraEffect const* /*aurEff*/, ProcEventInfo& /*eventInfo*/) const
    {
        return GetTarget()->HasAura(SPELL_BALANCE_DRUID);
    }

    void Register() override
    {
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_dru_cenarius_might::CheckEffectProc, EFFECT_0, SPELL_AURA_PROC_TRIGGER_SPELL);
    }
};

// 54983 - Treant (Grove Guardians 102693): on arrival it casts Swiftmend 142421 and, with Harmony of the Grove 428731, raises its
// druid's healing (428737 on the summoner); then it casts Nourish 422090 until it leaves. Its casts run at the druid's casting
// speed and its heals are the druid's (KeeperOfTheGrove::OwnerHealArgs).
struct npc_dru_grove_guardian : public ScriptedAI
{
    using ScriptedAI::ScriptedAI;

    void IsSummonedBy(WorldObject* summoner) override
    {
        Unit* owner = summoner->ToUnit();
        if (!owner)
            return;

        me->SetReactState(REACT_PASSIVE);
        me->SetModCastingSpeed(owner->m_unitData->ModCastingSpeed);
        me->CastSpell(me, KeeperOfTheGrove::SPELL_TREANT_SWIFTMEND, KeeperOfTheGrove::OwnerHealArgs(owner));
        if (owner->HasAura(KeeperOfTheGrove::SPELL_HARMONY_OF_THE_GROVE))
            me->CastSpell(owner, KeeperOfTheGrove::SPELL_HARMONY_OF_THE_GROVE_BUFF, CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK });
    }

    void MoveInLineOfSight(Unit* /*who*/) override { }
    void AttackStart(Unit* /*who*/) override { }
    void EnterEvadeMode(EvadeReason /*why*/) override { }

    void UpdateAI(uint32 /*diff*/) override
    {
        Unit* owner = me->GetOwner();
        if (!owner || !owner->IsAlive())
        {
            me->DespawnOrUnsummon();
            return;
        }

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        me->CastSpell(me, KeeperOfTheGrove::SPELL_TREANT_NOURISH, KeeperOfTheGrove::OwnerHealArgs(owner,
            TriggerCastFlags(TRIGGERED_IGNORE_GCD | TRIGGERED_IGNORE_SPELL_AND_CATEGORY_CD | TRIGGERED_IGNORE_POWER_COST | TRIGGERED_IGNORE_CASTER_AURASTATE)));
    }
};

// 255261 - Dryad (Sylvan Beckoning 1264618): it casts Regrowth 1264664 on the lowest health ally and Tranquility 1264659 five times,
// one a second at the druid's haste, then leaves and its buff on the druid ends.
struct npc_dru_sylvan_dryad : public ScriptedAI
{
    using ScriptedAI::ScriptedAI;

    void IsSummonedBy(WorldObject* summoner) override
    {
        Unit* owner = summoner->ToUnit();
        if (!owner)
            return;

        me->SetReactState(REACT_PASSIVE);
        me->CastSpell(me, KeeperOfTheGrove::SPELL_DRYAD_REGROWTH, KeeperOfTheGrove::OwnerHealArgs(owner));
        Tranquility(owner);
    }

    void MoveInLineOfSight(Unit* /*who*/) override { }
    void AttackStart(Unit* /*who*/) override { }
    void EnterEvadeMode(EvadeReason /*why*/) override { }

    void Tranquility(Unit* owner)
    {
        me->CastSpell(me, KeeperOfTheGrove::SPELL_DRYAD_TRANQUILITY, KeeperOfTheGrove::OwnerHealArgs(owner));
        ++_ticks;
        _timer = Milliseconds(int64(float(KeeperOfTheGrove::DryadTranquilityInterval.count()) * float(owner->m_unitData->ModSpellHaste)));
    }

    void UpdateAI(uint32 diff) override
    {
        Unit* owner = me->GetOwner();
        if (!owner || !owner->IsAlive())
        {
            me->DespawnOrUnsummon();
            return;
        }

        if (_ticks >= KeeperOfTheGrove::DryadTranquilityTicks)
            return;

        _timer -= Milliseconds(diff);
        if (_timer > 0ms)
            return;

        Tranquility(owner);
        if (_ticks >= KeeperOfTheGrove::DryadTranquilityTicks)
        {
            owner->RemoveAurasDueToSpell(KeeperOfTheGrove::SPELL_SYLVAN_BECKONING_DRYAD, owner->GetGUID());
            me->DespawnOrUnsummon(1s);
        }
    }

private:
    uint32 _ticks = 0;
    Milliseconds _timer = 0ms;
};

// 102793 - Ursol's Vortex (area trigger create properties 314)
// An enemy inside is slowed by 127797; the first time each one leaves, the winds pull it back to the centre: it jumps there with
// 118283.
struct at_dru_ursols_vortex : AreaTriggerAI
{
    using AreaTriggerAI::AreaTriggerAI;

    static constexpr uint32 Slow = 127797;
    static constexpr uint32 Pull = 118283;

    void OnUnitEnter(Unit* unit) override
    {
        Unit* caster = at->GetCaster();
        if (caster && caster->IsValidAttackTarget(unit))
            caster->CastSpell(unit, Slow, CastSpellExtraArgs(TRIGGERED_FULL_MASK));
    }

    void OnUnitExit(Unit* unit, AreaTriggerExitReason reason) override
    {
        unit->RemoveOwnedAura(Slow, at->GetCasterGuid());
        if (reason != AreaTriggerExitReason::NotInside)
            return;

        Unit* caster = at->GetCaster();
        if (!caster || !unit->IsAlive() || !caster->IsValidAttackTarget(unit)
            || unit->IsImmunedToSpell(sSpellMgr->AssertSpellInfo(Pull, DIFFICULTY_NONE), 1 << EFFECT_0, caster)
            || !_pulled.insert(unit->GetGUID()).second)
            return;

        unit->CastSpell(at->GetPosition(), Pull, CastSpellExtraArgs(TRIGGERED_FULL_MASK));
    }

private:
    GuidUnorderedSet _pulled;
};

// 211545 - Fury of Elune (damage): "Damage reduced on secondary targets"
class spell_dru_fury_of_elune_damage : public SpellScript
{
    void CalculateDamage(SpellEffectInfo const& /*spellEffectInfo*/, Unit const* victim, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
    {
        ObjectGuid const* followed = std::any_cast<ObjectGuid>(&GetSpell()->m_customArg);
        pctMod *= SpellDamageRules::BeamTargetMultiplier(followed && victim->GetGUID() == *followed, GetUnitTargetCountForEffect(EFFECT_0));
    }

    void Register() override
    {
        CalcDamage += SpellCalcDamageFn(spell_dru_fury_of_elune_damage::CalculateDamage);
    }
};

// 202770 - Fury of Elune (areatrigger 6887)
// The beam follows the spell's target and damages every enemy around it each half second for the aura's 8 s.
struct at_dru_fury_of_elune : AreaTriggerAI
{
    using AreaTriggerAI::AreaTriggerAI;

    void OnCreate(Spell const* creatingSpell) override
    {
        if (creatingSpell)
            if (Unit const* target = creatingSpell->m_targets.GetUnitTarget())
                _targetGUID = target->GetGUID();

        Unit* owner = at->GetCaster();
        // The Light of Elune's Fury of Elune lasts the talent's duration, not the spell's.
        if (owner && creatingSpell && creatingSpell->IsTriggered())
            if (AuraEffect const* lightOfElune = owner->GetAuraEffect(SPELL_DRUID_THE_LIGHT_OF_ELUNE, EFFECT_1))
                if (lightOfElune->GetAmount() > 0 && lightOfElune->GetAmount() < at->GetDuration())
                    at->SetDuration(lightOfElune->GetAmount());
        _scheduler.Schedule(owner ? TickPeriod(owner) : 500ms, [this](TaskContext& task)
        {
            Unit* caster = at->GetCaster();
            if (!caster)
                return;

            Position pos = at->GetPosition();
            if (Unit* target = ObjectAccessor::GetUnit(*at, _targetGUID))
                if (target->IsAlive())
                    pos = target->GetPosition();

            caster->CastSpell(pos, SPELL_DRUID_FURY_OF_ELUNE_DAMAGE, CastSpellExtraArgs(TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR)
                .SetCustomArg(_targetGUID));
            task.Repeat(TickPeriod(caster));
        });
    }

    // Boundless Moonlight 424058: the beam ends with a flash that blasts the enemies around it; both branches of the
    // talent's tooltip (Guardian and Balance) carry the flash.
    void OnRemove() override
    {
        Unit* caster = at->GetCaster();
        if (!caster || !caster->HasAura(SPELL_DRUID_BOUNDLESS_MOONLIGHT))
            return;
        Position pos = at->GetPosition();
        if (Unit* target = ObjectAccessor::GetUnit(*at, _targetGUID))
            if (target->IsAlive())
                pos = target->GetPosition();
        caster->CastSpell(pos, SPELL_DRUID_BOUNDLESS_MOONLIGHT_FLASH, TRIGGERED_FULL_MASK);
    }

    void OnUpdate(uint32 diff) override
    {
        _scheduler.Update(diff);
    }

    // The beam's 500 ms damage period is hasted, like the Astral Power periods of 202770.
    static Milliseconds TickPeriod(Unit const* caster)
    {
        return Milliseconds(std::max(100, int32(500.0f * caster->m_unitData->ModSpellHaste)));
    }

private:
    TaskScheduler _scheduler;
    ObjectGuid _targetGUID;
};

// 204066 - Lunar Beam
struct at_dru_lunar_beam : AreaTriggerAI
{
    using AreaTriggerAI::AreaTriggerAI;

    void OnCreate(Spell const* /*creatingSpell*/) override
    {
        constexpr uint32 BoundlessMoonlight     = 424058;
        constexpr uint32 BoundlessMoonlightAura = 425217;
        if (Unit* caster = at->GetCaster(); caster && caster->HasAura(BoundlessMoonlight))
            caster->CastSpell(caster, BoundlessMoonlightAura, TRIGGERED_FULL_MASK);

        _scheduler.Schedule(500ms, [this](TaskContext& task)
        {
            if (Unit* caster = at->GetCaster())
            {
                caster->CastSpell(caster, SPELL_DRUID_LUNAR_BEAM_HEAL, TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR);
                caster->CastSpell(at->GetPosition(), SPELL_DRUID_LUNAR_BEAM_DAMAGE, TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR);
            }
            task.Repeat(1s);
        });
    }

    void OnUpdate(uint32 diff) override
    {
        _scheduler.Update(diff);
    }

private:
    TaskScheduler _scheduler;
};

// 414613 - Lunar Beam (damage to the other enemies)
// The beam's own target takes 1270292 (Lunar Beam effect 4); the area damage skips every enemy carrying the caster's
// 1270292 and hits up to Lunar Beam effect 2's count of the others.
class spell_dru_lunar_beam_damage : public SpellScript
{
    static constexpr uint32 LunarBeam             = 204066;
    static constexpr uint32 LunarBeamTargetDamage = 1270292;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { LunarBeam, EFFECT_2 } }) && ValidateSpellInfo({ LunarBeamTargetDamage });
    }

    void FilterTargets(std::list<WorldObject*>& targets) const
    {
        Unit* caster = GetCaster();
        targets.remove_if([caster](WorldObject const* target)
        {
            Unit const* unit = target->ToUnit();
            return !unit || unit->HasAura(LunarBeamTargetDamage, caster->GetGUID());
        });

        int32 const maxTargets = sSpellMgr->AssertSpellInfo(LunarBeam, GetCastDifficulty())->GetEffect(EFFECT_2).CalcValue(caster);
        if (maxTargets > 0)
            Trinity::Containers::RandomResize(targets, maxTargets);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_dru_lunar_beam_damage::FilterTargets, EFFECT_0, TARGET_UNIT_DEST_AREA_ENEMY);
    }
};

// 429539 - Lunation
// Balance: each Arcane spell the druid casts reduces the cooldown of Fury of Elune by effect 0 and of New Moon, Half Moon
// and Full Moon by effect 1 (negative milliseconds). A cast counts once however many targets it hits; triggered spells,
// spells the druid has not learned and the damage over time ticks do not count. Guardian's Lunar Beam reduction is effect 2's spell modifier.
class spell_dru_lunation : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_1 } })
            && ValidateSpellInfo({ SPELL_DRUID_FURY_OF_ELUNE, SPELL_DRUID_NEW_MOON, SPELL_DRUID_HALF_MOON, SPELL_DRUID_FULL_MOON });
    }

    bool CheckProc(AuraEffect const* /*aurEff*/, ProcEventInfo& eventInfo)
    {
        Spell const* spell = eventInfo.GetProcSpell();
        if (!spell || spell->IsTriggered() || !(spell->GetSpellInfo()->GetSchoolMask() & SPELL_SCHOOL_MASK_ARCANE))
            return false;

        // Only the druid's own spells count: the Fury of Elune beam and Shooting Stars cast their Arcane damage as
        // untriggered spells the druid has not learned.
        Player const* player = GetTarget()->ToPlayer();
        if (!player || player->GetPrimarySpecialization() != ChrSpecialization::DruidBalance || !player->HasSpell(spell->GetSpellInfo()->Id))
            return false;

        if (spell->m_castId == _lastCastId)
            return false;

        _lastCastId = spell->m_castId;
        return true;
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo& /*eventInfo*/) const
    {
        SpellHistory* history = GetTarget()->GetSpellHistory();
        history->ModifyCooldown(SPELL_DRUID_FURY_OF_ELUNE, Milliseconds(int64(aurEff->GetAmount())));
        if (AuraEffect const* moons = GetEffect(EFFECT_1))
            for (uint32 moon : { SPELL_DRUID_NEW_MOON, SPELL_DRUID_HALF_MOON, SPELL_DRUID_FULL_MOON })
                history->ModifyCooldown(moon, Milliseconds(int64(moons->GetAmount())));
    }

    void Register() override
    {
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_dru_lunation::CheckProc, EFFECT_0, SPELL_AURA_DUMMY);
        OnEffectProc += AuraEffectProcFn(spell_dru_lunation::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }

    ObjectGuid _lastCastId;
};

// 155580 - Lunar Inspiration
class spell_dru_lunar_inspiration : public AuraScript
{
    bool Validate(SpellInfo const* /*spell*/) override
    {
        return ValidateSpellInfo({ SPELL_DRUID_LUNAR_INSPIRATION_OVERRIDE });
    }

    void AfterApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        GetTarget()->CastSpell(GetTarget(), SPELL_DRUID_LUNAR_INSPIRATION_OVERRIDE, true);
    }

    void AfterRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        GetTarget()->RemoveAurasDueToSpell(SPELL_DRUID_LUNAR_INSPIRATION_OVERRIDE);
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_dru_lunar_inspiration::AfterApply, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
        AfterEffectRemove += AuraEffectRemoveFn(spell_dru_lunar_inspiration::AfterRemove, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 1253600 - Lunar Wrath
class spell_dru_lunar_wrath : public AuraScript
{
    static bool CheckProc(AuraScript const&, ProcEventInfo const& procEvent)
    {
        if (procEvent.GetProcSpell()->GetPowerTypeCostAmount(POWER_RAGE) <= 0)
            return false;

        Unit* caster = procEvent.GetActor();
        Unit* result = nullptr;
        Trinity::UnitAuraCheck check(true, SPELL_DRUID_RED_MOON, caster->GetGUID());
        Trinity::UnitSearcher searcher(caster, result, check);
        Cell::VisitAllObjects(caster, searcher, 40.0f);

        return result != nullptr;
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_dru_lunar_wrath::CheckProc);
    }
};

// 392315 - Luxuriant Soil
class spell_dru_luxuriant_soil : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DRUID_REJUVENATION });
    }

    static bool CheckProc(AuraScript const&, AuraEffect const* aurEff, ProcEventInfo const& /*eventInfo*/)
    {
        return roll_chance(aurEff->GetAmount());
    }

    void HandleProc(AuraEffect const* /*aurEff*/, ProcEventInfo const& eventInfo) const
    {
        Unit* rejuvCaster = GetTarget();

        // let's use the ProcSpell's max. range.
        SpellRange spellRange = eventInfo.GetSpellInfo()->GetMinMaxRange();

        std::vector<Unit*> targetList;
        Trinity::WorldObjectSpellAreaTargetCheck check(spellRange, rejuvCaster, rejuvCaster, rejuvCaster, eventInfo.GetSpellInfo(), TARGET_CHECK_ALLY, nullptr, TARGET_OBJECT_TYPE_UNIT);
        Trinity::UnitListSearcher searcher(rejuvCaster, targetList, check);
        Cell::VisitAllObjects(rejuvCaster, searcher, spellRange.Max);

        if (targetList.empty())
            return;

        rejuvCaster->CastSpell(Trinity::Containers::SelectRandomContainerElement(targetList), SPELL_DRUID_REJUVENATION, TRIGGERED_IGNORE_GCD | TRIGGERED_IGNORE_POWER_COST | TRIGGERED_IGNORE_CAST_IN_PROGRESS);
    }

    void Register() override
    {
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_dru_luxuriant_soil::CheckProc, EFFECT_0, SPELL_AURA_DUMMY);
        OnEffectProc += AuraEffectProcFn(spell_dru_luxuriant_soil::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 22570 - Maim
class spell_dru_maim : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DRUID_MAIM_STUN });
    }

    void CalculateDamage(SpellEffectInfo const& /*spellEffectInfo*/, Unit* /*victim*/, int32& /*damage*/, int32& /*flatMod*/, float& pctMod)
    {
        int32 comboPoints = GetSpell()->GetPowerTypeCostAmount(POWER_COMBO_POINTS).value_or(0);

        pctMod *= comboPoints;
    }

    void HandleEffectHit(SpellEffIndex /*effIndex*/)
    {
        int32 comboPoints = GetSpell()->GetPowerTypeCostAmount(POWER_COMBO_POINTS).value_or(0);

        GetCaster()->CastSpell(GetHitUnit(), SPELL_DRUID_MAIM_STUN, CastSpellExtraArgsInit{
            .TriggeringSpell = GetSpell(),
            .SpellValueOverrides = { { SPELLVALUE_DURATION, comboPoints * IN_MILLISECONDS } }
        });
    }

    void Register() override
    {
        CalcDamage += SpellCalcDamageFn(spell_dru_maim::CalculateDamage);
        OnEffectHitTarget += SpellEffectFn(spell_dru_maim::HandleEffectHit, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 33917 - Mangle
class spell_dru_mangle : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ SPELL_DRUID_MANGLE_TALENT })
            && ValidateSpellEffect({ { spellInfo->Id, EFFECT_2 } });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_DRUID_MANGLE_TALENT);
    }

    void CalculateDamage(SpellEffectInfo const& /*spellEffectInfo*/, Unit* victim, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
    {
        if (victim->HasAuraState(AURA_STATE_BLEED))
            AddPct(pctMod, GetEffectInfo(EFFECT_2).CalcValue(GetCaster()));
    }

    void Register() override
    {
        CalcDamage += SpellCalcDamageFn(spell_dru_mangle::CalculateDamage);
    }
};

// 77495 - Mastery: Harmony
class spell_dru_mastery_harmony : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_DRUID_HARMONIOUS_BLOOMING, EFFECT_0 } });
    }

    void CalcHealingDone(AuraEffect const* aurEff, Unit* victim, SpellInfo const* /*spellInfo*/, SpellEffectInfo const& spellEffectInfo, int32& /*healing*/, int32& /*flatMod*/, float& pctMod) const
    {
        if (spellEffectInfo.IsAura(SPELL_AURA_SCHOOL_ABSORB))
            return;

        Unit const* druid = GetUnitOwner();
        int32 lifebloomCount = 1;
        if (AuraEffect const* harmoniousBlooming = druid->GetAuraEffect(SPELL_DRUID_HARMONIOUS_BLOOMING, EFFECT_0))
            lifebloomCount += harmoniousBlooming->GetAmountAsInt();

        int32 healOverTimeCount = 0;
        for (auto const& [_, aurApp] : victim->GetAppliedAuras())
        {
            Aura const* aura = aurApp->GetBase();
            if (aura->GetCasterGUID() != druid->GetGUID()
                || aura->GetSpellInfo()->SpellFamilyName != SPELLFAMILY_DRUID
                || !aura->HasEffectType(SPELL_AURA_PERIODIC_HEAL))
                continue;

            healOverTimeCount += aura->GetSpellInfo()->IsAffected(SPELLFAMILY_DRUID, LifebloomClassMask) ? lifebloomCount : 1;
        }

        AddPct(pctMod, aurEff->GetAmount() * MasteryMultiplierByHealOverTimeCount[std::min<std::size_t>(healOverTimeCount, MasteryMultiplierByHealOverTimeCount.size() - 1)]);
    }

    void Register() override
    {
        DoEffectCalcHealingDone += AuraEffectCalcHealingDoneFn(spell_dru_mastery_harmony::CalcHealingDone, EFFECT_0, SPELL_AURA_DUMMY);
    }

    static constexpr std::array<float, 6> MasteryMultiplierByHealOverTimeCount = { 0.0f, 1.0f, 1.7f, 2.3f, 2.8f, 3.2f };
    static constexpr flag128 LifebloomClassMask = { 0x0, 0x1000, 0x0, 0x0 };
};

// 385787 - Matted Fur (Absorb)
class spell_dru_matted_fur_absorb : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_DRUID_MATTED_FUR, EFFECT_0 } });
    }

    static void CalculateAmount(AuraScript const&, AuraEffect const* /*aurEff*/, Unit const* victim, int32& baseAbsorb, int32& /*flatMod*/, float& /*pctMod*/)
    {
        if (AuraEffect const* passiveEffect = victim->GetAuraEffect(SPELL_DRUID_MATTED_FUR, EFFECT_0))
            baseAbsorb = static_cast<int32>(victim->GetTotalAttackPowerValue(BASE_ATTACK) * 0.0125 * passiveEffect->GetAmount());
    }

    void Register() override
    {
        DoEffectCalcDamageAndHealing += AuraEffectCalcAbsorbFn(spell_dru_matted_fur_absorb::CalculateAmount, EFFECT_0);
    }
};

//  8921 - Moonfire
class spell_dru_moonfire : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DRUID_MOONFIRE_DAMAGE });
    }

    void HandleBeforeCast()
    {
        _galacticGuardian = !GetSpell()->IsTriggered() && GetCaster()->HasAura(SPELL_DRUID_GALACTIC_GUARDIAN_AURA);
    }

    void HandleOnHit(SpellEffIndex /*effIndex*/)
    {
        GetCaster()->CastSpell(GetHitUnit(), SPELL_DRUID_MOONFIRE_DAMAGE, true);
    }

    void HandleAfterCast() const
    {
        if (_galacticGuardian)
            GetCaster()->RemoveAurasDueToSpell(SPELL_DRUID_GALACTIC_GUARDIAN_AURA);
    }

    void Register() override
    {
        BeforeCast += SpellCastFn(spell_dru_moonfire::HandleBeforeCast);
        OnEffectHitTarget += SpellEffectFn(spell_dru_moonfire::HandleOnHit, EFFECT_0, SPELL_EFFECT_DUMMY);
        AfterCast += SpellCastFn(spell_dru_moonfire::HandleAfterCast);
    }

    bool _galacticGuardian = false;
};

// 164812 - Moonfire: each tick of a Guardian Druid 137010 deals 1.3 times what the client data gives (its hit, and the ticks of Balance and
// Restoration Druids, follow the data)
class spell_dru_moonfire_guardian_tick : public AuraScript
{
    static constexpr float TickMultiplier = 1.3f;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DRUID_GUARDIAN_PASSIVE });
    }

    void CalculateDamage(AuraEffect const* /*aurEff*/, Unit* /*victim*/, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
    {
        Unit const* caster = GetCaster();
        if (caster && caster->HasAura(SPELL_DRUID_GUARDIAN_PASSIVE))
            pctMod *= TickMultiplier;
    }

    void Register() override
    {
        DoEffectCalcDamageAndHealing += AuraEffectCalcDamageFn(spell_dru_moonfire_guardian_tick::CalculateDamage, EFFECT_1, SPELL_AURA_PERIODIC_DAMAGE);
    }
};

// 400278 - Moonless Night
class spell_dru_moonless_night : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DRUID_MOONFIRE_DAMAGE, SPELL_DRUID_MOONLESS_NIGHT_DAMAGE });
    }

    bool CheckProc(ProcEventInfo& eventInfo)
    {
        return !eventInfo.GetSpellInfo()->HasAttribute(SPELL_ATTR5_TREAT_AS_AREA_EFFECT) && eventInfo.GetActionTarget()->HasAura(SPELL_DRUID_MOONFIRE_DAMAGE);
    }

    void HandleEffectProc(AuraEffect const* aurEff, ProcEventInfo& eventInfo)
    {
        Unit* caster = eventInfo.GetActor();
        Unit* target = eventInfo.GetActionTarget();
        SpellEffectValue damage = CalculatePct(eventInfo.GetDamageInfo()->GetDamage(), aurEff->GetAmount());

        caster->CastSpell(target, SPELL_DRUID_MOONLESS_NIGHT_DAMAGE, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .SpellValueOverrides = { { SPELLVALUE_BASE_POINT0, damage } }
        });
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_dru_moonless_night::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_dru_moonless_night::HandleEffectProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 450347 - Nature's Grace
class spell_dru_natures_grace : public AuraScript
{
public:
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ spellInfo->Id, SPELL_DRUID_DREAMSTATE });
    }

    // Dreamstate starts with its full stack (its tooltip's $u: the next that many Starfires or Wraths).
    static void Trigger(Unit* caster)
    {
        SpellInfo const* dreamstate = sSpellMgr->AssertSpellInfo(SPELL_DRUID_DREAMSTATE, caster->GetMap()->GetDifficultyID());
        caster->CastSpell(caster, SPELL_DRUID_DREAMSTATE, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .SpellValueOverrides = { { SPELLVALUE_AURA_STACK, int32(std::max<uint32>(dreamstate->StackAmount, 1)) } }
        });
    }

    void OnOwnerInCombat(bool isNowInCombat) const
    {
        if (isNowInCombat)
            Trigger(GetTarget());
    }

    void Register() override
    {
        OnEnterLeaveCombat += AuraEnterLeaveCombatFn(spell_dru_natures_grace::OnOwnerInCombat);
    }
};

// 48517 Eclipse (Solar) + 48518 Eclipse (Lunar)
class spell_dru_natures_grace_eclipse : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DRUID_DREAMSTATE, SPELL_DRUID_NATURES_GRACE_TALENT });
    }

    void HandleRemoved(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/) const
    {
        if (GetTarget()->HasAura(SPELL_DRUID_NATURES_GRACE_TALENT))
            spell_dru_natures_grace::Trigger(GetTarget());
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_dru_natures_grace_eclipse::HandleRemoved, EFFECT_0, SPELL_AURA_ADD_PCT_MODIFIER, AURA_EFFECT_HANDLE_REAL);
    }
};

// 274283 - Full Moon
// 274282 - Half Moon
// 274281 - New Moon
class spell_dru_new_moon : public SpellScript
{
public:
    explicit spell_dru_new_moon(Optional<uint32> newOverrideSpell, Optional<uint32> removeOverrideSpell)
        : _newOverrideSpell(newOverrideSpell), _removeOverrideSpell(removeOverrideSpell) { }

private:
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return (!_newOverrideSpell || ValidateSpellInfo({ *_newOverrideSpell }))
            && (!_removeOverrideSpell || ValidateSpellInfo({ *_removeOverrideSpell }));
    }

    // A Full Moon that Orbit Breaker calls down carries its effectiveness percent and leaves the moon cycle alone.
    int32 const* OrbitBreakerEffectiveness() const
    {
        return std::any_cast<int32>(&GetSpell()->m_customArg);
    }

    void CalcEffectiveness(SpellEffectInfo const& /*effectInfo*/, Unit* /*victim*/, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
    {
        if (int32 const* effectiveness = OrbitBreakerEffectiveness())
            pctMod *= float(*effectiveness) / 100.0f;
    }

    void OverrideMoon() const
    {
        if (OrbitBreakerEffectiveness())
            return;

        Unit* caster = GetCaster();
        if (_newOverrideSpell)
            caster->CastSpell(caster, *_newOverrideSpell, CastSpellExtraArgs()
                .SetTriggerFlags(TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR)
                .SetTriggeringSpell(GetSpell()));

        if (_removeOverrideSpell)
            caster->RemoveAurasDueToSpell(*_removeOverrideSpell);
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_dru_new_moon::OverrideMoon);
        CalcDamage += SpellCalcDamageFn(spell_dru_new_moon::CalcEffectiveness);
    }

    Optional<uint32> _newOverrideSpell;
    Optional<uint32> _removeOverrideSpell;
};

// 16864 - Omen of Clarity
// an auto attack grants Clearcasting 135700 at 7 procs per minute of its weapon speed (SimulationCraft), which Moment of
// Clarity 236068 raises by its effect 1 percent
class spell_dru_omen_of_clarity : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DRUID_BALANCE_T10_BONUS, SPELL_DRUID_BALANCE_T10_BONUS_PROC })
            && ValidateSpellEffect({ { SPELL_DRUID_MOMENT_OF_CLARITY, EFFECT_1 } });
    }

    bool CheckProc(ProcEventInfo& /*eventInfo*/) const
    {
        Unit* target = GetTarget();
        float procsPerMinute = 7.0f;
        if (AuraEffect const* momentOfClarity = target->GetAuraEffect(SPELL_DRUID_MOMENT_OF_CLARITY, EFFECT_1))
            AddPct(procsPerMinute, momentOfClarity->GetAmount());
        return roll_chance(float(target->GetBaseAttackTime(BASE_ATTACK)) * procsPerMinute / 600.0f);
    }

    void HandleProc(AuraEffect* /*aurEff*/, ProcEventInfo& /*eventInfo*/)
    {
        Unit* target = GetTarget();
        if (target->HasAura(SPELL_DRUID_BALANCE_T10_BONUS))
            target->CastSpell(nullptr, SPELL_DRUID_BALANCE_T10_BONUS_PROC, true);
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_dru_omen_of_clarity::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_dru_omen_of_clarity::HandleProc, EFFECT_0, SPELL_AURA_PROC_TRIGGER_SPELL);
    }
};

// 113043 - Omen of Clarity
class spell_dru_omen_of_clarity_restoration : public AuraScript
{
    bool CheckProc(AuraEffect const* aurEff, ProcEventInfo const& /*eventInfo*/) const
    {
        return roll_chance(aurEff->GetAmount());
    }

    void Register() override
    {
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_dru_omen_of_clarity_restoration::CheckProc, EFFECT_0, SPELL_AURA_PROC_TRIGGER_SPELL);
    }
};

// 383410 - Celestial Alignment
// 390414 - Incarnation: Chosen of Elune
class spell_dru_orbital_strike : public SpellScript
{
public:
    struct Data
    {
        Position Dest;
    };

private:
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DRUID_ORBITAL_STRIKE_AREATRIGGER, SPELL_DRUID_ORBITAL_STRIKE_DAMAGE });
    }

    void HandleDamage(SpellEffIndex /*effIndex*/) const
    {
        GetCaster()->CastSpell(GetCaster(), SPELL_DRUID_ORBITAL_STRIKE_AREATRIGGER, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell(),
            .CustomArg = Data{ .Dest = static_cast<Position>(*GetHitDest()) }
        });
    }

    void Register() override
    {
        OnEffectHit += SpellEffectFn(spell_dru_orbital_strike::HandleDamage, EFFECT_FIRST_FOUND, SPELL_EFFECT_DUMMY);
    }
};

// 390381 - Celestial Alignment
struct at_dru_orbital_strike : AreaTriggerAI
{
    using AreaTriggerAI::AreaTriggerAI;

    void OnCreate(Spell const* creatingSpell) override
    {
        if (!creatingSpell)
            return;

        spell_dru_orbital_strike::Data const* data = std::any_cast<spell_dru_orbital_strike::Data>(&creatingSpell->m_customArg);
        if (!data)
            return;

        std::array<G3D::Vector3, 2> path =
        {
            PositionToVector3(*at),
            PositionToVector3(data->Dest)
        };
        at->InitSplines(path);

        _scheduler.Schedule(0ms, [this](TaskContext& context)
        {
            if (Unit* caster = at->GetCaster())
                caster->CastSpell(at->GetPosition(), SPELL_DRUID_ORBITAL_STRIKE_DAMAGE, CastSpellExtraArgsInit{
                    .TriggerFlags = TRIGGERED_IGNORE_GCD | TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR
                });

            context.Repeat(133ms); // areatrigger travels with speed 45, cast spell every 6 yards
        });
    }

    void OnDestinationReached() override
    {
        at->Remove();
    }

    void OnUpdate(uint32 diff) override
    {
        _scheduler.Update(diff);
    }

private:
    TaskScheduler _scheduler;
};

// 361237 - Orbital Strike
class spell_dru_orbital_strike_damage : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DRUID_STELLAR_FLARE });
    }

    void HandleStellarFlare(SpellEffIndex /*effIndex*/) const
    {
        GetCaster()->CastSpell(GetHitUnit(), SPELL_DRUID_STELLAR_FLARE, CastSpellExtraArgs()
            .SetTriggeringSpell(GetSpell())
            .SetTriggerFlags(TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR | TRIGGERED_IGNORE_CAST_TIME | TRIGGERED_IGNORE_GCD));
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_dru_orbital_strike_damage::HandleStellarFlare, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 392303 - Power of the Archdruid
class spell_dru_power_of_the_archdruid : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_DRUID_POWER_OF_THE_ARCHDRUID, EFFECT_0 } });
    }

    static bool CheckProc(AuraScript const&, AuraEffect const* /*aurEff*/, ProcEventInfo const& eventInfo)
    {
        return eventInfo.GetActor()->HasAuraEffect(SPELL_DRUID_POWER_OF_THE_ARCHDRUID, EFFECT_0);
    }

    static void HandleProc(AuraScript const&, AuraEffect const* aurEff, ProcEventInfo const& eventInfo)
    {
        Unit* druid = eventInfo.GetActor();
        Unit const* procTarget = eventInfo.GetActionTarget();

        // range is EFFECT_0's BasePoints.
        float spellRange = aurEff->GetAmount();

        std::vector<Unit*> targetList;
        Trinity::WorldObjectSpellAreaTargetCheck checker({ .Max = spellRange }, procTarget, druid, druid, eventInfo.GetSpellInfo(), TARGET_CHECK_ALLY, nullptr, TARGET_OBJECT_TYPE_UNIT);
        Trinity::UnitListSearcher searcher(procTarget, targetList, checker);
        Cell::VisitAllObjects(procTarget, searcher, spellRange);
        std::erase(targetList, procTarget);

        if (targetList.empty())
            return;

        AuraEffect const* powerOfTheArchdruidEffect = druid->GetAuraEffect(SPELL_DRUID_POWER_OF_THE_ARCHDRUID, EFFECT_0);

        // max. targets is SPELL_DRUID_POWER_OF_THE_ARCHDRUID's EFFECT_0 BasePoints.
        int32 maxTargets = powerOfTheArchdruidEffect->GetAmountAsInt();

        Trinity::Containers::RandomResize(targetList, maxTargets);

        for (Unit* chosenTarget : targetList)
            druid->CastSpell(chosenTarget, eventInfo.GetProcSpell()->GetSpellInfo()->Id, aurEff);
    }

    void Register() override
    {
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_dru_power_of_the_archdruid::CheckProc, EFFECT_0, SPELL_AURA_DUMMY);
        OnEffectProc += AuraEffectProcFn(spell_dru_power_of_the_archdruid::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 5215 - Prowl
class spell_dru_prowl : public spell_dru_base_transformer
{
protected:
    bool ToCatForm() const override { return true; }
};

// 5221 - Shred, 1822 - Rake, 106839 - Skull Bash, 33917 - Mangle
// Fluid Form 449193: "can be used in any form and shift you into Cat Form, if necessary" (Mangle: Bear Form). The talent's aura lets
// the core accept the cast in every form; this changes the form where the spell itself needs another one: Skull Bash 106839 is a
// spell of Bear Form and of Cat Form and leaves either as it is.
class spell_dru_fluid_form : public spell_dru_base_transformer
{
    static constexpr uint32 FluidForm = 449193;

    bool Load() override
    {
        return GetCaster()->HasAura(FluidForm);
    }

    void ChangeForm()
    {
        if (!FluidFormRules::AllowsForm(GetSpellInfo()->Stances, GetCaster()->GetShapeshiftForm()))
            HandleOnCast();
    }

    void Register() override
    {
        BeforeCast += SpellCastFn(spell_dru_fluid_form::ChangeForm);
    }

protected:
    bool ToCatForm() const override { return m_scriptSpellId != SPELL_DRUID_MANGLE; }
};

// 102547 - Prowl (Incarnation: Avatar of Ashamane 252071 turns Prowl 5215 into it)
// 252071 allows the use of Prowl once while in combat: the Prowl spends it.
class spell_dru_incarnation_prowl : public SpellScript
{
    static constexpr uint32 IncarnationProwl = 252071;

    void HandleAfterCast() const
    {
        Unit* caster = GetCaster();
        if (caster->IsInCombat() && caster->HasAura(IncarnationProwl))
        {
            caster->RemoveAurasDueToSpell(IncarnationProwl);
            TC_LOG_DEBUG("spells.druid", "Incarnation: Avatar of Ashamane 252071: {} spent its in-combat Prowl", caster->GetName());
        }
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_dru_incarnation_prowl::HandleAfterCast);
    }
};

// 80313 - Pulverize
class spell_dru_pulverize : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ SPELL_DRUID_THRASH_BEAR_BLEED })
            && ValidateSpellEffect({ { spellInfo->Id, EFFECT_2 } });
    }

    void HandleEffectHit(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        Aura* bleedAura = target->GetAura(SPELL_DRUID_THRASH_BEAR_BLEED, caster->GetGUID());
        if (!bleedAura)
            return;

        int32 stacksToRemove = GetEffectInfo(EFFECT_2).CalcValueAsInt(caster);

        bleedAura->ModStackAmount(-stacksToRemove);
        target->RemoveAurasDueToSpell(SPELL_DRUID_THRASH_PULVERIZE_TRIGGER);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_dru_pulverize::HandleEffectHit, EFFECT_1, SPELL_EFFECT_APPLY_AURA);
    }
};

// 80313 - Pulverize (Trigger)
// Triggered by 77758 - Thrash (Bear Form)
class spell_dru_pulverize_thrash : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo
        ({
            SPELL_DRUID_THRASH_BEAR_BLEED,
            SPELL_DRUID_PULVERIZE,
            SPELL_DRUID_THRASH_PULVERIZE_TRIGGER
        })
        && ValidateSpellEffect({ { SPELL_DRUID_PULVERIZE, EFFECT_2 } });
    }

    bool Load() override
    {
        return GetCaster()->HasSpell(SPELL_DRUID_PULVERIZE);
    }

    void HandleAfterHit()
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();

        Aura* bleedAura = target->GetAura(SPELL_DRUID_THRASH_BEAR_BLEED, caster->GetGUID());
        if (!bleedAura)
            return;

        int32 thresholdStacks = sSpellMgr->AssertSpellInfo(SPELL_DRUID_PULVERIZE, GetCastDifficulty())->GetEffect(EFFECT_2).CalcValueAsInt(caster);
        if (bleedAura->GetStackAmount() >= thresholdStacks)
            caster->CastSpell(target, SPELL_DRUID_THRASH_PULVERIZE_TRIGGER, CastSpellExtraArgs().SetTriggeringSpell(GetSpell()));
    }

    void Register() override
    {
        AfterHit += SpellHitFn(spell_dru_pulverize_thrash::HandleAfterHit);
    }
};

// 158790 - Thrash
class spell_dru_pulverize_trigger_periodic : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DRUID_THRASH_BEAR_BLEED });
    }

    void OnTick(AuraEffect const* /*aurEff*/)
    {
        Unit* caster = GetCaster();
        if (!caster)
        {
            Remove();
            return;
        }

        // in case bleed aura is removed due to e.g. dwarf racial
        if (!GetTarget()->GetAura(SPELL_DRUID_THRASH_BEAR_BLEED, caster->GetGUID()))
            Remove();

        // threshold stacks don't have to be checked here, duration of the trigger is less than Thrash uptime
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_dru_pulverize_trigger_periodic::OnTick, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 1822 - Rake
class spell_dru_rake : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ SPELL_DRUID_RAKE_STUN })
            && ValidateSpellEffect({ { spellInfo->Id, EFFECT_3 } });
    }

    bool Load() override
    {
        _wasStealth = GetCaster()->HasStealthAura();
        // the bleed the cast triggers takes the bonus too (spell_dru_rake_bleed)
        if (_wasStealth)
            GetSpell()->m_customArg = RakeStealthBonus{ float(GetEffectInfo(EFFECT_3).CalcValue(GetCaster())) };
        return true;
    }

    void CalculateDamage(SpellEffectInfo const& /*spellEffectInfo*/, Unit* /*victim*/, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
    {
        if (_wasStealth)
            AddPct(pctMod, GetEffectInfo(EFFECT_3).CalcValue(GetCaster()));
    }

    void HandleEffectHit(SpellEffIndex /*effIndex*/)
    {
        if (_wasStealth && GetHitUnit() == GetExplTargetUnit())
            GetCaster()->CastSpell(GetHitUnit(), SPELL_DRUID_RAKE_STUN, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
                .TriggeringSpell = GetSpell()
            });
    }

    void Register() override
    {
        CalcDamage += SpellCalcDamageFn(spell_dru_rake::CalculateDamage);
        OnEffectHitTarget += SpellEffectFn(spell_dru_rake::HandleEffectHit, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }

private:
    bool _wasStealth = false;
};

// 1079 - Rip
class spell_dru_rip : public AuraScript
{
    bool Load() override
    {
        Unit* caster = GetCaster();
        return caster && caster->GetTypeId() == TYPEID_PLAYER;
    }

    void CalculateAmount(AuraEffect const* /*aurEff*/, SpellEffectValue& amount, bool& canBeRecalculated)
    {
        canBeRecalculated = false;

        if (Unit* caster = GetCaster())
        {
            // The tick is effect 0's attack power share alone: combo points lengthen Rip, they do not raise its tick.
            int32 cp = caster->GetPower(POWER_COMBO_POINTS);

            // Idol of Feral Shadows. Can't be handled as SpellMod due its dependency from CPs
            if (AuraEffect const* auraEffIdolOfFeralShadows = caster->GetAuraEffect(SPELL_DRUID_IDOL_OF_FERAL_SHADOWS, EFFECT_0))
                amount += cp * auraEffIdolOfFeralShadows->GetAmount();
            // Idol of Worship. Can't be handled as SpellMod due its dependency from CPs
            else if (AuraEffect const* auraEffIdolOfWorship = caster->GetAuraEffect(SPELL_DRUID_IDOL_OF_WORSHIP, EFFECT_0))
                amount += cp * auraEffIdolOfWorship->GetAmount();
        }
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_dru_rip::CalculateAmount, EFFECT_0, SPELL_AURA_PERIODIC_DAMAGE);
    }
};

// 52610 - Savage Roar
class spell_dru_savage_roar : public SpellScript
{
    SpellCastResult CheckCast()
    {
        Unit* caster = GetCaster();
        if (caster->GetShapeshiftForm() != FORM_CAT_FORM)
            return SPELL_FAILED_ONLY_SHAPESHIFT;

        return SPELL_CAST_OK;
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_dru_savage_roar::CheckCast);
    }
};

class spell_dru_savage_roar_aura : public AuraScript
{
    bool Validate(SpellInfo const* /*spell*/) override
    {
        return ValidateSpellInfo({ SPELL_DRUID_SAVAGE_ROAR });
    }

    void AfterApply(AuraEffect const* aurEff, AuraEffectHandleModes /*mode*/)
    {
        Unit* target = GetTarget();
        target->CastSpell(target, SPELL_DRUID_SAVAGE_ROAR, CastSpellExtraArgs(aurEff)
            .SetOriginalCaster(GetCasterGUID()));
    }

    void AfterRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        GetTarget()->RemoveAurasDueToSpell(SPELL_DRUID_SAVAGE_ROAR);
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_dru_savage_roar_aura::AfterApply, EFFECT_1, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
        AfterEffectRemove += AuraEffectRemoveFn(spell_dru_savage_roar_aura::AfterRemove, EFFECT_1, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 202342 - Shooting Stars
class spell_dru_shooting_stars : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DRUID_SHOOTING_STARS_DAMAGE, SPELL_DRUID_CRASHING_STAR_DAMAGE, SPELL_DRUID_ORBIT_BREAKER_STACKS, SPELL_DRUID_FULL_MOON })
            && ValidateSpellEffect({ { SPELL_DRUID_MOONFIRE_DAMAGE, EFFECT_1 }, { SPELL_DRUID_SUNFIRE_DAMAGE, EFFECT_1 }, { SPELL_DRUID_CRASHING_STAR_TALENT, EFFECT_0 }, { SPELL_DRUID_ORBIT_BREAKER, EFFECT_1 } })
            && sSpellMgr->AssertSpellInfo(SPELL_DRUID_MOONFIRE_DAMAGE, DIFFICULTY_NONE)->GetEffect(EFFECT_1).IsAura(SPELL_AURA_PERIODIC_DAMAGE)
            && sSpellMgr->AssertSpellInfo(SPELL_DRUID_SUNFIRE_DAMAGE, DIFFICULTY_NONE)->GetEffect(EFFECT_1).IsAura(SPELL_AURA_PERIODIC_DAMAGE);
    }

    void OnTick(AuraEffect const* aurEff) const
    {
        Unit* caster = GetTarget();
        std::vector<Unit*> moonfires;
        std::vector<Unit*> sunfires;
        auto work = [&, druid = caster->GetGUID()](Unit* target)
        {
            if (target->HasAuraEffect(SPELL_DRUID_MOONFIRE_DAMAGE, EFFECT_1, druid))
                moonfires.push_back(target);

            if (target->HasAuraEffect(SPELL_DRUID_SUNFIRE_DAMAGE, EFFECT_1, druid))
                sunfires.push_back(target);
        };
        Trinity::UnitWorker worker(caster, work);
        Cell::VisitAllObjects(caster, worker, 100.0f);

        ProcessDoT(aurEff, caster, moonfires, SPELL_DRUID_MOONFIRE_DAMAGE);
        ProcessDoT(aurEff, caster, sunfires, SPELL_DRUID_SUNFIRE_DAMAGE);
    }

    static void ProcessDoT(AuraEffect const* aurEff, Unit* caster, std::vector<Unit*>& targets, uint32 dotSpellId)
    {
        if (targets.empty())
            return;

        float chance = float(aurEff->GetAmount()) * std::sqrt(float(targets.size()));
        // Stars fall at the rate the damage over time ticks: haste and Cosmic Rapidity shorten the DoT's period below
        // this aura's 2 s, and the chance rises by the same ratio.
        if (AuraEffect const* dot = targets.front()->GetAuraEffect(dotSpellId, EFFECT_1, caster->GetGUID()))
            if (dot->GetPeriod() > 0 && aurEff->GetPeriod() > 0)
                chance *= float(aurEff->GetPeriod()) / float(dot->GetPeriod());
        // Solstice 343648 needs no factor here: its effect 0 is a percent spell modifier on this aura's effect 0, and the
        // core recalculates the amount while it is up (17 -> 51 at 200%).
        float procs;
        if (roll_chance(std::modf(chance / 100.0f, &procs) * 100.0f))
            procs += 1.0f;

        if (procs <= 0.0f)
            return;

        // A chance above 100% per target (Solstice at high haste: several damage over time ticks per 2 s) drops more than
        // one star on a target in the same tick, as retail rolls each damage over time tick.
        Trinity::Containers::RandomShuffle(targets.begin(), targets.end());
        uint32 const stars = uint32(procs);
        for (uint32 i = 0; i < stars; ++i)
        {
            Unit* target = targets[i % targets.size()];
            uint32 spellId = SPELL_DRUID_SHOOTING_STARS_DAMAGE;
            AuraEffect const* crashingStarTalent = caster->GetAuraEffect(SPELL_DRUID_CRASHING_STAR_TALENT, EFFECT_0);
            if (crashingStarTalent && roll_chance(crashingStarTalent->GetAmount()))
                spellId = SPELL_DRUID_CRASHING_STAR_DAMAGE;

            caster->CastSpell(target, spellId, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR
            });
            AdvanceOrbitBreaker(caster, target);
        }
    }

    // Orbit Breaker 383197: every effect 0th Shooting Star calls down a Full Moon at effect 1 percent effectiveness upon
    // its target; 1303480 counts the stars that have fallen.
    static void AdvanceOrbitBreaker(Unit* caster, Unit* target)
    {
        AuraEffect const* talent = caster->GetAuraEffect(SPELL_DRUID_ORBIT_BREAKER, EFFECT_0);
        if (!talent || talent->GetAmount() <= 0)
            return;

        caster->CastSpell(caster, SPELL_DRUID_ORBIT_BREAKER_STACKS, TRIGGERED_FULL_MASK);
        Aura* counter = caster->GetAura(SPELL_DRUID_ORBIT_BREAKER_STACKS);
        if (!counter || int32(counter->GetStackAmount()) < talent->GetAmount())
            return;

        caster->RemoveAura(counter);
        if (!target->IsAlive())
            return;

        int32 effectiveness = int32(talent->GetSpellInfo()->GetEffect(EFFECT_1).CalcValue(caster));
        caster->CastSpell(target, SPELL_DRUID_FULL_MOON, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .CustomArg = effectiveness
        });
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_dru_shooting_stars::OnTick, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 106839 - Skull Bash
class spell_dru_skull_bash : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DRUID_SKULL_BASH_CHARGE, SPELL_DRUID_SKULL_BASH_INTERRUPT });
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        GetCaster()->CastSpell(GetHitUnit(), SPELL_DRUID_SKULL_BASH_CHARGE, true);
        GetCaster()->CastSpell(GetHitUnit(), SPELL_DRUID_SKULL_BASH_INTERRUPT, true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_dru_skull_bash::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 81269 - Efflorescence (Heal)
class spell_dru_spring_blossoms : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DRUID_SPRING_BLOSSOMS, SPELL_DRUID_SPRING_BLOSSOMS_HEAL });
    }

    void HandleOnHit(SpellEffIndex /*effIndex*/) const
    {
        if (GetCaster()->HasAura(SPELL_DRUID_SPRING_BLOSSOMS))
            GetCaster()->CastSpell(GetHitUnit(), SPELL_DRUID_SPRING_BLOSSOMS_HEAL, TRIGGERED_DONT_REPORT_CAST_ERROR);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_dru_spring_blossoms::HandleOnHit, EFFECT_0, SPELL_EFFECT_HEAL);
    }
};

// 106898 - Stampeding Roar
class spell_dru_stampeding_roar : public spell_dru_base_transformer
{
protected:
    bool ToCatForm() const override { return false; }
};

// 50286 - Starfall (Dummy): each wave strikes every enemy within its radius with Starfall 191037; with Meteorites 1240907
// a meteorite 1240913 also falls on up to the talent's effect 0 of them.
class spell_dru_starfall_dummy : public SpellScript
{
    static constexpr uint32 StarfallDamage = 191037;
    static constexpr uint32 MeteoritesTalent = 1240907;
    static constexpr uint32 Meteorite = 1240913;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ StarfallDamage, Meteorite });
    }

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        _meteoriteTargets.clear();
        AuraEffect const* meteorites = GetCaster()->GetAuraEffect(MeteoritesTalent, EFFECT_0);
        if (!meteorites || targets.empty())
            return;

        std::vector<WorldObject*> pick(targets.begin(), targets.end());
        Trinity::Containers::RandomShuffle(pick.begin(), pick.end());
        pick.resize(std::min<std::size_t>(pick.size(), std::size_t(std::max<int32>(0, meteorites->GetAmountAsInt()))));
        for (WorldObject* target : pick)
            _meteoriteTargets.push_back(target->GetGUID());
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        // Shapeshifting into an animal form or mounting cancels the effect
        if (caster->GetCreatureType() == CREATURE_TYPE_BEAST || caster->IsMounted())
        {
            if (SpellInfo const* spellInfo = GetTriggeringSpell())
                caster->RemoveAurasDueToSpell(spellInfo->Id);
            return;
        }

        // Any effect which causes you to lose control of your character will supress the starfall effect.
        if (caster->HasUnitState(UNIT_STATE_CONTROLLED))
            return;

        Unit* target = GetHitUnit();
        caster->CastSpell(target, StarfallDamage, true);
        if (std::find(_meteoriteTargets.begin(), _meteoriteTargets.end(), target->GetGUID()) != _meteoriteTargets.end())
            caster->CastSpell(target, Meteorite, true);
    }

    std::vector<ObjectGuid> _meteoriteTargets;

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_dru_starfall_dummy::FilterTargets, EFFECT_0, TARGET_UNIT_DEST_AREA_ENEMY);
        OnEffectHitTarget += SpellEffectFn(spell_dru_starfall_dummy::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 202347 - Stellar Flare
class spell_dru_stellar_flare : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DRUID_STAR_BURST });
    }

    void HandleDispel(DispelInfo* dispelInfo)
    {
        if (Unit* caster = GetCaster())
            caster->CastSpell(dispelInfo->GetDispeller(), SPELL_DRUID_STAR_BURST, true);
    }

    void Register() override
    {
        AfterDispel += AuraDispelFn(spell_dru_stellar_flare::HandleDispel);
    }
};

// 340694 - Sudden Ambush
// 384667 - Sudden Ambush
class spell_dru_sudden_ambush : public AuraScript
{
    bool CheckProc(AuraEffect const* aurEff, ProcEventInfo& procInfo)
    {
        Spell const* procSpell = procInfo.GetProcSpell();
        if (!procSpell)
            return false;

        Optional<int32> comboPoints = procSpell->GetPowerTypeCostAmount(POWER_COMBO_POINTS);
        if (!comboPoints)
            return false;

        return roll_chance(*comboPoints * aurEff->GetAmount());
    }

    void Register() override
    {
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_dru_sudden_ambush::CheckProc, EFFECT_0, SPELL_AURA_PROC_TRIGGER_SPELL);
    }
};

//  93402 - Sunfire
class spell_dru_sunfire : public SpellScript
{
    void HandleOnHit(SpellEffIndex /*effIndex*/)
    {
        GetCaster()->CastSpell(GetHitUnit(), SPELL_DRUID_SUNFIRE_DAMAGE, true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_dru_sunfire::HandleOnHit, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 61336 - Survival Instincts
class spell_dru_survival_instincts : public AuraScript
{
    bool Validate(SpellInfo const* /*spell*/) override
    {
        return ValidateSpellInfo({ SPELL_DRUID_SURVIVAL_INSTINCTS });
    }

    void AfterApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        GetTarget()->CastSpell(GetTarget(), SPELL_DRUID_SURVIVAL_INSTINCTS, true);
    }

    void AfterRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        GetTarget()->RemoveAurasDueToSpell(SPELL_DRUID_SURVIVAL_INSTINCTS);
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_dru_survival_instincts::AfterApply, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
        AfterEffectRemove += AuraEffectRemoveFn(spell_dru_survival_instincts::AfterRemove, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 40121 - Swift Flight Form (Passive)
class spell_dru_swift_flight_passive : public AuraScript
{
    bool Load() override
    {
        return GetCaster()->GetTypeId() == TYPEID_PLAYER;
    }

    void CalculateAmount(AuraEffect const* /*aurEff*/, SpellEffectValue& amount, bool& /*canBeRecalculated*/)
    {
        if (Player* caster = GetCaster()->ToPlayer())
            if (caster->GetSkillValue(SKILL_RIDING) >= 375)
                amount = 310;
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_dru_swift_flight_passive::CalculateAmount, EFFECT_1, SPELL_AURA_MOD_INCREASE_FLIGHT_SPEED);
    }
};

// 28744 - Regrowth
class spell_dru_t3_6p_bonus : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DRUID_BLESSING_OF_THE_CLAW });
    }

    void HandleProc(AuraEffect* aurEff, ProcEventInfo& eventInfo)
    {
        PreventDefaultAction();
        eventInfo.GetActor()->CastSpell(eventInfo.GetActionTarget(), SPELL_DRUID_BLESSING_OF_THE_CLAW, aurEff);
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_dru_t3_6p_bonus::HandleProc, EFFECT_0, SPELL_AURA_OVERRIDE_CLASS_SCRIPTS);
    }
};

// 28719 - Healing Touch
class spell_dru_t3_8p_bonus : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DRUID_EXHILARATE });
    }

    void HandleProc(AuraEffect* aurEff, ProcEventInfo& eventInfo)
    {
        PreventDefaultAction();
        Spell const* spell = eventInfo.GetProcSpell();
        if (!spell)
            return;

        Unit* caster = eventInfo.GetActor();
        Optional<int32> manaCost = spell->GetPowerTypeCostAmount(POWER_MANA);
        if (!manaCost)
            return;

        SpellEffectValue amount = CalculatePct(*manaCost, aurEff->GetAmount());
        CastSpellExtraArgs args(aurEff);
        args.AddSpellBP0(amount);
        caster->CastSpell(nullptr, SPELL_DRUID_EXHILARATE, args);
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_dru_t3_8p_bonus::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 37288 - Mana Restore
// 37295 - Mana Restore
class spell_dru_t4_2p_bonus : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DRUID_INFUSION });
    }

    void HandleProc(AuraEffect* aurEff, ProcEventInfo& eventInfo)
    {
        PreventDefaultAction();
        eventInfo.GetActor()->CastSpell(nullptr, SPELL_DRUID_INFUSION, aurEff);
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_dru_t4_2p_bonus::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 70723 - Item - Druid T10 Balance 4P Bonus
class spell_dru_t10_balance_4p_bonus : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_DRUID_LANGUISH, EFFECT_0 } })
            && sSpellMgr->AssertSpellInfo(SPELL_DRUID_LANGUISH, DIFFICULTY_NONE)->GetEffect(EFFECT_0).GetPeriodicTickCount() > 0;
    }

    void HandleProc(AuraEffect* aurEff, ProcEventInfo& eventInfo)
    {
        PreventDefaultAction();

        DamageInfo* damageInfo = eventInfo.GetDamageInfo();
        if (!damageInfo || !damageInfo->GetDamage())
            return;

        Unit* caster = eventInfo.GetActor();
        Unit* target = eventInfo.GetActionTarget();

        SpellEffectInfo const& spellEffect = sSpellMgr->AssertSpellInfo(SPELL_DRUID_LANGUISH, GetCastDifficulty())->GetEffect(EFFECT_0);
        SpellEffectValue amount = CalculatePct(static_cast<int32>(damageInfo->GetDamage()), aurEff->GetAmount());

        amount /= spellEffect.GetPeriodicTickCount();

        CastSpellExtraArgs args(aurEff);
        args.AddSpellMod(SPELLVALUE_BASE_POINT0, amount);
        caster->CastSpell(target, SPELL_DRUID_LANGUISH, args);
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_dru_t10_balance_4p_bonus::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 70691 - Item T10 Restoration 4P Bonus
class spell_dru_t10_restoration_4p_bonus : public SpellScript
{
    bool Load() override
    {
        return GetCaster()->GetTypeId() == TYPEID_PLAYER;
    }

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        if (!GetCaster()->ToPlayer()->GetGroup())
        {
            targets.clear();
            targets.push_back(GetCaster());
        }
        else
        {
            targets.remove(GetExplTargetUnit());
            std::list<Unit*> tempTargets;
            for (std::list<WorldObject*>::const_iterator itr = targets.begin(); itr != targets.end(); ++itr)
                if ((*itr)->GetTypeId() == TYPEID_PLAYER && GetCaster()->IsInRaidWith((*itr)->ToUnit()))
                    tempTargets.push_back((*itr)->ToUnit());

            if (tempTargets.empty())
            {
                targets.clear();
                FinishCast(SPELL_FAILED_DONT_REPORT);
                return;
            }

            Unit* target = Trinity::Containers::SelectRandomContainerElement(tempTargets);
            targets.clear();
            targets.push_back(target);
        }
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_dru_t10_restoration_4p_bonus::FilterTargets, EFFECT_0, TARGET_UNIT_DEST_AREA_ALLY);
    }
};

// 70664 - Druid T10 Restoration 4P Bonus (Rejuvenation)
class spell_dru_t10_restoration_4p_bonus_dummy : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DRUID_REJUVENATION_T10_PROC });
    }

    bool CheckProc(ProcEventInfo& eventInfo)
    {
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        if (!spellInfo || spellInfo->Id == SPELL_DRUID_REJUVENATION_T10_PROC)
            return false;

        HealInfo* healInfo = eventInfo.GetHealInfo();
        if (!healInfo || !healInfo->GetHeal())
            return false;

        Player* caster = eventInfo.GetActor()->ToPlayer();
        if (!caster)
            return false;

        return caster->GetGroup() || caster != eventInfo.GetActionTarget();
    }

    void HandleProc(AuraEffect* aurEff, ProcEventInfo& eventInfo)
    {
        PreventDefaultAction();

        CastSpellExtraArgs args(aurEff);
        args.AddSpellMod(SPELLVALUE_BASE_POINT0, eventInfo.GetHealInfo()->GetHeal());
        eventInfo.GetActor()->CastSpell(nullptr, SPELL_DRUID_REJUVENATION_T10_PROC, args);
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_dru_t10_restoration_4p_bonus_dummy::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_dru_t10_restoration_4p_bonus_dummy::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 400223 - Thorns of Iron (Damage)
class spell_dru_thorns_of_iron_damage : public SpellScript
{
    void HandleEffectHit(SpellEffIndex effIndex)
    {
        Unit* caster = GetCaster();

        int32 noTargets = GetUnitTargetCountForEffect(effIndex);
        SpellEffectValue pct = GetTriggeringSpell()->GetEffect(effIndex).CalcValue(caster);
        int32 damage = CalculatePct(caster->GetArmor(), pct) / noTargets;

        SetHitDamage(damage);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_dru_thorns_of_iron_damage::HandleEffectHit, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 77758 - Thrash (Bear Form)
// 106830 - Thrash (Cat Form)
class spell_dru_thrash : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo
        ({
            SPELL_DRUID_THRASH_BEAR_BLEED,
            SPELL_DRUID_THRASH_CAT_BLEED
        });
    }

    void HandleOnHitTarget(SpellEffIndex /*effIndex*/)
    {
        uint32 bleedSpell = (GetSpellInfo()->Id == SPELL_DRUID_THRASH_CAT) ? SPELL_DRUID_THRASH_CAT_BLEED : SPELL_DRUID_THRASH_BEAR_BLEED;

        GetCaster()->CastSpell(GetHitUnit(), bleedSpell, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell()
        });
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_dru_thrash::HandleOnHitTarget, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 1066 - Aquatic Form
// 33943 - Flight Form
// 40120 - Swift Flight Form
// 165961 - Stag Form
class spell_dru_travel_form : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DRUID_FORM_STAG, SPELL_DRUID_FORM_AQUATIC_PASSIVE, SPELL_DRUID_FORM_AQUATIC, SPELL_DRUID_FORM_FLIGHT, SPELL_DRUID_FORM_SWIFT_FLIGHT });
    }

    bool Load() override
    {
        return GetCaster()->GetTypeId() == TYPEID_PLAYER;
    }

    void OnRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        // If it stays 0, it removes Travel Form dummy in AfterRemove.
        triggeredSpellId = 0;

        // We should only handle aura interrupts.
        if (GetTargetApplication()->GetRemoveMode() != AURA_REMOVE_BY_INTERRUPT)
            return;

        // Check what form is appropriate
        triggeredSpellId = GetFormSpellId(GetTarget()->ToPlayer(), GetCastDifficulty(), true);

        // If chosen form is current aura, just don't remove it.
        if (triggeredSpellId == m_scriptSpellId)
            PreventDefaultAction();
    }

    void AfterRemove(AuraEffect const* aurEff, AuraEffectHandleModes /*mode*/)
    {
        if (triggeredSpellId == m_scriptSpellId)
            return;

        Player* player = GetTarget()->ToPlayer();

        if (triggeredSpellId) // Apply new form
            player->CastSpell(player, triggeredSpellId, aurEff);
        else // If not set, simply remove Travel Form dummy
            player->RemoveAura(SPELL_DRUID_TRAVEL_FORM);
    }

    void Register() override
    {
        OnEffectRemove += AuraEffectRemoveFn(spell_dru_travel_form::OnRemove, EFFECT_0, SPELL_AURA_MOD_SHAPESHIFT, AURA_EFFECT_HANDLE_REAL);
        AfterEffectRemove += AuraEffectRemoveFn(spell_dru_travel_form::AfterRemove, EFFECT_0, SPELL_AURA_MOD_SHAPESHIFT, AURA_EFFECT_HANDLE_REAL);
    }

public:
    static uint32 GetFormSpellId(Player const* player, Difficulty difficulty, bool requiresOutdoor)
    {
        // Check what form is appropriate
        if (player->HasSpell(SPELL_DRUID_FORM_AQUATIC_PASSIVE) && player->IsInWater()) // Aquatic form
            return SPELL_DRUID_FORM_AQUATIC;

        if (!player->IsInCombat() && player->GetSkillValue(SKILL_RIDING) >= 225 && AllowsFlying(player) && CheckLocationForForm(player, difficulty, requiresOutdoor, SPELL_DRUID_FORM_FLIGHT) == SPELL_CAST_OK) // Flight form
            return player->GetSkillValue(SKILL_RIDING) >= 300 ? SPELL_DRUID_FORM_SWIFT_FLIGHT : SPELL_DRUID_FORM_FLIGHT;

        if (!player->IsInWater() && CheckLocationForForm(player, difficulty, requiresOutdoor, SPELL_DRUID_FORM_STAG) == SPELL_CAST_OK) // Stag form
            return SPELL_DRUID_FORM_STAG;

        return 0;
    }

private:
    // The flight forms carry no area restriction of their own: where no flying mount is allowed the land form is taken.
    static bool AllowsFlying(Player const* player)
    {
        AreaTableEntry const* area = sAreaTableStore.LookupEntry(player->GetAreaId());
        return !area || !player->GetMap()->IsDungeon() || area->GetMountFlags().HasFlag(AreaMountFlags::AllowFlyingMounts);
    }

    static SpellCastResult CheckLocationForForm(Player const* targetPlayer, Difficulty difficulty, bool requireOutdoors, uint32 spell_id)
    {
        SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(spell_id, difficulty);

        if (requireOutdoors && !targetPlayer->IsOutdoors())
            return SPELL_FAILED_ONLY_OUTDOORS;

        return spellInfo->CheckLocation(targetPlayer->GetMapId(), targetPlayer->GetMap()->GetDifficultyID(), targetPlayer->GetZoneId(), targetPlayer->GetAreaId(), targetPlayer);
    }

    uint32 triggeredSpellId = 0;
};

// 165961 - Stag Form
// Travel Form (Rank 2) 159456 adds its speed to a form taken out of combat, outside battlegrounds and arenas.
class spell_dru_travel_form_speed : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { SPELL_DRUID_TRAVEL_FORM_RANK_2, EFFECT_0 }, { spellInfo->Id, EFFECT_3 } });
    }

    void CalcSpeed(AuraEffect const* /*aurEff*/, SpellEffectValue& amount, bool& /*canBeRecalculated*/) const
    {
        Unit const* target = GetUnitOwner();
        if (!target->IsInCombat() && !target->GetMap()->IsBattlegroundOrArena())
            if (AuraEffect const* rank2 = target->GetAuraEffect(SPELL_DRUID_TRAVEL_FORM_RANK_2, EFFECT_0))
                amount = rank2->GetAmount();
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_dru_travel_form_speed::CalcSpeed, EFFECT_3, SPELL_AURA_MOD_INCREASE_SPEED);
    }
};

// 783 - Travel Form (dummy)
class spell_dru_travel_form_dummy : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DRUID_FORM_AQUATIC_PASSIVE, SPELL_DRUID_FORM_AQUATIC, SPELL_DRUID_FORM_STAG });
    }

    SpellCastResult CheckCast()
    {
        Player* player = GetCaster()->ToPlayer();
        if (!player)
            return SPELL_FAILED_CUSTOM_ERROR;

        uint32 spellId = (player->HasSpell(SPELL_DRUID_FORM_AQUATIC_PASSIVE) && player->IsInWater()) ? SPELL_DRUID_FORM_AQUATIC : SPELL_DRUID_FORM_STAG;

        SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(spellId, GetCastDifficulty());
        return spellInfo->CheckLocation(player->GetMapId(), player->GetMap()->GetDifficultyID(), player->GetZoneId(), player->GetAreaId(), player);
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_dru_travel_form_dummy::CheckCast);
    }
};

class spell_dru_travel_form_dummy_aura : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DRUID_FORM_STAG, SPELL_DRUID_FORM_AQUATIC, SPELL_DRUID_FORM_FLIGHT, SPELL_DRUID_FORM_SWIFT_FLIGHT });
    }

    bool Load() override
    {
        return GetCaster()->GetTypeId() == TYPEID_PLAYER;
    }

    void OnApply(AuraEffect const* aurEff, AuraEffectHandleModes /*mode*/)
    {
        Player* player = GetTarget()->ToPlayer();

        // Outdoor check already passed - Travel Form (dummy) has SPELL_ATTR0_OUTDOORS_ONLY attribute.
        uint32 triggeredSpellId = spell_dru_travel_form::GetFormSpellId(player, GetCastDifficulty(), false);

        player->CastSpell(player, triggeredSpellId, aurEff);
    }

    void AfterRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        // No need to check remove mode, it's safe for auras to remove each other in AfterRemove hook.
        GetTarget()->RemoveAura(SPELL_DRUID_FORM_STAG);
        GetTarget()->RemoveAura(SPELL_DRUID_FORM_AQUATIC);
        GetTarget()->RemoveAura(SPELL_DRUID_FORM_FLIGHT);
        GetTarget()->RemoveAura(SPELL_DRUID_FORM_SWIFT_FLIGHT);
    }

    void Register() override
    {
        OnEffectApply += AuraEffectApplyFn(spell_dru_travel_form_dummy_aura::OnApply, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
        AfterEffectRemove += AuraEffectRemoveFn(spell_dru_travel_form_dummy_aura::AfterRemove, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 252216 - Tiger Dash
class spell_dru_tiger_dash : public spell_dru_base_transformer
{
protected:
    bool ToCatForm() const override { return true; }
};

// 252216 - Tiger Dash (Aura)
class spell_dru_tiger_dash_aura : public AuraScript
{
    void HandlePeriodic(AuraEffect const* aurEff)
    {
        if (AuraEffect* effRunSpeed = GetEffect(EFFECT_0))
        {
            SpellEffectValue reduction = aurEff->GetAmount();
            effRunSpeed->ChangeAmount(effRunSpeed->GetAmount() - reduction);
        }
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_dru_tiger_dash_aura::HandlePeriodic, EFFECT_1, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 8921 - Moonfire
class spell_dru_twin_moonfire : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DRUID_TWIN_MOONFIRE, SPELL_DRUID_TWIN_MOONS, SPELL_DRUID_MOONFIRE_DAMAGE });
    }

    bool Load() override
    {
        return !GetSpell()->IsTriggered() && GetCaster()->HasAura(SPELL_DRUID_TWIN_MOONFIRE);
    }

    void HandleEffectHit(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        if (Unit* second = FindTwinMoonfireTarget(caster, GetHitUnit()))
            caster->CastSpell(second, SPELL_DRUID_MOONFIRE, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_FULL_MASK | TRIGGERED_SUPPRESS_CASTER_ANIM,
                .TriggeringSpell = GetSpell()
            });
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_dru_twin_moonfire::HandleEffectHit, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 393763 - Umbral Embrace
class spell_dru_umbral_embrace : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DRUID_ECLIPSE_LUNAR_AURA, SPELL_DRUID_ECLIPSE_SOLAR_AURA });
    }

    static bool CheckEclipse(AuraScript const&, ProcEventInfo const& eventInfo)
    {
        return eventInfo.GetActor()->HasAura(SPELL_DRUID_ECLIPSE_LUNAR_AURA) || eventInfo.GetActor()->HasAura(SPELL_DRUID_ECLIPSE_SOLAR_AURA);
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_dru_umbral_embrace::CheckEclipse);
    }
};

// 393763 - Umbral Embrace (attached to 190984 - Wrath and 194153 - Starfire)
class spell_dru_umbral_embrace_damage : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DRUID_ECLIPSE_LUNAR_AURA, SPELL_DRUID_ECLIPSE_SOLAR_AURA })
            && ValidateSpellEffect({ { SPELL_DRUID_UMBRAL_EMBRACE, EFFECT_0 } });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_DRUID_ECLIPSE_LUNAR_AURA) || GetCaster()->HasAura(SPELL_DRUID_ECLIPSE_SOLAR_AURA);
    }

    void HandleDamage(SpellEffectInfo const& /*spellEffectInfo*/, Unit const* /*victim*/, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
    {
        if (AuraEffect const* umbralEmbrace = GetCaster()->GetAuraEffect(SPELL_DRUID_UMBRAL_EMBRACE, EFFECT_0))
            AddPct(pctMod, umbralEmbrace->GetAmount());
    }

    void Register() override
    {
        CalcDamage += SpellCalcDamageFn(spell_dru_umbral_embrace_damage::HandleDamage);
    }
};

// Called by 393763 - Umbral Embrace
class spell_dru_umbral_inspiration : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DRUID_UMBRAL_INSPIRATION_TALENT, SPELL_DRUID_UMBRAL_INSPIRATION_AURA });
    }

    bool Load() override
    {
        return GetUnitOwner()->HasAura(SPELL_DRUID_UMBRAL_INSPIRATION_TALENT);
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo const& /*eventInfo*/) const
    {
        Unit* target = GetTarget();
        target->CastSpell(target, SPELL_DRUID_UMBRAL_INSPIRATION_AURA, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringAura = aurEff
        });
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_dru_umbral_inspiration::HandleProc, EFFECT_2, SPELL_AURA_DUMMY);
    }
};

// 377210 - Ursoc's Fury: Thrash, its bleed and Maul shield the druid for effect 0 percent of their damage, raised by Nurturing Instinct
// 33873 and Natural Recovery 377796; 372505 adds each amount to the running shield
class spell_dru_ursocs_fury : public AuraScript
{
    static constexpr uint32 NurturingInstinct = 33873;
    static constexpr uint32 NaturalRecovery   = 377796;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DRUID_URSOCS_FURY_SHIELD });
    }

    static void HandleProc(AuraScript const&, AuraEffect const* aurEff, ProcEventInfo const& eventInfo)
    {
        DamageInfo* damageInfo = eventInfo.GetDamageInfo();
        if (!damageInfo || !damageInfo->GetDamage())
            return;

        Unit* caster = eventInfo.GetActor();
        SpellEffectValue amount = CalculatePct(SpellEffectValue(damageInfo->GetDamage()), aurEff->GetAmount());
        for (uint32 talent : { NurturingInstinct, NaturalRecovery })
            if (AuraEffect const* bonus = caster->GetAuraEffect(talent, EFFECT_0))
                AddPct(amount, bonus->GetAmount());

        caster->CastSpell(caster, SPELL_DRUID_URSOCS_FURY_SHIELD, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .SpellValueOverrides = { { SPELLVALUE_BASE_POINT0, amount } }
        });
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_dru_ursocs_fury::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 48438 - Wild Growth
class spell_dru_wild_growth_aura : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DRUID_RESTORATION_T10_2P_BONUS });
    }

    void HandleTickUpdate(AuraEffect* aurEff)
    {
        Unit* caster = GetCaster();
        if (!caster)
            return;

        // calculate from base damage, not from aurEff->GetAmount() (already modified)
        SpellEffectValue damage = aurEff->GetSpellEffectInfo().CalcValue(caster, nullptr, GetUnitOwner());

        // Wild Growth = first tick gains a 6% bonus, reduced by 2% each tick
        float reduction = 2.f;
        if (AuraEffect* bonus = caster->GetAuraEffect(SPELL_DRUID_RESTORATION_T10_2P_BONUS, EFFECT_0))
            reduction -= CalculatePct(reduction, bonus->GetAmount());
        reduction *= aurEff->GetTickNumber() - 1;

        AddPct(damage, 6.f - reduction);
        aurEff->SetAmount(damage);
    }

    void CalculateHealing(AuraEffect const* /*aurEff*/, Unit const* /*victim*/, int32& /*healing*/, int32& /*flatMod*/, float& pctMod) const
    {
        pctMod *= _multiplier;
    }

    void Register() override
    {
        OnEffectUpdatePeriodic += AuraEffectUpdatePeriodicFn(spell_dru_wild_growth_aura::HandleTickUpdate, EFFECT_0, SPELL_AURA_PERIODIC_HEAL);
        DoEffectCalcDamageAndHealing += AuraEffectCalcHealingFn(spell_dru_wild_growth_aura::CalculateHealing, EFFECT_0, SPELL_AURA_PERIODIC_HEAL);
    }

    float _multiplier = 1.0f;

public:
    void SetMultiplier(float multiplier) { _multiplier = multiplier; }
};

class spell_dru_wild_growth : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_1 }, { SPELL_DRUID_TREE_OF_LIFE, EFFECT_2 } });
    }

    void FilterTargets(std::list<WorldObject*>& targets) const
    {
        Unit* caster = GetCaster();
        int32 maxTargets = GetEffectInfo(EFFECT_1).CalcValueAsInt(caster);

        if (AuraEffect const* treeOfLife = caster->GetAuraEffect(SPELL_DRUID_TREE_OF_LIFE, EFFECT_2))
            maxTargets += treeOfLife->GetAmountAsInt();

        // Note: Wild Growth became a smart heal which prioritizes players and their pets in their group before any unit outside their group.
        Trinity::SelectRandomInjuredTargets(targets, maxTargets, true, caster);
    }

    // Heart of the Wild's empowered Wild Growth names its multiplier in the cast's argument
    void HandleAfterHit() const
    {
        float const* multiplier = std::any_cast<float>(&GetSpell()->m_customArg);
        Aura* aura = GetHitAura();
        if (spell_dru_wild_growth_aura* script = aura ? aura->GetScript<spell_dru_wild_growth_aura>() : nullptr)
            script->SetMultiplier(multiplier ? *multiplier : 1.0f);
    }

    void Register() override
    {
        AfterHit += SpellHitFn(spell_dru_wild_growth::HandleAfterHit);
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_dru_wild_growth::FilterTargets, EFFECT_0, TARGET_UNIT_DEST_AREA_ALLY);
    }
};

// 1261867 - Heart of the Wild
// outside a shapeshift form: an empowered Wild Growth that heals for effect 3 percent. Each form replaces the spell (Cat Form
// 1261868, Bear Form 1261872, Moonkin Form 1261870).
class spell_dru_heart_of_the_wild : public SpellScript
{
    static constexpr uint32 WildGrowth = 48438;

    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ WildGrowth }) && ValidateSpellEffect({ { spellInfo->Id, EFFECT_3 } });
    }

    void HandleHitTarget(SpellEffIndex /*effIndex*/) const
    {
        Unit* caster = GetCaster();
        caster->CastSpell(GetHitUnit(), WildGrowth, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .CustomArg = float(GetEffectInfo(EFFECT_3).CalcValue(caster) / 100.0)
        });
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_dru_heart_of_the_wild::HandleHitTarget, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 145108 - Ysera's Gift
class spell_dru_yseras_gift : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo
        ({
            SPELL_DRUID_YSERAS_GIFT_HEAL_SELF,
            SPELL_DRUID_YSERAS_GIFT_HEAL_PARTY
        });
    }

    void HandleEffectPeriodic(AuraEffect const* aurEff)
    {
        SpellEffectValue healAmount = GetTarget()->CountPctFromMaxHealth(aurEff->GetAmount());

        if (!GetTarget()->IsFullHealth())
            GetTarget()->CastSpell(GetTarget(), SPELL_DRUID_YSERAS_GIFT_HEAL_SELF, CastSpellExtraArgs(aurEff).AddSpellBP0(healAmount));
        else
            GetTarget()->CastSpell(GetTarget(), SPELL_DRUID_YSERAS_GIFT_HEAL_PARTY, CastSpellExtraArgs(aurEff).AddSpellBP0(healAmount));
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_dru_yseras_gift::HandleEffectPeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 145110 - Ysera's Gift (heal)
class spell_dru_yseras_gift_group_heal : public SpellScript
{
    static void SelectTargets(SpellScript const&, std::list<WorldObject*>& targets)
    {
        Trinity::SelectRandomInjuredTargets(targets, 1, true);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_dru_yseras_gift_group_heal::SelectTargets, EFFECT_0, TARGET_UNIT_CASTER_AREA_RAID);
    }
};

// 191034 - Starfall
// Multiple Starfalls overlap: each cast is its own stack of the aura with its own duration, the waves keep one cadence, and
// each wave's Starfall 191037 deals its damage once per active stack. The aura's stack amount follows the casts still
// within the aura's duration.
class spell_dru_starfall_overlap_aura : public AuraScript
{
public:
    void AddCast()
    {
        _casts.push_back(GameTime::Now());
        Refresh();
    }

private:
    void Refresh()
    {
        TimePoint const now = GameTime::Now();
        Milliseconds const duration(GetMaxDuration());
        std::erase_if(_casts, [&](TimePoint cast) { return now - cast >= duration; });
        uint8 const active = uint8(std::clamp<size_t>(_casts.size(), 1, std::max<uint32>(GetSpellInfo()->StackAmount, 1)));
        if (GetStackAmount() != active)
            GetAura()->SetStackAmount(active);
    }

    void HandlePeriodic(AuraEffect const* /*aurEff*/)
    {
        Refresh();
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_dru_starfall_overlap_aura::HandlePeriodic, EFFECT_2, SPELL_AURA_PERIODIC_TRIGGER_SPELL);
    }

    std::vector<TimePoint> _casts;
};

class spell_dru_starfall_overlap : public SpellScript
{
    void HandleAfterHit() const
    {
        if (Aura* aura = GetCaster()->GetAura(GetSpellInfo()->Id, GetCaster()->GetGUID()))
            if (spell_dru_starfall_overlap_aura* script = aura->GetScript<spell_dru_starfall_overlap_aura>())
                script->AddCast();
    }

    void Register() override
    {
        AfterHit += SpellHitFn(spell_dru_starfall_overlap::HandleAfterHit);
    }
};

// 191037 - Starfall (damage): once per active Starfall 191034 stack
class spell_dru_starfall_overlap_damage : public SpellScript
{
    static constexpr uint32 SPELL_DRUID_STARFALL_AURA = 191034;

    void HandleDamage(SpellEffIndex /*effIndex*/)
    {
        if (Aura const* starfall = GetCaster()->GetAura(SPELL_DRUID_STARFALL_AURA, GetCaster()->GetGUID()))
            if (starfall->GetStackAmount() > 1)
                SetHitDamage(GetHitDamage() * starfall->GetStackAmount());
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_dru_starfall_overlap_damage::HandleDamage, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

namespace BalanceTierSet
{
    static constexpr uint32 TwoPiece = 1296603;
    static constexpr uint32 StarfallInstant = 1301742;
    static constexpr uint32 FourPiece = 1296604;
    static constexpr uint32 AkilzonsClarity = 1301768;
}

// 191034 - Starfall
// Balance 12.1 class set 2-piece (1296603): the cast also strikes every enemy in Starfall's range with 1301742.
class spell_dru_starfall_tier_set : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ BalanceTierSet::TwoPiece, BalanceTierSet::StarfallInstant });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(BalanceTierSet::TwoPiece);
    }

    void HandleAfterCast() const
    {
        Unit* caster = GetCaster();
        std::list<Unit*> enemies;
        Trinity::AnyUnfriendlyUnitInObjectRangeCheck check(caster, caster, 40.0f);
        Trinity::UnitListSearcher searcher(caster, enemies, check);
        Cell::VisitAllObjects(caster, searcher, 40.0f);
        uint32 struck = 0;
        for (Unit* enemy : enemies)
        {
            if (!caster->IsValidAttackTarget(enemy) || (!enemy->IsInCombatWith(caster) && enemy != caster->GetVictim()))
                continue;
            caster->CastSpell(enemy, BalanceTierSet::StarfallInstant, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_FULL_MASK,
                .TriggeringSpell = GetSpell()
            });
            ++struck;
        }
        TC_LOG_INFO("spells.cast", "TierSet: Balance 2pc {} Starfall struck {} enemies", caster->GetName(), struck);
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_dru_starfall_tier_set::HandleAfterCast);
    }
};

// 48517 - Eclipse (Solar), 48518 - Eclipse (Lunar)
// Balance 12.1 class set 4-piece (1296604): an Eclipse starts Akil'zon's Clarity (1301768).
class spell_dru_eclipse_tier_set : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ BalanceTierSet::FourPiece, BalanceTierSet::AkilzonsClarity });
    }

    void AfterApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/) const
    {
        Unit* target = GetTarget();
        if (!target->HasAura(BalanceTierSet::FourPiece))
            return;
        target->RemoveAurasDueToSpell(BalanceTierSet::AkilzonsClarity);
        target->CastSpell(target, BalanceTierSet::AkilzonsClarity, CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK });
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_dru_eclipse_tier_set::AfterApply, EFFECT_0, SPELL_AURA_ADD_PCT_MODIFIER, AURA_EFFECT_HANDLE_REAL_OR_REAPPLY_MASK);
    }
};

// 1301768 - Akil'zon's Clarity
// The damage bonus (effects 0 and 1) is effect 2 percent at an Eclipse's start and end and wanes linearly to effect 3
// percent at its midpoint; the stack count shows the current percent. The 1 s periodic (effect 4) recomputes it from the
// longest-remaining Eclipse and ends the buff when no Eclipse is up.
class spell_dru_akilzons_clarity : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_4 } });
    }

    static int32 EclipseValue(Aura const* eclipse, int32 maxVal, int32 minVal)
    {
        if (!eclipse)
            return 0;
        float const total = std::round(eclipse->GetMaxDuration() / 1000.0f);
        float const elapsed = std::round((eclipse->GetMaxDuration() - eclipse->GetDuration()) / 1000.0f);
        if (total <= 0.0f)
            return maxVal;
        float const center = (total - 1.0f) * 0.5f;
        float const dist = std::min(elapsed, total - 1.0f - elapsed);
        float const value = maxVal - (maxVal - minVal) * dist / std::max(1.0f, center);
        return std::clamp(int32(std::ceil(value)), minVal, maxVal);
    }

    void Update() const
    {
        Unit* target = GetTarget();
        int32 const maxVal = GetSpellInfo()->GetEffect(EFFECT_2).CalcValue(target);
        int32 const minVal = GetSpellInfo()->GetEffect(EFFECT_3).CalcValue(target);
        Aura const* solar = target->GetAura(SPELL_DRUID_ECLIPSE_SOLAR_AURA);
        Aura const* lunar = target->GetAura(SPELL_DRUID_ECLIPSE_LUNAR_AURA);
        int32 const value = std::max(EclipseValue(solar, maxVal, minVal), EclipseValue(lunar, maxVal, minVal));
        Aura* aura = GetAura();
        if (value <= 0)
        {
            aura->Remove();
            return;
        }
        // The buff lasts as long as the longest Eclipse; its periodic then ends it.
        int32 const eclipseRemaining = std::max(solar ? solar->GetDuration() : 0, lunar ? lunar->GetDuration() : 0) + 1000;
        if (aura->GetDuration() < eclipseRemaining)
        {
            aura->SetMaxDuration(std::max(aura->GetMaxDuration(), eclipseRemaining));
            aura->SetDuration(eclipseRemaining);
        }
        if (aura->GetStackAmount() != value)
            aura->SetStackAmount(uint8(value));
        for (SpellEffIndex effIndex : { EFFECT_0, EFFECT_1 })
            if (AuraEffect* effect = GetEffect(effIndex); effect && effect->GetAmount() != value)
                effect->ChangeAmount(value);
    }

    void AfterApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/) const
    {
        Update();
        TC_LOG_INFO("spells.cast", "TierSet: Balance 4pc {} Akil'zon's Clarity {}%", GetTarget()->GetName(), GetStackAmount());
    }

    void HandlePeriodic(AuraEffect const* /*aurEff*/) const
    {
        Update();
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_dru_akilzons_clarity::AfterApply, EFFECT_4, SPELL_AURA_PERIODIC_DUMMY, AURA_EFFECT_HANDLE_REAL);
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_dru_akilzons_clarity::HandlePeriodic, EFFECT_4, SPELL_AURA_PERIODIC_DUMMY);
    }
};

namespace BalanceEclipse
{
    static constexpr uint32 SolarEclipse         = 1233346;
    static constexpr uint32 LunarEclipse         = 1233272;
    static constexpr uint32 LunarOverride        = 1233353; // Solar Eclipse's button becomes Lunar Eclipse
    static constexpr uint32 Starfire             = 194153;
}

// 1233346 - Solar Eclipse, 1233272 - Lunar Eclipse: enter the Eclipse (48517 / 48518)
class spell_dru_eclipse_activate : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DRUID_ECLIPSE_SOLAR_AURA, SPELL_DRUID_ECLIPSE_LUNAR_AURA });
    }

    void HandleAfterCast() const
    {
        Unit* caster = GetCaster();
        bool const lunar = GetSpellInfo()->Id == BalanceEclipse::LunarEclipse;
        caster->CastSpell(caster, lunar ? SPELL_DRUID_ECLIPSE_LUNAR_AURA : SPELL_DRUID_ECLIPSE_SOLAR_AURA, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell()
        });
        caster->CastSpell(caster, lunar ? SPELL_DRUID_ECLIPSE_VISUAL_LUNAR : SPELL_DRUID_ECLIPSE_VISUAL_SOLAR, TRIGGERED_FULL_MASK);
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_dru_eclipse_activate::HandleAfterCast);
    }
};

namespace AscendantEclipses
{
    static constexpr uint32 Talent       = 1261564;
    static constexpr uint32 Fires        = 1263363; // the next Wrath or Starfire is instant
    static constexpr uint32 Stars        = 1263382; // Starsurge and Starfall deal more damage
    static constexpr uint8  StarsCharges = 3;       // "The first 3 Starsurges or Starfalls you cast during each Eclipse"
    static constexpr uint32 Smolder      = 1261565; // crits during an Eclipse add effect 0 percent of their damage over time
    static constexpr uint32 SmolderDot   = 1263250; // Astral Smolder
    static constexpr uint32 Bolts        = 1261566; // entering an Eclipse launches Solar or Lunar Bolts
    static constexpr uint32 SolarBolt    = 1261573;
    static constexpr uint32 LunarBolt    = 1261700; // launches 1263137 at its target
    static constexpr uint32 LunarBoltHit = 1263137;
}

namespace Starlord
{
    static constexpr uint32 Talent = 202345;
    static constexpr uint32 Buff   = 279709;
}

namespace BalanceOfAllThings
{
    static constexpr uint32 Talent = 394048;
    static constexpr uint32 Nature = 394049; // Solar Eclipse
    static constexpr uint32 Arcane = 394050; // Lunar Eclipse
}

// 394049 / 394050 - Balance of All Things: each stack is the talent's effect 0 percent of crit chance, and effect 1's
// one-second tick takes a stack off ("decreasing by $394048s1% every $t2 sec").
class spell_dru_balance_of_all_things : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { BalanceOfAllThings::Talent, EFFECT_0 }, { spellInfo->Id, EFFECT_1 } });
    }

    void CalculateAmount(AuraEffect const* /*aurEff*/, SpellEffectValue& amount, bool& /*canBeRecalculated*/) const
    {
        if (Unit* caster = GetCaster())
            if (AuraEffect const* talent = caster->GetAuraEffect(BalanceOfAllThings::Talent, EFFECT_0))
                amount = talent->GetAmount();
    }

    void HandleTick(AuraEffect const* /*aurEff*/)
    {
        GetAura()->ModStackAmount(-1, AURA_REMOVE_BY_EXPIRE, false);
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_dru_balance_of_all_things::CalculateAmount, EFFECT_0, SPELL_AURA_ADD_FLAT_MODIFIER);
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_dru_balance_of_all_things::HandleTick, EFFECT_1, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 78674 - Starsurge, 191034 - Starfall: Starlord 202345 adds a stack of its haste buff 279709; a new stack keeps the
// buff's remaining duration ("Gaining a stack does not refresh the duration").
class spell_dru_starlord : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ Starlord::Buff });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(Starlord::Talent);
    }

    void HandleAfterCast() const
    {
        Unit* caster = GetCaster();
        if (Aura* buff = caster->GetAura(Starlord::Buff))
        {
            if (buff->GetStackAmount() >= buff->CalcMaxStackAmount())
                return;
            int32 const duration = buff->GetDuration();
            buff->ModStackAmount(1);
            buff->SetDuration(duration);
            return;
        }
        caster->CastSpell(caster, Starlord::Buff, TRIGGERED_FULL_MASK);
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_dru_starlord::HandleAfterCast);
    }
};

// 48517 - Eclipse (Solar), 48518 - Eclipse (Lunar): with Ascendant Eclipses 1261564 an Eclipse grants Ascendant Stars
// 1263382 for its first three Starsurges or Starfalls.
class spell_dru_ascendant_stars_grant : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ AscendantEclipses::Stars, AscendantEclipses::SolarBolt, AscendantEclipses::LunarBolt, AscendantEclipses::LunarBoltHit });
    }

    void AfterApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/) const
    {
        Unit* target = GetTarget();

        // Starlord 279709 lasts "until you enter a new Eclipse".
        target->RemoveAurasDueToSpell(Starlord::Buff);

        // Balance of All Things 394048: entering the Eclipse starts its crit buff at the maximum stacks.
        if (target->HasAura(BalanceOfAllThings::Talent))
        {
            uint32 const buffId = GetId() == SPELL_DRUID_ECLIPSE_LUNAR_AURA ? BalanceOfAllThings::Arcane : BalanceOfAllThings::Nature;
            target->CastSpell(target, buffId, TRIGGERED_FULL_MASK);
            if (Aura* buff = target->GetAura(buffId))
                buff->SetStackAmount(buff->CalcMaxStackAmount());
        }

        LaunchBolts(target, GetId() == SPELL_DRUID_ECLIPSE_LUNAR_AURA);

        if (!target->HasAura(AscendantEclipses::Talent))
            return;

        target->CastSpell(target, AscendantEclipses::Stars, TRIGGERED_FULL_MASK);
        if (Aura* stars = target->GetAura(AscendantEclipses::Stars))
            stars->SetCharges(AscendantEclipses::StarsCharges);
    }

    // Ascendant Eclipses 1261566: entering Solar Eclipse launches effect 1 Solar Bolts at the druid's target, entering Lunar
    // Eclipse effect 2 Lunar Bolts at random enemies within effect 0 yards that are in combat with the druid.
    static void LaunchBolts(Unit* druid, bool lunar)
    {
        AuraEffect const* range = druid->GetAuraEffect(AscendantEclipses::Bolts, EFFECT_0);
        if (!range)
            return;

        float const yards = float(range->GetAmount());
        std::vector<Unit*> enemies;
        auto work = [&](Unit* unit)
        {
            if (unit->IsAlive() && druid->IsInCombatWith(unit) && druid->IsValidAttackTarget(unit) && druid->IsWithinDistInMap(unit, yards))
                enemies.push_back(unit);
        };
        Trinity::UnitWorker worker(druid, work);
        Cell::VisitAllObjects(druid, worker, yards);
        if (enemies.empty())
            return;

        if (!lunar)
        {
            Unit* victim = druid->GetVictim();
            if (!victim || std::find(enemies.begin(), enemies.end(), victim) == enemies.end())
                victim = Trinity::Containers::SelectRandomContainerElement(enemies);
            int32 const count = druid->GetAuraEffect(AscendantEclipses::Bolts, EFFECT_1) ? druid->GetAuraEffect(AscendantEclipses::Bolts, EFFECT_1)->GetAmount() : 1;
            for (int32 i = 0; i < count; ++i)
                druid->CastSpell(victim, AscendantEclipses::SolarBolt, TRIGGERED_FULL_MASK);
            return;
        }

        int32 const count = druid->GetAuraEffect(AscendantEclipses::Bolts, EFFECT_2) ? druid->GetAuraEffect(AscendantEclipses::Bolts, EFFECT_2)->GetAmount() : 0;
        for (int32 i = 0; i < count; ++i)
            druid->CastSpell(Trinity::Containers::SelectRandomContainerElement(enemies), AscendantEclipses::LunarBolt, TRIGGERED_FULL_MASK);
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_dru_ascendant_stars_grant::AfterApply, EFFECT_0, SPELL_AURA_ADD_PCT_MODIFIER, AURA_EFFECT_HANDLE_REAL);
    }
};

// 78674 - Starsurge, 191034 - Starfall: each cast spends one Ascendant Stars 1263382 charge (its damage is computed at
// launch, before AfterCast).
class spell_dru_ascendant_stars_spend : public SpellScript
{
    void HandleAfterCast() const
    {
        if (Aura* stars = GetCaster()->GetAura(AscendantEclipses::Stars))
            stars->DropCharge();
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_dru_ascendant_stars_spend::HandleAfterCast);
    }
};

// 194153 - Starfire, 190984 - Wrath: the instant cast Ascendant Fires 1263363 gave spends it.
class spell_dru_ascendant_fires_spend : public SpellScript
{
    void HandleAfterCast() const
    {
        if (GetSpell()->GetCastTime() == 0)
            GetCaster()->RemoveAurasDueToSpell(AscendantEclipses::Fires);
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_dru_ascendant_fires_spend::HandleAfterCast);
    }
};

// 1261573 - Solar Bolt, 1263137 - Lunar Bolt: Ascendant Eclipses' bolts always critically strike.
class spell_dru_ascendant_eclipses_bolt : public SpellScript
{
    void CalcCritChance(Unit const* /*victim*/, float& critChance) const
    {
        critChance = 100.0f;
    }

    void Register() override
    {
        OnCalcCritChance += SpellOnCalcCritChanceFn(spell_dru_ascendant_eclipses_bolt::CalcCritChance);
    }
};

// 1261565 - Ascendant Eclipses: a critical strike the druid deals during an Eclipse makes its victim take effect 0 percent
// of the damage again over Astral Smolder 1263250's duration (a rolling periodic: the core adds what the running one has left).
class spell_dru_ascendant_eclipses_smolder : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { AscendantEclipses::Smolder, EFFECT_0 }, { AscendantEclipses::SmolderDot, EFFECT_0 } })
            && sSpellMgr->AssertSpellInfo(AscendantEclipses::SmolderDot, DIFFICULTY_NONE)->GetEffect(EFFECT_0).GetPeriodicTickCount() > 0;
    }

    bool CheckProc(ProcEventInfo& eventInfo) const
    {
        if (!(eventInfo.GetHitMask() & PROC_HIT_CRITICAL))
            return false;
        DamageInfo* damageInfo = eventInfo.GetDamageInfo();
        if (!damageInfo || !damageInfo->GetDamage() || !eventInfo.GetActionTarget())
            return false;
        if (damageInfo->GetSpellInfo() && damageInfo->GetSpellInfo()->Id == AscendantEclipses::SmolderDot)
            return false;
        Unit* druid = GetTarget();
        return druid->HasAura(SPELL_DRUID_ECLIPSE_LUNAR_AURA) || druid->HasAura(SPELL_DRUID_ECLIPSE_SOLAR_AURA);
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo& eventInfo)
    {
        PreventDefaultAction();

        SpellEffectInfo const& dot = sSpellMgr->AssertSpellInfo(AscendantEclipses::SmolderDot, GetCastDifficulty())->GetEffect(EFFECT_0);
        double const total = double(eventInfo.GetDamageInfo()->GetDamage()) * aurEff->GetAmount() / 100.0;

        CastSpellExtraArgs args(aurEff);
        args.AddSpellMod(SPELLVALUE_BASE_POINT0, total / double(dot.GetPeriodicTickCount()));
        GetTarget()->CastSpell(eventInfo.GetActionTarget(), AscendantEclipses::SmolderDot, args);
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_dru_ascendant_eclipses_smolder::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_dru_ascendant_eclipses_smolder::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

namespace BalanceStarTalents
{
    static constexpr uint32 Starsurge           = 78674;
    static constexpr uint32 Wrath               = 190984;
    static constexpr uint32 Solstice            = 343648;
    static constexpr uint32 SolsticeTalent      = 343647;
    static constexpr uint32 HailOfStars         = 469004;
    static constexpr uint32 TouchTheCosmos      = 450356;
    static constexpr uint32 TouchTheCosmosBuff  = 450360; // the next Starsurge or Starfall costs no Astral Power
    static constexpr uint32 StarCascade         = 1271206;
    static constexpr uint32 HarmonyOfTheHeavens = 450558;
    static constexpr uint32 StarCascadeTag      = 1271206; // custom argument of the Starsurge Star Cascade launches
}

// 190984 - Wrath, 194153 - Starfire: Touch the Cosmos 450356 gives a chance (effect 0 for Wrath, effect 1 for Starfire)
// to make the next Starsurge or Starfall free (450360).
class spell_dru_touch_the_cosmos : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { BalanceStarTalents::TouchTheCosmos, EFFECT_1 } })
            && ValidateSpellInfo({ BalanceStarTalents::TouchTheCosmosBuff });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(BalanceStarTalents::TouchTheCosmos);
    }

    void HandleAfterCast() const
    {
        Unit* caster = GetCaster();
        AuraEffect const* chance = caster->GetAuraEffect(BalanceStarTalents::TouchTheCosmos,
            GetSpellInfo()->Id == BalanceStarTalents::Wrath ? EFFECT_0 : EFFECT_1);
        if (!chance || !roll_chance(chance->GetAmountAsInt()))
            return;
        caster->CastSpell(caster, BalanceStarTalents::TouchTheCosmosBuff, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell()
        });
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_dru_touch_the_cosmos::HandleAfterCast);
    }
};

// 78674 - Starsurge, 191034 - Starfall: the Starsurge or Starfall the druid casts spends Touch the Cosmos 450360 ("your
// next Starsurge or Starfall"); the core leaves the buff on for its full 15 s otherwise.
class spell_dru_touch_the_cosmos_spend : public SpellScript
{
    void HandleAfterCast() const
    {
        if (!GetSpell()->IsTriggered())
            GetCaster()->RemoveAurasDueToSpell(BalanceStarTalents::TouchTheCosmosBuff);
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_dru_touch_the_cosmos_spend::HandleAfterCast);
    }
};

// 194153 - Starfire: Star Cascade 1271206 gives Starfire, which always gains Astral Power, its effect 0 chance to launch
// a Starsurge at the Starfire's target at effect 2 percent effectiveness.
class spell_dru_star_cascade : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { BalanceStarTalents::StarCascade, EFFECT_2 } })
            && ValidateSpellInfo({ BalanceStarTalents::Starsurge });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(BalanceStarTalents::StarCascade);
    }

    void HandleAfterCast() const
    {
        Unit* caster = GetCaster();
        Unit* target = GetExplTargetUnit();
        if (!target || !target->IsAlive() || !caster->IsValidAttackTarget(target))
            return;
        AuraEffect const* chance = caster->GetAuraEffect(BalanceStarTalents::StarCascade, EFFECT_0);
        if (!chance || !roll_chance(chance->GetAmountAsInt()))
            return;
        caster->CastSpell(target, BalanceStarTalents::Starsurge, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringSpell = GetSpell(),
            .CustomArg = BalanceStarTalents::StarCascadeTag
        });
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_dru_star_cascade::HandleAfterCast);
    }
};

// 78674 - Starsurge: the Starsurge Star Cascade 1271206 launches deals its effect 2 percent of the damage.
class spell_dru_star_cascade_starsurge : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { BalanceStarTalents::StarCascade, EFFECT_2 } });
    }

    bool Load() override
    {
        std::any const& arg = GetSpell()->m_customArg;
        uint32 const* tag = std::any_cast<uint32>(&arg);
        return tag && *tag == BalanceStarTalents::StarCascadeTag;
    }

    void CalculateDamage(SpellEffectInfo const& /*effectInfo*/, Unit* /*victim*/, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
    {
        if (AuraEffect const* effectiveness = GetCaster()->GetAuraEffect(BalanceStarTalents::StarCascade, EFFECT_2))
            pctMod *= effectiveness->GetAmountAsInt() / 100.0f;
    }

    void Register() override
    {
        CalcDamage += SpellCalcDamageFn(spell_dru_star_cascade_starsurge::CalculateDamage);
    }
};

// 78674 - Starsurge, 191034 - Starfall: Hail of Stars 469004 - a free Starsurge or Starfall (no Astral Power spent)
// grants Solstice 343648 for the talent's effect 0 milliseconds.
class spell_dru_hail_of_stars : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { BalanceStarTalents::HailOfStars, EFFECT_0 } })
            && ValidateSpellInfo({ BalanceStarTalents::Solstice });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(BalanceStarTalents::HailOfStars);
    }

    void HandleAfterCast() const
    {
        bool const free = GetSpell()->IsTriggered() || std::none_of(GetSpell()->GetPowerCost().begin(), GetSpell()->GetPowerCost().end(),
            [](SpellPowerCost const& cost) { return cost.Power == POWER_LUNAR_POWER && cost.Amount > 0; });
        if (!free)
            return;

        Unit* caster = GetCaster();
        AuraEffect const* hail = caster->GetAuraEffect(BalanceStarTalents::HailOfStars, EFFECT_0);
        if (!hail)
            return;
        int32 const duration = hail->GetAmountAsInt();
        if (Aura* solstice = caster->GetAura(BalanceStarTalents::Solstice, caster->GetGUID()))
        {
            if (solstice->GetDuration() < duration)
            {
                solstice->SetMaxDuration(std::max(solstice->GetMaxDuration(), duration));
                solstice->SetDuration(duration);
            }
            return;
        }
        // The Solstice Hail of Stars grants is the talent's: Shooting Stars fall Solstice 343647 effect 0 percent more often
        // (the aura's own effect 0 is 0 in the spell data; the Eclipse proc passes the talent's value the same way).
        caster->CastSpell(caster, BalanceStarTalents::Solstice, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringSpell = GetSpell(),
            .SpellValueOverrides = { { SPELLVALUE_DURATION, duration }, { SPELLVALUE_BASE_POINT0, SolsticeValue() } }
        });
        TC_LOG_DEBUG("spells", "Hail of Stars: {} free {} grants Solstice for {} ms", caster->GetName(), GetSpellInfo()->Id, duration);
    }

    static SpellEffectValue SolsticeValue()
    {
        SpellInfo const* talent = sSpellMgr->GetSpellInfo(BalanceStarTalents::SolsticeTalent, DIFFICULTY_NONE);
        return talent && talent->GetEffects().size() > EFFECT_0 ? SpellEffectValue(talent->GetEffect(EFFECT_0).BasePoints) : SpellEffectValue(0);
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_dru_hail_of_stars::HandleAfterCast);
    }
};

// 78674 - Starsurge, 191034 - Starfall: Harmony of the Heavens 450558 raises the current Eclipse's Arcane or Nature
// damage bonus (its effects 0 and 1) by the talent's effect 0 percent per cast, up to effect 1 percent above the base.
class spell_dru_harmony_of_the_heavens : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { BalanceStarTalents::HarmonyOfTheHeavens, EFFECT_1 } });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(BalanceStarTalents::HarmonyOfTheHeavens);
    }

    void HandleAfterCast() const
    {
        Unit* caster = GetCaster();
        AuraEffect const* step = caster->GetAuraEffect(BalanceStarTalents::HarmonyOfTheHeavens, EFFECT_0);
        AuraEffect const* cap = caster->GetAuraEffect(BalanceStarTalents::HarmonyOfTheHeavens, EFFECT_1);
        if (!step || !cap)
            return;
        for (uint32 eclipseId : { SPELL_DRUID_ECLIPSE_SOLAR_AURA, SPELL_DRUID_ECLIPSE_LUNAR_AURA })
        {
            Aura* eclipse = caster->GetAura(eclipseId, caster->GetGUID());
            if (!eclipse)
                continue;
            for (SpellEffIndex effIndex : { EFFECT_0, EFFECT_1 })
            {
                AuraEffect* bonus = eclipse->GetEffect(effIndex);
                if (!bonus)
                    continue;
                int32 const maxAmount = int32(bonus->GetBaseAmount()) + cap->GetAmountAsInt();
                int32 const amount = std::min(bonus->GetAmountAsInt() + step->GetAmountAsInt(), maxAmount);
                if (amount > bonus->GetAmountAsInt())
                    bonus->ChangeAmount(amount);
            }
        }
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_dru_harmony_of_the_heavens::HandleAfterCast);
    }
};

// 194153 - Starfire: the enemies around the target take effect 2 percent of the target's damage, and Lunar Calling's
// bonus 429523 (effect 0) raises the primary target's damage only ("$m1*$m3/100)/(1+$429523s1/100)" in its tooltip).
class spell_dru_starfire_secondary : public SpellScript
{
    static constexpr uint32 LunarCalling = 429523;

    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_2 }, { LunarCalling, EFFECT_0 } });
    }

    void HandleDamage(SpellEffectInfo const& /*spellEffectInfo*/, Unit const* victim, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
    {
        if (!victim || victim == GetExplTargetUnit())
            return;

        float multiplier = GetEffectInfo(EFFECT_2).CalcValue(GetCaster()) / 100.0f;
        if (AuraEffect const* lunarCalling = GetCaster()->GetAuraEffect(LunarCalling, EFFECT_0))
            multiplier /= 1.0f + lunarCalling->GetAmount() / 100.0f;
        pctMod *= multiplier;
    }

    void Register() override
    {
        CalcDamage += SpellCalcDamageFn(spell_dru_starfire_secondary::HandleDamage);
    }
};

// 194153 - Starfire, 190984 - Wrath: casting Starfire turns the Eclipse button to Lunar Eclipse, Wrath back to Solar
class spell_dru_eclipse_mode : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ BalanceEclipse::LunarOverride });
    }

    bool Load() override
    {
        return GetCaster()->HasSpell(BalanceEclipse::SolarEclipse);
    }

    void HandleAfterCast() const
    {
        Unit* caster = GetCaster();
        if (GetSpellInfo()->Id == BalanceEclipse::Starfire)
        {
            if (!caster->HasAura(BalanceEclipse::LunarOverride))
                caster->CastSpell(caster, BalanceEclipse::LunarOverride, TRIGGERED_FULL_MASK);
        }
        else
            caster->RemoveAurasDueToSpell(BalanceEclipse::LunarOverride);
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_dru_eclipse_mode::HandleAfterCast);
    }
};

// 16974 - Predatory Swiftness
// a finishing move has effect 2 percent per combo point it spent to grant 69369 (the next Regrowth or Entangling Roots instant,
// free and castable in all forms); one roll per cast, not per enemy a Primal Wrath hits
class spell_dru_predatory_swiftness : public AuraScript
{
    static constexpr uint32 PredatorySwiftnessBuff = 69369;

    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ PredatorySwiftnessBuff }) && ValidateSpellEffect({ { spellInfo->Id, EFFECT_2 } });
    }

    bool CheckProc(ProcEventInfo& eventInfo)
    {
        Spell const* procSpell = eventInfo.GetProcSpell();
        if (!procSpell || procSpell->m_castId == _lastCastId)
            return false;

        int32 const comboPoints = GetFinisherComboPoints(procSpell);
        if (comboPoints <= 0)
            return false;

        _lastCastId = procSpell->m_castId;
        AuraEffect const* chance = GetEffect(EFFECT_2);
        return chance && roll_chance(float(chance->GetAmount() * comboPoints));
    }

    void HandleProc(ProcEventInfo& /*eventInfo*/) const
    {
        GetTarget()->CastSpell(GetTarget(), PredatorySwiftnessBuff, CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK });
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_dru_predatory_swiftness::CheckProc);
        OnProc += AuraProcFn(spell_dru_predatory_swiftness::HandleProc);
    }

    ObjectGuid _lastCastId;
};

// 474678 - Aessina's Renewal
// effect 0 heals with 474683 only when a hit deals more than effect 1 percent of the druid's maximum health (the internal
// cooldown is the aura's proc recovery)
class spell_dru_aessinas_renewal : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_1 } });
    }

    bool CheckProc(AuraEffect const* /*aurEff*/, ProcEventInfo& eventInfo) const
    {
        DamageInfo const* damageInfo = eventInfo.GetDamageInfo();
        if (!damageInfo || !damageInfo->GetDamage())
            return false;

        Unit const* target = GetTarget();
        SpellEffectValue const threshold = GetSpellInfo()->GetEffect(EFFECT_1).CalcValue(target);
        return double(damageInfo->GetDamage()) > double(target->GetMaxHealth()) * threshold / 100.0;
    }

    void Register() override
    {
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_dru_aessinas_renewal::CheckProc, EFFECT_0, SPELL_AURA_PROC_TRIGGER_SPELL);
    }
};

// 22842 - Frenzied Regeneration
// Fount of Strength 441675: the druid's maximum health is raised by its effect 2 percent while Frenzied Regeneration lasts;
// the health percent is kept, as the core's maximum health percent aura does
class spell_dru_frenzied_regeneration_fount_of_strength : public AuraScript
{
    static constexpr uint32 FountOfStrength = 441675;

    void HandleApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        Unit* target = GetTarget();
        AuraEffect const* fount = target->GetAuraEffect(FountOfStrength, EFFECT_2);
        if (!fount || fount->GetAmount() <= 0)
            return;

        float const healthPct = target->GetHealthPct();
        target->ApplyStatPctModifier(UNIT_MOD_HEALTH, TOTAL_PCT, float(fount->GetAmount()));
        _applied = true;
        if (target->IsAlive())
            target->SetHealth(std::max<uint64>(CalculatePct(target->GetMaxHealth(), healthPct), 1));
    }

    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (!_applied)
            return;

        _applied = false;
        Unit* target = GetTarget();
        float const healthPct = target->GetHealthPct();
        target->SetStatPctModifier(UNIT_MOD_HEALTH, TOTAL_PCT, target->GetTotalAuraMultiplier(SPELL_AURA_MOD_INCREASE_HEALTH_PERCENT)
            * target->GetTotalAuraMultiplier(SPELL_AURA_MOD_INCREASE_HEALTH_PERCENT2));
        if (target->IsAlive())
            target->SetHealth(std::max<uint64>(CalculatePct(target->GetMaxHealth(), healthPct), 1));
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_dru_frenzied_regeneration_fount_of_strength::HandleApply, EFFECT_0, SPELL_AURA_OBS_MOD_HEALTH, AURA_EFFECT_HANDLE_REAL);
        AfterEffectRemove += AuraEffectRemoveFn(spell_dru_frenzied_regeneration_fount_of_strength::HandleRemove, EFFECT_0, SPELL_AURA_OBS_MOD_HEALTH, AURA_EFFECT_HANDLE_REAL);
    }

    bool _applied = false;
};

// 5487 - Bear Form
// Wildshape Mastery 441678: entering Bear Form grants 441686; leaving it for Cat Form grants 441685 with its effect 0 percent of
// Bear Form's armor (5487 effect 2) and Stamina (1178 effect 1) bonuses
class spell_dru_bear_form_wildshape_mastery : public AuraScript
{
    static constexpr uint32 WildshapeMastery = 441678;
    static constexpr uint32 WildshapeMasteryCat = 441685;
    static constexpr uint32 WildshapeMasteryBear = 441686;
    static constexpr uint32 BearFormPassive = 1178;

    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ WildshapeMasteryBear }) && ValidateSpellEffect({ { WildshapeMasteryCat, EFFECT_2 },
            { BearFormPassive, EFFECT_1 }, { spellInfo->Id, EFFECT_2 } });
    }

    void HandleApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/) const
    {
        Unit* target = GetTarget();
        if (target->HasAura(WildshapeMastery))
            target->CastSpell(target, WildshapeMasteryBear, CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK });
    }

    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/) const
    {
        Unit* target = GetTarget();
        if (GetTargetApplication()->GetRemoveMode() == AURA_REMOVE_BY_DEATH || !target->HasAura(WildshapeMastery))
            return;

        Unit::AuraEffectList const& shapeshifts = target->GetAuraEffectsByType(SPELL_AURA_MOD_SHAPESHIFT);
        if (std::ranges::none_of(shapeshifts, [](AuraEffect const* shapeshift) { return shapeshift->GetMiscValue() == FORM_CAT_FORM; }))
            return;

        SpellInfo const* retain = sSpellMgr->AssertSpellInfo(WildshapeMasteryCat, DIFFICULTY_NONE);
        double const share = retain->GetEffect(EFFECT_0).CalcValue(target) / 100.0;
        SpellEffectValue const armor = GetSpellInfo()->GetEffect(EFFECT_2).CalcValue(target) * share;
        SpellEffectValue const stamina = sSpellMgr->AssertSpellInfo(BearFormPassive, DIFFICULTY_NONE)->GetEffect(EFFECT_1).CalcValue(target) * share;
        target->CastSpell(target, WildshapeMasteryCat, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .SpellValueOverrides = { { SPELLVALUE_BASE_POINT1, armor }, { SPELLVALUE_BASE_POINT2, stamina } }
        });
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_dru_bear_form_wildshape_mastery::HandleApply, EFFECT_0, SPELL_AURA_MOD_SHAPESHIFT, AURA_EFFECT_HANDLE_REAL);
        AfterEffectRemove += AuraEffectRemoveFn(spell_dru_bear_form_wildshape_mastery::HandleRemove, EFFECT_0, SPELL_AURA_MOD_SHAPESHIFT, AURA_EFFECT_HANDLE_REAL);
    }
};

// 441686 - Wildshape Mastery
// the druid heals for effect 0 percent of the damage taken over 441688's duration; a new hit adds to the heal a running 441688
// has left
class spell_dru_wildshape_mastery_bear : public AuraScript
{
    static constexpr uint32 WildshapeMasteryHeal = 441688;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { WildshapeMasteryHeal, EFFECT_0 } });
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo& eventInfo) const
    {
        DamageInfo const* damageInfo = eventInfo.GetDamageInfo();
        if (!damageInfo || !damageInfo->GetDamage())
            return;

        Unit* target = GetTarget();
        SpellInfo const* healInfo = sSpellMgr->AssertSpellInfo(WildshapeMasteryHeal, DIFFICULTY_NONE);
        int32 const period = healInfo->GetEffect(EFFECT_0).ApplyAuraPeriod;
        int32 const ticks = period > 0 ? std::max(healInfo->GetDuration() / period, 1) : 1;
        // 441688 is a rolling periodic aura: it carries what a running copy has left by itself
        double const total = CalculatePct(double(damageInfo->GetDamage()), aurEff->GetAmount());

        target->CastSpell(target, WildshapeMasteryHeal, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringAura = aurEff,
            .SpellValueOverrides = { { SPELLVALUE_BASE_POINT0, SpellEffectValue(total / ticks) } }
        });
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_dru_wildshape_mastery_bear::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 274838 - Feral Frenzy
// the bleed of a strike of Heart of the Wild's Cat Form Feral Frenzy 1261868 ticks for Heart of the Wild 1261867 effect 1 percent. The
// multiplier is set as the strike's amount is calculated, so that the damage the next strike carries over (the bleed is a rolling
// periodic) has it too
class spell_dru_feral_frenzy_bleed : public AuraScript
{
    static constexpr uint32 HeartOfTheWild = 1261867;
    static constexpr uint32 HeartOfTheWildCat = 1261868;

public:
    void SetMultiplier(float multiplier) { _multiplier = multiplier; }

private:
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { HeartOfTheWild, EFFECT_1 } }) && ValidateSpellInfo({ HeartOfTheWildCat });
    }

    void CalculateAmount(AuraEffect const* /*aurEff*/, SpellEffectValue& /*amount*/, bool& /*canBeRecalculated*/)
    {
        Unit* caster = GetCaster();
        if (caster && caster->HasAura(HeartOfTheWildCat))
            _multiplier = float(sSpellMgr->AssertSpellInfo(HeartOfTheWild, DIFFICULTY_NONE)->GetEffect(EFFECT_1).CalcValue(caster) / 100.0);
    }

    void CalculateDamage(AuraEffect const* /*aurEff*/, Unit* /*victim*/, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
    {
        pctMod *= _multiplier;
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_dru_feral_frenzy_bleed::CalculateAmount, EFFECT_1, SPELL_AURA_PERIODIC_DAMAGE);
        DoEffectCalcDamageAndHealing += AuraEffectCalcDamageFn(spell_dru_feral_frenzy_bleed::CalculateDamage, EFFECT_1, SPELL_AURA_PERIODIC_DAMAGE);
    }

    float _multiplier = 1.0f;
};

// a strike of Heart of the Wild's Cat Form Feral Frenzy deals its hit times the multiplier it was cast with
class spell_dru_feral_frenzy_strike : public SpellScript
{
    float Multiplier() const
    {
        if (float const* multiplier = std::any_cast<float>(&GetSpell()->m_customArg))
            return *multiplier;
        return 1.0f;
    }

    void CalculateDamage(SpellEffectInfo const& /*spellEffectInfo*/, Unit* /*victim*/, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
    {
        pctMod *= Multiplier();
    }

    void HandleAfterHit() const
    {
        if (Aura* aura = GetHitAura())
            if (spell_dru_feral_frenzy_bleed* bleed = aura->GetScript<spell_dru_feral_frenzy_bleed>())
                bleed->SetMultiplier(Multiplier());
    }

    void Register() override
    {
        CalcDamage += SpellCalcDamageFn(spell_dru_feral_frenzy_strike::CalculateDamage);
        AfterHit += SpellHitFn(spell_dru_feral_frenzy_strike::HandleAfterHit);
    }
};

// 5221 - Shred
// Pouncing Strikes 390772: a Shred cast from stealth deals effect 2 percent more damage, has double the critical strike chance and
// generates Improved Shred 343232's effect 0 more combo points
class spell_dru_shred_pouncing_strikes : public SpellScript
{
    static constexpr uint32 PouncingStrikes = 390772;
    static constexpr uint32 ImprovedShred = 343232;

    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_2 }, { ImprovedShred, EFFECT_0 } });
    }

    bool Load() override
    {
        _stealthed = GetCaster()->HasStealthAura() && GetCaster()->HasAura(PouncingStrikes);
        return true;
    }

    void CalculateDamage(SpellEffectInfo const& /*spellEffectInfo*/, Unit* /*victim*/, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
    {
        if (_stealthed)
            AddPct(pctMod, GetEffectInfo(EFFECT_2).CalcValue(GetCaster()));
    }

    void CalcCritChance(Unit const* /*victim*/, float& critChance) const
    {
        if (_stealthed)
            critChance *= 2.0f;
    }

    void HandleAfterHit() const
    {
        if (!_stealthed || GetHitUnit() != GetExplTargetUnit())
            return;

        Unit* caster = GetCaster();
        SpellInfo const* improvedShred = sSpellMgr->AssertSpellInfo(ImprovedShred, DIFFICULTY_NONE);
        caster->EnergizeBySpell(caster, GetSpellInfo(), int32(improvedShred->GetEffect(EFFECT_0).CalcValue(caster)), POWER_COMBO_POINTS);
    }

    void Register() override
    {
        CalcDamage += SpellCalcDamageFn(spell_dru_shred_pouncing_strikes::CalculateDamage);
        OnCalcCritChance += SpellOnCalcCritChanceFn(spell_dru_shred_pouncing_strikes::CalcCritChance);
        AfterHit += SpellHitFn(spell_dru_shred_pouncing_strikes::HandleAfterHit);
    }

    bool _stealthed = false;
};

// Feral 12.1 class set 2pc 1296605: when Incarnation: Avatar of Ashamane 102543 (or Berserk 106951) ends, Halazzi's Fury
// 1301600 lasts effect 0 milliseconds (effect 1 with Ashamane's Guidance 391548) per combo point spent while it was up.
enum FeralClassSet121
{
    SPELL_DRUID_FERAL_12_1_2PC      = 1296605,
    SPELL_DRUID_HALAZZIS_FURY       = 1301600,
    SPELL_DRUID_ASHAMANES_GUIDANCE  = 391548
};

class spell_dru_feral_12_1_2pc : public AuraScript
{
public:
    int32 TakeSpent()
    {
        return std::exchange(_spent, 0);
    }

    void Reset()
    {
        _spent = 0;
    }

private:
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ SPELL_DRUID_HALAZZIS_FURY }) && ValidateSpellEffect({ { spellInfo->Id, EFFECT_1 } });
    }

    // counts, never procs: the combo points a finisher spends while Incarnation or Berserk is up
    bool CheckProc(ProcEventInfo& eventInfo)
    {
        Unit* druid = GetTarget();
        if (!druid->HasAura(SPELL_DRUID_INCARNATION_KING_OF_THE_JUNGLE) && !druid->HasAura(SPELL_DRUID_BERSERK_CAT))
            return false;
        if (Spell const* procSpell = eventInfo.GetProcSpell())
            _spent += GetFinisherComboPoints(procSpell);
        return false;
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_dru_feral_12_1_2pc::CheckProc);
    }

    int32 _spent = 0;
};

// 102543 - Incarnation: Avatar of Ashamane, 106951 - Berserk: the 12.1 2pc counts from the start and grants Halazzi's Fury
// at the end
class spell_dru_feral_12_1_2pc_cooldown : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_DRUID_FERAL_12_1_2PC, EFFECT_1 } }) && ValidateSpellInfo({ SPELL_DRUID_HALAZZIS_FURY });
    }

    spell_dru_feral_12_1_2pc* SetScript() const
    {
        Aura* set = GetTarget()->GetAura(SPELL_DRUID_FERAL_12_1_2PC);
        return set ? set->GetScript<spell_dru_feral_12_1_2pc>() : nullptr;
    }

    void HandleApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/) const
    {
        if (spell_dru_feral_12_1_2pc* set = SetScript())
            set->Reset();
    }

    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/) const
    {
        Unit* druid = GetTarget();
        spell_dru_feral_12_1_2pc* set = SetScript();
        if (!set)
            return;
        int32 const spent = set->TakeSpent();
        if (spent <= 0)
            return;

        SpellInfo const* setInfo = sSpellMgr->AssertSpellInfo(SPELL_DRUID_FERAL_12_1_2PC, DIFFICULTY_NONE);
        bool const guidance = druid->HasSpell(SPELL_DRUID_INCARNATION_KING_OF_THE_JUNGLE) && druid->HasSpell(SPELL_DRUID_ASHAMANES_GUIDANCE);
        int32 const perPoint = setInfo->GetEffect(guidance ? EFFECT_1 : EFFECT_0).CalcValue(druid);
        int32 const duration = spent * perPoint;
        druid->CastSpell(druid, SPELL_DRUID_HALAZZIS_FURY, CastSpellExtraArgs(TRIGGERED_FULL_MASK)
            .AddSpellMod(SPELLVALUE_DURATION, duration));
        TC_LOG_DEBUG("spells.druid", "Feral 12.1 2pc: {} {} ended, {} combo points spent -> Halazzi's Fury {} ms", druid->GetName(),
            GetId(), spent, duration);
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_dru_feral_12_1_2pc_cooldown::HandleApply, EFFECT_0, SPELL_AURA_ANY, AURA_EFFECT_HANDLE_REAL);
        AfterEffectRemove += AuraEffectRemoveFn(spell_dru_feral_12_1_2pc_cooldown::HandleRemove, EFFECT_0, SPELL_AURA_ANY, AURA_EFFECT_HANDLE_REAL);
    }
};

enum DruidNaturesCureSpells
{
    SPELL_DRUID_IMPROVED_NATURES_CURE = 392378
};

// 88423 - Nature's Cure: its Curse and Poison dispel effects carry no points; Improved Nature's Cure (392378, a dummy aura) gives them the
// cure's full dispel count
class spell_dru_natures_cure : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DRUID_IMPROVED_NATURES_CURE });
    }

    void CompleteDispel(SpellEffIndex /*effIndex*/)
    {
        if (GetEffectValue() <= 0.0 && GetCaster()->HasAura(SPELL_DRUID_IMPROVED_NATURES_CURE))
            SetEffectValue(100.0);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_dru_natures_cure::CompleteDispel, EFFECT_ALL, SPELL_EFFECT_DISPEL);
    }
};

// 441845 - Strike for the Heart
// effect 5's heal 458724 belongs to the Guardian half of the talent ("Mangle heals you"); spell_proc limits it to Mangle
class spell_dru_strike_for_the_heart : public AuraScript
{
    bool CheckProc(AuraEffect const* /*aurEff*/, ProcEventInfo& /*eventInfo*/) const
    {
        Player const* druid = GetTarget()->ToPlayer();
        return druid && druid->GetPrimarySpecialization() == ChrSpecialization::DruidGuardian;
    }

    void Register() override
    {
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_dru_strike_for_the_heart::CheckProc, EFFECT_5, SPELL_AURA_PROC_TRIGGER_SPELL);
    }
};

// 377842 - Ursine Vigor
// passes its percentage to both effects of 393903 (maximum health and armor); the default handling fills only the first
class spell_dru_ursine_vigor : public AuraScript
{
    static constexpr uint32 UrsineVigorBuff = 393903;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { UrsineVigorBuff, EFFECT_1 } });
    }

    void HandleProc(AuraEffect* aurEff, ProcEventInfo& /*eventInfo*/)
    {
        PreventDefaultAction();
        GetTarget()->CastSpell(GetTarget(), UrsineVigorBuff, CastSpellExtraArgs(aurEff)
            .AddSpellMod(SPELLVALUE_BASE_POINT0, aurEff->GetAmount())
            .AddSpellMod(SPELLVALUE_BASE_POINT1, aurEff->GetAmount()));
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_dru_ursine_vigor::HandleProc, EFFECT_0, SPELL_AURA_PROC_TRIGGER_SPELL_WITH_VALUE);
    }
};

// 391881 - Apex Predator's Craving
// effect 0 is the chance per Rip tick in tenths of a percent, divided by the number of enemies bleeding from the druid's Rip to
// the power of effect 1 percent (SimulationCraft rip_t::tick). An enemy counts while its last tick is younger than Rip's period.
class spell_dru_apex_predators_craving : public AuraScript
{
    static constexpr Milliseconds RipPeriod = 2500ms;

    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_1 } });
    }

    bool CheckProc(AuraEffect const* aurEff, ProcEventInfo& eventInfo)
    {
        Unit const* bleeding = eventInfo.GetActionTarget();
        AuraEffect const* exponent = GetEffect(EFFECT_1);
        if (!bleeding || !exponent)
            return false;

        TimePoint const now = GameTime::Now();
        _lastTicks[bleeding->GetGUID()] = now;
        std::erase_if(_lastTicks, [now](auto const& tick) { return now - tick.second > RipPeriod; });
        return roll_chance(float(aurEff->GetAmount() / 10.0 / std::pow(double(_lastTicks.size()), exponent->GetAmount() / 100.0)));
    }

    void Register() override
    {
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_dru_apex_predators_craving::CheckProc, EFFECT_0, SPELL_AURA_PROC_TRIGGER_SPELL);
    }

    std::unordered_map<ObjectGuid, TimePoint> _lastTicks;
};

void AddSC_druid_spell_scripts()
{
    RegisterSpellScript(spell_dru_strike_for_the_heart);
    RegisterSpellScript(spell_dru_heart_of_the_wild);
    RegisterSpellScript(spell_dru_fluid_form);
    RegisterSpellScript(spell_dru_ursine_vigor);
    RegisterSpellScript(spell_dru_apex_predators_craving);
    RegisterSpellScript(spell_dru_natures_cure);
    RegisterSpellScript(spell_dru_feral_12_1_2pc);
    RegisterSpellScript(spell_dru_feral_12_1_2pc_cooldown);
    RegisterSpellScript(spell_dru_eclipse_activate);
    RegisterSpellScript(spell_dru_eclipse_mode);
    RegisterSpellScript(spell_dru_abundance);
    RegisterSpellScript(spell_dru_astral_communion_celestial_alignment);
    RegisterSpellScript(spell_dru_astral_smolder);
    RegisterSpellScript(spell_dru_barkskin);
    RegisterSpellScript(spell_dru_berserk);
    RegisterSpellScript(spell_dru_brambles);
    RegisterSpellScript(spell_dru_bristling_fur);
    RegisterSpellScript(spell_dru_cat_form);
    RegisterSpellScript(spell_dru_celestial_alignment);
    RegisterSpellScript(spell_dru_convoke_the_spirits);
    RegisterSpellScript(spell_dru_cultivation);
    RegisterSpellScript(spell_dru_dash);
    RegisterSpellScript(spell_dru_dream_of_cenarius_guardian);
    RegisterSpellScript(spell_dru_earthwarden);
    RegisterSpellScript(spell_dru_eclipse_aura);
    RegisterSpellScript(spell_dru_eclipse_tier_set);
    RegisterSpellScript(spell_dru_akilzons_clarity);
    RegisterSpellScript(spell_dru_starfall_tier_set);
    RegisterSpellAndAuraScriptPair(spell_dru_starfall_overlap, spell_dru_starfall_overlap_aura);
    RegisterSpellScript(spell_dru_starfall_overlap_damage);
    RegisterSpellScript(spell_dru_eclipse_dummy);
    RegisterSpellScript(spell_dru_eclipse_ooc);
    RegisterSpellScript(spell_dru_efflorescence);
    RegisterSpellScript(spell_dru_efflorescence_dummy);
    RegisterSpellScript(spell_dru_efflorescence_heal);
    RegisterSpellScript(spell_dru_elunes_favored);
    RegisterSpellScript(spell_dru_bear_form_rage);
    RegisterSpellScript(spell_dru_bear_form_talent_buffs);
    RegisterSpellScript(spell_dru_elunes_favored_proc);
    RegisterSpellScript(spell_dru_embrace_of_the_dream);
    RegisterSpellScript(spell_dru_embrace_of_the_dream_effect);
    RegisterSpellAndAuraScriptPair(spell_dru_entangling_roots, spell_dru_entangling_roots_aura);
    RegisterSpellScript(spell_dru_ferocious_bite);
    RegisterSpellScript(spell_dru_spec_split_passive);
    RegisterSpellScript(spell_dru_ferocious_bite_talents);
    RegisterSpellScript(spell_dru_unseen_attack);
    RegisterSpellScript(spell_dru_tigers_fury_stalking_predator);
    RegisterSpellScript(spell_dru_stalking_predator_consume);
    RegisterSpellScript(spell_dru_no_proc);
    RegisterSpellScript(spell_dru_tigers_tenacity);
    RegisterSpellScript(spell_dru_tigers_tenacity_finisher);
    RegisterSpellScript(spell_dru_rip_and_tear);
    RegisterSpellScript(spell_dru_tear);
    RegisterSpellScript(spell_dru_double_clawed_rake);
    RegisterSpellScript(spell_dru_mark_of_the_wild_gift);
    RegisterSpellScript(spell_dru_well_honed_instincts);
    RegisterSpellScript(spell_dru_predatory_swiftness);
    RegisterSpellScript(spell_dru_aessinas_renewal);
    RegisterSpellScript(spell_dru_frenzied_regeneration_fount_of_strength);
    RegisterSpellScript(spell_dru_bear_form_wildshape_mastery);
    RegisterSpellScript(spell_dru_wildshape_mastery_bear);
    RegisterSpellAndAuraScriptPair(spell_dru_feral_frenzy_strike, spell_dru_feral_frenzy_bleed);
    RegisterSpellScript(spell_dru_shred_pouncing_strikes);
    RegisterSpellScript(spell_dru_frantic_frenzy);
    RegisterSpellScript(spell_dru_tooltip_bleed_copy);
    RegisterSpellAndAuraScriptPair(spell_dru_feral_frenzy, spell_dru_feral_frenzy_aura);
    RegisterSpellScript(spell_dru_ravage);
    RegisterSpellScript(spell_dru_ravage_consume);
    RegisterSpellScript(spell_dru_primal_wrath);
    RegisterSpellScript(spell_dru_soul_of_the_forest_cat);
    RegisterSpellScript(spell_dru_berserk_combo_generator);
    RegisterSpellScript(spell_dru_primal_fury);
    RegisterSpellScript(spell_dru_killing_strikes);
    RegisterSpellScript(spell_dru_tigers_fury_killing_strikes);
    RegisterSpellScript(spell_dru_finisher_chance_per_combo_point);
    RegisterSpellScript(spell_dru_claw_rampage);
    RegisterSpellScript(spell_dru_ferocious_bite_secondary);
    RegisterSpellScript(spell_dru_rampant_ferocity);
    RegisterSpellScript(spell_dru_ravage_dreadful_wound);
    RegisterSpellScript(spell_dru_ravage_arc);
    RegisterSpellScript(spell_dru_aggravate_wounds);
    RegisterSpellScript(spell_dru_twin_claw);
    RegisterSpellScript(spell_dru_predator_haste_damage);
    RegisterSpellScript(spell_dru_tigers_fury_bleed_snapshot);
    RegisterSpellScript(spell_dru_dreadful_wound_exacerbate);
    RegisterSpellScript(spell_dru_overflowing_power_store);
    RegisterSpellScript(spell_dru_flower_walk);
    RegisterSpellScript(spell_dru_flower_walk_heal);
    RegisterSpellScript(spell_dru_forms_trinket);
    RegisterSpellScript(spell_dru_galactic_guardian);
    RegisterSpellScript(spell_dru_wild_guardian);
    RegisterSpellScript(spell_dru_wild_guardian_vicious_brambles);
    RegisterSpellScript(spell_dru_wild_guardian_cast);
    RegisterSpellScript(spell_dru_berserk_extension);
    RegisterSpellScript(spell_dru_thrash_guardian_procs);
    RegisterSpellScript(spell_dru_star_cascade_guardian_starsurge);
    RegisterSpellScript(spell_dru_rampant_thorn_driver);
    RegisterSpellScript(spell_dru_rampant_thorn);
    RegisterSpellScript(spell_dru_blood_frenzy);
    RegisterSpellScript(spell_dru_bear_form_melee_rage);
    RegisterSpellScript(spell_dru_ursocs_guidance);
    RegisterSpellScript(spell_dru_boundless_moonlight);
    RegisterSpellScript(spell_dru_dream_guide);
    RegisterSpellScript(spell_dru_persistence);
    RegisterSpellScript(spell_dru_persistence_buff);
    RegisterSpellScript(spell_dru_talent_effects);
    RegisterSpellScript(spell_dru_fury_of_nature);
    RegisterSpellScript(spell_dru_bear_form_talent_change);
    RegisterSpellScript(spell_dru_ironfur_gift);
    RegisterSpellScript(spell_dru_guardian_running_shield);
    RegisterSpellScript(spell_dru_frenzied_regeneration_guardian);
    RegisterSpellAndAuraScriptPair(spell_dru_dream_guide_regrowth, spell_dru_dream_guide_regrowth_aura);
    RegisterSpellScript(spell_dru_wild_guardian_spirit_attack);
    RegisterSpellScript(spell_dru_after_the_wildfire);
    RegisterSpellScript(spell_dru_after_the_wildfire_heal);
    RegisterSpellScript(spell_dru_natures_guardian);
    RegisterSpellScript(spell_dru_atmospheric_exposure);
    RegisterSpellScript(spell_dru_the_light_of_elune);
    RegisterSpellScript(spell_dru_galactic_guardian_buff);
    RegisterSpellScript(spell_dru_galactic_guardian_moonfire);
    RegisterSpellScript(spell_dru_germination);
    RegisterSpellScript(spell_dru_glyph_of_stars);
    RegisterSpellScript(spell_dru_gore);
    RegisterSpellScript(spell_dru_guardian_of_elune_healing);
    RegisterSpellScript(spell_dru_incapacitating_roar);
    RegisterSpellScript(spell_dru_incarnation);
    RegisterSpellScript(spell_dru_incarnation_tree_of_life);
    RegisterSpellScript(spell_dru_innervate);
    RegisterSpellScript(spell_dru_item_t6_trinket);
    RegisterSpellScript(spell_dru_lifebloom);
    RegisterSpellScript(spell_dru_lifebloom_refresh);
    RegisterSpellScript(spell_dru_tranquility_aura);
    RegisterSpellScript(spell_dru_lifebloom_bloom_everbloom);
    RegisterSpellScript(spell_dru_grove_guardians);
    RegisterSpellScript(spell_dru_dream_bloom);
    RegisterSpellScript(spell_dru_grove_single_heal);
    RegisterSpellScript(spell_dru_sylvan_beckoning);
    RegisterSpellScript(spell_dru_dryad_tranquility);
    RegisterSpellScript(spell_dru_cenarius_might);
    RegisterCreatureAI(npc_dru_grove_guardian);
    RegisterCreatureAI(npc_dru_sylvan_dryad);
    RegisterSpellScript(spell_dru_thriving_growth);
    RegisterSpellScript(spell_dru_symbiotic_blooms);
    RegisterSpellScript(spell_dru_bursting_growth_heal);
    RegisterSpellScript(spell_dru_rejuvenation_bursting_growth);
    RegisterSpellScript(spell_dru_swiftmend_blooms);
    RegisterSpellScript(spell_dru_wild_growth_implant);
    RegisterAreaTriggerAI(at_dru_lunar_beam);
    RegisterAreaTriggerAI(at_dru_ursols_vortex);
    RegisterSpellScript(spell_dru_lunar_beam_damage);
    RegisterSpellScript(spell_dru_fury_of_elune_damage);
    RegisterAreaTriggerAI(at_dru_fury_of_elune);
    RegisterSpellScript(spell_dru_ascendant_stars_grant);
    RegisterSpellScript(spell_dru_ascendant_stars_spend);
    RegisterSpellScript(spell_dru_ascendant_fires_spend);
    RegisterSpellScript(spell_dru_ascendant_eclipses_bolt);
    RegisterSpellScript(spell_dru_ascendant_eclipses_smolder);
    RegisterSpellScript(spell_dru_starlord);
    RegisterSpellScript(spell_dru_touch_the_cosmos);
    RegisterSpellScript(spell_dru_touch_the_cosmos_spend);
    RegisterSpellScript(spell_dru_star_cascade);
    RegisterSpellScript(spell_dru_starfire_secondary);
    RegisterSpellScript(spell_dru_star_cascade_starsurge);
    RegisterSpellScript(spell_dru_hail_of_stars);
    RegisterSpellScript(spell_dru_harmony_of_the_heavens);
    RegisterSpellScript(spell_dru_balance_of_all_things);
    RegisterSpellScript(spell_dru_lunar_inspiration);
    RegisterSpellScript(spell_dru_lunation);
    RegisterSpellScript(spell_dru_lunar_wrath);
    RegisterSpellScript(spell_dru_luxuriant_soil);
    RegisterSpellScript(spell_dru_maim);
    RegisterSpellScript(spell_dru_mangle);
    RegisterSpellScript(spell_dru_mastery_harmony);
    RegisterSpellScript(spell_dru_matted_fur_absorb);
    RegisterSpellScript(spell_dru_moonfire);
    RegisterSpellScript(spell_dru_moonfire_guardian_tick);
    RegisterSpellScript(spell_dru_moonless_night);
    RegisterSpellScript(spell_dru_natures_grace);
    RegisterSpellScript(spell_dru_natures_grace_eclipse);
    RegisterSpellScriptWithArgs(spell_dru_new_moon, "spell_dru_full_moon", Optional<DruidSpells>(), Optional<DruidSpells>(SPELL_DRUID_HALF_MOON_OVERRIDE));
    RegisterSpellScriptWithArgs(spell_dru_new_moon, "spell_dru_half_moon", Optional<DruidSpells>(SPELL_DRUID_HALF_MOON_OVERRIDE), Optional<DruidSpells>(SPELL_DRUID_NEW_MOON_OVERRIDE));
    RegisterSpellScriptWithArgs(spell_dru_new_moon, "spell_dru_new_moon", Optional<DruidSpells>(SPELL_DRUID_NEW_MOON_OVERRIDE), Optional<DruidSpells>());
    RegisterSpellScript(spell_dru_omen_of_clarity);
    RegisterSpellScript(spell_dru_omen_of_clarity_restoration);
    RegisterSpellScript(spell_dru_orbital_strike);
    RegisterAreaTriggerAI(at_dru_orbital_strike);
    RegisterSpellScript(spell_dru_orbital_strike_damage);
    RegisterSpellScript(spell_dru_power_of_the_archdruid);
    RegisterSpellScript(spell_dru_prowl);
    RegisterSpellScript(spell_dru_incarnation_prowl);
    RegisterSpellScript(spell_dru_pulverize);
    RegisterSpellScript(spell_dru_pulverize_thrash);
    RegisterSpellScript(spell_dru_pulverize_trigger_periodic);
    RegisterSpellScript(spell_dru_rake);
    RegisterSpellAndAuraScriptPair(spell_dru_rake_bleed, spell_dru_rake_bleed_aura);
    RegisterSpellScript(spell_dru_rip);
    RegisterSpellAndAuraScriptPair(spell_dru_savage_roar, spell_dru_savage_roar_aura);
    RegisterSpellScript(spell_dru_shooting_stars);
    RegisterSpellScript(spell_dru_skull_bash);
    RegisterSpellScript(spell_dru_spring_blossoms);
    RegisterSpellScript(spell_dru_stampeding_roar);
    RegisterSpellScript(spell_dru_starfall_dummy);
    RegisterSpellScript(spell_dru_starweaver);
    RegisterSpellScript(spell_dru_stellar_flare);
    RegisterSpellScript(spell_dru_sudden_ambush);
    RegisterSpellScript(spell_dru_sunfire);
    RegisterSpellScript(spell_dru_survival_instincts);
    RegisterSpellScript(spell_dru_swift_flight_passive);
    RegisterSpellScript(spell_dru_t3_6p_bonus);
    RegisterSpellScript(spell_dru_t3_8p_bonus);
    RegisterSpellScript(spell_dru_t4_2p_bonus);
    RegisterSpellScript(spell_dru_t10_balance_4p_bonus);
    RegisterSpellScript(spell_dru_t10_restoration_4p_bonus);
    RegisterSpellScript(spell_dru_t10_restoration_4p_bonus_dummy);
    RegisterSpellScript(spell_dru_thorns_of_iron_damage);
    RegisterSpellScript(spell_dru_thrash);
    RegisterSpellScript(spell_dru_travel_form);
    RegisterSpellScript(spell_dru_travel_form_speed);
    RegisterSpellAndAuraScriptPair(spell_dru_travel_form_dummy, spell_dru_travel_form_dummy_aura);
    RegisterSpellAndAuraScriptPair(spell_dru_tiger_dash, spell_dru_tiger_dash_aura);
    RegisterSpellScript(spell_dru_twin_moonfire);
    RegisterSpellScript(spell_dru_umbral_embrace);
    RegisterSpellScript(spell_dru_umbral_embrace_damage);
    RegisterSpellScript(spell_dru_umbral_inspiration);
    RegisterSpellScript(spell_dru_ursocs_fury);
    RegisterSpellAndAuraScriptPair(spell_dru_wild_growth, spell_dru_wild_growth_aura);
    RegisterSpellScript(spell_dru_yseras_gift);
    RegisterSpellScript(spell_dru_yseras_gift_group_heal);
}
