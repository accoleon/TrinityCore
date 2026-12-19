# Item 1880: BotQuestMgr structure, behavior-neutral (slice i1880a)

Branch `slice/i1880a` rebased onto `bots` 183ee96b7d (was f4c7990e55; no conflict: bots changed no BotQuestMgr* file in between). Commits, one per step:

| commit | step |
|---|---|
| 3a65789db5 | 1. UpdateBot as an ordered stage table |
| bacd9914dd | 2. State split into per-subsystem sub-structs |
| 8ca9d33dff | 3. BotQuestMgr*.cpp regrouped along subsystem lines |
| (none) | 4. spawn index merge: not done, reason below |

## 1. The stage table (BotQuestMgrTick.cpp)

`BotQuestMgr::UpdateBot` keeps its entry checks (bot in world, `Bot.Questing.Enabled`), reads `now`, finds the state and
runs `TICK_STAGES` in order; a stage returns true where the old body returned. Every stage body is the original lines
(`return;` became `return true;`). The values a later stage reads live in `QuestTick` (the bound step, `objectiveLeg`,
the travel timeout, the step index of the travel clock, the narrowed talk/target row). The off-map `|only if` lambda
became `SkipOffMapOnlyFalse`. Timers: `quest_update_bot` over the whole call as before; `quest_pre_throttle` runs until
the first stage after the throttle (the driver stops it there, before `CountActed`, as the body did); `quest_step_exec`
opens at the first stage of its group (the step's entry diagnostic) and runs to the end; `quest_act_*` inside
TickStepAction. The other existing timers are inside the functions the stages call (quest_track_progress,
quest_skip_steps, quest_route_travel, quest_target_layer, ...).

| # | stage | timer (besides quest_update_bot) | what |
|---|---|---|---|
| 1 | TickTeleportAndTrace | quest_pre_throttle | A teleport off a routed trip is dropped; the set-down gate trace; the rest window's end |
| 2 | TickForcedRest | quest_pre_throttle | A GM-forced rest holds the bot in place |
| 3 | TickHaltedOrStopped | quest_pre_throttle | A queued logout or a stopped step |
| 4 | TickTripClockAndAlive | quest_pre_throttle | A routed trip owns the step's clock; a dead bot ends the tick |
| 5 | TickMovieOrFlight | quest_pre_throttle | A movie or a spell-driven flight holds the route |
| 6 | TickAssistHold | quest_pre_throttle | The party assist holds the route |
| 7 | TickPoolWaitHold | quest_pre_throttle | A Dungeon Finder wait's fill holds the route |
| 8 | TickStartOrPark | quest_pre_throttle | The fast-forward start, the route start, the park exit |
| 9 | TickTrackProgress | quest_pre_throttle | Progress tracking, a scripted event's end, the route-history row |
| 10 | TickThrottle | quest_pre_throttle | The action throttle |
| 11 | TickObserveObjectives | - | The quest objectives observed once per action tick |
| 12 | TickInstanceHolds | - | The instance hold and the finder hold freeze the route |
| 13 | TickRouteBand | - | A route left by level, the cursor save, the quest log sweep |
| 14 | TickPassDoneRows | - | Rows a teleport credited and rows the compiler proved dead are passed |
| 15 | TickMechanicSkipReturn | - | The mechanic skip's carry back |
| 16 | TickStepJumps | - | The step's `|next` jumps and the off-map `|only if` skip |
| 17 | TickTransportTakeOff | - | A take-off from a transport before off-map travel |
| 18 | TickPassOffMapRows | - | Off-map rows already rewarded or given up are passed; the route-map trip is armed |
| 19 | TickRouteTravel | - | The route-map trip and its target layer |
| 20 | TickSkipSatisfied | - | Pet-action credits, the self-buff outcome, the satisfied-step seek |
| 21 | TickOpenStep | - | The step-open event once per step change |
| 22 | TickRouteEnd | - | The route's end: rewind, the next guide, reselect or park |
| 23 | TickBindStep | - | The step's own map; the tick's step is bound |
| 24 | TickObjectiveWatch | - | Objective progress refreshes the step's budgets |
| 25 | TickDeathGiveUps | - | An outmatched fight or repeated deaths give the step up |
| 26 | TickInteractWatchdog | - | The interaction clock, the hazard count, an untaken ride's drop row |
| 27 | TickHazards | - | Ground hazard avoidance |
| 28 | TickChannelHolds | - | A possessed unit, a held pull, a bobber, a cast in flight, the vendor's summon |
| 29 | TickSelfBuffKeepUp | - | The step action's label and the self-buff keep-up |
| 30 | TickFightLayer | - | The retreat and the target layer |
| 31 | TickTaxiHold | - | A taxi flight a talk row's spell click started |
| 32 | TickEnterStep | quest_step_exec | The step's entry diagnostic |
| 33 | TickVehicleLegs | quest_step_exec | A controlled vehicle, a `use` row's vehicle, an `|invehicle` leg |
| 34 | TickStepConditions | quest_step_exec | The step's `|only if` and `|future` |
| 35 | TickInstanceContent | quest_step_exec | A row of a quest given up as instance content |
| 36 | TickStepTravel | quest_step_exec | The step's travel: exits, boarding, walk-in, the trip, a vendor visit |
| 37 | TickStepGates | quest_step_exec | Loot, a given-up quest, a done bound group, a target above the bot |
| 38 | TickInteractPhase | quest_step_exec | The interaction phase, the jump hold, the scripted event |
| 39 | TickNarrowTarget | quest_step_exec | A talk/target line naming several ids acts on the nearest |
| 40 | TickStepAction | quest_step_exec + quest_act_* by action | The step's action, timed by its QuestAct timer |
| 41 | TickTravelClock | quest_step_exec | The travel clock, checked after the action |

## 2. State sub-structs (BotQuestMgr.h)

`State` inherits 14 sub-structs; every member keeps its name, type, initializer and comment, so `state.X` and
`State::X` (BudgetPhase, GotoFloor, GiveUpNote, RouteHist, ...) read as before and no body changes. `OpenLayerHoldMs`
reads members of three sub-structs (StepBudget, RouteCursor, EventSpans) and stays on `State`. The guid-keyed
containers keep their `// bot-state: owner State` tags.

| sub-struct | members | owner file | what |
|---|---|---|---|
| RouteCursor | 40 | BotQuestMgrRoute.cpp | the route, the step, start/park/fast-forward, guide chain and jumps, route history row, cursor save, dwell tracking |
| RouteHolds | 6 | BotQuestMgrTick.cpp | instance, Dungeon Finder, party assist and wait-fill holds |
| StepBudget | 10 | BotQuestMgrTravel.cpp | the travel and interaction clocks, the target layer's uncharged hold |
| TripTravel | 17 | BotQuestMgrTravel.cpp | the routed trip, route-map travel, transport boarding, teleport-object exit |
| WalkState | 51 | BotQuestMgrTravel.cpp | quest walk watchdog, walk-in/walk-out rows, walk chain, move target |
| StepLedger | 25 | BotQuestMgr.cpp | give-ups, retries, failures, objective observation, problem ledger, grind |
| BoundRowState | 21 | BotQuestMgr.cpp | bound row groups and their hunt spots |
| InteractionState | 91 | BotQuestMgrActions.cpp | gossip, clicks, gameobject sources, item hunt, turn-in and taxi rows, mechanic skip glide |
| ItemUseState | 67 | BotQuestMgrUse.cpp | quest items, corpses, scene items, self-buffs, gameobject uses, step casts, fishing |
| ScriptedEventState | 15 | BotQuestMgrUse.cpp | the step's scripted event |
| RideState | 60 | BotQuestMgrVehicle.cpp | quest vehicles, carried rides, possessed units |
| CombatState | 38 | BotQuestMgrCombat.cpp | target layer, loot, hazards, pack retreat, deaths at the step, objective approach |
| RestWindow | 37 | BotQuestMgrRest.cpp | the rest gate, forced rest, Recuperate, consumables, safe rest spot |
| EventSpans | 12 | BotQuestMgrActivity.cpp | step event spans, activity segments, step diagnostics |

(members = top-level declarations; nested types and their fields count once.)

## 3. Files (lines, bots f4c7990e55 -> branch)

| file | before | after | content |
|---|---|---|---|
| BotQuestMgr.cpp | 6296 | 2651 | state table, stop/resume, FailStep, step satisfaction, give-ups, instance content, Advance, bound rows, hunt points |
| BotQuestMgrTick.cpp | - | 2199 | UpdateBot's table and 41 stages, the route holds (from BotQuestMgr.cpp) |
| BotQuestMgrRoute.cpp | - | 1422 | start/park/fast-forward, cursor save/resume/stage, route history, selection, guide chain, jumps (from BotQuestMgr.cpp) |
| BotQuestMgrRest.cpp | - | 454 | the rest window (from BotQuestMgr.cpp) and RestInPlace (from Actions) |
| BotQuestMgrActivity.cpp | - | 370 | Act* event spans (from BotQuestMgr.cpp), DiagEnterStep/DiagStep/CloseAttemptEvent (from Travel) |
| BotQuestMgrVehicle.cpp | - | 2279 | vehicles, carried rides, possession (from Use) |
| BotQuestMgrCombat.cpp | - | 1880 | target layer, loot queue, hazards, retreat (from Use); retreat/death hooks (from BotQuestMgr.cpp) |
| BotQuestMgrActions.cpp | 10384 | 10172 | unchanged but RestInPlace |
| BotQuestMgrUse.cpp | 9330 | 5434 | DoUse, scene items, self-buffs, scripted events, casts, item use, rewinds, BotWorldIndex |
| BotQuestMgrTravel.cpp | 6008 | 5962 | unchanged but the three diagnostics |
| BotQuestMgr.h | 2909 | 3043 | the stage declarations, QuestTick, the sub-structs |
| BotQuestMgrInternal.h | 395 | 504 | the helpers two parts now share |

File-local helpers moved with their only user; constants, types and templates two parts use moved to
BotQuestMgrInternal.h; the functions two parts use (RowWorkQuest, SetOpenHint, TakeOpenHint, FirstSightThisBoot,
SpellClickSeatsOnVehicle, CountNewHostiles, IsHarmfulLiquidAt, TraceRetreatLine, VehicleRunsOwnPath, IsInSpellReach,
HasTrajDestEffect) are declared there and defined in `namespace BotQuestDetail` in the part that had them (the open-hint
statics stay in BotQuestMgr.cpp, one copy). A sorted line-multiset diff of every BotQuestMgr* file before and after
step 3 differs only in includes, licence headers, file comments, `namespace` lines and the new declarations.

## 4. Spawn index merge (Q.P6 / Q.DUP1): not done

The five indexes do not hold the same data, so no one structure replaces them without changing an answer or the hot
path:

| index | key -> value | source rows | order |
|---|---|---|---|
| GetCreatureSpawnIndex (Travel) | creature entry -> spawn points (map, x, y, z, spawnId) | all creature spawns | spawnId within an entry |
| CreatureSpawnCells (BotGuideMgr) | map + 64 yd cell -> spawns with entry and phase fields | all creature spawns | store iteration order (`Order`), which PreferStepCreatureFloor's walk depends on |
| SpawnsWithOwnScript (Use) | creature entry -> spawnIds that carry their own SmartAI script | creature spawns filtered by script | store iteration order |
| HasGameObjectSpawnOnMap (Actions) | gameobject entry -> maps | all gameobject spawns | - |
| SpawnedGameObjectSpellCredits (Travel) | set of creature entries a spawned spellcaster/goober spell credits | gameobject templates of spawned entries, then spells | - |

No two of them share rows, key and order: the first two read the same creature spawns, but by entry in spawnId order
and by cell in store order, and both orders reach an answer (a first match). One structure that keeps
both is a flat spawn array plus two index vectors, which puts an indirection on PreferStepCreatureFloor's per-call walk
(quest_step_creature_floor) and changes the `GetCreatureSpawnPoints` reference API used across the quest code; the
other three are a filtered subset, a gameobject index and derived spell data. All five are function statics built on
first use, not at worldserver start, so a merge does not change the start-up time (`World initialized in 0 minutes 17 seconds` on the base
build's boot, `14 seconds` on the changed build's; neither builds these indexes). The first-use build times on this slice (telemetry
`Debug.startup`, `us`): creature_spawn_index 207097 / 84284 / 59209 us over the slice's three boots (541025 spawns,
62870 entries); kill_credit_index 7293-8663 us. The memory a merge could save is one copy of the creature spawn
points: 541025 x 24 bytes = 13 MB, plus the cell index's 32-byte entries (17 MB) if it held indices instead, against
the 8.4 GiB RSS of the item 1869 baseline (0.2-0.4 %). Left as it is.

## Checks

On the rebased tip (code commit 8ca9d33dff, evidence tip ab8eedb3ae) against `bots` 183ee96b7d:

- Build: `./dev-loop.sh --stack i1880a --force`, the Werror build, `running revision ok: i1880a runs ab8eedb3aea9`.
- Guards: `tools/tests/bot-state-teardown.py --ref slice/i1880a`: `PASS trinitycore slice/i1880a: 0 finding(s)`;
  `tools/tests/bot-conf-keys.py --ref slice/i1880a`: `ok 284 conf keys match 268 code literals`.
- Tidy gate (`tidy-gate-rebased.txt`): `30 of 30 TU(s) compared in 338 s: 0 new, 17 existing, 0 suppressed` (capped at 30 of 55
  including .cpp files; the first round compared 46).
- Offline suite (`docker exec -u 1000 wow-i1880a-builder bash /src/tests/run-offline-tests.sh /build/offline-tests`):
  `All tests passed (3537 assertions in 232 test cases)`.
- Body comparison: `git diff f4c7990e55 183ee96b7d -- '*BotQuestMgr*'` is empty (bots changed none of the files the regroup
  split), so the regroup rebased without a conflict and needs no re-applied move. The sorted, whitespace-normalised
  line multiset of BotQuestMgr.cpp + Actions + Travel + Use on 183ee96b7d against BotQuestMgr, Actions, Travel, Use, Tick, Route, Rest,
  Activity, Vehicle and Combat .cpp on the tip differs in: license headers, comments, `namespace {` -> `namespace BotQuestDetail`
  and `using namespace BotQuestDetail;`, the declarations (QuestTick, TickStage, `TICK_STAGES`, 41 `bool BotQuestMgr::Tick*(QuestTick&)`
  signatures, `SkipOffMapOnlyFalse`) and the stage-table extraction: the stage bodies' `return;` -> `return true/false`, `step`/`bot`/`state`/`now`
  /`objectiveLeg`/`travelTimeout`/`stepIndex`/`actStep` read from `QuestTick` (`tick.*`), `narrowedStep` an `std::optional` in `QuestTick`,
  the off-map lambda `skipOffMapOnlyFalse` -> member `SkipOffMapOnlyFalse`, and `BotPerf::Scope perfStep` an optional in the driver.
  Also moved: `ScopedValue`, `RetreatLine`, `StartFastForward*`, `ACTION_INTERVAL_MS`, `DEATH_GIVEUP_COUNT`,
  `PROBLEM_STEP_KILLS_BOT`, `VehicleRunsOwnPath` declarations to BotQuestMgrInternal.h (bodies unchanged). No State member path
  changed (the sub-structs are base classes). Nothing else differs.

## Regression (one slice, base build then changed build)

One slice, one load per arm, every arm on fresh bots (`--suffix`): `i1892a/perf-load.stage` (80 questing bots, one Den
of Nalorakk finder party, two idle parties) plus ten more Den parties (`i1877a/den.stage --suffix <arm><a..j>`): 11 Den
instances. 20 min steady window starting 12 min after the stage. Arms in order: base (f4c7990e55), changed (bac63b0e9e),
base again (f4c7990e55, A2: the two arms of the first round), then on the rebased branch: changed (ab8eedb3ae, suffix u,
18:13-18:33 PST) and base (bots 183ee96b7d, suffix v, 18:46-19:06 PST). The windows of the first round are in the first
three rows.

| arm | build | turn-ins/h | bots with a turn-in | accepted/h | stuck/h | quest_update_bot mean us | Den kills / wipes |
|---|---|---|---|---|---|---|---|
| base | f4c7990e55 | 744 | 24 | 822 | 3 | 12.25 | 33 / 0 |
| changed | bac63b0e9e | 825 | 26 | 900 | 0 | 10.88 | 33 / 0 |
| base (A2) | f4c7990e55 | 615 | 22 | 696 | 18 | 9.26 | 33 / 0 |
| changed 2 | ab8eedb3ae | 621 | 23 | 672 | 15 | 12.66 | 33 / 0 |
| base 2 | 183ee96b7d | 459 | 18 | 501 | 36 | 9.16 | 33 / 0 |

Files: `regress-{base,after,a2,after2,base2}.tsv`, `botperf-*.tsv`, `den-check-*.txt`, `encounters-after2.txt`, `encounters-base2.txt`.
Every arm's `den.check`: 5 passed, 0 failed (11 closed kills of each of The Hoardmonger, Sentinel of Winter and Nalorakk, 0 closed
wipes on map 2825, no ASSERTION / Segmentation / FreezeDetector).

Pooled (arm means):

| side | arms | turn-ins/h | stuck/h | quest_update_bot mean us |
|---|---|---|---|---|
| changed | 825, 621 | 723 | 7.5 (0, 15) | 11.8 |
| base | 744, 615, 459 | 606 | 19 (3, 18, 36) | 10.2 |

Changed / base = +19 % in turn-ins/h: outside +-10 %, in the direction of more turn-ins on the changed side; stuck per hour is lower on
the changed side. The base arms alone span 459 to 744 (a 62 % spread), so an arm's result is dominated by host load and bot
placement, not by the build; the later two arms (base 2 lowest) ran with a loaded host. The pooled turn-in
rate does not settle a +-10 % band in either direction with five single-slice arms, and no arm points at a regression. The per-call
cost of UpdateBot (`quest_update_bot` mean) is 10.9 and 12.7 us on the changed side against 12.3, 9.3 and 9.2 us on the base side: no
reduction is shown (the earlier 12.25 -> 10.88 was one pair of arms). The stage table adds one indirect call per stage.
Result against the item 1869 acceptance: turn-ins/h pooled not within +-10 % (changed higher), stuck not higher, every Den party finishes.

## Raw windows

`RAW-WINDOWS.md`.
