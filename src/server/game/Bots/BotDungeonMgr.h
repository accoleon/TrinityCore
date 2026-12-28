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

#ifndef TRINITYCORE_BOT_DUNGEON_MGR_H
#define TRINITYCORE_BOT_DUNGEON_MGR_H

#include "BotAreaHold.h"
#include "BotCorridorRules.h"
#include "BotDungeonRoute.h"
#include "BotPullChain.h"
#include "Define.h"
#include "ObjectGuid.h"
#include <atomic>
#include <map>
#include <memory>
#include <mutex>
#include <unordered_map>
#include <string>
#include <vector>

namespace G3D { class Vector3; }

class Creature;
class Group;
class Player;
class Unit;
class SpellInfo;
struct BotDungeonBoon;
struct BotDungeonBoonTarget;
struct BotDungeonRun;
struct BotGuideRoute;
struct BotGuideStep;
struct DungeonEncounterEntry;
class InstanceScript;
struct BotInstanceRoutePoint;
struct BotPullDensity;

/// The first slice of `BotGoal::Dungeoning`: a party that is
/// *inside* a dungeon run runs the instance.
///
/// What is already there and deliberately reused, never re-implemented:
/// the queue / fill / proposal / role-check handshake (`BotLfgMgr`), the
/// role-spec conversion, the in-instance hold of the guide route
/// (`BotQuestMgr::HoldsRouteInInstance` - no questing, no route cursor, no
/// travel plans while the hold lasts), the in-instance follow/spread and the
/// assist (`BotAI::UpdateInstanceParty`), the
/// tank's threat/taunt path and the corpse recovery
/// (`BotAI::HandleCorpseRecovery`).
///
/// What this adds is the missing half: until now an in-instance party only
/// *reacted* - the assist answers a fight somebody else started, and a party
/// whose leader is a bot (every LFG fill) held its position, so the party never
/// entered the instance at all. Here the party **advances**:
///
///   * a bot whose LFG state is `dungeon` and that stands on that dungeon's own
///     map (the core's own test, `LFGMgr::inLfgDungeonMap`, the same one the
///     group stuck watchdog asks) is in a *run*; the run is keyed by its group and
///     holds its pack, its counters and its own log lines;
///   * the party's **tank is the march anchor**: every other member follows the
///     puller (not the LFG group's own leader, which is a bot and holds still),
///     and the puller itself follows nobody - it is the one that walks;
///   * the puller **picks the next pack** of the instance's own creatures - the
///     nearest eligible cluster, where "eligible" is the engagement gate's own
///     density rule (a cluster larger than `Bot.Dungeon.MaxPackSize` is left
///     alone) - waits until the party is gathered
///     (`Bot.Dungeon.PartyGatherRadius`), opens on it and walks it in;
///   * the rest is the existing assist: everyone joins the puller's fight, keeps
///     its role's posture and loots what falls. When the pack is down the party
///     loots it and the puller picks the next one - the party keeps moving
///     instead of idling at the entrance;
///   * the run's own book is kept: pulls, kills and deaths. A member that dies is
///     counted, and the existing corpse recovery brings it back where it fell,
///     from where it follows the party again.
///
/// Deliberately *not* here: no
/// boss handling, no loot rules, no completion handshake, and no instance route
/// or waypoint data - "deeper into the instance" is exactly "the nearest pack
/// that is still alive", so a run stops where its search radius stops.
class BotInstanceController;
namespace BotTankOrders { struct GroundStepper; }

class TC_GAME_API BotDungeonMgr
{
public:
    static BotDungeonMgr* instance();

    BotDungeonMgr(BotDungeonMgr const&) = delete;
    BotDungeonMgr(BotDungeonMgr&&) = delete;
    BotDungeonMgr& operator=(BotDungeonMgr const&) = delete;
    BotDungeonMgr& operator=(BotDungeonMgr&&) = delete;

    /// Called every tick for every in-world bot, from the in-instance branch of
    /// `BotAI::UpdateAI` (after the party layer, so a hazard escape that
    /// consumed the tick is not stomped by the puller's chase).
    /// @param movementOverridden true while the combat-hazard avoidance owns the
    ///        bot's movement this tick (`BotAI::_hazardAvoidActive`): the pull
    ///        still counts and logs, only its chase stands down - a mechanic
    ///        always outranks the march.
    /// @param mayHoldRunPlace the caller's per-bot flag: true while the bot may still hold a place in a run (or the
    ///        nav state that goes with one). A bot outside a run gives its place up once and the flag drops to false
    ///        when the registry holds no place for it; while it stays false the outside-a-run tick touches no lock.
    ///        Taking the run's path sets it again.
    void UpdateBot(Player* bot, uint32 diff, bool movementOverridden, bool& mayHoldRunPlace);

    /// Forget a bot (it logged out): its membership and its alive flag go with
    /// it, so the run stops counting a bot that is gone.
    void StopBot(ObjectGuid guid);
    /// How many teardown-tagged members still hold \a guid (its place in a run, through the instance controllers'
    /// registry, and its record in the crossing lane of any instance); \a kept receives the kept-tagged ones (none). The
    /// registry, then one controller at a time, never nested.
    std::size_t CountBotState(ObjectGuid guid, std::size_t& kept) const;

    /// Whether `bot` is a member of a dungeon run this manager drives:
    /// `Bot.Dungeon.Goal.Enabled`, an LFG state of `dungeon`, a group, and the
    /// map it stands on being that group's own dungeon.
    bool IsDrivingRun(Player* bot) const;

    /// Whether `group` is a run this manager is driving right now - the question
    /// the LFG sweep asks before it calls a party an abandoned, persisted run.
    /// A group this process drives is not abandoned whatever its `lfg_data` row
    /// says: the all-bot self-queue forms its own run, a reused LFG-group guid can
    /// still carry a stale `IsRestoredFromDB` claim, and a party that pauses to
    /// gather stands still for longer than `Bot.Dungeon.StuckSeconds` without
    /// being abandoned at all.
    bool IsDrivingGroup(ObjectGuid group) const;

    /// Whether `bot`'s group holds a live run of this manager's on the map the bot
    /// stands on (the run's own map and the finder's dungeon map for the bot). A bot of such a
    /// run leaves it only through the run's departure (`BotLfgMgr::QueueLeaveDungeonRun`),
    /// never by walking into the instance's exit teleport trigger.
    bool HoldsRunOnMap(Player* bot) const;

    /// The instance id of `group`'s run (0 = no run, or no member seen on its map yet): the join key of
    /// the structured log's Group rows written outside this manager.
    uint32 GetRunInstanceId(ObjectGuid group) const;

    /// The finder sweep ends `group`'s driven run (`no_human`): latch it and write the run's one
    /// `Group.run.end` row now, with this manager's counts, before the members' departure rows. false = no driven run
    /// for the group (the sweep writes the row itself).
    bool LatchRunEnd(ObjectGuid group, char const* endedBy, std::string const& why);

    /// Whether `group`'s driven all-bot run is not ending and `state` is one of the finder's re-queue states
    /// (role check, queued, proposal): the refill of a short run, which the run goes on through.
    bool IsRefillState(Group* group, uint8 state) const;

    /// Whether `group` holds a driven run that is completing or has ended (`run.end` latched).
    bool IsRunEnding(ObjectGuid group) const;

    /// The bot the party's march follows in `bot`'s run: the run's puller (the
    /// party's tank). nullptr when `bot` is not in a driven run, when it *is* the
    /// puller (it follows nobody - it is the one that walks), or when the party
    /// has no tank at all.
    Player* GetMarchAnchor(Player* bot);

    /// Whether `bot` is the puller of the run it is in.
    bool IsMarchAnchor(Player* bot);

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
    /// Whether \a bot, any member of a dungeon run on the run's map, may move to (\a x, \a y, \a z): no
    /// un-engaged hostile's aggro radius (`Creature::GetAttackDistance` + `BOT_DUNGEON_CLEAR_SPOT_MARGIN` + \a extraYd,
    /// in its line of sight) reaches the point. A refusal writes a `Group.pull.move_refused` row naming the member's
    /// role and the move's \a kind, throttled per member (\a log false: a candidate test, no row). True for a bot
    /// outside a run.
    bool MemberMoveAllowed(Player* bot, float x, float y, float z, char const* kind, float extraYd = 0.0f, bool log = true);
    /// The test `MemberMoveAllowed` makes, with no row, handing back the un-engaged hostile with the smallest
    /// margin (\a outNearest, nullptr when none is near; \a outMargin its 2D distance minus its aggro radius plus
    /// `BOT_DUNGEON_CLEAR_SPOT_MARGIN`, negative = it reaches the point). True for a bot outside a run.
    bool MemberSpotClear(Player* bot, float x, float y, float z, Creature*& outNearest, float& outMargin);
    /// Whether one of the places at melee reach round \a target that a melee \a bot takes (`BotAI::MeleeGatePick`) is clear by
    /// `MemberSpotClear`: with none it stands out, and an order to strike \a target cannot be carried out.
    bool MeleeSpotOpen(Player* bot, Unit const* target);
    /// The un-engaged encounter boss whose aggro radius (`Creature::GetAttackDistance` + `BOT_DUNGEON_CLEAR_SPOT_MARGIN`)
    /// the walk along \a points (a member's chase spline) enters, with the first point inside it, or null. Only for a member
    /// of a dungeon run on the run's map; a boss pulls the whole encounter, so its radius is kept whatever the sight. The
    /// walk's own \a target is not counted.
    Creature* PathEntersUnengagedBoss(Player* bot, std::vector<G3D::Vector3> const& points, float& outX, float& outY, float& outZ,
        float& outMargin, Unit const* target = nullptr);
    /// The same test for any \a mover (a bot, its pet or guardian) whose owner is a bot, without the run check.
    Creature* WalkEntersUnengagedBoss(Unit* mover, std::vector<G3D::Vector3> const& points, float& outX, float& outY, float& outZ,
        float& outMargin, Unit const* target = nullptr) const;
    /// Whether a bot's pet or guardian \a pet in a dungeon run may attack \a target: not an encounter boss that is not
    /// fighting (the tank opens on it), and not along a walk that enters an un-engaged encounter boss's aggro radius
    /// (`AggroRadius` + `BOT_DUNGEON_CLEAR_SPOT_MARGIN`). A refusal writes a throttled `Group.pull.pet_refused` row.
    bool PetMoveAllowed(Unit* pet, Unit* target);
    /// The sight pull's point for \a member, a non-tank member of a run whose tank is pulling a target out of
    /// an encounter boss's aggro radius by line of sight (`TankSightPull`, phase moving, asked for by the tank within the
    /// last `BOT_DUNGEON_SIGHT_SEEN_MS`). The point is out of the target's sight (or beyond its spell range) and clear of
    /// every un-engaged aggro radius. False when no sight pull is on.
    bool SightPullSpot(Player* member, float& x, float& y, float& z);
    /// Only the tank opens: false when \a bot is a non-tank member of a dungeon run on the run's map, the
    /// run's tank is alive on that map, and \a target is a hostile creature that is not already fighting the party
    /// (`FightsParty`). A refusal writes a `Group.pull.open_refused` row naming the role and \a kind (assist, engage,
    /// rotation, pet), throttled per member. True everywhere else.
    bool OpenAllowed(Player* bot, Unit* target, char const* kind);
    /// Only the tank opens, for an area spell: false when \a bot is a non-tank member of a dungeon run on the
    /// run's map with its tank alive and a hostile creature that is not already fighting the party and not in the
    /// committed pack stands within \a radius (plus its combat reach and \a margin) of (\a x,
    /// \a y, \a z): the spell would open on it. A refusal writes the throttled `Group.pull.open_refused` row (\a kind,
    /// \a spellId) unless \a log is false.
    /// When \a caster is given, a creature the spell's own area target selection would drop (`AreaSelects`) or its cone cannot reach
    /// (`BotAreaReach::ConeReaches`) is not counted. \a walkYd: how far the area may move with its caster. A melee member of a party
    /// stays at its victim and by the tank while its area moves, so a creature only the walk brings into the area counts when the
    /// area round either reaches it.
    /// A member with an area spell also leaves alone, for a time, a heavy hitter on the tank that the tank has not struck.
    bool AreaOpenAllowed(Player* bot, float x, float y, float z, float radius, char const* kind, uint32 spellId, bool log = true,
        Unit* caster = nullptr, Unit* explicitTarget = nullptr, float margin = BotAreaReach::LASTING_MARGIN_YD, float walkYd = 0.0f);
    /// Whether \a healer keeps the heal \a spell on \a on back for the tank's first strike (`BotStandOpener::HealWaits`): the
    /// heal reaches the tank of a keystone, itself or by the healer's beacon.
    bool HealWaitsForTank(Player* healer, Player* on, SpellInfo const* spell);
    /// Whether \a bot may attack \a target with a worn proc that strikes round whatever it strikes (`bot_spell_strike_area` rows whose
    /// spell is the aura itself): false while the strike would reach a creature nobody has pulled, `BotAreaReach::PROC_HOLD_MS` at most
    /// (one that stands is let go, else the member never attacks), `BotAreaReach::PATROL_HOLD_MS` for a patrol that walks by. \a strikes: the attack deals damage. The tank is held only
    /// for an attack from afar (`BotAreaReach::HoldsTank`).
    bool ProcOpenAllowed(Player* bot, Unit* target, bool strikes = true);
    /// Whether a patrol nobody fights walks within \a radius of the place in the next \a sec seconds (`BotPatrolOrders::ComesBy`).
    bool PatrolComesBy(Player* bot, float x, float y, float z, float radius, float sec);
    /// Whether an area strike of \a bot, no tank, sets off no worn proc round a struck creature that a patrol nobody fights walks by: the proc
    /// strikes round every creature the area strikes, not only round the one the spell is cast at.
    bool AreaProcsSpare(Player* bot, Unit const* centre, float radius, float lookSec);
    /// Whether the strikes \a bot's worn procs set off round \a target reach no creature nobody has pulled.
    bool ProcSpares(Player* bot, Unit const* target);
    /// The largest radius of a worn proc's strike round its target among the members of \a member's party on its map; 0 without one.
    static float WornProcYd(Player const* member);
    /// The radius in which the healing area \a healer lays on the ground also strikes enemies, 0 for none: Healing Rain with Acid Rain 378443.
    static float HealingAreaStrikeYd(Player const* healer);
    /// Whether \a spell's enemy areas all strike in the tick it is cast (instant, no projectile, area trigger, periodic trigger or script
    /// that takes their targets): `BotAreaReach::MarginYd`.
    static bool AreaStrikesAtOnce(SpellInfo const* spell);
    /// The largest radius of \a spell's area effects that select enemies (0 when it has none) for
    /// \a caster; \a casterCentered: that area is centred on the caster rather than on its target.
    static float EnemyAreaRadius(SpellInfo const* spell, WorldObject* caster, bool& casterCentered);
    /// `bot_spell_strike_area`: the area strike a spell's script casts round the caster, which no effect of the spell names. Read once at boot.
    static void LoadStrikeAreas();
    /// Whether one of \a spell's enemy area effects (its own or one level of trigger, as `EnemyAreaRadius`) selects
    /// \a candidate once the spell's scripts have filtered the area's targets: Dark Harvest keeps only the enemies afflicted
    /// by the caster's damaging periodic effects, so an undotted creature in its radius is never hit. True when no
    /// script filters the area.
    static bool AreaSelects(Unit* caster, SpellInfo const* spell, Unit* explicitTarget, Unit* candidate);
    /// False when \a pet is the pet (or guardian) of a bot in a dungeon run and \a spell, an area spell that
    /// selects enemies (its own or a periodic trigger's), would reach a creature `AreaOpenAllowed` refuses (kind
    /// `pet_area`), centred on the pet or on \a target. `PetAI::UpdateAI` skips the autocast for that tick and stops a
    /// channel of it; the pet's saved autocast state is never changed. True everywhere else.
    bool PetAreaAllowed(Unit* pet, SpellInfo const* spell, Unit const* target);
    /// \a caster (a bot member or a member's pet, guardian or totem) is about to put \a victim in combat with
    /// \a spell (`Spell::PreprocessSpellLaunch`, before `SetInCombatWith`): when \a victim is a non-critter
    /// creature neither in the pull's committed pack nor fighting the party, one throttled `Group.pull.area_hit` row
    /// (spell, area, caster, pet, target entry and spawn id) - once per creature per run.
    void NoteOpenHit(WorldObject* caster, Unit* victim, SpellInfo const* spell, uint32 missCondition);
    /// \a target fights \a group: its victim is a member or a member's pet or guardian, a member or a
    /// member's pet carries threat on it, it is attacking a member, or it is in combat with a member or a member's pet
    /// (a passive add with a combat reference and no victim or threat). A summon also fights the party when its
    /// summoner, a creature other than itself, fights it by those tests (one level, no recursion).
    static bool FightsParty(Unit const* target, Group const* group);
    /// Whether \a creature answers the fight it is in (`BotAssistRules::AnswersFight`).
    static bool AnswersFight(Creature const* creature);
    /// \a bot is a member of a dungeon run on the run's map (the movement and opener gates apply).
    bool InRunOnMap(Player const* bot) const;
    /// The creature the run of \a member is heading for out of combat - the head of the pack it picked, alive
    /// and not fighting - for the follow stop's sight test; nullptr when none is known (no run, no pack, a fight on).
    Creature* FollowNextTarget(Player* member) const;
    /// The rotation gate `pull_gather`: 1 while the tank of `bot`'s run pulls a chained gather (drawing the chain's creatures
    /// or bringing them back to the members' wait point), 2 while it stands there for the pack to close on it or waits before a
    /// jailer's leg (`BotPullJail`), 0 otherwise.
    /// Every member of the run reads it (the healer plans its stand heals on it).
    uint32 PullGatherPhase(Player* bot) const;
    /// The rotation gate `stand_ms`: the milliseconds since the stand of `bot`'s run's chained gather with a guide stand
    /// began (the puller reached it; at least 1), while that chain still gathers or fights; 0 otherwise. Every member reads
    /// it: the rotations hold their major cooldowns while the gather is drawn and spend them from the stand's start.
    uint32 PullStandMs(Player* bot) const;
    /// Whether \a bot, a damage dealer, keeps its strikes back while its tank draws a chained gather out of its company: the tank holds the
    /// creatures by a blow or two, and a cast on the way costs the member the way.
    bool KeepsUpWithDraw(Player* bot) const;
    /// The same for the party's healer: it goes with the draw and heals from the walk, with no creature of its own to strike and no cast that
    /// stands for a member in good health.
    bool HealerKeepsUpWithDraw(Player* bot) const;

    /// One entry per live run, for `.bots dungeon status`.
    struct RunStatus
    {
        ObjectGuid Group;
        uint32 MapId = 0;
        uint32 DungeonId = 0;
        std::string Puller;
        /// The pack the run is on, "<name> (entry N, K alive)", or empty.
        std::string Pack;
        uint32 Members = 0;
        uint32 Pulls = 0;
        uint32 Kills = 0;
        uint32 Deaths = 0;
        /// The compiled dungeon guide the run follows, or empty (a map with no
        /// guide runs the proximity pack finder). `GuideStep` is the step the
        /// party is on ("step 7: kill 'Electrocutioner 6000' (entry 6235) at
        /// (-551.3, 509.5), floor 2").
        std::string Guide;
        std::string GuideStep;
        /// The tactic line each member was last handed, "Bot (role): tip".
        std::vector<std::string> Tips;
        /// The run holds the pull on purpose, bounded: the healers' `ready` hold (`BotPrepOrders::HealersHold`).
        bool Holding = false;
    };
    std::vector<RunStatus> GetRuns() const;
    /// Sets `Run::GatherMax` on the run of \a group (world thread). False without such a run.
    bool SetGatherMax(ObjectGuid group, uint32 maxCreatures);
    /// Sets `Run::CarryAllowed` on the run of \a group and reads its route again (world thread; before the run's first pull).
    /// False without such a run.
    bool SetCarry(ObjectGuid group, bool allowed);

    /// The fightable creatures already attacking \a bot - the reference's
    /// `fightable_attackers_count()`, counted with the very predicate the pull
    /// density gate's `Engaged` uses (`IsFightableHostile`, which stays
    /// file-local). \a maxDistanceYards bounds it to attackers within that many
    /// yards of the bot (or in melee range); a value <= 0 counts every attacker.
    /// Public for the group stuck watchdog: the classifier asks
    /// whether the tank's combat is a real fight or a false one, and the bounded
    /// count is its "within the party's reach" progress test.
    uint32 CountFightableAttackers(Player* bot, float maxDistanceYards) const;

    /// Load `world.instance_event_summoned` (map, entry, source_script): the bosses
    /// a run's full clear excludes, because the instance script summons them and no
    /// static spawn places them. Called once at world init (`BotMgr::Initialize`,
    /// beside the guide routes, for the same reason - the table is a fact about
    /// instance maps, not about a run), public for that call.
    void LoadEventSummoned();
    /// World thread, at startup: the creature spawns by map, which otherwise the first stalled run's map update builds.
    static void BuildMapSpawnIndex();

    /// Load `world.bot_instance_entry_quest` (map, quest, questgiver entry): the quests a bot takes from a creature
    /// standing at an instance's entrance while the run's party gathers for its first pull. Called once at world
    /// init beside `LoadEventSummoned`.
    void LoadEntryQuests();

    /// A staged group that starts past the instance's earlier bosses (a stage block's `cleared`) has not walked past the
    /// entrance's quest givers: while \a member stands at the entrance, it takes and turns in each instance-entry quest
    /// of its map from the giver within reach, through the core's quest calls (no walk). Returns the quests rewarded
    /// now; \a missed names each quest left unrewarded and why.
    uint32 TakeEntryQuestsAtEntrance(Player* member, std::string& missed) const;

    /// A party sent to a dungeon the way players go there, with no finder: the leader \a leader sets the group's
    /// difficulty through the client's own handler (CMSG_SET_DUNGEON_DIFFICULTY / CMSG_SET_RAID_DIFFICULTY), the group
    /// is registered as a staged run on \a instanceMap with travel (`BotLfgMgr::RegisterStagedGroup`), and each member
    /// then travels to the map's entrance and walks in (`UpdateWalkIn`). False with \a reply naming why when the
    /// leader leads no group, the group is a finder group, the router knows no entrance into the map or the handler
    /// left another difficulty. World thread only.
    bool StartWalkIn(Player* leader, uint32 instanceMap, uint8 difficulty, std::string& reply);

    /// The walk-in of a member of a `travel` group not yet on its instance map: the routed trip to the entrance
    /// (`BotQuestMgr::TravelToMap`), held within WALKIN_GATHER_YD of the entrance until every living member stands
    /// there too or is inside (at most WALKIN_GATHER_MAX_MS). True when it owns the bot's tick.
    bool UpdateWalkIn(Player* bot);

    using DungeonBoon = BotDungeonBoon;

    /// (Re)load `characters.bot_dungeon_boon` with the dungeon gates (`BotGateOrders::LoadTable`) and the pull chains; at world
    /// init and by `.bots navlinks reload`. Swapped whole.
    void LoadDungeonBoons(bool reload = false);
    std::vector<DungeonBoon> CopyDungeonBoons(uint32 mapId) const;
    /// (Re)load `characters.bot_dungeon_pull_chain` with the boons: the spawns each chained pull of a map gathers.
    void LoadPullChains(bool reload = false);
    /// (Re)load `characters.bot_dungeon_route_pull`: the pull routes by map and difficulty (with the pull chains).
    void LoadRoutes(bool reload = false);
    /// (Re)load `characters.bot_dungeon_corridor` and `bot_dungeon_avoid`.
    void LoadCorridors(bool reload = false);
    /// The corridor of a route, null when it has none.
    std::shared_ptr<BotCorridorRules::Corridor const> CorridorOf(uint32 mapId, uint32 route);
    /// A chained gather's stand (`bot_dungeon_chain_stand`, the guide's `stand chain` lines).
    using ChainStandKind = BotPullChain::StandKind;
    using ChainStand = BotPullChain::Stand;
    /// (Re)load `characters.bot_dungeon_chain_stand` (with the pull chains).
    void LoadChainStands(bool reload = false);
    /// The stand line of \a chain on \a mapId; a `None` kind when the guide gives none.
    ChainStand ChainStandOf(uint32 mapId, uint32 chain) const;
    /// The spawns of \a chain on \a mapId in the guide's order (`bot_dungeon_pull_chain`); empty when none.
    std::vector<uint64> PullChainSpawns(uint32 mapId, uint32 chain) const;
    /// The pull chain \a spawnId is on in \a mapId for a run on the route of id \a route (0: none).
    uint32 PullChainOf(uint32 mapId, uint32 route, uint64 spawnId) const;

    /// A staged group placed at a boss's pull point (a stage group's `cleared`, `BotStageMgr::ClearPathTrash`): the
    /// group's run in \a instanceId starts its guide at \a order with the order's `path` walked up to waypoint
    /// \a pathIdx, applied once on the run's next tick (`ApplyStagedGuideStart`).
    void SetStagedGuideStart(ObjectGuid group, uint32 instanceId, uint32 order, uint32 pathIdx);
    /// The pull route of id \a route of \a mapId at \a difficulty (null: none).
    std::shared_ptr<BotDungeonRoute::Route const> RouteOf(uint32 mapId, uint32 difficulty, uint32 route) const;
    /// The spawn ids of every pull of that route that precedes the guide kill \a bossEntry.
    std::vector<uint64> RoutePullSpawnsOfBoss(uint32 mapId, uint32 difficulty, uint32 route, uint32 bossEntry);

    /// The next boss of \a bot's guided run (the cooldown reserve, `boss_reserve`): true when a later or current kill
    /// step names an encounter boss that is not defeated, with its distance from \a bot (2D, yards; a step on another
    /// map or without a point reads as 0, the nearest). False when \a bot holds no guided run or every boss is done.
    bool NextBossOf(Player* bot, float& distanceYd, uint32& bossEntry) const;

private:
    BotDungeonMgr() = default;
    ~BotDungeonMgr() = default;

    /// One member's walk-in bookkeeping (`UpdateWalkIn`): when it first held at the entrance for the party, when its
    /// trip last failed (retried after WALKIN_RETRY_MS) and whether the hold was logged.
    struct WalkInState { uint32 GatherSinceMs = 0; uint32 FailMs = 0; bool GatherLogged = false; bool GatherDone = false; bool StartLogged = false; };
    mutable std::mutex _walkInMutex;                     // guards _walkIn
    std::map<ObjectGuid, WalkInState> _walkIn;          // bot-state: teardown BotDungeonMgr::StopBot

    using Run = BotDungeonRun;

    /// The party's tank in `bot`'s run: the finder's role for this run, else the
    /// specialization's (`BotLfgMgr::IsPartyTank`). nullptr when `bot` is not in a
    /// driven run, or when the party has no tank at all - which is why a party
    /// with no tank advances nowhere, and says so.
    Player* ResolvePuller(Player* bot);

    /// Keep the run's map/dungeon/puller and its members up to date, count the
    /// deaths the party took, and log the run's start line once.
    void SyncRun(BotInstanceController& controller, Player* bot, Run& run, uint32 now);

    /// The pack's own book: the "cleared the pack, moving to the next" line and
    /// the loot window that then ends the pack - plus the run's *kill book*
    ///, which is credited whatever pack is open.
    void UpdatePack(Player* bot, Run& run, uint32 now);

    /// Observe what the party is fighting into the run's kill book: every fightable creature of the instance within
    /// `Bot.Dungeon.KillBookRadius` of the run's march anchor is recorded once, by
    /// guid, with the entry and name it was first seen with. Throttled per run.
    void ScanKillBook(Player* bot, Run& run, uint32 now);

    /// Credit the book's dead creatures: `run.Kills`, the `killed '<name>'` line,
    /// the guide's own `GuideKilled` entry, and the loot list. This *is* the kill
    /// book - the committed pack is credited like anything else in the
    /// book, and the assist's own pickups with it.
    void CreditKillBook(Player* bot, Run& run);

    /// The party's own "everyone loots" over the book's credited corpses
    /// (`BotLootMgr::LootCreature`), throttled per run. A corpse the *assist's*
    /// fight left behind is looted like a pulled pack's, which is what makes the
    /// book's credit → loot → leave cover the last kill whatever killed it.
    void LootKillBook(Player* bot, Run& run, uint32 now);

    /// The finder's own completion signal: the `LFG_STATE_FINISHED_DUNGEON` every
    /// member is flipped to on the tick of the final encounter's killing blow. No
    /// longer the trigger of the ending phase (that is `FullClear`) - it is the
    /// fallback for a map whose instance script has no boss list, and the clock for
    /// `Bot.Dungeon.CompletionGraceSeconds`.
    bool IsRunFinished(Player* bot) const;

    /// Whether the run's dungeon is a *full clear*: every
    /// boss encounter the map's instance script knows is DONE, minus the ones the
    /// script summons - the map's `world.instance_event_summoned` rows, bosses
    /// whose creature no static spawn places and which a clientless party can never
    /// trigger. \a outDone, \a outTotal and \a outExcluded carry the numbers the
    /// decision was made on, for the log. False when the map's script has no boss
    /// list at all (the run cannot decide) and false while any required encounter
    /// is unfinished.
    bool FullClear(Player* bot, uint32& outDone, uint32& outTotal, uint32& outExcluded) const;

    /// The run's completion decision: a full clear minus
    /// the script's event-summoned bosses starts the ending phase. The finder's own
    /// completion is the fallback (a map with no boss list) and the clock for the
    /// grace that bounds a full clear that never comes, so a boss the party cannot
    /// reach cannot hold the instance for ever either.
    void UpdateCompletion(BotInstanceController& controller, Player* bot, Run& run, uint32 now);

    /// One event-summoned boss of a map: the creature entry and the source that
    /// summons it (a script path and class, a `smart_scripts` row, or the reason
    /// the boss cannot be reached at all) - the provenance that makes the row
    /// checkable, the way every `local_sql_fixes` row carries its own.
    struct EventSummonedBoss
    {
        uint32 Entry = 0;
        std::string Source;
    };

    /// The event-summoned bosses of `mapId`, empty for a map with none.
    std::vector<EventSummonedBoss> const& EventSummoned(uint32 mapId) const;

    /// ... and their one-line rendering, for the completion lines: the map's own
    /// set, named, or the fact that the map has no row at all.
    std::string EventSummonedText(uint32 mapId) const;

    /// Start the ending phase: the run stops advancing but keeps its book alive, so
    /// the kill that completed the dungeon is still credited, logged and looted
    /// before the party leaves. \a reason is the completion's own words - it is
    /// what the summary and the finder departure carry.
    void EnterEnding(Player* bot, Run& run, uint32 now, std::string const& reason, char const* endedBy = "finished");

    /// The ending phase's own tick: hold while the last pack's loot window is
    /// open, then have every member leave the finder group and be returned out of
    /// the instance. The departure is started once - by whichever member ticks
    /// first after the wait is over.
    void UpdateEnding(Player* bot, Run& run, uint32 now);

    /// Whether `member` is still *in* `run`: on its map and in the finder's dungeon
    /// state, or - while the run is ending - in the finished state the core flips
    /// it to the moment the dungeon is completed. This is the question `LeaveRun`
    /// and `Update` close a run on.
    bool MemberStillInRun(Player* member, Run const& run) const;

    using PullDensity = BotPullDensity;

    /// The tankless bound. An all-bot run in which no member of the group
    /// is the party's tank (`BotLfgMgr::IsPartyTank`) for `BOT_DUNGEON_TANKLESS_SECONDS`
    /// ends through the run's own departure (`BotLfgMgr::QueueLeaveDungeonRun`): it can
    /// never pull (`ResolvePuller`), and the bots are free to queue again.
    /// @return true when the run was left (`run` must not be touched again).
    bool UpdateTankless(Player* bot, Run& run, uint32 now);

    // --- the compiled dungeon guide (guide slice) ---------

    /// Resolve the run's compiled dungeon guide, once, and say what it is: the
    /// guide keyed to the instance map the party is standing on
    /// (`BotGuideMgr::GetDungeonRoute`). Sets `GuideResolved` whatever the
    /// answer, so a map with no guide is asked about once and then keeps the
    /// proximity pack finder.
    void ResolveGuide(Player* bot, Run& run);
    /// Moves `run.Walk.GuideOrder` up to the highest kill order whose boss is DONE with every earlier boss order DONE
    /// too, so a party entering an instance whose first bosses are done (a staged clear, a lock) does not walk back
    /// to the trash steps before them. Runs when the instance's DONE-boss count changes.
    void SeedGuideFromBosses(Player* bot, Run& run);
    /// The staged guide start `SetStagedGuideStart` holds for \a run's group and instance, once the guide resolved.
    void ApplyStagedGuideStart(Player* bot, Run& run);

    /// The run's guide goes back to \a order, which it gave up (\a why).
    void ReturnToGuideOrder(Player* bot, Run& run, uint32 order, char const* why);

    /// The step the guide says the party is on: the first step at or after
    /// `run.Walk.GuideOrder` that the run can *act on* - a row with a world
    /// coordinate, or a `kill` row. The guide's own quest interactions
    /// (`talk`/`accept`/`turnin`) and its tactic lines (`tip`) are not steps of
    /// the march and are never returned, whatever else they carry: a `talk` row
    /// names a friendly NPC and has no point, so acting on it walks nowhere and
    /// pulls nothing. Within one order a pointed row beats a
    /// target-only `kill`, and a `kill` that names its creature entry beats one
    /// that does not (the run can observe the former finishing).
    BotGuideStep const* CurrentGuideStep(Run const& run) const;
    /// `CurrentGuideStep` with the orders the run is done with stepped over first (done, outside the instance, out of reach,
    /// given up on), the step announced and its clocks started. Null when none is left, or after 8 steps in one tick.
    BotGuideStep const* OpenGuideStep(Player* bot, Run& run, uint32 now);

    /// Walk the puller (and so the party behind it) to the current step's
    /// compiled world point. Returns true while the bot still has to walk, in
    /// which case the tick's pull is skipped.
    bool WalkToGuideStep(Player* bot, Run& run, BotGuideStep const& step, uint32 now, bool movementOverridden);

    using BoonTarget = BotDungeonBoonTarget;
    /// The boon of \a step the controller decided the party uses before its next pull (`BotBoonOrders`): true with
    /// \a boon naming the spawn and whether the puller \a bot stands by it.
    bool BoonOf(Player* bot, Run& run, BotGuideStep const& step, uint32 now, BoonTarget& out);
    /// One tick of the puller's walk to a boon: it marches the party to the spawn (nav links, near-mouth approach) and
    /// holds by it while the controller's boon order is carried out.
    bool BoonWalk(Player* bot, Run& run, BoonTarget const& boon, uint32 now, bool movementOverridden);

    /// The step's point is on this instance map and the puller is still beyond
    /// its arrive radius - the walk `WalkToGuideStep` would make this tick
    /// (what the walk's clear-the-way pick is asked for).
    bool GuideStepAhead(Player* bot, Run const& run, BotGuideStep const& step) const;

    /// \a step, or - for a kill order whose named creature has no live fightable spawn within
    /// `Bot.Dungeon.PullRange` of the guide's point while one stands elsewhere on the instance map - the
    /// order's row moved onto the spawn nearest that point (`Run::KillAnchor`, one `Guide.step.anchored` row
    /// per order and spawn). A named creature with no fightable spawn at all (a friendly creature of the boss's
    /// name) is stood in for by the fightable spawn the instance script maps to the same boss, the anchor's
    /// `NpcId` being that spawn's entry. The walk, its clear-the-way pick and the guide target search use it.
    BotGuideStep const& SpawnAnchoredStep(Player* bot, Run& run, BotGuideStep const& step);
    BotGuideStep const& SpawnAnchoredStep(Player* bot, Run& run, BotGuideStep&& step) = delete;

    /// The height of the step's point - the floor sBotGuideMgr->ResolveCoordinate resolves at (WorldX,
    /// WorldY) on the instance map the bot stands on (cached per step in the run). False (\a z the terrain's top, the
    /// walk's old target) when the bot is not on the step's map or the coordinate does not resolve: the step is then
    /// judged in 2D.
    bool GuideStepZ(Player* bot, Run const& run, BotGuideStep const& step, float& z) const;

    /// The row the guide walk heads for on \a step - the order's next `path` waypoint
    /// (`BotGuideRoute::PathAt`) not yet reached or skipped, else \a step itself.
    BotGuideStep const& GuideWalkTarget(Run const& run, BotGuideStep const& step) const;
    BotGuideStep const& GuideWalkTarget(Run const& run, BotGuideStep&& step) const = delete;
    /// Move the waypoint cursor onto \a step's order (a new order starts at its first waypoint) and past
    /// the waypoints the walk is done with: reached (`Travel.steer.path_waypoint`), or skipped
    /// (`Travel.steer.path_waypoint_skipped`: `other_map`; `passed` - the puller stands in reach of a later waypoint or
    /// of the step's point; `no_progress` for half the walk timeout).
    void AdvanceGuidePath(Player* bot, Run& run, BotGuideStep const& step, uint32 now, uint32 walkTimeoutMs);
    /// The un-engaged hostile the walk clear would pull from guide waypoint \a point (within `Bot.Dungeon.WalkClearRange`
    /// of it and in sight of a party standing there), or null.
    Creature* WaypointWalkClearTrash(Player* bot, Run& run, BotGuideStep const& point, float range);
    /// The `Travel.steer.path_waypoint[_skipped]` row of waypoint \a idx of \a step's order.
    void GuidePathRow(Player* bot, Run const& run, BotGuideStep const& point, uint32 idx, uint32 count, uint32 now,
        char const* skipReason) const;

    // --- the instance-route fallback ----------------

    /// Whether the instance-route fallback is on (`Bot.Dungeon.Route.Enabled`,
    /// default 1). The control arm turns it off, which reproduces the pre-route
    /// hold exactly.
    static bool RouteFallbackEnabled();

    /// The route fallback itself, called where a run would otherwise hold: the
    /// compiled guide has no actionable order (`CurrentGuideStep` is null - the
    /// guide is exhausted, or the map has none) and `PickNextPack` found nothing
    /// within `Bot.Dungeon.PullRange`. Picks the next anchor - the next
    /// unconsumed `bot_instance_route` row, else the map-wide nearest live,
    /// attackable instance spawn (an unfinished instance encounter first) - and
    /// walks the puller to it with the same point-move and `Map::GetHeight`
    /// mechanics `WalkToGuideStep` uses. Returns true when the tick was consumed
    /// (walking, arrived, held for the party, or a stuck anchor given up on);
    /// false only when there is no anchor at all, which is when the caller's old
    /// "holds the run" line runs. \a leftRun is set when the tick's hold was the
    /// human leash *leaving* the run (`BotPrepOrders::Decision::Left`), so the caller
    /// stops before it reads the run again - exactly what the guided path's own
    /// `Left` return does.
    bool AdvanceRoute(BotInstanceController& controller, Player* bot, Run& run, uint32 now, bool movementOverridden, bool& leftRun);
    /// The `lead.drive route_row_done` row of a route row the leader consumed or arrived at.
    void RouteRowDone(Player* bot, Run const& run, BotInstanceRoutePoint const& row, float radius, char const* how);
    /// Why a raid finder wing instance does not walk an instance-route row (the map entrance row, a row leading to a
    /// boss whose encounter this instance holds out of reach), nullptr for a row it walks.
    char const* RouteRowOutsideWing(Player* bot, BotInstanceRoutePoint const& row) const;

    /// Announce \a step to the party: hand every tactic line of its order to the
    /// members holding the role it is addressed to - the line is logged *as that
    /// bot*, with the mechanic the framework implements for it named when there
    /// is one (a front arc, a spread, a ground effect) - and kept in
    /// `run.Walk.MemberTips` so the run's state says what each role was told. With
    /// `Bot.Dungeon.GuideChat` on, the step's own guide line is said to the party
    /// by \a voice (the puller, i.e. the tank) and each tactic line by the first
    /// member holding its role, so a human in the group is guided through the
    /// instance in chat. Called once per step order.
    void AnnounceGuideStep(Run& run, BotGuideStep const& step, Player* voice);

    /// Say one guide line to \a group's chat as \a speaker (party, or raid in a
    /// raid group), and log it - the headless stacks have no chat frame to read
    /// it from. \a role is the tactic's own role tag, empty for a step's line.
    void GuideChat(Run const& run, Group* group, Player* speaker, BotGuideStep const& step, std::string const& role, std::string const& text);

    /// Advance `run.Walk.GuideOrder` to the next order that carries a row the run can
    /// act on (a point to walk to, or a `kill`), say so, and name the rows of the
    /// orders the cursor steps over that the run can never satisfy (the guide's
    /// own `talk`/`accept`/`turnin` interactions - it does not take the guide's
    /// quests), so a skipped guide block is visible in the log.
    void AdvanceGuide(Player* bot, Run& run);

    /// One line naming a guide row the run can never satisfy (`talk`, `accept`,
    /// `turnin`) and is therefore skipping as done, rather than waiting on it.
    void LogSkippedGuideRow(Player* bot, Run const& run, BotGuideStep const& step) const;

    /// Whether a guide row's own point lies inside the instance
    /// the run stands in. A row that does not is *not* walked to and does not
    /// become what the party marches to - the run names it and moves on, exactly
    /// like the un-satisfiable rows above.
    ///
    /// Two facts of the row are used, each cheap: the map the compiler filed it
    /// under (`instance_map`, which must be the map the run is on - the guide is
    /// keyed by instance map, so a mismatch is a row from another map's body), and
    /// its distance from the run's own entrance, bounded by
    /// `Bot.Dungeon.GuideStepMaxDistanceYards`. The distance is a squared compare
    /// against an already-captured point (`Run::EntranceX/Y`, the first position
    /// this party was seen at on this map - where the finder put it in, and where
    /// a wipe re-forms); no pathfinder, no `GetHeight`, no DB2 lookup, so it
    /// cannot be confused by an instance whose navmesh is incomplete (Wailing
    /// Caverns' is).
    ///
    /// \a outYards is the measured distance, for the log line.
    bool GuideStepInsideInstance(Run const& run, BotGuideStep const& step, float& outYards) const;

    /// One line naming the step, its target and the distance that put it outside
    /// the instance - the shape of the skip lines above, so a run's log says what
    /// it refused to do and why.
    void LogOutOfInstanceGuideRow(Player* bot, Run const& run, BotGuideStep const& step, float yards) const;

    /// Whether the current step is finished: a `kill` step whose creature entry
    /// the run has killed, or a step whose outcome the run cannot observe (an
    /// event, a talk, a click) once the party has held its point for
    /// `GUIDE_ARRIVE_HOLD_MS`.
    /// `encounter` is set when the order is linked to a boss of the instance's script and that boss is DONE.
    bool GuideStepDone(Player* bot, Run const& run, BotGuideStep const& step, uint32 now,
        DungeonEncounterEntry const*& encounter) const;
    /// The ending phase says the done row of an order whose boss died in the run's last tick.
    void FinishLinkedGuideSteps(Player* bot, Run& run, uint32 now);
    /// The instance boss a `kill` order with no npc id names by name (nullptr = not linked); `bossIndex`
    /// is its index in the InstanceScript. Read-only, nothing cached.
    /// Whether \a step's order kills only bosses this instance holds out of reach: every kill row's creature that the
    /// instance script maps to a boss (`InstanceScript::GetBossIdOfCreatureEntry`) is not DONE and fails
    /// `CheckRequiredBosses` (a raid finder wing instance's bosses of other wings, a gated boss). \a bossId names one.
    bool GuideOrderEncounterLocked(Player* bot, Run const& run, BotGuideStep const& step, uint32& bossId) const;
    DungeonEncounterEntry const* GuideLinkedEncounter(Player* bot, Run const& run, BotGuideStep const& step,
        InstanceScript*& script, uint32& bossIndex) const;

    /// No un-engaged hostile (alive, aggressive, not in combat, not in `run.Pack`) reaches the point
    /// with its aggro radius plus `BOT_DUNGEON_CLEAR_SPOT_MARGIN` in its line of sight. \a outNearest /
    /// \a outMargin: the creature with the smallest margin (distance minus that radius; negative = reaches).
    /// A patrol's path or a wanderer's area that reaches the point counts too. \a roamFar: looked for up to
    /// `BOT_DUNGEON_ROAM_SEARCH_YARDS` away with \a roamExtraYd more reach (the hold spot, the patrol gate); otherwise
    /// (a member's move) only a roamer now within its reach plus `BOT_DUNGEON_ROAM_NEAR_YD` of the point, a waypoint
    /// patrol only when its walk reaches the point within `BOT_DUNGEON_ROAM_NEAR_MS`, a wanderer's reach being its aggro
    /// radius plus \a extraYd plus the larger of `BOT_DUNGEON_CLEAR_SPOT_MARGIN` and its wander distance. \a exclude:
    /// creatures not counted (the patrol the gate would pull alone).
    bool ClearOfUnengaged(Player* bot, Run const& run, float x, float y, float z, Creature*& outNearest,
        float& outMargin, float extraYd = 0.0f, bool roamFar = false, float roamExtraYd = 0.0f,
        std::vector<ObjectGuid> const* exclude = nullptr) const;
    /// Picks the run's hold spot for the pull opening on \a head (the tank's own point, then its
    /// trail back) and writes the `Group.pull.hold_spot` row.
    void PickHoldSpot(Player* bot, Run& run, Creature* head);
    bool TankHoldsSpotLocked(BotInstanceController& controller, Player* tank, Run& run, Unit* target, bool* gateChase);
    /// Whether at least one melee point round \a target was tested and every one is inside an un-engaged creature's
    /// aggro radius or patrol course; \a outBoss is an encounter boss among the blockers (or null), \a outBlocker the
    /// blocker with the least margin. The points are tested the way the melee gate tests them (ground at melee reach on
    /// 12 bearings, `ClearOfUnengaged`).
    bool MeleePointsRefused(Player* tank, Run const& run, Unit* target, Creature*& outBoss, Creature*& outBlocker) const;
    /// The sight pull's point for \a tank against \a target: clear of every un-engaged aggro radius plus the
    /// party's spread, reached on the navmesh along clear points, and such that the target, walking its own path toward a
    /// victim on it, first has it in line of sight within `BOT_DUNGEON_SIGHT_RANGE_YD` (\a stop) at a point itself clear of
    /// every un-engaged aggro radius plus \a stopSpreadYd (at least `BOT_DUNGEON_SIGHT_SPREAD_YD`). False when none.
    bool PickSightPoint(Player* tank, Run const& run, Unit* target, float& x, float& y, float& z, uint32& tested,
        uint32& candidateCount, uint32& seen, float& walk, G3D::Vector3& stop, float stopSpreadYd) const;
    /// The sight pull's step for \a tank on \a target (called by `TankHoldsSpotLocked`): true while the pull
    /// holds the tank (taunt phase: it stands facing the target; moving phase: it walks to or stands on the point).
    /// Writes `Group.pull.sight_pull` rows (started / arrived / released).
    bool TankSightPull(Player* tank, Run& run, Unit* target, bool inReach);
    /// One `Group.pull.add` row per creature fighting the party that is not in the committed pack.
    void NoteAdds(Player* bot, Run& run, PullDensity const& live);

    // Restarts a guided run's step give-up clocks while a between-fights hold holds it.
    static void KeepGuideClocks(Run& run, uint32 now);
    /// Notes a run announcement ("Table", "Waiting", "Pull", "Wipe") with the instance controller, whose leader posts it
    /// through the chat view (same limits, human gate and `Group.controller.chat` row as an order line).
    void Announce(Run const& run, char const* label, std::string text, uint8 priority, bool latest = false) const;

    /// Stop the puller's own walk where it stands. `WalkToGuideStep` re-issues its
    /// point motion every tick, so a hold that only skips the *next* call would
    /// still let the one in flight finish - and "the party stays at the landing
    /// point" and "not move anymore until the player comes
    /// closer" are both about the walk already running. Never while the
    /// puller is fighting (a fight in progress is never abandoned) and never while
    /// this tick's movement belongs to someone else (a hazard escape).
    void HoldAnchor(Player* bot, bool movementOverridden);

    /// One line naming the landing point and every fightable creature whose own
    /// aggro radius already contains it (diagnostic): with one
    /// of those, "nobody aggros on entry" cannot be achieved by behaviour at all
    /// and the entrance coordinate is what has to change - the log says so rather
    /// than implying the settle covers it.
    void LogEntryPocket(Player* bot, Run const& run) const;

    /// Open on \a target the way the assist does (dismount, attack, take
    /// combat), and walk to it while it is out of melee range.
    void OpenOn(Player* bot, Unit* target, bool movementOverridden);

    /// The nearest still-living member of the current pack to \a bot.
    Creature* NearestAlivePackMember(Player* bot, Run& run) const;

    /// Whether any member of the run's party is fighting a member of its pack.
    bool PartyFightingPack(Player* bot, Run& run) const;

    /// The `Group.run.leave` row of \a bot giving its place in \a run up (`BotInstanceController::LeaveRun`).
    void EmitRunLeave(Player* bot, Run const& run) const;
    /// The run's one `Group.run.end` row, written where the run's departure is started (the ending phase's
    /// end, the wipe policy's or the human leash's stand-down: the kills are final there and the members' `run.leave`
    /// rows follow), or by `EndRun` for a run that closed without one. No-op once written.
    void WriteRunEnd(Run& run, std::string const& why, Player* by);

    /// What a run's summary line and its finder departure carry as the reason it
    /// ended: the ending phase's own words when it has them (a full clear, or the
    /// grace's bound on one), and the generic completion text otherwise.
    static std::string const& EndedReason(Run const& run);

    /// The runs and each bot's place in one live in the per-instance `BotInstanceController`, reached through
    /// `BotRunRef` (the registry, then the controller's recursive mutex, held while the run is used). UpdateBot
    /// holds its run's controller across the per-bot steps, which take the run as `Run&`.
    /// Lock order: controller -> BotCombatMetrics::_mutex -> _guideTablesMutex; nothing that holds the
    /// metrics mutex calls back into this manager (BotCombatMetrics takes IsDrivingRun *before* its lock).
    friend class BotInstanceController;
    friend class BotKeystoneOrders;
    friend class BotBoonOrders;
    friend class BotFloorOrders;
    friend class BotWayOrders;
    friend class BotRouteView;
    friend class BotGateOrders;
    friend class BotHoldOrders;
    friend class BotPassageOrders;
    friend class BotPullerOrders;
    friend class BotPullChainOrders;
    friend class BotCrossOrders;
    friend class BotBossFloorOrders;
    friend class BotCarryOrders;
    friend class BotPullApproachOrders;
    friend class BotPatrolOrders;
    friend class BotGatherCapacity;
    friend class BotForcesOrders;
    friend struct BotTankOrders::GroundStepper;
    friend class BotRecoveryOrders;
    friend class BotAfterTankOrders;
    friend class BotOfferingOrders;
    friend class BotPrepOrders;
    friend class BotPaceOrders;
    friend class BotShelterOrders;
    /// The event-summoned bosses of every map that has rows in
    /// `world.instance_event_summoned` (map id -> the rows). Loaded once, read by
    /// `FullClear`.
    std::map<uint32, std::vector<EventSummonedBoss>> _eventSummoned;
    /// An instance-entry quest: the quest and the creature entry that gives and takes it.
    struct EntryQuest
    {
        uint32 QuestId = 0;
        uint32 GiverEntry = 0;
    };
    /// `world.bot_instance_entry_quest` by map id. Loaded once at world init, read-only after.
    std::map<uint32, std::vector<EntryQuest>> _entryQuests;
    /// The guide boons by map; swapped whole on reload, under `_guideTablesMutex`.
    std::map<uint32, std::vector<DungeonBoon>> _boons;
    /// The chained pulls: spawn id -> chain by (map, route id), and chain -> its spawns in file order by map (a chain id is
    /// one route's); swapped whole on reload, under `_guideTablesMutex`.
    std::map<std::pair<uint32, uint32>, std::map<uint64, uint32>> _pullChainOf;
    std::map<uint32, std::map<uint32, std::vector<uint64>>> _pullChains;
    /// The chained gathers' stands by map and chain; swapped whole on reload, under `_guideTablesMutex`.
    std::map<uint32, std::map<uint32, ChainStand>> _chainStands;
    /// The pull routes by (map, difficulty, route id); swapped whole on reload, under `_guideTablesMutex`.
    BotDungeonRoute::Routes _routes;
    BotCorridorRules::Corridors _corridors;
    /// Guards the guide tables above (swapped on reload, read from map update threads).
    mutable std::recursive_mutex _guideTablesMutex;

    struct StagedGuideStart
    {
        uint32 InstanceId = 0;
        uint32 Order = 0;
        uint32 PathIdx = 0;
    };
    mutable std::mutex _stagedStartMutex;
    std::unordered_map<ObjectGuid, StagedGuideStart> _stagedStarts;   // bot-state: kept _stagedStartMutex group-keyed start hint, taken by the run it was staged for
    std::atomic<bool> _stagedStartsPending{ false };
};

#define sBotDungeonMgr BotDungeonMgr::instance()

#endif // TRINITYCORE_BOT_DUNGEON_MGR_H
