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
 * You should have received a copy of the GNU General Public License along with
 * this program. If not, see <http://www.gnu.org/licenses/>.
 */

#ifndef TRINITYCORE_BOT_COMBAT_METRICS_H
#define TRINITYCORE_BOT_COMBAT_METRICS_H

#include "Define.h"
#include "ObjectGuid.h"
#include <map>
#include <set>
#include <mutex>
#include <string>

class Group;
class Player;
class SpellInfo;
class Unit;

/// The dungeon run's damage and threat account.
///
/// The ordinary log cannot see the fight: it has **no damage line at all** and its
/// threat lines give a *ratio* (`its threat 2687.7 is 51% of 'Trailbot's 5253.0`)
/// plus the holder's name, never an absolute total. The proxies left - the ceiling
/// holds, who holds aggro, the deaths - cannot separate a tank's layered mitigation
/// from a flat rotation. This logger can, and it is deliberately one gated manager
/// instead of a line per subsystem:
///
///   * **damage dealt and taken per bot**, attributed through the core's own
///     damage funnel (`Unit::DealDamage`, the one place every hit passes), so a
///     hit is the number the server applied and not a cast count - split per
///     counterpart unit, because the party's damage split over the fight's
///     victims is what tells layered mitigation from a flat rotation;
///   * **threat totals per enemy at a fixed interval** (15 s) during a run:
///     every enemy the party has engaged, holding each member's total and the
///     enemy's own current victim - the absolute numbers the ratio lines never
///     print;
///   * **one per-run summary** at the run's own end (`BotInstanceController::EndRun`,
///     the boundary the run already has), carrying each bot's dealt/taken, the
///     party's deaths and the run's kills.
///
/// Every line it writes carries the bot's name, its guid and the strategy it is
/// playing (`BotRotationMgr::GetStrategyName`, the same resolution the
/// `[native]` tag of the run's own lines comes from), so an A/B
/// can group a run by arm without a second lookup of its own.
///
/// Gated on `Bot.Debug.CombatMetrics` (default **off**): with the key off the
/// manager writes nothing at all and every call site of the damage funnel
/// returns on one bool read - no per-hit work, no lines.
class TC_GAME_API BotCombatMetrics
{
public:
    static BotCombatMetrics* instance();

    BotCombatMetrics(BotCombatMetrics const&) = delete;
    BotCombatMetrics(BotCombatMetrics&&) = delete;
    BotCombatMetrics& operator=(BotCombatMetrics const&) = delete;
    BotCombatMetrics& operator=(BotCombatMetrics&&) = delete;

    /// Resolve `Bot.Debug.CombatMetrics` (called once from `BotMgr::Initialize`).
    void Load();

    /// The gate every call site reads first. One bool: with the key off a hit
    /// costs nothing but this, and nothing is ever written. Every public entry
    /// point of this manager checks it itself as well, so the invariant does not
    /// depend on a call site remembering - `UpdateRun` (which emits the threat
    /// blocks) is the one that made that a measured requirement, not a rule of
    /// thumb.
    bool IsEnabled() const { return _enabled; }

    /// `Bot.Debug.Empower` (default off), resolved once in `Load`: gates the
    /// `empower-payload:` lines of the Evoker empower scripts.
    /// Key off = one bool read per cast, nothing written.
    bool IsEmpowerDebug() const { return _empowerDebug; }

    /// `Bot.Debug.SpellHits` gate (default off): one bool read per spell hit.
    bool IsSpellHitsEnabled() const { return _spellHitsDebug; }

    /// One line per spell damage / heal done by a player (`spellhit: ...`).
    /// \a type is "dmg", "heal" or "periodic".
    void OnSpellHit(Unit* caster, Unit* victim, uint32 spellId, uint32 amount, uint32 absorbed,
        uint32 resisted, uint32 blocked, bool crit, char const* type);

    /// One line per spell energize of a bot's power and per power cost a bot's cast pays (`energize` / `spend`) while
    /// Bot.Debug.SpellHits is on, and per energize of a healer's mana in a dungeon always: the spell, the power type, the amount asked for, the change and the power after it.
    void OnPowerChange(Unit* caster, Unit* victim, uint32 spellId, int32 powerType, int32 amount, int32 change, char const* kind);

    /// One hit of the server's damage funnel. Called for *every* damage event,
    /// so the first thing it does is the gate above, the second is one map
    /// lookup per side, and a hit without a bot on either side returns there.
    ///
    /// \a damage is the damage the hit really applied: the caller passes the
    /// victim's remaining health for a killing blow (what the core's own
    /// `TotalDamageTaken` criteria credits) and the applied damage otherwise.
    void OnDamage(Unit* attacker, Unit* victim, uint32 damage, DamageEffectType damagetype, SpellInfo const* spell);

    /// The per-tick book-keeping of the run \a bot is in, called from
    /// `BotInstanceController::UpdateBot` (so it is only ever ticked for a bot inside a
    /// dungeon run this framework drives): membership, the strategy each member
    /// is playing, per-bot deaths, and the fixed-interval threat block.
    void UpdateRun(Player* bot);

    /// The bot's entry in BotMgr::LogoutBot's teardown list: its run membership (`_botRun`). Its
    /// totals stay in the run's book (`RunMetrics::Bots`) for the run's summary; a relog registers it again.
    void StopBot(ObjectGuid guid);
    /// How many teardown-tagged members still hold \a guid (`_botRun`); \a kept receives the
    /// kept-tagged ones (none). Under `_mutex`.
    std::size_t CountBotState(ObjectGuid guid, std::size_t& kept) const;

    /// The run's own end (`BotInstanceController::EndRun`): write the summary and drop
    /// the run's book. \a pulls/\a kills/\a deaths/\a seconds are the run's own
    /// counters, passed in rather than counted a second time.
    void EndRun(ObjectGuid group, uint32 mapId, uint32 dungeonId, uint32 pulls, uint32 kills,
        uint32 deaths, uint32 seconds, std::string const& why);

private:
    BotCombatMetrics() = default;
    ~BotCombatMetrics() = default;

    /// One counter of one direction: the damage and how many hits made it.
    struct Counter
    {
        uint32 Damage = 0;
        uint32 Hits = 0;
    };

    /// A unit the run's book has seen, by guid (a name is only readable while
    /// the unit exists, so the first sighting is kept).
    struct NamedUnit
    {
        std::string Name;
        uint32 Entry = 0;
    };

    /// One party member's account in one run.
    struct BotTotals
    {
        std::string Name;
        /// The strategy the bot was playing at its last tick (kept so the
        /// summary can name it even for a bot that has since logged out).
        std::string Strategy;
        Counter Dealt;
        Counter Taken;
        // bot-state: owner BotTotals
        std::map<ObjectGuid, Counter> DealtTo;   // victim guid  -> dealt
        // bot-state: owner BotTotals
        std::map<ObjectGuid, Counter> TakenFrom; // attacker guid -> taken
        bool Alive = true;
        uint32 Deaths = 0;
    };

    /// One run's book, keyed by its group (the same key `BotInstanceController` keys its runs by).
    struct RunMetrics
    {
        uint32 MapId = 0;
        std::map<ObjectGuid, BotTotals> Bots;   // bot-state: owner RunMetrics
        std::map<ObjectGuid, NamedUnit> Units;   // bot-state: owner RunMetrics
        uint32 NextThreatMs = 0;
        /// An open taunt window per (member, enemy) - the member's taunt aura
        /// (`SPELL_AURA_MOD_TAUNT`) is on the enemy - with the reads it opened on.
        struct TauntWindow
        {
            uint32 StartMs = 0;
            float StartThreat = 0.0f;
            uint32 StartDealt = 0;
            int32 Pct = 0;
        };
        std::map<std::pair<ObjectGuid, ObjectGuid>, TauntWindow> TauntWindows;   // bot-state: owner RunMetrics
        /// (member, enemy) pairs where the member's taunt aura was on the enemy at some tick.
        std::set<std::pair<ObjectGuid, ObjectGuid>> Taunted;   // bot-state: owner RunMetrics
    };

    /// The bot's own guid when \a unit is a bot of a run this manager is
    /// tracking, `ObjectGuid::Empty` for anything else (a creature, a pet, a
    /// human, a bot outside a run). Registers a bot whose run began on this very
    /// tick, so a pull's opening hit is not lost to tick order.
    ObjectGuid TrackedBot(Unit* unit);

    /// Put \a bot in \a group's book (name + strategy).
    void Register(Player* bot, ObjectGuid group);

    /// \a botGuid's run, or nullptr when it has none.
    RunMetrics* RunOf(ObjectGuid botGuid);

    /// Remember the name/entry of \a guid (from \a unit, when it is still
    /// readable) and return it.
    NamedUnit const& UnitName(RunMetrics& run, ObjectGuid guid, Unit* unit);

    /// The name/entry already recorded for \a guid, "?" when unknown.
    NamedUnit const& Named(RunMetrics& run, ObjectGuid guid);

    /// The fixed-interval threat block: every enemy the party has engaged, with
    /// each member's absolute threat on it and the enemy's own current victim.
    void EmitThreat(Group* group, RunMetrics& run);

    /// Open and close \a bot's taunt windows - one `combatmetrics taunt:` line per
    /// window with the bot's threat and damage on the enemy across it.
    void TrackTaunts(Player* bot, RunMetrics& run);

    /// One bot's per-counterpart split, in damage order, bounded.
    void PrintSplit(RunMetrics& run, char const* direction, std::string const& bot,
        std::string const& strategy, std::map<ObjectGuid, Counter> const& split);

    bool _enabled = false;
    bool _empowerDebug = false;
    bool _spellHitsDebug = false;
    /// OnDamage (Unit::DealDamage), UpdateRun (BotInstanceController::UpdateBot) and EndRun (BotInstanceController) run on
    /// map worker threads (EndRun also on the world thread, at a logout or a map unload); this guards `_runs`/`_botRun` and everything a RunMetrics& points into.
    /// Never held while calling into BotInstanceController (it is taken *after* the run's BotInstanceController lock).
    mutable std::recursive_mutex _mutex;
    // bot-state: lock _mutex
    std::map<ObjectGuid, RunMetrics> _runs;   // group guid -> the run's book
    // bot-state: teardown BotCombatMetrics::StopBot
    std::map<ObjectGuid, ObjectGuid> _botRun; // bot guid   -> its run's group guid
};

#define sBotCombatMetrics BotCombatMetrics::instance()

#endif // TRINITYCORE_BOT_COMBAT_METRICS_H
