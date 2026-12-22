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
 * Scripts for spells with SPELLFAMILY_EVOKER and SPELLFAMILY_GENERIC spells used by evoker players.
 * Ordered alphabetically using scriptname.
 * Scriptnames of files in this file should be prefixed with "spell_evo_".
 */

#include "BotEventLog.h"
#include "AreaTrigger.h"
#include "AreaTriggerAI.h"
#include "CellImpl.h"
#include "BotCombatMetrics.h"
#include "Containers.h"
#include "DB2Stores.h"
#include "G3DPosition.hpp"
#include "GridNotifiersImpl.h"
#include "Group.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "ScriptMgr.h"
#include "Spell.h"
#include "SpellAuraEffects.h"
#include "SpellHistory.h"
#include "SpellMgr.h"
#include "SpellScript.h"
#include "TaskScheduler.h"

enum EvokerSpells
{
    SPELL_EVOKER_AZURE_ESSENCE_BURST            = 375721,
    SPELL_EVOKER_BLAST_FURNACE                  = 375510,
    SPELL_EVOKER_BLESSING_OF_THE_BRONZE_DK      = 381732,
    SPELL_EVOKER_BLESSING_OF_THE_BRONZE_DH      = 381741,
    SPELL_EVOKER_BLESSING_OF_THE_BRONZE_DRUID   = 381746,
    SPELL_EVOKER_BLESSING_OF_THE_BRONZE_EVOKER  = 381748,
    SPELL_EVOKER_BLESSING_OF_THE_BRONZE_HUNTER  = 381749,
    SPELL_EVOKER_BLESSING_OF_THE_BRONZE_MAGE    = 381750,
    SPELL_EVOKER_BLESSING_OF_THE_BRONZE_MONK    = 381751,
    SPELL_EVOKER_BLESSING_OF_THE_BRONZE_PALADIN = 381752,
    SPELL_EVOKER_BLESSING_OF_THE_BRONZE_PRIEST  = 381753,
    SPELL_EVOKER_BLESSING_OF_THE_BRONZE_ROGUE   = 381754,
    SPELL_EVOKER_BLESSING_OF_THE_BRONZE_SHAMAN  = 381756,
    SPELL_EVOKER_BLESSING_OF_THE_BRONZE_WARLOCK = 381757,
    SPELL_EVOKER_BLESSING_OF_THE_BRONZE_WARRIOR = 381758,
    SPELL_EVOKER_BURNOUT                        = 375802,
    SPELL_EVOKER_CALL_OF_YSERA_TALENT           = 373834,
    SPELL_EVOKER_CALL_OF_YSERA                  = 373835,
    SPELL_EVOKER_CAUSALITY                      = 375777,
    SPELL_EVOKER_DEEP_BREATH_DAMAGE             = 353759,
    SPELL_EVOKER_DISINTEGRATE                   = 356995,
    SPELL_EVOKER_MASS_DISINTEGRATE              = 436335,
    SPELL_EVOKER_MASS_DISINTEGRATE_STACKS       = 436336,
    SPELL_EVOKER_BOMBARDMENTS                   = 434300,
    SPELL_EVOKER_BOMBARDMENTS_MARK              = 434473,
    SPELL_EVOKER_BOMBARDMENT                    = 434481,
    SPELL_EVOKER_MANEUVERABILITY                = 433871,
    SPELL_EVOKER_MANEUVERABILITY_BURN           = 441172,
    SPELL_EVOKER_EMERALD_BLOSSOM_HEAL           = 355916,
    SPELL_EVOKER_ENERGIZING_FLAME               = 400006,
    SPELL_EVOKER_ESSENCE_BURST                  = 359618,
    SPELL_EVOKER_FIRESTORM_DAMAGE               = 369374,
    SPELL_EVOKER_ETERNITY_SURGE                 = 359073,
    SPELL_EVOKER_ETERNITY_SURGE_DAMAGE          = 359077,
    SPELL_EVOKER_ETERNITY_SURGE_FONT_OF_MAGIC   = 382411,
    SPELL_EVOKER_FONT_OF_MAGIC_DEVASTATION      = 411212,
    SPELL_EVOKER_DEVASTATION_SET_2PC            = 1296639,
    SPELL_EVOKER_PRESERVATION_SET_2PC           = 1296641,
    SPELL_EVOKER_ETERNITYS_SPAN                 = 375757,
    SPELL_EVOKER_SCINTILLATION                  = 370821,
    SPELL_EVOKER_SHATTERING_STARS               = 1265802,
    SPELL_EVOKER_SHATTERING_STAR                = 1265804,
    SPELL_EVOKER_STAR_SALVO                     = 1265826,
    SPELL_EVOKER_DREAM_BREATH_HEAL              = 355941,
    SPELL_EVOKER_DREAM_BREATH_ECHO              = 376788,
    SPELL_EVOKER_ECHO                           = 364343,
    SPELL_EVOKER_PRESERVATION_ESSENCE_BURST     = 369297,
    SPELL_EVOKER_PRESERVATION_ESSENCE_BURST_BUFF = 369299,
    SPELL_EVOKER_REVERSION                      = 366155,
    SPELL_EVOKER_MERITHRAS_BLESSING_BUFF        = 1256579,
    SPELL_EVOKER_REVERSION_ECHO                 = 367364,
    SPELL_EVOKER_SPIRITBLOOM_HEAL               = 367230,
    SPELL_EVOKER_SPIRITBLOOM_BOUNCE_HEAL        = 367231,
    SPELL_EVOKER_FIRE_BREATH                    = 357208,
    SPELL_EVOKER_FIRE_BREATH_DAMAGE             = 357209,
    SPELL_EVOKER_GLIDE_KNOCKBACK                = 358736,
    SPELL_EVOKER_HOVER                          = 358267,
    SPELL_EVOKER_LANDSLIDE_AREATRIGGER          = 363800,
    SPELL_EVOKER_LANDSLIDE_ROOT                 = 355689,
    SPELL_EVOKER_LIVING_FLAME                   = 361469,
    SPELL_EVOKER_LIVING_FLAME_DAMAGE            = 361500,
    SPELL_EVOKER_LIVING_FLAME_HEAL              = 361509,
    SPELL_EVOKER_PANACEA_HEAL                   = 387763,
    SPELL_EVOKER_PANACEA_TALENT                 = 387761,
    SPELL_EVOKER_PERMEATING_CHILL_TALENT        = 370897,
    SPELL_EVOKER_PYRE_DAMAGE                    = 357212,
    SPELL_EVOKER_RUBY_EMBERS                    = 365937,
    SPELL_EVOKER_RUBY_ESSENCE_BURST             = 376872,
    SPELL_EVOKER_SCOURING_FLAME                 = 378438,
    SPELL_EVOKER_SNAPFIRE                       = 370818,
    SPELL_EVOKER_SOAR_RACIAL                    = 369536,
    SPELL_EVOKER_VERDANT_EMBRACE_HEAL           = 361195,
    SPELL_EVOKER_VERDANT_EMBRACE_JUMP           = 373514,
    SPELL_EVOKER_IRIDESCENCE                    = 370867,
    SPELL_EVOKER_IRIDESCENCE_RED                = 386353,
    SPELL_EVOKER_IRIDESCENCE_BLUE               = 386399,
    SPELL_EVOKER_POWER_SWELL                    = 370839,
    SPELL_EVOKER_POWER_SWELL_BUFF               = 376850,
    SPELL_EVOKER_UNRELENTING_SIEGE              = 441246,
    SPELL_EVOKER_UNRELENTING_SIEGE_BUFF         = 441248
};

enum EvokerSpellLabels
{
    SPELL_LABEL_EVOKER_BLUE                 = 1465,
};

enum EvokerSpellVisuals
{
    SPELL_VISUAL_KIT_EVOKER_VERDANT_EMBRACE_JUMP    = 152557,
};

// 362969 - Azure Strike (blue)
class spell_evo_azure_strike : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        targets.remove(GetExplTargetUnit());
        Trinity::Containers::RandomResize(targets, GetEffectInfo(EFFECT_0).CalcValueAsInt(GetCaster()) - 1);
        targets.push_back(GetExplTargetUnit());
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_evo_azure_strike::FilterTargets, EFFECT_1, TARGET_UNIT_DEST_AREA_ENEMY);
    }
};

// 381732 - Blessing of the Bronze (Bronze)
// 381741 - Blessing of the Bronze (Bronze)
// 381746 - Blessing of the Bronze (Bronze)
// 381748 - Blessing of the Bronze (Bronze)
// 381749 - Blessing of the Bronze (Bronze)
// 381750 - Blessing of the Bronze (Bronze)
// 381751 - Blessing of the Bronze (Bronze)
// 381752 - Blessing of the Bronze (Bronze)
// 381753 - Blessing of the Bronze (Bronze)
// 381754 - Blessing of the Bronze (Bronze)
// 381756 - Blessing of the Bronze (Bronze)
// 381757 - Blessing of the Bronze (Bronze)
// 381758 - Blessing of the Bronze (Bronze)
class spell_evo_blessing_of_the_bronze : public SpellScript
{
    void RemoveInvalidTargets(std::list<WorldObject*>& targets) const
    {
        targets.remove_if([&](WorldObject const* target)
        {
            Unit const* unitTarget = target->ToUnit();
            if (!unitTarget)
                return true;

            switch (GetSpellInfo()->Id)
            {
                case SPELL_EVOKER_BLESSING_OF_THE_BRONZE_DK: return unitTarget->GetClass() != CLASS_DEATH_KNIGHT;
                case SPELL_EVOKER_BLESSING_OF_THE_BRONZE_DH: return unitTarget->GetClass() != CLASS_DEMON_HUNTER;
                case SPELL_EVOKER_BLESSING_OF_THE_BRONZE_DRUID: return unitTarget->GetClass() != CLASS_DRUID;
                case SPELL_EVOKER_BLESSING_OF_THE_BRONZE_EVOKER: return unitTarget->GetClass() != CLASS_EVOKER;
                case SPELL_EVOKER_BLESSING_OF_THE_BRONZE_HUNTER: return unitTarget->GetClass() != CLASS_HUNTER;
                case SPELL_EVOKER_BLESSING_OF_THE_BRONZE_MAGE: return unitTarget->GetClass() != CLASS_MAGE;
                case SPELL_EVOKER_BLESSING_OF_THE_BRONZE_MONK: return unitTarget->GetClass() != CLASS_MONK;
                case SPELL_EVOKER_BLESSING_OF_THE_BRONZE_PALADIN: return unitTarget->GetClass() != CLASS_PALADIN;
                case SPELL_EVOKER_BLESSING_OF_THE_BRONZE_PRIEST: return unitTarget->GetClass() != CLASS_PRIEST;
                case SPELL_EVOKER_BLESSING_OF_THE_BRONZE_ROGUE: return unitTarget->GetClass() != CLASS_ROGUE;
                case SPELL_EVOKER_BLESSING_OF_THE_BRONZE_SHAMAN: return unitTarget->GetClass() != CLASS_SHAMAN;
                case SPELL_EVOKER_BLESSING_OF_THE_BRONZE_WARLOCK: return unitTarget->GetClass() != CLASS_WARLOCK;
                case SPELL_EVOKER_BLESSING_OF_THE_BRONZE_WARRIOR: return unitTarget->GetClass() != CLASS_WARRIOR;
                default:
                    break;
            }
            return true;
        });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_evo_blessing_of_the_bronze::RemoveInvalidTargets, EFFECT_ALL, TARGET_UNIT_TARGET_ALLY_OR_RAID);
    }
};

// 375801 - Burnout
class spell_evo_burnout : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_EVOKER_BURNOUT });
    }

    static bool CheckProc(AuraScript const&, AuraEffect const* aurEff, ProcEventInfo const& /*eventInfo*/)
    {
        return roll_chance(aurEff->GetAmount());
    }

    static void HandleProc(AuraScript const&, AuraEffect const* /*aurEff*/, ProcEventInfo const& eventInfo)
    {
        eventInfo.GetActor()->CastSpell(eventInfo.GetActor(), SPELL_EVOKER_BURNOUT, TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR);
    }

    void Register() override
    {
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_evo_burnout::CheckProc, EFFECT_0, SPELL_AURA_DUMMY);
        OnEffectProc += AuraEffectProcFn(spell_evo_burnout::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

static constexpr std::array<uint32, 2> CausalityAffectedEmpowerSpells = { SPELL_EVOKER_ETERNITY_SURGE, SPELL_EVOKER_FIRE_BREATH };

// Called by 356995 - Disintegrate (Blue)
class spell_evo_causality_disintegrate : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_EVOKER_CAUSALITY, EFFECT_1 } });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_EVOKER_CAUSALITY);
    }

    void OnTick(AuraEffect const* /*aurEff*/) const
    {
        if (AuraEffect const* causality = GetCaster()->GetAuraEffect(SPELL_EVOKER_CAUSALITY, EFFECT_0))
            for (uint32 spell : CausalityAffectedEmpowerSpells)
                GetCaster()->GetSpellHistory()->ModifyCooldown(spell, Milliseconds(causality->GetAmountAsInt()));
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_evo_causality_disintegrate::OnTick, EFFECT_0, SPELL_AURA_PERIODIC_DAMAGE);
    }
};

// Called by 357212 - Pyre (Red)
class spell_evo_causality_pyre : public SpellScript
{
    static constexpr int64 TargetLimit = 5;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_EVOKER_CAUSALITY, EFFECT_1 } });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_EVOKER_CAUSALITY);
    }

    void HandleCooldown() const
    {
        AuraEffect const* causality = GetCaster()->GetAuraEffect(SPELL_EVOKER_CAUSALITY, EFFECT_1);
        if (!causality)
            return;

        Milliseconds cooldownReduction = Milliseconds(std::min(GetUnitTargetCountForEffect(EFFECT_0), TargetLimit) * causality->GetAmountAsInt());
        for (uint32 spell : CausalityAffectedEmpowerSpells)
            GetCaster()->GetSpellHistory()->ModifyCooldown(spell, cooldownReduction);
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_evo_causality_pyre::HandleCooldown);
    }
};

// 370455 - Charged Blast
class spell_evo_charged_blast : public AuraScript
{
    bool CheckProc(ProcEventInfo& procInfo)
    {
        return procInfo.GetSpellInfo() && procInfo.GetSpellInfo()->HasLabel(SPELL_LABEL_EVOKER_BLUE);
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_evo_charged_blast::CheckProc);
    }
};

// 355913 - Emerald Blossom (Green)
// ID - 23318
struct at_evo_emerald_blossom : AreaTriggerAI
{
    using AreaTriggerAI::AreaTriggerAI;

    void OnRemove() override
    {
        if (Unit* caster = at->GetCaster())
            caster->CastSpell(at->GetPosition(), SPELL_EVOKER_EMERALD_BLOSSOM_HEAL, TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR);
    }
};

// 355916 - Emerald Blossom (Green)
class spell_evo_emerald_blossom_heal : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_1 } });
    }

    void FilterTargets(std::list<WorldObject*>& targets) const
    {
        uint32 const maxTargets = uint32(GetSpellInfo()->GetEffect(EFFECT_1).CalcValueAsInt(GetCaster()));
        Trinity::SelectRandomInjuredTargets(targets, maxTargets, true);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_evo_emerald_blossom_heal::FilterTargets, EFFECT_0, TARGET_UNIT_DEST_AREA_ALLY);
    }
};

// Called by 362969 - Azure Strike
// Called by 361469 - Living Flame (Red) and 431443 - Chrono Flames
// Called by 366155 - Reversion (Green)
// The trigger also serves Preservation's Essence Burst 369297 - its EFFECT_0 (20) is Living Flame's chance and
// its EFFECT_1 (15) Reversion's, and the buff it grants is 369299 (the next Echo / Emerald Blossom / Disintegrate costs
// no Essence and no mana; the spell_proc row drops its one charge on the cast its modifier changed).
class spell_evo_essence_burst_trigger : public SpellScript
{
public:
    explicit spell_evo_essence_burst_trigger(uint32 talentAuraId, SpellEffIndex chanceEffect = EFFECT_0, uint32 buffId = SPELL_EVOKER_ESSENCE_BURST)
        : _talentAuraId(talentAuraId), _chanceEffect(chanceEffect), _buffId(buffId) { }

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { _talentAuraId, _chanceEffect } }) && ValidateSpellInfo({ _buffId });
    }

    bool Load() override
    {
        AuraEffect const* aurEff = GetCaster()->GetAuraEffect(_talentAuraId, _chanceEffect);
        return aurEff && roll_chance(aurEff->GetAmount());
    }

    void HandleEssenceBurst() const
    {
        GetCaster()->CastSpell(GetCaster(), _buffId, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell()
        });
        if (_buffId == SPELL_EVOKER_PRESERVATION_ESSENCE_BURST_BUFF)
            if (Player* bot = GetCaster()->ToPlayer())
                if (bot->GetSession() && bot->GetSession()->IsBotSession())
                    BotEvent("Combat", "proc", "essence_burst").Bot(bot).Str("what", "gained").UInt("spell", GetSpellInfo()->Id)
                        .UInt("buff", _buffId).Bool("up", GetCaster()->HasAura(_buffId)).Emit();
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_evo_essence_burst_trigger::HandleEssenceBurst);
    }

    uint32 _talentAuraId;
    SpellEffIndex _chanceEffect;
    uint32 _buffId;
};

// 369299 Essence Burst (Preservation) - the buff
// One Combat.proc.essence_burst row for a bot per stack a discounted cast spends (`consumed`: spell_proc 369299 drops one of up
// to two stacks, PROC_ATTR_USE_STACKS_FOR_CHARGES) and per removal without a cast (`expired` at the end of its 15 s, else `removed`).
class spell_evo_preservation_essence_burst_buff : public AuraScript
{
    void HandleConsumed(ProcEventInfo& /*eventInfo*/) const
    {
        Unit* flameTarget = SetBonusFlameTarget(GetTarget());
        if (flameTarget)
            GetTarget()->CastSpell(flameTarget, SPELL_EVOKER_LIVING_FLAME, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_FULL_MASK
            });

        Report("consumed", AURA_REMOVE_BY_DEFAULT);
        Player* bot = GetTarget()->ToPlayer();
        if (flameTarget && bot && bot->GetSession() && bot->GetSession()->IsBotSession())
            BotEvent("Combat", "proc", "set_bonus").Bot(bot).UInt("set_spell", SPELL_EVOKER_PRESERVATION_SET_2PC)
                .UInt("spell", SPELL_EVOKER_LIVING_FLAME).Str("target", flameTarget->GetName()).Emit();
    }

    void AfterRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/) const
    {
        // the last stack's spend removes the aura in the default mode and is reported by HandleConsumed
        AuraRemoveMode const removeMode = GetTargetApplication()->GetRemoveMode();
        if (removeMode != AURA_REMOVE_BY_DEFAULT)
            Report(removeMode == AURA_REMOVE_BY_EXPIRE ? "expired" : "removed", removeMode);
    }

    void Report(char const* what, AuraRemoveMode removeMode) const
    {
        Player* bot = GetTarget()->ToPlayer();
        if (bot && bot->GetSession() && bot->GetSession()->IsBotSession())
            BotEvent("Combat", "proc", "essence_burst").Bot(bot).Str("what", what).UInt("buff", GetId()).UInt("remove_mode", uint32(removeMode)).Emit();
    }

    // The Preservation 12.1 class set 2pc: consuming Essence Burst sends a Living Flame at the evoker's target, or at the
    // most injured ally within the flame's range when that target is a friend at full health.
    static Unit* SetBonusFlameTarget(Unit* evoker)
    {
        if (!evoker->HasAura(SPELL_EVOKER_PRESERVATION_SET_2PC))
            return nullptr;
        Player* player = evoker->ToPlayer();
        Unit* target = player ? player->GetSelectedUnit() : evoker->GetVictim();
        if (target && target->IsAlive() && evoker->IsValidAttackTarget(target))
            return target;
        if (target && target->IsAlive() && evoker->IsValidAssistTarget(target) && !target->IsFullHealth())
            return target;

        SpellInfo const* flame = sSpellMgr->AssertSpellInfo(SPELL_EVOKER_LIVING_FLAME, DIFFICULTY_NONE);
        std::list<Unit*> allies;
        Trinity::AnyFriendlyUnitInObjectRangeCheck check(evoker, evoker, flame->GetMaxRange(true, evoker));
        Trinity::UnitListSearcher searcher(evoker, allies, check);
        Cell::VisitAllObjects(evoker, searcher, flame->GetMaxRange(true, evoker));
        Unit* best = nullptr;
        for (Unit* ally : allies)
            if (ally->IsAlive() && !ally->IsFullHealth() && evoker->IsValidAssistTarget(ally)
                && (!best || ally->GetHealthPct() < best->GetHealthPct()))
                best = ally;
        return best;
    }

    void Register() override
    {
        OnProc += AuraProcFn(spell_evo_preservation_essence_burst_buff::HandleConsumed);
        AfterEffectRemove += AuraEffectRemoveFn(spell_evo_preservation_essence_burst_buff::AfterRemove, EFFECT_0, SPELL_AURA_ADD_PCT_MODIFIER, AURA_EFFECT_HANDLE_REAL);
    }
};

// 1256577 - Merithra's Blessing
// Only an Essence ability (a spell with an Essence power cost) rolls the talent's chance; the spell_proc row
// (cast phase) gives one roll per cast.
class spell_evo_merithras_blessing : public AuraScript
{
    bool CheckProc(ProcEventInfo& procInfo)
    {
        SpellInfo const* spellInfo = procInfo.GetSpellInfo();
        if (!spellInfo)
            return false;
        for (SpellPowerEntry const* power : spellInfo->PowerCosts)
            if (power && power->PowerType == POWER_ESSENCE)
                return true;
        return false;
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_evo_merithras_blessing::CheckProc);
    }
};

// 1256581 - Merithra's Blessing (Reversion upgraded)
// The cast uses up the infused Reversion: the override buff is removed from the caster.
class spell_evo_merithras_blessing_cast : public SpellScript
{
    void ConsumeBuff() const
    {
        GetCaster()->RemoveAurasDueToSpell(SPELL_EVOKER_MERITHRAS_BLESSING_BUFF);
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_evo_merithras_blessing_cast::ConsumeBuff);
    }
};

// 364343 Echo (Green)
// Essence Burst 369299 EFFECT_2 adds 35% to Echo's EFFECT_1 (the copy percent, 70 -> 94). The buff's one charge drops at
// the cast phase (spell_proc 369299), before the Echo lands and its aura computes EFFECT_1, so the modifier is gone by then. The
// percent is read before the cast and applied to the landed Echo aura.
class spell_evo_echo : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_1 }, { SPELL_EVOKER_PRESERVATION_ESSENCE_BURST_BUFF, EFFECT_2 } });
    }

    void ReadEssenceBurst()
    {
        if (AuraEffect const* burst = GetCaster()->GetAuraEffect(SPELL_EVOKER_PRESERVATION_ESSENCE_BURST_BUFF, EFFECT_2))
            if (GetSpell()->m_appliedMods.contains(burst->GetBase()))
                _bonusPct = burst->GetAmountAsInt();
    }

    void ApplyEssenceBurst() const
    {
        if (!_bonusPct)
            return;
        Aura* echo = GetHitAura();
        AuraEffect* copyPct = echo ? echo->GetEffect(EFFECT_1) : nullptr;
        if (!copyPct)
            return;
        int32 const base = GetEffectInfo(EFFECT_1).CalcValueAsInt(GetCaster());
        int32 const boosted = base + CalculatePct(base, _bonusPct);
        if (copyPct->GetAmountAsInt() < boosted)
            copyPct->ChangeAmount(boosted);
    }

    void Register() override
    {
        BeforeCast += SpellCastFn(spell_evo_echo::ReadEssenceBurst);
        AfterHit += SpellHitFn(spell_evo_echo::ApplyEssenceBurst);
    }

    int32 _bonusPct = 0;
};

// The three empower spells that had no script. DB2 gives them only a dummy effect + dummy
// aura, so nothing healed or hit. Each casts its payload from OnEmpowerCompleted, like Fire Breath.
// Rank-dependent numbers below are APPROXIMATIONS (no retail tooltip in DB2), see NOTES.md.

// Dream Breath's rank sets how much of its healing comes up front. Retail (12.0+): the HoT lasts 16 / 12 / 8 s
// at rank I / II / III and the total healing is the same at every rank, the higher rank giving more of it at once. The
// heal 355941 carries a 2 s duration in DB2 with a 2 s period (at most one tick), so the duration is set here: 8 / 6 / 4
// ticks of EFFECT_0 (coefficient 0.5352), and the instant EFFECT_2 (coefficient 0.9216) gets the ticks a higher rank
// drops: up front = 0.9216 + (8 - ticks) x 0.5352 = 0.92 / 1.99 / 3.06, total about 5.2 x spell power at each rank.
// APPROXIMATION: the tick count per rank is the wiki's (unconfirmed for rank III) and the equal total is reached by moving
// the dropped ticks into the instant heal; retail's exact split is not in the client data.
struct DreamBreathRank
{
    int32 Rank = 1;
    int32 Ticks = 8;

    static constexpr int32 MaxTicks = 8;
    static constexpr int32 TickMs = 2000;
    static constexpr float TickCoefficient = 0.5352f;
    static constexpr float UpfrontCoefficient = 0.9216f;

    static DreamBreathRank For(int32 rank)
    {
        rank = std::clamp(rank, 1, 3);
        return { rank, MaxTicks - (rank - 1) * 2 };
    }
    /// The instant heal's multiplier that moves the dropped ticks up front (1.0 at rank I).
    float UpfrontMultiplier() const { return 1.0f + float(MaxTicks - Ticks) * TickCoefficient / UpfrontCoefficient; }
};

/// The echo marker a Living Flame / Verdant Embrace heal carries when it is the copy an Echo produced, so the copy
/// heals at the Echo's percent and does not consume another Echo.
struct EvokerEchoCopy
{
    int32 Pct = 70;
};

/// A bot's Dream Breath faces the injured party. The heal's cone (TARGET_UNIT_CONE_ALLY, 90 degrees, 41 yd)
/// opens along the caster's orientation, and a bot casting it on itself faces its enemy, so the party members off that
/// line were missed. Before the payload the bot turns to the bearing of the group member whose 90-degree arc holds the most
/// injured members (most missing health as the tie-break). A real player aims the cone with the client; only a bot is turned.
static void AimDreamBreathAtParty(Unit* caster, float coneDegrees, float range)
{
    Player* player = caster->ToPlayer();
    if (!player || !player->GetSession() || !player->GetSession()->IsBotSession())
        return;
    Group* group = player->GetGroup();
    if (!group)
        return;

    std::vector<Unit*> members;
    for (GroupReference const& ref : group->GetMembers())
        if (Player* member = ref.GetSource())
            if (member != caster && member->IsAlive() && member->IsInMap(caster) && caster->IsWithinDist(member, range))
                members.push_back(member);
    if (members.empty())
        return;

    float const arc = DegToRad(coneDegrees);
    float bestAngle = caster->GetOrientation();
    std::pair<int32, float> best = { -1, 0.0f };
    for (Unit const* axis : members)
    {
        Position const source(caster->GetPositionX(), caster->GetPositionY(), caster->GetPositionZ(), caster->GetAbsoluteAngle(axis));
        std::pair<int32, float> score = { 0, 0.0f };
        for (Unit const* member : members)
            if (source.HasInArc(arc, member) && member->GetHealth() < member->GetMaxHealth())
            {
                ++score.first;
                score.second += 100.0f - member->GetHealthPct();
            }
        if (score > best)
        {
            best = score;
            bestAngle = source.GetOrientation();
        }
    }
    if (best.first > 0)
        caster->SetOrientation(bestAngle);
}

// 355936 Dream Breath (Green)
// 382614 Dream Breath (Green)
class spell_evo_dream_breath : public SpellScript
{
public:
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_EVOKER_DREAM_BREATH_HEAL });
    }

    void OnComplete(int32 completedStageCount) const
    {
        DreamBreathRank const rank = DreamBreathRank::For(completedStageCount);
        SpellInfo const* heal = sSpellMgr->AssertSpellInfo(SPELL_EVOKER_DREAM_BREATH_HEAL, GetCastDifficulty());
        float const coneDegrees = heal->ConeAngle > 0.0f ? heal->ConeAngle : 90.0f;
        float const range = heal->GetEffect(EFFECT_0).CalcRadius(GetCaster()).Max;
        AimDreamBreathAtParty(GetCaster(), coneDegrees, range > 0.0f ? range : 30.0f);

        GetCaster()->CastSpell(GetCaster(), SPELL_EVOKER_DREAM_BREATH_HEAL, CastSpellExtraArgs()
            .SetTriggeringSpell(GetSpell())
            .SetTriggerFlags(TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR)
            .AddSpellMod(SPELLVALUE_DURATION, rank.Ticks * DreamBreathRank::TickMs)
            .SetCustomArg(rank));
        if (sBotCombatMetrics->IsEmpowerDebug() && GetCaster()->IsPlayer())
        {
            Aura const* hot = GetCaster()->GetAura(SPELL_EVOKER_DREAM_BREATH_HEAL);
            if (GetCaster()->ToPlayer()->GetSession()->IsBotSession())
                BotEvent("Combat", "rotation", "empower").Bot(GetCaster()->ToPlayer()).Str("what", "dream_breath_payload")
                    .UInt("cast", GetSpell()->m_castId.GetCounter()).UInt("spell", GetSpellInfo()->Id).Int("rank", completedStageCount)
                    .Int("ticks", rank.Ticks).Int("caster_aura_ms", hot ? hot->GetMaxDuration() : -1).Emit();
        }
    }

    void Register() override
    {
        OnEmpowerCompleted += SpellOnEmpowerStageCompletedFn(spell_evo_dream_breath::OnComplete);
    }
};

// 355941 Dream Breath (Green) - the heal
// The cone (TARGET_UNIT_CONE_ALLY) and the 8 yd area around the caster (TARGET_UNIT_DEST_AREA_ALLY) took every
// friendly unit, so a Stockade breath spent its targets on full-health guards. The targets are the caster's group or raid
// members (the caster included), injured first (lowest health percent), at most EFFECT_1's count (6: the caster and five).
// The instant heal carries the rank's up-front multiplier (DreamBreathRank).
class spell_evo_dream_breath_heal : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_2 } });
    }

    void FilterTargets(std::list<WorldObject*>& targets) const
    {
        Unit* caster = GetCaster();
        targets.remove_if([caster](WorldObject const* object)
        {
            Unit const* unit = object->ToUnit();
            return !unit || (unit != caster && !(unit->IsPlayer() && caster->IsInRaidWith(unit)));
        });
        std::vector<Unit*> ordered;
        for (WorldObject* object : targets)
            ordered.push_back(object->ToUnit());
        std::ranges::stable_sort(ordered, [](Unit const* a, Unit const* b) { return a->GetHealthPct() < b->GetHealthPct(); });
        size_t const maxTargets = size_t(std::max<int32>(1, GetEffectInfo(EFFECT_1).CalcValueAsInt(caster)));
        if (ordered.size() > maxTargets)
            ordered.resize(maxTargets);
        targets.assign(ordered.begin(), ordered.end());
    }

    void UpfrontHealing(SpellEffectInfo const& /*spellEffectInfo*/, Unit* /*victim*/, int32& /*healing*/, int32& /*flatMod*/, float& pctMod) const
    {
        if (DreamBreathRank const* rank = std::any_cast<DreamBreathRank>(&GetSpell()->m_customArg))
            pctMod *= rank->UpfrontMultiplier();
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_evo_dream_breath_heal::FilterTargets, EFFECT_0, TARGET_UNIT_CONE_ALLY);
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_evo_dream_breath_heal::FilterTargets, EFFECT_0, TARGET_UNIT_DEST_AREA_ALLY);
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_evo_dream_breath_heal::FilterTargets, EFFECT_2, TARGET_UNIT_CONE_ALLY);
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_evo_dream_breath_heal::FilterTargets, EFFECT_2, TARGET_UNIT_DEST_AREA_ALLY);
        CalcHealing += SpellCalcHealingFn(spell_evo_dream_breath_heal::UpfrontHealing);
    }
};

// The Echo copies' percent. A copy cast carries it in its EFFECT_0 base points (both copies' HoT effect has
// base points 0 and takes its healing from the bonus coefficient), the AuraScript reads it back, keeps it and sets the
// amount to 0, then scales every tick by it. A copy cast without it heals at Echo's DB2 percent (EFFECT_1 of 364343).
static int32 EchoPctFromBasePoints(SpellEffectValue& amount)
{
    int32 pct = int32(amount);
    amount = 0;
    if (pct <= 0)
        if (SpellInfo const* echo = sSpellMgr->GetSpellInfo(SPELL_EVOKER_ECHO, DIFFICULTY_NONE))
            pct = echo->GetEffect(EFFECT_1).CalcValueAsInt();
    return pct > 0 ? pct : 70;
}

// 366155 Reversion (Green)
// 367364 Reversion (Green) - the Echo copy
// EFFECT_2 is SPELL_AURA_SCHOOL_ABSORB with amount 0 (MiscValue 127). Unit::CalcAbsorbResist reduces an absorb
// whose amount is >= 0 and removes the aura once it reaches 0 (AURA_REMOVE_BY_ENEMY_SPELL), so the first hit on the target
// took the HoT with it. The amount is -1 here, which the absorb loop treats as script-handled and never removes, and the
// absorb handler absorbs nothing. The Echo copy heals at the Echo's percent (EchoPctFromBasePoints).
// Crit extension (retail: a critical tick extends the HoT) is not modelled: the tick's crit is rolled inside
// AuraEffect::HandlePeriodicHealAurasTick, past every AuraScript hook.
class spell_evo_reversion : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_2 } }) && spellInfo->GetEffect(EFFECT_2).IsAura(SPELL_AURA_SCHOOL_ABSORB);
    }

    void CalcAbsorbAmount(AuraEffect const* /*aurEff*/, SpellEffectValue& amount, bool& canBeRecalculated)
    {
        amount = -1;
        canBeRecalculated = false;
    }

    void Absorb(AuraEffect* /*aurEff*/, DamageInfo& /*dmgInfo*/, uint32& absorbAmount)
    {
        absorbAmount = 0;
    }

    void CalcEchoPct(AuraEffect const* /*aurEff*/, SpellEffectValue& amount, bool& /*canBeRecalculated*/)
    {
        _pct = EchoPctFromBasePoints(amount);
    }

    void EchoHealing(AuraEffect const* /*aurEff*/, Unit* /*victim*/, int32& /*healing*/, int32& /*flatMod*/, float& pctMod) const
    {
        pctMod *= float(_pct) / 100.0f;
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_evo_reversion::CalcAbsorbAmount, EFFECT_2, SPELL_AURA_SCHOOL_ABSORB);
        OnEffectAbsorb += AuraEffectAbsorbFn(spell_evo_reversion::Absorb, EFFECT_2);
        if (m_scriptSpellId == SPELL_EVOKER_REVERSION_ECHO)
        {
            DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_evo_reversion::CalcEchoPct, EFFECT_0, SPELL_AURA_PERIODIC_HEAL);
            DoEffectCalcDamageAndHealing += AuraEffectCalcHealingFn(spell_evo_reversion::EchoHealing, EFFECT_0, SPELL_AURA_PERIODIC_HEAL);
        }
    }

    int32 _pct = 100;
};

// 376788 Dream Breath (Green) - the Echo copy: the HoT at the Echo's percent for the original breath's tick count, the
// instant heal at the Echo's percent and the rank's up-front multiplier.
class spell_evo_dream_breath_echo : public SpellScript
{
    void UpfrontHealing(SpellEffectInfo const& /*spellEffectInfo*/, Unit* /*victim*/, int32& /*healing*/, int32& /*flatMod*/, float& pctMod) const
    {
        if (std::pair<DreamBreathRank, EvokerEchoCopy> const* arg = std::any_cast<std::pair<DreamBreathRank, EvokerEchoCopy>>(&GetSpell()->m_customArg))
            pctMod *= arg->first.UpfrontMultiplier() * float(arg->second.Pct) / 100.0f;
    }

    void Register() override
    {
        CalcHealing += SpellCalcHealingFn(spell_evo_dream_breath_echo::UpfrontHealing);
    }
};

class spell_evo_dream_breath_echo_aura : public AuraScript
{
    void CalcEchoPct(AuraEffect const* /*aurEff*/, SpellEffectValue& amount, bool& /*canBeRecalculated*/)
    {
        _pct = EchoPctFromBasePoints(amount);
    }

    void EchoHealing(AuraEffect const* /*aurEff*/, Unit* /*victim*/, int32& /*healing*/, int32& /*flatMod*/, float& pctMod) const
    {
        pctMod *= float(_pct) / 100.0f;
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_evo_dream_breath_echo_aura::CalcEchoPct, EFFECT_0, SPELL_AURA_PERIODIC_HEAL);
        DoEffectCalcDamageAndHealing += AuraEffectCalcHealingFn(spell_evo_dream_breath_echo_aura::EchoHealing, EFFECT_0, SPELL_AURA_PERIODIC_HEAL);
    }

    int32 _pct = 100;
};

// 361509 Living Flame (Red) - the heal
// 361195 Verdant Embrace (Green) - the heal
// 366155 Reversion (Green)
// 355941 Dream Breath (Green) - the heal
// Echo 364343 had no script, so its aura (EFFECT_1, DUMMY, 70) did nothing. Retail: the caster's next healing
// spell other than Echo and Emerald Blossom that lands on the Echo target consumes the Echo and repeats at its percent
// (70, 94 with Essence Burst's +35% to EFFECT_1). Reversion repeats as its copy 367364 and Dream Breath as 376788 (the
// client's Echo copies, single target); Living Flame and Verdant Embrace have no copy in the client data and are re-cast at
// the percent, marked (EvokerEchoCopy) so the copy consumes nothing. A bot's consumption writes one Combat.heal.echo row
// (spell, copy, target, pct); the copy's heal is its own Combat.heal.done row (the copy id, or the same id for the re-cast).
class spell_evo_echo_consume : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_EVOKER_ECHO, EFFECT_1 } })
            && ValidateSpellInfo({ SPELL_EVOKER_REVERSION_ECHO, SPELL_EVOKER_DREAM_BREATH_ECHO });
    }

    void ConsumeEcho() const
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        if (!caster || !target || std::any_cast<EvokerEchoCopy>(&GetSpell()->m_customArg))
            return;
        AuraEffect const* echo = target->GetAuraEffect(SPELL_EVOKER_ECHO, EFFECT_1, caster->GetGUID());
        if (!echo)
            return;
        int32 const pct = std::max(1, echo->GetAmountAsInt());
        target->RemoveAura(SPELL_EVOKER_ECHO, caster->GetGUID());

        CastSpellExtraArgs args;
        args.SetTriggerFlags(TRIGGERED_FULL_MASK);
        args.SetTriggeringSpell(GetSpell());
        uint32 copy = GetSpellInfo()->Id;
        switch (GetSpellInfo()->Id)
        {
            case SPELL_EVOKER_REVERSION:
                copy = SPELL_EVOKER_REVERSION_ECHO;
                args.AddSpellMod(SPELLVALUE_BASE_POINT0, pct);
                break;
            case SPELL_EVOKER_DREAM_BREATH_HEAL:
            {
                DreamBreathRank rank;
                if (DreamBreathRank const* original = std::any_cast<DreamBreathRank>(&GetSpell()->m_customArg))
                    rank = *original;
                copy = SPELL_EVOKER_DREAM_BREATH_ECHO;
                args.AddSpellMod(SPELLVALUE_BASE_POINT0, pct);
                args.AddSpellMod(SPELLVALUE_DURATION, rank.Ticks * DreamBreathRank::TickMs);
                args.SetCustomArg(std::make_pair(rank, EvokerEchoCopy{ pct }));
                break;
            }
            default:
                args.SetCustomArg(EvokerEchoCopy{ pct });
                break;
        }
        caster->CastSpell(target, copy, args);

        if (Player* bot = caster->ToPlayer())
            if (bot->GetSession() && bot->GetSession()->IsBotSession())
                BotEvent("Combat", "heal", "echo").Bot(bot).UInt("spell", GetSpellInfo()->Id).UInt("copy", copy)
                    .Str("target", target->GetName()).Str("target_guid", target->GetGUID().ToString()).Int("pct", pct)
                    .Real("target_hp_pct", target->GetHealthPct()).Emit();
    }

    void EchoCopyHealing(SpellEffectInfo const& /*spellEffectInfo*/, Unit* /*victim*/, int32& /*healing*/, int32& /*flatMod*/, float& pctMod) const
    {
        if (EvokerEchoCopy const* copy = std::any_cast<EvokerEchoCopy>(&GetSpell()->m_customArg))
            pctMod *= float(copy->Pct) / 100.0f;
    }

    void Register() override
    {
        AfterHit += SpellHitFn(spell_evo_echo_consume::ConsumeEcho);
        // Only the re-cast heals (Living Flame, Verdant Embrace) carry the marker; Reversion has no direct heal effect.
        if (m_scriptSpellId != SPELL_EVOKER_REVERSION && m_scriptSpellId != SPELL_EVOKER_DREAM_BREATH_HEAL)
            CalcHealing += SpellCalcHealingFn(spell_evo_echo_consume::EchoCopyHealing);
    }
};

// 367226 Spiritbloom (Green)
// 382731 Spiritbloom (Green)
class spell_evo_spiritbloom : public SpellScript
{
public:
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_EVOKER_SPIRITBLOOM_HEAL, SPELL_EVOKER_SPIRITBLOOM_BOUNCE_HEAL });
    }

    void OnComplete(int32 completedStageCount) const
    {
        Unit* caster = GetCaster();
        Unit* target = GetExplTargetUnit();
        if (!target || !caster->IsFriendlyTo(target))
            target = caster;

        CastSpellExtraArgs const args = CastSpellExtraArgs()
            .SetTriggeringSpell(GetSpell())
            .SetTriggerFlags(TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR);
        caster->CastSpell(target, SPELL_EVOKER_SPIRITBLOOM_HEAL, args);

        // Retail heals 1/2/3 targets TOTAL at rank 1/2/3: the primary target plus `rank - 1` bounces
        // (approximation: retail picks the lowest-health allies in range), injured allies only
        // (health < max), lowest health first, never the primary target.
        Player* player = caster->ToPlayer();
        Group* group = player ? player->GetGroup() : nullptr;
        if (!group)
            return;

        std::vector<Unit*> allies;
        for (GroupReference const& ref : group->GetMembers())
            if (Player* member = ref.GetSource())
                if (member != target && member->IsAlive() && member->GetHealth() < member->GetMaxHealth() && member->IsInMap(caster) && caster->IsWithinDist(member, 30.0f))
                    allies.push_back(member);
        std::ranges::sort(allies, [](Unit const* a, Unit const* b) { return a->GetHealthPct() < b->GetHealthPct(); });
        size_t const bounces = size_t(std::max<int32>(completedStageCount - 1, 0));
        if (allies.size() > bounces)
            allies.resize(bounces);
        for (Unit* ally : allies)
            caster->CastSpell(ally, SPELL_EVOKER_SPIRITBLOOM_BOUNCE_HEAL, args);
        if (sBotCombatMetrics->IsEmpowerDebug() && caster->IsPlayer())
            if (caster->ToPlayer()->GetSession()->IsBotSession())
                BotEvent("Combat", "rotation", "empower").Bot(caster->ToPlayer()).Str("what", "spiritbloom_payload")
                    .UInt("cast", GetSpell()->m_castId.GetCounter()).UInt("spell", GetSpellInfo()->Id).Int("rank", completedStageCount)
                    .UInt("targets_healed", 1 + allies.size()).Emit();
    }

    void Register() override
    {
        OnEmpowerCompleted += SpellOnEmpowerStageCompletedFn(spell_evo_spiritbloom::OnComplete);
    }
};

// 359073 Eternity Surge (Blue)
// 382411 Eternity Surge (Blue)
// Mass Disintegrate 436335: an empowered spell grants a stack of 436336, whose spell modifier lets the next Disintegrate
// strike extra targets.
// Iridescence 370867: an empower spell grants its color's buff at full stacks (Fire Breath red 386353, Eternity Surge blue
// 386399). Power Swell 370839: an empower spell grants 376850 (Essence regeneration).
static void GrantEmpowerBuffs(Unit* caster, Spell* triggeringSpell, uint32 iridescenceBuff)
{
    CastSpellExtraArgs args;
    args.SetTriggerFlags(TRIGGERED_FULL_MASK).SetTriggeringSpell(triggeringSpell);
    if (caster->HasAura(SPELL_EVOKER_IRIDESCENCE))
    {
        caster->CastSpell(caster, iridescenceBuff, args);
        if (Aura* buff = caster->GetAura(iridescenceBuff, caster->GetGUID()))
            buff->SetStackAmount(buff->CalcMaxStackAmount());
    }
    if (caster->HasAura(SPELL_EVOKER_POWER_SWELL))
        caster->CastSpell(caster, SPELL_EVOKER_POWER_SWELL_BUFF, args);
}

// Unrelenting Siege 441246: its buff 441248 is put on at the evoker's first Azure Strike, Living Flame or Disintegrate in
// combat; the buff's periodic effect adds a stack each second in combat and removes it out of combat.
static void StartUnrelentingSiege(Unit* caster)
{
    if (!caster->IsInCombat() || !caster->HasAura(SPELL_EVOKER_UNRELENTING_SIEGE) || caster->HasAura(SPELL_EVOKER_UNRELENTING_SIEGE_BUFF))
        return;
    caster->CastSpell(caster, SPELL_EVOKER_UNRELENTING_SIEGE_BUFF, TRIGGERED_FULL_MASK);
}

static void GrantMassDisintegrate(Unit* caster, Spell* triggeringSpell)
{
    if (!caster->HasAura(SPELL_EVOKER_MASS_DISINTEGRATE))
        return;
    caster->CastSpell(caster, SPELL_EVOKER_MASS_DISINTEGRATE_STACKS, CastSpellExtraArgsInit{
        .TriggerFlags = TRIGGERED_FULL_MASK,
        .TriggeringSpell = triggeringSpell
    });
}

// The highest empower level of the evoker's Eternity Surge (Font of Magic replaces it with a version of one stage more).
static int32 MaxEternitySurgeLevel(Unit const* caster)
{
    uint32 const spellId = caster->HasAura(SPELL_EVOKER_FONT_OF_MAGIC_DEVASTATION)
        ? SPELL_EVOKER_ETERNITY_SURGE_FONT_OF_MAGIC : SPELL_EVOKER_ETERNITY_SURGE;
    SpellInfo const* info = sSpellMgr->GetSpellInfo(spellId, DIFFICULTY_NONE);
    return info ? std::max<int32>(1, int32(info->EmpowerStageThresholds.size())) : 1;
}

class spell_evo_eternity_surge : public SpellScript
{
public:
    struct data
    {
        int32 EmpowerLevel;
        uint32 CastSeq = 0;
        float DamagePct = 100.0f;
    };

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_EVOKER_ETERNITY_SURGE_DAMAGE });
    }

    void OnComplete(int32 completedStageCount) const
    {
        GrantMassDisintegrate(GetCaster(), GetSpell());
        GrantEmpowerBuffs(GetCaster(), GetSpell(), SPELL_EVOKER_IRIDESCENCE_BLUE);

        Unit* target = GetExplTargetUnit();
        if (!target || !GetCaster()->IsValidAttackTarget(target))
            return;

        GetCaster()->CastSpell(target, SPELL_EVOKER_ETERNITY_SURGE_DAMAGE, CastSpellExtraArgs()
            .SetTriggeringSpell(GetSpell())
            .SetTriggerFlags(TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR)
            .SetCustomArg(data{ .EmpowerLevel = completedStageCount, .CastSeq = GetSpell()->m_castId.GetCounter() }));
    }

    void Register() override
    {
        OnEmpowerCompleted += SpellOnEmpowerStageCompletedFn(spell_evo_eternity_surge::OnComplete);
    }
};

// 359077 Eternity Surge (Blue): the chain is cut to the empower level's target count (1/2/3/4), doubled by Eternity's
// Span. Shattering Stars releases a Shattering Star at the primary target (at every target with Star Salvo) that deals
// effect 0's percent more per empower level above the first. A Scintillation surge (DamagePct below 100) scales both.
class spell_evo_eternity_surge_damage : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_EVOKER_SHATTERING_STAR })
            && ValidateSpellEffect({ { SPELL_EVOKER_SHATTERING_STARS, EFFECT_0 } });
    }

    void LimitTargets(std::list<WorldObject*>& targets) const
    {
        spell_evo_eternity_surge::data const* params = std::any_cast<spell_evo_eternity_surge::data>(&GetSpell()->m_customArg);
        if (!params)
            return;
        int32 maxTargets = params->EmpowerLevel;
        if (GetCaster()->HasAura(SPELL_EVOKER_ETERNITYS_SPAN))
            maxTargets *= 2;
        // the chain's primary target is added earlier; `targets` holds the extra ones
        while (int32(targets.size()) > maxTargets - 1 && !targets.empty())
            targets.pop_back();
    }

    void ScaleDamage(SpellEffectInfo const& /*spellEffectInfo*/, Unit const* /*victim*/, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
    {
        if (spell_evo_eternity_surge::data const* params = std::any_cast<spell_evo_eternity_surge::data>(&GetSpell()->m_customArg))
            pctMod *= params->DamagePct / 100.0f;
    }

    void HandleHit() const
    {
        spell_evo_eternity_surge::data const* params = std::any_cast<spell_evo_eternity_surge::data>(&GetSpell()->m_customArg);
        Unit* caster = GetCaster();
        Unit* hit = GetHitUnit();
        if (!hit)
            return;

        if (sBotCombatMetrics->IsEmpowerDebug() && params && caster->IsPlayer())
            if (caster->ToPlayer()->GetSession()->IsBotSession())
                BotEvent("Combat", "rotation", "empower").Bot(caster->ToPlayer()).Str("what", "eternity_surge_hit")
                    .UInt("cast", params->CastSeq).UInt("spell", GetSpellInfo()->Id).Int("rank", params->EmpowerLevel)
                    .Str("hit", hit->GetGUID().ToString()).Emit();

        AuraEffect const* stars = caster->GetAuraEffect(SPELL_EVOKER_SHATTERING_STARS, EFFECT_0);
        if (!stars || !params)
            return;
        if (hit != GetExplTargetUnit() && !caster->HasAura(SPELL_EVOKER_STAR_SALVO))
            return;

        // The Devastation 12.1 class set 2pc releases every Shattering Star as if at the maximum empower level.
        int32 starLevel = params->EmpowerLevel;
        if (caster->HasAura(SPELL_EVOKER_DEVASTATION_SET_2PC))
            starLevel = std::max(starLevel, MaxEternitySurgeLevel(caster));
        float const starPct = (100.0f + float(starLevel - 1) * float(stars->GetAmount())) * params->DamagePct / 100.0f;
        caster->CastSpell(hit, SPELL_EVOKER_SHATTERING_STAR, CastSpellExtraArgs()
            .SetTriggeringSpell(GetSpell())
            .SetTriggerFlags(TRIGGERED_FULL_MASK)
            .SetCustomArg(spell_evo_eternity_surge::data{ .EmpowerLevel = params->EmpowerLevel, .CastSeq = params->CastSeq, .DamagePct = starPct }));
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_evo_eternity_surge_damage::LimitTargets, EFFECT_1, TARGET_UNIT_TARGET_ENEMY);
        CalcDamage += SpellCalcDamageFn(spell_evo_eternity_surge_damage::ScaleDamage);
        AfterHit += SpellHitFn(spell_evo_eternity_surge_damage::HandleHit);
    }
};

// 1265804 Shattering Star (Shattering Stars): its damage percent comes from the Eternity Surge that released it.
class spell_evo_shattering_star : public SpellScript
{
    void ScaleDamage(SpellEffectInfo const& /*spellEffectInfo*/, Unit const* /*victim*/, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
    {
        if (spell_evo_eternity_surge::data const* params = std::any_cast<spell_evo_eternity_surge::data>(&GetSpell()->m_customArg))
            pctMod *= params->DamagePct / 100.0f;
    }

    void Register() override
    {
        CalcDamage += SpellCalcDamageFn(spell_evo_shattering_star::ScaleDamage);
    }
};

// 356995 Disintegrate (Blue), Scintillation 370821: each damage tick has effect 1's percent chance to launch a level 1
// Eternity Surge at effect 0's percent power at the target.
class spell_evo_scintillation : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_EVOKER_SCINTILLATION, EFFECT_1 } })
            && ValidateSpellInfo({ SPELL_EVOKER_ETERNITY_SURGE_DAMAGE });
    }

    bool Load() override
    {
        return GetCaster() && GetCaster()->HasAura(SPELL_EVOKER_SCINTILLATION);
    }

    void OnTick(AuraEffect const* aurEff) const
    {
        Unit* caster = GetCaster();
        if (!caster)
            return;
        AuraEffect const* power = caster->GetAuraEffect(SPELL_EVOKER_SCINTILLATION, EFFECT_0);
        AuraEffect const* chance = caster->GetAuraEffect(SPELL_EVOKER_SCINTILLATION, EFFECT_1);
        if (!power || !chance || !roll_chance(chance->GetAmount()))
            return;

        caster->CastSpell(GetTarget(), SPELL_EVOKER_ETERNITY_SURGE_DAMAGE, CastSpellExtraArgs()
            .SetTriggeringAura(aurEff)
            .SetTriggerFlags(TRIGGERED_FULL_MASK)
            .SetCustomArg(spell_evo_eternity_surge::data{ .EmpowerLevel = 1, .DamagePct = float(power->GetAmount()) }));
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_evo_scintillation::OnTick, EFFECT_0, SPELL_AURA_PERIODIC_DAMAGE);
    }
};

// 357208 Fire Breath (Red)
// 382266 Fire Breath (Red)
class spell_evo_fire_breath : public SpellScript
{
public:
    struct data
    {
        int32 EmpowerLevel;
    };

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_EVOKER_FIRE_BREATH_DAMAGE, SPELL_EVOKER_BLAST_FURNACE });
    }

    void OnComplete(int32 completedStageCount) const
    {
        GrantMassDisintegrate(GetCaster(), GetSpell());
        GrantEmpowerBuffs(GetCaster(), GetSpell(), SPELL_EVOKER_IRIDESCENCE_RED);

        SpellEffectValue dotTicks = 10 - (completedStageCount - 1) * 3;
        if (AuraEffect const* blastFurnace = GetCaster()->GetAuraEffect(SPELL_EVOKER_BLAST_FURNACE, EFFECT_0))
            dotTicks += blastFurnace->GetAmount() / 2;

        GetCaster()->CastSpell(GetCaster(), SPELL_EVOKER_FIRE_BREATH_DAMAGE, CastSpellExtraArgs()
            .SetTriggeringSpell(GetSpell())
            .SetTriggerFlags(TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR)
            .AddSpellMod(SPELLVALUE_DURATION_PCT, 100 * dotTicks)
            .SetCustomArg(data{ .EmpowerLevel = completedStageCount }));
        if (sBotCombatMetrics->IsEmpowerDebug() && GetCaster()->IsPlayer())
            if (GetCaster()->ToPlayer()->GetSession()->IsBotSession())
                BotEvent("Combat", "rotation", "empower").Bot(GetCaster()->ToPlayer()).Str("what", "fire_breath_payload")
                    .UInt("cast", GetSpell()->m_castId.GetCounter()).UInt("spell", GetSpellInfo()->Id).Int("rank", completedStageCount)
                    .Int("dot_ticks", int32(dotTicks)).Emit();
    }

    void Register() override
    {
        OnEmpowerCompleted += SpellOnEmpowerStageCompletedFn(spell_evo_fire_breath::OnComplete);
    }
};

// 357209 Fire Breath (Red)
class spell_evo_fire_breath_damage : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_1 } })
            && spellInfo->GetEffect(EFFECT_1).IsAura(SPELL_AURA_PERIODIC_DAMAGE);
    }

    // Each rank above the first deals three periodic ticks at once.
    void AddBonusUpfrontDamage(SpellEffectInfo const& /*spellEffectInfo*/, Unit const* victim, int32& /*damage*/, int32& flatMod, float& pctMod) const
    {
        spell_evo_fire_breath::data const* params = std::any_cast<spell_evo_fire_breath::data>(&GetSpell()->m_customArg);
        if (!params || params->EmpowerLevel <= 1)
            return;

        // damage is done after aura is applied, grab periodic amount
        AuraEffect const* fireBreath = victim->GetAuraEffect(GetSpellInfo()->Id, EFFECT_1, GetCaster()->GetGUID());
        if (!fireBreath)
            return;

        Optional<SpellEffectValue> const estimated = fireBreath->GetEstimatedAmount();
        if (!estimated)
            return;

        // The estimated tick holds the caster's modifiers already; the flat part is multiplied by them after this hook.
        float modifiers = 1.0f;
        if (Player* modOwner = GetCaster()->GetSpellModOwner())
            modOwner->ApplySpellMod(GetSpellInfo(), SpellModOp::HealingAndDamage, modifiers);
        modifiers *= pctMod;
        if (modifiers > 0.0f)
            flatMod += int32(*estimated * (params->EmpowerLevel - 1) * 3 / modifiers);
    }

    void Register() override
    {
        CalcDamage += SpellCalcDamageFn(spell_evo_fire_breath_damage::AddBonusUpfrontDamage);
    }
};

// 369372 - Firestorm (Red)
struct at_evo_firestorm : AreaTriggerAI
{
    using AreaTriggerAI::AreaTriggerAI;

    struct extra_create_data
    {
        float SnapshotDamageMultipliers = 1.0f;
    };

    static extra_create_data& GetOrCreateExtraData(Spell* firestorm)
    {
        if (firestorm->m_customArg.type() != typeid(extra_create_data))
            return firestorm->m_customArg.emplace<extra_create_data>();

        return *std::any_cast<extra_create_data>(&firestorm->m_customArg);
    }

    void OnCreate(Spell const* creatingSpell) override
    {
        _damageSpellCustomArg = creatingSpell->m_customArg;

        _scheduler.Schedule(0ms, [this](TaskContext& task)
        {
            FloatMilliseconds period = 2s; // 2s, affected by haste
            if (Unit* caster = at->GetCaster())
            {
                period *= *caster->m_unitData->ModCastingSpeed;
                caster->CastSpell(at->GetPosition(), SPELL_EVOKER_FIRESTORM_DAMAGE, CastSpellExtraArgsInit{
                    .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
                    .CustomArg = _damageSpellCustomArg
                });
            }

            task.Repeat(duration_cast<Milliseconds>(period));
        });
    }

    void OnUpdate(uint32 diff) override
    {
        _scheduler.Update(diff);
    }

private:
    TaskScheduler _scheduler;
    std::any _damageSpellCustomArg;
};

// 358733 - Glide (Racial)
class spell_evo_glide : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_EVOKER_GLIDE_KNOCKBACK, SPELL_EVOKER_HOVER, SPELL_EVOKER_SOAR_RACIAL });
    }

    SpellCastResult CheckCast()
    {
        Unit* caster = GetCaster();

        if (!caster->IsFalling())
            return SPELL_FAILED_NOT_ON_GROUND;

        return SPELL_CAST_OK;
    }

    void HandleCast()
    {
        Player* caster = GetCaster()->ToPlayer();
        if (!caster)
            return;

        caster->CastSpell(caster, SPELL_EVOKER_GLIDE_KNOCKBACK, true);

        caster->GetSpellHistory()->StartCooldown(sSpellMgr->AssertSpellInfo(SPELL_EVOKER_HOVER, GetCastDifficulty()), 0, nullptr, false, 250ms);
        caster->GetSpellHistory()->StartCooldown(sSpellMgr->AssertSpellInfo(SPELL_EVOKER_SOAR_RACIAL, GetCastDifficulty()), 0, nullptr, false, 250ms);
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_evo_glide::CheckCast);
        OnCast += SpellCastFn(spell_evo_glide::HandleCast);
    }
};

// 358385 - Landslide (Black)
class spell_evo_landslide : public SpellScript
{
public:
    struct Data
    {
        Position Dest;
    };

private:
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_EVOKER_LANDSLIDE_AREATRIGGER });
    }

    void HandleLandslide(SpellEffIndex /*effIndex*/) const
    {
        GetCaster()->CastSpell(GetCaster(), SPELL_EVOKER_LANDSLIDE_AREATRIGGER, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell(),
            .CustomArg = Data{ .Dest = static_cast<Position>(*GetHitDest()) }
        });
    }

    void Register() override
    {
        OnEffectHit += SpellEffectFn(spell_evo_landslide::HandleLandslide, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 363800 - Landslide (Black)
struct at_evo_landslide : AreaTriggerAI
{
    using AreaTriggerAI::AreaTriggerAI;

    void OnCreate(Spell const* creatingSpell) override
    {
        if (!creatingSpell)
            return;

        spell_evo_landslide::Data const* data = std::any_cast<spell_evo_landslide::Data>(&creatingSpell->m_customArg);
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
                caster->CastSpell(at->GetPosition(), SPELL_EVOKER_LANDSLIDE_ROOT, CastSpellExtraArgsInit{
                    .TriggerFlags = TRIGGERED_IGNORE_GCD | TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR
                });

            context.Repeat(142ms);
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

// 356995 - Disintegrate
// A cast made under Mass Disintegrate 436336 spends one stack after its targets are chosen (the stack's spell modifier
// adds the extra chain targets); striking fewer than 436335's effect 0 targets, each channel deals effect 1's percent more
// per missing target. With Bombardments 434300 it marks its primary target (434473).
class spell_evo_mass_disintegrate : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_EVOKER_MASS_DISINTEGRATE, EFFECT_1 } })
            && ValidateSpellInfo({ SPELL_EVOKER_MASS_DISINTEGRATE_STACKS, SPELL_EVOKER_BOMBARDMENTS_MARK });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_EVOKER_MASS_DISINTEGRATE);
    }

    void ReadStacks()
    {
        _mass = GetCaster()->HasAura(SPELL_EVOKER_MASS_DISINTEGRATE_STACKS);
    }

    void CountTarget(SpellEffIndex /*effIndex*/)
    {
        if (_mass && GetHitUnit())
            _hit.push_back(GetHitUnit()->GetGUID());
    }

    void Spend()
    {
        if (!_mass)
            return;

        Unit* caster = GetCaster();
        if (Aura* stacks = caster->GetAura(SPELL_EVOKER_MASS_DISINTEGRATE_STACKS))
            stacks->ModStackAmount(-1, AURA_REMOVE_BY_EXPIRE);

        SpellInfo const* talent = sSpellMgr->AssertSpellInfo(SPELL_EVOKER_MASS_DISINTEGRATE, DIFFICULTY_NONE);
        int32 const maxTargets = int32(talent->GetEffect(EFFECT_0).CalcValue(caster));
        int32 const missing = maxTargets - int32(_hit.size());
        if (missing > 0)
        {
            int32 const bonusPct = missing * int32(talent->GetEffect(EFFECT_1).CalcValue(caster));
            for (ObjectGuid const& guid : _hit)
                if (Unit* unit = ObjectAccessor::GetUnit(*caster, guid))
                    if (AuraEffect* dot = unit->GetAuraEffect(GetSpellInfo()->Id, EFFECT_0, caster->GetGUID()))
                        dot->ChangeAmount(CalculatePct(dot->GetAmount(), 100 + bonusPct));
        }

        if (caster->HasAura(SPELL_EVOKER_BOMBARDMENTS))
            if (Unit* target = GetExplTargetUnit())
                caster->CastSpell(target, SPELL_EVOKER_BOMBARDMENTS_MARK, CastSpellExtraArgsInit{
                    .TriggerFlags = TRIGGERED_FULL_MASK,
                    .TriggeringSpell = GetSpell()
                });
    }

    void Register() override
    {
        BeforeCast += SpellCastFn(spell_evo_mass_disintegrate::ReadStacks);
        OnEffectHitTarget += SpellEffectFn(spell_evo_mass_disintegrate::CountTarget, EFFECT_0, SPELL_EFFECT_APPLY_AURA);
        AfterCast += SpellCastFn(spell_evo_mass_disintegrate::Spend);
    }

    bool _mass = false;
    std::vector<ObjectGuid> _hit;
};

// 434473 - Bombardments (the mark)
// A hit on the marked target (any attacker; DB2 proc chance and flags) launches Bombardment 434481 from the evoker
// who marked it.
class spell_evo_bombardments_mark : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_EVOKER_BOMBARDMENT });
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo& /*eventInfo*/)
    {
        if (Unit* caster = GetCaster())
            caster->CastSpell(GetTarget(), SPELL_EVOKER_BOMBARDMENT, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_FULL_MASK,
                .TriggeringAura = aurEff
            });
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_evo_bombardments_mark::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 357210 - Deep Breath
// The evoker glides to the destination; every 200 ms of the glide it breathes Deep Breath 353759 at its point on the
// path, burning the enemies there. The flight aura 362010 neither moves the caster here (no jump parameters) nor
// outlasts its first tick, so the script carries both.
class spell_evo_deep_breath : public SpellScript
{
    static constexpr float FlightSpeed = 20.0f;
    static constexpr int32 BreathPeriodMs = 200;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_EVOKER_DEEP_BREATH_DAMAGE });
    }

    void HandleFlight(SpellEffIndex /*effIndex*/) const
    {
        WorldLocation const* hitDest = GetHitDest();
        Unit* caster = GetCaster();
        if (!hitDest)
            return;

        // A cast with a unit target and no destination gets the caster's own position as its destination: the flight
        // then goes to the target instead.
        Position dest = hitDest->GetPosition();
        if (Unit const* target = GetExplTargetUnit(); target && caster->GetExactDist2d(dest) < 1.0f)
            dest = target->GetPosition();

        Position const start = caster->GetPosition();
        float const distance = start.GetExactDist(dest);
        if (distance < 1.0f)
            return;

        int32 const travelMs = int32(distance / FlightSpeed * 1000.0f);
        caster->GetMotionMaster()->MoveCharge(EVENT_CHARGE, dest, FlightSpeed);

        ObjectGuid const casterGuid = caster->GetGUID();
        for (int32 t = 0; t <= travelMs; t += BreathPeriodMs)
        {
            float const progress = travelMs > 0 ? float(t) / float(travelMs) : 1.0f;
            Position point(start.GetPositionX() + (dest.GetPositionX() - start.GetPositionX()) * progress,
                start.GetPositionY() + (dest.GetPositionY() - start.GetPositionY()) * progress,
                start.GetPositionZ() + (dest.GetPositionZ() - start.GetPositionZ()) * progress,
                start.GetAbsoluteAngle(dest));
            caster->m_Events.AddEventAtOffset([caster, casterGuid, point]()
            {
                if (!caster->IsAlive() || caster->GetGUID() != casterGuid)
                    return;
                // Deep Breath's own aura disables casting (SPELL_AURA_DISABLE_CASTING_EXCEPT_ABILITIES): the breath ignores it.
                caster->CastSpell(point, SPELL_EVOKER_DEEP_BREATH_DAMAGE, CastSpellExtraArgsInit{
                    .TriggerFlags = TRIGGERED_FULL_MASK | TRIGGERED_IGNORE_CASTER_AURASTATE
                });
            }, Milliseconds(t));
        }
    }

    void Register() override
    {
        OnEffectHit += SpellEffectFn(spell_evo_deep_breath::HandleFlight, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 353759 - Deep Breath (damage)
// Maneuverability 433871: the enemies Deep Breath burns also take 441172.
class spell_evo_deep_breath_damage : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_EVOKER_MANEUVERABILITY, SPELL_EVOKER_MANEUVERABILITY_BURN });
    }

    void HandleBurn(SpellEffIndex /*effIndex*/) const
    {
        Unit* caster = GetCaster();
        if (caster && caster->HasAura(SPELL_EVOKER_MANEUVERABILITY) && GetHitUnit())
            caster->CastSpell(GetHitUnit(), SPELL_EVOKER_MANEUVERABILITY_BURN, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_FULL_MASK | TRIGGERED_IGNORE_CASTER_AURASTATE,
                .TriggeringSpell = GetSpell()
            });
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_evo_deep_breath_damage::HandleBurn, EFFECT_0, SPELL_EFFECT_APPLY_AURA);
    }
};

// 361469 - Living Flame (Red), 431443 - Chrono Flames
class spell_evo_living_flame : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo ({ SPELL_EVOKER_LIVING_FLAME_DAMAGE, SPELL_EVOKER_LIVING_FLAME_HEAL, SPELL_EVOKER_ENERGIZING_FLAME });
    }

    void HandleHitTarget(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        Unit* hitUnit = GetHitUnit();
        if (caster->IsValidAssistTarget(hitUnit))
            caster->CastSpell(hitUnit, SPELL_EVOKER_LIVING_FLAME_HEAL, true);
        else
            caster->CastSpell(hitUnit, SPELL_EVOKER_LIVING_FLAME_DAMAGE, true);
    }

    void HandleLaunchTarget(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        if (caster->IsValidAssistTarget(GetHitUnit()))
            return;

        if (AuraEffect* auraEffect = caster->GetAuraEffect(SPELL_EVOKER_ENERGIZING_FLAME, EFFECT_0))
        {
            int32 manaCost = GetSpell()->GetPowerTypeCostAmount(POWER_MANA).value_or(0);
            if (manaCost != 0)
                GetCaster()->ModifyPower(POWER_MANA, CalculatePct(manaCost, auraEffect->GetAmount()));
        }
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_evo_living_flame::HandleHitTarget, EFFECT_0, SPELL_EFFECT_DUMMY);
        OnEffectLaunchTarget += SpellEffectFn(spell_evo_living_flame::HandleLaunchTarget, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 363510 - Mastery: Life-Binder
class spell_evo_mastery_life_binder : public AuraScript
{
    void CalcHealingDone(AuraEffect const* aurEff, Unit* victim, SpellInfo const* /*spellInfo*/, SpellEffectInfo const& spellEffectInfo, int32& /*healing*/, int32& /*flatMod*/, float& pctMod) const
    {
        if (spellEffectInfo.IsAura(SPELL_AURA_SCHOOL_ABSORB) || victim->GetHealthPct() >= GetUnitOwner()->GetHealthPct())
            return;

        AddPct(pctMod, aurEff->GetAmount());
    }

    void Register() override
    {
        DoEffectCalcHealingDone += AuraEffectCalcHealingDoneFn(spell_evo_mastery_life_binder::CalcHealingDone, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 387761 Panacea (Green) (attached to 355913 - Emerald Blossom (Green) and 360995 - Verdant Embrace (Green))
class spell_evo_panacea : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_EVOKER_PANACEA_TALENT, SPELL_EVOKER_PANACEA_HEAL });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_EVOKER_PANACEA_TALENT);
    }

    void HandlePanacea() const
    {
        GetCaster()->CastSpell(GetCaster(), SPELL_EVOKER_PANACEA_HEAL, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell()
        });
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_evo_panacea::HandlePanacea);
    }
};

// 381773 - Permeating Chill
class spell_evo_permeating_chill : public AuraScript
{
    static bool CheckProc(AuraScript const&, ProcEventInfo const& procInfo)
    {
        SpellInfo const* spellInfo = procInfo.GetSpellInfo();
        return spellInfo && spellInfo->HasLabel(SPELL_LABEL_EVOKER_BLUE);
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_evo_permeating_chill::CheckProc);
    }
};

// 393568 - Pyre
class spell_evo_pyre : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo ({ SPELL_EVOKER_PYRE_DAMAGE });
    }

    void HandleDamage(SpellEffIndex /*effIndex*/)
    {
        GetCaster()->CastSpell(GetHitUnit()->GetPosition(), SPELL_EVOKER_PYRE_DAMAGE, true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_evo_pyre::HandleDamage, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 361500 Living Flame (Red)
// 361509 Living Flame (Red)
class spell_evo_ruby_embers : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ SPELL_EVOKER_RUBY_EMBERS })
            && ValidateSpellEffect({ { spellInfo->Id, EFFECT_1 } })
            && spellInfo->GetEffect(EFFECT_1).IsEffect(SPELL_EFFECT_APPLY_AURA)
            && spellInfo->GetEffect(EFFECT_1).ApplyAuraPeriod != 0;
    }

    bool Load() override
    {
        return !GetCaster()->HasAura(SPELL_EVOKER_RUBY_EMBERS);
    }

    static void PreventPeriodic(SpellScript const&, WorldObject*& target)
    {
        target = nullptr;
    }

    void Register() override
    {
        OnObjectTargetSelect += SpellObjectTargetSelectFn(spell_evo_ruby_embers::PreventPeriodic, EFFECT_1,
            m_scriptSpellId == SPELL_EVOKER_LIVING_FLAME_DAMAGE ? TARGET_UNIT_TARGET_ENEMY : TARGET_UNIT_TARGET_ALLY);
    }
};

// 363534 - Rewind
// Each tick heals an equal share of $s3% of the damage the ally took in the last $s2 seconds, "always at least" the spell power part.
// The logs count a hit's absorbed part with it and leave out a hit that took no health.
class spell_evo_rewind : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_2 } }) && spellInfo->GetEffect(EFFECT_0).ApplyAuraPeriod;
    }

    // The extra initial tick comes on top of one for each period
    uint32 GetTickCount() const
    {
        return GetSpellInfo()->GetMaxDuration() / GetEffectInfo(EFFECT_0).ApplyAuraPeriod + 1;
    }

    void CalculateAmount(AuraEffect const* /*aurEff*/, SpellEffectValue& /*amount*/, bool& /*canBeRecalculated*/)
    {
        if (_damageTaken)
            return;

        _damageTaken = GetUnitOwner()->GetDamageTakenHistory().Sum(GameTime::Now(), Seconds(GetEffectInfo(EFFECT_1).CalcValueAsInt(GetCaster())));
    }

    void CalculateHealing(AuraEffect const* /*aurEff*/, Unit const* victim, int32& healing, int32& flatMod, float& /*pctMod*/) const
    {
        double const minimum = double(healing) + flatMod;
        healing = int32(RewindRules::TickHeal(double(_damageTaken.value_or(0)), GetEffectInfo(EFFECT_2).CalcValue(GetCaster()), GetTickCount(), minimum));
        flatMod = 0;
        TC_LOG_DEBUG("spells.evoker", "Rewind 363534: {} took {} damage, tick {} (minimum {}) before the bonus outside a raid", victim->GetName(), _damageTaken.value_or(0), healing, minimum);
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_evo_rewind::CalculateAmount, EFFECT_0, SPELL_AURA_PERIODIC_HEAL);
        DoEffectCalcDamageAndHealing += AuraEffectCalcHealingFn(spell_evo_rewind::CalculateHealing, EFFECT_0, SPELL_AURA_PERIODIC_HEAL);
    }

    Optional<uint64> _damageTaken;
};

// 357209 Fire Breath (Red)
class spell_evo_scouring_flame : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_EVOKER_SCOURING_FLAME });
    }

    void HandleScouringFlame(std::list<WorldObject*>& targets) const
    {
        if (!GetCaster()->HasAura(SPELL_EVOKER_SCOURING_FLAME))
            targets.clear();
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_evo_scouring_flame::HandleScouringFlame, EFFECT_5, TARGET_UNIT_CONE_CASTER_TO_DEST_ENEMY);
    }
};

// Called by 368847 - Firestorm (Red)
class spell_evo_snapfire : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_EVOKER_SNAPFIRE, EFFECT_1 } });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_EVOKER_SNAPFIRE);
    }

    void OnPrecast() override
    {
        if (AuraEffect const* snapfire = GetCaster()->GetAuraEffect(SPELL_EVOKER_SNAPFIRE, EFFECT_1))
            if (GetSpell()->m_appliedMods.contains(snapfire->GetBase()))
                AddPct(at_evo_firestorm::GetOrCreateExtraData(GetSpell()).SnapshotDamageMultipliers, snapfire->GetAmount());
    }

    void Register() override { }
};

// Called by 369374 - Firestorm (Red)
class spell_evo_snapfire_bonus_damage : public SpellScript
{
    void CalculateDamageBonus(SpellEffectInfo const& /*spellEffectInfo*/, Unit* /*victim*/, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
    {
        if (at_evo_firestorm::extra_create_data const* bonus = std::any_cast<at_evo_firestorm::extra_create_data>(&GetSpell()->m_customArg))
            pctMod *= bonus->SnapshotDamageMultipliers;
    }

    void Register() override
    {
        CalcDamage += SpellCalcDamageFn(spell_evo_snapfire_bonus_damage::CalculateDamageBonus);
    }
};

// 360995 - Verdant Embrace (Green)
class spell_evo_verdant_embrace : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_EVOKER_VERDANT_EMBRACE_HEAL, SPELL_EVOKER_VERDANT_EMBRACE_JUMP })
            && sSpellVisualKitStore.HasRecord(SPELL_VISUAL_KIT_EVOKER_VERDANT_EMBRACE_JUMP);
    }

    void HandleLaunchTarget(SpellEffIndex /*effIndex*/) const
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        CastSpellExtraArgs args;
        args.SetTriggerFlags(TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR);
        args.SetTriggeringSpell(GetSpell());

        if (target != caster)
        {
            caster->CastSpell(target, SPELL_EVOKER_VERDANT_EMBRACE_JUMP, args);
            caster->SendPlaySpellVisualKit(SPELL_VISUAL_KIT_EVOKER_VERDANT_EMBRACE_JUMP, 0, 0);
        }
        else
            caster->CastSpell(caster, SPELL_EVOKER_VERDANT_EMBRACE_HEAL, args);
    }

    void Register() override
    {
        OnEffectLaunchTarget += SpellEffectFn(spell_evo_verdant_embrace::HandleLaunchTarget, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 396557 - Verdant Embrace
class spell_evo_verdant_embrace_trigger_heal : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_EVOKER_VERDANT_EMBRACE_HEAL });
    }

    void HandleHitTarget(SpellEffIndex /*effIndex*/) const
    {
        GetHitUnit()->CastSpell(GetExplTargetUnit(), SPELL_EVOKER_VERDANT_EMBRACE_HEAL, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell()
        });
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_evo_verdant_embrace_trigger_heal::HandleHitTarget, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 362969 Azure Strike (Blue), 361500 Living Flame (Red), 357212 Pyre (Red): the Iridescence buff of the spell's color adds
// its effect 0 percent to the cast's damage and loses one stack. Azure Strike and Living Flame start Unrelenting Siege.
class spell_evo_iridescence_direct : public SpellScript
{
public:
    explicit spell_evo_iridescence_direct(uint32 buffId) : _buffId(buffId) { }

private:
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { _buffId, EFFECT_0 } })
            && ValidateSpellInfo({ SPELL_EVOKER_UNRELENTING_SIEGE_BUFF });
    }

    void ReadBuff()
    {
        StartUnrelentingSiege(GetCaster());
        if (AuraEffect const* buff = GetCaster()->GetAuraEffect(_buffId, EFFECT_0, GetCaster()->GetGUID()))
            _pct = float(buff->GetAmount());
    }

    void AddBonus(SpellEffectInfo const& /*spellEffectInfo*/, Unit const* /*victim*/, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
    {
        if (_pct > 0.0f)
            AddPct(pctMod, _pct);
    }

    void Spend() const
    {
        if (_pct > 0.0f)
            if (Aura* buff = GetCaster()->GetAura(_buffId, GetCaster()->GetGUID()))
                buff->ModStackAmount(-1, AURA_REMOVE_BY_EXPIRE);
    }

    void Register() override
    {
        BeforeCast += SpellCastFn(spell_evo_iridescence_direct::ReadBuff);
        CalcDamage += SpellCalcDamageFn(spell_evo_iridescence_direct::AddBonus);
        AfterCast += SpellCastFn(spell_evo_iridescence_direct::Spend);
    }

    uint32 _buffId;
    float _pct = 0.0f;
};

// 356995 Disintegrate (Blue): Iridescence: Blue raises the channel's periodic damage on every target it struck by its
// effect 0 percent and loses one stack. The cast starts Unrelenting Siege.
class spell_evo_iridescence_disintegrate : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_EVOKER_IRIDESCENCE_BLUE, EFFECT_0 } })
            && ValidateSpellInfo({ SPELL_EVOKER_UNRELENTING_SIEGE_BUFF });
    }

    void ReadBuff()
    {
        StartUnrelentingSiege(GetCaster());
        if (AuraEffect const* buff = GetCaster()->GetAuraEffect(SPELL_EVOKER_IRIDESCENCE_BLUE, EFFECT_0, GetCaster()->GetGUID()))
            _pct = float(buff->GetAmount());
    }

    void CountTarget(SpellEffIndex /*effIndex*/)
    {
        if (_pct > 0.0f && GetHitUnit())
            _hit.push_back(GetHitUnit()->GetGUID());
    }

    void Spend()
    {
        if (_pct <= 0.0f)
            return;

        Unit* caster = GetCaster();
        for (ObjectGuid const& guid : _hit)
            if (Unit* unit = ObjectAccessor::GetUnit(*caster, guid))
                if (AuraEffect* dot = unit->GetAuraEffect(GetSpellInfo()->Id, EFFECT_0, caster->GetGUID()))
                    dot->ChangeAmount(dot->GetAmount() * (100.0f + _pct) / 100.0f);

        if (Aura* buff = caster->GetAura(SPELL_EVOKER_IRIDESCENCE_BLUE, caster->GetGUID()))
            buff->ModStackAmount(-1, AURA_REMOVE_BY_EXPIRE);
    }

    void Register() override
    {
        BeforeCast += SpellCastFn(spell_evo_iridescence_disintegrate::ReadBuff);
        OnEffectHitTarget += SpellEffectFn(spell_evo_iridescence_disintegrate::CountTarget, EFFECT_0, SPELL_EFFECT_APPLY_AURA);
        AfterCast += SpellCastFn(spell_evo_iridescence_disintegrate::Spend);
    }

    float _pct = 0.0f;
    std::vector<ObjectGuid> _hit;
};

// 441248 Unrelenting Siege (buff): each second in combat adds a stack up to the maximum; out of combat it is removed.
class spell_evo_unrelenting_siege : public AuraScript
{
    void OnTick(AuraEffect const* /*aurEff*/)
    {
        Unit* target = GetTarget();
        if (!target->IsInCombat())
        {
            Remove();
            return;
        }
        if (GetStackAmount() < GetAura()->CalcMaxStackAmount())
            GetAura()->ModStackAmount(1, AURA_REMOVE_BY_DEFAULT, false);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_evo_unrelenting_siege::OnTick, EFFECT_1, SPELL_AURA_PERIODIC_DUMMY);
    }
};

void AddSC_evoker_spell_scripts()
{
    RegisterSpellScript(spell_evo_azure_strike);
    RegisterSpellScript(spell_evo_blessing_of_the_bronze);
    RegisterSpellScript(spell_evo_burnout);
    RegisterSpellScript(spell_evo_causality_disintegrate);
    RegisterSpellScript(spell_evo_causality_pyre);
    RegisterSpellScript(spell_evo_charged_blast);
    RegisterAreaTriggerAI(at_evo_emerald_blossom);
    RegisterSpellScript(spell_evo_dream_breath);
    RegisterSpellScript(spell_evo_dream_breath_heal);
    RegisterSpellAndAuraScriptPair(spell_evo_dream_breath_echo, spell_evo_dream_breath_echo_aura);
    RegisterSpellScript(spell_evo_echo);
    RegisterSpellScript(spell_evo_merithras_blessing);
    RegisterSpellScript(spell_evo_merithras_blessing_cast);
    RegisterSpellScript(spell_evo_echo_consume);
    RegisterSpellScript(spell_evo_preservation_essence_burst_buff);
    RegisterSpellScript(spell_evo_reversion);
    RegisterSpellScript(spell_evo_emerald_blossom_heal);
    RegisterSpellScript(spell_evo_eternity_surge);
    RegisterSpellScript(spell_evo_eternity_surge_damage);
    RegisterSpellScript(spell_evo_shattering_star);
    RegisterSpellScript(spell_evo_scintillation);
    RegisterSpellScript(spell_evo_spiritbloom);
    RegisterSpellScriptWithArgs(spell_evo_essence_burst_trigger, "spell_evo_azure_essence_burst", SPELL_EVOKER_AZURE_ESSENCE_BURST);
    RegisterSpellScriptWithArgs(spell_evo_essence_burst_trigger, "spell_evo_ruby_essence_burst", SPELL_EVOKER_RUBY_ESSENCE_BURST);
    RegisterSpellScriptWithArgs(spell_evo_essence_burst_trigger, "spell_evo_preservation_essence_burst_living_flame",
        SPELL_EVOKER_PRESERVATION_ESSENCE_BURST, EFFECT_0, SPELL_EVOKER_PRESERVATION_ESSENCE_BURST_BUFF);
    RegisterSpellScriptWithArgs(spell_evo_essence_burst_trigger, "spell_evo_preservation_essence_burst_reversion",
        SPELL_EVOKER_PRESERVATION_ESSENCE_BURST, EFFECT_1, SPELL_EVOKER_PRESERVATION_ESSENCE_BURST_BUFF);
    RegisterAreaTriggerAI(at_evo_firestorm);
    RegisterSpellScript(spell_evo_fire_breath);
    RegisterSpellScript(spell_evo_fire_breath_damage);
    RegisterSpellScript(spell_evo_glide);
    RegisterSpellScript(spell_evo_landslide);
    RegisterAreaTriggerAI(at_evo_landslide);
    RegisterSpellScript(spell_evo_living_flame);
    RegisterSpellScript(spell_evo_mastery_life_binder);
    RegisterSpellScript(spell_evo_panacea);
    RegisterSpellScript(spell_evo_permeating_chill);
    RegisterSpellScript(spell_evo_pyre);
    RegisterSpellScript(spell_evo_ruby_embers);
    RegisterSpellScript(spell_evo_rewind);
    RegisterSpellScript(spell_evo_scouring_flame);
    RegisterSpellScript(spell_evo_snapfire);
    RegisterSpellScript(spell_evo_snapfire_bonus_damage);
    RegisterSpellScript(spell_evo_mass_disintegrate);
    RegisterSpellScript(spell_evo_bombardments_mark);
    RegisterSpellScript(spell_evo_deep_breath);
    RegisterSpellScript(spell_evo_deep_breath_damage);
    RegisterSpellScript(spell_evo_verdant_embrace);
    RegisterSpellScript(spell_evo_verdant_embrace_trigger_heal);
    RegisterSpellScriptWithArgs(spell_evo_iridescence_direct, "spell_evo_iridescence_blue", SPELL_EVOKER_IRIDESCENCE_BLUE);
    RegisterSpellScriptWithArgs(spell_evo_iridescence_direct, "spell_evo_iridescence_red", SPELL_EVOKER_IRIDESCENCE_RED);
    RegisterSpellScript(spell_evo_iridescence_disintegrate);
    RegisterSpellScript(spell_evo_unrelenting_siege);
}
