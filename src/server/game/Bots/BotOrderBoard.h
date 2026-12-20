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

#ifndef TRINITYCORE_BOT_ORDER_BOARD_H
#define TRINITYCORE_BOT_ORDER_BOARD_H

#include "Define.h"
#include "BotPullApproach.h"
#include "ObjectGuid.h"
#include <algorithm>
#include <functional>
#include <ranges>
#include <string>
#include <vector>

/// The one order board of an instance: every order the instance controller gives a bot - a kick, a tactic, a group
/// cooldown, an external, a dispel, a soak, a walk-out, a stand - as one record (`Order`) with one id sequence, one state machine, one reason enum and one
/// change stream.
///
/// A record holds the fields every kind has and, in the member of its kind, the fields only that kind uses. The kinds'
/// planners (`BotKickPlan`, `BotTacticPlan`, `BotCooldownPlan`, `BotExternalPlan`) each work on the records of their
/// kind through a lane over this board, and read the others through the cross-kind rules at the end of this header.
///
/// Times are milliseconds on the clock of the record's kind: the kick and tactic records use `getMSTime()`, the group
/// cooldown and external records `GameTime::GetGameTimeMS()`. Every comparison goes through `After` so the 49-day wrap
/// does not matter; no rule compares the times of two kinds that sit on different clocks.
namespace BotOrder
{
    enum class OrderKind : uint8 { Kick, Tactic, GroupCooldown, External, Dispel, Soak, WalkOut, Stand, Spread, Stack, Target, Tank, BattleRes, Defensive, Lust, Keystone, Boon, PullWalk, Recovery };

    /// Issued -> Accepted | Refused -> Fired -> Landed | Missed | Expired, plus Cancelled.
    enum class OrderState : uint8 { Issued, Accepted, Refused, Fired, Landed, Missed, Expired, Cancelled };

    enum class Reason : uint8
    {
        None,
        // refusals (the executor's check, or the controller's for a bot that cannot answer)
        Cooldown, Range, LineOfSight, Direction, Stunned, Silenced, Pacified, Dead, Resource, NotKnown, TargetDead, Busy, Unknown,
        // cancellations and expiry
        CastEnded, CasterDead, OtherInterrupt, OtherOrder, NotCast, TargetGone, WindowClosed, NeedGone, Covered, Deadline,
        // misses (the interrupt effect's, the spell hit's or the aura hook's own result, or no result)
        NotCasting, NotInterruptible, Immune, DiminishImmune, Miss, NoOutcome,
        // an action the bot took with no order (recorded, not ordered)
        Own,
        // a battle res need held back: the dead member lies in a lasting hazard, or the encounter has no charge left
        Hazard, NoCharge,
        // a lust order's member carries an exhaustion aura (Sated, Exhaustion, Temporal Displacement, ...)
        Sated,
        // a dispel held back: the bearer's carried aura has not released its walk-out hold
        Held
    };

    /// The tactic verbs, in `BotEncounter::Tactic`'s values.
    enum class Verb : uint8 { Slow, Root, Stun, Knockback, Grip, Max };
    enum class WindowKind : uint8 { RaidCooldown, GroupDeadly };
    enum class NeedKind : uint8 { Deadly, Asked };

    char const* KindName(OrderKind kind);
    char const* StateName(OrderState state);
    char const* ReasonName(Reason reason);
    char const* VerbName(Verb verb);
    char const* WindowKindName(WindowKind kind);
    char const* NeedName(NeedKind kind);

    /// Issued, Accepted: the action is still to come.
    inline bool IsUnfired(OrderState state) { return state == OrderState::Issued || state == OrderState::Accepted; }
    /// Unfired, or fired with no outcome yet.
    inline bool IsOpen(OrderState state) { return IsUnfired(state) || state == OrderState::Fired; }
    /// The order's bot will not do it; a backup may take it.
    inline bool IsFailed(OrderState state)
    {
        return state == OrderState::Refused || state == OrderState::Missed || state == OrderState::Expired;
    }
    /// \a a is later than \a b on the wrapping millisecond clock.
    inline bool After(uint32 a, uint32 b) { return int32(a - b) > 0; }
    inline int64 Diff(uint32 a, uint32 b) { return int64(int32(a - b)); }

    /// A verb that holds the unit in place for an aura's length (stun, root).
    inline bool IsHold(Verb verb) { return verb == Verb::Stun || verb == Verb::Root; }
    /// A verb that moves the unit (knockback, grip).
    inline bool IsDisplace(Verb verb) { return verb == Verb::Knockback || verb == Verb::Grip; }

    /// The fields of a kick order.
    struct KickFields
    {
        ObjectGuid CastId;              // the enemy cast instance (Spell::m_castId); empty while the cast is predicted
        uint32 KickSpell = 0;           // the bot's interrupt
        uint32 DueMs = 0;               // the cast's (predicted) start
        uint32 EndMs = 0;               // the cast's (predicted) end
        uint32 DeadlineMs = 0;          // fire by: the end minus the last window a kick still lands in
        uint32 ExpireMs = 0;            // the record's end
        uint8 Priority = 5;             // the kick danger rank (1 deadly .. 5)
        uint8 Ordinal = 0;              // the order's place among the kicks planned on its caster (1st, 2nd, ...)
        bool StepIn = false;            // the kicker walks to the caster (a melee kick out of reach)
    };

    /// The fields of a tactic order.
    struct TacticFields
    {
        BotOrder::Verb Verb = BotOrder::Verb::Max;
        uint32 CastMs = 0;              // from the fire to the effect: the cast time and the missile's flight (the order fires this
                                        // much before the hold it follows ends, and its outcome comes this much later)
        uint32 FireAtMs = 0;            // fire no earlier: the end of the hold already on the target (now when none)
        uint32 DeadlineMs = 0;          // fire by
        uint32 CoverEndMs = 0;          // the hold's end the order was timed to (0: the target was free)
        uint8 Link = 0;                 // the order's place in its target's chain (1st, 2nd, ...)
    };

    /// The fields of a group cooldown order.
    struct CooldownFields
    {
        uint64 WindowKey = 0;
        WindowKind Window = WindowKind::RaidCooldown;
        uint32 DriverSpell = 0;
        uint32 WindowStartMs = 0;
        uint32 WindowEndMs = 0;
        uint8 Rank = 0;                 // 0: a party healer, 1: any other member
        uint32 EffectMs = 0;
        uint32 FiredMs = 0;
        bool OutcomeSeen = false;       // the cooldown's aura or heal landed inside the cast call, before the fire
    };

    /// The fields of an external order.
    struct ExternalFields
    {
        std::string TargetName;
        NeedKind Need = NeedKind::Deadly;
        uint32 NeedSinceMs = 0;         // the need this order answers began then (the need's key with the target)
        float ProjectedPct = 100.0f;
        uint32 RecoveryMs = 0;
        uint32 FiredMs = 0;
        bool OutcomeSeen = false;       // the external's aura landed inside the cast call, before the fire
        uint32 Candidates = 0;          // the healers that could take it when it was issued
    };

    /// The fields of a dispel order. The order's `Target` is the bearer and its `Spell` the dispel spell.
    struct DispelFields
    {
        std::string TargetName;
        uint32 Aura = 0;                // the debuff application the order removes (its spell id)
        ObjectGuid AuraCaster;          // and the unit that cast it
        uint8 Type = 0;                 // its dispel type (DispelType)
        uint8 Tier = 0;                 // 0: a healer of the bearer's party, 1: another dispeller of the raid, 2: the bearer itself
        uint32 NeedSinceMs = 0;         // the need this order answers began then (the need's key with the application)
        uint32 FiredMs = 0;
        bool OutcomeSeen = false;       // the dispel's effect ran inside the cast call, before the fire
        Reason Outcome = Reason::None;  // that effect's result (None: the aura was removed)
        uint32 Candidates = 0;          // the dispellers that could take it when it was issued
    };

    /// The fields of a soak order. The order's `Target` is the member the circle forms on (the caster for a circle round
    /// its caster), its `TargetEntry` the caster's entry and its `Spell` the soak cast.
    struct SoakFields
    {
        ObjectGuid Caster;              // the unit casting the soak
        ObjectGuid CastId;              // its cast instance (Spell::m_castId)
        float X = 0.0f;                 // the circle's centre when the order was issued
        float Y = 0.0f;
        float Radius = 0.0f;
        uint32 LandMs = 0;              // the cast's end: the hit lands then
        uint8 Rank = 0;                 // the soaker's place by distance (1st nearest ...); 0 for the marked member
        uint8 Planned = 0;              // the hits the planner chose for the cast (the marked member included)
        bool Marked = false;            // the order's bot is the member the circle forms on: it holds still
        float DistanceYd = 0.0f;        // the bot's distance from the centre when the order was issued
    };

    /// The place a position order (`WalkOut`, `Stand`, `Spread`, `Stack`) gives its bot.
    enum class PositionRole : uint8 { WalkOut, Tank, Melee, Ranged, Healer, Spread, Stack, Pair };
    char const* PositionRoleName(PositionRole role);

    /// The fields of a position order. A walk-out's `Target` is the caster and its `Spell` the walk-out cast; a stand's
    /// `Target` is the boss; a spread's or a stack's `Target` is the member carrying the aura (the spread's own bot) and its
    /// `Spell` the aura, whose expiry lands `AreaSpell` round the bearer.
    struct PositionFields
    {
        PositionRole Role = PositionRole::WalkOut;
        ObjectGuid CastId;              // a walk-out's cast instance (Spell::m_castId)
        float X = 0.0f;                 // the spot
        float Y = 0.0f;
        float ToleranceYd = 3.0f;       // the bot stands within this of the spot: reached
        uint32 DeadlineMs = 0;          // reach by: the outcome is read from the bot's position then
        float Bearing = 0.0f;           // a stand's bearing from the no-go centre (a melee slot: its turn off the boss's back)
        float RadiusYd = 0.0f;          // a stand's distance from the no-go centre (a melee slot: from the boss)
        uint8 Slot = 0;                 // the bot's place among the members of its role (0 first)
        uint8 Of = 0;                   // the members of its role
        bool Edge = false;              // a walk-out to the arena's edge: the spot is held until the cast's last impact
        float TravelYd = 0.0f;          // from the bot to the spot when the order was issued
        float ClearYd = 0.0f;           // a walk-out spot's distance to the nearest other member when it was issued
        ObjectGuid Other;               // a pair stand's second boss (`Target` is the first)
        float Z = 0.0f;                 // a pair stand's floor at the spot
        // Spread and stack orders: `CastId` is the aura's cast instance and `DeadlineMs` its expiry (the area lands then).
        uint32 AreaSpell = 0;           // the area spell the aura's expiry lands round the bearer
        float AreaYd = 0.0f;            // its radius
        bool LandSeen = false;          // the area landed (its first hit was reported) while the order was open
        float LandX = 0.0f;             // the bot's position when the area landed
        float LandY = 0.0f;
        uint16 Hits = 0;                // the area's hits on members within its reach of the bearer at the landing
        uint16 OtherHits = 0;           // of them, the hits on members other than the bearer (a spread's are the damage it let through)
    };

    /// What a tank order asks of its tank.
    enum class TankRole : uint8
    {
        Hold,       // keep the order's boss: the tank's target while the order is open
        Taunt,      // taunt the order's boss off `From`
        Soak,       // stand in the boss's announced impact at (X, Y) until it lands
        Home        // wait at (X, Y), within reach of the boss's home, while the script holds it away
    };
    char const* TankRoleName(TankRole role);

    /// The fields of a tank order. The order's `Target` is the boss.
    struct TankFields
    {
        TankRole Role = TankRole::Hold;
        std::string BossName;
        ObjectGuid From;                // a taunt: the tank the boss is on
        std::string FromName;
        uint8 FromStacks = 0;           // a taunt: the swap aura's stacks `From` carries for the boss
        std::string Why;                // a taunt: stacks | one_boss_each | held (a boss with no tank of the party) | opening
        float CloseYd = 0.0f;           // a taunt of a boss that holds its ground: from inside its melee reach less this
        float X = 0.0f;                 // a soak's impact or a home's spot
        float Y = 0.0f;
        float Radius = 0.0f;            // a soak: the impact's radius, and the share of it the tank stands within
        float Share = 0.5f;
        uint32 Key = 0;                 // a soak: the impact's announcement (`BotHazard::PendingImpactInfo::Spot`)
        uint32 LandMs = 0;              // a soak: when the impact lands
        uint32 DeadlineMs = 0;          // a taunt: cast by; a soak: the set's end (its last impact and the gap)
        float LandYd = -1.0f;           // a soak: the tank's distance from the impact when it landed (-1: not read)
    };

    /// What a target order asks of its damage dealer.
    enum class TargetRole : uint8
    {
        Focus,      // the party's focus: the unit every dealer not given another target damages
        Add,        // a share of a walking add: the dealers sized to kill it before it reaches the boss's home
        Hold,       // no damage on the order's target (it takes none now, or its death must wait)
        Guard       // a melee kicker on a caster no member stands next to, so its casts open within a kick's reach
    };
    char const* TargetRoleName(TargetRole role);

    /// The fields of a target order. The order's `Target` is the unit to damage (to leave alone for `Hold`).
    struct TargetFields
    {
        TargetRole Role = TargetRole::Focus;
        std::string TargetName;
        uint64 Damage = 0;              // what the bot dealt to the target while it held the order (its executor's count)
        uint32 FirstDamageMs = 0;       // when that damage began (0: none yet)
        uint32 NeedRate = 0;            // Add: the damage a second the add's share must deal
        uint32 EtaMs = 0;               // Add: the add's time left before it reaches the boss's home when the order was issued
        uint8 Share = 0;                // the order's place among the dealers given the same target (1st, 2nd, ...)
    };

    /// The member's role a battle res order ranks its target and its raiser by.
    enum class MemberRole : uint8 { Tank, Healer, Damage };
    char const* MemberRoleName(MemberRole role);

    /// The fields of a battle res order. The order's `Target` is the dead member and its `Spell` the raiser's battle res.
    struct BattleResFields
    {
        std::string TargetName;
        MemberRole TargetRole = MemberRole::Damage;
        MemberRole RaiserRole = MemberRole::Damage;
        uint32 DiedMs = 0;              // when the target died (the need's key with the target)
        uint32 Charges = 0;             // the encounter's charges when the order was issued
        uint32 InFlight = 0;            // the charges other open orders and pending requests held then
        uint32 FiredMs = 0;
        uint32 Candidates = 0;          // the raisers that could take it when it was issued
        uint32 Dead = 0;                // the dead members waiting when it was issued
    };

    /// The fields of a defensive order: the member's own defensive timed to a predicted hit. The order's `Target` is the
    /// member (the order's bot) and its `Spell` the defensive.
    struct DefensiveFields
    {
        ObjectGuid Caster;              // the predicted hit's caster
        uint32 DriverSpell = 0;         // and its ability
        uint32 LandMs = 0;              // when the hit lands (as last predicted)
        uint32 FireAtMs = 0;            // fire no earlier: the defensive stands when the hit lands
        uint32 DeadlineMs = 0;          // fire by: the hit's landing
        float ProjectedPct = 100.0f;    // the member's projected lowest health with no defensive
        uint32 DurationMs = 0;          // the defensive's aura length
        uint32 RecoveryMs = 0;          // its cooldown
        uint32 FiredMs = 0;
        float LowestPct = 100.0f;       // the member's lowest health from the issue to two seconds past the landing
        bool Died = false;              // the member died in that window
    };

    /// The fields of a lust order: the member casts its Bloodlust or equal (the order's `Spell`) at the pull plan's moment.
    /// The order's `Target` is the boss. Times are `getMSTime()`, the pull plan's clock.
    struct LustFields
    {
        uint32 PullMs = 0;              // the pull
        uint32 PlanAtMs = 0;            // the plan entry's moment, from the pull
        uint32 FireAtMs = 0;            // fire no earlier: the pull plus the plan's moment
        uint32 DeadlineMs = 0;          // fire by
        uint32 FiredMs = 0;
        uint32 Buffed = 0;              // the party's members carrying the raid haste aura when it landed
        uint32 Candidates = 0;          // the members that could cast one when the order was issued
    };

    /// What a keystone order asks of its member (`BotKeystoneOrders`): the walk to the Font of Power, a party buff, the
    /// carried consumables, eating and drinking to full, the leader's ready check and countdown, the member's answer to the
    /// ready check and the holder's insert.
    enum class KeystoneStep : uint8 { Walk, Buff, Consume, Eat, Drink, ReadyCheck, Answer, Countdown, Insert };
    char const* KeystoneStepName(KeystoneStep step);

    /// The fields of a keystone order. A buff's `Spell` is the party buff; a walk's and an insert's `Target` the Font.
    struct KeystoneFields
    {
        KeystoneStep Step = KeystoneStep::Walk;
        float X = 0.0f;                 // a walk: the spot by the Font
        float Y = 0.0f;
        float Z = 0.0f;
        float ReachYd = 0.0f;           // a walk: the member stands within this of the Font
        uint32 FireAtMs = 0;            // an insert: the countdown's end (getMSTime())
        bool Ready = false;             // an answer: ready or not
        std::string Detail;             // what the member lacked when the order was issued
        uint32 TryMs = 0;               // the executor's last attempt (getMSTime())
        uint32 Tries = 0;
    };

    /// The fields of a boon order (`BotBoonOrders`): the member walks to a guide boon's spawn, takes its form spell when it
    /// does not meet the use, and uses it. The order's `TargetEntry` is the used entry and its `Spell` the form spell (0: none).
    struct BoonFields
    {
        uint32 BossEntry = 0;           // the guide step's boss the boon is used before
        uint8 UseType = 0;              // 1 gameobject, 2 creature
        uint64 SpawnKey = 0;            // the spawn's key in the run's boon state (type << 56 | spawn id)
        uint64 SpawnId = 0;
        uint32 FormSpell = 0;           // the boon's form spell (taken when the member does not meet the use)
        float X = 0.0f;                 // the spawn's point
        float Y = 0.0f;
        float Z = 0.0f;
        uint32 Aura = 0;                // the aura the use gives the party
        bool Meets = false;             // the member met the use when it was picked (else it takes the form first)
        uint32 Try = 0;                 // the order's place among the uses of the spawn (1st, 2nd, ...)
        uint32 TryMs = 0;               // the executor's last attempt (getMSTime())
        uint32 FiredMs = 0;             // the use was executed
        uint32 Lacking = 0;             // the members without the aura when it was issued
        bool Counted = false;           // the controller counted the order among the spawn's tries
        bool AtStand = false;           // used in the fight at a chained gather's party stand beside the spawn
    };

    /// The fields of a pull-walk order (`BotPullApproachOrders`): the puller walks the leg's waypoints, then opens the pull
    /// on the order's `Target` (`Open`) or draws it (auto attack and the walk into it) for the chained gather. `Hold`: the
    /// leg has no way round now and the puller stands until the controller plans it again.
    struct PullWalkFields
    {
        uint32 PullN = 0;
        uint32 Leg = 0;
        uint32 Legs = 0;
        std::vector<BotPullApproach::WalkPoint> Waypoints;
        uint32 Next = 0;                // the next waypoint (the executor's)
        uint32 MovedIdx = UINT32_MAX;   // the waypoint its last point move went to
        bool Open = false;
        bool Hold = false;
        uint32 ArrivedMs = 0;           // the waypoints were walked (getMSTime())
    };

    /// What a recovery order asks of its member (`BotRecoveryOrders`): a dead member waits for a battle resurrection or a
    /// resurrection, or releases (`Dead`, the call in `Call`); a released member walks the cleared route back (`RunBack`);
    /// a living member walks to the regroup point and holds there until the party resumes (`Regroup`).
    enum class RecoveryStep : uint8 { Dead, RunBack, Regroup };
    char const* RecoveryStepName(RecoveryStep step);

    /// The fields of a recovery order.
    struct RecoveryFields
    {
        RecoveryStep Step = RecoveryStep::Dead;
        uint8 Call = 0;                 // a `Dead` order's `BotRecoveryRules::DeathCall`
        bool Wipe = false;              // the order belongs to a wipe's recovery
        float X = 0.0f;                 // the regroup point
        float Y = 0.0f;
        float Z = 0.0f;
        uint32 RouteAt = 0;             // a run-back's next route point
        uint32 RouteGoal = 0;           // and the route point of the regroup
        uint32 RouteSize = 0;           // the route's points when the order was issued (0: no route, a straight walk)
        uint32 WalkMs = 0;              // the executor's last walk (getMSTime())
        uint32 WalkTarget = 0xFFFFFFFF; // and the route point it walked to
        float BestYd = 0.0f;            // the run-back's nearest approach to its waypoint and when it improved: a stall
        uint32 BestMs = 0;              // skips the waypoint
        uint32 WipeHeldMs = 0;          // a wipe's run-back held while living members fight (getMSTime(); 0: not held)
        std::string Detail;
    };

    struct Order
    {
        uint64 Id = 0;                  // one sequence for every kind
        OrderKind Kind = OrderKind::Kick;
        ObjectGuid Bot;                 // the executor; on an `Own` record the bot that acted
        std::string BotName;
        ObjectGuid Party;
        ObjectGuid Target;              // the caster to kick, the add to control, the member to cover (empty: none)
        uint32 TargetEntry = 0;
        uint32 Spell = 0;               // the enemy cast of a kick; the bot's ability otherwise
        OrderState State = OrderState::Issued;
        Reason Why = Reason::None;
        uint32 IssuedMs = 0;
        uint32 StateMs = 0;             // when the order entered its state
        uint8 Attempt = 0;              // reassignments of the same cast, link, window or need before this order
        uint64 Replaces = 0;            // the order this one reassigns
        // The pull plan entry the order carries out (`BotPullPlan`), stamped at its issue by the board's linker: 0 with
        // `PlanVersion` set is an order no entry planned; `PlanVersion` 0 is an order of a party with no plan.
        uint32 PlanEntry = 0;
        uint32 PlanVersion = 0;
        bool PlanSameBot = false;       // the entry assigned this order's bot (false: another bot, or none)

        KickFields Kick;
        TacticFields Tactic;
        CooldownFields Cooldown;
        ExternalFields External;
        DispelFields Dispel;
        SoakFields Soak;
        PositionFields Position;
        TargetFields Pick;
        TankFields Tank;
        BattleResFields Res;
        DefensiveFields Defense;
        LustFields Lust;
        KeystoneFields Key;
        BoonFields Boon;
        PullWalkFields Walk;
        RecoveryFields Recovery;
    };

    /// One state change, as the order stood after it.
    using Change = Order;

    struct OfKind
    {
        OrderKind Kind;
        bool operator()(Order const& order) const { return order.Kind == Kind; }
    };

    class Board
    {
    public:
        std::vector<Order> const& All() const { return _orders; }
        /// The records of one kind, in issue order.
        auto Of(OrderKind kind) { return _orders | std::views::filter(OfKind{ kind }); }
        auto Of(OrderKind kind) const { return _orders | std::views::filter(OfKind{ kind }); }

        Order* Find(uint64 id);
        Order const* Find(uint64 id) const;

        /// The executor's answer: Issued -> Accepted, or Issued/Accepted -> Refused{reason}. The same call for every kind.
        bool Ack(uint64 id, Reason refusal, uint32 nowMs);

        /// Moves \a order to \a state and records the change.
        void SetState(Order& order, OrderState state, Reason why, uint32 nowMs);
        /// Adds \a order with the next id and no state change (a record of an action taken with no order); returns it.
        Order& Add(Order order);
        /// Adds \a order as Issued at \a nowMs with the next id; returns it.
        Order& Issue(Order order, uint32 nowMs);
        /// Drops every record \a drop is true for.
        template<typename Pred>
        void EraseIf(Pred drop) { std::erase_if(_orders, drop); }

        /// The state changes since the last call, in order.
        std::vector<Change> TakeChanges();
        bool HasChanges() const { return !_changes.empty(); }

        void Clear() { _orders.clear(); _changes.clear(); _refusals.clear(); }

        /// Called with every order `Issue` adds, before its change is recorded: the pull plan's link (`BotPullPlan`).
        void SetLinker(std::function<void(Order&)> linker) { _linker = std::move(linker); }
        /// Called with every state change as `SetState` records it: the controller's chat view (`BotOrderChat`).
        void SetObserver(std::function<void(Change const&)> observer) { _observer = std::move(observer); }
        /// The orders refused since the last call (a refusal re-plans the pull plan), as they stood then.
        std::vector<Order> TakeRefusals();

    private:
        std::vector<Order> _orders;
        std::vector<Change> _changes;
        std::vector<Order> _refusals;
        std::function<void(Order&)> _linker;
        std::function<void(Change const&)> _observer;
        uint64 _nextId = 1;
    };

    // ---- the rules between kinds -----------------------------------------------------------------------------------

    /// Whether \a bot holds an unfired (Issued, Accepted) tactic, group cooldown or external order of a kind other than
    /// \a own: such a bot is busy for the planner of \a own. Kick orders (interrupts, off the global cooldown), soak,
    /// walk-out, stand, spread and stack orders (where the bot stands, not what it casts), target orders (what the bot
    /// damages between its other actions), defensive orders (the bot's own defensive, off the global cooldown) and the
    /// out-of-combat keystone, boon and pull-walk orders neither make a bot busy nor are blocked by this rule.
    bool BusyForOtherKind(Board const& board, ObjectGuid bot, OrderKind own);

    /// Whether a tactic stun order covers the kick of a cast on \a caster that must be fired by \a deadlineMs: a stun
    /// that is Fired with its outcome pending, Landed with its hold still on \a caster (\a held), or Accepted and
    /// landing before the deadline (FireAtMs + CastMs). Both times are `getMSTime()`.
    bool StunCoversKick(Board const& board, ObjectGuid caster, uint32 deadlineMs, bool held);
}

#endif // TRINITYCORE_BOT_ORDER_BOARD_H
