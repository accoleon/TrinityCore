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

#ifndef TRINITYCORE_BOT_GATE_ORDERS_H
#define TRINITYCORE_BOT_GATE_ORDERS_H

#include "BotGatePart.h"
#include "BotGateSpawn.h"
#include "BotDungeonRoute.h"
#include "BotOrderBoard.h"
#include "Define.h"
#include "ObjectGuid.h"
#include <map>
#include <optional>
#include <set>
#include <utility>
#include <vector>

namespace BotGateRules { struct MemberState; }
class BotInstanceController;
class Creature;
class Group;
class InstanceMap;
class Map;
class Player;
struct BotDungeonRun;
struct BotGuideStep;

/// The dungeon gate lane of the instance's order board: a gate (`bot_dungeon_gate`) is the objects the party uses before a
/// boss's guide step runs, until the instance's world state says it is done (Den of Nalorakk's offerings before The
/// Hoardmonger). The lane decides on the puller's own tick, with the controller held, at the gate's place in the guide walk
/// (after the route's next pull, before the walk clear), and its orders (`BotOrder::GateFields`) are carried out in that tick:
///   * Walk: the puller marches the party to the chosen spawn (nav links, near-mouth approach);
///   * Use: once the puller stands by it, the member nearest the spawn uses it (`BotTravelMgr::ExecutePlanHop`). A use whose
///     click is a channel is held: every member that does not heal keeps a channel up at the same spawn.
/// Uses with a stage (`bot_dungeon_gate_stage`) are shared out: the gathering ones are asked until their world state is full,
/// a spending one for each thing gathered, and every member that is free gets a spawn of its own to walk to and use
/// (an errand), while the puller takes what is left or leads on to the spending spawns. During the route's pulls an errand
/// is only a short way off the party's own (`BotGateRules::ShareOut`). A member that dies, fights or loses control loses its
/// errand, and the spawn is free again.
/// A spawn a creature stands at that nobody pulls is a member's only when no free one is left for it, and then it is clicked from outside
/// that creature's reach where the click's spell reaches that far (`StandOff`).
/// The puller gathers before it spends, leaves a spawn the carried pack stands at to that pack's gather
/// (`BotGateRules::PickRank`), and among equals takes the quickest trip (`BotOfferingOrders::Pick`). One that cannot be reached or
/// used is set aside for a while (`BotGateRules::AsideMs`). After its bound, or with nothing to use, the gate opens every unused
/// spawn again; it is given up when none is left, and taken up again when one is there later (`Group.gate.*` rows).
class TC_GAME_API BotGateOrders
{
public:
    /// One object entry of a gate.
    struct GateUse
    {
        uint8 UseType = 0;          // 1 gameobject, 2 creature
        uint32 Entry = 0;
        bool HasGossip = false;
        uint32 GossipMenu = 0;
        uint32 GossipOption = 0;
        BotGateRules::Part Part = BotGateRules::Part::Any;   // the use's stage
        uint32 PartWs = 0;          // the world state that counts what is gathered
        int32 PartNeeded = 0;       // its full value
        bool Wakes = false;         // the use calls a creature: only near the puller
        uint32 CallsEntry = 0;      // that creature: the projection is asked before the use (0: not known)
        uint32 GuardEntry = 0;      // a creature that stands or comes to the spawn by itself: a member holds it under a crowd
                                    // control before the use (`BotHoldOrders`), or the projection is asked with it (0: none)
    };
    /// The gate of one boss: done once the world state `WsId` reaches `WsValue`.
    struct Gate
    {
        uint32 BossEntry = 0;
        uint32 WsId = 0;
        int32 WsValue = 0;
        std::vector<GateUse> Uses;
    };

    /// (Re)load `characters.bot_dungeon_gate`, swapped whole; returns its rows. Read by `BotBoonOrders::LoadDungeonBoons`.
    static uint32 LoadTable();
    /// The gates of \a mapId, and the maps that have any (`.bots navlinks list`).
    static std::vector<Gate> GatesOf(uint32 mapId);
    static std::vector<uint32> GateMaps();

    using GateSpawn = BotGateSpawn;

    /// One run's gate; it moves with its run to another instance's controller and ends with it.
    struct Party
    {
        std::vector<GateSpawn> Spawns;      // the spawns of the current gate's entries on the map, built once per boss
        uint32 BuiltBoss = 0;
        std::set<uint64> Spent;             // the spawns used (key = type << 56 | spawn id)
        std::map<uint64, uint32> Fails;
        struct Aside { uint32 SinceMs = 0; uint32 Times = 0; };
        std::map<uint64, Aside> SetAside;   // bot-state: owner Party - the spawns given up, open again after `BotGateRules::AsideMs`
        std::set<uint32> DoneLogged;        // the gate bosses whose done row is written
        std::map<uint32, uint32> GaveUp;    // the gate bosses whose gate is given up, with the guide order it held
        uint32 LookMs = 0;                  // the last look for an unused spawn of a gate given up
        uint64 Chosen = 0;
        float BestYd = 0.0f;                // the puller's best 2D distance to the chosen spawn
        uint32 BestMs = 0;                  // when it last improved by a yard or more
        uint32 StartMs = 0;
        uint32 EvalMs = 0;                  // the last evaluation: a gap since it moves the clocks on
        uint32 SettleMs = 0;                // the last use's cast ends by then
        uint32 TryMs = 0;
        uint32 MoveMs = 0;
        uint32 Uses = 0;
        uint32 UsedMs = 0;                  // when the last use was executed
        std::map<uint64, uint32> ErrandFails;   // bot-state: owner Party - the errands to a spawn that ran out of time
        std::map<ObjectGuid, uint32> Stuck;     // bot-state: owner Party - the members whose errand another took because they got no further, and when
        std::set<uint64> BrokenOff;         // the spawns a creature kept a member from in the fight a gate's walk woke
        std::set<uint64> NoErrand;          // the spawns no member is sent to any more: the puller's
        uint32 WaitMs = 0;                  // since when the puller waits at the spending spawns with none to use
        uint32 ShareMs = 0;                 // the last time the errands were shared out, and whether the gate led the walk then
        bool ShareWalked = false;
        std::optional<Position> FoughtAt;   // where the puller stood in the last fight of a route pull
        uint32 ReserveRow = 0;              // the gate boss whose row of a reserve use is written
        uint32 NoneMs = 0;                  // the last row of a gathering use nobody is sent to while the gate leads
        int8 CallFits = -1;                 // the projection's last answer for a use that calls a creature (-1: not asked)
        uint64 RefusedKey = 0;              // the spawn of the last row of a refusal not counted against it, and when it was written
        uint32 RefusedMs = 0;
        int32 LastWs = 0;                   // the world state at its last rise: a rise is progress for the stall clock
        std::map<ObjectGuid, uint32> HeldWalkMs;   // bot-state: owner Party - a held use: when each member was last sent walking to the spawn
        std::map<ObjectGuid, uint32> HeldUsers;    // bot-state: owner Party - a held use: the member that started it and its click spell
    };

    /// The lane's state on a controller, by the run's group.
    struct State
    {
        std::map<ObjectGuid, Party> Parties;   // bot-state: owner State
        uint32 LastPlanMs = 0;
    };

    /// The gate that holds a step, the spawn the party goes to, and whether the puller stands by it.
    struct Target
    {
        Gate Of;
        GateSpawn Spawn;
        bool Arrived = false;
        bool Wait = false;          // nothing left for the puller to use: it leads the party to the spawn and stands
    };

    /// The controller's tick: ends the executed uses (landed, missed), closes the orders of runs that are gone and those no
    /// longer asked, drops the closed records and writes the order rows.
    static void Plan(BotInstanceController& controller, InstanceMap* map);

    /// Whether \a step kills a gate's boss whose world state is not reached yet and whose gate is not given up. The puller
    /// asks it on a tick the run's pull route comes first: the gate's clocks and its spawn choice wait for the route, and the
    /// route's pulls keep the step's give-up clocks.
    static bool Pending(BotInstanceController& controller, Player* puller, BotDungeonRun const& run, BotGuideStep const& step);

    /// The gate holding \a step (a kill step of a gate's boss) while its world state is short: true with \a out naming the
    /// chosen spawn. False, with the done / failed row written once, when the step may go on.
    static bool Decide(BotInstanceController& controller, Player* puller, BotDungeonRun& run, BotGuideStep const& step, uint32 now,
        Target& out);

    /// The puller's tick of the gate \a target: gives and carries out the walk or the use. Always true: the gate holds the walk.
    static bool CarryOut(BotInstanceController& controller, Player* puller, BotDungeonRun& run, Target const& target, uint32 now,
        bool movementOverridden);

    /// Whether \a member channels a held use it started: it is rooted by it, and the party's walk does not wait for it.
    static bool HeldAtUse(BotInstanceController& controller, BotDungeonRun const& run, Player const* member);

    /// \a bot's tick (`BotInstanceController::UpdateBot`, the controller held): carries out its errand, and stands for a use's cast.
    /// True while the order owns the bot's movement.
    static bool Execute(BotInstanceController& controller, Player* bot, BotDungeonRun& run, uint32 now, bool movementOverridden);
    /// Whether \a bot is on an errand or casts a use: the party layer gives the order its movement and the rotation holds.
    static bool HoldsBot(Player const* bot);
    /// Whether \a bot casts or channels the use of a spawn now: a cast broken off loses its seconds.
    static bool UsesSpawn(Player const* bot);
    /// Whether \a member is on an errand: the party's walk and its next pull do not wait for it.
    static bool OnErrand(BotInstanceController& controller, BotDungeonRun const& run, Player const* member);
    /// Whether harmful effects take the health of \a member at a place out of its healer's reach (`BotGateRules::StaysForHeal`).
    static bool NeedsHealerAt(Player* member, float x, float y);
    /// Whether \a member is sent off for a use at the place (`BotGateRules::FitForErrand`).
    static bool FitForErrand(Player* member, float x, float y);
    /// Whether \a bot attacks \a target by itself: always but on an errand away from the puller (`BotGateRules::AttacksOnErrand`).
    static bool AttackAllowed(Player const* bot, Unit const* target);
    /// The key of the spawn \a member is on an errand to, 0 for none.
    static uint64 ErrandOf(BotInstanceController& controller, BotDungeonRun const& run, Player const* member);
    /// The key of the spawn the puller \a puller walks to for the party, 0 for none.
    static uint64 WalkOf(BotInstanceController& controller, BotDungeonRun const& run, Player const* puller);
    /// Whether the pack carried into the gated boss \a bossEntry is gathered while its gate is still short
    /// (`BotGateRules::GathersPack`).
    static bool GathersPack(BotInstanceController& controller, Player* puller, BotDungeonRun const& run, uint32 bossEntry);
    /// Whether the gate of the boss \a bossEntry is short of gathering uses no member is sent to and only peace gives (`BotGateRules::WantsPeace`).
    static bool LacksPeaceful(BotInstanceController& controller, Player* puller, BotDungeonRun const& run, uint32 bossEntry);
    /// Whether the creatures left of the pack before stay a pack left behind: a member is on its way to a use that is refused in combat, the pack carried
    /// into the gate's boss is not struck yet, and they have lived for \a leftMs, less than such a use is waited for.
    static bool KeepsLeftover(BotInstanceController& controller, InstanceMap* map, BotDungeonRun const& run, uint32 leftMs);
    /// What is left of the uses that need peace.
    struct Peace
    {
        uint32 LeftMs = 0;              // of the longest (`BotGateRules::PeaceLeftMs`); 0 for none
        bool Known = true;              // every one of them is under way; else it is the shortest they can last
    };
    /// How long the uses that need peace, given or under way within `BotGateRules::PEACE_REACH_YD` of the way from one of \a pack to
    /// \a stand, still last. The puller's own use does not count.
    static Peace PeaceLeft(BotInstanceController& controller, Player* puller, BotDungeonRun const& run, std::vector<Creature*> const& pack,
        Position const& stand);
    /// The places of the spending spawns of the gated boss \a bossEntry that are still to be used.
    static std::vector<Position> SpendsOpen(BotInstanceController& controller, Player* puller, BotDungeonRun const& run, uint32 bossEntry);
    /// Whether the pack carried into the gated boss \a bossEntry is drawn or fights \a puller's party.
    static bool CarriedFights(BotDungeonRun const& run, Player const* puller, uint32 bossEntry);

private:
    using Run = BotDungeonRun;

    static Party& PartyOf(BotInstanceController& controller, Run const& run);
    /// The gate's `done` row, once.
    static void NoteDone(Party& party, Gate const& gate, Player* puller, Run const& run, int32 have);
    /// The run's gate state, or null when it has met no gate.
    static Party const* FindParty(BotInstanceController& controller, Run const& run);

    /// The guard of \a spawn that is up and fights nobody of the party yet, or null.
    static Creature* GuardOf(GateUse const& use, GateSpawn const& spawn, Map* map, Group const* group);
    /// Builds the spawns of \a gate's entries on the run's map.
    static void BuildSpawns(Party& party, Gate const& gate, Player* puller, Run const& run);
    /// Gives \a spawn up for a while.
    static void SetAside(Party& party, uint64 key, uint32 now);
    /// Whether \a spawn is set aside now.
    static bool IsAside(Party const& party, uint64 key, uint32 now);
    /// Opens every spawn of \a gate again that nobody used, whatever was noted about it, and returns how many of them the gate still
    /// needs.
    static uint32 OpenUnused(BotInstanceController& controller, Party& party, Run const& run, Gate const& gate, Map* map);
    /// Takes up a gate given up when an unused spawn is there again: its guide order is the run's again.
    static void TakeUpAgain(BotInstanceController& controller, Player* puller, Run& run, uint32 now);
    /// Whether \a spawn can still be used, orders left aside.
    static bool Usable(Party const& party, Gate const& gate, GateSpawn const& spawn, Map* map);
    /// How many spawns of each part are still to be given out. \a chosen: the puller's spawn counts as given.
    struct Wanted
    {
        uint32 Gathers = 0;
        uint32 Spends = 0;
        std::set<uint64> Taken;     // the spawns with an open use
        uint32 Of(BotGateRules::Part part) const
        {
            return part == BotGateRules::Part::Any ? 1 : part == BotGateRules::Part::Gathers ? Gathers : Spends;
        }
    };
    static Wanted WantedOf(BotInstanceController& controller, Party const& party, Run const& run, Gate const& gate, Map* map, bool chosen);
    /// Where the route's pulls left before \a gate's boss stand, the next first (its creature nearest the puller); without those carried
    /// into it and those the enemy forces lane added.
    static std::vector<Position> PullsLeft(BotInstanceController& controller, Player* puller, BotDungeonRun& run, Gate const& gate);
    /// Gives the free members a spawn each. \a leads: the puller walks for the gate. With pulls of the route left before the boss an
    /// errand stays short (`BotGateRules::GateLeads`), none is given in their fight, and a member still under way turns back
    /// (`BotGateRules::TurnsBack`). In the last seconds of a fight they are given again (`BotGateRules::FightEnds`), and a spawn due where the
    /// party fought last is fetched while the next gather is drawn (`BotGateRules::DueHere`). Errands whose way is no longer clear end.
    static void ShareErrands(BotInstanceController& controller, Party& party, Player* puller, Run& run, Gate const& gate, uint32 now, bool leads);
    /// Whether a creature off the route has to be fought for the gathering uses left (`BotGateRules::FightAhead`).
    static bool FightsAhead(BotInstanceController& controller, Party const& party, Player* puller, BotDungeonRun& run, Gate const& gate);
    /// Whether \a member can use a spawn as far as its fight goes (`BotGateRules::FreeInFight`).
    static bool FreeForUse(Run const& run, Player const* member);
    static BotGateRules::MemberState StateOf(BotInstanceController& controller, Run const& run, Player* member);
    /// Withdraws the party's uses that have not fired.
    static void CloseUses(BotOrder::Board& board, ObjectGuid party, BotOrder::Reason why, uint32 now);
    /// The nearest spawn a member is on its way to while pulls of the route are left before the boss; null for none.
    static GateSpawn const* ErrandOnWay(BotInstanceController& controller, Party const& party, Player* puller, Run& run, Gate const& gate);
    /// The middle of the spending spawns, where the gathered is brought; none when the gate has no such uses.
    static std::optional<Position> SpendsAt(Party const& party, Gate const& gate);
    /// The place \a spawn of \a use is clicked from without waking the creatures of \a threats that reach the spawn itself
    /// (`BotGateRules::StandsApart`): within the reach of the click's spell, on the ground and in sight of the spawn. None when no creature reaches
    /// the spawn, or when there is no such place.
    static std::optional<Position> StandOff(Player* puller, GateUse const& use, GateSpawn const& spawn, std::vector<BotDungeonRoute::Threat> const& threats);
    /// How many gathering spawns of \a open (\a parts: what each does) a damage dealer that is not in a fight reaches without waking a creature,
    /// each at the spawn or at its place apart (`StandOff`).
    static uint32 ClearForMembers(BotInstanceController& controller, Party const& party, Player* puller, Run const& run,
        Gate const& gate, std::vector<GateSpawn const*> const& open);
    /// The chosen spawn when it is still usable, else a new choice from the open ones; null when none is left, or when the choice would
    /// cost a fight and the members reach enough others (`BotGateRules::LeavesFight`).
    static GateSpawn const* ChooseSpawn(BotInstanceController& controller, Party const& party, Player* puller, Run& run, Gate const& gate);
    /// The member that uses \a spawn now, or null.
    static Player* ChooseUser(BotInstanceController& controller, Party const& party, Player* puller, Run const& run, GateSpawn const& spawn, uint32 heldSpell, uint32 channel, uint32 now);

    static void CarryOutWalk(BotInstanceController& controller, Party& party, Player* puller, Run const& run, Target const& target,
        uint32 now, bool movementOverridden);
    static void CarryOutUse(BotInstanceController& controller, Party& party, Player* user, Run const& run, Target const& target,
        uint32 heldSpell, uint32 now, bool movementOverridden);

    /// Issues a gate order for \a step at \a target's spawn to \a bot (\a spell: a held use's channel), taken at once as it is
    /// decided in this tick; returns its id.
    static uint64 Issue(BotOrder::Board& board, Player* bot, Run const& run, BotOrder::GateStep step, Target const& target,
        uint32 spell, uint32 now);
    /// Closes the party's open walk order.
    static void CloseWalk(BotOrder::Board& board, ObjectGuid party, BotOrder::OrderState state, BotOrder::Reason why, uint32 now);
};

// The state under a name a header declares without this one.
struct BotGateState : BotGateOrders::State { };

#endif // TRINITYCORE_BOT_GATE_ORDERS_H
