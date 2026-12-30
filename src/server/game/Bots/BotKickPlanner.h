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

#ifndef TRINITYCORE_BOT_KICK_PLANNER_H
#define TRINITYCORE_BOT_KICK_PLANNER_H

#include "BotOrderBoard.h"
#include "BotTurn.h"
#include "Define.h"
#include "ObjectGuid.h"
#include <map>
#include <utility>
#include <string>
#include <vector>

/// The kick lane of the instance's order board (`BotOrder::Board`): the planner that decides which kicker takes which
/// enemy cast (`PlanKicks`) and the lane that moves the kick records through their states (`Lane`).
///
/// Nothing here reads the world: the instance controller builds a `Snapshot` (units, casts, cooldowns, reach) on the
/// instance map's worker, the planner is a function of that snapshot and the board, and the executor (each bot's tick)
/// and the game's interrupt effect report into the board. Times are `getMSTime()` milliseconds; every comparison goes
/// through `After` so the 49-day wrap does not matter.
namespace BotKickPlan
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
    using OrderReason = BotOrder::Reason;

    /// One member that can interrupt: its rank in the party's kick order (lower first) and its interrupt.
    struct Kicker
    {
        ObjectGuid Group;
        ObjectGuid Bot;
        std::string Name;
        uint8 Rank = 0xFF;
        uint32 KickSpell = 0;
        uint32 CooldownLeftMs = 0;
        uint32 CooldownMs = 0;          // the interrupt's full cooldown
        bool Alive = true;
        bool Healer = false;            // the party's healer: asked after the others
        float RangeYd = 0.0f;           // the interrupt's reach: a longer one is kept while a caster stands out of the others' reach
    };

    /// How \a Bot's interrupt reaches \a Caster from where it stands now.
    struct Reach
    {
        ObjectGuid Bot;
        ObjectGuid Caster;
        bool InRange = false;           // in the interrupt's range with line of sight
        bool StepIn = false;            // a melee kicker that may walk in
        uint32 TravelMs = 0;            // the walk's time
        float DistanceYd = 0.0f;        // from the kicker to the caster
        float Cost = 0.0f;              // the dearest cast of the caster, which says how far a kicker walks to it
        bool Ground = false;            // the straight walk leads through lasting ground, at which it is turned back
        bool GraveOnly = false;         // a reason of its own keeps it from the walk (`OwnReasonBars`): it makes it for a grave cast only
        bool LastResort = false;        // a tank's long walk, which takes its pack along: any other member that arrives goes before it
        std::string Why;                // what stands against the walk, or the reason of its own
    };

    /// One enemy cast to kick: a cast bar that is open (\a CastId set) or a cast the party's timeline expects.
    struct Need
    {
        ObjectGuid Group;
        ObjectGuid Caster;
        uint32 CasterEntry = 0;
        uint32 Spell = 0;
        ObjectGuid CastId;
        uint32 StartMs = 0;
        uint32 EndMs = 0;
        uint8 Danger = 5;
        float Cost = 0.0f;              // what the cast costs the party when it completes, in members' full healths (`CastCost`)
        bool Channel = false;           // it acts from its start
        ObjectGuid Planned;             // the kicker the pull plan assigned to this cast (`BotPullPlan`): asked first when it can kick
        bool Timer = false;             // predicted from the caster's SmartAI event timers, which its other casts hold back
        bool Ahead = false;             // due beyond the party's timeline (a heal, a control, a repeated grave cast): an interrupt is kept for it,
                                        // from wherever its member stands now
    };

    /// The world as the controller read it this tick: the kickers, their reach, the casts to kick, and for the casters
    /// the board's open orders name, whether they live and which cast instances they are casting.
    struct Snapshot
    {
        uint32 NowMs = 0;
        std::vector<Kicker> Kickers;
        std::vector<Reach> Reaches;
        std::vector<Need> Needs;
        std::vector<ObjectGuid> AliveCasters;
        std::vector<ObjectGuid> OpenCasts;
        std::vector<ObjectGuid> StunnedCasters;     // the casters a stun aura holds now

        Kicker const* FindKicker(ObjectGuid bot) const;
        Reach const* FindReach(ObjectGuid bot, ObjectGuid caster) const;
        bool CasterAlive(ObjectGuid caster) const;
        bool CastOpen(ObjectGuid castId) const;
        bool CasterStunned(ObjectGuid caster) const;
    };

    struct Config
    {
        uint32 MinRemainingMs = BotTurn::LengthMs(); // a kick with less of the cast left comes after it
        uint32 ReadyMarginMs = BotTurn::LengthMs();     // an interrupt on cooldown is back this long before the cast's last window (the kicker's turn)
        uint32 MissGraceMs = 150;       // a fired kick's cast still running this long after it: missed
        uint32 AckTimeoutMs = 400;      // an order not acknowledged within this (two bot ticks): refused{unknown}
        uint32 StepInMinLeftMs = BotTurn::LengthMs();   // a step-in kicker arrives with at least this much of the cast left
        uint32 StepInStartMs = BotTurn::LengthMs(); // and is ordered with this much more: its walk begins with its turn
        uint32 PlannedWaitMs = 1500;    // a planned kicker out of reach is waited for until this long before the cast's last window
        uint32 PredictSlackMs = 2000;   // a predicted cast that has not started this long after its due time: not cast
        uint32 PredictLeadMs = 800;     // a SmartAI timer's cast is ordered this long before its due time (plus a step-in's walk)
        uint32 PredictHoldMs = 8000;    // a predicted order follows its cast's moving due time for this long after its issue
        uint32 KeepMs = 15000;          // a closed record stays this long (reassignment history, the veto)
        uint32 StallMs = 1000;           // an unfired order in reach with its interrupt ready and less than this left: its bot does not kick,
        uint32 StallAgeMs = 2 * BotTurn::LengthMs(); // unless the order is younger than this: its bot has not had its turn yet
        uint32 FreshMs = 2 * BotTurn::LengthMs(); // what a fresh order needs of the cast: the turn that reads it and the last window
        uint8 MaxHandOvers = 3;         // a cast's order changes hands this often while its kicker cannot kick
        uint32 HealerHandOverMs = 1400; // the healer takes over a damage cast only with less than this left
        uint8 HealerMaxDanger = 3;      // the healer is asked only for casts of this danger or worse (heal, control, deadly)
        uint8 HealerFallbackDanger = 4; // a cast of this danger (a damage cast) goes to the healer in range only when no other
                                        // kicker reaches it or has its interrupt back in time
    };

    /// The kick lane's own state: keyed by caster, the kicks planned on it so far.
    struct State
    {
        std::map<ObjectGuid, uint8> Ordinal;   // bot-state: owner State
        /// Since when a caster's spell is due and has not begun: a timer that is due reads as due now on every pass, and an
        /// order's due time moves along with it.
        std::map<std::pair<ObjectGuid, uint32>, uint32> DueSince;   // bot-state: owner State
        void Clear() { Ordinal.clear(); DueSince.clear(); }
    };

    /// The kick records of a board. The ids, the states, the change stream and the acknowledgement are the board's.
    class Lane
    {
    public:
        Lane(BotOrder::Board& board, State& state) : _board(board), _state(state) { }

        BotOrder::Board const& Board() const { return _board; }
        auto Orders() const { return std::as_const(_board).Of(OrderKind::Kick); }
        Order* Find(uint64 id);
        Order const* Find(uint64 id) const;

        /// The latest order bound to \a castId (any state), or null.
        Order* LatestForCast(ObjectGuid castId);
        /// Since when \a caster's \a spell is due without having begun; \a dueMs when it is not due yet.
        uint32 DueSince(ObjectGuid caster, uint32 spell, uint32 dueMs) const;

        /// The open order (Issued, Accepted, Fired) bound to \a castId, or null.
        Order* OpenForCast(ObjectGuid castId);
        /// The unfired, unbound (predicted) order of \a caster's \a spell with the earliest end, or null.
        Order* Predicted(ObjectGuid caster, uint32 spell);
        /// Bind \a order to the cast instance that opened, ending at \a endMs.
        void Bind(Order& order, ObjectGuid castId, uint32 endMs, Config const& config);

        /// The executor's kick was accepted by the core (SPELL_CAST_OK) at \a castId: its open order is Fired; with no
        /// order a record is opened in state Fired, reason Own. Returns the order.
        Order* Fire(ObjectGuid bot, std::string const& botName, ObjectGuid caster, uint32 casterEntry, ObjectGuid castId,
            uint32 spell, uint32 kickSpell, uint32 nowMs);
        /// The interrupt effect's result for \a bot's kick on \a castId (empty bot: a unit that is no bot, e.g. a player):
        /// \a reason None = interrupted (Landed), NotCasting / NotInterruptible = Missed. A landed interrupt cancels
        /// every other open order on the same cast.
        void Outcome(ObjectGuid bot, std::string const& botName, ObjectGuid caster, uint32 casterEntry, ObjectGuid castId,
            uint32 spell, uint32 kickSpell, OrderReason reason, uint32 nowMs);

        /// The controller's sweep: ack timeouts, deadlines, misses past the grace, casts that ended or never started,
        /// kickers that are gone, casters a tactic stun covers; binds predicted orders to the casts that opened and moves
        /// an unbound one to its cast's due time the timeline reads now; drops old closed records.
        void Sweep(Snapshot const& snapshot, Config const& config);
        /// Adds the planner's new orders (ids, ordinals and the issue time are given here); an unfired order one replaces is
        /// cancelled.
        void Commit(std::vector<Order> orders, uint32 nowMs);
        /// Drops every kick record and the lane's state (the pending changes stay in the board's stream).
        void Clear();

    private:
        BotOrder::Board& _board;
        State& _state;
    };

    /// What an enemy cast that completes costs the party, in members' full healths.
    struct CastCostTerms
    {
        double DamageHealths = 0.0;     // its damage on each member over that member's maximum health, summed
        uint32 Deaths = 0;              // the members it is projected to kill
        double Healed = 0.0;            // the health it gives back to the party's enemies
        double PartyDps = 0.0;          // the party's damage a second on those enemies
        double LossPerSec = 0.0;        // the health the party loses a second, in members' full healths; a second more of the fight costs
                                        // `LEAST_LOSS_PER_SEC` at least
        bool Controls = false;          // it takes a member's control away
        bool UnknownDamage = false;     // it hurts, and no projection of it exists yet
    };
    /// The damage as it is, one more member per projected death, and healing as the time the party needs to deal it again at the
    /// health it loses meanwhile. A term whose rates are not measured yet counts a fixed small amount.
    float CastCost(CastCostTerms const& terms);

    /// The damage of a cast that strikes one member and jumps on, in members' full healths. \a first: its hit on the member it is thrown at;
    /// \a hits: its hit on each living member; \a targets: the members one cast strikes, the first among them (`SpellEffectInfo::ChainTargets`);
    /// \a amplitude: what each jump keeps of the hit before it. No hit costs more than the member's whole health.
    double ChainHealths(double first, std::vector<double> const& hits, uint32 targets, float amplitude);
    inline constexpr double LEAST_LOSS_PER_SEC = 0.1;

    /// The health a heal of \a amount in all gives back to an enemy of \a maxHealth with \a health now, struck for \a damagePerSec: its first part
    /// lands \a landSec from now and the last \a lastsSec later, and the party's damage makes room for it until then. Nothing for an enemy dead by then.
    double HealGain(double health, double maxHealth, double amount, double damagePerSec, double landSec, double lastsSec);
    /// Whether taking a heal over time off an enemy, which gives it \a healLeft more, is worth a global cooldown of a member that deals
    /// \a damagePerGcd in it.
    bool PurgeWorth(double healLeft, double damagePerGcd);

    /// How long an assigned kicker in reach waits after the cast's start: a caster starts its next cast a fixed time after the
    /// interrupt, so a kick late in the cast bar leaves fewer casts to stop. No wait for a channel (it acts from its start), nor
    /// for a kicker whose move (\a moving) takes it out of its reach; the wait ends early enough that a kick that does not come
    /// (`Config::StallMs`) leaves the time to give the cast to another kicker.
    uint32 KickHoldMs(uint32 castMs, bool channel, bool moving);

    /// How much later than \a dueMs, the time the caster's script names, its next cast is expected while the one before it still runs for
    /// \a leftMs: an interrupt keeps the caster off its school for a while after it.
    uint32 NextRepeatWaitMs(uint32 dueMs, uint32 leftMs);

    /// Whether \a casters living casters start casts about as fast as the interrupts with the cooldowns \a cooldownsMs come back:
    /// stuns are then kept for casts.
    bool InterruptsShort(uint32 casters, std::vector<uint32> const& cooldownsMs);

    /// Whether \a order's kicker can kick its open cast now: alive, in reach, its interrupt back, and the cast not so far that a
    /// kicker that could kick would have (`Config::StallMs`, `Config::StallAgeMs`).
    bool CanKickNow(Snapshot const& snapshot, Order const& order, Config const& config);

    /// A cast that costs the party this much of a member's health is grave.
    constexpr float GRAVE_COST = 0.8f;

    /// Whether a reason of the member's own - its burst that is due, a place beyond the healer's reach - keeps it from walking to a cast that
    /// costs the party \a cost: a grave cast costs more than either keeps.
    constexpr bool OwnReasonBars(float cost) { return cost < GRAVE_COST; }

    /// Whether the member of \a reach walks to a cast of \a cost.
    inline bool StepsIn(Reach const& reach, float cost) { return reach.StepIn && (!reach.GraveOnly || !OwnReasonBars(cost)); }

    /// Whether the member of \a reach has the caster in its reach when a cast of \a cost begins that is only expected yet: it stands there, or
    /// a short walk away.
    bool Near(Reach const* reach, float cost);

    /// Whether the pet's interrupt is the one a member kicks with next: it has none of its own, or the pet's is back sooner.
    constexpr bool PetKicks(bool hasOwn, uint32 ownLeftMs, uint32 petLeftMs) { return !hasOwn || petLeftMs < ownLeftMs; }

    /// Whether an open heal, control or deadly cast (\a openDanger 1 to 3) takes the interrupt a member holds for another cast of the same caster
    /// (\a sameCaster) that has not begun: the member stands beside the caster for it, and the expected cast comes after this one at the earliest.
    /// A deadly one goes by its cost: a grave cast (\a expectedCost) that costs more keeps the interrupt.
    bool BeganInstead(bool openAgainstExpected, bool sameCaster, uint8 openDanger, float openCost, float expectedCost, Config const& config);

    /// How far a kicker walks to a cast of \a cost: \a usualYd, to a grave one \a graveYd when that is farther.
    float StepInYd(float cost, float usualYd, float graveYd);

    /// Whether a kicker walks farther than the usual step in: its way leads past no creature that waits (\a wakes) and does not end in a
    /// ground area.
    bool LongWalkMade(bool wakes, bool endsInGround);

    /// Whether an interrupt is kept for a cast due after the party's timeline: a heal or a control (\a danger 1 to 3) and a grave cast. The next
    /// cast of a SmartAI caster is not looked for while the same spell runs (\a open); a script's is.
    bool KeptAhead(bool scripted, int danger, float cost, bool open);

    /// Whether \a a is carried out before \a b by a bot that holds both: the cast that costs more, then the one that ends first.
    bool Before(Order const& a, Order const& b);

    /// Whether \a order's kicker still kicks its open cast in time: as `CanKickNow`, or once its interrupt is back and its walk done.
    bool KicksInTime(Snapshot const& snapshot, Order const& order, Config const& config);

    /// One open cast a stun, incapacitate or fear would stop; \a Held: an interrupt that will be in time is ordered on it.
    struct StopCast
    {
        float Cost = 0.0f;
        bool Held = false;
    };
    /// What a stop on \a covers is worth in members' full healths, 0 when it is not used: it takes a cast no interrupt takes, and
    /// an area stop two casts or more (one alone must cost most of a member's health). The held casts it takes along give
    /// their interrupts back, which counts for a part of their cost.
    float StopWorth(std::vector<StopCast> const& covers, bool area);

    /// How long until the kicker of \a order can kick its cast: its interrupt back and the caster in its reach; UINT32_MAX when it does not get there.
    uint32 KickerAbleMs(Snapshot const& snapshot, Order const& order, Config const& config);

    /// Whether a stop that takes hold \a stopMs after its order goes on a cast of \a cost with \a leftMs left although an interrupt is ordered on
    /// it: the cast is grave, and that interrupt is not able (\a ableMs) before the stop would come too late.
    bool StopBeforeKick(float cost, uint32 leftMs, uint32 stopMs, uint32 ableMs, Config const& config);

    /// The nearest a member that walks to a caster has come, and when it last came nearer.
    struct Approach
    {
        float NearestYd = -1.0f;
        uint32 NearerMs = 0;
        uint32 AskedMs = 0;

        /// Whether the walk leads no nearer (a shut door, a ledge between them): the member stands, \a yd from the caster and out of its reach,
        /// and has come no nearer for STUCK_MS. It is asked only while the member is out of reach: after a pause of AWAY_MS the walk begins anew, since the
        /// member stood in reach until the caster walked on.
        bool Stuck(float yd, bool moving, uint32 nowMs);
        static constexpr uint32 STUCK_MS = 700;
        static constexpr uint32 AWAY_MS = 300;
    };

    /// Whether a cast that ends at \a endMs is left to a stop that is seen to have failed at \a failedMs: an interrupt ordered then still comes
    /// before the cast's last window.
    bool LeftToStop(uint32 endMs, uint32 failedMs, Config const& config);

    /// The new orders for the needs no open order covers. Needs are taken by cost, then by danger, then by end; each goes to the
    /// kicker of its group that stands in range (of those, a non-healer before the healer, then, while a needed caster stands
    /// where only a longer interrupt reaches it, the shortest interrupt reach, then the least interrupt time fired or landed in
    /// the lane's records, then rank order; the healer only for casts of `HealerMaxDanger` or worse), else the first melee step-in in rank
    /// order, else (a cast of `HealerFallbackDanger`) the healer in range, that: is alive, has not failed this cast already, will have its
    /// interrupt back before the cast's last window (its cooldown now and the kicks it is already committed to), and
    /// reaches the caster (in range first, then a melee step-in that arrives in time). A cast predicted from SmartAI timers
    /// (`Need::Timer`) is ordered once its due time is within PredictLeadMs (plus the shortest step-in walk when no kicker
    /// stands in range); before that its kicker is held for it, so the lower casts planned in the same pass do not spend it. The kicker the pull plan assigned
    /// (`Need::Planned`) is asked before the ranked ones and takes the cast when it meets the same tests. A cast whose caster a
    /// tactic stun covers (`BotOrder::StunCoversKick`) gets no order. An open cast whose order's kicker cannot kick now
    /// (`CanKickNow`) is handed to a member that can, or, when it will not in time either (`KicksInTime`), to one whose walk arrives.
    /// A predicted cast whose kicker stands out of reach is handed on the same way before it opens.
    /// An open cast that takes the kicker of a predicted one names that order (`KickFields::Preempts`): it is cancelled. So does any cast
    /// no free kicker reaches that costs at least twice as much as the one a kicker has not kicked yet. A kicker held for a predicted cast is free for an open one that costs as much and
    /// is as dangerous, and once the predicted one is overdue (`Lane::DueSince`) for one that costs half as much. An open cast nobody else takes gets the
    /// interrupt kept for a predicted one that is no heal, control or deadly cast and costs less than twice as much, or for any predicted one
    /// that another member's interrupt covers.
    /// An interrupt is kept for every grave cast that is expected, by a member near its caster (`Near`) where there is one, and a member that alone is
    /// near another grave caster is asked after the others. Such a member gives its interrupt to no lesser cast because one that is far covers for it.
    /// An open cast the pass gave no kicker, and why each kicker of its group was passed over (`name:reason,...`;
    /// reasons dead, no_kick, healer_kept, tried, cooldown, conflict, no_reach, out_of_reach, wait_planned,
    /// cheaper_order: its order on a cheaper cast is given up only when no free kicker reaches this one).
    struct Unassigned
    {
        Need const* What = nullptr;
        std::string Why;
    };
    /// The member whose interrupt the pass keeps for a grave cast that is expected.
    struct Keep
    {
        Need const* What = nullptr;
        ObjectGuid Bot;
        std::string Name;
        bool Near = false;
    };
    /// \a unheld: the predicted casts no interrupt could be kept for; \a keeps: the grave ones it is kept for.
    std::vector<Order> PlanKicks(Snapshot const& snapshot, Lane const& lane, Config const& config,
        std::vector<Unassigned>* unassigned = nullptr, std::vector<Need const*>* unheld = nullptr, std::vector<Keep>* keeps = nullptr);

    /// Whether a stop goes to casts that cost \a cost at most while \a ready stops are left and predicted casts no interrupt is kept for
    /// cost \a unheld each: the last stops wait for the dearer ones of them.
    bool StopSpared(float cost, uint32 ready, std::vector<float> const& unheld);
}

#endif // TRINITYCORE_BOT_KICK_PLANNER_H
