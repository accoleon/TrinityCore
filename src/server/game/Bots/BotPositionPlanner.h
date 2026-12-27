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
#include "BotTurn.h"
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
/// A spread need is one aura on a member whose expiry lands an area spell round its bearer (a `bot_hazard_spell_area`
/// aura row). The planner gives every bearer of the party one `Spread` order: a spot the run reaches before the aura
/// expires, clear of every other member by the area's radius and both combat reaches and `SpreadClearYd`, and clear of
/// every other bearer's spot the same way, so each area lands on its bearer alone. The bearers with the least reach are
/// placed first; a spot on a ring round the fight's boss, round the bearer or round the bearer's victim ranks first when
/// the bearer still reaches its victim from it (a ranged dealer the boss as well), then by its walk and its distance from
/// the boss; the world answers whether a spot is walkable. When no spot is clear the one with the fewest members inside
/// the area is ordered. An area whose damage is shared (`Stack`) instead forms on its bearer: the bearer holds still and
/// the nearest members that reach it before it lands get a `Stack` order to stand inside it. A `drop_edge` aura (its
/// expiry leaves a lasting drop) gets its order on the first plan after the aura lands: its spot is one of the outer-edge spots
/// of the bearer's floor (`SpreadNeed::Edge`) the run reaches, clear of the members, the other bearers' spots and the live
/// drops by both radii and `DropGapYd`, the nearest first; the rings above stand in when no edge spot is clear.
/// A spread refused for its walk (range), unanswered or refused while held in place (once it moves) is given again to its
/// bearer with another spot while the aura leaves time; a refused or dead stack member's place goes to the next nearest
/// member. The outcome is read when the area lands (its deadline and `SpreadOutcomeMs`): the bot's position at the
/// landing (`NoteLanding`, else at the sweep) within the order's tolerance of its spot is `Landed`, else `Missed{range}`;
/// the hits the landing dealt are recorded on the order. An aura that ends before its time (dispelled, the bearer left)
/// cancels its orders (need_gone).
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
        // The unit the member deals damage to, and the centre distance within which it still reaches it (melee range for a
        // tank or a melee dealer, its spell range for a ranged dealer); a spread spot keeps it in reach when one can.
        bool HasVictim = false;
        float VictimX = 0.0f;
        float VictimY = 0.0f;
        float VictimReachYd = 0.0f;
        // A ranged dealer's reach from the fight's boss (the spread need's centre): its target may change to it.
        float CentreReachYd = 0.0f;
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

    /// One aura on a member whose expiry lands an area spell round the bearer.
    struct SpreadNeed
    {
        ObjectGuid Party;
        ObjectGuid Bearer;
        ObjectGuid CastId;              // the aura's cast instance
        ObjectGuid AuraCaster;
        uint32 AuraCasterEntry = 0;
        uint32 Spell = 0;               // the aura
        uint32 AreaSpell = 0;           // the area its expiry lands round the bearer
        float AreaYd = 0.0f;            // the area's radius
        int32 RemainingMs = 0;          // the aura's time left
        bool Stack = false;             // the area's damage is shared: the members gather on the bearer
        bool HasCentre = false;         // the boss the party fights: the spread spots ring it
        float CentreX = 0.0f;
        float CentreY = 0.0f;
        bool HasNoGo = false;
        float NoGoX = 0.0f;
        float NoGoY = 0.0f;
        float NoGoRadius = 0.0f;
        bool HasArena = false;
        float ArenaX = 0.0f;
        float ArenaY = 0.0f;
        float ArenaRadius = 0.0f;
        // A `drop_edge` aura: its expiry leaves a lasting drop (a pool) where the bearer stands. The bearer walks to a spot on
        // the outer edge of its floor, clear of the other bearers' spots and of the live drops.
        bool DropEdge = false;
        int32 ElapsedMs = 0;            // the aura's time run so far
        std::vector<std::pair<float, float>> Edge;      // spots on the outer edge of the bearer's floor (the world's answer)
        struct Drop
        {
            float X = 0.0f;
            float Y = 0.0f;
            float Radius = 0.0f;
        };
        std::vector<Drop> Drops;        // the live drops the earlier auras of this spell left
        // An aura whose expiry leaves a creature that strikes the area again: its spot is chosen with those of the cast's other bearers
        // (`BotDropPlan`, the world side), once; a bearer without one, or whose order failed, keeps its own choice.
        bool Together = false;
        bool HasPlace = false;
        float PlaceX = 0.0f;
        float PlaceY = 0.0f;
    };

    /// One coming cast that finds the party gathered: the ranged and healing members stand within `RadiusYd` of (X, Y) in `InMs`.
    struct GatherNeed
    {
        ObjectGuid Party;
        ObjectGuid Boss;
        uint32 BossEntry = 0;
        uint32 Spell = 0;
        float X = 0.0f;
        float Y = 0.0f;
        float RadiusYd = 0.0f;
        uint32 InMs = 0;
    };

    struct Snapshot
    {
        uint32 NowMs = 0;
        std::vector<ObjectGuid> Parties;            // the parties planned this tick (an engaged encounter with a stand or a walk-out rule)
        std::vector<Member> Members;
        std::vector<WalkOutNeed> WalkOuts;
        std::vector<StandNeed> Stands;
        std::vector<SpreadNeed> Spreads;
        std::vector<GatherNeed> Gathers;

        Member const* FindMember(ObjectGuid guid) const;
        SpreadNeed const* FindSpread(ObjectGuid bearer, ObjectGuid castId) const;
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
        float SpreadClearYd = 3.0f;     // a spread spot clears every other member by the area, both reaches and this
        float SpreadToleranceYd = 2.5f;
        float DropToleranceYd = 1.0f;   // the same for a spot chosen with the cast's other bearers: they lie as close as the area allows
        float SpreadCentreWeight = 0.35f;   // a spread spot's score: its walk and this per yard from the boss
        float SpreadMaxCentreYd = 38.0f;    // the outer ring round the boss
        uint32 SpreadReactionMs = BotTurn::LengthMs(); // until a walk begins: kept off the aura's time left when sizing the walk a spot may need
        uint32 SpreadOutcomeMs = 500;   // the outcome is read this long after the aura's expiry (its area lands then)
        uint32 SpreadLateMs = 1500;     // no spread is given again once the aura ends within this
        uint32 StackMax = 0;            // the members a stack orders besides its bearer (0: every one that reaches it)
        uint32 GatherSpareMs = 2500;    // a gathering member sets out this long before its walk has to begin
        uint32 GatherRetryMs = 1000;    // a refused gather is given again after this
        float GatherInsetYd = 1.5f;     // a gather's spot lies this far inside its radius: the walk ends short of its point
        float GatherToleranceYd = 3.0f;
        float DropGapYd = 2.0f;         // a drop_edge spot clears every live drop by both drops' radius and this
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

    /// The spot for \a need's bearer (\a member): clear of \a others (the members that stay where they stand) and of
    /// \a taken (the spots already given to the other bearers of the party), within the run's reach before the aura
    /// expires; \a avoid are spots refused for the aura already. Not `Found` when no candidate is reachable; `ClearYd` < 0
    /// when the best one still has members inside the area (the least-bad spot).
    Spot ChooseSpreadSpot(SpreadNeed const& need, Member const& member, std::vector<Member> const& others,
        std::vector<std::pair<float, float>> const& taken, std::vector<std::pair<float, float>> const& avoid, Config const& config,
        UsableFn const& usable);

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
        auto Spreads() const { return std::as_const(_board).Of(OrderKind::Spread); }
        auto Stacks() const { return std::as_const(_board).Of(OrderKind::Stack); }
        Order* Find(uint64 id);

        /// Whether the last plan covered \a party.
        bool Planned(ObjectGuid party) const;
        /// The newest walk-out order \a bot holds for \a caster's cast \a castId (any state), null when none.
        Order const* WalkOutOf(ObjectGuid bot, ObjectGuid caster, ObjectGuid castId) const;
        /// The newest open walk-out order \a bot holds, null when none.
        Order const* OpenWalkOutOf(ObjectGuid bot) const;
        /// The newest spread or stack order \a bot holds for the aura \a castId on \a bearer (any state), null when none.
        Order const* AreaOrderOf(ObjectGuid bot, ObjectGuid bearer, ObjectGuid castId) const;
        /// The newest open stack order \a bot holds as a member of another's stack, null when none.
        Order const* OpenStackOf(ObjectGuid bot) const;
        /// Whether \a bot holds an open walk-out, spread or stack order (it holds no stand meanwhile).
        bool HoldsMoveOrder(ObjectGuid bot) const;
        /// \a bot's current stand: its newest stand order that was not refused or cancelled, null when none.
        Order const* StandOf(ObjectGuid bot) const;

        /// The executor carries \a id out (the bot stands at its spot): Accepted -> Fired.
        bool Fire(uint64 id, uint32 nowMs);

        /// The area of order \a id landed: \a onBot it hit the order's own bot (standing at \a x, \a y), else another member
        /// within its reach of the bot.
        void NoteLanding(uint64 id, bool onBot, float x, float y);

        /// The controller's sweep: ack timeouts, members gone or dead, casts that stopped, and the outcome of each order
        /// whose deadline passed (the member's position against the spot).
        void Sweep(Snapshot const& snapshot, Config const& config);
        /// Adds the planner's new orders (ids and the issue time are given here); an open stand order of a bot that
        /// receives a new one is cancelled{other_order}.
        void Commit(Snapshot const& snapshot, std::vector<Order> orders);

    private:
        void SweepArea(Order& order, Snapshot const& snapshot, Config const& config);

        BotOrder::Board& _board;
        State& _state;
    };

    /// The new walk-out orders (see the namespace). A re-issue of a failed order carries its id in `Replaces` and its
    /// attempt + 1.
    std::vector<Order> PlanWalkOuts(Snapshot const& snapshot, Lane const& lane, Config const& config, UsableFn const& usable);
    /// The new stand orders (see the namespace).
    std::vector<Order> PlanStands(Snapshot const& snapshot, Lane const& lane, Config const& config);
    /// The new gather orders: each living ranged or healing bot farther than the need's radius from its place gets one `Stand` order of
    /// role `Gather` to the nearest usable spot inside it, as late as its walk and `GatherSpareMs` allow.
    std::vector<Order> PlanGathers(Snapshot const& snapshot, Lane const& lane, Config const& config, UsableFn const& usable);
    /// The new spread and stack orders (see the namespace).
    std::vector<Order> PlanSpreads(Snapshot const& snapshot, Lane const& lane, Config const& config, UsableFn const& usable);
}

#endif // TRINITYCORE_BOT_POSITION_PLANNER_H
