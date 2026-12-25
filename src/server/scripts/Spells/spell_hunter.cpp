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
 * Scripts for spells with SPELLFAMILY_HUNTER, SPELLFAMILY_PET and SPELLFAMILY_GENERIC spells used by hunter players.
 * Ordered alphabetically using scriptname.
 * Scriptnames of files in this file should be prefixed with "spell_hun_".
 */

#include "ScriptMgr.h"
#include "BotEventLog.h"
#include "AreaTriggerAI.h"
#include "CellImpl.h"
#include "DB2Stores.h"
#include "GridNotifiersImpl.h"
#include "Log.h"
#include "ObjectAccessor.h"
#include "Pet.h"
#include "Player.h"
#include "SpellAuraEffects.h"
#include "SpellHistory.h"
#include "SpellMgr.h"
#include "SpellScript.h"
#include "TaskScheduler.h"
#include <any>
#include <mutex>
#include <unordered_map>

enum HunterSpells
{
    SPELL_HUNTER_A_MURDER_OF_CROWS_DAMAGE           = 131900,
    SPELL_HUNTER_A_MURDER_OF_CROWS_VISUAL_1         = 131637,
    SPELL_HUNTER_A_MURDER_OF_CROWS_VISUAL_2         = 131951,
    SPELL_HUNTER_A_MURDER_OF_CROWS_VISUAL_3         = 131952,
    SPELL_HUNTER_AIMED_SHOT                         = 19434,
    SPELL_HUNTER_ASPECT_CHEETAH_SLOW                = 186258,
    SPELL_HUNTER_ASPECT_OF_THE_FOX                  = 1219162,
    SPELL_HUNTER_ASPECT_OF_THE_TURTLE_PACIFY_AURA   = 205769,
    SPELL_HUNTER_AUTO_SHOT                          = 75,
    SPELL_HUNTER_BINDING_SHOT                       = 109248,
    SPELL_HUNTER_BINDING_SHOT_IMMUNE                = 117553,
    SPELL_HUNTER_BINDING_SHOT_MARKER                = 117405,
    SPELL_HUNTER_BINDING_SHOT_STUN                  = 117526,
    SPELL_HUNTER_BINDING_SHOT_VISUAL                = 117614,
    SPELL_HUNTER_BINDING_SHOT_VISUAL_ARROW          = 118306,
    SPELL_HUNTER_BLACK_ARROW_PERIODIC_DAMAGE        = 468572,
    SPELL_HUNTER_BLEAK_POWDER_AREATRIGGER           = 467912,
    SPELL_HUNTER_BLEAK_POWDER_DAMAGE_MARKSMANSHIP   = 467914,
    SPELL_HUNTER_BLEAK_POWDER_DAMAGE_BEAST_MASTERY  = 472084,
    SPELL_HUNTER_BULLETSTORM                        = 389020,
    SPELL_HUNTER_CONCUSSIVE_SHOT                    = 5116,
    SPELL_HUNTER_DISRUPTIVE_ROUNDS_ENERGIZE         = 459976,
    SPELL_HUNTER_EMERGENCY_SALVE_TALENT             = 459517,
    SPELL_HUNTER_EMERGENCY_SALVE_DISPEL             = 459521,
    SPELL_HUNTER_ENTRAPMENT_TALENT                  = 393344,
    SPELL_HUNTER_ENTRAPMENT_ROOT                    = 393456,
    SPELL_HUNTER_EXHILARATION                       = 109304,
    SPELL_HUNTER_EXHILARATION_PET                   = 128594,
    SPELL_HUNTER_EXHILARATION_R2                    = 231546,
    SPELL_HUNTER_EXPLOSIVE_SHOT_AREA                = 212680,
    SPELL_HUNTER_FLARE_DISPEL                       = 132951,
    SPELL_HUNTER_FLARE_VISUAL                       = 214000,
    SPELL_HUNTER_FOCUSED_AIM                        = 378767,
    SPELL_HUNTER_GREVIOUS_INJURY                    = 1217789,
    SPELL_HUNTER_HIGH_EXPLOSIVE_TRAP_DAMAGE         = 236777,
    SPELL_HUNTER_HORSEHAIR_TETHER_TALENT            = 472729,
    SPELL_HUNTER_HORSEHAIR_TETHER_GRIP              = 472731,
    SPELL_HUNTER_IMPLOSIVE_TRAP_DAMAGE              = 462033,
    SPELL_HUNTER_INTIMIDATION                       = 19577,
    SPELL_HUNTER_INTIMIDATION_MARKSMANSHIP          = 474421,
    SPELL_HUNTER_INTIMIDATION_STUN                  = 24394,
    SPELL_HUNTER_KILL_COMMAND_DAMAGE                = 83381,
    SPELL_HUNTER_KILL_COMMAND_SURVIVAL_DAMAGE       = 259277,
    SPELL_HUNTER_KINDLING_FLARE                     = 459506,
    SPELL_HUNTER_LATENT_POISON_STACK                = 378015,
    SPELL_HUNTER_LATENT_POISON_DAMAGE               = 378016,
    SPELL_HUNTER_LATENT_POISON_INJECTORS_STACK      = 336903,
    SPELL_HUNTER_LATENT_POISON_INJECTORS_DAMAGE     = 336904,
    SPELL_HUNTER_LOCK_AND_LOAD                      = 194594,
    SPELL_HUNTER_LONE_WOLF                          = 155228,
    SPELL_HUNTER_MARKSMANSHIP_HUNTER_AURA           = 137016,
    SPELL_HUNTER_MASTER_MARKSMAN                    = 269576,
    SPELL_HUNTER_MASTERS_CALL_TRIGGERED             = 62305,
    SPELL_HUNTER_MISDIRECTION                       = 34477,
    SPELL_HUNTER_MOONLIGHT_CHAKRAM_DAMAGE           = 1266081,
    SPELL_HUNTER_MOONLIGHT_CHAKRAM_OVERRIDE         = 1264946,
    SPELL_HUNTER_MISDIRECTION_PROC                  = 35079,
    SPELL_HUNTER_NO_HARD_FEELINGS_TALENT            = 459546,
    SPELL_HUNTER_NO_HARD_FEELINGS_AURA              = 459547,
    SPELL_HUNTER_NO_SCOPE                           = 473385,
    SPELL_HUNTER_PET_HEART_OF_THE_PHOENIX_TRIGGERED = 54114,
    SPELL_HUNTER_PET_HEART_OF_THE_PHOENIX_DEBUFF    = 55711,
    SPELL_HUNTER_POSTHASTE_INCREASE_SPEED           = 118922,
    SPELL_HUNTER_POSTHASTE_TALENT                   = 109215,
    SPELL_HUNTER_PRECISE_SHOTS                      = 260242,
    SPELL_HUNTER_QUICK_DRAW_SPEED                   = 1279347,
    SPELL_HUNTER_RAPID_FIRE                         = 257044,
    SPELL_HUNTER_RAPID_FIRE_DAMAGE                  = 257045,
    SPELL_HUNTER_RAPID_FIRE_ENERGIZE                = 263585,
    SPELL_HUNTER_REJUVENATING_WIND_HEAL             = 385540,
    SPELL_HUNTER_SCOUTS_INSTINCTS                   = 459455,
    SPELL_HUNTER_SHRAPNEL_SHOT_TALENT               = 473520,
    SPELL_HUNTER_SHRAPNEL_SHOT_DEBUFF               = 474310,
    SPELL_HUNTER_STEADY_SHOT                        = 56641,
    SPELL_HUNTER_STEADY_SHOT_FOCUS                  = 77443,
    SPELL_HUNTER_STREAMLINE_TALENT                  = 260367,
    SPELL_HUNTER_STREAMLINE_BUFF                    = 342076,
    SPELL_HUNTER_SURGING_SHOTS_ACTION_BAR_GLOW      = 391561,
    SPELL_HUNTER_T9_4P_GREATNESS                    = 68130,
    SPELL_HUNTER_T29_2P_MARKSMANSHIP_DAMAGE         = 394371,
    SPELL_HUNTER_TAKE_AIM                           = 1273132,
    SPELL_HUNTER_TAR_TRAP_AREATRIGGER               = 187700,
    SPELL_HUNTER_TAR_TRAP_SLOW                      = 135299,
    SPELL_HUNTER_TENSILE_BOWSTRING                  = 471366,
    SPELL_HUNTER_TRAILBLAZER                        = 231390,
    SPELL_HUNTER_WILDERNESS_MEDICINE_TALENT         = 343242,
    SPELL_HUNTER_WILDERNESS_MEDICINE_DISPEL         = 384784,
    SPELL_HUNTER_WILD_THRASH                        = 1264359,
    SPELL_HUNTER_WILD_THRASH_DAMAGE                 = 1264355,
    SPELL_HUNTER_WILDFIRE_BOMB_DAMAGE               = 265157,
    SPELL_HUNTER_WILDFIRE_BOMB_DOT                  = 269747,
    SPELL_HUNTER_BARBED_SHOT_FOCUS                  = 246152,
    SPELL_HUNTER_BLOODSHED_PET                      = 321538,
    SPELL_HUNTER_BLOODSHED_TALENT                   = 1272099,
    SPELL_HUNTER_BESTIAL_WRATH_PET_DAMAGE           = 344572,
    SPELL_HUNTER_STOMP_TALENT                       = 199530,
    SPELL_HUNTER_STOMP_DAMAGE                       = 201754,
    SPELL_ROAR_OF_SACRIFICE_TRIGGERED               = 67481
};

// 131894 - A Murder of Crows
class spell_hun_a_murder_of_crows : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo
        ({
            SPELL_HUNTER_A_MURDER_OF_CROWS_DAMAGE,
            SPELL_HUNTER_A_MURDER_OF_CROWS_VISUAL_1,
            SPELL_HUNTER_A_MURDER_OF_CROWS_VISUAL_2,
            SPELL_HUNTER_A_MURDER_OF_CROWS_VISUAL_3
        });
    }

    void HandleDummyTick(AuraEffect const* /*aurEff*/)
    {
        Unit* target = GetTarget();

        if (Unit* caster = GetCaster())
            caster->CastSpell(target, SPELL_HUNTER_A_MURDER_OF_CROWS_DAMAGE, true);

        target->CastSpell(target, SPELL_HUNTER_A_MURDER_OF_CROWS_VISUAL_1, true);
        target->CastSpell(target, SPELL_HUNTER_A_MURDER_OF_CROWS_VISUAL_2, true);
        target->CastSpell(target, SPELL_HUNTER_A_MURDER_OF_CROWS_VISUAL_3, true);
        target->CastSpell(target, SPELL_HUNTER_A_MURDER_OF_CROWS_VISUAL_3, true); // not a mistake, it is intended to cast twice
    }

    void RemoveEffect(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (GetTargetApplication()->GetRemoveMode() == AURA_REMOVE_BY_DEATH)
            if (Unit* caster = GetCaster())
                caster->GetSpellHistory()->ResetCooldown(GetId(), true);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_hun_a_murder_of_crows::HandleDummyTick, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
        OnEffectRemove += AuraEffectRemoveFn(spell_hun_a_murder_of_crows::RemoveEffect, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 186257 - Aspect of the Cheetah
class spell_hun_aspect_cheetah : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo
        ({
            SPELL_HUNTER_ASPECT_CHEETAH_SLOW
        });
    }

    void HandleOnRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (GetTargetApplication()->GetRemoveMode() == AURA_REMOVE_BY_EXPIRE)
            GetTarget()->CastSpell(GetTarget(), SPELL_HUNTER_ASPECT_CHEETAH_SLOW, true);
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_hun_aspect_cheetah::HandleOnRemove, EFFECT_0, SPELL_AURA_MOD_INCREASE_SPEED, AURA_EFFECT_HANDLE_REAL);
    }
};

// 1219162 - Aspect of the Fox (attached to 186257 - Aspect of the Cheetah)
class spell_hun_aspect_of_the_fox : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ SPELL_HUNTER_ASPECT_OF_THE_FOX })
            && ValidateSpellEffect({ { spellInfo->Id, EFFECT_2 } })
            && spellInfo->GetEffect(EFFECT_2).IsAura(SPELL_AURA_CAST_WHILE_WALKING);
    }

    bool Load() override
    {
        return !GetCaster()->HasAura(SPELL_HUNTER_ASPECT_OF_THE_FOX);
    }

    static void HandleCastWhileWalking(SpellScript const&, WorldObject*& target)
    {
        target = nullptr;
    }

    void Register() override
    {
        OnObjectTargetSelect += SpellObjectTargetSelectFn(spell_hun_aspect_of_the_fox::HandleCastWhileWalking, EFFECT_2, TARGET_UNIT_CASTER);
    }
};

// 186265 - Aspect of the Turtle
class spell_hun_aspect_of_the_turtle : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_HUNTER_ASPECT_OF_THE_TURTLE_PACIFY_AURA });
    }

    void OnApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        GetTarget()->CastSpell(GetTarget(), SPELL_HUNTER_ASPECT_OF_THE_TURTLE_PACIFY_AURA, true);
    }

    void OnRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        GetTarget()->RemoveAurasDueToSpell(SPELL_HUNTER_ASPECT_OF_THE_TURTLE_PACIFY_AURA);
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_hun_aspect_of_the_turtle::OnApply, EFFECT_0, SPELL_AURA_MOD_ATTACKER_MELEE_HIT_CHANCE, AURA_EFFECT_HANDLE_REAL);
        AfterEffectRemove += AuraEffectRemoveFn(spell_hun_aspect_of_the_turtle::OnRemove, EFFECT_0, SPELL_AURA_MOD_ATTACKER_MELEE_HIT_CHANCE, AURA_EFFECT_HANDLE_REAL);
    }
};

// 109248 - Binding Shot
class spell_hun_binding_shot : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_HUNTER_BINDING_SHOT_VISUAL_ARROW });
    }

    void HandleCast()
    {
        GetCaster()->CastSpell(GetExplTargetDest()->GetPosition(), SPELL_HUNTER_BINDING_SHOT_VISUAL_ARROW, TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR);
    }

    void Register() override
    {
        OnCast += SpellCastFn(spell_hun_binding_shot::HandleCast);
    }
};

// 109248 - Binding Shot
// Id - 1524
struct at_hun_binding_shot : AreaTriggerAI
{
    using AreaTriggerAI::AreaTriggerAI;

    void OnCreate(Spell const* /*creatingSpell*/) override
    {
        _scheduler.Schedule(1s, [this](TaskContext& task)
        {
            for (ObjectGuid const& guid : at->GetInsideUnits())
            {
                Unit* unit = ObjectAccessor::GetUnit(*at, guid);
                if (!unit)
                    continue;

                if (!unit->HasAura(SPELL_HUNTER_BINDING_SHOT_MARKER))
                    continue;

                unit->CastSpell(at->GetPosition(), SPELL_HUNTER_BINDING_SHOT_VISUAL, TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR);
            }

            task.Repeat(1s);
        });
    }

    void OnUnitEnter(Unit* unit) override
    {
        if (Unit* caster = at->GetCaster())
        {
            if (caster->IsValidAttackTarget(unit) && !unit->HasAura(SPELL_HUNTER_BINDING_SHOT_IMMUNE, caster->GetGUID()))
            {
                caster->CastSpell(unit, SPELL_HUNTER_BINDING_SHOT_MARKER, TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR);
                unit->CastSpell(at->GetPosition(), SPELL_HUNTER_BINDING_SHOT_VISUAL, TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR);
            }
        }
    }

    void OnUnitExit(Unit* unit, AreaTriggerExitReason /*reason*/) override
    {
        unit->RemoveAurasDueToSpell(SPELL_HUNTER_BINDING_SHOT_MARKER, at->GetCasterGuid());

        if (at->IsRemoved())
            return;

        if (Unit* caster = at->GetCaster())
        {
            if (caster->IsValidAttackTarget(unit) && !unit->HasAura(SPELL_HUNTER_BINDING_SHOT_IMMUNE, caster->GetGUID()))
            {
                caster->CastSpell(unit, SPELL_HUNTER_BINDING_SHOT_STUN, TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR);
                caster->CastSpell(unit, SPELL_HUNTER_BINDING_SHOT_IMMUNE, TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR);

                if (caster->HasAura(SPELL_HUNTER_HORSEHAIR_TETHER_TALENT))
                    unit->CastSpell(at->GetPosition(), SPELL_HUNTER_HORSEHAIR_TETHER_GRIP, TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR);
            }
        }
    }

    void OnUpdate(uint32 diff) override
    {
        _scheduler.Update(diff);
    }

private:
    TaskScheduler _scheduler;
};

// 466930 - Black Arrow
class spell_hun_black_arrow : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_HUNTER_BLACK_ARROW_PERIODIC_DAMAGE });
    }

    void HandleHitTarget(SpellEffIndex /*effIndex*/) const
    {
        GetCaster()->CastSpell(GetHitUnit(), SPELL_HUNTER_BLACK_ARROW_PERIODIC_DAMAGE, TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_hun_black_arrow::HandleHitTarget, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 467749 - Bleak Arrows
class spell_hun_bleak_arrows : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_0 } })
            && ValidateSpellInfo({ SPELL_HUNTER_AUTO_SHOT, spellInfo->GetEffect(EFFECT_0).TriggerSpell });
    }

    bool Load() override
    {
        return GetUnitOwner()->IsPlayer();
    }

    void ReplaceAutoShot(AuraEffect const* aurEff, AuraEffectHandleModes /*mode*/)
    {
        Player* target = GetUnitOwner()->ToPlayer();
        target->RemoveSpell(SPELL_HUNTER_AUTO_SHOT, false, false, true);
        target->LearnSpell(aurEff->GetSpellEffectInfo().TriggerSpell, true, 0, true);
        target->AddOverrideSpell(SPELL_HUNTER_AUTO_SHOT, aurEff->GetSpellEffectInfo().TriggerSpell); // this is a hack to work around auto shot being relearned on level change
    }

    void RestoreAutoShot(AuraEffect const* aurEff, AuraEffectHandleModes /*mode*/)
    {
        Player* target = GetUnitOwner()->ToPlayer();
        target->RemoveOverrideSpell(SPELL_HUNTER_AUTO_SHOT, aurEff->GetSpellEffectInfo().TriggerSpell);
        target->RemoveSpell(aurEff->GetSpellEffectInfo().TriggerSpell, false, false, true);
        target->LearnSpell(SPELL_HUNTER_AUTO_SHOT, true, 0, true);
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_hun_bleak_arrows::ReplaceAutoShot, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
        AfterEffectRemove += AuraEffectRemoveFn(spell_hun_bleak_arrows::RestoreAutoShot, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 467911 - Bleak Powder
class spell_hun_bleak_powder : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_HUNTER_BLEAK_POWDER_AREATRIGGER });
    }

    static void HandleProc(AuraScript const&, ProcEventInfo const& eventInfo)
    {
        eventInfo.GetActor()->CastSpell(eventInfo.GetActionTarget(), SPELL_HUNTER_BLEAK_POWDER_AREATRIGGER, TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR);
    }

    void Register() override
    {
        OnProc += AuraProcFn(spell_hun_bleak_powder::HandleProc);
    }
};

// 467912 - Bleak Powder
class spell_hun_bleak_powder_areatrigger_summon : public SpellScript
{
    void UpdateOrientation(SpellDestination& target) const
    {
        Position pos = target._position;
        pos.SetOrientation(GetCaster()->GetAbsoluteAngle(pos));
        target.Relocate(pos);
    }

    void Register() override
    {
        OnDestinationTargetSelect += SpellDestinationTargetSelectFn(spell_hun_bleak_powder_areatrigger_summon::UpdateOrientation, EFFECT_0, TARGET_DEST_TARGET_ENEMY);
    }
};

// 467912 - Bleak Powder
struct at_hun_bleak_powder : public AreaTriggerAI
{
    using AreaTriggerAI::AreaTriggerAI;

    void OnUnitEnter(Unit* unit) override
    {
        Unit* caster = at->GetCaster();
        Player* player = caster->ToPlayer();

        if (!player)
            return;

        if (player->IsValidAttackTarget(unit))
        {
            if (player->GetPrimarySpecialization() == ChrSpecialization::HunterMarksmanship)
                player->CastSpell(unit, SPELL_HUNTER_BLEAK_POWDER_DAMAGE_MARKSMANSHIP, TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR);
            else if (player->GetPrimarySpecialization() == ChrSpecialization::HunterBeastMastery)
                player->CastSpell(unit, SPELL_HUNTER_BLEAK_POWDER_DAMAGE_BEAST_MASTERY, TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR);
        }
    }
};

// 389019 - Bulletstorm
class spell_hun_bulletstorm : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_HUNTER_BULLETSTORM });
    }

    void HandleProc(ProcEventInfo const& eventInfo) const
    {
        eventInfo.GetActor()->CastSpell(eventInfo.GetActor(), SPELL_HUNTER_BULLETSTORM, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = eventInfo.GetProcSpell()
        });
    }

    void Register() override
    {
        OnProc += AuraProcFn(spell_hun_bulletstorm::HandleProc);
    }
};

// 204089 - Bullseye
class spell_hun_bullseye : public AuraScript
{
    static bool CheckEffectProc(AuraScript const&, AuraEffect const* aurEff, ProcEventInfo const& eventInfo)
    {
        return eventInfo.GetActionTarget()->HealthBelowPct(aurEff->GetAmount());
    }

    void Register() override
    {
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_hun_bullseye::CheckEffectProc, EFFECT_0, SPELL_AURA_PROC_TRIGGER_SPELL);
    }
};

// 378750 - Cobra Sting
class spell_hun_cobra_sting : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_1 } });
    }

    bool RollProc(AuraEffect const* /*aurEff*/, ProcEventInfo& /*procInfo*/)
    {
        return roll_chance(GetEffect(EFFECT_1)->GetAmount());
    }

    void Register() override
    {
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_hun_cobra_sting::RollProc, EFFECT_0, SPELL_AURA_PROC_TRIGGER_SPELL);
    }
};

// 5116 - Concussive Shot (attached to 193455 - Cobra Shot and 56641 - Steady Shot)
class spell_hun_concussive_shot : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo ({ SPELL_HUNTER_CONCUSSIVE_SHOT,  })
            && ValidateSpellEffect({ { SPELL_HUNTER_STEADY_SHOT, EFFECT_2 } });
    }

    void HandleDuration(SpellEffIndex /*effIndex*/) const
    {
        Unit* caster = GetCaster();

        if (Aura* concussiveShot = GetHitUnit()->GetAura(SPELL_HUNTER_CONCUSSIVE_SHOT, caster->GetGUID()))
        {
            SpellInfo const* steadyShot = sSpellMgr->AssertSpellInfo(SPELL_HUNTER_STEADY_SHOT, GetCastDifficulty());
            Milliseconds extraDuration = duration_cast<Milliseconds>(FloatSeconds(steadyShot->GetEffect(EFFECT_2).CalcValue(caster) / 10));
            Milliseconds newDuration = Milliseconds(concussiveShot->GetDuration()) + extraDuration;
            concussiveShot->SetDuration(newDuration.count());
            concussiveShot->SetMaxDuration(newDuration.count());
        }
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_hun_concussive_shot::HandleDuration, EFFECT_FIRST_FOUND, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 343244 - Disruptive Rounds
class spell_hun_disruptive_rounds : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_HUNTER_DISRUPTIVE_ROUNDS_ENERGIZE });
    }

    static void HandleProc(AuraScript const&, ProcEventInfo const& eventInfo)
    {
        eventInfo.GetActor()->CastSpell(eventInfo.GetActor(), SPELL_HUNTER_DISRUPTIVE_ROUNDS_ENERGIZE, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = eventInfo.GetProcSpell()
        });
    }

    void Register() override
    {
        OnProc += AuraProcFn(spell_hun_disruptive_rounds::HandleProc);
    }
};

// 459517 - Concussive Shot (attached to 186265 - Aspect of the Turtle and 5384 - Feign Death)
class spell_hun_emergency_salve : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_HUNTER_EMERGENCY_SALVE_TALENT, SPELL_HUNTER_EMERGENCY_SALVE_DISPEL });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_HUNTER_EMERGENCY_SALVE_TALENT);
    }

    void HandleAfterCast() const
    {
        GetCaster()->CastSpell(GetCaster(), SPELL_HUNTER_EMERGENCY_SALVE_DISPEL, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell()
        });
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_hun_emergency_salve::HandleAfterCast);
    }
};

// 109304 - Exhilaration
class spell_hun_exhilaration : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_HUNTER_EXHILARATION_R2, SPELL_HUNTER_LONE_WOLF });
    }

    void HandleOnHit()
    {
        if (GetCaster()->HasAura(SPELL_HUNTER_EXHILARATION_R2) && !GetCaster()->HasAura(SPELL_HUNTER_LONE_WOLF))
            GetCaster()->CastSpell(nullptr, SPELL_HUNTER_EXHILARATION_PET, true);
    }

    void Register() override
    {
        OnHit += SpellHitFn(spell_hun_exhilaration::HandleOnHit);
    }
};

namespace HunterTierSet
{
    static constexpr uint32 BeastMastery2pc = 1296631;
    static constexpr uint32 BeastMastery4pc = 1296632;
    static constexpr uint32 CobraFang = 1299389;
    static constexpr uint32 CobraCleave = 1299409;
    static constexpr uint32 BeastCleaveBuff = 268877;
    static constexpr uint32 Marksmanship4pc = 1296634;
    static constexpr uint32 Survival4pc = 1296635;
    static constexpr uint32 MongooseFury = 259388;

    // The Stomp a 2-piece adds deals this percent of a regular one.
    struct StompEffectiveness
    {
        int32 Pct = 100;
    };

    // A spell with a charge category recovers through it, so the reduction moves the charge's recovery.
    static void ReduceCooldown(Unit* unit, uint32 spellId, Milliseconds reduction)
    {
        SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(spellId, DIFFICULTY_NONE);
        if (!spellInfo)
            return;
        SpellHistory* history = unit->GetSpellHistory();
        if (spellInfo->ChargeCategoryId)
            history->ModifyChargeRecoveryTime(spellInfo->ChargeCategoryId, -reduction);
        else
            history->ModifyCooldown(spellInfo, -reduction);
    }
}

namespace HunterSurvival
{
    static constexpr uint32 TipOfTheSpearTalent = 260285;
    static constexpr uint32 TipOfTheSpearBuff = 260286;
    static constexpr uint32 PrimalSurge = 1272154;
    static constexpr uint32 StrikeAsOneTalent = 1251717;
    static constexpr uint32 StrikeAsOneDamage = 1251779;
    static constexpr uint32 MongooseFury = 259388;
    static constexpr uint32 MongooseRounds = 1253945;
    static constexpr uint32 WildfireBomb = 259495;
    static constexpr uint32 Boomstick = 1261193;
    static constexpr uint32 KillCommandWildfireBomb = 460198;       // Kill Command takes time off Wildfire Bomb
    static constexpr uint32 WildfireShells = 1261229;               // so does a Boomstick that hits
    static constexpr uint32 StalkAndStrike = 1266069;               // and a thrown Moonlight Chakram
    static constexpr uint32 BoomstickReload = 1262409;              // each enemy a Wildfire Bomb hits takes time off Boomstick
    static constexpr uint32 RaptorSwipeTalent = 1259003;
    static constexpr uint32 RaptorSwipeAlways = 1259019;
    static constexpr uint32 RaptorSwipeOverride = 1273155;
    static constexpr uint32 RaptorSwipe = 1262293;
    static constexpr uint32 SentinelTalent = 1253599;
    static constexpr uint32 SentinelsMark = 1253601;
    static constexpr uint32 MoonsBlessing = 1253825;
    static constexpr uint32 LunarStormTalent = 1253732;
    static constexpr uint32 LunarStormDamage = 1253733;

    /// Takes the milliseconds of \a talent's effect off \a spellId's cooldown when \a hunter has the talent.
    static void TalentReducesCooldown(Unit* hunter, uint32 talent, SpellEffIndex effect, uint32 spellId, int32 times = 1)
    {
        if (AuraEffect const* amount = hunter->GetAuraEffect(talent, effect))
            HunterTierSet::ReduceCooldown(hunter, spellId, Milliseconds(int64(amount->GetAmountAsInt()) * times));
    }
}

namespace HunterBeastMastery
{
    static constexpr uint32 CobraShot = 193455;
    static constexpr uint32 BarbedShot = 217200;
    static constexpr uint32 ScentOfBlood = 193532;
    static constexpr uint32 KillCommand = 34026;
    static constexpr uint32 WarOrders = 393933;
    static constexpr uint32 PackTactics = 321014;
    static constexpr uint32 PackTacticsFocus = 1282660;
    static constexpr uint32 SerpentineStrikes = 468701;
    static constexpr uint32 SerpentineStrikesFocus = 1282710;
    static constexpr uint32 DireSummons = 472352;
    static constexpr uint32 HowlWait = 471877;
    static constexpr uint32 HogstriderBuff = 472640;
}

// 193455 - Cobra Shot: effect 2 shortens Kill Command's recharge by its value in seconds, Dire Summons shortens Howl of
// the Pack Leader's wait; with Serpentine Strikes a critical Cobra Shot refunds 1282710's Focus; the shot spends Hogstrider.
class spell_hun_cobra_shot : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ HunterBeastMastery::KillCommand, HunterBeastMastery::SerpentineStrikesFocus });
    }

    void HandleKillCommandCooldown(SpellEffIndex /*effIndex*/) const
    {
        Unit* caster = GetCaster();
        HunterTierSet::ReduceCooldown(caster, HunterBeastMastery::KillCommand, Milliseconds(int64(GetEffectValue() * 1000.0)));

        // Dire Summons: Cobra Shot shortens Howl of the Pack Leader's wait by effect 2 milliseconds.
        if (AuraEffect const* direSummons = caster->GetAuraEffect(HunterBeastMastery::DireSummons, EFFECT_2))
            if (Aura* wait = caster->GetAura(HunterBeastMastery::HowlWait))
            {
                int32 const left = wait->GetDuration() - direSummons->GetAmountAsInt();
                if (left <= 0)
                    wait->Remove();
                else
                    wait->SetDuration(left);
            }
    }

    // The crit is rolled before launch; a missile's targets leave the spell's target list before its hit hooks run.
    void HandleSerpentineStrikes(SpellEffIndex /*effIndex*/) const
    {
        Unit* caster = GetCaster();
        if (IsHitCrit() && GetHitUnit() == GetExplTargetUnit() && caster->HasAura(HunterBeastMastery::SerpentineStrikes))
            caster->CastSpell(caster, HunterBeastMastery::SerpentineStrikesFocus, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_FULL_MASK,
                .TriggeringSpell = GetSpell()
            });
    }

    // Hogstrider's bonus (472640, no charges in its aura options) lasts for the next Cobra Shot only.
    void ConsumeHogstrider() const
    {
        if (GetHitUnit() == GetExplTargetUnit())
            GetCaster()->RemoveAurasDueToSpell(HunterBeastMastery::HogstriderBuff);
    }

    void Register() override
    {
        AfterHit += SpellHitFn(spell_hun_cobra_shot::ConsumeHogstrider);
        OnEffectHit += SpellEffectFn(spell_hun_cobra_shot::HandleKillCommandCooldown, EFFECT_2, SPELL_EFFECT_DUMMY);
        OnEffectLaunchTarget += SpellEffectFn(spell_hun_cobra_shot::HandleSerpentineStrikes, EFFECT_1, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 469880 - Barbed Scales: Cobra Shot shortens Barbed Shot's recharge by effect 0 milliseconds.
class spell_hun_barbed_scales : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ HunterBeastMastery::BarbedShot }) && ValidateSpellEffect({ { spellInfo->Id, EFFECT_0 } });
    }

    bool CheckProc(ProcEventInfo& eventInfo)
    {
        return eventInfo.GetSpellInfo() && eventInfo.GetSpellInfo()->Id == HunterBeastMastery::CobraShot;
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo& /*eventInfo*/)
    {
        HunterTierSet::ReduceCooldown(GetTarget(), HunterBeastMastery::BarbedShot, Milliseconds(aurEff->GetAmountAsInt()));
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_hun_barbed_scales::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_hun_barbed_scales::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 19574 - Bestial Wrath: with Scent of Blood Barbed Shot regains effect 0's charges.
class spell_hun_bestial_wrath_scent_of_blood : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ HunterBeastMastery::BarbedShot }) && ValidateSpellEffect({ { HunterBeastMastery::ScentOfBlood, EFFECT_0 } });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(HunterBeastMastery::ScentOfBlood);
    }

    void HandleAfterCast() const
    {
        Unit* caster = GetCaster();
        AuraEffect const* scent = caster->GetAuraEffect(HunterBeastMastery::ScentOfBlood, EFFECT_0);
        SpellInfo const* barbed = sSpellMgr->GetSpellInfo(HunterBeastMastery::BarbedShot, DIFFICULTY_NONE);
        if (!scent || !barbed || !barbed->ChargeCategoryId)
            return;
        for (int32 i = 0; i < scent->GetAmountAsInt(); ++i)
            caster->GetSpellHistory()->RestoreCharge(barbed->ChargeCategoryId);
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_hun_bestial_wrath_scent_of_blood::HandleAfterCast);
    }
};

// 259489 - Kill Command (Survival): with Tip of the Spear the hunter gains one Tip of the Spear stack, plus Primal Surge's
// effect 0 more.
class spell_hun_kill_command_tip_of_the_spear : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ HunterSurvival::TipOfTheSpearBuff })
            && ValidateSpellEffect({ { HunterSurvival::PrimalSurge, EFFECT_0 } });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(HunterSurvival::TipOfTheSpearTalent);
    }

    void HandleAfterCast() const
    {
        Unit* caster = GetCaster();
        int32 stacks = 1;
        if (AuraEffect const* surge = caster->GetAuraEffect(HunterSurvival::PrimalSurge, EFFECT_0))
            stacks += surge->GetAmountAsInt();
        HunterSurvival::TalentReducesCooldown(caster, HunterSurvival::KillCommandWildfireBomb, EFFECT_0, HunterSurvival::WildfireBomb);
        for (int32 i = 0; i < stacks; ++i)
            caster->CastSpell(caster, HunterSurvival::TipOfTheSpearBuff, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_FULL_MASK,
                .TriggeringSpell = GetSpell()
            });
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_hun_kill_command_tip_of_the_spear::HandleAfterCast);
    }
};

// 260286 - Tip of the Spear: the ability that spends a stack (spell_proc, one stack per affected spell) makes the pet
// Strike as One at that ability's target, at most once per the talent's proc recovery, and may call the Sentinel Owl, whose mark goes on
// that target. A Raptor Swipe that spends it strikes 1259019's effect 1 percent more.
class spell_hun_tip_of_the_spear : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ HunterSurvival::StrikeAsOneTalent, HunterSurvival::StrikeAsOneDamage, HunterSurvival::SentinelsMark })
            && ValidateSpellEffect({ { HunterSurvival::SentinelTalent, EFFECT_0 }, { HunterSurvival::RaptorSwipeAlways, EFFECT_1 } });
    }

    static void CallOwl(Unit* hunter, Unit* target)
    {
        if (!hunter->HasAura(HunterSurvival::SentinelTalent))
            return;
        int32 chance = int32(sSpellMgr->AssertSpellInfo(HunterSurvival::SentinelTalent, DIFFICULTY_NONE)->GetEffect(EFFECT_0).CalcValue());
        if (AuraEffect const* blessing = hunter->GetAuraEffect(HunterSurvival::MoonsBlessing, EFFECT_0))
            chance += blessing->GetAmountAsInt();
        if (!roll_chance(chance))
            return;
        hunter->CastSpell(target, HunterSurvival::SentinelsMark, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK
        });
        HunterSurvival::TalentReducesCooldown(hunter, HunterSurvival::MoonsBlessing, EFFECT_2, HunterSurvival::WildfireBomb);
    }

    void HandleProc(ProcEventInfo& eventInfo)
    {
        Unit* hunter = GetTarget();
        Aura const* strikeAsOne = hunter->GetAura(HunterSurvival::StrikeAsOneTalent);
        Unit* target = eventInfo.GetActionTarget();
        if (target && target != hunter && hunter->IsValidAttackTarget(target))
            CallOwl(hunter, target);
        if (!strikeAsOne || !target || target == hunter)
            return;
        SpellHistory* history = hunter->GetSpellHistory();
        if (history->HasCooldown(HunterSurvival::StrikeAsOneTalent))
            return;
        Unit* pet = hunter->GetGuardianPet();
        if (!pet || !pet->IsAlive())
            return;
        int32 strikes = 1;
        if (SpellInfo const* const spent = eventInfo.GetSpellInfo(); spent && spent->Id == HunterSurvival::RaptorSwipe)
            if (AuraEffect const* more = hunter->GetAuraEffect(HunterSurvival::RaptorSwipeAlways, EFFECT_1))
                strikes += more->GetAmountAsInt() / 100;
        for (int32 i = 0; i < strikes; ++i)
            pet->CastSpell(target, HunterSurvival::StrikeAsOneDamage, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_FULL_MASK
            });
        history->AddCooldown(HunterSurvival::StrikeAsOneTalent, 0, Milliseconds(strikeAsOne->GetSpellInfo()->ProcCooldown));
    }

    void Register() override
    {
        OnProc += AuraProcFn(spell_hun_tip_of_the_spear::HandleProc);
    }
};

// 186270 - Raptor Strike, 1262293 - Raptor Swipe: each strike adds a Mongoose Fury stack (the buff needs no talent). A Raptor Strike may turn
// the next one into a Raptor Swipe, which ends that.
class spell_hun_raptor_strike_mongoose_fury : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ HunterSurvival::MongooseFury, HunterSurvival::RaptorSwipeOverride });
    }

    void HandleAfterCast() const
    {
        GetCaster()->CastSpell(GetCaster(), HunterSurvival::MongooseFury, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringSpell = GetSpell()
        });
        Unit* hunter = GetCaster();
        if (GetSpellInfo()->Id == HunterSurvival::RaptorSwipe)
        {
            hunter->RemoveAurasDueToSpell(HunterSurvival::RaptorSwipeOverride);
            return;
        }
        AuraEffect const* swipe = hunter->GetAuraEffect(HunterSurvival::RaptorSwipeTalent, EFFECT_0);
        if (!swipe)
            return;
        AuraEffect const* always = hunter->GetAuraEffect(HunterSurvival::RaptorSwipeAlways, EFFECT_0);
        if (roll_chance((always ? always : swipe)->GetAmountAsInt()))
            hunter->CastSpell(hunter, HunterSurvival::RaptorSwipeOverride, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_FULL_MASK
            });
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_hun_raptor_strike_mongoose_fury::HandleAfterCast);
    }
};

// 1261193 - Boomstick: with Mongoose Rounds every blast adds effect 0's Mongoose Fury stacks.
class spell_hun_boomstick_mongoose_rounds : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ HunterSurvival::MongooseFury })
            && ValidateSpellEffect({ { HunterSurvival::MongooseRounds, EFFECT_0 } });
    }

    void HandlePeriodic(AuraEffect const* aurEff) const
    {
        Unit* caster = GetCaster();
        if (!caster)
            return;
        if (aurEff->GetTickNumber() == 1)
            HunterSurvival::TalentReducesCooldown(caster, HunterSurvival::WildfireShells, EFFECT_0, HunterSurvival::WildfireBomb);
        AuraEffect const* rounds = caster->GetAuraEffect(HunterSurvival::MongooseRounds, EFFECT_0);
        if (!rounds)
            return;
        for (int32 i = 0; i < rounds->GetAmountAsInt(); ++i)
            caster->CastSpell(caster, HunterSurvival::MongooseFury, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_FULL_MASK
            });
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_hun_boomstick_mongoose_rounds::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL);
    }
};

// 212431 - Explosive Shot
class spell_hun_explosive_shot : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_HUNTER_EXPLOSIVE_SHOT_AREA });
    }

    void HandlePeriodic(AuraEffect const* /*aurEff*/)
    {
        Unit* caster = GetCaster();
        if (!caster)
            return;
        caster->CastSpell(GetTarget()->GetPosition(), SPELL_HUNTER_EXPLOSIVE_SHOT_AREA, TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR);

        // Marksmanship 12.1 class set 4-piece (1296634): each burst shortens Aimed Shot's and Rapid Fire's cooldowns by effect 1 milliseconds.
        if (AuraEffect const* fourPiece = caster->GetAuraEffect(HunterTierSet::Marksmanship4pc, EFFECT_1))
        {
            Milliseconds const reduction(fourPiece->GetAmountAsInt());
            HunterTierSet::ReduceCooldown(caster, SPELL_HUNTER_AIMED_SHOT, reduction);
            HunterTierSet::ReduceCooldown(caster, SPELL_HUNTER_RAPID_FIRE, reduction);
            TC_LOG_INFO("spells.cast", "TierSet: Marksmanship 4pc {} Explosive Shot burst: Aimed Shot and Rapid Fire cooldowns -{} ms", caster->GetName(), reduction.count());
        }
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_hun_explosive_shot::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DAMAGE);
    }
};

// 1543 - Flare
class spell_hun_flare : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_HUNTER_FLARE_VISUAL });
    }

    void PlayVisual(SpellEffIndex /*effIndex*/) const
    {
        Unit* caster = GetCaster();
        uint32 spellXSpellVisualId = caster->GetCastSpellXSpellVisualId(sSpellMgr->AssertSpellInfo(SPELL_HUNTER_FLARE_VISUAL, DIFFICULTY_NONE));
        SpellXSpellVisualEntry const* sxsv = sSpellXSpellVisualStore.LookupEntry(spellXSpellVisualId);
        if (!sxsv)
            return;

        FloatSeconds travelTime = FloatMilliseconds(GetSpell()->GetDelayMoment()) + FloatSeconds(GetEffectValue());
        caster->SendPlaySpellVisual(*GetHitDest(), sxsv->SpellVisualID, SPELL_MISS_NONE, SPELL_MISS_NONE, travelTime.count(), true);
    }

    void Register() override
    {
        OnEffectLaunch += SpellEffectFn(spell_hun_flare::PlayVisual, EFFECT_0, SPELL_EFFECT_TRIGGER_MISSILE);
    }
};

// 132950 - Flare
// Ids - 510 and 35958
struct at_hun_flare : public AreaTriggerAI
{
    using AreaTriggerAI::AreaTriggerAI;

    void OnUnitEnter(Unit* unit) override
    {
        if (Unit* caster = at->GetCaster())
            if (caster->IsValidAttackTarget(unit))
                unit->CastSpell(unit, SPELL_HUNTER_FLARE_DISPEL, TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR);
    }

    void OnUnitExit(Unit* unit, AreaTriggerExitReason /*reason*/) override
    {
        unit->RemoveAurasDueToSpell(SPELL_HUNTER_FLARE_DISPEL);
    }
};

// 378767 - Focused Aim (attached to 260242 - Precise Shots)
class spell_hun_focused_aim : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_HUNTER_FOCUSED_AIM });
    }

    static void HandleProc(AuraScript const&, ProcEventInfo const& eventInfo)
    {
        if (AuraEffect const* focusedAim = eventInfo.GetActor()->GetAuraEffect(SPELL_HUNTER_FOCUSED_AIM, EFFECT_0))
            eventInfo.GetActor()->GetSpellHistory()->ModifyCooldown(SPELL_HUNTER_AIMED_SHOT, -Milliseconds(focusedAim->GetAmountAsInt()));
    }

    void Register() override
    {
        OnProc += AuraProcFn(spell_hun_focused_aim::HandleProc);
    }
};

// 236775 - High Explosive Trap
// 9810 - AreatriggerId
struct areatrigger_hun_high_explosive_trap : AreaTriggerAI
{
    using AreaTriggerAI::AreaTriggerAI;

    void OnUnitEnter(Unit* unit) override
    {
        if (Unit* caster = at->GetCaster())
        {
            if (caster->IsValidAttackTarget(unit))
            {
                caster->CastSpell(at->GetPosition(), SPELL_HUNTER_HIGH_EXPLOSIVE_TRAP_DAMAGE, TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR);
                at->Remove();
            }
        }
    }
};

// 19577 - Intimidation
// 474421 - Intimidation (Marksmanship)
class spell_hun_intimidation : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_HUNTER_INTIMIDATION_STUN });
    }

    bool Load() override
    {
        return GetCaster()->GetTypeId() == TYPEID_PLAYER;
    }

    SpellCastResult CheckPet() const
    {
        if (GetSpellInfo()->Id != SPELL_HUNTER_INTIMIDATION)
            return SPELL_CAST_OK;
        Pet* pet = GetCaster()->ToPlayer()->GetPet();
        if (!pet || !pet->IsAlive())
            return SPELL_FAILED_NO_PET;
        return SPELL_CAST_OK;
    }

    void HandleDummy(SpellEffIndex /*effIndex*/) const
    {
        // The Beast Mastery spell has the pet stun the target; the Marksmanship one is the hunter's own.
        Unit* stunner = GetCaster();
        if (GetSpellInfo()->Id == SPELL_HUNTER_INTIMIDATION)
        {
            Pet* pet = GetCaster()->ToPlayer()->GetPet();
            if (!pet || !pet->IsAlive())
                return;
            stunner = pet;
        }
        stunner->CastSpell(GetHitUnit(), SPELL_HUNTER_INTIMIDATION_STUN, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringSpell = GetSpell()
        });
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_hun_intimidation::CheckPet);
        OnEffectHitTarget += SpellEffectFn(spell_hun_intimidation::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 212658 - Hunting Party
class spell_hun_hunting_party : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo(
        {
            SPELL_HUNTER_EXHILARATION,
            SPELL_HUNTER_EXHILARATION_PET
        });
    }

    void HandleProc(AuraEffect* aurEff, ProcEventInfo& /*eventInfo*/)
    {
        PreventDefaultAction();
        GetTarget()->GetSpellHistory()->ModifyCooldown(SPELL_HUNTER_EXHILARATION, duration_cast<Milliseconds>(FloatSeconds(-aurEff->GetAmount())));
        GetTarget()->GetSpellHistory()->ModifyCooldown(SPELL_HUNTER_EXHILARATION_PET, duration_cast<Milliseconds>(FloatSeconds(-aurEff->GetAmount())));
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_hun_hunting_party::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 462032 - Implosive Trap
// 34378 - AreatriggerId
struct areatrigger_hun_implosive_trap : AreaTriggerAI
{
    using AreaTriggerAI::AreaTriggerAI;

    void OnUnitEnter(Unit* unit) override
    {
        if (Unit* caster = at->GetCaster())
        {
            if (caster->IsValidAttackTarget(unit))
            {
                caster->CastSpell(at->GetPosition(), SPELL_HUNTER_IMPLOSIVE_TRAP_DAMAGE, TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR);
                at->Remove();
            }
        }
    }
};

// 459506 - Kindling Flare (attached to 132950 - Flare)
class spell_hun_kindling_flare : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_HUNTER_KINDLING_FLARE });
    }

    void HandleFlare(SpellEffIndex effIndex)
    {
        if (GetCaster()->HasAura(SPELL_HUNTER_KINDLING_FLARE))
            PreventHitEffect(effIndex);
    }

    void HandleKindlingFlare(SpellEffIndex effIndex)
    {
        if (!GetCaster()->HasAura(SPELL_HUNTER_KINDLING_FLARE))
            PreventHitEffect(effIndex);
    }

    void Register() override
    {
        OnEffectLaunch += SpellEffectFn(spell_hun_kindling_flare::HandleFlare, EFFECT_0, SPELL_EFFECT_CREATE_AREATRIGGER);
        OnEffectLaunch += SpellEffectFn(spell_hun_kindling_flare::HandleKindlingFlare, EFFECT_1, SPELL_EFFECT_CREATE_AREATRIGGER);
    }
};

// 378016 - Latent Poison
class spell_hun_latent_poison_damage : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_HUNTER_LATENT_POISON_STACK });
    }

    void CalculateDamage()
    {
        if (Aura* stack = GetHitUnit()->GetAura(SPELL_HUNTER_LATENT_POISON_STACK, GetCaster()->GetGUID()))
        {
            SetHitDamage(GetHitDamage() * stack->GetStackAmount());
            stack->Remove();
        }
    }

    void Register() override
    {
        OnHit += SpellHitFn(spell_hun_latent_poison_damage::CalculateDamage);
    }
};

// 19434 - Aimed Shot
// 186270 - Raptor Strike
// 217200 - Barbed Shot
// 259387 - Mongoose Bite
class spell_hun_latent_poison_trigger : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_HUNTER_LATENT_POISON_STACK, SPELL_HUNTER_LATENT_POISON_DAMAGE });
    }

    void TriggerDamage()
    {
        if (GetHitUnit()->HasAura(SPELL_HUNTER_LATENT_POISON_STACK, GetCaster()->GetGUID()))
            GetCaster()->CastSpell(GetHitUnit(), SPELL_HUNTER_LATENT_POISON_DAMAGE, GetSpell());
    }

    void Register() override
    {
        AfterHit += SpellHitFn(spell_hun_latent_poison_trigger::TriggerDamage);
    }
};

// 336904 - Latent Poison Injectors
class spell_hun_latent_poison_injectors_damage : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_HUNTER_LATENT_POISON_INJECTORS_STACK });
    }

    void CalculateDamage()
    {
        if (Aura* stack = GetHitUnit()->GetAura(SPELL_HUNTER_LATENT_POISON_INJECTORS_STACK, GetCaster()->GetGUID()))
        {
            SetHitDamage(GetHitDamage() * stack->GetStackAmount());
            stack->Remove();
        }
    }

    void Register() override
    {
        OnHit += SpellHitFn(spell_hun_latent_poison_injectors_damage::CalculateDamage);
    }
};

// 186270 - Raptor Strike
// 259387 - Mongoose Bite
class spell_hun_latent_poison_injectors_trigger : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_HUNTER_LATENT_POISON_INJECTORS_STACK, SPELL_HUNTER_LATENT_POISON_INJECTORS_DAMAGE });
    }

    void TriggerDamage()
    {
        if (GetHitUnit()->HasAura(SPELL_HUNTER_LATENT_POISON_INJECTORS_STACK, GetCaster()->GetGUID()))
            GetCaster()->CastSpell(GetHitUnit(), SPELL_HUNTER_LATENT_POISON_INJECTORS_DAMAGE, GetSpell());
    }

    void Register() override
    {
        AfterHit += SpellHitFn(spell_hun_latent_poison_injectors_trigger::TriggerDamage);
    }
};

// 194595 - Lock and Load
class spell_hun_lock_and_load : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_HUNTER_LOCK_AND_LOAD });
    }

    static bool CheckProc(AuraScript const&, AuraEffect const* aurEff, ProcEventInfo const& /*eventInfo*/)
    {
        return roll_chance(aurEff->GetAmount());
    }

    static void HandleProc(AuraScript const&, AuraEffect const* /*aurEff*/, ProcEventInfo const& eventInfo)
    {
        Unit* caster = eventInfo.GetActor();
        caster->CastSpell(caster, SPELL_HUNTER_LOCK_AND_LOAD, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR
        });
    }

    void Register() override
    {
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_hun_lock_and_load::CheckProc, EFFECT_0, SPELL_AURA_DUMMY);
        OnEffectProc += AuraEffectProcFn(spell_hun_lock_and_load::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 1217788 - Manhunter
class spell_hun_manhunter : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_HUNTER_GREVIOUS_INJURY });
    }

    static bool CheckProc(AuraScript const&, ProcEventInfo const& eventInfo)
    {
        return eventInfo.GetActionTarget()->IsPlayer();
    }

    static void HandleEffectProc(AuraScript const&, AuraEffect const* aurEff, ProcEventInfo const& eventInfo)
    {
        eventInfo.GetActor()->CastSpell(eventInfo.GetActionTarget(), SPELL_HUNTER_GREVIOUS_INJURY, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringAura = aurEff
        });
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_hun_manhunter::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_hun_manhunter::HandleEffectProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 260309 - Master Marksman
class spell_hun_master_marksman : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_HUNTER_MASTER_MARKSMAN, EFFECT_0 } })
            && sSpellMgr->AssertSpellInfo(SPELL_HUNTER_MASTER_MARKSMAN, DIFFICULTY_NONE)->GetEffect(EFFECT_0).GetPeriodicTickCount() > 0;
    }

    static void HandleProc(AuraScript const&, AuraEffect const* aurEff, ProcEventInfo const& eventInfo)
    {
        uint32 ticks = sSpellMgr->AssertSpellInfo(SPELL_HUNTER_MASTER_MARKSMAN, DIFFICULTY_NONE)->GetEffect(EFFECT_0).GetPeriodicTickCount();
        SpellEffectValue damage = CalculatePct(eventInfo.GetDamageInfo()->GetDamage(), aurEff->GetAmount()) / ticks;

        eventInfo.GetActor()->CastSpell(eventInfo.GetActionTarget(), SPELL_HUNTER_MASTER_MARKSMAN, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .SpellValueOverrides = { { SPELLVALUE_BASE_POINT0, damage } }
        });
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_hun_master_marksman::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 53271 - Masters Call
class spell_hun_masters_call : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_0 } })
            && ValidateSpellInfo({ SPELL_HUNTER_MASTERS_CALL_TRIGGERED, uint32(spellInfo->GetEffect(EFFECT_0).CalcValueAsInt()) });
    }

    bool Load() override
    {
        return GetCaster()->GetTypeId() == TYPEID_PLAYER;
    }

    SpellCastResult DoCheckCast()
    {
        Guardian* pet = GetCaster()->ToPlayer()->GetGuardianPet();
        ASSERT(pet); // checked in Spell::CheckCast

        if (!pet->IsPet() || !pet->IsAlive())
            return SPELL_FAILED_NO_PET;

        // Do a mini Spell::CheckCasterAuras on the pet, no other way of doing this
        SpellCastResult result = SPELL_CAST_OK;
        uint32 const unitflag = pet->m_unitData->Flags;
        if (!pet->GetCharmerGUID().IsEmpty())
            result = SPELL_FAILED_CHARMED;
        else if (unitflag & UNIT_FLAG_STUNNED)
            result = SPELL_FAILED_STUNNED;
        else if (unitflag & UNIT_FLAG_FLEEING)
            result = SPELL_FAILED_FLEEING;
        else if (unitflag & UNIT_FLAG_CONFUSED)
            result = SPELL_FAILED_CONFUSED;

        if (result != SPELL_CAST_OK)
            return result;

        Unit* target = GetExplTargetUnit();
        if (!target)
            return SPELL_FAILED_BAD_TARGETS;

        if (!pet->IsWithinLOSInMap(target))
            return SPELL_FAILED_LINE_OF_SIGHT;

        return SPELL_CAST_OK;
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        GetCaster()->ToPlayer()->GetPet()->CastSpell(GetHitUnit(), GetEffectValueAsInt(), true);
    }

    void HandleScriptEffect(SpellEffIndex /*effIndex*/)
    {
        GetHitUnit()->CastSpell(nullptr, SPELL_HUNTER_MASTERS_CALL_TRIGGERED, true);
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_hun_masters_call::DoCheckCast);

        OnEffectHitTarget += SpellEffectFn(spell_hun_masters_call::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
        OnEffectHitTarget += SpellEffectFn(spell_hun_masters_call::HandleScriptEffect, EFFECT_1, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

// 34477 - Misdirection
class spell_hun_misdirection : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_HUNTER_MISDIRECTION_PROC });
    }

    void OnRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (GetTargetApplication()->GetRemoveMode() == AURA_REMOVE_BY_DEFAULT || GetTargetApplication()->GetRemoveMode() == AURA_REMOVE_BY_INTERRUPT)
            return;

        if (!GetTarget()->HasAura(SPELL_HUNTER_MISDIRECTION_PROC))
            GetTarget()->GetThreatManager().UnregisterRedirectThreat(SPELL_HUNTER_MISDIRECTION);
    }

    void HandleProc(AuraEffect* aurEff, ProcEventInfo& /*eventInfo*/)
    {
        PreventDefaultAction();
        GetTarget()->CastSpell(GetTarget(), SPELL_HUNTER_MISDIRECTION_PROC, aurEff);
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_hun_misdirection::OnRemove, EFFECT_2, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
        OnEffectProc += AuraEffectProcFn(spell_hun_misdirection::HandleProc, EFFECT_2, SPELL_AURA_DUMMY);
    }
};

// 35079 - Misdirection (Proc)
class spell_hun_misdirection_proc : public AuraScript
{
    void OnRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        GetTarget()->GetThreatManager().UnregisterRedirectThreat(SPELL_HUNTER_MISDIRECTION);
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_hun_misdirection_proc::OnRemove, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 459546 - No Hard Feelings (attached to 34477 - Misdirection)
class spell_hun_no_hard_feelings : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_HUNTER_NO_HARD_FEELINGS_TALENT, SPELL_HUNTER_NO_HARD_FEELINGS_AURA });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_HUNTER_NO_HARD_FEELINGS_TALENT);
    }

    void HandleHitTarget(SpellEffIndex /*effIndex*/) const
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        if (!target->IsPet() || target->GetOwnerGUID() != caster->GetGUID())
            return;

        caster->CastSpell(target, SPELL_HUNTER_NO_HARD_FEELINGS_AURA, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell()
        });
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_hun_no_hard_feelings::HandleHitTarget, EFFECT_0, SPELL_EFFECT_REDIRECT_THREAT);
    }
};

// 473385 - No Scope (attached to 257044 - Rapid Fire)
class spell_hun_no_scope : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_HUNTER_NO_SCOPE, SPELL_HUNTER_PRECISE_SHOTS });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_HUNTER_NO_SCOPE);
    }

    void HandleAfterCast() const
    {
        GetCaster()->CastSpell(GetCaster(), SPELL_HUNTER_PRECISE_SHOTS, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell()
        });
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_hun_no_scope::HandleAfterCast);
    }
};

// 459783 - Penetrating Shots
class spell_hun_penetrating_shots : public AuraScript
{
    void CalcAmount(AuraEffect const* /*aurEff*/, SpellEffectValue& amount, bool const& /*canBeRecalculated*/) const
    {
        if (AuraEffect const* amountHolder = GetEffect(EFFECT_1))
        {
            float critChanceDone = GetUnitOwner()->GetUnitCriticalChanceDone(BASE_ATTACK);
            amount = CalculatePct(critChanceDone, amountHolder->GetAmount());
        }
    }

    void UpdatePeriodic(AuraEffect const* aurEff) const
    {
        if (AuraEffect* bonus = GetEffect(EFFECT_0))
            bonus->RecalculateAmount(aurEff);
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_hun_penetrating_shots::CalcAmount, EFFECT_0, SPELL_AURA_MOD_CRIT_DAMAGE_BONUS);
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_hun_penetrating_shots::UpdatePeriodic, EFFECT_1, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 55709 - Pet Heart of the Phoenix
class spell_hun_pet_heart_of_the_phoenix : public SpellScript
{
    bool Load() override
    {
        if (!GetCaster()->IsPet())
            return false;
        return true;
    }

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_HUNTER_PET_HEART_OF_THE_PHOENIX_TRIGGERED, SPELL_HUNTER_PET_HEART_OF_THE_PHOENIX_DEBUFF });
    }

    void HandleScript(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        if (Unit* owner = caster->GetOwner())
        {
            if (!caster->HasAura(SPELL_HUNTER_PET_HEART_OF_THE_PHOENIX_DEBUFF))
            {
                CastSpellExtraArgs args(TRIGGERED_FULL_MASK);
                args.AddSpellBP0(100);
                owner->CastSpell(caster, SPELL_HUNTER_PET_HEART_OF_THE_PHOENIX_TRIGGERED, args);
                caster->CastSpell(caster, SPELL_HUNTER_PET_HEART_OF_THE_PHOENIX_DEBUFF, true);
            }
        }
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_hun_pet_heart_of_the_phoenix::HandleScript, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

// 109215 Posthaste (attached to 781 - Disengage)
class spell_hun_posthaste : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_HUNTER_POSTHASTE_TALENT, SPELL_HUNTER_POSTHASTE_INCREASE_SPEED });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_HUNTER_POSTHASTE_TALENT);
    }

    void HandleAfterCast() const
    {
        GetCaster()->RemoveMovementImpairingAuras(true);
        GetCaster()->CastSpell(GetCaster(), SPELL_HUNTER_POSTHASTE_INCREASE_SPEED, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell()
        });
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_hun_posthaste::HandleAfterCast);
    }
};

// 260240 - Precise Shots
class spell_hun_precise_shots : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_HUNTER_PRECISE_SHOTS });
    }

    void HandleProc(ProcEventInfo const& eventInfo) const
    {
        eventInfo.GetActor()->CastSpell(eventInfo.GetActor(), SPELL_HUNTER_PRECISE_SHOTS, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = eventInfo.GetProcSpell()
        });
    }

    void Register() override
    {
        OnProc += AuraProcFn(spell_hun_precise_shots::HandleProc);
    }
};

// 459794 - Quick Draw
class spell_hun_quick_draw : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_HUNTER_QUICK_DRAW_SPEED });
    }

    static void HandleProc(AuraScript const&, ProcEventInfo const& eventInfo)
    {
        eventInfo.GetActor()->CastSpell(eventInfo.GetActor(), SPELL_HUNTER_QUICK_DRAW_SPEED, TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR);
    }

    void Register() override
    {
        OnProc += AuraProcFn(spell_hun_quick_draw::HandleProc);
    }
};

// 1279347 - Quick Draw
class spell_hun_quick_draw_speed : public AuraScript
{
    static constexpr SpellEffectValue SpeedAmount = 5;

    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_0 } })
            && spellInfo->GetEffect(EFFECT_0).IsAura(SPELL_AURA_MOD_INCREASE_SPEED);
    }

    void UpdateSpeed(AuraEffect const* /*aurEff*/) const
    {
        if (AuraEffect* speed = GetEffect(EFFECT_0))
            speed->ChangeAmount(speed->GetAmount() - SpeedAmount);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_hun_quick_draw_speed::UpdateSpeed, EFFECT_1, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 257044 - Rapid Fire
class spell_hun_rapid_fire : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_HUNTER_RAPID_FIRE_DAMAGE });
    }

    void HandlePeriodic(AuraEffect const* /*aurEff*/) const
    {
        if (Unit* caster = GetCaster())
            caster->CastSpell(GetTarget(), SPELL_HUNTER_RAPID_FIRE_DAMAGE, TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_hun_rapid_fire::HandlePeriodic, EFFECT_1, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 257045 - Rapid Fire Damage
class spell_hun_rapid_fire_damage : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_HUNTER_RAPID_FIRE_ENERGIZE });
    }

    void HandleHit(SpellEffIndex /*effIndex*/) const
    {
        GetCaster()->CastSpell(nullptr, SPELL_HUNTER_RAPID_FIRE_ENERGIZE, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell()
        });
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_hun_rapid_fire_damage::HandleHit, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 385539 - Rejuvenating Wind
class spell_hun_rejuvenating_wind : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_HUNTER_REJUVENATING_WIND_HEAL, EFFECT_0 } })
            && sSpellMgr->AssertSpellInfo(SPELL_HUNTER_REJUVENATING_WIND_HEAL, DIFFICULTY_NONE)->GetEffect(EFFECT_0).GetPeriodicTickCount() > 0;
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo const& /*procEvent*/)
    {
        PreventDefaultAction();

        Unit* caster = GetTarget();

        uint32 ticks = sSpellMgr->AssertSpellInfo(SPELL_HUNTER_REJUVENATING_WIND_HEAL, DIFFICULTY_NONE)->GetEffect(EFFECT_0).GetPeriodicTickCount();
        SpellEffectValue heal = CalculatePct(caster->GetMaxHealth(), aurEff->GetAmount()) / ticks;

        caster->CastSpell(caster, SPELL_HUNTER_REJUVENATING_WIND_HEAL, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .SpellValueOverrides = { { SPELLVALUE_BASE_POINT0, heal } }
        });
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_hun_rejuvenating_wind::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 53480 - Roar of Sacrifice
class spell_hun_roar_of_sacrifice : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_ROAR_OF_SACRIFICE_TRIGGERED });
    }

    bool CheckProc(AuraEffect const* aurEff, ProcEventInfo& eventInfo)
    {
        DamageInfo* damageInfo = eventInfo.GetDamageInfo();
        if (!damageInfo || !(damageInfo->GetSchoolMask() & aurEff->GetMiscValue()))
            return false;

        if (!GetCaster())
            return false;

        return true;
    }

    void HandleProc(AuraEffect* aurEff, ProcEventInfo& eventInfo)
    {
        PreventDefaultAction();

        CastSpellExtraArgs args(aurEff);
        args.AddSpellBP0(CalculatePct(eventInfo.GetDamageInfo()->GetDamage(), aurEff->GetAmount()));
        eventInfo.GetActor()->CastSpell(GetCaster(), SPELL_ROAR_OF_SACRIFICE_TRIGGERED, args);
    }

    void Register() override
    {
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_hun_roar_of_sacrifice::CheckProc, EFFECT_1, SPELL_AURA_DUMMY);
        OnEffectProc += AuraEffectProcFn(spell_hun_roar_of_sacrifice::HandleProc, EFFECT_1, SPELL_AURA_DUMMY);
    }
};

// 37506 - Scatter Shot
class spell_hun_scatter_shot : public SpellScript
{
    bool Load() override
    {
        return GetCaster()->GetTypeId() == TYPEID_PLAYER;
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        Player* caster = GetCaster()->ToPlayer();
        // break Auto Shot and autohit
        caster->InterruptSpell(CURRENT_AUTOREPEAT_SPELL);
        caster->AttackStop();
        caster->SendAttackSwingCancelAttack();
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_hun_scatter_shot::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 459455 - Scout's Instincts (attached to 186257 - Aspect of the Cheetah)
class spell_hun_scouts_instincts : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ SPELL_HUNTER_SCOUTS_INSTINCTS })
            && ValidateSpellEffect({ { spellInfo->Id, EFFECT_1 } })
            && spellInfo->GetEffect(EFFECT_1).IsAura(SPELL_AURA_SPEED_LIMIT_MIN_PCT);
    }

    bool Load() override
    {
        return !GetCaster()->HasAura(SPELL_HUNTER_SCOUTS_INSTINCTS);
    }

    static void HandleMinSpeed(SpellScript const&, WorldObject*& target)
    {
        target = nullptr;
    }

    void Register() override
    {
        OnObjectTargetSelect += SpellObjectTargetSelectFn(spell_hun_scouts_instincts::HandleMinSpeed, EFFECT_1, TARGET_UNIT_CASTER);
    }
};

// 459533 - Scrappy
class spell_hun_scrappy : public AuraScript
{
    static constexpr std::array<uint32, 3> AffectedSpellIds = { SPELL_HUNTER_BINDING_SHOT, SPELL_HUNTER_INTIMIDATION, SPELL_HUNTER_INTIMIDATION_MARKSMANSHIP };

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo(AffectedSpellIds);
    }

    void HandleEffectProc(AuraEffect const* aurEff, ProcEventInfo const& /*eventInfo*/) const
    {
        for (uint32 spellId : AffectedSpellIds)
            GetTarget()->GetSpellHistory()->ModifyCooldown(spellId, -Milliseconds(aurEff->GetAmountAsInt()));
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_hun_scrappy::HandleEffectProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 473520 - Shrapnel Shot
class spell_hun_shrapnel_shot : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_HUNTER_LOCK_AND_LOAD });
    }

    void HandleProc(ProcEventInfo const& /*eventInfo*/) const
    {
        if (!roll_chance(GetEffect(EFFECT_0)->GetAmount()))
            return;

        GetCaster()->CastSpell(GetCaster(), SPELL_HUNTER_LOCK_AND_LOAD, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR
        });
    }

    void Register() override
    {
        OnProc += AuraProcFn(spell_hun_shrapnel_shot::HandleProc);
    }
};

// 56641 - Steady Shot
class spell_hun_steady_shot : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_HUNTER_STEADY_SHOT_FOCUS, SPELL_HUNTER_AIMED_SHOT, SPELL_HUNTER_MARKSMANSHIP_HUNTER_AURA });
    }

    bool Load() override
    {
        return GetCaster()->GetTypeId() == TYPEID_PLAYER;
    }

    void HandleOnHit() const
    {
        GetCaster()->CastSpell(GetCaster(), SPELL_HUNTER_STEADY_SHOT_FOCUS, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell()
        });

        if (GetCaster()->HasAura(SPELL_HUNTER_MARKSMANSHIP_HUNTER_AURA))
            GetCaster()->GetSpellHistory()->ModifyCooldown(SPELL_HUNTER_AIMED_SHOT, Milliseconds(-GetEffectInfo(EFFECT_1).CalcValueAsInt()));
    }

    void Register() override
    {
        OnHit += SpellHitFn(spell_hun_steady_shot::HandleOnHit);
    }
};

// 260367 - Streamline (attached to 257044 - Rapid Fire)
class spell_hun_streamline : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_HUNTER_STREAMLINE_TALENT, SPELL_HUNTER_STREAMLINE_BUFF });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_HUNTER_STREAMLINE_TALENT);
    }

    void HandleAfterCast() const
    {
        GetCaster()->CastSpell(GetCaster(), SPELL_HUNTER_STREAMLINE_BUFF, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell()
        });
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_hun_streamline::HandleAfterCast);
    }
};

// 391559 - Surging Shots
class spell_hun_surging_shots : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_HUNTER_RAPID_FIRE, SPELL_HUNTER_SURGING_SHOTS_ACTION_BAR_GLOW });
    }

    static bool RollProc(AuraScript const&, AuraEffect const* aurEff, ProcEventInfo const& /*procInfo*/)
    {
        return roll_chance(aurEff->GetAmount());
    }

    static void HandleProc(AuraScript const&, AuraEffect const* /*aurEff*/, ProcEventInfo const& eventInfo)
    {
        Unit* caster = eventInfo.GetActor();
        caster->GetSpellHistory()->ResetCooldown(SPELL_HUNTER_RAPID_FIRE, true);
        caster->CastSpell(caster, SPELL_HUNTER_SURGING_SHOTS_ACTION_BAR_GLOW, TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR);
    }

    void Register() override
    {
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_hun_surging_shots::RollProc, EFFECT_2, SPELL_AURA_DUMMY);
        OnEffectProc += AuraEffectProcFn(spell_hun_surging_shots::HandleProc, EFFECT_2, SPELL_AURA_DUMMY);
    }
};

// 1273132 Take Aim (attached to 257045 - Rapid Fire)
class spell_hun_take_aim : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_HUNTER_TAKE_AIM, SPELL_HUNTER_AIMED_SHOT });
    }

    bool Load() override
    {
        if (AuraEffect const* takeAim = GetCaster()->GetAuraEffect(SPELL_HUNTER_TAKE_AIM, EFFECT_1))
        {
            _aimedShotCooldownReduction = Milliseconds(-takeAim->GetAmountAsInt());
            return true;
        }
        return false;
    }

    void HandleOnHit() const
    {
        GetCaster()->GetSpellHistory()->ModifyCooldown(SPELL_HUNTER_AIMED_SHOT, _aimedShotCooldownReduction);
    }

    void Register() override
    {
        OnHit += SpellHitFn(spell_hun_take_aim::HandleOnHit);
    }

    Milliseconds _aimedShotCooldownReduction = 0ms;
};

// 1515 - Tame Beast
class spell_hun_tame_beast : public SpellScript
{
    static constexpr uint32 CallPetSpellIds[MAX_ACTIVE_PETS] =
    {
        883,
        83242,
        83243,
        83244,
        83245,
    };

    SpellCastResult CheckCast()
    {
        Player* caster = GetCaster()->ToPlayer();
        if (!caster)
            return SPELL_FAILED_DONT_REPORT;

        if (!GetExplTargetUnit())
            return SPELL_FAILED_BAD_IMPLICIT_TARGETS;

        if (Creature* target = GetExplTargetUnit()->ToCreature())
        {
            if (target->GetLevelForTarget(caster) > caster->GetLevel())
                return SPELL_FAILED_HIGHLEVEL;

            // use SMSG_PET_TAME_FAILURE?
            if (!target->GetCreatureTemplate()->IsTameable(caster->CanTameExoticPets(), target->GetCreatureDifficulty()))
                return SPELL_FAILED_BAD_TARGETS;

            if (PetStable const* petStable = caster->GetPetStable())
            {
                if (petStable->CurrentPetIndex)
                    return SPELL_FAILED_ALREADY_HAVE_SUMMON;

                auto freeSlotItr = std::find_if(petStable->ActivePets.begin(), petStable->ActivePets.end(), [](Optional<PetStable::PetInfo> const& petInfo)
                {
                    return !petInfo.has_value();
                });

                if (freeSlotItr == petStable->ActivePets.end())
                {
                    caster->SendTameFailure(PetTameResult::TooMany);
                    return SPELL_FAILED_DONT_REPORT;
                }

                // Check for known Call Pet X spells
                std::size_t freeSlotIndex = std::distance(petStable->ActivePets.begin(), freeSlotItr);
                if (!caster->HasSpell(CallPetSpellIds[freeSlotIndex]))
                {
                    caster->SendTameFailure(PetTameResult::TooMany);
                    return SPELL_FAILED_DONT_REPORT;
                }
            }

            if (!caster->GetCharmedGUID().IsEmpty())
                return SPELL_FAILED_ALREADY_HAVE_CHARM;

            if (!target->GetOwnerGUID().IsEmpty())
            {
                caster->SendTameFailure(PetTameResult::CreatureAlreadyOwned);
                return SPELL_FAILED_DONT_REPORT;
            }
        }
        else
            return SPELL_FAILED_BAD_IMPLICIT_TARGETS;

        return SPELL_CAST_OK;
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_hun_tame_beast::CheckCast);
    }
};

// 187700 - Tar Trap
// 4436 - AreatriggerId
struct areatrigger_hun_tar_trap : AreaTriggerAI
{
    using AreaTriggerAI::AreaTriggerAI;

    void OnCreate(Spell const* /*creatingSpell*/) override
    {
        if (Unit* caster = at->GetCaster())
        {
            if (caster->HasAura(SPELL_HUNTER_ENTRAPMENT_TALENT))
                caster->CastSpell(at->GetPosition(), SPELL_HUNTER_ENTRAPMENT_ROOT, TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR);
        }
    }

    void OnUnitEnter(Unit* unit) override
    {
        if (Unit* caster = at->GetCaster())
        {
            if (caster->IsValidAttackTarget(unit))
                caster->CastSpell(unit, SPELL_HUNTER_TAR_TRAP_SLOW, TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR);
        }
    }

    void OnUnitExit(Unit* unit, AreaTriggerExitReason /*reason*/) override
    {
        unit->RemoveAurasDueToSpell(SPELL_HUNTER_TAR_TRAP_SLOW, at->GetCasterGuid());
    }
};

// 187699 - Tar Trap
// 4435 - AreatriggerId
struct areatrigger_hun_tar_trap_activate : AreaTriggerAI
{
    using AreaTriggerAI::AreaTriggerAI;

    void OnUnitEnter(Unit* unit) override
    {
        if (Unit* caster = at->GetCaster())
        {
            if (caster->IsValidAttackTarget(unit))
            {
                caster->CastSpell(at->GetPosition(), SPELL_HUNTER_TAR_TRAP_AREATRIGGER, TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR);
                at->Remove();
            }
        }
    }
};

// 471366 - Tensile Bowstring (attached to 288613 - Trueshot)
class spell_hun_tensile_bowstring : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_HUNTER_TENSILE_BOWSTRING, EFFECT_1 } });
    }

    void CalcCastTimeReduction(AuraEffect const* /*aurEff*/, SpellEffectValue& amount, bool& /*canBeRecalculated*/) const
    {
        if (AuraEffect const* tensileBowstring = GetUnitOwner()->GetAuraEffect(SPELL_HUNTER_TENSILE_BOWSTRING, EFFECT_0))
            amount = -tensileBowstring->GetAmount();
    }

    void CalcPowerCostReduction(AuraEffect const* /*aurEff*/, SpellEffectValue& amount, bool& /*canBeRecalculated*/) const
    {
        if (AuraEffect const* tensileBowstring = GetUnitOwner()->GetAuraEffect(SPELL_HUNTER_TENSILE_BOWSTRING, EFFECT_1))
            amount = -tensileBowstring->GetAmount();
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_hun_tensile_bowstring::CalcCastTimeReduction, EFFECT_5, SPELL_AURA_ADD_PCT_MODIFIER);
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_hun_tensile_bowstring::CalcPowerCostReduction, EFFECT_6, SPELL_AURA_ADD_PCT_MODIFIER);
    }
};

// 199921 - Trailblazer
class spell_hun_trailblazer : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_HUNTER_TRAILBLAZER });
    }

    static void CalcPeriodic(AuraScript const&, AuraEffect const* /*aurEff*/, bool& isPeriodic, int32& amplitude)
    {
        isPeriodic = true;
        amplitude = 3 * IN_MILLISECONDS;
    }

    void HandleDummyTick(AuraEffect const* /*aurEff*/) const
    {
        Unit* caster = GetTarget();

        if (!caster->HasAura(SPELL_HUNTER_TRAILBLAZER))
            caster->CastSpell(caster, SPELL_HUNTER_TRAILBLAZER, TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR);
    }

    static void HandleProc(AuraScript const&, AuraEffect* aurEff, ProcEventInfo const& eventInfo)
    {
        aurEff->ResetPeriodic(true);
        eventInfo.GetActor()->RemoveAurasDueToSpell(SPELL_HUNTER_TRAILBLAZER);
    }

    void HandleOnRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/) const
    {
        GetTarget()->RemoveAurasDueToSpell(SPELL_HUNTER_TRAILBLAZER);
    }

    void Register() override
    {
        DoEffectCalcPeriodic += AuraEffectCalcPeriodicFn(spell_hun_trailblazer::CalcPeriodic, EFFECT_0, SPELL_AURA_DUMMY);
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_hun_trailblazer::HandleDummyTick, EFFECT_0, SPELL_AURA_DUMMY);
        OnEffectProc += AuraEffectProcFn(spell_hun_trailblazer::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
        AfterEffectRemove += AuraEffectRemoveFn(spell_hun_trailblazer::HandleOnRemove, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 67151 - Item - Hunter T9 4P Bonus (Steady Shot)
class spell_hun_t9_4p_bonus : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_HUNTER_T9_4P_GREATNESS });
    }

    bool CheckProc(ProcEventInfo& eventInfo)
    {
        if (eventInfo.GetActor()->GetTypeId() == TYPEID_PLAYER && eventInfo.GetActor()->ToPlayer()->GetPet())
            return true;
        return false;
    }

    void HandleProc(AuraEffect* aurEff, ProcEventInfo& eventInfo)
    {
        PreventDefaultAction();
        Unit* caster = eventInfo.GetActor();

        caster->CastSpell(caster->ToPlayer()->GetPet(), SPELL_HUNTER_T9_4P_GREATNESS, aurEff);
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_hun_t9_4p_bonus::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_hun_t9_4p_bonus::HandleProc, EFFECT_0, SPELL_AURA_PROC_TRIGGER_SPELL);
    }
};

// 394366 - Find The Mark
class spell_hun_t29_2p_marksmanship_bonus : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_HUNTER_T29_2P_MARKSMANSHIP_DAMAGE, EFFECT_0 } })
            && sSpellMgr->AssertSpellInfo(SPELL_HUNTER_T29_2P_MARKSMANSHIP_DAMAGE, DIFFICULTY_NONE)->GetEffect(EFFECT_0).GetPeriodicTickCount();
    }

    void HandleProc(AuraEffect* aurEff, ProcEventInfo& eventInfo)
    {
        PreventDefaultAction();

        Unit* caster = eventInfo.GetActor();
        uint32 ticks = sSpellMgr->AssertSpellInfo(SPELL_HUNTER_T29_2P_MARKSMANSHIP_DAMAGE, DIFFICULTY_NONE)->GetEffect(EFFECT_0).GetPeriodicTickCount();
        SpellEffectValue damage = CalculatePct(eventInfo.GetDamageInfo()->GetOriginalDamage(), aurEff->GetAmount()) / ticks;

        caster->CastSpell(eventInfo.GetActionTarget(), SPELL_HUNTER_T29_2P_MARKSMANSHIP_DAMAGE, CastSpellExtraArgs(aurEff)
            .SetTriggeringSpell(eventInfo.GetProcSpell())
            .AddSpellMod(SPELLVALUE_BASE_POINT0, damage));
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_hun_t29_2p_marksmanship_bonus::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 343242 Wilderness Medicine (attached to 136 - Mend Pet)
class spell_hun_wilderness_medicine : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_HUNTER_WILDERNESS_MEDICINE_TALENT, SPELL_HUNTER_WILDERNESS_MEDICINE_DISPEL });
    }

    bool Load() override
    {
        Unit const* caster = GetCaster();
        if (!caster)
            return false;

        AuraEffect const* wildernessMedicine = GetCaster()->GetAuraEffect(SPELL_HUNTER_WILDERNESS_MEDICINE_TALENT, EFFECT_1);
        if (!wildernessMedicine)
            return false;

        _dispelChance = wildernessMedicine->GetAmount();
        return true;
    }

    void OnPeriodic(AuraEffect const* aurEff) const
    {
        if (Unit* caster = GetCaster())
            if (roll_chance(_dispelChance))
                caster->CastSpell(GetTarget(), SPELL_HUNTER_WILDERNESS_MEDICINE_DISPEL, CastSpellExtraArgsInit{
                    .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
                    .TriggeringAura = aurEff
                });
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_hun_wilderness_medicine::OnPeriodic, EFFECT_0, SPELL_AURA_OBS_MOD_HEALTH);
    }

    SpellEffectValue _dispelChance = 0;
};

// 473523 - Windrunner Quiver
class spell_hun_windrunner_quiver : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_HUNTER_LOCK_AND_LOAD });
    }

    static bool CheckProc(AuraScript const&, AuraEffect const* aurEff, ProcEventInfo const& /*eventInfo*/)
    {
        return roll_chance(aurEff->GetAmount());
    }

    static void HandleProc(AuraScript const&, AuraEffect const* /*aurEff*/, ProcEventInfo const& eventInfo)
    {
        eventInfo.GetActor()->CastSpell(eventInfo.GetActor(), SPELL_HUNTER_LOCK_AND_LOAD, TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR);
    }

    void Register() override
    {
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_hun_windrunner_quiver::CheckProc, EFFECT_1, SPELL_AURA_DUMMY);
        OnEffectProc += AuraEffectProcFn(spell_hun_windrunner_quiver::HandleProc, EFFECT_1, SPELL_AURA_DUMMY);
    }
};

// Animal Companion (267116) and Nature's Ally (1282474): a stabled pet fights beside the hunter's pet. It obeys Kill
// Command and stomps with the pet. The core has no stable slot to summon from (SPELL_EFFECT_SUMMON_STABLED_PET is
// NULL), so the companion is the Dire Beast's beast template (271298, ally guardian properties 3236) wearing the pet's
// display, with the hunter pet's attack power. Animal Companion keeps one while the pet lives (summoned at the next
// Kill Command when missing); Nature's Ally adds one for its duration on each Bestial Wrath.
namespace HunterCompanion
{
    static constexpr uint32 AnimalCompanionTalent = 267116;
    static constexpr uint32 AnimalCompanionSummon = 273277;
    static constexpr uint32 NaturesAllyTalent     = 1273043;
    static constexpr uint32 NaturesAlly           = 1282474;
    static constexpr uint32 BeastEntry            = 271298;
    static constexpr uint32 SummonPropertiesId    = 3236;

    static bool IsCompanion(Unit const* unit)
    {
        if (!unit || !unit->IsGuardian() || unit->GetEntry() != BeastEntry || !unit->IsAlive())
            return false;
        uint32 const createdBy = unit->m_unitData->CreatedBySpell;
        return createdBy == AnimalCompanionSummon || createdBy == NaturesAlly;
    }

    static std::vector<Creature*> All(Unit* hunter)
    {
        std::vector<Creature*> companions;
        for (Unit* controlled : hunter->m_Controlled)
            if (IsCompanion(controlled))
                if (Creature* creature = controlled->ToCreature())
                    companions.push_back(creature);
        return companions;
    }

    static Creature* Summon(Unit* hunter, Unit* pet, uint32 spellId, Milliseconds duration)
    {
        SummonPropertiesEntry const* properties = sSummonPropertiesStore.LookupEntry(SummonPropertiesId);
        if (!properties || !hunter->IsInWorld())
            return nullptr;
        Position pos = pet->GetPosition();
        pet->MovePositionToFirstCollision(pos, 2.0f, float(M_PI) / 2.0f);
        TempSummon* summon = hunter->GetMap()->SummonCreature(BeastEntry, pos, properties, duration, hunter, spellId);
        if (!summon || !summon->IsGuardian())
            return nullptr;
        Guardian* companion = static_cast<Guardian*>(summon);
        companion->SetDisplayId(pet->GetDisplayId());
        companion->MakeHunterCompanion();
        // the pet's passive auras (family passives, the hunter's pet auras) carry its damage modifiers
        std::string copied;
        for (auto const& [auraId, application] : pet->GetAppliedAuras())
        {
            Aura const* aura = application->GetBase();
            if (!aura->IsPassive() || companion->HasAura(auraId))
                continue;
            Unit* auraCaster = aura->GetCasterGUID() == hunter->GetGUID() ? hunter : companion;
            if (auraCaster->AddAura(auraId, companion))
                copied += Trinity::StringFormat("{}{}", copied.empty() ? "" : ",", auraId);
        }
        companion->UpdateAllStats();
        TC_LOG_INFO("spells.cast", "Hunter companion: {} summons {} by spell {} for {} ms, attack power {:.0f} (pet {:.0f}), pet auras {}",
            hunter->GetName(), companion->GetGUID().ToString(), spellId, duration.count(),
            companion->GetTotalAttackPowerValue(BASE_ATTACK), pet->GetTotalAttackPowerValue(BASE_ATTACK), copied);
        return companion;
    }

    // Animal Companion: the companion stands while the pet lives.
    static void EnsureAnimalCompanion(Unit* hunter, Unit* pet)
    {
        if (!hunter->HasAura(AnimalCompanionTalent) || !pet || !pet->IsAlive())
            return;
        for (Creature* companion : All(hunter))
            if (companion->m_unitData->CreatedBySpell == AnimalCompanionSummon)
                return;
        Summon(hunter, pet, AnimalCompanionSummon, 0ms);
    }

    // Every companion casts the pet's spell at the target and fights it.
    static void Command(Unit* hunter, Unit* target, uint32 spellId, Spell const* triggering, std::any const& customArg = {})
    {
        for (Creature* companion : All(hunter))
        {
            if (target)
            {
                companion->CastSpell(target, spellId, CastSpellExtraArgs(TRIGGERED_FULL_MASK).SetTriggeringSpell(triggering).SetCustomArg(customArg));
                if (!companion->GetVictim() && companion->IsAIEnabled() && hunter->IsValidAttackTarget(target))
                    companion->AI()->AttackStart(target);
            }
            else
                companion->CastSpell(companion, spellId, CastSpellExtraArgs(TRIGGERED_FULL_MASK).SetTriggeringSpell(triggering));
        }
    }
}

// Beast Cleave (115939): Wild Thrash grants the hunter 268877 and every pet 118455 for 268877's duration (its base
// 4 s plus the talent's effect 1 duration modifier). While they are up, a pet's melee swing, basic attack and Bestial
// Wrath strike deal the talent's effect 0 percent of their damage (118459) to the other enemies around the pet; with
// Kill Cleave (378207) its Kill Command deals 378207 effect 0 percent of its damage (389448) the same way. The cleave
// spells ignore the caster's modifiers (SPELL_ATTR3_IGNORE_CASTER_MODIFIERS): the amount is the share of the hit.
namespace HunterBeastCleave
{
    static constexpr uint32 Talent          = 115939;
    static constexpr uint32 HunterBuff      = 268877;
    static constexpr uint32 PetBuff         = 118455;
    static constexpr uint32 Damage          = 118459;
    static constexpr uint32 KillCleave      = 378207;
    static constexpr uint32 KillCleaveDamage = 389448;

    static void Grant(Unit* hunter, Unit* pet)
    {
        if (!hunter->HasAura(Talent))
            return;
        hunter->CastSpell(hunter, HunterBuff, TRIGGERED_FULL_MASK);
        Aura* buff = hunter->GetAura(HunterBuff);
        if (!buff)
            return;
        // The talent's effect 1 lengthens 268877 by its amount in milliseconds; its spell modifier names no class mask
        // 268877 carries, so the length is set here.
        int32 duration = buff->GetDuration();
        if (AuraEffect const* lengthen = hunter->GetAuraEffect(Talent, EFFECT_1))
        {
            int32 const full = buff->GetSpellInfo()->GetDuration() + lengthen->GetAmount();
            if (duration < full)
            {
                duration = full;
                buff->SetMaxDuration(duration);
                buff->SetDuration(duration);
            }
        }
        std::vector<Unit*> pets;
        if (pet && pet->IsAlive())
            pets.push_back(pet);
        for (Creature* companion : HunterCompanion::All(hunter))
            pets.push_back(companion);
        for (Unit* beast : pets)
            if (Aura* petBuff = hunter->AddAura(PetBuff, beast))
            {
                petBuff->SetMaxDuration(duration);
                petBuff->SetDuration(duration);
            }
        TC_LOG_INFO("spells.cast", "Beast Cleave: {} Wild Thrash grants {} ms to {} pets", hunter->GetName(), duration, pets.size());
    }

    // The share of a pet's hit to the enemies around it, when its hunter's Beast Cleave is up.
    static void Cleave(Unit* pet, Unit* victim, uint32 damage, uint32 cleaveSpell, uint32 pctAura)
    {
        Unit* hunter = pet->GetOwner();
        if (!hunter || !victim || !damage || !hunter->HasAura(HunterBuff))
            return;
        AuraEffect const* pct = hunter->GetAuraEffect(pctAura, EFFECT_0);
        if (!pct)
            return;
        int32 const amount = int32(CalculatePct(damage, pct->GetAmount()));
        if (amount <= 0)
            return;
        pet->CastSpell(victim, cleaveSpell, CastSpellExtraArgs(TRIGGERED_FULL_MASK).AddSpellMod(SPELLVALUE_BASE_POINT0, amount));
    }
}

// Howl of the Pack Leader (471876): in combat, the first Kill Command after the 471877 wait summons the next Beast in
// the Wyvern, Boar, Bear order and starts the wait again. Dire Summons shortens the wait per Kill Command and Cobra Shot;
// Pack Mentality raises that Kill Command's damage and shortens Barbed Shot's recharge; Stampede! ends the wait on
// Bestial Wrath. The Wyvern is 471881 at 471881 s1 x 471876 s3 percent; the Boar is 471936 on the target and 471938
// around it, and with Hogstrider each grants 472640; the Bear (471993) is not summoned.
namespace HunterPackLeader
{
    static constexpr uint32 Talent         = 471876;
    static constexpr uint32 Wait           = 471877;
    static constexpr uint32 WyvernsCry     = 471881;
    static constexpr uint32 BoarCharge     = 471936;
    static constexpr uint32 BoarChargeArea = 471938;
    static constexpr uint32 PackMentality  = 472358;
    static constexpr uint32 DireSummons    = 472352;
    static constexpr uint32 Stampede       = 472741;
    static constexpr uint32 Hogstrider     = 472639;
    static constexpr uint32 HogstriderBuff = 472640;

    // The Kill Command damage bonus a Howl Kill Command passes to the pets' 83381.
    struct HowlKillCommand
    {
        int32 Pct = 0;
    };

    enum class Beast : uint8 { Wyvern, Boar, Bear };

    // Map threads summon concurrently: the per-hunter Beast order is read and advanced under the lock.
    static std::mutex NextBeastLock;
    static std::unordered_map<ObjectGuid, uint8> NextBeast;

    static Beast TakeNextBeast(ObjectGuid hunter)
    {
        std::lock_guard<std::mutex> lock(NextBeastLock);
        uint8& next = NextBeast[hunter];
        Beast const beast = Beast(next % 3);
        next = uint8((next + 1) % 3);
        return beast;
    }

    static void ShortenWait(Unit* hunter, uint8 direSummonsEffect)
    {
        AuraEffect const* direSummons = hunter->GetAuraEffect(DireSummons, direSummonsEffect);
        Aura* wait = hunter->GetAura(Wait);
        if (!direSummons || !wait)
            return;
        int32 const left = wait->GetDuration() - direSummons->GetAmountAsInt();
        if (left <= 0)
            wait->Remove();
        else
            wait->SetDuration(left);
    }

    static void Summon(Unit* hunter, Unit* target, Beast beast)
    {
        switch (beast)
        {
            case Beast::Wyvern:
                if (SpellInfo const* talent = sSpellMgr->GetSpellInfo(Talent, DIFFICULTY_NONE))
                    if (SpellInfo const* cry = sSpellMgr->GetSpellInfo(WyvernsCry, DIFFICULTY_NONE))
                    {
                        if (talent->GetEffects().size() <= EFFECT_2)
                            break;
                        int32 const pct = int32(cry->GetEffect(EFFECT_0).CalcValue(hunter) * talent->GetEffect(EFFECT_2).CalcValue(hunter));
                        CastSpellExtraArgs args(TRIGGERED_FULL_MASK);
                        for (SpellEffectInfo const& effect : cry->GetEffects())
                            args.AddSpellMod(SpellValueModFloat(int32(SPELLVALUE_BASE_POINT0) + int32(effect.EffectIndex)), float(pct));
                        hunter->CastSpell(hunter, WyvernsCry, args);
                    }
                break;
            case Beast::Boar:
                hunter->CastSpell(target, BoarCharge, TRIGGERED_FULL_MASK);
                hunter->CastSpell(target->GetPosition(), BoarChargeArea, TRIGGERED_FULL_MASK);
                if (hunter->HasAura(Hogstrider))
                    hunter->CastSpell(hunter, HogstriderBuff, TRIGGERED_FULL_MASK);
                break;
            case Beast::Bear:
                break;
        }
    }

    // Returns the Kill Command damage bonus percent when this Kill Command summons a Beast, 0 otherwise.
    static int32 OnKillCommand(Unit* hunter, Unit* target)
    {
        if (!hunter->HasAura(Talent) || !hunter->IsInCombat() || !target)
            return 0;
        if (hunter->HasAura(Wait))
        {
            ShortenWait(hunter, EFFECT_0);
            return 0;
        }

        Beast const beast = TakeNextBeast(hunter->GetGUID());
        Summon(hunter, target, beast);
        hunter->CastSpell(hunter, Wait, TRIGGERED_FULL_MASK);

        int32 bonus = 0;
        if (AuraEffect const* mentality = hunter->GetAuraEffect(PackMentality, EFFECT_0))
            bonus = mentality->GetAmountAsInt();
        if (AuraEffect const* barbedReduction = hunter->GetAuraEffect(PackMentality, EFFECT_1))
            HunterTierSet::ReduceCooldown(hunter, HunterBeastMastery::BarbedShot, Milliseconds(barbedReduction->GetAmountAsInt()));
        TC_LOG_INFO("spells.cast", "Howl of the Pack Leader: {} Kill Command summons beast {} on {}, Kill Command +{}%",
            hunter->GetName(), uint32(beast), target->GetName(), bonus);
        return bonus;
    }
}

// 83381 - Kill Command (the pet's strike): a Howl of the Pack Leader Kill Command adds its bonus percent; with Kill
// Cleave and Beast Cleave up, a share of the hit strikes the enemies around the pet (389448).
class spell_hun_kill_command_damage : public SpellScript
{
    void CalcHowl(SpellEffectInfo const& /*effectInfo*/, Unit* /*victim*/, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
    {
        if (HunterPackLeader::HowlKillCommand const* howl = std::any_cast<HunterPackLeader::HowlKillCommand>(&GetSpell()->m_customArg))
            AddPct(pctMod, howl->Pct);
    }

    void HandleKillCleave() const
    {
        if (GetHitDamage() > 0)
            HunterBeastCleave::Cleave(GetCaster(), GetHitUnit(), uint32(GetHitDamage()), HunterBeastCleave::KillCleaveDamage, HunterBeastCleave::KillCleave);
    }

    void Register() override
    {
        CalcDamage += SpellCalcDamageFn(spell_hun_kill_command_damage::CalcHowl);
        AfterHit += SpellHitFn(spell_hun_kill_command_damage::HandleKillCleave);
    }
};

// 34026 - Kill Command (Beast Mastery): the pet casts 83381 on the hunter's target
// 259489 - Kill Command (Survival): the pet casts 259277 on the hunter's target
// 321530 - Bloodshed: the pet casts 321538 on the hunter's target
// The command's own effects are DUMMY; the damage is the pet's spell, cast from the pet's attack power.
class spell_hun_kill_command : public SpellScript
{
public:
    explicit spell_hun_kill_command(uint32 petSpellId) : _petSpellId(petSpellId) { }

private:
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ _petSpellId });
    }

    SpellCastResult CheckPet() const
    {
        Unit* pet = GetCaster()->GetGuardianPet();
        if (!pet || !pet->IsAlive())
            return SPELL_FAILED_NO_PET;
        return SPELL_CAST_OK;
    }

    void HandleDummy(SpellEffIndex /*effIndex*/) const
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        Unit* pet = caster->GetGuardianPet();
        if (!pet || !pet->IsAlive() || !target)
            return;

        std::any howl;
        if (_petSpellId == SPELL_HUNTER_KILL_COMMAND_DAMAGE)
            if (int32 const howlPct = HunterPackLeader::OnKillCommand(caster, target))
                howl = HunterPackLeader::HowlKillCommand{ howlPct };

        SpellCastResult const result = pet->CastSpell(target, _petSpellId, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringSpell = GetSpell(),
            .CustomArg = howl
        });

        if (Creature* petCreature = pet->ToCreature())
            if (!pet->GetVictim() && petCreature->IsAIEnabled())
                petCreature->AI()->AttackStart(target);

        if (_petSpellId == SPELL_HUNTER_KILL_COMMAND_DAMAGE)
        {
            HunterCompanion::EnsureAnimalCompanion(caster, pet);
            HunterCompanion::Command(caster, target, _petSpellId, GetSpell(), howl);
        }

        if (Player* bot = caster->ToPlayer())
            if (bot->GetSession() && bot->GetSession()->IsBotSession())
                BotEvent("Combat", "pet", "command").Bot(bot).UInt("spell", GetSpellInfo()->Id).UInt("pet_spell", _petSpellId)
                    .UInt("result", uint32(result)).Real("pet_yd", pet->GetExactDist(target)).Bool("pet_los", pet->IsWithinLOSInMap(target))
                    .Bool("pet_in_map", pet->IsInMap(target)).Str("pet_victim", pet->GetVictim() ? pet->GetVictim()->GetName() : std::string("none"))
                    .UInt("pet_entry", pet->GetEntry()).Real("pet_ap", pet->GetTotalAttackPowerValue(BASE_ATTACK))
                    .Real("owner_rap", caster->GetTotalAttackPowerValue(RANGED_ATTACK))
                    .Real("owner_ap", caster->GetTotalAttackPowerValue(BASE_ATTACK)).Emit();
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_hun_kill_command::CheckPet);
        OnEffectHitTarget += SpellEffectFn(spell_hun_kill_command::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }

    uint32 _petSpellId;
};

// 19574 - Bestial Wrath
class spell_hun_bestial_wrath : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_HUNTER_BESTIAL_WRATH_PET_DAMAGE, SPELL_HUNTER_BLOODSHED_PET });
    }

    void HandleAfterCast() const
    {
        Unit* caster = GetCaster();
        Unit* pet = caster->GetGuardianPet();
        if (!pet || !pet->IsAlive())
            return;

        Unit* target = pet->GetVictim();
        if (!target)
            target = caster->GetVictim();
        if (!target)
            if (Player* player = caster->ToPlayer())
                target = ObjectAccessor::GetUnit(*player, player->GetTarget());
        if (!target || !caster->IsValidAttackTarget(target))
            return;

        bool const hasNaturesAlly = caster->HasAura(HunterCompanion::NaturesAllyTalent) ||
            (caster->ToPlayer() && caster->ToPlayer()->HasSpell(HunterCompanion::NaturesAllyTalent));
        TC_LOG_INFO("spells.cast", "Hunter companion: {} casts Bestial Wrath, Animal Companion {}, Nature's Ally {}, companions {}",
            caster->GetName(), caster->HasAura(HunterCompanion::AnimalCompanionTalent),
            hasNaturesAlly, HunterCompanion::All(caster).size());

        // Nature's Ally: an Animal Companion from the stable for the spell's duration.
        if (hasNaturesAlly)
            if (SpellInfo const* ally = sSpellMgr->GetSpellInfo(HunterCompanion::NaturesAlly, DIFFICULTY_NONE))
                if (Creature* companion = HunterCompanion::Summon(caster, pet, HunterCompanion::NaturesAlly, Milliseconds(ally->GetDuration())))
                    if (companion->IsAIEnabled())
                        companion->AI()->AttackStart(target);

        // Stampede!: Bestial Wrath grants Howl of the Pack Leader.
        if (caster->HasAura(HunterPackLeader::Stampede))
            caster->RemoveAurasDueToSpell(HunterPackLeader::Wait);

        // The pet's own Bestial Wrath strike on the hunter's target, and each companion's beside it; with Bloodshed
        // their bleeds.
        pet->CastSpell(target, SPELL_HUNTER_BESTIAL_WRATH_PET_DAMAGE, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringSpell = GetSpell()
        });
        for (Creature* companion : HunterCompanion::All(caster))
            companion->CastSpell(target, SPELL_HUNTER_BESTIAL_WRATH_PET_DAMAGE, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_FULL_MASK,
                .TriggeringSpell = GetSpell()
            });
        // Bloodshed: every pet tears into the target, the pet and each Animal Companion with its own bleed.
        if (caster->HasAura(SPELL_HUNTER_BLOODSHED_TALENT))
        {
            pet->CastSpell(target, SPELL_HUNTER_BLOODSHED_PET, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_FULL_MASK,
                .TriggeringSpell = GetSpell()
            });
            for (Creature* companion : HunterCompanion::All(caster))
                companion->CastSpell(target, SPELL_HUNTER_BLOODSHED_PET, CastSpellExtraArgsInit{
                    .TriggerFlags = TRIGGERED_FULL_MASK,
                    .TriggeringSpell = GetSpell()
                });
        }
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_hun_bestial_wrath::HandleAfterCast);
    }
};

// 217200 - Barbed Shot: the hunter regenerates 246152's Focus over its duration (the shot's own Focus effect is DUMMY)
class spell_hun_barbed_shot : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_HUNTER_BARBED_SHOT_FOCUS });
    }

    void HandleFocus(SpellEffIndex /*effIndex*/) const
    {
        Unit* caster = GetCaster();
        caster->CastSpell(caster, SPELL_HUNTER_BARBED_SHOT_FOCUS, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringSpell = GetSpell()
        });

        // Pack Tactics: the shot also grants 1282660's Focus at once.
        if (caster->HasAura(HunterBeastMastery::PackTactics))
            caster->CastSpell(caster, HunterBeastMastery::PackTacticsFocus, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_FULL_MASK,
                .TriggeringSpell = GetSpell()
            });

        // War Orders: applying Barbed Shot shortens Kill Command's recharge by effect 2 milliseconds.
        if (AuraEffect const* warOrders = caster->GetAuraEffect(HunterBeastMastery::WarOrders, EFFECT_2))
            HunterTierSet::ReduceCooldown(caster, HunterBeastMastery::KillCommand, Milliseconds(warOrders->GetAmountAsInt()));

        // Stomp: the pet stomps the ground around itself.
        if (caster->HasAura(SPELL_HUNTER_STOMP_TALENT))
        {
            if (Unit* pet = caster->GetGuardianPet())
                if (pet->IsAlive())
                    pet->CastSpell(pet, SPELL_HUNTER_STOMP_DAMAGE, CastSpellExtraArgsInit{
                        .TriggerFlags = TRIGGERED_FULL_MASK,
                        .TriggeringSpell = GetSpell()
                    });
            HunterCompanion::Command(caster, nullptr, SPELL_HUNTER_STOMP_DAMAGE, GetSpell());
        }

        // Beast Mastery 12.1 class set 2-piece (1296631): the pet stomps one more time at effect 0 percent.
        if (AuraEffect const* twoPiece = caster->GetAuraEffect(HunterTierSet::BeastMastery2pc, EFFECT_0))
            if (Unit* pet = caster->GetGuardianPet())
                if (pet->IsAlive())
                {
                    pet->CastSpell(pet, SPELL_HUNTER_STOMP_DAMAGE, CastSpellExtraArgsInit{
                        .TriggerFlags = TRIGGERED_FULL_MASK,
                        .TriggeringSpell = GetSpell(),
                        .CustomArg = HunterTierSet::StompEffectiveness{ twoPiece->GetAmountAsInt() }
                    });
                    for (Creature* companion : HunterCompanion::All(caster))
                        companion->CastSpell(companion, SPELL_HUNTER_STOMP_DAMAGE, CastSpellExtraArgsInit{
                            .TriggerFlags = TRIGGERED_FULL_MASK,
                            .TriggeringSpell = GetSpell(),
                            .CustomArg = HunterTierSet::StompEffectiveness{ twoPiece->GetAmountAsInt() }
                        });
                    TC_LOG_INFO("spells.cast", "TierSet: Beast Mastery 2pc {} Barbed Shot: pet extra Stomp at {}%", caster->GetName(), twoPiece->GetAmountAsInt());
                }
    }

    void Register() override
    {
        OnEffectHit += SpellEffectFn(spell_hun_barbed_shot::HandleFocus, EFFECT_1, SPELL_EFFECT_DUMMY);
    }
};

// 259495 - Wildfire Bomb: the missile's area trigger (265163, create properties 12863) has no server row; the bomb
// explodes where it lands: 265157 and the 269747 burn on every enemy within the bomb's radius (effect 1) of the target.
class spell_hun_wildfire_bomb : public SpellScript
{
    static constexpr Milliseconds LUNAR_STORM_FIRST = 600ms;
    static constexpr Milliseconds LUNAR_STORM_STEP = 130ms;

    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ SPELL_HUNTER_WILDFIRE_BOMB_DAMAGE, SPELL_HUNTER_WILDFIRE_BOMB_DOT })
            && ValidateSpellEffect({ { spellInfo->Id, EFFECT_1 } });
    }

    void HandleExplosion(SpellEffIndex effIndex)
    {
        PreventHitDefaultEffect(effIndex);
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        if (!target)
            return;

        float const radius = float(GetEffectInfo(EFFECT_1).CalcValue(caster));
        std::list<Unit*> targets;
        Trinity::AnyUnfriendlyUnitInObjectRangeCheck check(target, caster, radius);
        Trinity::UnitListSearcher searcher(target, targets, check);
        Cell::VisitAllObjects(target, searcher, radius);
        if (std::find(targets.begin(), targets.end(), target) == targets.end())
            targets.push_back(target);

        int32 hit = 0;
        for (Unit* victim : targets)
        {
            if (!caster->IsValidAttackTarget(victim))
                continue;
            ++hit;
            for (uint32 spellId : { uint32(SPELL_HUNTER_WILDFIRE_BOMB_DAMAGE), uint32(SPELL_HUNTER_WILDFIRE_BOMB_DOT) })
                caster->CastSpell(victim, spellId, CastSpellExtraArgsInit{
                    .TriggerFlags = TRIGGERED_FULL_MASK,
                    .TriggeringSpell = GetSpell()
                });
        }

        if (AuraEffect const* most = caster->GetAuraEffect(HunterSurvival::BoomstickReload, EFFECT_1))
            HunterSurvival::TalentReducesCooldown(caster, HunterSurvival::BoomstickReload, EFFECT_0, HunterSurvival::Boomstick, std::min(hit, most->GetAmountAsInt()));

        // The bomb consumes the Sentinel's Mark of its target, and the missiles of Lunar Storm fall there one after another.
        if (!target->HasAura(HunterSurvival::SentinelsMark, caster->GetGUID()))
            return;
        target->RemoveAurasDueToSpell(HunterSurvival::SentinelsMark, caster->GetGUID());
        AuraEffect const* storm = caster->GetAuraEffect(HunterSurvival::LunarStormTalent, EFFECT_0);
        if (!storm)
            return;
        for (int32 i = 0; i < storm->GetAmountAsInt(); ++i)
            caster->m_Events.AddEventAtOffset([caster, at = target->GetPosition()]
            {
                caster->CastSpell(at, HunterSurvival::LunarStormDamage, CastSpellExtraArgsInit{
                    .TriggerFlags = TRIGGERED_FULL_MASK
                });
            }, LUNAR_STORM_FIRST + i * LUNAR_STORM_STEP);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_hun_wildfire_bomb::HandleExplosion, EFFECT_0, SPELL_EFFECT_TRIGGER_MISSILE);
    }
};

// 118455 - Beast Cleave (on the pet): its melee swing, basic attack and Bestial Wrath strike cleave.
class spell_hun_beast_cleave_pet : public AuraScript
{
    static bool CheckProc(AuraScript const&, ProcEventInfo const& eventInfo)
    {
        DamageInfo const* damage = eventInfo.GetDamageInfo();
        if (!damage || !damage->GetDamage() || !eventInfo.GetActionTarget())
            return false;
        SpellInfo const* spell = eventInfo.GetSpellInfo();
        if (!spell)
            return true;
        switch (spell->Id)
        {
            case 16827:  // Claw
            case 17253:  // Bite
            case 49966:  // Smack
            case SPELL_HUNTER_BESTIAL_WRATH_PET_DAMAGE:
                return true;
            default:
                return false;
        }
    }

    static void HandleProc(AuraScript const&, AuraEffect const* /*aurEff*/, ProcEventInfo const& eventInfo)
    {
        HunterBeastCleave::Cleave(eventInfo.GetActor(), eventInfo.GetActionTarget(), eventInfo.GetDamageInfo()->GetDamage(),
            HunterBeastCleave::Damage, HunterBeastCleave::Talent);
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_hun_beast_cleave_pet::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_hun_beast_cleave_pet::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 118459 - Beast Cleave, 389448 - Kill Cleave, 1299409 - Cobra Cleave: the share of the hit goes to the enemies around
// the hit target, not to the target itself.
class spell_hun_cleave_others : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets) const
    {
        Unit const* hitTarget = GetExplTargetUnit();
        targets.remove_if([hitTarget](WorldObject const* target) { return target == hitTarget; });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_hun_cleave_others::FilterTargets, EFFECT_0, TARGET_UNIT_DEST_AREA_ENEMY);
    }
};

// 1264359 - Wild Thrash: the pet and each companion beside it (Animal Companion, Nature's Ally) thrash every enemy
// around them (1264355)
class spell_hun_wild_thrash : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_HUNTER_WILD_THRASH_DAMAGE });
    }

    SpellCastResult CheckPet() const
    {
        Unit* pet = GetCaster()->GetGuardianPet();
        if (!pet || !pet->IsAlive())
            return SPELL_FAILED_NO_PET;
        return SPELL_CAST_OK;
    }

    void HandleDummy(SpellEffIndex /*effIndex*/) const
    {
        Unit* pet = GetCaster()->GetGuardianPet();
        if (!pet || !pet->IsAlive())
            return;

        pet->CastSpell(pet, SPELL_HUNTER_WILD_THRASH_DAMAGE, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringSpell = GetSpell()
        });

        for (Creature* companion : HunterCompanion::All(GetCaster()))
            companion->CastSpell(companion, SPELL_HUNTER_WILD_THRASH_DAMAGE, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_FULL_MASK,
                .TriggeringSpell = GetSpell()
            });

        HunterBeastCleave::Grant(GetCaster(), pet);
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_hun_wild_thrash::CheckPet);
        OnEffectHitTarget += SpellEffectFn(spell_hun_wild_thrash::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 1264355 - Wild Thrash (pet damage)
// Damage is increased by 1264359 EFFECT_0's percent when it hits at least 1264359 EFFECT_1's number of enemies.
class spell_hun_wild_thrash_damage : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_HUNTER_WILD_THRASH, EFFECT_1 } });
    }

    void CalculateDamage(SpellEffectInfo const& spellEffectInfo, Unit const* /*victim*/, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
    {
        SpellInfo const* wildThrash = sSpellMgr->AssertSpellInfo(SPELL_HUNTER_WILD_THRASH, GetCastDifficulty());
        if (GetUnitTargetCountForEffect(spellEffectInfo.EffectIndex) < wildThrash->GetEffect(EFFECT_1).CalcValue())
            return;

        AddPct(pctMod, wildThrash->GetEffect(EFFECT_0).CalcValue());
    }

    void Register() override
    {
        CalcDamage += SpellCalcDamageFn(spell_hun_wild_thrash_damage::CalculateDamage);
    }
};

// 1264949 - Moonlight Chakram
// The chakram deals 1266081 EFFECT_0's chain-target count of times ($x), shared out over the targets it bounces
// to; the cast ends the 1264946 window that replaced Trueshot / Takedown with it.
class spell_hun_moonlight_chakram : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_HUNTER_MOONLIGHT_CHAKRAM_DAMAGE, SPELL_HUNTER_MOONLIGHT_CHAKRAM_OVERRIDE });
    }

    // The missile reaches each bounce target at its own time, so the target count is taken at selection: the
    // bounce targets the chain search found, plus the primary target it was added beside.
    void CountTargets(std::list<WorldObject*>& targets)
    {
        _targetCount = uint32(targets.size()) + 1;
    }

    void HandleHit(SpellEffIndex /*effIndex*/)
    {
        Unit* target = GetHitUnit();
        if (!target)
            return;

        uint32 const total = std::max<uint32>(1, GetEffectInfo().ChainTargets);
        uint32 const targets = std::max<uint32>(1, _targetCount);
        uint32 const hits = total / targets + (_hitIndex < total % targets ? 1 : 0);
        ++_hitIndex;

        for (uint32 i = 0; i < hits; ++i)
            GetCaster()->CastSpell(target, SPELL_HUNTER_MOONLIGHT_CHAKRAM_DAMAGE, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_FULL_MASK,
                .TriggeringSpell = GetSpell()
            });
    }

    void ConsumeOverride() const
    {
        GetCaster()->RemoveAurasDueToSpell(SPELL_HUNTER_MOONLIGHT_CHAKRAM_OVERRIDE);
        HunterSurvival::TalentReducesCooldown(GetCaster(), HunterSurvival::StalkAndStrike, EFFECT_0, HunterSurvival::WildfireBomb);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_hun_moonlight_chakram::CountTargets, EFFECT_0, TARGET_UNIT_TARGET_ENEMY);
        OnEffectHitTarget += SpellEffectFn(spell_hun_moonlight_chakram::HandleHit, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
        AfterCast += SpellCastFn(spell_hun_moonlight_chakram::ConsumeOverride);
    }

    uint32 _targetCount = 1;
    uint32 _hitIndex = 0;
};

// 201754 - Stomp
// Beast Mastery 12.1 class set: a Stomp the 2-piece (1296631) adds deals its effect 0 percent; with the 4-piece
// (1296632) every enemy a Stomp hits adds a stack of Cobra Fang (1299389) to the hunter.
class spell_hun_stomp_tier_set : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ HunterTierSet::BeastMastery4pc, HunterTierSet::CobraFang });
    }

    void CalcEffectiveness(SpellEffectInfo const& /*effectInfo*/, Unit* /*victim*/, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
    {
        if (HunterTierSet::StompEffectiveness const* effectiveness = std::any_cast<HunterTierSet::StompEffectiveness>(&GetSpell()->m_customArg))
            pctMod *= effectiveness->Pct / 100.0f;
    }

    void HandleHit(SpellEffIndex /*effIndex*/) const
    {
        Unit* owner = GetCaster()->GetOwner();
        if (!owner || !owner->HasAura(HunterTierSet::BeastMastery4pc))
            return;

        owner->CastSpell(owner, HunterTierSet::CobraFang, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringSpell = GetSpell()
        });
        Aura const* fang = owner->GetAura(HunterTierSet::CobraFang);
        TC_LOG_INFO("spells.cast", "TierSet: Beast Mastery 4pc {} Stomp hit '{}': Cobra Fang {} stacks", owner->GetName(), GetHitUnit()->GetName(),
            fang ? uint32(fang->GetStackAmount()) : 0);
    }

    void Register() override
    {
        CalcDamage += SpellCalcDamageFn(spell_hun_stomp_tier_set::CalcEffectiveness);
        OnEffectHitTarget += SpellEffectFn(spell_hun_stomp_tier_set::HandleHit, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 193455 - Cobra Shot
// Beast Mastery 12.1 class set 4-piece: Cobra Fang (1299389) is consumed by the next Cobra Shot. With Beast Cleave up the
// shot deals effect 0 percent per stack of its damage to the enemies around its target (1299409); otherwise its
// damage to the target rises by effect 1 percent per stack.
class spell_hun_cobra_shot_tier_set : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { HunterTierSet::CobraFang, EFFECT_1 } }) && ValidateSpellInfo({ HunterTierSet::CobraCleave });
    }

    void HandleBeforeCast()
    {
        Unit* caster = GetCaster();
        if (Aura const* fang = caster->GetAura(HunterTierSet::CobraFang))
        {
            _stacks = fang->GetStackAmount();
            _cleave = caster->HasAura(HunterTierSet::BeastCleaveBuff);
        }
    }

    void CalcBonus(SpellEffectInfo const& /*effectInfo*/, Unit* victim, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
    {
        if (!_stacks || _cleave || victim != GetExplTargetUnit())
            return;
        SpellInfo const* fang = sSpellMgr->AssertSpellInfo(HunterTierSet::CobraFang, GetCastDifficulty());
        AddPct(pctMod, fang->GetEffect(EFFECT_1).CalcValue(GetCaster()) * _stacks);
    }

    void HandleAfterHit() const
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        if (!_stacks || !target || target != GetExplTargetUnit())
            return;

        int32 cleaveDamage = 0;
        if (_cleave)
        {
            SpellInfo const* fang = sSpellMgr->AssertSpellInfo(HunterTierSet::CobraFang, GetCastDifficulty());
            cleaveDamage = CalculatePct(GetHitDamage(), fang->GetEffect(EFFECT_0).CalcValue(caster) * _stacks);
            if (cleaveDamage > 0)
                caster->CastSpell(target, HunterTierSet::CobraCleave, CastSpellExtraArgs(TRIGGERED_FULL_MASK)
                    .SetTriggeringSpell(GetSpell()).AddSpellMod(SPELLVALUE_BASE_POINT0, cleaveDamage));
        }
        caster->RemoveAurasDueToSpell(HunterTierSet::CobraFang);
        TC_LOG_INFO("spells.cast", "TierSet: Beast Mastery 4pc {} Cobra Shot consumed Cobra Fang {} stacks: {} (hit {}, cleave {})",
            caster->GetName(), _stacks, _cleave ? "cleave" : "target bonus", GetHitDamage(), cleaveDamage);
    }

    void Register() override
    {
        BeforeCast += SpellCastFn(spell_hun_cobra_shot_tier_set::HandleBeforeCast);
        CalcDamage += SpellCalcDamageFn(spell_hun_cobra_shot_tier_set::CalcBonus);
        AfterHit += SpellHitFn(spell_hun_cobra_shot_tier_set::HandleAfterHit);
    }

    uint32 _stacks = 0;
    bool _cleave = false;
};

// 1261193 - Boomstick
// Survival 12.1 class set 4-piece (1296635): each blast extends Mongoose Fury by effect 0 milliseconds.
class spell_hun_boomstick_tier_set : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { HunterTierSet::Survival4pc, EFFECT_0 } });
    }

    void HandlePeriodic(AuraEffect const* /*aurEff*/) const
    {
        Unit* caster = GetCaster();
        if (!caster)
            return;
        AuraEffect const* fourPiece = caster->GetAuraEffect(HunterTierSet::Survival4pc, EFFECT_0);
        Aura* fury = caster->GetAura(HunterTierSet::MongooseFury);
        if (!fourPiece || !fury)
            return;

        int32 const extension = fourPiece->GetAmountAsInt();
        int32 const before = fury->GetDuration();
        fury->SetDuration(before + extension);
        if (fury->GetDuration() > fury->GetMaxDuration())
            fury->SetMaxDuration(fury->GetDuration());
        TC_LOG_INFO("spells.cast", "TierSet: Survival 4pc {} Boomstick blast: Mongoose Fury {} ms -> {} ms", caster->GetName(), before, fury->GetDuration());
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_hun_boomstick_tier_set::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL);
    }
};

void AddSC_hunter_spell_scripts()
{
    RegisterSpellScript(spell_hun_a_murder_of_crows);
    RegisterSpellScript(spell_hun_aspect_cheetah);
    RegisterSpellScript(spell_hun_aspect_of_the_fox);
    RegisterSpellScript(spell_hun_aspect_of_the_turtle);
    RegisterSpellScript(spell_hun_binding_shot);
    RegisterAreaTriggerAI(at_hun_binding_shot);
    RegisterSpellScript(spell_hun_black_arrow);
    RegisterSpellScript(spell_hun_bleak_arrows);
    RegisterSpellScript(spell_hun_bleak_powder);
    RegisterSpellScript(spell_hun_bleak_powder_areatrigger_summon);
    RegisterAreaTriggerAI(at_hun_bleak_powder);
    RegisterSpellScript(spell_hun_bulletstorm);
    RegisterSpellScript(spell_hun_bullseye);
    RegisterSpellScript(spell_hun_cobra_sting);
    RegisterSpellScript(spell_hun_concussive_shot);
    RegisterSpellScript(spell_hun_disruptive_rounds);
    RegisterSpellScript(spell_hun_emergency_salve);
    RegisterSpellScript(spell_hun_exhilaration);
    RegisterSpellScript(spell_hun_explosive_shot);
    RegisterSpellScript(spell_hun_flare);
    RegisterAreaTriggerAI(at_hun_flare);
    RegisterSpellScript(spell_hun_focused_aim);
    RegisterAreaTriggerAI(areatrigger_hun_high_explosive_trap);
    RegisterSpellScript(spell_hun_hunting_party);
    RegisterSpellScript(spell_hun_intimidation);
    RegisterAreaTriggerAI(areatrigger_hun_implosive_trap);
    RegisterSpellScript(spell_hun_kindling_flare);
    RegisterSpellScriptWithArgs(spell_hun_kill_command, "spell_hun_kill_command", SPELL_HUNTER_KILL_COMMAND_DAMAGE);
    RegisterSpellScriptWithArgs(spell_hun_kill_command, "spell_hun_kill_command_survival", SPELL_HUNTER_KILL_COMMAND_SURVIVAL_DAMAGE);
    RegisterSpellScriptWithArgs(spell_hun_kill_command, "spell_hun_bloodshed", SPELL_HUNTER_BLOODSHED_PET);
    RegisterSpellScript(spell_hun_barbed_shot);
    RegisterSpellScript(spell_hun_cobra_shot);
    RegisterSpellScript(spell_hun_kill_command_damage);
    RegisterSpellScript(spell_hun_stomp_tier_set);
    RegisterSpellScript(spell_hun_cobra_shot_tier_set);
    RegisterSpellScript(spell_hun_boomstick_tier_set);
    RegisterSpellScript(spell_hun_boomstick_mongoose_rounds);
    RegisterSpellScript(spell_hun_kill_command_tip_of_the_spear);
    RegisterSpellScript(spell_hun_tip_of_the_spear);
    RegisterSpellScript(spell_hun_raptor_strike_mongoose_fury);
    RegisterSpellScript(spell_hun_barbed_scales);
    RegisterSpellScript(spell_hun_bestial_wrath_scent_of_blood);
    RegisterSpellScript(spell_hun_bestial_wrath);
    RegisterSpellScript(spell_hun_beast_cleave_pet);
    RegisterSpellScript(spell_hun_cleave_others);
    RegisterSpellScript(spell_hun_wildfire_bomb);
    RegisterSpellScript(spell_hun_latent_poison_damage);
    RegisterSpellScript(spell_hun_latent_poison_trigger);
    RegisterSpellScript(spell_hun_latent_poison_injectors_damage);
    RegisterSpellScript(spell_hun_latent_poison_injectors_trigger);
    RegisterSpellScript(spell_hun_lock_and_load);
    RegisterSpellScript(spell_hun_manhunter);
    RegisterSpellScript(spell_hun_master_marksman);
    RegisterSpellScript(spell_hun_masters_call);
    RegisterSpellScript(spell_hun_moonlight_chakram);
    RegisterSpellScript(spell_hun_misdirection);
    RegisterSpellScript(spell_hun_misdirection_proc);
    RegisterSpellScript(spell_hun_no_hard_feelings);
    RegisterSpellScript(spell_hun_no_scope);
    RegisterSpellScript(spell_hun_penetrating_shots);
    RegisterSpellScript(spell_hun_pet_heart_of_the_phoenix);
    RegisterSpellScript(spell_hun_posthaste);
    RegisterSpellScript(spell_hun_precise_shots);
    RegisterSpellScript(spell_hun_quick_draw);
    RegisterSpellScript(spell_hun_quick_draw_speed);
    RegisterSpellScript(spell_hun_rapid_fire);
    RegisterSpellScript(spell_hun_rapid_fire_damage);
    RegisterSpellScript(spell_hun_rejuvenating_wind);
    RegisterSpellScript(spell_hun_roar_of_sacrifice);
    RegisterSpellScript(spell_hun_scatter_shot);
    RegisterSpellScript(spell_hun_scouts_instincts);
    RegisterSpellScript(spell_hun_scrappy);
    RegisterSpellScript(spell_hun_shrapnel_shot);
    RegisterSpellScript(spell_hun_steady_shot);
    RegisterSpellScript(spell_hun_streamline);
    RegisterSpellScript(spell_hun_surging_shots);
    RegisterSpellScript(spell_hun_take_aim);
    RegisterSpellScript(spell_hun_tame_beast);
    RegisterAreaTriggerAI(areatrigger_hun_tar_trap);
    RegisterAreaTriggerAI(areatrigger_hun_tar_trap_activate);
    RegisterSpellScript(spell_hun_tensile_bowstring);
    RegisterSpellScript(spell_hun_trailblazer);
    RegisterSpellScript(spell_hun_t9_4p_bonus);
    RegisterSpellScript(spell_hun_t29_2p_marksmanship_bonus);
    RegisterSpellScript(spell_hun_wild_thrash);
    RegisterSpellScript(spell_hun_wild_thrash_damage);
    RegisterSpellScript(spell_hun_wilderness_medicine);
    RegisterSpellScript(spell_hun_windrunner_quiver);
}
