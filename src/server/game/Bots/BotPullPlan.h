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

#ifndef TRINITYCORE_BOT_PULL_PLAN_H
#define TRINITYCORE_BOT_PULL_PLAN_H

#include "BotOrderBoard.h"
#include "Define.h"
#include "ObjectGuid.h"
#include <map>
#include <set>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

/// The pull plan of one party on one boss: written before the pull from the encounter's declared timeline
/// (`ScriptedPullTimeline`) and the encounter policy's rules, then matched against every order the controller's planners
/// issue. One entry per planned boss cast, kick, group cooldown window, external window, Bloodlust/Heroism moment, soak,
/// walk-out, stand assignment and phase target. Times are milliseconds from the pull (`AtMs`) and from the start of the
/// entry's phase (`PhaseMs`).
///
/// The builder and the matcher are pure (no world access): the controller's glue (`BotPullPlanOrders`) reads the world
/// into a `Input` and keeps the `Plan` per party.
namespace BotPullPlan
{
    enum class EntryKind : uint8 { Cast, Kick, GroupCooldown, External, Lust, Soak, WalkOut, Stand, Spread, Stack, Target };
    char const* EntryKindName(EntryKind kind);

    /// The raid's Bloodlust moment, from the pull: the raid finder reference kills of Nek'zali and The Twin Fangs cast it in
    /// the first seconds of the pull (median 4 s, from 2.1 s to 14.9 s).
    constexpr uint32 LustMomentMs = 3000;
    /// The lust entry's window: its member casts it by its moment plus this, else the rotation's own row takes over.
    constexpr uint32 LustWindowMs = 10000;

    enum class Role : uint8 { Tank, Healer, Melee, Ranged };
    char const* RoleName(Role role);

    /// One boss or add cast at a known time: the declared timeline expanded over its phase.
    struct CastDef
    {
        uint8 Phase = 0;
        uint32 Spell = 0;
        uint32 CasterEntry = 0;
        uint32 PhaseMs = 0;             // from the phase's start
        uint32 CastMs = 0;              // its cast time
        bool Interruptible = false;
        bool RaidCooldown = false;      // a `bot_encounter_raid_cooldown` rule's cast
        uint32 WindowFromMs = 0;        // its window from the cast's start
        uint32 WindowToMs = 0;
        bool Soak = false;              // a `bot_encounter_soak` rule's cast
        uint8 Soakers = 0;
        bool WalkOut = false;           // a `bot_encounter_walk_out` rule's cast
        bool SpreadAura = false;        // an aura whose expiry lands an area round its bearer (spread)
        bool StackAura = false;         // a shared area (stack)
        bool Damaging = false;          // the cast deals damage to players (an external window)
    };

    struct PhaseDef
    {
        uint8 Id = 0;
        std::string Name;
        uint32 StartMs = 0;             // from the pull: the projection, or the start seen
        uint32 LengthMs = 0;            // the projected length (the last phase: to the kill)
        bool Seen = false;              // StartMs is the start seen, not a projection
        std::vector<uint32> TargetOrder;
    };

    struct Ability
    {
        uint32 Spell = 0;
        uint32 RecoveryMs = 0;
        uint32 ReadyInMs = 0;           // from the plan's build
    };

    struct MemberDef
    {
        ObjectGuid Guid;
        std::string Name;
        BotPullPlan::Role RoleOf = BotPullPlan::Role::Ranged;
        bool Alive = true;
        uint8 KickRank = 0xFF;          // the interrupt rank (0xFF: no interrupt)
        Ability Kick;
        std::vector<Ability> RaidCooldowns;
        std::vector<Ability> Externals;
        uint32 Lust = 0;                // Bloodlust, Heroism, Time Warp, Fury of the Aspects (0: none; a pet's Primal Rage is not one)
        uint32 LustReadyInMs = 0;       // from the plan's build
        bool Sated = false;             // it carries an exhaustion aura (Sated, Exhaustion, Temporal Displacement, ...)
    };

    struct Input
    {
        ObjectGuid Party;
        uint32 Encounter = 0;
        uint32 Boss = 0;
        uint32 Version = 1;
        std::string Reason;
        uint32 NowMs = 0;               // from the pull (0 before it)
        uint8 Phase = 0;                // the phase the pull is in (0: before the pull)
        std::vector<PhaseDef> Phases;
        std::vector<CastDef> Casts;     // every phase's casts
        std::vector<MemberDef> Members;
        /// A member left out of one kind's assignments until a time from the pull: a refusal.
        struct Exclusion { ObjectGuid Bot; EntryKind Kind = EntryKind::Kick; uint32 UntilMs = 0; };
        std::vector<Exclusion> Excluded;
        bool LustSpent = false;         // the moment has passed (a lust was cast this pull)
        uint32 LustAtMs = LustMomentMs; // the lust's moment, from the pull
    };

    enum class Status : uint8 { Planned, Used, Past };

    struct Entry
    {
        uint32 Id = 0;
        EntryKind Kind = EntryKind::Cast;
        uint8 Phase = 0;
        uint32 Spell = 0;               // the boss cast (a target entry's: none)
        uint32 CasterEntry = 0;
        uint32 AtMs = 0;                // from the pull: the window's start (the cast's start for a cast and a kick)
        uint32 EndMs = 0;
        uint32 PhaseMs = 0;             // AtMs from the phase's start
        ObjectGuid Bot;                 // the member assigned (a soak: the member the circle is expected on; empty: none yet)
        std::string BotName;
        std::vector<ObjectGuid> Bots;   // a soak's soakers, assigned ahead of the cast (`AssignSoak`)
        std::vector<std::string> BotNames;
        bool Assigned = false;          // a soak's or walk-out's members are set and no longer change before the cast
        int32 ShiftMs = 0;              // the move of AtMs from the declared timeline (a cast of the same caster seen late or early)
        uint32 BotSpell = 0;            // its ability (kick, cooldown, external, lust)
        BotPullPlan::Role StandRole = BotPullPlan::Role::Ranged;   // a stand's role
        uint8 Slot = 0;                 // a stand's place among its role, a kick's place in its caster's rotation, a target's rank
        uint8 Of = 0;
        uint32 TargetEntry = 0;         // a target entry's creature
        uint8 Count = 0;                // a soak's planned soakers
        // Filled while the pull runs.
        Status State = Status::Planned;
        uint32 Orders = 0;              // the orders that referred to it
        uint32 SameBot = 0;             // of them, those given to the bot the entry assigned
        int64 FirstOrderMs = -1;        // from the pull
        int64 ActualMs = -1;            // a cast entry: when the cast was seen to start, from the pull
    };

    struct Plan
    {
        ObjectGuid Party;
        uint32 Encounter = 0;
        uint32 Boss = 0;
        uint32 Version = 0;
        std::string Reason;
        uint32 BuiltAtMs = 0;           // from the pull (0: before it)
        uint8 Phase = 0;
        std::vector<PhaseDef> Phases;
        std::vector<Entry> Entries;
        uint32 NextId = 1;
        /// The last seen drift of each (phase, caster entry, cast) from its planned time: a re-plan keeps the later casts
        /// of that caster moved by it.
        std::map<std::tuple<uint8, uint32, uint32>, int32> Shifts;
    };

    /// The time window round a timed entry within which an order (or the cast seen) counts as that entry's.
    constexpr uint32 MatchSlackMs = 10000;

    /// The phase's casts as concrete times from the phase's start, out to \a lengthMs: \a first, then each of
    /// \a repeats in turn, cycled (no repeat: once).
    std::vector<uint32> Expand(uint32 firstMs, std::vector<uint32> const& repeats, uint32 lengthMs);

    /// Build the plan from \a in. Entries before `in.NowMs` are not planned again: \a previous' entries before it are
    /// carried over unchanged (a re-plan keeps what already happened), its later ones are replaced.
    ///
    /// Per cast: one `Cast` entry; an interruptible one a `Kick` (the casters' kick rotation: the ranked kickers in turn,
    /// each only once its interrupt is back); a raid cooldown rule's a `GroupCooldown` window (the healers with a raid
    /// cooldown in turn, each only once it is back); a damaging one an `External` window (the healers with an external in
    /// turn); a soak rule's a `Soak` (its soakers, picked by distance at the cast); a walk-out rule's a `WalkOut` (the
    /// cast's target walks out). Per phase: one `Stand` entry per living member (its role, its place among the role) and
    /// one `Target` entry per creature of the phase's target order. One `Lust` entry at `LustAtMs` from the pull for the member
    /// that casts it (`PickLust`); a lust entry whose member died or refused before its cast is planned again for another.
    /// A dead member and a member excluded from a kind are not assigned.
    Plan Build(Input const& in, Plan const* previous = nullptr);

    /// The member of \a in that casts the raid's Bloodlust or equal at \a atMs (from the pull): living, not excluded from
    /// lust entries, not sated, its spell back by then; a healer first (at the pull the raid is at full health and the healer's
    /// global is free), then a ranged and a melee damage dealer (whose opener is the pull's damage), a tank last; then the
    /// input's order. Null when none can.
    MemberDef const* PickLust(Input const& in, uint32 atMs);

    /// What an issued order is matched by.
    struct OrderRef
    {
        BotOrder::OrderKind Kind = BotOrder::OrderKind::Kick;
        ObjectGuid Bot;
        uint32 Spell = 0;               // the boss cast the order answers (a kick's enemy cast, a cooldown's driver, a soak's or
                                        // walk-out's cast, a spread's aura); 0: none known
        uint32 TargetEntry = 0;         // a target order's creature, a kick's caster
        BotOrder::PositionRole Role = BotOrder::PositionRole::Ranged;
        uint32 AtMs = 0;                // from the pull
        uint8 Phase = 0;
    };

    /// The entry \a order refers to (0: unplanned), its `Orders` counted. A timed entry matches within `MatchSlackMs` of its
    /// window; among several the one with the order's bot, then the nearest in time.
    uint32 Match(Plan& plan, OrderRef const& order);
    /// The same, and whether the entry assigned the order's own bot (\a sameBot).
    uint32 Match(Plan& plan, OrderRef const& order, bool& sameBot);

    /// The boss cast \a spell by \a casterEntry seen starting \a atMs from the pull: the nearest planned `Cast` entry of it
    /// with no cast seen yet within `MatchSlackMs` (none: the earliest such entry before it, up to `LateMatchMs`) takes the
    /// time (its id; 0: none). When the cast is `ShiftMinMs` or more off its entry, the entries of the same caster and cast
    /// still ahead (its cast, kick, window, soak and walk-out entries) move by the difference, and a re-plan keeps the move.
    uint32 NoteCast(Plan& plan, uint32 spell, uint32 casterEntry, uint32 atMs);
    /// A cast this far or more from its planned time moves the caster's later entries of it.
    constexpr uint32 ShiftMinMs = 500;
    /// How late after its planned time a cast still matches its entry.
    constexpr uint32 LateMatchMs = 60000;

    /// Whether \a entry assigns \a bot (its member, or one of a soak's soakers).
    bool Assigns(Entry const& entry, ObjectGuid bot);

    /// The entry of \a kind whose assigned member should carry out an order due \a atMs from the pull: of \a spell when both
    /// name one (0: any), of \a casterEntry when both name one, with a member assigned, within `MatchSlackMs` of its window
    /// (inside the window first, then the nearest). Null when none.
    Entry const* Assignee(Plan const& plan, EntryKind kind, uint32 spell, uint32 casterEntry, uint32 atMs);

    /// One member as the soak assignment sees it ahead of the cast.
    struct SoakMember
    {
        ObjectGuid Guid;
        std::string Name;
        bool Bot = true;
        bool Alive = true;
        bool Tank = false;
        bool Healer = false;
        float X = 0.0f;                 // where it stands now (the projection of its spot at the cast)
        float Y = 0.0f;
        float RunSpeed = 7.0f;
    };

    /// A soak cast projected ahead: the circle's centre at the cast (the member it is expected on, or its caster).
    struct SoakProjection
    {
        ObjectGuid Marked;              // empty: the circle forms round its caster
        float X = 0.0f;
        float Y = 0.0f;
        float Radius = 0.0f;
        uint8 RuleSoakers = 0;
        bool AtCaster = false;
        uint32 LandInMs = 0;            // from now to the cast's landing
    };

    /// Assigns the soak entry \a entryId its members from \a projection: the soak planner's own choice (`BotSoakPlan::PlanSoaks`)
    /// on the members where they stand, as at the cast's first plan. Its marked member becomes the entry's `Bot`, the
    /// soakers its `Bots`. \a freeze marks the assignment final. Returns whether the assignment changed.
    bool AssignSoak(Plan& plan, uint32 entryId, std::vector<SoakMember> const& members, SoakProjection const& projection, bool freeze);

    /// One kicker as the kick assignment sees it ahead of the cast.
    struct KickCandidate
    {
        ObjectGuid Guid;
        std::string Name;
        uint32 Spell = 0;
        uint8 Rank = 0xFF;              // the interrupt rank (lower first)
        uint32 ReadyAtMs = 0;           // from the pull: when its interrupt is back
        uint32 RecoveryMs = 0;
        bool InRange = false;           // its interrupt reaches the caster from where it stands
    };

    /// Assigns the kick entry \a entryId the kicker that will carry it out: its member while that one reaches the caster and
    /// has its interrupt back before the cast's last `KickLeftMs`, else the best-ranked candidate that does, with no other
    /// kick entry of its own closer than its recovery. \a freeze marks the assignment final. Returns whether it changed.
    bool AssignKick(Plan& plan, uint32 entryId, std::vector<KickCandidate> const& candidates, bool freeze);
    /// A kick lands with at least this much of the cast left.
    constexpr uint32 KickLeftMs = 350;

    /// Names \a bot the member of the walk-out entry of \a spell by \a casterEntry nearest \a atMs (its cast's target: the
    /// boss picks it as the cast begins). Returns the entry's id (0: none).
    uint32 AssignWalkOut(Plan& plan, uint32 spell, uint32 casterEntry, uint32 atMs, ObjectGuid bot, std::string const& name);

    /// The plan's entries as one JSON array (the `Group.controller.plan` row).
    std::string EntriesJson(Plan const& plan);
    /// The phases as one JSON array.
    std::string PhasesJson(Plan const& plan);

    /// Whether an order of \a kind is counted by the planned share (kick, group cooldown, external, soak and positions).
    bool CountedKind(BotOrder::OrderKind kind);
}

#endif // TRINITYCORE_BOT_PULL_PLAN_H
