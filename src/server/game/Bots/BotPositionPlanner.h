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

#ifndef TRINITYCORE_BOT_POSITION_PLANNER_H
#define TRINITYCORE_BOT_POSITION_PLANNER_H

#include "BotOrderBoard.h"
#include "Define.h"
#include "ObjectGuid.h"
#include <functional>
#include <string>
#include <utility>
#include <vector>

/// The positions lane of the instance's order board (`BotOrder::Board`): where the members of a party stand for an
/// encounter's stand rule (`bot_encounter.stand_*`) and where the target of a walk-out cast (`bot_encounter_walk_out`)
/// walks to.
///
/// A walk-out need is one walk-out cast in progress at a member. The planner gives that member one `WalkOut` order: the
/// spot and the cast's end, by which it stands there. A cast of a rule of 30 yd or more in an encounter with an arena is
/// walked out to the arena's edge on the side farthest from every other member (its damage falls with the distance the
/// echo flies); a shorter rule to the nearest spot the rule's yards from every member. A spot is never inside the no-go
/// disk nor beyond it from the stand (the boss that follows its tank never crosses the disk), and its walk is one the run
/// speed covers in the time the cast leaves and `WalkOutGraceMs`; the world side answers whether a spot is walkable
/// (`Usable`). The cast's target is the only member that can walk it out: an order its bot refuses for the walk (range)
/// or leaves unacknowledged is given again to it with another spot, one refused while it was held in place (stunned)
/// once it can move, while the cast leaves time; a dead target's is not. At the deadline (the cast's end and
/// `WalkOutGraceMs`) the controller reads the member's position: reached (`Landed`) within the order's tolerance of the
/// spot, else `Missed{range}`.
///
/// A stand need is a party's engaged encounter with a stand rule. The planner gives each bot one `Stand` order for its
/// role's place: the tank the boss is on its stand on the rule's bearing; the other tanks and the melee a turn off the
/// boss's back, one each; the ranged and the healers a slot each on the rule's arc in guid order. The orders hold while
/// the roles and the living members do; a change issues the new slots (the old open orders are cancelled{other_order}).
/// The outcome is read from the bot's position at the order's deadline (the walk at run speed and a margin); a missed
/// or stunned-refused stand is given again after `StandRetryMs`, a dead member's slot goes to the others by the new plan.
///
/// Nothing here reads the world: the controller builds a `Snapshot` on the instance map's worker, the planner is a
/// function of it and the board, and each bot's tick acknowledges and carries the order out (`BotAI::UpdateEncounterWalkOut`,
/// `UpdateEncounterTankStand`, `UpdateEncounterMeleeRim`, `UpdateEncounterRoleStand`). Times are `getMSTime()` ms.
namespace BotPositionPlan
{
    using BotOrder::After;
    using BotOrder::Diff;
    using BotOrder::IsFailed;
    using BotOrder::IsOpen;
    using BotOrder::IsUnfired;
    using BotOrder::Order;
    using BotOrder::OrderKind;
    using BotOrder::OrderState;
    using BotOrder::PositionRole;
    using BotOrder::Reason;

    /// One member of a run party on the instance.
    struct Member
    {
        ObjectGuid Guid;
        std::string Name;
        ObjectGuid Party;
        bool Bot = true;                // a human is never ordered
        bool Alive = true;
        bool CanMove = true;            // not stunned, rooted, feared or confused
        PositionRole Role = PositionRole::Ranged;   // Tank, Melee, Ranged or Healer
        float X = 0.0f;
        float Y = 0.0f;
        float RunSpeed = 7.0f;          // yards per second
        float CombatReach = 1.5f;
        float MeleeReachYd = 5.0f;      // its melee range against the stand's boss
    };

    /// One walk-out cast in progress at a member.
    struct WalkOutNeed
    {
        ObjectGuid Party;
        ObjectGuid Caster;
        uint32 CasterEntry = 0;
        ObjectGuid CastId;
        uint32 Spell = 0;
        ObjectGuid Target;              // the member the cast is aimed at
        float RuleYd = 0.0f;            // `bot_encounter_walk_out.yards`
        int32 RemainingMs = 0;
        bool HasArena = false;
        float ArenaX = 0.0f;
        float ArenaY = 0.0f;
        float ArenaRadius = 0.0f;
        bool HasNoGo = false;
        float NoGoX = 0.0f;
        float NoGoY = 0.0f;
        float NoGoRadius = 0.0f;
        bool HasStand = false;          // the encounter has a stand: the spot is on the stand's side of the disk
        float StandBearing = 0.0f;
    };

    /// A party's engaged encounter with a stand rule.
    struct StandNeed
    {
        ObjectGuid Party;
        ObjectGuid Boss;
        uint32 BossEntry = 0;
        ObjectGuid BossVictim;          // the member the boss fights (empty: none)
        float BossX = 0.0f;
        float BossY = 0.0f;
        float BossOrientation = 0.0f;
        float NoGoX = 0.0f;
        float NoGoY = 0.0f;
        float NoGoRadius = 0.0f;
        float BossYd = 0.0f;            // `stand_boss_yd`
        float Bearing = 0.0f;           // `stand_bearing`
        float RangedYd = 0.0f;
        float HealerYd = 0.0f;
        float RangedArc = 0.0f;         // half arc, radians
        float HealerArc = 0.0f;
    };

    struct Snapshot
    {
        uint32 NowMs = 0;
        std::vector<ObjectGuid> Parties;            // the parties planned this tick (an engaged encounter with a stand or a walk-out rule)
        std::vector<Member> Members;
        std::vector<WalkOutNeed> WalkOuts;
        std::vector<StandNeed> Stands;

        Member const* FindMember(ObjectGuid guid) const;
        WalkOutNeed const* FindWalkOut(ObjectGuid caster, ObjectGuid castId) const;
        StandNeed const* FindStand(ObjectGuid party) const;
    };

    struct Config
    {
        float FullWalkOutYd = 30.0f;    // a rule of this many yards or more walks to the arena's edge
        float EdgeMarginYd = 5.0f;      // the edge spots stand this far inside the arena's radius
        uint32 EdgeSpots = 72;          // the edge spots tried round the arena
        uint32 UsableQueries = 8;       // the best candidates asked of the world (`Usable`) per order
        float MinWalkYd = 15.0f;        // the walk a spot may need, at least
        uint32 LateMs = 1000;           // no walk-out is given again once the cast ends within this
        uint32 WalkOutGraceMs = 1000;   // a walk-out's deadline: the cast's end and this (its first impact lands after it)
        uint8 MaxAttempts = 3;          // a walk-out is given again at most this often per cast
        float WalkOutToleranceYd = 3.0f;
        float RefusedSpotYd = 5.0f;     // a spot this near a refused one is not ordered again for the cast
        uint32 AckTimeoutMs = 600;      // an order not acknowledged within this: refused{unknown}
        uint32 OutcomeGraceMs = 300;    // a walk-out whose cast vanished this much before its deadline: cancelled{cast_ended}
        float TankToleranceYd = 4.0f;
        float MeleeToleranceYd = 8.0f;
        float RangedToleranceYd = 16.0f;    // the role stand holds any spot within 14 yd of its slot
        float MeleeSlotTurn = 0.2f;     // radians between melee slots off the boss's back
        float MeleeStandYd = 5.0f;      // a melee slot stands at most this far from the boss
        uint32 StandSlackMs = 4000;     // a stand's deadline: the walk at run speed and this
        uint32 StandMinMs = 5000;
        uint32 StandMaxMs = 15000;
        uint32 StandRetryMs = 10000;    // a missed or stunned-refused stand is given again after this
        uint32 KeepMs = 60000;          // a closed record stays this long
    };

    /// The world's answer for a walk-out spot: whether \a bot can stand at (x, y) (a floor, a path, no ground hazard).
    using UsableFn = std::function<bool(ObjectGuid bot, float x, float y)>;

    /// The positions lane's own state: the parties the last plan covered.
    struct State
    {
        std::vector<ObjectGuid> Parties;        // bot-state: owner State
    };

    /// A walk-out spot the planner chose: its place, the walk and its clearance from the other members.
    struct Spot
    {
        float X = 0.0f;
        float Y = 0.0f;
        float TravelYd = 0.0f;
        float ClearYd = 0.0f;
        bool Edge = false;
        bool Found = false;
    };

    /// The spot for \a need's target (\a member): the candidates in the order the namespace describes, the first
    /// \a config.UsableQueries of them asked of \a usable; \a avoid are spots refused for the cast already.
    Spot ChooseWalkOutSpot(WalkOutNeed const& need, Member const& member, std::vector<Member> const& others,
        std::vector<std::pair<float, float>> const& avoid, Config const& config, UsableFn const& usable);

    /// The tank's stand: the rule's bearing, `BossYd` plus the tank's melee reach less a yard (at least 2) from the centre.
    float TankStandYd(StandNeed const& need, Member const& tank);

    /// The positions records of a board.
    class Lane
    {
    public:
        Lane(BotOrder::Board& board, State& state) : _board(board), _state(state) { }

        BotOrder::Board const& Board() const { return _board; }
        auto WalkOuts() const { return std::as_const(_board).Of(OrderKind::WalkOut); }
        auto Stands() const { return std::as_const(_board).Of(OrderKind::Stand); }
        Order* Find(uint64 id);

        /// Whether the last plan covered \a party.
        bool Planned(ObjectGuid party) const;
        /// The newest walk-out order \a bot holds for \a caster's cast \a castId (any state), null when none.
        Order const* WalkOutOf(ObjectGuid bot, ObjectGuid caster, ObjectGuid castId) const;
        /// The newest open walk-out order \a bot holds, null when none.
        Order const* OpenWalkOutOf(ObjectGuid bot) const;
        /// \a bot's current stand: its newest stand order that was not refused or cancelled, null when none.
        Order const* StandOf(ObjectGuid bot) const;

        /// The executor carries \a id out (the bot stands at its spot): Accepted -> Fired.
        bool Fire(uint64 id, uint32 nowMs);

        /// The controller's sweep: ack timeouts, members gone or dead, casts that stopped, and the outcome of each order
        /// whose deadline passed (the member's position against the spot).
        void Sweep(Snapshot const& snapshot, Config const& config);
        /// Adds the planner's new orders (ids and the issue time are given here); an open stand order of a bot that
        /// receives a new one is cancelled{other_order}.
        void Commit(Snapshot const& snapshot, std::vector<Order> orders);

    private:
        BotOrder::Board& _board;
        State& _state;
    };

    /// The new walk-out orders (see the namespace). A re-issue of a failed order carries its id in `Replaces` and its
    /// attempt + 1.
    std::vector<Order> PlanWalkOuts(Snapshot const& snapshot, Lane const& lane, Config const& config, UsableFn const& usable);
    /// The new stand orders (see the namespace).
    std::vector<Order> PlanStands(Snapshot const& snapshot, Lane const& lane, Config const& config);
}

#endif // TRINITYCORE_BOT_POSITION_PLANNER_H
