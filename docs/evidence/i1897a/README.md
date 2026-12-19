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
| `InRadius2D` | the `dx*dx + dy*dy <= RadiusSq` cluster checks | 5 checks in PackPicker and the kill book scan, `PickBossRoomTrash`'s room check |
| `RoamSpot`, `RoamSpotMargin` | BotDungeonMgrInternal.h/.cpp (margin and height now parameters; the Internal wrapper passes `BOT_DUNGEON_CLEAR_SPOT_MARGIN/HEIGHT`) | `PatrolCourseOf`, the patrol gate |
| `NearestNode2D`, `CourseStartDirection`, `CourseStep`, `CourseReturnMs` | `PatrolCourseOf` (nearest node, direction, `step` lambda, the return walk) | `PatrolCourseOf` |
| `PullGateBeforeNearby` | `PullDensity::Refusal`'s health / engaged / off checks | `PullDensity::Refusal` |

Tests: `tests/game/BotDungeonPackMath.cpp`, 8 test cases tagged `[botdungeonpackmath]` (segment clamping and
zero-length segments, the radius edge, spot margins with the height band, loop and back-and-forth steps, start
direction, return times with node delays and the two-lap give-up, the gate order).
