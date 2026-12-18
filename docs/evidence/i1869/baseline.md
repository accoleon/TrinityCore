# Item 1869 baseline: per-bot tick cost at ~450-500 bots (slice i1869a)

## Build and config

- Base: `bots` 5887c6a39b. Measured binary: slice/i1869a 7295b0ba50 (BotPerf tick, subsystem, sync-DB and
  encounter timers). LFG split (second, short run): 4d28106405 (adds the BotLfgMgr::WorldTick sub-timers).
- worldserver.conf: `MapUpdate.Threads = 4`, `MapUpdateInterval = 10`, `MinWorldUpdateTime = 1` (live's values).
- bots.conf (slice): `Bot.Perf.Enable = 1`, `Bot.Perf.WindowSeconds = 60`, `Bot.AutoLogin.Min/Max = 350` at boot then
  300 (reloaded), `Bot.Dungeon.QueueWithoutPlayer = 1`, `Bot.Dungeon.DungeonId = "2362 2361 1193 1206"`,
  `Bot.Dungeon.PartiesPerDungeon = 5`, `Bot.Raid.Enabled = 0`. At the end `Bot.Enabled = 0` (bots stopped).
- Bots (stage files in this directory):
  - pool: 39 roster bots (levels 8-90) + ~310 created at level 1 (Alliance starting zones), goal questing;
  - `questing-mixed.stage`: 80 questing bots at levels 15/20/25/30 (dps gear provision);
  - `baseline-500.stage`: 100 dungeon-finder bots at level 40 (20 tanks, 20 healers, 60 damage; normal gear
    provision; goal none) drafted by the item-573 harness into 20 parties (5 per dungeon), and 50 idle bots at
    level 9 in Stormwind (below every configured dungeon's band); the idle lines' spec words fail at level 9
    (spec 70) and were dropped from the file after the run; one bot (Graham) did not log in (shares game account
    33 with roster bot Anders);
  - `raids-3470-3421.stage` (composed from `docs/reference/wcl/3470-raid-finder-nekzali.stage` and
    `3421-raid-finder-twin-fangs.stage`): two raid finder groups of 25 on map 3004, so the encounter layers and
    `BotEncounter::ActivePolicy` run against bosses that have policies (only map 3004 has `bot_encounter` rows;
    the four 5-player dungeons have none).
- Timeline: boot 00:22, pool 00:26, LFG/idle stage 00:26, raids + mixed questers 00:35-00:38 PST, warm-up to 00:45,
  **steady window 00:45:00-01:15:00 PST (30 min, 30 BOTPERF windows, telemetry run_id 3)**.
- Online during the window: min/median/max 434/453/490. The count drifts down because stopped questing bots are
  parked offline (`Pool.park.parked` 57 in the window: objective_no_credit 26, step_timeout 8, turnin_ender_away 4,
  prereq_missing 4, step_kills_bot 3, no_route 3, hop_failed 3, reward_rejected 2) and the pool does not refill them.
- 0 crashes, 0 `ASSERTION`, 0 `FreezeDetector`, 0 `Segmentation` in Server.log over the run.

## Whole process (timeline.tsv, 143 samples at 10 s)

| metric | mean | median | p95 | max |
|---|---|---|---|---|
| world update diff (`server info`, ms) | 77.0 | 13 | 816 | 1271 |
| worldserver CPU (cores, docker stats) | 2.56 | - | 3.07 | 3.19 |
| worldserver RSS (GiB) | 8.38 | - | - | 10.58 |

## Per-bot tick

- Bot ticks (`ai_update` calls): 1 586 594 / min at a median of 453 bots = **58.4 ticks per bot per second** (every
  map update; `MapUpdateInterval = 10`).
- **Per-bot tick cost: mean 35.54 us; p95 128 us (worst window 256); p99 1024 us (log2 bucket upper bound, every
  window's median); max 477 ms.** All bot AI together: 93.8 % of one core (about 2.1 ms of CPU per bot per second).
- Its split (core_pct over the window, % of one core): dungeon_update_bot 44.1, rotation_update_bot 15.1,
  ai_instance_party 9.1, ai_prelude 6.6, quest_update_bot 6.1, ai_spec_talent 4.2, ai_upkeep 1.8, ai_hazard_spacing
  1.0, ai_goal 1.0, gear_update_bot 0.86, ai_combat_facing 0.51, ai_pet 0.47, ai_corpse 0.14, ai_questing_assist 0.09;
  the rest (talent hold, skill zone check, the Leveling follow) about 2.8.
- `BotDungeonMgr::UpdateBot` runs on every tick of every bot (outside an instance it is the run-exit check), 1.586 M
  calls/min, mean 16.7 us: the largest single per-tick cost, mostly on bots that are not in a dungeon.

## Every timer over the steady window

`botperf-steady.tsv` (produced by `botperf_summary.py` from the archived telemetry database): per timer the windows
with calls, calls/min, acted/min, mean_us, the median and worst per-window p95 / p99 (log2 upper bounds), max_us and
core_pct averaged over all 30 windows. World-thread timers: bot_mgr_update, bot_sessions_loop, lfg_*, pool_update,
group_stuck_update, area_trigger_scan, sync_db_roster.

## World thread: the LFG party fill

- `lfg_world_tick` is 19.9 % of a core on the world thread (mean 1.74 ms per world tick, max 3.83 s);
  `bot_mgr_update` 22.5 %. Per window the LFG tick totals 10-17 s and its max is 0.8-3.8 s.
- The split run (`botperf-lfg-split.tsv`, run_id 4, 01:19-01:23 PST, 518 bots, inside the warm-up so only a
  confirmation): `lfg_queue_party_for` = **378 ms mean per call, p99 bucket 1.1 s, max 1.12 s; 55 calls/min (4
  dungeons x one attempt per 5 s); 30.1 % of a core**; every other LFG part is under 0.7 %.
- Cause read in the code: `BotLfgMgr::QueuePartyFor` (BotLfgMgr.cpp, the candidate loop) calls
  `sLFGMgr->GetLockedDungeons(guid)` for every online bot to look up one dungeon; `LFGMgr::GetLockedDungeons`
  (DungeonFinding/LFGMgr.cpp:2628) builds the lock status of **every** LFG dungeon for that player (disable checks,
  instance locks, MapDifficulty conditions, the row's PlayerCondition, item level) - ~450 bots x 4 dungeons x the
  whole dungeon list per attempt. It also writes a `Group.finder.candidate` event per refused bot. This explains
  the world update diff's p95 of 816 ms.

## Synchronous database calls from bot code (steady window)

| timer (call site) | calls/min | mean_us | max_us | thread |
|---|---|---|---|---|
| sync_db_route_history (BotQuestMgr::EnsureStarted, finished guides) | 4 | 422 | 4434 | map |
| sync_db_route_deaths (BotQuestMgr::EnsureStarted, deaths) | 4 | 133 | 2371 | map |
| sync_db_level_history (BotQuestMgr::TrackProgress seed) | 4 | 140 | 693 | map |
| sync_db_bot_login (BotMgr login reads: account name, goal, route, rotation; GetStoredBotGoal) | 4 | 321 | 1248 | world |
| sync_db_roster (BotPoolMgr::LoadRoster, every 30 s) | 2 | 1698 | 3656 | world |
| sync_db_direct_write (DirectExecute: route stop, stop release, problem marks, LFG seat keep, group stuck) | 2 | 353 | 1515 | map / world |
| sync_db_find_step, sync_db_once_index, sync_db_bot_account, sync_db_sai_kill_credit | 0 in the window | - | - | - |

About 20 synchronous calls per minute in steady state, < 0.02 % of a core in total: not a hot path at this load.
Login bursts (pool start, stage) and bot creation (`sync_db_bot_account`) fall in the warm-up.

## Encounter layers and BotEncounter::ActivePolicy

`encounter-per-window.tsv`: per window the in-instance ticks (`ai_instance_tick`), ActivePolicy calls / acted /
mean / p99 / max / core_pct, boss lookups (`encounter_boss_find`) and in-combat lookups.

- ActivePolicy is timed only on dungeon maps. **Calls per in-instance bot tick: 3.4-3.9 with no raid on map 3004,
  4.5-5.7 while the two raids were on map 3004** (00:45-00:54). Boss lookups per ActivePolicy call: 2.1-5.1 on
  3004 (each a `FindNearestCreature(entry, 150 yd)`), 0 elsewhere (the policy's map test returns first).
- Cost: on 3004 mean 0.31-1.14 us per call, max 4.5 ms in one window; 0.9-2.1 % of a core while the raids were
  there (50 bots), 0.07-0.09 % otherwise. Over the whole window 0.48 %. Acted (a policy engaged) 74 k/min averaged,
  217-642 k/min during the Twin Fangs pull 00:49:24-00:53:12 (telemetry encounter 3, kill 3:48).
- The layers of `BotAI::UpdateInstanceParty` (whole layer 9.1 %, mean 15.5 us per in-instance tick): soak/stack
  0.15, stand 0.09, arena 0.06, walk-out 0.06, marks 0.06, intercept 0.05, tank swap 0.02 % of a core; the rest
  of the layer is the party assist, target orders and the follow.
- Caster scans (`encounter_caster_scan`, the four per-rule `GetCreatureListWithEntryInGrid` sites): **0 calls** -
  no rule of Nek'zali or Twin Fangs reached them in this run; entry scans 6 calls. A pull of a boss with caster
  rules is needed to price them.

## Top 10 by core_pct (steady window, % of one core)

| # | timer | core_pct | file:function |
|---|---|---|---|
| 1 | ai_update | 93.8 | BotAI.cpp BotAI::UpdateAI (the whole tick; its parts below) |
| 2 | dungeon_update_bot | 44.1 | BotDungeonMgr.cpp BotDungeonMgr::UpdateBot (every bot, every tick) |
| 3 | lfg_queue_party_for (split run) / lfg_world_tick | 30.1 / 19.9 | BotLfgMgr.cpp BotLfgMgr::QueuePartyFor -> LFGMgr.cpp LFGMgr::GetLockedDungeons (world thread) |
| 4 | bot_mgr_update | 22.5 | BotMgr.cpp BotMgr::Update (world thread; mostly the LFG tick) |
| 5 | rotation_update_bot | 15.1 | BotRotationMgrTick.cpp BotRotationMgr::UpdateBot |
| 6 | path_door_search | 10.1 | Movement/PathGenerator.cpp BuildPolyPath with the closed-door cost filter |
| 7 | ai_instance_party | 9.1 | BotAI.cpp BotAI::UpdateInstanceParty |
| 8 | ai_prelude | 6.6 | BotAI.cpp BotAI::UpdateAI head: TrackCombat, TrackPartySight, DropUnreachableUnengaged, DropSightBlockedVictim, UpdateFightWalk, UpdateActivity, KeepOnSurface |
| 9 | quest_update_bot | 6.1 | BotQuestMgr.cpp BotQuestMgr::UpdateBot |
| 10 | ai_spec_talent | 4.2 | BotSpecMgr.cpp BotSpecMgr::UpdateBot + BotTalentMgr.cpp BotTalentMgr::UpdateBot (every tick) |

## Top 10 by p99 per call (steady window; p99 = median window's log2 bucket bound, worst window and max)

| # | timer | p99_us (worst) | max_us | file:function |
|---|---|---|---|---|
| 1 | lfg_queue_party_for (split run) | 751 492 (1 118 720) | 1 118 720 | BotLfgMgr.cpp BotLfgMgr::QueuePartyFor |
| 2 | quest_route_travel | 3583 (6008) | 56 119 | BotQuestMgrTravel.cpp BotQuestMgr::UpdateRouteTravel |
| 3 | bot_mgr_update | 2048 (8192) | 3 849 438 | BotMgr.cpp BotMgr::Update |
| 4 | quest_step_exec | 1024 (2048) | 219 433 | BotQuestMgr.cpp BotQuestMgr::UpdateBot, the step's action after DiagEnterStep |
| 5 | ai_update | 1024 (1024) | 477 305 | BotAI.cpp BotAI::UpdateAI |
| 6 | bot_sessions_loop | 1024 (4096) | 76 167 | BotMgr.cpp BotMgr::Update, the bot session loop |
| 7 | approach_plan_full | 1024 (4096) | 6220 | BotTargetMgr.cpp PlanLanes (full plan) |
| 8 | dungeon_update_bot | 512 (1024) | 123 384 | BotDungeonMgr.cpp BotDungeonMgr::UpdateBot |
| 9 | quest_target_layer | 512 (512) | 159 694 | BotQuestMgrUse.cpp BotQuestMgr::RunTargetLayer |
| 10 | walk_validate | 500 (1024) | 8373 | BotWalkValidator.cpp BotWalkValidator::Validate |

## Regression baseline (same tip, steady window)

- Questing: 287 bots with guide activity; **`Guide.quest.turned_in` 810 in 30 min = 1620 per hour** (93 bots turned
  in), `Guide.quest.accepted` 914. Stalls: **`Guide.step.stuck` 122 = 244 per hour** (117 bots), **`Pool.park.parked`
  57 = 114 per hour**. `tools/leveling i1869a --since '2026-12-18 00:45' --until '2026-12-18 01:15'`: 104 bots,
  39.0 bot-h, band L1-9 12.43 quests/h, 1.7 deaths/h.
- LFG: 20 five-player parties held the whole window (`bots dungeon count`: 5 instances x 25 players on each of
  2520, 2521, 1477, 1458). **Five-player runs completed in the window: 0**; ended: 1 (2361, `tankless`, 00:48).
  Pull kills: 2521 102, 1477 11, 2520 0, 1458 0; every party logged `Group.stuck` episodes (2520 5, 1458 5, 1477 5,
  2521 6 groups). Raids: wing 3316 run `finished` at 00:53 (Twin Fangs kill 3:48); before the window Nek'zali 2:36
  and Twin Fangs 3:27 kills. `Group.run.enter` 31 rows (15 bots) in the window.
- Rotation damage at a target dummy: **no harness exists**, offline or on a slice. `tools/dps-model` projects pull
  damage from recorded pulls (offline, not a dummy), `tools/client-testing/cast-sampler.py` samples a client
  character's casts at a dummy (not bot rotation damage). Not measured.

## Files

- `baseline-500.stage`, `questing-mixed.stage`, `raids-3470-3421.stage` - the staged bots.
- `botperf_summary.py` - the window aggregation; `botperf-steady.tsv`, `botperf-lfg-split.tsv`, `encounter-per-window.tsv`.
- `RAW-WINDOWS.md` - the archived telemetry database (every BOTPERF window as `Debug.perf.window` rows), logs and timeline.
