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
 * Scripts for spells with SPELLFAMILY_WARRIOR and SPELLFAMILY_GENERIC spells used by warrior players.
 * Ordered alphabetically using scriptname.
 * Scriptnames of files in this file should be prefixed with "spell_warr_".
 */

#include "ScriptMgr.h"
#include "CellImpl.h"
#include "GameTime.h"
#include "GridNotifiers.h"
#include "Group.h"
#include "Map.h"
#include "MoveSpline.h"
#include "ObjectAccessor.h"
#include "PathGenerator.h"
#include "Player.h"
#include "Spell.h"
#include "SpellMgr.h"
#include "SpellAuraEffects.h"
#include "SpellHistory.h"
#include "SpellScript.h"

enum WarriorSpells
{
    SPELL_WARRIOR_ALWAYS_ANGRY                      = 280270,
    SPELL_WARRIOR_AVATAR                            = 107574,
    SPELL_WARRIOR_BLADESTORM                        = 227847,
    SPELL_WARRIOR_BLADESTORM_PERIODIC_WHIRLWIND     = 50622,
    SPELL_WARRIOR_BLOODSURGE_ENERGIZE               = 384362,
    SPELL_WARRIOR_BLOODTHIRST_HEAL                  = 117313,
    SPELL_WARRIOR_BOUNDING_STRIDE                   = 202164,
    SPELL_WARRIOR_BOUNDING_STRIDE_AURA              = 202163,
    SPELL_WARRIOR_BRUTAL_FINISH_BUFF                = 446918,
    SPELL_WARRIOR_BRUTAL_FINISH_TALENT              = 446085,
    SPELL_WARRIOR_CHARGE_DROP_FIRE_PERIODIC         = 126661,
    SPELL_WARRIOR_CHARGE_EFFECT                     = 198337,
    SPELL_WARRIOR_CHARGE_ROOT_EFFECT                = 105771,
    SPELL_WARRIOR_COLD_STEEL_HOT_BLOOD_TALENT       = 383959,
    SPELL_WARRIOR_COLOSSUS_SMASH                    = 167105,
    SPELL_WARRIOR_COLOSSUS_SMASH_AURA               = 208086,
    SPELL_WARRIOR_HEROIC_MIGHT                      = 1292058,
    SPELL_WARRIOR_CRASHING_THUNDER                  = 436707,
    SPELL_WARRIOR_CRITICAL_THINKING_ENERGIZE        = 392776,
    SPELL_WARRIOR_DEFT_EXPERIENCE                   = 383295,
    SPELL_WARRIOR_ENRAGE                            = 184362,
    SPELL_WARRIOR_EXECUTE                           = 20647,
    SPELL_WARRIOR_FRENZIED_ENRAGE                   = 383848,
    SPELL_WARRIOR_FRESH_MEAT_DEBUFF                 = 316044,
    SPELL_WARRIOR_FRESH_MEAT_TALENT                 = 215568,
    SPELL_WARRIOR_FROTHING_BERSERKER_ENERGIZE       = 392793,
    SPELL_WARRIOR_FUELED_BY_VIOLENCE_HEAL           = 383104,
    SPELL_WARRIOR_GLYPH_OF_THE_BLAZING_TRAIL        = 123779,
    SPELL_WARRIOR_GUSHING_WOUND                     = 385042,
    SPELL_WARRIOR_IGNORE_PAIN                       = 190456,
    SPELL_WARRIOR_IMPENDING_VICTORY                 = 202168,
    SPELL_WARRIOR_IMPENDING_VICTORY_HEAL            = 202166,
    SPELL_WARRIOR_IMPROVED_EXECUTE_ARMS             = 316405,
    SPELL_WARRIOR_IMPROVED_RAGING_BLOW              = 383854,
    SPELL_WARRIOR_IMPROVED_WHIRLWIND                = 12950,
    SPELL_WARRIOR_INTERVENE_AURA                    = 147833,
    SPELL_WARRIOR_INTERVENE_CHARGE                  = 316531,
    SPELL_WARRIOR_INTIMIDATING_SHOUT_MENACE_AOE     = 316595,
    SPELL_WARRIOR_INVIGORATING_FURY                 = 385174,
    SPELL_WARRIOR_INVIGORATING_FURY_TALENT          = 383468,
    SPELL_WARRIOR_IN_FOR_THE_KILL                   = 248621,
    SPELL_WARRIOR_IN_FOR_THE_KILL_HASTE             = 248622,
    SPELL_WARRIOR_KILL_OR_BE_KILLED_COOLDOWN        = 1265598,
    SPELL_WARRIOR_KILL_OR_BE_KILLED_FULFILLED       = 1265645,
    SPELL_WARRIOR_KILL_OR_BE_KILLED_INSTAKILL       = 1265646,
    SPELL_WARRIOR_KILL_OR_BE_KILLED_PROC            = 1265600,
    SPELL_WARRIOR_KILL_OR_BE_KILLED_TARGET          = 1265641,
    SPELL_WARRIOR_MEAT_CLEAVER_TALENT               = 280392,
    SPELL_WARRIOR_MORTAL_WOUNDS                     = 115804,
    SPELL_WARRIOR_OVERPOWER                         = 7384,
    SPELL_WARRIOR_OVERPOWERING_FINISH               = 400205,
    SPELL_WARRIOR_POWERFUL_ENRAGE                   = 440277,
    SPELL_WARRIOR_PROTECTION_WARRIOR                = 137048,
    SPELL_WARRIOR_RAMPAGING_RUIN                    = 1265357,
    SPELL_WARRIOR_RALLYING_CRY                      = 97463,
    SPELL_WARRIOR_RAVAGER                           = 228920,
    SPELL_WARRIOR_RECKLESSNESS                      = 1719,
    SPELL_WARRIOR_REND                              = 772,
    SPELL_WARRIOR_REND_AURA                         = 388539,
    SPELL_WARRIOR_RUMBLING_EARTH                    = 275339,
    SPELL_WARRIOR_SECOND_WIND_HEALTH                = 458245,
    SPELL_WARRIOR_SECOND_WIND_REGEN                 = 202147,
    SPELL_WARRIOR_SHIELD_BLOCK_AURA                 = 132404,
    SPELL_WARRIOR_SHIELD_CHARGE_EFFECT              = 385953,
    SPELL_WARRIOR_SHIELD_SLAM                       = 23922,
    SPELL_WARRIOR_SHIELD_SLAM_MARKER                = 224324,
    SPELL_WARRIOR_DEVASTATOR                        = 236279,
    SPELL_WARRIOR_SEEING_RED                        = 386486,
    SPELL_WARRIOR_VIOLENT_OUTBURST                  = 386478,
    SPELL_WARRIOR_SHIELD_WALL                       = 871,
    SPELL_WARRIOR_SHOCKWAVE_STUN                    = 132168,
    SPELL_WARRIOR_SLAUGHTERING_STRIKES              = 388004,
    SPELL_WARRIOR_SLAUGHTERING_STRIKES_BUFF         = 393931,
    SPELL_WARRIOR_STANCE_MASTERY                    = 1280961,
    SPELL_WARRIOR_STOICISM                          = 70845,
    SPELL_WARRIOR_STORM_BOLTS                       = 436162,
    SPELL_WARRIOR_STORM_BOLT_STUN                   = 132169,
    SPELL_WARRIOR_SUDDEN_DEATH                      = 29725,
    SPELL_WARRIOR_SUDDEN_DEATH_BUFF                 = 52437,
    SPELL_WARRIOR_TACTICAL_EDGE                     = 1261051,
    SPELL_WARRIOR_DEEP_WOUNDS_BLEED                 = 262115,
    SPELL_WARRIOR_DREADNAUGHT                       = 262150,
    SPELL_WARRIOR_DREADNAUGHT_DAMAGE                = 315961,
    SPELL_WARRIOR_SURGE_OF_ADRENALINE_TALENT        = 1265359,
    SPELL_WARRIOR_SURGE_OF_ADRENALINE_PROC          = 1265560,
    SPELL_WARRIOR_SWEEPING_STRIKES_EXTRA_ATTACK_1   = 12723,
    SPELL_WARRIOR_SWEEPING_STRIKES_EXTRA_ATTACK_2   = 26654,
    SPELL_WARRIOR_TACTICIAN_ACTION_BUTTON_GLOW      = 199854,
    SPELL_WARRIOR_OPPORTUNIST_TALENT                = 444774,
    SPELL_WARRIOR_OPPORTUNIST_BUFF                  = 456120,
    SPELL_WARRIOR_SHOW_NO_MERCY                     = 444771,
    SPELL_WARRIOR_BATTLEFIELD_COMMANDER             = 424742,
    SPELL_WARRIOR_CULLING_CYCLONE                   = 444778,
    SPELL_WARRIOR_SWEEPING_STRIKES_ARMS             = 260708,
    SPELL_WARRIOR_BROAD_STROKES                     = 1261049,
    SPELL_WARRIOR_DEATH_DRIVE                       = 444770,
    SPELL_WARRIOR_DEATH_DRIVE_HEAL                  = 445630,
    SPELL_WARRIOR_COLLATERAL_DAMAGE                 = 334779,
    SPELL_WARRIOR_COLLATERAL_DAMAGE_BUFF            = 334783,
    SPELL_WARRIOR_RELENTLESS_PURSUIT                = 444776,
    SPELL_WARRIOR_RELENTLESS_PURSUIT_SPEED          = 446044,
    SPELL_WARRIOR_EVEN_YOU_HAVE_LIMITS              = 458386,
    SPELL_WARRIOR_TAUNT                             = 355,
    SPELL_WARRIOR_THUNDER_BLAST                     = 435615,
    SPELL_WARRIOR_THUNDER_CLAP_SLOW                 = 435203,
    SPELL_WARRIOR_TRAUMA_EFFECT                     = 215537,
    SPELL_WARRIOR_VICIOUS_CONTEMPT                  = 383885,
    SPELL_WARRIOR_VICTORIOUS                        = 32216,
    SPELL_WARRIOR_VICTORY_RUSH_HEAL                 = 118779,
    SPELL_WARRIOR_WARBREAKER                        = 262161,
    SPELL_WARRIOR_WARRIORS_WRATH                    = 21887,
    SPELL_WARRIOR_WHIRLWIND_CLEAVE_AURA             = 85739,
    SPELL_WARRIOR_WHIRLWIND_ENERGIZE                = 280715,
    SPELL_WARRIOR_WRATH_AND_FURY                    = 392936,
};

enum WarriorMisc
{
    SPELL_VISUAL_BLAZING_CHARGE = 26423
};

enum WarriorSpellLabels
{
    SPELL_LABEL_THUNDER_BLAST   = 3159
};

static void ApplyWhirlwindCleaveAura(Player* caster, Difficulty difficulty, Spell const* triggeringSpell)
{
    SpellInfo const* whirlwindCleaveAuraInfo = sSpellMgr->AssertSpellInfo(SPELL_WARRIOR_WHIRLWIND_CLEAVE_AURA, difficulty);
    int32 stackAmount = static_cast<int32>(whirlwindCleaveAuraInfo->StackAmount);
    caster->ApplySpellMod(whirlwindCleaveAuraInfo, SpellModOp::MaxAuraStacks, stackAmount);

    caster->CastSpell(nullptr, SPELL_WARRIOR_WHIRLWIND_CLEAVE_AURA, CastSpellExtraArgsInit{
        .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
        .TriggeringSpell = triggeringSpell,
        .SpellValueOverrides = { { SPELLVALUE_AURA_STACK, stackAmount } }
    });
}

// 152278 - Anger Management
class spell_warr_anger_management_proc : public AuraScript
{
    static bool ValidateProc(AuraEffect const* aurEff, ProcEventInfo const& eventInfo, ChrSpecialization spec)
    {
        if (aurEff->GetAmountAsInt() == 0)
            return false;

        Player const* player = eventInfo.GetActor()->ToPlayer();
        if (!player)
            return false;

        Spell const* procSpell = eventInfo.GetProcSpell();
        if (!procSpell)
            return false;

        if (procSpell->GetPowerTypeCostAmount(POWER_RAGE) <= 0)
            return false;

        return player->GetPrimarySpecialization() == spec;
    }

    static bool CheckArmsProc(AuraScript const&, AuraEffect const* aurEff, ProcEventInfo const& eventInfo)
    {
        if (!ValidateProc(aurEff, eventInfo, ChrSpecialization::WarriorArms))
            return false;

        // exclude non-attacks such as Ignore Pain
        if (!eventInfo.GetSpellInfo()->IsAffected(SPELLFAMILY_WARRIOR, { 0x100, 0x0, 0x0, 0x0 }))
            return false;

        return true;
    }

    static bool CheckFuryProc(AuraScript const&, AuraEffect const* aurEff, ProcEventInfo const& eventInfo)
    {
        return ValidateProc(aurEff, eventInfo, ChrSpecialization::WarriorFury);
    }

    static bool CheckProtectionProc(AuraScript const&, AuraEffect const* aurEff, ProcEventInfo const& eventInfo)
    {
        return ValidateProc(aurEff, eventInfo, ChrSpecialization::WarriorProtection);
    }

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo(
        {
            SPELL_WARRIOR_COLOSSUS_SMASH,
            SPELL_WARRIOR_BLADESTORM,
            SPELL_WARRIOR_RAVAGER,
            SPELL_WARRIOR_WARBREAKER,
            SPELL_WARRIOR_RECKLESSNESS,
            SPELL_WARRIOR_AVATAR,
            SPELL_WARRIOR_SHIELD_WALL
        });
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo const& eventInfo, std::span<int32 const> spellIds) const
    {
        int32 rageCost = *eventInfo.GetProcSpell()->GetPowerTypeCostAmount(POWER_RAGE) / 10; // db values are 10x the actual rage cost
        SpellEffectValue multiplier  = static_cast<float>(rageCost) / aurEff->GetAmount();
        Milliseconds cooldownMod = -duration_cast<Milliseconds>(multiplier * CooldownReduction);

        for (int32 spellId : spellIds)
            GetTarget()->GetSpellHistory()->ModifyCooldown(spellId, cooldownMod);

        TC_LOG_DEBUG("spells.warrior", "Anger Management 152278: {} spell {} spent {} rage, cooldowns {} ms", GetTarget()->GetName(),
            eventInfo.GetSpellInfo()->Id, rageCost, cooldownMod.count());
    }

    void OnProcArms(AuraEffect const* aurEff, ProcEventInfo const& eventInfo) const
    {
        HandleProc(aurEff, eventInfo, ArmsSpellIds);
    }

    void OnProcFury(AuraEffect const* aurEff, ProcEventInfo const& eventInfo) const
    {
        HandleProc(aurEff, eventInfo, FurySpellIds);
    }

    void OnProcProtection(AuraEffect const* aurEff, ProcEventInfo const& eventInfo) const
    {
        HandleProc(aurEff, eventInfo, ProtectionSpellIds);
    }

    void Register() override
    {
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_warr_anger_management_proc::CheckArmsProc, EFFECT_0, SPELL_AURA_DUMMY);
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_warr_anger_management_proc::CheckProtectionProc, EFFECT_1, SPELL_AURA_DUMMY);
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_warr_anger_management_proc::CheckFuryProc, EFFECT_2, SPELL_AURA_DUMMY);

        OnEffectProc += AuraEffectProcFn(spell_warr_anger_management_proc::OnProcArms, EFFECT_0, SPELL_AURA_DUMMY);
        OnEffectProc += AuraEffectProcFn(spell_warr_anger_management_proc::OnProcProtection, EFFECT_1, SPELL_AURA_DUMMY);
        OnEffectProc += AuraEffectProcFn(spell_warr_anger_management_proc::OnProcFury, EFFECT_2, SPELL_AURA_DUMMY);
    }

    static constexpr FloatMilliseconds CooldownReduction = 1s;
    // "reduces the remaining cooldown on Avatar and $?c1[Colossus Smash]?c2[Recklessness][Shield Wall]": Warbreaker replaces Colossus Smash.
    static constexpr std::array<int32, 3> ArmsSpellIds = { SPELL_WARRIOR_AVATAR, SPELL_WARRIOR_COLOSSUS_SMASH, SPELL_WARRIOR_WARBREAKER };
    static constexpr std::array<int32, 2> FurySpellIds = { SPELL_WARRIOR_AVATAR, SPELL_WARRIOR_RECKLESSNESS };
    static constexpr std::array<int32, 2> ProtectionSpellIds = { SPELL_WARRIOR_AVATAR, SPELL_WARRIOR_SHIELD_WALL };
};

// 392536 - Ashen Juggernaut
class spell_warr_ashen_juggernaut : public AuraScript
{
    static bool CheckProc(AuraScript const&, ProcEventInfo const& eventInfo)
    {
        // should only proc on primary target
        return eventInfo.GetActionTarget() == eventInfo.GetProcSpell()->m_targets.GetUnitTarget();
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_warr_ashen_juggernaut::CheckProc);
    }
};

// 384361 - Bloodsurge
class spell_warr_bloodsurge : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARRIOR_BLOODSURGE_ENERGIZE });
    }

    void HandlePeriodic(AuraEffect const* aurEff) const
    {
        Unit* caster = GetTarget();
        float rends = 0.0f;
        auto work = [&rends, warrior = caster->GetGUID()](Unit const* target)
        {
            if (target->HasAuraEffect(SPELL_WARRIOR_REND_AURA, EFFECT_0, warrior))
                rends += 1.0f;
        };
        Trinity::UnitWorker worker(caster, work);
        Cell::VisitAllObjects(caster, worker, 50.0f);

        SpellEffectValue chance = std::sqrt(rends) * aurEff->GetAmount();
        if (!roll_chance(chance))
            return;

        caster->CastSpell(caster, SPELL_WARRIOR_BLOODSURGE_ENERGIZE, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringAura = aurEff
        });
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_warr_bloodsurge::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 23881 - Bloodthirst
// 335096 - Bloodbath
class spell_warr_bloodthirst : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARRIOR_BLOODTHIRST_HEAL });
    }

    void CastHeal(SpellEffIndex /*effIndex*/) const
    {
        if (GetHitUnit() != GetExplTargetUnit())
            return;

        GetCaster()->CastSpell(GetCaster(), SPELL_WARRIOR_BLOODTHIRST_HEAL, CastSpellExtraArgsInit
        {
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell()
        });
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_warr_bloodthirst::CastHeal, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 23881 - Bloodthirst
// 335096 - Bloodbath
class spell_warr_bloodthirst_enrage : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ SPELL_WARRIOR_FRESH_MEAT_TALENT, SPELL_WARRIOR_FRESH_MEAT_DEBUFF })
            && ValidateSpellEffect({{ spellInfo->Id, EFFECT_2 }});
    }

    enum class EnrageResult
    {
        No,
        Yes,
        FreshMeat
    };

    EnrageResult CheckEnrageProc() const
    {
        Unit const* caster = GetCaster();
        Unit const* hitUnit = GetHitUnit();

        if (hitUnit != GetExplTargetUnit())
            return EnrageResult::No;

        if (caster->HasAura(SPELL_WARRIOR_FRESH_MEAT_TALENT))
            if (!hitUnit->HasAura(SPELL_WARRIOR_FRESH_MEAT_DEBUFF, caster->GetGUID()))
                return EnrageResult::FreshMeat;

        if (roll_chance(GetEffectInfo(EFFECT_2).CalcValue(caster)))
            return EnrageResult::Yes;

        return EnrageResult::No;
    }

    void Enrage(SpellEffIndex /*effIndex*/) const
    {
        EnrageResult procResult = CheckEnrageProc();
        if (procResult == EnrageResult::No)
            return;

        Unit* caster = GetCaster();

        caster->CastSpell(nullptr, SPELL_WARRIOR_ENRAGE, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell()
        });

        // Fresh Meat talent handling
        if (procResult == EnrageResult::FreshMeat)
            caster->CastSpell(GetHitUnit(), SPELL_WARRIOR_FRESH_MEAT_DEBUFF, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR
            });
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_warr_bloodthirst_enrage::Enrage, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 446085 - Brutal Finish (attached to 446035 - Bladestorm)
class spell_warr_brutal_finish : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARRIOR_BRUTAL_FINISH_TALENT, SPELL_WARRIOR_BRUTAL_FINISH_BUFF });
    }

    bool Load() override
    {
        return GetUnitOwner()->HasAura(SPELL_WARRIOR_BRUTAL_FINISH_TALENT);
    }

    void HandleEffectRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/) const
    {
        Unit* caster = GetTarget();
        caster->CastSpell(caster, SPELL_WARRIOR_BRUTAL_FINISH_BUFF, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR
        });
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_warr_brutal_finish::HandleEffectRemove, EFFECT_2, SPELL_AURA_DISABLE_CASTING_EXCEPT_ABILITIES, AURA_EFFECT_HANDLE_REAL);
    }
};

// 384036 - Brutal Vitality
class spell_warr_brutal_vitality : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARRIOR_IGNORE_PAIN });
    }

    void HandleProc(AuraEffect* aurEff, ProcEventInfo& eventInfo)
    {
        _damageAmount += CalculatePct(eventInfo.GetDamageInfo()->GetDamage(), aurEff->GetAmount());
    }

    void HandleDummyTick(AuraEffect const* /*aurEff*/)
    {
        if (_damageAmount == 0)
            return;

        if (AuraEffect* ignorePainAura = GetTarget()->GetAuraEffect(SPELL_WARRIOR_IGNORE_PAIN, EFFECT_0))
            ignorePainAura->ChangeAmount(ignorePainAura->GetAmount() + _damageAmount);

        _damageAmount = 0;
    }

    void Register() override
    {
        AfterEffectProc += AuraEffectProcFn(spell_warr_brutal_vitality::HandleProc, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_warr_brutal_vitality::HandleDummyTick, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }

private:
    uint32 _damageAmount = 0;
};

// 18499 - Berserker Rage
// Fearless 1271925: "Berserker Rage removes all movement speed-impairing effects."
class spell_warr_berserker_rage_fearless : public SpellScript
{
    static constexpr uint32 SPELL_WARRIOR_FEARLESS = 1271925;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARRIOR_FEARLESS });
    }

    void HandleCast() const
    {
        if (GetCaster()->HasAura(SPELL_WARRIOR_FEARLESS))
            GetCaster()->RemoveMovementImpairingAuras(false);
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_warr_berserker_rage_fearless::HandleCast);
    }
};

// 100 - Charge
class spell_warr_charge : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARRIOR_CHARGE_EFFECT, SPELL_WARRIOR_RELENTLESS_PURSUIT, SPELL_WARRIOR_RELENTLESS_PURSUIT_SPEED,
            SPELL_WARRIOR_EVEN_YOU_HAVE_LIMITS });
    }

    void HandleDummy(SpellEffIndex /*effIndex*/) const
    {
        GetCaster()->CastSpell(GetHitUnit(), SPELL_WARRIOR_CHARGE_EFFECT, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell()
        });
    }

    // Relentless Pursuit 444776 (Slayer): "Charge increases your movement speed by $446044s1% for $446044d. Charge removes all
    // movement impairing effects, this effect cannot occur more than once every $458386d." Even You Have Limits 458386 marks the
    // cooldown of the removal.
    void HandleRelentlessPursuit() const
    {
        Unit* warrior = GetCaster();
        if (!warrior->HasAura(SPELL_WARRIOR_RELENTLESS_PURSUIT))
            return;
        CastSpellExtraArgs const args = CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK, .TriggeringSpell = GetSpell() };
        warrior->CastSpell(warrior, SPELL_WARRIOR_RELENTLESS_PURSUIT_SPEED, args);
        if (!warrior->HasAura(SPELL_WARRIOR_EVEN_YOU_HAVE_LIMITS))
        {
            warrior->RemoveMovementImpairingAuras(true);
            warrior->CastSpell(warrior, SPELL_WARRIOR_EVEN_YOU_HAVE_LIMITS, args);
        }
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_warr_charge::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
        // Before the charge itself, which a root would refuse.
        OnCast += SpellCastFn(spell_warr_charge::HandleRelentlessPursuit);
    }
};

// 126661 - Warrior Charge Drop Fire Periodic
class spell_warr_charge_drop_fire_periodic : public AuraScript
{
    void DropFireVisual(AuraEffect const* aurEff)
    {
        PreventDefaultAction();

        Unit* target = GetTarget();
        if (target->IsSplineEnabled())
        {
            Movement::Location from = target->movespline->ComputePosition();
            Movement::Location to = target->movespline->ComputePosition(aurEff->GetPeriod());

            int32 fireCount = std::lround((to - from).length());

            for (int32 i = 0; i < fireCount; ++i)
            {
                int32 timeOffset = i * aurEff->GetPeriod() / fireCount;
                Movement::Location loc = target->movespline->ComputePosition(timeOffset);
                target->SendPlaySpellVisual(Position(loc.x, loc.y, loc.z), SPELL_VISUAL_BLAZING_CHARGE, 0, 0, 1.f, true);
            }
        }
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_warr_charge_drop_fire_periodic::DropFireVisual, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 198337 - Charge Effect
class spell_warr_charge_effect : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo
        ({
            SPELL_WARRIOR_CHARGE_ROOT_EFFECT,
            SPELL_WARRIOR_CHARGE_DROP_FIRE_PERIODIC
        });
    }

    void HandleCharge(SpellEffIndex /*effIndex*/) const
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();

        CastSpellExtraArgs const args = CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK & ~TRIGGERED_CAST_DIRECTLY,
            .TriggeringSpell = GetSpell()
        };

        if (caster->HasAura(SPELL_WARRIOR_GLYPH_OF_THE_BLAZING_TRAIL))
            caster->CastSpell(target, SPELL_WARRIOR_CHARGE_DROP_FIRE_PERIODIC, args);

        caster->CastSpell(target, SPELL_WARRIOR_CHARGE_ROOT_EFFECT, args);
    }

    void Register() override
    {
        OnEffectLaunchTarget += SpellEffectFn(spell_warr_charge_effect::HandleCharge, EFFECT_0, SPELL_EFFECT_CHARGE);
    }
};

// 23881 - Bloodthirst
// 335096 - Bloodbath
class spell_warr_cold_steel_hot_blood_bloodthirst : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARRIOR_GUSHING_WOUND, SPELL_WARRIOR_COLD_STEEL_HOT_BLOOD_TALENT });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_WARRIOR_COLD_STEEL_HOT_BLOOD_TALENT);
    }

    void CastGushingWound(SpellEffIndex /*effIndex*/) const
    {
        if (!IsHitCrit())
            return;

        GetCaster()->CastSpell(GetHitUnit(), SPELL_WARRIOR_GUSHING_WOUND, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR
            });
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_warr_cold_steel_hot_blood_bloodthirst::CastGushingWound, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

static void AddSweepingStrikesStacks(Unit* warrior, int32 stacks, Spell const* triggeringSpell);

// 167105 - Colossus Smash
// 262161 - Warbreaker
class spell_warr_colossus_smash : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARRIOR_COLOSSUS_SMASH_AURA, SPELL_WARRIOR_IN_FOR_THE_KILL, SPELL_WARRIOR_IN_FOR_THE_KILL_HASTE, SPELL_WARRIOR_HEROIC_MIGHT })
            && ValidateSpellEffect({ { SPELL_WARRIOR_IN_FOR_THE_KILL, EFFECT_2 } });
    }

    void HandleHit()
    {
        Unit* target = GetHitUnit();
        Unit* caster = GetCaster();

        // Heroic Might 1292058 raises the debuff's damage bonus by its own spell modifier (3 percent a stack on the debuff's label); the
        // cast spends it afterwards (HandleAfterCast).
        caster->CastSpell(target, SPELL_WARRIOR_COLOSSUS_SMASH_AURA, TRIGGERED_FULL_MASK);

        if (caster->HasAura(SPELL_WARRIOR_IN_FOR_THE_KILL))
        {
            if (SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(SPELL_WARRIOR_IN_FOR_THE_KILL, DIFFICULTY_NONE))
            {
                if (target->HealthBelowPct(spellInfo->GetEffect(EFFECT_2).CalcValue(caster)))
                    _bonusHaste = true;
            }
        }
    }

    void HandleAfterCast()
    {
        Unit* caster = GetCaster();
        if (Aura const* heroicMight = caster->GetAura(SPELL_WARRIOR_HEROIC_MIGHT))
            TC_LOG_DEBUG("spells.warrior", "Heroic Might: {} Colossus Smash {} spends {} stacks", caster->GetName(), GetSpellInfo()->Id,
                int32(heroicMight->GetStackAmount()));
        caster->RemoveAurasDueToSpell(SPELL_WARRIOR_HEROIC_MIGHT);

        // Broad Strokes 1261049: "Colossus Smash grants $s1 stacks of Sweeping Strikes."
        if (AuraEffect const* broadStrokes = caster->GetAuraEffect(SPELL_WARRIOR_BROAD_STROKES, EFFECT_0))
            AddSweepingStrikesStacks(caster, broadStrokes->GetAmountAsInt(), GetSpell());

        // Tactical Edge 1261051: "Colossus Smash immediately grants $s1 use of Sudden Death."
        if (AuraEffect const* tacticalEdge = caster->GetAuraEffect(SPELL_WARRIOR_TACTICAL_EDGE, EFFECT_0))
            for (int32 i = 0; i < tacticalEdge->GetAmountAsInt(); ++i)
                caster->CastSpell(caster, SPELL_WARRIOR_SUDDEN_DEATH_BUFF, CastSpellExtraArgs(TRIGGERED_FULL_MASK).SetTriggeringSpell(GetSpell()));

        // In For The Kill 248621: the haste belongs to the talent.
        SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(SPELL_WARRIOR_IN_FOR_THE_KILL, DIFFICULTY_NONE);
        if (!spellInfo || !caster->HasAura(SPELL_WARRIOR_IN_FOR_THE_KILL))
            return;

        CastSpellExtraArgs args(TRIGGERED_FULL_MASK);
        args.AddSpellBP0(spellInfo->GetEffect(EFFECT_0).CalcValue(caster));
        if (_bonusHaste)
            args.AddSpellBP0(spellInfo->GetEffect(EFFECT_1).CalcValue(caster));
        caster->CastSpell(caster, SPELL_WARRIOR_IN_FOR_THE_KILL_HASTE, args);
    }

    void Register() override
    {
        OnHit += SpellHitFn(spell_warr_colossus_smash::HandleHit);
        AfterCast += SpellCastFn(spell_warr_colossus_smash::HandleAfterCast);
    }

private:
    bool _bonusHaste = false;
};

// 389306 - Critical Thinking
class spell_warr_critical_thinking : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARRIOR_CRITICAL_THINKING_ENERGIZE });
    }

    void HandleProc(AuraEffect* aurEff, ProcEventInfo& eventInfo)
    {
        if (Optional<int32> rageCost = eventInfo.GetProcSpell()->GetPowerTypeCostAmount(POWER_RAGE))
            GetTarget()->CastSpell(nullptr, SPELL_WARRIOR_CRITICAL_THINKING_ENERGIZE, CastSpellExtraArgs(TRIGGERED_FULL_MASK)
                .AddSpellBP0(CalculatePct(*rageCost, aurEff->GetAmount())));
    }

    void Register() override
    {
        AfterEffectProc += AuraEffectProcFn(spell_warr_critical_thinking::HandleProc, EFFECT_1, SPELL_AURA_DUMMY);
    }
};

// 383295 - Deft Experience (attached to 23881 - Bloodthirst)
// 383295 - Deft Experience (attached to 335096 - Bloodbath)
class spell_warr_deft_experience : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_WARRIOR_DEFT_EXPERIENCE, EFFECT_1 } });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_WARRIOR_DEFT_EXPERIENCE);
    }

    void HandleDeftExperience(SpellEffIndex /*effIndex*/) const
    {
        if (GetHitUnit() != GetExplTargetUnit())
            return;

        Unit const* caster = GetCaster();
        if (Aura* enrageAura = caster->GetAura(SPELL_WARRIOR_ENRAGE))
            if (AuraEffect const* aurEff = caster->GetAuraEffect(SPELL_WARRIOR_DEFT_EXPERIENCE, EFFECT_1))
                enrageAura->SetDuration(enrageAura->GetDuration() + (aurEff->GetAmountAsInt() * (IsHitCrit() ? 2 : 1)));
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_warr_deft_experience::HandleDeftExperience, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 386208 - Defensive Stance
class spell_warr_defensive_stance : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ SPELL_WARRIOR_PROTECTION_WARRIOR, SPELL_WARRIOR_STANCE_MASTERY })
            && ValidateSpellEffect({ { spellInfo->Id, EFFECT_5 } });
    }

    static void CalculateAbsorbAmount(AuraScript const&, AuraEffect const* /*aurEff*/, SpellEffectValue& amount, bool& /*canBeRecalculated*/)
    {
        // the absorb only carries Stance Mastery; it is never used up
        amount = -1;
    }

    static void CalculateDamageDoneAmount(AuraScript const& script, AuraEffect const* /*aurEff*/, SpellEffectValue& amount, bool& /*canBeRecalculated*/)
    {
        // the damage dealt reduction does not apply to the Protection specialization
        if (script.GetUnitOwner()->HasAura(SPELL_WARRIOR_PROTECTION_WARRIOR))
            amount = 0;
    }

    void Absorb(AuraEffect* /*aurEff*/, DamageInfo& dmgInfo, uint32& absorbAmount)
    {
        absorbAmount = 0;

        Unit* target = GetTarget();
        if (!target->HasAura(SPELL_WARRIOR_STANCE_MASTERY))
            return;

        AuraEffect const* thresholdEffect = GetEffect(EFFECT_4);
        AuraEffect const* reductionEffect = GetEffect(EFFECT_5);
        if (!thresholdEffect || !reductionEffect)
            return;

        if (dmgInfo.GetDamage() >= uint32(target->CountPctFromMaxHealth(thresholdEffect->GetAmount())))
            absorbAmount = CalculatePct(dmgInfo.GetDamage(), reductionEffect->GetAmount());
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_warr_defensive_stance::CalculateAbsorbAmount, EFFECT_3, SPELL_AURA_SCHOOL_ABSORB);
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_warr_defensive_stance::CalculateDamageDoneAmount, EFFECT_1, SPELL_AURA_MOD_DAMAGE_PERCENT_DONE);
        OnEffectAbsorb += AuraEffectAbsorbFn(spell_warr_defensive_stance::Absorb, EFFECT_3);
    }
};

// 386164 - Battle Stance (critical strike damage of abilities), 386196 - Berserker Stance (auto attack speed): the stance's last
// effect is Stance Mastery 1280961's and has no amount without it.
template <SpellEffIndex Effect, AuraType Type>
class spell_warr_stance_mastery_effect : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ SPELL_WARRIOR_STANCE_MASTERY }) && ValidateSpellEffect({ { spellInfo->Id, Effect } });
    }

    static void CalculateAmount(AuraScript const& script, AuraEffect const* /*aurEff*/, SpellEffectValue& amount, bool& /*canBeRecalculated*/)
    {
        if (!script.GetUnitOwner()->HasAura(SPELL_WARRIOR_STANCE_MASTERY))
            amount = 0;
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_warr_stance_mastery_effect::CalculateAmount, Effect, Type);
    }
};

// 1280961 - Stance Mastery: learned or unlearned, the stance that is up takes its new amounts.
class spell_warr_stance_mastery : public AuraScript
{
    static constexpr uint32 BATTLE_STANCE = 386164;
    static constexpr uint32 BERSERKER_STANCE = 386196;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { BATTLE_STANCE, EFFECT_3 }, { BERSERKER_STANCE, EFFECT_5 } });
    }

    void Recalculate(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/) const
    {
        for (auto const& [stance, index] : { std::pair{ BATTLE_STANCE, EFFECT_3 }, std::pair{ BERSERKER_STANCE, EFFECT_5 } })
            if (AuraEffect* effect = GetTarget()->GetAuraEffect(stance, index))
                effect->RecalculateAmount();
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_warr_stance_mastery::Recalculate, EFFECT_0, SPELL_AURA_ANY, AURA_EFFECT_HANDLE_REAL);
        AfterEffectRemove += AuraEffectRemoveFn(spell_warr_stance_mastery::Recalculate, EFFECT_0, SPELL_AURA_ANY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 236279 - Devastator
class spell_warr_devastator : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_1 } }) && ValidateSpellInfo({ SPELL_WARRIOR_SHIELD_SLAM, SPELL_WARRIOR_SHIELD_SLAM_MARKER });
    }

    void OnProc(AuraEffect const* /*aurEff*/, ProcEventInfo const& /*eventInfo*/) const
    {
        if (GetTarget()->GetSpellHistory()->HasCooldown(SPELL_WARRIOR_SHIELD_SLAM))
        {
            if (roll_chance(GetEffectInfo(EFFECT_1).CalcValue()))
            {
                GetTarget()->GetSpellHistory()->ResetCooldown(SPELL_WARRIOR_SHIELD_SLAM, true);
                GetTarget()->CastSpell(GetTarget(), SPELL_WARRIOR_SHIELD_SLAM_MARKER, TRIGGERED_IGNORE_CAST_IN_PROGRESS);
            }
        }
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_warr_devastator::OnProc, EFFECT_0, SPELL_AURA_PROC_TRIGGER_SPELL);
    }
};

// 184361 - Enrage
class spell_warr_enrage_proc : public AuraScript
{
    static bool CheckRampageProc(AuraScript const&, AuraEffect const* /*aurEff*/, ProcEventInfo const& eventInfo)
    {
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        if (!spellInfo || !spellInfo->IsAffected(SPELLFAMILY_WARRIOR, { 0x0, 0x0, 0x0, 0x8000000 }))  // Rampage
            return false;

        return true;
    }

    void HandleProc(ProcEventInfo const& eventInfo)
    {
        PreventDefaultAction();

        Unit* auraTarget = GetTarget();

        auraTarget->CastSpell(nullptr, SPELL_WARRIOR_ENRAGE, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = eventInfo.GetProcSpell()
        });
    }

    void Register() override
    {
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_warr_enrage_proc::CheckRampageProc, EFFECT_0, SPELL_AURA_DUMMY);
        OnProc += AuraProcFn(spell_warr_enrage_proc::HandleProc);
    }
};

// 163201 - Execute (Arms, Protection)
// 281000 - Massacre
// 330334 - Condemn (Venthyr) (Arms)
// 317349 - Condemn (Venthyr) (Protection)
class spell_warr_execute : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({
            { SPELL_WARRIOR_SUDDEN_DEATH, EFFECT_0 },
            { spellInfo->Id, EFFECT_0 }
        }) && ValidateSpellInfo({
            SPELL_WARRIOR_SUDDEN_DEATH_BUFF,
            spellInfo->GetEffect(EFFECT_0).TriggerSpell
        });
    }

    Optional<int32> GetSuddenDeathRageCost() const
    {
        if (Aura* suddenDeathAura = GetCaster()->GetAura(SPELL_WARRIOR_SUDDEN_DEATH_BUFF))
            if (GetSpell()->m_appliedMods.contains(suddenDeathAura))
                if (AuraEffect const* suddenDeathTalentAura = GetCaster()->GetAuraEffect(SPELL_WARRIOR_SUDDEN_DEATH, EFFECT_0))
                    return suddenDeathTalentAura->GetAmountAsInt() * 10;

        return {};
    }

    std::pair<int32, int32> GetRageCost() const
    {
        for (SpellPowerEntry const* powerCost : GetSpellInfo()->PowerCosts)
            if (powerCost->PowerType == POWER_RAGE)
                return { powerCost->ManaCost, powerCost->OptionalCost };

        return { 0, 0 };
    }

    void HandleExecuteCast(SpellEffIndex spellEffIndex)
    {
        PreventHitDefaultEffect(spellEffIndex);

        // Can't use SpellInfo::CalcPowerCost here since Sudden Death modifies the costs so it's free.
        auto [baseCost, optionalCost] = GetRageCost();
        int32 rageSpent = GetSpell()->GetPowerTypeCostAmount(POWER_RAGE).value_or(0);

        GetCaster()->CastSpell(GetHitUnit(), GetEffectInfo(spellEffIndex).TriggerSpell, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell(),
            .CustomArg = TriggerArgs{
                .BaseRageCost = baseCost,
                .OptionalRageCost = optionalCost,
                .DamageRageSpent = GetSuddenDeathRageCost().value_or(rageSpent),
                .RefundRage = CalculatePct(rageSpent, GetEffectInfo(EFFECT_1).CalcValueAsInt()),
                .SuddenDeath = GetSuddenDeathRageCost().has_value()
            }
        });
    }

    void Register() override
    {
        OnEffectLaunchTarget += SpellEffectFn(spell_warr_execute::HandleExecuteCast, EFFECT_0, SPELL_EFFECT_TRIGGER_SPELL);
    }

public:
    struct TriggerArgs
    {
        int32 BaseRageCost;
        int32 OptionalRageCost;
        int32 DamageRageSpent;
        int32 RefundRage;
        bool SuddenDeath = false;
    };
};

// 260798 - Execute (Arms, Protection)
// 317483 - Condemn (Venthyr) (Arms, Protection)
class spell_warr_execute_damage : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARRIOR_DEATH_DRIVE_HEAL });
    }

    void CalculateExecuteDamage(SpellEffectInfo const& /*spellEffectInfo*/, Unit const* /*victim*/, int32 const& /*damageOrHealing*/, int32 const& /*flatMod*/, float& pctMod) const
    {
        spell_warr_execute::TriggerArgs const* triggerArgs = std::any_cast<spell_warr_execute::TriggerArgs>(&GetSpell()->m_customArg);
        if (!triggerArgs)
            return;

        if (triggerArgs->OptionalRageCost <= 0)
            return;

        pctMod *= (static_cast<float>(triggerArgs->DamageRageSpent - triggerArgs->BaseRageCost) / static_cast<float>(triggerArgs->OptionalRageCost) + 1.0f);
    }

    // Death Drive 444770 (Slayer): "You heal for $s1% of damage dealt by Sudden Death."
    void HandleDeathDrive() const
    {
        spell_warr_execute::TriggerArgs const* triggerArgs = std::any_cast<spell_warr_execute::TriggerArgs>(&GetSpell()->m_customArg);
        Unit* warrior = GetCaster();
        if (!triggerArgs || !triggerArgs->SuddenDeath || !GetHitDamage())
            return;
        AuraEffect const* deathDrive = warrior->GetAuraEffect(SPELL_WARRIOR_DEATH_DRIVE, EFFECT_0);
        if (!deathDrive)
            return;
        warrior->CastSpell(warrior, SPELL_WARRIOR_DEATH_DRIVE_HEAL, CastSpellExtraArgs(TRIGGERED_FULL_MASK)
            .AddSpellBP0(CalculatePct(GetHitDamage(), deathDrive->GetAmount())));
    }

    void Register() override
    {
        CalcDamage += SpellCalcDamageFn(spell_warr_execute_damage::CalculateExecuteDamage);
        AfterHit += SpellHitFn(spell_warr_execute_damage::HandleDeathDrive);
    }
};

// 260798 - Execute -> 316405 (Improved Execute (Arms))
class spell_warr_execute_refund_rage : public SpellScript
{
    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_WARRIOR_IMPROVED_EXECUTE_ARMS);
    }

    void DetermineKillStatus(DamageInfo const& damageInfo, uint32& /*resistAmount*/, int32& /*absorbAmount*/) const
    {
        // one refund a use: a second enemy struck through Sweeping Strikes gives none
        if (damageInfo.GetVictim() != GetExplTargetUnit())
            return;

        bool killed = damageInfo.GetDamage() >= damageInfo.GetVictim()->GetHealth();
        if (killed)
            return;

        spell_warr_execute::TriggerArgs const* triggerArgs = std::any_cast<spell_warr_execute::TriggerArgs>(&GetSpell()->m_customArg);
        if (!triggerArgs)
            return;

        GetCaster()->ModifyPower(POWER_RAGE, triggerArgs->RefundRage, false);
    }

    void Register() override
    {
        // abuse OnCalculateResistAbsorb to determine if this spell will kill target or not (its still not perfect - happens before absorbs are applied)
        OnCalculateResistAbsorb += SpellOnResistAbsorbCalculateFn(spell_warr_execute_refund_rage::DetermineKillStatus);
    }
};

// 383848 - Frenzied Enrage (attached to 184362 - Enrage)
class spell_warr_frenzied_enrage : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ SPELL_WARRIOR_FRENZIED_ENRAGE })
            && ValidateSpellEffect({ { spellInfo->Id, EFFECT_1 } })
            && spellInfo->GetEffect(EFFECT_0).IsAura(SPELL_AURA_MOD_MELEE_RANGED_CASTING_HASTE)
            && spellInfo->GetEffect(EFFECT_1).IsAura(SPELL_AURA_MOD_INCREASE_SPEED);
    }

    bool Load() override
    {
        return !GetCaster()->HasAura(SPELL_WARRIOR_FRENZIED_ENRAGE);
    }

    static void HandleFrenziedEnrage(SpellScript const&, WorldObject*& target)
    {
        target = nullptr;
    }

    void Register() override
    {
        OnObjectTargetSelect += SpellObjectTargetSelectFn(spell_warr_frenzied_enrage::HandleFrenziedEnrage, EFFECT_0, TARGET_UNIT_CASTER);
        OnObjectTargetSelect += SpellObjectTargetSelectFn(spell_warr_frenzied_enrage::HandleFrenziedEnrage, EFFECT_1, TARGET_UNIT_CASTER);
    }
};

// 392792 - Frothing Berserker
class spell_warr_frothing_berserker : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARRIOR_FROTHING_BERSERKER_ENERGIZE });
    }

    static bool CheckProc(AuraScript const&, ProcEventInfo const& eventInfo)
    {
        Spell const* procSpell = eventInfo.GetProcSpell();
        return procSpell && procSpell->GetPowerTypeCostAmount(POWER_RAGE) > 0;
    }

    template <ChrSpecialization Spec>
    static bool CheckSpecialization(AuraScript const&, AuraEffect const* /*aurEff*/, ProcEventInfo const& eventInfo)
    {
        return eventInfo.GetActor()->IsPlayer() && eventInfo.GetActor()->ToPlayer()->GetPrimarySpecialization() == Spec;
    }

    static void HandleProc(AuraScript const&, AuraEffect const* aurEff, ProcEventInfo const& eventInfo)
    {
        Unit* target = eventInfo.GetActor();
        Spell const* procSpell = eventInfo.GetProcSpell();
        int32 spentRage = *procSpell->GetPowerTypeCostAmount(POWER_RAGE);
        target->CastSpell(target, SPELL_WARRIOR_FROTHING_BERSERKER_ENERGIZE, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = procSpell,
            .TriggeringAura = aurEff,
            .SpellValueOverrides = { { SPELLVALUE_BASE_POINT0, static_cast<SpellEffectValue>(CalculatePct(spentRage, aurEff->GetAmount())) } }
        });
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_warr_frothing_berserker::CheckProc);
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_warr_frothing_berserker::CheckSpecialization<ChrSpecialization::WarriorArms>, EFFECT_0, SPELL_AURA_DUMMY);
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_warr_frothing_berserker::CheckSpecialization<ChrSpecialization::WarriorFury>, EFFECT_1, SPELL_AURA_DUMMY);
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_warr_frothing_berserker::CheckSpecialization<ChrSpecialization::WarriorProtection>, EFFECT_2, SPELL_AURA_DUMMY);
        OnEffectProc += AuraEffectProcFn(spell_warr_frothing_berserker::HandleProc, EFFECT_ALL, SPELL_AURA_DUMMY);
    }
};

// 438590 - Keep Your Feet on the Ground
class spell_warr_keep_your_feet_on_the_ground : public AuraScript
{
    static bool CheckProc(AuraScript const&, AuraEffect const* /*aurEff*/, ProcEventInfo const& eventInfo)
    {
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        return spellInfo->HasLabel(SPELL_LABEL_THUNDER_BLAST);
    }

    void Register() override
    {
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_warr_keep_your_feet_on_the_ground::CheckProc, EFFECT_0, SPELL_AURA_PROC_TRIGGER_SPELL);
    }
};

// 400205 - Overpowering Finish (attached to 7384 - Overpower)
class spell_warr_overpowering_finish : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_WARRIOR_OVERPOWERING_FINISH, EFFECT_1 } });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_WARRIOR_OVERPOWERING_FINISH);
    }

    void CalculateDamage(SpellEffectInfo const& /*effectInfo*/, Unit const* victim, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
    {
        Aura const* talent = GetCaster()->GetAura(SPELL_WARRIOR_OVERPOWERING_FINISH);
        if (!talent)
            return;

        AuraEffect const* healthPct = talent->GetEffect(EFFECT_1);
        if (!healthPct || !victim->HealthBelowPct(healthPct->GetAmount()))
            return;

        if (AuraEffect const* dmgIncrease = talent->GetEffect(EFFECT_0))
            AddPct(pctMod, dmgIncrease->GetAmount());
    }

    void Register() override
    {
        CalcDamage += SpellCalcDamageFn(spell_warr_overpowering_finish::CalculateDamage);
    }
};

// 382551 - Pain and Gain (heal)
class spell_warr_pain_and_gain_heal : public SpellScript
{
    static void CalculateHeal(SpellScript const&, SpellEffectInfo const& /*effInfo*/, Unit const* /*victim*/, int32& /*healing*/, int32& /*flatMod*/, float& pctMod)
    {
        pctMod *= 0.1f;
    }

    void Register() override
    {
        CalcHealing += SpellCalcDamageFn(spell_warr_pain_and_gain_heal::CalculateHeal);
    }
};

// 440277 - Powerful Enrage (attached to 184362 - Enrage)
// Enrage's mastery (effect 4) and Leech (effect 5) apply only with the Powerful Enrage talent.
class spell_warr_powerful_enrage : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ SPELL_WARRIOR_POWERFUL_ENRAGE })
            && ValidateSpellEffect({ { spellInfo->Id, EFFECT_5 } })
            && spellInfo->GetEffect(EFFECT_4).IsAura(SPELL_AURA_MASTERY)
            && spellInfo->GetEffect(EFFECT_5).IsAura(SPELL_AURA_MOD_LEECH);
    }

    bool Load() override
    {
        return !GetCaster()->HasAura(SPELL_WARRIOR_POWERFUL_ENRAGE);
    }

    static void HandlePowerfulEnrage(SpellScript const&, WorldObject*& target)
    {
        target = nullptr;
    }

    void Register() override
    {
        OnObjectTargetSelect += SpellObjectTargetSelectFn(spell_warr_powerful_enrage::HandlePowerfulEnrage, EFFECT_4, TARGET_UNIT_CASTER);
        OnObjectTargetSelect += SpellObjectTargetSelectFn(spell_warr_powerful_enrage::HandlePowerfulEnrage, EFFECT_5, TARGET_UNIT_CASTER);
    }
};

// 444779 - Slayer's Malice: effect 0 (Overpower and Execute) is the Arms value and effect 1 (Raging Blow and Execute) the
// Fury value; both masks name Execute, so each specialization keeps only its own effect.
class spell_warr_slayers_malice : public AuraScript
{
    template <bool ArmsEffect>
    static void CalcAmount(AuraScript const& script, AuraEffect const* /*aurEff*/, SpellEffectValue& amount, bool& /*canBeRecalculated*/)
    {
        Player const* player = script.GetUnitOwner()->ToPlayer();
        bool const arms = player && player->GetPrimarySpecialization() == ChrSpecialization::WarriorArms;
        if (arms != ArmsEffect)
            amount = 0;
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_warr_slayers_malice::CalcAmount<true>, EFFECT_0, SPELL_AURA_ADD_PCT_MODIFIER);
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_warr_slayers_malice::CalcAmount<false>, EFFECT_1, SPELL_AURA_ADD_PCT_MODIFIER);
    }
};

// 383082 - Barbaric Training: "$?c1[... $s1% ... $s2%]?c2[... $s5% ... $s6%][... $s7% ... $s8%]": all name Whirlwind, so each
// specialization keeps only its own effects.
class spell_warr_barbaric_training : public AuraScript
{
    bool Load() override
    {
        return GetUnitOwner()->IsPlayer();
    }

    void CalcAmount(AuraEffect const* aurEff, SpellEffectValue& amount, bool& /*canBeRecalculated*/) const
    {
        ChrSpecialization const spec = GetUnitOwner()->ToPlayer()->GetPrimarySpecialization();
        ChrSpecialization const effectSpec = aurEff->GetEffIndex() <= EFFECT_1 ? ChrSpecialization::WarriorArms
            : aurEff->GetEffIndex() <= EFFECT_5 ? ChrSpecialization::WarriorFury : ChrSpecialization::WarriorProtection;
        if (spec != effectSpec)
            amount = 0;
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_warr_barbaric_training::CalcAmount, EFFECT_ALL, SPELL_AURA_ANY);
    }
};

// 383852 - Spite: effects 0 (Bloodthirst and Raging Blow damage) and 1 (their critical strike damage) carry tenths of a
// percent; the tooltip shows ${$s1/10}.1% and SimulationCraft reads base_value() / 10.
class spell_warr_spite : public AuraScript
{
    static void CalcAmount(AuraScript const&, AuraEffect const* /*aurEff*/, SpellEffectValue& amount, bool& /*canBeRecalculated*/)
    {
        amount /= 10.0;
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_warr_spite::CalcAmount, EFFECT_0, SPELL_AURA_ADD_PCT_MODIFIER);
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_warr_spite::CalcAmount, EFFECT_1, SPELL_AURA_ADD_PCT_MODIFIER);
    }
};

// 1271926 - Field Dressing: healing received is raised by effect 0's percent and self-healing by effect 1's additional percent. The
// warrior's own heals ignore the general aura of effect 0, so effect 1 holds both percents for them.
class spell_warr_field_dressing : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_1 } });
    }

    void CalcAmount(AuraEffect const* /*aurEff*/, SpellEffectValue& amount, bool& /*canBeRecalculated*/) const
    {
        amount += GetEffectInfo(EFFECT_0).CalcValue(GetCaster());
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_warr_field_dressing::CalcAmount, EFFECT_1, SPELL_AURA_MOD_HEALING_RECEIVED);
    }
};

// 383103  - Fueled by Violence
class spell_warr_fueled_by_violence : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARRIOR_FUELED_BY_VIOLENCE_HEAL });
    }

    void HandleProc(ProcEventInfo& eventInfo)
    {
        PreventDefaultAction();

        _nextHealAmount += CalculatePct(eventInfo.GetDamageInfo()->GetDamage(), GetEffectInfo(EFFECT_0).CalcValue(GetTarget()));
    }

    void HandlePeriodic(AuraEffect const* /*aurEff*/)
    {
        if (_nextHealAmount == 0)
            return;

        // the damage of a second that ends at full health heals nothing and is not kept
        Unit* target = GetTarget();
        if (target->IsFullHealth())
        {
            _nextHealAmount = 0;
            return;
        }

        CastSpellExtraArgs args(TRIGGERED_FULL_MASK);
        args.AddSpellBP0(_nextHealAmount);

        target->CastSpell(target, SPELL_WARRIOR_FUELED_BY_VIOLENCE_HEAL, args);
        _nextHealAmount = 0;
    }

    void Register() override
    {
        OnProc += AuraProcFn(spell_warr_fueled_by_violence::HandleProc);
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_warr_fueled_by_violence::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }

private:
    uint32 _nextHealAmount = 0;
};

// 6544 - Heroic leap
class spell_warr_heroic_leap : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARRIOR_TAUNT });
    }

    SpellCastResult CheckElevation() const
    {
        if (WorldLocation const* dest = GetExplTargetDest())
        {
            if (GetCaster()->HasUnitMovementFlag(MOVEMENTFLAG_ROOT))
                return SPELL_FAILED_ROOTED;

            if (GetCaster()->GetMap()->Instanceable())
            {
                float range = GetSpellInfo()->GetMaxRange(true, GetCaster()) * 1.5f;

                PathGenerator generatedPath(GetCaster());
                generatedPath.SetPathLengthLimit(range);

                bool result = generatedPath.CalculatePath(dest->GetPositionX(), dest->GetPositionY(), dest->GetPositionZ(), false);
                if (generatedPath.GetPathType() & PATHFIND_SHORT)
                    return SPELL_FAILED_OUT_OF_RANGE;

                if (!result || generatedPath.GetPathType() & PATHFIND_NOPATH)
                    return SPELL_FAILED_NOPATH;
            }
            else if (dest->GetPositionZ() > GetCaster()->GetPositionZ() + 4.0f)
                return SPELL_FAILED_NOPATH;

            return SPELL_CAST_OK;
        }

        return SPELL_FAILED_NO_VALID_TARGETS;
    }

    void HandleCast() const
    {
        if (Player* playerCaster = GetCaster()->ToPlayer())
            if (playerCaster->GetPrimarySpecialization() == ChrSpecialization::WarriorProtection)
                playerCaster->GetSpellHistory()->ResetCooldown(SPELL_WARRIOR_TAUNT);
    }

    void Register() override
    {
        OnCast += SpellCastFn(spell_warr_heroic_leap::HandleCast);
        OnCheckCast += SpellCheckCastFn(spell_warr_heroic_leap::CheckElevation);
    }
};

// 52174 - Heroic Leap (Damage)
class spell_warr_heroic_leap_damage : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo(
        {
            SPELL_WARRIOR_BOUNDING_STRIDE_AURA,
            SPELL_WARRIOR_BOUNDING_STRIDE
        });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_WARRIOR_BOUNDING_STRIDE_AURA);
    }

    void HandleCast() const
    {
        GetCaster()->CastSpell(GetCaster(), SPELL_WARRIOR_BOUNDING_STRIDE, CastSpellExtraArgsInit{
            .TriggeringSpell = GetSpell()
        });
    }

    void Register() override
    {
        OnCast += SpellCastFn(spell_warr_heroic_leap_damage::HandleCast);
    }
};

// 202168 - Impending Victory
class spell_warr_impending_victory : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARRIOR_IMPENDING_VICTORY_HEAL });
    }

    void HandleAfterCast()
    {
        Unit* caster = GetCaster();
        caster->CastSpell(caster, SPELL_WARRIOR_IMPENDING_VICTORY_HEAL, true);
        caster->RemoveAurasDueToSpell(SPELL_WARRIOR_VICTORIOUS);
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_warr_impending_victory::HandleAfterCast);
    }
};

// 12950 - Improved Whirlwind (attached to 190411 - Whirlwind)
class spell_warr_improved_whirlwind : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ SPELL_WARRIOR_IMPROVED_WHIRLWIND, SPELL_WARRIOR_WHIRLWIND_CLEAVE_AURA })
            && ValidateSpellEffect({ { spellInfo->Id, EFFECT_2 }, { SPELL_WARRIOR_WHIRLWIND_ENERGIZE, EFFECT_0 } });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_WARRIOR_IMPROVED_WHIRLWIND);
    }

    void HandleHit(SpellEffIndex /*effIndex*/) const
    {
        int64 const targetsHit = GetUnitTargetCountForEffect(EFFECT_0);
        if (!targetsHit)
            return;

        Player* caster = GetCaster()->ToPlayer();
        if (!caster)
            return;

        int32 const ragePerTarget = GetEffectValueAsInt();
        int32 const baseRage = GetEffectInfo(EFFECT_0).CalcValueAsInt();
        int32 const maxRage = baseRage + (ragePerTarget * GetEffectInfo(EFFECT_2).CalcValueAsInt());
        int32 const rageGained = std::min<int32>(baseRage + (targetsHit * ragePerTarget), maxRage);

        caster->CastSpell(nullptr, SPELL_WARRIOR_WHIRLWIND_ENERGIZE, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell(),
            .SpellValueOverrides = {{ SPELLVALUE_BASE_POINT0, SpellEffectValue(rageGained * 10) } }
        });

        ApplyWhirlwindCleaveAura(caster, GetCastDifficulty(), GetSpell());
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_warr_improved_whirlwind::HandleHit, EFFECT_1, SPELL_EFFECT_DUMMY);
    }
};

/**
 * 85739 - Whirlwind Cleave aura, attached to the following spells:
 *
 * 1464 - Slam
 * 1715 - Hamstring
 * 23881 - Bloodthirst
 * 23922 - Shield Slam
 * 34428 - Victory Rush
 * 85384 - Raging Blow
 * 96103 - Raging Blow
 * 100130 - Furious Slash
 * 163558 - Execute Off-Hand
 * 184707 - Rampage
 * 184709 - Rampage
 * 201363 - Rampage
 * 201364 - Rampage
 * 202168 - Impending Victory
 * 218617 - Rampage
 * 260798 - Execute
 * 280772 - Siegebreaker
 * 280849 - Execute
 * 317483 - Condemn (Venthyr)
 * 317488 - Condemn (Venthyr)
 * 317489 - Condemn Off-Hand (Venthyr)
 * 335096 - Bloodbath
 * 335098 - Crushing Blow
 * 335100 - Crushing Blow
 * 394062 - Rend
 * 394063 - Rend
 * 396718 - Onslaught
 * 463815 - Arms Execute FX Test
 * 463816 - Fury Execute FX Test
 * 463817 - Fury Execute Off-Hand FX Test
 * 1269383 - Heroic Strike
 */
class spell_warr_improved_whirlwind_cleave : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { SPELL_WARRIOR_WHIRLWIND_CLEAVE_AURA, EFFECT_1 } })
            && spellInfo->IsAffected(SPELLFAMILY_WARRIOR, sSpellMgr->AssertSpellInfo(SPELL_WARRIOR_WHIRLWIND_CLEAVE_AURA, DIFFICULTY_NONE)->GetEffect(EFFECT_0).SpellClassMask);
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_WARRIOR_WHIRLWIND_CLEAVE_AURA);
    }

    void CalculateDamage(SpellEffectInfo const& spellEffectInfo, Unit const* victim, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
    {
        int32 const targetIndex = GetUnitTargetIndexForEffect(victim->GetGUID(), spellEffectInfo.EffectIndex);
        if (targetIndex == 0)
            return; // nothing to do, it's the first target

        if (AuraEffect const* damageEffect = GetCaster()->GetAuraEffect(SPELL_WARRIOR_WHIRLWIND_CLEAVE_AURA, EFFECT_1))
            ApplyPct(pctMod, damageEffect->GetAmount());
    }

    void Register() override
    {
        CalcDamage += SpellCalcDamageFn(spell_warr_improved_whirlwind_cleave::CalculateDamage);
    }
};

// 3411 - Intervene
class spell_warr_intervene : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARRIOR_INTERVENE_CHARGE });
    }

    void HandleDummy(SpellEffIndex /*effIndex*/) const
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        uint32 spellId = SPELL_WARRIOR_INTERVENE_CHARGE;
        if (caster->IsWithinCombatRange(target, 3.0f))
            spellId = SPELL_WARRIOR_INTERVENE_AURA;

        caster->CastSpell(target, spellId, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell()
        });
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_warr_intervene::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 316531 - Intervene (charge)
class spell_warr_intervene_charge : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARRIOR_INTERVENE_AURA });
    }

    void HandleAura(SpellEffIndex /*effIndex*/) const
    {
        GetCaster()->CastSpell(GetHitUnit(), SPELL_WARRIOR_INTERVENE_AURA, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK & ~TRIGGERED_CAST_DIRECTLY,
            .TriggeringSpell = GetSpell()
        });
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_warr_intervene_charge::HandleAura, EFFECT_0, SPELL_EFFECT_CHARGE);
    }
};

// 5246 - Intimidating Shout
class spell_warr_intimidating_shout : public SpellScript
{
    // Effects 0-3 fear the explicit target; effects 4-6 repeat them on the enemies around the warrior, the target excluded.
    void FilterTargets(std::list<WorldObject*>& unitList) const
    {
        unitList.remove(GetExplTargetWorldObject());
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_warr_intimidating_shout::FilterTargets, EFFECT_4, TARGET_UNIT_SRC_AREA_ENEMY);
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_warr_intimidating_shout::FilterTargets, EFFECT_5, TARGET_UNIT_SRC_AREA_ENEMY);
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_warr_intimidating_shout::FilterTargets, EFFECT_6, TARGET_UNIT_SRC_AREA_ENEMY);
    }
};

// 316594 - Intimidating Shout (Menace Talent, knock back -> root)
class spell_warr_intimidating_shout_menace_knock_back : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARRIOR_INTIMIDATING_SHOUT_MENACE_AOE });
    }

    void FilterTargets(std::list<WorldObject*>& unitList) const
    {
        unitList.remove(GetExplTargetWorldObject());
    }

    void HandleRoot(SpellEffIndex /*effIndex*/) const
    {
        CastSpellExtraArgs args = CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell()
        };

        GetCaster()->m_Events.AddEventAtOffset([caster = GetCaster(), targetGUID = GetHitUnit()->GetGUID(), castArgs = std::move(args)]()
        {
            if (Unit* targetUnit = ObjectAccessor::GetUnit(*caster, targetGUID))
                caster->CastSpell(targetUnit, SPELL_WARRIOR_INTIMIDATING_SHOUT_MENACE_AOE, castArgs);
        }, 500ms);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_warr_intimidating_shout_menace_knock_back::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
        OnEffectHitTarget += SpellEffectFn(spell_warr_intimidating_shout_menace_knock_back::HandleRoot, EFFECT_0, SPELL_EFFECT_KNOCK_BACK);
    }
};

// 385174 - Invigorating Fury (attached to 184364 - Enraged Regeneration)
class spell_warr_invigorating_fury : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARRIOR_INVIGORATING_FURY, SPELL_WARRIOR_INVIGORATING_FURY_TALENT });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_WARRIOR_INVIGORATING_FURY_TALENT);
    }

    void CastHeal() const
    {
        GetCaster()->CastSpell(nullptr, SPELL_WARRIOR_INVIGORATING_FURY, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell()
        });
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_warr_invigorating_fury::CastHeal);
    }
};

// 70844 - Item - Warrior T10 Protection 4P Bonus
class spell_warr_item_t10_prot_4p_bonus : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ SPELL_WARRIOR_STOICISM })
            && ValidateSpellEffect({ { spellInfo->Id, EFFECT_1 } });
    }

    void HandleProc(ProcEventInfo& eventInfo)
    {
        PreventDefaultAction();

        Unit* target = eventInfo.GetActionTarget();
        SpellEffectValue bp0 = CalculatePct(target->GetMaxHealth(), GetEffectInfo(EFFECT_1).CalcValue());
        CastSpellExtraArgs args(TRIGGERED_FULL_MASK);
        args.AddSpellBP0(bp0);
        target->CastSpell(nullptr, SPELL_WARRIOR_STOICISM, args);
    }

    void Register() override
    {
        OnProc += AuraProcFn(spell_warr_item_t10_prot_4p_bonus::HandleProc);
    }
};

// 1265361 - Kill or Be Killed
class spell_warr_kill_or_be_killed : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARRIOR_KILL_OR_BE_KILLED_COOLDOWN, SPELL_WARRIOR_KILL_OR_BE_KILLED_PROC, SPELL_WARRIOR_KILL_OR_BE_KILLED_TARGET });
    }

    void HandleAbsorb(AuraEffect const* /*aurEff*/, DamageInfo const& dmgInfo, uint32& absorbAmount) const
    {
        Unit* target = GetTarget();

        if (target->HasAura(SPELL_WARRIOR_KILL_OR_BE_KILLED_PROC))
            return;

        if (target->HasAura(SPELL_WARRIOR_KILL_OR_BE_KILLED_COOLDOWN))
        {
            absorbAmount = 0;
            return;
        }

        CastSpellExtraArgs castArgs = CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR
        };

        SpellCastResult result = target->CastSpell(dmgInfo.GetAttacker(), SPELL_WARRIOR_KILL_OR_BE_KILLED_TARGET, castArgs);
        if (result != SPELL_FAILED_SUCCESS)
        {
            absorbAmount = 0;
            return;
        }

        target->CastSpell(nullptr, SPELL_WARRIOR_KILL_OR_BE_KILLED_PROC, castArgs);

        target->CastSpell(nullptr, SPELL_WARRIOR_KILL_OR_BE_KILLED_COOLDOWN, castArgs);
    }

    void Register() override
    {
        OnEffectAbsorb += AuraEffectAbsorbOverkillFn(spell_warr_kill_or_be_killed::HandleAbsorb, EFFECT_0);
    }
};

// 1265641 - Kill or Be Killed (target)
class spell_warr_kill_or_be_killed_target : public AuraScript
{
    static void HandleProc(AuraScript const&, AuraEffect const* aurEff, ProcEventInfo const& /*procEvent*/)
    {
        Unit* caster = aurEff->GetCaster();
        if (!caster || !caster->IsAlive())
            return;

        caster->RemoveAurasDueToSpell(SPELL_WARRIOR_KILL_OR_BE_KILLED_PROC);
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_warr_kill_or_be_killed_target::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 1265600 - Kill or Be Killed (warrior)
class spell_warr_kill_or_be_killed_warrior : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARRIOR_KILL_OR_BE_KILLED_FULFILLED, SPELL_WARRIOR_KILL_OR_BE_KILLED_INSTAKILL });
    }

    void OnRemove(AuraEffect const* aurEff, AuraEffectHandleModes /*mode*/) const
    {
        Unit* target = GetTarget();
        switch (GetTargetApplication()->GetRemoveMode())
        {
            case AURA_REMOVE_BY_EXPIRE:
                target->CastSpell(nullptr, SPELL_WARRIOR_KILL_OR_BE_KILLED_INSTAKILL, CastSpellExtraArgsInit{
                    .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR
                });
                break;
            case AURA_REMOVE_BY_DEFAULT:
                target->CastSpell(nullptr, SPELL_WARRIOR_KILL_OR_BE_KILLED_FULFILLED, CastSpellExtraArgsInit{
                    .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR
                });

                if (target->HealthBelowPct(aurEff->GetAmount()))
                    target->SetHealth(target->CountPctFromMaxHealth(aurEff->GetAmount()));
                break;
            default:
                break;
        }
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_warr_kill_or_be_killed_warrior::OnRemove, EFFECT_4, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 280392 - Meat Cleaver (attached to 199667 - Whirlwind, 44949 - Whirlwind Off-Hand, 199852 - Whirlwind, 199851 - Whirlwind Off-Hand)
class spell_warr_meat_cleaver_damage_bonus : public SpellScript
{
protected:
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({{ SPELL_WARRIOR_MEAT_CLEAVER_TALENT, EFFECT_1 } });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_WARRIOR_MEAT_CLEAVER_TALENT);
    }

    void HandleDamageBonus(SpellEffectInfo const& spellEffectInfo, Unit const* /*victim*/, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
    {
        Unit const* caster = GetCaster();
        Aura const* meatCleaver = caster->GetAura(SPELL_WARRIOR_MEAT_CLEAVER_TALENT);
        if (!meatCleaver)
            return;

        AuraEffect const* minTargetCount = meatCleaver->GetEffect(EFFECT_1);
        if (!minTargetCount)
            return;

        int64 const targetCount = GetUnitTargetCountForEffect(spellEffectInfo.EffectIndex);

        if (targetCount < minTargetCount->GetAmountAsInt())
            return;

        if (AuraEffect const* aurEff = meatCleaver->GetEffect(EFFECT_0))
            AddPct(pctMod, aurEff->GetAmount());
    }

    void Register() override
    {
        CalcDamage += SpellCalcDamageFn(spell_warr_meat_cleaver_damage_bonus::HandleDamageBonus);
    }
};

// 280392 - Meat Cleaver (attached to 6343 - Thunder Clap)
// 280392 - Meat Cleaver (attached to 435222 - Thunder Blast)
class spell_warr_meat_cleaver_damage_bonus_thunder_clap : public spell_warr_meat_cleaver_damage_bonus
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return spell_warr_meat_cleaver_damage_bonus::Validate(spellInfo)
            && ValidateSpellInfo({ SPELL_WARRIOR_CRASHING_THUNDER });
    }

    bool Load() override
    {
        return spell_warr_meat_cleaver_damage_bonus::Load()
            && GetCaster()->HasAura(SPELL_WARRIOR_CRASHING_THUNDER);
    }
};

// 12294 - Mortal Strike
class spell_warr_mortal_strike : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARRIOR_MORTAL_WOUNDS });
    }

    void HandleMortalWounds(SpellEffIndex /*effIndex*/) const
    {
        GetCaster()->CastSpell(GetHitUnit(), SPELL_WARRIOR_MORTAL_WOUNDS, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell()
        });
    }

    // Sweeping Strikes adds no target to the Mortal Strikes Bladestorm triggers (Unhinged 386628), and they spend none of its
    // stacks.
    void ClearChain(std::list<WorldObject*>& targets) const
    {
        if (GetSpell()->IsTriggered())
            targets.clear();
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_warr_mortal_strike::ClearChain, EFFECT_0, TARGET_UNIT_TARGET_ENEMY);
        OnEffectHitTarget += SpellEffectFn(spell_warr_mortal_strike::HandleMortalWounds, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 383854 - Improved Raging Blow (attached to 85288 - Raging Blow, 335097 - Crushing Blow)
// 392936 - Wrath and Fury (attached to 85288 - Raging Blow, 335097 - Crushing Blow)
class spell_warr_raging_blow_cooldown_reset : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARRIOR_IMPROVED_RAGING_BLOW, SPELL_WARRIOR_SURGE_OF_ADRENALINE_TALENT, SPELL_WARRIOR_ALWAYS_ANGRY })
            && ValidateSpellEffect({{ SPELL_WARRIOR_WRATH_AND_FURY, EFFECT_0 }});
    }

    bool Load() override
    {
        Unit const* caster = GetCaster();
        return caster->HasAura(SPELL_WARRIOR_IMPROVED_RAGING_BLOW)
            || caster->HasAuraEffect(SPELL_WARRIOR_WRATH_AND_FURY, EFFECT_0)
            || caster->HasAura(SPELL_WARRIOR_SURGE_OF_ADRENALINE_TALENT);
    }

    void HandleResetCooldown(SpellEffIndex /*effIndex*/) const
    {
        // it is currently impossible to have Wrath and Fury without having Improved Raging Blow, but we will check it anyway
        Unit* caster = GetCaster();
        SpellEffectValue value = 0;
        if (caster->HasAura(SPELL_WARRIOR_IMPROVED_RAGING_BLOW))
            value = GetEffectValue();

        if (AuraEffect const* auraEffect = caster->GetAuraEffect(SPELL_WARRIOR_WRATH_AND_FURY, EFFECT_0))
            value += auraEffect->GetAmount();

        if (roll_chance(value))
        {
            caster->CastSpell(nullptr, SPELL_WARRIOR_ALWAYS_ANGRY, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
                .TriggeringSpell = GetSpell()
            });
            caster->GetSpellHistory()->RestoreCharge(GetSpellInfo()->ChargeCategoryId);
        }
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_warr_raging_blow_cooldown_reset::HandleResetCooldown, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 97462 - Rallying Cry
class spell_warr_rallying_cry : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARRIOR_RALLYING_CRY });
    }

    bool Load() override
    {
        return GetCaster()->GetTypeId() ==  TYPEID_PLAYER;
    }

    void HandleScript(SpellEffIndex /*effIndex*/)
    {
        // Outside a raid the spell's own amount counts EFFECT_1 percent more; a talent's addition (Battlefield Commander) does not
        SpellEffectValue healthPct = GetEffectValue();
        Group const* group = GetCaster()->ToPlayer()->GetGroup();
        if (!group || !group->isRaidGroup())
            healthPct += CalculatePct(GetEffectInfo(EFFECT_0).CalcBaseValue(nullptr, nullptr, 0, -1), GetEffectInfo(EFFECT_1).CalcValue());

        CastSpellExtraArgs args(TRIGGERED_FULL_MASK);
        args.AddSpellMod(SPELLVALUE_BASE_POINT0, CalculatePct(SpellEffectValue(GetHitUnit()->GetMaxHealth()), healthPct));

        GetCaster()->CastSpell(GetHitUnit(), SPELL_WARRIOR_RALLYING_CRY, args);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_warr_rallying_cry::HandleScript, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 383877 - Hack and Slash
// "Rampage has a chance to refund a charge of Raging Blow": the chance is rolled by Rampage's first strike 184707 only. All
// of Rampage's strikes share the class mask the proc entry matches, so without this check every strike rolls.
class spell_warr_hack_and_slash : public AuraScript
{
    static constexpr uint32 SPELL_WARRIOR_RAMPAGE_FIRST_STRIKE = 184707;

    bool CheckProc(ProcEventInfo& eventInfo)
    {
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        return spellInfo && spellInfo->Id == SPELL_WARRIOR_RAMPAGE_FIRST_STRIKE;
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_warr_hack_and_slash::CheckProc);
    }
};

// 1265357 - Rampaging Ruin (attached to 184367 - Rampage)
// Rampage always strikes four times (effects 1-4); its effect 5 triggers the Rampaging Ruin slam 1299944, which happens
// only with the talent while Improved Whirlwind's cleave buff is up.
class spell_warr_rampaging_ruin : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ SPELL_WARRIOR_RAMPAGING_RUIN, SPELL_WARRIOR_WHIRLWIND_CLEAVE_AURA })
            && ValidateSpellEffect({ { spellInfo->Id, EFFECT_5 } });
    }

    void HandleSlam(SpellEffIndex effIndex)
    {
        Unit const* caster = GetCaster();
        if (!caster->HasAura(SPELL_WARRIOR_RAMPAGING_RUIN) || !caster->HasAura(SPELL_WARRIOR_WHIRLWIND_CLEAVE_AURA))
            PreventHitDefaultEffect(effIndex);
    }

    void Register() override
    {
        OnEffectLaunchTarget += SpellEffectFn(spell_warr_rampaging_ruin::HandleSlam, EFFECT_5, SPELL_EFFECT_TRIGGER_SPELL);
    }
};

// 275339 - (attached to 46968 - Shockwave)
class spell_warr_rumbling_earth : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_WARRIOR_RUMBLING_EARTH, EFFECT_1 } });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_WARRIOR_RUMBLING_EARTH);
    }

    void HandleCooldownReduction(SpellEffIndex /*effIndex*/) const
    {
        Unit* caster = GetCaster();
        Aura const* rumblingEarth = caster->GetAura(SPELL_WARRIOR_RUMBLING_EARTH);
        if (!rumblingEarth)
            return;

        AuraEffect const* minTargetCount = rumblingEarth->GetEffect(EFFECT_0);
        AuraEffect const* cooldownReduction = rumblingEarth->GetEffect(EFFECT_1);
        if (!minTargetCount || !cooldownReduction)
            return;

        if (GetUnitTargetCountForEffect(EFFECT_0) >= minTargetCount->GetAmountAsInt())
            GetCaster()->GetSpellHistory()->ModifyCooldown(GetSpellInfo()->Id, -duration_cast<Milliseconds>(FloatSeconds(cooldownReduction->GetAmount())));
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_warr_rumbling_earth::HandleCooldownReduction, EFFECT_1, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

// 29838 - Second Wind
class spell_warr_second_wind : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARRIOR_SECOND_WIND_HEALTH, SPELL_WARRIOR_SECOND_WIND_REGEN });
    }

    void EnsureHealthAura(Unit* owner) const
    {
        if (!owner->HasAura(SPELL_WARRIOR_SECOND_WIND_HEALTH))
            owner->CastSpell(owner, SPELL_WARRIOR_SECOND_WIND_HEALTH, CastSpellExtraArgs(TRIGGERED_FULL_MASK));
    }

    void HandleApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        _sinceDamage = 0ms;
        Unit* owner = GetUnitOwner();
        if (owner->IsAlive())
            EnsureHealthAura(owner);
    }

    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        Unit* owner = GetUnitOwner();
        owner->RemoveAurasDueToSpell(SPELL_WARRIOR_SECOND_WIND_HEALTH);
        owner->RemoveAurasDueToSpell(SPELL_WARRIOR_SECOND_WIND_REGEN);
    }

    void HandlePeriodic(AuraEffect const* aurEff)
    {
        Unit* owner = GetUnitOwner();
        if (!owner->IsAlive())
        {
            _sinceDamage = 0ms;
            return;
        }

        EnsureHealthAura(owner);

        _sinceDamage += Milliseconds(aurEff->GetPeriod());
        if (_sinceDamage.count() >= aurEff->GetAmount() && !owner->HasAura(SPELL_WARRIOR_SECOND_WIND_REGEN))
            owner->CastSpell(owner, SPELL_WARRIOR_SECOND_WIND_REGEN, CastSpellExtraArgs(TRIGGERED_FULL_MASK));
    }

    bool CheckProc(ProcEventInfo& eventInfo)
    {
        DamageInfo const* damageInfo = eventInfo.GetDamageInfo();
        return damageInfo && (damageInfo->GetDamage() + damageInfo->GetAbsorb()) > 0;
    }

    void HandleProc(AuraEffect const* /*aurEff*/, ProcEventInfo& /*eventInfo*/)
    {
        _sinceDamage = 0ms;
        GetUnitOwner()->RemoveAurasDueToSpell(SPELL_WARRIOR_SECOND_WIND_REGEN);
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_warr_second_wind::HandleApply, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY, AURA_EFFECT_HANDLE_REAL);
        AfterEffectRemove += AuraEffectRemoveFn(spell_warr_second_wind::HandleRemove, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY, AURA_EFFECT_HANDLE_REAL);
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_warr_second_wind::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
        DoCheckProc += AuraCheckProcFn(spell_warr_second_wind::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_warr_second_wind::HandleProc, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }

    Milliseconds _sinceDamage = 0ms;
};

// 458245 - Second Wind
class spell_warr_second_wind_458245 : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_5 } });
    }

    static void CalculateAbsorbAmount(AuraScript const&, AuraEffect const* /*aurEff*/, SpellEffectValue& amount, bool& /*canBeRecalculated*/)
    {
        // the two absorb effects only carry the aura's data; a negative amount is never used up or removed
        amount = -1;
    }

    void UpdateHeal(AuraEffect* aurEff)
    {
        AuraEffect const* thresholdEffect = GetEffect(EFFECT_1);
        AuraEffect const* healEffect = GetEffect(EFFECT_2);
        AuraEffect const* nearDeathEffect = GetEffect(EFFECT_3);
        if (!thresholdEffect || !healEffect || !nearDeathEffect)
            return;

        float threshold = float(thresholdEffect->GetAmount());
        float healthPct = GetUnitOwner()->GetHealthPct();
        if (threshold <= 0.0f || healthPct >= threshold)
        {
            aurEff->SetAmount(0);
            return;
        }

        // heal % of max health: effect 2 at the threshold, rising to effect 3 at 0 health.
        // The tick truncates the amount to a whole percent, so round here.
        float pct = float(healEffect->GetAmount()) + float(nearDeathEffect->GetAmount() - healEffect->GetAmount()) * (1.0f - healthPct / threshold);
        aurEff->SetAmount(std::round(pct));
    }

    void HandlePeriodic(AuraEffect const* aurEff)
    {
        // above the threshold there is no tick (and no 0-heal periodic log)
        if (aurEff->GetAmount() <= 0)
            PreventDefaultAction();
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_warr_second_wind_458245::CalculateAbsorbAmount, EFFECT_4, SPELL_AURA_SCHOOL_ABSORB);
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_warr_second_wind_458245::CalculateAbsorbAmount, EFFECT_5, SPELL_AURA_SCHOOL_ABSORB);
        OnEffectUpdatePeriodic += AuraEffectUpdatePeriodicFn(spell_warr_second_wind_458245::UpdateHeal, EFFECT_0, SPELL_AURA_OBS_MOD_HEALTH);
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_warr_second_wind_458245::HandlePeriodic, EFFECT_0, SPELL_AURA_OBS_MOD_HEALTH);
    }
};

// 2565 - Shield Block
class spell_warr_shield_block : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARRIOR_SHIELD_BLOCK_AURA });
    }

    void HandleHitTarget(SpellEffIndex /*effIndex*/)
    {
        GrantShieldBlock(GetCaster());
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_warr_shield_block::HandleHitTarget, EFFECT_0, SPELL_EFFECT_DUMMY);
    }

public:
    // Shield Block raised while it is up adds its full duration to the time left.
    static void GrantShieldBlock(Unit* caster)
    {
        int32 const remaining = [&]() -> int32
        {
            Aura const* active = caster->GetAura(SPELL_WARRIOR_SHIELD_BLOCK_AURA);
            return active ? std::max(active->GetDuration(), 0) : 0;
        }();

        caster->CastSpell(nullptr, SPELL_WARRIOR_SHIELD_BLOCK_AURA, true);

        if (remaining > 0)
        {
            if (Aura* block = caster->GetAura(SPELL_WARRIOR_SHIELD_BLOCK_AURA))
            {
                int32 const duration = block->GetDuration() + remaining;
                block->SetMaxDuration(duration);
                block->SetDuration(duration);
            }
        }
    }
};

// 385952 - Shield Charge
class spell_warr_shield_charge : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARRIOR_SHIELD_CHARGE_EFFECT, SPELL_WARRIOR_SHIELD_BLOCK_AURA });
    }

    // The charge grants Shield Block ("granting you Shield Block").
    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        GetCaster()->CastSpell(GetHitUnit(), SPELL_WARRIOR_SHIELD_CHARGE_EFFECT, true);
        spell_warr_shield_block::GrantShieldBlock(GetCaster());
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_warr_shield_charge::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 46968 - Shockwave
class spell_warr_shockwave : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARRIOR_SHOCKWAVE_STUN });
    }

    void HandleStun(SpellEffIndex /*effIndex*/) const
    {
        GetCaster()->CastSpell(GetHitUnit(), SPELL_WARRIOR_SHOCKWAVE_STUN, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell()
        });
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_warr_shockwave::HandleStun, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 107570 - Storm Bolt
class spell_warr_storm_bolt : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARRIOR_STORM_BOLT_STUN });
    }

    // The stun is a missile of its own: launched with the bolt, it lands with the bolt's damage.
    void HandleLaunch(SpellEffIndex /*effIndex*/) const
    {
        GetCaster()->CastSpell(GetHitUnit(), SPELL_WARRIOR_STORM_BOLT_STUN, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringSpell = GetSpell()
        });
    }

    void Register() override
    {
        OnEffectLaunchTarget += SpellEffectFn(spell_warr_storm_bolt::HandleLaunch, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 107570 - Storm Bolt
class spell_warr_storm_bolts: public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARRIOR_STORM_BOLTS });
    }

    bool Load() override
    {
        return !GetCaster()->HasAura(SPELL_WARRIOR_STORM_BOLTS);
    }

    void FilterTargets(std::list<WorldObject*>& targets) const
    {
        targets.clear();

        if (Unit* target = GetExplTargetUnit())
            targets.push_back(target);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_warr_storm_bolts::FilterTargets, EFFECT_0, TARGET_UNIT_DEST_AREA_ENEMY);
    }
};

// 190456 - Ignore Pain: each hit is reduced by effect 1's percent until the absorb is spent; for Protection a new cast adds
// to what is left of the last one, up to effect 3's percent of maximum health.
class spell_warr_ignore_pain : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_3 } });
    }

    void CalculateAmount(AuraEffect const* aurEff, SpellEffectValue& amount, bool& canBeRecalculated) const
    {
        canBeRecalculated = false;
        Player const* player = GetUnitOwner()->ToPlayer();
        // the amount holds what is left of the last cast (AuraEffect::CalculateAmount)
        SpellEffectValue const fresh = amount - std::max<SpellEffectValue>(aurEff->GetAmount(), 0);
        if (!player || player->GetPrimarySpecialization() != ChrSpecialization::WarriorProtection)
        {
            amount = fresh;
            return;
        }

        SpellEffectValue const cap = SpellEffectValue(GetUnitOwner()->CountPctFromMaxHealth(float(GetEffectInfo(EFFECT_3).CalcValue())));
        amount = std::min(amount, std::max(cap, fresh));
    }

    void Absorb(AuraEffect* aurEff, DamageInfo& dmgInfo, uint32& absorbAmount) const
    {
        uint32 const share = CalculatePct(dmgInfo.GetDamage(), float(GetEffectInfo(EFFECT_1).CalcValue()));
        absorbAmount = std::min<uint32>(share, uint32(std::max<SpellEffectValue>(aurEff->GetAmount(), 0)));
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_warr_ignore_pain::CalculateAmount, EFFECT_0, SPELL_AURA_SCHOOL_ABSORB);
        OnEffectAbsorb += AuraEffectAbsorbFn(spell_warr_ignore_pain::Absorb, EFFECT_0);
    }
};

// 386477 - Violent Outburst: the Rage of each cast that costs Rage adds to Seeing Red; every effect 0 Rage spent
// grants Violent Outburst.
class spell_warr_violent_outburst : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARRIOR_SEEING_RED, SPELL_WARRIOR_VIOLENT_OUTBURST });
    }

    static bool CheckProc(AuraScript const&, ProcEventInfo const& eventInfo)
    {
        Spell const* procSpell = eventInfo.GetProcSpell();
        if (!procSpell)
            return false;

        Optional<int32> const cost = procSpell->GetPowerTypeCostAmount(POWER_RAGE);
        return cost && *cost > 0;
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo const& eventInfo) const
    {
        Unit* target = GetTarget();
        int32 const threshold = aurEff->GetAmountAsInt();
        if (threshold <= 0)
            return;

        Optional<int32> const cost = eventInfo.GetProcSpell()->GetPowerTypeCostAmount(POWER_RAGE);
        if (!cost)
            return;

        int32 spent = *cost / 10; // db values are 10x the actual rage cost
        if (AuraEffect const* seeingRed = target->GetAuraEffect(SPELL_WARRIOR_SEEING_RED, EFFECT_0))
            spent += seeingRed->GetAmountAsInt();

        CastSpellExtraArgs args(TRIGGERED_FULL_MASK);
        args.SetTriggeringAura(aurEff);
        for (; spent >= threshold; spent -= threshold)
            target->CastSpell(target, SPELL_WARRIOR_VIOLENT_OUTBURST, args);

        target->CastSpell(target, SPELL_WARRIOR_SEEING_RED, args);
        if (AuraEffect* seeingRed = target->GetAuraEffect(SPELL_WARRIOR_SEEING_RED, EFFECT_0))
            seeingRed->ChangeAmount(spent);
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_warr_violent_outburst::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_warr_violent_outburst::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 386478 - Violent Outburst: the Shield Slam that spends it grants Ignore Pain.
class spell_warr_violent_outburst_buff : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARRIOR_IGNORE_PAIN });
    }

    void HandleProc(ProcEventInfo const& /*eventInfo*/) const
    {
        Unit* target = GetTarget();
        target->CastSpell(target, SPELL_WARRIOR_IGNORE_PAIN, CastSpellExtraArgs(TRIGGERED_FULL_MASK));
    }

    void Register() override
    {
        OnProc += AuraProcFn(spell_warr_violent_outburst_buff::HandleProc);
    }
};

// 384041 - Strategist
class spell_warr_strategist : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARRIOR_SHIELD_SLAM, SPELL_WARRIOR_SHIELD_SLAM_MARKER })
            && ValidateSpellEffect({ { SPELL_WARRIOR_DEVASTATOR, EFFECT_1 } });
    }

    // The reset chance is Devastator's (tooltip $236279s2); Strategist's own dummy effect carries no amount.
    static bool CheckProc(AuraScript const& script, AuraEffect const* /*aurEff*/, ProcEventInfo const& /*procEvent*/)
    {
        if (!script.GetTarget()->GetSpellHistory()->HasCooldown(SPELL_WARRIOR_SHIELD_SLAM))
            return false;

        SpellInfo const* devastator = sSpellMgr->AssertSpellInfo(SPELL_WARRIOR_DEVASTATOR, DIFFICULTY_NONE);
        return roll_chance(float(devastator->GetEffect(EFFECT_1).CalcValue()));
    }

    void HandleCooldown(AuraEffect const* /*aurEff*/, ProcEventInfo const& /*procEvent*/) const
    {
        Unit* caster = GetTarget();
        caster->GetSpellHistory()->ResetCooldown(SPELL_WARRIOR_SHIELD_SLAM, true);
        caster->CastSpell(caster, SPELL_WARRIOR_SHIELD_SLAM_MARKER, TRIGGERED_IGNORE_CAST_IN_PROGRESS);
    }

    void Register() override
    {
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_warr_strategist::CheckProc, EFFECT_0, SPELL_AURA_DUMMY);
        OnEffectProc += AuraEffectProcFn(spell_warr_strategist::HandleCooldown, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 29725 - Sudden Death
class spell_warr_sudden_death : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARRIOR_SUDDEN_DEATH_BUFF });
    }

    void HandleProc(AuraEffect const* /*aurEff*/, ProcEventInfo const& /*eventInfo*/) const
    {
        Unit* target = GetTarget();
        target->CastSpell(target, SPELL_WARRIOR_SUDDEN_DEATH_BUFF, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR
        });
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_warr_sudden_death::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 1265359 - Surge of Adrenaline (talent) - attached to 280270 (Always Angry)
class spell_warr_surge_of_adrenaline : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARRIOR_SURGE_OF_ADRENALINE_PROC, SPELL_WARRIOR_SURGE_OF_ADRENALINE_TALENT });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_WARRIOR_SURGE_OF_ADRENALINE_TALENT);
    }

    void TriggerBuff() const
    {
        GetCaster()->CastSpell(nullptr, SPELL_WARRIOR_SURGE_OF_ADRENALINE_PROC, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell()
        });
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_warr_surge_of_adrenaline::TriggerBuff);
    }
};

// 12328 - Sweeping Strikes
class spell_warr_sweeping_strikes : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARRIOR_SWEEPING_STRIKES_EXTRA_ATTACK_1, SPELL_WARRIOR_SWEEPING_STRIKES_EXTRA_ATTACK_2 });
    }

    bool CheckProc(ProcEventInfo& eventInfo)
    {
        _procTarget = eventInfo.GetActor()->SelectNearbyTarget(eventInfo.GetActionTarget());
        return _procTarget != nullptr;
    }

    void HandleProc(AuraEffect* aurEff, ProcEventInfo& eventInfo)
    {
        PreventDefaultAction();
        if (DamageInfo* damageInfo = eventInfo.GetDamageInfo())
        {
            SpellInfo const* spellInfo = damageInfo->GetSpellInfo();
            if (spellInfo && (spellInfo->Id == SPELL_WARRIOR_BLADESTORM_PERIODIC_WHIRLWIND || (spellInfo->Id == SPELL_WARRIOR_EXECUTE && !_procTarget->HasAuraState(AURA_STATE_WOUNDED_20_PERCENT))))
            {
                // If triggered by Execute (while target is not under 20% hp) or Bladestorm deals normalized weapon damage
                GetTarget()->CastSpell(_procTarget, SPELL_WARRIOR_SWEEPING_STRIKES_EXTRA_ATTACK_2, aurEff);
            }
            else
            {
                CastSpellExtraArgs args(aurEff);
                args.AddSpellMod(SPELLVALUE_BASE_POINT0, damageInfo->GetDamage());
                GetTarget()->CastSpell(_procTarget, SPELL_WARRIOR_SWEEPING_STRIKES_EXTRA_ATTACK_1, args);
            }
        }
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_warr_sweeping_strikes::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_warr_sweeping_strikes::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }

    Unit* _procTarget = nullptr;
};

// 184783 - Tactician
class spell_warr_tactician : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARRIOR_OVERPOWER, SPELL_WARRIOR_TACTICIAN_ACTION_BUTTON_GLOW, SPELL_WARRIOR_OPPORTUNIST_TALENT,
                SPELL_WARRIOR_OPPORTUNIST_BUFF })
            && sSpellMgr->AssertSpellInfo(SPELL_WARRIOR_OVERPOWER, DIFFICULTY_NONE)->ChargeCategoryId;
    }

    static bool CheckEffectProc(AuraScript const&, AuraEffect const* aurEff, ProcEventInfo const& eventInfo)
    {
        SpellInfo const* procSpell = eventInfo.GetSpellInfo();
        if (!procSpell)
            return false;

        if (!procSpell->CalcPowerCost(POWER_RAGE, false, eventInfo.GetActor(), SpellSchoolMask(procSpell->SchoolMask)))
            return false;

        return roll_chance(aurEff->GetAmount());
    }

    static void HandleProc(AuraScript const&, AuraEffect const* aurEff, ProcEventInfo const& eventInfo)
    {
        Unit* caster = eventInfo.GetActor();
        SpellInfo const* overpowerInfo = sSpellMgr->AssertSpellInfo(SPELL_WARRIOR_OVERPOWER, DIFFICULTY_NONE);
        caster->GetSpellHistory()->RestoreCharge(overpowerInfo->ChargeCategoryId);
        caster->CastSpell(caster, SPELL_WARRIOR_TACTICIAN_ACTION_BUTTON_GLOW, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = eventInfo.GetProcSpell(),
            .TriggeringAura = aurEff
        });
        // Opportunist 444774 (Slayer): the reset grants 456120, whose effects 2 and 3 raise the next Overpower's damage and
        // critical damage (stacking to its cumulative cap); spell_warr_opportunist_buff spends it on that Overpower.
        if (caster->HasAura(SPELL_WARRIOR_OPPORTUNIST_TALENT))
            caster->CastSpell(caster, SPELL_WARRIOR_OPPORTUNIST_BUFF, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_FULL_MASK,
                .TriggeringSpell = eventInfo.GetProcSpell(),
                .TriggeringAura = aurEff
            });
    }

    void Register() override
    {
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_warr_tactician::CheckEffectProc, EFFECT_0, SPELL_AURA_PROC_TRIGGER_SPELL);
        OnEffectProc += AuraEffectProcFn(spell_warr_tactician::HandleProc, EFFECT_0, SPELL_AURA_PROC_TRIGGER_SPELL);
    }
};

// 388933 - Tenderize
class spell_warr_tenderize : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARRIOR_ENRAGE, SPELL_WARRIOR_SLAUGHTERING_STRIKES_BUFF, SPELL_WARRIOR_SLAUGHTERING_STRIKES });
    }

    void HandleProc(ProcEventInfo const& eventInfo) const
    {
        GetTarget()->CastSpell(nullptr, SPELL_WARRIOR_ENRAGE, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = eventInfo.GetProcSpell()
        });
    }

    void HandleEffectProc(AuraEffect const* aurEff, ProcEventInfo const& eventInfo) const
    {
        Unit* target = GetTarget();
        if (!target->HasAura(SPELL_WARRIOR_SLAUGHTERING_STRIKES))
            return;

        target->CastSpell(nullptr, SPELL_WARRIOR_SLAUGHTERING_STRIKES_BUFF, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = eventInfo.GetProcSpell(),
            .SpellValueOverrides = { { SPELLVALUE_AURA_STACK, aurEff->GetAmountAsInt() } }
        });
    }

    void Register() override
    {
        OnProc += AuraProcFn(spell_warr_tenderize::HandleProc);
        OnEffectProc += AuraEffectProcFn(spell_warr_tenderize::HandleEffectProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 435607 - Thunder Blast
class spell_warr_thunder_blast : public SpellScript
{
    static void PreventDefaultTargetObject(SpellScript const&, WorldObject*& target)
    {
        target = nullptr;
    }

    void Register() override
    {
        // unused effects
        OnObjectTargetSelect += SpellObjectTargetSelectFn(spell_warr_thunder_blast::PreventDefaultTargetObject, EFFECT_1, TARGET_UNIT_CASTER);
        OnObjectTargetSelect += SpellObjectTargetSelectFn(spell_warr_thunder_blast::PreventDefaultTargetObject, EFFECT_2, TARGET_UNIT_CASTER);
    }
};

class spell_warr_thunder_blast_aura : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARRIOR_THUNDER_BLAST });
    }

    static bool CheckProc(AuraScript const&, AuraEffect const* aurEff, ProcEventInfo const& /*eventInfo*/)
    {
        return roll_chance(aurEff->GetAmount());
    }

    void HandleProc(AuraEffect const* /*aurEff*/, ProcEventInfo const& /*eventInfo*/) const
    {
        Unit* target = GetTarget();
        target->CastSpell(nullptr, SPELL_WARRIOR_THUNDER_BLAST, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
        });
    }

    void Register() override
    {
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_warr_thunder_blast_aura::CheckProc, EFFECT_0, SPELL_AURA_DUMMY);
        OnEffectProc += AuraEffectProcFn(spell_warr_thunder_blast_aura::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 6343 - Thunder Clap
// 435222 - Thunder Blast
class spell_warr_thunder_clap : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARRIOR_THUNDER_CLAP_SLOW });
    }

    void HandleSlow(SpellEffIndex /*effIndex*/) const
    {
        GetCaster()->CastSpell(GetHitUnit(), SPELL_WARRIOR_THUNDER_CLAP_SLOW, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell()
        });
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_warr_thunder_clap::HandleSlow, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 6343 - Thunder Clap (Rend)
// 435222 - Thunder Blast (Rend)
class spell_warr_thunder_clap_rend : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARRIOR_REND, SPELL_WARRIOR_REND_AURA });
    }

    bool Load() override
    {
        return GetCaster()->HasSpell(SPELL_WARRIOR_REND);
    }

    void HandleRend(SpellEffIndex /*effIndex*/) const
    {
        GetCaster()->CastSpell(GetHitUnit(), SPELL_WARRIOR_REND_AURA, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell()
        });
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_warr_thunder_clap_rend::HandleRend, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 394329 - Titanic Rage
class spell_warr_titanic_rage : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARRIOR_WHIRLWIND_CLEAVE_AURA });
    }

    void HandleProc(ProcEventInfo const& eventInfo) const
    {
        Player* target = GetTarget()->ToPlayer();
        if (!target)
            return;

        target->CastSpell(nullptr, SPELL_WARRIOR_ENRAGE, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = eventInfo.GetProcSpell()
        });

        ApplyWhirlwindCleaveAura(target, GetCastDifficulty(), nullptr);
    }

    void Register() override
    {
        OnProc += AuraProcFn(spell_warr_titanic_rage::HandleProc);
    }
};

// 215538 - Trauma
class spell_warr_trauma : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_WARRIOR_TRAUMA_EFFECT, EFFECT_0 } })
            && sSpellMgr->AssertSpellInfo(SPELL_WARRIOR_TRAUMA_EFFECT, DIFFICULTY_NONE)->GetEffect(EFFECT_0).GetPeriodicTickCount();
    }

    void HandleProc(AuraEffect* aurEff, ProcEventInfo& eventInfo)
    {
        Unit* target = eventInfo.GetActionTarget();
        //Get 25% of damage from the spell casted (Slam & Whirlwind) plus Remaining Damage from Aura
        SpellEffectValue damage = CalculatePct(eventInfo.GetDamageInfo()->GetDamage(), aurEff->GetAmount()) / sSpellMgr->AssertSpellInfo(SPELL_WARRIOR_TRAUMA_EFFECT, GetCastDifficulty())->GetEffect(EFFECT_0).GetPeriodicTickCount();
        CastSpellExtraArgs args(TRIGGERED_FULL_MASK);
        args.AddSpellMod(SPELLVALUE_BASE_POINT0, damage);
        GetCaster()->CastSpell(target, SPELL_WARRIOR_TRAUMA_EFFECT, args);
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_warr_trauma::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 28845 - Cheat Death
class spell_warr_t3_prot_8p_bonus : public AuraScript
{
    bool CheckProc(ProcEventInfo& eventInfo)
    {
        if (eventInfo.GetActionTarget()->HealthBelowPct(20))
            return true;

        DamageInfo* damageInfo = eventInfo.GetDamageInfo();
        if (damageInfo && damageInfo->GetDamage())
            if (GetTarget()->HealthBelowPctDamaged(20, damageInfo->GetDamage()))
                return true;

        return false;
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_warr_t3_prot_8p_bonus::CheckProc);
    }
};

// 389603 - Unbridled Ferocity
class spell_warr_unbridled_ferocity : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ SPELL_WARRIOR_RECKLESSNESS })
            && ValidateSpellEffect({ { spellInfo->Id, EFFECT_1 } })
            && spellInfo->GetEffect(EFFECT_0).IsAura(SPELL_AURA_DUMMY)
            && spellInfo->GetEffect(EFFECT_1).IsAura(SPELL_AURA_DUMMY);
    }

    void HandleProc(ProcEventInfo& /*eventInfo*/) const
    {
        int32 durationMs = GetEffect(EFFECT_1)->GetAmountAsInt();

        GetTarget()->CastSpell(nullptr, SPELL_WARRIOR_RECKLESSNESS, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR | TRIGGERED_IGNORE_SPELL_AND_CATEGORY_CD,
            .SpellValueOverrides = { { SPELLVALUE_DURATION, durationMs } }
        });
    }

    bool CheckProc(ProcEventInfo& /*eventInfo*/) const
    {
        return roll_chance(GetEffect(EFFECT_0)->GetAmount());
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_warr_unbridled_ferocity::CheckProc);
        OnProc += AuraProcFn(spell_warr_unbridled_ferocity::HandleProc);
    }
};

// 383885 - Vicious Contempt (attached to 23881 - Bloodthirst)
// 383885 - Vicious Contempt (attached to 335096 - Bloodbath)
class spell_warr_vicious_contempt : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_WARRIOR_VICIOUS_CONTEMPT, EFFECT_0 } });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_WARRIOR_VICIOUS_CONTEMPT);
    }

    void CalculateDamage(SpellEffectInfo const& /*spellEffectInfo*/, Unit const* victim, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
    {
        if (!victim->HasAuraState(AURA_STATE_WOUNDED_35_PERCENT))
            return;

        if (AuraEffect const* aurEff = GetCaster()->GetAuraEffect(SPELL_WARRIOR_VICIOUS_CONTEMPT, EFFECT_0))
            AddPct(pctMod, aurEff->GetAmount());
    }

    void Register() override
    {
        CalcDamage += SpellCalcDamageFn(spell_warr_vicious_contempt::CalculateDamage);
    }
};

// 32215 - Victorious State
class spell_warr_victorious_state : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARRIOR_IMPENDING_VICTORY });
    }

    void HandleOnProc(AuraEffect* /*aurEff*/, ProcEventInfo& procInfo)
    {
        if (procInfo.GetActor()->GetTypeId() == TYPEID_PLAYER && procInfo.GetActor()->ToPlayer()->GetPrimarySpecialization() == ChrSpecialization::WarriorFury)
            PreventDefaultAction();

        procInfo.GetActor()->GetSpellHistory()->ResetCooldown(SPELL_WARRIOR_IMPENDING_VICTORY, true);
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_warr_victorious_state::HandleOnProc, EFFECT_0, SPELL_AURA_PROC_TRIGGER_SPELL);
    }
};

// 34428 - Victory Rush
class spell_warr_victory_rush : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo
        ({
            SPELL_WARRIOR_VICTORIOUS,
            SPELL_WARRIOR_VICTORY_RUSH_HEAL
        });
    }

    void HandleHeal()
    {
        Unit* caster = GetCaster();
        caster->CastSpell(caster, SPELL_WARRIOR_VICTORY_RUSH_HEAL, true);
        caster->RemoveAurasDueToSpell(SPELL_WARRIOR_VICTORIOUS);
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_warr_victory_rush::HandleHeal);
    }
};

// 21977 - Warrior's Wrath
class spell_warr_warriors_wrath : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARRIOR_WARRIORS_WRATH });
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        GetCaster()->CastSpell(GetCaster(), SPELL_WARRIOR_WARRIORS_WRATH, true);
    }

    void Register() override
    {
        OnEffectHit += SpellEffectFn(spell_warr_warriors_wrath::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 394354 - Wrecking Throw (triggered by 384110)
// Effect 0 only wears down absorb shields (SpellEffectAttributes::DamageOnlyAbsorbShields), raised by effect 2's percent; effect 1 is the plain hit.
class spell_warr_wrecking_throw : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_2 } })
            && spellInfo->GetEffect(EFFECT_0).EffectAttributes.HasFlag(SpellEffectAttributes::DamageOnlyAbsorbShields);
    }

    void CalculateShieldDamage(SpellEffectInfo const& spellEffectInfo, Unit const* victim, int32& damage, int32& flatMod, float& pctMod) const
    {
        if (!spellEffectInfo.EffectAttributes.HasFlag(SpellEffectAttributes::DamageOnlyAbsorbShields))
            return;

        float shield = 0.0f;
        for (AuraEffect const* absorb : victim->GetAuraEffectsByType(SPELL_AURA_SCHOOL_ABSORB))
            if (absorb->GetMiscValue() & GetSpellInfo()->GetSchoolMask())
                shield += float(std::max<SpellEffectValue>(absorb->GetAmount(), 0));

        AddPct(pctMod, GetEffectInfo(EFFECT_2).CalcValue(GetCaster()));
        if (float const strike = float(damage + flatMod) * pctMod; strike > shield)
            pctMod *= shield / strike;
    }

    void Register() override
    {
        CalcDamage += SpellCalcDamageFn(spell_warr_wrecking_throw::CalculateShieldDamage);
    }
};

namespace WarriorClassSet121
{
    enum Spells : uint32
    {
        ARMS_2PC             = 1296643,
        ARMS_4PC             = 1296644,
        FURY_2PC             = 1296645,
        FURY_4PC             = 1296646,
        PROT_2PC             = 1296647,
        PROT_4PC             = 1296648,
        CONCUSSIVE_SLAM      = 1300660,
        WINDING_UP           = 1300670,
        VENGEFUL_SHIELD      = 1300681,
        BLOODY_REBUKE        = 1300690,
        REVENGE_FREE         = 5302,
    };

    // A Revenge the Revenge! buff 5302 made free: the buff is one of the spell's applied modifiers.
    inline bool IsFreeRevenge(Spell const* spell)
    {
        for (Aura const* mod : spell->m_appliedMods)
            if (mod->GetId() == REVENGE_FREE)
                return true;
        return false;
    }
}

// 1464 - Slam, 1269383 - Heroic Strike: Warrior Arms 12.1 Class Set 2pc 1296643 - Slam also deals Concussive Slam 1300660 to enemies
// around its target; Heroic Strike's, the upgraded Slam, comes HeroicStrikeDelay after the strike, with the Winding Up 1300670 bonus
// that strike has and spends.
class spell_warr_arms_12_1_class_set_2pc_slam : public SpellScript
{
    static constexpr uint32 HeroicStrike = 1269383;
    static constexpr uint32 WindingUp = 1300670;
    static constexpr Milliseconds HeroicStrikeDelay = 350ms;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ WarriorClassSet121::ARMS_2PC, WarriorClassSet121::CONCUSSIVE_SLAM });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(WarriorClassSet121::ARMS_2PC);
    }

    // Once per Slam: the extra target Sweeping Strikes adds is no Slam of its own.
    void HandleHit(SpellEffIndex /*effIndex*/) const
    {
        if (GetHitUnit() != GetExplTargetUnit())
            return;
        Unit* caster = GetCaster();
        if (GetSpellInfo()->Id == HeroicStrike)
        {
            AuraEffect const* windingUp = caster->GetAuraEffect(WindingUp, EFFECT_0);
            float const bonusPct = windingUp ? float(windingUp->GetAmount()) : 0.0f;
            caster->m_Events.AddEventAtOffset([caster, target = GetHitUnit()->GetGUID(), bonusPct]()
            {
                if (Unit* victim = ObjectAccessor::GetUnit(*caster, target); victim && caster->IsAlive())
                    caster->CastSpell(victim, WarriorClassSet121::CONCUSSIVE_SLAM, CastSpellExtraArgs(TRIGGERED_FULL_MASK).SetCustomArg(bonusPct));
            }, HeroicStrikeDelay);
        }
        else
            caster->CastSpell(GetHitUnit(), WarriorClassSet121::CONCUSSIVE_SLAM, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_FULL_MASK,
                .TriggeringSpell = GetSpell()
            });
        TC_LOG_DEBUG("spells.warrior", "Arms 12.1 2pc: {} spell {} -> Concussive Slam {} at {}", caster->GetName(), GetSpellInfo()->Id,
            uint32(WarriorClassSet121::CONCUSSIVE_SLAM), GetHitUnit()->GetName());
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_warr_arms_12_1_class_set_2pc_slam::HandleHit, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 1300660 - Concussive Slam: the slammed creature is not struck. The cast's argument is the percent bonus of the strike it follows.
class spell_warr_arms_12_1_class_set_2pc_concussive_slam : public SpellScript
{
    void CalculateDamage(SpellEffectInfo const& /*effectInfo*/, Unit const* /*victim*/, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
    {
        if (float const* bonusPct = std::any_cast<float>(&GetSpell()->m_customArg))
            AddPct(pctMod, *bonusPct);
    }

    void FilterTargets(std::list<WorldObject*>& targets) const
    {
        targets.remove(GetExplTargetUnit());
    }

    void Register() override
    {
        CalcDamage += SpellCalcDamageFn(spell_warr_arms_12_1_class_set_2pc_concussive_slam::CalculateDamage);
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_warr_arms_12_1_class_set_2pc_concussive_slam::FilterTargets, EFFECT_0, TARGET_UNIT_DEST_AREA_ENEMY);
    }
};

// 1300670 - Winding Up (Warrior Arms 12.1 Class Set 4pc), 1300681 - Vengeful Shield (Warrior Protection 12.1 Class Set 2pc): a
// stacking damage modifier with no charges that the next Slam (Heroic Strike) or Shield Slam spends whole. The proc is the spell the
// modifier applied to (spell_proc: PROC_ATTR_REQ_SPELLMOD); Concussive Slam, which shares Slam's class flag, leaves it in place.
class spell_warr_12_1_class_set_spent_buff : public AuraScript
{
    bool CheckProc(ProcEventInfo& eventInfo) const
    {
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        return spellInfo && spellInfo->Id != WarriorClassSet121::CONCUSSIVE_SLAM;
    }

    void HandleProc(ProcEventInfo& eventInfo)
    {
        PreventDefaultAction();
        TC_LOG_DEBUG("spells.warrior", "12.1 class set: {} spell {} spends {} ({} stacks)", GetTarget()->GetName(),
            eventInfo.GetSpellInfo()->Id, GetId(), uint32(GetStackAmount()));
        Remove();
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_warr_12_1_class_set_spent_buff::CheckProc);
        OnProc += AuraProcFn(spell_warr_12_1_class_set_spent_buff::HandleProc);
    }
};

// 85288 - Raging Blow, 335097 - Crushing Blow: Warrior Fury 12.1 Class Set 2pc 1296645 - during Recklessness each one extends it
// by effect 1 ms, up to effect 1 x effect 2 ms in total.
class spell_warr_fury_12_1_class_set_2pc : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { WarriorClassSet121::FURY_2PC, EFFECT_2 } }) && ValidateSpellInfo({ SPELL_WARRIOR_RECKLESSNESS });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(WarriorClassSet121::FURY_2PC);
    }

    void HandleAfterCast() const
    {
        Unit* caster = GetCaster();
        AuraEffect const* step = caster->GetAuraEffect(WarriorClassSet121::FURY_2PC, EFFECT_1);
        AuraEffect const* times = caster->GetAuraEffect(WarriorClassSet121::FURY_2PC, EFFECT_2);
        Aura* recklessness = caster->GetAura(SPELL_WARRIOR_RECKLESSNESS);
        if (!step || !times || !recklessness)
            return;
        int32 const cap = step->GetAmountAsInt() * times->GetAmountAsInt();
        int32 const extended = recklessness->GetMaxDuration() - recklessness->CalcMaxDuration();
        int32 const add = std::min(step->GetAmountAsInt(), cap - extended);
        if (add <= 0)
            return;
        recklessness->SetMaxDuration(recklessness->GetMaxDuration() + add);
        recklessness->SetDuration(recklessness->GetDuration() + add);
        TC_LOG_DEBUG("spells.warrior", "Fury 12.1 2pc: {} spell {} extends Recklessness by {} ms ({} of {} ms)", caster->GetName(),
            GetSpellInfo()->Id, add, extended + add, cap);
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_warr_fury_12_1_class_set_2pc::HandleAfterCast);
    }
};

// 23881 - Bloodthirst, 335096 - Bloodbath: Warrior Fury 12.1 Class Set 4pc 1296646 - during Recklessness each one raises
// Recklessness's critical strike chance (its effect 3) by effect 1 percent, up to effect 1 x effect 2 percent.
class spell_warr_fury_12_1_class_set_4pc : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { WarriorClassSet121::FURY_4PC, EFFECT_2 }, { SPELL_WARRIOR_RECKLESSNESS, EFFECT_3 } });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(WarriorClassSet121::FURY_4PC);
    }

    void HandleAfterCast() const
    {
        Unit* caster = GetCaster();
        AuraEffect const* step = caster->GetAuraEffect(WarriorClassSet121::FURY_4PC, EFFECT_1);
        AuraEffect const* times = caster->GetAuraEffect(WarriorClassSet121::FURY_4PC, EFFECT_2);
        AuraEffect* crit = caster->GetAuraEffect(SPELL_WARRIOR_RECKLESSNESS, EFFECT_3);
        if (!step || !times || !crit)
            return;
        int32 const base = int32(crit->GetBaseAmount());
        int32 const cap = base + step->GetAmountAsInt() * times->GetAmountAsInt();
        int32 const now = crit->GetAmountAsInt();
        if (now >= cap)
            return;
        crit->ChangeAmount(std::min(cap, now + step->GetAmountAsInt()));
        TC_LOG_DEBUG("spells.warrior", "Fury 12.1 4pc: {} spell {} raises Recklessness critical strike chance {} -> {} (cap {})",
            caster->GetName(), GetSpellInfo()->Id, now, crit->GetAmountAsInt(), cap);
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_warr_fury_12_1_class_set_4pc::HandleAfterCast);
    }
};

// 6572 - Revenge: a free Revenge (the Revenge! buff spent) - Warrior Protection 12.1 Class Set 2pc 1296647 grants Vengeful Shield
// 1300681 (the next Shield Slam), and 4pc 1296648 bleeds every target it hits with Bloody Rebuke 1300690.
class spell_warr_protection_12_1_class_set_revenge : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ WarriorClassSet121::VENGEFUL_SHIELD, WarriorClassSet121::BLOODY_REBUKE });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(WarriorClassSet121::PROT_2PC) || GetCaster()->HasAura(WarriorClassSet121::PROT_4PC);
    }

    void HandleAfterCast() const
    {
        Unit* caster = GetCaster();
        if (!caster->HasAura(WarriorClassSet121::PROT_2PC) || !WarriorClassSet121::IsFreeRevenge(GetSpell()))
            return;
        caster->CastSpell(caster, WarriorClassSet121::VENGEFUL_SHIELD, CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK });
        TC_LOG_DEBUG("spells.warrior", "Protection 12.1 2pc: {} free Revenge -> Vengeful Shield {}", caster->GetName(),
            uint32(WarriorClassSet121::VENGEFUL_SHIELD));
    }

    void HandleHit(SpellEffIndex /*effIndex*/) const
    {
        Unit* caster = GetCaster();
        if (!caster->HasAura(WarriorClassSet121::PROT_4PC) || !WarriorClassSet121::IsFreeRevenge(GetSpell()))
            return;
        caster->CastSpell(GetHitUnit(), WarriorClassSet121::BLOODY_REBUKE, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringSpell = GetSpell()
        });
        TC_LOG_DEBUG("spells.warrior", "Protection 12.1 4pc: {} free Revenge -> Bloody Rebuke {} on {}", caster->GetName(),
            uint32(WarriorClassSet121::BLOODY_REBUKE), GetHitUnit()->GetName());
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_warr_protection_12_1_class_set_revenge::HandleAfterCast);
        OnEffectHitTarget += SpellEffectFn(spell_warr_protection_12_1_class_set_revenge::HandleHit, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 156287 - Ravager (damage): Warrior Protection 12.1 Class Set 4pc 1296648 - every target Ravager hits bleeds with Bloody Rebuke
// 1300690.
class spell_warr_protection_12_1_class_set_ravager : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ WarriorClassSet121::BLOODY_REBUKE });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(WarriorClassSet121::PROT_4PC);
    }

    void HandleHit(SpellEffIndex /*effIndex*/) const
    {
        GetCaster()->CastSpell(GetHitUnit(), WarriorClassSet121::BLOODY_REBUKE, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringSpell = GetSpell()
        });
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_warr_protection_12_1_class_set_ravager::HandleHit, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 1269314 - Master of Warfare: a Mortal Strike 12294 (Unhinged's too), Overpower 7384, Execute (once, with its damage 260798) or
// pressed Slam 1464 upgrades Slam to Heroic Strike (1269391) by chance, never while the upgrade is up. Heroic Strike itself, which
// has already spent the upgrade when it hits, Bladestorm and Fervor of Battle's Slam do not roll. The aura's `spell_proc` row lets
// Unhinged's triggered Mortal Strikes reach the check.
// One use rolls once, on its own target: a second enemy it strikes (Sweeping Strikes) does not roll. The chance is not in
// the spell data (ProcChance 101): Warcraft Logs shows a pseudo-random distribution averaging 20% a use (5.57% times the uses
// since the last upgrade).
class spell_warr_master_of_warfare : public AuraScript
{
    static constexpr uint32 UPGRADE = 1269391;
    static constexpr uint32 EXECUTE_DAMAGE = 260798;
    static constexpr uint32 MORTAL_STRIKE = 12294;
    static constexpr uint32 OVERPOWER = 7384;
    static constexpr uint32 SLAM = 1464;
    static constexpr float CHANCE_STEP = 5.57f;

    bool CheckProc(ProcEventInfo& eventInfo)
    {
        Spell const* procSpell = eventInfo.GetProcSpell();
        if (!procSpell || GetTarget()->HasAura(UPGRADE))
            return false;
        uint32 const procId = procSpell->GetSpellInfo()->Id;
        if (procId != EXECUTE_DAMAGE && procId != MORTAL_STRIKE && (procSpell->IsTriggered() || (procId != OVERPOWER && procId != SLAM)))
            return false;
        if (Unit const* const aimed = procSpell->m_targets.GetUnitTarget(); aimed && aimed != eventInfo.GetActionTarget())
            return false;
        ++_attempts;
        if (!roll_chance(std::min(100.0f, CHANCE_STEP * _attempts)))
            return false;
        TC_LOG_DEBUG("spells.warrior", "Master of Warfare: {} spell {} upgrades Slam after {} attempts", GetTarget()->GetName(),
            procSpell->GetSpellInfo()->Id, _attempts);
        _attempts = 0;
        return true;
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_warr_master_of_warfare::CheckProc);
    }

    int32 _attempts = 0;
};

// 1269394 - Master of Warfare, the stack each Heroic Strike applies. Effects 1 (Mortal Strike, Cleave and Overpower damage)
// and 2 (their critical strike damage) carry 0 in the spell data; the talent 1269306 holds the value per stack in its effects
// 0 and 1 in tenths of a percent (the tooltip's ${$s1/10}.1%). Without the talent the stack keeps only its armor penetration.
class spell_warr_master_of_warfare_stack : public AuraScript
{
    static constexpr uint32 STACK_BONUS_TALENT = 1269306;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { STACK_BONUS_TALENT, EFFECT_1 } });
    }

    template <SpellEffIndex TalentEffect>
    static void CalcAmount(AuraScript const& script, AuraEffect const* /*aurEff*/, SpellEffectValue& amount, bool& /*canBeRecalculated*/)
    {
        Unit const* owner = script.GetUnitOwner();
        if (AuraEffect const* talent = owner ? owner->GetAuraEffect(STACK_BONUS_TALENT, TalentEffect) : nullptr)
            amount = talent->GetAmount() / 10.0;
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_warr_master_of_warfare_stack::CalcAmount<EFFECT_0>, EFFECT_1, SPELL_AURA_ADD_PCT_MODIFIER);
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_warr_master_of_warfare_stack::CalcAmount<EFFECT_1>, EFFECT_2, SPELL_AURA_ADD_PCT_MODIFIER);
    }
};

// 772 - Rend, 845 - Cleave, 12294 - Mortal Strike: the Rend bleed 388539. Rend's own spell data carries only its instant
// damage. Cleave inflicts Rend on every target it hits when the warrior knows Rend; with Bloodletting 383154 Mortal Strike
// inflicts it on a target below the talent's effect 2 health percent.
class spell_warr_rend_bleed : public SpellScript
{
    static constexpr uint32 BLOODLETTING = 383154;
    static constexpr uint32 MORTAL_STRIKE = 12294;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARRIOR_REND, SPELL_WARRIOR_REND_AURA }) && ValidateSpellEffect({ { BLOODLETTING, EFFECT_2 } });
    }

    bool Load() override
    {
        Unit* caster = GetCaster();
        switch (GetSpellInfo()->Id)
        {
            case SPELL_WARRIOR_REND:
                return true;
            case MORTAL_STRIKE:
                return caster->HasSpell(SPELL_WARRIOR_REND) && caster->HasAuraEffect(BLOODLETTING, EFFECT_2);
            default:
                return caster->HasSpell(SPELL_WARRIOR_REND);
        }
    }

    void HandleRend(SpellEffIndex /*effIndex*/) const
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        if (GetSpellInfo()->Id == MORTAL_STRIKE)
        {
            AuraEffect const* bloodletting = caster->GetAuraEffect(BLOODLETTING, EFFECT_2);
            if (!bloodletting || !target->HealthBelowPct(int32(bloodletting->GetAmount())))
                return;
        }

        caster->CastSpell(target, SPELL_WARRIOR_REND_AURA, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell()
        });
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_warr_rend_bleed::HandleRend, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// Slayer's Dominance (444767, Slayer keystone): "Your attacks against your primary target have a $?c1[$s2][$s1]% chance to
// overwhelm their defenses and trigger a Slayer's Strike." Effect 0 is a proc trigger aura with no trigger spell whose amount
// is the chance per ability for Fury and Protection (15); effect 1 is Arms' chance (25). The proc flags are melee and harmful
// abilities; only an ability the warrior uses on its victim rolls, and the roll triggers Slayer's Strike 445579, which applies
// Executioner itself.
enum WarriorSlayersDominance
{
    SPELL_WARRIOR_SLAYERS_STRIKE                    = 445579,
    SPELL_WARRIOR_IMMINENT_DEMISE_TALENT            = 444769,
    SPELL_WARRIOR_IMMINENT_DEMISE_BUFF              = 445606,
    SPELL_WARRIOR_REAP_THE_STORM_TALENT             = 444775,
    SPELL_WARRIOR_REAP_THE_STORM_DAMAGE             = 446005,
    SPELL_WARRIOR_UNRELENTING_ONSLAUGHT             = 444780,
    SPELL_WARRIOR_EXECUTIONER                       = 445584,
    SPELL_WARRIOR_BLADESTORM_SLAYER                 = 446035,
    SPELL_WARRIOR_OVERWHELMING_BLADES               = 444772,
    SPELL_WARRIOR_OVERWHELMED                       = 445836,
    SPELL_WARRIOR_CLEAVE                            = 845
};

// 444775 - Reap the Storm: "When Cleave hits $s2 or more targets you have a $s3% chance to unleash a flurry of steel"
// (Arms; Fury's Rampage rolls $s4). Its effects are dummies: Cleave (spell_warr_cleave_reap_the_storm) and Sudden Death
// with Imminent Demise (spell_warr_sudden_death_spent) trigger 446005. Both share the aura's own proc recovery (500 ms) as
// one internal cooldown, as SimulationCraft's reap_the_storm_icd; the aura never procs by itself.
class spell_warr_reap_the_storm : public AuraScript
{
    bool CheckProc(ProcEventInfo& /*eventInfo*/)
    {
        return false;
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_warr_reap_the_storm::CheckProc);
    }

public:
    bool TryStart()
    {
        TimePoint const now = GameTime::Now();
        if (now < _ready)
            return false;
        _ready = now + Milliseconds(std::max<uint32>(GetSpellInfo()->ProcCooldown, 500));
        return true;
    }

private:
    TimePoint _ready = TimePoint::min();
};

// Whether a Reap the Storm trigger may fire now (the shared internal cooldown), starting the cooldown when it may.
static bool TryReapTheStorm(Unit* warrior)
{
    Aura* talent = warrior->GetAura(SPELL_WARRIOR_REAP_THE_STORM_TALENT);
    if (!talent)
        return false;
    spell_warr_reap_the_storm* script = talent->GetScript<spell_warr_reap_the_storm>();
    return !script || script->TryStart();
}

// 444767 - Slayer's Dominance
class spell_warr_slayers_dominance : public AuraScript
{
    static constexpr uint32 ExecuteCast = 163201;
    static constexpr uint32 ExecuteMassacreCast = 281000;
    static constexpr uint32 ExecuteDamage = 260798;
    static constexpr uint32 MortalStrike = 12294;

    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ SPELL_WARRIOR_SLAYERS_STRIKE }) && ValidateSpellEffect({ { spellInfo->Id, EFFECT_1 } });
    }

    static bool IsCleave(ProcEventInfo const& eventInfo)
    {
        Spell const* const procSpell = eventInfo.GetProcSpell();
        return procSpell && procSpell->GetSpellInfo()->Id == SPELL_WARRIOR_CLEAVE;
    }

    // The target of a Slayer's Strike rolled on \a target. After a Cleave: the warrior's victim within the Cleave's reach
    // ("your primary target"), whichever enemy the roll was on, as in Warcraft Logs, else the enemy rolled on. After any other
    // ability: its target in melee reach, else the warrior's victim in melee reach, else the nearest enemy attacking the
    // warrior in melee reach, else none.
    static Unit* StrikeTarget(Unit* actor, Unit* target, bool cleave)
    {
        if (cleave)
        {
            constexpr float CLEAVE_YARDS = 8.0f;
            Unit* const primary = actor->GetVictim();
            if (primary && primary->IsAlive() && actor->IsValidAttackTarget(primary) && actor->IsWithinCombatRange(primary, CLEAVE_YARDS))
                return primary;
            return target && target->IsAlive() ? target : nullptr;
        }
        if (target && target->IsAlive() && actor->IsWithinMeleeRange(target))
            return target;
        Unit* const victim = actor->GetVictim();
        if (victim && victim != target && victim->IsAlive() && actor->IsValidAttackTarget(victim) && actor->IsWithinMeleeRange(victim))
            return victim;
        Unit* nearest = nullptr;
        for (Unit* const attacker : actor->getAttackers())
            if (attacker != target && attacker->IsAlive() && actor->IsValidAttackTarget(attacker) && actor->IsWithinMeleeRange(attacker)
                && (!nearest || actor->GetExactDistSq(attacker) < actor->GetExactDistSq(nearest)))
                nearest = attacker;
        return nearest;
    }

    // Checked for the whole aura: effect 1 is a dummy, and its proc alone would start the proc cooldown.
    // Cleave rolls for each enemy it hits (SimulationCraft cleave_t proc_slayers_strike_per_target); the first success starts
    // the 500 ms proc cooldown (SpellAuraOptions ProcCategoryRecovery), so one Cleave triggers at most one Slayer's Strike.
    bool CheckProc(ProcEventInfo& eventInfo)
    {
        Unit* actor = eventInfo.GetActor();
        Unit* target = eventInfo.GetActionTarget();
        Spell const* procSpell = eventInfo.GetProcSpell();
        bool const cleave = IsCleave(eventInfo);
        if (!actor || !target || target == actor || (!cleave && target != actor->GetVictim()))
            return false;
        // A victim another ability reached from range does not roll: Slayer's Strike is a melee-range strike (RangeIndex 2).
        // Every Cleave target rolls, wherever the Cleave reached it (its cone reaches 8 yd), as in Warcraft Logs.
        if (!StrikeTarget(actor, target, cleave))
            return false;

        // One roll per ability used: the strikes an ability triggers (Raging Blow's and Crushing Blow's two hands,
        // Rampage's four strikes, Odyn's Fury's hits, Fervor of Battle's Slam) are triggered spells and do not roll again.
        // Execute's damage 260798 (the cast 163201 / 281000 only triggers it) and Unhinged's Mortal Strikes roll although they
        // are triggered; the aura's `spell_proc` row lets a triggered spell reach this check.
        if (!procSpell)
            return false;
        uint32 const procId = procSpell->GetSpellInfo()->Id;
        if (procId == ExecuteCast || procId == ExecuteMassacreCast)
            return false;
        if (procSpell->IsTriggered() && procId != ExecuteDamage && procId != MortalStrike)
            return false;

        Player const* player = actor->ToPlayer();
        bool const arms = player && player->GetPrimarySpecialization() == ChrSpecialization::WarriorArms;
        AuraEffect const* chance = GetEffect(arms ? EFFECT_1 : EFFECT_0);
        // Pseudo-random: the chance grows with the rolls since the last strike and averages the talent's percent.
        bool const procs = chance && roll_chance(float(chance->GetAmount()), _rng);
        if (cleave)
            TC_LOG_DEBUG("spells.warrior", "Slayer's Dominance 444767: {} Cleave roll on {}{} -> {}", actor->GetName(), target->GetName(),
                target == actor->GetVictim() ? " (victim)" : "", procs ? "Slayer's Strike" : "no");
        return procs;
    }

    void HandleProc(AuraEffect const* /*aurEff*/, ProcEventInfo& eventInfo)
    {
        PreventDefaultAction();

        Unit* caster = eventInfo.GetActor();
        bool const cleave = IsCleave(eventInfo);
        Unit* const strikeTarget = StrikeTarget(caster, eventInfo.GetActionTarget(), cleave);
        if (!strikeTarget)
            return;
        SpellCastResult const result = caster->CastSpell(strikeTarget, SPELL_WARRIOR_SLAYERS_STRIKE, CastSpellExtraArgsInit{
            .TriggerFlags = TriggerCastFlags(TRIGGERED_FULL_MASK | (cleave ? TRIGGERED_IGNORE_RANGE : TRIGGERED_NONE)),
            .TriggeringSpell = eventInfo.GetProcSpell()
        });
        if (result != SPELL_CAST_OK)
            TC_LOG_DEBUG("spells.warrior", "Slayer's Dominance 444767: {} Slayer's Strike at {} failed ({}, {:.1f} yd)", caster->GetName(),
                strikeTarget->GetName(), uint32(result), caster->GetDistance(strikeTarget));

        // Imminent Demise 444769: every EFFECT_0 (3) Slayer's Strikes grant Sudden Death, when the warrior has Sudden Death.
        if (AuraEffect const* imminentDemise = caster->GetAuraEffect(SPELL_WARRIOR_IMMINENT_DEMISE_TALENT, EFFECT_0))
        {
            if (!caster->HasAura(SPELL_WARRIOR_SUDDEN_DEATH))
                return;
            if (++_slayersStrikes < std::max(1, imminentDemise->GetAmountAsInt()))
                return;
            _slayersStrikes = 0;
            caster->CastSpell(caster, SPELL_WARRIOR_SUDDEN_DEATH_BUFF, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_FULL_MASK,
                .TriggeringSpell = eventInfo.GetProcSpell()
            });
        }
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_warr_slayers_dominance::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_warr_slayers_dominance::HandleProc, EFFECT_0, SPELL_AURA_PROC_TRIGGER_SPELL);
    }

    int32 _slayersStrikes = 0;
    PseudoRandomDistributionState _rng;
};

// Overwhelmed 445836: "Taking $w1% more damage from $@auracaster", one percent per stack (CumulativeAura 5). Each new
// application adds `stacks` stacks to the warrior's own debuff and refreshes its duration.
static void ApplyOverwhelmed(Unit* warrior, Unit* target, int32 stacks)
{
    Aura* const existing = target->GetAura(SPELL_WARRIOR_OVERWHELMED, warrior->GetGUID());
    if (existing)
    {
        existing->ModStackAmount(stacks);
        return;
    }
    warrior->CastSpell(target, SPELL_WARRIOR_OVERWHELMED, CastSpellExtraArgsInit{
        .TriggerFlags = TRIGGERED_FULL_MASK,
        .SpellValueOverrides = { { SPELLVALUE_AURA_STACK, stacks } }
    });
}

// 52437 - Sudden Death (buff), spent by Execute
// Imminent Demise 444769: each use adds a stack of 445606 (the next Bladestorm strikes once more) and has an EFFECT_1 % chance
// to trigger Reap the Storm 446005 (EFFECT_2 % effectiveness). Unrelenting Onslaught 444780: each use reduces Bladestorm's
// cooldown by EFFECT_0 seconds per stack of Executioner 445584 and applies EFFECT_1 stacks of Overwhelmed 445836 per stack of
// Executioner to the primary target.
class spell_warr_sudden_death_spent : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_WARRIOR_IMMINENT_DEMISE_TALENT, EFFECT_2 }, { SPELL_WARRIOR_UNRELENTING_ONSLAUGHT, EFFECT_1 } })
            && ValidateSpellInfo({ SPELL_WARRIOR_IMMINENT_DEMISE_BUFF, SPELL_WARRIOR_REAP_THE_STORM_TALENT, SPELL_WARRIOR_REAP_THE_STORM_DAMAGE,
                SPELL_WARRIOR_EXECUTIONER, SPELL_WARRIOR_BLADESTORM_SLAYER, SPELL_WARRIOR_BLADESTORM, SPELL_WARRIOR_OVERWHELMED });
    }

    void HandleProc(ProcEventInfo& eventInfo) const
    {
        Unit* warrior = GetTarget();
        if (warrior->HasAura(SPELL_WARRIOR_IMMINENT_DEMISE_TALENT))
        {
            warrior->CastSpell(warrior, SPELL_WARRIOR_IMMINENT_DEMISE_BUFF, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_FULL_MASK
            });
            AuraEffect const* chance = warrior->GetAuraEffect(SPELL_WARRIOR_IMMINENT_DEMISE_TALENT, EFFECT_1);
            AuraEffect const* effectiveness = warrior->GetAuraEffect(SPELL_WARRIOR_IMMINENT_DEMISE_TALENT, EFFECT_2);
            if (warrior->HasAura(SPELL_WARRIOR_REAP_THE_STORM_TALENT) && chance && effectiveness && roll_chance(chance->GetAmountAsInt())
                && TryReapTheStorm(warrior))
            {
                TC_LOG_DEBUG("spells.warrior", "Reap the Storm 446005: {} Sudden Death Execute", warrior->GetName());
                CastSpellExtraArgs args(TRIGGERED_FULL_MASK);
                args.SetTriggeringSpell(eventInfo.GetProcSpell());
                if (effectiveness->GetAmountAsInt() != 100)
                    args.AddSpellBP0(CalculatePct(sSpellMgr->AssertSpellInfo(SPELL_WARRIOR_REAP_THE_STORM_DAMAGE,
                        GetCastDifficulty())->GetEffect(EFFECT_0).CalcValue(warrior), effectiveness->GetAmount()));
                warrior->CastSpell(warrior, SPELL_WARRIOR_REAP_THE_STORM_DAMAGE, args);
            }
        }

        if (AuraEffect const* onslaught = warrior->GetAuraEffect(SPELL_WARRIOR_UNRELENTING_ONSLAUGHT, EFFECT_0))
            if (Aura const* executioner = warrior->GetAura(SPELL_WARRIOR_EXECUTIONER))
            {
                Milliseconds const reduction = Seconds(onslaught->GetAmountAsInt() * executioner->GetStackAmount());
                for (uint32 bladestorm : { uint32(SPELL_WARRIOR_BLADESTORM_SLAYER), uint32(SPELL_WARRIOR_BLADESTORM) })
                {
                    SpellInfo const* info = sSpellMgr->AssertSpellInfo(bladestorm, GetCastDifficulty());
                    int64 const before = duration_cast<Milliseconds>(warrior->GetSpellHistory()->GetRemainingCooldown(info)).count();
                    // Bladestorm carries both a 90 s recovery time and the charge category 2270 (one charge): a cast starts the
                    // spell cooldown and spends the charge, so the cut goes to both (ModifyCooldown).
                    warrior->GetSpellHistory()->ModifyCooldown(info, -reduction);
                    TC_LOG_DEBUG("spells.warrior", "Unrelenting Onslaught: {} spell {} Executioner {} cuts {} by {} ms: {} -> {} ms (charge category {})",
                        warrior->GetName(), eventInfo.GetSpellInfo() ? int32(eventInfo.GetSpellInfo()->Id) : 0, int32(executioner->GetStackAmount()),
                        bladestorm, reduction.count(), before,
                        duration_cast<Milliseconds>(warrior->GetSpellHistory()->GetRemainingCooldown(info)).count(), info->ChargeCategoryId);
                }

                // Effect 1: Overwhelmed 445836 stacks on the primary target per stack of Executioner.
                Unit* target = eventInfo.GetActionTarget();
                int32 const stacks = warrior->GetAuraEffect(SPELL_WARRIOR_UNRELENTING_ONSLAUGHT, EFFECT_1)->GetAmountAsInt() * executioner->GetStackAmount();
                if (target && target != warrior && stacks > 0)
                    ApplyOverwhelmed(warrior, target, stacks);
            }
    }

    void Register() override
    {
        AfterProc += AuraProcFn(spell_warr_sudden_death_spent::HandleProc);
    }
};

// Lightning Strikes (434969, Mountain Thane keystone): "Damaging enemies with Thunder Clap, Revenge, or Raging Blow or Execute
// has a chance to also strike one with a lightning bolt." Thunder Blast (435222) is the Thunder Clap a Thunder Blast charge turns
// Thunder Clap into, so it strikes too. Effect 0 is a dummy carrying the chance (25); effect 1 the percent
// by which the chance is raised during Avatar (30). The spell has no proc data of its own, so spell_proc gives it a full chance and the melee
// ability damage flags and the script keeps the four spells.
enum WarriorLightningStrikes
{
    SPELL_WARRIOR_LIGHTNING_STRIKE                  = 435791,
    SPELL_WARRIOR_THUNDER_CLAP                      = 6343,
    SPELL_WARRIOR_THUNDER_BLAST_DAMAGE              = 435222,
    SPELL_WARRIOR_REVENGE                           = 6572,
    SPELL_WARRIOR_RAGING_BLOW                       = 85288,
    SPELL_WARRIOR_EXECUTE_ARMS_PROTECTION           = 163201,
    SPELL_WARRIOR_EXECUTE_FURY                      = 280849
};

// 434969 - Lightning Strikes
class spell_warr_lightning_strikes : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ SPELL_WARRIOR_LIGHTNING_STRIKE, SPELL_WARRIOR_AVATAR })
            && ValidateSpellEffect({ { spellInfo->Id, EFFECT_1 } });
    }

    bool CheckProc(ProcEventInfo& eventInfo)
    {
        SpellInfo const* procSpell = eventInfo.GetSpellInfo();
        DamageInfo const* damageInfo = eventInfo.GetDamageInfo();
        if (!procSpell || !damageInfo || !eventInfo.GetActionTarget())
            return false;

        switch (procSpell->Id)
        {
            case SPELL_WARRIOR_THUNDER_CLAP:
            case SPELL_WARRIOR_THUNDER_BLAST_DAMAGE:
            case SPELL_WARRIOR_REVENGE:
            case SPELL_WARRIOR_RAGING_BLOW:
            case SPELL_WARRIOR_EXECUTE_ARMS_PROTECTION:
            case SPELL_WARRIOR_EXECUTE_FURY:
                break;
            default:
                return false;
        }

        AuraEffect const* chance = GetEffect(EFFECT_0);
        AuraEffect const* avatar = GetEffect(EFFECT_1);
        if (!chance || !avatar)
            return false;

        float pct = float(chance->GetAmountAsInt());
        if (eventInfo.GetActor()->HasAura(SPELL_WARRIOR_AVATAR))
            AddPct(pct, avatar->GetAmountAsInt());
        return roll_chance(pct);
    }

    void HandleProc(AuraEffect const* /*aurEff*/, ProcEventInfo& eventInfo)
    {
        PreventDefaultAction();

        eventInfo.GetActor()->CastSpell(eventInfo.GetActionTarget(), SPELL_WARRIOR_LIGHTNING_STRIKE, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringSpell = eventInfo.GetProcSpell()
        });
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_warr_lightning_strikes::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_warr_lightning_strikes::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 262231 - War Machine: its three aura-213 effects are the auto attack Rage bonus of each specialization (tooltip
// $?c1[$s2]?$c2[$s3][$s4]: Arms effect 1, Fury effect 2, Protection effect 3); only the warrior's own one applies.
class spell_warr_war_machine_rage : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_3 } });
    }

    bool Load() override
    {
        return GetUnitOwner()->IsPlayer();
    }

    void CalculateAmount(AuraEffect const* aurEff, SpellEffectValue& amount, bool& /*canBeRecalculated*/) const
    {
        SpellEffIndex own = EFFECT_3;
        switch (GetUnitOwner()->ToPlayer()->GetPrimarySpecialization())
        {
            case ChrSpecialization::WarriorArms: own = EFFECT_1; break;
            case ChrSpecialization::WarriorFury: own = EFFECT_2; break;
            default: break;
        }
        if (aurEff->GetEffIndex() != own)
            amount = 0;
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_warr_war_machine_rage::CalculateAmount, EFFECT_1, SPELL_AURA_MOD_RAGE_FROM_DAMAGE_DEALT);
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_warr_war_machine_rage::CalculateAmount, EFFECT_2, SPELL_AURA_MOD_RAGE_FROM_DAMAGE_DEALT);
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_warr_war_machine_rage::CalculateAmount, EFFECT_3, SPELL_AURA_MOD_RAGE_FROM_DAMAGE_DEALT);
    }
};

// 1719 - Recklessness: Rampaging Berserker 1269309 ("Rampage's Rage cost is reduced by ${$s1/-10} and damage is increased by a
// further $s2% during Recklessness") fills Recklessness's EFFECT_13 (Rampage cost, flat) and EFFECT_14 (Rampage damage, percent),
// which carry no amount of their own, from the talent's EFFECT_0 and EFFECT_1.
class spell_warr_recklessness_rampaging_berserker : public AuraScript
{
    static constexpr uint32 SPELL_WARRIOR_RAMPAGING_BERSERKER_RECKLESSNESS = 1269309;

    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_14 }, { SPELL_WARRIOR_RAMPAGING_BERSERKER_RECKLESSNESS, EFFECT_1 } });
    }

    void CalculateCost(AuraEffect const* /*aurEff*/, SpellEffectValue& amount, bool& /*canBeRecalculated*/) const
    {
        if (Unit* caster = GetCaster())
            if (AuraEffect const* talent = caster->GetAuraEffect(SPELL_WARRIOR_RAMPAGING_BERSERKER_RECKLESSNESS, EFFECT_0))
                amount = talent->GetAmount();
    }

    void CalculateDamage(AuraEffect const* /*aurEff*/, SpellEffectValue& amount, bool& /*canBeRecalculated*/) const
    {
        if (Unit* caster = GetCaster())
            if (AuraEffect const* talent = caster->GetAuraEffect(SPELL_WARRIOR_RAMPAGING_BERSERKER_RECKLESSNESS, EFFECT_1))
                amount = talent->GetAmount();
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_warr_recklessness_rampaging_berserker::CalculateCost, EFFECT_13, SPELL_AURA_ADD_FLAT_MODIFIER);
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_warr_recklessness_rampaging_berserker::CalculateDamage, EFFECT_14, SPELL_AURA_ADD_PCT_MODIFIER);
    }
};

// 446035 / 227847 - Bladestorm: Imminent Demise 444769 ("Using Sudden Death accelerates your next Bladestorm, striking 1 additional
// time (max $445606u). Bladestorm's total duration is unchanged.") Each 445606 stack adds one strike and is spent; the strikes keep an
// even period over the duration.
class spell_warr_bladestorm_imminent_demise : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ SPELL_WARRIOR_IMMINENT_DEMISE_BUFF }) && ValidateSpellEffect({ { spellInfo->Id, EFFECT_0 } })
            && spellInfo->GetEffect(EFFECT_0).ApplyAuraPeriod > 0 && spellInfo->GetMaxDuration() > 0;
    }

    int32 BaseStrikes() const
    {
        return std::max<int32>(1, GetSpellInfo()->GetMaxDuration() / GetSpellInfo()->GetEffect(EFFECT_0).ApplyAuraPeriod);
    }

    // Runs before the core hastes the period.
    void CalcPeriodic(AuraEffect const* /*aurEff*/, bool& /*isPeriodic*/, int32& amplitude)
    {
        if (!_extra)
            _extra = GetUnitOwner()->GetAuraCount(SPELL_WARRIOR_IMMINENT_DEMISE_BUFF);
        amplitude = amplitude * BaseStrikes() / (BaseStrikes() + int32(*_extra));
    }

    void HandleApply(AuraEffect const* aurEff, AuraEffectHandleModes /*mode*/)
    {
        GetTarget()->RemoveAurasDueToSpell(SPELL_WARRIOR_IMMINENT_DEMISE_BUFF);
        TC_LOG_DEBUG("spells.warrior", "Bladestorm: {} strikes every {} ms for {} ms ({} from Imminent Demise)", GetTarget()->GetName(),
            aurEff->GetPeriod(), GetMaxDuration(), _extra.value_or(0));
    }

    void Register() override
    {
        DoEffectCalcPeriodic += AuraEffectCalcPeriodicFn(spell_warr_bladestorm_imminent_demise::CalcPeriodic, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL);
        AfterEffectApply += AuraEffectApplyFn(spell_warr_bladestorm_imminent_demise::HandleApply, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL, AURA_EFFECT_HANDLE_REAL);
    }

    Optional<uint32> _extra;
};

// 446035 / 227847 - Bladestorm: the strike count Unhinged 386628 reads ("Every $s1 strikes of Bladestorm, you automatically cast a
// Mortal Strike at your target or random nearby enemy, dealing $s2% of normal damage."). One instance per channel.
class spell_warr_bladestorm_unhinged : public AuraScript
{
public:
    // A strike of this channel; true when it is the EFFECT_0'th since the last Mortal Strike.
    bool CountStrike(int32 every)
    {
        return ++_strikes % std::max(1, every) == 0;
    }

private:
    void Register() override { }

    uint32 _strikes = 0;
};

// 50622 - Bladestorm (each strike, the periodic ones and the extra ones Imminent Demise adds): Unhinged 386628.
class spell_warr_bladestorm_strike_unhinged : public SpellScript
{
    static constexpr uint32 SPELL_WARRIOR_UNHINGED = 386628;
    static constexpr uint32 SPELL_WARRIOR_MORTAL_STRIKE = 12294;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_WARRIOR_UNHINGED, EFFECT_1 } }) && ValidateSpellInfo({ SPELL_WARRIOR_MORTAL_STRIKE });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_WARRIOR_UNHINGED);
    }

    void HandleAfterCast() const
    {
        Unit* warrior = GetCaster();
        AuraEffect const* every = warrior->GetAuraEffect(SPELL_WARRIOR_UNHINGED, EFFECT_0);
        AuraEffect const* damagePct = warrior->GetAuraEffect(SPELL_WARRIOR_UNHINGED, EFFECT_1);
        if (!every || !damagePct)
            return;

        Aura* bladestorm = warrior->GetAura(SPELL_WARRIOR_BLADESTORM_SLAYER, warrior->GetGUID());
        if (!bladestorm)
            bladestorm = warrior->GetAura(SPELL_WARRIOR_BLADESTORM, warrior->GetGUID());
        spell_warr_bladestorm_unhinged* counter = bladestorm ? bladestorm->GetScript<spell_warr_bladestorm_unhinged>() : nullptr;
        if (!counter || !counter->CountStrike(every->GetAmountAsInt()))
            return;

        Unit* target = warrior->GetVictim();
        if (!target || !target->IsAlive() || !warrior->IsWithinMeleeRange(target) || !warrior->IsValidAttackTarget(target))
            target = warrior->SelectNearbyTarget(nullptr, NOMINAL_MELEE_RANGE);
        if (!target)
            return;

        // A triggered Mortal Strike ignores the cooldown and starts none, and costs no Rage.
        CastSpellExtraArgs args(TRIGGERED_FULL_MASK);
        args.SetTriggeringSpell(GetSpell());
        if (damagePct->GetAmountAsInt() != 100)
            args.AddSpellBP0(CalculatePct(sSpellMgr->AssertSpellInfo(SPELL_WARRIOR_MORTAL_STRIKE, GetCastDifficulty())
                ->GetEffect(EFFECT_0).CalcValue(warrior), damagePct->GetAmount()));
        warrior->CastSpell(target, SPELL_WARRIOR_MORTAL_STRIKE, args);
        TC_LOG_DEBUG("spells.warrior", "Unhinged: {} Bladestorm strike -> Mortal Strike at {}", warrior->GetName(), target->GetName());
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_warr_bladestorm_strike_unhinged::HandleAfterCast);
    }
};

// 50622 - Bladestorm (strike): "$?c2[Generates ${$50622s3/10} Rage on each strike.]" - effect 2's Rage is Fury's.
class spell_warr_bladestorm_strike_rage : public SpellScript
{
    bool Load() override
    {
        Player const* player = GetCaster()->ToPlayer();
        return player && player->GetPrimarySpecialization() != ChrSpecialization::WarriorFury;
    }

    void HandleEnergize(SpellEffIndex effIndex)
    {
        PreventHitDefaultEffect(effIndex);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_warr_bladestorm_strike_rage::HandleEnergize, EFFECT_2, SPELL_EFFECT_ENERGIZE);
    }
};

// 384124 - Armored to the Teeth
// Strength equal to a percent of armor: effect 1's percent, Protection effect 2's; effect 1 ticks every second to follow armor changes.
class spell_warr_armored_to_the_teeth : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_2 } });
    }

    int32 Strength() const
    {
        Unit const* owner = GetUnitOwner();
        Player const* player = owner->ToPlayer();
        SpellEffIndex const pctIndex = player && player->GetPrimarySpecialization() == ChrSpecialization::WarriorProtection ? EFFECT_2 : EFFECT_1;
        return CalculatePct(int32(owner->GetArmor()), GetSpellInfo()->GetEffect(pctIndex).CalcValue(owner));
    }

    void CalcStrength(AuraEffect const* /*aurEff*/, SpellEffectValue& amount, bool& canBeRecalculated) const
    {
        amount = Strength();
        canBeRecalculated = true;
    }

    void HandlePeriodic(AuraEffect const* /*aurEff*/) const
    {
        AuraEffect* strength = GetEffect(EFFECT_0);
        if (!strength)
            return;
        int32 const amount = Strength();
        if (amount != int32(strength->GetAmount()))
            strength->ChangeAmount(amount);
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_warr_armored_to_the_teeth::CalcStrength, EFFECT_0, SPELL_AURA_MOD_STAT);
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_warr_armored_to_the_teeth::HandlePeriodic, EFFECT_1, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 227847, 446035 - Bladestorm
// Violent Euphoria 1270717: when the Bladestorm channel ends, 15% haste (1270731) for 8 sec.
class spell_warr_bladestorm_violent_euphoria : public AuraScript
{
    static constexpr uint32 SPELL_WARRIOR_VIOLENT_EUPHORIA_TALENT = 1270717;
    static constexpr uint32 SPELL_WARRIOR_VIOLENT_EUPHORIA_BUFF = 1270731;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARRIOR_VIOLENT_EUPHORIA_TALENT, SPELL_WARRIOR_VIOLENT_EUPHORIA_BUFF });
    }

    bool Load() override
    {
        return GetUnitOwner()->HasAura(SPELL_WARRIOR_VIOLENT_EUPHORIA_TALENT);
    }

    // Bladestorm's casting lock (EFFECT_2) is gone once this effect is removed, so the buff's cast is not refused.
    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/) const
    {
        Unit* warrior = GetTarget();
        warrior->CastSpell(warrior, SPELL_WARRIOR_VIOLENT_EUPHORIA_BUFF, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_IGNORE_CASTER_AURASTATE | TRIGGERED_DONT_REPORT_CAST_ERROR
        });
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_warr_bladestorm_violent_euphoria::HandleRemove, EFFECT_2, SPELL_AURA_DISABLE_CASTING_EXCEPT_ABILITIES, AURA_EFFECT_HANDLE_REAL);
    }
};

// 50622 - Bladestorm (strike), 446005 - Reap the Storm
// Overwhelming Blades 444772 (Slayer): "Each strike of Bladestorm applies Overwhelmed to all enemies affected, increasing damage
// you deal to them by $445836s1% for $445836d, max $445836u stacks." The talent is a dummy aura; each hit adds one stack.
// Reap the Storm's hits apply it too (SimulationCraft reap_the_storm_t with overwhelming_blades).
class spell_warr_overwhelming_blades : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARRIOR_OVERWHELMING_BLADES, SPELL_WARRIOR_OVERWHELMED });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_WARRIOR_OVERWHELMING_BLADES);
    }

    void HandleHit() const
    {
        if (Unit* target = GetHitUnit())
            ApplyOverwhelmed(GetCaster(), target, 1);
    }

    void Register() override
    {
        AfterHit += SpellHitFn(spell_warr_overwhelming_blades::HandleHit);
    }
};

// 1269383 - Heroic Strike
// Master of Warfare 1269307: "Heroic Strike increases the damage you deal to enemies affected by your next Colossus Smash by an
// additional $1292058s1%. Stacks up to $1292058u times." The talent is a dummy aura; each Heroic Strike hit adds a stack of
// Heroic Might 1292058, which spell_warr_colossus_smash spends.
class spell_warr_heroic_might : public SpellScript
{
    static constexpr uint32 SPELL_WARRIOR_MASTER_OF_WARFARE_HEROIC_MIGHT = 1269307;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARRIOR_MASTER_OF_WARFARE_HEROIC_MIGHT, SPELL_WARRIOR_HEROIC_MIGHT });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_WARRIOR_MASTER_OF_WARFARE_HEROIC_MIGHT);
    }

    void HandleAfterHit() const
    {
        if (GetHitUnit() != GetExplTargetUnit())
            return;
        Unit* warrior = GetCaster();
        warrior->CastSpell(warrior, SPELL_WARRIOR_HEROIC_MIGHT, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringSpell = GetSpell()
        });
    }

    void Register() override
    {
        AfterHit += SpellHitFn(spell_warr_heroic_might::HandleAfterHit);
    }
};

// 1261062 - Mortal Wounds: "Mortal Strike and Slam critical strikes inflict Deep Wounds at $s1% effectiveness." Heroic Strike
// 1269383 is the upgraded Slam. Effect 0 is a dummy carrying the effectiveness (100); DB2 procs it on melee abilities and the
// script keeps the critical strikes of the three spells.
class spell_warr_mortal_wounds : public AuraScript
{
    static constexpr uint32 SPELL_WARRIOR_MORTAL_STRIKE = 12294;
    static constexpr uint32 SPELL_WARRIOR_SLAM = 1464;
    static constexpr uint32 SPELL_WARRIOR_HEROIC_STRIKE = 1269383;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARRIOR_DEEP_WOUNDS_BLEED });
    }

    bool CheckProc(ProcEventInfo& eventInfo) const
    {
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        if (!spellInfo || !(eventInfo.GetHitMask() & PROC_HIT_CRITICAL))
            return false;
        return spellInfo->Id == SPELL_WARRIOR_MORTAL_STRIKE || spellInfo->Id == SPELL_WARRIOR_SLAM || spellInfo->Id == SPELL_WARRIOR_HEROIC_STRIKE;
    }

    void HandleProc(AuraEffect* aurEff, ProcEventInfo& eventInfo)
    {
        PreventDefaultAction();
        Unit* target = eventInfo.GetActionTarget();
        if (!target || target == GetTarget())
            return;
        GetTarget()->CastSpell(target, SPELL_WARRIOR_DEEP_WOUNDS_BLEED, CastSpellExtraArgs(aurEff));
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_warr_mortal_wounds::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_warr_mortal_wounds::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// The Slam Fervor of Battle casts: its damage bonus, carried as the cast's custom argument.
struct FervorOfBattleSlam
{
    int32 DamagePct = 0;
};

// 845 - Cleave: Fervor of Battle 202316 - "If Cleave or Whirlwind hits $s1 or more targets you also Slam your primary target.
// This Slam deals $s2% additional damage." While Master of Warfare 1269391 upgrades Slam, that Slam is Heroic Strike 1269383
// and spends the upgrade (a triggered cast does not proc its charge). The Slam strikes the primary target wherever the
// Cleave struck it (its cone reaches 8 yd), as in Warcraft Logs; a primary target the Cleave missed leaves it to the nearest enemy struck.
class spell_warr_fervor_of_battle : public SpellScript
{
    static constexpr uint32 SPELL_WARRIOR_FERVOR_OF_BATTLE = 202316;
    static constexpr uint32 SPELL_WARRIOR_SLAM = 1464;
    static constexpr uint32 SPELL_WARRIOR_HEROIC_STRIKE = 1269383;
    static constexpr uint32 SPELL_WARRIOR_SLAM_UPGRADE = 1269391;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_WARRIOR_FERVOR_OF_BATTLE, EFFECT_1 } })
            && ValidateSpellInfo({ SPELL_WARRIOR_SLAM, SPELL_WARRIOR_HEROIC_STRIKE, SPELL_WARRIOR_SLAM_UPGRADE });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_WARRIOR_FERVOR_OF_BATTLE);
    }

    void HandleHit(SpellEffIndex /*effIndex*/)
    {
        ++_hits;
        Unit* const warrior = GetCaster();
        Unit* const struck = GetHitUnit();
        if (!struck)
            return;
        _struck.insert(struck->GetGUID());
        float const yd = warrior->GetExactDist(struck);
        if (_nearest.IsEmpty() || yd < _nearestYd)
        {
            _nearest = struck->GetGUID();
            _nearestYd = yd;
        }
    }

    void HandleAfterCast() const
    {
        Unit* warrior = GetCaster();
        AuraEffect const* minTargets = warrior->GetAuraEffect(SPELL_WARRIOR_FERVOR_OF_BATTLE, EFFECT_0);
        AuraEffect const* damagePct = warrior->GetAuraEffect(SPELL_WARRIOR_FERVOR_OF_BATTLE, EFFECT_1);
        if (!minTargets || !damagePct || _hits < minTargets->GetAmountAsInt())
            return;

        Unit* target = GetExplTargetUnit();
        if (!target || !target->IsAlive() || !warrior->IsValidAttackTarget(target))
            target = warrior->GetVictim();
        if (!target || !target->IsAlive() || !_struck.contains(target->GetGUID()))
            target = ObjectAccessor::GetUnit(*warrior, _nearest);
        if (!target || !target->IsAlive() || !warrior->IsValidAttackTarget(target))
            return;

        bool const upgraded = warrior->HasAura(SPELL_WARRIOR_SLAM_UPGRADE);
        uint32 const slam = upgraded ? SPELL_WARRIOR_HEROIC_STRIKE : SPELL_WARRIOR_SLAM;
        warrior->CastSpell(target, slam, CastSpellExtraArgsInit{
            .TriggerFlags = TriggerCastFlags(TRIGGERED_FULL_MASK | TRIGGERED_IGNORE_RANGE),
            .TriggeringSpell = GetSpell(),
            .CustomArg = FervorOfBattleSlam{ .DamagePct = damagePct->GetAmountAsInt() }
        });
        if (upgraded)
            warrior->RemoveAurasDueToSpell(SPELL_WARRIOR_SLAM_UPGRADE);
        TC_LOG_DEBUG("spells.warrior", "Fervor of Battle: {} Cleave hit {} targets -> {} at {} (+{}%)", warrior->GetName(), _hits,
            slam, target->GetName(), damagePct->GetAmountAsInt());
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_warr_fervor_of_battle::HandleHit, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
        AfterCast += SpellCastFn(spell_warr_fervor_of_battle::HandleAfterCast);
    }

    GuidSet _struck;
    ObjectGuid _nearest;
    float _nearestYd = 0.0f;
    int32 _hits = 0;
};

// 845 - Cleave: Reap the Storm 444775 - when Cleave hits EFFECT_1 or more targets, an EFFECT_2 percent chance to cast 446005
// at full effect, behind the internal cooldown it shares with the Sudden Death trigger.
class spell_warr_cleave_reap_the_storm : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_WARRIOR_REAP_THE_STORM_TALENT, EFFECT_2 } }) && ValidateSpellInfo({ SPELL_WARRIOR_REAP_THE_STORM_DAMAGE });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_WARRIOR_REAP_THE_STORM_TALENT);
    }

    void HandleHit(SpellEffIndex /*effIndex*/)
    {
        ++_hits;
    }

    void HandleAfterCast() const
    {
        Unit* warrior = GetCaster();
        AuraEffect const* minTargets = warrior->GetAuraEffect(SPELL_WARRIOR_REAP_THE_STORM_TALENT, EFFECT_1);
        AuraEffect const* chance = warrior->GetAuraEffect(SPELL_WARRIOR_REAP_THE_STORM_TALENT, EFFECT_2);
        if (!minTargets || !chance || _hits < minTargets->GetAmountAsInt() || !roll_chance(chance->GetAmountAsInt()) || !TryReapTheStorm(warrior))
            return;
        warrior->CastSpell(warrior, SPELL_WARRIOR_REAP_THE_STORM_DAMAGE, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringSpell = GetSpell()
        });
        TC_LOG_DEBUG("spells.warrior", "Reap the Storm 446005: {} Cleave hit {} targets", warrior->GetName(), _hits);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_warr_cleave_reap_the_storm::HandleHit, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
        AfterCast += SpellCastFn(spell_warr_cleave_reap_the_storm::HandleAfterCast);
    }

    int32 _hits = 0;
};

// 1464 - Slam, 1269383 - Heroic Strike: the Fervor of Battle Slam's damage bonus.
class spell_warr_fervor_of_battle_slam : public SpellScript
{
    void CalculateDamage(SpellEffectInfo const& /*spellEffectInfo*/, Unit const* /*victim*/, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
    {
        if (FervorOfBattleSlam const* fervor = std::any_cast<FervorOfBattleSlam>(&GetSpell()->m_customArg))
            AddPct(pctMod, fervor->DamagePct);
    }

    void Register() override
    {
        CalcDamage += SpellCalcDamageFn(spell_warr_fervor_of_battle_slam::CalculateDamage);
    }
};

// What a Dreadnaught wave carries: the target whose Overpower hit sent it and the percent Opportunist raised that Overpower by.
struct DreadnaughtWave
{
    ObjectGuid Source;
    float OpportunistPct = 0.0f;
};

// 7384 - Overpower: Dreadnaught 262150 - "Overpower's impact causes a seismic wave, dealing $315961s1 damage to all enemies in a
// $315961A1 yd line around your target." Each target Overpower hits sends a wave 315961 (a line from the warrior through that
// target, effect 0's radius long) that strikes the other enemies in it, not the target that sent it. The waves go out after the
// Overpower has spent Opportunist 456120, so they take the damage bonus it had at the cast; its critical damage bonus raises the
// Overpower alone (the logged waves' critical hits keep their ratio to the others with it).
class spell_warr_dreadnaught : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_WARRIOR_DREADNAUGHT_DAMAGE, EFFECT_0 } });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_WARRIOR_DREADNAUGHT);
    }

    void HandleBeforeCast()
    {
        if (AuraEffect const* opportunist = GetCaster()->GetAuraEffect(SPELL_WARRIOR_OPPORTUNIST_BUFF, EFFECT_2))
            _opportunistPct = opportunist->GetAmount();
    }

    void HandleHit(SpellEffIndex /*effIndex*/)
    {
        _targets.push_back(GetHitUnit()->GetGUID());
    }

    void HandleAfterCast()
    {
        // A buff that is still up raises the waves by its own spell modifier.
        if (GetCaster()->HasAura(SPELL_WARRIOR_OPPORTUNIST_BUFF))
            _opportunistPct = 0.0f;
        for (ObjectGuid const& guid : _targets)
            if (Unit* target = ObjectAccessor::GetUnit(*GetCaster(), guid))
                SendWave(target);
        _targets.clear();
    }

    void SendWave(Unit* target) const
    {
        Unit* caster = GetCaster();
        float const length = sSpellMgr->AssertSpellInfo(SPELL_WARRIOR_DREADNAUGHT_DAMAGE, GetCastDifficulty())->GetEffect(EFFECT_0).CalcRadius(caster, SpellTargetIndex::TargetB).Max;
        Position dest = caster->GetPosition();
        float const angle = caster->GetAbsoluteAngle(target);
        dest.m_positionX += length * std::cos(angle);
        dest.m_positionY += length * std::sin(angle);
        dest.m_positionZ = target->GetPositionZ();

        caster->CastSpell(dest, SPELL_WARRIOR_DREADNAUGHT_DAMAGE,
            CastSpellExtraArgs(GetSpell()).SetCustomArg(DreadnaughtWave{ target->GetGUID(), _opportunistPct }));
    }

    void Register() override
    {
        BeforeCast += SpellCastFn(spell_warr_dreadnaught::HandleBeforeCast);
        OnEffectHitTarget += SpellEffectFn(spell_warr_dreadnaught::HandleHit, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
        AfterCast += SpellCastFn(spell_warr_dreadnaught::HandleAfterCast);
    }

private:
    std::vector<ObjectGuid> _targets;
    float _opportunistPct = 0.0f;
};

// 315961 - Dreadnaught (the wave): the target whose Overpower hit sent it is not struck; the Opportunist bonus of that Overpower
// raises the wave.
class spell_warr_dreadnaught_damage : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets) const
    {
        if (DreadnaughtWave const* wave = std::any_cast<DreadnaughtWave>(&GetSpell()->m_customArg))
            targets.remove_if([wave](WorldObject const* target) { return target->GetGUID() == wave->Source; });
    }

    void CalculateDamage(SpellEffectInfo const& /*spellEffectInfo*/, Unit const* /*victim*/, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
    {
        if (DreadnaughtWave const* wave = std::any_cast<DreadnaughtWave>(&GetSpell()->m_customArg))
            AddPct(pctMod, wave->OpportunistPct);
    }

    void Register() override
    {
        CalcDamage += SpellCalcDamageFn(spell_warr_dreadnaught_damage::CalculateDamage);
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_warr_dreadnaught_damage::FilterTargets, EFFECT_0, TARGET_UNIT_RECT_CASTER_TO_DEST_ENEMY);
    }
};


// Adds \a stacks to the warrior's Sweeping Strikes 260708 (applying it first), capped at the aura's cumulative limit.
static void AddSweepingStrikesStacks(Unit* warrior, int32 stacks, Spell const* triggeringSpell)
{
    Aura* sweeping = warrior->GetAura(SPELL_WARRIOR_SWEEPING_STRIKES_ARMS);
    int32 const before = sweeping ? sweeping->GetStackAmount() : 0;
    if (!sweeping)
    {
        warrior->CastSpell(warrior, SPELL_WARRIOR_SWEEPING_STRIKES_ARMS, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringSpell = triggeringSpell
        });
        sweeping = warrior->GetAura(SPELL_WARRIOR_SWEEPING_STRIKES_ARMS);
    }
    if (!sweeping)
        return;
    int32 const cap = std::max<int32>(1, sweeping->GetSpellInfo()->StackAmount);
    sweeping->SetStackAmount(uint8(std::clamp(before + stacks, 1, cap)));
    sweeping->RefreshDuration();
}

// 260708 - Sweeping Strikes (Arms)
// "Your next $s4 damaging single-target abilities hit $s1 additional $Ltarget:targets; within 8 yds for $s2% damage." The cast grants
// effect 3's count of stacks; effect 0 (a ChainTargets modifier) gives the abilities the extra target, and
// spell_warr_sweeping_strikes_hit spends one stack per ability that hit two or more targets.
class spell_warr_sweeping_strikes_cast : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_3 } });
    }

    bool Load() override
    {
        return !GetSpell()->IsTriggered();
    }

    void HandleBeforeCast()
    {
        Aura const* sweeping = GetCaster()->GetAura(SPELL_WARRIOR_SWEEPING_STRIKES_ARMS);
        _before = sweeping ? sweeping->GetStackAmount() : 0;
    }

    void HandleAfterHit() const
    {
        Unit* warrior = GetCaster();
        Aura* sweeping = warrior->GetAura(SPELL_WARRIOR_SWEEPING_STRIKES_ARMS);
        if (!sweeping)
            return;
        int32 const cap = std::max<int32>(1, sweeping->GetSpellInfo()->StackAmount);
        sweeping->SetStackAmount(uint8(std::clamp(_before + int32(GetEffectInfo(EFFECT_3).CalcValue(warrior)), 1, cap)));
    }

    void Register() override
    {
        BeforeCast += SpellCastFn(spell_warr_sweeping_strikes_cast::HandleBeforeCast);
        AfterHit += SpellHitFn(spell_warr_sweeping_strikes_cast::HandleAfterHit);
    }

    int32 _before = 0;
};

// 12294 - Mortal Strike, 7384 - Overpower, 1464 - Slam, 1269383 - Heroic Strike, 260798 - Execute, 772 - Rend,
// 34428 - Victory Rush, 202168 - Impending Victory: the abilities Sweeping Strikes 260708 effect 0 gives an extra target.
// The extra target takes effect 1's percent of the hit; an ability that hit two or more targets spends one stack.
class spell_warr_sweeping_strikes_hit : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_WARRIOR_SWEEPING_STRIKES_ARMS, EFFECT_1 } })
            && ValidateSpellInfo({ SPELL_WARRIOR_COLLATERAL_DAMAGE, SPELL_WARRIOR_COLLATERAL_DAMAGE_BUFF });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_WARRIOR_SWEEPING_STRIKES_ARMS);
    }

    void CalculateSweepDamage(SpellEffectInfo const& spellEffectInfo, Unit const* victim, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
    {
        if (GetUnitTargetIndexForEffect(victim->GetGUID(), spellEffectInfo.EffectIndex) <= 0)
            return;
        if (AuraEffect const* percent = GetCaster()->GetAuraEffect(SPELL_WARRIOR_SWEEPING_STRIKES_ARMS, EFFECT_1))
            ApplyPct(pctMod, percent->GetAmount());
    }

    void HandleAfterCast() const
    {
        for (SpellEffectInfo const& effect : GetSpellInfo()->GetEffects())
        {
            if (!effect.IsEffect(SPELL_EFFECT_SCHOOL_DAMAGE) && !effect.IsEffect(SPELL_EFFECT_WEAPON_PERCENT_DAMAGE)
                && !effect.IsEffect(SPELL_EFFECT_NORMALIZED_WEAPON_DMG) && !effect.IsEffect(SPELL_EFFECT_WEAPON_DAMAGE)
                && !effect.IsAura(SPELL_AURA_PERIODIC_DAMAGE))
                continue;
            if (GetUnitTargetCountForEffect(effect.EffectIndex) >= 2)
            {
                // Collateral Damage 334779: "When an ability used during Sweeping Strikes damages a second target, your next
                // Cleave or Whirlwind deals $334783s1% increased damage, stacking up to $334783u times."
                if (GetCaster()->HasAura(SPELL_WARRIOR_COLLATERAL_DAMAGE))
                    GetCaster()->CastSpell(GetCaster(), SPELL_WARRIOR_COLLATERAL_DAMAGE_BUFF, CastSpellExtraArgsInit{
                        .TriggerFlags = TRIGGERED_FULL_MASK,
                        .TriggeringSpell = GetSpell()
                    });
                if (Aura* sweeping = GetCaster()->GetAura(SPELL_WARRIOR_SWEEPING_STRIKES_ARMS))
                    sweeping->ModStackAmount(-1);
            }
            return;
        }
    }

    void Register() override
    {
        CalcDamage += SpellCalcDamageFn(spell_warr_sweeping_strikes_hit::CalculateSweepDamage);
        AfterCast += SpellCastFn(spell_warr_sweeping_strikes_hit::HandleAfterCast);
    }
};

// 334783 - Collateral Damage (buff)
// The Cleave or Whirlwind its damage modifier raised spends the buff (SimulationCraft expires it on the cast).
class spell_warr_collateral_damage_buff : public AuraScript
{
    bool CheckProc(ProcEventInfo& eventInfo) const
    {
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        AuraEffect const* modifier = GetEffect(EFFECT_0);
        return spellInfo && modifier && modifier->IsAffectingSpell(spellInfo);
    }

    void HandleAfterProc(ProcEventInfo& /*eventInfo*/)
    {
        Remove();
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_warr_collateral_damage_buff::CheckProc);
        AfterProc += AuraProcFn(spell_warr_collateral_damage_buff::HandleAfterProc);
    }
};

// 456120 - Opportunist (Slayer buff from a Tactician reset)
// The Overpower that its spell modifiers raised spends the whole buff (SimulationCraft overpower_t expires it on execute).
class spell_warr_opportunist_buff : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARRIOR_OVERPOWER });
    }

    bool CheckProc(ProcEventInfo& eventInfo) const
    {
        return eventInfo.GetSpellInfo() && eventInfo.GetSpellInfo()->Id == SPELL_WARRIOR_OVERPOWER;
    }

    void HandleAfterProc(ProcEventInfo& /*eventInfo*/)
    {
        Remove();
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_warr_opportunist_buff::CheckProc);
        AfterProc += AuraProcFn(spell_warr_opportunist_buff::HandleAfterProc);
    }
};

// 445584 - Executioner (Slayer)
// Effect 0 raises Execute's damage per stack; effects 1 and 2 (Execute's critical strike chance and critical strike damage per
// stack) belong to Show No Mercy 444771 and are zero without it (SimulationCraft parses them only with the talent).
class spell_warr_executioner_show_no_mercy : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ SPELL_WARRIOR_SHOW_NO_MERCY }) && ValidateSpellEffect({ { spellInfo->Id, EFFECT_2 } });
    }

    void CalcAmount(AuraEffect const* /*aurEff*/, SpellEffectValue& amount, bool& /*canBeRecalculated*/) const
    {
        Unit const* caster = GetCaster();
        if (!caster || !caster->HasAura(SPELL_WARRIOR_SHOW_NO_MERCY))
            amount = 0;
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_warr_executioner_show_no_mercy::CalcAmount, EFFECT_1, SPELL_AURA_ADD_FLAT_MODIFIER);
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_warr_executioner_show_no_mercy::CalcAmount, EFFECT_2, SPELL_AURA_ADD_PCT_MODIFIER);
    }
};

// 6673 - Battle Shout
// Battlefield Commander 424742: "Battle Shout grants you an additional $s6% attack power." Its effect 5 is a dummy aura holding
// the percent, added to the shouting warrior's own attack power effect.
class spell_warr_battle_shout_battlefield_commander : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_WARRIOR_BATTLEFIELD_COMMANDER, EFFECT_5 } });
    }

    void CalcAmount(AuraEffect const* /*aurEff*/, SpellEffectValue& amount, bool& canBeRecalculated) const
    {
        Unit const* caster = GetCaster();
        if (!caster || caster != GetUnitOwner())
            return;
        // The shout keeps the amount of its cast: a login loads it ahead of the talent.
        canBeRecalculated = false;
        if (AuraEffect const* commander = caster->GetAuraEffect(SPELL_WARRIOR_BATTLEFIELD_COMMANDER, EFFECT_5))
            amount += commander->GetAmount();
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_warr_battle_shout_battlefield_commander::CalcAmount, EFFECT_0, SPELL_AURA_MOD_ATTACK_POWER_PCT);
    }
};

// 50622 - Bladestorm (strike)
// Culling Cyclone 444778 (Slayer): "Each strike of Bladestorm deals an additional $s1% damage evenly split across all targets."
// Each target's hit gains the percent divided by the strike's target count (SimulationCraft bladestorm_tick_t).
class spell_warr_culling_cyclone : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_WARRIOR_CULLING_CYCLONE, EFFECT_0 } });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_WARRIOR_CULLING_CYCLONE);
    }

    void CalculateCycloneDamage(SpellEffectInfo const& spellEffectInfo, Unit const* /*victim*/, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
    {
        AuraEffect const* cyclone = GetCaster()->GetAuraEffect(SPELL_WARRIOR_CULLING_CYCLONE, EFFECT_0);
        int64 const targets = std::max<int64>(1, GetUnitTargetCountForEffect(spellEffectInfo.EffectIndex));
        if (cyclone)
            AddPct(pctMod, float(cyclone->GetAmount()) / float(targets));
    }

    void Register() override
    {
        CalcDamage += SpellCalcDamageFn(spell_warr_culling_cyclone::CalculateCycloneDamage);
    }
};

// Colossus: Demolish 436358, Colossal Might 440989 and the talents around them.
enum WarriorColossusSpells
{
    SPELL_WARRIOR_DEMOLISH_FIRST_STRIKE     = 440884,
    SPELL_WARRIOR_DEMOLISH_SECOND_STRIKE    = 440886,
    SPELL_WARRIOR_DEMOLISH_FINAL_STRIKE     = 440888,
    SPELL_WARRIOR_COLOSSAL_MIGHT_TALENT     = 429634,
    SPELL_WARRIOR_COLOSSAL_MIGHT            = 440989,
    SPELL_WARRIOR_DOMINANCE_OF_THE_COLOSSUS = 429636,
    SPELL_WARRIOR_WRECKED                   = 447513,
    SPELL_WARRIOR_ONE_AGAINST_MANY          = 429637,
    SPELL_WARRIOR_TIDE_OF_BATTLE            = 429641,
    SPELL_WARRIOR_ARTERIAL_BLEED            = 440995,
    SPELL_WARRIOR_DECIMATOR                 = 1270704,
    SPELL_WARRIOR_CELERITOUS_CONCLUSION     = 1270710,
    SPELL_WARRIOR_CELERITOUS_HASTE          = 1270843,
    SPELL_WARRIOR_CELERITOUS_CRIT           = 1270846,
};

// 436358 - Demolish: the three strikes land at 10, 30 and 80 percent of the channel, which haste shortens. The end of the channel
// spends Colossal Might.
class spell_warr_demolish : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARRIOR_DEMOLISH_FIRST_STRIKE, SPELL_WARRIOR_DEMOLISH_SECOND_STRIKE, SPELL_WARRIOR_DEMOLISH_FINAL_STRIKE,
            SPELL_WARRIOR_COLOSSAL_MIGHT });
    }

    void HandlePeriodic(AuraEffect const* aurEff)
    {
        static constexpr std::array<std::pair<uint32, uint32>, 3> Strikes =
        { {
            { 10, SPELL_WARRIOR_DEMOLISH_FIRST_STRIKE },
            { 30, SPELL_WARRIOR_DEMOLISH_SECOND_STRIKE },
            { 80, SPELL_WARRIOR_DEMOLISH_FINAL_STRIKE }
        } };
        Unit* warrior = GetCaster();
        uint32 const total = aurEff->GetTotalTicks();
        if (!warrior || !total)
            return;
        for (; _strikes < Strikes.size() && aurEff->GetTickNumber() * 100 >= Strikes[_strikes].first * total; ++_strikes)
            warrior->CastSpell(GetTarget(), Strikes[_strikes].second, CastSpellExtraArgsInit{
                .TriggerFlags = TriggerCastFlags(TRIGGERED_FULL_MASK & ~TRIGGERED_DISALLOW_PROC_EVENTS),
                .TriggeringAura = aurEff
            });
    }

    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/) const
    {
        if (Unit* warrior = GetCaster())
            warrior->RemoveAurasDueToSpell(SPELL_WARRIOR_COLOSSAL_MIGHT);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_warr_demolish::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
        AfterEffectRemove += AuraEffectRemoveFn(spell_warr_demolish::HandleRemove, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }

    size_t _strikes = 0;
};

// 440884, 440886, 440888 - Demolish's strikes
// Dominance of the Colossus: a strike puts Wrecked on each enemy it hits, one stack per Colossal Might held.
// Decimator: the final strike applies Deep Wounds. Celeritous Conclusion: the final strike grants its two buffs.
class spell_warr_demolish_strike : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARRIOR_WRECKED, SPELL_WARRIOR_COLOSSAL_MIGHT, SPELL_WARRIOR_DEEP_WOUNDS_BLEED,
            SPELL_WARRIOR_CELERITOUS_HASTE, SPELL_WARRIOR_CELERITOUS_CRIT });
    }

    bool IsFinal() const { return GetSpellInfo()->Id == SPELL_WARRIOR_DEMOLISH_FINAL_STRIKE; }

    void HandleHit() const
    {
        Unit* warrior = GetCaster();
        Unit* target = GetHitUnit();
        if (!target)
            return;
        if (warrior->HasAura(SPELL_WARRIOR_DOMINANCE_OF_THE_COLOSSUS))
            if (uint8 const might = warrior->GetAuraCount(SPELL_WARRIOR_COLOSSAL_MIGHT))
            {
                warrior->CastSpell(target, SPELL_WARRIOR_WRECKED, TRIGGERED_FULL_MASK);
                if (Aura* wrecked = target->GetAura(SPELL_WARRIOR_WRECKED, warrior->GetGUID()))
                    wrecked->SetStackAmount(uint8(std::min<uint32>(might, std::max<uint32>(wrecked->GetSpellInfo()->StackAmount, 1))));
            }
        if (IsFinal() && warrior->HasAura(SPELL_WARRIOR_DECIMATOR))
            warrior->CastSpell(target, SPELL_WARRIOR_DEEP_WOUNDS_BLEED, TRIGGERED_FULL_MASK);
    }

    void HandleAfterCast() const
    {
        Unit* warrior = GetCaster();
        if (!IsFinal() || !warrior->HasAura(SPELL_WARRIOR_CELERITOUS_CONCLUSION))
            return;
        warrior->CastSpell(warrior, SPELL_WARRIOR_CELERITOUS_HASTE, TRIGGERED_FULL_MASK);
        warrior->CastSpell(warrior, SPELL_WARRIOR_CELERITOUS_CRIT, TRIGGERED_FULL_MASK);
    }

    void Register() override
    {
        AfterHit += SpellHitFn(spell_warr_demolish_strike::HandleHit);
        AfterCast += SpellCastFn(spell_warr_demolish_strike::HandleAfterCast);
    }
};

// 447513 - Wrecked: effects 0 and 1 hold tenths of a percent a stack (the tooltip multiplies them by 0.1). Effect 2 (critical strike
// damage taken) is not in Dominance of the Colossus' text and stays off, as in SimulationCraft.
class spell_warr_wrecked : public AuraScript
{
    void CalcTenths(AuraEffect const* /*aurEff*/, SpellEffectValue& amount, bool& /*canBeRecalculated*/) const
    {
        amount /= 10;
    }

    void CalcOff(AuraEffect const* /*aurEff*/, SpellEffectValue& amount, bool& /*canBeRecalculated*/) const
    {
        amount = 0;
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_warr_wrecked::CalcTenths, EFFECT_0, SPELL_AURA_ANY);
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_warr_wrecked::CalcTenths, EFFECT_1, SPELL_AURA_ANY);
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_warr_wrecked::CalcOff, EFFECT_2, SPELL_AURA_ANY);
    }
};

// 440989 - Colossal Might: effect 1 (Rend and Deep Wounds) is Arterial Bleed's, effects 2 (Arms) and 3 (Protection) are Tide of
// Battle's.
class spell_warr_colossal_might : public AuraScript
{
    void CalcAmount(AuraEffect const* aurEff, SpellEffectValue& amount, bool& /*canBeRecalculated*/) const
    {
        Player const* warrior = Object::ToPlayer(GetUnitOwner());
        if (!warrior)
            return;
        bool active = false;
        switch (aurEff->GetEffIndex())
        {
            case EFFECT_1: active = warrior->HasAura(SPELL_WARRIOR_ARTERIAL_BLEED); break;
            case EFFECT_2: active = warrior->HasAura(SPELL_WARRIOR_TIDE_OF_BATTLE) && warrior->GetPrimarySpecialization() == ChrSpecialization::WarriorArms; break;
            case EFFECT_3: active = warrior->HasAura(SPELL_WARRIOR_TIDE_OF_BATTLE) && warrior->GetPrimarySpecialization() == ChrSpecialization::WarriorProtection; break;
            default: return;
        }
        if (!active)
            amount = 0;
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_warr_colossal_might::CalcAmount, EFFECT_1, SPELL_AURA_ADD_PCT_MODIFIER);
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_warr_colossal_might::CalcAmount, EFFECT_2, SPELL_AURA_ADD_PCT_MODIFIER);
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_warr_colossal_might::CalcAmount, EFFECT_3, SPELL_AURA_ADD_PCT_MODIFIER);
    }
};

// 845 - Cleave, 6572 - Revenge: Colossal Might when the cast strikes the talent's effect 0 count of targets.
class spell_warr_colossal_might_cleave : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARRIOR_COLOSSAL_MIGHT });
    }

    void HandleAfterCast() const
    {
        AuraEffect const* talent = GetCaster()->GetAuraEffect(SPELL_WARRIOR_COLOSSAL_MIGHT_TALENT, EFFECT_0);
        if (talent && GetUnitTargetCountForEffect(EFFECT_0) >= talent->GetAmountAsInt())
            GetCaster()->CastSpell(GetCaster(), SPELL_WARRIOR_COLOSSAL_MIGHT, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_FULL_MASK,
                .TriggeringSpell = GetSpell()
            });
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_warr_colossal_might_cleave::HandleAfterCast);
    }
};

// 845 - Cleave, 46968 - Shockwave, 6572 - Revenge, 199658 / 199850 - Whirlwind
// One Against Many: effect 0's percent more damage per target struck, up to effect 1's count.
class spell_warr_one_against_many : public SpellScript
{
    void CalculateDamage(SpellEffectInfo const& /*spellEffectInfo*/, Unit const* /*victim*/, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
    {
        AuraEffect const* perTarget = GetCaster()->GetAuraEffect(SPELL_WARRIOR_ONE_AGAINST_MANY, EFFECT_0);
        AuraEffect const* cap = GetCaster()->GetAuraEffect(SPELL_WARRIOR_ONE_AGAINST_MANY, EFFECT_1);
        if (perTarget && cap)
            AddPct(pctMod, perTarget->GetAmountAsInt() * std::min<int32>(int32(GetUnitTargetCountForEffect(EFFECT_0)), cap->GetAmountAsInt()));
    }

    void Register() override
    {
        CalcDamage += SpellCalcDamageFn(spell_warr_one_against_many::CalculateDamage);
    }
};

// 440993 - Veteran Vitality: only the damage that brings the warrior below effect 0's percent of health.
class spell_warr_veteran_vitality : public AuraScript
{
    static bool CheckProc(AuraScript const&, AuraEffect const* aurEff, ProcEventInfo const& eventInfo)
    {
        DamageInfo const* damage = eventInfo.GetDamageInfo();
        Unit const* warrior = aurEff->GetBase()->GetUnitOwner();
        return damage && warrior && warrior->IsAlive() && warrior->HealthBelowPct(aurEff->GetAmountAsInt());
    }

    void Register() override
    {
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_warr_veteran_vitality::CheckProc, EFFECT_0, SPELL_AURA_PROC_TRIGGER_SPELL);
    }
};

void AddSC_warrior_spell_scripts()
{
    RegisterSpellScript(spell_warr_armored_to_the_teeth);
    RegisterSpellScript(spell_warr_berserker_rage_fearless);
    RegisterSpellScript(spell_warr_bladestorm_violent_euphoria);
    RegisterSpellScript(spell_warr_bladestorm_imminent_demise);
    RegisterSpellScript(spell_warr_recklessness_rampaging_berserker);
    RegisterSpellScript(spell_warr_war_machine_rage);
    RegisterSpellScript(spell_warr_lightning_strikes);
    RegisterSpellScript(spell_warr_slayers_dominance);
    RegisterSpellScript(spell_warr_sudden_death_spent);
    RegisterSpellScript(spell_warr_overwhelming_blades);
    RegisterSpellScript(spell_warr_heroic_might);
    RegisterSpellScript(spell_warr_bladestorm_unhinged);
    RegisterSpellScript(spell_warr_bladestorm_strike_unhinged);
    RegisterSpellScript(spell_warr_bladestorm_strike_rage);
    RegisterSpellScript(spell_warr_anger_management_proc);
    RegisterSpellScript(spell_warr_ashen_juggernaut);
    RegisterSpellScript(spell_warr_bloodsurge);
    RegisterSpellScript(spell_warr_bloodthirst);
    RegisterSpellScript(spell_warr_bloodthirst_enrage);
    RegisterSpellScript(spell_warr_brutal_finish);
    RegisterSpellScript(spell_warr_brutal_vitality);
    RegisterSpellScript(spell_warr_charge);
    RegisterSpellScript(spell_warr_charge_drop_fire_periodic);
    RegisterSpellScript(spell_warr_charge_effect);
    RegisterSpellScript(spell_warr_cold_steel_hot_blood_bloodthirst);
    RegisterSpellScript(spell_warr_colossus_smash);
    RegisterSpellScript(spell_warr_critical_thinking);
    RegisterSpellScript(spell_warr_defensive_stance);
    RegisterSpellScript(spell_warr_stance_mastery);
    RegisterSpellScriptWithArgs((spell_warr_stance_mastery_effect<EFFECT_3, SPELL_AURA_ADD_PCT_MODIFIER>), "spell_warr_battle_stance");
    RegisterSpellScriptWithArgs((spell_warr_stance_mastery_effect<EFFECT_5, SPELL_AURA_MOD_MELEE_HASTE_NO_REGEN>), "spell_warr_berserker_stance");
    RegisterSpellScript(spell_warr_deft_experience);
    RegisterSpellScript(spell_warr_devastator);
    RegisterSpellScript(spell_warr_enrage_proc);
    RegisterSpellScript(spell_warr_execute);
    RegisterSpellScript(spell_warr_execute_damage);
    RegisterSpellScript(spell_warr_execute_refund_rage);
    RegisterSpellScript(spell_warr_frenzied_enrage);
    RegisterSpellScript(spell_warr_frothing_berserker);
    RegisterSpellScript(spell_warr_field_dressing);
    RegisterSpellScript(spell_warr_fueled_by_violence);
    RegisterSpellScript(spell_warr_heroic_leap);
    RegisterSpellScript(spell_warr_heroic_leap_damage);
    RegisterSpellScript(spell_warr_impending_victory);
    RegisterSpellScript(spell_warr_improved_whirlwind);
    RegisterSpellScript(spell_warr_improved_whirlwind_cleave);
    RegisterSpellScript(spell_warr_intervene);
    RegisterSpellScript(spell_warr_intervene_charge);
    RegisterSpellScript(spell_warr_intimidating_shout);
    RegisterSpellScript(spell_warr_intimidating_shout_menace_knock_back);
    RegisterSpellScript(spell_warr_invigorating_fury);
    RegisterSpellScript(spell_warr_item_t10_prot_4p_bonus);
    RegisterSpellScript(spell_warr_keep_your_feet_on_the_ground);
    RegisterSpellScript(spell_warr_kill_or_be_killed);
    RegisterSpellScript(spell_warr_kill_or_be_killed_target);
    RegisterSpellScript(spell_warr_kill_or_be_killed_warrior);
    RegisterSpellScript(spell_warr_meat_cleaver_damage_bonus);
    RegisterSpellScript(spell_warr_meat_cleaver_damage_bonus_thunder_clap);
    RegisterSpellScript(spell_warr_mortal_strike);
    RegisterSpellScript(spell_warr_master_of_warfare);
    RegisterSpellScript(spell_warr_master_of_warfare_stack);
    RegisterSpellScript(spell_warr_rend_bleed);
    RegisterSpellScript(spell_warr_arms_12_1_class_set_2pc_slam);
    RegisterSpellScript(spell_warr_arms_12_1_class_set_2pc_concussive_slam);
    RegisterSpellScript(spell_warr_12_1_class_set_spent_buff);
    RegisterSpellScript(spell_warr_fury_12_1_class_set_2pc);
    RegisterSpellScript(spell_warr_fury_12_1_class_set_4pc);
    RegisterSpellScript(spell_warr_protection_12_1_class_set_revenge);
    RegisterSpellScript(spell_warr_protection_12_1_class_set_ravager);
    RegisterSpellScript(spell_warr_overpowering_finish);
    RegisterSpellScript(spell_warr_pain_and_gain_heal);
    RegisterSpellScript(spell_warr_powerful_enrage);
    RegisterSpellScript(spell_warr_spite);
    RegisterSpellScript(spell_warr_slayers_malice);
    RegisterSpellScript(spell_warr_barbaric_training);
    RegisterSpellScript(spell_warr_raging_blow_cooldown_reset);
    RegisterSpellScript(spell_warr_rallying_cry);
    RegisterSpellScript(spell_warr_rampaging_ruin);
    RegisterSpellScript(spell_warr_hack_and_slash);
    RegisterSpellScript(spell_warr_rumbling_earth);
    RegisterSpellScript(spell_warr_second_wind);
    RegisterSpellScript(spell_warr_second_wind_458245);
    RegisterSpellScript(spell_warr_shield_block);
    RegisterSpellScript(spell_warr_shield_charge);
    RegisterSpellScript(spell_warr_shockwave);
    RegisterSpellScript(spell_warr_storm_bolt);
    RegisterSpellScript(spell_warr_storm_bolts);
    RegisterSpellScript(spell_warr_strategist);
    RegisterSpellScript(spell_warr_ignore_pain);
    RegisterSpellScript(spell_warr_violent_outburst);
    RegisterSpellScript(spell_warr_violent_outburst_buff);
    RegisterSpellScript(spell_warr_sudden_death);
    RegisterSpellScript(spell_warr_surge_of_adrenaline);
    RegisterSpellScript(spell_warr_sweeping_strikes);
    RegisterSpellScript(spell_warr_tactician);
    RegisterSpellScript(spell_warr_opportunist_buff);
    RegisterSpellScript(spell_warr_executioner_show_no_mercy);
    RegisterSpellScript(spell_warr_battle_shout_battlefield_commander);
    RegisterSpellScript(spell_warr_culling_cyclone);
    RegisterSpellScript(spell_warr_sweeping_strikes_cast);
    RegisterSpellScript(spell_warr_sweeping_strikes_hit);
    RegisterSpellScript(spell_warr_collateral_damage_buff);
    RegisterSpellScript(spell_warr_tenderize);
    RegisterSpellAndAuraScriptPair(spell_warr_thunder_blast, spell_warr_thunder_blast_aura);
    RegisterSpellScript(spell_warr_thunder_clap);
    RegisterSpellScript(spell_warr_thunder_clap_rend);
    RegisterSpellScript(spell_warr_titanic_rage);
    RegisterSpellScript(spell_warr_trauma);
    RegisterSpellScript(spell_warr_t3_prot_8p_bonus);
    RegisterSpellScript(spell_warr_unbridled_ferocity);
    RegisterSpellScript(spell_warr_vicious_contempt);
    RegisterSpellScript(spell_warr_victorious_state);
    RegisterSpellScript(spell_warr_victory_rush);
    RegisterSpellScript(spell_warr_warriors_wrath);
    RegisterSpellScript(spell_warr_wrecking_throw);
    RegisterSpellScript(spell_warr_mortal_wounds);
    RegisterSpellScript(spell_warr_fervor_of_battle);
    RegisterSpellScript(spell_warr_cleave_reap_the_storm);
    RegisterSpellScript(spell_warr_reap_the_storm);
    RegisterSpellScript(spell_warr_fervor_of_battle_slam);
    RegisterSpellScript(spell_warr_dreadnaught);
    RegisterSpellScript(spell_warr_dreadnaught_damage);
    RegisterSpellScript(spell_warr_demolish);
    RegisterSpellScript(spell_warr_demolish_strike);
    RegisterSpellScript(spell_warr_colossal_might);
    RegisterSpellScript(spell_warr_wrecked);
    RegisterSpellScript(spell_warr_colossal_might_cleave);
    RegisterSpellScript(spell_warr_one_against_many);
    RegisterSpellScript(spell_warr_veteran_vitality);
}
