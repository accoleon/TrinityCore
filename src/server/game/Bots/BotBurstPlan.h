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

#ifndef TRINITYCORE_BOT_BURST_PLAN_H
#define TRINITYCORE_BOT_BURST_PLAN_H

#include "Define.h"
#include <map>
#include <optional>
#include <set>
#include <string>
#include <vector>

/// The two plans of a dungeon route: its burst plan (`bot_dungeon_burst`), the moments of a key at which the party presses its major
/// cooldowns, damage potions, on-use trinkets and raid haste together, and its guard plan (`bot_dungeon_guard`), the moments of each
/// member's defensives, externals, healing cooldowns, health potions and healthstones. Both are windows with steps, and one engine plays them.
///
/// A window hangs on an anchor of the party's own run, the stand of the gather that holds a route pull or a boss's first blow, and never on
/// the clock of the key it was read from. `Advance` says which windows open now. What a member's next window needs is kept for it (`Keeps`).
/// A step waits for the member's step before it and is given up a bounded time after it was due (`Next`).
///
/// Plain numbers in, no world read: `BotBurstOrders` fills them, tests/game/BotBurstPlan.cpp checks them.
namespace BotBurstPlan
{
    enum class Kind : uint8 { Burst = 0, Guard = 1 };
    constexpr std::size_t KINDS = 2;
    TC_GAME_API char const* KindName(Kind kind);

    /// `bot_dungeon_burst.anchor` and `.action` (`bot_dungeon_guard.action` 1 and 2 are the last two).
    enum class Anchor : uint8 { Stand = 0, Boss = 1 };
    enum class Action : uint8 { Spell = 0, DamagePotion = 1, Trinket = 2, RaidHaste = 3, HealthPotion = 4, Healthstone = 5 };
    TC_GAME_API char const* AnchorName(Anchor anchor);
    TC_GAME_API char const* ActionName(Action action);

    struct Config
    {
        uint32 TryMs = 8000;            // a step is tried this long after it was due
        uint32 AfterMs = 3000;          // and at least this long after the step it waited for
        uint32 EarlyMs = 5000;          // a press this close before its step is the step's
        uint32 PrepareMs = 2000;        // what a step costs is not spent on anything else from this long before it is due
        uint32 GapMs = 6000;            // no creature fights the party this long: the fight is over
        uint32 SoonMs = 1500;           // a spell that is back this soon keeps its place before the member's next one
        uint32 MergeMs = 15000;         // two stands' windows closer than this are one stand of the party
        uint32 EarlyOpenMs = 15000;     // a window opened before its anchor waits this long out of combat past the anchor's projected time for it
        double LateSec = 4.0;           // a cooldown that is back this long after its step is due is back in time: the step is tried longer
    };

    /// One press of one member.
    struct Step
    {
        uint32 Spec = 0;
        uint32 Number = 0;              // its place in the window
        Action What = Action::Spell;
        uint32 Spell = 0;               // of a `Spell` step
        uint32 OffsetMs = 0;            // from the window's start
        uint32 TargetSpec = 0;          // the member it is cast on; 0: the presser itself, or no target
    };

    struct Window
    {
        uint32 Number = 0;              // its place in the key
        Anchor At = Anchor::Stand;
        uint32 AnchorId = 0;            // a route pull, or a boss's entry
        int32 AnchorMs = 0;             // the window starts this long after its anchor (negative: before it)
        std::vector<Step> Steps;        // in the order of their number
    };

    /// The windows of one route in the order of the key.
    struct Plan
    {
        std::vector<Window> Windows;

        /// Whether a member presses \a what in any window.
        bool HasAction(Action what) const;
    };

    enum class Phase : uint8
    {
        Ahead,      // its anchor has not happened
        Anchored,   // it starts `AnchorMs` after the anchor that happened
        Open,       // its orders are out
        Over        // it was played, or its place in the key is behind the party
    };

    /// Where the party is in one window.
    struct Progress
    {
        Phase At = Phase::Ahead;
        uint32 AnchoredMs = 0;
        uint32 StartMs = 0;
        bool Again = false;             // it was lost to a wipe: the next stand opens it, whichever that is
        bool Early = false;             // it opened before its anchor, which has not happened yet
        uint32 Openings = 0;
    };

    /// What the party does now. Times are `getMSTime()`.
    struct Facts
    {
        uint32 NowMs = 0;
        bool Fighting = false;          // a creature fights the party, or did less than `Config::GapMs` ago
        bool Wiped = false;             // the party has just wiped
        std::map<uint32, uint32> Stands;    // the route pulls that fight at a stand -> since when
        std::map<uint32, uint32> Parts;     // the route pulls that are away or dead while the rest of their gather stands -> since when
        std::map<uint32, uint32> Bosses;    // the bosses that fight the party -> their first blow
        std::set<uint32> Killed;            // the bosses killed so far
        std::map<std::size_t, uint32> Coming;   // the windows (by index) that start before their anchor, open or not -> its projected time
    };

    /// What fights the party, as the route's pulls.
    struct Standing
    {
        std::set<uint32> Fighting;      // the route pulls with a creature in the fight
        std::set<uint32> Gather;        // the route pulls of the guide's gathers those belong to
        bool Held = false;              // the tank holds the gather's stand
        bool Stands = false;            // what fights stands with the tank
        bool Summoner = false;          // the damage dealers strike the summoner of the fight, however much of the gather is on its way
        uint32 RestMs = 0;              // since when the party waits for the rest of the gather, as a duration (0: it does not)
        uint32 RestMaxMs = 0;           // and how long it does at most
    };

    /// The route pulls that stand. The stand of a part of a gather is that of its whole, once the party waits no more for the rest: the
    /// pull a window hangs on may be the part still away, or dead. The dealers' turn to a summoner is the stand's moment too: the burst of the
    /// logged parties goes on it.
    TC_GAME_API std::set<uint32> StandingPulls(Standing const& standing);

    /// `Reached` and `Moved`: the anchor of a window opened before it has happened, or its projected time is another; the window starts by it.
    enum class Event : uint8 { Opened, Passed, FightOver, BossDead, Again, Reached, Moved };
    TC_GAME_API char const* EventName(Event event);

    struct Change
    {
        std::size_t Window = 0;         // its index in the plan
        Event What = Event::Opened;
    };

    /// The first of a gather's windows opens at the stand of a part of it; a window that hangs on another pull of the gather waits for that
    /// pull, and is passed when that pull stood along with the first.
    /// Moves \a progress (one entry a window) on to \a facts and returns what changed, in the order of the key.
    TC_GAME_API std::vector<Change> Advance(Plan const& plan, std::vector<Progress>& progress, Facts const& facts, Config const& config);

    /// Whether a press due since \a lateMs breaks the member's own cast that runs \a castLeftMs more: it does once waiting for the cast's end
    /// would take the press \a boundMs past its moment, and never a cast that \a saves a member or stops an enemy's.
    TC_GAME_API bool BreaksCast(uint32 lateMs, uint32 castLeftMs, bool saves, uint32 boundMs = 1500);

    /// What a guard step is for: itself, one other member, or the party.
    enum class Cover : uint8 { Self, Member, Party };
    TC_GAME_API char const* CoverName(Cover cover);

    /// A member that may take a guard step over from one that cannot.
    struct StandIn
    {
        bool Able = false;              // alive, a bot, and not the member the step covers
        uint32 ReadyInMs = 0;           // of its best spell of the same kind
        bool Kept = false;              // its own plan needs that spell later
        uint32 RecoveryMs = 0;
    };
    /// The member of \a others that takes the step within \a leftMs: a free spell before a kept one, then the shortest recovery; nothing for
    /// a step that covers its presser alone, or with nobody able.
    TC_GAME_API std::optional<std::size_t> StandInOf(Cover cover, std::vector<StandIn> const& others, uint32 leftMs);

    /// How one of a member's cooldowns stands.
    struct Cooldown
    {
        double Sec = 0.0;               // from a use until it is back (one charge's)
        uint32 Charges = 1;             // the uses it holds when full
        uint32 Ready = 0;               // the uses it has now
        double NextSec = 0.0;           // until the next use is back (0: full)
    };

    /// \a cooldown as it stood before the use that was just made.
    TC_GAME_API Cooldown BeforeUse(Cooldown cooldown);

    /// Whether a use now leaves \a cooldown with a use ready in \a inSec.
    TC_GAME_API bool BackAfterUse(Cooldown const& cooldown, double inSec, Config const& config);

    /// The seconds until \a window starts, no sooner than now: from its anchor when that has happened, else from \a anchorInSec, the projected
    /// time of it (negative: not known, which counts as now).
    TC_GAME_API double StartsInSec(Window const& window, Progress const& progress, double anchorInSec, uint32 nowMs);

    /// Whether a use of \a what now would leave the member without it for its next window: \a startsInSec from now (`StartsInSec`).
    TC_GAME_API bool Keeps(Step const& step, double startsInSec, Cooldown const& cooldown, Config const& config);

    /// One of a member's open steps, in the order of their moments.
    struct Pending
    {
        uint64 Id = 0;
        Action What = Action::Spell;
        uint32 Spell = 0;
        uint32 FireAtMs = 0;
        uint32 DeadlineMs = 0;
        uint32 ReadyInMs = 0;           // until its cooldown is back
    };

    /// The steps of \a pending tried now, in order. A spell waits for the spells before it; a potion and a trinket for them too, but
    /// nothing waits for a potion, a trinket or the raid haste, which cost no global cooldown, nor for a spell that is on cooldown.
    TC_GAME_API std::vector<Pending const*> Due(std::vector<Pending> const& pending, uint32 nowMs, Config const& config);

    /// The end of a step's tries: a bounded time after it was due, and after the end of the step before it (\a freeMs, 0: it waited for none).
    TC_GAME_API uint32 DeadlineOf(uint32 fireAtMs, uint32 freeMs, Config const& config);
}

#endif // TRINITYCORE_BOT_BURST_PLAN_H
