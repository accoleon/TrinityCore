# What is left in BotDungeonMgr after the puller helpers, the route tables, the tank hold spot and the sight pull

Rows written by `docs/evidence/i1918i/remaining.py <tree>`: line and length of each function, and its callers by file with the number of
calls (outside BotDungeonMgr's own files only calls written `sBotDungeonMgr->` or `BotDungeonMgr::` count). File names in the second
column stand for `BotDungeonMgr<name>.cpp`. Order of the moves after this one: guide walk lane, completion lane, then the run itself
(`struct Run`, the per-bot tick, entry and membership; `LogEntryPocket` goes with it).

BotDungeonMgr.cpp: 1484
BotDungeonMgrData.cpp: 76
BotDungeonMgrGuideWalk.cpp: 1879
BotDungeonMgrInternal.cpp: 454
BotDungeonMgr.h: 557
BotDungeonMgrInternal.h: 207
total 4657

| function | file:line | lines | callers (calls) |
|---|---|---|---|
| `instance` | BotDungeonMgr:110 | 5 | none |
| `IsRefillState` | BotDungeonMgr:116 | 9 | BotDungeonMgr 2 |
| `IsRunEnding` | BotDungeonMgr:126 | 5 | BotLfgMgrQueue |
| `IsDrivingGroup` | BotDungeonMgr:132 | 4 | BotDungeonMgr 2, BotLfgMgrRuns |
| `HoldsRunOnMap` | BotDungeonMgr:137 | 20 | BotMgrClient |
| `GetRunInstanceId` | BotDungeonMgr:158 | 5 | BotLfgMgr |
| `LatchRunEnd` | BotDungeonMgr:164 | 10 | BotLfgMgrRuns |
| `IsDrivingRun` | BotDungeonMgr:175 | 44 | BotAIParty, BotCombatMetrics 2, BotDungeonMgr 2, BotRotationMgr 2 |
| `ResolvePuller` | BotDungeonMgr:220 | 27 | BotDungeonMgr 3 |
| `GetMarchAnchor` | BotDungeonMgr:248 | 8 | BotAIParty, BotRotationMgrDsl |
| `IsMarchAnchor` | BotDungeonMgr:257 | 4 | BotAIParty 2 |
| `FinishLinkedGuideSteps` | BotDungeonMgr:262 | 21 | BotDungeonMgr 2 |
| `UpdateBot` | BotDungeonMgr:284 | 207 | BotAI 3 |
| `IsRunFinished` | BotDungeonMgr:492 | 4 | BotDungeonMgr |
| `EnterEnding` | BotDungeonMgr:497 | 13 | BotDungeonMgr 4 |
| `UpdateEnding` | BotDungeonMgr:511 | 51 | BotDungeonMgr 2 |
| `UpdateTankless` | BotDungeonMgr:563 | 66 | BotDungeonMgr |
| `MemberStillInRun` | BotDungeonMgr:630 | 31 | BotInstanceController 2 |
| `SyncRun` | BotDungeonMgr:662 | 121 | BotDungeonMgr |
| `LogEntryPocket` | BotDungeonMgr:784 | 41 | BotDungeonMgr |
| `ScanKillBook` | BotDungeonMgr:826 | 53 | BotPullerOrders |
| `CreditKillBook` | BotDungeonMgr:880 | 50 | BotPullerOrders |
| `LootKillBook` | BotDungeonMgr:931 | 74 | BotPullerOrders |
| `FullClear` | BotDungeonMgr:1006 | 63 | BotDungeonMgr |
| `UpdateCompletion` | BotDungeonMgr:1070 | 90 | BotDungeonMgr |
| `EmitRunLeave` | BotDungeonMgr:1161 | 5 | BotInstanceController |
| `EndedReason` | BotDungeonMgr:1167 | 5 | BotDungeonMgr 3, BotInstanceController 3 |
| `WriteRunEnd` | BotDungeonMgr:1173 | 18 | BotDungeonMgr 3, BotInstanceController, BotPrepOrdersHold, BotRecoveryOrders |
| `StopBot` | BotDungeonMgr:1192 | 6 | BotMgr |
| `CountBotState` | BotDungeonMgr:1199 | 28 | BotMgr |
| `GetRuns` | BotDungeonMgr:1228 | 70 | BotCommandsGroup, BotGroupStuckMgr |
| `StartWalkIn` | BotDungeonMgr:1309 | 69 | BotStageMgr |
| `UpdateWalkIn` | BotDungeonMgr:1379 | 106 | BotAI |
| `EventSummoned` | Data:21 | 7 | BotDungeonMgr, BotDungeonMgrData |
| `EventSummonedText` | Data:29 | 16 | BotDungeonMgr 3, BotDungeonMgrData |
| `LoadEventSummoned` | Data:46 | 31 | BotMgr |
| `BuildMapSpawnIndex` | GuideWalk:210 | 4 | none |
| `ResolveGuide` | GuideWalk:215 | 68 | BotDungeonMgr |
| `SeedGuideFromBosses` | GuideWalk:284 | 73 | BotDungeonMgr |
| `SetStagedGuideStart` | GuideWalk:358 | 6 | BotStageMgr 3 |
| `ApplyStagedGuideStart` | GuideWalk:365 | 48 | BotDungeonMgr |
| `CurrentGuideStep` | GuideWalk:414 | 36 | BotBoonOrders, BotCrossOrders, BotDungeonMgr 2, BotDungeonMgrGuideWalk 6, BotGateOrders, BotPassageOrders, BotPrepOrders, BotPrepOrdersPrePull, BotPullerOrders 3, BotPullerOrdersRoute |
| `GuideLinkedEncounter` | GuideWalk:451 | 54 | BotDungeonMgrGuideWalk 2, BotPullerOrdersPick |
| `GuideOrderEncounterLocked` | GuideWalk:506 | 30 | BotDungeonMgrGuideWalk |
| `GuideStepDone` | GuideWalk:537 | 45 | BotDungeonMgr, BotDungeonMgrGuideWalk |
| `AdvanceGuide` | GuideWalk:583 | 42 | BotDungeonMgr, BotDungeonMgrGuideWalk 4 |
| `ReturnToGuideOrder` | GuideWalk:626 | 10 | BotGateOrders |
| `LogSkippedGuideRow` | GuideWalk:637 | 14 | BotDungeonMgrGuideWalk 2 |
| `GuideStepInsideInstance` | GuideWalk:652 | 37 | BotDungeonMgrGuideWalk |
| `LogOutOfInstanceGuideRow` | GuideWalk:690 | 6 | BotDungeonMgrGuideWalk |
| `GuideStepZ` | GuideWalk:697 | 86 | BotCrossOrders, BotDungeonMgrGuideWalk 8, BotForcesOrders, BotPassageOrders |
| `GuideWalkTarget` | GuideWalk:784 | 10 | BotCrossOrders, BotDungeonMgrGuideWalk 2, BotPullerOrders |
| `GuidePathRow` | GuideWalk:795 | 18 | BotDungeonMgrGuideWalk 5 |
| `AdvanceGuidePath` | GuideWalk:814 | 151 | BotDungeonMgrGuideWalk |
| `WaypointWalkClearTrash` | GuideWalk:966 | 40 | BotDungeonMgrGuideWalk |
| `GuideStepAhead` | GuideWalk:1007 | 17 | BotPullerOrders |
| `SpawnAnchoredStep` | GuideWalk:1025 | 125 | BotCrossOrders, BotPullerOrders |
| `WalkToGuideStep` | GuideWalk:1151 | 109 | BotPullerOrders |
| `RouteFallbackEnabled` | GuideWalk:1261 | 4 | BotPullerOrders |
| `RouteRowOutsideWing` | GuideWalk:1266 | 25 | BotDungeonMgrGuideWalk |
| `RouteRowDone` | GuideWalk:1292 | 11 | BotDungeonMgrGuideWalk 3 |
| `AdvanceRoute` | GuideWalk:1304 | 332 | BotPullerOrders |
| `GuideChat` | GuideWalk:1637 | 18 | BotDungeonMgrGuideWalk 2 |
| `AnnounceGuideStep` | GuideWalk:1656 | 70 | BotDungeonMgrGuideWalk |
| `KeepGuideClocks` | GuideWalk:1730 | 7 | BotKeystoneOrders 2, BotPrepOrders 5, BotPrepOrdersPrePull 4 |
| `NextBossOf` | GuideWalk:1738 | 10 | BotRotationMgrDslGates |
| `OpenGuideStep` | GuideWalk:1749 | 131 | BotPullerOrders |

## Notes for the next run

- The staged window (`rows.txt`) has no `Group.pull.sight_pull` row: `TankSightPull` and `SightPullSpot` were not exercised. Neither were
  `SetGatherMax`, `SetCarry`, `CountFightableAttackers` with a stuck party, or `Announce` with a human in the group.
- The comment inside `CountFightableAttackers` (BotGroupStuckMgr.cpp) moved with the body; its words "stays file-local" and
  "exposed for the group stuck watchdog" describe the old place.
- Unit tests: the compile container has no network, so Catch2 v3.15.2 is cloned on the host and given with
  `-DFETCHCONTENT_SOURCE_DIR_CATCH2=<dir>` beside `-DCMAKE_PROJECT_INCLUDE=/src/docs/evidence/i1918j/run-tests.cmake`.
