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
 * Scripts for spells with SPELLFAMILY_MONK and SPELLFAMILY_GENERIC spells used by monk players.
 * Scriptnames of files in this file should be prefixed with "spell_monk_".
 */

#include "ScriptMgr.h"
#include "AreaTrigger.h"
#include "AreaTriggerAI.h"
#include "BotAI.h"
#include "CellImpl.h"
#include "Containers.h"
#include "DB2Stores.h"
#include "Group.h"
#include "GridNotifiersImpl.h"
#include "Log.h"
#include "ObjectAccessor.h"
#include "PathGenerator.h"
#include "Player.h"
#include "Random.h"
#include "Spell.h"
#include "SpellHistory.h"
#include "SpellAuraEffects.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "SpellScript.h"

enum MonkSpells
{
    SPELL_MONK_BLACK_OX_BREW                            = 115399,
    SPELL_MONK_BREWMASTER_MONK                          = 137023,
    SPELL_MONK_BURST_OF_LIFE_TALENT                     = 399226,
    SPELL_MONK_BURST_OF_LIFE_HEAL                       = 399230,
    SPELL_MONK_CALMING_COALESCENCE                      = 388218,
    SPELL_MONK_CELESTIAL_BREW                           = 322507,
    SPELL_MONK_COMBAT_CONDITIONING                      = 128595,
    SPELL_MONK_CRACKLING_JADE_LIGHTNING_CHANNEL         = 117952,
    SPELL_MONK_CRACKLING_JADE_LIGHTNING_CHI_PROC        = 123333,
    SPELL_MONK_CRACKLING_JADE_LIGHTNING_KNOCKBACK       = 117962,
    SPELL_MONK_CRACKLING_JADE_LIGHTNING_KNOCKBACK_CD    = 117953,
    SPELL_MONK_ENVELOPING_MIST                          = 124682,
    SPELL_MONK_ENVELOPING_MIST_TFT_HEAL                 = 274062,
    SPELL_MONK_INVIGORATING_MISTS                       = 274586,
    SPELL_MONK_INVIGORATING_MISTS_HEAL                  = 425804,
    SPELL_MONK_MANA_TEA_CHANNEL                         = 115294,
    SPELL_MONK_MANA_TEA_PASSIVE                         = 115869,
    SPELL_MONK_MANA_TEA_STACKS                          = 115867,
    SPELL_MONK_RENEWING_MIST_CAST                       = 115151,
    SPELL_MONK_RENEWING_MIST_JUMP                       = 119607,
    SPELL_MONK_RISING_SUN_KICK                          = 107428,
    SPELL_MONK_THUNDER_FOCUS_TEA                        = 116680,
    SPELL_MONK_VIVIFY                                   = 116670,
    SPELL_MONK_BREWMASTER_BLACKOUT_KICK                 = 205523,
    SPELL_MONK_ONE_WITH_THE_WIND                        = 454484,
    SPELL_MONK_FORTIFYING_BREW                          = 115203,
    SPELL_MONK_JADE_WALK                                = 450552,
    SPELL_MONK_MISTS_OF_LIFE                            = 388548,
    SPELL_MONK_MORTAL_WOUNDS                            = 115804,
    SPELL_MONK_POWER_STRIKE_PROC                        = 129914,
    SPELL_MONK_POWER_STRIKE_ENERGIZE                    = 121283,
    SPELL_MONK_PRESSURE_POINTS                          = 450432,
    SPELL_MONK_PROVOKE_SINGLE_TARGET                    = 116189,
    SPELL_MONK_PURIFYING_BREW                           = 119582,
    SPELL_MONK_PROVOKE_AOE                              = 118635,
    SPELL_MONK_NO_FEATHER_FALL                          = 79636,
    SPELL_MONK_OPEN_PALM_STRIKES_TALENT                 = 392970,
    SPELL_MONK_PEER_INTO_PEACE                          = 440008,
    SPELL_MONK_RENEWING_MIST                            = 119611,
    SPELL_MONK_ROLL_BACKWARD                            = 109131,
    SPELL_MONK_ROLL_FORWARD                             = 107427,
    SPELL_MONK_SHUFFLE                                  = 215479,
    SPELL_MONK_SHUFFLE_TALENT                           = 322120,
    SPELL_MONK_SONG_OF_CHI_JI_STUN                      = 198909,
    SPELL_MONK_SOOTHING_MIST                            = 115175,
    SPELL_MONK_SOOTHING_MIST_VISUAL                     = 117899,
    SPELL_MONK_STANCE_OF_THE_SPIRITED_CRANE             = 154436,
    SPELL_MONK_STAGGER                                  = 115069,
    SPELL_MONK_STAGGER_DAMAGE_AURA                      = 124255,
    SPELL_MONK_STAGGER_HEAVY                            = 124273,
    SPELL_MONK_STAGGER_LIGHT                            = 124275,
    SPELL_MONK_STAGGER_MODERATE                         = 124274,
    SPELL_MONK_SURGING_MIST_HEAL                        = 116995,
    SPELL_MONK_ANCIENT_TEACHINGS                        = 388023,
    SPELL_MONK_ANCIENT_TEACHINGS_HEAL                   = 388024,
    SPELL_MONK_BLACKOUT_KICK                            = 100784,
    SPELL_MONK_BLACKOUT_KICK_TEACHINGS                  = 228649,
    SPELL_MONK_CHI_TORPEDO                              = 115008,
    SPELL_MONK_CHI_WARDING_HEAL                         = 1277446,
    SPELL_MONK_CRANE_STYLE                              = 446260,
    SPELL_MONK_CRANE_STYLE_AREA                         = 446264,
    SPELL_MONK_GUST_OF_MISTS_HEAL                       = 191894,
    SPELL_MONK_HEALING_ELIXIR_HEAL                      = 428439,
    SPELL_MONK_MASTERY_GUST_OF_MISTS                    = 117907,
    SPELL_MONK_MISTY_COALESCENCE                        = 1268817,
    SPELL_MONK_ROLL                                     = 109132,
    SPELL_MONK_SILENT_SANCTUARY_HEAL                    = 1266720,
    SPELL_MONK_TEACHINGS_OF_THE_MONASTERY               = 116645,
    SPELL_MONK_TEACHINGS_OF_THE_MONASTERY_STACKS        = 202090,
    SPELL_MONK_TIGER_PALM                               = 100780,
    SPELL_MONK_WAY_OF_THE_CRANE                         = 388779,
    SPELL_MONK_WAY_OF_THE_CRANE_HEAL                    = 389325,
    SPELL_MONK_INVOKE_CHI_JI                            = 325197,
    SPELL_MONK_INVOKE_CHI_JI_AURA                       = 343818,
    SPELL_MONK_INVOKE_CHI_JI_GUST                       = 343819,
    SPELL_MONK_CELESTIAL_HARMONY                        = 343655,
    SPELL_MONK_CHI_COCOON                               = 406139,
    SPELL_MONK_LIFECYCLES                               = 197915,
    SPELL_MONK_LIFECYCLES_VIVIFY                        = 197916,
    SPELL_MONK_LIFECYCLES_ENVELOPING_MIST               = 197919,
    SPELL_MONK_RAPID_DIFFUSION                          = 388847,
    SPELL_MONK_POOL_OF_MISTS                            = 173841,
    SPELL_MONK_MISTLINE                                 = 1280297,
    SPELL_MONK_MIST_CALLER                              = 1266811,
    SPELL_MONK_MORNING_BREEZE                           = 1277302,
    SPELL_MONK_RISING_SUN_KICK_DAMAGE                   = 185099,
    SPELL_MONK_SECRET_INFUSION                          = 388491,
    SPELL_MONK_SECRET_INFUSION_HASTE                    = 388497,
    SPELL_MONK_SECRET_INFUSION_CRIT                     = 388498,
    SPELL_MONK_SECRET_INFUSION_VERSATILITY              = 388500,
    SPELL_MONK_EMPERORS_ELIXIR                          = 1268807,
    SPELL_MONK_JADEFIRE_STOMP_RELEASE                   = 1248812,
    SPELL_MONK_JADEFIRE_STOMP_DAMAGE                    = 1248815,
    SPELL_MONK_YULONS_GRACE                             = 414131,
    SPELL_MONK_YULONS_GRACE_ABSORB                      = 414143,
    SPELL_MONK_DANCE_OF_CHI_JI                          = 438439,
    SPELL_MONK_DANCE_OF_CHI_JI_BUFF                     = 438443,
    SPELL_MONK_SPINNING_CRANE_KICK                      = 101546,
    SPELL_MONK_SPINNING_CRANE_KICK_DAMAGE               = 107270,
    SPELL_MONK_DOME_OF_MIST                             = 202577,
    SPELL_MONK_DOME_OF_MIST_ABSORB                      = 205655,
};

// 399226 - Burst of Life (attached to 116849 - Life Cocoon)
class spell_monk_burst_of_life : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_BURST_OF_LIFE_HEAL })
            && ValidateSpellEffect({ { SPELL_MONK_BURST_OF_LIFE_TALENT, EFFECT_0 } });
    }

    bool Load() override
    {
        Unit* caster = GetCaster();
        return caster && caster->HasAuraEffect(SPELL_MONK_BURST_OF_LIFE_TALENT, EFFECT_0);
    }

    void AfterRemove(AuraEffect const* aurEff, AuraEffectHandleModes /*mode*/) const
    {
        AuraRemoveMode removeMode = GetTargetApplication()->GetRemoveMode();
        if (removeMode != AURA_REMOVE_BY_EXPIRE && (removeMode != AURA_REMOVE_BY_ENEMY_SPELL || aurEff->GetAmountAsInt()))
            return;

        Unit* caster = GetCaster();
        if (!caster)
            return;

        AuraEffect const* burstOfLife = caster->GetAuraEffect(SPELL_MONK_BURST_OF_LIFE_TALENT, EFFECT_0);
        if (!burstOfLife)
            return;

        caster->CastSpell(GetTarget(), SPELL_MONK_BURST_OF_LIFE_HEAL, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .SpellValueOverrides = { { SPELLVALUE_MAX_TARGETS, burstOfLife->GetAmountAsInt() } }
        });
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_monk_burst_of_life::AfterRemove, EFFECT_0, SPELL_AURA_SCHOOL_ABSORB, AURA_EFFECT_HANDLE_REAL);
    }
};

// 399230 - Burst of Life
class spell_monk_burst_of_life_heal : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets) const
    {
        Trinity::SelectRandomInjuredTargets(targets, GetSpellValue()->MaxAffectedTargets, true, GetExplTargetUnit());
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_monk_burst_of_life_heal::FilterTargets, EFFECT_1, TARGET_UNIT_DEST_AREA_ALLY);
    }
};

// 117952 - Crackling Jade Lightning
class spell_monk_crackling_jade_lightning : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo(
        {
            SPELL_MONK_STANCE_OF_THE_SPIRITED_CRANE,
            SPELL_MONK_CRACKLING_JADE_LIGHTNING_CHI_PROC
        });
    }

    void OnTick(AuraEffect const* /*aurEff*/)
    {
        if (Unit* caster = GetCaster())
            if (caster->HasAura(SPELL_MONK_STANCE_OF_THE_SPIRITED_CRANE))
                caster->CastSpell(caster, SPELL_MONK_CRACKLING_JADE_LIGHTNING_CHI_PROC, TRIGGERED_FULL_MASK);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_monk_crackling_jade_lightning::OnTick, EFFECT_0, SPELL_AURA_PERIODIC_DAMAGE);
    }
};

// 117959 - Crackling Jade Lightning
class spell_monk_crackling_jade_lightning_knockback_proc_aura : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo(
        {
            SPELL_MONK_CRACKLING_JADE_LIGHTNING_KNOCKBACK,
            SPELL_MONK_CRACKLING_JADE_LIGHTNING_KNOCKBACK_CD
        });
    }

    bool CheckProc(ProcEventInfo& eventInfo)
    {
        if (GetTarget()->HasAura(SPELL_MONK_CRACKLING_JADE_LIGHTNING_KNOCKBACK_CD))
            return false;

        if (eventInfo.GetActor()->HasAura(SPELL_MONK_CRACKLING_JADE_LIGHTNING_CHANNEL, GetTarget()->GetGUID()))
            return false;

        Spell* currentChanneledSpell = GetTarget()->GetCurrentSpell(CURRENT_CHANNELED_SPELL);
        if (!currentChanneledSpell || currentChanneledSpell->GetSpellInfo()->Id != SPELL_MONK_CRACKLING_JADE_LIGHTNING_CHANNEL)
            return false;

        return true;
    }

    void HandleProc(AuraEffect* /*aurEff*/, ProcEventInfo& eventInfo)
    {
        GetTarget()->CastSpell(eventInfo.GetActor(), SPELL_MONK_CRACKLING_JADE_LIGHTNING_KNOCKBACK, TRIGGERED_FULL_MASK);
        GetTarget()->CastSpell(GetTarget(), SPELL_MONK_CRACKLING_JADE_LIGHTNING_KNOCKBACK_CD, TRIGGERED_FULL_MASK);
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_monk_crackling_jade_lightning_knockback_proc_aura::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_monk_crackling_jade_lightning_knockback_proc_aura::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 450553 - Jade Walk
class spell_monk_jade_walk : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_JADE_WALK });
    }

    void HandlePeriodicTick(AuraEffect const* aurEff)
    {
        Unit* target = GetTarget();
        if (!target->IsInCombat())
            target->CastSpell(target, SPELL_MONK_JADE_WALK, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
                .TriggeringAura = aurEff
            });
        else
            target->RemoveAurasDueToSpell(SPELL_MONK_JADE_WALK);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_monk_jade_walk::HandlePeriodicTick, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL);
    }
};

// 116849 - Life Cocoon
// Calming Coalescence 388218: "The absorb amount of Life Cocoon is increased by $s1%." (EFFECT_0, 80, a passive dummy talent).
class spell_monk_life_cocoon : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_MONK_CALMING_COALESCENCE, EFFECT_0 } });
    }

    void CalculateAbsorb(SpellEffIndex /*effIndex*/)
    {
        SpellEffectValue absorb = GetCaster()->CountPctFromMaxHealth(GetEffectValue());
        if (Player* player = GetCaster()->ToPlayer())
            AddPct(absorb, player->GetRatingBonusValue(CR_VERSATILITY_HEALING_DONE));

        SpellEffectValue const base = absorb;
        int32 calming = 0;
        if (AuraEffect const* calmingCoalescence = GetCaster()->GetAuraEffect(SPELL_MONK_CALMING_COALESCENCE, EFFECT_0))
        {
            calming = calmingCoalescence->GetAmountAsInt();
            AddPct(absorb, calming);
        }

        TC_LOG_INFO("spells.cast", "MonkMistweaver: Life Cocoon 116849 of {} absorb {} (before Calming Coalescence 388218 {}, +{}%)",
            GetCaster()->GetName(), int64(absorb), int64(base), calming);
        GetSpell()->SetSpellValue({ SPELLVALUE_BASE_POINT0, absorb });
    }

    void Register() override
    {
        OnEffectLaunch += SpellEffectFn(spell_monk_life_cocoon::CalculateAbsorb, EFFECT_2, SPELL_EFFECT_DUMMY);
    }
};

// 388548 - Mists of Life (attached to 116849 - Life Cocoon)
class spell_monk_mists_of_life : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_MISTS_OF_LIFE, SPELL_MONK_RENEWING_MIST, SPELL_MONK_ENVELOPING_MIST });
    }

    bool Load() override
    {
        return GetCaster()->HasAuraEffect(SPELL_MONK_MISTS_OF_LIFE, EFFECT_0);
    }

    void HandleEffectApply(SpellEffIndex /*effIndex*/) const
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();

        CastSpellExtraArgs args;
        args.SetTriggerFlags(TRIGGERED_IGNORE_GCD | TRIGGERED_IGNORE_POWER_COST | TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_IGNORE_CAST_TIME | TRIGGERED_DONT_REPORT_CAST_ERROR);
        args.SetTriggeringSpell(GetSpell());

        caster->CastSpell(target, SPELL_MONK_RENEWING_MIST, args);
        caster->CastSpell(target, SPELL_MONK_ENVELOPING_MIST, args);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_monk_mists_of_life::HandleEffectApply, EFFECT_0, SPELL_EFFECT_APPLY_AURA);
    }
};

// 392972 - Open Palm Strikes
class spell_monk_open_palm_strikes : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_MONK_OPEN_PALM_STRIKES_TALENT, EFFECT_1} });
    }

    bool CheckProc(AuraEffect const* /*aurEff*/, ProcEventInfo& /*procInfo*/)
    {
        AuraEffect const* talent = GetTarget()->GetAuraEffect(SPELL_MONK_OPEN_PALM_STRIKES_TALENT, EFFECT_1);
        return talent && roll_chance(talent->GetAmount());
    }

    void Register() override
    {
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_monk_open_palm_strikes::CheckProc, EFFECT_0, SPELL_AURA_PROC_TRIGGER_SPELL);
    }
};

// 121817 - Power Strike
class spell_monk_power_strike_periodic : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_POWER_STRIKE_PROC });
    }

    void HandlePeriodic(AuraEffect const* /*aurEff*/)
    {
        GetTarget()->CastSpell(GetTarget(), SPELL_MONK_POWER_STRIKE_PROC, true);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_monk_power_strike_periodic::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 129914 - Power Strike Proc
class spell_monk_power_strike_proc : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_POWER_STRIKE_ENERGIZE });
    }

    void HandleProc(AuraEffect* /*aurEff*/, ProcEventInfo& /*eventInfo*/)
    {
        GetTarget()->CastSpell(GetTarget(), SPELL_MONK_POWER_STRIKE_ENERGIZE, true);
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_monk_power_strike_proc::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 115078 - Paralysis
class spell_monk_pressure_points : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ SPELL_MONK_PRESSURE_POINTS })
            && ValidateSpellEffect({ { spellInfo->Id, EFFECT_2 } })
            && spellInfo->GetEffect(EFFECT_2).IsEffect(SPELL_EFFECT_DISPEL);
    }

    bool Load() override
    {
        return !GetCaster()->HasAura(SPELL_MONK_PRESSURE_POINTS);
    }

    static void PreventDispel(SpellScript const&, WorldObject*& target)
    {
        target = nullptr;
    }

    void Register() override
    {
        OnObjectTargetSelect += SpellObjectTargetSelectFn(spell_monk_pressure_points::PreventDispel, EFFECT_2, TARGET_UNIT_TARGET_ENEMY);
    }
};

// 115546 - Provoke
class spell_monk_provoke : public SpellScript
{
    static uint32 const BlackOxStatusEntry = 61146;

    bool Validate(SpellInfo const* spellInfo) override
    {
        if (!(spellInfo->GetExplicitTargetMask() & TARGET_FLAG_UNIT_MASK)) // ensure GetExplTargetUnit() will return something meaningful during CheckCast
            return false;
        return ValidateSpellInfo(
        {
            SPELL_MONK_PROVOKE_SINGLE_TARGET,
            SPELL_MONK_PROVOKE_AOE
        });
    }

    SpellCastResult CheckExplicitTarget()
    {
        if (GetExplTargetUnit()->GetEntry() != BlackOxStatusEntry)
        {
            SpellInfo const* singleTarget = sSpellMgr->AssertSpellInfo(SPELL_MONK_PROVOKE_SINGLE_TARGET, GetCastDifficulty());
            SpellCastResult singleTargetExplicitResult = singleTarget->CheckExplicitTarget(GetCaster(), GetExplTargetUnit());
            if (singleTargetExplicitResult != SPELL_CAST_OK)
                return singleTargetExplicitResult;
        }
        else if (GetExplTargetUnit()->GetOwnerGUID() != GetCaster()->GetGUID())
            return SPELL_FAILED_BAD_TARGETS;

        return SPELL_CAST_OK;
    }

    void HandleDummy(SpellEffIndex effIndex)
    {
        PreventHitDefaultEffect(effIndex);
        if (GetHitUnit()->GetEntry() != BlackOxStatusEntry)
            GetCaster()->CastSpell(GetHitUnit(), SPELL_MONK_PROVOKE_SINGLE_TARGET, true);
        else
            GetCaster()->CastSpell(GetHitUnit(), SPELL_MONK_PROVOKE_AOE, true);
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_monk_provoke::CheckExplicitTarget);
        OnEffectHitTarget += SpellEffectFn(spell_monk_provoke::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 107428 - Rising Sun Kick
class spell_monk_rising_sun_kick : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_COMBAT_CONDITIONING, SPELL_MONK_MORTAL_WOUNDS });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_MONK_COMBAT_CONDITIONING);
    }

    void HandleOnHit(SpellEffIndex /*effIndex*/) const
    {
        GetCaster()->CastSpell(GetHitUnit(), SPELL_MONK_MORTAL_WOUNDS, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell()
        });
    }

    void Register() override
    {
        OnEffectLaunchTarget += SpellEffectFn(spell_monk_rising_sun_kick::HandleOnHit, EFFECT_0, SPELL_EFFECT_TRIGGER_SPELL);
    }
};

// 109132 - Roll
class spell_monk_roll : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_ROLL_BACKWARD, SPELL_MONK_ROLL_FORWARD, SPELL_MONK_NO_FEATHER_FALL });
    }

    SpellCastResult CheckCast()
    {
        if (GetCaster()->HasUnitState(UNIT_STATE_ROOT))
            return SPELL_FAILED_ROOTED;
        return SPELL_CAST_OK;
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        GetCaster()->CastSpell(GetCaster(), GetCaster()->HasUnitMovementFlag(MOVEMENTFLAG_BACKWARD) ? SPELL_MONK_ROLL_BACKWARD : SPELL_MONK_ROLL_FORWARD,
            TRIGGERED_IGNORE_SPELL_AND_CATEGORY_CD | TRIGGERED_IGNORE_CAST_IN_PROGRESS);
        GetCaster()->CastSpell(GetCaster(), SPELL_MONK_NO_FEATHER_FALL, true);
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_monk_roll::CheckCast);
        OnEffectHitTarget += SpellEffectFn(spell_monk_roll::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 107427 - Roll
// 109131 - Roll (backward)
class spell_monk_roll_aura : public AuraScript
{
    void CalcMovementAmount(AuraEffect const* /*aurEff*/, SpellEffectValue& amount, bool& /*canBeRecalculated*/)
    {
        amount += 100.0;
    }

    void CalcImmunityAmount(AuraEffect const* /*aurEff*/, SpellEffectValue& amount, bool& /*canBeRecalculated*/)
    {
        amount -= 100.0;
    }

    void Register() override
    {
        // Values need manual correction
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_monk_roll_aura::CalcMovementAmount, EFFECT_0, SPELL_AURA_MOD_INCREASE_SPEED_NO_CONTROL);
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_monk_roll_aura::CalcMovementAmount, EFFECT_2, SPELL_AURA_SPEED_LIMIT_MIN_PCT);
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_monk_roll_aura::CalcImmunityAmount, EFFECT_5, SPELL_AURA_MECHANIC_IMMUNITY);
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_monk_roll_aura::CalcImmunityAmount, EFFECT_6, SPELL_AURA_MECHANIC_IMMUNITY);
    }
};

// 198898 - Song of Chi-Ji
struct at_monk_song_of_chi_ji : AreaTriggerAI
{
    using AreaTriggerAI::AreaTriggerAI;

    void OnInitialize() override
    {
        SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(at->GetSpellId(), DIFFICULTY_NONE);
        if (!spellInfo)
            return;

        Unit* caster = at->GetCaster();
        if (!caster)
            return;

        Position destPos = at->GetFirstCollisionPosition(spellInfo->GetMaxRange(false, caster), 0.0f);
        PathGenerator path(at);

        path.CalculatePath(destPos.GetPositionX(), destPos.GetPositionY(), destPos.GetPositionZ(), false);

        at->InitSplines(path.GetPath());
    }

    void OnUnitEnter(Unit* unit) override
    {
        if (Unit* caster = at->GetCaster())
            if (caster->IsValidAttackTarget(unit))
                caster->CastSpell(unit, SPELL_MONK_SONG_OF_CHI_JI_STUN, TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR);
    }
};

// 115175 - Soothing Mist (attached to 116670 - Vivify, 124682 - Enveloping Mist, 399491 - Sheilun's Gift)
class spell_monk_soothing_mist : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_SOOTHING_MIST, SPELL_MONK_PEER_INTO_PEACE });
    }

    int32 CalcCastTime(int32 castTime) override
    {
        Unit* caster = GetCaster();
        Unit* target = GetExplTargetUnit();
        Spell* soothingMist = caster->FindCurrentSpellBySpellId(SPELL_MONK_SOOTHING_MIST);
        if (!target || !soothingMist || soothingMist->getState() != SPELL_STATE_CHANNELING)
            return castTime;

        if (caster->m_unitData->ChannelObjects.FindIndex(target->GetGUID()) < 0)
        {
            if (caster->HasAura(SPELL_MONK_PEER_INTO_PEACE))
            {
                caster->CastSpell(target, SPELL_MONK_SOOTHING_MIST, CastSpellExtraArgsInit{
                    .SpellValueOverrides = { { SPELLVALUE_DURATION, soothingMist->GetRemainingCastTime() } }
                });
            }
            else
            {
                caster->InterruptSpell(soothingMist->GetCurrentContainer(), false, false, SPELL_FAILED_DONT_REPORT);
                return castTime;
            }
        }

        return 0;
    }

    void Register() override
    {
    }
};

// 115175 - Soothing Mist
class spell_monk_soothing_mist_visual : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_SOOTHING_MIST_VISUAL });
    }

    bool Load() override
    {
        SpellInfo const* visualSpell = sSpellMgr->AssertSpellInfo(SPELL_MONK_SOOTHING_MIST_VISUAL, DIFFICULTY_NONE);

        uint32 spellXSpellVisualId;
        if (Unit* caster = GetCaster())
            spellXSpellVisualId = caster->GetCastSpellXSpellVisualId(visualSpell);
        else
            spellXSpellVisualId = visualSpell->GetSpellXSpellVisualId();

        SpellXSpellVisualEntry const* sxsv = sSpellXSpellVisualStore.LookupEntry(spellXSpellVisualId);
        if (!sxsv)
            return false;

        _spellVisualId = sxsv->SpellVisualID;
        return true;
    }

    void TriggerVisual(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/) const
    {
        if (Unit* caster = GetCaster())
            caster->SendPlaySpellVisual(GetTarget(), _spellVisualId, SPELL_MISS_NONE, SPELL_MISS_NONE, 15.0f);
    }

    void TriggerVisualPeriodic(AuraEffect const* /*aurEff*/) const
    {
        if (Unit* caster = GetCaster())
        {
            caster->SendPlaySpellVisual(GetTarget(), _spellVisualId, SPELL_MISS_NONE, SPELL_MISS_NONE, 40.0f);
            caster->SendPlaySpellVisual(caster, _spellVisualId, SPELL_MISS_NONE, SPELL_MISS_NONE, 40.0f);
        }
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_monk_soothing_mist_visual::TriggerVisual, EFFECT_0, SPELL_AURA_PERIODIC_HEAL, AURA_EFFECT_HANDLE_REAL);
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_monk_soothing_mist_visual::TriggerVisualPeriodic, EFFECT_0, SPELL_AURA_PERIODIC_HEAL);
    }

    uint32 _spellVisualId = 0;
};

// Utility for stagger scripts
Aura* FindExistingStaggerEffect(Unit* unit, Aura const* except = nullptr)
{
    for (uint32 spellId : { SPELL_MONK_STAGGER_LIGHT, SPELL_MONK_STAGGER_MODERATE, SPELL_MONK_STAGGER_HEAVY })
        if (Aura* aura = unit->GetAura(spellId))
            if (aura != except)
                return aura;

    return nullptr;
}

static constexpr SpellEffIndex AuraStaggerEffectTick = EFFECT_0;
static constexpr SpellEffIndex AuraStaggerEffectTotal = EFFECT_1;

// Item 1142: a removal of a Light/Moderate/Heavy Stagger aura that moves the pool on (a tier change re-adds it at once,
// Purifying Brew writes its own `Combat.damage.stagger_cleared` row) is not a loss of the pool.
thread_local int32 t_staggerPoolHandled = 0;
struct StaggerPoolHandledScope
{
    StaggerPoolHandledScope() { ++t_staggerPoolHandled; }
    ~StaggerPoolHandledScope() { --t_staggerPoolHandled; }
};

uint32 GetStaggerSpellId(Unit const* unit, SpellEffectValue amount)
{
    constexpr double StaggerHeavy = 0.6;
    constexpr double StaggerModerate = 0.3;

    double staggerPct = amount / SpellEffectValue(unit->GetMaxHealth());
    return (staggerPct >= StaggerHeavy) ? SPELL_MONK_STAGGER_HEAVY :
        (staggerPct >= StaggerModerate) ? SPELL_MONK_STAGGER_MODERATE :
        SPELL_MONK_STAGGER_LIGHT;
}

void AddNewStagger(Unit* unit, uint32 staggerSpellId, SpellEffectValue staggerAmount)
{
    // We only set the total stagger amount. The amount per tick will be set by the stagger spell script
    unit->CastSpell(unit, staggerSpellId, CastSpellExtraArgs(SPELLVALUE_BASE_POINT1, staggerAmount).SetTriggerFlags(TRIGGERED_FULL_MASK));
}

// Sets the remaining stagger to newTotal and picks the Light/Moderate/Heavy aura for it.
// The drain keeps running across a tier change: the new aura gets the old one's remaining duration and
// the damage per tick (tickAmount when given, else the damage aura's current amount).
void SetStaggerPool(Unit* unit, Aura* stagger, SpellEffectValue newTotal, Optional<SpellEffectValue> tickAmount)
{
    AuraEffect* totalEffect = stagger->GetEffect(AuraStaggerEffectTotal);
    if (!totalEffect)
        return;

    if (newTotal <= 0.0)
    {
        StaggerPoolHandledScope handled;
        unit->RemoveAura(stagger);
        return;
    }

    SpellEffectValue tick = 0.0;
    if (tickAmount)
        tick = *tickAmount;
    else if (AuraEffect const* damageEffect = unit->GetAuraEffect(SPELL_MONK_STAGGER_DAMAGE_AURA, AuraStaggerEffectTick))
        tick = damageEffect->GetAmount();

    uint32 const spellId = GetStaggerSpellId(unit, newTotal);
    if (spellId == stagger->GetId())
        totalEffect->ChangeAmount(newTotal);
    else
    {
        int32 const duration = stagger->GetDuration();
        AddNewStagger(unit, spellId, newTotal);
        Aura* replacement = unit->GetAura(spellId);
        if (!replacement)
        {
            totalEffect->ChangeAmount(newTotal);
            return;
        }

        // the damage aura stays: spell_monk_stagger_debuff_aura only removes it with the last stagger aura
        unit->RemoveAura(stagger);
        stagger = replacement;
        stagger->SetDuration(duration);
    }

    if (AuraEffect* tickEffect = stagger->GetEffect(AuraStaggerEffectTick))
        tickEffect->ChangeAmount(tick);

    if (AuraEffect* damageEffect = unit->GetAuraEffect(SPELL_MONK_STAGGER_DAMAGE_AURA, AuraStaggerEffectTick))
        damageEffect->ChangeAmount(tick);
}

// 115069 - Stagger
class spell_monk_stagger : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_STAGGER_LIGHT, SPELL_MONK_STAGGER_MODERATE, SPELL_MONK_STAGGER_HEAVY });
    }

    void AbsorbNormal(AuraEffect* /*aurEff*/, DamageInfo& dmgInfo, uint32& /*absorbAmount*/)
    {
        Absorb(dmgInfo, 1.0f);
    }

    void AbsorbMagic(AuraEffect* /*aurEff*/, DamageInfo& dmgInfo, uint32& /*absorbAmount*/)
    {
        AuraEffect const* effect = GetEffect(EFFECT_4);
        if (!effect)
            return;

        Absorb(dmgInfo, effect->GetAmount() / 100.0);
    }

    void Absorb(DamageInfo& dmgInfo, float multiplier)
    {
        // Prevent default action (which would remove the aura)
        PreventDefaultAction();

        // make sure damage doesn't come from stagger damage spell SPELL_MONK_STAGGER_DAMAGE_AURA
        if (SpellInfo const* dmgSpellInfo = dmgInfo.GetSpellInfo())
            if (dmgSpellInfo->Id == SPELL_MONK_STAGGER_DAMAGE_AURA)
                return;

        AuraEffect const* effect = GetEffect(AuraStaggerEffectTick);
        if (!effect)
            return;

        Unit* target = GetTarget();
        float agility = target->GetStat(STAT_AGILITY);
        float base = CalculatePct(agility, float(effect->GetAmount()));
        float K = sDB2Manager.EvaluateExpectedStat(ExpectedStatType::ArmorConstant, target->GetLevel(), -2, 0, Classes(target->GetClass()), 0);

        float newAmount = (base / (base + K));
        newAmount *= multiplier;

        // Absorb X percentage of the damage
        float absorbAmount = float(dmgInfo.GetDamage()) * newAmount;
        TC_LOG_TRACE("spells.monk", "Stagger 115069: {} agility {} effect 0 {} (Shuffle {}) K {} -> staggers {:.1f}% of {} damage",
            target->GetName(), agility, effect->GetAmount(), target->HasAura(SPELL_MONK_SHUFFLE), K, newAmount * 100.0f, dmgInfo.GetDamage());
        if (absorbAmount > 0)
        {
            dmgInfo.AbsorbDamage(absorbAmount);
            // Item 1142: the share moved into the pool is not in a SpellAbsorbLog (the aura's own absorb is prevented)
            BotAI::NoteAbsorbPart(GetTarget(), SPELL_MONK_STAGGER, uint32(absorbAmount));

            // Cast stagger and make it tick on each tick
            AddAndRefreshStagger(absorbAmount);
        }
    }

    void Register() override
    {
        OnEffectAbsorb += AuraEffectAbsorbFn(spell_monk_stagger::AbsorbNormal, EFFECT_1);
        OnEffectAbsorb += AuraEffectAbsorbFn(spell_monk_stagger::AbsorbMagic, EFFECT_2);
    }

private:
    void AddAndRefreshStagger(float amount) const
    {
        Unit* target = GetTarget();
        if (Aura* auraStagger = FindExistingStaggerEffect(target))
        {
            AuraEffect* effStaggerRemaining = auraStagger->GetEffect(AuraStaggerEffectTotal);
            if (!effStaggerRemaining)
                return;

            SpellEffectValue newAmount = effStaggerRemaining->GetAmount() + amount;
            uint32 spellId = GetStaggerSpellId(target, newAmount);
            if (spellId == effStaggerRemaining->GetSpellInfo()->Id)
            {
                auraStagger->RefreshDuration();
                effStaggerRemaining->ChangeAmount(newAmount, false, true /* reapply */);
            }
            else
            {
                // amount changed the stagger type so we need to change the stagger amount (e.g. from medium to light)
                StaggerPoolHandledScope handled;
                GetTarget()->RemoveAura(auraStagger);
                AddNewStagger(target, spellId, newAmount);
            }
        }
        else
            AddNewStagger(target, GetStaggerSpellId(target, amount), amount);
    }
};

// 124255 - Stagger - SPELL_MONK_STAGGER_DAMAGE_AURA
class spell_monk_stagger_damage_aura : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_STAGGER_LIGHT, SPELL_MONK_STAGGER_MODERATE, SPELL_MONK_STAGGER_HEAVY });
    }

    void OnPeriodicDamage(AuraEffect const* aurEff)
    {
        // Update our light/medium/heavy stagger with the correct stagger amount left
        Unit* target = GetTarget();
        if (Aura* auraStagger = FindExistingStaggerEffect(target))
        {
            if (AuraEffect* totalEffect = auraStagger->GetEffect(AuraStaggerEffectTotal))
            {
                SpellEffectValue total = totalEffect->GetAmount();
                // HandlePeriodicDamageAurasTick deals GetAmountAsInt (truncated), so the pool drops by that
                SpellEffectValue tickDamage = SpellEffectValue(aurEff->GetAmountAsInt());
                SpellEffectValue newTotal = total - tickDamage;

                // the last tick empties the pool, the stagger aura expires with it
                if (newTotal <= 0.0)
                {
                    totalEffect->ChangeAmount(0.0);
                    return;
                }

                // a shrinking pool moves Heavy -> Moderate -> Light
                SetStaggerPool(target, auraStagger, newTotal, {});
            }
        }
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_monk_stagger_damage_aura::OnPeriodicDamage, EFFECT_0, SPELL_AURA_PERIODIC_DAMAGE);
    }
};

// 124273, 124274, 124275 - Light/Moderate/Heavy Stagger - SPELL_MONK_STAGGER_LIGHT / SPELL_MONK_STAGGER_MODERATE / SPELL_MONK_STAGGER_HEAVY
class spell_monk_stagger_debuff_aura : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_STAGGER_DAMAGE_AURA })
            && ValidateSpellEffect({ { SPELL_MONK_STAGGER_DAMAGE_AURA, EFFECT_0 } });
    }

    bool Load() override
    {
        _period = float(sSpellMgr->AssertSpellInfo(SPELL_MONK_STAGGER_DAMAGE_AURA, GetCastDifficulty())->GetEffect(EFFECT_0).ApplyAuraPeriod);
        return true;
    }

    void OnReapply(AuraEffect const* aurEff, AuraEffectHandleModes /*mode*/)
    {
        // Calculate damage per tick
        SpellEffectValue total = aurEff->GetAmount();
        SpellEffectValue perTick = total * _period / float(GetDuration()); // should be same as GetMaxDuration() TODO: verify

        // Set amount on effect for tooltip
        AuraEffect* effInfo = GetAura()->GetEffect(AuraStaggerEffectTick);
        if (effInfo)
            effInfo->ChangeAmount(perTick);

        // Set amount on damage aura (or cast it if needed)
        CastOrChangeTickDamage(perTick);
    }

    void OnRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes mode)
    {
        if (mode != AURA_EFFECT_HANDLE_REAL)
            return;

        // A tier change applies the new stagger aura before it removes this one: the drain goes on
        if (FindExistingStaggerEffect(GetTarget(), GetAura()))
            return;

        // Item 1142: the pool this aura still held is lost with it (it ran out its duration, was dispelled, or the monk died)
        if (!t_staggerPoolHandled)
            if (AuraEffect const* totalEffect = GetAura()->GetEffect(AuraStaggerEffectTotal))
                if (totalEffect->GetAmount() > 0.0)
                    BotAI::NoteStaggerCleared(GetTarget(), 0, totalEffect->GetAmount(), totalEffect->GetAmount(), 0.0);

        // Remove damage aura
        GetTarget()->RemoveAura(SPELL_MONK_STAGGER_DAMAGE_AURA);
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectRemoveFn(spell_monk_stagger_debuff_aura::OnReapply, EFFECT_1, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL_OR_REAPPLY_MASK);
        AfterEffectRemove += AuraEffectRemoveFn(spell_monk_stagger_debuff_aura::OnRemove, EFFECT_1, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }

private:
    float _period = 0.0f;

    void CastOrChangeTickDamage(SpellEffectValue tickDamage)
    {
        Unit* unit = GetTarget();
        Aura* auraDamage = unit->GetAura(SPELL_MONK_STAGGER_DAMAGE_AURA);
        if (!auraDamage)
        {
            unit->CastSpell(unit, SPELL_MONK_STAGGER_DAMAGE_AURA, true);
            auraDamage = unit->GetAura(SPELL_MONK_STAGGER_DAMAGE_AURA);
        }

        if (auraDamage)
            if (AuraEffect* eff = auraDamage->GetEffect(AuraStaggerEffectTick))
                eff->ChangeAmount(tickDamage);
    }
};

// 119582 - Purifying Brew
class spell_monk_purifying_brew : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_1 } })
            && ValidateSpellInfo({ SPELL_MONK_STAGGER_LIGHT, SPELL_MONK_STAGGER_MODERATE, SPELL_MONK_STAGGER_HEAVY, SPELL_MONK_STAGGER_DAMAGE_AURA });
    }

    void HandleDummy(SpellEffIndex /*effIndex*/) const
    {
        Unit* caster = GetCaster();
        Aura* stagger = FindExistingStaggerEffect(caster);
        if (!stagger)
            return;

        AuraEffect const* totalEffect = stagger->GetEffect(AuraStaggerEffectTotal);
        if (!totalEffect)
            return;

        SpellEffectValue const total = totalEffect->GetAmount();
        if (total <= 0.0)
            return;

        // Clears $s1% of the staggered damage, or a minimum of $s2% of maximum health
        SpellEffectValue const clearPct = GetEffectValue();
        SpellEffectValue const minPct = GetEffectInfo(EFFECT_1).CalcValue(caster);
        SpellEffectValue const cleared = std::min(total, std::max(CalculatePct(total, clearPct), CalculatePct(SpellEffectValue(caster->GetMaxHealth()), minPct)));
        SpellEffectValue const newTotal = total - cleared;

        // the remaining drain shrinks by the same share
        SpellEffectValue tickBefore = 0.0;
        if (AuraEffect const* damageEffect = caster->GetAuraEffect(SPELL_MONK_STAGGER_DAMAGE_AURA, AuraStaggerEffectTick))
            tickBefore = damageEffect->GetAmount();
        SpellEffectValue const tickAfter = tickBefore * newTotal / total;

        uint32 const tierBefore = stagger->GetId();
        SetStaggerPool(caster, stagger, newTotal, tickAfter);

        BotAI::NoteStaggerCleared(caster, GetSpellInfo()->Id, cleared, total, newTotal);   // item 1142

        Aura const* after = FindExistingStaggerEffect(caster);
        TC_LOG_DEBUG("spells.monk", "Purifying Brew 119582: {} cleared {:.0f} ({}% of the pool, minimum {}% of max health {}): pool {:.0f} -> {:.0f}, tick {:.0f} -> {:.0f}, stagger {} -> {}",
            caster->GetName(), cleared, clearPct, minPct, caster->GetMaxHealth(), total, newTotal, tickBefore, tickAfter, tierBefore, after ? after->GetId() : 0);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_monk_purifying_brew::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// Keg Smash and Tiger Palm reduce the remaining cooldown on the Brews. Celestial Infusion shares
// Celestial Brew's charge category, Purifying Brew is the "Class - Monk - Brewmaster Brews" charge category.
void ReduceBrewCooldowns(Unit* caster, SpellEffectValue seconds, uint32 bySpellId)
{
    Milliseconds const reduction(int64(seconds * 1000.0));
    if (reduction <= 0ms)
        return;

    SpellHistory* history = caster->GetSpellHistory();
    uint32 const purifyingBrewCharges = sSpellMgr->AssertSpellInfo(SPELL_MONK_PURIFYING_BREW, DIFFICULTY_NONE)->ChargeCategoryId;
    int32 const recoveryBefore = history->GetChargeRecoveryRemaining(purifyingBrewCharges);

    for (uint32 brew : { SPELL_MONK_PURIFYING_BREW, SPELL_MONK_CELESTIAL_BREW, SPELL_MONK_FORTIFYING_BREW, SPELL_MONK_BLACK_OX_BREW })
        history->ModifyCooldown(brew, -reduction);

    TC_LOG_TRACE("spells.monk", "Brews: {} cooldowns reduced by {} ms by spell {}, Purifying Brew next charge in {} -> {} ms ({} charges)",
        caster->GetName(), reduction.count(), bySpellId, recoveryBefore, history->GetChargeRecoveryRemaining(purifyingBrewCharges), history->GetCharges(purifyingBrewCharges));
}

// Keg Smash and Blackout Kick grant Shuffle for some seconds: a grant never shortens the Shuffle that is up
void GrantShuffle(Unit* caster, SpellEffectValue seconds, uint32 bySpellId)
{
    int32 const duration = int32(seconds * 1000.0);
    if (duration <= 0)
        return;

    AuraEffect const* staggerEffect = caster->GetAuraEffect(SPELL_MONK_STAGGER, EFFECT_0);
    SpellEffectValue const staggerBefore = staggerEffect ? staggerEffect->GetAmount() : 0.0;

    if (Aura* shuffle = caster->GetAura(SPELL_MONK_SHUFFLE))
    {
        if (shuffle->GetDuration() < duration)
        {
            if (shuffle->GetMaxDuration() < duration)
                shuffle->SetMaxDuration(duration);
            shuffle->SetDuration(duration);
        }
    }
    else
        caster->CastSpell(caster, SPELL_MONK_SHUFFLE, CastSpellExtraArgs(TRIGGERED_FULL_MASK).AddSpellMod(SPELLVALUE_DURATION, duration));

    staggerEffect = caster->GetAuraEffect(SPELL_MONK_STAGGER, EFFECT_0);
    TC_LOG_TRACE("spells.monk", "Shuffle 215479: {} granted {} ms by spell {}, Stagger 115069 effect 0 {} -> {}",
        caster->GetName(), duration, bySpellId, staggerBefore, staggerEffect ? staggerEffect->GetAmount() : 0.0);
}

// 121253 - Keg Smash
class spell_monk_keg_smash : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_5 } })
            && ValidateSpellInfo({ SPELL_MONK_SHUFFLE, SPELL_MONK_SHUFFLE_TALENT, SPELL_MONK_STAGGER, SPELL_MONK_PURIFYING_BREW });
    }

    void HandleBrewCooldowns(SpellEffIndex /*effIndex*/) const
    {
        ReduceBrewCooldowns(GetCaster(), GetEffectValue(), GetSpellInfo()->Id);
    }

    void HandleShuffle(SpellEffIndex /*effIndex*/) const
    {
        // Shuffle 322120 is a dummy aura talent: only its owner gains Shuffle
        if (!GetCaster()->HasAura(SPELL_MONK_SHUFFLE_TALENT))
            return;

        GrantShuffle(GetCaster(), GetEffectValue(), GetSpellInfo()->Id);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_monk_keg_smash::HandleBrewCooldowns, EFFECT_3, SPELL_EFFECT_DUMMY);
        OnEffectHitTarget += SpellEffectFn(spell_monk_keg_smash::HandleShuffle, EFFECT_5, SPELL_EFFECT_DUMMY);
    }
};

// 205523 - Blackout Kick (Brewmaster)
class spell_monk_blackout_kick : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_1 } })
            && ValidateSpellInfo({ SPELL_MONK_SHUFFLE, SPELL_MONK_SHUFFLE_TALENT, SPELL_MONK_STAGGER });
    }

    bool Load() override
    {
        // Shuffle 322120 is a dummy aura talent: only its owner gains Shuffle from Blackout Kick
        return GetCaster()->HasAura(SPELL_MONK_SHUFFLE_TALENT);
    }

    void HandleShuffle(SpellEffIndex /*effIndex*/) const
    {
        GrantShuffle(GetCaster(), GetEffectInfo(EFFECT_1).CalcValue(GetCaster()), GetSpellInfo()->Id);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_monk_blackout_kick::HandleShuffle, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 100780 - Tiger Palm
class spell_monk_tiger_palm : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_2 } })
            && ValidateSpellInfo({ SPELL_MONK_BREWMASTER_MONK, SPELL_MONK_PURIFYING_BREW });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_MONK_BREWMASTER_MONK);
    }

    void HandleBrewCooldowns(SpellEffIndex /*effIndex*/) const
    {
        ReduceBrewCooldowns(GetCaster(), GetEffectValue(), GetSpellInfo()->Id);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_monk_tiger_palm::HandleBrewCooldowns, EFFECT_2, SPELL_EFFECT_DUMMY);
    }
};

// 195630 - Elusive Brawler
class spell_monk_elusive_brawler : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_ONE_WITH_THE_WIND });
    }

    void HandleAfterProc(AuraEffect* /*aurEff*/, ProcEventInfo& /*eventInfo*/)
    {
        Unit* owner = GetTarget();
        bool kept = false;
        if (AuraEffect const* oneWithTheWind = owner->GetAuraEffect(SPELL_MONK_ONE_WITH_THE_WIND, EFFECT_0))
            kept = roll_chance(oneWithTheWind->GetAmount());

        if (!kept)
            Remove();
    }

    void Register() override
    {
        AfterEffectProc += AuraEffectProcFn(spell_monk_elusive_brawler::HandleAfterProc, EFFECT_0, SPELL_AURA_MOD_DODGE_PERCENT);
    }
};

// 117906 - Mastery: Elusive Brawler
class spell_monk_mastery_elusive_brawler : public AuraScript
{
    bool CheckProc(AuraEffect const* /*aurEff*/, ProcEventInfo& eventInfo)
    {
        // stacks come from melee hits taken and from Blackout Kick, not from other melee abilities dealt
        if (eventInfo.GetTypeMask() & PROC_FLAG_DEAL_MELEE_ABILITY)
            return eventInfo.GetSpellInfo() && eventInfo.GetSpellInfo()->Id == SPELL_MONK_BREWMASTER_BLACKOUT_KICK;
        return true;
    }

    void Register() override
    {
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_monk_mastery_elusive_brawler::CheckProc, EFFECT_2, SPELL_AURA_PROC_TRIGGER_SPELL);
    }
};

// 116841 - Tiger's Lust
class spell_monk_tigers_lust : public SpellScript
{
    void HandleRemoveImpairingAuras(SpellEffIndex /*effIndex*/)
    {
        GetHitUnit()->RemoveMovementImpairingAuras(true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_monk_tigers_lust::HandleRemoveImpairingAuras, EFFECT_0, SPELL_EFFECT_APPLY_AURA);
    }
};

// Mistweaver: Renewing Mist, Enveloping Mist, Thunder Focus Tea, Mana Tea and Invigorating Mists.

namespace
{
// The caster's group members (the caster alone when it has no group) on its map, alive.
std::vector<Unit*> MistweaverGroupMembers(Unit* caster)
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

// Misty Coalescence 1268817: "Renewing Mist healing is increased by up to $s1% in proportion to its coverage on yourself and your
// allies." EFFECT_0 (300) is the most, EFFECT_1 (20) the coverage that reaches it: the bonus is EFFECT_0 x min(n, EFFECT_1) /
// EFFECT_1 % for n group members (the monk included) carrying the monk's 119611. Returns the bonus % and the member count.
std::pair<float, uint32> MistyCoalescenceBonus(Unit* caster)
{
    AuraEffect const* most = caster->GetAuraEffect(SPELL_MONK_MISTY_COALESCENCE, EFFECT_0);
    AuraEffect const* coverage = caster->GetAuraEffect(SPELL_MONK_MISTY_COALESCENCE, EFFECT_1);
    if (!most || !coverage || coverage->GetAmount() <= 0)
        return { 0.0f, 0 };

    uint32 covered = 0;
    for (Unit* member : MistweaverGroupMembers(caster))
        if (member->HasAura(SPELL_MONK_RENEWING_MIST, caster->GetGUID()))
            ++covered;

    float const full = float(coverage->GetAmount());
    return { float(most->GetAmount()) * std::min(float(covered), full) / full, covered };
}

// Alive members of the caster's group (the caster alone when it has no group) within `radius` of the caster and in its line of
// sight: the injured ones first, each part in a random order.
std::vector<Unit*> GroupMembersNearInjuredFirst(Unit* caster, float radius, uint32* injuredCount)
{
    std::vector<Unit*> injured;
    std::vector<Unit*> healthy;
    for (Unit* member : MistweaverGroupMembers(caster))
        if (caster->IsWithinDistInMap(member, radius) && caster->IsWithinLOSInMap(member))
            (member->IsFullHealth() ? healthy : injured).push_back(member);
    Trinity::Containers::RandomShuffle(injured);
    Trinity::Containers::RandomShuffle(healthy);
    if (injuredCount)
        *injuredCount = uint32(injured.size());
    injured.insert(injured.end(), healthy.begin(), healthy.end());
    return injured;
}

// Crane Style 446260: Gust of Mists 191894 on `count` distinct group members within the Crane Style radius (446264 EFFECT_0, radius
// index 23 = 40 yd). The client text names allies, not injured allies: injured members are picked first and full-health members
// fill the rest, as the core's smart heals do (Trinity::SelectRandomInjuredTargets).
uint32 CastCraneStyleGusts(Unit* caster, uint32 count, uint32 bySpell)
{
    // 446264 EFFECT_0's radius indexes are 0 and 23: the area target's (second) one is the 40 yd
    float const radius = sSpellMgr->AssertSpellInfo(SPELL_MONK_CRANE_STYLE_AREA, DIFFICULTY_NONE)->GetEffect(EFFECT_0).CalcRadius(caster, SpellTargetIndex::TargetB).Max;
    uint32 injured = 0;
    std::vector<Unit*> targets = GroupMembersNearInjuredFirst(caster, radius, &injured);
    if (targets.size() > count)
        targets.resize(count);
    std::string names;
    for (Unit* target : targets)
    {
        caster->CastSpell(target, SPELL_MONK_GUST_OF_MISTS_HEAL, CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK });
        names += (names.empty() ? "" : ",") + target->GetName();
    }
    TC_LOG_INFO("spells.cast", "MonkMistweaver: Crane Style 446260 of {} after {}: Gust of Mists 191894 on {} of {} wanted ({} injured in range) [{}]",
        caster->GetName(), bySpell, targets.size(), count, injured, names);
    return uint32(targets.size());
}
}

// 115151 - Renewing Mist
// Both effects are dummies (DB2 SpellEffect: Effect 3, ImplicitTarget 21): the cast applies the heal-over-time 119611 to its
// target with the monk as the aura caster. Thunder Focus Tea's flat duration modifier (116680 EFFECT_2, class mask 0x800000)
// matches 119611, so the empowered cast lands with +10 s.
class spell_monk_renewing_mist : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_RENEWING_MIST });
    }

    void HandleDummy(SpellEffIndex /*effIndex*/) const
    {
        GetCaster()->CastSpell(GetHitUnit(), SPELL_MONK_RENEWING_MIST, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_GCD | TRIGGERED_IGNORE_POWER_COST | TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_IGNORE_CAST_TIME | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell()
        });
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_monk_renewing_mist::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 119611 - Renewing Mist (heal over time)
// "If Renewing Mist heals a target past maximum health, it will travel to another injured ally within $119607A2 yds"
// (119607 EFFECT_1 radius index 9 = 20 yd). When the coming tick heals past maximum health, the aura moves with its remaining
// duration to the most injured member of the caster's group within that radius that does not carry the caster's 119611.
class spell_monk_renewing_mist_hot : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_MONK_RENEWING_MIST_JUMP, EFFECT_1 } });
    }

    void HandlePeriodic(AuraEffect const* aurEff)
    {
        Unit* caster = GetCaster();
        Unit* target = GetTarget();
        if (!caster || !caster->IsAlive() || !target->IsAlive())
            return;

        // the tick is about to heal: the same estimate AuraEffect::HandlePeriodicHealAurasTick makes before its crit roll
        int32 heal = caster->SpellHealingBonusDone(target, GetSpellInfo(), std::max(aurEff->GetAmountAsInt(), 0), DOT, aurEff->GetSpellEffectInfo(), 1, nullptr, aurEff);
        heal = target->SpellHealingBonusTaken(caster, GetSpellInfo(), heal, DOT);
        if (target->GetHealth() + uint64(std::max(heal, 0)) <= target->GetMaxHealth())
            return;

        int32 remaining = GetDuration();
        if (remaining < aurEff->GetPeriod())
            return;

        // EFFECT_1's radius indexes are 12 (100 yd, the TARGET_DEST_TARGET_ALLY target) and 9 (20 yd, the area target): $119607A2 is 20 yd
        float const radius = sSpellMgr->AssertSpellInfo(SPELL_MONK_RENEWING_MIST_JUMP, DIFFICULTY_NONE)->GetEffect(EFFECT_1).CalcRadius(caster, SpellTargetIndex::TargetB).Max;
        Unit* next = nullptr;
        for (Unit* member : MistweaverGroupMembers(caster))
        {
            if (member == target || member->IsFullHealth() || !target->IsWithinDist(member, radius) || !target->IsWithinLOSInMap(member))
                continue;
            if (member->HasAura(SPELL_MONK_RENEWING_MIST, caster->GetGUID()))
                continue;
            if (!next || member->GetHealthPct() < next->GetHealthPct())
                next = member;
        }
        if (!next)
            return;

        caster->CastSpell(next, SPELL_MONK_RENEWING_MIST, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .SpellValueOverrides = { { SPELLVALUE_DURATION, remaining } }
        });
        TC_LOG_INFO("spells.cast", "MonkMistweaver: Renewing Mist 119611 of {} jumps from {} (tick {} past maximum health) to {} with {} ms left",
            caster->GetName(), target->GetName(), heal, next->GetName(), remaining);
        // this tick still heals the current target; the aura expires right after it
        SetDuration(0);
    }

    // Misty Coalescence 1268817 (see MistyCoalescenceBonus): SpellHealingBonusDone runs this for the tick and for the overheal
    // estimate above, so both use the same amount.
    void CalcMistyCoalescence(AuraEffect const* /*aurEff*/, Unit* /*victim*/, int32& /*healing*/, int32& /*flatMod*/, float& pctMod) const
    {
        if (Unit* caster = GetCaster())
            if (float const bonus = MistyCoalescenceBonus(caster).first; bonus > 0.0f)
                AddPct(pctMod, bonus);
    }

    void LogMistyCoalescence(AuraEffect const* aurEff) const
    {
        Unit* caster = GetCaster();
        if (!caster || !caster->HasAura(SPELL_MONK_MISTY_COALESCENCE))
            return;
        auto [bonus, covered] = MistyCoalescenceBonus(caster);
        TC_LOG_INFO("spells.cast", "MonkMistweaver: Misty Coalescence 1268817 of {}: 119611 on {} members, tick on {} +{:.0f}% (base amount {})",
            caster->GetName(), covered, GetTarget()->GetName(), bonus, aurEff->GetAmountAsInt());
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_monk_renewing_mist_hot::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_HEAL);
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_monk_renewing_mist_hot::LogMistyCoalescence, EFFECT_0, SPELL_AURA_PERIODIC_HEAL);
        DoEffectCalcDamageAndHealing += AuraEffectCalcHealingFn(spell_monk_renewing_mist_hot::CalcMistyCoalescence, EFFECT_0, SPELL_AURA_PERIODIC_HEAL);
    }
};

// 124682 - Enveloping Mist, 274062 - Enveloping Mist (Thunder Focus Tea heal)
// EFFECT_2 of both is a direct heal on TARGET_UNIT_DEST_AREA_ALLY (radius index 48 = 60 yd) that would heal every friendly unit
// around the target, guards included. The client text gives base Enveloping Mist no direct heal and the Thunder Focus Tea cast
// "Immediately heals for $274062s1" (274062 EFFECT_0, the single-target heal): the area effect heals nobody.
class spell_monk_enveloping_mist_area : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets) const
    {
        targets.clear();
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_monk_enveloping_mist_area::FilterTargets, EFFECT_2, TARGET_UNIT_DEST_AREA_ALLY);
    }
};

// 124682 - Enveloping Mist
// Thunder Focus Tea: "Enveloping Mist: Immediately heals for $274062s1 and is instant cast" - an empowered cast heals its
// target through 274062. The empowerment is read before the cast phase: Thunder Focus Tea drops at the finish phase.
class spell_monk_enveloping_mist : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_THUNDER_FOCUS_TEA, SPELL_MONK_ENVELOPING_MIST_TFT_HEAL });
    }

    void CheckEmpowered()
    {
        _empowered = !GetSpell()->IsTriggered() && GetCaster()->HasAura(SPELL_MONK_THUNDER_FOCUS_TEA);
    }

    void HandleHit(SpellEffIndex /*effIndex*/) const
    {
        if (!_empowered)
            return;

        GetCaster()->CastSpell(GetHitUnit(), SPELL_MONK_ENVELOPING_MIST_TFT_HEAL, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_GCD | TRIGGERED_IGNORE_POWER_COST | TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_IGNORE_CAST_TIME | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell()
        });
    }

    void Register() override
    {
        BeforeCast += SpellCastFn(spell_monk_enveloping_mist::CheckEmpowered);
        OnEffectHitTarget += SpellEffectFn(spell_monk_enveloping_mist::HandleHit, EFFECT_0, SPELL_EFFECT_APPLY_AURA);
    }

    bool _empowered = false;
};

// 116680 - Thunder Focus Tea
// "empowering your next spell cast": the aura (CumulativeAura 1, ProcTypeMask 87056) is consumed by the first Enveloping Mist,
// Renewing Mist or Rising Sun Kick. Its spell_proc row uses the stack as the charge at the finish phase, after the empowered
// cast used the modifiers (EFFECT_2 Renewing Mist duration, EFFECT_5 Enveloping Mist cast time). EFFECT_0 (-9000, a dummy)
// is Rising Sun Kick's cooldown reduction, applied here.
class spell_monk_thunder_focus_tea : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_RISING_SUN_KICK, SPELL_MONK_ENVELOPING_MIST, SPELL_MONK_RENEWING_MIST_CAST });
    }

    bool CheckProc(ProcEventInfo& eventInfo) const
    {
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        if (!spellInfo)
            return false;
        switch (spellInfo->Id)
        {
            case SPELL_MONK_ENVELOPING_MIST:
            case SPELL_MONK_RENEWING_MIST_CAST:
            case SPELL_MONK_RISING_SUN_KICK:
                return true;
            default:
                return false;
        }
    }

    void HandleProc(ProcEventInfo& eventInfo) const
    {
        Unit* target = GetTarget();
        uint32 spellId = eventInfo.GetSpellInfo()->Id;
        if (spellId == SPELL_MONK_RISING_SUN_KICK)
        {
            // Rising Sun Kick recovers through its charge category (SpellCategories ChargeCategory 1518: 1 charge, 10 s), so
            // ModifyCooldown on the spell is a no-op: the reduction moves the charge's recovery.
            if (AuraEffect const* cooldownMod = GetEffect(EFFECT_0))
            {
                SpellHistory* history = target->GetSpellHistory();
                uint32 const chargeCategory = sSpellMgr->AssertSpellInfo(SPELL_MONK_RISING_SUN_KICK, DIFFICULTY_NONE)->ChargeCategoryId;
                int32 const before = history->GetChargeRecoveryRemaining(chargeCategory);
                history->ModifyChargeRecoveryTime(chargeCategory, Milliseconds(cooldownMod->GetAmountAsInt()));
                TC_LOG_INFO("spells.cast", "MonkMistweaver: Thunder Focus Tea 116680 of {} Rising Sun Kick charge category {} recovery {} ms -> {} ms ({} ms), charges {}/{}",
                    target->GetName(), chargeCategory, before, history->GetChargeRecoveryRemaining(chargeCategory), cooldownMod->GetAmountAsInt(),
                    history->GetCharges(chargeCategory), history->GetMaxCharges(chargeCategory));
            }
        }

        TC_LOG_INFO("spells.cast", "MonkMistweaver: Thunder Focus Tea 116680 of {} consumed by {}", target->GetName(), spellId);
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_monk_thunder_focus_tea::CheckProc);
        OnProc += AuraProcFn(spell_monk_thunder_focus_tea::HandleProc);
    }
};

// 115869 - Mana Tea (passive)
// "For every ${$c*$s1} Mana you spend, you gain 1 stack of Mana Tea, with a chance equal to your critical strike chance to
// generate 1 extra stack." $c is the spell's own power cost (SpellPower: PowerCostPct 1, of base mana) and $s1 is EFFECT_0
// (10), so one stack per 10% of base mana spent. The spell_proc row procs once per cast (cast phase); the stacks are 115867.
class spell_monk_mana_tea_passive : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_MANA_TEA_STACKS });
    }

    bool CheckProc(ProcEventInfo& eventInfo) const
    {
        Spell const* spell = eventInfo.GetProcSpell();
        if (!spell)
            return false;
        Optional<int32> cost = spell->GetPowerTypeCostAmount(POWER_MANA);
        return cost && *cost > 0;
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo& eventInfo)
    {
        Unit* target = GetTarget();
        Optional<SpellPowerCost> c = GetSpellInfo()->CalcPowerCost(POWER_MANA, false, target, GetSpellInfo()->GetSchoolMask());
        int32 const perStack = (c ? c->Amount : 0) * aurEff->GetAmountAsInt();
        if (perStack <= 0)
            return;

        _manaSpent += *eventInfo.GetProcSpell()->GetPowerTypeCostAmount(POWER_MANA);
        while (_manaSpent >= perStack)
        {
            _manaSpent -= perStack;
            uint32 stacks = 1;
            if (Player const* player = target->ToPlayer())
                if (roll_chance(float(*player->m_activePlayerData->SpellCritPercentage)))
                    ++stacks;
            for (uint32 i = 0; i < stacks; ++i)
                target->CastSpell(target, SPELL_MONK_MANA_TEA_STACKS, CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK });

            Aura const* tea = target->GetAura(SPELL_MONK_MANA_TEA_STACKS);
            TC_LOG_INFO("spells.cast", "MonkMistweaver: Mana Tea 115867 of {} +{} (per {} mana spent) now {} stacks",
                target->GetName(), stacks, perStack, tea ? tea->GetStackAmount() : 0);
        }
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_monk_mana_tea_passive::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_monk_mana_tea_passive::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }

    int32 _manaSpent = 0;
};

// 115294 - Mana Tea (channel)
// "Consumes 1 stack of Mana Tea per $t1 sec to restore $s1 Mana": the channel lasts one period (500 ms) per 115867 stack
// and every EFFECT_0 energize tick consumes one stack; at 0 stacks the channel ends.
class spell_monk_mana_tea_channel : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ SPELL_MONK_MANA_TEA_STACKS }) && ValidateSpellEffect({ { spellInfo->Id, EFFECT_0 } });
    }

    void SetChannelDuration()
    {
        Aura const* tea = GetCaster()->GetAura(SPELL_MONK_MANA_TEA_STACKS);
        int32 const period = GetSpellInfo()->GetEffect(EFFECT_0).ApplyAuraPeriod;
        if (tea && period > 0)
            GetSpell()->SetSpellValue({ SPELLVALUE_DURATION, int32(tea->GetStackAmount()) * period });
    }

    void Register() override
    {
        OnCast += SpellCastFn(spell_monk_mana_tea_channel::SetChannelDuration);
    }
};

class spell_monk_mana_tea_channel_aura : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_MANA_TEA_STACKS });
    }

    void HandlePeriodic(AuraEffect const* aurEff)
    {
        Unit* target = GetTarget();
        Aura* tea = target->GetAura(SPELL_MONK_MANA_TEA_STACKS);
        if (!tea)
        {
            PreventDefaultAction();
            SetDuration(0);
            return;
        }

        uint8 left = tea->GetStackAmount() - 1;
        TC_LOG_INFO("spells.cast", "MonkMistweaver: Mana Tea 115294 of {} restores {} mana ({} -> {} of {}), {} stacks left",
            target->GetName(), aurEff->GetAmountAsInt(), target->GetPower(POWER_MANA),
            std::min<int64>(int64(target->GetPower(POWER_MANA)) + aurEff->GetAmountAsInt(), target->GetMaxPower(POWER_MANA)),
            target->GetMaxPower(POWER_MANA), left);
        tea->ModStackAmount(-1);
        if (!left)
            SetDuration(0);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_monk_mana_tea_channel_aura::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_ENERGIZE);
    }
};

// 116670 - Vivify
// Invigorating Mists 274586: "Vivify heals all allies with your Renewing Mist active for $425804s1." The talent's effects are
// two dummies (no trigger spell), so Vivify casts 425804 here.
class spell_monk_invigorating_mists : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_INVIGORATING_MISTS, SPELL_MONK_INVIGORATING_MISTS_HEAL });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_MONK_INVIGORATING_MISTS);
    }

    void HandleAfterCast() const
    {
        Unit* target = GetExplTargetUnit();
        if (!target)
            target = GetCaster();
        GetCaster()->CastSpell(target, SPELL_MONK_INVIGORATING_MISTS_HEAL, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_GCD | TRIGGERED_IGNORE_POWER_COST | TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_IGNORE_CAST_TIME | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell()
        });
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_monk_invigorating_mists::HandleAfterCast);
    }
};

// 425804 - Invigorating Mists
// EFFECT_0 heals TARGET_UNIT_DEST_AREA_ALLY (60 yd): only the caster's group members carrying the caster's 119611.
class spell_monk_invigorating_mists_heal : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_RENEWING_MIST });
    }

    void FilterTargets(std::list<WorldObject*>& targets) const
    {
        Unit* caster = GetCaster();
        Player* player = caster->ToPlayer();
        bool const grouped = player && player->GetGroup();
        targets.remove_if([caster, grouped](WorldObject const* object)
        {
            Unit const* unit = object->ToUnit();
            if (!unit || !unit->HasAura(SPELL_MONK_RENEWING_MIST, caster->GetGUID()))
                return true;
            return grouped ? !unit->IsInRaidWith(caster) : unit != caster;
        });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_monk_invigorating_mists_heal::FilterTargets, EFFECT_0, TARGET_UNIT_DEST_AREA_ALLY);
    }
};

// Mistweaver: the passives a Mistweaver has by level 31 whose effects are dummies.

// 117907 - Mastery: Gust of Mists
// "Renewing Mist and Enveloping Mist cause a gust of healing mists, instantly healing the primary target for $191894s1." EFFECT_0
// and EFFECT_1 are dummies with no trigger spell; EFFECT_2 adds the mastery-scaled bonus coefficient to 191894 (class mask word 3
// 0x4000; 191894's own coefficient is a 0.001 placeholder, so the flat modifier of 0.31185 per mastery point is the coefficient).
// The spell_proc row (hit phase) and the check below limit it to the monk's own Renewing Mist 115151 / Enveloping Mist
// 124682 cast, which hits one target: Vivify, Soothing Mist and Rising Sun Kick give no gust.
class spell_monk_mastery_gust_of_mists : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_GUST_OF_MISTS_HEAL });
    }

    bool CheckProc(ProcEventInfo& eventInfo) const
    {
        Spell const* spell = eventInfo.GetProcSpell();
        if (!spell || spell->IsTriggered() || !eventInfo.GetActionTarget())
            return false;
        uint32 const spellId = spell->GetSpellInfo()->Id;
        return spellId == SPELL_MONK_RENEWING_MIST_CAST || spellId == SPELL_MONK_ENVELOPING_MIST;
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo& eventInfo) const
    {
        Unit* target = eventInfo.GetActionTarget();
        GetTarget()->CastSpell(target, SPELL_MONK_GUST_OF_MISTS_HEAL, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringAura = aurEff
        });
        TC_LOG_INFO("spells.cast", "MonkMistweaver: Gust of Mists 191894 of {} on {} after {}", GetTarget()->GetName(), target->GetName(),
            eventInfo.GetSpellInfo()->Id);
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_monk_mastery_gust_of_mists::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_monk_mastery_gust_of_mists::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 116645 - Teachings of the Monastery
// "Tiger Palm causes your next Blackout Kick to strike an additional time dealing $228649s1 Physical damage, stacking up to
// $202090u. Blackout Kick has a $s1% chance to reset the remaining cooldown on Rising Sun Kick." The spell_proc row (hit phase,
// triggered casts too) passes Tiger Palm 100780 and Blackout Kick 100784 / 228649 hits: a Tiger Palm cast adds one 202090 stack
// (its second Way of the Crane strike adds none), the first Blackout Kick 100784 hit consumes the stacks into one 228649 strike
// per stack on that target 100 ms apart, and every Blackout Kick impact (228649 included) rolls EFFECT_0 (12%) for the reset.
class spell_monk_teachings_of_the_monastery : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_TEACHINGS_OF_THE_MONASTERY_STACKS, SPELL_MONK_BLACKOUT_KICK_TEACHINGS, SPELL_MONK_RISING_SUN_KICK });
    }

    bool CheckProc(ProcEventInfo& eventInfo) const
    {
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        if (!spellInfo || !eventInfo.GetActionTarget())
            return false;
        switch (spellInfo->Id)
        {
            case SPELL_MONK_TIGER_PALM:
                return eventInfo.GetProcSpell() && !eventInfo.GetProcSpell()->IsTriggered();
            case SPELL_MONK_BLACKOUT_KICK:
            case SPELL_MONK_BLACKOUT_KICK_TEACHINGS:
                return true;
            default:
                return false;
        }
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo& eventInfo) const
    {
        Unit* monk = GetTarget();
        Unit* victim = eventInfo.GetActionTarget();
        uint32 const spellId = eventInfo.GetSpellInfo()->Id;
        if (spellId == SPELL_MONK_TIGER_PALM)
        {
            monk->CastSpell(monk, SPELL_MONK_TEACHINGS_OF_THE_MONASTERY_STACKS, CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK });
            Aura const* stacks = monk->GetAura(SPELL_MONK_TEACHINGS_OF_THE_MONASTERY_STACKS);
            TC_LOG_INFO("spells.cast", "MonkMistweaver: Teachings of the Monastery 202090 of {} now {} stacks (Tiger Palm)", monk->GetName(),
                stacks ? stacks->GetStackAmount() : 0);
            return;
        }

        if (spellId == SPELL_MONK_BLACKOUT_KICK)
        {
            if (Aura* stacks = monk->GetAura(SPELL_MONK_TEACHINGS_OF_THE_MONASTERY_STACKS))
            {
                uint8 const count = stacks->GetStackAmount();
                stacks->Remove();
                ObjectGuid const victimGuid = victim->GetGUID();
                for (uint8 i = 0; i < count; ++i)
                {
                    monk->m_Events.AddEventAtOffset([monk, victimGuid]()
                    {
                        Unit* target = ObjectAccessor::GetUnit(*monk, victimGuid);
                        if (!target || !target->IsAlive() || !monk->IsAlive())
                            return;
                        monk->CastSpell(target, SPELL_MONK_BLACKOUT_KICK_TEACHINGS, CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK });
                    }, Milliseconds(100 * (i + 1)));
                }
                TC_LOG_INFO("spells.cast", "MonkMistweaver: Teachings of the Monastery 202090 of {} consumed {} stacks by Blackout Kick on {}",
                    monk->GetName(), count, victim->GetName());
            }
        }

        // Rising Sun Kick recovers through its charge category (SpellCategories ChargeCategory 1518: 1 charge, 10 s).
        SpellHistory* history = monk->GetSpellHistory();
        uint32 const chargeCategory = sSpellMgr->AssertSpellInfo(SPELL_MONK_RISING_SUN_KICK, DIFFICULTY_NONE)->ChargeCategoryId;
        bool const onCooldown = history->HasCooldown(SPELL_MONK_RISING_SUN_KICK)
            || (chargeCategory && history->GetCharges(chargeCategory) < history->GetMaxCharges(chargeCategory));
        bool const reset = roll_chance(aurEff->GetAmount());
        if (reset && onCooldown)
        {
            history->ResetCooldown(SPELL_MONK_RISING_SUN_KICK, true);
            if (chargeCategory)
                history->ResetCharges(chargeCategory);
        }
        TC_LOG_INFO("spells.cast", "MonkMistweaver: Teachings of the Monastery 116645 of {} Blackout Kick {} impact on {}: reset roll {} ({}%), Rising Sun Kick {}",
            monk->GetName(), spellId, victim->GetName(), reset ? "hit" : "miss", aurEff->GetAmountAsInt(),
            !onCooldown ? "ready" : reset ? "cooldown reset" : "on cooldown");
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_monk_teachings_of_the_monastery::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_monk_teachings_of_the_monastery::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 388023 - Ancient Teachings
// "Your Tiger Palm, Blackout Kick, Rising Sun Kick, [Jadefire Stomp, ]and Crackling Jade Lightning heal up to $s2 injured allies
// within $388024A1 yds for $s1% of the damage done, split evenly among them." The spell_proc row (family mask: Tiger Palm
// 0x400, Blackout Kick 100784 / 228649 0x10 in word 0; Rising Sun Kick 185099 0x80, Crackling Jade Lightning 0x1 in word 1;
// hit phase, triggered casts too) passes the damage; 388024 carries EFFECT_0's current amount (Jadefire Teachings adds to it
// through its label) of that damage, and its script splits it over up to EFFECT_1 injured group members.
class spell_monk_ancient_teachings : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_ANCIENT_TEACHINGS_HEAL }) && ValidateSpellEffect({ { SPELL_MONK_ANCIENT_TEACHINGS, EFFECT_1 } });
    }

    bool CheckProc(ProcEventInfo& eventInfo) const
    {
        DamageInfo const* damageInfo = eventInfo.GetDamageInfo();
        return damageInfo && damageInfo->GetDamage() > 0;
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo& eventInfo) const
    {
        Unit* monk = GetTarget();
        AuraEffect const* targets = GetEffect(EFFECT_1);
        uint32 const damage = eventInfo.GetDamageInfo()->GetDamage();
        // Emperor's Elixir 1268807: "Releases a Jadefire Stomp infront of you that transfers damage into Ancient Teachings at $s2%
        // effectiveness" - its Jadefire Stomp 1248815 (word 0 0x4000) heals for EFFECT_1 (20%) of the damage.
        float share = aurEff->GetAmount();
        if (eventInfo.GetSpellInfo() && eventInfo.GetSpellInfo()->Id == SPELL_MONK_JADEFIRE_STOMP_DAMAGE)
        {
            AuraEffect const* elixir = monk->GetAuraEffect(SPELL_MONK_EMPERORS_ELIXIR, EFFECT_1);
            if (!elixir)
                return;
            share = elixir->GetAmount();
        }
        int32 const heal = int32(CalculatePct(damage, share));
        if (heal <= 0 || !targets)
            return;

        monk->CastSpell(monk, SPELL_MONK_ANCIENT_TEACHINGS_HEAL, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringAura = aurEff,
            .SpellValueOverrides = { { SPELLVALUE_BASE_POINT0, heal }, { SPELLVALUE_MAX_TARGETS, targets->GetAmountAsInt() } }
        });
        TC_LOG_INFO("spells.cast", "MonkMistweaver: Ancient Teachings 388023 of {}: {} damage by {} -> 388024 heal {} ({}%) over up to {}",
            monk->GetName(), damage, eventInfo.GetSpellInfo() ? eventInfo.GetSpellInfo()->Id : 0, heal, int32(share), targets->GetAmountAsInt());
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_monk_ancient_teachings::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_monk_ancient_teachings::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 388024 - Ancient Teachings, 389325 - Way of the Crane
// Both heal TARGET_UNIT_SRC_AREA_ALLY around the monk (radius index 23 = 40 yd) for the amount the proc passes in EFFECT_0's base
// points (SPELL_ATTR3_IGNORE_CASTER_MODIFIERS: it is already a share of the damage dealt), split evenly among up to
// SPELLVALUE_MAX_TARGETS members of the monk's group. Ancient Teachings heals "injured allies" only; Way of the Crane heals "nearby
// allies": injured members first, full-health members fill the rest (Trinity::SelectRandomInjuredTargets).
class spell_monk_damage_share_heal : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        Unit* caster = GetCaster();
        Player* player = caster->ToPlayer();
        bool const grouped = player && player->GetGroup();
        bool const injuredOnly = GetSpellInfo()->Id == SPELL_MONK_ANCIENT_TEACHINGS_HEAL;
        targets.remove_if([caster, grouped, injuredOnly](WorldObject const* object)
        {
            Unit const* unit = object->ToUnit();
            if (!unit || !unit->IsAlive() || (injuredOnly && unit->IsFullHealth()))
                return true;
            return grouped ? !unit->IsInRaidWith(caster) : unit != caster;
        });
        if (uint32 const maxTargets = GetSpellValue()->MaxAffectedTargets; maxTargets && targets.size() > maxTargets)
        {
            Trinity::SelectRandomInjuredTargets(targets, maxTargets, true, caster);
            Trinity::Containers::RandomResize(targets, maxTargets);
        }
        _targets = uint32(targets.size());
    }

    void SplitHeal()
    {
        if (_targets > 1)
            SetHitHeal(GetHitHeal() / int32(_targets));
        _healed += GetHitHeal();
    }

    void LogTargets() const
    {
        TC_LOG_INFO("spells.cast", "MonkMistweaver: heal {} of {} for {} split over {} targets ({} each before crit and healing taken)",
            GetSpellInfo()->Id, GetCaster()->GetName(), int64(GetSpellValue()->EffectBasePoints[EFFECT_0]), _targets, _targets ? _healed / int32(_targets) : 0);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_monk_damage_share_heal::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ALLY);
        OnHit += SpellHitFn(spell_monk_damage_share_heal::SplitHeal);
        AfterCast += SpellCastFn(spell_monk_damage_share_heal::LogTargets);
    }

    uint32 _targets = 0;
    int32 _healed = 0;
};

// 446260 - Crane Style
// "Spinning Crane Kick and Blackout Kick have a chance to kick up a Gust of Mist to heal $s2 $Lally:allies; within $446264A2 yds
// for $191894s1." The spell_proc row passes Blackout Kick (word 0 0x10) and Spinning Crane Kick 107270 (word 0 0x100) hits; the
// chance is the aura's procs-per-minute (SpellProcsPerMinute 404). The Rising Sun Kick part is spell_monk_crane_style_rising_sun_kick.
class spell_monk_crane_style : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_GUST_OF_MISTS_HEAL }) && ValidateSpellEffect({ { SPELL_MONK_CRANE_STYLE_AREA, EFFECT_0 } });
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo& eventInfo) const
    {
        CastCraneStyleGusts(GetTarget(), uint32(std::max(aurEff->GetAmountAsInt(), 0)), eventInfo.GetSpellInfo() ? eventInfo.GetSpellInfo()->Id : 0);
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_monk_crane_style::HandleProc, EFFECT_1, SPELL_AURA_DUMMY);
    }
};

// 107428 - Rising Sun Kick (Crane Style 446260)
// "Rising Sun Kick now kicks up a Gust of Mist to heal $s1 $Lally:allies; within $446264A2 yds for $191894s1." (EFFECT_0, 2):
// every cast, no chance roll.
class spell_monk_crane_style_rising_sun_kick : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_GUST_OF_MISTS_HEAL }) && ValidateSpellEffect({ { SPELL_MONK_CRANE_STYLE_AREA, EFFECT_0 } });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_MONK_CRANE_STYLE);
    }

    void HandleAfterCast() const
    {
        if (AuraEffect const* craneStyle = GetCaster()->GetAuraEffect(SPELL_MONK_CRANE_STYLE, EFFECT_0))
            CastCraneStyleGusts(GetCaster(), uint32(std::max(craneStyle->GetAmountAsInt(), 0)), GetSpellInfo()->Id);
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_monk_crane_style_rising_sun_kick::HandleAfterCast);
    }
};

// 100780 - Tiger Palm (Way of the Crane 388779)
// "Tiger Palms strike twice": EFFECT_2 (2) of the talent is the strike count. The monk's own Tiger Palm casts a triggered Tiger
// Palm on the same target for each strike after the first.
class spell_monk_way_of_the_crane_tiger_palm : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_MONK_WAY_OF_THE_CRANE, EFFECT_2 } });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_MONK_WAY_OF_THE_CRANE) && !GetSpell()->IsTriggered();
    }

    void HandleHit(SpellEffIndex /*effIndex*/) const
    {
        AuraEffect const* strikes = GetCaster()->GetAuraEffect(SPELL_MONK_WAY_OF_THE_CRANE, EFFECT_2);
        if (!strikes)
            return;
        for (int32 i = 1; i < strikes->GetAmountAsInt(); ++i)
            GetCaster()->CastSpell(GetHitUnit(), SPELL_MONK_TIGER_PALM, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_FULL_MASK,
                .TriggeringSpell = GetSpell()
            });
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_monk_way_of_the_crane_tiger_palm::HandleHit, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 100784 - Blackout Kick, 228649 - Blackout Kick (Way of the Crane 388779)
// "Blackout Kicks strike an additional $s5 targets at $s6% effectiveness": EFFECT_4 adds the chain targets (a generic flat
// modifier on class mask word 0 0x10, which also covers 228649); a target other than the cast's own takes EFFECT_5 (20%).
class spell_monk_way_of_the_crane_blackout_kick : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_MONK_WAY_OF_THE_CRANE, EFFECT_5 } });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_MONK_WAY_OF_THE_CRANE);
    }

    void HandleHit()
    {
        AuraEffect const* effectiveness = GetCaster()->GetAuraEffect(SPELL_MONK_WAY_OF_THE_CRANE, EFFECT_5);
        if (!effectiveness || GetHitUnit() == GetExplTargetUnit())
            return;
        int32 const full = GetHitDamage();
        SetHitDamage(int32(CalculatePct(full, effectiveness->GetAmount())));
        TC_LOG_INFO("spells.cast", "MonkMistweaver: Way of the Crane 388779 of {}: Blackout Kick {} extra target {} at {}% ({} of {})",
            GetCaster()->GetName(), GetSpellInfo()->Id, GetHitUnit()->GetName(), effectiveness->GetAmountAsInt(), GetHitDamage(), full);
    }

    void Register() override
    {
        OnHit += SpellHitFn(spell_monk_way_of_the_crane_blackout_kick::HandleHit);
    }
};

// 107270 - Spinning Crane Kick (Way of the Crane 388779)
// "Spinning Crane Kick heals $s4 nearby allies for $s1% of the damage done": each 107270 pulse sums the damage it dealt and casts
// Way of the Crane 389325 (the heal that, like Ancient Teachings 388024, ignores caster modifiers) for EFFECT_0 (280%) of it on
// EFFECT_3 (1) injured group member (spell_monk_damage_share_heal).
class spell_monk_way_of_the_crane_spinning_crane_kick : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_WAY_OF_THE_CRANE_HEAL }) && ValidateSpellEffect({ { SPELL_MONK_WAY_OF_THE_CRANE, EFFECT_3 } });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_MONK_WAY_OF_THE_CRANE);
    }

    void SumDamage()
    {
        _damage += std::max(GetHitDamage(), 0);
    }

    void HandleAfterCast() const
    {
        Unit* caster = GetCaster();
        AuraEffect const* pct = caster->GetAuraEffect(SPELL_MONK_WAY_OF_THE_CRANE, EFFECT_0);
        if (!pct || _damage <= 0)
            return;
        // EFFECT_3 is a plain dummy effect (no aura): its value is read from the spell
        int32 const targets = sSpellMgr->AssertSpellInfo(SPELL_MONK_WAY_OF_THE_CRANE, DIFFICULTY_NONE)->GetEffect(EFFECT_3).CalcValueAsInt(caster);
        int32 const heal = int32(CalculatePct(_damage, pct->GetAmount()));
        caster->CastSpell(caster, SPELL_MONK_WAY_OF_THE_CRANE_HEAL, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringSpell = GetSpell(),
            .SpellValueOverrides = { { SPELLVALUE_BASE_POINT0, heal }, { SPELLVALUE_MAX_TARGETS, std::max(targets, 1) } }
        });
        TC_LOG_INFO("spells.cast", "MonkMistweaver: Way of the Crane 388779 of {}: Spinning Crane Kick 107270 dealt {} -> 389325 heal {} ({}%)",
            caster->GetName(), _damage, heal, pct->GetAmountAsInt());
    }

    void Register() override
    {
        AfterHit += SpellHitFn(spell_monk_way_of_the_crane_spinning_crane_kick::SumDamage);
        AfterCast += SpellCastFn(spell_monk_way_of_the_crane_spinning_crane_kick::HandleAfterCast);
    }

    int32 _damage = 0;
};

// 122280 - Healing Elixir
// "You consume a healing elixir when you drop below $s1% health or generate excess healing elixirs, instantly healing you for
// $428439s1% of your maximum health. You generate $s2 healing elixir every $t2 sec, stacking up to $s3 times." EFFECT_0 (40) is
// the health threshold, EFFECT_1 (a 30 s periodic dummy, 1) the elixirs generated per period, EFFECT_2 (2) the most held. The
// elixirs are counted here; the aura starts full.
class spell_monk_healing_elixir : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ SPELL_MONK_HEALING_ELIXIR_HEAL }) && ValidateSpellEffect({ { spellInfo->Id, EFFECT_2 } });
    }

    int32 MaxElixirs() const
    {
        AuraEffect const* most = GetEffect(EFFECT_2);
        return most ? most->GetAmountAsInt() : 0;
    }

    void HandleApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        _elixirs = MaxElixirs();
    }

    void Drink(char const* why)
    {
        Unit* monk = GetTarget();
        --_elixirs;
        monk->CastSpell(monk, SPELL_MONK_HEALING_ELIXIR_HEAL, CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK });
        TC_LOG_INFO("spells.cast", "MonkMistweaver: Healing Elixir 122280 of {} consumed ({}) at {:.0f}% health, {} left", monk->GetName(), why,
            monk->GetHealthPct(), _elixirs);
    }

    bool CheckProc(ProcEventInfo& eventInfo)
    {
        AuraEffect const* threshold = GetEffect(EFFECT_0);
        DamageInfo const* damageInfo = eventInfo.GetDamageInfo();
        return threshold && damageInfo && damageInfo->GetDamage() > 0 && _elixirs > 0 && GetTarget()->IsAlive()
            && GetTarget()->HealthBelowPct(threshold->GetAmountAsInt());
    }

    void HandleProc(ProcEventInfo& /*eventInfo*/)
    {
        Drink("below the health threshold");
    }

    void HandlePeriodic(AuraEffect const* aurEff)
    {
        _elixirs += std::max(aurEff->GetAmountAsInt(), 1);
        while (_elixirs > MaxElixirs() && GetTarget()->IsAlive())
            Drink("excess elixir");
        _elixirs = std::min(_elixirs, MaxElixirs());
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_monk_healing_elixir::HandleApply, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
        DoCheckProc += AuraCheckProcFn(spell_monk_healing_elixir::CheckProc);
        OnProc += AuraProcFn(spell_monk_healing_elixir::HandleProc);
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_monk_healing_elixir::HandlePeriodic, EFFECT_1, SPELL_AURA_PERIODIC_DUMMY);
    }

    int32 _elixirs = 0;
};

// 1277444 - Chi Warding
// "You heal for $s1% of all magical damage taken." (EFFECT_0, 3): a magic-school damage taken casts 1277446 on the monk.
class spell_monk_chi_warding : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_CHI_WARDING_HEAL });
    }

    bool CheckProc(ProcEventInfo& eventInfo) const
    {
        DamageInfo const* damageInfo = eventInfo.GetDamageInfo();
        return damageInfo && damageInfo->GetDamage() > 0 && (damageInfo->GetSchoolMask() & SPELL_SCHOOL_MASK_MAGIC) && GetTarget()->IsAlive();
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo& eventInfo) const
    {
        Unit* monk = GetTarget();
        uint32 const damage = eventInfo.GetDamageInfo()->GetDamage();
        int32 const heal = std::max(int32(CalculatePct(damage, aurEff->GetAmount())), 1);
        monk->CastSpell(monk, SPELL_MONK_CHI_WARDING_HEAL, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringAura = aurEff,
            .SpellValueOverrides = { { SPELLVALUE_BASE_POINT0, heal } }
        });
        TC_LOG_INFO("spells.cast", "MonkMistweaver: Chi Warding 1277444 of {}: {} magic damage (school mask {}) -> 1277446 heal {}", monk->GetName(),
            damage, uint32(eventInfo.GetDamageInfo()->GetSchoolMask()), heal);
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_monk_chi_warding::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_monk_chi_warding::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 1266719 - Silent Sanctuary
// "While no enemies are within $s1 yds, you heal for $1266720s1 every $t1 sec." (EFFECT_0: 15 yd, period 3 s.) A tick with no
// living hostile unit within that range casts 1266720 on the injured monk.
class spell_monk_silent_sanctuary : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_SILENT_SANCTUARY_HEAL });
    }

    void HandlePeriodic(AuraEffect const* aurEff) const
    {
        Unit* monk = GetTarget();
        if (!monk->IsAlive() || monk->IsFullHealth())
            return;

        float const range = float(aurEff->GetAmount());
        Unit* enemy = nullptr;
        auto check = [monk, range](Unit* unit)
        {
            return unit->IsAlive() && monk->IsWithinDist(unit, range) && monk->IsHostileTo(unit);
        };
        Trinity::UnitSearcher searcher(monk, enemy, check);
        Cell::VisitAllObjects(monk, searcher, range);
        if (enemy)
            return;

        monk->CastSpell(monk, SPELL_MONK_SILENT_SANCTUARY_HEAL, CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK, .TriggeringAura = aurEff });
        TC_LOG_INFO("spells.cast", "MonkMistweaver: Silent Sanctuary 1266720 of {} at {:.0f}% health, no enemy within {:.0f} yd", monk->GetName(),
            monk->GetHealthPct(), range);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_monk_silent_sanctuary::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 450335 - Crashing Momentum
// "Targets you Roll through are snared": EFFECT_0 triggers 450334 on a successful cast (ProcTypeMask2 0x4). The core does not
// match a spell_proc family mask on a cast-successful event, so the check limits it to Roll 109132 and Chi Torpedo 115008.
class spell_monk_crashing_momentum : public AuraScript
{
    bool CheckProc(AuraEffect const* /*aurEff*/, ProcEventInfo& eventInfo) const
    {
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        return spellInfo && (spellInfo->Id == SPELL_MONK_ROLL || spellInfo->Id == SPELL_MONK_CHI_TORPEDO);
    }

    void Register() override
    {
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_monk_crashing_momentum::CheckProc, EFFECT_0, SPELL_AURA_PROC_TRIGGER_SPELL);
    }
};

// Mistweaver: the talents a Mistweaver learns at levels 33-69 from its Zygor build whose effects are dummies.

namespace
{
// Thunder Focus Tea 116680's consumers (its spell_proc row and spell_monk_thunder_focus_tea::CheckProc).
bool IsThunderFocusTeaConsumer(SpellInfo const* spellInfo)
{
    if (!spellInfo)
        return false;
    switch (spellInfo->Id)
    {
        case SPELL_MONK_ENVELOPING_MIST:
        case SPELL_MONK_RENEWING_MIST_CAST:
        case SPELL_MONK_RISING_SUN_KICK:
            return true;
        default:
            return false;
    }
}

// The charge state of a charge category for the log lines: "<charges>/<max>, <ms to the next charge> ms".
std::string ChargeState(SpellHistory const* history, uint32 chargeCategory)
{
    return Trinity::StringFormat("{}/{} charges, {} ms to the next", history->GetCharges(chargeCategory), history->GetMaxCharges(chargeCategory),
        history->GetChargeRecoveryRemaining(chargeCategory));
}

uint32 ChargeCategoryOf(uint32 spellId)
{
    return sSpellMgr->AssertSpellInfo(spellId, DIFFICULTY_NONE)->ChargeCategoryId;
}

std::string NamesOf(std::vector<Unit*> const& units)
{
    std::string names;
    for (Unit const* unit : units)
        names += (names.empty() ? "" : ",") + unit->GetName();
    return names;
}
}

// 325197 - Invoke Chi-Ji, the Red Crane
// "Summon an effigy of Chi-Ji for $d that kicks up $s2 Gust of Mists when you Blackout Kick, Rising Sun Kick, or Spinning Crane Kick,
// healing up to $343818s3 allies for ${$343819s1*$s6/100}." The summon (166949, SummonProperties 3733) has no AI and nothing applies
// 343818, the aura whose proc (ProcTypeMask 0x10010) carries the gusts and whose EFFECT_0 / EFFECT_1 give the movement-impairing
// immunity of the client text. The cast applies 343818 to the monk for the invoke's duration (25 s).
// Celestial Harmony 343655: "When activated, Yu'lon and Chi-Ji apply Chi Cocoons to $406139s3 targets within $406139r yds, absorbing
// $<newshield> damage for $406139d. Chi-Ji grants $s4 stacks of Teachings of the Monastery when invoked." 406139 EFFECT_2 (5) is the
// target count, EFFECT_1 (24) the absorb in percent of the monk's maximum health, EFFECT_0's area radius (index 23, 40 yd) the range;
// 343655 EFFECT_3 (4) the 202090 stacks.
class spell_monk_invoke_chi_ji : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_INVOKE_CHI_JI_AURA, SPELL_MONK_TEACHINGS_OF_THE_MONASTERY_STACKS })
            && ValidateSpellEffect({ { SPELL_MONK_CHI_COCOON, EFFECT_2 }, { SPELL_MONK_CELESTIAL_HARMONY, EFFECT_3 } });
    }

    void HandleAfterCast() const
    {
        Unit* monk = GetCaster();
        // the invoke's own aura on the monk carries the modified duration (Gift of the Celestials 388212 EFFECT_1: -13 s)
        Aura const* invoke = monk->GetAura(SPELL_MONK_INVOKE_CHI_JI, monk->GetGUID());
        int32 const duration = invoke ? invoke->GetDuration() : GetSpellInfo()->GetMaxDuration();
        monk->CastSpell(monk, SPELL_MONK_INVOKE_CHI_JI_AURA, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringSpell = GetSpell(),
            .SpellValueOverrides = { { SPELLVALUE_DURATION, duration } }
        });
        Aura const* chiJi = monk->GetAura(SPELL_MONK_INVOKE_CHI_JI_AURA);
        TC_LOG_INFO("spells.cast", "MonkMistweaver: Invoke Chi-Ji 325197 of {}: 343818 {} for {} ms", monk->GetName(),
            chiJi ? "applied" : "missing", chiJi ? chiJi->GetDuration() : 0);

        if (!monk->HasAura(SPELL_MONK_CELESTIAL_HARMONY))
            return;

        SpellInfo const* cocoon = sSpellMgr->AssertSpellInfo(SPELL_MONK_CHI_COCOON, DIFFICULTY_NONE);
        float const radius = cocoon->GetEffect(EFFECT_0).CalcRadius(monk, SpellTargetIndex::TargetB).Max;
        int32 const count = cocoon->GetEffect(EFFECT_2).CalcValueAsInt(monk);
        // EFFECT_1 with the monk's modifiers (Gift of the Celestials 388212 EFFECT_4: -12 on label 4551)
        int32 const pct = cocoon->GetEffect(EFFECT_1).CalcValueAsInt(monk);
        int32 const basePct = int32(cocoon->GetEffect(EFFECT_1).BasePoints);
        int32 const absorb = int32(CalculatePct(monk->GetMaxHealth(), pct));
        uint32 injured = 0;
        std::vector<Unit*> targets = GroupMembersNearInjuredFirst(monk, radius, &injured);
        if (targets.size() > uint32(std::max(count, 0)))
            targets.resize(std::max(count, 0));
        for (Unit* target : targets)
            monk->CastSpell(target, SPELL_MONK_CHI_COCOON, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_FULL_MASK,
                .TriggeringSpell = GetSpell(),
                .SpellValueOverrides = { { SPELLVALUE_BASE_POINT0, absorb } }
            });
        uint32 cocooned = 0;
        for (Unit* target : targets)
            if (target->HasAura(SPELL_MONK_CHI_COCOON, monk->GetGUID()))
                ++cocooned;
        TC_LOG_INFO("spells.cast", "MonkMistweaver: Celestial Harmony 343655 of {}: Chi Cocoon 406139 absorb {} ({}% of {} maximum health; base {}%) on {} of {} wanted within {:.0f} yd ({} injured) [{}]",
            monk->GetName(), absorb, pct, monk->GetMaxHealth(), basePct, cocooned, count, radius, injured, NamesOf(targets));

        AuraEffect const* stacks = monk->GetAuraEffect(SPELL_MONK_CELESTIAL_HARMONY, EFFECT_3);
        if (!stacks || stacks->GetAmountAsInt() <= 0)
            return;
        monk->CastSpell(monk, SPELL_MONK_TEACHINGS_OF_THE_MONASTERY_STACKS, CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK });
        if (Aura* teachings = monk->GetAura(SPELL_MONK_TEACHINGS_OF_THE_MONASTERY_STACKS))
        {
            teachings->SetStackAmount(uint8(std::min<uint32>(stacks->GetAmountAsInt(), teachings->CalcMaxStackAmount())));
            TC_LOG_INFO("spells.cast", "MonkMistweaver: Celestial Harmony 343655 of {}: Teachings of the Monastery 202090 now {} stacks (Invoke Chi-Ji)",
                monk->GetName(), teachings->GetStackAmount());
        }
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_monk_invoke_chi_ji::HandleAfterCast);
    }
};

// 343818 - Invoke Chi-Ji, the Red Crane (the monk's aura while Chi-Ji is out)
// "Blackout Kick, Rising Sun Kick, or Spinning Crane Kick cause Chi-ji to heal the $s3 nearest allies with $325197s2 Gust of Mists for
// $343819s1." EFFECT_2 (2) is the ally count, 325197 EFFECT_1 (3) the gusts per kick. The spell_proc row passes Blackout Kick (word 0
// 0x10), Spinning Crane Kick 107270 (word 0 0x100) and Rising Sun Kick 185099 (word 1 0x80) damage; one kick is one cast: Blackout
// Kick 100784 (not the Teachings strikes 228649), the Rising Sun Kick hit and every pulse of one Spinning Crane Kick channel share
// the cast they came from, which procs once. The gusts go round the nearest allies within 343819's range.
class spell_monk_invoke_chi_ji_gusts : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_INVOKE_CHI_JI_GUST }) && ValidateSpellEffect({ { SPELL_MONK_INVOKE_CHI_JI, EFFECT_5 } })
            && ValidateSpellEffect({ { SPELL_MONK_INVOKE_CHI_JI_AURA, EFFECT_2 } });
    }

    bool CheckProc(ProcEventInfo& eventInfo)
    {
        Spell const* spell = eventInfo.GetProcSpell();
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        if (!spell || !spellInfo)
            return false;
        switch (spellInfo->Id)
        {
            case SPELL_MONK_BLACKOUT_KICK:
            case SPELL_MONK_RISING_SUN_KICK_DAMAGE:
            case SPELL_MONK_SPINNING_CRANE_KICK_DAMAGE:
                break;
            default:
                return false;
        }
        ObjectGuid const kick = !spell->m_originalCastId.IsEmpty() ? spell->m_originalCastId : spell->m_castId;
        if (kick == _lastKick)
            return false;
        _lastKick = kick;
        return true;
    }

    void HandleProc(ProcEventInfo& eventInfo) const
    {
        Unit* monk = GetTarget();
        SpellInfo const* gust = sSpellMgr->AssertSpellInfo(SPELL_MONK_INVOKE_CHI_JI_GUST, DIFFICULTY_NONE);
        int32 const gusts = sSpellMgr->AssertSpellInfo(SPELL_MONK_INVOKE_CHI_JI, DIFFICULTY_NONE)->GetEffect(EFFECT_1).CalcValueAsInt(monk);
        int32 const allies = GetSpellInfo()->GetEffect(EFFECT_2).CalcValueAsInt(monk);
        float const range = gust->GetMaxRange(true, monk);

        std::vector<Unit*> targets;
        for (Unit* member : MistweaverGroupMembers(monk))
            if (monk->IsWithinDistInMap(member, range) && monk->IsWithinLOSInMap(member))
                targets.push_back(member);
        std::sort(targets.begin(), targets.end(), [monk](Unit const* a, Unit const* b) { return monk->GetExactDist2dSq(a) < monk->GetExactDist2dSq(b); });
        if (targets.size() > uint32(std::max(allies, 0)))
            targets.resize(std::max(allies, 0));
        if (targets.empty())
            return;

        for (int32 i = 0; i < gusts; ++i)
            monk->CastSpell(targets[i % targets.size()], SPELL_MONK_INVOKE_CHI_JI_GUST, CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK });
        TC_LOG_INFO("spells.cast", "MonkMistweaver: Invoke Chi-Ji 343818 of {} after {}: Gust of Mists 343819 x{} on {} nearest of {} wanted within {:.0f} yd [{}]",
            monk->GetName(), eventInfo.GetSpellInfo()->Id, gusts, targets.size(), allies, range, NamesOf(targets));
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_monk_invoke_chi_ji_gusts::CheckProc);
        OnProc += AuraProcFn(spell_monk_invoke_chi_ji_gusts::HandleProc);
    }

    ObjectGuid _lastKick;
};

// 343819 - Gust of Mists (Invoke Chi-Ji)
// "${$343819s1*$s6/100}": Chi-Ji's gust heals for 325197 EFFECT_5 (50%) of 343819's amount (the Mastery: Gust of Mists coefficient,
// 117907 EFFECT_2 on class mask word 3 0x4000, as 191894).
class spell_monk_invoke_chi_ji_gust_heal : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_MONK_INVOKE_CHI_JI, EFFECT_5 } });
    }

    void CalcChiJiShare(SpellEffectInfo const& /*effectInfo*/, Unit* /*victim*/, int32& /*healing*/, int32& /*flatMod*/, float& pctMod) const
    {
        int32 const pct = sSpellMgr->AssertSpellInfo(SPELL_MONK_INVOKE_CHI_JI, DIFFICULTY_NONE)->GetEffect(EFFECT_5).CalcValueAsInt(GetCaster());
        ApplyPct(pctMod, pct);
    }

    // OnHit: the heal is final here (before crit, absorbs and overheal); AfterHit reads it after it was dealt (0)
    void LogHeal() const
    {
        TC_LOG_INFO("spells.cast", "MonkMistweaver: Gust of Mists 343819 of {} heals {} for {} (Chi-Ji)", GetCaster()->GetName(),
            GetHitUnit()->GetName(), GetHitHeal());
    }

    void Register() override
    {
        CalcHealing += SpellCalcHealingFn(spell_monk_invoke_chi_ji_gust_heal::CalcChiJiShare);
        OnHit += SpellHitFn(spell_monk_invoke_chi_ji_gust_heal::LogHeal);
    }
};

// 406139 - Chi Cocoon
// EFFECT_0's second target is TARGET_UNIT_DEST_AREA_ALLY (40 yd): Celestial Harmony picks the members and casts one cocoon on each, so
// the area part keeps the cast's own target only.
class spell_monk_chi_cocoon : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets) const
    {
        WorldObject* explicitTarget = GetExplTargetWorldObject();
        targets.remove_if([explicitTarget](WorldObject const* object) { return object != explicitTarget; });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_monk_chi_cocoon::FilterTargets, EFFECT_0, TARGET_UNIT_DEST_AREA_ALLY);
    }
};

// 116670 - Vivify, 124682 - Enveloping Mist, 107428 - Rising Sun Kick (Lifecycles 197915)
// "Vivify has a $s2% chance to cause your next Rising Sun Kick or Enveloping Mist to generate $s1 stack of Mana Tea. Enveloping Mist
// and Rising Sun Kick have a $s3% chance to cause your next Vivify to generate $s1 stack of Mana Tea." (EFFECT_0 1, EFFECT_1 20,
// EFFECT_2 20.) Vivify consumes 197916 for one 115867 stack and rolls EFFECT_1 for 197919; Enveloping Mist / Rising Sun Kick consume
// 197919 and roll EFFECT_2 for 197916.
class spell_monk_lifecycles : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_LIFECYCLES_VIVIFY, SPELL_MONK_LIFECYCLES_ENVELOPING_MIST, SPELL_MONK_MANA_TEA_STACKS })
            && ValidateSpellEffect({ { SPELL_MONK_LIFECYCLES, EFFECT_2 } });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_MONK_LIFECYCLES) && !GetSpell()->IsTriggered();
    }

    void HandleAfterCast() const
    {
        Unit* monk = GetCaster();
        bool const vivify = GetSpellInfo()->Id == SPELL_MONK_VIVIFY;
        uint32 const consumed = vivify ? SPELL_MONK_LIFECYCLES_VIVIFY : SPELL_MONK_LIFECYCLES_ENVELOPING_MIST;
        uint32 const granted = vivify ? SPELL_MONK_LIFECYCLES_ENVELOPING_MIST : SPELL_MONK_LIFECYCLES_VIVIFY;
        AuraEffect const* teaStacks = monk->GetAuraEffect(SPELL_MONK_LIFECYCLES, EFFECT_0);
        AuraEffect const* chance = monk->GetAuraEffect(SPELL_MONK_LIFECYCLES, vivify ? EFFECT_1 : EFFECT_2);
        if (!teaStacks || !chance)
            return;

        if (AuraEffect const* buff = monk->GetAuraEffect(consumed, EFFECT_0))
        {
            int32 const stacks = std::max(buff->GetAmountAsInt(), teaStacks->GetAmountAsInt());
            monk->RemoveAurasDueToSpell(consumed);
            for (int32 i = 0; i < stacks; ++i)
                monk->CastSpell(monk, SPELL_MONK_MANA_TEA_STACKS, CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK });
            Aura const* tea = monk->GetAura(SPELL_MONK_MANA_TEA_STACKS);
            TC_LOG_INFO("spells.cast", "MonkMistweaver: Lifecycles 197915 of {}: {} consumed by {} -> Mana Tea 115867 +{} now {} stacks",
                monk->GetName(), consumed, GetSpellInfo()->Id, stacks, tea ? tea->GetStackAmount() : 0);
        }

        if (roll_chance(chance->GetAmount()))
        {
            monk->CastSpell(monk, granted, CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK, .TriggeringSpell = GetSpell() });
            TC_LOG_INFO("spells.cast", "MonkMistweaver: Lifecycles 197915 of {}: {} ({}% roll) applied {}", monk->GetName(), GetSpellInfo()->Id,
                chance->GetAmountAsInt(), granted);
        }
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_monk_lifecycles::HandleAfterCast);
    }
};

// 197915 - Lifecycles, 197916 / 197919 - Lifecycles (the buffs)
// The three carry ProcCharges 1 and proc masks (helpful spell / melee ability), so the first such proc would consume the passive talent
// itself and each buff on any spell. spell_monk_lifecycles consumes the buffs on the spells the client text names; these never proc.
class spell_monk_lifecycles_charges : public AuraScript
{
    bool CheckProc(ProcEventInfo& /*eventInfo*/) const
    {
        return false;
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_monk_lifecycles_charges::CheckProc);
    }
};

// 107428 - Rising Sun Kick, 124682 - Enveloping Mist (Rapid Diffusion 388847)
// "Rising Sun Kick and Enveloping Mist apply Renewing Mist for $s1 seconds to an ally within $r yds." EFFECT_0 (6) is the duration in
// seconds, the talent's range (index 5, 40 yd) the reach: an injured group member without the monk's 119611 first, then one with the
// shortest remaining 119611. The duration is set (SPELLVALUE_DURATION), so Thunder Focus Tea's +10 s does not apply to it.
class spell_monk_rapid_diffusion : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_RENEWING_MIST, SPELL_MONK_RAPID_DIFFUSION });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_MONK_RAPID_DIFFUSION) && !GetSpell()->IsTriggered();
    }

    void HandleAfterCast() const
    {
        Unit* monk = GetCaster();
        AuraEffect const* seconds = monk->GetAuraEffect(SPELL_MONK_RAPID_DIFFUSION, EFFECT_0);
        if (!seconds)
            return;
        float const range = sSpellMgr->AssertSpellInfo(SPELL_MONK_RAPID_DIFFUSION, DIFFICULTY_NONE)->GetMaxRange(true, monk);
        Unit* target = nullptr;
        int32 shortest = std::numeric_limits<int32>::max();
        for (Unit* member : GroupMembersNearInjuredFirst(monk, range, nullptr))
        {
            Aura const* mist = member->GetAura(SPELL_MONK_RENEWING_MIST, monk->GetGUID());
            if (!mist)
            {
                target = member;
                break;
            }
            if (mist->GetDuration() < shortest)
            {
                shortest = mist->GetDuration();
                target = member;
            }
        }
        if (!target)
            return;

        int32 const duration = seconds->GetAmountAsInt() * IN_MILLISECONDS;
        monk->CastSpell(target, SPELL_MONK_RENEWING_MIST, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringSpell = GetSpell(),
            .SpellValueOverrides = { { SPELLVALUE_DURATION, duration } }
        });
        Aura const* mist = target->GetAura(SPELL_MONK_RENEWING_MIST, monk->GetGUID());
        TC_LOG_INFO("spells.cast", "MonkMistweaver: Rapid Diffusion 388847 of {} after {}: Renewing Mist 119611 on {} ({:.0f}% health) for {} ms (aura {} ms)",
            monk->GetName(), GetSpellInfo()->Id, target->GetName(), target->GetHealthPct(), duration, mist ? mist->GetDuration() : 0);
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_monk_rapid_diffusion::HandleAfterCast);
    }
};

// 115151 - Renewing Mist, 107428 - Rising Sun Kick (Pool of Mists 173841)
// "Renewing Mist now has ${$s5+$m1} charges and reduces the remaining cooldown of Rising Sun Kick by ${$s3/1000}.1 sec. Rising Sun
// Kick now reduces the remaining cooldown of Renewing Mist by ${$s4/1000}.1 sec." EFFECT_0 (SPELL_AURA_MOD_MAX_CHARGES, category 1517)
// is the third charge, applied by the core. Both spells recover through charge categories (Renewing Mist 1517, Rising Sun Kick 1518):
// a Renewing Mist cast moves 1518's recovery by EFFECT_2 (1000 ms), a Rising Sun Kick cast 1517's by EFFECT_3 (1000 ms).
class spell_monk_pool_of_mists : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_RISING_SUN_KICK, SPELL_MONK_RENEWING_MIST_CAST })
            && ValidateSpellEffect({ { SPELL_MONK_POOL_OF_MISTS, EFFECT_3 } });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_MONK_POOL_OF_MISTS) && !GetSpell()->IsTriggered();
    }

    void HandleAfterCast() const
    {
        Unit* monk = GetCaster();
        bool const renewingMist = GetSpellInfo()->Id == SPELL_MONK_RENEWING_MIST_CAST;
        AuraEffect const* reduction = monk->GetAuraEffect(SPELL_MONK_POOL_OF_MISTS, renewingMist ? EFFECT_2 : EFFECT_3);
        if (!reduction)
            return;
        uint32 const other = renewingMist ? SPELL_MONK_RISING_SUN_KICK : SPELL_MONK_RENEWING_MIST_CAST;
        uint32 const chargeCategory = ChargeCategoryOf(other);
        SpellHistory* history = monk->GetSpellHistory();
        std::string const before = ChargeState(history, chargeCategory);
        history->ModifyChargeRecoveryTime(chargeCategory, Milliseconds(-reduction->GetAmountAsInt()));
        uint32 const ownCategory = ChargeCategoryOf(GetSpellInfo()->Id);
        TC_LOG_INFO("spells.cast", "MonkMistweaver: Pool of Mists 173841 of {}: {} reduces {} (charge category {}) by {} ms: {} -> {}; {} charge category {} {}",
            monk->GetName(), GetSpellInfo()->Id, other, chargeCategory, reduction->GetAmountAsInt(), before, ChargeState(history, chargeCategory),
            GetSpellInfo()->Id, ownCategory, ChargeState(history, ownCategory));
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_monk_pool_of_mists::HandleAfterCast);
    }
};

// 119611 - Renewing Mist (Mistline 1280297)
// "Renewing Mist's healing is increased by $s1% on your lowest health ally with its effect." (EFFECT_0, 500): a tick on the group member
// with the lowest health percentage among those carrying the monk's 119611 heals for 6 times its amount.
class spell_monk_mistline : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_MISTLINE });
    }

    static Unit* LowestCarrier(Unit* caster)
    {
        Unit* lowest = nullptr;
        for (Unit* member : MistweaverGroupMembers(caster))
            if (member->HasAura(SPELL_MONK_RENEWING_MIST, caster->GetGUID()) && (!lowest || member->GetHealthPct() < lowest->GetHealthPct()))
                lowest = member;
        return lowest;
    }

    void CalcBonus(AuraEffect const* /*aurEff*/, Unit* victim, int32& healing, int32& /*flatMod*/, float& pctMod) const
    {
        Unit* caster = GetCaster();
        if (!caster)
            return;
        AuraEffect const* bonus = caster->GetAuraEffect(SPELL_MONK_MISTLINE, EFFECT_0);
        if (!bonus || LowestCarrier(caster) != victim)
            return;
        float const before = pctMod;
        AddPct(pctMod, bonus->GetAmount());
        uint32 carriers = 0;
        for (Unit* member : MistweaverGroupMembers(caster))
            if (member->HasAura(SPELL_MONK_RENEWING_MIST, caster->GetGUID()))
                ++carriers;
        // runs for the tick and for spell_monk_renewing_mist_hot's overheal estimate of the same tick
        TC_LOG_INFO("spells.cast", "MonkMistweaver: Mistline 1280297 of {}: 119611 on {} ({:.0f}% health, lowest of {} carriers) +{}%: heal {} x{:.4f} -> x{:.4f}",
            caster->GetName(), victim->GetName(), victim->GetHealthPct(), carriers, bonus->GetAmountAsInt(), healing, before, pctMod);
    }

    void Register() override
    {
        DoEffectCalcDamageAndHealing += AuraEffectCalcHealingFn(spell_monk_mistline::CalcBonus, EFFECT_0, SPELL_AURA_PERIODIC_HEAL);
    }
};

// 116670 - Vivify, 399491 - Sheilun's Gift (Mist Caller 1266811)
// "Vivify and Sheilun's Gift trigger a Gust of Mist on yourself." Each casts Gust of Mists 191894 on the monk.
class spell_monk_mist_caller : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_MIST_CALLER, SPELL_MONK_GUST_OF_MISTS_HEAL });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_MONK_MIST_CALLER) && !GetSpell()->IsTriggered();
    }

    void HandleAfterCast() const
    {
        Unit* monk = GetCaster();
        monk->CastSpell(monk, SPELL_MONK_GUST_OF_MISTS_HEAL, CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK, .TriggeringSpell = GetSpell() });
        TC_LOG_INFO("spells.cast", "MonkMistweaver: Mist Caller 1266811 of {}: Gust of Mists 191894 on self after {} ({:.0f}% health)", monk->GetName(),
            GetSpellInfo()->Id, monk->GetHealthPct());
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_monk_mist_caller::HandleAfterCast);
    }
};

// 116680 - Thunder Focus Tea (Morning Breeze 1277302, the cast)
// "Thunder Focus Tea resets its cooldown": casting Thunder Focus Tea resets Rising Sun Kick (charge category 1518).
class spell_monk_morning_breeze_reset : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_MORNING_BREEZE, SPELL_MONK_RISING_SUN_KICK });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_MONK_MORNING_BREEZE);
    }

    void HandleAfterCast() const
    {
        Unit* monk = GetCaster();
        SpellHistory* history = monk->GetSpellHistory();
        uint32 const chargeCategory = ChargeCategoryOf(SPELL_MONK_RISING_SUN_KICK);
        std::string const before = ChargeState(history, chargeCategory);
        history->ResetCooldown(SPELL_MONK_RISING_SUN_KICK, true);
        history->ResetCharges(chargeCategory);
        TC_LOG_INFO("spells.cast", "MonkMistweaver: Morning Breeze 1277302 of {}: Thunder Focus Tea resets Rising Sun Kick (charge category {}): {} -> {}",
            monk->GetName(), chargeCategory, before, ChargeState(history, chargeCategory));
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_monk_morning_breeze_reset::HandleAfterCast);
    }
};

// 185099 - Rising Sun Kick (Morning Breeze 1277302, the damage)
// "Rising Sun Kick's damage is increased by your Mastery rating": the damage is increased by the monk's Mastery (the character sheet's
// Mastery value, ActivePlayerData::Mastery) in percent.
class spell_monk_morning_breeze_damage : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_MORNING_BREEZE });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_MONK_MORNING_BREEZE) && GetCaster()->GetTypeId() == TYPEID_PLAYER;
    }

    void CalcMasteryBonus(SpellEffectInfo const& /*effectInfo*/, Unit* /*victim*/, int32& /*damage*/, int32& /*flatMod*/, float& pctMod)
    {
        _mastery = *GetCaster()->ToPlayer()->m_activePlayerData->Mastery;
        AddPct(pctMod, _mastery);
    }

    void LogDamage() const
    {
        TC_LOG_INFO("spells.cast", "MonkMistweaver: Morning Breeze 1277302 of {}: Rising Sun Kick 185099 on {} +{:.1f}% (Mastery) -> {} damage",
            GetCaster()->GetName(), GetHitUnit()->GetName(), _mastery, GetHitDamage());
    }

    void Register() override
    {
        CalcDamage += SpellCalcDamageFn(spell_monk_morning_breeze_damage::CalcMasteryBonus);
        AfterHit += SpellHitFn(spell_monk_morning_breeze_damage::LogDamage);
    }

    float _mastery = 0.0f;
};

// 116680 - Thunder Focus Tea (Secret Infusion 388491)
// "After using Thunder Focus Tea, your next spell gives $s1% of a stat. Only one stat increase may be active at once: Enveloping Mist:
// Critical strike, Renewing Mist: Haste, Rising Sun Kick: Versatility." EFFECT_0 (4) is the percent; the consumer of the empowered
// Thunder Focus Tea applies 388498 / 388497 / 388500 with it and removes the other two.
class spell_monk_secret_infusion : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_SECRET_INFUSION_CRIT, SPELL_MONK_SECRET_INFUSION_HASTE, SPELL_MONK_SECRET_INFUSION_VERSATILITY });
    }

    bool CheckProc(ProcEventInfo& eventInfo) const
    {
        return IsThunderFocusTeaConsumer(eventInfo.GetSpellInfo());
    }

    void HandleProc(ProcEventInfo& eventInfo) const
    {
        Unit* monk = GetTarget();
        AuraEffect const* pct = monk->GetAuraEffect(SPELL_MONK_SECRET_INFUSION, EFFECT_0);
        if (!pct)
            return;
        uint32 stat = 0;
        switch (eventInfo.GetSpellInfo()->Id)
        {
            case SPELL_MONK_ENVELOPING_MIST: stat = SPELL_MONK_SECRET_INFUSION_CRIT; break;
            case SPELL_MONK_RENEWING_MIST_CAST: stat = SPELL_MONK_SECRET_INFUSION_HASTE; break;
            case SPELL_MONK_RISING_SUN_KICK: stat = SPELL_MONK_SECRET_INFUSION_VERSATILITY; break;
            default: return;
        }
        for (uint32 spellId : { SPELL_MONK_SECRET_INFUSION_CRIT, SPELL_MONK_SECRET_INFUSION_HASTE, SPELL_MONK_SECRET_INFUSION_VERSATILITY })
            if (spellId != stat)
                monk->RemoveAurasDueToSpell(spellId);
        monk->CastSpell(monk, stat, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .SpellValueOverrides = { { SPELLVALUE_BASE_POINT0, pct->GetAmountAsInt() } }
        });
        AuraEffect const* applied = monk->GetAuraEffect(stat, EFFECT_0);
        TC_LOG_INFO("spells.cast", "MonkMistweaver: Secret Infusion 388491 of {}: Thunder Focus Tea consumed by {} -> {} +{}%", monk->GetName(),
            eventInfo.GetSpellInfo()->Id, stat, applied ? applied->GetAmountAsInt() : 0);
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_monk_secret_infusion::CheckProc);
        OnProc += AuraProcFn(spell_monk_secret_infusion::HandleProc);
    }
};

// 116680 - Thunder Focus Tea (Emperor's Elixir 1268807)
// "Thunder Focus Tea now empowers Enveloping Mist and Rising Sun Kick further. Enveloping Mist: Begins a channel of Soothing Mist onto
// your target. Rising Sun Kick: Releases a Jadefire Stomp infront of you that transfers damage into Ancient Teachings at $s2%
// effectiveness." The empowered Enveloping Mist channels Soothing Mist 115175 on its target; the empowered Rising Sun Kick casts
// Jadefire Stomp 1248812 (spell_monk_jadefire_stomp_release), whose 1248815 damage Ancient Teachings takes at EFFECT_1 (20%).
// The proc runs at the consumer's finish phase, so the casts wait for the next update.
class spell_monk_emperors_elixir : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_SOOTHING_MIST, SPELL_MONK_JADEFIRE_STOMP_RELEASE, SPELL_MONK_EMPERORS_ELIXIR });
    }

    bool CheckProc(ProcEventInfo& eventInfo) const
    {
        return IsThunderFocusTeaConsumer(eventInfo.GetSpellInfo());
    }

    void HandleProc(ProcEventInfo& eventInfo) const
    {
        Unit* monk = GetTarget();
        if (!monk->HasAura(SPELL_MONK_EMPERORS_ELIXIR))
            return;
        uint32 const consumer = eventInfo.GetSpellInfo()->Id;
        if (consumer == SPELL_MONK_RENEWING_MIST_CAST)
            return;
        Spell const* spell = eventInfo.GetProcSpell();
        Unit* explicitTarget = spell ? spell->m_targets.GetUnitTarget() : nullptr;
        ObjectGuid const targetGuid = explicitTarget ? explicitTarget->GetGUID() : ObjectGuid::Empty;
        monk->m_Events.AddEventAtOffset([monk, consumer, targetGuid]()
        {
            if (!monk->IsAlive())
                return;
            if (consumer == SPELL_MONK_ENVELOPING_MIST)
            {
                Unit* target = ObjectAccessor::GetUnit(*monk, targetGuid);
                if (!target || !target->IsAlive())
                    return;
                SpellCastResult const result = monk->CastSpell(target, SPELL_MONK_SOOTHING_MIST, CastSpellExtraArgsInit{
                    .TriggerFlags = TRIGGERED_IGNORE_GCD | TRIGGERED_IGNORE_POWER_COST | TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_IGNORE_CAST_TIME | TRIGGERED_DONT_REPORT_CAST_ERROR
                });
                Spell const* channel = monk->GetCurrentSpell(CURRENT_CHANNELED_SPELL);
                TC_LOG_INFO("spells.cast", "MonkMistweaver: Emperor's Elixir 1268807 of {}: empowered Enveloping Mist -> Soothing Mist 115175 on {}: result {}, channel aura {}, channeling {}",
                    monk->GetName(), target->GetName(), uint32(result), target->HasAura(SPELL_MONK_SOOTHING_MIST, monk->GetGUID()) ? "present" : "absent",
                    channel ? channel->GetSpellInfo()->Id : 0);
                ObjectGuid const soothedGuid = target->GetGUID();
                monk->m_Events.AddEventAtOffset([monk, soothedGuid]()
                {
                    Unit* soothed = ObjectAccessor::GetUnit(*monk, soothedGuid);
                    Aura const* mist = soothed ? soothed->GetAura(SPELL_MONK_SOOTHING_MIST, monk->GetGUID()) : nullptr;
                    Spell const* still = monk->GetCurrentSpell(CURRENT_CHANNELED_SPELL);
                    TC_LOG_INFO("spells.cast", "MonkMistweaver: Emperor's Elixir 1268807 of {}: Soothing Mist 115175 500 ms later: aura on {} {} ({} ms left), channeling {}",
                        monk->GetName(), soothed ? soothed->GetName() : "nobody", mist ? "present" : "absent", mist ? mist->GetDuration() : 0,
                        still ? still->GetSpellInfo()->Id : 0);
                }, 500ms);
                return;
            }
            Unit* victim = targetGuid.IsEmpty() ? monk->GetVictim() : ObjectAccessor::GetUnit(*monk, targetGuid);
            SpellCastResult const result = monk->CastSpell(victim ? victim : monk, SPELL_MONK_JADEFIRE_STOMP_RELEASE, CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK });
            TC_LOG_INFO("spells.cast", "MonkMistweaver: Emperor's Elixir 1268807 of {}: empowered Rising Sun Kick -> Jadefire Stomp 1248812 toward {}: result {}",
                monk->GetName(), victim ? victim->GetName() : "nobody", uint32(result));
        }, 1ms);
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_monk_emperors_elixir::CheckProc);
        OnProc += AuraProcFn(spell_monk_emperors_elixir::HandleProc);
    }
};

// 1248812 - Jadefire Stomp
// "You release a Jadefire Stomp, dealing $1248815s1 damage to $s2 enemies in front of you." EFFECT_0 is a dummy on the caster's
// position (5): it casts the 1248815 cone (TARGET_UNIT_CONE_ENEMY_24) once, capped at that many enemies.
class spell_monk_jadefire_stomp_release : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_JADEFIRE_STOMP_DAMAGE });
    }

    void HandleDummy(SpellEffIndex /*effIndex*/) const
    {
        Unit* monk = GetCaster();
        int32 const maxTargets = GetEffectValue();
        monk->CastSpell(monk, SPELL_MONK_JADEFIRE_STOMP_DAMAGE, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringSpell = GetSpell(),
            .SpellValueOverrides = { { SPELLVALUE_MAX_TARGETS, std::max(maxTargets, 1) } }
        });
    }

    void Register() override
    {
        OnEffectHit += SpellEffectFn(spell_monk_jadefire_stomp_release::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 1248815 - Jadefire Stomp (damage): logs each hit, for the Ancient Teachings share.
class spell_monk_jadefire_stomp_damage : public SpellScript
{
    void LogHit() const
    {
        TC_LOG_INFO("spells.cast", "MonkMistweaver: Jadefire Stomp 1248815 of {} hits {} for {}", GetCaster()->GetName(), GetHitUnit()->GetName(),
            GetHitDamage());
    }

    void Register() override
    {
        AfterHit += SpellHitFn(spell_monk_jadefire_stomp_damage::LogHit);
    }
};

// 414131 - Yu'lon's Grace
// "Find resilience in the flow of chi in battle, gaining a magic absorb shield for ${$s1/10}.1% of your max health every $t sec in
// combat, stacking up to $s2%." EFFECT_0 is a 3 s periodic trigger with no trigger spell (10, tenths of a percent: 1.0%), EFFECT_1
// (10) the most in percent. Each tick in combat grows 414143 (a 30 s magic absorb) by 1% of the maximum health, up to 10%.
class spell_monk_yulons_grace : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ SPELL_MONK_YULONS_GRACE_ABSORB }) && ValidateSpellEffect({ { spellInfo->Id, EFFECT_1 } });
    }

    void HandlePeriodic(AuraEffect const* aurEff)
    {
        PreventDefaultAction();
        Unit* monk = GetTarget();
        AuraEffect const* cap = GetEffect(EFFECT_1);
        if (!cap || !monk->IsAlive() || !monk->IsInCombat())
            return;

        int64 const maxHealth = int64(monk->GetMaxHealth());
        int32 const step = int32(maxHealth * aurEff->GetAmountAsInt() / 1000);
        int32 const most = int32(CalculatePct(maxHealth, cap->GetAmountAsInt()));
        AuraEffect* shield = monk->GetAuraEffect(SPELL_MONK_YULONS_GRACE_ABSORB, EFFECT_0, monk->GetGUID());
        int32 const before = shield ? shield->GetAmountAsInt() : 0;
        int32 const after = std::min(before + step, most);
        if (shield)
        {
            shield->ChangeAmount(after);
            shield->GetBase()->RefreshDuration();
        }
        else
        {
            monk->CastSpell(monk, SPELL_MONK_YULONS_GRACE_ABSORB, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_FULL_MASK,
                .TriggeringAura = aurEff,
                .SpellValueOverrides = { { SPELLVALUE_BASE_POINT0, after } }
            });
            // the cast adds the caster's absorb bonuses (versatility) to the base points: the shield is a share of the maximum health
            if (AuraEffect* applied = monk->GetAuraEffect(SPELL_MONK_YULONS_GRACE_ABSORB, EFFECT_0, monk->GetGUID()))
                applied->ChangeAmount(after);
        }
        AuraEffect const* now = monk->GetAuraEffect(SPELL_MONK_YULONS_GRACE_ABSORB, EFFECT_0, monk->GetGUID());
        int32 const amount = now ? now->GetAmountAsInt() : 0;
        TC_LOG_INFO("spells.cast", "MonkMistweaver: Yu'lon's Grace 414131 of {}: 414143 absorb {} -> {} ({:.1f}% of {} maximum health, most {} = {}%)",
            monk->GetName(), before, amount, maxHealth ? 100.0 * amount / maxHealth : 0.0, maxHealth, most, cap->GetAmountAsInt());
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_monk_yulons_grace::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL);
    }
};

// 101546 - Spinning Crane Kick (Dance of Chi-Ji 438439, the channel)
// "Your next Spinning Crane Kick deals an additional $438439s1% damage." (438439 EFFECT_0, 400.) A channel that starts with 438443 on
// the monk consumes it; every 107270 pulse of that channel deals 400% more (spell_monk_dance_of_chi_ji_damage).
class spell_monk_dance_of_chi_ji_channel : public AuraScript
{
public:
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_DANCE_OF_CHI_JI_BUFF }) && ValidateSpellEffect({ { SPELL_MONK_DANCE_OF_CHI_JI, EFFECT_0 } });
    }

    void HandleApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        Unit* monk = GetTarget();
        if (!monk->HasAura(SPELL_MONK_DANCE_OF_CHI_JI_BUFF))
            return;
        monk->RemoveAurasDueToSpell(SPELL_MONK_DANCE_OF_CHI_JI_BUFF);
        AuraEffect const* bonus = monk->GetAuraEffect(SPELL_MONK_DANCE_OF_CHI_JI, EFFECT_0);
        BonusPct = bonus ? bonus->GetAmountAsInt() : sSpellMgr->AssertSpellInfo(SPELL_MONK_DANCE_OF_CHI_JI, DIFFICULTY_NONE)->GetEffect(EFFECT_0).CalcValueAsInt(monk);
        TC_LOG_INFO("spells.cast", "MonkMistweaver: Dance of Chi-Ji 438443 of {} consumed by Spinning Crane Kick 101546: +{}% damage this channel (438443 now {})",
            monk->GetName(), BonusPct, monk->HasAura(SPELL_MONK_DANCE_OF_CHI_JI_BUFF) ? "present" : "absent");
    }

    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (BonusPct > 0)
            TC_LOG_INFO("spells.cast", "MonkMistweaver: Dance of Chi-Ji 438443 of {}: Spinning Crane Kick channel ended, {} pulses at +{}%, {} damage",
                GetTarget()->GetName(), Pulses, BonusPct, Damage);
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_monk_dance_of_chi_ji_channel::HandleApply, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL, AURA_EFFECT_HANDLE_REAL);
        AfterEffectRemove += AuraEffectRemoveFn(spell_monk_dance_of_chi_ji_channel::HandleRemove, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL, AURA_EFFECT_HANDLE_REAL);
    }

    int32 BonusPct = 0;
    uint32 Pulses = 0;
    int64 Damage = 0;
};

// 107270 - Spinning Crane Kick (Dance of Chi-Ji 438439, the damage): the pulses of a channel that consumed 438443.
class spell_monk_dance_of_chi_ji_damage : public SpellScript
{
    spell_monk_dance_of_chi_ji_channel* Channel() const
    {
        Aura* channel = GetCaster()->GetAura(SPELL_MONK_SPINNING_CRANE_KICK, GetCaster()->GetGUID());
        return channel ? channel->GetScript<spell_monk_dance_of_chi_ji_channel>() : nullptr;
    }

    void CalcDanceBonus(SpellEffectInfo const& /*effectInfo*/, Unit* /*victim*/, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
    {
        if (spell_monk_dance_of_chi_ji_channel const* channel = Channel(); channel && channel->BonusPct > 0)
            AddPct(pctMod, channel->BonusPct);
    }

    void SumDamage()
    {
        _damage += std::max(GetHitDamage(), 0);
    }

    void HandleAfterCast() const
    {
        spell_monk_dance_of_chi_ji_channel* channel = Channel();
        if (!channel || channel->BonusPct <= 0)
            return;
        ++channel->Pulses;
        channel->Damage += _damage;
        TC_LOG_INFO("spells.cast", "MonkMistweaver: Dance of Chi-Ji 438439 of {}: Spinning Crane Kick 107270 pulse {} at +{}%: {} damage",
            GetCaster()->GetName(), channel->Pulses, channel->BonusPct, _damage);
    }

    void Register() override
    {
        CalcDamage += SpellCalcDamageFn(spell_monk_dance_of_chi_ji_damage::CalcDanceBonus);
        AfterHit += SpellHitFn(spell_monk_dance_of_chi_ji_damage::SumDamage);
        AfterCast += SpellCastFn(spell_monk_dance_of_chi_ji_damage::HandleAfterCast);
    }

    int32 _damage = 0;
};

// 124682 - Enveloping Mist (Dome of Mist 202577)
// "Enveloping Mist transforms $s1% of its remaining periodic healing into a Dome of Mist when dispelled." EFFECT_0 (80): a dispel of the
// monk's Enveloping Mist casts 205655 (an absorb) on its target for 80% of the heal its remaining ticks would have done.
class spell_monk_dome_of_mist : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_DOME_OF_MIST, SPELL_MONK_DOME_OF_MIST_ABSORB });
    }

    void HandleDispel(DispelInfo* /*dispelInfo*/)
    {
        Unit* monk = GetCaster();
        Unit* target = GetUnitOwner();
        if (!monk || !target)
            return;
        AuraEffect const* pct = monk->GetAuraEffect(SPELL_MONK_DOME_OF_MIST, EFFECT_0);
        AuraEffect const* hot = GetEffect(EFFECT_0);
        if (!pct || !hot)
            return;
        int32 const tick = target->SpellHealingBonusTaken(monk, GetSpellInfo(),
            monk->SpellHealingBonusDone(target, GetSpellInfo(), std::max(hot->GetAmountAsInt(), 0), DOT, hot->GetSpellEffectInfo(), 1, nullptr, hot), DOT);
        int64 const remaining = int64(tick) * hot->GetRemainingTicks();
        int32 const absorb = int32(CalculatePct(remaining, pct->GetAmount()));
        if (absorb <= 0)
            return;
        monk->CastSpell(target, SPELL_MONK_DOME_OF_MIST_ABSORB, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .SpellValueOverrides = { { SPELLVALUE_BASE_POINT0, absorb } }
        });
        TC_LOG_INFO("spells.cast", "MonkMistweaver: Dome of Mist 202577 of {}: Enveloping Mist dispelled from {}, {} ticks x {} left -> 205655 absorb {} ({}%)",
            monk->GetName(), target->GetName(), hot->GetRemainingTicks(), tick, absorb, pct->GetAmountAsInt());
    }

    void Register() override
    {
        OnDispel += AuraDispelFn(spell_monk_dome_of_mist::HandleDispel);
    }
};

void AddSC_monk_spell_scripts()
{
    RegisterSpellScript(spell_monk_blackout_kick);
    RegisterSpellScript(spell_monk_burst_of_life);
    RegisterSpellScript(spell_monk_burst_of_life_heal);
    RegisterSpellScript(spell_monk_crackling_jade_lightning);
    RegisterSpellScript(spell_monk_crackling_jade_lightning_knockback_proc_aura);
    RegisterSpellScript(spell_monk_elusive_brawler);
    RegisterSpellScript(spell_monk_enveloping_mist);
    RegisterSpellScript(spell_monk_enveloping_mist_area);
    RegisterSpellScript(spell_monk_invigorating_mists);
    RegisterSpellScript(spell_monk_invigorating_mists_heal);
    RegisterSpellScript(spell_monk_jade_walk);
    RegisterSpellScript(spell_monk_keg_smash);
    RegisterSpellScript(spell_monk_life_cocoon);
    RegisterSpellAndAuraScriptPair(spell_monk_mana_tea_channel, spell_monk_mana_tea_channel_aura);
    RegisterSpellScript(spell_monk_mana_tea_passive);
    RegisterSpellScript(spell_monk_mastery_elusive_brawler);
    RegisterSpellScript(spell_monk_mists_of_life);
    RegisterSpellScript(spell_monk_open_palm_strikes);
    RegisterSpellScript(spell_monk_power_strike_periodic);
    RegisterSpellScript(spell_monk_power_strike_proc);
    RegisterSpellScript(spell_monk_pressure_points);
    RegisterSpellScript(spell_monk_provoke);
    RegisterSpellScript(spell_monk_purifying_brew);
    RegisterSpellScript(spell_monk_renewing_mist);
    RegisterSpellScript(spell_monk_renewing_mist_hot);
    RegisterSpellScript(spell_monk_rising_sun_kick);
    RegisterSpellScript(spell_monk_roll);
    RegisterSpellScript(spell_monk_roll_aura);
    RegisterAreaTriggerAI(at_monk_song_of_chi_ji);
    RegisterSpellScript(spell_monk_soothing_mist);
    RegisterSpellScript(spell_monk_soothing_mist_visual);
    RegisterSpellScript(spell_monk_stagger);
    RegisterSpellScript(spell_monk_stagger_damage_aura);
    RegisterSpellScript(spell_monk_stagger_debuff_aura);
    RegisterSpellScript(spell_monk_thunder_focus_tea);
    RegisterSpellScript(spell_monk_tiger_palm);
    RegisterSpellScript(spell_monk_tigers_lust);
    RegisterSpellScript(spell_monk_ancient_teachings);
    RegisterSpellScript(spell_monk_chi_warding);
    RegisterSpellScript(spell_monk_crane_style);
    RegisterSpellScript(spell_monk_crane_style_rising_sun_kick);
    RegisterSpellScript(spell_monk_crashing_momentum);
    RegisterSpellScript(spell_monk_damage_share_heal);
    RegisterSpellScript(spell_monk_healing_elixir);
    RegisterSpellScript(spell_monk_mastery_gust_of_mists);
    RegisterSpellScript(spell_monk_silent_sanctuary);
    RegisterSpellScript(spell_monk_teachings_of_the_monastery);
    RegisterSpellScript(spell_monk_way_of_the_crane_blackout_kick);
    RegisterSpellScript(spell_monk_way_of_the_crane_spinning_crane_kick);
    RegisterSpellScript(spell_monk_way_of_the_crane_tiger_palm);
    RegisterSpellScript(spell_monk_invoke_chi_ji);
    RegisterSpellScript(spell_monk_invoke_chi_ji_gusts);
    RegisterSpellScript(spell_monk_invoke_chi_ji_gust_heal);
    RegisterSpellScript(spell_monk_chi_cocoon);
    RegisterSpellScript(spell_monk_lifecycles);
    RegisterSpellScript(spell_monk_lifecycles_charges);
    RegisterSpellScript(spell_monk_rapid_diffusion);
    RegisterSpellScript(spell_monk_pool_of_mists);
    RegisterSpellScript(spell_monk_mistline);
    RegisterSpellScript(spell_monk_mist_caller);
    RegisterSpellScript(spell_monk_morning_breeze_reset);
    RegisterSpellScript(spell_monk_morning_breeze_damage);
    RegisterSpellScript(spell_monk_secret_infusion);
    RegisterSpellScript(spell_monk_emperors_elixir);
    RegisterSpellScript(spell_monk_jadefire_stomp_release);
    RegisterSpellScript(spell_monk_jadefire_stomp_damage);
    RegisterSpellScript(spell_monk_yulons_grace);
    RegisterSpellScript(spell_monk_dance_of_chi_ji_channel);
    RegisterSpellScript(spell_monk_dance_of_chi_ji_damage);
    RegisterSpellScript(spell_monk_dome_of_mist);
}
