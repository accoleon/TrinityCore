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

#ifndef TRINITYCORE_BOT_QUEST_MGR_H
#define TRINITYCORE_BOT_QUEST_MGR_H

#include "BotEventLog.h"
#include "BotRouter.h"
#include "BotTravelTrip.h"
#include "BotSteer.h"
#include "BotHuntDanger.h"
#include "BotTargetMgr.h"
#include "Define.h"
#include "ObjectGuid.h"
#include "Position.h"
#include "QuestDef.h"
#include <atomic>
#include <functional>
#include <map>
#include <mutex>
#include <optional>
#include <shared_mutex>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace BotConsumables { enum class Category : uint8; }

class Creature;
class GameObject;
class Item;
struct BotRouteCursor;
namespace BotQuestDetail
{
    struct BotCreatureSpawnPoint;
}
class AuraEffect;
class Player;
struct BotGuideRoute;
struct BotGuideStep;
struct BotGuideStepJump;
struct AreaTriggerSpawn;
class Quest;
class SpellInfo;
class TransportBase;

/// Drive `WorldSession::HandleGameobjectReportUse` for \a go as a client does after it uses the object (BotQuestMgr.cpp).
void BotReportGameObjectUse(Player* bot, GameObject const* go);

/// A space-separated list of unsigned ids (a word that is not one is skipped).
TC_GAME_API std::vector<uint32> ParseBotIdList(std::string const& text);
/// `map x y z [o]` -> \a out; false when fewer than four numbers.
TC_GAME_API bool ParseBotFastForwardDest(std::string const& text, WorldLocation& out);

/// Questing controller (M2) for server-side bots.
///
/// A bot with `BotGoal::Questing` walks a route selected from the compiled
/// Zygor guide data (`BotGuideMgr` / `characters.bot_guide_step`). Each step is
/// executed with the ordinary server APIs: move with the MotionMaster, accept /
/// turn in through the real quest-giver handlers (synthetic packets, like the
/// party-invite path), and kill objective creatures with `Player::Attack`.
///
/// The Zygor compiler flattens the guide's conditional branches, so a step
/// group can contain one variant per class/race. The controller skips variants
/// it cannot use (`CanTakeQuest`, quest not on log) and a per-step watchdog
/// abandons steps the server cannot execute (client scenes, item use, ...).
///
/// Ticked from `BotAI::UpdateAI` (the normal `Player::Update()` ->
/// `Unit::AIUpdateTick()` path).
class TC_GAME_API BotQuestMgr
{
public:
    static BotQuestMgr* instance();

    /// Drives the core's own quest-giver handlers on \a giver for \a questId: accepts the quest when the bot has it
    /// not yet, then turns it in when it is complete. @return the bot's quest status afterwards.
    static QuestStatus TakeQuestFromGiver(Player* bot, Creature* giver, uint32 questId);

    /// The credit sources (or the undeliverable text) of each open MONSTER objective of \a questId.
    static std::string DescribeObjectiveCredit(Player* bot, uint32 questId);

    /// The attempt, trip and guide step an event for this bot belongs to (0, 0, -1 = none).
    void EventSpanOf(ObjectGuid guid, uint64& attempt, uint64& trip, int64& step) const;

    /// Holds the bot's route until the delayed teleport (spell effect 15) of the gameobject it just used has landed.
    void HoldForDelayedTeleport(Player const* bot, GameObject const* go);

    /// Whether the target layer ran for this bot just now - while it does it owns the
    /// victim, and the rotation's own self-defence stands down.
    bool TargetLayerOwns(Player* bot) const;

    /// The `.bots target` read-out (empty when the bot has no quest state).
    std::string DescribeTargetLayer(Player* bot) const;
    /// `.bots target <name> leave` - the target layer's leaving phase, started by hand.
    bool ForceLeave(Player* bot, std::string& error);

    /// The quest \a quest is blocked on for \a bot - its unsatisfied `PrevQuestID`,
    /// breadcrumb target or dependent previous quest (`NextQuestID`) - or 0 when none is
    /// unsatisfied. Among the dependent previous quests, one with a step of \a route below
    /// \a beforeStep is preferred. Shared with `BotGuideMgr::OpeningPrerequisiteBlock`.
    static uint32 GetBlockingPrerequisite(Player* bot, Quest const* quest, BotGuideRoute const* route = nullptr,
        uint32 beforeStep = UINT32_MAX);

    /// The quest on \a quest's unsatisfied `PrevQuestID` chain that \a bot can never be
    /// offered (its race/class mask excludes the bot), or 0. A quest behind one is another
    /// race's or class's variant: the controller skips it, and a guide does not open with it.
    static uint32 NeverOfferedPrerequisiteHead(Player* bot, Quest const* quest);

    BotQuestMgr(BotQuestMgr const&) = delete;
    BotQuestMgr(BotQuestMgr&&) = delete;
    BotQuestMgr& operator=(BotQuestMgr const&) = delete;
    BotQuestMgr& operator=(BotQuestMgr&&) = delete;

    /// Advance the bot's guide route by one tick. No-op for bots that are dead,
    /// off-world, have no route for their race/class/level, or whose route is
    /// held because the bot is standing inside an instance (see
    /// `HoldsRouteInInstance`).
    /// \a nextActionMs (optional) is set to when the action throttle next lets a step run, once the call reaches it.
    void UpdateBot(Player* bot, uint32 diff, uint32* nextActionMs = nullptr);

    /// True while the bot must not run its guide route because it is inside an
    /// instance that is not its guide's own map - the Dungeon Finder put it
    /// there. The route's guide points are world coordinates:
    /// executed from inside a dungeon the movement generator aims off-map, the
    /// core clamps the point to the instance's own terrain, so the bot walks
    /// into the entrance wall while the step watchdogs give quests up, skip
    /// their successors and advance the persisted cursor over steps that were
    /// never executed.
    ///
    /// While this holds, `UpdateBot` writes no cursor, moves the bot nowhere and
    /// skips or abandons no step, so the route survives the instance untouched
    /// and resumes at the very same step on the way out. `BotAI` asks the same
    /// question and lets the bot behave as a party member (follow the group
    /// leader) instead of questing.
    ///
    /// **The test** is: the bot's map is instanceable (`Map::Instanceable()`,
    /// i.e. the map's own `Map.db2` `InstanceType` is dungeon, raid, scenario,
    /// battleground or arena) *and* the bot's own guide is not for that map.
    ///
    ///   * Nothing else can be affected. Phasing (`PhasingHandler`) and Chromie
    ///     Time are per-player state: neither changes a map's `InstanceType` nor
    ///     the bot's `MapId`, so a bot questing in a phased open-world zone is
    ///     always on a `MAP_COMMON` map and is never held.
    ///   * The second half is not dead weight: an instanceable map *is*
    ///     legitimate questing ground when the bot's guide targets it, and the
    ///     compiled Zygor data has such guides (Demon Hunter Starter runs in
    ///     Vault of the Wardens, the garrison follower guides in Proving
    ///     Grounds, the Emerald Dream campaign partly in the Emerald Nightmare).
    ///     A bot that resumed one of those inside its map keeps questing.
    ///
    /// Not const: answering it may load the bot's route once (`EnsureStarted`),
    /// which is what makes both halves of that test exact rather than
    /// "instanceable and no route loaded yet".
    bool HoldsRouteInInstance(Player* bot);

    /// The open-world assist's route yield. While the hold is
    /// taken `UpdateBot` returns before it moves the bot, skips or abandons a step or
    /// writes the cursor, so the party assist owns the bot's movement. The step's wall-clock
    /// accumulators (`BudgetStartedMs`, the travel plan / retreat / engage-hold starts) are
    /// shifted forward by the held duration on release, so the held interval is not
    /// charged to the step and the same step resumes with the budget it had. Both
    /// edges are logged once with the held ms. Idempotent.
    void HoldRoute(Player* bot, uint32 now);
    void ReleaseRoute(Player* bot, uint32 now);
    bool IsRouteHeld(Player* bot) const;

    /// GM staging (`.bots sim turnin`): add + complete \a questId on \a bot if needed, then run the real
    /// turn-in (`SendQuestReward`, with its sell-and-retry) against the nearest quest ender in interaction
    /// range. \a outcome receives the result text. @return true when the quest ended up REWARDED.
    bool SimTurnIn(Player* bot, uint32 questId, std::string& outcome);

    /// True while the "resting before opening the fight" gate holds this bot: the gate
    /// ran within the last few action ticks. Feeds the rotation DSL gate `resting`.
    bool IsResting(Player const* bot) const;
    /// The target layer's grab_and_go leaving phase holds (the rotation's `leaving` gate).
    bool IsLeaving(Player const* bot) const;
    /// The bot walks an approach lane (BotTargetMgr's `approach` situation): no mount.
    bool IsApproaching(Player const* bot) const;
    /// The bot flies because no walk leads there, on its trip's hop or on an approach (pending or in the air): the approach
    /// lane keeps its mount.
    bool BlockedWalkFlight(Player const* bot) const;
    /// A `rest ready` window is open (and fresh) - its rule holds the bot until it is
    /// `ready_for_combat`, whatever the rule's entry condition reads by then.
    bool IsReadyRestOpen(Player const* bot) const;
    /// What a ready bot still sits out - a current channel (Recuperate), Recuperate's heal
    /// aura, a food or a drink aura. A `rest ready` window closes only once none is left, so the
    /// rotation's `cancel_channel` rule (gated on `resting`) is asked first.
    bool RestAuraUp(Player const* bot) const;
    /// `.bots rest <bot> [seconds]` - open a rest window (health line = current health) and keep it
    /// fresh for \a seconds; the bot stands still and the rest closes through the normal `rest ended:` path.
    /// False when the bot has no quest state, or when the bot stands where the core deals it environmental
    /// damage and no safe point is in reach: \a refused then names the harm.
    bool ForceRest(Player* bot, uint32 seconds, std::string* refused = nullptr);
    /// `.bots moveto <bot> x y z [timeoutSec] [walk]`: the routed hop's mount and MoveToArriving, run on the bot's own
    /// update until arrived / blocked / timeout, with a navmesh-independent collision sample (Travel.moveto.hit,
    /// Travel.moveto.result). `walk` passes allowFly = false. Changes no goal, guide or route.
    bool UpdateMoveTo(Player* bot);
    /// `steer` skips the mount and TryFlyTo and calls BotSteer::MoveTo every tick (the control: a bot already flying).
    /// The bot is immune to NPCs for the run (UNIT_FLAG_IMMUNE_TO_NPC set on the first tick, the previous value
    /// restored on the result); a run that replaces a running one keeps the first run's saved value.
    bool StartMoveTo(Player* bot, float x, float y, float z, uint32 timeoutSec, std::string_view mode, std::string& error);

    /// The rotation's `use_item food|drink` used a consumable (\a spellId is its on-use spell);
    /// the rest window records it, and the `eating` / `drinking` gates read the aura of that spell.
    void NoteConsumable(Player* bot, BotConsumables::Category category, uint32 spellId);
    /// The DSL gates `eating` / `drinking` - the aura of the bot's last `use_item food` /
    /// `use_item drink` is on it.
    bool IsEating(Player const* bot) const;
    bool IsDrinking(Player const* bot) const;
    /// A food / drink aura: one that standing up ends (AuraInterruptFlags Standing).
    static bool IsSitAura(AuraEffect const* eff);

    /// True while the route holds a target of its own (a private `AttackTarget` that is
    /// still alive, or a pack retreat in progress): the assist must not
    /// override it.
    bool HoldsRouteTarget(Player* bot) const;

    /// True while the route's pack retreat is running. The rotation starts no cast-time or
    /// channelled spell then (the bot stands still to channel and the retreat's re-aim finds it blocked).
    bool IsRetreating(Player* bot) const;

    /// True while the route owns the bot's movement for a trip that must not be interrupted:
    /// a travel plan (taxi / portal / transit / teleport), a cross-map route trip, a flight
    /// or a transport ride.
    bool RouteInTransit(Player* bot) const;

    /// The cross-map trip of the questing route travel, offered to another goal
    /// (the Archaeology goal) without a guide route. Drives the same routed trip
    /// (`UpdateTravelPlan` each call) towards
    /// \a dest; call it every tick until it stops returning Travelling.
    enum class CrossMapTravel : uint8 { Arrived, Travelling, Failed };
    CrossMapTravel TravelToMap(Player* bot, WorldLocation const& dest);

    /// What a goal without a guide route (BotPreyMgr) works on: the target layer's hints, in place of a guide step's.
    struct GoalWork
    {
        uint32 Key = 0;                     // the creatures the layer gave up on stay excluded until it changes
        std::vector<uint32> Entries;        // the creatures the goal wants dead
        Optional<Position> Point;           // the one thing to reach and use: nothing is pulled on the way
        Optional<Position> Hunt;            // creatures of Entries stand around this point and are fought there
        Optional<Position> Grind;           // no thing to reach: ordinary enemies around this point are fought
        float GrindRadius = 0.0f;           // ... no farther than this from it, 0 = Bot.Questing.GrindRadius
        bool StandsGround = false;          // a fight that is lost by leaving it: no retreat
    };

    /// The quest tick's layers for a goal without a guide route, in the quest tick's order: rest, jump and hazard holds, the
    /// action throttle (\a nextActionMs: when the next call is due), a cast under way, the retreat, the fights, the loot. Drops a guide
    /// route a former goal left. True when a layer owns the tick; the goal acts on false only.
    bool UpdateGoalLayers(Player* bot, GoalWork const& work, uint32* nextActionMs);
    /// The kill credit of a Prey target that the guide's current step asks for, 0 = none: BotPreyMgr plays the hunt for it. Once a
    /// step asked, the answer stays until the quest has its credit and no hunt is under way.
    uint32 PreyCreditWanted(Player* bot);
    /// The guide a bot of the prey goal plays with the quest controller before the Hunt Table offers it a hunt: the unlock
    /// quests, then the first unfinished guide of the Midnight campaign. nullptr when nothing is left to play.
    static BotGuideRoute const* PreyUnlockRoute(Player* bot);
    static bool PreyUnlockWanted(Player* bot) { return PreyUnlockRoute(bot) != nullptr; }
    /// No hunt can be taken for that credit now: the guide goes on without it and asks again later.
    void PostponePreyCredit(Player* bot);
    /// The way to \a dest for such a goal, on this map or another: a routed trip, then the last yards walked. Call it every
    /// action tick until it stops returning Travelling. A trip that cannot be made returns Failed and never stops the bot.
    CrossMapTravel GoalTravel(Player* bot, WorldLocation const& dest, float arrivalYd, std::string& failure);
    /// The plan of that way, for a choice between destinations. Where the travel data knows no way between two places of one open
    /// world map (Silvermoon City, Eversong Woods and Zul'Aman have no borders in it), it is one straight hop, flown or walked.
    /// So it is for a bot that flies there sooner than by the known way, which can lead through a portal of another zone.
    BotRouterResult GoalRoute(Player* bot, WorldLocation const& dest) const;
    /// The seconds of a straight hop between two places of one map.
    static float GoalDirectSeconds(Player const* bot, Position const& from, Position const& to);
    /// Drops the goal's trip.
    void StopGoalTravel(Player* bot, char const* why);
    /// Walks to a point near the bot, never flies. True once within \a arrivalYd of it, on its floor.
    bool GoalWalk(Player* bot, Position const& pos, float arrivalYd);
    /// The nearest enemy the target layer would fight for GoalWork::Grind, within \a radius of \a center.
    Creature* GoalGrindEnemy(Player* bot, Position const& center, float radius);
    /// Rests in place until the bot is ready for combat with at least \a healthPct of its health. False when ready, or when it cannot rest here.
    bool GoalRest(Player* bot, uint8 healthPct);
    /// Turns a complete quest in from the quest log, as the client's "Complete Quest" button does for a quest without an ender.
    bool GoalTurnIn(Player* bot, uint32 questId);
    /// Takes \a questId off the quest log as a client's abandon does.
    bool GoalDropQuest(Player* bot, uint32 questId, std::string const& why) { return AbandonLogQuest(bot, questId, why); }

    /// Drop the per-bot state (called from BotMgr::LogoutBot).
    /// \a endedBy: what the bot's open segment ends as (`logout` | `shutdown`).
    void StopBot(ObjectGuid guid, char const* endedBy = "logout");
    /// How many teardown-tagged members still hold \a guid (`_states`, `_pendingGoalChange`, `_moveTo`,
    /// `_teleported`, `_stuckSnap`); \a kept receives the kept-tagged ones (`_stopped`). Each under its own lock.
    std::size_t CountBotState(ObjectGuid guid, std::size_t& kept) const;
    /// The per-update accounting. Classifies what \a bot does this update, adds the elapsed ms to that class,
    /// the 2D move to the odometer and keeps the bot's segment row. Called once per bot update from BotAI::UpdateAI.
    void UpdateActivity(Player* bot);

    /// The guide-step stops (`bot_stopped`). Boot: delete the rows another build
    /// wrote (Pool.park.released, count logged) and load the rest, except a `step_kills_bot` row whose bot
    /// was already released at the same guide/step/quest (`bot_stop_release`, one row per bot, written at
    /// that release, deleted by `.bots resume` and character delete): it is kept (Pool.park.kept). The pool does not log a stopped
    /// bot in; a manual `.bots login` brings it up idle (no route tick), stop kept.
    void LoadStoppedBots();
    /// One boot pass - every `character_bot_route` row without a `step_order` (a cursor
    /// written as a raw route index by an older build) gets the Zygor step of that index in the
    /// route as this boot loads it (the runtime's own filter: guide, the character's faction).
    /// Run it with the routes the cursors were written against, before a re-import.
    void ConvertRouteCursors();
    /// Boot: the routes the enabled bots' cursors name are loaded, so their first quest update finds them in memory.
    static void LoadCursorRoutes();
    /// Boot: the name of this build - the server's revision and the SQL its databases have applied. A quest whose try
    /// failed is tried again once the name differs.
    static void LoadCatchUpBuild();
    bool IsStepStopped(ObjectGuid guid) const;
    /// `.bots resume`: delete the stop row(s); the bot is auto-loginable again and retries the
    /// same step with a fresh budget. Returns how many stops were cleared.
    uint32 ResumeStopped(ObjectGuid guid, char const* why);
    uint32 ResumeAllStopped(std::vector<ObjectGuid>* cleared = nullptr, char const* why = "gm_resume");
    /// A teleport of \a guid completed (`BotMgr::AcknowledgeTeleport`, world thread). The bot's next routed-trip tick
    /// (`BotTravelMgr::UpdateTrip`) reads it: a teleport the trip did not plan ends the trip as `teleported`.
    /// \a shortHop: it moved the bot no farther than a movement spell (Blink) does.
    void NoteTeleport(ObjectGuid guid, bool shortHop);
    /// Read and clear the teleport notice of \a guid (map thread); \a shortHop receives the notice's own.
    bool TakeTeleport(ObjectGuid guid, bool* shortHop = nullptr);
    /// The bots `FailStep` queued for a logout (relog retry or stop); drained by
    /// `BotMgr::Update` on the world thread, where a logout is safe.
    /// The logouts queued from map threads, each with its `Pool.logout` reason (step_relog, step_stopped, route_stopped).
    std::vector<std::pair<ObjectGuid, char const*>> TakePendingLogouts();

    /// Called from the general BotAI corpse-recovery layer after a bot is
    /// resurrected, so the interrupted guide step gets a fresh watchdog budget.
    void OnBotResurrected(Player* bot);
    /// The bot was killed by \a killer: a step objective creature that kept most of its health counts an outmatched death.
    void NoteBotKilled(Player* bot, Unit* killer);

    /// The span ids, guide and step a Combat event of this bot carries (all zero / empty / -1
    /// when the bot has no quest state or route). \a deathsAtStep is the death count at the current step.
    struct CombatContext
    {
        uint64 Attempt = 0;
        uint64 Trip = 0;
        int64 Step = -1;
        std::string_view Guide;   // the route's key: the route outlives the update that asked
        uint32 QuestId = 0;
        uint32 DeathsAtStep = 0;
        bool Retreating = false;
    };
    CombatContext GetCombatContext(Player const* bot) const;
    /// Closes a retreat still open (death) with `Combat.retreat.end ended_by=<endedBy>`.
    void CloseRetreat(Player* bot, char const* endedBy);

    /// Human-readable frontier of the bot's route, e.g. "Human Starter@29/155"
    /// (the last segment of the guide key, the step being executed and the step
    /// count). Empty for a bot that follows no route. Used by `.bots list` and
    /// by the route-resume log.
    std::string GetFrontier(Player* bot) const;

    /// Persist the bot's frontier immediately, ignoring the write throttle.
    /// Called from BotMgr::LogoutBot (the bot is about to stop moving on its
    /// own), so the last few ticks of progress are never lost.
    void FlushRouteCursor(Player* bot);

    /// `.bots guide stage`: put an online bot on goal questing on \a key (empty: its current
    /// route) at the first row of Zygor step \a stepOrder, with the per-step state reset the way
    /// `EnterRoute` does, and persist the cursor through `SaveRouteCursor`. Returns false with
    /// \a error set when there is no bot, no such route or no such step. \a index is
    /// the resulting step index.
    bool StageAtStep(Player* bot, std::string const& key, uint32 stepOrder, std::string& error, uint32& index, std::string& usedKey,
        bool clearedStop = false, bool restage = false);
    /// The bot's route and the step_order of its cursor's step; false when it has no questing state or no route.
    bool GetRouteStep(ObjectGuid guid, std::string& key, uint32& stepOrder) const;
    /// A `.bots quest <bot> add|complete|reward|remove` within BOT_RESTAGE_WINDOW_MS of a `.bots guide stage`
    /// applies that stage again, so the staging lines' order never lets the skip pass carry the cursor past the
    /// staged step. False when there is no recent stage. \a note says where the cursor went.
    bool RestageAfterQuestEdit(Player* bot, uint32 questId, std::string& note);
    static constexpr uint32 BOT_RESTAGE_WINDOW_MS = 60000;

    /// `.bots router parity`: the router destination of every online bot with a routed trip, else a located current guide step.
    void CollectRouterParityTargets(std::vector<BotRouter::ParityTarget>& out) const;

private:
    BotQuestMgr() = default;
    ~BotQuestMgr() = default;

    struct RouteHistoryRead;

    /// The route and its cursor: the step, the start and park, the guide chain and its jumps, the route history row,
    /// the cursor save and the dwell tracking. Owned by BotQuestMgrRoute.cpp.
    struct RouteCursor
    {
        BotGuideRoute const* Route = nullptr;
        uint32 Step = 0;
        uint32 LastRunMs = 0;
        std::string StagedRouteKey;     // the last `.bots guide stage` (key, step_order, getMSTime())
        uint32 StagedOrder = 0;
        uint32 StagedMs = 0;
        uint32 DeathMs = 0;
        bool Started = false;
        uint32 ExitWaitStartMs = 0;
        bool Finished = false;
        uint32 FastForwardWaitMs = 0;
        bool FastForwardLogged = false;   // the zone intro gave the start's first quest (logged once)
        // How many times the whole route has been rewound to pick up quests
        // left unfinished when the route ended.
        uint32 RouteRewinds = 0;
        // How many guides the bot has chained through (Zygor `next`).
        uint32 RouteTransitions = 0;
        // Guides this bot ran to their end this session; excluded when a route
        // with no successor re-selects.
        std::vector<std::string> FinishedRoutes;
        /// This bot's deaths per route exit (`bot_route_history` rows with
        /// deaths, `goal_change` exits excluded), seeded by `EnsureStarted` and
        /// appended by `WriteRouteExit`. `DeadlyRoutes` reads them per selection.
        struct RouteDeathRow
        {
            std::string Key;
            uint8 LevelExit = 0;
            uint32 Deaths = 0;
        };
        std::vector<RouteDeathRow> RouteDeaths;
        /// The bot's played time when it reached each level (`bot_level_history`), read with its route history.
        std::map<uint8, uint32> StoredLevelPlayedS;
        /// The bot's histories on their way from the database (`ReadRouteHistory`).
        std::shared_ptr<RouteHistoryRead> HistoryRead;
        bool DeadlyFallbackLogged = false;

        // The per-route history row being accumulated (written to
        // `bot_route_history` at every route exit). Snapshots (Name..LastRewarded) are
        // refreshed each tick so a row can still be written from StopBot / a goal change,
        // where no Player is at hand.
        struct RouteHist
        {
            bool Open = false;
            std::string Name;
            uint8 Race = 0;
            uint8 Class = 0;
            std::string RouteKey;
            std::string Source;         // the route's guide source (bot_guide_step.source)
            uint32 MapId = 0;
            uint32 TotalSteps = 0;
            time_t EnteredUnix = 0;
            uint32 EnteredMs = 0;
            uint32 LastTickMs = 0;
            uint32 TravelMs = 0;
            uint64 TravelXp = 0;
            uint8 LevelEntry = 0;
            uint64 XpEntry = 0;
            uint8 LastLevel = 0;
            uint64 LastXp = 0;
            size_t RewardedEntry = 0;
            size_t LastRewarded = 0;
            uint32 Executed = 0;
            uint32 Accepted = 0;
            uint32 Deaths = 0;
            uint32 TransitionsAtEntry = 0;
        } Hist;
        /// The (route, step) whose |only/|future were last evaluated (once per entry).
        BotGuideRoute const* CondCheckedRoute = nullptr;
        uint32 CondCheckedStep = UINT32_MAX;
        /// A completion jump chosen by Advance when the cursor left its step (applied at the next
        /// ApplyStepJumps), and the guide a fired jump names (taken by the route-end transition).
        BotGuideRoute const* PendingJumpRoute = nullptr;
        BotGuideStepJump const* PendingJump = nullptr;
        uint32 PendingJumpFrom = 0;
        std::string JumpGuide;
        /// The current route was entered through the route-end transition (Zygor `next` chain or a
        /// step's `|next` jump), not selected; persisted with the cursor (`character_bot_route.chained`).
        bool RouteChained = false;
        /// A step failed inside the instance its quest leads into: the next tick sets the bot down at the way in, and the
        /// first one out there resets its instances (`RetryFromOutside`).
        bool LeaveInstancePending = false;
        /// Guides left at a level gate (`LeaveRouteForLevel`) while the bot was level `LevelGateLevel`; a selection
        /// at that gate excludes them.
        std::vector<std::string> LevelGatedRoutes;
        uint8 LevelGateLevel = 0;
        /// The level the current route's band was last checked at (`LeaveRouteOutOfBand`); 0 until the first check.
        uint8 BandCheckLevel = 0;
        uint32 JumpCount = 0;       // jumps taken since the route was entered (MAX_ROUTE_JUMPS)
        /// The (route, Zygor step) whose jump hold was last logged.
        BotGuideRoute const* JumpHoldRoute = nullptr;
        uint32 JumpHoldOrder = UINT32_MAX;

        // Persisted route cursor: the cursor is written to
        // `character_bot_route` as it moves, throttled to one write per
        // ROUTE_CURSOR_SAVE_MS so the route pre-filter's bulk advances (up to
        // MAX_STEP_SKIP steps in one tick) do not turn into a write per step.
        bool CursorDirty = false;

        // --- Stuck detection ---------------------------------------
        // Everything is in *played seconds* (Player::GetTotalPlayedTime), so a
        // logged-out bot does not age. Set by TrackProgress from the bot's own tick.
        bool ProgressSeeded = false;
        uint8 TrackLevel = 0;
        uint32 LevelPlayedS = 0;      // played time when TrackLevel was reached
        std::string TrackKey;         // guide key / step the dwell clock belongs to
        uint32 TrackStep = UINT32_MAX;
        uint32 StepPlayedS = 0;       // played time when the cursor entered TrackStep
        bool LevelWarned = false;
        bool StepWarned = false;
        uint32 NextTrackMs = 0;
        uint32 LastCursorSaveMs = 0;

        // The last tick this bot's quest log was swept of the slots the current route can never
        // use, throttled to one sweep per LOG_SWEEP_INTERVAL_MS. Not persisted:
        // the sweep reads the log and the current route, so a restart repeating it costs nothing.
        uint32 LastLogSweepMs = 0;
    };

    /// The holds that freeze the route (instance, Dungeon Finder, party assist, a wait's fill). Owned by
    /// BotQuestMgrTick.cpp.
    struct RouteHolds
    {
        // Instance hold: when the bot entered the instance it
        // is standing in, 0 while it is not held. Set and cleared by
        // `HoldsRouteInInstance`, which logs both edges and freezes whatever
        // movement the tick before the teleport left running. While it is set
        // nothing below `UpdateBot`'s guard runs, so the cursor is neither
        // advanced nor written.
        uint32 InstanceHoldMs = 0;
        /// Log throttle for a hold that is still going: a hold is a *wait*, and
        /// only its beginning belongs in the log at INFO.
        uint32 InstanceHoldLogMs = 0;

        // Finder hold: when `HoldsRouteForFinder` froze the route (the Dungeon Finder owns the bot while it is on
        // a map the instance hold does not cover), 0 = not held; and its log throttle.
        uint32 FinderHoldMs = 0;
        uint32 FinderHoldLogMs = 0;

        // Assist hold: when `HoldRoute` was taken, 0 = not held.
        uint32 AssistHoldMs = 0;

        // When the pool hold (a Dungeon Finder wait's fill) froze the route, 0 = not held.
        uint32 WaitHoldMs = 0;

        // Prey hunt: the quest and the kill credit BotPreyMgr plays a hunt for, 0 = none, and when the guide may ask again.
        uint32 PreyQuest = 0;
        uint32 PreyCredit = 0;
        uint32 PreyAskAgainMs = 0;
    };

    /// The step's two budgets: the travel and the interaction clocks, and the target layer's uncharged hold. Owned by
    /// BotQuestMgrTravel.cpp.
    struct StepBudget
    {
        // --- The step's two budgets ---------------------
        //
        // A step whose *action* walks to something it then interacts with used
        // to spend one budget on both: quest 26736's `click Kurzen Cage` walked
        // ~1 200 yd on its 180 s Click budget and timed out 119 yd short, so a
        // reachable object was recorded as an `objective_no_credit` data defect
        // (four live bots credit that very cage in the same sessions). The walk
        // is charged to a travel clock (`Bot.Questing.TravelTimeout`) and the
        // interaction to the step's own watchdog, which is the clock the give-up
        // machinery - `RewindToQuestObjectives`, `State::GivenUpQuests`, the
        // ledger row - has always acted on.
        //
        // Which of the two the step is spending *now*. `Travel` is entered by
        // `BotQuestMgr::WalkToTarget` (the step actions' own walks) and left at
        // the top of each tick's action dispatch: the tick that does not ask to
        // walk is the tick the bot is in position.
        enum class BudgetPhase : uint8
        {
            Travel,     // the step's action asked to walk to its target
            Interact,   // it did not: the bot is in range to do the interaction
        };

        BudgetPhase Phase = BudgetPhase::Interact;
        // When the current phase started (0 = the step has not started yet).
        // Every event that gives the step a fresh watchdog budget
        // restarts it: a travel plan that is demonstrably under way, an
        // objective that made progress, a resurrection, a turn-in retry (see
        // BotQuestMgr::RefreshStepBudget).
        uint32 BudgetStartedMs = 0;
        /// The time the current phase segment has run at `now`. A start stamped later in the
        /// same tick (`Advance` stamps getMSTime(), after the tick captured `now`) has spent nothing.
        uint32 PhaseElapsedMs(uint32 now) const
        {
            if (!BudgetStartedMs || int32(now - BudgetStartedMs) < 0)
                return 0;
            return now - BudgetStartedMs;
        }
        /// What `phase` has spent on this step at `now` - its closed segments plus the open one.
        uint32 ChargedMs(BudgetPhase phase, uint32 now) const
        {
            uint32 const closed = phase == BudgetPhase::Interact ? InteractChargedMs : TravelChargedMs;
            return closed + (Phase == phase ? PhaseElapsedMs(now) : 0);
        }
        // What the current step has spent so far, per phase. Both are *cumulative
        // over the step* - the phases' own segments plus everything accumulated
        // before - so a step that oscillates between walking and failing
        // in range can refresh itself out of neither budget.
        uint32 TravelChargedMs = 0;     // checked against Bot.Questing.TravelTimeout
        uint32 InteractChargedMs = 0;   // checked against the step's own watchdog
        // The target layer's fight or rest that holds the current step's tick (LayerHoldMs = when it took
        // the tick, 0 = none), keyed by step index and EvStepOpenMs. Its time is not charged to the interaction clock,
        // up to LAYER_HOLD_UNCHARGED_MAX_MS per step (LayerUnchargedMs), so a field of trash that keeps respawning still
        // ends the step. LayerFightOrRest: this tick's RunTargetLayer engaged, rested or
        // held on the approach.
        uint32 LayerHoldMs = 0;
        uint32 LayerHoldStep = UINT32_MAX;
        uint32 LayerHoldKey = UINT32_MAX;
        uint32 LayerUnchargedMs = 0;
        bool LayerFightOrRest = false;
        // Whether this step's current approach has already said what the walk
        // charged (BotQuestMgr::LogTravelHandover). Reset by a new approach and
        // by RefreshStepBudget, so the line appears once per arrival.
        bool TravelHandoverLogged = false;
    };

    /// The routed trip, the route-map travel, transport boarding and the teleport-object exit. Owned by
    /// BotQuestMgrTravel.cpp and BotQuestMgrTransport.cpp.
    struct TripTravel
    {
        // The step the router was last asked about and when: a step is checked at most
        // once per TRAVEL_CHECK_INTERVAL_MS (a check costs a plan).
        uint32 TravelCheckStep = UINT32_MAX;
        /// The step whose threatened starter spawn the Guide.quest.starter_skipped event has named (once per step).
        uint32 StarterSkippedStep = UINT32_MAX;
        uint32 TravelCheckMs = 0;
        /// The step a bot riding a transport started waiting on for its target to show aboard, and since when.
        uint32 TransportWaitStep = UINT32_MAX;
        uint32 TransportWaitMs = 0;
        /// A step whose target spawns only aboard a transport (a type 15 gameobject's spawn map) is reached by
        /// flying onto the live transport (DriveTransportBoard); the bot leaves it again by flight when a step's target is
        /// not aboard. Transport: the live transport being boarded or ridden; Entry its gameobject entry; SpawnMap the map its
        /// passengers spawn on; LocalX/Y/Z the target's spawn in the transport's frame; Boarded: this driver attached the bot.
        struct TransportBoard
        {
            ObjectGuid Transport;
            uint32 Entry = 0;
            uint32 SpawnMap = 0;
            uint32 TargetEntry = 0;
            float LocalX = 0.0f, LocalY = 0.0f, LocalZ = 0.0f;
            uint32 Step = UINT32_MAX;       // the step the boarding started on
            uint64 Attempt = 0;             // its attempt span (a restage of the same step is a new one)
            float PointX = 0.0f, PointY = 0.0f; // its guide point (on the bot's map)
            uint32 StartedMs = 0;
            uint32 LaunchMs = 0;            // the last intercept spline's launch
            uint32 AimLogMs = 0;            // the last Travel.transport.aim row
            float AimX = 0.0f, AimY = 0.0f, AimZ = 0.0f;   // the last intercept spline's end (world)
            uint32 Launches = 0;
            uint32 MountTries = 0;
            uint32 GaveUpStep = UINT32_MAX; // the step the boarding gave up on (the step's own travel runs)
            uint32 RefusedStep = UINT32_MAX; // the step a Travel.transport.refused row was written for
            bool Boarded = false;
            uint32 LeaveMountTries = 0;
            uint32 LeftMs = 0;              // the take-off spline's launch (0 = none)
            uint32 LeftStep = UINT32_MAX;
            /// PointX/PointY hold a guide point (false: an adopted bot with no earlier aboard row that has one,
            /// or a boarding step with no coordinate; the boarded-point rule is skipped).
            bool PointSet = false;
        } Board;
        /// StepTargetAboard's last verdict and target for (Route, Step, map, instance, preferred spawn map),
        /// recomputed when the key changes or after 10 s (the live-transport rank can change).
        struct AboardVerdict
        {
            BotGuideRoute const* Route = nullptr;
            uint32 Step = UINT32_MAX;
            uint32 MapId = UINT32_MAX;
            uint32 InstanceId = 0;
            int32 PreferSpawnMap = -1;
            uint32 Ms = 0;
            bool Valid = false;
            bool Aboard = false;
            uint32 SpawnMap = 0;
            uint32 Entry = 0;
            bool Creature = true;
            float X = 0.0f, Y = 0.0f, Z = 0.0f;
        } AboardCache;
        // The step a routed trip was already started for: one trip per step.
        uint32 TravelStartedStep = UINT32_MAX;
        /// A teleport object the bot walks to and uses because the router has no route from where it stands
        /// (the Vault of Memory's "Waygate the Upper Floor"): the step it was taken for (once per step), the object, and
        /// when the bot used it (0 = walking to it).
        uint32 ExitObjectStep = UINT32_MAX;
        ObjectGuid ExitObject;
        uint32 ExitObjectUsedMs = 0;
        uint32 ExitObjectChosenMs = 0;     // when it was chosen: the walk to it is bounded
        /// The step the island recovery was taken on (once per step: a second off-island stall on the same
        /// step closes hop_failed).
        uint32 IslandRecoverStep = UINT32_MAX;

        // The routed trip (BotTravelMgr's executor runs it; BotTravelTrip names its fields). While it is
        // active it owns the movement and the step's own action must not run (a flight cannot be interrupted).
        BotTravelTrip Trip;

        // Cross-map route travel: the route is known but its content is on another
        // map, so the bot travels there (a routed trip) before executing any of
        // its steps. Cleared as soon as the bot stands on the route's map.
        bool RouteTravelActive = false;
        // A TravelToMap trip is under way (no guide route involved).
        bool CrossMapActive = false;
        // Log throttle for a cross-map route that cannot be reached at all.
        uint32 RouteTravelLogMs = 0;
        // Trips to a cross-map route that ended without landing the bot: after
        // MAX_ROUTE_TRAVEL_ATTEMPTS the guide is abandoned for one on the bot's map.
        uint32 RouteTravelFailures = 0;
        // The teleport the trip read this tick was a short one (Blink): the trip it ended is planned again, not a failed one.
        bool ShortTeleport = false;
        // Guides whose trip was refused this session: excluded from every later selection.
        std::vector<std::string> RefusedRoutes;
    };

    /// The step's own walks: the quest walk watchdog, the walk-in and walk-out rows, the walk chain and the move
    /// target. Owned by BotQuestMgrWalk.cpp.
    struct WalkState
    {
        // WalkInFirst - the step it was judged for, the preceding `force_walk` row (-1 none), whether the
        // step's point is inside a building, the row's point, whether the bot passed it, and the last check.
        BotGuideRoute const* WalkInRoute = nullptr;
        uint32 WalkInStep = UINT32_MAX;
        int32 WalkInRow = -1;
        bool WalkInIndoor = false;
        bool WalkInActive = false;
        bool WalkInPassed = false;
        float WalkInX = 0.0f, WalkInY = 0.0f, WalkInZ = 0.0f, WalkInRadius = 0.0f;
        uint32 WalkInCheckMs = 0;
        uint32 WalkInBegins = 0;
        uint32 WalkInMountMs = 0;       // the walk-in's last mount attempt
        // WalkRowLeadsOut - the `force_walk` row last judged (route, row), whether it leads out of a building (the
        // rows each side it was judged by and their indoor-column verdicts); whether PassWalkOutRow's kept event was written.
        BotGuideRoute const* WalkOutRoute = nullptr;
        int32 WalkOutRow = -1;
        bool WalkOutLeadsOut = false;
        bool WalkOutKeptLogged = false;
        int32 WalkOutPrev = -1, WalkOutNext = -1;
        bool WalkOutPrevIndoor = false, WalkOutNextIndoor = false;
        bool HasMoveTarget = false;
        float MoveX = 0.0f;
        float MoveY = 0.0f;
        float MoveZ = 0.0f;
        /// The last point MoveToArriving moved off the air onto a floor (its Travel.steer.air_point_floored row).
        float AirFlooredX = 0.0f;
        float AirFlooredY = 0.0f;
        float AirFlooredZ = 0.0f;
        /// The step `MoveToResolved` found no coordinate for (it waits for its credit).
        uint32 NoCoordinateStep = UINT32_MAX;
        // RewindToWalkInChain's last check (route, step, map, place): asked again on another step or map, or
        // WALK_CHAIN_RECHECK_YD from that place (a graveyard, a hearth, a GM stage); and its rewinds to one chain start
        // since the bot was last on the step's map.
        BotGuideRoute const* WalkChainCheckedRoute = nullptr;
        uint32 WalkChainCheckedStep = UINT32_MAX;
        uint32 WalkChainCheckedMap = UINT32_MAX;
        float WalkChainCheckedX = 0.0f;
        float WalkChainCheckedY = 0.0f;
        BotGuideRoute const* WalkChainRewindRoute = nullptr;
        uint32 WalkChainRewindStart = UINT32_MAX;
        uint32 WalkChainRewindMap = UINT32_MAX;     // the chain's map (its first row's)
        uint32 WalkChainRewinds = 0;
        /// The stall watchdog of the step's trip-less quest walk (MoveToArriving, caller "quest", no trip): the
        /// step and target it judges, the best 3D distance to the target (0 = not measured; both bests and the path-left
        /// cache in QuestWalkGauge, BotTravelMgr::NoteWalkProgress) and when it last improved, the last tick, and whether
        /// combat or a cast held it on that tick. The away-leg rule (BotSteer::Issue::AwayLeg, the routed walk hop's
        /// WalkNavLink): the last issued leg led away from the target on purpose, the walk's first such leg
        /// (ROUTED_NAV_LINK_WINDOW_MS runs from it), and where the bot stood when the watchdog last saw progress.
        uint32 QuestWalkStep = UINT32_MAX;
        float QuestWalkX = 0.0f, QuestWalkY = 0.0f, QuestWalkZ = 0.0f;
        float QuestWalkBest = 0.0f;
        BotWalkGauge QuestWalkGauge;
        uint32 QuestWalkBestMs = 0;
        uint32 QuestWalkTickMs = 0;
        bool QuestWalkHeld = false;
        bool QuestWalkAwayLeg = false;
        uint32 QuestWalkAwaySinceMs = 0;
        float QuestWalkAnchorX = 0.0f, QuestWalkAnchorY = 0.0f, QuestWalkAnchorZ = 0.0f;
        uint8 QuestWalkEvWatch = 0;     // the last watchdog state row (progress, held, no_progress_5s), as BotTravelTrip::EvWatch
        // The quest walk's target before the current one, and the run of flips back to it within one step (A, B, A, ...):
        // the count and when the run began (0 = none).
        bool QuestWalkHasPrev = false;
        float QuestWalkPrevX = 0.0f, QuestWalkPrevY = 0.0f, QuestWalkPrevZ = 0.0f;
        uint32 QuestWalkFlips = 0;
        uint32 QuestWalkFlipSinceMs = 0;
        uint32 QuestWalkBlockedSinceMs = 0;     // the run of blocked steer calls began (0 = the last call issued a leg)
        /// DoGoto's walk floor (BotTravelMgr::WalkFloorZ: height probes and a navmesh query per floor), read once
        /// per step and coordinate: keyed by the step index and the resolved x, y, z; Step UINT32_MAX = none.
        struct GotoFloor { uint32 Step = UINT32_MAX; float X = 0.0f, Y = 0.0f, Z = 0.0f, FloorZ = 0.0f; };
        GotoFloor GotoFloorCache;
    };

    /// Give-ups, retries, failures, the quest objective observation, the problem ledger and the grind. Owned by
    /// BotQuestMgr.cpp.
    struct StepLedger
    {
        /// The step whose quest-log sweep already logged its notes. The sweep
        /// runs on every action tick while the log has no free slot, so the refusals it reports -
        /// "this given-up quest is held back because ...", "the route has nothing it may drop" -
        /// are written once per step entry, like every other per-step diagnostic. The abandon
        /// lines need no throttle: an abandoned quest leaves the log, so the next tick's sweep
        /// cannot find it again.
        uint32 LogSlotSweepStep = UINT32_MAX;

        // Quests this route session has decided to move past: a step burned its whole budget
        // without any credit and the ledger recorded a *structural* reason (the objective has no
        // creditable source in this data, its drop source does not exist, its trigger rows are
        // stale, ...). A bot cannot fix a data gap, and retrying costs the quest's objective steps
        // × their budget and then the route rewinds (MAX_ROUTE_REWINDS) - hours - while the fleet
        // could be questing somewhere the server does run. The ledger keeps the record; the route
        // moves on. Cleared when the route changes.
        /// The objective total a quest's retry series started from: when it has not moved across a
        /// few rewinds, nothing in this data can credit the quest, so the route gives up on it
        /// (see State::GivenUpQuests) instead of walking back to the same objective steps.
        int32 RetryObjectiveTotal = -1;

        /// Why this route pass moved past a quest: the quest at the *head* of the skip and the
        /// ledger reason its give-up recorded. \a Head is the quest whose own step produced the row
        /// - a successor skipped *with* a head points at that head - so a successor's ledger row
        /// can name the actionable defect instead of implying its own predecessor's step order is
        /// wrong (a step-order defect, which a walk back *can* fix).
        struct GiveUpNote
        {
            uint32      Head = 0;    // the quest whose own step produced the ledger row
            std::string Reason;      // the ledger reason key recorded for @p Head, "" when none
            uint8       Level = 0;   // the bot's level at a give-up that is tried again higher, 0 = for good
            bool        Restored = false;   // read from the route row: the give-up is an earlier session's
        };

        std::map<uint32, GiveUpNote> GivenUpQuests;

        /// Failed attempts of the cursor's current step (1 = the bot relogged to
        /// retry it). Persisted with the cursor (`character_bot_route.step_attempts`);
        /// `Advance` and `EnterRoute` reset it.
        uint8 StepAttempts = 0;
        /// The step `StepAttempts` belongs to (UINT32_MAX = none). Only an `Advance` of
        /// that step or a new route clears it; persisted as `character_bot_route.fail_step`.
        uint32 FailStepIndex = UINT32_MAX;
        /// The step failed and the bot's logout (relog retry or stop) is queued;
        /// the controller does nothing for this bot until the logout lands.
        bool Halted = false;

        /// The level grind of a `ding` gate / a too-high step (`Grind`).
        uint32 GrindStep = UINT32_MAX;      // the step the grind belongs to (UINT32_MAX = none)
        uint32 GrindStartMs = 0;
        uint8 GrindStartLevel = 0;
        uint32 GrindKills = 0;
        uint32 GrindNoMobMs = 0;            // when the search last found nothing (0 = it did)
        float GrindX = 0.0f;                // the grind's anchor: the step point, else where it began
        float GrindY = 0.0f;
        float GrindZ = 0.0f;

        // Prerequisites an `accept` was refused on whose own route steps were behind the cursor,
        // and that the controller therefore walked back to once (RewindToPrerequisite). One rewind
        // per prerequisite per route pass: a prerequisite that still is not rewarded after its own
        // step ran cannot be satisfied by walking back again, and the successor's next refusal
        // must fall through to the ordinary give-up instead of ping-ponging between the two steps.
        // Cleared with GivenUpQuests, when the route changes.
        std::set<uint32> PrereqRewound;

        // Turn-in retry: a turn-in whose objectives are still
        // pending is rewound to the quest's objective step instead of being
        // skipped forever.
        uint32 RetryQuestId = 0;
        uint32 RetryCount = 0;

        // The rewinds a quest on the log has spent since its objective total last rose, persisted with the cursor
        // (`character_bot_route.rewinds`) so that a relog or a restart does not give them back. Dropped with the quest,
        // and for all quests when a stop is released.
        struct RewindBudget
        {
            uint32 Rewinds = 0;         // of steps that got no credit (RewindUncreditedStep)
            uint32 TurnIn = 0;          // of the turn-in (RewindToQuestObjectives, RetryCount)
            int32 Total = -1;           // the highest objective total seen
            bool Relogged = false;      // the relog retry was spent too: the next failure stops the bot
        };
        std::map<uint32, RewindBudget> RewindBudgets;

        /// The catch-up (BotQuestMgrCatchUp.cpp): the route it runs on (null = none), the row the bot goes on from after it,
        /// the cursor it last judged, the quests it went back for, those of them whose trip failed once, and those that
        /// failed on this build.
        BotGuideRoute const* CatchUpRoute = nullptr;
        uint32 CatchUpReturn = UINT32_MAX;
        uint32 CatchUpAt = UINT32_MAX;
        std::set<uint32> CatchUpWorking;
        std::set<uint32> CatchUpTripAgain;
        std::set<uint32> CatchUpTried;

        // Objective progress tracking: the total quest-objective
        // value last seen for ProgressQuestId. An objective step that keeps
        // increasing its progress gets a fresh watchdog + retry budget, so a
        // multi-target objective is not abandoned halfway through.
        uint32 ProgressQuestId = 0;
        int32 ProgressData = -1;
        /// getMSTime() of the last objective credit the watchdog above saw (0 = none yet).
        uint32 LastObjectiveCreditMs = 0;
        // Quest-defect ledger (bot_problematic_quests): the step the ledger
        // writes are throttled to, and the reasons already handed to it for that
        // step. The controller retries a step every ACTION_INTERVAL_MS, so a
        // defect that is re-detected on every retry counts once per step entry
        // instead of four times a second.
        uint32 ProblemStep = UINT32_MAX;
        std::set<std::string> ProblemKeys;
        // The last count seen per QuestObjective id for a quest on the log (ObserveQuestObjectives).
        std::map<uint32, int32> ObjSeen;
        std::set<uint32> ObjDone;               // quests seen COMPLETE while they stayed on the log (objectives_done written,
                                                // or complete at first sight: the baseline, no row)
        std::set<uint32> QuestSeen;             // quests on the log at the previous ObserveQuestObjectives call
    };

    /// Bound row groups: their wait, idle and talk state and the group's hunt spots. Owned by BotQuestMgr.cpp.
    struct BoundRowState
    {
        // The bound-row loop (rows of one Zygor step bound to its `|q` objective).
        // BoundGuard is true while a bound row's handler runs, so an `Advance` it asks for loops
        // inside the step's group instead of leaving it while the step's complete is false.
        bool BoundGuard = false;
        uint32 BoundWaitStep = UINT32_MAX;      // the row whose "waiting for a respawn" line was logged
        uint32 BoundWrapGroup = UINT32_MAX;     // the group (first row) whose wrap line was logged
        uint32 BoundIdleRows = 0;               // consecutive rows of the group with nothing to do
        uint32 BoundIdleSinceMs = 0;            // when a full idle pass of the group began holding
        uint32 BoundTalkWaitStep = UINT32_MAX;  // the talk row whose "not idle" wait was logged
        uint32 BoundTalkStallMs = 0;            // when a bound talk last credited nothing
        uint32 GameObjectUseMs = 0;             ///< when the last quest object was used
        uint32 BoundTalkDirectMs = 0;           ///< the last talk that credited its objective by itself
        uint32 BoundTalkTryStep = UINT32_MAX;   // the talk row whose uncredited interactions BoundTalkTries counts
        int32 BoundTalkTryTotal = 0;            // the quest's objective total at the row's last counted interaction
        uint32 BoundTalkTries = 0;              // interactions of the row in a row that left the total unchanged
        // A bound talk row whose own NPC stands alive in reach but cannot be talked to: the row and step entry
        // (EvStepOpenMs) it was first seen for and when. Wall-clock time, so fights and other credits do not pause it.
        uint32 TalkUnusableStep = UINT32_MAX;
        uint32 TalkUnusableKey = UINT32_MAX;
        uint32 TalkUnusableSinceMs = 0;

        // The hunt-point rotation of a bound group - the union of its rows' guide points and
        // `bot_guide_step_point` rows. Keyed by the group (route + first row), so NextBoundRow's row swap keeps it;
        // leaving the group clears it (ClearHuntPoints).
        struct HuntSpot { float X = 0.0f, Y = 0.0f, Z = 0.0f; bool HasZ = false; char const* Source = "guide"; };
        BotGuideRoute const* HuntRoute = nullptr;
        uint32 HuntGroup = UINT32_MAX;          // the group's first row (UINT32_MAX = none built)
        uint32 HuntGroupEnd = UINT32_MAX;       // one past its last row
        std::vector<HuntSpot> HuntSpots;
        std::vector<bool> HuntEmpty;            // per spot: found with no living target of the group
        uint32 HuntCurrent = 0;                 // the spot the bot hunts at / walks to
        bool HuntAllEmptyLogged = false;
        uint32 HuntAllEmptyMs = 0;              // when the last round found every spot empty
        ObjectGuid SpellClickGuid;              // the creature last spell-clicked for a credit, how often in vain, and when
        uint32 SpellClickVain = 0;
        uint32 SpellClickMs = 0;
        ObjectGuid SpellClickWalkGuid;          // the spell-click target the bot is on its way to, and since when
        uint32 SpellClickWalkMs = 0;
        WorldLocation DelayedTeleportFrom;      // where the bot used an object or creature whose spell teleports with a delay, and until when it waits there
        uint32 DelayedTeleportUntilMs = 0;
        uint32 SpellClickRouteMs = 0;           // when a route to a spell-click target on another floor was last planned
        uint32 UncreditableWaitStep = UINT32_MAX;   // the kill row whose never spawned creature is waited for, and since when
        uint32 UncreditableWaitMs = 0;
        // The turns of the group's rows that ended within a second of the one before (NoteBoundTurn), and the pause after
        // a rotation of nothing but such turns.
        BotGuideRoute const* BoundTurnRoute = nullptr;
        uint32 BoundTurnGroup = UINT32_MAX;
        uint32 BoundTurnMs = 0;
        uint32 BoundShortTurns = 0;
        uint32 BoundPauseUntilMs = 0;           // 0 = no pause
        uint32 BoundPauseLogged = UINT32_MAX;   // the group (first row) whose pause was logged
    };

    /// The step actions' interaction state: gossip, clicks, gameobject sources, the item hunt, turn-in and taxi rows,
    /// the mechanic skip's glide. Owned by the action files (BotQuestMgrAccept.cpp, BotQuestMgrTurnIn.cpp, BotQuestMgrClick.cpp,
    /// BotQuestMgrGossip.cpp, BotQuestMgrSpellCredit.cpp, BotQuestMgrMechanicSkip.cpp, BotQuestMgrActions.cpp).
    struct InteractionState
    {
        uint32 CurrentQuest = 0;        // set by complete/objective/collect hints
        uint32 LastInteractNpcId = 0;   // most recent talk/target NPC
        // The collect rows' yields to the spellclick ride beside them, tried for the quest `ClickQuest` at objective
        // progress `ClickProgress`, and the hold in the air.
        uint32 ClickQuest = 0;
        uint32 ClickProgress = 0;
        uint32 ClickYields = 0;
        uint32 HeldSinceMs = 0;         // 0 = not held
        bool HeldExpired = false;       // this hold ran out and the ordinary stages have the bot
        // The quest's own gossip option taken to re-enter what the quest gave and a relog dropped (Salanar's
        // "I must return to the Realm of Shadows" re-casts the Realm of Shadows phase 52693), once per step attempt.
        BotGuideRoute const* QuestGossipRoute = nullptr;
        uint32 QuestGossipStep = UINT32_MAX;
        uint64 QuestGossipAttempt = 0;
        bool QuestGossipDone = false;
        uint32 QuestGossipEntry = 0;
        uint32 QuestGossipMenu = 0;
        uint32 QuestGossipOption = 0;
        uint32 QuestGossipStartMs = 0;
        float QuestGossipX = 0.0f, QuestGossipY = 0.0f, QuestGossipZ = 0.0f;
        // The mechanic skip's glide (MechanicSkipObjectives): the quest it carried the bot for and the point it left
        // from, so the bot is carried back once the quest is turned in and the next step is not walkable from where it landed.
        uint32 GlideQuest = 0;
        // The objective row the glide set the bot down on (it counts as at the row's point), on GlideRoute.
        uint32 GlideStep = UINT32_MAX;
        BotGuideRoute const* GlideRoute = nullptr;
        // The objective row where the bot waits for the credit of a scripted quest: the quest's objective total and the
        // time it last changed there (AwaitsQuestScriptCredit).
        uint32 ScriptCreditStep = UINT32_MAX;
        BotGuideRoute const* ScriptCreditRoute = nullptr;
        int32 ScriptCreditTotal = 0;
        uint32 ScriptCreditSinceMs = 0;
        uint32 GlideMap = 0;
        float GlideX = 0.0f, GlideY = 0.0f, GlideZ = 0.0f;
        // A kill step whose objective is sequenced behind an open areatrigger-credited objective walks into that trigger
        // first (EnterSequenceAreaTrigger): the step it acts for, the spawn it walks to (0 = none yet), when it stood at
        // the centre uncredited (0 = not yet), and whether it gave the trigger up for this step.
        uint32 SequenceTriggerStep = UINT32_MAX;
        uint64 SequenceTriggerSpawn = 0;
        uint32 SequenceTriggerWaitMs = 0;
        bool SequenceTriggerGaveUp = false;
        // The ring course of a quest (FlyCreditCourse): the quest, the flights launched for it, the tries to mount, and
        // whether one is in the air.
        uint32 CourseQuest = 0;
        uint8 CourseFlights = 0;
        uint8 CourseMountTries = 0;
        bool CourseInAir = false;
        // A row whose quest starts by entering its area (EnterTaskQuestArea): the step it acts for and when the bot stood
        // at the row's point without the quest (0 = not yet).
        uint32 TaskAreaStep = UINT32_MAX;
        uint32 TaskAreaWaitMs = 0;
        // The gameobject the current step is working on: the drop source of an
        // item objective, or the target of a GAMEOBJECT objective. Kept like
        // AttackTarget, so the hunt does not re-run a 250 yd grid search every
        // action tick. Cleared by Advance.
        ObjectGuid GameObjectTarget;

        // The close-in of the gameobject quest source's interaction volume
        //: remembered per step and only re-issued once the bot
        // really got closer, so a volume the navmesh cannot reach is attempted
        // (and recorded) instead of being walked at for the whole budget.
        uint32 SourceCloseInStep = UINT32_MAX;
        float SourceCloseInDistance = 0.0f;
        /// The chest LootQuestGameObject is closing in on, and the bot's distance to it at the last leg.
        ObjectGuid ChestCloseInTarget;
        float ChestCloseInDistance = 0.0f;

        // The `creature` spawns the current step's item hunt has already walked
        // to and emptied. The hunt walks the bot to the nearest
        // spawn of a source entry when nothing is visible - that is what makes an
        // undetectable dropper huntable at all - but the
        // resolution was "the nearest spawn, period", so after the kill there the
        // next pass picked the same spawn again: the bot stood on the spawn it had
        // just looted and waited out its respawn (a creature with a short `spawntimesecs`, e.g. Elder Shadowmaw
        // Panther at 120, yields one kill per respawn and `objective_no_credit` stays possible) instead of trying the entry's other spawns. The list
        // advances the hunt to the next spawn, so a multi-spawn dropper is farmed
        // in one pass like the multi-target quest-item objectives already are.
        //
        // Held per (step, item) - a step that switches its incomplete item
        // objective must not inherit the other item's spawns - and as *spawn-table*
        // points, so a creature that wandered still marks the spawn it came from.
        uint32 HuntSpawnStep = UINT32_MAX;      // state.Step the list belongs to
        uint32 HuntSpawnItemId = 0;             // the item objective it belongs to
        struct HuntSpawnPoint { float X, Y, Z; uint32 Ms; };     // Ms: when it was found empty
        std::vector<HuntSpawnPoint> HuntEmptiedSpawns;
        uint32 HuntMountMs = 0;     // the last mount tried on the way to a spawn (RideToTarget)
        // The object spawn the hunt is on the way to, the nearest it came to it and when (HuntSpawnUnreached).
        HuntSpawnPoint HuntGoal = { };
        float HuntGoalBest = 0.0f;
        uint32 HuntGoalBestMs = 0;
        // Chests the item hunt skips for the step: guids that gave
        // `Items.loot.empty`, and guids already reported as `Items.loot.skip`.
        uint32 EmptiedChestStep = UINT32_MAX;   // state.Step the two lists belong to
        std::vector<ObjectGuid> EmptiedChests;
        std::vector<ObjectGuid> SkipReportedChests;

        // Objective credit. When the core credits nothing
        // for a gameobject use or a talk - the objective is sequenced behind an
        // incomplete one, or not completable yet - re-issuing the interaction
        // every action tick would repeat it four times a second for the whole
        // step budget and bury the log. The first refused credit marks the step:
        // the route moves on (the step's own watchdog would have done the same
        // far later), and a quest the objective still blocks is rewound from its
        // turn-in as usual. Cleared by Advance.
        bool ObjectiveCreditStalled = false;

        // Paid gossip interaction (quest 26209's clue hobos). A bribe that buys
        // nothing is *expected* - the clue is a chance per attempt - so the
        // attempts are counted and throttled instead of the first one marking the
        // step stalled, and the count is what eventually gives up on a step whose
        // priced option credits nothing at all. Cleared by Advance.
        uint32 PaidGossipAttempts = 0;
        // Since when SummonByTalk waits at the NPC for the group (0 = not waiting). Cleared by Advance.
        uint32 SummonTalkSinceMs = 0;
        // The `collect` row the cursor went back to for what a summoning talk costs (CollectSummonCostAgain): while it is set
        // that row is done by the items in the bags, not by its quest objective, which the first collection filled. Rounds
        // counts the returns from the talk's row (capped).
        BotGuideRoute const* SummonCostRoute = nullptr;
        uint32 SummonCostRow = UINT32_MAX;
        uint32 SummonCostTalkRow = UINT32_MAX;
        uint32 SummonCostRounds = 0;
        // A row whose objective is credited only to a carrier of Aura, and the earlier row of its quest that gives that aura
        // (UINT32_MAX = the row needs none, or no earlier row gives it).
        struct CarryLink
        {
            BotGuideRoute const* Route = nullptr;
            uint32 Row = UINT32_MAX;
            uint32 GiverRow = UINT32_MAX;
            uint32 Aura = 0;
        };
        // The link of the row last looked up (FindCarryLink), and the one the cursor went back for (TakeCarryAuraAgain): until
        // the bot holds its aura, the giving row is not done although its objective is full. Rounds counts the returns (capped).
        CarryLink CarryLookup;
        CarryLink CarryRetake;
        uint32 CarryRounds = 0;
        // Gossip hellos at the row's own objective creature (GossipObjectiveCreature) that raised no objective total in
        // a row, and the total the last one saw. Cleared by Advance.
        uint32 ObjectiveGossipTries = 0;
        int32 ObjectiveGossipTotal = 0;
        // Spell-click creatures whose click credited nothing for UsedClickQuest (a creature that credits once per player).
        std::vector<ObjectGuid> UsedClicks;
        uint32 UsedClickQuest = 0;
        // The spell-click creature CreditNpcGossipObjective chose among the clickable ones: the step's walk target until it
        // is clicked or no longer clickable or walkable. Cleared when a step opens and with UsedClicks.
        ObjectGuid ClickChoice;
        // The gossip NPC the step's walk goes to: kept while it is a candidate, since the nearest of two NPCs at about
        // the same distance changes along the way.
        ObjectGuid GossipChoice;
        // The bot stood at the step's point and found no NPC to pick a gossip option of: the row's kill fallback owns the walk,
        // and the point is not walked back to. Cleared when a step opens.
        bool GossipPointEmpty = false;
        // Until when the credit of the last click's cast is waited for (0 = none), and the quest's objective total before it.
        uint32 ClickCreditUntilMs = 0;
        int32 ClickCreditTotal = 0;
        // Allow Multi-Interact goobers this bot used for UsedGooberQuest (a goober a player
        // uses once: the core's per-player state of a spawn that never despawns lapses at the next update).
        std::vector<ObjectGuid> UsedGoobers;
        uint32 UsedGooberQuest = 0;
        // The places of those uses, and of spawns walked up to that offer nothing usable, with the object's entry: a spawn
        // keeps its place when its grid loads again under a new guid, and another entry's spawn can stand beside it.
        std::vector<std::pair<uint32, Position>> UsedGooberSpots;
        // The unused spawn a `click` row walks to, and the step that chose it.
        Position NextGooberSpawn;
        uint32 NextGooberSpawnStep = UINT32_MAX;
        uint32 LastPaidGossipMs = 0;
        bool PairHello = false;                 // the last gossip hello was the first of a pair: its channel is walked through
        ObjectGuid ApproachCreditGuid;         ///< the creature that credits on approach the bot stands at
        uint32 ApproachCreditSinceMs = 0;      ///< since when
        int32 ApproachCreditTotal = 0;         ///< the quest's objective total then
        // HuntApproachCredits: the quest, its objective total, the spawns visited lately (spawn id, when), the spawn the bot
        // is on its way to since when, since when it stands in its script's range (0 = not yet), and the creatures in a row
        // whose script gave nothing.
        uint32 ApproachQuest = 0;
        int32 ApproachTotal = 0;
        std::vector<std::pair<uint64, uint32>> ApproachVisited;
        uint64 ApproachSpawn = 0;
        uint32 ApproachSpawnMs = 0;
        uint32 ApproachReachedMs = 0;
        uint32 ApproachSilent = 0;
        uint32 ApproachFlightMs = 0;           ///< when ApproachPoint's flight was last refused (0 = never)
        uint32 ApproachFlyMs = 0;              ///< when ApproachPoint last chose to fly, no walk leading there (0 = never)
        // TalkByGossip: the creature whose gossip was opened, for which step, when, and the objective total after it.
        ObjectGuid TalkGossipNpc;
        uint32 TalkGossipStep = UINT32_MAX;
        uint32 TalkGossipMs = 0;
        int32 TalkGossipTotal = 0;
        // The turn-in whose reward window a client is shown: since when the bot stands at the ender, and when the window opened (0 = not yet).
        uint32 RewardShownQuest = 0;
        uint32 RewardWaitSinceMs = 0;
        uint32 RewardShownMs = 0;
        // The creature whose gossip menu a watching client was shown last, and when.
        ObjectGuid GossipShownNpc;
        uint32 GossipShownMs = 0;
        // The last extra-action-button cast (a spell an OVERRIDE_SPELLS aura grants) made for an objective of
        // OverrideCastQuest, and when; the step waits for what the cast started (a forced channel, a scene) instead of
        // casting again. Kept across steps of the same quest (the cast's later credit belongs to the next step's objective).
        uint32 OverrideCastQuest = 0;
        uint32 OverrideCastSpell = 0;
        uint32 OverrideCastObjective = 0;
        uint32 OverrideCastMs = 0;
        // A spell click whose cast was still running when it was made: its credit is recorded when the quest's
        // objective total grows (0 = none).
        uint32 SpellClickCastQuest = 0;
        uint32 SpellClickCastEntry = 0;
        ObjectGuid SpellClickCastGuid;
        uint32 SpellClickCastMs = 0;
        // CreditStepQuestSmartGossip, CreditSpellClickObjective: the quest's objective total at the last pick or click; one after the total grew
        // starts the attempt count over (the cap counts picks that credited nothing). -1 = none yet. Cleared by Advance.
        int32 StepGossipTotal = -1;
        // When CreditStepQuestSmartGossip's last pick credited nothing at once (0 = none): the pick is not repeated
        // for BOT_STEP_GOSSIP_ANSWER_MS while what it started answers. Cleared by Advance.
        uint32 StepGossipAnswerMs = 0;
        int32 GossipSelectTotal = -1;           // the quest's objective total at its last call (CreditGossipSelectObjective)
        // CreditGossipSelectObjective: the creature whose gossip option the last pick chose. Its option can turn it
        // hostile (a duel): the step fights it while it is, and picks again once it is friendly with no credit.
        // Cleared by Advance.
        ObjectGuid GossipSelectNpc;
        // FindPointGossipNpc: the creature at the row's point that offers the step's gossip option. Cleared by Advance.
        ObjectGuid PointGossipNpc;

        // A `click` step whose named object was not found at its guide point: the step
        // falls back to its hint (DoHint) for the rest of this step entry instead of
        // walking back to the empty point every other tick. Keyed by the step index.
        uint32 ClickAbsentStep = UINT32_MAX;

        // The loot source a `click` step chose for one of its quest's item objectives (another spawn, or another
        // entry yielding the item): it stays the step's destination until it is looted, despawns or is found
        // unusable, so the nearest object of the step's own entry does not pull the walk back each tick.
        // Keyed by the step index.
        uint32 ClickLootStep = UINT32_MAX;
        ObjectGuid ClickLootSource;

        // A `click` step whose object is opened by its lock's key spell (the cast a
        // client's click sends, CMSG_CAST_SPELL at the object): the step index, the
        // time the cast was issued and the quest's objective total before it, so the
        // step waits for the cast and the credit its effect delivers before clicking again.
        uint32 ClickCastStep = UINT32_MAX;
        uint32 ClickCastMs = 0;
        int32 ClickCastBefore = -1;
        // A quest-less use of a spellcaster object whose spell teleports: where the bot stood when the
        // cast started, and how many uses this step has had, so a cast an attack interrupted is used again instead
        // of being taken for the teleport.
        Position ClickCastFrom;
        uint32 ClickCastUseStep = UINT32_MAX;
        // The object a quest-bound plain use last touched and when: a repeat on it within BOT_CLICK_REUSE_MS is held.
        ObjectGuid PlainUseGuid;
        uint32 PlainUseMs = 0;
        uint8 ClickCastUses = 0;
        // A `click` step whose object's use credited nothing on the spot: the step index whose use already had
        // BOT_CLICK_CREDIT_WAIT_MS for a credit its spell, scene or script delivers later (the Nether Crucible's
        // spell plays scene 1061, whose start credits quest 39050) before the by-entry fallback applies.
        uint32 ClickUseWaitStep = UINT32_MAX;

        // A kill row with no target in reach that reached its guide point walks on to the nearest spawn of its entry
        // and waits there for the respawn: the row (state.Step) that chose the spawn and the spawn it chose. Cleared
        // when a step opens. Without it the row walks back to the guide point as soon as the bot leaves its arrival
        // radius, and the two walks alternate tick by tick at the radius' edge. The spawn
        // holds only for the entry it was chosen for: a row with several entries walks to another one once the
        // first entry's objective is done.
        uint32 KillSpawnWaitStep = UINT32_MAX;
        uint32 KillSpawnWaitEntry = 0;          // the creature entry whose spawn it is
        float KillSpawnWaitX = 0.0f;
        float KillSpawnWaitY = 0.0f;
        float KillSpawnWaitZ = 0.0f;

        // The objective creatures the step's walk passed over because the target layer holds them unreachable
        // (WalkableObjective), each logged once per step (UnreachableSkipStep). Cleared when a step opens.
        uint32 UnreachableSkipStep = UINT32_MAX;
        std::set<ObjectGuid> UnreachableSkipped;   // bot-state: owner State
        // The creatures the step's walk toward them was refused (BotSteer accepted no leg) on WalkBlockedStep: the step
        // treats them as unreachable and walks to another. QuestWalkRefused is set by a refused quest walk call and read
        // by the caller that chose the target.
        uint32 WalkBlockedStep = UINT32_MAX;
        std::set<ObjectGuid> WalkBlocked;   // bot-state: owner State
        bool QuestWalkRefused = false;
        // ReboardQuestVehicle's clicks: the step they were made on, how many, and when the last was.
        uint32 ReboardStep = UINT32_MAX;
        uint32 ReboardClicks = 0;
        uint32 ReboardClickMs = 0;

        // DryStandPoint's answers for the last points it was asked about (map + the raw point; Found: the dry spot).
        struct DryPoint
        {
            uint32 Map = 0;
            float RawX = 0.0f, RawY = 0.0f, RawZ = 0.0f;
            bool Found = false;
            float X = 0.0f, Y = 0.0f, Z = 0.0f;
        };
        std::vector<DryPoint> DryPoints;
        /// The `|noway` arrival row the bot waits for on its walk row's point, and since when.
        uint32 NowayWaitStep = UINT32_MAX;
        BotGuideRoute const* NowayWaitRoute = nullptr;
        uint32 NowayWaitMs = 0;
        /// The `objective` row last turned into its MONSTER objective's kill (its event is written once per row entry).
        uint32 ObjectiveKillStep = UINT32_MAX;
        BotGuideRoute const* ObjectiveKillRoute = nullptr;
        /// The `turnin` row last sent to its ender's spawn away from the row's point (its event is written once per row entry).
        uint32 TurnInEnderSpawnStep = UINT32_MAX;
        BotGuideRoute const* TurnInEnderSpawnRoute = nullptr;
        /// The `accept` row whose point the bot stands at with no starter of its quest in reach, and since when (0 = not there).
        uint32 AcceptNoStarterSinceMs = 0;
        uint32 AcceptNoStarterStep = UINT32_MAX;
        BotGuideRoute const* AcceptNoStarterRoute = nullptr;
        /// The `accept` row held to its creature starter's spawn (SendToAcceptStarterSpawn, HoldWalkableAcceptStarter), and that spawn.
        uint32 AcceptStarterSpawnStep = UINT32_MAX;
        BotGuideRoute const* AcceptStarterSpawnRoute = nullptr;
        uint32 AcceptStarterSpawnMap = 0;
        float AcceptStarterSpawnX = 0.0f, AcceptStarterSpawnY = 0.0f, AcceptStarterSpawnZ = 0.0f;
        /// The route whose rows' `|notravel` is lifted until the bot is back at a row's point (RowNoTravel), else null.
        mutable BotGuideRoute const* NoTravelLiftedRoute = nullptr;
        /// The step whose no-route trip was answered by the Hearthstone (once per step entry).
        uint32 NoRouteHearthStep = UINT32_MAX;
        BotGuideRoute const* NoRouteHearthRoute = nullptr;
        /// The `turnin` row whose reward the core is refusing, when it was first refused and last refused (ms).
        uint32 RewardRefusedStep = UINT32_MAX;
        BotGuideRoute const* RewardRefusedRoute = nullptr;
        uint32 RewardRefusedFirstMs = 0;
        uint32 RewardRefusedLastMs = 0;
        /// The `talk` row whose creature's spell click sends the bot on a taxi path (Scourge Gryphon 29501's
        /// 54575, SPELL_EFFECT_SEND_TAXI): the row it clicked on, the clicks made, when the last was, and whether the
        /// flight started (the row is done when it lands).
        uint32 TaxiClickStep = UINT32_MAX;
        BotGuideRoute const* TaxiClickRoute = nullptr;
        uint32 TaxiClickTries = 0;
        uint32 TaxiClickMs = 0;
        bool TaxiClickFlown = false;
        bool TaxiHoldLogged = false;        ///< the row's `taxi_flight` hold line is written once
    };

    /// Item and spell use rows: quest items, corpses, scene items, self-buffs, gameobject uses, step casts and fishing.
    /// Owned by BotQuestMgrUse.cpp, BotQuestMgrUseObjective.cpp and BotQuestMgrStepSpell.cpp.
    struct ItemUseState
    {
        // The scene item's use on this step (UseSceneItem): when it was used and how often.
        uint32 SceneUseMs = 0;
        uint32 SceneStep = UINT32_MAX;
        uint32 SceneUses = 0;
        uint32 SceneWalkStep = UINT32_MAX;
        float SceneX = 0.0f, SceneY = 0.0f, SceneZ = 0.0f;
        // The step whose scene point was moved onto the item spell's spell-focus object (logged once).
        uint32 SceneFocusStep = UINT32_MAX;
        bool SceneSeated = false;
        // A self-buff `use` row (DoSelfBuffUse) and the keep-up of its aura on the later rows of its quest
        // (KeepSelfBuffUp). SelfBuffKey is the step-open stamp the counters belong to; SelfBuffWalk* the point the
        // walk into the spell's area heads for (logged once per point). The pending cast is confirmed by the aura
        // (NoteSelfBuffAura): kind 0 none, 1 the row's own use, 2 a keep-up.
        uint32 SelfBuffKey = UINT32_MAX;
        uint32 SelfBuffStep = UINT32_MAX;
        uint32 SelfBuffFails = 0;
        uint32 ItemMissingStep = UINT32_MAX;        // the `use` row whose item is missing at its point, and since when
        uint32 ItemMissingMs = 0;
        uint32 EmoteStep = UINT32_MAX;              // the row whose criteria tree counts a text emote, its last emote and their number
        uint32 EmoteMs = 0;
        uint32 EmoteTries = 0;
        uint32 SelfBuffCasts = 0;
        int32 SelfBuffWalkPoint = -1;
        uint8 SelfBuffPendingKind = 0;
        uint32 SelfBuffPendingSpell = 0;
        uint32 SelfBuffPendingItem = 0;
        uint32 SelfBuffPendingQuest = 0;
        uint32 SelfBuffPendingMs = 0;
        BotGuideRoute const* KeepUpRoute = nullptr;
        uint32 KeepUpStep = UINT32_MAX;
        uint32 KeepUpOpenMs = 0;
        uint32 KeepUpQuest = 0;
        uint32 KeepUpItem = 0;
        uint32 KeepUpSpell = 0;
        uint32 KeepUpUseStep = 0;
        uint32 KeepUpFails = 0;
        bool KeepUpStopLogged = false;

        // A step-point gameobject use in flight: the objective
        // total before the use (-1 = none), the object's entry and the use time.
        // Cleared by Advance.
        int32 GoUseBefore = -1;
        uint32 GoUseEntry = 0;
        uint32 GoUseMs = 0;
        /// A `cast` step's cast in flight - the quest's objective total before it (-1 = none),
        /// the spell actually cast (the step's spell, or the recipe a trade-skill spell stands for), when.
        int32 CastBefore = -1;
        uint32 CastSpell = 0;
        uint32 CastMs = 0;
        /// A `cast` step's open-lock cast (OpenStepObject): the object picked, when the cast in flight was sent
        /// (0 = none), the casts made and walks started, and the object's states before the cast.
        ObjectGuid OpenObject;
        uint32 OpenCastMs = 0;
        uint32 OpenTries = 0;
        uint32 OpenWalks = 0;
        uint32 OpenLootState = 0;
        uint32 OpenGoState = 0;
        uint32 OpenViewerGoState = 0;
        /// A `cast` step's fishing loop (FishStepSpell), keyed by the step's open time: the standing spot and
        /// the bearing to open water chosen for it, the casts made, the casts since the objective last rose, the
        /// objective count at that rise and the bobbers already used.
        uint32 FishKey = 0;
        bool FishSpotSet = false;
        float FishX = 0.0f;
        float FishY = 0.0f;
        float FishZ = 0.0f;
        float FishAngle = 0.0f;
        uint32 FishCasts = 0;
        uint32 FishCastsSinceCredit = 0;
        int32 FishCount = -1;
        uint32 FishWalks = 0;
        std::set<ObjectGuid> FishUsedBobbers;   // bot-state: owner State

        // Quest-item use: throttle repeated attempts so a failed
        // cast (line of sight, cooldown, ...) does not spam every tick.
        uint32 LastItemUseMs = 0;
        // Consecutive core refusals of the quest item used on its target, for the step opened at ItemUseKey.
        uint32 ItemUseKey = UINT32_MAX;
        uint32 ItemUseStep = UINT32_MAX;
        uint32 ItemUseFails = 0;
        // Consecutive landed uses without objective progress (the uses on one creature the bot fights are one), and the objective total the streak started at.
        uint32 ItemUseLanded = 0;
        int32 ItemUseTotal = 0;
        // Every landed quest-item use (never reset) and the entry of the creature the last one landed on: a bound use
        // row reads them to see that its use landed this tick (HandOverToBoundTalkRow).
        uint32 ItemUseLandedCount = 0;
        uint32 ItemUseLandedEntry = 0;
        ObjectGuid ItemUseLandedGuid;
        // The step (and its open key) whose item lands on a creature whose gossip hello credits the row's objective
        // without crediting it: its use row opens that gossip (CreditGossipHelloProxyObjective) instead of using the item.
        uint32 ItemUseHelloStep = UINT32_MAX;
        uint32 ItemUseHelloKey = UINT32_MAX;
        // The creatures this step's item use landed on (SPELL_CAST_OK), same key as the streak above. The next
        // pick skips them: a creature whose SmartAI SPELLHIT credit is NOT_REPEATABLE credits once per life (a respawn has
        // a new guid).
        std::set<ObjectGuid> ItemUseSeeded;   // bot-state: owner State
        // The creatures this step's item use walked toward without closing on them (ItemUseApproachStalled), or whose
        // use before a fight the core refused (UseConditionItemBeforeFight), same key as the streak above: no pick
        // returns them again.
        std::set<ObjectGuid> ItemUseUnreachable;   // bot-state: owner State
        // The corpses a corpse-use item was used beside (each one once), the entries whose corpses took the item with
        // no objective progress, each entry's uses in a row that credited nothing, and the last use waiting for its
        // progress: corpse entry, objective total, time.
        std::set<ObjectGuid> CorpseUseDone;   // bot-state: owner State
        std::set<uint32> CorpseUseNoCredit;   // bot-state: owner State
        std::map<uint32, uint32> CorpseUseMisses;   // bot-state: owner State
        uint32 CorpseUsePendingEntry = 0;
        int32 CorpseUsePendingTotal = 0;
        uint32 CorpseUsePendingMs = 0;
        // The item-use walk's approach watch: the creature walked to, when its distance last dropped a yard below its
        // best, that best, and the watch's last tick.
        ObjectGuid ItemUseApproachTarget;
        // The hidden creature WalkIntoAim walks around, the places that see it (the front one is walked to), and whether none
        // was found.
        ObjectGuid AimTarget;
        std::vector<Position> AimPlaces;   // bot-state: owner State
        bool AimWalking = false;
        bool AimNone = false;
        uint32 ItemUseApproachSinceMs = 0;
        uint32 ItemUseApproachTickMs = 0;
        float ItemUseApproachBest = 0.0f;
        uint32 ItemSelfCastMs = 0;     // last cast of a self-crediting quest item

        // The step whose quest item was already used *on itself* (the summon/credit shape of
        // TryUseQuestItemOnObjective): one use per step entry. The summon needs a tick to land and
        // the credit is the following kill/collect steps' business, while a repeated cast would
        // pile up summons (the Gift of Naias' event summons Naias with a 50-minute despawn).
        // Cleared by Advance with every other per-step field.
        uint32 ItemUseSelfStep = UINT32_MAX;
    };

    /// The scripted event of the current step (DoScriptedEvent). Owned by BotQuestMgrScriptedEvent.cpp.
    struct ScriptedEventState
    {
        // The scripted event of the current step (DoScriptedEvent): which step/quest it is for,
        // its phase (0 start, 1 hold, 2 done - the step's own action runs), when the trigger went out,
        // how often it was sent, and whether the bot was seated in the scene's vehicle during the hold.
        uint32 EventStep = UINT32_MAX;
        uint32 EventQuest = 0;
        uint8 EventPhase = 0;
        uint32 EventStartMs = 0;
        uint32 EventSends = 0;
        uint8 EventRearms = 0;
        uint32 EventResetWaitMs = 0;   // when the start found no actor alive at the trigger (0 = not waiting)
        int64 EventProgressAtStart = -1;   // the row's objective progress when the trigger went out (-1 = none)
        bool EventSeated = false;
        bool EventWalkLogged = false;
        // The last location-triggered event (areatrigger / at_spawn) this bot started and held
        // through or got credit from: its quest, trigger kind and id. A later step of the same quest naming the
        // same trigger does not hold again - it goes straight to its act phase (DoScriptedEvent).
        uint32 EventDoneQuest = 0;
        uint8 EventDoneTrigger = 0;
        uint32 EventDoneTriggerId = 0;
        // An at_spawn walk that reached the step point outside the trigger walks to its centre instead.
        bool EventAtCentre = false;
        uint32 EventInsideWaitMs = 0;   // when the at_spawn walk reached the trigger's centre still outside (0 = not yet)
    };

    /// Quest vehicles, carried rides and possessed units. Owned by BotQuestMgrVehicle.cpp.
    struct RideState
    {
        uint32 VehicleLaunchMs = 0;     // getMSTime() of the last trajectory (launch) spell cast from a quest vehicle
        // DriveVehicleLeg's ride clicks that left the bot unseated in this step attempt (route, step and attempt
        // id they count for), the last click's time (one click per BOT_RIDE_CLICK_INTERVAL_MS), and the vehicle the
        // seated line was written for (once per boarding).
        uint32 RideClickCount = 0;
        uint32 RideClickMs = 0;
        BotGuideRoute const* RideClickRoute = nullptr;
        uint32 RideClickStep = UINT32_MAX;
        uint64 RideClickAttempt = 0;
        std::string RideClickOutcome;
        ObjectGuid RideSeatedVehicle;
        // The spellclick vehicle DriveVehicleLeg walks to (kept while it stays clear of hostile elites, so a
        // patrol's step does not flip the pick every tick), and the rewinds a `use` row without an item made to its
        // quest's `|invehicle` leg after the bot lost the vehicle (route, quest and count; capped).
        ObjectGuid RidePick;
        BotGuideRoute const* VehicleLegRewindRoute = nullptr;
        uint32 VehicleLegRewindQuest = 0;
        uint32 VehicleLegRewinds = 0;
        // The bot's last vehicle exit was its own (DriveControlledVehicle's leave): a vehicle the bot left is
        // not "lost", so no rewind to its leg follows. Cleared on the next seat.
        bool SelfLeftVehicle = false;
        // A `use` row's vehicle spell (a seat's bar ability: Horseman's Call 52362) - the step it was cast on
        // and when, so the bot holds seated while the quest's credit comes and recasts only once the spell is ready.
        uint32 VehicleRowCastStep = UINT32_MAX;
        uint32 VehicleRowCastMs = 0;
        bool VehicleRowCastOk = false;
        uint32 VehicleRowSummonDiagStep = UINT32_MAX;
        // When the bot took its current seat, and the vehicles it left because the seat gave it no control
        // (not picked again).
        uint32 RideSeatedMs = 0;
        // The vehicle the bot controls and where it stood on the first tick the bot drove it (the summoned whelp 186771 on
        // the training platform): a flying weapon the bot summoned is flown back there and left once its spells serve no
        // open objective.
        ObjectGuid RideBoardVehicle;
        Position RideBoardPos;
        /// The nodes left of the line SteerVehicle flies the ridden vehicle on, its end last.
        std::vector<G3D::Vector3> RideFlightPath;
        GuidSet RideSkip;   // bot-state: owner State
        // The wait for a vehicle clear of the elites (route, step and start), once per step.
        BotGuideRoute const* RideWaitRoute = nullptr;
        uint32 RideWaitStep = UINT32_MAX;
        uint32 RideWaitMs = 0;
        uint32 RideNoneStep = UINT32_MAX;
        // The walk toward the nearest spawn of the `use` row's vehicle when none stands in reach (once per step
        // attempt): back at Salanar from the Realm's re-entry, the nearest Acherus Deathcharger 28782 spawn is 160 yd off.
        BotGuideRoute const* RideSpawnRoute = nullptr;
        uint32 RideSpawnStep = UINT32_MAX;
        uint64 RideSpawnAttempt = 0;
        bool RideSpawnDone = false;
        uint32 RideSpawnStartMs = 0;
        uint32 RideSpawnEntry = 0;
        float RideSpawnX = 0.0f, RideSpawnY = 0.0f, RideSpawnZ = 0.0f;
        // The friendly creature whose gossip hello credits the kill row and whose guards the row hunts first: the
        // target layer's objectives are the guards whose reach still covers it (FightableHelloGuards).
        BotGuideRoute const* GuardedHelloRoute = nullptr;
        uint32 GuardedHelloStep = UINT32_MAX;
        ObjectGuid GuardedHello;
        /// The friendly or busy objective creature a kill row walks to, kept while the row finds it.
        ObjectGuid FriendlyTarget;
        uint32 FriendlyTargetStep = UINT32_MAX;
        // The `use` row's vehicle that a hostile passenger rides (an Acherus Deathcharger 28782 and its Dark Rider
        // of Acherus 28768 accessory, whose script clears the spellclick until it dies): the passenger is the step's kill
        // target, handed to the target layer, until it dies and the freed vehicle is boarded.
        BotGuideRoute const* KillPassengerRoute = nullptr;
        uint32 KillPassengerStep = UINT32_MAX;
        ObjectGuid KillPassenger;
        ObjectGuid KillPassengerVehicle;
        float RidePickWalkBestYd = 0.0f;   // the closest the bot came to its picked `use` row vehicle
        // The seat of a carried ride (a vehicle on another vehicle that runs its own path: 24438's caravan 44928
        // on the Stagecoach Harness 43336) - logged once when the bot is seated and once when it is set down.
        ObjectGuid CarriedRideSeat;
        /// The vehicle the bot used as a weapon this seat (its spells served an open objective); cleared when unseated.
        ObjectGuid WeaponVehicle;
        uint32 CarriedRideEntry = 0;
        uint32 CarriedRideRootEntry = 0;
        uint32 SetDownWatchUntilMs = 0; // UpdateBot logs its gates once a second for 45 s after a set-down
        uint32 SetDownWatchLastMs = 0;
        ObjectGuid EscapeCastVehicle; // the vehicle whose escape spell the bot cast (once per seat)
        uint32 EscapeCastMs = 0;      // when that escape spell was cast
        // A unit the bot possesses (CHARM_TYPE_POSSESS: the Eye of Acherus 28511 for 12641) driven by a step's
        // Zygor `|petaction N`. The quest the pet actions serve, its objective counters when the last credit was logged
        // (one `credited` line per objective that grows), the last firing, and the flight issued to the unit.
        uint32 PetActionQuestId = 0;
        std::vector<int32> PetActionObjectiveData;
        uint32 PetActionSlot = 0;
        uint32 PetActionSpell = 0;
        uint32 PetActionFiredMs = 0;
        uint32 PetActionFireCount = 0;
        uint32 PetActionFiredStep = 0;  // 1 + the step whose no-objective pet action (a recall) was fired
        ObjectGuid PossessedGuid;
        bool PossessMoving = false;
        float PossessMoveX = 0.0f, PossessMoveY = 0.0f, PossessMoveZ = 0.0f;
        uint32 PossessWaitLogMs = 0;
        uint32 PossessFreeMs = 0;       // since when the unit is neither rooted nor on a path of its own (0 = it is)
        bool PossessControlled = false; // the unit has been flown by the bot once (no settle wait after that)
        uint32 PossessRegainCount = 0;
        /// The targets a quest vehicle's spell is not aimed at again, with the getMSTime() they were set
        /// (expire after BOT_VEHICLE_TARGET_SKIP_MS): one it already hit (Throw Torch: the stalker despawns 3 s later)
        /// and one the server refused as out of range.
        std::map<ObjectGuid, uint32> VehicleTargetSkip;   // bot-state: owner State
    };

    /// The target layer, loot, hazard avoidance, the pack retreat, deaths at the step and the objective approach. Owned
    /// by BotQuestMgrCombat.cpp.
    struct CombatState
    {
        // Set while UpdateGoalLayers runs: what a goal without a guide route works on.
        GoalWork const* Goal = nullptr;
        // Set while GoalTravel runs: StopForRoute leaves its reason in GoalTravelFailure and stops nothing.
        bool GoalTravelling = false;
        std::string GoalTravelFailure;

        ObjectGuid AttackTarget;
        // The target layer's memory, the hints the step gives it, and the corpses its
        // kills left to loot (with the time each died).
        BotTargetState Layer;
        BotTargetHints LayerHints;
        BotHunt::State Hunt;            // the open-world hunt (BotQuestMgrHunt.cpp)
        std::vector<std::pair<ObjectGuid, uint32>> PendingLoot;
        uint32 LootScanMs = 0;           // the last time the queue looked for corpses nobody queued
        std::vector<ObjectGuid> LootScanQueued;   // corpses that scan queued once (a dropped one is not queued again)
        // The one walk leg an area-loot pass may take to its stand spot - whether it is
        // under way, when it started, the yards walked so far and where the bot was last tick.
        bool LootLegActive = false;
        uint32 LootLegStartMs = 0;
        float LootLegYards = 0.0f;
        float LootLegLastX = 0.0f, LootLegLastY = 0.0f;

        // Ground-effect avoidance: set while the bot is walking
        // out of a harmful ground effect (dynamic-object area aura, or a
        // creature's periodic-trigger fire).
        bool HazardAvoidActive = false;
        ObjectGuid HazardSource;
        // How many times the current step has been interrupted by a hazard. A
        // step that keeps sending the bot back into an effect is skipped.
        uint32 HazardAvoidCount = 0;

        // The pack retreat: set while a fight at a
        // *correctly scaled* step is going badly and the bot is walking out of
        // it instead of trading blows until it dies - which is what the live
        // `step_kills_bot` rows are (`Kurzen Jungle Fighter`-class content the
        // core scales to the bot's own level, with the camp around the target
        // joining in). `RetreatX/Y/Z` is the regroup point (computed away from
        // the attackers at `Bot.Retreat.Distance`, and
        // the candidate line of that ring that does not add a creature the fight
        // has not picked up yet), `RetreatDirX/Y` is the direction it was computed
        // from, `RetreatLastX/Y` is where the bot stood at the previous re-aim (a
        // re-aim that follows a walk which did not move it re-chooses the line
        // instead of re-issuing a blocked one), `RetreatStartMs` bounds one
        // break-off **cycle**, and `RetreatCount` is how many times the current
        // step has been abandoned this way (the number the log reads).
        // Reset by every step change and by a death: a retreat is about the fight
        // that is happening, not about the step.
        bool RetreatActive = false;
        uint32 RetreatQuietUntilMs = 0;     // no new break-off before this (a spent retreat)
        float RetreatX = 0.0f;
        float RetreatY = 0.0f;
        float RetreatZ = 0.0f;
        float RetreatDirX = 0.0f;
        float RetreatDirY = 0.0f;
        // Where the bot stood at the previous re-aim: a re-aim
        // that follows a walk which did not move the bot is a blocked line, and the
        // direction has to be re-chosen rather than re-issued.
        float RetreatLastX = 0.0f;
        float RetreatLastY = 0.0f;
        uint32 RetreatStartMs = 0;
        uint32 RetreatMoveMs = 0;
        uint32 RetreatLogMs = 0;
        uint32 RetreatCount = 0;

        // How many times the current step has killed the bot.
        // The corpse-recovery layer (`BotAI::HandleCorpseRecovery`) revives a dead
        // or ghost bot at full health a few seconds later, so a step whose content
        // the bot cannot survive is a death loop: a fresh watchdog budget on every
        // death would refresh the very timeout that is supposed to end it, so deaths at one step count
        // and the step is given up like any other step that cannot be executed
        // (DEATH_GIVEUP_COUNT in BotQuestMgr.cpp). Reset by objective progress
        // (the same hook that refreshes the watchdog) and by every step change
        // (`Advance`, a rewind, a route transition) - not by a resurrection,
        // which is the whole point.
        uint32 DeathCount = 0;
        // Deaths at this step to one of its objective creatures that still had at least
        // OUTMATCHED_TARGET_HP_PCT of its health (OUTMATCHED_GIVEUP_COUNT in BotQuestMgr.cpp), and the last such
        // killer. Reset with DeathCount.
        uint32 OutmatchedDeaths = 0;
        uint32 EventRetreats = 0;           // retreats from the step's own summoned creatures without objective progress
        uint32 OutmatchedEntry = 0;
        std::string OutmatchedName;
        float OutmatchedHpPct = 0.0f;
        // The creatures of OutmatchedQuest the bot stopped hunting after OUTMATCHED_GIVEUP_COUNT lost fights, and the
        // spawned creatures that credit the same objective (or progress bar) in their place.
        uint32 OutmatchedQuest = 0;
        std::set<uint32> OutmatchedAvoid;   // bot-state: owner State
        std::vector<uint32> OutmatchedOthers;   // bot-state: owner State

        // Approach bookkeeping for the objective creature: the guid
        // last walked to, the distance seen on that attempt, and when the last
        // retry was issued. A rejected spline leaves the point generator installed
        // but motionless, so the move has to be re-issued or the bot stands there
        // forever.
        ObjectGuid ApproachTarget;
        float ApproachDistance = 0.0f;
        uint32 ApproachRetryMs = 0;
        // The strengthening objects used, or given up on, before an elite objective is opened, with the time of each.
        std::vector<std::pair<ObjectGuid, uint32>> BoonsTried;
        ObjectGuid BoonWalk;
        uint32 BoonWalkSinceMs = 0;
        // The victim a ranged posture stands in its stand-off of with no fight started, since when, and whether it
        // has walked in to melee for it (`EngageObjectiveCreature`).
        ObjectGuid EngageStallTarget;
        uint32 EngageStallSinceMs = 0;
        bool EngageStallClosed = false;
        // WalkableObjective's navmesh-path answer per creature (Below: how far under it the path ends, 0 when it
        // reaches it), re-read after 5 s or once the creature moved. Cleared when a step opens.
        struct ObjectiveReach
        {
            uint32 CheckedMs = 0;
            float X = 0.0f;
            float Y = 0.0f;
            float Z = 0.0f;
            float Below = 0.0f;
        };
        std::map<ObjectGuid, ObjectiveReach> ObjectiveReachCache;   // bot-state: owner State
    };

    /// The rest window: the gate, the forced rest, Recuperate, consumables and the move to a safe rest spot. Owned by
    /// BotQuestMgrRest.cpp.
    struct RestWindow
    {
        // --- The rest window -------------------------------------
        bool RestActive = false;
        /// Rest.start's opener, repeated on its rest.end.
        char const* RestOpenedBy = "-";
        uint32 RestStartMs = 0;
        uint32 RestHeldMs = 0;      // last tick the gate held
        // `.bots rest <bot> [seconds]` holds a rest open until this tick (0 = none).
        uint32 ForcedRestUntilMs = 0;
        float ForcedRestLine = 0.0f;
        uint32 RestStep = 0;
        float RestStartPct = 0.0f;
        float RestLine = 0.0f;
        bool RestRecuperate = false;
        // Why a rest ended, and which rest this is.
        char const* RestExit = nullptr;     // label of the last quest-tick path that ran instead of the gate
        char const* RecupEnd = nullptr;     // how the last aura 1231418 ended
        bool RecupSeen = false;
        float RecupPrevHp = 100.0f;
        float RecupPrevX = 0.0f;
        float RecupPrevY = 0.0f;
        uint32 RestCounter = 0;
        uint32 RestId = 0;
        uint32 RestSeg = 0;
        uint32 RestReleaseMs = 0;
        uint32 RestReleaseStep = 0;
        // The consumables of the rest window, and which resource held it.
        float RestStartMana = 100.0f;
        bool RestHeldHealth = false;
        bool RestHeldMana = false;
        bool RestLastMana = false;      // the latest tick's rule held on mana (RestLine is a mana pct)
        bool RestReady = false;         // the latest tick's rule was `rest ready`
        bool RestUsedFood = false;
        bool RestUsedDrink = false;
        // A rest on a spot where the core deals environmental damage first moves to a safe point.
        bool RestMoveActive = false;
        char const* RestMoveHarm = "none";
        float RestMoveX = 0.0f, RestMoveY = 0.0f, RestMoveZ = 0.0f;
        float RestMoveBestDist = 0.0f;
        uint32 RestMoveProgressMs = 0;      // the last tick the bot came closer to the safe point
        // The spot a rest was refused at (no safe point); the next rest within 10 yd before the timer ends is
        // refused again without a search or a log line.
        uint32 RestRefuseMap = 0;
        float RestRefuseX = 0.0f, RestRefuseY = 0.0f;
        uint32 RestRefuseUntilMs = 0;
        char const* RestRefuseHarm = "none";
    };

    /// The step's event spans, the activity segments and the step diagnostics. Owned by BotQuestMgrActivity.cpp.
    struct EventSpans
    {
        // Step diagnostics (Bot.Questing.Debug): the step index and
        // reason last logged, so a step that retries every tick explains itself
        // once instead of flooding; DiagEnteredStep tracks the cursor log.
        uint32 DiagStepIndex = UINT32_MAX;
        std::string DiagReason;
        uint32 DiagEnteredStep = UINT32_MAX;
        // What the event log last wrote for this bot - the guide step a Guide.step.open was written for (the
        // routed trip's trip_open, its hop and the walk watchdog state are Trip's).
        BotGuideRoute const* EvRoute = nullptr;
        uint32 EvStep = UINT32_MAX;
        uint32 EvStepOpenMs = 0;
        uint32 MoveHoldEventKey = UINT32_MAX;   // EvStepOpenMs the pending-teleport hold was logged for
        // The guide-step attempt row open for this bot (0 = none); the routed trip's and its hop's are Trip's.
        uint64 EvAttemptId = 0;
        // The per-update accounting (UpdateActivity). Running counters since the bot's State was made; each
        // open span and the open segment keep a snapshot of them taken when they opened (Snap), so a close writes the
        // difference. `LastMs` is the last time the counters were flushed to (an update, or a span edge between two).
        struct ActivitySnap
        {
            bool Open = false;
            int64 AtMs = 0;
            int64 Ms[BOT_ACTIVITY_CLASSES] = {};
            double OdometerYd = 0.0;
            uint32 Repaths = 0;
            double MaxStepYd = 0.0;                 // the largest single-update move while open (not a difference)
        };
        struct Activity
        {
            uint64 Guid = 0;
            int64 LastMs = 0;                       // 0 = never flushed
            BotActivityClass Cur = BotActivityClass::Unclassified;  // the class of the last update
            int64 Ms[BOT_ACTIVITY_CLASSES] = {};
            double OdometerYd = 0.0;
            uint32 Repaths = 0;
            bool HasPos = false;                    // the position of the last update
            uint32 Map = 0;
            float X = 0.0f, Y = 0.0f;
            bool PointActive = false;               // a point movement generator was active at the last update
            uint32 SplineId = 0;                    // the point movement's spline id last seen
            int32 PathResult = -1;                  // its PathGenerator result (BotSteer's leg), -1 = not known
            ActivitySnap Attempt, Trip, Hop, Seg;
            // The open segment: its row (written at the first update after it opened, so a segment that closes in
            // the same ms it opened is never written) and the descriptors whose change ends it.
            bool SegWritten = false;
            uint64 SegId = 0;
            BotEventLog::SegmentOpen SegRow;
            uint8 Goal = 0;
            uint8 Situation = 0;
            ObjectGuid Target;
            bool Ending = false;                    // logout: no segment opens after the one it closed
        };
        Activity Act;
        // Why the next step change closes the open attempt as interrupted (null = superseded), and what `Advance`
        // closes it as when the caller is not completing the step (skipped).
        char const* EvWhy = nullptr;
        /// Why the open step is done, set by the site that advances it, written on its `Guide.step.done` row.
        char const* EvDoneWhy = nullptr;
        char const* EvAdvanceAs = nullptr;
    };

    /// A questing bot's state, one sub-struct per subsystem (each names the file that owns it); a member keeps its
    /// name, so `state.X` reads it whichever sub-struct holds it.
    struct State : RouteCursor, RouteHolds, StepBudget, TripTravel, WalkState, StepLedger, BoundRowState, InteractionState,
        ItemUseState, ScriptedEventState, RideState, CombatState, RestWindow, EventSpans
    {
        /// The part of the open layer hold the interaction clock does not charge at \a now.
        uint32 OpenLayerHoldMs(uint32 now, uint32 capMs) const
        {
            if (!LayerHoldMs || LayerHoldStep != Step || LayerHoldKey != EvStepOpenMs || Phase != BudgetPhase::Interact
                || int32(now - LayerHoldMs) < 0 || LayerUnchargedMs >= capMs)
                return 0;
            return std::min({ now - LayerHoldMs, capMs - LayerUnchargedMs, PhaseElapsedMs(now) });
        }
    };

    /// Move the cursor past every remaining step of \a questId (a quest whose steps cannot
    /// credit anything is skipped as a unit - see State::GivenUpQuests).
    void AdvancePastQuest(Player* bot, State& state, uint32 questId, char const* endedBy = "skipped");
    void LeaveGivenUpQuest(Player* bot, State& state, uint32 questId);
    bool RowBelongsToQuest(State const& state, uint32 index, uint32 questId) const;
    /// The given-up quests that outlive the session (`character_bot_route.giveups`) and their restore on a resumed cursor.
    static std::string PersistedGiveUps(State const& state);
    static void RestoreGiveUps(State& state, std::string const& stored);
    /// State::RewindBudgets as `quest=rewinds:turnin:total:relogged;` each, for the quests still incomplete, and its restore.
    static std::string PersistedRewinds(Player const* bot, State& state);
    static void RestoreRewinds(State& state, std::string const& stored);

    /// \a mapId is a dungeon or raid map (`Map.db2` `InstanceType`) \a bot is not running: it stands outside it,
    /// is in no Dungeon Finder group and no member of its group is inside it.
    static bool InstanceOutOfReach(Player const* bot, uint32 mapId);
    /// \a quest is a dungeon or raid quest by its `QuestInfo` (Dungeon, Heroic, Raid and its sizes).
    static bool IsGroupInstanceQuest(Quest const* quest);
    /// The dungeon or raid map holding every spawn of the creatures \a step targets - its named creatures, its
    /// objective's creature, the loot-source creatures of its item or its objective's item - when each of those maps
    /// is `InstanceOutOfReach` for \a bot, `INSTANCE_MAP_UNSPAWNED` when none of them is spawned anywhere; 0 otherwise (no
    /// target creature, or a spawn on any other map).
    static uint32 RowTargetInstanceMap(Player const* bot, BotGuideStep const& step);
    /// `RowTargetInstanceMap`'s answer for a row whose target creatures have no spawn on any map.
    static constexpr uint32 INSTANCE_MAP_UNSPAWNED = 0xFFFFFFFEu;
    /// The instance row \a index of \a route needs: a dungeon or raid quest (`IsGroupInstanceQuest`) the bot does not
    /// hold complete or rewarded, whose row lies on a map `InstanceOutOfReach` or whose targets do
    /// (`RowTargetInstanceMap`); 0 otherwise.
    static uint32 RowInstanceMap(Player const* bot, BotGuideRoute const* route, uint32 index);
    /// The instance map of a row of \a questId in \a route (`RowInstanceMap`) when \a questId is a dungeon or raid
    /// quest (`IsGroupInstanceQuest`); 0 otherwise.
    static uint32 QuestInstanceRowMap(Player const* bot, BotGuideRoute const* route, uint32 questId);
    /// Give \a questId up for this route pass as instance content on \a mapId: one ledger row
    /// (`instance_content`), one `Guide.quest.given_up` event naming \a at, and the quest joins
    /// `State::GivenUpQuests`, so every later row of it is skipped. Does not move the cursor.
    void GiveUpInstanceContent(Player* bot, State& state, uint32 questId, uint32 mapId, char const* at);
    /// Before a trip to the cursor's row is armed: an off-map row of a quest this pass gave up on, or any row of a
    /// quest given up as instance content, is passed, and a row `RowInstanceMap` answers gives its quest up
    /// (`GiveUpInstanceContent`) and is passed. @return the rows passed.
    uint32 SkipInstanceContentRows(Player* bot, State& state);
    /// The cursor's row names no quest and shares its guide step (`Order`) with a row of a quest this pass gave up
    /// as instance content (`GiveUpInstanceContent`).
    bool IsInstanceContentSubRow(State const& state) const;

    /// Select and resume the bot's route on the first tick of a session: the
    /// persisted `character_bot_route` cursor when it still applies to this bot,
    /// the route `SelectRoute` picks otherwise. Idempotent; the resume/start and
    /// the cross-map travel decision are logged exactly once, which is why the
    /// instance hold calls it too - a bot that logs in *inside* an instance still
    /// says which route it is holding.
    void EnsureStarted(Player* bot, State& state, uint32 now);
    /// The guides the bot finished, its deaths per route and its played time per level, read from the database into
    /// \a state. The first call asks for them; true once they are in. \a wait reads
    /// them on the calling thread (a console command).
    bool ReadRouteHistory(Player* bot, State& state, bool wait);
    /// A start zone bots cannot quest (Bot.StartFastForward.*) is rewarded through and left.
    /// True while it owns the tick (waiting for the zone's intro, or the teleport it just issued).
    bool TryStartFastForward(Player* bot, State& state, uint32 now);
    /// A route parked on a Bot.StartParkExit.Maps start map leaves for the team hub (Bot.StartFastForward.Alliance/Horde).
    bool TryStartParkExit(Player* bot, State& state);
    /// Drop the bot's route cursor - the in-memory one (BotMgr::_botRoutes) and its
    /// `character_bot_route` row - so the next EnsureStarted selects afresh.
    static void DropRouteCursor(ObjectGuid guid);

    void Advance(Player* bot, State& state);
    static void ResetStepInteraction(State& state);
    /// A bound row is done when its complete condition holds (unknown = false) or its
    /// quest is finished (rewarded, complete, or not on the log).
    bool IsBoundStepDone(Player* bot, BotGuideStep const& step) const;
    /// The route index a persisted cursor resumes at (its Zygor step's first row).
    static uint32 CursorIndexIn(BotGuideRoute const& route, BotRouteCursor const& cursor);
    /// The `step_order` a cursor at route index `index` persists.
    static uint32 CursorStepOrder(BotGuideRoute const& route, uint32 index);
    /// The bound group of row `index`: [first, end) of the consecutive Bound rows with its Order.
    void BoundGroupRange(State const& state, uint32 index, uint32& first, uint32& end) const;
    /// Step past the whole bound group of the cursor's row (its complete holds).
    void AdvancePastBoundGroup(Player* bot, State& state);
    /// A bound use row whose item credits, by effects of its own on-use spells, only objectives that are full, while the
    /// objective the row names is still open for the other rows of its group: the item has nothing left to do.
    static bool IsBoundUseRowSpent(Player* bot, BotGuideStep const& step);
    /// A bound `cast` row whose spell the bot neither knows nor has on an override action bar has nothing to do.
    static bool IsBoundCastRowSpent(Player const* bot, BotGuideStep const& step);
    /// Counts a turn of a bound group's row that ended at once; a whole rotation of them pauses the group
    /// (HoldIdleBoundGroup).
    static void NoteBoundTurn(State& state, uint32 groupFirst, uint32 groupSize);
    /// True while the bound group of \a step pauses after a rotation in which no row acted.
    bool HoldIdleBoundGroup(Player* bot, State& state, BotGuideStep const& step) const;
    /// The cursor's bound row has done its action (or has nothing to do now): the next bound
    /// row of its group that applies and is not a spent use row, wrapping to the first; a group of one repeats its row.
    void NextBoundRow(Player* bot, State& state);
    /// A bound use row whose item landed on a creature without crediting the objective, in a group with a talk row on
    /// that creature's entry (Zygor's "use the jar near the frogs, then click the frogs"): the cursor moves to that
    /// talk row, whose interaction is what credits. True when it moved.
    bool HandOverToBoundTalkRow(Player* bot, State& state, uint32 entry);
    /// Walk a bound group whose current hunt point is empty to the nearest unvisited one. Off: the
    /// rotation does not apply (off, one point); TargetInReach: a group target is in reach (another row acts);
    /// AllEmpty: every point was found empty (the respawn wait follows).
    enum class HuntRotation { Off, Walking, TargetInReach, AllEmpty };
    HuntRotation RotateHuntPoints(Player* bot, State& state, BotGuideStep const& step, uint32 questId, uint32 entry,
        uint32 first, uint32 end);
    static void ClearHuntPoints(State& state);
    /// The step's bound group left an empty hunt point for another one on the bot's side of the map.
    static bool HuntsAwayFromPoint(Player const* bot, State const& state);
    // Allow Multi-Interact goobers, each used once per player for a quest. The lists belong to one quest at a time.
    static void ResetUsedGoobers(State& state, uint32 questId);
    static bool IsSpentGoober(Player const* bot, State const& state, GameObject const* go);
    static void MarkGooberUsed(State& state, GameObject const* go);
    // The nearest spawn of `entry` on the bot's map, within reach of a walk, that the bot has not used or visited.
    static bool FindUnusedGooberSpawn(Player const* bot, State const& state, uint32 entry, Position& spawn);
    // A `click` row that has used a goober of its entry, with its objective open and an unused spawn left: the row's
    // work is at the spawns, not at its guide point.
    static bool HuntsUnusedGooberSpawns(Player const* bot, State const& state, BotGuideStep const& step);
    // A usable goober of `entry` at `spawn`, in search range and not spent for this bot.
    static bool HasUnspentGooberAt(Player* bot, State const& state, uint32 entry, Position const& spawn);
    // Walks to the nearest unused spawn of `entry` and keeps to it until it is used or visited. False with nothing used
    // yet, or with no unused spawn left.
    bool WalkToUnusedGooberSpawn(Player* bot, State& state, uint32 questId, uint32 entry);
    /// The creature \a guid was spell-clicked in vain several times and is left alone for a while.
    static bool SpellClickIsSpent(State const& state, ObjectGuid const& guid);
    /// \a creature is a better spell-click target than \a best: the nearer one, but the one the bot is on its way to stays
    /// chosen until it is clicked, gone or not reached in time.
    static bool IsBetterSpellClick(Player const* bot, State const& state, Creature const* creature, Creature const* best);
    /// Brings the bot to \a creature, a spell-click target, as close as its click needs.
    void WalkToSpellClick(Player* bot, State& state, Creature const* creature);
    /// A friendly creature that is only there to be spell-clicked takes no click from the bot (its conditions refuse it).
    static bool SpellClickIsClosed(Player const* bot, Creature const* creature);
    /// The bot stands where \a creature can be spell-clicked: in interaction range, and right beside it for a click
    /// spell of melee range and after a click in vain.
    static bool InSpellClickReach(Player const* bot, State const& state, Creature const* creature);
    /// Counts a click of \a guid that credited nothing at once (cleared by a credit).
    static void NoteSpellClick(State& state, ObjectGuid const& guid, bool credited);
    /// When \a spellId, just cast on the bot, teleports some time after it hits, the route holds until the bot has left
    /// the spot or that time is over (TickMovieOrFlight). @return whether it does.
    static bool NoteDelayedTeleport(Player const* bot, State& state, uint32 spellId);
    /// The same for the click spells of a creature of \a entry the bot just clicked.
    static void NoteClickTeleport(Player const* bot, State& state, uint32 entry);
    /// A bound row with no living target: try the group's other rows once, then hold at the
    /// row's point (`walkToPoint`; else the caller's own search walk is the hold) and wait for a
    /// respawn, logged once per wait. False only when the caller is to do its own hold walk.
    /// A bound talk row whose own NPC is alive in reach but could not be talked to: holds by it, and fails the step
    /// with `bound_talk_credits_nothing` once the step's interaction budget has passed since it was first seen.
    bool HoldByUnusableTalkTarget(Player* bot, State& state, BotGuideStep const& step, uint32 questId, bool walkToPoint);
    uint32 FindUnboundClickSourceRow(Player* bot, State const& state, BotGuideStep const& step, uint32 groupEnd) const;
    /// The unbound turn-in row of the talk row's Zygor step whose quest is complete and ends at the row's NPC, when a
    /// later row of the step still names the talk row's objective. UINT32_MAX when there is none.
    uint32 FindUnboundTurnInSourceRow(Player* bot, State const& state, BotGuideStep const& step, uint32 groupEnd) const;
    /// The unbound collect row of the talk row's Zygor step that carries its quest and item objective, when the row's NPC
    /// has no spawn and none is in sight, and a spawned gameobject loots the item. UINT32_MAX when there is none.
    uint32 FindUnboundCollectSourceRow(Player* bot, State const& state, BotGuideStep const& step, uint32 groupEnd) const;
    /// Leaves the bound group for the later row \a row of the same Zygor step. True when the cursor is on it.
    bool MoveBoundCursorTo(Player* bot, State& state, uint32 row);
    bool HoldBoundRow(Player* bot, State& state, BotGuideStep const& step, uint32 questId, uint32 entry,
        bool walkToPoint);
    /// A bound row applies to this bot (no `|only`, or its `|only` is not false).
    bool BoundRowApplies(Player* bot, BotGuideStep const& step) const;
    /// The bound row's own objective is full, its group's complete condition is not met and the quest is still open.
    static bool BoundOtherObjectiveOpen(Player* bot, BotGuideStep const& step);
    /// The nearest spawn, within the reach of a hunt, of a creature that credits another open objective of the row's quest.
    static BotQuestDetail::BotCreatureSpawnPoint const* BoundOpenObjectiveSpawn(Player* bot, BotGuideStep const& step);
    /// A kill row alone at its point whose own objective counts a creature nothing spawns: after a wait for a summon the
    /// objective is credited as an objective row's is. True while it waits, walks or credits.
    bool SkipUnspawnedKillObjective(Player* bot, State& state, BotGuideStep const& step);
    /// A bound row whose own objective is full while its group's complete condition still waits on another open kill
    /// objective of the quest: with a creature near that credits it and can be attacked, the target layer gets it to
    /// fight and the row holds; with none near the bot walks to the nearest spawn of one. False when no such objective or
    /// creature is there.
    bool FightBoundOpenObjective(Player* bot, State& state, BotGuideStep const& step);
    /// A bound `talk`/`target` row.
    void DoBoundTalk(Player* bot, State& state, BotGuideStep const& step);
    void MoveTo(Player* bot, State& state, float x, float y, float z);
    /// A bot in the air (BotTravelMgr::InAir) is never dismounted for an item use or an interaction: it
    /// waits for the landing, and a flying bot with no leg running is set down on the ground under it, or on the floor of
    /// its goal when no walk leads there from that ground. True while it is in the air (the caller waits).
    bool HoldForLanding(Player* bot, State& state);
    /// Zygor's `|walk` row before the current step. A bot on a step whose point is inside a building (its
    /// column reads an indoor WMO group: BotSteer::IndoorColumn) while it stands outside it is walked first to the
    /// nearest preceding `force_walk` row's point of the guide (Mortwake's Tower's door for its top floor), then goes
    /// on. True while that walk runs.
    bool WalkInFirst(Player* bot, State& state, BotGuideStep const& step);
    /// A step on another map whose way in is the guide's `|walk` chain just before it: a bot outside that map
    /// and more than 60 yd from every row of the chain (or away from its cover) is rewound to the chain's first row, at most 3 times
    /// before it reaches the step's map. Checked again after a 30 yd move. True when it rewound.
    bool RewindToWalkInChain(Player* bot, State& state, BotGuideStep const& step);
    /// A satisfied `force_walk` row the rows after it still need (one of them, up to the next `force_walk`
    /// row, is not satisfied): the walk in (or out) is not skipped as done.
    bool ForceWalkLeadsIn(Player* bot, State const& state, uint32 index, uint32 lastQuest) const;
    /// A `force_walk` row that leads out of a building (the nearest preceding row with a point on its map lies in
    /// an indoor WMO column, BotSteer::IndoorColumn, and the next non-`force_walk` row with a point away from it does not)
    /// is passed for a bot already out of it (alive, on the row's map, no vehicle or transport, neither indoors nor in an
    /// indoor column where it stands). True when the row is passed (one Guide.step.walk_out row).
    bool PassWalkOutRow(Player* bot, State& state, uint32 index);
    /// Whether the `force_walk` row at \a index leads out of a building (PassWalkOutRow's two points); judged
    /// once per (route, row). WalkInFirst takes no such row for a way in.
    bool WalkRowLeadsOut(Player* bot, State& state, uint32 index);
    /// A quest-less `talk` row at the point of the nearest preceding `force_walk` row (within 4 rows) that leads
    /// out of a building (the location the compiler inherited from it): that row's index, else -1. No trip goes there: the
    /// talk's action records the NPC only.
    int32 WalkOutPointRow(Player* bot, State& state, BotGuideStep const& step);

    /// `MoveTo` for a target the bot must stand *on*, not within
    /// `BOT_ARRIVE_RANGE` of. A gameobject's interaction volume can be smaller
    /// than that threshold (the core's `GameObject::IsAtInteractDistance` box,
    /// which a lock spell of the bot's can shrink to the bare display box), so
    /// the ordinary arrival distance is what leaves the bot outside it (the
    /// Lightforged Arch refuses the turn-in at the threshold).
    /// \a allowFly = false: never TryFlyTo.
    /// The result is the one arrival test of its callers: Arrived (the bot is within \a arrivalRange by \a metric; no
    /// move is issued), Flying (TryFlyTo took the leg), Walking (BotSteer issued a new MovePoint) or Holding (BotSteer
    /// issued nothing: the same target is in flight, or the move is blocked). \a metric Reach is `GetDistance` (3D
    /// less the bot's combat reach), Horizontal is `BotTravelMgr::HorizontalDistance` (the travel code's 2D measure).
    /// A `|walk` row's trip may fly while the bot is far from the row's point and outdoors: true, with (\a x, \a y, \a z)
    /// pulled back to the walked stretch's start when it lies inside it.
    static bool WalkRowFlyClamp(Player* bot, State const& state, float& x, float& y, float& z);
    BotMoveOutcome MoveToArriving(Player* bot, State& state, float x, float y, float z, float arrivalRange, bool allowFly = true,
        char const* caller = "quest", BotSteer::Issue* issue = nullptr, BotArriveMetric metric = BotArriveMetric::Reach);
    /// The progress watchdog of the step's trip-less quest walk, after this tick's steer call (\a steer what it
    /// issued); true when it fired and opened the stall trip.
    bool WatchQuestWalk(Player* bot, State& state, float x, float y, float z, BotSteer::Issue const& steer);

    /// Walk to what the current step must interact with: the
    /// walk is charged to the step's travel clock instead of its own watchdog
    /// (`MoveTo`), unless the step's action keeps its single budget - see
    /// StepSplitsTravelBudget. The layer walks (hazard avoidance, the pack
    /// retreat, the engagement hold) call `MoveTo` and keep the single-budget accounting.
    void WalkToTarget(Player* bot, State& state, float x, float y, float z);
    /// WalkToTarget for a point far enough that a player would ride or fly there: the bot mounts first.
    void RideToTarget(Player* bot, State& state, float x, float y, float z);
    /// A point the bot walks to and waits at (a guide point or a creature's spawn while no target lives): when it lies in
    /// a harmful magma/slime liquid, (x, y, z) become the nearest dry spot round it (BotHazard::FindDryPointNear), so the
    /// bot waits there instead of in the liquid and its arrival is measured there. Returns whether the point moved.
    bool DryStandPoint(Player* bot, State& state, float& x, float& y, float& z);
    /// The walk of a turn-in row to its ender's spawn at (x, y, z), away from the row's point
    /// (TurnInEnderSpawnAwayFromPoint); writes the `turnin_ender_spawn` event once per row entry.
    void WalkToTurnInEnderSpawn(Player* bot, State& state, BotGuideStep const& step, uint32 ender, float x, float y, float z);

    /// True when \a step's budget is split into travel + interaction: the steps
    /// whose action walks to a target and then interacts with it - the
    /// objective-family (`objective`, `complete`, `click`, `use`, `cast`) and the
    /// `talk`/`target` legs. A `kill`/`mob`/`collect` step keeps its single
    /// KillTimeout budget (approach + fight + loot), a `goto`'s walk *is* the
    /// step, and an `accept`/`turnin` already runs on the travel budget, so none of those change.
    bool StepSplitsTravelBudget(BotGuideStep const& step) const;

    /// The budget of the *interaction* half of \a step: the step's own watchdog
    /// (Bot.Questing.StepTimeout / KillTimeout / ObjectiveTimeout /
    /// TurnInTimeout, all tunable at runtime). A turn-in whose objectives are
    /// still pending gets the short retry instead of the travel budget.
    uint32 StepInteractionTimeout(Player* bot, BotGuideStep const& step) const;
    /// The action's own budget, before the respawn floor for a bound row.
    uint32 StepActionTimeout(Player* bot, BotGuideStep const& step) const;

    /// The tick's action is about to run, so the bot is in position: charge what
    /// it spent walking to the travel clock and run the interaction clock. (The
    /// tick's action may still walk - `WalkToTarget` then flips the charge back -
    /// so this is the accounting, not the arrival.)
    void BeginInteractPhase(State& state, uint32 now);

    /// The walk just ended and the bot is in position: log what the approach
    /// charged to travel and which interaction budget now runs (Bot.Questing.
    /// Debug, once per arrival). Called after the tick's action, which is the
    /// only place that knows the action did not ask to walk.
    void LogTravelHandover(Player* bot, State& state) const;

    /// The tick's action is about to walk to its target: charge what the step
    /// spent in position to the interaction clock and run the travel clock.
    void BeginTravelPhase(State& state, uint32 now);

    /// Restart the current step's clocks and put them on the interaction phase.
    /// This is what every "fresh watchdog budget" site means (a travel plan that
    /// is demonstrably under way, objective progress, a resurrection, a turn-in
    /// retry): a step is given the whole budget again rather than inheriting the
    /// half-spent one.
    void RefreshStepBudget(State& state, uint32 now);
    /// Open or close the target layer's hold of the step tick (\a held: this tick's RunTargetLayer engaged
    /// or rested). Closing moves the interaction clock's start forward by the uncharged part (State::OpenLayerHoldMs).
    void NoteLayerHold(Player* bot, State& state, uint32 now, bool held);

    /// The step's budget is spent - either clock: run the give-up sequence the
    /// watchdog has always run (rewind a pending turn-in, record the ledger row
    /// for an objective-family step that credited nothing, give the quest up for
    /// this route, skip the step). \a travel says which clock expired, so the log
    /// and the ledger name the walk rather than implying the objective cannot be
    /// credited.
    void AbandonSpentStep(Player* bot, State& state, BotGuideStep const& step, uint32 timeout, bool travel);

    /// Walk to the compile-time target of \a step. When the step carries no coordinate
    /// of its own, \a npcId - the giver/ender the caller already resolved - is the
    /// fallback: the number of guide steps of that shape is large (1 455 `accept` and
    /// 1 449 `turnin` rows in the imported guides), and without it the step was skipped
    /// where the bot stood.
    void MoveToResolved(Player* bot, State& state, BotGuideStep const& step, uint32 npcId = 0);
    /// An `accept` row whose point the bot stands at, with no starter of the quest in reach for a grace a script can bring
    /// one in, goes on to the nearest spawn of a creature starter on the bot's map. True while the row is sent there: the
    /// trip (ResolveTravelTarget) and the row's own walk both end at that spawn until the row is left or entered again.
    bool SendToAcceptStarterSpawn(Player* bot, State& state, BotGuideStep const& step);
    /// Holds the current `accept` row to its creature starter's spawn when the spawn stands near the bot and the navmesh
    /// walks there, or when the row's point took its height from that starter standing elsewhere. True when this call set
    /// the hold.
    bool HoldWalkableAcceptStarter(Player* bot, State& state, BotGuideStep const& step);
    /// An `accept` row whose quest only the adventure map starts: the bot walks to the row's point and takes it from the
    /// map there; a quest the map does not offer the bot is skipped. False when the row has no point to walk to.
    bool AcceptFromAdventureMap(Player* bot, State& state, BotGuideStep const& step, Quest const* quest);
    /// Is the current row sent to its creature starter's spawn on the bot's map?
    static bool AcceptStarterSpawnHolds(Player const* bot, State const& state);

    /// Nearest spawn of creature \a entry on the bot's map, from `world.creature`
    /// (cached for the process lifetime, like CreatureEntryIsSpawned: the spawn table
    /// does not change while the server runs). False when the entry has no spawn on
    /// that map - a different defect, reported by the caller.
    bool FindCreatureSpawn(Player* bot, uint32 entry, float& x, float& y, float& z);

    /// The nearest `creature` spawn point of \a entry to (\a fromX, \a fromY) on
    /// \a mapId. \a skipEmptied drops the spawns remembered in \a state on the
    /// current step (`State::HuntEmptiedSpawns`), so the item
    /// hunt's walk advances to the entry's next spawn instead of returning to the
    /// one whose dropper it has just looted.
    bool FindCreatureSpawnNear(uint32 mapId, uint32 entry, float fromX, float fromY,
        float& x, float& y, float& z, State const* skipEmptied = nullptr);

    /// The point of `State::HuntEmptiedSpawns` on \a mapId at/near (\a x, \a y,
    /// \a z), and the two ways to add one: `RememberEmptiedHuntSpawnPoint` takes a
    /// spawn-table point (the hunt's own walk), `RememberEmptiedHuntSpawn` maps a
    /// *corpse* back to the spawn of \a entry nearest to it - a creature that
    /// wandered still marks the spawn it came from. See the fields' comment.
    static bool IsEmptiedHuntSpawn(State const& state, float x, float y, float z);
    /// True when the item hunt must not open \a go: it gave nothing in
    /// this step, or its SmartAI credits a quest and the step does not name its
    /// entry (\a allowEntries). Emits `Items.loot.skip` the first time per chest.
    static bool ItemHuntSkipsChest(Player* bot, State& state, GameObject* go, std::vector<uint32> const& allowEntries);
    static void RememberEmptiedHuntSpawnPoint(State& state, float x, float y, float z);
    void RememberEmptiedHuntSpawn(Player* bot, State& state, uint32 entry, float x, float y, float z);

    /// Nearest spawn of gameobject \a entry on the bot's map, from `world.gameobject`
    /// (cached like FindCreatureSpawn). A `click` step's own row may carry no
    /// coordinate - Zygor writes the point on the block's objective lines and the
    /// compiler copies it, but a click line whose block has no `|goto` has none - so
    /// the object's own spawn is the destination that is left. False when the entry
    /// is spawned nowhere on that map.
    bool FindGameObjectSpawn(Player* bot, uint32 entry, float& x, float& y, float& z);
    /// True when the way to the object spawn at (\a x, \a y, \a z) has brought the bot no nearer for a while: another spawn is
    /// tried instead. Time in a fight or a cast does not count.
    static bool HuntSpawnUnreached(Player* bot, State& state, float x, float y, float z);
    /// The nearest spawn of \a entries on the bot's map whose object the item hunt has not looked for yet on this step. False
    /// when there is none left; the next call starts the round over.
    bool NextObjectSourceSpawn(Player* bot, State& state, std::vector<uint32> const& entries, float& x, float& y, float& z);

    /// Start the routed trip the step the controller just entered needs: BotRouter plans
    /// from the bot to the step's travel target (`goto`, `talk`, `kill`, `objective`,
    /// `collect` and `turnin` targets alike) and the bot runs it (BotTravelMgr::UpdateTrip); a
    /// plan of one short walk is the step's own walk. Asked at most once per
    /// TRAVEL_CHECK_INTERVAL_MS, one trip per step.
    void StartStepTravel(Player* bot, State& state, BotGuideStep const& step);
    /// Resolving the step's point probes the ground there. True while its files are read on the reader thread.
    bool WaitsForStepGround(Player* bot, State const& state, BotGuideStep const& step) const;
    /// The router request for \a dest as the current step's point (its UiMap, |travelcfg, |notravel).
    BotRouterResult PlanRoute(Player* bot, State const& state, WorldLocation const& dest) const;
    /// Does the row's `|notravel` hold? The flag assumes the bot comes from the guide's points. It does not hold for a bot
    /// sent to a starter's spawn away from an `accept` row's point (SendToAcceptStarterSpawn) until it is back at a row's
    /// point, nor, after a restart, for one that still stands at the spawn of the route's last accept: the way back is
    /// planned and flown as any other. A trip under way keeps what it was started with.
    static bool RowNoTravel(Player const* bot, State const& state, BotGuideStep const& step);
    /// Does the row's `|walk` hold? It speaks of the walk to the row's own point: a leg on another map is flown.
    static bool RowForceWalk(Player const* bot, BotGuideStep const& step);
    /// The same for a new trip to \a dest: the flag speaks of the walk to the row's own point, so it does not hold for a
    /// target that stands far from that point.
    static bool RowNoTravelTo(Player const* bot, State const& state, BotGuideStep const& step, WorldLocation const& dest);
    /// The nearest teleport object (a goober or spellcaster whose spell teleports to a spell_target_position on
    /// the bot's map, 50 to 1000 yd away, where the navmesh cannot walk the bot) from whose landing the router reaches
    /// \a dest: the way out of an enclosed place the travel data does not know. False when none, and always while the
    /// bot does not stand under the map's terrain.
    bool FindTeleportObjectExit(Player* bot, WorldLocation const& dest, GameObject*& exit, WorldLocation& landing) const;
    /// The router finds no way from where the bot stands to \a dest but finds one from its homebind: the Hearthstone is
    /// cast (once per step), as a player leaves a place whose ways out are closed to it. True when the cast started.
    bool HearthForNoRoute(Player* bot, State& state, WorldLocation const& dest);
    /// Walks to and uses the object FindTeleportObjectExit chose; true while it owns the bot's movement.
    bool DriveTeleportObjectExit(Player* bot, State& state);
    /// Flies the bot onto the live transport its step's target rides (the target spawns only on a transport's
    /// spawn map), attaches it as a passenger on the deck by the target, and takes it off again once a step's target is
    /// not aboard. True while it owns the bot's movement.
    /// \a leaveOnly - the pre-route call (UpdateBot, ahead of the route-map travel): it only holds a take-off
    /// spline and takes an aboard bot off; it never starts a boarding.
    bool DriveTransportBoard(Player* bot, State& state, BotGuideStep const& step, bool leaveOnly = false);
    /// A bot on a single-map MO transport (one TransportTemplate map; a boat or zeppelin the router rides has
    /// two) that this driver did not board and no trip rides (the core restored it onto the transport at login) is
    /// adopted as boarded, so the take-off rules apply to it, when it can fly (BotTravelMgr::CanFlyByTravel). One
    /// Travel.transport.adopted row.
    void AdoptRiddenTransport(Player* bot, State& state, TransportBase* ridden);
    /// Does the router reach \a route's first located step at or after
    /// \a fromStep on \a map (the map-id-only reachability questions)?
    bool RouterReachesRouteMap(Player* bot, BotGuideRoute const* route, uint32 fromStep, uint32 map) const;
    /// Travel stop - a `bot_stopped` row kind 'route' (reason no_route | hop_failed),
    /// then the logout a quest stop queues.
    void StopForRoute(Player* bot, State& state, char const* reason, std::string const& detail);

    /// The coordinate a step's travel is aimed at. That is the step's own guide
    /// point, except for a `|noway` hop: there the guide point is what the hop
    /// starts from (`Fly to Goldshire |goto Stormwind 70.9,72.5 > 30`) and the
    /// arrival is the coordinate of the next step that has one. A hop whose own
    /// coordinate *is* the arrival (`Fly to the Ironforge Airfield < 20`) resolves
    /// to the same place through the next step, so one rule covers both shapes.
    bool ResolveTravelTarget(Player* bot, State& state, BotGuideStep const& step, float& x, float& y, float& z) const;

    /// The guide side of the bot's routed trip (BotTravelHost, BotQuestMgr.cpp): what BotTravelMgr's executor reaches
    /// in this bot's State - the mover, the step budget, the stop, the teleport-object exit, the accounting spans.
    struct TravelHost;

    /// Advance the current travel plan - the routed trip the controller promised
    /// the bot (BotTravelMgr::UpdateTrip). Returns true when it acted and the caller
    /// must not run the step's own action this tick.
    bool UpdateTravelPlan(Player* bot, State& state);

    /// Travel to the map of the route the bot holds, when the route's content is on
    /// another continent: price a portal/boat
    /// trip to the route's first coordinate, start the plan and hold the route until
    /// the bot lands. Returns true while the trip owns the bot. When nothing can
    /// cross, it records the defect and re-selects a route on the bot's own map.
    bool UpdateRouteTravel(Player* bot, State& state, uint32 now);

    /// Drop the current travel plan (BotTravelMgr::ClearTrip). A plan belongs to one step, so everything
    /// that moves the cursor without going through the step's own action -
    /// `Advance`, a quest rewind, a guide transition - has to clear it, or the bot
    /// keeps walking/flying towards a node the step no longer wants.
    void ClearTravelPlan(State& state);
    /// The open routed trip's Travel.executor.trip_close (once; \a bot may be null; BotTravelMgr::CloseTrip).
    void CloseTripEvent(Player* bot, State& state, char const* outcome, std::string_view detail);
    /// Ends the open attempt row (no-op when none) with the framework's attempt count as it stands.
    static void CloseAttemptEvent(State& state, char const* endedBy, std::string_view reason);
    /// A span edge. Flushes the accounting to now, closes the open segment (`span`) and returns now: the
    /// time the span opens or closes at. ActEdgeEnd then opens the segment that follows it.
    static int64 ActEdgeBegin(State& state);
    static void ActEdgeEnd(State& state, int64 now);
    static void ActFlush(State::Activity& a, int64 now);
    static void ActSnap(State::Activity const& a, State::ActivitySnap& snap);
    static BotSpanTotals ActTotals(State::Activity const& a, State::ActivitySnap const& snap);
    static void ActSegStart(State& state, int64 at);
    static void ActSegWrite(State& state);
    static void ActSegEnd(State& state, int64 at, char const* endedBy);

    /// True when \a step can never do anything for \a bot again: the quest it
    /// serves is rewarded, its objective is already complete, or the quest is not
    /// on the log in a state the step could act on. Deliberately conservative - a
    /// step that might still work (a `collect` whose items are missing, an
    /// INCOMPLETE turn-in that has to rewind to its objective) is not satisfied,
    /// so the cursor stops there.
    bool IsStepSatisfied(Player* bot, BotGuideStep const& step, uint32 questId) const;
    /// The row's quest starts by entering its area, and the bot can still take it but does not hold it.
    static bool AwaitsTaskQuestArea(Player* bot, BotGuideStep const& step);

    /// Seek the cursor past steps the bot has already satisfied, up to \a maxSteps
    /// per call, and return how many were skipped. Reports nothing itself: the
    /// caller logs the run. A route the bot has finished therefore costs one pass
    /// instead of a walk to every one of its steps.
    uint32 SkipSatisfiedSteps(Player* bot, State& state, uint32 maxSteps);

    struct QuestTick;     // BotQuestMgrInternal.h
    /// UpdateBot's stages, in table order; each returns true when the tick ends there.
    bool TickTeleportAndTrace(QuestTick& tick);
    bool TickForcedRest(QuestTick& tick);
    bool TickHaltedOrStopped(QuestTick& tick);
    bool TickTripClockAndAlive(QuestTick& tick);
    bool TickMovieOrFlight(QuestTick& tick);
    bool TickAssistHold(QuestTick& tick);
    bool TickPoolWaitHold(QuestTick& tick);
    bool TickStartOrPark(QuestTick& tick);
    bool TickTrackProgress(QuestTick& tick);
    bool TickThrottle(QuestTick& tick);
    bool TickObserveObjectives(QuestTick& tick);
    bool TickInstanceHolds(QuestTick& tick);
    bool TickRouteBand(QuestTick& tick);
    bool TickPassDoneRows(QuestTick& tick);
    bool TickMechanicSkipReturn(QuestTick& tick);
    bool TickStepJumps(QuestTick& tick);
    bool TickTransportTakeOff(QuestTick& tick);
    bool TickPassOffMapRows(QuestTick& tick);
    bool TickRouteTravel(QuestTick& tick);
    bool TickSkipSatisfied(QuestTick& tick);
    bool TickOpenStep(QuestTick& tick);
    bool TickRouteEnd(QuestTick& tick);
    bool TickBindStep(QuestTick& tick);
    /// A world script holds the bot in the air (a rope, a harness): it loots and fights where it hangs and waits.
    bool TickHeldAloft(QuestTick& tick);
    /// A `cast` step whose spell the bot does not know but a spellclick creature at the step's point gives: click it.
    bool ClickStepSpell(Player* bot, State& state, BotGuideStep const& step);
    /// The creatures spawned at a `cast` step's point (\a x, \a y, \a z, resolved here) whose spellclick casts its spell.
    std::vector<uint32> ClickCreaturesAtStep(Player* bot, BotGuideStep const& step, float& x, float& y, float& z);
    /// A collect row whose object lies far above or below the bot, beside a click row that carries the bot to it,
    /// moves the cursor to that row.
    bool YieldCollectToClick(Player* bot, State& state, BotGuideStep const& step);
    bool TickObjectiveWatch(QuestTick& tick);
    bool TickDeathGiveUps(QuestTick& tick);
    bool TickInteractWatchdog(QuestTick& tick);
    bool TickHazards(QuestTick& tick);
    bool TickChannelHolds(QuestTick& tick);
    bool TickSelfBuffKeepUp(QuestTick& tick);
    bool TickFightLayer(QuestTick& tick);
    bool TickTaxiHold(QuestTick& tick);
    bool TickEnterStep(QuestTick& tick);
    bool TickVehicleLegs(QuestTick& tick);
    bool TickStepConditions(QuestTick& tick);
    bool TickInstanceContent(QuestTick& tick);
    bool TickStepTravel(QuestTick& tick);
    bool TickTaskQuestArea(QuestTick& tick);
    bool TickStepGates(QuestTick& tick);
    bool TickInteractPhase(QuestTick& tick);
    bool TickNarrowTarget(QuestTick& tick);
    bool TickStepAction(QuestTick& tick);
    bool TickTravelClock(QuestTick& tick);
    /// Skips the off-map rows whose `|only if` excludes this bot (TickStepJumps, TickPassOffMapRows, TickSkipSatisfied).
    void SkipOffMapOnlyFalse(Player* bot, State& state);
    /// Log why the current step cannot proceed (Bot.Questing.Debug, once per
    /// step + reason). `detail` is appended to the line but is not part of the
    /// throttle key, so it may carry a value that changes every retry (e.g. the
    /// remaining travel distance). Purely diagnostic; never changes behaviour.
    /// Holds the route while the Dungeon Finder owns the bot on a map the instance hold does not cover (queued,
    /// proposal, a pending seat or spec restore): no step runs and no clock charges. Logs both edges.
    bool HoldsRouteForFinder(Player* bot, State& state, uint32 now);
    /// The one retry of a step that fails while the bot is alone in an instance its route walked into: the bot leaves and
    /// takes the way in again, so the retry starts in a fresh visit and not where the last one went wrong. Counted as the
    /// step's first attempt; its next failure stops the bot. False, and nothing changed, when the step had its retry, when
    /// the guide's own map is the instance, or when the router knows no way into it.
    bool RetryFromOutside(Player* bot, State& state, uint32 questId, char const* reason, std::string const& detail);
    /// The leave RetryFromOutside asked for. True while it owns the tick.
    bool TickLeaveInstance(Player* bot, State& state, uint32 now);
    /// Ends a running finder hold and moves the step's clocks forward by its length.
    void ReleaseFinderHold(Player* bot, State& state, uint32 now, char const* why);
    /// Moves every wall-clock stamp a give-up path compares against `now` forward by `held`, so the held
    /// time is charged to no clock of the step.
    static void ShiftStepClocks(State& state, uint32 held);
    /// Closes the open rest window (logs the INFO line) once the gate stopped holding.
    void CheckRestEnd(Player* bot, State& state, uint32 now);
    /// Compares every objective of every quest on the bot's log with the count last seen (State::ObjSeen)
    /// and writes a Guide.quest.objective event per change, then Guide.quest.objectives_done once for a quest seen not
    /// COMPLETE and later COMPLETE (State::QuestSeen; complete at first sight is the baseline). The only writer of
    /// objectives_done. One compare per objective per controller tick.
    void ObserveQuestObjectives(Player* bot, State& state);

    void DiagStep(Player* bot, State& state, std::string const& reason,
        std::string const& detail = std::string());

    /// Log the step the controller just entered (Bot.Questing.Debug, once per
    /// step): action, quest, npc and where it will travel to. Needed because a
    /// step that neither fails nor times out leaves no trace otherwise.
    void DiagEnterStep(Player* bot, State& state, BotGuideStep const& step);

    /// Hand a *structural* quest defect to the triage ledger
    /// (`characters.bot_problematic_quests`; see BotMgr::RecordQuestProblem).
    ///
    /// Only structural defects belong here - a quest the server cannot run, an
    /// objective type the controller cannot credit, a guide step naming an item
    /// that cannot be resolved. Correct skips (a class/race variant of a
    /// flattened guide step, content that is already rewarded, a step that is
    /// merely travelling) must never be recorded: that distinction is what makes
    /// the ledger a work list instead of noise, and it is enforced by
    /// ClassifyTakeQuestFailure and by the call sites.
    ///
    /// \a reason is one of the PROBLEM_* keys (BotQuestMgr.cpp). Throttled to one
    /// record per (step, reason), because a step is retried every tick.
    /// @return true when the ledger holds the row (written by this call, or already
    ///         there from an earlier one), false when the write was refused (the
    ///         quest is auto-pushed, or `Bot.Questing.LogProblems = 0`). The give-up
    ///         paths report the row they wrote, so they act on it.
    bool RecordProblem(Player* bot, State& state, uint32 questId, char const* reason,
        std::string const& detail = std::string());

    /// The ledger row for an objective \a questId cannot credit, shared by the step
    /// watchdog and the route's give-up paths: `objective_unhandled` when an
    /// objective type has no handler at all, `objective_no_credit` otherwise.
    ///
    /// A give-up has to write this row before its log line claims the ledger has the
    /// defect, because the quest may have been given up on from its *turn-in* step,
    /// where the watchdog never ran: quest 26616 gave up that way 19 times and had
    /// zero rows. \a outcome is appended to the `objective_no_credit` detail (e.g.
    /// " after 10000 ms"); the `objective_unhandled` detail describes itself.
    /// @return the reason key that was recorded, or nullptr when nothing was.
    char const* RecordObjectiveDefect(Player* bot, State& state, uint32 questId, std::string const& outcome);

    void DoGoto(Player* bot, State& state, BotGuideStep const& step);

    /// Free a quest-log slot for \a wantQuestId, which the caller is about to accept.
    /// A full log refuses *every* accept at the core's last gate
    /// (`Player::CanAddQuest` -> `SatisfyQuestLog`), so a bot whose log holds 35 quests stands at
    /// a giver it can never use until the step's interaction budget expires - the live
    /// `accept_refused` rows whose `detail` says `CanAddQuest false`.
    ///
    /// Two sweeps, in order:
    ///   1. the quests the route has *given up on* (`State::GivenUpQuests`): the controller skips
    ///      their steps but never handed the log slot back, so every one of them that the guards
    ///      allow is abandoned;
    ///   2. only if the log is still full: one quest the route *cannot use again*
    ///      (`CollectUnwantedLogQuests`) - dropped lowest-objective-first
    ///      (`Bot.Questing.AbandonUnwantedQuests`, ledger key `quest_log_full`). This half is the
    ///      live shape: the full logs belong to bots whose slots are held by quests an *earlier*
    ///      guide left behind.
    ///
    /// This runs on the *accept's* path and frees one slot; `SweepUnwantedLogQuests` is the same
    /// two rules on the bot's own clock, and it is what keeps the log from filling up again
    ///.
    ///
    /// @return true when the log has a free slot afterwards (also when it had one already).
    bool FreeQuestLogSlot(Player* bot, State& state, uint32 wantQuestId);

    /// Abandon every quest of `State::GivenUpQuests` that is on the log and past the guards - the
    /// one rule both sweeps start with. \a wantQuestId is the quest an
    /// accept is waiting for (0 when none is); \a logKeepers writes the one-line-per-step note that
    /// a given-up quest was kept and why (the accept path's diagnostic).
    /// @return the number of quests abandoned.
    uint32 AbandonGivenUpLogQuests(Player* bot, State& state, uint32 wantQuestId,
        std::set<uint32> const& remaining, bool logKeepers);

    /// One candidate for the quest-log policy: a quest on the log that the current route can never
    /// use again, with the count of objectives it has already credited - the policy's ordering key
    /// (fewest credited first, lowest quest id on a tie).
    struct UnwantedLogQuest
    {
        uint32 QuestId;
        int32 Objectives;
        /// The quest is `QUEST_STATUS_COMPLETE`: finished, waiting for its turn-in.
        bool Complete;
    };

    /// Every quest on \a bot's log that the current route can never use again, sorted the way the
    /// policy drops them (incomplete quests first, complete ones last): absent from *every* step of the route
    /// (`RouteQuestIds`), not \a keepQuestId (the quest an accept is about to take), and past every
    /// guard of `AbandonRefusal` - incomplete before complete, then fewest credited objectives first,
    /// lowest quest id on a tie, so two bots with the same log drop the same quest and two ledger
    /// rows compare. \a keepComplete is passed on to `AbandonRefusal`: false only on the full-log
    /// accept, where a complete quest is the last resort.
    void CollectUnwantedLogQuests(Player* bot, State& state, uint32 keepQuestId,
        std::set<uint32> const& remaining, std::set<uint32> const& routeQuestIds,
        std::vector<UnwantedLogQuest>& out, bool keepComplete) const;

    /// Hand back the quest-log slots this route can never use, on the bot's own clock.
    /// A bot's log fills with quests *no step of its current guide names*: the leftovers of every guide
    /// it has left, accepted there, never turned in, never abandoned. `FreeQuestLogSlot` drops that dead weight, but only when an
    /// accept is *already* being refused and only one slot per accept, so the log stays full and
    /// every accept pays for its own slot.
    ///
    /// This sweep applies the same two rules to *all* of the candidates, and it does not wait for
    /// the log to fill: a quest no step of the current route names is dead weight either way, and
    /// delaying its drop only means the next accept pays for it. Gated by
    /// `Bot.Questing.AbandonUnwantedQuests`; writes no ledger row (nothing is blocked - the
    /// `quest_log_full` row belongs to the accept that cannot be made) and one INFO line per sweep
    /// that dropped something.
    ///
    /// @return the number of quests abandoned.
    uint32 SweepUnwantedLogQuests(Player* bot, State& state);

    /// The quest ids the current route runs at or after its cursor: what the route still *needs*
    ///. A quest outside it will not be walked to again before the route ends.
    std::set<uint32> RemainingRouteQuestIds(State const& state) const;

    /// How many of the `MAX_QUEST_LOG_SIZE` quest-log slots \a bot holds (the
    /// occupancy, for the log lines and the `quest_log_full` detail).
    uint32 LogOccupancy(Player* bot) const;

    /// Every quest id the current route names at any index. `RewindToUnfinishedQuest` scans the
    /// whole step list for a quest the bot still holds and a rewind can land on any index, so a
    /// quest inside this set is one the route can still ask for; one outside it is dead weight.
    std::set<uint32> RouteQuestIds(State const& state) const;

    /// Why quest \a questId must stay on the log for this route, or "" when it may be abandoned
    ///. \a remaining is `RemainingRouteQuestIds`. The guards, in order:
    /// the quest is not on the log at all (nothing to free); a remaining step still names it (the
    /// route needs it now) *unless* this pass has already given up on the quest - a give-up makes
    /// the step walk skip every one of its steps as a unit and `RewindToQuestObjectives` refuse to
    /// walk back into it, so those steps are ones the route will never run and the slot they hold
    /// is dead; the current step works on it; its objectives are what the current step has been
    /// crediting; a quest the route still wants is judged by its state
    /// (`PrevQuestID`/`DependentPreviousQuests`/its `NextQuestID`) - abandoning it would change
    /// whether that successor can be taken at all; and the client's own no-abandon flag with an
    /// objective already complete. While \a keepComplete is set, a quest whose status is
    /// `QUEST_STATUS_COMPLETE` (finished, awaiting its turn-in) is refused too.
    std::string AbandonRefusal(Player* bot, State& state, uint32 questId,
        std::set<uint32> const& remaining, bool keepComplete = true) const;

    /// Abandon \a questId through the core's own handler (a synthetic `CMSG_QUEST_LOG_REMOVE_QUEST`
    /// for its slot, the trick `DoAccept` uses for accepts), so every gate stays in play: the
    /// source item the bot cannot put down still refuses the abandon, and the quest-tracker and
    /// script hooks run as they do for a client. \a why is the one-line reason for the log.
    /// @return true when the quest left the log.
    bool AbandonLogQuest(Player* bot, uint32 questId, std::string const& why);
    /// A Guide.quest.given_up event under construction (the bot's open attempt/trip when it has a state).
    BotEvent GivenUpEv(Player* bot, uint32 questId, std::string const& reason, char const* then) const;
    void DoAccept(Player* bot, State& state, BotGuideStep const& step);
    void DoTurnIn(Player* bot, State& state, BotGuideStep const& step);
    /// Opens the reward window of \a questId for a bot a client watches and holds the turn-in while it is read.
    /// @return true while the turn-in waits.
    bool ShowRewardToClient(Player* bot, State& state, Creature* ender, uint32 questId) const;
    /// Opens \a npc's gossip menu for a bot a client watches and holds the pick while it is read. The client opens the
    /// window only when the menu's text has arrived, so a pick in the same tick closes the menu before it opens and leaves it open.
    /// @return true while the pick waits.
    static bool ShowGossipToClient(Player* bot, State& state, Creature* npc);
    /// An `accept` step on a `QUEST_TYPE_TURNIN` quest: hands it in at its ender.
    void DoTurnInTypeAccept(Player* bot, State& state, BotGuideStep const& step);
    void DoKill(Player* bot, State& state, BotGuideStep const& step);
    void DoHint(Player* bot, State& state, BotGuideStep const& step);
    void DoUse(Player* bot, State& state, BotGuideStep const& step);
    void StopCombat(Player* bot, State& state);

    /// Loot and clear `state.AttackTarget` when the creature it points at is
    /// dead. Runs once per action tick for every step, because any action can
    /// have landed the killing blow (a `collect` step kills its drop source too).
    void LootKilledTarget(Player* bot, State& state);

    /// Zygor's `stickystart` kill list - the creatures the kill rows of the step's sticky
    /// steps (`BotGuideStep::StickyOrders`) name, whose objective is still open. The target
    /// layer fights them as objectives within `Bot.Questing.StickyKillRadius`.
    void CollectStickyEntries(Player* bot, State const& state, BotGuideStep const& step, std::vector<uint32>& out) const;

    /// Attack \a target and keep it in `state.AttackTarget` so its corpse is
    /// looted on a later tick. Shared by the `kill` action and by a `collect`
    /// step that resolved the drop source of one of its item objectives.
    /// \a isKillObjective picks the diagnostic wording only.
    // Walks to and uses an object beside an elite objective whose spell strengthens its user; true while it does.
    bool TakeBoonBeforeElite(Player* bot, State& state, Creature* target, uint32 questId);
    void EngageObjectiveCreature(Player* bot, State& state, Creature* target, uint32 questId,
        uint32 itemId, bool isKillObjective);

    /// Walk to \a go and loot it, the way a client right-clicks a chest: use the
    /// gameobject (which generates and opens its loot), then empty the loot view
    /// (`BotLootMgr::LootGameObject`). Used for an item objective whose item only
    /// comes out of a gameobject (`gameobject_loot_template`).
    ///
    /// @return true while the bot is handling it (walking or looting); false when
    /// the gameobject yielded nothing this tick, so the caller can fall through
    /// to the rest of the step's handling.
    bool LootQuestGameObject(Player* bot, State& state, GameObject* go, uint32 questId, uint32 itemId);
    /// The loot view of the chest a `click` row's lock key cast opened, taken as a client's autoloot takes it; a cast
    /// that ended with the chest still closed is let go so the click casts again. True when it acted.
    bool TakeClickCastLoot(Player* bot, State& state, BotGuideStep const& step);

    /// Credit an incomplete GAMEOBJECT objective of \a questId by reaching the
    /// gameobject it names. The faithful path comes first: for the types whose script or whose own `Use` handling credits
    /// the objective - a goober credits itself inside `GameObject::Use`, a
    /// questgiver gameobject runs its script - the bot clicks it; if the
    /// objective is still pending afterwards, it is credited directly with
    /// `Player::KillCreditGO`, the core helper the goober path itself calls.
    ///
    /// @return true while the bot is handling the objective (walking to the
    /// gameobject or crediting it); false when \a questId has no reachable
    /// GAMEOBJECT objective, so the caller carries on with the step.
    ///
    /// \a goEntryHint is the object a `click` step names (`GameObjectId`): the bot
    /// uses *that* object rather than the objective's own `ObjectID` - the guide
    /// names the one to click - and the direct credit stays scoped to it
    /// (`KillCreditGO(goEntryHint)`), so an objective naming a different object is
    /// not credited by clicking this one.
    bool CreditGameObjectObjective(Player* bot, State& state, uint32 questId, uint32 goEntryHint = 0, int32 gossipOptionId = 0, std::string_view gossipOptionText = {});

    /// Accept or turn in \a step's quest at the gameobject \a goEntry: walk to it,
    /// run the core's own `GameObject::Use` (what a client's right-click runs, and
    /// what a scripted goober expects) and then the same synthetic
    /// accept / choose-reward packet a creature giver uses, with the gameobject's
    /// guid - the core resolves that guid through TYPEMASK_GAMEOBJECT and reads
    /// `gameobject_queststarter` / `gameobject_questender` for it.
    ///
    /// A player can only use a gameobject as a quest giver when it is a QUESTGIVER,
    /// or a GOOBER with no page and no gossip that has quest relations (a Hero's
    /// Call board; `Player::CanInteractWithQuestGiver` ->
    /// `GameObject::IsQuestGiverObject`), so a source outside that rule is refused
    /// by the core - exactly as it would refuse a human - and stays on the triage
    /// list with its type in the detail.
    ///
    /// @return true when the step was handled (the bot is walking to the
    /// gameobject, or the quest was accepted/turned in and the cursor advanced);
    /// false when the core refused the interaction, so the caller records the
    /// defect and moves on.
    bool UseGameObjectQuestSource(Player* bot, State& state, BotGuideStep const& step,
        uint32 goEntry, bool turnIn);
    /// The same over every entry of a source (a quest's `gameobject_queststarter`
    /// entries): the nearest spawn of any of them in range is used. \a usedEntry,
    /// when given, receives the entry acted on or reported.
    bool UseGameObjectQuestSource(Player* bot, State& state, BotGuideStep const& step,
        std::vector<uint32> const& goEntries, bool turnIn, uint32* usedEntry);

    /// Item whose `StartQuestID` is this step's quest - the source a client
    /// right-clicks in its bags, which the accept handler resolves through
    /// `TYPEMASK_ITEM` (`ObjectAccessor::GetObjectByTypeMask` ->
    /// `Player::GetItemByGuid`; `Player::CanInteractWithQuestGiver` for an item
    /// is only `IsAlive()`). Quest 26353 has neither a creature nor a gameobject
    /// starter: Captain Sanders' Treasure Map (1357) is the only thing
    /// that starts it, and the controller recorded `no_starter` for it.
    ///
    /// A bot that does not carry the item yet is not a defect - the item is a
    /// *hunt*, the same drop-source machinery a `collect` step uses
    /// (`creature_loot_template` -> creature entries -> kill and loot, else a
    /// gameobject's loot table). Only rows the core can roll for a player who is
    /// *not* on the quest count (`QuestRequired = 0`): an accept step exists
    /// precisely because the quest is not on the log, and a `QuestRequired = 1`
    /// row is skipped for such a player (`LootItem::AllowedForPlayer` ->
    /// `Player::HasQuestForItem`), so it is not a source there - quest 26296's
    /// item 58117 has exactly one loot row and it is that one.
    ///
    /// @return true when the step was handled (the accept landed and the cursor
    /// advanced, or the bot is hunting the drop source); false when the item
    /// source cannot be used, so the caller records the defect and moves on.
    bool UseItemQuestSource(Player* bot, State& state, BotGuideStep const& step, uint32 itemId);

    /// Credit an incomplete TALKTO objective of \a questId ("speak with
    /// Wrathion"): find the creature the objective names, walk into interaction
    /// range and credit it with `Player::TalkedToCreature` - the core's own
    /// helper, which is what a script's `TALK` event and the Dun Morogh/Desolace
    /// quest scripts call. 630 guide steps / 185 quests are TALKTO objectives,
    /// and a socket-less bot never sends the interaction that would credit them
    /// in a client.
    ///
    /// @return true while the bot is handling it (walking or crediting); false
    /// when \a questId has no incomplete TALKTO objective or the NPC is not in
    /// range, so the caller carries on with the step. A \a row whose NPC one of the
    /// quest's TALKTO objectives names limits the talk to that creature; a row whose own open objective is
    /// credited another way talks to no other NPC of the quest.
    bool CreditTalkToObjective(Player* bot, State& state, uint32 questId, BotGuideStep const* row = nullptr);
    /// Opens the gossip of \a npc as a client's click does and picks the option the row names or the script answers with
    /// a talk credit. True while that credited \a questId or its script may still; false when it gave nothing.
    bool TalkByGossip(Player* bot, State& state, uint32 questId, Creature* npc);
    /// A `cast` row that names a gossip option: talks to the nearest creature whose script gives the row's credit.
    bool CreditCastRowGossip(Player* bot, State& state, BotGuideStep const& step);
    /// Creatures whose own script credits a player who comes near (ApproachCreditRange), on several spawns: the bot goes
    /// from spawn to spawn and waits for the script. Only after several stayed silent does it credit one directly. False
    /// when \a candidates holds no such creature.
    bool HuntApproachCredits(Player* bot, State& state, BotGuideStep const& step, uint32 questId, std::vector<uint32> const& candidates);
    /// The height a bot goes to for (x, y, z): the floor under a point hanging in the air, or the bot's own level where the
    /// bot stands on a ledge the point hangs past; else \a z.
    float GroundAirPoint(Player* bot, State& state, float x, float y, float z, char const* caller);
    /// Walks to the creature the step's item or spell is for, or flies up to its floor from a level no walk leads up from.
    void GoToUseTarget(Player* bot, State& state, Creature const* target);
    /// Goes to a creature's place, by air where no walk path leads to it and the bot can fly.
    void ApproachPoint(Player* bot, State& state, BotGuideStep const& step, float x, float y, float z);
    /// WalkToTarget for a gameobject's place, by ApproachPoint when it lies on another floor than the bot.
    void WalkToObject(Player* bot, State& state, float x, float y, float z);
    /// True for \a waitMs from the bot's arrival at \a creature, or from the last credit there.
    bool AwaitCreatureScript(Player* bot, State& state, Creature const* creature, uint32 questId, uint32 waitMs);
    /// The controller's own kill credit, for a creature beside the bot that nothing in the world credits.
    static void CreditKillDirectly(Player* bot, State& state, Creature const* creature, uint32 questId, char const* kind);
    /// The Guide.quest.direct_credit event of a credit the controller gave itself (\a before: the total before it).
    static void ReportDirectCredit(Player* bot, State& state, Creature const* creature, uint32 questId, char const* call, int32 before);

    /// Credit an incomplete MONSTER objective of \a step's quest that the world
    /// never spawns - a credit placeholder, so there is nothing to kill and the
    /// client's *interaction* is what delivers it - by picking the gossip option of
    /// an NPC standing at the step's own guide point. Quest 26209's four
    /// "Clue #N obtained" rows are the case in this data: their ObjectIDs
    /// (42414-42417) are the "Furlbrow Murder Info" creatures, which have no spawn
    /// at all, and the homeless NPCs around the Jansen Stead credit one of them per
    /// 2-copper bribe (menu 11635 option 1 - the guide's own
    /// `|gossip 38008`).
    ///
    /// The interaction is the two packets a client sends - CMSG_TALK_TO_GOSSIP, then
    /// CMSG_GOSSIP_SELECT_OPTION for the menu's cheapest priced option, else a free one - so the
    /// NPC's own script credits whatever the data grants and the core itself takes any money
    /// (`Player::OnGossipSelect` -> `ModifyMoney`). A pick that credits nothing is retried, because a
    /// priced clue is a chance per attempt.
    ///
    /// Only an NPC whose SmartAI credits one of the open objectives is picked, and both the
    /// bot and the NPC stay near the step's guide point. A free option counts only when the NPC's
    /// SmartAI gossip-select row for exactly that menu and option gives the kill credit (itself or along
    /// its link chain) of the row's own objective (any open one when the row names none), and the NPC is
    /// in the bot's phase, out of combat and not attackable.
    ///
    /// @return true while the bot is handling the objective (walking to the NPC, or
    /// crediting it), false when \a step's quest has no spawn-less MONSTER
    /// objective, the bot is away from the step's guide point, or no such NPC stands
    /// near it - so the caller carries on with the step.
    bool CreditGossipObjective(Player* bot, State& state, BotGuideStep const& step);

    /// An `objective` row whose own MONSTER objective names a friendly gossip creature that its own SmartAI credits
    /// (Zygor's `click Lush Seed Pod+` with no creature id): walk to the nearest one in reach and open its gossip the
    /// way a client's click does, one creature after another until the objective is full.
    /// With none in reach it goes on to the creature's next spawn or waits for a respawn (AwaitGossipCreature).
    /// @return true while the bot is acting on such a creature; false when the row is not that shape, the creature has no
    /// spawn near the row's point, or BOT_OBJECTIVE_GOSSIP_MAX_TRIES hellos in a row credited nothing.
    bool GossipObjectiveCreature(Player* bot, State& state, BotGuideStep const& step);
    /// The open objective of \a step's own when it is the shape GossipObjectiveCreature acts on; nullptr otherwise.
    static QuestObjective const* OpenGossipCreatureObjective(Player* bot, BotGuideStep const& step);
    /// No creature \a entry of the row's gossip objective is in reach: walk to its next spawn near the row's point, or
    /// wait at the point when all stand empty, within the step's budget. False when it has no spawn there.
    bool AwaitGossipCreature(Player* bot, State& state, BotGuideStep const& step, uint32 entry);

    /// A talk row whose NPC's SmartAI gossip hello (`SMART_EVENT_GOSSIP_HELLO` -> `SMART_ACTION_CALL_KILLEDMONSTER`)
    /// credits the row's own MONSTER objective creature (Zygor's `clicknpc Sleeping Whelp##196073 |q 69897/1 |count N`,
    /// whose credit 196070 every Sleeping Whelp 193789/194660/196073 gives): open the gossip of the creature nearest the
    /// row's point among every gossip creature whose hello credits that objective, the way a client's click does, so its
    /// own script runs (the credits and its despawn). A creature whose own entry is also an incomplete objective of the
    /// quest is preferred.
    /// \a refuseHello runs once the bot stands at the creature, before the hello; true skips the hello (the caller's
    /// retry cap).
    /// @return true while the bot walks to or greets such a creature; false when the row is not that shape or none
    /// stands near the row's point (the caller walks there or holds).
    /// \a pointRadius is how far from the row's point a crediting creature may stand. A talk row whose own NPC gives
    /// the credit, with none standing that near, takes one within BOT_CREATURE_SEARCH_RANGE of the point.
    bool CreditGossipHelloProxyObjective(Player* bot, State& state, BotGuideStep const& step,
        std::function<bool()> const& refuseHello = {}, float pointRadius = 40.0f);

    /// `CreditGossipHelloProxyObjective` for a row that waits on its own objective: the hellos are spaced and capped
    /// (State::ObjectiveCreditStalled), and the row advances once that objective is full, after `ForgetObjectiveRow`
    /// when \a forgetRow is set.
    /// @return true while the row is being handled.
    bool CreditGossipHelloRowObjective(Player* bot, State& state, BotGuideStep const& step, bool forgetRow);

    /// Whether the creature \a entry's SmartAI gossip hello credits the MONSTER objective of \a step's quest the row names.
    static bool GossipHelloCreditsStepObjective(uint32 entry, BotGuideStep const& step);

    /// Credit an incomplete MONSTER objective of \a step's quest that the world
    /// never spawns by *using* the scripted gameobject the step's own guide point
    /// sits on - the object a client's click targets. Quest 26736 "Spared from
    /// Madness" is the case in this data: its three objectives name the caged
    /// prisoners 43919/43920/43921, none of which has a spawn anywhere, and Zygor's
    /// own step for them is `click Kurzen Cage` - a line the route compiler drops
    /// (`tools/guide-compiler/compile_guides.py` has no gameobject-click verb), so
    /// the objective step survives with only its coordinate, and that coordinate is
    /// the cage (`world.gameobject` 204828, one spawn at the compound).
    ///
    /// The interaction is the faithful one: `GameObject::Use`, the call
    /// `WorldSession::HandleGameObjectUseOpcode` makes for a client's click, so the
    /// object's own script is what credits the objective (`SmartGameObjectAI`'s
    /// `SMART_ACTION_CALL_KILLEDMONSTER` -> `Player::KilledMonsterCredit`, which is
    /// credit by *entry* and therefore needs no spawn).
    ///
    /// @return true while the bot is handling the objective (walking to the object,
    /// or crediting it), false when \a step's quest has no spawn-less MONSTER
    /// objective, the bot is not at the step's guide point, or no scripted
    /// gameobject stands there - so the caller carries on with the step.
    ///
    /// A step carrying `GameObjectId` (a compiled `click`) skips the proximity
    /// search entirely: the gameobject is the one the guide names, it does not have
    /// to be scripted (the credit then falls back to the core's own by-entry
    /// `Player::KilledMonsterCredit`, which is what a `SMART_ACTION_CALL_
    /// KILLEDMONSTER` row does for the scripted ones), and the object is used as
    /// soon as the bot is in range of it. This covers the gameobjects whose objective no creature can deliver and whose click Zygor's line
    /// names but the route does not carry.
    /// A chest that is the loot source of an open, short ITEM objective of the quest: the click path loots it.
    static bool ChestSourcesShortItemObjective(Player* bot, uint32 questId, uint32 goEntry);
    bool CreditGameObjectDeliveredObjective(Player* bot, State& state, BotGuideStep const& step);
    /// Goes to and uses the nearest object still open of those the counted objective \a own counts once each
    /// (OpenCounterObjectSpawn). False without one, or when its use is refused.
    bool UseOpenCounterObject(Player* bot, State& state, BotGuideStep const& step, uint32 questId, QuestObjective const& own);

    /// The spawn-less MONSTER objective delivered by a *text emote* at a creature
    ///: quest 58877's "Fealty sworn" is a `/kneel` before The
    /// Lich King. The creature standing at the step's point whose SmartAI credits
    /// the objective entry on SMART_EVENT_RECEIVE_EMOTE is targeted and the emote
    /// sent through WorldSession::HandleTextEmoteOpcode, the client's own path.
    bool CreditEmoteDeliveredObjective(Player* bot, State& state, BotGuideStep const& step);

    /// The spawn-less MONSTER objective delivered by *standing inside* a scripted
    /// server-side area trigger: quest 58146's "Teleport to
    /// Stormwind" credit is given by `areatrigger_stormwind_teleport_unit`'s
    /// OnUnitEnter, a 0.5 yd cylinder that the step's 3 yd arrival leaves the bot
    /// outside of. The bot walks onto the trigger's own spot; the core's
    /// AreaTrigger::UpdateTargetList then runs the script as for a player.
    bool EnterObjectiveAreaTrigger(Player* bot, State& state, BotGuideStep const& step);
    /// A kill step whose own objective is not completable while an earlier sequenced objective credited by entering a
    /// spawned areatrigger is open (BotGuideMgr::PreferCreditAreaTrigger): the bot walks into that trigger before the
    /// step hands its creatures to the target layer, since a kill before the trigger's credit credits nothing. True
    /// while it walks or waits there; false once the objective ahead is credited, with no such trigger, or after
    /// SEQUENCE_TRIGGER_WAIT_MS at the centre uncredited (a phase or condition the trigger checks).
    bool EnterSequenceAreaTrigger(Player* bot, State& state, BotGuideStep const& step);
    /// A quest whose open kill credits are given by areatriggers hanging in the air (the rings of a skyriding lesson)
    /// is flown: on its flying mount the bot flies one smooth line through the uncredited rings, in SpawnId order, and
    /// ends in the quest's trigger on the ground when it has one. True while it mounts or flies; false for a quest without
    /// such a course, for a bot whose mount does not fly here, and after COURSE_FLIGHTS flights that left it uncredited.
    bool FlyCreditCourse(Player* bot, State& state, BotGuideStep const& step);
    /// Records the areatrigger spawn a kill step walks into ahead of its objective (once per step and spawn, with a
    /// Guide.interact.use kind sequence_areatrigger event); a null spawn only resets the record for a new step.
    void NoteSequenceTriggerWalk(Player* bot, State& state, BotGuideStep const& step, AreaTriggerSpawn const* spawn);

    /// A `talk` leg naming no NPC (quest 58902 "Speak with
    /// Highlord Darion Mograine"): walk to the step point, open the gossip of the
    /// friendly NPC there whose SmartAI has SMART_EVENT_GOSSIP_SELECT rows and pick
    /// the offered option it acts on, through HandleGossipSelectOptionOpcode.
    /// \a at is looked around instead of the step's point.
    bool CreditGossipSelectObjective(Player* bot, State& state, BotGuideStep const& step, Position const* at = nullptr);
    /// A `talk` row naming an NPC whose own spawns carry no gossip-select credit for the row's MONSTER objective, while
    /// another creature template of the same name has a SmartAI gossip-select row that gives that credit (Zygor names
    /// one template for a creature the world data splits into several): the row is CreditGossipSelectObjective's at
    /// the row's point. False when no such same-name template exists or the objective is done.
    bool CreditSameNameGossipSelectObjective(Player* bot, State& state, BotGuideStep const& step);
    /// A `talk` row naming a trainer NPC whose own objective is a criteria tree that counts a spell learned: the
    /// bot opens the NPC's trainer option and buys that spell as a client does. True while it walks or retries;
    /// false when the row is not such a trainer row or the attempts are spent.
    bool CreditTrainerObjective(Player* bot, State& state, BotGuideStep const& step);
    /// A row whose own objective is a criteria tree that counts a text emote ("Dance with Kovu"): at the row's point
    /// the bot sends the emote through WorldSession::HandleTextEmoteOpcode until the core credits it, and the row is
    /// done. True while it walks there or repeats the emote; false when the row is not such a row or the attempts are spent.
    bool CreditEmoteObjective(Player* bot, State& state, BotGuideStep const& step);
    /// A `talk` leg naming an NPC that is the target of an incomplete kill/talk objective of a quest in the bot's
    /// log (the step's own quest first, else any - a branch quest the guide lists under its sibling): interact the
    /// way a client does - the NPC's spellclick (CMSG_SPELL_CLICK, a felsaber to mount) or, where its SmartAI acts
    /// on a gossip option, its gossip and that option. True while it walks/retries or once the objective moved
    /// (the step then advances when \a advance).
    bool CreditNpcGossipObjective(Player* bot, State& state, BotGuideStep const& step, bool advance = true);
    /// The row's own open objective is a creature that a talk of the same quest, or the gossip option the row names, summons
    /// (SummoningTalkNpc): the bot goes to the NPC, waits there for its group's members on the same objective, and picks the options its gossip offers until the
    /// creature stands. True while it does; false with the creature in sight, which the row then fights.
    bool SummonByTalk(Player* bot, State& state, BotGuideStep const& step);
    /// The summoning talk at \a npcEntry offers the bot no option because its bags lack the items the options ask for: the
    /// cursor goes back to the quest's `collect` row for that item. False for a talk that costs nothing or a cost no row collects.
    bool CollectSummonCostAgain(Player* bot, State& state, BotGuideStep const& step, uint32 npcEntry, uint32 creature);
    /// The cursor stands on the row CollectSummonCostAgain went back to and the bags do not hold the row's count yet.
    static bool IsCollectingSummonCost(Player* bot, State const& state);
    /// The aura the open objective of route row \a row is credited for carrying (CarryAurasOfObjective) and the nearest
    /// earlier row of its quest, back to the accept, that gives it. Kept for the row last asked about.
    State::CarryLink const& FindCarryLink(Player* bot, State& state, uint32 row);
    /// The objective of route row \a row is open and credits only a carrier of an aura the bot no longer has: the cursor
    /// goes back to the row that gives it. False when the row needs no aura, the bot has it, or the returns are spent.
    bool TakeCarryAuraAgain(Player* bot, State& state, uint32 row);
    /// The cursor stands on the row TakeCarryAuraAgain went back to and the bot does not have the aura yet.
    static bool IsRetakingCarryAura(Player* bot, State const& state);
    /// The action of that row: click the creature or use the item that gives the aura.
    void RetakeCarryAura(Player* bot, State& state, BotGuideStep const& step);
    /// Put the cursor on the earlier row \a row with fresh budgets, targets and travel.
    void MoveCursorBack(State& state, uint32 row);
    /// A `talk` row naming a creature whose spell click (for this bot, its conditions met) sends the bot on a
    /// taxi path (SPELL_EFFECT_SEND_TAXI: Zygor's `clicknpc Scourge Gryphon##29501` before `Fly Up to Archerus |noway`):
    /// walk to it and click it as a player does; the row is done once that flight has landed, or at once when the bot
    /// already stands on the point of the arrival row that follows it. False when the row is not such a click.
    bool RideTaxiClick(Player* bot, State& state, BotGuideStep const& step);
    /// A `talk` leg whose `|gossip` option is a Chromie Time option (GossipOptionNpc::ChromieTimeNpc: Chromie's "Select
    /// a timeline"): walk to the NPC, select the option the way a client does, and answer the ChromieTime interaction it
    /// opened with the `Bot.ChromieTime.Expansion` record through Player::SelectChromieTimeExpansion (the
    /// CMSG_CHROMIE_TIME_SELECT_EXPANSION path); the step advances once the selection is made. When the attempts run
    /// out with no timeline the bot stops (`chromie_time_choice_failed`). False (the leg is then recorded and advanced
    /// like any `talk`) when the policy is off or the bot already holds a timeline.
    bool ChooseChromieTimeline(Player* bot, State& state, BotGuideStep const& step);
    /// A quest-less `talk` row naming an NPC and a Zygor `|gossip` option (the intro skip's "<Skip the
    /// Dalaran introduction and travel to Dornogal.>" 123176 on Thrall 213620): walk to the NPC, open its gossip as a
    /// client does and, when the menu sent to this bot offers that option, select it once and advance (what the
    /// option does - a teleport - is the next rows' state). A quest's row is CreditNpcGossipObjective's. False - the row is
    /// then recorded and advanced like any `talk` - when the NPC is not in range or the menu does not offer the option.
    bool PickTalkStepGossipOption(Player* bot, State& state, BotGuideStep const& step);
    /// Learn every spell of the trainer's open list that costs nothing and the bot does not know, as a client buys it.
    void LearnFreeTrainerSpells(Player* bot, Creature* npc, uint32 trainerId);
    /// The nearest friendly gossip creature around the row's point whose menu offers the step's option; searched once the
    /// bot is at the point.
    Creature* FindPointGossipNpc(Player* bot, State& state, BotGuideStep const& step);
    /// An objective step of a quest with an open MONSTER objective that the click of a spell-clickable creature the bot
    /// sees credits, by the click spell's effect or script or by the creature's own SmartAI (GetSpellClickCreditIndex), or with
    /// the step's own open TALKTO objective naming that creature:
    /// walk to it and click it. True while it walks/clicks.
    bool CreditSpellClickObjective(Player* bot, State& state, BotGuideStep const& step);
    /// The nearest creature of \a entries the bot sees that offers it a spell click (a fitting `npc_spellclick_spells`
    /// row whose conditions hold): walk to it and click it as a client's right-click does, holding still through the
    /// click spell's cast. With \a walkToSpawn and none in sight, walks to the nearest spawn of an entry on the bot's
    /// map. True while it walks, clicks or waits on the cast; false when there is nothing to click or the step's click
    /// attempts are spent.
    bool SpellClickStepCreature(Player* bot, State& state, BotGuideStep const& step, std::vector<uint32> const& entries,
        char const* kind, bool walkToSpawn);
    /// With nothing attacking the bot, a creature far off still holds it in combat: the bot goes there and fights it. False when
    /// none does.
    bool EndDistantFight(Player* bot, State& state, uint32 questId);
    /// At the step's point, an OVERRIDE_SPELLS aura's spell (the client's extra action button) whose effects
    /// - directly or through FORCE_CAST/TRIGGER_SPELL - credit an open objective of the step's quest is cast through the
    /// normal Spell path, once per credit; then the step waits while what the cast started (a channel, a scene) runs.
    bool CastOverrideSpellForObjective(Player* bot, State& state, BotGuideStep const& step);
    /// The bot holds an extra action button whose spell credits the row's own open MONSTER objective: it walks to the row's
    /// point and presses the button there (CastOverrideSpellForObjective). False without such a button.
    bool PressRowObjectiveButton(Player* bot, State& state, BotGuideStep const& step);
    /// The aura a non-negated `aura` leaf of the step's `|complete` (or of an earlier row of its quest) waits for, and the
    /// bot lacks, is the spell (or a spell's TRIGGER_SPELL/FORCE_CAST) of an OVERRIDE_SPELLS aura it holds (the extra action
    /// button): cast it out of combat. True while it casts or the aura is landing.
    bool CastOverrideSpellForAura(Player* bot, State& state, BotGuideStep const& step);
    /// Credits the open required objectives of the step's quest that nothing in the world data can credit
    /// (BotQuestDetail::UncreditableObjectives) at the step's point, then carries the bot to the quest's ender when no
    /// walk path reaches it. An objective row credits them all, a talk or use row only when its own objective is one of
    /// them, a turn-in row when they are all the quest has left open. True when it credited one (the caller returns).
    bool MechanicSkipObjectives(Player* bot, State& state, BotGuideStep const& step);
    /// Whether the bot at the point of an objective row still waits for the quest's C++ script to credit an objective.
    bool AwaitsQuestScriptCredit(Player* bot, State& state, BotGuideStep const& step);
    /// Whether the quest's objective total moved, or the bot reached the row, less than the script-credit wait ago.
    bool AwaitsNextCredit(Player* bot, State& state, uint32 questId);
    /// A talk or use row whose own objective nothing credits: walks to the row's point, and there credits it through
    /// MechanicSkipObjectives. True when it walked or credited.
    bool MechanicSkipRowObjective(Player* bot, State& state, BotGuideStep const& step);
    /// Carries a bot the mechanic skip glided back to the glide's start once the quest is turned in and the
    /// current step's point is not walkable from where it stands. True when it teleported the bot.
    bool MechanicSkipReturn(Player* bot, State& state);
    /// Sets the bot down at the point of an objective row whose own objective nothing credits when no walk path
    /// reaches the point (the place a glide or a flight lands a player): beside the quest's ender when it stands
    /// there, else on the row's point. True when it teleported the bot.
    bool MechanicSkipGlideToRow(Player* bot, State& state, BotGuideStep const& step, float x, float y, float z);
    /// A bound `talk` row naming an NPC that no objective of its incomplete quest names (Zygor `talk Awakened
    /// Machinist |q 79202/1` + `Select "Let's spar!"`): the credit comes from what the NPC's SmartAI gossip option
    /// starts (a spar, an event), so open the gossip of the nearest idle, friendly NPC of that entry and pick the
    /// option its SmartAI acts on, as CreditGossipSelectObjective does for a talk row without an npc id. Repeats
    /// while the quest stays incomplete, within the BOT_PAID_GOSSIP_* limits. True while it walks or picked.
    bool CreditStepQuestSmartGossip(Player* bot, State& state, BotGuideStep const& step, uint32 questId);
    /// An objective step whose Zygor `|complete` is a zone change (`area_zone`, not met yet) with a spellcaster
    /// gameobject at its point (a portal: `click Portal to Stormwind` + `|complete zone("Stormwind City")`): that
    /// object, else null. The step is not done until the zone condition holds, and the object is how it is met.
    GameObject* FindStepZoneExitCaster(Player* bot, BotGuideStep const& step) const;
    /// The quest of the branch the bot took instead of \a quest: a quest with the same NextQuestID whose own
    /// PrevQuestID (not \a blocking, the unmet prerequisite of \a quest) the bot has rewarded, or that the bot
    /// holds or has rewarded. 0 when \a quest is not the other branch of such a split.
    uint32 FindTakenBranchSibling(Player* bot, Quest const* quest, uint32 blocking) const;

    /// A `use` step naming no item and no object (the allied DK
    /// Death Gate): use the scripted gameobject at the step point for a quest with
    /// a spawn-less MONSTER objective, and wait for its cast/teleport to credit it.
    bool UseStepPointGameObject(Player* bot, State& state, BotGuideStep const& step, uint32 questId);
    // True while the step is acting (cast in flight, walking to the focus, waiting out the bot's own
    // movement); false with `failure` naming why the step's spell cannot be cast (empty: nothing to cast,
    // the quest is not open). `castError` is set when the core rejected the cast (a SpellCastResult
    // error); a failure without it is soft and the caller skips the step.
    bool CastStepSpell(Player* bot, State& state, BotGuideStep const& step, uint32 questId, std::string& failure, bool& castError);
    bool OpenStepObject(Player* bot, State& state, BotGuideStep const& step, uint32 questId, int32 lockType, std::string& failure);
    bool FishStepSpell(Player* bot, State& state, BotGuideStep const& step, uint32 questId, SpellInfo const* fishingCast, std::string& failure, bool& castError);

    /// A `use` step whose quest has no objective to aim the item at - it completes on a
    /// scripted event (quest 26228 "Livin' the Life": Two-Shoed Lou's Old House 57761 seats the bot in
    /// creature 42500 for a scene whose end casts the credit spell 79275). Walk to the step point, use
    /// the item on the bot itself, and hold while the scene runs: while the bot rides the scene's
    /// vehicle, else up to Bot.Questing.SceneHoldSeconds. True while it owns the tick.
    bool UseSceneItem(Player* bot, State& state, BotGuideStep const& step, uint32 questId, uint32 guideItemId);
    /// A *self-buff use* row - its complete condition is the aura of the item's own on-use spell (Potion
    /// of Shrouding 58112 -> 79528 for 26290). Done on the aura; else walk to where the spell's location requirement
    /// (SpellInfo::CheckLocation) passes - the step point, then the next located row of its step group - use the
    /// item on the bot itself and confirm the aura (NoteSelfBuffAura). A bounded number of failed casts fails the step.
    /// True when it owns the tick (always, for a self-buff row).
    bool DoSelfBuffUse(Player* bot, State& state, BotGuideStep const& step, uint32 questId, uint32 spellId);
    /// While the current row serves the quest of an earlier self-buff use row of the route and that quest
    /// is incomplete, an absent aura is put back up (item in bags, location requirement met) before the row acts -
    /// also while the bot walks. True when it cast this tick.
    bool KeepSelfBuffUp(Player* bot, State& state, BotGuideStep const& step);
    /// The pending self-buff cast's outcome - `aura_up` once the aura is on the bot, `no_aura` (a failed
    /// cast, counted) when it is not within the confirm window.
    void NoteSelfBuffAura(Player* bot, State& state);
    /// A `use` step whose item makes the quest's ITEM objective at a creature its on-use
    /// spell picks by itself (an implicit nearby-entry target named by `conditions` source type 13):
    /// walk into the spell's range of the nearest such creature, use the item, and hold while the
    /// spell's aura on it runs. True while it owns the tick.
    /// Also, before the objective-target paths (\a interactionObjective), while a MONSTER/TALKTO
    /// objective is open: the conditions on any of the spell's effects name the creatures it works
    /// on, and the item is cast at the nearest of them (explicitly when the spell takes a unit). With no
    /// condition, a spell whose own effect credits the open MONSTER objective and that only takes a target
    /// wearing an aura (TargetAuraSpell) is cast at the nearest living creature wearing it.
    bool UseItemAtSpellTargetCreature(Player* bot, State& state, uint32 questId, uint32 guideItemId,
        bool interactionObjective = false);
    /// A `use` step whose quest has an open MONSTER objective for a creature the world never places, that a
    /// kill-credit spell credits and that a spell summons as the caster's own: the item (through the trap it places, or
    /// its own spell conditions) turns the creatures it works on into those summons (12698: the Gift of the Harvester
    /// on Scarlet Miners makes Scarlet Ghouls 28845). Uses the item at the nearest such creature on its cooldown and
    /// holds - the rotation answering what attacks - until the bot owns as many living summons as the objective lacks,
    /// then advances so the guide's next rows lead them to the giver. False when the quest has no such objective.
    bool GatherOwnedSummonsWithItem(Player* bot, State& state, uint32 questId, uint32 guideItemId);
    /// An item spell that summons the open MONSTER objective's own creature, read from that
    /// creature's SmartAI: the creature entries its rows target by range (CREATURE_DISTANCE/RANGE),
    /// the smallest such range, and the spells those entries cast on themselves when their data is
    /// set (the "already served" mark to skip). Empty Entries when the spell is not such a summon.
    struct SummonReach
    {
        uint32 Summoned = 0;
        float Range = 0.0f;
        std::vector<uint32> Entries;
        std::vector<uint32> Markers;
    };
    static SummonReach GetSummonReach(Player* bot, Quest const* quest, SpellInfo const* spellInfo);
    static Creature* FindNearestUnmarkedOfEntries(Player* bot, std::vector<uint32> const& entries,
        std::vector<uint32> const& markers, float range);
    /// UseItemAtSpellTargetCreature's summon half: walk inside half the summon's script range of
    /// \a target and use the item there (no explicit target: the summon lands at the caster).
    bool UseSummonItemNear(Player* bot, State& state, uint32 questId, uint32 guideItemId, Item* item,
        uint32 spellId, SummonReach const& reach, Creature* target);
    /// A `use` row that names a creature (`bot_guide_step.npc_id`, compiled from the item's
    /// spell conditions) acts on it: walk into the spell's range and line of sight of the nearest
    /// living one and cast the item with it as the explicit target, never on the bot itself. With
    /// none in reach a bound row holds for a respawn. False when the row's item/spell is not usable
    /// or (unbound) no such creature is near; the caller's other paths then run.
    bool UseItemOnStepCreature(Player* bot, State& state, BotGuideStep const& step, uint32 questId, uint32 guideItemId);
    /// The bound `use` row of \a index's group whose item spell is used beside a corpse (CorpseItemSpell) for a quest in
    /// progress whose row objective is open, in a group that also holds a `kill` row of that quest: the row index,
    /// its quest, item, spell and the spell's reach around the caster; UINT32_MAX otherwise.
    uint32 CorpseUseRow(Player* bot, State const& state, uint32 index, uint32& questId, Item*& item, uint32& spellId,
        float& radius) const;
    /// The creatures whose corpses a corpse-use row works on: the entries its group's `kill` rows name; when they name
    /// none (Zygor's "Kill enemies around this area"), the fightable creatures standing within the hunt radius of the
    /// row's point. Entries whose corpse took the item without objective progress are left out.
    std::vector<uint32> CorpseUseKillEntries(Player* bot, State const& state, uint32 useRow) const;
    /// The nearest corpse of \a entries within the corpse search range the bot has not used the item beside yet.
    Creature* FindUnusedCorpse(Player* bot, State const& state, std::vector<uint32> const& entries) const;
    /// A corpse-use row (CorpseUseRow): walk beside the nearest fresh corpse of its kill entries and use the item there;
    /// with none, a bound row hands the cursor to its group's `kill` row. False when the row is no corpse-use row.
    bool UseItemBesideCorpse(Player* bot, State& state, BotGuideStep const& step, uint32 questId);
    /// The creature UseItemOnStepCreature casts on this tick when it is already in reach - a `use` row with
    /// an npc_id, its quest in progress and objective open, the item usable, the nearest living one within the item
    /// spell's reach and in line of sight; nullptr otherwise. The step's walk ends on it (the step tick).
    Creature* UseStepCreatureInReach(Player* bot, State const& state, BotGuideStep const& step) const;
    /// The `use` row of the cursor's bound group (the cursor's own row when unbound) that names no creature and whose
    /// item spell's conditions name the creatures it works on, while its quest is in progress, its objective is open
    /// and the item is carried: the row, its quest, the item's spell and those creature entries; nullptr otherwise.
    /// Those creatures are the group's own targets whichever of its rows the cursor is on.
    BotGuideStep const* OpenConditionUseRow(Player* bot, State const& state, uint32& questId, uint32& spellId,
        std::vector<uint32>& entries) const;
    /// The layer is about to fight \a target, one of the open condition `use` row's creatures (it attacked the bot):
    /// the item is used on it first when it is in the spell's reach and the use has not landed on it yet, because
    /// a dead one gives no credit. True when the item was cast this tick (the fight starts on the next one).
    bool UseConditionItemBeforeFight(Player* bot, State& state, Creature* target);
    /// The layer is about to fight \a target while the bound group's `use` rows carry an item whose action bar spell
    /// credits a row's open objective on \a target's spell hit: the bar's spell is cast at it first, because a dead one
    /// gives no credit. True when the item or the bar's spell was cast this tick.
    bool UseOverrideBarBeforeFight(Player* bot, State& state, Creature* target);
    /// What EngageFromQuestVehicle did this tick.
    enum class VehicleEngage : uint8 { None, Cast, Driving, Waiting };
    /// The vehicle's own spells at the quest's open MONSTER objective targets: cast one that is in
    /// reach; with \a drive (the bot controls the vehicle) drive it into the spell's range of the
    /// nearest target in the vehicle's current area (a quest vehicle is bound to it) first.
    VehicleEngage EngageFromQuestVehicle(Player* bot, State& state, uint32 questId, Creature* vehicle, bool drive);
    /// Seated on a ride a script flies, \a bot throws the ground-aimed harmful spell of its override action bar at the
    /// creatures the open objectives of \a questId still count. The ride stays the script's.
    bool ThrowFromCarriedRide(Player* bot, State& state, uint32 questId);
    /// The vehicle's own spell at what is attacking the rider or the vehicle (a creature the spell's
    /// implicit-target conditions or the quest's MONSTER objectives name: Bloodfang Stalker 35229 for Throw Torch 67063),
    /// nearest in the server's range first, whether or not the quest is still open - the seat (no CAN_ATTACK) leaves the
    /// rider no other defence. True when a spell was cast.
    bool CastVehicleSpellAtAttackers(Player* bot, State& state, uint32 questId, Creature* vehicle);
    /// A quest vehicle the bot is seated in (a script or spell put it there - King Greymane's
    /// Horse for 14293): the ride is the vehicle's, so the step holds still, and once a living
    /// creature of the quest's open MONSTER objective is in reach of one of the vehicle's own
    /// spells (`creature_template_spell`, the client's vehicle bar) the vehicle casts it, as the
    /// player's click on the bar does. True while the bot is seated (or its seat is pending).
    bool UseQuestVehicleSpell(Player* bot, State& state, uint32 questId);
    /// A guide leg marked `|invehicle`: board the quest vehicle a player would (a spellclick
    /// creature within 30 yd that accepts this bot), then hold while seated, casting the
    /// vehicle's spells via UseQuestVehicleSpell. False when there is no such vehicle.
    /// With \a carrySpell the bot boards a spellclick vehicle whose own spells (creature_template_spell)
    /// carry that spell, for a `use` row whose ability is that vehicle's bar (Horseman's Call 52362 on the Acherus
    /// Deathcharger 28782): the search reaches BOT_CREATURE_SEARCH_RANGE and the seat does not advance the row.
    bool DriveVehicleLeg(Player* bot, State& state, BotGuideStep const& step, uint32 carrySpell = 0);
    /// \a step is the current `|invehicle` leg and its ride click was sent within the last moments, and the seat it
    /// gave is not recorded by DriveVehicleLeg yet (not joined, or joined since its last pass): the leg is not done.
    bool IsBoardingVehicleLeg(Player* bot, State const& state, BotGuideStep const& step) const;
    /// A step of the incomplete quest \a questId found nothing to act on: a starter or ender of the quest
    /// whose SmartAI acts on a gossip option the quest's own conditions offer (and the bot meets) is walked to and the
    /// option picked, once per step attempt. True while it holds the tick (walking, or the option just picked).
    bool ReenterQuestGossip(Player* bot, State& state, uint32 questId);
    /// No vehicle carrying the `use` row's spell \a carrySpell in reach: walk toward the nearest spawn (on the
    /// bot's map, in a phase the bot is in) of a spellclick creature carrying it, once per step attempt. True while walking.
    bool WalkToCarryVehicleSpawn(Player* bot, State& state, uint32 questId, uint32 carrySpell, float searchRange);
    /// A `use` row with no item while the bot steers a vehicle: the row's ability is one of the vehicle's
    /// spells (the row's spell_id, else its pet-bar slot, else the bar's first spell that is neither a speed buff nor
    /// aimed at a unit). The vehicle is driven into the spell's required area (SpellCastingRequirements) or to the row's
    /// point, the spell is cast there and the bot holds seated while the quest's credit comes. False when the vehicle
    /// carries no such spell.
    bool UseVehicleRowSpell(Player* bot, State& state, BotGuideStep const& step, Creature* vehicle);
    /// Seated for a ride the bot should steer (an `|invehicle` leg, a `use` row's vehicle spell) in a vehicle
    /// that neither obeys it (its charmer is not the bot) nor carries it (not moving, no path of its own, not carried)
    /// for BOT_RIDE_NO_CONTROL_MS: the bot leaves it and does not pick it again. True when it left.
    bool LeaveUncontrolledRide(Player* bot, State& state, uint32 questId);
    /// The bot is seated in a vehicle its seat lets it control: drive it to the step's point
    /// and leave it on arrival. False when the bot controls no vehicle.
    bool DriveControlledVehicle(Player* bot, State& state, BotGuideStep const& step);
    /// Send the vehicle \a bot steers to (\a x, \a y, \a z), called again each time it has come to a stop on the way: straight, or
    /// over what stands between when it flies (BotTravelMgr::PlanFlightLine).
    static void SteerVehicle(Player* bot, State& state, Unit* vehicle, float x, float y, float z);
    /// \a vehicle, a ride summoned for \a bot, is driven over the nearest creature whose own script fills an open part of
    /// \a questId's progress bar for a player who comes near it (Strider Stampede 91347: the Saddled Hawkstrider over
    /// Untilled Earth). The bot stays seated while such a part is open. False when no part is filled that way.
    bool DriveToBarPart(Player* bot, State& state, uint32 questId, Creature* vehicle);
    /// A vehicle the bot drives casts its own self speed buff (Gallop 52268 on the Havenshire horses: an
    /// aura-31 SPELL_AURA_MOD_INCREASE_SPEED on the vehicle) while it has \a remaining yards to go, as a player presses
    /// the bar button on a long ride. True when a spell was cast.
    bool CastVehicleSpeedSpell(Player* bot, State& state, Creature* vehicle, float remaining);
    bool CastVehicleEscapeSpell(Player* bot, State& state, Creature* vehicle);
    /// A `use` row with no item, its quest still open, while the bot sits in no vehicle: the quest's
    /// `|invehicle` leg a few rows before it boarded the vehicle whose spell the row is (Deliver Stolen Horse 52264 for
    /// 12680), and the vehicle is gone (a death, a despawn). The cursor goes back to that leg. True when it rewound.
    bool RewindToVehicleLeg(Player* bot, State& state, BotGuideStep const& step, uint32 questId);
    /// The quest has an `|invehicle` row naming the creature to board, at most a few rows before the state's row.
    static bool VehicleLegBefore(State const& state, uint32 questId);
    /// A step with a Zygor `|petaction N` while the bot possesses a unit (Unit::isPossessed, charmer = bot):
    /// the bot's body stays put, the unit is flown to the step's point once it is controllable, and slot N of its pet
    /// bar is fired through WorldSession::HandlePetAction (the client's CMSG_PET_ACTION). Without the unit the bot
    /// regains it through the quest's click step; a possession left over after its quest is done is dismissed the
    /// same way a player does (the pet bar's dismiss command). True = the tick is spent.
    bool DrivePossessedUnit(Player* bot, State& state, BotGuideStep const& step);
    /// Leaves the unit the quest's pet actions possess the way a player does (the pet bar's dismiss command); \a why
    /// is the event's reason. False when the bot possesses nothing.
    bool ReleasePossession(Player* bot, State& state, char const* why);
    bool WalkOutOfHeldPull(Player* bot, State& state, BotGuideStep const& step);
    /// The same for a spell-clicked creature: the click's aura on the bot and on the creature ticks a periodic dummy, and
    /// the credit comes from the walk away. True while the pull is held.
    bool WalkOutOfHeldCreaturePull(Player* bot, State& state, BotGuideStep const& step);
    bool UseSplashedBobber(Player* bot, State& state, BotGuideStep const& step);
    /// One `quest Q objective N ... credited` line per objective of the quest the pet actions serve.
    void TrackPetActionCredits(Player* bot, State& state);

    /// UseSceneItem's start half, shared with the guide's `use` event trigger: walk to the step point (resolved once
    /// per step) and use the item on the bot itself. -1 = the item / point is missing, 0 = walking, 1 = used.
    int32 WalkAndUseSceneItem(Player* bot, State& state, BotGuideStep const& step, uint32 questId, uint32 guideItemId);

    /// The one scripted-event executor. A step whose row carries an event (`bot_guide_step.event_*`,
    /// BotGuideStep::HasScriptedEvent) is STARTED (use the item, enter the areatrigger and send its packet,
    /// talk to / click the named target), HELD at the point (no walk, no pull, no attack on the immune
    /// actors) until its end signal (vehicle_exit / targets_attackable / credit) or event_hold_ms + a
    /// margin, then the step's own action runs on the now-attackable targets. Targets already fighting
    /// another player are joined without a trigger. No end signal by the cap (Bot.Questing.SceneHoldSeconds
    /// when the hold is unknown) after two triggers: FailStep(scripted_event_timeout). True while it owns
    /// the tick.
    bool DoScriptedEvent(Player* bot, State& state, BotGuideStep const& step);
    /// The scripted event's credit for this row: the quest left the log or completed, a bound row's
    /// group is done, or the row's own objective (its guide objective_index) is complete.
    bool IsScriptedEventCredited(Player* bot, BotGuideStep const& step) const;
    /// The row's own objective progress (its guide objective_index), -1 when the row names none.
    int64 ScriptedEventProgress(Player* bot, BotGuideStep const& step) const;
    /// The row's objective counted up since the trigger went out: the event's outcome landed, whatever
    /// else its end signal waits for (a spawn the tip says may come need not come).
    bool IsScriptedEventProgressed(Player* bot, State const& state, BotGuideStep const& step) const;
    /// An `at_spawn` event's start: walk into the spawned areatrigger until its inside set holds the
    /// bot. -1 no such spawn on this map, 0 still walking, 1 inside.
    int32 WalkIntoSpawnedAreaTrigger(Player* bot, State& state, BotGuideStep const& step, uint32 questId, std::string const& trigger);
    /// The step's actor creatures near the bot - \a attackable when one is fighting the bot or
    /// is a valid, non-immune target; \a otherOwner when one fights another player.
    void ScriptedEventActors(Player* bot, State const& state, BotGuideStep const& step, bool& attackable, Player*& otherOwner, uint32* alive = nullptr) const;
    std::vector<uint32> ScriptedEventActorEntries(Player* bot, State const& state, BotGuideStep const* step) const;
    /// Log a held scripted event's end signal on the tick it happens (UpdateBot), whoever owns the tick.
    void NoteScriptedEventEnd(Player* bot, State& state);

    /// Execute a `click` step: Zygor's `click <gameobject>##<id>`,
    /// compiled into `bot_guide_step.gameobject_id`. The bot walks to the object -
    /// the step's own coordinate (the block of guide lines the click belongs to
    /// carries it), else the object's spawn from the world DB - and uses it: the
    /// same two paths a spawn-less-objective step already takes, aimed at the object
    /// the guide names (`CreditGameObjectObjective` with the entry as its hint, then
    /// `CreditGameObjectDeliveredObjective`). Nothing else is credited.
    void DoClick(Player* bot, State& state, BotGuideStep const& step);
    /// The instance a click on \a entries uses: the spawned objects in the bot's phase within
    /// BOT_GAMEOBJECT_SEARCH_RANGE whose entry is one of them or that carry the name and type of one of their
    /// templates (a player tells such objects apart only by place). The nearest one of the entries named, unless a
    /// use left it used until its script or timer resets it (a button, door or goober out of GO_STATE_READY, or
    /// one opened by its lock key spell): then the nearest ready one of them all; with none ready, that nearest.
    /// \a ownEntry, one of \a entries, is the object of the step's own GAMEOBJECT objective: its nearest instance not
    /// left used comes before every other entry, since the other entries' uses do not credit that objective.
    GameObject* PickClickObject(Player* bot, std::vector<uint32> const& entries, uint32 questId = 0, uint32 ownEntry = 0,
        State const* state = nullptr) const;

    /// Zygor `home <inn>`: walk to the step's innkeeper and bind
    /// the hearthstone through the player path (`WorldSession::SendBindPoint`).
    void DoHome(Player* bot, State& state, BotGuideStep const& step);
    void DoBuy(Player* bot, State& state, BotGuideStep const& step);
    enum class BuyResult { Done, Walking, Failed };
    BuyResult BuyCore(Player* bot, State& state, BotGuideStep const& step, char const* from, char const*& failReason, float const* point = nullptr);
    static std::vector<uint32> const& GetItemGoldVendors(uint32 itemId);

    /// Quest the current step belongs to. Zygor emits `kill <creature>` with no
    /// quest id immediately before the `collect ... |q <quest>/<objective>` step
    /// it serves, so a kill step without an explicit quest falls back to the
    /// first quest-bearing step in the same `Order` group before the last-seen
    /// `state.CurrentQuest`.
    uint32 ResolveStepQuest(State& state, BotGuideStep const& step) const;

    /// The lowest level the core would fight a step's attackable *target creatures*
    /// at for \a bot, and the entry that produced it: the step is out of the bot's
    /// reach only when every hostile creature that credits it is.
    /// The live spawn's `GetLevelForTarget` when the bot can see one of the
    /// entries, else `BotGuideMgr::ResolveTargetLevelFor`'s band clamp - both are
    /// the level the bot's combat, aggro and XP use, not the unredirected band's
    /// max a spawn is created at. The entries come from the step's `npc_id`, or -
    /// for Zygor's counted-kill/`objective` steps, which name no creature - from
    /// the quest's own kill objectives. 0 = no target, or none resolvable (the
    /// step is then executed exactly as before).
    uint16 GetStepTargetLevel(Player* bot, State& state, BotGuideStep const& step, uint32& entry) const;

    /// The level the core would fight \a entry at for \a bot: the nearest visible
    /// spawn's `GetLevelForTarget`, else `BotGuideMgr::ResolveTargetLevelFor`.
    /// 0 when the visible spawn is not a valid attack target, or nothing resolves.
    static uint16 KillTargetLevelFor(Player* bot, uint32 entry);

    /// Drop from \a entries every creature above the bot by more than
    /// `Bot.Questing.MaxTargetLevelDelta`, as long as one within it remains.
    static void DropKillTargetsAboveBot(Player* bot, std::vector<uint32>& entries);

    /// Stop hunting state.OutmatchedEntry for \a questId when other spawned creatures credit the same objective; false
    /// when none does, or the creature is already avoided.
    static bool AvoidOutmatchedCreature(Player* bot, State& state, uint32 questId);

    /// Replace the creatures avoided for \a questId in \a entries by the ones that credit the same objective.
    static void DropOutmatchedTargets(State const& state, uint32 questId, std::vector<uint32>& entries);

    /// Refuse a step whose target is content above the bot
    /// *before* engaging it (`Bot.Questing.MaxTargetLevelDelta`), instead of
    /// letting the bot walk in and die until the death counter gives it up.
    /// Returns true when the step was refused and the cursor moved, i.e. the
    /// caller must not execute it.
    bool RefuseTargetAboveBot(Player* bot, State& state, BotGuideStep const& step);

    /// Use an on-use quest item (e.g. Milly's Fire Extinguisher) on an
    /// incomplete monster/gameobject objective of \a questId. Returns true if
    /// the bot cast the item or moved into range (so the caller must not
    /// advance); false when the quest has no such objective or the bot carries
    /// no usable quest item.
    bool NoteItemUseResult(Player* bot, State& state, uint32 questId, uint32 itemId, uint32 spellId, WorldObject const* target, SpellCastResult result);
    /// Restart the item-use streak (NoteItemUseResult's counters and ItemUseSeeded) when the step changed or
    /// reopened since it was keyed.
    static void SyncItemUseStreak(State& state);
    /// The creatures this step's item use already landed on, or nullptr when the streak is keyed to another step.
    static std::set<ObjectGuid> const* ItemUseSeededThisStep(State const& state);
    /// The creatures this step's item use gave up walking to, or nullptr when the streak is keyed to another step.
    static std::set<ObjectGuid> const* ItemUseUnreachableThisStep(State const& state);

    /// A fight owns the bot's movement: it attacks something or something attacks it. The combat flag alone, which a
    /// creature that cannot reach the bot can keep up, does not hold a walk's watchdog.
    static bool FightHolds(Player const* bot);

    /// Walk to where the bot can aim at \a target: a place within \a reach that sees it when it is near but hidden (a
    /// creature on a perch over the bot), else toward the creature.
    void WalkIntoAim(Player* bot, State& state, Creature* target, float reach);
    /// Clear the item-use walk's approach watch.
    static void ResetItemUseApproach(State& state);
    /// The approach watch of an item-use walk to \a target: true when its distance has not dropped a yard below its
    /// best for ITEM_USE_APPROACH_STALL_MS, in which case the creature joins ItemUseUnreachable, the walk is stopped
    /// and the caller returns for the next tick's pick.
    bool ItemUseApproachStalled(Player* bot, State& state, Creature* target, uint32 questId);
    bool TryUseQuestItemOnObjective(Player* bot, State& state, uint32 questId, uint32 guideItemId = 0);
    /// TryUseQuestItemOnObjective for an item whose spell credits \a served on its caster only when it hits its explicit
    /// unit target: the item is aimed at the creatures the spell's conditions name, else at the quest's other MONSTER
    /// objectives' creatures and their kill-credit creatures, the nearest valid target of the spell on the ground first.
    /// It is used while \a servedOpen or one of those objectives is open. False when there is nothing to aim it at.
    bool UseCreditItemOnQuestCreature(Player* bot, State& state, Quest const* quest, Item* item, uint32 spellId,
        SpellInfo const* spellInfo, std::vector<uint32> const& served, bool servedOpen);
    /// TryUseQuestItemOnObjective for an item whose spell puts an action bar on its caster (an OVERRIDE_SPELLS aura)
    /// whose spell credits an open objective of \a served (all open ones when empty) on the hit of a creature its
    /// conditions name, through that creature's SmartAI spell-hit kill credit. The bot walks to the nearest such
    /// creature, uses the item when the bar is missing, then faces the creature and casts the bar's spell; the bar's
    /// spell is cast in the tick the item's use puts the bar on. With \a only it aims at that creature alone and never
    /// walks: False when \a only is out of the spell's reach, the spell is not ready or a use was tried in the last
    /// moment, so the fight goes on. False when no bar spell credits an open objective or no such creature is near.
    bool UseOverrideBarOnQuestCreature(Player* bot, State& state, Quest const* quest, Item* item, uint32 spellId,
        std::vector<uint32> const& served, Creature* only = nullptr);
    /// A spell of an OVERRIDE_SPELLS aura the bot holds (the client's override action bar) that credits an open,
    /// completable MONSTER objective of \a quest on a creature's spell hit - the hit of the spell or of a spell it
    /// triggers (TRIGGER_SPELL, TRIGGER_MISSILE, FORCE_CAST), through the creature's SmartAI spell-hit kill credit - is
    /// aimed at the nearest such creature: the bot walks into the spell's range and line of sight, faces it and casts
    /// at it (its position for a destination-targeted spell). True while it walks, casts or waits for the cast's credit
    /// to land; false when no held bar spell credits an open objective that way or no such creature is near.
    bool CastOverrideSpellAtQuestCreature(Player* bot, State& state, Quest const* quest);

    /// True when \a questId still has an incomplete monster/gameobject objective
    /// and the bot carries a usable quest item for it, i.e. the objective step
    /// must stay put and keep trying instead of falling through to Advance.
    bool HasIncompleteQuestItemObjective(Player* bot, uint32 questId, uint32 guideItemId) const;

    /// Credit an AREATRIGGER objective ("explore the Fargodeep Mine"), which the
    /// client normally credits by announcing that it entered the trigger the
    /// quest is bound to. Announces the trigger - the faithful path, with the
    /// core's conditions, scripts and criteria - when the bot already stands
    /// inside one, or walks to one that sits at the guide's own exploration
    /// point. Returns true while the step is being handled; false when no bound
    /// trigger is usable, so the caller credits the objective at that point.
    bool AnnounceQuestAreaTrigger(Player* bot, State& state, uint32 questId);

    /// Whether any step of \a questId on the route is one the controller can
    /// actually *act* on: a kill/mob/collect/use/cast/click step of its own (those
    /// resolve their own target from the world), an `objective`/`complete` step of
    /// its own that names a coordinate, an NPC, a gameobject or an item, or a
    /// `click` step inside the quest's own block that the compiler could not bind
    /// to it (the gameobject-delivered objective). False means the quest's steps
    /// are hint rows with nothing to walk to and nothing to interact with, which
    /// `DoHint` can only advance past - see `PROBLEM_OBJECTIVE_STEP_UNACTIONABLE`.
    bool QuestHasActionableStep(State const& state, uint32 questId) const;

    /// A step after the cursor, before \a questId's turn-in, that can still deliver the quest's
    /// completion event: a step of \a questId other than its turn-in, or an unbound `click` with a gameobject
    /// (the rule `QuestHasActionableStep` applies inside a quest's block). DoHint waits at an objective point for
    /// the event only when there is none.
    bool LaterStepDeliversQuest(State const& state, uint32 questId) const;
    /// A later row of the quest, before its turn-in, names an objective of it (`|q Q/N`) that is not done.
    bool LaterRowNamesOpenObjective(Player* bot, State const& state, uint32 questId) const;

    /// Rewind to the objective step of \a questId after its turn-in timed out
    /// with the objectives still pending, so the bot retries instead of losing
    /// the quest. Bounded by MAX_QUEST_RETRIES. True whenever the cursor moved -
    /// including the give-up, which moves it *past* the quest's own steps - so
    /// the caller must not advance again (a second advance burns the next
    /// quest's first step, which a step group often shares with this one).
    bool RewindToQuestObjectives(Player* bot, State& state, uint32 questId);

    /// A step that is not the turn-in got no credit (\a reason): move the cursor back to OpenLegBefore within the session.
    /// REWINDS_BEFORE_GIVING_UP rewinds without a rise of the quest's objective total bound it (State::RewindBudget).
    /// @return true when the cursor moved; the caller fails the step otherwise.
    bool RewindUncreditedStep(Player* bot, State& state, uint32 questId, char const* reason);
    /// A `cast` step's spell is not known: move the cursor back to the trainer's `talk` row at most TRAINER_ROWS_BACK rows
    /// before it, within the quest's RewindBudget. @return true when the cursor moved.
    bool RewindToTrainerRow(Player* bot, State& state, uint32 questId, uint32 spellId);
    /// The quest hands \a itemId out at its accept only, and the bot on the quest has it no more (or never had it): the quest
    /// is dropped and the cursor goes back to its accept row. Shares the quest's rewind budget. True when it moved the cursor.
    bool RetakeQuestForSourceItem(Player* bot, State& state, uint32 questId, uint32 itemId);
    /// The row's objective counts casts of a spell (a CastSpell criterion): uses the carried item that has it on use, on a
    /// carried item that fits when the spell takes one. A missing item the quest hands out is taken again.
    bool UseItemForCastCriterion(Player* bot, State& state, BotGuideStep const& step, uint32 questId);
    /// The row before \a index the bot has to do first: the earliest one of the quest, after its accept, whose own objective
    /// is open, creditable now and not that of the row at \a index; with none, the Zygor step that interacts for the quest,
    /// names no objective and so starts what credits the row at \a index. UINT32_MAX when there is none.
    uint32 OpenLegBefore(Player* bot, State const& state, uint32 questId, uint32 index) const;
    /// The quest's rewind budget, started over when its objective total has risen.
    State::RewindBudget& RewindBudgetOf(Player* bot, State& state, uint32 questId) const;

    /// Walk the cursor back to the step of \a prereqQuestId that can still make
    /// progress - its turn-in when it is COMPLETE, its accept when it is not on
    /// the log, an objective step while it is INCOMPLETE - after the accept of
    /// \a questId was refused because that prerequisite is not rewarded while
    /// this route's own step for it sits *behind* the cursor (a give-up that
    /// moved past it, a cursor resumed mid-group). Returns true when it moved
    /// the cursor. Bounded to one rewind per prerequisite per route pass
    /// (State::PrereqRewound).
    ///
    /// Every way it refuses says so in the log, with the reason and (when there
    /// was nowhere to go) the route's own steps for the prerequisite: a refusal
    /// is what puts the successor into the ledger, so which of them fired is the
    /// difference between a route gap and a chain head the route deliberately
    /// abandoned.
    bool RewindToPrerequisite(Player* bot, State& state, uint32 prereqQuestId, uint32 questId);

    /// "26809 (ledger row 'objective_no_credit')" - the head of a give-up as the
    /// refusal diagnostics and the successor rows name it, or
    /// "26809 (no ledger row)" when the ledger refused the write.
    static std::string DescribeGiveUpHead(State::GiveUpNote const& note);

    /// The `prereq_missing` detail's tail for an accept refused because \a blocking
    /// is a quest this route *already gave up on* for this pass: the refusal is
    /// deliberate (nothing can walk back to satisfy a prerequisite whose own steps
    /// the route has abandoned), so the row names the give-up, its head and the
    /// head's own ledger row instead of reading like a successor accept that merely
    /// ran ahead of its predecessor. "" when the route has not given up on it.
    std::string DescribeGivenUpBlocker(State const& state, uint32 blocking);

    /// The route's steps for \a questId as "52:accept, 58:objective, ..." - the
    /// diagnostic for a walk back that had nowhere to go. "" when the route has no
    /// step for the quest at all.
    static std::string DescribeRouteStepsFor(State const& state, uint32 questId);

    /// Rewind to the earliest route step of a quest that is not rewarded yet.
    /// Called when the route ends with quests still open. Bounded by
    /// MAX_ROUTE_REWINDS.
    bool RewindToUnfinishedQuest(Player* bot, State& state);
    /// Whether a quest the route accepts from the cursor on waits, over its chain of prerequisites, on \a questId.
    static bool LaterQuestNeeds(Player* bot, State const& state, uint32 questId);
    /// Gives up a quest whose step killed the bot in both rounds, to be tried again some levels higher.
    /// @return false when a later quest of the route needs it: the step's failure stops the bot.
    bool GiveUpDeadlyQuest(Player* bot, State& state, uint32 questId, char const* reason, std::string const& detail);
    /// Moves the cursor back to a quest given up as deadly once the bot has gained \a levels since.
    bool RetryDeadlyQuest(Player* bot, State& state, uint8 levels);

    /// The first row of [\a from, \a kept) a catch-up goes back to, Step \a kept when there is none; Rows is the rows read.
    struct CatchUpScan
    {
        uint32 Step = 0;
        uint32 Quest = 0;
        uint32 Rows = 0;
    };
    /// Reads \a route as the forward pass walks it, its jumps included, and changes nothing.
    CatchUpScan FindCatchUpStep(Player* bot, State const& state, BotGuideRoute const& route, uint32 from, uint32 kept) const;
    /// Row \a index is work the bot has left behind and can do now: a quest the server gives it, an open objective or a
    /// turn-in, that no row from \a kept on does again and that has not failed on this build.
    bool CatchUpGoesBackTo(Player* bot, State const& state, BotGuideRoute const& route, uint32 index, uint32 kept) const;
    /// The first login after a server start: the guide is read from its first row, and the cursor starts at the step
    /// returned; \a step, the row the bot was on, is kept as the row to go on from.
    uint32 CatchUpAtLogin(Player* bot, State& state, uint32 step);
    /// While a catch-up runs, each move of the cursor goes on to the next row it goes back to, or to the kept row.
    bool TickCatchUp(QuestTick& tick);
    static void WorkOnCaughtUpQuest(State& state, uint32 questId);
    static void EndCatchUp(Player* bot, State& state);
    /// A step that fails during a catch-up gives its quest up on this build and the catch-up goes on; the bot is not stopped.
    bool GiveUpCaughtUpQuest(Player* bot, State& state, uint32 questId, char const* reason, std::string const& detail);
    static std::string PersistedCatchUp(Player const* bot, State const& state);
    static void RestoreCatchUp(State& state, BotGuideRoute const& route, std::string const& stored);

    /// Zygor's `|next` jumps. Applies a pending completion jump, then the current step's entry jumps
    /// (`on_complete` 0: the first whose condition holds); repeated while a jump lands on a step with its own.
    /// Returns the number of jumps taken. A same-guide jump moves the cursor to the target step; a jump to
    /// another guide moves it past the route's end with JumpGuide set (the route-end transition takes it).
    uint32 ApplyStepJumps(Player* bot, State& state);
    void TakeStepJump(Player* bot, State& state, BotGuideStepJump const& jump, uint32 fromOrder, char const* why,
        std::string const& detail);
    /// The current step's only completion is its entry jumps (`|complete false` + `|complete <expr>
    /// |or |next` lines): it holds until one fires.
    bool IsJumpHeldStep(State const& state) const;
    static bool JumpHeldRow(BotGuideRoute const& route, uint32 index);

    /// Walk the bot out of any harmful ground effect it is standing in: a
    /// persistent area aura (dynamic object) or a creature carrying a damaging
    /// periodic-trigger aura. Returns true while the bot is busy avoiding (the
    /// caller must skip the current guide step); false once it is clear.
    bool AvoidHazards(Player* bot, State& state);

    /// Run the target layer (`BotTargetMgr`) and execute its decision - engage a
    /// creature, rest in place or hold. \a step is null on a route-travel leg. True when the layer
    /// consumed the tick (the caller skips the step action); false when it yielded.
    bool RunTargetLayer(Player* bot, State& state, BotGuideStep const* step);

    /// Refresh the hints the layer reads (the step's kind, its hunt point, the heading,
    /// the sticky kills and the grind area); the objective entries are the step's own to set.
    void BuildTargetHints(Player* bot, State& state, BotGuideStep const* step);
    void BuildGoalHints(State& state) const;

    /// The open-world hunt of a solo bot's kill row (BotQuestMgrHunt.cpp): it ranks the row's creatures of the whole area by
    /// danger (BotHuntDanger), flies or walks to the chosen one, and names it to the target layer once the bot stands ready.
    /// Whether the hunt owns the row now; drops a hunt that no longer does.
    bool HuntOwns(Player* bot, State& state, BotGuideStep const* step, uint32 now);
    void DropHunt(Player* bot, State& state, char const* why);
    /// The hunt's flight, ahead of the target layer's own tests (it decides nothing in the air). True when it took the tick.
    bool HuntInAir(Player* bot, State& state, uint32 now);
    /// The hints of the hunt's phase, before the target layer decides.
    void HuntHints(Player* bot, State& state, uint32 now);
    /// What the hunt does on a tick the target layer yielded: choose, travel, wait. True when it took the tick.
    bool AdvanceHunt(Player* bot, State& state, BotGuideStep const& step, uint32 now);
    /// A hunting bot stranded where it stands (BotTravelMgr::Stranded) gives the hunt up for a trip to its target, whose stall
    /// handling takes it away: a flight, a teleport object, the island recovery. True when the trip started.
    bool LeaveStrandedPlace(Player* bot, State& state, BotGuideStep const& step);
    bool ChooseHunt(Player* bot, State& state, uint32 now);
    /// Where a bot that flies lands for the creature \a key at \a at when nothing beside it is open to the sky: the nearest open
    /// place a walk leads from to it, else the row's own point. False when the bot already stands there, or neither is known.
    bool HuntEntrance(Player* bot, State& state, uint64 key, G3D::Vector3 const& at, uint32 now, G3D::Vector3& out, std::string& why);
    /// The chosen creature is gone, moved off, or its spot became worse: the hunt chooses again.
    bool HuntSpotRose(Player* bot, State& state, uint32 now);
    void HuntAgain(State& state, char const* why, uint32 skipMs = 0) const;
    void HuntLanded(Player* bot, State& state, uint32 now);
    /// Walks (or flies) to a place outside every creature's reach; false when the bot stands at one, or none is known.
    bool HuntToSafety(Player* bot, State& state, uint32 now, char const* why);
    /// A corpse inside another creature's reach is left alone unless it holds an item a quest needs.
    bool HuntLeavesCorpse(Player* bot, State& state, Creature* corpse);
    /// A cast under way holds the tick, and keeps the rest window that it belongs to open.
    bool HoldForCast(Player* bot, State& state, uint32 now);
    /// The step takes one thing and leaves (the target layer's grab_and_go situation).
    bool IsGrabAndGoStep(State& state, BotGuideStep const& step);

    /// A bound row that is done drops its entries from the group's objectives.
    void ForgetObjectiveRow(State& state);
    void ForgetObjectiveRow(State& state, uint32 row);

    /// The cursor the hints belong to - the step, or a bound group's first row.
    uint32 TargetHintKey(State& state, BotGuideStep const* step) const;

    /// Tell the layer the step's objective creatures. When they are new, the layer
    /// decides again at once and true is returned if it took the tick.
    bool HandObjectivesToLayer(Player* bot, State& state, std::vector<uint32> const& entries, uint32 questId, uint32 itemId);

    /// An attackable objective the layer did not engage - tapped by another player or in
    /// someone else's fight. The bot closes on it and waits; its death or reset frees it.
    void ApproachUnfoughtObjective(Player* bot, State& state, Creature* target);

    /// Whether the step may walk to \a creature: not when the target layer dropped it as unreachable this step
    /// (BotTargetState::Excluded) or the bot-side drop holds it (BotAI::HoldsUnreachable) - a creature on a perch
    /// or ledge off the bot's navmesh, which a walk to it only stalls against. A creature passed over is named
    /// once per step (a Guide.step.skip_unreachable event).
    bool WalkableObjective(Player* bot, State& state, Creature* creature);

    /// The threats whose aggro reach covers \a target and that the bot may fight: fightable, pullable
    /// (BotAggroMap::Classify) and walkable.
    std::vector<Creature*> FightableHelloGuards(Player* bot, State& state, Creature const* target);

    /// Board the quest's vehicle again: an earlier row of the same quest names an NPC whose spell click seats the bot
    /// on a vehicle (its spell, or a spell it triggers, summons a creature with a VehicleId or under a vehicle
    /// SummonProperties; or the NPC is itself a vehicle). The vehicle is gone (a logout, a death, a restart, the seat
    /// left), so the bot walks back to that NPC and clicks it; seated, DriveControlledVehicle fights the objectives from
    /// the vehicle. Called by a kill step whose every objective creature in reach is out of the walk's reach, or has no
    /// spawn and none alive in the search, and by an objective row whose bound `|invehicle` click leg is already done.
    /// True while it walks or clicks.
    bool ReboardQuestVehicle(Player* bot, State& state, BotGuideStep const& step, uint32 questId);

    /// Loot the corpses the layer's kills left, nearest first, walking to the ones out of
    /// reach. True while it owns the tick.
    bool ServeLootQueue(Player* bot, State& state);

    /// Area loot - one pass loots every queued corpse within the core's 30 yd of where the
    /// bot stands (`BotLootMgr::LootCreatures`), runs the per-corpse bookkeeping, drops them from the
    /// queue and logs the `loot pass:` line and the `Items.loot.pass` event. Returns the corpses opened.
    uint32 RunLootPass(Player* bot, State& state, uint32 legs, float yards, char const* why);

    /// The per-corpse bookkeeping a looted corpse gets (the hunt's emptied spawn).
    void NoteLootedCorpse(Player* bot, State& state, Creature* killed);

    /// Whether a level grind this step started still has levels to make up.
    bool GrindStillNeeded(Player* bot, State& state, BotGuideStep const& step) const;

    /// A target block's `rest <pct>` - stand still in the rest window.
    /// False when the rest is refused (the spot is harmful and no safe point is in reach): nothing is held.
    bool RestInPlace(Player* bot, State& state, uint8 restPct, bool mana, bool ready = false);

    /// The pack retreat. Returns true while the bot is busy
    /// breaking off a fight it is losing (the caller must skip the current guide
    /// step, which is what stops the step from walking the bot back into the
    /// mobs); false when there is nothing to run from, or when the retreat just
    /// ended and the step should proceed normally.
    ///
    /// The decision is the fight's projection - the bot's time to die
    /// (its health over the net damage it takes) against its time to kill every
    /// attacker (their health over the damage it deals), over `Bot.Retreat.WindowMs`
    /// once `Bot.Retreat.MinSampleMs` of samples exist: the fight is broken off when
    /// time to die x `Bot.Retreat.Margin` falls short, or at `Bot.Retreat.FloorPct`
    /// health whatever the numbers. A victim that is nearly dead is finished instead
    /// (`Bot.Retreat.FinishPct`), so a fight the bot is winning is never abandoned. While retreating the bot walks to a regroup
    /// point `Bot.Retreat.Distance` yards away from the attackers' centre, holds
    /// there until it is out of the fight and back to `Bot.Retreat.RecoverPct`,
    /// and then clears its target so the step re-approaches on its own terms -
    /// the step and the route cursor are never touched, so nothing is lost.
    bool RetreatFromFight(Player* bot, State& state);
    /// The creatures the cursor's step group (the consecutive rows of its step_order) names, the NPC whose talk summons a
    /// row's creature, and its kill targets.
    void StepGroupEntries(State const& state, std::vector<uint32>& npcs, std::vector<uint32>& kills) const;
    /// The creatures a `kill`/`mob` row fights for its own open objective: the row's named creatures, the objective's
    /// own creature (a MONSTER objective's ObjectID) and the named creatures of the kill rows of the same step_order
    /// that carry the same quest objective. Empty when the row's quest is not incomplete or its objective is done.
    void StepKillObjectiveEntries(Player* bot, State& state, BotGuideStep const& step, std::vector<uint32>& entries) const;

    /// Write the bot's current guide + step to `character_bot_route`. Called immediately when the guide changes (the stored key and step
    /// belong together, so they must never be persisted apart) and throttled
    /// otherwise; no-op when the bot has no route.
    void SaveRouteCursor(Player* bot, State& state);

    /// Throttled wrapper around SaveRouteCursor, run once per controller tick:
    /// persists the cursor the previous ticks left behind, so a restart resumes
    /// at most ROUTE_CURSOR_SAVE_MS behind the live frontier.
    void MaybeSaveRouteCursor(Player* bot, State& state, uint32 now);

    /// Resolve the persisted cursor back to a route + step.
    /// The cursor is only used while the
    /// bot's goal is unchanged; an unknown guide key falls back to the normally
    /// selected route, and a step past the end of the guide rewinds to its first
    /// step, where the pre-filter re-derives the frontier.
    /// @return true when \a route / \a step were set from the persisted cursor.
    bool ResumeRouteCursor(Player* bot, BotGuideRoute const*& route, uint32& step);

    /// Enter \a route as a fresh pass: cursor at its first step, every per-route
    /// and per-step field reset, the new guide persisted immediately. Shared by
    /// the Zygor `next` chain hand-off and the route leave, because both
    /// are "this is a different guide now" and their reset lists must not drift
    /// apart.
    /// \a catchUp starts the guide where the bot has got to in it (CatchUpRoute), else at its first step.
    void EnterRoute(Player* bot, State& state, BotGuideRoute const* route, bool catchUp = true);
    /// The step a bot starts a selected guide at, before any trip: \a route becomes the last guide of its chain the bot
    /// has got into (RouteFrontier), and the step is the first open one past that point, or an earlier one it depends on -
    /// a quest still in the log, the accept of a missing prerequisite, the way there. The route's size when nothing is
    /// open; 0 for a guide the bot has not done a part of.
    uint32 CatchUpRoute(Player* bot, State const& state, BotGuideRoute const*& route);
    /// One past the last turn-in of \a route the bot has been rewarded for, up to which it has done at least half of
    /// the guide's quests it can take and CATCH_UP_MIN_QUESTS of them; 0 when there is none.
    static uint32 RouteFrontier(Player* bot, BotGuideRoute const& route, uint32& done, uint32& quests);
    static bool CatchUpRowApplies(Player* bot, BotGuideStep const& step);
    /// A bot whose level changed since the last check and whose current route's level band no longer admits it
    /// (`BotGuideMgr::GuideFitsBot`) leaves the route (exit reason `reselect`) for the selection's level-appropriate
    /// guide, or parks when none fits. A bot above its band keeps the route when the band maximum is not an expansion
    /// boundary (`BotGuideMgr::IsExpansionBoundaryLevel`: a starter guide is finished) or, as at login
    /// (`ResumeRouteCursor`), when its map has no exit. True when the route was left.
    bool LeaveRouteOutOfBand(Player* bot, State& state, uint32 now);

    /// The level grind of a `ding` step failed: the bot of the questing or leveling goal leaves the route (exit reason
    /// `level_gate`, not finished) for the selection's next guide, entered at its start without the catch-up. Guides
    /// left this way are excluded until the bot's level changes. False when no other guide is selectable.
    bool LeaveRouteForLevel(Player* bot, State& state, BotGuideStep const& step, std::string const& detail);

    /// The router has no way to the step's map and the route's opening asks for a quest the bot has not done
    /// (`BotGuideMgr::OpeningPrerequisiteBlock`): the bot of the questing or leveling goal leaves the route (exit reason
    /// `opening_prereq`, not finished) for the selection's next guide. False when the opening is not blocked or no
    /// other guide is selectable.
    bool LeaveRouteForPrerequisite(Player* bot, State& state);

    /// The step cannot be completed (any give-up trigger). The first failure of
    /// the cursor's step relogs the bot to retry that same step once (`StepAttempts` = 1,
    /// persisted with the cursor); the second writes the `bot_stopped` row, logs
    /// `Bot '<n>' stopped at <guide> step <s> (quest <q>): <reason> - <detail>` and logs
    /// the bot out, and the pool does not log it back in until `.bots resume`. Either way
    /// the controller halts this bot (`State::Halted`) until the logout lands. The caller
    /// has already written its ledger row (`RecordProblem`), which stays the aggregate.
    void FailStep(Player* bot, State& state, uint32 questId, char const* reason, std::string const& detail);

    /// Records the `reward_rejected` problem for a refused turn-in and fails the step once the core has
    /// refused that same step without a break for `REWARD_REFUSED_FAIL_MS`.
    void NoteRewardRefused(Player* bot, State& state, BotGuideStep const& step, std::string const& rejected);

    /// Zygor `|ding N` - advance at level >= N, grind band mobs near the step
    /// below it (`Grind`).
    void DoDing(Player* bot, State& state, BotGuideStep const& step);

    /// Grind creatures that give the bot XP and are at most its level, near the
    /// step's point (the bot's position without one), until \a done says the gate is
    /// met. Writes a `level_grind` ledger row when it ends. With no killable mob within
    /// `Bot.Questing.GrindRadius` or `Bot.Questing.GrindBudget` minutes spent, a `ding`
    /// step leaves the route (`LeaveRouteForLevel`); otherwise, and when no other guide is
    /// selectable, the step fails (`level_grind_failed`). \a gate names the goal in the row ("ding 12",
    /// "target level 20"). Returns true while the grind owns the tick.
    bool Grind(Player* bot, State& state, BotGuideStep const& step, uint32 questId, bool done,
        std::string const& gate);

    /// Route history rows (`bot_route_history`).
    static void StampRouteEntry(Player* bot, State& state);
    static void TouchRouteHist(Player* bot, State& state, uint32 now);
    static void WriteRouteExit(ObjectGuid guid, State& state, char const* reason, std::string const& successorKey);

    /// The routes this bot keeps dying in - keys whose `RouteDeaths` sum
    /// over rows exited at \a level or above reaches DEATH_GIVEUP_COUNT. The level
    /// filter lets a bot that outlevelled the zone return to it.
    static std::vector<std::string> DeadlyRoutes(State const& state, uint16 level);

    /// `SelectRoute` with \a exclude plus `DeadlyRoutes`; when that leaves
    /// nothing, the selection without the deadly routes (logged once per session).
    static BotGuideRoute const* SelectRouteFor(Player* bot, State& state, std::vector<std::string> const& exclude);
public:
    /// A snapshot of one questing bot's progress clocks, published by the
    /// bot's own tick (never read from State on the console thread).
    struct StuckInfo
    {
        std::string Name;
        uint8 Level = 0;
        uint32 LevelMinutes = 0;
        uint32 DwellMinutes = 0;
        std::string GuideKey;
        uint32 Step = 0;
        bool LevelStalled = false;
        bool StepStalled = false;
    };
    std::vector<StuckInfo> GetStuckInfos(uint32& levelLimitMin, uint32& stepLimitMin) const;
private:
    void TrackProgress(Player* bot, State& state, uint32 now);
    void ForgetProgress(ObjectGuid guid);
    // bot-state: teardown BotQuestMgr::ForgetProgress
    std::map<ObjectGuid, std::pair<uint32, StuckInfo>> _stuckSnap;   // last-publish ms, info
    mutable std::mutex _stuckMutex;
public:
    /// The bot's goal left Questing: close the open route row ('goal_change').
    void OnGoalChange(ObjectGuid guid);
    /// Called from the bot's own tick (BotAI): writes the pending 'goal_change' row.
    void ConsumeGoalChange(Player* bot);
    /// Moves the bot's cursor past the end of its guide: its next tick takes \a nextGuide, or the guide's own successor
    /// when that is empty. World thread only, between the bot's map ticks.
    void LeaveGuide(Player* bot, char const* why, std::string const& nextGuide);
private:

    std::map<ObjectGuid, State> _states;   // bot-state: teardown BotQuestMgr::StopBot
    /// A `.bots moveto` run (staging). Written by the console, read and advanced by the bot's update.
    struct MoveToJob
    {
        float X = 0.0f, Y = 0.0f, Z = 0.0f;
        bool Walk = false;
        bool Steer = false;
        bool ImmuneSet = false, PrevImmune = false; // UNIT_FLAG_IMMUNE_TO_NPC set by this run / its value before
        uint32 StartMs = 0, TimeoutMs = 0, NextSampleMs = 0;
        bool Mounted = false;
        BotSteer::LegStats Base;                // the steer counters when the run started (they persist per target)
        uint32 LastMountMs = 0;
        bool HasPrev = false;
        float PX = 0.0f, PY = 0.0f, PZ = 0.0f;
        uint32 Samples = 0, BelowGround = 0, Overhang = 0, SolidHit = 0, BlockedTicks = 0, LastLegs = 0, LastLegPathType = 0;
        uint32 Flying = 0, Walking = 0, Holding = 0, CastTicks = 0, Water = 0, BelowGround81 = 0;
    };
    // bot-state: teardown BotQuestMgr::StopBot
    std::map<ObjectGuid, MoveToJob> _moveTo;          // guarded by _moveToMutex
    mutable std::mutex _moveToMutex;
    bool RunMoveTo(Player* bot, State& state);
    // bot-state: teardown BotQuestMgr::StopBot
    std::set<ObjectGuid> _pendingGoalChange;          // guarded by _statesMutex
    std::atomic<uint32> _pendingGoalChangeCount{ 0 };
    /// Guards the shape of _states (find/insert/erase) against concurrent
    /// map-update threads; State nodes are address-stable.
    mutable std::shared_mutex _statesMutex;
    /// The stopped bots (`bot_stopped`) and the logouts `FailStep` queued.
    /// Where and why a bot stopped, as in its `bot_stopped` row.
    struct StoppedAt
    {
        std::string Guide;
        uint32 Step = 0;
        std::string Reason;
    };
    // bot-state: kept _stopMutex a stopped bot (its bot_stopped row), loaded for every bot at boot and cleared only by the resume
    std::map<ObjectGuid, StoppedAt> _stopped;         // guarded by _stopMutex
    std::vector<std::pair<ObjectGuid, char const*>> _pendingLogouts;  // guarded by _stopMutex
    mutable std::mutex _stopMutex;
    // bot-state: teardown BotQuestMgr::StopBot
    std::map<ObjectGuid, bool> _teleported;           // guid -> short hop; guarded by _teleportMutex: NoteTeleport / TakeTeleport
    mutable std::mutex _teleportMutex;
    State* FindState(ObjectGuid guid) const;
    State& StateFor(ObjectGuid guid);
};

/// Per-entry world facts the questing code reads (instead of a WorldDatabase query per entry), built
/// once at bot-manager startup from ObjectMgr's in-memory stores (the spawns it accepted at load, the quest area
/// triggers) and immutable afterwards, so map threads read it without a lock.
namespace BotWorldIndex
{
    struct SpawnSummary
    {
        uint32 Spawns = 0;              // spawn rows of the entry
        uint32 Unphased = 0;            // of those, the spawns the core treats as default-visible (no phase, DEFAULT_PHASE, always-visible, inverse)
        std::vector<uint32> Phases;     // the distinct phases the spawns are in (phase groups expanded), ascending
    };

    struct SpawnPos
    {
        uint32 Map = 0;
        float X = 0.0f;
        float Y = 0.0f;
        float Z = 0.0f;
    };

    void Build();
    SpawnSummary const& Creature(uint32 entry);
    SpawnSummary const& GameObject(uint32 entry);
    std::vector<SpawnPos> const& GameObjectSpawns(uint32 entry);
    std::vector<uint32> const& QuestAreaTriggers(uint32 questId);
}

#define sBotQuestMgr BotQuestMgr::instance()

#endif // TRINITYCORE_BOT_QUEST_MGR_H
