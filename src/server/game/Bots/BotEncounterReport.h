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

#ifndef TRINITY_BOTENCOUNTERREPORT_H
#define TRINITY_BOTENCOUNTERREPORT_H

#include "Define.h"
#include "ObjectGuid.h"
#include <string_view>

class Aura;
class InstanceScript;
class Map;
class Player;
class SpellInfo;
class Spell;
class Unit;
struct BotEncounterBook;
struct DungeonEncounterEntry;

/**
 * BotEncounterReport: per boss encounter pull, every player's damage done, healing done, shield absorbs, damage
 * taken, casts, active time and deaths, per spell, written once at the encounter's end as aggregate rows of the bot
 * event log (`encounter`, `encounter_player`, `encounter_spell`, `encounter_target`, `encounter_death`, `encounter_note`).
 *
 * An encounter opens at InstanceScript::SetBossState(IN_PROGRESS) and closes at FAIL ('wipe'), DONE ('kill'), or
 * when its instance unloads or the server shuts down first ('interrupted'). Its book hangs off the Map
 * (Map::GetEncounterBook): every hook reads that one pointer first, so a hit in a map with no open encounter costs
 * one pointer read and nothing else, and with `Bot.EncounterReport.Enabled` off no book is ever opened.
 *
 * Threading: a book belongs to one map. Every hook is called for a unit of that map from that map's update (map
 * worker thread; one thread updates a map at a time), and SetBossState runs there too, so the book itself needs no
 * lock. The only cross-thread structures are the set of open books (a mutex taken at open and close only) and the
 * event log's queue (one lock per row pushed at close). The shutdown close and the instance-unload close run on the
 * world thread while no map is updating.
 *
 * A pet, guardian or totem's damage, healing and casts are credited to its owning player
 * (Unit::GetCharmerOrOwnerPlayerOrPlayerItself) with `source_entry` = its creature entry.
 *
 * Auras received (`encounter_aura`): per player, spell and source, the applications and the uptime of every positive,
 * non-passive aura another player (or that player's pet, guardian or totem) put on a player, and of the raid-wide haste
 * buffs (Bloodlust and its kind) on every player including the caster; an aura already on a player at the pull counts as
 * one application from the pull. At the pull every player's stats go to an event of type `stats` (Encounter.pull.stats).
 *
 * Self auras (`encounter_aura` rows with `self` = 1): every positive, non-passive aura a player (or its pet, guardian or
 * totem) put on that player, with the applications, the refreshes (the aura already on, its duration or stacks renewed),
 * the uptime and `sources`: per application or refresh, what put it there - `proc:<proc aura>/<trigger>` (the proc aura
 * whose proc applied it, and the event's spell, `swing` for a melee auto attack, or `t<proc type mask>` for an event with
 * no spell), `spell:<id>` (applied while spell <id> was cast or hit), or `none` - as `key=count` pairs separated by `;`.
 */
class TC_GAME_API BotEncounterReport
{
public:
    /// Reads `Bot.EncounterReport.Enabled` (default on). Called from BotMgr::Initialize.
    static void Load();
    static bool IsEnabled();

    /// SetBossState(IN_PROGRESS) of boss \a bossId; \a encounter = its DungeonEncounter row for the map's difficulty
    /// (nullptr: encounter_id 0, named after the boss creature).
    static void Open(InstanceScript* script, Map* map, uint32 bossId, DungeonEncounterEntry const* encounter);
    /// SetBossState(FAIL / DONE) of boss \a bossId: closes the open encounter of that boss with \a result.
    static void Close(Map* map, uint32 bossId, char const* result);
    /// The instance unloads: an open encounter closes as 'interrupted'.
    static void OnMapUnload(Map* map);
    /// The server shuts down (BotMgr::Shutdown, before the bots log out and the event log stops): every open
    /// encounter closes as 'interrupted'.
    static void CloseAll();

    /// A player enters / leaves the map (present_ms).
    static void OnPlayerEnter(BotEncounterBook* book, Player* player);
    static void OnPlayerLeave(BotEncounterBook* book, Player* player);

    /// A script passes a hit on to another unit inside this scope (a shared health pool): Unit::DealDamage counts it
    /// against the receiving unit's health but credits no attacker with it, here, in `Combat.damage.done` or in the
    /// combat metrics - the attacker's own hit on the first unit is already counted.
    class TC_GAME_API ForwardedDamageScope
    {
    public:
        ForwardedDamageScope();
        ~ForwardedDamageScope();
        ForwardedDamageScope(ForwardedDamageScope const&) = delete;
        ForwardedDamageScope& operator=(ForwardedDamageScope const&) = delete;
    };
    /// Spell damage a unit reflected onto its caster is dealt inside this scope: Unit::DealDamage has the caster hit itself, and
    /// the report and `Combat.damage.done` credit the hit to \a reflector. A null \a reflector changes nothing.
    class TC_GAME_API ReflectedDamageScope
    {
    public:
        explicit ReflectedDamageScope(Unit* reflector);
        ~ReflectedDamageScope();
        ReflectedDamageScope(ReflectedDamageScope const&) = delete;
        ReflectedDamageScope& operator=(ReflectedDamageScope const&) = delete;
    private:
        Unit* _outer;
    };
    /// Damage a player deals for a summon of its own that has left the world (its damage over time goes on) is dealt inside this
    /// scope: the report and `Combat.damage.done` name \a summon as the source.
    class TC_GAME_API DepartedSummonScope
    {
    public:
        explicit DepartedSummonScope(ObjectGuid summon);
        ~DepartedSummonScope();
        DepartedSummonScope(DepartedSummonScope const&) = delete;
        DepartedSummonScope& operator=(DepartedSummonScope const&) = delete;
    private:
        ObjectGuid _outer;
    };
    /// The departed summon this thread's damage is dealt for, empty for none.
    static ObjectGuid const& DepartedSummon();
    /// The unit whose reflection makes \a attacker hit itself (\a victim is \a attacker), null for any other hit.
    static Unit* ReflectorOf(Unit const* attacker, Unit const* victim);

    /// Aura::TriggerProcOnEvent (\a procAura procs on an event of \a triggerSpell, 0 for none, with \a typeMask) or
    /// Spell::_cast / Spell::handle_delayed (\a spell, procAura 0): what a self aura applied or refreshed inside this scope
    /// counts as its source. Scopes nest; the innermost one that is not the aura's own spell is the source.
    class TC_GAME_API SourceScope
    {
    public:
        SourceScope(uint32 spell, uint32 procAura, uint32 typeMask);
        ~SourceScope();
        SourceScope(SourceScope const&) = delete;
        SourceScope& operator=(SourceScope const&) = delete;
    };

    /// Whether this thread is inside a ForwardedDamageScope.
    static bool IsForwardingDamage();

    /// Unit::DealDamage: one hit, before the victim's health moves. \a health = the victim's health before the hit,
    /// \a applied = the damage the hit applies (`damageTaken`), \a killed = it is the killing blow, \a absorbed = the part
    /// the victim's shields ate.
    static void OnDamage(BotEncounterBook* book, Unit* attacker, Unit* victim, uint32 health, uint32 applied, bool killed,
        uint32 absorbed, SpellInfo const* spell, bool crit);
    /// Unit::DealHeal: \a heal after heal absorbs, \a gain = the effective part.
    static void OnHeal(BotEncounterBook* book, Unit* healer, Unit* target, uint32 heal, uint32 gain, SpellInfo const* spell,
        bool crit);
    /// An absorb aura of \a casterGuid (spell \a absorbSpell) ate \a amount of damage on \a victim.
    static void OnAbsorb(BotEncounterBook* book, Unit* victim, ObjectGuid casterGuid, uint32 absorbSpell, uint32 amount);
    /// Spell::_cast succeeded for a non-triggered spell of \a caster.
    static void OnCast(BotEncounterBook* book, Unit* caster, Spell const* spell);
    /// Unit::_ApplyAura on a player: \a aura (of \a caster, nullptr when not in the world) starts its uptime when it is one
    /// the encounter records (see the class comment).
    static void OnAuraApply(BotEncounterBook* book, Player* target, Aura const* aura, Unit* caster);
    /// Aura::TryRefreshStackOrCreate found \a aura already on \a target and renewed its duration or stacks.
    static void OnAuraRefresh(BotEncounterBook* book, Player* target, Aura const* aura);
    /// Unit::_UnapplyAura on a player: the uptime of \a aura ends.
    static void OnAuraRemove(BotEncounterBook* book, Player* target, Aura const* aura);
    /// Unit::Kill of a player.
    static void OnPlayerDeath(BotEncounterBook* book, Player* victim, Unit* attacker);

    /// A line of the encounter's own (a stage change and its energy, the source of a boss mechanic, an add that reached
    /// its goal, a dispel against an expiry): an `encounter_note` row (time since the pull, \a key, \a value, \a text)
    /// of the encounter open on \a map, written at its close. A boss script calls it beside its own log line; no open
    /// encounter on the map: nothing.
    static void Note(Map* map, std::string_view key, double value, std::string_view text = {});
    /// The rotation's group cooldown or external row cast \a spell: whether an order of the instance controller asked
    /// for it (Combat.heal.cooldown_used `how`), on the last cast of that spell by \a caster in the open encounter.
    static void NoteHealCooldownOrder(Map* map, Player* caster, uint32 spell, uint64 orderId, bool ordered);
};

#endif
