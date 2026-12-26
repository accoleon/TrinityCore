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
 * Scripts for spells with SPELLFAMILY_MAGE and SPELLFAMILY_GENERIC spells used by mage players.
 * Ordered alphabetically using scriptname.
 * Scriptnames of files in this file should be prefixed with "spell_mage_".
 */

#include "AreaTrigger.h"
#include "AreaTriggerAI.h"
#include "BotAI.h"
#include "BotCombatMetrics.h"
#include "BotEventLog.h"
#include "CellImpl.h"
#include "DB2Stores.h"
#include "G3DPosition.hpp"
#include "GameTime.h"
#include "GridNotifiers.h"
#include "GridNotifiersImpl.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "RefractionRules.h"
#include "ScriptMgr.h"
#include "Spell.h"
#include "SpellAuraEffects.h"
#include "SpellDamageRules.h"
#include "SpellHistory.h"
#include "SpellMgr.h"
#include "SpellScript.h"
#include "TaskScheduler.h"
#include "TemporarySummon.h"
#include "WorldSession.h"
#include <array>
#include <mutex>
#include <unordered_map>

enum MageSpells
{
    SPELL_MAGE_ENERGIZED_BARRIERS                = 386828,
    SPELL_MAGE_AETHER_ATTUNEMENT                 = 453600,
    SPELL_MAGE_AMPLIFIED_REFRACTION              = 1309793,
    SPELL_MAGE_MIRROR_IMAGE                      = 55342,
    SPELL_MAGE_MIRROR_IMAGE_SUMMON               = 321686,
    SPELL_MAGE_REABSORPTION                      = 382820,
    SPELL_MAGE_REABSORPTION_HEAL                 = 382998,
    SPELL_MAGE_REDUPLICATION                     = 382569,
    SPELL_MAGE_REFRACTION                        = 1309786,
    SPELL_MAGE_REFRACTION_DISPLAY                = 1309787,
    SPELL_MAGE_REFRACTIVE_IMAGES                 = 1309497,
    SPELL_MAGE_AETHER_ATTUNEMENT_TALENT          = 1243307,
    SPELL_MAGE_ALEXSTRASZAS_FURY                 = 235870,
    SPELL_MAGE_ALTER_TIME_AURA                   = 110909,
    SPELL_MAGE_ALTER_TIME_VISUAL                 = 347402,
    SPELL_MAGE_ARCANE_ALTER_TIME_AURA            = 342246,
    SPELL_MAGE_ARCANE_BARRAGE_ENERGIZE           = 321529,
    SPELL_MAGE_ARCANE_BARRAGE_R3                 = 321526,
    SPELL_MAGE_ARCANE_BARRAGE                    = 44425,
    SPELL_MAGE_ARCANE_BLAST                      = 30451,
    SPELL_MAGE_ARCANE_CHARGE                     = 36032,
    SPELL_MAGE_ARCANE_CHARGE_PASSIVE             = 190427,
    SPELL_MAGE_ARCANE_EXPLOSION                  = 1449,
    SPELL_MAGE_ARCANE_MAGE                       = 137021,
    SPELL_MAGE_ARCANE_MISSILES                   = 5143,
    SPELL_MAGE_ARCANE_MISSILES_DAMAGE            = 7268,
    SPELL_MAGE_ARCANE_ORB                        = 153626,
    SPELL_MAGE_ARCANE_ORB_DAMAGE                 = 153640,
    SPELL_MAGE_ARCANE_SALVO                      = 1242974,
    SPELL_MAGE_ARCANE_SALVO_GRANTS               = 1243557,
    SPELL_MAGE_INTUITION_TALENT                  = 1223798,
    SPELL_MAGE_INTUITION_BUFF                    = 1223797,
    SPELL_MAGE_OVERFLOWING_ENERGY_BUFF           = 394195,
    SPELL_MAGE_FIREBALL_OVERFLOWING              = 133,
    SPELL_MAGE_ARCANE_SOUL                       = 451038,
    SPELL_MAGE_GLORIOUS_INCANDESCENCE            = 449394,
    SPELL_MAGE_METEORITE_DAMAGE                  = 449569,
    SPELL_MAGE_ORB_BARRAGE                       = 384858,
    SPELL_MAGE_PRISMATIC_BOLT                    = 1295924,
    SPELL_MAGE_PRISMATIC_BOLT_CHANCE             = 1295946,
    SPELL_MAGE_PRISMATIC_BOLT_OVERRIDE           = 1295942,
    SPELL_MAGE_PRISMATIC_BOLT_TALENT             = 1295923,
    SPELL_MAGE_BLAZING_BARRIER_TRIGGER           = 235314,
    SPELL_MAGE_BLINK                             = 1953,
    SPELL_MAGE_BLIZZARD_DAMAGE                   = 190357,
    SPELL_MAGE_BLIZZARD_SLOW                     = 12486,
    SPELL_MAGE_CAUTERIZE_DOT                     = 87023,
    SPELL_MAGE_CAUTERIZED                        = 87024,
    SPELL_MAGE_CHILLED                           = 205708,
    SPELL_MAGE_CLEARCASTING_BUFF                 = 263725,
    SPELL_MAGE_COMET_STORM_DAMAGE                = 153596,
    SPELL_MAGE_COMET_STORM_VISUAL                = 228601,
    SPELL_MAGE_COMET_STORM_OVERRIDE              = 1247778,
    SPELL_MAGE_RAY_OF_FROST                      = 205021,
    SPELL_MAGE_CONE_OF_COLD                      = 120,
    SPELL_MAGE_CONE_OF_COLD_SLOW                 = 212792,
    SPELL_MAGE_CONJURE_REFRESHMENT               = 116136,
    SPELL_MAGE_CONJURE_REFRESHMENT_TABLE         = 167145,
    SPELL_MAGE_DRAGONS_BREATH                    = 31661,
    SPELL_MAGE_DRAGONHAWK_FORM                   = 32818,
    SPELL_MAGE_ETHEREAL_BLINK                    = 410939,
    SPELL_MAGE_EVERWARM_SOCKS                    = 320913,
    SPELL_MAGE_FEEL_THE_BURN                     = 383391,
    SPELL_MAGE_FIERY_RUSH_AURA                   = 383637,
    SPELL_MAGE_FINGERS_OF_FROST                  = 44544,
    SPELL_MAGE_FIRE_BLAST                        = 108853,
    SPELL_MAGE_FIREBALL                          = 133,
    SPELL_MAGE_FIRESTARTER                       = 205026,
    SPELL_MAGE_FLAMESTRIKE                       = 2120,
    SPELL_MAGE_FLAME_PATCH_AREATRIGGER           = 205470,
    SPELL_MAGE_FLAME_PATCH_DAMAGE                = 205472,
    SPELL_MAGE_FLAME_PATCH_TALENT                = 205037,
    SPELL_MAGE_FLURRY_DAMAGE                     = 228596,
    SPELL_MAGE_FRENETIC_SPEED                    = 236060,
    SPELL_MAGE_FROST_NOVA                        = 122,
    SPELL_MAGE_GIRAFFE_FORM                      = 32816,
    SPELL_MAGE_HEAT_SHIMMER                      = 458964,
    SPELL_MAGE_HEATING_UP                        = 48107,
    SPELL_MAGE_HOT_STREAK                        = 48108,
    SPELL_MAGE_ICE_BARRIER                       = 11426,
    SPELL_MAGE_ICE_BLOCK                         = 45438,
    SPELL_MAGE_IGNITE                            = 12654,
    SPELL_MAGE_IGNITION_BURST                    = 1217359,
    SPELL_MAGE_SLOW_BURN                         = 383967,
    SPELL_MAGE_IMPROVED_SCORCH                   = 383608,
    SPELL_MAGE_INCANTERS_FLOW                    = 116267,
    SPELL_MAGE_LIVING_BOMB_EXPLOSION             = 44461,
    SPELL_MAGE_LIVING_BOMB_PERIODIC              = 217694,
    SPELL_MAGE_MANA_SURGE                        = 37445,
    SPELL_MAGE_MASTER_OF_TIME                    = 342249,
    SPELL_MAGE_METEOR_AREATRIGGER                = 177345,
    SPELL_MAGE_METEOR_BURN_DAMAGE                = 155158,
    SPELL_MAGE_METEOR_MISSILE                    = 153564,
    SPELL_MAGE_MOLTEN_FURY                       = 458910,
    SPELL_MAGE_OVERPOWERED_MISSILES              = 1277009,
    SPELL_MAGE_PHOENIX_FLAMES                    = 257541,
    SPELL_MAGE_PHOENIX_FLAMES_DAMAGE             = 257542,
    SPELL_MAGE_PYROBLAST                         = 11366,
    SPELL_MAGE_PYROCLASM_TALENT                  = 269650,
    SPELL_MAGE_PYROCLASM_BUFF                    = 269651,
    SPELL_MAGE_FIRE_CLASS_SET_2PC                = 1296583,
    SPELL_MAGE_FLAMESTRIKE_FUEL                  = 1254851,
    SPELL_MAGE_INTENSIFYING_FLAME                = 416714,
    SPELL_MAGE_INTENSIFYING_FLAME_DAMAGE         = 419800,
    SPELL_MAGE_INFLAME                           = 417467,
    SPELL_MAGE_CONTROLLED_DESTRUCTION            = 383669,
    SPELL_MAGE_CONTROLLED_DESTRUCTION_DEBUFF     = 453268,
    SPELL_MAGE_FEVERED_INCANTATION               = 383810,
    SPELL_MAGE_FEVERED_INCANTATION_BUFF          = 383811,
    SPELL_MAGE_FIRES_IRE                         = 450831,
    SPELL_MAGE_MANA_CASCADE_FIRE_BUFF            = 449314,
    SPELL_MAGE_PYROMANIAC                        = 451466,
    SPELL_MAGE_PYROMANIAC_PYROBLAST              = 460475,
    SPELL_MAGE_PYROMANIAC_FLAMESTRIKE            = 460476,
    SPELL_MAGE_HYPERTHERMIA                      = 383874,
    SPELL_MAGE_HYPERTHERMIA_DAMAGE               = 1242220,
    SPELL_MAGE_FROM_THE_ASHES                    = 342344,
    SPELL_MAGE_FIRED_UP_TALENT                   = 1257343,
    SPELL_MAGE_FIRED_UP_BUFF                     = 1257350,
    SPELL_MAGE_FIRED_UP_COMBUSTION               = 1257348,
    SPELL_MAGE_FIRED_UP_FIRE_BLAST               = 1257349,
    SPELL_MAGE_COMBUSTION                        = 190319,
    SPELL_MAGE_BURN_IT_ALL                       = 1254512,
    SPELL_MAGE_GLORIOUS_INCANDESCENCE_FIRE       = 451073,
    SPELL_MAGE_PYROTECHNICS                      = 157644,
    SPELL_MAGE_RADIANT_SPARK_PROC_BLOCKER        = 376105,
    SPELL_MAGE_RAY_OF_FROST_FINGERS_OF_FROST     = 269748,
    SPELL_MAGE_REVERBERATE                       = 281482,
    SPELL_MAGE_RING_OF_FROST_DUMMY               = 91264,
    SPELL_MAGE_RING_OF_FROST_FREEZE              = 82691,
    SPELL_MAGE_RING_OF_FROST_SUMMON              = 113724,
    SPELL_MAGE_SCALD                             = 450746,
    SPELL_MAGE_SERPENT_FORM                      = 32817,
    SPELL_MAGE_SHEEP_FORM                        = 32820,
    SPELL_MAGE_SHIMMER                           = 212653,
    SPELL_MAGE_SLOW                              = 31589,
    SPELL_MAGE_SPONTANEOUS_COMBUSTION            = 451875,
    SPELL_MAGE_SQUIRREL_FORM                     = 32813,
    SPELL_MAGE_SUPERNOVA                         = 157980,
    SPELL_MAGE_TEMPEST_BARRIER_ABSORB            = 382290,
    SPELL_MAGE_WORGEN_FORM                       = 32819,
    SPELL_PET_NETHERWINDS_FATIGUED               = 160455,
    SPELL_MAGE_ICE_LANCE_TRIGGER                 = 228598,
    SPELL_MAGE_THERMAL_VOID                      = 155149,
    SPELL_MAGE_ICY_VEINS                         = 12472,
    SPELL_MAGE_CHAIN_REACTION_DUMMY              = 278309,
    SPELL_MAGE_CHAIN_REACTION                    = 278310,
    SPELL_MAGE_TOUCH_OF_THE_MAGI                 = 321507,
    SPELL_MAGE_TOUCH_OF_THE_MAGI_EXPLODE         = 210833,
    SPELL_MAGE_ARCANE_SURGE                      = 365350,
    SPELL_MAGE_MANA_BOMB                         = 457521,
    SPELL_MAGE_RESONANCE                         = 205028,
    SPELL_MAGE_ENLIGHTENED                       = 1217242,
    SPELL_MAGE_ARCANE_SURGE_BUFF                 = 365362,
    SPELL_MAGE_AEGWYNNS_TECHNIQUE                = 1243507,
    SPELL_MAGE_ARCANE_SALVO_TALENT               = 384452,
    SPELL_MAGE_FOCUSING_CRYSTAL                  = 461257,
    SPELL_MAGE_HIGH_VOLTAGE                      = 461248,
    SPELL_MAGE_HIGH_VOLTAGE_ENERGIZE             = 461524,
    SPELL_MAGE_OVERPOWERED_MISSILES_TALENT       = 1244329,
    SPELL_MAGE_SPELLFIRE_SALVO                   = 1260616,
    SPELL_MAGE_PYROCOSM                          = 1260673,
    SPELL_MAGE_METEORITE_MISSILE                 = 449560,
    SPELL_MAGE_PRISMATIC_BOLT_CLEARCASTING       = 1295944,
    SPELL_MAGE_BRAINSTORM                        = 461261,
    SPELL_MAGE_BRAINSTORM_BUFF                   = 461531,
    SPELL_MAGE_ARCANE_SOUL_ENERGIZE              = 453413,
    SPELL_MAGE_MEMORY_OF_ALAR                    = 449619,
    SPELL_MAGE_INVOCATION_ARCANE_PHOENIX         = 448658,
    SPELL_MAGE_ARCANE_PHOENIX                    = 448659,
    SPELL_MAGE_PHOENIX_ARCANE_BARRAGE            = 450499,
    SPELL_MAGE_PHOENIX_FLAMESTRIKE               = 450462,
    SPELL_MAGE_PHOENIX_PYROBLAST                 = 450461,
    SPELL_MAGE_PHOENIX_ARCANE_SURGE              = 453326,
    SPELL_MAGE_PHOENIX_GREATER_PYROBLAST         = 450421,
    SPELL_MAGE_PHOENIX_METEORITE_MISSILE         = 456137,
    SPELL_MAGE_SPELLFIRE_SPHERES                 = 448601,
    SPELL_MAGE_SPELLFIRE_SPHERE                  = 448604,
    SPELL_MAGE_CODEX_OF_THE_SUNSTRIDERS          = 449382,
    SPELL_MAGE_SAVOR_THE_MOMENT                  = 449412,
    SPELL_MAGE_MANA_CASCADE                      = 449293,
    SPELL_MAGE_MANA_CASCADE_BUFF                 = 449322,
    SPELL_MAGE_ASHES_OF_INSPIRATION              = 1260272,
    SPELL_MAGE_WILDFIRE_TALENT                   = 383489,
    SPELL_MAGE_WINTERS_CHILL                     = 228358,
    SPELL_MAGE_ARCANE_CLASS_SET_2PC              = 1296581,
    SPELL_MAGE_ARCANE_CLASS_SET_4PC              = 1296582,
    SPELL_MAGE_CUMULATIVE_POWER                  = 1296930,

    // Frost: the Icicles / Freezing / Shatter family (see the section at the end
    // of this file). Every id was read out of this build's own client data
    // (`dev-tools/wowdb2`: SpellEffect / SpellAuraOptions / SpellMisc), not
    // copied from the 12.1 port they are modelled on.
    SPELL_MAGE_FREEZING                          = 1221389,
    SPELL_MAGE_FROSTBOLT                         = 116,
    SPELL_MAGE_FROSTBOLT_DAMAGE                  = 228597,
    SPELL_MAGE_FROSTFIRE_BOLT                    = 431044,
    SPELL_MAGE_GLACIAL_SPIKE                     = 199786,
    SPELL_MAGE_GLACIAL_SPIKE_DAMAGE              = 228600,
    SPELL_MAGE_ICICLES                           = 1246832,
    SPELL_MAGE_ICICLES_STACKS                    = 205473,
    SPELL_MAGE_ICICLES_TRANSFORM                 = 1222865,
    SPELL_MAGE_MASTERY_FREEZE_SHATTER            = 1246752,
    SPELL_MAGE_SHATTER                           = 1246769,
    SPELL_MAGE_CRYSTALLINE_REFRACTION            = 1247544,
    SPELL_MAGE_SHATTER_DAMAGE                    = 1246949,
    SPELL_MAGE_FROST_CLASS_SET_2PC               = 1296585,
    SPELL_MAGE_FROST_CLASS_SET_4PC               = 1296586,
    SPELL_MAGE_RAPID_REFREEZING                  = 1310248,
    SPELL_MAGE_BRAIN_FREEZE                      = 190446,
    SPELL_MAGE_BRAIN_FREEZE_TALENT               = 190447,
    SPELL_MAGE_FLASH_FREEZE                      = 379993,
    SPELL_MAGE_FLURRY                            = 44614,
    SPELL_MAGE_FROZEN_ORB_DAMAGE                 = 84721,
    SPELL_MAGE_FROZEN_ORB                        = 84714,
    // Frostfire: Molten Chill's Ignite
    SPELL_MAGE_MOLTEN_CHILL                      = 1262844,
    SPELL_MAGE_FROSTFIRE_IGNITE                  = 1262887,
    // Spellslinger: Frost Splinters
    SPELL_MAGE_FROST_SPLINTER                    = 443722,
    SPELL_MAGE_SPLINTERING_SORCERY               = 443739,
    SPELL_MAGE_SPLINTERSTORM                     = 443783,
    SPELL_MAGE_SPLINTERSTORM_BUFF                = 1247908,
    SPELL_MAGE_FORCE_OF_WILL                     = 444719,
    SPELL_MAGE_SIGNATURE_SPELL                   = 470021,
    SPELL_MAGE_SPELLFROST_TEACHINGS              = 444986,
    SPELL_MAGE_INFUSED_SPLINTERS                 = 1261080,
    SPELL_MAGE_AUGURY_ABOUNDS                    = 1280165,
    SPELL_MAGE_FRACTURED_FROST                   = 378448
};

enum MageCreatures
{
    NPC_MAGE_ARCANE_PHOENIX                      = 223453
};

// --- Frost: the mastery's two bonuses -------------
//
// `Mastery: Freeze and Shatter` (1246752) is granted by the specialization
// itself (`ChrSpecialization.db2` 64 → `MasterySpellID1` 1246752), so its
// amounts *are* the bot's mastery in percent: EFFECT_0 is the Freeze bonus
// (frost damage against a frozen/chilled victim) and EFFECT_1 the Shatter bonus
// (the damage Ice Lance's stacks pay out). Both are read as percentages and
// applied by the scripts below - a character with no mastery rating carries the
// aura with amount 0, which is why the helpers return 0 rather than failing.
static constexpr uint8 ICICLES_MAX_STACKS = 5;

// Freezing stacks one Ice Lance pays for. The spell shatters what is on the
// victim; one `Fingers of Frost` charge pays for four of the same, which is why
// the two paths share the number.
static constexpr uint8 ICE_LANCE_SHATTER_STACKS = 4;

// Freezing stacks one Glacial Spike leaves behind.
static constexpr uint8 GLACIAL_SPIKE_FREEZING_STACKS = 3;

// The Shatter passive's effect amounts, with the caster's talents' spell mods on them (Heart of Ice and Polished Focus
// add to effect 3, Glacial Chill to effect 2); a caster without the passive gets the unmodified client value.
static uint8 GetShatterStacks(Unit const* caster, SpellEffIndex effIndex, uint8 fallback)
{
    if (AuraEffect const* shatter = caster->GetAuraEffect(SPELL_MAGE_SHATTER, effIndex))
        return uint8(std::clamp<int32>(shatter->GetAmount(), 0, 20));

    return fallback;
}

static float GetMasteryFreezeBonus(Unit const* caster)
{
    if (AuraEffect const* mastery = caster->GetAuraEffect(SPELL_MAGE_MASTERY_FREEZE_SHATTER, EFFECT_0))
        return mastery->GetAmount();

    return 0.0f;
}

static float GetMasteryShatterBonus(Unit const* caster)
{
    if (AuraEffect const* mastery = caster->GetAuraEffect(SPELL_MAGE_MASTERY_FREEZE_SHATTER, EFFECT_1))
        return mastery->GetAmount();

    return 0.0f;
}

// A class set bonus taking effect on a bot under `Bot.Debug.SpellHits`: one `Combat.metrics.set_bonus` row naming the
// set spell, what it did and a count (missiles fired, stacks spent, Icicles granted).
static void EmitSetBonus(Unit* caster, uint32 setSpell, std::string_view what, int32 count)
{
    if (!sBotCombatMetrics->IsSpellHitsEnabled() || !caster->IsPlayer() || !caster->ToPlayer()->GetSession()->IsBotSession())
        return;

    BotEvent("Combat", "metrics", "set_bonus").Bot(caster->ToPlayer()).UInt("set_spell", setSpell).Str("what", std::string(what))
        .Int("count", count).Emit();
}

// One Icicle 205473 stack. At five the stacks are spent for the Glacial Spike transform 1222865; while the transform
// is up no Icicle is added (Glacial Spike's cast takes it down again).
static void GrantIcicle(Player* player, std::string_view source)
{
    if (player->HasAura(SPELL_MAGE_ICICLES_TRANSFORM))
        return;

    Aura* icicles = player->GetAura(SPELL_MAGE_ICICLES_STACKS);
    uint8 stacks = icicles ? icicles->GetStackAmount() : 0;

    if (stacks < ICICLES_MAX_STACKS)
    {
        if (icicles)
            icicles->ModStackAmount(1);
        else
            player->CastSpell(player, SPELL_MAGE_ICICLES_STACKS, TRIGGERED_FULL_MASK);

        TC_LOG_DEBUG("spells", "Icicles: {} at x{} on '{}' ({})", SPELL_MAGE_ICICLES_STACKS, uint32(stacks + 1), player->GetName(), source);
        ++stacks;
    }

    if (stacks >= ICICLES_MAX_STACKS)
    {
        player->RemoveAurasDueToSpell(SPELL_MAGE_ICICLES_STACKS);
        player->CastSpell(player, SPELL_MAGE_ICICLES_TRANSFORM, TRIGGERED_FULL_MASK);

        TC_LOG_DEBUG("spells", "Icicles: {} x{} spent for the {} transform on '{}'",
            SPELL_MAGE_ICICLES_STACKS, uint32(ICICLES_MAX_STACKS), SPELL_MAGE_ICICLES_TRANSFORM, player->GetName());
    }
}

// 110909 - Alter Time Aura
// 342246 - Alter Time Aura
class spell_mage_alter_time_aura : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo
        ({
            SPELL_MAGE_ALTER_TIME_VISUAL,
            SPELL_MAGE_MASTER_OF_TIME,
            SPELL_MAGE_BLINK,
        });
    }

    void OnApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        Unit* unit = GetTarget();
        _health = unit->GetHealth();
        _pos = unit->GetPosition();
    }

    void AfterRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        Unit* unit = GetTarget();
        if (unit->GetDistance(_pos) <= 100.0f && GetTargetApplication()->GetRemoveMode() == AURA_REMOVE_BY_EXPIRE)
        {
            unit->SetHealth(_health);
            unit->NearTeleportTo(_pos);

            if (unit->HasAura(SPELL_MAGE_MASTER_OF_TIME))
            {
                SpellInfo const* blink = sSpellMgr->AssertSpellInfo(SPELL_MAGE_BLINK, DIFFICULTY_NONE);
                unit->GetSpellHistory()->ResetCharges(blink->ChargeCategoryId);
            }
            unit->CastSpell(unit, SPELL_MAGE_ALTER_TIME_VISUAL);
        }
    }

    void Register() override
    {
        OnEffectApply += AuraEffectApplyFn(spell_mage_alter_time_aura::OnApply, EFFECT_0, SPELL_AURA_OVERRIDE_ACTIONBAR_SPELLS, AURA_EFFECT_HANDLE_REAL);
        AfterEffectRemove += AuraEffectRemoveFn(spell_mage_alter_time_aura::AfterRemove, EFFECT_0, SPELL_AURA_OVERRIDE_ACTIONBAR_SPELLS, AURA_EFFECT_HANDLE_REAL);
    }

private:
    uint64 _health = 0;
    Position _pos;
};

// 127140 - Alter Time Active
// 342247 - Alter Time Active
class spell_mage_alter_time_active : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo
        ({
            SPELL_MAGE_ALTER_TIME_AURA,
            SPELL_MAGE_ARCANE_ALTER_TIME_AURA,
        });
    }

    void RemoveAlterTimeAura(SpellEffIndex /*effIndex*/)
    {
        Unit* unit = GetCaster();
        unit->RemoveAura(SPELL_MAGE_ALTER_TIME_AURA, ObjectGuid::Empty, 0, AURA_REMOVE_BY_EXPIRE);
        unit->RemoveAura(SPELL_MAGE_ARCANE_ALTER_TIME_AURA, ObjectGuid::Empty, 0, AURA_REMOVE_BY_EXPIRE);
    }

    void Register() override
    {
        OnEffectHit += SpellEffectFn(spell_mage_alter_time_active::RemoveAlterTimeAura, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// The Arcane Charge read under `Bot.Debug.SpellHits` - one `Combat.metrics.arcane_read` row per Arcane Blast /
// Arcane Barrage hit of a bot: the Arcane Charges (power 16) and the Arcane Charge 36032 stacks the cast launched with
// (its damage is computed at launch, before Arcane Barrage's AfterCast spends the charges), and the hit's damage before
// the victim's own modifiers.
struct ArcaneChargeRead
{
    int32 Charges = -1;
    int32 Stacks = -1;
    int32 Salvo = -1;

    void Take(Unit const* caster)
    {
        Charges = caster->GetPower(POWER_ARCANE_CHARGES);
        Aura const* charge = caster->GetAura(SPELL_MAGE_ARCANE_CHARGE);
        Stacks = charge ? charge->GetStackAmount() : 0;
        Aura const* salvo = caster->GetAura(SPELL_MAGE_ARCANE_SALVO);
        Salvo = salvo ? salvo->GetStackAmount() : 0;
    }

    static bool Wanted(Unit const* caster)
    {
        return sBotCombatMetrics->IsSpellHitsEnabled() && caster->IsPlayer() && caster->ToPlayer()->GetSession()->IsBotSession();
    }

    void Emit(Unit* caster, uint32 spellId, Unit const* victim, int32 damage, bool primary) const
    {
        BotEvent("Combat", "metrics", "arcane_read").Bot(caster->ToPlayer()).UInt("spell", spellId)
            .Str("victim", victim ? victim->GetName() : std::string()).Int("charges", Charges).Int("stacks", Stacks)
            .Int("salvo", Salvo)            .Int("damage", damage).Bool("primary", primary).Emit();
    }
};

namespace ArcaneProcs
{
// Overpowered Missiles 1277009 gained while Arcane Missiles channels waits for the channel to end, so it empowers the
// next channel rather than the rest of the current one.
static void ApplyOverpoweredMissiles(Unit* caster)
{
    Spell const* channel = caster->GetCurrentSpell(CURRENT_CHANNELED_SPELL);
    if (channel && channel->GetSpellInfo()->Id == SPELL_MAGE_ARCANE_MISSILES)
    {
        caster->m_Events.AddEventAtOffset([caster]() { ApplyOverpoweredMissiles(caster); }, 100ms);
        return;
    }
    caster->CastSpell(caster, SPELL_MAGE_OVERPOWERED_MISSILES, TRIGGERED_FULL_MASK);
}

// Every Clearcasting 263725 gain of an Arcane mage goes through here: the buff, Brainstorm 461261's Intellect buff, and
// Overpowered Missiles 1244329's effect 0 chance. `source` names the gain in the `Bot.Debug.SpellHits`
// `Combat.metrics.clearcasting_gain` row.
static void GrantClearcasting(Unit* caster, std::string_view source, Spell const* triggeringSpell = nullptr)
{
    Aura const* before = caster->GetAura(SPELL_MAGE_CLEARCASTING_BUFF);
    int32 const stacksBefore = before ? before->GetStackAmount() : 0;

    caster->CastSpell(caster, SPELL_MAGE_CLEARCASTING_BUFF, CastSpellExtraArgsInit{
        .TriggerFlags = TRIGGERED_FULL_MASK,
        .TriggeringSpell = triggeringSpell
    });

    if (caster->HasAura(SPELL_MAGE_BRAINSTORM))
        caster->CastSpell(caster, SPELL_MAGE_BRAINSTORM_BUFF, TRIGGERED_FULL_MASK);

    if (AuraEffect const* overpowered = caster->GetAuraEffect(SPELL_MAGE_OVERPOWERED_MISSILES_TALENT, EFFECT_0))
        if (roll_chance(overpowered->GetAmount()))
            ApplyOverpoweredMissiles(caster);

    if (ArcaneChargeRead::Wanted(caster))
        BotEvent("Combat", "metrics", "clearcasting_gain").Bot(caster->ToPlayer()).Str("source", std::string(source))
            .Int("stacks_before", stacksBefore).Emit();
}

// Cumulative Power 1296930 (Arcane class set 4pc) empowered the cast's damage, computed at launch, and the cast spends it.
static void SpendCumulativePower(Unit* caster)
{
    Aura const* power = caster->GetAura(SPELL_MAGE_CUMULATIVE_POWER);
    if (!power)
        return;

    EmitSetBonus(caster, SPELL_MAGE_ARCANE_CLASS_SET_4PC, "cumulative_power_spent", power->GetStackAmount());
    caster->RemoveAurasDueToSpell(SPELL_MAGE_CUMULATIVE_POWER);
}

// Adds `stacks` of Arcane Salvo 1242974, creating the aura first when it is not up.
static void AddArcaneSalvo(Unit* caster, int32 stacks, Spell const* triggeringSpell = nullptr)
{
    if (stacks <= 0)
        return;

    Aura* salvo = caster->GetAura(SPELL_MAGE_ARCANE_SALVO);
    int32 const stacksBefore = salvo ? salvo->GetStackAmount() : 0;
    if (!salvo)
    {
        caster->CastSpell(caster, SPELL_MAGE_ARCANE_SALVO, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringSpell = triggeringSpell
        });
        salvo = caster->GetAura(SPELL_MAGE_ARCANE_SALVO);
        --stacks;
    }
    if (salvo && stacks > 0)
        salvo->ModStackAmount(stacks);

    // Intuition 1223798: the gain that brings Arcane Salvo to its maximum stacks grants 1223797, whose one charge adds
    // its percent to the next Arcane Barrage. A gain while the stacks already sit at the maximum grants nothing.
    if (salvo && stacksBefore < int32(salvo->CalcMaxStackAmount()) && salvo->GetStackAmount() >= salvo->CalcMaxStackAmount()
        && caster->HasAura(SPELL_MAGE_INTUITION_TALENT))
        caster->CastSpell(caster, SPELL_MAGE_INTUITION_BUFF, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringSpell = triggeringSpell
        });
}

static bool IsFireMage(Unit const* unit)
{
    Player const* player = unit ? unit->ToPlayer() : nullptr;
    return player && player->GetPrimarySpecialization() == ChrSpecialization::MageFire;
}

// Adds `stacks` stacks of `buffId`, each of which lasts its own duration ("Multiple applications may overlap"): every
// stack added here is taken off again when that duration ends.
static void AddOverlappingStacks(Unit* caster, uint32 buffId, int32 stacks)
{
    if (stacks <= 0)
        return;

    SpellInfo const* buffInfo = sSpellMgr->GetSpellInfo(buffId, DIFFICULTY_NONE);
    if (!buffInfo)
        return;

    for (int32 i = 0; i < stacks; ++i)
    {
        if (Aura* buff = caster->GetAura(buffId))
            buff->ModStackAmount(1);
        else
            caster->CastSpell(caster, buffId, TRIGGERED_FULL_MASK);
    }

    caster->m_Events.AddEventAtOffset([caster, buffId, stacks]()
    {
        if (Aura* buff = caster->GetAura(buffId))
            buff->ModStackAmount(-stacks, AURA_REMOVE_BY_EXPIRE, false);
    }, Milliseconds(buffInfo->GetMaxDuration()));
}

// Mana Cascade 449293: the haste buff is 449322 for Arcane and 449314 for Fire.
static void AddManaCascade(Unit* caster, int32 stacks)
{
    if (stacks <= 0 || !caster->HasAura(SPELL_MAGE_MANA_CASCADE))
        return;

    AddOverlappingStacks(caster, IsFireMage(caster) ? SPELL_MAGE_MANA_CASCADE_FIRE_BUFF : SPELL_MAGE_MANA_CASCADE_BUFF, stacks);
}

// A Meteorite 449559: the missile 449560 at the target's position, whose effect 2 lands Meteorite 449569 there.
static void CastMeteorite(Unit* caster, Unit* target, Spell const* triggeringSpell)
{
    caster->CastSpell(target->GetPosition(), SPELL_MAGE_METEORITE_MISSILE, CastSpellExtraArgsInit{
        .TriggerFlags = TRIGGERED_FULL_MASK,
        .TriggeringSpell = triggeringSpell
    });
}

}

// 44425 - Arcane Barrage
class spell_mage_arcane_barrage : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ SPELL_MAGE_ARCANE_BARRAGE_R3, SPELL_MAGE_ARCANE_BARRAGE_ENERGIZE })
            && ValidateSpellEffect({ { spellInfo->Id, EFFECT_1 } });
    }

    void ConsumeArcaneCharges()
    {
        Unit* caster = GetCaster();

        // Consume all arcane charges
        if (int32 arcaneCharges = -caster->ModifyPower(POWER_ARCANE_CHARGES, -caster->GetMaxPower(POWER_ARCANE_CHARGES), false))
            if (AuraEffect const* auraEffect = caster->GetAuraEffect(SPELL_MAGE_ARCANE_BARRAGE_R3, EFFECT_0, caster->GetGUID()))
                caster->CastSpell(caster, SPELL_MAGE_ARCANE_BARRAGE_ENERGIZE, { SPELLVALUE_BASE_POINT0, arcaneCharges * auraEffect->GetAmount() / 100 });
    }

    void HandleEffectHitTarget(SpellEffIndex /*effIndex*/)
    {
        bool const primary = GetHitUnit()->GetGUID() == _primaryTarget;
        if (!primary)
            SetHitDamage(CalculatePct(GetHitDamage(), GetEffectInfo(EFFECT_1).CalcValue(GetCaster())));

        if (_read.Charges >= 0)
            _read.Emit(GetCaster(), GetSpellInfo()->Id, GetHitUnit(), GetHitDamage(), primary);
    }

    void MarkPrimaryTarget(SpellEffIndex /*effIndex*/)
    {
        _primaryTarget = GetHitUnit()->GetGUID();
    }

    void ReadArcaneCharges()
    {
        if (ArcaneChargeRead::Wanted(GetCaster()))
            _read.Take(GetCaster());
    }

    // Resonance 205028: effect 0 percent more damage for each target struck beyond the first
    void CalculateDamage(SpellEffectInfo const& /*spellEffectInfo*/, Unit const* /*victim*/, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
    {
        if (AuraEffect const* resonance = GetCaster()->GetAuraEffect(SPELL_MAGE_RESONANCE, EFFECT_0))
            if (int64 const targets = GetUnitTargetCountForEffect(EFFECT_0); targets > 1)
                AddPct(pctMod, SpellDamageRules::BonusBeyondFirstTarget(float(resonance->GetAmount()), targets));
    }

    // Arcane Salvo 1242974: Arcane Barrage consumes the stacks (its damage, launched before AfterCast, carries their
    // bonus). Per stack consumed, Prismatic Bolt 1295923 (plus 1295946's effect 1) is the percent chance to replace the
    // next Arcane Blast with Prismatic Bolt (1295942's override), and Orb Barrage 384858 the percent chance to launch an
    // Arcane Orb. Arcane Soul 451038 keeps the stacks.
    void ReadArcaneSalvo()
    {
        if (Aura const* salvo = GetCaster()->GetAura(SPELL_MAGE_ARCANE_SALVO))
            _salvo = salvo->GetStackAmount();
    }

    void ConsumeArcaneSalvo()
    {
        Unit* caster = GetCaster();

        // Intuition 1223797: the Barrage's damage, launched before AfterCast, carries its percent; the cast spends it here,
        // before Arcane Soul's Salvo stacks below can grant it again.
        if (!GetSpell()->IsTriggered())
            caster->RemoveAurasDueToSpell(SPELL_MAGE_INTUITION_BUFF);

        if (_salvo <= 0)
            return;

        if (AuraEffect const* prismatic = caster->GetAuraEffect(SPELL_MAGE_PRISMATIC_BOLT_TALENT, EFFECT_0))
        {
            int32 perStack = prismatic->GetAmount();
            if (AuraEffect const* more = caster->GetAuraEffect(SPELL_MAGE_PRISMATIC_BOLT_CHANCE, EFFECT_1))
                perStack += more->GetAmount();
            if (roll_chance(perStack * _salvo))
                caster->CastSpell(caster, SPELL_MAGE_PRISMATIC_BOLT_OVERRIDE, CastSpellExtraArgsInit{
                    .TriggerFlags = TRIGGERED_FULL_MASK,
                    .TriggeringSpell = GetSpell()
                });
        }

        if (AuraEffect const* orbBarrage = caster->GetAuraEffect(SPELL_MAGE_ORB_BARRAGE, EFFECT_0))
            if (roll_chance(orbBarrage->GetAmount() * _salvo))
                caster->CastSpell(caster, SPELL_MAGE_ARCANE_ORB, CastSpellExtraArgsInit{
                    .TriggerFlags = TRIGGERED_FULL_MASK,
                    .TriggeringSpell = GetSpell()
                });

        // Glorious Incandescence 449394: effect 5's count of Meteorites per effect 4's Arcane Salvo stacks consumed, and once more
        // with any stack consumed (SimulationCraft midnight arcane_barrage_t; the combat logs count the same), each falling on the Barrage's target (Meteorite 449569 hits the enemies around the point it lands on).
        if (Aura const* incandescence = caster->GetAura(SPELL_MAGE_GLORIOUS_INCANDESCENCE))
        {
            SpellInfo const* talent = incandescence->GetSpellInfo();
            Unit* target = GetExplTargetUnit();
            if (target && talent->GetEffects().size() > EFFECT_5)
            {
                int32 const stacksPer = std::max<int32>(1, int32(talent->GetEffect(EFFECT_4).CalcValue(caster)));
                int32 const meteorites = (_salvo / stacksPer + 1) * std::max<int32>(1, int32(talent->GetEffect(EFFECT_5).CalcValue(caster)));
                for (int32 i = 0; i < meteorites; ++i)
                    ArcaneProcs::CastMeteorite(caster, target, GetSpell());
            }
        }

        if (!caster->HasAura(SPELL_MAGE_ARCANE_SOUL))
            caster->RemoveAurasDueToSpell(SPELL_MAGE_ARCANE_SALVO);
    }

    // Arcane Soul 451038 (Memory of Al'ar): "Arcane Barrage grants Clearcasting and generates $s1 Arcane Charges. Each
    // cast of Arcane Barrage grants $s2 stacks of Arcane Salvo". The charges come after the cast spent its own.
    void HandleArcaneSoul()
    {
        Unit* caster = GetCaster();
        if (GetSpell()->IsTriggered())
            return;

        ArcaneProcs::AddManaCascade(caster, 1);

        Aura const* soul = caster->GetAura(SPELL_MAGE_ARCANE_SOUL);
        if (!soul)
            return;

        ArcaneProcs::GrantClearcasting(caster, "arcane_soul", GetSpell());
        caster->CastSpell(caster, SPELL_MAGE_ARCANE_SOUL_ENERGIZE, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringSpell = GetSpell()
        });
        if (AuraEffect const* salvo = soul->GetEffect(EFFECT_1))
            ArcaneProcs::AddArcaneSalvo(caster, salvo->GetAmount(), GetSpell());
    }

    void Register() override
    {
        OnCast += SpellCastFn(spell_mage_arcane_barrage::ReadArcaneCharges);
        OnCast += SpellCastFn(spell_mage_arcane_barrage::ReadArcaneSalvo);
        CalcDamage += SpellCalcDamageFn(spell_mage_arcane_barrage::CalculateDamage);
        OnEffectHitTarget += SpellEffectFn(spell_mage_arcane_barrage::HandleEffectHitTarget, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
        OnEffectLaunchTarget += SpellEffectFn(spell_mage_arcane_barrage::MarkPrimaryTarget, EFFECT_1, SPELL_EFFECT_DUMMY);
        AfterCast += SpellCastFn(spell_mage_arcane_barrage::ConsumeArcaneCharges);
        AfterCast += SpellCastFn(spell_mage_arcane_barrage::ConsumeArcaneSalvo);
        AfterCast += SpellCastFn(spell_mage_arcane_barrage::HandleArcaneSoul);
    }

    ObjectGuid _primaryTarget;
    ArcaneChargeRead _read;
    int32 _salvo = 0;
};

// 30451 - Arcane Blast
// The `Bot.Debug.SpellHits` Arcane Charge read (the charge it builds is its own effect 1) and Mana Cascade.
class spell_mage_arcane_blast : public SpellScript
{
    void ReadArcaneCharges()
    {
        if (ArcaneChargeRead::Wanted(GetCaster()))
            _read.Take(GetCaster());
    }

    void EmitRead(SpellEffIndex /*effIndex*/)
    {
        if (_read.Charges >= 0)
            _read.Emit(GetCaster(), GetSpellInfo()->Id, GetHitUnit(), GetHitDamage(), true);
    }

    // Mana Cascade 449293: casting Arcane Blast grants a stack of its haste buff.
    void HandleManaCascade()
    {
        if (GetSpell()->IsTriggered())
            return;

        ArcaneProcs::AddManaCascade(GetCaster(), 1);
        ArcaneProcs::SpendCumulativePower(GetCaster());
    }

    void Register() override
    {
        OnCast += SpellCastFn(spell_mage_arcane_blast::ReadArcaneCharges);
        OnEffectHitTarget += SpellEffectFn(spell_mage_arcane_blast::EmitRead, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
        AfterCast += SpellCastFn(spell_mage_arcane_blast::HandleManaCascade);
    }

    ArcaneChargeRead _read;
};

// 30451 - Arcane Blast, 153626 - Arcane Orb, 1295924 - Prismatic Bolt
// The Arcane Salvo 1242974 stacks a cast grants: 1243557's effect 0 (Arcane Blast), 1 (Arcane Orb) or 2 (Prismatic Bolt).
class spell_mage_arcane_salvo_grant : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MAGE_ARCANE_SALVO }) && ValidateSpellEffect({ { SPELL_MAGE_ARCANE_SALVO_GRANTS, EFFECT_2 } });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_MAGE_ARCANE_SALVO_GRANTS);
    }

    void Grant()
    {
        if (GetSpell()->IsTriggered())
            return;

        Unit* caster = GetCaster();
        SpellEffIndex const index = GetSpellInfo()->Id == SPELL_MAGE_ARCANE_ORB ? EFFECT_1
            : GetSpellInfo()->Id == SPELL_MAGE_PRISMATIC_BOLT ? EFFECT_2 : EFFECT_0;
        AuraEffect const* grants = caster->GetAuraEffect(SPELL_MAGE_ARCANE_SALVO_GRANTS, index);
        ArcaneProcs::AddArcaneSalvo(caster, grants ? grants->GetAmount() : 0, GetSpell());
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_mage_arcane_salvo_grant::Grant);
    }
};

// 1295924 - Prismatic Bolt
// Casting it spends the override 1295942 that put it on the Arcane Blast button, grants a Mana Cascade 449293 stack and,
// with the second Prismatic Bolt talent 1295944, Clearcasting. Live grants that Clearcasting on every cast: effect 0's
// 50% is the tooltip only (retail combat logs show a gain with nearly every Prismatic Bolt cast).
class spell_mage_prismatic_bolt : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MAGE_PRISMATIC_BOLT_OVERRIDE });
    }

    void Spend() const
    {
        Unit* caster = GetCaster();
        caster->RemoveAurasDueToSpell(SPELL_MAGE_PRISMATIC_BOLT_OVERRIDE);
        if (GetSpell()->IsTriggered())
            return;

        ArcaneProcs::AddManaCascade(caster, 1);
        ArcaneProcs::SpendCumulativePower(caster);
        if (caster->HasAura(SPELL_MAGE_PRISMATIC_BOLT_CLEARCASTING))
            ArcaneProcs::GrantClearcasting(caster, "prismatic_bolt", GetSpell());
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_mage_prismatic_bolt::Spend);
    }
};

// 1295939 - Prismatic Bolt (the splash)
// "dealing $s1 Arcane damage to them and $1295939s2 Arcane damage to other nearby enemies": effect 1's area around the
// target Prismatic Bolt hit leaves that target out.
class spell_mage_prismatic_bolt_splash : public SpellScript
{
    void FilterPrimary(std::list<WorldObject*>& targets) const
    {
        if (Unit* primary = GetExplTargetUnit())
            targets.remove(primary);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_mage_prismatic_bolt_splash::FilterPrimary, EFFECT_1, TARGET_UNIT_DEST_AREA_ENEMY);
    }
};

// 1295942 - Prismatic Bolt!
// Its one proc charge is spent only by casting Prismatic Bolt (spell_mage_prismatic_bolt), not by any harmful spell.
class spell_mage_prismatic_bolt_override : public AuraScript
{
    bool CheckProc(ProcEventInfo& /*eventInfo*/) const
    {
        return false;
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_mage_prismatic_bolt_override::CheckProc);
    }
};

// 153626 - Arcane Orb (areatrigger 1612)
// The orb travels forward from the mage and deals Arcane Orb 153640 to each enemy it passes through.
struct at_mage_arcane_orb : AreaTriggerAI
{
    using AreaTriggerAI::AreaTriggerAI;

    static constexpr float Distance = 40.0f;

    void OnInitialize() override
    {
        Unit* caster = at->GetCaster();
        if (!caster)
            return;

        Position const dest = caster->GetFirstCollisionPosition(Distance, 0.0f);
        std::array<G3D::Vector3, 2> path = { PositionToVector3(*at), PositionToVector3(dest) };
        at->InitSplines(path);
    }

    void OnUnitEnter(Unit* unit) override
    {
        Unit* caster = at->GetCaster();
        if (!caster || !caster->IsValidAttackTarget(unit))
            return;

        caster->CastSpell(unit, SPELL_MAGE_ARCANE_ORB_DAMAGE, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_GCD | TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR
        });
    }

    void OnDestinationReached() override
    {
        at->Remove();
    }
};

// 84714 - Frozen Orb (areatrigger create properties 8661)
// The orb flies forward from the mage, then pursues the mage's target. Every 500 ms it deals Frozen Orb 84721 to the
// enemies within the damage spell's radius of its position, for the areatrigger's duration.
struct at_mage_frozen_orb : AreaTriggerAI
{
    using AreaTriggerAI::AreaTriggerAI;

    static constexpr float LaunchDistance = 10.0f;
    static constexpr Milliseconds TickPeriod = 500ms;
    static constexpr Milliseconds PursueDelay = 1s;

    void OnInitialize() override
    {
        Unit* caster = at->GetCaster();
        if (!caster)
            return;

        Unit* target = caster->GetVictim();
        if (Player* player = caster->ToPlayer())
            if (Unit* selected = player->GetSelectedUnit(); selected && caster->IsValidAttackTarget(selected))
                target = selected;
        if (target)
            _target = target->GetGUID();

        Position const dest = caster->GetFirstCollisionPosition(LaunchDistance, 0.0f);
        std::array<G3D::Vector3, 2> path = { PositionToVector3(*at), PositionToVector3(dest) };
        at->InitSplines(path);

        _scheduler.Schedule(TickPeriod, [this](TaskContext task)
        {
            if (Unit* orbCaster = at->GetCaster())
                orbCaster->CastSpell(at->GetPosition(), SPELL_MAGE_FROZEN_ORB_DAMAGE, CastSpellExtraArgsInit{
                    .TriggerFlags = TRIGGERED_IGNORE_GCD | TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR
                });
            task.Repeat();
        });

        _scheduler.Schedule(PursueDelay, [this](TaskContext task)
        {
            Unit* orbCaster = at->GetCaster();
            Unit* target = orbCaster ? ObjectAccessor::GetUnit(*at, _target) : nullptr;
            if (target && target->IsAlive() && at->GetExactDist2d(target) > 1.0f)
            {
                std::array<G3D::Vector3, 2> pursuit = { PositionToVector3(*at), PositionToVector3(*target) };
                at->InitSplines(pursuit);
            }
            task.Repeat(TickPeriod);
        });
    }

    void OnUpdate(uint32 diff) override
    {
        _scheduler.Update(diff);
    }

private:
    TaskScheduler _scheduler;
    ObjectGuid _target;
};

// 5143 - Arcane Missiles
// Both periodic effects carry TriggerSpell 0 (effect 0 a periodic dummy on the enemy, effect 1 a periodic
// trigger on the caster, 625 ms each, hasted). Each wave is Arcane Missiles 7268 from the caster at the enemy, one on
// each effect-0 tick: the spell's initial-period attribute ticks once as the channel lands, which gives the client
// text's `($d/$t1)+1` waves (5); effect 1's empty trigger is prevented (it only warned).
class spell_mage_arcane_missiles : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ SPELL_MAGE_ARCANE_MISSILES_DAMAGE })
            && ValidateSpellEffect({ { spellInfo->Id, EFFECT_1 } })
            && spellInfo->GetEffect(EFFECT_0).IsAura(SPELL_AURA_PERIODIC_DUMMY)
            && spellInfo->GetEffect(EFFECT_1).IsAura(SPELL_AURA_PERIODIC_TRIGGER_SPELL);
    }

    void HandleWave(AuraEffect const* aurEff)
    {
        if (Unit* caster = GetCaster())
            FireWave(caster, GetTarget(), aurEff);
    }

    void FireWave(Unit* caster, Unit* target, AuraEffect const* aurEff)
    {
        caster->CastSpell(target, SPELL_MAGE_ARCANE_MISSILES_DAMAGE, CastSpellExtraArgs(aurEff)
            .SetTriggerFlags(TRIGGERED_FULL_MASK));

        // Arcane class set 4pc 1296582: each wave adds a Cumulative Power 1296930 stack (the next Arcane Blast,
        // Arcane Pulse or Prismatic Bolt spends them).
        if (caster->HasAura(SPELL_MAGE_ARCANE_CLASS_SET_4PC))
            caster->CastSpell(caster, SPELL_MAGE_CUMULATIVE_POWER, TRIGGERED_FULL_MASK);

        // Arcane Salvo 384452: each wave grants a stack; Focusing Crystal 461257: effect 0's chance of effect 1's more;
        // an Overpowered Missiles 1277009 channel: 1244329's effect 1 more per wave, one more with Spellfire Salvo 1260616.
        int32 salvo = caster->HasAura(SPELL_MAGE_ARCANE_SALVO_TALENT) ? 1 : 0;
        if (AuraEffect const* crystal = caster->GetAuraEffect(SPELL_MAGE_FOCUSING_CRYSTAL, EFFECT_0))
            if (roll_chance(crystal->GetAmount()))
                if (AuraEffect const* more = caster->GetAuraEffect(SPELL_MAGE_FOCUSING_CRYSTAL, EFFECT_1))
                    salvo += more->GetAmount();
        if (_overpowered)
            if (AuraEffect const* more = caster->GetAuraEffect(SPELL_MAGE_OVERPOWERED_MISSILES_TALENT, EFFECT_1))
                salvo += more->GetAmount() + (caster->HasAura(SPELL_MAGE_SPELLFIRE_SALVO) ? 1 : 0);
        ArcaneProcs::AddArcaneSalvo(caster, salvo);

        // High Voltage 461248: effect 0's chance per wave of an Arcane Charge (461524).
        if (AuraEffect const* voltage = caster->GetAuraEffect(SPELL_MAGE_HIGH_VOLTAGE, EFFECT_0))
            if (roll_chance(voltage->GetAmount()))
                caster->CastSpell(caster, SPELL_MAGE_HIGH_VOLTAGE_ENERGIZE, TRIGGERED_FULL_MASK);

        // Pyrocosm 1260673: effect 0's chance per wave of a Meteorite on the target.
        if (AuraEffect const* pyrocosm = caster->GetAuraEffect(SPELL_MAGE_PYROCOSM, EFFECT_0))
            if (roll_chance(pyrocosm->GetAmount()))
                ArcaneProcs::CastMeteorite(caster, target, nullptr);
    }

    void PreventEmptyTrigger(AuraEffect const* /*aurEff*/)
    {
        PreventDefaultAction();
    }

    // Overpowered Missiles 1277009 empowers the channel that starts with it up and ends with that channel.
    void AfterApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (Unit* caster = GetCaster())
            _overpowered = caster->HasAura(SPELL_MAGE_OVERPOWERED_MISSILES);
    }

    // Arcane class set 2pc 1296581: effect 0's additional missiles. Its effect 2 shortens the wave period, but the
    // channel keeps its duration, so the additional waves are fired when a channel runs to its end; a clipped
    // channel fires none.
    void AfterRemove(AuraEffect const* aurEff, AuraEffectHandleModes /*mode*/)
    {
        Unit* caster = GetCaster();
        if (!caster)
            return;

        if (GetTargetApplication()->GetRemoveMode() == AURA_REMOVE_BY_EXPIRE && GetTarget()->IsAlive())
            if (AuraEffect const* set2pc = caster->GetAuraEffect(SPELL_MAGE_ARCANE_CLASS_SET_2PC, EFFECT_0))
            {
                for (int32 i = 0; i < set2pc->GetAmount(); ++i)
                    FireWave(caster, GetTarget(), aurEff);
                EmitSetBonus(caster, SPELL_MAGE_ARCANE_CLASS_SET_2PC, "missiles", set2pc->GetAmount());
            }

        if (_overpowered)
            caster->RemoveAurasDueToSpell(SPELL_MAGE_OVERPOWERED_MISSILES);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_mage_arcane_missiles::HandleWave, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_mage_arcane_missiles::PreventEmptyTrigger, EFFECT_1, SPELL_AURA_PERIODIC_TRIGGER_SPELL);
        AfterEffectApply += AuraEffectApplyFn(spell_mage_arcane_missiles::AfterApply, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY, AURA_EFFECT_HANDLE_REAL);
        AfterEffectRemove += AuraEffectRemoveFn(spell_mage_arcane_missiles::AfterRemove, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }

    bool _overpowered = false;
};

// 7268 - Arcane Missiles (the wave)
// Effect 1 is the 12 yd splash around the victim (half effect 0's coefficient). Aether Attunement 1243307 turns it on
// for effect 1's count of additional targets, the Overpowered Missiles 1277009 buff for its effect 1's count on top, the
// legacy Aether Attunement 453600 without a cap; without any of them the wave hits the victim alone. The victim takes
// effect 0 only.
class spell_mage_arcane_missiles_damage : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_1 } });
    }

    void FilterSplash(std::list<WorldObject*>& targets)
    {
        Unit const* caster = GetCaster();
        if (Unit* victim = GetExplTargetUnit())
            targets.remove(victim);

        if (caster->HasAura(SPELL_MAGE_AETHER_ATTUNEMENT))
            return;

        int32 additional = 0;
        if (AuraEffect const* attunement = caster->GetAuraEffect(SPELL_MAGE_AETHER_ATTUNEMENT_TALENT, EFFECT_1))
            additional = int32(attunement->GetAmount());
        if (AuraEffect const* overpowered = caster->GetAuraEffect(SPELL_MAGE_OVERPOWERED_MISSILES, EFFECT_1))
            additional += int32(overpowered->GetAmount());

        if (additional <= 0)
        {
            targets.clear();
            return;
        }

        Trinity::Containers::RandomResize(targets, additional);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_mage_arcane_missiles_damage::FilterSplash, EFFECT_1, TARGET_UNIT_DEST_AREA_ENEMY);
    }
};

// 195302 - Arcane Charge
class spell_mage_arcane_charge_clear : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MAGE_ARCANE_CHARGE });
    }

    void RemoveArcaneCharge(SpellEffIndex /*effIndex*/)
    {
        GetHitUnit()->RemoveAurasDueToSpell(SPELL_MAGE_ARCANE_CHARGE);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_mage_arcane_charge_clear::RemoveArcaneCharge, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// Keeps the Arcane Charge 36032 stacks (Arcane Blast / Arcane Barrage per-charge damage and cost) equal to
// the Arcane Charges power (16). Arcane Charge 190427 casts 36032 only when the power rises through 1/2/3/4 and its
// Loss effect clears it only at 0 (195302), so a drop that stops above 0 - the out-of-combat decay (PowerType 16
// RegenPeace), written by Player::Regenerate without SetPower - leaves the stacks high, and a far teleport removes the
// aura (LeaveWorld interrupt) while the power stays. This only corrects the count after every power-16 write and on
// entering a map; the DB2 triggers stay (at login they rebuild the unsaved aura from the restored power).
class spell_mage_arcane_charge_sync : public PlayerScript
{
public:
    spell_mage_arcane_charge_sync() : PlayerScript("spell_mage_arcane_charge_sync") { }

    void OnPowerChange(Player* player, Powers power, int32 oldValue, int32 /*newValue*/) override
    {
        if (power == POWER_ARCANE_CHARGES)
            Sync(player, player->IsInWorld() ? "world" : "load", oldValue);
    }

    void OnLogin(Player* player, bool /*firstLogin*/) override
    {
        if (player->GetClass() == CLASS_MAGE)
            Sync(player, "login", -1);
    }

    // 36032 carries the LeaveWorld interrupt flag, so Unit::RemoveFromWorld drops it on every far teleport (a dungeon
    // entry or exit) while the power stays: Map::AddPlayerToMap calls this once the player is back in world.
    void OnMapChanged(Player* player) override
    {
        if (player->GetClass() == CLASS_MAGE)
            Sync(player, "map", -1);
    }

private:
    static void Sync(Player* player, char const* phase, int32 oldValue)
    {
        int32 const charges = player->GetPower(POWER_ARCANE_CHARGES);
        Aura* charge = player->GetAura(SPELL_MAGE_ARCANE_CHARGE);
        int32 const stacks = charge ? charge->GetStackAmount() : 0;
        bool const inWorld = player->IsInWorld();

        // `Bot.Debug.SpellHits`: one row per correction, plus the power restore at load (before the player is in world,
        // where nothing is changed: the login call corrects it once the player is on the map) and the login reading.
        if ((stacks != charges || !inWorld || oldValue < 0) && ArcaneChargeRead::Wanted(player))
            BotEvent("Combat", "metrics", "arcane_sync").Bot(player).Str("phase", phase).Int("old", oldValue)
                .Int("charges", charges).Int("stacks", stacks).Bool("passive", player->HasAura(SPELL_MAGE_ARCANE_CHARGE_PASSIVE))
                .Emit();

        if (stacks == charges || !inWorld)
            return;

        if (charges <= 0 || !player->HasAura(SPELL_MAGE_ARCANE_CHARGE_PASSIVE))
        {
            player->RemoveAurasDueToSpell(SPELL_MAGE_ARCANE_CHARGE);
            return;
        }

        if (!charge)
            charge = player->AddAura(SPELL_MAGE_ARCANE_CHARGE, player);
        if (charge)
            charge->SetStackAmount(uint8(std::min<int32>(charges, charge->GetSpellInfo()->StackAmount)));
    }
};

// 1449 - Arcane Explosion
class spell_mage_arcane_explosion : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        if (!ValidateSpellInfo({ SPELL_MAGE_ARCANE_MAGE, SPELL_MAGE_REVERBERATE }))
            return false;

        if (!ValidateSpellEffect({ { spellInfo->Id, EFFECT_1 } }))
            return false;

        return spellInfo->GetEffect(EFFECT_1).IsEffect(SPELL_EFFECT_SCHOOL_DAMAGE);
    }

    void CheckRequiredAuraForBaselineEnergize(SpellEffIndex effIndex)
    {
        if (!GetUnitTargetCountForEffect(EFFECT_1) || !GetCaster()->HasAura(SPELL_MAGE_ARCANE_MAGE))
            PreventHitDefaultEffect(effIndex);
    }

    void HandleReverberate(SpellEffIndex effIndex)
    {
        bool procTriggered = [&]()
        {
            Unit const* caster = GetCaster();
            AuraEffect const* triggerChance = caster->GetAuraEffect(SPELL_MAGE_REVERBERATE, EFFECT_0);
            if (!triggerChance)
                return false;

            AuraEffect const* requiredTargets = caster->GetAuraEffect(SPELL_MAGE_REVERBERATE, EFFECT_1);
            if (!requiredTargets)
                return false;

            return GetUnitTargetCountForEffect(EFFECT_1) >= requiredTargets->GetAmount() && roll_chance(triggerChance->GetAmount());
        }();

        if (!procTriggered)
            PreventHitDefaultEffect(effIndex);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_mage_arcane_explosion::CheckRequiredAuraForBaselineEnergize, EFFECT_0, SPELL_EFFECT_ENERGIZE);
        OnEffectHitTarget += SpellEffectFn(spell_mage_arcane_explosion::HandleReverberate, EFFECT_2, SPELL_EFFECT_ENERGIZE);
    }
};

// The absorb of Blazing Barrier 235313, Prismatic Barrier 235450 and Ice Barrier 11426: a share of maximum health, raised by Versatility
static SpellEffectValue GetMageBarrierAmount(Unit const* mage, SpellEffectInfo const& healthPct)
{
    SpellEffectValue amount = CalculatePct(SpellEffectValue(mage->GetMaxHealth()), healthPct.CalcValue(mage));
    if (Player const* player = mage->ToPlayer())
        AddPct(amount, player->GetRatingBonusValue(CR_VERSATILITY_DAMAGE_DONE) + player->GetTotalAuraModifier(SPELL_AURA_MOD_VERSATILITY));
    return amount;
}

// 235313 - Blazing Barrier
class spell_mage_blazing_barrier : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MAGE_BLAZING_BARRIER_TRIGGER });
    }

    void CalculateAmount(AuraEffect const* /*aurEff*/, SpellEffectValue& amount, bool& canBeRecalculated)
    {
        canBeRecalculated = false;
        amount = GetMageBarrierAmount(GetUnitOwner(), GetEffectInfo(EFFECT_1));
    }

    void HandleProc(AuraEffect* /*aurEff*/, ProcEventInfo& eventInfo)
    {
        PreventDefaultAction();
        Unit* caster = eventInfo.GetDamageInfo()->GetVictim();
        Unit* target = eventInfo.GetDamageInfo()->GetAttacker();

        if (caster && target)
            caster->CastSpell(target, SPELL_MAGE_BLAZING_BARRIER_TRIGGER, true);
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_mage_blazing_barrier::CalculateAmount, EFFECT_0, SPELL_AURA_SCHOOL_ABSORB);
        OnEffectProc += AuraEffectProcFn(spell_mage_blazing_barrier::HandleProc, EFFECT_1, SPELL_AURA_DUMMY);
    }
};

// 11426 - Ice Barrier, 235313 - Blazing Barrier, 235450 - Prismatic Barrier
// Energized Barriers 386828: "Casting [the] Barrier removes all snare effects."
class spell_mage_energized_barriers : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MAGE_ENERGIZED_BARRIERS });
    }

    void HandleCast() const
    {
        if (GetCaster()->HasAura(SPELL_MAGE_ENERGIZED_BARRIERS))
            GetCaster()->RemoveMovementImpairingAuras(false);
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_mage_energized_barriers::HandleCast);
    }
};

// 190356 - Blizzard
// 4658 - AreaTrigger Create Properties
struct areatrigger_mage_blizzard : AreaTriggerAI
{
    areatrigger_mage_blizzard(AreaTrigger* areatrigger) : AreaTriggerAI(areatrigger), _tickTimer(TICK_PERIOD) { }

    static constexpr Milliseconds TICK_PERIOD = Milliseconds(1000);

    void OnUpdate(uint32 diff) override
    {
        _tickTimer -= Milliseconds(diff);

        while (_tickTimer <= 0s)
        {
            if (Unit* caster = at->GetCaster())
                caster->CastSpell(at->GetPosition(), SPELL_MAGE_BLIZZARD_DAMAGE);

            _tickTimer += TICK_PERIOD;
        }
    }

private:
    Milliseconds _tickTimer;
};

// 190357 - Blizzard (Damage)
class spell_mage_blizzard_damage : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MAGE_BLIZZARD_SLOW });
    }

    void HandleSlow(SpellEffIndex /*effIndex*/)
    {
        GetCaster()->CastSpell(GetHitUnit(), SPELL_MAGE_BLIZZARD_SLOW, TRIGGERED_IGNORE_CAST_IN_PROGRESS);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_mage_blizzard_damage::HandleSlow, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 198063 - Burning Determination
class spell_mage_burning_determination : public AuraScript
{
    bool CheckProc(ProcEventInfo& eventInfo)
    {
        if (SpellInfo const* spellInfo = eventInfo.GetSpellInfo())
            if (spellInfo->GetAllEffectsMechanicMask() & ((1 << MECHANIC_INTERRUPT) | (1 << MECHANIC_SILENCE)))
                return true;

        return false;
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_mage_burning_determination::CheckProc);
    }
};

// 86949 - Cauterize
class spell_mage_cauterize : public SpellScript
{
    void SuppressSpeedBuff(SpellEffIndex effIndex)
    {
        PreventHitDefaultEffect(effIndex);
    }

    void Register() override
    {
        OnEffectLaunch += SpellEffectFn(spell_mage_cauterize::SuppressSpeedBuff, EFFECT_2, SPELL_EFFECT_TRIGGER_SPELL);
    }
};

class spell_mage_cauterize_AuraScript : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_2 } }) && ValidateSpellInfo
        ({
            SPELL_MAGE_CAUTERIZE_DOT,
            SPELL_MAGE_CAUTERIZED,
            spellInfo->GetEffect(EFFECT_2).TriggerSpell
        });
    }

    void HandleAbsorb(AuraEffect* /*aurEff*/, DamageInfo& dmgInfo, uint32& absorbAmount)
    {
        AuraEffect const* effect1 = GetEffect(EFFECT_1);
        if (!effect1 ||
            !GetTargetApplication()->HasEffect(EFFECT_1) ||
            dmgInfo.GetDamage() < GetTarget()->GetHealth() ||
            dmgInfo.GetDamage() > GetTarget()->GetMaxHealth() * 2 ||
            GetTarget()->HasAura(SPELL_MAGE_CAUTERIZED))
        {
            absorbAmount = 0;
            return;
        }

        PreventDefaultAction();
        GetTarget()->SetHealth(GetTarget()->CountPctFromMaxHealth(effect1->GetAmount()));
        GetTarget()->CastSpell(GetTarget(), GetEffectInfo(EFFECT_2).TriggerSpell, TRIGGERED_FULL_MASK);
        GetTarget()->CastSpell(GetTarget(), SPELL_MAGE_CAUTERIZE_DOT, TRIGGERED_FULL_MASK);
        GetTarget()->CastSpell(GetTarget(), SPELL_MAGE_CAUTERIZED, TRIGGERED_FULL_MASK);
    }

    void Register() override
    {
        OnEffectAbsorb += AuraEffectAbsorbOverkillFn(spell_mage_cauterize_AuraScript::HandleAbsorb, EFFECT_0);
    }
};

// 235219 - Cold Snap
class spell_mage_cold_snap : public SpellScript
{
    static uint32 constexpr SpellsToReset[] =
    {
        SPELL_MAGE_CONE_OF_COLD,
        SPELL_MAGE_ICE_BARRIER,
        SPELL_MAGE_ICE_BLOCK,
    };

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo(SpellsToReset) && ValidateSpellInfo({ SPELL_MAGE_FROST_NOVA });
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        for (uint32 spellId : SpellsToReset)
            GetCaster()->GetSpellHistory()->ResetCooldown(spellId, true);

        GetCaster()->GetSpellHistory()->RestoreCharge(sSpellMgr->AssertSpellInfo(SPELL_MAGE_FROST_NOVA, GetCastDifficulty())->ChargeCategoryId);
    }

    void Register() override
    {
        OnEffectHit += SpellEffectFn(spell_mage_cold_snap::HandleDummy, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

class CometStormEvent : public BasicEvent
{
public:
    CometStormEvent(Unit* caster, ObjectGuid originalCastId, Position const& dest) : _caster(caster), _originalCastId(originalCastId), _dest(dest), _count(0) { }

    bool Execute(uint64 time, uint32 /*diff*/) override
    {
        Position destPosition = {_dest.GetPositionX() + frand(-3.0f, 3.0f), _dest.GetPositionY() + frand(-3.0f, 3.0f), _dest.GetPositionZ()};
        _caster->CastSpell(destPosition, SPELL_MAGE_COMET_STORM_VISUAL,
            CastSpellExtraArgs(TRIGGERED_IGNORE_CAST_IN_PROGRESS).SetOriginalCastId(_originalCastId));
        ++_count;

        if (_count >= 7)
            return true;

        _caster->m_Events.AddEvent(this, Milliseconds(time) + randtime(100ms, 275ms));
        return false;
    }

private:
    Unit* _caster;
    ObjectGuid _originalCastId;
    Position _dest;
    uint8 _count;
};

// 153595 - Comet Storm (launch)
// Comet Storm! 1247778 replaces Ray of Frost with Comet Storm until Comet Storm is cast: the cast spends it, so the next
// press is Ray of Frost again, on its own cooldown
class spell_mage_comet_storm : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MAGE_COMET_STORM_VISUAL, SPELL_MAGE_COMET_STORM_OVERRIDE });
    }

    void EffectHit(SpellEffIndex /*effIndex*/)
    {
        GetCaster()->m_Events.AddEventAtOffset(new CometStormEvent(GetCaster(), GetSpell()->m_castId, *GetHitDest()), randtime(100ms, 275ms));
    }

    void SpendOverride() const
    {
        GetCaster()->RemoveAurasDueToSpell(SPELL_MAGE_COMET_STORM_OVERRIDE);
    }

    void Register() override
    {
        OnEffectHit += SpellEffectFn(spell_mage_comet_storm::EffectHit, EFFECT_0, SPELL_EFFECT_DUMMY);
        AfterCast += SpellCastFn(spell_mage_comet_storm::SpendOverride);
    }
};

// 1247777 - Comet Storm (talent)
// its proc aura carries no spell filter: only a cast of Ray of Frost grants Comet Storm! 1247778
class spell_mage_comet_storm_talent : public AuraScript
{
    bool CheckProc(ProcEventInfo& eventInfo)
    {
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        return spellInfo && spellInfo->Id == SPELL_MAGE_RAY_OF_FROST;
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_mage_comet_storm_talent::CheckProc);
    }
};

// 228601 - Comet Storm (damage)
class spell_mage_comet_storm_damage : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MAGE_COMET_STORM_DAMAGE });
    }

    void HandleEffectHitTarget(SpellEffIndex /*effIndex*/)
    {
        GetCaster()->CastSpell(*GetHitDest(), SPELL_MAGE_COMET_STORM_DAMAGE,
            CastSpellExtraArgs(TRIGGERED_IGNORE_CAST_IN_PROGRESS).SetOriginalCastId(GetSpell()->m_originalCastId));
    }

    void Register() override
    {
        OnEffectHit += SpellEffectFn(spell_mage_comet_storm_damage::HandleEffectHitTarget, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 120 - Cone of Cold
class spell_mage_cone_of_cold : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MAGE_CONE_OF_COLD_SLOW });
    }

    void HandleSlow(SpellEffIndex /*effIndex*/)
    {
        GetCaster()->CastSpell(GetHitUnit(), SPELL_MAGE_CONE_OF_COLD_SLOW, true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_mage_cone_of_cold::HandleSlow, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 79684 - Clearcasting (Arcane)
// "Casting Arcane spells has a $s2% chance to grant access to Arcane Missiles". Effect 0 is a dummy aura with
// no trigger spell and effect 1 a plain dummy holding the chance, so the generated proc (PROC_FLAG_2_CAST_SUCCESSFUL,
// cast phase, not triggered) needs the spell filter, the roll and the buff here. The spells are the ones SimulationCraft
// marks `triggers.clearcasting`: Arcane Blast, Arcane Barrage, Arcane Explosion, Arcane Missiles, Touch of the Magi,
// Arcane Orb and Supernova.
class spell_mage_clearcasting : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ SPELL_MAGE_CLEARCASTING_BUFF }) && ValidateSpellEffect({ { spellInfo->Id, EFFECT_1 } });
    }

    bool CheckProc(AuraEffect const* /*aurEff*/, ProcEventInfo& eventInfo)
    {
        Spell const* spell = eventInfo.GetProcSpell();
        if (!spell || spell->IsTriggered())
            return false;

        switch (spell->GetSpellInfo()->Id)
        {
            case SPELL_MAGE_ARCANE_BLAST:
            case SPELL_MAGE_ARCANE_BARRAGE:
            case SPELL_MAGE_ARCANE_EXPLOSION:
            case SPELL_MAGE_ARCANE_MISSILES:
            case SPELL_MAGE_TOUCH_OF_THE_MAGI:
            case SPELL_MAGE_ARCANE_ORB:
            case SPELL_MAGE_SUPERNOVA:
                break;
            default:
                return false;
        }

        Unit* target = GetTarget();
        int32 const chance = GetSpellInfo()->GetEffect(EFFECT_1).CalcValue(target);
        bool const procced = roll_chance(chance);
        if (ArcaneChargeRead::Wanted(target))
            BotEvent("Combat", "metrics", "clearcasting_roll").Bot(target->ToPlayer()).UInt("spell", spell->GetSpellInfo()->Id)
                .Int("chance", chance).Bool("procced", procced).Bool("buff_up", target->HasAura(SPELL_MAGE_CLEARCASTING_BUFF)).Emit();
        return procced;
    }

    void HandleProc(AuraEffect* /*aurEff*/, ProcEventInfo& eventInfo)
    {
        // The default SPELL_AURA_DUMMY proc is the trigger-spell one, which only warns on TriggerSpell 0.
        PreventDefaultAction();

        Unit* target = GetTarget();

        // An Arcane Missiles cast that spends Clearcasting rolls in the same cast-phase proc pass that drops the buff's
        // one charge: a buff refreshed now would be the one dropped, so the new one goes up on the next update.
        Aura* buff = target->GetAura(SPELL_MAGE_CLEARCASTING_BUFF);
        Spell const* spell = eventInfo.GetProcSpell();
        if (buff && spell && spell->m_appliedMods.contains(buff))
        {
            target->m_Events.AddEventAtOffset([target]()
            {
                ArcaneProcs::GrantClearcasting(target, "base_arcane_missiles");
            }, 1ms);
            return;
        }

        ArcaneProcs::GrantClearcasting(target, spell ? (spell->GetSpellInfo()->Id == SPELL_MAGE_ARCANE_BARRAGE ? "base_arcane_barrage"
            : spell->GetSpellInfo()->Id == SPELL_MAGE_ARCANE_BLAST ? "base_arcane_blast" : spell->GetSpellInfo()->Id == SPELL_MAGE_ARCANE_MISSILES
            ? "base_arcane_missiles" : "base_other") : "base_other", spell);
    }

    void Register() override
    {
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_mage_clearcasting::CheckProc, EFFECT_0, SPELL_AURA_DUMMY);
        OnEffectProc += AuraEffectProcFn(spell_mage_clearcasting::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 190336 - Conjure Refreshment
class spell_mage_conjure_refreshment : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo
        ({
            SPELL_MAGE_CONJURE_REFRESHMENT,
            SPELL_MAGE_CONJURE_REFRESHMENT_TABLE
        });
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        if (Player* caster = GetCaster()->ToPlayer())
        {
            Group* group = caster->GetGroup();
            if (group)
                caster->CastSpell(caster, SPELL_MAGE_CONJURE_REFRESHMENT_TABLE, true);
            else
                caster->CastSpell(caster, SPELL_MAGE_CONJURE_REFRESHMENT, true);
        }
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_mage_conjure_refreshment::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 410939 - Ethereal Blink
class spell_mage_ethereal_blink : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MAGE_BLINK, SPELL_MAGE_SHIMMER });
    }

    void HandleProc(AuraEffect* aurEff, ProcEventInfo& procInfo)
    {
        PreventDefaultAction();

        // this proc only works for players because teleport relocation happens after an ACK
        GetTarget()->CastSpell(*procInfo.GetProcSpell()->m_targets.GetDst(), aurEff->GetSpellEffectInfo().TriggerSpell, CastSpellExtraArgs(aurEff)
            .SetTriggeringSpell(procInfo.GetProcSpell())
            .SetCustomArg(GetTarget()->GetPosition()));
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_mage_ethereal_blink::HandleProc, EFFECT_1, SPELL_AURA_PROC_TRIGGER_SPELL);
    }
};

// 410941 - Ethereal Blink
class spell_mage_ethereal_blink_triggered : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MAGE_BLINK, SPELL_MAGE_SHIMMER, SPELL_MAGE_SLOW })
            && ValidateSpellEffect({ { SPELL_MAGE_ETHEREAL_BLINK, EFFECT_3 } });
    }

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        Position const* src = std::any_cast<Position>(&GetSpell()->m_customArg);
        WorldLocation const* dst = GetExplTargetDest();
        if (!src || !dst)
        {
            targets.clear();
            return;
        }

        targets.remove_if([&](WorldObject* target)
        {
            return !target->IsInBetween(*src, *dst, (target->GetCombatReach() + GetCaster()->GetCombatReach()) / 2.0f);
        });

        AuraEffect const* reductionEffect = GetCaster()->GetAuraEffect(SPELL_MAGE_ETHEREAL_BLINK, EFFECT_2);
        if (!reductionEffect)
            return;

        FloatSeconds reduction = FloatSeconds(reductionEffect->GetAmount()) * targets.size();

        if (AuraEffect const* cap = GetCaster()->GetAuraEffect(SPELL_MAGE_ETHEREAL_BLINK, EFFECT_3))
            if (reduction > FloatSeconds(cap->GetAmount()))
                reduction = FloatSeconds(cap->GetAmount());

        if (reduction > 0s)
        {
            GetCaster()->GetSpellHistory()->ModifyCooldown(SPELL_MAGE_BLINK, -duration_cast<SpellHistory::Duration>(reduction));
            GetCaster()->GetSpellHistory()->ModifyCooldown(SPELL_MAGE_SHIMMER, -duration_cast<SpellHistory::Duration>(reduction));
        }
    }

    void TriggerSlow(SpellEffIndex /*effIndex*/)
    {
        SpellEffectValue effectivenessPct = 100;
        if (AuraEffect const* effectivenessEffect = GetCaster()->GetAuraEffect(SPELL_MAGE_ETHEREAL_BLINK, EFFECT_1))
            effectivenessPct = effectivenessEffect->GetAmount();

        SpellEffectValue slowPct = sSpellMgr->AssertSpellInfo(SPELL_MAGE_SLOW, DIFFICULTY_NONE)->GetEffect(EFFECT_0).CalcBaseValue(GetCaster(), GetHitUnit(), 0, -1);
        ApplyPct(slowPct, effectivenessPct);

        GetCaster()->CastSpell(GetHitUnit(), SPELL_MAGE_SLOW, CastSpellExtraArgs(GetSpell())
            .AddSpellMod(SPELLVALUE_BASE_POINT0, slowPct));
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_mage_ethereal_blink_triggered::FilterTargets, EFFECT_0, TARGET_UNIT_DEST_AREA_ENEMY);
        OnEffectHitTarget += SpellEffectFn(spell_mage_ethereal_blink_triggered::TriggerSlow, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 383395 - Feel the Burn
class spell_mage_feel_the_burn : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MAGE_FEEL_THE_BURN });
    }

    void CalcAmount(AuraEffect const* /*aurEff*/, SpellEffectValue& amount, bool& canBeRecalculated)
    {
        if (Unit* caster = GetCaster())
            if (AuraEffect const* valueHolder = caster->GetAuraEffect(SPELL_MAGE_FEEL_THE_BURN, EFFECT_0))
                amount = valueHolder->GetAmount();

        canBeRecalculated = false;
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_mage_feel_the_burn::CalcAmount, EFFECT_0, SPELL_AURA_MASTERY);
    }
};

// 383637 - Fiery Rush (attached to 190319 - Combustion)
class spell_mage_fiery_rush_aura : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MAGE_FIERY_RUSH_AURA });
    }

    void AfterRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/) const
    {
        GetTarget()->RemoveAurasDueToSpell(SPELL_MAGE_FIERY_RUSH_AURA);
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_mage_fiery_rush_aura::AfterRemove, EFFECT_4, SPELL_AURA_PERIODIC_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 112965 - Fingers of Frost
class spell_mage_fingers_of_frost : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MAGE_FINGERS_OF_FROST });
    }

    bool CheckFrostboltProc(AuraEffect const* aurEff, ProcEventInfo& eventInfo)
    {
        return eventInfo.GetSpellInfo() && eventInfo.GetSpellInfo()->IsAffected(SPELLFAMILY_MAGE, flag128(0, 0x2000000, 0, 0))
            && roll_chance(aurEff->GetAmount());
    }

    bool CheckFrozenOrbProc(AuraEffect const* aurEff, ProcEventInfo& eventInfo)
    {
        return eventInfo.GetSpellInfo() && eventInfo.GetSpellInfo()->IsAffected(SPELLFAMILY_MAGE, flag128(0, 0, 0x80, 0))
            && roll_chance(aurEff->GetAmount());
    }

    void Trigger(AuraEffect* aurEff, ProcEventInfo& eventInfo)
    {
        eventInfo.GetActor()->CastSpell(GetTarget(), SPELL_MAGE_FINGERS_OF_FROST, aurEff);
    }

    void Register() override
    {
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_mage_fingers_of_frost::CheckFrostboltProc, EFFECT_0, SPELL_AURA_DUMMY);
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_mage_fingers_of_frost::CheckFrozenOrbProc, EFFECT_1, SPELL_AURA_DUMMY);
        AfterEffectProc += AuraEffectProcFn(spell_mage_fingers_of_frost::Trigger, EFFECT_0, SPELL_AURA_DUMMY);
        AfterEffectProc += AuraEffectProcFn(spell_mage_fingers_of_frost::Trigger, EFFECT_1, SPELL_AURA_DUMMY);
    }
};

// 133 - Fireball
// 11366 - Pyroblast
class spell_mage_firestarter : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MAGE_FIRESTARTER });
    }

    void CalcCritChance(Unit const* victim, float& critChance)
    {
        if (AuraEffect const* aurEff = GetCaster()->GetAuraEffect(SPELL_MAGE_FIRESTARTER, EFFECT_0))
            if (victim->GetHealthPct() >= aurEff->GetAmount())
                critChance = 100.0f;
    }

    void Register() override
    {
        OnCalcCritChance += SpellOnCalcCritChanceFn(spell_mage_firestarter::CalcCritChance);
    }
};

// 321712 - Pyroblast
class spell_mage_firestarter_dots : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MAGE_FIRESTARTER });
    }

    void CalcCritChance(AuraEffect const* /*aurEff*/, Unit const* victim, float& critChance)
    {
        if (AuraEffect const* aurEff = GetCaster()->GetAuraEffect(SPELL_MAGE_FIRESTARTER, EFFECT_0))
            if (victim->GetHealthPct() >= aurEff->GetAmount())
                critChance = 100.0f;
    }

    void Register() override
    {
        DoEffectCalcCritChance += AuraEffectCalcCritChanceFn(spell_mage_firestarter_dots::CalcCritChance, EFFECT_ALL, SPELL_AURA_PERIODIC_DAMAGE);
    }
};

// 108853 - Fire Blast
// With Glorious Incandescence 451073 up, Fire Blast calls down 449394 effect 0's count of Meteorites on its target.
class spell_mage_fire_blast : public SpellScript
{
    void CalcCritChance(Unit const* /*victim*/, float& critChance)
    {
        critChance = 100.0f;
    }

    void HandleMeteorites() const
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        if (!target || !caster->HasAura(SPELL_MAGE_GLORIOUS_INCANDESCENCE_FIRE))
            return;
        caster->RemoveAurasDueToSpell(SPELL_MAGE_GLORIOUS_INCANDESCENCE_FIRE);
        int32 count = 0;
        if (AuraEffect const* talent = caster->GetAuraEffect(SPELL_MAGE_GLORIOUS_INCANDESCENCE, EFFECT_0))
            count = int32(talent->GetAmount());
        for (int32 i = 0; i < count; ++i)
            ArcaneProcs::CastMeteorite(caster, target, GetSpell());
    }

    void Register() override
    {
        OnCalcCritChance += SpellOnCalcCritChanceFn(spell_mage_fire_blast::CalcCritChance);
        AfterHit += SpellHitFn(spell_mage_fire_blast::HandleMeteorites);
    }
};

// 1254512 - Burn It All (attached to the Fire damage spells: 133, 108853, 11366, 2120, 1254851, 2948, 449569)
// "Combustion grants you $s1% of your critical strike chance as spell damage" (SimulationCraft midnight sc_mage.cpp: effect 1
// times the spell critical strike chance, the Combustion buff's value applied as spell damage).
class spell_mage_burn_it_all : public SpellScript
{
    bool Load() override
    {
        return GetCaster()->IsPlayer() && GetCaster()->HasAura(SPELL_MAGE_BURN_IT_ALL);
    }

    void CalculateDamage(SpellEffectInfo const& /*spellEffectInfo*/, Unit* /*victim*/, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
    {
        Player const* caster = GetCaster()->ToPlayer();
        if (!caster || !caster->HasAura(SPELL_MAGE_COMBUSTION))
            return;
        if (AuraEffect const* talent = caster->GetAuraEffect(SPELL_MAGE_BURN_IT_ALL, EFFECT_0))
            AddPct(pctMod, float(talent->GetAmount()) * caster->m_activePlayerData->SpellCritPercentage / 100.0f);
    }

    void Register() override
    {
        CalcDamage += SpellCalcDamageFn(spell_mage_burn_it_all::CalculateDamage);
    }
};

// 450746 - Scald (attached to 133 - Fireball and 2948 - Scorch)
// "Fireball always critically strikes enemies below $s3% health. When Fireball or Scorch damage an enemy below $s3% health,
// Fireball deals $s1% increased damage and Scorch deals $s2% increased damage."
class spell_mage_scald_execute : public SpellScript
{
    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_MAGE_SCALD);
    }

    bool InExecute(Unit const* victim) const
    {
        AuraEffect const* threshold = GetCaster()->GetAuraEffect(SPELL_MAGE_SCALD, EFFECT_2);
        return victim && threshold && victim->HealthBelowPct(int32(threshold->GetAmount()));
    }

    void CalcCritChance(Unit const* victim, float& critChance) const
    {
        if (GetSpellInfo()->Id == SPELL_MAGE_FIREBALL && InExecute(victim))
            critChance = 100.0f;
    }

    void CalculateDamage(SpellEffectInfo const& /*spellEffectInfo*/, Unit* victim, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
    {
        if (!InExecute(victim))
            return;
        if (AuraEffect const* bonus = GetCaster()->GetAuraEffect(SPELL_MAGE_SCALD, GetSpellInfo()->Id == SPELL_MAGE_FIREBALL ? EFFECT_0 : EFFECT_1))
            AddPct(pctMod, float(bonus->GetAmount()));
    }

    void Register() override
    {
        OnCalcCritChance += SpellOnCalcCritChanceFn(spell_mage_scald_execute::CalcCritChance);
        CalcDamage += SpellCalcDamageFn(spell_mage_scald_execute::CalculateDamage);
    }
};

// 451073 - Glorious Incandescence (Fire)
// The buff waits for the next Fire Blast (spell_mage_fire_blast spends it); no other spell consumes its charge.
class spell_mage_glorious_incandescence_fire : public AuraScript
{
    bool CheckProc(ProcEventInfo& /*eventInfo*/) const
    {
        return false;
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_mage_glorious_incandescence_fire::CheckProc);
    }
};

// 133 - Fireball
// Pyrocosm 1260673 (Fire): "Damage from Fireball has a $s2% chance to summon a Meteorite."
class spell_mage_fireball_pyrocosm : public SpellScript
{
    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_MAGE_PYROCOSM) && ArcaneProcs::IsFireMage(GetCaster());
    }

    void HandleHit() const
    {
        Unit* caster = GetCaster();
        if (Unit* target = GetHitUnit())
            if (AuraEffect const* chance = caster->GetAuraEffect(SPELL_MAGE_PYROCOSM, EFFECT_1))
                if (roll_chance(chance->GetAmount()))
                    ArcaneProcs::CastMeteorite(caster, target, GetSpell());
    }

    void Register() override
    {
        AfterHit += SpellHitFn(spell_mage_fireball_pyrocosm::HandleHit);
    }
};

// 205029 - Flame On
class spell_mage_flame_on : public AuraScript
{
   bool Validate(SpellInfo const* spellInfo) override
   {
       return ValidateSpellInfo({ SPELL_MAGE_FIRE_BLAST })
           && sSpellCategoryStore.HasRecord(sSpellMgr->AssertSpellInfo(SPELL_MAGE_FIRE_BLAST, DIFFICULTY_NONE)->ChargeCategoryId)
           && ValidateSpellEffect({ { spellInfo->Id, EFFECT_2 } });
   }

   void CalculateAmount(AuraEffect const* /*aurEff*/, SpellEffectValue& amount, bool& canBeRecalculated)
   {
       canBeRecalculated = false;
       amount = -GetPctOf<SpellEffectValue>(GetEffectInfo(EFFECT_2).CalcValue() * int32(IN_MILLISECONDS), sSpellCategoryStore.AssertEntry(sSpellMgr->AssertSpellInfo(SPELL_MAGE_FIRE_BLAST, DIFFICULTY_NONE)->ChargeCategoryId)->ChargeRecoveryTime);
   }

   void Register() override
   {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_mage_flame_on::CalculateAmount, EFFECT_1, SPELL_AURA_CHARGE_RECOVERY_MULTIPLIER);
   }
};

// 205037 - Flame Patch (attached to 2120 - Flamestrike)
class spell_mage_flame_patch : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MAGE_FLAME_PATCH_TALENT, SPELL_MAGE_FLAME_PATCH_AREATRIGGER });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_MAGE_FLAME_PATCH_TALENT);
    }

    void HandleFlamePatch() const
    {
        GetCaster()->CastSpell(GetExplTargetDest()->GetPosition(), SPELL_MAGE_FLAME_PATCH_AREATRIGGER, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell()
        });
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_mage_flame_patch::HandleFlamePatch);
    }
};

// 205470 - Flame Patch
// Id - 6122
struct at_mage_flame_patch : public AreaTriggerAI
{
    using AreaTriggerAI::AreaTriggerAI;

    void OnCreate(Spell const* /*creatingSpell*/) override
    {
        _scheduler.Schedule(1s, [this](TaskContext& task)
        {
            if (Unit* caster = at->GetCaster())
                caster->CastSpell(at->GetPosition(), SPELL_MAGE_FLAME_PATCH_DAMAGE, TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR);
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

// Brain Freeze 190446's damage bonus for the Flurry missiles 228354 of the Flurry cast that spent it. The aura's
// effect 1 modifies Flurry 44614 only (its class mask), while the damage is dealt by the missiles the cast triggers
// (effects 1-4 trigger 228596, which triggers 228354), so the bonus is held per caster for the missiles' flight.
// Casters on different maps update on different threads: the table is read and written under its mutex.
class FlurryBrainFreezeBonus
{
public:
    static constexpr uint32 MissileWindowMs = 2500;

    static void Set(ObjectGuid const& caster, int32 pct)
    {
        std::scoped_lock guard(_lock);
        _bonus[caster] = { pct, GameTime::GetGameTimeMS() + MissileWindowMs };
    }

    static int32 Get(ObjectGuid const& caster)
    {
        std::scoped_lock guard(_lock);
        auto itr = _bonus.find(caster);
        if (itr == _bonus.end())
            return 0;

        if (itr->second.second < GameTime::GetGameTimeMS())
        {
            _bonus.erase(itr);
            return 0;
        }

        return itr->second.first;
    }

private:
    static inline std::mutex _lock;
    static inline std::unordered_map<ObjectGuid, std::pair<int32, uint32>> _bonus;
};

// 44614 - Flurry
// The missiles are the client data's four trigger effects (228596 at 0, 400, 800 and 1200 ms); effect 0 is a dummy
// that carries the tooltip's count. A Brain Freeze 190446 up at the cast is spent by it (its proc entry) and its
// effect 1 percent is carried to the missiles.
class spell_mage_flurry : public SpellScript
{
    void CaptureBrainFreeze() const
    {
        Unit* caster = GetCaster();
        if (AuraEffect const* brainFreeze = caster->GetAuraEffect(SPELL_MAGE_BRAIN_FREEZE, EFFECT_1))
            FlurryBrainFreezeBonus::Set(caster->GetGUID(), brainFreeze->GetAmount());
        else
            FlurryBrainFreezeBonus::Set(caster->GetGUID(), 0);
    }

    void Register() override
    {
        BeforeCast += SpellCastFn(spell_mage_flurry::CaptureBrainFreeze);
    }
};

// Frost Splinters 443722 conjured by a Spellslinger: each one is its own missile, launched 100 ms after the previous one
// at the target it was conjured for.
class FrostSplinterEvent : public BasicEvent
{
public:
    FrostSplinterEvent(Unit* caster, ObjectGuid target, uint32 count) : _caster(caster), _target(target), _count(count) { }

    bool Execute(uint64 time, uint32 /*diff*/) override
    {
        Unit* target = ObjectAccessor::GetUnit(*_caster, _target);
        if (!target || !target->IsAlive() || !_caster->IsAlive())
            return true;

        _caster->CastSpell(target, SPELL_MAGE_FROST_SPLINTER, TRIGGERED_FULL_MASK);
        if (--_count == 0)
            return true;

        _caster->m_Events.AddEvent(this, Milliseconds(time) + 100ms);
        return false;
    }

private:
    Unit* _caster;
    ObjectGuid _target;
    uint32 _count;
};

// Conjures \a count Frost Splinters at \a target. While Splinterstorm 1247908 is up each splinter has Splinterstorm
// 443783's effect 1 percent chance to bring one more; Augury Abounds 1280165 adds effect 1 splinters at effect 0's
// percent chance per conjuring.
static void ConjureFrostSplinters(Unit* caster, Unit* target, uint32 count, std::string_view source)
{
    if (!count || !target)
        return;

    uint32 total = count;
    if (caster->HasAura(SPELL_MAGE_SPLINTERSTORM_BUFF))
        if (AuraEffect const* storm = caster->GetAuraEffect(SPELL_MAGE_SPLINTERSTORM, EFFECT_1))
            for (uint32 i = 0; i < count; ++i)
                if (roll_chance(storm->GetAmount()))
                    ++total;

    if (AuraEffect const* chance = caster->GetAuraEffect(SPELL_MAGE_AUGURY_ABOUNDS, EFFECT_0))
        if (roll_chance(chance->GetAmount()))
            if (AuraEffect const* burst = caster->GetAuraEffect(SPELL_MAGE_AUGURY_ABOUNDS, EFFECT_1))
                total += uint32(std::max(burst->GetAmountAsInt(), 0));

    TC_LOG_DEBUG("spells.mage", "Frost Splinter: '{}' conjures {} at '{}' ({}, {} before Splinterstorm and Augury Abounds)",
        caster->GetName(), total, target->GetName(), source, count);

    caster->m_Events.AddEventAtOffset(new FrostSplinterEvent(caster, target->GetGUID(), total), 1ms);
}

// 116 - Frostbolt, 44614 - Flurry, 199786 - Glacial Spike: Splintering Sorcery 443739
// A Frostbolt or Flurry cast conjures effect 1 Frost Splinters. Glacial Spike takes Frostbolt's button and conjures as
// it does, plus Signature Spell 470021's effect 1 more.
class spell_mage_splintering_sorcery : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MAGE_FROST_SPLINTER })
            && ValidateSpellEffect({ { SPELL_MAGE_SPLINTERING_SORCERY, EFFECT_1 }, { SPELL_MAGE_SIGNATURE_SPELL, EFFECT_1 } });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_MAGE_SPLINTERING_SORCERY);
    }

    void HandleAfterCast() const
    {
        Unit* caster = GetCaster();
        AuraEffect const* sorcery = caster->GetAuraEffect(SPELL_MAGE_SPLINTERING_SORCERY, EFFECT_1);
        if (!sorcery)
            return;

        int32 count = sorcery->GetAmountAsInt();
        if (GetSpellInfo()->Id == SPELL_MAGE_GLACIAL_SPIKE)
            if (AuraEffect const* signature = caster->GetAuraEffect(SPELL_MAGE_SIGNATURE_SPELL, EFFECT_1))
                count += signature->GetAmountAsInt();

        ConjureFrostSplinters(caster, GetExplTargetUnit(), uint32(std::max(count, 0)), "Splintering Sorcery");
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_mage_splintering_sorcery::HandleAfterCast);
    }
};

// 205021 - Ray of Frost: Splinterstorm 443783
// The cast applies Splinterstorm 1247908 to the mage; each damage tick conjures effect 2 Frost Splinters.
class spell_mage_splinterstorm_ray_of_frost : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MAGE_SPLINTERSTORM_BUFF })
            && ValidateSpellEffect({ { SPELL_MAGE_SPLINTERSTORM, EFFECT_2 } });
    }

    void HandleApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/) const
    {
        if (Unit* caster = GetCaster())
            if (caster->HasAura(SPELL_MAGE_SPLINTERSTORM))
                caster->CastSpell(caster, SPELL_MAGE_SPLINTERSTORM_BUFF, TRIGGERED_FULL_MASK);
    }

    void HandlePeriodic(AuraEffect const* /*aurEff*/) const
    {
        Unit* caster = GetCaster();
        if (!caster)
            return;

        if (AuraEffect const* storm = caster->GetAuraEffect(SPELL_MAGE_SPLINTERSTORM, EFFECT_2))
            ConjureFrostSplinters(caster, GetTarget(), uint32(std::max(storm->GetAmountAsInt(), 0)), "Splinterstorm");
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_mage_splinterstorm_ray_of_frost::HandleApply, EFFECT_0, SPELL_AURA_PERIODIC_DAMAGE, AURA_EFFECT_HANDLE_REAL);
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_mage_splinterstorm_ray_of_frost::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DAMAGE);
    }
};

// 443722 - Frost Splinter
// Spellfrost Teachings 444986: each hit takes effect 1 milliseconds off Frozen Orb's cooldown. Infused Splinters 1261080:
// each hit has effect 1 percent chance to apply effect 3 stacks of Freezing.
class spell_mage_frost_splinter : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MAGE_FROZEN_ORB, SPELL_MAGE_FREEZING })
            && ValidateSpellEffect({ { SPELL_MAGE_SPELLFROST_TEACHINGS, EFFECT_1 }, { SPELL_MAGE_INFUSED_SPLINTERS, EFFECT_3 } });
    }

    void HandleHit(SpellEffIndex /*effIndex*/) const
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();

        if (AuraEffect const* teachings = caster->GetAuraEffect(SPELL_MAGE_SPELLFROST_TEACHINGS, EFFECT_1))
            caster->GetSpellHistory()->ModifyCooldown(SPELL_MAGE_FROZEN_ORB, -Milliseconds(teachings->GetAmountAsInt()));

        if (AuraEffect const* infused = caster->GetAuraEffect(SPELL_MAGE_INFUSED_SPLINTERS, EFFECT_1))
            if (roll_chance(infused->GetAmount()))
                if (AuraEffect const* stacks = caster->GetAuraEffect(SPELL_MAGE_INFUSED_SPLINTERS, EFFECT_3))
                    for (int32 i = 0; i < stacks->GetAmountAsInt(); ++i)
                        caster->CastSpell(target, SPELL_MAGE_FREEZING, TRIGGERED_FULL_MASK);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_mage_frost_splinter::HandleHit, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 1262844 - Molten Chill
// The Frost talent: a Frostfire spell's direct damage applies Ignite 1262887, dealing effect 0 percent of that damage
// over its duration. A Frostfire spell is one whose school, after the mage's SPELL_AURA_MOD_ABILITY_SCHOOL_MASK auras
// that modify it (Heat Sink 1248002 makes Flurry Frostfire), holds both Fire and Frost. Ignite rolls its remaining
// damage into the new application. The talent's SPELL_ATTR3_CAN_PROC_FROM_PROCS with no class mask leaves it without
// generated proc data: its spell_proc row is required.
class spell_mage_molten_chill : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_MAGE_FROSTFIRE_IGNITE, EFFECT_0 } })
            && sSpellMgr->AssertSpellInfo(SPELL_MAGE_FROSTFIRE_IGNITE, DIFFICULTY_NONE)->GetEffect(EFFECT_0).GetPeriodicTickCount() > 0;
    }

    static bool IsFrostfire(Unit const* caster, SpellInfo const* spellInfo)
    {
        uint32 schoolMask = spellInfo->SchoolMask;
        for (AuraEffect const* schoolOverride : caster->GetAuraEffectsByType(SPELL_AURA_MOD_ABILITY_SCHOOL_MASK))
            if (schoolOverride->IsAffectingSpell(spellInfo))
                schoolMask = uint32(schoolOverride->GetMiscValue());

        return (schoolMask & SPELL_SCHOOL_MASK_FIRE) && (schoolMask & SPELL_SCHOOL_MASK_FROST);
    }

    bool CheckProc(ProcEventInfo& eventInfo) const
    {
        DamageInfo* damageInfo = eventInfo.GetDamageInfo();
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        if (!damageInfo || !damageInfo->GetDamage() || !spellInfo || spellInfo->Id == SPELL_MAGE_FROSTFIRE_IGNITE)
            return false;

        return IsFrostfire(GetTarget(), spellInfo);
    }

    void HandleProc(AuraEffect* aurEff, ProcEventInfo& eventInfo)
    {
        PreventDefaultAction();

        Unit* caster = GetTarget();
        Unit* target = eventInfo.GetActionTarget();
        if (!target)
            return;

        SpellEffectInfo const& igniteDot = sSpellMgr->AssertSpellInfo(SPELL_MAGE_FROSTFIRE_IGNITE, GetCastDifficulty())->GetEffect(EFFECT_0);
        SpellEffectValue amount = CalculatePct(SpellEffectValue(eventInfo.GetDamageInfo()->GetDamage()), aurEff->GetAmount()) / igniteDot.GetPeriodicTickCount();

        TC_LOG_DEBUG("spells.mage", "Molten Chill: '{}' {} dealt {} to '{}' -> Ignite {} at {} per tick",
            caster->GetName(), eventInfo.GetSpellInfo()->Id, eventInfo.GetDamageInfo()->GetDamage(), target->GetName(),
            uint32(SPELL_MAGE_FROSTFIRE_IGNITE), amount);

        CastSpellExtraArgs args(aurEff);
        args.AddSpellMod(SPELLVALUE_BASE_POINT0, amount);
        caster->CastSpell(target, SPELL_MAGE_FROSTFIRE_IGNITE, args);
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_mage_molten_chill::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_mage_molten_chill::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 116 - Frostbolt, 431044 - Frostfire Bolt: Brain Freeze 190447
// The talent has no proc data in the client: a Frostbolt or Frostfire Bolt cast has its effect 0 percent chance to
// restore the recharging Flurry charge and apply Brain Freeze 190446 (the next Flurry deals more damage).
class spell_mage_brain_freeze : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MAGE_BRAIN_FREEZE, SPELL_MAGE_FLURRY })
            && ValidateSpellEffect({ { SPELL_MAGE_BRAIN_FREEZE_TALENT, EFFECT_0 } });
    }

    void HandleAfterCast() const
    {
        Unit* caster = GetCaster();
        AuraEffect const* talent = caster->GetAuraEffect(SPELL_MAGE_BRAIN_FREEZE_TALENT, EFFECT_0);
        if (!talent || !roll_chance(talent->GetAmount()))
            return;

        caster->CastSpell(caster, SPELL_MAGE_BRAIN_FREEZE, CastSpellExtraArgs(TRIGGERED_FULL_MASK));
        if (SpellInfo const* flurry = sSpellMgr->GetSpellInfo(SPELL_MAGE_FLURRY, DIFFICULTY_NONE))
            caster->GetSpellHistory()->RestoreCharge(flurry->ChargeCategoryId);
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_mage_brain_freeze::HandleAfterCast);
    }
};

// 228354 - Flurry missile (damage)
//
// EFFECT_0 is the missile's school damage; the client data has no effect 1, so
// a binding to `EFFECT_1` would never run (the core reports "did not match dbc effect data"
// at boot) and Flurry would leave no Winter's Chill. It is also where the
// mastery's Freeze half belongs: the missiles are frost damage on a victim the
// spec already chilled.
class spell_mage_flurry_damage : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MAGE_WINTERS_CHILL, SPELL_MAGE_FREEZING, SPELL_MAGE_SHATTER });
    }

    void HandleDamage(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();

        if (int32 brainFreezePct = FlurryBrainFreezeBonus::Get(caster->GetGUID()))
            SetHitDamage(int32(CalculatePct(float(GetHitDamage()), 100 + brainFreezePct)));

        caster->CastSpell(target, SPELL_MAGE_WINTERS_CHILL, TRIGGERED_FULL_MASK);

        // Under the Shatter passive the missiles are the combo's second Freezing
        // source (the first is Frostbolt), which is what Ice Lance shatters.
        if (caster->HasAura(SPELL_MAGE_SHATTER))
        {
            caster->CastSpell(target, SPELL_MAGE_FREEZING, TRIGGERED_FULL_MASK);

            TC_LOG_DEBUG("spells", "Flurry missile: {} on '{}' under {} applies {} (mastery live +{:.2f}% via the aura's spell mods)",
                GetSpellInfo()->Id, target->GetName(), uint32(SPELL_MAGE_SHATTER),
                uint32(SPELL_MAGE_FREEZING), GetMasteryFreezeBonus(caster));
        }
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_mage_flurry_damage::HandleDamage, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 116 - Frostbolt
class spell_mage_frostbolt : public SpellScript
{
    bool Validate(SpellInfo const* /*spell*/) override
    {
        return ValidateSpellInfo({ SPELL_MAGE_CHILLED });
    }

    void HandleChilled()
    {
        if (Unit* target = GetHitUnit())
            GetCaster()->CastSpell(target, SPELL_MAGE_CHILLED, TRIGGERED_IGNORE_CAST_IN_PROGRESS);
    }

    void Register() override
    {
        OnHit += SpellHitFn(spell_mage_frostbolt::HandleChilled);
    }
};

// 199786 - Glacial Spike
//
// The button only exists while the Icicles transform is up, and the client data
// gives it nothing but a DUMMY effect: the damage (228600) and the Freezing the
// spender leaves behind are the server's job. Bound to the real effect 0
// (DUMMY), the same way Voltaic Blaze's Flame Shock
// application binds to its actual effect - binding a `SPELL_EFFECT_SCHOOL_DAMAGE`
// this spell does not have is the one mistake that silences a handler.
class spell_mage_glacial_spike : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MAGE_GLACIAL_SPIKE_DAMAGE, SPELL_MAGE_FREEZING, SPELL_MAGE_ICICLES_TRANSFORM });
    }

    void HandleSpike(SpellEffIndex /*effIndex*/) const
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();

        caster->CastSpell(target, SPELL_MAGE_GLACIAL_SPIKE_DAMAGE, TRIGGERED_FULL_MASK);

        uint8 const freezingStacks = GetShatterStacks(caster, EFFECT_2, GLACIAL_SPIKE_FREEZING_STACKS);
        for (uint8 stack = 0; stack < freezingStacks; ++stack)
            caster->CastSpell(target, SPELL_MAGE_FREEZING, TRIGGERED_FULL_MASK);

        TC_LOG_DEBUG("spells", "Glacial Spike: {} on '{}' -> {} + {} x {}", uint32(SPELL_MAGE_GLACIAL_SPIKE), target->GetName(),
            uint32(SPELL_MAGE_GLACIAL_SPIKE_DAMAGE), uint32(freezingStacks), uint32(SPELL_MAGE_FREEZING));
    }

    // The five Icicles are spent by the cast, so the action-bar override that
    // made this button castable goes with them (the icicles then build again
    // from zero; the passive's next tick starts a fresh stack).
    void HandleAfterCast() const
    {
        if (Player* player = GetCaster()->ToPlayer())
            player->RemoveAurasDueToSpell(SPELL_MAGE_ICICLES_TRANSFORM);

        // Flash Freeze 379993: the cast has effect 0's percent chance to grant Fingers of Frost.
        Unit* caster = GetCaster();
        if (AuraEffect const* flashFreeze = caster->GetAuraEffect(SPELL_MAGE_FLASH_FREEZE, EFFECT_0))
            if (roll_chance(flashFreeze->GetAmount()))
                caster->CastSpell(caster, SPELL_MAGE_FINGERS_OF_FROST, CastSpellExtraArgs(TRIGGERED_FULL_MASK));
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_mage_glacial_spike::HandleSpike, EFFECT_0, SPELL_EFFECT_DUMMY);
        AfterCast += SpellCastFn(spell_mage_glacial_spike::HandleAfterCast);
    }
};

// 1296586 - Mage Frost 12.1 Class Set 4pc
// Effect 1 triggers Rapid Refreezing 1310248 on a Glacial Spike cast. The chance is an accumulating one
// (SimulationCraft midnight sc_mage.cpp, `rapid_refreezing`): 20% on the first cast, 2.0116% more after every cast
// that did not proc, back to 20% after a proc.
class spell_mage_frost_class_set_4pc : public AuraScript
{
    static constexpr float BaseChance = 20.0f;
    static constexpr float ChanceStep = 2.0116149f;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MAGE_RAPID_REFREEZING, SPELL_MAGE_GLACIAL_SPIKE });
    }

    bool CheckProc(AuraEffect const* /*aurEff*/, ProcEventInfo& eventInfo)
    {
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        if (!spellInfo || spellInfo->Id != SPELL_MAGE_GLACIAL_SPIKE)
            return false;

        if (!roll_chance(BaseChance + ChanceStep * _misses))
        {
            ++_misses;
            return false;
        }

        _misses = 0;
        return true;
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo& /*eventInfo*/)
    {
        PreventDefaultAction();
        Unit* caster = GetTarget();
        caster->CastSpell(caster, SPELL_MAGE_RAPID_REFREEZING, CastSpellExtraArgs(aurEff).SetTriggerFlags(TRIGGERED_FULL_MASK));
        EmitSetBonus(caster, SPELL_MAGE_FROST_CLASS_SET_4PC, "rapid_refreezing", 1);
        TC_LOG_DEBUG("spells", "Rapid Refreezing: {} from {} on '{}'", uint32(SPELL_MAGE_RAPID_REFREEZING),
            uint32(SPELL_MAGE_FROST_CLASS_SET_4PC), caster->GetName());
    }

    void Register() override
    {
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_mage_frost_class_set_4pc::CheckProc, EFFECT_1, SPELL_AURA_PROC_TRIGGER_SPELL);
        OnEffectProc += AuraEffectProcFn(spell_mage_frost_class_set_4pc::HandleProc, EFFECT_1, SPELL_AURA_PROC_TRIGGER_SPELL);
    }

    uint32 _misses = 0;
};

// 1310248 - Rapid Refreezing
// Its periodic dummy (200 ms over 1 s) generates one Icicle per tick.
class spell_mage_rapid_refreezing : public AuraScript
{
    void HandlePeriodic(AuraEffect const* /*aurEff*/)
    {
        if (Player* player = GetTarget()->ToPlayer())
        {
            GrantIcicle(player, "Rapid Refreezing");
            EmitSetBonus(player, SPELL_MAGE_RAPID_REFREEZING, "icicle", 1);
        }
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_mage_rapid_refreezing::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 457735 - Heat Shimmer
class spell_mage_heat_shimmer : public AuraScript
{
    bool Validate(SpellInfo const* /*spell*/) override
    {
        return ValidateSpellInfo({ SPELL_MAGE_HEAT_SHIMMER });
    }

    static void HandleProc(AuraScript const&, AuraEffect const* /*aurEff*/, ProcEventInfo const& eventInfo)
    {
        eventInfo.GetActor()->CastSpell(eventInfo.GetActor(), SPELL_MAGE_HEAT_SHIMMER);
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_mage_heat_shimmer::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 2948 - Scorch
class spell_mage_heat_shimmer_remove : public SpellScript
{
    bool Validate(SpellInfo const* /*spell*/) override
    {
        return ValidateSpellInfo({ SPELL_MAGE_HEAT_SHIMMER });
    }

    void HandleHit() const
    {
        GetCaster()->RemoveAurasDueToSpell(SPELL_MAGE_HEAT_SHIMMER);
    }

    void Register() override
    {
        AfterHit += SpellHitFn(spell_mage_heat_shimmer_remove::HandleHit);
    }
};

// 44448 - Pyroblast Clearcasting Driver
class spell_mage_hot_streak : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo
        ({
            SPELL_MAGE_DRAGONS_BREATH,
            SPELL_MAGE_ALEXSTRASZAS_FURY,
            SPELL_MAGE_HOT_STREAK,
            SPELL_MAGE_HEATING_UP,
            SPELL_MAGE_PHOENIX_FLAMES_DAMAGE
        });
    }

    bool CheckProc(ProcEventInfo const& procEvent) const
    {
        Unit const* caster = GetTarget();
        switch (procEvent.GetSpellInfo()->Id)
        {
            case SPELL_MAGE_DRAGONS_BREATH:
                // talent requirement
                if (!caster->HasAura(SPELL_MAGE_ALEXSTRASZAS_FURY))
                    return false;
                break;
            case SPELL_MAGE_PHOENIX_FLAMES_DAMAGE:
                // primary target only
                if (procEvent.GetActionTarget()->GetGUID() != procEvent.GetProcSpell()->m_targets.GetObjectTargetGUID())
                    return false;
                break;
            default:
                break;
        }

        return true;
    }

    void HandleProc(ProcEventInfo const& eventInfo) const
    {
        Unit* caster = GetTarget();

        if (eventInfo.GetHitMask() & PROC_HIT_CRITICAL)
        {
            // A crit while Hot Streak! is up is wasted: it neither starts Heating Up nor refreshes anything.
            if (caster->HasAura(SPELL_MAGE_HOT_STREAK))
                return;

            CastSpellExtraArgs args;
            args.TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR;

            if (!caster->HasAura(SPELL_MAGE_HEATING_UP))
                caster->CastSpell(caster, SPELL_MAGE_HEATING_UP, args);
            else
            {
                caster->RemoveAura(SPELL_MAGE_HEATING_UP);
                caster->CastSpell(caster, SPELL_MAGE_HOT_STREAK, args);
                // Brainstorm 461261: gaining Hot Streak! grants an Intellect stack of 461531 that lasts its own duration.
                if (caster->HasAura(SPELL_MAGE_BRAINSTORM))
                    ArcaneProcs::AddOverlappingStacks(caster, SPELL_MAGE_BRAINSTORM_BUFF, 1);
            }
        }
        else if (Aura const* heatingUp = caster->GetAura(SPELL_MAGE_HEATING_UP))
        {
            // A non-crit removes Heating Up only once it has been up for more than 200 ms: a non-crit that lands right
            // after the crit that granted it (two spells landing together) keeps it.
            if (heatingUp->GetMaxDuration() - heatingUp->GetDuration() > 200)
                caster->RemoveAura(SPELL_MAGE_HEATING_UP);
        }
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_mage_hot_streak::CheckProc);
        OnProc += AuraProcFn(spell_mage_hot_streak::HandleProc);
    }
};

// 390218 - Overflowing Energy
// A primary-target hit of Arcane Barrage, Fireball or Frostbolt that does not crit adds a stack of 394195 (critical strike
// chance of that spell); a crit removes the stacks.
class spell_mage_overflowing_energy : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MAGE_OVERFLOWING_ENERGY_BUFF });
    }

    bool CheckProc(ProcEventInfo& eventInfo) const
    {
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        Spell const* spell = eventInfo.GetProcSpell();
        if (!spellInfo || !spell || !eventInfo.GetActionTarget())
            return false;

        switch (spellInfo->Id)
        {
            case SPELL_MAGE_ARCANE_BARRAGE:
            case SPELL_MAGE_FIREBALL_OVERFLOWING:
            case SPELL_MAGE_FROSTBOLT:
                break;
            default:
                return false;
        }

        return eventInfo.GetActionTarget()->GetGUID() == spell->m_targets.GetObjectTargetGUID();
    }

    void HandleProc(ProcEventInfo const& eventInfo) const
    {
        Unit* caster = GetTarget();
        if (eventInfo.GetHitMask() & PROC_HIT_CRITICAL)
            caster->RemoveAurasDueToSpell(SPELL_MAGE_OVERFLOWING_ENERGY_BUFF);
        else
            caster->CastSpell(caster, SPELL_MAGE_OVERFLOWING_ENERGY_BUFF, TRIGGERED_FULL_MASK);
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_mage_overflowing_energy::CheckProc);
        OnProc += AuraProcFn(spell_mage_overflowing_energy::HandleProc);
    }
};

// 48108 - Hot Streak! (attached to 11366 - Pyroblast, 2120 - Flamestrike and 1254851 - Flamestrike)
// Consuming Hot Streak! rolls Pyroclasm 269650; a cast-time Pyroblast or Flamestrike spends one Pyroclasm 269651 stack
// for its damage bonus (269651 effect 0).
class spell_mage_hot_streak_ignite_marker : public SpellScript
{
    bool Validate(SpellInfo const* /*spell*/) override
    {
        return ValidateSpellInfo({ SPELL_MAGE_HOT_STREAK, SPELL_MAGE_PYROCLASM_BUFF })
            && ValidateSpellEffect({ { SPELL_MAGE_PYROCLASM_BUFF, EFFECT_0 } });
    }

    int32 CalcCastTime(int32 castTime) override
    {
        Unit* caster = GetCaster();
        _affectedByHotStreak = GetSpell()->m_appliedMods.contains(caster->GetAura(SPELL_MAGE_HOT_STREAK));
        _pyroclasmPct = 0.0f;
        if (!_affectedByHotStreak && castTime > 0)
            if (AuraEffect const* pyroclasm = caster->GetAuraEffect(SPELL_MAGE_PYROCLASM_BUFF, EFFECT_0))
                _pyroclasmPct = float(pyroclasm->GetAmount());
        return castTime;
    }

    void CalculateDamage(SpellEffectInfo const& /*spellEffectInfo*/, Unit* /*victim*/, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
    {
        if (_pyroclasmPct > 0.0f)
            AddPct(pctMod, _pyroclasmPct);
    }

    // Mage Fire 12.1 Class Set 2pc 1296583: "Pyroclasm causes Flamestrike and Pyroblast to always critically strike."
    void CalcCritChance(Unit const* /*victim*/, float& critChance) const
    {
        if (_pyroclasmPct > 0.0f && GetCaster()->HasAura(SPELL_MAGE_FIRE_CLASS_SET_2PC))
            critChance = 100.0f;
    }

    void HandleAfterCast() const
    {
        Unit* caster = GetCaster();
        if (_pyroclasmPct > 0.0f)
            if (Aura* pyroclasm = caster->GetAura(SPELL_MAGE_PYROCLASM_BUFF))
                pyroclasm->ModStackAmount(-1);

        // Hyperthermia 383874: each Pyroblast or Flamestrike cast while it runs adds a 1242220 damage stack.
        if (caster->HasAura(SPELL_MAGE_HYPERTHERMIA))
            caster->CastSpell(caster, SPELL_MAGE_HYPERTHERMIA_DAMAGE, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_FULL_MASK,
                .TriggeringSpell = GetSpell()
            });

        if (!_affectedByHotStreak)
            return;

        HotStreakConsumed(caster, GetSpell());

        // Pyromaniac 451466: casting Pyroblast or Flamestrike while Hot Streak! is active has effect 0's chance to repeat
        // the cast half a second later as 460475 (Pyroblast) or 460476 (Flamestrike), whose own coefficients carry effect
        // 1's effectiveness. The repeat counts as consuming Hot Streak!.
        if (AuraEffect const* pyromaniac = caster->GetAuraEffect(SPELL_MAGE_PYROMANIAC, EFFECT_0))
            if (roll_chance(pyromaniac->GetAmount()))
            {
                bool const flamestrike = GetSpellInfo()->Id != SPELL_MAGE_PYROBLAST;
                Unit* target = GetExplTargetUnit();
                if (!flamestrike && !target)
                    return;

                HotStreakConsumed(caster, GetSpell(), false);
                ObjectGuid const targetGuid = target ? target->GetGUID() : ObjectGuid::Empty;
                Position const dest = GetExplTargetDest() ? GetExplTargetDest()->GetPosition() : caster->GetPosition();
                caster->m_Events.AddEventAtOffset([caster, targetGuid, dest, flamestrike]()
                {
                    if (flamestrike)
                        caster->CastSpell(dest, SPELL_MAGE_PYROMANIAC_FLAMESTRIKE, TRIGGERED_FULL_MASK);
                    else if (Unit* victim = ObjectAccessor::GetUnit(*caster, targetGuid); victim && victim->IsAlive() && caster->IsValidAttackTarget(victim))
                        caster->CastSpell(victim, SPELL_MAGE_PYROMANIAC_PYROBLAST, TRIGGERED_FULL_MASK);
                }, 500ms);
            }
    }

    // What consuming Hot Streak! grants: Mana Cascade, the Pyroclasm roll (not for a Pyromaniac repeat), Fired Up and
    // Spellfire Spheres.
    static void HotStreakConsumed(Unit* caster, Spell const* spell, bool rollPyroclasm = true)
    {
        // Mana Cascade 449293 (Fire): consuming Hot Streak! grants a haste stack of 449314.
        ArcaneProcs::AddManaCascade(caster, 1);

        if (rollPyroclasm)
            if (AuraEffect const* talent = caster->GetAuraEffect(SPELL_MAGE_PYROCLASM_TALENT, EFFECT_0))
                if (roll_chance(talent->GetAmount()))
                    caster->CastSpell(caster, SPELL_MAGE_PYROCLASM_BUFF, spell);

        // Fired Up 1257343: "Consuming Hot Streak has a $s1% chance to grant you a stack of Fired Up".
        // Gaining it shortens the Fire Blast recharge by 1257349 effect 0 (milliseconds) and, with 1257348, extends a
        // running Combustion by 1257348 effect 1 (milliseconds).
        if (AuraEffect const* firedUp = caster->GetAuraEffect(SPELL_MAGE_FIRED_UP_TALENT, EFFECT_0))
            if (roll_chance(FiredUpChance(caster, firedUp->GetAmount())))
            {
                if (Aura const* combustion = caster->GetAura(SPELL_MAGE_COMBUSTION); combustion && caster->HasAura(SPELL_MAGE_FIRED_UP_COMBUSTION))
                    CombustionFiredUp(caster, combustion, 1);
                caster->CastSpell(caster, SPELL_MAGE_FIRED_UP_BUFF, spell);
                if (AuraEffect const* fireBlast = caster->GetAuraEffect(SPELL_MAGE_FIRED_UP_FIRE_BLAST, EFFECT_0))
                    caster->GetSpellHistory()->ModifyChargeRecoveryTime(sSpellMgr->AssertSpellInfo(SPELL_MAGE_FIRE_BLAST, DIFFICULTY_NONE)->ChargeCategoryId,
                        -Milliseconds(int32(fireBlast->GetAmount())));
                if (AuraEffect const* extend = caster->GetAuraEffect(SPELL_MAGE_FIRED_UP_COMBUSTION, EFFECT_1))
                    if (Aura* combustion = caster->GetAura(SPELL_MAGE_COMBUSTION))
                    {
                        int32 const duration = combustion->GetDuration() + int32(extend->GetAmount());
                        if (duration > combustion->GetMaxDuration())
                            combustion->SetMaxDuration(duration);
                        combustion->SetDuration(duration);
                    }
            }

        // Spellfire Spheres 448601 (Fire): "Consuming Hot Streak has a $s2% chance to conjure a Spellfire Sphere"; with
        // Glorious Incandescence 449394 the conjured sphere readies the Fire Blast Meteorite storm 451073.
        if (AuraEffect const* spheres = caster->GetAuraEffect(SPELL_MAGE_SPELLFIRE_SPHERES, EFFECT_1))
            if (roll_chance(spheres->GetAmount()))
            {
                caster->CastSpell(caster, SPELL_MAGE_SPELLFIRE_SPHERE, spell);
                if (caster->HasAura(SPELL_MAGE_GLORIOUS_INCANDESCENCE))
                    caster->CastSpell(caster, SPELL_MAGE_GLORIOUS_INCANDESCENCE_FIRE, spell);
            }
    }

    void Register() override
    {
        CalcDamage += SpellCalcDamageFn(spell_mage_hot_streak_ignite_marker::CalculateDamage);
        OnCalcCritChance += SpellOnCalcCritChanceFn(spell_mage_hot_streak_ignite_marker::CalcCritChance);
        AfterCast += SpellCastFn(spell_mage_hot_streak_ignite_marker::HandleAfterCast);
    }

    // Fired Up 1257348: "Combustion significantly increases your chance of gaining Fired Up, reducing each time you gain
    // Fired Up". The per-gain chances inside one Combustion are SimulationCraft midnight sc_mage.cpp trigger_fired_up's
    // (logged on target dummies); DB2 carries no table.
    // Fired Up gains per caster inside the running Combustion (its cast id and apply time). Spells of different maps run on
    // different map update threads, so the shared table is read and written under its mutex.
    struct CombustionGains
    {
        ObjectGuid CastId;
        time_t ApplyTime = 0;
        int32 Gained = 0;
    };

    static int32 CombustionFiredUp(Unit const* caster, Aura const* combustion, int32 add = 0)
    {
        static std::mutex lock;
        static std::unordered_map<ObjectGuid, CombustionGains> states;
        std::scoped_lock guard(lock);
        CombustionGains& state = states[caster->GetGUID()];
        if (state.CastId != combustion->GetCastId() || state.ApplyTime != combustion->GetApplyTime())
            state = { combustion->GetCastId(), combustion->GetApplyTime(), 0 };
        state.Gained += add;
        return state.Gained;
    }

    static float FiredUpChance(Unit const* caster, SpellEffectValue baseChance)
    {
        static constexpr std::array<float, 6> combustionChance = { 89.7f, 61.6f, 37.3f, 20.1f, 10.9f, 7.28f };
        if (Aura const* combustion = caster->GetAura(SPELL_MAGE_COMBUSTION); combustion && caster->HasAura(SPELL_MAGE_FIRED_UP_COMBUSTION))
        {
            int32 const gained = CombustionFiredUp(caster, combustion);
            return gained < int32(combustionChance.size()) ? combustionChance[gained] : 0.0f;
        }
        return float(baseChance);
    }

    bool _affectedByHotStreak = false;
    float _pyroclasmPct = 0.0f;

public:
    static bool IsActive(Spell const* spell)
    {
        if (spell)
            if (spell_mage_hot_streak_ignite_marker const* script = spell->GetScript<spell_mage_hot_streak_ignite_marker>())
                return script->_affectedByHotStreak;
        return false;
    }
};

// 342344 - From the Ashes
// Each direct damage spell shortens the Fire Blast recharge by effect 0 (milliseconds, negative).
class spell_mage_from_the_ashes : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MAGE_FIRE_BLAST })
            && sSpellCategoryStore.HasRecord(sSpellMgr->AssertSpellInfo(SPELL_MAGE_FIRE_BLAST, DIFFICULTY_NONE)->ChargeCategoryId);
    }

    bool CheckProc(ProcEventInfo& eventInfo) const
    {
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        return spellInfo && spellInfo->HasEffect(SPELL_EFFECT_SCHOOL_DAMAGE) && eventInfo.GetDamageInfo();
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo& /*eventInfo*/) const
    {
        GetTarget()->GetSpellHistory()->ModifyChargeRecoveryTime(sSpellMgr->AssertSpellInfo(SPELL_MAGE_FIRE_BLAST, DIFFICULTY_NONE)->ChargeCategoryId,
            Milliseconds(int32(aurEff->GetAmount())));
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_mage_from_the_ashes::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_mage_from_the_ashes::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 386737 - Hyper Impact
class spell_mage_hyper_impact : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MAGE_SUPERNOVA });
    }

    void HandleProc(AuraEffect* /*aurEff*/, ProcEventInfo& eventInfo)
    {
        eventInfo.GetActor()->CastSpell(eventInfo.GetActionTarget(), SPELL_MAGE_SUPERNOVA, true);
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_mage_hyper_impact::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 11426 - Ice Barrier
class spell_mage_ice_barrier : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo
        ({
            SPELL_MAGE_CHILLED
        });
    }

    void CalculateAmount(AuraEffect const* /*aurEff*/, SpellEffectValue& amount, bool& canBeRecalculated) const
    {
        canBeRecalculated = false;
        amount = GetMageBarrierAmount(GetUnitOwner(), GetEffectInfo(EFFECT_1));
    }

    void HandleProc(AuraEffect* /*aurEff*/, ProcEventInfo& eventInfo)
    {
        Unit* caster = eventInfo.GetDamageInfo()->GetVictim();
        Unit* target = eventInfo.GetDamageInfo()->GetAttacker();

        if (caster && target)
            caster->CastSpell(target, SPELL_MAGE_CHILLED, true);
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_mage_ice_barrier::CalculateAmount, EFFECT_0, SPELL_AURA_SCHOOL_ABSORB);
        OnEffectProc += AuraEffectProcFn(spell_mage_ice_barrier::HandleProc, EFFECT_0, SPELL_AURA_SCHOOL_ABSORB);
    }
};

// 45438 - Ice Block
class spell_mage_ice_block : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MAGE_EVERWARM_SOCKS });
    }

    void PreventStunWithEverwarmSocks(WorldObject*& target)
    {
        if (GetCaster()->HasAura(SPELL_MAGE_EVERWARM_SOCKS))
            target = nullptr;
    }

    void PreventEverwarmSocks(WorldObject*& target)
    {
        if (!GetCaster()->HasAura(SPELL_MAGE_EVERWARM_SOCKS))
            target = nullptr;
    }

    void Register() override
    {
        OnObjectTargetSelect += SpellObjectTargetSelectFn(spell_mage_ice_block::PreventStunWithEverwarmSocks, EFFECT_0, TARGET_UNIT_CASTER);
        OnObjectTargetSelect += SpellObjectTargetSelectFn(spell_mage_ice_block::PreventEverwarmSocks, EFFECT_5, TARGET_UNIT_CASTER);
        OnObjectTargetSelect += SpellObjectTargetSelectFn(spell_mage_ice_block::PreventEverwarmSocks, EFFECT_6, TARGET_UNIT_CASTER);
    }
};

// Ice Lance - 30455
class spell_mage_ice_lance : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo
        ({
            SPELL_MAGE_ICE_LANCE_TRIGGER,
            SPELL_MAGE_THERMAL_VOID,
            SPELL_MAGE_ICY_VEINS,
            SPELL_MAGE_CHAIN_REACTION_DUMMY,
            SPELL_MAGE_CHAIN_REACTION,
            SPELL_MAGE_FINGERS_OF_FROST
        });
    }

    void IndexTarget(SpellEffIndex /*effIndex*/)
    {
        _orderedTargets.push_back(GetHitUnit()->GetGUID());
    }

    void HandleOnHit(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();

        std::ptrdiff_t index = std::distance(_orderedTargets.begin(), std::find(_orderedTargets.begin(), _orderedTargets.end(), target->GetGUID()));

        if (index == 0 // only primary target triggers these benefits
            && target->HasAuraState(AURA_STATE_FROZEN, GetSpellInfo(), caster))
        {
            // Thermal Void
            if (Aura const* thermalVoid = caster->GetAura(SPELL_MAGE_THERMAL_VOID))
                if (!thermalVoid->GetSpellInfo()->GetEffects().empty())
                    if (Aura* icyVeins = caster->GetAura(SPELL_MAGE_ICY_VEINS))
                        icyVeins->SetDuration(icyVeins->GetDuration() + thermalVoid->GetSpellInfo()->GetEffect(EFFECT_0).CalcValueAsInt(caster) * IN_MILLISECONDS);

            // Chain Reaction
            if (caster->HasAura(SPELL_MAGE_CHAIN_REACTION_DUMMY))
                caster->CastSpell(caster, SPELL_MAGE_CHAIN_REACTION, true);
        }

        // put target index for chain value multiplier into EFFECT_1 base points, otherwise triggered spell doesn't know which damage multiplier to apply
        CastSpellExtraArgs args;
        args.TriggerFlags = TRIGGERED_FULL_MASK;
        args.AddSpellMod(SPELLVALUE_BASE_POINT1, index);
        caster->CastSpell(target, SPELL_MAGE_ICE_LANCE_TRIGGER, args);

        if (index == 0)
            StrikeFracturedFrostTargets(caster, target);
    }

    // Fractured Frost 378448: Ice Lance strikes effect 0 more enemies the mage is fighting, within Ice Lance's range and
    // sight, the ones carrying more of the mage's Freezing first. Each takes the Ice Lance damage at effect 1 percent
    // (spell_mage_ice_lance_damage reads it from the target index) and shatters its own Freezing.
    void StrikeFracturedFrostTargets(Unit* caster, Unit* primary) const
    {
        AuraEffect const* fractured = caster->GetAuraEffect(SPELL_MAGE_FRACTURED_FROST, EFFECT_0);
        if (!fractured || fractured->GetAmountAsInt() <= 0)
            return;

        float const range = GetSpellInfo()->GetMaxRange(false, caster, GetSpell());
        std::list<Unit*> candidates;
        Trinity::AnyUnfriendlyUnitInObjectRangeCheck check(caster, caster, range);
        Trinity::UnitListSearcher searcher(caster, candidates, check);
        Cell::VisitAllObjects(caster, searcher, range);

        std::vector<std::pair<uint32, Unit*>> ranked;
        for (Unit* unit : candidates)
        {
            if (unit == primary || !caster->IsInCombatWith(unit) || !caster->IsValidAttackTarget(unit) || !caster->IsWithinLOSInMap(unit))
                continue;

            Aura const* freezing = unit->GetAura(SPELL_MAGE_FREEZING, caster->GetGUID());
            ranked.emplace_back(freezing ? freezing->GetStackAmount() : 0, unit);
        }

        std::stable_sort(ranked.begin(), ranked.end(), [caster](auto const& a, auto const& b)
        {
            if (a.first != b.first)
                return a.first > b.first;
            return caster->GetExactDist2dSq(a.second) < caster->GetExactDist2dSq(b.second);
        });

        int32 index = 0;
        for (auto const& [stacks, unit] : ranked)
        {
            if (index >= fractured->GetAmountAsInt())
                break;

            ++index;
            CastSpellExtraArgs args;
            args.TriggerFlags = TRIGGERED_FULL_MASK;
            args.AddSpellMod(SPELLVALUE_BASE_POINT1, index);
            caster->CastSpell(unit, SPELL_MAGE_ICE_LANCE_TRIGGER, args);
        }
    }

    void Register() override
    {
        OnEffectLaunchTarget += SpellEffectFn(spell_mage_ice_lance::IndexTarget, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
        OnEffectHitTarget += SpellEffectFn(spell_mage_ice_lance::HandleOnHit, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }

    std::vector<ObjectGuid> _orderedTargets;
};

// 228598 - Ice Lance
class spell_mage_ice_lance_damage : public SpellScript
{
    void ApplyDamageMultiplier(SpellEffIndex /*effIndex*/)
    {
        SpellValue const* spellValue = GetSpellValue();
        if (spellValue->CustomBasePointsMask & (1 << EFFECT_1))
        {
            int32 originalDamage = GetHitDamage();
            float targetIndex = float(spellValue->EffectBasePoints[EFFECT_1]);
            float amplitude = GetEffectInfo().CalcDamageMultiplier(GetCaster(), GetSpell());
            // Fractured Frost 378448's extra targets take effect 1 percent of the damage.
            if (AuraEffect const* fractured = GetCaster()->GetAuraEffect(SPELL_MAGE_FRACTURED_FROST, EFFECT_1))
                amplitude = float(fractured->GetAmount()) / 100.0f;
            float multiplier = std::pow(amplitude, targetIndex);
            SetHitDamage(int32(originalDamage * multiplier));
        }
    }

    // Freezing is the 12.1 Frost rotation: the Shatter
    // passive (1246769), Flurry's missiles and Glacial Spike stack it on the
    // victim, and the Ice Lance shatters what is there - one 1246949 hit per
    // stack.
    //
    // The mastery is *not* re-applied here: 1246752's effects are
    // `SPELL_AURA_ADD_PCT_MODIFIER` (and the by-spell-label variant), which the
    // core turns into spell mods on its own (`AuraEffect::CalculateSpellMod`),
    // so a percentage added by this script would be the bonus twice. Its live
    // amount is only reported, which is what makes the line usable as evidence
    // that the mastery is up.
    void HandleFreezingShatter(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();

        // The cleave companions carry their target index in EFFECT_1's base
        // points (the 30455 script puts it there); they take the reduced damage
        // and shatter the Freezing on their own target. A Fingers of Frost
        // charge pays for the primary hit only.
        bool const primary = GetSpellValue()->EffectBasePoints[EFFECT_1] == 0;

        uint8 stacks = 0;
        char const* source = nullptr;

        Aura* fingers = primary ? caster->GetAura(SPELL_MAGE_FINGERS_OF_FROST) : nullptr;
        if (fingers)
        {
            // A Fingers of Frost charge pays for Ice Lance's four stacks without
            // touching the Freezing the victim is carrying.
            if (fingers->GetStackAmount() <= 1)
                caster->RemoveAurasDueToSpell(SPELL_MAGE_FINGERS_OF_FROST);
            else
                fingers->ModStackAmount(-1);

            stacks = GetShatterStacks(caster, EFFECT_3, ICE_LANCE_SHATTER_STACKS);
            source = "Fingers of Frost";
        }
        else if (Aura* freezing = target->GetAura(SPELL_MAGE_FREEZING, caster->GetGUID()))
        {
            stacks = uint8(std::min<int32>(freezing->GetStackAmount(), GetShatterStacks(caster, EFFECT_3, ICE_LANCE_SHATTER_STACKS)));

            if (stacks >= freezing->GetStackAmount())
                target->RemoveAurasDueToSpell(SPELL_MAGE_FREEZING, caster->GetGUID());
            else
                freezing->ModStackAmount(-int32(stacks));

            source = "Freezing";
        }

        if (!stacks)
            return;

        // Force of Will 444719: a Frost Splinter for every effect 2 stacks shattered from the primary target.
        if (AuraEffect const* forceOfWill = caster->GetAuraEffect(SPELL_MAGE_FORCE_OF_WILL, EFFECT_2))
            if (primary && forceOfWill->GetAmountAsInt() > 0)
                ConjureFrostSplinters(caster, target, stacks / uint32(forceOfWill->GetAmountAsInt()), "Force of Will");

        TC_LOG_DEBUG("spells", "Ice Lance: {} on '{}' shatters {} x {} outward ({}) -> {} x {} (mastery live +{:.2f}%)",
            uint32(SPELL_MAGE_ICE_LANCE_TRIGGER), target->GetName(), uint32(stacks), uint32(SPELL_MAGE_FREEZING),
            source, uint32(stacks), uint32(SPELL_MAGE_SHATTER_DAMAGE), GetMasteryShatterBonus(caster));

        for (uint8 stack = 0; stack < stacks; ++stack)
            caster->CastSpell(target, SPELL_MAGE_SHATTER_DAMAGE, TRIGGERED_FULL_MASK);

        // Frost class set 2pc 1296585: effect 1's chance per Freezing stack shattered to generate an Icicle.
        if (Player* player = caster->ToPlayer())
            if (AuraEffect const* set2pc = caster->GetAuraEffect(SPELL_MAGE_FROST_CLASS_SET_2PC, EFFECT_1))
                for (uint8 stack = 0; stack < stacks; ++stack)
                    if (roll_chance(set2pc->GetAmount()))
                    {
                        GrantIcicle(player, "Frost class set 2pc");
                        EmitSetBonus(caster, SPELL_MAGE_FROST_CLASS_SET_2PC, "icicle", 1);
                    }
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_mage_ice_lance_damage::ApplyDamageMultiplier, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
        OnEffectHitTarget += SpellEffectFn(spell_mage_ice_lance_damage::HandleFreezingShatter, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 1246832 - Icicles
//
// The Frost talent's passive is the whole icicle generator: its periodic tick
// (EFFECT_0 is a PERIODIC_DUMMY, every 6 s) is what stacks 205473 - the client
// data carries no chain from either spell to the other. At five stacks the
// client swaps the Frostbolt button for Glacial Spike, which is what 1222865 is
// (aura 332, the action-bar override, pointing at 199786) and what the rotation's
// Glacial Spike row is gated on, so the stack aura is *consumed* as the
// transform takes over - the shape of the 12.1 port this is modelled on.
class spell_mage_icicles : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MAGE_ICICLES_STACKS, SPELL_MAGE_ICICLES_TRANSFORM, SPELL_MAGE_GLACIAL_SPIKE });
    }

    void HandlePeriodic(AuraEffect const* /*aurEff*/)
    {
        Player* player = GetTarget()->ToPlayer();
        if (!player || !player->IsInCombat())
            return;

        GrantIcicle(player, "Icicles passive");
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_mage_icicles::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 12846 - Ignite
class spell_mage_ignite : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MAGE_HOT_STREAK, SPELL_MAGE_PYROBLAST, SPELL_MAGE_FLAMESTRIKE })
            && ValidateSpellEffect({ { SPELL_MAGE_IGNITE, EFFECT_0 } })
            && sSpellMgr->AssertSpellInfo(SPELL_MAGE_IGNITE, DIFFICULTY_NONE)->GetEffect(EFFECT_0).GetPeriodicTickCount() > 0;
    }

    bool CheckProc(ProcEventInfo& eventInfo)
    {
        DamageInfo* damageInfo = eventInfo.GetDamageInfo();
        return damageInfo && damageInfo->GetDamage();
    }

    void HandleProc(AuraEffect* aurEff, ProcEventInfo& eventInfo)
    {
        PreventDefaultAction();

        SpellEffectInfo const& igniteDot = sSpellMgr->AssertSpellInfo(SPELL_MAGE_IGNITE, GetCastDifficulty())->GetEffect(EFFECT_0);
        SpellEffectValue pct = aurEff->GetAmount();

        Unit* caster = eventInfo.GetActor();
        Unit* target = eventInfo.GetActionTarget();

        // Hot Streak! doubles the Ignite of the Pyroblast or Flamestrike that consumes it; Inflame 417467 adds effect 0's
        // percent on top.
        if (spell_mage_hot_streak_ignite_marker::IsActive(eventInfo.GetProcSpell()))
        {
            pct *= 2;
            if (AuraEffect const* inflame = caster->GetAuraEffect(SPELL_MAGE_INFLAME, EFFECT_0))
                AddPct(pct, inflame->GetAmount());
        }

        // Slow Burn 383967: while Combustion is up, Ignite is applied at effect 1's percent increased effectiveness.
        if (caster->HasAura(SPELL_MAGE_COMBUSTION))
            if (AuraEffect const* slowBurn = caster->GetAuraEffect(SPELL_MAGE_SLOW_BURN, EFFECT_1))
                AddPct(pct, slowBurn->GetAmount());

        // Controlled Destruction 383669: each Fireball, Pyroblast or Flamestrike hit adds a 453268 stack on the target, and
        // each stack raises the Ignite the target takes by effect 1 / 100 percent.
        if (AuraEffect const* controlled = caster->GetAuraEffect(SPELL_MAGE_CONTROLLED_DESTRUCTION, EFFECT_1))
        {
            if (Aura const* stacks = target->GetAura(SPELL_MAGE_CONTROLLED_DESTRUCTION_DEBUFF, caster->GetGUID()))
                AddPct(pct, stacks->GetStackAmount() * controlled->GetAmount() / 100.0);

            switch (eventInfo.GetSpellInfo()->Id)
            {
                case SPELL_MAGE_FIREBALL:
                case SPELL_MAGE_PYROBLAST:
                case SPELL_MAGE_FLAMESTRIKE:
                case SPELL_MAGE_FLAMESTRIKE_FUEL:
                    caster->CastSpell(target, SPELL_MAGE_CONTROLLED_DESTRUCTION_DEBUFF, TRIGGERED_FULL_MASK);
                    break;
                default:
                    break;
            }
        }

        SpellEffectValue amount = CalculatePct(eventInfo.GetDamageInfo()->GetDamage(), pct) / igniteDot.GetPeriodicTickCount();

        CastSpellExtraArgs args(aurEff);
        args.AddSpellMod(SPELLVALUE_BASE_POINT0, amount);
        caster->CastSpell(target, SPELL_MAGE_IGNITE, args);
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_mage_ignite::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_mage_ignite::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 1217359 - Ignition Burst (attached to 458964 - Heat Shimmer)
class spell_mage_ignition_burst : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MAGE_IGNITION_BURST });
    }

    bool Load() override
    {
        return !GetCaster()->HasAura(SPELL_MAGE_IGNITION_BURST);
    }

    static void PreventAura(SpellScript const&, WorldObject*& target)
    {
        target = nullptr;
    }

    void Register() override
    {
        OnObjectTargetSelect += SpellObjectTargetSelectFn(spell_mage_ignition_burst::PreventAura, EFFECT_1, TARGET_UNIT_CASTER);
    }
};

// 37447 - Improved Mana Gems
// 61062 - Improved Mana Gems
class spell_mage_imp_mana_gems : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MAGE_MANA_SURGE });
    }

    void HandleProc(AuraEffect* /*aurEff*/, ProcEventInfo& eventInfo)
    {
        PreventDefaultAction();
        eventInfo.GetActor()->CastSpell(nullptr, SPELL_MAGE_MANA_SURGE, true);
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_mage_imp_mana_gems::HandleProc, EFFECT_1, SPELL_AURA_DUMMY);
    }
};

// 383967 - Slow Burn (attached to 190319 - Combustion)
// Combustion grants mastery rating (its effect 1) equal to Slow Burn effect 0's percent of the critical strike rating,
// re-read on Combustion's 500 ms periodic effect 4.
class spell_mage_slow_burn : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { SPELL_MAGE_SLOW_BURN, EFFECT_0 }, { spellInfo->Id, EFFECT_4 } });
    }

    bool Load() override
    {
        return GetUnitOwner()->IsPlayer() && GetUnitOwner()->HasAura(SPELL_MAGE_SLOW_BURN);
    }

    void CalcAmount(AuraEffect const* /*aurEff*/, SpellEffectValue& amount, bool const& /*canBeRecalculated*/) const
    {
        amount = 0;
        if (AuraEffect const* slowBurn = GetUnitOwner()->GetAuraEffect(SPELL_MAGE_SLOW_BURN, EFFECT_0))
        {
            int32 critRating = GetUnitOwner()->ToPlayer()->m_activePlayerData->CombatRatings[CR_CRIT_SPELL];
            amount = CalculatePct(critRating, slowBurn->GetAmount());
        }
    }

    void UpdatePeriodic(AuraEffect const* aurEff) const
    {
        if (AuraEffect* bonus = GetEffect(EFFECT_1))
            bonus->RecalculateAmount(aurEff);
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_mage_slow_burn::CalcAmount, EFFECT_1, SPELL_AURA_MOD_RATING);
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_mage_slow_burn::UpdatePeriodic, EFFECT_4, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 383604 - Improved Scorch
class spell_mage_improved_scorch : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MAGE_IMPROVED_SCORCH, SPELL_MAGE_HEAT_SHIMMER });
    }

    static bool CheckProc(AuraScript const&, AuraEffect const* aurEff, ProcEventInfo const& eventInfo)
    {
        return eventInfo.GetActionTarget()->HealthBelowPct(aurEff->GetAmount()) || eventInfo.GetActor()->HasAura(SPELL_MAGE_HEAT_SHIMMER);
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo const& eventInfo) const
    {
        eventInfo.GetActor()->CastSpell(eventInfo.GetActionTarget(), SPELL_MAGE_IMPROVED_SCORCH, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringAura = aurEff
        });
    }

    void Register() override
    {
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_mage_improved_scorch::CheckProc, EFFECT_0, SPELL_AURA_DUMMY);
        OnEffectProc += AuraEffectProcFn(spell_mage_improved_scorch::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 1463 - Incanter's Flow
class spell_mage_incanters_flow : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MAGE_INCANTERS_FLOW });
    }

    void HandlePeriodicTick(AuraEffect const* /*aurEff*/)
    {
        // Incanter's flow should not cycle out of combat
        if (!GetTarget()->IsInCombat())
            return;

        if (Aura* aura = GetTarget()->GetAura(SPELL_MAGE_INCANTERS_FLOW))
        {
            uint32 stacks = aura->GetStackAmount();

            // Force always to values between 1 and 5
            if ((modifier == -1 && stacks == 1) || (modifier == 1 && stacks == 5))
            {
                modifier *= -1;
                return;
            }

            aura->ModStackAmount(modifier);
        }
        else
            GetTarget()->CastSpell(GetTarget(), SPELL_MAGE_INCANTERS_FLOW, true);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_mage_incanters_flow::HandlePeriodicTick, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }

private:
    int8 modifier = 1;
};

// 44457 - Living Bomb
class spell_mage_living_bomb : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MAGE_LIVING_BOMB_PERIODIC });
    }

    void HandleDummy(SpellEffIndex effIndex)
    {
        PreventHitDefaultEffect(effIndex);
        GetCaster()->CastSpell(GetHitUnit(), SPELL_MAGE_LIVING_BOMB_PERIODIC, CastSpellExtraArgs(TRIGGERED_FULL_MASK).AddSpellMod(SPELLVALUE_BASE_POINT1, 1));
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_mage_living_bomb::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 44461 - Living Bomb
class spell_mage_living_bomb_explosion : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return spellInfo->NeedsExplicitUnitTarget() && ValidateSpellInfo({ SPELL_MAGE_LIVING_BOMB_PERIODIC });
    }

    void HandleSpread(SpellEffIndex /*effIndex*/)
    {
        if (GetSpellValue()->EffectBasePoints[EFFECT_0] > 0 && GetHitUnit() != GetExplTargetUnit())
            GetCaster()->CastSpell(GetHitUnit(), SPELL_MAGE_LIVING_BOMB_PERIODIC, CastSpellExtraArgs(TRIGGERED_FULL_MASK).AddSpellMod(SPELLVALUE_BASE_POINT1, 0));
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_mage_living_bomb_explosion::HandleSpread, EFFECT_1, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 217694 - Living Bomb
class spell_mage_living_bomb_periodic : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MAGE_LIVING_BOMB_EXPLOSION });
    }

    void AfterRemove(AuraEffect const* aurEff, AuraEffectHandleModes /*mode*/)
    {
        if (GetTargetApplication()->GetRemoveMode() != AURA_REMOVE_BY_EXPIRE)
            return;

        if (Unit* caster = GetCaster())
            caster->CastSpell(GetTarget(), SPELL_MAGE_LIVING_BOMB_EXPLOSION, CastSpellExtraArgs(TRIGGERED_FULL_MASK).AddSpellMod(SPELLVALUE_BASE_POINT0, aurEff->GetAmount()));
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_mage_living_bomb_periodic::AfterRemove, EFFECT_1, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 153561 - Meteor
class spell_mage_meteor : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MAGE_METEOR_AREATRIGGER });
    }

    void EffectHit(SpellEffIndex /*effIndex*/)
    {
        GetCaster()->CastSpell(*GetHitDest(), SPELL_MAGE_METEOR_AREATRIGGER, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell()
        });
    }

    void Register() override
    {
        OnEffectHit += SpellEffectFn(spell_mage_meteor::EffectHit, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 177345 - Meteor
// Id - 3467
struct at_mage_meteor : public AreaTriggerAI
{
    using AreaTriggerAI::AreaTriggerAI;

    void OnRemove() override
    {
        if (Unit* caster = at->GetCaster())
            caster->CastSpell(at->GetPosition(), SPELL_MAGE_METEOR_MISSILE);
    }
};

// 175396 - Meteor Burn
// Id - 1712
struct at_mage_meteor_burn : public AreaTriggerAI
{
    using AreaTriggerAI::AreaTriggerAI;

    void OnUnitEnter(Unit* unit) override
    {
        if (Unit* caster = at->GetCaster())
            if (caster->IsValidAttackTarget(unit))
                caster->CastSpell(unit, SPELL_MAGE_METEOR_BURN_DAMAGE, TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR);
    }

    void OnUnitExit(Unit* unit, AreaTriggerExitReason /*reason*/) override
    {
        unit->RemoveOwnedAura(SPELL_MAGE_METEOR_BURN_DAMAGE, at->GetCasterGuid());
    }
};

// 55342 - Mirror Image
// The images are summoned by 321686, as many as effect 1 says. "Taking direct damage will cause one of your images to dissipate."
class spell_mage_mirror_image : public SpellScript
{
    static constexpr float IMAGE_DISTANCE = 2.0f;

    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ SPELL_MAGE_MIRROR_IMAGE_SUMMON, SPELL_MAGE_REFRACTIVE_IMAGES, SPELL_MAGE_AMPLIFIED_REFRACTION })
            && ValidateSpellEffect({ { spellInfo->Id, EFFECT_1 } });
    }

    void HandleCast() const
    {
        Unit* mage = GetCaster();
        CastSpellExtraArgs const args = CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK, .TriggeringSpell = GetSpell() };
        int32 const images = int32(GetEffectInfo(EFFECT_1).CalcValue(mage));
        for (int32 i = 0; i < images; ++i)
            mage->CastSpell(mage->GetNearPosition(IMAGE_DISTANCE, float(2 * M_PI) * float(i) / float(images)), SPELL_MAGE_MIRROR_IMAGE_SUMMON, args);
        if (mage->HasAura(SPELL_MAGE_REFRACTIVE_IMAGES))
            mage->CastSpell(mage, SPELL_MAGE_AMPLIFIED_REFRACTION, args);
        TC_LOG_DEBUG("spells.mage", "Mirror Image 55342: {} summons {} images, Amplified Refraction {}", mage->GetName(), images,
            mage->HasAura(SPELL_MAGE_AMPLIFIED_REFRACTION));
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_mage_mirror_image::HandleCast);
    }
};

class spell_mage_mirror_image_aura : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MAGE_REABSORPTION, SPELL_MAGE_REABSORPTION_HEAL })
            && ValidateSpellEffect({ { SPELL_MAGE_REDUPLICATION, EFFECT_0 } });
    }

    static bool CheckProc(AuraScript const&, ProcEventInfo const& eventInfo)
    {
        DamageInfo const* damage = eventInfo.GetDamageInfo();
        return damage && damage->GetDamage() + damage->GetAbsorb() > 0;
    }

    void HandleProc(ProcEventInfo const& /*eventInfo*/)
    {
        Unit* mage = GetTarget();
        std::list<TempSummon*> images;
        mage->GetAllMinionsByEntry(images, PET_MIRROR_IMAGE);
        std::erase_if(images, [](TempSummon const* image) { return !image->IsAlive() || !image->IsInWorld(); });
        if (images.empty())
            return;

        images.front()->DespawnOrUnsummon();
        TC_LOG_DEBUG("spells.mage", "Mirror Image 55342: an image of {} dissipates, {} left", mage->GetName(), images.size() - 1);
        if (mage->HasAura(SPELL_MAGE_REABSORPTION))
            mage->CastSpell(mage, SPELL_MAGE_REABSORPTION_HEAL, TRIGGERED_FULL_MASK);
        if (AuraEffect const* reduplication = mage->GetAuraEffect(SPELL_MAGE_REDUPLICATION, EFFECT_0))
            mage->GetSpellHistory()->ModifyCooldown(GetId(), -Milliseconds(reduplication->GetAmountAsInt()));
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_mage_mirror_image_aura::CheckProc);
        OnProc += AuraProcFn(spell_mage_mirror_image_aura::HandleProc);
    }
};

// 457803 - Molten Fury
class spell_mage_molten_fury : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MAGE_MOLTEN_FURY });
    }

    static void HandleEffectProc(AuraScript const&, AuraEffect const* aurEff, ProcEventInfo const& eventInfo)
    {
        if (!eventInfo.GetActionTarget()->HealthAbovePct(aurEff->GetAmount()))
            eventInfo.GetActor()->CastSpell(eventInfo.GetActionTarget(), SPELL_MAGE_MOLTEN_FURY, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
                .TriggeringAura = aurEff
            });
        else
            eventInfo.GetActionTarget()->RemoveAurasDueToSpell(SPELL_MAGE_MOLTEN_FURY, eventInfo.GetActor()->GetGUID());
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_mage_molten_fury::HandleEffectProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

enum SilvermoonPolymorph
{
    NPC_AUROSALIA       = 18744
};

/// @todo move out of here and rename - not a mage spell
// 32826 - Polymorph (Visual)
class spell_mage_polymorph_visual : public SpellScript
{
    static const uint32 PolymorhForms[6];

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo(PolymorhForms);
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        if (Unit* target = GetCaster()->FindNearestCreature(NPC_AUROSALIA, 30.0f))
            if (target->GetTypeId() == TYPEID_UNIT)
                target->CastSpell(target, PolymorhForms[urand(0, 5)], true);
    }

    void Register() override
    {
        // add dummy effect spell handler to Polymorph visual
        OnEffectHitTarget += SpellEffectFn(spell_mage_polymorph_visual::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

uint32 const spell_mage_polymorph_visual::PolymorhForms[6] =
{
    SPELL_MAGE_SQUIRREL_FORM,
    SPELL_MAGE_GIRAFFE_FORM,
    SPELL_MAGE_SERPENT_FORM,
    SPELL_MAGE_DRAGONHAWK_FORM,
    SPELL_MAGE_WORGEN_FORM,
    SPELL_MAGE_SHEEP_FORM
};

// 235450 - Prismatic Barrier
class spell_mage_prismatic_barrier : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_1 } });
    }

    void CalculateAmount(AuraEffect const* /*aurEff*/, SpellEffectValue& amount, bool& canBeRecalculated)
    {
        canBeRecalculated = false;
        amount = GetMageBarrierAmount(GetUnitOwner(), GetEffectInfo(EFFECT_1));
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_mage_prismatic_barrier::CalculateAmount, EFFECT_0, SPELL_AURA_SCHOOL_ABSORB);
    }
};

// 157642 - Pyrotechnics
class spell_mage_pyrotechnics : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MAGE_PYROTECHNICS });
    }

    void HandleProc(AuraEffect const* /*aurEff*/, ProcEventInfo const& procInfo)
    {
        if (procInfo.GetHitMask() & PROC_HIT_CRITICAL)
        {
            PreventDefaultAction();
            procInfo.GetActor()->RemoveAurasDueToSpell(SPELL_MAGE_PYROTECHNICS);
        }
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_mage_pyrotechnics::HandleProc, EFFECT_0, SPELL_AURA_PROC_TRIGGER_SPELL);
    }
};

// 1309497 - Refractive Images: "$s1% of damage you would take is instead dealt over $1309787d."
class spell_mage_refractive_images : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_2 }, { SPELL_MAGE_REFRACTION, EFFECT_1 }, { SPELL_MAGE_REFRACTION_DISPLAY, EFFECT_1 } });
    }

    static void CalculateAmount(AuraScript const&, AuraEffect const* /*aurEff*/, SpellEffectValue& amount, bool& /*canBeRecalculated*/)
    {
        amount = -1;
    }

    void HandleAbsorb(AuraEffect* /*aurEff*/, DamageInfo& dmgInfo, uint32& /*absorbAmount*/)
    {
        // The aura has no amount to use up
        PreventDefaultAction();
        if (dmgInfo.GetSpellInfo() && dmgInfo.GetSpellInfo()->Id == SPELL_MAGE_REFRACTION)
            return;

        Unit* mage = GetTarget();
        // The shares are of the whole hit, what another shield took of it before this one included
        double const pct = GetEffectInfo(EFFECT_0).CalcValue(mage);
        RefractionRules::Split const split = RefractionRules::SplitHit(double(dmgInfo.GetDamage()) + dmgInfo.GetAbsorb(), pct);
        dmgInfo.ModifyDamage(-int32(split.Prevented));
        uint32 const delayed = std::min(uint32(split.Delayed), dmgInfo.GetDamage());
        if (!delayed)
            return;

        dmgInfo.AbsorbDamage(delayed);
        // The aura's own absorb is prevented, so no SpellAbsorbLog holds this part
        BotAI::NoteAbsorbPart(mage, GetId(), delayed);

        Aura* refraction = mage->GetAura(SPELL_MAGE_REFRACTION, mage->GetGUID());
        if (refraction && refraction->IsExpired())
            refraction = nullptr;
        double pool = delayed;
        if (refraction)
            if (AuraEffect const* left = refraction->GetEffect(EFFECT_1))
                pool += std::max<double>(left->GetAmount(), 0.0);
        double const tick = RefractionRules::TickOf(pool);

        // A running Refraction keeps the moment of its next tick
        if (refraction)
        {
            if (AuraEffect* damage = refraction->GetEffect(EFFECT_0))
                damage->ChangeAmount(tick);
            if (AuraEffect* left = refraction->GetEffect(EFFECT_1))
                left->ChangeAmount(pool);
        }
        else
            mage->CastSpell(mage, SPELL_MAGE_REFRACTION, Amounts(tick, pool));
        mage->CastSpell(mage, SPELL_MAGE_REFRACTION_DISPLAY, Amounts(tick, pool));
        TC_LOG_DEBUG("spells.mage", "Refractive Images 1309497: {} at {}% prevents {:.0f} and delays {}, pool {:.0f}, {:.0f} a tick", mage->GetName(), pct,
            split.Prevented, delayed, pool, tick);
    }

    static CastSpellExtraArgs Amounts(double tick, double pool)
    {
        CastSpellExtraArgs args(TRIGGERED_FULL_MASK);
        args.AddSpellMod(SPELLVALUE_BASE_POINT0, int32(tick));
        args.AddSpellMod(SPELLVALUE_BASE_POINT1, int32(pool));
        return args;
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_mage_refractive_images::CalculateAmount, EFFECT_2, SPELL_AURA_SCHOOL_ABSORB);
        OnEffectAbsorb += AuraEffectAbsorbFn(spell_mage_refractive_images::HandleAbsorb, EFFECT_2);
    }
};

// 1309786 - Refraction: effect 1 holds the damage left; the aura ends with it
class spell_mage_refraction : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_1 }, { SPELL_MAGE_REFRACTION_DISPLAY, EFFECT_1 } });
    }

    void HandleTick(AuraEffect const* aurEff)
    {
        AuraEffect* left = GetEffect(EFFECT_1);
        if (!left)
            return;

        left->ChangeAmount(std::max<double>(left->GetAmount() - aurEff->GetAmount(), 0.0));
        if (AuraEffect* display = GetTarget()->GetAuraEffect(SPELL_MAGE_REFRACTION_DISPLAY, EFFECT_1, GetTarget()->GetGUID()))
            display->ChangeAmount(left->GetAmount());
        if (left->GetAmount() <= 0.0)
            SetDuration(0);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_mage_refraction::HandleTick, EFFECT_0, SPELL_AURA_PERIODIC_DAMAGE);
    }
};

// 376103 - Radiant Spark
class spell_mage_radiant_spark : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MAGE_RADIANT_SPARK_PROC_BLOCKER });
    }

    bool CheckProc(AuraEffect const* /*aurEff*/, ProcEventInfo& procInfo)
    {
        return !procInfo.GetActor()->HasAura(SPELL_MAGE_RADIANT_SPARK_PROC_BLOCKER, GetCasterGUID());
    }

    void HandleProc(AuraEffect* aurEff, ProcEventInfo& procInfo)
    {
        Aura* vulnerability = procInfo.GetActionTarget()->GetAura(aurEff->GetSpellEffectInfo().TriggerSpell, GetCasterGUID());
        if (vulnerability && vulnerability->GetStackAmount() == vulnerability->CalcMaxStackAmount())
        {
            PreventDefaultAction();
            vulnerability->Remove();
            procInfo.GetActor()->CastSpell(procInfo.GetActor(), SPELL_MAGE_RADIANT_SPARK_PROC_BLOCKER, true);
        }
    }

    void Register() override
    {
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_mage_radiant_spark::CheckProc, EFFECT_2, SPELL_AURA_PROC_TRIGGER_SPELL);
        OnEffectProc += AuraEffectProcFn(spell_mage_radiant_spark::HandleProc, EFFECT_2, SPELL_AURA_PROC_TRIGGER_SPELL);
    }
};

// 205021 - Ray of Frost: "Applies ${$d/$t1} stacks of Freezing over its duration", one with each damage tick. Crystalline Refraction 1247544
// adds the Fingers of Frost of 269748, one for each of its periods while the ray lasts.
class spell_mage_ray_of_frost : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MAGE_RAY_OF_FROST_FINGERS_OF_FROST, SPELL_MAGE_FREEZING, SPELL_MAGE_SHATTER });
    }

    void HandleApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/) const
    {
        if (Unit* caster = GetCaster())
            if (caster->HasAura(SPELL_MAGE_CRYSTALLINE_REFRACTION))
                caster->CastSpell(caster, SPELL_MAGE_RAY_OF_FROST_FINGERS_OF_FROST, TRIGGERED_IGNORE_CAST_IN_PROGRESS);
    }

    void HandlePeriodic(AuraEffect const* /*aurEff*/) const
    {
        if (Unit* caster = GetCaster())
            if (caster->HasAura(SPELL_MAGE_SHATTER))
                caster->CastSpell(GetTarget(), SPELL_MAGE_FREEZING, TRIGGERED_FULL_MASK);
    }

    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/) const
    {
        if (Unit* caster = GetCaster())
            caster->RemoveAurasDueToSpell(SPELL_MAGE_RAY_OF_FROST_FINGERS_OF_FROST);
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_mage_ray_of_frost::HandleApply, EFFECT_0, SPELL_AURA_PERIODIC_DAMAGE, AURA_EFFECT_HANDLE_REAL);
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_mage_ray_of_frost::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DAMAGE);
        AfterEffectRemove += AuraEffectRemoveFn(spell_mage_ray_of_frost::HandleRemove, EFFECT_0, SPELL_AURA_PERIODIC_DAMAGE, AURA_EFFECT_HANDLE_REAL);
    }
};

// 136511 - Ring of Frost
class spell_mage_ring_of_frost : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MAGE_RING_OF_FROST_SUMMON, SPELL_MAGE_RING_OF_FROST_FREEZE })
            && ValidateSpellEffect({ { SPELL_MAGE_RING_OF_FROST_SUMMON, EFFECT_0 } });
    }

    void HandleEffectPeriodic(AuraEffect const* /*aurEff*/)
    {
        if (TempSummon* ringOfFrost = GetRingOfFrostMinion())
            GetTarget()->CastSpell(ringOfFrost->GetPosition(), SPELL_MAGE_RING_OF_FROST_FREEZE, true);
    }

    void Apply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        std::list<TempSummon*> minions;
        GetTarget()->GetAllMinionsByEntry(minions, sSpellMgr->AssertSpellInfo(SPELL_MAGE_RING_OF_FROST_SUMMON, GetCastDifficulty())->GetEffect(EFFECT_0).MiscValue);

        // Get the last summoned RoF, save it and despawn older ones
        for (TempSummon* summon : minions)
        {
            if (TempSummon* ringOfFrost = GetRingOfFrostMinion())
            {
                if (summon->GetTimer() > ringOfFrost->GetTimer())
                {
                    ringOfFrost->DespawnOrUnsummon();
                    _ringOfFrostGUID = summon->GetGUID();
                }
                else
                    summon->DespawnOrUnsummon();
            }
            else
                _ringOfFrostGUID = summon->GetGUID();
        }
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_mage_ring_of_frost::HandleEffectPeriodic, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL);
        OnEffectApply += AuraEffectApplyFn(spell_mage_ring_of_frost::Apply, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL, AURA_EFFECT_HANDLE_REAL_OR_REAPPLY_MASK);
    }

private:
    TempSummon* GetRingOfFrostMinion() const
    {
        if (Creature* creature = ObjectAccessor::GetCreature(*GetOwner(), _ringOfFrostGUID))
            return creature->ToTempSummon();
        return nullptr;
    }

    ObjectGuid _ringOfFrostGUID;
};

// 82691 - Ring of Frost (freeze efect)
class spell_mage_ring_of_frost_freeze : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MAGE_RING_OF_FROST_SUMMON, SPELL_MAGE_RING_OF_FROST_FREEZE })
            && ValidateSpellEffect({ { SPELL_MAGE_RING_OF_FROST_SUMMON, EFFECT_2 } });
    }

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        WorldLocation const* dest = GetExplTargetDest();
        SpellEffectInfo const& spellEffectInfo = sSpellMgr->AssertSpellInfo(SPELL_MAGE_RING_OF_FROST_SUMMON, GetCastDifficulty())->GetEffect(EFFECT_2);
        SpellRange radius = {
            .Min = spellEffectInfo.CalcRadius(nullptr, SpellTargetIndex::TargetA).Max,
            .Max = spellEffectInfo.CalcRadius(nullptr, SpellTargetIndex::TargetB).Max
        };

        targets.remove_if([dest, radius](WorldObject* target)
        {
            Unit* unit = target->ToUnit();
            if (!unit)
                return true;
            return unit->HasAura(SPELL_MAGE_RING_OF_FROST_DUMMY) || unit->HasAura(SPELL_MAGE_RING_OF_FROST_FREEZE) || !unit->IsInRange3d(dest, radius.Min, radius.Max);
        });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_mage_ring_of_frost_freeze::FilterTargets, EFFECT_0, TARGET_UNIT_DEST_AREA_ENEMY);
    }
};

class spell_mage_ring_of_frost_freeze_AuraScript : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MAGE_RING_OF_FROST_DUMMY });
    }

    void OnRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (GetTargetApplication()->GetRemoveMode() != AURA_REMOVE_BY_EXPIRE)
            if (GetCaster())
                GetCaster()->CastSpell(GetTarget(), SPELL_MAGE_RING_OF_FROST_DUMMY, true);
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_mage_ring_of_frost_freeze_AuraScript::OnRemove, EFFECT_0, SPELL_AURA_MOD_STUN, AURA_EFFECT_HANDLE_REAL);
    }
};

// 450746 - Scald (attached to 2948 - Scorch)
class spell_mage_scald : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ SPELL_MAGE_SCALD, SPELL_MAGE_HEAT_SHIMMER })
            && ValidateSpellEffect({ { spellInfo->Id, EFFECT_1 } });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_MAGE_SCALD);
    }

    void CalculateDamage(SpellEffectInfo const& /*spellEffectInfo*/, Unit const* victim, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
    {
        Unit* caster = GetCaster();
        if (!victim->HealthBelowPct(GetEffectInfo(EFFECT_1).CalcValue(caster)) || !caster->HasAura(SPELL_MAGE_HEAT_SHIMMER))
            return;

        if (AuraEffect const* aurEff = caster->GetAuraEffect(SPELL_MAGE_SCALD, EFFECT_0))
            AddPct(pctMod, aurEff->GetAmount());
    }

    void Register() override
    {
        CalcDamage += SpellCalcDamageFn(spell_mage_scald::CalculateDamage);
    }
};

// 2948 - Scorch
class spell_mage_scorch : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MAGE_FRENETIC_SPEED, SPELL_MAGE_HEAT_SHIMMER });
    }

    void CalcCritChance(Unit const* victim, float& critChance)
    {
        if (victim->GetHealthPct() < GetEffectInfo(EFFECT_1).CalcValue(GetCaster()) || GetCaster()->HasAura(SPELL_MAGE_HEAT_SHIMMER))
            critChance = 100.0f;
    }

    void HandleFreneticSpeed(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        if (GetHitUnit()->GetHealthPct() < GetEffectInfo(EFFECT_1).CalcValue(GetCaster()) || GetCaster()->HasAura(SPELL_MAGE_HEAT_SHIMMER))
            caster->CastSpell(caster, SPELL_MAGE_FRENETIC_SPEED, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
                .TriggeringSpell = GetSpell()
            });
    }

    void Register() override
    {
        OnCalcCritChance += SpellOnCalcCritChanceFn(spell_mage_scorch::CalcCritChance);
        OnEffectHitTarget += SpellEffectFn(spell_mage_scorch::HandleFreneticSpeed, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 1246769 - Shatter
//
// The specialization's own passive (`SpecializationSpells` carries it for spec
// 64, so every frost mage has it) and the whole of the client data for it is
// `ProcTypeMask` 0x10000 = `PROC_FLAG_DEAL_HARMFUL_SPELL`: a Frostbolt that
// lands leaves one Freezing stack, which is what Ice Lance shatters. The
// default proc action is suppressed - the aura deals no damage of its own - and
// the whitelist is also what keeps the Shatter damage this same rotation casts
// from proc'ing Freezing back onto the victim.
class spell_mage_shatter : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MAGE_FREEZING, SPELL_MAGE_FROSTBOLT, SPELL_MAGE_FROSTBOLT_DAMAGE, SPELL_MAGE_FROSTFIRE_BOLT });
    }

    bool CheckProc(ProcEventInfo& eventInfo) const
    {
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        if (!spellInfo)
            return false;

        return spellInfo->Id == SPELL_MAGE_FROSTBOLT
            || spellInfo->Id == SPELL_MAGE_FROSTBOLT_DAMAGE
            || spellInfo->Id == SPELL_MAGE_FROSTFIRE_BOLT;
    }

    void HandleProc(ProcEventInfo& eventInfo)
    {
        PreventDefaultAction();

        if (Unit* target = eventInfo.GetActionTarget())
        {
            GetTarget()->CastSpell(target, SPELL_MAGE_FREEZING, TRIGGERED_FULL_MASK);

            TC_LOG_DEBUG("spells", "Shatter: {} on '{}' applies {} from {}", uint32(SPELL_MAGE_SHATTER), target->GetName(),
                uint32(SPELL_MAGE_FREEZING), eventInfo.GetSpellInfo() ? eventInfo.GetSpellInfo()->Id : 0);
        }
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_mage_shatter::CheckProc);
        OnProc += AuraProcFn(spell_mage_shatter::HandleProc);
    }
};

// 451875 - Spontaneous Combustion (attached to 190319 - Combustion)
class spell_mage_spontaneous_combustion : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MAGE_SPONTANEOUS_COMBUSTION, SPELL_MAGE_FIRE_BLAST, SPELL_MAGE_PHOENIX_FLAMES });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_MAGE_SPONTANEOUS_COMBUSTION);
    }

    void HandleCharges() const
    {
        GetCaster()->GetSpellHistory()->ResetCharges(sSpellMgr->AssertSpellInfo(SPELL_MAGE_FIRE_BLAST, DIFFICULTY_NONE)->ChargeCategoryId);
        GetCaster()->GetSpellHistory()->ResetCharges(sSpellMgr->AssertSpellInfo(SPELL_MAGE_PHOENIX_FLAMES, DIFFICULTY_NONE)->ChargeCategoryId);
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_mage_spontaneous_combustion::HandleCharges);
    }
};

// 157980 - Supernova
class spell_mage_supernova : public SpellScript
{
    void HandleDamage(SpellEffIndex /*effIndex*/)
    {
        if (GetExplTargetUnit() == GetHitUnit())
        {
            int32 damage = GetHitDamage();
            AddPct(damage, GetEffectInfo(EFFECT_0).CalcValue());
            SetHitDamage(damage);
        }
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_mage_supernova::HandleDamage, EFFECT_1, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 382289 - Tempest Barrier
class spell_mage_tempest_barrier : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MAGE_TEMPEST_BARRIER_ABSORB });
    }

    void HandleEffectProc(AuraEffect const* aurEff, ProcEventInfo const& /*eventInfo*/)
    {
        PreventDefaultAction();
        Unit* target = GetTarget();
        SpellEffectValue amount = CalculatePct(target->GetMaxHealth(), aurEff->GetAmount());
        target->CastSpell(target, SPELL_MAGE_TEMPEST_BARRIER_ABSORB, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringAura = aurEff,
            .SpellValueOverrides = { { SPELLVALUE_BASE_POINT0, amount } }
        });
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_mage_tempest_barrier::HandleEffectProc, EFFECT_0, SPELL_AURA_PROC_TRIGGER_SPELL);
    }
};

// 210824 - Touch of the Magi (Aura)
class spell_mage_touch_of_the_magi_aura : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MAGE_TOUCH_OF_THE_MAGI_EXPLODE });
    }

    void HandleProc(AuraEffect* aurEff, ProcEventInfo& eventInfo)
    {
        DamageInfo* damageInfo = eventInfo.GetDamageInfo();
        if (damageInfo)
        {
            if (damageInfo->GetAttacker() == GetCaster() && damageInfo->GetVictim() == GetTarget())
            {
                SpellEffectValue extra = CalculatePct(damageInfo->GetDamage(), 25);
                if (extra > 0)
                    aurEff->ChangeAmount(aurEff->GetAmount() + extra);
            }
        }
    }

    void AfterRemove(AuraEffect const* aurEff, AuraEffectHandleModes /*mode*/)
    {
        SpellEffectValue amount = aurEff->GetAmount();
        if (!amount || GetTargetApplication()->GetRemoveMode() != AURA_REMOVE_BY_EXPIRE)
            return;

        if (Unit* caster = GetCaster())
            caster->CastSpell(GetTarget(), SPELL_MAGE_TOUCH_OF_THE_MAGI_EXPLODE, CastSpellExtraArgs(TRIGGERED_FULL_MASK).AddSpellMod(SPELLVALUE_BASE_POINT0, amount));
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_mage_touch_of_the_magi_aura::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
        AfterEffectRemove += AuraEffectRemoveFn(spell_mage_touch_of_the_magi_aura::AfterRemove, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 365350 - Arcane Surge
// "For the next 15 sec, your Mana regeneration is increased and spell damage is increased. Generates Clearcasting."
// Effects 1 and 2 are plain dummies: the buff 365362 and the Clearcasting 263725 are cast here.
class spell_mage_arcane_surge : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MAGE_ARCANE_SURGE_BUFF, SPELL_MAGE_CLEARCASTING_BUFF })
            && ValidateSpellEffect({ { SPELL_MAGE_ARCANE_SURGE, EFFECT_1 } });
    }

    void ReadMana()
    {
        _manaPct = GetCaster()->GetPowerPct(POWER_MANA);
    }

    // The damage grows with the mana spent, up to effect 1's multiple at full mana; Mana Bomb 457521 raises that multiple
    void CalculateDamage(SpellEffectInfo const& /*spellEffectInfo*/, Unit const* /*victim*/, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
    {
        AuraEffect const* manaBomb = GetCaster()->GetAuraEffect(SPELL_MAGE_MANA_BOMB, EFFECT_0);
        pctMod *= SpellDamageRules::ManaSpentMultiplier(_manaPct, float(GetEffectInfo(EFFECT_1).CalcValue(GetCaster())),
            manaBomb ? float(manaBomb->GetAmount()) : 0.0f);
    }

    void HandleAfterCast() const
    {
        Unit* caster = GetCaster();
        caster->CastSpell(caster, SPELL_MAGE_ARCANE_SURGE_BUFF, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringSpell = GetSpell()
        });

        // Savor the Moment 449412: the buff lasts effect 0's milliseconds longer per Spellfire Sphere, up to effect 1's.
        if (Aura* surge = caster->GetAura(SPELL_MAGE_ARCANE_SURGE_BUFF))
            if (Aura const* spheres = caster->GetAura(SPELL_MAGE_SPELLFIRE_SPHERE))
                if (AuraEffect const* perSphere = caster->GetAuraEffect(SPELL_MAGE_SAVOR_THE_MOMENT, EFFECT_0))
                {
                    int32 const cap = sSpellMgr->AssertSpellInfo(SPELL_MAGE_SAVOR_THE_MOMENT, DIFFICULTY_NONE)->GetEffect(EFFECT_1).CalcValue(caster);
                    int32 const extra = std::min<int32>(spheres->GetStackAmount() * perSphere->GetAmount(), cap);
                    surge->SetMaxDuration(surge->GetMaxDuration() + extra);
                    surge->SetDuration(surge->GetDuration() + extra);
                }

        ArcaneProcs::GrantClearcasting(caster, "arcane_surge", GetSpell());

        // Invocation: Arcane Phoenix 448658: the phoenix 448659 aids the mage for the duration of the Arcane Surge buff.
        if (caster->HasAura(SPELL_MAGE_INVOCATION_ARCANE_PHOENIX))
            caster->CastSpell(caster, SPELL_MAGE_ARCANE_PHOENIX, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_FULL_MASK,
                .TriggeringSpell = GetSpell()
            });
    }

    void Register() override
    {
        BeforeCast += SpellCastFn(spell_mage_arcane_surge::ReadMana);
        CalcDamage += SpellCalcDamageFn(spell_mage_arcane_surge::CalculateDamage);
        AfterCast += SpellCastFn(spell_mage_arcane_surge::HandleAfterCast);
    }

    float _manaPct = 0.0f;
};

// 321387 - Enlightened: the talent keeps the buff 1217242 on the mage
class spell_mage_enlightened : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MAGE_ENLIGHTENED });
    }

    void AfterApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/) const
    {
        GetTarget()->CastSpell(GetTarget(), SPELL_MAGE_ENLIGHTENED, CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK });
    }

    void AfterRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/) const
    {
        GetTarget()->RemoveAurasDueToSpell(SPELL_MAGE_ENLIGHTENED);
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_mage_enlightened::AfterApply, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
        AfterEffectRemove += AuraEffectRemoveFn(spell_mage_enlightened::AfterRemove, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 1217242 - Enlightened: effect 1's percent Arcane damage at full mana and effect 2's percent mana regeneration at none, in between
// by the mage's mana
class spell_mage_enlightened_buff : public AuraScript
{
    void HandlePeriodic(AuraEffect const* /*aurEff*/)
    {
        float const mana = GetTarget()->GetPowerPct(POWER_MANA) / 100.0f;
        SetAmount(EFFECT_3, GetEffect(EFFECT_1)->GetAmount() * mana);
        SetAmount(EFFECT_4, GetEffect(EFFECT_2)->GetAmount() * (1.0f - mana));
    }

    void SetAmount(SpellEffIndex index, float amount) const
    {
        if (AuraEffect* effect = GetEffect(index))
            if (std::abs(effect->GetAmount() - amount) >= 0.5f)
                effect->ChangeAmount(int32(std::lround(amount)));
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_mage_enlightened_buff::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 321507 - Touch of the Magi
// Aegwynn's Technique 1243507: "Casting Touch of the Magi grants Clearcasting." The talent is a plain dummy aura.
class spell_mage_touch_of_the_magi_aegwynns_technique : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MAGE_AEGWYNNS_TECHNIQUE, SPELL_MAGE_CLEARCASTING_BUFF });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_MAGE_AEGWYNNS_TECHNIQUE);
    }

    void HandleAfterCast() const
    {
        ArcaneProcs::GrantClearcasting(GetCaster(), "aegwynns_technique", GetSpell());
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_mage_touch_of_the_magi_aegwynns_technique::HandleAfterCast);
    }
};

// 449569 - Meteorite
// Pyrocosm 1260673: "When a Meteorite lands, you have a $s5% chance to gain Clearcasting." Once per landing.
class spell_mage_meteorite_pyrocosm : public SpellScript
{
    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_MAGE_PYROCOSM);
    }

    void HandleLanding() const
    {
        Unit* caster = GetCaster();
        // Fire: "When a Meteorite lands, the cooldown of Fire Blast is reduced by $s4" (effect 3, milliseconds).
        if (ArcaneProcs::IsFireMage(caster))
        {
            if (AuraEffect const* reduction = caster->GetAuraEffect(SPELL_MAGE_PYROCOSM, EFFECT_3))
                caster->GetSpellHistory()->ModifyChargeRecoveryTime(sSpellMgr->AssertSpellInfo(SPELL_MAGE_FIRE_BLAST, DIFFICULTY_NONE)->ChargeCategoryId,
                    -Milliseconds(int32(reduction->GetAmount())));
            return;
        }
        if (AuraEffect const* chance = caster->GetAuraEffect(SPELL_MAGE_PYROCOSM, EFFECT_4))
            if (roll_chance(chance->GetAmount()))
                ArcaneProcs::GrantClearcasting(caster, "pyrocosm_meteorite", GetSpell());
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_mage_meteorite_pyrocosm::HandleLanding);
    }
};

// 448601 - Spellfire Spheres
// "Casting a damaging spell has a $s1% chance to conjure a Spellfire Sphere" (448604, its own stack cap). The talent's
// proc is the harmful-spell one: the roll is made once per cast of the mage's own (not triggered) spell, on its first hit.
class spell_mage_spellfire_spheres : public AuraScript
{
    bool CheckProc(AuraEffect const* aurEff, ProcEventInfo& eventInfo)
    {
        // Fire conjures its spheres from consuming Hot Streak! (spell_mage_hot_streak_ignite_marker), not from every spell.
        if (ArcaneProcs::IsFireMage(GetTarget()))
            return false;
        Spell const* spell = eventInfo.GetProcSpell();
        if (!spell || spell->IsTriggered() || spell == _lastSpell)
            return false;
        _lastSpell = spell;
        return roll_chance(aurEff->GetAmount());
    }

    void HandleProc(AuraEffect* /*aurEff*/, ProcEventInfo& /*eventInfo*/)
    {
        PreventDefaultAction();
        GetTarget()->CastSpell(GetTarget(), SPELL_MAGE_SPELLFIRE_SPHERE, TRIGGERED_FULL_MASK);
    }

    void Register() override
    {
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_mage_spellfire_spheres::CheckProc, EFFECT_0, SPELL_AURA_DUMMY);
        OnEffectProc += AuraEffectProcFn(spell_mage_spellfire_spheres::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }

    Spell const* _lastSpell = nullptr;
};

// 448659 - Arcane Phoenix (Invocation: Arcane Phoenix 448658)
// Effect 0 summons the phoenix 223453; effect 1 ticks once a second (its cast period) on the mage. The phoenix "aids you
// for the duration of your Arcane Surge, casting random Arcane and Fire spells": the aura is stretched to the Arcane
// Surge buff 365362, and each tick casts Arcane Barrage 450499 or Pyroblast 450461 at the mage's target. With Codex of
// the Sunstriders 449382 it consumes the Spellfire Spheres 448604 when summoned and every other spell is an exceptional
// one per sphere (Arcane Surge 453326, Greater Pyroblast 450421 or Meteorite 456137). Ashes of Inspiration 1260272 adds
// Mana Cascade stacks per spell; Memory of Al'ar 449619 grants Arcane Soul 451038 when the phoenix expires. The spells
// are cast from the mage, whose spell power the phoenix's spells use.
class spell_mage_arcane_phoenix : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MAGE_PHOENIX_ARCANE_BARRAGE, SPELL_MAGE_PHOENIX_PYROBLAST, SPELL_MAGE_PHOENIX_ARCANE_SURGE,
            SPELL_MAGE_PHOENIX_GREATER_PYROBLAST, SPELL_MAGE_PHOENIX_METEORITE_MISSILE, SPELL_MAGE_ARCANE_SOUL });
    }

    void AfterApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        Unit* caster = GetCaster();
        if (!caster)
            return;

        Aura const* invoker = caster->GetAura(SPELL_MAGE_ARCANE_SURGE_BUFF);
        if (!invoker)
            invoker = caster->GetAura(SPELL_MAGE_COMBUSTION);
        if (invoker)
        {
            GetAura()->SetMaxDuration(invoker->GetDuration());
            GetAura()->SetDuration(invoker->GetDuration());
        }

        if (caster->HasAura(SPELL_MAGE_CODEX_OF_THE_SUNSTRIDERS))
            if (Aura const* spheres = caster->GetAura(SPELL_MAGE_SPELLFIRE_SPHERE))
            {
                _exceptional = spheres->GetStackAmount();
                caster->RemoveAurasDueToSpell(SPELL_MAGE_SPELLFIRE_SPHERE);
            }
    }

    // whether the mage has another enemy in combat with it near \a target
    static bool FightsSeveral(Unit const* caster, Unit const* target)
    {
        for (auto const& [guid, ref] : caster->GetCombatManager().GetPvECombatRefs())
        {
            Unit const* other = ref->GetOther(caster);
            if (other != target && other->IsAlive() && other->IsWithinDist(target, 10.0f))
                return true;
        }
        return false;
    }

    void HandleTick(AuraEffect const* /*aurEff*/)
    {
        Unit* caster = GetCaster();
        if (!caster)
            return;

        Unit* target = caster->GetVictim();
        if (Player* player = caster->ToPlayer(); !target && player)
            target = player->GetSelectedUnit();
        if (!target || !caster->IsValidAttackTarget(target))
            return;

        bool const exceptional = (_spellsUsed++ % 2 == 1) && _exceptional > 0;
        if (exceptional)
        {
            --_exceptional;
            switch (urand(0, 2))
            {
                case 0:
                    caster->CastSpell(target, SPELL_MAGE_PHOENIX_ARCANE_SURGE, TRIGGERED_FULL_MASK);
                    break;
                case 1:
                    caster->CastSpell(target, SPELL_MAGE_PHOENIX_GREATER_PYROBLAST, TRIGGERED_FULL_MASK);
                    break;
                default:
                    // an exceptional Meteorite is four in a row
                    caster->CastSpell(target->GetPosition(), SPELL_MAGE_PHOENIX_METEORITE_MISSILE, TRIGGERED_FULL_MASK);
                    for (int32 i = 1; i < 4; ++i)
                        caster->m_Events.AddEventAtOffset([caster, targetGuid = target->GetGUID()]()
                        {
                            if (Unit* struck = ObjectAccessor::GetUnit(*caster, targetGuid))
                                ArcaneProcs::CastMeteorite(caster, struck, nullptr);
                        }, i * 75ms);
                    break;
            }
        }
        else if (FightsSeveral(caster, target))
        {
            // against several enemies the Pyroblast gives way to a Flamestrike or a Meteorite
            switch (urand(0, 2))
            {
                case 0:
                    caster->CastSpell(target, SPELL_MAGE_PHOENIX_ARCANE_BARRAGE, TRIGGERED_FULL_MASK);
                    break;
                case 1:
                    caster->CastSpell(target->GetPosition(), SPELL_MAGE_PHOENIX_FLAMESTRIKE, TRIGGERED_FULL_MASK);
                    break;
                default:
                    ArcaneProcs::CastMeteorite(caster, target, nullptr);
                    break;
            }
        }
        else
            caster->CastSpell(target, urand(0, 1) ? SPELL_MAGE_PHOENIX_ARCANE_BARRAGE : SPELL_MAGE_PHOENIX_PYROBLAST, TRIGGERED_FULL_MASK);

        if (Aura const* ashes = caster->GetAura(SPELL_MAGE_ASHES_OF_INSPIRATION))
        {
            int32 stacks = ashes->GetEffect(EFFECT_0) ? ashes->GetEffect(EFFECT_0)->GetAmount() : 0;
            if (exceptional && ashes->GetEffect(EFFECT_1))
                stacks += ashes->GetEffect(EFFECT_1)->GetAmount();
            ArcaneProcs::AddManaCascade(caster, stacks);
        }
    }

    void AfterRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        Unit* caster = GetCaster();
        if (!caster)
            return;

        std::list<Creature*> phoenixes;
        caster->GetCreatureListWithEntryInGrid(phoenixes, NPC_MAGE_ARCANE_PHOENIX, 100.0f);
        for (Creature* phoenix : phoenixes)
            if (phoenix->GetOwnerGUID() == caster->GetGUID() || phoenix->GetCreatorGUID() == caster->GetGUID())
                phoenix->DespawnOrUnsummon();

        // Memory of Al'ar 449619: Arcane Soul 451038 for effect 0's milliseconds (Arcane), Hyperthermia 383874 for effect 1's
        // (Fire).
        bool const fire = ArcaneProcs::IsFireMage(caster);
        if (AuraEffect const* memory = caster->GetAuraEffect(SPELL_MAGE_MEMORY_OF_ALAR, fire ? EFFECT_1 : EFFECT_0))
            caster->CastSpell(caster, fire ? SPELL_MAGE_HYPERTHERMIA : SPELL_MAGE_ARCANE_SOUL, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_FULL_MASK,
                .SpellValueOverrides = { { SPELLVALUE_DURATION, memory->GetAmount() } }
            });
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_mage_arcane_phoenix::AfterApply, EFFECT_1, SPELL_AURA_PERIODIC_DUMMY, AURA_EFFECT_HANDLE_REAL);
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_mage_arcane_phoenix::HandleTick, EFFECT_1, SPELL_AURA_PERIODIC_DUMMY);
        AfterEffectRemove += AuraEffectRemoveFn(spell_mage_arcane_phoenix::AfterRemove, EFFECT_1, SPELL_AURA_PERIODIC_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }

    int32 _spellsUsed = 0;
    int32 _exceptional = 0;
};

// 33395 Water Elemental's Freeze
class spell_mage_water_elemental_freeze : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MAGE_FINGERS_OF_FROST });
    }

    void HandleImprovedFreeze()
    {
        Unit* owner = GetCaster()->GetOwner();
        if (!owner)
            return;

        owner->CastSpell(owner, SPELL_MAGE_FINGERS_OF_FROST, true);
    }

    void Register() override
    {
        AfterHit += SpellHitFn(spell_mage_water_elemental_freeze::HandleImprovedFreeze);
    }
};

// 12654 - Ignite
// Intensifying Flame 416714: while the mage's Ignite is on effect 0 or fewer enemies, each Ignite tick deals effect 1's
// percent of its tick amount again as 419800. The Ignites a mage has up are counted per caster; scripts on different
// maps run on different map update threads, so the shared table is read and written under its mutex.
class spell_mage_ignite_intensifying_flame : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MAGE_INTENSIFYING_FLAME_DAMAGE })
            && ValidateSpellEffect({ { SPELL_MAGE_INTENSIFYING_FLAME, EFFECT_1 } });
    }

    static int32 IgniteCount(ObjectGuid const& caster, int32 add)
    {
        static std::mutex lock;
        static std::unordered_map<ObjectGuid, int32> counts;
        std::scoped_lock guard(lock);
        int32& count = counts[caster];
        count = std::max(0, count + add);
        int32 const result = count;
        if (!count)
            counts.erase(caster);
        return result;
    }

    void AfterApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/) const
    {
        IgniteCount(GetCasterGUID(), 1);
    }

    void AfterRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/) const
    {
        IgniteCount(GetCasterGUID(), -1);
    }

    void HandlePeriodic(AuraEffect const* aurEff) const
    {
        Unit* caster = GetCaster();
        if (!caster)
            return;

        AuraEffect const* maxTargets = caster->GetAuraEffect(SPELL_MAGE_INTENSIFYING_FLAME, EFFECT_0);
        AuraEffect const* pct = caster->GetAuraEffect(SPELL_MAGE_INTENSIFYING_FLAME, EFFECT_1);
        if (!maxTargets || !pct || IgniteCount(GetCasterGUID(), 0) > int32(maxTargets->GetAmount()))
            return;

        // The tick amount of a rolling Ignite is its estimate: the latest application's own amount plus the carried ticks.
        SpellEffectValue const amount = CalculatePct(aurEff->GetEstimatedAmount().value_or(aurEff->GetAmount()), pct->GetAmount());
        if (amount <= 0)
            return;

        caster->CastSpell(GetTarget(), SPELL_MAGE_INTENSIFYING_FLAME_DAMAGE, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringAura = aurEff,
            .SpellValueOverrides = { { SPELLVALUE_BASE_POINT0, amount } }
        });
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_mage_ignite_intensifying_flame::AfterApply, EFFECT_0, SPELL_AURA_PERIODIC_DAMAGE, AURA_EFFECT_HANDLE_REAL);
        AfterEffectRemove += AuraEffectRemoveFn(spell_mage_ignite_intensifying_flame::AfterRemove, EFFECT_0, SPELL_AURA_PERIODIC_DAMAGE, AURA_EFFECT_HANDLE_REAL);
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_mage_ignite_intensifying_flame::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DAMAGE);
    }
};

// 383810 - Fevered Incantation
// Each direct damage critical strike of a mage spell adds a stack of 383811 (critical strike damage), a hit that does not
// crit removes it. A spell that cannot crit neither builds nor breaks the streak: the Intensifying Flame 419800 hit of
// every Ignite tick and the Arcane Phoenix spells cast from the mage. Spells of other families (item and enchant procs)
// do not count either.
class spell_mage_fevered_incantation : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MAGE_FEVERED_INCANTATION_BUFF });
    }

    bool CheckProc(ProcEventInfo& eventInfo) const
    {
        DamageInfo const* damageInfo = eventInfo.GetDamageInfo();
        if (!damageInfo || !damageInfo->GetDamage() || damageInfo->GetDamageType() != SPELL_DIRECT_DAMAGE)
            return false;

        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        return spellInfo && spellInfo->SpellFamilyName == SPELLFAMILY_MAGE
            && !spellInfo->HasAttribute(SPELL_ATTR2_CANT_CRIT);
    }

    void HandleProc(AuraEffect const* /*aurEff*/, ProcEventInfo const& eventInfo) const
    {
        Unit* caster = GetTarget();
        if (eventInfo.GetHitMask() & PROC_HIT_CRITICAL)
            caster->CastSpell(caster, SPELL_MAGE_FEVERED_INCANTATION_BUFF, TRIGGERED_FULL_MASK);
        else
            caster->RemoveAurasDueToSpell(SPELL_MAGE_FEVERED_INCANTATION_BUFF);
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_mage_fevered_incantation::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_mage_fevered_incantation::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 383811 - Fevered Incantation
// Each stack adds the talent 383810's effect 0 percent of critical strike damage.
class spell_mage_fevered_incantation_buff : public AuraScript
{
    void CalcAmount(AuraEffect const* /*aurEff*/, SpellEffectValue& amount, bool const& /*canBeRecalculated*/) const
    {
        if (Unit const* owner = GetUnitOwner())
            if (AuraEffect const* talent = owner->GetAuraEffect(SPELL_MAGE_FEVERED_INCANTATION, EFFECT_0))
                amount = talent->GetAmount();
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_mage_fevered_incantation_buff::CalcAmount, EFFECT_0, SPELL_AURA_MOD_CRIT_DAMAGE_BONUS);
    }
};

// 449314 - Mana Cascade (Fire)
// The haste of one stack is effect 1 / 10 percent; effect 0 carries no value of its own.
class spell_mage_mana_cascade_fire : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_1 } });
    }

    void CalcAmount(AuraEffect const* /*aurEff*/, SpellEffectValue& amount, bool const& /*canBeRecalculated*/) const
    {
        amount = GetSpellInfo()->GetEffect(EFFECT_1).CalcValue() / 10.0;
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_mage_mana_cascade_fire::CalcAmount, EFFECT_0, SPELL_AURA_MOD_MELEE_RANGED_CASTING_HASTE);
    }
};

// 450831 - Fire's Ire (attached to 190319 - Combustion)
// While Combustion runs, critical strike damage is raised by effect 2 / 1000 percent (effect 1, a critical damage
// modifier that carries no value of its own).
class spell_mage_combustion_fires_ire : public AuraScript
{
    bool Load() override
    {
        return GetUnitOwner()->HasAura(SPELL_MAGE_FIRES_IRE);
    }

    static void SetBonus(Unit* owner, bool active)
    {
        AuraEffect* modifier = owner->GetAuraEffect(SPELL_MAGE_FIRES_IRE, EFFECT_1);
        AuraEffect const* value = owner->GetAuraEffect(SPELL_MAGE_FIRES_IRE, EFFECT_2);
        if (!modifier || !value)
            return;

        modifier->ChangeAmount(active ? value->GetAmount() / 1000.0 : 0.0);
    }

    void AfterApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/) const
    {
        SetBonus(GetTarget(), true);
    }

    void AfterRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/) const
    {
        SetBonus(GetTarget(), false);
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_mage_combustion_fires_ire::AfterApply, EFFECT_4, SPELL_AURA_PERIODIC_DUMMY, AURA_EFFECT_HANDLE_REAL);
        AfterEffectRemove += AuraEffectRemoveFn(spell_mage_combustion_fires_ire::AfterRemove, EFFECT_4, SPELL_AURA_PERIODIC_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 190319 - Combustion
// Invocation: Arcane Phoenix 448658 (Fire): the phoenix 448659 aids the mage for the duration of Combustion.
class spell_mage_combustion_arcane_phoenix : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MAGE_ARCANE_PHOENIX });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_MAGE_INVOCATION_ARCANE_PHOENIX);
    }

    void HandleAfterCast() const
    {
        GetCaster()->CastSpell(GetCaster(), SPELL_MAGE_ARCANE_PHOENIX, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringSpell = GetSpell()
        });
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_mage_combustion_arcane_phoenix::HandleAfterCast);
    }
};

// 383493 - Wildfire
// 383492 - Wildfire
class spell_mage_wildfire_crit : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_MAGE_WILDFIRE_TALENT, _effIndex } });
    }

    void CalculateAmount(AuraEffect const* /*aurEff*/, SpellEffectValue& amount, bool& canBeRecalculated) const
    {
        Unit* caster = GetCaster();
        if (!caster)
            return;

        AuraEffect const* wildfireCritEffect = caster->GetAuraEffect(SPELL_MAGE_WILDFIRE_TALENT, _effIndex);
        if (!wildfireCritEffect)
            return;

        canBeRecalculated = false;
        amount = wildfireCritEffect->GetAmount();
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_mage_wildfire_crit::CalculateAmount, EFFECT_0, _auraType);
    }

    AuraType _auraType;
    SpellEffIndex _effIndex;

public:
    explicit spell_mage_wildfire_crit(AuraType auraType, SpellEffIndex effIndex) : _auraType(auraType), _effIndex(effIndex) { }
};

void AddSC_mage_spell_scripts()
{
    RegisterSpellScript(spell_mage_alter_time_aura);
    RegisterSpellScript(spell_mage_alter_time_active);
    RegisterSpellScript(spell_mage_arcane_barrage);
    RegisterSpellScript(spell_mage_arcane_blast);
    RegisterSpellScript(spell_mage_arcane_charge_clear);
    new spell_mage_arcane_charge_sync();
    RegisterSpellScript(spell_mage_arcane_explosion);
    RegisterSpellScript(spell_mage_arcane_missiles);
    RegisterSpellScript(spell_mage_arcane_missiles_damage);
    RegisterSpellScript(spell_mage_blazing_barrier);
    RegisterSpellScript(spell_mage_energized_barriers);
    RegisterAreaTriggerAI(areatrigger_mage_blizzard);
    RegisterSpellScript(spell_mage_blizzard_damage);
    RegisterSpellScript(spell_mage_burning_determination);
    RegisterSpellAndAuraScriptPair(spell_mage_cauterize, spell_mage_cauterize_AuraScript);
    RegisterSpellScript(spell_mage_clearcasting);
    RegisterSpellScript(spell_mage_meteorite_pyrocosm);
    RegisterSpellScript(spell_mage_spellfire_spheres);
    RegisterSpellScript(spell_mage_arcane_phoenix);
    RegisterSpellScript(spell_mage_prismatic_bolt_splash);
    RegisterSpellScript(spell_mage_cold_snap);
    RegisterSpellScript(spell_mage_comet_storm);
    RegisterSpellScript(spell_mage_comet_storm_talent);
    RegisterSpellScript(spell_mage_comet_storm_damage);
    RegisterSpellScript(spell_mage_cone_of_cold);
    RegisterSpellScript(spell_mage_conjure_refreshment);
    RegisterSpellScript(spell_mage_ethereal_blink);
    RegisterSpellScript(spell_mage_ethereal_blink_triggered);
    RegisterSpellScript(spell_mage_feel_the_burn);
    RegisterSpellScript(spell_mage_fiery_rush_aura);
    RegisterSpellScript(spell_mage_fingers_of_frost);
    RegisterSpellScript(spell_mage_firestarter);
    RegisterSpellScript(spell_mage_firestarter_dots);
    RegisterSpellScript(spell_mage_fire_blast);
    RegisterSpellScript(spell_mage_flame_on);
    RegisterSpellScript(spell_mage_flame_patch);
    RegisterAreaTriggerAI(at_mage_flame_patch);
    RegisterSpellScript(spell_mage_flurry);
    RegisterSpellScript(spell_mage_flurry_damage);
    RegisterSpellScript(spell_mage_frostbolt);
    RegisterSpellScript(spell_mage_glacial_spike);
    RegisterSpellScript(spell_mage_heat_shimmer);
    RegisterSpellScript(spell_mage_heat_shimmer_remove);
    RegisterSpellScript(spell_mage_hot_streak);
    RegisterSpellScript(spell_mage_overflowing_energy);
    RegisterSpellScript(spell_mage_hot_streak_ignite_marker);
    RegisterSpellScript(spell_mage_from_the_ashes);
    RegisterSpellScript(spell_mage_glorious_incandescence_fire);
    RegisterSpellScript(spell_mage_burn_it_all);
    RegisterSpellScript(spell_mage_scald_execute);
    RegisterSpellScript(spell_mage_fireball_pyrocosm);
    RegisterSpellScript(spell_mage_hyper_impact);
    RegisterSpellScript(spell_mage_ice_barrier);
    RegisterSpellScript(spell_mage_ice_block);
    RegisterSpellScript(spell_mage_ice_lance);
    RegisterSpellScript(spell_mage_ice_lance_damage);
    RegisterSpellScript(spell_mage_icicles);
    RegisterSpellScript(spell_mage_frost_class_set_4pc);
    RegisterSpellScript(spell_mage_rapid_refreezing);
    RegisterSpellScript(spell_mage_ignite);
    RegisterSpellScript(spell_mage_ignite_intensifying_flame);
    RegisterSpellScript(spell_mage_fevered_incantation);
    RegisterSpellScript(spell_mage_fevered_incantation_buff);
    RegisterSpellScript(spell_mage_mana_cascade_fire);
    RegisterSpellScript(spell_mage_combustion_fires_ire);
    RegisterSpellScript(spell_mage_combustion_arcane_phoenix);
    RegisterSpellScript(spell_mage_ignition_burst);
    RegisterSpellScript(spell_mage_imp_mana_gems);
    RegisterSpellScript(spell_mage_slow_burn);
    RegisterSpellScript(spell_mage_improved_scorch);
    RegisterSpellScript(spell_mage_incanters_flow);
    RegisterSpellScript(spell_mage_living_bomb);
    RegisterSpellScript(spell_mage_living_bomb_explosion);
    RegisterSpellScript(spell_mage_living_bomb_periodic);
    RegisterSpellScript(spell_mage_meteor);
    RegisterAreaTriggerAI(at_mage_meteor);
    RegisterAreaTriggerAI(at_mage_meteor_burn);
    RegisterSpellAndAuraScriptPair(spell_mage_mirror_image, spell_mage_mirror_image_aura);
    RegisterSpellScript(spell_mage_molten_fury);
    RegisterSpellScript(spell_mage_polymorph_visual);
    RegisterSpellScript(spell_mage_prismatic_barrier);
    RegisterSpellScript(spell_mage_pyrotechnics);
    RegisterSpellScript(spell_mage_radiant_spark);
    RegisterSpellScript(spell_mage_ray_of_frost);
    RegisterSpellScript(spell_mage_refraction);
    RegisterSpellScript(spell_mage_refractive_images);
    RegisterSpellScript(spell_mage_ring_of_frost);
    RegisterSpellAndAuraScriptPair(spell_mage_ring_of_frost_freeze, spell_mage_ring_of_frost_freeze_AuraScript);
    RegisterSpellScript(spell_mage_scald);
    RegisterSpellScript(spell_mage_scorch);
    RegisterSpellScript(spell_mage_shatter);
    RegisterSpellScript(spell_mage_spontaneous_combustion);
    RegisterSpellScript(spell_mage_supernova);
    RegisterSpellScript(spell_mage_tempest_barrier);
    RegisterSpellScript(spell_mage_arcane_salvo_grant);
    RegisterSpellScript(spell_mage_prismatic_bolt);
    RegisterSpellScript(spell_mage_prismatic_bolt_override);
    RegisterAreaTriggerAI(at_mage_arcane_orb);
    RegisterAreaTriggerAI(at_mage_frozen_orb);
    RegisterSpellScript(spell_mage_brain_freeze);
    RegisterSpellScript(spell_mage_splintering_sorcery);
    RegisterSpellScript(spell_mage_splinterstorm_ray_of_frost);
    RegisterSpellScript(spell_mage_frost_splinter);
    RegisterSpellScript(spell_mage_molten_chill);
    RegisterSpellScript(spell_mage_touch_of_the_magi_aura);
    RegisterSpellScript(spell_mage_arcane_surge);
    RegisterSpellScript(spell_mage_enlightened);
    RegisterSpellScript(spell_mage_enlightened_buff);
    RegisterSpellScript(spell_mage_touch_of_the_magi_aegwynns_technique);
    RegisterSpellScript(spell_mage_water_elemental_freeze);
    RegisterSpellScriptWithArgs(spell_mage_wildfire_crit, "spell_mage_wildfire_area_crit", SPELL_AURA_MOD_CRIT_PCT, EFFECT_3);
    RegisterSpellScriptWithArgs(spell_mage_wildfire_crit, "spell_mage_wildfire_caster_crit", SPELL_AURA_ADD_PCT_MODIFIER, EFFECT_2);
}
