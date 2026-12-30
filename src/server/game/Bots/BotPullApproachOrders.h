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

#ifndef TRINITYCORE_BOT_PULL_APPROACH_ORDERS_H
#define TRINITYCORE_BOT_PULL_APPROACH_ORDERS_H

#include "BotPatrolOrders.h"
#include "BotGatherCapacity.h"
#include "BotOrderBoard.h"
#include "BotPullApproach.h"
#include "Define.h"
#include "ObjectGuid.h"
#include "Position.h"
#include <initializer_list>

class BotInstanceController;
struct BotDungeonRun;
namespace BotDungeonRoute { struct Route; }
namespace BotHazard { struct Hazard; }
namespace BotPullChain { struct Stand; }
namespace BotTankOrders { struct StandStepState; }
class Creature;
class InstanceMap;
class Player;
class SpellInfo;

/// The pull-walk lane of the instance's order board: the controller plans how the puller reaches the pull it committed to.
/// The commit asks for the plan (`Ask`) and the puller holds until it is made. The plan is a list of legs: one to the head
/// (the puller opens the pull there), or on a chained pull (`bot_dungeon_pull_chain`) one per creature the gather draws,
/// in the gather's order (`BotPullApproach::GatherOrder`: route pull by route pull, nearest first). On a run with a pull
/// route each leg's walk keeps out of the aggro radius of every creature the pull does not take (a spawn off the route, a
/// route spawn outside the pull, a patrol where it stands and where it walks to next) by rim waypoints
/// (`BotPullApproach::Plans`, each leg checked on the navmesh). The controller issues the current leg to the puller as a
/// pull-walk order (`BotOrder::PullWalkFields`), checks its way while it is walked (a patrol moves) and plans it again
/// from where the puller stands when something stands on it; a leg with no way round holds the puller until one opens or
/// the leg's bound is spent. A guide boon waits while a route creature stands by its spawn or on the straight walk to it:
/// the route pulls it first, in route order (`BotBoonOrders`, `RouteGuard`).
class TC_GAME_API BotPullApproachOrders
{
public:
    /// The puller's commit of a pull opening on \a head (not an engaged pick, not a ranged pull): asks the controller for
    /// the walk plan. \a chainAllowed: no member is fighting, so a chained pull may be gathered.
    static void Ask(BotDungeonRun& run, Creature* head, bool chainAllowed, uint32 now);
    /// The controller's tick: every run of the instance.
    static void Plan(BotInstanceController& controller, InstanceMap* map);
    /// The puller's tick while the run has a walk plan: holds while the plan is asked, then carries out its open
    /// pull-walk order. True while the plan owns the puller's movement.
    static bool Execute(BotInstanceController& controller, Player* tank, BotDungeonRun& run, uint32 now, bool movementOverridden);
    /// The route creature not fighting the party that stands, within its aggro radius plus margin (at least the walk
    /// clear's range), by the point (\a x, \a y, \a z) or on the straight walk of \a puller to it; null when none.
    static Creature* RouteGuard(Player* puller, BotDungeonRun& run, float x, float y, float z);
    /// The living hostile creature, of the route or not, whose aggro radius plus margin holds the point (\a x, \a y, \a z) or
    /// the walked path of \a walker to it; \a walker itself when no path leads there, null when none.
    static Unit* WalkGuard(Player* walker, float x, float y, float z, bool idleOnly = false);
    /// Whether \a pet of \a owner stays with it: the owner is the run's puller and has not brought its gather to the stand yet.
    static bool PetStays(BotDungeonRun const& run, Player const* owner);
    /// Whether the pull opening on \a head is fought where its pack stands: the guide's stand of its gather is the tank's
    /// (`stand chain N tank`: the party walks on with the tank) and the pack is far from \a tank. A pull of such a gather that
    /// is taken alone has no gather stand, and its pack is not brought back to where the party came from.
    static bool StandsAtPack(Player* tank, BotDungeonRun& run, Creature const* head);
    /// Whether \a tank has a walk to \a target that keeps out of the aggro radius of every creature not in \a pack (the planner's
    /// ways: straight, round a side, over the floor). The answer is kept a second per target.
    static bool WayRound(Player* tank, BotDungeonRun& run, Creature* target, std::vector<ObjectGuid> const& pack);
    /// That walk, from \a tank to \a target; empty when there is none.
    static std::vector<BotPatrolRules::Point> const& WayTo(Player* tank, BotDungeonRun& run, Creature* target, std::vector<ObjectGuid> const& pack);

    /// The rotation gate `pack_stacked(yd, pct)`: the pack of \a bot's run's chained gather stands stacked. False while the
    /// puller draws the gather or brings it back (`PullGatherPhase` 1); at the stand (phase 2), and for `CARRY_CLOSE_MS` after a
    /// carry gather pulled its boss (its carried pack and the boss), true once at least \a pct percent of the creatures
    /// fighting the party stand within \a yd yards of the puller or of \a bot's own target (`BotStandOpener::Stacked`); true
    /// otherwise (no chained gather, or the stand ended: the pack collapsed or the stand's bound passed). The rotations hold
    /// their burst cooldowns on it, as the reference players hold them until most of the gathered pack stands together.
    /// False at any time while \a bot is off the pack (`OffPack`).
    static bool PackStacked(Player* bot, float yd, float pct);
    /// The rotation gate `off_pack(yd)`: a damage dealer of a dungeon party stands and aims away from the pack its living tank fights
    /// (an escort of a caster, a walk back): fewer than half as many of the tank's creatures stand within \a yd yards of its
    /// target (a melee one: or of itself) as round the tank (`BotStandOpener::OffPack`). False on an encounter boss.
    static bool OffPack(Player* bot, float yd);
    /// While \a bot draws a chained gather toward a `Party` stand (`PullGatherPhase` 1): the milliseconds its walk to the
    /// stand spot still takes at its run speed (the creatures chasing it reach it only after it stops); 0 otherwise.
    static uint32 StandWalkMs(Player* bot);
    /// The rotation gate `stand_in_ms`: the same once \a bot's run's puller has drawn the last creature and brings the pack back, else -1.
    static int32 StandInMs(Player* bot);
    /// The seconds until the pack \a tank draws stands: its walk over the creatures left to draw as such walks go (`BotPullApproach::DRAW_TAKES`), and what is
    /// left of the hazard it waits out (\a waitSec: that part of it).
    static float PackStandSec(Player* tank, BotDungeonRun const& run, float* waitSec = nullptr);
    /// The rotation gate `gather_in_ms`: the same in milliseconds while the puller of \a bot's run draws, its waits on the way included; -1 once the pack
    /// closes at the stand and outside a gather.
    static int32 GatherInMs(Player* bot);

    /// The stand lane: over a chained gather's stand's first 60 s the tank chooses where the pack stacks and compacts it there.
    /// An immobile creature fighting the party (a kill-first summon such as Starvation Effigy, a rooted creature) is the stack
    /// point once it appears: the tank walks the pack onto it in short steps, facing the pack. A caster standing off out of
    /// cleave reach on the tank is the stack point otherwise. With no stack point, while a creature coming to the tank stands
    /// more than 5 yd from it or the coming creatures spread more than 3 yd round their centroid, the tank takes short side or
    /// back steps (2 yd, 3 yd/s, a second apart) away from the pack and from the stragglers' side, never out of the healer's
    /// reach, into a ground area or into a creature not fighting; it holds still facing the pack once compacted. In any other
    /// trash fight the lane runs while an immobile kill-first creature of it stands within the stack point's reach (`AnchorFight`):
    /// the tank brings the pack onto it. While the tank shelters from an instance hazard
    /// (`BotShelterOrders::TankSpot`) the lane leaves it to its place there. True while the lane owns the tank's movement. Called by the tank's melee posture (`StandOwns`) and the stand of `Execute`.
    static bool Stand(BotInstanceController& controller, Player* tank, BotDungeonRun& run, char const* source);
    /// Whether \a tank is on its way to a boss it brings to the party's fight (`Run::PullState::OverlapBoss`): its assist and its stand
    /// leave its movement and its target to that walk.
    static bool DrawsBoss(Player* tank);
    /// Whether \a tank is on its way out of a fight whose last creatures the others kill: to a boss it brings (`DrawsBoss`), on to the
    /// floor of a boss it has begun (`BotBossFloorOrders::GoesIn`), or on the guide's walk (`BotPrepOrders::UpdateLeftover`). Its assist does not take it back.
    static bool LeavesFight(Player* tank);
    /// The tank's melee posture asks the stand lane first (`Stand` on the run \a tank pulls for): true while it owns the
    /// tank's movement.
    static bool StandOwns(Player* tank);
    /// How far the healer stands from the tank at a chained gather's stand (the +24 reference Restoration Shaman stands
    /// 9.6 yd from its tank, inside its own Healing Rain over the stack).
    static float StandHealerReach() { return 12.0f; }
    /// The range \a tank draws a creature from without walking to it once its taunt is ready.
    static float TauntReach(Player* tank);
    /// Whether \a bot's run is in a chained gather's stand's first `STAND_LANE_MS` (the stand lane's window).
    static bool AtGatherStand(Player* bot);
    /// Whether \a caster stands off the stand the tank of \a bot's run holds the gather at (`BotPullApproach::BroughtIn`).
    static bool BroughtIn(Player* bot, Unit const* caster);
    /// Whether \a creature imprisons members: a spell it casts, or one of the same name beside it in the spell data (a script's own
    /// cast), roots its target and summons a creature on it (Glacial Tomb 1241463, 1241464 of Avatar of Determination); read once
    /// per entry. Or it did so before on this server (`NoteJailer`).
    static bool Jails(Creature const* creature);
    /// Whether a prison holds \a member: a root whose spell summons the creature that has to die for it to end.
    static bool Imprisoned(Player const* member);
    /// Whether a prison holds \a member away from its party (`BotHeldMember::Apart`).
    static bool HeldApart(Player const* member);
    /// \a prison holds \a prisoner: the creature that cast the root on it is noted as one that imprisons members (by map and entry).
    static void NoteJailer(Player const* prisoner, Creature const* prison);

    /// The creature whose root with a prison holds \a prisoner; null: none.
    static Creature* JailerOf(Player const* prisoner);
    /// Ms until the next hostile cast of \a jailer that is no prison ends, by its SmartAI timers; -1 when they tell none.
    /// \a radiusYd: how far that cast strikes round the jailer itself, 0 for one that strikes elsewhere.
    /// \a spellId: that cast.
    static int32 JailerStrikesMs(Creature const* jailer, float* radiusYd = nullptr, uint32* spellId = nullptr);
    /// How far from \a jailer \a member, held where it is, stands as the jailer's next strike begins: a jailer goes to its victim until then.
    static float JailerStrikeYd(Creature const* jailer, Player const* member);
    /// Whether \a member stands \a jailer's next strike round itself in its prison and is still healthy after it (`BotPullJail::Outlives`).
    static bool OutlivesStrike(Creature const* jailer, Player* member);
    /// The strike round itself a jailer of \a member lands while the prison it lands first may still hold that one.
    struct PrisonStrike
    {
        Creature* Jailer = nullptr;
        uint32 Spell = 0;
        uint32 PrisonMs = 0;            // from now until the prison lands
        uint32 StrikeMs = 0;            // ... and the strike
    };
    static std::optional<PrisonStrike> StrikeInPrison(Player const* member);

    /// The creature \a cast summons round each member it imprisons (a prison the party breaks); 0 for another cast.
    static uint32 PrisonEntry(SpellInfo const* cast);
    /// Whether a creature that imprisons members fights \a bot's party. The healer then stands `JailHealerReach` from the tank: its
    /// prison is broken with the others' when it stands in the stack, and by nobody when it does not. In the +19 to +25 references
    /// the Restoration Shaman stands 3.5 yd from the party's middle at each Glacial Tomb (nine of ten: 6.9 yd or less).
    static bool JailerFights(Player* bot);
    /// Whether such a creature is still to be drawn in the run's gather or stands in one of the next `JAILER_AHEAD_PULLS` pulls of its route.
    static bool JailerAhead(Player const* bot);
    static constexpr uint32 JAILER_AHEAD_PULLS = 2;
    /// Whether one of them keeps the next pull from that fight: one that is not `BotPullJail::NearlyDead`.
    static bool JailerHolds(Player* bot);
    /// A strike round a jailer that fights \a bot's party.
    struct JailerStrike
    {
        Creature* From = nullptr;
        float Yd = 0.0f;            // how far it strikes, from the jailer's centre
        int32 PrisonMs = -1;        // to the jailer's next prison (-1: not known)
        int32 StrikeMs = -1;        // to the strike's landing
    };
    /// The strike under way whose area a member that fights at range or heals keeps out of. Nothing for a raid.
    static std::optional<JailerStrike> KeepsClearOf(Player* bot);
    /// Whether a jailer that fights \a bot's party strikes round itself.
    static bool JailerStrikesRound(Player* bot);
    static float JailHealerReach() { return 6.0f; }
    /// Ms until the prison lands for which \a bot's party gathers on its tank now (`BotPullJail::Musters`); -1: none.
    static int32 MusterMs(Player const* bot);
    /// Whether \a puller stands on the way of its gather for the healer to close up.
    static bool StandsForHealer(Player const* puller);
    /// Whether \a tank draws its gather, a wait on the way included (`BotTankRelief::Draws`).
    static bool DrawsGather(Player const* tank);
    /// Whether a creature of \a tank's gather that it has no threat on comes into the reach of its strike, which is ready: a dash would leave it behind.
    static bool StrikeAwaitsUntouched(Player* tank);
    /// Whether \a bot, the puller of a gather, leaves \a target alone until it is at the place of its stand: a creature of the pack beside that
    /// place which nobody fights yet (`BotPullApproach::StrikeAwaitsPlace`).
    static bool StrikeAwaitsPlace(Player const* bot, Unit const* target);
    /// Whether \a bot, the puller of a gather, keeps its pull \a spell from \a target for the pack it draws next (`BotPullApproach::KeepsPull`).
    static bool KeepsPull(Player* bot, uint32 spell, Unit const* target);
    /// Whether \a bot, the puller of a key's gather, keeps the global cooldown that \a spell at \a target would start for the strike that draws its next
    /// pack (`BotPullApproach::KeepsDraw`). A creature on another member is struck all the same.
    static bool KeepsDraw(Player* bot, SpellInfo const* spell, Unit const* target);
    /// Whether \a tank runs out of its pack (`BotTankRelief`).
    static bool OnReliefRun(Player const* tank);
    /// Whether the relief sees \a member, the tank of a pack, lose more than its health and healing cover, for at least \a forMs.
    static bool ReliefDue(Player const* member, uint32 forMs = 0);
    /// Whether that need takes \a member's longest defensive too (`BotTankRelief::Grave`).
    static bool ReliefGrave(Player const* member);
    /// The yards from \a puller to its party's living healer on the map; 0 when there is none.
    static float HealerBehindYd(Player* puller);
    /// Ms to the landing of \a jailer's next prison, by its cast under way or its SmartAI timers; -1 when neither tells it.
    static int32 PrisonLandsMs(Creature const* jailer);
    /// Ms until the next prison of a jailer that fights \a bot's party lands; -1: none is known.
    static int32 NextPrisonMs(Player const* bot);
    /// The gather tagger's stop: once the puller walks its pack back (\a next is not the tag in progress) or the stand began,
    /// \a tagger takes no further pack; the creatures it did not tag are left to the puller (`tag_late` row). True when it stopped.
    static bool TaggerStops(Player* tagger, BotDungeonRun& run, Creature const* next);
    /// A lasting ground area (an area trigger or dynamic object that is no line, front arc, mover, impact still to land or data
    /// row: Rotten Ground): the stand lane steps the tank out of it itself.
    static bool StandGround(BotHazard::Hazard const& hazard);
    /// Whether \a bot, the tank on its walk to draw a gather or to bring it to the stand or a member on its walk to the wait point,
    /// goes on through \a hazard instead of escaping it: a small ground area its walk leaves by itself.
    static bool GatherWalksThrough(Player* bot, BotHazard::Hazard const& hazard);
    /// Whether the stand lane takes \a tank out of a lasting ground area (`StandGround`): the tank of a run in its gather
    /// stand's lane window, not held. The combat hazard escape takes no claim for such ground then.
    static bool StandTakesGround(Player* tank);
    /// Why the stand lane does not take \a tank out of ground (`StandTakesGround`): "" when it does.
    static char const* StandGroundRefusal(Player* tank);
    /// Whether the stand lane's step of \a tank is in flight (the run's own chases leave it to its end).
    static bool StandStepping(Player* tank);
    /// Whether the stand lane has \a tank's pack at an immobile creature, or on the way to it.
    static bool StackHolds(Player* tank);
    /// Whether \a creature summons a kill-first creature of the guide (a SmartAI cast or a creature spell with a summon
    /// effect of such an entry, such as Spirit of Hunger's Starvation Effigy). Read once per entry.
    static bool SummonsKillFirst(Creature const* creature);
    /// The seconds until \a tank, the puller of \a run's gather, stands at its `Party` stand: over the creatures it has still to draw and
    /// back (`BotPullApproach::DrawSec`), on the walk back its way left.
    static float PullerStandSec(Player* tank, BotDungeonRun const& run);
    /// How the navmesh leads from one point straight to the next, for \a walker.
    static BotPullApproach::FloorStep FloorStepOf(Player* walker);
    /// The same without `StandSec`'s earliest arrival: the seconds its draws and walk take when it draws every creature left.
    static float PullerDrawSec(Player* tank, BotDungeonRun const& run);
    /// The seconds until the puller stands with all of its planned draw, from where it is, and the \a place of that stand; negative: no draw
    /// is planned and \a place stays as it is.
    static float DrawStandSec(Player* tank, BotDungeonRun const& run, Position& place);
    /// The way of \a walker to \a to inside the run's corridor round \a disks, up to the pull after the run's last one; not found where there is none.
    static BotPullApproach::RoundWay CorridorRound(Player* walker, BotDungeonRun& run, BotPullApproach::WalkPoint const& to,
        std::vector<BotPullApproach::Threat> const& disks);
    /// \a walker's way over the floor from where it stands to \a to round every disk (`BotPullApproach::Round`), with a member's limits
    /// (`BotWayRules::FloorSearch`).
    static BotPullApproach::RoundWay FloorRound(Player* walker, BotPullApproach::Point to, std::vector<BotPullApproach::Threat> const& disks);
    /// The seconds into its fight at which \a creature's SmartAI first summons such a creature at the earliest; 0 when not timed.
    static float FirstSummonSec(Creature const* creature);
    /// Ms until \a creature, in its fight, may summon the next such creature: 0 while it casts, by its SmartAI timers; -1 when they do not tell.
    static int32 NextSummonMs(Creature const* creature);
    /// The point nearest the \a centres, in order, on rings round each (from \a minYd), on ground and in the centre's sight,
    /// that no creature outside the run's pack reaches with its aggro radius plus the party's spread; \a blocker: the
    /// refused points' nearest creature with the largest margin. With a \a watch no patrol of it comes near the point either and
    /// the tank can walk there; \a maxYd: the largest ring (0: the lane's own); \a own: creatures of a pull that is not the run's yet;
    /// \a straight: the tank steps there on a straight line, which leads past no waiting creature's aggro radius either. False when none.
    static bool ClearStandSpot(Player* tank, BotDungeonRun const& run, std::initializer_list<Position> centres, Position& spot,
        uint32& tested, Creature*& blocker, float& blockerMargin, float minYd = 0.0f, BotPatrolOrders::StandWatch const* watch = nullptr, float maxYd = 0.0f,
        std::vector<ObjectGuid> const* own = nullptr, bool straight = false);
    /// The ways on which the puller may bring a pack from \a from to \a to, the shortest first: round what stands beside them, and also clear of
    /// every place the waypoint patrols walk over. Empty when none is found.
    static std::vector<std::vector<BotPatrolRules::TrackPoint>> BackWays(Player* tank, BotDungeonRun& run, Position const& from, Position const& to);
    /// Whether \a place, where members of \a run are to wait, lies in reach of a standing creature that is no part of the pull (or of a boss
    /// the instance lets go soon), and the nearest clear place round it.
    static bool WaitPlaceMoves(Player* tank, BotDungeonRun const& run, Position const& place, Position& spot);
    /// The guide's `Party` stand \a stand of a trimmed gather of \a creatures: kept when one of them stands at it, else the nearest clear point
    /// (`ClearStandSpot`) round it, then round the point the puller starts from, which it is when none is clear (\a found false).
    static Position TrimmedStand(Player* tank, BotDungeonRun const& run, Position const& stand, std::vector<Creature*> const& creatures,
        std::vector<ObjectGuid> const* own, bool& found, uint32& tested, Creature*& blocker, float& blockerMargin);
    /// The largest ring on which a stand moved off a patrol's walk is looked for, and the first.
    static constexpr float STAND_PATROL_MAX_YD = 25.0f;
    static constexpr float STAND_MOVE_STEP_YD = 5.0f;
    /// The controller's `Group.pull.stand_pack` row every 0.5 s of a chained gather's walk and the stand's first 60 s: the creatures fighting
    /// the party round the tank (the pack and the creatures holding it on their threat list), their kind (coming, standing
    /// off, immobile, held), spread, the tank's position and facing and the stand lane's step.
    static void StandPackRow(BotInstanceController& controller, Player* tank, BotDungeonRun& run);

    /// What the commit of a pull on \a pack would gather beside the fight in \a asked (`BotGatherCapacity::Choose`). False when it is no gather of a chain.
    static bool AskGather(BotInstanceController& controller, Player* tank, BotDungeonRun& run, std::vector<Creature*> const& pack, uint32 now,
        BotGatherCapacity::Asked& asked);

private:
    /// The fight leaves a place a patrol comes to before its projected end: the tank takes the pack to the nearest clear place round
    /// itself or to the one the gather was planned at; with none a member holds the patrol when it can
    /// (`BotHoldOrders`). True while the step owns the tank's feet.
    static bool PatrolStep(BotInstanceController& controller, Player* tank, BotDungeonRun& run, BotTankOrders::StandStepState& state, uint32 now);
    /// The tank leads a jailer away from a member its prison holds, before the area strike that kills the member (`StruckInPrison`). True while the
    /// step owns the tank's feet.
    static bool PrisonStep(Player* tank, BotDungeonRun& run, BotTankOrders::StandStepState& state, uint32 now);
    /// Whether a jailer that fights \a tank kills the held \a member with its next area strike when the tank stands at \a at: the jailer comes to its
    /// melee reach there.
    static bool StruckInPrison(Player* tank, Player* member, Position const& at);
    /// The tank's run out of its pack that `BotRotationMgr::PlanTankRelief` asked for: begun, or going on. True while it holds the tank's feet.
    static bool ReliefRun(BotInstanceController& controller, Player* tank, BotDungeonRun& run, BotTankOrders::StandStepState& state, uint32 now);
    static Creature* StandAtEnder(Player* tank, BotDungeonRun const& run, uint32 chain, std::vector<Creature*> const& stops, BotPullChain::Stand& stand);
    static void StandForSummoner(Player* tank, BotDungeonRun const& run, uint32 chain, std::vector<Creature*> const& stops, Creature& summoner,
        BotPullChain::Stand& stand);
    static void PartyApproach(Player* bot, BotDungeonRun& run, uint32 now);
    static uint32 FindChain(Player* tank, BotDungeonRun& run, std::vector<ObjectGuid> const& pack, std::vector<uint64>& spawns);
    /// The gather of the chain that holds a creature of \a pack: its \a spawns as a commit draws them (without those carried into a boss or walked
    /// past). The chain, 0 when none.
    static uint32 GatherOf(Player* tank, BotDungeonRun& run, std::vector<ObjectGuid> const& pack, std::vector<uint64>& spawns);
    static void MakePlan(BotInstanceController& controller, Player* tank, BotDungeonRun& run, uint32 now);
    static void Advance(BotInstanceController& controller, BotOrder::Board& board, Player* tank, BotDungeonRun& run, uint32 now);
    /// Whether an instance hazard interrupts the draw (`BotShelterOrders::DrawPauses`): the puller waits it out with what it drew
    /// (`BotPullJail::Wait::Cover`) and goes on with the legs left.
    static bool PausesInGather(BotOrder::Board& board, Player* tank, BotDungeonRun& run, uint32 now);
    /// Whether the puller stands on its way with what it drew until the party's healer closed up (`BotPullLead`, `BotPullJail::Wait::Healer`).
    static bool WaitsForHealer(BotOrder::Board& board, Player* tank, BotDungeonRun& run, uint32 now);
    /// Whether \a tank, low on the way of its gather, can stand for its health: its healer reaches it, and no patrol comes by.
    static bool HealthReached(Player* tank, BotDungeonRun const& run);
    /// Whether the puller stands with what it drew until its health is back (`BotPullApproach::WaitsForHealth`, `BotPullJail::Wait::Health`).
    static bool WaitsForHealth(BotOrder::Board& board, Player* tank, BotDungeonRun& run, float summonerYd, uint32 now);
    /// Whether the puller stands on its way because a prison holds a member away from it, until that one is free and near again (`BotHeldMember`,
    /// `BotPullJail::Wait::Member`).
    static bool WaitsForMember(BotOrder::Board& board, Player* tank, BotDungeonRun& run, uint32 now);
    /// Whether the puller stands on its way until a creature it left behind closed up, whose run to a place farther on would lead the strikes of the
    /// party's worn procs past a creature nobody has pulled (`BotTrailWait`, `BotPullJail::Wait::Trail`).
    static bool WaitsForTrail(BotOrder::Board& board, Player* tank, BotDungeonRun& run, uint32 now);
    /// Whether the puller stands before its draw while a patrol passes the next pack: a creature that enters a fight calls those near it
    /// (`CreatureFamilyAssistanceRadius`), and the patrol would come along (`BotPullJail::Wait::Passing`).
    /// It stands only when no other pack is left to draw first; true also in the update that moves the pack to the gather's end.
    static bool WaitsForPassing(BotOrder::Board& board, Player* tank, BotDungeonRun& run, uint32 now);
    /// Carries out what the party's seek for shelter changes in the gather in progress (`BotShelterPlan::SeekInGather`): true when the gather ended.
    static bool SeeksInGather(BotOrder::Board& board, Player* tank, BotDungeonRun& run, uint32 now);
    /// The yards the nearest creature that is neither of \a run's pack nor of \a own is short of noticing a member at \a place (below 0: it does).
    static float PlaceMarginYd(Player* tank, BotDungeonRun const& run, Position const& place, std::vector<Creature*> const& own);
    /// Whether \a tank, its gather drawn, brings it to the place of its `Tank` stand.
    static bool GoesToPlace(Player* tank, BotDungeonRun const& run);
    /// Whether the puller of a `Tank` stand, its last pack drawn, brings the gather away from where it stands: a creature that is no part of
    /// it waits within its aggro radius, the members' spread and the clear margin of that place, and a clear place is near. The stand
    /// is a `Party` one there then.
    static bool LeaveDrawPlace(BotInstanceController& controller, Player* tank, BotDungeonRun& run, uint32 now);
    static void Collapse(BotOrder::Board& board, Player* tank, BotDungeonRun& run, uint32 now);
    static void GoOn(BotInstanceController& controller, Player* tank, BotDungeonRun const& run, BotDungeonRoute::Route const& route, uint32 chain, std::vector<uint64>& spawns, bool logged = true);
    static void EndPlan(BotOrder::Board& board, Player* tank, BotDungeonRun& run, uint32 now, char const* why,
        BotOrder::OrderState state, BotOrder::Reason reason, char const* chainReason);
};

#endif // TRINITYCORE_BOT_PULL_APPROACH_ORDERS_H
