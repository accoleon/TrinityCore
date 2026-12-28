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

#ifndef TRINITYCORE_BOT_EXTERNAL_PLANNER_H
#define TRINITYCORE_BOT_EXTERNAL_PLANNER_H

#include "BotOrderBoard.h"
#include "Define.h"
#include "ObjectGuid.h"
#include <map>
#include <string>
#include <utility>
#include <vector>

/// The external lane of the instance's order board (`BotOrder::Board`): which healer spends its external (Pain Suppression, Ironbark, Life Cocoon,
/// Blessing of Sacrifice, Guardian Spirit, Time Dilation, ...) on which party member.
///
/// A member needs an external while the timeline projects a specific enemy ability deadly on it (the reservation rows'
/// `deadly and deadly_by_ability`), or while a healer's external row asks for it (the row's own health floor held and
/// its `external_claimed` gate was read). A member is covered while an external's aura or, for a tank, its own wall
/// stands on it (whoever cast it, a human included), and while an external fired at it is in flight. Each need gets at
/// most one order; a deadly tank whose own wall is ready gets none for a short grace (its wall row answers first). A
/// refused, expired or cancelled order is given to the next candidate while the need holds; a fired one serves it.
///
/// Nothing here reads the world: the instance controller builds a `Snapshot` on the instance map's worker, the planner
/// is a function of it and the board, the executor (each bot's tick) acknowledges and the `assigned_external` row
/// fires, and the aura hook reports the outcome. Times are `GameTime::GetGameTimeMS()` milliseconds.
namespace BotExternalPlan
{
    using BotOrder::After;
    using BotOrder::Change;
    using BotOrder::Diff;
    using BotOrder::IsFailed;
    using BotOrder::IsOpen;
    using BotOrder::IsUnfired;
    using BotOrder::NeedKind;
    using BotOrder::NeedName;
    using BotOrder::Order;
    using BotOrder::OrderKind;
    using BotOrder::OrderState;
    using BotOrder::Reason;
    using BotOrder::ReasonName;

    /// What an external would do for one member: the member's lowest projected health with it cast now.
    struct Effect
    {
        ObjectGuid Target;
        float AfterPct = 0.0f;
        bool Answers = false;           // it keeps the member above the floor
        bool CasterFalls = false;       // the damage it hands its caster takes the caster below the floor
        bool CasterDies = false;        // ... and takes all of the caster's health
    };

    /// Why a need has no order yet: something cheaper answers the hit in time, its caster would die of it, the party meets the hit at full
    /// health and outlives it (the pull's first raid damage window), an aura bars its caster from the member, or
    /// every external that could is kept for a later raid damage window.
    enum class Wait : uint8 { None, Own, Heal, Group, Caster, First, Kept, Busy, Blow, Edge };
    char const* WaitName(Wait wait);

    /// One external a healer's rotation casts from its external rows.
    struct External
    {
        uint32 Spell = 0;
        uint32 ReadyInMs = 0;           // 0: ready now
        uint32 RecoveryMs = 0;          // the cooldown it starts when cast
        bool SelfOk = true;             // the rows may cast it on the healer itself
        bool TankOk = true;             // ... and on a tank (an immunity takes its attackers off it)
        bool FullHeal = false;          // it heals to full: only for a member already low that it keeps alive
        std::vector<Effect> Effects;    // on the members a hit kills; a member with none was not weighed
        std::vector<ObjectGuid> Barred; // the members an aura keeps it off (Forbearance)
        uint32 DurationMs = 0;          // its aura's length
        uint32 SchoolMask = 0;          // the schools of the hits its aura lowers or stops (0: it answers no raid damage window)
        bool Redirects = false;         // its caster takes the damage it takes off the member
        bool Pacifies = false;          // the member cannot strike under it
        uint32 KeptForMs = 0;           // `RaidUse`: the raid damage window it is kept for (0: free)
        bool KeptForGuard = false;      // ... by the guard plan's next use: a member that a bleed drains gets it only when it falls soon

        Effect const* On(ObjectGuid target) const;
    };

    /// One healer that may be ordered.
    struct Agent
    {
        ObjectGuid Bot;
        std::string Name;
        ObjectGuid Party;
        bool Alive = true;
        bool CanAct = true;             // not stunned, feared, confused or silenced
        bool Falls = false;             // its own hits take it below the floor and none of its own answers is ready: it takes over no other member's damage
        bool Dies = false;              // ... and take all of its health
        std::vector<External> Externals;
        std::vector<ObjectGuid> InReach;    // the party members its externals reach now (range, line of sight and nothing that bars targeting)
        std::vector<ObjectGuid> Across;     // those it does not reach only because an aura bars targeting between them
    };

    /// One party member that may need an external.
    struct Member
    {
        ObjectGuid Guid;
        std::string Name;
        ObjectGuid Party;
        bool Alive = true;
        bool Tank = false;
        bool Deadly = false;            // the timeline projects a hit deadly on it that it stays in and no claim lifts: a specific ability, or on a
                                        // member that is no tank any damage
        bool DeadlyAny = false;         // deadly from any source (the tank's `self_deadly`)
        bool Relief = false;            // a tank in need because its own answers lift nothing off it: `CrossMs` names no fall
        bool OwnAnswers = false;        // one of its own defensives, ready now, keeps it above the floor
        bool Drained = false;           // the auras that stand on it take all of its health before they end: its death is known, each tick brings it nearer
        bool HealAnswers = false;       // it outlives the hit from full health, and is not far from it
        bool ThroughCover = false;      // the hit kills through the protection that stands on it
        uint32 CrossMs = 0;             // when it falls below the floor (0: not known)
        uint32 DriverSpell = 0;         // the ability that does it (0: melee swings)
        float HealthPct = 100.0f;
        bool WallReady = false;         // a tank whose own wall (its `self_deadly` rows) is ready and not standing
        float ProjectedPct = 100.0f;
        uint32 CoverEndMs = 0;          // an external's aura or the tank's own wall stands until then (0: none)
        uint32 CoverSpell = 0;
        ObjectGuid CoverCaster;
        bool FirstHit = false;          // the hit is the pull's first raid damage window, met at full health
        ObjectGuid PlannedBot;          // the healer and the external the whole-fight plan gives it for a raid damage window due now
        uint32 PlannedSpell = 0;
        bool PlannedBeside = false;     // ... and it goes beside the protection that stands on the member
        uint32 AskedMs = 0;             // the last time an external row asked for it (0: none within the ask hold)
        ObjectGuid AskedBy;
    };

    struct Snapshot
    {
        uint32 NowMs = 0;
        std::vector<ObjectGuid> Parties;    // the parties planned this tick
        std::vector<Agent> Agents;
        std::vector<Member> Members;
        std::vector<ObjectGuid> GroupOrdered;   // the parties with a group cooldown ordered and still to be cast

        Agent const* FindAgent(ObjectGuid bot) const { return BotOrder::FindIn(Agents, &Agent::Bot, bot); }
        Member const* FindMember(ObjectGuid guid) const { return BotOrder::FindIn(Members, &Member::Guid, guid); }
    };

    struct Config
    {
        uint32 AckTimeoutMs = 600;      // an order not acknowledged within this (a few bot ticks): refused{unknown}
        uint32 FireTimeoutMs = 1500;    // an accepted order its row has not cast this long: the executor refuses it{busy}
        uint32 OutcomeMs = 1500;        // a fired order with no aura on its target this long: missed{no_outcome}
        uint32 NeedHoldMs = 1000;       // a need stays open this long after it was last seen
        uint32 AskHoldMs = 400;         // an external row's ask counts as a need this long
        uint32 AskGraceMs = 400;        // a row's ask with no order this long falls back to the row's own cast
        uint32 WallGraceMs = 1000;      // a deadly tank with its own wall ready gets no external for this long
        uint32 LateMs = 1000;           // nothing is waited for this long before the member falls: the external goes out
        uint32 KeptLateMs = 2500;       // one kept for a window goes out this long before the member falls: its caster may be within a cast of its own
        uint32 HealLeadMs = 2000;       // a heal is waited for up to this long before it
        float FirstHitPct = 75.0f;      // the pull's first raid damage window is met without an external by a member at this health or more
        float FullHealPct = 40.0f;      // a heal to full is for a member at this health or less
        float AskedOwnPct = 35.0f;      // above it a tank an external row asked for spends its own ready wall first
        uint32 RedirectFallMs = 1500;   // one that hands its caster the damage goes to a member that falls below the floor within this ...
        float RedirectHealthPct = 70.0f;    // ... and to one whose fall has no known time at this health or less
        uint32 RetryMs = 1000;          // a healer whose order for a need failed is asked for it again after this long
        uint32 KeepMs = 60000;          // a closed record stays this long
    };

    /// One open need on the board: the member, when it began, when it was last seen and its kind.
    struct Need
    {
        ObjectGuid Party;
        ObjectGuid Target;
        NeedKind Kind = NeedKind::Deadly;
        uint32 SinceMs = 0;
        uint32 LastMs = 0;
        bool NoCandidate = false;       // the last plan found no healer for it
        Wait Why = Wait::None;          // what the last plan left it to
        Wait Told = Wait::None;         // the last of these reported
        ObjectGuid Planned;             // the healer the pull plan assigned to the external window open now (`BotPullPlan`)
    };

    /// When an external row asked for a member: the first and last ask of its current run and the asking bot.
    struct AskRecord
    {
        ObjectGuid Party;
        ObjectGuid Target;
        ObjectGuid Bot;
        uint32 FirstMs = 0;
        uint32 LastMs = 0;
    };

    /// The external lane's own state: the needs the last plan kept, the rows' asks and the parties the last plan covered.
    struct State
    {
        std::vector<Need> Needs;                // bot-state: owner State
        std::vector<AskRecord> Asks;            // bot-state: owner State
        std::vector<ObjectGuid> Parties;        // bot-state: owner State
    };

    /// The external records of a board. The ids, the acknowledgement and the change stream are the board's.
    class Lane
    {
    public:
        Lane(BotOrder::Board& board, State& state) : _board(board), _state(state) { }

        BotOrder::Board const& Board() const { return _board; }
        auto Orders() const { return std::as_const(_board).Of(OrderKind::External); }
        std::vector<Need> const& Needs() const { return _state.Needs; }
        Order* Find(uint64 id);

        /// An external row cast \a spell at \a target (SPELL_CAST_OK): \a bot's unfired order of that spell on that target
        /// -> Fired (-> Landed when its aura came inside the cast call). With no such order an `Own` record is added
        /// (fired; it covers the target while in flight). Returns the order id.
        uint64 Fire(ObjectGuid bot, std::string const& botName, ObjectGuid party, ObjectGuid target, std::string const& targetName,
            uint32 spell, uint32 nowMs);
        /// The aura hook: \a bot's external \a spell landed on \a target. Its open order on that target takes it.
        void Outcome(ObjectGuid bot, uint32 spell, ObjectGuid target, uint32 nowMs);
        /// An external row read its gate for \a target (the row's own condition held).
        void Ask(ObjectGuid party, ObjectGuid target, ObjectGuid bot, uint32 nowMs);

        /// The controller's sweep: ack timeouts, bots gone or dead, needs gone or covered, fired orders with no outcome.
        void Sweep(Snapshot const& snapshot, Config const& config);
        /// Adds the planner's new orders (ids and the issue time are given here) and keeps the needs it planned.
        void Commit(Snapshot const& snapshot, std::vector<Order> orders, std::vector<Need> needs);

        /// The unfired order \a bot holds and has accepted (null: none).
        Order const* AcceptedOrderOf(ObjectGuid bot) const { return BotOrder::AcceptedOf(Orders(), bot); }
        /// Whether the last plan covered \a party.
        bool Planned(ObjectGuid party) const;
        /// The open order on \a target (unfired, or fired and in flight; an own cast is in flight \a inFlightMs after it
        /// fired), null when none.
        Order const* OpenOrderOn(ObjectGuid target, uint32 nowMs, uint32 inFlightMs) const;
        /// The need on \a target the last plan kept (null: none).
        Need const* NeedOf(ObjectGuid target) const;
        /// When an external row last asked for \a target and which bot (0: not within \a holdMs of \a nowMs).
        uint32 AskedMs(ObjectGuid target, uint32 nowMs, uint32 holdMs, ObjectGuid* by = nullptr) const;
        /// When an external row first asked for \a target in its current run of asks (0: none).
        uint32 FirstAskMs(ObjectGuid target) const;

    private:
        BotOrder::Board& _board;
        State& _state;
    };

    /// Whether damage redirected to a caster at \a healthPct, projected at \a lowestPct without it, takes it below \a floorPct. A redirect ends at
    /// \a endPct of its caster's health and hands it no more than leads there; its own damage comes on top. A caster its own hit already takes below the floor falls too: its defensive and its health are
    /// what that hit is met with.
    bool CasterFalls(float healthPct, float lowestPct, float handedPct, float endPct, float floorPct);
    /// Whether a caster falls that presses a redirect now: its own next hits bring it below \a floorPct already, and the redirect adds
    /// to them, or the share it is handed does (`CasterFalls`).
    bool PressFells(float healthPct, float lowestPct, float handedPct, float endPct, float floorPct);

    /// Whether an external that hands its caster the damage waits for \a member: until its fall below the floor is near, or its
    /// health is low where the time of the fall is not known.
    bool RedirectWaits(Member const& member, uint32 nowMs, Config const& config);

    /// One raid damage window still to come, and the members nothing of their own answers in it.
    struct RaidTurn
    {
        struct Open
        {
            ObjectGuid Member;
            bool Strikes = false;       // it fights with weapon strikes: an external that pacifies it comes last
            bool Guarded = false;       // a shield of the whole party or more health of its own is planned there: it comes after the members with nothing
        };
        uint32 LandMs = 0;
        uint32 SchoolMask = 0;          // the schools of its hits
        std::vector<Open> Members;
    };

    /// An external for a raid damage window is cast this long before its first hit.
    constexpr uint32 RaidUseLeadMs = 1500;

    /// ... and one that keeps the aura of touch circles off its member as early as still stands this long past the window's first hit, while
    /// such circles wait to be touched.
    constexpr uint32 TouchUseSpareMs = 1000;

    /// One external given to one member for one raid damage window.
    struct RaidUse
    {
        ObjectGuid Bot;
        uint32 Spell = 0;
        ObjectGuid Target;
        uint32 LandMs = 0;
        uint32 RecoveryMs = 0;
        uint32 FireMs = 0;              // when it is cast
        bool Redirects = false;         // `External::Redirects`
    };

    /// The healers' externals over the raid damage windows still to come (\a turns): each external, the shortest cooldown first (it has the most uses to place), on the windows
    /// where a member has no defensive of its own, as many as its cooldown allows and of those the first: the fight may end before the last ones,
    /// and a member with nothing dies at the next one; one a member and window, and the windows where one has nothing at all before those of the `Open::Guarded`. A raid cooldown in a window does not replace one: it takes a small share. An external that hands the damage to its caster is not given in a window its caster has nothing for, and
    /// a heal to full is not planned. A redirect is not planned where its healer has
    /// nothing of its own, or only the party's shield, for its own hit. A member that strikes takes one that pacifies it after the others.
    std::vector<RaidUse> PlanRaidTurns(std::vector<Agent> const& agents, std::vector<RaidTurn> turns, uint32 nowMs, uint32 leadMs);

    /// Whether \a use of an external that stands \a durationMs goes out now for the touch circles waiting for its member, ahead of its window,
    /// which it still stands through. One that hands the damage to its caster never does: the window strikes the caster as well, whose health by then
    /// is not known yet; at its usual lead the caster's own hit is projected and weighed with it.
    bool GoesForTouches(RaidUse const& use, uint32 durationMs, uint32 nowMs);

    /// The members nothing is planned for in the first of \a turns, neither a defensive or a shield nor one of \a uses, and when it lands.
    std::map<ObjectGuid, uint32> OpenAtNext(std::vector<RaidTurn> const& turns, std::vector<RaidUse> const& uses);

    /// The window \a bot's \a spell cast now would not be back for (its landing; 0: none).
    uint32 KeptForTurn(std::vector<RaidUse> const& uses, ObjectGuid bot, uint32 spell, uint32 nowMs);

    /// What \a need of \a member is left to: its own defensive, a heal or the group cooldown ordered for its party, each only while it may still
    /// answer the hit with time left for the external after it. A `Member::Drained` member waits for its own defensive or the group cooldown
    /// `WallGraceMs` from the need's start, and for a heal only while that alone keeps it alive.
    Wait WaitsFor(Snapshot const& snapshot, Member const& member, Need const& need, Config const& config);

    /// The open needs of the snapshot: each living, uncovered member that is deadly by ability or that an external row
    /// asked for, with the time the need began (kept from \a board while it holds within `NeedHoldMs`). A covered member
    /// has one only for a hit that kills through the cover.
    std::vector<Need> FindNeeds(Snapshot const& snapshot, Lane const& lane, Config const& config);

    /// The new orders: for each need that no open or fired order serves, one order to the best candidate - a healer of
    /// the member's party, alive and able to act, holding no other open order, not failed on this need within `RetryMs`, with an
    /// external ready that reaches the member (and may target it). One that keeps the member alive comes first, then the
    /// one that comes back soonest, so the longer ones are kept for the next need; then the healer ordered least recently. Of several needs one
    /// an external answers goes first. A need is left to what `WaitsFor` names, and to nobody while the only external would kill its caster (`Need::Why`). A deadly tank with its own wall
    /// ready waits `WallGraceMs` from the need's start. A healer holding an unfired tactic or group cooldown order is busy
    /// (`BotOrder::BusyForOtherKind`) for a member with time left. An external kept for a raid damage window (`External::KeptForMs`) goes only to a member that falls within
    /// `KeptLateMs`, to one that is `Member::Drained`, or to a tank asked for at `AskedOwnPct` or less. A redirect goes to a drained member at once, and its
    /// caster may fall below the floor for it, but not die. The healer the pull plan assigned (`Need::Planned`) ranks before every other candidate.
    /// \a needs receives the needs with their no-candidate mark.
    std::vector<Order> PlanExternals(Snapshot const& snapshot, Lane const& lane, Config const& config, std::vector<Need>& needs);
}

#endif // TRINITYCORE_BOT_EXTERNAL_PLANNER_H
