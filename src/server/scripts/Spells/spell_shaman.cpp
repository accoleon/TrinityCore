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
 * Scripts for spells with SPELLFAMILY_SHAMAN and SPELLFAMILY_GENERIC spells used by shaman players.
 * Ordered alphabetically using scriptname.
 * Scriptnames of files in this file should be prefixed with "spell_sha_".
 */

#include "ScriptMgr.h"
#include "BotAI.h"
#include "BotDungeonMgr.h"
#include "AreaTriggerAI.h"
#include "BotCombatMetrics.h"
#include "BotEventLog.h"
#include "BotWayOrders.h"
#include "CellImpl.h"
#include "Containers.h"
#include "ElementalBlastRules.h"
#include "GameTime.h"
#include "GridNotifiersImpl.h"
#include "Group.h"
#include "Item.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "SpellAuraEffects.h"
#include "SpellDamageRules.h"
#include "SpellHistory.h"
#include "SpellMgr.h"
#include "SpellScript.h"
#include "ScriptedCreature.h"
#include "ShamanHealRules.h"
#include "TemporarySummon.h"
#include "Totem.h"

enum ShamanSpells
{
    SPELL_SHAMAN_AFTERSHOCK_ENERGIZE            = 210712,
    SPELL_SHAMAN_ANCESTRAL_GUIDANCE             = 108281,
    SPELL_SHAMAN_ANCESTRAL_GUIDANCE_HEAL        = 114911,
    SPELL_SHAMAN_ARCTIC_SNOWSTORM_AREATRIGGER   = 462767,
    SPELL_SHAMAN_ARCTIC_SNOWSTORM_SLOW          = 462765,
    SPELL_SHAMAN_ASCENDANCE_ELEMENTAL           = 114050,
    SPELL_SHAMAN_ASCENDANCE_ELEMENTAL_AURA      = 1219480,
    SPELL_SHAMAN_LAVA_BURST_DAMAGE              = 285452,
    SPELL_SHAMAN_ASCENDANCE_ENHANCEMENT         = 114051,
    SPELL_SHAMAN_ASCENDANCE_RESTORATION         = 114052,
    SPELL_SHAMAN_CHAIN_LIGHTNING                = 188443,
    SPELL_SHAMAN_CHAIN_LIGHTNING_ENERGIZE       = 195897,
    SPELL_SHAMAN_CHAIN_LIGHTNING_OVERLOAD       = 45297,
    SPELL_SHAMAN_CHAIN_LIGHTNING_OVERLOAD_ENERGIZE = 218558,
    SPELL_SHAMAN_CHAINED_HEAL                   = 70809,
    SPELL_SHAMAN_CONVERGING_STORMS              = 384363,
    SPELL_SHAMAN_CRASH_LIGHTNING                = 187874,
    SPELL_SHAMAN_CRASH_LIGHTNING_CLEAVE         = 187878,
    SPELL_SHAMAN_CRASH_LIGHTNING_DAMAGE_BUFF    = 333964,
    SPELL_SHAMAN_STORM_UNLEASHED_TALENT         = 1262713,
    SPELL_SHAMAN_RIDE_THE_LIGHTNING_CHAIN       = 211094,
    SPELL_SHAMAN_STORM_UNLEASHED_ELECTROCUTE    = 1252373,
    SPELL_SHAMAN_CRASH_LIGHTNING_UNLEASHED      = 1252431,
    SPELL_SHAMAN_STORM_UNLEASHED_BUFF           = 1262830,
    SPELL_SHAMAN_DELUGE_AURA                    = 200075,
    SPELL_SHAMAN_DELUGE_TALENT                  = 200076,
    SPELL_SHAMAN_DOOM_WINDS_BUFF                = 466772,
    SPELL_SHAMAN_DOOM_WINDS_DAMAGE              = 469270,
    SPELL_SHAMAN_DOOM_WINDS_LEGENDARY_COOLDOWN  = 335904,
    SPELL_SHAMAN_EARTHQUAKE                     = 61882,
    SPELL_SHAMAN_EARTHQUAKE_KNOCKING_DOWN       = 77505,
    SPELL_SHAMAN_EARTHQUAKE_TICK                = 77478,
    SPELL_SHAMAN_EARTH_SHIELD_HEAL              = 204290,
    SPELL_SHAMAN_EARTH_SHIELD                   = 974,
    SPELL_SHAMAN_EARTH_SHIELD_SELF              = 383648,
    SPELL_SHAMAN_EARTH_SHIELD_PROC_HEAL         = 379,
    SPELL_SHAMAN_ELEMENTAL_ORBIT                = 383010,
    SPELL_SHAMAN_INSTINCTIVE_IMBUEMENTS         = 1270350,
    SPELL_SHAMAN_WINDFURY_WEAPON_SPELL          = 33757,
    SPELL_SHAMAN_FLAMETONGUE_WEAPON_SPELL       = 318038,
    SPELL_SHAMAN_TIDECALLERS_GUARD              = 457481,
    SPELL_SHAMAN_THUNDERSTRIKE_WARD             = 462757,
    SPELL_SHAMAN_EARTHEN_RAGE_PASSIVE           = 170374,
    SPELL_SHAMAN_EARTHEN_RAGE_PERIODIC          = 170377,
    SPELL_SHAMAN_EARTHEN_RAGE_DAMAGE            = 170379,
    SPELL_SHAMAN_ECHOES_OF_GREAT_SUNDERING_LEGENDARY = 336217,
    SPELL_SHAMAN_ECHOES_OF_GREAT_SUNDERING_TALENT = 384088,
    SPELL_SHAMAN_ELECTRIFIED                    = 64930,
    SPELL_SHAMAN_ELEMENTAL_BLAST                = 117014,
    SPELL_SHAMAN_ELEMENTAL_BLAST_CRIT           = 118522,
    SPELL_SHAMAN_ELEMENTAL_BLAST_HASTE          = 173183,
    SPELL_SHAMAN_ELEMENTAL_BLAST_MASTERY        = 173184,
    SPELL_SHAMAN_ELEMENTAL_BLAST_OVERLOAD       = 120588,
    SPELL_SHAMAN_ELEMENTAL_MASTERY              = 16166,
    SPELL_SHAMAN_ELEMENTAL_TEMPO                = 1250364,
    SPELL_SHAMAN_ELEMENTAL_WEAPONS_BUFF         = 408390,
    SPELL_SHAMAN_ENCASING_GOLD                  = 1258862,
    SPELL_SHAMAN_ENERGY_SURGE                   = 40465,
    SPELL_SHAMAN_ENHANCED_ELEMENTS              = 77223,
    SPELL_SHAMAN_FERAL_LUNGE                    = 196884,
    SPELL_SHAMAN_FERAL_LUNGE_DAMAGE             = 215802,
    SPELL_SHAMAN_FIRE_NOVA_DAMAGE               = 333977,
    SPELL_SHAMAN_FIRE_NOVA_ENABLER              = 466622,
    SPELL_SHAMAN_FLAME_SHOCK                    = 188389,
    SPELL_SHAMAN_FLAMETONGUE_ATTACK             = 10444,
    SPELL_SHAMAN_FLAMETONGUE_WEAPON_ENCHANT     = 334294,
    SPELL_SHAMAN_FLAMETONGUE_WEAPON_AURA        = 319778,
    SPELL_SHAMAN_FLAMETONGUE_WEAPON_FIRE_DAMAGE = 382028,
    SPELL_SHAMAN_FORCEFUL_WINDS_PROC            = 262652,
    SPELL_SHAMAN_FORCEFUL_WINDS_TALENT          = 262647,
    SPELL_SHAMAN_FROST_SHOCK                    = 196840,
    SPELL_SHAMAN_FROST_SHOCK_ENERGIZE           = 289439,
    SPELL_SHAMAN_GATHERING_STORMS               = 198299,
    SPELL_SHAMAN_GATHERING_STORMS_BUFF          = 198300,
    SPELL_SHAMAN_GHOST_WOLF                     = 2645,
    SPELL_SHAMAN_HAILSTORM_BUFF                 = 334196,
    SPELL_SHAMAN_HAILSTORM_TALENT               = 334195,
    SPELL_SHAMAN_ACID_RAIN_TALENT               = 378443,
    SPELL_SHAMAN_ACID_RAIN_DAMAGE               = 378597,
    SPELL_SHAMAN_HEALING_RAIN                   = 73920,
    SPELL_SHAMAN_HEALING_RAIN_ACTIVE_AURA       = 1307888,
    SPELL_SHAMAN_HEALING_RAIN_AT                = 1298679,
    SPELL_SHAMAN_HEALING_RAIN_HEAL              = 73921,
    SPELL_SHAMAN_ICE_STRIKE_OVERRIDE_AURA       = 466469,
    SPELL_SHAMAN_ICE_STRIKE_PROC                = 466467,
    SPELL_SHAMAN_ICEFURY                        = 210714,
    SPELL_SHAMAN_ICEFURY_OVERLOAD               = 219271,
    SPELL_SHAMAN_IGNEOUS_POTENTIAL              = 279830,
    SPELL_SHAMAN_ITEM_LIGHTNING_SHIELD          = 23552,
    SPELL_SHAMAN_ITEM_LIGHTNING_SHIELD_DAMAGE   = 27635,
    SPELL_SHAMAN_ITEM_MANA_SURGE                = 23571,
    SPELL_SHAMAN_LAVA_BURST                     = 51505,
    SPELL_SHAMAN_LAVA_BURST_BONUS_DAMAGE        = 71824,
    SPELL_SHAMAN_LAVA_BURST_OVERLOAD            = 77451,
    SPELL_SHAMAN_LAVA_BURST_OVERLOAD_DAMAGE     = 285466,
    SPELL_SHAMAN_LAVA_LASH                      = 60103,
    SPELL_SHAMAN_LAVA_SURGE                     = 77762,
    SPELL_SHAMAN_LIGHTNING_BOLT                 = 188196,
    SPELL_SHAMAN_LIGHTNING_BOLT_ENERGIZE        = 214815,
    SPELL_SHAMAN_LIGHTNING_BOLT_OVERLOAD        = 45284,
    SPELL_SHAMAN_LIGHTNING_BOLT_OVERLOAD_ENERGIZE = 214816,
    SPELL_SHAMAN_LIQUID_MAGMA_HIT               = 192231,
    SPELL_SHAMAN_MAELSTROM_CONTROLLER           = 343725,
    SPELL_SHAMAN_MAELSTROM_WEAPON_MOD_AURA      = 187881,
    SPELL_SHAMAN_MAELSTROM_WEAPON_VISIBLE_AURA  = 344179,
    SPELL_SHAMAN_MAELSTROM_WEAPON_OVERLAY       = 187890,
    SPELL_SHAMAN_MAELSTROM_WEAPON_OVERLAY_HEALS = 412692,
    SPELL_SHAMAN_MASTERY_ELEMENTAL_OVERLOAD     = 168534,
    SPELL_SHAMAN_MOLTEN_ASSAULT                 = 334033,
    SPELL_SHAMAN_MOLTEN_THUNDER_PROC            = 469346,
    SPELL_SHAMAN_MOLTEN_THUNDER_TALENT          = 469344,
    SPELL_SHAMAN_NATURES_GUARDIAN_COOLDOWN      = 445698,
    SPELL_SHAMAN_NATURES_GUARDIAN_HEAL          = 31616,
    SPELL_SHAMAN_OVERFLOWING_MAELSTROM_AURA     = 384669,
    SPELL_SHAMAN_OVERFLOWING_MAELSTROM_TALENT   = 384149,
    SPELL_SHAMAN_PATH_OF_FLAMES_SPREAD          = 210621,
    SPELL_SHAMAN_PATH_OF_FLAMES_TALENT          = 201909,
    SPELL_SHAMAN_POWER_SURGE                    = 40466,
    SPELL_SHAMAN_PRIMORDIAL_WAVE_DAMAGE         = 375984,
    SPELL_SHAMAN_RESTORATIVE_MISTS              = 114083,
    SPELL_SHAMAN_RESTORATIVE_MISTS_INITIAL      = 294020,
    SPELL_SHAMAN_RIPTIDE                        = 61295,
    SPELL_SHAMAN_SPIRIT_WOLF_TALENT             = 260878,
    SPELL_SHAMAN_SPIRIT_WOLF_PERIODIC           = 260882,
    SPELL_SHAMAN_SPIRIT_WOLF_AURA               = 260881,
    SPELL_SHAMAN_STORMBLAST_DAMAGE              = 390287,
    SPELL_SHAMAN_STORMBLAST_PROC                = 470466,
    SPELL_SHAMAN_STORMBLAST_TALENT              = 319930,
    SPELL_SHAMAN_STORMFLURRY                    = 344357,
    SPELL_SHAMAN_STORMFLURRY_ARTIFACT           = 198367,
    SPELL_SHAMAN_STORMKEEPER                    = 191634,
    SPELL_SHAMAN_POWER_OF_THE_MAELSTROM_BUFF    = 191877,
    SPELL_SHAMAN_FUSION_OF_ELEMENTS             = 462840,
    SPELL_SHAMAN_FEEDBACK_LOOP                  = 1270064,
    SPELL_SHAMAN_ELEMENTAL_SET_4PC              = 1296626,
    SPELL_SHAMAN_FLOWING_ELEMENTS               = 1300219,
    SPELL_SHAMAN_MASTER_OF_THE_ELEMENTS_BUFF    = 260734,
    SPELL_SHAMAN_EARTH_SHOCK                    = 8042,
    SPELL_SHAMAN_MYSTIC_KNOWLEDGE               = 1270450,
    SPELL_SHAMAN_LIGHTNING_SHIELD               = 192106,
    SPELL_SHAMAN_LIGHTNING_CAPACITOR            = 462862,
    SPELL_SHAMAN_MOUNTAINS_WILL_FALL            = 381726,
    SPELL_SHAMAN_EARTH_SHOCK_OVERLOAD           = 381725,
    SPELL_SHAMAN_EARTHQUAKE_OVERLOAD_TICK       = 298765,
    SPELL_SHAMAN_EARTHQUAKE_OVERLOAD            = 298762,
    SPELL_SHAMAN_RESTORATION_SET_2PC            = 1296629,
    SPELL_SHAMAN_RESTORATION_SET_4PC            = 1296630,
    SPELL_SHAMAN_RESTORATION_SET_WATERY_SHIELD  = 1300642,
    SPELL_SHAMAN_STORMSTRIKE                    = 17364,
    SPELL_SHAMAN_STORMSTRIKE_DAMAGE_MAIN_HAND   = 32175,
    SPELL_SHAMAN_STORMSTRIKE_DAMAGE_OFF_HAND    = 32176,
    SPELL_SHAMAN_STORMSURGE_PROC                = 201846,
    SPELL_SHAMAN_STORMWEAVER_PVP_TALENT         = 410673,
    SPELL_SHAMAN_STORMWEAVER_PVP_TALENT_BUFF    = 410681,
    SPELL_SHAMAN_T29_2P_ELEMENTAL_DAMAGE_BUFF   = 394651,
    SPELL_SHAMAN_ARC_DISCHARGE                  = 455096,
    SPELL_SHAMAN_ARC_DISCHARGE_BUFF             = 470532,
    SPELL_SHAMAN_CONDUCTIVE_ENERGY              = 455123,
    SPELL_SHAMAN_LIGHTNING_ROD_DEBUFF           = 197209,
    SPELL_SHAMAN_LIGHTNING_ROD_DAMAGE           = 197568,
    SPELL_SHAMAN_LIGHTNING_STRIKES              = 384450,
    SPELL_SHAMAN_LIGHTNING_STRIKES_BUFF         = 384451,
    SPELL_SHAMAN_SUPERCHARGE                    = 455110,
    SPELL_SHAMAN_THUNDER_CAPACITOR              = 1262635,
    SPELL_SHAMAN_UNLIMITED_POWER                = 454391,
    SPELL_SHAMAN_UNLIMITED_POWER_HASTE          = 454394,
    SPELL_SHAMAN_TEMPEST                        = 452201,
    SPELL_SHAMAN_TEMPEST_OVERRIDE               = 454015,
    SPELL_SHAMAN_TEMPEST_TALENT                 = 454009,
    SPELL_SHAMAN_THORIMS_INVOCATION             = 384444,
    SPELL_SHAMAN_TIDAL_WAVES                    = 53390,
    SPELL_SHAMAN_TOTEMIC_POWER_ARMOR            = 28827,
    SPELL_SHAMAN_TOTEMIC_POWER_ATTACK_POWER     = 28826,
    SPELL_SHAMAN_TOTEMIC_POWER_MP5              = 28824,
    SPELL_SHAMAN_TOTEMIC_POWER_SPELL_POWER      = 28825,
    SPELL_SHAMAN_UNDULATION_PROC                = 216251,
    SPELL_SHAMAN_UNLIMITED_POWER_BUFF           = 272737,
    SPELL_SHAMAN_UNRELENTING_STORMS_REDUCTION   = 470491,
    SPELL_SHAMAN_UNRELENTING_STORMS_TALENT      = 470490,
    SPELL_SHAMAN_UNRULY_WINDS                   = 390288,
    SPELL_SHAMAN_VOLTAIC_BLAZE_DAMAGE           = 470057,
    SPELL_SHAMAN_VOLTAIC_BLAZE_OVERRIDE         = 470058,
    SPELL_SHAMAN_VOLTAIC_BLAZE_NATURE_DAMAGE    = 1259101,
    SPELL_SHAMAN_PURGING_FLAMES_TALENT          = 1259471,
    SPELL_SHAMAN_PURGING_FLAMES                 = 1259491,
    SPELL_SHAMAN_WINDFURY_ATTACK                = 25504,
    SPELL_SHAMAN_WINDFURY_AURA                  = 319773,
    SPELL_SHAMAN_WINDFURY_ENCHANTMENT           = 334302,
    SPELL_SHAMAN_WINDFURY_VISUAL_1              = 466440,
    SPELL_SHAMAN_WINDFURY_VISUAL_2              = 466442,
    SPELL_SHAMAN_WINDFURY_VISUAL_3              = 466443,
    SPELL_SHAMAN_WIND_RUSH                      = 192082,
    SPELL_SHAMAN_WINDSTRIKE_DAMAGE_MAIN_HAND    = 115357,
    SPELL_SHAMAN_WINDSTRIKE_DAMAGE_OFF_HAND     = 115360,
    SPELL_SHAMAN_WINDVEIL                       = 355634
};

enum ShamanSpellLabels
{
    SPELL_LABEL_SHAMAN_WINDFURY_TOTEM           = 1038,
};

enum ShamanEnhancementTotemicEffects
{
    SPELL_SHAMAN_SURGING_TOTEM_PERIODIC         = 455593,
    SPELL_SHAMAN_SURGING_TOTEM_RECALL_OVERRIDE  = 1221347,
    SPELL_SHAMAN_TREMOR                         = 455622,
    SPELL_SHAMAN_EARTHSURGE                     = 455590,
    SPELL_SHAMAN_SPLITSTREAM                    = 445035,
    SPELL_SHAMAN_SPLITSTREAM_SUNDERING          = 467283,
    SPELL_SHAMAN_HOT_HAND_BUFF                  = 215785,
    SPELL_SHAMAN_WHIRLING_FIRE                  = 453405,
    SPELL_SHAMAN_WHIRLING_EARTH                 = 453406,
    SPELL_SHAMAN_LIVELY_TOTEMS                  = 445034,
    SPELL_SHAMAN_LIVELY_TOTEMS_SUMMON           = 458101,
    SPELL_SHAMAN_SEARING_VOLLEY                 = 458147,
    SPELL_SHAMAN_TOTEMIC_MOMENTUM               = 1260644,
    SPELL_SHAMAN_PRIMAL_CATALYST                = 1260874,
    SPELL_SHAMAN_PRIMAL_CATALYST_BUFF           = 1260880,
    SPELL_SHAMAN_ELEMENTAL_ASSAULT              = 210853,
    SPELL_SHAMAN_SURGING_ELEMENTS               = 382042,
    SPELL_SHAMAN_SURGING_ELEMENTS_HASTE         = 382043,
    SPELL_SHAMAN_STATIC_ACCUMULATION            = 384411,
    SPELL_SHAMAN_PRIMORDIAL_FIRE                = 1218113,
    SPELL_SHAMAN_PRIMORDIAL_FROST               = 1218116,
    SPELL_SHAMAN_PRIMORDIAL_LIGHTNING           = 1218118,
    SPELL_SHAMAN_ENHANCEMENT_12_1_SET_4PC       = 1296628,
    SPELL_SHAMAN_SHORT_CIRCUIT                  = 1299991,
    SPELL_SHAMAN_SUNDERING_TALENT               = 197214,
    SPELL_SHAMAN_TOTEMIC_REBOUND                = 445025,
};

constexpr uint32 NPC_SHAMAN_SEARING_TOTEM = 2523;

// The effectiveness (percent) a script passes to a spell it casts as a reduced or increased copy (Earthsurge's Tremor,
// Splitstream's Sundering, Primal Catalyst's Lava Lash); read by the copy's damage calculation.
struct ShamanCastEffectiveness
{
    float Pct = 100.0f;
};

// The damage a script passes to a spell whose hit is a share of another spell's hit (Storm Unleashed's electrocute).
struct ShamanDamageShare
{
    int32 Damage = 0;
};

// The percent Stormkeeper's effect 1 added to the Lightning Bolt whose Overload this is; the Overload deals it too.
struct ShamanStormkeeperOverload
{
    float DamagePct = 0.0f;
};

// The Flame Shock that another spell applies (Voltaic Blaze, Ascendance): it generates no Maelstrom.
struct ShamanAppliedFlameShock { };

static void ApplyCastEffectiveness(Spell const* spell, float& pctMod)
{
    if (ShamanCastEffectiveness const* effectiveness = std::any_cast<ShamanCastEffectiveness>(&spell->m_customArg))
        pctMod *= effectiveness->Pct / 100.0f;
}

// Earth Shield (974, 383648) raises the healing its target receives from its shaman. A totem's heal has the totem as its
// caster, so Unit::SpellHealingBonusTaken does not match it with the shaman's aura: the totem heals apply effect 0 here.
static void ApplyEarthShieldToTotemHeal(Spell const* spell, Unit const* victim, float& pctMod)
{
    Unit const* totem = spell->GetCaster()->ToUnit();
    Unit const* shaman = totem && totem->IsTotem() ? totem->GetOwner() : nullptr;
    if (!shaman)
        return;

    for (uint32 shieldId : { SPELL_SHAMAN_EARTH_SHIELD, SPELL_SHAMAN_EARTH_SHIELD_SELF })
        if (AuraEffect const* shield = victim->GetAuraEffect(shieldId, EFFECT_0, shaman->GetGUID()))
            if (shield->IsAffectingSpell(spell->GetSpellInfo()))
            {
                AddPct(pctMod, shield->GetAmount());
                return;
            }
}

static bool IsEnhancementShaman(Unit const* unit)
{
    Player const* player = unit ? unit->ToPlayer() : nullptr;
    return player && player->GetPrimarySpecialization() == ChrSpecialization::ShamanEnhancement;
}

enum ShamanRestorationTotemicSpells
{
    SPELL_SHAMAN_EARTHLIVING_WEAPON             = 382021,
    SPELL_SHAMAN_EARTHLIVING_WEAPON_PROC        = 382022,
    SPELL_SHAMAN_EARTHLIVING_WEAPON_ENCHANT     = 382023,
    SPELL_SHAMAN_EARTHLIVING_HEAL               = 382024,
    SPELL_SHAMAN_STORMSTREAM_TOTEM_TALENT       = 1267016,
    SPELL_SHAMAN_STORMSTREAM_TOTEM              = 1267068,
    SPELL_SHAMAN_STORMSTREAM_TOTEM_OVERRIDE     = 1267089,
    SPELL_SHAMAN_STORMSTREAM_TOTEM_SWIFTNESS    = 1267120,
    SPELL_SHAMAN_STORMSTREAM_TOTEM_HEAL         = 1267745,
    SPELL_SHAMAN_ELEMENTAL_RESISTANCE_TALENT    = 462368,
    SPELL_SHAMAN_ELEMENTAL_RESISTANCE_BUFF      = 462568,
    SPELL_SHAMAN_SPIRIT_LINK_TOTEM_SUMMON       = 98008,
    SPELL_SHAMAN_SPOUTING_SPIRITS               = 462383,
    SPELL_SHAMAN_SPOUTING_SPIRITS_HEAL          = 462384,
    SPELL_SHAMAN_STORMSWELL                     = 1268684,
    SPELL_SHAMAN_HEALING_STREAM_TOTEM_RESTO     = 5394,
    SPELL_SHAMAN_RIPTIDE_HEAL                   = 61295,
    SPELL_SHAMAN_HEALING_WAVE_HEAL              = 77472,
    SPELL_SHAMAN_HEALING_SURGE_HEAL             = 8004,
    SPELL_SHAMAN_CHAIN_HEAL_HEAL                = 1064,
    SPELL_SHAMAN_WHIRLING_EARTH_RESTO           = 453406,
    SPELL_SHAMAN_WHIRLING_WATER                 = 453407,
    SPELL_SHAMAN_NATURES_SWIFTNESS_RESTO        = 378081,
    SPELL_SHAMAN_ANCESTRAL_SWIFTNESS_RESTO      = 443454,
    SPELL_SHAMAN_SWELLING_TIDES                 = 1312843,
    SPELL_SHAMAN_HEALING_TIDE_HEAL              = 114942,
    SPELL_SHAMAN_TIDECALLERS_GUARD_ENCHANT      = 457493,
    SPELL_SHAMAN_POISON_CLEANSING_DISPEL        = 383015,
    SPELL_SHAMAN_JET_STREAM                     = 462817,
};

constexpr uint32 NPC_SHAMAN_HEALING_TIDE_TOTEM = 59764;

enum ShamanRestorationTalentSpells
{
    SPELL_SHAMAN_UNDERCURRENT                   = 382194,
    SPELL_SHAMAN_RESURGENCE                     = 16196,
    SPELL_SHAMAN_RESURGENCE_ENERGIZE            = 101033,
    SPELL_SHAMAN_PRIMAL_TIDE_CORE               = 382045,
    SPELL_SHAMAN_MANA_SPRING                    = 381930,
    SPELL_SHAMAN_MANA_SPRING_ENERGIZE           = 404551,
    SPELL_SHAMAN_LIVING_STREAM                  = 382482,
    SPELL_SHAMAN_COALESCING_WATER               = 470076,
    SPELL_SHAMAN_COALESCING_WATER_BUFF          = 470077,
    SPELL_SHAMAN_TIDEWATERS                     = 462424,
    SPELL_SHAMAN_TIDEWATERS_HEAL                = 462425,
    SPELL_SHAMAN_TORRENT                        = 200072,
    SPELL_SHAMAN_WIND_BARRIER                   = 445031,
    SPELL_SHAMAN_WIND_BARRIER_ABSORB            = 457387,
    SPELL_SHAMAN_WIND_BARRIER_COOLDOWN          = 457390,
    SPELL_SHAMAN_TOTEMIC_REBOUND_TALENT         = 445025,
    SPELL_SHAMAN_TOTEMIC_REBOUND_CHAIN_HEAL     = 458357,
    SPELL_SHAMAN_AMPLIFICATION_CORE_TALENT      = 445029,
    SPELL_SHAMAN_FLOW_OF_THE_TIDES              = 382039,
    SPELL_SHAMAN_SURGING_TOTEM                  = 444995,
    SPELL_SHAMAN_DOWNPOUR_OVERRIDE              = 462488,
    SPELL_SHAMAN_DOWNPOUR_HEAL                  = 207778,
    SPELL_SHAMAN_AMPLIFICATION_CORE_AURA        = 456369,
    SPELL_SHAMAN_SPIRIT_LINK_TOTEM_AURA         = 98007,
    SPELL_SHAMAN_SPIRIT_LINK                    = 98021,
};

// One `Combat proc talent` event for a bot shaman's Restoration talent effect while `Bot.Debug.SpellHits` is on.
static void ShamanTalentEvent(Unit const* shaman, uint32 talentId, uint32 spellId, Unit const* target, int64 value)
{
    if (!sBotCombatMetrics->IsSpellHitsEnabled() || !shaman || !shaman->IsPlayer() || !shaman->ToPlayer()->GetSession()->IsBotSession())
        return;
    BotEvent("Combat", "proc", "talent").Bot(shaman->ToPlayer()).UInt("talent", talentId).UInt("spell", spellId)
        .Str("target", target ? target->GetName() : "").Int("value", value).Emit();
}

// The alive group members of the shaman in its map (the shaman alone when ungrouped).
static std::vector<Unit*> ShamanGroupMembers(Unit* shaman)
{
    std::vector<Unit*> members;
    Player* player = shaman ? shaman->ToPlayer() : nullptr;
    Group* group = player ? player->GetGroup() : nullptr;
    if (!group)
    {
        if (shaman && shaman->IsAlive())
            members.push_back(shaman);
        return members;
    }
    for (GroupReference const& ref : group->GetMembers())
        if (Player* member = ref.GetSource())
            if (member->IsInMap(shaman) && member->IsAlive())
                members.push_back(member);
    return members;
}

// The shaman's Riptides active on its group members.
static uint32 CountActiveRiptides(Unit* shaman)
{
    uint32 count = 0;
    for (Unit* member : ShamanGroupMembers(shaman))
        if (member->HasAura(SPELL_SHAMAN_RIPTIDE_HEAL, shaman->GetGUID()))
            ++count;
    return count;
}

// The shaman's alive totems (the totem summon slots).
static std::vector<Creature*> ShamanTotems(Unit const* shaman)
{
    std::vector<Creature*> totems;
    for (uint8 slot = SUMMON_SLOT_TOTEM; slot < MAX_TOTEM_SLOT; ++slot)
        if (!shaman->m_SummonSlot[slot].IsEmpty())
            if (Creature* totem = ObjectAccessor::GetCreature(*shaman, shaman->m_SummonSlot[slot]))
                if (totem->IsTotem() && totem->IsAlive())
                    totems.push_back(totem);
    return totems;
}

// Tidewaters 462424: casting Surging Totem (Healing Rain without it) or the class set's Healing Rain heals each ally carrying
// the shaman's Riptide by 462425.
static void Tidewaters(Unit* shaman)
{
    if (!shaman->HasAura(SPELL_SHAMAN_TIDEWATERS))
        return;
    for (Unit* member : ShamanGroupMembers(shaman))
        if (member->HasAura(SPELL_SHAMAN_RIPTIDE_HEAL, shaman->GetGUID()))
        {
            shaman->CastSpell(member, SPELL_SHAMAN_TIDEWATERS_HEAL, CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK });
            ShamanTalentEvent(shaman, SPELL_SHAMAN_TIDEWATERS, SPELL_SHAMAN_TIDEWATERS_HEAL, member, 0);
        }
}

// 382024 - Earthliving
// Its healing is all spell power coefficient, so the effectiveness of an application scales the calculated tick. A strengthened
// application lasts its whole time: an ordinary one that lands meanwhile only goes on after it.
class spell_sha_earthliving_heal : public AuraScript
{
public:
    void HandleApplication(int32 effectivenessPct)
    {
        if (effectivenessPct < _effectivenessPct && GameTime::Now() < _strengthenedUntil)
        {
            _ordinaryFollows = true;
            return;
        }
        _effectivenessPct = effectivenessPct;
        _strengthenedUntil = GameTime::Now() + Milliseconds(GetDuration());
        _ordinaryFollows = false;
    }

private:
    void ScaleHeal(AuraEffect const* /*aurEff*/, Unit* /*victim*/, int32& /*healing*/, int32& /*flatMod*/, float& pctMod)
    {
        if (_ordinaryFollows && GameTime::Now() >= _strengthenedUntil)
        {
            _effectivenessPct = 100;
            _ordinaryFollows = false;
        }
        pctMod *= float(_effectivenessPct) / 100.0f;
    }

    void Register() override
    {
        DoEffectCalcDamageAndHealing += AuraEffectCalcHealingFn(spell_sha_earthliving_heal::ScaleHeal, EFFECT_0, SPELL_AURA_PERIODIC_HEAL);
    }

    int32 _effectivenessPct = 100;
    TimePoint _strengthenedUntil = TimePoint::min();
    bool _ordinaryFollows = false;
};

// Earthliving 382024 on the target, its heal over time at effectivenessPct percent (Whirling Earth's 150).
static void ApplyEarthliving(Unit* shaman, Unit* target, int32 effectivenessPct = 100)
{
    if (!shaman || !target || !target->IsAlive())
        return;

    shaman->CastSpell(target, SPELL_SHAMAN_EARTHLIVING_HEAL, CastSpellExtraArgsInit{
        .TriggerFlags = TRIGGERED_FULL_MASK
    });

    if (Aura* earthliving = target->GetAura(SPELL_SHAMAN_EARTHLIVING_HEAL, shaman->GetGUID()))
        if (spell_sha_earthliving_heal* script = earthliving->GetScript<spell_sha_earthliving_heal>())
            script->HandleApplication(effectivenessPct);
}

// Splitstream 445035: a Healing Stream or Stormstream Totem heals one more ally at effect 2's percent.
static int32 SplitstreamPct(Unit const* shaman)
{
    if (AuraEffect const* splitstream = shaman ? shaman->GetAuraEffect(SPELL_SHAMAN_SPLITSTREAM, EFFECT_2) : nullptr)
        return splitstream->GetAmountAsInt();
    return 0;
}

struct spell_sha_maelstrom_weapon_base
{
    static bool Validate();
    static void GenerateMaelstromWeapon(Unit* shaman, int32 stacks);
    // Spends up to stacks Maelstrom Weapon. Without a consuming spell it is a Lightning Bolt, Chain Lightning or Tempest that Thorim's Invocation discharged.
    static void ConsumeMaelstromWeapon(Unit* shaman, Aura* maelstromWeaponVisibleAura, int32 stacks, Spell const* consumingSpell = nullptr);

private:
    static void RemoveConsumedStacks(Unit* shaman, Aura* maelstromWeaponVisibleAura, int32 stacks, Spell const* consumingSpell);
};

class WindfuryProcEvent : public BasicEvent
{
public:
    struct WindfuryProcEventInfo
    {
        Milliseconds Delay;
        uint32 VisualSpellId;
    };

    static constexpr std::array<WindfuryProcEventInfo, 3> Sequence =
    { {
        {.Delay = 500ms, .VisualSpellId = SPELL_SHAMAN_WINDFURY_VISUAL_1 },
        {.Delay = 150ms, .VisualSpellId = SPELL_SHAMAN_WINDFURY_VISUAL_2 },
        {.Delay = 250ms, .VisualSpellId = SPELL_SHAMAN_WINDFURY_VISUAL_3 },
    } };

    WindfuryProcEvent(Unit* shaman, Unit* target, std::ptrdiff_t attacks) : _shaman(shaman), _target(target), _itr(Sequence.begin()), _end(_itr + attacks) { }

    bool Execute(uint64 time, uint32 /*diff*/) override;

    static void Trigger(Unit* shaman, Unit* target);

private:
    Unit* _shaman;
    CastSpellTargetArg _target;
    using EventInfoIterator = decltype(Sequence)::const_iterator;
    EventInfoIterator _itr;
    EventInfoIterator _end;
};

// 273221 - Aftershock
class spell_sha_aftershock : public AuraScript
{
    bool Validate(SpellInfo const* /*spellEntry*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_AFTERSHOCK_ENERGIZE });
    }

    static bool CheckProc(AuraScript const&, AuraEffect const* aurEff, ProcEventInfo const& eventInfo)
    {
        if (Spell const* procSpell = eventInfo.GetProcSpell())
            if (Optional<int32> cost = procSpell->GetPowerTypeCostAmount(POWER_MAELSTROM))
                return cost > 0 && roll_chance(aurEff->GetAmount());

        return false;
    }

    static void HandleEffectProc(AuraScript const&, AuraEffect const* aurEff, ProcEventInfo const& eventInfo)
    {
        Spell const* procSpell = eventInfo.GetProcSpell();
        eventInfo.GetActor()->CastSpell(eventInfo.GetActor(), SPELL_SHAMAN_AFTERSHOCK_ENERGIZE, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = procSpell,
            .TriggeringAura = aurEff,
            .SpellValueOverrides = { { SPELLVALUE_BASE_POINT0, static_cast<SpellEffectValue>(*procSpell->GetPowerTypeCostAmount(POWER_MAELSTROM)) } }
        });
    }

    void Register() override
    {
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_sha_aftershock::CheckProc, EFFECT_0, SPELL_AURA_DUMMY);
        OnEffectProc += AuraEffectProcFn(spell_sha_aftershock::HandleEffectProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 108281 - Ancestral Guidance
class spell_sha_ancestral_guidance : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_ANCESTRAL_GUIDANCE_HEAL });
    }

    static bool CheckProc(AuraScript const&, ProcEventInfo const& eventInfo)
    {
        if (eventInfo.GetSpellInfo() && eventInfo.GetSpellInfo()->Id == SPELL_SHAMAN_ANCESTRAL_GUIDANCE_HEAL)
            return false;

        if (!eventInfo.GetHealInfo() && !eventInfo.GetDamageInfo())
            return false;

        return true;
    }

    void HandleEffectProc(AuraEffect const* aurEff, ProcEventInfo const& eventInfo)
    {
        PreventDefaultAction();
        SpellEffectValue bp0 = CalculatePct(eventInfo.GetDamageInfo() ? eventInfo.GetDamageInfo()->GetDamage() : eventInfo.GetHealInfo()->GetHeal(), aurEff->GetAmount());
        if (!bp0)
            return;

        eventInfo.GetActor()->CastSpell(eventInfo.GetActor(), SPELL_SHAMAN_ANCESTRAL_GUIDANCE_HEAL, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringAura = aurEff,
            .SpellValueOverrides = { { SPELLVALUE_BASE_POINT0, bp0 } }
        });
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_sha_ancestral_guidance::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_sha_ancestral_guidance::HandleEffectProc, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 114911 - Ancestral Guidance Heal
class spell_sha_ancestral_guidance_heal : public SpellScript
{
    static void ResizeTargets(SpellScript const&, std::list<WorldObject*>& targets)
    {
        Trinity::SelectRandomInjuredTargets(targets, 3, true);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_sha_ancestral_guidance_heal::ResizeTargets, EFFECT_0, TARGET_UNIT_CASTER_AREA_RAID);
    }
};

// 462764 - Arctic Snowstorm
class spell_sha_arctic_snowstorm : public AuraScript
{
    bool Validate(SpellInfo const* /*spellEntry*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_ARCTIC_SNOWSTORM_AREATRIGGER });
    }

    static void HandleEffectProc(AuraScript const&, AuraEffect const* /*aurEff*/, ProcEventInfo const& eventInfo)
    {
        eventInfo.GetActor()->CastSpell(eventInfo.GetActionTarget(), SPELL_SHAMAN_ARCTIC_SNOWSTORM_AREATRIGGER,
            CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR });
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_sha_arctic_snowstorm::HandleEffectProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 198299 - Gathering Storms
class spell_sha_artifact_gathering_storms : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_GATHERING_STORMS, SPELL_SHAMAN_GATHERING_STORMS_BUFF });
    }

    bool Load() override
    {
        return GetCaster()->HasAuraEffect(SPELL_SHAMAN_GATHERING_STORMS, EFFECT_0);
    }

    void TriggerBuff(SpellEffIndex effIndex) const
    {
        AuraEffect const* gatheringStorms = GetCaster()->GetAuraEffect(SPELL_SHAMAN_GATHERING_STORMS, EFFECT_0);
        if (!gatheringStorms)
            return;

        GetCaster()->CastSpell(GetCaster(), SPELL_SHAMAN_GATHERING_STORMS_BUFF, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .SpellValueOverrides = { { SPELLVALUE_BASE_POINT0, gatheringStorms->GetAmount() * GetUnitTargetCountForEffect(effIndex) } }
        });
    }

    void Register() override
    {
        OnEffectHit += SpellEffectFn(spell_sha_artifact_gathering_storms::TriggerBuff, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 114052 - Ascendance (Restoration)
// "Healing Wave ... heals $s14 additional $Lally:allies; at $s15% effectiveness": a Healing Wave the shaman casts while ascended
// also heals effect 13's count of the most injured other allies within 40 yd with a triggered Healing Wave at effect 14's
// percent effectiveness (spell_sha_healing_wave applies it).
class spell_sha_ascendance_restoration : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_HEALING_WAVE_HEAL }) && ValidateSpellEffect({ { spellInfo->Id, EFFECT_14 } });
    }

    static bool CheckProc(AuraScript const&, ProcEventInfo const& procInfo)
    {
        Spell const* procSpell = procInfo.GetProcSpell();
        return procInfo.GetSpellInfo() && procInfo.GetSpellInfo()->Id == SPELL_SHAMAN_HEALING_WAVE_HEAL && procSpell && !procSpell->IsTriggered()
            && procInfo.GetHealInfo() && procInfo.GetHealInfo()->GetOriginalHeal();
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo const& procInfo)
    {
        Unit* shaman = GetTarget();
        AuraEffect const* effectiveness = GetEffect(EFFECT_14);
        if (!effectiveness)
            return;
        Unit* healed = procInfo.GetActionTarget();
        std::list<Unit*> allies;
        Trinity::AnyFriendlyUnitInObjectRangeCheck check(shaman, shaman, 40.0f, true);
        Trinity::UnitListSearcher searcher(shaman, allies, check);
        Cell::VisitAllObjects(shaman, searcher, 40.0f);
        allies.remove_if([&](Unit* ally) { return ally == healed || !ally->IsAlive() || ally->IsFullHealth() || !shaman->IsInRaidWith(ally); });
        allies.sort([](Unit const* a, Unit const* b) { return a->GetHealthPct() < b->GetHealthPct(); });
        int32 count = std::max<int32>(1, aurEff->GetAmountAsInt());
        for (Unit* ally : allies)
        {
            if (count-- <= 0)
                break;
            shaman->CastSpell(ally, SPELL_SHAMAN_HEALING_WAVE_HEAL, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_FULL_MASK,
                .TriggeringAura = aurEff,
                .CustomArg = ShamanCastEffectiveness{ .Pct = float(effectiveness->GetAmount()) }
            });
        }
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_sha_ascendance_restoration::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_sha_ascendance_restoration::HandleProc, EFFECT_13, SPELL_AURA_DUMMY);
    }
};

// 77472 - Healing Wave
// Ascendance 114052: "Healing Wave always critical heals" (the aura has no effect for it). The copies Ascendance and Whirling
// Water 453407 cast heal at their effectiveness; the spell's healing is all spell power coefficient, so the calculated heal is scaled.
class spell_sha_healing_wave : public SpellScript
{
    void CalcCritChance(Unit const* /*victim*/, float& critChance) const
    {
        if (GetCaster()->HasAura(SPELL_SHAMAN_ASCENDANCE_RESTORATION))
            critChance = 100.0f;
    }

    void ScaleHeal(SpellEffectInfo const& /*spellEffectInfo*/, Unit* /*victim*/, int32& /*healing*/, int32& /*flatMod*/, float& pctMod) const
    {
        ApplyCastEffectiveness(GetSpell(), pctMod);
    }

    void Register() override
    {
        OnCalcCritChance += SpellOnCalcCritChanceFn(spell_sha_healing_wave::CalcCritChance);
        CalcHealing += SpellCalcHealingFn(spell_sha_healing_wave::ScaleHeal);
    }
};

// 390370 - Ashen Catalyst
class spell_sha_ashen_catalyst : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_LAVA_LASH, SPELL_SHAMAN_FLAME_SHOCK });
    }

    static bool CheckProc(AuraScript const&, AuraEffect const* /*aurEff*/, ProcEventInfo const& eventInfo)
    {
        Unit* target = eventInfo.GetActionTarget();
        return target && target->HasAura(SPELL_SHAMAN_FLAME_SHOCK, eventInfo.GetActor()->GetGUID());
    }

    void ReduceLavaLashCooldown(AuraEffect const* aurEff, ProcEventInfo const& /*procInfo*/) const
    {
        GetTarget()->GetSpellHistory()->ModifyCooldown(SPELL_SHAMAN_LAVA_LASH, -Milliseconds(aurEff->GetAmountAsInt()));
    }

    void Register() override
    {
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_sha_ashen_catalyst::CheckProc, EFFECT_0, SPELL_AURA_DUMMY);
        OnEffectProc += AuraEffectProcFn(spell_sha_ashen_catalyst::ReduceLavaLashCooldown, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 188443 - Chain Lightning
class spell_sha_chain_lightning_crash_lightning : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_CRASH_LIGHTNING, SPELL_SHAMAN_CRASH_LIGHTNING_DAMAGE_BUFF });
    }

    bool Load() override
    {
        return GetCaster()->HasSpell(SPELL_SHAMAN_CRASH_LIGHTNING);
    }

    void HandleCooldownReduction(SpellEffIndex /*effIndex*/) const
    {
        GetCaster()->GetSpellHistory()->ModifyCooldown(SPELL_SHAMAN_CRASH_LIGHTNING, Milliseconds(-GetEffectValueAsInt()) * GetUnitTargetCountForEffect(EFFECT_0));
    }

    void HandleDamageBuff(SpellEffIndex effIndex) const
    {
        int64 targetsHit = GetUnitTargetCountForEffect(effIndex);
        if (targetsHit > 1)
            GetCaster()->CastSpell(GetCaster(), SPELL_SHAMAN_CRASH_LIGHTNING_DAMAGE_BUFF, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
                .SpellValueOverrides = { { SPELLVALUE_AURA_STACK, int32(targetsHit) } }
            });
    }

    void Register() override
    {
        OnEffectLaunch += SpellEffectFn(spell_sha_chain_lightning_crash_lightning::HandleCooldownReduction, EFFECT_1, SPELL_EFFECT_DUMMY);
        OnEffectLaunch += SpellEffectFn(spell_sha_chain_lightning_crash_lightning::HandleDamageBuff, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 188443 - Chain Lightning
class spell_sha_chain_lightning_energize : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_CHAIN_LIGHTNING_ENERGIZE })
            && ValidateSpellEffect({ { SPELL_SHAMAN_MAELSTROM_CONTROLLER, EFFECT_4 } });
    }

    bool Load() override
    {
        return GetCaster()->HasAuraEffect(SPELL_SHAMAN_MAELSTROM_CONTROLLER, EFFECT_4);
    }

    void HandleScript(SpellEffIndex /*effIndex*/) const
    {
        if (AuraEffect const* energizeAmount = GetCaster()->GetAuraEffect(SPELL_SHAMAN_MAELSTROM_CONTROLLER, EFFECT_4))
            GetCaster()->CastSpell(GetCaster(), SPELL_SHAMAN_CHAIN_LIGHTNING_ENERGIZE, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
                .TriggeringAura = energizeAmount,
                .SpellValueOverrides = { { SPELLVALUE_BASE_POINT0, energizeAmount->GetAmount() * GetUnitTargetCountForEffect(EFFECT_0) } }
            });
    }

    void Register() override
    {
        OnEffectLaunch += SpellEffectFn(spell_sha_chain_lightning_energize::HandleScript, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 45297 - Chain Lightning Overload
class spell_sha_chain_lightning_overload : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_CHAIN_LIGHTNING_OVERLOAD_ENERGIZE })
            && ValidateSpellEffect({ { SPELL_SHAMAN_MAELSTROM_CONTROLLER, EFFECT_5 } });
    }

    bool Load() override
    {
        return GetCaster()->HasAuraEffect(SPELL_SHAMAN_MAELSTROM_CONTROLLER, EFFECT_5);
    }

    void HandleScript(SpellEffIndex /*effIndex*/) const
    {
        if (AuraEffect const* energizeAmount = GetCaster()->GetAuraEffect(SPELL_SHAMAN_MAELSTROM_CONTROLLER, EFFECT_5))
            GetCaster()->CastSpell(GetCaster(), SPELL_SHAMAN_CHAIN_LIGHTNING_OVERLOAD_ENERGIZE, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
                .TriggeringAura = energizeAmount,
                .SpellValueOverrides = { { SPELLVALUE_BASE_POINT0, energizeAmount->GetAmount() * GetUnitTargetCountForEffect(EFFECT_0) } }
            });
    }

    void Register() override
    {
        OnEffectLaunch += SpellEffectFn(spell_sha_chain_lightning_overload::HandleScript, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 384363 - Converging Storms
class spell_sha_converging_storms : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_CONVERGING_STORMS, SPELL_SHAMAN_GATHERING_STORMS_BUFF });
    }

    bool Load() override
    {
        return GetCaster()->HasAuraEffect(SPELL_SHAMAN_CONVERGING_STORMS, EFFECT_0);
    }

    void TriggerBuff(SpellEffIndex effIndex) const
    {
        AuraEffect const* convergingStorms = GetCaster()->GetAuraEffect(SPELL_SHAMAN_CONVERGING_STORMS, EFFECT_0);
        if (!convergingStorms)
            return;

        GetCaster()->CastSpell(GetCaster(), SPELL_SHAMAN_GATHERING_STORMS_BUFF, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .SpellValueOverrides = { { SPELLVALUE_AURA_STACK, std::min<int32>(GetUnitTargetCountForEffect(effIndex), 6) } }
        });
    }

    void Register() override
    {
        OnEffectHit += SpellEffectFn(spell_sha_converging_storms::TriggerBuff, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 198300 - Converging Storms
class spell_sha_delayed_stormstrike_mod_charge_drop_proc : public AuraScript
{
    void DropAura(ProcEventInfo const& /*eventInfo*/) const
    {
        GetAura()->DropChargeDelayed(1);
    }

    void Register() override
    {
        AfterProc += AuraProcFn(spell_sha_delayed_stormstrike_mod_charge_drop_proc::DropAura);
    }
};

enum ShamanEnhancementWeaponSpells
{
    SPELL_SHAMAN_CRASH_LIGHTNING_WEAPON         = 1252415,
    SPELL_SHAMAN_CRASH_LIGHTNING_DISCHARGE      = 195592,
};

// 1252415 - Crash Lightning (weapon enhancement)
// Stormstrike and Lava Lash discharge Crash Lightning 195592 once per hit, its damage multiplied by the number of
// applications still running. Without Storm Unleashed 1262713 a new Crash Lightning replaces the running application;
// with it every application keeps its own duration ("Multiple applications may overlap"), and the aura's stack count
// is the number of running applications.
class spell_sha_crash_lightning_weapon : public AuraScript
{
public:
    void AddApplication(bool overlaps)
    {
        if (!overlaps)
            _expiries.clear();
        _expiries.push_back(GameTime::Now() + Milliseconds(GetMaxDuration()));
        SyncStacks();
    }

private:
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_CRASH_LIGHTNING_DISCHARGE });
    }

    std::size_t SyncStacks()
    {
        TimePoint now = GameTime::Now();
        std::erase_if(_expiries, [now](TimePoint expiry) { return expiry <= now; });
        std::size_t applications = std::max<std::size_t>(_expiries.size(), 1);
        if (GetStackAmount() != applications)
            GetAura()->SetStackAmount(uint8(std::min<std::size_t>(applications, GetSpellInfo()->StackAmount ? GetSpellInfo()->StackAmount : 1)));
        return applications;
    }

    static bool CheckProc(AuraScript const&, ProcEventInfo const& eventInfo)
    {
        // Stormstrike's own hit also reaches the shaman (its self-targeted effects); only the enemy hit discharges.
        return eventInfo.GetActionTarget() && eventInfo.GetActionTarget() != eventInfo.GetActor();
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo const& eventInfo)
    {
        PreventDefaultAction();

        Unit* shaman = eventInfo.GetActor();
        Unit* target = eventInfo.GetActionTarget();
        int32 applications = int32(SyncStacks());
        shaman->CastSpell(target, SPELL_SHAMAN_CRASH_LIGHTNING_DISCHARGE, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringAura = aurEff,
            .CustomArg = applications
        });
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_sha_crash_lightning_weapon::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_sha_crash_lightning_weapon::HandleProc, EFFECT_0, SPELL_AURA_PROC_TRIGGER_SPELL);
    }

    std::vector<TimePoint> _expiries;
};

// 195592 - Crash Lightning (discharge)
// One discharge carries the damage of every running weapon enhancement application.
class spell_sha_crash_lightning_discharge : public SpellScript
{
    bool Load() override
    {
        return GetSpell()->m_customArg.type() == typeid(int32);
    }

    void ScaleByApplications(SpellEffectInfo const& /*effectInfo*/, Unit* /*victim*/, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
    {
        pctMod *= float(std::max(*std::any_cast<int32>(&GetSpell()->m_customArg), 1));
        // "split between up to 5 enemies in front of you"
        pctMod /= float(std::max<int64>(GetUnitTargetCountForEffect(EFFECT_0), 1));
    }

    void Register() override
    {
        CalcDamage += SpellCalcDamageFn(spell_sha_crash_lightning_discharge::ScaleByApplications);
    }
};

// 187874 - Crash Lightning
// Every cast enhances the weapons (1252415), whatever number of enemies it hit. Storm Unleashed 1252373 electrocutes
// each struck enemy effect 1 more times for effect 0's percent of the hit's damage (1252431). The area trigger
// 1252433 carries no tick timing the server reads: the ticks land 1.3 s and 2.3 s after the hit, as on Warcraft Logs
// (YrXcwT3CxzbGtPQg#1: 41460 -> 42805, 43778; 48025 -> 49337, 50349).
class spell_sha_crash_lightning : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_CRASH_LIGHTNING_WEAPON, SPELL_SHAMAN_CRASH_LIGHTNING_UNLEASHED })
            && ValidateSpellEffect({ { SPELL_SHAMAN_STORM_UNLEASHED_ELECTROCUTE, EFFECT_1 } });
    }

    void Electrocute(SpellEffIndex /*effIndex*/) const
    {
        Unit* shaman = GetCaster();
        Unit* target = GetHitUnit();
        AuraEffect const* stormUnleashed = shaman->GetAuraEffect(SPELL_SHAMAN_STORM_UNLEASHED_ELECTROCUTE, EFFECT_1);
        AuraEffect const* share = shaman->GetAuraEffect(SPELL_SHAMAN_STORM_UNLEASHED_ELECTROCUTE, EFFECT_0);
        if (!target || !stormUnleashed || !share)
            return;

        // effect 0's percent of this hit's damage on this target (its done and taken bonuses, before the critical roll)
        int32 const damage = CalculatePct(GetHitDamage(), share->GetAmount());
        if (damage <= 0)
            return;

        for (int32 i = 0; i < stormUnleashed->GetAmount(); ++i)
            shaman->m_Events.AddEventAtOffset([shaman, targetGuid = target->GetGUID(), damage]()
            {
                Unit* struck = ObjectAccessor::GetUnit(*shaman, targetGuid);
                if (!struck || !struck->IsAlive())
                    return;
                CastSpellExtraArgs args(TRIGGERED_FULL_MASK);
                args.SetCustomArg(ShamanDamageShare{ .Damage = damage });
                shaman->CastSpell(struck, SPELL_SHAMAN_CRASH_LIGHTNING_UNLEASHED, args);
            }, 1300ms + i * 1000ms);
    }

    void ApplyWeaponEnhancement() const
    {
        Unit* caster = GetCaster();
        caster->CastSpell(caster, SPELL_SHAMAN_CRASH_LIGHTNING_WEAPON, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringSpell = GetSpell()
        });

        if (Aura* weapon = caster->GetAura(SPELL_SHAMAN_CRASH_LIGHTNING_WEAPON, caster->GetGUID()))
            if (spell_sha_crash_lightning_weapon* script = weapon->GetScript<spell_sha_crash_lightning_weapon>())
                script->AddApplication(caster->HasAura(SPELL_SHAMAN_STORM_UNLEASHED_TALENT));
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_sha_crash_lightning::ApplyWeaponEnhancement);
        OnEffectHitTarget += SpellEffectFn(spell_sha_crash_lightning::Electrocute, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 1252431 - Crash Lightning (Unleashed): the electrocute deals the share of the Crash Lightning hit it was cast with
class spell_sha_crash_lightning_unleashed : public SpellScript
{
    void SetShare(SpellEffIndex /*effIndex*/)
    {
        if (ShamanDamageShare const* share = std::any_cast<ShamanDamageShare>(&GetSpell()->m_customArg))
            SetHitDamage(share->Damage);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_sha_crash_lightning_unleashed::SetShare, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 200076 - Deluge (attached to 77472 - Healing Wave, 8004 - Healing Surge and 1064 - Chain Heal
class spell_sha_deluge : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_RIPTIDE, SPELL_SHAMAN_DELUGE_AURA })
            && ValidateSpellEffect({ { SPELL_SHAMAN_DELUGE_TALENT, EFFECT_0 } });
    }

    void CalculateHealingBonus(SpellEffectInfo const& /*spellEffectInfo*/, Unit const* victim, int32& /*healing*/, int32& /*flatMod*/, float& pctMod) const
    {
        if (AuraEffect const* deluge = GetCaster()->GetAuraEffect(SPELL_SHAMAN_DELUGE_TALENT, EFFECT_0))
            if (victim->GetAura(SPELL_SHAMAN_RIPTIDE, GetCaster()->GetGUID()) || victim->GetAura(SPELL_SHAMAN_DELUGE_AURA, GetCaster()->GetGUID()))
                AddPct(pctMod, deluge->GetAmount());
    }

    void Register() override
    {
        CalcHealing += SpellCalcHealingFn(spell_sha_deluge::CalculateHealingBonus);
    }
};

// 378270 - Deeply Rooted Elements
class spell_sha_deeply_rooted_elements : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_LAVA_BURST, SPELL_SHAMAN_STORMSTRIKE, SPELL_SHAMAN_RIPTIDE,
                SPELL_SHAMAN_ASCENDANCE_ELEMENTAL_AURA, SPELL_SHAMAN_ASCENDANCE_ENHANCEMENT, SPELL_SHAMAN_ASCENDANCE_RESTORATION })
            && ValidateSpellEffect({ { spellInfo->Id, EFFECT_0 } })
            && spellInfo->GetEffect(EFFECT_0).IsAura();
    }

    bool Load() override
    {
        return GetUnitOwner()->IsPlayer();
    }

    bool CheckProc(AuraEffect const* /*aurEff*/, ProcEventInfo const& procInfo)
    {
        if (!procInfo.GetSpellInfo())
            return false;

        if (procInfo.GetSpellInfo()->Id != _triggeringSpellId)
            return false;

        // A Riptide another effect casts (Primal Tide Core) rolls as well; Lava Burst and Stormstrike roll on the shaman's own cast.
        if (procInfo.GetProcSpell() && procInfo.GetProcSpell()->IsTriggered() && _triggeringSpellId != SPELL_SHAMAN_RIPTIDE
            && !procInfo.GetSpellInfo()->HasAttribute(SPELL_ATTR3_NOT_A_PROC))
            return false;

        return roll_chance(_procAttempts++ - 2);
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo const& eventInfo)
    {
        _procAttempts = 0;

        Unit* target = eventInfo.GetActor();

        int32 duration = GetEffect(EFFECT_0)->GetAmountAsInt();
        if (Aura const* ascendanceAura = target->GetAura(_triggeredSpellId))
            duration += ascendanceAura->GetDuration();

        target->CastSpell(target, _triggeredSpellId, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_GCD | TRIGGERED_IGNORE_SPELL_AND_CATEGORY_CD | TRIGGERED_IGNORE_CAST_IN_PROGRESS,
            .TriggeringSpell = eventInfo.GetProcSpell(),
            .TriggeringAura = aurEff,
            .SpellValueOverrides = { { SPELLVALUE_DURATION, duration } }
        });
    }

    void Register() override
    {
        ChrSpecialization specialization = ChrSpecialization::None;
        if (Aura const* aura = GetAura()) // aura doesn't exist at startup validation
            if (Player const* owner = Object::ToPlayer(aura->GetOwner()))
                specialization = owner->GetPrimarySpecialization();

        if (specialization == ChrSpecialization::None || specialization == ChrSpecialization::ShamanElemental)
        {
            DoCheckEffectProc += AuraCheckEffectProcFn(spell_sha_deeply_rooted_elements::CheckProc, EFFECT_1, SPELL_AURA_DUMMY);
            OnEffectProc += AuraEffectProcFn(spell_sha_deeply_rooted_elements::HandleProc, EFFECT_1, SPELL_AURA_DUMMY);
            _triggeringSpellId = SPELL_SHAMAN_LAVA_BURST;
            _triggeredSpellId = SPELL_SHAMAN_ASCENDANCE_ELEMENTAL_AURA;
        }

        if (specialization == ChrSpecialization::None || specialization == ChrSpecialization::ShamanEnhancement)
        {
            DoCheckEffectProc += AuraCheckEffectProcFn(spell_sha_deeply_rooted_elements::CheckProc, EFFECT_2, SPELL_AURA_DUMMY);
            OnEffectProc += AuraEffectProcFn(spell_sha_deeply_rooted_elements::HandleProc, EFFECT_2, SPELL_AURA_DUMMY);
            _triggeringSpellId = SPELL_SHAMAN_STORMSTRIKE;
            _triggeredSpellId = SPELL_SHAMAN_ASCENDANCE_ENHANCEMENT;
        }

        if (specialization == ChrSpecialization::None || specialization == ChrSpecialization::ShamanRestoration)
        {
            DoCheckEffectProc += AuraCheckEffectProcFn(spell_sha_deeply_rooted_elements::CheckProc, EFFECT_3, SPELL_AURA_DUMMY);
            OnEffectProc += AuraEffectProcFn(spell_sha_deeply_rooted_elements::HandleProc, EFFECT_3, SPELL_AURA_DUMMY);
            _triggeringSpellId = SPELL_SHAMAN_RIPTIDE;
            _triggeredSpellId = SPELL_SHAMAN_ASCENDANCE_RESTORATION;
        }
    }

    int32 _procAttempts = 0;
    uint32 _triggeringSpellId = 0;
    uint32 _triggeredSpellId = 0;
};

// 466772 - Doom Winds
class spell_sha_doom_winds : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_DOOM_WINDS_DAMAGE });
    }

    void PeriodicTick(AuraEffect const* aurEff) const
    {
        GetTarget()->CastSpell(GetTarget()->GetPosition(), SPELL_SHAMAN_DOOM_WINDS_DAMAGE, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringAura = aurEff
        });

        // Static Accumulation: effect 0's Maelstrom Weapon stacks every second of Doom Winds
        if (AuraEffect const* staticAccumulation = GetTarget()->GetAuraEffect(SPELL_SHAMAN_STATIC_ACCUMULATION, EFFECT_0))
            spell_sha_maelstrom_weapon_base::GenerateMaelstromWeapon(GetTarget(), staticAccumulation->GetAmountAsInt());
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_sha_doom_winds::PeriodicTick, EFFECT_2, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 335902 - Doom Winds
class spell_sha_doom_winds_legendary : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_DOOM_WINDS_LEGENDARY_COOLDOWN });
    }

    bool CheckProc(AuraEffect const* /*aurEff*/, ProcEventInfo const& procInfo) const
    {
        if (GetTarget()->HasAura(SPELL_SHAMAN_DOOM_WINDS_LEGENDARY_COOLDOWN))
            return false;

        SpellInfo const* spellInfo = procInfo.GetSpellInfo();
        if (!spellInfo)
            return false;

        return spellInfo->HasLabel(SPELL_LABEL_SHAMAN_WINDFURY_TOTEM);
    }

    void Register() override
    {
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_sha_doom_winds_legendary::CheckProc, EFFECT_0, SPELL_AURA_PROC_TRIGGER_SPELL);
    }
};

// 207778 - Downpour: heals up to effect 1's count of injured allies around a rain.
class spell_sha_downpour_heal : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_1 } });
    }

    void FilterTargets(std::list<WorldObject*>& targets) const
    {
        targets.remove_if([](WorldObject const* target) { Unit const* unit = target->ToUnit(); return !unit || unit->IsTotem(); });
        Trinity::SelectRandomInjuredTargets(targets, size_t(std::max(GetEffectInfo(EFFECT_1).CalcValueAsInt(GetCaster()), 1)), true, GetCaster());
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_sha_downpour_heal::FilterTargets, EFFECT_0, TARGET_UNIT_DEST_AREA_ALLY);
    }
};

// 204288 - Earth Shield
class spell_sha_earth_shield : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_EARTH_SHIELD_HEAL });
    }

    bool CheckProc(ProcEventInfo const& eventInfo) const
    {
        if (!eventInfo.GetDamageInfo() || !HasEffect(EFFECT_1) || eventInfo.GetDamageInfo()->GetDamage() < GetTarget()->CountPctFromMaxHealth(GetEffect(EFFECT_1)->GetAmount()))
            return false;
        return true;
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo const& /*eventInfo*/)
    {
        PreventDefaultAction();

        GetTarget()->CastSpell(GetTarget(), SPELL_SHAMAN_EARTH_SHIELD_HEAL, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringAura = aurEff,
            .OriginalCaster = GetCasterGUID()
        });
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_sha_earth_shield::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_sha_earth_shield::HandleProc, EFFECT_1, SPELL_AURA_DUMMY);
    }
};

// 974 - Earth Shield
// 383648 - Earth Shield (Elemental Orbit, on the shaman)
// Damage taken, a hit absorbed whole too, heals the shielded unit with 379 (the shaman's heal, at the aura's proc cooldown); the aura keeps its stacks.
class spell_sha_earth_shield_aura : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_EARTH_SHIELD_PROC_HEAL });
    }

    bool CheckProc(ProcEventInfo const& eventInfo) const
    {
        DamageInfo const* const damage = eventInfo.GetDamageInfo();
        return damage && (damage->GetDamage() > 0 || damage->GetAbsorb() > 0) && GetTarget()->IsAlive();
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo const& /*eventInfo*/)
    {
        PreventDefaultAction();
        GetTarget()->CastSpell(GetTarget(), SPELL_SHAMAN_EARTH_SHIELD_PROC_HEAL, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringAura = aurEff,
            .OriginalCaster = GetCasterGUID()
        });
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_sha_earth_shield_aura::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_sha_earth_shield_aura::HandleProc, EFFECT_1, SPELL_AURA_DUMMY);
    }
};

// 974 - Earth Shield
// With Elemental Orbit 383010 the shaman's Earth Shield on itself is the second Elemental Shield 383648, beside Water Shield
// or Lightning Shield; Earth Shield 974 goes on the one other ally.
class spell_sha_earth_shield_elemental_orbit : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_ELEMENTAL_ORBIT, SPELL_SHAMAN_EARTH_SHIELD_SELF });
    }

    void FilterSelf(WorldObject*& target)
    {
        Unit* caster = GetCaster();
        if (target == caster && caster->HasAura(SPELL_SHAMAN_ELEMENTAL_ORBIT))
        {
            _self = true;
            target = nullptr;
        }
    }

    void HandleAfterCast() const
    {
        if (!_self)
            return;
        Unit* caster = GetCaster();
        caster->CastSpell(caster, SPELL_SHAMAN_EARTH_SHIELD_SELF, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringSpell = GetSpell()
        });
    }

    void Register() override
    {
        OnObjectTargetSelect += SpellObjectTargetSelectFn(spell_sha_earth_shield_elemental_orbit::FilterSelf, EFFECT_ALL, TARGET_UNIT_TARGET_ALLY);
        AfterCast += SpellCastFn(spell_sha_earth_shield_elemental_orbit::HandleAfterCast);
    }

    bool _self = false;
};

// 462862 - Lightning Capacitor: its effect 2 percent more Nature damage (effects 0 and 1) while Lightning Shield is on the shaman
class spell_sha_lightning_capacitor : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_LIGHTNING_SHIELD }) && ValidateSpellEffect({ { spellInfo->Id, EFFECT_2 } });
    }

    void CalcAmount(AuraEffect const* /*aurEff*/, SpellEffectValue& amount, bool& canBeRecalculated) const
    {
        canBeRecalculated = true;
        amount = GetUnitOwner()->HasAura(SPELL_SHAMAN_LIGHTNING_SHIELD) ? GetEffectInfo(EFFECT_2).CalcValue(GetCaster()) : 0;
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_sha_lightning_capacitor::CalcAmount, EFFECT_0, SPELL_AURA_ADD_PCT_MODIFIER);
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_sha_lightning_capacitor::CalcAmount, EFFECT_1, SPELL_AURA_ADD_PCT_MODIFIER);
    }
};

// 192106 - Lightning Shield: Lightning Capacitor follows it
class spell_sha_lightning_shield_capacitor : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_SHAMAN_LIGHTNING_CAPACITOR, EFFECT_2 } });
    }

    void HandleChange(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/) const
    {
        if (Aura* capacitor = GetTarget()->GetAura(SPELL_SHAMAN_LIGHTNING_CAPACITOR))
            for (SpellEffIndex effect : { EFFECT_0, EFFECT_1 })
                if (AuraEffect* effectAura = capacitor->GetEffect(effect))
                    effectAura->RecalculateAmount();
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_sha_lightning_shield_capacitor::HandleChange, EFFECT_0, SPELL_AURA_PROC_TRIGGER_SPELL, AURA_EFFECT_HANDLE_REAL);
        AfterEffectRemove += AuraEffectRemoveFn(spell_sha_lightning_shield_capacitor::HandleChange, EFFECT_0, SPELL_AURA_PROC_TRIGGER_SPELL, AURA_EFFECT_HANDLE_REAL);
    }
};

// 52127 - Water Shield
// 192106 - Lightning Shield
// Instinctive Imbuements 1270350: the shield also applies the shaman's weapon imbuements it knows, and Earth Shield 383648
// on the shaman with Elemental Orbit 383010.
class spell_sha_instinctive_imbuements : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_INSTINCTIVE_IMBUEMENTS, SPELL_SHAMAN_ELEMENTAL_ORBIT, SPELL_SHAMAN_EARTH_SHIELD_SELF });
    }

    bool Load() override
    {
        return GetCaster()->IsPlayer();
    }

    void HandleAfterCast() const
    {
        Player* shaman = GetCaster()->ToPlayer();
        if (!shaman->HasAura(SPELL_SHAMAN_INSTINCTIVE_IMBUEMENTS))
            return;

        CastSpellExtraArgs args(CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK, .TriggeringSpell = GetSpell() });
        // Earthliving Weapon and Flametongue Weapon both imbue the main hand; a shaman that has Earthliving keeps it
        for (uint32 imbue : std::array<uint32, 5>{ SPELL_SHAMAN_WINDFURY_WEAPON_SPELL, SPELL_SHAMAN_FLAMETONGUE_WEAPON_SPELL, SPELL_SHAMAN_EARTHLIVING_WEAPON,
            SPELL_SHAMAN_TIDECALLERS_GUARD, SPELL_SHAMAN_THUNDERSTRIKE_WARD })
        {
            if (!shaman->HasSpell(imbue))
                continue;
            if (imbue == SPELL_SHAMAN_FLAMETONGUE_WEAPON_SPELL && shaman->HasSpell(SPELL_SHAMAN_EARTHLIVING_WEAPON))
                continue;
            shaman->CastSpell(shaman, imbue, args);
        }

        if (shaman->HasAura(SPELL_SHAMAN_ELEMENTAL_ORBIT))
            shaman->CastSpell(shaman, SPELL_SHAMAN_EARTH_SHIELD_SELF, args);
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_sha_instinctive_imbuements::HandleAfterCast);
    }
};

// 8042 - Earth Shock
class spell_sha_earth_shock : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_SHAMAN_T29_2P_ELEMENTAL_DAMAGE_BUFF, EFFECT_0 } });
    }

    void AddScriptedDamageMods()
    {
        if (AuraEffect* t29 = GetCaster()->GetAuraEffect(SPELL_SHAMAN_T29_2P_ELEMENTAL_DAMAGE_BUFF, EFFECT_0))
        {
            SetHitDamage(CalculatePct(GetHitDamage(), 100 + t29->GetAmount()));
            t29->GetBase()->Remove();
        }
    }

    void Register() override
    {
        OnHit += SpellHitFn(spell_sha_earth_shock::AddScriptedDamageMods);
    }
};

// 170374 - Earthen Rage (Passive)
class spell_sha_earthen_rage_passive : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_EARTHEN_RAGE_PERIODIC, SPELL_SHAMAN_EARTHEN_RAGE_DAMAGE });
    }

    static bool CheckProc(AuraScript const&, ProcEventInfo const& procInfo)
    {
        return procInfo.GetSpellInfo() && procInfo.GetSpellInfo()->Id != SPELL_SHAMAN_EARTHEN_RAGE_DAMAGE;
    }

    void HandleEffectProc(AuraEffect const* /*aurEff*/, ProcEventInfo const& eventInfo)
    {
        PreventDefaultAction();
        _procTargetGuid = eventInfo.GetActionTarget()->GetGUID();
        eventInfo.GetActor()->CastSpell(eventInfo.GetActor(), SPELL_SHAMAN_EARTHEN_RAGE_PERIODIC, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK
        });
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_sha_earthen_rage_passive::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_sha_earthen_rage_passive::HandleEffectProc, EFFECT_0, SPELL_AURA_DUMMY);
    }

    ObjectGuid _procTargetGuid;

public:
    ObjectGuid const& GetProcTargetGuid() const
    {
        return _procTargetGuid;
    }
};

// 170377 - Earthen Rage (Proc Aura)
class spell_sha_earthen_rage_proc_aura : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_EARTHEN_RAGE_PASSIVE, SPELL_SHAMAN_EARTHEN_RAGE_DAMAGE });
    }

    void HandleEffectPeriodic(AuraEffect const* /*aurEff*/)
    {
        PreventDefaultAction();
        if (Aura const* aura = GetCaster()->GetAura(SPELL_SHAMAN_EARTHEN_RAGE_PASSIVE))
            if (spell_sha_earthen_rage_passive* script = aura->GetScript<spell_sha_earthen_rage_passive>())
                if (Unit* procTarget = ObjectAccessor::GetUnit(*GetCaster(), script->GetProcTargetGuid()))
                    GetTarget()->CastSpell(procTarget, SPELL_SHAMAN_EARTHEN_RAGE_DAMAGE, CastSpellExtraArgsInit{
                        .TriggerFlags = TRIGGERED_FULL_MASK
                    });
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_sha_earthen_rage_proc_aura::HandleEffectPeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }
};

namespace ShamanElementalOverload
{
// One Overload and, with Feedback Loop, its effect 0 percent chance of one more that does not roll again.
int32 RollFeedbackLoop(Unit const* caster)
{
    if (AuraEffect const* feedbackLoop = caster->GetAuraEffect(SPELL_SHAMAN_FEEDBACK_LOOP, EFFECT_0))
        if (roll_chance(feedbackLoop->GetAmount()))
            return 2;
    return 1;
}

// The Overloads of one cast: the mastery's roll at `chance` percent and, at the cast's primary target, Ascendance's effect 8
// count more, whether or not the mastery rolled one.
int32 Roll(Unit const* caster, float chance, bool primaryTarget)
{
    int32 overloads = roll_chance(chance) ? RollFeedbackLoop(caster) : 0;
    if (primaryTarget)
        if (AuraEffect const* ascendance = caster->GetAuraEffect(SPELL_SHAMAN_ASCENDANCE_ELEMENTAL_AURA, EFFECT_8))
            for (int32 i = 0; i < ascendance->GetAmountAsInt(); ++i)
                overloads += RollFeedbackLoop(caster);
    return overloads;
}

// A Lava Burst that Purging Flames or Ascendance fires rolls Overloads of its own, which deal its share of the damage (`share`: the
// custom argument of the Lava Burst).
void LavaBurst(Unit* caster, Unit* target, std::any const& share)
{
    AuraEffect const* mastery = caster->GetAuraEffect(SPELL_SHAMAN_MASTERY_ELEMENTAL_OVERLOAD, EFFECT_0);
    if (!mastery)
        return;

    int32 const overloads = Roll(caster, mastery->GetAmount(), true);
    for (int32 i = 0; i < overloads; ++i)
        caster->m_Events.AddEventAtOffset([caster, target = target->GetGUID(), share]
        {
            if (Unit* enemy = ObjectAccessor::GetUnit(*caster, target); enemy && enemy->IsAlive())
                caster->CastSpell(enemy, SPELL_SHAMAN_LAVA_BURST_OVERLOAD_DAMAGE, CastSpellExtraArgs(TRIGGERED_FULL_MASK).SetCustomArg(share));
        }, 400ms + Milliseconds(150 * i));
}

// The Maelstrom a Lava Burst that a spell fires gives, energized as Lava Burst (51505).
void EnergizeLavaBurst(Unit* caster, int32 maelstrom)
{
    if (maelstrom > 0 && caster->HasAura(SPELL_SHAMAN_MAELSTROM_CONTROLLER))
        caster->EnergizeBySpell(caster, sSpellMgr->AssertSpellInfo(SPELL_SHAMAN_LAVA_BURST, DIFFICULTY_NONE), maelstrom, POWER_MAELSTROM);
}

// The percent of an Overload's damage Earth Shock, Elemental Blast and Earthquake deal (Mountains Will Fall's effect 0).
float MountainsWillFallPct(Unit const* caster)
{
    AuraEffect const* mountainsWillFall = caster->GetAuraEffect(SPELL_SHAMAN_MOUNTAINS_WILL_FALL, EFFECT_0);
    return mountainsWillFall ? float(mountainsWillFall->GetAmount()) : 100.0f;
}
}

// The area trigger and the damage multiplier of one Earthquake tick.
struct ShamanEarthquakeTick
{
    ObjectGuid AreaTrigger;
    float DamageMultiplier = 1.0f;
};

// 61882, 462620 - Earthquake, 298762 - Earthquake Overload
//  8382 - AreaTriggerId
struct areatrigger_sha_earthquake : AreaTriggerAI
{
    using AreaTriggerAI::AreaTriggerAI;

    void OnCreate(Spell const* creatingSpell) override
    {
        if (Unit* caster = at->GetCaster())
            if (AuraEffect const* earthquake = caster->GetAuraEffect(at->GetSpellId(), EFFECT_1))
                if (earthquake->GetPeriod() > 0)
                    _period = Milliseconds(earthquake->GetPeriod());

        _refreshTimer = _period;

        if (creatingSpell)
            if (float const* damageMultiplier = std::any_cast<float>(&creatingSpell->m_customArg))
                _damageMultiplier = *damageMultiplier;
    }

    void OnUpdate(uint32 diff) override
    {
        _refreshTimer -= Milliseconds(diff);
        while (_refreshTimer <= 0s)
        {
            Strike();
            _refreshTimer += _period;
        }
    }

    // An area trigger whose duration ends is removed without a last OnUpdate: the strike due at the end is dealt here.
    void OnRemove() override
    {
        Milliseconds const remaining(at->GetDuration());
        if (remaining >= 0ms && remaining < _period && _refreshTimer <= remaining)
            Strike();
    }

    // Each target can only be stunned once by each earthquake - keep track of who we already stunned
    bool AddStunnedTarget(ObjectGuid const& guid)
    {
        return _stunnedUnits.insert(guid).second;
    }

private:
    void Strike() const
    {
        // The shaman stays the tick's original caster: its critical strike chance and damage are the shaman's.
        if (Unit* caster = at->GetCaster())
            caster->CastSpell(at->GetPosition(), at->GetSpellId() == SPELL_SHAMAN_EARTHQUAKE_OVERLOAD ? SPELL_SHAMAN_EARTHQUAKE_OVERLOAD_TICK : SPELL_SHAMAN_EARTHQUAKE_TICK,
                CastSpellExtraArgsInit{
                    .TriggerFlags = TRIGGERED_FULL_MASK,
                    .CustomArg = ShamanEarthquakeTick{ .AreaTrigger = at->GetGUID(), .DamageMultiplier = _damageMultiplier }
                });
    }

    Milliseconds _refreshTimer = 1s;
    Milliseconds _period = 1s;
    GuidUnorderedSet _stunnedUnits;
    float _damageMultiplier = 1.0f;
};

// 61882, 462620 - Earthquake
// With Mountains Will Fall each cast rolls the Mastery: Elemental Overload for an Earthquake Overload at the same place.
class spell_sha_earthquake : public SpellScript
{
    static constexpr std::array<std::pair<uint32, SpellEffIndex>, 4> DamageBuffs =
    { {
        { SPELL_SHAMAN_MASTER_OF_THE_ELEMENTS_BUFF, EFFECT_0 },
        { SPELL_SHAMAN_ECHOES_OF_GREAT_SUNDERING_LEGENDARY, EFFECT_1 },
        { SPELL_SHAMAN_ECHOES_OF_GREAT_SUNDERING_TALENT, EFFECT_0 },
        { SPELL_SHAMAN_T29_2P_ELEMENTAL_DAMAGE_BUFF, EFFECT_0 }
    } };

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect(DamageBuffs) && ValidateSpellInfo({ SPELL_SHAMAN_EARTHQUAKE_OVERLOAD, SPELL_SHAMAN_MOUNTAINS_WILL_FALL });
    }

    void SnapshotDamageMultiplier(SpellEffIndex /*effIndex*/) const
    {
        float damageMultiplier = 1.0f;
        for (auto const& [spellId, effect] : DamageBuffs)
        {
            if (AuraEffect* buff = GetCaster()->GetAuraEffect(spellId, effect))
            {
                AddPct(damageMultiplier, buff->GetAmount());
                buff->GetBase()->Remove();
            }
        }

        if (damageMultiplier != 1.0f)
            GetSpell()->m_customArg = damageMultiplier;
    }

    void HandleOverload() const
    {
        Unit* caster = GetCaster();
        AuraEffect const* mastery = caster->GetAuraEffect(SPELL_SHAMAN_MASTERY_ELEMENTAL_OVERLOAD, EFFECT_0);
        WorldLocation const* dest = GetExplTargetDest();
        if (!mastery || !dest || !caster->HasAura(SPELL_SHAMAN_MOUNTAINS_WILL_FALL))
            return;

        int32 const overloads = ShamanElementalOverload::Roll(caster, mastery->GetAmount(), true);
        for (int32 i = 0; i < overloads; ++i)
            caster->m_Events.AddEventAtOffset([caster, dest = dest->GetPosition(), customArg = GetSpell()->m_customArg]
            {
                CastSpellExtraArgs args(TRIGGERED_FULL_MASK);
                if (customArg.has_value())
                    args.SetCustomArg(customArg);
                caster->CastSpell(dest, SPELL_SHAMAN_EARTHQUAKE_OVERLOAD, args);
            }, 400ms + Milliseconds(150 * i));
    }

    void Register() override
    {
        OnEffectLaunch += SpellEffectFn(spell_sha_earthquake::SnapshotDamageMultiplier, EFFECT_2, SPELL_EFFECT_CREATE_AREATRIGGER);
        AfterCast += SpellCastFn(spell_sha_earthquake::HandleOverload);
    }
};

// 77478 - Earthquake tick, 298765 - Earthquake Overload tick
class spell_sha_earthquake_tick : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_EARTHQUAKE_KNOCKING_DOWN });
    }

    void CalculateDamage(SpellEffectInfo const& /*spellEffectInfo*/, Unit const* /*victim*/, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
    {
        if (ShamanEarthquakeTick const* tick = std::any_cast<ShamanEarthquakeTick>(&GetSpell()->m_customArg))
            pctMod *= tick->DamageMultiplier;
        if (GetSpellInfo()->Id == SPELL_SHAMAN_EARTHQUAKE_OVERLOAD_TICK)
            pctMod *= ShamanElementalOverload::MountainsWillFallPct(GetCaster()) / 100.0f;
    }

    // An overloaded Earthquake knocks nobody down.
    void HandleOnHit() const
    {
        Unit* target = GetHitUnit();
        ShamanEarthquakeTick const* tick = std::any_cast<ShamanEarthquakeTick>(&GetSpell()->m_customArg);
        if (!target || !tick || GetSpellInfo()->Id != SPELL_SHAMAN_EARTHQUAKE_TICK || !roll_chance(GetEffectInfo(EFFECT_1).CalcValue()))
            return;

        if (AreaTrigger* areaTrigger = ObjectAccessor::GetAreaTrigger(*GetCaster(), tick->AreaTrigger))
            if (areatrigger_sha_earthquake* eq = CAST_AI(areatrigger_sha_earthquake, areaTrigger->AI()))
                if (eq->AddStunnedTarget(target->GetGUID()))
                    GetCaster()->CastSpell(target, SPELL_SHAMAN_EARTHQUAKE_KNOCKING_DOWN, CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK });
    }

    void Register() override
    {
        CalcDamage += SpellCalcDamageFn(spell_sha_earthquake_tick::CalculateDamage);
        OnHit += SpellHitFn(spell_sha_earthquake_tick::HandleOnHit);
    }
};

// An Elemental Blast fired by Fusion of Elements (and its Overloads) deals Pct percent of its damage.
struct ShamanFusionOfElementsBlast
{
    int32 Pct = 100;
};

// 117014 - Elemental Blast
// 120588 - Elemental Blast Overload
// 465717 - Elemental Blast (Ancestor)
class spell_sha_elemental_blast : public SpellScript
{
    static constexpr std::array<uint32, 3> BuffSpells = { SPELL_SHAMAN_ELEMENTAL_BLAST_CRIT, SPELL_SHAMAN_ELEMENTAL_BLAST_HASTE, SPELL_SHAMAN_ELEMENTAL_BLAST_MASTERY };

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo(
        {
            SPELL_SHAMAN_ELEMENTAL_BLAST_CRIT,
            SPELL_SHAMAN_ELEMENTAL_BLAST_HASTE,
            SPELL_SHAMAN_ELEMENTAL_BLAST_MASTERY
        }) && ValidateSpellEffect({
            { SPELL_SHAMAN_T29_2P_ELEMENTAL_DAMAGE_BUFF, EFFECT_0 }
        });
    }

    void TriggerBuff() const
    {
        TempSummon const* summon = GetCaster()->ToTempSummon();
        Unit* shaman = ElementalBlastRules::BuffTaker(GetCaster(), summon != nullptr, summon ? summon->GetSummonerUnit() : nullptr);
        if (!shaman)
            return;

        std::array<bool, BuffSpells.size()> up;
        std::ranges::transform(BuffSpells, up.begin(), [shaman](uint32 spellId) { return shaman->HasAura(spellId); });
        std::array<double, BuffSpells.size()> weights = ElementalBlastRules::PickWeights(up);
        uint32 const spellId = *Trinity::Containers::SelectRandomWeightedContainerElement(BuffSpells, weights);
        shaman->CastSpell(shaman, spellId, CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK });
    }

    void AddScriptedDamageMods()
    {
        if (ShamanFusionOfElementsBlast const* fusion = std::any_cast<ShamanFusionOfElementsBlast>(&GetSpell()->m_customArg))
            SetHitDamage(CalculatePct(GetHitDamage(), fusion->Pct));

        if (AuraEffect* t29 = GetCaster()->GetAuraEffect(SPELL_SHAMAN_T29_2P_ELEMENTAL_DAMAGE_BUFF, EFFECT_0))
        {
            SetHitDamage(CalculatePct(GetHitDamage(), 100 + t29->GetAmount()));
            t29->GetBase()->Remove();
        }
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_sha_elemental_blast::TriggerBuff);
        OnHit += SpellHitFn(spell_sha_elemental_blast::AddScriptedDamageMods);
    }
};

// 384355 - Elemental Weapons
class spell_sha_elemental_weapons : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_ELEMENTAL_WEAPONS_BUFF });
    }

    bool Load() override
    {
        return GetUnitOwner()->IsPlayer();
    }

    void CheckEnchantments() const
    {
        Player* owner = GetUnitOwner()->ToPlayer();
        int32 enchatmentCount = 0;
        if (owner->HasAura(SPELL_SHAMAN_FLAMETONGUE_WEAPON_AURA))
            ++enchatmentCount;
        if (owner->HasAura(SPELL_SHAMAN_WINDFURY_AURA))
            ++enchatmentCount;

        SpellEffectValue valuePerStack = GetEffect(EFFECT_0)->GetAmount();

        if (Aura* buff = owner->GetAura(SPELL_SHAMAN_ELEMENTAL_WEAPONS_BUFF))
        {
            if (enchatmentCount)
                for (AuraEffect* aurEff : buff->GetAuraEffects())
                    aurEff->ChangeAmount(valuePerStack * enchatmentCount / 10);
            else
                buff->Remove();
        }
        else if (enchatmentCount)
            owner->CastSpell(owner, SPELL_SHAMAN_ELEMENTAL_WEAPONS_BUFF, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
                .SpellValueOverrides = {
                    { SPELLVALUE_BASE_POINT0, valuePerStack * enchatmentCount / 10 },
                    { SPELLVALUE_BASE_POINT1, valuePerStack * enchatmentCount / 10 }
                }
            });
    }

    void RemoveAllBuffs(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/) const
    {
        GetUnitOwner()->RemoveAurasDueToSpell(SPELL_SHAMAN_ELEMENTAL_WEAPONS_BUFF);
    }

    void Register() override
    {
        OnHeartbeat += AuraHeartbeatFn(spell_sha_elemental_weapons::CheckEnchantments);
        AfterEffectRemove += AuraEffectRemoveFn(spell_sha_elemental_weapons::RemoveAllBuffs, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 462762 - Encasing Cold
class spell_sha_encasing_cold : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_ENCASING_GOLD });
    }

    static void HandleProc(AuraScript const&, ProcEventInfo const& eventInfo)
    {
        eventInfo.GetActor()->CastSpell(eventInfo.GetActionTarget(), SPELL_SHAMAN_ENCASING_GOLD, TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR);
    }

    void Register() override
    {
        OnProc += AuraProcFn(spell_sha_encasing_cold::HandleProc);
    }
};

// 196884 - Feral Lunge
class spell_sha_feral_lunge : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_GHOST_WOLF });
    }

    bool Load() override
    {
        return !GetCaster()->HasAura(SPELL_SHAMAN_GHOST_WOLF);
    }

    void OnPrecast() override
    {
        Unit* caster = GetCaster();
        caster->CastSpell(caster, SPELL_SHAMAN_GHOST_WOLF, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_GCD | TRIGGERED_IGNORE_POWER_COST | TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell()
        });
    }

    void Register() override
    {
    }
};

// 215802 - Feral Lunge Damage
class spell_sha_feral_lunge_damage : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_GHOST_WOLF });
    }

    void HandleHit(SpellEffIndex /*effIndex*/) const
    {
        GetCaster()->RemoveAurasDueToSpell(SPELL_SHAMAN_GHOST_WOLF);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_sha_feral_lunge_damage::HandleHit, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

struct FireNovaTargetCheck
{
    float MaxSearchRange = 40.0f;
    Unit const* Shaman;

    bool operator()(Unit const* candidate) const
    {
        return candidate->IsWithinDist3d(Shaman, MaxSearchRange) && candidate->HasAura(SPELL_SHAMAN_FLAME_SHOCK, Shaman->GetGUID());
    }
};

// 333974 - Fire Nova
class spell_sha_fire_nova : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_FIRE_NOVA_DAMAGE });
    }

    void TriggerDamage(SpellEffIndex /*effIndex*/) const
    {
        Unit* shaman = GetCaster();
        std::vector<Unit*> targets;
        FireNovaTargetCheck check{ .Shaman = shaman };
        Trinity::UnitListSearcher searcher(shaman, targets, check);
        Cell::VisitAllObjects(shaman, searcher, check.MaxSearchRange);

        CastSpellExtraArgs args;
        args.SetTriggerFlags(TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR);
        args.SetTriggeringSpell(GetSpell());

        for (Unit* target : targets)
            shaman->CastSpell(target, SPELL_SHAMAN_FIRE_NOVA_DAMAGE, args);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_sha_fire_nova::TriggerDamage, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 466620 - Flame Shock
class spell_sha_flame_shock_fire_nova_enabler : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_FLAME_SHOCK, SPELL_SHAMAN_FIRE_NOVA_ENABLER });
    }

    void CheckFlameShocks(AuraEffect const* aurEff) const
    {
        Unit* shaman = GetTarget();
        Unit* target = nullptr;
        FireNovaTargetCheck check{ .Shaman = shaman };
        Trinity::UnitSearcher searcher(shaman, target, check);
        Cell::VisitAllObjects(shaman, searcher, check.MaxSearchRange);
        if (target)
            shaman->CastSpell(shaman, SPELL_SHAMAN_FIRE_NOVA_ENABLER, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
                .TriggeringAura = aurEff
            });
        else
            shaman->RemoveAurasDueToSpell(SPELL_SHAMAN_FIRE_NOVA_ENABLER);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_sha_flame_shock_fire_nova_enabler::CheckFlameShocks, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 318038 - Flametongue Weapon
class spell_sha_flametongue_weapon : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_FLAMETONGUE_WEAPON_ENCHANT });
    }

    bool Load() override
    {
        return GetCaster()->GetTypeId() == TYPEID_PLAYER;
    }

    void HandleEffectHitTarget(SpellEffIndex /*effIndex*/) const
    {
        Player* player = GetCaster()->ToPlayer();
        uint8 slot = EQUIPMENT_SLOT_MAINHAND;
        if (player->GetPrimarySpecialization() == ChrSpecialization::ShamanEnhancement)
            slot = EQUIPMENT_SLOT_OFFHAND;

        Item* targetItem = player->GetItemByPos(INVENTORY_SLOT_BAG_0, slot);
        if (!targetItem || !targetItem->GetTemplate()->IsWeapon())
            return;

        player->CastSpell(targetItem, SPELL_SHAMAN_FLAMETONGUE_WEAPON_ENCHANT, CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK });
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_sha_flametongue_weapon::HandleEffectHitTarget, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 319778  - Flametongue - SPELL_SHAMAN_FLAMETONGUE_WEAPON_AURA
// The imbue adds Fire damage to the weapon attacks; for Elemental it raises the damage of the Fire spells instead (382028), which
// lasts as long as the imbue and has no duration of its own: only a permanent aura follows Enhanced Imbues.
class spell_sha_flametongue_weapon_aura : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_FLAMETONGUE_ATTACK, SPELL_SHAMAN_FLAMETONGUE_WEAPON_FIRE_DAMAGE });
    }

    bool IsElemental() const
    {
        Player const* shaman = GetUnitOwner()->ToPlayer();
        return shaman && shaman->GetPrimarySpecialization() == ChrSpecialization::ShamanElemental;
    }

    void HandleApply(AuraEffect const* aurEff, AuraEffectHandleModes /*mode*/) const
    {
        if (IsElemental())
            GetTarget()->CastSpell(GetTarget(), SPELL_SHAMAN_FLAMETONGUE_WEAPON_FIRE_DAMAGE, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_FULL_MASK,
                .TriggeringAura = aurEff,
                .SpellValueOverrides = { { SPELLVALUE_DURATION, -1 } }
            });
    }

    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/) const
    {
        GetTarget()->RemoveAurasDueToSpell(SPELL_SHAMAN_FLAMETONGUE_WEAPON_FIRE_DAMAGE);
    }

    bool CheckProc(ProcEventInfo& /*eventInfo*/) const
    {
        return !IsElemental();
    }

    void HandleEffectProc(AuraEffect const* aurEff, ProcEventInfo const& eventInfo)
    {
        PreventDefaultAction();

        eventInfo.GetActor()->CastSpell(eventInfo.GetActionTarget(), SPELL_SHAMAN_FLAMETONGUE_ATTACK, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringAura = aurEff
        });
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_sha_flametongue_weapon_aura::HandleApply, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
        AfterEffectRemove += AuraEffectRemoveFn(spell_sha_flametongue_weapon_aura::HandleRemove, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
        DoCheckProc += AuraCheckProcFn(spell_sha_flametongue_weapon_aura::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_sha_flametongue_weapon_aura::HandleEffectProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 334196 - Hailstorm
class spell_sha_hailstorm : public AuraScript
{
    void CalcCleaveMod(AuraEffect const* aurEff, SpellModifier*& spellMod) const
    {
        if (!spellMod)
            spellMod = new SpellFlatModifierByClassMask(SpellModOp::ChainTargets, GetId(), GetAura(), { 0x80000000, 0x00000000, 0x00000000, 0x00000000 });

        if (AuraEffect const* hailstormPassive = GetUnitOwner()->GetAuraEffect(SPELL_SHAMAN_HAILSTORM_TALENT, EFFECT_0))
        {
            int32 targetCap = hailstormPassive->GetAmount() / aurEff->GetBaseAmount();
            static_cast<SpellFlatModifierByClassMask*>(spellMod)->value = std::min<int32>(targetCap, GetStackAmount()) + 1;
        }
    }

    void Register() override
    {
        DoEffectCalcSpellMod += AuraEffectCalcSpellModFn(spell_sha_hailstorm::CalcCleaveMod, EFFECT_1, SPELL_AURA_DUMMY);
    }
};

// One `Combat proc set_bonus` event for a bot shaman's class set bonus effect while `Bot.Debug.SpellHits` is on.
static void ShamanSetBonusEvent(Unit* shaman, uint32 setSpellId, uint32 spellId, Unit const* target)
{
    if (!sBotCombatMetrics->IsSpellHitsEnabled() || !shaman || !shaman->IsPlayer() || !shaman->ToPlayer()->GetSession()->IsBotSession())
        return;
    BotEvent("Combat", "proc", "set_bonus").Bot(shaman->ToPlayer()).UInt("set_spell", setSpellId).UInt("spell", spellId)
        .Str("target", target ? target->GetName() : "").Emit();
}

static Creature* GetSurgingTotem(Unit const* shaman);

// The period of a shaman's periodic aura scaled by the shaman's casting speed: the aura's caster is the shaman, or one of
// its totems (Healing Rain of a Surging Totem, Healing Stream and Stormstream Totem), which has no haste of its own. A
// spell with SPELL_ATTR5_SPELL_HASTE_AFFECTS_PERIODIC also gets the caster's casting speed from the core afterwards, so
// a totem's is divided out and a shaman's left to the core.
static void ShamanHastedPeriod(AuraEffect const* aurEff, bool isPeriodic, int32& period)
{
    Unit* caster = aurEff->GetCaster();
    if (!isPeriodic || period <= 0 || !caster)
        return;
    bool const coreHaste = aurEff->GetSpellInfo()->HasAttribute(SPELL_ATTR5_SPELL_HASTE_AFFECTS_PERIODIC);
    Unit* shaman = caster->IsTotem() ? caster->GetOwner() : caster;
    if (!shaman || (coreHaste && shaman == caster))
        return;
    float const speed = *shaman->m_unitData->ModCastingSpeed;
    float const casterSpeed = *caster->m_unitData->ModCastingSpeed;
    if (speed <= 0.0f || casterSpeed <= 0.0f)
        return;
    period = std::max(1, int32(period * (coreHaste ? speed / casterSpeed : speed)));
}

// A Healing Rain pulse's heal and Acid Rain strike are triggered casts: a shaman casting or on the global cooldown still
// pulses, and the pulse neither starts nor interrupts the shaman's own cast. Procs stay allowed.
static constexpr TriggerCastFlags RainPulseTriggerFlags = TriggerCastFlags(TRIGGERED_FULL_MASK & ~TRIGGERED_DISALLOW_PROC_EVENTS);

// 73920 - Healing Rain (Aura)
// A Surging Totem's rain (the totem carries the aura) pulses at the totem once its area trigger has run out, for the
// totem's whole duration; the talents and the set bonus are the owning shaman's.
class spell_sha_healing_rain : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_HEALING_RAIN_HEAL, SPELL_SHAMAN_HEALING_RAIN_AT })
            && ValidateSpellEffect({ { SPELL_SHAMAN_ACID_RAIN_DAMAGE, EFFECT_1 } });
    }

    void HandleEffectPeriodic(AuraEffect const* /*aurEff*/) const
    {
        Unit* rain = GetTarget();
        AreaTrigger* at = rain->GetAreaTrigger(SPELL_SHAMAN_HEALING_RAIN_AT);
        bool const totem = rain->IsTotem();
        if (!at && !totem)
            return;
        // A Surging Totem's rain pulses at the totem, so it follows the totem when Totemic Projection moves it.
        Position const pos = totem ? rain->GetPosition() : at->GetPosition();
        if (totem)
            TC_LOG_DEBUG("spells.shaman", "Healing Rain 73920: Surging Totem of {} pulses at ({:.1f}, {:.1f}), {} ms left",
                rain->GetOwner() ? rain->GetOwner()->GetName() : std::string("?"), pos.GetPositionX(), pos.GetPositionY(), GetDuration());
        Unit* shaman = totem ? rain->GetOwner() : rain;
        if (!shaman)
            return;
        // The shaman casts the heal, a Surging Totem's too: the healing its targets receive from the shaman is raised by the
        // shaman's Earth Shield and Earthliving on them.
        shaman->CastSpell(pos, SPELL_SHAMAN_HEALING_RAIN_HEAL, RainPulseTriggerFlags);
        AcidRain(shaman, pos);
        Deluge(shaman, pos);
        ShieldAlliesInRain(shaman, totem ? static_cast<WorldObject*>(rain) : at);
    }

    // Deluge 200076: Healing Wave and Chain Heal heal more on allies inside the shaman's Healing Rain; each pulse puts the
    // 200075 marker (2 sec, 11 yd at the rain) on them, which spell_sha_deluge reads.
    static void Deluge(Unit* shaman, Position const& pos)
    {
        if (!shaman->HasAura(SPELL_SHAMAN_DELUGE_TALENT))
            return;
        shaman->CastSpell(pos, SPELL_SHAMAN_DELUGE_AURA, CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK });
    }

    // Acid Rain (378443): each Healing Rain pulse deals 378597's damage to up to its effect 1 enemies inside the rain.
    static void AcidRain(Unit* shaman, Position const& pos)
    {
        if (!shaman->HasAura(SPELL_SHAMAN_ACID_RAIN_TALENT))
            return;

        SpellInfo const* damage = sSpellMgr->AssertSpellInfo(SPELL_SHAMAN_ACID_RAIN_DAMAGE, shaman->GetMap()->GetDifficultyID());
        CastSpellExtraArgs args(RainPulseTriggerFlags);
        args.AddSpellMod(SPELLVALUE_MAX_TARGETS, damage->GetEffect(EFFECT_1).CalcValueAsInt(shaman));
        SpellCastResult const result = shaman->CastSpell(pos, SPELL_SHAMAN_ACID_RAIN_DAMAGE, args);
        if (result != SPELL_CAST_OK)
            TC_LOG_DEBUG("spells.shaman", "Acid Rain 378443: {} pulse at ({:.1f}, {:.1f}) cast result {}", shaman->GetName(), pos.GetPositionX(),
                pos.GetPositionY(), uint32(result));
    }

    // The Restoration 12.1 class set 4pc: at each Healing Rain pulse, effect 1's count of allies inside the rain that carry
    // no watery shield from this shaman gain one, a Surging Totem's rain for as long as the totem rains. A pet or a totem gains none.
    static void ShieldAlliesInRain(Unit* shaman, WorldObject* center)
    {
        AuraEffect const* set = shaman->GetAuraEffect(SPELL_SHAMAN_RESTORATION_SET_4PC, EFFECT_1);
        if (!set)
            return;

        SpellEffectInfo const& rainHeal = sSpellMgr->AssertSpellInfo(SPELL_SHAMAN_HEALING_RAIN_HEAL, shaman->GetMap()->GetDifficultyID())->GetEffect(EFFECT_0);
        float const radius = rainHeal.CalcRadius(shaman, SpellTargetIndex::TargetB).Max;
        std::vector<Unit*> inside;
        Trinity::AnyFriendlyUnitInObjectRangeCheck check(center, shaman, radius, true);
        Trinity::UnitListSearcher searcher(center, inside, check);
        Cell::VisitAllObjects(center, searcher, radius);

        std::vector<Unit*> allies;
        for (Unit* unit : inside)
            if (shaman->IsValidAssistTarget(unit) && !unit->HasAura(SPELL_SHAMAN_RESTORATION_SET_WATERY_SHIELD, shaman->GetGUID()))
                allies.push_back(unit);
        Trinity::Containers::RandomResize(allies, std::max<int32>(1, set->GetAmount()));
        for (Unit* ally : allies)
        {
            shaman->CastSpell(ally, SPELL_SHAMAN_RESTORATION_SET_WATERY_SHIELD, CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK });
            ShamanSetBonusEvent(shaman, SPELL_SHAMAN_RESTORATION_SET_4PC, SPELL_SHAMAN_RESTORATION_SET_WATERY_SHIELD, ally);
        }
    }

    // The pulse period follows the shaman's casting speed, the rain cast by a Surging Totem too (the totem has no haste of
    // its own), and is read again at every pulse, so a haste buff gained while the rain lasts (Bloodlust) quickens the
    // pulses that follow.
    void CalcPeriod(AuraEffect const* aurEff, bool& isPeriodic, int32& period) const
    {
        ShamanHastedPeriod(aurEff, isPeriodic, period);
    }

    void UpdatePeriod(AuraEffect* aurEff)
    {
        aurEff->CalculatePeriodic(GetCaster(), false);
    }

    void Register() override
    {
        DoEffectCalcPeriodic += AuraEffectCalcPeriodicFn(spell_sha_healing_rain::CalcPeriod, EFFECT_2, SPELL_AURA_PERIODIC_DUMMY);
        OnEffectUpdatePeriodic += AuraEffectUpdatePeriodicFn(spell_sha_healing_rain::UpdatePeriod, EFFECT_2, SPELL_AURA_PERIODIC_DUMMY);
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_sha_healing_rain::HandleEffectPeriodic, EFFECT_2, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 1300642 - Condensation, the watery shield of the Restoration 12.1 class set 4pc: it is a critical one as often as the
// shaman's heals are, with the shaman's critical healing.
class spell_sha_condensation : public AuraScript
{
    void CalcAmount(AuraEffect const* aurEff, SpellEffectValue& amount, bool& /*canBeRecalculated*/) const
    {
        Unit* shaman = GetCaster();
        if (!shaman || amount <= 0)
            return;

        // the spell has no damage class, for which SpellCritChanceTaken allows no critical strike
        if (roll_chance(shaman->SpellCritChanceDone(nullptr, aurEff, GetSpellInfo()->GetSchoolMask())))
            amount = Unit::SpellCriticalHealingBonus(shaman, GetSpellInfo(), uint32(amount), GetUnitOwner());
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_sha_condensation::CalcAmount, EFFECT_0, SPELL_AURA_SCHOOL_ABSORB);
    }
};

// 382309 - Ancestral Awakening
// "When you heal with your Healing Wave or Riptide you have a $s2% chance to summon an Ancestral spirit to aid you, instantly
// healing an injured friendly party or raid target within 40 yards for $s1% of the amount healed. Critical strikes increase
// this chance to $s3%." EFFECT_0 (a proc trigger aura with no trigger spell) holds the percent per rank; the spell_proc row
// limits the proc to Healing Wave 77472 and Riptide 61295's heal. The summoned spirit heals SpiritDelay after the proc (the
// retail heal lands 0.81 s after its Healing Wave or Riptide, Warcraft Logs Rq8vjW6TXLaMwYPA#1), so 382311 picks the most
// injured ally (spell_sha_ancestral_awakening_heal) as it lands, not in the same instant the proccing heal topped its target.
class spell_sha_ancestral_awakening : public AuraScript
{
    static constexpr uint32 AncestralAwakeningHeal = 382311;
    static constexpr Milliseconds SpiritDelay = 800ms;

    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ AncestralAwakeningHeal }) && ValidateSpellEffect({ { spellInfo->Id, EFFECT_2 } });
    }

    bool CheckProc(ProcEventInfo& eventInfo)
    {
        HealInfo const* heal = eventInfo.GetHealInfo();
        return heal && heal->GetHeal() > 0;
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo& eventInfo)
    {
        PreventDefaultAction();
        Unit* shaman = GetTarget();
        bool const crit = (eventInfo.GetHitMask() & PROC_HIT_CRITICAL) != 0;
        AuraEffect const* chance = GetEffect(crit ? EFFECT_2 : EFFECT_1);
        if (!chance || !roll_chance(chance->GetAmount()))
            return;
        int32 const amount = int32(CalculatePct(eventInfo.GetHealInfo()->GetHeal(), aurEff->GetAmount()));
        if (amount <= 0)
            return;
        TC_LOG_DEBUG("spells.shaman", "Ancestral Awakening 382309: {} {} heal {}{} -> {}% = {}", shaman->GetName(),
            eventInfo.GetSpellInfo() ? eventInfo.GetSpellInfo()->Id : 0, eventInfo.GetHealInfo()->GetHeal(), crit ? " (crit)" : "",
            aurEff->GetAmount(), amount);
        shaman->m_Events.AddEventAtOffset([shaman, amount]()
        {
            if (shaman->IsAlive())
                shaman->CastSpell(shaman, AncestralAwakeningHeal, CastSpellExtraArgs(TRIGGERED_FULL_MASK).AddSpellMod(SPELLVALUE_BASE_POINT0, amount));
        }, SpiritDelay);
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_sha_ancestral_awakening::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_sha_ancestral_awakening::HandleProc, EFFECT_0, SPELL_AURA_PROC_TRIGGER_SPELL);
    }
};

// 382311 - Ancestral Awakening (heal): one injured ally within 40 yd, the one with the lowest health percent.
class spell_sha_ancestral_awakening_heal : public SpellScript
{
    void SelectTarget(std::list<WorldObject*>& targets) const
    {
        WorldObject* pick = nullptr;
        float lowest = 100.0f;
        for (WorldObject* object : targets)
        {
            Unit* unit = object->ToUnit();
            if (!unit || !unit->IsAlive() || unit->IsFullHealth())
                continue;
            if (unit->GetHealthPct() < lowest)
            {
                lowest = unit->GetHealthPct();
                pick = object;
            }
        }
        targets.clear();
        if (pick)
        {
            targets.push_back(pick);
            TC_LOG_DEBUG("spells.shaman", "Ancestral Awakening 382311: {} heals {} at {:.1f}%", GetCaster()->GetName(), pick->GetName(), lowest);
        }
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_sha_ancestral_awakening_heal::SelectTarget, EFFECT_0, TARGET_UNIT_CASTER_AREA_RAID);
    }
};

// 1298679 - Healing Rain
class spell_sha_healing_rain_areatrigger : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_HEALING_RAIN_ACTIVE_AURA });
    }

    void HandleHit(SpellEffIndex /*effIndex*/) const
    {
        Unit* caster = GetCaster();
        caster->CastSpell(caster, SPELL_SHAMAN_HEALING_RAIN_ACTIVE_AURA, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell(),
            .SpellValueOverrides = { { SPELLVALUE_DURATION, GetSpellInfo()->CalcDuration(GetCaster()) } }
        });
        caster->CastSpell(*GetHitDest(), SPELL_SHAMAN_HEALING_RAIN_HEAL, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell()
        });
    }

    void Register() override
    {
        OnEffectLaunch += SpellEffectFn(spell_sha_healing_rain_areatrigger::HandleHit, EFFECT_0, SPELL_EFFECT_CREATE_AREATRIGGER);
    }
};

// 444995 - Surging Totem (replaces Healing Rain): the totem keeps a Healing Rain at its own position for its whole
// duration. The totem casts the rain, so it is its own Healing Rain, apart from the shaman's one (the Restoration class set
// 2pc places that one at a healed ally while the totem's rain goes on).
class spell_sha_surging_totem : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_HEALING_RAIN });
    }

    // the Enhancement totem creates Tremors instead (spell_sha_surging_totem_tremor)
    bool Load() override
    {
        return !IsEnhancementShaman(GetCaster());
    }

    void HandleCast() const
    {
        Unit* shaman = GetCaster();
        Tidewaters(shaman);
        // Amplification Core 445029: damage and healing raised by 456369 while the totem stands (the buff's own duration is
        // permanent, so it gets the totem's).
        if (shaman->HasAura(SPELL_SHAMAN_AMPLIFICATION_CORE_TALENT))
            shaman->CastSpell(shaman, SPELL_SHAMAN_AMPLIFICATION_CORE_AURA, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_FULL_MASK,
                .TriggeringSpell = GetSpell(),
                .SpellValueOverrides = { { SPELLVALUE_DURATION, GetSpellInfo()->CalcDuration(shaman) } }
            });
        if (Creature* totem = GetSurgingTotem(shaman))
        {
            totem->CastSpell(totem->GetPosition(), SPELL_SHAMAN_HEALING_RAIN, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_FULL_MASK,
                .TriggeringSpell = GetSpell(),
                .SpellValueOverrides = { { SPELLVALUE_DURATION, GetSpellInfo()->CalcDuration(shaman) } }
            });
            return;
        }

        if (WorldLocation const* dest = GetExplTargetDest())
            shaman->CastSpell(*dest, SPELL_SHAMAN_HEALING_RAIN, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_FULL_MASK,
                .TriggeringSpell = GetSpell()
            });
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_sha_surging_totem::HandleCast);
    }
};

// 108287 - Totemic Projection
// Relocates the shaman's active totems to the target location.
class spell_sha_totemic_projection : public SpellScript
{
    void HandleDummy(SpellEffIndex /*effIndex*/) const
    {
        Unit* shaman = GetCaster();
        WorldLocation const* dest = GetHitDest();
        if (!dest)
            return;
        for (uint8 slot = SUMMON_SLOT_TOTEM; slot < MAX_TOTEM_SLOT; ++slot)
            if (!shaman->m_SummonSlot[slot].IsEmpty())
                if (Creature* totem = ObjectAccessor::GetCreature(*shaman, shaman->m_SummonSlot[slot]))
                    if (totem->IsTotem() && totem->IsAlive())
                    {
                        TC_LOG_DEBUG("spells.shaman", "Totemic Projection 108287: {} moves totem {} {:.1f} yd to ({:.1f}, {:.1f})", shaman->GetName(),
                            totem->GetEntry(), totem->GetExactDist2d(dest->GetPositionX(), dest->GetPositionY()), dest->GetPositionX(), dest->GetPositionY());
                        totem->NearTeleportTo(Position(dest->GetPositionX(), dest->GetPositionY(), dest->GetPositionZ(), totem->GetOrientation()));
                    }
    }

    void Register() override
    {
        OnEffectHit += SpellEffectFn(spell_sha_totemic_projection::HandleDummy, EFFECT_1, SPELL_EFFECT_DUMMY);
    }
};

// 73921 - Healing Rain
class spell_sha_healing_rain_target_limit : public SpellScript
{
    static void SelectTargets(SpellScript const&, std::list<WorldObject*>& targets)
    {
        Trinity::SelectRandomInjuredTargets(targets, 6, true);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_sha_healing_rain_target_limit::SelectTargets, EFFECT_0, TARGET_UNIT_DEST_AREA_ALLY);
    }
};

// 52042 - Healing Stream Totem
// 1267745 - Stormstream Totem (the totem's heal)
// One injured ally, Stormstream Totem 1267016 effect 2's more at full effectiveness (Stormstream only), and with
// Splitstream 445035 one more at its effect 2 percent. Primal Catalyst 1260874 puts Earthliving on a healed ally at its
// effect 1 chance.
template <bool Stormstream>
class spell_sha_stream_totem_heal : public SpellScript
{
    void SelectTargets(std::list<WorldObject*>& targets)
    {
        Unit* shaman = GetCaster()->GetOwner();
        size_t fullTargets = 1;
        if (Stormstream && shaman)
            if (AuraEffect const* stormstream = shaman->GetAuraEffect(SPELL_SHAMAN_STORMSTREAM_TOTEM_TALENT, EFFECT_2))
                fullTargets += stormstream->GetAmountAsInt();
        _splitstreamPct = SplitstreamPct(shaman);
        size_t const total = fullTargets + (_splitstreamPct > 0 ? 1 : 0);

        Trinity::SelectRandomInjuredTargets(targets, total, true);
        size_t index = 0;
        for (WorldObject const* target : targets)
            if (index++ >= fullTargets)
                _reduced.insert(target->GetGUID());
    }

    void CalcSplitstream(SpellEffectInfo const& /*effectInfo*/, Unit* victim, int32& /*healing*/, int32& /*flatMod*/, float& pctMod) const
    {
        if (_reduced.contains(victim->GetGUID()))
            pctMod *= float(_splitstreamPct) / 100.0f;
        ApplyEarthShieldToTotemHeal(GetSpell(), victim, pctMod);
        LivingStream(pctMod);
    }

    // Living Stream 382482: the totem heals for effect 0's percent more, decaying to nothing over the totem's duration
    // (Stormstream Totem is the upgraded Healing Stream Totem).
    void LivingStream(float& pctMod) const
    {
        Unit* totem = GetCaster();
        Unit* shaman = totem->GetOwner();
        AuraEffect const* living = shaman ? shaman->GetAuraEffect(SPELL_SHAMAN_LIVING_STREAM, EFFECT_0) : nullptr;
        Totem const* streamTotem = totem->ToTotem();
        if (!living || !streamTotem)
            return;
        SpellInfo const* summonSpell = sSpellMgr->GetSpellInfo(totem->m_unitData->CreatedBySpell, totem->GetMap()->GetDifficultyID());
        int32 const duration = summonSpell ? summonSpell->GetMaxDuration() : 0;
        if (duration <= 0)
            return;
        // the totem's own countdown (a totem does not run the temporary summon timer)
        float const remaining = std::clamp(float(streamTotem->GetTotemDuration().count()) / float(duration), 0.0f, 1.0f);
        AddPct(pctMod, float(living->GetAmount()) * remaining);
        ShamanTalentEvent(shaman, SPELL_SHAMAN_LIVING_STREAM, GetSpellInfo()->Id, nullptr, int64(float(living->GetAmount()) * remaining));
    }

    void HandlePrimalCatalyst(SpellEffIndex /*effIndex*/) const
    {
        Unit* shaman = GetCaster()->GetOwner();
        AuraEffect const* catalyst = shaman ? shaman->GetAuraEffect(SPELL_SHAMAN_PRIMAL_CATALYST, EFFECT_1) : nullptr;
        if (catalyst && roll_chance(catalyst->GetAmount()))
            ApplyEarthliving(shaman, GetHitUnit());

        // Elemental Resistance 462368: "Healing from Healing Stream Totem reduces Fire, Frost, and Nature damage taken by
        // $462568s1% for $462568d." The talent's proc aura names no spell; the totem's heal applies the buff.
        if (shaman && GetHitUnit() && shaman->HasAura(SPELL_SHAMAN_ELEMENTAL_RESISTANCE_TALENT))
            shaman->CastSpell(GetHitUnit(), SPELL_SHAMAN_ELEMENTAL_RESISTANCE_BUFF, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_FULL_MASK,
                .TriggeringSpell = GetSpell()
            });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_sha_stream_totem_heal::SelectTargets, EFFECT_0, TARGET_UNIT_DEST_AREA_ALLY);
        CalcHealing += SpellCalcHealingFn(spell_sha_stream_totem_heal::CalcSplitstream);
        OnEffectHitTarget += SpellEffectFn(spell_sha_stream_totem_heal::HandlePrimalCatalyst, EFFECT_0, SPELL_EFFECT_HEAL);
    }

    int32 _splitstreamPct = 0;
    GuidUnorderedSet _reduced;
};

using spell_sha_healing_stream_totem_heal = spell_sha_stream_totem_heal<false>;
using spell_sha_stormstream_totem_heal = spell_sha_stream_totem_heal<true>;

// 108280 - Healing Tide Totem
// Every period of effect 1 (hasted, the first at once) the totem heals the group with 114942. The part of a period left when
// the aura runs out heals at that share.
class spell_sha_healing_tide_totem : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_HEALING_TIDE_HEAL });
    }

    void Pulse(float effectivenessPct) const
    {
        for (Creature* totem : ShamanTotems(GetTarget()))
            if (totem->GetEntry() == NPC_SHAMAN_HEALING_TIDE_TOTEM)
                totem->CastSpell(totem, SPELL_SHAMAN_HEALING_TIDE_HEAL, CastSpellExtraArgsInit{
                    .TriggerFlags = TRIGGERED_FULL_MASK,
                    .CustomArg = ShamanCastEffectiveness{ .Pct = effectivenessPct }
                });
    }

    void HandlePeriodic(AuraEffect const* /*aurEff*/) const
    {
        Pulse(100.0f);
    }

    void HandleExpire(AuraEffect const* aurEff, AuraEffectHandleModes /*mode*/) const
    {
        if (GetTargetApplication()->GetRemoveMode() != AURA_REMOVE_BY_EXPIRE || aurEff->GetPeriod() <= 0)
            return;

        float const share = std::min(100.0f, 100.0f * float(aurEff->GetPeriodicTimer()) / float(aurEff->GetPeriod()));
        if (share >= 1.0f)
            Pulse(share);
    }

    void UpdatePeriod(AuraEffect* aurEff)
    {
        aurEff->CalculatePeriodic(GetCaster(), false);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_sha_healing_tide_totem::HandlePeriodic, EFFECT_1, SPELL_AURA_PERIODIC_DUMMY);
        OnEffectUpdatePeriodic += AuraEffectUpdatePeriodicFn(spell_sha_healing_tide_totem::UpdatePeriod, EFFECT_1, SPELL_AURA_PERIODIC_DUMMY);
        AfterEffectRemove += AuraEffectRemoveFn(spell_sha_healing_tide_totem::HandleExpire, EFFECT_1, SPELL_AURA_PERIODIC_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 114942 - Healing Tide (Heal)
// 458357 - Chain Heal (Totemic Rebound, cast by a totem)
class spell_sha_totem_group_heal : public SpellScript
{
    void ScaleHeal(SpellEffectInfo const& /*spellEffectInfo*/, Unit* victim, int32& /*healing*/, int32& /*flatMod*/, float& pctMod) const
    {
        ApplyCastEffectiveness(GetSpell(), pctMod);
        ApplyEarthShieldToTotemHeal(GetSpell(), victim, pctMod);
    }

    void Register() override
    {
        CalcHealing += SpellCalcHealingFn(spell_sha_totem_group_heal::ScaleHeal);
    }
};

// 403922 - Poison Cleansing (the Poison Cleansing Totem's pulse)
// "Removes all Poison effects from a nearby party or raid member": one poisoned group member in range gets the dispel 383015.
class spell_sha_poison_cleansing_totem : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_POISON_CLEANSING_DISPEL });
    }

    void SelectPoisoned(std::list<WorldObject*>& targets) const
    {
        Unit* totem = GetCaster();
        Unit const* shaman = totem->GetOwner();
        targets.remove_if([&](WorldObject const* object)
        {
            Unit const* ally = object->ToUnit();
            if (!ally || !shaman || !ally->IsInRaidWith(shaman))
                return true;
            DispelChargesList poisons;
            ally->GetDispellableAuraList(totem, 1 << DISPEL_POISON, poisons);
            return poisons.empty();
        });
        Trinity::Containers::RandomResize(targets, 1);
    }

    void HandleDummy(SpellEffIndex /*effIndex*/) const
    {
        GetCaster()->CastSpell(GetHitUnit(), SPELL_SHAMAN_POISON_CLEANSING_DISPEL, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringSpell = GetSpell()
        });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_sha_poison_cleansing_totem::SelectPoisoned, EFFECT_0, TARGET_UNIT_DEST_AREA_ALLY);
        OnEffectHitTarget += SpellEffectFn(spell_sha_poison_cleansing_totem::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 5672 - Healing Stream, 1267765 - Stormstream Totem (the totem's periodic aura): the totem heals every period at the
// owning shaman's casting speed, read again at every heal, as the totem itself has no haste.
class spell_sha_stream_totem_periodic : public AuraScript
{
    void CalcPeriod(AuraEffect const* aurEff, bool& isPeriodic, int32& period) const
    {
        ShamanHastedPeriod(aurEff, isPeriodic, period);
    }

    void UpdatePeriod(AuraEffect* aurEff)
    {
        aurEff->CalculatePeriodic(GetCaster(), false);
    }

    void Register() override
    {
        DoEffectCalcPeriodic += AuraEffectCalcPeriodicFn(spell_sha_stream_totem_periodic::CalcPeriod, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL);
        OnEffectUpdatePeriodic += AuraEffectUpdatePeriodicFn(spell_sha_stream_totem_periodic::UpdatePeriod, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL);
    }
};

// 201900 - Hot Hand
class spell_sha_hot_hand : public AuraScript
{
    static bool CheckProc(AuraScript const&, AuraEffect const* /*aurEff*/, ProcEventInfo const& eventInfo)
    {
        return eventInfo.GetActor()->HasAura(SPELL_SHAMAN_FLAMETONGUE_WEAPON_AURA);
    }

    void Register() override
    {
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_sha_hot_hand::CheckProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 342240 - Ice Strike
class spell_sha_ice_strike : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return spell_sha_maelstrom_weapon_base::Validate();
    }

    void EnergizeMaelstrom(SpellEffIndex /*effIndex*/) const
    {
        spell_sha_maelstrom_weapon_base::GenerateMaelstromWeapon(GetCaster(), GetEffectValueAsInt());
    }

    void Register() override
    {
        OnEffectHit += SpellEffectFn(spell_sha_ice_strike::EnergizeMaelstrom, EFFECT_2, SPELL_EFFECT_DUMMY);
    }
};

// 466467 - Ice Strike
class spell_sha_ice_strike_proc : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_ICE_STRIKE_OVERRIDE_AURA });
    }

    void Register() override { }

public:
    void AttemptProc()
    {
        if (!roll_chance(++_attemptCount * 7))
            return;

        _attemptCount = 0;
        Unit* shaman = GetUnitOwner();
        shaman->CastSpell(shaman, SPELL_SHAMAN_ICE_STRIKE_OVERRIDE_AURA, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_DONT_REPORT_CAST_ERROR
        });
    }

private:
    int32 _attemptCount = 0;
};

// 210714 - Icefury
class spell_sha_icefury : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_FROST_SHOCK_ENERGIZE });
    }

    void HandleEffectProc(AuraEffect const* /*aurEff*/, ProcEventInfo const& /*eventInfo*/) const
    {
        if (Unit* caster = GetCaster())
            caster->CastSpell(caster, SPELL_SHAMAN_FROST_SHOCK_ENERGIZE, CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS });
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_sha_icefury::HandleEffectProc, EFFECT_1, SPELL_AURA_ADD_PCT_MODIFIER);
    }
};

// 23551 - Lightning Shield T2 Bonus
class spell_sha_item_lightning_shield : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_ITEM_LIGHTNING_SHIELD });
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo const& eventInfo)
    {
        PreventDefaultAction();
        GetTarget()->CastSpell(eventInfo.GetActionTarget(), SPELL_SHAMAN_ITEM_LIGHTNING_SHIELD, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringAura = aurEff
        });
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_sha_item_lightning_shield::HandleProc, EFFECT_0, SPELL_AURA_PROC_TRIGGER_SPELL);
    }
};

// 23552 - Lightning Shield T2 Bonus
class spell_sha_item_lightning_shield_trigger : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_ITEM_LIGHTNING_SHIELD_DAMAGE });
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo const& eventInfo)
    {
        PreventDefaultAction();
        eventInfo.GetActionTarget()->CastSpell(eventInfo.GetActor(), SPELL_SHAMAN_ITEM_LIGHTNING_SHIELD_DAMAGE, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringAura = aurEff
        });
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_sha_item_lightning_shield_trigger::HandleProc, EFFECT_0, SPELL_AURA_PROC_TRIGGER_SPELL);
    }
};

// 23572 - Mana Surge
class spell_sha_item_mana_surge : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_ITEM_MANA_SURGE });
    }

    static bool CheckProc(AuraScript const&, ProcEventInfo const& eventInfo)
    {
        return eventInfo.GetProcSpell() != nullptr;
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo const& eventInfo)
    {
        PreventDefaultAction();

        if (Optional<int32> manaCost = eventInfo.GetProcSpell()->GetPowerTypeCostAmount(POWER_MANA))
        {
            SpellEffectValue mana = CalculatePct(*manaCost, 35);
            if (mana > 0)
            {
                GetTarget()->CastSpell(GetTarget(), SPELL_SHAMAN_ITEM_MANA_SURGE, CastSpellExtraArgsInit{
                    .TriggerFlags = TRIGGERED_FULL_MASK,
                    .TriggeringAura = aurEff,
                    .SpellValueOverrides = { { SPELLVALUE_BASE_POINT0, mana } }
                });
            }
        }
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_sha_item_mana_surge::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_sha_item_mana_surge::HandleProc, EFFECT_0, SPELL_AURA_PROC_TRIGGER_SPELL);
    }
};

// 40463 - Shaman Tier 6 Trinket
class spell_sha_item_t6_trinket : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo(
        {
            SPELL_SHAMAN_ENERGY_SURGE,
            SPELL_SHAMAN_POWER_SURGE
        });
    }

    void HandleProc(AuraEffect const* /*aurEff*/, ProcEventInfo const& eventInfo)
    {
        PreventDefaultAction();
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        if (!spellInfo)
            return;

        uint32 spellId;
        int32 chance;

        // Lesser Healing Wave
        if (spellInfo->SpellFamilyFlags[0] & 0x00000080)
        {
            spellId = SPELL_SHAMAN_ENERGY_SURGE;
            chance = 10;
        }
        // Lightning Bolt
        else if (spellInfo->SpellFamilyFlags[0] & 0x00000001)
        {
            spellId = SPELL_SHAMAN_ENERGY_SURGE;
            chance = 15;
        }
        // Stormstrike
        else if (spellInfo->SpellFamilyFlags[1] & 0x00000010)
        {
            spellId = SPELL_SHAMAN_POWER_SURGE;
            chance = 50;
        }
        else
            return;

        if (roll_chance(chance))
            eventInfo.GetActor()->CastSpell(nullptr, spellId, CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK });
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_sha_item_t6_trinket::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 70811 - Item - Shaman T10 Elemental 2P Bonus
class spell_sha_item_t10_elemental_2p_bonus : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_ELEMENTAL_MASTERY });
    }

    void HandleEffectProc(AuraEffect const* aurEff, ProcEventInfo const& /*eventInfo*/)
    {
        PreventDefaultAction();
        if (Player* target = GetTarget()->ToPlayer())
            target->GetSpellHistory()->ModifyCooldown(SPELL_SHAMAN_ELEMENTAL_MASTERY, Milliseconds(-aurEff->GetAmountAsInt()));
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_sha_item_t10_elemental_2p_bonus::HandleEffectProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 189063 - Lightning Vortex (proc 185881 Item - Shaman T18 Elemental 4P Bonus)
class spell_sha_item_t18_elemental_4p_bonus : public AuraScript
{
    void DiminishHaste(AuraEffect const* aurEff)
    {
        PreventDefaultAction();
        if (AuraEffect* hasteBuff = GetEffect(EFFECT_0))
            hasteBuff->ChangeAmount(hasteBuff->GetAmount() - aurEff->GetAmount());
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_sha_item_t18_elemental_4p_bonus::DiminishHaste, EFFECT_1, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 51505 - Lava burst
class spell_sha_lava_burst : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_PATH_OF_FLAMES_TALENT, SPELL_SHAMAN_PATH_OF_FLAMES_SPREAD, SPELL_SHAMAN_LAVA_SURGE,
            SPELL_SHAMAN_LAVA_BURST_DAMAGE, SPELL_SHAMAN_FLAME_SHOCK });
    }

    void HandleScript(SpellEffIndex /*effIndex*/) const
    {
        if (Unit* caster = GetCaster())
            if (caster->HasAura(SPELL_SHAMAN_PATH_OF_FLAMES_TALENT))
                caster->CastSpell(GetHitUnit(), SPELL_SHAMAN_PATH_OF_FLAMES_SPREAD, CastSpellExtraArgsInit{
                    .TriggerFlags = TRIGGERED_FULL_MASK,
                    .TriggeringSpell = GetSpell()
                });
    }

    void EnsureLavaSurgeCanBeImmediatelyConsumed() const
    {
        Unit* caster = GetCaster();

        if (Aura* lavaSurge = caster->GetAura(SPELL_SHAMAN_LAVA_SURGE))
        {
            if (!GetSpell()->m_appliedMods.contains(lavaSurge))
            {
                uint32 chargeCategoryId = GetSpellInfo()->ChargeCategoryId;

                // Ensure we have at least 1 usable charge after cast to allow next cast immediately
                if (!caster->GetSpellHistory()->HasCharge(chargeCategoryId))
                    caster->GetSpellHistory()->RestoreCharge(chargeCategoryId);
            }
        }
    }

    // Purging Flames (1259491): the Lava Burst cast it empowers also fires at up to the talent's effect 2 count of other
    // enemies carrying the shaman's Flame Shock, nearest first, at the buff's effect 0 percent effectiveness. Read at the
    // cast, before the cast spends the buff.
    void FirePurgingFlames() const
    {
        Unit* caster = GetCaster();
        AuraEffect const* purgingFlames = caster->GetAuraEffect(SPELL_SHAMAN_PURGING_FLAMES, EFFECT_0);
        if (!purgingFlames || !caster->HasAura(SPELL_SHAMAN_PURGING_FLAMES_TALENT))
            return;

        SpellInfo const* talent = sSpellMgr->GetSpellInfo(SPELL_SHAMAN_PURGING_FLAMES_TALENT, DIFFICULTY_NONE);
        if (!talent || talent->GetEffects().size() <= size_t(EFFECT_2))
            return;

        int32 const maxTargets = talent->GetEffect(EFFECT_2).CalcValue(caster);
        if (maxTargets <= 0)
            return;

        float const range = GetSpellInfo()->GetMaxRange(false, caster);
        std::vector<WorldObject*> targets;
        Trinity::WorldObjectSpellAreaTargetCheck check({ .Max = range }, caster, caster, caster, GetSpellInfo(),
            TARGET_CHECK_ENEMY, nullptr, TARGET_OBJECT_TYPE_UNIT, Trinity::WorldObjectSpellAreaTargetSearchReason::Area);
        Trinity::WorldObjectListSearcher searcher(caster, targets, check, GRID_MAP_TYPE_MASK_CREATURE | GRID_MAP_TYPE_MASK_PLAYER);
        Cell::VisitAllObjects(caster, searcher, range + EXTRA_CELL_SEARCH_RADIUS);

        Unit const* primary = GetExplTargetUnit();
        std::erase_if(targets, [&](WorldObject const* target)
        {
            Unit const* unit = target->ToUnit();
            return !unit || unit == primary || !unit->HasAura(SPELL_SHAMAN_FLAME_SHOCK, caster->GetGUID())
                || !caster->IsWithinLOSInMap(unit);
        });
        std::ranges::sort(targets, {}, [caster](WorldObject const* target) { return caster->GetExactDist2dSq(target); });
        if (int32(targets.size()) > maxTargets)
            targets.resize(maxTargets);

        // "Reduced Maelstrom generation": the client data names no amount
        static constexpr int32 PURGING_FLAMES_MAELSTROM = 2;
        float const pct = float(purgingFlames->GetAmount());
        for (WorldObject* target : targets)
        {
            caster->CastSpell(target->ToUnit(), SPELL_SHAMAN_LAVA_BURST_DAMAGE, CastSpellExtraArgs()
                .SetTriggerFlags(TRIGGERED_FULL_MASK)
                .SetTriggeringSpell(GetSpell())
                .SetCustomArg(ShamanCastEffectiveness{ .Pct = pct }));
            ShamanElementalOverload::EnergizeLavaBurst(caster, PURGING_FLAMES_MAELSTROM);
            ShamanElementalOverload::LavaBurst(caster, target->ToUnit(), ShamanCastEffectiveness{ .Pct = pct });
        }
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_sha_lava_burst::HandleScript, EFFECT_0, SPELL_EFFECT_TRIGGER_MISSILE);
        OnCast += SpellCastFn(spell_sha_lava_burst::FirePurgingFlames);
        AfterCast += SpellCastFn(spell_sha_lava_burst::EnsureLavaSurgeCanBeImmediatelyConsumed);
    }
};

// 285452 - Lava Burst damage
// 285466 - Lava Burst Overload damage
class spell_sha_lava_crit_chance : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_FLAME_SHOCK });
    }

    void CalcCritChance(Unit const* victim, float& chance) const
    {
        Unit* caster = GetCaster();

        if (!caster || !victim)
            return;

        if (victim->HasAura(SPELL_SHAMAN_FLAME_SHOCK, caster->GetGUID()))
            if (victim->GetTotalAuraModifier(SPELL_AURA_MOD_ATTACKER_SPELL_AND_WEAPON_CRIT_CHANCE) > -100.0f)
                chance = 100.f;
    }

    // "Its damage is increased by your critical strike chance" (51505's description, for every specialization, with or without
    // Flame Shock on the target).
    void AddCritChanceDamage(SpellEffectInfo const& /*spellEffectInfo*/, Unit const* /*victim*/, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
    {
        Player* shaman = GetCaster()->ToPlayer();
        if (!shaman)
            return;

        float const critChance = std::min(shaman->SpellCritChanceDone(GetSpell(), nullptr, GetSpellInfo()->GetSchoolMask()), 100.0f);
        pctMod *= 1.0f + critChance / 100.0f;
    }

    void Register() override
    {
        OnCalcCritChance += SpellOnCalcCritChanceFn(spell_sha_lava_crit_chance::CalcCritChance);
        CalcDamage += SpellCalcDamageFn(spell_sha_lava_crit_chance::AddCritChanceDamage);
    }
};

// 60103 - Lava Lash
class spell_sha_lava_lash : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_1 } })
            && ValidateSpellInfo({ SPELL_SHAMAN_FLAMETONGUE_WEAPON_AURA });
    }

    bool Load() override
    {
        return GetCaster()->IsPlayer();
    }

    void AddBonusFlametongueDamage(SpellEffectInfo const& /*effectInfo*/, Unit const* victim, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
    {
        Player* caster = GetCaster()->ToPlayer();
        ObjectGuid offhandItemGuid = Object::GetGUID(caster->GetWeaponForAttack(GetSpellInfo()->GetAttackType()));
        if (GetCaster()->HasAura(SPELL_SHAMAN_FLAMETONGUE_WEAPON_AURA, ObjectGuid::Empty, offhandItemGuid))
            AddPct(pctMod, GetSpell()->CalculateDamage(GetEffectInfo(EFFECT_1), victim));
    }

    void Register() override
    {
        CalcDamage += SpellCalcDamageFn(spell_sha_lava_lash::AddBonusFlametongueDamage);
    }
};

// 77756 - Lava Surge
class spell_sha_lava_surge : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_LAVA_SURGE, SPELL_SHAMAN_IGNEOUS_POTENTIAL });
    }

    bool CheckProcChance(AuraEffect const* aurEff, ProcEventInfo const& /*eventInfo*/)
    {
        Unit* caster = GetTarget();
        float flameShocks = 0.0f;
        auto work = [&, shaman = caster->GetGUID()](Unit const* target)
        {
            if (target->HasAuraEffect(SPELL_SHAMAN_FLAME_SHOCK, EFFECT_1, shaman))
                flameShocks += 1.0f;
        };
        Trinity::UnitWorker worker(caster, work);
        Cell::VisitAllObjects(caster, worker, 100.0f);

        // Proc uptime is not supposed to scale with the number of applied flame shocks
        _normalizedTicks += 1.0 / flameShocks;

        // first 6 ticks after last proc fail to prevent overwriting
        if (_normalizedTicks < 6.0)
            return false;

        SpellEffectValue procChance = aurEff->GetAmount();
        if (AuraEffect const* igneousPotential = GetTarget()->GetAuraEffect(SPELL_SHAMAN_IGNEOUS_POTENTIAL, EFFECT_0))
            procChance += igneousPotential->GetAmount();
        if (AuraEffect const* mysticKnowledge = GetTarget()->GetAuraEffect(SPELL_SHAMAN_MYSTIC_KNOWLEDGE, EFFECT_0))
            AddPct(procChance, mysticKnowledge->GetAmount());

        SpellEffectValue missChance = std::max(100 - procChance, 0.0) / 100.0;

        procChance = (1.0 - std::pow(missChance, _normalizedTicks)) * 100.0;

        return roll_chance(procChance);
    }

    void HandleEffectProc(AuraEffect const* /*aurEff*/, ProcEventInfo const& /*eventInfo*/)
    {
        _normalizedTicks = 0.0f;

        PreventDefaultAction();
        GetTarget()->CastSpell(GetTarget(), SPELL_SHAMAN_LAVA_SURGE, CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK });
    }

    void Register() override
    {
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_sha_lava_surge::CheckProcChance, EFFECT_0, SPELL_AURA_DUMMY);
        OnEffectProc += AuraEffectProcFn(spell_sha_lava_surge::HandleEffectProc, EFFECT_0, SPELL_AURA_DUMMY);
    }

    SpellEffectValue _normalizedTicks = 0.0;
};

// 77762 - Lava Surge
class spell_sha_lava_surge_proc : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_LAVA_BURST });
    }

    bool Load() override
    {
        return GetCaster()->GetTypeId() == TYPEID_PLAYER;
    }

    void ResetCooldown() const
    {
        GetCaster()->GetSpellHistory()->RestoreCharge(sSpellMgr->AssertSpellInfo(SPELL_SHAMAN_LAVA_BURST, GetCastDifficulty())->ChargeCategoryId);
    }

    void Register() override
    {
        AfterHit += SpellHitFn(spell_sha_lava_surge_proc::ResetCooldown);
    }
};

// 378776 - Inundate
// "Your successful Purge, Cleanse Spirit, Healing Stream Totem, Hex, and Wind Shear casts generate $378777s1 Maelstrom during
// combat." The DB2 proc data (every harmful or helpful spell, no spell class mask) is narrowed to those casts here.
class spell_sha_inundate : public AuraScript
{
    static bool IsInundateCast(SpellInfo const* spellInfo)
    {
        switch (spellInfo->Id)
        {
            case 370:       // Purge
            case 378773:    // Greater Purge
            case 51886:     // Cleanse Spirit
            case 5394:      // Healing Stream Totem
            case 57994:     // Wind Shear
                return true;
            default:
                return spellInfo->SpellFamilyName == SPELLFAMILY_SHAMAN && spellInfo->Mechanic == MECHANIC_POLYMORPH; // Hex and its variants
        }
    }

    bool CheckProc(ProcEventInfo& eventInfo) const
    {
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        return spellInfo && IsInundateCast(spellInfo) && GetTarget()->IsInCombat();
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_sha_inundate::CheckProc);
    }
};

// 188196 - Lightning Bolt
class spell_sha_lightning_bolt : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_LIGHTNING_BOLT_ENERGIZE })
            && ValidateSpellEffect({ { SPELL_SHAMAN_MAELSTROM_CONTROLLER, EFFECT_0 } });
    }

    void HandleScript(SpellEffIndex /*effIndex*/) const
    {
        if (AuraEffect const* energizeAmount = GetCaster()->GetAuraEffect(SPELL_SHAMAN_MAELSTROM_CONTROLLER, EFFECT_0))
            GetCaster()->CastSpell(GetCaster(), SPELL_SHAMAN_LIGHTNING_BOLT_ENERGIZE, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
                .TriggeringAura = energizeAmount,
                .SpellValueOverrides = { { SPELLVALUE_BASE_POINT0, energizeAmount->GetAmount() } }
            });
    }

    void Register() override
    {
        OnEffectLaunch += SpellEffectFn(spell_sha_lightning_bolt::HandleScript, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 45284 - Lightning Bolt Overload
class spell_sha_lightning_bolt_overload : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_LIGHTNING_BOLT_OVERLOAD_ENERGIZE })
            && ValidateSpellEffect({ { SPELL_SHAMAN_MAELSTROM_CONTROLLER, EFFECT_1 } });
    }

    void HandleScript(SpellEffIndex /*effIndex*/) const
    {
        if (AuraEffect const* energizeAmount = GetCaster()->GetAuraEffect(SPELL_SHAMAN_MAELSTROM_CONTROLLER, EFFECT_1))
            GetCaster()->CastSpell(GetCaster(), SPELL_SHAMAN_LIGHTNING_BOLT_OVERLOAD_ENERGIZE, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
                .TriggeringAura = energizeAmount,
                .SpellValueOverrides = { { SPELLVALUE_BASE_POINT0, energizeAmount->GetAmount() } }
            });
    }

    void Register() override
    {
        OnEffectLaunch += SpellEffectFn(spell_sha_lightning_bolt_overload::HandleScript, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 192223 - Liquid Magma Totem (erupting hit spell)
class spell_sha_liquid_magma_totem : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_LIQUID_MAGMA_HIT });
    }

    void HandleEffectHitTarget(SpellEffIndex /*effIndex*/) const
    {
        if (Unit* hitUnit = GetHitUnit())
            GetCaster()->CastSpell(hitUnit, SPELL_SHAMAN_LIQUID_MAGMA_HIT, CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK });
    }

    static void HandleTargetSelect(SpellScript const&, std::list<WorldObject*>& targets)
    {
        // choose one random target from targets
        if (targets.size() > 1)
        {
            WorldObject* selected = Trinity::Containers::SelectRandomContainerElement(targets);
            targets.clear();
            targets.push_back(selected);
        }
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_sha_liquid_magma_totem::HandleTargetSelect, EFFECT_0, TARGET_UNIT_DEST_AREA_ENEMY);
        OnEffectHitTarget += SpellEffectFn(spell_sha_liquid_magma_totem::HandleEffectHitTarget, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

bool spell_sha_maelstrom_weapon_base::Validate()
{
    return SpellScriptBase::ValidateSpellInfo
    ({
        SPELL_SHAMAN_MAELSTROM_WEAPON_VISIBLE_AURA,
        SPELL_SHAMAN_MAELSTROM_WEAPON_OVERLAY,
        SPELL_SHAMAN_MAELSTROM_WEAPON_OVERLAY_HEALS,
        SPELL_SHAMAN_OVERFLOWING_MAELSTROM_TALENT,
        SPELL_SHAMAN_OVERFLOWING_MAELSTROM_AURA,
        SPELL_SHAMAN_STORMWEAVER_PVP_TALENT_BUFF,
        SPELL_SHAMAN_ICE_STRIKE_PROC,
        SPELL_SHAMAN_HAILSTORM_BUFF,
        SPELL_SHAMAN_STORM_UNLEASHED_BUFF,
        SPELL_SHAMAN_HAILSTORM_TALENT
    }) && SpellScriptBase::ValidateSpellEffect
    ({
        { SPELL_SHAMAN_MAELSTROM_WEAPON_MOD_AURA, EFFECT_1 },
        { SPELL_SHAMAN_STORMWEAVER_PVP_TALENT, EFFECT_0 }
    });
}

void spell_sha_maelstrom_weapon_base::GenerateMaelstromWeapon(Unit* shaman, int32 stacks)
{
    CastSpellExtraArgs args;
    args.SetTriggerFlags(TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR);
    while (--stacks >= 0)
    {
        uint32 totalStacks = shaman->GetAuraCount(SPELL_SHAMAN_MAELSTROM_WEAPON_VISIBLE_AURA);
        if (totalStacks >= 4)
        {
            // cast action bar overlays
            if (!shaman->HasAura(SPELL_SHAMAN_STORMWEAVER_PVP_TALENT))
                shaman->CastSpell(shaman, SPELL_SHAMAN_MAELSTROM_WEAPON_OVERLAY_HEALS, args);

            shaman->CastSpell(shaman, SPELL_SHAMAN_MAELSTROM_WEAPON_OVERLAY, args);
        }

        shaman->CastSpell(shaman, SPELL_SHAMAN_MAELSTROM_WEAPON_MOD_AURA, args);
        shaman->CastSpell(shaman, SPELL_SHAMAN_MAELSTROM_WEAPON_VISIBLE_AURA, args);
        // The stacks past 5 add no Overflowing Maelstrom 384669: no spell of the client data grants it, and the damage
        // modifier 187881 already counts all 10 stacks (Overflowing Maelstrom 384143 raises its maximum).
    }
}

// 454009 - Tempest (Stormbringer): each Maelstrom (Elemental, effect 0) or Maelstrom Weapon stack (Enhancement, effect 1)
// spent has the effect's hundredths of a percent chance to upgrade the next Lightning Bolt to Tempest (454015).
static void RollTempestUpgrade(Unit* shaman, int32 spent, SpellEffIndex chanceEffect, Spell const* consumingSpell)
{
    AuraEffect const* tempest = shaman->GetAuraEffect(SPELL_SHAMAN_TEMPEST_TALENT, chanceEffect);
    if (!tempest || spent <= 0)
        return;

    for (int32 i = 0; i < spent; ++i)
    {
        if (!roll_chance(tempest->GetAmount() / 100.0f))
            continue;

        shaman->CastSpell(shaman, SPELL_SHAMAN_TEMPEST_OVERRIDE, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringSpell = consumingSpell
        });
        return;
    }
}

// 384450 - Lightning Strikes: counts the Maelstrom Weapon spent since the last buff
class spell_sha_lightning_strikes : public AuraScript
{
    void Register() override { }

public:
    int32 Spent = 0;
};

void spell_sha_maelstrom_weapon_base::ConsumeMaelstromWeapon(Unit* shaman, Aura* maelstromWeaponVisibleAura, int32 stacks, Spell const* consumingSpell)
{
    int32 const consumed = std::min<int32>(stacks, maelstromWeaponVisibleAura->GetStackAmount());
    uint32 const consumingId = consumingSpell ? consumingSpell->GetSpellInfo()->Id : 0;
    RemoveConsumedStacks(shaman, maelstromWeaponVisibleAura, stacks, consumingSpell);
    if (consumed <= 0)
        return;

    // Lightning Strikes: every effect 1 stacks spent empower the next Stormstrike or Lava Lash
    if (Aura* lightningStrikes = shaman->GetAura(SPELL_SHAMAN_LIGHTNING_STRIKES))
        if (AuraEffect const* threshold = lightningStrikes->GetEffect(EFFECT_1))
            if (spell_sha_lightning_strikes* counter = lightningStrikes->GetScript<spell_sha_lightning_strikes>())
            {
                counter->Spent += consumed;
                if (threshold->GetAmountAsInt() > 0 && counter->Spent >= threshold->GetAmountAsInt())
                {
                    counter->Spent -= threshold->GetAmountAsInt();
                    shaman->CastSpell(shaman, SPELL_SHAMAN_LIGHTNING_STRIKES_BUFF, CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK });
                }
            }

    // Unlimited Power: each spend is one application of the haste, which runs for its own duration
    if (shaman->HasAura(SPELL_SHAMAN_UNLIMITED_POWER))
    {
        shaman->CastSpell(shaman, SPELL_SHAMAN_UNLIMITED_POWER_HASTE, CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK });
        if (Aura const* haste = shaman->GetAura(SPELL_SHAMAN_UNLIMITED_POWER_HASTE))
            if (haste->GetStackAmount() > 1)
                shaman->m_Events.AddEventAtOffset([shaman]()
                {
                    if (Aura* running = shaman->GetAura(SPELL_SHAMAN_UNLIMITED_POWER_HASTE))
                        if (running->GetStackAmount() > 1)
                            running->ModStackAmount(-1);
                }, Milliseconds(haste->GetMaxDuration()));
    }

    // Supercharge and Thunder Capacitor pay Maelstrom Weapon back for a Lightning Bolt, Chain Lightning or Tempest
    if (consumingId && consumingId != SPELL_SHAMAN_LIGHTNING_BOLT && consumingId != SPELL_SHAMAN_CHAIN_LIGHTNING && consumingId != SPELL_SHAMAN_TEMPEST)
        return;

    int32 refund = 0;
    if (Aura const* supercharge = shaman->GetAura(SPELL_SHAMAN_SUPERCHARGE))
        if (AuraEffect const* chance = supercharge->GetEffect(EFFECT_1))
            if (AuraEffect const* amount = supercharge->GetEffect(EFFECT_2))
                if (roll_chance(chance->GetAmount()))
                    refund += amount->GetAmountAsInt();
    if (AuraEffect const* thunderCapacitor = shaman->GetAuraEffect(SPELL_SHAMAN_THUNDER_CAPACITOR, EFFECT_1))
        if (roll_chance(thunderCapacitor->GetAmount()))
            refund += consumed;
    if (refund > 0)
        shaman->m_Events.AddEventAtOffset([shaman, refund]() { GenerateMaelstromWeapon(shaman, refund); }, 1ms);
}

void spell_sha_maelstrom_weapon_base::RemoveConsumedStacks(Unit* shaman, Aura* maelstromWeaponVisibleAura, int32 stacks, Spell const* consumingSpell)
{
    if (AuraEffect const* stormweaver = shaman->GetAuraEffect(SPELL_SHAMAN_STORMWEAVER_PVP_TALENT, EFFECT_0))
    {
        shaman->RemoveAurasDueToSpell(SPELL_SHAMAN_STORMWEAVER_PVP_TALENT_BUFF);    // remove to ensure new buff has exactly "consumedStacks" stacks
        if (Aura const* maelstromSpellMod = shaman->GetAura(SPELL_SHAMAN_MAELSTROM_WEAPON_MOD_AURA))
            shaman->CastSpell(shaman, SPELL_SHAMAN_STORMWEAVER_PVP_TALENT_BUFF, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
                .TriggeringSpell = consumingSpell,
                .SpellValueOverrides = {
                    { SPELLVALUE_BASE_POINT0, maelstromSpellMod->GetEffect(EFFECT_0)->GetAmount() },
                    // this is indeed very silly but it is how it behaves on official servers
                    // it ignores how many stacks were actually consumed and calculates benefit from max stacks (Thorim's Invocation can consume less stacks than entire aura)
                    { SPELLVALUE_BASE_POINT1, CalculatePct(maelstromSpellMod->GetEffect(EFFECT_1)->GetAmount(), stormweaver->GetAmount()) },
                    { SPELLVALUE_AURA_STACK, std::min<int32>(stacks, maelstromWeaponVisibleAura->GetStackAmount()) }
                }
            });
    }

    if (Aura const* iceStrike = shaman->GetAura(SPELL_SHAMAN_ICE_STRIKE_PROC))
        if (spell_sha_ice_strike_proc* script = iceStrike->GetScript<spell_sha_ice_strike_proc>())
            script->AttemptProc();

    if (shaman->HasAura(SPELL_SHAMAN_HAILSTORM_TALENT))
        shaman->CastSpell(shaman, SPELL_SHAMAN_HAILSTORM_BUFF, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = consumingSpell,
            .SpellValueOverrides = { { SPELLVALUE_AURA_STACK, std::min<int32>(stacks, maelstromWeaponVisibleAura->GetStackAmount()) } }
        });

    // Elemental Tempo: each consumed stack shortens Stormstrike's charge recovery and Lava Lash's cooldown
    int32 const consumedStacks = std::min<int32>(stacks, maelstromWeaponVisibleAura->GetStackAmount());
    if (AuraEffect const* tempoStormstrike = shaman->GetAuraEffect(SPELL_SHAMAN_ELEMENTAL_TEMPO, EFFECT_2))
        if (SpellInfo const* stormstrike = sSpellMgr->GetSpellInfo(SPELL_SHAMAN_STORMSTRIKE, DIFFICULTY_NONE))
            shaman->GetSpellHistory()->ModifyChargeRecoveryTime(stormstrike->ChargeCategoryId, -Milliseconds(tempoStormstrike->GetAmountAsInt() * consumedStacks));
    if (AuraEffect const* tempoLavaLash = shaman->GetAuraEffect(SPELL_SHAMAN_ELEMENTAL_TEMPO, EFFECT_3))
        shaman->GetSpellHistory()->ModifyCooldown(SPELL_SHAMAN_LAVA_LASH, -Milliseconds(tempoLavaLash->GetAmountAsInt() * consumedStacks));

    // Totemic Momentum: each consumed stack lengthens an active Hot Hand (effect 0, milliseconds per stack)
    if (AuraEffect const* momentum = shaman->GetAuraEffect(SPELL_SHAMAN_TOTEMIC_MOMENTUM, EFFECT_0))
        if (Aura* hotHand = shaman->GetAura(SPELL_SHAMAN_HOT_HAND_BUFF, shaman->GetGUID()))
        {
            int32 const duration = hotHand->GetDuration() + momentum->GetAmountAsInt() * consumedStacks;
            hotHand->SetMaxDuration(std::max(hotHand->GetMaxDuration(), duration));
            hotHand->SetDuration(duration);
        }

    RollTempestUpgrade(shaman, consumedStacks, EFFECT_1, consumingSpell);

    // Storm Unleashed: each consumed stack has effect 0's tenths of a percent chance to make the next Crash Lightning
    // ignore its cooldown (1262830)
    if (AuraEffect const* stormUnleashed = shaman->GetAuraEffect(SPELL_SHAMAN_STORM_UNLEASHED_TALENT, EFFECT_0))
        for (int32 i = 0; i < consumedStacks; ++i)
            if (roll_chance(stormUnleashed->GetAmount() / 10.0f))
                shaman->CastSpell(shaman, SPELL_SHAMAN_STORM_UNLEASHED_BUFF, CastSpellExtraArgsInit{
                    .TriggerFlags = TRIGGERED_FULL_MASK,
                    .TriggeringSpell = consumingSpell
                });

    if (maelstromWeaponVisibleAura->ModStackAmount(-stacks))
        return;

    // not removed
    uint8 newStacks = maelstromWeaponVisibleAura->GetStackAmount();

    if (Aura* overflowingMaelstrom = shaman->GetAura(SPELL_SHAMAN_OVERFLOWING_MAELSTROM_AURA))
    {
        if (newStacks > 5)
            overflowingMaelstrom->SetStackAmount(newStacks - 5);
        else
            overflowingMaelstrom->Remove();
    }

    if (Aura* maelstromSpellMod = shaman->GetAura(SPELL_SHAMAN_MAELSTROM_WEAPON_MOD_AURA))
    {
        if (newStacks > 0)
            maelstromSpellMod->SetStackAmount(std::min<uint8>(newStacks, 5));
        else
            maelstromSpellMod->Remove();
    }

    if (newStacks < 5)
    {
        shaman->RemoveAurasDueToSpell(SPELL_SHAMAN_MAELSTROM_WEAPON_OVERLAY);
        shaman->RemoveAurasDueToSpell(SPELL_SHAMAN_MAELSTROM_WEAPON_OVERLAY_HEALS);
    }
}

// 187880 - Maelstrom Weapon
class spell_sha_maelstrom_weapon : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return spell_sha_maelstrom_weapon_base::Validate();
    }

    void HandleProc(AuraEffect const* /*aurEff*/, ProcEventInfo const& /*procEvent*/) const
    {
        spell_sha_maelstrom_weapon_base::GenerateMaelstromWeapon(GetTarget(), 1);
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_sha_maelstrom_weapon::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 344179 - Maelstrom Weapon
class spell_sha_maelstrom_weapon_proc : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return spell_sha_maelstrom_weapon_base::Validate();
    }

    bool CheckProc(ProcEventInfo const& procEvent) const
    {
        Spell const* procSpell = procEvent.GetProcSpell();
        if (!procSpell)
            return false;

        // Primordial Storm's three strikes land 300 ms apart and each gains the stacks; the Lightning strike's script
        // consumes them once all three have landed
        switch (procSpell->GetSpellInfo()->Id)
        {
            case SPELL_SHAMAN_PRIMORDIAL_FIRE:
            case SPELL_SHAMAN_PRIMORDIAL_FROST:
            case SPELL_SHAMAN_PRIMORDIAL_LIGHTNING:
            // Ride the Lightning's Chain Lightning shares Chain Lightning's class mask but spends no Maelstrom Weapon
            case SPELL_SHAMAN_RIDE_THE_LIGHTNING_CHAIN:
                return false;
            default:
                break;
        }

        Aura* maelstromSpellMod = GetTarget()->GetAura(SPELL_SHAMAN_MAELSTROM_WEAPON_MOD_AURA);
        if (!maelstromSpellMod)
            return false;

        return procSpell->m_appliedMods.contains(maelstromSpellMod);
    }

    void RemoveMaelstromAuras(ProcEventInfo const& procEvent) const
    {
        Unit* shaman = GetTarget();
        int32 stacksToConsume = 5;
        if (shaman->HasAura(SPELL_SHAMAN_OVERFLOWING_MAELSTROM_TALENT))
            stacksToConsume = 10;

        spell_sha_maelstrom_weapon_base::ConsumeMaelstromWeapon(shaman, GetAura(), stacksToConsume, procEvent.GetProcSpell());
    }

    void ExpireMaelstromAuras(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/) const
    {
        Unit* shaman = GetTarget();
        AuraRemoveMode removeMode = GetTargetApplication()->GetRemoveMode();
        shaman->RemoveAurasDueToSpell(SPELL_SHAMAN_OVERFLOWING_MAELSTROM_AURA, ObjectGuid::Empty, 0, removeMode);
        shaman->RemoveAurasDueToSpell(SPELL_SHAMAN_MAELSTROM_WEAPON_MOD_AURA, ObjectGuid::Empty, 0, removeMode);
        shaman->RemoveAurasDueToSpell(SPELL_SHAMAN_MAELSTROM_WEAPON_OVERLAY, ObjectGuid::Empty, 0, removeMode);
        shaman->RemoveAurasDueToSpell(SPELL_SHAMAN_MAELSTROM_WEAPON_OVERLAY_HEALS, ObjectGuid::Empty, 0, removeMode);
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_sha_maelstrom_weapon_proc::CheckProc);
        OnProc += AuraProcFn(spell_sha_maelstrom_weapon_proc::RemoveMaelstromAuras);
        AfterEffectRemove += AuraEffectRemoveFn(spell_sha_maelstrom_weapon_proc::ExpireMaelstromAuras, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 188196 - Lightning Bolt
// 188443 - Chain Lightning
// Records at the cast, before the cast-phase proc spends the Stormkeeper stack (and removes the aura with the last one),
// whether Stormkeeper's modifiers applied to this cast, and the damage percent of its effect 1. The Overloads the cast
// triggers read it at the hit.
class spell_sha_stormkeeper_empowered : public SpellScript
{
public:
    bool IsEmpowered() const { return _empowered; }
    float GetDamagePct() const { return _damagePct; }

private:
    void Record()
    {
        Unit* caster = GetCaster();
        Aura* stormkeeper = caster->GetAura(SPELL_SHAMAN_STORMKEEPER);
        if (!stormkeeper || !GetSpell()->m_appliedMods.contains(stormkeeper))
            return;

        _empowered = true;
        if (AuraEffect const* damage = stormkeeper->GetEffect(EFFECT_1))
            _damagePct = float(damage->GetAmount());
    }

    void Register() override
    {
        OnCast += SpellCastFn(spell_sha_stormkeeper_empowered::Record);
    }

    bool _empowered = false;
    float _damagePct = 0.0f;
};

// 168534 - Mastery: Elemental Overload (passive)
class spell_sha_mastery_elemental_overload : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo
        ({
            SPELL_SHAMAN_LIGHTNING_BOLT,
            SPELL_SHAMAN_LIGHTNING_BOLT_OVERLOAD,
            SPELL_SHAMAN_ELEMENTAL_BLAST,
            SPELL_SHAMAN_ELEMENTAL_BLAST_OVERLOAD,
            SPELL_SHAMAN_ICEFURY,
            SPELL_SHAMAN_ICEFURY_OVERLOAD,
            SPELL_SHAMAN_LAVA_BURST,
            SPELL_SHAMAN_LAVA_BURST_OVERLOAD,
            SPELL_SHAMAN_CHAIN_LIGHTNING,
            SPELL_SHAMAN_CHAIN_LIGHTNING_OVERLOAD,
            SPELL_SHAMAN_STORMKEEPER
        });
    }

    static bool CheckProc(AuraScript const&, AuraEffect const* /*aurEff*/, ProcEventInfo const& eventInfo)
    {
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        if (!spellInfo || !eventInfo.GetProcSpell())
            return false;

        // Mountains Will Fall lets Earth Shock and Elemental Blast (and Earthquake, in its own script) overload.
        if ((spellInfo->Id == SPELL_SHAMAN_EARTH_SHOCK || spellInfo->Id == SPELL_SHAMAN_ELEMENTAL_BLAST)
            && !eventInfo.GetActor()->HasAura(SPELL_SHAMAN_MOUNTAINS_WILL_FALL))
            return false;

        return GetTriggeredSpellId(spellInfo->Id) != 0;
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo const& procInfo)
    {
        PreventDefaultAction();

        Unit* caster = procInfo.GetActor();
        Spell const* procSpell = procInfo.GetProcSpell();
        SpellInfo const* spellInfo = procInfo.GetSpellInfo();

        SpellEffectValue chance = aurEff->GetAmount();   // Mastery % amount

        if (spellInfo->Id == SPELL_SHAMAN_CHAIN_LIGHTNING)
            chance /= 3.0;

        // Stormkeeper: an empowered Chain Lightning overloads on every target it hits; an empowered Lightning Bolt rolls
        // the mastery and its Overload deals Stormkeeper's damage percent too. Both read the cast's record, as the cast
        // spent the stack (the last one removes the aura) before this hit.
        spell_sha_stormkeeper_empowered const* stormkeeper = procSpell->GetScript<spell_sha_stormkeeper_empowered>();
        bool const empowered = stormkeeper && stormkeeper->IsEmpowered();
        if (empowered && spellInfo->Id == SPELL_SHAMAN_CHAIN_LIGHTNING)
            chance = 100.0;

        // A Chain Lightning gets Ascendance's Overloads only at its primary target.
        Unit const* actionTarget = procInfo.GetActionTarget();
        ObjectGuid const primaryTarget = procSpell->m_targets.GetUnitTargetGUID();
        int32 const overloads = ShamanElementalOverload::Roll(caster, chance, primaryTarget.IsEmpty() || (actionTarget && actionTarget->GetGUID() == primaryTarget));
        if (overloads <= 0)
            return;

        std::any customArg = procSpell->m_customArg;
        if (empowered && spellInfo->Id == SPELL_SHAMAN_LIGHTNING_BOLT && !customArg.has_value())
            customArg = ShamanStormkeeperOverload{ .DamagePct = stormkeeper->GetDamagePct() };

        for (int32 i = 0; i < overloads; ++i)
            caster->m_Events.AddEventAtOffset([caster,
                targets = CastSpellTargetArg(procInfo.GetActionTarget()),
                overloadSpellId = GetTriggeredSpellId(spellInfo->Id),
                originalCastId = procSpell->m_castId,
                customArg]() mutable
            {
                if (!targets.Targets)
                    return;

                targets.Targets->Update(caster);

                // An Overload lands at once beside whatever the shaman is casting: Elemental Blast Overload carries
                // a cast time in its spell data and no cast-while-casting attribute.
                CastSpellExtraArgs args(TRIGGERED_IGNORE_CAST_TIME | TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_IGNORE_GCD);
                args.OriginalCastId = originalCastId;
                if (customArg.has_value())
                    args.SetCustomArg(customArg);
                caster->CastSpell(targets, overloadSpellId, args);
            }, 400ms + Milliseconds(150 * i));
    }

    void Register() override
    {
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_sha_mastery_elemental_overload::CheckProc, EFFECT_0, SPELL_AURA_DUMMY);
        OnEffectProc += AuraEffectProcFn(spell_sha_mastery_elemental_overload::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }

    static uint32 GetTriggeredSpellId(uint32 triggeringSpellId)
    {
        switch (triggeringSpellId)
        {
            case SPELL_SHAMAN_LIGHTNING_BOLT: return SPELL_SHAMAN_LIGHTNING_BOLT_OVERLOAD;
            case SPELL_SHAMAN_ELEMENTAL_BLAST: return SPELL_SHAMAN_ELEMENTAL_BLAST_OVERLOAD;
            case SPELL_SHAMAN_EARTH_SHOCK: return SPELL_SHAMAN_EARTH_SHOCK_OVERLOAD;
            case SPELL_SHAMAN_ICEFURY: return SPELL_SHAMAN_ICEFURY_OVERLOAD;
            case SPELL_SHAMAN_LAVA_BURST: return SPELL_SHAMAN_LAVA_BURST_OVERLOAD;
            case SPELL_SHAMAN_CHAIN_LIGHTNING: return SPELL_SHAMAN_CHAIN_LIGHTNING_OVERLOAD;
            default:
                break;
        }
        return 0;
    }
};

// 45284 - Lightning Bolt Overload
// 45297 - Chain Lightning Overload
// 114738 - Lava Beam Overload
// 120588 - Elemental Blast Overload
// 219271 - Icefury Overload
// 285466 - Lava Burst Overload
// 298765 - Earthquake Overload tick
// 381725 - Earth Shock Overload
class spell_sha_mastery_elemental_overload_proc : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_MASTERY_ELEMENTAL_OVERLOAD });
    }

    void ApplyDamageModifier(SpellEffIndex /*effIndex*/)
    {
        if (AuraEffect const* elementalOverload = GetCaster()->GetAuraEffect(SPELL_SHAMAN_MASTERY_ELEMENTAL_OVERLOAD, EFFECT_1))
            SetHitDamage(CalculatePct(GetHitDamage(), elementalOverload->GetAmount()));

        // Earth Shock and Elemental Blast overload at Mountains Will Fall's percent; a Fusion of Elements blast has its own percent.
        if ((GetSpellInfo()->Id == SPELL_SHAMAN_EARTH_SHOCK_OVERLOAD || GetSpellInfo()->Id == SPELL_SHAMAN_ELEMENTAL_BLAST_OVERLOAD)
            && !std::any_cast<ShamanFusionOfElementsBlast>(&GetSpell()->m_customArg))
            SetHitDamage(CalculatePct(GetHitDamage(), ShamanElementalOverload::MountainsWillFallPct(GetCaster())));

        if (ShamanStormkeeperOverload const* stormkeeper = std::any_cast<ShamanStormkeeperOverload>(&GetSpell()->m_customArg))
            SetHitDamage(int32(GetHitDamage() * (1.0f + stormkeeper->DamagePct / 100.0f)));
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_sha_mastery_elemental_overload_proc::ApplyDamageModifier, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 191861 - Power of the Maelstrom: Lightning Bolt and Chain Lightning have its effect 0 percent chance to grant a stack of
// 191877, which raises the next Lava Burst's damage (one stack per Lava Burst).
class spell_sha_power_of_the_maelstrom : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_POWER_OF_THE_MAELSTROM_BUFF });
    }

    bool CheckProc(AuraEffect const* aurEff, ProcEventInfo& eventInfo) const
    {
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        if (!spellInfo || (spellInfo->Id != SPELL_SHAMAN_LIGHTNING_BOLT && spellInfo->Id != SPELL_SHAMAN_CHAIN_LIGHTNING))
            return false;
        return roll_chance(aurEff->GetAmount());
    }

    void HandleProc(AuraEffect const* /*aurEff*/, ProcEventInfo& /*eventInfo*/)
    {
        PreventDefaultAction();
        GetTarget()->CastSpell(GetTarget(), SPELL_SHAMAN_POWER_OF_THE_MAELSTROM_BUFF, CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK });
    }

    void Register() override
    {
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_sha_power_of_the_maelstrom::CheckProc, EFFECT_0, SPELL_AURA_DUMMY);
        OnEffectProc += AuraEffectProcFn(spell_sha_power_of_the_maelstrom::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 191877 - Power of the Maelstrom (consumed by Lava Burst): with Fusion of Elements (462840) each consumed stack also
// fires an Elemental Blast at the Lava Burst's target at the talent's effect 0 percent effectiveness.
class spell_sha_power_of_the_maelstrom_consumed : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_SHAMAN_FUSION_OF_ELEMENTS, EFFECT_0 } })
            && ValidateSpellInfo({ SPELL_SHAMAN_ELEMENTAL_BLAST });
    }

    void HandleProc(ProcEventInfo& eventInfo) const
    {
        Unit* shaman = GetTarget();
        AuraEffect const* fusion = shaman->GetAuraEffect(SPELL_SHAMAN_FUSION_OF_ELEMENTS, EFFECT_0);
        Spell const* lavaBurst = eventInfo.GetProcSpell();
        if (!fusion || !lavaBurst)
            return;

        Unit* target = lavaBurst->m_targets.GetUnitTarget();
        if (!target || !target->IsAlive())
            return;

        CastSpellExtraArgs args(TRIGGERED_IGNORE_CAST_TIME | TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_IGNORE_GCD
            | TRIGGERED_IGNORE_SPELL_AND_CATEGORY_CD | TRIGGERED_IGNORE_POWER_COST | TRIGGERED_DONT_REPORT_CAST_ERROR);
        args.SetCustomArg(ShamanFusionOfElementsBlast{ .Pct = fusion->GetAmountAsInt() });
        shaman->CastSpell(target, SPELL_SHAMAN_ELEMENTAL_BLAST, args);
    }

    void Register() override
    {
        AfterProc += AuraProcFn(spell_sha_power_of_the_maelstrom_consumed::HandleProc);
    }
};

// 334033 - Molten Assault (60103 - Lava Lash)
class spell_sha_molten_assault : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_FLAME_SHOCK });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_SHAMAN_MOLTEN_ASSAULT);
    }

    void TriggerFlameShocks(SpellEffIndex /*effIndex*/) const
    {
        Unit* caster = GetCaster();
        Unit const* lavaLashTarget = GetHitUnit();
        if (!lavaLashTarget->HasAura(SPELL_SHAMAN_FLAME_SHOCK, caster->GetGUID()))
            return;

        float range = 10.0f;
        std::vector<WorldObject*> targets;
        Trinity::WorldObjectSpellAreaTargetCheck check({ .Max = range }, lavaLashTarget, caster, caster, sSpellMgr->AssertSpellInfo(SPELL_SHAMAN_FLAME_SHOCK, DIFFICULTY_NONE),
            TARGET_CHECK_ENEMY, nullptr, TARGET_OBJECT_TYPE_UNIT, Trinity::WorldObjectSpellAreaTargetSearchReason::Area);
        Trinity::WorldObjectListSearcher searcher(caster, targets, check, GRID_MAP_TYPE_MASK_CREATURE | GRID_MAP_TYPE_MASK_PLAYER);
        Cell::VisitAllObjects(lavaLashTarget, searcher, range + EXTRA_CELL_SEARCH_RADIUS);

        auto withoutFlameShockItr = std::partition(targets.begin(), targets.end(), Trinity::UnitAuraCheck(true, SPELL_SHAMAN_FLAME_SHOCK, GetCaster()->GetGUID()));
        std::size_t flameShocksMissing = GetEffectValueAsInt() + 1 - std::ranges::distance(targets.begin(), withoutFlameShockItr);

        if (flameShocksMissing)
            Trinity::Containers::RandomShuffle(withoutFlameShockItr, targets.end());

        CastSpellExtraArgs args;
        args.SetTriggerFlags(TRIGGERED_IGNORE_GCD | TRIGGERED_IGNORE_SPELL_AND_CATEGORY_CD | TRIGGERED_IGNORE_POWER_COST | TRIGGERED_IGNORE_CAST_IN_PROGRESS);
        args.SetTriggeringSpell(GetSpell());

        // targets that already have flame shock are first in the list (and need to refresh it)
        for (std::size_t i = 0; i < std::min<std::size_t>(targets.size(), GetEffectValueAsInt() + 1); ++i)
            caster->CastSpell(targets[i], SPELL_SHAMAN_FLAME_SHOCK, args);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_sha_molten_assault::TriggerFlameShocks, EFFECT_2, SPELL_EFFECT_DUMMY);
    }
};

// 469344 Molten Thunder
class spell_sha_molten_thunder : public AuraScript
{
    void Register() override { }

public:
    int32 ProcCount = 0;
};

class spell_sha_molten_thunder_sundering : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_MOLTEN_THUNDER_TALENT, SPELL_SHAMAN_MOLTEN_THUNDER_PROC });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_SHAMAN_MOLTEN_THUNDER_TALENT);
    }

    void RollReset() const
    {
        Unit* shaman = GetCaster();
        Aura const* talent = shaman->GetAura(SPELL_SHAMAN_MOLTEN_THUNDER_TALENT);
        if (!talent)
            return;

        AuraEffect const* chanceBaseEffect = talent->GetEffect(EFFECT_1);
        AuraEffect const* chancePerTargetEffect = talent->GetEffect(EFFECT_2);
        AuraEffect const* targetLimitEffect = talent->GetEffect(EFFECT_3);
        if (!chanceBaseEffect || !chancePerTargetEffect || !targetLimitEffect)
            return;

        spell_sha_molten_thunder* counterScript = talent->GetScript<spell_sha_molten_thunder>();
        if (!counterScript)
            return;

        SpellEffectValue procChance = chanceBaseEffect->GetAmount();
        procChance += std::min<SpellEffectValue>(targetLimitEffect->GetAmount(), GetUnitTargetCountForEffect(EFFECT_0)) * chancePerTargetEffect->GetAmount();
        procChance *= std::pow(0.5, counterScript->ProcCount); // Each consecutive reset reduces these chances by half
        if (roll_chance(procChance))
        {
            shaman->CastSpell(shaman, SPELL_SHAMAN_MOLTEN_THUNDER_PROC, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
                .TriggeringSpell = GetSpell()
            });
            shaman->GetSpellHistory()->ResetCooldown(GetSpellInfo()->Id, true);
            ++counterScript->ProcCount;
        }
        else
            counterScript->ProcCount = 0;
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_sha_molten_thunder_sundering::RollReset);
    }
};

// 30884 - Nature's Guardian
class spell_sha_natures_guardian : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_NATURES_GUARDIAN_COOLDOWN, SPELL_SHAMAN_NATURES_GUARDIAN_HEAL });
    }

    static bool CheckProc(AuraScript const&, AuraEffect const* aurEff, ProcEventInfo const& eventInfo)
    {
        return eventInfo.GetActionTarget()->HealthBelowPct(aurEff->GetAmount())
            && !eventInfo.GetActionTarget()->HasAura(SPELL_SHAMAN_NATURES_GUARDIAN_COOLDOWN);
    }

    // The heal ignores its caster's modifiers, so what the second effect adds to it (Natural Harmony raises that effect) is applied here.
    void Heal(AuraEffect const* aurEff, ProcEventInfo const& eventInfo)
    {
        PreventDefaultAction();
        Unit* shaman = eventInfo.GetActionTarget();
        SpellInfo const* heal = sSpellMgr->GetSpellInfo(SPELL_SHAMAN_NATURES_GUARDIAN_HEAL, DIFFICULTY_NONE);
        AuraEffect const* more = GetEffect(EFFECT_1);
        shaman->CastSpell(shaman, SPELL_SHAMAN_NATURES_GUARDIAN_HEAL, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringAura = aurEff,
            .SpellValueOverrides = { { SPELLVALUE_BASE_POINT0, SpellEffectValue(ShamanHealRules::NaturesGuardianPct(
                heal->GetEffect(EFFECT_0).CalcValue(shaman), more ? more->GetAmount() : 0.0)) } }
        });
        shaman->CastSpell(shaman, SPELL_SHAMAN_NATURES_GUARDIAN_COOLDOWN, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringAura = aurEff
        });
    }

    void Register() override
    {
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_sha_natures_guardian::CheckProc, EFFECT_0, SPELL_AURA_DUMMY);
        OnEffectProc += AuraEffectProcFn(spell_sha_natures_guardian::Heal, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 381689 - Brimming with Life
// "While you are at full health, Reincarnation cools down $s2% faster": 381684 carries the rate (this talent's effect 1 raises
// it), and stands as long as the shaman's health is full.
class spell_sha_brimming_with_life : public AuraScript
{
    static constexpr uint32 BrimmingWithLifeRate = 381684;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ BrimmingWithLifeRate });
    }

    void HandleHeartbeat() const
    {
        Unit* shaman = GetUnitOwner();
        bool const full = shaman->IsAlive() && shaman->IsFullHealth();
        if (full == shaman->HasAura(BrimmingWithLifeRate))
            return;
        if (full)
            shaman->CastSpell(shaman, BrimmingWithLifeRate, CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK });
        else
            shaman->RemoveAurasDueToSpell(BrimmingWithLifeRate);
    }

    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/) const
    {
        GetTarget()->RemoveAurasDueToSpell(BrimmingWithLifeRate);
    }

    void Register() override
    {
        OnHeartbeat += AuraHeartbeatFn(spell_sha_brimming_with_life::HandleHeartbeat);
        AfterEffectRemove += AuraEffectRemoveFn(spell_sha_brimming_with_life::HandleRemove, EFFECT_0, SPELL_AURA_MOD_TOTAL_STAT_PERCENTAGE, AURA_EFFECT_HANDLE_REAL);
    }
};

// 210621 - Path of Flames Spread
class spell_sha_path_of_flames_spread : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_FLAME_SHOCK });
    }

    void FilterTargets(std::list<WorldObject*>& targets) const
    {
        targets.remove(GetExplTargetUnit());
        Trinity::Containers::RandomResize(targets, Trinity::UnitAuraCheck(false, SPELL_SHAMAN_FLAME_SHOCK, GetCaster()->GetGUID()), 1);
    }

    void HandleScript(SpellEffIndex /*effIndex*/) const
    {
        if (Unit* mainTarget = GetExplTargetUnit())
        {
            if (Aura* flameShock = mainTarget->GetAura(SPELL_SHAMAN_FLAME_SHOCK, GetCaster()->GetGUID()))
            {
                if (Aura* newAura = GetCaster()->AddAura(SPELL_SHAMAN_FLAME_SHOCK, GetHitUnit()))
                {
                    newAura->SetDuration(flameShock->GetDuration());
                    newAura->SetMaxDuration(flameShock->GetDuration());
                }
            }
        }
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_sha_path_of_flames_spread::FilterTargets, EFFECT_1, TARGET_UNIT_DEST_AREA_ENEMY);
        OnEffectHitTarget += SpellEffectFn(spell_sha_path_of_flames_spread::HandleScript, EFFECT_1, SPELL_EFFECT_DUMMY);
    }
};

// 375982 - Primordial Wave
class spell_sha_primordial_wave : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_FLAME_SHOCK, SPELL_SHAMAN_PRIMORDIAL_WAVE_DAMAGE });
    }

    void TriggerDamage(SpellEffIndex /*effIndex*/) const
    {
        Unit* shaman = GetCaster();
        std::vector<Unit*> targets;
        FireNovaTargetCheck check{ .MaxSearchRange = GetSpell()->GetMinMaxRange(false).Max, .Shaman = shaman };
        Trinity::UnitListSearcher searcher(shaman, targets, check);
        Cell::VisitAllObjects(shaman, searcher, check.MaxSearchRange);

        CastSpellExtraArgs args;
        args.SetTriggerFlags(TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR);
        args.SetTriggeringSpell(GetSpell());

        for (Unit* target : targets)
            shaman->CastSpell(target, SPELL_SHAMAN_PRIMORDIAL_WAVE_DAMAGE, args);
    }

    void PreventLavaSurge(SpellEffIndex effIndex)
    {
        PreventHitDefaultEffect(effIndex);
    }

    void EnergizeMaelstrom(SpellEffIndex /*effIndex*/) const
    {
        spell_sha_maelstrom_weapon_base::GenerateMaelstromWeapon(GetCaster(), GetEffectValueAsInt());
    }

    void Register() override
    {
        ChrSpecialization specialization = ChrSpecialization::None;
        if (Spell const* spell = GetSpell()) // spell doesn't exist at startup validation
            if (Player const* caster = Object::ToPlayer(spell->GetCaster()))
                specialization = caster->GetPrimarySpecialization();

        OnEffectHitTarget += SpellEffectFn(spell_sha_primordial_wave::TriggerDamage, EFFECT_0, SPELL_EFFECT_DUMMY);

        if (specialization != ChrSpecialization::ShamanElemental)
            OnEffectLaunch += SpellEffectFn(spell_sha_primordial_wave::PreventLavaSurge, EFFECT_5, SPELL_EFFECT_TRIGGER_SPELL);

        if (specialization == ChrSpecialization::None || specialization == ChrSpecialization::ShamanEnhancement)
            OnEffectHitTarget += SpellEffectFn(spell_sha_primordial_wave::EnergizeMaelstrom, EFFECT_4, SPELL_EFFECT_DUMMY);
    }
};

// 114083 - Restorative Mists
// 294020 - Restorative Mists
class spell_sha_restorative_mists : public SpellScript
{
    void HandleHeal(SpellEffIndex effIndex)
    {
        SetHitHeal(GetHitHeal() / GetUnitTargetCountForEffect(effIndex));
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_sha_restorative_mists::HandleHeal, EFFECT_0, SPELL_EFFECT_HEAL);
    }
};

// 2645 - Ghost Wolf
// 260878 - Spirit Wolf
class spell_sha_spirit_wolf : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_GHOST_WOLF, SPELL_SHAMAN_SPIRIT_WOLF_TALENT, SPELL_SHAMAN_SPIRIT_WOLF_PERIODIC, SPELL_SHAMAN_SPIRIT_WOLF_AURA });
    }

    void OnApply(AuraEffect const* aurEff, AuraEffectHandleModes /*mode*/) const
    {
        Unit* target = GetTarget();
        if (target->HasAura(SPELL_SHAMAN_SPIRIT_WOLF_TALENT) && target->HasAura(SPELL_SHAMAN_GHOST_WOLF))
            target->CastSpell(target, SPELL_SHAMAN_SPIRIT_WOLF_PERIODIC, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_FULL_MASK,
                .TriggeringAura = aurEff
            });
    }

    void OnRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/) const
    {
        GetTarget()->RemoveAurasDueToSpell(SPELL_SHAMAN_SPIRIT_WOLF_PERIODIC);
        GetTarget()->RemoveAurasDueToSpell(SPELL_SHAMAN_SPIRIT_WOLF_AURA);
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_sha_spirit_wolf::OnApply, EFFECT_0, SPELL_AURA_ANY, AURA_EFFECT_HANDLE_REAL);
        AfterEffectRemove += AuraEffectRemoveFn(spell_sha_spirit_wolf::OnRemove, EFFECT_0, SPELL_AURA_ANY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 319930 - Stormblast
class spell_sha_stormblast : public AuraScript
{
    void Register() override { }

public:
    ObjectGuid AllowedOriginalCastId;
};

// 470466 - Stormblast (Stormstrike and Winstrike damaging spells)
class spell_sha_stormblast_damage : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({
            { SPELL_SHAMAN_STORMBLAST_TALENT, EFFECT_0 },
            { SPELL_SHAMAN_ENHANCED_ELEMENTS, EFFECT_0 }
        });
    }

    bool Load() override
    {
        if (Aura const* stormblast = GetCaster()->GetAura(SPELL_SHAMAN_STORMBLAST_TALENT))
            if (spell_sha_stormblast const* script = stormblast->GetScript<spell_sha_stormblast>())
                return script->AllowedOriginalCastId == GetSpell()->m_originalCastId;

        return false;
    }

    void TriggerDamage() const
    {
        if (AuraEffect const* stormblast = GetCaster()->GetAuraEffect(SPELL_SHAMAN_STORMBLAST_TALENT, EFFECT_0))
        {
            SpellEffectValue damage = CalculatePct(GetHitDamage(), stormblast->GetAmount());

            // Not part of SpellFamilyFlags for mastery effect but known to be affected by it
            if (AuraEffect const* mastery = GetCaster()->GetAuraEffect(SPELL_SHAMAN_ENHANCED_ELEMENTS, EFFECT_0))
                AddPct(damage, mastery->GetAmount());

            GetCaster()->CastSpell(GetHitUnit(), SPELL_SHAMAN_STORMBLAST_DAMAGE, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
                .SpellValueOverrides = { { SPELLVALUE_BASE_POINT0, damage } }
            });
        }
    }

    void Register() override
    {
        AfterHit += SpellHitFn(spell_sha_stormblast_damage::TriggerDamage);
    }
};

// 470466 - Stormblast (17364 - Stormstrike, 115356 - Windstrike)
class spell_sha_stormblast_proc : public SpellScript
{
    bool Load() override
    {
        Unit const* caster = GetCaster();
        return caster->HasAura(SPELL_SHAMAN_STORMBLAST_TALENT)
            && caster->HasAura(SPELL_SHAMAN_STORMBLAST_PROC);
    }

    // Store allowed CastId in passive aura because damaging spells are delayed (and delayed further if Stormflurry is triggered)
    void SaveCastId() const
    {
        Unit* caster = GetCaster();
        if (Aura* stormblast = caster->GetAura(SPELL_SHAMAN_STORMBLAST_TALENT))
            if (spell_sha_stormblast* script = stormblast->GetScript<spell_sha_stormblast>())
                script->AllowedOriginalCastId = GetSpell()->m_castId;

        caster->RemoveAuraFromStack(SPELL_SHAMAN_STORMBLAST_PROC);
    }

    void Register() override
    {
        OnCast += SpellCastFn(spell_sha_stormblast_proc::SaveCastId);
    }
};

class StormflurryEvent : public BasicEvent
{
public:
    struct Data
    {
        SpellEffectValue DamagePercent = 0;
    };

    explicit StormflurryEvent(Unit* caster, Unit* target, ObjectGuid const& originalCastId, SpellEffectValue damagePercent,
        uint32 mainHandDamageSpellId, uint32 offHandDamageSpellId, SpellEffectValue procChance)
        : _caster(caster), _target(target), _originalCastId(originalCastId), _damagePercent(damagePercent),
            _mainHandDamageSpellId(mainHandDamageSpellId), _offHandDamageSpellId(offHandDamageSpellId), _procChance(procChance)
    {
    }

    bool Execute(uint64 time, uint32 /*diff*/) override
    {
        if (!_target.Targets)
            return true;

        _target.Targets->Update(_caster);

        CastSpellExtraArgs args;
        args.TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR;
        args.OriginalCastId = _originalCastId;
        args.CustomArg.emplace<Data>().DamagePercent = _damagePercent;

        _caster->CastSpell(_target, _mainHandDamageSpellId, args);
        _caster->CastSpell(_target, _offHandDamageSpellId, args);

        if (!roll_chance(_procChance))
            return true;

        _caster->m_Events.AddEvent(this, Milliseconds(time) + 200ms);
        return false;
    }

private:
    Unit* _caster;
    CastSpellTargetArg _target;
    ObjectGuid _originalCastId;
    SpellEffectValue _damagePercent;
    uint32 _mainHandDamageSpellId;
    uint32 _offHandDamageSpellId;
    SpellEffectValue _procChance;
};

// 198367 Stormflurry
// 344357 Stormflurry
class spell_sha_stormflurry : public SpellScript
{
public:
    explicit spell_sha_stormflurry(uint32 stormflurrySpellId, uint32 mainHandDamageSpellId, uint32 offHandDamageSpellId)
        : _stormflurrySpellId(stormflurrySpellId), _mainHandDamageSpellId(mainHandDamageSpellId), _offHandDamageSpellId(offHandDamageSpellId) { }

    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ _stormflurrySpellId, _mainHandDamageSpellId, _offHandDamageSpellId })
            && ValidateSpellEffect({ { spellInfo->Id, EFFECT_1 } })
            && spellInfo->GetEffect(EFFECT_0).IsEffect(SPELL_EFFECT_TRIGGER_SPELL)
            && spellInfo->GetEffect(EFFECT_1).IsEffect(SPELL_EFFECT_TRIGGER_SPELL);
    }

    bool Load() override
    {
        return GetCaster()->HasAura(_stormflurrySpellId);
    }

    void HandleProc(SpellEffIndex /*effIndex*/) const
    {
        Unit* caster = GetCaster();
        Aura const* stormflurry = caster->GetAura(_stormflurrySpellId);
        if (!stormflurry)
            return;

        AuraEffect const* chanceEffect = stormflurry->GetEffect(EFFECT_0);
        AuraEffect const* damageEffect = stormflurry->GetEffect(EFFECT_1);
        if (!chanceEffect || !damageEffect)
            return;

        SpellEffectValue procChance = chanceEffect->GetAmount();
        if (!roll_chance(procChance))
            return;

        caster->m_Events.AddEventAtOffset(new StormflurryEvent(caster, GetHitUnit(), GetSpell()->m_castId, damageEffect->GetAmount(),
            _mainHandDamageSpellId, _offHandDamageSpellId, procChance), 200ms);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_sha_stormflurry::HandleProc, EFFECT_1, SPELL_EFFECT_TRIGGER_SPELL);
    }

private:
    uint32 _stormflurrySpellId;
    uint32 _mainHandDamageSpellId;
    uint32 _offHandDamageSpellId;
};

// 32175 - Stormstrike
// 32176 - Stormstrike Off-Hand
class spell_sha_stormflurry_damage : public SpellScript
{
    bool Load() override
    {
        return GetSpell()->m_customArg.type() == typeid(StormflurryEvent::Data);
    }

    void ApplyModifier(SpellEffectInfo const& /*effectInfo*/, Unit* /*victim*/, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
    {
        ApplyPct(pctMod, std::any_cast<StormflurryEvent::Data>(&GetSpell()->m_customArg)->DamagePercent);
    }

    void Register() override
    {
        CalcDamage += SpellCalcDamageFn(spell_sha_stormflurry_damage::ApplyModifier);
    }
};

// 201845 - Stormsurge
class spell_sha_stormsurge : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_STORMSURGE_PROC });
    }

    static void HandleProc(AuraScript const&, AuraEffect const* aurEff, ProcEventInfo const& eventInfo)
    {
        eventInfo.GetActor()->CastSpell(eventInfo.GetActor(), SPELL_SHAMAN_STORMSURGE_PROC, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringAura = aurEff
        });
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_sha_stormsurge::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 187881 - Maelstrom Weapon
class spell_sha_stormweaver : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_STORMWEAVER_PVP_TALENT });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_SHAMAN_STORMWEAVER_PVP_TALENT);
    }

    static void PreventAffectingHealingSpells(SpellScript const&, WorldObject*& target)
    {
        target = nullptr;
    }

    void Register() override
    {
        OnObjectTargetSelect += SpellObjectTargetSelectFn(spell_sha_stormweaver::PreventAffectingHealingSpells, EFFECT_2, TARGET_UNIT_CASTER);
    }
};

// 384359 - Swirling Maelstrom
class spell_sha_swirling_maelstrom : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_1 } })
            && spell_sha_maelstrom_weapon_base::Validate();
    }

    bool CheckHailstormProc(ProcEventInfo const& eventInfo) const
    {
        if (eventInfo.GetSpellInfo()->IsAffected(SPELLFAMILY_SHAMAN, { 0x80000000, 0x0, 0x0, 0x0 })) // Frost Shock
        {
            Aura* hailstorm = eventInfo.GetActor()->GetAura(SPELL_SHAMAN_HAILSTORM_BUFF);
            if (!hailstorm || hailstorm->GetStackAmount() < GetEffect(EFFECT_1)->GetAmount())
                return false;

            if (!eventInfo.GetProcSpell()->m_appliedMods.contains(hailstorm))
                return false;
        }

        return true;
    }

    void EnergizeMaelstrom(AuraEffect const* aurEff, ProcEventInfo const& /*eventInfo*/) const
    {
        spell_sha_maelstrom_weapon_base::GenerateMaelstromWeapon(GetTarget(), aurEff->GetAmountAsInt());
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_sha_swirling_maelstrom::CheckHailstormProc);
        OnEffectProc += AuraEffectProcFn(spell_sha_swirling_maelstrom::EnergizeMaelstrom, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 384444 - Thorim's Invocation
class spell_sha_thorims_invocation : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_LIGHTNING_BOLT, SPELL_SHAMAN_CHAIN_LIGHTNING });
    }

    void Register() override
    {
    }

public:
    uint32 SpellIdToTrigger = SPELL_SHAMAN_LIGHTNING_BOLT;
};

// 188196 - Lightning Bolt
// 188443 - Chain Lightning
// 452201 - Tempest
class spell_sha_thorims_invocation_primer : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_THORIMS_INVOCATION, SPELL_SHAMAN_LIGHTNING_BOLT, SPELL_SHAMAN_CHAIN_LIGHTNING })
            && ValidateSpellEffect({ { spellInfo->Id, EFFECT_0 } })
            && spellInfo->GetEffect(EFFECT_0).IsEffect(SPELL_EFFECT_SCHOOL_DAMAGE);
    }

    void UpdateThorimsInvocationSpell() const
    {
        if (Aura const* thorimsInvocation = GetCaster()->GetAura(SPELL_SHAMAN_THORIMS_INVOCATION))
            if (spell_sha_thorims_invocation* spellIdHolder = thorimsInvocation->GetScript<spell_sha_thorims_invocation>())
                spellIdHolder->SpellIdToTrigger = GetUnitTargetCountForEffect(EFFECT_0) > 1 ? SPELL_SHAMAN_CHAIN_LIGHTNING : SPELL_SHAMAN_LIGHTNING_BOLT;
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_sha_thorims_invocation_primer::UpdateThorimsInvocationSpell);
    }
};

// Thorim's Invocation: discharge the Lightning Bolt or Chain Lightning the shaman most recently used at the target,
// consuming up to effect 0's Maelstrom Weapon.
static void DischargeThorimsInvocation(Unit* caster, Unit* target, Spell const* triggeringSpell)
{
    AuraEffect const* thorimsInvocation = caster->GetAuraEffect(SPELL_SHAMAN_THORIMS_INVOCATION, EFFECT_0);
    if (!thorimsInvocation || !target)
        return;

    spell_sha_thorims_invocation const* spellIdHolder = thorimsInvocation->GetBase()->GetScript<spell_sha_thorims_invocation>();
    if (!spellIdHolder)
        return;

    // a Tempest that is up is discharged first, whichever of the two the shaman used last
    uint32 const dischargedSpell = caster->HasAura(SPELL_SHAMAN_TEMPEST_OVERRIDE) ? uint32(SPELL_SHAMAN_LIGHTNING_BOLT) : spellIdHolder->SpellIdToTrigger;
    auto [spellInfo, triggerFlags] = caster->GetCastSpellInfo(sSpellMgr->GetSpellInfo(dischargedSpell, triggeringSpell->GetCastDifficulty()));

    // Remove Overflowing Maelstrom spellmod early to make next cast behave as if it consumed only 5 or less maelstrom stacks
    // this works because consuming "up to 5 stacks" will always cause Maelstrom Weapon stacks to drop to 5 or lower
    // which means Overflowing Maelstrom needs removing anyway
    caster->RemoveAurasDueToSpell(SPELL_SHAMAN_OVERFLOWING_MAELSTROM_AURA);

    caster->CastSpell(target, spellInfo->Id, CastSpellExtraArgsInit{
        .TriggerFlags = triggerFlags | TRIGGERED_IGNORE_GCD | TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_IGNORE_CAST_TIME | TRIGGERED_DONT_REPORT_CAST_ERROR,
        .TriggeringSpell = triggeringSpell
    });

    // Manually remove stacks - Maelstrom Weapon aura cannot proc from procs and free Lightning Bolt/Chain Lightning procs from Arc Discharge (455096) shoulnd't consume it
    if (Aura* maelstromWeaponVisibleAura = caster->GetAura(SPELL_SHAMAN_MAELSTROM_WEAPON_VISIBLE_AURA))
        spell_sha_maelstrom_weapon_base::ConsumeMaelstromWeapon(caster, maelstromWeaponVisibleAura, thorimsInvocation->GetAmountAsInt());
}

// 115357 - Windstrike (MH)
class spell_sha_thorims_invocation_trigger : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_SHAMAN_THORIMS_INVOCATION, EFFECT_0 } });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_SHAMAN_THORIMS_INVOCATION);
    }

    void TriggerLightningSpell(SpellEffIndex /*effIndex*/) const
    {
        DischargeThorimsInvocation(GetCaster(), GetHitUnit(), GetSpell());
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_sha_thorims_invocation_trigger::TriggerLightningSpell, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 17364 - Stormstrike, 187874 - Crash Lightning
// During Doom Winds or Ascendance each cast discharges Thorim's Invocation once, at the shaman's target.
class spell_sha_thorims_invocation_doom_winds : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_SHAMAN_THORIMS_INVOCATION, EFFECT_0 } })
            && ValidateSpellInfo({ SPELL_SHAMAN_DOOM_WINDS_BUFF, SPELL_SHAMAN_ASCENDANCE_ENHANCEMENT });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_SHAMAN_THORIMS_INVOCATION);
    }

    void Discharge() const
    {
        Unit* caster = GetCaster();
        if (!caster->HasAura(SPELL_SHAMAN_DOOM_WINDS_BUFF, caster->GetGUID()) && !caster->HasAura(SPELL_SHAMAN_ASCENDANCE_ENHANCEMENT, caster->GetGUID()))
            return;

        Unit* target = GetExplTargetUnit();
        if (!target || !caster->IsValidAttackTarget(target))
            target = caster->GetVictim();
        if (!target || !target->IsAlive())
            return;

        DischargeThorimsInvocation(caster, target, GetSpell());
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_sha_thorims_invocation_doom_winds::Discharge);
    }
};

// 51564 - Tidal Waves
class spell_sha_tidal_waves : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_TIDAL_WAVES });
    }

    // Effect 0's amount is the stacks a Riptide grants; the cast time cut is 53390's own effect 0 (-20 percent).
    void HandleEffectProc(AuraEffect const* aurEff, ProcEventInfo const& /*eventInfo*/)
    {
        PreventDefaultAction();

        for (int32 stack = 0; stack < std::max(1, aurEff->GetAmountAsInt()); ++stack)
            GetTarget()->CastSpell(GetTarget(), SPELL_SHAMAN_TIDAL_WAVES, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_FULL_MASK,
                .TriggeringAura = aurEff
            });

        Aura const* tidal = GetTarget()->GetAura(SPELL_SHAMAN_TIDAL_WAVES);
        TC_LOG_DEBUG("spells.shaman", "Shaman.tidal_waves '{}' granted {} stacks {} charges {}", GetTarget()->GetName(),
            std::max(1, aurEff->GetAmountAsInt()), tidal ? uint32(tidal->GetStackAmount()) : 0u, tidal ? uint32(tidal->GetCharges()) : 0u);
    }

    // The client data procs on every helpful spell; only a Riptide cast grants the stacks.
    static bool CheckProc(AuraScript const&, AuraEffect const* /*aurEff*/, ProcEventInfo const& eventInfo)
    {
        return eventInfo.GetSpellInfo() && eventInfo.GetSpellInfo()->Id == SPELL_SHAMAN_RIPTIDE;
    }

    void Register() override
    {
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_sha_tidal_waves::CheckProc, EFFECT_0, SPELL_AURA_DUMMY);
        OnEffectProc += AuraEffectProcFn(spell_sha_tidal_waves::HandleEffectProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 53390 - Tidal Waves
// Logs the spell that consumes a stack (a Bots.log line).
class spell_sha_tidal_waves_buff_log : public AuraScript
{
    void HandleProc(ProcEventInfo& eventInfo) const
    {
        Spell const* spell = eventInfo.GetProcSpell();
        TC_LOG_DEBUG("spells.shaman", "Shaman.tidal_waves_consumed '{}' spell {} triggered {} stacks_before {} charges {}",
            GetTarget()->GetName(), eventInfo.GetSpellInfo() ? eventInfo.GetSpellInfo()->Id : 0u, spell && spell->IsTriggered() ? 1 : 0,
            uint32(GetStackAmount()), uint32(GetCharges()));
    }

    void Register() override
    {
        OnProc += AuraProcFn(spell_sha_tidal_waves_buff_log::HandleProc);
    }
};

// 28823 - Totemic Power
class spell_sha_t3_6p_bonus : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo(
        {
            SPELL_SHAMAN_TOTEMIC_POWER_ARMOR,
            SPELL_SHAMAN_TOTEMIC_POWER_ATTACK_POWER,
            SPELL_SHAMAN_TOTEMIC_POWER_SPELL_POWER,
            SPELL_SHAMAN_TOTEMIC_POWER_MP5
        });
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo const& eventInfo)
    {
        PreventDefaultAction();

        uint32 spellId;
        Unit* caster = eventInfo.GetActor();
        Unit* target = eventInfo.GetActionTarget();

        switch (target->GetClass())
        {
            case CLASS_PALADIN:
            case CLASS_PRIEST:
            case CLASS_SHAMAN:
            case CLASS_DRUID:
                spellId = SPELL_SHAMAN_TOTEMIC_POWER_MP5;
                break;
            case CLASS_MAGE:
            case CLASS_WARLOCK:
                spellId = SPELL_SHAMAN_TOTEMIC_POWER_SPELL_POWER;
                break;
            case CLASS_HUNTER:
            case CLASS_ROGUE:
                spellId = SPELL_SHAMAN_TOTEMIC_POWER_ATTACK_POWER;
                break;
            case CLASS_WARRIOR:
                spellId = SPELL_SHAMAN_TOTEMIC_POWER_ARMOR;
                break;
            default:
                return;
        }

        caster->CastSpell(target, spellId, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringAura = aurEff
        });
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_sha_t3_6p_bonus::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 28820 - Lightning Shield
class spell_sha_t3_8p_bonus : public AuraScript
{
    void PeriodicTick(AuraEffect const* /*aurEff*/)
    {
        PreventDefaultAction();

        // Need remove self if Lightning Shield not active
        if (!GetTarget()->GetAuraEffect(SPELL_AURA_PROC_TRIGGER_SPELL, SPELLFAMILY_SHAMAN, flag128(0x400), GetCaster()->GetGUID()))
            Remove();
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_sha_t3_8p_bonus::PeriodicTick, EFFECT_1, SPELL_AURA_PERIODIC_TRIGGER_SPELL);
    }
};

// 64928 - Item - Shaman T8 Elemental 4P Bonus
class spell_sha_t8_elemental_4p_bonus : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_SHAMAN_ELECTRIFIED, EFFECT_0 } })
            && sSpellMgr->AssertSpellInfo(SPELL_SHAMAN_ELECTRIFIED, DIFFICULTY_NONE)->GetEffect(EFFECT_0).GetPeriodicTickCount() > 0;
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo const& eventInfo)
    {
        PreventDefaultAction();

        DamageInfo* damageInfo = eventInfo.GetDamageInfo();
        if (!damageInfo || !damageInfo->GetDamage())
            return;

        SpellEffectInfo const& dotEffect = sSpellMgr->AssertSpellInfo(SPELL_SHAMAN_ELECTRIFIED, GetCastDifficulty())->GetEffect(EFFECT_0);
        SpellEffectValue amount = CalculatePct(static_cast<int32>(damageInfo->GetDamage()), aurEff->GetAmount());

        amount /= dotEffect.GetPeriodicTickCount();

        Unit* caster = eventInfo.GetActor();
        Unit* target = eventInfo.GetActionTarget();

        caster->CastSpell(target, SPELL_SHAMAN_ELECTRIFIED, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringAura = aurEff,
            .SpellValueOverrides = { { SPELLVALUE_BASE_POINT0, amount } }
        });
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_sha_t8_elemental_4p_bonus::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 67228 - Item - Shaman T9 Elemental 4P Bonus (Lava Burst)
class spell_sha_t9_elemental_4p_bonus : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_SHAMAN_LAVA_BURST_BONUS_DAMAGE, EFFECT_0 } })
            && sSpellMgr->AssertSpellInfo(SPELL_SHAMAN_LAVA_BURST_BONUS_DAMAGE, DIFFICULTY_NONE)->GetEffect(EFFECT_0).GetPeriodicTickCount() > 0;
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo const& eventInfo)
    {
        PreventDefaultAction();

        DamageInfo* damageInfo = eventInfo.GetDamageInfo();
        if (!damageInfo || !damageInfo->GetDamage())
            return;

        SpellEffectInfo const& dotEffect = sSpellMgr->AssertSpellInfo(SPELL_SHAMAN_LAVA_BURST_BONUS_DAMAGE, GetCastDifficulty())->GetEffect(EFFECT_0);
        SpellEffectValue amount = CalculatePct(static_cast<int32>(damageInfo->GetDamage()), aurEff->GetAmount());

        amount /= dotEffect.GetPeriodicTickCount();

        Unit* caster = eventInfo.GetActor();
        Unit* target = eventInfo.GetActionTarget();

        caster->CastSpell(target, SPELL_SHAMAN_LAVA_BURST_BONUS_DAMAGE, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringAura = aurEff,
            .SpellValueOverrides = { { SPELLVALUE_BASE_POINT0, amount } }
        });
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_sha_t9_elemental_4p_bonus::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 70817 - Item - Shaman T10 Elemental 4P Bonus
class spell_sha_t10_elemental_4p_bonus : public AuraScript
{
    void HandleProc(AuraEffect const* aurEff, ProcEventInfo const& eventInfo)
    {
        PreventDefaultAction();

        Unit* caster = eventInfo.GetActor();
        Unit* target = eventInfo.GetActionTarget();

        // try to find spell Flame Shock on the target
        AuraEffect* flameShock = target->GetAuraEffect(SPELL_AURA_PERIODIC_DAMAGE, SPELLFAMILY_SHAMAN, flag128(0x10000000), caster->GetGUID());
        if (!flameShock)
            return;

        Aura* flameShockAura = flameShock->GetBase();

        int32 maxDuration = flameShockAura->GetMaxDuration();
        int32 newDuration = flameShockAura->GetDuration() + aurEff->GetAmountAsInt() * IN_MILLISECONDS;

        flameShockAura->SetDuration(newDuration);
        // is it blizzlike to change max duration for FS?
        if (newDuration > maxDuration)
            flameShockAura->SetMaxDuration(newDuration);
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_sha_t10_elemental_4p_bonus::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 70808 - Item - Shaman T10 Restoration 4P Bonus
class spell_sha_t10_restoration_4p_bonus : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_SHAMAN_CHAINED_HEAL, EFFECT_0 } })
            && sSpellMgr->AssertSpellInfo(SPELL_SHAMAN_CHAINED_HEAL, DIFFICULTY_NONE)->GetEffect(EFFECT_0).GetPeriodicTickCount() > 0;
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo const& eventInfo)
    {
        PreventDefaultAction();

        HealInfo* healInfo = eventInfo.GetHealInfo();
        if (!healInfo || !healInfo->GetHeal())
            return;

        SpellEffectInfo const& dotEffect = sSpellMgr->AssertSpellInfo(SPELL_SHAMAN_CHAINED_HEAL, GetCastDifficulty())->GetEffect(EFFECT_0);
        SpellEffectValue amount = CalculatePct(static_cast<int32>(healInfo->GetHeal()), aurEff->GetAmount());

        amount /= dotEffect.GetPeriodicTickCount();

        Unit* caster = eventInfo.GetActor();
        Unit* target = eventInfo.GetActionTarget();

        caster->CastSpell(target, SPELL_SHAMAN_CHAINED_HEAL, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringAura = aurEff,
            .SpellValueOverrides = { { SPELLVALUE_BASE_POINT0, amount } }
        });
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_sha_t10_restoration_4p_bonus::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 260895 - Unlimited Power
class spell_sha_unlimited_power : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_UNLIMITED_POWER_BUFF });
    }

    static void HandleProc(AuraScript const&, AuraEffect const* /*aurEff*/, ProcEventInfo const& procInfo)
    {
        Unit* caster = procInfo.GetActor();
        if (Aura* aura = caster->GetAura(SPELL_SHAMAN_UNLIMITED_POWER_BUFF))
            aura->SetStackAmount(aura->GetStackAmount() + 1);
        else
            caster->CastSpell(caster, SPELL_SHAMAN_UNLIMITED_POWER_BUFF, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_FULL_MASK,
                .TriggeringSpell = procInfo.GetProcSpell()
            });
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_sha_unlimited_power::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 200071 - Undulation
class spell_sha_undulation_passive : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_UNDULATION_PROC });
    }

    void HandleProc(AuraEffect const* /*aurEff*/, ProcEventInfo const& /*eventInfo*/)
    {
        if (++_castCounter == 3)
        {
            GetTarget()->CastSpell(GetTarget(), SPELL_SHAMAN_UNDULATION_PROC, CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK });
            _castCounter = 0;
        }
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_sha_undulation_passive::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }

    uint8 _castCounter = 1; // first proc happens after two casts, then one every 3 casts
};

// 470490 - Unrelenting Storms
class spell_sha_unrelenting_storms : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_UNRELENTING_STORMS_REDUCTION })
            && ValidateSpellEffect({ { SPELL_SHAMAN_UNRELENTING_STORMS_TALENT, EFFECT_1 } });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_SHAMAN_UNRELENTING_STORMS_TALENT);
    }

    void Trigger(SpellEffIndex effIndex) const
    {
        Unit* shaman = GetCaster();
        Aura const* unrelentingStorms = shaman->GetAura(SPELL_SHAMAN_UNRELENTING_STORMS_TALENT);
        if (!unrelentingStorms)
            return;

        int64 targetLimit = 0;
        if (AuraEffect const* limitEffect = unrelentingStorms->GetEffect(EFFECT_0))
            targetLimit = limitEffect->GetAmountAsInt();

        if (GetUnitTargetCountForEffect(effIndex) > targetLimit)
            return;

        SpellHistory::Duration cooldown = 0ms;
        if (AuraEffect const* reductionPctEffect = unrelentingStorms->GetEffect(EFFECT_1))
        {
            SpellHistory::GetCooldownDurations(GetSpellInfo(), 0, &cooldown, nullptr, nullptr);

            shaman->CastSpell(shaman, SPELL_SHAMAN_UNRELENTING_STORMS_REDUCTION, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
                .SpellValueOverrides = { { SPELLVALUE_BASE_POINT0, SpellEffectValue(-CalculatePct(cooldown.count(), reductionPctEffect->GetAmount())) } }
            });
        }

        if (shaman->HasAura(SPELL_SHAMAN_WINDFURY_AURA))
            WindfuryProcEvent::Trigger(shaman, GetHitUnit());
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_sha_unrelenting_storms::Trigger, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 188389 - Flame Shock
class spell_sha_flame_shock_energize : public SpellScript
{
    void PreventEnergize(SpellEffIndex effIndex)
    {
        if (std::any_cast<ShamanAppliedFlameShock>(&GetSpell()->m_customArg))
            PreventHitDefaultEffect(effIndex);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_sha_flame_shock_energize::PreventEnergize, EFFECT_3, SPELL_EFFECT_ENERGIZE);
    }
};

// 470057 - Voltaic Blaze
class spell_sha_voltaic_blaze : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return spell_sha_maelstrom_weapon_base::Validate() && ValidateSpellInfo({ SPELL_SHAMAN_VOLTAIC_BLAZE_NATURE_DAMAGE })
            && ValidateSpellEffect({ { SPELL_SHAMAN_VOLTAIC_BLAZE_DAMAGE, EFFECT_3 } });
    }

    // The target and effect 3's number of other enemies in the area.
    void FilterTargets(std::list<WorldObject*>& targets) const
    {
        Unit* explicitTarget = GetExplTargetUnit();
        size_t const others = size_t(std::max<int32>(0, int32(GetEffectInfo(EFFECT_3).CalcValue(GetCaster()))));
        targets.remove(explicitTarget);
        if (targets.size() > others)
            Trinity::Containers::RandomResize(targets, others);
        if (explicitTarget)
            targets.push_back(explicitTarget);
    }

    // Each enemy struck takes the Nature damage of 1259101 and gets Flame Shock.
    void ApplyFlameShock(SpellEffIndex /*effIndex*/) const
    {
        Unit* caster = GetCaster();
        caster->CastSpell(GetHitUnit(), SPELL_SHAMAN_VOLTAIC_BLAZE_NATURE_DAMAGE, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringSpell = GetSpell()
        });
        caster->m_Events.AddEventAtOffset([caster, targets = CastSpellTargetArg(GetHitUnit())]() mutable
        {
            if (!targets.Targets)
                return;

            targets.Targets->Update(caster);

            caster->CastSpell(targets, SPELL_SHAMAN_FLAME_SHOCK, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_FULL_MASK,
                .CustomArg = ShamanAppliedFlameShock{}
            });
        }, 500ms);
    }

    // Effect 1's Maelstrom Weapon stacks are the Enhancement side; Elemental (the Maelstrom controller 343725) gets effect
    // 2's Maelstrom energize instead.
    void EnergizeMaelstrom(SpellEffIndex /*effIndex*/) const
    {
        if (GetCaster()->HasAura(SPELL_SHAMAN_MAELSTROM_CONTROLLER))
            return;

        spell_sha_maelstrom_weapon_base::GenerateMaelstromWeapon(GetCaster(), GetEffectValueAsInt());
    }

    // Purging Flames: the cast readies the next Lava Burst.
    void GrantPurgingFlames() const
    {
        Unit* caster = GetCaster();
        if (caster->HasAura(SPELL_SHAMAN_PURGING_FLAMES_TALENT))
            caster->CastSpell(caster, SPELL_SHAMAN_PURGING_FLAMES, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_FULL_MASK,
                .TriggeringSpell = GetSpell()
            });
    }

    void Register() override
    {
        // Effect 0 of 470057 is a Dummy in the client's SpellEffect.db2 (the
        // tooltip's "Effect #1: Dummy, 10 yd radius, server-side script") - the
        // Flame Shock application is scripted, not an effect of its own. Bound to
        // `SPELL_EFFECT_SCHOOL_DAMAGE` the effect mask never matched and the core
        // said so at startup, so this handler never ran and casting Voltaic Blaze
        // applied no Flame Shock at all:
        //   Spell `470057` Effect `Index: EFFECT_0, Effect: SPELL_EFFECT_2` of
        //   script `spell_sha_voltaic_blaze` did not match dbc effect data -
        //   handler bound to hook `OnEffectHitTarget` of SpellScript won't be
        //   executed
        // 470057 has no SCHOOL_DAMAGE effect at all: effects 0, 1 and 3 are
        // Dummy and 2 is Energize. Effect 1 is the Dummy whose value is the
        // Maelstrom Weapon stack count (tooltip: "Generates 1 stack of Maelstrom
        // Weapon").
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_sha_voltaic_blaze::FilterTargets, EFFECT_0, TARGET_UNIT_DEST_AREA_ENEMY);
        OnEffectHitTarget += SpellEffectFn(spell_sha_voltaic_blaze::ApplyFlameShock, EFFECT_0, SPELL_EFFECT_DUMMY);
        OnEffectHitTarget += SpellEffectFn(spell_sha_voltaic_blaze::EnergizeMaelstrom, EFFECT_1, SPELL_EFFECT_DUMMY);
        AfterCast += SpellCastFn(spell_sha_voltaic_blaze::GrantPurgingFlames);
    }
};

// 1259471 - Purging Flames
// Effect 1 procs the Purging Flames buff 1259491 on any harmful spell in the client data (no spell class mask); the buff is
// Voltaic Blaze's ("Voltaic Blaze unleashes volcanic rage"), so Voltaic Blaze grants it (spell_sha_voltaic_blaze) and the
// generic proc never fires. Voltaic Blaze raises no proc of its own: its hits are dummy effects and its Nature damage is
// cast fully triggered.
class spell_sha_purging_flames : public AuraScript
{
    bool CheckProc(ProcEventInfo& /*eventInfo*/) const
    {
        return false;
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_sha_purging_flames::CheckProc);
    }
};

// 1259491 - Purging Flames
// The buff empowers the next Lava Burst cast; that Lava Burst spends it.
class spell_sha_purging_flames_buff : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_LAVA_BURST, SPELL_SHAMAN_LAVA_BURST_DAMAGE });
    }

    bool CheckProc(ProcEventInfo& eventInfo) const
    {
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        return spellInfo && (spellInfo->Id == SPELL_SHAMAN_LAVA_BURST || spellInfo->Id == SPELL_SHAMAN_LAVA_BURST_DAMAGE);
    }

    void Spend(ProcEventInfo& /*eventInfo*/)
    {
        Remove();
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_sha_purging_flames_buff::CheckProc);
        AfterProc += AuraProcFn(spell_sha_purging_flames_buff::Spend);
    }
};

// 1259101 - Voltaic Blaze: always a critical strike
class spell_sha_voltaic_blaze_nature_damage : public SpellScript
{
    void CalcCritChance(Unit const* /*victim*/, float& critChance) const
    {
        critChance = 100.0f;
    }

    void Register() override
    {
        OnCalcCritChance += SpellOnCalcCritChanceFn(spell_sha_voltaic_blaze_nature_damage::CalcCritChance);
    }
};

// 470058 - Voltaic Blaze
class spell_sha_voltaic_blaze_aura : public AuraScript
{
    static bool CheckProc(AuraScript const&, ProcEventInfo const& eventInfo)
    {
        // 470057 - Voltaic Blaze does not have any unique SpellFamilyFlags, check by id
        return eventInfo.GetSpellInfo()->Id == SPELL_SHAMAN_VOLTAIC_BLAZE_DAMAGE;
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_sha_voltaic_blaze_aura::CheckProc);
    }
};

// 470053 - Voltaic Blaze
class spell_sha_voltaic_blaze_talent : public AuraScript
{
    static bool CheckProc(AuraScript const&, AuraEffect const* aurEff, ProcEventInfo const& /*eventInfo*/)
    {
        return roll_chance(aurEff->GetAmount());
    }

    static void HandleProc(AuraScript const&, AuraEffect const* /*aurEff*/, ProcEventInfo const& eventInfo)
    {
        eventInfo.GetActor()->CastSpell(eventInfo.GetActor(), SPELL_SHAMAN_VOLTAIC_BLAZE_OVERRIDE);
    }

    void Register() override
    {
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_sha_voltaic_blaze_talent::CheckProc, EFFECT_0, SPELL_AURA_DUMMY);
        OnEffectProc += AuraEffectProcFn(spell_sha_voltaic_blaze_talent::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 33757 - Windfury Weapon
class spell_sha_windfury_weapon : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_WINDFURY_ENCHANTMENT });
    }

    bool Load() override
    {
        return GetCaster()->IsPlayer();
    }

    void HandleEffect(SpellEffIndex effIndex)
    {
        PreventHitDefaultEffect(effIndex);

        if (Item* mainHand = GetCaster()->ToPlayer()->GetWeaponForAttack(BASE_ATTACK, false))
            GetCaster()->CastSpell(mainHand, SPELL_SHAMAN_WINDFURY_ENCHANTMENT, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_FULL_MASK,
                .TriggeringSpell = GetSpell()
            });
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_sha_windfury_weapon::HandleEffect, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

bool WindfuryProcEvent::Execute(uint64 time, uint32 /*diff*/)
{
    if (!_target.Targets)
        return true;

    _target.Targets->Update(_shaman);
    if (!_target.Targets->GetUnitTarget())
        return true;

    CastSpellExtraArgs args;
    args.TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR;
    args.TriggeringAura = _shaman->GetAuraEffect(SPELL_SHAMAN_WINDFURY_AURA, EFFECT_0); // prevent proc from itself

    _shaman->CastSpell(_shaman, _itr->VisualSpellId, args);
    _shaman->CastSpell(_target, SPELL_SHAMAN_WINDFURY_ATTACK, args);

    if (++_itr == _end)
        return true;

    _shaman->m_Events.AddEvent(this, Milliseconds(time) + _itr->Delay);
    return false;
}

void WindfuryProcEvent::Trigger(Unit* shaman, Unit* target)
{
    // Not a separate script because of ordering requirements for Forceful Winds
    if (shaman->HasAuraEffect(SPELL_SHAMAN_FORCEFUL_WINDS_TALENT, EFFECT_0))
    {
        if (Aura* forcefulWinds = shaman->GetAura(SPELL_SHAMAN_FORCEFUL_WINDS_PROC))
        {
            // gaining a stack should not refresh duration
            uint32 maxStack = forcefulWinds->CalcMaxStackAmount();
            if (forcefulWinds->GetStackAmount() < maxStack)
                forcefulWinds->SetStackAmount(forcefulWinds->GetStackAmount() + 1);
        }
        else
            shaman->CastSpell(shaman, SPELL_SHAMAN_FORCEFUL_WINDS_PROC, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR
            });
    }

    std::ptrdiff_t attacks = 2;
    if (AuraEffect const* unrulyWinds = shaman->GetAuraEffect(SPELL_SHAMAN_UNRULY_WINDS, EFFECT_0); unrulyWinds && roll_chance(unrulyWinds->GetAmount()))
        ++attacks;

    shaman->m_Events.AddEventAtOffset(new WindfuryProcEvent(shaman, target, attacks), Sequence.front().Delay);
}

// 319773 - Windfury Weapon (proc)
class spell_sha_windfury_weapon_proc : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({
            SPELL_SHAMAN_WINDFURY_ATTACK,
            SPELL_SHAMAN_WINDFURY_VISUAL_1,
            SPELL_SHAMAN_WINDFURY_VISUAL_2,
            SPELL_SHAMAN_WINDFURY_VISUAL_3,
            SPELL_SHAMAN_UNRULY_WINDS,
            SPELL_SHAMAN_FORCEFUL_WINDS_TALENT,
            SPELL_SHAMAN_FORCEFUL_WINDS_PROC
        });
    }

    // "Each main-hand attack" rolls once: a main-hand swing or a main-hand strike that deals damage. An off-hand swing or
    // ability (Stormstrike's off-hand strike, Lava Lash) does not roll, nor does Stormstrike's own hit (no damage; its
    // main-hand strike 32175 rolls), nor a hit an aura triggered (Crash Lightning's discharge, Doom Winds' pulses).
    static bool CheckProc(AuraScript const&, ProcEventInfo const& eventInfo)
    {
        DamageInfo const* damageInfo = eventInfo.GetDamageInfo();
        if (!damageInfo || damageInfo->GetAttackType() != BASE_ATTACK)
            return false;
        if (!eventInfo.GetSpellInfo())
            return true;
        if (!(eventInfo.GetSpellTypeMask() & PROC_SPELL_TYPE_DAMAGE))
            return false;
        Spell const* procSpell = eventInfo.GetProcSpell();
        return !procSpell || !procSpell->GetTriggeredByAuraSpell();
    }

    void HandleEffectProc(AuraEffect const* /*aurEff*/, ProcEventInfo const& eventInfo)
    {
        PreventDefaultAction();

        WindfuryProcEvent::Trigger(eventInfo.GetActor(), eventInfo.GetActionTarget());
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_sha_windfury_weapon_proc::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_sha_windfury_weapon_proc::HandleEffectProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 355630 - Windveil
class spell_sha_windveil : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_WINDVEIL });
    }

    static void HandleProc(AuraScript const&, ProcEventInfo const& eventInfo)
    {
        eventInfo.GetActor()->CastSpell(eventInfo.GetActor(), SPELL_SHAMAN_WINDVEIL, TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR);
    }

    void Register() override
    {
        OnProc += AuraProcFn(spell_sha_windveil::HandleProc);
    }
};

// 462767 - Arctic Snowstorm
// 36797 - AreatriggerId
struct areatrigger_sha_arctic_snowstorm : AreaTriggerAI
{
    using AreaTriggerAI::AreaTriggerAI;

    void OnUnitEnter(Unit* unit) override
    {
        if (Unit* caster = at->GetCaster())
        {
            if (unit->GetAura(SPELL_SHAMAN_FROST_SHOCK, caster->GetGUID()))
                return;

            if (caster->IsValidAttackTarget(unit))
                caster->CastSpell(unit, SPELL_SHAMAN_ARCTIC_SNOWSTORM_SLOW, CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR });
        }
    }

    void OnUnitExit(Unit* unit, AreaTriggerExitReason /*reason*/) override
    {
        unit->RemoveOwnedAura(SPELL_SHAMAN_ARCTIC_SNOWSTORM_SLOW, at->GetCasterGuid());
    }
};

// 192078 - Wind Rush Totem (Spell)
// 12676 - AreaTriggerId
struct areatrigger_sha_wind_rush_totem : AreaTriggerAI
{
    static constexpr uint32 REFRESH_TIME = 4500;

    using AreaTriggerAI::AreaTriggerAI;

    void OnUpdate(uint32 diff) override
    {
        _refreshTimer -= diff;
        if (_refreshTimer <= 0)
        {
            if (Unit* caster = at->GetCaster())
                for (ObjectGuid const& guid : at->GetInsideUnits())
                    if (Unit* unit = ObjectAccessor::GetUnit(*caster, guid))
                        CastSpeedBuff(caster, unit);

            _refreshTimer += REFRESH_TIME;
        }
    }

    void OnUnitEnter(Unit* unit) override
    {
        if (Unit* caster = at->GetCaster())
            CastSpeedBuff(caster, unit);
    }

    static void CastSpeedBuff(Unit* caster, Unit* unit)
    {
        if (!caster->IsValidAssistTarget(unit))
            return;

        caster->CastSpell(unit, SPELL_SHAMAN_WIND_RUSH, CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK });

        // Jet Stream 462817: Wind Rush Totem "now removes snares".
        Player const* shaman = caster->GetCharmerOrOwnerPlayerOrPlayerItself();
        if (shaman && shaman->HasAura(SPELL_SHAMAN_JET_STREAM))
            unit->RemoveMovementImpairingAuras(false);
    }

private:
    int32 _refreshTimer = REFRESH_TIME;
};

// Farseer and the Elemental summons: Call of the Ancestors (Ancestors copy the shaman's spells), Fury of the Storms
// (Stormkeeper summons a Storm Elemental) and Call of Fire (Ascendance summons a Fire Elemental).
enum ShamanSummonSpells
{
    SPELL_SHAMAN_CALL_OF_THE_ANCESTORS          = 443450,
    SPELL_SHAMAN_CALL_OF_THE_ANCESTORS_SUMMON   = 445624,
    SPELL_SHAMAN_ANCESTOR_LAVA_BURST            = 447419,
    SPELL_SHAMAN_ANCESTOR_CHAIN_LIGHTNING       = 447425,
    SPELL_SHAMAN_ANCESTOR_ELEMENTAL_BLAST       = 465717,
    SPELL_SHAMAN_ANCESTOR_CHAIN_HEAL            = 447433,
    SPELL_SHAMAN_ANCESTOR_HYDROBUBBLE           = 444490,
    SPELL_SHAMAN_CALL_OF_THE_ANCESTORS_BUFF     = 447244,
    SPELL_SHAMAN_MYSTIC_KNOWLEDGE_BUFF          = 1270453,
    SPELL_SHAMAN_ELEMENTAL_FURY                 = 60188,
    SPELL_SHAMAN_ANCIENT_FELLOWSHIP             = 443423,
    SPELL_SHAMAN_ROUTINE_COMMUNICATION          = 443445,
    SPELL_SHAMAN_FINAL_CALLING                  = 443446,
    SPELL_SHAMAN_OFFERING_FROM_BEYOND           = 443451,
    SPELL_SHAMAN_ANCESTRAL_SWIFTNESS            = 443454,
    SPELL_SHAMAN_NATURES_SWIFTNESS_TALENT       = 378081,
    SPELL_SHAMAN_FURY_OF_THE_STORMS             = 191717,
    SPELL_SHAMAN_CALL_OF_FIRE                   = 378255,
    SPELL_SHAMAN_PRIMAL_ELEMENTALIST            = 117013,
    SPELL_SHAMAN_SUMMON_PRIMAL_STORM_ELEMENTAL  = 157319,
    SPELL_SHAMAN_SUMMON_GREATER_STORM_ELEMENTAL = 157299,
    SPELL_SHAMAN_SUMMON_PRIMAL_FIRE_ELEMENTAL   = 118291,
    SPELL_SHAMAN_SUMMON_GREATER_FIRE_ELEMENTAL  = 188592,
    SPELL_SHAMAN_SUMMON_PRIMAL_EARTH_ELEMENTAL  = 118323,
    SPELL_SHAMAN_SUMMON_GREATER_EARTH_ELEMENTAL = 188616,
    SPELL_SHAMAN_PRIMORDIAL_BOND                = 1279819,
    SPELL_SHAMAN_PRIMORDIAL_BOND_HEALTH         = 381755,
    SPELL_SHAMAN_SPIRITWALKERS_GRACE            = 79206,
    SPELL_SHAMAN_SPIRITWALKERS_AEGIS_BUFF       = 378078,
    SPELL_SHAMAN_FIRE_ELEMENTAL_METEOR          = 117588,
    SPELL_SHAMAN_FIRE_ELEMENTAL_IMMOLATE        = 118297,
    SPELL_SHAMAN_FIRE_ELEMENTAL_FIRE_BLAST      = 57984,
    SPELL_SHAMAN_STORM_ELEMENTAL_STORMFURY      = 157375,
    SPELL_SHAMAN_STORM_ELEMENTAL_CALL_LIGHTNING = 157348,
    SPELL_SHAMAN_STORM_ELEMENTAL_WIND_GUST      = 157331,
    SPELL_SHAMAN_WIND_GUST_HASTE                = 263806,
};

enum ShamanSummonCreatures
{
    NPC_SHAMAN_ANCESTOR                         = 221177,
    NPC_SHAMAN_PRIMAL_FIRE_ELEMENTAL            = 61029,
    NPC_SHAMAN_GREATER_FIRE_ELEMENTAL           = 95061,
    NPC_SHAMAN_PRIMAL_STORM_ELEMENTAL           = 77942,
    NPC_SHAMAN_GREATER_STORM_ELEMENTAL          = 77936,
};

enum ShamanSummonData
{
    DATA_SHAMAN_SUMMON_TARGET                   = 1,
    DATA_SHAMAN_ANCESTOR_DEPARTED               = 2,
};

namespace ShamanSummons
{
// A summon fights with its summoner's spell power (SimulationCraft's `sp_from_sp`), times `spellPowerPct` percent.
void SyncSpellPower(Creature* summon, Unit* owner, float spellPowerPct)
{
    if (!summon->HasUnitTypeMask(UNIT_MASK_GUARDIAN))
        return;
    int32 const spellPower = owner->SpellBaseDamageBonusDone(SPELL_SCHOOL_MASK_MAGIC);
    static_cast<Guardian*>(summon)->SetBonusDamage(int32(spellPower * spellPowerPct / 100.0f));
}

float OwnerSpellCrit(Unit const* owner)
{
    if (Player const* player = owner->ToPlayer())
        return *player->m_activePlayerData->SpellCritPercentage;
    return 0.0f;
}

// A summon's critical strikes take the summoner's critical strike damage auras on top of the summon's own.
float OwnerCritDamageMod(Unit const* summon, SpellInfo const* spellInfo)
{
    TempSummon const* tempSummon = summon->ToTempSummon();
    Unit const* owner = tempSummon ? tempSummon->GetSummonerUnit() : nullptr;
    return owner ? owner->GetTotalAuraMultiplierByMiscMask(SPELL_AURA_MOD_CRIT_DAMAGE_BONUS, spellInfo->GetSchoolMask()) : 1.0f;
}

// The summoner's current enemy: the target the summon was last given, else the summoner's victim or selection once it fights: a
// summon starts no fight.
Unit* SummonerTarget(Creature* summon, Unit* owner, ObjectGuid given)
{
    auto valid = [&](Unit* unit) { return unit && unit->IsAlive() && owner->IsValidAttackTarget(unit) && unit->IsInMap(summon); };
    if (Unit* unit = ObjectAccessor::GetUnit(*summon, given); valid(unit))
        return unit;
    if (Unit* victim = owner->GetVictim(); valid(victim) && victim->IsInCombat())
        return victim;
    if (Player* player = owner->ToPlayer())
        if (Unit* selected = player->GetSelectedUnit(); valid(selected) && selected->IsInCombat())
            return selected;
    return nullptr;
}

// One `Combat summon <what>` event for a bot shaman's summon while `Bot.Debug.SpellHits` is on.
void SummonEvent(Unit* shaman, char const* what, uint32 spellId, int32 result)
{
    if (!sBotCombatMetrics->IsSpellHitsEnabled() || !shaman || !shaman->IsPlayer() || !shaman->ToPlayer()->GetSession()->IsBotSession())
        return;
    BotEvent("Combat", "summon", what).Bot(shaman->ToPlayer()).UInt("spell", spellId).Int("result", result).Emit();
}

// The shaman's Ancestors that have not departed.
std::list<TempSummon*> ActiveAncestors(Unit* shaman)
{
    std::list<TempSummon*> ancestors;
    shaman->GetAllMinionsByEntry(ancestors, NPC_SHAMAN_ANCESTOR);
    ancestors.remove_if([](TempSummon* ancestor) { return !ancestor->IsAlive() || (ancestor->IsAIEnabled() && ancestor->AI()->GetData(DATA_SHAMAN_ANCESTOR_DEPARTED)); });
    return ancestors;
}

// Call of the Ancestors 447244 on the shaman: one stack per active Ancestor, until the last one departs.
void SyncAncestorBuff(Unit* shaman)
{
    std::list<TempSummon*> const ancestors = ActiveAncestors(shaman);
    if (ancestors.empty())
    {
        shaman->RemoveAurasDueToSpell(SPELL_SHAMAN_CALL_OF_THE_ANCESTORS_BUFF);
        return;
    }
    Milliseconds left = 0ms;
    for (TempSummon const* ancestor : ancestors)
        left = std::max(left, ancestor->GetTimer());
    if (!shaman->HasAura(SPELL_SHAMAN_CALL_OF_THE_ANCESTORS_BUFF))
        shaman->CastSpell(shaman, SPELL_SHAMAN_CALL_OF_THE_ANCESTORS_BUFF, CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK });
    if (Aura* buff = shaman->GetAura(SPELL_SHAMAN_CALL_OF_THE_ANCESTORS_BUFF))
    {
        buff->SetStackAmount(uint8(std::min<size_t>(ancestors.size(), std::max<uint32>(buff->GetSpellInfo()->StackAmount, 1))));
        buff->SetMaxDuration(int32(left.count()));
        buff->SetDuration(int32(left.count()));
    }
}

// Calls an Ancestor (Call of the Ancestors) to the shaman, for `duration` when the caller names one; Offering from Beyond
// shortens Stormkeeper's cooldown, for Restoration Riptide's recharge.
void SummonAncestor(Unit* shaman, Spell* triggeringSpell, Milliseconds duration = 0ms)
{
    if (!shaman->HasAura(SPELL_SHAMAN_CALL_OF_THE_ANCESTORS))
        return;

    SummonEvent(shaman, "ancestor_called", triggeringSpell ? triggeringSpell->GetSpellInfo()->Id : 0, int32(duration.count()));

    std::list<TempSummon*> const before = ActiveAncestors(shaman);
    shaman->CastSpell(shaman, SPELL_SHAMAN_CALL_OF_THE_ANCESTORS_SUMMON, CastSpellExtraArgsInit{
        .TriggerFlags = TRIGGERED_FULL_MASK,
        .TriggeringSpell = triggeringSpell
    });
    if (duration > 0ms)
        for (TempSummon* ancestor : ActiveAncestors(shaman))
            if (std::ranges::find(before, ancestor) == before.end())
                ancestor->ModifyTimer(duration - ancestor->GetTimer());
    SyncAncestorBuff(shaman);

    Player const* player = shaman->ToPlayer();
    if (player && player->GetPrimarySpecialization() == ChrSpecialization::ShamanRestoration)
    {
        if (AuraEffect const* offering = shaman->GetAuraEffect(SPELL_SHAMAN_OFFERING_FROM_BEYOND, EFFECT_1))
            if (SpellInfo const* riptide = sSpellMgr->GetSpellInfo(SPELL_SHAMAN_RIPTIDE_HEAL, shaman->GetMap()->GetDifficultyID()))
                shaman->GetSpellHistory()->ModifyChargeRecoveryTime(riptide->ChargeCategoryId, Milliseconds(offering->GetAmountAsInt()));
    }
    else if (AuraEffect const* offering = shaman->GetAuraEffect(SPELL_SHAMAN_OFFERING_FROM_BEYOND, EFFECT_0))
        shaman->GetSpellHistory()->ModifyCooldown(SPELL_SHAMAN_STORMKEEPER, Milliseconds(offering->GetAmountAsInt()));
}

// An injured ally of the shaman's group within 40 yd and in sight of the Ancestor.
Unit* InjuredAllyNear(Unit* ancestor, Unit* shaman)
{
    std::vector<Unit*> injured;
    for (Unit* member : ShamanGroupMembers(shaman))
        if (!member->IsFullHealth() && member->IsWithinDist(ancestor, 40.0f) && ancestor->IsWithinLOSInMap(member))
            injured.push_back(member);
    return injured.empty() ? nullptr : Trinity::Containers::SelectRandomContainerElement(injured);
}

// Every active Ancestor casts `spellId` at `target`.
void AncestorsCast(Unit* shaman, uint32 spellId, Unit* target)
{
    for (TempSummon* ancestor : ActiveAncestors(shaman))
    {
        if (!ancestor->IsInMap(target))
            continue;
        if (ancestor->IsAIEnabled())
            ancestor->AI()->SetGUID(target->GetGUID(), DATA_SHAMAN_SUMMON_TARGET);
        SyncSpellPower(ancestor, shaman, 100.0f);
        ancestor->CastSpell(target, spellId, CastSpellExtraArgs(TRIGGERED_FULL_MASK)
            .AddSpellMod(SPELLVALUE_CRIT_CHANCE, spellId == SPELL_SHAMAN_ANCESTOR_LAVA_BURST ? 100.0 : double(OwnerSpellCrit(shaman))));
    }
}

// Every active Ancestor casts the heal `spellId`: Chain Heal starts at an injured ally the Ancestor picks, the single heals
// land on `target`, the ally the shaman healed.
void AncestorsHeal(Unit* shaman, uint32 spellId, Unit* target)
{
    for (TempSummon* ancestor : ActiveAncestors(shaman))
    {
        Unit* ally = spellId == SPELL_SHAMAN_ANCESTOR_CHAIN_HEAL ? InjuredAllyNear(ancestor, shaman) : target;
        if (!ally)
            ally = shaman;
        if (!ally->IsAlive() || !ancestor->IsInMap(ally))
            continue;
        SyncSpellPower(ancestor, shaman, 100.0f);
        SpellCastResult const result = ancestor->CastSpell(ally, spellId, CastSpellExtraArgs(TRIGGERED_FULL_MASK)
            .AddSpellMod(SPELLVALUE_CRIT_CHANCE, double(OwnerSpellCrit(shaman))));
        SummonEvent(shaman, "ancestor_heal", spellId, int32(result));
    }
}
}

// 8042 - Earth Shock, 51505 - Lava Burst, 117014 - Elemental Blast, 188196 - Lightning Bolt, 188389 - Flame Shock,
// 196840 - Frost Shock: each active Ancestor casts Lava Burst at the target.
// 61882 / 462620 - Earthquake, 114050 - Ascendance, 188443 - Chain Lightning: each active Ancestor casts Chain Lightning.
// Routine Communication: Lightning Bolt, Lava Burst, Flame Shock, Voltaic Blaze and Chain Lightning call an Ancestor at
// its Elemental chance (effect 1).
class spell_sha_call_of_the_ancestors_trigger : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_CALL_OF_THE_ANCESTORS_SUMMON, SPELL_SHAMAN_ANCESTOR_LAVA_BURST, SPELL_SHAMAN_ANCESTOR_CHAIN_LIGHTNING })
            && ValidateSpellEffect({ { SPELL_SHAMAN_ROUTINE_COMMUNICATION, EFFECT_1 } });
    }

    bool Load() override
    {
        return GetCaster()->IsPlayer() && GetCaster()->HasAura(SPELL_SHAMAN_CALL_OF_THE_ANCESTORS);
    }

    void HandleAfterCast() const
    {
        Unit* caster = GetCaster();
        Unit* target = GetExplTargetUnit();
        if (!target || !caster->IsValidAttackTarget(target))
            target = caster->GetVictim();
        if (!target && caster->IsPlayer())
            target = caster->ToPlayer()->GetSelectedUnit();

        if (target && caster->IsValidAttackTarget(target))
        {
            uint32 ancestorSpell = 0;
            switch (GetSpellInfo()->Id)
            {
                case 61882: case 462620: case 114050: case 188443:
                    ancestorSpell = SPELL_SHAMAN_ANCESTOR_CHAIN_LIGHTNING;
                    break;
                case 8042: case 51505: case 117014: case 188196: case 188389: case 196840:
                    ancestorSpell = SPELL_SHAMAN_ANCESTOR_LAVA_BURST;
                    break;
                default:
                    break;
            }
            if (ancestorSpell)
                ShamanSummons::AncestorsCast(caster, ancestorSpell, target);
        }

        switch (GetSpellInfo()->Id)
        {
            case 51505: case 188196: case 188389: case 188443: case 470057:
                if (AuraEffect const* routine = caster->GetAuraEffect(SPELL_SHAMAN_ROUTINE_COMMUNICATION, EFFECT_1))
                    if (roll_chance(routine->GetAmount()))
                        ShamanSummons::SummonAncestor(caster, GetSpell());
                break;
            default:
                break;
        }
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_sha_call_of_the_ancestors_trigger::HandleAfterCast);
    }
};

// 191634 - Stormkeeper: calls an Ancestor (Call of the Ancestors) and, with Fury of the Storms, summons a Storm
// Elemental (Primal with Primal Elementalist).
class spell_sha_stormkeeper_summons : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_SUMMON_PRIMAL_STORM_ELEMENTAL, SPELL_SHAMAN_SUMMON_GREATER_STORM_ELEMENTAL,
            SPELL_SHAMAN_CALL_OF_THE_ANCESTORS_SUMMON });
    }

    void HandleAfterCast() const
    {
        Unit* caster = GetCaster();
        if (caster->HasAura(SPELL_SHAMAN_FURY_OF_THE_STORMS))
            caster->CastSpell(caster, caster->HasAura(SPELL_SHAMAN_PRIMAL_ELEMENTALIST)
                ? SPELL_SHAMAN_SUMMON_PRIMAL_STORM_ELEMENTAL : SPELL_SHAMAN_SUMMON_GREATER_STORM_ELEMENTAL, CastSpellExtraArgsInit{
                    .TriggerFlags = TRIGGERED_FULL_MASK,
                    .TriggeringSpell = GetSpell()
                });

        ShamanSummons::SummonAncestor(caster, GetSpell());
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_sha_stormkeeper_summons::HandleAfterCast);
    }
};

// 191634 - Stormkeeper: the buff starts with effect 4's count of stacks; the spell_proc row spends one per Lightning Bolt
// or Chain Lightning its modifiers made instant.
class spell_sha_stormkeeper_stacks : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_4 } });
    }

    void SetStacks(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/) const
    {
        int32 const stacks = GetSpellInfo()->GetEffect(EFFECT_4).CalcValueAsInt(GetCaster());
        if (stacks > 1)
            GetAura()->SetStackAmount(uint8(std::min<int32>(stacks, GetSpellInfo()->StackAmount ? GetSpellInfo()->StackAmount : stacks)));
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_sha_stormkeeper_stacks::SetStacks, EFFECT_0, SPELL_AURA_ADD_PCT_MODIFIER, AURA_EFFECT_HANDLE_REAL);
    }
};

// 114050 - Ascendance (Elemental): with Call of Fire, summons a Fire Elemental (Primal with Primal Elementalist).
class spell_sha_ascendance_call_of_fire : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_SUMMON_PRIMAL_FIRE_ELEMENTAL, SPELL_SHAMAN_SUMMON_GREATER_FIRE_ELEMENTAL });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_SHAMAN_CALL_OF_FIRE);
    }

    void HandleAfterCast() const
    {
        Unit* caster = GetCaster();
        caster->CastSpell(caster, caster->HasAura(SPELL_SHAMAN_PRIMAL_ELEMENTALIST)
            ? SPELL_SHAMAN_SUMMON_PRIMAL_FIRE_ELEMENTAL : SPELL_SHAMAN_SUMMON_GREATER_FIRE_ELEMENTAL, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_FULL_MASK,
                .TriggeringSpell = GetSpell()
            });
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_sha_ascendance_call_of_fire::HandleAfterCast);
    }
};

// 198103 - Earth Elemental: summons the Earth Elemental (Primal with Primal Elementalist); with Primordial Bond the shaman's maximum
// health is raised for as long as it lasts.
class spell_sha_earth_elemental : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_SUMMON_PRIMAL_EARTH_ELEMENTAL, SPELL_SHAMAN_SUMMON_GREATER_EARTH_ELEMENTAL,
            SPELL_SHAMAN_PRIMORDIAL_BOND_HEALTH });
    }

    void HandleAfterCast() const
    {
        Unit* caster = GetCaster();
        CastSpellExtraArgs const args = CastSpellExtraArgs(TRIGGERED_FULL_MASK).SetTriggeringSpell(GetSpell());
        caster->CastSpell(caster, caster->HasAura(SPELL_SHAMAN_PRIMAL_ELEMENTALIST)
            ? SPELL_SHAMAN_SUMMON_PRIMAL_EARTH_ELEMENTAL : SPELL_SHAMAN_SUMMON_GREATER_EARTH_ELEMENTAL, args);
        if (caster->HasAura(SPELL_SHAMAN_PRIMORDIAL_BOND))
            caster->CastSpell(caster, SPELL_SHAMAN_PRIMORDIAL_BOND_HEALTH, args);
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_sha_earth_elemental::HandleAfterCast);
    }
};

// 198103 - Earth Elemental
class spell_sha_earth_elemental_aura : public AuraScript
{
    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/) const
    {
        GetTarget()->RemoveAurasDueToSpell(SPELL_SHAMAN_PRIMORDIAL_BOND_HEALTH);
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_sha_earth_elemental_aura::HandleRemove, EFFECT_1, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 443425 - Spiritwalker's Momentum: a cast of a spell with a cast time lengthens Spiritwalker's Grace and Spiritwalker's Aegis by effect
// 0's milliseconds, up to effect 1's in all.
class spell_sha_spiritwalkers_momentum : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_SPIRITWALKERS_GRACE, SPELL_SHAMAN_SPIRITWALKERS_AEGIS_BUFF })
            && ValidateSpellEffect({ { spellInfo->Id, EFFECT_1 } });
    }

    static bool CheckProc(spell_sha_spiritwalkers_momentum const& /*script*/, ProcEventInfo const& eventInfo)
    {
        return eventInfo.GetSpellInfo() && eventInfo.GetSpellInfo()->CalcCastTime() > 0;
    }

    void HandleProc(ProcEventInfo const& /*eventInfo*/) const
    {
        AuraEffect const* step = GetEffect(EFFECT_0);
        AuraEffect const* most = GetEffect(EFFECT_1);
        if (!step || !most)
            return;
        for (uint32 spellId : { SPELL_SHAMAN_SPIRITWALKERS_GRACE, SPELL_SHAMAN_SPIRITWALKERS_AEGIS_BUFF })
        {
            Aura* buff = GetTarget()->GetAura(spellId);
            if (!buff)
                continue;
            int32 const longer = std::min(step->GetAmountAsInt(), buff->CalcMaxDuration() + most->GetAmountAsInt() - buff->GetMaxDuration());
            if (longer <= 0)
                continue;
            buff->SetMaxDuration(buff->GetMaxDuration() + longer);
            buff->SetDuration(buff->GetDuration() + longer);
        }
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_sha_spiritwalkers_momentum::CheckProc);
        OnProc += AuraProcFn(spell_sha_spiritwalkers_momentum::HandleProc);
    }
};

// 443454 - Ancestral Swiftness: when the shaman knows Nature's Swiftness, it calls an Ancestor.
class spell_sha_ancestral_swiftness_ancestor : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_CALL_OF_THE_ANCESTORS_SUMMON });
    }

    void HandleAfterCast() const
    {
        if (GetCaster()->HasSpell(SPELL_SHAMAN_NATURES_SWIFTNESS_TALENT))
            ShamanSummons::SummonAncestor(GetCaster(), GetSpell());
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_sha_ancestral_swiftness_ancestor::HandleAfterCast);
    }
};

// 73685 - Unleash Life: calls an Ancestor for Call of the Ancestors' effect 0 in seconds. The new Ancestor copies the cast that
// called it.
// 61295 - Riptide: Routine Communication calls an Ancestor at effect 0's chance.
// 61295 - Riptide, 73685 - Unleash Life, 77472 - Healing Wave, 1064 - Chain Heal, 73920 - Healing Rain, 5394 - Healing Stream
// Totem, 1267068 - Stormstream Totem, 108280 - Healing Tide Totem (Restoration): each active Ancestor casts the similar heal.
class spell_sha_ancestors_heal : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_CALL_OF_THE_ANCESTORS_SUMMON, SPELL_SHAMAN_CALL_OF_THE_ANCESTORS_BUFF, SPELL_SHAMAN_ANCESTOR_CHAIN_HEAL })
            && ValidateSpellEffect({ { SPELL_SHAMAN_CALL_OF_THE_ANCESTORS, EFFECT_0 }, { SPELL_SHAMAN_ROUTINE_COMMUNICATION, EFFECT_0 } });
    }

    bool Load() override
    {
        Player const* player = GetCaster()->ToPlayer();
        return player && player->GetPrimarySpecialization() == ChrSpecialization::ShamanRestoration && !GetSpell()->IsTriggered()
            && player->HasAura(SPELL_SHAMAN_CALL_OF_THE_ANCESTORS);
    }

    void HandleAfterCast() const
    {
        Unit* shaman = GetCaster();
        uint32 const spellId = GetSpellInfo()->Id;
        if (spellId == ShamanHealRules::UnleashLife)
            if (AuraEffect const* call = shaman->GetAuraEffect(SPELL_SHAMAN_CALL_OF_THE_ANCESTORS, EFFECT_0))
                ShamanSummons::SummonAncestor(shaman, GetSpell(), Seconds(call->GetAmountAsInt()));

        Unit* target = GetExplTargetUnit();
        if (uint32 const copy = ShamanHealRules::AncestorHeal(spellId))
            ShamanSummons::AncestorsHeal(shaman, copy, target ? target : shaman);

        if (spellId == SPELL_SHAMAN_RIPTIDE_HEAL)
            if (AuraEffect const* routine = shaman->GetAuraEffect(SPELL_SHAMAN_ROUTINE_COMMUNICATION, EFFECT_0))
                if (roll_chance(routine->GetAmount()))
                    ShamanSummons::SummonAncestor(shaman, GetSpell());
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_sha_ancestors_heal::HandleAfterCast);
    }
};

// 378081 - Nature's Swiftness, 443454 - Ancestral Swiftness
// Mystic Knowledge 1270450 (Restoration): the cast quickens Riptide's recharge with 1270453.
class spell_sha_mystic_knowledge : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_MYSTIC_KNOWLEDGE_BUFF });
    }

    bool Load() override
    {
        Player const* player = GetCaster()->ToPlayer();
        return player && player->GetPrimarySpecialization() == ChrSpecialization::ShamanRestoration && player->HasAura(SPELL_SHAMAN_MYSTIC_KNOWLEDGE);
    }

    void HandleAfterCast() const
    {
        GetCaster()->CastSpell(GetCaster(), SPELL_SHAMAN_MYSTIC_KNOWLEDGE_BUFF, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringSpell = GetSpell()
        });
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_sha_mystic_knowledge::HandleAfterCast);
    }
};

// 444490 - Hydrobubble: the absorb decays evenly to nothing over the bubble's duration, one step per period of effect 1.
class spell_sha_hydrobubble : public AuraScript
{
    void Decay(AuraEffect const* aurEff)
    {
        AuraEffect* absorb = GetEffect(EFFECT_0);
        if (!absorb || GetMaxDuration() <= 0)
            return;
        if (_step <= 0.0)
            _step = double(absorb->GetAmount()) * aurEff->GetPeriod() / GetMaxDuration();
        absorb->SetAmount(ShamanHealRules::DecayedAbsorb(double(absorb->GetAmount()), _step));
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_sha_hydrobubble::Decay, EFFECT_1, SPELL_AURA_PERIODIC_DUMMY);
    }

    double _step = 0.0;
};

// 454009 - Tempest (Elemental): a cast that spends Maelstrom rolls the Tempest upgrade once per Maelstrom spent. A
// triggered copy (Fusion of Elements' Elemental Blast) carries the spell's cost without paying it and rolls nothing.
class spell_sha_tempest_maelstrom_spent : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_TEMPEST_OVERRIDE });
    }

    bool CheckProc(ProcEventInfo& eventInfo) const
    {
        Spell const* procSpell = eventInfo.GetProcSpell();
        if (!procSpell || procSpell->IsTriggered())
            return false;

        Optional<int32> cost = procSpell->GetPowerTypeCostAmount(POWER_MAELSTROM);
        return cost && *cost > 0;
    }

    void HandleProc(AuraEffect const* /*aurEff*/, ProcEventInfo& eventInfo) const
    {
        Spell const* procSpell = eventInfo.GetProcSpell();
        RollTempestUpgrade(GetTarget(), procSpell->GetPowerTypeCostAmount(POWER_MAELSTROM).value_or(0), EFFECT_0, procSpell);
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_sha_tempest_maelstrom_spent::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_sha_tempest_maelstrom_spent::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 452201 - Tempest: the cast spends one stack of the Lightning Bolt override (454015) that made it available.
class spell_sha_tempest_consume_override : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_TEMPEST_OVERRIDE });
    }

    void HandleAfterCast() const
    {
        if (Aura* tempest = GetCaster()->GetAura(SPELL_SHAMAN_TEMPEST_OVERRIDE))
            tempest->ModStackAmount(-1);
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_sha_tempest_consume_override::HandleAfterCast);
    }
};

// Marks the second Chain Lightning of an Arc Discharge.
struct ArcDischargeCopy { };

// 452201 - Tempest, 188443 - Chain Lightning
// Arc Discharge 455096 (Enhancement): a Tempest empowers the next Chain Lightning (470532), which is cast a second time a moment later;
// both casts carry the empowerment, and the second one spends no Maelstrom Weapon.
class spell_sha_arc_discharge : public SpellScript
{
    static constexpr Milliseconds CopyDelay = 330ms;    // combat logs show the second cast this long after the first

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_ARC_DISCHARGE_BUFF, SPELL_SHAMAN_CHAIN_LIGHTNING, SPELL_SHAMAN_TEMPEST });
    }

    bool Load() override
    {
        Player const* shaman = GetCaster()->ToPlayer();
        return shaman && shaman->GetPrimarySpecialization() == ChrSpecialization::ShamanEnhancement && shaman->HasAura(SPELL_SHAMAN_ARC_DISCHARGE);
    }

    void HandleAfterCast() const
    {
        Unit* shaman = GetCaster();
        if (GetSpellInfo()->Id == SPELL_SHAMAN_TEMPEST)
        {
            shaman->CastSpell(shaman, SPELL_SHAMAN_ARC_DISCHARGE_BUFF, CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK });
            return;
        }

        Aura* empowerment = shaman->GetAura(SPELL_SHAMAN_ARC_DISCHARGE_BUFF);
        if (std::any_cast<ArcDischargeCopy>(&GetSpell()->m_customArg))
        {
            if (empowerment)
                empowerment->ModStackAmount(-1);
            return;
        }

        Unit* target = GetExplTargetUnit();
        if (!empowerment || !target)
            return;

        shaman->m_Events.AddEventAtOffset([shaman, targetGuid = target->GetGUID()]()
        {
            Unit* struck = ObjectAccessor::GetUnit(*shaman, targetGuid);
            if (struck && struck->IsAlive() && shaman->IsAlive())
                shaman->CastSpell(struck, SPELL_SHAMAN_CHAIN_LIGHTNING, CastSpellExtraArgsInit{
                    .TriggerFlags = TRIGGERED_FULL_MASK,
                    .CustomArg = ArcDischargeCopy{}
                });
            else if (Aura* unused = shaman->GetAura(SPELL_SHAMAN_ARC_DISCHARGE_BUFF))
                unused->ModStackAmount(-1);
        }, CopyDelay);
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_sha_arc_discharge::HandleAfterCast);
    }
};

// 455123 - Conductive Energy (Enhancement): the shaman's Lightning Rods 197209
// The damage of a Lightning Bolt, Chain Lightning, Ride the Lightning or Tempest is gathered over the cast's hits; every enemy that
// carried the shaman's Lightning Rod before the cast then takes a share of the sum, and the cast's own new rod follows.
class spell_sha_conductive_energy : public AuraScript
{
    static constexpr Milliseconds GatherTime = 100ms;

    void Register() override { }

    void Flush()
    {
        _scheduled = false;
        Unit* shaman = GetUnitOwner();
        // effect 1's percent, as the shaman's specialization changes it: 10, less 2 by Enhancement Shaman 137041 effect 11
        int32 const damage = SpellDamageRules::Share(_damage, float(GetSpellInfo()->GetEffect(EFFECT_1).CalcValue(shaman)));
        _damage = 0;

        std::erase_if(_rods, [&](ObjectGuid const& guid)
        {
            Unit* rod = ObjectAccessor::GetUnit(*shaman, guid);
            if (!rod || !rod->IsAlive() || !rod->HasAura(SPELL_SHAMAN_LIGHTNING_ROD_DEBUFF, shaman->GetGUID()))
                return true;
            if (damage > 0)
                shaman->CastSpell(rod, SPELL_SHAMAN_LIGHTNING_ROD_DAMAGE, CastSpellExtraArgsInit{
                    .TriggerFlags = TRIGGERED_FULL_MASK,
                    .CustomArg = ShamanDamageShare{ .Damage = damage }
                });
            return false;
        });

        for (ObjectGuid const& guid : std::exchange(_newRods, {}))
            if (Unit* rod = ObjectAccessor::GetUnit(*shaman, guid); rod && rod->IsAlive())
            {
                shaman->CastSpell(rod, SPELL_SHAMAN_LIGHTNING_ROD_DEBUFF, CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK });
                if (std::ranges::find(_rods, guid) == _rods.end())
                    _rods.push_back(guid);
            }
    }

    void Schedule()
    {
        if (std::exchange(_scheduled, true))
            return;
        Unit* shaman = GetUnitOwner();
        shaman->m_Events.AddEventAtOffset([shaman]()
        {
            if (Aura* conductiveEnergy = shaman->GetAura(SPELL_SHAMAN_CONDUCTIVE_ENERGY))
                if (spell_sha_conductive_energy* script = conductiveEnergy->GetScript<spell_sha_conductive_energy>())
                    script->Flush();
        }, GatherTime);
    }

public:
    void Gather(int32 damage)
    {
        _damage += damage;
        Schedule();
    }

    void AddRod(Unit const* target)
    {
        _newRods.push_back(target->GetGUID());
        Schedule();
    }

private:
    int64 _damage = 0;
    bool _scheduled = false;
    std::vector<ObjectGuid> _rods;
    std::vector<ObjectGuid> _newRods;
};

// 188196 - Lightning Bolt, 188443 - Chain Lightning, 211094 - Chain Lightning (Ride the Lightning), 452201 - Tempest
// The cast makes one Lightning Rod: the first enemy it strikes that is none, else the first one struck. Tempest takes its target.
class spell_sha_conductive_energy_trigger : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_CONDUCTIVE_ENERGY, SPELL_SHAMAN_LIGHTNING_ROD_DEBUFF, SPELL_SHAMAN_LIGHTNING_ROD_DAMAGE });
    }

    bool Load() override
    {
        Player const* shaman = GetCaster()->ToPlayer();
        return shaman && shaman->GetPrimarySpecialization() == ChrSpecialization::ShamanEnhancement && shaman->HasAura(SPELL_SHAMAN_CONDUCTIVE_ENERGY);
    }

    void HandleAfterHit()
    {
        Unit* shaman = GetCaster();
        Unit* target = GetHitUnit();
        Aura* conductiveEnergy = shaman->GetAura(SPELL_SHAMAN_CONDUCTIVE_ENERGY);
        spell_sha_conductive_energy* rods = conductiveEnergy ? conductiveEnergy->GetScript<spell_sha_conductive_energy>() : nullptr;
        if (!rods || !target || target == shaman)
            return;

        rods->Gather(GetHitDamage());

        if (_rodMade)
            return;
        bool const isRod = target->HasAura(SPELL_SHAMAN_LIGHTNING_ROD_DEBUFF, shaman->GetGUID());
        bool const chains = GetSpellInfo()->Id == SPELL_SHAMAN_CHAIN_LIGHTNING || GetSpellInfo()->Id == SPELL_SHAMAN_RIDE_THE_LIGHTNING_CHAIN;
        ++_struck;
        if (!chains)
        {
            if (target != GetExplTargetUnit())
                return;
        }
        else if (isRod)
        {
            if (_struck == 1)
                _first = target->GetGUID();
            if (_struck < GetUnitTargetCountForEffect(EFFECT_0))
                return;
            if (Unit* first = ObjectAccessor::GetUnit(*shaman, _first))
                target = first;
        }

        _rodMade = true;
        rods->AddRod(target);
    }

    void Register() override
    {
        AfterHit += SpellHitFn(spell_sha_conductive_energy_trigger::HandleAfterHit);
    }

    ObjectGuid _first;
    int64 _struck = 0;
    bool _rodMade = false;
};

// 452201 - Tempest, 463351 - Tempest (Elemental Overload): the enemies around the target take effect 1 percent of its damage,
// as the shaman's specialization changes it (65, and 56 for Enhancement by 137041 effects 16 and 26)
class spell_sha_tempest_secondary_targets : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_1 } });
    }

    void CalculateDamage(SpellEffectInfo const& /*spellEffectInfo*/, Unit const* victim, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
    {
        pctMod *= SpellDamageRules::SecondaryTargetMultiplier(victim == GetExplTargetUnit(), float(GetEffectInfo(EFFECT_1).CalcValue(GetCaster())));
    }

    void Register() override
    {
        CalcDamage += SpellCalcDamageFn(spell_sha_tempest_secondary_targets::CalculateDamage);
    }
};

// 197568 - Lightning Rod: the share it was cast with, never a critical strike
class spell_sha_lightning_rod_damage : public SpellScript
{
    void SetShare(SpellEffIndex /*effIndex*/)
    {
        if (ShamanDamageShare const* share = std::any_cast<ShamanDamageShare>(&GetSpell()->m_customArg))
            SetHitDamage(share->Damage);
    }

    void CalcCritChance(Unit const* /*victim*/, float& chance) const
    {
        chance = 0.0f;
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_sha_lightning_rod_damage::SetShare, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
        OnCalcCritChance += SpellOnCalcCritChanceFn(spell_sha_lightning_rod_damage::CalcCritChance);
    }
};

// 17364 - Stormstrike, 115356 - Windstrike, 60103 - Lava Lash
// A cast that Lightning Strikes 384451 empowers gives effect 0's reward, one Maelstrom Weapon, and uses the buff up once its hits are out.
class spell_sha_lightning_strikes_spend : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_LIGHTNING_STRIKES_BUFF }) && spell_sha_maelstrom_weapon_base::Validate();
    }

    void HandleAfterCast() const
    {
        Unit* shaman = GetCaster();
        if (!shaman->HasAura(SPELL_SHAMAN_LIGHTNING_STRIKES_BUFF))
            return;
        spell_sha_maelstrom_weapon_base::GenerateMaelstromWeapon(shaman, 1);
        shaman->m_Events.AddEventAtOffset([shaman]()
        {
            if (Aura* empowered = shaman->GetAura(SPELL_SHAMAN_LIGHTNING_STRIKES_BUFF))
                empowered->ModStackAmount(-1);
        }, 400ms);
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_sha_lightning_strikes_spend::HandleAfterCast);
    }
};

// 1251026 - Overcharge: effect 1's percent of the critical strike chance is effect 0's Nature critical strike damage
class spell_sha_overcharge : public AuraScript
{
    void HandlePeriodic(AuraEffect const* aurEff)
    {
        Player const* shaman = GetTarget()->ToPlayer();
        AuraEffect* criticalDamage = GetEffect(EFFECT_0);
        if (!shaman || !criticalDamage)
            return;

        int32 const amount = int32(CalculatePct(*shaman->m_activePlayerData->SpellCritPercentage, aurEff->GetAmountAsInt()));
        if (criticalDamage->GetAmountAsInt() != amount)
            criticalDamage->ChangeAmount(amount);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_sha_overcharge::HandlePeriodic, EFFECT_1, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 260734 - Master of the Elements: the next Lightning Bolt, Chain Lightning, Earth Shock, Elemental Blast,
// Icefury or Tempest deals effect 0's percent more (the talent's label modifier sets the amount); the spell_proc row
// spends its one charge on the cast it modified. An Earthquake takes it for all of its ticks (spell_sha_earthquake).
class spell_sha_master_of_the_elements_buff : public AuraScript
{
    void CalcDamageMod(AuraEffect const* aurEff, SpellModifier*& spellMod) const
    {
        if (!spellMod)
            spellMod = new SpellPctModifierByClassMask(SpellModOp::HealingAndDamage, GetId(), GetAura(),
                { 0x01100003, 0x00000000, 0x00000000, 0x00000800 });
        static_cast<SpellPctModifierByClassMask*>(spellMod)->value = aurEff->GetAmount();
    }

    void Register() override
    {
        DoEffectCalcSpellMod += AuraEffectCalcSpellModFn(spell_sha_master_of_the_elements_buff::CalcDamageMod, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// The Lava Burst an Ascendance (Elemental) cast releases deals this percent of a Lava Burst's damage.
struct AscendanceLavaBurstArg
{
    float DamagePct = 100.0f;
};

// 114050 - Ascendance (Elemental): the shaman transforms into a Flame Ascendant (1219480) and instantly casts a Flame Shock
// and a Lava Burst at 1219480's effect 9 percent effectiveness at up to its effect 6 count of enemies near the shaman, the
// spell's target first.
class spell_sha_ascendance_elemental : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_SHAMAN_ASCENDANCE_ELEMENTAL_AURA, EFFECT_9 }, { SPELL_SHAMAN_LAVA_BURST, EFFECT_1 } })
            && ValidateSpellInfo({ SPELL_SHAMAN_FLAME_SHOCK, SPELL_SHAMAN_LAVA_BURST_DAMAGE });
    }

    void HandleAfterCast() const
    {
        Unit* caster = GetCaster();
        caster->CastSpell(caster, SPELL_SHAMAN_ASCENDANCE_ELEMENTAL_AURA, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringSpell = GetSpell()
        });

        SpellInfo const* ascendance = sSpellMgr->AssertSpellInfo(SPELL_SHAMAN_ASCENDANCE_ELEMENTAL_AURA, DIFFICULTY_NONE);
        int32 const maxTargets = ascendance->GetEffect(EFFECT_6).CalcValue(caster);
        float const lavaBurstPct = float(ascendance->GetEffect(EFFECT_9).CalcValue(caster));
        SpellInfo const* lavaBurst = sSpellMgr->AssertSpellInfo(SPELL_SHAMAN_LAVA_BURST, DIFFICULTY_NONE);
        float const range = lavaBurst->GetMaxRange(false, caster);

        std::vector<WorldObject*> targets;
        Trinity::WorldObjectSpellAreaTargetCheck check({ .Max = range }, caster, caster, caster, lavaBurst,
            TARGET_CHECK_ENEMY, nullptr, TARGET_OBJECT_TYPE_UNIT, Trinity::WorldObjectSpellAreaTargetSearchReason::Area);
        Trinity::WorldObjectListSearcher searcher(caster, targets, check, GRID_MAP_TYPE_MASK_CREATURE | GRID_MAP_TYPE_MASK_PLAYER);
        Cell::VisitAllObjects(caster, searcher, range + EXTRA_CELL_SEARCH_RADIUS);

        Unit* primary = GetExplTargetUnit();
        std::erase_if(targets, [&](WorldObject const* target)
        {
            Unit const* unit = target->ToUnit();
            return !unit || unit == primary || !unit->IsInCombat() || !caster->IsWithinLOSInMap(unit);
        });
        std::ranges::sort(targets, {}, [caster](WorldObject const* target) { return caster->GetExactDist2dSq(target); });
        if (primary && caster->IsValidAttackTarget(primary))
            targets.insert(targets.begin(), primary);
        if (int32(targets.size()) > maxTargets)
            targets.resize(std::max<int32>(0, maxTargets));

        for (WorldObject* target : targets)
        {
            Unit* unit = target->ToUnit();
            caster->CastSpell(unit, SPELL_SHAMAN_FLAME_SHOCK, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_FULL_MASK,
                .TriggeringSpell = GetSpell(),
                .CustomArg = ShamanAppliedFlameShock{}
            });
            caster->CastSpell(unit, SPELL_SHAMAN_LAVA_BURST_DAMAGE, CastSpellExtraArgs()
                .SetTriggerFlags(TRIGGERED_FULL_MASK)
                .SetTriggeringSpell(GetSpell())
                .SetCustomArg(AscendanceLavaBurstArg{ .DamagePct = lavaBurstPct }));
            ShamanElementalOverload::EnergizeLavaBurst(caster, lavaBurst->GetEffect(EFFECT_1).CalcValueAsInt(caster));
            ShamanElementalOverload::LavaBurst(caster, unit, AscendanceLavaBurstArg{ .DamagePct = lavaBurstPct });
        }
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_sha_ascendance_elemental::HandleAfterCast);
    }
};

// 285452 - Lava Burst damage, 285466 - Lava Burst Overload damage: the one an Ascendance cast releases deals its reduced percent, the one Purging Flames fires
// at another Flame Shocked enemy its effectiveness.
class spell_sha_ascendance_lava_burst_damage : public SpellScript
{
    void ScaleDamage(SpellEffectInfo const& /*spellEffectInfo*/, Unit const* /*victim*/, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
    {
        if (AscendanceLavaBurstArg const* arg = std::any_cast<AscendanceLavaBurstArg>(&GetSpell()->m_customArg))
            pctMod *= arg->DamagePct / 100.0f;
        ApplyCastEffectiveness(GetSpell(), pctMod);
    }

    void Register() override
    {
        CalcDamage += SpellCalcDamageFn(spell_sha_ascendance_lava_burst_damage::ScaleDamage);
    }
};

// 191634 - Stormkeeper, 1219480 - Ascendance (Elemental): with the Elemental 12.1 class set 4pc, the buff fading grants
// Flowing Elements at the set bonus's effect 0 stacks (each Lightning Bolt, Chain Lightning or Lava Burst spends one).
class spell_sha_elemental_set_4pc_flowing_elements : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_SHAMAN_ELEMENTAL_SET_4PC, EFFECT_0 } }) && ValidateSpellInfo({ SPELL_SHAMAN_FLOWING_ELEMENTS });
    }

    void AfterRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/) const
    {
        if (GetTargetApplication()->GetRemoveMode() == AURA_REMOVE_BY_DEATH)
            return;

        Unit* shaman = GetTarget();
        AuraEffect const* set = shaman->GetAuraEffect(SPELL_SHAMAN_ELEMENTAL_SET_4PC, EFFECT_0);
        if (!set)
            return;

        shaman->CastSpell(shaman, SPELL_SHAMAN_FLOWING_ELEMENTS, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .SpellValueOverrides = { { SPELLVALUE_AURA_STACK, std::max<int32>(1, set->GetAmount()) } }
        });
        ShamanSetBonusEvent(shaman, SPELL_SHAMAN_ELEMENTAL_SET_4PC, SPELL_SHAMAN_FLOWING_ELEMENTS, shaman);
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_sha_elemental_set_4pc_flowing_elements::AfterRemove, EFFECT_0, SPELL_AURA_ANY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 1300219 - Flowing Elements
// A Lightning Bolt, Chain Lightning or Lava Burst spends one stack. The Lava Bursts that Purging Flames or Ascendance fires at other
// enemies belong to one press and spend none.
class spell_sha_flowing_elements : public AuraScript
{
    bool CheckProc(ProcEventInfo& eventInfo) const
    {
        Spell const* spell = eventInfo.GetProcSpell();
        return !spell || (!std::any_cast<ShamanCastEffectiveness>(&spell->m_customArg) && !std::any_cast<AscendanceLavaBurstArg>(&spell->m_customArg));
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_sha_flowing_elements::CheckProc);
    }
};

// 1296629 - Shaman Restoration 12.1 Class Set 2pc: a Healing Wave or Chain Heal proc (spell_proc row, the set's
// procs per minute) places a Healing Rain at the healed ally for effect 0's milliseconds.
class spell_sha_restoration_set_2pc : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_HEALING_RAIN });
    }

    void HandleProc(AuraEffect* aurEff, ProcEventInfo& eventInfo) const
    {
        Unit* target = eventInfo.GetActionTarget();
        if (!target)
            return;

        Unit* shaman = GetTarget();
        shaman->CastSpell(target->GetPosition(), SPELL_SHAMAN_HEALING_RAIN, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringAura = aurEff,
            .SpellValueOverrides = { { SPELLVALUE_DURATION, aurEff->GetAmount() } }
        });
        // The set's Healing Rain counts as a Healing Rain cast for Tidewaters (the reference Restoration's Tidewaters heals
        // land with each set rain, Surging Totem talented).
        Tidewaters(shaman);
        ShamanSetBonusEvent(shaman, SPELL_SHAMAN_RESTORATION_SET_2PC, SPELL_SHAMAN_HEALING_RAIN, target);
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_sha_restoration_set_2pc::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 447419 - Lava Burst (Ancestor): always critical, and its damage is increased by the critical strike chance.
// Elemental Fury (60188) raises its critical strike damage by its effect 0 percent, as it does the shaman's own
// (SimulationCraft midnight sc_shaman.cpp registers the Ancestor's spells on Elemental Fury); the spell carries no
// class mask, so the shaman's modifier does not reach it. The hit always crits: its base 200% becomes 200% + the percent.
class spell_sha_ancestor_lava_burst : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_SHAMAN_ELEMENTAL_FURY, EFFECT_0 } });
    }

    void CalcCritBonus(SpellEffectInfo const& /*spellEffectInfo*/, Unit const* /*victim*/, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
    {
        if (TempSummon const* summon = GetCaster()->ToTempSummon())
        {
            if (Unit const* owner = summon->GetSummonerUnit())
            {
                pctMod *= 1.0f + ShamanSummons::OwnerSpellCrit(owner) / 100.0f;
                if (AuraEffect const* elementalFury = owner->GetAuraEffect(SPELL_SHAMAN_ELEMENTAL_FURY, EFFECT_0))
                    pctMod *= (2.0f + elementalFury->GetAmount() / 100.0f) / 2.0f;
                pctMod *= ShamanSummons::OwnerCritDamageMod(summon, GetSpellInfo());
            }
        }
    }

    void Register() override
    {
        CalcDamage += SpellCalcDamageFn(spell_sha_ancestor_lava_burst::CalcCritBonus);
    }
};

// 447425 - Chain Lightning (Ancestor): Elemental Fury raises its critical strike damage too.
class spell_sha_ancestor_chain_lightning : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_SHAMAN_ELEMENTAL_FURY, EFFECT_0 } });
    }

    void HandleHit()
    {
        TempSummon const* summon = GetCaster()->ToTempSummon();
        Unit const* owner = summon ? summon->GetSummonerUnit() : nullptr;
        AuraEffect const* elementalFury = owner ? owner->GetAuraEffect(SPELL_SHAMAN_ELEMENTAL_FURY, EFFECT_0) : nullptr;
        if (elementalFury && IsHitCrit())
            SetHitDamage(int32(GetHitDamage() * (2.0f + elementalFury->GetAmount() / 100.0f) / 2.0f
                * ShamanSummons::OwnerCritDamageMod(summon, GetSpellInfo())));
    }

    void Register() override
    {
        OnHit += SpellHitFn(spell_sha_ancestor_chain_lightning::HandleHit);
    }
};

// 57984 - Fire Blast, 117588 - Meteor, 118297 - Immolate, 157331 - Wind Gust, 157348 - Call Lightning, 269005 - Stormfury: the
// elemental's critical strikes take the shaman's critical strike damage.
class spell_sha_elemental_critical_damage : public SpellScript
{
    void HandleHit()
    {
        if (IsHitCrit())
            SetHitDamage(int32(GetHitDamage() * ShamanSummons::OwnerCritDamageMod(GetCaster(), GetSpellInfo())));
    }

    void Register() override
    {
        OnHit += SpellHitFn(spell_sha_elemental_critical_damage::HandleHit);
    }
};

// 221177 - Ancestor (Call of the Ancestors): follows the shaman and casts the copies the shaman's spells call for
// (spell_sha_call_of_the_ancestors_trigger, spell_sha_ancestors_heal). When it departs, Final Calling casts Elemental Blast at
// the shaman's target, for Restoration Hydrobubble on an injured ally, and Ancient Fellowship calls another Ancestor at its chance (effect 0).
struct npc_sha_ancestor : public ScriptedAI
{
    npc_sha_ancestor(Creature* creature) : ScriptedAI(creature) { }

    void IsSummonedBy(WorldObject* summoner) override
    {
        me->SetReactState(REACT_PASSIVE);
        // Nothing can attack it: a creature it is led past does not notice it.
        me->SetUninteractible(true);
        if (Unit* owner = summoner->ToUnit())
        {
            me->GetMotionMaster()->MoveFollow(owner, PET_FOLLOW_DIST, me->GetFollowAngle());
            ShamanSummons::SyncSpellPower(me, owner, 100.0f);
        }
    }

    void SetGUID(ObjectGuid const& guid, int32 id) override
    {
        if (id == DATA_SHAMAN_SUMMON_TARGET)
            _target = guid;
    }

    uint32 GetData(uint32 id) const override
    {
        return id == DATA_SHAMAN_ANCESTOR_DEPARTED && _gone ? 1 : 0;
    }

    void UpdateAI(uint32 diff) override
    {
        TempSummon* summon = me->ToTempSummon();
        if (_gone || !summon)
            return;

        Unit* owner = summon->GetSummonerUnit();
        if (summon->GetTimer() <= Milliseconds(diff) + 100ms)
        {
            _gone = true;
            if (owner)
                ShamanSummons::SyncAncestorBuff(owner);
        }
        if (_departed)
            return;

        Player const* player = owner ? owner->ToPlayer() : nullptr;
        bool const healer = player && player->GetPrimarySpecialization() == ChrSpecialization::ShamanRestoration;

        // Depart a second before the summon expires for Elemental Blast: it travels at 40 yd/s and a missile in flight is lost
        // with its caster. Hydrobubble has no missile.
        if (summon->GetTimer() > Milliseconds(diff) + (healer ? 100ms : 1000ms))
            return;

        _departed = true;
        if (!owner)
            return;

        if (owner->HasAura(SPELL_SHAMAN_FINAL_CALLING))
        {
            int32 result = -1;
            uint32 const spellId = healer ? SPELL_SHAMAN_ANCESTOR_HYDROBUBBLE : SPELL_SHAMAN_ANCESTOR_ELEMENTAL_BLAST;
            if (Unit* target = healer ? ShamanSummons::InjuredAllyNear(me, owner) : ShamanSummons::SummonerTarget(me, owner, _target))
            {
                ShamanSummons::SyncSpellPower(me, owner, 100.0f);
                result = int32(me->CastSpell(target, spellId, CastSpellExtraArgs(TRIGGERED_FULL_MASK)
                    .AddSpellMod(SPELLVALUE_CRIT_CHANCE, double(ShamanSummons::OwnerSpellCrit(owner)))));
            }
            ShamanSummons::SummonEvent(owner, "ancestor_final_calling", spellId, result);
        }

        if (AuraEffect const* fellowship = owner->GetAuraEffect(SPELL_SHAMAN_ANCIENT_FELLOWSHIP, EFFECT_0))
            if (roll_chance(fellowship->GetAmount()))
                ShamanSummons::SummonAncestor(owner, nullptr);
    }

private:
    ObjectGuid _target;
    bool _departed = false;     // the departing casts are done
    bool _gone = false;         // it counts for the shaman no more
};

// 61029 - Primal Fire Elemental, 95061 - Greater Fire Elemental, 77942 - Primal Storm Elemental,
// 77936 - Greater Storm Elemental: attack the shaman's target with their spells, in SimulationCraft's priority.
// Fire: Meteor, Immolate when not on the target, Fire Blast. Storm: Stormfury while Call Lightning has 10+ sec left,
// Call Lightning, Wind Gust.
struct npc_sha_elemental_guardian : public ScriptedAI
{
    npc_sha_elemental_guardian(Creature* creature) : ScriptedAI(creature) { }

    static constexpr uint32 SYNC_INTERVAL = 1000;
    static constexpr float CAST_RANGE = 38.0f;      // its spells reach 40 yd
    static constexpr uint32 WAY_INTERVAL = 500;

    bool IsFire() const
    {
        return me->GetEntry() == NPC_SHAMAN_PRIMAL_FIRE_ELEMENTAL || me->GetEntry() == NPC_SHAMAN_GREATER_FIRE_ELEMENTAL;
    }

    bool IsPrimal() const
    {
        return me->GetEntry() == NPC_SHAMAN_PRIMAL_FIRE_ELEMENTAL || me->GetEntry() == NPC_SHAMAN_PRIMAL_STORM_ELEMENTAL;
    }

    Unit* GetShaman() const
    {
        if (TempSummon const* summon = me->ToTempSummon())
            return summon->GetSummonerUnit();
        return nullptr;
    }

    // The elemental casts at the shaman's spell power (times Primal Elementalist) and the shaman's casting speed, as a
    // guardian inherits its owner's haste (SimulationCraft pets use the owner's composite spell haste).
    void Sync(Unit* owner)
    {
        float pct = 100.0f;
        if (IsPrimal())
            if (AuraEffect const* primal = owner->GetAuraEffect(SPELL_SHAMAN_PRIMAL_ELEMENTALIST, EFFECT_0))
                pct += float(primal->GetAmount());
        ShamanSummons::SyncSpellPower(me, owner, pct);
        me->SetModCastingSpeed(*owner->m_unitData->ModCastingSpeed);
    }

    void IsSummonedBy(WorldObject* summoner) override
    {
        me->SetReactState(REACT_PASSIVE);
        if (Unit* owner = summoner->ToUnit())
        {
            Sync(owner);
            me->GetMotionMaster()->MoveFollow(owner, PET_FOLLOW_DIST, me->GetFollowAngle());
        }
    }

    bool Ready(uint32 spellId) const
    {
        SpellInfo const* info = sSpellMgr->GetSpellInfo(spellId, me->GetMap()->GetDifficultyID());
        return info && me->GetSpellHistory()->IsReady(info);
    }

    uint32 NextSpell(Unit* target) const
    {
        if (IsFire())
        {
            if (IsPrimal() && Ready(SPELL_SHAMAN_FIRE_ELEMENTAL_METEOR))
                return SPELL_SHAMAN_FIRE_ELEMENTAL_METEOR;
            if (IsPrimal() && Ready(SPELL_SHAMAN_FIRE_ELEMENTAL_IMMOLATE) && !target->HasAura(SPELL_SHAMAN_FIRE_ELEMENTAL_IMMOLATE, me->GetGUID()))
                return SPELL_SHAMAN_FIRE_ELEMENTAL_IMMOLATE;
            return SPELL_SHAMAN_FIRE_ELEMENTAL_FIRE_BLAST;
        }

        if (IsPrimal() && Ready(SPELL_SHAMAN_STORM_ELEMENTAL_STORMFURY))
            if (Aura const* charged = me->GetAura(SPELL_SHAMAN_STORM_ELEMENTAL_CALL_LIGHTNING))
                if (charged->GetDuration() >= 10 * IN_MILLISECONDS)
                    return SPELL_SHAMAN_STORM_ELEMENTAL_STORMFURY;
        if (Ready(SPELL_SHAMAN_STORM_ELEMENTAL_CALL_LIGHTNING))
            return SPELL_SHAMAN_STORM_ELEMENTAL_CALL_LIGHTNING;
        return SPELL_SHAMAN_STORM_ELEMENTAL_WIND_GUST;
    }

    void UpdateAI(uint32 diff) override
    {
        Unit* owner = GetShaman();
        if (!owner)
            return;

        if (_syncTimer <= diff)
        {
            Sync(owner);
            _syncTimer = SYNC_INTERVAL;
        }
        else
            _syncTimer -= diff;

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        Unit* target = ShamanSummons::SummonerTarget(me, owner, ObjectGuid::Empty);
        if (!target)
        {
            if (_chasing || _standing)
            {
                _chasing = _standing = false;
                me->AttackStop();
                me->GetMotionMaster()->MoveFollow(owner, PET_FOLLOW_DIST, me->GetFollowAngle());
            }
            return;
        }

        bool const sight = me->IsWithinLOSInMap(target);
        if (!sight || !me->IsWithinDistInMap(target, CAST_RANGE))
        {
            // Past a creature nobody has pulled it goes with its shaman instead.
            if (_wayTimer <= diff)
            {
                _wayTimer = WAY_INTERVAL;
                _wakes = BotWayOrders::SummonWakes(me, target);
            }
            else
                _wayTimer -= diff;
            if (_wakes)
            {
                if (_chasing || _standing || me->GetMotionMaster()->GetCurrentMovementGeneratorType() != FOLLOW_MOTION_TYPE)
                {
                    _chasing = _standing = false;
                    me->AttackStop();
                    me->GetMotionMaster()->MoveFollow(owner, PET_FOLLOW_DIST, me->GetFollowAngle());
                }
                return;
            }
            if (!_chasing || _chaseTarget != target->GetGUID() || _chaseSight != sight)
            {
                _chasing = true;
                _chaseTarget = target->GetGUID();
                _chaseSight = sight;
                // A chase stands still unless its target is the victim. Behind an obstacle the elemental walks on until it sees the target.
                me->Attack(target, false);
                me->GetMotionMaster()->MoveChase(target, ChaseRange(0.0f, sight ? CAST_RANGE - 5.0f : 5.0f));
            }
            return;
        }

        // Its casts and Stormfury's channel break on any movement, and Stormfury's cooldown is spent when the channel starts. The follow
        // order would walk it after the shaman, so it stands without an order as long as it casts, and turns without a spline.
        if (!_standing || _chasing)
        {
            _standing = true;
            _chasing = false;
            me->GetMotionMaster()->Clear();
            me->GetMotionMaster()->MoveIdle();
        }
        if (me->isMoving())
            me->StopMoving();
        me->SetInFront(target);

        uint32 const spellId = NextSpell(target);
        SpellCastResult const result = me->CastSpell(target, spellId, CastSpellExtraArgs()
            .AddSpellMod(SPELLVALUE_CRIT_CHANCE, double(ShamanSummons::OwnerSpellCrit(owner))));
        if (result != SPELL_CAST_OK && result != _refused)
            ShamanSummons::SummonEvent(owner, "elemental_refused", spellId, int32(result));
        _refused = result;
    }

private:
    uint32 _syncTimer = 0;
    uint32 _wayTimer = 0;
    bool _wakes = false;            // its walk to the target would wake a creature nobody has pulled
    bool _chasing = false;
    bool _chaseSight = false;       // whether the chase was ordered with the target in sight
    bool _standing = false;         // the follow order is off for its casts
    ObjectGuid _chaseTarget;
    SpellCastResult _refused = SPELL_CAST_OK;
};

// 61056 - Primal Earth Elemental, 95072 - Greater Earth Elemental: goes with the shaman and strikes the creature the shaman fights. It
// starts no fight. With Primordial Bond it makes no threat.
struct npc_sha_earth_elemental : public ScriptedAI
{
    npc_sha_earth_elemental(Creature* creature) : ScriptedAI(creature) { }

    static constexpr uint32 WAY_INTERVAL = 500;

    void IsSummonedBy(WorldObject* summoner) override
    {
        me->SetReactState(REACT_PASSIVE);
        if (Unit* owner = summoner->ToUnit())
            Follow(owner);
    }

    void UpdateAI(uint32 diff) override
    {
        TempSummon const* const summon = me->ToTempSummon();
        Unit* const owner = summon ? summon->GetSummonerUnit() : nullptr;
        if (!owner)
            return;

        if (owner->HasAura(SPELL_SHAMAN_PRIMORDIAL_BOND))
            for (auto const& [guid, reference] : me->GetThreatManager().GetThreatenedByMeList())
                if (reference->GetThreat() > 0.0f)
                    reference->ScaleThreat(0.0f);

        if (_wayTimer > diff)
        {
            _wayTimer -= diff;
            return;
        }
        _wayTimer = WAY_INTERVAL;

        Unit* const target = ShamanSummons::SummonerTarget(me, owner, ObjectGuid::Empty);
        if (!target || BotWayOrders::SummonWakes(me, target))
        {
            if (me->GetVictim() || me->GetMotionMaster()->GetCurrentMovementGeneratorType() != FOLLOW_MOTION_TYPE)
            {
                me->AttackStop();
                Follow(owner);
            }
            return;
        }
        if (me->GetVictim() != target && me->Attack(target, true))
            me->GetMotionMaster()->MoveChase(target);
    }

private:
    void Follow(Unit* owner)
    {
        me->GetMotionMaster()->Clear();
        me->GetMotionMaster()->MoveFollow(owner, PET_FOLLOW_DIST, me->GetFollowAngle());
    }

    uint32 _wayTimer = 0;
};

// 445034 - Lively Totems
class spell_sha_lively_totems_restoration : public AuraScript
{
    // Effect 0 triggers the Searing Totem summon 458101, the Enhancement side of the talent ("Lava Lash has a chance to
    // summon a Searing Totem"). A Restoration shaman's Lively Totems is a free Chain Heal on a totem summon and never
    // summons a Searing Totem.
    bool CheckProc(ProcEventInfo& eventInfo)
    {
        Player const* player = eventInfo.GetActor() ? eventInfo.GetActor()->ToPlayer() : nullptr;
        return !player || player->GetPrimarySpecialization() != ChrSpecialization::ShamanRestoration;
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_sha_lively_totems_restoration::CheckProc);
    }
};

// 157319 - Primal Storm Elemental, 462990 - Lesser Primal Storm Elemental: the haste of Wind Gust has no duration of its own and
// ends with the elemental.
class spell_sha_storm_elemental_wind_gust : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_WIND_GUST_HASTE });
    }

    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/) const
    {
        GetTarget()->RemoveAurasDueToSpell(SPELL_SHAMAN_WIND_GUST_HASTE);
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_sha_storm_elemental_wind_gust::HandleRemove, EFFECT_2, SPELL_AURA_PROC_TRIGGER_SPELL, AURA_EFFECT_HANDLE_REAL);
    }
};

// 269005 - Stormfury, a strike of the Primal Storm Elemental's channel 157375: EFFECT_1 percent more damage with every tick before it.
class spell_sha_stormfury_damage : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_SHAMAN_STORM_ELEMENTAL_STORMFURY, EFFECT_1 } });
    }

    void CalculateDamage(SpellEffectInfo const& /*spellEffectInfo*/, Unit* /*victim*/, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
    {
        Unit const* target = GetExplTargetUnit();
        AuraEffect const* channel = target ? target->GetAuraEffect(SPELL_SHAMAN_STORM_ELEMENTAL_STORMFURY, EFFECT_0, GetCaster()->GetGUID()) : nullptr;
        if (!channel || channel->GetTickNumber() < 2)
            return;
        float const growth = channel->GetSpellInfo()->GetEffect(EFFECT_1).CalcValue(GetCaster());
        pctMod *= std::pow(1.0f + growth / 100.0f, float(channel->GetTickNumber() - 1));
    }

    void Register() override
    {
        CalcDamage += SpellCalcDamageFn(spell_sha_stormfury_damage::CalculateDamage);
    }
};

// 462854 - Skyfury
// An auto attack of the aura's owner has a chance to strike again at once. A spell that replaces the auto attacks (Crusading Strikes
// 408385) is one, and each enemy it strikes rolls the chance.
class spell_sha_skyfury : public AuraScript
{
    bool CheckProc(ProcEventInfo const& eventInfo) const
    {
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        return !spellInfo || std::ranges::any_of(GetTarget()->GetAuraEffectsByType(SPELL_AURA_OVERRIDE_AUTOATTACK_WITH_MELEE_SPELL),
            [spellInfo](AuraEffect const* effect) { return effect->GetSpellEffectInfo().TriggerSpell == spellInfo->Id; });
    }

    void HandleProc(AuraEffect const* /*aurEff*/, ProcEventInfo& eventInfo)
    {
        PreventDefaultAction();
        Unit* attacker = eventInfo.GetActor();
        Unit* victim = eventInfo.GetActionTarget();
        if (!attacker || !victim || !victim->IsAlive())
            return;
        attacker->SetLastExtraAttackSpell(GetId());
        attacker->AddExtraAttacks(1);
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_sha_skyfury::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_sha_skyfury::HandleProc, EFFECT_0, SPELL_AURA_MASTERY);
    }
};

enum ShamanEnhancementTotemicSpells
{
    SPELL_SHAMAN_SUNDERING                      = 197214,
    SPELL_SHAMAN_PRIMORDIAL_STORM_OVERRIDE      = 1218125,
    SPELL_SHAMAN_FIRE_NOVA                      = 333974,
    SPELL_SHAMAN_FIRE_NOVA_TALENT               = 1260666,
    SPELL_SHAMAN_ENHANCEMENT_12_1_SET_2PC       = 1296627,
    SPELL_SHAMAN_BURNING_CORE                   = 1299975,
    SPELL_SHAMAN_SURGING_BOLT                   = 458267,
    SPELL_SHAMAN_TOTEMIC_REBOUND_BUFF           = 458269,
    SPELL_SHAMAN_WHIRLING_ELEMENTS              = 445024,
    SPELL_SHAMAN_WHIRLING_AIR                   = 453409,
    SPELL_SHAMAN_AMPLIFICATION_CORE             = 445029,
    SPELL_SHAMAN_AMPLIFICATION_CORE_BUFF        = 456369,
    SPELL_SHAMAN_FERAL_SPIRIT_ELEMENTAL         = 469314,
    SPELL_SHAMAN_FERAL_SPIRIT_FIRE_SUMMON       = 469322,
    SPELL_SHAMAN_FERAL_SPIRIT_NATURE_SUMMON     = 469332,
    SPELL_SHAMAN_MOLTEN_WEAPON                  = 224125,
    SPELL_SHAMAN_CRACKLING_SURGE                = 224127,
    SPELL_SHAMAN_DOOM_WINDS_TALENT              = 384352,
};

constexpr uint32 NPC_SHAMAN_SURGING_TOTEM = 225409;

static bool HasSurgingTotem(Unit const* shaman)
{
    for (uint8 slot = SUMMON_SLOT_TOTEM; slot < MAX_TOTEM_SLOT; ++slot)
        if (!shaman->m_SummonSlot[slot].IsEmpty())
            if (Creature const* totem = ObjectAccessor::GetCreature(*shaman, shaman->m_SummonSlot[slot]))
                if (totem->GetEntry() == NPC_SHAMAN_SURGING_TOTEM && totem->IsAlive())
                    return true;
    return false;
}

static bool IsLightningBoltChainLightningOrElementalBlast(SpellInfo const* spellInfo)
{
    if (!spellInfo)
        return false;
    switch (spellInfo->Id)
    {
        case SPELL_SHAMAN_LIGHTNING_BOLT:
        case SPELL_SHAMAN_CHAIN_LIGHTNING:
        case SPELL_SHAMAN_ELEMENTAL_BLAST:
            return true;
        default:
            return false;
    }
}

static Creature* GetSurgingTotem(Unit const* shaman)
{
    for (uint8 slot = SUMMON_SLOT_TOTEM; slot < MAX_TOTEM_SLOT; ++slot)
        if (!shaman->m_SummonSlot[slot].IsEmpty())
            if (Creature* totem = ObjectAccessor::GetCreature(*shaman, shaman->m_SummonSlot[slot]))
                if (totem->GetEntry() == NPC_SHAMAN_SURGING_TOTEM && totem->IsAlive())
                    return totem;
    return nullptr;
}

// Each Surging Bolt strikes the Surging Totem first: it adds a Totemic Rebound stack (458269, Surging Totem damage, the
// Tremor and Surging Bolt labels) before the bolt rebounds at the target.
static void CastSurgingBolts(Unit* shaman, Unit* target, int32 count)
{
    for (int32 i = 0; i < count; ++i)
    {
        if (shaman->HasAura(SPELL_SHAMAN_TOTEMIC_REBOUND))
            shaman->CastSpell(shaman, SPELL_SHAMAN_TOTEMIC_REBOUND_BUFF, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR
            });
        shaman->CastSpell(target, SPELL_SHAMAN_SURGING_BOLT, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR | TRIGGERED_IGNORE_GCD
        });
    }
}

// Lively Totems: Lava Lash and Voltaic Blaze make every Searing Totem of the shaman shoot a Searing Volley.
static void CastSearingVolleys(Unit* shaman)
{
    if (!shaman->HasAura(SPELL_SHAMAN_LIVELY_TOTEMS))
        return;

    std::list<TempSummon*> totems;
    shaman->GetAllMinionsByEntry(totems, NPC_SHAMAN_SEARING_TOTEM);
    SpellInfo const* const volley = sSpellMgr->GetSpellInfo(SPELL_SHAMAN_SEARING_VOLLEY, shaman->GetMap()->GetDifficultyID());
    for (TempSummon* totem : totems)
        // A bot's totem in a dungeon run shoots no volley whose area reaches a creature the party is not fighting.
        if (totem->IsAlive() && sBotDungeonMgr->PetAreaAllowed(totem, volley, nullptr))
            totem->CastSpell(totem, SPELL_SHAMAN_SEARING_VOLLEY, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_FULL_MASK
            });
}

// Enhancement 12.1 class set 4pc: a Fire Nova shortens Crash Lightning's cooldown (effect 0) and adds a Short Circuit stack.
static void HandleShortCircuit(Unit* shaman)
{
    AuraEffect const* setBonus = shaman->GetAuraEffect(SPELL_SHAMAN_ENHANCEMENT_12_1_SET_4PC, EFFECT_0);
    if (!setBonus)
        return;

    shaman->GetSpellHistory()->ModifyCooldown(SPELL_SHAMAN_CRASH_LIGHTNING, -Milliseconds(setBonus->GetAmountAsInt()));
    shaman->CastSpell(shaman, SPELL_SHAMAN_SHORT_CIRCUIT, CastSpellExtraArgsInit{
        .TriggerFlags = TRIGGERED_FULL_MASK
    });
}

// 1218047 - Primordial Storm
// Its effect 0 triggers the Primordial Storm override 1218125 on a successful cast; the client data names no spell,
// and the text is "Sundering transforms into a single use Primordial Storm for 15 sec after it is cast".
class spell_sha_primordial_storm_talent : public AuraScript
{
    static bool CheckProc(AuraScript const&, ProcEventInfo const& eventInfo)
    {
        return eventInfo.GetSpellInfo() && eventInfo.GetSpellInfo()->Id == SPELL_SHAMAN_SUNDERING;
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_sha_primordial_storm_talent::CheckProc);
    }
};

// 1218090 - Primordial Storm: single use, the cast ends the Sundering override 1218125
class spell_sha_primordial_storm : public SpellScript
{
    void ConsumeOverride() const
    {
        GetCaster()->RemoveAurasDueToSpell(SPELL_SHAMAN_PRIMORDIAL_STORM_OVERRIDE, GetCaster()->GetGUID());
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_sha_primordial_storm::ConsumeOverride);
    }
};

// 470057 - Voltaic Blaze
// Fire Nova 1260666: a chance (effect 1) to cause a Fire Nova. Enhancement 12.1 set 2pc 1296627: the primary target
// erupts in a Fire Nova every 2 sec for 6 sec (Burning Core 1299975).
class spell_sha_voltaic_blaze_fire_nova : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_FIRE_NOVA, SPELL_SHAMAN_BURNING_CORE });
    }

    void HandleHit(SpellEffIndex /*effIndex*/)
    {
        Unit* shaman = GetCaster();
        Unit* target = GetHitUnit();
        if (!target || target != GetExplTargetUnit())
            return;

        CastSearingVolleys(shaman);

        if (shaman->HasAura(SPELL_SHAMAN_ENHANCEMENT_12_1_SET_2PC))
            shaman->CastSpell(target, SPELL_SHAMAN_BURNING_CORE, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_FULL_MASK,
                .TriggeringSpell = GetSpell()
            });

        if (AuraEffect const* fireNova = shaman->GetAuraEffect(SPELL_SHAMAN_FIRE_NOVA_TALENT, EFFECT_1); fireNova && roll_chance(fireNova->GetAmount()))
            shaman->m_Events.AddEventAtOffset([shaman]()
            {
                // after Voltaic Blaze's own Flame Shock (applied 500 ms after the hit), so the new target erupts too
                shaman->CastSpell(shaman, SPELL_SHAMAN_FIRE_NOVA, CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK });
            }, 600ms);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_sha_voltaic_blaze_fire_nova::HandleHit, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 1299975 - Burning Core: the target erupts in a Fire Nova on every tick
class spell_sha_burning_core : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_FIRE_NOVA_DAMAGE });
    }

    void HandlePeriodic(AuraEffect const* aurEff) const
    {
        if (Unit* shaman = GetCaster())
        {
            shaman->CastSpell(GetTarget(), SPELL_SHAMAN_FIRE_NOVA_DAMAGE, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
                .TriggeringAura = aurEff
            });
            HandleShortCircuit(shaman);
        }
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_sha_burning_core::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 469314 - Feral Spirit (Enhancement)
// Casting Sundering summons effect 0's Fire Feral Spirits (469322) and Doom Winds summons effect 1's Nature Feral
// Spirits (469332) for 8 sec; each Fire spirit grants Molten Weapon 224125 and each Nature spirit a Crackling Surge
// 224127 stack, for the spirit's duration.
class spell_sha_feral_spirit_elemental : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_FERAL_SPIRIT_FIRE_SUMMON, SPELL_SHAMAN_FERAL_SPIRIT_NATURE_SUMMON,
            SPELL_SHAMAN_MOLTEN_WEAPON, SPELL_SHAMAN_CRACKLING_SURGE })
            && ValidateSpellEffect({ { SPELL_SHAMAN_FERAL_SPIRIT_ELEMENTAL, EFFECT_1 } });
    }

    static bool CheckProc(AuraScript const&, ProcEventInfo const& eventInfo)
    {
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        return spellInfo && (spellInfo->Id == SPELL_SHAMAN_SUNDERING || spellInfo->Id == SPELL_SHAMAN_DOOM_WINDS_TALENT);
    }

    void HandleProc(ProcEventInfo const& eventInfo) const
    {
        Unit* shaman = eventInfo.GetActor();
        bool fire = eventInfo.GetSpellInfo()->Id == SPELL_SHAMAN_SUNDERING;
        AuraEffect const* count = GetEffect(fire ? EFFECT_0 : EFFECT_1);
        if (!count)
            return;

        CastSpellExtraArgs args(TRIGGERED_FULL_MASK);
        args.SetTriggeringSpell(eventInfo.GetProcSpell());
        for (int32 i = 0; i < count->GetAmount(); ++i)
        {
            shaman->CastSpell(shaman, fire ? SPELL_SHAMAN_FERAL_SPIRIT_FIRE_SUMMON : SPELL_SHAMAN_FERAL_SPIRIT_NATURE_SUMMON, args);
            shaman->CastSpell(shaman, fire ? SPELL_SHAMAN_MOLTEN_WEAPON : SPELL_SHAMAN_CRACKLING_SURGE, args);
        }
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_sha_feral_spirit_elemental::CheckProc);
        OnProc += AuraProcFn(spell_sha_feral_spirit_elemental::HandleProc);
    }
};

// 289874 - Ride the Lightning
// Stormstrike and Lava Lash unleash a Chain Lightning (211094) at the struck enemy; its jumps lose the client data's
// chain amplitude (20% per jump).
class spell_sha_ride_the_lightning : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_RIDE_THE_LIGHTNING_CHAIN });
    }

    static bool CheckProc(AuraScript const&, ProcEventInfo const& eventInfo)
    {
        return eventInfo.GetActionTarget() && eventInfo.GetActionTarget() != eventInfo.GetActor();
    }

    static void HandleProc(AuraScript const&, AuraEffect const* aurEff, ProcEventInfo const& eventInfo)
    {
        eventInfo.GetActor()->CastSpell(eventInfo.GetActionTarget(), SPELL_SHAMAN_RIDE_THE_LIGHTNING_CHAIN, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringAura = aurEff
        });
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_sha_ride_the_lightning::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_sha_ride_the_lightning::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 211094 - Chain Lightning (Ride the Lightning)
// Shares Chain Lightning's class mask, so the Maelstrom Weapon damage modifier 187881 matches it; Warcraft Logs show its
// hits flat whatever the Maelstrom Weapon stacks (YrXcwT3CxzbGtPQg#1: 12.6-14.1 k per hit), so that modifier is undone.
class spell_sha_ride_the_lightning_chain : public SpellScript
{
    void RemoveMaelstromWeaponModifier(SpellEffectInfo const& /*effectInfo*/, Unit const* /*victim*/, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
    {
        for (AuraEffect const* mod : GetCaster()->GetAuraEffectsByType(SPELL_AURA_ADD_PCT_MODIFIER))
            if (mod->GetId() == SPELL_SHAMAN_MAELSTROM_WEAPON_MOD_AURA && SpellModOp(mod->GetMiscValue()) == SpellModOp::HealingAndDamage
                && mod->IsAffectingSpell(GetSpellInfo()) && mod->GetAmount() > -100)
                pctMod /= 1.0f + mod->GetAmount() / 100.0f;
    }

    void Register() override
    {
        CalcDamage += SpellCalcDamageFn(spell_sha_ride_the_lightning_chain::RemoveMaelstromWeaponModifier);
    }
};

// 445025 - Totemic Rebound
// Enhancement: a damaging melee ability or spell (the aura's proc flags) has a chance (its RPPM) to unleash a Surging
// Bolt at the Surging Totem, raising the totem's damage (458269) and redirecting the bolt to the target (458267). The
// tooltip names Lightning Bolt, Chain Lightning and Elemental Blast; Warcraft Logs show Lava Lash, Stormstrike and
// Sundering procs too, as the client data's proc flags (melee ability, harmful ability, harmful spell) do.
class spell_sha_totemic_rebound : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_SURGING_BOLT, SPELL_SHAMAN_TOTEMIC_REBOUND_BUFF });
    }

    static bool CheckProc(AuraScript const&, ProcEventInfo const& eventInfo)
    {
        Player const* player = eventInfo.GetActor()->ToPlayer();
        return player && player->GetPrimarySpecialization() == ChrSpecialization::ShamanEnhancement
            && eventInfo.GetSpellInfo() && eventInfo.GetSpellInfo()->Id != SPELL_SHAMAN_SURGING_BOLT
            && eventInfo.GetActionTarget() && eventInfo.GetActionTarget() != player && HasSurgingTotem(player);
    }

    static void HandleProc(AuraScript const&, AuraEffect const* /*aurEff*/, ProcEventInfo const& eventInfo)
    {
        CastSurgingBolts(eventInfo.GetActor(), eventInfo.GetActionTarget(), 1);
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_sha_totemic_rebound::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_sha_totemic_rebound::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 453407 - Whirling Water (Whirling Elements, Restoration)
// "Your next Healing Wave also heals an ally inside of your Healing Rain at $s1% effectiveness." The Healing Wave the shaman casts
// spends the mote: the most injured other ally, one at full health too, within the Healing Rain heal's radius of the Surging Totem (or the Healing Rain
// area) gets a triggered Healing Wave at effect 0's percent effectiveness (spell_sha_healing_wave applies it).
class spell_sha_whirling_water : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_HEALING_WAVE_HEAL, SPELL_SHAMAN_HEALING_RAIN_HEAL, SPELL_SHAMAN_HEALING_RAIN_AT });
    }

    static bool CheckProc(AuraScript const&, ProcEventInfo const& procInfo)
    {
        Spell const* procSpell = procInfo.GetProcSpell();
        return procInfo.GetSpellInfo() && procInfo.GetSpellInfo()->Id == SPELL_SHAMAN_HEALING_WAVE_HEAL && procSpell && !procSpell->IsTriggered();
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo const& procInfo)
    {
        Unit* shaman = GetTarget();
        WorldObject const* rain = GetSurgingTotem(shaman);
        if (!rain)
            rain = shaman->GetAreaTrigger(SPELL_SHAMAN_HEALING_RAIN_AT);
        if (!rain)
            return;
        SpellEffectInfo const& rainHeal = sSpellMgr->AssertSpellInfo(SPELL_SHAMAN_HEALING_RAIN_HEAL, GetCastDifficulty())->GetEffect(EFFECT_0);
        float radius = rainHeal.CalcRadius(shaman, SpellTargetIndex::TargetB).Max;
        if (radius <= 0.0f)
            radius = rainHeal.CalcRadius(shaman).Max;
        std::list<Unit*> allies;
        Trinity::AnyFriendlyUnitInObjectRangeCheck check(rain, shaman, radius, true);
        Trinity::UnitListSearcher searcher(rain, allies, check);
        Cell::VisitAllObjects(rain, searcher, radius);
        Unit* healed = procInfo.GetActionTarget();
        Unit* target = nullptr;
        for (Unit* ally : allies)
            if (ally != healed && ally->IsAlive() && shaman->IsInRaidWith(ally)
                && (!target || ally->GetHealthPct() < target->GetHealthPct()))
                target = ally;
        if (!target)
            return;
        shaman->CastSpell(target, SPELL_SHAMAN_HEALING_WAVE_HEAL, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringAura = aurEff,
            .CustomArg = ShamanCastEffectiveness{ .Pct = float(aurEff->GetAmount()) }
        });
    }

    void Spend(ProcEventInfo& /*procInfo*/)
    {
        Remove();
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_sha_whirling_water::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_sha_whirling_water::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
        AfterProc += AuraProcFn(spell_sha_whirling_water::Spend);
    }
};

// 444995 - Surging Totem: Whirling Elements 445024 puts Whirling Air 453409 (and, for a healer, Whirling Earth 453406) on the shaman
class spell_sha_surging_totem_whirling_elements : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_WHIRLING_AIR, SPELL_SHAMAN_WHIRLING_EARTH_RESTO, SPELL_SHAMAN_WHIRLING_WATER });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_SHAMAN_WHIRLING_ELEMENTS);
    }

    void GrantMotes() const
    {
        GetCaster()->CastSpell(GetCaster(), SPELL_SHAMAN_WHIRLING_AIR, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringSpell = GetSpell()
        });

        // A healer's motes also hold Earth: Whirling Earth 453406, spent by the next Chain Heal (spell_sha_chain_heal_whirling_earth),
        // and Water: Whirling Water 453407, spent by the next Healing Wave (spell_sha_whirling_water).
        if (!IsEnhancementShaman(GetCaster()))
            for (uint32 mote : { uint32(SPELL_SHAMAN_WHIRLING_EARTH_RESTO), uint32(SPELL_SHAMAN_WHIRLING_WATER) })
                GetCaster()->CastSpell(GetCaster(), mote, CastSpellExtraArgsInit{
                    .TriggerFlags = TRIGGERED_FULL_MASK,
                    .TriggeringSpell = GetSpell()
                });
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_sha_surging_totem_whirling_elements::GrantMotes);
    }
};

// 453409 - Whirling Air
// Enhancement: the next Lightning Bolt, Chain Lightning or Elemental Blast unleashes effect 2's Surging Bolts. Another
// specialization spends it on the healing spells of effect 0's cast time modifier.
class spell_sha_whirling_air : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_SURGING_BOLT });
    }

    bool CheckProc(ProcEventInfo& eventInfo)
    {
        Player const* player = eventInfo.GetActor()->ToPlayer();
        if (!player || !eventInfo.GetSpellInfo())
            return false;
        if (player->GetPrimarySpecialization() == ChrSpecialization::ShamanEnhancement)
            return IsLightningBoltChainLightningOrElementalBlast(eventInfo.GetSpellInfo()) && eventInfo.GetActionTarget()
                && eventInfo.GetActionTarget() != eventInfo.GetActor();
        AuraEffect const* castTime = GetEffect(EFFECT_0);
        return castTime && eventInfo.GetSpellInfo()->IsAffected(SPELLFAMILY_SHAMAN, castTime->GetSpellEffectInfo().SpellClassMask);
    }

    void HandleProc(ProcEventInfo& eventInfo)
    {
        Player const* player = eventInfo.GetActor()->ToPlayer();
        if (player->GetPrimarySpecialization() == ChrSpecialization::ShamanEnhancement)
            if (AuraEffect const* bolts = GetEffect(EFFECT_2))
                CastSurgingBolts(eventInfo.GetActor(), eventInfo.GetActionTarget(), bolts->GetAmount());
        Remove();
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_sha_whirling_air::CheckProc);
        OnProc += AuraProcFn(spell_sha_whirling_air::HandleProc);
    }
};

// 444995 - Surging Totem (Enhancement)
// The totem creates a Tremor at once and every 6 sec (455593); Whirling Elements adds the Earth and Fire motes beside
// the Air mote (spell_sha_surging_totem_whirling_elements); Primal Catalyst readies a repeated Lava Lash; Amplification
// Core 445029 raises damage and healing (456369) while the totem is active.
class spell_sha_surging_totem_tremor : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_SURGING_TOTEM_PERIODIC, SPELL_SHAMAN_TREMOR, SPELL_SHAMAN_WHIRLING_EARTH,
            SPELL_SHAMAN_WHIRLING_FIRE, SPELL_SHAMAN_PRIMAL_CATALYST_BUFF, SPELL_SHAMAN_AMPLIFICATION_CORE_BUFF,
            SPELL_SHAMAN_SURGING_TOTEM_RECALL_OVERRIDE });
    }

    bool Load() override
    {
        return IsEnhancementShaman(GetCaster());
    }

    void HandleTotem() const
    {
        Unit* shaman = GetCaster();
        if (Creature* totem = GetSurgingTotem(shaman))
        {
            totem->CastSpell(totem, SPELL_SHAMAN_TREMOR, CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK });
            totem->CastSpell(totem, SPELL_SHAMAN_SURGING_TOTEM_PERIODIC, CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK });
        }

        CastSpellExtraArgs args(TRIGGERED_FULL_MASK);
        args.SetTriggeringSpell(GetSpell());
        // while the totem stands the button casts Summon your Surging Totem nearby (1221348), the totem's recall
        shaman->CastSpell(shaman, SPELL_SHAMAN_SURGING_TOTEM_RECALL_OVERRIDE, args);
        if (shaman->HasAura(SPELL_SHAMAN_AMPLIFICATION_CORE))
        {
            // the buff lasts as long as the totem (its permanent duration otherwise outlives it)
            CastSpellExtraArgs coreArgs(TRIGGERED_FULL_MASK);
            coreArgs.SetTriggeringSpell(GetSpell());
            coreArgs.AddSpellMod(SPELLVALUE_DURATION, GetSpellInfo()->GetDuration());
            shaman->CastSpell(shaman, SPELL_SHAMAN_AMPLIFICATION_CORE_BUFF, coreArgs);
        }
        if (shaman->HasAura(SPELL_SHAMAN_WHIRLING_ELEMENTS))
        {
            shaman->CastSpell(shaman, SPELL_SHAMAN_WHIRLING_EARTH, args);
            shaman->CastSpell(shaman, SPELL_SHAMAN_WHIRLING_FIRE, args);
        }
        if (shaman->HasAura(SPELL_SHAMAN_PRIMAL_CATALYST))
            shaman->CastSpell(shaman, SPELL_SHAMAN_PRIMAL_CATALYST_BUFF, args);
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_sha_surging_totem_tremor::HandleTotem);
    }
};

// 1221348 - Summon your Surging Totem nearby: the standing totem moves to the spell's target (the target unit, else the
// target location, else the shaman)
class spell_sha_surging_totem_recall : public SpellScript
{
    bool Load() override
    {
        return GetCaster()->GetTypeId() == TYPEID_PLAYER;
    }

    void HandleDummy(SpellEffIndex /*effIndex*/) const
    {
        Unit* shaman = GetCaster();
        Creature* totem = GetSurgingTotem(shaman);
        if (!totem)
            return;

        Position pos = shaman->GetPosition();
        if (Unit* target = GetExplTargetUnit())
            pos = target->GetPosition();
        else if (WorldLocation const* dest = GetExplTargetDest())
            pos = dest->GetPosition();
        totem->NearTeleportTo(pos);
    }

    void Register() override
    {
        OnEffectHit += SpellEffectFn(spell_sha_surging_totem_recall::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 455593 - Surging Totem: the totem's periodic Tremor
class spell_sha_surging_totem_periodic : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_TREMOR });
    }

    void HandlePeriodic(AuraEffect const* aurEff) const
    {
        Unit* totem = GetTarget();
        totem->CastSpell(totem, SPELL_SHAMAN_TREMOR, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringAura = aurEff
        });
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_sha_surging_totem_periodic::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 455622 - Tremor, 467283 - Sundering (Splitstream), 60103 - Lava Lash: a scripted copy's effectiveness
class spell_sha_cast_effectiveness : public SpellScript
{
    void ApplyEffectiveness(SpellEffectInfo const& /*effectInfo*/, Unit const* /*victim*/, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
    {
        ApplyCastEffectiveness(GetSpell(), pctMod);
    }

    void Register() override
    {
        CalcDamage += SpellCalcDamageFn(spell_sha_cast_effectiveness::ApplyEffectiveness);
    }
};

// 197214 - Sundering, 467283 - Sundering (Splitstream)
// Earthsurge: a Sundering within effect 1's yards of the Surging Totem makes the totem create a Tremor at effect 0's
// effectiveness at the target area. The talent's own Sundering also gains Surging Elements (5 Maelstrom Weapon, the
// haste 382043) and spends Whirling Earth (its damage spell modifier, and a Searing Totem).
class spell_sha_sundering_totemic : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_TREMOR, SPELL_SHAMAN_SURGING_ELEMENTS_HASTE, SPELL_SHAMAN_LIVELY_TOTEMS_SUMMON })
            && ValidateSpellEffect({ { SPELL_SHAMAN_EARTHSURGE, EFFECT_1 }, { SPELL_SHAMAN_SURGING_ELEMENTS, EFFECT_2 } });
    }

    bool Load() override
    {
        return IsEnhancementShaman(GetCaster());
    }

    void HandleCast() const
    {
        Unit* shaman = GetCaster();
        Unit* target = shaman->GetVictim();
        if (!target)
            target = GetExplTargetUnit();

        if (Aura const* earthsurge = shaman->GetAura(SPELL_SHAMAN_EARTHSURGE))
            if (Creature* totem = GetSurgingTotem(shaman))
                if (shaman->IsWithinDist(totem, float(earthsurge->GetEffect(EFFECT_1)->GetAmount())))
                {
                    SpellCastTargets targets;
                    targets.SetSrc(target ? target->GetPosition() : shaman->GetPosition());
                    CastSpellExtraArgs args(TRIGGERED_FULL_MASK);
                    args.SetCustomArg(ShamanCastEffectiveness{ .Pct = float(earthsurge->GetEffect(EFFECT_0)->GetAmount()) });
                    totem->CastSpell(std::move(targets), SPELL_SHAMAN_TREMOR, args);
                }

        if (GetSpellInfo()->Id != SPELL_SHAMAN_SUNDERING_TALENT)
            return;

        CastSpellExtraArgs args(TRIGGERED_FULL_MASK);
        args.SetTriggeringSpell(GetSpell());
        if (AuraEffect const* surgingElements = shaman->GetAuraEffect(SPELL_SHAMAN_SURGING_ELEMENTS, EFFECT_2))
        {
            shaman->CastSpell(shaman, SPELL_SHAMAN_SURGING_ELEMENTS_HASTE, args);
            spell_sha_maelstrom_weapon_base::GenerateMaelstromWeapon(shaman, surgingElements->GetAmountAsInt());
        }

        if (shaman->HasAura(SPELL_SHAMAN_WHIRLING_EARTH))
        {
            shaman->RemoveAurasDueToSpell(SPELL_SHAMAN_WHIRLING_EARTH);
            shaman->CastSpell(shaman, SPELL_SHAMAN_LIVELY_TOTEMS_SUMMON, args);
        }
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_sha_sundering_totemic::HandleCast);
    }
};

// 60103 - Lava Lash (Enhancement totemic and Maelstrom Weapon effects)
// Whirling Fire grants Hot Hand for its effect 0 milliseconds; Splitstream casts a Sundering at its effect 0
// effectiveness while Hot Hand is active; Elemental Assault generates effect 1 stacks of Maelstrom Weapon at effect 2's
// chance; Lively Totems' Searing Totems shoot a Searing Volley; Primal Catalyst repeats the Lava Lash at its effect 0
// effectiveness. A repeated Lava Lash (it carries its effectiveness) only rolls Splitstream and the volley.
class spell_sha_lava_lash_totemic : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_HOT_HAND_BUFF, SPELL_SHAMAN_SPLITSTREAM_SUNDERING, SPELL_SHAMAN_SEARING_VOLLEY })
            && ValidateSpellEffect({ { SPELL_SHAMAN_ELEMENTAL_ASSAULT, EFFECT_2 }, { SPELL_SHAMAN_WHIRLING_FIRE, EFFECT_0 } });
    }

    bool Load() override
    {
        return IsEnhancementShaman(GetCaster());
    }

    void HandleCast() const
    {
        Unit* shaman = GetCaster();
        Unit* target = GetExplTargetUnit();
        bool const repeated = GetSpell()->m_customArg.has_value();

        if (!repeated)
            if (AuraEffect const* whirlingFire = shaman->GetAuraEffect(SPELL_SHAMAN_WHIRLING_FIRE, EFFECT_0))
            {
                int32 const duration = whirlingFire->GetAmountAsInt();
                shaman->RemoveAurasDueToSpell(SPELL_SHAMAN_WHIRLING_FIRE);
                shaman->CastSpell(shaman, SPELL_SHAMAN_HOT_HAND_BUFF, CastSpellExtraArgsInit{
                    .TriggerFlags = TRIGGERED_FULL_MASK,
                    .TriggeringSpell = GetSpell()
                });
                if (Aura* hotHand = shaman->GetAura(SPELL_SHAMAN_HOT_HAND_BUFF, shaman->GetGUID()))
                    if (hotHand->GetDuration() < duration)
                    {
                        hotHand->SetMaxDuration(duration);
                        hotHand->SetDuration(duration);
                    }
            }

        if (AuraEffect const* splitstream = shaman->GetAuraEffect(SPELL_SHAMAN_SPLITSTREAM, EFFECT_0))
            if (shaman->HasAura(SPELL_SHAMAN_HOT_HAND_BUFF, shaman->GetGUID()))
            {
                CastSpellExtraArgs args(TRIGGERED_FULL_MASK);
                args.SetTriggeringSpell(GetSpell());
                args.SetCustomArg(ShamanCastEffectiveness{ .Pct = float(splitstream->GetAmount()) });
                shaman->CastSpell(target ? target : shaman, SPELL_SHAMAN_SPLITSTREAM_SUNDERING, args);
            }

        CastSearingVolleys(shaman);

        if (repeated)
            return;

        if (Aura const* elementalAssault = shaman->GetAura(SPELL_SHAMAN_ELEMENTAL_ASSAULT))
            if (roll_chance(elementalAssault->GetEffect(EFFECT_2)->GetAmount()))
                spell_sha_maelstrom_weapon_base::GenerateMaelstromWeapon(shaman, elementalAssault->GetEffect(EFFECT_1)->GetAmountAsInt());

        if (AuraEffect const* primalCatalyst = shaman->GetAuraEffect(SPELL_SHAMAN_PRIMAL_CATALYST, EFFECT_0))
            if (target && shaman->HasAura(SPELL_SHAMAN_PRIMAL_CATALYST_BUFF))
            {
                shaman->RemoveAurasDueToSpell(SPELL_SHAMAN_PRIMAL_CATALYST_BUFF);
                float const pct = float(primalCatalyst->GetAmount());
                shaman->m_Events.AddEventAtOffset([shaman, targetGuid = target->GetGUID(), pct]()
                {
                    Unit* lashTarget = ObjectAccessor::GetUnit(*shaman, targetGuid);
                    if (!lashTarget || !lashTarget->IsAlive())
                        return;
                    CastSpellExtraArgs args(TRIGGERED_FULL_MASK);
                    args.SetCustomArg(ShamanCastEffectiveness{ .Pct = pct });
                    shaman->CastSpell(lashTarget, SPELL_SHAMAN_LAVA_LASH, args);
                }, 500ms);
            }
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_sha_lava_lash_totemic::HandleCast);
    }
};

// 17364 - Stormstrike: Elemental Assault generates effect 1 stacks of Maelstrom Weapon at effect 2's chance
class spell_sha_stormstrike_elemental_assault : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_SHAMAN_ELEMENTAL_ASSAULT, EFFECT_2 } }) && spell_sha_maelstrom_weapon_base::Validate();
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_SHAMAN_ELEMENTAL_ASSAULT);
    }

    void HandleCast() const
    {
        Unit* shaman = GetCaster();
        if (Aura const* elementalAssault = shaman->GetAura(SPELL_SHAMAN_ELEMENTAL_ASSAULT))
            if (roll_chance(elementalAssault->GetEffect(EFFECT_2)->GetAmount()))
                spell_sha_maelstrom_weapon_base::GenerateMaelstromWeapon(shaman, elementalAssault->GetEffect(EFFECT_1)->GetAmountAsInt());
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_sha_stormstrike_elemental_assault::HandleCast);
    }
};

// 458147 - Searing Volley: up to Lively Totems' effect 2 enemies
class spell_sha_searing_volley : public SpellScript
{
    void SelectTargets(std::list<WorldObject*>& targets) const
    {
        uint32 maxTargets = 5;
        if (Unit* owner = GetCaster()->GetOwner())
            if (AuraEffect const* livelyTotems = owner->GetAuraEffect(SPELL_SHAMAN_LIVELY_TOTEMS, EFFECT_2))
                maxTargets = uint32(std::max<int32>(1, livelyTotems->GetAmountAsInt()));
        Trinity::Containers::RandomResize(targets, maxTargets);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_sha_searing_volley::SelectTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
    }
};

// 333974 - Fire Nova: the 12.1 class set 4pc's Short Circuit
class spell_sha_fire_nova_short_circuit : public SpellScript
{
    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_SHAMAN_ENHANCEMENT_12_1_SET_4PC);
    }

    void HandleCast() const
    {
        HandleShortCircuit(GetCaster());
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_sha_fire_nova_short_circuit::HandleCast);
    }
};

// 187874 - Crash Lightning: Short Circuit raises its damage by effect 0 per stack and is spent by it
class spell_sha_crash_lightning_short_circuit : public SpellScript
{
    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_SHAMAN_SHORT_CIRCUIT);
    }

    void AddShortCircuitDamage(SpellEffectInfo const& /*effectInfo*/, Unit const* /*victim*/, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
    {
        if (Aura const* shortCircuit = GetCaster()->GetAura(SPELL_SHAMAN_SHORT_CIRCUIT))
            AddPct(pctMod, shortCircuit->GetEffect(EFFECT_0)->GetAmount() * shortCircuit->GetStackAmount());
    }

    void Spend() const
    {
        GetCaster()->RemoveAurasDueToSpell(SPELL_SHAMAN_SHORT_CIRCUIT);
    }

    void Register() override
    {
        CalcDamage += SpellCalcDamageFn(spell_sha_crash_lightning_short_circuit::AddShortCircuitDamage);
        AfterCast += SpellCastFn(spell_sha_crash_lightning_short_circuit::Spend);
    }
};

// 1218118 - Primordial Lightning: the last strike of Primordial Storm unleashes a Lightning Bolt (a Chain Lightning on
// several targets) and then consumes the Maelstrom Weapon all three strikes gained.
class spell_sha_primordial_lightning : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_LIGHTNING_BOLT, SPELL_SHAMAN_CHAIN_LIGHTNING }) && spell_sha_maelstrom_weapon_base::Validate();
    }

    void HandleHit(SpellEffIndex /*effIndex*/)
    {
        if (_handled)
            return;
        _handled = true;

        Unit* shaman = GetCaster();
        uint32 const spellId = GetUnitTargetCountForEffect(EFFECT_0) > 1 ? SPELL_SHAMAN_CHAIN_LIGHTNING : SPELL_SHAMAN_LIGHTNING_BOLT;
        shaman->CastSpell(GetHitUnit(), spellId, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_GCD | TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_IGNORE_CAST_TIME | TRIGGERED_IGNORE_POWER_COST
                | TRIGGERED_IGNORE_SPELL_AND_CATEGORY_CD | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell()
        });

        if (Aura* maelstromWeapon = shaman->GetAura(SPELL_SHAMAN_MAELSTROM_WEAPON_VISIBLE_AURA))
            spell_sha_maelstrom_weapon_base::ConsumeMaelstromWeapon(shaman, maelstromWeapon,
                shaman->HasAura(SPELL_SHAMAN_OVERFLOWING_MAELSTROM_TALENT) ? 10 : 5, GetSpell());
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_sha_primordial_lightning::HandleHit, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }

    bool _handled = false;
};

// 382021 - Earthliving Weapon: the imbue puts the Earthliving enchant 382023 (its equip aura 382022) on the main hand.
class spell_sha_earthliving_weapon : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_EARTHLIVING_WEAPON_ENCHANT });
    }

    void ApplyEnchant(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/) const
    {
        Player* player = GetTarget()->ToPlayer();
        if (!player)
            return;

        Item* weapon = player->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_MAINHAND);
        if (!weapon || !weapon->GetTemplate()->IsWeapon())
            return;

        player->CastSpell(weapon, SPELL_SHAMAN_EARTHLIVING_WEAPON_ENCHANT, CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK });
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_sha_earthliving_weapon::ApplyEnchant, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 457481 - Tidecaller's Guard: the imbue puts the Tidecaller's Guard enchant 457493 (its equip aura 457496) on the shield.
class spell_sha_tidecallers_guard : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_TIDECALLERS_GUARD_ENCHANT });
    }

    void ApplyEnchant(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/) const
    {
        Player* player = GetTarget()->ToPlayer();
        if (!player)
            return;

        Item* shield = player->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_OFFHAND);
        if (!shield || shield->GetTemplate()->GetInventoryType() != INVTYPE_SHIELD)
            return;

        player->CastSpell(shield, SPELL_SHAMAN_TIDECALLERS_GUARD_ENCHANT, CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK });
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_sha_tidecallers_guard::ApplyEnchant, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 382022 - Earthliving Weapon (the enchant's aura)
// Riptide, Healing Wave, Healing Surge and Chain Heal healing has effect 1's chance to put Earthliving 382024 on the
// healed ally; the client data's trigger effect names no spell.
class spell_sha_earthliving_weapon_proc : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_EARTHLIVING_HEAL });
    }

    bool CheckProc(ProcEventInfo& eventInfo)
    {
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        if (!spellInfo || !eventInfo.GetHealInfo() || !eventInfo.GetActionTarget())
            return false;

        switch (spellInfo->Id)
        {
            case SPELL_SHAMAN_RIPTIDE_HEAL:
            case SPELL_SHAMAN_HEALING_WAVE_HEAL:
            case SPELL_SHAMAN_HEALING_SURGE_HEAL:
            case SPELL_SHAMAN_CHAIN_HEAL_HEAL:
                break;
            default:
                return false;
        }

        AuraEffect const* chance = GetEffect(EFFECT_1);
        return chance && roll_chance(chance->GetAmount());
    }

    void HandleProc(AuraEffect const* /*aurEff*/, ProcEventInfo& eventInfo)
    {
        PreventDefaultAction();
        ApplyEarthliving(eventInfo.GetActor(), eventInfo.GetActionTarget());
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_sha_earthliving_weapon_proc::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_sha_earthliving_weapon_proc::HandleProc, EFFECT_0, SPELL_AURA_PROC_TRIGGER_SPELL);
    }
};

// 1064 - Chain Heal: Whirling Earth 453406 makes it put Earthliving on every ally it heals at effect 1's percent, and
// the cast spends the mote.
class spell_sha_chain_heal_whirling_earth : public SpellScript
{
    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_SHAMAN_WHIRLING_EARTH_RESTO) && !IsEnhancementShaman(GetCaster());
    }

    void HandleHit(SpellEffIndex /*effIndex*/) const
    {
        AuraEffect const* whirlingEarth = GetCaster()->GetAuraEffect(SPELL_SHAMAN_WHIRLING_EARTH_RESTO, EFFECT_1);
        ApplyEarthliving(GetCaster(), GetHitUnit(), whirlingEarth ? whirlingEarth->GetAmountAsInt() : 100);
    }

    void Spend() const
    {
        GetCaster()->RemoveAurasDueToSpell(SPELL_SHAMAN_WHIRLING_EARTH_RESTO);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_sha_chain_heal_whirling_earth::HandleHit, EFFECT_0, SPELL_EFFECT_HEAL);
        AfterCast += SpellCastFn(spell_sha_chain_heal_whirling_earth::Spend);
    }
};

// 1064 - Chain Heal
// Flow of the Tides 382039: a Chain Heal the shaman casts on a target carrying its Riptide consumes the Riptide, and every heal
// of that Chain Heal is raised by effect 0's percent. The Riptide is gone before the heals land, so it gives its former
// target no Deluge.
class spell_sha_chain_heal_flow_of_the_tides : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_RIPTIDE_HEAL })
            && ValidateSpellEffect({ { SPELL_SHAMAN_FLOW_OF_THE_TIDES, EFFECT_0 } });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_SHAMAN_FLOW_OF_THE_TIDES) && !GetSpell()->IsTriggered();
    }

    void ConsumeRiptide()
    {
        Unit* shaman = GetCaster();
        Unit* target = GetExplTargetUnit();
        AuraEffect const* flow = shaman->GetAuraEffect(SPELL_SHAMAN_FLOW_OF_THE_TIDES, EFFECT_0);
        if (!target || !flow || !target->HasAura(SPELL_SHAMAN_RIPTIDE_HEAL, shaman->GetGUID()))
            return;
        target->RemoveAurasDueToSpell(SPELL_SHAMAN_RIPTIDE_HEAL, shaman->GetGUID());
        _bonusPct = flow->GetAmountAsInt();
        ShamanTalentEvent(shaman, SPELL_SHAMAN_FLOW_OF_THE_TIDES, GetSpellInfo()->Id, target, _bonusPct);
    }

    void CalculateHealing(SpellEffectInfo const& /*spellEffectInfo*/, Unit const* /*victim*/, int32& /*healing*/, int32& /*flatMod*/, float& pctMod) const
    {
        AddPct(pctMod, _bonusPct);
    }

    void Register() override
    {
        BeforeCast += SpellCastFn(spell_sha_chain_heal_flow_of_the_tides::ConsumeRiptide);
        CalcHealing += SpellCalcHealingFn(spell_sha_chain_heal_flow_of_the_tides::CalculateHealing);
    }

    int32 _bonusPct = 0;
};

// The places the shaman's Healing Rains fall: its Surging Totem's and its own (the class set's, or a Healing Rain cast).
static std::vector<Position> ShamanRains(Unit* shaman)
{
    std::vector<Position> rains;
    if (Creature const* totem = GetSurgingTotem(shaman))
        if (totem->HasAura(SPELL_SHAMAN_HEALING_RAIN))
            rains.push_back(totem->GetPosition());
    if (AreaTrigger const* rain = shaman->GetAreaTrigger(SPELL_SHAMAN_HEALING_RAIN_AT))
        rains.push_back(rain->GetPosition());
    return rains;
}

// 462486 - Downpour (talent): a Healing Rain or Surging Totem the shaman casts grants 462488, the button override. Its stacks
// (Double Dip 1252882) and its duration (Surging Totem's 455630) are modifiers of the client data.
class spell_sha_downpour_talent : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_DOWNPOUR_OVERRIDE });
    }

    static bool CheckProc(AuraScript const&, ProcEventInfo const& eventInfo)
    {
        Spell const* spell = eventInfo.GetProcSpell();
        return spell && !spell->IsTriggered()
            && (spell->GetSpellInfo()->Id == SPELL_SHAMAN_HEALING_RAIN || spell->GetSpellInfo()->Id == SPELL_SHAMAN_SURGING_TOTEM);
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo const& /*eventInfo*/) const
    {
        Unit* shaman = GetTarget();
        shaman->CastSpell(shaman, SPELL_SHAMAN_DOWNPOUR_OVERRIDE, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringAura = aurEff
        });
        ShamanTalentEvent(shaman, GetId(), SPELL_SHAMAN_DOWNPOUR_OVERRIDE, shaman, shaman->GetAuraCount(SPELL_SHAMAN_DOWNPOUR_OVERRIDE));
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_sha_downpour_talent::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_sha_downpour_talent::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 462603 - Downpour (the button Healing Rain and Surging Totem become under 462488): spends one stack and heals at each of the
// shaman's rains.
class spell_sha_downpour : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_DOWNPOUR_OVERRIDE, SPELL_SHAMAN_DOWNPOUR_HEAL });
    }

    SpellCastResult CheckRain() const
    {
        return ShamanRains(GetCaster()).empty() ? SPELL_FAILED_CANT_DO_THAT_RIGHT_NOW : SPELL_CAST_OK;
    }

    void HandleCast() const
    {
        Unit* shaman = GetCaster();
        std::vector<Position> const rains = ShamanRains(shaman);
        for (Position const& rain : rains)
            shaman->CastSpell(rain, SPELL_SHAMAN_DOWNPOUR_HEAL, CastSpellExtraArgsInit{
                .TriggerFlags = TriggerCastFlags(TRIGGERED_FULL_MASK & ~TRIGGERED_DISALLOW_PROC_EVENTS),
                .TriggeringSpell = GetSpell()
            });
        if (Aura* grant = shaman->GetAura(SPELL_SHAMAN_DOWNPOUR_OVERRIDE))
            grant->ModStackAmount(-1);
        ShamanTalentEvent(shaman, GetSpellInfo()->Id, SPELL_SHAMAN_DOWNPOUR_HEAL, shaman, int64(rains.size()));
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_sha_downpour::CheckRain);
        AfterCast += SpellCastFn(spell_sha_downpour::HandleCast);
    }
};

// 1267016 - Stormstream Totem (talent): a Riptide cast has effect 0's chance to turn the next Healing Stream Totem
// into Stormstream Totem (1267089, the button override).
class spell_sha_stormstream_totem_talent : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_STORMSTREAM_TOTEM_OVERRIDE });
    }

    bool CheckProc(AuraEffect const* aurEff, ProcEventInfo& eventInfo)
    {
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        if (!spellInfo || spellInfo->Id != SPELL_SHAMAN_RIPTIDE_HEAL || !eventInfo.GetHealInfo())
            return false;
        // the direct heal only: one roll per cast
        if (eventInfo.GetTypeMask() & PROC_FLAG_DEAL_HELPFUL_PERIODIC)
            return false;
        return roll_chance(aurEff->GetAmount());
    }

    void HandleProc(AuraEffect const* /*aurEff*/, ProcEventInfo& eventInfo)
    {
        PreventDefaultAction();
        eventInfo.GetActor()->CastSpell(eventInfo.GetActor(), SPELL_SHAMAN_STORMSTREAM_TOTEM_OVERRIDE, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK
        });
    }

    void Register() override
    {
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_sha_stormstream_totem_talent::CheckProc, EFFECT_0, SPELL_AURA_DUMMY);
        OnEffectProc += AuraEffectProcFn(spell_sha_stormstream_totem_talent::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 378081 - Nature's Swiftness
// 443454 - Ancestral Swiftness
// With Stormstream Totem 1267120 the spell that consumes the buff grants a Stormstream Totem (the override 1267089).
class spell_sha_swiftness_stormstream : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_STORMSTREAM_TOTEM_OVERRIDE, SPELL_SHAMAN_STORMSTREAM_TOTEM_SWIFTNESS });
    }

    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/) const
    {
        AuraRemoveMode const removeMode = GetTargetApplication()->GetRemoveMode();
        if (removeMode != AURA_REMOVE_BY_DEFAULT && removeMode != AURA_REMOVE_BY_EXPIRE)
            return;
        Unit* shaman = GetTarget();
        if (shaman->HasAura(SPELL_SHAMAN_STORMSTREAM_TOTEM_SWIFTNESS))
            shaman->CastSpell(shaman, SPELL_SHAMAN_STORMSTREAM_TOTEM_OVERRIDE, CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK });
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_sha_swiftness_stormstream::HandleRemove, EFFECT_0, SPELL_AURA_ADD_PCT_MODIFIER, AURA_EFFECT_HANDLE_REAL);
    }
};

// 1267068 - Stormstream Totem
// The cast spends one stack of the override 1267089 and, without 1267120, a Healing Stream Totem charge; it heals effect 1's injured
// allies (one more with Splitstream) for Stormswell 1268684. The totem 256196 heals through 1267765 -> 1267745.
class spell_sha_stormstream_totem : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_1 } })
            && ValidateSpellInfo({ SPELL_SHAMAN_STORMSWELL, SPELL_SHAMAN_STORMSTREAM_TOTEM_OVERRIDE, SPELL_SHAMAN_HEALING_STREAM_TOTEM_RESTO });
    }

    void HandleCast() const
    {
        Unit* shaman = GetCaster();
        if (Aura* grant = shaman->GetAura(SPELL_SHAMAN_STORMSTREAM_TOTEM_OVERRIDE))
            grant->ModStackAmount(-1);

        if (!shaman->HasAura(SPELL_SHAMAN_STORMSTREAM_TOTEM_SWIFTNESS))
            if (SpellInfo const* healingStream = sSpellMgr->GetSpellInfo(SPELL_SHAMAN_HEALING_STREAM_TOTEM_RESTO, shaman->GetMap()->GetDifficultyID()))
                if (healingStream->ChargeCategoryId)
                    shaman->GetSpellHistory()->ConsumeCharge(healingStream->ChargeCategoryId);

        size_t count = size_t(std::max(int32(GetEffectInfo(EFFECT_1).CalcValue(shaman)), 0));
        if (SplitstreamPct(shaman) > 0)
            ++count;
        if (!count)
            return;

        float const range = 40.0f;
        std::list<Unit*> allies;
        Trinity::AnyGroupedUnitInObjectRangeCheck check(shaman, shaman, range, true, false);
        Trinity::UnitListSearcher searcher(shaman, allies, check);
        Cell::VisitAllObjects(shaman, searcher, range);

        std::list<WorldObject*> targets;
        for (Unit* ally : allies)
            if (ally->IsAlive())
                targets.push_back(ally);
        Trinity::SelectRandomInjuredTargets(targets, count, true);

        for (WorldObject* target : targets)
            shaman->CastSpell(target->ToUnit(), SPELL_SHAMAN_STORMSWELL, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_FULL_MASK,
                .TriggeringSpell = GetSpell()
            });
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_sha_stormstream_totem::HandleCast);
    }
};

// 5394 - Healing Stream Totem, 1267068 - Stormstream Totem, 108280 - Healing Tide Totem, 98008 - Spirit Link Totem
// (Restoration). Swelling Tides 1312843: a Healing Stream or Stormstream Totem extends the shaman's active Riptides by
// effect 0's milliseconds. Lively Totems 445034: a Healing Tide, Healing Stream (or its Stormstream upgrade) or Spirit
// Link Totem casts a free instant Chain Heal on the most injured nearby ally (458221 effect 0: full effectiveness).
class spell_sha_restoration_totem_summon : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_RIPTIDE_HEAL, SPELL_SHAMAN_CHAIN_HEAL_HEAL });
    }

    bool Load() override
    {
        Player const* player = GetCaster()->ToPlayer();
        return player && player->GetPrimarySpecialization() == ChrSpecialization::ShamanRestoration;
    }

    static std::list<Unit*> GroupedAllies(Unit* shaman, float range)
    {
        std::list<Unit*> allies;
        Trinity::AnyGroupedUnitInObjectRangeCheck check(shaman, shaman, range, true, false);
        Trinity::UnitListSearcher searcher(shaman, allies, check);
        Cell::VisitAllObjects(shaman, searcher, range);
        allies.remove_if([](Unit const* ally) { return !ally->IsAlive(); });
        return allies;
    }

    void SwellingTides(Unit* shaman) const
    {
        uint32 const id = GetSpellInfo()->Id;
        if (id != SPELL_SHAMAN_HEALING_STREAM_TOTEM_RESTO && id != SPELL_SHAMAN_STORMSTREAM_TOTEM)
            return;
        AuraEffect const* swelling = shaman->GetAuraEffect(SPELL_SHAMAN_SWELLING_TIDES, EFFECT_0);
        if (!swelling || swelling->GetAmount() <= 0)
            return;

        for (Unit* ally : GroupedAllies(shaman, 100.0f))
            if (Aura* riptide = ally->GetAura(SPELL_SHAMAN_RIPTIDE_HEAL, shaman->GetGUID()))
            {
                int32 const duration = riptide->GetDuration() + swelling->GetAmount();
                if (duration > riptide->GetMaxDuration())
                    riptide->SetMaxDuration(duration);
                riptide->SetDuration(duration);
            }
    }

    void LivelyTotems(Unit* shaman) const
    {
        if (!shaman->HasAura(SPELL_SHAMAN_LIVELY_TOTEMS))
        {
            TC_LOG_DEBUG("spells.shaman", "Shaman.lively '{}' totem {}: no Lively Totems aura", shaman->GetName(), GetSpellInfo()->Id);
            return;
        }

        Unit* target = nullptr;
        for (Unit* ally : GroupedAllies(shaman, 40.0f))
            if (shaman->IsWithinLOSInMap(ally) && (!target || ally->GetHealthPct() < target->GetHealthPct()))
                target = ally;
        if (!target)
            target = shaman;

        CastSpellExtraArgs args(TRIGGERED_FULL_MASK);
        args.SetTriggeringSpell(GetSpell());
        SpellCastResult const result = shaman->CastSpell(target, SPELL_SHAMAN_CHAIN_HEAL_HEAL, args);
        TC_LOG_DEBUG("spells.shaman", "Shaman.lively '{}' totem {}: Chain Heal on '{}' result {}", shaman->GetName(), GetSpellInfo()->Id,
            target->GetName(), uint32(result));
    }

    // Spouting Spirits 462383: "Spirit Link Totem ... restores $462384s1 health to all nearby allies $m2 $Lsecond:seconds; after it is
    // dropped." Effect 1 holds the delay in seconds; 462384 heals the allies around the drop point.
    void SpoutingSpirits(Unit* shaman) const
    {
        if (GetSpellInfo()->Id != SPELL_SHAMAN_SPIRIT_LINK_TOTEM_SUMMON)
            return;
        AuraEffect const* spouting = shaman->GetAuraEffect(SPELL_SHAMAN_SPOUTING_SPIRITS, EFFECT_1);
        WorldLocation const* dest = GetExplTargetDest();
        if (!spouting || !dest)
            return;
        Position const drop = dest->GetPosition();
        shaman->m_Events.AddEventAtOffset([shaman, drop]()
        {
            shaman->CastSpell(drop, SPELL_SHAMAN_SPOUTING_SPIRITS_HEAL, CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK });
        }, Seconds(std::max<int32>(0, spouting->GetAmountAsInt())));
    }

    void HandleCast() const
    {
        Unit* shaman = GetCaster();
        SwellingTides(shaman);
        LivelyTotems(shaman);
        SpoutingSpirits(shaman);
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_sha_restoration_totem_summon::HandleCast);
    }
};

// 77226 - Mastery: Deep Healing
// Undercurrent 382194: each of the shaman's Riptides active on a group member makes its heals effect 0's percent more
// effective (its rank curve: 0.5 / 1.0).
class spell_sha_mastery_deep_healing : public AuraScript
{
    void CalcHealingDone(AuraEffect const* /*aurEff*/, Unit* /*victim*/, SpellInfo const* spellInfo, SpellEffectInfo const& spellEffectInfo, int32& /*healing*/, int32& /*flatMod*/, float& pctMod) const
    {
        if (spellEffectInfo.IsAura(SPELL_AURA_SCHOOL_ABSORB))
            return;
        Unit* shaman = GetUnitOwner();
        AuraEffect const* undercurrent = shaman->GetAuraEffect(SPELL_SHAMAN_UNDERCURRENT, EFFECT_0);
        if (!undercurrent)
            return;
        if (uint32 const riptides = CountActiveRiptides(shaman))
        {
            AddPct(pctMod, float(undercurrent->GetAmount()) * float(riptides));
            ShamanTalentEvent(shaman, SPELL_SHAMAN_UNDERCURRENT, spellInfo->Id, nullptr, int64(riptides));
        }
    }

    void Register() override
    {
        DoEffectCalcHealingDone += AuraEffectCalcHealingDoneFn(spell_sha_mastery_deep_healing::CalcHealingDone, EFFECT_1, SPELL_AURA_DUMMY);
    }
};

// 16196 - Resurgence
// A critical direct heal of Healing Wave, Riptide or Chain Heal refunds a percent of the shaman's maximum mana (101033).
// The per-spell percents are the tooltip's description variables (ShamanHealRules::ResurgenceManaPct).
class spell_sha_resurgence : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_RESURGENCE_ENERGIZE });
    }

    static float ManaPct(SpellInfo const* spellInfo)
    {
        return spellInfo ? ShamanHealRules::ResurgenceManaPct(spellInfo->Id) : 0.0f;
    }

    static bool CheckProc(AuraScript const&, AuraEffect const* /*aurEff*/, ProcEventInfo const& eventInfo)
    {
        return (eventInfo.GetHitMask() & PROC_HIT_CRITICAL) && eventInfo.GetHealInfo() && ManaPct(eventInfo.GetSpellInfo()) > 0.0f;
    }

    static void HandleProc(AuraScript const&, AuraEffect const* /*aurEff*/, ProcEventInfo const& eventInfo)
    {
        Unit* shaman = eventInfo.GetActor();
        int32 const mana = int32(CalculatePct(float(shaman->GetMaxPower(POWER_MANA)), ManaPct(eventInfo.GetSpellInfo())));
        if (mana > 0)
        {
            shaman->EnergizeBySpell(shaman, sSpellMgr->AssertSpellInfo(SPELL_SHAMAN_RESURGENCE_ENERGIZE, DIFFICULTY_NONE), mana, POWER_MANA);
            ShamanTalentEvent(shaman, SPELL_SHAMAN_RESURGENCE, eventInfo.GetSpellInfo()->Id, nullptr, mana);
        }
    }

    void Register() override
    {
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_sha_resurgence::CheckProc, EFFECT_0, SPELL_AURA_DUMMY);
        OnEffectProc += AuraEffectProcFn(spell_sha_resurgence::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 382045 - Primal Tide Core
// After effect 0's count of Riptide casts the next one also applies Riptide to another group member near the Riptide target
// (the one within 15 yd without the shaman's Riptide at the lowest health; the client data names no radius). With no such
// member the count is kept, so the first cast that has one applies it.
class spell_sha_primal_tide_core : public AuraScript
{
    static bool CheckProc(AuraScript const&, AuraEffect const* /*aurEff*/, ProcEventInfo const& eventInfo)
    {
        return eventInfo.GetSpellInfo() && eventInfo.GetSpellInfo()->Id == SPELL_SHAMAN_RIPTIDE_HEAL && eventInfo.GetActionTarget();
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo const& eventInfo)
    {
        if (_riptides < std::max(1, aurEff->GetAmountAsInt()))
        {
            ++_riptides;
            return;
        }

        Unit* shaman = eventInfo.GetActor();
        Unit* first = eventInfo.GetActionTarget();
        Unit* second = nullptr;
        for (Unit* member : ShamanGroupMembers(shaman))
            if (member != first && member->IsWithinDist(first, 15.0f) && !member->HasAura(SPELL_SHAMAN_RIPTIDE_HEAL, shaman->GetGUID())
                && (!second || member->GetHealthPct() < second->GetHealthPct()))
                second = member;
        if (!second)
            return;
        _riptides = 0;
        shaman->CastSpell(second, SPELL_SHAMAN_RIPTIDE_HEAL, CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK, .TriggeringAura = aurEff });
        ShamanTalentEvent(shaman, SPELL_SHAMAN_PRIMAL_TIDE_CORE, SPELL_SHAMAN_RIPTIDE_HEAL, second, 0);
    }

    void Register() override
    {
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_sha_primal_tide_core::CheckProc, EFFECT_0, SPELL_AURA_DUMMY);
        OnEffectProc += AuraEffectProcFn(spell_sha_primal_tide_core::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }

    int32 _riptides = 0;
};

// 381930 - Mana Spring
// A Restoration shaman's Riptide restores 404551's mana to the shaman and to effect 0's count of the nearest group members
// within 40 yd, healers first.
class spell_sha_mana_spring : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_MANA_SPRING_ENERGIZE });
    }

    static bool CheckProc(AuraScript const&, AuraEffect const* /*aurEff*/, ProcEventInfo const& eventInfo)
    {
        Player const* player = eventInfo.GetActor()->ToPlayer();
        return player && player->GetPrimarySpecialization() == ChrSpecialization::ShamanRestoration
            && eventInfo.GetSpellInfo() && eventInfo.GetSpellInfo()->Id == SPELL_SHAMAN_RIPTIDE_HEAL;
    }

    static bool IsHealer(Unit const* unit)
    {
        Player const* player = unit->ToPlayer();
        ChrSpecializationEntry const* spec = player ? player->GetPrimarySpecializationEntry() : nullptr;
        return spec && spec->Role == 1;
    }

    static void HandleProc(AuraScript const&, AuraEffect const* aurEff, ProcEventInfo const& eventInfo)
    {
        Unit* shaman = eventInfo.GetActor();
        std::vector<Unit*> allies;
        for (Unit* member : ShamanGroupMembers(shaman))
            if (member != shaman && member->GetPowerType() == POWER_MANA && member->IsWithinDist(shaman, 40.0f))
                allies.push_back(member);
        std::sort(allies.begin(), allies.end(), [shaman](Unit const* a, Unit const* b)
        {
            if (IsHealer(a) != IsHealer(b))
                return IsHealer(a);
            return shaman->GetExactDistSq(a) < shaman->GetExactDistSq(b);
        });
        if (allies.size() > size_t(std::max(0, aurEff->GetAmountAsInt())))
            allies.resize(std::max(0, aurEff->GetAmountAsInt()));
        allies.push_back(shaman);
        for (Unit* ally : allies)
        {
            shaman->CastSpell(ally, SPELL_SHAMAN_MANA_SPRING_ENERGIZE, CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK, .TriggeringAura = aurEff });
            ShamanTalentEvent(shaman, SPELL_SHAMAN_MANA_SPRING, SPELL_SHAMAN_MANA_SPRING_ENERGIZE, ally, 0);
        }
    }

    void Register() override
    {
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_sha_mana_spring::CheckProc, EFFECT_0, SPELL_AURA_DUMMY);
        OnEffectProc += AuraEffectProcFn(spell_sha_mana_spring::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 77472 - Healing Wave, 1064 - Chain Heal
// Coalescing Water 470076: each cast adds a stack of 470077 (the next Riptide's initial heal raised; the stack drops on that
// Riptide through its spell_proc row).
class spell_sha_coalescing_water : public SpellScript
{
    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_SHAMAN_COALESCING_WATER);
    }

    void HandleCast() const
    {
        GetCaster()->CastSpell(GetCaster(), SPELL_SHAMAN_COALESCING_WATER_BUFF, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringSpell = GetSpell()
        });
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_sha_coalescing_water::HandleCast);
    }
};

// 77472 - Healing Wave, 1064 - Chain Heal
// Logs the cast's real time (prepare to cast) beside the spell's computed cast time and Tidal Waves 53390 (a Bots.log line).
class spell_sha_resto_cast_time_log : public SpellScript
{
    bool Load() override
    {
        return GetCaster()->IsPlayer();
    }

    void OnPrecast() override
    {
        _startMs = getMSTime();
        Aura const* tidal = GetCaster()->GetAura(SPELL_SHAMAN_TIDAL_WAVES);
        _tidal = tidal != nullptr;
        _stacksAtStart = tidal ? uint32(tidal->GetStackAmount()) : 0u;
    }

    void HandleBeforeCast() const
    {
        Unit* caster = GetCaster();
        Aura const* tidal = caster->GetAura(SPELL_SHAMAN_TIDAL_WAVES);
        float const haste = caster->m_unitData->ModCastingSpeed;
        TC_LOG_DEBUG("spells.shaman", "Shaman.cast_time '{}' spell {} triggered {} real_ms {} computed_ms {} hasted_base_ms {} tidal_waves_at_start {} stacks_at_start {} tidal_waves_at_cast {} stacks {} charges {} mod_applied {}",
            caster->GetName(), GetSpellInfo()->Id, GetSpell()->IsTriggered() ? 1 : 0, getMSTimeDiff(_startMs, getMSTime()), GetSpell()->GetCastTime(),
            int32(float(GetSpellInfo()->CalcCastTime()) * haste), _tidal ? 1 : 0, _stacksAtStart, tidal ? 1 : 0,
            tidal ? uint32(tidal->GetStackAmount()) : 0u, tidal ? uint32(tidal->GetCharges()) : 0u,
            tidal && GetSpell()->m_appliedMods.contains(const_cast<Aura*>(tidal)) ? 1 : 0);
    }

    void Register() override
    {
        BeforeCast += SpellCastFn(spell_sha_resto_cast_time_log::HandleBeforeCast);
    }

    uint32 _startMs = 0;
    bool _tidal = false;
    uint32 _stacksAtStart = 0;
};

// 61295 - Riptide
// Torrent 200072: effect 1's percent more critical strike chance on the initial heal (its effect 0 raises the heal itself).
class spell_sha_riptide_torrent : public SpellScript
{
    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_SHAMAN_TORRENT);
    }

    void CalcCritChance(Unit const* /*victim*/, float& critChance) const
    {
        if (AuraEffect const* torrent = GetCaster()->GetAuraEffect(SPELL_SHAMAN_TORRENT, EFFECT_1))
            critChance += float(torrent->GetAmount());
    }

    void Register() override
    {
        OnCalcCritChance += SpellOnCalcCritChanceFn(spell_sha_riptide_torrent::CalcCritChance);
    }
};

// 61295 - Riptide
// Unleash Life 73685 also raises the direct heal of the Riptide that spends it (spell_proc); its spell modifier's class mask names
// Chain Heal and Healing Wave only.
class spell_sha_riptide_unleash_life : public SpellScript
{
    static constexpr uint32 UnleashLife = 73685;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { UnleashLife, EFFECT_1 } });
    }

    void CalculateHealing(SpellEffectInfo const& /*spellEffectInfo*/, Unit const* /*victim*/, int32& /*healing*/, int32& /*flatMod*/, float& pctMod) const
    {
        if (GetSpell()->IsTriggered())
            return;
        if (AuraEffect const* unleashLife = GetCaster()->GetAuraEffect(UnleashLife, EFFECT_1))
            AddPct(pctMod, unleashLife->GetAmount());
    }

    void Register() override
    {
        CalcHealing += SpellCalcHealingFn(spell_sha_riptide_unleash_life::CalculateHealing);
    }
};

// 1064 - Chain Heal
// Totemic Rebound 445025 (not Enhancement): once Chain Heal reaches its last target it jumps to a totem of the shaman within
// 20 yd of that target (458357 effect 2's radius), and the totem casts Chain Heal 458357 on the most injured group member
// within its 40 yd range, on a party at full health too.
class spell_sha_chain_heal_totemic_rebound : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_TOTEMIC_REBOUND_CHAIN_HEAL });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_SHAMAN_TOTEMIC_REBOUND_TALENT) && !IsEnhancementShaman(GetCaster());
    }

    void RecordLastTarget(std::list<WorldObject*>& targets)
    {
        if (!targets.empty())
            _last = targets.back()->GetGUID();
    }

    void HandleCast() const
    {
        Unit* shaman = GetCaster();
        Unit* last = _last.IsEmpty() ? nullptr : ObjectAccessor::GetUnit(*shaman, _last);
        if (!last)
            return;
        Creature* totem = nullptr;
        for (Creature* candidate : ShamanTotems(shaman))
            if (candidate->IsWithinDist(last, 20.0f) && (!totem || candidate->GetExactDistSq(last) < totem->GetExactDistSq(last)))
                totem = candidate;
        if (!totem)
            return;
        Unit* target = nullptr;
        for (Unit* member : ShamanGroupMembers(shaman))
            if (member->IsWithinDist(totem, 40.0f) && totem->IsWithinLOSInMap(member)
                && (!target || member->GetHealthPct() < target->GetHealthPct()))
                target = member;
        if (!target)
            return;
        totem->CastSpell(target, SPELL_SHAMAN_TOTEMIC_REBOUND_CHAIN_HEAL, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringSpell = GetSpell()
        });
        ShamanTalentEvent(shaman, SPELL_SHAMAN_TOTEMIC_REBOUND_TALENT, SPELL_SHAMAN_TOTEMIC_REBOUND_CHAIN_HEAL, target, totem->GetEntry());
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_sha_chain_heal_totemic_rebound::RecordLastTarget, EFFECT_0, TARGET_UNIT_TARGET_CHAINHEAL_ALLY);
        AfterCast += SpellCastFn(spell_sha_chain_heal_totemic_rebound::HandleCast);
    }

    ObjectGuid _last;
};

// 445031 - Wind Barrier
// While a totem of the shaman stands, it grants the shaman a 457387 shield absorbing effect 0's percent of maximum health,
// once per 457390 (30 sec).
class spell_sha_wind_barrier : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_WIND_BARRIER_ABSORB, SPELL_SHAMAN_WIND_BARRIER_COOLDOWN });
    }

    void HandleHeartbeat() const
    {
        Unit* shaman = GetUnitOwner();
        AuraEffect const* barrier = GetEffect(EFFECT_0);
        if (!barrier || !shaman->IsAlive() || shaman->HasAura(SPELL_SHAMAN_WIND_BARRIER_COOLDOWN) || ShamanTotems(shaman).empty())
            return;
        int32 const absorb = int32(CalculatePct(float(shaman->GetMaxHealth()), float(barrier->GetAmount())));
        shaman->CastSpell(shaman, SPELL_SHAMAN_WIND_BARRIER_ABSORB, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .SpellValueOverrides = { { SPELLVALUE_BASE_POINT0, absorb } }
        });
        shaman->CastSpell(shaman, SPELL_SHAMAN_WIND_BARRIER_COOLDOWN, CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK });
        ShamanTalentEvent(shaman, SPELL_SHAMAN_WIND_BARRIER, SPELL_SHAMAN_WIND_BARRIER_ABSORB, shaman, absorb);
    }

    void Register() override
    {
        OnHeartbeat += AuraHeartbeatFn(spell_sha_wind_barrier::HandleHeartbeat);
    }
};

// 98017 - Spirit Link (the Spirit Link Totem's periodic aura on itself)
// Every tick the health of the group members carrying the totem's 98007 is redistributed so each ends at the same percent
// of its maximum health.
class spell_sha_spirit_link : public AuraScript
{
    void HandlePeriodic(AuraEffect const* /*aurEff*/) const
    {
        Unit* totem = GetTarget();
        Unit* shaman = totem->GetOwner();
        if (!shaman)
            return;
        std::vector<Unit*> linked;
        uint64 health = 0;
        uint64 maxHealth = 0;
        for (Unit* member : ShamanGroupMembers(shaman))
            if (member->HasAura(SPELL_SHAMAN_SPIRIT_LINK_TOTEM_AURA, totem->GetGUID()))
            {
                linked.push_back(member);
                health += member->GetHealth();
                maxHealth += member->GetMaxHealth();
            }
        if (linked.size() < 2 || !maxHealth)
            return;
        double const pct = double(health) / double(maxHealth);
        SpellInfo const* const link = sSpellMgr->GetSpellInfo(SPELL_SHAMAN_SPIRIT_LINK, GetCastDifficulty());
        for (Unit* member : linked)
        {
            uint64 const shared = std::max<uint64>(1, uint64(double(member->GetMaxHealth()) * pct));
            uint64 const before = member->GetHealth();
            if (!link || shared <= before)
            {
                member->SetHealth(shared);
                continue;
            }
            // What a member is given is a heal of the totem, in the combat log and the healing done.
            HealInfo given(totem, member, uint32(shared - before), link, link->GetSchoolMask());
            Unit::DealHeal(given);
            BotAI::NoteHealDone(given, false, true);
            totem->SendHealSpellLog(given);
        }
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_sha_spirit_link::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }
};


// 379 - Earth Shield (heal), 204290 - Earth Shield (heal, Elemental Orbit)
// Earthen Harmony 382020: "Earth Shield's healing is increased by up to $s1% as its target's health decreases. Maximum benefit is
// reached below $s2% health." The bonus grows linearly from none at full health to effect 0's percent at effect 1's health.
class spell_sha_earthen_harmony : public SpellScript
{
    static constexpr uint32 SPELL_SHAMAN_EARTHEN_HARMONY = 382020;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_SHAMAN_EARTHEN_HARMONY, EFFECT_1 } });
    }

    void CalculateHarmonyHealing(SpellEffectInfo const& /*spellEffectInfo*/, Unit const* victim, int32& /*healing*/, int32& /*flatMod*/, float& pctMod) const
    {
        Unit const* shaman = GetOriginalCaster();
        if (!shaman || !victim)
            return;
        Aura const* harmony = shaman->GetAura(SPELL_SHAMAN_EARTHEN_HARMONY);
        if (!harmony)
            return;
        float const maxPct = float(harmony->GetEffect(EFFECT_0)->GetAmount());
        float const floorHealth = float(harmony->GetEffect(EFFECT_1)->GetAmount());
        float const missing = std::clamp((100.0f - victim->GetHealthPct()) / std::max(1.0f, 100.0f - floorHealth), 0.0f, 1.0f);
        AddPct(pctMod, maxPct * missing);
    }

    void Register() override
    {
        CalcHealing += SpellCalcHealingFn(spell_sha_earthen_harmony::CalculateHarmonyHealing);
    }
};

enum ShamanPurifySpiritSpells
{
    SPELL_SHAMAN_IMPROVED_PURIFY_SPIRIT = 383016
};

// 77130 - Purify Spirit: its Curse dispel effects carry no points; Improved Purify Spirit (383016, a dummy aura) gives them the
// cure's full dispel count
class spell_sha_purify_spirit : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_IMPROVED_PURIFY_SPIRIT });
    }

    void CompleteDispel(SpellEffIndex /*effIndex*/)
    {
        if (GetEffectValue() <= 0.0 && GetCaster()->HasAura(SPELL_SHAMAN_IMPROVED_PURIFY_SPIRIT))
            SetEffectValue(100.0);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_sha_purify_spirit::CompleteDispel, EFFECT_ALL, SPELL_EFFECT_DISPEL);
    }
};

void AddSC_shaman_spell_scripts()
{
    RegisterSpellScript(spell_sha_purify_spirit);
    RegisterSpellScript(spell_sha_earthen_harmony);
    RegisterSpellScript(spell_sha_whirling_water);
    RegisterSpellScript(spell_sha_surging_totem_tremor);
    RegisterSpellScript(spell_sha_surging_totem_recall);
    RegisterSpellScript(spell_sha_surging_totem_periodic);
    RegisterSpellScript(spell_sha_cast_effectiveness);
    RegisterSpellScript(spell_sha_sundering_totemic);
    RegisterSpellScript(spell_sha_lava_lash_totemic);
    RegisterSpellScript(spell_sha_stormstrike_elemental_assault);
    RegisterSpellScript(spell_sha_searing_volley);
    RegisterSpellScript(spell_sha_fire_nova_short_circuit);
    RegisterSpellScript(spell_sha_crash_lightning_short_circuit);
    RegisterSpellScript(spell_sha_primordial_lightning);
    RegisterSpellScript(spell_sha_primordial_storm_talent);
    RegisterSpellScript(spell_sha_primordial_storm);
    RegisterSpellScript(spell_sha_voltaic_blaze_fire_nova);
    RegisterSpellScript(spell_sha_burning_core);
    RegisterSpellScript(spell_sha_totemic_rebound);
    RegisterSpellScript(spell_sha_feral_spirit_elemental);
    RegisterSpellScript(spell_sha_ride_the_lightning);
    RegisterSpellScript(spell_sha_ride_the_lightning_chain);
    RegisterSpellScript(spell_sha_surging_totem_whirling_elements);
    RegisterSpellScript(spell_sha_whirling_air);
    RegisterSpellScript(spell_sha_skyfury);
    RegisterSpellScript(spell_sha_power_of_the_maelstrom);
    RegisterSpellScript(spell_sha_power_of_the_maelstrom_consumed);
    RegisterSpellScript(spell_sha_inundate);
    RegisterSpellScript(spell_sha_aftershock);
    RegisterSpellScript(spell_sha_ancestral_guidance);
    RegisterSpellScript(spell_sha_ancestral_guidance_heal);
    RegisterSpellScript(spell_sha_arctic_snowstorm);
    RegisterSpellScript(spell_sha_artifact_gathering_storms);
    RegisterSpellScript(spell_sha_ascendance_restoration);
    RegisterSpellScript(spell_sha_ashen_catalyst);
    RegisterSpellScript(spell_sha_chain_lightning_crash_lightning);
    RegisterSpellScript(spell_sha_chain_lightning_energize);
    RegisterSpellScript(spell_sha_chain_lightning_overload);
    RegisterSpellScript(spell_sha_converging_storms);
    RegisterSpellScriptWithArgs(spell_sha_delayed_stormstrike_mod_charge_drop_proc, "spell_sha_converging_storms_buff");
    RegisterSpellScript(spell_sha_crash_lightning);
    RegisterSpellScript(spell_sha_crash_lightning_weapon);
    RegisterSpellScript(spell_sha_crash_lightning_unleashed);
    RegisterSpellScript(spell_sha_deeply_rooted_elements);
    RegisterSpellScript(spell_sha_deluge);
    RegisterSpellScript(spell_sha_doom_winds);
    RegisterSpellScript(spell_sha_doom_winds_legendary);
    RegisterSpellScript(spell_sha_downpour);
    RegisterSpellScript(spell_sha_downpour_heal);
    RegisterSpellScript(spell_sha_downpour_talent);
    RegisterSpellScript(spell_sha_earth_shield);
    RegisterSpellScript(spell_sha_earth_shock);
    RegisterSpellScript(spell_sha_earthen_rage_passive);
    RegisterSpellScript(spell_sha_earthen_rage_proc_aura);
    RegisterAreaTriggerAI(areatrigger_sha_earthquake);
    RegisterSpellScript(spell_sha_earthquake);
    RegisterSpellScript(spell_sha_earthquake_tick);
    RegisterSpellScript(spell_sha_elemental_blast);
    RegisterSpellScript(spell_sha_elemental_weapons);
    RegisterSpellScript(spell_sha_encasing_cold);
    RegisterSpellScript(spell_sha_feral_lunge);
    RegisterSpellScript(spell_sha_feral_lunge_damage);
    RegisterSpellScript(spell_sha_fire_nova);
    RegisterSpellScript(spell_sha_flame_shock_fire_nova_enabler);
    RegisterSpellScript(spell_sha_flametongue_weapon);
    RegisterSpellScript(spell_sha_flametongue_weapon_aura);
    RegisterSpellScript(spell_sha_hailstorm);
    RegisterSpellScript(spell_sha_healing_rain);
    RegisterSpellScript(spell_sha_stream_totem_periodic);
    RegisterSpellScript(spell_sha_ancestral_awakening);
    RegisterSpellScript(spell_sha_condensation);
    RegisterSpellScript(spell_sha_ancestral_awakening_heal);
    RegisterSpellScript(spell_sha_healing_rain_areatrigger);
    RegisterSpellScript(spell_sha_healing_rain_target_limit);
    RegisterSpellScript(spell_sha_surging_totem);
    RegisterSpellScript(spell_sha_totemic_projection);
    RegisterSpellScript(spell_sha_earth_shield_aura);
    RegisterSpellScript(spell_sha_earth_shield_elemental_orbit);
    RegisterSpellScript(spell_sha_instinctive_imbuements);
    RegisterSpellScript(spell_sha_lightning_capacitor);
    RegisterSpellScript(spell_sha_lightning_shield_capacitor);
    RegisterSpellScript(spell_sha_healing_stream_totem_heal);
    RegisterSpellScript(spell_sha_stormstream_totem_heal);
    RegisterSpellScript(spell_sha_healing_wave);
    RegisterSpellScript(spell_sha_healing_tide_totem);
    RegisterSpellScript(spell_sha_totem_group_heal);
    RegisterSpellScript(spell_sha_poison_cleansing_totem);
    RegisterSpellScript(spell_sha_tidecallers_guard);
    RegisterSpellScript(spell_sha_earthliving_heal);
    RegisterSpellScript(spell_sha_earthliving_weapon);
    RegisterSpellScript(spell_sha_earthliving_weapon_proc);
    RegisterSpellScript(spell_sha_chain_heal_whirling_earth);
    RegisterSpellScript(spell_sha_stormstream_totem_talent);
    RegisterSpellScript(spell_sha_swiftness_stormstream);
    RegisterSpellScript(spell_sha_stormstream_totem);
    RegisterSpellScript(spell_sha_restoration_totem_summon);
    RegisterSpellScript(spell_sha_mastery_deep_healing);
    RegisterSpellScript(spell_sha_resurgence);
    RegisterSpellScript(spell_sha_primal_tide_core);
    RegisterSpellScript(spell_sha_mana_spring);
    RegisterSpellScript(spell_sha_coalescing_water);
    RegisterSpellScript(spell_sha_resto_cast_time_log);
    RegisterSpellScript(spell_sha_riptide_torrent);
    RegisterSpellScript(spell_sha_riptide_unleash_life);
    RegisterSpellScript(spell_sha_chain_heal_totemic_rebound);
    RegisterSpellScript(spell_sha_wind_barrier);
    RegisterSpellScript(spell_sha_spirit_link);
    RegisterSpellScript(spell_sha_hot_hand);
    RegisterSpellScript(spell_sha_ice_strike);
    RegisterSpellScript(spell_sha_ice_strike_proc);
    RegisterSpellScript(spell_sha_icefury);
    RegisterSpellScript(spell_sha_item_lightning_shield);
    RegisterSpellScript(spell_sha_item_lightning_shield_trigger);
    RegisterSpellScript(spell_sha_item_mana_surge);
    RegisterSpellScript(spell_sha_item_t6_trinket);
    RegisterSpellScript(spell_sha_item_t10_elemental_2p_bonus);
    RegisterSpellScript(spell_sha_item_t18_elemental_4p_bonus);
    RegisterSpellScript(spell_sha_lava_burst);
    RegisterSpellScript(spell_sha_lava_crit_chance);
    RegisterSpellScript(spell_sha_lava_lash);
    RegisterSpellScript(spell_sha_lava_surge);
    RegisterSpellScript(spell_sha_lava_surge_proc);
    RegisterSpellScript(spell_sha_lightning_bolt);
    RegisterSpellScript(spell_sha_lightning_bolt_overload);
    RegisterSpellScript(spell_sha_liquid_magma_totem);
    RegisterSpellScript(spell_sha_maelstrom_weapon);
    RegisterSpellScript(spell_sha_maelstrom_weapon_proc);
    RegisterSpellScript(spell_sha_stormkeeper_empowered);
    RegisterSpellScript(spell_sha_mastery_elemental_overload);
    RegisterSpellScript(spell_sha_mastery_elemental_overload_proc);
    RegisterSpellScript(spell_sha_molten_assault);
    RegisterSpellScript(spell_sha_molten_thunder);
    RegisterSpellScript(spell_sha_molten_thunder_sundering);
    RegisterSpellScript(spell_sha_natures_guardian);
    RegisterSpellScript(spell_sha_path_of_flames_spread);
    RegisterSpellScript(spell_sha_primordial_wave);
    RegisterSpellScript(spell_sha_restorative_mists);
    RegisterSpellScript(spell_sha_spirit_wolf);
    RegisterSpellScript(spell_sha_stormblast);
    RegisterSpellScript(spell_sha_stormblast_damage);
    RegisterSpellScript(spell_sha_stormblast_proc);
    RegisterSpellScriptWithArgs(spell_sha_stormflurry, "spell_sha_artifact_stormflurry_stormstrike",
        SPELL_SHAMAN_STORMFLURRY_ARTIFACT, SPELL_SHAMAN_STORMSTRIKE_DAMAGE_MAIN_HAND, SPELL_SHAMAN_STORMSTRIKE_DAMAGE_OFF_HAND);
    RegisterSpellScriptWithArgs(spell_sha_stormflurry, "spell_sha_artifact_stormflurry_windstrike",
        SPELL_SHAMAN_STORMFLURRY_ARTIFACT, SPELL_SHAMAN_WINDSTRIKE_DAMAGE_MAIN_HAND, SPELL_SHAMAN_WINDSTRIKE_DAMAGE_OFF_HAND);
    RegisterSpellScriptWithArgs(spell_sha_stormflurry, "spell_sha_stormflurry_stormstrike",
        SPELL_SHAMAN_STORMFLURRY, SPELL_SHAMAN_STORMSTRIKE_DAMAGE_MAIN_HAND, SPELL_SHAMAN_STORMSTRIKE_DAMAGE_OFF_HAND);
    RegisterSpellScriptWithArgs(spell_sha_stormflurry, "spell_sha_stormflurry_windstrike",
        SPELL_SHAMAN_STORMFLURRY, SPELL_SHAMAN_WINDSTRIKE_DAMAGE_MAIN_HAND, SPELL_SHAMAN_WINDSTRIKE_DAMAGE_OFF_HAND);
    RegisterSpellScript(spell_sha_stormflurry_damage);
    RegisterSpellScript(spell_sha_storm_elemental_wind_gust);
    RegisterSpellScript(spell_sha_stormfury_damage);
    RegisterSpellScript(spell_sha_stormsurge);
    RegisterSpellScriptWithArgs(spell_sha_delayed_stormstrike_mod_charge_drop_proc, "spell_sha_stormsurge_proc");
    RegisterSpellScript(spell_sha_stormweaver);
    RegisterSpellScript(spell_sha_swirling_maelstrom);
    RegisterSpellScript(spell_sha_tidal_waves);
    RegisterSpellScript(spell_sha_tidal_waves_buff_log);
    RegisterSpellScript(spell_sha_t3_6p_bonus);
    RegisterSpellScript(spell_sha_t3_8p_bonus);
    RegisterSpellScript(spell_sha_t8_elemental_4p_bonus);
    RegisterSpellScript(spell_sha_t9_elemental_4p_bonus);
    RegisterSpellScript(spell_sha_t10_elemental_4p_bonus);
    RegisterSpellScript(spell_sha_t10_restoration_4p_bonus);
    RegisterSpellScript(spell_sha_crash_lightning_discharge);
    RegisterSpellScript(spell_sha_thorims_invocation);
    RegisterSpellScript(spell_sha_thorims_invocation_primer);
    RegisterSpellScript(spell_sha_thorims_invocation_trigger);
    RegisterSpellScript(spell_sha_thorims_invocation_doom_winds);
    RegisterSpellScript(spell_sha_unlimited_power);
    RegisterSpellScript(spell_sha_undulation_passive);
    RegisterSpellScript(spell_sha_unrelenting_storms);
    RegisterSpellScript(spell_sha_flame_shock_energize);
    RegisterSpellScript(spell_sha_voltaic_blaze);
    RegisterSpellScript(spell_sha_voltaic_blaze_aura);
    RegisterSpellScript(spell_sha_voltaic_blaze_nature_damage);
    RegisterSpellScript(spell_sha_voltaic_blaze_talent);
    RegisterSpellScript(spell_sha_purging_flames);
    RegisterSpellScript(spell_sha_purging_flames_buff);
    RegisterSpellScript(spell_sha_windfury_weapon);
    RegisterSpellScript(spell_sha_windfury_weapon_proc);
    RegisterSpellScript(spell_sha_windveil);
    RegisterSpellScript(spell_sha_brimming_with_life);
    RegisterSpellScript(spell_sha_call_of_the_ancestors_trigger);
    RegisterSpellScript(spell_sha_stormkeeper_summons);
    RegisterSpellScript(spell_sha_ascendance_call_of_fire);
    RegisterSpellAndAuraScriptPair(spell_sha_earth_elemental, spell_sha_earth_elemental_aura);
    RegisterSpellScript(spell_sha_spiritwalkers_momentum);
    RegisterSpellScript(spell_sha_ancestral_swiftness_ancestor);
    RegisterSpellScript(spell_sha_ancestors_heal);
    RegisterSpellScript(spell_sha_mystic_knowledge);
    RegisterSpellScript(spell_sha_hydrobubble);
    RegisterSpellScript(spell_sha_master_of_the_elements_buff);
    RegisterSpellScript(spell_sha_tempest_maelstrom_spent);
    RegisterSpellScript(spell_sha_tempest_consume_override);
    RegisterSpellScript(spell_sha_arc_discharge);
    RegisterSpellScript(spell_sha_conductive_energy);
    RegisterSpellScript(spell_sha_conductive_energy_trigger);
    RegisterSpellScript(spell_sha_lightning_rod_damage);
    RegisterSpellScript(spell_sha_tempest_secondary_targets);
    RegisterSpellScript(spell_sha_lightning_strikes);
    RegisterSpellScript(spell_sha_lightning_strikes_spend);
    RegisterSpellScript(spell_sha_overcharge);
    RegisterSpellScript(spell_sha_stormkeeper_stacks);
    RegisterSpellScript(spell_sha_ascendance_elemental);
    RegisterSpellScript(spell_sha_ascendance_lava_burst_damage);
    RegisterSpellScript(spell_sha_elemental_set_4pc_flowing_elements);
    RegisterSpellScript(spell_sha_flowing_elements);
    RegisterSpellScript(spell_sha_restoration_set_2pc);
    RegisterSpellScript(spell_sha_chain_heal_flow_of_the_tides);
    RegisterSpellScript(spell_sha_lively_totems_restoration);
    RegisterSpellScript(spell_sha_ancestor_lava_burst);
    RegisterSpellScript(spell_sha_ancestor_chain_lightning);
    RegisterSpellScript(spell_sha_elemental_critical_damage);
    RegisterCreatureAI(npc_sha_ancestor);
    RegisterCreatureAI(npc_sha_elemental_guardian);
    RegisterCreatureAI(npc_sha_earth_elemental);
    RegisterAreaTriggerAI(areatrigger_sha_arctic_snowstorm);
    RegisterAreaTriggerAI(areatrigger_sha_wind_rush_totem);
}
