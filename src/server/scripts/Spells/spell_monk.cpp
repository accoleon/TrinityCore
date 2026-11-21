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
#include "DB2Stores.h"
#include "Group.h"
#include "Log.h"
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
    SPELL_MONK_CALMING_COALESCENCE                      = 388220,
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
    SPELL_MONK_SAVE_THEM_ALL_HEAL_BONUS                 = 390105,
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
class spell_monk_life_cocoon : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_CALMING_COALESCENCE });
    }

    void CalculateAbsorb(SpellEffIndex /*effIndex*/)
    {
        SpellEffectValue absorb = GetCaster()->CountPctFromMaxHealth(GetEffectValue());
        if (Player* player = GetCaster()->ToPlayer())
            AddPct(absorb, player->GetRatingBonusValue(CR_VERSATILITY_HEALING_DONE));

        if (AuraEffect* calmingCoalescence = GetCaster()->GetAuraEffect(SPELL_MONK_CALMING_COALESCENCE, EFFECT_0, GetCaster()->GetGUID()))
        {
            AddPct(absorb, calmingCoalescence->GetAmount());
            calmingCoalescence->GetBase()->Remove();
        }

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

// 389579 - Save Them All
class spell_monk_save_them_all : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ SPELL_MONK_SAVE_THEM_ALL_HEAL_BONUS })
            && ValidateSpellEffect({ { spellInfo->Id, EFFECT_2 } });
    }

    bool CheckProc(ProcEventInfo const& eventInfo) const
    {
        return eventInfo.GetActionTarget()->HealthBelowPct(GetEffectInfo(EFFECT_2).CalcValue(eventInfo.GetActor()));
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo const& /*eventInfo*/) const
    {
        GetTarget()->CastSpell(GetTarget(), SPELL_MONK_SAVE_THEM_ALL_HEAL_BONUS, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringAura = aurEff
        });
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_monk_save_them_all::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_monk_save_them_all::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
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

        float const radius = sSpellMgr->AssertSpellInfo(SPELL_MONK_RENEWING_MIST_JUMP, DIFFICULTY_NONE)->GetEffect(EFFECT_1).CalcRadius(caster).Max;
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

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_monk_renewing_mist_hot::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_HEAL);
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
            if (AuraEffect const* cooldownMod = GetEffect(EFFECT_0))
                target->GetSpellHistory()->ModifyCooldown(SPELL_MONK_RISING_SUN_KICK, Milliseconds(cooldownMod->GetAmountAsInt()));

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
    RegisterSpellScript(spell_monk_save_them_all);
    RegisterAreaTriggerAI(at_monk_song_of_chi_ji);
    RegisterSpellScript(spell_monk_soothing_mist);
    RegisterSpellScript(spell_monk_soothing_mist_visual);
    RegisterSpellScript(spell_monk_stagger);
    RegisterSpellScript(spell_monk_stagger_damage_aura);
    RegisterSpellScript(spell_monk_stagger_debuff_aura);
    RegisterSpellScript(spell_monk_thunder_focus_tea);
    RegisterSpellScript(spell_monk_tiger_palm);
    RegisterSpellScript(spell_monk_tigers_lust);
}
