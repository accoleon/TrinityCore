# What is left in BotDungeonMgr after the guide walk, the completion and the ending phase

Rows written by `docs/evidence/i1918k/remaining.py <tree>` (file names in the second column stand for `BotDungeonMgr<name>.cpp`).
Next: the run itself into `BotInstanceController` (`struct Run`'s per-bot tick `UpdateBot`, `SyncRun`, `UpdateTankless`,
`MemberStillInRun`, `ResolvePuller`, `LogEntryPocket`, the `Is*`/`Holds*`/`Get*` questions, `LatchRunEnd`, `GetRuns`, `StopBot`,
`CountBotState`, the walk-in) and `BotDungeonMgrInternal.{h,cpp}`; then `BotDungeonMgr` is deleted.

BotDungeonMgr.cpp: 992
BotDungeonMgrInternal.cpp: 464
BotDungeonMgr.h: 251
BotDungeonMgrInternal.h: 213
total 1920

| function | file:line | lines | callers (calls) |
|---|---|---|---|
| `instance` | BotDungeonMgr:80 | 5 | none |
| `IsRefillState` | BotDungeonMgr:86 | 9 | BotDungeonMgr 2 |
| `IsRunEnding` | BotDungeonMgr:96 | 5 | BotLfgMgrQueue |
| `IsDrivingGroup` | BotDungeonMgr:102 | 4 | BotDungeonMgr 2, BotLfgMgrRuns |
| `HoldsRunOnMap` | BotDungeonMgr:107 | 20 | BotMgrClient |
| `GetRunInstanceId` | BotDungeonMgr:128 | 5 | BotLfgMgr |
| `LatchRunEnd` | BotDungeonMgr:134 | 10 | BotLfgMgrRuns |
| `IsDrivingRun` | BotDungeonMgr:145 | 44 | BotAIParty, BotCombatMetrics 2, BotDungeonMgr 2, BotRotationMgr 2 |
| `ResolvePuller` | BotDungeonMgr:190 | 27 | BotDungeonMgr 3 |
| `GetMarchAnchor` | BotDungeonMgr:218 | 8 | BotAIParty, BotRotationMgrDsl |
| `IsMarchAnchor` | BotDungeonMgr:227 | 4 | BotAIParty 2 |
| `UpdateBot` | BotDungeonMgr:232 | 207 | BotAI 3 |
| `UpdateTankless` | BotDungeonMgr:440 | 66 | BotDungeonMgr |
| `MemberStillInRun` | BotDungeonMgr:507 | 31 | BotInstanceController 2 |
| `SyncRun` | BotDungeonMgr:539 | 121 | BotDungeonMgr |
| `LogEntryPocket` | BotDungeonMgr:661 | 41 | BotDungeonMgr |
| `StopBot` | BotDungeonMgr:703 | 6 | BotMgr |
| `CountBotState` | BotDungeonMgr:710 | 25 | BotMgr |
| `GetRuns` | BotDungeonMgr:736 | 70 | BotCommandsGroup, BotGroupStuckMgr |
| `StartWalkIn` | BotDungeonMgr:817 | 69 | BotStageMgr |
| `UpdateWalkIn` | BotDungeonMgr:887 | 106 | BotAI |

## Notes for the next run

- `sql/updates/world/bots/bots_2_data_instance_event_summoned.sql` (lines 3, 44, 45) still names `BotDungeonMgr::FullClear` and
  `BotDungeonMgr::LoadEventSummoned` in its comments; they are `BotCompletionOrders`' now.
- `GroupHasRealPlayer` is in `BotDungeonMgrInternal`, read by `BotDungeonMgr` and `BotCompletionOrders`.
- Comments that moved verbatim still say "this manager".
- The staged window (`rows.txt`) did not exercise: `Guide.step.anchored`; `Guide.step.done by=encounter` (an order linked to a
  boss by name, so `FinishLinkedGuideSteps` wrote nothing); `Guide.step.failed` other than `quest_row`; `Group.lead.path_kept`;
  `guide_end`; `guide_return`; the instance-route fallback (`advancing`, `route_row_done`, `anchor_gave_up`);
  `finder_complete`; a run with a real player.
- Unit tests: the compile container has no network, so Catch2 v3.15.2 is cloned into the slice (`stacks/active/<slice>/catch2`)
  and the build runs with `TRINITY_BUILD_TESTING=1` and
  `TRINITY_EXTRA_CMAKE_ARGS="-DCMAKE_PROJECT_INCLUDE=/src/docs/evidence/i1918k/run-tests.cmake -DFETCHCONTENT_SOURCE_DIR_CATCH2=<dir>"`;
  the same environment on `./stack.sh up` and `./dev-loop.sh` keeps one build.
