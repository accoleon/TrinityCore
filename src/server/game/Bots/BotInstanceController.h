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

#ifndef TRINITYCORE_BOT_INSTANCE_CONTROLLER_H
#define TRINITYCORE_BOT_INSTANCE_CONTROLLER_H

#include "BotOrderChat.h"
#include "BotOrderBoard.h"
#include "BotTimeline.h"
#include "Define.h"
#include "ObjectGuid.h"
#include <atomic>
#include <deque>
#include <map>
#include <memory>
#include <mutex>
#include <optional>
#include <set>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

struct BotDungeonRun;

namespace BotBattleResPlan { class Lane; }
namespace BotCooldownPlan { class Lane; }
namespace BotDefensivePlan { class Lane; }
namespace BotDispelPlan { class Lane; }
namespace BotExternalPlan { class Lane; }
namespace BotKickPlan { class Lane; }
namespace BotLustPlan { class Lane; }
namespace BotPositionPlan { class Lane; }
namespace BotSoakPlan { class Lane; }
namespace BotTacticPlan { class Lane; }
namespace BotTargetPlan { class Lane; }
namespace BotTankOrders { struct State; }
class Group;
class InstanceMap;
class Player;
class WorldObject;
struct BotAfterTankState;
struct BotCooldownBoard;
struct BotCrossState;
struct BotDispelBoard;
struct BotEncounterBoard;
struct BotExternalBoard;
struct BotForcesState;
struct BotGateState;
struct BotGatherBoard;
struct BotHoldState;
struct BotKickBoard;
struct BotPassageState;
struct BotPatrolState;
struct BotPlaceState;
struct BotPositionBoard;
struct BotPrepState;
struct BotPullChainState;
struct BotPullPlanBoard;
struct BotPullerState;
struct BotResourceBoard;
struct BotRootState;
struct BotShelterOrdersState;
struct BotSoakBoard;
struct BotTargetBoard;

/// The per-instance owner of the bot dungeon runs on one `InstanceMap`: one `BotDungeonRun` per group that
/// runs the instance (a raid normally has one), and each member's place in its run.
///
/// Created on the first tick of a driven run's member on the instance (`EnsureRun`), found by instance id through
/// `BotInstanceRegistry` (owned by `BotMgr`), ticked at the end of `InstanceMap::Update` on the instance map's
/// worker, and released when its last run ends or in `InstanceMap::~InstanceMap`.
///
/// Threads: every member of the instance updates on the instance map's worker, which also ticks the controller.
/// Two other kinds of caller reach it: a bot that left the instance and gives its place up from its new map's
/// worker (`LeaveRun`), and the world thread (GM status, the finder layer, the stuck watchdog, a logout), which
/// runs while no map worker does. Both take the controller's recursive mutex, so every access to `Runs` and
/// `BotRun` holds it.
///
/// Besides the runs it owns the instance's coordination boards: the encounter board (`BotEncounterBoard`), the
/// timeline board (`BotTimeline::Board`: the party lists, external and group cooldown claims), the kick board
/// (`BotKickBoard`), the group cooldown board (`BotCooldownBoard`) and the external board (`BotExternalBoard`); the last
/// two have no process-wide copy: off a controller their rows keep the timeline's claims. The same stores serve bots outside a controller (the open world, a battleground, an instance
/// with no driven run), so each has a process-wide copy too. The rule: a bot, unit or list on an instance map that
/// has a controller uses the controller's copy; every other caller uses the process-wide copy under its own mutex
/// (`TacticMutex`, `HazardSidesLock`, `BotTimeline::_lock`, `BotRotationMgr::_interruptMutex`). `BotBoardRef`
/// picks the copy and holds its lock. A controller's boards are dropped with it; its timeline fights still open
/// are handed to the process-wide copy then, so the world thread's sweep still closes them.
///
/// Lock order: controller -> BotCombatMetrics::_mutex -> the loaded tables' locks (`g_routeTablesLock` in
/// BotPullerOrdersRoute.cpp, `g_chainTablesLock` in BotPullChainOrders.cpp); nothing that holds the metrics mutex
/// calls back into a controller (`BotCombatMetrics` asks `IsDrivingRun` before its own lock). The registry's mutex is a
/// leaf: it may be taken while a controller is held, and nothing is locked while it is held. A thread that
/// holds one controller only try-locks another (`Lock`), so two map workers never wait on each other's
/// controller; a board lookup that cannot take its controller uses the process-wide copy. The process-wide
/// copies' mutexes (`TacticMutex`, `HazardSidesLock`, `BotTimeline::_lock`, `BotRotationMgr::_interruptMutex`)
/// are leaves taken after a controller, never held while a controller is taken.
class TC_GAME_API BotInstanceController : public std::enable_shared_from_this<BotInstanceController>
{
public:
    /// Whether the registry names this controller for its instance (`BotInstanceRegistry` alone sets it, under its mutex).
    bool IsRegistered() const { return _registered.load(std::memory_order_acquire); }
    void SetRegistered(bool registered) { _registered.store(registered, std::memory_order_release); }

    using Run = BotDungeonRun;

    BotInstanceController(uint32 instanceId, uint32 mapId);
    /// The bot's record in the crossing lane; \a kept: the chat view's party entries, which outlive a bot's logout until their
    /// run ends.
    std::size_t CountBotState(ObjectGuid guid, std::size_t& kept) const;
    ~BotInstanceController();

    BotInstanceController(BotInstanceController const&) = delete;
    BotInstanceController& operator=(BotInstanceController const&) = delete;

    uint32 GetInstanceId() const { return _instanceId; }
    uint32 GetMapId() const { return _mapId; }

    /// (Re)load `characters.bot_dungeon_kill_first` (the guides' `kill_first` lines); at world init and by
    /// `.bots navlinks reload`. Swapped whole.
    static void LoadKillFirst(bool reload = false);
    /// The creature entries the damage dealers of this instance's parties kill first while one fights them, in priority
    /// order (the guide's `kill_first` lines; empty: none). The target lane plans them (`BotAI::PlanTargetOrders`).
    std::vector<uint32> KillFirstEntries() const;
    /// (Re)load `characters.bot_dungeon_focus` (the guides' `focus` lines); at world init and by `.bots navlinks reload`. Swapped whole.
    static void LoadFocus(bool reload = false);
    /// The place of \a entry among the creatures of map \a mapId the damage dealers stay on until they are dead, the first one 0; -1: not one.
    static int32 FocusRank(uint32 mapId, uint32 entry);
    /// (Re)load `characters.bot_dungeon_carry_kill` (the guides' `carry_kill` lines); at world init and by
    /// `.bots navlinks reload`. Swapped whole.
    static void LoadCarryKill(bool reload = false);
    /// The order the damage dealers kill the creatures carried into boss \a bossEntry's pull in (the guide's `carry_kill`
    /// line of the boss; empty: none). The target lane plans them first, in this order (`BotAI::PlanTargetOrders`).
    std::vector<uint32> CarryKillEntries(uint32 bossEntry) const;
    /// Whether \a entry is one of map \a mapId's kill-first creatures (`LoadKillFirst`).
    static bool IsKillFirst(uint32 mapId, uint32 entry);
    /// (Re)load `characters.bot_dungeon_reflect` (the guides' `reflect` lines); at world init and by `.bots navlinks reload`. Swapped whole.
    static void LoadReflect(bool reload = false);
    /// What a Spell Reflection does to an enemy spell in a dungeon by its guide: Unlisted on a map whose guide has no `reflect` line.
    enum class Reflect : uint8 { Unlisted, No, Yes, Kicked };
    static Reflect ReflectOf(uint32 mapId, uint32 spell);
    /// (Re)load `characters.bot_dungeon_lust` (the guides' `lust` lines) with the spawns of each named Mythic Keystone
    /// route pull; at world init and by `.bots navlinks reload`. Swapped whole.
    static void LoadKeystoneLust(bool reload = false);
    /// The pull of the Mythic Keystone route of id \a route the guide lusts on that holds the creature spawn \a spawnId of map
    /// \a mapId, 0 for none.
    static uint32 KeystoneLustPull(uint32 mapId, uint32 route, uint64 spawnId);
    /// (Re)load `characters.bot_dungeon_route` (the guides' `named_route` lines): the named routes of a map's difficulty; at
    /// world init and by `.bots navlinks reload`. Swapped whole.
    static void LoadNamedRoutes(bool reload = false);
    /// The id of the route \a group follows on \a mapId at \a difficulty: the one it was given (`GiveRoute`) where the map has it,
    /// else the named one of its tank's specialization, else 0.
    static uint32 RouteOfGroup(Group const* group, uint32 mapId, uint32 difficulty);
    /// The name of the route of id \a route ("default" for 0), and the id of the one named \a name (none: no such route).
    static std::string RouteName(uint32 mapId, uint32 difficulty, uint32 route);
    static Optional<uint32> RouteNamed(uint32 mapId, uint32 difficulty, std::string_view name);
    /// The name of the route \a group was given, empty for none.
    static std::string RouteGivenTo(ObjectGuid group);
    /// Gives \a group the Mythic Keystone route named \a name for its runs ("default": the guide's own, "auto": the one of its tank's
    /// specialization); a run it has reads its route again (world thread; before the run's first pull). False when no map has it.
    static bool GiveRoute(ObjectGuid group, std::string_view name);

    /// The controller's mutex, held by `Lock`. While one thread holds another controller, a further controller is
    /// only try-locked: a lookup that cannot take it answers "no run".
    class TC_GAME_API Lock
    {
    public:
        Lock() = default;
        explicit Lock(BotInstanceController& controller);
        ~Lock()
        {
            if (_controller)
                Release();
        }
        Lock(Lock&& other) noexcept : _controller(std::exchange(other._controller, nullptr)) { }
        Lock& operator=(Lock&& other) noexcept
        {
            if (this != &other)
            {
                if (_controller)
                    Release();
                _controller = std::exchange(other._controller, nullptr);
            }
            return *this;
        }
        Lock(Lock const&) = delete;
        Lock& operator=(Lock const&) = delete;

        bool Owns() const { return _controller != nullptr; }

        /// Gives back the controller this thread keeps taken between the `Lock`s of a `BotRunRef::TickScope`, if it does.
        static void GiveBackScopeController();

    private:
        void Release();
        BotInstanceController* _controller = nullptr;
    };

    // ---- run state; every call below requires the controller's lock -------------------------------------------

    /// The run of \a group on this instance, or null.
    Run* FindRun(ObjectGuid group);
    /// Whether \a bot holds a place in a run of this instance.
    bool HasMember(ObjectGuid bot) const;
    /// The run \a bot holds a place in, or null (no place, or its run is gone).
    Run* FindMemberRun(ObjectGuid bot);
    bool Empty() const { return Runs.empty(); }
    /// The groups that hold a run here.
    std::vector<ObjectGuid> RunGroups() const
    {
        std::vector<ObjectGuid> groups;
        for (auto const& run : Runs)
            groups.push_back(run.first);
        return groups;
    }

    // ---- the run lifecycle ------------------------------------------------------------------------------------

    /// The run of \a bot's group on the instance \a bot stands on, created on first sight, and \a bot's place in
    /// it. A group whose run lives on another instance (it moved) has that run moved here. Called on the instance
    /// map's worker from `UpdateBot`, with no controller held. The returned reference is valid
    /// while \a lock is held.
    static Run* EnsureRun(Player* bot, Group* group, std::shared_ptr<BotInstanceController>& controller, Lock& lock);

    /// Drop \a guid's place in its run, wherever that run lives (the bot may have left the instance); the run
    /// ends - and writes its summary line - when no member of its group is still in it. Takes the controller the
    /// registry indexes \a guid to; called with no controller held.
    static void LeaveRun(ObjectGuid guid, Player* bot);

    /// End \a run: its summary row, the metrics report, every member's place and nav state, and the run itself.
    /// Releases the controller from the registry once it holds no run. \a run must not be used after this call.
    void EndRun(Run& run, std::string const& why, Player* by = nullptr);

    /// The instance map's tick (its worker, end of `InstanceMap::Update`): plans the kick orders of the runs' parties
    /// (`BotRotationMgr::PlanKickOrders`), their tactic orders (`BotRotationMgr::PlanTacticOrders`) and their group cooldown
    /// orders (`BotRotationMgr::PlanCooldownOrders`) and their external orders (`BotRotationMgr::PlanExternalOrders`) and dispel orders (`BotRotationMgr::PlanDispelOrders`) and soak orders (`BotSoakOrders::Plan`) and walk-out and stand orders (`BotPositionOrders::Plan`) and tank orders (`BotTankOrders::Plan`) and the damage dealers' target orders (`BotAI::PlanTargetOrders`) and the battle res and personal defensive orders (`BotRotationMgr::PlanResourceOrders`) and the keystone start's orders (`BotKeystoneOrders::Plan`) and the guide boons' orders (`BotBoonOrders::Plan`) and the dungeon gates' orders (`BotGateOrders::Plan`) and the crowd control holds' orders (`BotHoldOrders::Plan`) and the pull orders (`BotPullerOrders::Plan`) and the enemy forces' orders (`BotForcesOrders::Plan`) and the carry decisions (`BotCarryOrders::Plan`) and the pull walk's orders (`BotPullApproachOrders::Plan`) and the pull chain's orders (`BotPullChainOrders::Plan`) and the death and wipe recovery's orders (`BotRecoveryOrders::Plan`) and the preparation's orders (`BotPrepOrders::Plan`) and the shelter orders (`BotShelterOrders::Plan`) and the nav-link crossings' orders (`BotCrossOrders::Plan`), and closes the runs whose party is gone, throttled to one check every two seconds.
    void Update(InstanceMap* map, uint32 diff);

    // ---- the dungeon run --------------------------------------------------------------------------------------
    //
    // A bot whose LFG state is `dungeon` and that stands on that dungeon's own map (or a member of a staged group on its
    // instance map) is in a run, keyed by its group. The party's tank is the march anchor: the other members follow it
    // and it follows nobody. `UpdateBot` is each member's tick in the run: it keeps the run's book (members, pulls,
    // kills, deaths) and hands the tick to the lanes in their order of precedence, the tank's ending with the puller.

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
    static void UpdateBot(Player* bot, uint32 diff, bool movementOverridden, bool& mayHoldRunPlace);

    /// Forget a bot (it logged out): its membership and its alive flag go with
    /// it, so the run stops counting a bot that is gone. Its walk-in record goes too (`BotWalkInOrders`).
    static void StopBot(ObjectGuid guid);
    /// How many teardown-tagged members still hold \a guid (its place in a run, through the registry, its walk-in record
    /// and its record in the crossing lane of any instance); \a kept receives the kept-tagged ones. The
    /// registry, then one controller at a time, never nested.
    static std::size_t CountRunBotState(ObjectGuid guid, std::size_t& kept);

    /// Whether `bot` is a member of a driven dungeon run:
    /// `Bot.Dungeon.Goal.Enabled`, an LFG state of `dungeon`, a group, and the
    /// map it stands on being that group's own dungeon.
    static bool IsDrivingRun(Player* bot);

    /// Whether `group` is a driven run right now - the question
    /// the LFG sweep asks before it calls a party an abandoned, persisted run.
    /// A group this process drives is not abandoned whatever its `lfg_data` row
    /// says: the all-bot self-queue forms its own run, a reused LFG-group guid can
    /// still carry a stale `IsRestoredFromDB` claim, and a party that pauses to
    /// gather stands still for longer than `Bot.Dungeon.StuckSeconds` without
    /// being abandoned at all.
    static bool IsDrivingGroup(ObjectGuid group);

    /// Whether `bot`'s group holds a live driven run on the map the bot
    /// stands on (the run's own map and the finder's dungeon map for the bot). A bot of such a
    /// run leaves it only through the run's departure (`BotLfgMgr::QueueLeaveDungeonRun`),
    /// never by walking into the instance's exit teleport trigger.
    static bool HoldsRunOnMap(Player* bot);

    /// The instance id of `group`'s run (0 = no run, or no member seen on its map yet): the join key of
    /// the structured log's Group rows written outside the run.
    static uint32 GetRunInstanceId(ObjectGuid group);

    /// The finder sweep ends `group`'s driven run (`no_human`): latch it and write the run's one
    /// `Group.run.end` row now, with the run's counts, before the members' departure rows. false = no driven run
    /// for the group (the sweep writes the row itself).
    static bool LatchRunEnd(ObjectGuid group, char const* endedBy, std::string const& why);

    /// Whether `group`'s driven all-bot run is not ending and `state` is one of the finder's re-queue states
    /// (role check, queued, proposal): the refill of a short run, which the run goes on through.
    static bool IsRefillState(Group* group, uint8 state);

    /// Whether `group` holds a driven run that is completing or has ended (`run.end` latched).
    static bool IsRunEnding(ObjectGuid group);

    /// The bot the party's march follows in `bot`'s run: the run's puller (the
    /// party's tank). nullptr when `bot` is not in a driven run, when it *is* the
    /// puller (it follows nobody - it is the one that walks), or when the party
    /// has no tank at all.
    static Player* GetMarchAnchor(Player* bot);

    /// Whether `bot` is the puller of the run it is in.
    static bool IsMarchAnchor(Player* bot);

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
    static std::vector<RunStatus> GetRuns();

    // ---- InstanceMap hooks --------------------------------------------------------------------------------------
    static void OnInstanceMapUpdate(InstanceMap* map, uint32 diff);
    static void OnInstanceMapUnload(InstanceMap* map);

    // ---- coordination boards; every access requires the controller's lock --------------------------------------
    BotEncounterBoard& EncounterBoard() { return *_encounterBoard; }
    BotTimeline::Board& TimelineBoard() { return _timelineBoard; }
    BotKickBoard& KickBoard() { return *_kickBoard; }
    BotCooldownBoard& CooldownBoard() { return *_cooldownBoard; }
    BotPositionBoard& PositionBoard() { return *_positionBoard; }
    /// The instance's one order board: every kind's records (`BotOrder::Board`).
    BotOrder::Board& OrderBoard() { return _orderBoard; }
    /// The records of one kind on the order board, with that kind's own state.
    BotKickPlan::Lane KickLane();
    BotTacticPlan::Lane TacticLane();
    BotCooldownPlan::Lane CooldownLane();
    BotExternalPlan::Lane ExternalLane();
    BotDispelPlan::Lane DispelLane();
    BotSoakPlan::Lane SoakLane();
    BotPositionPlan::Lane PositionLane();
    BotTargetBoard& TargetBoard() { return *_targetBoard; }
    BotPullPlanBoard& PullPlanBoard() { return *_pullPlanBoard; }
    /// Has the target lane planned in this map update instead of at its next interval.
    void PlanTargetsNow();
    BotTargetPlan::Lane TargetLane();
    /// The dungeon gate lane's state (`BotGateOrders`): each run's gate; its orders are on the order board.
    BotGateState& GateState() { return *_gateState; }
    /// The hold lane's state (`BotHoldOrders`); its orders are on the order board.
    BotHoldState& HoldState() { return *_holdState; }
    /// The passage lane's state (`BotPassageOrders`): each run's passage; its orders are on the order board.
    BotPassageState& PassageState() { return *_passageState; }
    /// The puller lane's state (`BotPullerOrders`): each run's pick; its orders are on the order board.
    BotPullerState& PullerState() { return *_pullerState; }
    /// The pull chain lane's state (`BotPullChainOrders`); its orders are on the order board, the chain itself is `Run::Chain`.
    BotPullChainState& PullChainState() { return *_pullChainState; }
    /// The enemy forces lane's state (`BotForcesOrders`): each run's reading and changes to its route; its orders are on the order board.
    BotForcesState& ForcesState() { return *_forcesState; }
    /// The tank lane's state (`BotTankOrders`); its orders are on the order board.
    BotTankOrders::State& TankState() { return *_tankState; }
    /// The state of the time after a tank's death (`BotAfterTankOrders`), per run.
    BotAfterTankState& AfterTankState() { return *_afterTankState; }
    /// The answer to prisons that hold members (`BotRootOrders`), per run.
    BotRootState& RootState() { return *_rootState; }
    /// The patrol lane's state (`BotPatrolOrders`): each member's stand off a patrol's path, per run.
    BotPatrolState& PatrolState() { return *_patrolState; }
    /// The preparation lane's state (`BotPrepOrders`): each run's first gather; its orders are on the order board.
    BotPrepState& PrepState() { return *_prepState; }
    /// The shelter lane's state (`BotShelterOrders`), per run; its orders are on the order board.
    BotShelterOrdersState& ShelterState() { return *_shelterState; }
    /// The place lane's state (`BotPlaceOrders`), per run: its danger map; its orders are on the order board.
    BotPlaceState& PlaceState() { return *_placeState; }
    /// The nav-link crossing lane's state (`BotCrossOrders`): each member's hop, approach and link cooldowns, and each run's use
    /// link; its orders are on the order board.
    BotCrossState& CrossState() { return *_crossState; }
    BotResourceBoard& ResourceBoard() { return *_resourceBoard; }
    BotBattleResPlan::Lane BattleResLane();
    BotDefensivePlan::Lane DefensiveLane();
    BotLustPlan::Lane LustLane();
    /// The gather capacity lane's state (`BotGatherCapacity`): each party's damage and sustain model and its open decision.
    BotGatherBoard& GatherCapacity() { return *_gatherCapacity; }

    // ---- the leader and the chat view ---------------------------------------------------------------------------------
    /// The leader of one run's group: a bot tank, else a bot healer (lowest guid among equals), chosen at the run's start
    /// and again when it dies or leaves; and the humans of the group on the instance.
    struct ChatParty
    {
        ObjectGuid Leader;
        std::string LeaderName;
        char const* LeaderRole = "";
        std::vector<std::string> Humans;
        BotOrderChat::View View;
        uint32 Posted = 0;          // lines posted
        uint32 Noted = 0;           // order changes described for it
    };
    /// The chat party of \a group, or null (no run here, or not checked yet).
    ChatParty const* FindChatParty(ObjectGuid group) const;
    /// Notes an announcement of \a group's run (not an order) for its leader to post: \a label heads the line and \a text
    /// follows it ("Pull", "Vorgufen pulls the next pack"). \a latest: the text states the label's current state and replaces its pending announcements ("Wipe: ready" over
    /// "Wipe: recovering"). Posted only while a human is in the group; one that waits for a human expires.
    void NoteAnnouncement(ObjectGuid group, std::string label, std::string text, uint8 priority, bool latest);
    /// Whether a human is a member of a run's group on this instance (the chat view is on).
    bool HumanPresent() const { return _chatHuman; }

private:
    friend class BotPullerOrders;

    /// The party's tank in `bot`'s run: the finder's role for this run, else the
    /// specialization's (`BotLfgMgr::IsPartyTank`). nullptr when `bot` is not in a
    /// driven run, or when the party has no tank at all - which is why a party
    /// with no tank advances nowhere, and says so.
    static Player* ResolvePuller(Player* bot);

    /// Keep the run's map/dungeon/puller and its members up to date, count the
    /// deaths the party took, and log the run's start line once.
    static void SyncRun(BotInstanceController& controller, Player* bot, Run& run, uint32 now);

    /// Whether `member` is still *in* `run`: on its map and in the finder's dungeon
    /// state, or - while the run is ending - in the finished state the core flips
    /// it to the moment the dungeon is completed. This is the question `LeaveRun`
    /// and `Update` close a run on.
    static bool MemberStillInRun(Player* member, Run const& run);

    /// The tankless bound. An all-bot run in which no member of the group
    /// is the party's tank (`BotLfgMgr::IsPartyTank`) for `BOT_DUNGEON_TANKLESS_SECONDS`
    /// ends through the run's own departure (`BotLfgMgr::QueueLeaveDungeonRun`): it can
    /// never pull (`ResolvePuller`), and the bots are free to queue again.
    /// @return true when the run was left (`run` must not be touched again).
    static bool UpdateTankless(Player* bot, Run& run, uint32 now);

    /// One line naming the landing point and every fightable creature whose own
    /// aggro radius already contains it (diagnostic): with one
    /// of those, "nobody aggros on entry" cannot be achieved by behaviour at all
    /// and the entrance coordinate is what has to change - the log says so rather
    /// than implying the settle covers it.
    static void LogEntryPocket(Player* bot, Run const& run);

    /// Close every run whose party no longer holds a member in it (`MemberStillInRun`).
    void CloseGoneRuns(char const* gone);
    /// Add \a bot to \a group's run here (the run exists), indexing it in the registry.
    void AddMember(ObjectGuid bot, ObjectGuid group);
    /// Drop \a bot's place here; returns its run's group guid, or empty when it had none.
    ObjectGuid RemoveMember(ObjectGuid bot);
    /// The leaders and humans of the runs' groups (once a second), then the chat lines of the order changes seen since the
    /// last tick, posted by each group's leader while a human is a member.
    void UpdateChat(InstanceMap* map, uint32 now);
    void RefreshLeaders(InstanceMap* map);
    /// The chat item of one order change, or none (a change no person acts on).
    std::optional<BotOrderChat::Item> Describe(BotOrder::Change const& change, uint32 now) const;

    uint32 const _instanceId;
    uint32 const _mapId;
    mutable std::recursive_mutex _mutex;
    uint32 _nextCloseMs = 0;

    // A bot's place is dropped by `LeaveRun` (`StopBot` at logout) and `EndRun`.
    std::map<ObjectGuid, std::unique_ptr<Run>> Runs;   // bot-state: lock _mutex
    std::map<ObjectGuid, ObjectGuid> BotRun;  // bot-state: lock _mutex

    // The boards, under _mutex. The planners' are held by pointer: this header names their types without the planners' headers.
    // They are dropped with the controller (its last run ended, or the instance unloaded);
    // a bot's kick board entries (rank, step-in walk, engage clock) also by `LeaveRun` and `BotRotationMgr::StopBot`.
    std::unique_ptr<BotEncounterBoard> const _encounterBoard;
    BotTimeline::Board _timelineBoard;
    std::unique_ptr<BotKickBoard> const _kickBoard;
    std::unique_ptr<BotCooldownBoard> const _cooldownBoard;
    std::unique_ptr<BotExternalBoard> const _externalBoard;
    std::unique_ptr<BotDispelBoard> const _dispelBoard;
    std::unique_ptr<BotSoakBoard> const _soakBoard;
    std::unique_ptr<BotPositionBoard> const _positionBoard;
    std::unique_ptr<BotTargetBoard> const _targetBoard;
    std::unique_ptr<BotPullPlanBoard> const _pullPlanBoard;
    std::unique_ptr<BotGateState> const _gateState;
    std::unique_ptr<BotHoldState> const _holdState;
    std::unique_ptr<BotPassageState> const _passageState;
    std::unique_ptr<BotPullerState> const _pullerState;
    std::unique_ptr<BotPullChainState> const _pullChainState;
    std::unique_ptr<BotForcesState> const _forcesState;
    std::unique_ptr<BotTankOrders::State> const _tankState;
    std::unique_ptr<BotPatrolState> const _patrolState;
    std::unique_ptr<BotAfterTankState> const _afterTankState;
    std::unique_ptr<BotRootState> const _rootState;
    uint32 _rootLastPlanMs = 0;
    std::unique_ptr<BotPrepState> const _prepState;
    std::unique_ptr<BotShelterOrdersState> const _shelterState;
    std::unique_ptr<BotPlaceState> const _placeState;
    std::unique_ptr<BotResourceBoard> const _resourceBoard;
    std::unique_ptr<BotGatherBoard> const _gatherCapacity;
    BotOrder::Board _orderBoard;
    std::atomic<bool> _registered{ false };
    std::unique_ptr<BotCrossState> const _crossState;
    // When the keystone lane (`BotKeystoneOrders`) and the boon lane (`BotBoonOrders`) last planned, getMSTime().
    uint32 _keystoneLastPlanMs = 0;
    uint32 _paceLastPlanMs = 0;
    uint32 _boonLastPlanMs = 0;
    uint32 _pullWalkLastPlanMs = 0;
    // When the recovery lane (`BotRecoveryOrders`) last planned, getMSTime().
    uint32 _recoveryLastPlanMs = 0;
    // The chat view, under _mutex: the parties by group guid, the order changes waiting to be described (taken only while
    // a human is present), the throttle's limits and the next leader check.
    std::map<ObjectGuid, ChatParty> _chatParties;   // bot-state: kept _mutex group-keyed chat view, dropped when its run ends
    std::vector<BotOrder::Change> _chatInbox;
    std::vector<std::pair<ObjectGuid, BotOrderChat::Item>> _chatNotices;   // announcements waiting for the next tick
    BotOrderChat::Config _chatConfig;
    bool _chatEnabled = true;
    bool _chatHuman = false;
    uint32 _chatCheckMs = 0;
};

/// The controllers by instance id, and two indexes: each bot and each group to the instance whose controller holds
/// its run. Owned by `BotMgr`. Its mutex is taken only to find, insert or remove; a caller locks the controller it
/// got only after the registry's mutex is released, and holds the `shared_ptr` while it uses the controller, so a
/// controller released meanwhile stays alive until that caller is done.
class TC_GAME_API BotInstanceRegistry
{
public:
    std::shared_ptr<BotInstanceController> Find(uint32 instanceId) const;
    std::shared_ptr<BotInstanceController> FindForBot(ObjectGuid bot) const;
    /// `FindForBot`, and the generation the answer was read at (under the same lock).
    std::shared_ptr<BotInstanceController> FindForBot(ObjectGuid bot, uint64& generation) const;
    /// Bumped by every change that can change a `FindForBot` answer (a bot indexed or unindexed, a controller created
    /// or removed), so an answer read at an unchanged generation is still the registry's answer.
    uint64 Generation() const { return _generation.load(std::memory_order_acquire); }
    std::shared_ptr<BotInstanceController> FindForGroup(ObjectGuid group) const;
    std::shared_ptr<BotInstanceController> GetOrCreate(uint32 instanceId, uint32 mapId);
    /// Remove \a controller (only if it is still the one registered for its instance) and its index entries.
    void Remove(BotInstanceController const* controller);
    std::vector<std::shared_ptr<BotInstanceController>> All() const;

    void IndexBot(ObjectGuid bot, uint32 instanceId);
    /// Forget \a bot's index entry when it still points at \a instanceId.
    void UnindexBot(ObjectGuid bot, uint32 instanceId);
    void IndexGroup(ObjectGuid group, uint32 instanceId);
    void UnindexGroup(ObjectGuid group, uint32 instanceId);
    std::size_t CountBot(ObjectGuid bot) const;

private:
    void Bump() { _generation.fetch_add(1, std::memory_order_acq_rel); }

    mutable std::mutex _mutex;
    std::atomic<uint64> _generation{ 1 };
    std::unordered_map<uint32, std::shared_ptr<BotInstanceController>> _byInstance;
    std::unordered_map<ObjectGuid, uint32> _botInstance;     // bot-state: lock _mutex
    std::unordered_map<ObjectGuid, uint32> _groupInstance;   // bot-state: lock _mutex
};

/// A run reached through the registry: the controller (kept alive), its lock and the run, for as long as this
/// object lives. Empty when there is no run, or when the controller could not be taken because this thread already
/// holds another one (see `BotInstanceController::Lock`).
class TC_GAME_API BotRunRef
{
public:
    using Run = BotInstanceController::Run;

    BotRunRef() = default;
    BotRunRef(BotRunRef&&) noexcept = default;
    BotRunRef& operator=(BotRunRef&&) noexcept = default;

    /// The run \a bot holds a place in. Inside \a bot's own `TickScope`, while the registry's index is unchanged, the
    /// controller comes from the scope's lookup instead of the registry, and it is not locked again when this thread
    /// already holds it; the run and the membership are read from the controller at every call either way.
    static BotRunRef OfBot(ObjectGuid bot);
    /// The run of \a group.
    static BotRunRef OfGroup(ObjectGuid group);

    explicit operator bool() const { return _run != nullptr; }
    Run* operator->() const { return _run; }
    Run& operator*() const { return *_run; }
    Run* Get() const { return _run; }
    /// \a bot (`OfBot`) holds a place in a run of the controller, whether or not that run is still there.
    bool Member() const { return _member; }
    BotInstanceController* Controller() const { return _controller ? _controller.get() : _borrowed; }

    /// One registry lookup of \a bot's controller for the bot's instance work of one tick: `OfBot(bot)` answers from
    /// it until the scope ends or the registry's index changes. The controller is kept alive, and from its first `Lock` on
    /// it stays taken until the scope ends or the thread asks for another one. The members of a party update on one map
    /// thread and the world thread waits for the map threads, so nobody waits for it but a bot that left the instance. No
    /// mutex may be held where a controller is asked for that a turn takes without one. A scope opened while one is open on
    /// this thread is inert.
    class TC_GAME_API TickScope
    {
    public:
        explicit TickScope(ObjectGuid bot);
        ~TickScope();
        TickScope(TickScope const&) = delete;
        TickScope& operator=(TickScope const&) = delete;

    private:
        bool _owner = false;
    };

private:
    // Declared in this order so the lock is released before the controller can be freed.
    std::shared_ptr<BotInstanceController> _controller;
    BotInstanceController::Lock _lock;
    // A controller this thread already holds through an enclosing lock (the per-tick view): neither kept nor locked.
    BotInstanceController* _borrowed = nullptr;
    Run* _run = nullptr;
    bool _member = false;
};

/// The controller of one instance, kept alive and locked by this thread for as long as this object lives. Empty when
/// the instance has no controller, or when this thread holds another controller and this one is busy.
class TC_GAME_API BotControllerRef
{
public:
    BotControllerRef() = default;
    BotControllerRef(BotControllerRef&&) noexcept = default;
    BotControllerRef& operator=(BotControllerRef&&) noexcept = default;

    /// The controller of instance \a instanceId (0: none).
    static BotControllerRef OfInstance(uint32 instanceId);
    /// The controller of the instance map \a object stands on.
    static BotControllerRef OfObject(WorldObject const* object);

    explicit operator bool() const { return _lock.Owns(); }
    BotInstanceController* operator->() const { return _controller.get(); }
    BotInstanceController& operator*() const { return *_controller; }

private:
    // Declared in this order so the lock is released before the controller can be freed.
    std::shared_ptr<BotInstanceController> _controller;
    BotInstanceController::Lock _lock;
};

/// One coordination board, locked: the controller's copy when \a controller holds one, the process-wide \a global
/// under \a globalMutex otherwise (the rule in `BotInstanceController`'s comment). No reference into the board may
/// outlive this object.
template <class Board>
class BotBoardRef
{
public:
    BotBoardRef(BotControllerRef controller, Board& (BotInstanceController::*pick)(), std::mutex& globalMutex, Board& global)
        : _controller(std::move(controller))
    {
        if (_controller)
            _board = &((*_controller).*pick)();
        else
        {
            _globalLock = std::unique_lock<std::mutex>(globalMutex);
            _board = &global;
        }
    }
    BotBoardRef(BotBoardRef&&) noexcept = default;
    BotBoardRef& operator=(BotBoardRef&&) noexcept = default;

    Board* operator->() const { return _board; }
    Board& operator*() const { return *_board; }
    /// The controller whose copy this is (null: the process-wide copy).
    BotInstanceController* Controller() const { return _controller ? &*_controller : nullptr; }
    /// The controller's copy (false: the process-wide copy, whose mutex this object holds).
    bool Controlled() const { return static_cast<bool>(_controller); }

private:
    BotControllerRef _controller;
    std::unique_lock<std::mutex> _globalLock;
    Board* _board = nullptr;
};

#endif // TRINITYCORE_BOT_INSTANCE_CONTROLLER_H
