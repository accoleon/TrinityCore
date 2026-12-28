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
 * Scripts for spells with SPELLFAMILY_DEMONHUNTER and SPELLFAMILY_GENERIC spells used by demon hunter players.
 * Ordered alphabetically using scriptname.
 * Scriptnames of files in this file should be prefixed with "spell_dh_".
 */

#include "AreaTrigger.h"
#include "AreaTriggerAI.h"
#include "CellImpl.h"
#include "CombatManager.h"
#include "Containers.h"
#include "DB2Stores.h"
#include "GameTime.h"
#include "GridNotifiersImpl.h"
#include "Log.h"
#include "Map.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "PathGenerator.h"
#include "Group.h"
#include "Player.h"
#include "ScriptMgr.h"
#include "Spell.h"
#include "SpellAuraEffects.h"
#include "SpellAuras.h"
#include "SpellHistory.h"
#include "SpellMgr.h"
#include "SpellScript.h"
#include "TaskScheduler.h"
#include "WorldSession.h"
#include <deque>
#include <map>
#include <mutex>
#include <numeric>
#include <set>
#include <unordered_map>

enum DemonHunterSpells
{
    SPELL_DH_ABYSSAL_STRIKE                        = 207550,
    SPELL_DH_ANNIHILATION                          = 201427,
    SPELL_DH_ANNIHILATION_MH                       = 227518,
    SPELL_DH_ANNIHILATION_OH                       = 201428,
    SPELL_DH_ARMY_UNTO_ONESELF                     = 442714,
    SPELL_DH_AWAKEN_THE_DEMON_WITHIN_CD            = 207128,
    SPELL_DH_BLADE_WARD                            = 442715,
    SPELL_DH_BLUR                                  = 212800,
    SPELL_DH_BLUR_TRIGGER                          = 198589,
    SPELL_DH_BURN_IT_OUT_TALENT                    = 1266316,
    SPELL_DH_BURN_IT_OUT_DISPEL                    = 1266618,
    SPELL_DH_BURNING_ALIVE                         = 207739,
    SPELL_DH_BURNING_ALIVE_TARGET_SELECTOR         = 207760,
    SPELL_DH_BURNING_HATRED                        = 320374,
    SPELL_DH_CALCIFIED_SPIKES_TALENT               = 389720,
    SPELL_DH_CALCIFIED_SPIKES_MOD_DAMAGE           = 391171,
    SPELL_DH_CHAOS_NOVA                            = 179057,
    SPELL_DH_CHAOS_STRIKE                          = 162794,
    SPELL_DH_CHAOS_STRIKE_ENERGIZE                 = 193840,
    SPELL_DH_CHAOS_STRIKE_MH                       = 222031,
    SPELL_DH_CHAOS_STRIKE_OH                       = 199547,
    SPELL_DH_CHAOS_THEORY_TALENT                   = 389687,
    SPELL_DH_CHAOS_THEORY_CRIT                     = 390195,
    SPELL_DH_CHAOTIC_TRANSFORMATION                = 388112,
    SPELL_DH_CHARRED_WARBLADES_HEAL                = 213011,
    SPELL_DH_COLLECTIVE_ANGUISH                    = 390152,
    SPELL_DH_COLLECTIVE_ANGUISH_EYE_BEAM           = 391057,
    SPELL_DH_COLLECTIVE_ANGUISH_EYE_BEAM_DAMAGE    = 391058,
    SPELL_DH_COLLECTIVE_ANGUISH_FEL_DEVASTATION    = 393831,
    SPELL_DH_CONSUME_ENERGIZE                      = 1261710,
    SPELL_DH_DEVOUR_ENERGIZE                       = 1288123,
    SPELL_DH_CONSUME_MAGIC                         = 1277738,
    SPELL_DH_CONSUME_SOUL_DEVOURER                 = 1223423,
    SPELL_DH_CONSUME_SOUL_HAVOC_DEMON              = 228556,
    SPELL_DH_CONSUME_SOUL_HAVOC_LESSER             = 228542,
    SPELL_DH_CONSUME_SOUL_HAVOC_SHATTERED          = 228540,
    SPELL_DH_CONSUME_SOUL_VENGEANCE_DEMON          = 210050,
    SPELL_DH_CONSUME_SOUL_VENGEANCE_LESSER         = 208014,
    SPELL_DH_CONSUME_SOUL_VENGEANCE_SHATTERED      = 210047,
    SPELL_DH_CULL_DAMAGE                           = 1245455,
    SPELL_DH_CYCLE_OF_HATRED_TALENT                = 258887,
    SPELL_DH_CYCLE_OF_HATRED_COOLDOWN_REDUCTION    = 1214887,
    SPELL_DH_CYCLE_OF_HATRED_REMOVE_STACKS         = 1214890,
    SPELL_DH_DARKGLARE_BOON                        = 389708,
    SPELL_DH_DARKGLARE_BOON_ENERGIZE               = 391345,
    SPELL_DH_DARKNESS                              = 196718,
    SPELL_DH_DARKNESS_ABSORB                       = 209426,
    SPELL_DH_DEFLECTING_SPIKES                     = 321028,
    SPELL_DH_DEMON_BLADES_DMG                      = 203796,
    SPELL_DH_DEMON_SPIKES                          = 203819,
    SPELL_DH_DEMON_SPIKES_TRIGGER                  = 203720,
    SPELL_DH_DEMONIC                               = 213410,
    SPELL_DH_DEMONIC_APPETITE                      = 206478,
    SPELL_DH_DEMONIC_APPETITE_ENERGIZE             = 210041,
    SPELL_DH_DEMONIC_ORIGINS                       = 235893,
    SPELL_DH_DEMONIC_ORIGINS_BUFF                  = 235894,
    SPELL_DH_DEMONIC_TRAMPLE_DMG                   = 208645,
    SPELL_DH_DEMONIC_TRAMPLE_STUN                  = 213491,
    SPELL_DH_DEMONS_BITE                           = 162243,
    SPELL_DH_DEVOURERS_BITE                        = 1241532,
    SPELL_DH_ELYSIAN_DECREE                        = 306830,
    SPELL_DH_ELYSIAN_DECREE_AOE                    = 307046,
    SPELL_DH_ENDURING_TORMENT_BUFF                 = 453314,
    SPELL_DH_ERADICATE_DAMAGE                      = 1225827,
    SPELL_DH_ERADICATE_DAMAGE_METAMORPHOSIS        = 1279200,
    SPELL_DH_ERADICATE_ENABLER                     = 1239524,
    SPELL_DH_ERADICATE_TALENT                      = 1226033,
    SPELL_DH_ESSENCE_BREAK_DEBUFF                  = 320338,
    SPELL_DH_EYE_BEAM                              = 198013,
    SPELL_DH_EYE_BEAM_DAMAGE                       = 198030,
    SPELL_DH_EYE_OF_LEOTHERAS_DMG                  = 206650,
    SPELL_DH_FEAST_OF_SOULS                        = 207697,
    SPELL_DH_FEAST_OF_SOULS_DEVOURER_BUFF          = 1232310,
    SPELL_DH_FEAST_OF_SOULS_DEVOURER_TALENT        = 1237270,
    SPELL_DH_FEAST_OF_SOULS_PERIODIC_HEAL          = 207693,
    SPELL_DH_FEED_THE_DEMON                        = 218612,
    SPELL_DH_FEL_BARRAGE                           = 211053,
    SPELL_DH_FEL_BARRAGE_DMG                       = 211052,
    SPELL_DH_FEL_BARRAGE_PROC                      = 222703,
    SPELL_DH_FEL_DEVASTATION                       = 212084,
    SPELL_DH_FEL_DEVASTATION_DMG                   = 212105,
    SPELL_DH_FEL_DEVASTATION_HEAL                  = 212106,
    SPELL_DH_FEL_FLAME_FORTIFICATION_TALENT        = 389705,
    SPELL_DH_FEL_FLAME_FORTIFICATION_MOD_DAMAGE    = 393009,
    SPELL_DH_FEL_RUSH                              = 195072,
    SPELL_DH_FEL_RUSH_DMG                          = 192611,
    SPELL_DH_FEL_RUSH_GROUND                       = 197922,
    SPELL_DH_FEL_RUSH_WATER_AIR                    = 197923,
    SPELL_DH_FELBLADE                              = 232893,
    SPELL_DH_FELBLADE_CHARGE                       = 213241,
    SPELL_DH_FELBLADE_COOLDOWN_RESET_PROC_HAVOC    = 236167,
    SPELL_DH_FELBLADE_COOLDOWN_RESET_PROC_VENGEANCE= 203557,
    SPELL_DH_FELBLADE_COOLDOWN_RESET_PROC_VISUAL   = 204497,
    SPELL_DH_FELBLADE_DAMAGE                       = 213243,
    SPELL_DH_FIERY_BRAND                           = 204021,
    SPELL_DH_FIERY_BRAND_RANK_2                    = 320962,
    SPELL_DH_FIERY_BRAND_DEBUFF_RANK_1             = 207744,
    SPELL_DH_FIERY_BRAND_DEBUFF_RANK_2             = 207771,
    SPELL_DH_FIRST_BLOOD                           = 206416,
    SPELL_DH_FLAME_CRASH                           = 227322,
    SPELL_DH_FOCUSED_RAY                           = 1240203,
    SPELL_DH_FRAILTY                               = 224509,
    SPELL_DH_FURIOUS_GAZE                          = 343311,
    SPELL_DH_FURIOUS_GAZE_BUFF                     = 343312,
    SPELL_DH_FURIOUS_THROWS                        = 393029,
    SPELL_DH_GLAIVE_TEMPEST                        = 342857,
    SPELL_DH_GLIDE                                 = 131347,
    SPELL_DH_GLIDE_DURATION                        = 197154,
    SPELL_DH_GLIDE_KNOCKBACK                       = 196353,
    SPELL_DH_GLIDE_KNOCKBACK_ENHANCED              = 1266494,
    SPELL_DH_HAVOC_MASTERY                         = 185164,
    SPELL_DH_HUNGERING_SLASH                       = 1239123,
    SPELL_DH_HUNGERING_SLASH_DAMAGE                = 1239127,
    SPELL_DH_HUNGERING_SLASH_ENABLER               = 1239525,
    SPELL_DH_HUNGERING_SLASH_ENERGIZE              = 1239507,
    SPELL_DH_HUNGERING_SLASH_TALENT                = 1239519,
    SPELL_DH_SINGULAR_STRIKES                      = 1272770,
    SPELL_DH_ILLIDANS_GRASP                        = 205630,
    SPELL_DH_ILLIDANS_GRASP_DAMAGE                 = 208618,
    SPELL_DH_ILLIDANS_GRASP_JUMP_DEST              = 208175,
    SPELL_DH_IMMOLATION_AURA                       = 258920,
    SPELL_DH_INFERNAL_ARMOR_TALENT                 = 320331,
    SPELL_DH_INFERNAL_ARMOR_DAMAGE                 = 320334,
    SPELL_DH_INNER_DEMON_BUFF                      = 390145,
    SPELL_DH_INNER_DEMON_DAMAGE                    = 390137,
    SPELL_DH_INNER_DEMON_TALENT                    = 389693,
    SPELL_DH_INFERNAL_STRIKE_CAST                  = 189110,
    SPELL_DH_INFERNAL_STRIKE_IMPACT_DAMAGE         = 189112,
    SPELL_DH_INFERNAL_STRIKE_JUMP                  = 189111,
    SPELL_DH_JAGGED_SPIKES                         = 205627,
    SPELL_DH_JAGGED_SPIKES_DMG                     = 208790,
    SPELL_DH_JAGGED_SPIKES_PROC                    = 208796,
    SPELL_DH_MANA_RIFT_DMG_POWER_BURN              = 235904,
    SPELL_DH_METAMORPHOSIS                         = 191428,
    SPELL_DH_METAMORPHOSIS_DEVOURER_TRANSFORM      = 1217607,
    SPELL_DH_METAMORPHOSIS_DUMMY                   = 191427,
    SPELL_DH_METAMORPHOSIS_IMPACT_DAMAGE           = 200166,
    SPELL_DH_METAMORPHOSIS_RESET                   = 320645,
    SPELL_DH_METAMORPHOSIS_TRANSFORM               = 162264,
    SPELL_DH_METAMORPHOSIS_VENGEANCE_TRANSFORM     = 187827,
    SPELL_DH_MOMENTUM                              = 208628,
    SPELL_DH_MOMENT_OF_CRAVING_TALENT              = 1238488,
    SPELL_DH_MOMENT_OF_CRAVING_BUFF                = 1238495,
    SPELL_DH_MONSTER_RISING_AGILITY                = 452550,
    SPELL_DH_NEMESIS_ABERRATIONS                   = 208607,
    SPELL_DH_NEMESIS_BEASTS                        = 208608,
    SPELL_DH_NEMESIS_CRITTERS                      = 208609,
    SPELL_DH_NEMESIS_DEMONS                        = 208608,
    SPELL_DH_NEMESIS_DRAGONKIN                     = 208610,
    SPELL_DH_NEMESIS_ELEMENTALS                    = 208611,
    SPELL_DH_NEMESIS_GIANTS                        = 208612,
    SPELL_DH_NEMESIS_HUMANOIDS                     = 208605,
    SPELL_DH_NEMESIS_MECHANICALS                   = 208613,
    SPELL_DH_NEMESIS_UNDEAD                        = 208614,
    SPELL_DH_PAINBRINGER_DUMMY                     = 225413,
    SPELL_DH_PAINBRINGER_STACK                     = 212988,
    SPELL_DH_RAIN_FROM_ABOVE                       = 206803,
    SPELL_DH_RAIN_OF_CHAOS                         = 205628,
    SPELL_DH_RAIN_OF_CHAOS_IMPACT                  = 232538,
    SPELL_DH_RAZOR_SPIKES                          = 210003,
    SPELL_DH_REAP                                  = 1226019,
    SPELL_DH_REAP_DAMAGE                           = 1225823,
    SPELL_DH_REAP_ENERGIZE                         = 1261679,
    SPELL_DH_REAPERS_TOLL                          = 1245470,
    SPELL_DH_REAPERS_TOLL_ENABLER                  = 1245523,
    SPELL_DH_REPEAT_DECREE_CONDUIT                 = 339895,
    SPELL_DH_RESTLESS_HUNTER_TALENT                = 390142,
    SPELL_DH_RESTLESS_HUNTER_BUFF                  = 390212,
    SPELL_DH_RETALIATION_TALENT                    = 389729,
    SPELL_DH_RETALIATION_PROC                      = 391160,
    SPELL_DH_SCYTHES_EMBRACE                       = 1246558,
    SPELL_DH_SEVER                                 = 235964,
    SPELL_DH_SHATTERED_RESTORATION                 = 389824,
    SPELL_DH_SHATTER_SOUL                          = 210038,
    SPELL_DH_SHATTER_SOUL_VENGEANCE_FRONT_RIGHT    = 209980,
    SPELL_DH_SHATTER_SOUL_VENGEANCE_BACK_RIGHT     = 209981,
    SPELL_DH_SHATTERED_SOUL                        = 226258,
    SPELL_DH_SHATTERED_SOULS_V_DEMON_TRIGGER       = 226264,
    SPELL_DH_SHATTERED_SOULS_V_SHATTERED_TRIGGER   = 226263,
    SPELL_DH_SHATTERED_SOUL_DEVOURER_LESSER_RIGHT  = 1223445,
    SPELL_DH_SHATTERED_SOUL_DEVOURER_LESSER_LEFT   = 1223448,
    SPELL_DH_SHATTERED_SOUL_LESSER_RIGHT           = 228533,
    SPELL_DH_SHATTERED_SOUL_LESSER_LEFT            = 237867,
    SPELL_DH_SHATTERED_SOULS_DEVOURER              = 1227619,
    SPELL_DH_SHATTERED_SOULS_DEVOURER_DUMMY        = 1223450,
    SPELL_DH_SHATTERED_SOULS_HAVOC                 = 209651,
    SPELL_DH_SHATTERED_SOULS_HAVOC_DEMON_TRIGGER   = 226370,
    SPELL_DH_SHATTERED_SOULS_HAVOC_LESSER_TRIGGER  = 228536,
    SPELL_DH_SHATTERED_SOULS_HAVOC_SHATTERED_TRIGGER = 209687,
    SPELL_DH_SHATTERED_SOULS_MARKER                = 221461,
    SPELL_DH_SHATTERED_SOULS_VENGEANCE             = 204254,
    SPELL_DH_SHEAR                                 = 203782,
    SPELL_DH_SHEAR_PASSIVE                         = 203783,
    SPELL_DH_SHIFT_VISUAL_DEST                     = 1234818,
    SPELL_DH_SHIFT_CHARGE                          = 1242880,
    SPELL_DH_SIGIL_OF_CHAINS                       = 202138,
    SPELL_DH_SIGIL_OF_CHAINS_GRIP                  = 208674,
    SPELL_DH_SIGIL_OF_CHAINS_JUMP                  = 208674,
    SPELL_DH_SIGIL_OF_CHAINS_SLOW                  = 204843,
    SPELL_DH_SIGIL_OF_CHAINS_SNARE                 = 204843,
    SPELL_DH_SIGIL_OF_CHAINS_TARGET_SELECT         = 204834,
    SPELL_DH_SIGIL_OF_CHAINS_VISUAL                = 208673,
    SPELL_DH_SIGIL_OF_FLAME                        = 204596,
    SPELL_DH_SIGIL_OF_FLAME_AOE                    = 204598,
    SPELL_DH_SIGIL_OF_FLAME_ENERGIZE               = 389787,
    SPELL_DH_SIGIL_OF_FLAME_FLAME_CRASH            = 228973,
    SPELL_DH_SIGIL_OF_FLAME_VISUAL                 = 208710,
    SPELL_DH_SIGIL_OF_MISERY                       = 207684,
    SPELL_DH_SIGIL_OF_MISERY_AOE                   = 207685,
    SPELL_DH_SIGIL_OF_SILENCE                      = 202137,
    SPELL_DH_SIGIL_OF_SILENCE_AOE                  = 204490,
    SPELL_DH_SIGIL_OF_SPITE                        = 390163,
    SPELL_DH_SIGIL_OF_SPITE_AOE                    = 389860,
    SPELL_DH_SOULMONGER_ABSORB                     = 391234,
    SPELL_DH_SOUL_BARRIER                          = 227225,
    SPELL_DH_SOUL_CLEANSE_TALENT                   = 1266496,
    SPELL_DH_SOUL_CLEANSE_DISPEL                   = 1266617,
    SPELL_DH_SOUL_CLEAVE                           = 228477,
    SPELL_DH_SOUL_CLEAVE_DMG                       = 228478,
    SPELL_DH_SOUL_FRAGMENT_COUNTER                 = 203981,
    SPELL_DH_SOUL_FRAGMENT_DEVOURER                = 1223412,
    SPELL_DH_SOUL_FRAGMENTS_DEVOURER_COUNTER       = 1245577,
    SPELL_DH_SOUL_FRAGMENTS_DAMAGE_TAKEN_TRACKER   = 210788,
    SPELL_DH_SOUL_FURNACE_DAMAGE_BUFF              = 391172,
    SPELL_DH_SOUL_IMMOLATION                       = 1241937,
    SPELL_DH_SOUL_IMMOLATION_ENERGIZE              = 1242475,
    SPELL_DH_SOUL_RENDING                          = 204909,
    SPELL_DH_SPIRIT_BOMB_DAMAGE                    = 218677,
    SPELL_DH_SPIRIT_BOMB_HEAL                      = 227255,
    SPELL_DH_SPIRIT_BOMB_VISUAL                    = 218678,
    SPELL_DH_STUDENT_OF_SUFFERING_TALENT           = 452412,
    SPELL_DH_STUDENT_OF_SUFFERING_AURA             = 453239,
    SPELL_DH_SWALLOWED_ANGER                       = 320313,
    SPELL_DH_TACTICAL_RETREAT_ENERGIZE             = 389890,
    SPELL_DH_TACTICAL_RETREAT_TALENT               = 389688,
    SPELL_DH_THE_HUNT_DAMAGE_DEVOURER              = 1246168,
    SPELL_DH_THE_HUNT_DAMAGE_HAVOC                 = 370969,
    SPELL_DH_THROW_GLAIVE                          = 185123,
    SPELL_DH_UNCONTAINED_FEL                       = 209261,
    SPELL_DH_VENGEANCE_DEMON_HUNTER                = 212613,
    SPELL_DH_VENGEFUL_BONDS                        = 320635,
    SPELL_DH_VENGEFUL_RETREAT                      = 198813,
    SPELL_DH_VENGEFUL_RETREAT_TRIGGER              = 198793,
    SPELL_DH_VOIDBLADE                             = 1245412,
    SPELL_DH_VOIDBLADE_CHARGE                      = 1241285,
    SPELL_DH_VOIDBLADE_DAMAGE                      = 1245414,
    SPELL_DH_VOIDGLARE_BOON_ENERGIZE               = 1241922,
    SPELL_DH_VOIDGLARE_BOON_TALENT                 = 1240202,
    SPELL_DH_VOIDSTEP                              = 1223157,
    SPELL_DH_VOID_METAMORPHOSIS_BUFF               = 1217607,
    SPELL_DH_VOID_RAY_DAMAGE                       = 1213649,
    SPELL_DH_WAVE_OF_DEBILITATION_TALENT           = 452403,
    SPELL_DH_WAVE_OF_DEBILITATION_SLOW             = 453263,
    SPELL_DH_WINGS_OF_WRATH                        = 1266493
};

enum DemonHunterSpellCategories
{
    SPELL_CATEGORY_DH_EYE_BEAM      = 1582,
    SPELL_CATEGORY_DH_BLADE_DANCE   = 1640
};

struct spell_dh_shattered_souls_base_lesser
{
    static constexpr std::array<DemonHunterSpells, 2> DevourerSpells = { SPELL_DH_SHATTERED_SOUL_DEVOURER_LESSER_RIGHT, SPELL_DH_SHATTERED_SOUL_DEVOURER_LESSER_LEFT };
    static constexpr std::array<DemonHunterSpells, 2> HavocSpells = { SPELL_DH_SHATTERED_SOUL_LESSER_RIGHT, SPELL_DH_SHATTERED_SOUL_LESSER_LEFT };
    static constexpr std::array<DemonHunterSpells, 2> VengeanceSpells = { SPELL_DH_SHATTER_SOUL_VENGEANCE_FRONT_RIGHT, SPELL_DH_SHATTER_SOUL_VENGEANCE_BACK_RIGHT };

    static bool Validate()
    {
        return SpellScriptBase::ValidateSpellInfo(DevourerSpells)
            && SpellScriptBase::ValidateSpellInfo(HavocSpells)
            && SpellScriptBase::ValidateSpellInfo(VengeanceSpells);
    }

    static void CreateFragments(Unit* source, Unit* dh, int32 count, std::string_view origin = "other")
    {
        if (count <= 0)
            return;

        Player const* player = dh->ToPlayer();
        if (player && player->GetPrimarySpecialization() == ChrSpecialization::DemonHunterDevourer)
            TC_LOG_INFO("spells.cast", "Devourer: {} soul fragments +{} from {}{}", dh->GetName(), count, origin,
                dh->HasAura(SPELL_DH_VOID_METAMORPHOSIS_BUFF) ? " in the form" : "");

        for (int32 i = 0; i < count; ++i)
            CreateFragment(source, dh);
        SplitSoul(source, dh);
    }

    // Soul Splitter 1266330: generating one or more fragments has effect 0 percent chance to generate one more. The proc of
    // the spell data does not see Havoc's fragments: their spell 228537 suppresses the procs of its caster.
    static void SplitSoul(Unit* source, Unit* dh)
    {
        static constexpr uint32 SoulSplitter = 1266330;
        if (AuraEffect const* splitter = dh->GetAuraEffect(SoulSplitter, EFFECT_0); splitter && roll_chance(float(splitter->GetAmount())))
            CreateFragment(source, dh);
    }

private:
    static void CreateFragment(Unit* source, Unit* dh)
    {
        std::span<DemonHunterSpells const> spells = HavocSpells;
        if (Player const* player = dh->ToPlayer())
        {
            if (player->GetPrimarySpecialization() == ChrSpecialization::DemonHunterDevourer)
                spells = DevourerSpells;
            else if (player->GetPrimarySpecialization() == ChrSpecialization::DemonHunterVengeance)
                spells = VengeanceSpells;
        }
        source->CastSpell(dh, Trinity::Containers::SelectRandomContainerElement(spells), TRIGGERED_DONT_REPORT_CAST_ERROR);
    }
};

// Reap, Cull and Eradicate gather the caster's nearby soul fragments: Shattered Souls effect 1 souls, plus Moment of
// Craving's effect 0 while it lasts (the gather spends it). Returns the souls gathered, which Soulshaper turns into damage.
struct spell_dh_devourer_reap_gather
{
    static constexpr uint32 ShatteredSouls = 1227619;
    static constexpr uint32 MomentOfCravingBuff = 1238495;
    static constexpr uint32 SoulFragment = 1223412;
    static constexpr uint32 ConsumeSoul = 1223423;
    static constexpr uint32 Soulshaper = 1238739;

    static int32 Gather(Unit* caster, Spell const* reap)
    {
        AuraEffect const* shattered = caster->GetAuraEffect(ShatteredSouls, EFFECT_1);
        if (!shattered)
            return 0;

        int32 maxSouls = shattered->GetAmountAsInt();
        if (AuraEffect const* craving = caster->GetAuraEffect(MomentOfCravingBuff, EFFECT_0))
            maxSouls += craving->GetAmountAsInt();
        caster->RemoveAurasDueToSpell(MomentOfCravingBuff);

        float const range = reap->GetSpellInfo()->GetMaxRange();
        std::vector<AreaTrigger*> soulFragments = caster->GetAreaTriggers(SoulFragment);
        Trinity::Containers::EraseIf(soulFragments, [caster, range](AreaTrigger const* at) { return !at->IsWithinDist(caster, range); });
        if (soulFragments.size() > size_t(maxSouls))
            soulFragments.resize(maxSouls);

        for (AreaTrigger* soulFragment : soulFragments)
        {
            caster->CastSpell(soulFragment->GetPosition(), ConsumeSoul, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
                .TriggeringSpell = reap
            });
            soulFragment->Remove();
        }

        TC_LOG_INFO("spells.cast", "Devourer: {} {} gathers {} of up to {} souls", caster->GetName(), reap->GetSpellInfo()->Id,
            soulFragments.size(), maxSouls);
        RollSoulburst(caster, int32(soulFragments.size()));
        return int32(soulFragments.size());
    }

    // Devourer class set 2 piece: gathering at least its effect 0 souls has its effect 1 percent chance to ready Soulburst
    // on the next Consume.
    static constexpr uint32 SoulburstSetBonus = 1296615;
    static constexpr uint32 SoulburstReady = 1297433;

    static void RollSoulburst(Unit* caster, int32 souls)
    {
        Aura const* setBonus = caster->GetAura(SoulburstSetBonus);
        if (!setBonus || !setBonus->GetEffect(EFFECT_0) || !setBonus->GetEffect(EFFECT_1))
            return;
        if (souls < setBonus->GetEffect(EFFECT_0)->GetAmountAsInt() || !roll_chance(setBonus->GetEffect(EFFECT_1)->GetAmountAsInt()))
            return;
        caster->CastSpell(caster, SoulburstReady, TRIGGERED_FULL_MASK);
        TC_LOG_INFO("spells.cast", "Devourer: {} Soulburst ready after gathering {} souls", caster->GetName(), souls);
    }

    // Soulshaper: each gathered soul adds its effect 0 percent to the strike the gather fires.
    static void ApplySoulshaper(Unit const* caster, Spell const* damage, float& pctMod)
    {
        int32 const* souls = std::any_cast<int32>(&damage->m_customArg);
        if (!souls || *souls <= 0)
            return;
        if (AuraEffect const* soulshaper = caster->GetAuraEffect(Soulshaper, EFFECT_0))
            AddPct(pctMod, *souls * soulshaper->GetAmount());
    }
};

// Spells the Havoc talents and the Aldrachi Reaver hero talents pass a cast, a hit or a consumed soul between.
namespace HavocDemonHunter
{
    constexpr uint32 AldrachiTactics        = 442683;
    constexpr uint32 ArtOfTheGlaive         = 442290;
    constexpr uint32 ArtOfTheGlaiveSouls    = 444661;
    constexpr uint32 ArtOfTheGlaiveSlashes  = 444810;
    constexpr uint32 Bladecraft             = 1272153;
    constexpr uint32 BladeDanceFirstBlood   = 391374;
    constexpr uint32 BladeDanceFirstBlood2  = 391378;
    constexpr uint32 BrokenSpirit           = 1272143;
    constexpr uint32 ChaoticDisposition     = 428492;
    constexpr uint32 DeathSweepFirstBlood   = 393055;
    constexpr uint32 DeathSweepFirstBlood2  = 393054;
    constexpr uint32 DeflectingDance        = 427776;
    constexpr uint32 DeflectingDanceShield  = 427901;
    constexpr uint32 DemonHide              = 428241;
    constexpr uint32 EmpoweredEyeBeam       = 1271144;
    constexpr uint32 EmpoweredEyeBeamDamage = 1287949;
    constexpr uint32 EssenceBreakStrike     = 1245759;
    constexpr uint32 EternalHuntEyeBeam     = 1270898;
    constexpr uint32 EternalHuntBladeDance  = 1270901;
    constexpr uint32 EternalHuntBuff        = 1271092;
    constexpr uint32 Exergy                 = 206476;
    constexpr uint32 ExergyBuff             = 208628;
    constexpr uint32 FinalBreath            = 1266500;
    constexpr uint32 FuriousThrowsDamage    = 393035;
    constexpr uint32 FuryOfTheAldrachi      = 442718;
    constexpr uint32 GlaiveFlurry           = 442435;
    constexpr uint32 InitiativeBuff         = 391215;
    constexpr uint32 InitiativeTalent       = 388108;
    constexpr uint32 ReaversGlaiveReady     = 444686;
    constexpr uint32 ReaversMark            = 442624;
    constexpr uint32 ReaversMarkTalent      = 442679;
    constexpr uint32 RendingStrike          = 442442;
    constexpr uint32 ScreamingBrutality     = 1220506;
    constexpr uint32 SoulscarDamage         = 390181;
    constexpr uint32 ThrillOfTheFight       = 442686;
    constexpr uint32 ThrillOfTheFightDamage = 442695;
    constexpr uint32 ThrillOfTheFightHaste  = 442688;
    constexpr uint32 ThrowGlaiveDamage      = 337819;
    constexpr uint32 WarbladesHunger        = 442502;
    constexpr uint32 WarbladesHungerBuff    = 442503;
    constexpr uint32 WarbladesHungerDamage  = 442507;
    constexpr uint32 WoundedQuarryDamage    = 442808;

    // Custom argument of a cast that deals a percent of its damage: a Screaming Brutality throw, a Final Breath tick
    struct DamagePct
    {
        float Pct = 100.0f;
    };

    bool IsHavoc(Unit const* unit)
    {
        Player const* player = unit ? unit->ToPlayer() : nullptr;
        return player && player->GetPrimarySpecialization() == ChrSpecialization::DemonHunterHavoc;
    }

    CastSpellExtraArgs Triggered(SpellEffectValue const* basePoints = nullptr)
    {
        CastSpellExtraArgs args(TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR);
        if (basePoints)
            args.AddSpellMod(SPELLVALUE_BASE_POINT0, *basePoints);
        return args;
    }

    SpellEffectValue TalentAmount(Unit const* caster, uint32 talent, SpellEffIndex effIndex)
    {
        AuraEffect const* effect = caster->GetAuraEffect(talent, effIndex);
        return effect ? effect->GetAmount() : 0.0;
    }

    // Broken Spirit: effect 3 percent for a Blade Dance or a Chaos Strike to shatter a soul fragment
    void RollBrokenSpirit(Unit* caster, Unit* target)
    {
        if (roll_chance(float(TalentAmount(caster, BrokenSpirit, EFFECT_3))))
            spell_dh_shattered_souls_base_lesser::CreateFragments(target, caster, 1, "Broken Spirit");
    }
}

// 442290 - Art of the Glaive
// Effect 0 consumed souls ready Reaver's Glaive. Of the two abilities Reaver's Glaive enhances, the first deals effect 2
// percent more damage and the second effect 3 percent more; the script keeps the percent of the running Blade Dance and
// Chaos Strike for their hits.
class spell_dh_art_of_the_glaive : public AuraScript
{
public:
    static spell_dh_art_of_the_glaive* Get(Unit const* caster)
    {
        Aura* aura = caster->GetAura(HavocDemonHunter::ArtOfTheGlaive);
        return aura ? aura->GetScript<spell_dh_art_of_the_glaive>() : nullptr;
    }

    float BladeDancePct = 0.0f;
    float ChaosStrikePct = 0.0f;

private:
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ HavocDemonHunter::ArtOfTheGlaiveSouls, HavocDemonHunter::ReaversGlaiveReady });
    }

    void HandleSoul(AuraEffect const* aurEff, ProcEventInfo const& /*eventInfo*/) const
    {
        Unit* target = GetTarget();
        if (!HavocDemonHunter::IsHavoc(target) || target->HasAura(HavocDemonHunter::ReaversGlaiveReady))
            return;
        Aura* souls = target->GetAura(HavocDemonHunter::ArtOfTheGlaiveSouls);
        int32 const needed = aurEff->GetAmountAsInt();
        if (!souls || int32(souls->GetStackAmount()) < needed)
            return;
        souls->ModStackAmount(-needed);
        target->CastSpell(target, HavocDemonHunter::ReaversGlaiveReady, HavocDemonHunter::Triggered());
    }

    void Register() override
    {
        AfterEffectProc += AuraEffectProcFn(spell_dh_art_of_the_glaive::HandleSoul, EFFECT_0, SPELL_AURA_PROC_TRIGGER_SPELL);
    }
};

// What the second ability enhanced by Reaver's Glaive grants
static void ConsumeSecondEnhancement(Unit* caster, Unit* target)
{
    if (caster->HasAura(HavocDemonHunter::ThrillOfTheFight))
    {
        caster->CastSpell(caster, HavocDemonHunter::ThrillOfTheFightDamage, HavocDemonHunter::Triggered());
        caster->CastSpell(caster, HavocDemonHunter::ThrillOfTheFightHaste, HavocDemonHunter::Triggered());
    }
    if (int32 const souls = int32(HavocDemonHunter::TalentAmount(caster, HavocDemonHunter::AldrachiTactics, EFFECT_0)))
        spell_dh_shattered_souls_base_lesser::CreateFragments(target ? target : caster, caster, souls, "Aldrachi Tactics");
}

// 162794 - Chaos Strike
// 201427 - Annihilation
// Spends Rending Strike (Reaver's Mark, Art of the Glaive's bonus) and Warblade's Hunger, and rolls Broken Spirit.
class spell_dh_havoc_chaos_strike : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ HavocDemonHunter::ReaversMark, HavocDemonHunter::WarbladesHungerDamage });
    }

    bool Load() override
    {
        return HavocDemonHunter::IsHavoc(GetCaster());
    }

    void HandleCast() const
    {
        Unit* caster = GetCaster();
        Unit* target = GetExplTargetUnit();
        if (!target)
            return;

        bool const enhanced = caster->HasAura(HavocDemonHunter::RendingStrike);
        bool const second = enhanced && !caster->HasAura(HavocDemonHunter::GlaiveFlurry);
        if (spell_dh_art_of_the_glaive* art = spell_dh_art_of_the_glaive::Get(caster))
            art->ChaosStrikePct = enhanced
                ? float(HavocDemonHunter::TalentAmount(caster, HavocDemonHunter::ArtOfTheGlaive, second ? EFFECT_3 : EFFECT_2)) : 0.0f;

        if (enhanced)
        {
            caster->RemoveAurasDueToSpell(HavocDemonHunter::RendingStrike);
            if (caster->HasAura(HavocDemonHunter::ReaversMarkTalent))
            {
                // Bladecraft raises the stack limit to two and marks twice when Blade Dance spent its enhancement first
                bool const bladecraft = caster->HasAura(HavocDemonHunter::Bladecraft);
                for (int32 i = 0; i < (second && bladecraft ? 2 : 1); ++i)
                    caster->CastSpell(target, HavocDemonHunter::ReaversMark, HavocDemonHunter::Triggered());
                if (Aura* mark = target->GetAura(HavocDemonHunter::ReaversMark, caster->GetGUID()))
                    if (uint8 const limit = bladecraft ? 2 : 1; mark->GetStackAmount() > limit)
                        mark->SetStackAmount(limit);
            }
            if (second)
                ConsumeSecondEnhancement(caster, target);
        }

        if (caster->HasAura(HavocDemonHunter::WarbladesHungerBuff))
        {
            caster->CastSpell(target, HavocDemonHunter::WarbladesHungerDamage, HavocDemonHunter::Triggered());
            caster->RemoveAurasDueToSpell(HavocDemonHunter::WarbladesHungerBuff);
        }

        HavocDemonHunter::RollBrokenSpirit(caster, target);
    }

    void Register() override
    {
        OnCast += SpellCastFn(spell_dh_havoc_chaos_strike::HandleCast);
    }
};

// 188499 - Blade Dance
// 210152 - Death Sweep
// Raises Deflecting Dance's shield, spends Glaive Flurry (Fury of the Aldrachi, Art of the Glaive's bonus) and Eternal
// Hunt, throws Screaming Brutality's glaives and rolls Broken Spirit.
class spell_dh_havoc_blade_dance : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ HavocDemonHunter::ArtOfTheGlaiveSlashes, HavocDemonHunter::ThrowGlaiveDamage, HavocDemonHunter::DeflectingDanceShield, SPELL_DH_THROW_GLAIVE });
    }

    bool Load() override
    {
        return HavocDemonHunter::IsHavoc(GetCaster());
    }

    void HandleCast() const
    {
        Unit* caster = GetCaster();
        Unit* target = ObjectAccessor::GetUnit(*caster, caster->GetTarget());
        if (!target || !caster->IsValidAttackTarget(target))
            target = caster->GetVictim();

        // Deflecting Dance absorbs damage up to a percent of maximum health while the dance lasts
        if (AuraEffect const* deflecting = caster->GetAuraEffect(HavocDemonHunter::DeflectingDance, EFFECT_0))
        {
            SpellEffectValue const shield = CalculatePct(SpellEffectValue(caster->GetMaxHealth()), deflecting->GetAmount());
            caster->CastSpell(caster, HavocDemonHunter::DeflectingDanceShield, HavocDemonHunter::Triggered(&shield));
        }

        SpendGlaiveFlurry(caster, target);

        if (target)
        {
            ThrowGlaives(caster, target);
            HavocDemonHunter::RollBrokenSpirit(caster, target);
        }

        if (caster->HasAura(HavocDemonHunter::EternalHuntBuff))
        {
            caster->m_Events.AddEventAtOffset([caster]()
            {
                caster->RemoveAurasDueToSpell(HavocDemonHunter::EternalHuntBuff);
                caster->GetSpellHistory()->ResetCooldowns([](SpellHistory::CooldownEntry const& cooldown)
                {
                    return sSpellMgr->AssertSpellInfo(cooldown.SpellId, DIFFICULTY_NONE)->CategoryId == SPELL_CATEGORY_DH_BLADE_DANCE;
                }, true);
            }, 500ms);
        }
    }

    static void SpendGlaiveFlurry(Unit* caster, Unit* target)
    {
        bool const enhanced = caster->HasAura(HavocDemonHunter::GlaiveFlurry);
        bool const second = enhanced && !caster->HasAura(HavocDemonHunter::RendingStrike);
        if (spell_dh_art_of_the_glaive* art = spell_dh_art_of_the_glaive::Get(caster))
            art->BladeDancePct = enhanced
                ? float(HavocDemonHunter::TalentAmount(caster, HavocDemonHunter::ArtOfTheGlaive, second ? EFFECT_3 : EFFECT_2)) : 0.0f;
        if (!enhanced)
            return;

        caster->RemoveAurasDueToSpell(HavocDemonHunter::GlaiveFlurry);
        if (int32 const base = int32(HavocDemonHunter::TalentAmount(caster, HavocDemonHunter::FuryOfTheAldrachi, EFFECT_1)); base > 0)
        {
            int32 slashes = base;
            if (second)
            {
                AddPct(slashes, HavocDemonHunter::TalentAmount(caster, HavocDemonHunter::FuryOfTheAldrachi, EFFECT_0));
                slashes += int32(HavocDemonHunter::TalentAmount(caster, HavocDemonHunter::Bladecraft, EFFECT_0));
            }
            // one cast of the trigger spell is a group of `base` slashes over 200 ms
            for (int32 group = 0; group < slashes / base; ++group)
                caster->m_Events.AddEventAtOffset([caster]()
                {
                    if (caster->IsAlive())
                        caster->CastSpell(caster, HavocDemonHunter::ArtOfTheGlaiveSlashes, HavocDemonHunter::Triggered());
                }, Milliseconds(300 * group));
        }
        if (second)
            ConsumeSecondEnhancement(caster, target);
    }

    void ThrowGlaives(Unit* caster, Unit* target) const
    {
        Aura const* brutality = caster->GetAura(HavocDemonHunter::ScreamingBrutality);
        if (!brutality)
            return;

        SpellInfo const* throwGlaive = sSpellMgr->AssertSpellInfo(SPELL_DH_THROW_GLAIVE, DIFFICULTY_NONE);
        if (caster->GetSpellHistory()->HasCharge(throwGlaive->ChargeCategoryId))
            caster->GetSpellHistory()->ConsumeCharge(throwGlaive->ChargeCategoryId);
        Throw(caster, target->GetGUID(), float(HavocDemonHunter::TalentAmount(caster, HavocDemonHunter::ScreamingBrutality, EFFECT_2)), 0ms);

        float const chance = float(HavocDemonHunter::TalentAmount(caster, HavocDemonHunter::ScreamingBrutality, EFFECT_1));
        float const pct = float(HavocDemonHunter::TalentAmount(caster, HavocDemonHunter::ScreamingBrutality, EFFECT_0));
        float const radius = GetSpellInfo()->GetEffect(EFFECT_0).CalcRadius(caster).Max;
        // the slashes are the spell's trigger effects, whose misc value is the delay; each throws at an enemy it reaches, not at the primary target
        for (SpellEffectInfo const& effect : GetSpellInfo()->GetEffects())
            if (effect.IsEffect(SPELL_EFFECT_TRIGGER_SPELL) && roll_chance(chance))
                caster->m_Events.AddEventAtOffset([caster, primary = target->GetGUID(), pct, radius]()
                {
                    Throw(caster, SlashTarget(caster, primary, radius), pct, 0ms);
                }, Milliseconds(effect.MiscValue));
    }

    // A random enemy in a slash's reach that fights the demon hunter; the primary target when there is none
    static ObjectGuid SlashTarget(Unit* caster, ObjectGuid const& primary, float radius)
    {
        std::vector<Unit*> enemies;
        Trinity::AnyUnfriendlyUnitInObjectRangeCheck check(caster, caster, radius);
        Trinity::UnitListSearcher<Trinity::AnyUnfriendlyUnitInObjectRangeCheck> searcher(caster, enemies, check);
        Cell::VisitAllObjects(caster, searcher, radius);
        std::erase_if(enemies, [caster](Unit const* enemy)
        {
            return !enemy->IsAlive() || !caster->IsValidAttackTarget(enemy) || !caster->GetCombatManager().IsInCombatWith(enemy)
                || enemy->HasBreakableByDamageCrowdControlAura();
        });
        return enemies.empty() ? primary : Trinity::Containers::SelectRandomContainerElement(enemies)->GetGUID();
    }

    static void Throw(Unit* caster, ObjectGuid const& targetGuid, float pct, Milliseconds delay)
    {
        caster->m_Events.AddEventAtOffset([caster, targetGuid, pct]()
        {
            Unit* target = ObjectAccessor::GetUnit(*caster, targetGuid);
            if (!target || !target->IsAlive() || !caster->IsAlive())
                return;
            CastSpellExtraArgs args = HavocDemonHunter::Triggered();
            args.SetCustomArg(HavocDemonHunter::DamagePct{ .Pct = pct });
            caster->CastSpell(target, HavocDemonHunter::ThrowGlaiveDamage, args);
        }, delay);
    }

    void Register() override
    {
        OnCast += SpellCastFn(spell_dh_havoc_blade_dance::HandleCast);
    }
};

// 337819 - Throw Glaive
// 393035 - Throw Glaive (Furious Throws)
class spell_dh_havoc_throw_glaive : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ HavocDemonHunter::FuriousThrowsDamage });
    }

    void HandleDamage(SpellEffectInfo const& /*effectInfo*/, Unit const* /*victim*/, int32 const& /*damage*/, int32 const& /*flatMod*/, float& pctMod) const
    {
        if (HavocDemonHunter::DamagePct const* thrown = std::any_cast<HavocDemonHunter::DamagePct>(&GetSpell()->m_customArg))
            pctMod *= thrown->Pct / 100.0f;
    }

    // Preemptive Strike 444997: "Throw Glaive deals $444979s1 Physical damage to enemies near its initial target."
    void StrikePreemptively() const
    {
        static constexpr uint32 PreemptiveStrike = 444997;
        static constexpr uint32 PreemptiveStrikeDamage = 444979;
        Unit* target = GetExplTargetUnit();
        if (target && target->IsAlive() && GetCaster()->HasAura(PreemptiveStrike))
            GetCaster()->CastSpell(target, PreemptiveStrikeDamage, HavocDemonHunter::Triggered());
    }

    void ThrowSecond() const
    {
        Unit* caster = GetCaster();
        Unit* target = GetExplTargetUnit();
        if (!target || GetSpellInfo()->Id != HavocDemonHunter::ThrowGlaiveDamage || !caster->HasAura(SPELL_DH_FURIOUS_THROWS))
            return;
        caster->m_Events.AddEventAtOffset([caster, targetGuid = target->GetGUID(), customArg = GetSpell()->m_customArg]()
        {
            Unit* target = ObjectAccessor::GetUnit(*caster, targetGuid);
            if (!target || !target->IsAlive() || !caster->IsAlive())
                return;
            CastSpellExtraArgs args = HavocDemonHunter::Triggered();
            args.SetCustomArg(customArg);
            caster->CastSpell(target, HavocDemonHunter::FuriousThrowsDamage, args);
        }, 400ms);
    }

    void Register() override
    {
        CalcDamage += SpellCalcDamageFn(spell_dh_havoc_throw_glaive::HandleDamage);
        AfterCast += SpellCastFn(spell_dh_havoc_throw_glaive::StrikePreemptively);
        AfterCast += SpellCastFn(spell_dh_havoc_throw_glaive::ThrowSecond);
    }
};

// 444979 - Preemptive Strike
// It strikes the enemies near the glaive's initial target, not that target.
class spell_dh_preemptive_strike : public SpellScript
{
    void RemoveInitialTarget(std::list<WorldObject*>& targets) const
    {
        targets.remove(GetExplTargetUnit());
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_dh_preemptive_strike::RemoveInitialTarget, EFFECT_0, TARGET_UNIT_DEST_AREA_ENEMY);
    }
};

// 442294 - Reaver's Glaive
class spell_dh_reavers_glaive : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ HavocDemonHunter::GlaiveFlurry, HavocDemonHunter::RendingStrike });
    }

    bool Load() override
    {
        return HavocDemonHunter::IsHavoc(GetCaster());
    }

    void HandleAfterCast() const
    {
        Unit* caster = GetCaster();
        caster->RemoveAurasDueToSpell(HavocDemonHunter::ReaversGlaiveReady);
        caster->RemoveAurasDueToSpell(HavocDemonHunter::ThrillOfTheFightDamage);
        caster->CastSpell(caster, HavocDemonHunter::GlaiveFlurry, HavocDemonHunter::Triggered());
        caster->CastSpell(caster, HavocDemonHunter::RendingStrike, HavocDemonHunter::Triggered());
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_dh_reavers_glaive::HandleAfterCast);
    }
};

// 199552, 200685 - Blade Dance, 210153, 210155 - Death Sweep, 391374, 391378, 393054, 393055 - First Blood's hits
// 199547, 222031 - Chaos Strike, 201428, 227518 - Annihilation
// Art of the Glaive's and First Blood's bonus, and the Essence Break strike on a debuffed target.
class spell_dh_havoc_strike : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DH_ESSENCE_BREAK_DEBUFF, HavocDemonHunter::EssenceBreakStrike });
    }

    bool IsChaosStrike() const
    {
        switch (GetSpellInfo()->Id)
        {
            case SPELL_DH_CHAOS_STRIKE_MH:
            case SPELL_DH_CHAOS_STRIKE_OH:
            case SPELL_DH_ANNIHILATION_MH:
            case SPELL_DH_ANNIHILATION_OH:
                return true;
            default:
                return false;
        }
    }

    bool IsFirstBlood() const
    {
        switch (GetSpellInfo()->Id)
        {
            case HavocDemonHunter::BladeDanceFirstBlood:
            case HavocDemonHunter::BladeDanceFirstBlood2:
            case HavocDemonHunter::DeathSweepFirstBlood:
            case HavocDemonHunter::DeathSweepFirstBlood2:
                return true;
            default:
                return false;
        }
    }

    void HandleDamage(SpellEffectInfo const& /*effectInfo*/, Unit const* /*victim*/, int32 const& /*damage*/, int32 const& /*flatMod*/, float& pctMod) const
    {
        if (spell_dh_art_of_the_glaive const* art = spell_dh_art_of_the_glaive::Get(GetCaster()))
            AddPct(pctMod, IsChaosStrike() ? art->ChaosStrikePct : art->BladeDancePct);
        if (IsFirstBlood())
            AddPct(pctMod, HavocDemonHunter::TalentAmount(GetCaster(), SPELL_DH_FIRST_BLOOD, EFFECT_0));
    }

    void HandleHit() const;

    void Register() override
    {
        CalcDamage += SpellCalcDamageFn(spell_dh_havoc_strike::HandleDamage);
        AfterHit += SpellHitFn(spell_dh_havoc_strike::HandleHit);
    }
};

// 320338 - Essence Break
class spell_dh_essence_break_debuff : public AuraScript
{
public:
    // one strike per target and proc category recovery time
    bool TryStrike()
    {
        TimePoint const now = GameTime::Now();
        if (now < _nextStrike)
            return false;
        _nextStrike = now + Milliseconds(GetSpellInfo()->ProcCooldown);
        return true;
    }

private:
    void Register() override { }

    TimePoint _nextStrike = TimePoint::min();
};

void spell_dh_havoc_strike::HandleHit() const
{
    Unit* caster = GetCaster();
    Unit* target = GetHitUnit();
    if (!target || !target->IsAlive())
        return;
    Aura* debuff = target->GetAura(SPELL_DH_ESSENCE_BREAK_DEBUFF, caster->GetGUID());
    if (!debuff)
        return;
    if (spell_dh_essence_break_debuff* script = debuff->GetScript<spell_dh_essence_break_debuff>(); script && script->TryStrike())
        caster->CastSpell(target, HavocDemonHunter::EssenceBreakStrike, HavocDemonHunter::Triggered());
}

// 255260 - Chaos Brand
class spell_dh_chaos_brand : public AuraScript
{
    static constexpr uint32 ChaosBrand = 1490;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ ChaosBrand });
    }

    // one brand per enemy, whichever demon hunter applied it
    bool CheckProc(ProcEventInfo const& eventInfo) const
    {
        Unit const* target = eventInfo.GetActionTarget();
        return target && target != GetUnitOwner() && target->IsAlive() && !target->HasAura(ChaosBrand);
    }

    void HandleProc(AuraEffect const* /*aurEff*/, ProcEventInfo const& eventInfo) const
    {
        GetTarget()->CastSpell(eventInfo.GetActionTarget(), ChaosBrand, HavocDemonHunter::Triggered());
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_dh_chaos_brand::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_dh_chaos_brand::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 428492 - Chaotic Disposition (attached to the Chaos damage spells)
// Effect 0 independent rolls of effect 1 / 100 percent, each adding effect 2 percent damage
class spell_dh_chaotic_disposition : public SpellScript
{
    bool Load() override
    {
        return GetCaster()->HasAura(HavocDemonHunter::ChaoticDisposition);
    }

    void HandleDamage(SpellEffectInfo const& /*effectInfo*/, Unit const* /*victim*/, int32 const& /*damage*/, int32 const& /*flatMod*/, float& pctMod) const
    {
        Unit const* caster = GetCaster();
        int32 const rolls = int32(HavocDemonHunter::TalentAmount(caster, HavocDemonHunter::ChaoticDisposition, EFFECT_0));
        float const chance = float(HavocDemonHunter::TalentAmount(caster, HavocDemonHunter::ChaoticDisposition, EFFECT_1)) / 100.0f;
        float bonus = 0.0f;
        for (int32 i = 0; i < rolls; ++i)
            if (roll_chance(chance))
                bonus += float(HavocDemonHunter::TalentAmount(caster, HavocDemonHunter::ChaoticDisposition, EFFECT_2));
        AddPct(pctMod, bonus);
    }

    void Register() override
    {
        CalcDamage += SpellCalcDamageFn(spell_dh_chaotic_disposition::HandleDamage);
    }
};

// 206476 - Exergy (attached to 370965 - The Hunt and 198793 - Vengeful Retreat)
class spell_dh_exergy : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ HavocDemonHunter::ExergyBuff });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(HavocDemonHunter::Exergy);
    }

    void HandleAfterCast() const
    {
        GetCaster()->CastSpell(GetCaster(), HavocDemonHunter::ExergyBuff, HavocDemonHunter::Triggered());
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_dh_exergy::HandleAfterCast);
    }
};

// 370965 - The Hunt
// Readies Reaver's Glaive (Art of the Glaive), empowers the next Eye Beam (Eternal Hunt) and shatters Broken Spirit's souls.
class spell_dh_havoc_the_hunt : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ HavocDemonHunter::ReaversGlaiveReady, HavocDemonHunter::EmpoweredEyeBeam });
    }

    bool Load() override
    {
        return HavocDemonHunter::IsHavoc(GetCaster());
    }

    void HandleAfterCast() const
    {
        Unit* caster = GetCaster();
        if (caster->HasAura(HavocDemonHunter::ArtOfTheGlaive))
            caster->CastSpell(caster, HavocDemonHunter::ReaversGlaiveReady, HavocDemonHunter::Triggered());
        if (caster->HasAura(HavocDemonHunter::EternalHuntEyeBeam))
            caster->CastSpell(caster, HavocDemonHunter::EmpoweredEyeBeam, HavocDemonHunter::Triggered());
        if (Unit* target = GetExplTargetUnit())
            if (int32 const souls = int32(HavocDemonHunter::TalentAmount(caster, HavocDemonHunter::BrokenSpirit, EFFECT_1)))
                spell_dh_shattered_souls_base_lesser::CreateFragments(target, caster, souls, "Broken Spirit");
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_dh_havoc_the_hunt::HandleAfterCast);
    }
};

// 388108 - Initiative
// The first damage dealt to an enemy that has not damaged the demon hunter grants the critical strike buff. Vengeful Retreat
// and the end of the enemy's combat make an enemy count as new again.
class spell_dh_initiative : public AuraScript
{
public:
    void Refresh() { _met.clear(); }

private:
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ HavocDemonHunter::InitiativeBuff });
    }

    bool CheckProc(ProcEventInfo const& eventInfo) const
    {
        return eventInfo.GetDamageInfo() && eventInfo.GetDamageInfo()->GetDamage() > 0 && eventInfo.GetActor() != eventInfo.GetActionTarget();
    }

    void HandleProc(AuraEffect const* /*aurEff*/, ProcEventInfo const& eventInfo)
    {
        Unit* owner = GetTarget();
        bool const dealt = eventInfo.GetActor() == owner;
        Unit const* enemy = dealt ? eventInfo.GetActionTarget() : eventInfo.GetActor();
        if (!enemy)
            return;
        std::erase_if(_met, [owner](ObjectGuid const& guid) { return !owner->GetCombatManager().IsInCombatWith(guid); });
        if (_met.insert(enemy->GetGUID()).second && dealt)
            owner->CastSpell(owner, HavocDemonHunter::InitiativeBuff, HavocDemonHunter::Triggered());
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_dh_initiative::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_dh_initiative::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }

    std::set<ObjectGuid> _met;
};

// 198793 - Vengeful Retreat
class spell_dh_initiative_vengeful_retreat : public SpellScript
{
    void HandleCast() const
    {
        if (Aura* aura = GetCaster()->GetAura(HavocDemonHunter::InitiativeTalent))
            if (spell_dh_initiative* script = aura->GetScript<spell_dh_initiative>())
                script->Refresh();
    }

    void Register() override
    {
        OnCast += SpellCastFn(spell_dh_initiative_vengeful_retreat::HandleCast);
    }
};

// 388106 - Soulscar
class spell_dh_soulscar : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { HavocDemonHunter::SoulscarDamage, EFFECT_0 } });
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo const& eventInfo) const
    {
        DamageInfo const* damageInfo = eventInfo.GetDamageInfo();
        if (!damageInfo || !damageInfo->GetDamage())
            return;
        SpellInfo const* soulscar = sSpellMgr->AssertSpellInfo(HavocDemonHunter::SoulscarDamage, DIFFICULTY_NONE);
        int32 const ticks = std::max<int32>(1, soulscar->GetMaxDuration() / soulscar->GetEffect(EFFECT_0).ApplyAuraPeriod);
        // a rolling periodic: the aura carries over what the running copy has left
        SpellEffectValue perTick = CalculatePct(SpellEffectValue(damageInfo->GetDamage()), aurEff->GetAmount()) / ticks;
        // Demon Hide raises the amount Soulscar is applied with and, as any magical damage, its ticks
        AddPct(perTick, HavocDemonHunter::TalentAmount(GetTarget(), HavocDemonHunter::DemonHide, EFFECT_0));
        GetTarget()->CastSpell(eventInfo.GetActionTarget(), HavocDemonHunter::SoulscarDamage, HavocDemonHunter::Triggered(&perTick));
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_dh_soulscar::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 442806 - Wounded Quarry
// Effect 0 percent of the Physical damage dealt to any enemy strikes the enemy with Reaver's Mark, batched per second.
class spell_dh_wounded_quarry : public AuraScript
{
    // The tooltip's "sometimes shatter a Soul Fragment" has no value in the spell data: the rate SimulationCraft uses for Havoc
    static constexpr float SoulChance = 10.0f;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ HavocDemonHunter::WoundedQuarryDamage, HavocDemonHunter::ReaversMark, SPELL_DH_HAVOC_MASTERY });
    }

    bool CheckProc(ProcEventInfo const& eventInfo) const
    {
        DamageInfo const* damageInfo = eventInfo.GetDamageInfo();
        return HavocDemonHunter::IsHavoc(GetUnitOwner()) && damageInfo && damageInfo->GetDamage() > 0
            && damageInfo->GetSchoolMask() == SPELL_SCHOOL_MASK_NORMAL;
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo const& eventInfo)
    {
        Unit* owner = GetTarget();
        if (eventInfo.GetActionTarget()->HasAura(HavocDemonHunter::ReaversMark, owner->GetGUID()))
            _marked = eventInfo.GetActionTarget()->GetGUID();
        else
        {
            Unit const* marked = ObjectAccessor::GetUnit(*owner, _marked);
            if (!marked || !marked->HasAura(HavocDemonHunter::ReaversMark, owner->GetGUID()))
                return;
        }

        _damage += CalculatePct(SpellEffectValue(eventInfo.GetDamageInfo()->GetDamage()), aurEff->GetAmount());
        if (_pending)
            return;
        _pending = true;
        owner->m_Events.AddEventAtOffset([owner, talent = GetId()]()
        {
            if (Aura* aura = owner->GetAura(talent))
                if (spell_dh_wounded_quarry* script = aura->GetScript<spell_dh_wounded_quarry>())
                    script->Strike(owner);
        }, 1s);
    }

    void Strike(Unit* owner)
    {
        SpellEffectValue damage = std::exchange(_damage, 0.0);
        _pending = false;
        Unit* marked = ObjectAccessor::GetUnit(*owner, _marked);
        if (!marked || !marked->IsAlive() || damage <= 0.0)
            return;
        // the damage spell ignores caster modifiers; the mastery raises it as any Chaos damage
        AddPct(damage, HavocDemonHunter::TalentAmount(owner, SPELL_DH_HAVOC_MASTERY, EFFECT_0));
        owner->CastSpell(marked, HavocDemonHunter::WoundedQuarryDamage, HavocDemonHunter::Triggered(&damage));
        if (roll_chance(SoulChance))
            spell_dh_shattered_souls_base_lesser::CreateFragments(marked, owner, 1, "Wounded Quarry");
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_dh_wounded_quarry::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_dh_wounded_quarry::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }

    ObjectGuid _marked;
    SpellEffectValue _damage = 0.0;
    bool _pending = false;
};

// 232893 - Felblade
// Warblade's Hunger: Havoc's Felblade consumes up to effect 1 soul fragments within effect 0 yards.
class spell_dh_warblades_hunger_felblade : public SpellScript
{
    bool Load() override
    {
        return HavocDemonHunter::IsHavoc(GetCaster()) && GetCaster()->HasAura(HavocDemonHunter::WarbladesHunger);
    }

    void HandleAfterCast() const
    {
        Unit* caster = GetCaster();
        float const range = float(HavocDemonHunter::TalentAmount(caster, HavocDemonHunter::WarbladesHunger, EFFECT_0));
        size_t const limit = size_t(HavocDemonHunter::TalentAmount(caster, HavocDemonHunter::WarbladesHunger, EFFECT_1));
        std::vector<AreaTrigger*> souls;
        for (uint32 spellId : { 228537u /*lesser*/, 209693u /*shattered*/, 209788u /*demon*/ })
            for (AreaTrigger* soul : caster->GetAreaTriggers(spellId))
                if (souls.size() < limit && soul->IsWithinDist(caster, range))
                    souls.push_back(soul);
        for (AreaTrigger* soul : souls)
            soul->AI()->OnUnitEnter(caster);
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_dh_warblades_hunger_felblade::HandleAfterCast);
    }
};

// 206416 - First Blood
class spell_dh_first_blood : public AuraScript
{
public:
    ObjectGuid const& GetFirstTarget() const { return _firstTargetGUID; }
    void SetFirstTarget(ObjectGuid const& targetGuid) { _firstTargetGUID = targetGuid; }

private:
    void Register() override
    {
    }

private:
    ObjectGuid _firstTargetGUID;
};

// Called by 232893 - Felblade
class spell_dh_army_unto_oneself : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DH_ARMY_UNTO_ONESELF, SPELL_DH_BLADE_WARD });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_DH_ARMY_UNTO_ONESELF);
    }

    void ApplyBladeWard() const
    {
        GetCaster()->CastSpell(GetCaster(), SPELL_DH_BLADE_WARD, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell()
        });
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_dh_army_unto_oneself::ApplyBladeWard);
    }
};

// 188499 - Blade Dance
// 210152 - Death Sweep
class spell_dh_blade_dance : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DH_FIRST_BLOOD });
    }

    void DecideFirstTarget(std::list<WorldObject*>& targetList)
    {
        if (targetList.empty())
            return;

        Aura* aura = GetCaster()->GetAura(SPELL_DH_FIRST_BLOOD);
        if (!aura)
            return;

        ObjectGuid firstTargetGUID = ObjectGuid::Empty;
        ObjectGuid selectedTarget = GetCaster()->GetTarget();

        // Prefer the selected target if he is one of the enemies
        if (targetList.size() > 1 && !selectedTarget.IsEmpty())
        {
            auto it = std::find_if(targetList.begin(), targetList.end(), [selectedTarget](WorldObject* object)
            {
                return object->GetGUID() == selectedTarget;
            });
            if (it != targetList.end())
                firstTargetGUID = (*it)->GetGUID();
        }

        if (firstTargetGUID.IsEmpty())
            firstTargetGUID = targetList.front()->GetGUID();

        if (spell_dh_first_blood* script = aura->GetScript<spell_dh_first_blood>())
            script->SetFirstTarget(firstTargetGUID);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_dh_blade_dance::DecideFirstTarget, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
    }
};

// 199552 - Blade Dance
// 200685 - Blade Dance
// 210153 - Death Sweep
// 210155 - Death Sweep
// First Blood: the slash strikes the first target with its Chaos spell instead of the Physical area hit.
class spell_dh_blade_dance_damage : public SpellScript
{
    static uint32 GetFirstBloodSpell(uint32 slash)
    {
        switch (slash)
        {
            case 199552: return HavocDemonHunter::BladeDanceFirstBlood;
            case 200685: return HavocDemonHunter::BladeDanceFirstBlood2;
            case 210153: return HavocDemonHunter::DeathSweepFirstBlood;
            case 210155: return HavocDemonHunter::DeathSweepFirstBlood2;
            default: return 0;
        }
    }

    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ SPELL_DH_FIRST_BLOOD, GetFirstBloodSpell(spellInfo->Id) });
    }

    void TakeFirstTarget(std::list<WorldObject*>& targets)
    {
        Aura* firstBlood = GetCaster()->GetAura(SPELL_DH_FIRST_BLOOD);
        spell_dh_first_blood const* script = firstBlood ? firstBlood->GetScript<spell_dh_first_blood>() : nullptr;
        if (!script)
            return;
        auto itr = std::ranges::find_if(targets, [&](WorldObject const* target) { return target->GetGUID() == script->GetFirstTarget(); });
        if (itr == targets.end())
            return;
        _firstTarget = (*itr)->GetGUID();
        targets.erase(itr);
    }

    void StrikeFirstTarget() const
    {
        if (Unit* target = ObjectAccessor::GetUnit(*GetCaster(), _firstTarget))
            GetCaster()->CastSpell(target, GetFirstBloodSpell(GetSpellInfo()->Id), HavocDemonHunter::Triggered());
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_dh_blade_dance_damage::TakeFirstTarget, EFFECT_ALL, TARGET_UNIT_SRC_AREA_ENEMY);
        AfterCast += SpellCastFn(spell_dh_blade_dance_damage::StrikeFirstTarget);
    }

    ObjectGuid _firstTarget;
};

// 1266316 - Burn It Out (attached to 258920 - Immolation Aura and 1241937 - Soul Immolation)
class spell_dh_burn_it_out : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DH_BURN_IT_OUT_TALENT, SPELL_DH_BURN_IT_OUT_DISPEL });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_DH_BURN_IT_OUT_TALENT);
    }

    void HandleBurnItOut() const
    {
        GetCaster()->CastSpell(GetCaster(), SPELL_DH_BURN_IT_OUT_DISPEL, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell()
        });
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_dh_burn_it_out::HandleBurnItOut);
    }
};

// 320374 - Burning Hatred (attached to 258922 - Immolation Aura)
class spell_dh_burning_hatred : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ SPELL_DH_BURNING_HATRED })
            && ValidateSpellEffect({ { spellInfo->Id, EFFECT_1 } })
            && spellInfo->GetEffect(EFFECT_1).IsEffect(SPELL_EFFECT_ENERGIZE);
    }

    bool Load() override
    {
        return !GetCaster()->HasAura(SPELL_DH_BURNING_HATRED);
    }

    static void HandleBurningHatred(SpellScript const&, WorldObject*& target)
    {
        target = nullptr;
    }

    void Register() override
    {
        OnObjectTargetSelect += SpellObjectTargetSelectFn(spell_dh_burning_hatred::HandleBurningHatred, EFFECT_1, TARGET_UNIT_CASTER);
    }
};

// Called by 203819 - Demon Spikes
class spell_dh_calcified_spikes : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DH_CALCIFIED_SPIKES_TALENT, SPELL_DH_CALCIFIED_SPIKES_MOD_DAMAGE });
    }

    bool Load() override
    {
        return GetUnitOwner()->HasAura(SPELL_DH_CALCIFIED_SPIKES_TALENT);
    }

    void HandleAfterRemove(AuraEffect const* aurEff, AuraEffectHandleModes /*mode*/) const
    {
        Unit* target = GetTarget();
        target->CastSpell(target, SPELL_DH_CALCIFIED_SPIKES_MOD_DAMAGE, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringAura = aurEff
        });
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_dh_calcified_spikes::HandleAfterRemove, EFFECT_1, SPELL_AURA_MOD_ARMOR_PCT_FROM_STAT, AURA_EFFECT_HANDLE_REAL_OR_REAPPLY_MASK);
    }
};

// 391171 - Calcified Spikes
class spell_dh_calcified_spikes_periodic : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_1 } });
    }

    void HandlePeriodic(AuraEffect const* /*aurEff*/) const
    {
        if (AuraEffect* damagePctTaken = GetEffect(EFFECT_0))
            damagePctTaken->ChangeAmount(damagePctTaken->GetAmount() + 1);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_dh_calcified_spikes_periodic::HandlePeriodic, EFFECT_1, SPELL_AURA_PERIODIC_TRIGGER_SPELL);
    }
};

// 197125 - Chaos Strike
class spell_dh_chaos_strike : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DH_CHAOS_STRIKE_ENERGIZE });
    }

    void HandleEffectProc(AuraEffect const* /*aurEff*/, ProcEventInfo const& eventInfo)
    {
        PreventDefaultAction();
        GetTarget()->CastSpell(GetTarget(), SPELL_DH_CHAOS_STRIKE_ENERGIZE, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = eventInfo.GetProcSpell()
        });
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_dh_chaos_strike::HandleEffectProc, EFFECT_0, SPELL_AURA_PROC_TRIGGER_SPELL);
    }
};

// 344862 - Chaos Strike
class spell_dh_chaos_strike_initial : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DH_CHAOS_STRIKE });
    }

    void HandleHit(SpellEffIndex /*effIndex*/) const
    {
        GetCaster()->CastSpell(GetHitUnit(), SPELL_DH_CHAOS_STRIKE, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_GCD | TRIGGERED_IGNORE_POWER_COST | TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell()
        });
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_dh_chaos_strike_initial::HandleHit, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// Called by 188499 - Blade Dance and 210152 - Death Sweep
class spell_dh_chaos_theory : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        if (!ValidateSpellInfo({ SPELL_DH_CHAOS_THEORY_CRIT })
            || !ValidateSpellEffect({ { SPELL_DH_CHAOS_THEORY_TALENT, EFFECT_1 } }))
            return false;

        SpellInfo const* chaosTheory = sSpellMgr->AssertSpellInfo(SPELL_DH_CHAOS_THEORY_TALENT, DIFFICULTY_NONE);
        return chaosTheory->GetEffect(EFFECT_0).CalcValue() < chaosTheory->GetEffect(EFFECT_1).CalcValue();
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_DH_CHAOS_THEORY_TALENT);
    }

    void ChaosTheory() const
    {
        Unit* caster = GetCaster();
        Aura const* chaosTheory = caster->GetAura(SPELL_DH_CHAOS_THEORY_TALENT);
        if (!chaosTheory)
            return;

        AuraEffect const* min = chaosTheory->GetEffect(EFFECT_0);
        AuraEffect const* max = chaosTheory->GetEffect(EFFECT_1);
        if (!min || !max)
            return;

        SpellEffectValue critChance = frand(min->GetAmount(), max->GetAmount());
        caster->CastSpell(caster, SPELL_DH_CHAOS_THEORY_CRIT, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .SpellValueOverrides = { { SPELLVALUE_BASE_POINT0, critChance } }
        });
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_dh_chaos_theory::ChaosTheory);
    }
};

// 390195 - Chaos Theory
class spell_dh_chaos_theory_drop_charge : public AuraScript
{
    void Prepare(ProcEventInfo const& /*eventInfo*/)
    {
        PreventDefaultAction();
        // delayed charge drop - this aura must be removed after Chaos Strike does damage and after it procs power refund
        GetAura()->DropChargeDelayed(500);
    }

    void Register() override
    {
        DoPrepareProc += AuraProcFn(spell_dh_chaos_theory_drop_charge::Prepare);
    }
};

// Called by 191427 - Metamorphosis
class spell_dh_chaotic_transformation : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DH_CHAOTIC_TRANSFORMATION })
            && sSpellCategoryStore.LookupEntry(SPELL_CATEGORY_DH_EYE_BEAM)
            && sSpellCategoryStore.LookupEntry(SPELL_CATEGORY_DH_BLADE_DANCE);
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_DH_CHAOTIC_TRANSFORMATION);
    }

    void HandleCooldown() const
    {
        GetCaster()->GetSpellHistory()->ResetCooldowns([](SpellHistory::CooldownEntry const& cooldown)
        {
            uint32 category = sSpellMgr->AssertSpellInfo(cooldown.SpellId, DIFFICULTY_NONE)->CategoryId;
            return category == SPELL_CATEGORY_DH_EYE_BEAM || category == SPELL_CATEGORY_DH_BLADE_DANCE;
        }, true);
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_dh_chaotic_transformation::HandleCooldown);
    }
};

// 213010 - Charred Warblades
class spell_dh_charred_warblades : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DH_CHARRED_WARBLADES_HEAL });
    }

    bool CheckProc(ProcEventInfo& eventInfo)
    {
        return eventInfo.GetDamageInfo() && eventInfo.GetDamageInfo()->GetSchoolMask() & SPELL_SCHOOL_MASK_FIRE;
    }

    void HandleAfterProc(ProcEventInfo& eventInfo)
    {
        _healAmount += CalculatePct(eventInfo.GetDamageInfo()->GetDamage(), GetEffect(EFFECT_0)->GetAmount());
    }

    void HandleDummyTick(AuraEffect const* aurEff)
    {
        if (_healAmount == 0)
            return;

        GetTarget()->CastSpell(GetTarget(), SPELL_DH_CHARRED_WARBLADES_HEAL,
            CastSpellExtraArgs(TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR)
            .SetTriggeringAura(aurEff)
            .AddSpellBP0(_healAmount));

        _healAmount = 0;
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_dh_charred_warblades::CheckProc);
        AfterProc += AuraProcFn(spell_dh_charred_warblades::HandleAfterProc);
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_dh_charred_warblades::HandleDummyTick, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }

private:
    uint32 _healAmount = 0;
};

// Called by 212084 - Fel Devastation and 198013 - Eye Beam
class spell_dh_collective_anguish : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DH_COLLECTIVE_ANGUISH, SPELL_DH_FEL_DEVASTATION, SPELL_DH_COLLECTIVE_ANGUISH_EYE_BEAM, SPELL_DH_COLLECTIVE_ANGUISH_FEL_DEVASTATION });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_DH_COLLECTIVE_ANGUISH);
    }

    void HandleEyeBeam() const
    {
        GetCaster()->CastSpell(GetCaster(), SPELL_DH_COLLECTIVE_ANGUISH_EYE_BEAM, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell()
        });
    }

    void HandleFelDevastation() const
    {
        GetCaster()->CastSpell(GetCaster(), SPELL_DH_COLLECTIVE_ANGUISH_FEL_DEVASTATION, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell()
        });
    }

    void Register() override
    {
        if (m_scriptSpellId == SPELL_DH_FEL_DEVASTATION)
            AfterCast += SpellCastFn(spell_dh_collective_anguish::HandleEyeBeam);
        else
            AfterCast += SpellCastFn(spell_dh_collective_anguish::HandleFelDevastation);
    }
};

// 391057 - Eye Beam
class spell_dh_collective_anguish_eye_beam : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DH_COLLECTIVE_ANGUISH_EYE_BEAM_DAMAGE });
    }

    void HandleEffectPeriodic(AuraEffect const* aurEff) const
    {
        if (Unit* caster = GetCaster())
            caster->CastSpell(nullptr, SPELL_DH_COLLECTIVE_ANGUISH_EYE_BEAM_DAMAGE, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
                .TriggeringAura = aurEff
            });
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_dh_collective_anguish_eye_beam::HandleEffectPeriodic, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL);
    }
};

// 473662 - Consume: 1261710 Fury
// 1217610 - Devour: 1288123 Fury
class spell_dh_consume_energize : public SpellScript
{
public:
    explicit spell_dh_consume_energize(uint32 energizeSpellId) : _energizeSpellId(energizeSpellId) { }

private:
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo ({ _energizeSpellId });
    }

    void HandleAfterCast() const
    {
        GetCaster()->CastSpell(GetCaster(), _energizeSpellId, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell()
        });
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_dh_consume_energize::HandleAfterCast);
    }

    uint32 _energizeSpellId;
};

// 473662 - Consume, 1217610 - Devour: a readied Soulburst (Devourer class set 2 piece) explodes on the target; the 4 piece
// adds its effect 0 soul fragments and Moment of Craving.
class spell_dh_devourer_soulburst : public SpellScript
{
    static constexpr uint32 SoulburstDamage = 1297432;
    static constexpr uint32 SetBonus4Piece = 1296616;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ spell_dh_devourer_reap_gather::SoulburstReady, SoulburstDamage, SetBonus4Piece,
            spell_dh_devourer_reap_gather::MomentOfCravingBuff });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(spell_dh_devourer_reap_gather::SoulburstSetBonus);
    }

    void HandleAfterCast() const
    {
        Unit* caster = GetCaster();
        if (!caster->HasAura(spell_dh_devourer_reap_gather::SoulburstReady))
            return;
        caster->RemoveAurasDueToSpell(spell_dh_devourer_reap_gather::SoulburstReady);
        Unit* target = GetExplTargetUnit();
        if (!target)
            return;
        caster->CastSpell(target, SoulburstDamage, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell()
        });
        int32 fragments = 0;
        if (AuraEffect const* fourPiece = caster->GetAuraEffect(SetBonus4Piece, EFFECT_0))
        {
            fragments = fourPiece->GetAmountAsInt();
            spell_dh_shattered_souls_base_lesser::CreateFragments(target, caster, fragments, "Soulburst");
            caster->CastSpell(caster, spell_dh_devourer_reap_gather::MomentOfCravingBuff, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_FULL_MASK,
                .TriggeringSpell = GetSpell()
            });
        }
        TC_LOG_INFO("spells.cast", "Devourer: {} Soulburst on {} ({} soul fragments)", caster->GetName(), target->GetName(), fragments);
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_dh_devourer_soulburst::HandleAfterCast);
    }
};

// 203794 - Consume Soul
class spell_dh_consume_soul_vengeance_lesser : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_DH_SOUL_FRAGMENTS_DAMAGE_TAKEN_TRACKER, EFFECT_0 }, { SPELL_DH_SHEAR_PASSIVE, EFFECT_2 } });
    }

    void CalcHealingFromDamageTaken(SpellEffectInfo const& /*effectInfo*/, Unit const* victim, int32& /*healing*/, int32& flatMod, float& /*pctMod*/) const
    {
        AuraEffect* damageTakenTracker = GetCaster()->GetAuraEffect(SPELL_DH_SOUL_FRAGMENTS_DAMAGE_TAKEN_TRACKER, EFFECT_0);
        if (!damageTakenTracker)
            return;

        Aura const* shearPassive = GetCaster()->GetAura(SPELL_DH_SHEAR_PASSIVE);
        if (!shearPassive || !shearPassive->HasEffect(EFFECT_1) || !shearPassive->HasEffect(EFFECT_2))
            return;

        flatMod += std::max<SpellEffectValue>(CalculatePct(damageTakenTracker->CalculateAmount(GetCaster()), shearPassive->GetEffect(EFFECT_1)->GetAmount()),
            victim->CountPctFromMaxHealth(shearPassive->GetEffect(EFFECT_2)->GetAmount()));
    }

    void Register() override
    {
        CalcHealing += SpellCalcHealingFn(spell_dh_consume_soul_vengeance_lesser::CalcHealingFromDamageTaken);
    }
};

// 320413 - Critical Chaos
class spell_dh_critical_chaos : public AuraScript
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
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_dh_critical_chaos::CalcAmount, EFFECT_0, SPELL_AURA_ADD_FLAT_MODIFIER);
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_dh_critical_chaos::UpdatePeriodic, EFFECT_1, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 1245453 - Cull
class spell_dh_cull : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DH_CULL_DAMAGE });
    }

    void HandleDamage(SpellEffIndex /*effIndex*/) const
    {
        int32 const souls = spell_dh_devourer_reap_gather::Gather(GetCaster(), GetSpell());
        GetCaster()->CastSpell(GetHitUnit(), SPELL_DH_CULL_DAMAGE, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell(),
            .CustomArg = souls
        });
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_dh_cull::HandleDamage, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 389718 - Cycle of Binding
class spell_dh_cycle_of_binding : public AuraScript
{
    static constexpr std::array<uint32, 5> SigilSpellsIds = { SPELL_DH_SIGIL_OF_CHAINS, SPELL_DH_SIGIL_OF_FLAME, SPELL_DH_SIGIL_OF_MISERY, SPELL_DH_SIGIL_OF_SILENCE, SPELL_DH_SIGIL_OF_SPITE };

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo(SigilSpellsIds);
    }

    void HandleEffectProc(AuraEffect const* aurEff, ProcEventInfo const& /*eventInfo*/) const
    {
        SpellHistory* history = GetTarget()->GetSpellHistory();
        SpellHistory::Duration amount = duration_cast<SpellHistory::Duration>(FloatSeconds(-aurEff->GetAmount()));

        for (uint32 spellId : SigilSpellsIds)
            history->ModifyCooldown(spellId, amount);
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_dh_cycle_of_binding::HandleEffectProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// Called by 198013 - Eye Beam and 258860 - Essence Break
// The Havoc 12.1 class set 4-piece (1296612) has Essence Break apply and benefit from Cycle of Hatred; each stack one of the two adds up to the
// fourth takes its worth off the cooldown the other already runs.
class spell_dh_cycle_of_hatred : public SpellScript
{
    static constexpr uint32 EyeBeam = 198013;
    static constexpr uint32 EssenceBreak = 258860;
    static constexpr uint32 SetBonus4Piece = 1296612;
    static constexpr uint32 MaxSharedStack = 4;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DH_CYCLE_OF_HATRED_TALENT, SPELL_DH_CYCLE_OF_HATRED_COOLDOWN_REDUCTION, SPELL_DH_CYCLE_OF_HATRED_REMOVE_STACKS });
    }

    bool Load() override
    {
        Unit const* caster = GetCaster();
        return caster->HasAuraEffect(SPELL_DH_CYCLE_OF_HATRED_TALENT, EFFECT_0) && (GetSpellInfo()->Id != EssenceBreak || caster->HasAura(SetBonus4Piece));
    }

    void HandleCycleOfHatred() const
    {
        Unit* caster = GetCaster();

        // First calculate cooldown then add another stack
        uint32 cycleOfHatredStack = caster->GetAuraCount(SPELL_DH_CYCLE_OF_HATRED_COOLDOWN_REDUCTION);
        AuraEffect const* cycleOfHatred = caster->GetAuraEffect(SPELL_DH_CYCLE_OF_HATRED_TALENT, EFFECT_0);
        caster->GetSpellHistory()->ModifyCooldown(GetSpellInfo(), -Milliseconds(static_cast<int64>(cycleOfHatred->GetAmount() * cycleOfHatredStack)));
        if (cycleOfHatredStack < MaxSharedStack && caster->HasAura(SetBonus4Piece))
            caster->GetSpellHistory()->ModifyCooldown(GetSpellInfo()->Id == EssenceBreak ? EyeBeam : EssenceBreak, -Milliseconds(static_cast<int64>(cycleOfHatred->GetAmount())));

        CastSpellExtraArgs args;
        args.SetTriggerFlags(TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR);
        args.SetTriggeringSpell(GetSpell());

        caster->CastSpell(caster, SPELL_DH_CYCLE_OF_HATRED_COOLDOWN_REDUCTION, args);
        caster->CastSpell(caster, SPELL_DH_CYCLE_OF_HATRED_REMOVE_STACKS, args);
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_dh_cycle_of_hatred::HandleCycleOfHatred);
    }
};

// 1214890 - Cycle of Hatred
class spell_dh_cycle_of_hatred_remove_stacks : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DH_CYCLE_OF_HATRED_COOLDOWN_REDUCTION });
    }

    void OnRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/) const
    {
        if (Aura* aura = GetTarget()->GetAura(SPELL_DH_CYCLE_OF_HATRED_COOLDOWN_REDUCTION))
            aura->SetStackAmount(1);
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_dh_cycle_of_hatred_remove_stacks::OnRemove, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 258887 - Cycle of Hatred
class spell_dh_cycle_of_hatred_talent : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DH_CYCLE_OF_HATRED_COOLDOWN_REDUCTION });
    }

    void OnApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/) const
    {
        Unit* target = GetTarget();
        target->CastSpell(target, SPELL_DH_CYCLE_OF_HATRED_COOLDOWN_REDUCTION, TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR);
    }

    void OnRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/) const
    {
        GetTarget()->RemoveAurasDueToSpell(SPELL_DH_CYCLE_OF_HATRED_COOLDOWN_REDUCTION);
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_dh_cycle_of_hatred_talent::OnApply, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
        AfterEffectRemove += AuraEffectRemoveFn(spell_dh_cycle_of_hatred_talent::OnRemove, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// Called by 212084 - Fel Devastation
class spell_dh_darkglare_boon : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        if (!ValidateSpellInfo({ SPELL_DH_DARKGLARE_BOON_ENERGIZE, SPELL_DH_FEL_DEVASTATION })
            || !ValidateSpellEffect({ { SPELL_DH_DARKGLARE_BOON, EFFECT_3 } }))
            return false;

        SpellInfo const* darkglareBoon = sSpellMgr->GetSpellInfo(SPELL_DH_DARKGLARE_BOON, DIFFICULTY_NONE);
        return darkglareBoon->GetEffect(EFFECT_0).CalcValue() < darkglareBoon->GetEffect(EFFECT_1).CalcValue()
            && darkglareBoon->GetEffect(EFFECT_2).CalcValue() < darkglareBoon->GetEffect(EFFECT_3).CalcValue();
    }

    bool Load() override
    {
        return GetUnitOwner()->HasAura(SPELL_DH_DARKGLARE_BOON);
    }

    void HandleEffectRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/) const
    {
        // Tooltip mentions "fully channelled" being a requirement but ingame it always reduces cooldown and energizes, even when manually cancelled
        //if (GetTargetApplication()->GetRemoveMode() != AURA_REMOVE_BY_EXPIRE)
        //    return;

        Unit* target = GetTarget();
        Aura const* darkglareBoon = target->GetAura(SPELL_DH_DARKGLARE_BOON);

        SpellHistory::Duration cooldown, categoryCooldown;
        SpellHistory::GetCooldownDurations(GetSpellInfo(), 0, &cooldown, nullptr, &categoryCooldown);
        SpellEffectValue reductionPct = frand(darkglareBoon->GetEffect(EFFECT_0)->GetAmount(), darkglareBoon->GetEffect(EFFECT_1)->GetAmount());
        SpellHistory::Duration cooldownReduction(CalculatePct(std::max(cooldown, categoryCooldown).count(), reductionPct));

        SpellEffectValue energizeValue = frand(darkglareBoon->GetEffect(EFFECT_2)->GetAmount(), darkglareBoon->GetEffect(EFFECT_3)->GetAmount());

        target->GetSpellHistory()->ModifyCooldown(SPELL_DH_FEL_DEVASTATION, -cooldownReduction);

        target->CastSpell(target, SPELL_DH_DARKGLARE_BOON_ENERGIZE, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .SpellValueOverrides = { { SPELLVALUE_BASE_POINT0, energizeValue } }
        });
    }

    void Register() override
    {
        OnEffectRemove += AuraEffectRemoveFn(spell_dh_darkglare_boon::HandleEffectRemove, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL, AURA_EFFECT_HANDLE_REAL);
    }
};

// 209426 - Darkness
class spell_dh_darkness : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_1 }, { SPELL_DH_DARKNESS, EFFECT_2 } });
    }

    void CalculateAmount(AuraEffect const* /*aurEff*/, SpellEffectValue& amount, bool& /*canBeRecalculated*/)
    {
        // Set absorbtion amount to unlimited
        amount = -1;
    }

    void Absorb(AuraEffect const* /*aurEff*/, DamageInfo& dmgInfo, uint32& absorbAmount) const
    {
        if (AuraEffect const* chanceEffect = GetEffect(EFFECT_1))
        {
            // Darkness 196718 EFFECT_2: the chance is raised by this percent outside a raid
            SpellEffectValue chance = chanceEffect->GetAmount();
            Player const* player = GetTarget()->ToPlayer();
            if (!player || !player->GetGroup() || !player->GetGroup()->isRaidGroup())
                AddPct(chance, sSpellMgr->AssertSpellInfo(SPELL_DH_DARKNESS, DIFFICULTY_NONE)->GetEffect(EFFECT_2).CalcValue());

            if (roll_chance(chance))
                absorbAmount = dmgInfo.GetDamage();
        }
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_dh_darkness::CalculateAmount, EFFECT_0, SPELL_AURA_SCHOOL_ABSORB);
        OnEffectAbsorb += AuraEffectAbsorbFn(spell_dh_darkness::Absorb, EFFECT_0);
    }
};

// 196718 - Darkness
// Id: 6615
struct areatrigger_dh_darkness : AreaTriggerAI
{
    areatrigger_dh_darkness(AreaTrigger* areaTrigger) : AreaTriggerAI(areaTrigger),
        _absorbAuraInfo(sSpellMgr->GetSpellInfo(SPELL_DH_DARKNESS_ABSORB, DIFFICULTY_NONE)) { }

    void OnUnitEnter(Unit* unit) override
    {
        Unit* caster = at->GetCaster();
        if (!caster || !caster->IsValidAssistTarget(unit, _absorbAuraInfo))
            return;

        caster->CastSpell(unit, SPELL_DH_DARKNESS_ABSORB, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .SpellValueOverrides = { { SPELLVALUE_DURATION, at->GetDuration() } }
        });
    }

    void OnUnitExit(Unit* unit, AreaTriggerExitReason /*reason*/) override
    {
        unit->RemoveAura(SPELL_DH_DARKNESS_ABSORB, at->GetCasterGuid());
    }

private:
    SpellInfo const* _absorbAuraInfo;
};

// 203819 - Demon Spikes
class spell_dh_deflecting_spikes : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ SPELL_DH_DEFLECTING_SPIKES })
            && ValidateSpellEffect({ { spellInfo->Id, EFFECT_0 } })
            && spellInfo->GetEffect(EFFECT_0).IsAura(SPELL_AURA_MOD_PARRY_PERCENT);
    }

    void HandleParryChance(WorldObject*& target) const
    {
        if (!GetCaster()->HasAura(SPELL_DH_DEFLECTING_SPIKES))
            target = nullptr;
    }

    void Register() override
    {
        OnObjectTargetSelect += SpellObjectTargetSelectFn(spell_dh_deflecting_spikes::HandleParryChance, EFFECT_0, TARGET_UNIT_CASTER);
    }
};

// 213410 - Demonic (attached to 212084 - Fel Devastation and 198013 - Eye Beam)
class spell_dh_demonic : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ _transformSpellId })
            && ValidateSpellEffect({ { SPELL_DH_DEMONIC, EFFECT_0 } })
            && sSpellMgr->AssertSpellInfo(SPELL_DH_DEMONIC, DIFFICULTY_NONE)->GetEffect(EFFECT_0).IsAura();
    }

    bool Load() override
    {
        return GetCaster()->HasAuraEffect(SPELL_DH_DEMONIC, EFFECT_0);
    }

    void TriggerMetamorphosis() const
    {
        Unit* caster = GetCaster();
        AuraEffect const* demonic = caster->GetAuraEffect(SPELL_DH_DEMONIC, EFFECT_0);
        if (!demonic)
            return;

        int32 duration = demonic->GetAmountAsInt() + GetSpell()->GetChannelDuration();

        if (Aura* aura = caster->GetAura(_transformSpellId))
        {
            aura->SetMaxDuration(aura->GetDuration() + duration);
            aura->SetDuration(aura->GetMaxDuration());
            return;
        }

        SpellCastTargets targets;
        targets.SetUnitTarget(caster);

        Spell* spell = new Spell(caster, sSpellMgr->AssertSpellInfo(_transformSpellId, DIFFICULTY_NONE),
            TRIGGERED_IGNORE_SPELL_AND_CATEGORY_CD | TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            ObjectGuid::Empty, GetSpell()->m_castId);
        spell->m_SpellVisual.SpellXSpellVisualID = 0;
        spell->m_SpellVisual.ScriptVisualID = 0;
        spell->SetSpellValue({ SPELLVALUE_DURATION, duration });
        spell->prepare(targets);
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_dh_demonic::TriggerMetamorphosis);
    }

    uint32 _transformSpellId;

public:
    explicit spell_dh_demonic(uint32 transformSpellId) : _transformSpellId(transformSpellId) { }
};

// 206478 - Demonic Appetite
class spell_dh_demonic_appetite : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DH_SHATTERED_SOUL_LESSER_RIGHT, SPELL_DH_SHATTERED_SOUL_LESSER_LEFT });
    }

    static void ShatterLesserSoulFragment(AuraScript const&, ProcEventInfo const& procEvent)
    {
        procEvent.GetActionTarget()->CastSpell(procEvent.GetActor(),
            Trinity::Containers::SelectRandomContainerElement(std::array{ SPELL_DH_SHATTERED_SOUL_LESSER_RIGHT, SPELL_DH_SHATTERED_SOUL_LESSER_LEFT }),
            TRIGGERED_DONT_REPORT_CAST_ERROR);
    }

    void Register() override
    {
        OnProc += AuraProcFn(spell_dh_demonic_appetite::ShatterLesserSoulFragment);
    }
};

// 178963 - Consume Soul
// 202644 - Consume Soul
// 228532 - Consume Soul
// 328953 - Consume Soul
// 1238743 - Consume Soul
class spell_dh_demonic_appetite_energize : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DH_DEMONIC_APPETITE_ENERGIZE });
    }

    bool Load() override
    {
        return !GetCaster()->HasAura(SPELL_DH_DEMONIC_APPETITE);
    }

    void Register() override
    {
        for (SpellEffectInfo const& spellEffectInfo : sSpellMgr->AssertSpellInfo(m_scriptSpellId, DIFFICULTY_NONE)->GetEffects())
            if (spellEffectInfo.IsEffect(SPELL_EFFECT_TRIGGER_SPELL) && spellEffectInfo.TriggerSpell == SPELL_DH_DEMONIC_APPETITE_ENERGIZE)
                OnEffectLaunchTarget += SpellEffectFn(spell_dh_demonic_appetite_energize::PreventHitDefaultEffect, spellEffectInfo.EffectIndex, SPELL_EFFECT_TRIGGER_SPELL);
    }
};

// 203720 - Demon Spikes
class spell_dh_demon_spikes : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DH_DEMON_SPIKES });
    }

    void HandleArmor(SpellEffIndex /*effIndex*/)
    {
        GetCaster()->CastSpell(GetCaster(), SPELL_DH_DEMON_SPIKES, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell()
        });
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_dh_demon_spikes::HandleArmor, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 205411 - Desperate Instincts
class spell_dh_desperate_instincts : public AuraScript
{
    static void CalculateAmount(AuraScript const&, AuraEffect const* /*aurEff*/, SpellEffectValue& amount, bool& /*canBeRecalculated*/)
    {
        amount = -1;
    }

    void HandleAbsorb(AuraEffect const* /*aurEff*/, DamageInfo const& dmgInfo, uint32& absorbAmount) const
    {
        AuraEffect const* healthLimit = GetEffect(EFFECT_0);
        AuraEffect const* damageReduction = GetEffect(EFFECT_1);
        if (!damageReduction || !healthLimit)
            return;

        Unit* target = GetTarget();
        if (target->HealthBelowPct(healthLimit->GetAmount()))
            absorbAmount = CalculatePct(dmgInfo.GetDamage(), damageReduction->GetAmount());
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_dh_desperate_instincts::CalculateAmount, EFFECT_3, SPELL_AURA_SCHOOL_ABSORB);
        OnEffectAbsorb += AuraEffectAbsorbFn(spell_dh_desperate_instincts::HandleAbsorb, EFFECT_3);
    }
};

// 1240201 - Devourer's Bite
class spell_dh_devourers_bite : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DH_DEVOURERS_BITE });
    }

    // Each application keeps its own duration: a stack drops when the application that added it runs out, and the
    // aura itself (refreshed by every application) runs out with the newest one.
    static void DropExpiredStacks(Unit* target, ObjectGuid casterGuid)
    {
        auto itr = _expiries.find({ casterGuid, target->GetGUID() });
        if (itr == _expiries.end())
            return;
        Aura* bite = target->GetAura(SPELL_DH_DEVOURERS_BITE, casterGuid);
        if (!bite)
        {
            _expiries.erase(itr);
            return;
        }
        uint32 const nowMs = GameTime::GetGameTimeMS();
        std::deque<uint32>& expiries = itr->second;
        while (!expiries.empty() && int32(expiries.front() - nowMs) <= 0)
            expiries.pop_front();
        if (!expiries.empty() && expiries.size() < bite->GetStackAmount())
            bite->ModStackAmount(int32(expiries.size()) - int32(bite->GetStackAmount()), AURA_REMOVE_BY_EXPIRE, false);
    }

    static void HandleProc(AuraScript const&, AuraEffect const* /*aurEff*/, ProcEventInfo const& eventInfo)
    {
        Unit* actor = eventInfo.GetActor();
        Unit* target = eventInfo.GetActionTarget();
        if (!target)
            return;
        bool const fresh = !target->HasAura(SPELL_DH_DEVOURERS_BITE, actor->GetGUID());
        actor->CastSpell(target, SPELL_DH_DEVOURERS_BITE, TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR);
        Aura const* bite = target->GetAura(SPELL_DH_DEVOURERS_BITE, actor->GetGUID());
        if (!bite)
            return;

        std::deque<uint32>& expiries = _expiries[{ actor->GetGUID(), target->GetGUID() }];
        if (fresh)
            expiries.clear();
        uint32 const durationMs = uint32(std::max(bite->GetMaxDuration(), 0));
        expiries.push_back(GameTime::GetGameTimeMS() + durationMs);
        // at the stack cap a new application takes the oldest one's place
        while (expiries.size() > bite->GetStackAmount())
            expiries.pop_front();
        target->m_Events.AddEventAtOffset([target, casterGuid = actor->GetGUID()]() { DropExpiredStacks(target, casterGuid); },
            Milliseconds(durationMs));

        TC_LOG_INFO("spells.cast", "Devourer: {} Devourer's Bite on {} stacks {} from {}", actor->GetName(), target->GetName(),
            bite->GetStackAmount(), eventInfo.GetSpellInfo() ? eventInfo.GetSpellInfo()->Id : 0);
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_dh_devourers_bite::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }

    // the expiry of each live application, per caster and target
    static inline std::map<std::pair<ObjectGuid, ObjectGuid>, std::deque<uint32>> _expiries;
};

// 452410 - Enduring Torment
class spell_dh_enduring_torment : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DH_ENDURING_TORMENT_BUFF, SPELL_DH_METAMORPHOSIS_TRANSFORM, SPELL_DH_METAMORPHOSIS_DEVOURER_TRANSFORM });
    }

    void HandlePeriodic(AuraEffect const* aurEff) const
    {
        Unit* target = GetTarget();
        Aura* statBuff = target->GetOwnedAura(SPELL_DH_ENDURING_TORMENT_BUFF);

        if (target->HasAura(SPELL_DH_METAMORPHOSIS_TRANSFORM) || target->HasAura(SPELL_DH_METAMORPHOSIS_DEVOURER_TRANSFORM))
        {
            if (statBuff)
                target->RemoveOwnedAura(statBuff);
        }
        else if (!statBuff)
        {
            target->CastSpell(target, SPELL_DH_ENDURING_TORMENT_BUFF, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
                .TriggeringAura = aurEff
            });
        }
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_dh_enduring_torment::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 453314 - Enduring Torment
class spell_dh_enduring_torment_buff : public SpellScript
{
    bool Load() override
    {
        return GetCaster()->IsPlayer();
    }

    template <ChrSpecialization Spec>
    void PreventEffect(WorldObject*& target) const
    {
        if (GetCaster()->ToPlayer()->GetPrimarySpecialization() != Spec)
            target = nullptr;
    }

    void Register() override
    {
        OnObjectTargetSelect += SpellObjectTargetSelectFn(spell_dh_enduring_torment_buff::PreventEffect<ChrSpecialization::DemonHunterHavoc>, EFFECT_0, TARGET_UNIT_CASTER);
        OnObjectTargetSelect += SpellObjectTargetSelectFn(spell_dh_enduring_torment_buff::PreventEffect<ChrSpecialization::DemonHunterHavoc>, EFFECT_1, TARGET_UNIT_CASTER);
        OnObjectTargetSelect += SpellObjectTargetSelectFn(spell_dh_enduring_torment_buff::PreventEffect<ChrSpecialization::DemonHunterDevourer>, EFFECT_2, TARGET_UNIT_CASTER);
        OnObjectTargetSelect += SpellObjectTargetSelectFn(spell_dh_enduring_torment_buff::PreventEffect<ChrSpecialization::DemonHunterDevourer>, EFFECT_3, TARGET_UNIT_CASTER);
    }
};

// 307046 - Elysian Decree (Kyrian)
// 389860 - Sigil of Spite
class spell_dh_elysian_decree : public SpellScript
{
public:
    spell_dh_elysian_decree(uint32 primarySpellId) : _primarySpellId(primarySpellId) { }

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { _primarySpellId, EFFECT_2 } })
            && sSpellMgr->AssertSpellInfo(_primarySpellId, DIFFICULTY_NONE)->GetEffect(EFFECT_2).IsEffect(SPELL_EFFECT_DUMMY)
            && spell_dh_shattered_souls_base_lesser::Validate();
    }

    bool Load() override
    {
        _maxFragmentsToCreate = sSpellMgr->AssertSpellInfo(_primarySpellId, GetCastDifficulty())->GetEffect(EFFECT_2).CalcValueAsInt(GetCaster());
        _fragmentsToCreate = _maxFragmentsToCreate;
        return true;
    }

    void CreateLesserSoulFragments(SpellEffIndex effIndex)
    {
        // spawn more than 1 fragment per target if there are less than 3 total targets
        int32 fragments = 1 + std::max(int32(_maxFragmentsToCreate - GetUnitTargetCountForEffect(effIndex)), 0);
        fragments = std::min(fragments, _fragmentsToCreate);

        spell_dh_shattered_souls_base_lesser::CreateFragments(GetHitUnit(), GetCaster(), fragments);

        _fragmentsToCreate -= fragments;
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_dh_elysian_decree::CreateLesserSoulFragments, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }

private:
    uint32 _primarySpellId;
    int32 _maxFragmentsToCreate = 0;
    int32 _fragmentsToCreate = 0;
};

// 1225826 - Eradicate
class spell_dh_eradicate : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DH_ERADICATE_DAMAGE, SPELL_DH_ERADICATE_DAMAGE_METAMORPHOSIS, SPELL_DH_VOID_METAMORPHOSIS_BUFF });
    }

    void HandleDamage(SpellEffIndex /*effIndex*/) const
    {
        Unit* caster = GetCaster();
        int32 const souls = spell_dh_devourer_reap_gather::Gather(caster, GetSpell());
        caster->CastSpell(GetHitUnit(), caster->HasAura(SPELL_DH_VOID_METAMORPHOSIS_BUFF)
            ? SPELL_DH_ERADICATE_DAMAGE_METAMORPHOSIS : SPELL_DH_ERADICATE_DAMAGE, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell(),
            .CustomArg = souls
        });
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_dh_eradicate::HandleDamage, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 1238488 - Moment of Craving (attached to 473728 - Void Ray)
class spell_dh_eradicate_enabler : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DH_ERADICATE_TALENT, SPELL_DH_ERADICATE_ENABLER });
    }

    bool Load() override
    {
        return GetUnitOwner()->HasAura(SPELL_DH_ERADICATE_TALENT);
    }

    void HandleAfterRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/) const
    {
        if (GetTargetApplication()->GetRemoveMode() != AURA_REMOVE_BY_EXPIRE)
            return;

        Unit* target = GetTarget();
        target->CastSpell(target, SPELL_DH_ERADICATE_ENABLER, TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR);
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_dh_eradicate_enabler::HandleAfterRemove, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL, AURA_EFFECT_HANDLE_REAL);
    }
};

// 258860 - Essence Break
class spell_dh_essence_break : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DH_ESSENCE_BREAK_DEBUFF });
    }

    void HandleDebuff(SpellEffIndex /*effIndex*/) const
    {
        Unit* caster = GetCaster();

        // debuff application is slightly delayed on official servers (after animation fully finishes playing)
        caster->m_Events.AddEventAtOffset([caster, targets = CastSpellTargetArg(GetHitUnit())]() mutable
        {
            if (!targets.Targets)
                return;

            targets.Targets->Update(caster);

            caster->CastSpell(targets, SPELL_DH_ESSENCE_BREAK_DEBUFF, TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR);
        }, 300ms);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_dh_essence_break::HandleDebuff, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 198013 - Eye Beam
// Eternal Hunt: the empowered beam ticks with its own damage spell, and a full channel readies the Blade Dance refresh.
// Final Breath: a full channel ends with one more tick at effect 0 percent of a tick's damage.
class spell_dh_eye_beam : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DH_EYE_BEAM_DAMAGE, HavocDemonHunter::EmpoweredEyeBeam, HavocDemonHunter::EmpoweredEyeBeamDamage, HavocDemonHunter::EternalHuntBuff });
    }

    static void CastTick(Unit* caster, AuraEffect const* aurEff, std::any customArg)
    {
        caster->CastSpell(nullptr, caster->HasAura(HavocDemonHunter::EmpoweredEyeBeam) ? HavocDemonHunter::EmpoweredEyeBeamDamage : uint32(SPELL_DH_EYE_BEAM_DAMAGE), CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringAura = aurEff,
            .CustomArg = std::move(customArg)
        });
    }

    void HandleEffectPeriodic(AuraEffect const* aurEff) const
    {
        if (Unit* caster = GetCaster())
            CastTick(caster, aurEff, {});
    }

    void HandleEffectRemove(AuraEffect const* aurEff, AuraEffectHandleModes /*mode*/) const
    {
        Unit* caster = GetCaster();
        if (!caster)
            return;
        if (GetTargetApplication()->GetRemoveMode() == AURA_REMOVE_BY_EXPIRE)
        {
            if (AuraEffect const* finalBreath = caster->GetAuraEffect(HavocDemonHunter::FinalBreath, EFFECT_0))
                CastTick(caster, aurEff, HavocDemonHunter::DamagePct{ .Pct = float(finalBreath->GetAmount()) });
            if (caster->HasAura(HavocDemonHunter::EternalHuntBladeDance))
                caster->CastSpell(caster, HavocDemonHunter::EternalHuntBuff, HavocDemonHunter::Triggered());
        }
        caster->RemoveAurasDueToSpell(HavocDemonHunter::EmpoweredEyeBeam);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_dh_eye_beam::HandleEffectPeriodic, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL);
        AfterEffectRemove += AuraEffectRemoveFn(spell_dh_eye_beam::HandleEffectRemove, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL, AURA_EFFECT_HANDLE_REAL);
    }
};

// 198030, 1287949 - Eye Beam: the Final Breath tick deals its percent of a tick
class spell_dh_eye_beam_final_breath : public SpellScript
{
    void HandleDamage(SpellEffectInfo const& /*effectInfo*/, Unit const* /*victim*/, int32 const& /*damage*/, int32 const& /*flatMod*/, float& pctMod) const
    {
        if (HavocDemonHunter::DamagePct const* tick = std::any_cast<HavocDemonHunter::DamagePct>(&GetSpell()->m_customArg))
            pctMod *= tick->Pct / 100.0f;
    }

    void Register() override
    {
        CalcDamage += SpellCalcDamageFn(spell_dh_eye_beam_final_breath::HandleDamage);
    }
};

// Called by 228477 - Soul Cleave
class spell_dh_feast_of_souls : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DH_FEAST_OF_SOULS, SPELL_DH_FEAST_OF_SOULS_PERIODIC_HEAL });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_DH_FEAST_OF_SOULS);
    }

    void HandleHeal() const
    {
        GetCaster()->CastSpell(GetCaster(), SPELL_DH_FEAST_OF_SOULS_PERIODIC_HEAL, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell()
        });
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_dh_feast_of_souls::HandleHeal);
    }
};

// 1237270 - Feast of Souls (attached to 1223628 - Consume Soul)
class spell_dh_feast_of_souls_devourer : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DH_FEAST_OF_SOULS_DEVOURER_TALENT, SPELL_DH_FEAST_OF_SOULS_DEVOURER_BUFF });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_DH_FEAST_OF_SOULS_DEVOURER_TALENT);
    }

    void HandleCharge(SpellEffIndex /*effIndex*/) const
    {
        Unit* caster = GetCaster();
        caster->CastSpell(caster, SPELL_DH_FEAST_OF_SOULS_DEVOURER_BUFF, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell()
        });
        if (Aura const* feast = caster->GetAura(SPELL_DH_FEAST_OF_SOULS_DEVOURER_BUFF))
            TC_LOG_INFO("spells.cast", "Devourer: {} Feast of Souls stacks {} amount {}", caster->GetName(), feast->GetStackAmount(),
                feast->GetEffect(EFFECT_0) ? feast->GetEffect(EFFECT_0)->GetAmountAsInt() : 0);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_dh_feast_of_souls_devourer::HandleCharge, EFFECT_0, SPELL_EFFECT_ENERGIZE);
    }
};

// 212084 - Fel Devastation
class spell_dh_fel_devastation : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DH_FEL_DEVASTATION_HEAL });
    }

    void HandlePeriodicEffect(AuraEffect const* aurEff) const
    {
        if (Unit* caster = GetCaster())
            caster->CastSpell(caster, SPELL_DH_FEL_DEVASTATION_HEAL, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
                .TriggeringAura = aurEff
            });
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_dh_fel_devastation::HandlePeriodicEffect, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL);
    }
};

// Called by 258920 - Immolation Aura
class spell_dh_fel_flame_fortification : public AuraScript
{
    bool Validate(SpellInfo const* /*spell*/) override
    {
        return ValidateSpellInfo({ SPELL_DH_FEL_FLAME_FORTIFICATION_TALENT, SPELL_DH_FEL_FLAME_FORTIFICATION_MOD_DAMAGE });
    }

    bool Load() override
    {
        return GetUnitOwner()->HasAura(SPELL_DH_FEL_FLAME_FORTIFICATION_TALENT);
    }

    void OnApply(AuraEffect const* aurEff, AuraEffectHandleModes /*mode*/) const
    {
        Unit* target = GetTarget();
        target->CastSpell(target, SPELL_DH_FEL_FLAME_FORTIFICATION_MOD_DAMAGE, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringAura = aurEff,
            .OriginalCastId = aurEff->GetBase()->GetCastId()
        });
    }

    void OnRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/) const
    {
        GetTarget()->RemoveAurasDueToSpell(SPELL_DH_FEL_FLAME_FORTIFICATION_MOD_DAMAGE);
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_dh_fel_flame_fortification::OnApply, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL, AURA_EFFECT_HANDLE_REAL);
        AfterEffectRemove += AuraEffectRemoveFn(spell_dh_fel_flame_fortification::OnRemove, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL, AURA_EFFECT_HANDLE_REAL);
    }
};

// 195072 - Fel Rush
// The strike 192611 hits along its line in front of the caster; the run 197922 (197923 in the air or in water) carries a player
// through its client, at the set speed of its effect 6 for its duration.
class spell_dh_fel_rush : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DH_FEL_RUSH_WATER_AIR })
            && ValidateSpellEffect({ { SPELL_DH_FEL_RUSH_DMG, EFFECT_0 }, { SPELL_DH_FEL_RUSH_GROUND, EFFECT_6 } });
    }

    SpellCastResult CheckRoot() const
    {
        return GetCaster()->HasUnitState(UNIT_STATE_ROOT) ? SPELL_FAILED_ROOTED : SPELL_CAST_OK;
    }

    void HandleRush(SpellEffIndex /*effIndex*/) const
    {
        Unit* caster = GetCaster();
        CastSpellExtraArgs args(TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR);
        args.SetTriggeringSpell(GetSpell());

        SpellInfo const* strike = sSpellMgr->AssertSpellInfo(SPELL_DH_FEL_RUSH_DMG, GetCastDifficulty());
        float const strikeLength = strike->GetEffect(EFFECT_0).CalcRadius(caster, SpellTargetIndex::TargetB).Max;
        // before the run, whose aura allows no cast; a wall ends the line, as a destination out of sight fails the cast
        caster->CastSpell(caster->GetFirstCollisionPosition(strikeLength, 0.0f), SPELL_DH_FEL_RUSH_DMG, args);
        caster->CastSpell(caster, caster->IsFalling() || caster->IsInWater() ? SPELL_DH_FEL_RUSH_WATER_AIR : SPELL_DH_FEL_RUSH_GROUND, args);

        // no client runs a bot or a creature
        if (Player const* player = caster->ToPlayer(); player && !player->GetSession()->IsBotSession())
            return;
        SpellInfo const* run = sSpellMgr->AssertSpellInfo(SPELL_DH_FEL_RUSH_GROUND, GetCastDifficulty());
        float const speed = float(run->GetEffect(EFFECT_6).CalcValue(caster));
        float const distance = speed * float(run->GetDuration()) / float(IN_MILLISECONDS);
        caster->GetMotionMaster()->MoveCharge(EVENT_CHARGE, caster->GetFirstCollisionPosition(distance, 0.0f), speed, {}, true);
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_dh_fel_rush::CheckRoot);
        OnEffectHitTarget += SpellEffectFn(spell_dh_fel_rush::HandleRush, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 232893 - Felblade
class spell_dh_felblade : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DH_FELBLADE_CHARGE });
    }

    void HandleCharge(SpellEffIndex /*effIndex*/) const
    {
        uint32 spellToCast = GetCaster()->IsWithinMeleeRange(GetHitUnit()) ? SPELL_DH_FELBLADE_DAMAGE : SPELL_DH_FELBLADE_CHARGE;
        GetCaster()->CastSpell(GetHitUnit(), spellToCast, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell()
        });
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_dh_felblade::HandleCharge, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 213241 - Felblade Charge
class spell_dh_felblade_charge : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DH_FELBLADE_DAMAGE });
    }

    void HandleDamage(SpellEffIndex /*effIndex*/) const
    {
        GetCaster()->CastSpell(GetHitUnit(), SPELL_DH_FELBLADE_DAMAGE, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell()
        });
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_dh_felblade_charge::HandleDamage, EFFECT_0, SPELL_EFFECT_CHARGE);
    }
};

// 203557 - Felblade (Vengeance cooldow reset proc aura)
// 236167 - Felblade (Havoc cooldow reset proc aura)
class spell_dh_felblade_cooldown_reset_proc : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DH_FELBLADE });
    }

    void HandleProc(AuraEffect const* /*aurEff*/, ProcEventInfo const& /*eventInfo*/) const
    {
        GetTarget()->GetSpellHistory()->ResetCooldown(SPELL_DH_FELBLADE, true);
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_dh_felblade_cooldown_reset_proc::HandleProc, EFFECT_0, SPELL_AURA_PROC_TRIGGER_SPELL);
    }
};

// 204021 - Fiery Brand
class spell_dh_fiery_brand : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DH_FIERY_BRAND_DEBUFF_RANK_1, SPELL_DH_FIERY_BRAND_DEBUFF_RANK_2, SPELL_DH_FIERY_BRAND_RANK_2 });
    }

    void HandleDamage(SpellEffIndex /*effIndex*/) const
    {
        GetCaster()->CastSpell(GetHitUnit(), GetCaster()->HasAura(SPELL_DH_FIERY_BRAND_RANK_2) ? SPELL_DH_FIERY_BRAND_DEBUFF_RANK_2 : SPELL_DH_FIERY_BRAND_DEBUFF_RANK_1,
            CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
                .TriggeringSpell = GetSpell()
        });
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_dh_fiery_brand::HandleDamage, EFFECT_1, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 1240203 - Focused Ray (attached to 1213649 - Void Ray)
class spell_dh_focused_ray : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_DH_FOCUSED_RAY, EFFECT_1 } });
    }

    bool Load() override
    {
        Aura const* focusedRay = GetCaster()->GetAura(SPELL_DH_FOCUSED_RAY);
        if (!focusedRay)
            return false;

        AuraEffect const* damageBonus = focusedRay->GetEffect(EFFECT_0);
        AuraEffect const* maxTargets = focusedRay->GetEffect(EFFECT_1);
        if (!maxTargets || !damageBonus)
            return false;

        _damageBonus = damageBonus->GetAmount();
        _maxTargets = maxTargets->GetAmountAsInt();
        return true;
    }

    void HandleDamage(SpellEffectInfo const& effectInfo, Unit const* /*victim*/, int32 const& /*damage*/, int32 const& /*flatMod*/, float& pctMod) const
    {
        if (GetUnitTargetCountForEffect(effectInfo.EffectIndex) <= _maxTargets)
            AddPct(pctMod, _damageBonus);
    }

    void Register() override
    {
        CalcDamage += SpellCalcDamageFn(spell_dh_focused_ray::HandleDamage);
    }

    SpellEffectValue _damageBonus = 0.0;
    int64 _maxTargets = 0;
};

// Called by 198013 - Eye Beam
class spell_dh_furious_gaze : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DH_FURIOUS_GAZE, SPELL_DH_FURIOUS_GAZE_BUFF });
    }

    bool Load() override
    {
        return GetUnitOwner()->HasAura(SPELL_DH_FURIOUS_GAZE);
    }

    void HandleAfterRemove(AuraEffect const* aurEff, AuraEffectHandleModes /*mode*/) const
    {
        if (GetTargetApplication()->GetRemoveMode() != AURA_REMOVE_BY_EXPIRE)
            return;

        Unit* target = GetTarget();
        target->CastSpell(target, SPELL_DH_FURIOUS_GAZE_BUFF, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringAura = aurEff
        });
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_dh_furious_gaze::HandleAfterRemove, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL, AURA_EFFECT_HANDLE_REAL);
    }
};

// 342817 - Glaive Tempest
// ID - 21832
struct at_dh_glaive_tempest : AreaTriggerAI
{
    using AreaTriggerAI::AreaTriggerAI;

    void OnCreate(Spell const* /*creatingSpell*/) override
    {
        _scheduler.Schedule(0ms, [this](TaskContext& task)
        {
            FloatMilliseconds period = 500ms; // 500ms, affected by haste
            if (Unit* caster = at->GetCaster())
            {
                period *= *caster->m_unitData->ModHaste;
                caster->CastSpell(at->GetPosition(), SPELL_DH_GLAIVE_TEMPEST, TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR);
                caster->CastSpell(at->GetPosition(), SPELL_DH_GLAIVE_TEMPEST, TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR);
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
};

// 131347 - Glide
class spell_dh_glide : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo
        ({
            SPELL_DH_GLIDE_KNOCKBACK,
            SPELL_DH_GLIDE_KNOCKBACK_ENHANCED,
            SPELL_DH_GLIDE_DURATION,
            SPELL_DH_VENGEFUL_RETREAT_TRIGGER,
            SPELL_DH_FEL_RUSH,
            SPELL_DH_WINGS_OF_WRATH
        });
    }

    SpellCastResult CheckCast()
    {
        Unit* caster = GetCaster();
        if (caster->IsMounted() || caster->GetVehicleBase())
            return SPELL_FAILED_DONT_REPORT;

        if (!caster->IsFalling())
            return SPELL_FAILED_NOT_ON_GROUND;

        return SPELL_CAST_OK;
    }

    void HandleCast()
    {
        Player* caster = GetCaster()->ToPlayer();
        if (!caster)
            return;

        caster->CastSpell(caster, caster->HasAura(SPELL_DH_WINGS_OF_WRATH) ? SPELL_DH_GLIDE_KNOCKBACK_ENHANCED : SPELL_DH_GLIDE_KNOCKBACK, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell()
        });
        caster->CastSpell(caster, SPELL_DH_GLIDE_DURATION, TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR);

        caster->GetSpellHistory()->StartCooldown(sSpellMgr->AssertSpellInfo(SPELL_DH_VENGEFUL_RETREAT_TRIGGER, GetCastDifficulty()), 0, nullptr, false, 250ms);
        caster->GetSpellHistory()->StartCooldown(sSpellMgr->AssertSpellInfo(SPELL_DH_FEL_RUSH, GetCastDifficulty()), 0, nullptr, false, 250ms);
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_dh_glide::CheckCast);
        BeforeCast += SpellCastFn(spell_dh_glide::HandleCast);
    }
};

// 131347 - Glide
class spell_dh_glide_AuraScript : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DH_GLIDE_DURATION });
    }

    void OnRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        GetTarget()->RemoveAura(SPELL_DH_GLIDE_DURATION);
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_dh_glide_AuraScript::OnRemove, EFFECT_0, SPELL_AURA_FEATHER_FALL, AURA_EFFECT_HANDLE_REAL);
    }
};

// 197154 - Glide
class spell_dh_glide_timer : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DH_GLIDE });
    }

    void OnRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        GetTarget()->RemoveAura(SPELL_DH_GLIDE);
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_dh_glide_timer::OnRemove, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 1239123 - Hungering Slash
// 1245470 - Reaper's Toll
class spell_dh_hungering_slash : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo
        ({
            SPELL_DH_HUNGERING_SLASH_DAMAGE,
            SPELL_DH_HUNGERING_SLASH_ENERGIZE,
            SPELL_DH_VOIDSTEP,
            SPELL_DH_HUNGERING_SLASH_ENABLER,
            SPELL_DH_REAPERS_TOLL_ENABLER
        });
    }

    void OnApply(AuraEffect const* aurEff, AuraEffectHandleModes /*mode*/) const
    {
        Unit* target = GetTarget();
        CastSpellExtraArgs args;
        args.TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR;
        args.TriggeringAura = aurEff;

        target->CastSpell(target, SPELL_DH_VOIDSTEP, args);
        target->CastSpell(target->GetPosition(), SPELL_DH_HUNGERING_SLASH_DAMAGE, args);
        target->CastSpell(target, SPELL_DH_HUNGERING_SLASH_ENERGIZE, args);

        switch (GetId())
        {
            case SPELL_DH_HUNGERING_SLASH:
                target->RemoveAurasDueToSpell(SPELL_DH_HUNGERING_SLASH_ENABLER);
                break;
            case SPELL_DH_REAPERS_TOLL:
                target->RemoveAurasDueToSpell(SPELL_DH_REAPERS_TOLL_ENABLER);
                break;
            default:
                break;
        }
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_dh_hungering_slash::OnApply, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 1239127 - Hungering Slash
class spell_dh_hungering_slash_damage : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return spell_dh_shattered_souls_base_lesser::Validate();
    }

    void HandleSoulFragments(SpellEffIndex effIndex) const
    {
        // fragments are spawned only once
        if (GetUnitTargetIndexForEffect(GetHitUnit()->GetGUID(), effIndex) == 0)
            spell_dh_shattered_souls_base_lesser::CreateFragments(GetHitUnit(), GetCaster(), urand(1, 2), "Hungering Slash");
    }

    // Singular Strikes effect 1: the caster's target takes the bonus
    void HandleSingularStrikes(SpellEffectInfo const& /*effectInfo*/, Unit const* victim, int32 const& /*damage*/, int32 const& /*flatMod*/, float& pctMod) const
    {
        Unit* caster = GetCaster();
        AuraEffect const* singularStrikes = caster->GetAuraEffect(SPELL_DH_SINGULAR_STRIKES, EFFECT_1);
        if (!singularStrikes || !victim)
            return;

        Unit const* primary = caster->GetVictim();
        if (!primary)
            if (Player const* player = caster->ToPlayer())
                primary = player->GetSelectedUnit();
        if (victim == primary)
            AddPct(pctMod, singularStrikes->GetAmount());
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_dh_hungering_slash_damage::HandleSoulFragments, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
        CalcDamage += SpellCalcDamageFn(spell_dh_hungering_slash_damage::HandleSingularStrikes);
    }
};

// 1239519 - Hungering Slash (attached to 1246167 - The Hunt and 1245412 - Voidblade)
class spell_dh_hungering_slash_enabler : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ SPELL_DH_HUNGERING_SLASH_TALENT, SPELL_DH_HUNGERING_SLASH_ENABLER })
            && ValidateSpellEffect({ { spellInfo->Id, EFFECT_0 } })
            && spellInfo->GetEffect(EFFECT_0).TargetA.GetTarget() == TARGET_UNIT_TARGET_ENEMY;
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_DH_HUNGERING_SLASH_TALENT);
    }

    void HandleEnabler(SpellEffIndex /*effIndex*/) const
    {
        Unit* caster = GetCaster();
        caster->CastSpell(caster, SPELL_DH_HUNGERING_SLASH_ENABLER, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell()
        });
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_dh_hungering_slash_enabler::HandleEnabler, EFFECT_0, SPELL_EFFECT_ANY);
    }
};

// 258920 - Immolation Aura
// 427912 - Immolation Aura
// 427913 - Immolation Aura
// 427914 - Immolation Aura
// 427915 - Immolation Aura
// 258922 - Immolation Aura (periodic tick)
// 427908 - Immolation Aura (periodic tick)
// 427910 - Immolation Aura (periodic tick)
// 427911 - Immolation Aura (periodic tick)
// 427916 - Immolation Aura (periodic tick)
class spell_dh_immolation_aura_energize : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_2 } })
            && spellInfo->GetEffect(EFFECT_1).IsEffect(SPELL_EFFECT_ENERGIZE)
            && spellInfo->GetEffect(EFFECT_2).IsEffect(SPELL_EFFECT_ENERGIZE);
    }

    bool Load() override
    {
        return GetCaster()->IsPlayer();
    }

    template <ChrSpecialization Spec>
    void PreventEffect(WorldObject*& target) const
    {
        if (GetCaster()->ToPlayer()->GetPrimarySpecialization() != Spec)
            target = nullptr;
    }

    void Register() override
    {
        OnObjectTargetSelect += SpellObjectTargetSelectFn(spell_dh_immolation_aura_energize::PreventEffect<ChrSpecialization::DemonHunterHavoc>, EFFECT_1, TARGET_UNIT_CASTER);
        OnObjectTargetSelect += SpellObjectTargetSelectFn(spell_dh_immolation_aura_energize::PreventEffect<ChrSpecialization::DemonHunterVengeance>, EFFECT_2, TARGET_UNIT_CASTER);
    }
};

// 258920 - Immolation Aura
// Immolation Aura 320364: the cast strikes the enemies around the caster before the first tick.
class spell_dh_immolation_aura_initial : public SpellScript
{
    static constexpr uint32 InitialDamageRank = 320364;
    static constexpr uint32 InitialDamage     = 258921;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ InitialDamageRank, InitialDamage });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(InitialDamageRank);
    }

    void HandleAfterCast() const
    {
        GetCaster()->CastSpell(GetCaster(), InitialDamage, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell()
        });
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_dh_immolation_aura_initial::HandleAfterCast);
    }
};

// 320331 - Infernal Armor (attached to 1241937 - Soul Immolation and 258920 - Immolation Aura)
class spell_dh_infernal_armor : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DH_INFERNAL_ARMOR_DAMAGE, SPELL_DH_INFERNAL_ARMOR_TALENT });
    }

    bool Load() override
    {
        return GetUnitOwner()->HasAura(SPELL_DH_INFERNAL_ARMOR_TALENT);
    }

    static void HandleInfernalArmor(AuraScript const&, ProcEventInfo const& procEvent)
    {
        if (Unit* attacker = procEvent.GetActor())
            procEvent.GetActionTarget()->CastSpell(attacker, SPELL_DH_INFERNAL_ARMOR_DAMAGE, TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR);
    }

    void Register() override
    {
        OnProc += AuraProcFn(spell_dh_infernal_armor::HandleInfernalArmor);
    }
};

// Called by 162264 - Metamorphosis
class spell_dh_inner_demon : public AuraScript
{
    bool Validate(SpellInfo const* /*spell*/) override
    {
        return ValidateSpellInfo({ SPELL_DH_INNER_DEMON_TALENT, SPELL_DH_INNER_DEMON_BUFF });
    }

    bool Load() override
    {
        return GetUnitOwner()->HasAura(SPELL_DH_INNER_DEMON_TALENT); // This spell has a proc, but is just a copypaste from spell 390145 (also don't have a 5s cooldown)
    }

    void OnApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/) const
    {
        Unit* target = GetTarget();
        target->CastSpell(target, SPELL_DH_INNER_DEMON_BUFF, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
        });
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_dh_inner_demon::OnApply, EFFECT_0, SPELL_AURA_TRANSFORM, AURA_EFFECT_HANDLE_REAL_OR_REAPPLY_MASK);
    }
};

// 390139 - Inner Demon
// ID - 26749
struct at_dh_inner_demon : AreaTriggerAI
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

        Position destPos = at->GetFirstCollisionPosition(spellInfo->GetEffect(EFFECT_0).CalcValue(caster) + at->GetMaxSearchRadius(), at->GetRelativeAngle(caster));
        PathGenerator path(at);

        path.CalculatePath(destPos.GetPositionX(), destPos.GetPositionY(), destPos.GetPositionZ(), false);

        at->InitSplines(path.GetPath());
    }

    void OnRemove() override
    {
        if (Unit* caster = at->GetCaster())
            caster->CastSpell(caster->GetPosition(), SPELL_DH_INNER_DEMON_DAMAGE, TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR);
    }
};

// 388118 - Know Your Enemy
class spell_dh_know_your_enemy : public AuraScript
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
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_dh_know_your_enemy::CalcAmount, EFFECT_0, SPELL_AURA_MOD_CRIT_DAMAGE_BONUS);
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_dh_know_your_enemy::UpdatePeriodic, EFFECT_1, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 209258 - Last Resort
class spell_dh_last_resort : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ SPELL_DH_UNCONTAINED_FEL, SPELL_DH_METAMORPHOSIS_VENGEANCE_TRANSFORM })
            && ValidateSpellEffect({ { spellInfo->Id, EFFECT_1 } });
    }

    void HandleAbsorb(AuraEffect const* /*aurEff*/, DamageInfo const& /*dmgInfo*/, uint32& absorbAmount)
    {
        Unit* target = GetTarget();
        if (target->HasAura(SPELL_DH_UNCONTAINED_FEL))
        {
            absorbAmount = 0;
            return;
        }

        PreventDefaultAction();

        CastSpellExtraArgs castArgs = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR | TRIGGERED_IGNORE_SPELL_AND_CATEGORY_CD;

        target->CastSpell(target, SPELL_DH_METAMORPHOSIS_VENGEANCE_TRANSFORM, castArgs);
        target->CastSpell(target, SPELL_DH_UNCONTAINED_FEL, castArgs);

        target->SetHealth(target->CountPctFromMaxHealth(GetEffectInfo(EFFECT_1).CalcValue(target)));
    }

    void Register() override
    {
        OnEffectAbsorb += AuraEffectAbsorbOverkillFn(spell_dh_last_resort::HandleAbsorb, EFFECT_0);
    }
};

// 1238488 - Moment of Craving (attached to 473728 - Void Ray)
class spell_dh_moment_of_craving : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DH_MOMENT_OF_CRAVING_TALENT, SPELL_DH_MOMENT_OF_CRAVING_BUFF, SPELL_DH_REAP });
    }

    bool Load() override
    {
        return GetUnitOwner()->HasAura(SPELL_DH_MOMENT_OF_CRAVING_TALENT);
    }

    void HandleAfterRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/) const
    {
        if (GetTargetApplication()->GetRemoveMode() != AURA_REMOVE_BY_EXPIRE)
            return;

        Unit* target = GetTarget();
        target->GetSpellHistory()->RestoreCharge(sSpellMgr->AssertSpellInfo(SPELL_DH_REAP, GetCastDifficulty())->ChargeCategoryId);
        target->CastSpell(target, SPELL_DH_MOMENT_OF_CRAVING_BUFF, TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR);
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_dh_moment_of_craving::HandleAfterRemove, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL, AURA_EFFECT_HANDLE_REAL);
    }
};

// 452414 - Monster Rising
class spell_dh_monster_rising : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DH_MONSTER_RISING_AGILITY, SPELL_DH_METAMORPHOSIS_TRANSFORM, SPELL_DH_METAMORPHOSIS_VENGEANCE_TRANSFORM });
    }

    void HandlePeriodic(AuraEffect const* aurEff) const
    {
        Unit* target = GetTarget();
        AuraApplication* statBuff = target->GetAuraApplication(SPELL_DH_MONSTER_RISING_AGILITY);

        if (target->HasAura(SPELL_DH_METAMORPHOSIS_TRANSFORM) || target->HasAura(SPELL_DH_METAMORPHOSIS_VENGEANCE_TRANSFORM))
        {
            if (statBuff)
                target->RemoveAura(statBuff);
        }
        else if (!statBuff)
        {
            target->CastSpell(target, SPELL_DH_MONSTER_RISING_AGILITY, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
                .TriggeringAura = aurEff
            });
        }
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_dh_monster_rising::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 427794 - Never Say Die
class spell_dh_never_say_die : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_5 } })
            && spellInfo->GetEffect(EFFECT_1).IsAura(SPELL_AURA_DUMMY)
            && spellInfo->GetEffect(EFFECT_2).IsAura(SPELL_AURA_DUMMY);
    }

    void CalcDamageBuff(AuraEffect const* /*aurEff*/, SpellEffectValue& amount, bool& /*canBeRecalculated*/) const
    {
        if (AuraEffect const* healthLimitHolder = GetEffect(EFFECT_2))
            if (AuraEffect const* damageValueHolder = GetEffect(EFFECT_0))
                amount = GetUnitOwner()->HealthAbovePct(healthLimitHolder->GetAmount()) ? damageValueHolder->GetAmount() : 0.0f;
    }

    void CalcLeechBuff(AuraEffect const* /*aurEff*/, SpellEffectValue& amount, bool& /*canBeRecalculated*/) const
    {
        if (AuraEffect const* healthLimitHolder = GetEffect(EFFECT_2))
            if (AuraEffect const* leechValueHolder = GetEffect(EFFECT_1))
                amount = !GetUnitOwner()->HealthAbovePct(healthLimitHolder->GetAmount()) ? leechValueHolder->GetAmount() : 0.0f;
    }

    void UpdatePeriodic(AuraEffect const* aurEff) const
    {
        if (AuraEffect* damageMod = GetEffect(EFFECT_3))
            damageMod->RecalculateAmount(aurEff);

        if (AuraEffect* periodicDamageMod = GetEffect(EFFECT_4))
            periodicDamageMod->RecalculateAmount(aurEff);

        if (AuraEffect* leech = GetEffect(EFFECT_5))
            leech->RecalculateAmount(aurEff);
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_dh_never_say_die::CalcDamageBuff, EFFECT_3, SPELL_AURA_ADD_PCT_MODIFIER);
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_dh_never_say_die::CalcDamageBuff, EFFECT_4, SPELL_AURA_ADD_PCT_MODIFIER);
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_dh_never_say_die::CalcLeechBuff, EFFECT_5, SPELL_AURA_MOD_LEECH);
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_dh_never_say_die::UpdatePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 207387 - Painbringer
class spell_dh_painbringer : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DH_PAINBRINGER_STACK });
    }

    void HandleProc(ProcEventInfo const& eventInfo) const
    {
        Unit* target = eventInfo.GetActor();
        target->CastSpell(target, SPELL_DH_PAINBRINGER_STACK, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = eventInfo.GetProcSpell()
        });
    }

    void Register() override
    {
        OnProc += AuraProcFn(spell_dh_painbringer::HandleProc);
    }
};

// 212988 - Painbringer
class spell_dh_painbringer_reduce_damage : public AuraScript
{
    bool Validate(SpellInfo const* /*spell*/) override
    {
        return ValidateSpellInfo({ SPELL_DH_PAINBRINGER_DUMMY });
    }

    void OnApply(AuraEffect const* aurEff, AuraEffectHandleModes mode) const
    {
        Unit* target = GetTarget();

        if (mode & AURA_EFFECT_HANDLE_REAL)
            target->CastSpell(target, SPELL_DH_PAINBRINGER_DUMMY, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
                .TriggeringAura = aurEff
            });

        target->m_Events.AddEventAtOffset([self = GetAura()->GetWeakPtr()]
        {
            if (Trinity::unique_strong_ref_ptr<Aura> aura = self.lock())
                aura->ModStackAmount(-1, AURA_REMOVE_BY_EXPIRE, false);
        }, Milliseconds(GetMaxDuration()));
    }

    void OnRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/) const
    {
        GetTarget()->RemoveAurasDueToSpell(SPELL_DH_PAINBRINGER_DUMMY);
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_dh_painbringer_reduce_damage::OnApply, EFFECT_1, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL_OR_REAPPLY_MASK);
        AfterEffectRemove += AuraEffectRemoveFn(spell_dh_painbringer_reduce_damage::OnRemove, EFFECT_1, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 1226019 - Reap
class spell_dh_reap : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DH_REAP_DAMAGE });
    }

    void HandleDamage(SpellEffIndex /*effIndex*/) const
    {
        int32 const souls = spell_dh_devourer_reap_gather::Gather(GetCaster(), GetSpell());
        GetCaster()->CastSpell(GetHitUnit(), SPELL_DH_REAP_DAMAGE, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell(),
            .CustomArg = souls
        });
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_dh_reap::HandleDamage, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 1239519 - Hungering Slash (attached to 1259431 - Predator's Wake and 1245483 - Pierce the Veil)
class spell_dh_reapers_toll_enabler : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ SPELL_DH_HUNGERING_SLASH_TALENT, SPELL_DH_REAPERS_TOLL_ENABLER })
            && ValidateSpellEffect({ { spellInfo->Id, EFFECT_0 } })
            && spellInfo->GetEffect(EFFECT_0).TargetA.GetTarget() == TARGET_UNIT_TARGET_ENEMY;
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_DH_HUNGERING_SLASH_TALENT);
    }

    void HandleEnabler(SpellEffIndex /*effIndex*/) const
    {
        Unit* caster = GetCaster();
        caster->CastSpell(caster, SPELL_DH_REAPERS_TOLL_ENABLER, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell()
        });
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_dh_reapers_toll_enabler::HandleEnabler, EFFECT_0, SPELL_EFFECT_ANY);
    }
};

// 339895 - Repeat Decree (attached to 307046 - Elysian Decree and 389860 - Sigil of Spite)
class spell_dh_repeat_decree_conduit : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DH_REPEAT_DECREE_CONDUIT });
    }

    bool Load() override
    {
        return !GetCaster()->HasAura(SPELL_DH_REPEAT_DECREE_CONDUIT);
    }

    void Register() override
    {
        OnEffectLaunch += SpellEffectFn(spell_dh_repeat_decree_conduit::PreventHitDefaultEffect, EFFECT_1, SPELL_EFFECT_TRIGGER_SPELL);
    }
};

// Called by 162264 - Metamorphosis
class spell_dh_restless_hunter : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DH_RESTLESS_HUNTER_TALENT, SPELL_DH_RESTLESS_HUNTER_BUFF, SPELL_DH_FEL_RUSH })
            && sSpellCategoryStore.HasRecord(sSpellMgr->AssertSpellInfo(SPELL_DH_FEL_RUSH, DIFFICULTY_NONE)->ChargeCategoryId);
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_DH_RESTLESS_HUNTER_TALENT);
    }

    void OnRemove(AuraEffect const* aurEff, AuraEffectHandleModes /*mode*/) const
    {
        Unit* target = GetTarget();

        target->CastSpell(target, SPELL_DH_RESTLESS_HUNTER_BUFF, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringAura = aurEff
        });

        target->GetSpellHistory()->RestoreCharge(sSpellMgr->AssertSpellInfo(SPELL_DH_FEL_RUSH, GetCastDifficulty())->ChargeCategoryId);
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_dh_restless_hunter::OnRemove, EFFECT_0, SPELL_AURA_TRANSFORM, AURA_EFFECT_HANDLE_REAL_OR_REAPPLY_MASK);
    }
};

// 389729 - Retaliation (attached to 203819 - Demon Spikes)
class spell_dh_retaliation : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DH_RETALIATION_TALENT, SPELL_DH_RETALIATION_PROC });
    }

    bool Load() override
    {
        return GetUnitOwner()->HasAura(SPELL_DH_RETALIATION_TALENT);
    }

    void HandleAfterApply(AuraEffect const* aurEff, AuraEffectHandleModes /*mode*/) const
    {
        Unit* target = GetTarget();
        target->CastSpell(target, SPELL_DH_RETALIATION_PROC, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringAura = aurEff
        });
    }

    void HandleAfterRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/) const
    {
        GetTarget()->RemoveAurasDueToSpell(SPELL_DH_RETALIATION_PROC);
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_dh_retaliation::HandleAfterApply, EFFECT_0, SPELL_AURA_MOD_PARRY_PERCENT, AURA_EFFECT_HANDLE_REAL_OR_REAPPLY_MASK);
        AfterEffectRemove += AuraEffectRemoveFn(spell_dh_retaliation::HandleAfterRemove, EFFECT_0, SPELL_AURA_MOD_PARRY_PERCENT, AURA_EFFECT_HANDLE_REAL_OR_REAPPLY_MASK);
    }
};

// 1246558 - Scythe's Embrace (attached to 1226019 - Reap, 1225826 - Eradicate, 1245453 - Cull)
class spell_dh_scythes_embrace : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DH_SCYTHES_EMBRACE, SPELL_DH_REAP_ENERGIZE });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_DH_SCYTHES_EMBRACE);
    }

    void HandleEnergize() const
    {
        GetCaster()->CastSpell(GetCaster(), SPELL_DH_REAP_ENERGIZE, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell()
        });
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_dh_scythes_embrace::HandleEnergize);
    }
};

// 388116 - Shattered Destiny
class spell_dh_shattered_destiny : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ SPELL_DH_METAMORPHOSIS_TRANSFORM })
            && ValidateSpellEffect({ { spellInfo->Id, EFFECT_1 } })
            && spellInfo->GetEffect(EFFECT_0).IsAura()
            && spellInfo->GetEffect(EFFECT_1).IsAura();
    }

    bool CheckFurySpent(ProcEventInfo const& eventInfo)
    {
        Spell const* procSpell = eventInfo.GetProcSpell();
        if (!procSpell)
            return false;

        if (!eventInfo.GetActor()->HasAura(SPELL_DH_METAMORPHOSIS_TRANSFORM))
            return false;

        _furySpent += procSpell->GetPowerTypeCostAmount(POWER_FURY).value_or(0);
        return _furySpent >= GetEffect(EFFECT_1)->GetAmountAsInt();
    }

    void HandleProc(ProcEventInfo const& /*eventInfo*/)
    {
        Aura* metamorphosis = GetTarget()->GetAura(SPELL_DH_METAMORPHOSIS_TRANSFORM);
        if (!metamorphosis)
            return;

        int32 requiredFuryAmount = GetEffect(EFFECT_1)->GetAmountAsInt();
        metamorphosis->SetDuration(metamorphosis->GetDuration() + _furySpent / requiredFuryAmount * GetEffect(EFFECT_0)->GetAmountAsInt());
        _furySpent %= requiredFuryAmount;
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_dh_shattered_destiny::CheckFurySpent);
        OnProc += AuraProcFn(spell_dh_shattered_destiny::HandleProc);
    }

private:
    int32 _furySpent = 0;
};

// 389824 - Shattered Restoration (attached to 202644, 228532, 178963, 210042, 203794 - Consume Soul)
class spell_dh_shattered_restoration : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_DH_SHATTERED_RESTORATION, EFFECT_0 } });
    }

    void CalculateHealingBonus(SpellEffectInfo const& /*spellEffectInfo*/, Unit const* /*victim*/, int32 const& /*healing*/, int32 const& /*flatMod*/, float& pctMod) const
    {
        if (AuraEffect* const shatteredRestoration = GetCaster()->GetAuraEffect(SPELL_DH_SHATTERED_RESTORATION, EFFECT_0))
            AddPct(pctMod, shatteredRestoration->GetAmount());
    }

    void Register() override
    {
        CalcHealing += SpellCalcHealingFn(spell_dh_shattered_restoration::CalculateHealingBonus);
    }
};

// 178940 - Shattered Souls
// 204254 - Shattered Souls
class spell_dh_shattered_souls : public AuraScript
{
public:
    spell_dh_shattered_souls(uint32 triggeredSpellId) : _triggeredSpellId(triggeredSpellId) { }

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ _triggeredSpellId });
    }

    void HandleProc(AuraEffect const* /*aurEff*/, ProcEventInfo const& eventInfo) const
    {
        Unit* caster = eventInfo.GetActor();
        Unit* target = eventInfo.GetActionTarget();

        if (!caster || !target)
            return;

        target->CastSpell(caster, _triggeredSpellId, TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR);
        spell_dh_shattered_souls_base_lesser::SplitSoul(target, caster);
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_dh_shattered_souls::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }

private:
    uint32 _triggeredSpellId;
};

// 1227619 - Shattered Souls
// Effect 0: a damaging hit shatters a soul at the effect's percent chance, one point above the spell data (SimulationCraft's
// measured rate), Void Ray's ticks at Waste Not's effect 0 percent more, split over the ticks' targets. Effect 2: Consume
// and Devour shatter souls. Reap, Cull and Eradicate gather the souls in their own scripts (spell_dh_devourer_reap_gather).
class spell_dh_shattered_souls_devourer : public AuraScript
{
    static constexpr uint32 WasteNot = 1223918;
    static constexpr uint32 VoidRayTick = 1213649;
    static constexpr uint32 VoidRayTickMetamorphosis = 1214595;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return spell_dh_shattered_souls_base_lesser::Validate()
            && ValidateSpellInfo({ SPELL_DH_SOUL_FRAGMENT_DEVOURER });
    }

    static bool CheckProc(AuraScript const&, AuraEffect const* aurEff, ProcEventInfo const& eventInfo)
    {
        DamageInfo const* damage = eventInfo.GetDamageInfo();
        SpellInfo const* spell = eventInfo.GetSpellInfo();
        if (!damage || !damage->GetDamage() || !spell)
            return false;

        float chance = aurEff->GetAmount() + 1.0f;
        if (spell->Id == VoidRayTick || spell->Id == VoidRayTickMetamorphosis)
        {
            if (AuraEffect const* wasteNot = eventInfo.GetActor()->GetAuraEffect(WasteNot, EFFECT_0))
                AddPct(chance, wasteNot->GetAmount());
            if (Spell const* tick = eventInfo.GetProcSpell())
                chance /= float(std::max<int64>(1, tick->GetUnitTargetCountForEffect(EFFECT_0)));
        }
        return roll_chance(chance);
    }

    static bool CheckConsumeProc(AuraScript const&, AuraEffect const* /*aurEff*/, ProcEventInfo const& eventInfo)
    {
        Spell const* spell = eventInfo.GetProcSpell();
        return spell && !spell->IsTriggered()
            && eventInfo.GetSpellInfo()->IsAffected(SPELLFAMILY_DEMON_HUNTER, { 0x0, 0x0, 0x0, 0x2 });
    }

    static void HandleProc(AuraScript const&, AuraEffect const* /*aurEff*/, ProcEventInfo const& eventInfo)
    {
        spell_dh_shattered_souls_base_lesser::CreateFragments(eventInfo.GetActionTarget(), eventInfo.GetActor(), 1,
            Trinity::StringFormat("a hit of {}", eventInfo.GetSpellInfo() ? eventInfo.GetSpellInfo()->Id : 0));
    }

    static void HandleConsumeProc(AuraScript const&, AuraEffect const* aurEff, ProcEventInfo const& eventInfo)
    {
        spell_dh_shattered_souls_base_lesser::CreateFragments(eventInfo.GetActionTarget(), eventInfo.GetActor(), aurEff->GetAmountAsInt(),
            "Consume");
    }

    void Register() override
    {
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_dh_shattered_souls_devourer::CheckProc, EFFECT_0, SPELL_AURA_DUMMY);
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_dh_shattered_souls_devourer::CheckConsumeProc, EFFECT_2, SPELL_AURA_DUMMY);
        OnEffectProc += AuraEffectProcFn(spell_dh_shattered_souls_devourer::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
        OnEffectProc += AuraEffectProcFn(spell_dh_shattered_souls_devourer::HandleConsumeProc, EFFECT_2, SPELL_AURA_DUMMY);
    }
};

// 1223450 - Shattered Souls
class spell_dh_shattered_souls_devourer_dummy : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DH_SOUL_FRAGMENT_DEVOURER });
    }

    void HandleSoulFragment(SpellEffIndex /*effIndex*/) const
    {
        GetCaster()->CastSpell(GetHitDest()->GetPosition(), SPELL_DH_SOUL_FRAGMENT_DEVOURER, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell()
        });
    }

    void Register() override
    {
        OnEffectHit += SpellEffectFn(spell_dh_shattered_souls_devourer_dummy::HandleSoulFragment, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 209651 - Shattered Souls
// 210038 - Shatter Soul
// 1223445 - Shattered Souls
// 1223448 - Shattered Souls
class spell_dh_shattered_souls_trigger : public SpellScript
{
public:
    spell_dh_shattered_souls_trigger(uint32 triggeredSpellId, uint32 triggeredSpellIdDemon)
        : _triggeredSpellId(triggeredSpellId), _triggeredSpellIdDemon(triggeredSpellIdDemon) { }

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ _triggeredSpellId })
            && (!_triggeredSpellIdDemon || ValidateSpellInfo({ _triggeredSpellIdDemon }));
    }

    void HandleSoulFragment(SpellEffIndex /*effIndex*/) const
    {
        if (Unit* target = GetExplTargetUnit())
            target->CastSpell(GetHitDest()->GetPosition(), _triggeredSpellIdDemon && GetCaster()->GetCreatureType() == CREATURE_TYPE_DEMON ? _triggeredSpellIdDemon : _triggeredSpellId, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
                .TriggeringSpell = GetSpell()
            });
    }

    void Register() override
    {
        OnEffectLaunch += SpellEffectFn(spell_dh_shattered_souls_trigger::HandleSoulFragment, EFFECT_1, SPELL_EFFECT_DUMMY);
    }

private:
    uint32 _triggeredSpellId;
    uint32 _triggeredSpellIdDemon;
};

// 209693 - Shattered Souls, 209788 - Shattered Souls and 1223412 - Soul Fragment
// Id - 3680, 6659 and 36671
template<uint32 SpellId>
struct at_dh_shattered_souls : public AreaTriggerAI
{
    using AreaTriggerAI::AreaTriggerAI;

    void OnUnitEnter(Unit* unit) override
    {
        // Only the demon hunter who shattered the soul consumes it: an enemy that walks over the fragment would cast
        // Consume Soul itself and take its heal (1223423 effect 2 -> 1266301, 1% of its health).
        if (unit->GetGUID() != at->GetCasterGuid())
            return;
        unit->CastSpell(at->GetPosition(), SpellId, TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR);
        at->Remove();
    }

    void OnInitialize() override
    {
        if (Unit* caster = at->GetCaster())
        {
            if (caster->HasAura(SPELL_DH_SHATTERED_SOULS_VENGEANCE))
                caster->CastSpell(caster, SPELL_DH_SOUL_FRAGMENT_COUNTER, TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR);
            else if (caster->HasAura(SPELL_DH_SHATTERED_SOULS_DEVOURER))
                caster->CastSpell(caster, SPELL_DH_SOUL_FRAGMENTS_DEVOURER_COUNTER, TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR);
        }
    }

    void OnRemove() override
    {
        if (Unit* caster = at->GetCaster())
        {
            caster->RemoveAuraFromStack(SPELL_DH_SOUL_FRAGMENT_COUNTER);
            caster->RemoveAuraFromStack(SPELL_DH_SOUL_FRAGMENTS_DEVOURER_COUNTER);
        }
    }
};

using at_dh_shattered_souls_devourer = at_dh_shattered_souls<SPELL_DH_CONSUME_SOUL_DEVOURER>;
using at_dh_shattered_souls_havoc_demon = at_dh_shattered_souls<SPELL_DH_CONSUME_SOUL_HAVOC_DEMON>;
using at_dh_shattered_souls_havoc_lesser = at_dh_shattered_souls<SPELL_DH_CONSUME_SOUL_HAVOC_LESSER>;
using at_dh_shattered_souls_havoc_shattered = at_dh_shattered_souls<SPELL_DH_CONSUME_SOUL_HAVOC_SHATTERED>;
using at_dh_shattered_souls_vengeance_demon = at_dh_shattered_souls<SPELL_DH_CONSUME_SOUL_VENGEANCE_DEMON>;
using at_dh_shattered_souls_vengeance_lesser = at_dh_shattered_souls<SPELL_DH_CONSUME_SOUL_VENGEANCE_LESSER>;
using at_dh_shattered_souls_vengeance_shattered = at_dh_shattered_souls<SPELL_DH_CONSUME_SOUL_VENGEANCE_SHATTERED>;

// 1234796 - Shift
class spell_dh_shift : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DH_SHIFT_VISUAL_DEST, SPELL_DH_SHIFT_CHARGE });
    }

    void HandleEffectDummy(SpellEffIndex /*effIndex*/) const
    {
        Unit* caster = GetCaster();
        WorldLocation const& target = *GetHitDest();

        CastSpellExtraArgs args;
        args.TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR;
        args.TriggeringSpell = GetSpell();

        caster->CastSpell(target, SPELL_DH_SHIFT_VISUAL_DEST, args);
        caster->CastSpell(target, SPELL_DH_SHIFT_CHARGE, args);
    }

    void Register() override
    {
        OnEffectHit += SpellEffectFn(spell_dh_shift::HandleEffectDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 389711 - Soulmonger
class spell_dh_soulmonger : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_DH_SOULMONGER_ABSORB, EFFECT_0 } });
    }

    static bool CheckProc(AuraScript const&, ProcEventInfo const& eventInfo)
    {
        return eventInfo.GetActionTarget()->HealthAbovePctHealed(100, eventInfo.GetHealInfo()->GetHeal());
    }

    static void HandleEffectProc(AuraScript const&, AuraEffect const* aurEff, ProcEventInfo const& eventInfo)
    {
        Unit* target = eventInfo.GetActionTarget();
        SpellEffectValue amount = eventInfo.GetHealInfo()->GetHeal();
        if (AuraEffect const* existingAbsorb = target->GetAuraEffect(SPELL_DH_SOULMONGER_ABSORB, EFFECT_0))
            amount += existingAbsorb->GetAmount();

        amount = std::min(amount, SpellEffectValue(target->CountPctFromMaxHealth(aurEff->GetAmount())));

        target->CastSpell(target, SPELL_DH_SOULMONGER_ABSORB, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringAura = aurEff,
            .SpellValueOverrides = { { SPELLVALUE_BASE_POINT0, amount } }
        });
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_dh_soulmonger::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_dh_soulmonger::HandleEffectProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 207407 - Soul Carver
class spell_dh_soul_carver : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_2 } })
            && spell_dh_shattered_souls_base_lesser::Validate();
    }

    void HandleSoulFragments(SpellEffIndex /*effIndex*/) const
    {
        spell_dh_shattered_souls_base_lesser::CreateFragments(GetHitUnit(), GetCaster(), GetEffectInfo(EFFECT_2).CalcValueAsInt(GetCaster()));
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_dh_soul_carver::HandleSoulFragments, EFFECT_1, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

class spell_dh_soul_carver_aura : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return spell_dh_shattered_souls_base_lesser::Validate();
    }

    void HandleEffectPeriodic(AuraEffect const* /*aurEff*/) const
    {
        if (Unit* caster = GetCaster())
            spell_dh_shattered_souls_base_lesser::CreateFragments(GetTarget(), caster, GetEffectInfo(EFFECT_3).CalcValueAsInt(caster));
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_dh_soul_carver_aura::HandleEffectPeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DAMAGE);
    }
};

// 1266496 - Soul Cleanse (attached to 258920 - Immolation Aura and 1241937 - Soul Immolation)
class spell_dh_soul_cleanse : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DH_SOUL_CLEANSE_TALENT, SPELL_DH_SOUL_CLEANSE_DISPEL });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_DH_SOUL_CLEANSE_TALENT);
    }

    void HandleSoulCleanse() const
    {
        GetCaster()->CastSpell(GetCaster(), SPELL_DH_SOUL_CLEANSE_DISPEL, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell()
        });
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_dh_soul_cleanse::HandleSoulCleanse);
    }
};

// 210788 - Soul Fragments
class spell_dh_soul_fragments_damage_taken_tracker : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_DH_SHEAR_PASSIVE, EFFECT_3 } });
    }

    bool Load() override
    {
        AuraEffect const* seconds = GetUnitOwner()->GetAuraEffect(SPELL_DH_SHEAR_PASSIVE, EFFECT_3);
        if (!seconds)
            return false;

        _damagePerSecond.resize(seconds->GetAmountAsInt());
        return !_damagePerSecond.empty();
    }

    static bool CheckProc(AuraScript const&, ProcEventInfo const& eventInfo)
    {
        return eventInfo.GetDamageInfo() != nullptr;
    }

    void Update(AuraEffect* /*aurEff*/)
    {
        // Move backwards all datas by one from [23][0][0][0][0] -> [0][23][0][0][0]
        std::move_backward(_damagePerSecond.begin(), std::next(_damagePerSecond.begin(), std::ssize(_damagePerSecond) - 1), _damagePerSecond.end());
        _damagePerSecond[0] = 0;
    }

    void HandleCalcAmount(AuraEffect const* /*aurEff*/, SpellEffectValue& amount, bool& canBeRecalculated)
    {
        canBeRecalculated = true;
        amount = std::reduce(_damagePerSecond.begin(), _damagePerSecond.end(), 0u);
    }

    void HandleProc(AuraEffect const* /*aurEff*/, ProcEventInfo const& eventInfo)
    {
        _damagePerSecond[0] += eventInfo.GetDamageInfo()->GetDamage();
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_dh_soul_fragments_damage_taken_tracker::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_dh_soul_fragments_damage_taken_tracker::HandleProc, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_dh_soul_fragments_damage_taken_tracker::HandleCalcAmount, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
        OnEffectUpdatePeriodic += AuraEffectUpdatePeriodicFn(spell_dh_soul_fragments_damage_taken_tracker::Update, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }

private:
    std::vector<uint32> _damagePerSecond;
};

// 391166 - Soul Furnace
class spell_dh_soul_furnace : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DH_SOUL_FURNACE_DAMAGE_BUFF });
    }

    void CalculateSpellMod(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (GetStackAmount() == GetAura()->CalcMaxStackAmount())
        {
            GetTarget()->CastSpell(GetTarget(), SPELL_DH_SOUL_FURNACE_DAMAGE_BUFF, true);
            Remove();
        }
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_dh_soul_furnace::CalculateSpellMod, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL_OR_REAPPLY_MASK);
    }
};

// 339424 - Soul Furnace
class spell_dh_soul_furnace_conduit : public AuraScript
{
    void CalculateSpellMod(AuraEffect const* aurEff, SpellModifier*& spellMod)
    {
        if (aurEff->GetAmountAsInt() == 10)
        {
            if (!spellMod)
            {
                spellMod = new SpellPctModifierByClassMask(SpellModOp::HealingAndDamage, GetId(), GetAura(), flag128(0x80000000));
                static_cast<SpellPctModifierByClassMask*>(spellMod)->value = GetEffect(EFFECT_1)->GetAmount() + 1;
            }
        }
    }

    void Register() override
    {
        DoEffectCalcSpellMod += AuraEffectCalcSpellModFn(spell_dh_soul_furnace_conduit::CalculateSpellMod, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 1241937 - Soul Immolation
class spell_dh_soul_immolation : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return spell_dh_shattered_souls_base_lesser::Validate()
            && ValidateSpellInfo({ SPELL_DH_SOUL_IMMOLATION_ENERGIZE });
    }

    void HandlePeriodic(AuraEffect const* aurEff) const
    {
        Unit* target = GetTarget();
        target->CastSpell(target, SPELL_DH_SOUL_IMMOLATION_ENERGIZE, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringAura = aurEff
        });

        if (aurEff->GetTickNumber() % 2 == 1)
            spell_dh_shattered_souls_base_lesser::CreateFragments(target, target, 1);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_dh_soul_immolation::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 395446 - Soul Sigils
class spell_dh_soul_sigils : public AuraScript
{
    void HandleOnProc(AuraEffect const* aurEff, ProcEventInfo const& eventInfo) const
    {
        spell_dh_shattered_souls_base_lesser::CreateFragments(eventInfo.GetActionTarget(), eventInfo.GetActor(), aurEff->GetAmountAsInt());
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_dh_soul_sigils::HandleOnProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 1246556 - Spontaneous Immolation
class spell_dh_spontaneous_immolation : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DH_SOUL_IMMOLATION });
    }

    void HandleProc(ProcEventInfo const& eventInfo) const
    {
        eventInfo.GetActor()->GetSpellHistory()->RestoreCharge(sSpellMgr->AssertSpellInfo(SPELL_DH_SOUL_IMMOLATION, DIFFICULTY_NONE)->ChargeCategoryId);
    }

    void Register() override
    {
        OnProc += AuraProcFn(spell_dh_spontaneous_immolation::HandleProc);
    }
};

// 320313 - Swallowed Anger (attached to 278326 - Consume Magic)
class spell_dh_swallowed_anger : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DH_CONSUME_MAGIC, SPELL_DH_SWALLOWED_ANGER });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_DH_SWALLOWED_ANGER);
    }

    void OnSuccessfulDispel(SpellEffIndex /*effIndex*/) const
    {
        GetCaster()->CastSpell(GetCaster(), SPELL_DH_CONSUME_MAGIC, TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR);
    }

    void Register() override
    {
        OnEffectSuccessfulDispel += SpellEffectFn(spell_dh_swallowed_anger::OnSuccessfulDispel, EFFECT_ALL, SPELL_EFFECT_DISPEL);
    }
};

// 202138 - Sigil of Chains
// 204596 - Sigil of Flame
// 207684 - Sigil of Misery
// 202137 - Sigil of Silence
// 390163 - Sigil of Spite
template<uint32 TriggerSpellId, uint32 TriggerSpellId2 = 0>
struct areatrigger_dh_generic_sigil : AreaTriggerAI
{
    using AreaTriggerAI::AreaTriggerAI;

    void OnRemove() override
    {
        if (Unit* caster = at->GetCaster())
        {
            caster->CastSpell(at->GetPosition(), TriggerSpellId, TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR);
            if constexpr (TriggerSpellId2 != 0)
                caster->CastSpell(at->GetPosition(), TriggerSpellId2, TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR);
        }
    }
};

using at_dh_elysian_decree = areatrigger_dh_generic_sigil<SPELL_DH_ELYSIAN_DECREE_AOE>;
using areatrigger_dh_sigil_of_chains = areatrigger_dh_generic_sigil<SPELL_DH_SIGIL_OF_CHAINS_TARGET_SELECT, SPELL_DH_SIGIL_OF_CHAINS_VISUAL>;
using areatrigger_dh_sigil_of_flame = areatrigger_dh_generic_sigil<SPELL_DH_SIGIL_OF_FLAME_AOE, SPELL_DH_SIGIL_OF_FLAME_VISUAL>;
using areatrigger_dh_sigil_of_silence = areatrigger_dh_generic_sigil<SPELL_DH_SIGIL_OF_SILENCE_AOE>;
using areatrigger_dh_sigil_of_misery = areatrigger_dh_generic_sigil<SPELL_DH_SIGIL_OF_MISERY_AOE>;
using areatrigger_dh_sigil_of_spite = areatrigger_dh_generic_sigil<SPELL_DH_SIGIL_OF_SPITE_AOE>;

// 208673 - Sigil of Chains
class spell_dh_sigil_of_chains : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DH_SIGIL_OF_CHAINS_SLOW, SPELL_DH_SIGIL_OF_CHAINS_GRIP });
    }

    void HandleEffectHitTarget(SpellEffIndex /*effIndex*/)
    {
        if (WorldLocation const* loc = GetExplTargetDest())
        {
            GetCaster()->CastSpell(GetHitUnit(), SPELL_DH_SIGIL_OF_CHAINS_SLOW, true);
            GetHitUnit()->CastSpell(loc->GetPosition(), SPELL_DH_SIGIL_OF_CHAINS_GRIP, true);
        }
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_dh_sigil_of_chains::HandleEffectHitTarget, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 204596 - Sigil of Flame
class spell_dh_sigil_of_flame : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DH_SIGIL_OF_FLAME_ENERGIZE });
    }

    void HandleEnergize(SpellEffIndex /*effIndex*/) const
    {
        Unit* caster = GetCaster();
        caster->CastSpell(caster, SPELL_DH_SIGIL_OF_FLAME_ENERGIZE, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell()
        });
    }

    void Register() override
    {
        OnEffectHit += SpellEffectFn(spell_dh_sigil_of_flame::HandleEnergize, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// Called by 204598 - Sigil of Flame
class spell_dh_student_of_suffering : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DH_STUDENT_OF_SUFFERING_TALENT, SPELL_DH_STUDENT_OF_SUFFERING_AURA });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_DH_STUDENT_OF_SUFFERING_TALENT);
    }

    void HandleStudentOfSuffering() const
    {
        GetCaster()->CastSpell(GetCaster(), SPELL_DH_STUDENT_OF_SUFFERING_AURA, TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR);
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_dh_student_of_suffering::HandleStudentOfSuffering);
    }
};

// Called by 198793 - Vengeful Retreat
class spell_dh_tactical_retreat : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DH_TACTICAL_RETREAT_TALENT, SPELL_DH_TACTICAL_RETREAT_ENERGIZE });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_DH_TACTICAL_RETREAT_TALENT);
    }

    void Energize() const
    {
        GetCaster()->CastSpell(GetCaster(), SPELL_DH_TACTICAL_RETREAT_ENERGIZE, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell()
        });
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_dh_tactical_retreat::Energize);
    }
};

// 370967 - The Hunt
struct at_dh_the_hunt : public AreaTriggerAI
{
    using AreaTriggerAI::AreaTriggerAI;

    void OnInitialize() override
    {
        if (Player* player = Object::ToPlayer(at->GetCaster()))
            if (player->GetPrimarySpecialization() == ChrSpecialization::DemonHunterDevourer)
                _damageSpellId = SPELL_DH_THE_HUNT_DAMAGE_DEVOURER;
    }

    void OnUnitEnter(Unit* unit) override
    {
        if (_unitsEntered == 5)
            return;

        if (Unit* caster = at->GetCaster())
        {
            if (caster->IsValidAttackTarget(unit))
            {
                caster->CastSpell(unit, _damageSpellId, true);
                ++_unitsEntered;
            }
        }
    }

private:
    uint32 _damageSpellId = SPELL_DH_THE_HUNT_DAMAGE_HAVOC;
    uint32 _unitsEntered = 0;
};

// 444931 - Unhindered Assault
class spell_dh_unhindered_assault : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DH_FELBLADE });
    }

    void HandleOnProc(AuraEffect const* /*aurEff*/, ProcEventInfo const& /*eventInfo*/) const
    {
        GetTarget()->GetSpellHistory()->ResetCooldown(SPELL_DH_FELBLADE, true);
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_dh_unhindered_assault::HandleOnProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 198793 - Vengeful Retreat
// Voidstep (1223157, from Hungering Slash) gives Vengeful Retreat a charge while it lasts (its auras 411 and 500 on charge
// category 1601: SpellHistory::ConsumeCharge spends no charge under aura 500): the next Vengeful Retreat ends Voidstep and
// releases the Voidstep explosion (1239526) where the caster leaps from.
class spell_dh_voidstep_vengeful_retreat : public SpellScript
{
    static constexpr uint32 Voidstep          = 1223157;
    static constexpr uint32 VoidstepExplosion = 1239526;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ Voidstep, VoidstepExplosion });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(Voidstep);
    }

    void HandleBeforeCast() const
    {
        GetCaster()->CastSpell(GetCaster(), VoidstepExplosion, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringSpell = GetSpell()
        });
    }

    void HandleAfterCast() const
    {
        GetCaster()->RemoveAurasDueToSpell(Voidstep);
    }

    void Register() override
    {
        BeforeCast += SpellCastFn(spell_dh_voidstep_vengeful_retreat::HandleBeforeCast);
        AfterCast += SpellCastFn(spell_dh_voidstep_vengeful_retreat::HandleAfterCast);
    }
};

// 198813 - Vengeful Retreat
class spell_dh_vengeful_retreat_damage : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DH_VENGEFUL_BONDS });
    }

    void HandleVengefulBonds(std::list<WorldObject*>& targets)
    {
        if (!GetCaster()->HasAura(SPELL_DH_VENGEFUL_BONDS))
            targets.clear();
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_dh_vengeful_retreat_damage::HandleVengefulBonds, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
    }
};

// 452409 - Violent Transformation
class spell_dh_violent_transformation : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DH_SIGIL_OF_FLAME, SPELL_DH_VENGEANCE_DEMON_HUNTER, SPELL_DH_FEL_DEVASTATION, SPELL_DH_IMMOLATION_AURA,
            SPELL_DH_VOIDBLADE, SPELL_DH_SOUL_IMMOLATION });
    }

    void HandleOnProc(AuraEffect const* /*aurEff*/, ProcEventInfo const& /*eventInfo*/) const
    {
        Unit* target = GetTarget();
        // Devourer: entering Void Metamorphosis resets Voidblade (Pierce the Veil shares its charge) and Soul Immolation
        if (Player const* player = target->ToPlayer(); player && player->GetPrimarySpecialization() == ChrSpecialization::DemonHunterDevourer)
        {
            for (uint32 spellId : { uint32(SPELL_DH_VOIDBLADE), uint32(SPELL_DH_SOUL_IMMOLATION) })
                target->GetSpellHistory()->RestoreCharge(sSpellMgr->AssertSpellInfo(spellId, GetCastDifficulty())->ChargeCategoryId);
            TC_LOG_INFO("spells.cast", "Devourer: {} Violent Transformation resets Voidblade and Soul Immolation", target->GetName());
            return;
        }

        target->GetSpellHistory()->RestoreCharge(sSpellMgr->AssertSpellInfo(SPELL_DH_SIGIL_OF_FLAME, GetCastDifficulty())->ChargeCategoryId);

        if (target->HasAura(SPELL_DH_VENGEANCE_DEMON_HUNTER))
            target->GetSpellHistory()->ResetCooldown(SPELL_DH_FEL_DEVASTATION, true);
        else
            target->GetSpellHistory()->RestoreCharge(sSpellMgr->AssertSpellInfo(SPELL_DH_IMMOLATION_AURA, GetCastDifficulty())->ChargeCategoryId);
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_dh_violent_transformation::HandleOnProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 1245412 - Voidblade
// 1245483 - Pierce the Veil
class spell_dh_voidblade : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DH_VOIDBLADE_CHARGE, SPELL_DH_VOIDBLADE_DAMAGE });
    }

    void HandleCharge(SpellEffIndex /*effIndex*/) const
    {
        uint32 spellToCast = GetCaster()->IsWithinMeleeRange(GetHitUnit()) ? SPELL_DH_VOIDBLADE_DAMAGE : SPELL_DH_VOIDBLADE_CHARGE;
        GetCaster()->CastSpell(GetHitUnit(), spellToCast, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell()
        });
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_dh_voidblade::HandleCharge, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 1241285 - Voidblade Charge
class spell_dh_voidblade_charge : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DH_VOIDBLADE_DAMAGE });
    }

    void HandleDamage(SpellEffIndex /*effIndex*/) const
    {
        GetCaster()->CastSpell(GetHitUnit(), SPELL_DH_VOIDBLADE_DAMAGE, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell()
        });
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_dh_voidblade_charge::HandleDamage, EFFECT_0, SPELL_EFFECT_CHARGE);
    }
};

// 1240202 - Voidglare Boon (attached to 473728 - Void Ray)
class spell_dh_voidglare_boon : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DH_VOIDGLARE_BOON_TALENT, SPELL_DH_VOIDGLARE_BOON_ENERGIZE });
    }

    bool Load() override
    {
        return GetUnitOwner()->HasAura(SPELL_DH_VOIDGLARE_BOON_TALENT);
    }

    void HandleEffectRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/) const
    {
        if (GetTargetApplication()->GetRemoveMode() != AURA_REMOVE_BY_EXPIRE)
            return;

        Unit* target = GetTarget();
        target->CastSpell(target, SPELL_DH_VOIDGLARE_BOON_ENERGIZE, TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR);
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_dh_voidglare_boon::HandleEffectRemove, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL, AURA_EFFECT_HANDLE_REAL);
    }
};

// The extra Void Ray tick of Final Breath (1266500): the tick spell's damage is multiplied by Final Breath's effect 0 percent
struct DevourerFinalBreathTick
{
    float Pct = 0.0f;
};

// 473728 - Void Ray
// Final Breath (1266500): a channel that runs its full duration ends with one more tick at Final Breath's effect 0 percent of
// a tick's damage (SimulationCraft final_breath_trigger_t; the reference Devourer's last Void Ray hit is about three ticks).
class spell_dh_void_ray : public AuraScript
{
    static constexpr uint32 VoidRayDamageMetamorphosis = 1214595;
    static constexpr uint32 FinalBreath = 1266500;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DH_VOID_RAY_DAMAGE, VoidRayDamageMetamorphosis });
    }

    static void CastTick(Unit* caster, AuraEffect const* aurEff, std::any customArg)
    {
        // in Void Metamorphosis the beam ticks with its own damage spell and no longer consumes Fury
        bool const metamorphosis = caster->HasAura(SPELL_DH_VOID_METAMORPHOSIS_BUFF);
        bool const finalBreath = customArg.has_value();
        caster->CastSpell(nullptr, metamorphosis ? VoidRayDamageMetamorphosis : SPELL_DH_VOID_RAY_DAMAGE, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR
                | ((metamorphosis || finalBreath) ? TRIGGERED_IGNORE_POWER_COST : TRIGGERED_NONE),
            .TriggeringAura = aurEff,
            .CustomArg = std::move(customArg)
        });
    }

    void HandleEffectPeriodic(AuraEffect const* aurEff) const
    {
        if (Unit* caster = GetCaster())
            CastTick(caster, aurEff, {});
    }

    void HandleEffectRemove(AuraEffect const* aurEff, AuraEffectHandleModes /*mode*/) const
    {
        if (GetTargetApplication()->GetRemoveMode() != AURA_REMOVE_BY_EXPIRE)
            return;
        Unit* caster = GetCaster();
        if (!caster)
            return;
        AuraEffect const* finalBreath = caster->GetAuraEffect(FinalBreath, EFFECT_0);
        if (!finalBreath)
            return;
        CastTick(caster, aurEff, DevourerFinalBreathTick{ .Pct = float(finalBreath->GetAmount()) });
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_dh_void_ray::HandleEffectPeriodic, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL);
        AfterEffectRemove += AuraEffectRemoveFn(spell_dh_void_ray::HandleEffectRemove, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL, AURA_EFFECT_HANDLE_REAL);
    }
};

// 1213649 - Void Ray, 1214595 - Void Ray: the Final Breath tick deals its percent of a tick
class spell_dh_void_ray_final_breath : public SpellScript
{
    void HandleDamage(SpellEffectInfo const& /*effectInfo*/, Unit const* /*victim*/, int32 const& /*damage*/, int32 const& /*flatMod*/, float& pctMod) const
    {
        if (DevourerFinalBreathTick const* tick = std::any_cast<DevourerFinalBreathTick>(&GetSpell()->m_customArg))
            pctMod *= tick->Pct / 100.0f;
    }

    void Register() override
    {
        CalcDamage += SpellCalcDamageFn(spell_dh_void_ray_final_breath::HandleDamage);
    }
};

// 179057 - Chaos Nova
class spell_dh_wave_of_debilitation : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DH_WAVE_OF_DEBILITATION_TALENT, SPELL_DH_WAVE_OF_DEBILITATION_SLOW });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_DH_WAVE_OF_DEBILITATION_TALENT);
    }

    void OnRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (GetTargetApplication()->GetRemoveMode() == AURA_REMOVE_BY_DEATH)
            return;

        if (Unit* caster = GetCaster())
            caster->CastSpell(GetTarget(), SPELL_DH_WAVE_OF_DEBILITATION_SLOW, TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR);
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_dh_wave_of_debilitation::OnRemove, EFFECT_0, SPELL_AURA_MOD_STUN, AURA_EFFECT_HANDLE_REAL);
    }
};

// 179057 - Chaos Nova
// 1234195 - Void Nova
// Focused Ire 1266296: the primary target is stunned effect 0 milliseconds longer.
class spell_dh_focused_ire : public SpellScript
{
    static constexpr uint32 FocusedIre = 1266296;

    bool Load() override
    {
        return GetCaster()->HasAura(FocusedIre);
    }

    void HandleHit() const
    {
        Unit* caster = GetCaster();
        Unit const* primary = GetExplTargetUnit();
        if (!primary || primary == caster)
            primary = ObjectAccessor::GetUnit(*caster, caster->GetTarget());
        if (!primary || !caster->IsValidAttackTarget(primary))
            primary = caster->GetVictim();
        if (!primary || GetHitUnit() != primary)
            return;

        Aura* stun = GetHitAura();
        AuraEffect const* longer = caster->GetAuraEffect(FocusedIre, EFFECT_0);
        if (!stun || !longer)
            return;
        stun->SetMaxDuration(stun->GetMaxDuration() + longer->GetAmountAsInt());
        stun->SetDuration(stun->GetMaxDuration());
    }

    void Register() override
    {
        AfterHit += SpellHitFn(spell_dh_focused_ire::HandleHit);
    }
};

// 1266619 - First In, Last Out
// Absorbs effect 0 percent of the talent of maximum health; each tick of effect 1 takes a part of what is left. The spell
// data does not name that part.
class spell_dh_first_in_last_out_shield : public AuraScript
{
    static constexpr uint32 FirstInLastOut = 1266497;
    static constexpr float DecayPctPerTick = 2.0f;

    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ FirstInLastOut }) && ValidateSpellEffect({ { spellInfo->Id, EFFECT_1 } });
    }

    void CalculateAmount(AuraEffect const* /*aurEff*/, SpellEffectValue& amount, bool& canBeRecalculated)
    {
        canBeRecalculated = false;
        amount = 0;
        if (AuraEffect const* talent = GetUnitOwner()->GetAuraEffect(FirstInLastOut, EFFECT_0))
            amount = CalculatePct(SpellEffectValue(GetUnitOwner()->GetMaxHealth()), talent->GetAmount());
    }

    void HandleDecay(AuraEffect const* /*aurEff*/)
    {
        if (AuraEffect* shield = GetEffect(EFFECT_0))
            shield->ChangeAmount(shield->GetAmount() - CalculatePct(shield->GetAmount(), DecayPctPerTick));
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_dh_first_in_last_out_shield::CalculateAmount, EFFECT_0, SPELL_AURA_SCHOOL_ABSORB);
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_dh_first_in_last_out_shield::HandleDecay, EFFECT_1, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 442736 - Incorruptible Spirit
// Each consumed Soul Fragment shields for effect 0 percent of its heal, the part above full health included; the shield
// adds to what is left of the one before it.
class spell_dh_incorruptible_spirit : public AuraScript
{
    static constexpr uint32 Shield = 442788;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ Shield });
    }

    static bool CheckProc(AuraScript const&, ProcEventInfo const& eventInfo)
    {
        return eventInfo.GetHealInfo() && eventInfo.GetHealInfo()->GetHeal();
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo const& eventInfo) const
    {
        Unit* target = GetTarget();
        SpellEffectValue amount = CalculatePct(SpellEffectValue(eventInfo.GetHealInfo()->GetHeal()), aurEff->GetAmount());
        if (AuraEffect const* shield = target->GetAuraEffect(Shield, EFFECT_0, target->GetGUID()))
            amount += shield->GetAmount();
        target->CastSpell(target, Shield, HavocDemonHunter::Triggered(&amount));
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_dh_incorruptible_spirit::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_dh_incorruptible_spirit::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

namespace VengeanceTierSet
{
    static constexpr uint32 TwoPiece = 1296613;
    static constexpr uint32 FourPiece = 1296614;
}

// 228477 - Soul Cleave
// Vengeance 12.1 class set 2-piece (1296613): Soul Cleave extends the demon hunter's Sigil of Flame on its primary target
// by effect 1 milliseconds.
class spell_dh_soul_cleave_tier_set : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { VengeanceTierSet::TwoPiece, EFFECT_1 } });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(VengeanceTierSet::TwoPiece);
    }

    void HandleAfterCast() const
    {
        Unit* caster = GetCaster();
        Unit* target = GetExplTargetUnit();
        if (!target || target == caster)
            target = caster->GetVictim();
        AuraEffect const* twoPiece = caster->GetAuraEffect(VengeanceTierSet::TwoPiece, EFFECT_1);
        if (!target || !twoPiece)
            return;
        Aura* sigil = target->GetAura(SPELL_DH_SIGIL_OF_FLAME_AOE, caster->GetGUID());
        if (!sigil)
            return;

        int32 const before = sigil->GetDuration();
        sigil->SetDuration(before + twoPiece->GetAmountAsInt());
        if (sigil->GetDuration() > sigil->GetMaxDuration())
            sigil->SetMaxDuration(sigil->GetDuration());
        TC_LOG_INFO("spells.cast", "TierSet: Vengeance 2pc {} Soul Cleave: Sigil of Flame on '{}' {} ms -> {} ms", caster->GetName(), target->GetName(),
            before, sigil->GetDuration());
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_dh_soul_cleave_tier_set::HandleAfterCast);
    }
};

// 258922 - Immolation Aura (damage)
// 389860 - Sigil of Spite (damage)
// Vengeance 12.1 class set 4-piece (1296614): effect 0 percent more damage to targets carrying the demon hunter's Sigil of Flame.
class spell_dh_vengeance_tier_set_4pc : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { VengeanceTierSet::FourPiece, EFFECT_0 } });
    }

    void CalcBonus(SpellEffectInfo const& /*effectInfo*/, Unit* victim, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
    {
        Unit* caster = GetCaster();
        if (AuraEffect const* fourPiece = caster->GetAuraEffect(VengeanceTierSet::FourPiece, EFFECT_0))
            if (victim && victim->HasAura(SPELL_DH_SIGIL_OF_FLAME_AOE, caster->GetGUID()))
                AddPct(pctMod, fourPiece->GetAmountAsInt());
    }

    void Register() override
    {
        CalcDamage += SpellCalcDamageFn(spell_dh_vengeance_tier_set_4pc::CalcBonus);
    }
};

namespace DevourerVoidMetamorphosis
{
    static constexpr uint32 Passive              = 471306;  // effect 0 periodic tick, effect 3 the Fury drain divisor
    static constexpr uint32 Counter              = 1225789; // one stack per harvested soul out of the form, max stacks unlock the form
    static constexpr uint32 CanMetamorphosis     = 1213809; // the cast's caster aura requirement
    static constexpr uint32 CollapsingStarTalent = 1221167; // effect 0: souls harvested in the form per Collapsing Star
    static constexpr uint32 CollapsingStarCounter = 1227702;
    static constexpr uint32 CollapsingStarReady  = 1221171; // overrides Void Metamorphosis with Collapsing Star
    static constexpr uint32 CollapsingStar       = 1221150;
    static constexpr uint32 CollapsingStarDamage = 1221162;
    static constexpr uint32 MidnightTalent       = 1250094; // entering the form: effect 0 soul fragments and a Collapsing Star
    static constexpr uint32 Entropy              = 1261684; // effect 0 period: a soul fragment in combat; effect 1: the out-of-combat counter cap
    static constexpr uint32 VoidScarredTalent    = 452402;
    static constexpr uint32 VoidScarredHunt      = 452415;  // Collapsing Star resets Predator's Wake
    static constexpr uint32 Demonsurge           = 1245496; // overrides The Hunt and Voidblade in the form
    static constexpr uint32 TheHunt              = 1246167;
    static constexpr uint32 PredatorsWake        = 1259431; // The Hunt in the form
    static constexpr uint32 VoidRay              = 473728;
    static constexpr uint32 StarFragments        = 1240204; // effect 0: soul fragments per Collapsing Star
    static constexpr uint32 ImpendingApocalypseTalent = 1227707;
    static constexpr uint32 ImpendingApocalypse  = 1227338; // a stack per Collapsing Star in the form, for the next one
    static constexpr uint32 EmptinessTalent      = 1242492; // effect 0: the haste cap, a hundredth of it per soul
    static constexpr uint32 Emptiness            = 1242504; // one stack per soul harvested in the form
    static constexpr uint32 VoidrushTalent       = 1272422; // effect 0: milliseconds Collapsing Star takes off Voidblade's charge
    static constexpr uint32 Voidrush             = 1272778; // Voidblade and The Hunt in the form: the Fury drain is reduced while it lasts
    static constexpr uint32 Voidblade            = 1245412;
    static constexpr uint32 VolatileInstinctTalent = 1272453;
    static constexpr uint32 VolatileInstinct     = 1272462; // the next Voidsurge repeats

    static void GrantCollapsingStar(Unit* caster)
    {
        caster->CastSpell(caster, CollapsingStarReady, TRIGGERED_FULL_MASK);
    }

    // The counter banks souls up to its stack cap; each Collapsing Star takes the talent's souls from it.
    static void SpendCountedCollapsingStar(Unit* caster)
    {
        AuraEffect const* talent = caster->GetAuraEffect(CollapsingStarTalent, EFFECT_0);
        Aura* counter = caster->GetAura(CollapsingStarCounter, caster->GetGUID());
        if (!talent || !counter || caster->HasAura(CollapsingStarReady) || counter->GetStackAmount() < talent->GetAmountAsInt())
            return;
        if (counter->GetStackAmount() == talent->GetAmountAsInt())
            counter->Remove();
        else
            counter->ModStackAmount(-talent->GetAmountAsInt());
        GrantCollapsingStar(caster);
    }

    static void AddStack(Unit* caster, uint32 spellId)
    {
        if (Aura* aura = caster->GetAura(spellId, caster->GetGUID()))
            aura->ModStackAmount(1);
        else
            caster->CastSpell(caster, spellId, TRIGGERED_FULL_MASK);
    }

    // A harvested soul: builds the form out of it and Collapsing Star inside it.
    static void HarvestSoul(Unit* caster)
    {
        if (caster->HasAura(SPELL_DH_VOID_METAMORPHOSIS_BUFF))
        {
            if (caster->HasAura(EmptinessTalent))
                AddStack(caster, Emptiness);
            if (!caster->HasAura(CollapsingStarTalent))
                return;
            AddStack(caster, CollapsingStarCounter);
            Aura const* counter = caster->GetAura(CollapsingStarCounter, caster->GetGUID());
            TC_LOG_INFO("spells.cast", "Devourer: {} harvests a soul in the form (Collapsing Star counter {})", caster->GetName(),
                counter ? counter->GetStackAmount() : 0);
            SpendCountedCollapsingStar(caster);
            return;
        }

        if (caster->HasAura(CanMetamorphosis))
            return;
        AddStack(caster, Counter);
        Aura const* counter = caster->GetAura(Counter, caster->GetGUID());
        if (counter && counter->GetStackAmount() >= counter->GetSpellInfo()->StackAmount)
            caster->CastSpell(caster, CanMetamorphosis, TRIGGERED_FULL_MASK);
    }
}

// 1223423 - Consume Soul (Devourer): a harvested soul fragment
class spell_dh_consume_soul_devourer_harvest : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ DevourerVoidMetamorphosis::Counter, DevourerVoidMetamorphosis::CanMetamorphosis,
            DevourerVoidMetamorphosis::CollapsingStarCounter, DevourerVoidMetamorphosis::CollapsingStarReady });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(DevourerVoidMetamorphosis::Passive);
    }

    void HandleAfterCast() const
    {
        DevourerVoidMetamorphosis::HarvestSoul(GetCaster());
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_dh_consume_soul_devourer_harvest::HandleAfterCast);
    }
};

// 1217605 - Void Metamorphosis
class spell_dh_void_metamorphosis : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ DevourerVoidMetamorphosis::Counter, DevourerVoidMetamorphosis::CanMetamorphosis,
            DevourerVoidMetamorphosis::CollapsingStarReady, DevourerVoidMetamorphosis::Demonsurge });
    }

    void HandleAfterCast() const
    {
        Unit* caster = GetCaster();
        caster->RemoveAurasDueToSpell(DevourerVoidMetamorphosis::Counter);
        caster->RemoveAurasDueToSpell(DevourerVoidMetamorphosis::CanMetamorphosis);

        if (AuraEffect const* midnight = caster->GetAuraEffect(DevourerVoidMetamorphosis::MidnightTalent, EFFECT_0))
        {
            if (Unit* victim = caster->GetVictim())
                spell_dh_shattered_souls_base_lesser::CreateFragments(victim, caster, midnight->GetAmountAsInt(), "Midnight");
            DevourerVoidMetamorphosis::GrantCollapsingStar(caster);
        }

        if (caster->HasAura(DevourerVoidMetamorphosis::VoidScarredTalent))
            caster->CastSpell(caster, DevourerVoidMetamorphosis::Demonsurge, TRIGGERED_FULL_MASK);

        // Volatile Instinct: entering the form readies a repeat of the next Voidsurge
        if (caster->HasAura(DevourerVoidMetamorphosis::VolatileInstinctTalent))
            caster->CastSpell(caster, DevourerVoidMetamorphosis::VolatileInstinct, TRIGGERED_FULL_MASK);

        // the form starts with 200 Fury (SimulationCraft's metamorphosis start())
        caster->ModifyPower(POWER_FURY, 200);

        TC_LOG_INFO("spells.cast", "Devourer: {} enters Void Metamorphosis at {} Fury", caster->GetName(), caster->GetPower(POWER_FURY));
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_dh_void_metamorphosis::HandleAfterCast);
    }
};

namespace DevourerVoidsurge
{
    static constexpr uint32 Voidsurge = 1246160;

    // The caster's explosion of Void energy at nearby enemies, repeated once by Volatile Instinct (0.4 s later in the
    // reference kill's log).
    static void Surge(Unit* caster, uint32 fromSpellId)
    {
        caster->CastSpell(caster, Voidsurge, TRIGGERED_FULL_MASK);
        TC_LOG_INFO("spells.cast", "Devourer: {} Voidsurge from {}", caster->GetName(), fromSpellId);

        if (caster->HasAura(DevourerVoidMetamorphosis::VolatileInstinct))
        {
            caster->RemoveAurasDueToSpell(DevourerVoidMetamorphosis::VolatileInstinct);
            caster->m_Events.AddEventAtOffset([caster]()
            {
                if (!caster->IsAlive() || !caster->HasAura(SPELL_DH_VOID_METAMORPHOSIS_BUFF))
                    return;
                caster->CastSpell(caster, Voidsurge, TRIGGERED_FULL_MASK);
                TC_LOG_INFO("spells.cast", "Devourer: {} Voidsurge repeats (Volatile Instinct)", caster->GetName());
            }, 400ms);
        }
    }

    // A charge's Voidsurge waits for the charge to land: the explosion strikes around the caster, and Pierce the Veil and
    // Predator's Wake start up to 15 and 50 yards from their target. The landing is the strike the charge triggers
    // (Voidblade 1245414, The Hunt 1246169); a charge that never lands drops its surge after this long.
    static constexpr uint32 ArrivalWindowMs = 3000;
    static inline std::unordered_map<ObjectGuid, std::pair<uint32, uint32>> PendingArrival; // caster -> (deadline, charge spell)
    // Guards PendingArrival and spell_dh_voidsurge's per-caster record: spell scripts run on every map update thread.
    static inline std::mutex Lock;
}

// 1245470 - Reaper's Toll
// 1245483 - Pierce the Veil
// 1259431 - Predator's Wake
// Demonsurge (Void-Scarred): while the form's Demonsurge aura is up, the first cast of each empowered ability in the
// form induces a Voidsurge, the caster's explosion of Void energy at nearby enemies. Reaper's Toll surges where it is
// cast; the two charges surge where they land (spell_dh_voidsurge_arrival), unless the caster already stands in melee
// range of the target.
class spell_dh_voidsurge : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ DevourerVoidsurge::Voidsurge, DevourerVoidMetamorphosis::Demonsurge });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(DevourerVoidMetamorphosis::Demonsurge);
    }

    void HandleAfterCast() const
    {
        Unit* caster = GetCaster();
        Aura const* demonsurge = caster->GetAura(DevourerVoidMetamorphosis::Demonsurge, caster->GetGUID());
        if (!demonsurge)
            return;

        uint8 bit = 0;
        switch (GetSpellInfo()->Id)
        {
            case SPELL_DH_REAPERS_TOLL:                    bit = 1; break;
            case 1245483:                                  bit = 2; break;
            case DevourerVoidMetamorphosis::PredatorsWake: bit = 4; break;
            default: return;
        }

        std::unique_lock lock(DevourerVoidsurge::Lock);
        // one record per caster: the form's Demonsurge application and the abilities that surged in it
        auto& [formApplied, surged] = _surged[caster->GetGUID()];
        if (formApplied != demonsurge->GetApplyTime())
        {
            formApplied = demonsurge->GetApplyTime();
            surged = 0;
        }
        if (surged & bit)
            return;
        surged |= bit;
        uint8 const surgedMask = surged;

        Unit const* target = GetExplTargetUnit();
        if (bit != 1 && target && !caster->IsWithinMeleeRange(target))
        {
            DevourerVoidsurge::PendingArrival[caster->GetGUID()] = { GameTime::GetGameTimeMS() + DevourerVoidsurge::ArrivalWindowMs,
                GetSpellInfo()->Id };
            lock.unlock();
            TC_LOG_INFO("spells.cast", "Devourer: {} Voidsurge from {} waits for the charge to land ({:.1f} yd, surged mask {})",
                caster->GetName(), GetSpellInfo()->Id, caster->GetDistance(target), surgedMask);
            return;
        }
        lock.unlock();

        DevourerVoidsurge::Surge(caster, GetSpellInfo()->Id);
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_dh_voidsurge::HandleAfterCast);
    }

    static inline std::unordered_map<ObjectGuid, std::pair<time_t, uint8>> _surged;
};

// 1245414 - Voidblade (Pierce the Veil's strike when its charge lands)
// 1246169 - The Hunt (Predator's Wake's strike when its charge lands)
// Releases the Voidsurge a charge left waiting (spell_dh_voidsurge).
class spell_dh_voidsurge_arrival : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ DevourerVoidsurge::Voidsurge });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_DH_VOID_METAMORPHOSIS_BUFF);
    }

    void HandleAfterCast() const
    {
        Unit* caster = GetCaster();
        uint32 deadline = 0;
        uint32 chargeSpellId = 0;
        {
            std::scoped_lock lock(DevourerVoidsurge::Lock);
            auto pending = DevourerVoidsurge::PendingArrival.find(caster->GetGUID());
            if (pending == DevourerVoidsurge::PendingArrival.end())
                return;
            std::tie(deadline, chargeSpellId) = pending->second;
            DevourerVoidsurge::PendingArrival.erase(pending);
        }
        if (GameTime::GetGameTimeMS() > deadline)
            return;
        DevourerVoidsurge::Surge(caster, chargeSpellId);
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_dh_voidsurge_arrival::HandleAfterCast);
    }
};

// 1246160 - Voidsurge
// Focused Hatred (452405): Voidsurge deals effect 0 percent more damage when it strikes a single target; each additional
// target takes effect 1 percent off that bonus.
class spell_dh_voidsurge_focused_hatred : public SpellScript
{
    static constexpr uint32 FocusedHatred = 452405;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { FocusedHatred, EFFECT_1 } });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(FocusedHatred);
    }

    void CalcFocusedHatred(SpellEffectInfo const& /*effectInfo*/, Unit const* /*victim*/, int32 const& /*damage*/, int32 const& /*flatMod*/, float& pctMod) const
    {
        AuraEffect const* bonus = GetCaster()->GetAuraEffect(FocusedHatred, EFFECT_0);
        AuraEffect const* perTarget = GetCaster()->GetAuraEffect(FocusedHatred, EFFECT_1);
        if (!bonus || !perTarget)
            return;
        int64 const targets = std::max<int64>(1, GetUnitTargetCountForEffect(EFFECT_0));
        float const pct = bonus->GetAmount() - perTarget->GetAmount() * float(targets - 1);
        if (pct > 0.0f)
            AddPct(pctMod, pct);
    }

    void Register() override
    {
        CalcDamage += SpellCalcDamageFn(spell_dh_voidsurge_focused_hatred::CalcFocusedHatred);
    }
};

// 1245414 - Voidblade
// 1239127 - Hungering Slash
// Burning Blades (Void-Scarred): the hit deals the talent's effect 1 percent of its damage again as Cosmic damage over
// 1245654's duration; 1245654 is a rolling periodic aura, so the rest of a running burn rolls into the new one by itself.
class spell_dh_burning_blades_devourer : public SpellScript
{
    static constexpr uint32 Talent = 452408;
    static constexpr uint32 Burn   = 1245654;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { Talent, EFFECT_1 }, { Burn, EFFECT_0 } })
            && sSpellMgr->AssertSpellInfo(Burn, DIFFICULTY_NONE)->GetEffect(EFFECT_0).GetPeriodicTickCount() > 0;
    }

    bool Load() override
    {
        return GetCaster()->HasAura(Talent);
    }

    void HandleBurn() const
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        AuraEffect const* talent = caster->GetAuraEffect(Talent, EFFECT_1);
        if (!talent || !target || GetHitDamage() <= 0)
            return;

        SpellEffectInfo const& burnEffect = sSpellMgr->AssertSpellInfo(Burn, GetCastDifficulty())->GetEffect(EFFECT_0);
        uint32 const ticks = burnEffect.GetPeriodicTickCount();
        SpellEffectValue total = CalculatePct(SpellEffectValue(GetHitDamage()), talent->GetAmount());

        CastSpellExtraArgs args(TRIGGERED_FULL_MASK);
        args.TriggeringSpell = GetSpell();
        args.AddSpellBP0(total / ticks);
        caster->CastSpell(target, Burn, args);
    }

    void Register() override
    {
        AfterHit += SpellHitFn(spell_dh_burning_blades_devourer::HandleBurn);
    }
};

// 1217607 - Void Metamorphosis (the form): leaving it takes the form's overrides
class spell_dh_void_metamorphosis_buff : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ DevourerVoidMetamorphosis::CollapsingStarCounter, DevourerVoidMetamorphosis::CollapsingStarReady,
            DevourerVoidMetamorphosis::Demonsurge, SPELL_DH_HUNGERING_SLASH_ENABLER, SPELL_DH_REAPERS_TOLL_ENABLER });
    }

    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/) const
    {
        Unit* target = GetTarget();
        target->RemoveAurasDueToSpell(DevourerVoidMetamorphosis::CollapsingStarCounter);
        target->RemoveAurasDueToSpell(DevourerVoidMetamorphosis::CollapsingStarReady);
        target->RemoveAurasDueToSpell(DevourerVoidMetamorphosis::Demonsurge);
        target->RemoveAurasDueToSpell(DevourerVoidMetamorphosis::Emptiness);
        target->RemoveAurasDueToSpell(DevourerVoidMetamorphosis::ImpendingApocalypse);
        Spell const* generic = target->GetCurrentSpell(CURRENT_GENERIC_SPELL);
        Spell const* channel = target->GetCurrentSpell(CURRENT_CHANNELED_SPELL);
        TC_LOG_INFO("spells.cast", "Devourer: {} leaves Void Metamorphosis after {} ms at {} Fury, remove mode {}, casting {} channeling {}",
            target->GetName(), int32(GameTime::GetGameTimeMS() - _appliedMs), target->GetPower(POWER_FURY),
            uint32(GetTargetApplication()->GetRemoveMode()), generic ? generic->GetSpellInfo()->Id : 0, channel ? channel->GetSpellInfo()->Id : 0);
    }

    void HandleApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        _appliedMs = GameTime::GetGameTimeMS();
        // A Hungering Slash 1239525 still up when the form begins becomes Reaper's Toll 1245523: the form's Voidblade button
        // is Pierce the Veil, which Reaper's Toll replaces.
        Unit* target = GetTarget();
        if (target->HasAura(SPELL_DH_HUNGERING_SLASH_ENABLER))
        {
            target->RemoveAurasDueToSpell(SPELL_DH_HUNGERING_SLASH_ENABLER);
            target->CastSpell(target, SPELL_DH_REAPERS_TOLL_ENABLER, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_FULL_MASK,
                .TriggeringAura = GetEffect(EFFECT_0)
            });
            TC_LOG_INFO("spells.cast", "Devourer: {} enters Void Metamorphosis with Hungering Slash: Reaper's Toll {}", target->GetName(),
                target->HasAura(SPELL_DH_REAPERS_TOLL_ENABLER) ? "granted" : "missing");
        }
        AuraEffect const* masteryBonus = GetEffect(EFFECT_3);
        TC_LOG_INFO("spells.cast", "Devourer: {} form damage bonus {:.2f}% at {} Fury", GetTarget()->GetName(), masteryBonus ? float(masteryBonus->GetAmount()) : 0.0f,
            GetTarget()->GetPower(POWER_FURY));
    }

    // The form's transform effects are its look, not crowd control: the default transform proc would end the whole
    // form on the first damaging hit (its amount 0 minus the damage).
    void KeepTransform(AuraEffect const* /*aurEff*/, ProcEventInfo& /*eventInfo*/)
    {
        PreventDefaultAction();
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_dh_void_metamorphosis_buff::HandleApply, EFFECT_0, SPELL_AURA_ANY, AURA_EFFECT_HANDLE_REAL);
        OnEffectProc += AuraEffectProcFn(spell_dh_void_metamorphosis_buff::KeepTransform, EFFECT_11, SPELL_AURA_TRANSFORM);
        OnEffectProc += AuraEffectProcFn(spell_dh_void_metamorphosis_buff::KeepTransform, EFFECT_12, SPELL_AURA_TRANSFORM);
        AfterEffectRemove += AuraEffectRemoveFn(spell_dh_void_metamorphosis_buff::HandleRemove, EFFECT_0, SPELL_AURA_ANY, AURA_EFFECT_HANDLE_REAL);
    }

    uint32 _appliedMs = 0;
};

// 1245412 - Voidblade
// 1245483 - Pierce the Veil
// 1246167 - The Hunt
// 1259431 - Predator's Wake
// Voidrush (1272422): Voidblade and The Hunt cast in Void Metamorphosis grant Voidrush (1272778), which reduces the form's
// Fury drain while it lasts.
class spell_dh_voidrush : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ DevourerVoidMetamorphosis::Voidrush, DevourerVoidMetamorphosis::VoidrushTalent });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(DevourerVoidMetamorphosis::VoidrushTalent);
    }

    void HandleAfterCast() const
    {
        Unit* caster = GetCaster();
        if (!caster->HasAura(SPELL_DH_VOID_METAMORPHOSIS_BUFF))
            return;
        caster->CastSpell(caster, DevourerVoidMetamorphosis::Voidrush, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringSpell = GetSpell()
        });
        TC_LOG_INFO("spells.cast", "Devourer: {} Voidrush from {} at {} Fury", caster->GetName(), GetSpellInfo()->Id, caster->GetPower(POWER_FURY));
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_dh_voidrush::HandleAfterCast);
    }
};

// 471306 - Void Metamorphosis (passive)
// In the form, Fury drains at 15 + 1.4 * e^(0.0775 * seconds in the form) per second (10 per second in the first second),
// a tenth of that while channeling Void Ray, casting Collapsing Star, under Voidrush or out of combat, and faster by Soul
// Glutton's effect 1;
// the form ends at 0 Fury unless Void Ray or Collapsing Star is in progress. These rates are SimulationCraft's log fit
// (sc_demon_hunter.cpp fury_state_t), not client data. Out of the form and out of combat, Entropy builds the counter up
// to its effect 1.
class spell_dh_void_metamorphosis_passive : public AuraScript
{
    static constexpr uint32 SoulGlutton = 1247534;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DH_VOID_METAMORPHOSIS_BUFF, DevourerVoidMetamorphosis::Counter });
    }

    void HandlePeriodic(AuraEffect const* aurEff)
    {
        Unit* target = GetTarget();
        if (target->HasAura(SPELL_DH_VOID_METAMORPHOSIS_BUFF))
        {
            uint32 const nowMs = GameTime::GetGameTimeMS();
            if (!_formStartMs)
                _formStartMs = nowMs;
            float const seconds = float(nowMs - _formStartMs) / 1000.0f;

            Spell const* channel = target->GetCurrentSpell(CURRENT_CHANNELED_SPELL);
            Spell const* generic = target->GetCurrentSpell(CURRENT_GENERIC_SPELL);
            bool const reducedCast = (channel && channel->GetSpellInfo()->Id == DevourerVoidMetamorphosis::VoidRay)
                || (generic && generic->GetSpellInfo()->Id == DevourerVoidMetamorphosis::CollapsingStar);
            bool const voidrush = target->HasAura(DevourerVoidMetamorphosis::Voidrush);

            float perSecond = 15.0f + 1.4f * std::exp(0.0775f * std::floor(seconds));
            if (AuraEffect const* glutton = target->GetAuraEffect(SoulGlutton, EFFECT_1))
                perSecond /= 1.0f + float(glutton->GetAmountAsInt()) / 100.0f;
            if (reducedCast || voidrush || !target->IsInCombat() || target->HasUnitState(UNIT_STATE_STUNNED))
                perSecond *= 0.1f;
            if (seconds < 1.0f)
                perSecond = 10.0f;

            _drainCarry += perSecond * float(aurEff->GetPeriod()) / 1000.0f;
            int32 const points = int32(_drainCarry);
            _drainCarry -= float(points);
            if (points > 0)
                target->ModifyPower(POWER_FURY, -points);
            if (target->GetPower(POWER_FURY) <= 0 && !reducedCast)
                target->RemoveAurasDueToSpell(SPELL_DH_VOID_METAMORPHOSIS_BUFF);
            return;
        }

        _formStartMs = 0;
        _drainCarry = 0.0f;
        if (target->IsInCombat())
            return;
        AuraEffect const* entropy = target->GetAuraEffect(DevourerVoidMetamorphosis::Entropy, EFFECT_1);
        if (!entropy || target->HasAura(DevourerVoidMetamorphosis::CanMetamorphosis))
            return;
        Aura const* counter = target->GetAura(DevourerVoidMetamorphosis::Counter, target->GetGUID());
        if (counter && counter->GetStackAmount() >= entropy->GetAmountAsInt())
            return;
        // one stack per second out of combat
        if (++_outOfCombatTicks * aurEff->GetPeriod() < 1000)
            return;
        _outOfCombatTicks = 0;
        DevourerVoidMetamorphosis::HarvestSoul(target);
    }

    // The start of a raid encounter removes the form, Can Metamorphosis and the counter (their StartOfRaidEncounter
    // interrupt flag); the counter comes back at once holding Entropy's effect 1 out-of-combat souls (spell_proc row:
    // encounter start).
    bool CheckEncounterStart(ProcEventInfo& eventInfo)
    {
        return (eventInfo.GetTypeMask() & PROC_FLAG_ENCOUNTER_START) && GetTarget()->GetMap()->IsRaid();
    }

    void HandleEncounterStart(ProcEventInfo& /*eventInfo*/)
    {
        Unit* target = GetTarget();
        AuraEffect const* entropy = target->GetAuraEffect(DevourerVoidMetamorphosis::Entropy, EFFECT_1);
        if (!entropy || target->HasAura(SPELL_DH_VOID_METAMORPHOSIS_BUFF) || target->HasAura(DevourerVoidMetamorphosis::CanMetamorphosis))
            return;

        int32 const souls = entropy->GetAmountAsInt();
        Aura* counter = target->GetAura(DevourerVoidMetamorphosis::Counter, target->GetGUID());
        if (!counter)
        {
            target->CastSpell(target, DevourerVoidMetamorphosis::Counter, TRIGGERED_FULL_MASK);
            counter = target->GetAura(DevourerVoidMetamorphosis::Counter, target->GetGUID());
        }
        if (!counter)
            return;
        if (counter->GetStackAmount() < souls)
            counter->SetStackAmount(uint8(std::min<int32>(souls, counter->GetSpellInfo()->StackAmount)));
        _formStartMs = 0;
        _drainCarry = 0.0f;
        TC_LOG_INFO("spells.cast", "Devourer: {} raid encounter start, Void Metamorphosis counter at {} souls", target->GetName(),
            counter->GetStackAmount());
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_dh_void_metamorphosis_passive::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
        DoCheckProc += AuraCheckProcFn(spell_dh_void_metamorphosis_passive::CheckEncounterStart);
        OnProc += AuraProcFn(spell_dh_void_metamorphosis_passive::HandleEncounterStart);
    }

    uint32 _formStartMs = 0;
    float _drainCarry = 0.0f;
    int32 _outOfCombatTicks = 0;
};


// 1261684 - Entropy: a soul fragment every effect 0 period in combat
class spell_dh_entropy : public AuraScript
{
    void HandlePeriodic(AuraEffect const* aurEff) const
    {
        Unit* target = GetTarget();
        if (!target->IsInCombat())
            return;
        Unit* source = target->GetVictim() ? target->GetVictim() : target;
        spell_dh_shattered_souls_base_lesser::CreateFragments(source, target, aurEff->GetAmountAsInt(), "Entropy");
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_dh_entropy::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 1221150 - Collapsing Star
class spell_dh_collapsing_star : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ DevourerVoidMetamorphosis::CollapsingStarDamage, DevourerVoidMetamorphosis::CollapsingStarReady });
    }

    void HandleDamage(SpellEffIndex /*effIndex*/) const
    {
        // the blast spell targets an area, so its primary target travels as the cast's custom argument
        GetCaster()->CastSpell(GetHitUnit(), DevourerVoidMetamorphosis::CollapsingStarDamage, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell(),
            .CustomArg = GetHitUnit()->GetGUID()
        });
    }

    void HandleAfterCast() const
    {
        Unit* caster = GetCaster();
        caster->RemoveAurasDueToSpell(DevourerVoidMetamorphosis::CollapsingStarReady);
        DevourerVoidMetamorphosis::SpendCountedCollapsingStar(caster);
        if (caster->HasAura(DevourerVoidMetamorphosis::ImpendingApocalypseTalent) && caster->HasAura(SPELL_DH_VOID_METAMORPHOSIS_BUFF))
            DevourerVoidMetamorphosis::AddStack(caster, DevourerVoidMetamorphosis::ImpendingApocalypse);
        if (AuraEffect const* starFragments = caster->GetAuraEffect(DevourerVoidMetamorphosis::StarFragments, EFFECT_0))
            if (Unit* target = GetExplTargetUnit())
                spell_dh_shattered_souls_base_lesser::CreateFragments(target, caster, starFragments->GetAmountAsInt(), "Star Fragments");
        // Voidrush: Collapsing Star takes its effect 0 milliseconds off Voidblade's charge (Pierce the Veil shares it)
        if (AuraEffect const* voidrush = caster->GetAuraEffect(DevourerVoidMetamorphosis::VoidrushTalent, EFFECT_0))
            if (SpellInfo const* voidblade = sSpellMgr->GetSpellInfo(DevourerVoidMetamorphosis::Voidblade, DIFFICULTY_NONE))
                if (voidblade->ChargeCategoryId)
                    caster->GetSpellHistory()->ModifyChargeRecoveryTime(voidblade->ChargeCategoryId, Milliseconds(-voidrush->GetAmountAsInt()));
        // The Hunt and Predator's Wake share one category cooldown, kept on the entry of whichever was cast last
        if (caster->HasAura(DevourerVoidMetamorphosis::VoidScarredHunt))
            if (SpellInfo const* hunt = sSpellMgr->GetSpellInfo(DevourerVoidMetamorphosis::TheHunt, DIFFICULTY_NONE))
                caster->GetSpellHistory()->ResetCooldowns([category = hunt->GetCategory()](SpellHistory::CooldownEntry const& cooldown)
                {
                    return cooldown.SpellId == DevourerVoidMetamorphosis::TheHunt || cooldown.SpellId == DevourerVoidMetamorphosis::PredatorsWake
                        || (category && cooldown.CategoryId == category);
                }, true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_dh_collapsing_star::HandleDamage, EFFECT_0, SPELL_EFFECT_DUMMY);
        AfterCast += SpellCastFn(spell_dh_collapsing_star::HandleAfterCast);
    }
};

// 1221162 - Collapsing Star: the target takes the full blast, the others Collapsing Star's effect 1 percent of it
class spell_dh_collapsing_star_damage : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { DevourerVoidMetamorphosis::CollapsingStar, EFFECT_1 } });
    }

    // Midnight (1250088) effect 2: the critical strike bonus of Collapsing Star grows by that percent of the caster's spell
    // critical strike chance (SimulationCraft composite_crit_damage_bonus_multiplier; the client effect 0 it scripts has no
    // spell class mask). Midnight's first rank (1242486) makes every Collapsing Star a critical strike, so the bonus is
    // applied to the damage with that rank known.
    void ApplyMidnightCritBonus(SpellEffectInfo const& /*effectInfo*/, Unit const* victim, int32 const& /*damage*/, int32 const& /*flatMod*/, float& pctMod) const
    {
        Player const* player = GetCaster()->ToPlayer();
        AuraEffect const* midnight = GetCaster()->GetAuraEffect(MidnightCritTalent, EFFECT_2);
        if (!player || !midnight || !GetCaster()->HasAura(MidnightAlwaysCrit))
            return;
        float const multiplier = float(Unit::SpellCriticalDamageBonus(GetCaster(), GetSpellInfo(), 1000, const_cast<Unit*>(victim))) / 1000.0f;
        if (multiplier <= 1.0f)
            return;
        float const bonus = (multiplier - 1.0f) * (1.0f + float(midnight->GetAmount()) / 100.0f * *player->m_activePlayerData->SpellCritPercentage / 100.0f);
        pctMod *= (1.0f + bonus) / multiplier;
    }

    void HandleHit(SpellEffIndex /*effIndex*/)
    {
        ObjectGuid const* primary = std::any_cast<ObjectGuid>(&GetSpell()->m_customArg);
        if (primary && GetHitUnit()->GetGUID() == *primary)
            return;
        SpellInfo const* star = sSpellMgr->AssertSpellInfo(DevourerVoidMetamorphosis::CollapsingStar, GetCastDifficulty());
        SetHitDamage(CalculatePct(GetHitDamage(), star->GetEffect(EFFECT_1).CalcValue(GetCaster())));
    }

    static constexpr uint32 MidnightCritTalent = 1250088;
    static constexpr uint32 MidnightAlwaysCrit = 1242486;

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_dh_collapsing_star_damage::HandleHit, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
        CalcDamage += SpellCalcDamageFn(spell_dh_collapsing_star_damage::ApplyMidnightCritBonus);
    }
};

// 1242504 - Emptiness: each stack is a hundredth of Emptiness's effect 0 haste; the aura multiplies the amount by its stacks
class spell_dh_emptiness : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { DevourerVoidMetamorphosis::EmptinessTalent, EFFECT_0 } });
    }

    void CalcAmount(AuraEffect const* /*aurEff*/, SpellEffectValue& amount, bool& canBeRecalculated) const
    {
        canBeRecalculated = true;
        amount = 0;
        if (Unit* caster = GetCaster())
            if (AuraEffect const* talent = caster->GetAuraEffect(DevourerVoidMetamorphosis::EmptinessTalent, EFFECT_0))
                amount = talent->GetAmount() / 100.0f;
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_dh_emptiness::CalcAmount, EFFECT_0, SPELL_AURA_MOD_MELEE_RANGED_CASTING_HASTE);
    }
};

// 1225823 - Reap, 1245455 - Cull, 1225827 - Eradicate, 1279200 - Eradicate: Soulshaper
class spell_dh_soulshaper : public SpellScript
{
    void HandleSoulshaper(SpellEffectInfo const& /*effectInfo*/, Unit const* /*victim*/, int32 const& /*damage*/, int32 const& /*flatMod*/, float& pctMod) const
    {
        spell_dh_devourer_reap_gather::ApplySoulshaper(GetCaster(), GetSpell(), pctMod);
    }

    void Register() override
    {
        CalcDamage += SpellCalcDamageFn(spell_dh_soulshaper::HandleSoulshaper);
    }
};

void AddSC_demon_hunter_spell_scripts()
{
    RegisterSpellScript(spell_dh_army_unto_oneself);
    RegisterSpellScript(spell_dh_blade_dance);
    RegisterSpellScript(spell_dh_art_of_the_glaive);
    RegisterSpellScript(spell_dh_chaos_brand);
    RegisterSpellScript(spell_dh_chaotic_disposition);
    RegisterSpellScript(spell_dh_essence_break_debuff);
    RegisterSpellScript(spell_dh_exergy);
    RegisterSpellScript(spell_dh_eye_beam_final_breath);
    RegisterSpellScript(spell_dh_havoc_blade_dance);
    RegisterSpellScript(spell_dh_havoc_chaos_strike);
    RegisterSpellScript(spell_dh_havoc_strike);
    RegisterSpellScript(spell_dh_havoc_the_hunt);
    RegisterSpellScript(spell_dh_havoc_throw_glaive);
    RegisterSpellScript(spell_dh_initiative);
    RegisterSpellScript(spell_dh_initiative_vengeful_retreat);
    RegisterSpellScript(spell_dh_preemptive_strike);
    RegisterSpellScript(spell_dh_reavers_glaive);
    RegisterSpellScript(spell_dh_soulscar);
    RegisterSpellScript(spell_dh_warblades_hunger_felblade);
    RegisterSpellScript(spell_dh_wounded_quarry);
    RegisterSpellScript(spell_dh_blade_dance_damage);
    RegisterSpellScript(spell_dh_burn_it_out);
    RegisterSpellScript(spell_dh_burning_hatred);
    RegisterSpellScript(spell_dh_calcified_spikes);
    RegisterSpellScript(spell_dh_calcified_spikes_periodic);
    RegisterSpellScript(spell_dh_chaos_strike);
    RegisterSpellScript(spell_dh_chaos_strike_initial);
    RegisterSpellScript(spell_dh_chaos_theory);
    RegisterSpellScript(spell_dh_chaos_theory_drop_charge);
    RegisterSpellScript(spell_dh_chaotic_transformation);
    RegisterSpellScript(spell_dh_charred_warblades);
    RegisterSpellScript(spell_dh_collective_anguish);
    RegisterSpellScript(spell_dh_collective_anguish_eye_beam);
    RegisterSpellScriptWithArgs(spell_dh_consume_energize, "spell_dh_consume_energize", SPELL_DH_CONSUME_ENERGIZE);
    RegisterSpellScriptWithArgs(spell_dh_consume_energize, "spell_dh_devour_energize", SPELL_DH_DEVOUR_ENERGIZE);
    RegisterSpellScript(spell_dh_consume_soul_vengeance_lesser);
    RegisterSpellScript(spell_dh_critical_chaos);
    RegisterSpellScript(spell_dh_cull);
    RegisterSpellScript(spell_dh_devourer_soulburst);
    RegisterSpellScript(spell_dh_cycle_of_binding);
    RegisterSpellScript(spell_dh_cycle_of_hatred);
    RegisterSpellScript(spell_dh_cycle_of_hatred_remove_stacks);
    RegisterSpellScript(spell_dh_cycle_of_hatred_talent);
    RegisterSpellScript(spell_dh_darkglare_boon);
    RegisterSpellScript(spell_dh_darkness);
    RegisterSpellScript(spell_dh_deflecting_spikes);
    RegisterSpellScriptWithArgs(spell_dh_demonic, "spell_dh_demonic_havoc", SPELL_DH_METAMORPHOSIS_TRANSFORM);
    RegisterSpellScriptWithArgs(spell_dh_demonic, "spell_dh_demonic_vengeance", SPELL_DH_METAMORPHOSIS_VENGEANCE_TRANSFORM);
    RegisterSpellScript(spell_dh_demonic_appetite);
    RegisterSpellScript(spell_dh_demonic_appetite_energize);
    RegisterSpellScript(spell_dh_demon_spikes);
    RegisterSpellScript(spell_dh_desperate_instincts);
    RegisterSpellScript(spell_dh_devourers_bite);
    RegisterSpellScriptWithArgs(spell_dh_elysian_decree, "spell_dh_elysian_decree", SPELL_DH_ELYSIAN_DECREE);
    RegisterAreaTriggerAI(at_dh_elysian_decree);
    RegisterSpellScript(spell_dh_enduring_torment);
    RegisterSpellScript(spell_dh_enduring_torment_buff);
    RegisterSpellScript(spell_dh_eradicate);
    RegisterSpellScript(spell_dh_eradicate_enabler);
    RegisterSpellScript(spell_dh_essence_break);
    RegisterSpellScript(spell_dh_eye_beam);
    RegisterSpellScript(spell_dh_feast_of_souls);
    RegisterSpellScript(spell_dh_feast_of_souls_devourer);
    RegisterSpellScript(spell_dh_fel_devastation);
    RegisterSpellScript(spell_dh_fel_flame_fortification);
    RegisterSpellScript(spell_dh_fel_rush);
    RegisterSpellScript(spell_dh_felblade);
    RegisterSpellScript(spell_dh_felblade_charge);
    RegisterSpellScript(spell_dh_felblade_cooldown_reset_proc);
    RegisterSpellScript(spell_dh_fiery_brand);
    RegisterSpellScript(spell_dh_first_blood);
    RegisterSpellScript(spell_dh_focused_ray);
    RegisterSpellScript(spell_dh_furious_gaze);
    RegisterAreaTriggerAI(at_dh_glaive_tempest);
    RegisterSpellAndAuraScriptPair(spell_dh_glide, spell_dh_glide_AuraScript);
    RegisterSpellScript(spell_dh_glide_timer);
    RegisterSpellScript(spell_dh_hungering_slash);
    RegisterSpellScript(spell_dh_hungering_slash_damage);
    RegisterSpellScript(spell_dh_hungering_slash_enabler);
    RegisterSpellScript(spell_dh_immolation_aura_energize);
    RegisterSpellScript(spell_dh_immolation_aura_initial);
    RegisterSpellScript(spell_dh_infernal_armor);
    RegisterSpellScript(spell_dh_inner_demon);
    RegisterAreaTriggerAI(at_dh_inner_demon);
    RegisterSpellScript(spell_dh_know_your_enemy);
    RegisterSpellScript(spell_dh_last_resort);
    RegisterSpellScript(spell_dh_moment_of_craving);
    RegisterSpellScript(spell_dh_monster_rising);
    RegisterSpellScript(spell_dh_never_say_die);
    RegisterSpellScript(spell_dh_painbringer);
    RegisterSpellScript(spell_dh_painbringer_reduce_damage);
    RegisterSpellScript(spell_dh_reap);
    RegisterSpellScript(spell_dh_reapers_toll_enabler);
    RegisterSpellScript(spell_dh_repeat_decree_conduit);
    RegisterSpellScript(spell_dh_restless_hunter);
    RegisterSpellScript(spell_dh_retaliation);
    RegisterSpellScript(spell_dh_scythes_embrace);
    RegisterSpellScript(spell_dh_shattered_destiny);
    RegisterSpellScript(spell_dh_shattered_restoration);
    RegisterSpellScriptWithArgs(spell_dh_shattered_souls, "spell_dh_shattered_souls_havoc", SPELL_DH_SHATTERED_SOULS_HAVOC);
    RegisterSpellScriptWithArgs(spell_dh_shattered_souls, "spell_dh_shattered_souls_vengeance", SPELL_DH_SHATTER_SOUL);
    RegisterSpellScriptWithArgs(spell_dh_shattered_souls_trigger, "spell_dh_shattered_souls_devourer_trigger", SPELL_DH_SHATTERED_SOULS_DEVOURER_DUMMY, 0);
    RegisterSpellScriptWithArgs(spell_dh_shattered_souls_trigger, "spell_dh_shattered_souls_havoc_trigger", SPELL_DH_SHATTERED_SOULS_HAVOC_SHATTERED_TRIGGER, SPELL_DH_SHATTERED_SOULS_HAVOC_DEMON_TRIGGER);
    RegisterSpellScriptWithArgs(spell_dh_shattered_souls_trigger, "spell_dh_shattered_souls_havoc_trigger_lesser", SPELL_DH_SHATTERED_SOULS_HAVOC_LESSER_TRIGGER, 0);
    RegisterSpellScriptWithArgs(spell_dh_shattered_souls_trigger, "spell_dh_shattered_souls_vengeance_trigger", SPELL_DH_SHATTERED_SOULS_V_SHATTERED_TRIGGER, SPELL_DH_SHATTERED_SOULS_V_DEMON_TRIGGER);
    RegisterSpellScriptWithArgs(spell_dh_shattered_souls_trigger, "spell_dh_shattered_souls_vengeance_trigger_lesser", SPELL_DH_SHATTERED_SOUL, 0);
    RegisterSpellScript(spell_dh_shattered_souls_devourer);
    RegisterSpellScript(spell_dh_shattered_souls_devourer_dummy);
    RegisterAreaTriggerAI(at_dh_shattered_souls_devourer);
    RegisterAreaTriggerAI(at_dh_shattered_souls_havoc_demon);
    RegisterAreaTriggerAI(at_dh_shattered_souls_havoc_lesser);
    RegisterAreaTriggerAI(at_dh_shattered_souls_havoc_shattered);
    RegisterAreaTriggerAI(at_dh_shattered_souls_vengeance_demon);
    RegisterAreaTriggerAI(at_dh_shattered_souls_vengeance_lesser);
    RegisterAreaTriggerAI(at_dh_shattered_souls_vengeance_shattered);
    RegisterSpellScript(spell_dh_shift);
    RegisterSpellScript(spell_dh_sigil_of_chains);
    RegisterSpellScript(spell_dh_sigil_of_flame);
    RegisterSpellScript(spell_dh_soul_cleave_tier_set);
    RegisterSpellScript(spell_dh_vengeance_tier_set_4pc);
    RegisterSpellScriptWithArgs(spell_dh_elysian_decree, "spell_dh_sigil_of_spite", SPELL_DH_SIGIL_OF_SPITE);
    RegisterSpellScript(spell_dh_soulmonger);
    RegisterSpellAndAuraScriptPair(spell_dh_soul_carver, spell_dh_soul_carver_aura);
    RegisterSpellScript(spell_dh_soul_cleanse);
    RegisterSpellScript(spell_dh_soul_fragments_damage_taken_tracker);
    RegisterSpellScript(spell_dh_soul_furnace);
    RegisterSpellScript(spell_dh_soul_furnace_conduit);
    RegisterSpellScript(spell_dh_soul_immolation);
    RegisterSpellScript(spell_dh_soul_sigils);
    RegisterSpellScript(spell_dh_spontaneous_immolation);
    RegisterSpellScript(spell_dh_student_of_suffering);
    RegisterSpellScript(spell_dh_swallowed_anger);
    RegisterSpellScript(spell_dh_tactical_retreat);
    RegisterAreaTriggerAI(at_dh_the_hunt);
    RegisterSpellScript(spell_dh_unhindered_assault);
    RegisterSpellScript(spell_dh_vengeful_retreat_damage);
    RegisterSpellScript(spell_dh_voidstep_vengeful_retreat);
    RegisterSpellScript(spell_dh_violent_transformation);
    RegisterSpellScript(spell_dh_voidblade);
    RegisterSpellScript(spell_dh_consume_soul_devourer_harvest);
    RegisterSpellScript(spell_dh_void_metamorphosis);
    RegisterSpellScript(spell_dh_voidsurge);
    RegisterSpellScript(spell_dh_voidsurge_arrival);
    RegisterSpellScript(spell_dh_voidsurge_focused_hatred);
    RegisterSpellScript(spell_dh_burning_blades_devourer);
    RegisterSpellScript(spell_dh_void_metamorphosis_buff);
    RegisterSpellScript(spell_dh_voidrush);
    RegisterSpellScript(spell_dh_void_metamorphosis_passive);
    RegisterSpellScript(spell_dh_entropy);
    RegisterSpellScript(spell_dh_collapsing_star);
    RegisterSpellScript(spell_dh_collapsing_star_damage);
    RegisterSpellScript(spell_dh_emptiness);
    RegisterSpellScript(spell_dh_soulshaper);
    RegisterSpellScript(spell_dh_voidblade_charge);
    RegisterSpellScript(spell_dh_voidglare_boon);
    RegisterSpellScript(spell_dh_void_ray);
    RegisterSpellScript(spell_dh_void_ray_final_breath);
    RegisterSpellScript(spell_dh_wave_of_debilitation);
    RegisterSpellScript(spell_dh_focused_ire);
    RegisterSpellScript(spell_dh_first_in_last_out_shield);
    RegisterSpellScript(spell_dh_incorruptible_spirit);

    RegisterAreaTriggerAI(areatrigger_dh_darkness);
    RegisterAreaTriggerAI(areatrigger_dh_sigil_of_chains);
    RegisterAreaTriggerAI(areatrigger_dh_sigil_of_flame);
    RegisterAreaTriggerAI(areatrigger_dh_sigil_of_silence);
    RegisterAreaTriggerAI(areatrigger_dh_sigil_of_misery);
    RegisterAreaTriggerAI(areatrigger_dh_sigil_of_spite);
}
