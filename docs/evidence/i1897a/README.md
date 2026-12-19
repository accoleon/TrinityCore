# Item 1897: BotDungeonMgr structure after the split (slice i1897a)

Base `bots` b03bbacb55. Branch `slice/i1897a`, one commit per step:

1. a214694019 - `Run` grouped into per-subsystem sub-structs.
2. d7744d3a5a - `UpdatePuller` split into its phases.
3. 01c2e43d15 - the pack and patrol geometry extracted to `BotDungeonPackMath.h/.cpp` with Catch2 tests.

## 1. Run sub-struct map

`Run` (BotDungeonMgr.h) keeps the run-wide members the split files share: `Group`, `MapId`, `DungeonId`,
`InstanceId`, `Tank`, `Pack`, `PackAlive`, `Trail`, `Pulls`, `Kills`, `Deaths`, `Alive`, `Entry`, `StartedMs`,
`Wipe`, `EntranceMap/X/Y/Z`, `Ending`, `Guided`, `Guide` (33 member lines, was 663 lines of members). The rest moves,
with its nested types, into one sub-struct per owning file:

| member (type) | owning file | members | first members |
|---|---|---|---|
| `KillBook` (KillBookState) | BotDungeonMgr.cpp | 7 | BookEntry, Book, BookCounted, Lootable, ... |
| `Pull` (PullState) | BotDungeonMgrPuller.cpp | 25 | PackClearedLogged, PackClearedMs, PackStartedMs, PackIdleMs, ... |
| `Pick` (PickState) | BotDungeonMgrPackPicker.cpp | 23 | PullRefused, PatrolFirstRefused, PatrolWaitRoamer, PatrolWaitSinceMs, ... |
| `Chain` (ChainState) | BotDungeonMgrPullChain.cpp | 16 | ChainId, ChainGathering, ChainStartMs, ChainStopX, ... |
| `Spot` (SpotState) | BotDungeonMgrTankSpot.cpp | 28 | HoldSpotSet, HoldX, HoldY, HoldZ, ... |
| `Gates` (GateState) | BotDungeonMgrMoveGate.cpp | 23 | PetRefusedBy, MoveRefusedLogMs, MoveRefusedBy, OpenRefusedBy, ... |
| `Nav` (NavState) | BotDungeonMgrNavLink.cpp | 2 | TankUseLinkId, TankUseLinkMs |
| `Gather` (GatherState) | BotDungeonMgrHold.cpp | 25 | RecoveringSinceMs, Gathered, CohesionLogMs, WaitLogMs, ... |
| `Prep` (PrepState) | BotDungeonMgrPrep.cpp | 30 | EntryQuestWalks, EntryQuestDone, EntryQuestHoldSinceMs, EntryQuestTimedOut, ... |
| `WipeWatch` (WipeState) | BotDungeonMgrWipe.cpp | 9 | MembersOnMap, DeadOnMap, DeathTimes, WipeSinceMs, ... |
| `Shelter` (ShelterState) | BotDungeonMgrShelter.cpp | 15 | ShelterMember, ShelterActive, ShelterSeek, ShelterSeekCycle, ... |
| `End` (EndState) | BotDungeonMgr.cpp | 11 | EndedBy, BossDone, BossTotal, EndWritten, ... |
| `Walk` (WalkState) | BotDungeonMgrGuideWalk.cpp | 28 | DriveAnchorLogged, GuidePathKeptLogged, GuideResolved, GuideOrder, ... |
| `Route` (RouteState) | BotDungeonMgrGuideWalk.cpp | 14 | RouteOrder, RouteKey, RouteKeyIsRow, RouteKeySet, ... |

`restructure.py` did the move: it cuts the `Run` body into declarations with their leading comments, places each in
its group in source order, and rewrites `.X`/`->X` to `.<member>.X` and `Run::T` to `Run::<Type>::T` in the
BotDungeonMgr*.cpp/.h files; the one access outside them (BotInstanceController.cpp `run.EndedBy`) was found by the
compiler. Default initializers, `mutable` and the `// bot-state: owner Run` tags move with their declarations. The
comments that described members now in different groups were split (the entry settle, `DriveAnchorLogged`,
`PullSkip`, the compiled-guide section). No expression changed otherwise.

## 2. UpdatePuller phases

`UpdatePuller` (BotDungeonMgrPuller.cpp, was one 1037-line function) calls, in the old order:

| phase | lines | old statements | ends the tick |
|---|---|---|---|
| `PullerPrelude` | 116 | chain end, dead / wiped puller, `pull.engaged` rows, boss-pull trash row, next boss, trail | false: `UpdatePuller` returns false |
| `PullerFightPack` | 263 | the `!run.Pack.empty()` block: unreachable give-up, chain gather, close-in watchdog, re-open | always (its own return value) |
| `PullerPrePickHolds` | 57 | conjure, entry quests, healers' ready, shelter, walk-in pre-pull | true: returns false |
| `PullerPick` | 139 | PackLinked reset, density, engaged pick and hold, guided walk, proximity, route fallback, held row | a value: returns it |
| `PullerGuideWalk` | 246 | the guided `for` loop over the current step (clocks, skips, party hold, walk clear, boss room, walk, guide target) | a value: returns it |
| `PullerCommit` | 192 | party hold, shelter and patrol gates, pre-pull, pack commit, pull row, hold spot, ranged pull, open | always |
| `EmitPullHeld`, `BossRoomHolds` | 20, 26 | the two lambdas, now members taking the density | - |

`PullPick` holds the pick's former locals (`Density`, `Target`, `Pack`, `Picker`); each phase binds them to the old
names by reference, so the statement text is unchanged. A line-multiset diff of the file against the base (every
non-blank line, whitespace stripped) differs only in the new signatures and calls, the reference bindings, the two
former lambdas' call arguments and the pre-pick holds' stops (`return false` -> `return true`, 5 lines).
`walkClearRange` and `pullRange` are read where they are used (pure `sBotConfig` reads).

## 3. BotDungeonPackMath

`src/server/game/Bots/BotDungeonPackMath.h/.cpp` (namespace `BotDungeonPackMath`), same expressions in the same order:

| function | from | callers |
|---|---|---|
| `NearestOnSegment2D` | `RoamThreatOf` segment scan | BotDungeonMgrInternal.cpp |
| `SegmentDistance2D` | `PatrolCourseOf` `segDist` lambda | `CourseStartDirection` |
| `InRadius2D` | the `dx*dx + dy*dy <= RadiusSq` cluster checks | 4 checks in BotDungeonMgrPackPicker.cpp (the density gate's `AroundCheck` among them), `ScanKillBook`, and the boss-room `RoomCheck` (with its height band) |
| `RoamSpot`, `RoamSpotMargin` | BotDungeonMgrInternal.h/.cpp (margin and height now parameters; the Internal wrapper passes `BOT_DUNGEON_CLEAR_SPOT_MARGIN/HEIGHT`) | `PatrolCourseOf`, the patrol gate |
| `NearestNode2D`, `CourseStartDirection`, `CourseStep`, `CourseReturnMs` | `PatrolCourseOf` (nearest node, direction, `step` lambda, the return walk) | `PatrolCourseOf` |
| `PullGateBeforeNearby` | `PullDensity::Refusal`'s health / engaged / off checks | `PullDensity::Refusal` |

Tests: `tests/game/BotDungeonPackMath.cpp`, 8 test cases tagged `[botdungeonpackmath]` (segment clamping and
zero-length segments, the radius edge, spot margins with the height band, loop and back-and-forth steps, start
direction, return times with node delays and the two-lap give-up, the gate order).

## Checks

- -Werror build (`WITH_WARNINGS_AS_ERRORS=1`, `./dev-loop.sh --stack i1897a`): clean at each of the three commits;
  `running revision ok: i1897a runs 01c2e43d1548 (its tree HEAD)`.
- `bot-state-teardown.py --ref slice/i1897a`: `PASS trinitycore slice/i1897a: 0 finding(s)` / `ok (0 failing)`.
- `bot-conf-keys.py --ref slice/i1897a`: `ok 284 conf keys match 268 code literals (+ runtime-built keys)`.
- `tools/tidy/tidy gate --base b03bbacb55 --tip 01c2e43d15 --repo trinitycore`: `30 of 30 TU(s) compared in 208 s: 0 new,
  20 existing, 0 suppressed` (the changed .cpp files plus 15 of the 53 includers of the changed headers, `--max-tus 30`).
- `docker exec -u 1000 wow-i1897a-builder bash /src/tests/run-offline-tests.sh /build/offline-tests`: `All tests passed
  (3568 assertions in 237 test cases)`; `tests "[botdungeonpackmath]"`: `All tests passed (51 assertions in 8 test cases)`.

## Regression (one slice, base build then changed build)

Load per arm, in one worldserver: ten concurrent Den of Nalorakk finder parties (`den10-base.stage` /
`den10-after.stage` from `make_den_stage.py` over `i1877a/den.stage`, suffixes a* / b*) and the two raid finder
groups of `i1869/raids-3470-3421.stage` (after arm `--suffix b`). Slice bots.conf `Bot.AutoLogin.Min = Max = 0`,
`Bot.Stage.SkipFinderItemLevel = 1`, `Bot.Perf.Enable = 1`. Base arm (b03bbacb55, run_id 3) staged 15:56 PST; the
changed arm (01c2e43d15, run_id 4) after the deploy restart, staged 16:21 PST. The arms run one after the other
because they are two builds of one slice.

| metric | base | changed | delta |
|---|---|---|---|
| Den runs finished 3/3 | 10/10 | 10/10 | |
| deaths / wipes | 0 / 0 | 0 / 0 | |
| pulls per run, mean (median, worst) | 31.2 (31, 35) | 30.7 (30.5, 33) | -1.6 % |
| run seconds, mean (median, worst) | 1306.2 (1298.5, 1392) | 1303.5 (1301, 1362) | -0.2 % |
| raid kills | Nek'zali 138.1 s, Twin Fangs 159.4 s, 223.9 s | Nek'zali 140.5 s, Twin Fangs 173.4 s, 191.6 s | 3 = 3 |
| dungeon_update_bot mean us (calls) | 13.836 (9 779 907) | 12.483 (10 065 377) | -9.8 % |
| ai_update mean us | 36.461 | 33.921 | -7.0 % (drift control) |

Per-party rows: `den-runs-base.tsv`, `den-runs-after.tsv`; timers: `arm-base.tsv`, `arm-after.tsv` (every dungeon_*
timer, whole arm up to its last run end). The refactor claims no speed-up: ai_update moved the same way, so the
dungeon_update_bot difference is within the arms' drift.

Acceptance: every Den party finished 3/3 with no wipe on both builds, raid kills equal, pulls and run seconds within
+-10 %, dungeon_update_bot mean not worse than +5 %: pass.

## Round 2: re-applied on `bots` 183ee96b7d4 (item 1640's leader chat, item 1878's BotAI split)

The first round is `hold/i1897a-r1` (abf6b5e943). The three steps are re-applied one commit each: `restructure.py` (member map
extended with item 1640's `Run::HealerAnnouncedPull` and `Run::HealerAnnounceEnded`, both in `PrepState`, the healer hold's
owner), the old step-2 `UpdatePuller` split with item 1640's `Announce` call in `PullerCommit`, and the `BotDungeonPackMath`
cherry-pick (clean). `BotInstanceController.cpp` keeps `run.End.EndedBy`.

Item 1640 survival: 51 lines of `aec3c17e6a4` in BotDungeonMgr.h/Hold/Prep/Puller/Wipe.cpp; 40 are in the tip unchanged, 11 differ by the
sub-struct path or the indent only (`run.HealerAnnouncedPull` -> `run.Prep.HealerAnnouncedPull` x7, the same two members' declarations and
comment in `PrepState`, `run.PrePullDone` -> `run.Prep.PrePullDone`); none is missing.

Checks: -Werror build green; bot-state-teardown 0 findings; bot-conf-keys ok; tidy gate `0 new, 16 existing` (`tidy-gate-round2.log`);
offline tests `All tests passed (3588 assertions in 240 test cases)`, `[botdungeonpackmath]` 51 assertions in 8 cases.

Regression (`den10-after.stage`, ten concurrent Den parties, run_id 6, `den-runs-round2.tsv`): 10/10 finished 3/3, 0 deaths, 0 wipes;
pulls mean 30.7 (median 30.5, worst 33) against 31.2 (-1.6 %); run seconds mean 1302.2 (median 1304, worst 1346) against 1306 (-0.3 %).
The run has no human in a party, and the leader's notices wait for one (`Group.controller.chat` rows 0, as in `docs/evidence/i1640a`
without a human); the announce sites ran (307 `pull pulling` rows, 60 `prepull` rows, the `Announce` calls sit on them).
