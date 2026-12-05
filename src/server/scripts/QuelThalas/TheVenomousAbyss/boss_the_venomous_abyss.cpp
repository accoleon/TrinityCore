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

#include "Containers.h"
#include "Creature.h"
#include "GameTime.h"
#include "InstanceScript.h"
#include "Log.h"
#include "Loot.h"
#include "Map.h"
#include "MotionMaster.h"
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
    SPELL_ESSENCE_REND_LINE         = 1287427, // 5 s dummy aura; on expiry 1287434 lands
    SPELL_ESSENCE_REND_DEBUFF       = 1287434, // magic damage over time
    SPELL_RESTLESS_AMANI            = 1295397, // dummy: the Restless Amani rise
    SPELL_RESTLESS_AMANI_SUMMON     = 1290322, // summons 261509 at a dest
    SPELL_GRAVEBOUND_ADVANCE        = 1287533, // the Restless Amani's own aura
    SPELL_POSSESSION_BARRAGE        = 1292036, // dummy, 1 player
    SPELL_POSSESSION_BARRAGE_CAST   = 1284103, // 6 s cast, then 2 s aura ticking every 500 ms
    SPELL_POSSESSION_BARRAGE_BOLT   = 1292034, // the barrage damage at the target
    SPELL_HOLLOWING_STRIKES_PASSIVE = 1284110, // melee proc -> 1284109
    SPELL_HOLLOWING_STRIKES         = 1284109, // tank stacks
    SPELL_RITUAL_OF_AWAKENING       = 1295124, // 1.5 s cast at 50% health
    SPELL_RITUAL_OF_AWAKENING_AURA  = 1289683, // the channel aura while the Echoes live
    SPELL_SOUL_TRANSFER_SUMMON      = 1289902, // summons an Echo of Jawae
    SPELL_TETHER_OF_AWAKENING       = 1289696, // -99% damage taken, a stack per living Echo
    SPELL_SOUL_TRANSFER             = 1292248, // the Echo's 15 s cast
    SPELL_HUNGERING_PYRE            = 1305421, // Nek'zali's Hungering Pyre event
    SPELL_HUNGERING_PYRE_CAST       = 1289855, // the Echo's 7.5 s cast: split damage within 10 yd of a player
    SPELL_HUNGERING_PYRE_MARK       = 1294742, // the Echo's instant mark when the cast begins
    SPELL_SLITHERING_FLAME          = 1294933, // a Hungering Pyre soaked by too few players
    SPELL_UNCOILING_EVENT           = 1290001, // the stage two event
    SPELL_UNCOILING                 = 1290003, // 5 s cast, periodic dummy -> 1292315 every second
    SPELL_UNCOILING_DAMAGE          = 1292315,
    SPELL_INVOKE                    = 1299673, // 5 s cast, Soulcoil Rite when it completes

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
    SPELL_CAUSTIC_DELUGE            = 1289192, // 1 s cast, 5 s aura on the target: a periodic dummy every 500 ms
    SPELL_CAUSTIC_DELUGE_TICK       = 1289237,
    SPELL_CAUSTIC_DELUGE_SPLASH     = 1289994,
    SPELL_ENVENOMED                 = 1310360, // 90 s, stacks: damage taken from Caustic Deluge
    SPELL_ETERNAL_VENOM             = 1290336, // stacks; a periodic dummy -> 1290480 every second
    SPELL_ETERNAL_VENOM_TICK        = 1290480,
    SPELL_VENOMOUS_EMERGENCE        = 1291404, // 3 s cast: Spawn of Vexhul rise
    SPELL_VENOMOUS_EMERGENCE_HIT    = 1308122,
    SPELL_STIR_THE_DEPTHS           = 1290956, // 6 s aura on Vexhul: raid damage (1292806) every 2 s
    SPELL_CONCENTRATED_SPITTLE      = 1295107,
    SPELL_VILE_FLOOD                = 1294293, // 4 s cast, then 14 s of venom in a frontal line
    SPELL_VILE_FLOOD_DAMAGE         = 1294605, // damage over time and slow
    // Ithraz
    SPELL_STONE_BREAKER             = 1288538, // 1.5 s cast: a slam at a point, dummy on the players near it
    SPELL_STONE_BREAKER_DAMAGE      = 1310371,
    SPELL_STONE_BREAKER_VULNERABILITY = 1289092, // 90 s, stacks
    SPELL_COILING_ICHOR             = 1290809, // 3 s cast
    SPELL_COILING_ICHOR_DEBUFF      = 1290814, // 12 s on several players
    SPELL_RAVENOUS_FEAST            = 1290516, // 4.25 s cast, then a 3.5 s aura of strikes
    SPELL_RAVENOUS_FEAST_STRIKE     = 1290654, // dummy at a point: damage 1290662 on the players near it
    SPELL_RAVENOUS_FEAST_DAMAGE     = 1290662,
    SPELL_FEASTED                   = 1310096,
    SPELL_SUBMERGE                  = 1308556,
    SPELL_SANGUINE_STORM            = 1306872, // 18 s aura: globs of gore (1306876)
    SPELL_SANGUINE_STORM_IMPACT     = 1306876,
    // Spawn of Vexhul
    SPELL_CORROSIVE_SPIT            = 1291478, // 5 s cast at a player: a frontal line
    SPELL_CORROSIVE_SPIT_DAMAGE     = 1293295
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
        default: return 0;
    }
}

// One line per boss or add ability: caster, spell, target and the time since the encounter went IN_PROGRESS.
void LogAbility(Unit const* caster, uint32 bossId, uint32 spellId, Unit const* target, std::string_view note = {})
{
    InstanceScript const* instance = caster->GetInstanceScript();
    uint32 const elapsed = instance ? instance->GetData(DATA_ENCOUNTER_ELAPSED + bossId) : 0;
    SpellInfo const* info = sSpellMgr->GetSpellInfo(spellId, DIFFICULTY_NONE);
    TC_LOG_INFO("scripts.venomous_abyss", "The Venomous Abyss: [{} t={:.1f}s] {} ({}) casts {} {} on {}{}{}", DungeonEncounterOf(bossId),
        elapsed / 1000.0f, caster->GetName(), caster->GetEntry(), spellId, info ? info->SpellName->Str[LOCALE_enUS] : "?",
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
    TC_LOG_INFO("scripts.venomous_abyss", "The Venomous Abyss: [{} t={:.1f}s] {}", DungeonEncounterOf(bossId), elapsed / 1000.0f, text);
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

// The living players within `range` of `source` inside the arc (`arc` radians in all) centred on `bearing`.
std::vector<Player*> PlayersInBearing(Unit const* source, float bearing, float range, float arc)
{
    std::vector<Player*> players;
    for (Player* player : LivingPlayers(source))
    {
        float const delta = std::fabs(Position::NormalizeOrientation(source->GetAbsoluteAngle(player) - bearing));
        if (source->GetExactDist2d(player) <= range && std::min(delta, 2.0f * float(M_PI) - delta) <= arc / 2.0f)
            players.push_back(player);
    }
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

    void JustEngagedWith(Unit* who) override
    {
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

    // A wipe resets the whole encounter: the partners still fighting evade with this creature.
    void EnterEvadeMode(EvadeReason why) override
    {
        BossAI::EnterEvadeMode(why);

        for (VenomousAbyssBoss const& boss : VenomousAbyssBosses)
        {
            if (boss.BossId != BossId() || boss.Entry == me->GetEntry())
                continue;

            Creature* partner = instance->GetCreature(boss.Slot);
            if (partner && partner->IsAlive() && partner->IsEngaged() && !partner->IsInEvadeMode() && partner->IsAIEnabled())
                partner->AI()->EnterEvadeMode(why);
        }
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
            current ? current->GetSpellInfo()->Id : 0);
        events.ScheduleEvent(eventId, 500ms);
        return true;
    }
};

// The melee-only bosses (the encounters that have no script of their own yet).
struct boss_the_venomous_abyss : public VenomousAbyssBossAI
{
    boss_the_venomous_abyss(Creature* creature) : VenomousAbyssBossAI(creature) { }
};

// 259927 - Nek'zali the Soulcoiler (DungeonEncounter 3470), Normal abilities.
// Stage One until 50% health; the Intermission (Ritual of Awakening) lasts while an Echo of Jawae lives; Stage Two
// (Uncoiling) until death.
struct boss_nekzali_the_soulcoiler : public VenomousAbyssBossAI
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
        EVENT_ESSENCE_REND_DEBUFF
    };

    static constexpr uint32 EchoCount = 2;

    void Reset() override
    {
        _Reset();
        _stage = STAGE_ONE;
        _ignitionCount = 0;
        _amaniWave = 0;
        _invokeCount = 0;
        _barrageCount = 0;
        _echoes.clear();
        _rended.clear();
        me->SetReactState(REACT_AGGRESSIVE);
        me->SetControlled(false, UNIT_STATE_ROOT);
    }

    void JustEngagedWith(Unit* who) override
    {
        VenomousAbyssBossAI::JustEngagedWith(who);
        me->CastSpell(me, SPELL_HOLLOWING_STRIKES_PASSIVE, Triggered());
        LogStage(STAGE_ONE, me->GetHealthPct());

        events.ScheduleEvent(EVENT_IGNITION_PRECAST, 0ms);
        events.ScheduleEvent(EVENT_ESSENCE_REND, 15s);
        events.ScheduleEvent(EVENT_POSSESSION_BARRAGE, 28s);
        events.ScheduleEvent(EVENT_RESTLESS_AMANI, 40s);
    }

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
        TC_LOG_INFO("scripts.venomous_abyss", "The Venomous Abyss: [3470 t={:.1f}s] {} ({}) stage {} -> {} at {:.1f}% health",
            instance->GetData(DATA_ENCOUNTER_ELAPSED + DATA_NEKZALI) / 1000.0f, me->GetName(), me->GetEntry(),
            _stage == stage ? "pull" : StageName(_stage), StageName(stage), healthPct);
        _stage = stage;
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        if (_stage == STAGE_ONE && me->HealthBelowPctDamaged(50, damage))
        {
            uint64 const floor = me->CountPctFromMaxHealth(50);
            damage = me->GetHealth() > floor ? uint32(me->GetHealth() - floor) : 0;
            StartIntermission(me->GetHealth() > damage ? 100.0f * (me->GetHealth() - damage) / me->GetMaxHealth() : 0.0f);
        }
        else if (_stage == STAGE_INTERMISSION)
            damage = 0; // Tether of Awakening: the Echoes of Jawae protect her until they die
    }

    void StartIntermission(float healthPct)
    {
        LogStage(STAGE_INTERMISSION, healthPct);
        events.Reset();
        _rended.clear();
        me->InterruptNonMeleeSpells(false);
        Cast(SPELL_RITUAL_OF_AWAKENING, me, false);
        events.ScheduleEvent(EVENT_RITUAL_CHANNEL, 1500ms);
        events.ScheduleEvent(EVENT_SOUL_TRANSFER, 11s);
    }

    void StartStageTwo()
    {
        LogStage(STAGE_TWO, me->GetHealthPct());
        events.Reset();
        me->RemoveAurasDueToSpell(SPELL_RITUAL_OF_AWAKENING_AURA);
        me->RemoveAurasDueToSpell(SPELL_TETHER_OF_AWAKENING);
        me->SetControlled(false, UNIT_STATE_ROOT);
        me->SetReactState(REACT_AGGRESSIVE);
        Cast(SPELL_UNCOILING_EVENT, me, true);
        Cast(SPELL_UNCOILING, me, false);
        if (Unit* victim = SelectTarget(SelectTargetMethod::MaxThreat, 0))
            AttackStart(victim);

        _barrageCount = 0;
        _invokeCount = 0;
        events.ScheduleEvent(EVENT_INVOKE, 13s);
        events.ScheduleEvent(EVENT_RESTLESS_AMANI, 25s);
        events.ScheduleEvent(EVENT_POSSESSION_BARRAGE, 45s);
        events.ScheduleEvent(EVENT_ESSENCE_REND, 54500ms);
    }

    void JustSummoned(Creature* summon) override
    {
        BossAI::JustSummoned(summon);
        summon->SetFaction(me->GetFaction());
        if (summon->GetEntry() == NPC_ECHO_OF_JAWAE && _stage == STAGE_INTERMISSION)
        {
            _echoes.push_back(summon->GetGUID());
            if (Aura* tether = me->GetAura(SPELL_TETHER_OF_AWAKENING))
                tether->ModStackAmount(1);
            else
                me->AddAura(SPELL_TETHER_OF_AWAKENING, me);
            TC_LOG_INFO("scripts.venomous_abyss", "The Venomous Abyss: [3470 t={:.1f}s] {} ({}) Echo of Jawae {} joins, Tether of Awakening stacks {}",
                instance->GetData(DATA_ENCOUNTER_ELAPSED + DATA_NEKZALI) / 1000.0f, me->GetName(), me->GetEntry(), summon->GetGUID().ToString(),
                me->GetAuraCount(SPELL_TETHER_OF_AWAKENING));
            // The first Echo begins its Soul Transfer at once, the second 31.5 s later.
            if (_echoes.size() == 1)
                summon->AI()->DoAction(0);
        }
    }

    void SummonedCreatureDies(Creature* summon, Unit* /*killer*/) override
    {
        if (summon->GetEntry() != NPC_ECHO_OF_JAWAE || _stage != STAGE_INTERMISSION)
            return;

        me->RemoveAuraFromStack(SPELL_TETHER_OF_AWAKENING);
        uint32 alive = 0;
        for (ObjectGuid const& guid : _echoes)
            if (Creature* echo = ObjectAccessor::GetCreature(*me, guid); echo && echo->IsAlive())
                ++alive;
        TC_LOG_INFO("scripts.venomous_abyss", "The Venomous Abyss: [3470 t={:.1f}s] Echo of Jawae dies, {} of {} alive",
            instance->GetData(DATA_ENCOUNTER_ELAPSED + DATA_NEKZALI) / 1000.0f, alive, _echoes.size());
        if (!alive && _echoes.size() >= EchoCount)
            StartStageTwo();
    }

    void DoAction(int32 action) override
    {
        // An Echo of Jawae begins its Hungering Pyre.
        if (action == 1)
            Cast(SPELL_HUNGERING_PYRE, me, true);
    }

    // A player Essence Rend hit: its line (1287427) lasts 5 s, then the magic damage over time (1287434) lands.
    void SetGUID(ObjectGuid const& guid, int32 /*id*/) override
    {
        _rended.push_back(guid);
        events.ScheduleEvent(EVENT_ESSENCE_REND_DEBUFF, 5s);
    }

    Position WellPosition() const { return me->GetHomePosition(); }

    void RaiseAmani()
    {
        // Two Restless Amani rise from the sarcophagi on the outer edge of the room, on opposite sides.
        float const angle = frand(0.0f, float(M_PI));
        for (float a : { angle, angle + float(M_PI) })
        {
            Position pos = WellPosition();
            pos.m_positionX += 30.0f * std::cos(a);
            pos.m_positionY += 30.0f * std::sin(a);
            me->UpdateAllowedPositionZ(pos.GetPositionX(), pos.GetPositionY(), pos.m_positionZ);
            CastAt(SPELL_RESTLESS_AMANI_SUMMON, pos, Trinity::StringFormat("wave {} rises", _amaniWave));
        }
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim() && _stage != STAGE_INTERMISSION)
            return;

        events.Update(diff);

        while (uint32 eventId = events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_IGNITION_PRECAST:
                    if (DelayWhileCasting(eventId))
                        break;
                    Cast(SPELL_SOULCOIL_IGNITION_PRECAST, me, false);
                    events.ScheduleEvent(EVENT_IGNITION, 3s);
                    break;
                case EVENT_IGNITION:
                {
                    Cast(SPELL_SOULCOIL_IGNITION, me, true);
                    CastAt(SPELL_SOULCOIL_RITE, me->GetPosition(), "Soulcoil Ignition");
                    // Soulcoil Ignition to Soulcoil Ignition: 74.5 s, then 70.5 s.
                    Milliseconds const next = ++_ignitionCount == 1 ? 74500ms : 70500ms;
                    events.ScheduleEvent(EVENT_IGNITION_PRECAST, next - 3s);
                    break;
                }
                case EVENT_ESSENCE_REND:
                    Cast(SPELL_ESSENCE_REND, me, true);
                    events.ScheduleEvent(EVENT_ESSENCE_REND, _stage == STAGE_TWO ? 80s : 40s);
                    break;
                case EVENT_POSSESSION_BARRAGE:
                    if (DelayWhileCasting(eventId))
                        break;
                    Cast(SPELL_POSSESSION_BARRAGE, me, true);
                    if (_stage == STAGE_TWO)
                        events.ScheduleEvent(EVENT_POSSESSION_BARRAGE, (_barrageCount++ % 2) ? 52s : 28s);
                    else
                        events.ScheduleEvent(EVENT_POSSESSION_BARRAGE, 36s);
                    break;
                case EVENT_RESTLESS_AMANI:
                    Cast(SPELL_RESTLESS_AMANI, me, true);
                    ++_amaniWave;
                    // Three pairs rise 12.7, 13.9 and 15.2 s after Restless Amani.
                    events.ScheduleEvent(EVENT_AMANI_RISE, 12700ms);
                    events.ScheduleEvent(EVENT_AMANI_RISE, 13900ms);
                    events.ScheduleEvent(EVENT_AMANI_RISE, 15200ms);
                    events.ScheduleEvent(EVENT_RESTLESS_AMANI, _stage == STAGE_TWO ? 40s : 71s);
                    break;
                case EVENT_AMANI_RISE:
                    RaiseAmani();
                    break;
                case EVENT_RITUAL_CHANNEL:
                    // She retreats to the Soulcoil Well and channels while the Echoes of Jawae live.
                    me->AttackStop();
                    me->SetReactState(REACT_PASSIVE);
                    me->GetMotionMaster()->Clear();
                    me->GetMotionMaster()->MovePoint(0, WellPosition());
                    me->CastSpell(me, SPELL_RITUAL_OF_AWAKENING_AURA, Triggered());
                    CastAt(SPELL_SOULCOIL_RITE, me->GetPosition(), "Ritual of Awakening");
                    break;
                case EVENT_SOUL_TRANSFER:
                    for (uint32 i = 0; i < EchoCount; ++i)
                    {
                        // The Echoes stand on the floor at the rim of the well, on the side the raid enters from.
                        Position pos = WellPosition();
                        pos.m_positionX -= 14.0f;
                        pos.m_positionY += i ? -8.0f : 8.0f;
                        me->UpdateAllowedPositionZ(pos.GetPositionX(), pos.GetPositionY(), pos.m_positionZ);
                        // 1289902 cast at a dest summons no Echo on this server: the Echo is summoned directly.
                        LogAbility(me, DATA_NEKZALI, SPELL_SOUL_TRANSFER_SUMMON, nullptr, "Echo of Jawae");
                        me->SummonCreature(NPC_ECHO_OF_JAWAE, pos, TEMPSUMMON_MANUAL_DESPAWN);
                    }
                    events.ScheduleEvent(EVENT_SECOND_ECHO, 31500ms);
                    break;
                case EVENT_SECOND_ECHO:
                    if (_echoes.size() >= 2)
                        if (Creature* echo = ObjectAccessor::GetCreature(*me, _echoes[1]); echo && echo->IsAlive())
                            echo->AI()->DoAction(0);
                    break;
                case EVENT_ESSENCE_REND_DEBUFF:
                    for (ObjectGuid const& guid : _rended)
                        if (Unit* target = ObjectAccessor::GetUnit(*me, guid); target && target->IsAlive())
                            Cast(SPELL_ESSENCE_REND_DEBUFF, target, true);
                    _rended.clear();
                    break;
                case EVENT_INVOKE:
                    if (DelayWhileCasting(eventId))
                        break;
                    Cast(SPELL_INVOKE, me->GetVictim(), false);
                    events.ScheduleEvent(EVENT_INVOKE, (_invokeCount++ % 2) ? 32s : 48s);
                    break;
                default:
                    break;
            }
        }
    }

private:
    uint8 _stage = STAGE_ONE;
    uint32 _ignitionCount = 0;
    uint32 _amaniWave = 0;
    uint32 _invokeCount = 0;
    uint32 _barrageCount = 0;
    std::vector<ObjectGuid> _echoes;
    std::vector<ObjectGuid> _rended;
};

// 261509 - Restless Amani: walks to the Soulcoil Well under Gravebound Advance; a spirit that reaches it feeds the
// Soulcoil Rite.
struct npc_venomous_abyss_restless_amani : public ScriptedAI
{
    npc_venomous_abyss_restless_amani(Creature* creature) : ScriptedAI(creature) { }

    void IsSummonedBy(WorldObject* summoner) override
    {
        Creature* boss = summoner->ToCreature();
        _well = boss ? boss->GetHomePosition() : me->GetPosition();
        me->SetReactState(REACT_PASSIVE);
        LogAbility(me, DATA_NEKZALI, SPELL_GRAVEBOUND_ADVANCE, me);
        me->CastSpell(me, SPELL_GRAVEBOUND_ADVANCE, Triggered());
        DoZoneInCombat();
        me->SetWalk(true);
        me->GetMotionMaster()->MovePoint(1, _well);
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type != POINT_MOTION_TYPE || id != 1 || !me->IsAlive())
            return;

        LogAbility(me, DATA_NEKZALI, SPELL_SOULCOIL_RITE, nullptr, "reached the Soulcoil Well");
        me->CastSpell(me->GetPosition(), SPELL_SOULCOIL_RITE, Triggered());
        me->DespawnOrUnsummon(500ms);
    }

    void UpdateAI(uint32 /*diff*/) override { }

private:
    Position _well;
};

// 263050 - Echo of Jawae: Soul Transfer (15 s), then Hungering Pyre on a player.
struct npc_venomous_abyss_echo_of_jawae : public ScriptedAI
{
    npc_venomous_abyss_echo_of_jawae(Creature* creature) : ScriptedAI(creature) { }

    enum Events : uint32
    {
        EVENT_HUNGERING_PYRE = 1
    };

    void IsSummonedBy(WorldObject* summoner) override
    {
        _boss = summoner->GetGUID();
        me->SetReactState(REACT_PASSIVE);
        me->SetControlled(true, UNIT_STATE_ROOT);
        DoZoneInCombat();
    }

    void DoAction(int32 /*action*/) override
    {
        if (_boss.IsEmpty())
            if (TempSummon const* summon = me->ToTempSummon())
                _boss = summon->GetSummonerGUID();
        Unit* boss = ObjectAccessor::GetUnit(*me, _boss);
        LogAbility(me, DATA_NEKZALI, SPELL_SOUL_TRANSFER, boss);
        me->CastSpell(boss ? boss : me, SPELL_SOUL_TRANSFER, CastSpellExtraArgs());
        _events.ScheduleEvent(EVENT_HUNGERING_PYRE, 15s);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);
        if (_events.ExecuteEvent() != EVENT_HUNGERING_PYRE)
            return;

        Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 100.0f, true);
        if (!target)
        {
            std::list<Player*> players;
            me->GetPlayerListInGrid(players, 100.0f);
            if (!players.empty())
                target = Trinity::Containers::SelectRandomContainerElement(players);
        }
        if (Creature* boss = ObjectAccessor::GetCreature(*me, _boss))
            boss->AI()->DoAction(1);
        LogAbility(me, DATA_NEKZALI, SPELL_HUNGERING_PYRE_MARK, target);
        me->CastSpell(target ? target : me, SPELL_HUNGERING_PYRE_MARK, Triggered());
        LogAbility(me, DATA_NEKZALI, SPELL_HUNGERING_PYRE_CAST, target);
        if (target)
            me->CastSpell(target, SPELL_HUNGERING_PYRE_CAST, CastSpellExtraArgs());
    }

private:
    ObjectGuid _boss;
    EventMap _events;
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
// Stage One.
struct boss_lost_explorer : public VenomousAbyssBossAI
{
    boss_lost_explorer(Creature* creature) : VenomousAbyssBossAI(creature) { }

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
        _stage = STAGE_ONE;
        _iceboundCount = 0;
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
                events.ScheduleEvent(EVENT_ICEBOUND_FLAMES, 0ms);
                events.ScheduleEvent(EVENT_BLINK_NOVA, 10s);
                events.ScheduleEvent(EVENT_SHREDDING_SHARDS, 30s);
                break;
            case BOSS_FIRST_MATE_NAMA:
                events.ScheduleEvent(EVENT_SHELL_SPIN, 18s);
                break;
            case BOSS_TRADER_GEBBO:
                events.ScheduleEvent(EVENT_THROW_JUNK, 20s);
                events.ScheduleEvent(EVENT_THROW_JUNK_FISH, 28s);
                break;
            default:
                break;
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
            me->CastSpell(pos, pieceSpell, Triggered());
        }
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
                    events.ScheduleEvent(EVENT_ICEBOUND_FLAMES, _iceboundCount++ == 0 ? 36s : 24s);
                    break;
                case EVENT_BLINK_NOVA:
                    if (DelayWhileCasting(eventId))
                        break;
                    Cast(SPELL_BLINK_NOVA_MARK, me, true);
                    Cast(SPELL_BLINK_NOVA, me, false);
                    events.ScheduleEvent(EVENT_BLINK_NOVA, 31s);
                    break;
                case EVENT_SHREDDING_SHARDS:
                    if (DelayWhileCasting(eventId))
                        break;
                    Cast(SPELL_SHREDDING_SHARDS, me, true);
                    _shardHits = 0;
                    events.ScheduleEvent(EVENT_SHARD_HIT, 500ms);
                    events.ScheduleEvent(EVENT_SHREDDING_SHARDS, 63s);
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
                    events.ScheduleEvent(EVENT_SHELL_SPIN, 15500ms);
                    break;
                case EVENT_THROW_JUNK:
                    if (DelayWhileCasting(eventId))
                        break;
                    Cast(SPELL_THROW_JUNK, me, false);
                    events.ScheduleEvent(EVENT_THROW_JUNK_LANDS, 3s);
                    // Two throws 4 s apart, then the next pair 31 s after the first.
                    events.ScheduleEvent(EVENT_THROW_JUNK, (_junkCount++ % 2) ? 27s : 4s);
                    break;
                case EVENT_THROW_JUNK_LANDS:
                    LandPieces(SPELL_THROW_JUNK_PIECE, 7);
                    break;
                case EVENT_THROW_JUNK_FISH:
                    if (DelayWhileCasting(eventId))
                        break;
                    Cast(SPELL_THROW_JUNK_FISH, me, false);
                    events.ScheduleEvent(EVENT_THROW_JUNK_FISH_LANDS, 3s);
                    events.ScheduleEvent(EVENT_THROW_JUNK_FISH, 62s);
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
        for (uint32 i = 0; i < std::size(entries); ++i)
        {
            float const a = angle + float(i) * float(M_PI) / 2.0f;
            Position pos(me->GetHomePosition().GetPositionX() + 18.0f * std::cos(a), me->GetHomePosition().GetPositionY() + 18.0f * std::sin(a),
                me->GetHomePosition().GetPositionZ());
            me->UpdateAllowedPositionZ(pos.GetPositionX(), pos.GetPositionY(), pos.m_positionZ);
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
                    // Several players other than the tank: two carry each of the pair.
                    std::vector<Player*> players = RandomPlayers(me, 4, me->GetVictim());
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
// Vexhul: Caustic Deluge 10 s, Venomous Emergence 41 s (three Spawn of Vexhul), Stir the Depths 58.5 s, Concentrated
// Spittle once on a tank out of melee range. Ithraz: Stone Breaker 27.5 s, 31 s and 34.5 s, Coiling Ichor 50 s, Ravenous Feast
// 71 s. The twins submerge at 162.5 s (Ithraz showers the platform with venom), Vexhul's Vile Flood and Ithraz's
// Sanguine Storm begin at 168.5 s and two sets run again from 169.5 s.
struct boss_twin_fangs : public VenomousAbyssBossAI
{
    boss_twin_fangs(Creature* creature) : VenomousAbyssBossAI(creature) { }

    enum Events : uint32
    {
        EVENT_SET = 1,
        EVENT_CAUSTIC_DELUGE,
        EVENT_VENOMOUS_EMERGENCE,
        EVENT_EMERGENCE_SPAWN,
        EVENT_STIR_THE_DEPTHS,
        EVENT_SPITTLE_CHECK,
        EVENT_STONE_BREAKER,
        EVENT_STONE_BREAKER_IMPACT,
        EVENT_COILING_ICHOR,
        EVENT_COILING_ICHOR_DEBUFF,
        EVENT_RAVENOUS_FEAST,
        EVENT_RAVENOUS_FEAST_STRIKE,
        EVENT_SUBMERGE,
        EVENT_SUBMERGE_END,
        EVENT_VILE_FLOOD_DAMAGE,
        EVENT_SANGUINE_STORM_IMPACT
    };

    enum Groups : uint32
    {
        GROUP_SET = 1
    };

    bool IsVexhul() const { return me->GetEntry() == BOSS_VEXHUL; }

    void Reset() override
    {
        _Reset();
        _spittleDone = false;
        _floodTicks = 0;
        _stormImpacts = 0;
        _feastStrikes = 0;
        _stoneBreakerTarget = Position();
        RemovePlayerAuras();
    }

    void JustEngagedWith(Unit* who) override
    {
        VenomousAbyssBossAI::JustEngagedWith(who);
        LogStage(me, DATA_TWIN_FANGS, "pull", "Stage One");
        ScheduleSet(0ms, 2);
        events.ScheduleEvent(EVENT_SUBMERGE, 162500ms);
        if (IsVexhul())
            events.ScheduleEvent(EVENT_SPITTLE_CHECK, 1s);
    }

    void ScheduleSet(Milliseconds offset, uint32 setsLeft)
    {
        _setsLeft = setsLeft;
        if (IsVexhul())
        {
            events.ScheduleEvent(EVENT_CAUSTIC_DELUGE, offset + 10s, GROUP_SET);
            events.ScheduleEvent(EVENT_VENOMOUS_EMERGENCE, offset + 41s, GROUP_SET);
            events.ScheduleEvent(EVENT_STIR_THE_DEPTHS, offset + 58500ms, GROUP_SET);
        }
        else
        {
            events.ScheduleEvent(EVENT_STONE_BREAKER, offset + 27500ms, GROUP_SET);
            events.ScheduleEvent(EVENT_STONE_BREAKER, offset + 31s, GROUP_SET);
            events.ScheduleEvent(EVENT_STONE_BREAKER, offset + 34500ms, GROUP_SET);
            events.ScheduleEvent(EVENT_COILING_ICHOR, offset + 50s, GROUP_SET);
            events.ScheduleEvent(EVENT_RAVENOUS_FEAST, offset + 71s, GROUP_SET);
        }
        if (setsLeft > 1)
            events.ScheduleEvent(EVENT_SET, offset + 76s, GROUP_SET);
    }

    void RemovePlayerAuras()
    {
        for (uint32 spellId : { SPELL_ETERNAL_VENOM, SPELL_ENVENOMED, SPELL_STONE_BREAKER_VULNERABILITY, SPELL_FEASTED, SPELL_COILING_ICHOR_DEBUFF,
                 SPELL_VILE_FLOOD_DAMAGE })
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

        events.Update(diff);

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
                    Cast(SPELL_CAUSTIC_DELUGE, TankTarget(), false);
                    break;
                case EVENT_VENOMOUS_EMERGENCE:
                    Cast(SPELL_VENOMOUS_EMERGENCE, me, false);
                    events.ScheduleEvent(EVENT_EMERGENCE_SPAWN, 3s);
                    break;
                case EVENT_EMERGENCE_SPAWN:
                {
                    LogAbility(me, DATA_TWIN_FANGS, SPELL_VENOMOUS_EMERGENCE_HIT, nullptr, "all players");
                    LogAbility(me, DATA_TWIN_FANGS, SPELL_ETERNAL_VENOM, nullptr, "all players");
                    for (Player* player : LivingPlayers(me))
                    {
                        me->CastSpell(player, SPELL_VENOMOUS_EMERGENCE_HIT, Triggered());
                        me->CastSpell(player, SPELL_ETERNAL_VENOM, Triggered());
                    }
                    float const angle = frand(0.0f, 2.0f * float(M_PI));
                    for (uint32 i = 0; i < 3; ++i)
                    {
                        float const a = angle + float(i) * 2.0f * float(M_PI) / 3.0f;
                        Position pos(me->GetPositionX() + 8.0f * std::cos(a), me->GetPositionY() + 8.0f * std::sin(a), me->GetPositionZ());
                        me->UpdateAllowedPositionZ(pos.GetPositionX(), pos.GetPositionY(), pos.m_positionZ);
                        me->SummonCreature(NPC_SPAWN_OF_VEXHUL, pos, TEMPSUMMON_CORPSE_TIMED_DESPAWN, 10s);
                    }
                    break;
                }
                case EVENT_STIR_THE_DEPTHS:
                    Cast(SPELL_STIR_THE_DEPTHS, me, true);
                    break;
                case EVENT_SPITTLE_CHECK:
                {
                    // Concentrated Spittle: the current target is out of melee range, once in the fight.
                    Unit* victim = me->GetVictim();
                    if (victim && !_spittleDone && !me->IsWithinMeleeRange(victim))
                    {
                        _spittleDone = true;
                        Cast(SPELL_CONCENTRATED_SPITTLE, victim, true);
                    }
                    events.Repeat(1s);
                    break;
                }
                // Ithraz
                case EVENT_STONE_BREAKER:
                {
                    Unit* target = TankTarget();
                    if (target)
                        BeginCastAt(SPELL_STONE_BREAKER, target->GetPosition(), 1500ms, EVENT_STONE_BREAKER_IMPACT);
                    break;
                }
                case EVENT_STONE_BREAKER_IMPACT:
                    me->CastSpell(_stoneBreakerTarget, SPELL_STONE_BREAKER, Triggered());
                    break;
                case EVENT_COILING_ICHOR:
                    Cast(SPELL_COILING_ICHOR, nullptr, false);
                    events.ScheduleEvent(EVENT_COILING_ICHOR_DEBUFF, 3s);
                    break;
                case EVENT_COILING_ICHOR_DEBUFF:
                    for (Player* player : RandomPlayers(me, 3))
                        Cast(SPELL_COILING_ICHOR_DEBUFF, player, true);
                    break;
                case EVENT_RAVENOUS_FEAST:
                    Cast(SPELL_RAVENOUS_FEAST, nullptr, false);
                    _feastStrikes = 0;
                    events.ScheduleEvent(EVENT_RAVENOUS_FEAST_STRIKE, 4250ms);
                    break;
                case EVENT_RAVENOUS_FEAST_STRIKE:
                {
                    // The strikes fall within the 3.5 s aura, each at a player.
                    SpellInfo const* feast = sSpellMgr->GetSpellInfo(SPELL_RAVENOUS_FEAST, DIFFICULTY_NONE);
                    uint32 const strikes = feast ? uint32(feast->GetEffect(EFFECT_0).CalcValue()) : 3;
                    for (Player* player : RandomPlayers(me, 1))
                        CastAt(SPELL_RAVENOUS_FEAST_STRIKE, player->GetPosition(), Trinity::StringFormat("strike {}", _feastStrikes + 1));
                    if (++_feastStrikes < strikes)
                        events.ScheduleEvent(EVENT_RAVENOUS_FEAST_STRIKE, 1100ms);
                    break;
                }
                // The submerge and the final abilities
                case EVENT_SUBMERGE:
                {
                    events.CancelEventGroup(GROUP_SET);
                    for (uint32 pending : { EVENT_EMERGENCE_SPAWN, EVENT_STONE_BREAKER_IMPACT, EVENT_COILING_ICHOR_DEBUFF, EVENT_RAVENOUS_FEAST_STRIKE })
                        events.CancelEvent(pending);
                    LogStage(me, DATA_TWIN_FANGS, "Stage One", "Submerge");
                    if (!IsVexhul())
                    {
                        // The venom lands around three players.
                        for (Player* player : RandomPlayers(me, 3))
                            CastAt(SPELL_SUBMERGE, player->GetPosition());
                    }
                    events.ScheduleEvent(EVENT_SUBMERGE_END, 6s);
                    break;
                }
                case EVENT_SUBMERGE_END:
                    LogStage(me, DATA_TWIN_FANGS, "Submerge", "Stage One");
                    if (IsVexhul())
                    {
                        Unit* floodTarget = TankTarget();
                        _floodTarget = floodTarget ? floodTarget->GetGUID() : ObjectGuid::Empty;
                        Cast(SPELL_VILE_FLOOD, floodTarget, false);
                        _floodTicks = 0;
                        _floodHit.clear();
                        events.ScheduleEvent(EVENT_VILE_FLOOD_DAMAGE, 4s);
                    }
                    else
                    {
                        Cast(SPELL_SANGUINE_STORM, me, true);
                        _stormImpacts = 0;
                        events.ScheduleEvent(EVENT_SANGUINE_STORM_IMPACT, 1s);
                    }
                    ScheduleSet(1s, 2);
                    break;
                case EVENT_VILE_FLOOD_DAMAGE:
                {
                    // The torrent runs for 14 s in front of Vexhul; each player in it carries the damage over time.
                    if (_floodTicks == 0)
                    {
                        Unit* target = ObjectAccessor::GetUnit(*me, _floodTarget);
                        _floodBearing = target ? me->GetAbsoluteAngle(target) : me->GetOrientation();
                        me->SetFacingTo(_floodBearing);
                    }
                    std::vector<Player*> const inLine = PlayersInBearing(me, _floodBearing, 45.0f, float(M_PI) / 3.0f);
                    if (_floodTicks == 0)
                        LogEncounter(me, DATA_TWIN_FANGS, Trinity::StringFormat("{} ({}) Vile Flood: {} player(s) in the line, {} alive on the map", me->GetName(),
                            me->GetEntry(), inLine.size(), LivingPlayers(me).size()));
                    for (Player* player : inLine)
                    {
                        CastSpellExtraArgs args(TRIGGERED_FULL_MASK);
                        args.AddSpellMod(SPELLVALUE_DURATION, 1500);
                        if (_floodHit.insert(player->GetGUID()).second)
                            LogAbility(me, DATA_TWIN_FANGS, SPELL_VILE_FLOOD_DAMAGE, player);
                        me->CastSpell(player, SPELL_VILE_FLOOD_DAMAGE, args);
                    }
                    if (++_floodTicks < 14)
                        events.ScheduleEvent(EVENT_VILE_FLOOD_DAMAGE, 1s);
                    break;
                }
                case EVENT_SANGUINE_STORM_IMPACT:
                {
                    for (Player* player : RandomPlayers(me, 1))
                    {
                        Position pos = RandomFloorPoint(me, player->GetPosition(), 0.0f, 5.0f);
                        CastAt(SPELL_SANGUINE_STORM_IMPACT, pos);
                    }
                    if (++_stormImpacts < 18)
                        events.ScheduleEvent(EVENT_SANGUINE_STORM_IMPACT, 1s);
                    break;
                }
                default:
                    break;
            }
        }

        DoMeleeAttackIfReady();
    }

private:
    uint32 _setsLeft = 0;
    uint32 _floodTicks = 0;
    float _floodBearing = 0.0f;
    ObjectGuid _floodTarget;
    bool _spittleDone = false;
    uint32 _stormImpacts = 0;
    uint32 _feastStrikes = 0;
    Position _stoneBreakerTarget;
    std::set<ObjectGuid> _floodHit;
};

// 264023 - Spawn of Vexhul: joins the fight where Venomous Emergence calls it and spits (Corrosive Spit, a 5 s cast) at
// a player every 7 s; the line of toxin that follows hits the players in it.
struct npc_twin_fangs_spawn_of_vexhul : public ScriptedAI
{
    npc_twin_fangs_spawn_of_vexhul(Creature* creature) : ScriptedAI(creature) { }

    enum Events : uint32
    {
        EVENT_SPIT = 1,
        EVENT_SPIT_LINE
    };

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
                    // The players within 3 yd of the line the spawn faced.
                    for (Player* player : LivingPlayers(me))
                    {
                        float const delta = std::fabs(Position::NormalizeOrientation(me->GetAbsoluteAngle(player) - _bearing));
                        float const off = std::min(delta, 2.0f * float(M_PI) - delta);
                        float const dist = me->GetExactDist2d(player);
                        if (off < float(M_PI) / 2.0f && dist * std::sin(off) <= 3.0f && dist <= 60.0f)
                        {
                            LogAbility(me, DATA_TWIN_FANGS, SPELL_CORROSIVE_SPIT_DAMAGE, player);
                            me->CastSpell(player, SPELL_CORROSIVE_SPIT_DAMAGE, Triggered());
                            me->CastSpell(player, SPELL_ETERNAL_VENOM, Triggered());
                        }
                    }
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

// 1285681 - Soulcoil Ignition, 1290003 - Uncoiling: the periodic dummy is the raid damage around the caster.
template <uint32 DamageSpell>
class spell_venomous_abyss_periodic_raid_damage : public AuraScript
{
    void HandlePeriodic(AuraEffect const* /*aurEff*/)
    {
        if (Unit* caster = GetCaster())
            caster->CastSpell(caster->GetPosition(), DamageSpell, Triggered());
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_venomous_abyss_periodic_raid_damage::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 1287426 - Essence Rend: each player hit carries the 5 s line (1287427); 1287427 is a single-target aura, so the boss
// AI lands the damage over time on every hit player when the 5 s are over.
class spell_nekzali_essence_rend : public SpellScript
{
    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        LogAbility(GetCaster(), DATA_NEKZALI, SPELL_ESSENCE_REND_LINE, GetHitUnit());
        GetCaster()->CastSpell(GetHitUnit(), SPELL_ESSENCE_REND_LINE, Triggered());
        if (Creature* boss = GetCaster()->ToCreature())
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
        LogAbility(GetCaster(), DATA_NEKZALI, SPELL_POSSESSION_BARRAGE_CAST, GetHitUnit());
        GetCaster()->CastSpell(GetHitUnit(), SPELL_POSSESSION_BARRAGE_CAST, CastSpellExtraArgs());
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_nekzali_possession_barrage::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 1284103 - Possession Barrage: every 500 ms a barrage (1292034) lands at the target.
class spell_nekzali_possession_barrage_aura : public AuraScript
{
    void HandlePeriodic(AuraEffect const* /*aurEff*/)
    {
        if (Unit* caster = GetCaster())
            caster->CastSpell(GetTarget()->GetPosition(), SPELL_POSSESSION_BARRAGE_BOLT, Triggered());
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_nekzali_possession_barrage_aura::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 1292034 - Possession Barrage (the bolt): the area is the impact point (5 yd), not the 300 yd of the spell radius.
class spell_nekzali_possession_barrage_bolt : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        WorldLocation const* dest = GetExplTargetDest();
        if (!dest)
            return;
        targets.remove_if([dest](WorldObject const* target) { return target->GetExactDist2d(dest) > 5.0f; });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_nekzali_possession_barrage_bolt::FilterTargets, EFFECT_0, TARGET_UNIT_DEST_AREA_ENEMY);
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_nekzali_possession_barrage_bolt::FilterTargets, EFFECT_1, TARGET_UNIT_DEST_AREA_ENEMY);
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
        LogAbility(GetCaster(), DATA_NEKZALI, SPELL_SOULCOIL_RITE, nullptr, "Invoke completes");
        GetCaster()->CastSpell(GetCaster()->GetPosition(), SPELL_SOULCOIL_RITE, Triggered());
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_nekzali_invoke::HandleAfterCast);
    }
};

// 1289855 - Hungering Pyre: the damage is split among the players within 10 yd; fewer than three soakers each take
// Slithering Flame.
class spell_nekzali_hungering_pyre : public SpellScript
{
    void CountTargets(std::list<WorldObject*>& targets)
    {
        _soakers = targets.size();
        TC_LOG_INFO("scripts.venomous_abyss", "The Venomous Abyss: Hungering Pyre soaked by {} player(s)", _soakers);
    }

    void HandleHit(SpellEffIndex /*effIndex*/)
    {
        if (_soakers < 3)
            GetCaster()->CastSpell(GetHitUnit(), SPELL_SLITHERING_FLAME, Triggered());
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_nekzali_hungering_pyre::CountTargets, EFFECT_0, TARGET_UNIT_DEST_AREA_ENEMY);
        OnEffectHitTarget += SpellEffectFn(spell_nekzali_hungering_pyre::HandleHit, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }

    std::size_t _soakers = 0;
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

// 1289192 - Caustic Deluge: every 500 ms Vexhul's toxin damages the target (1289237) and an acid splash (1289994) lands
// within 12 yd of it.
class spell_vexhul_caustic_deluge : public AuraScript
{
    void HandlePeriodic(AuraEffect const* /*aurEff*/)
    {
        Unit* caster = GetCaster();
        if (!caster)
            return;

        caster->CastSpell(GetTarget(), SPELL_CAUSTIC_DELUGE_TICK, Triggered());
        Position const splash = RandomFloorPoint(caster, GetTarget()->GetPosition(), 2.0f, 12.0f);
        LogAbility(caster, DATA_TWIN_FANGS, SPELL_CAUSTIC_DELUGE_SPLASH, nullptr, "acid splash");
        caster->CastSpell(splash, SPELL_CAUSTIC_DELUGE_SPLASH, Triggered());
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_vexhul_caustic_deluge::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 1288538 - Stone Breaker: each player near the slam takes the damage and a stack of the vulnerability.
class spell_ithraz_stone_breaker : public SpellScript
{
    void HandleHit(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        caster->CastSpell(target, SPELL_STONE_BREAKER_DAMAGE, Triggered());
        LogAbility(caster, DATA_TWIN_FANGS, SPELL_STONE_BREAKER_VULNERABILITY, target);
        caster->CastSpell(target, SPELL_STONE_BREAKER_VULNERABILITY, Triggered());
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_ithraz_stone_breaker::HandleHit, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 1290654 - Ravenous Feast strike: each player near the strike takes the damage, loses Eternal Venom stacks and is Feasted.
class spell_ithraz_ravenous_feast_strike : public SpellScript
{
    void HandleHit(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        LogAbility(caster, DATA_TWIN_FANGS, SPELL_RAVENOUS_FEAST_DAMAGE, target);
        caster->CastSpell(target, SPELL_RAVENOUS_FEAST_DAMAGE, Triggered());

        SpellInfo const* feast = sSpellMgr->GetSpellInfo(SPELL_RAVENOUS_FEAST, DIFFICULTY_NONE);
        int32 const consumed = feast ? feast->GetEffect(EFFECT_1).CalcValue() : 1;
        if (Aura* venom = target->GetAura(SPELL_ETERNAL_VENOM))
        {
            LogAbility(caster, DATA_TWIN_FANGS, SPELL_FEASTED, target, Trinity::StringFormat("consumes {} of {} Eternal Venom", consumed, venom->GetStackAmount()));
            venom->ModStackAmount(-consumed);
        }
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_ithraz_ravenous_feast_strike::HandleHit, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

void AddSC_boss_the_venomous_abyss()
{
    RegisterTheVenomousAbyssCreatureAI(boss_the_venomous_abyss);
    RegisterTheVenomousAbyssCreatureAI(boss_nekzali_the_soulcoiler);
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

    RegisterSpellScriptWithArgs(spell_venomous_abyss_periodic_raid_damage<SPELL_SOULCOIL_IGNITION_DAMAGE>, "spell_nekzali_soulcoil_ignition");
    RegisterSpellScriptWithArgs(spell_venomous_abyss_periodic_raid_damage<SPELL_UNCOILING_DAMAGE>, "spell_nekzali_uncoiling");
    RegisterSpellScript(spell_nekzali_essence_rend);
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
    RegisterSpellScriptWithArgs(spell_venomous_abyss_periodic_target_cast<SPELL_ETERNAL_VENOM_TICK>, "spell_twin_fangs_eternal_venom");
    RegisterSpellScript(spell_sszorak_raging_crosswinds);
    RegisterSpellScript(spell_sszorak_venomous_surge);
    RegisterSpellScript(spell_vexhul_caustic_deluge);
    RegisterSpellScriptWithArgs((spell_sentinels_apply_debuff<SPELL_ENVENOMED, SPELL_EFFECT_SCHOOL_DAMAGE, DATA_TWIN_FANGS>), "spell_vexhul_caustic_deluge_tick");
    RegisterSpellScriptWithArgs((spell_sentinels_apply_debuff<SPELL_ETERNAL_VENOM, SPELL_EFFECT_SCHOOL_DAMAGE, DATA_TWIN_FANGS>), "spell_vexhul_caustic_deluge_splash");
    RegisterSpellScript(spell_ithraz_stone_breaker);
    RegisterSpellScript(spell_ithraz_ravenous_feast_strike);
}
