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
#include "Define.h"
#include "ObjectGuid.h"
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

class Group;
class Player;
class Unit;
struct BotDungeonRun;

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

    /// Load `world.instance_event_summoned` (map, entry, source_script): the bosses
    /// a run's full clear excludes, because the instance script summons them and no
    /// static spawn places them. Called once at world init (`BotMgr::Initialize`,
    /// beside the guide routes, for the same reason - the table is a fact about
    /// instance maps, not about a run), public for that call.
    void LoadEventSummoned();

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
    /// checkable, the way every SQL fix row carries its own.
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

    /// The tankless bound. An all-bot run in which no member of the group
    /// is the party's tank (`BotLfgMgr::IsPartyTank`) for `BOT_DUNGEON_TANKLESS_SECONDS`
    /// ends through the run's own departure (`BotLfgMgr::QueueLeaveDungeonRun`): it can
    /// never pull (`ResolvePuller`), and the bots are free to queue again.
    /// @return true when the run was left (`run` must not be touched again).
    bool UpdateTankless(Player* bot, Run& run, uint32 now);

    /// One line naming the landing point and every fightable creature whose own
    /// aggro radius already contains it (diagnostic): with one
    /// of those, "nobody aggros on entry" cannot be achieved by behaviour at all
    /// and the entrance coordinate is what has to change - the log says so rather
    /// than implying the settle covers it.
    void LogEntryPocket(Player* bot, Run const& run) const;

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
    /// Lock order: controller -> BotCombatMetrics::_mutex -> the loaded tables' locks (`g_routeTablesLock` in
    /// BotPullerOrdersRoute.cpp, `g_chainTablesLock` in BotPullChainOrders.cpp); nothing that holds the
    /// metrics mutex calls back into this manager (BotCombatMetrics takes IsDrivingRun *before* its lock).
    friend class BotInstanceController;
    friend class BotWayOrders;
    friend class BotPullerOrders;
    friend class BotPullApproachOrders;
    friend class BotPatrolOrders;
    friend class BotGatherCapacity;
    friend class BotRecoveryOrders;
    friend class BotOfferingOrders;
    friend class BotPrepOrders;
    /// The event-summoned bosses of every map that has rows in
    /// `world.instance_event_summoned` (map id -> the rows). Loaded once, read by
    /// `FullClear`.
    std::map<uint32, std::vector<EventSummonedBoss>> _eventSummoned;

};

#define sBotDungeonMgr BotDungeonMgr::instance()

#endif // TRINITYCORE_BOT_DUNGEON_MGR_H
