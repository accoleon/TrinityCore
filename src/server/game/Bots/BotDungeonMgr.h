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

#include "BotWayTypes.h"
#include "BotWayBody.h"
#include "BotPullWait.h"
#include "BotPullTypes.h"
#include "BotCarryShut.h"
#include "BotAreaHold.h"
#include "BotThreatPicture.h"
#include "BotCorridorRules.h"
#include "BotDungeonRoute.h"
#include "BotPatrolRules.h"
#include "BotPullDensity.h"
#include "BotPullChain.h"
#include "BotRecoveryRules.h"
#include "BotRunTick.h"
#include "BotTravelMgr.h"
#include "Define.h"
#include "ObjectGuid.h"
#include "Optional.h"
#include <array>
#include <atomic>
#include <deque>
#include <limits>
#include <map>
#include <memory>
#include <mutex>
#include <set>
#include <unordered_map>
#include <string>
#include <string_view>
#include <vector>

namespace G3D { class Vector3; }

class Creature;
class Group;
class Player;
class Unit;
class SpellInfo;
struct BotGuideRoute;
struct BotGuideStep;
struct DungeonEncounterEntry;
class InstanceScript;
struct BotInstanceRoutePoint;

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

    /// One `characters.bot_dungeon_boon` row - an object a member uses for a party aura while the boss's guide step is
    /// current: used while a living member lacks `Aura` (or holds it under `RefreshS` seconds when that is set). A
    /// member that meets the use's spellclick conditions uses it; else a member that knows `FormSpell` casts it first.
    struct DungeonBoon
    {
        uint32 MapId = 0;
        uint32 BossEntry = 0;
        uint8 UseType = 0;          // 1 gameobject, 2 creature
        uint32 Entry = 0;
        uint32 Aura = 0;
        uint32 RefreshS = 0;
        uint32 FormSpell = 0;
    };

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

    /// One dungeon run: the group, the puller, the pack being fought and the
    /// run's own counters. Keyed by the group's guid in its `BotInstanceController`.
    struct Run
    {
        ObjectGuid Group;
        /// The run's own bound on a keystone gather's creatures (0: none), in place of `Bot.Dungeon.GatherMaxCreatures`.
        Optional<uint32> GatherMax;
        /// False: the run carries no route pull into a boss (`.bots dungeon carry`).
        bool CarryAllowed = true;
        uint32 MapId = 0;
        uint32 DungeonId = 0;
        /// The instance the run is in (0 until a member is seen on the run's map), the join key of its
        /// structured-log rows.
        uint32 InstanceId = 0;
        /// The party's puller (its tank, by the finder's role or the
        /// specialization's - `BotLfgMgr::IsPartyTank`).
        ObjectGuid Tank;
        /// The pack the party is on: the living creatures of the cluster the
        /// puller opened on, and which of them are still alive (a death is the
        /// transition, so the kill is logged once).
        std::vector<ObjectGuid> Pack;
        std::map<ObjectGuid, bool> PackAlive;   // bot-state: owner Run
        /// The tank's trail out of combat, newest last, one point every `BOT_DUNGEON_TRAIL_STEP_YD`;
        /// the hold spot's candidates behind the pull point.
        std::deque<std::array<float, 3>> Trail;   // bot-state: owner Run
        uint32 Pulls = 0;
        uint32 Kills = 0;
        uint32 Deaths = 0;
        /// Every member's alive flag at its last observed tick: death is a
        /// transition, and it is observed from whoever is still alive.
        std::map<ObjectGuid, bool> Alive;   // bot-state: owner Run
        /// The *entry settle*: the run has just landed and
        /// waits for its party to arrive and show it is there before the tank
        /// walks or pulls anything. `Entry` is the phase itself (false for good
        /// once it releases); its clocks are `GatherState`'s `Entry*`.
        bool Entry = false;
        uint32 StartedMs = 0;
        /// The wipe latch (the wipe cascade, `WipeState`).
        bool Wipe = false;
        /// The run's own entrance (R5): the position the party was first seen at
        /// on this map, captured once per run. Never the instance script's
        /// `GetEntranceLocation()` - that is a `world_safe_locs` id nothing in this
        /// tree sets (map 34 has no script at all), which is exactly the dead
        /// accessor the reference had to replace with its own `inside_entrance_*`.
        uint32 EntranceMap = 0;
        float EntranceX = 0.0f;
        float EntranceY = 0.0f;
        float EntranceZ = 0.0f;

        // --- the ending phase (the finish half of) ------------
        //
        // The finder *completes* a dungeon by flipping every member to
        // `LFG_STATE_FINISHED_DUNGEON`, and it does so in the same tick as the
        // final encounter's killing blow (`LFGMgr::OnDungeonEncounterDone` ->
        // `FinishDungeon`). Standing the run down on that state - which is what
        // `IsDrivingRun` did - lost the kill that ended the dungeon (never
        // credited, never logged, its corpse never looted) and left the party
        // standing in the instance until the finder janitor tore the claim down.
        // The ending phase is the answer: the run keeps its own book instead, long
        // enough to credit, log and loot the last pack, and then takes every
        // member out of the finder group and out of the instance.
        bool Ending = false;

        // --- the compiled *dungeon* guide of this run's map -------------------------------------------------------
        //
        // A run whose instance map has a compiled dungeon guide (`bot_dungeon_guide`
        // -> `bot_guide_step.instance_map`) is *guide-driven*: the guide's boss
        // order and its `|goto` coordinates (already resolved to world points by
        // the compiler) decide where the puller takes the party, and the current
        // step's role-tagged `|tip` lines go to the members holding that role. A
        // map with no guide keeps the proximity pack finder - that is the control.
        bool Guided = false;
        BotGuideRoute const* Guide = nullptr;

        /// The kill book and the loot pass (BotDungeonMgr.cpp).
        struct KillBookState
        {
            /// The run's *kill book*: what the party actually
            /// killed in this instance, by guid - and not only what the puller
            /// committed to. `CreditKillBook` credits the book, so a boss the *assist*
            /// picked up is counted like one the pull opened on. `BookCounted` is what `run.Kills` has already
            /// credited - a creature that respawns under the party is reaped again but
            /// is still one kill - and `Lootable` is the credited corpses the party has
            /// not looted yet (the loot half of credit → loot → leave, on
            /// the corpses the book saw die rather than on the committed pack alone).
            struct BookEntry
            {
                uint32 Entry = 0;
                std::string Name;
            };
            std::map<ObjectGuid, BookEntry> Book;   // bot-state: owner Run
            std::set<ObjectGuid> BookCounted;   // bot-state: owner Run
            /// The creatures of the book still to be counted, in its order, as found on `UncountedMap` at `UncountedChanges`
            /// (`BotEncounter::CreatureChangesOn`): not read once a creature entered or left the map.
            std::vector<Creature*> Uncounted;
            Map const* UncountedMap = nullptr;
            uint32 UncountedChanges = 0;
            std::set<ObjectGuid> Lootable;   // bot-state: owner Run
            /// When the book last observed the party's surroundings and when the loot
            /// pass last ran (`BOT_DUNGEON_BOOK_SCAN_MS` /
            /// `BOT_DUNGEON_LOOT_INTERVAL_MS`). Both are per *run*, so a five-member
            /// party scans and loots once a second, not five times a tick.
            uint32 BookScanMs = 0;
            uint32 BookCreditTickMs = 0;   // the game time of the world tick the kill book was last credited in
            uint32 LootScanMs = 0;
        };
        KillBookState KillBook;

        /// The world tick each piece of the run's own bookkeeping last ran in (`BotRunTick::Stamp`): the first
        /// member to reach it in a world tick does it for the run (BotDungeonMgr.cpp).
        struct TickStamps
        {
            BotRunTick::Stamp Sync;         // SyncRun
            BotRunTick::Stamp Completion;   // UpdateCompletion
            BotRunTick::Stamp Pack;         // UpdatePack's pack liveness and clear
        };
        TickStamps Tick;

        /// The committed pack's clocks, the pull row's counts and the puller's holds (BotDungeonMgrPuller.cpp).
        struct PullState
        {
            bool PackClearedLogged = false;
            uint32 PackClearedMs = 0;
            /// When the current pack was pulled, for the close-in watchdog.
            uint32 PackStartedMs = 0;
            /// The close-in watchdog's clock. `PackIdleMs` is the time
            /// the party has made no progress on the current pack (reset every tick a member
            /// lost health or died; combat flags are true by construction); `PackLastTickMs` is the last tick that
            /// advanced it (0 after a wipe or the puller's death, so that time is not
            /// counted); `PackEngaged` says a member was ever fought; `PackWalkClear`
            /// says the guided walk's clear-the-way pick chose the pack.
            uint32 PackIdleMs = 0;
            uint32 PackLastTickMs = 0;
            bool PackEngaged = false;
            /// Last tick's health of each pack member: the close-in clock resets only
            /// when one of these drops or a member dies (progress on the pack).
            std::map<ObjectGuid, uint64> PackHealth;   // bot-state: owner Run
            bool PackWalkClear = false;
            /// The pack is a ranged pull (`RangedPullHead`): the tank taunted it from where it stands and holds there; the
            /// pack's idle timeout gives it up.
            bool PackRanged = false;
            /// The controller's walk plan of the pull (`BotPullApproachOrders`): the committed pull asks for it
            /// (`Asked`, the puller holds), the controller plans its legs (`Planned`) and issues the current leg to the
            /// puller as a pull-walk order. Leg 0 opens the pull; on a chained pull each further leg draws one more
            /// creature of the gather. A leg's waypoints keep its walk out of the aggro radius of every creature the pull
            /// does not take.
            enum class WalkPlanState : uint8 { None, Asked, Planned };
            struct WalkLeg
            {
                ObjectGuid Target;
                uint32 Entry = 0;
                uint64 Spawn = 0;
                std::vector<BotPullApproach::WalkPoint> Waypoints;
                bool Replanned = false;     // the leg's way was planned again from where the puller stood
                bool Drawn = false;         // the leg's creature was drawn from range (the puller's taunt)
                std::vector<ObjectGuid> Members;    // the rest of the leg's pack: drawn with it (assistance, a formation)
                bool Deferred = false;      // the leg had no way round while the drawn creatures fought: moved to the end once
                std::vector<ObjectGuid> Struck;     // its casters the puller struck as it passed them, already in the fight
                uint32 DrawFailedMs = 0;    // the puller's last refused draw of the leg's creature
                uint32 DrawRetryMs = 0;     // the next try waits this long after it
                bool StandOwn = false;      // a `Party` stand's own pack: the gather's last legs, never drawn early from range
                bool Promoted = false;      // it stood on the way to another leg's creature and is drawn before it
                bool TakenAlong = false;    // it stood on the way and joined the gather: no pull of the chain's own
                uint32 JoinedMs = 0;        // a gather: when the leg's pack joined the fight (0: not yet)
                bool PastDrawn = false;     // the drawn creatures ahead of the puller closed every way to it: it walks past them
                bool PassesNear = false;    // it passes the creatures the logs leave alone nearer than they do, outside their aggro radius
                bool WalkAsked = false;     // its way leads through a patrol's walk: a later leg off that walk was looked for once
                bool Closed = false;        // creatures that stand close every way to it and the party does not live through them now
                float MarginYd = -1.0f;     // the margin past the aggro radius its way round keeps (negative: the walk's own)
                float ReachYd = 0.0f;       // its way round ends this near the creature, which notices the puller or is taunted from there (0: at it)
            };
            WalkPlanState Walk = WalkPlanState::None;
            uint32 WalkAskedMs = 0;
            uint32 WalkRoundMs = 0;         // the last search over the floor for a way round while the puller holds
            ObjectGuid WalkHead;
            bool WalkChainAllowed = false;  // the commit allows a chained gather (no member was fighting)
            bool WalkGather = false;        // the plan gathers a chained pull (`Chain.ChainGathering` from the plan on)
            bool WalkRegroup = false;       // every creature is drawn: the puller brings the pack to the members' wait point
            uint32 TrailPullMs = 0;         // the last pull on a caster behind the walk to the stand (0: none), failed ones included
            uint32 WalkCollapseMs = 0;      // the puller stands at the wait point for the pack to close on it since then (0: not yet)
            bool WalkCollapseAsked = false; // the projection of the boss beside the closing pack was asked
            uint32 WalkCollapseTurns = 0;   // the puller's turns to face the pack while it closes (`BotPullApproachOrders::Collapse`)
            std::string WalkStopWhy;        // the gather stopped drawing before its last creature (timeout, tank_health, joined; empty: it drew every one)
            ObjectGuid WalkCarryBoss;       // a carry gather: the boss before which its pack is fought
            std::vector<WalkLeg> WalkLegs;   // bot-state: owner Run
            uint32 WalkLegIdx = 0;
            uint64 WalkOrder = 0;           // the open pull-walk order of the current leg (0: none)
            bool WalkTimed = false;         // its way was chosen by where the patrols will be (`BotPatrolOrders::DrawHolds`), not by where they are
            bool WalkTaken = false;         // ... and by `BotPatrolOrders::DrawHolds`, which looks at the patrols on it again itself
            uint32 WalkTimedMs = 0;         // the last look at the patrols the way of a gather's leg meets
            uint32 WalkHoldSinceMs = 0;     // the current leg has had no way round since then (0: it has one)
            BotPullApproach::ClosedFor LeftAloneCloses;     // creatures the logs leave alone close the way to the pull; outlasts the plan
            /// The puller's wait before the leg of a creature that imprisons members (`BotPullJail`).
            struct JailState
            {
                BotPullJail::Wait Wait = BotPullJail::Wait::None;
                ObjectGuid Leg;             // the leg's creature PartyMs is counted for
                ObjectGuid Settled;         // the leg's creature the puller goes on to without a further wait
                ObjectGuid UnderWay;        // the far leg's creature the puller goes on to while a jailer fights
                uint32 TickMs = 0;          // when the wait was last counted
                uint32 PartyMs = 0;
                uint32 PrisonMs = 0;        // stood for the prison at hand
                uint32 HeldMs = 0;          // all waits of the gather: its bound does not count them
                uint32 HazardCheckMs = 0;
                bool HazardMeets = false;
                Position CoverPos;          // where the puller waits out an instance hazard (`Wait::Cover`)
                uint32 HealthSinceMs = 0;   // the wait for the puller's own health under way (`Wait::Health`)
                uint32 HealthMs = 0;        // the gather's ended ones
                uint32 HealerSinceMs = 0;   // the wait for the healer under way (`Wait::Healer`)
                uint32 HealerEndMs = 0;     // when the last one ended (0: none was)
                uint32 HealerMs = 0;        // the gather's ended ones
                ObjectGuid Trail;           // the creature behind that the puller waits for (`Wait::Trail`)
                uint32 TrailSinceMs = 0;
                uint32 TrailEndMs = 0;      // when the last such wait ended (0: none was)
                uint32 TrailMs = 0;         // the gather's ended ones
                uint32 TrailCheckMs = 0;
                ObjectGuid Member;          // the member held away from the party that the puller waits for (`Wait::Member`)
                uint32 MemberSinceMs = 0;
                uint32 MemberMs = 0;        // the gather's waits for one
            };
            JailState Jail;
            /// The caster that stands off from the stand and that the puller interrupts at its feet before it goes there.
            struct FetchState
            {
                uint32 Chain = 0;           // the chain it is asked for
                ObjectGuid Caster;
                uint32 SinceMs = 0;
                uint32 MovedMs = 0;         // the last move sent
                bool Over = false;          // it was interrupted, or the puller goes without it
            };
            FetchState Fetch;
            uint32 WalkLowMs = 0;           // the puller's health is below what ends a draw since then (0: it is not)
            uint32 WalkCheckMs = 0;         // the controller's last check of the current leg's way
            uint32 WalkJoinedMs = 0;        // the last look for creatures no part of the gather that fight along
            std::size_t WalkJoined = 0;     // how many of them the fight was last projected with
            uint32 WalkSecureSinceMs = 0;   // the puller works the drawn creatures it does not hold yet since then (0: it walks)
            uint32 WalkSecureSpentMs = 0;   // the gather's time spent working drawn creatures
            uint32 WalkSecureLeg = 0;       // the leg (index + 1) `WalkSecureLegSpentMs` belongs to
            uint32 WalkSecureLegSpentMs = 0;
            /// Creatures seen fighting the party during the current pull that are not in `Pack` (one
            /// `Group.pull.add` row each).
            std::set<ObjectGuid> AddsSeen;   // bot-state: owner Run
            uint32 DeathsBefore = 0;        // the run's deaths as the current pull was picked
            /// The last creatures of the pack before, dying at the members' hands while the puller goes for the next pull
            /// (`BotPrepOrders::UpdateLeftover`), and since when: they count neither as the party's fight nor as a pull.
            std::set<ObjectGuid> Leftover;   // bot-state: owner Run
            uint32 LeftoverSinceMs = 0;
            /// The creatures left by the packs before that still live, whatever became of the pull brought to them: a few members end them first (`BotFinish`).
            std::set<ObjectGuid> Finish;     // bot-state: owner Run
            uint32 LeaveWalkMs = 0;         // when the puller last walked on from it (`BotPullApproachOrders::LeavesFight`)
            /// `OverlapPull` of a boss no route pull names (the guide's kill step).
            static constexpr uint32 OVERLAP_BOSS = 0xFFFFFFFF;
            /// The creatures in `Leftover` live on: the route pull (its number) the puller brings to them, 0 while they only die
            /// out; the boss it brings (empty: a pack); how long the pull may take to open; and the run's pull count when it left them.
            uint32 OverlapPull = 0;
            ObjectGuid OverlapBoss;
            uint32 OverlapPickMs = 0;
            uint32 OverlapPulls = 0;
            /// What last kept that pull from the puller, or how its walk to the boss ended (the `held_by` of its last row).
            std::string OverlapHeld;
            /// The next boss of the guide (the cooldown reserve's question, `NextBossOf`), refreshed by the puller every
            /// `BOT_DUNGEON_NEXT_BOSS_REFRESH_MS`: whether one is left, its entry and where it stands (the live creature,
            /// else its kill step's point; `NextBossHasPoint` false when neither is on the run's map).
            bool NextBossKnown = false;
            bool NextBossHasPoint = false;
            uint32 NextBossEntry = 0;
            float NextBossX = 0.0f;
            float NextBossY = 0.0f;
            uint32 NextBossRefreshMs = 0;
        };
        PullState Pull;

        /// The chained pull (`BotPullChainOrders`).
        BotPullChain::State Chain;

        /// The pull route the run follows (BotDungeonMgrRoute.cpp, `bot_dungeon_route_pull`).
        struct PullRouteState
        {
            /// The run difficulty the route was last resolved for (`BotDungeonRoute::RunDifficulty`; 0 = never) and its
            /// route (null = the map has none for it: every pack is pulled as before).
            uint32 Difficulty = 0;
            /// The id of that route among the difficulty's (`bot_dungeon_route`; 0 = the guide's own).
            uint32 RouteId = 0;
            std::shared_ptr<BotDungeonRoute::Route const> Route;
            /// The guide's own route; `Route` is it with the enemy forces lane's changes (`BotForcesOrders`).
            std::shared_ptr<BotDungeonRoute::Route const> Guide;
            /// The route pull and the head the last `route` pick chose (0 / empty = none yet).
            uint32 LastPull = 0;
            ObjectGuid LastHead;
            /// The creatures a pick walked past because they are off the route, each named once.
            std::set<ObjectGuid> WalkedPast;   // bot-state: owner Run
            /// Whether the puller has a way round a later route pull to the head `WayHead` (`BotPullApproachOrders::WayRound`),
            /// asked again once this old.
            ObjectGuid WayHead;
            uint32 WayMs = 0;
            bool WayFound = false;
            std::vector<BotPatrolRules::Point> Way;     // that way, from the puller to the head
            /// The keystone level of the run (0: no challenge mode), read with the route.
            uint32 KeyLevel = 0;
        };
        PullRouteState PullRoute;

        /// The one view of the route the lanes that lead the tank read (`BotRouteView`).
        struct RouteViewState
        {
            enum class Place : uint8 { ThisPull, OtherPull, Unplanned };
            /// A living creature of the instance: its place in the route and the yards the corridor's table keeps from it (0: its aggro radius).
            struct Stander
            {
                ObjectGuid Guid;
                uint64 Spawn = 0;
                Place In = Place::Unplanned;
                float KeepYd = 0.0f;
            };
            std::vector<Stander> Standers;                          // bot-state: owner Run
            uint32 ReadMs = 0;
            bool Resolved = false;                                  // `Way` was looked up for `RouteId`
            uint32 RouteId = 0;
            std::shared_ptr<BotCorridorRules::Corridor const> Way;
            std::vector<BotCorridorRules::Stretch> Whole;           // bot-state: owner Run - every stretch of it
            std::vector<BotPullApproach::Drop> Drops;               // bot-state: owner Run - the ledges the corridor leads over, up to the pull after the next one
            std::map<uint32, uint32> DropsReadMs;                   // bot-state: owner Run - route pull -> when its stretches were read; 0: read for good
            uint32 NoWayMs = 0;                                     // the last walk that found no free way inside
            uint32 PatrolMs = 0;                                    // the puller waits since then for a patrol that shuts the corridor
            uint32 MembersMs = 0;                                   // it waits since then for members a patrol holds
            uint32 LedMs = 0;                                       // the last search for a way between two pulls
            bool Entered = false;                                   // the tank has stood in it
            bool Left = false;
            uint32 LeftMs = 0;
        };
        RouteViewState RouteView;

        /// The carry lane's decisions (`BotCarryOrders`, route pulls carried into a boss's pull: `route ... into BOSS`),
        /// read by the pickers, the pull walk, the target lane and the members.
        struct CarryState
        {
            /// When the lane last decided (getMSTime(); 0 = never).
            uint32 PlanMs = 0;
            /// Per carry boss entry read so far: the boss while it can be pulled (empty: it waits).
            std::map<uint32, ObjectGuid> Ready;   // bot-state: owner Run
            /// The ready bosses whose gate is still short: their pack is gathered while the last uses are spent.
            std::set<uint32> Opening;   // bot-state: owner Run
            /// Since when such a pack is left alone for a use beside it that a blow breaks (getMSTime(); 0 = no such use is open).
            uint32 PeaceHeldMs = 0;
            /// The boss whose pack the puller, on its way to it with none of it drawn, stands for until such a use can end in time (0 = none).
            uint32 PeaceWaits = 0;
            /// The `off` row of a run with its carry off is written.
            bool OffNamed = false;
            /// The creatures that wait, walked past, until their boss can be pulled: the carried pulls' creatures, the
            /// creatures standing beside them (a pull of one would wake the carried pack), and the pulls deferred because
            /// the walk to them has no way round a waiting creature. Rebuilt on each decision.
            std::map<ObjectGuid, uint32> Waiting;   // bot-state: owner Run - creature -> the carry boss entry it waits for
            /// The carry bosses whose pack was projected beside them as it became the party's next pull (once a run).
            std::set<uint32> Weighed;   // bot-state: owner Run
            /// The carry bosses that fought the party or died: their carried and deferred pulls wait no more.
            std::set<uint32> Done;   // bot-state: owner Run
            /// The gathers for each carry boss that drew nothing.
            std::map<uint32, uint32> NothingDrawn;   // bot-state: owner Run
            /// The carry bosses the puller does not pull yet (a carried pull of it still lives, not gathered), and since when
            /// each has been ready while held (the hold is bounded).
            std::set<uint32> HeldBosses;               // bot-state: owner Run
            std::map<uint32, uint32> ReadyHeldMs;      // bot-state: owner Run
            /// Route pulls deferred behind a carry: route pull number -> the carry boss entry. They wait until that boss
            /// fights the party or is dead.
            std::map<uint32, uint32> Deferred;   // bot-state: owner Run
            /// The puller's walk that has no way round the waiting creatures, and those creatures (its last answer).
            BotCarryRules::Shut Shut;
            std::set<ObjectGuid> ShutBy;      // bot-state: owner Run
            /// The waiting creatures named as woken before their boss could be pulled (one row each), and the neighbours
            /// named as waiting.
            std::set<ObjectGuid> Woken;       // bot-state: owner Run
            std::set<ObjectGuid> Named;       // bot-state: owner Run
            /// The boss pulled with carried creatures alive and those creatures (the target lane's carried adds while the boss
            /// fight lasts).
            ObjectGuid Boss;
            /// When that boss was pulled (getMSTime(); 0: not since the run began): `pack_stacked` waits a few
            /// seconds from there for the pack.
            uint32 PulledMs = 0;
            std::set<ObjectGuid> Carried;     // bot-state: owner Run
            /// Since when each carried creature out of the boss's reach stands still, and when the puller's last pull of one was refused.
            std::map<ObjectGuid, uint32> StillMs;   // bot-state: owner Run
            uint32 PullFailedMs = 0;
            /// The members' place on the floor of a boss whose fight hurts outside it (`BotBossFloorOrders`).
            struct FloorState
            {
                ObjectGuid Boss;                // empty: no such boss
                bool Hurts = false;             // its floor hurts outside; else the party keeps to the ground round it
                bool HasPlace = false;
                Position Place;
                bool Takes = false;             // the party takes the boss beside the gathered pack: the puller waits for the members only
                uint32 SinceMs = 0;             // the party goes to the place for the boss's pull since then
                uint32 AskedMs = 0;             // the puller last asked for the boss (0: not in this wait)
                uint32 SpentMs = 0;             // the wait ran out, or no place was found, then
                uint32 BegunMs = 0;             // the puller's opener on the boss was cast then
                std::string_view Named;         // the result of the last row
            };
            FloorState Floor;
            /// The puller's walk to a boss that is not attackable yet, as last measured (`BotCarryOrders::LeavesForBoss`).
            float WakeWalkYd = 0.0f;
            uint32 WakeWalkMs = 0;              // measured then (0: never)
        };
        CarryState Carry;

        /// The tank's hold spot and the sight pull (BotDungeonMgrTankSpot.cpp).
        struct SpotState
        {
            /// The hold spot the tank picked when the current pack was pulled: where it holds the fight
            /// (no un-engaged hostile's aggro radius reaches it), when the pack was first seen fighting the party
            /// (`HoldOpenedMs`, the wait's start), and the rows' throttles.
            bool HoldSpotSet = false;
            float HoldX = 0.0f;
            float HoldY = 0.0f;
            float HoldZ = 0.0f;
            uint32 HoldOpenedMs = 0;
            bool HoldReturnLogged = false;
            /// The spot wait's approach test: the target it watches, when that target last came
            /// `BOT_DUNGEON_HOLD_SPOT_COME_YD` closer to the spot, its closest distance to the spot so far, and the
            /// target the wait was given up for because it was not coming.
            ObjectGuid HoldComeTarget;
            uint32 HoldComeSinceMs = 0;
            float HoldComeBestYd = 0.0f;
            ObjectGuid HoldNotComingTarget;
            /// The unsafe-target hold's bound: the target held against, when the hold on it began, its
            /// closest distance to the tank so far, and the target the hold was released for.
            ObjectGuid HoldTarget;
            uint32 HoldTargetSinceMs = 0;
            float HoldTargetBestYd = 0.0f;
            ObjectGuid HoldReleasedTarget;
            /// The target whose unsafe hold was kept past `BOT_DUNGEON_UNSAFE_HOLD_MS` because the aggro radius it
            /// stands in is an encounter boss's (one `hold_spot result=kept_boss` row per target).
            ObjectGuid HoldBossKeptTarget;
            /// The target the tank chases through the melee gate because the point it stands on plus the party's
            /// spread is inside an encounter boss's aggro radius (`hold_spot result=kept_boss then=melee_gate`).
            ObjectGuid HoldGateTarget;
            /// The sight pull (`TankSightPull`): the target whose melee points are all inside an encounter boss's
            /// aggro radius, the phase (1 taunt: the tank waits for the target to turn on it; 2 moving: the party stands on
            /// the point out of the target's sight), the point, when the pull started / its phase began / the tank last
            /// asked for it, the targets a pull ended for in this pull (one each), and each member's own point near it.
            ObjectGuid SightTarget;
            uint8 SightPhase = 0;
            float SightX = 0.0f;
            float SightY = 0.0f;
            float SightZ = 0.0f;
            uint32 SightStartMs = 0;
            uint32 SightPhaseMs = 0;
            uint32 SightSeenMs = 0;
            uint32 SightTestMs = 0;
            float SightSpreadYd = 0.0f;   // the spread the pull's start, stop and end test the target's point with
            std::set<ObjectGuid> SightDone;   // bot-state: owner Run
            std::map<ObjectGuid, std::array<float, 3>> SightMemberSpot;   // bot-state: owner Run
        };
        SpotState Spot;

        /// The movement gates (BotDungeonMgrMoveGate.cpp) and the guide boons.
        struct GateState
        {
            std::map<ObjectGuid, std::pair<uint32, uint32>> PetRefusedBy;   // bot-state: owner Run - pet -> (last row ms, refusals since)
            uint32 MoveRefusedLogMs = 0;
            /// Per member, the last `Group.pull.move_refused` / `Group.pull.open_refused` row's time and the
            /// refusals counted since it (the rows are throttled per member, the count is not lost).
            std::map<ObjectGuid, std::pair<uint32, uint32>> MoveRefusedBy;   // bot-state: owner Run
            std::map<ObjectGuid, std::pair<uint32, uint32>> OpenRefusedBy;   // bot-state: owner Run
            /// Per member, the last answer of `ProcOpenAllowed` and the hold it belongs to.
            struct ProcHold { ObjectGuid Target; uint32 TestMs = 0; bool Allowed = true; BotAreaReach::Hold Hold; };
            std::map<ObjectGuid, ProcHold> ProcHolds;   // bot-state: owner Run
            /// Per healer, since when it keeps a heal back for the tank's first strike and when it last asked (`HealWaitsForTank`).
            std::map<ObjectGuid, std::pair<uint32, uint32>> HealHeldMs;   // bot-state: owner Run
            /// Creatures a member's or a member's pet's spell opened on outside the pack (one
            /// `Group.pull.area_hit` row each, for the run).
            std::set<ObjectGuid> OpenHitSeen;   // bot-state: owner Run
            /// A spawn the party uses: a dungeon gate's (`BotGateOrders`, `UseIdx` its use) or a boon's (key = type << 56 |
            /// spawn id).
            struct GateSpawn { uint64 Key = 0; uint8 Type = 0; uint32 Entry = 0; uint32 UseIdx = 0; float X = 0, Y = 0, Z = 0; };
            /// The boons (`bot_dungeon_boon`), decided by the controller (`BotBoonOrders`): the spawns of each boon entry
            /// on the map (built once per entry), the ones given up, the tries per spawn, the chosen one and the puller's
            /// best distance to it; whether the party needs a boon before its next pull, for which guide order, which
            /// boon and spawn, and when the next use may be ordered. The puller writes its walk's clocks.
            std::map<uint64, std::vector<GateSpawn>> BoonSpawns;   // key = type << 56 | entry
            std::set<uint64> BoonGaveUp;
            std::map<uint64, uint32> BoonTries;
            std::set<uint64> BoonLogged;        // boons whose `none_can_use` row is written
            uint64 BoonCur = 0;
            float BoonBest = 0.0f;
            uint32 BoonBestMs = 0;
            bool BoonActive = false;
            uint32 BoonStepOrder = 0;
            DungeonBoon BoonPick;
            GateSpawn BoonSpawn;
            uint32 BoonLacking = 0;
            uint32 BoonRetryMs = 0;
            uint32 BoonMoveMs = 0;
            uint32 BoonActMs = 0;       // the last tick the puller walked to the boon: its stall clock runs only then
            uint32 BoonFetchMs = 0;     // when the spawns a member may fetch a boon from alone were last judged (`WalkGuard`)
            std::set<uint64> BoonFarLogged; // the spawns whose fetch was refused as too far, logged once each
            uint64 BoonFetchKey = 0;    // and the nearest one it reaches without waking a creature (0: none)
            ObjectGuid BoonGuard;       // the route creature the boon last waited for (`BotPullApproachOrders::RouteGuard`)
            /// A chained gather's party stand beside a boon spawn (`BotBoonOrders`): the chain whose stand formed there and
            /// its spot, latched by `BotDungeonPrepRules::BoonStandLatches`; while that chain's gather or fight lasts
            /// the boon is used there.
            uint32 BoonStandChain = 0;
            Position BoonStandPos;
            bool BoonAtStand = false;
            /// One member fetches the boon alone while the puller goes on with the route (`BotDungeonPrepRules::BoonFetchedAlone`):
            /// the party is not walked to it.
            bool BoonFetch = false;
            /// The fetcher passes the spawn while the puller gathers (`BotDungeonPrepRules::BoonOnTheWay`).
            bool BoonPassing = false;
            uint64 BoonPassMissed = 0;      // the spawn a member's use on the way came to nothing at
            uint32 BoonPassMs = 0;          // when the members' ways by a spawn were last looked at (`WalkGuard`)
            /// The members away from the party for a boon or a gate's spawn, with the last tick their order was open: they stay
            /// out of the party's gather until they are back (`BotPrepOrders::TrackAway`).
            std::map<ObjectGuid, uint32> Away;   // bot-state: owner Run
            /// The puller fights what its walk to a gate's spawn woke, with no route pull left before the boss: members it does not attack
            /// go on with the uses (`BotGateRules::WalkFight`).
            bool WalkFight = false;
            /// The route's fight ends (`BotGateRules::FightEnds`): members it does not attack go to the spawns.
            bool FightEnds = false;
        };
        GateState Gates;

        /// Who fights the party, whom it attacks and each member's threat on it (`BotThreatPictures::Build`).
        BotThreatPicture::Picture Threat;   // bot-state: owner Run

        /// The keystone start of a run on Mythic difficulty, decided by the controller (`BotKeystoneOrders`): `KeyPhase` is
        /// a `KeystonePhase`,
        /// `KeyHolder` the member whose Mythic Keystone is for this dungeon, `KeyFont` the instance's Font of Power,
        /// `KeyChallengeMode` / `KeyLevel` the keystone's dungeon and level, `KeyPhaseMs` when the current phase began,
        /// `KeyCountdownEndMs` when the leader's countdown ends, `KeyLogMs` the throttle on the gather line and
        /// `KeyReady` the members that answered the leader's ready check.
        struct KeystoneState
        {
            uint8 KeyPhase = 0;
            ObjectGuid KeyHolder;
            ObjectGuid KeyFont;
            uint32 KeyChallengeMode = 0;
            uint32 KeyLevel = 0;
            uint32 KeyPhaseMs = 0;
            uint32 KeyCountdownEndMs = 0;
            uint32 KeyLogMs = 0;
            /// When the gathered party began waiting for its healers to drink before the ready check (0: not waiting).
            uint32 KeyDrinkSinceMs = 0;
            std::set<ObjectGuid> KeyReady;   // bot-state: owner Run
            /// The members that answered the ready check, ready or not.
            std::set<ObjectGuid> KeyAnswered;   // bot-state: owner Run
            /// The gathered party's preparation (`BotDungeonPrepRules::KeystonePrep`, the lowest member's stage), when it
            /// began, when its current stage began, whether its bound ran out (the ready check then goes on), and how
            /// often a ready check with a member not ready sent the party back to prepare.
            uint8 KeyPrepStage = 0;
            uint32 KeyPrepSinceMs = 0;
            uint32 KeyPrepStageMs = 0;
            bool KeyPrepGaveUp = false;
            uint8 KeyRegathers = 0;
        };
        KeystoneState Keystone;

        /// The wipe latch's book (`BotRecoveryOrders`): the live roster count `SyncRun` keeps, the deaths inside the wipe
        /// window, and the run's wipes. The latch closes the tick the count crosses `Bot.Dungeon.WipeDeaths` and opens
        /// when the party has re-formed and resumes.
        struct WipeState
        {
            uint32 MembersOnMap = 0;
            uint32 DeadOnMap = 0;
            /// The run's deaths inside the wipe window (`Bot.Dungeon.WipeWindowSeconds`) of members not raised since: appended on
            /// every death, dropped when the member lives again and pruned to the window.
            std::deque<BotRecoveryRules::Death> DeathTimes;
            uint32 WipeSinceMs = 0;
            /// The fight is lost before the deaths close the latch (`BotAfterTankOrders`): the latch closes at the next look.
            bool Called = false;
            /// How many wipes this run has taken (latch closures), for
            /// `Bot.Dungeon.WipeMaxRecoveries`.
            uint32 WipeRecoveries = 0;
        };
        WipeState WipeWatch;

        /// The death and wipe recovery, decided by the controller (`BotRecoveryOrders`): the cleared route the party
        /// walked (the leader's positions, a point every few yards), the regroup point the party re-forms at, and the
        /// resume test's clocks.
        struct RecoveryState
        {
            std::vector<std::array<float, 3>> Route;   // bot-state: owner Run
            /// A recovery holds the party: a member is down, running back, or the party regroups and tops up.
            bool Active = false;
            bool Wipe = false;              // the recovery is a wipe's
            uint32 SinceMs = 0;
            bool HasPoint = false;          // the regroup point below is set
            float X = 0.0f;
            float Y = 0.0f;
            float Z = 0.0f;
            uint32 RouteGoal = 0;           // the route point of the regroup (the route's size: none)
            bool AtTank = false;            // nobody is down any more: the point is where the tank stood then
            ObjectGuid PointOf;             // the corpse the party goes to
            std::vector<BotRecoveryRules::Danger> Standing;   // bot-state: owner Run - the reach of the creatures nobody has pulled, for the dead's ways back
            uint32 StandingMs = 0;          // when they were read
            uint32 GatheredMs = 0;          // every member stood at the point since then (0: not yet)
            uint32 CombatEndMs = 0;         // the living party left combat then (0: in combat, or never seen)
            uint8 Resume = 0xFF;            // the last resume state written (`BotRecoveryRules::Resume`)
            /// A living member's fight: the health of the member and of the creatures it fights, summed, and when it last
            /// changed. Quiet: not for `FIGHT_QUIET_MS`, a creature nobody reaches holds the member in combat.
            struct Fight
            {
                uint64 Health = 0;
                uint32 SinceMs = 0;
                bool Quiet = false;
            };
            std::map<ObjectGuid, Fight> Fights;         // bot-state: owner Run
            std::map<ObjectGuid, uint32> DeadSinceMs;   // bot-state: owner Run
            std::set<ObjectGuid> DeadNow;               // bot-state: owner Run - the members dead at the last plan
            uint32 LastDeathMs = 0;                     // when the last of them died
            std::set<ObjectGuid> DiedAgain;             // bot-state: owner Run - the members that died once more after the wipe's release
            std::map<ObjectGuid, uint8> Call;           // bot-state: owner Run - each dead member's last call
            std::map<ObjectGuid, bool> Released;        // bot-state: owner Run - the members that released and run back
            std::map<ObjectGuid, bool> Holds;           // bot-state: owner Run - the members a run-back or regroup order moves
            std::map<ObjectGuid, std::array<float, 3>> DeathAt;   // bot-state: owner Run - where each member died
            uint32 Recoveries = 0;
            uint32 RunBackArrived = 0;
            /// The creatures of the wiped fight (the pull's pack and chain, the members' attackers at the wipe's call): the
            /// regroup point stays short of their homes, and a run-back waits while they still fight or walk home.
            std::vector<ObjectGuid> WipedPack;          // bot-state: owner Run
        };
        RecoveryState Recovery;

        /// The pace lane's rides (`BotPaceOrders`): the members that ride a mount, from its summon to the place they go on foot, and
        /// which points of the cleared route a mount can be ridden at.
        struct RideState
        {
            struct Rider
            {
                bool Open = false;              // the ride is planned: the member summons its mount or rides
                bool Mounted = false;
                char const* Case = "";
                uint32 SinceMs = 0;
                uint32 EndMs = 0;               // the last ride ended or was refused then: the next is asked later
                uint32 StandMs = 0;             // it stands since then (0: it moves)
                float PlanYd = 0.0f;
                float SavesSec = 0.0f;
                float X = 0.0f, Y = 0.0f;       // where it was seen last
                float RodeYd = 0.0f;
                float CutYd = 0.0f;             // it goes on foot after these yards, before its way comes near a waiting creature (0: no such place)
                char const* Refused = "";       // why the member walks a way worth a ride, as last logged
            };
            std::map<ObjectGuid, Rider> Riders;         // bot-state: owner Run
            std::vector<bool> Route;                    // bot-state: owner Run - one for each point of `Recovery.Route`
        };
        RideState Ride;

        /// The floor lane's view of a member (`BotFloorOrders`): the last point of the open floor it stood on, since when it
        /// stands off that floor, and its jump back.
        struct FloorMember
        {
            bool HasFloor = false;
            float X = 0.0f, Y = 0.0f, Z = 0.0f;
            float SampleX = 0.0f, SampleY = 0.0f, SampleZ = 0.0f;
            uint32 SampleMs = 0;
            uint32 OffMs = 0;
            uint32 JumpMs = 0;
            bool OnMesh = false;            // off the floor on a closed part of the navmesh
        };
        std::map<ObjectGuid, FloorMember> Floor;        // bot-state: owner Run

        /// The way lane's view (`BotWayOrders`): the creatures nobody has pulled as last read, and each member it leads round one.
        struct WayMember
        {
            uint32 SinceMs = 0;             // it owns the member's movement since then, 0 when it does not
            uint32 TestMs = 0;
            uint32 SplineId = 0;            // the walk tested last
            float GoalX = 0.0f, GoalY = 0.0f, GoalZ = 0.0f;
            ObjectGuid Target;              // the unit a led chase goes to
            char const* Walk = "";
            uint64 Errand = 0;              // the gate spawn it was sent to when the lane took the walk, 0 for none
            float WayX = 0.0f, WayY = 0.0f;
            uint32 BackMs = 0;              // when it last stepped back before a patrol
            std::vector<BotPullApproach::Point> Left;   // where it set out round something from, in this stay
            float LessYd = 0.0f;            // the walk to the waypoint keeps this much less than the margin
            bool Holds = false;
            uint32 HoldMs = 0;              // it stands with no way round since then
            std::vector<uint64> LetGo;      // the creatures it waited for in vain, and since when it may walk past them
            uint32 LetGoMs = 0;
            uint64 WalkedAt = 0;            // the number of the tank's walked point it goes to, up from there; 0: it does not follow that walk
            uint32 WalkedMs = 0;            // it looked for one last
            std::vector<BotPullApproach::WalkPoint> Floor;  // the points still ahead of the way over the floor it follows
            uint32 FloorMs = 0;             // it searched one last
            bool Pocket = false;            // that search found none
            char const* LogResult = "";
            uint64 LogBody = 0;
            bool Out = false;               // it leaves the reach of a creature that waits
            uint32 OutMs = 0;               // when it last began to
            uint32 OutTestMs = 0;
            uint32 CorridorMs = 0;      // the last search for a way along the corridor
            bool ByPatrol = false;      // it holds for a patrol
            uint32 LedgeMs = 0;         // the last look for a way over a ledge
            uint32 JumpMs = 0;          // it is in the air over one since then
            uint32 KeptMs = 0;          // the puller found no way past a creature the corridor keeps it from since then (`BotWayRules::KEPT_OFF_MS`)
            uint32 NarrowMs = 0;        // it found no way round a creature on no pull at the wider berth since then (`BotWayRules::NARROW_MS`)
            BotWayRules::ShutClock Shut;    // its waits before standing creatures at one place, over the walks back between them
        };
        struct WayState
        {
            std::vector<BotWayRules::Body> Bodies;
            uint32 ReadMs = 0;
            float ReadX = 0.0f, ReadY = 0.0f;
            std::deque<std::array<float, 3>> Walked;    // bot-state: owner Run - the tank's walk (`BotWayRules::WALKED_STEP_YD`), newest last
            uint64 WalkedFirst = 1;                     // the number of its first point: points are numbered through the run
            std::map<ObjectGuid, WayMember> Members;    // bot-state: owner Run
        };
        WayState Way;

        /// The run's start and end rows and the ending phase's clocks (BotDungeonMgr.cpp).
        struct EndState
        {
            /// How the run ended, latched where the end is decided (finished / finder_complete / wipe_policy /
            /// human_leash) and written on the run's one `Group.run.end` row when it closes; the last boss count the run
            /// read (`FullClear`).
            std::string EndedBy;
            uint32 BossDone = 0;
            uint32 BossTotal = 0;
            /// The run's `Group.run.end` row is written (at the departure, or at the close for a run whose party
            /// went without one).
            bool EndWritten = false;
            /// Since when no member of this all-bot run is the party's tank
            /// (`BotLfgMgr::IsPartyTank`, dead or alive); 0 while one is.
            uint32 TanklessSinceMs = 0;
            /// The run's start line is once-only.
            bool StartLogged = false;
            /// When the phase began (the tick the finished state was first seen).
            uint32 EndingMs = 0;
            /// The finder departure (and the return home) has been started for every
            /// member: the run has nothing left to do but close and write its summary.
            bool Departed = false;
            /// *Why* the ending phase started, in its own words - carried into the run's
            /// summary and into the finder departure's reason. A full clear (the run's
            /// own decision) and the finder's own completion (the
            /// fallback, and the bound below) are different facts and the record has to
            /// say which one happened.
            std::string EndingReason;
            /// When the *finder's* own completion signal was first seen: the final
            /// encounter's killing blow flips every member to `FINISHED_DUNGEON`. It is
            /// no longer the trigger - a run whose final encounter died first keeps
            /// clearing - but it is the clock for `Bot.Dungeon.CompletionGraceSeconds`,
            /// the bound on a full clear that never comes.
            uint32 FinderFinishedMs = 0;
            /// The "keeps advancing" line is once per run.
            bool FinderFinishedLogged = false;
        };
        EndState End;

        /// The guide walk's cursor, clocks and caches (BotDungeonMgrGuideWalk.cpp).
        struct WalkState
        {
            /// The route anchor the last `lead.drive result=advancing` row named.
            std::string DriveAnchorLogged;
            std::set<std::pair<uint32, uint32>> GuidePathKeptLogged;   // (order, waypoint) kept from a `passed` skip, logged once

            bool GuideResolved = false;
            /// The `step_order` the party is working on.
            uint32 GuideOrder = 0;
            /// How many of the instance's bosses were DONE when `SeedGuideFromBosses` last ran (UINT32_MAX = never).
            uint32 GuideSeedDone = UINT32_MAX;
            /// The order whose tactic lines have already been handed out.
            uint32 GuideTippedOrder = UINT32_MAX;
            /// The order a "walking to the guide point" line has already named, and
            /// when - so a long walk is stated on a transition and then periodically.
            uint32 GuideMoveLogOrder = UINT32_MAX;
            uint32 GuideMoveLogMs = 0;
            /// When the party first stood at the current step's point, for the steps
            /// whose outcome the run cannot observe (an event, a talk, a click): the
            /// step is given up on after `GUIDE_STEP_ARRIVE_HOLD_MS` so the run keeps
            /// moving instead of holding at a door for ever.
            uint32 GuideInPlaceMs = 0;
            /// Creature entries the run has killed, so a `kill` step the guide names
            /// is recognised as done.
            std::set<uint32> GuideKilled;
            /// The order the three give-up clocks below belong to; they reset when
            /// the run starts acting on a new one. `GuideStepMs` is when the run
            /// began acting on the order's step, `GuideProgressMs` when the walk to
            /// its point last got closer, and `GuideBestDistance` how close the party
            /// has got (0 = not measured yet). They are the bounded give-ups of
            /// A point the party cannot get any closer to, and a
            /// row with no point at all (a target-only `kill`), are both given up on
            /// after `Bot.Dungeon.GuideWalkTimeoutSeconds` - no guide row may hold
            /// the run for ever.
            uint32 GuideClockOrder = UINT32_MAX;
            uint32 GuideStepMs = 0;
            uint32 GuideProgressMs = 0;
            uint32 GuideAskedMs = 0;        // when the puller was last asked for its step (`BotPullerRules::UnaskedMs`)
            float GuideBestDistance = 0.0f;
            /// The guide walk's progress measures (BotTravelMgr::ReadWalkProgress: the 3D distance, the navmesh
            /// path left while the puller is off the point's floor); `GuideBestDistance` 0 restarts them.
            BotWalkGauge GuideGauge;
            /// The current step's point height (GuideStepZ): the floor sBotGuideMgr->ResolveCoordinate resolves
            /// at the step's point on the instance map, re-read every BOT_DUNGEON_GUIDE_Z_MS. One entry per row
            /// walked to (a step, or one of its `path` waypoints): the height, whether it is a floor to judge arrival on,
            /// the floor rule that chose it, and the height the last `Guide.step.point_z` row said (`Logged`).
            struct GuideZEntry
            {
                uint32 Ms = 0;
                float Z = 0.0f;
                bool HasZ = false;
                char const* Rule = "none";
                bool Logged = false;
                float LoggedZ = 0.0f;
            };
            mutable std::map<BotGuideStep const*, GuideZEntry> GuideZCache;
            /// A kill order whose named creature has no live spawn within `Bot.Dungeon.PullRange` of the guide's point
            /// is walked to and searched from its nearest live spawn (`SpawnAnchoredStep`): the order's row with
            /// that spawn's position, and the order and spawn it was made for (a stable address for the walk's caches).
            std::shared_ptr<BotGuideStep> KillAnchor;
            uint32 KillAnchorOrder = UINT32_MAX;
            ObjectGuid::LowType KillAnchorSpawn = 0;
            float KillAnchorZ = 0.0f;   // the anchored spawn's height: the anchor row's point is on its floor
            /// The `path` waypoint cursor of the step order `GuidePathOrder` (UINT32_MAX = none): the index of
            /// the next waypoint to walk, and when it became the one walked to. `GuideMoveTarget` is the row the walk's
            /// point move was issued for (a waypoint change re-issues it within one order).
            uint32 GuidePathOrder = UINT32_MAX;
            uint32 GuidePathIdx = 0;
            uint32 GuidePathMs = 0;
            uint32 GuidePathTickMs = 0;      // the last walk tick that moved the cursor (a gap restarts the measures)
            BotGuideStep const* GuideMoveTarget = nullptr;
            /// The guide rows (bot_guide_step.id) whose `|only if` the party fails (heroic tips on a normal run,
            /// and the reverse), evaluated once when the guide resolves: never acted on, never announced.
            std::set<uint32> GuideOnlyFalse;
            /// bot guid -> the last tactic line handed to it (inspectable state).
            std::map<ObjectGuid, std::string> MemberTips;   // bot-state: owner Run
        };
        WalkState Walk;

        /// The instance-route fallback (BotDungeonMgrGuideWalk.cpp).
        struct RouteState
        {
            // --- the instance-route fallback --------------------
            //
            // When the compiled guide has no actionable order left (or the map has
            // none at all) and `PickNextPack` finds nothing within
            // `Bot.Dungeon.PullRange`, the run advances along the instance route
            // instead of holding where it stands. The route is the authored
            // `bot_instance_route` rows of this map (a cursor) plus, where they run
            // out, the map-wide nearest live attackable spawn anchor.
            /// The ordinal of the first `bot_instance_route` row not yet consumed.
            uint32 RouteOrder = 0;
            /// The anchor the walk is currently on: a table row's ordinal, or a
            /// spawn's guid low word (`RouteKeyIsRow` says which). The clocks below
            /// belong to it and reset when it changes.
            ObjectGuid::LowType RouteKey = 0;
            bool RouteKeyIsRow = false;
            bool RouteKeySet = false;
            uint32 RouteProgressMs = 0;
            /// A NULL world_z anchor's floor (BotGuideMgr::NearestFloorAt) and when it was read (0 = not yet).
            float RouteFloorZ = 0.0f;
            uint32 RouteFloorMs = 0;
            /// The best of the route walk's progress measure in use (BotTravelMgr::WalkBestInUse; 0 = not measured, which
            /// restarts RouteGauge), never a flat 2D distance.
            float RouteBestDistance = 0.0f;
            BotWalkGauge RouteGauge;
            /// The last AdvanceRoute walk tick: a tick ROUTED_WALK_GAP_MS after it (a fight, a hold) restarts the measures.
            uint32 RouteTickMs = 0;
            /// When the walk to the current anchor last re-stated itself, so a long
            /// walk is neither silent nor one line per tick.
            uint32 RouteMoveLogMs = 0;
            /// The anchor key the last point move was issued for (the walk is
            /// re-issued only when this anchor changes, exactly as
            /// `WalkToGuideStep` keys its `samePath` on the step's own order - a
            /// point motion the destack sweep installed is not ours to keep).
            ObjectGuid::LowType RouteMoveKey = 0;
            bool RouteMoveKeySet = false;
            /// The spawn anchors this run has given up on (unreachable), so the
            /// nearest-live pick does not choose the same one for ever.
            std::set<ObjectGuid::LowType> RouteSkippedSpawns;   // bot-state: owner Run
        };
        RouteState Route;
    };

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

    /// The boon of \a step the controller decided the party uses before its next pull (`BotBoonOrders`): true with
    /// \a boon naming the spawn and whether the puller \a bot stands by it.
    struct BoonTarget
    {
        DungeonBoon Boon;
        Run::GateState::GateSpawn Spawn;
        bool Arrived = false;
    };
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
