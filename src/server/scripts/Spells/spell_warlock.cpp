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
 * Scripts for spells with SPELLFAMILY_WARLOCK and SPELLFAMILY_GENERIC spells used by warlock players.
 * Ordered alphabetically using scriptname.
 * Scriptnames of files in this file should be prefixed with "spell_warl_".
 */

#include "ScriptMgr.h"
#include "AreaTrigger.h"
#include "AreaTriggerAI.h"
#include "CellImpl.h"
#include "Containers.h"
#include "Creature.h"
#include "GameObject.h"
#include "GridNotifiersImpl.h"
#include "MotionMaster.h"
#include "Log.h"
#include "ObjectAccessor.h"
#include "Pet.h"
#include "Player.h"
#include "Random.h"
#include "ScriptedCreature.h"
#include "SpellAuraEffects.h"
#include "SpellDamageRules.h"
#include "SpellAuras.h"
#include "SpellHistory.h"
#include "SpellMgr.h"
#include "SpellScript.h"
#include "TemporarySummon.h"
#include <array>
#include <cmath>
#include <mutex>
#include <unordered_map>

enum WarlockSpells
{
    SPELL_WARLOCK_ABSOLUTE_CORRUPTION               = 196103,
    SPELL_WARLOCK_AGONY                             = 980,
    SPELL_WARLOCK_BACKDRAFT                         = 196406,
    SPELL_WARLOCK_BACKDRAFT_PROC                    = 117828,
    SPELL_WARLOCK_BILESCOURGE_BOMBERS               = 267211,
    SPELL_WARLOCK_BILESCOURGE_BOMBERS_MISSILE       = 267212,
    SPELL_WARLOCK_BILESCOURGE_BOMBERS_AREATRIGGER   = 282248,
    SPELL_WARLOCK_CHANNEL_DEMONFIRE_ACTIVATOR       = 228312,
    SPELL_WARLOCK_CHANNEL_DEMONFIRE_DAMAGE          = 281362,
    SPELL_WARLOCK_CHANNEL_DEMONFIRE_SELECTOR        = 196449,
    SPELL_WARLOCK_CONFLAGRATE_DEBUFF                = 265931,
    SPELL_WARLOCK_CONFLAGRATE_ENERGIZE              = 245330,
    SPELL_WARLOCK_CORRUPTION_DAMAGE                 = 146739,
    SPELL_WARLOCK_CREATE_HEALTHSTONE                = 23517,
    SPELL_WARLOCK_CURSE_OF_EXHAUSTION               = 334275,
    SPELL_WARLOCK_DARK_HARVEST                      = 1257052,
    SPELL_WARLOCK_DEATHS_EMBRACE                    = 453189,
    SPELL_WARLOCK_DEMONBOLT_ENERGIZE                = 280127,
    SPELL_WARLOCK_DEMONIC_CORE_BUFF                 = 264173,
    SPELL_WARLOCK_DEMONIC_CORE_PASSIVE              = 267102,
    SPELL_WARLOCK_DEMONIC_CIRCLE_ALLOW_CAST         = 62388,
    SPELL_WARLOCK_DEMONIC_CIRCLE_SUMMON             = 48018,
    SPELL_WARLOCK_DEMONIC_CIRCLE_TELEPORT           = 48020,
    SPELL_WARLOCK_DEVOUR_MAGIC_HEAL                 = 19658,
    SPELL_WARLOCK_DOOM_ENERGIZE                     = 193318,
    SPELL_WARLOCK_DRAIN_SOUL_ENERGIZE               = 205292,
    SPELL_WARLOCK_FLAMESHADOW                       = 37379,
    SPELL_WARLOCK_GLYPH_OF_DEMON_TRAINING           = 56249,
    SPELL_WARLOCK_GLYPH_OF_SOUL_SWAP                = 56226,
    SPELL_WARLOCK_GLYPH_OF_SUCCUBUS                 = 56250,
    SPELL_WARLOCK_IMMOLATE_PERIODIC                 = 157736,
    SPELL_WARLOCK_IMPROVED_HEALTH_FUNNEL_BUFF_R1    = 60955,
    SPELL_WARLOCK_IMPROVED_HEALTH_FUNNEL_BUFF_R2    = 60956,
    SPELL_WARLOCK_IMPROVED_HEALTH_FUNNEL_R1         = 18703,
    SPELL_WARLOCK_IMPROVED_HEALTH_FUNNEL_R2         = 18704,
    SPELL_WARLOCK_INCUBUS_PACT                      = 365355,
    SPELL_WARLOCK_PERPETUAL_UNSTABILITY_DAMAGE      = 459461,
    SPELL_WARLOCK_PERPETUAL_UNSTABILITY_TALENT      = 459376,
    SPELL_WARLOCK_PYROGENICS_DEBUFF                 = 387096,
    SPELL_WARLOCK_PYROGENICS_TALENT                 = 387095,
    SPELL_WARLOCK_RAIN_OF_FIRE                      = 5740,
    SPELL_WARLOCK_RAIN_OF_FIRE_DAMAGE               = 42223,
    SPELL_WARLOCK_ROARING_BLAZE                     = 205184,
    SPELL_WARLOCK_SEED_OF_CORRUPTION_DAMAGE         = 27285,
    SPELL_WARLOCK_SEED_OF_CORRUPTION_GENERIC        = 32865,
    SPELL_WARLOCK_SHADOWBOLT_VOLLEY_AREA            = 453176,
    SPELL_WARLOCK_SHADOWBURN                        = 17877,
    SPELL_WARLOCK_SHADOWBURN_ENERGIZE               = 245731,
    SPELL_WARLOCK_SHADOW_BOLT_ENERGIZE              = 194192,
    SPELL_WARLOCK_SHADOWFLAME                       = 37378,
    SPELL_WARLOCK_SHARD_INSTABILITY                 = 1260269,
    SPELL_WARLOCK_SIPHON_LIFE_HEAL                  = 453000,
    SPELL_WARLOCK_SOUL_FIRE_ENERGIZE                = 281490,
    SPELL_WARLOCK_SOUL_SWAP_CD_MARKER               = 94229,
    SPELL_WARLOCK_SOUL_SWAP_DOT_MARKER              = 92795,
    SPELL_WARLOCK_SOUL_SWAP_MOD_COST                = 92794,
    SPELL_WARLOCK_SOUL_SWAP_OVERRIDE                = 86211,
    SPELL_WARLOCK_SOULSHATTER_EFFECT                = 32835,
    SPELL_WARLOCK_STRENGTHEN_PACT_INCUBUS           = 366325,
    SPELL_WARLOCK_STRENGTHEN_PACT_SUCCUBUS          = 366323,
    SPELL_WARLOCK_SUCCUBUS_PACT                     = 365360,
    SPELL_WARLOCK_MALEFIC_GRASP_OVERRIDE            = 1279659,
    SPELL_WARLOCK_MALEFIC_GRASP_TALENT              = 1261149,
    SPELL_WARLOCK_SUMMON_INCUBUS                    = 365349,
    SPELL_WARLOCK_SUMMON_SUCCUBUS                   = 712,
    SPELL_WARLOCK_UNSTABLE_AFFLICTION_DAMAGE        = 196364,
    SPELL_WARLOCK_UNSTABLE_AFFLICTION_ENERGIZE      = 31117,
    SPELL_WARLOCK_VILE_TAINT_DAMAGE                 = 386931,
    SPELL_WARLOCK_VOLATILE_AGONY_DAMAGE             = 453035,
    SPELL_WARLOCK_VOLATILE_AGONY_TALENT             = 453034,
    SPELL_WARLOCK_WITHER_PERIODIC                   = 445474,
    SPELL_WARLOCK_WITHER_TALENT                     = 445465,
    SPELL_WARLOCK_AGONY_SOUL_SHARD_GAIN             = 210067,
    SPELL_WARLOCK_CREEPING_DEATH                    = 264000,
    SPELL_WARLOCK_NIGHTFALL_TALENT                  = 108558,
    SPELL_WARLOCK_NIGHTFALL_BUFF                    = 264571,
    SPELL_WARLOCK_SATAIELS_VOLITION                 = 449637,
    SPELL_WARLOCK_WICKED_REAPING_TALENT             = 449631,
    SPELL_WARLOCK_WICKED_REAPING_DAMAGE             = 449826,
    SPELL_WARLOCK_DEMONIC_SOUL_TALENT               = 449614,
    SPELL_WARLOCK_DEMONIC_SOUL_DAMAGE               = 449801,
    SPELL_WARLOCK_SUCCULENT_SOUL                    = 449793,
    SPELL_WARLOCK_SOUL_ANATHEMA_TALENT              = 449624,
    SPELL_WARLOCK_SOUL_ANATHEMA_DOT                 = 450538,
    SPELL_WARLOCK_WRATH_OF_NATHREZA                 = 1278047,
    SPELL_WARLOCK_DEMONIACS_FERVOR                  = 449629,
    SPELL_WARLOCK_WITHERING_BOLT                    = 386976,
    SPELL_WARLOCK_UNSTABLE_AFFLICTION               = 1259790,
};

enum MiscSpells
{
    SPELL_GEN_REPLENISHMENT                         = 57669,
    SPELL_PRIEST_SHADOW_WORD_DEATH                  = 32409
};

enum WarlockDemonologySummons
{
    SPELL_WARLOCK_HAND_OF_GULDAN_DAMAGE             = 86040,
    SPELL_WARLOCK_WILD_IMP_SUMMON                   = 104317,
    SPELL_WARLOCK_FEL_FIREBOLT                      = 104318,
    SPELL_WARLOCK_CALL_DREADSTALKERS_SUMMON         = 364750,
    SPELL_WARLOCK_DREADSTALKER_CHARGE               = 194247,
    SPELL_WARLOCK_IMP_GANG_BOSS                     = 1250768,
    SPELL_WARLOCK_IMP_GANG_BOSS_BUFF                = 1250772,
    SPELL_WARLOCK_INFERNAL_RAPIDITY                 = 1263941,
    SPELL_WARLOCK_HELLBENT_COMMANDER                = 1250897,
    SPELL_WARLOCK_HELLBENT_COMMANDER_BUFF           = 1281559,
    SPELL_WARLOCK_ANTORAN_ARMAMENTS                 = 1250921,
    SPELL_WARLOCK_ANTORAN_ARMAMENTS_TYRANT          = 1251000,
    SPELL_WARLOCK_DEMONIC_POWER_TYRANT              = 1276788,
    SPELL_WARLOCK_WILD_IMP_SUMMON_EMPOWERED         = 279910,
    SPELL_WARLOCK_IMPLOSION_DAMAGE                  = 196278,
    SPELL_WARLOCK_TO_HELL_AND_BACK                  = 1281511,
    SPELL_WARLOCK_UNSTABLE_SOUL                     = 1281512,
    SPELL_WARLOCK_DEMONOLOGY_12_1_CLASS_SET_4PC     = 1296574,
    SPELL_WARLOCK_ISOLATED_IMPLOSION_DAMAGE         = 1306077,
    SPELL_WARLOCK_WILD_IMP_COUNTER                  = 296553,
    SPELL_WARLOCK_SUMMON_DEMONIC_TYRANT             = 265187
};

enum WarlockDiabolist
{
    SPELL_WARLOCK_DIABOLIC_RITUAL                   = 428514,
    SPELL_WARLOCK_DIABOLIC_RITUAL_OVERLORD          = 431944,
    SPELL_WARLOCK_DIABOLIC_RITUAL_MOTHER_OF_CHAOS   = 432815,
    SPELL_WARLOCK_DIABOLIC_RITUAL_PIT_LORD          = 432816,
    SPELL_WARLOCK_DEMONIC_ART_OVERLORD              = 428524,
    SPELL_WARLOCK_DEMONIC_ART_MOTHER_OF_CHAOS       = 432794,
    SPELL_WARLOCK_DEMONIC_ART_PIT_LORD              = 432795,
    SPELL_WARLOCK_SUMMON_OVERLORD                   = 428571,
    SPELL_WARLOCK_SUMMON_MOTHER_OF_CHAOS            = 428565,
    SPELL_WARLOCK_SUMMON_PIT_LORD                   = 434400,
    SPELL_WARLOCK_INFERNAL_MACHINE                  = 429917,
    SPELL_WARLOCK_SECRETS_OF_THE_COVEN              = 428518,
    SPELL_WARLOCK_INFERNAL_BOLT_BUFF                = 433891,
    SPELL_WARLOCK_RUINATION_TALENT                  = 428522,
    SPELL_WARLOCK_RUINATION_BUFF                    = 433885,
    SPELL_WARLOCK_CLOVEN_SOULS                      = 428517,
    SPELL_WARLOCK_CLOVEN_SOUL                       = 434424,
    SPELL_WARLOCK_GLOOM_OF_NATHREZA                 = 429899,
    SPELL_WARLOCK_ABYSSAL_DOMINION                  = 429581,
    SPELL_WARLOCK_ABYSSAL_DOMINION_BUFF             = 456323,
    SPELL_WARLOCK_OVERLORD_CHARGE                   = 432113,
    SPELL_WARLOCK_CHAOS_SALVO                       = 432569,
    SPELL_WARLOCK_CHAOS_SALVO_MISSILE               = 432592,
    SPELL_WARLOCK_DIABOLIC_OCULI                    = 1268709,
    SPELL_WARLOCK_DEMONIC_OCULI                     = 1269643,
    SPELL_WARLOCK_EYE_EXPLOSION                     = 1269800,
    SPELL_WARLOCK_MINDS_EYES                        = 1268716,
    SPELL_WARLOCK_MINDS_EYES_BUFF                   = 1269879,
    SPELL_WARLOCK_LOOKS_THAT_KILL                   = 1268713,
    SPELL_WARLOCK_DIABOLIC_GAZE_1                   = 1269892,
    SPELL_WARLOCK_DIABOLIC_GAZE_2                   = 1269886,
    SPELL_WARLOCK_DIABOLIC_GAZE_3                   = 1269885,
    SPELL_WARLOCK_FELSEEKER                         = 438973
};

enum WarlockSummonedDemons
{
    SPELL_WARLOCK_GREATER_FELBOLT                   = 1277116,
    SPELL_WARLOCK_GRIMOIRE_OF_SACRIFICE_BUFF        = 196099,
    SPELL_WARLOCK_GRIMOIRE_OF_SERVICE               = 216187,
    SPELL_WARLOCK_SOUL_LINK                         = 108415,
    SPELL_WARLOCK_SUMMON_VILEFIEND_TALENT           = 1251778,
    SPELL_WARLOCK_SUMMON_VILEFIEND                  = 1251781,
    SPELL_WARLOCK_MARK_OF_SHATUG                    = 455449,
    SPELL_WARLOCK_SUMMON_GLOOMHOUND                 = 455465,
    SPELL_WARLOCK_BILE_SPIT                         = 267997,
    SPELL_WARLOCK_HEADBUTT                          = 267999,
    SPELL_WARLOCK_GLOOM_SLASH                       = 455491,
    SPELL_WARLOCK_BLIGHTED_MAW                      = 1276956,
    SPELL_WARLOCK_BLIGHTED_MAW_DAMAGE               = 1276960
};

enum WarlockDominionOfArgus
{
    SPELL_WARLOCK_DOMINION_OF_ARGUS                 = 1276163,
    SPELL_WARLOCK_DOMINION_OF_ARGUS_BUFF            = 1276166,
    SPELL_WARLOCK_DOMINION_OF_ARGUS_REFUND_TALENT   = 1276222,
    SPELL_WARLOCK_DOMINION_OF_ARGUS_REFUND          = 1276318,
    SPELL_WARLOCK_DOMINION_OF_ARGUS_JAILER          = 1276182,
    SPELL_WARLOCK_DOMINION_OF_ARGUS_INQUISITOR      = 1276283,
    SPELL_WARLOCK_DOMINION_OF_ARGUS_SACROLASH       = 1282501,
    SPELL_WARLOCK_DOMINION_OF_ARGUS_ALYTHESS        = 1282502,
    SPELL_WARLOCK_SOUL_BARRAGE                      = 1292384,
    SPELL_WARLOCK_SOUL_BARRAGE_DAMAGE               = 1292391,
    SPELL_WARLOCK_MIND_SEAR                         = 1280457,
    SPELL_WARLOCK_SHADOW_NOVA                       = 1282507,
    SPELL_WARLOCK_BLAZE                             = 1282533,
    NPC_WARLOCK_ANTORAN_JAILER                      = 255147,
    NPC_WARLOCK_ANTORAN_INQUISITOR                  = 258242,
    NPC_WARLOCK_LADY_SACROLASH                      = 260076,
    NPC_WARLOCK_GRAND_WARLOCK_ALYTHESS              = 260077
};

enum WarlockDreadstalker
{
    SPELL_WARLOCK_DREADBITE                         = 271971,
    SPELL_WARLOCK_DREADLASH                         = 264078,
    SPELL_WARLOCK_CARNIVOROUS_STALKERS              = 386194,
    SPELL_WARLOCK_REIGN_OF_TYRANNY                  = 1276748,
    SPELL_WARLOCK_TYRANTS_OBLATION                  = 1276746,
    SPELL_WARLOCK_TYRANTS_OBLATION_BUFF             = 1276767
};

enum WarlockDemonologyCreatures
{
    NPC_WARLOCK_WILD_IMP                            = 55659,
    NPC_WARLOCK_WILD_IMP_EMPOWERED                  = 143622,
    NPC_WARLOCK_DREADSTALKER                        = 98035,
    NPC_WARLOCK_FELGUARD                            = 17252,
    NPC_WARLOCK_VILEFIEND                           = 135816,
    NPC_WARLOCK_GLOOMHOUND                          = 226268,
    NPC_WARLOCK_PIT_LORD                            = 228574,
    NPC_WARLOCK_OVERLORD                            = 228575,
    NPC_WARLOCK_MOTHER_OF_CHAOS                     = 228576,
    NPC_WARLOCK_DEMONIC_TYRANT_ARMORED              = 250289
};

enum WarlockDemonologyData
{
    DATA_WARLOCK_DEMONIC_CORE_ROLLED                = 1,
    DATA_WARLOCK_IMPLODED_IMP                       = 2
};

enum WarlockSpellVisuals
{
    SPELL_VISUAL_WARLOCK_BILESCOURGE_BOMBERS_CRASH  = 75806
};

// 146739 - Corruption
// 445474 - Wither
class spell_warl_absolute_corruption : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_WARLOCK_ABSOLUTE_CORRUPTION, EFFECT_0 } });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_WARLOCK_ABSOLUTE_CORRUPTION);
    }

    void HandleApply(SpellEffIndex /*effIndex*/) const
    {
        if (Aura const* absoluteCorruption = GetCaster()->GetAura(SPELL_WARLOCK_ABSOLUTE_CORRUPTION))
        {
            Milliseconds duration = GetHitUnit()->IsPvP()
                ? Seconds(absoluteCorruption->GetSpellInfo()->GetEffect(EFFECT_0).CalcValueAsInt())
                : Milliseconds(-1);

            GetHitAura()->SetMaxDuration(duration.count());
            GetHitAura()->SetDuration(duration.count());
        }
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_warl_absolute_corruption::HandleApply, EFFECT_0, SPELL_EFFECT_APPLY_AURA);
    }
};

// Called by 17962 - Conflagrate
class spell_warl_backdraft : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo ({ SPELL_WARLOCK_BACKDRAFT, SPELL_WARLOCK_BACKDRAFT_PROC });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_WARLOCK_BACKDRAFT);
    }

    void HandleAfterCast() const
    {
        Unit* caster = GetCaster();
        caster->CastSpell(caster, SPELL_WARLOCK_BACKDRAFT_PROC, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell()
        });
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_warl_backdraft::HandleAfterCast);
    }
};

// 710 - Banish
class spell_warl_banish : public SpellScript
{
public:
    spell_warl_banish() {}

private:
    void HandleBanish(SpellMissInfo missInfo)
    {
        if (missInfo != SPELL_MISS_IMMUNE)
            return;

        if (Unit* target = GetHitUnit())
        {
            // Casting Banish on a banished target will remove applied aura
            if (Aura * banishAura = target->GetAura(GetSpellInfo()->Id, GetCaster()->GetGUID()))
                banishAura->Remove();
        }
    }

    void Register() override
    {
        BeforeHit += BeforeSpellHitFn(spell_warl_banish::HandleBanish);
    }
};

// 267211 - Bilescourge Bombers
class spell_warl_bilescourge_bombers : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARLOCK_BILESCOURGE_BOMBERS_AREATRIGGER });
    }

    void HandleHit(SpellEffIndex /*effIndex*/)
    {
        GetCaster()->CastSpell(GetCaster()->GetPosition(), SPELL_WARLOCK_BILESCOURGE_BOMBERS_AREATRIGGER, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell()
        });
    }

    void Register() override
    {
        OnEffectHit += SpellEffectFn(spell_warl_bilescourge_bombers::HandleHit, EFFECT_0, SPELL_EFFECT_CREATE_AREATRIGGER);
    }
};

class BilescourgeBombersEvent : public BasicEvent
{
public:
    explicit BilescourgeBombersEvent(Unit* caster, Position srcPos, Position destPos) : _caster(caster), _srcPos(srcPos), _destPos(destPos) { }

    bool Execute(uint64 /*time*/, uint32 /*diff*/) override
    {
        _caster->SendPlayOrphanSpellVisual(_srcPos, _destPos, SPELL_VISUAL_WARLOCK_BILESCOURGE_BOMBERS_CRASH, 0.5f, true);
        _caster->CastSpell(_destPos, SPELL_WARLOCK_BILESCOURGE_BOMBERS_MISSILE);
        return true;
    }

private:
    Unit* _caster;
    Position _srcPos;
    Position _destPos;
};

// 15141 - Bilescourge Bombers
struct at_warl_bilescourge_bombers : AreaTriggerAI
{
    static constexpr uint8 MAX_TICKS = 12;

    at_warl_bilescourge_bombers(AreaTrigger* areatrigger) : AreaTriggerAI(areatrigger) { }

    void OnCreate(Spell const* /*creatingSpell*/) override
    {
        Unit* caster = at->GetCaster();
        if (!caster)
            return;

        AreaTrigger* targetAt = caster->GetAreaTrigger(SPELL_WARLOCK_BILESCOURGE_BOMBERS);
        if (!targetAt)
            return;

        int32 tickRate = at->GetTotalDuration() / MAX_TICKS;

        for (uint8 i = 1; i <= 12; i++)
            caster->m_Events.AddEventAtOffset(new BilescourgeBombersEvent(caster, at->GetPosition(), targetAt->GetPosition()), Milliseconds(tickRate * i));
    }
};

// 111400 - Burning Rush
class spell_warl_burning_rush : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_1 } });
    }

    SpellCastResult CheckApplyAura()
    {
        Unit* caster = GetCaster();

        if (caster->GetHealthPct() <= GetEffectInfo(EFFECT_1).CalcValue(caster))
        {
            SetCustomCastResultMessage(SPELL_CUSTOM_ERROR_YOU_DONT_HAVE_ENOUGH_HEALTH);
            return SPELL_FAILED_CUSTOM_ERROR;
        }

        return SPELL_CAST_OK;
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_warl_burning_rush::CheckApplyAura);
    }
};

// 111400 - Burning Rush
class spell_warl_burning_rush_aura : public AuraScript
{
    void PeriodicTick(AuraEffect const* aurEff)
    {
        if (GetTarget()->GetHealthPct() <= aurEff->GetAmount())
        {
            PreventDefaultAction();
            Remove();
        }
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_warl_burning_rush_aura::PeriodicTick, EFFECT_1, SPELL_AURA_PERIODIC_DAMAGE_PERCENT);
    }
};

// 152108 - Cataclysm
class spell_warl_cataclysm : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARLOCK_IMMOLATE_PERIODIC });
    }

    void HandleHit(SpellEffIndex /*effIndex*/) const
    {
        GetCaster()->CastSpell(GetHitUnit(), SPELL_WARLOCK_IMMOLATE_PERIODIC, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell()
        });
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_warl_cataclysm::HandleHit, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 228312 - Immolate (attached to 157736 - Immolate and 445474 - Wither)
class spell_warl_channel_demonfire_activator : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARLOCK_CHANNEL_DEMONFIRE_ACTIVATOR });
    }

    void ApplyEffect(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/) const
    {
        if (Unit* caster = GetCaster())
            caster->CastSpell(caster, SPELL_WARLOCK_CHANNEL_DEMONFIRE_ACTIVATOR, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
                .SpellValueOverrides = { { SPELLVALUE_DURATION, GetDuration() } }
            });
    }

    void RemoveEffect(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/) const
    {
        Unit* caster = GetCaster();
        if (!caster)
            return;

        Unit* validTarget = nullptr;
        Trinity::UnitAuraCheck check(true, GetId(), caster->GetGUID());
        Trinity::UnitSearcher searcher(caster, validTarget, check);
        Cell::VisitAllObjects(caster, searcher, 100.f);

        if (!validTarget)
            caster->RemoveAurasDueToSpell(SPELL_WARLOCK_CHANNEL_DEMONFIRE_ACTIVATOR);
    }

    void Register() override
    {
        OnEffectApply += AuraEffectApplyFn(spell_warl_channel_demonfire_activator::ApplyEffect, EFFECT_0, SPELL_AURA_PERIODIC_DAMAGE, AURA_EFFECT_HANDLE_REAL_OR_REAPPLY_MASK);
        OnEffectRemove += AuraEffectRemoveFn(spell_warl_channel_demonfire_activator::RemoveEffect, EFFECT_0, SPELL_AURA_PERIODIC_DAMAGE, AURA_EFFECT_HANDLE_REAL);
    }
};

// 196447 - Channel Demonfire
class spell_warl_channel_demonfire_periodic : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARLOCK_CHANNEL_DEMONFIRE_SELECTOR });
    }

    void HandleEffectPeriodic(AuraEffect const* aurEff) const
    {
        if (Unit* caster = GetCaster())
            caster->CastSpell(caster, SPELL_WARLOCK_CHANNEL_DEMONFIRE_SELECTOR, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
                .TriggeringAura = aurEff
            });
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_warl_channel_demonfire_periodic::HandleEffectPeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 196449 - Channel Demonfire
class spell_warl_channel_demonfire_selector : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo ({ SPELL_WARLOCK_CHANNEL_DEMONFIRE_DAMAGE, SPELL_WARLOCK_IMMOLATE_PERIODIC, SPELL_WARLOCK_WITHER_TALENT, SPELL_WARLOCK_IMMOLATE_PERIODIC });
    }

    void FilterTargets(std::list<WorldObject*>& targets) const
    {
        uint32 auraFilter = GetCaster()->HasAura(SPELL_WARLOCK_WITHER_TALENT)
            ? SPELL_WARLOCK_WITHER_PERIODIC
            : SPELL_WARLOCK_IMMOLATE_PERIODIC;
        targets.remove_if(Trinity::UnitAuraCheck(false, auraFilter, GetCaster()->GetGUID()));
    }

    void HandleDamage(SpellEffIndex /*effIndex*/) const
    {
        GetCaster()->CastSpell(GetHitUnit(), SPELL_WARLOCK_CHANNEL_DEMONFIRE_DAMAGE, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell()
        });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_warl_channel_demonfire_selector::FilterTargets, EFFECT_0, TARGET_UNIT_DEST_AREA_ENEMY);
        OnEffectLaunchTarget += SpellEffectFn(spell_warl_channel_demonfire_selector::HandleDamage, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 116858 - Chaos Bolt
class spell_warl_chaos_bolt : public SpellScript
{
    bool Load() override
    {
        return GetCaster()->GetTypeId() == TYPEID_PLAYER;
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        SetHitDamage(GetHitDamage() + CalculatePct(GetHitDamage(), GetCaster()->ToPlayer()->m_activePlayerData->SpellCritPercentage));
    }

    void CalcCritChance(Unit const* /*victim*/, float& critChance)
    {
        critChance = 100.0f;
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_warl_chaos_bolt::HandleDummy, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
        OnCalcCritChance += SpellOnCalcCritChanceFn(spell_warl_chaos_bolt::CalcCritChance);
    }
};

// 17962 - Conflagrate
class spell_warl_conflagrate : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo ({ SPELL_WARLOCK_CONFLAGRATE_ENERGIZE });
    }

    void HandleAfterCast(SpellEffIndex /*effIndex*/) const
    {
        GetCaster()->CastSpell(GetCaster(), SPELL_WARLOCK_CONFLAGRATE_ENERGIZE, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell()
        });
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_warl_conflagrate::HandleAfterCast, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 6201 - Create Healthstone
class spell_warl_create_healthstone : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARLOCK_CREATE_HEALTHSTONE });
    }

    bool Load() override
    {
        return GetCaster()->GetTypeId() == TYPEID_PLAYER;
    }

    void HandleScriptEffect(SpellEffIndex /*effIndex*/)
    {
        GetCaster()->CastSpell(GetCaster(), SPELL_WARLOCK_CREATE_HEALTHSTONE, true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_warl_create_healthstone::HandleScriptEffect, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

// Keeps only the enemies carrying the caster's Agony, Corruption, Wither or Unstable Affliction.
static void KeepAfflictedTargets(std::list<WorldObject*>& targets, ObjectGuid const& casterGuid)
{
    targets.remove_if([&casterGuid](WorldObject const* object)
    {
        Unit const* target = object->ToUnit();
        if (!target)
            return true;

        for (uint32 dot : { SPELL_WARLOCK_AGONY, SPELL_WARLOCK_CORRUPTION_DAMAGE, SPELL_WARLOCK_WITHER_PERIODIC, SPELL_WARLOCK_UNSTABLE_AFFLICTION })
            if (target->HasAura(dot, casterGuid))
                return false;
        return true;
    });
}

// 1257065 - Dark Harvest
class spell_warl_dark_harvest_damage : public SpellScript
{
    // Dark Harvest consumes "each target afflicted by your damaging periodic effects": the 100 yd area keeps only the
    // enemies carrying the caster's damaging periodic effects.
    void FilterTargets(std::list<WorldObject*>& targets) const
    {
        KeepAfflictedTargets(targets, GetCaster()->GetGUID());
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_warl_dark_harvest_damage::FilterTargets, EFFECT_0, TARGET_UNIT_DEST_AREA_ENEMY);
    }
};

// 1259886 - Cull the Weak
class spell_warl_cull_the_weak : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARLOCK_DARK_HARVEST });
    }

    void HandleEffectProc(AuraEffect const* aurEff, ProcEventInfo const& /*eventInfo*/) const
    {
        GetTarget()->GetSpellHistory()->ModifyCooldown(SPELL_WARLOCK_DARK_HARVEST, -Milliseconds(aurEff->GetAmountAsInt()));
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_warl_cull_the_weak::HandleEffectProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 453172 - Cunning Cruelty
class spell_warl_cunning_cruelty : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARLOCK_SHADOWBOLT_VOLLEY_AREA });
    }

    bool CheckProc(AuraEffect const* /*aurEff*/, ProcEventInfo const& eventInfo)
    {
        // Shadow Bolt proc chance is 50%
        // Drain Soul proc chance is 25%
        float chance = 50.0f;
        if (eventInfo.GetSpellInfo()->IsAffected(SPELLFAMILY_WARLOCK, { 0x800000 }))
            chance = 25.0f;

        return roll_chance(chance, _rng);
    }

    static void HandleProc(AuraScript const&, AuraEffect const* /*aurEff*/, ProcEventInfo const& eventInfo)
    {
        eventInfo.GetActor()->CastSpell(eventInfo.GetActionTarget()->GetPosition(), SPELL_WARLOCK_SHADOWBOLT_VOLLEY_AREA, TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR);
    }

    void Register() override
    {
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_warl_cunning_cruelty::CheckProc, EFFECT_0, SPELL_AURA_DUMMY);
        OnEffectProc += AuraEffectProcFn(spell_warl_cunning_cruelty::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }

    PseudoRandomDistributionState _rng;
};

// 108416 - Dark Pact
class spell_warl_dark_pact : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_1 }, { spellInfo->Id, EFFECT_2 } });
    }

    void CalculateAmount(AuraEffect const* /*aurEff*/, SpellEffectValue& amount, bool& canBeRecalculated)
    {
        canBeRecalculated = false;
        if (Unit* caster = GetCaster())
        {
            float extraAmount = caster->SpellBaseDamageBonusDone(GetSpellInfo()->GetSchoolMask()) * 2.5f;
            uint64 absorb = caster->CountPctFromCurHealth(GetEffectInfo(EFFECT_1).CalcValue(caster));
            caster->SetHealth(caster->GetHealth() - absorb);
            amount = CalculatePct(absorb, GetEffectInfo(EFFECT_2).CalcValue(caster)) + extraAmount;
        }
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_warl_dark_pact::CalculateAmount, EFFECT_0, SPELL_AURA_SCHOOL_ABSORB);
    }
};

struct spell_warl_deaths_embrace_impl
{
    static void HandleDamageOrHealingCalculation(Unit const* caster, Unit const* target, float& pctMod, SpellEffIndex inreaseEffect, SpellEffIndex healthLimitEffect)
    {
        Aura const* deathsEmbrace = caster->GetAura(SPELL_WARLOCK_DEATHS_EMBRACE, ObjectGuid::Empty, ObjectGuid::Empty, 1 << inreaseEffect | 1 << healthLimitEffect);
        if (!deathsEmbrace)
            return;

        if (!target->HealthBelowPct(deathsEmbrace->GetEffect(healthLimitEffect)->GetAmount()))
            return;

        AddPct(pctMod, deathsEmbrace->GetEffect(inreaseEffect)->GetAmount());
    }
};

// Called by 324540 - Malefic Rapture
class spell_warl_deaths_embrace : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_WARLOCK_DEATHS_EMBRACE, EFFECT_3 } });
    }

    void HandleDamageCalculation(SpellEffectInfo const& /*spellEffectInfo*/, Unit const* victim, int32 const& /*damage*/, int32 const& /*flatMod*/, float& pctMod) const
    {
        spell_warl_deaths_embrace_impl::HandleDamageOrHealingCalculation(GetCaster(), victim, pctMod, EFFECT_2, EFFECT_3);
    }

    void Register() override
    {
        CalcDamage += SpellCalcDamageFn(spell_warl_deaths_embrace::HandleDamageCalculation);
    }
};

// Called by 980 - Agony, 146739 - Corruption, 316099 - Unstable Affliction and 198590 - Drain Soul
// Death's Embrace 234876 (Affliction talent): "Agony, Corruption, Unstable Affliction, Seed of Corruption, and Drain Soul deal up
// to $s1% increased damage on targets below $m2% health. Damage increase is higher against lower health targets." The bonus is
// effect 0 scaled by (1 - health% / effect 1), as SimulationCraft's warlock module computes it.
class spell_warl_deaths_embrace_dots : public AuraScript
{
    static constexpr uint32 SPELL_WARLOCK_DEATHS_EMBRACE_AFFLICTION = 234876;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_WARLOCK_DEATHS_EMBRACE_AFFLICTION, EFFECT_1 } });
    }

    void CalculateDamage(AuraEffect const* /*aurEff*/, Unit const* victim, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
    {
        Unit const* caster = GetCaster();
        if (!caster)
            return;

        AuraEffect const* increase = caster->GetAuraEffect(SPELL_WARLOCK_DEATHS_EMBRACE_AFFLICTION, EFFECT_0);
        if (!increase)
            return;

        float const healthLimit = float(sSpellMgr->AssertSpellInfo(SPELL_WARLOCK_DEATHS_EMBRACE_AFFLICTION, DIFFICULTY_NONE)->GetEffect(EFFECT_1).CalcValue(caster));
        float const healthPct = victim->GetHealthPct();
        if (healthLimit <= 0.0f || healthPct >= healthLimit)
            return;

        AddPct(pctMod, increase->GetAmount() * (1.0f - healthPct / healthLimit));
    }

    void Register() override
    {
        DoEffectCalcDamageAndHealing += AuraEffectCalcDamageFn(spell_warl_deaths_embrace_dots::CalculateDamage, EFFECT_ALL, SPELL_AURA_PERIODIC_DAMAGE);
    }
};

// 234153 - Drain Life
class spell_warl_deaths_embrace_drain_life : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_WARLOCK_DEATHS_EMBRACE, EFFECT_1 } });
    }

    void CalculateHeal(AuraEffect const* /*aurEff*/, Unit const* victim, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
    {
        Unit const* caster = GetCaster();
        if (!caster)
            return;

        if (caster != victim)   // check who is being targeted, this hook is called for both damage and healing of PERIODIC_LEECH
            return;

        spell_warl_deaths_embrace_impl::HandleDamageOrHealingCalculation(caster, caster, pctMod, EFFECT_0, EFFECT_1);
    }

    void Register() override
    {
        DoEffectCalcDamageAndHealing += AuraEffectCalcHealingFn(spell_warl_deaths_embrace_drain_life::CalculateHeal, EFFECT_0, SPELL_AURA_PERIODIC_LEECH);
    }
};

// 264178 - Demonbolt
class spell_warl_demonbolt : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo ({ SPELL_WARLOCK_DEMONBOLT_ENERGIZE });
    }

    void HandleAfterCast() const
    {
        GetCaster()->CastSpell(GetCaster(), SPELL_WARLOCK_DEMONBOLT_ENERGIZE, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell()
        });
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_warl_demonbolt::HandleAfterCast);
    }
};

// Diabolist: Diabolic Ritual 428514 runs its rituals in turn - Overlord, Mother of Chaos, Pit Lord. A Hand of Gul'dan that spends
// Soul Shards first spends a Demonic Art the caster holds (summoning that demon), then shortens the running ritual by effect 0
// seconds per shard (Infernal Machine 429917 adds its effect 0 milliseconds while the Demonic Tyrant is out), or starts the ritual
// after the one whose Art it spent when none runs. A ritual that runs out leaves its Demonic Art.
namespace spell_warl_diabolist_impl
{
    struct Stage
    {
        uint32 Ritual;
        uint32 Art;
        uint32 Summon;
    };

    constexpr std::array<Stage, 3> Stages =
    { {
        { SPELL_WARLOCK_DIABOLIC_RITUAL_OVERLORD, SPELL_WARLOCK_DEMONIC_ART_OVERLORD, SPELL_WARLOCK_SUMMON_OVERLORD },
        { SPELL_WARLOCK_DIABOLIC_RITUAL_MOTHER_OF_CHAOS, SPELL_WARLOCK_DEMONIC_ART_MOTHER_OF_CHAOS, SPELL_WARLOCK_SUMMON_MOTHER_OF_CHAOS },
        { SPELL_WARLOCK_DIABOLIC_RITUAL_PIT_LORD, SPELL_WARLOCK_DEMONIC_ART_PIT_LORD, SPELL_WARLOCK_SUMMON_PIT_LORD }
    } };

    // the summoned demon's gift: Secrets of the Coven 428518 turns the next Shadow Bolt into Infernal Bolt after a Mother of
    // Chaos, Ruination 428522 the next Hand of Gul'dan into Ruination after a Pit Lord
    void Summon(Unit* caster, size_t stage, Spell const* triggeringSpell)
    {
        CastSpellExtraArgs args(TRIGGERED_FULL_MASK);
        args.SetTriggeringSpell(triggeringSpell);
        caster->CastSpell(caster, Stages[stage].Summon, args);

        if (Stages[stage].Summon == SPELL_WARLOCK_SUMMON_MOTHER_OF_CHAOS && caster->HasAura(SPELL_WARLOCK_SECRETS_OF_THE_COVEN))
            caster->CastSpell(caster, SPELL_WARLOCK_INFERNAL_BOLT_BUFF, args);
        if (Stages[stage].Summon == SPELL_WARLOCK_SUMMON_PIT_LORD && caster->HasAura(SPELL_WARLOCK_RUINATION_TALENT))
            caster->CastSpell(caster, SPELL_WARLOCK_RUINATION_BUFF, args);
    }

    // Diabolic Oculi 1268709: each shortening of a ritual adds a Diabolic Oculus (Demonic Oculi 1269643, up to its stack cap); spending
    // a Demonic Art sends them all at the cast's target as one Eye Explosion 1269800 that deals its damage once per Oculus, and Mind's
    // Eyes 1268716 gives a stack of 1269879 per Oculus first (SimulationCraft midnight eye_explosion_t)
    void AddOculus(Unit* caster, Spell const* triggeringSpell)
    {
        if (caster->HasAura(SPELL_WARLOCK_DIABOLIC_OCULI))
            caster->CastSpell(caster, SPELL_WARLOCK_DEMONIC_OCULI, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_FULL_MASK,
                .TriggeringSpell = triggeringSpell
            });
    }

    void ExplodeOculi(Unit* caster, Spell const* triggeringSpell)
    {
        Aura* oculi = caster->GetAura(SPELL_WARLOCK_DEMONIC_OCULI);
        if (!oculi)
            return;

        int32 const eyes = oculi->GetStackAmount();
        if (caster->HasAura(SPELL_WARLOCK_MINDS_EYES))
            for (int32 i = 0; i < eyes; ++i)
                caster->CastSpell(caster, SPELL_WARLOCK_MINDS_EYES_BUFF, CastSpellExtraArgsInit{
                    .TriggerFlags = TRIGGERED_FULL_MASK,
                    .TriggeringSpell = triggeringSpell
                });

        Unit* target = triggeringSpell ? triggeringSpell->m_targets.GetUnitTarget() : nullptr;
        if (!target || !target->IsAlive())
            target = caster->GetVictim();
        if (target && target->IsAlive())
            caster->CastSpell(target, SPELL_WARLOCK_EYE_EXPLOSION, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_FULL_MASK,
                .TriggeringSpell = triggeringSpell,
                .CustomArg = eyes
            });
        TC_LOG_DEBUG("spells.warlock", "Diabolic Oculi: owner '{}' explodes {} at {}", caster->GetName(), eyes, target ? target->GetEntry() : 0);
        caster->RemoveAura(oculi);
    }

    void SpendShards(Unit* caster, int32 shards, Spell const* triggeringSpell)
    {
        AuraEffect const* talent = caster->GetAuraEffect(SPELL_WARLOCK_DIABOLIC_RITUAL, EFFECT_0);
        if (!talent || shards <= 0)
            return;

        Optional<size_t> spentArt;
        for (size_t i = 0; i < Stages.size(); ++i)
        {
            if (!caster->HasAura(Stages[i].Art))
                continue;
            caster->RemoveAurasDueToSpell(Stages[i].Art);
            Summon(caster, i, triggeringSpell);
            ExplodeOculi(caster, triggeringSpell);
            spentArt = i;
            break;
        }

        for (Stage const& stage : Stages)
        {
            Aura* ritual = caster->GetAura(stage.Ritual);
            if (!ritual)
                continue;

            int32 reduction = talent->GetAmountAsInt() * shards * int32(IN_MILLISECONDS);
            if (AuraEffect const* machine = caster->GetAuraEffect(SPELL_WARLOCK_INFERNAL_MACHINE, EFFECT_0))
                if (caster->HasAura(SPELL_WARLOCK_SUMMON_DEMONIC_TYRANT))
                    reduction += machine->GetAmountAsInt();

            int32 const remaining = ritual->GetDuration() - reduction;
            TC_LOG_DEBUG("spells.warlock", "Diabolic Ritual {}: owner '{}' shards {} reduction {} ms remaining {} ms",
                stage.Ritual, caster->GetName(), shards, reduction, remaining);
            if (remaining > 0)
                ritual->SetDuration(remaining);
            else
                ritual->Remove(AURA_REMOVE_BY_EXPIRE);
            AddOculus(caster, triggeringSpell);
            return;
        }

        size_t const next = spentArt ? (*spentArt + 1) % Stages.size() : 0;
        caster->CastSpell(caster, Stages[next].Ritual, CastSpellExtraArgs(TRIGGERED_FULL_MASK).SetTriggeringSpell(triggeringSpell));
        TC_LOG_DEBUG("spells.warlock", "Diabolic Ritual {}: owner '{}' starts (Demonic Art spent {})", Stages[next].Ritual,
            caster->GetName(), spentArt ? int32(Stages[*spentArt].Art) : 0);
    }
}

// Dominion of Argus 1276163: the Demonic Tyrant leaves Dominion of Argus 1276166 on its owner; while it is up each Hand of Gul'dan
// (and Ruination) adds a stack, and the stack after effect 0 more casts summons a demon from Argus and drops back to one. Dominion of
// Argus 1276222 refunds a Soul Shard 1276318 per such cast. The demon is one of four at even odds; a second Grand Warlock Alythess
// becomes an Antoran Jailer and a second Lady Sacrolash an Antoran Inquisitor while the first is out (SimulationCraft midnight
// summon_dominion_of_argus_pet).
namespace spell_warl_dominion_of_argus_impl
{
    bool HasActive(Unit* owner, uint32 entry)
    {
        for (Unit const* controlled : owner->m_Controlled)
            if (controlled && controlled->GetEntry() == entry && controlled->IsAlive() && controlled->IsInWorld())
                return true;
        return false;
    }

    void SummonDemon(Unit* caster, Spell const* triggeringSpell)
    {
        static constexpr std::array<uint32, 4> Summons =
        {
            SPELL_WARLOCK_DOMINION_OF_ARGUS_JAILER, SPELL_WARLOCK_DOMINION_OF_ARGUS_INQUISITOR,
            SPELL_WARLOCK_DOMINION_OF_ARGUS_ALYTHESS, SPELL_WARLOCK_DOMINION_OF_ARGUS_SACROLASH
        };
        uint32 summon = Trinity::Containers::SelectRandomContainerElement(Summons);
        if (summon == SPELL_WARLOCK_DOMINION_OF_ARGUS_ALYTHESS && HasActive(caster, NPC_WARLOCK_GRAND_WARLOCK_ALYTHESS))
            summon = SPELL_WARLOCK_DOMINION_OF_ARGUS_JAILER;
        else if (summon == SPELL_WARLOCK_DOMINION_OF_ARGUS_SACROLASH && HasActive(caster, NPC_WARLOCK_LADY_SACROLASH))
            summon = SPELL_WARLOCK_DOMINION_OF_ARGUS_INQUISITOR;

        caster->CastSpell(caster, summon, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringSpell = triggeringSpell
        });
        TC_LOG_DEBUG("spells.warlock", "Dominion of Argus: owner '{}' summons {}", caster->GetName(), summon);
    }

    void OnHandOfGuldan(Unit* caster, Spell const* triggeringSpell)
    {
        Aura* dominion = caster->GetAura(SPELL_WARLOCK_DOMINION_OF_ARGUS_BUFF);
        if (!dominion)
            return;

        if (caster->HasAura(SPELL_WARLOCK_DOMINION_OF_ARGUS_REFUND_TALENT))
            caster->CastSpell(caster, SPELL_WARLOCK_DOMINION_OF_ARGUS_REFUND, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_FULL_MASK,
                .TriggeringSpell = triggeringSpell
            });

        AuraEffect const* every = dominion->GetEffect(EFFECT_0);
        int32 const casts = std::max<int32>(every ? every->GetAmount() : 2, 1);
        int32 const stacks = dominion->GetStackAmount() + 1;
        if (stacks > casts)
        {
            dominion->SetStackAmount(1);
            SummonDemon(caster, triggeringSpell);
        }
        else
            dominion->SetStackAmount(uint8(stacks));
    }
}

// 431944 - Diabolic Ritual: Overlord
// 432815 - Diabolic Ritual: Mother of Chaos
// 432816 - Diabolic Ritual: Pit Lord
// a ritual that runs out (or is shortened to nothing) grants its Demonic Art
class spell_warl_diabolic_ritual_stage : public AuraScript
{
    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/) const
    {
        if (GetTargetApplication()->GetRemoveMode() != AURA_REMOVE_BY_EXPIRE)
            return;

        Unit* target = GetTarget();
        for (spell_warl_diabolist_impl::Stage const& stage : spell_warl_diabolist_impl::Stages)
            if (stage.Ritual == GetId())
                target->CastSpell(target, stage.Art, CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK });
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_warl_diabolic_ritual_stage::HandleRemove, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 434635 - Ruination (the Hand of Gul'dan Ruination 433885 turns it into): spends the buff and summons its effect 1 Wild Imps
class spell_warl_ruination : public SpellScript
{
    void HandleAfterCast() const
    {
        Unit* caster = GetCaster();
        caster->RemoveAurasDueToSpell(SPELL_WARLOCK_RUINATION_BUFF);

        SpellInfo const* buff = sSpellMgr->AssertSpellInfo(SPELL_WARLOCK_RUINATION_BUFF, GetCastDifficulty());
        int32 const imps = buff->GetEffects().size() > EFFECT_1 ? buff->GetEffect(EFFECT_1).CalcValue(caster) : 0;
        for (int32 i = 0; i < imps; ++i)
            caster->CastSpell(caster, SPELL_WARLOCK_WILD_IMP_SUMMON, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_FULL_MASK,
                .TriggeringSpell = GetSpell()
            });

        spell_warl_dominion_of_argus_impl::OnHandOfGuldan(caster, GetSpell());
    }

    // effect 0 drops 434636 at the target's position, whose own enemy-target implicit target then has no unit: the meteor strikes
    // the cast's target instead
    void HandleMissile(SpellEffIndex effIndex)
    {
        PreventHitDefaultEffect(effIndex);
        if (Unit* target = GetExplTargetUnit())
            GetCaster()->CastSpell(target, GetEffectInfo(effIndex).TriggerSpell, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_FULL_MASK,
                .TriggeringSpell = GetSpell()
            });
    }

    void Register() override
    {
        OnEffectHit += SpellEffectFn(spell_warl_ruination::HandleMissile, EFFECT_0, SPELL_EFFECT_TRIGGER_MISSILE);
        AfterCast += SpellCastFn(spell_warl_ruination::HandleAfterCast);
    }
};

// 434506 - Infernal Bolt (the Shadow Bolt Infernal Bolt 433891 turns it into): spends the buff
class spell_warl_infernal_bolt : public SpellScript
{
    void HandleAfterCast() const
    {
        GetCaster()->RemoveAurasDueToSpell(SPELL_WARLOCK_INFERNAL_BOLT_BUFF);
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_warl_infernal_bolt::HandleAfterCast);
    }
};

// Diabolic Ritual 428514: effect 2 is the percent the Diabolist demons' damage changes by for a Demonology warlock, effect 3 the one
// for a Destruction warlock
namespace spell_warl_diabolist_impl
{
    void ApplyDemonDamagePct(Unit const* owner, float& pctMod)
    {
        Player const* warlock = owner ? owner->ToPlayer() : nullptr;
        if (!warlock)
            return;

        SpellEffIndex const effect = warlock->GetPrimarySpecialization() == ChrSpecialization::WarlockDemonology ? EFFECT_2 : EFFECT_3;
        if (AuraEffect const* ritual = warlock->GetAuraEffect(SPELL_WARLOCK_DIABOLIC_RITUAL, effect))
            AddPct(pctMod, ritual->GetAmount());
    }
}

// 432596 - Chaos Salvo (the Mother of Chaos's bolt), 434404 - Felseeker (the Pit Lord's beat)
class spell_warl_diabolist_demon_damage : public SpellScript
{
    void CalculateDamage(SpellEffectInfo const& /*spellEffectInfo*/, Unit const* /*victim*/, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
    {
        spell_warl_diabolist_impl::ApplyDemonDamagePct(GetCaster()->GetOwner(), pctMod);
    }

    void Register() override
    {
        CalcDamage += SpellCalcDamageFn(spell_warl_diabolist_demon_damage::CalculateDamage);
    }
};

// 432120 - Wicked Cleave (the Overlord's attack, triggered by its Charge 432113)
// the effect's attack power coefficient reads the Overlord's attack power, which is its owner's spell power (SimulationCraft midnight
// overlord_t owner_coeff.ap_from_sp), at the Diabolist demons' damage for the owner's specialization.
// Cloven Souls 428517 marks every enemy struck with Cloven Soul 434424.
class spell_warl_wicked_cleave : public SpellScript
{
    void CalculateDamage(SpellEffectInfo const& spellEffectInfo, Unit const* /*victim*/, int32& /*damage*/, int32& flatMod, float& pctMod) const
    {
        Unit* owner = GetCaster()->GetOwner();
        if (!owner)
            return;

        float const spellPower = float(owner->SpellBaseDamageBonusDone(GetSpellInfo()->GetSchoolMask()));
        flatMod = int32(spellEffectInfo.BonusCoefficientFromAP * spellPower);
        spell_warl_diabolist_impl::ApplyDemonDamagePct(owner, pctMod);
    }

    void HandleHit(SpellEffIndex /*effIndex*/) const
    {
        Unit* owner = GetCaster()->GetOwner();
        if (owner && owner->HasAura(SPELL_WARLOCK_CLOVEN_SOULS))
            owner->CastSpell(GetHitUnit(), SPELL_WARLOCK_CLOVEN_SOUL, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_FULL_MASK,
                .TriggeringSpell = GetSpell()
            });
    }

    void Register() override
    {
        CalcDamage += SpellCalcDamageFn(spell_warl_wicked_cleave::CalculateDamage);
        OnEffectHitTarget += SpellEffectFn(spell_warl_wicked_cleave::HandleHit, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 432569 - Chaos Salvo (the Mother of Chaos's barrage): each tick of effect 0, which names no spell, fires a bolt 432592
class spell_warl_chaos_salvo : public AuraScript
{
    void HandlePeriodic(AuraEffect const* /*aurEff*/)
    {
        PreventDefaultAction();
        Unit* caster = GetCaster();
        Unit* target = GetTarget();
        if (!caster || !caster->IsAlive() || !target->IsAlive())
            return;

        caster->CastSpell(target, SPELL_WARLOCK_CHAOS_SALVO_MISSILE, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK
        });
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_warl_chaos_salvo::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL);
    }
};

// 105174 - Hand of Gul'dan
class spell_warl_hand_of_guldan : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_0 } })
            && ValidateSpellInfo({ SPELL_WARLOCK_HAND_OF_GULDAN_DAMAGE, SPELL_WARLOCK_WILD_IMP_SUMMON });
    }

    // Soul Shards are stored at 10 per shard (PowerType DisplayModifier); the cast spends up to effect 0's base points of them.
    // AfterCast has no effect value, so the cap is read from the spell's effect 0 itself.
    int32 GetShardsSpent() const
    {
        int32 shards = 0;
        for (SpellPowerCost const& cost : GetSpell()->GetPowerCost())
            if (cost.Power == POWER_SOUL_SHARDS)
                shards += cost.Amount / 10;

        int32 const cap = GetSpellInfo()->GetEffect(EFFECT_0).CalcValue(GetCaster());
        return std::clamp(shards, 1, std::max(cap, 1));
    }

    void HandleDummy(SpellEffIndex /*effIndex*/) const
    {
        Unit* caster = GetCaster();
        int32 shards = GetShardsSpent();

        // the impact deals its damage once per shard spent
        caster->CastSpell(GetHitUnit(), SPELL_WARLOCK_HAND_OF_GULDAN_DAMAGE, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringSpell = GetSpell(),
            .CustomArg = shards
        });

        // and one Wild Imp bursts out per shard spent
        for (int32 i = 0; i < shards; ++i)
            caster->CastSpell(caster, SPELL_WARLOCK_WILD_IMP_SUMMON, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_FULL_MASK,
                .TriggeringSpell = GetSpell()
            });

        // Imp Gang Boss: the talent's effect 0 counts the imps of this cast that get the damage buff; the imps of this
        // cast are the caster's newest ones
        if (AuraEffect const* gangBoss = caster->GetAuraEffect(SPELL_WARLOCK_IMP_GANG_BOSS, EFFECT_0))
        {
            std::list<TempSummon*> imps;
            caster->GetAllMinionsByEntry(imps, NPC_WARLOCK_WILD_IMP);
            std::vector<TempSummon*> newest(imps.begin(), imps.end());
            std::erase_if(newest, [](TempSummon const* imp) { return !imp->IsAlive() || !imp->IsInWorld(); });
            std::ranges::sort(newest, std::greater<>(), [](TempSummon const* imp) { return imp->GetGUID().GetCounter(); });
            if (newest.size() > size_t(shards))
                newest.resize(size_t(shards));
            int32 bosses = std::max<int32>(gangBoss->GetAmount(), 0);
            for (TempSummon* imp : newest)
            {
                if (bosses-- <= 0)
                    break;
                caster->CastSpell(imp, SPELL_WARLOCK_IMP_GANG_BOSS_BUFF, CastSpellExtraArgsInit{
                    .TriggerFlags = TRIGGERED_FULL_MASK,
                    .TriggeringSpell = GetSpell()
                });
            }
        }
    }

    void HandleAfterCast() const
    {
        spell_warl_diabolist_impl::SpendShards(GetCaster(), GetShardsSpent(), GetSpell());
        spell_warl_dominion_of_argus_impl::OnHandOfGuldan(GetCaster(), GetSpell());
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_warl_hand_of_guldan::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
        AfterCast += SpellCastFn(spell_warl_hand_of_guldan::HandleAfterCast);
    }
};

// 86040 - Hand of Gul'dan (damage)
class spell_warl_hand_of_guldan_damage : public SpellScript
{
    void HandleDamage(SpellEffIndex /*effIndex*/)
    {
        int32 const* shards = std::any_cast<int32>(&GetSpell()->m_customArg);
        if (!shards)
            return;

        int32 damage = GetHitDamage() * *shards;
        // Gloom of Nathreza 429899: effect 0 percent more damage per Soul Shard spent
        if (AuraEffect const* gloom = GetCaster()->GetAuraEffect(SPELL_WARLOCK_GLOOM_OF_NATHREZA, EFFECT_0))
            AddPct(damage, gloom->GetAmountAsInt() * *shards);
        SetHitDamage(damage);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_warl_hand_of_guldan_damage::HandleDamage, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 104316 - Call Dreadstalkers
class spell_warl_call_dreadstalkers : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_0 } })
            && ValidateSpellInfo({ SPELL_WARLOCK_CALL_DREADSTALKERS_SUMMON, SPELL_WARLOCK_SUMMON_VILEFIEND, SPELL_WARLOCK_SUMMON_GLOOMHOUND });
    }

    void HandleDummy(SpellEffIndex /*effIndex*/) const
    {
        Unit* caster = GetCaster();
        for (int32 i = 0; i < GetEffectValueAsInt(); ++i)
            caster->CastSpell(caster, SPELL_WARLOCK_CALL_DREADSTALKERS_SUMMON, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_FULL_MASK,
                .TriggeringSpell = GetSpell()
            });

        // Summon Vilefiend 1251778: a Vilefiend comes with the Dreadstalkers, with Mark of Shatug 455449 a Gloomhound
        if (caster->HasAura(SPELL_WARLOCK_SUMMON_VILEFIEND_TALENT))
            caster->CastSpell(caster, caster->HasAura(SPELL_WARLOCK_MARK_OF_SHATUG) ? SPELL_WARLOCK_SUMMON_GLOOMHOUND : SPELL_WARLOCK_SUMMON_VILEFIEND,
                CastSpellExtraArgsInit{
                    .TriggerFlags = TRIGGERED_FULL_MASK,
                    .TriggeringSpell = GetSpell()
                });
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_warl_call_dreadstalkers::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// Demonic Core 264173: the passive 267102 (learned with Demoniac 426115) gives its owner a stack when a Wild Imp fades or is
// imploded (effect 0: the chance in percent) and when a Dreadstalker fades (effect 1); Power Siphon 264130 gives one per Wild Imp it
// sacrifices. The DB2 grant is the 270171 missile from the departing guardian to its owner; the guardian is gone by the time a
// missile would land, so the owner casts the buff on itself, triggered. One line per roll on `spells.warlock` (debug), so grants
// can be counted against fades per source.
namespace spell_warl_demonic_core_impl
{
    enum class Source
    {
        ImpFade,
        ImpEnergyOut,
        DreadstalkerFade,
        PowerSiphon,
        Implosion
    };

    char const* SourceName(Source source)
    {
        switch (source)
        {
            case Source::ImpFade:           return "imp_fade";
            case Source::ImpEnergyOut:      return "imp_energy_out";
            case Source::DreadstalkerFade:  return "dreadstalker_fade";
            case Source::PowerSiphon:       return "power_siphon";
            case Source::Implosion:         return "implosion";
        }
        return "unknown";
    }

    // Power Siphon is not a roll: its chance is 100 and it does not need the passive
    void Grant(Unit* owner, Creature const* guardian, Source source)
    {
        int32 chance = 100;
        if (source != Source::PowerSiphon)
        {
            AuraEffect const* passive = owner->GetAuraEffect(SPELL_WARLOCK_DEMONIC_CORE_PASSIVE,
                source == Source::DreadstalkerFade ? EFFECT_1 : EFFECT_0);
            if (!passive)
                return; // a warlock without Demoniac gets no core
            chance = passive->GetAmount();
        }

        bool const granted = roll_chance(chance);
        if (granted)
            owner->CastSpell(owner, SPELL_WARLOCK_DEMONIC_CORE_BUFF, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_FULL_MASK
            });

        Aura const* buff = owner->GetAura(SPELL_WARLOCK_DEMONIC_CORE_BUFF);
        TC_LOG_DEBUG("spells.warlock", "Demonic Core 264173: owner '{}' ({}) source {} guardian {} chance {} granted {} stacks {}",
            owner->GetName(), owner->GetGUID().GetCounter(), SourceName(source), guardian->GetEntry(), chance, granted ? 1 : 0,
            buff ? buff->GetStackAmount() : 0);
    }

    // true on the summon's last update: TempSummon::Update runs Creature::Update (and so UpdateAI) before it counts the
    // summon timer down, and un-summons when the timer is at or below this tick's diff
    bool IsLastSummonTick(Creature const* me, uint32 diff)
    {
        TempSummon const* summon = me->ToTempSummon();
        if (!summon)
            return false;

        switch (summon->GetSummonType())
        {
            case TEMPSUMMON_TIMED_DESPAWN:
                break;
            case TEMPSUMMON_TIMED_DESPAWN_OUT_OF_COMBAT:
                if (me->IsInCombat())
                    return false;
                break;
            default:
                return false;
        }

        return summon->GetTimer() <= Milliseconds(diff);
    }
}

// Hellbent Commander 1250897: the owner's buff 1281559 carries effect 0 (summons) and effect 1 (pet) once per demon the owner
// controls: its pet and its demon guardians. Each demonology guardian recounts once a second and on its last update.
namespace spell_warl_hellbent_commander_impl
{
    void Refresh(Unit* owner, Unit const* leaving)
    {
        if (!owner || !owner->IsInWorld() || !owner->HasAura(SPELL_WARLOCK_HELLBENT_COMMANDER))
            return;

        int32 demons = 0;
        for (Unit const* controlled : owner->m_Controlled)
            if (controlled && controlled != leaving && controlled->IsAlive() && controlled->IsInWorld()
                && !controlled->IsDuringRemoveFromWorld() && controlled->GetCreatureType() == CREATURE_TYPE_DEMON)
                ++demons;

        if (!demons)
        {
            owner->RemoveAurasDueToSpell(SPELL_WARLOCK_HELLBENT_COMMANDER_BUFF);
            return;
        }

        Aura* buff = owner->GetAura(SPELL_WARLOCK_HELLBENT_COMMANDER_BUFF);
        if (!buff)
        {
            owner->CastSpell(owner, SPELL_WARLOCK_HELLBENT_COMMANDER_BUFF, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_FULL_MASK
            });
            buff = owner->GetAura(SPELL_WARLOCK_HELLBENT_COMMANDER_BUFF);
        }
        if (!buff)
            return;

        for (SpellEffIndex effIndex : { EFFECT_0, EFFECT_1 })
            if (AuraEffect* effect = buff->GetEffect(effIndex))
            {
                int32 const amount = effect->GetSpellEffectInfo().CalcValue(owner) * demons;
                if (effect->GetAmount() != amount)
                    effect->ChangeAmount(amount);
            }
    }
}

// Wild Imp 296553: the owner's count of its Wild Imps (effect 0), which Implosion and Power Siphon require (CasterAuraSpell)
namespace spell_warl_wild_imp_counter_impl
{
    void Refresh(Unit* owner, Unit const* leaving)
    {
        if (!owner || !owner->IsInWorld())
            return;

        int32 imps = 0;
        for (Unit const* controlled : owner->m_Controlled)
            if (controlled && controlled != leaving && controlled->IsAlive() && controlled->IsInWorld()
                && !controlled->IsDuringRemoveFromWorld()
                && (controlled->GetEntry() == NPC_WARLOCK_WILD_IMP || controlled->GetEntry() == NPC_WARLOCK_WILD_IMP_EMPOWERED))
                ++imps;

        if (!imps)
        {
            owner->RemoveAurasDueToSpell(SPELL_WARLOCK_WILD_IMP_COUNTER);
            return;
        }

        if (!owner->HasAura(SPELL_WARLOCK_WILD_IMP_COUNTER))
            owner->CastSpell(owner, SPELL_WARLOCK_WILD_IMP_COUNTER, CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK });
        if (AuraEffect* counter = owner->GetAuraEffect(SPELL_WARLOCK_WILD_IMP_COUNTER, EFFECT_0))
            if (counter->GetAmount() != imps)
                counter->ChangeAmount(imps);
    }
}

// Demonology guardians fight the enemy their owner fights: the owner's victim, then its selection,
// then the enemy in combat with the owner that it has the most threat on. They never pick a fight
// of their own (no line-of-sight aggro), and with nothing to fight they follow the owner.
struct npc_warl_demonology_guardian : public ScriptedAI
{
    npc_warl_demonology_guardian(Creature* creature, float chaseDistance) : ScriptedAI(creature), _chaseDistance(chaseDistance) { }

    void MoveInLineOfSight(Unit* /*who*/) override { }

    void IsSummonedBy(WorldObject* summoner) override
    {
        spell_warl_hellbent_commander_impl::Refresh(summoner->ToUnit(), nullptr);
        spell_warl_wild_imp_counter_impl::Refresh(summoner->ToUnit(), nullptr);
    }

    // the owner's Hellbent Commander count: once a second, and without this guardian on its last update
    void UpdateHellbentCommander(Unit* owner, uint32 diff)
    {
        bool const leaving = spell_warl_demonic_core_impl::IsLastSummonTick(me, diff);
        if (!leaving && _hellbentTimer > diff)
        {
            _hellbentTimer -= diff;
            return;
        }
        _hellbentTimer = 1000;
        spell_warl_hellbent_commander_impl::Refresh(owner, leaving ? me : nullptr);
        spell_warl_wild_imp_counter_impl::Refresh(owner, leaving ? me : nullptr);
    }

    bool CanAIAttack(Unit const* who) const override
    {
        Unit* owner = me->GetOwner();
        return owner && who->IsAlive() && me->IsValidAttackTarget(who)
            && !who->HasBreakableByDamageCrowdControlAura()
            && who->IsInCombatWith(owner) && ScriptedAI::CanAIAttack(who);
    }

    Unit* SelectOwnerTarget(Unit* owner) const
    {
        if (Unit* victim = owner->GetVictim())
            if (CanAIAttack(victim))
                return victim;

        if (Player* player = owner->ToPlayer())
            if (Unit* selected = player->GetSelectedUnit())
                if (CanAIAttack(selected))
                    return selected;

        Unit* selectedTarget = nullptr;
        float maxThreat = 0.0f;
        for (auto const& [guid, ref] : owner->GetCombatManager().GetPvECombatRefs())
        {
            Unit* target = ref->GetOther(owner);
            if (!CanAIAttack(target))
                continue;

            float threat = target->GetThreatManager().GetThreat(owner);
            if (!selectedTarget || threat > maxThreat)
            {
                selectedTarget = target;
                maxThreat = threat;
            }
        }
        return selectedTarget;
    }

    // returns the target to fight, or nullptr after sending the guardian back to its owner
    Unit* UpdateOwnerVictim(Unit* owner)
    {
        Unit* current = me->GetVictim();
        if (current && !CanAIAttack(current))
        {
            me->InterruptNonMeleeSpells(true);
            me->AttackStop();
            current = nullptr;
        }

        if (current && me->HasUnitState(UNIT_STATE_CASTING))
            return current;

        Unit* target = SelectOwnerTarget(owner);
        if (!target)
        {
            EnterEvadeMode(EvadeReason::NoHostiles);
            return nullptr;
        }

        if (target != current)
            StartAttack(target);
        return target;
    }

    virtual void StartAttack(Unit* target)
    {
        if (_chaseDistance > 0.0f)
            AttackStartCaster(target, _chaseDistance);
        else
            AttackStart(target);
    }

    void EnterEvadeMode(EvadeReason /*why*/) override
    {
        if (me->IsInEvadeMode() || !me->IsAlive())
            return;

        Unit* owner = me->GetCharmerOrOwner();

        me->CombatStop(true);
        if (owner && !me->HasUnitState(UNIT_STATE_FOLLOW))
        {
            me->GetMotionMaster()->Clear();
            me->GetMotionMaster()->MoveFollow(owner, PET_FOLLOW_DIST, me->GetFollowAngle());
        }
    }

private:
    float _chaseDistance;
    uint32 _hellbentTimer = 0;
};

// 55659 - Wild Imp
// 143622 - Wild Imp (summoned by To Hell and Back)
struct npc_warl_wild_imp : public npc_warl_demonology_guardian
{
    npc_warl_wild_imp(Creature* creature) : npc_warl_demonology_guardian(creature, 30.0f) { }

    void IsSummonedBy(WorldObject* summoner) override
    {
        npc_warl_demonology_guardian::IsSummonedBy(summoner);

        // Fel Firebolt scales with 120% of the warlock's spell power (SimulationCraft's wild imp owner coefficient)
        if (Unit* owner = summoner->ToUnit())
            if (me->HasUnitTypeMask(UNIT_MASK_GUARDIAN))
                static_cast<Guardian*>(me)->SetBonusDamage(int32(owner->SpellBaseDamageBonusDone(SPELL_SCHOOL_MASK_FIRE) * 1.2f));
    }

    // Power Siphon takes the imp: no fade roll after that
    void SetData(uint32 type, uint32 value) override
    {
        if (type == DATA_WARLOCK_DEMONIC_CORE_ROLLED)
            _coreRolled = value != 0;
    }

    uint32 GetData(uint32 type) const override
    {
        return type == DATA_WARLOCK_DEMONIC_CORE_ROLLED ? uint32(_coreRolled) : 0;
    }

    // each imp rolls its owner's Demonic Core once: at its summon timer's end or when its energy runs out, whichever is first
    void Depart(Unit* owner, spell_warl_demonic_core_impl::Source source)
    {
        if (_coreRolled)
            return;

        _coreRolled = true;
        spell_warl_demonic_core_impl::Grant(owner, me, source);
    }

    void UpdateAI(uint32 diff) override
    {
        Unit* owner = me->GetOwner();
        if (!owner)
        {
            me->DespawnOrUnsummon();
            return;
        }

        UpdateHellbentCommander(owner, diff);

        if (spell_warl_demonic_core_impl::IsLastSummonTick(me, diff))
            Depart(owner, spell_warl_demonic_core_impl::Source::ImpFade);

        if (!UpdateOwnerVictim(owner) || me->HasUnitState(UNIT_STATE_CASTING))
            return;

        // the imp departs once it has no energy left for another Fel Firebolt
        SpellInfo const* felFirebolt = sSpellMgr->AssertSpellInfo(SPELL_WARLOCK_FEL_FIREBOLT, me->GetMap()->GetDifficultyID());
        for (SpellPowerCost const& cost : felFirebolt->CalcPowerCost(me, felFirebolt->GetSchoolMask()))
        {
            if (me->GetPower(cost.Power) < cost.Amount)
            {
                TryIsolatedImplosion(owner);
                Depart(owner, spell_warl_demonic_core_impl::Source::ImpEnergyOut);
                spell_warl_hellbent_commander_impl::Refresh(owner, me);
                spell_warl_wild_imp_counter_impl::Refresh(owner, me);
                me->DespawnOrUnsummon();
                return;
            }
        }

        DoCastVictim(SPELL_WARLOCK_FEL_FIREBOLT);
    }

    // Warlock Demonology 12.1 Class Set 4pc 1296574: effect 2 is the chance that an imp out of energy implodes at its target
    // as Isolated Implosion 1306077, which its owner casts
    void TryIsolatedImplosion(Unit* owner) const
    {
        AuraEffect const* setBonus = owner->GetAuraEffect(SPELL_WARLOCK_DEMONOLOGY_12_1_CLASS_SET_4PC, EFFECT_2);
        Unit* victim = me->GetVictim();
        if (!setBonus || !victim || !victim->IsAlive() || !roll_chance(setBonus->GetAmount()))
            return;

        owner->CastSpell(victim, SPELL_WARLOCK_ISOLATED_IMPLOSION_DAMAGE, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK
        });
    }

private:
    bool _coreRolled = false;
};

// 98035 - Dreadstalker
// the Dreadstalker's attack power from its owner's spell power (SimulationCraft midnight dreadstalker_t owner_coeff.ap_from_sp)
constexpr float DreadstalkerAttackPowerFromSpellPower = 1.06769f;

// It bites with Dreadbite 271971 once it reaches its first target, and Carnivorous Stalkers 386194 on its owner gives each of its
// melee swings effect 0 percent chance of another Dreadbite. It swings at its owner's spell haste.
struct npc_warl_dreadstalker : public npc_warl_demonology_guardian
{
    npc_warl_dreadstalker(Creature* creature) : npc_warl_demonology_guardian(creature, 0.0f) { }

    void IsSummonedBy(WorldObject* summoner) override
    {
        npc_warl_demonology_guardian::IsSummonedBy(summoner);
        if (Unit* owner = summoner->ToUnit())
        {
            // its weapon is its attack power, 1.06769 x its owner's spell power, over the 2 s base swing (SimulationCraft midnight
            // warlock_pet_t: no weapon damage of its own, AP / 6 per second of swing)
            float const weapon = float(owner->SpellBaseDamageBonusDone(SPELL_SCHOOL_MASK_SHADOW)) * DreadstalkerAttackPowerFromSpellPower / 6.0f
                * float(me->GetBaseAttackTime(BASE_ATTACK)) / float(IN_MILLISECONDS);
            me->SetBaseWeaponDamage(BASE_ATTACK, MINDAMAGE, weapon);
            me->SetBaseWeaponDamage(BASE_ATTACK, MAXDAMAGE, weapon);
            me->UpdateDamagePhysical(BASE_ATTACK);

            me->SetBaseAttackTime(BASE_ATTACK, uint32(me->GetBaseAttackTime(BASE_ATTACK) * std::clamp(*owner->m_unitData->ModSpellHaste, 0.25f, 1.0f)));
            me->setAttackTimer(BASE_ATTACK, me->GetBaseAttackTime(BASE_ATTACK));
            TC_LOG_DEBUG("spells.warlock", "Dreadstalker of '{}': swing {} ms, Dreadlash {}, Carnivorous Stalkers {}, Reign of Tyranny {}",
                owner->GetName(), me->GetBaseAttackTime(BASE_ATTACK), owner->HasAura(SPELL_WARLOCK_DREADLASH),
                owner->HasAura(SPELL_WARLOCK_CARNIVOROUS_STALKERS), owner->HasAura(SPELL_WARLOCK_REIGN_OF_TYRANNY));
        }
    }

    void DamageDealt(Unit* /*victim*/, uint32& /*damage*/, DamageEffectType damageType) override
    {
        if (damageType != DIRECT_DAMAGE)
            return;

        Unit* owner = me->GetOwner();
        if (AuraEffect const* carnivorous = owner ? owner->GetAuraEffect(SPELL_WARLOCK_CARNIVOROUS_STALKERS, EFFECT_0) : nullptr)
            if (roll_chance(carnivorous->GetAmount()))
                ++_dreadbites;
    }

    void TryDreadbite()
    {
        Unit* victim = me->GetVictim();
        if (_dreadbites <= 0 || !victim || me->HasUnitState(UNIT_STATE_CASTING) || !me->IsWithinMeleeRange(victim))
            return;

        --_dreadbites;
        me->CastSpell(victim, SPELL_WARLOCK_DREADBITE, CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK });
    }

    void StartAttack(Unit* target) override
    {
        // the Dreadstalkers leap at their first target
        if (!_charged)
        {
            _charged = true;
            DoCast(target, SPELL_WARLOCK_DREADSTALKER_CHARGE, true);
        }
        AttackStart(target);
    }

    void UpdateAI(uint32 diff) override
    {
        Unit* owner = me->GetOwner();
        if (!owner)
        {
            me->DespawnOrUnsummon();
            return;
        }

        UpdateHellbentCommander(owner, diff);

        // a Dreadstalker that fades at its summon timer's end rolls its owner's Demonic Core, once
        if (!_coreRolled && spell_warl_demonic_core_impl::IsLastSummonTick(me, diff))
        {
            _coreRolled = true;
            spell_warl_demonic_core_impl::Grant(owner, me, spell_warl_demonic_core_impl::Source::DreadstalkerFade);
        }

        if (UpdateOwnerVictim(owner))
            TryDreadbite();
    }

private:
    bool _charged = false;
    bool _coreRolled = false;
    int32 _dreadbites = 1;
};

// 226268 - Gloomhound (Mark of Shatug)
// It spits Bile Spit 267997 once, uses Headbutt 267999 whenever it is ready, and each melee hit and Headbutt adds a Gloom Slash
// 455491. Its attack and spell power come from its owner's spell power (SimulationCraft midnight vilefiend_t owner_coeff).
struct npc_warl_gloomhound : public npc_warl_demonology_guardian
{
    static constexpr float AttackPowerFromSpellPower = 0.6075f;
    static constexpr float SpellPowerFromSpellPower = 2.619f;
    static constexpr uint32 HeadbuttCooldownMs = 5000;

    npc_warl_gloomhound(Creature* creature) : npc_warl_demonology_guardian(creature, 0.0f) { }

    void IsSummonedBy(WorldObject* summoner) override
    {
        npc_warl_demonology_guardian::IsSummonedBy(summoner);
        Unit* owner = summoner->ToUnit();
        if (!owner)
            return;

        float const spellPower = float(owner->SpellBaseDamageBonusDone(SPELL_SCHOOL_MASK_SHADOW));
        if (me->HasUnitTypeMask(UNIT_MASK_GUARDIAN))
            static_cast<Guardian*>(me)->SetBonusDamage(int32(spellPower * SpellPowerFromSpellPower));

        float const weapon = spellPower * AttackPowerFromSpellPower / 6.0f * float(me->GetBaseAttackTime(BASE_ATTACK)) / float(IN_MILLISECONDS);
        me->SetBaseWeaponDamage(BASE_ATTACK, MINDAMAGE, weapon);
        me->SetBaseWeaponDamage(BASE_ATTACK, MAXDAMAGE, weapon);
        me->UpdateDamagePhysical(BASE_ATTACK);

        _haste = std::clamp(*owner->m_unitData->ModSpellHaste, 0.25f, 1.0f);
        me->SetBaseAttackTime(BASE_ATTACK, uint32(me->GetBaseAttackTime(BASE_ATTACK) * _haste));
        me->setAttackTimer(BASE_ATTACK, me->GetBaseAttackTime(BASE_ATTACK));

        SpellInfo const* headbutt = sSpellMgr->AssertSpellInfo(SPELL_WARLOCK_HEADBUTT, me->GetMap()->GetDifficultyID());
        _headbuttDamage = int32(headbutt->GetEffect(EFFECT_0).BonusCoefficientFromAP * spellPower * AttackPowerFromSpellPower);
    }

    void DamageDealt(Unit* /*victim*/, uint32& /*damage*/, DamageEffectType damageType) override
    {
        if (damageType == DIRECT_DAMAGE)
            ++_gloomSlashes;
    }

    void UpdateAI(uint32 diff) override
    {
        Unit* owner = me->GetOwner();
        if (!owner)
        {
            me->DespawnOrUnsummon();
            return;
        }

        UpdateHellbentCommander(owner, diff);
        _headbuttTimer = _headbuttTimer > diff ? _headbuttTimer - diff : 0;

        Unit* target = UpdateOwnerVictim(owner);
        if (!target || me->HasUnitState(UNIT_STATE_CASTING) || !me->IsWithinMeleeRange(target))
            return;

        for (; _gloomSlashes > 0; --_gloomSlashes)
            me->CastSpell(target, SPELL_WARLOCK_GLOOM_SLASH, CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK });

        if (!_headbuttTimer)
        {
            _headbuttTimer = uint32(HeadbuttCooldownMs * _haste);
            ++_gloomSlashes;
            me->CastSpell(target, SPELL_WARLOCK_HEADBUTT, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_FULL_MASK,
                .SpellValueOverrides = { { SPELLVALUE_BASE_POINT0, _headbuttDamage } }
            });
        }
        else if (!_spat)
            _spat = me->CastSpell(target, SPELL_WARLOCK_BILE_SPIT, TRIGGERED_IGNORE_POWER_COST) == SPELL_CAST_OK;
    }

private:
    float _haste = 1.0f;
    int32 _headbuttDamage = 0;
    int32 _gloomSlashes = 0;
    uint32 _headbuttTimer = 0;
    bool _spat = false;
};

// 258584 - Imp Lord (Grimoire: Imp Lord 1276452)
// It casts Greater Felbolt 1277116 while it holds the energy its AI waits for: 200 energy at its arrival, 10 regained a second, 40
// spent a cast, and a short wait after each cast (SimulationCraft midnight grimoire_imp_lord_t). Grimoire of Service 216187 raises its
// damage, and its spell power is 2.75 times its owner's.
struct npc_warl_imp_lord : public npc_warl_demonology_guardian
{
    static constexpr float SpellPowerFromSpellPower = 2.75f;
    static constexpr float EnergyThreshold = 133.0f;
    static constexpr float EnergyCost = 40.0f;
    static constexpr float EnergyPerMs = 0.01f;
    static constexpr float EnergyMax = 200.0f;
    static constexpr uint32 CastWaitMs = 130;

    npc_warl_imp_lord(Creature* creature) : npc_warl_demonology_guardian(creature, 30.0f) { }

    void IsSummonedBy(WorldObject* summoner) override
    {
        npc_warl_demonology_guardian::IsSummonedBy(summoner);
        Unit* owner = summoner->ToUnit();
        if (!owner)
            return;

        if (me->HasUnitTypeMask(UNIT_MASK_GUARDIAN))
            static_cast<Guardian*>(me)->SetBonusDamage(int32(owner->SpellBaseDamageBonusDone(SPELL_SCHOOL_MASK_FIRE) * SpellPowerFromSpellPower));
        me->SetModCastingSpeed(*owner->m_unitData->ModCastingSpeed);
        me->CastSpell(me, SPELL_WARLOCK_GRIMOIRE_OF_SERVICE, CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK });
    }

    void UpdateAI(uint32 diff) override
    {
        Unit* owner = me->GetOwner();
        if (!owner)
        {
            me->DespawnOrUnsummon();
            return;
        }

        UpdateHellbentCommander(owner, diff);
        _energy = std::min(_energy + float(diff) * EnergyPerMs, EnergyMax);

        Unit* target = UpdateOwnerVictim(owner);
        if (!target)
            return;
        if (me->HasUnitState(UNIT_STATE_CASTING))
        {
            _waitMs = CastWaitMs;
            return;
        }
        if (_waitMs > diff)
        {
            _waitMs -= diff;
            return;
        }
        _waitMs = 0;
        if (_energy < EnergyThreshold)
            return;

        SpellCastResult const result = me->CastSpell(target, SPELL_WARLOCK_GREATER_FELBOLT, TRIGGERED_IGNORE_POWER_COST);
        if (result == SPELL_CAST_OK)
            _energy -= EnergyCost;
        if (result != _lastResult)
            TC_LOG_DEBUG("spells.warlock", "Imp Lord of '{}' casts Greater Felbolt at {}: result {}", owner->GetName(), target->GetEntry(), uint32(result));
        _lastResult = result;
    }

private:
    float _energy = EnergyMax;
    uint32 _waitMs = 0;
    SpellCastResult _lastResult = SPELL_CAST_OK;
};

// 250289 - Demonic Tyrant (Antoran Armaments)
// Antoran Armaments 1251000 makes its auto attack Burning Cleave 1264093; Demonic Power 1276788 raises its damage by effect 0
// for each Wild Imp and Dreadstalker its owner has out while it is: an imp or Dreadstalker that arrives adds a share, one that
// leaves takes it away, except an imp that Implosion took (the combat logs show no loss at an Implosion). Its
// spell power is its owner's (SimulationCraft's Demonic Tyrant owner coefficient); Burning Cleave deals its spell power coefficient alone.
struct npc_warl_demonic_tyrant : public npc_warl_demonology_guardian
{
    npc_warl_demonic_tyrant(Creature* creature) : npc_warl_demonology_guardian(creature, 0.0f) { }

    void IsSummonedBy(WorldObject* summoner) override
    {
        npc_warl_demonology_guardian::IsSummonedBy(summoner);

        Unit* owner = summoner->ToUnit();
        if (!owner)
            return;

        if (me->HasUnitTypeMask(UNIT_MASK_GUARDIAN))
            static_cast<Guardian*>(me)->SetBonusDamage(owner->SpellBaseDamageBonusDone(SpellSchoolMask(SPELL_SCHOOL_MASK_SHADOW | SPELL_SCHOOL_MASK_FIRE)));

        me->CastSpell(me, SPELL_WARLOCK_ANTORAN_ARMAMENTS_TYRANT, CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK });

        // a warlock's demon attacks as fast as its owner's haste allows
        me->SetBaseAttackTime(BASE_ATTACK, uint32(me->GetBaseAttackTime(BASE_ATTACK) * std::clamp(*owner->m_unitData->ModSpellHaste, 0.25f, 1.0f)));
        me->setAttackTimer(BASE_ATTACK, 0);

        // a Vilefiend and a Felguard count when they are out at the Tyrant's arrival, for as long as it stays
        for (Unit const* controlled : owner->m_Controlled)
            if (controlled && controlled->IsAlive() && (controlled->GetEntry() == NPC_WARLOCK_GLOOMHOUND
                || controlled->GetEntry() == NPC_WARLOCK_VILEFIEND || controlled->GetEntry() == NPC_WARLOCK_FELGUARD))
                ++_count;
        UpdateDemonicPower(owner);
    }

    // an imp that Implosion takes keeps its share
    void SetGUID(ObjectGuid const& guid, int32 id) override
    {
        if (id == DATA_WARLOCK_IMPLODED_IMP)
            _imploded.insert(guid);
    }

    void UpdateAI(uint32 diff) override
    {
        Unit* owner = me->GetOwner();
        if (!owner)
        {
            me->DespawnOrUnsummon();
            return;
        }

        UpdateHellbentCommander(owner, diff);
        if (_demonicPowerTimer <= diff)
            UpdateDemonicPower(owner);
        else
            _demonicPowerTimer -= diff;
        UpdateOwnerVictim(owner);
    }

private:
    static bool Empowers(Unit const* demon)
    {
        return demon->GetEntry() == NPC_WARLOCK_WILD_IMP || demon->GetEntry() == NPC_WARLOCK_WILD_IMP_EMPOWERED
            || demon->GetEntry() == NPC_WARLOCK_DREADSTALKER;
    }

    // Demonic Power's amount: effect 0 for each demon counted, the owner's demons read again every 250 ms
    void UpdateDemonicPower(Unit* owner)
    {
        _demonicPowerTimer = 250;

        GuidSet present;
        for (Unit const* controlled : owner->m_Controlled)
            if (controlled && controlled->IsAlive() && controlled->IsInWorld() && !controlled->IsDuringRemoveFromWorld() && Empowers(controlled))
                present.insert(controlled->GetGUID());

        for (ObjectGuid const& guid : present)
            if (_empowering.insert(guid).second)
                ++_count;
        std::erase_if(_empowering, [&](ObjectGuid const& guid)
        {
            if (present.contains(guid))
                return false;
            if (!_imploded.contains(guid))
                --_count;
            return true;
        });

        SpellInfo const* demonicPower = sSpellMgr->AssertSpellInfo(SPELL_WARLOCK_DEMONIC_POWER_TYRANT, me->GetMap()->GetDifficultyID());
        int32 const amount = demonicPower->GetEffect(EFFECT_0).CalcValue(me) * _count;
        if (AuraEffect* effect = me->GetAuraEffect(SPELL_WARLOCK_DEMONIC_POWER_TYRANT, EFFECT_0))
        {
            if (effect->GetAmount() != amount)
                effect->ChangeAmount(amount);
            return;
        }

        CastSpellExtraArgs args(TRIGGERED_FULL_MASK);
        args.AddSpellMod(SPELLVALUE_BASE_POINT0, amount);
        me->CastSpell(me, SPELL_WARLOCK_DEMONIC_POWER_TYRANT, args);
    }

    uint32 _demonicPowerTimer = 0;
    int32 _count = 0;
    GuidSet _empowering;
    GuidSet _imploded;
};

// 228575 - Overlord (Diabolist): charges its owner's target once; the Charge 432113 triggers Wicked Cleave 432120 on arrival
// 228576 - Mother of Chaos (Diabolist): unleashes Chaos Salvo 432569 at its owner's target once, with its owner's spell power
// 228574 - Pit Lord (Diabolist): channels Felseeker 438973 at its owner's target once, its beats hasted as its owner's casts
struct npc_warl_diabolist_demon : public npc_warl_demonology_guardian
{
    npc_warl_diabolist_demon(Creature* creature, uint32 attack) : npc_warl_demonology_guardian(creature, 0.0f), _attack(attack) { }

    void IsSummonedBy(WorldObject* summoner) override
    {
        npc_warl_demonology_guardian::IsSummonedBy(summoner);
        if (Unit* owner = summoner->ToUnit())
        {
            if (me->HasUnitTypeMask(UNIT_MASK_GUARDIAN))
                static_cast<Guardian*>(me)->SetBonusDamage(owner->SpellBaseDamageBonusDone(SpellSchoolMask(SPELL_SCHOOL_MASK_SHADOW | SPELL_SCHOOL_MASK_FIRE)));
            me->SetModCastingSpeed(*owner->m_unitData->ModCastingSpeed);
            me->SetModSpellHaste(*owner->m_unitData->ModSpellHaste);
        }
    }

    void UpdateAI(uint32 diff) override
    {
        Unit* owner = me->GetOwner();
        if (!owner)
        {
            me->DespawnOrUnsummon();
            return;
        }

        UpdateHellbentCommander(owner, diff);
        if (_attacked || me->HasUnitState(UNIT_STATE_CASTING))
            return;

        Unit* target = SelectOwnerTarget(owner);
        if (!target)
            return;

        SpellCastResult const result = me->CastSpell(target, _attack, TRIGGERED_IGNORE_POWER_COST);
        _attacked = result == SPELL_CAST_OK;
        TC_LOG_DEBUG("spells.warlock", "Diabolist demon {} of '{}' casts {} at {}: result {}", me->GetEntry(), owner->GetName(),
            _attack, target->GetEntry(), uint32(result));
    }

private:
    uint32 _attack;
    bool _attacked = false;
};

struct npc_warl_overlord : public npc_warl_diabolist_demon
{
    npc_warl_overlord(Creature* creature) : npc_warl_diabolist_demon(creature, SPELL_WARLOCK_OVERLORD_CHARGE) { }
};

struct npc_warl_mother_of_chaos : public npc_warl_diabolist_demon
{
    npc_warl_mother_of_chaos(Creature* creature) : npc_warl_diabolist_demon(creature, SPELL_WARLOCK_CHAOS_SALVO) { }
};

struct npc_warl_pit_lord : public npc_warl_diabolist_demon
{
    npc_warl_pit_lord(Creature* creature) : npc_warl_diabolist_demon(creature, SPELL_WARLOCK_FELSEEKER) { }
};

// The demons Dominion of Argus summons cast one spell at their owner's target over and over, with their owner's spell power
// (SimulationCraft midnight dominion_of_argus_pet_t: sp_from_sp 1.0)
// 255147 - Antoran Jailer: Soul Barrage 1292384
// 258242 - Antoran Inquisitor: Mind Sear 1280457
// 260076 - Lady Sacrolash: Shadow Nova 1282507
// 260077 - Grand Warlock Alythess: Blaze 1282533
struct npc_warl_dominion_of_argus_demon : public npc_warl_demonology_guardian
{
    npc_warl_dominion_of_argus_demon(Creature* creature, uint32 attack, uint32 waitMs = 0) : npc_warl_demonology_guardian(creature, 30.0f),
        _attack(attack), _castWaitMs(waitMs), _waitMs(waitMs) { }

    void IsSummonedBy(WorldObject* summoner) override
    {
        npc_warl_demonology_guardian::IsSummonedBy(summoner);
        if (Unit* owner = summoner->ToUnit())
            if (me->HasUnitTypeMask(UNIT_MASK_GUARDIAN))
                static_cast<Guardian*>(me)->SetBonusDamage(owner->SpellBaseDamageBonusDone(SPELL_SCHOOL_MASK_SPELL));
    }

    void UpdateAI(uint32 diff) override
    {
        Unit* owner = me->GetOwner();
        if (!owner)
        {
            me->DespawnOrUnsummon();
            return;
        }

        UpdateHellbentCommander(owner, diff);
        Unit* target = UpdateOwnerVictim(owner);
        if (!target)
            return;
        if (me->HasUnitState(UNIT_STATE_CASTING))
        {
            _waitMs = _castWaitMs;
            return;
        }
        if (_waitMs > diff)
        {
            _waitMs -= diff;
            return;
        }
        _waitMs = 0;

        SpellCastResult const result = me->CastSpell(target, _attack, false);
        if (result != _lastResult)
            TC_LOG_DEBUG("spells.warlock", "Dominion of Argus demon {} of '{}' casts {} at {}: result {}", me->GetEntry(), owner->GetName(),
                _attack, target->GetEntry(), uint32(result));
        _lastResult = result;
    }

private:
    uint32 _attack;
    uint32 _castWaitMs;                                     // before each cast, the first one too
    uint32 _waitMs;
    SpellCastResult _lastResult = SPELL_CAST_OK;
};

struct npc_warl_antoran_jailer : public npc_warl_dominion_of_argus_demon
{
    npc_warl_antoran_jailer(Creature* creature) : npc_warl_dominion_of_argus_demon(creature, SPELL_WARLOCK_SOUL_BARRAGE, 300) { }
};

struct npc_warl_antoran_inquisitor : public npc_warl_dominion_of_argus_demon
{
    npc_warl_antoran_inquisitor(Creature* creature) : npc_warl_dominion_of_argus_demon(creature, SPELL_WARLOCK_MIND_SEAR, 1000) { }
};

struct npc_warl_lady_sacrolash : public npc_warl_dominion_of_argus_demon
{
    npc_warl_lady_sacrolash(Creature* creature) : npc_warl_dominion_of_argus_demon(creature, SPELL_WARLOCK_SHADOW_NOVA) { }
};

struct npc_warl_grand_warlock_alythess : public npc_warl_dominion_of_argus_demon
{
    npc_warl_grand_warlock_alythess(Creature* creature) : npc_warl_dominion_of_argus_demon(creature, SPELL_WARLOCK_BLAZE) { }
};

// 1269800 - Eye Explosion: its damage once per Diabolic Oculus sent (the cast's custom argument)
class spell_warl_eye_explosion : public SpellScript
{
    void CalculateDamage(SpellEffectInfo const& /*spellEffectInfo*/, Unit const* /*victim*/, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
    {
        if (int32 const* eyes = std::any_cast<int32>(&GetSpell()->m_customArg))
            pctMod *= float(std::max(*eyes, 1));
    }

    void Register() override
    {
        CalcDamage += SpellCalcDamageFn(spell_warl_eye_explosion::CalculateDamage);
    }
};

// 1269643 - Demonic Oculi
// Looks That Kill 1268713: the Oculi gaze at the warlock's target once a second, one Diabolic Gaze spell per number of Oculi
class spell_warl_demonic_oculi : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARLOCK_LOOKS_THAT_KILL, SPELL_WARLOCK_DIABOLIC_GAZE_1, SPELL_WARLOCK_DIABOLIC_GAZE_2, SPELL_WARLOCK_DIABOLIC_GAZE_3 });
    }

    void HandlePeriodic(AuraEffect const* aurEff)
    {
        PreventDefaultAction();

        Unit* warlock = GetTarget();
        if (!warlock->HasAura(SPELL_WARLOCK_LOOKS_THAT_KILL))
            return;

        Unit* target = warlock->GetVictim();
        if (!target)
            if (Player* player = warlock->ToPlayer())
                target = player->GetSelectedUnit();
        if (!target || !target->IsAlive() || !warlock->IsValidAttackTarget(target) || !target->IsInCombatWith(warlock))
            return;

        uint32 const gaze = GetStackAmount() >= 3 ? SPELL_WARLOCK_DIABOLIC_GAZE_3
            : GetStackAmount() == 2 ? SPELL_WARLOCK_DIABOLIC_GAZE_2 : SPELL_WARLOCK_DIABOLIC_GAZE_1;
        warlock->CastSpell(target, gaze, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringAura = aurEff
        });
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_warl_demonic_oculi::HandlePeriodic, EFFECT_1, SPELL_AURA_PERIODIC_TRIGGER_SPELL);
    }
};

// 1276960 - Blighted Maw: the share of the Dreadbite hit it was cast with, never a critical strike
class spell_warl_blighted_maw : public SpellScript
{
    void SetShare(SpellEffIndex /*effIndex*/)
    {
        if (int32 const* damage = std::any_cast<int32>(&GetSpell()->m_customArg))
            SetHitDamage(*damage);
    }

    void CalcCritChance(Unit const* /*victim*/, float& chance) const
    {
        chance = 0.0f;
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_warl_blighted_maw::SetShare, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
        OnCalcCritChance += SpellOnCalcCritChanceFn(spell_warl_blighted_maw::CalcCritChance);
    }
};

// 1292384 - Soul Barrage (the Antoran Jailer's volley): each enemy the dummy effect strikes takes a bolt 1292391
class spell_warl_soul_barrage : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARLOCK_SOUL_BARRAGE_DAMAGE });
    }

    void HandleHit(SpellEffIndex /*effIndex*/) const
    {
        GetCaster()->CastSpell(GetHitUnit(), SPELL_WARLOCK_SOUL_BARRAGE_DAMAGE, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringSpell = GetSpell()
        });
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_warl_soul_barrage::HandleHit, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 271971 - Dreadbite
// The attack power coefficient reads the Dreadstalker's attack power; its weapon adds nothing. It strikes every enemy within the radius only with Dreadlash 264078 on the owner, which
// also adds effect 0 percent damage; else it strikes its target alone.
class spell_warl_dreadbite : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets) const
    {
        Unit* owner = GetCaster()->GetOwner();
        if (owner && owner->HasAura(SPELL_WARLOCK_DREADLASH))
            return;

        Unit* victim = GetExplTargetUnit() ? GetExplTargetUnit() : GetCaster()->GetVictim();
        targets.remove_if([victim](WorldObject const* target) { return target != victim; });
    }

    void CalculateDamage(SpellEffectInfo const& spellEffectInfo, Unit const* /*victim*/, int32& /*damage*/, int32& flatMod, float& pctMod) const
    {
        Unit* owner = GetCaster()->GetOwner();
        if (!owner)
            return;

        float const spellPower = float(owner->SpellBaseDamageBonusDone(GetSpellInfo()->GetSchoolMask()));
        flatMod = int32(spellEffectInfo.BonusCoefficientFromAP * spellPower * DreadstalkerAttackPowerFromSpellPower);
        if (AuraEffect const* dreadlash = owner->GetAuraEffect(SPELL_WARLOCK_DREADLASH, EFFECT_0))
            AddPct(pctMod, dreadlash->GetAmount());
    }

    // Blighted Maw 1276956: the owner strikes each enemy bitten for effect 0 percent of the bite
    void TriggerBlightedMaw() const
    {
        Unit* owner = GetCaster()->GetOwner();
        Unit* victim = GetHitUnit();
        AuraEffect const* blightedMaw = owner ? owner->GetAuraEffect(SPELL_WARLOCK_BLIGHTED_MAW, EFFECT_0) : nullptr;
        if (!blightedMaw || !victim || !victim->IsAlive())
            return;

        int32 const damage = CalculatePct(GetHitDamage(), blightedMaw->GetAmountAsInt());
        if (damage > 0)
            owner->CastSpell(victim, SPELL_WARLOCK_BLIGHTED_MAW_DAMAGE, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_FULL_MASK,
                .CustomArg = damage
            });
    }

    void Register() override
    {
        AfterHit += SpellHitFn(spell_warl_dreadbite::TriggerBlightedMaw);
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_warl_dreadbite::FilterTargets, EFFECT_0, TARGET_UNIT_DEST_AREA_ENEMY);
        CalcDamage += SpellCalcDamageFn(spell_warl_dreadbite::CalculateDamage);
    }
};

// 265187 - Summon Demonic Tyrant
// effect 0 summons the Demonic Tyrant 135002, effect 3 the armored one 250289: Antoran Armaments 1250921 picks effect 3, else effect 0
class spell_warl_summon_demonic_tyrant : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_3 } });
    }

    // Spell::EffectSummonType summons in the launch phase
    void HandleSummon(SpellEffIndex effIndex)
    {
        bool const armored = GetCaster()->HasAura(SPELL_WARLOCK_ANTORAN_ARMAMENTS);
        if ((effIndex == EFFECT_3) != armored)
            PreventHitDefaultEffect(effIndex);
    }

    // Abyssal Dominion 429581: the owner's demons deal more damage while the Demonic Tyrant is out (456323, as long as the Tyrant)
    void HandleAfterCast() const
    {
        Unit* caster = GetCaster();
        // Reign of Tyranny 1276748: the Dreadstalkers out when the Tyrant arrives stay 15 s longer (the description's figure; no
        // effect carries it)
        if (caster->HasAura(SPELL_WARLOCK_REIGN_OF_TYRANNY))
            for (Unit* controlled : caster->m_Controlled)
                if (controlled && controlled->GetEntry() == NPC_WARLOCK_DREADSTALKER && controlled->IsAlive())
                    if (TempSummon* dreadstalker = controlled->ToTempSummon())
                        dreadstalker->ModifyTimer(15s);

        // Dominion of Argus 1276163 opens the portal (1276166, one stack) for its duration
        if (caster->HasAura(SPELL_WARLOCK_DOMINION_OF_ARGUS))
            caster->CastSpell(caster, SPELL_WARLOCK_DOMINION_OF_ARGUS_BUFF, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_FULL_MASK,
                .TriggeringSpell = GetSpell()
            });

        // Tyrant's Oblation 1276746 (the haste) and Abyssal Dominion last while the Tyrant does.
        GiveWhileTyrantStays(caster, SPELL_WARLOCK_TYRANTS_OBLATION, SPELL_WARLOCK_TYRANTS_OBLATION_BUFF);
        GiveWhileTyrantStays(caster, SPELL_WARLOCK_ABYSSAL_DOMINION, SPELL_WARLOCK_ABYSSAL_DOMINION_BUFF);
    }

    void GiveWhileTyrantStays(Unit* caster, uint32 talent, uint32 buff) const
    {
        if (!caster->HasAura(talent))
            return;

        caster->CastSpell(caster, buff, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringSpell = GetSpell()
        });
        Aura const* const tyrant = caster->GetAura(SPELL_WARLOCK_SUMMON_DEMONIC_TYRANT);
        Aura* const given = caster->GetAura(buff);
        if (tyrant && given && tyrant->GetDuration() > 0)
        {
            given->SetMaxDuration(tyrant->GetDuration());
            given->SetDuration(tyrant->GetDuration());
        }
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_warl_summon_demonic_tyrant::HandleAfterCast);
        OnEffectLaunch += SpellEffectFn(spell_warl_summon_demonic_tyrant::HandleSummon, EFFECT_0, SPELL_EFFECT_SUMMON);
        OnEffectLaunch += SpellEffectFn(spell_warl_summon_demonic_tyrant::HandleSummon, EFFECT_3, SPELL_EFFECT_SUMMON);
    }
};


// 104318 - Fel Firebolt
// Infernal Rapidity 1263941 on the owner: effect 0 is the chance that a Wild Imp's Fel Firebolt casts another at once, which
// deals effect 1 percent of the damage and costs no energy. Unstable Soul 1281512 on the imp: each Fel Firebolt jumps to
// effect 1 more targets, the enemies its owner fights near the first one in turn, the first one again when they run out; with no other
// enemy near, it does not jump.
namespace spell_warl_fel_firebolt_impl
{
    struct Extra
    {
        bool Rapidity = false;
        bool Jump = false;
    };
}

class spell_warl_fel_firebolt : public SpellScript
{
    spell_warl_fel_firebolt_impl::Extra GetExtra() const
    {
        if (spell_warl_fel_firebolt_impl::Extra const* extra = std::any_cast<spell_warl_fel_firebolt_impl::Extra>(&GetSpell()->m_customArg))
            return *extra;
        return {};
    }

    void CastExtra(Unit* caster, Unit* target, spell_warl_fel_firebolt_impl::Extra extra) const
    {
        caster->CastSpell(target, SPELL_WARLOCK_FEL_FIREBOLT, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringSpell = GetSpell(),
            .CustomArg = extra
        });
    }

    void Jump(Unit* caster, Unit* owner, Unit* target, bool rapidity) const
    {
        AuraEffect const* unstableSoul = caster->GetAuraEffect(SPELL_WARLOCK_UNSTABLE_SOUL, EFFECT_1);
        if (!unstableSoul || unstableSoul->GetAmount() <= 0)
            return;

        std::vector<Unit*> others;
        for (auto const& [guid, ref] : owner->GetCombatManager().GetPvECombatRefs())
        {
            Unit* other = ref->GetOther(owner);
            if (other != target && other->IsAlive() && other->IsWithinDist(target, 30.0f) && caster->IsValidAttackTarget(other)
                && !other->HasBreakableByDamageCrowdControlAura())
                others.push_back(other);
        }
        if (others.empty())
            return;
        others.push_back(target);

        for (int32 i = 0; i < unstableSoul->GetAmount(); ++i)
            CastExtra(caster, others[size_t(i) % others.size()], { .Rapidity = rapidity, .Jump = true });
    }

    void HandleAfterCast()
    {
        spell_warl_fel_firebolt_impl::Extra const extra = GetExtra();
        if (extra.Jump)
            return;

        Unit* caster = GetCaster();
        Unit* owner = caster->GetOwner();
        Unit* target = GetExplTargetUnit();
        if (!owner || !target)
            return;

        Jump(caster, owner, target, extra.Rapidity);

        if (extra.Rapidity)
            return;

        AuraEffect const* rapidity = owner->GetAuraEffect(SPELL_WARLOCK_INFERNAL_RAPIDITY, EFFECT_0);
        if (!rapidity || !roll_chance(rapidity->GetAmount()))
            return;

        CastExtra(caster, target, { .Rapidity = true, .Jump = false });
    }

    void HandleDamage(SpellEffIndex /*effIndex*/)
    {
        if (!GetExtra().Rapidity)
            return;

        Unit* owner = GetCaster()->GetOwner();
        if (AuraEffect const* rapidity = owner ? owner->GetAuraEffect(SPELL_WARLOCK_INFERNAL_RAPIDITY, EFFECT_1) : nullptr)
            SetHitDamage(CalculatePct(GetHitDamage(), rapidity->GetAmount()));
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_warl_fel_firebolt::HandleAfterCast);
        OnEffectHitTarget += SpellEffectFn(spell_warl_fel_firebolt::HandleDamage, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// The Wild Imps a warlock can sacrifice (Power Siphon, Implosion): alive, of either imp entry, not already departing
namespace spell_warl_wild_imps_impl
{
    std::vector<TempSummon*> Sacrificable(Unit* owner)
    {
        std::list<TempSummon*> imps;
        owner->GetAllMinionsByEntry(imps, NPC_WARLOCK_WILD_IMP);
        owner->GetAllMinionsByEntry(imps, NPC_WARLOCK_WILD_IMP_EMPOWERED);

        std::vector<TempSummon*> alive;
        for (TempSummon* imp : imps)
            if (imp->IsAlive() && imp->IsInWorld() && !imp->IsDuringRemoveFromWorld()
                && !(imp->IsAIEnabled() && imp->AI()->GetData(DATA_WARLOCK_DEMONIC_CORE_ROLLED)))
                alive.push_back(imp);
        return alive;
    }

    // To Hell and Back 1281511: effect 0 Wild Imps 143622 for every effect 1 imps sacrificed, each with Imp Gang Boss 1250772
    // and Unstable Soul 1281512
    void ToHellAndBack(Unit* owner, uint32 sacrificed, Spell const* triggeringSpell)
    {
        Aura const* talent = owner->GetAura(SPELL_WARLOCK_TO_HELL_AND_BACK);
        if (!talent)
            return;

        AuraEffect const* perGroup = talent->GetEffect(EFFECT_0);
        AuraEffect const* groupSize = talent->GetEffect(EFFECT_1);
        if (!perGroup || !groupSize || groupSize->GetAmount() <= 0)
            return;

        int32 const count = int32(sacrificed) / groupSize->GetAmount() * perGroup->GetAmount();
        if (count <= 0)
            return;

        std::list<TempSummon*> before;
        owner->GetAllMinionsByEntry(before, NPC_WARLOCK_WILD_IMP_EMPOWERED);
        for (int32 i = 0; i < count; ++i)
            owner->CastSpell(owner, SPELL_WARLOCK_WILD_IMP_SUMMON_EMPOWERED, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_FULL_MASK,
                .TriggeringSpell = triggeringSpell
            });

        std::list<TempSummon*> after;
        owner->GetAllMinionsByEntry(after, NPC_WARLOCK_WILD_IMP_EMPOWERED);
        for (TempSummon* imp : after)
        {
            if (std::ranges::find(before, imp) != before.end() || !imp->IsAlive())
                continue;
            for (uint32 buff : { uint32(SPELL_WARLOCK_IMP_GANG_BOSS_BUFF), uint32(SPELL_WARLOCK_UNSTABLE_SOUL) })
                owner->CastSpell(imp, buff, CastSpellExtraArgsInit{
                    .TriggerFlags = TRIGGERED_FULL_MASK,
                    .TriggeringSpell = triggeringSpell
                });
        }
    }
}

// 264130 - Power Siphon
// sacrifices up to EffectBasePoints of the caster's Wild Imps, one Demonic Core for each
class spell_warl_power_siphon : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_0 } })
            && ValidateSpellInfo({ SPELL_WARLOCK_DEMONIC_CORE_BUFF });
    }

    std::vector<TempSummon*> SelectImps(Unit* caster, int32 count) const
    {
        std::vector<TempSummon*> alive = spell_warl_wild_imps_impl::Sacrificable(caster);

        // the imps closest to fading go first
        std::ranges::sort(alive, {}, &TempSummon::GetTimer);
        if (alive.size() > size_t(std::max(count, 0)))
            alive.resize(size_t(std::max(count, 0)));
        return alive;
    }

    SpellCastResult CheckCast()
    {
        if (SelectImps(GetCaster(), 1).empty())
            return SPELL_FAILED_NO_VALID_TARGETS;
        return SPELL_CAST_OK;
    }

    void HandleCast() const
    {
        Unit* caster = GetCaster();
        uint32 sacrificed = 0;
        for (TempSummon* imp : SelectImps(caster, GetEffectInfo(EFFECT_0).CalcValue(caster)))
        {
            if (imp->IsAIEnabled())
                imp->AI()->SetData(DATA_WARLOCK_DEMONIC_CORE_ROLLED, 1);
            spell_warl_demonic_core_impl::Grant(caster, imp, spell_warl_demonic_core_impl::Source::PowerSiphon);
            imp->UnSummon();
            ++sacrificed;
        }

        spell_warl_wild_imps_impl::ToHellAndBack(caster, sacrificed, GetSpell());
        spell_warl_wild_imp_counter_impl::Refresh(caster, nullptr);
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_warl_power_siphon::CheckCast);
        OnCast += SpellCastFn(spell_warl_power_siphon::HandleCast);
    }
};

// 196277 - Implosion
// effect 0 picks up to its value of the caster's demons; the Wild Imps among them, those with the least energy first, explode at the
// target as Implosion 196278, which the caster deals, at the imp's energy percent to the target and in full around it.
// Then To Hell and Back summons its imps for the demons picked.
namespace spell_warl_implosion_impl
{
    struct Explosion
    {
        ObjectGuid Target;
        int32 EnergyPct = 100;
    };

    bool IsOtherCandidate(Unit const* demon)
    {
        switch (demon->GetEntry())
        {
            case NPC_WARLOCK_WILD_IMP:
            case NPC_WARLOCK_WILD_IMP_EMPOWERED:
            case NPC_WARLOCK_OVERLORD:
            case NPC_WARLOCK_MOTHER_OF_CHAOS:
            case NPC_WARLOCK_PIT_LORD:
            case NPC_WARLOCK_ANTORAN_JAILER:
            case NPC_WARLOCK_ANTORAN_INQUISITOR:
            case NPC_WARLOCK_LADY_SACROLASH:
            case NPC_WARLOCK_GRAND_WARLOCK_ALYTHESS:
                return false;
            default:
                return true;
        }
    }
}

class spell_warl_implosion : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_0 } }) && ValidateSpellInfo({ SPELL_WARLOCK_IMPLOSION_DAMAGE });
    }

    SpellCastResult CheckCast()
    {
        if (spell_warl_wild_imps_impl::Sacrificable(GetCaster()).empty())
            return SPELL_FAILED_NO_VALID_TARGETS;
        return SPELL_CAST_OK;
    }

    void HandleDummy(SpellEffIndex /*effIndex*/) const
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        if (!target)
            return;

        std::vector<TempSummon*> imps = spell_warl_wild_imps_impl::Sacrificable(caster);
        std::ranges::sort(imps, [](TempSummon const* a, TempSummon const* b)
        {
            if (a->GetPower(POWER_ENERGY) != b->GetPower(POWER_ENERGY))
                return a->GetPower(POWER_ENERGY) < b->GetPower(POWER_ENERGY);
            return a->GetGUID().GetCounter() < b->GetGUID().GetCounter();
        });
        // the spell picks among all of the warlock's demons except the Diabolist and Dominion of Argus ones, and only the imps it picked explode
        uint32 const maxSelected = uint32(std::max(GetEffectValueAsInt(), 0));
        uint32 others = 0;
        for (Unit const* controlled : caster->m_Controlled)
            if (controlled && controlled->IsAlive() && controlled->IsInWorld() && spell_warl_implosion_impl::IsOtherCandidate(controlled))
                ++others;
        uint32 const selected = std::min(maxSelected, uint32(imps.size()) + others);
        imps.resize(SpellDamageRules::ImpsPicked(uint32(imps.size()), others, maxSelected, [](uint32 n) { return urand(0, n - 1); }));

        std::vector<Creature*> tyrants;
        for (Unit* controlled : caster->m_Controlled)
            if (controlled && controlled->GetEntry() == NPC_WARLOCK_DEMONIC_TYRANT_ARMORED && controlled->IsCreature() && controlled->ToCreature()->IsAIEnabled())
                tyrants.push_back(controlled->ToCreature());

        for (TempSummon* imp : imps)
        {
            int32 const maxEnergy = std::max<int32>(imp->GetMaxPower(POWER_ENERGY), 1);
            spell_warl_implosion_impl::Explosion const explosion{ target->GetGUID(), imp->GetPower(POWER_ENERGY) * 100 / maxEnergy };
            SpellCastResult const result = caster->CastSpell(target->GetPosition(), SPELL_WARLOCK_IMPLOSION_DAMAGE, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_FULL_MASK,
                .TriggeringSpell = GetSpell(),
                .CustomArg = explosion
            });
            TC_LOG_DEBUG("spells.warlock", "Implosion 196277: '{}' explodes an imp at '{}' energy {}%: 196278 result {}",
                caster->GetName(), target->GetName(), explosion.EnergyPct, uint32(result));

            if (imp->IsAIEnabled())
                imp->AI()->SetData(DATA_WARLOCK_DEMONIC_CORE_ROLLED, 1);
            spell_warl_demonic_core_impl::Grant(caster, imp, spell_warl_demonic_core_impl::Source::Implosion);
            for (Creature* tyrant : tyrants)
                tyrant->AI()->SetGUID(imp->GetGUID(), DATA_WARLOCK_IMPLODED_IMP);
            imp->UnSummon();
        }

        spell_warl_wild_imps_impl::ToHellAndBack(caster, selected, GetSpell());
        spell_warl_wild_imp_counter_impl::Refresh(caster, nullptr);
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_warl_implosion::CheckCast);
        OnEffectHitTarget += SpellEffectFn(spell_warl_implosion::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 196278 - Implosion (damage)
class spell_warl_implosion_damage : public SpellScript
{
    void HandleDamage(SpellEffIndex /*effIndex*/)
    {
        spell_warl_implosion_impl::Explosion const* explosion = std::any_cast<spell_warl_implosion_impl::Explosion>(&GetSpell()->m_customArg);
        if (explosion && GetHitUnit()->GetGUID() == explosion->Target)
            SetHitDamage(CalculatePct(GetHitDamage(), explosion->EnergyPct));
        TC_LOG_DEBUG("spells.warlock", "Implosion 196278: '{}' hits '{}' for {}", GetCaster()->GetName(), GetHitUnit()->GetName(), GetHitDamage());
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_warl_implosion_damage::HandleDamage, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 1306077 - Isolated Implosion
// the spell carries no coefficient: Implosion 196278's effect 0 coefficient at Warlock Demonology 12.1 Class Set 4pc 1296574's
// effect 0 percent to the target (effect 0) and effect 1 percent to the other enemies around it (effect 1)
class spell_warl_isolated_implosion : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_WARLOCK_IMPLOSION_DAMAGE, EFFECT_0 }, { SPELL_WARLOCK_DEMONOLOGY_12_1_CLASS_SET_4PC, EFFECT_1 } });
    }

    void FilterOthers(std::list<WorldObject*>& targets) const
    {
        targets.remove(GetExplTargetUnit());
    }

    void HandleLaunch(SpellEffIndex effIndex)
    {
        Unit* caster = GetCaster();
        SpellInfo const* implosion = sSpellMgr->AssertSpellInfo(SPELL_WARLOCK_IMPLOSION_DAMAGE, GetCastDifficulty());
        SpellInfo const* setBonus = sSpellMgr->AssertSpellInfo(SPELL_WARLOCK_DEMONOLOGY_12_1_CLASS_SET_4PC, GetCastDifficulty());
        float const coefficient = implosion->GetEffect(EFFECT_0).BonusCoefficient;
        int32 const pct = setBonus->GetEffect(effIndex == EFFECT_0 ? EFFECT_0 : EFFECT_1).CalcValue(caster);
        float const power = float(caster->SpellBaseDamageBonusDone(GetSpellInfo()->GetSchoolMask()));
        SetEffectValue(int32(power * coefficient * pct / 100.0f));
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_warl_isolated_implosion::FilterOthers, EFFECT_1, TARGET_UNIT_DEST_AREA_ENEMY);
        OnEffectLaunchTarget += SpellEffectFn(spell_warl_isolated_implosion::HandleLaunch, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
        OnEffectLaunchTarget += SpellEffectFn(spell_warl_isolated_implosion::HandleLaunch, EFFECT_1, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 48018 - Demonic Circle: Summon
class spell_warl_demonic_circle_summon : public AuraScript
{
    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes mode)
    {
        // If effect is removed by expire remove the summoned demonic circle too.
        if (!(mode & AURA_EFFECT_HANDLE_REAPPLY))
            GetTarget()->RemoveGameObject(GetId(), true);

        GetTarget()->RemoveAura(SPELL_WARLOCK_DEMONIC_CIRCLE_ALLOW_CAST);
    }

    void HandleDummyTick(AuraEffect const* /*aurEff*/)
    {
        if (GameObject* circle = GetTarget()->GetGameObject(GetId()))
        {
            // Here we check if player is in demonic circle teleport range, if so add
            // WARLOCK_DEMONIC_CIRCLE_ALLOW_CAST; allowing him to cast the WARLOCK_DEMONIC_CIRCLE_TELEPORT.
            // If not in range remove the WARLOCK_DEMONIC_CIRCLE_ALLOW_CAST.

            SpellInfo const* spellInfo = sSpellMgr->AssertSpellInfo(SPELL_WARLOCK_DEMONIC_CIRCLE_TELEPORT, GetCastDifficulty());

            if (GetTarget()->IsWithinDist(circle, spellInfo->GetMaxRange(true)))
            {
                if (!GetTarget()->HasAura(SPELL_WARLOCK_DEMONIC_CIRCLE_ALLOW_CAST))
                    GetTarget()->CastSpell(GetTarget(), SPELL_WARLOCK_DEMONIC_CIRCLE_ALLOW_CAST, true);
            }
            else
                GetTarget()->RemoveAura(SPELL_WARLOCK_DEMONIC_CIRCLE_ALLOW_CAST);
        }
    }

    void Register() override
    {
        OnEffectRemove += AuraEffectApplyFn(spell_warl_demonic_circle_summon::HandleRemove, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY, AURA_EFFECT_HANDLE_REAL_OR_REAPPLY_MASK);
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_warl_demonic_circle_summon::HandleDummyTick, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 48020 - Demonic Circle: Teleport
class spell_warl_demonic_circle_teleport : public AuraScript
{
    void HandleTeleport(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (Player* player = GetTarget()->ToPlayer())
        {
            if (GameObject* circle = player->GetGameObject(SPELL_WARLOCK_DEMONIC_CIRCLE_SUMMON))
            {
                player->NearTeleportTo(circle->GetPositionX(), circle->GetPositionY(), circle->GetPositionZ(), circle->GetOrientation());
                player->RemoveMovementImpairingAuras(false);
            }
        }
    }

    void Register() override
    {
        OnEffectApply += AuraEffectApplyFn(spell_warl_demonic_circle_teleport::HandleTeleport, EFFECT_0, SPELL_AURA_MECHANIC_IMMUNITY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 67518, 19505 - Devour Magic
class spell_warl_devour_magic : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ SPELL_WARLOCK_GLYPH_OF_DEMON_TRAINING, SPELL_WARLOCK_DEVOUR_MAGIC_HEAL })
            && ValidateSpellEffect({ { spellInfo->Id, EFFECT_1 } });
    }

    void OnSuccessfulDispel(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        CastSpellExtraArgs args;
        args.TriggerFlags = TRIGGERED_FULL_MASK;
        args.AddSpellBP0(GetEffectInfo(EFFECT_1).CalcValue(caster));

        caster->CastSpell(caster, SPELL_WARLOCK_DEVOUR_MAGIC_HEAL, args);

        // Glyph of Felhunter
        if (Unit* owner = caster->GetOwner())
            if (owner->GetAura(SPELL_WARLOCK_GLYPH_OF_DEMON_TRAINING))
                owner->CastSpell(owner, SPELL_WARLOCK_DEVOUR_MAGIC_HEAL, args);
    }

    void Register() override
    {
        OnEffectSuccessfulDispel += SpellEffectFn(spell_warl_devour_magic::OnSuccessfulDispel, EFFECT_0, SPELL_EFFECT_DISPEL);
    }
};

// 603 - Doom
class spell_warl_doom : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo ({ SPELL_WARLOCK_DOOM_ENERGIZE });
    }

    void HandleEffectPeriodic(AuraEffect const* /*aurEff*/)
    {
        if (Unit* caster = GetCaster())
            caster->CastSpell(caster, SPELL_WARLOCK_DOOM_ENERGIZE, true);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_warl_doom::HandleEffectPeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DAMAGE);
    }
};

// 205180 - Summon Darkglare
// Malefic Grasp 1261149: while Darkglare is out, Shadow Bolt and Drain Soul become Malefic Grasp (1279659 holds both
// overrides for Darkglare's duration).
class spell_warl_summon_darkglare_malefic_grasp : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARLOCK_MALEFIC_GRASP_TALENT, SPELL_WARLOCK_MALEFIC_GRASP_OVERRIDE });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_WARLOCK_MALEFIC_GRASP_TALENT);
    }

    void Apply() const
    {
        GetCaster()->CastSpell(GetCaster(), SPELL_WARLOCK_MALEFIC_GRASP_OVERRIDE, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringSpell = GetSpell()
        });
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_warl_summon_darkglare_malefic_grasp::Apply);
    }
};

// 205180 - Summon Darkglare
// EFFECT_1 is a 100 yd enemy area dummy left from the damage over time extension the spell no longer has: it reaches only
// the enemies afflicted by the caster's damaging periodic effects, so it puts no other creature in combat.
class spell_warl_summon_darkglare_afflicted : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets) const
    {
        KeepAfflictedTargets(targets, GetCaster()->GetGUID());
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_warl_summon_darkglare_afflicted::FilterTargets, EFFECT_1, TARGET_UNIT_DEST_AREA_ENEMY);
    }
};

// 198590 - Drain Soul
class spell_warl_drain_soul : public AuraScript
{
    static constexpr uint32 SPELL_WARLOCK_IMPETUOUS_WRATH = 1312998;
    static constexpr uint32 SPELL_WARLOCK_HAUNT_DEBUFF = 48181;

    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo ({ SPELL_WARLOCK_DRAIN_SOUL_ENERGIZE })
            && ValidateSpellEffect({ { spellInfo->Id, EFFECT_2 } });
    }

    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (GetTargetApplication()->GetRemoveMode() != AURA_REMOVE_BY_DEATH)
            return;

        if (Unit* caster = GetCaster())
            caster->CastSpell(caster, SPELL_WARLOCK_DRAIN_SOUL_ENERGIZE, true);
    }

    void CalculateDamage(AuraEffect const* /*aurEff*/, Unit const* victim, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
    {
        if (victim->HealthBelowPct(GetEffectInfo(EFFECT_2).CalcValue(GetCaster())))
            AddPct(pctMod, GetEffectInfo(EFFECT_1).CalcValue(GetCaster()));

        // Impetuous Wrath 1312998 (dummy aura): "Drain Soul and Malefic Grasp damage increased by $s1% or $s2% if the target is
        // affected by Haunt."
        if (Unit const* caster = GetCaster())
            if (Aura const* impetuousWrath = caster->GetAura(SPELL_WARLOCK_IMPETUOUS_WRATH))
                if (AuraEffect const* bonus = impetuousWrath->GetEffect(victim->HasAura(SPELL_WARLOCK_HAUNT_DEBUFF, caster->GetGUID()) ? EFFECT_1 : EFFECT_0))
                    AddPct(pctMod, bonus->GetAmount());
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectApplyFn(spell_warl_drain_soul::HandleRemove, EFFECT_0, SPELL_AURA_PERIODIC_DAMAGE, AURA_EFFECT_HANDLE_REAL);
        DoEffectCalcDamageAndHealing += AuraEffectCalcDamageFn(spell_warl_drain_soul::CalculateDamage, EFFECT_0, SPELL_AURA_PERIODIC_DAMAGE);
    }
};

// 48181 - Haunt
class spell_warl_haunt : public AuraScript
{
    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (GetTargetApplication()->GetRemoveMode() == AURA_REMOVE_BY_DEATH)
            if (Unit* caster = GetCaster())
                caster->GetSpellHistory()->ResetCooldown(GetId(), true);
    }

    void Register() override
    {
        OnEffectRemove += AuraEffectApplyFn(spell_warl_haunt::HandleRemove, EFFECT_1, SPELL_AURA_MOD_SCHOOL_MASK_DAMAGE_FROM_CASTER, AURA_EFFECT_HANDLE_REAL);
    }
};

// 755 - Health Funnel
class spell_warl_health_funnel : public AuraScript
{
    void ApplyEffect(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        Unit* caster = GetCaster();
        if (!caster)
            return;

        Unit* target = GetTarget();
        if (caster->HasAura(SPELL_WARLOCK_IMPROVED_HEALTH_FUNNEL_R2))
            target->CastSpell(target, SPELL_WARLOCK_IMPROVED_HEALTH_FUNNEL_BUFF_R2, true);
        else if (caster->HasAura(SPELL_WARLOCK_IMPROVED_HEALTH_FUNNEL_R1))
            target->CastSpell(target, SPELL_WARLOCK_IMPROVED_HEALTH_FUNNEL_BUFF_R1, true);
    }

    void RemoveEffect(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        Unit* target = GetTarget();
        target->RemoveAurasDueToSpell(SPELL_WARLOCK_IMPROVED_HEALTH_FUNNEL_BUFF_R1);
        target->RemoveAurasDueToSpell(SPELL_WARLOCK_IMPROVED_HEALTH_FUNNEL_BUFF_R2);
    }

    void OnPeriodic(AuraEffect const* aurEff)
    {
        Unit* caster = GetCaster();
        if (!caster)
            return;
        //! HACK for self damage, is not blizz :/
        uint32 damage = caster->CountPctFromMaxHealth(aurEff->GetBaseAmount());

        if (Player* modOwner = caster->GetSpellModOwner())
            modOwner->ApplySpellMod(GetSpellInfo(), SpellModOp::PowerCost0, damage);

        SpellNonMeleeDamage damageInfo(caster, caster, GetSpellInfo(), GetAura()->GetSpellVisual(), GetSpellInfo()->SchoolMask, GetAura()->GetCastId());
        damageInfo.periodicLog = true;
        damageInfo.damage = damage;
        caster->DealSpellDamage(&damageInfo, false);
        caster->SendSpellNonMeleeDamageLog(&damageInfo);
    }

    void Register() override
    {
        OnEffectApply += AuraEffectApplyFn(spell_warl_health_funnel::ApplyEffect, EFFECT_0, SPELL_AURA_OBS_MOD_HEALTH, AURA_EFFECT_HANDLE_REAL);
        OnEffectRemove += AuraEffectRemoveFn(spell_warl_health_funnel::RemoveEffect, EFFECT_0, SPELL_AURA_OBS_MOD_HEALTH, AURA_EFFECT_HANDLE_REAL);
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_warl_health_funnel::OnPeriodic, EFFECT_0, SPELL_AURA_OBS_MOD_HEALTH);
    }
};

// 6262 - Healthstone
class spell_warl_healthstone_heal : public SpellScript
{
    void HandleOnHit()
    {
        int32 heal = int32(CalculatePct(GetCaster()->GetCreateHealth(), GetHitHeal()));
        SetHitHeal(heal);
    }

    void Register() override
    {
        OnHit += SpellHitFn(spell_warl_healthstone_heal::HandleOnHit);
    }
};

// 348 - Immolate
class spell_warl_immolate : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARLOCK_IMMOLATE_PERIODIC});
    }

    void HandleOnEffectHit(SpellEffIndex /*effIndex*/)
    {
        GetCaster()->CastSpell(GetHitUnit(), SPELL_WARLOCK_IMMOLATE_PERIODIC, GetSpell());
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_warl_immolate::HandleOnEffectHit, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// Called by 316099 - Unstable Affliction
// 459376 - Perpetual Unstability
class spell_warl_perpetual_unstability : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARLOCK_PERPETUAL_UNSTABILITY_TALENT, SPELL_WARLOCK_PERPETUAL_UNSTABILITY_DAMAGE });
    }

    void TriggerExplosion() const
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();

        if (AuraEffect const* perpetualUnstability = caster->GetAuraEffect(SPELL_WARLOCK_PERPETUAL_UNSTABILITY_TALENT, EFFECT_0))
        {
            if (Aura const* unstableAfflictionAura = target->GetAura(GetSpellInfo()->Id, caster->GetGUID()))
            {
                FloatSeconds maxUnstableAfflictionDuration(perpetualUnstability->GetAmount());
                if (Milliseconds(unstableAfflictionAura->GetDuration()) <= maxUnstableAfflictionDuration)
                    caster->CastSpell(target, SPELL_WARLOCK_PERPETUAL_UNSTABILITY_DAMAGE, CastSpellExtraArgs()
                        .SetTriggerFlags(TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR)
                        .SetTriggeringSpell(GetSpell()));
            }
        }
    }

    void Register() override
    {
        OnHit += SpellHitFn(spell_warl_perpetual_unstability::TriggerExplosion);
    }
};

// 387095 - Pyrogenics
class spell_warl_pyrogenics : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARLOCK_PYROGENICS_DEBUFF });
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo const& procInfo) const
    {
        GetTarget()->CastSpell(procInfo.GetActionTarget(), SPELL_WARLOCK_PYROGENICS_DEBUFF, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringAura = aurEff
        });
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_warl_pyrogenics::HandleProc, EFFECT_0, SPELL_AURA_ADD_FLAT_MODIFIER_BY_SPELL_LABEL);
    }
};

// 5740 - Rain of Fire
/// Updated 11.0.2
class spell_warl_rain_of_fire : public AuraScript
{
    void HandleDummyTick(AuraEffect const* /*aurEff*/)
    {
        std::vector<AreaTrigger*> rainOfFireAreaTriggers = GetTarget()->GetAreaTriggers(SPELL_WARLOCK_RAIN_OF_FIRE);
        GuidUnorderedSet targetsInRainOfFire;

        for (AreaTrigger* rainOfFireAreaTrigger : rainOfFireAreaTriggers)
        {
            GuidUnorderedSet const& insideTargets = rainOfFireAreaTrigger->GetInsideUnits();
            targetsInRainOfFire.insert(insideTargets.begin(), insideTargets.end());
        }

        for (ObjectGuid insideTargetGuid : targetsInRainOfFire)
            if (Unit* insideTarget = ObjectAccessor::GetUnit(*GetTarget(), insideTargetGuid))
                if (!GetTarget()->IsFriendlyTo(insideTarget))
                    GetTarget()->CastSpell(insideTarget, SPELL_WARLOCK_RAIN_OF_FIRE_DAMAGE, true);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_warl_rain_of_fire::HandleDummyTick, EFFECT_2, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 366330 - Random Sayaad
class spell_warl_random_sayaad : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo
        ({
            SPELL_WARLOCK_SUCCUBUS_PACT,
            SPELL_WARLOCK_INCUBUS_PACT
        });
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();

        caster->RemoveAurasDueToSpell(SPELL_WARLOCK_SUCCUBUS_PACT);
        caster->RemoveAurasDueToSpell(SPELL_WARLOCK_INCUBUS_PACT);

        Player* player = GetCaster()->ToPlayer();
        if (!player)
            return;

        if (Pet* pet = player->GetPet())
        {
            if (pet->IsPetSayaad())
                pet->DespawnOrUnsummon();
        }
    }

    void Register() override
    {
        OnEffectHit += SpellEffectFn(spell_warl_random_sayaad::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// Called by 17962 - Conflagrate
class spell_warl_roaring_blaze : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo ({ SPELL_WARLOCK_ROARING_BLAZE, SPELL_WARLOCK_CONFLAGRATE_DEBUFF });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_WARLOCK_ROARING_BLAZE);
    }

    void HandleDummy(SpellEffIndex /*effIndex*/) const
    {
        GetCaster()->CastSpell(GetHitUnit(), SPELL_WARLOCK_CONFLAGRATE_DEBUFF, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell()
        });
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_warl_roaring_blaze::HandleDummy, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 366323 - Strengthen Pact - Succubus
// 366325 - Strengthen Pact - Incubus
// 366222 - Summon Sayaad
class spell_warl_sayaad_precast_disorientation : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ PET_SUMMONING_DISORIENTATION });
    }

    // Note: this is a special case in which the warlock's minion pet must also cast Summon Disorientation at the beginning since this is only handled by SPELL_EFFECT_SUMMON_PET in Spell::CheckCast.
    void OnPrecast() override
    {
        Player* player = GetCaster()->ToPlayer();
        if (!player)
            return;

        if (Pet* pet = player->GetPet())
            pet->CastSpell(pet, PET_SUMMONING_DISORIENTATION, CastSpellExtraArgs(TRIGGERED_FULL_MASK)
                .SetOriginalCaster(pet->GetGUID())
                .SetTriggeringSpell(GetSpell()));
    }

    void Register() override
    {
    }
};

// 6358 - Seduction (Special Ability)
class spell_warl_seduction : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARLOCK_GLYPH_OF_SUCCUBUS, SPELL_PRIEST_SHADOW_WORD_DEATH });
    }

    void HandleScriptEffect(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        if (Unit* target = GetHitUnit())
        {
            if (caster->GetOwner() && caster->GetOwner()->HasAura(SPELL_WARLOCK_GLYPH_OF_SUCCUBUS))
            {
                target->RemoveAurasByType(SPELL_AURA_PERIODIC_DAMAGE, ObjectGuid::Empty, target->GetAura(SPELL_PRIEST_SHADOW_WORD_DEATH)); // SW:D shall not be removed.
                target->RemoveAurasByType(SPELL_AURA_PERIODIC_DAMAGE_PERCENT);
                target->RemoveAurasByType(SPELL_AURA_PERIODIC_LEECH);
            }
        }
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_warl_seduction::HandleScriptEffect, EFFECT_0, SPELL_EFFECT_APPLY_AURA);
    }
};

// 27285 - Seed of Corruption (damage)
class spell_warl_seed_of_corruption : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARLOCK_CORRUPTION_DAMAGE });
    }

    void HandleHit(SpellEffIndex /*effIndex*/) const
    {
        GetCaster()->CastSpell(GetHitUnit(), SPELL_WARLOCK_CORRUPTION_DAMAGE, true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_warl_seed_of_corruption::HandleHit, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

class spell_warl_seed_of_corruption_dummy : public SpellScript
{
    void RemoveVisualMissile(WorldObject*& target) const
    {
        target = nullptr;
    }

    void SelectTarget(std::list<WorldObject*>& targets) const
    {
        if (targets.size() < 2)
            return;

        if (!GetExplTargetUnit()->HasAura(GetSpellInfo()->Id, GetCaster()->GetGUID()))
        {
            // primary target doesn't have seed, keep it
            targets.clear();
            targets.push_back(GetExplTargetUnit());
        }
        else
        {
            // primary target has seed, select random other target with no seed
            targets.remove_if(Trinity::UnitAuraCheck(true, GetSpellInfo()->Id, GetCaster()->GetGUID()));
            if (!targets.empty())
                Trinity::Containers::RandomResize(targets, 1);
            else
                targets.push_back(GetExplTargetUnit());
        }
    }

    void Register() override
    {
        OnObjectTargetSelect += SpellObjectTargetSelectFn(spell_warl_seed_of_corruption_dummy::RemoveVisualMissile, EFFECT_0, TARGET_UNIT_TARGET_ENEMY);
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_warl_seed_of_corruption_dummy::SelectTarget, EFFECT_1, TARGET_UNIT_DEST_AREA_ENEMY);
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_warl_seed_of_corruption_dummy::SelectTarget, EFFECT_2, TARGET_UNIT_DEST_AREA_ENEMY);
    }
};

// 27243 - Seed of Corruption
class spell_warl_seed_of_corruption_dummy_aura : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARLOCK_SEED_OF_CORRUPTION_DAMAGE });
    }

    void OnPeriodic(AuraEffect const* aurEff) const
    {
        if (Unit* caster = GetCaster())
            caster->CastSpell(GetTarget(), SPELL_WARLOCK_SEED_OF_CORRUPTION_DAMAGE, aurEff);
    }

    void CalculateBuffer(AuraEffect const* /*aurEff*/, SpellEffectValue& amount, bool& /*canBeRecalculated*/) const
    {
        Unit* caster = GetCaster();
        if (!caster)
            return;

        amount = caster->SpellBaseDamageBonusDone(GetSpellInfo()->GetSchoolMask()) * GetEffectInfo(EFFECT_0).CalcValue(caster) / 100;
    }

    void HandleProc(AuraEffect* aurEff, ProcEventInfo const& eventInfo)
    {
        PreventDefaultAction();

        DamageInfo const* damageInfo = eventInfo.GetDamageInfo();
        if (!damageInfo)
            return;

        Unit* caster = GetCaster();
        if (!caster)
            return;

        if (!damageInfo->GetAttacker() || damageInfo->GetAttacker() != caster)
            return;

        // other seed explosions detonate this instantly, no matter what damage amount is
        if (!damageInfo->GetSpellInfo() || damageInfo->GetSpellInfo()->Id != SPELL_WARLOCK_SEED_OF_CORRUPTION_DAMAGE)
        {
            SpellEffectValue amount = aurEff->GetAmount() - damageInfo->GetDamage();
            if (amount > 0)
            {
                aurEff->SetAmount(amount);
                if (!GetTarget()->HealthBelowPctDamaged(1, damageInfo->GetDamage()))
                    return;
            }
        }

        Remove();

        caster->CastSpell(eventInfo.GetActionTarget(), SPELL_WARLOCK_SEED_OF_CORRUPTION_DAMAGE, aurEff);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_warl_seed_of_corruption_dummy_aura::OnPeriodic, EFFECT_1, SPELL_AURA_PERIODIC_DAMAGE);
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_warl_seed_of_corruption_dummy_aura::CalculateBuffer, EFFECT_2, SPELL_AURA_DUMMY);
        OnEffectProc += AuraEffectProcFn(spell_warl_seed_of_corruption_dummy_aura::HandleProc, EFFECT_2, SPELL_AURA_DUMMY);
    }
};

// 32863 - Seed of Corruption
// 36123 - Seed of Corruption
// 38252 - Seed of Corruption
// 39367 - Seed of Corruption
// 44141 - Seed of Corruption
// 70388 - Seed of Corruption
// Monster spells, triggered only on amount drop (not on death)
class spell_warl_seed_of_corruption_generic : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARLOCK_SEED_OF_CORRUPTION_GENERIC });
    }

    void HandleProc(AuraEffect* aurEff, ProcEventInfo& eventInfo)
    {
        PreventDefaultAction();
        DamageInfo* damageInfo = eventInfo.GetDamageInfo();
        if (!damageInfo || !damageInfo->GetDamage())
            return;

        SpellEffectValue amount = aurEff->GetAmount() - damageInfo->GetDamage();
        if (amount > 0)
        {
            aurEff->SetAmount(amount);
            return;
        }

        Remove();

        Unit* caster = GetCaster();
        if (!caster)
            return;

        caster->CastSpell(eventInfo.GetActionTarget(), SPELL_WARLOCK_SEED_OF_CORRUPTION_GENERIC, aurEff);
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_warl_seed_of_corruption_generic::HandleProc, EFFECT_1, SPELL_AURA_DUMMY);
    }
};

// 17877 - Shadowburn
class spell_warl_shadowburn : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_3 } });
    }

    void CalcCritChance(Unit const* victim, float& critChance) const
    {
        if (victim->HealthBelowPct(GetEffectInfo(EFFECT_3).CalcValue(GetCaster())))
            critChance += GetEffectInfo(EFFECT_2).CalcValue(GetCaster());
    }

    void Register() override
    {
        OnCalcCritChance += SpellOnCalcCritChanceFn(spell_warl_shadowburn::CalcCritChance);
    }
};

// 1311913 - Shadowburn: "If the target dies and yields experience or honor, Shadowburn restores ${$245731s1/10} Soul Shard and refunds a charge."
// 17877 applies it before its damage, so the hit that kills counts too.
class spell_warl_shadowburn_aura : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARLOCK_SHADOWBURN, SPELL_WARLOCK_SHADOWBURN_ENERGIZE });
    }

    void RemoveEffect(AuraEffect const* aurEff, AuraEffectHandleModes /*mode*/) const
    {
        if (GetTargetApplication()->GetRemoveMode() != AURA_REMOVE_BY_DEATH)
            return;

        Player* caster = Object::ToPlayer(GetCaster());
        if (!caster || !caster->isHonorOrXPTarget(GetTarget()))
            return;

        caster->CastSpell(caster, SPELL_WARLOCK_SHADOWBURN_ENERGIZE, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringAura = aurEff
        });
        caster->GetSpellHistory()->RestoreCharge(sSpellMgr->AssertSpellInfo(SPELL_WARLOCK_SHADOWBURN, DIFFICULTY_NONE)->ChargeCategoryId);
        TC_LOG_DEBUG("spells.warlock", "Shadowburn 1311913: {} killed {}, one shard and a charge back", caster->GetName(), GetTarget()->GetName());
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_warl_shadowburn_aura::RemoveEffect, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 686 - Shadow Bolt
class spell_warl_shadow_bolt : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo ({ SPELL_WARLOCK_SHADOW_BOLT_ENERGIZE });
    }

    void HandleBeforeCast()
    {
        AuraEffect const* nightfall = GetCaster()->GetAuraEffect(SPELL_WARLOCK_NIGHTFALL_BUFF, EFFECT_1);
        _nightfall = nightfall != nullptr;
        _nightfallPct = nightfall ? float(nightfall->GetAmount()) : 0.0f;
    }

    void HandleDamageCalculation(SpellEffectInfo const& /*spellEffectInfo*/, Unit const* victim, int32 const& /*damage*/, int32 const& /*flatMod*/, float& pctMod) const
    {
        // Nightfall's damage bonus (its effect 1 is a dummy the core does not apply on its own).
        if (_nightfall)
            AddPct(pctMod, _nightfallPct);

        // Withering Bolt: more damage per damage-over-time effect of the warlock's on the target, up to a cap.
        Unit* caster = GetCaster();
        if (AuraEffect const* witheringBolt = caster->GetAuraEffect(SPELL_WARLOCK_WITHERING_BOLT, EFFECT_0))
        {
            int32 dots = 0;
            for (AuraEffect const* periodic : victim->GetAuraEffectsByType(SPELL_AURA_PERIODIC_DAMAGE))
                if (periodic->GetCasterGUID() == caster->GetGUID())
                    ++dots;
            SpellInfo const* talent = witheringBolt->GetSpellInfo();
            int32 const cap = talent->GetEffects().size() > EFFECT_1 ? talent->GetEffect(EFFECT_1).CalcValue(caster) : 3;
            AddPct(pctMod, witheringBolt->GetAmount() * std::min(dots, cap));
        }
    }

    void HandleAfterCast()
    {
        Unit* caster = GetCaster();
        Player const* player = caster->ToPlayer();
        // Only Demonology's Shadow Bolt generates a Soul Shard (the tooltip's $?c2 line); Affliction's shards come from Agony.
        if (!player || player->GetPrimarySpecialization() == ChrSpecialization::WarlockDemonology)
            caster->CastSpell(caster, SPELL_WARLOCK_SHADOW_BOLT_ENERGIZE, true);

        // Wicked Reaping: a Shadow Bolt made instant by Nightfall makes the demonic soul strike the target.
        if (_nightfall && caster->HasAura(SPELL_WARLOCK_WICKED_REAPING_TALENT))
            if (Unit* target = GetExplTargetUnit())
                caster->CastSpell(target, SPELL_WARLOCK_WICKED_REAPING_DAMAGE, CastSpellExtraArgs(TRIGGERED_FULL_MASK).SetTriggeringSpell(GetSpell()));
    }

    void Register() override
    {
        BeforeCast += SpellCastFn(spell_warl_shadow_bolt::HandleBeforeCast);
        CalcDamage += SpellCalcDamageFn(spell_warl_shadow_bolt::HandleDamageCalculation);
        AfterCast += SpellCastFn(spell_warl_shadow_bolt::HandleAfterCast);
    }

    bool _nightfall = false;
    float _nightfallPct = 0.0f;
};

namespace spell_warl_affliction_rng
{
// Agony's Soul Shards and Corruption's Nightfall follow a threshold accumulator per warlock: each tick adds a uniform
// draw in [0, max * n^(-2/3)] (n = the warlock's active copies of that periodic effect), and the effect fires when the
// sum reaches 1 (SimulationCraft's warlock module: increment max 0.370 for Agony, 0.130 for Nightfall).
struct Accumulator
{
    float Sum = 0.0f;
    uint32 Active = 0;
};

std::mutex Lock;
std::unordered_map<ObjectGuid, Accumulator> AgonyShards;
std::unordered_map<ObjectGuid, Accumulator> Nightfall;

void Track(std::unordered_map<ObjectGuid, Accumulator>& table, ObjectGuid caster, bool applied)
{
    std::scoped_lock guard(Lock);
    Accumulator& acc = table[caster];
    if (applied)
        ++acc.Active;
    else if (acc.Active > 0 && --acc.Active == 0)
        table.erase(caster);
}

bool Advance(std::unordered_map<ObjectGuid, Accumulator>& table, ObjectGuid caster, float incrementMax)
{
    std::scoped_lock guard(Lock);
    Accumulator& acc = table[caster];
    float const active = float(std::max<uint32>(acc.Active, 1));
    acc.Sum += frand(0.0f, incrementMax * std::pow(active, -2.0f / 3.0f));
    if (acc.Sum < 1.0f)
        return false;
    acc.Sum = 0.0f;
    return true;
}

float CreepingDeathFactor(Unit const* caster)
{
    // Creeping Death renormalizes the accumulators by its own tick-rate change.
    if (AuraEffect const* creepingDeath = caster->GetAuraEffect(SPELL_WARLOCK_CREEPING_DEATH, EFFECT_0))
        return 1.0f + creepingDeath->GetAmount() / 100.0f;
    return 1.0f;
}

void GainSoulShard(Unit* caster, AuraEffect const* aurEff)
{
    caster->CastSpell(caster, SPELL_WARLOCK_AGONY_SOUL_SHARD_GAIN, CastSpellExtraArgs(aurEff));
    // Demonic Soul: a generated Soul Shard has a chance to carry a Succulent Soul (SimulationCraft: 22.5% for Affliction).
    if (caster->HasAura(SPELL_WARLOCK_DEMONIC_SOUL_TALENT) && roll_chance(22.5f))
        caster->CastSpell(caster, SPELL_WARLOCK_SUCCULENT_SOUL, CastSpellExtraArgs(aurEff));
}
}

// 980 - Agony
class spell_warl_agony_soul_shard : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARLOCK_AGONY_SOUL_SHARD_GAIN, SPELL_WARLOCK_SUCCULENT_SOUL });
    }

    void HandleApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/) const
    {
        spell_warl_affliction_rng::Track(spell_warl_affliction_rng::AgonyShards, GetCasterGUID(), true);
    }

    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/) const
    {
        spell_warl_affliction_rng::Track(spell_warl_affliction_rng::AgonyShards, GetCasterGUID(), false);
    }

    void HandlePeriodic(AuraEffect const* aurEff) const
    {
        Unit* caster = GetCaster();
        if (!caster || !caster->IsPlayer())
            return;

        if (spell_warl_affliction_rng::Advance(spell_warl_affliction_rng::AgonyShards, caster->GetGUID(),
                0.370f * spell_warl_affliction_rng::CreepingDeathFactor(caster)))
            spell_warl_affliction_rng::GainSoulShard(caster, aurEff);
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_warl_agony_soul_shard::HandleApply, EFFECT_0, SPELL_AURA_PERIODIC_DAMAGE, AURA_EFFECT_HANDLE_REAL);
        AfterEffectRemove += AuraEffectRemoveFn(spell_warl_agony_soul_shard::HandleRemove, EFFECT_0, SPELL_AURA_PERIODIC_DAMAGE, AURA_EFFECT_HANDLE_REAL);
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_warl_agony_soul_shard::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DAMAGE);
    }
};

// 980 - Agony: "Damage starts low and increases over the duration. Refreshing Agony maintains its current damage level."
// Each tick of effect 1 (SPELL_AURA_PERIODIC_DUMMY) adds a stack, up to the aura's maximum (8), without touching the duration;
// effect 0's damage scales with the stacks. A recast on a target that carries the caster's Agony refreshes the duration and keeps
// the stacks (the default reapply would add one). A new Agony starts at 1 stack, at Sudden Onset 1260209 effect 1 stacks with that
// talent, plus the 12.0 class set 4-piece 1264870 effect 0 additional stacks (SimulationCraft agony_t::impact and tick).
class spell_warl_agony_stacks : public SpellScript
{
    static constexpr uint32 SPELL_WARLOCK_SUDDEN_ONSET = 1260209;
    static constexpr uint32 SPELL_WARLOCK_AFFLICTION_12_0_4PC = 1264870;

    void SetStacks(SpellMissInfo missInfo) const
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        if (missInfo != SPELL_MISS_NONE || !caster || !target)
            return;

        int32 stacks = 0;
        if (!target->GetAura(SPELL_WARLOCK_AGONY, caster->GetGUID()))
        {
            stacks = 1;
            if (Aura const* suddenOnset = caster->GetAura(SPELL_WARLOCK_SUDDEN_ONSET))
                if (AuraEffect const* start = suddenOnset->GetEffect(EFFECT_1))
                    stacks = std::max(stacks, start->GetAmountAsInt());
            if (AuraEffect const* setBonus = caster->GetAuraEffect(SPELL_WARLOCK_AFFLICTION_12_0_4PC, EFFECT_0))
                stacks += setBonus->GetAmountAsInt();
        }

        GetSpell()->SetSpellValue({ SPELLVALUE_AURA_STACK, stacks });
    }

    void Register() override
    {
        BeforeHit += BeforeSpellHitFn(spell_warl_agony_stacks::SetStacks);
    }
};

class spell_warl_agony_stacks_aura : public AuraScript
{
    void HandleTick(AuraEffect const* /*aurEff*/) const
    {
        Aura* agony = GetAura();
        if (agony->GetStackAmount() < agony->CalcMaxStackAmount())
            agony->SetStackAmount(agony->GetStackAmount() + 1);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_warl_agony_stacks_aura::HandleTick, EFFECT_1, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 146739 - Corruption
class spell_warl_corruption_nightfall : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARLOCK_NIGHTFALL_BUFF });
    }

    void HandleApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/) const
    {
        spell_warl_affliction_rng::Track(spell_warl_affliction_rng::Nightfall, GetCasterGUID(), true);
    }

    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/) const
    {
        spell_warl_affliction_rng::Track(spell_warl_affliction_rng::Nightfall, GetCasterGUID(), false);
    }

    void HandlePeriodic(AuraEffect const* aurEff) const
    {
        Unit* caster = GetCaster();
        if (!caster || !caster->HasAura(SPELL_WARLOCK_NIGHTFALL_TALENT))
            return;

        float incrementMax = 0.130f * spell_warl_affliction_rng::CreepingDeathFactor(caster);
        // Sataiel's Volition makes Corruption tick faster and renormalizes the chance by the same amount.
        if (AuraEffect const* volition = caster->GetAuraEffect(SPELL_WARLOCK_SATAIELS_VOLITION, EFFECT_0))
            incrementMax *= 1.0f + volition->GetAmount() / 100.0f;

        if (spell_warl_affliction_rng::Advance(spell_warl_affliction_rng::Nightfall, caster->GetGUID(), incrementMax))
            caster->CastSpell(caster, SPELL_WARLOCK_NIGHTFALL_BUFF, CastSpellExtraArgs(aurEff));
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_warl_corruption_nightfall::HandleApply, EFFECT_0, SPELL_AURA_PERIODIC_DAMAGE, AURA_EFFECT_HANDLE_REAL);
        AfterEffectRemove += AuraEffectRemoveFn(spell_warl_corruption_nightfall::HandleRemove, EFFECT_0, SPELL_AURA_PERIODIC_DAMAGE, AURA_EFFECT_HANDLE_REAL);
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_warl_corruption_nightfall::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DAMAGE);
    }
};

// 48181 - Haunt
class spell_warl_haunt_sataiels_volition : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARLOCK_NIGHTFALL_BUFF });
    }

    void HandleAfterCast() const
    {
        // Sataiel's Volition: Haunt grants Nightfall.
        Unit* caster = GetCaster();
        if (caster->HasAura(SPELL_WARLOCK_SATAIELS_VOLITION))
            caster->CastSpell(caster, SPELL_WARLOCK_NIGHTFALL_BUFF, CastSpellExtraArgs(TRIGGERED_FULL_MASK).SetTriggeringSpell(GetSpell()));
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_warl_haunt_sataiels_volition::HandleAfterCast);
    }
};

// 1259790 - Unstable Affliction
class spell_warl_unstable_affliction_succulent_soul : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARLOCK_SUCCULENT_SOUL, SPELL_WARLOCK_DEMONIC_SOUL_DAMAGE });
    }

    void HandleAfterCast() const
    {
        // Unstable Affliction consumes a Succulent Soul: the demonic soul is unleashed on the target.
        if (GetSpell()->IsTriggered())
            return;

        Unit* caster = GetCaster();
        Aura* succulentSoul = caster->GetAura(SPELL_WARLOCK_SUCCULENT_SOUL);
        Unit* target = GetExplTargetUnit();
        if (!succulentSoul || !target)
            return;

        caster->CastSpell(target, SPELL_WARLOCK_DEMONIC_SOUL_DAMAGE, CastSpellExtraArgs(TRIGGERED_FULL_MASK).SetTriggeringSpell(GetSpell()));
        succulentSoul->ModStackAmount(-1);
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_warl_unstable_affliction_succulent_soul::HandleAfterCast);
    }
};

// 449801 - Demonic Soul
// 449826 - Wicked Reaping
class spell_warl_soul_anathema : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARLOCK_SOUL_ANATHEMA_DOT });
    }

    void HandleHit(SpellEffIndex /*effIndex*/) const
    {
        Unit* caster = GetCaster();
        // Soul Anathema: the demonic soul's strike leaves its Shadow damage over time on the target.
        if (caster->HasAura(SPELL_WARLOCK_SOUL_ANATHEMA_TALENT))
            if (Unit* target = GetHitUnit())
                caster->CastSpell(target, SPELL_WARLOCK_SOUL_ANATHEMA_DOT, CastSpellExtraArgs(TRIGGERED_FULL_MASK).SetTriggeringSpell(GetSpell()));
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_warl_soul_anathema::HandleHit, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 198590 - Drain Soul
// 1261153 - Malefic Grasp
class spell_warl_wicked_reaping_channel : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARLOCK_WICKED_REAPING_DAMAGE });
    }

    void HandleBeforeCast()
    {
        _nightfall = GetCaster()->HasAura(SPELL_WARLOCK_NIGHTFALL_BUFF);
    }

    void HandleAfterCast() const
    {
        if (!_nightfall)
            return;

        // Wicked Reaping: a channel started with Nightfall makes the demonic soul strike the target.
        Unit* caster = GetCaster();
        if (caster->HasAura(SPELL_WARLOCK_WICKED_REAPING_TALENT))
            if (Unit* target = GetExplTargetUnit())
                caster->CastSpell(target, SPELL_WARLOCK_WICKED_REAPING_DAMAGE, CastSpellExtraArgs(TRIGGERED_FULL_MASK).SetTriggeringSpell(GetSpell()));

        // The channel spends one stack of Nightfall. Nightfall's spell_proc entry cannot do it: its modifiers reach a
        // channel through the duration and period calculations, which do not mark the aura as used by this spell.
        if (Aura* nightfall = caster->GetAura(SPELL_WARLOCK_NIGHTFALL_BUFF))
            nightfall->ModStackAmount(-1, AURA_REMOVE_BY_EXPIRE);
    }

    void Register() override
    {
        BeforeCast += SpellCastFn(spell_warl_wicked_reaping_channel::HandleBeforeCast);
        AfterCast += SpellCastFn(spell_warl_wicked_reaping_channel::HandleAfterCast);
    }

    bool _nightfall = false;
};

// 449801 - Demonic Soul
class spell_warl_demoniacs_fervor : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_WARLOCK_DEMONIACS_FERVOR, EFFECT_0 } });
    }

    void HandleDamageCalculation(SpellEffectInfo const& /*spellEffectInfo*/, Unit const* victim, int32 const& /*damage*/, int32 const& /*flatMod*/, float& pctMod) const
    {
        // Demoniac's Fervor: more damage to a target carrying the warlock's Unstable Affliction.
        Unit* caster = GetCaster();
        if (AuraEffect const* fervor = caster->GetAuraEffect(SPELL_WARLOCK_DEMONIACS_FERVOR, EFFECT_0))
            if (victim->HasAura(SPELL_WARLOCK_UNSTABLE_AFFLICTION, caster->GetGUID()))
                AddPct(pctMod, fervor->GetAmount());
    }

    void Register() override
    {
        CalcDamage += SpellCalcDamageFn(spell_warl_demoniacs_fervor::HandleDamageCalculation);
    }
};

// 254505 - Desperate Soul (Shadow of Nathreza's summon): one Wrath of Nathreza at its owner's target, then gone. The
// warlock casts it, so it carries the warlock's spell power (the summon has none of its own).
struct npc_warl_desperate_soul : public ScriptedAI
{
    npc_warl_desperate_soul(Creature* creature) : ScriptedAI(creature) { }

    void IsSummonedBy(WorldObject* summoner) override
    {
        me->SetReactState(REACT_PASSIVE);
        Unit* owner = summoner->ToUnit();
        if (!owner)
            return;

        Unit* target = owner->GetVictim();
        if (!target)
            if (Player* player = owner->ToPlayer())
                target = ObjectAccessor::GetUnit(*player, player->GetTarget());
        if (target && owner->IsValidAttackTarget(target))
            owner->CastSpell(target, SPELL_WARLOCK_WRATH_OF_NATHREZA, TRIGGERED_FULL_MASK);
        me->DespawnOrUnsummon(1s);
    }

    void UpdateAI(uint32 /*diff*/) override { }
};

// 422054 - Shadow Invocation
class spell_warl_shadow_invocation : public AuraScript
{
    void HandleProc(ProcEventInfo& eventInfo)
    {
        Unit* caster = eventInfo.GetActor();
        Unit* target = eventInfo.GetActionTarget();
        caster->m_Events.AddEventAtOffset(new BilescourgeBombersEvent(caster, caster->GetPosition(), target->GetPosition()), 500ms);
    }

    void Register() override
    {
        OnProc += AuraProcFn(spell_warl_shadow_invocation::HandleProc);
    }
};

// 1260264 - Shard Instability
class spell_warl_shard_instability : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARLOCK_SHARD_INSTABILITY });
    }

    template <bool IsDrainSoul>
    bool CheckProc(AuraEffect const* aurEff, ProcEventInfo const& eventInfo)
    {
        if (eventInfo.GetSpellInfo()->IsAffected(SPELLFAMILY_WARLOCK, { 0x800000 }) != IsDrainSoul)
            return false;

        return roll_chance(aurEff->GetAmount(), _rng);
    }

    static void HandleProc(AuraScript const&, AuraEffect const* /*aurEff*/, ProcEventInfo const& eventInfo)
    {
        eventInfo.GetActor()->CastSpell(eventInfo.GetActor(), SPELL_WARLOCK_SHARD_INSTABILITY, TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR);
    }

    void Register() override
    {
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_warl_shard_instability::CheckProc<true>, EFFECT_0, SPELL_AURA_DUMMY);
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_warl_shard_instability::CheckProc<false>, EFFECT_1, SPELL_AURA_DUMMY);
        OnEffectProc += AuraEffectProcFn(spell_warl_shard_instability::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
        OnEffectProc += AuraEffectProcFn(spell_warl_shard_instability::HandleProc, EFFECT_1, SPELL_AURA_DUMMY);
    }

    PseudoRandomDistributionState _rng;
};

// 452999 - Siphon Life
class spell_warl_siphon_life : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARLOCK_SIPHON_LIFE_HEAL });
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo const& eventInfo) const
    {
        DamageInfo const* damageInfo = eventInfo.GetDamageInfo();
        if (!damageInfo || !damageInfo->GetDamage())
            return;

        Unit* caster = GetTarget();
        caster->CastSpell(caster, SPELL_WARLOCK_SIPHON_LIFE_HEAL, CastSpellExtraArgs(aurEff)
            .AddSpellMod(SPELLVALUE_BASE_POINT0, CalculatePct(damageInfo->GetDamage(), aurEff->GetAmount())));
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_warl_siphon_life::HandleProc, EFFECT_1, SPELL_AURA_DUMMY);
    }
};

// 6353 - Soul Fire
class spell_warl_soul_fire : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo
        ({
            SPELL_WARLOCK_SOUL_FIRE_ENERGIZE,
            SPELL_WARLOCK_WITHER_TALENT,
            SPELL_WARLOCK_WITHER_PERIODIC,
            SPELL_WARLOCK_IMMOLATE_PERIODIC
        });
    }

    void HandleTriggers(SpellEffIndex /*effIndex*/) const
    {
        Unit* caster = GetCaster();

        caster->CastSpell(caster, SPELL_WARLOCK_SOUL_FIRE_ENERGIZE, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell()
        });

        uint32 periodicDamage = GetCaster()->HasAura(SPELL_WARLOCK_WITHER_TALENT)
            ? SPELL_WARLOCK_WITHER_PERIODIC
            : SPELL_WARLOCK_IMMOLATE_PERIODIC;
        caster->CastSpell(GetHitUnit(), periodicDamage, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell()
        });
    }

    void Register() override
    {
        OnEffectLaunchTarget += SpellEffectFn(spell_warl_soul_fire::HandleTriggers, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 108415 - Soul Link
class spell_warl_soul_link : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ SPELL_WARLOCK_GRIMOIRE_OF_SACRIFICE_BUFF }) && ValidateSpellEffect({ { spellInfo->Id, EFFECT_2 } });
    }

    // the stamina is given only while Grimoire of Sacrifice is active
    void CalcStamina(AuraEffect const* /*aurEff*/, SpellEffectValue& amount, bool& /*canBeRecalculated*/) const
    {
        if (!GetUnitOwner()->HasAura(SPELL_WARLOCK_GRIMOIRE_OF_SACRIFICE_BUFF))
            amount = 0;
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_warl_soul_link::CalcStamina, EFFECT_2, SPELL_AURA_MOD_TOTAL_STAT_PERCENTAGE);
    }
};

// 196099 - Grimoire of Sacrifice
class spell_warl_grimoire_of_sacrifice_soul_link : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_WARLOCK_SOUL_LINK, EFFECT_2 } });
    }

    void UpdateSoulLink(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/) const
    {
        if (AuraEffect* soulLink = GetTarget()->GetAuraEffect(SPELL_WARLOCK_SOUL_LINK, EFFECT_2))
            soulLink->RecalculateAmount();
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_warl_grimoire_of_sacrifice_soul_link::UpdateSoulLink, EFFECT_0, SPELL_AURA_PROC_TRIGGER_SPELL, AURA_EFFECT_HANDLE_REAL);
        AfterEffectRemove += AuraEffectRemoveFn(spell_warl_grimoire_of_sacrifice_soul_link::UpdateSoulLink, EFFECT_0, SPELL_AURA_PROC_TRIGGER_SPELL, AURA_EFFECT_HANDLE_REAL);
    }
};

// 86121 - Soul Swap
class spell_warl_soul_swap : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo(
        {
            SPELL_WARLOCK_GLYPH_OF_SOUL_SWAP,
            SPELL_WARLOCK_SOUL_SWAP_CD_MARKER,
            SPELL_WARLOCK_SOUL_SWAP_OVERRIDE
        });
    }

    void HandleHit(SpellEffIndex /*effIndex*/)
    {
        GetCaster()->CastSpell(GetCaster(), SPELL_WARLOCK_SOUL_SWAP_OVERRIDE, true);
        GetHitUnit()->CastSpell(GetCaster(), SPELL_WARLOCK_SOUL_SWAP_DOT_MARKER, true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_warl_soul_swap::HandleHit, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 86211 - Soul Swap Override - Also acts as a dot container
class spell_warl_soul_swap_override : public AuraScript
{
    //! Forced to, pure virtual functions must have a body when linking
    void Register() override { }

public:
    void AddDot(uint32 id)                          { _dotList.push_back(id); }
    std::list<uint32> const GetDotList() const      { return _dotList; }
    Unit* GetOriginalSwapSource() const             { return _swapCaster; }
    void SetOriginalSwapSource(Unit* victim)        { _swapCaster = victim; }

private:
    std::list<uint32> _dotList;
    Unit* _swapCaster = nullptr;
};

//! Soul Swap Copy Spells - 92795 - Simply copies spell IDs.
class spell_warl_soul_swap_dot_marker : public SpellScript
{
    void HandleHit(SpellEffIndex /*effIndex*/)
    {
        Unit* swapVictim = GetCaster();
        Unit* warlock    = GetHitUnit();
        if (!warlock || !swapVictim)
            return;

        Unit::AuraApplicationMap const& appliedAuras = swapVictim->GetAppliedAuras();
        spell_warl_soul_swap_override* swapSpellScript = nullptr;
        if (Aura* swapOverrideAura = warlock->GetAura(SPELL_WARLOCK_SOUL_SWAP_OVERRIDE))
            swapSpellScript = swapOverrideAura->GetScript<spell_warl_soul_swap_override>();

        if (!swapSpellScript)
            return;

        flag128 classMask = GetEffectInfo().SpellClassMask;

        for (Unit::AuraApplicationMap::const_iterator itr = appliedAuras.begin(); itr != appliedAuras.end(); ++itr)
        {
            SpellInfo const* spellProto = itr->second->GetBase()->GetSpellInfo();
            if (itr->second->GetBase()->GetCaster() == warlock)
                if (spellProto->SpellFamilyName == SPELLFAMILY_WARLOCK && (spellProto->SpellFamilyFlags & classMask))
                    swapSpellScript->AddDot(itr->first);
        }

        swapSpellScript->SetOriginalSwapSource(swapVictim);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_warl_soul_swap_dot_marker::HandleHit, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 86213 - Soul Swap Exhale
class spell_warl_soul_swap_exhale : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARLOCK_SOUL_SWAP_MOD_COST, SPELL_WARLOCK_SOUL_SWAP_OVERRIDE });
    }

    SpellCastResult CheckCast()
    {
        Unit* currentTarget = GetExplTargetUnit();
        Unit* swapTarget = nullptr;
        if (Aura const* swapOverride = GetCaster()->GetAura(SPELL_WARLOCK_SOUL_SWAP_OVERRIDE))
            if (spell_warl_soul_swap_override* swapScript = swapOverride->GetScript<spell_warl_soul_swap_override>())
                swapTarget = swapScript->GetOriginalSwapSource();

        // Soul Swap Exhale can't be cast on the same target than Soul Swap
        if (swapTarget && currentTarget && swapTarget == currentTarget)
            return SPELL_FAILED_BAD_TARGETS;

        return SPELL_CAST_OK;
    }

    void OnEffectHit(SpellEffIndex /*effIndex*/)
    {
        GetCaster()->CastSpell(GetCaster(), SPELL_WARLOCK_SOUL_SWAP_MOD_COST, true);
        bool hasGlyph = GetCaster()->HasAura(SPELL_WARLOCK_GLYPH_OF_SOUL_SWAP);

        std::list<uint32> dotList;
        Unit* swapSource = nullptr;
        if (Aura const* swapOverride = GetCaster()->GetAura(SPELL_WARLOCK_SOUL_SWAP_OVERRIDE))
        {
            spell_warl_soul_swap_override* swapScript = swapOverride->GetScript<spell_warl_soul_swap_override>();
            if (!swapScript)
                return;
            dotList = swapScript->GetDotList();
            swapSource = swapScript->GetOriginalSwapSource();
        }

        if (dotList.empty())
            return;

        for (std::list<uint32>::const_iterator itr = dotList.begin(); itr != dotList.end(); ++itr)
        {
            GetCaster()->AddAura(*itr, GetHitUnit());
            if (!hasGlyph && swapSource)
                swapSource->RemoveAurasDueToSpell(*itr);
        }

        // Remove Soul Swap Exhale buff
        GetCaster()->RemoveAurasDueToSpell(SPELL_WARLOCK_SOUL_SWAP_OVERRIDE);

        if (hasGlyph) // Add a cooldown on Soul Swap if caster has the glyph
            GetCaster()->CastSpell(GetCaster(), SPELL_WARLOCK_SOUL_SWAP_CD_MARKER, false);
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_warl_soul_swap_exhale::CheckCast);
        OnEffectHitTarget += SpellEffectFn(spell_warl_soul_swap_exhale::OnEffectHit, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 29858 - Soulshatter
class spell_warl_soulshatter : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARLOCK_SOULSHATTER_EFFECT });
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        if (Unit* target = GetHitUnit())
            if (target->GetThreatManager().IsThreatenedBy(caster, true))
                caster->CastSpell(target, SPELL_WARLOCK_SOULSHATTER_EFFECT, true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_warl_soulshatter::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 366323 - Strengthen Pact - Succubus
class spell_warl_strengthen_pact_succubus : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo
        ({
            SPELL_WARLOCK_SUCCUBUS_PACT,
            SPELL_WARLOCK_SUMMON_SUCCUBUS
        });
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();

        caster->CastSpell(nullptr, SPELL_WARLOCK_SUCCUBUS_PACT, TRIGGERED_FULL_MASK);
        caster->CastSpell(nullptr, SPELL_WARLOCK_SUMMON_SUCCUBUS, TRIGGERED_FULL_MASK);
    }

    void Register() override
    {
        OnEffectHit += SpellEffectFn(spell_warl_strengthen_pact_succubus::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 366325 - Strengthen Pact - Incubus
class spell_warl_strengthen_pact_incubus : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo
        ({
            SPELL_WARLOCK_INCUBUS_PACT,
            SPELL_WARLOCK_SUMMON_INCUBUS
        });
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();

        caster->CastSpell(nullptr, SPELL_WARLOCK_INCUBUS_PACT, TRIGGERED_FULL_MASK);
        caster->CastSpell(nullptr, SPELL_WARLOCK_SUMMON_INCUBUS, TRIGGERED_FULL_MASK);
    }

    void Register() override
    {
        OnEffectHit += SpellEffectFn(spell_warl_strengthen_pact_incubus::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 366222 - Summon Sayaad
class spell_warl_summon_sayaad : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo
        ({
            SPELL_WARLOCK_SUMMON_SUCCUBUS,
            SPELL_WARLOCK_SUMMON_INCUBUS
        });
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        GetCaster()->CastSpell(nullptr, roll_chance(50) ? SPELL_WARLOCK_SUMMON_SUCCUBUS : SPELL_WARLOCK_SUMMON_INCUBUS, TRIGGERED_FULL_MASK);
    }

    void Register() override
    {
        OnEffectHit += SpellEffectFn(spell_warl_summon_sayaad::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 37377 - Shadowflame
// 39437 - Shadowflame Hellfire and RoF
template <uint32 Trigger>
class spell_warl_t4_2p_bonus : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ Trigger });
    }

    void HandleProc(AuraEffect* aurEff, ProcEventInfo& eventInfo)
    {
        PreventDefaultAction();
        Unit* caster = eventInfo.GetActor();
        caster->CastSpell(caster, Trigger, aurEff);
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_warl_t4_2p_bonus::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 316099 - Unstable Affliction
class spell_warl_unstable_affliction : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARLOCK_UNSTABLE_AFFLICTION_DAMAGE, SPELL_WARLOCK_UNSTABLE_AFFLICTION_ENERGIZE });
    }

    void HandleDispel(DispelInfo const* dispelInfo) const
    {
        Unit* caster = GetCaster();
        if (!caster)
            return;

        AuraEffect const* removedEffect = GetEffect(EFFECT_1);
        if (!removedEffect)
            return;

        SpellEffectValue damage = GetEffectInfo(EFFECT_0).CalcValue(caster, nullptr, GetUnitOwner()) / 100.0 * *removedEffect->CalculateEstimatedAmount(caster, removedEffect->GetAmount());
        caster->CastSpell(dispelInfo->GetDispeller(), SPELL_WARLOCK_UNSTABLE_AFFLICTION_DAMAGE, CastSpellExtraArgs()
            .AddSpellMod(SPELLVALUE_BASE_POINT0, damage)
            .SetTriggerFlags(TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR));
    }

    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/) const
    {
        if (GetTargetApplication()->GetRemoveMode() != AURA_REMOVE_BY_DEATH)
            return;

        GetCaster()->CastSpell(GetCaster(), SPELL_WARLOCK_UNSTABLE_AFFLICTION_ENERGIZE, true);
    }

    void Register() override
    {
        AfterDispel += AuraDispelFn(spell_warl_unstable_affliction::HandleDispel);
        OnEffectRemove += AuraEffectRemoveFn(spell_warl_unstable_affliction::HandleRemove, EFFECT_1, SPELL_AURA_PERIODIC_DAMAGE, AURA_EFFECT_HANDLE_REAL);
    }
};

// 278350 - Vile Taint
class spell_warl_vile_taint : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARLOCK_AGONY, SPELL_WARLOCK_CURSE_OF_EXHAUSTION, SPELL_WARLOCK_VILE_TAINT_DAMAGE });
    }

    void HandleScriptEffect(SpellEffIndex /*effIndex*/) const
    {
        Unit* caster = GetCaster();
        CastSpellTargetArg target = GetHitUnit();

        CastSpellExtraArgs args;
        args.SetTriggerFlags(TRIGGERED_IGNORE_GCD | TRIGGERED_IGNORE_POWER_COST
            | TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR);
        args.SetTriggeringSpell(GetSpell());

        caster->CastSpell(target, SPELL_WARLOCK_AGONY, args);
        caster->CastSpell(target, SPELL_WARLOCK_CURSE_OF_EXHAUSTION, args);
        caster->CastSpell(target, SPELL_WARLOCK_VILE_TAINT_DAMAGE, args);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_warl_vile_taint::HandleScriptEffect, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// Called by 980 - Agony
// 453034 - Volatile Agony
class spell_warl_volatile_agony : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARLOCK_VOLATILE_AGONY_TALENT, SPELL_WARLOCK_VOLATILE_AGONY_DAMAGE });
    }

    void TriggerExplosion() const
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();

        if (AuraEffect const* volatileAgony = caster->GetAuraEffect(SPELL_WARLOCK_VOLATILE_AGONY_TALENT, EFFECT_0))
        {
            if (Aura const* agonyAura = target->GetAura(GetSpellInfo()->Id, caster->GetGUID()))
            {
                FloatSeconds maxAgonyDuration(volatileAgony->GetAmount());
                if (Milliseconds(agonyAura->GetDuration()) <= maxAgonyDuration)
                    caster->CastSpell(target, SPELL_WARLOCK_VOLATILE_AGONY_DAMAGE, CastSpellExtraArgs()
                        .SetTriggerFlags(TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR)
                        .SetTriggeringSpell(GetSpell()));
            }
        }
    }

    void Register() override
    {
        OnHit += SpellHitFn(spell_warl_volatile_agony::TriggerExplosion);
    }
};

namespace AfflictionTierSet
{
    static constexpr uint32 FourPiece = 1296569;
    static constexpr uint32 UnstableEmpowerment = 1305774;
}

// 1259790 - Unstable Affliction
// Affliction 12.1 class set 4-piece (1296569): Unstable Empowerment (1305774) holds one stack per Unstable Affliction
// stack the warlock has on its enemies, up to the buff's maximum. A stack Seed of Corruption applied deals the
// 4-piece's effect 0 percent of a regular stack's damage.
class spell_warl_unstable_affliction_tier_set : public AuraScript
{
public:
    void AddSeedStack() { ++_seedStacks; }

private:
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { AfflictionTierSet::FourPiece, EFFECT_0 } })
            && ValidateSpellInfo({ AfflictionTierSet::UnstableEmpowerment });
    }

    static void UpdateEmpowerment(Unit* caster, Aura const* removing)
    {
        if (!caster->HasAura(AfflictionTierSet::FourPiece))
            return;

        uint32 stacks = 0;
        for (auto const& [guid, ref] : caster->GetCombatManager().GetPvECombatRefs())
            if (Unit* enemy = ref->GetOther(caster))
                if (Aura const* ua = enemy->GetAura(SPELL_WARLOCK_UNSTABLE_AFFLICTION, caster->GetGUID()); ua && ua != removing && !ua->IsRemoved())
                    stacks += ua->GetStackAmount();

        uint32 const maxStacks = sSpellMgr->AssertSpellInfo(AfflictionTierSet::UnstableEmpowerment, DIFFICULTY_NONE)->StackAmount;
        stacks = std::min(stacks, std::max<uint32>(maxStacks, 1));
        Aura* empowerment = caster->GetAura(AfflictionTierSet::UnstableEmpowerment);
        uint32 const before = empowerment ? empowerment->GetStackAmount() : 0;
        if (stacks == before)
            return;

        if (!stacks)
            caster->RemoveAurasDueToSpell(AfflictionTierSet::UnstableEmpowerment);
        else
        {
            if (!empowerment)
            {
                caster->CastSpell(caster, AfflictionTierSet::UnstableEmpowerment, CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK });
                empowerment = caster->GetAura(AfflictionTierSet::UnstableEmpowerment);
            }
            if (empowerment)
                empowerment->SetStackAmount(uint8(stacks));
        }
        TC_LOG_INFO("spells.cast", "TierSet: Affliction 4pc {} Unstable Empowerment {} -> {} stacks", caster->GetName(), before, stacks);
    }

    void AfterApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/) const
    {
        if (Unit* caster = GetCaster())
            UpdateEmpowerment(caster, nullptr);
    }

    void AfterRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/) const
    {
        if (Unit* caster = GetCaster())
            UpdateEmpowerment(caster, GetAura());
    }

    void OnPeriodic(AuraEffect const* /*aurEff*/) const
    {
        if (Unit* caster = GetCaster())
            UpdateEmpowerment(caster, nullptr);
    }

    void CalcSeedEffectiveness(AuraEffect const* /*aurEff*/, Unit* /*victim*/, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
    {
        uint8 const stacks = GetStackAmount();
        if (!_seedStacks || !stacks)
            return;
        Unit* caster = GetCaster();
        AuraEffect const* fourPiece = caster ? caster->GetAuraEffect(AfflictionTierSet::FourPiece, EFFECT_0) : nullptr;
        float const seedPct = fourPiece ? fourPiece->GetAmountAsInt() / 100.0f : 1.0f;
        uint32 const seed = std::min<uint32>(_seedStacks, stacks);
        pctMod *= (float(stacks - seed) + float(seed) * seedPct) / float(stacks);
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_warl_unstable_affliction_tier_set::AfterApply, EFFECT_1, SPELL_AURA_PERIODIC_DAMAGE, AURA_EFFECT_HANDLE_REAL_OR_REAPPLY_MASK);
        AfterEffectRemove += AuraEffectRemoveFn(spell_warl_unstable_affliction_tier_set::AfterRemove, EFFECT_1, SPELL_AURA_PERIODIC_DAMAGE, AURA_EFFECT_HANDLE_REAL);
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_warl_unstable_affliction_tier_set::OnPeriodic, EFFECT_1, SPELL_AURA_PERIODIC_DAMAGE);
        DoEffectCalcDamageAndHealing += AuraEffectCalcDamageFn(spell_warl_unstable_affliction_tier_set::CalcSeedEffectiveness, EFFECT_1, SPELL_AURA_PERIODIC_DAMAGE);
    }

    uint32 _seedStacks = 0;
};

// 27243 - Seed of Corruption
// Affliction 12.1 class set 4-piece (1296569): the seed also applies Unstable Affliction to its target, a stack that deals
// the 4-piece's effect 0 percent.
class spell_warl_seed_of_corruption_tier_set : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ AfflictionTierSet::FourPiece, SPELL_WARLOCK_UNSTABLE_AFFLICTION });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(AfflictionTierSet::FourPiece);
    }

    void HandleAfterHit() const
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        if (!target || target != GetExplTargetUnit() || !caster->HasSpell(SPELL_WARLOCK_UNSTABLE_AFFLICTION))
            return;

        caster->CastSpell(target, SPELL_WARLOCK_UNSTABLE_AFFLICTION, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringSpell = GetSpell()
        });
        if (Aura* ua = target->GetAura(SPELL_WARLOCK_UNSTABLE_AFFLICTION, caster->GetGUID()))
            if (spell_warl_unstable_affliction_tier_set* script = ua->GetScript<spell_warl_unstable_affliction_tier_set>())
            {
                script->AddSeedStack();
                TC_LOG_INFO("spells.cast", "TierSet: Affliction 4pc {} Seed of Corruption applied Unstable Affliction to '{}' ({} stacks)",
                    caster->GetName(), target->GetName(), uint32(ua->GetStackAmount()));
            }
    }

    void Register() override
    {
        AfterHit += SpellHitFn(spell_warl_seed_of_corruption_tier_set::HandleAfterHit);
    }
};

// The Hellcaller hero tree: Wither 445474 stacks, their collapse into Blackened Soul 445736, Malevolence 442726 and the talents that
// feed them. Wither's periodic damage carries SuppressPointsStacking, so its stack count changes only the collapse, not the ticks.
namespace Hellcaller
{
    static constexpr uint32 BlackenedSoulTalent = 440043;
    static constexpr uint32 BlackenedSoulCollapse = 445731;
    static constexpr uint32 BlackenedSoulDamage = 445736;
    static constexpr uint32 MalevolenceTalent = 430014;
    static constexpr uint32 MalevolenceBuff = 442726;
    static constexpr uint32 MalevolenceDamage = 446285;
    static constexpr uint32 SeedsOfTheirDemise = 440055;
    static constexpr uint32 MarkOfXavius = 440046;

    // "Each time Wither gains a stack it has a chance to collapse": the chance is not in the spell data (440043 EFFECT_1/2 hold the Seeds
    // of Their Demise values); SimulationCraft's warlock module uses 23%.
    static constexpr uint32 BlackenedSoulCollapseChance = 23;

    // Seeds of Their Demise 440055: "After Wither reaches $s1 stacks or when its host reaches $s2% health" (EFFECT_0 8, EFFECT_1 20).
    bool SeedsCollapse(Unit const* caster, Unit const* host, Aura const* wither)
    {
        AuraEffect const* stacks = caster->GetAuraEffect(SeedsOfTheirDemise, EFFECT_0);
        AuraEffect const* health = caster->GetAuraEffect(SeedsOfTheirDemise, EFFECT_1);
        if (!stacks || !health)
            return false;
        return wither->GetStackAmount() >= stacks->GetAmountAsInt()
            || (wither->GetStackAmount() > 1 && host->GetHealthPct() <= float(health->GetAmount()));
    }

    // The collapse consumes a Wither stack every second (445731's 1 s period) until one stack remains; 445731 is kept until then.
    void StartCollapse(Unit* caster, Unit* host, Aura const* wither, char const* why)
    {
        if (host->HasAura(BlackenedSoulCollapse, caster->GetGUID()))
            return;
        caster->CastSpell(host, BlackenedSoulCollapse, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .SpellValueOverrides = { { SPELLVALUE_DURATION, int32(wither->GetStackAmount()) * 1000 + 1000 } }
        });
        TC_LOG_INFO("spells.cast", "Hellcaller: {} Wither collapse on '{}' at {} stacks ({}): 445731 {}", caster->GetName(), host->GetName(),
            uint32(wither->GetStackAmount()), why, host->HasAura(BlackenedSoulCollapse, caster->GetGUID()) ? "applied" : "missing");
    }

    // A Wither stack gain on `host`: Blackened Soul 440043 ("casting Unstable Affliction increase its stack count by $s1", one more
    // while Malevolence 442726 is up, its 430014 EFFECT_1) or Malevolence's cast (430014 EFFECT_0, Alzzin's Iniquity 1266803 adding to
    // it by label). A gain starts the collapse when Seeds of Their Demise's condition holds, otherwise a non-Malevolence gain rolls
    // Blackened Soul's chance.
    void GainWitherStacks(Unit* caster, Unit* host, bool malevolence)
    {
        Aura* wither = host->GetAura(SPELL_WARLOCK_WITHER_PERIODIC, caster->GetGUID());
        if (!wither)
            return;
        SpellInfo const* talent = sSpellMgr->AssertSpellInfo(MalevolenceTalent, DIFFICULTY_NONE);
        int32 gain = 1;
        if (malevolence)
            gain = int32(caster->ApplyEffectModifiers(talent, EFFECT_0, talent->GetEffect(EFFECT_0).CalcValue(caster)));
        else if (caster->HasAura(MalevolenceBuff))
            gain += int32(caster->ApplyEffectModifiers(talent, EFFECT_1, talent->GetEffect(EFFECT_1).CalcValue(caster)));
        uint32 const before = wither->GetStackAmount();
        uint32 const after = std::min<uint32>(before + std::max(gain, 1), std::max<uint32>(wither->CalcMaxStackAmount(), 1));
        wither->SetStackAmount(uint8(after));
        TC_LOG_DEBUG("spells.cast", "Hellcaller: {} Wither on '{}' {} -> {} stacks ({})", caster->GetName(), host->GetName(), before, after,
            malevolence ? "Malevolence" : "Unstable Affliction");
        if (SeedsCollapse(caster, host, wither))
            StartCollapse(caster, host, wither, "Seeds of Their Demise");
        else if (!malevolence && caster->HasAura(BlackenedSoulTalent) && roll_chance(float(BlackenedSoulCollapseChance)))
            StartCollapse(caster, host, wither, "Blackened Soul");
    }
}

// 1259790 - Unstable Affliction: Blackened Soul 440043's Wither stack on the target.
class spell_warl_blackened_soul_unstable_affliction : public SpellScript
{
    bool Load() override
    {
        return GetCaster()->HasAura(Hellcaller::BlackenedSoulTalent);
    }

    void HandleHit() const
    {
        if (Unit* target = GetHitUnit())
            Hellcaller::GainWitherStacks(GetCaster(), target, false);
    }

    void Register() override
    {
        AfterHit += SpellHitFn(spell_warl_blackened_soul_unstable_affliction::HandleHit);
    }
};

// 445468 - Wither: a refreshed Wither keeps its stack count (the aura's own refresh would add one).
class spell_warl_wither_refresh : public SpellScript
{
    void BeforeHitTarget(SpellMissInfo /*missInfo*/)
    {
        _stacks = 0;
        if (Unit* target = GetHitUnit())
            if (Aura const* wither = target->GetAura(SPELL_WARLOCK_WITHER_PERIODIC, GetCaster()->GetGUID()))
                _stacks = wither->GetStackAmount();
    }

    void AfterHitTarget() const
    {
        if (!_stacks)
            return;
        if (Unit* target = GetHitUnit())
            if (Aura* wither = target->GetAura(SPELL_WARLOCK_WITHER_PERIODIC, GetCaster()->GetGUID()))
                if (wither->GetStackAmount() != _stacks)
                    wither->SetStackAmount(_stacks);
    }

    void Register() override
    {
        BeforeHit += BeforeSpellHitFn(spell_warl_wither_refresh::BeforeHitTarget);
        AfterHit += SpellHitFn(spell_warl_wither_refresh::AfterHitTarget);
    }

    uint8 _stacks = 0;
};

// 445474 - Wither: Seeds of Their Demise 440055 checks its collapse condition on every tick (the host's health falls without a stack gain).
class spell_warl_wither_seeds_of_their_demise : public AuraScript
{
    void HandleTick(AuraEffect const* /*aurEff*/) const
    {
        Unit* caster = GetCaster();
        if (!caster || !caster->HasAura(Hellcaller::SeedsOfTheirDemise))
            return;
        if (Hellcaller::SeedsCollapse(caster, GetTarget(), GetAura()))
            Hellcaller::StartCollapse(caster, GetTarget(), GetAura(), "Seeds of Their Demise tick");
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_warl_wither_seeds_of_their_demise::HandleTick, EFFECT_0, SPELL_AURA_PERIODIC_DAMAGE);
    }
};

// 445731 - Blackened Soul (the collapse): every second one of the caster's Wither stacks becomes Blackened Soul 445736 on the host,
// until one stack remains or Wither is gone.
class spell_warl_blackened_soul_collapse : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ Hellcaller::BlackenedSoulDamage, SPELL_WARLOCK_WITHER_PERIODIC });
    }

    void HandleTick(AuraEffect const* aurEff)
    {
        PreventDefaultAction();
        Unit* caster = GetCaster();
        Unit* host = GetTarget();
        Aura* wither = caster ? host->GetAura(SPELL_WARLOCK_WITHER_PERIODIC, caster->GetGUID()) : nullptr;
        if (!wither || wither->GetStackAmount() <= 1)
        {
            Remove();
            return;
        }
        wither->SetStackAmount(wither->GetStackAmount() - 1);
        caster->CastSpell(host, Hellcaller::BlackenedSoulDamage, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringAura = aurEff,
            .CustomArg = int32(wither->GetStackAmount())
        });
        if (wither->GetStackAmount() <= 1)
            Remove();
        else
            RefreshDuration();
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_warl_blackened_soul_collapse::HandleTick, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL);
    }
};

// 445736 - Blackened Soul: Mark of Xavius 440046 "Blackened Soul deals $s3% increased damage per stack of Wither" (EFFECT_2, the
// stacks left after this collapse step).
class spell_warl_blackened_soul_damage : public SpellScript
{
    void HandleMarkOfXavius(SpellEffectInfo const& /*effInfo*/, Unit const* /*victim*/, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
    {
        AuraEffect const* mark = GetCaster()->GetAuraEffect(Hellcaller::MarkOfXavius, EFFECT_2);
        int32 const* stacks = std::any_cast<int32>(&GetSpell()->m_customArg);
        if (mark && stacks)
            AddPct(pctMod, mark->GetAmount() * *stacks);
    }

    void Register() override
    {
        CalcDamage += SpellCalcDamageFn(spell_warl_blackened_soul_damage::HandleMarkOfXavius);
    }
};

// 442726 - Malevolence: "causing enemies suffering from your Wither to take $446285s1 Shadowflame damage and increase its stack count
// by $430014s1". A Devil Fruit grant (triggered) is the buff alone.
class spell_warl_malevolence : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ Hellcaller::MalevolenceDamage })
            && ValidateSpellEffect({ { Hellcaller::MalevolenceTalent, EFFECT_1 } });
    }

    void HandleAfterCast() const
    {
        if (GetSpell()->IsTriggered())
            return;
        Unit* caster = GetCaster();
        std::vector<Unit*> hosts;
        for (auto const& [guid, ref] : caster->GetCombatManager().GetPvECombatRefs())
        {
            Unit* enemy = ref->GetOther(caster);
            if (enemy->IsAlive() && enemy->HasAura(SPELL_WARLOCK_WITHER_PERIODIC, caster->GetGUID()))
                hosts.push_back(enemy);
        }
        if (Unit* victim = caster->GetVictim())
            if (victim->IsAlive() && victim->HasAura(SPELL_WARLOCK_WITHER_PERIODIC, caster->GetGUID())
                && std::find(hosts.begin(), hosts.end(), victim) == hosts.end())
                hosts.push_back(victim);
        for (Unit* host : hosts)
        {
            Hellcaller::GainWitherStacks(caster, host, true);
            caster->CastSpell(host, Hellcaller::MalevolenceDamage, CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK, .TriggeringSpell = GetSpell() });
        }
        TC_LOG_INFO("spells.cast", "Hellcaller: {} Malevolence on {} Wither host(s)", caster->GetName(), uint32(hosts.size()));
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_warl_malevolence::HandleAfterCast);
    }
};

// 1266805 - Devil Fruit: "Periodic damage dealt by Wither has a chance to grant Malevolence for $s1 sec" (SpellProcsPerMinute 57); a
// running Malevolence is extended.
class spell_warl_devil_fruit : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ Hellcaller::MalevolenceBuff });
    }

    bool CheckProc(ProcEventInfo& eventInfo) const
    {
        SpellInfo const* spell = eventInfo.GetSpellInfo();
        return spell && spell->Id == SPELL_WARLOCK_WITHER_PERIODIC;
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo& /*eventInfo*/) const
    {
        Unit* caster = GetTarget();
        int32 const ms = aurEff->GetAmountAsInt() * IN_MILLISECONDS;
        if (Aura* malevolence = caster->GetAura(Hellcaller::MalevolenceBuff))
        {
            malevolence->SetMaxDuration(malevolence->GetDuration() + ms);
            malevolence->SetDuration(malevolence->GetDuration() + ms);
        }
        else
            caster->CastSpell(caster, Hellcaller::MalevolenceBuff, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_FULL_MASK,
                .SpellValueOverrides = { { SPELLVALUE_DURATION, ms } }
            });
        Aura const* malevolence = caster->GetAura(Hellcaller::MalevolenceBuff);
        TC_LOG_INFO("spells.cast", "Hellcaller: {} Devil Fruit grants Malevolence ({} ms left)", caster->GetName(), malevolence ? malevolence->GetDuration() : 0);
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_warl_devil_fruit::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_warl_devil_fruit::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

void AddSC_warlock_spell_scripts()
{
    RegisterSpellScript(spell_warl_absolute_corruption);
    RegisterSpellScript(spell_warl_backdraft);
    RegisterSpellScript(spell_warl_banish);
    RegisterSpellScript(spell_warl_bilescourge_bombers);
    RegisterAreaTriggerAI(at_warl_bilescourge_bombers);
    RegisterSpellAndAuraScriptPair(spell_warl_burning_rush, spell_warl_burning_rush_aura);
    RegisterSpellScript(spell_warl_cataclysm);
    RegisterSpellScript(spell_warl_channel_demonfire_activator);
    RegisterSpellScript(spell_warl_channel_demonfire_periodic);
    RegisterSpellScript(spell_warl_channel_demonfire_selector);
    RegisterSpellScript(spell_warl_chaos_bolt);
    RegisterSpellScript(spell_warl_conflagrate);
    RegisterSpellScript(spell_warl_create_healthstone);
    RegisterSpellScript(spell_warl_cull_the_weak);
    RegisterSpellScript(spell_warl_cunning_cruelty);
    RegisterSpellScript(spell_warl_dark_pact);
    RegisterSpellScript(spell_warl_deaths_embrace);
    RegisterSpellScript(spell_warl_deaths_embrace_dots);
    RegisterSpellScript(spell_warl_deaths_embrace_drain_life);
    RegisterSpellScript(spell_warl_demonbolt);
    RegisterSpellScript(spell_warl_hand_of_guldan);
    RegisterSpellScript(spell_warl_hand_of_guldan_damage);
    RegisterSpellScript(spell_warl_call_dreadstalkers);
    RegisterCreatureAI(npc_warl_wild_imp);
    RegisterCreatureAI(npc_warl_dreadstalker);
    RegisterCreatureAI(npc_warl_demonic_tyrant);
    RegisterSpellScript(spell_warl_summon_demonic_tyrant);
    RegisterCreatureAI(npc_warl_overlord);
    RegisterCreatureAI(npc_warl_mother_of_chaos);
    RegisterCreatureAI(npc_warl_pit_lord);
    RegisterCreatureAI(npc_warl_gloomhound);
    RegisterCreatureAI(npc_warl_imp_lord);
    RegisterSpellScript(spell_warl_demonic_oculi);
    RegisterSpellScript(spell_warl_blighted_maw);
    RegisterCreatureAI(npc_warl_antoran_jailer);
    RegisterCreatureAI(npc_warl_antoran_inquisitor);
    RegisterCreatureAI(npc_warl_lady_sacrolash);
    RegisterCreatureAI(npc_warl_grand_warlock_alythess);
    RegisterSpellScript(spell_warl_soul_barrage);
    RegisterSpellScript(spell_warl_eye_explosion);
    RegisterSpellScript(spell_warl_dreadbite);
    RegisterSpellScript(spell_warl_diabolic_ritual_stage);
    RegisterSpellScript(spell_warl_ruination);
    RegisterSpellScript(spell_warl_infernal_bolt);
    RegisterSpellScript(spell_warl_wicked_cleave);
    RegisterSpellScript(spell_warl_diabolist_demon_damage);
    RegisterSpellScript(spell_warl_chaos_salvo);
    RegisterSpellScript(spell_warl_fel_firebolt);
    RegisterSpellScript(spell_warl_power_siphon);
    RegisterSpellScript(spell_warl_implosion);
    RegisterSpellScript(spell_warl_implosion_damage);
    RegisterSpellScript(spell_warl_isolated_implosion);
    RegisterSpellScript(spell_warl_demonic_circle_summon);
    RegisterSpellScript(spell_warl_demonic_circle_teleport);
    RegisterSpellScript(spell_warl_devour_magic);
    RegisterSpellScript(spell_warl_doom);
    RegisterSpellScript(spell_warl_drain_soul);
    RegisterSpellScript(spell_warl_haunt);
    RegisterSpellScript(spell_warl_health_funnel);
    RegisterSpellScript(spell_warl_healthstone_heal);
    RegisterSpellScript(spell_warl_immolate);
    RegisterSpellScript(spell_warl_perpetual_unstability);
    RegisterSpellScript(spell_warl_pyrogenics);
    RegisterSpellScript(spell_warl_rain_of_fire);
    RegisterSpellScript(spell_warl_random_sayaad);
    RegisterSpellScript(spell_warl_roaring_blaze);
    RegisterSpellScript(spell_warl_sayaad_precast_disorientation);
    RegisterSpellScript(spell_warl_seduction);
    RegisterSpellScript(spell_warl_seed_of_corruption);
    RegisterSpellAndAuraScriptPair(spell_warl_seed_of_corruption_dummy, spell_warl_seed_of_corruption_dummy_aura);
    RegisterSpellScript(spell_warl_seed_of_corruption_generic);
    RegisterSpellScript(spell_warl_shadowburn);
    RegisterSpellScript(spell_warl_shadowburn_aura);
    RegisterSpellScript(spell_warl_shadow_bolt);
    RegisterSpellScript(spell_warl_shadow_invocation);
    RegisterSpellScript(spell_warl_shard_instability);
    RegisterSpellScript(spell_warl_siphon_life);
    RegisterSpellScript(spell_warl_soul_fire);
    RegisterSpellScript(spell_warl_soul_link);
    RegisterSpellScript(spell_warl_grimoire_of_sacrifice_soul_link);
    RegisterSpellScript(spell_warl_soul_swap);
    RegisterSpellScript(spell_warl_soul_swap_dot_marker);
    RegisterSpellScript(spell_warl_soul_swap_exhale);
    RegisterSpellScript(spell_warl_soul_swap_override);
    RegisterSpellScript(spell_warl_soulshatter);
    RegisterSpellScript(spell_warl_strengthen_pact_incubus);
    RegisterSpellScript(spell_warl_strengthen_pact_succubus);
    RegisterSpellScript(spell_warl_summon_sayaad);
    RegisterSpellScriptWithArgs(spell_warl_t4_2p_bonus<SPELL_WARLOCK_FLAMESHADOW>, "spell_warl_t4_2p_bonus_shadow");
    RegisterSpellScriptWithArgs(spell_warl_t4_2p_bonus<SPELL_WARLOCK_SHADOWFLAME>, "spell_warl_t4_2p_bonus_fire");
    RegisterSpellScript(spell_warl_unstable_affliction);
    RegisterSpellScript(spell_warl_summon_darkglare_malefic_grasp);
    RegisterSpellScript(spell_warl_summon_darkglare_afflicted);
    RegisterSpellScript(spell_warl_vile_taint);
    RegisterSpellScript(spell_warl_volatile_agony);
    RegisterSpellScript(spell_warl_agony_soul_shard);
    RegisterSpellAndAuraScriptPair(spell_warl_agony_stacks, spell_warl_agony_stacks_aura);
    RegisterSpellScript(spell_warl_corruption_nightfall);
    RegisterSpellScript(spell_warl_haunt_sataiels_volition);
    RegisterSpellScript(spell_warl_unstable_affliction_succulent_soul);
    RegisterSpellScript(spell_warl_unstable_affliction_tier_set);
    RegisterSpellScript(spell_warl_seed_of_corruption_tier_set);
    RegisterSpellScript(spell_warl_soul_anathema);
    RegisterSpellScript(spell_warl_demoniacs_fervor);
    RegisterSpellScript(spell_warl_wicked_reaping_channel);
    RegisterSpellScript(spell_warl_dark_harvest_damage);
    RegisterSpellScript(spell_warl_blackened_soul_unstable_affliction);
    RegisterSpellScript(spell_warl_wither_refresh);
    RegisterSpellScript(spell_warl_wither_seeds_of_their_demise);
    RegisterSpellScript(spell_warl_blackened_soul_collapse);
    RegisterSpellScript(spell_warl_blackened_soul_damage);
    RegisterSpellScript(spell_warl_malevolence);
    RegisterSpellScript(spell_warl_devil_fruit);
    RegisterCreatureAI(npc_warl_desperate_soul);
}
