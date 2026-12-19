# i1878a: BotAI.cpp and BotMgr.cpp split by subsystem (behavior-neutral)

Branch `slice/i1878a`, base `bots` 217cad1149. Commits: the move (816443e06d), `BotMgrInternal.h` comment, and the clang-tidy
fix (86ede2898d, three `chase->GetRange()` reads bound once). No function body changed in the move; no perf claim.

## Files (`file-table.txt`)

| file | lines | holds |
|---|---|---|
| BotAI.cpp | 722 | constructor, UpdateAI (the layer loop), slow-layer interval, TryGrantStarterPet |
| BotAIFollow.cpp | 1298 | party anchor, follow stops (pick, walk, stall, unstick), StartFollow/StopFollow |
| BotAIEvents.cpp | 769 | kill, heal, damage, absorb and avoidance events, WriteRevived, TrackCombat |
| BotAIParty.cpp | 775 | UpdateSpacing, follow target, UpdateInstanceParty, party-mate queries |
| BotAIAssist.cpp | 1614 | mark list, party assist target, tank threat, UpdatePartyAssist, questing assist |
| BotAIEngage.cpp | 781 | combat posture, engage stand-off, sight-blocked drops, move claims, EngageTarget |
| BotAIStandSpot.cpp | 1683 | party sight, interference, healer spot, UpdateStandSpot, melee dps angle |
| BotAIMeleeGate.cpp | 1371 | melee gate and dry spot, UpdateCombatPosture, tank step back |
| BotAIHazard.cpp | 1366 | escape spots, liquid and breath hazards, UpdateCombatHazardAvoidance |
| BotAICarried.cpp | 969 | charge block, carried-area avoidance, encounter stack |
| BotAIDeath.cpp | 766 | dungeon death, corpse recovery, rez wait |
| BotAIFacing.cpp | 1539 | cast facing, face-hold strafe, cast site, combat facing, ledge drop, climb back |
| BotAIEncounter.cpp | 1306 | encounter marks, spread pick, tank swap, intercept, arena, soak |
| BotAIEncounterWalk.cpp | 890 | walk abilities, fight walk, EncounterMoveTo, stand and position orders |
| BotAIWalkOut.cpp | 579 | walk-out order and UpdateEncounterWalkOut |
| BotAITankStand.cpp | 1253 | tank stand, tank orders, pair stand, pet cleave, melee rim, role stand |
| BotAIInternal.h / .cpp | 458 / 437 | types, constants and helpers two or more parts use (`namespace BotAIDetail`, `using namespace`) |
| BotMgr.cpp | 2112 | instance, init, update, views, logout/teardown, goals, routes, invites, teleport, chromie |
| BotMgrClient.cpp | 1004 | client stand-in: teleport ack, area triggers, scenes, movies, resurrect, landing, taxi |
| BotMgrAccounts.cpp | 870 | Battle.net/game accounts, bot creation and login |
| BotMgrProblems.cpp | 258 | quest problem ledger |
| BotMgrInternal.h | 110 | the include list the four parts share (no helper is used by two parts) |

BotAI.cpp was 18285 lines, BotMgr.cpp 4285. `split.py` + `chunker.py` (the i1879a recipe, with the class names, segment table and
file names in a config block) cut each file into top-level units and place a unit in the segment its signature line sits in; a helper
goes to the anonymous namespace of the one part that uses it, to `BotAIInternal.h/.cpp` when two parts use it. A file-scope
entity outside an anonymous namespace (a type or function declared in BotAI.h / BotMgr.h) stays outside it in its home part.
Three helpers (`StandWalkDest`, `EscapeSpotUsable`, `EncounterSpotHazardAhead`) carry a default argument in the header declaration;
`EncounterSpotInHazard`/`SplineLeftYd` keep the forward declaration's text as their header declaration.

## Body equality (`body-equality-*.txt`, `compare.py`, `run-compare.sh`)

Old = bots 217cad1149 (BotAI.cpp and BotMgr.cpp identical to the i1878a base), new = move commit 816443e06d:

- BotAI: 502 top-level units (280 functions, 222 types/constants/usings/templates): 473 identical in exactly one new .cpp, 26 in
  BotAIInternal.h, 3 with the default argument moved; 0 units extra, **0 differences**.
- BotMgr: 126 units: 126 identical in one new .cpp, 0 extra, **0 differences**.
- Tip 86ede2898d (`-tip.txt`): BotAI differs in exactly the three tidy-fix functions (`FaceHoldChaseAway`, `NoteActiveChaseSplit`,
  `BeginFaceHoldStrafe`); BotMgr 0.

## Checks

- `./dev-loop.sh --stack i1878a` (-Werror) green on the move and on the tip; `tests/run-offline-tests.sh` in the slice builder:
  `All tests passed (3517 assertions in 229 test cases)`; `guards.txt`: bot-state-teardown ok (0 failing), bot-conf-keys ok
  (284 conf keys match 268 code literals), `rotation-dsl-tree.py` exit 0.
- Tidy gate `tools/tidy/tidy gate --base 217cad1149 --tip <tip> --repo trinitycore`: the move alone had 3 new findings
  (`tidy-gate-first.txt`: bugprone-unchecked-optional-access at BotAIFacing.cpp 445, 458, 513: `chase->GetRange()` tested and then
  dereferenced through a second call; the analyzer saw the pair only in the smaller file). 86ede2898d binds
  `Optional<ChaseRange> const& chaseRange = chase->GetRange()` once at the three sites; same values. Gate on the tip
  (`tidy-gate.txt`): `21 of 21 TU(s) compared in 110 s: 0 new, 12 existing, 0 suppressed`.

## Regression (`regress.tsv`, `botperf-*.tsv`, `rotation-*.tsv`, `den_runs.py`, `den-runs-i1878a.tsv` with the parties of both arms: base = -, a-k, split = m-x; `den-runs-i1878b.tsv`)

Load on every side: `i1892a/perf-load.stage` (80 questing bots at levels 15-30, one Den party, two idle parties) plus `i1877a/den.stage`
copies, 12 Den parties per side in one worldserver (151 bots online), `Bot.AutoLogin.Min = Max = 0`,
`Bot.Stage.SkipFinderItemLevel = 1`. Slice i1878a ran the base build (staged 15:30 PST, run_id 4) and, after a rebuild, the
split build (staged 15:59, run_id 5, fresh Den copies m-x; the 80 questing bots resumed from the base arm's saved guide state at
boot). Slice i1878b ran the split build on a fresh database (staged 16:31, run_id 2) so a clean-state questing arm exists.
The host ran other slices throughout (load average 40 on 32 cores): a side-by-side bias is not removed, only the same-slice order.

| arm | build | steady window (PST) | turn-ins/h (bots) | Guide.step.stuck/h | parked/h | Den parties finished | pulls median | run s median | deaths / wipes |
|---|---|---|---|---|---|---|---|---|---|
| i1878a run 4 | base 217cad1149 | 15:41-15:56 | 548 (16) | 0 | 4 | 12 of 12 | 30.5 | 1326 | 0 / 0 |
| i1878a run 5 | split 86ede2898d | 16:10:30-16:25:30 | 556 (19), +1.5 % | 4 (1 event) | 4 | 12 of 12 | 30 | 1308 | 0 / 0 |
| i1878b run 2 | split 86ede2898d, fresh database | 16:41:30-16:56:30 | 536 (17), -2.2 % | 0 | 0 | 12 of 12 | 30 | 1310 | 0 / 0 |

The single Guide.step.stuck event of i1878a run 5 (16:11:03, bot Botwarrior, Elwynn Forest guide step 67, `dwell_min 21`) is a bot that
resumed at that step at boot (`cursor.resumed ... step 67` at 15:58:48) with the previous arm's dwell clock (4 more events at
15:59:01, before the window, carry `dwell_min 27-28` on Chromie Time step 2, the base arm's step start); the fresh-database
split arm (i1878b) has 0 in its window. Not claimed as the split's doing: a move cannot change a guide step.

Per-tick sanity (`botperf-*.tsv`, no perf claim): ai_update mean 22.2 us (base), 18.5 (split a), 21.3 (split b); the spread is
the host load.

Rotation leg (`rotation-welch-i1878a.tsv`, `rotation-welch-i1878b.tsv`; 12 runs per side, per run the three kills pooled by
duration, Welch t on per-run dps; cpm = casts per minute):

| spec | cpm base | cpm split a | delta | t | cpm split b | delta | t |
|---|---|---|---|---|---|---|---|
| DeathKnight-Frost | 56.5 | 58.9 | +4.3 % | +1.19 | 55.9 | -1.0 % | -0.21 |
| Druid-Guardian | 78.5 | 78.9 | +0.4 % | +0.16 | 77.8 | -1.0 % | -0.03 |
| Druid-Restoration | 41.4 | 40.9 | -1.0 % | -1.55 | 43.0 | +3.9 % | -0.41 |
| Hunter-BeastMastery | 47.9 | 47.9 | +0.1 % | -1.83 | 47.7 | -0.3 % | -1.64 |
| Mage-Arcane | 43.8 | 42.9 | -2.1 % | -0.25 | 42.2 | -3.8 % | +0.45 |

Every cpm within +-5 %, every |t| < 2 (largest 1.83, Hunter-BeastMastery, in both replicates the same sign: base dps sd is 12 %).
