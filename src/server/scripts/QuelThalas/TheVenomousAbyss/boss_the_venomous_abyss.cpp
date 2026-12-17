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

#include "AreaTrigger.h"
#include "AreaTriggerAI.h"
#include "AreaTriggerDataStore.h"
#include "AreaTriggerTemplate.h"
#include "BotEncounterReport.h"
#include "BotHazardMgr.h"
#include "BotSoakOrders.h"
#include "Containers.h"
#include "Creature.h"
#include "DB2Stores.h"
#include "GameTime.h"
#include "InstanceScript.h"
#include "Log.h"
#include "Loot.h"
#include "Map.h"
#include "MotionMaster.h"
#include "MoveSpline.h"
#include "PathGenerator.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "StringFormat.h"
#include "ScriptedCreature.h"
#include "ScriptMgr.h"
#include "Spell.h"
#include "SpellAuraEffects.h"
#include "SpellAuras.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "SpellScript.h"
#include "TemporarySummon.h"
#include "the_venomous_abyss.h"
#include <algorithm>
#include <deque>
#include <map>
#include <set>
#include <vector>

namespace
{
enum VenomousAbyssSpells : uint32
{
    // Nek'zali the Soulcoiler
    SPELL_SOULCOIL_IGNITION_PRECAST = 1293664, // 3 s cast before each Soulcoil Ignition
    SPELL_SOULCOIL_IGNITION         = 1285681, // 4 s self aura, periodic dummy -> 1287301 every second
    SPELL_SOULCOIL_IGNITION_DAMAGE  = 1287301,
    SPELL_SOULCOIL_RITE             = 1288772, // raid damage + stacking damage over time
    SPELL_ESSENCE_REND              = 1287426, // dummy, up to 4 players
    SPELL_ESSENCE_REND_LINE         = 1287427, // 5 s channelled debuff (the link, visual 179100); on expiry 1287434 lands
    SPELL_ESSENCE_REND_DEBUFF       = 1287434, // magic damage over time
    SPELL_RESTLESS_AMANI            = 1295397, // dummy: the Restless Amani rise
    SPELL_RESTLESS_AMANI_SUMMON     = 1290322, // summons 261509 at a dest
    SPELL_PROFANED_SARCOPHAGUS      = 1286429, // [DNT] Profaned Sarcophagus Aura: the green glow of a sarcophagus about to raise
    SPELL_GRAVEBOUND_ADVANCE        = 1287533, // the Restless Amani's own aura
    SPELL_POSSESSION_BARRAGE        = 1292036, // dummy, 1 player
    SPELL_POSSESSION_BARRAGE_CAST   = 1284103, // 6 s cast, then 2 s aura ticking every 500 ms
    SPELL_POSSESSION_BARRAGE_BOLT   = 1292034, // the barrage damage: every player
    SPELL_HOLLOWING_STRIKES_PASSIVE = 1284110, // melee proc -> 1284109
    SPELL_HOLLOWING_STRIKES         = 1284109, // tank stacks
    SPELL_RITUAL_OF_AWAKENING       = 1295124, // 1.5 s cast at 50% health
    SPELL_RITUAL_OF_AWAKENING_AURA  = 1289683, // the channel aura while the Echoes live
    SPELL_SOUL_TRANSFER_SUMMON      = 1289902, // summons an Echo of Jawae
    SPELL_TETHER_OF_AWAKENING       = 1289696, // -99% damage taken, a stack per living Echo
    SPELL_SOUL_TRANSFER             = 1292248, // the Echo's 15 s cast
    SPELL_SOUL_TRANSFER_BLAST       = 1295085, // when the cast completes: the players in the line from the Echo to Nek'zali
    SPELL_HUNGERING_PYRE            = 1305421, // Nek'zali's Hungering Pyre event
    SPELL_HUNGERING_PYRE_CAST       = 1289855, // the Echo's 7.5 s cast: split damage within 10 yd of a player
    SPELL_HUNGERING_PYRE_MARK       = 1294742, // the Echo's instant mark when the cast begins
    SPELL_SLITHERING_FLAME          = 1294933, // on every player outside a Hungering Pyre as it lands
    SPELL_UNCOILING_EVENT           = 1290001, // the stage two event
    SPELL_UNCOILING                 = 1290003, // 5 s self channel from the stage's start
    SPELL_UNCOILING_DAMAGE          = 1292315,
    SPELL_UNCOILING_OVERFLOW        = 1307890, // the overflowing well: 1292315 every 850 ms until she dies
    SPELL_INVOKE                    = 1299673, // 5 s cast, Soulcoil Rite when it completes
    SPELL_SOULCOIL_RITE_PASSIVE     = 1284033, // Nek'zali's passive: her energy bar (PowerDisplay 601, energy)
    SPELL_SOULCOIL_RITE_ENERGY      = 1288773, // +5% energy, a stack per Rite
    SPELL_UNCOILED_RAGE             = 1284034, // full energy: +500% damage, +150% attack and movement speed
    SPELL_SOULCOIL_WELL             = 1284032, // areatrigger 41698 at the well
    SPELL_UNCOILING_ENERGY          = 1307898, // the Stage Two energy controller aura
    SPELL_TETHER_BEAM_FIRST         = 1295196, // an Echo of Jawae's tether to Nek'zali
    SPELL_TETHER_BEAM_SECOND        = 1306178,
    SPELL_CORPSE_BLIGHT             = 1294729, // a Restless Amani dies: raid damage
    SPELL_CORPSE_BLIGHT_DOT         = 1307939, // 15 s stacking damage over time on every player
    SPELL_LATENT_CULTIST            = 1287198, // areatrigger 42081 where Essence Rend ends
    SPELL_LATENT_CULTIST_SPIRIT     = 1289985, // the spirit's aura: areatrigger 42390 (1288554) attached to it
    SPELL_ENTWINED_STEP             = 1293497, // Invoke: the Latent Cultists reposition around the well
    SPELL_SOULCOILED                = 1290361, // a player who dies in the well is sacrificed to it
    SPELL_LATENT_CULTIST_BURST      = 1292899, // 6 yd burst at that spot
    SPELL_ANGUISHED_ECHO_MISSILE    = 1295585, // missile (4 yd/s) at a player's spot, triggers 1295586 where it lands
    SPELL_ANGUISHED_ECHO            = 1295586, // dummy at the landing spot -> 1294846
    SPELL_ANGUISHED_ECHOES          = 1294846, // damage and knockback around the landing spot

    // Entombed Sentinels
    SPELL_EMPOWERING_SLAM           = 1284458,
    SPELL_VENOM_COAGULATION         = 1284251, // dummy, 1 player: a Venom Coagulation forms there
    SPELL_VENOM_COAGULATION_AURA    = 1284257, // the add's periodic trigger aura
    SPELL_TOXIC_DROPLETS            = 1284434,
    SPELL_BLIGHTED_BLOOD            = 1284483, // dummy, 2 players
    SPELL_BLIGHTED_BLOOD_DEBUFF     = 1284471,
    SPELL_UNSTABLE_MIASMA           = 1288232, // dummy, 1 player
    SPELL_UNSTABLE_MIASMA_DEBUFF    = 1288260, // 8 s; on expiry Clinging Murk on the players within 8 yd
    SPELL_CLINGING_MURK             = 1288297,
    SPELL_BLOODVENOM_INJECTION      = 1284487,
    SPELL_BLOODVENOM_INJECTION_DOT  = 1284491,
    SPELL_VITRIOLIC_STASIS_BLOOD    = 1284588, // 30 s, Blood of Ula'tek
    SPELL_VITRIOLIC_STASIS_BREATH   = 1284606, // 30 s, Breath of Ula'tek
    SPELL_BERSERK                   = 26662,

    // The Lost Explorers: Scrollsage Iku
    SPELL_ICEBOUND_FLAMES           = 1286922, // 4 s cast, interruptible, 1 player
    SPELL_BLINK_NOVA                = 1296021, // 7 s cast, raid damage (1294334) when it completes
    SPELL_BLINK_NOVA_MARK           = 1296025, // the 7 s mark while Blink Nova casts
    SPELL_SHREDDING_SHARDS          = 1295854, // 3.5 s channel
    SPELL_SHREDDING_SHARDS_HIT      = 1310616, // a shard at the tank every 500 ms
    SPELL_FROSTFIRE_VOLLEY          = 1295886, // empowered
    SPELL_FROSTFIRE_VOLLEY_BOLTS    = 1295935,
    // First Mate Nama
    SPELL_SHELL_SPIN                = 1296062, // 4 s cast, 1 player
    SPELL_MIGHTY_THUD               = 1296094, // empowered: 10 s cast, then three thuds 2 s apart
    SPELL_MIGHTY_THUD_IMPACT        = 1296095,
    SPELL_MIGHTY_THUD_SHOCKWAVE     = 1296135,
    SPELL_MIGHTY_THUD_LEAP          = 1296133, // the thud lands at a player and knocks the players around back
    // Trader Gebbo
    SPELL_THROW_JUNK                = 1291933, // 3 s cast; seven pieces of junk (1291934) land
    SPELL_THROW_JUNK_PIECE          = 1291934,
    SPELL_THROW_JUNK_FISH           = 1306145, // 3 s cast; one piece (1306137) lands
    SPELL_THROW_JUNK_FISH_PIECE     = 1306137,
    SPELL_MUSHROOM_TOSS             = 1292104, // empowered: 7 s cast; thirteen Bouncy Mushrooms (1292105) land
    SPELL_MUSHROOM_TOSS_PIECE       = 1292105,
    SPELL_EXPLOSIVE_SURPRISE        = 1297625, // empowered: the 10 s mark on Gebbo
    SPELL_EXPLOSIVE_SURPRISE_CAST   = 1296249, // 10 s cast at a player
    // Mor'zahi
    SPELL_FINAL_ASCENSION_AURA      = 1297075, // 60 s, from the pull
    SPELL_FINAL_ASCENSION           = 1292779, // 5 s cast at 60 s, then a channel for the rest of the fight
    SPELL_MORZAHIS_COMMAND_IKU      = 1297022, // the 60 s empowerment on the explorer Mor'zahi commands
    SPELL_MORZAHIS_COMMAND_NAMA     = 1296975,
    SPELL_MORZAHIS_COMMAND_GEBBO    = 1297024,
    // Hoji
    SPELL_SHADOW_BREATH_LEAP        = 1307501, // Hoji turns on a player
    SPELL_SHADOW_BREATH             = 1307518, // 4 s cast, a cone at that player
    SPELL_SHADOW_BREATH_AREA        = 1308214, // the 4 s cone mark
    SPELL_SHADOW_BREATH_DAMAGE      = 1308238,
    // Creepy Statue, Bouncy Mushroom, Useless Junk
    SPELL_CREEPY_FLAMES             = 1292796,
    SPELL_EVIL_EYES                 = 1292758,
    SPELL_BOUNCE                    = 1299855,
    SPELL_RELIC_RUPTURE             = 1310028,

    // Vashnik the Malignant
    SPELL_DRIPPING_FANGS            = 1280935, // 2 s cast at the tank
    SPELL_DRIPPING_FANGS_DOT        = 1280934,
    SPELL_PLAGUE_FROTH              = 1281907, // the froth rises
    SPELL_PLAGUE_FROTH_DAMAGE       = 1281925, // raid damage a second later
    SPELL_IMBIBE                    = 1284663, // 4 s cast
    SPELL_IMBIBE_VENOM              = 1283164, // the venom rises from the Fountains of Ula'tek
    SPELL_ADAPTIVE_INFECTION        = 1282117, // 1 player
    SPELL_CAUSTIC_SURGE             = 1285979, // a Burning Venom dies
    SPELL_SANGUINEOUS_FORTITUDE     = 1291530, // Clotting Venom
    SPELL_MALIGNANT_BURST           = 1280189, // the large Clotting Venom at half health

    // Sszorak
    SPELL_RAVAGE                    = 1277002, // 3 s cast: a frontal slash
    SPELL_RAVAGE_HIT                = 1277101, // physical damage to the players in the cone
    SPELL_RAVAGE_VULNERABILITY      = 1277105, // 25 s, stacks: damage taken from Ravage
    SPELL_MUTILATE                  = 1277027, // 3 s cast: a frontal rake
    SPELL_MUTILATE_HIT              = 1277031,
    SPELL_MUTILATE_DAMAGE           = 1285999, // nature damage to each player struck
    SPELL_MUTILATED_GASH            = 1277051, // 22 s bleed, a periodic dummy -> 1285998 every second
    SPELL_MUTILATED_GASH_TICK       = 1285998,
    SPELL_TEMPEST                   = 1287072, // 3.5 s cast
    SPELL_TEMPEST_DEBUFF            = 1287083, // damage over time and slow, stacks
    SPELL_VENOMOUS_SURGE            = 1305959, // 4 s channel
    SPELL_VENOMOUS_SURGE_DEBUFF     = 1305963, // 10 s; a periodic dummy -> 1312156, detonates 1306120 on expiry
    SPELL_VENOMOUS_SURGE_TICK       = 1312156,
    SPELL_VENOMOUS_SURGE_DETONATION = 1306120,
    SPELL_RAGING_CROSSWINDS         = 1285425, // 8 s periodic dummy -> 1312219; 1285616 within range on expiry
    SPELL_RAGING_CROSSWINDS_PAIR    = 1285453,
    SPELL_RAGING_CROSSWINDS_TICK    = 1312219,
    SPELL_RAGING_CROSSWINDS_BLAST   = 1285616,
    SPELL_DIG_IN                    = 1286033, // 25 s, +30% damage taken

    // The Twin Fangs: Vexhul
    SPELL_TOXIC_FUMES               = 1294975, // self aura without duration: raid damage (1294976) every 2 s, carried by one twin
    SPELL_TOXIC_FUMES_TICK          = 1294976,
    SPELL_CAUSTIC_DELUGE            = 1289192, // 1 s cast, 5 s aura on the target: a periodic dummy every 500 ms
    SPELL_CAUSTIC_DELUGE_TICK       = 1289237,
    SPELL_CAUSTIC_DELUGE_SPLASH     = 1289994, // an acid splash at a point near the target: 4 yd damage and Eternal Venom
    SPELL_CAUSTIC_GLOBULE_FORM      = 1289993, // 10 s: the Caustic Globule (areatrigger 42396) at the splash's impact point
    SPELL_CAUSTIC_GLOBULE           = 1289201, // a player touches a globule: damage and Eternal Venom on that player only
    SPELL_CAUSTIC_GLOBULE_RUPTURE   = 1290338, // a globule nobody touched ruptures: 300 yd damage and Eternal Venom
    SPELL_ENVENOMED                 = 1310360, // 90 s, stacks: damage taken from Caustic Deluge
    SPELL_ETERNAL_VENOM             = 1290336, // stacks; a periodic dummy -> 1290480 every second
    SPELL_ETERNAL_VENOM_TICK        = 1290480, // damage per stack
    SPELL_ETERNAL_VENOM_OVERLOAD    = 1303196, // at the stack count of 1290336 effect 1: a share of maximum health and a stun
    SPELL_VENOMOUS_EMERGENCE        = 1291404, // 3 s cast: Spawn of Vexhul rise
    SPELL_VENOMOUS_EMERGENCE_HIT    = 1308122,
    SPELL_STIR_THE_DEPTHS           = 1290956, // 6 s aura on Vexhul: raid damage (1292806) every 2 s
    SPELL_STIR_THE_DEPTHS_WAVES     = 1289521, // 60 s: creates areatrigger 42316, the waves of venom
    SPELL_STIR_THE_DEPTHS_WAVE      = 1292807, // on a player inside a wave: damage every second
    SPELL_CONCENTRATED_SPITTLE      = 1295107, // Vexhul's swing at a target out of melee range
    SPELL_CLOTTED_BOLT              = 1295115, // Ithraz's swing at a target out of melee range
    SPELL_VILE_FLOOD                = 1294293, // 4 s cast, then 14 s of venom in a frontal line
    SPELL_VILE_FLOOD_DAMAGE         = 1294605, // damage over time and slow
    // Ithraz
    SPELL_STONE_BREAKER             = 1288538, // 1.5 s cast: a slam at a point, dummy on the players near it
    SPELL_STONE_BREAKER_DAMAGE      = 1310371,
    SPELL_STONE_BREAKER_VULNERABILITY = 1289092, // 90 s, stacks
    SPELL_STONE_BREAKER_SHATTER     = 1289153, // a slam that strikes no player: damage to every player
    SPELL_STONE_BREAKER_KNOCKBACK   = 1289154, // knocks each player away from the slam
    SPELL_COILING_ICHOR             = 1290809, // 3 s cast
    SPELL_COILING_ICHOR_DEBUFF      = 1290814, // 12 s on several players; a pool of Congealed Gore on expiry
    SPELL_CONGEALED_GORE            = 1292505, // 120 s pool (areatrigger 42634): 1292552 on the players inside
    SPELL_CONGEALED_GORE_AURA       = 1292552,
    SPELL_RAVENOUS_FEAST            = 1290516, // 4.25 s cast, then a 3.5 s aura of strikes
    SPELL_RAVENOUS_FEAST_STRIKE     = 1290654, // dummy at a point: damage 1290662 on the players near it
    SPELL_RAVENOUS_FEAST_DAMAGE     = 1290662,
    SPELL_FEASTED                   = 1310096,
    SPELL_SUBMERGE                  = 1308556,
    SPELL_SANGUINE_STORM            = 1306872, // 18 s aura: globs of gore (1306876)
    SPELL_SANGUINE_STORM_IMPACT     = 1306876,
    SPELL_UNCOILED_WRATH            = 1308583, // the surviving twin: a periodic dummy every 3 s -> 1308711
    SPELL_UNCOILED_WRATH_STACK      = 1308711, // stacking: damage done +10% (raid finder and normal) per application
    // Spawn of Vexhul
    SPELL_CORROSIVE_SPIT            = 1291478, // 5 s cast at a player: a frontal line
    SPELL_CORROSIVE_SPIT_DAMAGE     = 1293295,

    // The Coiled Altar: Zul'jan
    SPELL_FANGS_OF_THE_COILED_ALTAR = 1282487, // 8 s channel: raid damage every second
    SPELL_TOXIC_DELUGE              = 1299960,
    SPELL_TOXIC_DELUGE_IMPACT       = 1300137, // 4 yd at each impact point: a Coalesced Venom rises there
    SPELL_COALESCED_VENOM_PULSE     = 1282408, // a Coalesced Venom's raid damage every 2 s
    SPELL_VENOM_RUPTURE             = 1299838, // a Coalesced Venom bursts: raid damage
    SPELL_AXEGRINDER                = 1283832, // 2 s cast: Axegrinders rise 3 s later
    SPELL_AXEGRINDER_SPAWN          = 1283841,
    SPELL_AXEGRINDER_SPIN           = 1285017, // damage every 250 ms around the Axegrinder
    SPELL_SEVER                     = 1299684, // 3 s cast at the tank
    SPELL_VENOMFANG                 = 1282287, // 2 s cast at a player
    SPELL_GUILLOTINE                = 1283485, // 3.5 s cast
    SPELL_GUILLOTINE_HIT            = 1283489,
    SPELL_DEFILEMENT                = 1298381, // 8 s channel, Stage Three
    SPELL_BLIGHTED_SEVER            = 1307292, // 3 s cast at the tank, Stage Three
    SPELL_GHASTLY_REGENERATION      = 1304033, // the Intermission: Zul'jan heals 2% of his maximum health every second for 35 s and takes 100% more damage
    SPELL_GHASTLY_REGENERATION_AURA = 1304498,
    // Hex Lord Malacrass
    SPELL_DREADFUL_PRESENCE         = 1288624, // aura: damage every 2 s
    SPELL_DREADFUL_PRESENCE_DAMAGE  = 1288635,
    SPELL_DREAD_BOLT                = 1307184,
    SPELL_DREADMARCH                = 1285643, // 2 s cast
    SPELL_DREADMARCH_DEBUFF         = 1297445,
    SPELL_GLOOMBOMB                 = 1310882, // 2 s cast at a player
    SPELL_SOUL_SEVER                = 1286620, // 4 s cast at the tank
    SPELL_ETERNAL_NIGHTFALL         = 1286918, // 15 s cast
    SPELL_DEATHGUARD                = 1304028, // the Intermission
    SPELL_SOULBINDING               = 1304032, // the Intermission: Malacrass heals 2% of his maximum health every second for 35 s
    SPELL_SOULBOUND                 = 1313196, // Stage Three: the damage either boss takes is also dealt to the other
    SPELL_SPIRIT_ERASURE            = 1287722, // a fragment of Malacrass is stepped on: raid damage
    SPELL_RECLAIM_ESSENCE           = 1287718, // a fragment of Malacrass reaches Zul'jan: Zul'jan heals
    // Manifestation of Dread
    SPELL_UNASSAILABLE              = 1285847,
    SPELL_UNNERVING_FIXATION        = 1285911,

    // Ula'tek
    SPELL_MOTHERS_WRATH             = 1298367, // 5 s cast
    SPELL_MOTHERS_WRATH_TANK        = 1311037, // 3 s on the tank: 1298369 every 0.375 s
    SPELL_MOTHERS_WRATH_RAID        = 1301122, // the raid, when the 3 s end
    SPELL_CAUSTIC_WAVES             = 1319282, // 6 s cast
    SPELL_CAUSTIC_WAVES_TAIL        = 1311807, // Gore Rattle's 6 s cast
    SPELL_CALL_OF_THE_SERPENT_CAST  = 1304012, // 4 s cast: Blightscale Clutches rise
    SPELL_CALL_OF_THE_SERPENT_FINAL = 1300751,
    SPELL_RAGE_OF_THE_SHACKLED      = 1286860, // 6.5 s cast: Stage Two
    SPELL_NECROTIC_VAPORS           = 1286834, // Ula'tek's own aura: raid damage every second, times its stacks
    SPELL_NECROTIC_VAPORS_DAMAGE    = 1286835,
    SPELL_CAUSTIC_WAVES_DAMAGE      = 1292403, // a wave reaches a player: impact and a stacking damage over time
    // Ula'tek, Stage Three
    SPELL_SERPENTS_BITE             = 1295905, // 5 s cast
    SPELL_SERPENTS_BITE_STRIKE      = 1295838, // the players Ula'tek bites
    SPELL_SERPENTS_BITE_VENOM       = 1293146, // the venom that sprays the raid after the bite
    SPELL_CAUSTIC_WAVES_ASCENSION   = 1292211, // 4.5 s cast
    SPELL_CIRCLING_PREY             = 1315341, // 8 s cast
    SPELL_CIRCLING_PREY_IMPACT      = 1301510, // where Ula'tek lands: 13 yd, a lesser hit on the whole raid
    SPELL_ULATEK_SUBMERGE           = 1301512, // 2.4 s cast
    // Gore Rattle
    SPELL_SPECTRAL_COILS            = 1308927,
    SPELL_SPECTRAL_COIL_CAST        = 1299010, // the Spectral Coil's own cast
    SPELL_SPECTRAL_COIL_IMPACT      = 1287265, // raid damage, less for each player within 10 yd of the Spectral Coil
    SPELL_MEPHITIC_THRASH           = 1296301, // 4 s cast
    SPELL_RATTLER_SLAM              = 1299206,
    // Stage Two and Three adds
    SPELL_HATCHING_DOOM             = 1306862, // the Doomscale Egg: a Doomscale Warden hatches
    SPELL_SHADOW_MOLT               = 1301213, // Doomscale Warden, 3 s cast
    SPELL_WRITHING_GESTATION_WARDEN = 1302950, // Doomscale Warden, 3 s cast at a Blightscale Clutch
    SPELL_MALICE                    = 1290779, // Doomscale Warden, 2.5 s cast
    SPELL_GRASPING_FANGS            = 1301117, // Doomscale Warden, 2 s cast
    SPELL_WRITHING_GESTATION        = 1290990, // the Blightscale Clutch's channel
    SPELL_ACIDIC_BURST              = 1301800, // Blightscale Viper, 2.5 s cast
    SPELL_WEAKENED_DOOMSCALE_CAST   = 1303410,
    SPELL_WEAKENED_DOOMSCALE_STRIKE = 1305650,
    SPELL_WEAKENED_DOOMSCALE_COLLAPSE = 1305709
};

uint32 DungeonEncounterOf(uint32 bossId)
{
    switch (bossId)
    {
        case DATA_NEKZALI: return 3470;
        case DATA_ENTOMBED_SENTINELS: return 3445;
        case DATA_LOST_EXPLORERS: return 3497;
        case DATA_VASHNIK: return 3455;
        case DATA_SSZORAK: return 3420;
        case DATA_TWIN_FANGS: return 3421;
        case DATA_COILED_ALTAR: return 3429;
        case DATA_ULATEK: return 3492;
        default: return 0;
    }
}

// One line per boss or add ability: caster, spell, target and the time since the encounter went IN_PROGRESS.
void LogAbility(Unit const* caster, uint32 bossId, uint32 spellId, Unit const* target, std::string_view note = {})
{
    InstanceScript const* instance = caster->GetInstanceScript();
    uint32 const elapsed = instance ? instance->GetData(DATA_ENCOUNTER_ELAPSED + bossId) : 0;
    SpellInfo const* info = sSpellMgr->GetSpellInfo(spellId, DIFFICULTY_NONE);
    TC_LOG_INFO("scripts.venomous_abyss", "The Venomous Abyss: [{} t={:.1f}s i{}] {} ({}) casts {} {} on {}{}{}", DungeonEncounterOf(bossId),
        elapsed / 1000.0f, caster->GetInstanceId(), caster->GetName(), caster->GetEntry(), spellId, info ? info->SpellName->Str[LOCALE_enUS] : "?",
        target ? target->GetName() : "none", note.empty() ? "" : " - ", note);
}

uint32 GetBossIdOf(uint32 entry)
{
    for (VenomousAbyssBoss const& boss : VenomousAbyssBosses)
        if (boss.Entry == entry)
            return boss.BossId;
    switch (entry)
    {
        case NPC_RESTLESS_AMANI:
        case NPC_ECHO_OF_JAWAE:
            return DATA_NEKZALI;
        case NPC_VENOM_COAGULATION:
            return DATA_ENTOMBED_SENTINELS;
        case NPC_MORZAHI:
        case NPC_HOJI:
        case NPC_CREEPY_STATUE:
        case NPC_BOUNCY_MUSHROOM:
        case NPC_USELESS_JUNK:
        case NPC_USELESS_JUNK_FISH:
            return DATA_LOST_EXPLORERS;
        case NPC_CLOTTING_VENOM:
        case NPC_CLOTTING_VENOM_LARGE:
        case NPC_BURNING_VENOM:
            return DATA_VASHNIK;
        case NPC_SPAWN_OF_VEXHUL:
            return DATA_TWIN_FANGS;
        case NPC_AXEGRINDER:
        case NPC_MANIFESTATION_OF_DREAD:
        case NPC_COALESCED_VENOM:
        case NPC_SOUL_FRAGMENT:
            return DATA_COILED_ALTAR;
        case NPC_SPECTRAL_COIL:
        case NPC_DOOMSCALE_EGG:
        case NPC_DOOMSCALE_WARDEN:
        case NPC_BLIGHTSCALE_CLUTCH:
        case NPC_BLIGHTSCALE_VIPER:
        case NPC_WEAKENED_DOOMSCALE:
            return DATA_ULATEK;
        default:
            return DATA_NEKZALI;
    }
}

CastSpellExtraArgs Triggered()
{
    return CastSpellExtraArgs(TRIGGERED_FULL_MASK);
}

// A line of an encounter's own (stage changes, adds): "[<DungeonEncounter> t=<s>s] <text>".
void LogEncounter(WorldObject const* source, uint32 bossId, std::string_view text)
{
    InstanceScript const* instance = source->GetInstanceScript();
    uint32 const elapsed = instance ? instance->GetData(DATA_ENCOUNTER_ELAPSED + bossId) : 0;
    TC_LOG_INFO("scripts.venomous_abyss", "The Venomous Abyss: [{} t={:.1f}s i{}] {}", DungeonEncounterOf(bossId), elapsed / 1000.0f,
        source->GetInstanceId(), text);
}

// One Eternal Venom (1290336) stack on `target` from the hit of `sourceSpell`. Every stack is Vexhul's aura: a Spawn of Vexhul
// casts it for its summoner, so all stacks share one aura and its ticks outlive the spawn. `asCast` true: `caster` casts
// Eternal Venom at the target (the combat log's cast); false: the source spell applies the stack itself, without a cast.
// The line names the source spell, whether the raid can avoid it and the stack count after the grant.
void GrantEternalVenom(Unit* caster, Unit* target, uint32 sourceSpell, bool avoidable, bool asCast)
{
    Unit* owner = caster;
    if (TempSummon const* summon = caster->ToTempSummon())
        if (Unit* summoner = summon->GetSummonerUnit())
            owner = summoner;

    CastSpellExtraArgs args = Triggered();
    args.SetOriginalCaster(owner->GetGUID());
    caster->CastSpell(target, SPELL_ETERNAL_VENOM, args);

    Aura const* venom = target->GetAura(SPELL_ETERNAL_VENOM, owner->GetGUID());
    SpellInfo const* source = sSpellMgr->GetSpellInfo(sourceSpell, DIFFICULTY_NONE);
    std::string const note = Trinity::StringFormat("source {} {}, {}, {} stack(s)", sourceSpell, source ? source->SpellName->Str[LOCALE_enUS] : "?",
        avoidable ? "avoidable" : "unavoidable", venom ? venom->GetStackAmount() : 0);
    if (asCast)
        LogAbility(caster, DATA_TWIN_FANGS, SPELL_ETERNAL_VENOM, target, note);
    else
        LogEncounter(caster, DATA_TWIN_FANGS, Trinity::StringFormat("{} ({}) applies {} Eternal Venom on {} - {}", caster->GetName(), caster->GetEntry(),
            uint32(SPELL_ETERNAL_VENOM), target->GetName(), note));
}

// A random living player within range, for the adds that keep no threat list.
Player* RandomPlayer(WorldObject const* source, float range)
{
    std::list<Player*> players;
    source->GetPlayerListInGrid(players, range);
    players.remove_if([](Player const* player) { return !player->IsAlive(); });
    return players.empty() ? nullptr : Trinity::Containers::SelectRandomContainerElement(players);
}

// A point on the floor within `radius` of `center`.
Position RandomFloorPoint(Unit const* reference, Position const& center, float minRadius, float radius)
{
    float const angle = frand(0.0f, 2.0f * float(M_PI));
    float const dist = frand(minRadius, radius);
    Position pos(center.GetPositionX() + dist * std::cos(angle), center.GetPositionY() + dist * std::sin(angle), center.GetPositionZ());
    reference->UpdateAllowedPositionZ(pos.GetPositionX(), pos.GetPositionY(), pos.m_positionZ);
    return pos;
}

// A point within `radius` of `center` at the height a player stands on there: the collision floor, unless that floor
// lies more than 5 yd under `center` (a venom pool's surface has no collision floor; its bed is 20 yd lower), where the
// point keeps `center`'s height.
Position RandomSurfacePoint(Unit const* reference, Position const& center, float minRadius, float radius)
{
    Position pos = RandomFloorPoint(reference, center, minRadius, radius);
    if (pos.GetPositionZ() < center.GetPositionZ() - 5.0f)
        pos.m_positionZ = center.GetPositionZ();
    return pos;
}

// The living players of the map.
std::vector<Player*> LivingPlayers(WorldObject const* source)
{
    std::vector<Player*> players;
    for (MapReference const& ref : source->GetMap()->GetPlayers())
        if (Player* player = ref.GetSource(); player && player->IsAlive())
            players.push_back(player);
    return players;
}

// Up to `count` distinct living players of the map in random order, `except` left out while others remain.
std::vector<Player*> RandomPlayers(WorldObject const* source, std::size_t count, Unit const* except = nullptr)
{
    std::vector<Player*> players = LivingPlayers(source);
    std::vector<Player*> others;
    for (Player* player : players)
        if (player != except)
            others.push_back(player);
    if (!others.empty())
        players = std::move(others);
    Trinity::Containers::RandomShuffle(players);
    if (players.size() > count)
        players.resize(count);
    return players;
}

// The living players within `range` of `source` inside the frontal arc (`arc` radians in all).
std::vector<Player*> PlayersInCone(Unit const* source, float range, float arc)
{
    std::vector<Player*> players;
    for (Player* player : LivingPlayers(source))
        if (source->GetExactDist2d(player) <= range && source->HasInArc(arc, player))
            players.push_back(player);
    return players;
}

// A stage change of a boss creature: "[<DungeonEncounter> t=<s>s] <name> (<entry>) stage <from> -> <to>".
void LogStage(Creature const* boss, uint32 bossId, char const* from, char const* to)
{
    LogEncounter(boss, bossId, Trinity::StringFormat("{} ({}) stage {} -> {}", boss->GetName(), boss->GetEntry(), from, to));
}
}

// A boss of The Venomous Abyss; its encounter is the VenomousAbyssBosses row of its entry. An encounter with several
// creatures engages them together and is DONE when every one of them is dead.
struct VenomousAbyssBossAI : public BossAI
{
    VenomousAbyssBossAI(Creature* creature) : BossAI(creature, GetBossIdOf(creature->GetEntry())) { }

    uint32 BossId() const { return GetBossIdOf(me->GetEntry()); }

    // A gated encounter does not start: the pull is logged and the boss evades.
    bool IsGated() const { return instance->GetData(DATA_ENCOUNTER_GATED + BossId()) != 0; }

    void JustEngagedWith(Unit* who) override
    {
        if (IsGated())
        {
            TC_LOG_INFO("scripts.venomous_abyss", "The Venomous Abyss: {} ({}) pull refused, encounter {} is gated (pulled by {})",
                me->GetName(), me->GetEntry(), BossId(), who ? who->GetName() : "?");
            EnterEvadeMode(EvadeReason::SequenceBreak);
            return;
        }

        TC_LOG_INFO("scripts.venomous_abyss", "The Venomous Abyss: {} ({}) engaged by {} ({}) at {:.1f} yd, instance {}",
            me->GetName(), me->GetEntry(), who ? who->GetName() : "?", who ? who->GetEntry() : 0,
            who ? me->GetExactDist(who) : 0.0f, me->GetInstanceId());

        BossAI::JustEngagedWith(who);

        for (VenomousAbyssBoss const& boss : VenomousAbyssBosses)
        {
            if (boss.BossId != BossId() || boss.Entry == me->GetEntry())
                continue;

            Creature* partner = instance->GetCreature(boss.Slot);
            if (partner && partner->IsAlive() && !partner->IsInCombat())
                DoZoneInCombat(partner);
        }
    }

    // A wipe resets the whole encounter: the partners still fighting evade with this creature, and the auras this
    // creature and its summons left on the players end with it. A damage over time tick of an evaded boss on a player
    // who survived the wipe would put the boss back in combat at once, before its health and stage are restored.
    void EnterEvadeMode(EvadeReason why) override
    {
        GuidUnorderedSet casters(summons.begin(), summons.end());
        casters.insert(me->GetGUID());
        BossAI::EnterEvadeMode(why);
        instance->SetData(DATA_REFRESH_GATE, BossId());
        RemoveEncounterAurasFromPlayers(casters);

        for (VenomousAbyssBoss const& boss : VenomousAbyssBosses)
        {
            if (boss.BossId != BossId() || boss.Entry == me->GetEntry())
                continue;

            Creature* partner = instance->GetCreature(boss.Slot);
            if (partner && partner->IsAlive() && partner->IsEngaged() && !partner->IsInEvadeMode() && partner->IsAIEnabled())
                partner->AI()->EnterEvadeMode(why);
        }
    }

    void RemoveEncounterAurasFromPlayers(GuidUnorderedSet const& casters) const
    {
        uint32 removed = 0;
        auto const fromEncounter = [&](AuraApplication const* aurApp)
        {
            if (!casters.contains(aurApp->GetBase()->GetCasterGUID()))
                return false;
            ++removed;
            return true;
        };
        for (MapReference const& ref : me->GetMap()->GetPlayers())
        {
            Player* player = ref.GetSource();
            player->RemoveAppliedAuras(fromEncounter);
            for (Unit* controlled : player->m_Controlled)
                controlled->RemoveAppliedAuras(fromEncounter);
        }
        TC_LOG_INFO("scripts.venomous_abyss", "The Venomous Abyss: [i{}] {} ({}) evades, reset to {:.1f}% health: {} aura(s) of it and its {} summon(s) removed from the players",
            me->GetInstanceId(), me->GetName(), me->GetEntry(), me->GetHealthPct(), removed, casters.size() - 1);
    }

    // The corpse loot each player of the map holds for this creature (generated before JustDied runs).
    void LogCorpseLoot() const
    {
        for (MapReference const& ref : me->GetMap()->GetPlayers())
        {
            Player const* player = ref.GetSource();
            Loot const* loot = me->GetLootForPlayer(player);
            if (!loot || loot->items.empty())
                continue;

            std::string items;
            for (LootItem const& item : loot->items)
                items += Trinity::StringFormat("{} ", item.itemid);
            TC_LOG_INFO("scripts.venomous_abyss", "The Venomous Abyss: {} ({}) corpse loot for {}: {}", me->GetName(), me->GetEntry(), player->GetName(), items);
        }
    }

    void JustDied(Unit* /*killer*/) override
    {
        LogCorpseLoot();
        events.Reset();
        if (!summons.empty())
            TC_LOG_INFO("scripts.venomous_abyss", "The Venomous Abyss: {} ({}) dies, {} summon(s) despawned", me->GetName(), me->GetEntry(), summons.size());
        summons.DespawnAll();
        scheduler.CancelAll();

        // Ula'tek's death is the kill: Gore Rattle only leaves with her and never completes the encounter alone.
        if (BossId() == DATA_ULATEK)
        {
            if (me->GetEntry() == BOSS_GORE_RATTLE)
                return;
            if (Creature* gore = instance->GetCreature(DATA_CREATURE_GORE_RATTLE); gore && gore->IsAlive())
            {
                TC_LOG_INFO("scripts.venomous_abyss", "The Venomous Abyss: [3492 t={:.1f}s] Gore Rattle (259555) despawns with Ula'tek",
                    instance->GetData(DATA_ENCOUNTER_ELAPSED + DATA_ULATEK) / 1000.0f);
                gore->DespawnOrUnsummon();
            }
            instance->SetBossState(BossId(), DONE);
            return;
        }

        for (VenomousAbyssBoss const& boss : VenomousAbyssBosses)
        {
            if (boss.BossId != BossId() || boss.Entry == me->GetEntry())
                continue;

            Creature* partner = instance->GetCreature(boss.Slot);
            if (partner && partner->IsAlive())
                return;
        }

        instance->SetBossState(BossId(), DONE);
    }

    // Ula'tek is diving (Stage Two): the shared health pool takes no damage.
    virtual bool IsDormant() const { return false; }

    // The other creature of the shared health pool (Ula'tek for Gore Rattle, Gore Rattle for Ula'tek).
    Creature* HealthPartner() const
    {
        return instance->GetCreature(me->GetEntry() == BOSS_ULATEK ? DATA_CREATURE_GORE_RATTLE : DATA_CREATURE_ULATEK);
    }

    static VenomousAbyssBossAI* PoolAI(Creature* creature)
    {
        return creature && creature->IsAIEnabled() ? dynamic_cast<VenomousAbyssBossAI*>(creature->AI()) : nullptr;
    }

    // True while either creature of the pool is dormant: the damage is dropped and the pool stays equal.
    bool SharedPoolDormant() const
    {
        if (IsDormant())
            return true;
        VenomousAbyssBossAI const* partnerAI = PoolAI(HealthPartner());
        return partnerAI && partnerAI->IsDormant();
    }

    // Neither creature of the shared health pool regenerates: the core heals a raid boss that cannot reach its victim by a
    // third of its maximum health every 2 s (Creature.RegenHPCannotReachTargetInRaid), which refills one creature of the
    // pool while the other keeps its health. Without regeneration nothing refills a summoned creature out of combat
    // (SetSpawnHealth applies only to a database spawn), so the reset after a wipe sets full health itself.
    void KeepPoolFromRegenerating()
    {
        me->SetRegenerateHealth(false);
        me->SetFullHealth();
    }

    // Ula'tek and Gore Rattle share one health pool: the damage one takes is dealt to the other in proportion to its
    // maximum health. The receiving creature marks the forwarded damage so it does not bounce back; the mark belongs
    // to the creature, as the instance maps update on several threads.
    void ShareHealthWithPartner(Unit* attacker, uint32& damage)
    {
        if (_receivingSharedDamage)
            return;
        if (damage && SharedPoolDormant())
        {
            if (!_dormantDamageLogged)
            {
                _dormantDamageLogged = true;
                TC_LOG_INFO("scripts.venomous_abyss", "The Venomous Abyss: [3492 t={:.1f}s] shared health: {} ({}) takes no damage, Ula'tek is dormant ({} dropped, {:.1f}% health)",
                    instance->GetData(DATA_ENCOUNTER_ELAPSED + DATA_ULATEK) / 1000.0f, me->GetName(), me->GetEntry(), damage, me->GetHealthPct());
            }
            damage = 0;
            return;
        }
        _dormantDamageLogged = false;
        if (!damage)
            return;
        Creature* partner = HealthPartner();
        if (!partner || !partner->IsAlive())
            return;
        uint32 const forwarded = uint32(std::min<uint64>(uint64(damage) * partner->GetMaxHealth() / std::max<uint64>(me->GetMaxHealth(), 1),
            partner->GetHealth()));
        DealForwardedDamage(attacker, partner, forwarded);
        TC_LOG_INFO("scripts.venomous_abyss", "The Venomous Abyss: [3492 t={:.1f}s] shared health: {} ({}) takes {} -> {:.1f}% health, {} ({}) {:.1f}% health",
            instance->GetData(DATA_ENCOUNTER_ELAPSED + DATA_ULATEK) / 1000.0f, me->GetName(), me->GetEntry(), damage,
            me->GetHealthPct(), partner->GetName(), partner->GetEntry(), partner->GetHealthPct());
    }

    // True while this creature takes damage another creature of its encounter forwards to it.
    bool ReceivingSharedDamage() const { return _receivingSharedDamage; }

    // Deals `amount` to `partner` as damage forwarded from this creature: the partner does not forward it back, and the
    // encounter report does not count it as the attacker's damage a second time.
    static void DealForwardedDamage(Unit* attacker, Creature* partner, uint32 amount)
    {
        VenomousAbyssBossAI* partnerAI = PoolAI(partner);
        if (partnerAI)
            partnerAI->_receivingSharedDamage = true;
        {
            BotEncounterReport::ForwardedDamageScope forwarding;
            Unit::DealDamage(attacker, partner, amount, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
        }
        if (partnerAI)
            partnerAI->_receivingSharedDamage = false;
    }

    void Cast(uint32 spellId, Unit* target, bool triggered, std::string_view note = {})
    {
        LogAbility(me, BossId(), spellId, target, note);
        me->CastSpell(target ? target : me, spellId, triggered ? Triggered() : CastSpellExtraArgs());
    }

    void CastAt(uint32 spellId, Position const& pos, std::string_view note = {})
    {
        LogAbility(me, BossId(), spellId, nullptr, note);
        me->CastSpell(pos, spellId, Triggered());
    }

    // An event with a cast time waits for the boss's own cast in progress instead of interrupting it; a triggered
    // channel (Essence Rend's line 1287427) does not hold the timeline.
    bool DelayWhileCasting(uint32 eventId)
    {
        Spell const* current = me->GetCurrentSpell(CURRENT_GENERIC_SPELL);
        if (!current || current->IsTriggered())
            return false;
        TC_LOG_DEBUG("scripts.venomous_abyss", "The Venomous Abyss: {} event {} waits for the cast of {}", me->GetName(), eventId,
            current->GetSpellInfo()->Id);
        events.Repeat(500ms); // the executed event again, with its group
        return true;
    }

private:
    bool _receivingSharedDamage = false;
    bool _dormantDamageLogged = false;
};

// The melee-only bosses (the encounters that have no script of their own yet).
struct boss_the_venomous_abyss : public VenomousAbyssBossAI
{
    boss_the_venomous_abyss(Creature* creature) : VenomousAbyssBossAI(creature) { }
};

enum NekzaliActions : int32
{
    ACTION_NEKZALI_HUNGERING_PYRE = 1,  // an Echo of Jawae begins its Hungering Pyre
    ACTION_NEKZALI_RITE_IGNITION,       // a Soulcoil Ignition tick
    ACTION_NEKZALI_RITE_AMANI,          // a Restless Amani reached the Soulcoil Well
    ACTION_NEKZALI_RITE_INVOKE,         // an Invoke completed
    ACTION_NEKZALI_ANGUISHED_ECHOES,    // unused: Anguished Echoes are scheduled by the boss
    ACTION_ECHO_TETHER = 10,            // an Echo of Jawae tethers Nek'zali
    ACTION_ECHO_DORMANT = 12,           // an Echo of Jawae waits, not attackable, until the Echo before it dies
    ACTION_LATENT_CULTIST_STEP = 11     // Entwined Step: a Latent Cultist moves to its new place round the well
};

enum TwinFangsData : uint32
{
    DATA_SPIT_ORDER = 1                 // a Spawn of Vexhul's place in its Venomous Emergence (0-2): when its first spit starts
};

// The Latent Cultists' spirits circle the Soulcoil Well clockwise (seen from above) at 4.5 degrees a second, each on the
// circle it rose on: the rate a retail raid finder kill's video shows, a spirit 15 yd from the well covering 5 yd in 4 s.
constexpr float LatentCultistOrbitRadPerSec = 4.5f * float(M_PI) / 180.0f;

// The Profaned Sarcophagi (261542) lie three to a wall on the low candle shelf of the arena's four diagonal walls, about
// 55 yd from the well. A wave of six Restless Amani draws six of the Warcraft Logs rise points below from one side of the
// well, two for each of its three rises; the sarcophagus nearest each point glows, and its Amani rise on the arena floor
// at the foot of the shelf in front of it. The search for the sarcophagi is centred on Nek'zali, whom the tanks move off
// the well.
constexpr float NekzaliSarcophagusSearchRange = 120.0f;
constexpr float NekzaliRiseBeforeSarcophagus = 4.0f; // a rise is this far from its sarcophagus, toward the well
constexpr uint32 NekzaliAmaniPerRise = 2;
constexpr float NekzaliPrePullRangeYd = 90.0f;     // a player this near her starts her taunts
constexpr uint32 NekzaliAmaniRises = 3;

// Restless Amani positions (x, y and the ground's z) and their counts in 12 Warcraft Logs raid finder kills (90 rises,
// 50 of them on the outer ring 71-77 yd out): a point is chosen with this weight among those of its wave's side and
// names the sarcophagus nearest it.
struct NekzaliRiseCount { float X, Y, Z; uint32 Rises; bool Outer; };
NekzaliRiseCount const NekzaliAmaniRiseCounts[] =
{
    { 158.43f, -25.60f, 522.51f, 7, false }, { 163.50f, -32.00f, 522.78f, 8, false }, { 178.76f, -44.99f, 523.56f, 4, false },
    { 232.51f, -46.26f, 523.30f, 6, false }, { 238.62f, -41.28f, 522.75f, 6, false }, { 158.44f, 25.52f, 522.42f, 2, false },
    { 163.60f, 32.46f, 522.76f, 1, false }, { 178.73f, 45.16f, 523.12f, 1, false }, { 231.95f, 46.41f, 522.78f, 2, false },
    { 238.51f, 41.50f, 522.71f, 3, false },
    { 149.18f, -49.46f, 532.66f, 6, true }, { 196.58f, -74.79f, 532.60f, 6, true }, { 214.59f, -75.27f, 532.69f, 4, true },
    { 222.53f, -75.34f, 532.69f, 6, true }, { 247.14f, -63.02f, 532.68f, 7, true }, { 148.96f, 49.45f, 532.66f, 2, true },
    { 198.34f, 70.81f, 529.97f, 4, true }, { 213.49f, 70.81f, 529.97f, 3, true }, { 219.17f, 69.98f, 529.97f, 5, true },
    { 244.62f, 60.48f, 529.97f, 4, true }, { 141.88f, 43.80f, 532.66f, 3, true },
};

// A Restless Amani that stands this far above the well is on a ledge: it walks to the ledge's edge on the line to the
// well, drops to the arena floor, then walks the navigation mesh to the well.
constexpr float NekzaliOuterLedgeAboveWell = 4.0f;
constexpr float NekzaliLedgeProbeStep = 0.5f;
constexpr float NekzaliLedgeProbeRange = 30.0f;
constexpr float NekzaliLedgeDropMin = 4.0f;       // the ground falls this far ...
constexpr float NekzaliLedgeDropWindow = 4.0f;    // ... within this many yards past the ledge's edge
constexpr float NekzaliLedgeFallStep = 0.3f;      // a sample this much below the one before starts the fall
constexpr float NekzaliLedgeLevelStep = 0.2f;     // a floor sample this level with the next ends it
constexpr float NekzaliLedgeEdgeBackoff = 0.5f;   // the drop starts this far back from the edge
constexpr float NekzaliLedgeLandingPast = 1.0f;   // the landing is this far past the foot of the slope
constexpr float NekzaliAmaniAtWell = 10.0f;       // a walk to the well that ends farther out stopped short
// The flat floor round the well: the guide's arena disc for Nek'zali (bot_encounter_arena), where the raid meets a
// Restless Amani; the navigation mesh's floor ends 48-54 yd from the well, where the slopes to the ledges start.
constexpr float NekzaliArenaFloorYd = 50.0f;
constexpr float NekzaliRiseLift = 1.5f;           // a rise's summon point is this far above its ground
constexpr float NekzaliLandingReach = 2.0f;       // a drop that ends farther from its landing is made again ...
constexpr uint32 NekzaliDropTries = 3;            // ... at most this many times
constexpr float NekzaliLedgeDropSpeed = 8.0f;

// The Echoes of Jawae (x, y offset from the well's axis): on the outer floor on both sides of the well.
Position const NekzaliEchoPoints[] = { { 206.8f, 49.2f }, { 207.0f, -49.3f } };

// Nek'zali and her Echoes of Jawae take no crowd control: an area stun aimed at a Restless Amani beside her would
// break her Possession Barrage, Hungering Pyre or Soul Transfer.
void ApplyNekzaliCrowdControlImmunity(Creature* creature)
{
    for (Mechanics mechanic : { MECHANIC_CHARM, MECHANIC_DISORIENTED, MECHANIC_DISTRACT, MECHANIC_FEAR, MECHANIC_GRIP, MECHANIC_ROOT,
        MECHANIC_SILENCE, MECHANIC_SLEEP, MECHANIC_SNARE, MECHANIC_STUN, MECHANIC_FREEZE, MECHANIC_KNOCKOUT, MECHANIC_POLYMORPH,
        MECHANIC_BANISH, MECHANIC_SHACKLE, MECHANIC_HORROR, MECHANIC_SAPPED, MECHANIC_INTERRUPT })
        creature->ApplySpellImmune(0, IMMUNITY_MECHANIC, mechanic, true);
}

// 259927 - Nek'zali the Soulcoiler (DungeonEncounter 3470), Normal abilities.
// Stage One until 50% health; the Intermission (Ritual of Awakening) lasts while an Echo of Jawae lives; Stage Two
// (Uncoiling) until death. Every Soulcoil Rite gives her 5% energy; at full energy she takes Uncoiled Rage.
// Nek'zali's timers: the script's schedule and the pull timeline it declares to the bots read the same values.
namespace NekzaliTimers
{
    // Stage One, from the pull.
    constexpr Milliseconds IgnitionPrecastCast = 3s;
    // Soulcoil Ignition to Soulcoil Ignition (cast start to cast start): 72.8 s, then 71.9 s.
    constexpr Milliseconds IgnitionFirstRepeat = 72800ms;
    constexpr Milliseconds IgnitionRepeat = 71900ms;
    constexpr Milliseconds EssenceRendFirst = 15s;
    constexpr Milliseconds EssenceRendRepeat = 40s;
    constexpr Milliseconds BarrageFirst = 28s;
    constexpr Milliseconds BarrageRepeat = 36s;
    constexpr Milliseconds AmaniFirst = 40s;
    constexpr Milliseconds AmaniRepeat = 68500ms;
    // The Intermission, from the Ritual of Awakening's cast start.
    constexpr Milliseconds RitualChannel = 1500ms;
    constexpr Milliseconds SoulTransfer = 12000ms;
    constexpr Milliseconds Tether = 23000ms;
    constexpr Milliseconds IntermissionAmani = 49200ms;
    // The second Echo wakes and begins its Soul Transfer 1 s after the first one dies. SecondEcho is only the pull
    // timeline's projection of that moment from the Echoes' summon.
    constexpr Milliseconds SecondEchoAfterFirstDeath = 1s;
    constexpr Milliseconds SecondEcho = 34600ms;
    constexpr Milliseconds EchoPyre = 18s;               // an Echo's Hungering Pyre from its Soul Transfer's start
    // Stage Two, from the Uncoiling.
    constexpr Milliseconds UncoilingEnergyFirst = 8s;
    // The overflowing well's first raid damage lands 3.3 s into Stage Two: its 850 ms periodic aura starts 2.45 s in.
    constexpr Milliseconds UncoilingOverflow = 2450ms;
    constexpr Milliseconds InvokeFirst = 13s;
    constexpr Milliseconds InvokeRepeatOdd = 48s;        // after the first, third, ... Invoke
    constexpr Milliseconds InvokeRepeatEven = 32s;
    constexpr Milliseconds AmaniTwoFirst = 22500ms;
    constexpr Milliseconds AmaniTwoRepeat = 40000ms;
    constexpr Milliseconds BarrageTwoFirst = 45s;
    constexpr Milliseconds BarrageTwoRepeatOdd = 28s;
    constexpr Milliseconds BarrageTwoRepeatEven = 52s;
    constexpr Milliseconds EssenceRendTwoFirst = 54500ms;
    constexpr Milliseconds EssenceRendTwoRepeat = 80s;
    // The phase lengths the bot plan projects before a phase's end is seen: Stage One ends at 50% health, the
    // Intermission when both Echoes of Jawae die, Stage Two at the kill.
    constexpr Milliseconds StageOneExpected = 45s;
    constexpr Milliseconds IntermissionExpected = 65s;
    constexpr Milliseconds StageTwoExpected = 45s;
}

struct boss_nekzali_the_soulcoiler : public VenomousAbyssBossAI, public ScriptedPullTimeline
{
    boss_nekzali_the_soulcoiler(Creature* creature) : VenomousAbyssBossAI(creature) { }

    enum Stage : uint8
    {
        STAGE_ONE = 1,
        STAGE_INTERMISSION,
        STAGE_TWO
    };

    enum Events : uint32
    {
        EVENT_IGNITION_PRECAST = 1,
        EVENT_IGNITION,
        EVENT_ESSENCE_REND,
        EVENT_POSSESSION_BARRAGE,
        EVENT_RESTLESS_AMANI,
        EVENT_AMANI_RISE,
        EVENT_RITUAL_CHANNEL,
        EVENT_SOUL_TRANSFER,
        EVENT_SECOND_ECHO,
        EVENT_INVOKE,
        EVENT_ESSENCE_REND_DEBUFF,
        EVENT_TETHER,
        EVENT_UNCOILING_ENERGY,
        EVENT_INTERMISSION_AMANI,
        EVENT_JAWAE_ANSWER,
        EVENT_UNCOILING_TALK,
        EVENT_STAGE_TWO_AMANI_TALK,
        EVENT_UNCOILING_OVERFLOW,
        EVENT_ANGUISHED_ECHO
    };

    static constexpr uint32 EchoCount = 2;
    // Anguished Echoes: single missiles (4 s flight) at random moments of a window. Soulcoil Ignition launches ten over
    // the 9.6 s from its aura (landing 7.0-16.6 s into the pull), Uncoiling six over the 2.1 s from 5.1 s into Stage
    // Two, after its channel (landing 9.1-11.2 s in): the hit times of 8 raid finder kills.
    static constexpr uint32 IgnitionEchoes = 10;
    static constexpr Milliseconds IgnitionEchoWindow = 9600ms;
    static constexpr uint32 UncoilingEchoes = 6;
    static constexpr Milliseconds UncoilingEchoStart = 5100ms;
    static constexpr Milliseconds UncoilingEchoWindow = 2100ms;

    void ScheduleAnguishedEchoes(uint32 count, Milliseconds start, Milliseconds window)
    {
        for (uint32 i = 0; i < count; ++i)
            events.ScheduleEvent(EVENT_ANGUISHED_ECHO, start + Milliseconds(urand(0, uint32(window.count()))));
    }
    static constexpr int32 MaxEnergy = 100;

    void Reset() override
    {
        _Reset();
        // A wipe restores her at once: she regenerates out of combat, but a pull before the refill would start at the
        // health the wipe left.
        me->SetFullHealth();
        _stage = STAGE_ONE;
        _stageTwoAmaniSaid = false;
        _coilsSaid = false;
        _amaniSaid = false;
        _ignitionCount = 0;
        _amaniWave = 0;
        _invokeCount = 0;
        _barrageCount = 0;
        _riteCount = 0;
        _energyStep = 0;
        _rites.clear();
        _echoes.clear();
        _rended.clear();
        DimSarcophagi();
        me->SetReactState(REACT_AGGRESSIVE);
        me->SetControlled(false, UNIT_STATE_ROOT);
        // Her energy is the Soulcoil Rite count: it does not regenerate.
        ApplyNekzaliCrowdControlImmunity(me);
        me->SetPowerType(POWER_ENERGY);
        me->SetMaxPower(POWER_ENERGY, MaxEnergy);
        me->SetPower(POWER_ENERGY, 0);
        me->RemoveUnitFlag2(UNIT_FLAG2_REGENERATE_POWER);
    }

    void JustEngagedWith(Unit* who) override
    {
        VenomousAbyssBossAI::JustEngagedWith(who);
        me->SetPower(POWER_ENERGY, 0);
        me->CastSpell(me, SPELL_HOLLOWING_STRIKES_PASSIVE, Triggered());
        me->CastSpell(me, SPELL_SOULCOIL_RITE_PASSIVE, Triggered());
        CastAt(SPELL_SOULCOIL_WELL, WellPosition(), "the Soulcoil Well opens");
        LogStage(STAGE_ONE, me->GetHealthPct());
        _prePullDone = true;
        Play(CONVERSATION_NEKZALI_PULL, 92673);

        events.ScheduleEvent(EVENT_IGNITION_PRECAST, 0ms);
        events.ScheduleEvent(EVENT_ESSENCE_REND, NekzaliTimers::EssenceRendFirst);
        events.ScheduleEvent(EVENT_POSSESSION_BARRAGE, NekzaliTimers::BarrageFirst);
        events.ScheduleEvent(EVENT_RESTLESS_AMANI, NekzaliTimers::AmaniFirst);
    }

    // The whole encounter from the timers above: each phase's casts from the phase's start, with the boss's and the
    // Echoes of Jawae's own repeat intervals.
    void GetPullTimeline(std::vector<PlannedPhase>& phases, std::vector<PlannedCast>& casts) const override
    {
        using namespace NekzaliTimers;
        phases.push_back({ STAGE_ONE, "Stage One", PhaseStart::Pull, 0.0f, StageOneExpected, { BOSS_NEKZALI, NPC_RESTLESS_AMANI } });
        phases.push_back({ STAGE_INTERMISSION, "Intermission", PhaseStart::HealthPct, 50.0f, IntermissionExpected,
            { NPC_ECHO_OF_JAWAE, NPC_RESTLESS_AMANI, BOSS_NEKZALI } });
        phases.push_back({ STAGE_TWO, "Stage Two", PhaseStart::AfterPrevious, 0.0f, StageTwoExpected, { BOSS_NEKZALI, NPC_RESTLESS_AMANI } });

        casts.push_back({ STAGE_ONE, SPELL_SOULCOIL_IGNITION_PRECAST, 0, 0ms, { IgnitionFirstRepeat, IgnitionRepeat } });
        casts.push_back({ STAGE_ONE, SPELL_SOULCOIL_IGNITION, 0, IgnitionPrecastCast, { IgnitionFirstRepeat, IgnitionRepeat } });
        casts.push_back({ STAGE_ONE, SPELL_ESSENCE_REND, 0, EssenceRendFirst, { EssenceRendRepeat } });
        casts.push_back({ STAGE_ONE, SPELL_POSSESSION_BARRAGE, 0, BarrageFirst, { BarrageRepeat } });
        casts.push_back({ STAGE_ONE, SPELL_POSSESSION_BARRAGE_CAST, 0, BarrageFirst, { BarrageRepeat } });
        casts.push_back({ STAGE_ONE, SPELL_RESTLESS_AMANI, 0, AmaniFirst, { AmaniRepeat } });

        casts.push_back({ STAGE_INTERMISSION, SPELL_RITUAL_OF_AWAKENING, 0, 0ms, {} });
        casts.push_back({ STAGE_INTERMISSION, SPELL_SOUL_TRANSFER, NPC_ECHO_OF_JAWAE, SoulTransfer, {} });
        casts.push_back({ STAGE_INTERMISSION, SPELL_HUNGERING_PYRE_CAST, NPC_ECHO_OF_JAWAE, SoulTransfer + EchoPyre, {} });
        casts.push_back({ STAGE_INTERMISSION, SPELL_SOUL_TRANSFER, NPC_ECHO_OF_JAWAE, SoulTransfer + SecondEcho, {} });
        casts.push_back({ STAGE_INTERMISSION, SPELL_HUNGERING_PYRE_CAST, NPC_ECHO_OF_JAWAE, SoulTransfer + SecondEcho + EchoPyre, {} });
        casts.push_back({ STAGE_INTERMISSION, SPELL_RESTLESS_AMANI, 0, IntermissionAmani, {} });

        casts.push_back({ STAGE_TWO, SPELL_UNCOILING, 0, 0ms, {} });
        casts.push_back({ STAGE_TWO, SPELL_INVOKE, 0, InvokeFirst, { InvokeRepeatOdd, InvokeRepeatEven } });
        casts.push_back({ STAGE_TWO, SPELL_RESTLESS_AMANI, 0, AmaniTwoFirst, { AmaniTwoRepeat } });
        casts.push_back({ STAGE_TWO, SPELL_POSSESSION_BARRAGE, 0, BarrageTwoFirst, { BarrageTwoRepeatOdd, BarrageTwoRepeatEven } });
        casts.push_back({ STAGE_TWO, SPELL_POSSESSION_BARRAGE_CAST, 0, BarrageTwoFirst, { BarrageTwoRepeatOdd, BarrageTwoRepeatEven } });
        casts.push_back({ STAGE_TWO, SPELL_ESSENCE_REND, 0, EssenceRendTwoFirst, { EssenceRendTwoRepeat } });
    }

    uint8 CurrentPullPhase() const override { return me->IsEngaged() ? _stage : 0; }

    static char const* StageName(uint8 stage)
    {
        switch (stage)
        {
            case STAGE_ONE: return "Stage One";
            case STAGE_INTERMISSION: return "Intermission";
            case STAGE_TWO: return "Stage Two";
            default: return "?";
        }
    }

    void LogStage(uint8 stage, float healthPct)
    {
        TC_LOG_INFO("scripts.venomous_abyss", "The Venomous Abyss: [3470 t={:.1f}s i{}] {} ({}) stage {} -> {} at {:.1f}% health, energy {}",
            instance->GetData(DATA_ENCOUNTER_ELAPSED + DATA_NEKZALI) / 1000.0f, me->GetInstanceId(), me->GetName(), me->GetEntry(),
            _stage == stage ? "pull" : StageName(_stage), StageName(stage), healthPct, me->GetPower(POWER_ENERGY));
        BotEncounterReport::Note(me->GetMap(), "stage", double(me->GetPower(POWER_ENERGY)), Trinity::StringFormat("{} -> {} at {:.1f}% health, energy {}",
            _stage == stage ? "pull" : StageName(_stage), StageName(stage), healthPct, me->GetPower(POWER_ENERGY)));
        _stage = stage;
    }

    // A Soulcoil Rite: raid damage with a stacking damage over time (1288772) and 5% energy (1288773).
    void Rite(std::string const& source)
    {
        if (!me->IsAlive() || !me->IsEngaged())
            return;
        int32 const before = me->GetPower(POWER_ENERGY);
        me->CastSpell(me->GetPosition(), SPELL_SOULCOIL_RITE, Triggered());
        me->CastSpell(me, SPELL_SOULCOIL_RITE_ENERGY, Triggered());
        ++_riteCount;
        uint32 const fromSource = ++_rites[source];
        LogEncounter(me, DATA_NEKZALI, Trinity::StringFormat("{} ({}) Soulcoil Rite {} from {} ({} from it), energy {} -> {}",
            me->GetName(), me->GetEntry(), _riteCount, source, fromSource, before, me->GetPower(POWER_ENERGY)));
        BotEncounterReport::Note(me->GetMap(), "rite", double(me->GetPower(POWER_ENERGY)), Trinity::StringFormat("{} in {}, energy {} -> {}",
            source, StageName(_stage), before, me->GetPower(POWER_ENERGY)));
        CheckUncoiledRage();
    }

    void CheckUncoiledRage()
    {
        if (me->GetPower(POWER_ENERGY) < MaxEnergy || me->HasAura(SPELL_UNCOILED_RAGE))
            return;
        BotEncounterReport::Note(me->GetMap(), "uncoiled_rage", double(me->GetPower(POWER_ENERGY)), StageName(_stage));
        Cast(SPELL_UNCOILED_RAGE, me, true, "full energy");
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        if (_stage == STAGE_ONE && me->HealthBelowPctDamaged(50, damage))
            StartIntermission(me->GetHealth() > damage ? 100.0f * (me->GetHealth() - damage) / me->GetMaxHealth() : 0.0f);
        else if (_stage == STAGE_INTERMISSION)
        {
            // Tether of Awakening: the Echoes of Jawae protect her until they die. Until it holds she keeps taking
            // damage, never below 10% health while the Echoes still have to die.
            if (me->HasAura(SPELL_TETHER_OF_AWAKENING))
                damage = 0;
            else if (me->HealthBelowPctDamaged(10, damage))
            {
                uint64 const floor = me->CountPctFromMaxHealth(10);
                damage = me->GetHealth() > floor ? uint32(me->GetHealth() - floor) : 0;
            }
        }
    }

    void StartIntermission(float healthPct)
    {
        LogStage(STAGE_INTERMISSION, healthPct);
        // The Restless Amani already rising keep rising; every other Stage One timer stops.
        for (uint32 eventId : { EVENT_IGNITION_PRECAST, EVENT_IGNITION, EVENT_ESSENCE_REND, EVENT_POSSESSION_BARRAGE, EVENT_RESTLESS_AMANI,
            EVENT_ESSENCE_REND_DEBUFF })
            events.CancelEvent(eventId);
        _rended.clear();
        me->InterruptNonMeleeSpells(false);
        Cast(SPELL_RITUAL_OF_AWAKENING, me, false);
        // The Echoes of Jawae come 10.5 s and the Tether 21.5 s after the Ritual's 1.5 s cast completes.
        events.ScheduleEvent(EVENT_RITUAL_CHANNEL, NekzaliTimers::RitualChannel);
        events.ScheduleEvent(EVENT_SOUL_TRANSFER, NekzaliTimers::SoulTransfer);
        events.ScheduleEvent(EVENT_TETHER, NekzaliTimers::Tether);
        // The Intermission's Restless Amani rise 59.2 s into the Ritual, only while both Echoes of Jawae still live 49.2 s
        // into it.
        events.ScheduleEvent(EVENT_INTERMISSION_AMANI, NekzaliTimers::IntermissionAmani);
    }

    void RemoveTethers()
    {
        me->RemoveAurasDueToSpell(SPELL_RITUAL_OF_AWAKENING_AURA);
        me->RemoveAurasDueToSpell(SPELL_TETHER_OF_AWAKENING);
        me->RemoveAurasDueToSpell(SPELL_TETHER_BEAM_FIRST);
        me->RemoveAurasDueToSpell(SPELL_TETHER_BEAM_SECOND);
    }

    void StartStageTwo()
    {
        LogStage(STAGE_TWO, me->GetHealthPct());
        events.Reset();
        Play(CONVERSATION_NEKZALI_STAGE_TWO, 92968);
        events.ScheduleEvent(EVENT_UNCOILING_TALK, 8s);
        RemoveTethers();
        me->SetControlled(false, UNIT_STATE_ROOT);
        me->SetReactState(REACT_AGGRESSIVE);
        Cast(SPELL_UNCOILING_EVENT, me, true);
        // Uncoiling is a 5 s channel that starts with the stage: the spell's 5 s cast time is not cast first.
        LogAbility(me, DATA_NEKZALI, SPELL_UNCOILING, me);
        me->CastSpell(me, SPELL_UNCOILING, CastSpellExtraArgs(TRIGGERED_IGNORE_CAST_TIME));
        if (Unit* victim = SelectTarget(SelectTargetMethod::MaxThreat, 0))
            AttackStart(victim);

        // Uncoiling empties her energy; it then fills 4 every 9 s.
        int32 const before = me->GetPower(POWER_ENERGY);
        me->SetPower(POWER_ENERGY, 0);
        me->CastSpell(me, SPELL_UNCOILING_ENERGY, Triggered());
        LogEncounter(me, DATA_NEKZALI, Trinity::StringFormat("{} ({}) Uncoiling: energy {} -> 0", me->GetName(), me->GetEntry(), before));
        _energyStep = 0;

        _barrageCount = 0;
        _invokeCount = 0;
        events.ScheduleEvent(EVENT_UNCOILING_ENERGY, NekzaliTimers::UncoilingEnergyFirst);
        events.ScheduleEvent(EVENT_UNCOILING_OVERFLOW, NekzaliTimers::UncoilingOverflow);
        ScheduleAnguishedEchoes(UncoilingEchoes, UncoilingEchoStart, UncoilingEchoWindow);
        events.ScheduleEvent(EVENT_INVOKE, NekzaliTimers::InvokeFirst);
        events.ScheduleEvent(EVENT_RESTLESS_AMANI, NekzaliTimers::AmaniTwoFirst);
        events.ScheduleEvent(EVENT_POSSESSION_BARRAGE, NekzaliTimers::BarrageTwoFirst);
        events.ScheduleEvent(EVENT_ESSENCE_REND, NekzaliTimers::EssenceRendTwoFirst);
    }

    void JustDied(Unit* killer) override
    {
        SayLine(3);
        DimSarcophagi();
        VenomousAbyssBossAI::JustDied(killer);
    }

    void JustSummoned(Creature* summon) override
    {
        // An Essence Rend link stalker despawns with its link.
        if (summon->GetEntry() == NPC_ESSENCE_REND_LINK)
            return;
        // A Latent Cultist's spirit takes no part in the fight: it carries her area (1289985 cast by her, so the area
        // strikes as hers) round the well.
        if (summon->GetEntry() == NPC_LATENT_CULTIST)
        {
            summons.Summon(summon);
            me->AddAura(SPELL_LATENT_CULTIST_SPIRIT, summon);
            return;
        }
        BossAI::JustSummoned(summon);
        summon->SetFaction(me->GetFaction());
        if (summon->GetEntry() == NPC_ECHO_OF_JAWAE && _stage == STAGE_INTERMISSION)
        {
            _echoes.push_back(summon->GetGUID());
            TC_LOG_INFO("scripts.venomous_abyss", "The Venomous Abyss: [3470 t={:.1f}s] {} ({}) Echo of Jawae {} joins at ({:.1f}, {:.1f}, {:.1f}), {:.1f} yd from the well",
                instance->GetData(DATA_ENCOUNTER_ELAPSED + DATA_NEKZALI) / 1000.0f, me->GetName(), me->GetEntry(), summon->GetGUID().ToString(),
                summon->GetPositionX(), summon->GetPositionY(), summon->GetPositionZ(), summon->GetExactDist2d(WellPosition()));
            // The first Echo begins its Soul Transfer at once; the second tethers her but waits, not attackable, until
            // the first one dies.
            if (_echoes.size() == 1)
                summon->AI()->DoAction(0);
            else
                summon->AI()->DoAction(ACTION_ECHO_DORMANT);
        }
    }

    void SummonedCreatureDies(Creature* summon, Unit* /*killer*/) override
    {
        // Corpse Blight: every player takes a stack of the damage over time when a Restless Amani dies.
        if (summon->GetEntry() == NPC_RESTLESS_AMANI)
        {
            for (Player* player : LivingPlayers(me))
                me->CastSpell(player, SPELL_CORPSE_BLIGHT_DOT, Triggered());
            return;
        }

        if (summon->GetEntry() != NPC_ECHO_OF_JAWAE || _stage != STAGE_INTERMISSION)
            return;

        if (me->HasAura(SPELL_TETHER_OF_AWAKENING))
            me->RemoveAuraFromStack(SPELL_TETHER_OF_AWAKENING);
        me->RemoveAurasDueToSpell(SPELL_TETHER_BEAM_FIRST, summon->GetGUID());
        me->RemoveAurasDueToSpell(SPELL_TETHER_BEAM_SECOND, summon->GetGUID());
        uint32 alive = 0;
        for (ObjectGuid const& guid : _echoes)
            if (Creature* echo = ObjectAccessor::GetCreature(*me, guid); echo && echo->IsAlive())
                ++alive;
        TC_LOG_INFO("scripts.venomous_abyss", "The Venomous Abyss: [3470 t={:.1f}s] Echo of Jawae dies, {} of {} alive, Tether of Awakening stacks {}",
            instance->GetData(DATA_ENCOUNTER_ELAPSED + DATA_NEKZALI) / 1000.0f, alive, _echoes.size(), me->GetAuraCount(SPELL_TETHER_OF_AWAKENING));
        if (!alive && _echoes.size() >= EchoCount)
            StartStageTwo();
        else if (alive && !_echoes.empty() && summon->GetGUID() == _echoes.front())
            events.ScheduleEvent(EVENT_SECOND_ECHO, NekzaliTimers::SecondEchoAfterFirstDeath);
    }

    void DoAction(int32 action) override
    {
        switch (action)
        {
            case ACTION_NEKZALI_HUNGERING_PYRE:
                Cast(SPELL_HUNGERING_PYRE, me, true);
                break;
            case ACTION_NEKZALI_RITE_IGNITION:
                Rite("Soulcoil Ignition");
                break;
            case ACTION_NEKZALI_RITE_AMANI:
                BotEncounterReport::Note(me->GetMap(), "amani_at_well", double(_stage), StageName(_stage));
                Rite("Restless Amani at the well");
                break;
            case ACTION_NEKZALI_RITE_INVOKE:
                Rite("Invoke");
                EntwinedStep();
                break;
            default:
                break;
        }
    }

    void OnSpellFailed(SpellInfo const* spell) override
    {
        Unit const* victim = me->GetVictim();
        LogEncounter(me, DATA_NEKZALI, Trinity::StringFormat("{} ({}) cast {} {} failed or was interrupted; victim {} {:.1f} yd, moving {}",
            me->GetName(), me->GetEntry(), spell->Id, spell->SpellName->Str[LOCALE_enUS], victim ? victim->GetName() : "none",
            victim ? me->GetExactDist2d(victim) : 0.0f, me->isMoving()));
    }

    // A player Essence Rend hit: the link (1287427, a channel) holds the player for 5 s and pulls it toward her, then
    // the magic damage over time (1287434) lands with a knockback away from her. A unit holds one channel at a time, so
    // each link has its own caster: a trigger stalker beside her channels it at the player.
    void SetGUID(ObjectGuid const& guid, int32 /*id*/) override
    {
        Unit* target = ObjectAccessor::GetUnit(*me, guid);
        if (!target || !target->IsAlive())
            return;
        _rended.push_back(guid);
        events.ScheduleEvent(EVENT_ESSENCE_REND_DEBUFF, 5s);

        Position linkPos = me->GetPosition();
        linkPos.SetOrientation(me->GetAbsoluteAngle(target));
        Creature* link = me->SummonCreature(NPC_ESSENCE_REND_LINK, linkPos, TEMPSUMMON_TIMED_DESPAWN, 6s);
        SpellCastResult result = SPELL_FAILED_DONT_REPORT;
        if (link)
        {
            link->SetFaction(me->GetFaction());
            // The World Trigger's template is immune to players: a debuff from it would fail its attack target check.
            link->SetImmuneToAll(false);
            link->SetReactState(REACT_PASSIVE);
            link->SetUnitFlag(UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_UNINTERACTIBLE);
            link->SetUninteractible(true);
            // The link lands on the stalker's next spell update: spell_nekzali_essence_rend_link logs its hit and end.
            result = link->CastSpell(target, SPELL_ESSENCE_REND_LINE, Triggered());
        }
        float const distance = me->GetExactDist2d(target);
        float const pull = std::min(EssenceRendPullSpeed * 5.0f, std::max(distance - EssenceRendPullStop, 0.0f));
        if (pull > 0.5f)
        {
            if (Player* player = target->ToPlayer(); player && !player->GetSession()->IsBotSession() && player->GetPlayerMovingMe())
                player->ApplyMovementForce(me->GetGUID(), me->GetPosition(), EssenceRendPullSpeed, MovementForceType::Gravity);
            else
            {
                float const angle = target->GetAbsoluteAngle(me);
                Position dest(target->GetPositionX() + pull * std::cos(angle), target->GetPositionY() + pull * std::sin(angle), target->GetPositionZ());
                target->UpdateAllowedPositionZ(dest.GetPositionX(), dest.GetPositionY(), dest.m_positionZ);
                target->GetMotionMaster()->LaunchMoveSpline([dest](Movement::MoveSplineInit& init)
                {
                    init.MoveTo(dest.GetPositionX(), dest.GetPositionY(), dest.GetPositionZ(), false);
                    init.SetVelocity(EssenceRendPullSpeed);
                    init.SetOrientationFixed(true);
                }, EVENT_ESSENCE_REND, MOTION_PRIORITY_HIGHEST, EFFECT_MOTION_TYPE);
            }
        }
        LogEncounter(me, DATA_NEKZALI, Trinity::StringFormat("{} ({}) Essence Rend link on {}: 1287427 cast result {} from {}, channel {}, {:.1f} yd from her, pulled {:.1f} yd over 5 s",
            me->GetName(), me->GetEntry(), target->GetName(), uint32(result),
            link ? link->GetGUID().ToString() : "no stalker", link && link->GetCurrentSpell(CURRENT_CHANNELED_SPELL) ? "open" : "none", distance, pull));
    }

    Position WellPosition() const { return me->GetHomePosition(); }

    // Entwined Step: the Latent Cultists reenact their ritual and take new places round the well, spread evenly round
    // it, each on its own circle.
    void EntwinedStep()
    {
        std::vector<Creature*> spirits;
        for (ObjectGuid const& guid : summons)
            if (Creature* spirit = ObjectAccessor::GetCreature(*me, guid); spirit && spirit->GetEntry() == NPC_LATENT_CULTIST && spirit->IsAlive())
                spirits.push_back(spirit);
        LogAbility(me, DATA_NEKZALI, SPELL_ENTWINED_STEP, nullptr, Trinity::StringFormat("{} Latent Cultist(s) reposition", spirits.size()));
        me->CastSpell(me, SPELL_ENTWINED_STEP, Triggered());
        if (spirits.empty())
            return;
        float const start = frand(0.0f, 2.0f * float(M_PI));
        for (std::size_t i = 0; i < spirits.size(); ++i)
        {
            float const angle = Position::NormalizeOrientation(start + 2.0f * float(M_PI) * float(i) / float(spirits.size()));
            spirits[i]->AI()->SetData(ACTION_LATENT_CULTIST_STEP, uint32(angle * 1000.0f));
        }
    }

    // Soulcoiled: a player who dies in the Soulcoil Well is sacrificed to it, a Soulcoil Rite.
    void KilledUnit(Unit* victim) override
    {
        if (!victim->IsPlayer() || victim->GetExactDist2d(WellPosition()) > SoulcoilWellRadius)
            return;
        LogAbility(me, DATA_NEKZALI, SPELL_SOULCOILED, victim, Trinity::StringFormat("dies {:.1f} yd from the well's centre",
            victim->GetExactDist2d(WellPosition())));
        BotEncounterReport::Note(me->GetMap(), "soulcoiled", double(_stage), victim->GetName());
        Rite("Soulcoiled");
    }

    // Her melee, counted for the encounter log: the swings she takes (the attack timer restarts), those that land, and
    // why she does not swing (no victim, a cast, the victim out of reach) sampled each update; every 10 s one line.
    void DamageDealt(Unit* /*victim*/, uint32& damage, DamageEffectType damageType) override
    {
        if (damageType == DIRECT_DAMAGE && damage)
            ++_meleeLanded;
    }

    void SampleMelee(uint32 diff)
    {
        uint32 const timer = me->getAttackTimer(BASE_ATTACK);
        if (timer > _meleeTimer)
            ++_meleeSwings;
        _meleeTimer = timer;
        Unit* const victim = me->GetVictim();
        if (!victim)
            _meleeNoVictimMs += diff;
        else if (me->HasUnitState(UNIT_STATE_CASTING))
            _meleeCastingMs += diff;
        else if (!me->IsWithinMeleeRange(victim))
            _meleeOutOfReachMs += diff;
        _meleeWindowMs += diff;
        if (_meleeWindowMs < 10000)
            return;
        std::string chances = "no victim";
        if (victim)
            chances = Trinity::StringFormat("{} miss {:.1f}% dodge {:.1f}% parry {:.1f}% block {:.1f}%", victim->GetName(),
                me->MeleeSpellMissChance(victim, BASE_ATTACK, nullptr), me->GetUnitDodgeChance(BASE_ATTACK, victim),
                me->GetUnitParryChance(BASE_ATTACK, victim), me->GetUnitBlockChance(BASE_ATTACK, victim));
        LogEncounter(me, DATA_NEKZALI, Trinity::StringFormat("{} ({}) melee {} s: {} swing(s), {} landed; no victim {:.1f} s, casting {:.1f} s, out of reach {:.1f} s; attack time {} ms; {}",
            me->GetName(), me->GetEntry(), _meleeWindowMs / 1000, _meleeSwings, _meleeLanded, _meleeNoVictimMs / 1000.0f, _meleeCastingMs / 1000.0f,
            _meleeOutOfReachMs / 1000.0f, me->GetBaseAttackTime(BASE_ATTACK), chances));
        _meleeWindowMs = _meleeSwings = _meleeLanded = _meleeNoVictimMs = _meleeCastingMs = _meleeOutOfReachMs = 0;
    }

    // Anguished Echoes: each is a missile at a player's spot that lands after its flight (4 s) with
    // damage and a knockback around the spot. The spot is marked on the floor for the flight.
    void LaunchAnguishedEchoes(std::string_view source, uint32 count)
    {
        if (!me->IsAlive() || !me->IsEngaged())
            return;
        std::vector<Player*> players = LivingPlayers(me);
        Trinity::Containers::RandomResize(players, count);
        SpellInfo const* missile = sSpellMgr->GetSpellInfo(SPELL_ANGUISHED_ECHO_MISSILE, me->GetMap()->GetDifficultyID());
        float const radius = BotHazard::GetAreaSpellRadius(SPELL_ANGUISHED_ECHOES, me);
        for (Player* player : players)
        {
            Position const pos = player->GetPosition();
            float seconds = missile ? missile->LaunchDelay : 0.0f;
            if (missile && missile->HasAttribute(SPELL_ATTR9_MISSILE_SPEED_IS_DELAY_IN_SEC))
                seconds += std::max(missile->Speed, missile->MinDuration);
            else if (missile && missile->Speed > 0.0f)
                seconds += std::max(me->GetExactDist2d(pos) / missile->Speed, missile->MinDuration);
            LogAbility(me, DATA_NEKZALI, SPELL_ANGUISHED_ECHO_MISSILE, player, Trinity::StringFormat("{}: lands at ({:.1f}, {:.1f}) in {:.1f} s, {:.1f} yd",
                source, pos.GetPositionX(), pos.GetPositionY(), seconds, radius));
            BotHazard::NotePendingImpact(me, pos.GetPositionX(), pos.GetPositionY(), radius, SPELL_ANGUISHED_ECHOES, uint32(seconds * 1000.0f));
            me->CastSpell(pos, SPELL_ANGUISHED_ECHO_MISSILE, Triggered());
        }
    }

    // The Profaned Sarcophagi round the arena; found once, they are world spawns.
    std::vector<Creature*> Sarcophagi()
    {
        std::vector<Creature*> found;
        if (_sarcophagi.empty())
        {
            std::list<Creature*> near;
            GetCreatureListWithEntryInGrid(near, me, NPC_PROFANED_SARCOPHAGUS, NekzaliSarcophagusSearchRange);
            for (Creature* sarcophagus : near)
                _sarcophagi.push_back(sarcophagus->GetGUID());
        }
        for (ObjectGuid const& guid : _sarcophagi)
            if (Creature* sarcophagus = ObjectAccessor::GetCreature(*me, guid))
                found.push_back(sarcophagus);
        return found;
    }

    // The Profaned Sarcophagus nearest a rise point: it glows until the Amani of that point rise.
    static Creature* NearestSarcophagus(std::vector<Creature*> const& sarcophagi, NekzaliRiseCount const& point)
    {
        Creature* nearest = nullptr;
        for (Creature* sarcophagus : sarcophagi)
            if (!nearest || sarcophagus->GetExactDist2dSq(point.X, point.Y) < nearest->GetExactDist2dSq(point.X, point.Y))
                nearest = sarcophagus;
        return nearest;
    }

    // Restless Amani: the six rise points of the wave are drawn; the sarcophagi nearest them glow green until their Amani
    // rise.
    void ChooseAmaniSarcophagi()
    {
        _amaniRises.clear();
        std::vector<Creature*> all = Sarcophagi();
        if (all.empty())
        {
            LogEncounter(me, DATA_NEKZALI, Trinity::StringFormat("{} ({}) wave {}: no Profaned Sarcophagus within {:.0f} yd, no Restless Amani rise",
                me->GetName(), me->GetEntry(), _amaniWave, NekzaliSarcophagusSearchRange));
            return;
        }
        float const side = urand(0, 1) ? 1.0f : -1.0f;
        std::vector<NekzaliRiseCount const*> pool;
        for (NekzaliRiseCount const& point : NekzaliAmaniRiseCounts)
            if ((point.Y - WellPosition().GetPositionY()) * side > 0.0f)
                pool.push_back(&point);
        std::string chosen;
        uint32 outer = 0;
        for (uint32 rise = 0; rise < NekzaliAmaniRises; ++rise)
        {
            // Two different points per rise, each drawn with its Warcraft Logs rise count as its weight.
            std::vector<NekzaliRiseCount const*> left = pool;
            for (uint32 i = 0; i < NekzaliAmaniPerRise && !left.empty(); ++i)
            {
                uint32 total = 0;
                for (NekzaliRiseCount const* point : left)
                    total += point->Rises;
                uint32 roll = urand(0, total - 1);
                auto pick = left.begin();
                for (; pick != left.end(); ++pick)
                {
                    if (roll < (*pick)->Rises)
                        break;
                    roll -= (*pick)->Rises;
                }
                if (pick == left.end())
                    --pick;
                NekzaliRiseCount const* point = *pick;
                left.erase(pick);
                outer += point->Outer ? 1 : 0;
                Creature* sarcophagus = NearestSarcophagus(all, *point);
                _amaniRises.emplace_back(point, sarcophagus->GetGUID());
                if (!sarcophagus->HasAura(SPELL_PROFANED_SARCOPHAGUS))
                    sarcophagus->CastSpell(sarcophagus, SPELL_PROFANED_SARCOPHAGUS, Triggered());
                chosen += Trinity::StringFormat(" ({:.1f}, {:.1f}, {:.1f}) {} by sarcophagus {}{}", point->X, point->Y, point->Z,
                    point->Outer ? "outer" : "inner", sarcophagus->GetSpawnId(), sarcophagus->HasAura(SPELL_PROFANED_SARCOPHAGUS) ? " glows" : " no glow");
            }
        }
        LogEncounter(me, DATA_NEKZALI, Trinity::StringFormat("{} ({}) wave {}: {} rise points on the {} side, {} Profaned Sarcophagi, {} of {} rises from the outer ring, rises from:{}",
            me->GetName(), me->GetEntry(), _amaniWave, pool.size(), side > 0.0f ? "+y" : "-y", all.size(), outer, _amaniRises.size(), chosen));
    }

    void DimSarcophagi()
    {
        _amaniRises.clear();
        for (Creature* sarcophagus : Sarcophagi())
            sarcophagus->RemoveAurasDueToSpell(SPELL_PROFANED_SARCOPHAGUS);
    }

    void RaiseAmani()
    {
        // A pair of Restless Amani rises at two of the wave's points; a sarcophagus no later rise needs goes dark.
        for (uint32 i = 0; i < NekzaliAmaniPerRise && !_amaniRises.empty(); ++i)
        {
            ObjectGuid const guid = _amaniRises.front().second;
            _amaniRises.erase(_amaniRises.begin());
            Creature* sarcophagus = ObjectAccessor::GetCreature(*me, guid);
            if (!sarcophagus)
                continue;
            // The Amani rise on the floor at the foot of the shelf, in front of their sarcophagus. The summon's
            // destination is put on the ground below it (TARGET_DEST_DEST_GROUND searches from 0.5 yd above the point):
            // from the sarcophagus's height it finds the floor below the shelf.
            float const toWell = sarcophagus->GetAbsoluteAngle(WellPosition());
            Position pos(sarcophagus->GetPositionX() + NekzaliRiseBeforeSarcophagus * std::cos(toWell),
                sarcophagus->GetPositionY() + NekzaliRiseBeforeSarcophagus * std::sin(toWell), sarcophagus->GetPositionZ() + NekzaliRiseLift);
            pos.SetOrientation(toWell);
            CastAt(SPELL_RESTLESS_AMANI_SUMMON, pos, Trinity::StringFormat("wave {} rises by Profaned Sarcophagus {} at ({:.1f}, {:.1f}, {:.1f}), {:.1f} yd from the well",
                _amaniWave, guid.GetCounter(), pos.GetPositionX(), pos.GetPositionY(), pos.GetPositionZ(), pos.GetExactDist2d(WellPosition())));
            bool const needed = std::any_of(_amaniRises.begin(), _amaniRises.end(), [guid](auto const& later) { return later.second == guid; });
            if (!needed)
                sarcophagus->RemoveAurasDueToSpell(SPELL_PROFANED_SARCOPHAGUS);
        }
    }

    // A lone creature_text line (a group without a ConversationLine), logged with the game time.
    void SayLine(uint8 group)
    {
        Talk(group);
        TC_LOG_INFO("scripts.venomous_abyss", "The Venomous Abyss: {} ({}) says creature_text group {} t={}", me->GetName(), me->GetEntry(), group, GameTime::GetGameTimeMS());
    }

    void Play(uint32 conversationId, uint32 firstLineId) { PlayVenomousAbyssConversation(me, conversationId, firstLineId); }

    // Before the pull she taunts the raid once it nears the Soulcoil Well: three conversations, 11.4 s and 19.1 s apart.
    void UpdatePrePull(uint32 diff)
    {
        if (_prePullDone || me->IsEngaged() || !me->IsAlive())
            return;
        if (!_prePullStarted)
        {
            _prePullMs += diff;
            if (_prePullMs < 1000)
                return;
            _prePullMs = 0;
            Map::PlayerList const& players = me->GetMap()->GetPlayers();
            for (auto const& ref : players)
                if (Player* player = ref.GetSource(); player && player->IsAlive() && me->GetDistance2d(player) <= NekzaliPrePullRangeYd)
                {
                    _prePullStarted = true;
                    _prePullMs = 0;
                    Play(CONVERSATION_NEKZALI_WAIT_1, 92663);
                    break;
                }
            return;
        }
        uint32 const before = _prePullMs;
        _prePullMs += diff;
        if (before < 11400 && _prePullMs >= 11400)
            Play(CONVERSATION_NEKZALI_WAIT_2, 92665);
        if (before < 19100 && _prePullMs >= 19100)
        {
            Play(CONVERSATION_NEKZALI_WAIT_3, 92666);
            _prePullDone = true;
        }
    }

    void UpdateAI(uint32 diff) override
    {
        UpdatePrePull(diff);
        if (!UpdateVictim() && _stage != STAGE_INTERMISSION)
            return;

        SampleMelee(diff);
        events.Update(diff);

        while (uint32 eventId = events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_IGNITION_PRECAST:
                    if (DelayWhileCasting(eventId))
                        break;
                    Cast(SPELL_SOULCOIL_IGNITION_PRECAST, me, false);
                    events.ScheduleEvent(EVENT_IGNITION, NekzaliTimers::IgnitionPrecastCast);
                    break;
                case EVENT_IGNITION:
                {
                    // Five Rites: the aura ticks as it lands and once a second for its 4 s.
                    Cast(SPELL_SOULCOIL_IGNITION, me, true);
                    ScheduleAnguishedEchoes(IgnitionEchoes, 0ms, IgnitionEchoWindow);
                    if (_ignitionCount < 2)
                        SayLine(_ignitionCount);
                    Milliseconds const next = ++_ignitionCount == 1 ? NekzaliTimers::IgnitionFirstRepeat : NekzaliTimers::IgnitionRepeat;
                    events.ScheduleEvent(EVENT_IGNITION_PRECAST, next - NekzaliTimers::IgnitionPrecastCast);
                    break;
                }
                case EVENT_ESSENCE_REND:
                    if (_stage == STAGE_ONE && !_coilsSaid)
                    {
                        _coilsSaid = true;
                        Play(CONVERSATION_NEKZALI_COILS, 91742);
                    }
                    Cast(SPELL_ESSENCE_REND, me, true);
                    events.ScheduleEvent(EVENT_ESSENCE_REND, _stage == STAGE_TWO ? NekzaliTimers::EssenceRendTwoRepeat : NekzaliTimers::EssenceRendRepeat);
                    break;
                case EVENT_POSSESSION_BARRAGE:
                    if (DelayWhileCasting(eventId))
                        break;
                    Cast(SPELL_POSSESSION_BARRAGE, me, true);
                    if (_stage == STAGE_TWO)
                        events.ScheduleEvent(EVENT_POSSESSION_BARRAGE, (_barrageCount++ % 2) ? NekzaliTimers::BarrageTwoRepeatEven
                            : NekzaliTimers::BarrageTwoRepeatOdd);
                    else
                        events.ScheduleEvent(EVENT_POSSESSION_BARRAGE, NekzaliTimers::BarrageRepeat);
                    break;
                case EVENT_RESTLESS_AMANI:
                    Cast(SPELL_RESTLESS_AMANI, me, true, StageName(_stage));
                    ++_amaniWave;
                    if (_stage == STAGE_ONE && !_amaniSaid)
                    {
                        _amaniSaid = true;
                        Play(CONVERSATION_NEKZALI_AMANI, 93213);
                    }
                    else if (_stage == STAGE_TWO && !_stageTwoAmaniSaid)
                    {
                        _stageTwoAmaniSaid = true;
                        events.ScheduleEvent(EVENT_STAGE_TWO_AMANI_TALK, 10500ms);
                    }
                    ChooseAmaniSarcophagi();
                    // Three pairs rise 12.7, 13.9 and 15.2 s after Restless Amani.
                    events.ScheduleEvent(EVENT_AMANI_RISE, 12700ms);
                    events.ScheduleEvent(EVENT_AMANI_RISE, 13900ms);
                    events.ScheduleEvent(EVENT_AMANI_RISE, 15200ms);
                    events.ScheduleEvent(EVENT_RESTLESS_AMANI, _stage == STAGE_TWO ? NekzaliTimers::AmaniTwoRepeat : NekzaliTimers::AmaniRepeat);
                    break;
                case EVENT_INTERMISSION_AMANI:
                {
                    uint32 alive = 0;
                    for (ObjectGuid const& guid : _echoes)
                        if (Creature* echo = ObjectAccessor::GetCreature(*me, guid); echo && echo->IsAlive())
                            ++alive;
                    if (_echoes.size() < EchoCount || alive < EchoCount)
                    {
                        LogEncounter(me, DATA_NEKZALI, Trinity::StringFormat("{} ({}) no Intermission Restless Amani: {} of {} Echo(es) of Jawae alive",
                            me->GetName(), me->GetEntry(), alive, _echoes.size()));
                        break;
                    }
                    Cast(SPELL_RESTLESS_AMANI, me, true, "Intermission, both Echoes of Jawae alive");
                    ++_amaniWave;
                    ChooseAmaniSarcophagi();
                    events.ScheduleEvent(EVENT_AMANI_RISE, 10000ms);
                    events.ScheduleEvent(EVENT_AMANI_RISE, 11300ms);
                    events.ScheduleEvent(EVENT_AMANI_RISE, 12600ms);
                    break;
                }
                case EVENT_AMANI_RISE:
                    RaiseAmani();
                    break;
                case EVENT_JAWAE_ANSWER:
                    Play(CONVERSATION_JAWAE_ANSWER, 97721);
                    break;
                case EVENT_UNCOILING_TALK:
                    SayLine(2);
                    break;
                case EVENT_STAGE_TWO_AMANI_TALK:
                    SayLine(4);
                    break;
                case EVENT_ANGUISHED_ECHO:
                    LaunchAnguishedEchoes(_stage == STAGE_TWO ? "Uncoiling" : "Soulcoil Ignition", 1);
                    break;
                case EVENT_UNCOILING_OVERFLOW:
                    // The overflowing well deals its raid damage every 850 ms for the rest of the fight.
                    Cast(SPELL_UNCOILING_OVERFLOW, me, true, "the Soulcoil Well overflows until she dies");
                    break;
                case EVENT_RITUAL_CHANNEL:
                    // She retreats to the Soulcoil Well while the Echoes of Jawae are called.
                    me->AttackStop();
                    me->SetReactState(REACT_PASSIVE);
                    me->GetMotionMaster()->Clear();
                    me->GetMotionMaster()->MovePoint(0, WellPosition());
                    break;
                case EVENT_SOUL_TRANSFER:
                    Play(CONVERSATION_NEKZALI_JAWAE, 92940);
                    events.ScheduleEvent(EVENT_JAWAE_ANSWER, 2s);
                    for (uint32 i = 0; i < EchoCount; ++i)
                    {
                        // The Echoes stand on the outer floor on both sides of the well.
                        Position pos(NekzaliEchoPoints[i].GetPositionX(), WellPosition().GetPositionY() + NekzaliEchoPoints[i].GetPositionY(),
                            WellPosition().GetPositionZ(), me->GetAbsoluteAngle(WellPosition()));
                        me->UpdateAllowedPositionZ(pos.GetPositionX(), pos.GetPositionY(), pos.m_positionZ);
                        pos.SetOrientation(pos.GetAbsoluteAngle(WellPosition()));
                        // 1289902 cast at a dest summons no Echo on this server: the Echo is summoned directly.
                        LogAbility(me, DATA_NEKZALI, SPELL_SOUL_TRANSFER_SUMMON, nullptr, "Echo of Jawae");
                        me->SummonCreature(NPC_ECHO_OF_JAWAE, pos, TEMPSUMMON_MANUAL_DESPAWN);
                    }
                    break;
                case EVENT_TETHER:
                {
                    // The Ritual of Awakening holds once the Echoes tether her: a Tether of Awakening stack per living Echo.
                    me->CastSpell(me, SPELL_RITUAL_OF_AWAKENING_AURA, Triggered());
                    uint8 alive = 0;
                    for (ObjectGuid const& guid : _echoes)
                    {
                        Creature* echo = ObjectAccessor::GetCreature(*me, guid);
                        if (!echo || !echo->IsAlive())
                            continue;
                        ++alive;
                        echo->AI()->DoAction(ACTION_ECHO_TETHER);
                    }
                    if (alive)
                    {
                        me->AddAura(SPELL_TETHER_OF_AWAKENING, me);
                        if (Aura* tether = me->GetAura(SPELL_TETHER_OF_AWAKENING))
                            tether->SetStackAmount(alive);
                    }
                    TC_LOG_INFO("scripts.venomous_abyss", "The Venomous Abyss: [3470 t={:.1f}s] {} ({}) Ritual of Awakening holds: {} Echo(es) of Jawae tether her, Tether of Awakening stacks {}, {:.1f}% health",
                        instance->GetData(DATA_ENCOUNTER_ELAPSED + DATA_NEKZALI) / 1000.0f, me->GetName(), me->GetEntry(), alive,
                        me->GetAuraCount(SPELL_TETHER_OF_AWAKENING), me->GetHealthPct());
                    break;
                }
                case EVENT_SECOND_ECHO:
                    if (_echoes.size() >= 2)
                        if (Creature* echo = ObjectAccessor::GetCreature(*me, _echoes[1]); echo && echo->IsAlive())
                        {
                            TC_LOG_INFO("scripts.venomous_abyss", "The Venomous Abyss: [3470 t={:.1f}s] {} ({}) the second Echo of Jawae {} wakes",
                                instance->GetData(DATA_ENCOUNTER_ELAPSED + DATA_NEKZALI) / 1000.0f, me->GetName(), me->GetEntry(), echo->GetGUID().ToString());
                            echo->AI()->DoAction(0);
                        }
                    break;
                case EVENT_ESSENCE_REND_DEBUFF:
                    // The link's 5 s end with a knockback away from her and the damage over time.
                    for (ObjectGuid const& guid : _rended)
                        if (Unit* target = ObjectAccessor::GetUnit(*me, guid); target && target->IsAlive())
                        {
                            target->RemoveMovementForce(me->GetGUID());
                            Cast(SPELL_ESSENCE_REND_DEBUFF, target, true);
                            target->KnockbackFrom(me->GetPosition(), EssenceRendKnockbackXY, EssenceRendKnockbackZ);
                        }
                    _rended.clear();
                    break;
                case EVENT_INVOKE:
                    if (DelayWhileCasting(eventId))
                        break;
                    Cast(SPELL_INVOKE, me->GetVictim(), false);
                    events.ScheduleEvent(EVENT_INVOKE, (_invokeCount++ % 2) ? NekzaliTimers::InvokeRepeatEven : NekzaliTimers::InvokeRepeatOdd);
                    break;
                case EVENT_UNCOILING_ENERGY:
                {
                    int32 const before = me->GetPower(POWER_ENERGY);
                    me->ModifyPower(POWER_ENERGY, 1);
                    LogEncounter(me, DATA_NEKZALI, Trinity::StringFormat("{} ({}) Uncoiling energy {} -> {}", me->GetName(), me->GetEntry(), before,
                        me->GetPower(POWER_ENERGY)));
                    CheckUncoiledRage();
                    events.ScheduleEvent(EVENT_UNCOILING_ENERGY, (_energyStep++ % 4 == 3) ? 3s : 2s);
                    break;
                }
                default:
                    break;
            }
        }
    }

private:
    static constexpr float SoulcoilWellRadius = 8.0f;
    static constexpr float EssenceRendKnockbackXY = 8.0f;
    static constexpr float EssenceRendKnockbackZ = 6.0f;
    // Essence Rend pulls a linked player toward her at this speed (yd/s) for the link's 5 s, to no nearer than EssenceRendPullStop.
    static constexpr float EssenceRendPullSpeed = 3.0f;
    static constexpr float EssenceRendPullStop = 6.0f;
    uint32 _meleeTimer = 0;
    uint32 _meleeSwings = 0;
    uint32 _meleeLanded = 0;
    uint32 _meleeWindowMs = 0;
    uint32 _meleeNoVictimMs = 0;
    uint32 _meleeCastingMs = 0;
    uint32 _meleeOutOfReachMs = 0;
    uint8 _stage = STAGE_ONE;
    bool _prePullStarted = false;
    bool _prePullDone = false;
    uint32 _prePullMs = 0;
    bool _stageTwoAmaniSaid = false;
    bool _coilsSaid = false;
    bool _amaniSaid = false;
    uint32 _ignitionCount = 0;
    uint32 _amaniWave = 0;
    uint32 _invokeCount = 0;
    uint32 _barrageCount = 0;
    uint32 _riteCount = 0;
    uint32 _energyStep = 0;
    std::map<std::string, uint32> _rites;
    std::vector<ObjectGuid> _echoes;
    std::vector<ObjectGuid> _rended;
    std::vector<ObjectGuid> _sarcophagi;
    std::vector<std::pair<NekzaliRiseCount const*, ObjectGuid>> _amaniRises;
};

// 261509 - Restless Amani: walks to the Soulcoil Well under Gravebound Advance; a spirit that reaches it sacrifices
// itself to a Soulcoil Rite. Every Restless Amani that dies brings Corpse Blight.
struct npc_venomous_abyss_restless_amani : public ScriptedAI
{
    npc_venomous_abyss_restless_amani(Creature* creature) : ScriptedAI(creature) { }

    enum AmaniPoint : uint32
    {
        POINT_WELL = 1,
        POINT_LEDGE_EDGE = 2,
        POINT_LEDGE_DROP = 3,
    };

    void IsSummonedBy(WorldObject* summoner) override
    {
        Creature* boss = summoner->ToCreature();
        _boss = summoner->GetGUID();
        _well = boss ? boss->GetHomePosition() : me->GetPosition();
        me->SetReactState(REACT_PASSIVE);
        LogAbility(me, DATA_NEKZALI, SPELL_GRAVEBOUND_ADVANCE, me);
        me->CastSpell(me, SPELL_GRAVEBOUND_ADVANCE, Triggered());
        DoZoneInCombat();
        me->SetWalk(true);
        if (me->GetPositionZ() - _well.GetPositionZ() > NekzaliOuterLedgeAboveWell)
        {
            if (FindLedgeCrossing())
            {
                _descending = true;
                PathGenerator path(me);
                bool const built = path.CalculatePath(_edge.GetPositionX(), _edge.GetPositionY(), _edge.GetPositionZ());
                LogEncounter(me, DATA_NEKZALI, Trinity::StringFormat("Restless Amani {} rises on the outer ledge at ({:.1f}, {:.1f}, {:.1f}), {:.1f} yd from the well: "
                    "walks to the edge at ({:.1f}, {:.1f}, {:.1f}) (path {} type {} over {} points, {:.1f} yd), drops {:.1f} yd to ({:.1f}, {:.1f}, {:.1f})",
                    me->GetGUID().ToString(), me->GetPositionX(), me->GetPositionY(), me->GetPositionZ(), me->GetExactDist2d(_well),
                    _edge.GetPositionX(), _edge.GetPositionY(), _edge.GetPositionZ(), built ? "built" : "failed", uint32(path.GetPathType()),
                    path.GetPath().size(), path.GetPathLength(), _edge.GetPositionZ() - _landing.GetPositionZ(),
                    _landing.GetPositionX(), _landing.GetPositionY(), _landing.GetPositionZ()));
                me->GetMotionMaster()->MovePoint(POINT_LEDGE_EDGE, _edge, true);
                return;
            }
            LogEncounter(me, DATA_NEKZALI, Trinity::StringFormat("Restless Amani {} rises on the outer ledge at ({:.1f}, {:.1f}, {:.1f}): no edge with a floor below it within {:.0f} yd toward the well",
                me->GetGUID().ToString(), me->GetPositionX(), me->GetPositionY(), me->GetPositionZ(), NekzaliLedgeProbeRange));
        }
        WalkToWell("rises");
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (!me->IsAlive())
            return;

        if (type == POINT_MOTION_TYPE && id == POINT_LEDGE_EDGE)
        {
            _atEdge = true;
            me->GetMotionMaster()->MoveJump(POINT_LEDGE_DROP, _landing, NekzaliLedgeDropSpeed, 1.0f);
            return;
        }

        if (type == EFFECT_MOTION_TYPE && id == POINT_LEDGE_DROP)
        {
            // A drop cut short (a stun or a knockback mid-air) is made again from where the spirit stands.
            if (me->GetExactDist(_landing) > NekzaliLandingReach && _dropTries < NekzaliDropTries)
            {
                ++_dropTries;
                LogEncounter(me, DATA_NEKZALI, Trinity::StringFormat("Restless Amani {} drop ended at ({:.1f}, {:.1f}, {:.1f}), {:.1f} yd from its landing: drops again",
                    me->GetGUID().ToString(), me->GetPositionX(), me->GetPositionY(), me->GetPositionZ(), me->GetExactDist(_landing)));
                _descentCheckMs = 0;
                return;
            }
            _descending = false;
            if (_broken)
            {
                LogEncounter(me, DATA_NEKZALI, Trinity::StringFormat("Restless Amani {} lands on the floor at ({:.1f}, {:.1f}, {:.1f}) with its barrier broken: it fights",
                    me->GetGUID().ToString(), me->GetPositionX(), me->GetPositionY(), me->GetPositionZ()));
                Fight();
                return;
            }
            WalkToWell("lands from the outer ledge");
            return;
        }

        if (type != POINT_MOTION_TYPE || id != POINT_WELL)
            return;

        if (me->GetExactDist2d(_well) > NekzaliAmaniAtWell)
        {
            LogEncounter(me, DATA_NEKZALI, Trinity::StringFormat("Restless Amani {} stopped short of the Soulcoil Well at ({:.1f}, {:.1f}, {:.1f}), {:.1f} yd out{}",
                me->GetGUID().ToString(), me->GetPositionX(), me->GetPositionY(), me->GetPositionZ(), me->GetExactDist2d(_well),
                _wellRetries < 3 ? ": walks on" : ": stands"));
            if (_wellRetries++ < 3)
                WalkToWell("walks on");
            return;
        }

        LogEncounter(me, DATA_NEKZALI, Trinity::StringFormat("Restless Amani {} reached the Soulcoil Well at {:.1f}% health", me->GetGUID().ToString(),
            me->GetHealthPct()));
        if (Creature* boss = ObjectAccessor::GetCreature(*me, _boss); boss && boss->IsAIEnabled())
            boss->AI()->DoAction(ACTION_NEKZALI_RITE_AMANI);
        me->KillSelf();
    }

    void JustDied(Unit* killer) override
    {
        LogAbility(me, DATA_NEKZALI, SPELL_CORPSE_BLIGHT, nullptr, Trinity::StringFormat("Restless Amani dies ({}), {:.1f} yd from the well{}",
            killer && killer != me ? killer->GetName() : "sacrificed", me->GetExactDist2d(_well), _descending ? ", on the outer ledge" : ""));
        me->CastSpell(me->GetPosition(), SPELL_CORPSE_BLIGHT, Triggered());
        me->DespawnOrUnsummon(5s);
    }

    // While Gravebound Advance holds the spirit cannot die.
    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        if (!_broken && me->HasAura(SPELL_GRAVEBOUND_ADVANCE) && damage >= me->GetHealth())
            damage = me->GetHealth() > 1 ? uint32(me->GetHealth() - 1) : 0;
    }

    // Once its barrier breaks the spirit stops walking and fights the players around it; on the outer ledge it first
    // finishes its drop to the floor.
    void UpdateAI(uint32 diff) override
    {
        // On the outer ledge the descent is driven from here too: a leg a stun or a knockback cleared is issued again.
        if (_descending && me->IsAlive())
        {
            _descentCheckMs = _descentCheckMs > diff ? _descentCheckMs - diff : 0;
            if (!_descentCheckMs)
            {
                _descentCheckMs = 1000;
                MovementGeneratorType const motion = me->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE);
                if (motion != POINT_MOTION_TYPE && motion != EFFECT_MOTION_TYPE && !me->HasUnitState(UNIT_STATE_CONTROLLED))
                {
                    if (_atEdge)
                        me->GetMotionMaster()->MoveJump(POINT_LEDGE_DROP, _landing, NekzaliLedgeDropSpeed, 1.0f);
                    else
                        me->GetMotionMaster()->MovePoint(POINT_LEDGE_EDGE, _edge, true);
                    LogEncounter(me, DATA_NEKZALI, Trinity::StringFormat("Restless Amani {} at ({:.1f}, {:.1f}, {:.1f}) resumes its descent ({}, motion {})",
                        me->GetGUID().ToString(), me->GetPositionX(), me->GetPositionY(), me->GetPositionZ(), _atEdge ? "the drop" : "the walk to the edge",
                        uint32(motion)));
                }
            }
        }

        if (!_onFloor && me->IsAlive() && me->GetExactDist2d(_well) <= NekzaliArenaFloorYd)
        {
            _onFloor = true;
            LogEncounter(me, DATA_NEKZALI, Trinity::StringFormat("Restless Amani {} steps onto the arena floor at ({:.1f}, {:.1f}, {:.1f}), {:.1f} yd from the well, at {:.1f}% health",
                me->GetGUID().ToString(), me->GetPositionX(), me->GetPositionY(), me->GetPositionZ(), me->GetExactDist2d(_well), me->GetHealthPct()));
        }

        if (!_broken && !me->HasAura(SPELL_GRAVEBOUND_ADVANCE) && me->IsAlive())
        {
            _broken = true;
            LogEncounter(me, DATA_NEKZALI, Trinity::StringFormat("Restless Amani {} Gravebound Advance breaks {:.1f} yd from the well at {:.1f}% health: {}",
                me->GetGUID().ToString(), me->GetExactDist2d(_well), me->GetHealthPct(), _descending ? "on the outer ledge, it drops to the floor first" : "it stops walking"));
            if (!_descending)
                Fight();
        }
        if (_broken && !_descending)
            UpdateVictim();
    }

private:
    void WalkToWell(char const* how)
    {
        PathGenerator path(me);
        bool const built = path.CalculatePath(_well.GetPositionX(), _well.GetPositionY(), _well.GetPositionZ());
        LogEncounter(me, DATA_NEKZALI, Trinity::StringFormat("Restless Amani {} {} at ({:.1f}, {:.1f}, {:.1f}), {:.1f} yd from the well: path {} type {} over {} points, {:.1f} yd",
            me->GetGUID().ToString(), how, me->GetPositionX(), me->GetPositionY(), me->GetPositionZ(), me->GetExactDist2d(_well), built ? "built" : "failed",
            uint32(path.GetPathType()), path.GetPath().size(), path.GetPathLength()));
        me->GetMotionMaster()->MovePoint(POINT_WELL, _well, true);
    }

    void Fight()
    {
        me->GetMotionMaster()->Clear();
        me->StopMoving();
        me->SetWalk(false);
        me->SetReactState(REACT_AGGRESSIVE);
        if (Player* target = me->SelectNearestPlayer(40.0f))
            AttackStart(target);
    }

    // The ledge's edge on the line to the well and the first floor point past it whose navigation-mesh path reaches the
    // well. The outer ledge meets the floor in a slope of about 70 degrees, 7-8 yd high over 3 yd, which no walk takes:
    // the edge is the last ground sample before the ground falls NekzaliLedgeDropMin within NekzaliLedgeDropWindow yd.
    bool FindLedgeCrossing()
    {
        Map* map = me->GetMap();
        float const dist = me->GetExactDist2d(_well);
        if (dist < 1.0f)
            return false;
        float const ux = (_well.GetPositionX() - me->GetPositionX()) / dist;
        float const uy = (_well.GetPositionY() - me->GetPositionY()) / dist;
        float const angle = me->GetAbsoluteAngle(_well);
        std::vector<float> ground;
        float probeZ = me->GetPositionZ();
        for (float t = 0.0f; t <= NekzaliLedgeProbeRange && t < dist; t += NekzaliLedgeProbeStep)
        {
            float z = map->GetHeight(me->GetPhaseShift(), me->GetPositionX() + ux * t, me->GetPositionY() + uy * t, probeZ + 2.0f, true, 30.0f);
            if (z <= INVALID_HEIGHT)
                z = probeZ;
            ground.push_back(z);
            probeZ = z;
        }
        size_t const window = size_t(NekzaliLedgeDropWindow / NekzaliLedgeProbeStep);
        size_t edge = ground.size();
        for (size_t i = 0; i + 1 < ground.size() && edge == ground.size(); ++i)
            for (size_t j = i + 1; j < ground.size() && j <= i + window; ++j)
                if (ground[i] - ground[j] >= NekzaliLedgeDropMin)
                {
                    edge = i;
                    break;
                }
        if (edge == ground.size())
            return false;
        // From the first sample that sees the drop ahead, on to where the ground starts to fall.
        while (edge + 1 < ground.size() && ground[edge] - ground[edge + 1] < NekzaliLedgeFallStep)
            ++edge;
        float const edgeZ = ground[edge];
        float const back = std::max(0.0f, float(edge) * NekzaliLedgeProbeStep - NekzaliLedgeEdgeBackoff);
        float const ex = me->GetPositionX() + ux * back;
        float const ey = me->GetPositionY() + uy * back;
        _edge.Relocate(ex, ey, map->GetHeight(me->GetPhaseShift(), ex, ey, edgeZ + 2.0f, true, 30.0f), angle);
        // The landing: the first level floor sample NekzaliLedgeDropMin below the edge, NekzaliLedgeLandingPast on.
        for (size_t k = edge + 1; k + 1 < ground.size(); ++k)
        {
            if (edgeZ - ground[k] < NekzaliLedgeDropMin || std::fabs(ground[k] - ground[k + 1]) > NekzaliLedgeLevelStep)
                continue;
            float const t = float(k) * NekzaliLedgeProbeStep + NekzaliLedgeLandingPast;
            if (t >= dist)
                break;
            float const x = me->GetPositionX() + ux * t;
            float const y = me->GetPositionY() + uy * t;
            float const z = map->GetHeight(me->GetPhaseShift(), x, y, ground[k] + 2.0f, true, 10.0f);
            if (z <= INVALID_HEIGHT)
                continue;
            PathGenerator path(me);
            path.CalculatePath(x, y, z, _well.GetPositionX(), _well.GetPositionY(), _well.GetPositionZ());
            if (path.GetPathType() != PATHFIND_NORMAL)
                continue;
            _landing.Relocate(x, y, z, angle);
            return true;
        }
        return false;
    }

    ObjectGuid _boss;
    Position _well;
    Position _edge;
    Position _landing;
    bool _broken = false;
    bool _descending = false;
    bool _atEdge = false;
    bool _onFloor = false;
    uint32 _dropTries = 0;
    uint32 _descentCheckMs = 1000;
    uint32 _wellRetries = 0;
};

// 261908 - Latent Cultist: the spirit carries Nek'zali's area (1289985) clockwise round the Soulcoil Well on the circle it rose
// on; Entwined Step moves it to a new place on that circle.
struct npc_venomous_abyss_latent_cultist : public ScriptedAI
{
    npc_venomous_abyss_latent_cultist(Creature* creature) : ScriptedAI(creature) { }

    void IsSummonedBy(WorldObject* summoner) override
    {
        Creature const* boss = summoner->ToCreature();
        _well = boss ? boss->GetHomePosition() : me->GetPosition();
        me->SetReactState(REACT_PASSIVE);
        me->SetUnitFlag(UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_UNINTERACTIBLE);
        // The spirit walks on the floor: with gravity disabled the client plays its flying animation.
        me->SetDisableGravity(false);
        me->SetWalk(true);
        // Its area (42390) draws the spirit itself, a translucent cultist dancing in a necrotic pool: the unit's own
        // model is not shown.
        me->SetDisplayId(me->GetCreatureTemplate()->GetFirstInvisibleModel()->CreatureDisplayID);
        Orbit();
    }

    // The floor at (x, y) within a few yards of the spirit's rise height: the ground under parts of the hall is the
    // cavern floor far below, where the circle keeps the rise height.
    float FloorAt(float x, float y, float riseZ) const
    {
        float const floor = me->GetMap()->GetHeight(me->GetPhaseShift(), x, y, riseZ + 3.0f, true, 10.0f);
        return std::fabs(floor - riseZ) <= 3.0f ? floor : riseZ;
    }

    void Orbit()
    {
        float const radius = me->GetExactDist2d(_well);
        if (radius < 1.0f)
            return;
        float const speed = radius * LatentCultistOrbitRadPerSec;
        float const riseZ = me->GetPositionZ();
        Position const center = _well;
        me->GetMotionMaster()->Clear();
        me->GetMotionMaster()->LaunchMoveSpline([this, center, radius, riseZ, speed](Movement::MoveSplineInit& init)
        {
            constexpr uint8 StepCount = 36;
            float const step = -2.0f * float(M_PI) / StepCount; // clockwise seen from above
            float angle = center.GetAbsoluteAngle(me->GetPositionX(), me->GetPositionY());
            init.Path().reserve(StepCount + 1);
            init.Path().emplace_back(me->GetPositionX(), me->GetPositionY(), me->GetPositionZ());
            for (uint8 i = 0; i < StepCount; angle += step, ++i)
            {
                float const x = center.GetPositionX() + radius * std::cos(angle);
                float const y = center.GetPositionY() + radius * std::sin(angle);
                init.Path().emplace_back(x, y, FloorAt(x, y, riseZ));
            }
            init.SetCyclic();
            init.SetWalk(true);
            init.SetVelocity(speed);
        }, 0, MOTION_PRIORITY_NORMAL, EFFECT_MOTION_TYPE);
        LogEncounter(me, DATA_NEKZALI, Trinity::StringFormat("Latent Cultist {} walks round the well at ({:.1f}, {:.1f}): {:.1f} yd out, {:.2f} yd/s, gravity {}, display {} scale {:.2f}",
            me->GetGUID().ToString(), me->GetPositionX(), me->GetPositionY(), radius, speed, me->IsGravityDisabled() ? "off" : "on",
            me->GetDisplayId(), me->GetDisplayScale()));
    }

    void SetData(uint32 id, uint32 value) override
    {
        if (id != ACTION_LATENT_CULTIST_STEP)
            return;
        float const angle = float(value) / 1000.0f;
        float const radius = me->GetExactDist2d(_well);
        Position const dest(_well.GetPositionX() + radius * std::cos(angle), _well.GetPositionY() + radius * std::sin(angle), me->GetPositionZ());
        me->GetMotionMaster()->Clear();
        me->GetMotionMaster()->MovePoint(EntwinedStepPoint, dest, false, {}, EntwinedStepSpeed);
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type == POINT_MOTION_TYPE && id == EntwinedStepPoint)
            Orbit();
    }

    void UpdateAI(uint32 /*diff*/) override { }

private:
    static constexpr uint32 EntwinedStepPoint = 1;
    static constexpr float EntwinedStepSpeed = 14.0f;
    Position _well;
};

// 263050 - Echo of Jawae: Soul Transfer (15 s) with its blast along the line from the Echo to Nek'zali as it completes,
// then Hungering Pyre on a player 3 s later; it tethers Nek'zali while the Ritual of Awakening holds.
struct npc_venomous_abyss_echo_of_jawae : public ScriptedAI
{
    npc_venomous_abyss_echo_of_jawae(Creature* creature) : ScriptedAI(creature) { }

    enum Events : uint32
    {
        EVENT_HUNGERING_PYRE = 1,
        EVENT_SOUL_TRANSFER_WARNING
    };

    void IsSummonedBy(WorldObject* summoner) override
    {
        _boss = summoner->GetGUID();
        // Rooted where it is summoned, it swings at its tank when the tank stands in reach.
        me->SetReactState(REACT_AGGRESSIVE);
        me->SetControlled(true, UNIT_STATE_ROOT);
        // No crowd control lands on an Echo: in retail raid finder kills the raid's area stuns land on the Restless
        // Amani beside it but never on it, and every Hungering Pyre completes.
        ApplyNekzaliCrowdControlImmunity(me);
        if (!_dormant)
            DoZoneInCombat();
    }

    void DoAction(int32 action) override
    {
        if (_boss.IsEmpty())
            if (TempSummon const* summon = me->ToTempSummon())
                _boss = summon->GetSummonerGUID();
        Unit* boss = ObjectAccessor::GetUnit(*me, _boss);

        // The second Echo stands beside the well and tethers her, but takes no damage and is no target until it wakes.
        if (action == ACTION_ECHO_DORMANT)
        {
            _dormant = true;
            me->SetImmuneToAll(true);
            me->SetUninteractible(true);
            return;
        }

        if (action == ACTION_ECHO_TETHER)
        {
            if (!boss)
                return;
            // Each Echo draws its own tether to Nek'zali: the first summoned one 1295196, the other 1306178.
            uint32 const beam = boss->HasAura(SPELL_TETHER_BEAM_FIRST) ? SPELL_TETHER_BEAM_SECOND : SPELL_TETHER_BEAM_FIRST;
            me->CastSpell(boss, beam, Triggered());
            LogAbility(me, DATA_NEKZALI, beam, boss, Trinity::StringFormat("tether {} from {:.1f} yd", boss->HasAura(beam, me->GetGUID()) ? "held" : "missing",
                me->GetExactDist2d(boss)));
            return;
        }

        if (_dormant)
        {
            _dormant = false;
            me->SetUninteractible(false);
            me->SetImmuneToAll(false);
            DoZoneInCombat();
        }
        LogAbility(me, DATA_NEKZALI, SPELL_SOUL_TRANSFER, boss);
        me->CastSpell(boss ? boss : me, SPELL_SOUL_TRANSFER, CastSpellExtraArgs());
        // Hungering Pyre begins 3 s after the 15 s Soul Transfer completes; a cast begun while Soul Transfer still
        // casts fails.
        _events.ScheduleEvent(EVENT_HUNGERING_PYRE, NekzaliTimers::EchoPyre);
        _events.ScheduleEvent(EVENT_SOUL_TRANSFER_WARNING, 15s - SoulTransferWarning);
    }

    // The line Soul Transfer's surge runs along: from the Echo to Nek'zali (to the Echo's facing without her).
    void SoulTransferLine(float& length, float& facing) const
    {
        length = 0.0f;
        facing = me->GetOrientation();
        if (Unit const* boss = ObjectAccessor::GetUnit(*me, _boss))
        {
            length = me->GetExactDist2d(boss);
            facing = me->GetAbsoluteAngle(boss);
        }
    }

    // Soul Transfer completes: its surge strikes the players standing in the line from the Echo to Nek'zali.
    void OnSpellCast(SpellInfo const* spell) override
    {
        if (spell->Id != SPELL_SOUL_TRANSFER)
            return;
        float length = 0.0f;
        float facing = 0.0f;
        SoulTransferLine(length, facing);
        std::list<Player*> players;
        me->GetPlayerListInGrid(players, length + SoulTransferHalfWidth);
        std::string names;
        uint32 struck = 0;
        for (Player* player : players)
        {
            if (!player->IsAlive() || player->IsGameMaster() || !me->IsValidAttackTarget(player))
                continue;
            float const dx = player->GetPositionX() - me->GetPositionX();
            float const dy = player->GetPositionY() - me->GetPositionY();
            float const along = dx * std::cos(facing) + dy * std::sin(facing);
            float const across = -dx * std::sin(facing) + dy * std::cos(facing);
            float const reach = player->GetCombatReach();
            if (along < -reach || along > length + reach || std::fabs(across) > SoulTransferHalfWidth + reach)
                continue;
            me->CastSpell(player, SPELL_SOUL_TRANSFER_BLAST, Triggered());
            names += Trinity::StringFormat(" {}", player->GetName());
            ++struck;
        }
        LogAbility(me, DATA_NEKZALI, SPELL_SOUL_TRANSFER_BLAST, nullptr, Trinity::StringFormat(
            "Soul Transfer completes: {} player(s) in the {:.1f} yd line {:.0f} yd wide to Nek'zali struck{}",
            struck, length, 2.0f * SoulTransferHalfWidth, names));
    }

    void UpdateAI(uint32 diff) override
    {
        // A dormant Echo has no hostiles and must not evade.
        if (_dormant)
            return;
        UpdateVictim();
        _events.Update(diff);
        uint32 const eventId = _events.ExecuteEvent();
        if (eventId == EVENT_SOUL_TRANSFER_WARNING)
        {
            // The beam from the Echo to Nek'zali, which the surge runs along as Soul Transfer completes, is announced to the
            // bots as a line, as players see the beam and its cast bar.
            if (me->HasUnitState(UNIT_STATE_CASTING))
            {
                float length = 0.0f;
                float facing = 0.0f;
                SoulTransferLine(length, facing);
                BotHazard::NotePendingLine(me, length, SoulTransferHalfWidth, facing, SPELL_SOUL_TRANSFER_BLAST,
                    uint32(SoulTransferWarning.count()));
            }
            return;
        }
        if (eventId != EVENT_HUNGERING_PYRE)
            return;

        // Hungering Pyre lands on the Echo's tank (the player at the top of its threat list).
        Unit* target = SelectTarget(SelectTargetMethod::MaxThreat, 0, 100.0f, true);
        if (!target)
        {
            std::list<Player*> players;
            me->GetPlayerListInGrid(players, 100.0f);
            if (!players.empty())
                target = Trinity::Containers::SelectRandomContainerElement(players);
        }
        if (Creature* boss = ObjectAccessor::GetCreature(*me, _boss))
            boss->AI()->DoAction(ACTION_NEKZALI_HUNGERING_PYRE);
        LogAbility(me, DATA_NEKZALI, SPELL_HUNGERING_PYRE_MARK, target);
        me->CastSpell(target ? target : me, SPELL_HUNGERING_PYRE_MARK, Triggered());
        SpellCastResult const result = target ? me->CastSpell(target, SPELL_HUNGERING_PYRE_CAST, CastSpellExtraArgs()) : SPELL_FAILED_BAD_TARGETS;
        LogAbility(me, DATA_NEKZALI, SPELL_HUNGERING_PYRE_CAST, target, Trinity::StringFormat("cast result {}", uint32(result)));
    }

private:
    // The beam's half width: no source gives it; 3 yd each side of the line.
    static constexpr float SoulTransferHalfWidth = 3.0f;
    static constexpr Milliseconds SoulTransferWarning = 3000ms;
    ObjectGuid _boss;
    EventMap _events;
    bool _dormant = false;
};

// 258557 - Breath of Ula'tek, 258558 - Blood of Ula'tek (Entombed Sentinels, DungeonEncounter 3445), Normal abilities.
// Each stage lasts until Vitriolic Stasis (46.3 s into the first stage, 90 s into every later one); the 30 s stasis
// starts the next stage. Blood of Ula'tek goes berserk 600 s after the pull.
struct boss_entombed_sentinel : public VenomousAbyssBossAI
{
    boss_entombed_sentinel(Creature* creature) : VenomousAbyssBossAI(creature) { }

    enum Events : uint32
    {
        EVENT_EMPOWERING_SLAM = 1,
        EVENT_VENOM_COAGULATION,
        EVENT_TOXIC_DROPLETS,
        EVENT_BLOODVENOM_INJECTION,
        EVENT_UNSTABLE_MIASMA,
        EVENT_BLIGHTED_BLOOD,
        EVENT_VITRIOLIC_STASIS,
        EVENT_STASIS_END,
        EVENT_BERSERK
    };

    bool IsBlood() const { return me->GetEntry() == BOSS_BLOOD_OF_ULATEK; }

    void Reset() override
    {
        _Reset();
        _stage = 1;
        _berserk.Reset();
    }

    void JustEngagedWith(Unit* who) override
    {
        VenomousAbyssBossAI::JustEngagedWith(who);
        ScheduleStage();
        if (IsBlood())
            _berserk.ScheduleEvent(EVENT_BERSERK, 600s);
    }

    void ScheduleStage()
    {
        bool const first = _stage == 1;
        if (IsBlood())
        {
            events.ScheduleEvent(EVENT_BLOODVENOM_INJECTION, first ? 6700ms : 6100ms);
            events.ScheduleEvent(EVENT_UNSTABLE_MIASMA, first ? 16900ms : 15900ms);
            events.ScheduleEvent(EVENT_BLIGHTED_BLOOD, first ? 41s : 40s);
        }
        else
        {
            events.ScheduleEvent(EVENT_EMPOWERING_SLAM, first ? 4800ms : 3800ms);
            events.ScheduleEvent(EVENT_VENOM_COAGULATION, first ? 10800ms : 9800ms);
            events.ScheduleEvent(EVENT_TOXIC_DROPLETS, first ? 13200ms : 12200ms);
        }
        events.ScheduleEvent(EVENT_VITRIOLIC_STASIS, first ? 46300ms : 90s);
    }

    void UpdateAI(uint32 diff) override
    {
        // The timeline runs for as long as the encounter does, also while the Sentinel has no victim to melee.
        if (!UpdateVictim() && !me->IsEngaged())
            return;

        if (!_stalled && !me->GetVictim())
        {
            TC_LOG_INFO("scripts.venomous_abyss", "The Venomous Abyss: [3445 t={:.1f}s] {} ({}) has no victim while engaged",
                instance->GetData(DATA_ENCOUNTER_ELAPSED + DATA_ENTOMBED_SENTINELS) / 1000.0f, me->GetName(), me->GetEntry());
            _stalled = true;
        }
        else if (me->GetVictim())
            _stalled = false;

        _berserk.Update(diff);
        if (_berserk.ExecuteEvent() == EVENT_BERSERK)
            Cast(SPELL_BERSERK, me, true);

        events.Update(diff);

        while (uint32 eventId = events.ExecuteEvent())
        {
            if (eventId != EVENT_VITRIOLIC_STASIS && eventId != EVENT_STASIS_END && DelayWhileCasting(eventId))
                continue;

            switch (eventId)
            {
                case EVENT_EMPOWERING_SLAM:
                    Cast(SPELL_EMPOWERING_SLAM, TankTarget(), false);
                    events.ScheduleEvent(EVENT_EMPOWERING_SLAM, 21900ms);
                    break;
                case EVENT_VENOM_COAGULATION:
                    Cast(SPELL_VENOM_COAGULATION, me, false);
                    events.ScheduleEvent(EVENT_VENOM_COAGULATION, 52200ms);
                    break;
                case EVENT_TOXIC_DROPLETS:
                    Cast(SPELL_TOXIC_DROPLETS, me, false);
                    events.ScheduleEvent(EVENT_TOXIC_DROPLETS, 32800ms);
                    break;
                case EVENT_BLOODVENOM_INJECTION:
                    Cast(SPELL_BLOODVENOM_INJECTION, TankTarget(), false);
                    events.ScheduleEvent(EVENT_BLOODVENOM_INJECTION, 21900ms);
                    break;
                case EVENT_UNSTABLE_MIASMA:
                    Cast(SPELL_UNSTABLE_MIASMA, me, false);
                    events.ScheduleEvent(EVENT_UNSTABLE_MIASMA, 41200ms);
                    break;
                case EVENT_BLIGHTED_BLOOD:
                    Cast(SPELL_BLIGHTED_BLOOD, me, false);
                    break;
                case EVENT_VITRIOLIC_STASIS:
                    events.Reset();
                    me->InterruptNonMeleeSpells(false);
                    Cast(IsBlood() ? SPELL_VITRIOLIC_STASIS_BLOOD : SPELL_VITRIOLIC_STASIS_BREATH, me, true,
                        Trinity::StringFormat("stage {} ends", _stage));
                    events.ScheduleEvent(EVENT_STASIS_END, 30s);
                    break;
                case EVENT_STASIS_END:
                    ++_stage;
                    TC_LOG_INFO("scripts.venomous_abyss", "The Venomous Abyss: [3445 t={:.1f}s] {} ({}) stage {} begins",
                        instance->GetData(DATA_ENCOUNTER_ELAPSED + DATA_ENTOMBED_SENTINELS) / 1000.0f, me->GetName(), me->GetEntry(), _stage);
                    ScheduleStage();
                    break;
                default:
                    break;
            }
        }
    }

    Unit* TankTarget()
    {
        return me->GetVictim() ? me->GetVictim() : SelectTarget(SelectTargetMethod::MaxThreat, 0);
    }

private:
    uint32 _stage = 1;
    bool _stalled = false;
    EventMap _berserk;
};

// 260766 - Venom Coagulation: forms where Venom Coagulation lands and fights; 5.8 s later its periodic aura starts.
struct npc_venomous_abyss_venom_coagulation : public ScriptedAI
{
    npc_venomous_abyss_venom_coagulation(Creature* creature) : ScriptedAI(creature) { }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        DoZoneInCombat();
        _scheduled = true;
        _timer = 5800;
    }

    void UpdateAI(uint32 diff) override
    {
        if (_scheduled)
        {
            if (_timer <= diff)
            {
                _scheduled = false;
                LogAbility(me, DATA_ENTOMBED_SENTINELS, SPELL_VENOM_COAGULATION_AURA, me);
                me->CastSpell(me, SPELL_VENOM_COAGULATION_AURA, Triggered());
            }
            else
                _timer -= diff;
        }
        ScriptedAI::UpdateAI(diff);
    }

private:
    bool _scheduled = false;
    uint32 _timer = 0;
};

// 261835 - First Mate Nama, 261843 - Scrollsage Iku, 261848 - Trader Gebbo (The Lost Explorers, DungeonEncounter 3497),
// Normal abilities. Each explorer runs its Stage One timeline for the whole fight; Mor'zahi's Command empowers one of
// them (ACTION_EMPOWER): the explorer stands still for 4 s while Mor'zahi's will takes hold, then adds its empowered
// kit (Iku Frostfire Volley, Nama Mighty Thud, Gebbo Mushroom Toss and Explosive Surprise) for 50 s and returns to
// Stage One. The three explorers share one health pool: the damage one takes is dealt to the other two.
namespace LostExplorersTimers
{
    // Scrollsage Iku.
    constexpr Milliseconds IceboundFirst = 0ms;
    constexpr Milliseconds IceboundFirstRepeat = 36s;
    constexpr Milliseconds IceboundRepeat = 24s;
    constexpr Milliseconds BlinkNovaFirst = 10s;
    constexpr Milliseconds BlinkNovaRepeat = 31s;
    constexpr Milliseconds ShardsFirst = 30s;
    constexpr Milliseconds ShardsRepeat = 63s;
    // First Mate Nama.
    constexpr Milliseconds ShellSpinFirst = 18s;
    constexpr Milliseconds ShellSpinRepeat = 15500ms;
    // Trader Gebbo: two throws 4 s apart, the next pair 31 s after the first.
    constexpr Milliseconds JunkFirst = 20s;
    constexpr Milliseconds JunkPairGap = 4s;
    constexpr Milliseconds JunkPairRepeat = 27s;
    constexpr Milliseconds JunkFishFirst = 28s;
    constexpr Milliseconds JunkFishRepeat = 62s;
    // The fight the bot plan projects: one stage to the kill (Mor'zahi's Command empowers one explorer at a time and leaves
    // the others' timelines running).
    constexpr Milliseconds StageOneExpected = 180s;
}

struct boss_lost_explorer : public VenomousAbyssBossAI, public ScriptedPullTimeline
{
    boss_lost_explorer(Creature* creature) : VenomousAbyssBossAI(creature) { }

    // The whole encounter, the three explorers' timelines from the pull: each explorer declares all three, so the plan reads
    // the same from whichever explorer it finds first.
    void GetPullTimeline(std::vector<PlannedPhase>& phases, std::vector<PlannedCast>& casts) const override
    {
        using namespace LostExplorersTimers;
        phases.push_back({ STAGE_ONE, "Stage One", PhaseStart::Pull, 0.0f, StageOneExpected, {} });
        // Icebound Flames at the pull, 36 s later, then every 24 s: the first cast apart, the rest one repeat.
        casts.push_back({ STAGE_ONE, SPELL_ICEBOUND_FLAMES, BOSS_SCROLLSAGE_IKU, IceboundFirst, {} });
        casts.push_back({ STAGE_ONE, SPELL_ICEBOUND_FLAMES, BOSS_SCROLLSAGE_IKU, IceboundFirst + IceboundFirstRepeat, { IceboundRepeat } });
        casts.push_back({ STAGE_ONE, SPELL_BLINK_NOVA, BOSS_SCROLLSAGE_IKU, BlinkNovaFirst, { BlinkNovaRepeat } });
        casts.push_back({ STAGE_ONE, SPELL_SHREDDING_SHARDS, BOSS_SCROLLSAGE_IKU, ShardsFirst, { ShardsRepeat } });
        casts.push_back({ STAGE_ONE, SPELL_SHELL_SPIN, BOSS_FIRST_MATE_NAMA, ShellSpinFirst, { ShellSpinRepeat } });
        casts.push_back({ STAGE_ONE, SPELL_THROW_JUNK, BOSS_TRADER_GEBBO, JunkFirst, { JunkPairGap, JunkPairRepeat } });
        casts.push_back({ STAGE_ONE, SPELL_THROW_JUNK_FISH, BOSS_TRADER_GEBBO, JunkFishFirst, { JunkFishRepeat } });
    }

    uint8 CurrentPullPhase() const override { return me->IsEngaged() ? uint8(STAGE_ONE) : 0; }

    enum Events : uint32
    {
        EVENT_ICEBOUND_FLAMES = 1,
        EVENT_BLINK_NOVA,
        EVENT_SHREDDING_SHARDS,
        EVENT_SHARD_HIT,
        EVENT_SHELL_SPIN,
        EVENT_THROW_JUNK,
        EVENT_THROW_JUNK_LANDS,
        EVENT_THROW_JUNK_FISH,
        EVENT_THROW_JUNK_FISH_LANDS,
        EVENT_EMPOWERED,
        EVENT_EMPOWERED_KIT,
        EVENT_MUSHROOMS_LAND,
        EVENT_EXPLOSIVE_SURPRISE,
        EVENT_MIGHTY_THUD_LANDS,
        EVENT_EMPOWER_ENDS
    };

    static constexpr uint32 GroupEmpowered = 1;

    enum Stage : uint8
    {
        STAGE_ONE = 1,
        STAGE_EMPOWERED
    };

    void Reset() override
    {
        _Reset();
        KeepPoolFromRegenerating();
        _stage = STAGE_ONE;
        _iceboundCount = 0;
        _poolDecile = 10;
        _junkCount = 0;
        _shardHits = 0;
        _thuds = 0;
        me->SetReactState(REACT_AGGRESSIVE);
    }

    static char const* StageName(uint8 stage) { return stage == STAGE_EMPOWERED ? "Empowered" : "Stage One"; }

    void LogStage(uint8 stage, bool pull = false)
    {
        LogEncounter(me, DATA_LOST_EXPLORERS, Trinity::StringFormat("{} ({}) stage {} -> {} at {:.1f}% health", me->GetName(), me->GetEntry(),
            pull ? "pull" : StageName(_stage), StageName(stage), me->GetHealthPct()));
        _stage = stage;
    }

    void JustEngagedWith(Unit* who) override
    {
        VenomousAbyssBossAI::JustEngagedWith(who);
        LogStage(STAGE_ONE, true);
        switch (me->GetEntry())
        {
            case BOSS_SCROLLSAGE_IKU:
                events.ScheduleEvent(EVENT_ICEBOUND_FLAMES, LostExplorersTimers::IceboundFirst);
                events.ScheduleEvent(EVENT_BLINK_NOVA, LostExplorersTimers::BlinkNovaFirst);
                events.ScheduleEvent(EVENT_SHREDDING_SHARDS, LostExplorersTimers::ShardsFirst);
                break;
            case BOSS_FIRST_MATE_NAMA:
                events.ScheduleEvent(EVENT_SHELL_SPIN, LostExplorersTimers::ShellSpinFirst);
                break;
            case BOSS_TRADER_GEBBO:
                events.ScheduleEvent(EVENT_THROW_JUNK, LostExplorersTimers::JunkFirst);
                events.ScheduleEvent(EVENT_THROW_JUNK_FISH, LostExplorersTimers::JunkFishFirst);
                break;
            default:
                break;
        }
    }

    // The damage this explorer takes is dealt to each other living explorer in proportion to its maximum health; the
    // damage an explorer receives that way is not forwarded again.
    void DamageTaken(Unit* attacker, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        if (!damage || ReceivingSharedDamage())
            return;
        for (VenomousAbyssBoss const& boss : VenomousAbyssBosses)
        {
            if (boss.BossId != DATA_LOST_EXPLORERS || boss.Entry == me->GetEntry())
                continue;
            Creature* partner = instance->GetCreature(boss.Slot);
            if (!partner || partner == me || !partner->IsAlive())
                continue;
            uint32 const forwarded = uint32(std::min<uint64>(uint64(damage) * partner->GetMaxHealth() / std::max<uint64>(me->GetMaxHealth(), 1),
                partner->GetHealth()));
            if (forwarded)
                DealForwardedDamage(attacker, partner, forwarded);
        }
        uint64 const left = me->GetHealth() > damage ? me->GetHealth() - damage : 0;
        uint8 const decile = uint8(left * 10 / std::max<uint64>(me->GetMaxHealth(), 1));
        if (decile < _poolDecile)
        {
            _poolDecile = decile;
            LogEncounter(me, DATA_LOST_EXPLORERS, Trinity::StringFormat("shared health: {} ({}) at {:.1f}% health ({} of {})", me->GetName(),
                me->GetEntry(), left * 100.0f / std::max<uint64>(me->GetMaxHealth(), 1), left, me->GetMaxHealth()));
        }
    }

    void JustSummoned(Creature* summon) override
    {
        // The junk and the mushrooms are not fighters: they only land, wait and burst.
        summons.Summon(summon);
    }

    void DoAction(int32 action) override
    {
        if (action != ACTION_EMPOWER || !me->IsAlive() || !me->IsEngaged())
            return;

        events.CancelEventGroup(GroupEmpowered);
        LogStage(STAGE_EMPOWERED);
        me->InterruptNonMeleeSpells(false);
        me->AttackStop();
        me->SetReactState(REACT_PASSIVE);
        events.DelayEvents(4s);
        events.ScheduleEvent(EVENT_EMPOWERED, 4s, GroupEmpowered);
        events.ScheduleEvent(EVENT_EMPOWER_ENDS, 50s, GroupEmpowered);
    }

    Unit* TankTarget()
    {
        return me->GetVictim() ? me->GetVictim() : SelectTarget(SelectTargetMethod::MaxThreat, 0);
    }

    Unit* RandomTarget()
    {
        if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 100.0f, true))
            return target;
        return RandomPlayer(me, 100.0f);
    }

    // Each piece is a missile (1291934, 1306137, 1292105) whose impact damages the players around it and leaves the
    // object (Useless Junk, Bouncy Mushroom) on the floor.
    void LandPieces(uint32 pieceSpell, uint32 count)
    {
        for (uint32 i = 0; i < count; ++i)
        {
            Unit* target = pieceSpell == SPELL_MUSHROOM_TOSS_PIECE ? nullptr : RandomTarget();
            Position const pos = target ? RandomFloorPoint(me, target->GetPosition(), 0.0f, 4.0f) : RandomFloorPoint(me, me->GetPosition(), 5.0f, 20.0f);
            LogAbility(me, DATA_LOST_EXPLORERS, pieceSpell, target);
            NotePieceLanding(pieceSpell, pos);
            me->CastSpell(pos, pieceSpell, Triggered());
        }
    }

    // The landing point of a thrown piece is marked on the floor for its flight (the missile's own delay: distance over
    // speed, the launch delay added), at the radius of the area spell the missile triggers there.
    void NotePieceLanding(uint32 pieceSpell, Position const& pos)
    {
        SpellInfo const* info = sSpellMgr->GetSpellInfo(pieceSpell, me->GetMap()->GetDifficultyID());
        if (!info)
            return;
        uint32 areaSpell = 0;
        for (SpellEffectInfo const& effect : info->GetEffects())
            if (effect.IsEffect(SPELL_EFFECT_TRIGGER_MISSILE) && effect.TriggerSpell)
                areaSpell = effect.TriggerSpell;
        if (!areaSpell)
            return;
        float seconds = info->LaunchDelay;
        if (info->HasAttribute(SPELL_ATTR9_MISSILE_SPEED_IS_DELAY_IN_SEC))
            seconds += std::max(info->Speed, info->MinDuration);
        else if (info->Speed > 0.0f)
            seconds += std::max(me->GetExactDist2d(pos) / info->Speed, info->MinDuration);
        BotHazard::NotePendingImpact(me, pos.GetPositionX(), pos.GetPositionY(), BotHazard::GetAreaSpellRadius(areaSpell, me),
            areaSpell, uint32(seconds * 1000.0f));
    }

    void UpdateAI(uint32 diff) override
    {
        // The timeline runs for as long as the encounter does, also while the explorer stands still under Mor'zahi's Command.
        if (!UpdateVictim() && !me->IsEngaged())
            return;

        events.Update(diff);

        while (uint32 eventId = events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_ICEBOUND_FLAMES:
                    if (DelayWhileCasting(eventId))
                        break;
                    Cast(SPELL_ICEBOUND_FLAMES, RandomTarget(), false);
                    // 0 s, 36 s, then every 24 s.
                    events.ScheduleEvent(EVENT_ICEBOUND_FLAMES, _iceboundCount++ == 0 ? LostExplorersTimers::IceboundFirstRepeat
                        : LostExplorersTimers::IceboundRepeat);
                    break;
                case EVENT_BLINK_NOVA:
                    if (DelayWhileCasting(eventId))
                        break;
                    Cast(SPELL_BLINK_NOVA_MARK, me, true);
                    Cast(SPELL_BLINK_NOVA, me, false);
                    events.ScheduleEvent(EVENT_BLINK_NOVA, LostExplorersTimers::BlinkNovaRepeat);
                    break;
                case EVENT_SHREDDING_SHARDS:
                    if (DelayWhileCasting(eventId))
                        break;
                    Cast(SPELL_SHREDDING_SHARDS, me, true);
                    _shardHits = 0;
                    events.ScheduleEvent(EVENT_SHARD_HIT, 500ms);
                    events.ScheduleEvent(EVENT_SHREDDING_SHARDS, LostExplorersTimers::ShardsRepeat);
                    break;
                case EVENT_SHARD_HIT:
                    if (Unit* tank = TankTarget())
                        Cast(SPELL_SHREDDING_SHARDS_HIT, tank, true);
                    if (++_shardHits < 7)
                        events.ScheduleEvent(EVENT_SHARD_HIT, 500ms);
                    break;
                case EVENT_SHELL_SPIN:
                    if (DelayWhileCasting(eventId))
                        break;
                    Cast(SPELL_SHELL_SPIN, RandomTarget(), false);
                    events.ScheduleEvent(EVENT_SHELL_SPIN, LostExplorersTimers::ShellSpinRepeat);
                    break;
                case EVENT_THROW_JUNK:
                    if (DelayWhileCasting(eventId))
                        break;
                    Cast(SPELL_THROW_JUNK, me, false);
                    events.ScheduleEvent(EVENT_THROW_JUNK_LANDS, 3s);
                    // Two throws 4 s apart, then the next pair 31 s after the first.
                    events.ScheduleEvent(EVENT_THROW_JUNK, (_junkCount++ % 2) ? LostExplorersTimers::JunkPairRepeat : LostExplorersTimers::JunkPairGap);
                    break;
                case EVENT_THROW_JUNK_LANDS:
                    LandPieces(SPELL_THROW_JUNK_PIECE, 7);
                    break;
                case EVENT_THROW_JUNK_FISH:
                    if (DelayWhileCasting(eventId))
                        break;
                    Cast(SPELL_THROW_JUNK_FISH, me, false);
                    events.ScheduleEvent(EVENT_THROW_JUNK_FISH_LANDS, 3s);
                    events.ScheduleEvent(EVENT_THROW_JUNK_FISH, LostExplorersTimers::JunkFishRepeat);
                    break;
                case EVENT_THROW_JUNK_FISH_LANDS:
                    LandPieces(SPELL_THROW_JUNK_FISH_PIECE, 1);
                    break;
                case EVENT_EMPOWERED:
                    me->SetReactState(REACT_AGGRESSIVE);
                    if (Unit* victim = SelectTarget(SelectTargetMethod::MaxThreat, 0))
                        AttackStart(victim);
                    events.ScheduleEvent(EVENT_EMPOWERED_KIT, 1s, GroupEmpowered);
                    break;
                case EVENT_EMPOWERED_KIT:
                    if (DelayWhileCasting(eventId))
                        break;
                    switch (me->GetEntry())
                    {
                        case BOSS_SCROLLSAGE_IKU:
                            Cast(SPELL_FROSTFIRE_VOLLEY, me, true);
                            Cast(SPELL_FROSTFIRE_VOLLEY_BOLTS, me, true);
                            events.ScheduleEvent(EVENT_EMPOWERED_KIT, 16s, GroupEmpowered);
                            break;
                        case BOSS_FIRST_MATE_NAMA:
                            Cast(SPELL_MIGHTY_THUD, me, false);
                            _thuds = 0;
                            events.ScheduleEvent(EVENT_MIGHTY_THUD_LANDS, 10s, GroupEmpowered);
                            events.ScheduleEvent(EVENT_EMPOWERED_KIT, 32s, GroupEmpowered);
                            break;
                        case BOSS_TRADER_GEBBO:
                            Cast(SPELL_MUSHROOM_TOSS, me, false);
                            events.ScheduleEvent(EVENT_MUSHROOMS_LAND, 7s, GroupEmpowered);
                            events.ScheduleEvent(EVENT_EXPLOSIVE_SURPRISE, 10s, GroupEmpowered);
                            events.ScheduleEvent(EVENT_EMPOWERED_KIT, 32s, GroupEmpowered);
                            break;
                        default:
                            break;
                    }
                    break;
                case EVENT_MUSHROOMS_LAND:
                    LandPieces(SPELL_MUSHROOM_TOSS_PIECE, 13);
                    break;
                case EVENT_EXPLOSIVE_SURPRISE:
                    if (DelayWhileCasting(eventId))
                        break;
                    Cast(SPELL_EXPLOSIVE_SURPRISE, me, true);
                    Cast(SPELL_EXPLOSIVE_SURPRISE_CAST, RandomTarget(), false);
                    break;
                case EVENT_MIGHTY_THUD_LANDS:
                {
                    Cast(SPELL_MIGHTY_THUD_IMPACT, me, true);
                    Cast(SPELL_MIGHTY_THUD_SHOCKWAVE, me, true);
                    Cast(SPELL_MIGHTY_THUD_LEAP, RandomTarget(), true);
                    if (++_thuds < 3)
                        events.ScheduleEvent(EVENT_MIGHTY_THUD_LANDS, 2s, GroupEmpowered);
                    break;
                }
                case EVENT_EMPOWER_ENDS:
                    events.CancelEventGroup(GroupEmpowered);
                    LogStage(STAGE_ONE);
                    break;
                default:
                    break;
            }
        }
    }

private:
    uint8 _stage = STAGE_ONE;
    uint32 _iceboundCount = 0;
    uint32 _junkCount = 0;
    uint32 _shardHits = 0;
    uint32 _thuds = 0;
    uint8 _poolDecile = 10;
};

// An encounter add of The Lost Explorers the instance places at the pull: it keeps no threat list, cannot be attacked
// and runs its own timeline until the encounter ends.
struct npc_lost_explorers_watcher : public ScriptedAI
{
    npc_lost_explorers_watcher(Creature* creature) : ScriptedAI(creature) { }

    void InitializeAI() override
    {
        ScriptedAI::InitializeAI();
        me->SetReactState(REACT_PASSIVE);
        me->SetUninteractible(true);
    }

    void EnterEvadeMode(EvadeReason /*why*/) override { }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);
        while (uint32 eventId = _events.ExecuteEvent())
            ExecuteEvent(eventId);
    }

    virtual void ExecuteEvent(uint32 eventId) = 0;

protected:
    EventMap _events;
};

// 261584 - Mor'zahi: Final Ascension from the pull; at 60 s the Final Ascension channel, then every 60 s Mor'zahi's
// Command empowers one explorer: each explorer once, then never the same one twice in a row.
struct npc_lost_explorers_morzahi : public npc_lost_explorers_watcher
{
    npc_lost_explorers_morzahi(Creature* creature) : npc_lost_explorers_watcher(creature) { }

    enum Events : uint32
    {
        EVENT_FINAL_ASCENSION = 1,
        EVENT_COMMAND
    };

    void DoAction(int32 action) override
    {
        if (action != ACTION_ENCOUNTER_START)
            return;
        LogAbility(me, DATA_LOST_EXPLORERS, SPELL_FINAL_ASCENSION_AURA, me);
        me->CastSpell(me, SPELL_FINAL_ASCENSION_AURA, Triggered());
        _events.ScheduleEvent(EVENT_FINAL_ASCENSION, 60s);
        _events.ScheduleEvent(EVENT_COMMAND, 61s);
    }

    void ExecuteEvent(uint32 eventId) override
    {
        switch (eventId)
        {
            case EVENT_FINAL_ASCENSION:
                LogAbility(me, DATA_LOST_EXPLORERS, SPELL_FINAL_ASCENSION, me);
                me->CastSpell(me, SPELL_FINAL_ASCENSION, CastSpellExtraArgs(TRIGGERED_IGNORE_POWER_COST));
                break;
            case EVENT_COMMAND:
            {
                InstanceScript* instance = me->GetInstanceScript();
                std::vector<Creature*> explorers;
                for (uint32 slot : { DATA_CREATURE_IKU, DATA_CREATURE_NAMA, DATA_CREATURE_GEBBO })
                    if (Creature* explorer = instance ? instance->GetCreature(slot) : nullptr)
                        if (explorer->IsAlive() && explorer->IsEngaged())
                            explorers.push_back(explorer);
                // An explorer Mor'zahi has not commanded yet goes first, and never the same one twice in a row.
                if (std::any_of(explorers.begin(), explorers.end(), [this](Creature const* explorer) { return !_commanded.contains(explorer->GetEntry()); }))
                    std::erase_if(explorers, [this](Creature const* explorer) { return _commanded.contains(explorer->GetEntry()); });
                else if (explorers.size() > 1)
                    std::erase_if(explorers, [this](Creature const* explorer) { return explorer->GetEntry() == _last; });
                if (!explorers.empty())
                {
                    Creature* explorer = Trinity::Containers::SelectRandomContainerElement(explorers);
                    uint32 const spell = explorer->GetEntry() == BOSS_SCROLLSAGE_IKU ? SPELL_MORZAHIS_COMMAND_IKU
                        : explorer->GetEntry() == BOSS_FIRST_MATE_NAMA ? SPELL_MORZAHIS_COMMAND_NAMA : SPELL_MORZAHIS_COMMAND_GEBBO;
                    LogAbility(me, DATA_LOST_EXPLORERS, spell, explorer);
                    me->AddAura(spell, explorer);
                    _last = explorer->GetEntry();
                    _commanded.insert(_last);
                    explorer->AI()->DoAction(ACTION_EMPOWER);
                }
                _events.ScheduleEvent(EVENT_COMMAND, 60s);
                break;
            }
            default:
                break;
        }
    }

private:
    uint32 _last = 0;
    std::set<uint32> _commanded;
};

// 262030 - Hoji: every 7.3 s Hoji turns on a player and breathes shadow in a cone at them.
struct npc_lost_explorers_hoji : public npc_lost_explorers_watcher
{
    npc_lost_explorers_hoji(Creature* creature) : npc_lost_explorers_watcher(creature) { }

    enum Events : uint32
    {
        EVENT_TURN = 1,
        EVENT_BREATH,
        EVENT_BREATH_LANDS
    };

    void DoAction(int32 action) override
    {
        if (action == ACTION_ENCOUNTER_START)
            _events.ScheduleEvent(EVENT_TURN, 1500ms);
    }

    void ExecuteEvent(uint32 eventId) override
    {
        switch (eventId)
        {
            case EVENT_TURN:
                if (Player* target = RandomPlayer(me, 80.0f))
                {
                    _target = target->GetGUID();
                    me->SetFacingToObject(target);
                    LogAbility(me, DATA_LOST_EXPLORERS, SPELL_SHADOW_BREATH_LEAP, target);
                    _events.ScheduleEvent(EVENT_BREATH, 500ms);
                }
                _events.ScheduleEvent(EVENT_TURN, 7300ms);
                break;
            case EVENT_BREATH:
                if (Unit* target = ObjectAccessor::GetUnit(*me, _target))
                {
                    me->SetFacingToObject(target);
                    LogAbility(me, DATA_LOST_EXPLORERS, SPELL_SHADOW_BREATH, target);
                    me->CastSpell(target, SPELL_SHADOW_BREATH, CastSpellExtraArgs(TRIGGERED_IGNORE_POWER_COST));
                    LogAbility(me, DATA_LOST_EXPLORERS, SPELL_SHADOW_BREATH_AREA, target);
                    me->CastSpell(target->GetPosition(), SPELL_SHADOW_BREATH_AREA, Triggered());
                    _events.ScheduleEvent(EVENT_BREATH_LANDS, 4s);
                }
                break;
            case EVENT_BREATH_LANDS:
                LogAbility(me, DATA_LOST_EXPLORERS, SPELL_SHADOW_BREATH_DAMAGE, nullptr);
                me->CastSpell(me, SPELL_SHADOW_BREATH_DAMAGE, Triggered());
                break;
            default:
                break;
        }
    }

private:
    ObjectGuid _target;
};

// 264706 - Creepy Statue: Creepy Flames from the pull; Evil Eyes from 57 s, every 5.4 s.
struct npc_lost_explorers_creepy_statue : public npc_lost_explorers_watcher
{
    npc_lost_explorers_creepy_statue(Creature* creature) : npc_lost_explorers_watcher(creature) { }

    enum Events : uint32
    {
        EVENT_EVIL_EYES = 1
    };

    void DoAction(int32 action) override
    {
        if (action != ACTION_ENCOUNTER_START)
            return;
        LogAbility(me, DATA_LOST_EXPLORERS, SPELL_CREEPY_FLAMES, me);
        me->CastSpell(me, SPELL_CREEPY_FLAMES, Triggered());
        _events.ScheduleEvent(EVENT_EVIL_EYES, 57s, 61s);
    }

    void ExecuteEvent(uint32 eventId) override
    {
        if (eventId != EVENT_EVIL_EYES)
            return;
        LogAbility(me, DATA_LOST_EXPLORERS, SPELL_EVIL_EYES, nullptr);
        me->CastSpell(me, SPELL_EVIL_EYES, Triggered());
        _events.ScheduleEvent(EVENT_EVIL_EYES, 5400ms);
    }
};

// 268045 - Bouncy Mushroom: bounces 3 s after it lands. 270001, 270069 - Useless Junk: Relic Rupture 19 s after it lands.
struct npc_lost_explorers_thrown_object : public ScriptedAI
{
    npc_lost_explorers_thrown_object(Creature* creature) : ScriptedAI(creature) { }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        me->SetReactState(REACT_PASSIVE);
        me->SetUninteractible(true);
        _spell = me->GetEntry() == NPC_BOUNCY_MUSHROOM ? SPELL_BOUNCE : SPELL_RELIC_RUPTURE;
        _timer = me->GetEntry() == NPC_BOUNCY_MUSHROOM ? 3000 : 19000;
    }

    void UpdateAI(uint32 diff) override
    {
        if (!_timer)
            return;
        if (_timer > diff)
        {
            _timer -= diff;
            return;
        }
        _timer = 0;
        LogAbility(me, DATA_LOST_EXPLORERS, _spell, me);
        me->CastSpell(me, _spell, Triggered());
        me->DespawnOrUnsummon(me->GetEntry() == NPC_BOUNCY_MUSHROOM ? 17s : 11s);
    }

private:
    uint32 _spell = 0;
    uint32 _timer = 0;
};

// 259181 - Vashnik the Malignant (DungeonEncounter 3455), Normal abilities. The timeline repeats in sets of 84 s:
// Dripping Fangs at 8 s (5 s in later sets), 26 s and 59 s; Plague Froth at 13 s (12 s), 34 s and 70 s; Imbibe at 20 s;
// Adaptive Infection at 32 s and 64 s.
struct boss_vashnik_the_malignant : public VenomousAbyssBossAI
{
    boss_vashnik_the_malignant(Creature* creature) : VenomousAbyssBossAI(creature) { }

    enum Events : uint32
    {
        EVENT_SET = 1,
        EVENT_DRIPPING_FANGS,
        EVENT_PLAGUE_FROTH,
        EVENT_PLAGUE_FROTH_DAMAGE,
        EVENT_IMBIBE,
        EVENT_IMBIBE_VENOM,
        EVENT_ADAPTIVE_INFECTION
    };

    void Reset() override
    {
        _Reset();
        _set = 0;
    }

    void JustEngagedWith(Unit* who) override
    {
        VenomousAbyssBossAI::JustEngagedWith(who);
        events.ScheduleEvent(EVENT_SET, 0ms);
    }

    void ScheduleSet()
    {
        bool const first = _set == 0;
        ++_set;
        LogEncounter(me, DATA_VASHNIK, Trinity::StringFormat("{} ({}) set {} begins at {:.1f}% health", me->GetName(), me->GetEntry(), _set, me->GetHealthPct()));
        events.ScheduleEvent(EVENT_DRIPPING_FANGS, first ? 8s : 5s);
        events.ScheduleEvent(EVENT_DRIPPING_FANGS, 26s);
        events.ScheduleEvent(EVENT_DRIPPING_FANGS, 59s);
        events.ScheduleEvent(EVENT_PLAGUE_FROTH, first ? 13s : 12s);
        events.ScheduleEvent(EVENT_PLAGUE_FROTH, 34s);
        events.ScheduleEvent(EVENT_PLAGUE_FROTH, 70s);
        events.ScheduleEvent(EVENT_IMBIBE, 20s);
        events.ScheduleEvent(EVENT_ADAPTIVE_INFECTION, 32s);
        events.ScheduleEvent(EVENT_ADAPTIVE_INFECTION, 64s);
        events.ScheduleEvent(EVENT_SET, 84s);
    }

    void JustSummoned(Creature* summon) override
    {
        BossAI::JustSummoned(summon);
        LogEncounter(me, DATA_VASHNIK, Trinity::StringFormat("{} ({}) rises from the Fountains of Ula'tek", summon->GetName(), summon->GetEntry()));
    }

    Unit* TankTarget()
    {
        return me->GetVictim() ? me->GetVictim() : SelectTarget(SelectTargetMethod::MaxThreat, 0);
    }

    void ImbibeVenom()
    {
        Cast(SPELL_IMBIBE_VENOM, me, true, "venom from the Fountains of Ula'tek");
        // Two Burning Venoms and the two Clotting Venoms rise from the fountains around the pool.
        float const angle = frand(0.0f, 2.0f * float(M_PI));
        uint32 const entries[] = { NPC_BURNING_VENOM, NPC_BURNING_VENOM, NPC_CLOTTING_VENOM, NPC_CLOTTING_VENOM_LARGE };
        Position const& home = me->GetHomePosition();
        for (uint32 i = 0; i < std::size(entries); ++i)
        {
            float const a = angle + float(i) * float(M_PI) / 2.0f;
            // A venom rises on the chamber's floor: on a bearing where the floor ends short of 18 yd the venom rises
            // nearer the boss, never on the ground far below the chamber.
            Position pos = home;
            for (float radius = 18.0f; radius >= 3.0f; radius -= 3.0f)
            {
                float const x = home.GetPositionX() + radius * std::cos(a);
                float const y = home.GetPositionY() + radius * std::sin(a);
                float const z = me->GetMap()->GetHeight(me->GetPhaseShift(), x, y, home.GetPositionZ() + 5.0f, true, 15.0f);
                if (z > INVALID_HEIGHT && std::fabs(z - home.GetPositionZ()) <= 5.0f)
                {
                    pos.Relocate(x, y, z);
                    break;
                }
            }
            me->SummonCreature(entries[i], pos, TEMPSUMMON_CORPSE_TIMED_DESPAWN, 10s);
        }
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim() && !me->IsEngaged())
            return;

        events.Update(diff);

        while (uint32 eventId = events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_SET:
                    ScheduleSet();
                    break;
                case EVENT_DRIPPING_FANGS:
                    if (DelayWhileCasting(eventId))
                        break;
                    Cast(SPELL_DRIPPING_FANGS, TankTarget(), false);
                    break;
                case EVENT_PLAGUE_FROTH:
                    Cast(SPELL_PLAGUE_FROTH, me, true);
                    events.ScheduleEvent(EVENT_PLAGUE_FROTH_DAMAGE, 1s);
                    break;
                case EVENT_PLAGUE_FROTH_DAMAGE:
                    Cast(SPELL_PLAGUE_FROTH_DAMAGE, me, true);
                    break;
                case EVENT_IMBIBE:
                    if (DelayWhileCasting(eventId))
                        break;
                    Cast(SPELL_IMBIBE, me, false);
                    events.ScheduleEvent(EVENT_IMBIBE_VENOM, 4s);
                    break;
                case EVENT_IMBIBE_VENOM:
                    ImbibeVenom();
                    break;
                case EVENT_ADAPTIVE_INFECTION:
                {
                    Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 100.0f, true);
                    Cast(SPELL_ADAPTIVE_INFECTION, target ? target : RandomPlayer(me, 100.0f), true);
                    break;
                }
                default:
                    break;
            }
        }
    }

private:
    uint32 _set = 0;
};

// 259408, 261679 - Clotting Venom, 260905 - Burning Venom: the venom Imbibe raises. A Clotting Venom wears Sanguineous
// Fortitude; the large one casts Malignant Burst at half health; a Burning Venom releases Caustic Surge when it dies.
struct npc_vashnik_venom : public ScriptedAI
{
    npc_vashnik_venom(Creature* creature) : ScriptedAI(creature) { }

    void IsSummonedBy(WorldObject* summoner) override
    {
        if (Creature const* boss = summoner->ToCreature())
            me->SetFaction(boss->GetFaction());
        if (me->GetEntry() == NPC_CLOTTING_VENOM)
        {
            LogAbility(me, DATA_VASHNIK, SPELL_SANGUINEOUS_FORTITUDE, me);
            me->CastSpell(me, SPELL_SANGUINEOUS_FORTITUDE, Triggered());
        }
        DoZoneInCombat();
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        if (me->GetEntry() != NPC_CLOTTING_VENOM_LARGE || _burst || !me->HealthBelowPctDamaged(50, damage))
            return;
        _burst = true;
        LogAbility(me, DATA_VASHNIK, SPELL_MALIGNANT_BURST, nullptr, "falls below 50% health");
        me->CastSpell(me, SPELL_MALIGNANT_BURST, CastSpellExtraArgs(TRIGGERED_IGNORE_POWER_COST));
    }

    void JustDied(Unit* /*killer*/) override
    {
        LogEncounter(me, DATA_VASHNIK, Trinity::StringFormat("{} ({}) dies", me->GetName(), me->GetEntry()));
        if (me->GetEntry() != NPC_BURNING_VENOM)
            return;
        LogAbility(me, DATA_VASHNIK, SPELL_CAUSTIC_SURGE, nullptr, "Burning Venom dies");
        me->CastSpell(me, SPELL_CAUSTIC_SURGE, Triggered());
    }

private:
    bool _burst = false;
};

// 257347 - Sszorak (DungeonEncounter 3420), Normal abilities. A 58.5 s set: Ravage at 6 s and 18.5 s, Mutilate at 10 s
// and 22.5 s, Tempest at 14 s, Venomous Surge at 36 s, Raging Crosswinds at 49.5 s. Two sets run from the pull; Howling
// Maelstrom begins at 125 s: Sszorak digs in for 25 s without casting, then two sets run again.
struct boss_sszorak : public VenomousAbyssBossAI
{
    boss_sszorak(Creature* creature) : VenomousAbyssBossAI(creature) { }

    enum Events : uint32
    {
        EVENT_SET = 1,
        EVENT_RAVAGE,
        EVENT_RAVAGE_HIT,
        EVENT_MUTILATE,
        EVENT_MUTILATE_HIT,
        EVENT_TEMPEST,
        EVENT_TEMPEST_HIT,
        EVENT_VENOMOUS_SURGE,
        EVENT_VENOMOUS_SURGE_VENOM,
        EVENT_RAGING_CROSSWINDS,
        EVENT_HOWLING_MAELSTROM,
        EVENT_MAELSTROM_END
    };

    enum Groups : uint32
    {
        GROUP_SET = 1
    };

    void Reset() override
    {
        _Reset();
        RemovePlayerAuras();
    }

    void JustEngagedWith(Unit* who) override
    {
        VenomousAbyssBossAI::JustEngagedWith(who);
        LogStage(me, DATA_SSZORAK, "pull", "Stage One");
        ScheduleSet(2);
        events.ScheduleEvent(EVENT_HOWLING_MAELSTROM, 125s);
    }

    void ScheduleSet(uint32 setsLeft)
    {
        _setsLeft = setsLeft;
        events.ScheduleEvent(EVENT_RAVAGE, 6s, GROUP_SET);
        events.ScheduleEvent(EVENT_RAVAGE, 18500ms, GROUP_SET);
        events.ScheduleEvent(EVENT_MUTILATE, 10s, GROUP_SET);
        events.ScheduleEvent(EVENT_MUTILATE, 22500ms, GROUP_SET);
        events.ScheduleEvent(EVENT_TEMPEST, 14s, GROUP_SET);
        events.ScheduleEvent(EVENT_VENOMOUS_SURGE, 36s, GROUP_SET);
        events.ScheduleEvent(EVENT_RAGING_CROSSWINDS, 49500ms, GROUP_SET);
        if (setsLeft > 1)
            events.ScheduleEvent(EVENT_SET, 58500ms, GROUP_SET);
    }

    void RemovePlayerAuras()
    {
        for (uint32 spellId : { SPELL_RAVAGE_VULNERABILITY, SPELL_MUTILATED_GASH, SPELL_TEMPEST_DEBUFF, SPELL_VENOMOUS_SURGE_DEBUFF,
                 SPELL_RAGING_CROSSWINDS, SPELL_RAGING_CROSSWINDS_PAIR })
            instance->DoRemoveAurasDueToSpellOnPlayers(spellId);
    }

    void EnterEvadeMode(EvadeReason why) override
    {
        VenomousAbyssBossAI::EnterEvadeMode(why);
        RemovePlayerAuras();
    }

    void JustDied(Unit* killer) override
    {
        VenomousAbyssBossAI::JustDied(killer);
        RemovePlayerAuras();
    }

    Unit* TankTarget()
    {
        return me->GetVictim() ? me->GetVictim() : SelectTarget(SelectTargetMethod::MaxThreat, 0);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim() && !me->IsEngaged())
            return;

        events.Update(diff);

        while (uint32 eventId = events.ExecuteEvent())
        {
            if ((eventId == EVENT_RAVAGE || eventId == EVENT_MUTILATE || eventId == EVENT_TEMPEST) && DelayWhileCasting(eventId))
                continue;

            switch (eventId)
            {
                case EVENT_SET:
                    ScheduleSet(_setsLeft - 1);
                    break;
                case EVENT_RAVAGE:
                    Cast(SPELL_RAVAGE, nullptr, false);
                    events.ScheduleEvent(EVENT_RAVAGE_HIT, 3s);
                    BotHazard::NotePendingCone(me, 15.0f, 2.0f * float(M_PI) / 3.0f, SPELL_RAVAGE_HIT, 3000,
                        me->GetVictim() ? me->GetVictim()->GetGUID() : ObjectGuid::Empty);
                    break;
                case EVENT_RAVAGE_HIT:
                    for (Player* player : PlayersInCone(me, 15.0f, 2.0f * float(M_PI) / 3.0f))
                    {
                        Cast(SPELL_RAVAGE_HIT, player, true);
                        me->CastSpell(player, SPELL_RAVAGE_VULNERABILITY, Triggered());
                    }
                    break;
                case EVENT_MUTILATE:
                    Cast(SPELL_MUTILATE, nullptr, false);
                    events.ScheduleEvent(EVENT_MUTILATE_HIT, 3s);
                    BotHazard::NotePendingCone(me, 15.0f, 2.0f * float(M_PI) / 3.0f, SPELL_MUTILATE_DAMAGE, 3000,
                        me->GetVictim() ? me->GetVictim()->GetGUID() : ObjectGuid::Empty);
                    break;
                case EVENT_MUTILATE_HIT:
                {
                    Cast(SPELL_MUTILATE_HIT, me->GetVictim(), true);
                    std::vector<Player*> struck = PlayersInCone(me, 15.0f, 2.0f * float(M_PI) / 3.0f);
                    for (Player* player : struck)
                    {
                        me->CastSpell(player, SPELL_MUTILATE_DAMAGE, Triggered());
                        Cast(SPELL_MUTILATED_GASH, player, true);
                    }
                    break;
                }
                case EVENT_TEMPEST:
                    Cast(SPELL_TEMPEST, nullptr, false);
                    events.ScheduleEvent(EVENT_TEMPEST_HIT, 3500ms);
                    break;
                case EVENT_TEMPEST_HIT:
                    // The vortices spiral around the arena: three players are caught.
                    for (Player* player : RandomPlayers(me, 3))
                        Cast(SPELL_TEMPEST_DEBUFF, player, true);
                    break;
                case EVENT_VENOMOUS_SURGE:
                    if (DelayWhileCasting(eventId))
                        break;
                    Cast(SPELL_VENOMOUS_SURGE, me, true);
                    events.ScheduleEvent(EVENT_VENOMOUS_SURGE_VENOM, 1s);
                    break;
                case EVENT_VENOMOUS_SURGE_VENOM:
                    for (Player* player : RandomPlayers(me, 3))
                        Cast(SPELL_VENOMOUS_SURGE_DEBUFF, player, true);
                    break;
                case EVENT_RAGING_CROSSWINDS:
                {
                    // Ten players other than the tank: five carry each of the pair.
                    std::vector<Player*> players = RandomPlayers(me, 10, me->GetVictim());
                    for (std::size_t i = 0; i < players.size(); ++i)
                        Cast(i % 2 == 0 ? SPELL_RAGING_CROSSWINDS : SPELL_RAGING_CROSSWINDS_PAIR, players[i], true);
                    break;
                }
                case EVENT_HOWLING_MAELSTROM:
                    events.CancelEventGroup(GROUP_SET);
                    events.CancelEvent(EVENT_RAVAGE_HIT);
                    events.CancelEvent(EVENT_MUTILATE_HIT);
                    events.CancelEvent(EVENT_TEMPEST_HIT);
                    events.CancelEvent(EVENT_VENOMOUS_SURGE_VENOM);
                    LogStage(me, DATA_SSZORAK, "Stage One", "Howling Maelstrom");
                    Cast(SPELL_DIG_IN, me, true);
                    events.ScheduleEvent(EVENT_MAELSTROM_END, 25s);
                    break;
                case EVENT_MAELSTROM_END:
                    LogStage(me, DATA_SSZORAK, "Howling Maelstrom", "Stage One");
                    ScheduleSet(2);
                    break;
                default:
                    break;
            }
        }

        DoMeleeAttackIfReady();
    }

private:
    uint32 _setsLeft = 0;
};

// 257368 - Ithraz, 257361 - Vexhul (DungeonEncounter 3421), Normal abilities. Both twins run two 76 s sets from the pull.
// Vexhul: Caustic Deluge 10 s (from 2 s after it lands, thirteen acid splashes near its target, each forming a Caustic
// Globule at its impact point that the first player to touch it takes, or that ruptures on the whole raid after 10 s), Venomous Emergence 41 s (three Spawn of Vexhul), Stir the Depths 58.5 s,
// Concentrated Spittle (Ithraz: Clotted Bolt) in place of a swing at a target out of melee range. Ithraz: Stone Breaker 27.5 s, 31 s and 34.5 s
// (at the first slam Ithraz roars and knocks its tank back; the three slams land one after
// another at three points of the platform its tank must stand in, or the slam strikes the whole raid), Coiling Ichor 50 s
// (a pool of Congealed Gore where each debuff expires), Ravenous Feast 71 s. The twins' energy fills from the pull (and from
// each emergence) to 100 in 162.5 s; at 100 they submerge (both shower their corner of the platform with venom that leaves
// Noxious Slick), and 6 s later Ithraz rises in the venom off the next corner of the triangular platform ring and begins
// Sanguine Storm while Vexhul rises in the venom hole at the centre; two sets run again 1 s after the storm and the flood
// are over. Vexhul's Vile Flood (a 4 s cast, then 14 s of venom in a beam 12 yd wide and 75 yd long) starts toward its tank
// and sweeps 190 degrees around the platform, clockwise or counter-clockwise at random; then Vexhul rises beside Ithraz. The twins otherwise fight from the
// venom off a corner's edge and never move; their melee reaches the platform.
struct boss_twin_fangs : public VenomousAbyssBossAI, public ScriptedPullTimeline
{
    boss_twin_fangs(Creature* creature) : VenomousAbyssBossAI(creature)
    {
        SetCombatMovement(false);
    }

    // The pull's phases as the bot instance controller plans them: the two sets until the energy first fills, the
    // submerge (its 6 s, then Vile Flood and Sanguine Storm until the sets resume) and the sets after it.
    enum PullPhases : uint8
    {
        PULL_PHASE_SETS = 1,
        PULL_PHASE_SUBMERGE,
        PULL_PHASE_SETS_AFTER_SUBMERGE
    };
    static constexpr Milliseconds SubmergeLength = 6s;

    static constexpr uint32 FirstSwingDelayMs = 1500;

    enum Events : uint32
    {
        EVENT_SET = 1,
        EVENT_CAUSTIC_DELUGE,
        EVENT_VENOMOUS_EMERGENCE,
        EVENT_EMERGENCE_SPAWN,
        EVENT_STIR_THE_DEPTHS,
        EVENT_STONE_BREAKER,
        EVENT_STONE_BREAKER_IMPACT,
        EVENT_COILING_ICHOR,
        EVENT_COILING_ICHOR_DEBUFF,
        EVENT_RAVENOUS_FEAST,
        EVENT_RAVENOUS_FEAST_STRIKE,
        EVENT_SUBMERGE,
        EVENT_SUBMERGE_END,
        EVENT_VILE_FLOOD_DAMAGE,
        EVENT_SANGUINE_STORM_IMPACT,
        EVENT_CAUSTIC_SPLASH,
        EVENT_STIR_THE_DEPTHS_WAVES,
        EVENT_ENERGY_RESUME,
        EVENT_ENRAGE_TICK,
        EVENT_NOXIOUS_SLICK,
        EVENT_SLICK_RINGS
    };

    enum Groups : uint32
    {
        GROUP_SET = 1
    };

    bool IsVexhul() const { return me->GetEntry() == BOSS_VEXHUL; }

    // Coiling Ichor's players: seven in raid finder (the raid finder reference kill), three on the other difficulties.
    std::size_t CoilingIchorTargets() const
    {
        return me->GetMap()->GetDifficultyID() == DIFFICULTY_LFR_NEW ? 7 : 3;
    }

    // One difficulty's set schedule: when each ability of a set begins after the set's start, the set's length and how long
    // the twins' energy takes to fill from 0 to 100 (it fills from the pull and again from the start of the sets that follow
    // each submerge).
    struct SetTimings
    {
        Milliseconds deluge, emergence, stirTheDepths;
        Milliseconds stoneBreaker[3];
        Milliseconds ichor, feast, length;
        uint32 energyFillMs;
    };
    static constexpr SetTimings NormalTimings = { 10000ms, 41000ms, 58500ms, { 27500ms, 31000ms, 34500ms }, 50000ms, 71000ms, 76000ms, 162500 };
    static constexpr SetTimings HeroicTimings = { 8900ms, 36700ms, 52200ms, { 25000ms, 28000ms, 31000ms }, 44400ms, 63300ms, 67750ms, 144500 };

    // Raid finder, normal and mythic run the normal schedule.
    SetTimings const& Timings() const
    {
        return me->GetMap()->GetDifficultyID() == DIFFICULTY_HEROIC_RAID ? HeroicTimings : NormalTimings;
    }
    uint32 EnergyFillMs() const { return Timings().energyFillMs; }

    // The third time the energy fills the twins do not submerge: Vexhul's Caustic Rain and Ithraz's Sanguine Storm (the
    // 600 s aura) strike every player every 3 s.
    static constexpr uint32 EnrageFill = 3;
    static constexpr Milliseconds EnrageTickInterval = 3s;
    static constexpr uint32 SPELL_CAUSTIC_RAIN_ENRAGE = 1308801;
    static constexpr uint32 SPELL_CAUSTIC_RAIN_DAMAGE = 1308835;
    static constexpr uint32 SPELL_SANGUINE_STORM_ENRAGE = 1313532;
    static constexpr uint32 SPELL_SANGUINE_STORM_ENRAGE_DAMAGE = 1313533;
    // The two sets after the submerge begin 1 s after Sanguine Storm's 18 s and Vile Flood's 4 s cast and 14 s torrent are
    // over (retail raid finder kills: the third set's abilities 187.5 s after the pull, the submerge ending at 168.5 s), so
    // no set ability turns Vexhul off the torrent.
    static constexpr Milliseconds SetsAfterSubmerge = 19s;
    // The venom hole at the centre of the platform ring.
    static constexpr Position FloodCentre = { 605.0f, 2.0f, 464.55f, 0.0f };
    // Vile Flood (retail raid finder: Vexhul's own events through the cast at (611.5, -0.3); the victims' bearings from it over
    // the channel fit a line turning 13.0-14.3 degrees a second, median 13.6, either way): Vexhul rises at FloodPoint, the
    // torrent starts where Vexhul faces as the cast begins and turns 190 degrees in its 14 s.
    static constexpr Position FloodPoint = { 611.5f, -0.3f, 464.55f, 0.0f };
    static constexpr uint32 FloodDurationMs = 14000;
    static constexpr uint32 FloodTickMs = 250;
    static constexpr float FloodTurnRate = float(M_PI) * 190.0f / 180.0f / 14.0f;
    // The torrent is areatrigger 42841, a box FloodBeamHalfWidth either side of the line (retail victims 90 % within 5.7 yd of
    // the fitted line at every distance) out to its reach. The bots are shown it as a cone that holds the box from
    // FloodBeamInnerYd out (the nearest platform a victim stood on, 22 yd from Vexhul).
    static constexpr uint32 FloodAreaTrigger = 42841;
    static constexpr float FloodBeamHalfWidth = 6.0f;
    static constexpr float FloodBeamInnerYd = 22.0f;
    // Vile Flood is cast at Surge (265238, an invisible stalker), which turns round Vexhul with the torrent so the
    // channel tracks it (retail raid finder kills: the begincast names no target, the cast and its aura land on Surge).
    static constexpr uint32 NpcSurge = 265238;
    static constexpr float SurgeRadius = 10.0f;

    // The triangular platform ring round the centre pool: each corner's bearing from FloodCentre and how far its outer
    // tip reaches (the collision floor at the platform's height along rays from the pool in 3 yd steps: tips at 84 yd
    // toward 0 degrees, 72 yd toward 117 and 75 yd toward 245). The twins spawn in the venom off corner 0; each submerge
    // showers the corner they stand at with Noxious Slick and brings them up at the next corner, so the third submerge
    // leaves the whole platform slicked.
    static constexpr float CornerBearings[3] = { 0.0f, 2.04f, 4.28f };
    static constexpr float CornerReach[3] = { 84.0f, 72.0f, 75.0f };
    // Submerge's venom: SlickImpacts impacts (6 yd each, each forming Noxious Slick, areatrigger 44108) per twin on the
    // corner's platform, within SlickSpreadYd of a point SlickInsetYd in from the tip, on the twin's side of the corner.
    static constexpr uint32 SlickImpacts = 8;
    static constexpr float SlickSpreadYd = 20.0f;
    static constexpr float SlickInsetYd = 18.0f;
    // The venom lands and the slick forms SlickDelay after the submerge, just before the twins rise (retail raid finder
    // kills: the first Noxious Slick on a player 5.85 to 6.5 s after the energy fills, on players standing still, often two
    // or three at once; no player takes Submerge damage).
    static constexpr Milliseconds SlickDelay = 5800ms;
    // Each impact's Noxious Slick (areatrigger 44108) appears SlickRingDelay after the submerge as the ring the venom falls
    // into and coats the platform SlickDelay after it (the guide video: no ring at the submerge, the first rings 2.2-2.7 s
    // after it, the venom landing in them ~3.3 s later; retail raid finder players stand still until ~165.5 s and step out
    // of the rings before the first Noxious Slick at 168.35-169.03 s). Until the venom lands the area lays nothing
    // (at_venomous_abyss_ground, GroundEffect::FormingMs).
    static constexpr Milliseconds SlickRingDelay = 2500ms;
    static constexpr float PlatformZ = 468.4f;
    static constexpr uint32 NoxiousSlickAreaTrigger = 44108;
    static constexpr uint32 SPELL_NOXIOUS_SLICK = 1309471;

    // How long a Sanguine Storm glob falls between its marked point and its impact.
    static constexpr uint32 SanguineStormFallMs = 2000;

    // Caustic Deluge's acid splashes: the first 2 s after the deluge lands, then one every 380 ms; each forms a Caustic
    // Globule (1289993, areatrigger 42396: at_twin_fangs_caustic_globule) where it lands.
    static constexpr uint32 CausticSplashes = 13;
    static constexpr Milliseconds CausticSplashDelay = 2s;
    static constexpr Milliseconds CausticSplashInterval = 380ms;
    // Venomous Emergence: the hits (1308122) and their Eternal Venom stacks reach the players over 0.25 to 1 s after the cast ends.
    static constexpr uint32 EmergenceHitMinMs = 250;
    static constexpr uint32 EmergenceHitMaxMs = 1000;
    // How far from the deluge's target a splash lands: never on the target itself (retail raid finder kills: no splash
    // strikes the deluge's target), at most CausticSplashMaxYd.
    static constexpr float CausticSplashClearYd = 0.5f;
    static constexpr float CausticSplashMaxYd = 12.0f;

    // Stir the Depths' waves of venom (areatrigger 42316): from the end of the 6 s channel, every 2 s until the 60 s of
    // 1289521 are over, two waves rise in the venom hole at the centre of the platform ring and roll outward on random
    // bearings across the platform into the sea, StirWaveSpeed yards a second. Retail raid finder kills: the first
    // player struck 15 to 19 s after the cast and the last 62 to 67 s after it, at 57 to 77 yd from the centre, the
    // fronts reaching the players farther from the centre later at 5 to 7 yd/s; one Eternal Venom stack per entry.
    static constexpr Milliseconds StirWaveFirstDelay = 6s;
    static constexpr Milliseconds StirWaveInterval = 2s;
    static constexpr uint32 StirWaveEmissions = 25;
    static constexpr uint32 StirWavesPerEmission = 2;
    static constexpr float StirWaveSpeed = 5.5f;
    static constexpr float StirWaveReach = 100.0f;
    static constexpr uint32 StirWaveAreaTrigger = 42316;

    // Stone Breaker's roar at a set's first slam: Ithraz's tank is knocked back toward the middle of the platform ring.
    // The first slam lands where the tank stood, each next one StoneBreakerStepMinYd to StoneBreakerStepMaxYd
    // (StoneBreakerStepFarYd when no such point is found) from the slam before it on the platform, out of the venom
    // (retail raid finder kills: no player soaks a slam in the venom), never nearer Ithraz.
    static constexpr uint32 StoneBreakerSlams = 3;
    static constexpr float StoneBreakerRoarSpeedXY = 7.0f;
    static constexpr float StoneBreakerRoarSpeedZ = 7.0f;
    static constexpr float StoneBreakerStepMinYd = 4.0f;
    static constexpr float StoneBreakerStepMaxYd = 6.0f;
    static constexpr float StoneBreakerStepFarYd = 10.0f;
    // A slam point's floor lies within this of the platform's height (ArenaCentre).
    static constexpr float StoneBreakerPlatformYd = 1.5f;

    // The middle of the platform ring, toward which the roar pushes.
    static constexpr Position ArenaCentre = { 640.0f, 0.0f, 468.4f, 0.0f };

    // Where Venomous Emergence raises the three Spawn of Vexhul, facing the platform.
    static constexpr Position SpawnOfVexhulPoints[3] =
    {
        { 636.4f, 0.3f, 0.0f, 0.0f },
        { 633.8f, -6.5f, 0.0f, 0.0f },
        { 633.0f, 7.2f, 0.0f, 0.0f }
    };

    void Reset() override
    {
        _Reset();
        me->RemoveAurasDueToSpell(SPELL_UNCOILED_WRATH);
        me->RemoveAurasDueToSpell(SPELL_UNCOILED_WRATH_STACK);
        _floodTicks = 0;
        _flooding = false;
        _submerged = false;
        _enraged = false;
        _fills = 0;
        _energyMs = 0;
        _offSpawnLogged = false;
        _stormImpacts = 0;
        _feastStrikes = 0;
        _splashesLeft = 0;
        _stirWavesLeft = 0;
        _delugeTarget.Clear();
        _stoneBreakerTarget = Position();
        _stoneBreakerSlam = 0;
        _stoneBreakerCastMs = 0;
        _stoneBreakerCast = false;
        _fallingGlobs.clear();
        _emergenceHits.clear();
        RemovePlayerAuras();
        DespawnSurge();
        me->SetStandState(UNIT_STAND_STATE_STAND);
        _corner = 0;
        Position const spawn = SpawnPosition();
        if (me->GetHomePosition().GetExactDist2d(spawn) > 1.0f)
        {
            me->SetHomePosition(spawn);
            me->NearTeleportTo(spawn);
        }
    }

    Position SpawnPosition() const
    {
        return me->GetRespawnPosition();
    }

    // Where this twin stands at `corner`: its spawn's bearing and distance past corner 0's tip, carried to that corner.
    Position CornerPosition(uint32 corner) const
    {
        Position const spawn = SpawnPosition();
        float const offset = FloodCentre.GetAbsoluteAngle(spawn) - CornerBearings[0];
        float const margin = FloodCentre.GetExactDist2d(spawn) - CornerReach[0];
        float const bearing = CornerBearings[corner] + offset;
        float const dist = CornerReach[corner] + margin;
        Position pos(FloodCentre.GetPositionX() + dist * std::cos(bearing), FloodCentre.GetPositionY() + dist * std::sin(bearing),
            spawn.GetPositionZ());
        pos.SetOrientation(pos.GetAbsoluteAngle(FloodCentre));
        return pos;
    }

    // Submerge: the venom showers this twin's side of `corner`; each impact's Noxious Slick shows as a ring SlickRingDelay
    // later and coats the platform there SlickDelay after the submerge (ShowSlickRings).
    void ShowerCorner(uint32 corner)
    {
        _slickPoints.clear();
        float const side = FloodCentre.GetAbsoluteAngle(me) - CornerBearings[corner];
        float const bearing = CornerBearings[corner] + std::clamp(Position::NormalizeOrientation(side + float(M_PI)) - float(M_PI), -0.35f, 0.35f);
        float const dist = CornerReach[corner] - SlickInsetYd;
        Position const center(FloodCentre.GetPositionX() + dist * std::cos(bearing), FloodCentre.GetPositionY() + dist * std::sin(bearing), PlatformZ);
        uint32 cast = 0;
        for (uint32 attempt = 0; attempt < SlickImpacts * 6 && cast < SlickImpacts; ++attempt)
        {
            Position const pos = RandomFloorPoint(me, center, 0.0f, SlickSpreadYd);
            if (std::fabs(pos.GetPositionZ() - PlatformZ) > 1.5f)
                continue;
            CastAt(SPELL_SUBMERGE, pos);
            _slickPoints.push_back(pos);
            ++cast;
        }
        LogEncounter(me, DATA_TWIN_FANGS, Trinity::StringFormat("{} ({}) Submerge: {} Noxious Slick impact(s) on corner {} round ({:.1f}, {:.1f})",
            me->GetName(), me->GetEntry(), cast, corner, center.GetPositionX(), center.GetPositionY()));
    }

    // The submerge's impacts form their Noxious Slick areas (areatrigger 44108, until the encounter ends): each shows as the
    // ring the venom falls into and lays the slick when it lands; each is announced to the bots as a ground impact of
    // Submerge's radius landing then, left toward the platform's centre: the twins rise at the next corner and in the
    // centre hole, so the raid leaves the showered corner inward (retail raid finder kills: from the rings to the landing
    // the players step inward, few stay at the tip).
    void ShowSlickRings()
    {
        SpellInfo const* submerge = sSpellMgr->GetSpellInfo(SPELL_SUBMERGE, me->GetMap()->GetDifficultyID());
        SpellCastVisual const visual = { submerge ? me->GetCastSpellXSpellVisualId(submerge) : 0u, 0 };
        float const radius = BotHazard::GetAreaSpellRadius(SPELL_SUBMERGE, me);
        uint32 const landsInMs = uint32((SlickDelay - SlickRingDelay).count());
        uint32 formed = 0;
        for (Position const& pos : _slickPoints)
        {
            BotHazard::NotePendingImpactToward(me, pos.GetPositionX(), pos.GetPositionY(), radius, SPELL_SUBMERGE, landsInMs,
                FloodCentre.GetPositionX(), FloodCentre.GetPositionY());
            if (AreaTrigger::CreateAreaTrigger({ NoxiousSlickAreaTrigger, false }, pos, -1, me, nullptr, visual, submerge))
                ++formed;
        }
        LogEncounter(me, DATA_TWIN_FANGS, Trinity::StringFormat("{} ({}) Submerge: {} Noxious Slick ring(s) of {:.1f} yd formed, the venom lands in {} ms",
            me->GetName(), me->GetEntry(), formed, radius, landsInMs));
        _slickPoints.clear();
    }

    void DespawnSurge()
    {
        if (Creature* surge = ObjectAccessor::GetCreature(*me, _surge))
            surge->DespawnOrUnsummon();
        _surge.Clear();
    }

    // Surge stands SurgeRadius from Vexhul on the torrent's bearing.
    void PlaceSurge(float bearing)
    {
        Position const pos(me->GetPositionX() + SurgeRadius * std::cos(bearing), me->GetPositionY() + SurgeRadius * std::sin(bearing),
            me->GetPositionZ(), bearing);
        if (Creature* surge = ObjectAccessor::GetCreature(*me, _surge))
            surge->NearTeleportTo(pos);
        else if (TempSummon* summon = me->SummonCreature(NpcSurge, pos, TEMPSUMMON_TIMED_DESPAWN, 30s))
        {
            summon->SetReactState(REACT_PASSIVE);
            summon->SetUnitFlag(UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_UNINTERACTIBLE | UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC);
            summon->SetDisableGravity(true);
            _surge = summon->GetGUID();
        }
    }

    void OnSpellCast(SpellInfo const* spell) override
    {
        if (spell->Id == SPELL_VILE_FLOOD)
            LogEncounter(me, DATA_TWIN_FANGS, Trinity::StringFormat("{} ({}) Vile Flood cast completes", me->GetName(), me->GetEntry()));
    }

    void OnSpellFailed(SpellInfo const* spell) override
    {
        if (spell->Id == SPELL_VILE_FLOOD)
            LogEncounter(me, DATA_TWIN_FANGS, Trinity::StringFormat("{} ({}) Vile Flood cast interrupted or failed", me->GetName(), me->GetEntry()));
    }

    void JustEngagedWith(Unit* who) override
    {
        VenomousAbyssBossAI::JustEngagedWith(who);
        // A twin's first swing (or its ranged lance) comes FirstSwingDelayMs after it engages, not on the engage itself.
        me->setAttackTimer(BASE_ATTACK, FirstSwingDelayMs);
        LogStage(me, DATA_TWIN_FANGS, "pull", "Stage One");
        if (IsVexhul())
            Cast(SPELL_TOXIC_FUMES, me, true);
        ScheduleSet(0ms, 2);
        me->SetPowerType(POWER_ENERGY);
        me->SetMaxPower(POWER_ENERGY, 100);
        me->SetPower(POWER_ENERGY, 0);
        me->RemoveUnitFlag2(UNIT_FLAG2_REGENERATE_POWER);
        _energyMs = 0;
        _submerged = false;
        _enraged = false;
        _fills = 0;
    }

    // The energy fills over EnergyFillMs. It stays at 100 through the submerge and the emergence's Sanguine Storm and Vile
    // Flood and restarts from 0 (EVENT_ENERGY_RESUME) when the sets resume. The first two fills submerge the twins, the
    // third is the enrage.
    void UpdateEnergy(uint32 diff)
    {
        if (_submerged || _enraged)
            return;
        uint32 const fillMs = EnergyFillMs();
        _energyMs = std::min<uint32>(_energyMs + diff, fillMs);
        int32 const energy = int32(uint64(_energyMs) * 100 / fillMs);
        if (me->GetPower(POWER_ENERGY) != energy)
            me->SetPower(POWER_ENERGY, energy);
        if (energy < 100)
            return;
        if (++_fills >= EnrageFill)
            StartEnrage();
        else
        {
            _submerged = true;
            events.ScheduleEvent(EVENT_SUBMERGE, 0ms);
        }
    }

    void StartEnrage()
    {
        _enraged = true;
        LogStage(me, DATA_TWIN_FANGS, "Stage One", "Enrage");
        LogAbility(me, DATA_TWIN_FANGS, IsVexhul() ? SPELL_CAUSTIC_RAIN_ENRAGE : SPELL_SANGUINE_STORM_ENRAGE, nullptr, "enrage: every player every 3 s");
        events.ScheduleEvent(EVENT_ENRAGE_TICK, EnrageTickInterval);
    }

    // The arc the torrent still sweeps from its bearing at `elapsedMs` to its end, shown to the bots until `showMs` from now:
    // the beam's own arc plus the turn left, so the way out is behind the beam or past its reach.
    void NoteFloodSweep(float bearing, uint32 elapsedMs, uint32 showMs)
    {
        float const turnLeft = FloodTurnRate * float(FloodDurationMs - std::min(elapsedMs, FloodDurationMs)) / 1000.0f;
        BotHazard::NotePendingCone(me, FloodReach(), FloodBeamArc() + turnLeft, bearing + _floodDirection * turnLeft / 2.0f,
            SPELL_VILE_FLOOD_DAMAGE, showMs);
    }

    // The beam's arc as the bots see it: the box's width where the platform begins.
    static float FloodBeamArc()
    {
        return 2.0f * std::atan(FloodBeamHalfWidth / FloodBeamInnerYd);
    }

    // The living players inside the box of the torrent on `bearing`.
    std::vector<Player*> PlayersInFlood(float bearing) const
    {
        std::vector<Player*> players;
        float const reach = FloodReach();
        for (Player* player : LivingPlayers(me))
        {
            float const dx = player->GetPositionX() - me->GetPositionX();
            float const dy = player->GetPositionY() - me->GetPositionY();
            float const along = dx * std::cos(bearing) + dy * std::sin(bearing);
            float const across = -dx * std::sin(bearing) + dy * std::cos(bearing);
            if (along >= 0.0f && along <= reach && std::fabs(across) <= FloodBeamHalfWidth)
                players.push_back(player);
        }
        return players;
    }

    // How far the torrent reaches: the length of its areatrigger's polygon (42841) along its line.
    static float FloodReach()
    {
        float reach = 0.0f;
        if (AreaTriggerCreateProperties const* properties = sAreaTriggerDataStore->GetAreaTriggerCreateProperties({ .Id = FloodAreaTrigger, .IsCustom = false }))
            if (properties->Shape.IsPolygon())
                for (auto const& vertex : std::get<AreaTriggerShapeInfo::Polygon>(properties->Shape.Data).PolygonVertices)
                    reach = std::max(reach, vertex.Pos.GetPositionX());
        return reach > 0.0f ? reach : 75.0f;
    }

    // The bearing of the beam: where Vexhul faces as the cast begins, then turning FloodTurnRate per second from the channel's start.
    float FloodBearingAt(uint32 elapsedMs) const
    {
        return Position::NormalizeOrientation(_floodBearing + _floodDirection * FloodTurnRate * float(elapsedMs) / 1000.0f);
    }

    // Stone Breaker's roar: Ithraz's tank is knocked back from the first slam's point toward the middle of the platform
    // ring, never off its edge, and walks back into the slam; the players beside it are not moved (retail raid finder
    // kills: the first slam of a set strikes one player, and no player enters the venom after a roar).
    void StoneBreakerRoar(Unit* tank)
    {
        float const inward = tank->GetAbsoluteAngle(ArenaCentre.GetPositionX(), ArenaCentre.GetPositionY());
        if (Player* const player = tank->ToPlayer())
        {
            Position const origin(player->GetPositionX() - std::cos(inward), player->GetPositionY() - std::sin(inward), player->GetPositionZ());
            player->KnockbackFrom(origin, StoneBreakerRoarSpeedXY, StoneBreakerRoarSpeedZ);
        }
        LogEncounter(me, DATA_TWIN_FANGS, Trinity::StringFormat("Stone Breaker roar: {} knocked back", tank->GetName()));
    }

    // The next slam of a Stone Breaker set: a point StoneBreakerStepMinYd to StoneBreakerStepMaxYd from the last one
    // (StoneBreakerStepFarYd once no such point is found) on the platform, no nearer Ithraz than the last one; the last
    // point when no such point is found.
    Position NextStoneBreakerPoint(Position const& last) const
    {
        float const lastToBoss = last.GetExactDist2d(me);
        Position const search(last.GetPositionX(), last.GetPositionY(), ArenaCentre.GetPositionZ());
        for (uint32 attempt = 0; attempt < 32; ++attempt)
        {
            Position const pos = RandomFloorPoint(me, search, StoneBreakerStepMinYd, attempt < 16 ? StoneBreakerStepMaxYd : StoneBreakerStepFarYd);
            if (std::fabs(pos.GetPositionZ() - ArenaCentre.GetPositionZ()) <= StoneBreakerPlatformYd && pos.GetExactDist2d(me) >= lastToBoss)
                return pos;
        }
        return last;
    }

    // Both twins' casts from the set timings above: two sets from the pull and from the end of the submerge, each set's
    // abilities at their offsets with the hits that follow them (Caustic Deluge's toxin on its target and its thirteen
    // acid splashes each forming a Caustic Globule, each Stone Breaker slam's damage, Ravenous Feast's first strike, Venomous Emergence's hits as it ends,
    // Coiling Ichor's debuff a second after its cast); Toxic Fumes at the pull; the submerge with Vile Flood and Sanguine
    // Storm as it ends.
    void GetPullTimeline(std::vector<PlannedPhase>& phases, std::vector<PlannedCast>& casts) const override
    {
        SetTimings const& timings = Timings();
        Milliseconds const fill(EnergyFillMs());
        std::vector<uint32> const targets = { BOSS_VEXHUL, BOSS_ITHRAZ, NPC_SPAWN_OF_VEXHUL };
        phases.push_back({ PULL_PHASE_SETS, "Stage One", PhaseStart::Pull, 0.0f, fill, targets });
        phases.push_back({ PULL_PHASE_SUBMERGE, "Submerge", PhaseStart::AfterPrevious, 0.0f, SubmergeLength + SetsAfterSubmerge, { BOSS_VEXHUL, BOSS_ITHRAZ } });
        phases.push_back({ PULL_PHASE_SETS_AFTER_SUBMERGE, "Stage One after the submerge", PhaseStart::AfterPrevious, 0.0f, fill, targets });

        casts.push_back({ PULL_PHASE_SETS, SPELL_TOXIC_FUMES, BOSS_VEXHUL, 0ms, {} });
        for (uint8 const phase : { PULL_PHASE_SETS, PULL_PHASE_SETS_AFTER_SUBMERGE })
        {
            for (uint32 set = 0; set < 2; ++set)
            {
                Milliseconds const base = timings.length * set;
                casts.push_back({ phase, SPELL_CAUSTIC_DELUGE, BOSS_VEXHUL, base + timings.deluge, {} });
                casts.push_back({ phase, SPELL_CAUSTIC_DELUGE_TICK, BOSS_VEXHUL, base + timings.deluge + 1s, {} });
                for (uint32 splash = 0; splash < CausticSplashes; ++splash)
                    casts.push_back({ phase, SPELL_CAUSTIC_GLOBULE_FORM, BOSS_VEXHUL, base + timings.deluge + 1s + CausticSplashDelay
                        + CausticSplashInterval * splash, {} });
                casts.push_back({ phase, SPELL_VENOMOUS_EMERGENCE, BOSS_VEXHUL, base + timings.emergence, {} });
                casts.push_back({ phase, SPELL_VENOMOUS_EMERGENCE_HIT, BOSS_VEXHUL, base + timings.emergence + 3s, {} });
                casts.push_back({ phase, SPELL_STIR_THE_DEPTHS, BOSS_VEXHUL, base + timings.stirTheDepths, {} });
                for (Milliseconds const slam : timings.stoneBreaker)
                {
                    casts.push_back({ phase, SPELL_STONE_BREAKER, BOSS_ITHRAZ, base + slam, {} });
                    casts.push_back({ phase, SPELL_STONE_BREAKER_DAMAGE, BOSS_ITHRAZ, base + slam + 1500ms, {} });
                }
                casts.push_back({ phase, SPELL_COILING_ICHOR, BOSS_ITHRAZ, base + timings.ichor, {} });
                casts.push_back({ phase, SPELL_COILING_ICHOR_DEBUFF, BOSS_ITHRAZ, base + timings.ichor + 4s, {} });
                casts.push_back({ phase, SPELL_RAVENOUS_FEAST, BOSS_ITHRAZ, base + timings.feast, {} });
                casts.push_back({ phase, SPELL_RAVENOUS_FEAST_DAMAGE, BOSS_ITHRAZ, base + timings.feast + 4250ms, {} });
            }
        }
        casts.push_back({ PULL_PHASE_SUBMERGE, SPELL_SUBMERGE, BOSS_VEXHUL, 0ms, {} });
        casts.push_back({ PULL_PHASE_SUBMERGE, SPELL_VILE_FLOOD, BOSS_VEXHUL, SubmergeLength, {} });
        casts.push_back({ PULL_PHASE_SUBMERGE, SPELL_SANGUINE_STORM, BOSS_ITHRAZ, SubmergeLength, {} });
    }

    uint8 CurrentPullPhase() const override
    {
        if (!me->IsEngaged())
            return 0;
        if (_fills == 0)
            return PULL_PHASE_SETS;
        return _fills == 1 && _submerged ? PULL_PHASE_SUBMERGE : PULL_PHASE_SETS_AFTER_SUBMERGE;
    }

    void ScheduleSet(Milliseconds offset, uint32 setsLeft)
    {
        _setsLeft = setsLeft;
        SetTimings const& timings = Timings();
        if (IsVexhul())
        {
            events.ScheduleEvent(EVENT_CAUSTIC_DELUGE, offset + timings.deluge, GROUP_SET);
            events.ScheduleEvent(EVENT_VENOMOUS_EMERGENCE, offset + timings.emergence, GROUP_SET);
            events.ScheduleEvent(EVENT_STIR_THE_DEPTHS, offset + timings.stirTheDepths, GROUP_SET);
        }
        else
        {
            _stoneBreakerSlam = 0;
            for (Milliseconds slam : timings.stoneBreaker)
                events.ScheduleEvent(EVENT_STONE_BREAKER, offset + slam, GROUP_SET);
            events.ScheduleEvent(EVENT_COILING_ICHOR, offset + timings.ichor, GROUP_SET);
            events.ScheduleEvent(EVENT_RAVENOUS_FEAST, offset + timings.feast, GROUP_SET);
        }
        if (setsLeft > 1)
            events.ScheduleEvent(EVENT_SET, offset + timings.length, GROUP_SET);
    }

    void RemovePlayerAuras()
    {
        for (uint32 spellId : { SPELL_ETERNAL_VENOM, SPELL_ENVENOMED, SPELL_STONE_BREAKER_VULNERABILITY, SPELL_FEASTED, SPELL_COILING_ICHOR_DEBUFF,
                 SPELL_VILE_FLOOD_DAMAGE, SPELL_CONGEALED_GORE_AURA })
            instance->DoRemoveAurasDueToSpellOnPlayers(spellId);
    }

    void EnterEvadeMode(EvadeReason why) override
    {
        VenomousAbyssBossAI::EnterEvadeMode(why);
        RemovePlayerAuras();
    }

    void JustDied(Unit* killer) override
    {
        VenomousAbyssBossAI::JustDied(killer);
        RemovePlayerAuras();

        // The aura survives its carrier's death and would keep ticking from the corpse beside the partner's.
        me->RemoveAurasDueToSpell(SPELL_TOXIC_FUMES);
        // This twin's Noxious Slick areas end with it (at_venomous_abyss_ground); so does the slick they laid on the players.
        for (Player* player : LivingPlayers(me))
            player->RemoveAurasDueToSpell(SPELL_NOXIOUS_SLICK, me->GetGUID());

        for (VenomousAbyssBoss const& boss : VenomousAbyssBosses)
        {
            if (boss.BossId != BossId() || boss.Entry == me->GetEntry())
                continue;

            Creature* partner = instance->GetCreature(boss.Slot);
            if (partner && partner->IsAlive() && partner->IsEngaged() && partner->IsAIEnabled())
                if (boss_twin_fangs* partnerAI = dynamic_cast<boss_twin_fangs*>(partner->AI()))
                    partnerAI->CarryToxicFumes();
        }
    }

    // The fumes run until the encounter ends: the surviving twin carries them on, and enters Uncoiled Wrath.
    void CarryToxicFumes()
    {
        if (!me->HasAura(SPELL_TOXIC_FUMES))
            Cast(SPELL_TOXIC_FUMES, me, true, "partner died");
        if (!me->HasAura(SPELL_UNCOILED_WRATH))
            Cast(SPELL_UNCOILED_WRATH, me, true, "partner died");
    }

    Unit* TankTarget()
    {
        return me->GetVictim() ? me->GetVictim() : SelectTarget(SelectTargetMethod::MaxThreat, 0);
    }

    // The ground the next acid splash can land on, shown to the bots until it lands: every point within the splash's
    // reach of a landing spot round the deluge's target, which is exempt (the deluge follows it).
    void NoteCausticSplashes(Unit const* target, uint32 landsInMs)
    {
        float const reach = CausticSplashMaxYd + BotHazard::GetAreaSpellRadius(SPELL_CAUSTIC_DELUGE_SPLASH, me);
        BotHazard::NotePendingImpact(me, target->GetPositionX(), target->GetPositionY(), reach, SPELL_CAUSTIC_DELUGE_SPLASH, landsInMs,
            target->GetGUID());
    }

    // Where an acid splash lands: a point within minYd to maxYd of `center` on the platform's floor (within
    // StoneBreakerPlatformYd of its height), never in the venom round it, whose bed lies 20 yd under the surface and out of
    // every player's reach. The globule's spell (1289993) puts its areatrigger on the map height at its point
    // (TARGET_DEST_DEST_GROUND), which at the platform's rim is the venom's bed under a floor the bots stand on, so that
    // height must be the platform's too. The last point tried when none is found.
    Position CausticSplashPoint(Position const& center, float minYd, float maxYd) const
    {
        Position const search(center.GetPositionX(), center.GetPositionY(), ArenaCentre.GetPositionZ());
        Position pos = search;
        for (uint32 attempt = 0; attempt < 32; ++attempt)
        {
            pos = RandomFloorPoint(me, search, minYd, maxYd);
            if (std::fabs(pos.GetPositionZ() - ArenaCentre.GetPositionZ()) <= StoneBreakerPlatformYd
                && std::fabs(me->GetMapHeight(pos.GetPositionX(), pos.GetPositionY(), pos.GetPositionZ()) - ArenaCentre.GetPositionZ())
                    <= StoneBreakerPlatformYd)
                break;
        }
        return pos;
    }

    // No swing for at least `ms` from now.
    void HoldSwing(uint32 ms)
    {
        if (me->getAttackTimer(BASE_ATTACK) < ms)
            me->setAttackTimer(BASE_ATTACK, ms);
    }

    // A cast with a cast time at a point: logged when it begins; the spell lands at the point when the cast time is over.
    void BeginCastAt(uint32 spellId, Position const& pos, Milliseconds castTime, uint32 landEvent, std::string_view note = {})
    {
        LogAbility(me, DATA_TWIN_FANGS, spellId, nullptr, note);
        _stoneBreakerTarget = pos;
        events.ScheduleEvent(landEvent, castTime);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim() && !me->IsEngaged())
            return;

        UpdateEnergy(diff);
        events.Update(diff);

        // The Sanguine Storm globs whose fall is over land.
        while (!_fallingGlobs.empty() && _fallingGlobs.front().first <= GameTime::GetGameTimeMS())
        {
            CastAt(SPELL_SANGUINE_STORM_IMPACT, _fallingGlobs.front().second);
            _fallingGlobs.pop_front();
        }

        // The Venomous Emergence hits whose venom has reached their players.
        while (!_emergenceHits.empty() && _emergenceHits.front().first <= GameTime::GetGameTimeMS())
        {
            Player* player = ObjectAccessor::GetPlayer(*me, _emergenceHits.front().second);
            _emergenceHits.pop_front();
            if (!player || !player->IsAlive())
                continue;
            me->CastSpell(player, SPELL_VENOMOUS_EMERGENCE_HIT, Triggered());
            GrantEternalVenom(me, player, SPELL_VENOMOUS_EMERGENCE_HIT, false, true);
        }

        while (uint32 eventId = events.ExecuteEvent())
        {
            if ((eventId == EVENT_CAUSTIC_DELUGE || eventId == EVENT_VENOMOUS_EMERGENCE || eventId == EVENT_STONE_BREAKER
                    || eventId == EVENT_COILING_ICHOR || eventId == EVENT_RAVENOUS_FEAST) && DelayWhileCasting(eventId))
                continue;

            switch (eventId)
            {
                case EVENT_SET:
                    ScheduleSet(0ms, _setsLeft - 1);
                    break;
                // Vexhul
                case EVENT_CAUSTIC_DELUGE:
                {
                    Unit* target = TankTarget();
                    _delugeTarget = target ? target->GetGUID() : ObjectGuid::Empty;
                    Cast(SPELL_CAUSTIC_DELUGE, target, false);
                    _splashesLeft = CausticSplashes;
                    // The deluge's 1 s cast, then the first splash.
                    events.ScheduleEvent(EVENT_CAUSTIC_SPLASH, 1s + CausticSplashDelay);
                    if (target)
                        NoteCausticSplashes(target, uint32((1s + CausticSplashDelay).count()));
                    break;
                }
                case EVENT_CAUSTIC_SPLASH:
                {
                    // An acid splash lands within 12 yd of the deluge's target and forms a Caustic Globule where it lands.
                    Unit* target = ObjectAccessor::GetUnit(*me, _delugeTarget);
                    if (!target || !target->IsAlive())
                        target = TankTarget();
                    if (target)
                    {
                        float const minYd = BotHazard::GetAreaSpellRadius(SPELL_CAUSTIC_DELUGE_SPLASH, me) + target->GetCombatReach()
                            + CausticSplashClearYd;
                        Position const splash = CausticSplashPoint(target->GetPosition(), minYd, std::max(minYd, CausticSplashMaxYd));
                        LogAbility(me, DATA_TWIN_FANGS, SPELL_CAUSTIC_DELUGE_SPLASH, nullptr, "acid splash");
                        me->CastSpell(splash, SPELL_CAUSTIC_DELUGE_SPLASH, Triggered());
                        me->CastSpell(splash, SPELL_CAUSTIC_GLOBULE_FORM, Triggered());
                    }
                    if (--_splashesLeft > 0)
                    {
                        events.ScheduleEvent(EVENT_CAUSTIC_SPLASH, CausticSplashInterval);
                        if (target)
                            NoteCausticSplashes(target, uint32(CausticSplashInterval.count()));
                    }
                    break;
                }
                case EVENT_VENOMOUS_EMERGENCE:
                    Cast(SPELL_VENOMOUS_EMERGENCE, me, false);
                    events.ScheduleEvent(EVENT_EMERGENCE_SPAWN, 3s);
                    break;
                case EVENT_EMERGENCE_SPAWN:
                {
                    // Each player is hit EmergenceHitMinMs to EmergenceHitMaxMs after the cast ends, and takes its stack then.
                    LogAbility(me, DATA_TWIN_FANGS, SPELL_VENOMOUS_EMERGENCE_HIT, nullptr, "all players");
                    for (Player* player : LivingPlayers(me))
                        _emergenceHits.push_back({ GameTime::GetGameTimeMS() + urand(EmergenceHitMinMs, EmergenceHitMaxMs), player->GetGUID() });
                    std::ranges::sort(_emergenceHits, {}, &std::pair<uint32, ObjectGuid>::first);
                    // The spawns rise from the venom off the platform's west edge, behind the raid, at three fixed points and
                    // at Vexhul's own depth: the pool's bed is no collision floor (the one under it lies 20 yd lower), so the
                    // height is not snapped to the ground.
                    for (uint32 i = 0; i < std::size(SpawnOfVexhulPoints); ++i)
                    {
                        Position const& point = SpawnOfVexhulPoints[i];
                        Position pos(point.GetPositionX(), point.GetPositionY(), me->GetPositionZ(), point.GetOrientation());
                        if (Creature* spawn = me->SummonCreature(NPC_SPAWN_OF_VEXHUL, pos, TEMPSUMMON_CORPSE_TIMED_DESPAWN, 10s))
                            spawn->AI()->SetData(DATA_SPIT_ORDER, i);
                    }
                    break;
                }
                case EVENT_STIR_THE_DEPTHS:
                    Cast(SPELL_STIR_THE_DEPTHS, me, true);
                    _stirWavesLeft = StirWaveEmissions;
                    events.ScheduleEvent(EVENT_STIR_THE_DEPTHS_WAVES, StirWaveFirstDelay);
                    break;
                case EVENT_STIR_THE_DEPTHS_WAVES:
                {
                    SpellInfo const* wavesSpell = sSpellMgr->GetSpellInfo(SPELL_STIR_THE_DEPTHS_WAVES, me->GetMap()->GetDifficultyID());
                    int32 const travelMs = int32(StirWaveReach / StirWaveSpeed * 1000.0f);
                    std::string bearings;
                    for (uint32 i = 0; i < StirWavesPerEmission; ++i)
                    {
                        float const bearing = frand(0.0f, 2.0f * float(M_PI));
                        Position start(FloodCentre.GetPositionX(), FloodCentre.GetPositionY(), FloodCentre.GetPositionZ(), bearing);
                        G3D::Vector3 const path[2] =
                        {
                            { start.GetPositionX(), start.GetPositionY(), start.GetPositionZ() },
                            { start.GetPositionX() + StirWaveReach * std::cos(bearing), start.GetPositionY() + StirWaveReach * std::sin(bearing),
                              start.GetPositionZ() }
                        };
                        if (AreaTrigger* wave = AreaTrigger::CreateAreaTrigger({ StirWaveAreaTrigger, false }, start, travelMs, me, nullptr,
                                { 0, 0 }, wavesSpell))
                            wave->InitSplines(path, StirWaveSpeed, false);
                        bearings += Trinity::StringFormat("{}{:.2f}", bearings.empty() ? "" : ", ", bearing);
                    }
                    LogAbility(me, DATA_TWIN_FANGS, SPELL_STIR_THE_DEPTHS_WAVES, nullptr, Trinity::StringFormat("{} wave(s) from the venom hole, bearings {}",
                        StirWavesPerEmission, bearings));
                    if (--_stirWavesLeft > 0)
                        events.ScheduleEvent(EVENT_STIR_THE_DEPTHS_WAVES, StirWaveInterval);
                    break;
                }
                // Ithraz
                case EVENT_STONE_BREAKER:
                {
                    Unit* target = TankTarget();
                    uint32 const slam = _stoneBreakerSlam++ % StoneBreakerSlams;
                    if (target)
                    {
                        Position const point = slam == 0 ? target->GetPosition() : NextStoneBreakerPoint(_stoneBreakerTarget);
                        BeginCastAt(SPELL_STONE_BREAKER, point, 1500ms, EVENT_STONE_BREAKER_IMPACT,
                            Trinity::StringFormat("slam {} of {} at ({:.1f}, {:.1f}, {:.1f}), tank {} {:.1f} yd away", slam + 1,
                                StoneBreakerSlams, point.GetPositionX(), point.GetPositionY(), point.GetPositionZ(), target->GetName(),
                                target->GetExactDist2d(point)));
                        // The slam's point is marked for its 1.5 s cast: everyone but its tank steps out (the slam must
                        // strike somebody, or it hits the whole raid).
                        BotHazard::NotePendingImpact(me, _stoneBreakerTarget.GetPositionX(), _stoneBreakerTarget.GetPositionY(),
                            BotHazard::GetAreaSpellRadius(SPELL_STONE_BREAKER, me), SPELL_STONE_BREAKER, 1500, target->GetGUID());
                        if (slam == 0)
                            StoneBreakerRoar(target);
                        _stoneBreakerCastMs = 1500;
                        // The 1.5 s cast at the slam's point: its start shows the cast bar and Ithraz's slam (precast
                        // SpellVisualAnim on the caster), its end the impact at the point. A refused cast lands as a
                        // triggered slam at the point when its cast time is over.
                        SpellCastResult const result = me->CastSpell(point, SPELL_STONE_BREAKER, CastSpellExtraArgs());
                        _stoneBreakerCast = result == SPELL_CAST_OK;
                        if (!_stoneBreakerCast)
                            LogEncounter(me, DATA_TWIN_FANGS, Trinity::StringFormat("Stone Breaker cast refused ({}): slam {} lands triggered",
                                uint32(result), slam + 1));
                    }
                    break;
                }
                case EVENT_STONE_BREAKER_IMPACT:
                    if (!_stoneBreakerCast)
                        me->CastSpell(_stoneBreakerTarget, SPELL_STONE_BREAKER, Triggered());
                    _stoneBreakerCast = false;
                    // A finished cast restarts the swing timer, as a cast with a cast bar does: the next slam's cast begins
                    // 2 s later, so Ithraz swings at nobody between the slams of a set.
                    _stoneBreakerCastMs = 0;
                    me->resetAttackTimer();
                    break;
                case EVENT_COILING_ICHOR:
                    Cast(SPELL_COILING_ICHOR, nullptr, false);
                    // The 3 s cast, then the ichor reaches its players a second later.
                    events.ScheduleEvent(EVENT_COILING_ICHOR_DEBUFF, 4s);
                    break;
                case EVENT_COILING_ICHOR_DEBUFF:
                    for (Player* player : RandomPlayers(me, CoilingIchorTargets()))
                        Cast(SPELL_COILING_ICHOR_DEBUFF, player, true);
                    break;
                case EVENT_RAVENOUS_FEAST:
                    Cast(SPELL_RAVENOUS_FEAST, nullptr, false);
                    _feastStrikes = 0;
                    events.ScheduleEvent(EVENT_RAVENOUS_FEAST_STRIKE, 4250ms);
                    break;
                case EVENT_RAVENOUS_FEAST_STRIKE:
                {
                    // The strikes fall within the 3.5 s aura at the start, 2 s and 3.5 s, each at Ithraz's tank: retail raid
                    // finder kills strike the same group of players three times, the tank among them every time.
                    SpellInfo const* feast = sSpellMgr->GetSpellInfo(SPELL_RAVENOUS_FEAST, DIFFICULTY_NONE);
                    uint32 const strikes = feast ? uint32(feast->GetEffect(EFFECT_0).CalcValue()) : 3;
                    if (Unit* tank = TankTarget())
                        CastAt(SPELL_RAVENOUS_FEAST_STRIKE, tank->GetPosition(), Trinity::StringFormat("strike {} at {}", _feastStrikes + 1, tank->GetName()));
                    if (++_feastStrikes < strikes)
                        events.ScheduleEvent(EVENT_RAVENOUS_FEAST_STRIKE, _feastStrikes == 1 ? 2000ms : 1500ms);
                    break;
                }
                // The submerge and the final abilities
                case EVENT_SUBMERGE:
                {
                    events.CancelEventGroup(GROUP_SET);
                    for (uint32 pending : { EVENT_EMERGENCE_SPAWN, EVENT_STONE_BREAKER_IMPACT, EVENT_COILING_ICHOR_DEBUFF, EVENT_RAVENOUS_FEAST_STRIKE,
                             EVENT_CAUSTIC_SPLASH })
                        events.CancelEvent(pending);
                    LogStage(me, DATA_TWIN_FANGS, "Stage One", "Submerge");
                    // Under the venom the twins stay attackable (retail raid finder kills keep hitting them until they rise,
                    // at a quarter of the rate) but hold no one in their reach: they stand submerged.
                    me->SetStandState(UNIT_STAND_STATE_SUBMERGED);
                    ShowerCorner(_corner);
                    events.ScheduleEvent(EVENT_SLICK_RINGS, SlickRingDelay);
                    events.ScheduleEvent(EVENT_NOXIOUS_SLICK, SlickDelay);
                    events.ScheduleEvent(EVENT_SUBMERGE_END, SubmergeLength);
                    break;
                }
                case EVENT_SLICK_RINGS:
                    ShowSlickRings();
                    break;
                case EVENT_NOXIOUS_SLICK:
                    LogEncounter(me, DATA_TWIN_FANGS, Trinity::StringFormat("{} ({}) Submerge: the venom lands in the Noxious Slick rings",
                        me->GetName(), me->GetEntry()));
                    break;
                case EVENT_ENERGY_RESUME:
                    _energyMs = 0;
                    me->SetPower(POWER_ENERGY, 0);
                    _submerged = false;
                    break;
                case EVENT_ENRAGE_TICK:
                    if (me->IsAlive())
                    {
                        uint32 const damage = IsVexhul() ? SPELL_CAUSTIC_RAIN_DAMAGE : SPELL_SANGUINE_STORM_ENRAGE_DAMAGE;
                        for (Player* player : LivingPlayers(me))
                            me->CastSpell(player, damage, Triggered());
                        events.ScheduleEvent(EVENT_ENRAGE_TICK, EnrageTickInterval);
                    }
                    break;
                case EVENT_SUBMERGE_END:
                    me->SetStandState(UNIT_STAND_STATE_STAND);
                    LogStage(me, DATA_TWIN_FANGS, "Submerge", "Stage One");
                    events.ScheduleEvent(EVENT_ENERGY_RESUME, SetsAfterSubmerge);
                    // Both twins come up beside the next corner: Ithraz there at once, Vexhul after Vile Flood.
                    _corner = (_corner + 1) % 3;
                    me->SetHomePosition(CornerPosition(_corner));
                    if (IsVexhul())
                    {
                        // Vexhul rises in the centre hole facing its tank; the cast's globule ring (1294293's precast visual)
                        // shows while it casts, and the torrent starts on that bearing.
                        Unit* floodTarget = TankTarget();
                        Position centre = FloodPoint;
                        centre.SetOrientation(floodTarget ? centre.GetAbsoluteAngle(floodTarget) : me->GetOrientation());
                        me->NearTeleportTo(centre);
                        _floodBearing = centre.GetOrientation();
                        _floodDirection = urand(0, 1) ? 1.0f : -1.0f;
                        _flooding = true;
                        LogEncounter(me, DATA_TWIN_FANGS, Trinity::StringFormat("{} ({}) rises at ({:.1f}, {:.1f}): Vile Flood turns {} from {}",
                            me->GetName(), me->GetEntry(), centre.GetPositionX(), centre.GetPositionY(),
                            _floodDirection > 0.0f ? "counter-clockwise" : "clockwise", floodTarget ? floodTarget->GetName() : std::string("nobody")));
                        PlaceSurge(centre.GetOrientation());
                        Unit* surge = ObjectAccessor::GetCreature(*me, _surge);
                        LogAbility(me, DATA_TWIN_FANGS, SPELL_VILE_FLOOD, surge ? surge : floodTarget);
                        SpellCastResult const result = me->CastSpell(surge ? surge : floodTarget ? floodTarget : me, SPELL_VILE_FLOOD);
                        if (result != SPELL_CAST_OK)
                            LogEncounter(me, DATA_TWIN_FANGS, Trinity::StringFormat("{} ({}) Vile Flood cast failed: {}", me->GetName(), me->GetEntry(), uint32(result)));
                        NoteFloodSweep(centre.GetOrientation(), 0, 4000);
                        _floodTicks = 0;
                        _floodHit.clear();
                        events.ScheduleEvent(EVENT_VILE_FLOOD_DAMAGE, 4s);
                    }
                    else
                    {
                        me->NearTeleportTo(me->GetHomePosition());
                        LogEncounter(me, DATA_TWIN_FANGS, Trinity::StringFormat("{} ({}) rises at corner {} ({:.1f}, {:.1f})", me->GetName(),
                            me->GetEntry(), _corner, me->GetHomePosition().GetPositionX(), me->GetHomePosition().GetPositionY()));
                        Cast(SPELL_SANGUINE_STORM, me, true);
                        _stormImpacts = 0;
                        events.ScheduleEvent(EVENT_SANGUINE_STORM_IMPACT, 1s);
                    }
                    ScheduleSet(SetsAfterSubmerge, 2);
                    break;
                case EVENT_VILE_FLOOD_DAMAGE:
                {
                    // The torrent runs for 14 s from Vexhul's tank around the platform; Vexhul turns with it, and the
                    // areatrigger of Vile Flood (42841) on Vexhul turns with Vexhul: the damage over time and Eternal
                    // Venom on its players.
                    uint32 const elapsedMs = _floodTicks * FloodTickMs;
                    float const bearing = FloodBearingAt(elapsedMs);
                    if (sLog->ShouldLog("scripts.venomous_abyss.edge", LOG_LEVEL_DEBUG))
                    {
                        AreaTrigger const* flood = me->GetAreaTrigger(SPELL_VILE_FLOOD);
                        TC_LOG_DEBUG("scripts.venomous_abyss.edge", "The Venomous Abyss: [3421 t={:.1f}s i{}] Vile Flood tick {}: bearing {:.3f}, Vexhul facing {:.3f}, areatrigger facing {:.3f}, "
                            "victim {}", instance->GetData(DATA_ENCOUNTER_ELAPSED + DATA_TWIN_FANGS) / 1000.0f, me->GetInstanceId(), _floodTicks, bearing,
                            me->GetOrientation(), flood ? flood->GetOrientation() : -1.0f, me->GetVictim() ? me->GetVictim()->GetName() : std::string("none"));
                    }
                    me->SetFacingTo(bearing);
                    PlaceSurge(bearing);
                    if (_floodTicks % 4 == 0)
                        NoteFloodSweep(bearing, elapsedMs, 1250);
                    std::vector<Player*> const inLine = PlayersInFlood(bearing);
                    for (Player* player : inLine)
                        _floodHit.insert(player->GetGUID());
                    if (_floodTicks == 0 || _floodTicks == 4)
                        LogEncounter(me, DATA_TWIN_FANGS, Trinity::StringFormat("{} ({}) Vile Flood: {} player(s) in the line, {} alive on the map; aura {}, areatrigger {}",
                            me->GetName(), me->GetEntry(), inLine.size(), LivingPlayers(me).size(), me->HasAura(SPELL_VILE_FLOOD) ? "on" : "missing",
                            me->GetAreaTrigger(SPELL_VILE_FLOOD) ? "on" : "missing"));
                    if (++_floodTicks * FloodTickMs < FloodDurationMs)
                        events.ScheduleEvent(EVENT_VILE_FLOOD_DAMAGE, Milliseconds(FloodTickMs));
                    else
                    {
                        LogEncounter(me, DATA_TWIN_FANGS, Trinity::StringFormat("{} ({}) Vile Flood ends: {} player(s) in the line over its sweep",
                            me->GetName(), me->GetEntry(), _floodHit.size()));
                        _flooding = false;
                        _offSpawnWaitMs = 1000;
                        DespawnSurge();
                        me->NearTeleportTo(me->GetHomePosition());
                        LogEncounter(me, DATA_TWIN_FANGS, Trinity::StringFormat("{} ({}) rises at corner {} ({:.1f}, {:.1f})", me->GetName(),
                            me->GetEntry(), _corner, me->GetHomePosition().GetPositionX(), me->GetHomePosition().GetPositionY()));
                    }
                    break;
                }
                case EVENT_SANGUINE_STORM_IMPACT:
                {
                    // A glob each second falls near a random player, on the surface that player stands on; its point is
                    // marked while it falls and the impact lands SanguineStormFallMs later.
                    for (Player* player : RandomPlayers(me, 1))
                    {
                        Position const pos = RandomSurfacePoint(me, player->GetPosition(), 0.0f, 5.0f);
                        BotHazard::NotePendingImpact(me, pos.GetPositionX(), pos.GetPositionY(),
                            BotHazard::GetAreaSpellRadius(SPELL_SANGUINE_STORM_IMPACT, me), SPELL_SANGUINE_STORM_IMPACT, SanguineStormFallMs);
                        _fallingGlobs.push_back({ GameTime::GetGameTimeMS() + SanguineStormFallMs, pos });
                    }
                    if (++_stormImpacts < 18)
                        events.ScheduleEvent(EVENT_SANGUINE_STORM_IMPACT, 1s);
                    break;
                }
                default:
                    break;
            }
        }

        // Vexhul neither swings nor turns to its victim while it pours Vile Flood. The creature's update swings after this
        // whenever the attack timer is out, so a held swing keeps the timer from running out.
        if (_flooding)
        {
            HoldSwing(FloodTickMs);
            return;
        }

        // Ithraz neither swings nor lances while it casts Stone Breaker.
        if (_stoneBreakerCastMs)
        {
            _stoneBreakerCastMs = _stoneBreakerCastMs > diff ? _stoneBreakerCastMs - diff : 0;
            HoldSwing(std::max<uint32>(_stoneBreakerCastMs, 1));
            return;
        }

        // A twin holds its spawn point: a twin found off it (a pull or a knockback) is logged once per pull. A teleport
        // to another grid cell moves the creature at the end of the map's update, so the test waits a second after one.
        if (_offSpawnWaitMs > diff)
            _offSpawnWaitMs -= diff;
        else
            _offSpawnWaitMs = 0;
        if (!_offSpawnLogged && !_offSpawnWaitMs && me->GetExactDist2d(me->GetHomePosition()) > 3.0f)
        {
            _offSpawnLogged = true;
            LogEncounter(me, DATA_TWIN_FANGS, Trinity::StringFormat("{} ({}) off its spawn point: at ({:.1f}, {:.1f}), {:.1f} yd from it",
                me->GetName(), me->GetEntry(), me->GetPositionX(), me->GetPositionY(), me->GetExactDist2d(me->GetHomePosition())));
        }

        // A twin's swing at a target out of melee range is its ranged lance.
        Unit* victim = me->GetVictim();
        if (victim && !me->HasUnitState(UNIT_STATE_CASTING) && me->isAttackReady() && !me->IsWithinMeleeRange(victim))
        {
            Cast(IsVexhul() ? SPELL_CONCENTRATED_SPITTLE : SPELL_CLOTTED_BOLT, victim, true);
            me->resetAttackTimer();
            return;
        }

        DoMeleeAttackIfReady();
    }

private:
    uint32 _setsLeft = 0;
    uint32 _floodTicks = 0;
    float _floodBearing = 0.0f;
    float _floodDirection = 1.0f;
    bool _flooding = false;
    bool _submerged = false;
    bool _enraged = false;
    uint32 _fills = 0;
    uint32 _energyMs = 0;
    bool _offSpawnLogged = false;
    uint32 _offSpawnWaitMs = 0;
    ObjectGuid _surge;
    uint32 _corner = 0;
    std::vector<Position> _slickPoints;
    uint32 _stormImpacts = 0;
    uint32 _feastStrikes = 0;
    uint32 _splashesLeft = 0;
    uint32 _stirWavesLeft = 0;
    ObjectGuid _delugeTarget;
    Position _stoneBreakerTarget;
    uint32 _stoneBreakerSlam = 0;
    uint32 _stoneBreakerCastMs = 0;
    bool _stoneBreakerCast = false;
    std::set<ObjectGuid> _floodHit;
    std::deque<std::pair<uint32, Position>> _fallingGlobs;
    std::deque<std::pair<uint32, ObjectGuid>> _emergenceHits;
};

// 264023 - Spawn of Vexhul: joins the fight where Venomous Emergence calls it, never moves, and spits (Corrosive Spit, a 5 s cast) at
// a player every 7 s, the three spawns about a second apart; the line of toxin that follows hits the players in it.
struct npc_twin_fangs_spawn_of_vexhul : public ScriptedAI
{
    npc_twin_fangs_spawn_of_vexhul(Creature* creature) : ScriptedAI(creature)
    {
        SetCombatMovement(false);
    }

    enum Events : uint32
    {
        EVENT_SPIT = 1,
        EVENT_SPIT_LINE
    };

    // The three spawns start their first Corrosive Spit 1.2 s, 2.3 s and 3.2 s after they rise, one after another.
    static constexpr Milliseconds FirstSpit[3] = { 1200ms, 2300ms, 3200ms };

    void SetData(uint32 type, uint32 value) override
    {
        if (type == DATA_SPIT_ORDER && value < std::size(FirstSpit))
            _events.RescheduleEvent(EVENT_SPIT, FirstSpit[value]);
    }

    void IsSummonedBy(WorldObject* summoner) override
    {
        if (Creature const* boss = summoner->ToCreature())
            me->SetFaction(boss->GetFaction());
        LogEncounter(me, DATA_TWIN_FANGS, Trinity::StringFormat("{} ({}) joins the fight", me->GetName(), me->GetEntry()));
        DoZoneInCombat();
        _events.ScheduleEvent(EVENT_SPIT, 3s);
    }

    void JustDied(Unit* /*killer*/) override
    {
        LogEncounter(me, DATA_TWIN_FANGS, Trinity::StringFormat("{} ({}) dies", me->GetName(), me->GetEntry()));
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_SPIT:
                {
                    if (me->HasUnitState(UNIT_STATE_CASTING))
                    {
                        _events.Repeat(500ms);
                        break;
                    }
                    std::vector<Player*> targets = RandomPlayers(me, 1, me->GetVictim());
                    if (targets.empty())
                    {
                        _events.Repeat(1s);
                        break;
                    }
                    LogAbility(me, DATA_TWIN_FANGS, SPELL_CORROSIVE_SPIT, targets.front());
                    me->CastSpell(targets.front(), SPELL_CORROSIVE_SPIT, CastSpellExtraArgs());
                    _bearing = me->GetAbsoluteAngle(targets.front());
                    _events.ScheduleEvent(EVENT_SPIT_LINE, 5s);
                    _events.ScheduleEvent(EVENT_SPIT, 7s);
                    break;
                }
                case EVENT_SPIT_LINE:
                    // The line is the areatrigger of Corrosive Spit (42733): damage and Eternal Venom on the players it holds.
                    break;
                default:
                    break;
            }
        }

        DoMeleeAttackIfReady();
    }

private:
    EventMap _events;
    float _bearing = 0.0f;
};

// 257911 - Zul'jan, 259854 - Hex Lord Malacrass (DungeonEncounter 3429), Normal abilities. Stage One is Zul'jan alone
// (Malacrass waits); when Zul'jan's health runs out he is held at 1 health and Stage Two begins with Malacrass; when
// Malacrass's health runs out he is held at 1 health and the Intermission begins. The Intermission is a 38 s timer:
// Zul'jan's maximum health rises to 230% and Malacrass's to 113%; Malacrass takes no damage (Deathguard) and Soulbinding
// heals him 2% a second; Zul'jan can be attacked, is held at 1 health and Ghastly Regeneration heals him 2% a second while
// doubling his damage taken. Stage Three starts both bosses from the health the Intermission left them and Soulbound
// shares their damage: what one takes is also dealt to the other, until both are dead. Timed abilities run from the
// stage's start. In raid finder the stage timelines are those of the retail raid finder kills: Malacrass stands dormant
// for the first 8.2 s of Stage Two, and each cast starts at its retail completion time less its cast time.
struct boss_coiled_altar : public VenomousAbyssBossAI
{
    boss_coiled_altar(Creature* creature) : VenomousAbyssBossAI(creature) { }

    enum Stage : uint8
    {
        STAGE_ONE = 1,
        STAGE_TWO,
        STAGE_INTERMISSION,
        STAGE_THREE
    };

    enum Events : uint32
    {
        EVENT_FANGS = 1,
        EVENT_TOXIC_DELUGE,
        EVENT_AXEGRINDER,
        EVENT_AXEGRINDER_SUMMON,
        EVENT_SEVER,
        EVENT_VENOMFANG,
        EVENT_GUILLOTINE,
        EVENT_GUILLOTINE_HIT,
        EVENT_DREAD_BOLT,
        EVENT_DREADMARCH,
        EVENT_DREADMARCH_RESOLVE,
        EVENT_GLOOMBOMB,
        EVENT_SOUL_SEVER,
        EVENT_ETERNAL_NIGHTFALL,
        EVENT_SOULBINDING,
        EVENT_GHASTLY_REGENERATION,
        EVENT_STAGE_THREE,
        EVENT_DEFILEMENT,
        EVENT_BLIGHTED_SEVER,
        EVENT_WIPE_CHECK,
        EVENT_DELUGE_IMPACT,
        EVENT_SEVER_RESOLVE,
        EVENT_SOUL_FRAGMENTS,
        EVENT_MALACRASS_WAKES
    };

    bool RaidFinder() const { return me->GetMap()->IsLFR(); }

    bool IsZuljan() const { return me->GetEntry() == BOSS_ZULJAN; }

    static char const* StageName(uint8 stage)
    {
        switch (stage)
        {
            case STAGE_ONE: return "Stage One";
            case STAGE_TWO: return "Stage Two";
            case STAGE_INTERMISSION: return "Intermission";
            case STAGE_THREE: return "Stage Three";
            default: return "?";
        }
    }

    void Reset() override
    {
        _Reset();
        _stage = STAGE_ONE;
        _delugeCount = 0;
        _dreadmarchCount = 0;
        _gloombombCount = 0;
        _venomfangs = 0;
        _severs = 0;
        for (uint32 spellId : { SPELL_DREADFUL_PRESENCE, SPELL_DEATHGUARD, SPELL_SOULBINDING, SPELL_GHASTLY_REGENERATION, SPELL_GHASTLY_REGENERATION_AURA,
                 SPELL_FANGS_OF_THE_COILED_ALTAR, SPELL_DEFILEMENT, SPELL_SOULBOUND })
            me->RemoveAurasDueToSpell(spellId);
        RestoreMaxHealth();
        _vessel = false;
        SetDormant(!IsZuljan());
    }

    // The Intermission raises both bosses' maximum health; a reset gives back the maximum the pull started with, and the
    // regeneration the Intermission and Stage Three turn off.
    void RestoreMaxHealth()
    {
        me->SetRegenerateHealth(true);
        if (!_healthRaised)
            return;
        _healthRaised = false;
        me->SetStatPctModifier(UNIT_MOD_HEALTH, TOTAL_PCT, _healthPctModifier);
        if (me->IsAlive())
            me->SetFullHealth();
    }

    // The Intermission's maximum health: `pct` of the pull's, through the health modifier so a later stat update keeps it;
    // the current health is kept. Neither boss regenerates from here on: the core heals a raid boss that cannot reach its
    // victim by a third of its maximum health every 2 s.
    void RaiseMaxHealth(uint32 pct)
    {
        me->SetRegenerateHealth(false);
        uint64 const health = me->GetHealth();
        uint64 const before = me->GetMaxHealth();
        if (!_healthRaised)
        {
            _healthRaised = true;
            _healthPctModifier = me->GetPctModifierValue(UNIT_MOD_HEALTH, TOTAL_PCT);
        }
        me->SetStatPctModifier(UNIT_MOD_HEALTH, TOTAL_PCT, _healthPctModifier * pct / 100.0f);
        me->SetHealth(std::max<uint64>(health, 1));
        LogEncounter(me, DATA_COILED_ALTAR, Trinity::StringFormat("{} ({}) maximum health {} -> {} ({}%), health {}", me->GetName(),
            me->GetEntry(), before, me->GetMaxHealth(), pct, me->GetHealth()));
    }

    // Zul'jan in the Intermission: attackable and holding his threat list, but rooted and not swinging while Ghastly
    // Regeneration raises him.
    void SetVessel(bool vessel)
    {
        _vessel = vessel;
        if (vessel)
            SetDormant(false);
        me->SetControlled(vessel, UNIT_STATE_ROOT);
    }

    // A dormant boss stands passive, cannot be targeted and takes no damage: Malacrass in Stage One, Zul'jan after his
    // fall. An evading boss is not rooted (a rooted creature ends its walk home where it stands); JustReachedHome roots it.
    void SetDormant(bool dormant)
    {
        _dormant = dormant;
        me->SetReactState(dormant ? REACT_PASSIVE : REACT_AGGRESSIVE);
        me->SetControlled(dormant && !me->HasUnitState(UNIT_STATE_EVADE), UNIT_STATE_ROOT);
        if (dormant)
            me->SetUnitFlag(UNIT_FLAG_NON_ATTACKABLE_2);
        else
            me->RemoveUnitFlag(UNIT_FLAG_NON_ATTACKABLE_2);
        if (dormant)
        {
            me->InterruptNonMeleeSpells(false);
            me->AttackStop();
        }
    }

    void LogStageChange(uint8 stage)
    {
        LogStage(me, DATA_COILED_ALTAR, _stage == stage ? "pull" : StageName(_stage), StageName(stage));
        _stage = stage;
    }

    Creature* Partner() const
    {
        return instance->GetCreature(IsZuljan() ? DATA_CREATURE_MALACRASS : DATA_CREATURE_ZULJAN);
    }

    void JustEngagedWith(Unit* who) override
    {
        VenomousAbyssBossAI::JustEngagedWith(who);
        LogStageChange(STAGE_ONE);
        if (!IsZuljan())
            return;

        bool const lfr = RaidFinder();
        events.ScheduleEvent(EVENT_FANGS, 0ms);
        events.ScheduleEvent(EVENT_TOXIC_DELUGE, lfr ? 2400ms : 2000ms);
        events.ScheduleEvent(EVENT_AXEGRINDER, lfr ? 14100ms : 12000ms);
        events.ScheduleEvent(EVENT_SEVER, lfr ? 23500ms : 20000ms);
        events.ScheduleEvent(EVENT_VENOMFANG, lfr ? 32900ms : 28000ms);
        events.ScheduleEvent(EVENT_GUILLOTINE, lfr ? 45900ms : 42000ms);
        _delugeCount = 1;
    }

    void EnterEvadeMode(EvadeReason why) override
    {
        _vessel = false;
        me->SetControlled(false, UNIT_STATE_ROOT);
        VenomousAbyssBossAI::EnterEvadeMode(why);
        RestoreMaxHealth();
        SetDormant(!IsZuljan());
    }

    void JustReachedHome() override
    {
        VenomousAbyssBossAI::JustReachedHome();
        SetDormant(!IsZuljan());
    }

    void DamageTaken(Unit* attacker, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        if (_dormant)
        {
            damage = 0;
            return;
        }
        if (_stage == STAGE_THREE)
        {
            ShareSoulboundDamage(attacker, damage);
            return;
        }
        if (damage < me->GetHealth())
            return;

        // The Intermission's Zul'jan cannot die: he is held at 1 health while Ghastly Regeneration heals him.
        if (_stage == STAGE_INTERMISSION && IsZuljan())
            damage = me->GetHealth() - 1;
        // The first two stages end when the boss's health runs out: it is held at 1 health.
        else if (_stage == STAGE_ONE && IsZuljan())
        {
            damage = me->GetHealth() - 1;
            EndStageOne();
        }
        else if (_stage == STAGE_TWO && !IsZuljan())
        {
            damage = me->GetHealth() - 1;
            EndStageTwo();
        }
    }

    // Soulbound: the damage one boss takes is also dealt, in the same amount, to the other while it lives. The forwarded
    // part is not the attacker's damage a second time, so the recorded damage of Stage Three is the larger pool.
    void ShareSoulboundDamage(Unit* attacker, uint32 damage)
    {
        if (!damage || ReceivingSharedDamage())
            return;
        Creature* partner = Partner();
        if (!partner || !partner->IsAlive())
            return;
        uint32 const forwarded = uint32(std::min<uint64>(damage, partner->GetHealth()));
        DealForwardedDamage(attacker, partner, forwarded);
        _sharedForwarded += forwarded;
        uint32 const now = getMSTime();
        if (_sharedLogMs && getMSTimeDiff(_sharedLogMs, now) < 2000 && partner->IsAlive())
            return;
        _sharedLogMs = now;
        uint64 const health = me->GetHealth() > damage ? me->GetHealth() - damage : 0;
        LogEncounter(me, DATA_COILED_ALTAR, Trinity::StringFormat("shared health: {} ({}) takes {} -> {:.1f}% health ({}), {} forwarded to {} ({}) since the last line -> {:.1f}% health ({})",
            me->GetName(), me->GetEntry(), damage, 100.0f * health / std::max<uint64>(me->GetMaxHealth(), 1), health, _sharedForwarded,
            partner->GetName(), partner->GetEntry(), partner->GetHealthPct(), partner->GetHealth()));
        _sharedForwarded = 0;
    }

    // Every Coalesced Venom of this boss bursts (Venom Rupture), or only those `filter` accepts.
    template <typename Filter>
    void RuptureVenoms(Filter filter, std::string_view why)
    {
        std::vector<Creature*> venoms;
        for (ObjectGuid const& guid : summons)
            if (Creature* summon = ObjectAccessor::GetCreature(*me, guid); summon && summon->GetEntry() == NPC_COALESCED_VENOM
                && summon->IsAlive() && filter(summon))
                venoms.push_back(summon);
        if (venoms.empty())
            return;
        LogEncounter(me, DATA_COILED_ALTAR, Trinity::StringFormat("{} Coalesced Venom(s) burst: {}", venoms.size(), why));
        for (Creature* venom : venoms)
            if (venom->IsAIEnabled())
                venom->AI()->DoAction(ACTION_RUPTURE);
    }

    // Stage One -> Stage Two (Zul'jan): the stage-one timeline stops, the Coalesced Venoms burst, the Axegrinders leave and
    // Malacrass wakes.
    void EndStageOne()
    {
        LogStageChange(STAGE_TWO);
        events.Reset();
        RuptureVenoms([](Creature const*) { return true; }, "Zul'jan falls");
        // The Axegrinders spin on to the end of their own life.
        summons.DespawnEntry(NPC_COALESCED_VENOM);
        SetDormant(true);
        if (Creature* malacrass = Partner(); malacrass && malacrass->IsAIEnabled())
            malacrass->AI()->DoAction(ACTION_STAGE_TWO);
    }

    void StartStageTwo()
    {
        LogStageChange(STAGE_TWO);
        events.Reset();
        if (RaidFinder())
        {
            DoZoneInCombat(me);
            events.ScheduleEvent(EVENT_MALACRASS_WAKES, 8200ms);
            return;
        }
        WakeMalacrass(0ms);
    }

    // Malacrass rises to fight: `delay` shifts his Stage Two timeline from the stage's start.
    void WakeMalacrass(Milliseconds delay)
    {
        LogEncounter(me, DATA_COILED_ALTAR, Trinity::StringFormat("{} ({}) wakes", me->GetName(), me->GetEntry()));
        bool const lfr = RaidFinder();
        SetDormant(false);
        DoZoneInCombat(me);
        if (Unit* victim = SelectTarget(SelectTargetMethod::MaxThreat, 0))
            AttackStart(victim);
        Cast(SPELL_DREADFUL_PRESENCE, me, true);
        events.ScheduleEvent(EVENT_DREAD_BOLT, lfr ? 10300ms - delay : 1500ms);
        events.ScheduleEvent(EVENT_DREADMARCH, lfr ? 14200ms - delay : 6000ms);
        events.ScheduleEvent(EVENT_GLOOMBOMB, lfr ? 31800ms - delay : 20000ms);
        events.ScheduleEvent(EVENT_SOUL_SEVER, lfr ? 45900ms - delay : 32500ms);
        events.ScheduleEvent(EVENT_ETERNAL_NIGHTFALL, lfr ? 78000ms - delay : 70000ms);
        _dreadmarchCount = 1;
        _gloombombCount = 1;
    }

    // Stage Two -> Intermission (Malacrass): Deathguard, then Soulbinding raises Zul'jan.
    void EndStageTwo()
    {
        LogStageChange(STAGE_INTERMISSION);
        events.Reset();
        summons.DespawnAll();
        SetDormant(true);
        me->RemoveAurasDueToSpell(SPELL_DREADFUL_PRESENCE);
        Cast(SPELL_DEATHGUARD, me, true);
        RaiseMaxHealth(113);
        events.ScheduleEvent(EVENT_SOULBINDING, 2800ms);
        events.ScheduleEvent(EVENT_STAGE_THREE, 38s);
        events.ScheduleEvent(EVENT_WIPE_CHECK, 1s);
        if (Creature* zuljan = Partner(); zuljan && zuljan->IsAIEnabled())
            zuljan->AI()->DoAction(ACTION_INTERMISSION);
    }

    void StartStageThree()
    {
        LogStageChange(STAGE_THREE);
        events.Reset();
        for (uint32 spellId : { SPELL_DEATHGUARD, SPELL_SOULBINDING, SPELL_GHASTLY_REGENERATION, SPELL_GHASTLY_REGENERATION_AURA })
            me->RemoveAurasDueToSpell(spellId);
        me->InterruptNonMeleeSpells(false);
        SetVessel(false);
        SetDormant(false);
        Cast(SPELL_SOULBOUND, me, true);
        LogEncounter(me, DATA_COILED_ALTAR, Trinity::StringFormat("{} ({}) starts Stage Three at {} health ({:.1f}% of {})", me->GetName(),
            me->GetEntry(), me->GetHealth(), me->GetHealthPct(), me->GetMaxHealth()));
        DoZoneInCombat(me);
        if (Unit* victim = SelectTarget(SelectTargetMethod::MaxThreat, 0))
            AttackStart(victim);
        if (IsZuljan())
        {
            bool const lfr = RaidFinder();
            events.ScheduleEvent(EVENT_DEFILEMENT, lfr ? 2600ms : 0ms);
            events.ScheduleEvent(EVENT_TOXIC_DELUGE, lfr ? 4600ms : 2000ms);
            events.ScheduleEvent(EVENT_BLIGHTED_SEVER, lfr ? 31700ms : 29000ms);
            _delugeCount = 1;
        }
        else
        {
            events.ScheduleEvent(EVENT_DREAD_BOLT, 2s);
            events.ScheduleEvent(EVENT_ETERNAL_NIGHTFALL, 35s);
        }
    }

    void DoAction(int32 action) override
    {
        switch (action)
        {
            case ACTION_STAGE_TWO:
                StartStageTwo();
                break;
            case ACTION_INTERMISSION:
                LogStageChange(STAGE_INTERMISSION);
                events.Reset();
                summons.DespawnAll();
                SetDormant(true);
                RaiseMaxHealth(230);
                events.ScheduleEvent(EVENT_GHASTLY_REGENERATION, 2900ms);
                break;
            case ACTION_STAGE_THREE:
                StartStageThree();
                break;
            default:
                break;
        }
    }

    Unit* TankTarget()
    {
        return me->GetVictim() ? me->GetVictim() : SelectTarget(SelectTargetMethod::MaxThreat, 0);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!me->IsEngaged())
            return;
        if (!_dormant && !UpdateVictim() && !me->IsEngaged())
            return;

        events.Update(diff);

        while (uint32 eventId = events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_SEVER:
                case EVENT_VENOMFANG:
                case EVENT_GUILLOTINE:
                case EVENT_DREADMARCH:
                case EVENT_GLOOMBOMB:
                case EVENT_SOUL_SEVER:
                case EVENT_ETERNAL_NIGHTFALL:
                case EVENT_AXEGRINDER:
                case EVENT_BLIGHTED_SEVER:
                    if (DelayWhileCasting(eventId))
                        continue;
                    break;
                default:
                    break;
            }

            switch (eventId)
            {
                // Stage One and Stage Three: Zul'jan
                case EVENT_FANGS:
                    Cast(SPELL_FANGS_OF_THE_COILED_ALTAR, me, true);
                    events.ScheduleEvent(EVENT_FANGS, 85s);
                    break;
                case EVENT_TOXIC_DELUGE:
                {
                    Cast(SPELL_TOXIC_DELUGE, me, true);
                    // The crucible's venom lands at several points around Zul'jan, marked on the floor for 2 s; a
                    // Coalesced Venom rises at each.
                    _delugePoints.clear();
                    for (uint32 i = 0; i < DelugeImpacts; ++i)
                    {
                        Position const pos = RandomFloorPoint(me, me->GetPosition(), 8.0f, 28.0f);
                        _delugePoints.push_back(pos);
                        BotHazard::NotePendingImpact(me, pos.GetPositionX(), pos.GetPositionY(), 4.0f, SPELL_TOXIC_DELUGE_IMPACT, 2000);
                    }
                    events.ScheduleEvent(EVENT_DELUGE_IMPACT, 2s);
                    // A second Deluge follows the first: 43 s later in Stage One (49.3 s in raid finder), 41 s in Stage Three.
                    if (_delugeCount++ == 1)
                        events.ScheduleEvent(EVENT_TOXIC_DELUGE, _stage != STAGE_ONE ? 39000ms : RaidFinder() ? 49300ms : 41000ms);
                    break;
                }
                case EVENT_DELUGE_IMPACT:
                    for (Position const& pos : _delugePoints)
                    {
                        me->CastSpell(pos, SPELL_TOXIC_DELUGE_IMPACT, Triggered());
                        me->SummonCreature(NPC_COALESCED_VENOM, pos, TEMPSUMMON_MANUAL_DESPAWN);
                    }
                    LogEncounter(me, DATA_COILED_ALTAR, Trinity::StringFormat("Toxic Deluge lands: {} Coalesced Venom(s) rise", _delugePoints.size()));
                    _delugePoints.clear();
                    break;
                case EVENT_AXEGRINDER:
                    Cast(SPELL_AXEGRINDER, me, false);
                    events.ScheduleEvent(EVENT_AXEGRINDER_SUMMON, 3s);
                    break;
                case EVENT_AXEGRINDER_SUMMON:
                    for (uint32 i = 0; i < 5; ++i)
                    {
                        Position const pos = RandomFloorPoint(me, me->GetPosition(), 6.0f, 12.0f);
                        me->SummonCreature(NPC_AXEGRINDER, pos, TEMPSUMMON_CORPSE_TIMED_DESPAWN, 10s);
                    }
                    break;
                case EVENT_SEVER:
                    Cast(SPELL_SEVER, TankTarget(), false);
                    events.ScheduleEvent(EVENT_SEVER_RESOLVE, 3s);
                    // 17 s after the first, then every 17 s while Stage One lasts; in raid finder 20 s after the first, then
                    // every 24.7 s.
                    events.ScheduleEvent(EVENT_SEVER, !RaidFinder() ? 17000ms : _severs++ == 0 ? 20000ms : 24700ms);
                    break;
                case EVENT_VENOMFANG:
                {
                    std::vector<Player*> players = RandomPlayers(me, 1, me->GetVictim());
                    Cast(SPELL_VENOMFANG, players.empty() ? nullptr : players.front(), false);
                    if (_venomfangs++ == 0)
                        events.ScheduleEvent(EVENT_VENOMFANG, 35s);
                    break;
                }
                case EVENT_GUILLOTINE:
                    Cast(SPELL_GUILLOTINE, nullptr, false);
                    events.ScheduleEvent(EVENT_GUILLOTINE_HIT, 3500ms);
                    break;
                case EVENT_GUILLOTINE_HIT:
                    for (Player* player : RandomPlayers(me, 1, me->GetVictim()))
                        Cast(SPELL_GUILLOTINE_HIT, player, true);
                    break;
                case EVENT_SEVER_RESOLVE:
                {
                    // Sever's cleave destroys the Coalesced Venoms in its cone.
                    float const range = 35.0f;
                    RuptureVenoms([this, range](Creature const* venom)
                    {
                        return me->GetExactDist2d(venom) <= range && me->HasInArc(float(M_PI) / 2.0f, venom);
                    }, "Sever cleaves them");
                    break;
                }
                case EVENT_DEFILEMENT:
                    Cast(SPELL_DEFILEMENT, me, true);
                    break;
                case EVENT_BLIGHTED_SEVER:
                    Cast(SPELL_BLIGHTED_SEVER, TankTarget(), false);
                    break;
                case EVENT_GHASTLY_REGENERATION:
                    SetVessel(true);
                    Cast(SPELL_GHASTLY_REGENERATION, me, true);
                    Cast(SPELL_GHASTLY_REGENERATION_AURA, me, true);
                    break;
                // Malacrass
                case EVENT_DREAD_BOLT:
                {
                    Unit* target = urand(0, 99) < 61 ? TankTarget() : nullptr;
                    if (!target)
                        if (std::vector<Player*> players = RandomPlayers(me, 1, me->GetVictim()); !players.empty())
                            target = players.front();
                    Cast(SPELL_DREAD_BOLT, target ? target : TankTarget(), true);
                    events.Repeat(2s);
                    break;
                }
                case EVENT_DREADMARCH:
                    Cast(SPELL_DREADMARCH, nullptr, false);
                    events.ScheduleEvent(EVENT_DREADMARCH_RESOLVE, 12s);
                    if (_dreadmarchCount++ == 1)
                        events.ScheduleEvent(EVENT_DREADMARCH, 35s);
                    break;
                case EVENT_DREADMARCH_RESOLVE:
                    // The possessed players are freed: a Manifestation of Dread rises at each.
                    for (Player* player : RandomPlayers(me, 5, me->GetVictim()))
                    {
                        LogAbility(me, DATA_COILED_ALTAR, SPELL_DREADMARCH_DEBUFF, player, "freed, a Manifestation of Dread rises");
                        me->SummonCreature(NPC_MANIFESTATION_OF_DREAD, player->GetPosition(), TEMPSUMMON_CORPSE_TIMED_DESPAWN, 10s);
                    }
                    break;
                case EVENT_GLOOMBOMB:
                {
                    std::vector<Player*> players = RandomPlayers(me, 1, me->GetVictim());
                    Cast(SPELL_GLOOMBOMB, players.empty() ? nullptr : players.front(), false);
                    if (_gloombombCount++ == 1)
                        events.ScheduleEvent(EVENT_GLOOMBOMB, 40s);
                    break;
                }
                case EVENT_SOUL_SEVER:
                    Cast(SPELL_SOUL_SEVER, TankTarget(), false);
                    break;
                case EVENT_MALACRASS_WAKES:
                    WakeMalacrass(8200ms);
                    break;
                case EVENT_ETERNAL_NIGHTFALL:
                    Cast(SPELL_ETERNAL_NIGHTFALL, me, false);
                    break;
                // The Intermission
                case EVENT_SOULBINDING:
                    Cast(SPELL_SOULBINDING, me, true);
                    _fragmentWaves = 0;
                    events.ScheduleEvent(EVENT_SOUL_FRAGMENTS, 4s);
                    break;
                case EVENT_SOUL_FRAGMENTS:
                    // While the ritual holds, fragments of Malacrass tear out of Zul'jan and creep back to him.
                    if (Creature* zuljan = Partner())
                        for (uint32 i = 0; i < 2; ++i)
                            me->SummonCreature(NPC_SOUL_FRAGMENT, RandomFloorPoint(zuljan, zuljan->GetPosition(), 12.0f, 22.0f),
                                TEMPSUMMON_TIMED_DESPAWN, 30s);
                    if (++_fragmentWaves < FragmentWaves)
                        events.Repeat(1s);
                    break;
                case EVENT_STAGE_THREE:
                    StartStageThree();
                    if (Creature* zuljan = Partner(); zuljan && zuljan->IsAIEnabled())
                        zuljan->AI()->DoAction(ACTION_STAGE_THREE);
                    break;
                case EVENT_WIPE_CHECK:
                    if (LivingPlayers(me).empty())
                    {
                        EnterEvadeMode(EvadeReason::NoHostiles);
                        return;
                    }
                    events.Repeat(1s);
                    break;
                default:
                    break;
            }
        }

        if (!_dormant && !_vessel)
            DoMeleeAttackIfReady();
    }

private:
    static constexpr uint32 DelugeImpacts = 5;
    static constexpr uint32 FragmentWaves = 24;

    uint8 _stage = STAGE_ONE;
    bool _dormant = false;
    bool _vessel = false;
    bool _healthRaised = false;
    float _healthPctModifier = 1.0f;
    uint32 _sharedForwarded = 0;
    uint32 _sharedLogMs = 0;
    std::vector<Position> _delugePoints;
    uint32 _fragmentWaves = 0;
    uint32 _delugeCount = 0;
    uint32 _venomfangs = 0;
    uint32 _severs = 0;
    uint32 _dreadmarchCount = 0;
    uint32 _gloombombCount = 0;
};

// The adds that only cast on a timeline: the cast, its target, the delay from the add's rise and the repeat period.
// A summoned add takes the faction of its summoner.
namespace
{
enum AddTarget : uint8
{
    ADD_SELF,
    ADD_RANDOM_PLAYER,
    ADD_NEAREST_CLUTCH
};

struct AddStep
{
    Milliseconds at;
    uint32 spell;
    AddTarget target;
    bool triggered;
    Milliseconds repeat;
};

std::vector<AddStep> AddStepsOf(uint32 entry)
{
    switch (entry)
    {
        case NPC_AXEGRINDER:
            return { { 0ms, SPELL_AXEGRINDER_SPAWN, ADD_SELF, true, 0ms }, { 2s, SPELL_AXEGRINDER_SPIN, ADD_SELF, true, 0ms } };
        case NPC_MANIFESTATION_OF_DREAD:
            return { { 0ms, SPELL_UNASSAILABLE, ADD_SELF, true, 0ms }, { 1900ms, SPELL_UNNERVING_FIXATION, ADD_RANDOM_PLAYER, true, 0ms } };
        case NPC_SPECTRAL_COIL:
            return { { 500ms, SPELL_SPECTRAL_COIL_CAST, ADD_SELF, false, 0ms } };
        case NPC_COALESCED_VENOM:
            return { { 2s, SPELL_COALESCED_VENOM_PULSE, ADD_SELF, true, 2s } };
        case NPC_DOOMSCALE_EGG:
            return { { 2100ms, SPELL_HATCHING_DOOM, ADD_SELF, true, 0ms } };
        case NPC_DOOMSCALE_WARDEN:
            return { { 10500ms, SPELL_SHADOW_MOLT, ADD_SELF, false, 0ms }, { 14s, SPELL_WRITHING_GESTATION_WARDEN, ADD_NEAREST_CLUTCH, false, 0ms },
                { 15500ms, SPELL_MALICE, ADD_RANDOM_PLAYER, false, 0ms }, { 24s, SPELL_GRASPING_FANGS, ADD_RANDOM_PLAYER, false, 0ms } };
        case NPC_BLIGHTSCALE_VIPER:
            return { { 3s, SPELL_ACIDIC_BURST, ADD_RANDOM_PLAYER, false, 8300ms } };
        case NPC_WEAKENED_DOOMSCALE:
            // Anguished Cry is a 2.5 s cast players interrupt; Desperate Thrash a 3 s frontal cone they step out of.
            return { { 500ms, SPELL_WEAKENED_DOOMSCALE_CAST, ADD_SELF, true, 0ms }, { 8s, SPELL_WEAKENED_DOOMSCALE_STRIKE, ADD_SELF, false, 0ms },
                { 14s, SPELL_WEAKENED_DOOMSCALE_COLLAPSE, ADD_SELF, false, 0ms } };
        default:
            return { };
    }
}
}

// 260474 - Axegrinder, 261218 - Manifestation of Dread, 267679 - Spectral Coil, 268164 - Doomscale Egg, 264045 - Doomscale
// Warden, 263535 - Blightscale Clutch, 261915 - Blightscale Viper, 269200 - Weakened Doomscale, 264005 - Coalesced Venom,
// 261763 - Soul Fragment (a fragment of Malacrass during Soulbinding).
struct npc_venomous_abyss_timed_add : public ScriptedAI
{
    npc_venomous_abyss_timed_add(Creature* creature) : ScriptedAI(creature) { }

    enum Events : uint32
    {
        EVENT_DESPAWN = 100,
        EVENT_CLUTCH_CHANNEL,
        EVENT_CLUTCH_HATCH,
        EVENT_FRAGMENT_CHECK
    };

    uint32 BossId() const { return GetBossIdOf(me->GetEntry()); }

    // The adds that stand still and never fight.
    bool Fights() const
    {
        switch (me->GetEntry())
        {
            case NPC_SPECTRAL_COIL:
            case NPC_DOOMSCALE_EGG:
            case NPC_BLIGHTSCALE_CLUTCH:
            case NPC_COALESCED_VENOM:
            case NPC_SOUL_FRAGMENT:
                return false;
            default:
                return true;
        }
    }

    // The adds players stand on or beside, or kite, but never attack: a Manifestation of Dread chases the player it
    // fixates and takes no damage; an Axegrinder spins its axes through the raid; a Doomscale Egg hatches its Warden.
    bool Untargetable() const
    {
        switch (me->GetEntry())
        {
            case NPC_AXEGRINDER:
            case NPC_DOOMSCALE_EGG:
            case NPC_SPECTRAL_COIL:
            case NPC_COALESCED_VENOM:
            case NPC_SOUL_FRAGMENT:
            case NPC_MANIFESTATION_OF_DREAD:
                return true;
            default:
                return false;
        }
    }

    Milliseconds Lifetime() const
    {
        switch (me->GetEntry())
        {
            case NPC_AXEGRINDER: return 60s;
            case NPC_MANIFESTATION_OF_DREAD: return 60s;
            case NPC_SPECTRAL_COIL: return 9s;
            case NPC_DOOMSCALE_EGG: return 4s;
            case NPC_DOOMSCALE_WARDEN: return 90s;
            case NPC_BLIGHTSCALE_VIPER: return 45s;
            case NPC_WEAKENED_DOOMSCALE: return 60s;
            default: return 0ms;
        }
    }

    // The boss that owns the encounter's summons: Ula'tek keeps the Wardens and Vipers its adds raise.
    Creature* SummonOwner()
    {
        Creature* ulatek = me->GetInstanceScript() ? me->GetInstanceScript()->GetCreature(DATA_CREATURE_ULATEK) : nullptr;
        return BossId() == DATA_ULATEK && ulatek ? ulatek : me;
    }

    void IsSummonedBy(WorldObject* summoner) override
    {
        if (Creature const* boss = summoner->ToCreature())
            me->SetFaction(boss->GetFaction());
        _steps = AddStepsOf(me->GetEntry());
        for (std::size_t i = 0; i < _steps.size(); ++i)
            _events.ScheduleEvent(uint32(i + 1), _steps[i].at);
        if (Milliseconds const life = Lifetime(); life > 0ms)
            _events.ScheduleEvent(EVENT_DESPAWN, life);
        if (me->GetEntry() != NPC_SOUL_FRAGMENT)
            LogEncounter(me, BossId(), Trinity::StringFormat("{} ({}) joins the fight", me->GetName(), me->GetEntry()));
        if (Fights())
            DoZoneInCombat();
        else
            me->SetReactState(REACT_PASSIVE);
        // Not attackable, yet not immune to players: an add immune to players cannot hit them with its own spells.
        if (Untargetable())
            me->SetUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
        // Raid Finder: a Weakened Doomscale rises with 40% of its health.
        if (me->GetEntry() == NPC_WEAKENED_DOOMSCALE && me->GetMap()->IsLFR())
            me->SetHealth(std::max<uint64>(me->CountPctFromMaxHealth(40), 1));
        if (me->GetEntry() == NPC_SOUL_FRAGMENT)
        {
            me->SetWalk(true);
            if (Creature* zuljan = me->GetInstanceScript() ? me->GetInstanceScript()->GetCreature(DATA_CREATURE_ZULJAN) : nullptr)
                me->GetMotionMaster()->MovePoint(0, zuljan->GetPosition());
            _events.ScheduleEvent(EVENT_FRAGMENT_CHECK, 250ms);
        }
    }

    // A fragment of Malacrass is erased by the first player that steps on it (raid damage from Malacrass), or heals
    // Zul'jan when it reaches him.
    bool UpdateFragment()
    {
        InstanceScript* instance = me->GetInstanceScript();
        Creature* zuljan = instance ? instance->GetCreature(DATA_CREATURE_ZULJAN) : nullptr;
        Creature* malacrass = instance ? instance->GetCreature(DATA_CREATURE_MALACRASS) : nullptr;
        for (Player* player : LivingPlayers(me))
        {
            if (me->GetExactDist2d(player) > FragmentStepRadius + player->GetCombatReach())
                continue;
            LogEncounter(me, BossId(), Trinity::StringFormat("Soul Fragment erased by {}", player->GetName()));
            (malacrass ? static_cast<Unit*>(malacrass) : me)->CastSpell(me->GetPosition(), SPELL_SPIRIT_ERASURE, Triggered());
            me->DespawnOrUnsummon();
            return true;
        }
        if (zuljan && me->GetExactDist2d(zuljan) <= zuljan->GetCombatReach() + 1.0f)
        {
            LogEncounter(me, BossId(), "Soul Fragment reaches Zul'jan: Reclaim Essence");
            zuljan->CastSpell(zuljan, SPELL_RECLAIM_ESSENCE, Triggered());
            // Soulbinding duplicates the healing Zul'jan receives to Malacrass.
            if (malacrass && malacrass->IsAlive())
                malacrass->CastSpell(malacrass, SPELL_RECLAIM_ESSENCE, Triggered());
            me->DespawnOrUnsummon();
            return true;
        }
        return false;
    }

    void OnSpellCast(SpellInfo const* spell) override
    {
        // The Spectral Coil crashes down when its cast completes.
        if (me->GetEntry() == NPC_SPECTRAL_COIL && spell->Id == SPELL_SPECTRAL_COIL_CAST)
        {
            uint32 soakers = 0;
            for (Player* player : LivingPlayers(me))
                if (me->GetExactDist2d(player) <= SpectralCoilSoakRadius)
                    ++soakers;
            LogEncounter(me, BossId(), Trinity::StringFormat("Spectral Coil crashes down, {} player(s) within {} yd", soakers, SpectralCoilSoakRadius));
            me->CastSpell(me->GetPosition(), SPELL_SPECTRAL_COIL_IMPACT, Triggered());
        }
    }

    void DoAction(int32 action) override
    {
        if (action == ACTION_RUPTURE && me->GetEntry() == NPC_COALESCED_VENOM && me->IsAlive())
        {
            me->CastSpell(me->GetPosition(), SPELL_VENOM_RUPTURE, Triggered());
            me->DespawnOrUnsummon();
            return;
        }
        // A Blightscale Clutch grows when a Doomscale Warden's Writhing Gestation reaches it, and hatches a Viper when the channel ends.
        if (action == ACTION_EMPOWER && me->GetEntry() == NPC_BLIGHTSCALE_CLUTCH && !_empowered)
        {
            _empowered = true;
            _events.ScheduleEvent(EVENT_CLUTCH_CHANNEL, 500ms);
            _events.ScheduleEvent(EVENT_CLUTCH_HATCH, 10s);
        }
    }

    void JustDied(Unit* /*killer*/) override
    {
        LogEncounter(me, BossId(), Trinity::StringFormat("{} ({}) dies", me->GetName(), me->GetEntry()));
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            if (eventId == EVENT_DESPAWN)
            {
                me->DespawnOrUnsummon();
                return;
            }
            if (eventId == EVENT_CLUTCH_CHANNEL)
            {
                LogAbility(me, BossId(), SPELL_WRITHING_GESTATION, me);
                me->CastSpell(me, SPELL_WRITHING_GESTATION, Triggered());
                continue;
            }
            if (eventId == EVENT_FRAGMENT_CHECK)
            {
                if (UpdateFragment())
                    return;
                _events.Repeat(250ms);
                continue;
            }
            if (eventId == EVENT_CLUTCH_HATCH)
            {
                LogEncounter(me, BossId(), Trinity::StringFormat("{} ({}) hatches a Blightscale Viper", me->GetName(), me->GetEntry()));
                SummonOwner()->SummonCreature(NPC_BLIGHTSCALE_VIPER, me->GetPosition(), TEMPSUMMON_CORPSE_TIMED_DESPAWN, 10s);
                me->DespawnOrUnsummon();
                return;
            }

            if (eventId > _steps.size())
                continue;
            AddStep const& step = _steps[eventId - 1];
            Unit* target = me;
            if (step.target == ADD_RANDOM_PLAYER)
            {
                std::vector<Player*> players = RandomPlayers(me, 1);
                target = players.empty() ? nullptr : players.front();
            }
            else if (step.target == ADD_NEAREST_CLUTCH)
            {
                std::list<Creature*> clutches;
                me->GetCreatureListWithEntryInGrid(clutches, NPC_BLIGHTSCALE_CLUTCH, 80.0f);
                clutches.sort([this](Creature const* a, Creature const* b) { return me->GetExactDist2d(a) < me->GetExactDist2d(b); });
                for (Creature* clutch : clutches)
                    if (clutch->IsAIEnabled())
                        clutch->AI()->DoAction(ACTION_EMPOWER);
                if (!clutches.empty())
                    target = clutches.front();
            }
            if (!target)
            {
                if (step.repeat > 0ms)
                    _events.Repeat(step.repeat);
                continue;
            }

            if (step.spell != SPELL_COALESCED_VENOM_PULSE)
                LogAbility(me, BossId(), step.spell, target);
            me->CastSpell(target, step.spell, step.triggered ? Triggered() : CastSpellExtraArgs());
            if (step.spell == SPELL_HATCHING_DOOM)
                SummonOwner()->SummonCreature(NPC_DOOMSCALE_WARDEN, me->GetPosition(), TEMPSUMMON_CORPSE_TIMED_DESPAWN, 10s);
            if (step.repeat > 0ms)
                _events.Repeat(step.repeat);
        }

        if (Fights() && UpdateVictim())
            DoMeleeAttackIfReady();
    }

private:
    static constexpr float FragmentStepRadius = 1.5f;
    static constexpr float SpectralCoilSoakRadius = 10.0f;

    EventMap _events;
    std::vector<AddStep> _steps;
    bool _empowered = false;
};

// Caustic Waves (Ula'tek and Gore Rattle): when the 6 s cast ends, venom waves roll out from the caster along straight
// lanes toward several players at CausticWaveSpeed. The lanes' first stretch is marked on the floor for the cast's last
// CausticWaveWarningMs, then a player sees the stretch of lane the wave reaches within the next second; every player
// the front passes while standing in the lane is hit once.
namespace
{
constexpr float CausticWaveLength = 60.0f;
constexpr float CausticWaveHalfWidth = 3.0f;
constexpr float CausticWaveSpeed = 12.0f;
constexpr uint32 CausticWaveStepMs = 250;
constexpr uint32 CausticWaveLanes = 4;
constexpr uint32 CausticWaveWarningMs = 2000;

struct CausticWaveRun
{
    float X = 0.0f;
    float Y = 0.0f;
    std::vector<float> Angles;
    std::vector<std::set<ObjectGuid>> Hit;
    float Front = 0.0f;
    uint32 Hits = 0;
};

void MarkWaveStretch(Unit* caster, CausticWaveRun const& run, float from, float to, uint32 leadMs = 0)
{
    for (float angle : run.Angles)
        for (float d = from; d < to; d += CausticWaveHalfWidth)
            BotHazard::NotePendingImpact(caster, run.X + d * std::cos(angle), run.Y + d * std::sin(angle), CausticWaveHalfWidth,
                SPELL_CAUSTIC_WAVES_DAMAGE, leadMs + uint32((d - run.Front) / CausticWaveSpeed * 1000.0f) + CausticWaveStepMs);
}

// The lanes, from the caster's body (its bounding radius: its melee reaches far past it) toward players other than its
// tank, chosen CausticWaveWarningMs before the cast ends; the first second of each is marked at once.
CausticWaveRun StartCausticWaves(Unit* caster)
{
    CausticWaveRun run;
    run.X = caster->GetPositionX();
    run.Y = caster->GetPositionY();
    run.Front = caster->GetBoundingRadius();
    for (Player* player : RandomPlayers(caster, CausticWaveLanes, caster->GetVictim()))
        run.Angles.push_back(caster->GetAbsoluteAngle(player));
    run.Hit.resize(run.Angles.size());
    MarkWaveStretch(caster, run, run.Front, run.Front + CausticWaveSpeed, CausticWaveWarningMs);
    return run;
}

// One step of the fronts; false once they have run the lanes' length.
bool AdvanceCausticWaves(Unit* caster, uint32 bossId, CausticWaveRun& run)
{
    float const next = run.Front + CausticWaveSpeed * CausticWaveStepMs / 1000.0f;
    for (std::size_t i = 0; i < run.Angles.size(); ++i)
    {
        float const c = std::cos(run.Angles[i]), s = std::sin(run.Angles[i]);
        for (Player* player : LivingPlayers(caster))
        {
            float const dx = player->GetPositionX() - run.X, dy = player->GetPositionY() - run.Y;
            float const along = dx * c + dy * s;
            float const across = std::fabs(-dx * s + dy * c);
            if (along < run.Front - player->GetCombatReach() || along > next + player->GetCombatReach()
                || across > CausticWaveHalfWidth + player->GetCombatReach() || run.Hit[i].contains(player->GetGUID()))
                continue;
            run.Hit[i].insert(player->GetGUID());
            caster->CastSpell(player, SPELL_CAUSTIC_WAVES_DAMAGE, Triggered());
            ++run.Hits;
        }
    }
    MarkWaveStretch(caster, run, run.Front + CausticWaveSpeed, next + CausticWaveSpeed);
    run.Front = next;
    if (run.Front < CausticWaveLength)
        return true;
    LogEncounter(caster, bossId, Trinity::StringFormat("{} Caustic Waves: {} lane(s), {} player(s) hit", caster->GetName(), run.Angles.size(), run.Hits));
    return false;
}
}

// 268956 - Ula'tek (DungeonEncounter 3492), Normal abilities, on the timeline of the Warcraft Logs kills. Stage One to 130 s;
// Rage of the Shackled ends it and Ula'tek dives (Stage Two: untargetable, a Doomscale Egg hatches two Doomscale Wardens);
// Ula'tek rises at 170 s for Stage Three. Ula'tek fights from where she lies, rooted like her tail Gore Rattle: a chase takes
// her onto the raised slab south of her spawn, above a tank she then cannot reach, and a raid creature that cannot reach
// its victim evades every attack without ever resetting.
// Raid Finder runs the stages of the Warcraft Logs raid finder kills instead: Stage One to 157 s (the first Rage of the
// Shackled at 130 s exposes the Venomous Heart, which this script does not raise: the shared pool takes the raid's damage
// through Ula'tek until Stage Two); Stage Two dives Ula'tek and Gore Rattle for 75 s while the Doomscale Wardens and the
// Weakened Doomscales fight, then Ula'tek surfaces alone and casts the second Rage of the Shackled 113.9 s into the
// stage; at 20% health the Intermission dives her for 54.4 s (Call of the Serpent, three Spectral Coils), and Stage
// Three runs to the kill: Serpent's Bite 24.7 s into it, Caustic Waves 39.7 s, Circling Prey 49.7 s (she lands across the
// platform), then Submerge 57.8 s carries her there for 2.2 s.
struct boss_ulatek : public VenomousAbyssBossAI
{
    boss_ulatek(Creature* creature) : VenomousAbyssBossAI(creature) { }

    enum Stage : uint8
    {
        STAGE_ONE = 1,
        STAGE_TWO,
        STAGE_THREE,
        STAGE_INTERMISSION
    };

    enum Events : uint32
    {
        EVENT_MOTHERS_WRATH = 1,
        EVENT_CAUSTIC_WAVES,
        EVENT_CALL_OF_THE_SERPENT,
        EVENT_CALL_SUMMON,
        EVENT_RAGE_OF_THE_SHACKLED,
        EVENT_STAGE_TWO,
        EVENT_STAGE_THREE,
        EVENT_CALL_FINAL,
        EVENT_WEAKENED_DOOMSCALE,
        EVENT_WIPE_CHECK,
        EVENT_CAUSTIC_WAVES_HIT,
        EVENT_NECROTIC_VAPORS_STACK,
        EVENT_CAUSTIC_WAVES_START,
        EVENT_SYNC_HEALTH,
        EVENT_SURFACE,
        EVENT_INTERMISSION_CHECK,
        EVENT_INTERMISSION,
        EVENT_MOTHERS_WRATH_TANK,
        EVENT_MOTHERS_WRATH_RAID,
        EVENT_SERPENTS_BITE,
        EVENT_SERPENTS_BITE_STRIKE,
        EVENT_SERPENTS_BITE_VENOM,
        EVENT_CAUSTIC_WAVES_ASCENSION,
        EVENT_CIRCLING_PREY,
        EVENT_CIRCLING_PREY_IMPACT,
        EVENT_SUBMERGE,
        EVENT_SUBMERGE_DIVE,
        EVENT_RESURFACE
    };

    static char const* StageName(uint8 stage)
    {
        switch (stage)
        {
            case STAGE_ONE: return "Stage One";
            case STAGE_TWO: return "Stage Two";
            case STAGE_THREE: return "Stage Three";
            case STAGE_INTERMISSION: return "Intermission";
            default: return "?";
        }
    }

    void Reset() override
    {
        _Reset();
        KeepPoolFromRegenerating();
        _stage = STAGE_ONE;
        _callCount = 0;
        _rages = 0;
        _goreRetired = false;
        SetDormant(false);
        me->SetControlled(true, UNIT_STATE_ROOT);
    }

    // Health that reaches one creature of the pool outside DamageTaken (a heal) leaves the pair apart: the higher creature
    // is brought down to the lower one's percentage, and the gap is logged.
    void SyncSharedHealth()
    {
        Creature* gore = instance->GetCreature(DATA_CREATURE_GORE_RATTLE);
        if (!gore || !gore->IsAlive() || !me->IsAlive())
            return;
        float const mine = me->GetHealthPct();
        float const theirs = gore->GetHealthPct();
        if (std::fabs(mine - theirs) < 1.0f)
            return;
        Creature* const higher = mine > theirs ? me : gore;
        float const lower = std::min(mine, theirs);
        TC_LOG_INFO("scripts.venomous_abyss", "The Venomous Abyss: [3492 t={:.1f}s] shared health out of sync: Ula'tek {:.1f}% health, Gore Rattle {:.1f}% health; {} set to {:.1f}%",
            instance->GetData(DATA_ENCOUNTER_ELAPSED + DATA_ULATEK) / 1000.0f, mine, theirs, higher->GetName(), lower);
        higher->SetHealth(std::max<uint64>(higher->CountPctFromMaxHealth(lower), 1));
    }

    // Diving in Stage Two: passive, and neither Ula'tek nor Gore Rattle can be targeted or takes damage.
    void SetDormant(bool dormant)
    {
        for (Creature* creature : { me, instance->GetCreature(DATA_CREATURE_GORE_RATTLE) })
        {
            if (!creature)
                continue;
            if (dormant || (creature != me && _goreRetired))
                creature->SetUnitFlag(UNIT_FLAG_NON_ATTACKABLE_2);
            else
                creature->RemoveUnitFlag(UNIT_FLAG_NON_ATTACKABLE_2);
        }
        if (_dormant != dormant)
        {
            Creature const* gore = instance->GetCreature(DATA_CREATURE_GORE_RATTLE);
            TC_LOG_INFO("scripts.venomous_abyss", "The Venomous Abyss: [3492 t={:.1f}s] Ula'tek {}: Ula'tek {:.1f}% health, Gore Rattle {:.1f}% health",
                instance->GetData(DATA_ENCOUNTER_ELAPSED + DATA_ULATEK) / 1000.0f, dormant ? "dives, dormant" : "surfaces, no longer dormant",
                me->GetHealthPct(), gore ? gore->GetHealthPct() : 0.0f);
        }
        _dormant = dormant;
        me->SetReactState(dormant ? REACT_PASSIVE : REACT_AGGRESSIVE);
        if (dormant)
            me->AttackStop();
    }

    void LogStageChange(uint8 stage)
    {
        LogStage(me, DATA_ULATEK, _stage == stage ? "pull" : StageName(_stage), StageName(stage));
        _stage = stage;
    }

    void JustEngagedWith(Unit* who) override
    {
        VenomousAbyssBossAI::JustEngagedWith(who);
        LogStageChange(STAGE_ONE);
        // Necrotic Vapors fill the room from the pull; the first Rage of the Shackled stirs the pool for a second stack.
        Cast(SPELL_NECROTIC_VAPORS, me, true);
        events.ScheduleEvent(EVENT_SYNC_HEALTH, 1s);
        if (RaidFinder())
        {
            // The raid finder kills' completion times less each cast time.
            events.ScheduleEvent(EVENT_MOTHERS_WRATH, 10s);
            events.ScheduleEvent(EVENT_MOTHERS_WRATH, 70s);
            events.ScheduleEvent(EVENT_CAUSTIC_WAVES, 40s);
            events.ScheduleEvent(EVENT_CAUSTIC_WAVES, 85s);
            events.ScheduleEvent(EVENT_CALL_OF_THE_SERPENT, 60s);
            events.ScheduleEvent(EVENT_RAGE_OF_THE_SHACKLED, 130s);
            events.ScheduleEvent(EVENT_STAGE_TWO, 157s);
            return;
        }
        events.ScheduleEvent(EVENT_MOTHERS_WRATH, 10s);
        events.ScheduleEvent(EVENT_MOTHERS_WRATH, 72s);
        events.ScheduleEvent(EVENT_CAUSTIC_WAVES, 42s);
        events.ScheduleEvent(EVENT_CAUSTIC_WAVES, 84s);
        events.ScheduleEvent(EVENT_CALL_OF_THE_SERPENT, 62s);
        events.ScheduleEvent(EVENT_RAGE_OF_THE_SHACKLED, 130s);
        events.ScheduleEvent(EVENT_STAGE_THREE, 170s);
        events.ScheduleEvent(EVENT_CALL_OF_THE_SERPENT, 171400ms);
        events.ScheduleEvent(EVENT_WEAKENED_DOOMSCALE, 200s);
        events.ScheduleEvent(EVENT_MOTHERS_WRATH, 239s);
        events.ScheduleEvent(EVENT_CALL_FINAL, 291500ms);
    }

    bool RaidFinder() const { return me->GetMap()->IsLFR(); }

    Creature* GoreRattle() const { return instance->GetCreature(DATA_CREATURE_GORE_RATTLE); }

    void EnterEvadeMode(EvadeReason why) override
    {
        VenomousAbyssBossAI::EnterEvadeMode(why);
        SetDormant(false);
    }

    void DamageTaken(Unit* attacker, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        ShareHealthWithPartner(attacker, damage);
    }

    bool IsDormant() const override { return _dormant; }

    Unit* TankTarget()
    {
        return me->GetVictim() ? me->GetVictim() : SelectTarget(SelectTargetMethod::MaxThreat, 0);
    }

    void SummonRing(uint32 entry, uint32 count, float minRadius, float radius)
    {
        for (uint32 i = 0; i < count; ++i)
        {
            Position const pos = RandomFloorPoint(me, me->GetPosition(), minRadius, radius);
            if (TempSummon* add = me->SummonCreature(entry, pos, TEMPSUMMON_CORPSE_TIMED_DESPAWN, 10s))
                if (entry == NPC_BLIGHTSCALE_CLUTCH && _stage == STAGE_THREE && add->IsAIEnabled())
                    add->AI()->DoAction(ACTION_EMPOWER);
        }
    }

    void UpdateAI(uint32 diff) override
    {
        if (!me->IsEngaged())
            return;
        if (!_dormant && !UpdateVictim() && !me->IsEngaged())
            return;

        events.Update(diff);

        while (uint32 eventId = events.ExecuteEvent())
        {
            if ((eventId == EVENT_MOTHERS_WRATH || eventId == EVENT_CAUSTIC_WAVES || eventId == EVENT_CALL_OF_THE_SERPENT
                    || eventId == EVENT_RAGE_OF_THE_SHACKLED || eventId == EVENT_SERPENTS_BITE || eventId == EVENT_CAUSTIC_WAVES_ASCENSION
                    || eventId == EVENT_CIRCLING_PREY || eventId == EVENT_SUBMERGE) && DelayWhileCasting(eventId))
                continue;

            switch (eventId)
            {
                case EVENT_MOTHERS_WRATH:
                    Cast(SPELL_MOTHERS_WRATH, TankTarget(), false);
                    events.ScheduleEvent(EVENT_MOTHERS_WRATH_TANK, 5s);
                    events.ScheduleEvent(EVENT_MOTHERS_WRATH_RAID, 8s);
                    break;
                case EVENT_MOTHERS_WRATH_TANK:
                    // The cast's own effect is a dummy aura: the wrath on the tank and then on the raid are their own spells.
                    if (Unit* tank = TankTarget())
                        Cast(SPELL_MOTHERS_WRATH_TANK, tank, true);
                    break;
                case EVENT_MOTHERS_WRATH_RAID:
                    Cast(SPELL_MOTHERS_WRATH_RAID, me, true);
                    break;
                case EVENT_CAUSTIC_WAVES:
                    Cast(SPELL_CAUSTIC_WAVES, me, false);
                    events.ScheduleEvent(EVENT_CAUSTIC_WAVES_START, 6s - Milliseconds(CausticWaveWarningMs));
                    break;
                case EVENT_CAUSTIC_WAVES_START:
                    _waves = StartCausticWaves(me);
                    events.ScheduleEvent(EVENT_CAUSTIC_WAVES_HIT, Milliseconds(CausticWaveWarningMs + CausticWaveStepMs));
                    break;
                case EVENT_CAUSTIC_WAVES_HIT:
                    if (AdvanceCausticWaves(me, DATA_ULATEK, _waves))
                        events.Repeat(Milliseconds(CausticWaveStepMs));
                    break;
                case EVENT_NECROTIC_VAPORS_STACK:
                    Cast(SPELL_NECROTIC_VAPORS, me, true, "the pool is stirred");
                    break;
                case EVENT_CALL_OF_THE_SERPENT:
                    Cast(SPELL_CALL_OF_THE_SERPENT_CAST, me, false);
                    events.ScheduleEvent(EVENT_CALL_SUMMON, 4s);
                    break;
                case EVENT_CALL_SUMMON:
                    SummonRing(NPC_BLIGHTSCALE_CLUTCH, 3, 10.0f, 18.0f);
                    break;
                case EVENT_CALL_FINAL:
                    Cast(SPELL_CALL_OF_THE_SERPENT_FINAL, me, true);
                    if (RaidFinder())
                    {
                        // The Blightscale Clutches the Intermission raised begin their Writhing Gestation.
                        std::list<Creature*> clutches;
                        me->GetCreatureListWithEntryInGrid(clutches, NPC_BLIGHTSCALE_CLUTCH, 100.0f);
                        for (Creature* clutch : clutches)
                            if (clutch->IsAlive() && clutch->IsAIEnabled())
                                clutch->AI()->DoAction(ACTION_EMPOWER);
                    }
                    break;
                case EVENT_RAGE_OF_THE_SHACKLED:
                    Cast(SPELL_RAGE_OF_THE_SHACKLED, me, false);
                    if (!RaidFinder())
                        events.ScheduleEvent(EVENT_STAGE_TWO, 6500ms);
                    if (++_rages == 1)
                        events.ScheduleEvent(EVENT_NECROTIC_VAPORS_STACK, 9s);
                    break;
                case EVENT_STAGE_TWO:
                    LogStageChange(STAGE_TWO);
                    if (RaidFinder())
                    {
                        // Gore Rattle sinks for good: Ula'tek surfaces alone.
                        _goreRetired = true;
                        if (Creature* gore = GoreRattle(); gore && gore->IsAIEnabled())
                            gore->AI()->DoAction(ACTION_STAGE_TWO);
                        events.ScheduleEvent(EVENT_WEAKENED_DOOMSCALE, 46s);
                        events.ScheduleEvent(EVENT_SURFACE, 75s);
                        events.ScheduleEvent(EVENT_RAGE_OF_THE_SHACKLED, 113900ms);
                    }
                    SetDormant(true);
                    SummonRing(NPC_DOOMSCALE_EGG, 2, 8.0f, 16.0f);
                    events.ScheduleEvent(EVENT_WIPE_CHECK, 1s);
                    break;
                case EVENT_SURFACE:
                    SetDormant(false);
                    events.CancelEvent(EVENT_WIPE_CHECK);
                    if (Unit* victim = SelectTarget(SelectTargetMethod::MaxThreat, 0))
                        AttackStart(victim);
                    events.ScheduleEvent(EVENT_INTERMISSION_CHECK, 250ms);
                    break;
                case EVENT_INTERMISSION_CHECK:
                    if (me->GetHealthPct() > 20.0f)
                    {
                        events.Repeat(250ms);
                        break;
                    }
                    LogStageChange(STAGE_INTERMISSION);
                    SetDormant(true);
                    events.CancelEvent(EVENT_RAGE_OF_THE_SHACKLED);
                    events.ScheduleEvent(EVENT_WIPE_CHECK, 1s);
                    events.ScheduleEvent(EVENT_INTERMISSION, 0ms);
                    events.ScheduleEvent(EVENT_STAGE_THREE, 54400ms);
                    if (Creature* gore = GoreRattle(); gore && gore->IsAIEnabled())
                        gore->AI()->DoAction(ACTION_INTERMISSION);
                    break;
                case EVENT_INTERMISSION:
                    // Call of the Serpent raises the Blightscale Clutches that Stage Three wakes.
                    if (DelayWhileCasting(eventId))
                        break;
                    Cast(SPELL_CALL_OF_THE_SERPENT_CAST, me, false);
                    events.ScheduleEvent(EVENT_CALL_SUMMON, 4s);
                    break;
                case EVENT_STAGE_THREE:
                    LogStageChange(STAGE_THREE);
                    SetDormant(false);
                    events.CancelEvent(EVENT_WIPE_CHECK);
                    if (Unit* victim = SelectTarget(SelectTargetMethod::MaxThreat, 0))
                        AttackStart(victim);
                    if (RaidFinder())
                    {
                        events.ScheduleEvent(EVENT_CALL_FINAL, 7400ms);
                        events.ScheduleEvent(EVENT_MOTHERS_WRATH, 8400ms);
                        events.ScheduleEvent(EVENT_SERPENTS_BITE, 24700ms);
                        events.ScheduleEvent(EVENT_CAUSTIC_WAVES_ASCENSION, 39700ms);
                        events.ScheduleEvent(EVENT_CIRCLING_PREY, 49700ms);
                        events.ScheduleEvent(EVENT_SUBMERGE, 57800ms);
                    }
                    break;
                case EVENT_SERPENTS_BITE:
                    Cast(SPELL_SERPENTS_BITE, me, false);
                    events.ScheduleEvent(EVENT_SERPENTS_BITE_STRIKE, 5s);
                    break;
                case EVENT_SERPENTS_BITE_STRIKE:
                    for (Player* player : RandomPlayers(me, SerpentsBiteTargets))
                        Cast(SPELL_SERPENTS_BITE_STRIKE, player, true);
                    _venomSprays = SerpentsBiteSprays;
                    events.ScheduleEvent(EVENT_SERPENTS_BITE_VENOM, 1s);
                    break;
                case EVENT_SERPENTS_BITE_VENOM:
                {
                    std::vector<Player*> const sprayed = RandomPlayers(me, SerpentsBiteSprayTargets);
                    if (!sprayed.empty())
                        LogAbility(me, DATA_ULATEK, SPELL_SERPENTS_BITE_VENOM, nullptr,
                            Trinity::StringFormat("{} player(s)", sprayed.size()));
                    for (Player* player : sprayed)
                        me->CastSpell(player, SPELL_SERPENTS_BITE_VENOM, Triggered());
                    if (--_venomSprays > 0)
                        events.Repeat(1s);
                    break;
                }
                case EVENT_CAUSTIC_WAVES_ASCENSION:
                    Cast(SPELL_CAUSTIC_WAVES_ASCENSION, me, false);
                    events.ScheduleEvent(EVENT_CAUSTIC_WAVES_START, 4500ms - Milliseconds(CausticWaveWarningMs));
                    break;
                case EVENT_CIRCLING_PREY:
                {
                    Cast(SPELL_CIRCLING_PREY, me, false);
                    _preyLanding = ResurfacePoint();
                    BotHazard::NotePendingImpact(me, _preyLanding.GetPositionX(), _preyLanding.GetPositionY(), CirclingPreyRadius,
                        SPELL_CIRCLING_PREY_IMPACT, 8000);
                    events.ScheduleEvent(EVENT_CIRCLING_PREY_IMPACT, 8s);
                    break;
                }
                case EVENT_CIRCLING_PREY_IMPACT:
                    CastAt(SPELL_CIRCLING_PREY_IMPACT, _preyLanding);
                    break;
                case EVENT_SUBMERGE:
                    Cast(SPELL_ULATEK_SUBMERGE, me, false);
                    events.ScheduleEvent(EVENT_SUBMERGE_DIVE, 2400ms);
                    break;
                case EVENT_SUBMERGE_DIVE:
                    SetDormant(true);
                    me->NearTeleportTo(_preyLanding);
                    events.ScheduleEvent(EVENT_WIPE_CHECK, 1s);
                    events.ScheduleEvent(EVENT_RESURFACE, 2200ms);
                    break;
                case EVENT_RESURFACE:
                    SetDormant(false);
                    events.CancelEvent(EVENT_WIPE_CHECK);
                    if (Unit* victim = SelectTarget(SelectTargetMethod::MaxThreat, 0))
                        AttackStart(victim);
                    break;
                case EVENT_WEAKENED_DOOMSCALE:
                    SummonRing(NPC_WEAKENED_DOOMSCALE, 2, 6.0f, 12.0f);
                    break;
                case EVENT_SYNC_HEALTH:
                    SyncSharedHealth();
                    events.Repeat(1s);
                    break;
                case EVENT_WIPE_CHECK:
                    // Diving, Ula'tek has no victim to lose: a raid that is gone ends the encounter.
                    if (LivingPlayers(me).empty())
                    {
                        EnterEvadeMode(EvadeReason::NoHostiles);
                        return;
                    }
                    events.Repeat(1s);
                    break;
                default:
                    break;
            }
        }

        if (!_dormant)
            DoMeleeAttackIfReady();
    }

    // Where Ula'tek lands from Circling Prey and surfaces after Submerge: across the platform, where her tail Gore Rattle
    // lay before it sank (retail raid finder kills: 66 yd from her Stage Three spot).
    Position ResurfacePoint() const
    {
        if (Creature const* gore = GoreRattle())
            return gore->GetHomePosition();
        return me->GetPosition();
    }

private:
    static constexpr std::size_t SerpentsBiteTargets = 3;
    static constexpr std::size_t SerpentsBiteSprayTargets = 9;
    static constexpr uint32 SerpentsBiteSprays = 5;
    static constexpr float CirclingPreyRadius = 13.0f;

    uint8 _stage = STAGE_ONE;
    bool _dormant = false;
    bool _goreRetired = false;
    uint32 _venomSprays = 0;
    Position _preyLanding;
    uint32 _callCount = 0;
    uint32 _rages = 0;
    CausticWaveRun _waves;
};

// 259555 - Gore Rattle (DungeonEncounter 3492): Ula'tek's tail, rooted where it lies. Spectral Coils 20 s, 104 s and 274 s
// (two Spectral Coils, three the third time), Mephitic Thrash 35 s and 76 s above Raid Finder, Caustic Waves 42 s and 84 s;
// Rattler Slam when no player is within melee range. Raid Finder: Caustic Waves 40 s and 85 s; Gore Rattle sinks for good
// at Stage Two, and the Intermission raises three Spectral Coils 13.8, 23.5 and 32 s into it.
struct boss_gore_rattle : public VenomousAbyssBossAI
{
    boss_gore_rattle(Creature* creature) : VenomousAbyssBossAI(creature) { }

    enum Events : uint32
    {
        EVENT_SPECTRAL_COILS = 1,
        EVENT_SPECTRAL_COILS_SUMMON,
        EVENT_MEPHITIC_THRASH,
        EVENT_CAUSTIC_WAVES,
        EVENT_MELEE_CHECK,
        EVENT_CAUSTIC_WAVES_HIT,
        EVENT_CAUSTIC_WAVES_START
    };

    void Reset() override
    {
        _Reset();
        _idleSeconds = 0;
        _slamCooldown = 0;
        _coilCasts = 0;
        _retired = false;
        me->SetReactState(REACT_AGGRESSIVE);
        KeepPoolFromRegenerating();
        me->SetControlled(true, UNIT_STATE_ROOT);
    }

    void DamageTaken(Unit* attacker, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        ShareHealthWithPartner(attacker, damage);
    }

    void JustEngagedWith(Unit* who) override
    {
        VenomousAbyssBossAI::JustEngagedWith(who);
        LogStage(me, DATA_ULATEK, "pull", "Stage One");
        events.ScheduleEvent(EVENT_MELEE_CHECK, 1s);
        if (me->GetMap()->IsLFR())
        {
            events.ScheduleEvent(EVENT_SPECTRAL_COILS, 20s);
            events.ScheduleEvent(EVENT_SPECTRAL_COILS, 104s);
            events.ScheduleEvent(EVENT_CAUSTIC_WAVES, 40s);
            events.ScheduleEvent(EVENT_CAUSTIC_WAVES, 85s);
            return;
        }
        events.ScheduleEvent(EVENT_SPECTRAL_COILS, 20s);
        events.ScheduleEvent(EVENT_SPECTRAL_COILS, 104s);
        events.ScheduleEvent(EVENT_SPECTRAL_COILS, 274s);
        // Raid Finder has no Mephitic Thrash.
        if (me->GetMap()->GetDifficultyID() != DIFFICULTY_LFR_NEW)
        {
            events.ScheduleEvent(EVENT_MEPHITIC_THRASH, 35s);
            events.ScheduleEvent(EVENT_MEPHITIC_THRASH, 76s);
        }
        events.ScheduleEvent(EVENT_CAUSTIC_WAVES, 42s);
        events.ScheduleEvent(EVENT_CAUSTIC_WAVES, 84s);
    }

    void DoAction(int32 action) override
    {
        if (action == ACTION_STAGE_TWO)
        {
            // Sunk for the rest of the fight: no melee, no Rattler Slam.
            _retired = true;
            events.CancelEvent(EVENT_MELEE_CHECK);
            me->AttackStop();
            me->SetReactState(REACT_PASSIVE);
        }
        else if (action == ACTION_INTERMISSION)
        {
            _coilsLeft = 0;
            events.ScheduleEvent(EVENT_SPECTRAL_COILS_SUMMON, 13800ms);
            events.ScheduleEvent(EVENT_SPECTRAL_COILS_SUMMON, 23500ms);
            events.ScheduleEvent(EVENT_SPECTRAL_COILS_SUMMON, 32s);
        }
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim() && !me->IsEngaged())
            return;

        events.Update(diff);

        while (uint32 eventId = events.ExecuteEvent())
        {
            if ((eventId == EVENT_MEPHITIC_THRASH || eventId == EVENT_CAUSTIC_WAVES) && DelayWhileCasting(eventId))
                continue;

            switch (eventId)
            {
                case EVENT_SPECTRAL_COILS:
                    // Two Spectral Coils rise one after the other (three in Stage Three), each beneath a player away from
                    // the bosses' tanks; each crashes down 6 s later on whoever soaks it.
                    Cast(SPELL_SPECTRAL_COILS, me, true);
                    _coilsLeft = ++_coilCasts >= 3 ? 3 : 2;
                    events.ScheduleEvent(EVENT_SPECTRAL_COILS_SUMMON, 3500ms);
                    break;
                case EVENT_SPECTRAL_COILS_SUMMON:
                {
                    Creature const* ulatek = instance->GetCreature(DATA_CREATURE_ULATEK);
                    std::vector<Player*> players = RandomPlayers(me, 1, ulatek ? ulatek->GetVictim() : me->GetVictim());
                    if (!players.empty() && players.front() == me->GetVictim())
                        players = RandomPlayers(me, 1, me->GetVictim());
                    if (!players.empty())
                    {
                        LogAbility(me, DATA_ULATEK, SPELL_SPECTRAL_COIL_CAST, players.front(), "a Spectral Coil rises");
                        me->SummonCreature(NPC_SPECTRAL_COIL, players.front()->GetPosition(), TEMPSUMMON_TIMED_DESPAWN, 12s);
                    }
                    if (_coilsLeft > 0 && --_coilsLeft > 0)
                        events.ScheduleEvent(EVENT_SPECTRAL_COILS_SUMMON, 4200ms);
                    break;
                }
                case EVENT_MEPHITIC_THRASH:
                {
                    Cast(SPELL_MEPHITIC_THRASH, me, false);
                    // The sweep knocks back the players within its first effect's radius when the 4 s cast ends: the
                    // circle is marked for the cast, so the bots step out of it instead of being thrown.
                    SpellInfo const* info = sSpellMgr->GetSpellInfo(SPELL_MEPHITIC_THRASH, me->GetMap()->GetDifficultyID());
                    float const radius = info ? info->GetEffect(EFFECT_0).CalcRadius(me, SpellTargetIndex::TargetB).Max : 0.0f;
                    if (radius > 0.0f)
                        BotHazard::NotePendingImpact(me, me->GetPositionX(), me->GetPositionY(), radius, SPELL_MEPHITIC_THRASH, 4000);
                    break;
                }
                case EVENT_CAUSTIC_WAVES:
                    Cast(SPELL_CAUSTIC_WAVES_TAIL, me, false);
                    events.ScheduleEvent(EVENT_CAUSTIC_WAVES_START, 6s - Milliseconds(CausticWaveWarningMs));
                    break;
                case EVENT_CAUSTIC_WAVES_START:
                    _waves = StartCausticWaves(me);
                    events.ScheduleEvent(EVENT_CAUSTIC_WAVES_HIT, Milliseconds(CausticWaveWarningMs + CausticWaveStepMs));
                    break;
                case EVENT_CAUSTIC_WAVES_HIT:
                    if (AdvanceCausticWaves(me, DATA_ULATEK, _waves))
                        events.Repeat(Milliseconds(CausticWaveStepMs));
                    break;
                case EVENT_MELEE_CHECK:
                {
                    bool anyoneNear = false;
                    for (Player* player : LivingPlayers(me))
                        if (me->IsWithinMeleeRange(player))
                        {
                            anyoneNear = true;
                            break;
                        }
                    _idleSeconds = anyoneNear ? 0 : _idleSeconds + 1;
                    if (_slamCooldown > 0)
                        --_slamCooldown;
                    if (_idleSeconds >= 5 && _slamCooldown == 0)
                    {
                        _slamCooldown = 20;
                        if (std::vector<Player*> players = RandomPlayers(me, 1); !players.empty())
                            Cast(SPELL_RATTLER_SLAM, players.front(), true, "no player in melee range");
                    }
                    events.Repeat(1s);
                    break;
                }
                default:
                    break;
            }
        }

        if (!_retired)
            DoMeleeAttackIfReady();
    }

private:
    bool _retired = false;
    uint32 _idleSeconds = 0;
    uint32 _slamCooldown = 0;
    uint32 _coilCasts = 0;
    uint32 _coilsLeft = 0;
    CausticWaveRun _waves;
};

// 1288624 - Dreadful Presence: the periodic trigger names no spell; each tick is Malacrass's raid damage 1288635.
class spell_malacrass_dreadful_presence : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DREADFUL_PRESENCE_DAMAGE });
    }

    void HandlePeriodic(AuraEffect const* /*aurEff*/)
    {
        PreventDefaultAction();
        if (Unit* caster = GetCaster())
            caster->CastSpell(caster, SPELL_DREADFUL_PRESENCE_DAMAGE, Triggered());
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_malacrass_dreadful_presence::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL);
    }
};

// 1286835 - Necrotic Vapors: each tick deals its damage once per stack of Ula'tek's Necrotic Vapors (1286834).
class spell_ulatek_necrotic_vapors : public SpellScript
{
    void HandleDamage(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        Aura const* vapors = caster ? caster->GetAura(SPELL_NECROTIC_VAPORS) : nullptr;
        if (vapors && vapors->GetStackAmount() > 1)
            SetHitDamage(GetHitDamage() * vapors->GetStackAmount());
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_ulatek_necrotic_vapors::HandleDamage, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 1287265 - Spectral Coils: the crash's damage to every player is 4% lower for each player within 10 yd of the Spectral Coil,
// down to 40% of it.
class spell_gore_rattle_spectral_coil_impact : public SpellScript
{
    void CountSoakers()
    {
        _soakers = 0;
        if (Unit* caster = GetCaster())
            for (Player* player : LivingPlayers(caster))
                if (caster->GetExactDist2d(player) <= 10.0f)
                    ++_soakers;
    }

    void HandleDamage(SpellEffIndex /*effIndex*/)
    {
        float const factor = std::max(0.4f, 1.0f - 0.04f * float(_soakers));
        SetHitDamage(int32(GetHitDamage() * factor));
    }

    void Register() override
    {
        BeforeCast += SpellCastFn(spell_gore_rattle_spectral_coil_impact::CountSoakers);
        OnEffectHitTarget += SpellEffectFn(spell_gore_rattle_spectral_coil_impact::HandleDamage, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }

    uint32 _soakers = 0;
};

// 1285681 - Soulcoil Ignition: each tick of the periodic dummy is a Soulcoil Rite.
class spell_nekzali_soulcoil_ignition : public AuraScript
{
    void HandlePeriodic(AuraEffect const* /*aurEff*/)
    {
        if (Creature* caster = Object::ToCreature(GetCaster()); caster && caster->IsAIEnabled())
            caster->AI()->DoAction(ACTION_NEKZALI_RITE_IGNITION);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_nekzali_soulcoil_ignition::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 1287533 - Gravebound Advance: the Restless Amani's magic absorb is 25% of its maximum health.
class spell_nekzali_gravebound_advance : public AuraScript
{
    void CalculateAmount(AuraEffect const* /*aurEff*/, SpellEffectValue& amount, bool& /*canBeRecalculated*/)
    {
        amount = SpellEffectValue(GetUnitOwner()->CountPctFromMaxHealth(25));
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_nekzali_gravebound_advance::CalculateAmount, EFFECT_0, SPELL_AURA_SCHOOL_ABSORB);
    }
};

// 1287427 - Essence Rend: the link from Nek'zali to one target; its hit outcome and the link's end are logged.
class spell_nekzali_essence_rend_link : public SpellScript
{
    void HandleBeforeHit(SpellMissInfo missInfo)
    {
        Unit* target = GetHitUnit();
        LogEncounter(GetCaster(), DATA_NEKZALI, Trinity::StringFormat("Essence Rend link hit on {}: miss {}",
            target ? target->GetName() : "none", uint32(missInfo)));
    }

    void Register() override
    {
        BeforeHit += BeforeSpellHitFn(spell_nekzali_essence_rend_link::HandleBeforeHit);
    }
};

class spell_nekzali_essence_rend_link_aura : public AuraScript
{
    void AfterRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        LogEncounter(GetTarget(), DATA_NEKZALI, Trinity::StringFormat("Essence Rend link on {} ends (mode {}) after {} ms",
            GetTarget()->GetName(), uint32(GetTargetApplication()->GetRemoveMode()), GetMaxDuration() - GetDuration()));
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_nekzali_essence_rend_link_aura::AfterRemove, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 1287434 - Essence Rend: on any removal but death a Latent Cultist rises where the player stood: 5.1 s later
// a 6 yd burst (1292899) strikes whoever stands there then, and the Latent Cultist's spirit (261908) rises there, carrying
// its area (1289985, areatrigger 42390) round the well for the rest of the fight.
class spell_nekzali_essence_rend_debuff : public AuraScript
{
    static constexpr Milliseconds LatentCultistRiseDelay = 5100ms;

    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        AuraRemoveMode const removeMode = GetTargetApplication()->GetRemoveMode();
        Unit* caster = GetCaster();
        // Any removal but death raises the cultist ("Upon removal"): an immunity or a cancel too, not only the expiry
        // and the dispel.
        if (removeMode == AURA_REMOVE_BY_DEATH || !caster || !caster->IsAlive())
        {
            if (caster)
                LogEncounter(caster, DATA_NEKZALI, Trinity::StringFormat("Essence Rend on {} removed (mode {}): no Latent Cultist",
                    GetTarget()->GetName(), uint32(removeMode)));
            return;
        }
        Position const pos = GetTarget()->GetPosition();
        if (removeMode != AURA_REMOVE_BY_EXPIRE && removeMode != AURA_REMOVE_BY_ENEMY_SPELL)
            LogEncounter(caster, DATA_NEKZALI, Trinity::StringFormat("Essence Rend on {} removed (mode {}): the Latent Cultist rises all the same",
                GetTarget()->GetName(), uint32(removeMode)));
        // The cultist's spirit materializes there for 5 s (1287198, areatrigger 42081) before it rises.
        caster->CastSpell(pos, SPELL_LATENT_CULTIST, Triggered());
        LogAbility(caster, DATA_NEKZALI, SPELL_LATENT_CULTIST, GetTarget(), Trinity::StringFormat("{}: a Latent Cultist rises at ({:.1f}, {:.1f}) in {} ms",
            removeMode == AURA_REMOVE_BY_EXPIRE ? "Essence Rend expires" : "Essence Rend dispelled", pos.GetPositionX(), pos.GetPositionY(),
            LatentCultistRiseDelay.count()));
        BotEncounterReport::Note(caster->GetMap(), "essence_rend", removeMode == AURA_REMOVE_BY_EXPIRE ? 0.0 : 1.0,
            Trinity::StringFormat("{} on {}, {:.1f} yd from the well", removeMode == AURA_REMOVE_BY_EXPIRE ? "expired" : "dispelled",
                GetTarget()->GetName(), caster->IsCreature() ? caster->ToCreature()->GetHomePosition().GetExactDist2d(pos) : 0.0f));
        caster->m_Events.AddEventAtOffset([caster, pos]()
        {
            InstanceScript const* instance = caster->GetInstanceScript();
            if (!caster->IsAlive() || !instance || instance->GetBossState(DATA_NEKZALI) != IN_PROGRESS)
                return;
            LogEncounter(caster, DATA_NEKZALI, Trinity::StringFormat("Latent Cultist rises at ({:.1f}, {:.1f}): burst {}",
                pos.GetPositionX(), pos.GetPositionY(), uint32(SPELL_LATENT_CULTIST_BURST)));
            caster->CastSpell(pos, SPELL_LATENT_CULTIST_BURST, Triggered());
            caster->SummonCreature(NPC_LATENT_CULTIST, pos, TEMPSUMMON_MANUAL_DESPAWN);
        }, LatentCultistRiseDelay);
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_nekzali_essence_rend_debuff::HandleRemove, EFFECT_2, SPELL_AURA_PERIODIC_DAMAGE, AURA_EFFECT_HANDLE_REAL);
    }
};

// 1290003 - Uncoiling: the channel's periodic dummy deals no raid damage (1292315 is the overflowing well's, 1307890)
// and launches no Anguished Echoes (the boss schedules them after the channel).
class spell_nekzali_uncoiling : public AuraScript
{
    void HandlePeriodic(AuraEffect const* /*aurEff*/)
    {
        PreventDefaultAction();
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_nekzali_uncoiling::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 1307890 - Uncoiling: each periodic tick is the raid damage (1292315) around her; the triggered spell needs her
// position as its destination.
class spell_nekzali_uncoiling_overflow : public AuraScript
{
    void HandlePeriodic(AuraEffect const* /*aurEff*/)
    {
        PreventDefaultAction();
        if (Unit* caster = GetCaster(); caster && caster->IsAlive())
            caster->CastSpell(caster->GetPosition(), SPELL_UNCOILING_DAMAGE, Triggered());
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_nekzali_uncoiling_overflow::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL);
    }
};

// 1295586 - Anguished Echo: where the missile lands, Anguished Echoes (1294846) strikes.
class spell_nekzali_anguished_echo : public SpellScript
{
    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        WorldLocation const* dest = GetHitDest();
        if (caster && dest)
            caster->CastSpell(*dest, SPELL_ANGUISHED_ECHOES, Triggered());
    }

    void Register() override
    {
        OnEffectHit += SpellEffectFn(spell_nekzali_anguished_echo::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 1294846 - Anguished Echoes: one line per landing with the players it strikes.
class spell_nekzali_anguished_echoes : public SpellScript
{
    void LogTargets(std::list<WorldObject*>& targets)
    {
        Unit* caster = GetCaster();
        WorldLocation const* dest = GetExplTargetDest();
        if (!caster || !dest)
            return;
        std::string names;
        for (WorldObject const* target : targets)
            names += Trinity::StringFormat(" {}", target->GetName());
        LogEncounter(caster, DATA_NEKZALI, Trinity::StringFormat("Anguished Echoes lands at ({:.1f}, {:.1f}): {} player(s) struck{}",
            dest->GetPositionX(), dest->GetPositionY(), targets.size(), names));
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_nekzali_anguished_echoes::LogTargets, EFFECT_0, TARGET_UNIT_DEST_AREA_ENEMY);
    }
};

// 1287426 - Essence Rend: each player hit carries the 5 s link (1287427); the boss AI links and pulls the player, then
// lands the damage over time on every hit player when the 5 s are over.
class spell_nekzali_essence_rend : public SpellScript
{
    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        LogAbility(GetCaster(), DATA_NEKZALI, SPELL_ESSENCE_REND_LINE, GetHitUnit());
        if (Creature* boss = GetCaster()->ToCreature(); boss && boss->IsAIEnabled())
            boss->AI()->SetGUID(GetHitUnit()->GetGUID(), 0);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_nekzali_essence_rend::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 1292036 - Possession Barrage: the player hit is the target of the 6 s barrage cast (1284103).
class spell_nekzali_possession_barrage : public SpellScript
{
    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        // The barrage is cast at her tank.
        Unit* target = GetCaster()->GetVictim() ? GetCaster()->GetVictim() : GetHitUnit();
        LogAbility(GetCaster(), DATA_NEKZALI, SPELL_POSSESSION_BARRAGE_CAST, target);
        GetCaster()->CastSpell(target, SPELL_POSSESSION_BARRAGE_CAST, CastSpellExtraArgs());
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_nekzali_possession_barrage::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 1284103 - Possession Barrage: on each tick of the aura (as it lands, then every 500 ms of its 2 s) a spectral echo of Nek'zali runs from her
// to the target, five echoes. The client draws an echo from the unlinked missile visual 187203: the spectral Amani
// (creature display 143697, the state kit 256168 of Nek'zali's own display) that SpellVisualKit 257711 of this cast
// stands round her during the 6 s cast, drawn at that kit's alpha 0.33 by the hotfixes row of its SpellVisualEffectName
// 57087. An echo bursts (1292034, whose visual 180933 is the soul nova) where it lands;
// the first four burst for damage, as the four volleys of every retail raid finder cast, and the fifth only shows its
// burst. Retail echoes land 0.1 s after their launch beside her and 2.8 s after it from the arena's edge.
class spell_nekzali_possession_barrage_aura : public AuraScript
{
    static constexpr uint32 EchoesPerCast = 5;
    static constexpr uint32 BurstsPerCast = 4;
    static constexpr float EchoSpeed = 18.0f;      // yards a second
    static constexpr uint32 SpellVisualEcho = 187203;
    static constexpr uint32 SpellVisualBurst = 180933;
    static constexpr float KeepClearYd = 12.0f;

    void LaunchEcho()
    {
        Unit* caster = GetCaster();
        Unit* target = GetTarget();
        if (!caster || !target || _echoes >= EchoesPerCast)
            return;
        uint32 const echo = ++_echoes;
        // Every echo of the cast leaves from where Nek'zali stood as the cast completed (retail: the four volleys of one
        // cast strike each player for the same amount).
        if (echo == 1)
            _launch = caster->GetPosition();
        float const distance = _launch.GetExactDist(target);
        Milliseconds const flight(uint32(distance / EchoSpeed * 1000.0f));
        // The client runs this missile from the packet's target to its source, so the target sends it with
        // Nek'zali as its target: the echo runs from her to the target.
        target->SendPlaySpellVisual(caster, SpellVisualEcho, 0, 0, EchoSpeed);
        LogEncounter(caster, DATA_NEKZALI, Trinity::StringFormat("{} ({}) Possession Barrage echo {} at {}: {:.1f} yd from her, lands in {} ms",
            caster->GetName(), caster->GetEntry(), echo, target->GetName(), distance, flight.count()));
        // The burst hurts most beside its impact: everyone but the target keeps clear of the target's spot.
        if (echo <= BurstsPerCast)
            BotHazard::NotePendingImpact(caster, target->GetPositionX(), target->GetPositionY(), KeepClearYd, SPELL_POSSESSION_BARRAGE_BOLT,
                uint32(flight.count()) + 100, target->GetGUID());
        ObjectGuid const targetGuid = target->GetGUID();
        Position const launch = _launch;
        caster->m_Events.AddEventAtOffset([caster, targetGuid, echo, launch]()
        {
            Unit* landed = ObjectAccessor::GetUnit(*caster, targetGuid);
            if (!landed || !caster->IsInMap(landed))
                return;
            // The burst's flight is measured from where the echo left Nek'zali.
            if (echo <= BurstsPerCast)
                caster->CastSpell(landed->GetPosition(), SPELL_POSSESSION_BARRAGE_BOLT, Triggered().SetCustomArg(launch));
            else
                caster->SendPlayOrphanSpellVisual(landed->GetPosition(), landed->GetPosition(), SpellVisualBurst, 0.0f);
        }, flight);
    }

    void HandlePeriodic(AuraEffect const* /*aurEff*/)
    {
        LaunchEcho();
    }

    uint32 _echoes = 0;
    Position _launch;

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_nekzali_possession_barrage_aura::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 1292034 - Possession Barrage (the echo's burst): every player takes it. The burst is weaker the farther the echo flew
// from Nek'zali to its impact point (the target's spot), and weaker the farther a player stands from that impact, never
// below 45% of the full amount. Retail raid finder hits (unmitigated, base points 45): a player beside an echo that flew a
// few yards takes 94%, a barrage target 30 yd out takes 75%, the ranged 25 yd from the impact 65-80%, and every player
// 40 yd or more from it 45%.
class spell_nekzali_possession_barrage_bolt : public SpellScript
{
    static constexpr float FullTravelYd = 5.0f;
    static constexpr float TravelLossPerYd = 0.01f;   // 75% at 30 yd of flight
    static constexpr float FloorYd = 40.0f;           // from the impact: the floor from here on
    static constexpr float FloorPct = 0.45f;

    void ScaleByDistance(SpellEffectInfo const& /*spellEffectInfo*/, Unit* victim, int32& damage, int32& /*flatMod*/, float& pctMod)
    {
        WorldLocation const* dest = GetExplTargetDest();
        if (!dest || !victim)
            return;
        Position const* launch = std::any_cast<Position>(&GetSpell()->m_customArg);
        float const travel = launch ? launch->GetExactDist2d(dest) : GetCaster()->GetExactDist2d(dest);
        float const fromImpact = victim->GetExactDist2d(dest);
        float const travelPct = std::clamp(1.0f - TravelLossPerYd * (travel - FullTravelYd), FloorPct, 1.0f);
        float const impactPct = 1.0f - (1.0f - FloorPct) * std::min(fromImpact / FloorYd, 1.0f);
        float const pct = std::max(FloorPct, travelPct * impactPct);
        pctMod *= pct;
        if (_logged.insert(victim->GetGUID()).second && (fromImpact < 2.0f || _logged.size() <= 2))
            LogEncounter(GetCaster(), DATA_NEKZALI, Trinity::StringFormat("Possession Barrage burst on {}: echo flew {:.1f} yd, {:.1f} yd from the impact, {:.0f}% of {} (done modifier {:.2f})",
                victim->GetName(), travel, fromImpact, pct * 100.0f, damage, pctMod / pct));
    }

    std::set<ObjectGuid> _logged;

    void Register() override
    {
        CalcDamage += SpellCalcDamageFn(spell_nekzali_possession_barrage_bolt::ScaleByDistance);
    }
};

// 1284110 - Hollowing Strikes: Nek'zali's melee swings stack 1284109 on her target.
class spell_nekzali_hollowing_strikes : public AuraScript
{
    void HandleProc(AuraEffect const* /*aurEff*/, ProcEventInfo& eventInfo)
    {
        Unit* target = eventInfo.GetActionTarget();
        if (!target)
            return;
        LogAbility(GetTarget(), DATA_NEKZALI, SPELL_HOLLOWING_STRIKES, target);
        GetTarget()->CastSpell(target, SPELL_HOLLOWING_STRIKES, Triggered());
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_nekzali_hollowing_strikes::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 1299673 - Invoke: the completed cast feeds the Soulcoil Rite.
class spell_nekzali_invoke : public SpellScript
{
    void HandleAfterCast()
    {
        if (Creature* caster = Object::ToCreature(GetCaster()); caster && caster->IsAIEnabled())
            caster->AI()->DoAction(ACTION_NEKZALI_RITE_INVOKE);
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_nekzali_invoke::HandleAfterCast);
    }
};

// 1289855 - Hungering Pyre: the damage is split among the players within 10 yd; as it lands, every other living player
// takes Slithering Flame (1294933, 20 s of fire damage every second) from the Echo of Jawae. In a flexible-size raid
// of 25 players the damage is the effect's group size coefficient (SpellEffect GroupSizeBasePointsCoefficient, 3 outside
// Mythic) times its base points; the core does not load that coefficient into SpellEffectInfo.
class spell_nekzali_hungering_pyre : public SpellScript
{
    static constexpr float GroupSizeBasePointsCoefficient = 3.0f;

    void ScaleForGroupSize(SpellEffectInfo const& /*spellEffectInfo*/, Unit const* /*victim*/, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
    {
        if (GetCaster()->GetMap()->IsRaid() && GetCaster()->GetMap()->GetDifficultyID() != DIFFICULTY_MYTHIC_RAID)
            pctMod *= GroupSizeBasePointsCoefficient;
    }

    void CountTargets(std::list<WorldObject*>& targets)
    {
        for (WorldObject const* target : targets)
            _soakers.insert(target->GetGUID());
        TC_LOG_INFO("scripts.venomous_abyss", "The Venomous Abyss: Hungering Pyre soaked by {} player(s)", _soakers.size());
    }

    void HandleHit(SpellEffIndex /*effIndex*/)
    {
        Ignite();
    }

    void HandleAfterCast()
    {
        // No soaker: no hit lands, and every player takes Slithering Flame at once.
        if (_soakers.empty())
            Ignite();
    }

    void Ignite()
    {
        if (_ignited)
            return;
        _ignited = true;
        Unit* caster = GetCaster();
        if (!caster || !caster->GetMap())
            return;
        uint32 flames = 0;
        caster->GetMap()->DoOnPlayers([&](Player* player)
        {
            if (!player->IsAlive() || player->IsGameMaster() || _soakers.contains(player->GetGUID()) || !caster->IsValidAttackTarget(player))
                return;
            caster->CastSpell(player, SPELL_SLITHERING_FLAME, Triggered());
            ++flames;
        });
        LogAbility(caster, DATA_NEKZALI, SPELL_SLITHERING_FLAME, nullptr, Trinity::StringFormat("Hungering Pyre: {} soaker(s), Slithering Flame on {} player(s)",
            _soakers.size(), flames));
        BotEncounterReport::Note(caster->GetMap(), "hungering_pyre", double(_soakers.size()),
            Trinity::StringFormat("{} soaker(s), Slithering Flame on {} player(s)", _soakers.size(), flames));
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_nekzali_hungering_pyre::CountTargets, EFFECT_0, TARGET_UNIT_DEST_AREA_ENEMY);
        CalcDamage += SpellCalcDamageFn(spell_nekzali_hungering_pyre::ScaleForGroupSize);
        OnEffectHitTarget += SpellEffectFn(spell_nekzali_hungering_pyre::HandleHit, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
        AfterCast += SpellCastFn(spell_nekzali_hungering_pyre::HandleAfterCast);
    }

    std::set<ObjectGuid> _soakers;
    bool _ignited = false;
};

// 1284251 - Venom Coagulation: a Venom Coagulation forms at the player hit.
class spell_sentinels_venom_coagulation : public SpellScript
{
    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        Unit* target = GetHitUnit();
        LogAbility(GetCaster(), DATA_ENTOMBED_SENTINELS, SPELL_VENOM_COAGULATION, target, "Venom Coagulation forms");
        GetCaster()->SummonCreature(NPC_VENOM_COAGULATION, target->GetPosition(), TEMPSUMMON_CORPSE_TIMED_DESPAWN, 10s);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_sentinels_venom_coagulation::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 1284483 - Blighted Blood, 1288232 - Unstable Miasma, 1284487 - Bloodvenom Injection: the player hit takes the debuff.
template <uint32 Debuff, SpellEffects Effect, uint32 BossId = DATA_ENTOMBED_SENTINELS>
class spell_sentinels_apply_debuff : public SpellScript
{
    void HandleHit(SpellEffIndex /*effIndex*/)
    {
        LogAbility(GetCaster(), BossId, Debuff, GetHitUnit());
        GetCaster()->CastSpell(GetHitUnit(), Debuff, Triggered());
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_sentinels_apply_debuff::HandleHit, EFFECT_0, Effect);
    }
};

// 1288260 - Unstable Miasma: when it expires the players within 8 yd of the bearer take Clinging Murk.
class spell_sentinels_unstable_miasma_debuff : public AuraScript
{
    void AfterRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (GetTargetApplication()->GetRemoveMode() != AURA_REMOVE_BY_EXPIRE)
            return;
        Unit* caster = GetCaster();
        if (!caster)
            return;

        std::list<Player*> players;
        GetTarget()->GetPlayerListInGrid(players, 8.0f);
        LogAbility(caster, DATA_ENTOMBED_SENTINELS, SPELL_CLINGING_MURK, GetTarget(), Trinity::StringFormat("{} player(s) within 8 yd", players.size()));
        for (Player* player : players)
            if (player->IsAlive())
                caster->CastSpell(player, SPELL_CLINGING_MURK, Triggered());
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_sentinels_unstable_miasma_debuff::AfterRemove, EFFECT_1, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 1280935 - Dripping Fangs: the tank hit takes the damage over time.
class spell_vashnik_dripping_fangs : public SpellScript
{
    void HandleHit(SpellEffIndex /*effIndex*/)
    {
        LogAbility(GetCaster(), DATA_VASHNIK, SPELL_DRIPPING_FANGS_DOT, GetHitUnit());
        GetCaster()->CastSpell(GetHitUnit(), SPELL_DRIPPING_FANGS_DOT, Triggered());
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_vashnik_dripping_fangs::HandleHit, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 1277051 - Mutilated Gash, 1290336 - Eternal Venom, 1285425 and 1285453 - Raging Crosswinds: each periodic tick is the
// caster's own damage spell on the bearer.
template <uint32 TickSpell>
class spell_venomous_abyss_periodic_target_cast : public AuraScript
{
    void HandlePeriodic(AuraEffect const* /*aurEff*/)
    {
        if (Unit* caster = GetCaster())
            caster->CastSpell(GetTarget(), TickSpell, Triggered());
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_venomous_abyss_periodic_target_cast::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 1285425, 1285453 - Raging Crosswinds: the bearer takes the damage every second; when the winds expire they blast the
// players within 8 yd of the bearer.
class spell_sszorak_raging_crosswinds : public AuraScript
{
    void HandlePeriodic(AuraEffect const* /*aurEff*/)
    {
        if (Unit* caster = GetCaster())
            caster->CastSpell(GetTarget(), SPELL_RAGING_CROSSWINDS_TICK, Triggered());
    }

    void AfterRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (GetTargetApplication()->GetRemoveMode() != AURA_REMOVE_BY_EXPIRE)
            return;
        Unit* caster = GetCaster();
        if (!caster)
            return;

        std::list<Player*> players;
        GetTarget()->GetPlayerListInGrid(players, 8.0f);
        LogAbility(caster, DATA_SSZORAK, SPELL_RAGING_CROSSWINDS_BLAST, GetTarget(), Trinity::StringFormat("{} player(s) within 8 yd", players.size()));
        for (Player* player : players)
            if (player->IsAlive())
                caster->CastSpell(player, SPELL_RAGING_CROSSWINDS_BLAST, Triggered());
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_sszorak_raging_crosswinds::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
        AfterEffectRemove += AuraEffectRemoveFn(spell_sszorak_raging_crosswinds::AfterRemove, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 1305963 - Venomous Surge: the venom damages the bearer every second; when it expires it detonates for the raid.
class spell_sszorak_venomous_surge : public AuraScript
{
    void HandlePeriodic(AuraEffect const* /*aurEff*/)
    {
        if (Unit* caster = GetCaster())
            caster->CastSpell(GetTarget(), SPELL_VENOMOUS_SURGE_TICK, Triggered());
    }

    void AfterRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (GetTargetApplication()->GetRemoveMode() != AURA_REMOVE_BY_EXPIRE)
            return;
        if (Unit* caster = GetCaster())
        {
            LogAbility(caster, DATA_SSZORAK, SPELL_VENOMOUS_SURGE_DETONATION, GetTarget(), "the venom detonates");
            caster->CastSpell(GetTarget()->GetPosition(), SPELL_VENOMOUS_SURGE_DETONATION, Triggered());
        }
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_sszorak_venomous_surge::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
        AfterEffectRemove += AuraEffectRemoveFn(spell_sszorak_venomous_surge::AfterRemove, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 1289192 - Caustic Deluge: every 500 ms Vexhul's toxin damages the target (1289237). The acid splashes (1289994) are
// Vexhul's own timeline (boss_twin_fangs).
class spell_vexhul_caustic_deluge : public AuraScript
{
    void HandlePeriodic(AuraEffect const* /*aurEff*/)
    {
        if (Unit* caster = GetCaster())
            caster->CastSpell(GetTarget(), SPELL_CAUSTIC_DELUGE_TICK, Triggered());
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_vexhul_caustic_deluge::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 1288538 - Stone Breaker: each player near the slam takes the damage and a stack of the vulnerability. A slam that
// strikes no player strikes every player instead (1289153) and knocks them away from it.
class spell_ithraz_stone_breaker : public SpellScript
{
    void CountPlayers(std::list<WorldObject*>& targets)
    {
        _playerStruck = std::ranges::any_of(targets, [](WorldObject const* target) { return target->IsPlayer(); });
    }

    void HandleHit(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        caster->CastSpell(target, SPELL_STONE_BREAKER_DAMAGE, Triggered());
        LogAbility(caster, DATA_TWIN_FANGS, SPELL_STONE_BREAKER_VULNERABILITY, target);
        caster->CastSpell(target, SPELL_STONE_BREAKER_VULNERABILITY, Triggered());
    }

    void HandleAfterCast()
    {
        WorldLocation const* dest = GetExplTargetDest();
        if (_playerStruck || !dest)
            return;
        Unit* caster = GetCaster();
        LogAbility(caster, DATA_TWIN_FANGS, SPELL_STONE_BREAKER_SHATTER, nullptr, "the slam struck no player");
        caster->CastSpell(*dest, SPELL_STONE_BREAKER_SHATTER, Triggered());
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_ithraz_stone_breaker::CountPlayers, EFFECT_0, TARGET_UNIT_DEST_AREA_ENEMY);
        OnEffectHitTarget += SpellEffectFn(spell_ithraz_stone_breaker::HandleHit, EFFECT_0, SPELL_EFFECT_DUMMY);
        AfterCast += SpellCastFn(spell_ithraz_stone_breaker::HandleAfterCast);
    }

    bool _playerStruck = false;
};

// 1289153 - Stone Breaker (no player struck): each player it damages is knocked away from the slam (1289154).
class spell_ithraz_stone_breaker_shatter : public SpellScript
{
    void HandleHit(SpellEffIndex /*effIndex*/)
    {
        Unit* target = GetHitUnit();
        WorldLocation const* dest = GetExplTargetDest();
        if (!target->IsPlayer() || !dest)
            return;
        target->CastSpell(*dest, SPELL_STONE_BREAKER_KNOCKBACK, Triggered());
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_ithraz_stone_breaker_shatter::HandleHit, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 1297338 - Deadly Venom: the venom liquid's periodic damage (LiquidType 1294, its SpellID 1315732 triggers it every
// second), the same for every victim: the effect's base points per difficulty as a percent of the expected creature
// spell damage at the victim's level, never the victim's own maximum health.
class spell_deadly_venom_liquid : public AuraScript
{
    void CalculateDamage(AuraEffect const* aurEff, Unit const* victim, int32& damage, int32& flatMod, float& pctMod) const
    {
        float const expected = sDB2Manager.EvaluateExpectedStat(ExpectedStatType::CreatureSpellDamage, victim->GetLevel(), -2, 0, CLASS_NONE,
            sDB2Manager.GetActiveMythicPlusMilestoneSeason());
        damage = int32(std::round(expected * aurEff->GetSpellEffectInfo().BasePoints / 100.0f));
        flatMod = 0;
        pctMod = 1.0f;
    }

    void Register() override
    {
        DoEffectCalcDamageAndHealing += AuraEffectCalcDamageFn(spell_deadly_venom_liquid::CalculateDamage, EFFECT_0, SPELL_AURA_PERIODIC_DAMAGE);
    }
};

// 1315732 - Deadly Venom: the venom liquid's contact aura (LiquidType 1294 SpellID) holds on players only, as its damage
// 1297338 says ("while players are within it"); a pet or guardian standing in the venom takes nothing.
class spell_deadly_venom_liquid_contact : public SpellScript
{
    SpellCastResult CheckCast()
    {
        return GetCaster()->IsPlayer() ? SPELL_CAST_OK : SPELL_FAILED_DONT_REPORT;
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_deadly_venom_liquid_contact::CheckCast);
    }
};

// 1289994 - Caustic Deluge (acid splash): a player hit takes an Eternal Venom stack from the splash itself, without a cast of
// Eternal Venom.
class spell_vexhul_caustic_deluge_splash : public SpellScript
{
    void HandleHit(SpellEffIndex /*effIndex*/)
    {
        GrantEternalVenom(GetCaster(), GetHitUnit(), GetSpellInfo()->Id, true, false);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_vexhul_caustic_deluge_splash::HandleHit, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 1290338 - Caustic Globule (rupture): every player hit takes an Eternal Venom stack from the rupture itself, without a cast of
// Eternal Venom; nobody can avoid it once the globule ruptures.
class spell_vexhul_caustic_globule_rupture : public SpellScript
{
    void HandleHit(SpellEffIndex /*effIndex*/)
    {
        GrantEternalVenom(GetCaster(), GetHitUnit(), GetSpellInfo()->Id, false, false);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_vexhul_caustic_globule_rupture::HandleHit, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 1290336 - Eternal Venom: every second the bearer takes 1290480 once per stack; at the stack count of effect 1 the venom
// overloads (1303196: a share of maximum health and a stun) and is gone.
class spell_twin_fangs_eternal_venom : public AuraScript
{
    void HandlePeriodic(AuraEffect const* /*aurEff*/)
    {
        Unit* caster = GetCaster();
        Unit* target = GetTarget();
        if (!caster)
            return;

        uint8 const stacks = GetStackAmount();
        int32 const overload = GetSpellInfo()->GetEffects().size() > EFFECT_1 ? GetSpellInfo()->GetEffect(EFFECT_1).CalcValueAsInt() : 0;
        if (overload > 0 && stacks >= overload)
        {
            LogAbility(caster, DATA_TWIN_FANGS, SPELL_ETERNAL_VENOM_OVERLOAD, target, Trinity::StringFormat("{} stacks", stacks));
            caster->CastSpell(target, SPELL_ETERNAL_VENOM_OVERLOAD, Triggered());
            Remove();
            return;
        }

        CastSpellExtraArgs args = Triggered();
        int32 perStack = 0;
        if (SpellInfo const* tick = sSpellMgr->GetSpellInfo(SPELL_ETERNAL_VENOM_TICK, caster->GetMap()->GetDifficultyID()))
            perStack = tick->GetEffect(EFFECT_0).CalcValue(caster);
        args.AddSpellBP0(perStack * SpellEffectValue(stacks));
        if (InstanceScript const* instance = caster->GetInstanceScript())
            TC_LOG_DEBUG("scripts.venomous_abyss.venom", "The Venomous Abyss: [3421 t={:.1f}s i{}] Eternal Venom tick on {}: {} stack(s), {} per stack",
                instance->GetData(DATA_ENCOUNTER_ELAPSED + DATA_TWIN_FANGS) / 1000.0f, caster->GetInstanceId(), target->GetName(), stacks, perStack);
        caster->CastSpell(target, SPELL_ETERNAL_VENOM_TICK, args);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_twin_fangs_eternal_venom::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 1308583 - Uncoiled Wrath: every period the surviving twin gains a stack of 1308711 (damage done).
class spell_twin_fangs_uncoiled_wrath : public AuraScript
{
    void HandlePeriodic(AuraEffect const* /*aurEff*/)
    {
        Unit* target = GetTarget();
        target->CastSpell(target, SPELL_UNCOILED_WRATH_STACK, Triggered());
        Aura const* wrath = target->GetAura(SPELL_UNCOILED_WRATH_STACK);
        LogAbility(target, DATA_TWIN_FANGS, SPELL_UNCOILED_WRATH_STACK, target, Trinity::StringFormat("{} stack(s)", wrath ? wrath->GetStackAmount() : 0));
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_twin_fangs_uncoiled_wrath::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 1290814 - Coiling Ichor: when the debuff runs out, the ichor forms a pool of Congealed Gore (1292505) at its bearer.
class spell_ithraz_coiling_ichor : public AuraScript
{
    void AfterRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (GetTargetApplication()->GetRemoveMode() != AURA_REMOVE_BY_EXPIRE)
            return;
        Unit* caster = GetCaster();
        if (!caster || !caster->IsAlive())
            return;
        Unit const* bearer = GetTarget();
        LogAbility(caster, DATA_TWIN_FANGS, SPELL_CONGEALED_GORE, bearer, Trinity::StringFormat("pool at the ichor's bearer ({:.1f}, {:.1f}), {:.1f} yd from the centre pool",
            bearer->GetPositionX(), bearer->GetPositionY(), bearer->GetExactDist2d(605.0f, 2.0f)));
        caster->CastSpell(GetTarget()->GetPosition(), SPELL_CONGEALED_GORE, Triggered());
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_ithraz_coiling_ichor::AfterRemove, EFFECT_1, SPELL_AURA_PERIODIC_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 1308556 - Submerge: an impact of the twins' venom. It strikes no player (retail raid finder, normal and heroic kills log
// no Submerge event, while players stand where its Noxious Slick forms), and its Noxious Slick forms when the venom lands,
// laid by boss_twin_fangs (ShowSlickRings), not at the cast.
class spell_twin_fangs_submerge : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        targets.clear();
    }

    void PreventSlick(SpellEffIndex effIndex)
    {
        PreventHitDefaultEffect(effIndex);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_twin_fangs_submerge::FilterTargets, EFFECT_0, TARGET_UNIT_DEST_AREA_ENEMY);
        OnEffectLaunch += SpellEffectFn(spell_twin_fangs_submerge::PreventSlick, EFFECT_1, SPELL_EFFECT_CREATE_AREATRIGGER);
    }
};

// 1290654 - Ravenous Feast strike: the strike's damage is split evenly among the players within its 14 yd (other units
// in reach take no share). Each of them is Feasted (1310096, 8 s, refreshed by every strike); a strike consumes Eternal
// Venom stacks only from a player who is not Feasted yet ("Ravenous Feast does not consume Eternal Venom"), so a
// Ravenous Feast consumes once per player. A strike that reaches fewer players than 1290516 effect 2 strikes every
// player of the map for the full, unsplit damage. On a flexible raid difficulty (Difficulty MinPlayers below MaxPlayers:
// raid finder, Normal, Heroic) the strike's damage grows with the players in the instance by the flex factor
// 1 + 0.105 per player above MinPlayers; Mythic does not scale.
class spell_ithraz_ravenous_feast_strike : public SpellScript
{
    static double GroupSizeFactor(Map const* map)
    {
        InstanceMap const* instance = map->ToInstanceMap();
        DifficultyEntry const* difficulty = sDifficultyStore.LookupEntry(map->GetDifficultyID());
        if (!instance || !difficulty || difficulty->MinPlayers >= difficulty->MaxPlayers)
            return 1.0;
        uint32 players = 0;
        for (MapReference const& ref : map->GetPlayers())
            if (Player const* player = ref.GetSource(); player && !player->IsGameMaster())
                ++players;
        return instance->GetGroupSizeHealthFactor(std::clamp<uint32>(players, difficulty->MinPlayers, difficulty->MaxPlayers));
    }

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        targets.remove_if([](WorldObject const* target) { return !target->IsPlayer(); });
        _struck = targets.size();
    }

    static int64 StrikeDamage(Unit const* caster)
    {
        SpellInfo const* damage = sSpellMgr->GetSpellInfo(SPELL_RAVENOUS_FEAST_DAMAGE, caster->GetMap()->GetDifficultyID());
        return damage ? int64(damage->GetEffect(EFFECT_0).CalcValue(caster) * GroupSizeFactor(caster->GetMap())) : 0;
    }

    void HandleAfterCast()
    {
        Unit* caster = GetCaster();
        SpellInfo const* feast = sSpellMgr->GetSpellInfo(SPELL_RAVENOUS_FEAST, caster->GetMap()->GetDifficultyID());
        std::size_t const required = feast && feast->GetEffects().size() > EFFECT_2 ? std::size_t(std::max(0, feast->GetEffect(EFFECT_2).CalcValueAsInt())) : 1;
        if (_struck >= required)
            return;
        std::vector<Player*> const players = LivingPlayers(caster);
        LogEncounter(caster, DATA_TWIN_FANGS, Trinity::StringFormat("Ravenous Feast strike reached {} player(s), fewer than {}: full damage on all {} players",
            _struck, required, players.size()));
        int64 const full = StrikeDamage(caster);
        for (Player* player : players)
        {
            CastSpellExtraArgs args = Triggered();
            args.AddSpellBP0(SpellEffectValue(full));
            LogAbility(caster, DATA_TWIN_FANGS, SPELL_RAVENOUS_FEAST_DAMAGE, player, "full effect: the strike reached too few players");
            caster->CastSpell(player, SPELL_RAVENOUS_FEAST_DAMAGE, args);
        }
    }

    void HandleHit(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        int64 const struck = std::max<int64>(1, int64(_struck));
        if (!target->IsPlayer())
            return;
        CastSpellExtraArgs args = Triggered();
        args.AddSpellBP0(SpellEffectValue(StrikeDamage(caster) / struck));
        LogAbility(caster, DATA_TWIN_FANGS, SPELL_RAVENOUS_FEAST_DAMAGE, target, Trinity::StringFormat("split among {} (strike {})", struck, StrikeDamage(caster)));
        caster->CastSpell(target, SPELL_RAVENOUS_FEAST_DAMAGE, args);

        bool const feasted = target->HasAura(SPELL_FEASTED);
        caster->CastSpell(target, SPELL_FEASTED, Triggered());
        Aura* venom = target->GetAura(SPELL_ETERNAL_VENOM);
        if (!venom)
            return;
        if (feasted)
        {
            LogAbility(caster, DATA_TWIN_FANGS, SPELL_FEASTED, target, Trinity::StringFormat("already Feasted, keeps {} Eternal Venom", venom->GetStackAmount()));
            return;
        }
        SpellInfo const* feast = sSpellMgr->GetSpellInfo(SPELL_RAVENOUS_FEAST, DIFFICULTY_NONE);
        int32 const consumed = feast ? feast->GetEffect(EFFECT_1).CalcValue() : 1;
        LogAbility(caster, DATA_TWIN_FANGS, SPELL_FEASTED, target, Trinity::StringFormat("consumes {} of {} Eternal Venom", consumed, venom->GetStackAmount()));
        venom->ModStackAmount(-consumed);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_ithraz_ravenous_feast_strike::FilterTargets, EFFECT_0, TARGET_UNIT_DEST_AREA_ENEMY);
        OnEffectHitTarget += SpellEffectFn(spell_ithraz_ravenous_feast_strike::HandleHit, EFFECT_0, SPELL_EFFECT_DUMMY);
        AfterCast += SpellCastFn(spell_ithraz_ravenous_feast_strike::HandleAfterCast);
    }

    std::size_t _struck = 0;
};

// The ground effects of the raid's areatriggers (areatrigger_create_properties.ScriptName at_venomous_abyss_ground). The spell
// a player entering takes (and loses on leaving) is the template action of the row; this adds what an action cannot: the
// stack that stays after leaving, the periodic spell on everyone inside, a line that starts at the caster, a lifetime tied to
// the encounter, and the log line of the effect.
struct GroundEffect
{
    uint32 CreatePropertiesId;
    uint32 BossId;
    uint32 LoggedSpell;   // the spell the template action casts on a player entering: logged
    uint32 ExtraSpell;    // cast on a player entering, kept after leaving
    uint32 TickSpell;     // cast on every player inside every TickMs
    uint32 TickMs;
    bool FromCaster;      // the destination only gives the direction: the areatrigger starts at the caster
    bool EnemiesOnly;     // the caster is hostile to the players inside (false: a neutral object)
    bool EncounterBound;  // removed when the caster is gone or the encounter is not in progress
    uint32 FormingMs = 0; // from its creation the area lays nothing for this long (shown, not yet landed)
};

constexpr GroundEffect GroundEffects[] =
{
    // Spawn of Vexhul: Corrosive Spit, a line from the spawn toward the targeted player
    { 42733, DATA_TWIN_FANGS,   1293295, 1290336,       0,       0, true,  true,  false },
    // Vexhul: Stir the Depths, a wave of venom rolling outward across the platform (its movement is the boss script's)
    { 42316, DATA_TWIN_FANGS,   1292807, 1290336,       0,       0, false, true,  true },
    // Vexhul: Vile Flood, a torrent in front of Vexhul
    { 42841, DATA_TWIN_FANGS,   1294605, 1290336,       0,       0, false, true,  false },
    // Ithraz: Coiling Ichor on a player: damage to the players around it every second
    { 42488, DATA_TWIN_FANGS,         0,       0, 1290878,    1000, false, true,  false },
    { 42654, DATA_TWIN_FANGS,         0,       0, 1290878,    1000, false, true,  false },
    // Submerge: the Noxious Slick left by each impact
    { 44108, DATA_TWIN_FANGS,   1309471,       0,       0,       0, false, true,  true, 3300 },
    // Bouncy Mushroom
    { 43347, DATA_LOST_EXPLORERS, 1299854,     0,       0,       0, false, false, true },
    // Zul'jan: an Axegrinder's spin
    { 41840, DATA_COILED_ALTAR, 1285017,       0,       0,       0, false, true,  true },
    // Nek'zali: the Soulcoil Well and the Latent Cultists' spirits
    { 41698, DATA_NEKZALI,            0,       0, 1290390,    1000, false, true,  true },
    { 41880, DATA_NEKZALI,            0,       0, 1290390,    1000, false, true,  true },
    { 42081, DATA_NEKZALI,      1288554,       0,       0,       0, false, true,  true  },
    { 42390, DATA_NEKZALI,      1288554,       0,       0,       0, false, true,  true  },
};

// Latent Cultist (1289180, 1289182, 1289183, 1289184): one spirit visual each (SpellVisual 179349, 179343, 178932, 178958).
constexpr std::array<uint32, 4> LatentCultistSpiritVisualSpells = { 1289180, 1289182, 1289183, 1289184 };

struct at_venomous_abyss_ground : AreaTriggerAI
{
    explicit at_venomous_abyss_ground(AreaTrigger* areatrigger) : AreaTriggerAI(areatrigger)
    {
        uint32 const id = at->GetCreateProperties()->Id.Id;
        for (GroundEffect const& effect : GroundEffects)
            if (effect.CreatePropertiesId == id)
                _effect = &effect;
        _formingMs = _effect ? _effect->FormingMs : 0;
    }

    void OnCreate(Spell const* creatingSpell) override
    {
        Unit* caster = at->GetCaster();
        if (!_effect || !caster)
            return;

        // The spell's destination is the caster's own position: the line points at the unit the spell was cast at. A stationary
        // areatrigger keeps the facing it was created with (the destination's, taken when the cast began), so the spell's own
        // areatrigger ends before its first target search and a second one is laid from the caster toward that unit.
        Position start = at->GetStationaryPosition();
        if (_effect->FromCaster && creatingSpell)
        {
            Unit const* focus = creatingSpell->m_targets.GetUnitTarget();
            start = caster->GetPosition();
            start.SetOrientation(focus ? caster->GetAbsoluteAngle(focus) : caster->GetOrientation());
            int32 const duration = at->GetDuration();
            _replaced = true;
            at->SetDuration(0);
            AreaTrigger::CreateAreaTrigger(at->GetCreateProperties()->Id, start, duration, caster, nullptr);
            return;
        }
        // A Latent Cultist's area stays until the encounter ends; the 5 s spot it rises from (42081) keeps its spell's duration.
        // It draws one of the four Latent Cultist spirit visuals (the cultist dancing in its necrotic pool).
        if (_effect->CreatePropertiesId == 42390)
        {
            at->SetDuration(-1);
            uint32 const visualSpellId = Trinity::Containers::SelectRandomContainerElement(LatentCultistSpiritVisualSpells);
            if (SpellInfo const* visualSpell = sSpellMgr->GetSpellInfo(visualSpellId, at->GetMap()->GetDifficultyID()))
                at->SetSpellVisual({ caster->GetCastSpellXSpellVisualId(visualSpell), 0 });
        }
        // Coiling Ichor constricts over its 12 s: the area shrinks to a quarter of its radius as the tick damage grows.
        if (IsCoilingIchor())
        {
            at->SetTimeToTargetScale(std::max(at->GetDuration(), 1));
            at->SetOverrideScaleCurve(std::array<DBCPosition2D, 2>{ { { 0.0f, 1.0f }, { 1.0f, CoilingIchorEndScale } } });
        }
        LogEncounter(caster, _effect->BossId, Trinity::StringFormat("{} ({}) areatrigger {} created at ({:.1f}, {:.1f}) facing {:.2f}, duration {} ms", caster->GetName(),
            caster->GetEntry(), _effect->CreatePropertiesId, start.GetPositionX(), start.GetPositionY(), start.GetOrientation(), at->GetDuration()));
    }

    void OnUnitEnter(Unit* unit) override
    {
        Unit* caster = at->GetCaster();
        if (_replaced || !_effect || !caster || !unit->IsPlayer() || (_effect->EnemiesOnly && !caster->IsValidAttackTarget(unit)))
            return;

        // An encounter-bound area whose caster has died is removed on its next update: what its template action laid on a
        // player entering it in between is taken back, or it would outlast the area.
        if (_effect->EncounterBound && !caster->IsAlive())
        {
            if (_effect->LoggedSpell)
                unit->RemoveAurasDueToSpell(_effect->LoggedSpell, caster->GetGUID());
            return;
        }

        LogEdge(caster, unit, "enters");
        // Still forming: the template action's spell is taken back; the area lays it when the venom lands (OnUpdate).
        if (_formingMs > 0)
        {
            if (_effect->LoggedSpell)
                unit->RemoveAurasDueToSpell(_effect->LoggedSpell, caster->GetGUID());
            return;
        }
        if (_effect->ExtraSpell == SPELL_ETERNAL_VENOM)
            GrantEternalVenom(caster, unit, _effect->LoggedSpell, true, true);
        else if (_effect->ExtraSpell)
            caster->CastSpell(unit, _effect->ExtraSpell, Triggered());
        if (_effect->LoggedSpell)
        {
            Aura const* extra = _effect->ExtraSpell ? unit->GetAura(_effect->ExtraSpell) : nullptr;
            LogAbility(caster, _effect->BossId, _effect->LoggedSpell, unit, Trinity::StringFormat("areatrigger {}, {}{}", _effect->CreatePropertiesId,
                unit->HasAura(_effect->LoggedSpell, caster->GetGUID()) ? "aura applied" : "instant effect",
                extra ? Trinity::StringFormat(", {} Eternal Venom stack(s)", extra->GetStackAmount()) : ""));
        }
    }

    void OnUnitExit(Unit* unit, AreaTriggerExitReason /*reason*/) override
    {
        Unit* caster = at->GetCaster();
        if (_replaced || !_effect || !caster || !unit->IsPlayer())
            return;
        LogEdge(caster, unit, "leaves");
    }

    // The areatrigger's own place and facing and the player's at an entry or an exit (debug, scripts.venomous_abyss.edge).
    void LogEdge(Unit* caster, Unit* unit, char const* what) const
    {
        if (!sLog->ShouldLog("scripts.venomous_abyss.edge", LOG_LEVEL_DEBUG))
            return;
        InstanceScript const* instance = at->GetInstanceScript();
        TC_LOG_DEBUG("scripts.venomous_abyss.edge", "The Venomous Abyss: [3421 t={:.1f}s i{}] {} {} areatrigger {} #{} at ({:.2f}, {:.2f}, {:.2f}) facing {:.3f}, caster facing {:.3f}: "
            "player at ({:.2f}, {:.2f}, {:.2f}) facing {:.3f}, {:.2f} yd 2d, {:.2f} yd 3d, {}moving, spline {}",
            instance ? instance->GetData(DATA_ENCOUNTER_ELAPSED + _effect->BossId) / 1000.0f : 0.0f, at->GetInstanceId(), unit->GetName(), what,
            _effect->CreatePropertiesId, at->GetGUID().GetCounter(), at->GetPositionX(), at->GetPositionY(), at->GetPositionZ(), at->GetOrientation(),
            caster->GetOrientation(), unit->GetPositionX(), unit->GetPositionY(), unit->GetPositionZ(), unit->GetOrientation(), unit->GetExactDist2d(at),
            unit->GetExactDist(at), unit->isMoving() ? "" : "not ", unit->movespline->Finalized() ? "finalized" : "running");
    }

    void OnUpdate(uint32 diff) override
    {
        if (!_effect)
            return;

        Unit* caster = at->GetCaster();
        if (_effect->EncounterBound)
        {
            InstanceScript const* instance = at->GetInstanceScript();
            if (!caster || !caster->IsAlive() || !instance || instance->GetBossState(_effect->BossId) != IN_PROGRESS)
            {
                at->Remove();
                return;
            }
        }

        // The venom lands: the players standing in the area take its spell as they would entering it.
        if (_formingMs > 0 && caster)
        {
            _formingMs = _formingMs > diff ? _formingMs - diff : 0;
            if (_formingMs == 0 && _effect->LoggedSpell)
            {
                GuidUnorderedSet const inside = at->GetInsideUnits();
                for (ObjectGuid const& guid : inside)
                {
                    Player* player = ObjectAccessor::GetPlayer(*at, guid);
                    if (!player || !caster->IsValidAttackTarget(player))
                        continue;
                    caster->CastSpell(player, _effect->LoggedSpell, Triggered());
                    LogAbility(caster, _effect->BossId, _effect->LoggedSpell, player, Trinity::StringFormat("areatrigger {}, landed on the player in it",
                        _effect->CreatePropertiesId));
                }
            }
        }

        if (!_effect->TickSpell || !caster)
            return;

        _tick += diff;
        if (_tick < _effect->TickMs)
            return;
        _tick -= _effect->TickMs;

        // Coiling Ichor's tick n (1 to 12) deals 1 + (n - 1) / 11 of the first tick's damage: twice the first at the last.
        ++_ticks;
        CastSpellExtraArgs args = Triggered();
        if (IsCoilingIchor())
            if (SpellInfo const* tickSpell = sSpellMgr->GetSpellInfo(_effect->TickSpell, at->GetMap()->GetDifficultyID()))
                args.AddSpellBP0(tickSpell->GetEffect(EFFECT_0).CalcBaseValue(caster, nullptr, 0, -1)
                    * (1.0f + float(std::min<uint32>(_ticks, CoilingIchorTicks) - 1) / float(CoilingIchorTicks - 1)));

        // A player killed by the tick leaves the areatrigger and is erased from the inside set: iterate a copy.
        GuidUnorderedSet const inside = at->GetInsideUnits();
        for (ObjectGuid const& guid : inside)
        {
            Player* player = ObjectAccessor::GetPlayer(*at, guid);
            if (!player || !caster->IsValidAttackTarget(player))
                continue;
            if (_logged.insert(guid).second)
                LogAbility(caster, _effect->BossId, _effect->TickSpell, player, Trinity::StringFormat("areatrigger {}", _effect->CreatePropertiesId));
            caster->CastSpell(player, _effect->TickSpell, args);
        }
    }

private:
    static constexpr uint32 CoilingIchorTicks = 12;
    static constexpr float CoilingIchorEndScale = 0.25f;

    bool IsCoilingIchor() const { return _effect && _effect->TickSpell == 1290878; }

    uint32 _ticks = 0;
    GroundEffect const* _effect = nullptr;
    bool _replaced = false;
    uint32 _tick = 0;
    uint32 _formingMs = 0;
    std::set<ObjectGuid> _logged;
};

// 42396 - Caustic Globule (1289993): forms where an acid splash of Caustic Deluge lands and lasts 10 s. The first player to
// touch it takes 1289201 and one Eternal Venom stack, and the globule is gone; a globule nobody touched ruptures as it
// expires (1290338: every player takes the damage and a stack). The bots' soak lane walks one soaker into each
// (an areatrigger soak rule): the contact closes its order.
struct at_twin_fangs_caustic_globule : AreaTriggerAI
{
    using AreaTriggerAI::AreaTriggerAI;

    // A globule removed this close to its full duration expired.
    static constexpr uint32 ExpiryMarginMs = 500;

    void OnCreate(Spell const* /*creatingSpell*/) override
    {
        if (Unit* caster = at->GetCaster())
            LogEncounter(caster, DATA_TWIN_FANGS, Trinity::StringFormat("{} ({}) areatrigger 42396 Caustic Globule #{} formed at ({:.1f}, {:.1f}, {:.1f}), duration {} ms",
                caster->GetName(), caster->GetEntry(), at->GetGUID().GetCounter(), at->GetPositionX(), at->GetPositionY(), at->GetPositionZ(),
                at->GetDuration()));
    }

    void OnUnitEnter(Unit* unit) override
    {
        Unit* caster = at->GetCaster();
        if (_touched || !caster || !unit->IsPlayer() || !unit->IsAlive() || !caster->IsValidAttackTarget(unit))
            return;
        _touched = true;

        Aura const* venom = unit->GetAura(SPELL_ETERNAL_VENOM, caster->GetGUID());
        LogAbility(caster, DATA_TWIN_FANGS, SPELL_CAUSTIC_GLOBULE, unit, Trinity::StringFormat("contact: globule #{} {} ms after it formed, {} yd from it, {} Eternal Venom stack(s) before",
            at->GetGUID().GetCounter(), at->GetTimeSinceCreated(), unit->GetExactDist2d(at), venom ? venom->GetStackAmount() : 0));
        caster->CastSpell(unit, SPELL_CAUSTIC_GLOBULE, Triggered());
        GrantEternalVenom(caster, unit, SPELL_CAUSTIC_GLOBULE, false, true);
        BotSoakOrders::NoteCastLanded(at, at->GetGUID(), SPELL_CAUSTIC_GLOBULE_FORM, { unit->GetGUID() });
        at->Remove();
    }

    void OnUpdate(uint32 /*diff*/) override
    {
        // A globule outlives no encounter.
        InstanceScript const* instance = at->GetInstanceScript();
        Unit const* caster = at->GetCaster();
        if (!caster || !caster->IsAlive() || !instance || instance->GetBossState(DATA_TWIN_FANGS) != IN_PROGRESS)
        {
            _touched = true;
            at->Remove();
        }
    }

    void OnRemove() override
    {
        if (_touched)
            return;
        Unit* caster = at->GetCaster();
        InstanceScript const* instance = at->GetInstanceScript();
        if (!caster || !caster->IsAlive() || !instance || instance->GetBossState(DATA_TWIN_FANGS) != IN_PROGRESS
            || at->GetTimeSinceCreated() + ExpiryMarginMs < uint32(std::max(at->GetTotalDuration(), 0)))
            return;

        LogAbility(caster, DATA_TWIN_FANGS, SPELL_CAUSTIC_GLOBULE_RUPTURE, nullptr, Trinity::StringFormat("rupture: globule #{} at ({:.1f}, {:.1f}) untouched for {} ms, every player",
            at->GetGUID().GetCounter(), at->GetPositionX(), at->GetPositionY(), at->GetTimeSinceCreated()));
        BotSoakOrders::NoteCastLanded(at, at->GetGUID(), SPELL_CAUSTIC_GLOBULE_FORM, {});
        caster->CastSpell(at->GetPosition(), SPELL_CAUSTIC_GLOBULE_RUPTURE, Triggered());
    }

private:
    bool _touched = false;
};

void AddSC_boss_the_venomous_abyss()
{
    RegisterAreaTriggerAI(at_venomous_abyss_ground);
    RegisterAreaTriggerAI(at_twin_fangs_caustic_globule);
    RegisterTheVenomousAbyssCreatureAI(boss_the_venomous_abyss);
    RegisterTheVenomousAbyssCreatureAI(boss_nekzali_the_soulcoiler);
    RegisterTheVenomousAbyssCreatureAI(npc_venomous_abyss_latent_cultist);
    RegisterTheVenomousAbyssCreatureAI(boss_entombed_sentinel);
    RegisterTheVenomousAbyssCreatureAI(npc_venomous_abyss_restless_amani);
    RegisterTheVenomousAbyssCreatureAI(npc_venomous_abyss_echo_of_jawae);
    RegisterTheVenomousAbyssCreatureAI(npc_venomous_abyss_venom_coagulation);
    RegisterTheVenomousAbyssCreatureAI(boss_lost_explorer);
    RegisterTheVenomousAbyssCreatureAI(npc_lost_explorers_morzahi);
    RegisterTheVenomousAbyssCreatureAI(npc_lost_explorers_hoji);
    RegisterTheVenomousAbyssCreatureAI(npc_lost_explorers_creepy_statue);
    RegisterTheVenomousAbyssCreatureAI(npc_lost_explorers_thrown_object);
    RegisterTheVenomousAbyssCreatureAI(boss_vashnik_the_malignant);
    RegisterTheVenomousAbyssCreatureAI(npc_vashnik_venom);
    RegisterTheVenomousAbyssCreatureAI(boss_sszorak);
    RegisterTheVenomousAbyssCreatureAI(boss_twin_fangs);
    RegisterTheVenomousAbyssCreatureAI(npc_twin_fangs_spawn_of_vexhul);
    RegisterTheVenomousAbyssCreatureAI(boss_coiled_altar);
    RegisterTheVenomousAbyssCreatureAI(npc_venomous_abyss_timed_add);
    RegisterTheVenomousAbyssCreatureAI(boss_ulatek);
    RegisterTheVenomousAbyssCreatureAI(boss_gore_rattle);

    RegisterSpellScript(spell_nekzali_soulcoil_ignition);
    RegisterSpellScript(spell_nekzali_gravebound_advance);
    RegisterSpellScript(spell_nekzali_essence_rend_debuff);
    RegisterSpellScript(spell_nekzali_uncoiling);
    RegisterSpellScript(spell_nekzali_uncoiling_overflow);
    RegisterSpellScript(spell_nekzali_anguished_echo);
    RegisterSpellScript(spell_nekzali_anguished_echoes);
    RegisterSpellScript(spell_nekzali_essence_rend);
    RegisterSpellAndAuraScriptPair(spell_nekzali_essence_rend_link, spell_nekzali_essence_rend_link_aura);
    RegisterSpellScript(spell_malacrass_dreadful_presence);
    RegisterSpellScript(spell_ulatek_necrotic_vapors);
    RegisterSpellScript(spell_gore_rattle_spectral_coil_impact);
    RegisterSpellScript(spell_nekzali_possession_barrage);
    RegisterSpellScript(spell_nekzali_possession_barrage_aura);
    RegisterSpellScript(spell_nekzali_possession_barrage_bolt);
    RegisterSpellScript(spell_nekzali_hollowing_strikes);
    RegisterSpellScript(spell_nekzali_invoke);
    RegisterSpellScript(spell_nekzali_hungering_pyre);
    RegisterSpellScript(spell_sentinels_venom_coagulation);
    RegisterSpellScriptWithArgs((spell_sentinels_apply_debuff<SPELL_BLIGHTED_BLOOD_DEBUFF, SPELL_EFFECT_DUMMY>), "spell_sentinels_blighted_blood");
    RegisterSpellScriptWithArgs((spell_sentinels_apply_debuff<SPELL_UNSTABLE_MIASMA_DEBUFF, SPELL_EFFECT_DUMMY>), "spell_sentinels_unstable_miasma");
    RegisterSpellScriptWithArgs((spell_sentinels_apply_debuff<SPELL_BLOODVENOM_INJECTION_DOT, SPELL_EFFECT_SCHOOL_DAMAGE>), "spell_sentinels_bloodvenom_injection");
    RegisterSpellScript(spell_sentinels_unstable_miasma_debuff);
    RegisterSpellScript(spell_vashnik_dripping_fangs);
    RegisterSpellScriptWithArgs(spell_venomous_abyss_periodic_target_cast<SPELL_MUTILATED_GASH_TICK>, "spell_sszorak_mutilated_gash");
    RegisterSpellScript(spell_twin_fangs_eternal_venom);
    RegisterSpellScript(spell_sszorak_raging_crosswinds);
    RegisterSpellScript(spell_sszorak_venomous_surge);
    RegisterSpellScript(spell_vexhul_caustic_deluge);
    RegisterSpellScriptWithArgs((spell_sentinels_apply_debuff<SPELL_ENVENOMED, SPELL_EFFECT_SCHOOL_DAMAGE, DATA_TWIN_FANGS>), "spell_vexhul_caustic_deluge_tick");
    RegisterSpellScript(spell_vexhul_caustic_deluge_splash);
    RegisterSpellScript(spell_vexhul_caustic_globule_rupture);
    RegisterSpellScript(spell_ithraz_stone_breaker);
    RegisterSpellScript(spell_ithraz_stone_breaker_shatter);
    RegisterSpellScript(spell_ithraz_coiling_ichor);
    RegisterSpellScript(spell_ithraz_ravenous_feast_strike);
    RegisterSpellScript(spell_twin_fangs_submerge);
    RegisterSpellScript(spell_twin_fangs_uncoiled_wrath);
    RegisterSpellScript(spell_deadly_venom_liquid);
    RegisterSpellScript(spell_deadly_venom_liquid_contact);
}
