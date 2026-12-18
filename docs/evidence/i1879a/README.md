# Item 1879: BotDungeonMgr.cpp split (slice i1879a)

Base `bots` 7fd6b89252. Branch `slice/i1879a`. Commits: 1218d715fc (the move), 9be0ec8a15 (comment cuts), then this
evidence. No function body, type or constant text changed in the move.

## Files (`file-table.txt`)

BotDungeonMgr.cpp 1359 (instance, UpdateBot, ending, SyncRun, kill book, completion, status/stop), Prep 888 (conjure,
healer ready, pre-pull, entry quests), Data 325 (loaders), NavLink 1217 (nav chain, crossing, stall probe), Puller 1087
(UpdatePuller), Wipe 443, PackPicker 2026 (pull density, PickNextPack, patrols, ranged pull, boss-room trash, guide
target), GuideWalk 1635 (guide steps, path, route, announce), MoveGate 1086 (guide gates, movement/area/open allowed),
TankSpot 826 (tank hold spot, sight pull), Hold 1406 (party gather and hold, human leash, cohesion), Shelter 534,
PullChain 364, Internal.cpp 411 (definitions of the helpers more than one file uses), Internal.h 260 (types, constants,
templates and declarations in `namespace BotDungeonDetail`, with `using namespace BotDungeonDetail`). No CMake edit: the
Bots sources are globbed.

`split.py` (+ `chunker.py`) performed the move: it cuts the file into top-level units (member function, helper, type,
constant), places a unit by the segment its signature line sits in, and puts a helper in the anonymous namespace of the one
file that uses it, or into `BotDungeonMgrInternal.h/.cpp` when two files (or a header declaration) need it. Three helpers
(`RunRow`, `RunBlockRow`, `RoamThreatOf`) move their default arguments from the definition to the header declaration;
that is the only text change to a definition. The forward declaration of `MemberRole` is replaced by the header declaration.

## Body equality (`compare.py`, `run-compare.sh`, `body-equality.txt`)

`run-compare.sh` (old = 7fd6b89252, new = 1218d715fc): 426 units of the old file (179 BotDungeonMgr member functions, 46
helper functions, 201 types/constants/usings/templates), 398 byte-identical in exactly one new .cpp, 25 in the header, 3
with the default argument moved; 0 units extra, 0 differences. Against the comment-cut tip `run-compare.sh 7fd6b89252 HEAD`
differs in exactly the 7 units whose comments were cut; the diff of that commit holds only `//` lines.

## Comment cuts (9be0ec8a15)

The comment-marker scan (item/run/patch/slice numbers, dates) finds none in the file; the cuts remove incident stories:
PackPicker `BOT_DUNGEON_MAX_PACK` (Stockade pass-over count, 951 s), PackPicker `BOT_DUNGEON_PULL_MAX_NEARBY` (pass-over
histogram), Hold `BOT_DUNGEON_RECOVERY_HOLD_MS` (43 deaths in 14 minutes), NavLink approach release (a staged round), NavLink
mouth spread (244 of 316 stacks), NavLink use-link hold (staged round 2, instance 2), Puller announce-before-done
(observed live), BotDungeonMgr.cpp completion (the layer "used to" stand down). Each now states the rationale.

## Regression (perf-load.stage, 96 bots; base and after staged at the same moment, steady window 15 min)

| pair | side | slice | turn-ins/h | Guide.step.stuck/h | parked/h | Den run (3051) | dungeon_update_bot mean us | ai_update mean us |
|---|---|---|---|---|---|---|---|---|
| 1 | base | i1879b | 596 | 0 | 0 | finished 3/3, 32 pulls, 0 deaths, 0 wipes, 1346 s | 0.97 | 15.17 |
| 1 | after | i1879a | 576 (-3.4 %) | 0 | 0 | finished 3/3, 31 pulls, 0 deaths, 0 wipes, 1354 s | 0.98 | 15.40 |
| 2 | base | i1879c | 520 | 0 | 0 | finished 3/3, 35 pulls, 0 deaths, 0 wipes, 1354 s | 1.13 | 15.78 |
| 2 | after | i1879d | 572 (+10.0 %) | 0 | 8 | finished 3/3, 31 pulls, 0 deaths, 0 wipes, 1336 s | 1.12 | 16.35 |

Pooled: 1116 -> 1148 turn-ins/h (+2.9 %); stuck 0 on every slice. Pair 2's after side is the comment-cut tip (a clean
-Werror build); questing turn-ins vary +-10-20 % between slices of one side on this load (a different bot passes a chain each run).
dungeon_update_bot mean is unchanged (0.97 -> 0.98, 1.13 -> 1.12 us): a sanity check, no perf claim.
Files: `regress-i1879{a,b,c,d}.tsv`, `botperf-i1879{a,b,c,d}.tsv`.

## Guards

`bot-state-teardown.py --ref slice/i1879a`: ok (0 failing). `bot-conf-keys.py --ref slice/i1879a`: ok (283 conf keys match 267
code literals). Code-comment markers scan of BotDungeonMgr*.cpp/.h: 0 hits.

## Round 2: clang-tidy gate (15 findings)

Rebased onto bots 8d48ae7a80; one commit on top. Gate: `tools/tidy/tidy gate --base 8d48ae7a80 --tip <tip> --repo trinitycore`.

| site (pre-rebase tip lines) | check | decision | why |
|---|---|---|---|
| GuideWalk GuideWalkTarget ~749; SpawnAnchoredStep ~946, 950, 992, 1032 | bugprone-return-const-ref-from-parameter | the functions return `*original`, a pointer taken from the parameter at entry; rvalue overloads of both are `= delete` in BotDungeonMgr.h | BotDungeonMgrPuller.cpp compares `&GuideWalkTarget(...) == &walkStep`, so a by-value return would change behavior; every caller passes an lvalue (`*step`, a returned reference), so no temporary can bind and the deleted overloads state that |
| BotDungeonMgr.cpp 123 (CountFightableAttackers), 920 (BookScanCheck) | clang-analyzer-core.CallAndMessage | `!creature \|\|` before `IsFightableHostile` | IsFightableHostile returns false for null, but its body is now in BotDungeonMgrInternal.cpp, so the analyzer cannot see it; same outcome (skip / false) |
| Hold.cpp 357 (ClearOfUnengaged Check), 1335 | same | `creature &&` / `!creature \|\|` | same |
| MoveGate.cpp 930 | same | `creature &&` | same |
| PackPicker.cpp 402, 480, 1078, 1417 | same | `!creature \|\|` / `creature &&` | same |
| Internal.cpp 336 (PatrolCourseOf) | clang-analyzer-core.DivideZero | `if (count < 2) return false;` after `count = nodes.size()` | the function already returned false for `Nodes.size() < 2`, but the analyzer lost it through the `nodes` reference; the new check never fires |

No real reachable null or zero was found; all 15 are visibility fixes with the same behavior.
Den run on the fixed build (029603e582): encounters 4-6 (Hoardmonger 30 s, Sentinel of Winter 18 s, Nalorakk 32.6 s), 3/3 kills, 0 deaths, no wipe.
