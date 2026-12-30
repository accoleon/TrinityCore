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

#ifndef TRINITYCORE_BOT_SHELTER_ORDERS_H
#define TRINITYCORE_BOT_SHELTER_ORDERS_H

#include "InstanceBotInfo.h"
#include "Define.h"
#include "ObjectGuid.h"
#include <map>
#include <optional>

struct BotDungeonRun;

namespace BotHazard { struct Hazard; }
namespace BotShelterPlan { enum class DrawPause : uint8; }
class BotInstanceController;
class Creature;
class InstanceMap;
class Player;
class Unit;

/// The shelter lane of the instance controller: an instance hazard with shelters the instance script reports
/// (`InstanceBotInfo::GetShelterState`). The controller decides when a run's party seeks shelter (the hazard's warning,
/// its blowing, or the tank's walk to its nearest shelter before the warning) and gives each member in the hazard's area
/// one shelter order (`BotOrder::ShelterFields`): the spot it stands on until the hazard has passed. The member walks there
/// and holds (`Execute`); while it fights, its posture keeps it on the spot (`TankSpot`, `MemberSpot`).
/// The shelter outranks a member's recovery order (a run-back, a regroup): the walk back goes on in the next calm. A member
/// outside the hazard's area does not walk into it while the hazard is on or would come before it stands in a shelter.
///
/// Avoiding a ground hazard outranks shelter (`BotShelterPlan`): each plan checks every member's spot and its walk against
/// the hazards round it. A spot or walk a hazard takes is replaced by a hazard-free part of the same shelter, else another
/// shelter, else a wait outside the hazard. The hazard escape of a member with such an order walks to the order's own goal
/// (`EscapeGoal`), so one decision moves it.
class TC_GAME_API BotShelterOrders
{
public:
    /// One member in the current seek. Its spot is in its open shelter order.
    struct Member
    {
        bool None = false;          // no shelter is reachable: the member follows as usual
        uint32 NoneMs = 0;          // when that was last looked at, getMSTime()
        bool HoldLogged = false;    // the member's row as the hazard starts is written
        uint32 FreesMs = 0;         // when it last was on its way to break a member's prison first, getMSTime() (`Frees`)
    };

    /// One member's wait at the edge of the hazard's area (`Execute`).
    struct Entry
    {
        uint32 EvalMs = 0;          // when it was last decided, getMSTime()
        bool Hold = false;
        uint32 OpenSinceMs = 0;     // since when it waits for the party to enter the empty area (`BotShelterPlan::OpensArea`)
        float X = 0.0f;             // where its walk led
        float Y = 0.0f;
    };

    /// One run's shelter phase.
    struct Party
    {
        bool Active = false;        // the hazard's cycle runs
        /// On from the moment the members are moved into shelter until the hazard has passed.
        bool Seek = false;
        uint32 SeekCycle = 0;       // the hazard cycle the seek belongs to
        uint32 SeekSinceMs = 0;
        uint32 LeadMs = 0;          // how long before the hazard the seek starts, from the walks to the nearest shelter
        uint32 LeadEvalMs = 0;
        uint32 LastPhase = 0xFF;
        uint32 AreaId = 0;          // the hazard's area
        BotShelterEdge Edge;        // the part of it the hazard reaches (`BotShelterState::edge`)
        int32 SharedIndex = -1;     // the shelter chosen for the tank and the healer together in this seek, -1: none
        std::map<ObjectGuid, Member> Members;   // bot-state: owner Party - cleared with each seek
        std::map<ObjectGuid, Entry> Entries;    // bot-state: owner Party - dropped with the party's run
        /// The tank's last decision on leaving its shelter in the calm (`LeaveHolds`).
        uint32 GateEvalMs = 0;
        bool GateHold = false;
        bool GatePull = false;
        ObjectGuid GateTarget;
        uint32 GateLogMs = 0;
        int32 GateLogged = -1;
        /// The shelter nearer to its pack the tank walks on to while the hazard would meet the whole way (`WalkOnSpot`).
        bool WalkOn = false;
        uint32 WalkOnCycle = 0;
        float WalkOnX = 0.0f, WalkOnY = 0.0f, WalkOnZ = 0.0f;
        /// The hazard cycle (0: none) before which the tank walks out of the hazard's reach to its pack, and where it leaves it (`WalksOut`).
        uint32 OutCycle = 0;
        float OutX = 0.0f, OutY = 0.0f;
        /// The last answer of `LegEntersTooLate` or, with no `LegTarget`, of `WalkEntersTooLate`.
        uint32 LegEvalMs = 0;
        ObjectGuid LegTarget;
        bool LegLate = false;
        uint32 ThroughEvalMs = 0;   // the draw's walk to the shelter at its stand (`DrawsThrough`), last asked
        bool Through = false;
    };

    /// The lane's state on one instance, by the run's group. A party's entry is dropped with its run.
    struct State
    {
        std::map<ObjectGuid, Party> Parties;    // bot-state: owner State - by group, dropped when its run ends
        uint32 LastPlanMs = 0;                  // when the controller last planned, getMSTime()
    };

    /// The controller's tick: every run of the instance.
    static void Plan(BotInstanceController& controller, InstanceMap* map);
    /// \a bot's tick (`BotInstanceController::UpdateBot`, the controller held, \a bot alive): carries out its open shelter order.
    /// True when the order owns the member's movement for the tick (a member fighting a target is left to its posture).
    static bool Execute(BotInstanceController& controller, Player* bot, BotDungeonRun& run, uint32 now, bool movementOverridden);

    /// Whether the hazard's cycle runs for \a bot's run.
    static bool Active(Player* bot);
    /// Whether \a bot's run is in its shelter seek.
    static bool PartySeeks(Player* bot);
    /// Whether \a bot's run is in its shelter seek and \a bot stands in the hazard's area.
    static bool Seeking(Player* bot);
    /// Whether \a bot is walking into its shelter or holding there. The follow layer (`BotAI::UpdateInstanceParty`) and the
    /// spacing step-aside yield while this holds; the party assist does not.
    static bool OwnsMovement(Player* bot);
    /// `OwnsMovement`, also while \a bot breaks a prison first (`Frees`).
    static bool Shelters(Player* bot);
    /// Whether \a bot, a damage dealer dealing \a ratePerSec, breaks \a prison and is in its shelter before the hazard comes
    /// (`BotShelterPlan::FreesFirst`). False when the party does not seek shelter.
    static bool TimeToFree(Player* bot, Unit const* prison, double ratePerSec);
    /// \a bot is on its way to break a prison: until FREES_HOLD_MS after the last call its shelter order leaves its movement to its fight.
    static void Frees(Player* bot);
    /// Whether a root of \a rootLeftMs (-1: it has no end) keeps \a bot out of the shelter it has a spot in when the hazard comes, or while it is
    /// there (`BotRootBreak::DueForShelter`).
    static bool HeldOutside(Player* bot, int32 rootLeftMs);
    /// Whether \a bot, a member other than the tank, has a spot in a shelter while the party seeks: the shelter order alone moves it, to
    /// the spot and there until the hazard has passed. The pull chain's waits and the strafe for a cast yield to it.
    static bool HoldsMember(Player* bot);
    /// Whether \a bot, sheltered while the party seeks, stays in its shelter under \a hazard for now: a creature's cast at an area whose
    /// strike is farther off than the walk out of it (`BotShelterPlan::StaysUnder`).
    static bool StaysUnder(Player* bot, BotHazard::Hazard const& hazard);
    /// Whether the hazard is on or comes within EXPOSED_MS while \a bot stands in its area outside every shelter.
    static bool Exposed(Player* bot);
    /// Whether the hazard is on, or starts before \a bot could still wait and reach its shelter in time: its walk then goes on into
    /// a pack nobody has pulled.
    static bool EntersNow(Player* bot);
    /// Whether \a bot must enter its shelter now (`EntersNow`) while a walk to (\a x, \a y) leads it elsewhere: not to the shelter's spot.
    static bool LeadsPast(Player* bot, float x, float y);
    /// The shelter spot of the run's tank (or the waypoint of its walk there) while the party seeks shelter, false otherwise.
    static bool TankSpot(Player* tank, float& x, float& y, float& z);
    /// The spot a gather of \a tank is brought to while the party seeks shelter; false without one, and for a shelter that only opens with
    /// the fight of a creature (`BotShelterEllipse::Opener`).
    /// \a inTime: whether the tank is there in time (`BotShelterPlan::GatherInTime`).
    static bool GatherSpot(Player* tank, Position& spot, bool& inTime);
    /// Whether the draw of \a tank's gather goes on through the coming hazard to the shelter at its stand (`BotShelterPlan::DrawsThrough`).
    static bool DrawsThrough(Player* tank);
    /// The length of the calm between two hazards of \a tank's instance; the largest number without a hazard.
    static uint32 LongestCalmMs(Player* tank);
    /// The milliseconds until the instance hazard of \a tank's run has passed; 0 without one.
    static uint32 CalmInMs(Player* tank);
    /// Whether the hazard interrupts the draw of \a tank's gather, and where the tank waits it out (`BotShelterPlan::PausesDraw`). \a trail: the way
    /// it walked, the newest point last. \a next: the creature of the current leg, null when that one is drawn. \a waits: it waits already.
    /// \a heldMs: the gather's waits. \a stand: nothing is left to draw, and the tank walks there with what it drew.
    static BotShelterPlan::DrawPause DrawPauses(Player* tank, bool fights, bool legsLeft, Unit* next, float reachYd, std::vector<Position> const& trail,
        bool waits, uint32 heldMs, uint32 now, Position& spot, Position const* stand = nullptr);
    /// The shelter spot of \a member, a non-tank member, while it fights \a target: true with the spot when the member
    /// stands there (every ranged member and healer; a melee member whose target stands outside the shelter or in a ground
    /// hazard). False leaves the member's posture in charge.
    static bool MemberSpot(Player* member, Unit* target, float& x, float& y, float& z);
    /// The goal of \a bot's open shelter order for its hazard escape: its spot, or the waypoint round a hazard on the way
    /// there. False with no order, while it waits outside a hazard with no spot, and for a member its posture moves
    /// (`MemberSpot` on \a victim).
    static bool EscapeGoal(Player* bot, Unit* victim, float& x, float& y, float& z);
    /// The area effect the shelter of \a bot's open order consists of (`BotShelterEllipse::Effect`): no hazard to it. Empty
    /// with no order and for a shelter of plain ground.
    static ObjectGuid ShelterEffect(Player* bot);
    /// The tank's calm-time gate: true while the tank stands on a shelter and leaving it now - the guide walk to the
    /// next shelter along the path, or a pull of \a pullTarget and the walk on to the shelter nearest it - would not end before the next
    /// hazard starts. Writes a throttled `Dungeon.shelter.leave` row with the time budget.
    static bool LeaveHolds(Player* bot, uint32 now, Unit* pullTarget);
    /// Where the tank `LeaveHolds` holds goes meanwhile: the shelter nearer to its pack. False when it stands where it is.
    static bool WalkOnSpot(Player* bot, float& x, float& y, float& z);
    /// Whether the hazard would meet the tank on its way to \a target and on to the shelter nearest it, from wherever it stands:
    /// the pull brought to a fight waits for the next calm. False without a hazard cycle, and for a tank outside the hazard's reach whose
    /// way does not enter it.
    /// \a stayMs: how long the tank stands at the target before the walk on. \a reachYd: how far before the target it turns back.
    static bool WindMeets(Player* tank, Unit* target, uint32 stayMs = 0, float reachYd = 0.0f);
    /// Whether \a at lies where a hazard comes over within \a withinMs, or is on.
    static bool HazardComes(Player* bot, Position const& at, uint32 withinMs);
    /// Whether the calm holds a walk of the party along \a way that takes \a neededMs: it is over before the party would seek a shelter again. True
    /// without a hazard cycle and for a way outside the hazard's reach; false while the party seeks shelter. \a endMs: what is left of the calm at
    /// the way's end (0: the walk from there to the nearest shelter, `BotShelterPlan::PassedLeadMs`).
    static bool CalmHolds(Player* tank, std::vector<Position> const& way, uint32 neededMs, uint32 endMs = 0);
    /// The middle of the shelter nearest to \a at by path, walked to from there in at most \a maxMs. Nothing without a hazard cycle or such a shelter.
    static std::optional<Position> ShelterBeside(Player* tank, Position const& at, uint32 maxMs);
    /// Whether \a tank, outside the hazard's reach, would enter it on the way to \a target too late to reach a shelter before the hazard
    /// (`BotShelterPlan::EntersTooLate`). Asked again every EVAL_MS.
    static bool LegEntersTooLate(Player* tank, Unit* target, float reachYd, uint32 now);
    /// The same for its walk to its stand \a to.
    static bool WalkEntersTooLate(Player* tank, Position const& to, uint32 now);
    /// The one of \a fighting whose death ends the hazard for good (`BotShelterState::ender`), and the time until the hazard comes again;
    /// null when none is.
    static Creature* EnderAmong(Player* tank, std::vector<Creature*> const& fighting, uint32& untilHazardMs);
    /// The living creature on \a map whose death ends its hazard for good; empty when there is none.
    static ObjectGuid EnderOf(Map* map);
    /// The one of \a gather whose death ends the hazard for good and that makes a shelter round itself, with the \a places in it the tank can
    /// fight at, the best first (`BotShelterPlan::EnderStands`); null when none is.
    static Creature* EnderStands(Player* tank, std::vector<Creature*> const& gather, std::vector<Position>& places);
    /// The area round the creature whose death ends the hazard, while that creature fights \a bot's party: the party fights it in there,
    /// whichever creature a member strikes. Null otherwise.
    static AreaTrigger const* EnderArea(Player const* bot);
};

// The state under a name a header declares without this one.
struct BotShelterOrdersState : BotShelterOrders::State { };

#endif // TRINITYCORE_BOT_SHELTER_ORDERS_H
