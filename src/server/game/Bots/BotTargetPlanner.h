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

#ifndef TRINITYCORE_BOT_TARGET_PLANNER_H
#define TRINITYCORE_BOT_TARGET_PLANNER_H

#include "BotOrderBoard.h"
#include "Define.h"
#include "ObjectGuid.h"
#include <map>
#include <string>
#include <utility>
#include <vector>

/// The target lane of the instance's order board (`BotOrder::Board`): which enemy each damage dealer of a run party
/// damages during an encounter.
///
/// Per party and plan, from the engaged encounter's units (`bot_encounter_unit`):
///   * the focus is the first living priority add that is not a walking add (the lowest `idx`, then the one summoned
///     first: they die one at a time), else the boss; a unit that takes no damage now (the boss under its shield aura)
///     is never the focus;
///   * each walking add (`spread`) is a split: in order of its arrival at the boss's home, it is given the dealers whose
///     damage rate together kills it before it arrives (its health over the time left, times a margin; at least one
///     dealer, at most `MaxPerAdd`). Dealers already on it are kept first, then ranged dealers that reach it from where
///     they stand, nearest first, then the nearest others. While the focus is a priority add (the unit whose death ends
///     the phase and stops the adds that rise while it lives), a walking add gets at most `MaxPerAddWhileFocusAdd`;
///   * a priority add standing away from the bosses (more than `MeleeAddGapYd` between its body and every damageable boss's
///     body) while a boss takes damage and the adds are no shield of it is the focus of the ranged dealers only: the melee
///     dealers stay on the bosses, split as below;
///   * every other dealer stays on the focus; while the focus is a boss and other bosses of the encounter stand within
///     `BossSplitGapYd` of it (their bodies, so one melee spot and one area spell reach them all), the dealers are split
///     between those bosses by damage rate in proportion to each boss's health left, so they die together and every
///     area spell lands on all of them. A dealer keeps its boss while its boss's rate stays within `BossSplitTolerance`
///     of its share; the healers take the one with the most health left;
///   * a unit that takes no damage now has a hold order for the dealers with no other target.
/// A trash fight (`Party::Trash`, no encounter engaged) has only the guide's kill-first creatures that fight the party, as
/// priority adds: every dealer takes the first, the tank only while it tanks nothing else, the healers keep healing; and
/// the casters whose casts heal or crowd-control (`Guard`): each is given the nearest melee dealer with an interrupt (the one
/// on it keeps it; a guard with a `Handler` goes only to that member), before the walking adds and the focus.
/// A dealer holds at most one open order. It acknowledges on its next tick (`Accepted`, or `Refused` with the reason the
/// executor found: dead, stunned, out of range, the target dead); a dealer that refused a target is not ordered to it again
/// for `RetryHoldMs`, and its slot on an add goes to the next candidate as a reassignment. The order's outcome is the
/// damage its bot dealt to the target while it held it: `Fired` at the first damage, `Landed` when it closes with damage,
/// `Missed` when it closes with none.
///
/// Nothing here reads the world: the instance controller builds a `Snapshot` on the instance map's worker
/// (`BotTargetOrders::Plan`), the executor (`BotAI::RunTargetOrder`) acknowledges and reports its damage, and
/// `ResolvePartyAssistTarget` damages the accepted order's target. Times are `getMSTime()` milliseconds.
namespace BotTargetPlan
{
    using BotOrder::After;
    using BotOrder::Diff;
    using BotOrder::IsOpen;
    using BotOrder::IsUnfired;
    using BotOrder::Order;
    using BotOrder::OrderKind;
    using BotOrder::OrderState;
    using BotOrder::Reason;
    using BotOrder::TargetRole;

    enum class UnitKind : uint8 { Boss, Priority, Walking, Guard };

    /// One enemy of the engaged encounter.
    struct Enemy
    {
        ObjectGuid Guid;
        uint32 Entry = 0;
        std::string Name;
        UnitKind Kind = UnitKind::Boss;
        int32 Rank = 0;                 // the priority add's `idx` (the boss: 0)
        uint64 SpawnOrder = 0;          // its guid counter: the one summoned first is lower
        uint64 Health = 0;
        uint64 MaxHealth = 0;
        bool NoDamage = false;          // it takes no damage now (the boss under the encounter's shield aura)
        float EtaSec = 0.0f;            // Walking: seconds before it reaches the boss's home (0: there, or not moving)
        float X = 0.0f;
        float Y = 0.0f;
        float CombatReach = 0.0f;
        ObjectGuid Handler;             // Guard: the only member given it (a stand's tagger for a caster outside the
                                        // stand's pack); empty: the nearest melee member with an interrupt
    };

    /// One enemy a dealer reaches, and how.
    struct Reach
    {
        ObjectGuid Enemy;
        float DistanceYd = 0.0f;
        bool FromSpot = false;          // within its attack reach from where it stands (a caster's cast range, a melee's swing)
    };

    /// A member's role for the target lane: dealers take the focus and the add split; a healer's damage goes only on the
    /// focus; a tank takes the focus only while the focus is a priority add and it tanks no other enemy.
    enum class MemberRole : uint8 { Dealer, Healer, Tank };

    /// One member that may be ordered.
    struct Dealer
    {
        ObjectGuid Bot;
        std::string Name;
        MemberRole Role = MemberRole::Dealer;
        ObjectGuid Tanking;                 // a tank: the enemy whose victim it is (kept: no order moves it off)
        bool Alive = true;
        bool CanAct = true;             // not stunned, feared, confused or pacified
        bool Ranged = false;
        bool Kicks = false;             // it has an interrupt
        float RatePerSec = 0.0f;        // its measured damage a second in this fight (0: not measured yet)
        std::vector<Reach> Reaches;     // every enemy of the encounter, with its distance
    };

    struct Party
    {
        ObjectGuid Guid;
        uint32 Encounter = 0;
        bool BossThrough = false;       // the strategy: no dealer is given a walking add, every dealer stays on the focus
        bool AddShield = false;         // the encounter's priority adds shield its boss (`shield` aura): every dealer takes them
        bool Trash = false;             // no encounter: the enemies are the guide's kill-first creatures fighting the party
                                        // (priority adds by their place in the guide); the healers are not ordered
        std::vector<Enemy> Enemies;
        std::vector<Dealer> Dealers;

        Enemy const* FindEnemy(ObjectGuid guid) const;
        Dealer const* FindDealer(ObjectGuid bot) const;
    };

    struct Snapshot
    {
        uint32 NowMs = 0;
        std::vector<Party> Parties;     // the parties fighting an encounter this tick

        Party const* FindParty(ObjectGuid guid) const;
    };

    struct Config
    {
        uint32 AckTimeoutMs = 1500;     // an order not acknowledged within this: refused{unknown}
        uint32 RetryHoldMs = 4000;      // a dealer that refused a target is not ordered to it again this long
        float ReactionSec = 2.0f;       // the time a dealer needs to turn, walk and cast at a new add
        float MinSec = 4.0f;            // the least time an add is sized for
        float Margin = 1.0f;            // the add's need counts this much over its health a second
        uint32 MaxPerAdd = 5;
        uint32 MaxPerAddWhileFocusAdd = 1;  // while the focus is a priority add (it ends the phase), a walking add gets this many
        float DefaultRatePerSec = 0.0f; // a dealer with no measured rate counts the party's median, else this
        float BossSplitGapYd = 10.0f;   // bosses whose bodies (centres less both combat reaches) lie this close share the dealers
        float BossSplitTolerance = 0.1f; // a boss's dealers move only while its damage rate is off its share by this much of the whole
        float MeleeAddGapYd = 10.0f;    // a priority add whose body lies farther than this from every boss's body that takes damage
                                        // is the ranged dealers' focus; the melee dealers stay on those bosses (no `AddShield`)
        uint32 KeepMs = 60000;          // a closed record stays this long
    };

    /// What the strategy choice reads (see `ChooseStrategy`). Percentages are of a member's maximum health.
    /// The raid's health over a projected fight, every quantity a share of a member's maximum health (the raid's mean
    /// member): a damage over time and a direct hit for every add event (a rite under boss-through, a death's blight under
    /// the split), the damage taken besides, and the healing.
    struct HealthCurveInput
    {
        float HorizonSec = 0.0f;            // the projection's end (the projected kill or the phase's end)
        float RaidHealthPct = 100.0f;       // the living members' mean health now
        float SpreadPct = 0.0f;             // that mean minus the lowest living member's health now
        float BaseTakenPctPerSec = 0.0f;    // the damage taken a second besides the add events (measured on this pull)
        float HealPctPerSec = 0.0f;         // the healers' capacity a second (their highest measured rate on this pull)
        float ManaSec = 1e9f;               // when the healers run out of mana at their measured spend
        float ManaOutShare = 0.3f;          // the share of the capacity left without mana (regeneration)
        std::vector<float> EventSec;        // the add events, seconds from now
        float BurstPct = 0.0f;              // each event's direct hit
        float DotPctPerTick = 0.0f;         // its damage over time: per stack and tick, the tick, the duration (refreshed by
        float DotTickSec = 1.0f;            // every new stack) and the stack cap
        float DotSec = 0.0f;
        uint32 DotMaxStacks = 1;
        std::vector<std::pair<float, float>> CooldownSec;   // the planned raid cooldowns' effects (start, end), seconds from now
        float CooldownBoost = 0.5f;         // the capacity a raid cooldown adds while it lasts, a share of the healers' rate
    };

    struct HealthCurve
    {
        float PeakTakenPctPerSec = 0.0f;    // the highest damage taken a second, over a 5 s window
        float PeakAtSec = 0.0f;
        float CapacityAtPeakPctPerSec = 0.0f;
        float SustainedAtPeakPctPerSec = 0.0f;  // the peak window's damage taken a second without the direct hits
        float LowestHealthPct = 100.0f;     // the projected lowest mean health, and its lowest member (minus the spread now)
        float LowestAtSec = 0.0f;
        float LowestMemberPct = 100.0f;
        float ManaOutSec = 0.0f;            // when the healers run out of mana, 0 when not before the horizon
        uint32 MaxStacks = 0;
        bool SustainOk = true;              // the capacity covers the damage over time and the rest, by SustainMargin, all along
        bool FloorOk = true;                // the lowest member stays above the floor
    };

    struct HealthCurveConfig
    {
        float SustainMargin = 1.1f;
        float FloorPct = 30.0f;
        float WindowSec = 5.0f;
    };

    /// The raid's projected health from now to `HorizonSec` in 1 s steps: each second takes the base damage, the direct hits
    /// of the events in it and the stacks of their damage over time, and heals at the capacity (cut to `ManaOutShare` once
    /// the mana runs out, raised by a raid cooldown while it lasts), the mean health capped at 100.
    HealthCurve ProjectHealth(HealthCurveInput const& input, HealthCurveConfig const& config);

    struct StrategyInput
    {
        float PriorRatePerSec = 0.0f;   // the party's damage a second expected before the pull (`BotTargetPrior`)
        float MeasuredRatePerSec = 0.0f;    // and measured on this pull so far
        float MeasuredWeight = 0.0f;    // 0..1: how far the measured rate replaces the prior
        float RaidRatePerSec = 0.0f;    // the projected rate: set by `ChooseStrategy` from the two above when 0
        double WorkLeft = 0.0;          // the health the party still has to take off before the kill
        float Energy = 0.0f;            // the boss's energy now, and its maximum (full energy: its enrage)
        float MaxEnergy = 0.0f;
        float EnergyPerSec = 0.0f;      // its energy gain a second with no add arriving
        float EnergyPerAdd = 0.0f;      // the energy an arriving walking add gives it
        uint32 AddsWalking = 0;         // the walking adds alive now
        uint32 AddsPerWave = 0;         // a wave of walking adds, and how often one comes
        float WaveEverySec = 0.0f;
        /// The health curves: the walking adds arriving (`ChooseStrategy` sets `HorizonSec`; its events are the arrivals
        /// before it) and killed on the way (its events the deaths). Boss-through needs its curve's both tests.
        HealthCurveInput BossCurve;
        HealthCurveInput SplitCurve;
        /// The healing test of boss-through over the projected kill (0: not projected): the healers' projected healing a
        /// second (gross, their mana included) against the raid's projected damage taken a second with the walking adds'
        /// rites (the damage besides them, each active rite stack's rate, each rite's direct hit spread over the kill).
        float HealPerSec = 0.0f;
        float TakenPerSec = 0.0f;
    };

    struct StrategyVerdict
    {
        bool BossThrough = false;
        float KillSec = 0.0f;
        float Arrivals = 0.0f;          // walking adds projected to reach the boss's home by the kill
        float EnergyAtKill = 0.0f;
        float RiteRatePerSec = 0.0f;    // the projected arrivals a second (each a rite and its energy)
        float RageSec = 0.0f;           // the projected time to full energy (the boss's enrage)
        float MarginSec = 0.0f;         // RageSec - KillSec * (1 + KillMargin)
        char const* Why = "";
        bool HealOk = true;             // HealPerSec >= TakenPerSec * HealMargin, or nothing projected
        bool CurveGates = true;         // the health curve's tests decide too (StrategyConfig::GateOnHealing)
        HealthCurve BossCurve;
        HealthCurve SplitCurve;
    };

    struct StrategyConfig
    {
        float KillMargin = 0.2f;        // the projected kill counts this much longer against the time to full energy: the
                                        // raid's rate varies about 20% between the pulls of one build
        float MaxKillSec = 300.0f;      // a projection longer than this is no projection
        bool GateOnHealing = true;      // the health curve's tests decide boss-through too (off: only reported)
        /// Boss-through needs the projected healing this much over the projected damage taken. The healing model's
        /// leave-one-pull-out check (tools/dps-model check --metric healing, raid finder Nek'zali) puts 78% of the raid's
        /// pulls within 15% of the projection (mean absolute error 9.9%, about 0.8 of a 12% standard deviation): 1.15
        /// keeps a raid whose healing falls one such error short of its projection off boss-through.
        float HealMargin = 1.15f;
        HealthCurveConfig Curve;
    };

    /// Boss-through (leave the walking adds to reach the boss's home, every dealer on the focus) when the projected kill
    /// (the health left to take off over the projected rate) times (1 + KillMargin) comes before the boss's full energy at
    /// the projected rite rate (the walking adds alive arrive, then a wave every WaveEverySec), and its health curve's
    /// healing and floor tests pass (when `GateOnHealing`), and the projected healing covers the projected damage taken by
    /// `HealMargin` (when projected); otherwise the add split. A pull with no damage rate splits.
    StrategyVerdict ChooseStrategy(StrategyInput const& input, StrategyConfig const& config);

    struct HysteresisConfig
    {
        float SwitchMarginSec = 5.0f;   // a known strategy changes only once the margin is this far past 0
        float SettleSec = 20.0f;        // and, this early in the fight, only with this much of the rate measured
        float SettleWeight = 0.5f;
    };

    /// The strategy kept after \a verdict: the verdict when none is known; else the current one until the margin crosses
    /// `SwitchMarginSec` the other way or (to the split) a health test fails, and never in the first `SettleSec` of the fight
    /// while the measured weight is under `SettleWeight`. \a why names the reason of a hold.
    bool KeepStrategy(bool known, bool current, StrategyVerdict const& verdict, float fightSec, float measuredWeight,
        HysteresisConfig const& config, char const*& why);

    /// A dealer that refused a target: not ordered to it again until `UntilMs`; `OrderId` waits for its reassignment.
    struct Refusal
    {
        ObjectGuid Bot;
        ObjectGuid Target;
        uint32 UntilMs = 0;
        uint64 OrderId = 0;
        uint8 Attempt = 0;
        bool Replaced = false;
    };

    struct State
    {
        std::vector<Refusal> Refusals;                  // bot-state: owner State
        std::vector<ObjectGuid> Parties;                // bot-state: owner State
    };

    /// The target records of a board.
    class Lane
    {
    public:
        Lane(BotOrder::Board& board, State& state) : _board(board), _state(state) { }

        BotOrder::Board const& Board() const { return _board; }
        auto Orders() const { return std::as_const(_board).Of(OrderKind::Target); }
        State const& Lanes() const { return _state; }

        /// The open order \a bot holds (null: none).
        Order const* OpenOrderOf(ObjectGuid bot) const;
        /// The executor's report: \a bot's open order \a id has \a damage dealt to its target so far.
        void ReportDamage(uint64 id, uint64 damage, uint32 nowMs);
        /// The executor's answer (`Reason::None`: accepted).
        void Ack(uint64 id, Reason refusal, uint32 nowMs);

        /// The controller's sweep before a plan: ack timeouts, fired at the first damage, orders whose bot or target is
        /// gone close with their outcome, refusals noted for the planner.
        void Sweep(Snapshot const& snapshot, Config const& config);
        /// Applies a plan: orders kept as they are, closes the ones the plan no longer has (their outcome from the
        /// damage), issues the new ones. A party not in \a snapshot has its orders closed.
        void Commit(Snapshot const& snapshot, std::vector<Order> const& plan, Config const& config);
        /// Whether the last plan covered \a party.
        bool Planned(ObjectGuid party) const;

        /// The terminal state an open order closes with: `Landed` when its bot dealt damage on the target, else `Missed`.
        void Close(Order& order, Reason why, uint32 nowMs);

    private:
        BotOrder::Board& _board;
        State& _state;
    };

    /// The plan: per dealer of each party in \a snapshot, the order it should hold (see the namespace). An order whose
    /// bot already holds the same target and role is returned with that order's id; a new one has id 0 and, when it takes
    /// a refused dealer's place, `Replaces` and `Attempt` set.
    std::vector<Order> Plan(Snapshot const& snapshot, Lane const& lane, Config const& config);

    /// The focus of \a party (null: none takes damage).
    Enemy const* FocusOf(Party const& party);
    /// The bosses that share the dealers with the focus boss (`BossSplitGapYd`), the focus among them; empty when fewer than two.
    std::vector<Enemy const*> SplitBosses(Party const& party, Enemy const& focus, float gapYd);
}

#endif // TRINITYCORE_BOT_TARGET_PLANNER_H
