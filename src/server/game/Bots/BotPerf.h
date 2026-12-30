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

#ifndef TRINITY_BOTPERF_H
#define TRINITY_BOTPERF_H

#include <array>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>
#if defined(__x86_64__) && defined(__linux__)
#include <x86intrin.h>
#endif

/**
 * BotPerf: a permanent, off-by-default metrics facility for the bot framework.
 *
 * A fixed list of named timers (`BotPerf::Id`), each a lock-free set of relaxed atomics: call count,
 * total and max nanoseconds, and a log2-microsecond histogram. Code under measurement opens a
 * `BotPerf::Scope` on a timer; map worker threads and the world thread record concurrently.
 *
 * Every `Bot.Perf.WindowSeconds` the world thread (`BotPerf::Update`, from `BotMgr::Update`) takes and
 * resets all timers and logs one line per timer that had calls on the `bots.perf` logger:
 *
 *   BOTPERF <name> bots=<online> window_s=<n> calls=<n> acted=<n> total_us=<n> mean_us=<x>
 *           p50_us=<x> p95_us=<x> p99_us=<x> max_us=<n> core_pct=<..> [cpu_us=<n>]
 *
 * `cpu_us` is the processor time of the timers `TimesCpu` names; every other duration is wall time.
 *
 * Percentiles are nearest-rank (ceil(p * N), N = the histogram's own total) log2 bucket upper bounds
 * CAPPED AT max_us (bucket i covers [2^i, 2^(i+1)) us, bucket 0 also takes sub-microsecond calls, the last
 * bucket saturates at 2^20 us), so they overstate by up to 2x but never exceed max_us; an empty histogram
 * reports 0; mean_us/total_us/max_us are exact. core_pct is the timer's summed time
 * as a percentage of one core over the window (it exceeds 100 for a timer entered by several threads).
 * `acted` is the number of calls the measured code counted as having done real work (see CountActed).
 * `.bots perf` prints the last completed window.
 *
 * Cost. Off (`Bot.Perf.Enable = 0`, the default): one relaxed load of a std::atomic<bool> per scope, no
 * clock read and no atomic write - about 0.18 ns per scope, the same as the empty loop (-O2). On: two steady_clock reads plus 4 relaxed atomic RMWs (calls, total, histogram,
 * a max load) per scope - about 42 ns per scope single-threaded, uncontended; the histogram/total cache lines are shared, so a hot timer entered from many map threads costs more).
 *
 * One update that runs long is explained by a `BotPerf::StallTrace` (the world tick and each Map::Update):
 *
 *   BOTPERF_STACK <name> [map=<id>] at_ms=<monotonic> run_ms=<n> <offset> <offset> ...
 *   BOTPERF_STALL <name> [map=<id>] end_ms=<monotonic> wall_ms=<n> cpu_ms=<n> queued_ms=<n> waits=<n> preempted=<n> <phase>=<ms> ...
 *
 * `longest=<timer>:<ms>,...` ends it: the named timers of STALL_PART_NS or more that ran in the span on its own thread, longest
 * first (a timer inside another is listed beside it). A world_maps stall is followed by what its worker threads ran:
 *
 *   BOTPERF_MAPS end_ms=<monotonic> wall_ms=<n> maps=<updated> threads=<used> sum_ms=<n> <map>:<instance>@<start>=<ms> ...
 *
 * with the longest map updates first, <start> in ms after the span's start: one long map, many maps on few threads, and maps
 * that all wait for a processor (their queued_ms) read apart.
 *
 * Adding a timer: append an Id before COUNT and a name in `Name()` (BotPerf.cpp). No dynamic registration.
 */
namespace BotPerf
{
    enum class Id : uint8_t
    {
        QuestUpdateBot,         // BotQuestMgr::UpdateBot, whole body (map threads); acted = passed the action throttle
        BotMgrUpdate,           // BotMgr::Update, whole body (world thread)
        RouteLoad,              // BotGuideMgr::LoadRoute cache-miss path, incl. the LoadRouteSteps DB queries
        SyncSaiKillCredit,      // WorldDatabase.Query for the smart_scripts kill-credit entries (once)
        SyncSpellKillCredit,    // SpellMgr scan for kill-credit spell effects (once)
        AreaTriggerScan,        // BotMgr::ReportAreaTriggers, one bot's scan pass (world thread)
        BotActivity,            // BotQuestMgr::UpdateActivity: the per-update classifier + segment bookkeeping (map threads)
        WalkValidate,           // BotWalkValidator::Validate, one leg (map threads); acted = the leg was rejected
        KeepOnSurface,          // BotSteer::KeepOnSurface, one bot update (map threads): the Travel.surface.under diagnostic only
        SurfacePath,            // BotSteer::BuildSurfacePath, one walking leg (map threads); acted = the leg's points follow the surface off its line
        GroundSnap,             // BotSteer::GroundSnapZ, one bot spline position update (map threads); acted = the position's z was moved
        PathDoorSearch,         // PathGenerator::BuildPolyPath with the closed-door cost filter set (map threads), the door rays (about 31 ns each, too short to time per call) and a plain re-search included; acted = the search met a closed door
        PathDoorPlain,          // the plain (no door cost) re-search of a door-cost path (map threads); acted = it reached the end polygon
        PathDoorOutOfNodes,     // count only (0 us): a door-cost findPath that ran out of search nodes; acted = the plain re-search reached the end polygon and replaced its corridor
        ApproachPlan,           // BotTargetMgr PlanLanes, one call (map threads); acted = a full plan (past the Bot.Approach.LaneRefreshMs early return)
        ApproachPlanFull,       // the full plans of ApproachPlan alone: their own mean / p95 / max
        HuntChoose,             // BotQuestMgr::ChooseHunt, one choice of the open-world hunt (map threads); acted = a creature was chosen
        HuntCheck,              // BotQuestMgr::HuntSpotRose, one look at the chosen creature's spot; acted = its danger rose
        WalkAbility,            // BotAI::UseWalkAbility, one call (map threads); acted = it read the walk's navmesh path
        ThreatPicture,          // BotThreatPictures::Build, one party's picture
        AIUpdate,               // BotAI::UpdateAI, whole body incl. the combat facing tail (map threads): one bot tick
        AIPrelude,              // BotAI::UpdateAI from the face hold to the `.bots moveto` gate: combat/sight/fight-walk tracking, activity, surface
        AISpecTalent,           // BotSpecMgr::UpdateBot + BotTalentMgr::UpdateBot
        AICorpse,               // BotAI::HandleCorpseRecovery
        AIPet,                  // the pet stance / taunt / catch-up / assist block and the starter pet grant
        AIUpkeep,               // repair check, BotFightMgr::Tick, surplus sell sweep, EnsureMountAbility, BotOmniumFolio::Ensure
        AIHazardSpacing,        // UpdateLiquidHazard, UpdateBreath, UpdateSpacing
        AIGoal,                 // goal read, ConsumeGoalChange, HoldsRouteInInstance, the assist config reads
        AIInstanceParty,        // BotAI::UpdateInstanceParty (in-instance party layer)
        AIQuestingAssist,       // BotAI::UpdateQuestingAssist
        AIFollow,               // the Leveling follow: UpdatePartyAssistOpenWorld + FollowPartyAnchor
        AICombatFacing,         // BotAI::UpdateCombatFacing (the tail of every UpdateAI)
        GearUpdateBot,          // BotGearMgr::UpdateBot (map threads)
        RotationUpdateBot,      // BotRotationMgr::UpdateBot, whole body (map threads)
        DungeonUpdateBot,       // BotInstanceController::UpdateBot, whole body (map threads)
        QuestTargetLayer,       // BotQuestMgr::RunTargetLayer (map threads)
        QuestRouteTravel,       // BotQuestMgr::UpdateRouteTravel (map threads)
        QuestSkipSteps,         // BotQuestMgr::SkipSatisfiedSteps (map threads)
        QuestTrackProgress,     // BotQuestMgr::TrackProgress (map threads)
        QuestStepExec,          // BotQuestMgr::UpdateBot from the step's entry diagnostic to the end: the step's action
        TargetSample,           // BotTargetMgr::Sample (map threads)
        PoolUpdate,             // BotPoolMgr::Update (world thread)
        BotSessionsLoop,        // BotMgr::Update's per-bot session loop (world thread): teleport acks, area triggers, logouts
        LfgWorldTick,           // BotLfgMgr::WorldTick (world thread)
        GroupStuckUpdate,       // BotGroupStuckMgr::Update (world thread)
        SyncFindStep,           // CharacterDatabase.PQuery for a guide step not in the route cache (BotGuideMgr::FindStepById)
        SyncRoster,             // BotPoolMgr::LoadRoster's CharacterDatabase.Query (startup)
        SyncBotLogin,           // BotMgr::GetStoredBotGoal's CharacterDatabase.Query (staging)
        SyncBotAccount,         // LoginDatabase queries: BotMgr::EnsureBotGameAccount (bot creation), BotPoolMgr::ResolveAccountIds (first login)
        SyncOnceIndex,          // the read-once smart_scripts / areatrigger indexes (first use, then cached)
        SyncDirectWrite,        // CharacterDatabase.DirectExecute from bot code (boot conversions, console commands on parked bots and problem marks)
        EncounterActivePolicy,  // BotEncounter::ActivePolicy on a dungeon map (map threads); acted = a policy was engaged
        EncounterBossFind,      // count only: one FindNearestCreature boss lookup in BotEncounter::EngagedBosses; acted = the boss was in combat
        EncounterPolicyCache,   // count only: one boss-entry lookup in BotEncounter::EngagedBosses; acted = answered from the per-bot per-tick cache (misses = calls - acted)
        EncounterCasterScan,    // the per-rule caster / intercept GetCreatureListWithEntryInGrid scans (intercept, soak, walk-out, stand-untargeted)
        EncounterEntryScan,     // the priority-add / encounter-unit GetCreatureListWithEntryInGrid scans (marks, assist-floor checks)
        EncounterSoakStack,     // BotAI::UpdateEncounterSoak + UpdateEncounterStack
        EncounterIntercept,     // BotAI::UpdateEncounterIntercept
        EncounterArena,         // BotAI::UpdateEncounterArena
        EncounterStand,         // BotAI::SampleEncounterStand + HoldEncounterStandUntargeted (the role stand)
        EncounterWalkOut,       // BotAI::UpdateEncounterWalkOut
        EncounterTankSwap,      // BotAI::UpdateEncounterTankSwap
        EncounterMarks,         // BotAI::UpdateEncounterMarks
        AIInstanceTick,         // count only: one BotAI::UpdateAI tick that took the in-instance branch (the per-tick denominator for the encounter counts)
        LfgBotPasses,           // BotLfgMgr::WorldTick's per-bot UpdateBot loop (world thread)
        LfgJanitor,             // BotLfgMgr::UpdateFinderJanitor (world thread)
        LfgHandshakes,          // BotLfgMgr::WorldTick's per-bot UpdateBotHandshakes loop (world thread)
        LfgHumanQueues,         // BotLfgMgr::UpdateHumanQueues (world thread)
        LfgQueueParty,          // BotLfgMgr::QueueParty, the all-bot party fill (world thread); acted = past its attempt throttle
        LfgQueuePartyFor,       // BotLfgMgr::QueuePartyFor, one dungeon's candidate scan and fill (world thread)
        DungeonDrivingCheck,    // BotInstanceController::UpdateBot's IsDrivingRun test (map threads)
        DungeonLeaveRun,        // BotInstanceController::UpdateBot's not-in-run exit: BotInstanceController::LeaveRun
        DungeonEnsureRun,       // BotInstanceController::UpdateBot: BotInstanceController::EnsureRun (the controller lock)
        DungeonSyncRun,         // BotInstanceController::SyncRun (the run's membership / alive / death book)
        DungeonGuide,           // BotGuideWalkOrders::ResolveGuide + SeedGuideFromBosses + ApplyStagedGuideStart
        DungeonCross,           // BotInstanceController::UpdateTankless + BotCrossOrders::Execute
        DungeonStallProbe,      // BotCrossOrders::StallProbe
        DungeonWipe,            // BotRecoveryOrders::Execute (a member's run-back or regroup)
        FloorStep,              // BotFloor::StepRefused, the floor test of a small step
        FloorLeave,             // BotFloorOrders::Execute, a member's floor sample (inside dungeon_cross's tick)
        PullWay,                // one search of the puller's way over the floor (RoundLeg of BotPullApproachOrders); count = searches
        MemberWay,              // BotWayOrders::Owns, a member's walk tested against the creatures nobody has pulled; count = tests
        MemberWait,             // BotPullChainOrders::MemberWaitOf, where one member of a gather waits now; count = members asked for
        GatherChoose,           // BotGatherCapacity::Choose, one gather's size choice with the patrols and creatures that may join
        CooldownPlan,           // BotRotationMgr::PlanCooldownOrders, one controller tick's group cooldown plan
        DungeonCompletion,      // BotCompletionOrders::UpdateCompletion
        DungeonPack,            // BotPullerOrders::UpdatePack (the kill book scan, credit and loot, the pack's liveness)
        DungeonCreditKillBook,  // BotCompletionOrders::CreditKillBook
        DungeonTail,            // BotInstanceController::UpdateBot after UpdatePack and before the puller: ending, shelter, entry quests, flask, conjure, cohesion
        DungeonConjure,         // the party objects of BotPrepOrders::Execute (inside dungeon_tail)
        DungeonCohesion,        // BotPrepOrders::LogCohesion (inside dungeon_tail)
        DungeonPuller,          // BotPullerOrders::UpdatePuller (the tank's tick)
        DungeonPickNextPack,    // BotPullerOrders::PickNextPack, one call; acted = it returned a head
        DungeonHeadReach,       // PickNextPack's path test, one head; acted = the answer was reused (Run::HeadReachCache)
        DungeonNearBossGather,  // PickNextPack's near-boss gather, one per call that asks it
        DungeonPickRefusals,    // PickNextPack's per-candidate refusal tests (later step, density, near boss), one candidate
        DungeonHeadReachMoved,  // count only: a kept path answer not reused because the puller moved (acted) or the head moved (not acted)
        DungeonRunView,         // count only: one BotRunRef::TickScope registry lookup (one per bot's instance tick); acted = it found a controller
        DungeonRunLookup,       // count only: one BotRunRef::OfBot; acted = answered from the bot's per-tick view (no registry mutex)
        DungeonRunLock,         // count only: an OfBot answered from the view with a controller; acted = this thread already held it (no controller lock)
        DungeonSyncGate,        // count only: a member's tick reaching BotInstanceController::SyncRun; acted = it ran (first in the world tick, or the member's own death, return or arrival)
        DungeonCompletionGate,  // count only: a member's tick reaching BotCompletionOrders::UpdateCompletion; acted = it ran (first in the world tick)
        DungeonPackGate,        // count only: a member's tick reaching UpdatePack's pack liveness and clear; acted = it ran (first in the world tick)
        RotationOrders,         // BotRotationMgr::UpdateBot, the engaged-party block: kick assignments and the Run*Orders acknowledgements
        RotationInterruptRanks, // BotRotationMgr::UpdateBot: RefreshInterruptRanks + ReleaseStaleInterruptClaims
        RotationVerifyCasts,    // BotRotationMgr::UpdateBot: VerifyPendingCasts + CheckConjure
        RotationOutOfMelee,     // BotRotationMgr::UpdateBot: TrackOutOfMelee
        RotationResurrect,      // BotRotationMgr::UpdateBot: TryResurrectPartyMember; acted = it cast or holds a resurrection
        RotationHealSwap,       // BotRotationMgr::UpdateBot: TryHealSwap
        RotationCasting,        // BotRotationMgr::UpdateBot: the casting branch (kick exception, cancel_channel rules)
        RotationResolve,        // BotRotationMgr::UpdateBot: GetRotationSpec, ResolveStrategy, ResolveRotationProgram; acted = past the NextActionMs throttle
        RotationPreDsl,         // BotRotationMgr::UpdateBot from the throttle to the DSL walk: victim upkeep, auto shot, encounter tactics
        RotationDsl,            // BotRotationMgr::RunDslRotation, whole walk; acted = a rule acted
        RotationGuardMatch,     // BotRotationDsl::Program::Match in the rotation walk (early and step match); acted = matched
        RotationTargetResolve,  // the rotation walk's action target resolve (ResolveUnitGate / UnitFor)
        RotationSpellLookup,    // the rotation walk's spell lookup: derived id, GetSpellInfo, HasSpell, GetCastSpellInfo
        RotationCastGates,      // the rotation walk from the step match to the cast: the refusal gates, facing, pooling
        RotationEnemyScan,      // CountNearbyEnemies, one grid search for enemies_within / target_enemies_within; acted = served from the walk's cache
        RotationStrikeHazard,   // the rotation walk's strike-hazard grid search round an area spell's centre
        RotationCastIssue,      // the rotation walk's CastSpell and the bookkeeping after it
        QuestPreThrottle,       // BotQuestMgr::UpdateBot from its entry to the action throttle (every call)
        QuestActGoto,           // BotQuestMgr::UpdateBot's step action: DoGoto
        QuestActAccept,         // BotQuestMgr::UpdateBot's step action: DoAccept
        QuestActTurnIn,         // BotQuestMgr::UpdateBot's step action: DoTurnIn
        QuestActKill,           // BotQuestMgr::UpdateBot's step action: DoKill
        QuestActHint,           // BotQuestMgr::UpdateBot's step action: DoHint (collect, objective, complete)
        QuestActUse,            // BotQuestMgr::UpdateBot's step action: DoUse
        QuestActClick,          // BotQuestMgr::UpdateBot's step action: DoClick
        QuestActOther,          // BotQuestMgr::UpdateBot's step action: talk, target, home, buy and the rest
        QuestDiagStep,          // one DiagStep call site: its reason and detail arguments and the call; acted = Bot.Questing.Debug is on
        QuestEntriesSearch,     // one grid search for the creatures of a list of entries (BotQuestDetail::NearestOfEachEntry / CreaturesOfEntries)
        QuestResolveCoord,      // BotGuideMgr::ResolveCoordinate, one call
        QuestStepCreatureFloor, // BotGuideMgr::PreferStepCreatureFloor, one call; acted = it filled the step's spawn list
        QuestRouteLookup,       // BotGuideMgr::LoadRoute, one call (the cache hit included)
        QuestGossipReenter,     // BotQuestMgr::ReenterQuestGossip's spawn pick, one call
        WorldTick,              // World::Update, whole body (world thread): the p95 of the world update time
        WorldBeforeMaps,        // World::Update from its entry to sMapMgr->Update: timers, BotMgr::Update, sessions, auctions (world thread)
        WorldMaps,              // sMapMgr->Update: the world thread's wait on the map updater
        WorldAfterMaps,         // World::Update after sMapMgr->Update to its end: terrain, battlegrounds, groups, LFG, callbacks, CLI, scripts
        MapUpdateDungeon,       // Map::Update of one dungeon instance map (map worker threads), all dungeon instances pooled
        MapUpdateRaid,          // Map::Update of one raid instance map, pooled
        MapUpdateScenario,      // Map::Update of one scenario map, pooled
        MapUpdateBattleground,  // Map::Update of one battleground or arena map, pooled
        MapUpdateOther,         // Map::Update of an open-world map that found no free MapSlots entry
        HazardScan,             // BotHazard::ScanWorld, one shared or solo hazard scan of the world round a bot (CollectShared)
        DungeonPartyGathered,   // BotPrepOrders::PartyGathered, one call; acted = a member's sight was answered from the run's per-tick sight memo
        RotationKickSpell,      // BotRotationMgr::KickSpellOf / ReadyKickSpell, one walk of the rotation's interrupt rules
        CreatureMoveCaps,       // Creature::UpdateMovementCapabilities, one call (map threads); acted = the creature was falling and its floor height was read
        UnitAuraUpdate,         // Unit::_UpdateSpells' owned-aura loop of one player (map threads); acted = at least one aura took the full update
        BotLoginEnter,          // one bot character entering the world from its loaded holder (WorldSession::HandlePlayerLogin, world thread)
        BotAttach,              // one bot's AI attach in BotMgr::Update: BotAI, attach quests, underworld probe (world thread)
        BotLogout,              // one BotMgr::LogoutBot: teardown and the player's logout and save (world thread)
        BotLoginLoad,           // WorldSession::HandlePlayerLogin's Player::LoadFromDB, every login (world thread)
        BotLoginBeforeMap,      // WorldSession::HandlePlayerLogin's SendInitialPacketsBeforeAddToMap, every login (world thread)
        BotLoginAddMap,         // WorldSession::HandlePlayerLogin's Map::AddPlayerToMap, every login (world thread)
        BotLoginAfterMap,       // WorldSession::HandlePlayerLogin's SendInitialPacketsAfterAddToMap, every login (world thread)
        PathSearch,             // PathGenerator::CalculatePath of a bot, every search of one call (map threads); acted = the path is incomplete or none
        PathWide,               // PathGenerator::SearchLongPath, one call; acted = it reached the end
        EscapeSpot,             // EscapeSpotUsable, one spot; acted = refused without a path search (PathGenerator::MayReachWithin)
        EscapeCutOff,           // EscapeGround::CutOff, one spot, the first of a search with its flood; acted = nothing leads to it
        HazardAvoid,            // BotAI::UpdateCombatHazardAvoidance, one bot update: every spot it asks
        PlacePlan,              // BotPlaceOrders::PlanParty, one party: the danger map and the places (map threads)
        FloorRound,             // BotPullApproachOrders::FloorRound, one search over the floor; acted = it found a way
        ControllerUpdate,       // BotInstanceController::Update, one instance's planners in one map update (map threads); acted = it passed the lock with a run
        ControllerPlanDefensive, // BotRotationMgr::PlanDefensiveOrders, one instance's plan
        TimelineWalk,           // count only: one member's projection walked over the timeline (BotTimeline::Evaluate from TimelineViewOf)
        ProtectionWeighed,      // count only: one protection weighed on a member's projection (BotRotationMgr::ProtectionEffect)
        HostileAsked,           // count only: one waiting creature near a way asked about by BotPaceOrders; acted = the way comes within its reach, so whether it is hostile was asked
        StaticSight,            // count only: one line of sight asked of the static models (Map::isInLineOfSight); acted = answered from the thread's last answers
        StaticHeight,           // count only: one height asked of the static models (TerrainInfo::GetStaticHeight); acted = answered likewise
        GuardShared,            // count only: a guard's tree the program holds more than once, met by an early match; acted = answered from the rule before
        EventLogRow,            // one typed row of a hit, a heal or a projection filled and queued (map threads)
        EventLogSample,         // BotInstanceLog::Update, one instance map's tick (map threads); acted = it wrote samples
        EventLogWrite,          // BotEventLog::WriteBatch, one transaction (the log's own writer thread)
        COUNT
    };

    constexpr std::size_t TIMER_COUNT = static_cast<std::size_t>(Id::COUNT);

    /// log2 buckets of microseconds, 0..2^20 (last bucket saturates).
    constexpr int NBUCKETS = 21;
    constexpr uint64_t TOP_US = 1ull << 20;

    char const* Name(Id id);

    /// Open-world maps' Map::Update timers, one per map id, in a fixed table: a slot is claimed by the
    /// first map id that asks and keeps it for the process. A map id past MAP_SLOTS records into
    /// Id::MapUpdateOther. Output names are `map_update_<mapid>`.
    constexpr std::size_t MAP_SLOTS = 24;

    struct Snapshot
    {
        uint64_t Calls = 0;
        uint64_t Acted = 0;
        uint64_t TotalNs = 0;
        uint64_t MaxNs = 0;
        uint64_t CpuNs = 0;
        std::array<uint64_t, NBUCKETS> Hist{};
    };

    /// The timers that also add up the processor time of their thread: wide spans only, since each reading of the
    /// thread's clock is a system call.
    constexpr bool TimesCpu(Id id)
    {
        switch (id)
        {
            case Id::AIUpdate:
            case Id::AIInstanceParty:
            case Id::RotationUpdateBot:
            case Id::RotationDsl:
            case Id::RotationCastIssue:
            case Id::DungeonUpdateBot:
            case Id::CooldownPlan:
            case Id::HazardScan:
            case Id::MapUpdateDungeon:
            case Id::ControllerUpdate:
            case Id::ControllerPlanDefensive:
            case Id::EventLogWrite:
                return true;
            default:
                return false;
        }
    }

    /// The timers of the steps every bot goes through in every turn. A thread adds up their spans (`TallySpan`): the shared counters of one
    /// timer are one cache line that all map threads write.
    constexpr bool TalliedPerThread(Id id)
    {
        switch (id)
        {
            case Id::AICombatFacing:
            case Id::AICorpse:
            case Id::AIGoal:
            case Id::AIHazardSpacing:
            case Id::AIInstanceParty:
            case Id::AIPet:
            case Id::AIPrelude:
            case Id::AIQuestingAssist:
            case Id::AIUpdate:
            case Id::AIUpkeep:
            case Id::BotActivity:
            case Id::DungeonCohesion:
            case Id::DungeonConjure:
            case Id::DungeonCross:
            case Id::DungeonDrivingCheck:
            case Id::DungeonEnsureRun:
            case Id::DungeonGuide:
            case Id::DungeonPack:
            case Id::DungeonStallProbe:
            case Id::DungeonTail:
            case Id::DungeonUpdateBot:
            case Id::DungeonWipe:
            case Id::EncounterArena:
            case Id::EncounterIntercept:
            case Id::EncounterMarks:
            case Id::EncounterSoakStack:
            case Id::EncounterStand:
            case Id::EncounterTankSwap:
            case Id::EncounterWalkOut:
            case Id::QuestPreThrottle:
            case Id::QuestTrackProgress:
            case Id::QuestUpdateBot:
            case Id::RotationHealSwap:
            case Id::RotationInterruptRanks:
            case Id::RotationOutOfMelee:
            case Id::RotationResolve:
            case Id::RotationResurrect:
            case Id::RotationSpellLookup:
            case Id::RotationTargetResolve:
            case Id::RotationUpdateBot:
            case Id::RotationVerifyCasts:
                return true;
            default:
                return false;
        }
    }

    /// Processor time of the calling thread in ns; 0 where the platform has no such clock.
    uint64_t ThreadCpuNs();

    struct Timer
    {
        std::atomic<uint64_t> Calls{0};
        std::atomic<uint64_t> Acted{0};
        std::atomic<uint64_t> TotalNs{0};
        std::atomic<uint64_t> MaxNs{0};
        std::atomic<uint64_t> CpuNs{0};
        std::array<std::atomic<uint64_t>, NBUCKETS> Hist{};

        /// log2(us) bucket of a duration given in nanoseconds.
        static int BucketOf(uint64_t ns)
        {
            uint64_t v = ns / 1000;
            int idx = 0;
            while (v >= 2)
            {
                v >>= 1;
                ++idx;
            }
            return idx > (NBUCKETS - 1) ? (NBUCKETS - 1) : idx;
        }

        void Record(uint64_t ns)
        {
            Calls.fetch_add(1, std::memory_order_relaxed);
            TotalNs.fetch_add(ns, std::memory_order_relaxed);
            uint64_t prev = MaxNs.load(std::memory_order_relaxed);
            while (ns > prev && !MaxNs.compare_exchange_weak(prev, ns, std::memory_order_relaxed))
            {
            }
            Hist[BucketOf(ns)].fetch_add(1, std::memory_order_relaxed);
        }

        /// Read and reset every field (each exchange is atomic; the set is not one transaction,
        /// so a call straddling the take lands in the next window - fine for statistics).
        Snapshot Take()
        {
            Snapshot s;
            s.Calls = Calls.exchange(0, std::memory_order_relaxed);
            s.Acted = Acted.exchange(0, std::memory_order_relaxed);
            s.TotalNs = TotalNs.exchange(0, std::memory_order_relaxed);
            s.MaxNs = MaxNs.exchange(0, std::memory_order_relaxed);
            s.CpuNs = CpuNs.exchange(0, std::memory_order_relaxed);
            for (int i = 0; i < NBUCKETS; ++i)
                s.Hist[i] = Hist[i].exchange(0, std::memory_order_relaxed);
            return s;
        }
    };

    /// Nearest-rank p-quantile (0 < p <= 1) of the histogram: its bucket upper bound, capped at the max.
    uint64_t PercentileUpperUs(Snapshot const& s, double p);

    /// One BOTPERF line (the format in the file header) for a snapshot.
    std::string FormatLine(char const* name, uint32_t online, uint32_t windowSeconds, double elapsedSeconds,
        Snapshot const& s);

    inline std::atomic<bool> g_enabled{false};
    inline std::array<Timer, TIMER_COUNT> g_timers{};

    constexpr uint32_t NO_MAP = 0xFFFFFFFFu;

    /// The claimed-slot table behind the per-map timers. `Slot` returns the slot index of `mapId`
    /// (claiming a free one on first use), or MAP_SLOTS when the table is full.
    struct MapSlotTable
    {
        std::array<std::atomic<uint32_t>, MAP_SLOTS> Ids;
        std::array<Timer, MAP_SLOTS> Timers{};

        MapSlotTable()
        {
            for (auto& id : Ids)
                id.store(NO_MAP, std::memory_order_relaxed);
        }

        std::size_t Slot(uint32_t mapId)
        {
            for (std::size_t i = 0; i < MAP_SLOTS; ++i)
            {
                uint32_t cur = Ids[i].load(std::memory_order_relaxed);
                if (cur == NO_MAP && Ids[i].compare_exchange_strong(cur, mapId, std::memory_order_relaxed))
                    return i;
                if (cur == mapId)
                    return i;
            }
            return MAP_SLOTS;
        }
    };

    inline MapSlotTable g_mapSlots;

    /// The timer of one Map::Update: a pooled instance-kind timer for `kind` (0 open world, 1 dungeon,
    /// 2 raid, 3 scenario, 4 battleground or arena), else the open-world map's slot, else MapUpdateOther.
    inline Timer& MapTimer(uint32_t mapId, int kind)
    {
        switch (kind)
        {
            case 1: return g_timers[static_cast<std::size_t>(Id::MapUpdateDungeon)];
            case 2: return g_timers[static_cast<std::size_t>(Id::MapUpdateRaid)];
            case 3: return g_timers[static_cast<std::size_t>(Id::MapUpdateScenario)];
            case 4: return g_timers[static_cast<std::size_t>(Id::MapUpdateBattleground)];
            default: break;
        }
        std::size_t const slot = g_mapSlots.Slot(mapId);
        return slot < MAP_SLOTS ? g_mapSlots.Timers[slot] : g_timers[static_cast<std::size_t>(Id::MapUpdateOther)];
    }

    inline bool IsEnabled() { return g_enabled.load(std::memory_order_relaxed); }

    /// A named timer's span this long is listed in the stall it ran in.
    constexpr uint64_t STALL_PART_NS = 20'000'000;

    /// Keeps a long span for the StallTrace open on this thread, if any.
    void NoteLongScope(Timer const* timer, std::chrono::steady_clock::time_point start, uint64_t ns);

    /// What a tick of `ScopeClock` lasts; 0 until `SetScopeClock` ran.
    inline std::atomic<double> g_nsPerTick{0.0};
    inline std::atomic<bool> g_scopeReadsTsc{false};

    /// The clock of the scopes, in ticks: the processor's counter where the system's own steady clock is that counter, else the steady clock.
    inline uint64_t ScopeClock()
    {
#if defined(__x86_64__) && defined(__linux__)
        if (g_scopeReadsTsc.load(std::memory_order_relaxed))
            return __rdtsc();
#endif
        return static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::nanoseconds>(
            std::chrono::steady_clock::now().time_since_epoch()).count());
    }

    /// Chooses the counter `ScopeClock` reads and measures its tick, once, before the first scope is armed.
    void SetScopeClock();

    /// Adds a span of \a ns that ended at \a now (`ScopeClock`) to this thread's sums of \a timer, one of `g_timers`; they go into the timer with
    /// the first span that ends TALLY_NS or more after they last did, so what a window lacks shows in the next one.
    void TallySpan(Timer& timer, uint64_t now, uint64_t ns, uint64_t cpuNs);
    constexpr uint64_t TALLY_NS = 100'000'000;

    /// RAII span. Disabled: one relaxed load, nothing else. A scope opened while disabled stays inert
    /// even if the facility is enabled before it ends.
    class Scope
    {
    public:
        explicit Scope(Id id)
        {
            if (IsEnabled())
            {
                _timer = &g_timers[static_cast<std::size_t>(id)];
                _tallied = TalliedPerThread(id);
                if (TimesCpu(id))
                    _cpuStart = ThreadCpuNs();
                _start = ScopeClock();
            }
        }

        /// A span on a map timer: the lookup runs only while enabled.
        Scope(uint32_t mapId, int kind)
        {
            if (IsEnabled())
            {
                _timer = &MapTimer(mapId, kind);
                if (kind == 1)
                    _cpuStart = ThreadCpuNs();
                _start = ScopeClock();
            }
        }

        ~Scope()
        {
            Stop();
        }

        /// Record now and disarm, for a span that ends before the enclosing block does.
        void Stop()
        {
            if (_timer)
            {
                uint64_t const now = ScopeClock();
                uint64_t const ns = now > _start ? static_cast<uint64_t>(static_cast<double>(now - _start) * g_nsPerTick.load(std::memory_order_relaxed)) : 0;
                uint64_t const cpuNs = _cpuStart ? ThreadCpuNs() - _cpuStart : 0;
                if (_tallied)
                    TallySpan(*_timer, now, ns, cpuNs);
                else
                {
                    _timer->Record(ns);
                    if (cpuNs)
                        _timer->CpuNs.fetch_add(cpuNs, std::memory_order_relaxed);
                }
                if (ns >= STALL_PART_NS)
                    NoteLongScope(_timer, std::chrono::steady_clock::now() - std::chrono::nanoseconds(ns), ns);
                _timer = nullptr;
            }
        }

        Scope(Scope const&) = delete;
        Scope& operator=(Scope const&) = delete;

    private:
        Timer* _timer = nullptr;
        uint64_t _cpuStart = 0;         // 0 = this timer does not read the processor time
        uint64_t _start = 0;
        bool _tallied = false;
    };

    /// CPU use of the calling thread since it started: its processor time and its context switches.
    struct ThreadUse
    {
        uint64_t CpuNs = 0;
        uint64_t Waits = 0;         // voluntary switches: the thread slept (a lock, a read, a query answer)
        uint64_t Preempted = 0;     // involuntary switches: another thread took its processor
        uint64_t QueuedNs = 0;      // ready to run but waiting for a processor (the kernel's run queue delay)
    };

    ThreadUse CurrentThreadUse();

    /// A stall below this length is not logged.
    constexpr uint64_t STALL_NS = 150'000'000;

    /// One phase of a traced span and its length.
    struct Phase
    {
        char const* Name = "";
        uint64_t Ns = 0;
    };

    /// The BOTPERF_STALL line of a span: its wall time beside the thread's own processor time and the time it
    /// waited for a processor (what is left is time it slept) and every phase of 1 ms or more, in order.
    std::string FormatStall(char const* name, int64_t mapId, uint64_t endNs, uint64_t wallNs, ThreadUse const& use,
        std::vector<Phase> const& phases, std::vector<Phase> longest = {});

    /// One map's update inside a world_maps span.
    struct MapRun
    {
        uint32_t MapId = 0;
        uint32_t InstanceId = 0;
        uint64_t StartNs = 0;       // since the span's start
        uint64_t Ns = 0;
        uint32_t Thread = 0;        // any number that tells the threads apart
    };

    /// The BOTPERF_MAPS line of a world_maps stall: its longest map updates.
    std::string FormatMapRuns(uint64_t endNs, uint64_t wallNs, std::vector<MapRun> runs);

    /// Starts the collection of the map updates of one MapManager::Update, and logs them when the span was a stall. The
    /// destructor runs after every map update of the span ended.
    class MapRuns
    {
    public:
        MapRuns();
        ~MapRuns();
        MapRuns(MapRuns const&) = delete;
        MapRuns& operator=(MapRuns const&) = delete;

        /// A map thread: one map's update ended.
        static void Add(uint32_t mapId, uint32_t instanceId, std::chrono::steady_clock::time_point start);

    private:
        bool _on = false;
    };

    /// An update still running after this long has its call stack sampled, then again every STACK_EVERY_NS.
    constexpr uint64_t STACK_AFTER_NS = 150'000'000;
    constexpr uint64_t STACK_EVERY_NS = 100'000'000;

    /// Whether the watcher samples a span now: `runNs` since its start, `sinceNs` since its last sample (0 = none yet).
    constexpr bool StackDue(uint64_t runNs, uint64_t sinceNs)
    {
        return runNs >= STACK_AFTER_NS && (!sinceNs || sinceNs >= STACK_EVERY_NS);
    }

    /// RAII span of one long update, cut into phases by Mark. A span of STALL_NS or more logs one
    /// BOTPERF_STALL line on `bots.perf`, a shorter one nothing. While the facility is enabled a watcher
    /// thread logs the call stacks of a span that runs past STACK_AFTER_NS (Linux): one BOTPERF_STACK line
    /// per thread inside a span, its frames as offsets into the worldserver binary (`addr2line -e`), other
    /// modules' frames as `~`. Disabled: one relaxed load per span.
    class StallTrace
    {
    public:
        static constexpr std::size_t MAX_PHASES = 40;

        explicit StallTrace(char const* name, int64_t mapId = -1);
        ~StallTrace();

        /// The time since the last mark (or the start) belongs to `phase`, a string literal.
        void Mark(char const* phase)
        {
            if (!_on)
                return;
            std::chrono::steady_clock::time_point const now = std::chrono::steady_clock::now();
            if (_count < MAX_PHASES)
                _phases[_count++] = { phase, static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::nanoseconds>(now - _last).count()) };
            _last = now;
        }

        StallTrace(StallTrace const&) = delete;
        StallTrace& operator=(StallTrace const&) = delete;

    private:
        bool _on = false;
        char const* _name;
        int64_t _mapId;
        ThreadUse _use;
        std::chrono::steady_clock::time_point _start;
        std::chrono::steady_clock::time_point _last;
        std::size_t _count = 0;
        int _watchSlot = -1;
        std::array<Phase, MAX_PHASES> _phases;
    };

    /// Run `fn` inside a Scope and return its result (for `if (QueryResult r = Timed(id, [&]{...}))`).
    template <typename F>
    decltype(auto) Timed(Id id, F&& fn)
    {
        Scope const scope(id);
        return std::forward<F>(fn)();
    }

    /// Bump the timer's `acted` counter (a no-op while disabled).
    inline void CountActed(Id id)
    {
        if (IsEnabled())
            g_timers[static_cast<std::size_t>(id)].Acted.fetch_add(1, std::memory_order_relaxed);
    }

    /// Count one zero-duration call (a counter timer), and its `acted` when `acted` is set (a no-op while disabled).
    inline void CountCall(Id id, bool acted)
    {
        if (!IsEnabled())
            return;
        Timer& timer = g_timers[static_cast<std::size_t>(id)];
        timer.Record(0);
        if (acted)
            timer.Acted.fetch_add(1, std::memory_order_relaxed);
    }

    /// Re-read Bot.Perf.Enable / Bot.Perf.WindowSeconds. Enabling starts a fresh window.
    void ReloadConfig();

    /// World thread, every BotMgr::Update: re-reads the config every few seconds and, when a window has
    /// elapsed, snapshots + resets the timers, logs the lines and stores them for `.bots perf`.
    void Update(uint32_t onlineBots);

    /// The last completed window's lines (copied under the small mutex shared with Update);
    /// empty before the first window completes.
    std::vector<std::string> LastWindowLines();
}

#endif
