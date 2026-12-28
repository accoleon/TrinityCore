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

#include "BotPerf.h"
#include "BotConfig.h"
#include "BotEventLog.h"
#include "Log.h"
#include "StringFormat.h"
#include "Timer.h"
#include <algorithm>
#include <cerrno>
#include <cmath>
#include <fstream>
#include <functional>
#include <mutex>
#include <set>
#include <string_view>
#ifdef __linux__
#include <csignal>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <execinfo.h>
#include <fcntl.h>
#include <link.h>
#include <semaphore.h>
#include <sys/resource.h>
#include <sys/syscall.h>
#include <thread>
#include <unistd.h>
#endif

namespace BotPerf
{
namespace
{
    constexpr uint32_t CONFIG_REFRESH_MS = 5000;
    constexpr uint32_t DEFAULT_WINDOW_S = 60;
    constexpr uint32_t MIN_WINDOW_S = 10;
    constexpr uint32_t MAX_WINDOW_S = 3600;

    std::atomic<uint32_t> s_windowSeconds{DEFAULT_WINDOW_S};

    // World-thread state (only Update touches these).
    uint32_t s_nextConfigMs = 0;
    uint32_t s_windowStartMs = 0;
    bool s_windowOpen = false;

    // Last completed window: written by Update, read by `.bots perf`.
    std::mutex s_lastMutex;
    std::vector<std::string> s_lastLines;

    void ResetTimers()
    {
        for (Timer& t : g_timers)
            t.Take();
        for (Timer& t : g_mapSlots.Timers)
            t.Take();
    }
}

char const* Name(Id id)
{
    switch (id)
    {
        case Id::QuestUpdateBot:        return "quest_update_bot";
        case Id::BotMgrUpdate:          return "bot_mgr_update";
        case Id::RouteLoad:             return "route_load";
        case Id::SyncSaiKillCredit:     return "sync_db_sai_kill_credit";
        case Id::SyncSpellKillCredit:   return "sync_spell_kill_credit";
        case Id::AreaTriggerScan:       return "area_trigger_scan";
        case Id::BotActivity:           return "bot_activity";
        case Id::WalkValidate:          return "walk_validate";
        case Id::KeepOnSurface:         return "keep_on_surface";
        case Id::SurfacePath:           return "surface_path";
        case Id::GroundSnap:            return "ground_snap";
        case Id::PathDoorSearch:        return "path_door_search";
        case Id::PathDoorPlain:         return "path_door_plain";
        case Id::PathDoorOutOfNodes:    return "path_door_out_of_nodes";
        case Id::ApproachPlan:          return "approach_plan";
        case Id::ApproachPlanFull:      return "approach_plan_full";
        case Id::HuntChoose:            return "hunt_choose";
        case Id::HuntCheck:             return "hunt_check";
        case Id::WalkAbility:           return "walk_ability";
        case Id::ThreatPicture:         return "threat_picture";
        case Id::AIUpdate:              return "ai_update";
        case Id::AIPrelude:             return "ai_prelude";
        case Id::AISpecTalent:          return "ai_spec_talent";
        case Id::AICorpse:              return "ai_corpse";
        case Id::AIPet:                 return "ai_pet";
        case Id::AIUpkeep:              return "ai_upkeep";
        case Id::AIHazardSpacing:       return "ai_hazard_spacing";
        case Id::AIGoal:                return "ai_goal";
        case Id::AIInstanceParty:       return "ai_instance_party";
        case Id::AIQuestingAssist:      return "ai_questing_assist";
        case Id::AIFollow:              return "ai_follow";
        case Id::AICombatFacing:        return "ai_combat_facing";
        case Id::GearUpdateBot:         return "gear_update_bot";
        case Id::RotationUpdateBot:     return "rotation_update_bot";
        case Id::DungeonUpdateBot:      return "dungeon_update_bot";
        case Id::QuestTargetLayer:      return "quest_target_layer";
        case Id::QuestRouteTravel:      return "quest_route_travel";
        case Id::QuestSkipSteps:        return "quest_skip_steps";
        case Id::QuestTrackProgress:    return "quest_track_progress";
        case Id::QuestStepExec:         return "quest_step_exec";
        case Id::TargetSample:          return "target_sample";
        case Id::PoolUpdate:            return "pool_update";
        case Id::BotSessionsLoop:       return "bot_sessions_loop";
        case Id::LfgWorldTick:          return "lfg_world_tick";
        case Id::GroupStuckUpdate:      return "group_stuck_update";
        case Id::SyncFindStep:          return "sync_db_find_step";
        case Id::SyncRoster:            return "sync_db_roster";
        case Id::SyncBotLogin:          return "sync_db_bot_login";
        case Id::SyncBotAccount:        return "sync_db_bot_account";
        case Id::SyncOnceIndex:         return "sync_db_once_index";
        case Id::SyncDirectWrite:       return "sync_db_direct_write";
        case Id::EncounterActivePolicy: return "encounter_active_policy";
        case Id::EncounterBossFind:     return "encounter_boss_find";
        case Id::EncounterPolicyCache:  return "encounter_policy_cache";
        case Id::EncounterCasterScan:   return "encounter_caster_scan";
        case Id::EncounterEntryScan:    return "encounter_entry_scan";
        case Id::EncounterSoakStack:    return "encounter_soak_stack";
        case Id::EncounterIntercept:    return "encounter_intercept";
        case Id::EncounterArena:        return "encounter_arena";
        case Id::EncounterStand:        return "encounter_stand";
        case Id::EncounterWalkOut:      return "encounter_walk_out";
        case Id::EncounterTankSwap:     return "encounter_tank_swap";
        case Id::EncounterMarks:        return "encounter_marks";
        case Id::AIInstanceTick:        return "ai_instance_tick";
        case Id::LfgBotPasses:          return "lfg_bot_passes";
        case Id::LfgJanitor:            return "lfg_janitor";
        case Id::LfgHandshakes:         return "lfg_handshakes";
        case Id::LfgHumanQueues:        return "lfg_human_queues";
        case Id::LfgQueueParty:         return "lfg_queue_party";
        case Id::LfgQueuePartyFor:      return "lfg_queue_party_for";
        case Id::DungeonDrivingCheck:   return "dungeon_driving_check";
        case Id::DungeonLeaveRun:       return "dungeon_leave_run";
        case Id::DungeonEnsureRun:      return "dungeon_ensure_run";
        case Id::DungeonSyncRun:        return "dungeon_sync_run";
        case Id::DungeonGuide:          return "dungeon_guide";
        case Id::DungeonCross:          return "dungeon_cross";
        case Id::DungeonStallProbe:     return "dungeon_stall_probe";
        case Id::DungeonWipe:           return "dungeon_wipe";
        case Id::FloorStep:             return "floor_step";
        case Id::FloorLeave:            return "floor_leave";
        case Id::PullWay:               return "pull_way";
        case Id::MemberWay:             return "member_way";
        case Id::MemberWait:            return "member_wait";
        case Id::GatherChoose:          return "gather_choose";
        case Id::CooldownPlan:          return "cooldown_plan";
        case Id::DungeonCompletion:     return "dungeon_completion";
        case Id::DungeonPack:           return "dungeon_pack";
        case Id::DungeonCreditKillBook: return "dungeon_credit_kill_book";
        case Id::DungeonTail:           return "dungeon_tail";
        case Id::DungeonConjure:        return "dungeon_conjure";
        case Id::DungeonCohesion:       return "dungeon_cohesion";
        case Id::DungeonPuller:         return "dungeon_puller";
        case Id::DungeonPickNextPack:   return "dungeon_pick_next_pack";
        case Id::DungeonHeadReach:      return "dungeon_head_reach";
        case Id::DungeonNearBossGather: return "dungeon_near_boss_gather";
        case Id::DungeonPickRefusals:   return "dungeon_pick_refusals";
        case Id::DungeonHeadReachMoved: return "dungeon_head_reach_moved";
        case Id::DungeonRunView:        return "dungeon_run_view";
        case Id::DungeonRunLookup:      return "dungeon_run_lookup";
        case Id::DungeonRunLock:        return "dungeon_run_lock";
        case Id::DungeonSyncGate:       return "dungeon_sync_gate";
        case Id::DungeonCompletionGate: return "dungeon_completion_gate";
        case Id::DungeonPackGate:       return "dungeon_pack_gate";
        case Id::RotationOrders:        return "rotation_orders";
        case Id::RotationInterruptRanks: return "rotation_interrupt_ranks";
        case Id::RotationVerifyCasts:   return "rotation_verify_casts";
        case Id::RotationOutOfMelee:    return "rotation_out_of_melee";
        case Id::RotationResurrect:     return "rotation_resurrect";
        case Id::RotationHealSwap:      return "rotation_heal_swap";
        case Id::RotationCasting:       return "rotation_casting";
        case Id::RotationResolve:       return "rotation_resolve";
        case Id::RotationPreDsl:        return "rotation_pre_dsl";
        case Id::RotationDsl:           return "rotation_dsl";
        case Id::RotationGuardMatch:    return "rotation_guard_match";
        case Id::RotationTargetResolve: return "rotation_target_resolve";
        case Id::RotationSpellLookup:   return "rotation_spell_lookup";
        case Id::RotationCastGates:     return "rotation_cast_gates";
        case Id::RotationEnemyScan:     return "rotation_enemy_scan";
        case Id::RotationStrikeHazard:  return "rotation_strike_hazard";
        case Id::RotationCastIssue:     return "rotation_cast_issue";
        case Id::QuestPreThrottle:       return "quest_pre_throttle";
        case Id::QuestActGoto:           return "quest_act_goto";
        case Id::QuestActAccept:         return "quest_act_accept";
        case Id::QuestActTurnIn:         return "quest_act_turnin";
        case Id::QuestActKill:           return "quest_act_kill";
        case Id::QuestActHint:           return "quest_act_hint";
        case Id::QuestActUse:            return "quest_act_use";
        case Id::QuestActClick:          return "quest_act_click";
        case Id::QuestActOther:          return "quest_act_other";
        case Id::QuestDiagStep:          return "quest_diag_step";
        case Id::QuestEntriesSearch:     return "quest_entries_search";
        case Id::QuestResolveCoord:      return "quest_resolve_coord";
        case Id::QuestStepCreatureFloor: return "quest_step_creature_floor";
        case Id::QuestRouteLookup:       return "quest_route_lookup";
        case Id::QuestGossipReenter:     return "quest_gossip_reenter";
        case Id::WorldTick:              return "world_tick";
        case Id::WorldBeforeMaps:        return "world_before_maps";
        case Id::WorldMaps:              return "world_maps";
        case Id::WorldAfterMaps:         return "world_after_maps";
        case Id::MapUpdateDungeon:       return "map_update_dungeon";
        case Id::MapUpdateRaid:          return "map_update_raid";
        case Id::MapUpdateScenario:      return "map_update_scenario";
        case Id::MapUpdateBattleground:  return "map_update_battleground";
        case Id::MapUpdateOther:         return "map_update_other";
        case Id::HazardScan:             return "hazard_scan";
        case Id::DungeonPartyGathered:   return "dungeon_party_gathered";
        case Id::RotationKickSpell:      return "rotation_kick_spell";
        case Id::CreatureMoveCaps:       return "creature_move_caps";
        case Id::UnitAuraUpdate:         return "unit_aura_update";
        case Id::BotLoginEnter:          return "bot_login_enter";
        case Id::BotAttach:              return "bot_attach";
        case Id::BotLogout:              return "bot_logout";
        case Id::BotLoginLoad:           return "bot_login_load";
        case Id::BotLoginBeforeMap:      return "bot_login_before_map";
        case Id::BotLoginAddMap:         return "bot_login_add_map";
        case Id::BotLoginAfterMap:       return "bot_login_after_map";
        case Id::PathSearch:             return "path_search";
        case Id::PathWide:               return "path_wide";
        case Id::EscapeSpot:             return "escape_spot";
        case Id::EscapeCutOff:           return "escape_cut_off";
        case Id::HazardAvoid:            return "hazard_avoid";
        case Id::PlacePlan:              return "place_plan";
        case Id::FloorRound:             return "floor_round";
        case Id::ControllerUpdate:       return "controller_update";
        case Id::ControllerPlanDefensive: return "controller_plan_defensive";
        case Id::TimelineWalk:           return "timeline_walk";
        case Id::ProtectionWeighed:      return "protection_weighed";
        case Id::HostileAsked:           return "hostile_asked";
        case Id::StaticSight:            return "static_sight";
        case Id::StaticHeight:           return "static_height";
        case Id::GuardShared:            return "guard_shared";
        case Id::EventLogRow:            return "event_log_row";
        case Id::EventLogSample:         return "event_log_sample";
        case Id::EventLogWrite:          return "event_log_write";
        case Id::COUNT:                 break;
    }
    return "unknown";
}

uint64_t PercentileUpperUs(Snapshot const& s, double p)
{
    // Rank against the histogram's own total, not Calls: a Record straddling Take() can leave
    // sum(Hist) != Calls, and the percentile must come from the buckets it indexes.
    uint64_t total = 0;
    for (uint64_t const n : s.Hist)
        total += n;
    if (!total)
        return 0;

    // Nearest rank: ceil(p * total), at least 1 (the epsilon absorbs 0.95 * 100 = 94.999...).
    uint64_t target = static_cast<uint64_t>(std::ceil(p * static_cast<double>(total) - 1e-9));
    if (target < 1)
        target = 1;

    uint64_t const maxUs = s.MaxNs / 1000;
    uint64_t cum = 0;
    for (int i = 0; i < NBUCKETS; ++i)
    {
        cum += s.Hist[i];
        if (cum >= target)
        {
            // The saturated bucket has no upper bound: report the real max, not 2^20.
            if (i == (NBUCKETS - 1))
                return maxUs;
            return std::min<uint64_t>(1ull << (i + 1), maxUs);
        }
    }
    return maxUs;
}

std::string FormatLine(char const* name, uint32_t online, uint32_t windowSeconds, double elapsedSeconds,
    Snapshot const& s)
{
    double const totalUs = static_cast<double>(s.TotalNs) / 1000.0;
    double const meanUs = s.Calls ? totalUs / static_cast<double>(s.Calls) : 0.0;
    double const corePct = elapsedSeconds > 0.0 ? totalUs / (elapsedSeconds * 1e6) * 100.0 : 0.0;
    std::string line = Trinity::StringFormat("BOTPERF {} bots={} window_s={} calls={} acted={} total_us={} mean_us={:.3f} p50_us={} p95_us={} p99_us={} max_us={} core_pct={:.4f}",
        name, online, windowSeconds, s.Calls, s.Acted, s.TotalNs / 1000, meanUs,
        PercentileUpperUs(s, 0.50), PercentileUpperUs(s, 0.95), PercentileUpperUs(s, 0.99),
        s.MaxNs / 1000, corePct);
    if (s.CpuNs)
        line += Trinity::StringFormat(" cpu_us={}", s.CpuNs / 1000);
    return line;
}

// One BOTPERF window of one timer as a Debug.perf.window event: the fields FormatLine prints.
void EmitWindow(char const* name, uint32_t online, uint32_t windowSeconds, double elapsedSeconds, Snapshot const& s)
{
    double const totalUs = static_cast<double>(s.TotalNs) / 1000.0;
    double const meanUs = s.Calls ? totalUs / static_cast<double>(s.Calls) : 0.0;
    double const corePct = elapsedSeconds > 0.0 ? totalUs / (elapsedSeconds * 1e6) * 100.0 : 0.0;
    BotEvent("Debug", "perf", "window").By("framework").Str("timer", name).UInt("bots", online).UInt("window_s", windowSeconds)
        .UInt("calls", s.Calls).UInt("acted", s.Acted).UInt("total_us", s.TotalNs / 1000).Real("mean_us", meanUs)
        .UInt("p50_us", PercentileUpperUs(s, 0.50)).UInt("p95_us", PercentileUpperUs(s, 0.95))
        .UInt("p99_us", PercentileUpperUs(s, 0.99)).UInt("max_us", s.MaxNs / 1000).Real("core_pct", corePct).Emit();
}

void TallySpan(Timer& timer, uint64_t now, uint64_t ns, uint64_t cpuNs)
{
    struct Sums
    {
        uint64_t GivenAt = 0;       // `ScopeClock` when they last went into the timer
        uint64_t Calls = 0;
        uint64_t TotalNs = 0;
        uint64_t MaxNs = 0;
        uint64_t CpuNs = 0;
        std::array<uint32_t, NBUCKETS> Hist{};
    };
    constinit thread_local std::array<Sums, TIMER_COUNT> sums{};
    Sums& own = sums[static_cast<std::size_t>(&timer - g_timers.data())];
    ++own.Calls;
    own.TotalNs += ns;
    own.MaxNs = std::max(own.MaxNs, ns);
    own.CpuNs += cpuNs;
    ++own.Hist[Timer::BucketOf(ns)];
    if (static_cast<double>(now - own.GivenAt) * g_nsPerTick.load(std::memory_order_relaxed) < static_cast<double>(TALLY_NS))
        return;

    timer.Calls.fetch_add(own.Calls, std::memory_order_relaxed);
    timer.TotalNs.fetch_add(own.TotalNs, std::memory_order_relaxed);
    if (own.CpuNs)
        timer.CpuNs.fetch_add(own.CpuNs, std::memory_order_relaxed);
    uint64_t longest = timer.MaxNs.load(std::memory_order_relaxed);
    while (own.MaxNs > longest && !timer.MaxNs.compare_exchange_weak(longest, own.MaxNs, std::memory_order_relaxed))
    {
    }
    for (std::size_t i = 0; i < own.Hist.size(); ++i)
        if (own.Hist[i])
            timer.Hist[i].fetch_add(own.Hist[i], std::memory_order_relaxed);
    own = Sums();
    own.GivenAt = now;
}

void SetScopeClock()
{
    if (g_nsPerTick.load(std::memory_order_relaxed) > 0.0)
        return;
    double nsPerTick = 1.0;
#if defined(__x86_64__) && defined(__linux__)
    std::string source;
    std::ifstream("/sys/devices/system/clocksource/clocksource0/current_clocksource") >> source;
    if (source == "tsc")
    {
        auto const since = std::chrono::steady_clock::now();
        uint64_t const first = __rdtsc();
        std::chrono::steady_clock::duration passed{};
        while (passed < std::chrono::milliseconds(5))
            passed = std::chrono::steady_clock::now() - since;
        uint64_t const ticks = __rdtsc() - first;
        nsPerTick = std::chrono::duration<double, std::nano>(passed).count() / static_cast<double>(ticks);
        g_scopeReadsTsc.store(true, std::memory_order_relaxed);
    }
#endif
    g_nsPerTick.store(nsPerTick, std::memory_order_relaxed);
}

void ReloadConfig()
{
    bool const enable = sBotConfig->Perf.Enable;
    uint32_t window = static_cast<uint32_t>(sBotConfig->Perf.WindowSeconds);
    if (window < MIN_WINDOW_S)
        window = MIN_WINDOW_S;
    else if (window > MAX_WINDOW_S)
        window = MAX_WINDOW_S;
    s_windowSeconds.store(window, std::memory_order_relaxed);

    // The first config read is the boot's; a later one is a reload.
    static bool s_configRead = false;
    char const* const phase = s_configRead ? "reload" : "startup";
    s_configRead = true;

    if (enable == IsEnabled())
        return;

    if (enable)
    {
        ResetTimers();
        s_windowOpen = false;           // Update opens the first window on its next call
        SetScopeClock();
        g_enabled.store(true, std::memory_order_release);
        BotEvent("Debug", "startup", "perf").By("framework").Str("phase", phase).Bool("enabled", true).UInt("window_s", window).Emit();
    }
    else
    {
        g_enabled.store(false, std::memory_order_relaxed);
        s_windowOpen = false;
        std::lock_guard<std::mutex> lock(s_lastMutex);
        s_lastLines.clear();
        BotEvent("Debug", "startup", "perf").By("framework").Str("phase", phase).Bool("enabled", false).Emit();
    }
}

void Update(uint32_t onlineBots)
{
    uint32_t const now = getMSTime();
    if (!s_nextConfigMs || now >= s_nextConfigMs)
    {
        s_nextConfigMs = now + CONFIG_REFRESH_MS;
        ReloadConfig();
    }

    if (!IsEnabled())
        return;

    if (!s_windowOpen)
    {
        s_windowOpen = true;
        s_windowStartMs = now;
        return;
    }

    uint32_t const window = s_windowSeconds.load(std::memory_order_relaxed);
    uint32_t const elapsedMs = getMSTimeDiff(s_windowStartMs, now);
    if (elapsedMs < window * 1000u)
        return;

    s_windowStartMs = now;
    double const elapsedS = elapsedMs / 1000.0;

    std::vector<std::string> lines;
    for (std::size_t i = 0; i < TIMER_COUNT; ++i)
    {
        Snapshot const snap = g_timers[i].Take();
        if (!snap.Calls)
            continue;
        lines.push_back(FormatLine(Name(static_cast<Id>(i)), onlineBots, window, elapsedS, snap));
        EmitWindow(Name(static_cast<Id>(i)), onlineBots, window, elapsedS, snap);
    }

    for (std::size_t i = 0; i < MAP_SLOTS; ++i)
    {
        Snapshot const snap = g_mapSlots.Timers[i].Take();
        if (!snap.Calls)
            continue;
        std::string const name = Trinity::StringFormat("map_update_{}", g_mapSlots.Ids[i].load(std::memory_order_relaxed));
        lines.push_back(FormatLine(name.c_str(), onlineBots, window, elapsedS, snap));
        EmitWindow(name.c_str(), onlineBots, window, elapsedS, snap);
    }

    std::lock_guard<std::mutex> lock(s_lastMutex);
    s_lastLines = std::move(lines);
}

uint64_t ThreadCpuNs()
{
#ifdef __linux__
    timespec cpu{};
    if (!clock_gettime(CLOCK_THREAD_CPUTIME_ID, &cpu))
        return static_cast<uint64_t>(cpu.tv_sec) * 1'000'000'000 + static_cast<uint64_t>(cpu.tv_nsec);
#endif
    return 0;
}

ThreadUse CurrentThreadUse()
{
    ThreadUse use;
#ifdef __linux__
    timespec cpu{};
    if (!clock_gettime(CLOCK_THREAD_CPUTIME_ID, &cpu))
        use.CpuNs = static_cast<uint64_t>(cpu.tv_sec) * 1'000'000'000 + static_cast<uint64_t>(cpu.tv_nsec);
    rusage usage{};
    if (!getrusage(RUSAGE_THREAD, &usage))
    {
        use.Waits = static_cast<uint64_t>(usage.ru_nvcsw);
        use.Preempted = static_cast<uint64_t>(usage.ru_nivcsw);
    }
    // "<ns run> <ns queued> <slices>", kept open for the thread's life.
    struct SchedStat
    {
        int Fd = open("/proc/thread-self/schedstat", O_RDONLY | O_CLOEXEC);
        ~SchedStat() { if (Fd >= 0) close(Fd); }
    };
    static thread_local SchedStat const schedStat;
    std::array<char, 96> text{};
    if (schedStat.Fd >= 0 && pread(schedStat.Fd, text.data(), text.size() - 1, 0) > 0)
        if (char const* const queued = std::strchr(text.data(), ' '))
            use.QueuedNs = std::strtoull(queued, nullptr, 10);
#endif
    return use;
}

std::string FormatStall(char const* name, int64_t mapId, uint64_t endNs, uint64_t wallNs, ThreadUse const& use,
    std::vector<Phase> const& phases, std::vector<Phase> longest)
{
    std::string line = Trinity::StringFormat("BOTPERF_STALL {}", name);
    if (mapId >= 0)
        line += Trinity::StringFormat(" map={}", mapId);
    line += Trinity::StringFormat(" end_ms={} wall_ms={} cpu_ms={} queued_ms={} waits={} preempted={}", endNs / 1'000'000,
        wallNs / 1'000'000, use.CpuNs / 1'000'000, use.QueuedNs / 1'000'000, use.Waits, use.Preempted);
    for (Phase const& phase : phases)
        if (phase.Ns >= 1'000'000)
            line += Trinity::StringFormat(" {}={}", phase.Name, phase.Ns / 1'000'000);

    constexpr std::size_t LISTED = 8;
    std::ranges::stable_sort(longest, std::ranges::greater(), &Phase::Ns);
    for (std::size_t i = 0; i < std::min(LISTED, longest.size()); ++i)
        line += Trinity::StringFormat("{}{}:{}", i ? "," : " longest=", longest[i].Name, longest[i].Ns / 1'000'000);
    return line;
}

#ifdef __linux__
namespace
{
    constexpr std::size_t WATCH_SLOTS = 64;
    constexpr int MAX_FRAMES = 40;

    uint64_t NowNs()
    {
        return static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::nanoseconds>(
            std::chrono::steady_clock::now().time_since_epoch()).count());
    }

    // The open spans the watcher reads: a slot is claimed by a span's thread (Tid) and freed at its end.
    struct WatchSlot
    {
        std::atomic<pid_t> Tid{0};
        std::atomic<uint64_t> StartNs{0};
        std::atomic<char const*> SpanName{nullptr};
        std::atomic<int64_t> MapId{-1};
        uint64_t SampledNs = 0;     // the watcher's own
    };

    std::array<WatchSlot, WATCH_SLOTS> s_watch;

    // One sample at a time: the watcher signals a thread, whose handler fills these and posts.
    std::array<void*, MAX_FRAMES> s_frames;
    std::atomic<int> s_frameCount{0};
    std::atomic<pid_t> s_wanted{0};
    sem_t s_sampled;

    int StackSignal() { return SIGRTMIN + 6; }

    void OnStackSignal(int)
    {
        int const savedErrno = errno;
        pid_t wanted = static_cast<pid_t>(syscall(SYS_gettid));
        if (s_wanted.compare_exchange_strong(wanted, 0))
        {
            s_frameCount.store(backtrace(s_frames.data(), MAX_FRAMES));
            sem_post(&s_sampled);
        }
        errno = savedErrno;
    }

    // The load range of the main program, the first object dl_iterate_phdr reports.
    struct Program
    {
        uintptr_t Base = 0;
        uintptr_t End = 0;
    };

    Program ReadProgram()
    {
        Program program;
        dl_iterate_phdr([](dl_phdr_info* info, std::size_t, void* out)
        {
            Program& p = *static_cast<Program*>(out);
            p.Base = info->dlpi_addr;
            for (int i = 0; i < info->dlpi_phnum; ++i)
                if (info->dlpi_phdr[i].p_type == PT_LOAD)
                    p.End = std::max<uintptr_t>(p.End, info->dlpi_addr + info->dlpi_phdr[i].p_vaddr + info->dlpi_phdr[i].p_memsz);
            return 1;
        }, &program);
        return program;
    }

    void SampleStack(WatchSlot const& slot, Program const& program)
    {
        pid_t const tid = slot.Tid.load();
        uint64_t const start = slot.StartNs.load();
        if (!tid || !start)
            return;

        while (!sem_trywait(&s_sampled))
        {
        }
        s_wanted.store(tid);
        if (syscall(SYS_tgkill, getpid(), tid, StackSignal()))
        {
            s_wanted.store(0);
            return;
        }
        timespec until{};
        clock_gettime(CLOCK_REALTIME, &until);
        until.tv_sec += 1;
        if (sem_timedwait(&s_sampled, &until))
        {
            // Not answered: withdraw the request, or take the answer already under way.
            pid_t expected = tid;
            if (s_wanted.compare_exchange_strong(expected, 0))
                return;
            sem_wait(&s_sampled);
        }

        char const* const name = slot.SpanName.load();
        int64_t const mapId = slot.MapId.load();
        uint64_t const now = NowNs();
        std::string line = Trinity::StringFormat("BOTPERF_STACK {}", name ? name : "?");
        if (mapId >= 0)
            line += Trinity::StringFormat(" map={}", mapId);
        line += Trinity::StringFormat(" at_ms={} run_ms={}", now / 1'000'000, (now - start) / 1'000'000);
        // Frames 0 and 1 are the handler and the signal's return.
        for (int i = 2; i < s_frameCount.load(); ++i)
        {
            uintptr_t const address = reinterpret_cast<uintptr_t>(s_frames[i]);
            if (address >= program.Base && address < program.End)
                line += Trinity::StringFormat(" {:x}", address - program.Base);
            else
                line += " ~";
        }
        TC_LOG_INFO("bots.perf", "{}", line);
    }

    void WatchSpans()
    {
        Program const program = ReadProgram();
        while (true)
        {
            std::this_thread::sleep_for(std::chrono::milliseconds(25));
            if (!IsEnabled())
                continue;
            uint64_t const now = NowNs();
            bool due = false;
            for (WatchSlot& slot : s_watch)
            {
                uint64_t const start = slot.StartNs.load();
                if (!start || start > now)
                    continue;
                uint64_t const since = slot.SampledNs > start ? now - slot.SampledNs : 0;
                if (StackDue(now - start, since))
                {
                    slot.SampledNs = now;
                    due = true;
                }
            }
            // Every open span, so a thread waiting on another shows beside the one it waits for.
            if (due)
                for (WatchSlot const& slot : s_watch)
                    SampleStack(slot, program);
        }
    }

    // First enable only; the thread and the handler stay for the process.
    void StartWatcher()
    {
        static std::once_flag once;
        std::call_once(once, []
        {
            // The first backtrace loads the unwinder, which must not happen inside the handler.
            std::array<void*, 4> warm;
            backtrace(warm.data(), static_cast<int>(warm.size()));
            sem_init(&s_sampled, 0, 0);
            struct sigaction action{};
            action.sa_handler = &OnStackSignal;
            action.sa_flags = SA_RESTART;
            sigemptyset(&action.sa_mask);
            if (!sigaction(StackSignal(), &action, nullptr))
                std::thread(&WatchSpans).detach();
        });
    }

    int OpenWatch(char const* name, int64_t mapId)
    {
        static thread_local pid_t const tid = static_cast<pid_t>(syscall(SYS_gettid));
        for (std::size_t i = 0; i < WATCH_SLOTS; ++i)
        {
            pid_t expected = 0;
            if (!s_watch[i].Tid.load(std::memory_order_relaxed) && s_watch[i].Tid.compare_exchange_strong(expected, tid))
            {
                s_watch[i].SpanName.store(name);
                s_watch[i].MapId.store(mapId);
                s_watch[i].StartNs.store(NowNs());
                return static_cast<int>(i);
            }
        }
        return -1;
    }

    void CloseWatch(int slot)
    {
        if (slot < 0)
            return;
        s_watch[slot].StartNs.store(0);
        s_watch[slot].Tid.store(0);
    }
}
#else
namespace
{
    void StartWatcher() { }
    int OpenWatch(char const*, int64_t) { return -1; }
    void CloseWatch(int) { }
}
#endif

namespace
{
    struct LongScope
    {
        Timer const* Which;
        std::chrono::steady_clock::time_point Start;
        uint64_t Ns;
    };

    // The spans open on this thread, and the long timers that ran in the outermost of them.
    thread_local uint32_t s_openTraces = 0;
    thread_local std::vector<LongScope> s_longScopes;

    char const* TimerName(Timer const* timer)
    {
        for (std::size_t i = 0; i < g_timers.size(); ++i)
            if (timer == &g_timers[i])
                return Name(static_cast<Id>(i));
        return nullptr;             // a map's own timer: the stall names its map
    }

    std::vector<Phase> LongestSince(std::chrono::steady_clock::time_point start)
    {
        std::vector<Phase> longest;
        for (LongScope const& scope : s_longScopes)
        {
            char const* const name = scope.Start >= start ? TimerName(scope.Which) : nullptr;
            if (!name)
                continue;
            auto const itr = std::ranges::find(longest, std::string_view(name), [](Phase const& phase) { return std::string_view(phase.Name); });
            if (itr == longest.end())
                longest.push_back({ name, scope.Ns });
            else
                itr->Ns = std::max(itr->Ns, scope.Ns);
        }
        return longest;
    }

    std::mutex s_mapRunsMutex;
    std::vector<MapRun> s_mapRuns;
    std::chrono::steady_clock::time_point s_mapRunsStart;

    uint32_t ThreadNumber()
    {
        static std::atomic<uint32_t> next = 0;
        static thread_local uint32_t const number = next.fetch_add(1, std::memory_order_relaxed);
        return number;
    }
}

void NoteLongScope(Timer const* timer, std::chrono::steady_clock::time_point start, uint64_t ns)
{
    if (s_openTraces)
        s_longScopes.push_back({ timer, start, ns });
}

std::string FormatMapRuns(uint64_t endNs, uint64_t wallNs, std::vector<MapRun> runs)
{
    constexpr std::size_t LISTED = 8;
    uint64_t sumNs = 0;
    std::set<uint32_t> threads;
    for (MapRun const& run : runs)
    {
        sumNs += run.Ns;
        threads.insert(run.Thread);
    }
    std::ranges::stable_sort(runs, std::ranges::greater(), &MapRun::Ns);
    std::string line = Trinity::StringFormat("BOTPERF_MAPS end_ms={} wall_ms={} maps={} threads={} sum_ms={}", endNs / 1000000, wallNs / 1000000,
        runs.size(), threads.size(), sumNs / 1000000);
    for (std::size_t i = 0; i < std::min(LISTED, runs.size()) && runs[i].Ns >= 1000000; ++i)
        line += Trinity::StringFormat(" {}:{}@{}={}", runs[i].MapId, runs[i].InstanceId, runs[i].StartNs / 1000000, runs[i].Ns / 1000000);
    return line;
}

MapRuns::MapRuns() : _on(IsEnabled())
{
    if (!_on)
        return;
    std::scoped_lock lock(s_mapRunsMutex);
    s_mapRuns.clear();
    s_mapRunsStart = std::chrono::steady_clock::now();
}

MapRuns::~MapRuns()
{
    if (!_on)
        return;
    std::chrono::steady_clock::time_point const now = std::chrono::steady_clock::now();
    std::scoped_lock lock(s_mapRunsMutex);
    uint64_t const wallNs = static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::nanoseconds>(now - s_mapRunsStart).count());
    if (wallNs >= STALL_NS)
        TC_LOG_INFO("bots.perf", "{}", FormatMapRuns(
            static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::nanoseconds>(now.time_since_epoch()).count()), wallNs, s_mapRuns));
}

void MapRuns::Add(uint32_t mapId, uint32_t instanceId, std::chrono::steady_clock::time_point start)
{
    if (!IsEnabled())
        return;
    std::chrono::steady_clock::time_point const now = std::chrono::steady_clock::now();
    auto const ns = [](std::chrono::steady_clock::duration d)
    {
        return static_cast<uint64_t>(std::max<int64_t>(0, std::chrono::duration_cast<std::chrono::nanoseconds>(d).count()));
    };
    std::scoped_lock lock(s_mapRunsMutex);
    s_mapRuns.push_back({ mapId, instanceId, ns(start - s_mapRunsStart), ns(now - start), ThreadNumber() });
}

StallTrace::StallTrace(char const* name, int64_t mapId) : _on(IsEnabled()), _name(name), _mapId(mapId)
{
    if (!_on)
        return;
    StartWatcher();
    _watchSlot = OpenWatch(name, mapId);
    if (!s_openTraces++)
        s_longScopes.clear();
    _use = CurrentThreadUse();
    _start = std::chrono::steady_clock::now();
    _last = _start;
}

StallTrace::~StallTrace()
{
    if (!_on)
        return;
    CloseWatch(_watchSlot);
    --s_openTraces;
    std::chrono::steady_clock::time_point const now = std::chrono::steady_clock::now();
    uint64_t const wallNs = static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::nanoseconds>(now - _start).count());
    if (wallNs < STALL_NS)
        return;
    ThreadUse use = CurrentThreadUse();
    use.CpuNs -= _use.CpuNs;
    use.QueuedNs -= _use.QueuedNs;
    use.Waits -= _use.Waits;
    use.Preempted -= _use.Preempted;
    TC_LOG_INFO("bots.perf", "{}", FormatStall(_name, _mapId,
        static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::nanoseconds>(now.time_since_epoch()).count()), wallNs, use,
        std::vector<Phase>(_phases.begin(), _phases.begin() + _count), LongestSince(_start)));
}

std::vector<std::string> LastWindowLines()
{
    std::lock_guard<std::mutex> lock(s_lastMutex);
    return s_lastLines;
}
}
