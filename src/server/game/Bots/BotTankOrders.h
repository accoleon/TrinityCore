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

#ifndef TRINITYCORE_BOT_TANK_ORDERS_H
#define TRINITYCORE_BOT_TANK_ORDERS_H

#include "BotOrderBoard.h"
#include "BotPatrolOrders.h"
#include "BotTankAt.h"
#include "Define.h"
#include "ObjectGuid.h"
#include "Position.h"
#include <map>
#include <optional>
#include <set>
#include <vector>

struct BotDungeonRun;

namespace BotEncounter { struct Policy; }

class BotInstanceController;
class Creature;
class Map;
class Player;
class Unit;

/// The tank lane of the instance's order board: which party tank holds which boss of an encounter whose policy says
/// `tanks each_boss`, and the tank orders that carry it out (`BotOrder::TankFields`):
///   * Hold: the boss the tank keeps (its target while the order is open); one tank per engaged boss while there are
///     tanks enough, the boss's current tank first;
///   * Taunt: a boss whose tank is not the one the lane holds it on is taunted by that tank: a swap (the tank swap
///     aura's stacks on the boss's tank reached the rule's, never during a hold cast or a tank soak set), the taunt back
///     that leaves each tank one boss (a tank that holds none takes the boss it carries the fewest stacks of), or a boss
///     no party tank holds, and the opening taunt: at the pull each boss is taunted by its lane tank once, even when it
///     is the boss's victim, so the boss's first swing finds the tank and not a damage dealer that opened on it. A boss
///     that holds its ground is taunted from inside its melee reach less the rule's `close`;
///   * Soak: the tank a tank soak rule's impact is announced for (the script's pending impact of that spell, else the
///     caster's tank) stands in it until it lands; between two impacts of a set it holds by the last. While no tank of the
///     party lives, the member that survives the impact best takes it (`BotSoakStandIn`), with its own defensive;
///   * Home: a still-home boss that its script holds farther from its home than its tank's melee reach: the tank waits
///     within reach of the home, on the home's side toward the boss.
/// The controller plans on the instance map's worker (`Plan`); each tank's tick acknowledges and carries out its orders
/// (`BotAI::RunTankTaunt`, `BotAI::UpdateTankSoakOrder`, `BotAI::UpdateTankHomeOrder`, the hold in
/// `BotAI::ResolveTankThreatPick`).
namespace BotTankOrders
{
    /// When \a boss begins its casts: 0 for the one it casts now, the due times its EventMap gives through `bot_boss_event_cast`
    /// and the casts its script declares (`ScriptedCastTimeline`).
    std::vector<BotTankAt::CastDue> CastsDue(Creature* boss);
    /// Seconds until \a boss begins the next cast a cover rule of \a policy names; 0 while it casts it, the largest float with none known.
    float CoverDueSec(Creature* boss, BotEncounter::Policy const& policy);

    /// The tank's step out of a pile of ground areas while it holds a gathered pack (`GroundStepper`): the chain it belongs
    /// to, the spot while the step runs, and the last step's start.
    struct GroundStepState
    {
        uint32 ChainId = 0;
        Position Spot;
        bool Stepping = false;
        uint32 StartMs = 0;
    };

    /// The stand lane's state of one tank at a chained gather's stand (`BotPullApproachOrders::Stand`): the chain it belongs to,
    /// the stack point it walks the pack to (an immobile creature, a caster standing off) and the steps that compact the pack.
    struct StandStepState
    {
        uint32 ChainId = 0;
        uint32 RowMs = 0;               // the last `Group.pull.stand_pack` row
        Position Origin;                // the tank's position at the stand's first tick
        bool OriginSet = false;
        ObjectGuid Anchor;              // the creature the stack point is picked on (empty: none)
        char const* AnchorWhy = "";     // "immobile" or "caster"
        uint32 AnchorMs = 0;
        Position StackPoint;
        bool AnchorArrived = false;     // the tank reached the stack point once (its steps then stay near it)
        bool Stepping = false;
        Position StepSpot;
        uint32 PullFailedMs = 0;     // the last refused pull of a creature that stands off (0: none)
        uint32 StepMs = 0;              // the last step's start
        char const* StepWhy = "";       // the last step's kind ("compact", "stack"), or "hold"
        uint32 Steps = 0;
        char const* Gate = "";          // the gate that decided the lane's last tick (`Group.pull.stand_pack` field `gate`)
        uint32 LaneMs = 0;              // the lane's last tick
        char const* LaneSrc = "";       // who ran the last tick: "walk" (the pull walk's Execute), "posture", "controller" (the controller tick)
        uint32 PostureMs = 0;           // the tank's melee posture last asked the lane
        uint32 Cuts = 0;                // steps another mover replaced before their spot
        uint32 GroundSteps = 0;         // steps out of a lasting ground area
        uint32 GroundNoneMs = 0;        // the last `ground_none` row
        std::map<ObjectGuid, uint32> StillSince;   // bot-state: owner StandStepState - a creature standing still since
        std::map<ObjectGuid, uint32> AnchorRetryMs; // bot-state: owner StandStepState - creatures a stack point was picked on: when it
                                                   // may be picked on them again (0: never)
        std::set<ObjectGuid> StackShut; // bot-state: owner StandStepState - immobile creatures the last try to stack on found no step to
        uint32 StackNoneMs = 0;         // the last tick no step led to the stack point
        std::set<std::pair<ObjectGuid, ObjectGuid>> Between; // bot-state: owner StandStepState - anchor and second immobile creature
                                                             // the stack point was put between
        /// The walks of the patrols outside the fight to its projected end, read again every second (at \a PatrolMs), when one first
        /// notices the fight where the tank stands (-1: none does), and the clear place the tank takes the fight to.
        BotPatrolOrders::StandWatch PatrolWatch;
        uint32 PatrolMs = 0;
        float PatrolSec = -1.0f;
        Position PatrolSpot;
        bool PatrolMoves = false;
        uint32 PatrolNoneMs = 0;        // the last search that found no clear place
        uint32 PrisonMs = 0;            // the last look at the members a prison holds
    };

    /// The relief of a tank from its pack's swings (`BotTankRelief`): asked by the controller's look, the run carried out by the stand lane.
    struct ReliefState
    {
        uint32 AskedMs = 0;             // the last look that asked for a run (0: none)
        uint32 StunMs = 0;              // the last area stun ordered
        uint32 RunMs = 0;               // the last run's start
        uint32 NoneMs = 0;              // the last look that found no place to run to
        uint32 NeedMs = 0;              // the start of the need that stands
        uint32 NeedSeenMs = 0;          // the last look that saw it
        uint32 Relaunches = 0;          // how often the run under way was taken up again
        bool Running = false;
        Position Spot;
        float AheadPct = 100.0f;        // the projected health it was asked at
        bool Defers = false;            // the tank defers its damage (`BotTankTools::DefersDamage`)
    };

    /// The lane's state: the tank each boss is held on, per party, and each tank's tank soak set end.
    struct State
    {
        std::map<ObjectGuid, std::map<ObjectGuid, ObjectGuid>> Owner;   // bot-state: owner State - party -> boss -> tank
        std::map<ObjectGuid, uint32> SoakSetEndMs;                      // bot-state: owner State - tank -> getMSTime()
        std::map<ObjectGuid, uint32> LastTauntMs;                       // bot-state: owner State - boss -> getMSTime()
        std::map<ObjectGuid, std::map<ObjectGuid, uint32>> PullMs;      // bot-state: owner State - party -> boss -> getMSTime() first planned
        std::map<ObjectGuid, std::map<ObjectGuid, BotTankAt::Opening>> Openings;   // bot-state: owner State - party -> boss -> whether its tank keeps its place
        std::map<ObjectGuid, std::set<ObjectGuid>> Opened;              // bot-state: owner State - party -> bosses given their opening taunt
        std::map<ObjectGuid, GroundStepState> GroundStep;               // bot-state: owner State - tank -> its ground step
        std::map<ObjectGuid, StandStepState> StandStep;                 // bot-state: owner State - tank -> its stand lane
        std::map<ObjectGuid, ReliefState> Relief;                       // bot-state: owner State - tank -> its relief
        uint32 LastPlanMs = 0;
    };

    /// The tank holding a gathered pack (`Run::Chain.ChainFighting`) on a pile of ground areas steps out of it with the
    /// pack: `Step` is true while the step runs. Called by `TankHoldsSpotLocked` (BotTankOrdersSpot.cpp).
    struct TC_GAME_API GroundStepper
    {
        static bool Step(BotInstanceController& controller, Player* tank, BotDungeonRun& run);
    };

    /// The controller's tick.
    void Plan(BotInstanceController& controller, Map* map);

    /// \a bot's newest open order of \a role (for a soak: the one landing first), or none.
    std::optional<BotOrder::Order> OpenOf(BotInstanceController& controller, ObjectGuid bot, BotOrder::TankRole role);
    /// Every open hold order of \a bot.
    std::vector<BotOrder::Order> HoldsOf(BotInstanceController& controller, ObjectGuid bot);
    /// Whether \a bot stands in a tank soak set: an open soak order, or the set's gap after its last impact.
    bool InSoakSet(BotInstanceController& controller, ObjectGuid bot);
    /// The executor's answer to order \a id (`Board::Ack`), and its fire.
    void Ack(BotInstanceController& controller, uint64 id, BotOrder::Reason refusal, Map const* map);
    void Fire(BotInstanceController& controller, uint64 id, Map const* map);

    /// The tank's hold spot: whether the run's tank holds the fight it opened at the spot it picked
    /// when the pull opened (`PickHoldSpot`) instead of chasing \a target. True when this call took the tank's
    /// movement for the tick (it walks back to the spot, or stands on it facing \a target): the pack is engaged
    /// and \a target is away from the spot, inside the spot's wait (`BOT_DUNGEON_HOLD_SPOT_WAIT_MS`) or standing
    /// where an un-engaged hostile's aggro radius reaches. False leaves the caller's chase in charge. A
    /// fight that opens with the tank more than `BOT_DUNGEON_HOLD_SPOT_BACK_YD` from the spot, on a point itself
    /// clear, gives the spot up for the pull (`hold_spot result=dropped`) instead of walking the tank back to it.
    /// A target whose unsafe point is an encounter boss's aggro radius is not held past the spot's wait:
    /// the call returns false with \a gateChase set, and the caller's chase runs through the melee gate (a stand point
    /// at melee reach that `MemberMoveAllowed`, kind `melee_chase`, allows - `BotAI::MeleeGateHolds`).
    bool TankHoldsSpot(Player* tank, Unit* target, bool* gateChase = nullptr);
    /// Whether the run's tank may move to (\a x, \a y, \a z): no un-engaged hostile's aggro radius
    /// (`Creature::GetAttackDistance` + `BOT_DUNGEON_CLEAR_SPOT_MARGIN`, in its line of sight) reaches the point.
    /// A refusal writes a throttled `Group.pull.move_refused` row naming \a what. True for any bot that is not a
    /// run's tank.
    bool TankMoveAllowed(Player* tank, float x, float y, float z, char const* what);
    /// The sight pull's point for \a member, a non-tank member of a run whose tank is pulling a target out of
    /// an encounter boss's aggro radius by line of sight (`TankSightPull`, phase moving, asked for by the tank within the
    /// last `BOT_DUNGEON_SIGHT_SEEN_MS`). The point is out of the target's sight (or beyond its spell range) and clear of
    /// every un-engaged aggro radius. False when no sight pull is on.
    bool SightPullSpot(Player* member, float& x, float& y, float& z);
    /// Picks the run's hold spot for the pull opening on \a head (the tank's own point, then its
    /// trail back) and writes the `Group.pull.hold_spot` row.
    void PickHoldSpot(Player* bot, BotDungeonRun& run, Creature* head);
}

#endif // TRINITYCORE_BOT_TANK_ORDERS_H
