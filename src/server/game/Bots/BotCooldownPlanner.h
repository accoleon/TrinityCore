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

#ifndef TRINITYCORE_BOT_COOLDOWN_PLANNER_H
#define TRINITYCORE_BOT_COOLDOWN_PLANNER_H

#include "BotOrderBoard.h"
#include "Define.h"
#include "ObjectGuid.h"
#include <optional>
#include <string>
#include <utility>
#include <vector>

/// The group cooldown lane of the instance's order board (`BotOrder::Board`): which member spends its group cooldown (Tranquility, Aura Mastery, Power
/// Word: Barrier, Revival, Rallying Cry, ...) on which damage window of its party.
///
/// A window is either an encounter's raid damage event (`bot_encounter_raid_cooldown`: a boss cast plus the rule's
/// from/to offsets) or the timeline's group-deadly window (at least `Bot.Timeline.GroupCooldownMembers` members projected
/// deadly). Each window gets one order; a refused, expired or cancelled order is given to the next candidate while the
/// window is open (a fired one has spent its cooldown and serves the window, landed or missed). The states and the wrapping clock are the board's (`BotOrder::OrderState`, `After`, `Diff`).
///
/// Nothing here reads the world: the instance controller builds a `Snapshot` on the instance map's worker, the planner
/// is a function of it and the board, the executor (each bot's tick) acknowledges and the rotation's group cooldown row
/// fires, and the aura and heal hooks report the outcome. Times are `GameTime::GetGameTimeMS()` milliseconds (the clock
/// the boss casts of the raid cooldown rules are stamped with).
namespace BotCooldownPlan
{
    using BotOrder::After;
    using BotOrder::Change;
    using BotOrder::Diff;
    using BotOrder::IsFailed;
    using BotOrder::IsOpen;
    using BotOrder::IsUnfired;
    using BotOrder::Order;
    using BotOrder::OrderKind;
    using BotOrder::OrderState;
    using BotOrder::Reason;
    using BotOrder::ReasonName;
    using BotOrder::WindowKind;

    /// One damage window of a party, open now.
    struct Window
    {
        uint64 Key = 0;                 // stable while the window is open: the boss cast's time and spell, or the deadly start
        ObjectGuid Party;
        WindowKind Kind = WindowKind::RaidCooldown;
        uint32 DriverSpell = 0;         // the boss cast of a raid cooldown window (0: group deadly)
        uint32 StartMs = 0;
        uint32 EndMs = 0;               // a group-deadly window: the last time the count was reached plus the hold
        bool Strike = false;            // a hit on the whole party (`PartyStrike`): it is answered before a projection, out of the reserve too
        float MagicShare = 1.0f;        // the share of its damage that is not physical (1: not known)
        bool Overwhelmed = false;       // the party dies through the group cooldown it has: a further one answers the window
        ObjectGuid Planned;             // the healer the pull plan assigned to it (`BotPullPlan`): the first choice when it can act
        bool Uneven = false;            // members die beside others well above them: a cooldown that evens their health goes first
        bool Marked = false;            // a hit on one member that kills it (`SavesMarked`): only the cooldowns of `Savers` answer it, one held for a
                                        // later window too
        std::vector<std::pair<ObjectGuid, uint32>> Savers;  // `Marked`: the members whose cooldown the marked one outlives the hit under, and that spell
    };

    /// One group cooldown a member's rotation casts from a row gated by `group_cooldown_claimed`.
    struct Cooldown
    {
        uint32 Spell = 0;
        uint32 ReadyInMs = 0;           // 0: ready now
        uint32 RecoveryMs = 0;          // the cooldown it starts when cast
        uint32 EffectMs = 0;            // how long its effect lasts on the party
        bool Raid = false;              // a row of the spell reads `raid_cooldown_window`
        bool Deadly = false;            // a row of the spell reads `deadly_count`
        bool MagicOnly = false;         // its protection takes nothing from physical damage (Anti-Magic Zone)
        bool Evens = false;             // it shares the health of the members in its circle out among them (Spirit Link Totem)
        bool Reserved = false;          // left for later in the fight (`KeptInReserve`): only a `Strike` takes it
        bool Held = false;              // the sequence plan holds it for a later window: another ready one goes first
    };

    /// A cooldown that protects from magic alone answers a window with this share of magic damage at the least.
    constexpr float MagicEnough = 0.5f;

    /// Whether \a cooldown protects from the damage of \a window.
    inline bool Protects(Cooldown const& cooldown, Window const& window) { return !cooldown.MagicOnly || window.MagicShare >= MagicEnough; }

    /// One member that may be ordered.
    struct Agent
    {
        ObjectGuid Bot;
        std::string Name;
        ObjectGuid Party;
        bool Healer = false;
        bool Alive = true;
        bool CanAct = true;             // not stunned, feared, confused or silenced
        std::vector<Cooldown> Cooldowns;
    };

    struct Snapshot
    {
        uint32 NowMs = 0;
        std::vector<ObjectGuid> Parties;    // the parties planned this tick
        std::vector<Agent> Agents;
        std::vector<Window> Windows;

        Agent const* FindAgent(ObjectGuid bot) const { return BotOrder::FindIn(Agents, &Agent::Bot, bot); }
        Window const* FindWindow(ObjectGuid party, uint64 key) const;
    };

    struct Config
    {
        uint32 AckTimeoutMs = 600;      // an order not acknowledged within this (a few bot ticks): refused{unknown}
        uint32 FireTimeoutMs = 4000;    // an accepted order its row has not cast this long, a cast to finish and a walk out of an area included: the executor refuses it{busy}
        uint32 OutcomeMs = 2500;        // a fired order with no aura or heal on a party member this long: missed{no_outcome}
        uint32 KeepMs = 60000;          // a closed record stays this long
        uint32 LeastLeftMs = 1000;      // a projection's window that closes sooner gets no new order: it is over before the cast
    };

    /// The group cooldown lane's own state: the windows and parties of the last plan, and the windows it found no
    /// candidate for.
    struct State
    {
        std::vector<Window> Windows;                                    // bot-state: owner State
        std::vector<std::pair<ObjectGuid, uint64>> NoCandidate;         // bot-state: owner State
        std::vector<ObjectGuid> Parties;                                // bot-state: owner State
    };

    /// The group cooldown records of a board. The ids, the acknowledgement and the change stream are the board's.
    class Lane
    {
    public:
        Lane(BotOrder::Board& board, State& state) : _board(board), _state(state) { }

        BotOrder::Board const& Board() const { return _board; }
        auto Orders() const { return std::as_const(_board).Of(OrderKind::GroupCooldown); }
        Order* Find(uint64 id);

        /// The rotation's group cooldown row cast \a spell (SPELL_CAST_OK): \a bot's accepted order of that spell ->
        /// Fired (-> Landed when its outcome came inside the cast call). With no such order an `Own` record is added
        /// (fired, closed). Returns the order id.
        uint64 Fire(ObjectGuid bot, std::string const& botName, ObjectGuid party, uint32 spell, uint32 effectMs, uint32 nowMs);
        /// The aura and heal hooks: \a bot's group cooldown landed on a party member. Its open order takes it.
        void Outcome(ObjectGuid bot, uint32 nowMs);

        /// The controller's sweep: ack timeouts, bots gone or dead, windows closed, fired orders with no outcome.
        void Sweep(Snapshot const& snapshot, Config const& config);
        /// Adds the planner's new orders (ids and the issue time are given here) and keeps the snapshot's windows and
        /// the windows the planner found no candidate for.
        void Commit(Snapshot const& snapshot, std::vector<Order> orders, std::vector<std::pair<ObjectGuid, uint64>> noCandidate);

        /// The order \a bot holds and has accepted (null: none).
        Order const* AcceptedOrderOf(ObjectGuid bot) const { return BotOrder::AcceptedOf(Orders(), bot); }
        /// Whether the last plan covered \a party (the planner reads its members).
        bool Planned(ObjectGuid party) const;
        /// Whether \a party has a window open at the last plan, and whether every one of them found no candidate.
        bool OpenWindow(ObjectGuid party, bool& noCandidate) const;
        /// Whether \a party has a window open and none of them deals the magic damage that a cooldown against magic alone answers.
        bool OpenOnlyPhysical(ObjectGuid party) const;
        /// Whether \a party's window \a key has an order that is open or was fired (landed or missed: the cooldown is spent).
        bool WindowServed(ObjectGuid party, uint64 key, bool overwhelmed = false) const;
        /// Whether a group cooldown of \a party is open or still running its effect at \a nowMs (an open order, or one
        /// fired - an own cast included - less than its effect's length ago).
        bool EffectRunning(ObjectGuid party, uint32 nowMs, bool overwhelmed = false) const;
        /// Whether \a bot cast a group cooldown (on an order or its own) less than \a withinMs before \a nowMs.
        bool FiredWithin(ObjectGuid bot, uint32 withinMs, uint32 nowMs) const;

    private:
        BotOrder::Board& _board;
        State& _state;
    };

    /// One raid damage window of a party known ahead: a boss event pending in its EventMap whose `bot_boss_event_cast`
    /// rows lead to raid damage (a guide `raid_cooldown` rule of its cast, or a follow-up hit row of kind `other`).
    struct UpcomingWindow
    {
        uint64 Key = 0;                 // the boss and its event, stable while the event is pending
        ObjectGuid Party;
        ObjectGuid Caster;              // the boss that casts it
        uint32 DriverSpell = 0;         // the boss cast that leads to it
        uint32 StartMs = 0;             // when the damage (or the rule's window) begins
        uint32 EndMs = 0;
        float Weight = 1.0f;            // the expected damage on one member inside the window (`WindowDamage`)
        uint8 Need = 1;                 // the raid cooldowns the window takes: more than one when its damage is heavy against the party's projected health
        float Projected = 0.0f;         // the living members' mean health projected at its start (`ProjectWindows`; 0: not projected)
        bool Fresh = false;             // met at full health before any raid damage of the pull and outlived on it: it takes no raid cooldown
        ObjectGuid Planned;             // the healer the pull plan assigned to it (`BotPullPlan`), and its planned cooldown
        uint32 PlannedSpell = 0;
        int32 DamageMs = -1;            // from its first hit to its last, when its hits are declared; -1: the damage spans the window
        float Cover = 0.0f;             // the mean share of its damage the own defensives planned for it take from the members but the tank
        bool Expected = false;          // a repeat of a pending event the boss has not scheduled yet (`ExpectedRepeats`)
        bool PastEnd = false;           // over only after the fight's projected end, within `FightLeftSlack` of it
        float Struck = 1.0f;            // the share of the living members its damage lands on (a throw at three of five: 0.6)
    };

    /// How often a boss event that leads to a raid damage window comes back, read from the times it was due.
    struct EventRepeat
    {
        uint32 DueMs = 0;
        uint32 EveryMs = 0;             // 0: it came once so far
    };

    /// The event is due at \a dueMs: a due time after one that has passed is its next turn and gives the repeat; any other
    /// change moves the turn still ahead.
    void NoteEventDue(EventRepeat& repeat, uint32 dueMs, uint32 nowMs, uint32 sameEventMs);

    /// The time the boss lives from now at the rate it has lost health: \a health left, \a lost in \a elapsedMs. 0 while
    /// \a elapsedMs is under \a settleMs or it lost nothing.
    uint32 FightLeftMs(uint64 health, uint64 lost, uint32 elapsedMs, uint32 settleMs);

    /// The chance that a fight with \a leftMs left at the rate the boss loses health still lasts in \a inMs: 1 up to then, falling
    /// evenly to 0 over another `FightLeftSlack` of it.
    float TurnChance(int64 inMs, uint32 leftMs);
    /// The same for a turn the boss declares itself: the \a soonest one is met, the ones after it as far as the fight lasts, and every one
    /// while \a leftMs is not known (0).
    float DeclaredTurnChance(bool soonest, int64 inMs, uint32 leftMs);

    /// How much longer than its projection a fight may last, as a share of the time projected.
    constexpr float FightLeftSlack = 0.4f;

    /// The later turns of \a window's event, one each \a everyMs, that are over \a leftMs from \a nowMs at the latest: a
    /// cooldown kept for one the boss does not live to is lost. They carry the window's damage and are `Expected`; at most
    /// `MaxExpectedRepeats`. None with a repeat no longer than the window. With \a slack also the turns that may still come when the
    /// fight lasts longer than \a leftMs (`TurnChance`), as `PastEnd`.
    std::vector<UpcomingWindow> ExpectedRepeats(UpcomingWindow const& window, uint32 everyMs, uint32 leftMs, uint32 nowMs, bool slack = false);

    constexpr uint32 MaxExpectedRepeats = 12;

    /// One cast row of a boss event: its spell, its place in the event and whether the event casts it itself (its follow-up hits are not).
    struct EventCast
    {
        uint32 Spell = 0;
        uint8 Site = 0;
        bool Own = true;
    };

    /// The row (its index) of the cast that opens a boss event: the first own one at the lowest site, and of several spells the script
    /// takes one of there the \a declared one (0: not declared). None with no own row.
    std::optional<std::size_t> OpeningCast(std::vector<EventCast> const& casts, uint32 declared);

    /// One spell of a boss event that leads to a raid damage window, and what the learned damage store holds for it.
    struct WindowSpell
    {
        bool Cast = false;              // the event's cast spell: the hits it triggers are credited to its cast rows
        bool HasCast = false;           // a learned per-cast row: Total on one member, over DurationMs
        float Total = 0.0f;
        float DurationMs = 0.0f;
        bool HasHit = false;            // a learned per-hit average
        float Average = 0.0f;
    };

    /// The expected damage on one member inside a window of \a windowMs: a learned cast's damage on one member, the share
    /// of it that falls inside the window when the cast lasts longer (a stacking damage over time is not counted past the
    /// window); a spell with no learned cast counts one hit. When the cast spell has a learned cast, its triggered hits are
    /// in it and a hit spell counts only with a learned cast of its own. Every spell counts once.
    float WindowDamage(std::vector<WindowSpell> const& spells, uint32 windowMs);

    /// The expected damage on one member of a cast its boss declares: \a hits of \a hitDamage each, lowered to \a share, what
    /// the script's own protection leaves of it. At least 1.
    float DeclaredDamage(float hitDamage, float share, uint32 hits);

    /// A member a window's hit may be weighed on.
    struct Weighable
    {
        bool Alive = false;
        bool Tank = false;
        bool Aimed = false;     // the cast is aimed at this member: the boss's victim, or the unit the script names
    };

    /// The member a hit is weighed on (its index): the living one the cast is aimed at, else (a hit on the party) the first
    /// living one that is not the tank, whose reductions stand for the party's; none with no such member.
    std::optional<std::size_t> HitMember(std::vector<Weighable> const& members);

    /// Whether a window's turn due \a dueMs is being cast and still to land at \a landMs, with none of \a lands the same moment: the boss
    /// schedules an event's next turn as its cast begins, so the turn in the air is not among the pending ones.
    bool StillLanding(uint32 dueMs, uint32 landMs, std::vector<uint32> const& lands, uint32 nowMs, uint32 sameEventMs);

    /// Whether the reactive group-deadly window waits: a window the party meets at full health (\a fresh: start, end) is ahead or
    /// running and no member would die now (its lowest health \a lowPct is above \a dieNowPct).
    bool ReactiveHeld(std::vector<std::pair<uint32, uint32>> const& fresh, float lowPct, float dieNowPct, uint32 nowMs);

    /// What a party's living members lose now, outside a boss encounter's plan.
    struct Pressure
    {
        float LostPct = 0.0f;           // the health really lost in the last 5 s, percent of each member's maximum, summed
        float LowPct = 100.0f;          // the lowest member's health percent
        uint32 Dying = 0;               // members at or under `ReserveLowPct`

        void Add(float lostPct, float healthPct);
    };

    /// A gather's damage has landed once the party lost this much of a member's health in 5 s with a member at `LandedLowPct` or less.
    constexpr float LandedLostPct = 150.0f;
    constexpr float LandedLowPct = 80.0f;
    /// A member spends its next group cooldown this long after its last one at the earliest, while fewer than `ReserveDying` members
    /// are at `ReserveLowPct` or less.
    constexpr uint32 ReserveMs = 45000;
    constexpr float ReserveLowPct = 40.0f;
    constexpr uint32 ReserveDying = 2;
    /// One cooldown does not hold the party: it loses this much of a member's health in 5 s with a member at `ReserveLowPct` or less.
    constexpr float OverwhelmedLostPct = 300.0f;
    /// How long a group cooldown just cast is given in such a party before the next one: the span the loss is counted over.
    constexpr uint32 OverwhelmedMs = 5000;

    /// Whether a party's group cooldown answers health being lost: a projection alone counts every creature of a gather at its full
    /// melee before its first hit. A member at `ReserveLowPct` or less is loss enough.
    bool DamageLanded(Pressure const& pressure);

    /// Whether a party dies through the group cooldown it has: neither the reserve nor a running effect keeps the next one back.
    bool Overwhelmed(Pressure const& pressure);

    /// Whether \a bot's next group cooldown is left for later in the fight: it cast one less than `ReserveMs` ago and the party does
    /// not need both at once.
    bool KeptInReserve(Lane const& lane, ObjectGuid bot, Pressure const& pressure, uint32 nowMs);

    /// Whether a group cooldown is kept for a forced pull the party reaches (\a etaMs) before it recovers (\a recoveryMs): not with a
    /// member low already (\a hurt), nor once the controller has ordered it (\a ordered), which it does for a window that kills members.
    constexpr bool KeptForForced(uint32 etaMs, uint32 recoveryMs, bool hurt, bool ordered)
    {
        return etaMs < recoveryMs && !hurt && !ordered;
    }

    /// One hit on the whole party outside a boss encounter's plan (game time): a creature of a gather casts an ability that costs
    /// each member most of its health, and casts it again while it lives.
    struct PartyStrike
    {
        ObjectGuid Caster;
        uint32 Spell = 0;
        uint32 SinceMs = 0;             // when it was first due: its key, stable while its landing is read again
        uint32 LandMs = 0;
        uint32 EndMs = 0;
        bool Fells = false;             // a member falls under it whatever its healer casts: it has a window until it ends

        uint64 Key() const { return (uint64(SinceMs) << 24) | (Spell & 0xFFFFFF); }
        /// Its cast runs and is not answered yet: no group cooldown is spent on a projection until it is.
        bool Ahead(uint32 nowMs, uint32 leadMs) const { return After(LandMs, nowMs + leadMs); }
        /// It lands within \a leadMs or its hits still fall.
        bool Due(uint32 nowMs, uint32 leadMs) const { return !After(LandMs, nowMs + leadMs) && After(EndMs, nowMs); }
    };

    /// Notes a hit read from the timeline: the one of the same caster and spell that is still due or falling moves with it, any
    /// other is a new one.
    void NoteStrike(std::vector<PartyStrike>& strikes, ObjectGuid caster, uint32 spell, uint32 landMs, uint32 endMs);

    /// What a group cooldown does for one member: the share it takes off a hit and the health it adds, in percent of the member's maximum.
    struct GroupGuard
    {
        float Share = 0.0f;
        float HealthPct = 0.0f;
    };

    /// A hit read ahead of time is this much heavier than expected at most, in percent of the member's maximum health.
    constexpr float MarkedHitSlackPct = 3.0f;

    /// Whether a member with \a healthPct and \a absorbPct dies of a hit at its hardest roll \a hitPct, and lives through its mean one \a meanPct with
    /// \a guard on it (all in percent of its maximum health): the guard is worth its cooldown before it answers every roll.
    bool SavesMarked(float healthPct, float absorbPct, float hitPct, float meanPct, GroupGuard const& guard);

    /// Whether a party's last ready group cooldown (\a ready of them left) is kept for the next hit on the whole party: a creature that
    /// dealt one lives (\a striker), none is due now, and neither two members nor one at `LastLowPct` or less die without it.
    constexpr float LastLowPct = 20.0f;
    bool KeepsLast(uint32 ready, bool striker, Pressure const& pressure);

    /// Whether a hit on the whole party takes a second group cooldown while one runs or has answered it: the caster hits again, so
    /// a loss alone, which every such hit is, does not spend the one kept for that.
    bool NeedsSecond(Pressure const& pressure);

    /// The healing one member other than the tank receives a second, its own included: its part of \a partyHeal (what the \a alive
    /// members can give one another a second when all of them need it) and \a ownHealing (what the others heal themselves a second,
    /// together). 0 with no member alive.
    float MemberHealPerSec(double partyHeal, double ownHealing, uint32 alive);

    /// What the living members bring to a window they meet at full health, beside their health: their mean absorb (\a Absorb) and
    /// the mean share of its damage their own ready defensives take away (\a Cover, 0 to 1).
    struct OwnGuard
    {
        float Absorb = 0.0f;
        float Cover = 0.0f;
        float HealPerSec = 0.0f;        // the least healing each receives a second while the whole party is hurt
    };

    /// A window and when its boss event is due (game time).
    struct DueWindow
    {
        UpcomingWindow Window;
        uint32 DueMs = 0;
    };

    /// Keeps in \a running the windows whose boss event ran and that are still \a leadMs or more ahead: the cast in progress is no
    /// pending event any more, its damage is still to land. \a last are the windows pending at the previous read, \a pending the ones now
    /// (a cast put off is pending again).
    void KeepRunning(std::vector<DueWindow>& running, std::vector<DueWindow> const& last, std::vector<DueWindow> const& pending, uint32 nowMs,
        uint32 leadMs, uint32 sameEventMs);

    /// Projects the living members' mean health at each window's start: \a meanHealth now, the healing a member receives
    /// (\a healPerSec) up to \a meanMax between windows, less each earlier window's expected damage (`Weight`) on the members it
    /// lands on (`Struck`). A window
    /// projected at \a fullShare of \a meanMax or more while \a met is false (no raid damage window of the pull landed yet)
    /// is `Fresh` when it is the first of them, unless the damage \a guard leaves is the members' health, absorbs and the healing
    /// they receive while it lands or more (`DamageMs`: what comes after the last hit saves nobody). `Need` is 2
    /// where the window's damage is \a heavyShare of its projected health or more. An `Expected` window is never `Fresh`.
    void ProjectWindows(std::vector<UpcomingWindow>& windows, float meanHealth, float meanMax, float healPerSec, uint32 nowMs,
        bool met, float fullShare, float heavyShare, OwnGuard const& guard = {});

    /// One row of a pull's sequence plan: which healer spends which raid cooldown on which upcoming window.
    struct PlanRow
    {
        uint64 WindowKey = 0;
        ObjectGuid Party;
        ObjectGuid Caster;
        uint32 DriverSpell = 0;
        uint32 StartMs = 0;
        uint32 EndMs = 0;
        float Weight = 1.0f;
        float Projected = 0.0f;
        ObjectGuid Bot;
        std::string BotName;
        uint32 Spell = 0;
        uint32 RecoveryMs = 0;
        uint32 EffectMs = 0;
        int32 DamageMs = -1;            // `UpcomingWindow::DamageMs`
        float Cover = 0.0f;             // `UpcomingWindow::Cover`
        float Struck = 1.0f;            // `UpcomingWindow::Struck`
    };

    /// Where a sequence plan row stands: planned (its order not issued yet), issued (its order is on the board), fired
    /// (its cooldown was cast), or closed by a re-plan or a cancel with a reason.
    enum class PlanStatus : uint8 { Planned, Issued, Fired, Replanned, Cancelled };

    inline char const* PlanStatusName(PlanStatus status)
    {
        switch (status)
        {
            case PlanStatus::Planned: return "planned";
            case PlanStatus::Issued: return "issued";
            case PlanStatus::Fired: return "fired";
            case PlanStatus::Replanned: return "replanned";
            case PlanStatus::Cancelled: return "cancelled";
        }
        return "?";
    }

    /// One row of a party's sequence plan on the board: the row, the boss event it comes from and its state.
    struct PlanEntry
    {
        uint32 Id = 0;
        PlanRow Row;                    // Row.WindowKey: the order's window key (unique per entry)
        uint64 SourceKey = 0;           // the boss and its event (`UpcomingWindow::Key`)
        uint32 DueMs = 0;               // when the boss event was due when last seen pending
        PlanStatus Status = PlanStatus::Planned;
        std::string Reason;             // the plan's reason (pull, new_window, ...) or the close's
    };

    /// Whether \a bot's own cast of the group cooldown \a spell waits for its own row in \a sequence: a planned row of that
    /// spell (0: any spell; its order not issued yet) whose cooldown, cast at \a nowMs, would still be recovering when the
    /// row's order is due (`StartMs - leadMs`). A cooldown the bot holds no planned row of is free.
    bool HoldsOwnCooldowns(std::vector<PlanEntry> const& sequence, ObjectGuid bot, uint32 spell, uint32 nowMs, uint32 leadMs);

    /// Whether an open window of \a caster at \a startMs is an event a row of the plan answers, or has answered: a row for the same
    /// caster within \a sameEventMs of it, whatever its spell. A boss that takes one of several spells for an event may cast another
    /// one than the plan read; another creature's window at the same moment is an event of its own.
    bool AnsweredByPlan(std::vector<PlanEntry> const& sequence, ObjectGuid caster, uint32 startMs, uint32 sameEventMs);

    /// A raid cooldown cast this long after its window's start still serves it: the hit has landed, what follows it has not.
    constexpr uint32 ServeLateMs = 3000;
    /// Until when a raid cooldown cast for the window from \a startMs to \a endMs serves it: `ServeLateMs` after its start, and not past its
    /// end, where its order closes.
    inline uint32 ServedUntil(uint32 startMs, uint32 endMs) { return After(startMs + ServeLateMs, endMs) ? endMs : startMs + ServeLateMs; }
    /// How many choices the plan tries when it deals the cooldowns of the covered windows again.
    constexpr uint32 MaxDealSteps = 2000;

    /// The sequence plan of the upcoming windows: one raid cooldown per window, or up to `UpcomingWindow::Need` (each from
    /// another member) for a heavy one, the further ones only after every window had its first. A `Fresh` window takes none. With
    /// `Expected` windows in \a windows the plan covers the fight: a window is as dangerous as what it takes from its projected
    /// health once the members' own defensives planned for it (`Cover`) have taken their share, however far under 0 that is. The
    /// worst goes first, so an earlier window gets a cooldown only when it is back for the worse one after it. Windows within a
    /// tenth of the fullest projected health of each other, counted from the worst window, are equal: of these one that strikes more
    /// of the members (`Struck`) goes first, then the earliest, since the party meets a later one only if it lives through the earlier. Each takes the cooldown that is back soonest, which
    /// can serve a later window too; a window left with none has the cooldowns of the ones before it dealt again, so that all of them
    /// and this one get one, where such a deal exists (searched for `MaxDealSteps` choices). A `PastEnd` window comes after all the
    /// others. Where two windows of a party are left with none and a deal gives both one by leaving a single other window out, that one
    /// is left out: of those the least dangerous.
    /// The windows are taken
    /// nearest lethal first (the lowest projected health less the expected damage, then the earliest); each takes, among the living members of its party with a raid cooldown
    /// (`Cooldown::Raid`) that is ready when its order is issued (`StartMs - leadMs`, not before \a nowMs) or `ServeLateMs` after
    /// the window's start at the latest, its recovery from its other planned uses included, the healer with the fewest rows so far (in turn across the
    /// members), then a healer, then the strongest cooldown (the longest recovery, then the longest effect), then the name. \a fixed rows (already issued or
    /// fired) hold their cooldowns and are not planned again. A window no cooldown is ready for gets no row; a window that
    /// overlaps a planned row's window, or that row's cooldown's effect from its order's fire, gets no row of its own.
    /// A window the pull plan assigned (`UpcomingWindow::Planned`) takes that healer first when it is alive and has a raid
    /// cooldown ready by then that no other row holds (its planned cooldown first, then the strongest).
    std::vector<PlanRow> PlanSequence(std::vector<UpcomingWindow> const& windows, std::vector<Agent> const& agents, uint32 nowMs,
        uint32 leadMs, std::vector<PlanRow> const& fixed = {});

    /// The new orders: for each open window that no order serves and no group cooldown's effect covers, one order to the
    /// best candidate - a party member whose rotation casts a group cooldown for the window's kind, ready now, holding no
    /// other open order and not failed on this window before. A projection that no longer holds (its window closes within
    /// `Config::LeastLeftMs`) gets none. A cooldown the sequence plan holds for later (`Held`) ranks last. Healers rank first; among a rank the cooldown that comes
    /// back soonest is spent, so the longer ones are kept for the next window; then the member ordered least recently.
    /// A member holding an unfired tactic or external order is busy (`BotOrder::BusyForOtherKind`). The member the pull plan
    /// assigned to the window (`Window::Planned`) ranks before every other candidate.
    /// \a noCandidate receives the windows with no candidate.
    std::vector<Order> PlanCooldowns(Snapshot const& snapshot, Lane const& lane, Config const& config,
        std::vector<std::pair<ObjectGuid, uint64>>& noCandidate);
}

#endif // TRINITYCORE_BOT_COOLDOWN_PLANNER_H
