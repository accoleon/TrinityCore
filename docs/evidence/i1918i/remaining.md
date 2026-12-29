# What is left in BotDungeonMgr after the wake gate, boons, entry quests and pull-chain tables

Rows written by `remaining.py <tree>`: line and length of each function, and its callers by file with the number of calls (outside
BotDungeonMgr's own files only calls written `sBotDungeonMgr->` or `BotDungeonMgr::` count). File names in the second column stand for
`BotDungeonMgr<name>.cpp`. Order of the moves after this one: puller helpers (the committed pack and the route), tank hold spot and sight
pull, guide walk lane, completion lane, then the run itself (`struct Run`, the per-bot tick, entry and membership).

BotDungeonMgr.cpp: 1520
BotDungeonMgrData.cpp: 180
BotDungeonMgrGuideWalk.cpp: 1879
BotDungeonMgrHold.cpp: 499
BotDungeonMgrInternal.cpp: 454
BotDungeonMgrTankSpot.cpp: 858
BotDungeonMgr.h: 668
BotDungeonMgrInternal.h: 207
total 6265

| function | file:line | lines | callers (calls) |
|---|---|---|---|
| `CountFightableAttackers` | BotDungeonMgr:102 | 31 | BotGroupStuckMgr 2 |
| `instance` | BotDungeonMgr:134 | 5 | none |
| `IsRefillState` | BotDungeonMgr:140 | 9 | BotDungeonMgr 2 |
| `IsRunEnding` | BotDungeonMgr:150 | 5 | BotLfgMgrQueue |
| `IsDrivingGroup` | BotDungeonMgr:156 | 4 | BotDungeonMgr 2, BotLfgMgrRuns |
| `HoldsRunOnMap` | BotDungeonMgr:161 | 20 | BotMgrClient |
| `GetRunInstanceId` | BotDungeonMgr:182 | 5 | BotLfgMgr |
| `LatchRunEnd` | BotDungeonMgr:188 | 10 | BotLfgMgrRuns |
| `IsDrivingRun` | BotDungeonMgr:199 | 44 | BotAIParty, BotCombatMetrics 2, BotDungeonMgr 2, BotRotationMgr 2 |
| `ResolvePuller` | BotDungeonMgr:244 | 27 | BotDungeonMgr 3 |
| `GetMarchAnchor` | BotDungeonMgr:272 | 8 | BotAIParty, BotRotationMgrDsl |
| `IsMarchAnchor` | BotDungeonMgr:281 | 4 | BotAIParty 2 |
| `FinishLinkedGuideSteps` | BotDungeonMgr:286 | 21 | BotDungeonMgr 2 |
| `UpdateBot` | BotDungeonMgr:308 | 207 | BotAI 3 |
| `IsRunFinished` | BotDungeonMgr:516 | 4 | BotDungeonMgr |
| `EnterEnding` | BotDungeonMgr:521 | 13 | BotDungeonMgr 4 |
| `UpdateEnding` | BotDungeonMgr:535 | 51 | BotDungeonMgr 2 |
| `UpdateTankless` | BotDungeonMgr:587 | 66 | BotDungeonMgr |
| `MemberStillInRun` | BotDungeonMgr:654 | 31 | BotInstanceController 2 |
| `SyncRun` | BotDungeonMgr:686 | 121 | BotDungeonMgr |
| `UpdatePack` | BotDungeonMgr:808 | 18 | BotDungeonMgr |
| `ScanKillBook` | BotDungeonMgr:827 | 53 | BotDungeonMgr |
| `CreditKillBook` | BotDungeonMgr:881 | 50 | BotDungeonMgr |
| `LootKillBook` | BotDungeonMgr:932 | 74 | BotDungeonMgr |
| `FullClear` | BotDungeonMgr:1007 | 63 | BotDungeonMgr |
| `UpdateCompletion` | BotDungeonMgr:1071 | 90 | BotDungeonMgr |
| `EmitRunLeave` | BotDungeonMgr:1162 | 5 | BotInstanceController |
| `EndedReason` | BotDungeonMgr:1168 | 5 | BotDungeonMgr 3, BotInstanceController 3 |
| `WriteRunEnd` | BotDungeonMgr:1174 | 18 | BotDungeonMgr 3, BotInstanceController, BotPrepOrdersHold, BotRecoveryOrders |
| `StopBot` | BotDungeonMgr:1193 | 6 | BotMgr |
| `CountBotState` | BotDungeonMgr:1200 | 28 | BotMgr |
| `SetGatherMax` | BotDungeonMgr:1229 | 15 | BotCommandsGroup |
| `SetCarry` | BotDungeonMgr:1245 | 18 | BotCommandsGroup |
| `GetRuns` | BotDungeonMgr:1264 | 70 | BotCommandsGroup, BotGroupStuckMgr |
| `StartWalkIn` | BotDungeonMgr:1345 | 69 | BotStageMgr |
| `UpdateWalkIn` | BotDungeonMgr:1415 | 106 | BotAI |
| `EventSummoned` | Data:21 | 7 | BotDungeonMgr, BotDungeonMgrData |
| `EventSummonedText` | Data:29 | 16 | BotDungeonMgr 3, BotDungeonMgrData |
| `LoadEventSummoned` | Data:46 | 31 | BotMgr |
| `LoadRoutes` | Data:78 | 34 | BotCommandsNav, BotMgr |
| `LoadCorridors` | Data:113 | 41 | BotCommandsNav, BotMgr |
| `CorridorOf` | Data:155 | 6 | BotRouteView |
| `RoutePullSpawnsOfBoss` | Data:162 | 12 | BotStageMgr 2 |
| `RouteOf` | Data:175 | 6 | BotPullerOrdersRoute, BotStageMgr |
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
| `PartyFightingPack` | Hold:53 | 23 | BotPullerOrders |
| `NearestAlivePackMember` | Hold:77 | 24 | BotPullerOrders 4 |
| `PickHoldSpot` | Hold:102 | 192 | BotPullerOrders |
| `NoteAdds` | Hold:295 | 45 | BotPullerOrders |
| `HoldAnchor` | Hold:341 | 23 | BotBoonOrders, BotGateOrders 2, BotKeystoneOrders 2, BotPrepOrders 4, BotPrepOrdersHold 4, BotPrepOrdersPrePull 5, BotPullerOrders 14 |
| `Announce` | Hold:365 | 5 | BotPrepOrders 4, BotPrepOrdersPrePull, BotPullerOrders, BotRecoveryOrders 2 |
| `LogEntryPocket` | Hold:371 | 41 | BotDungeonMgr |
| `TankMoveAllowed` | Hold:413 | 13 | BotAIMeleeGate |
| `FollowNextTarget` | Hold:427 | 12 | BotAIFollow |
| `OpenOn` | Hold:440 | 60 | BotPrepOrdersPrePull, BotPullApproachOrders, BotPullerOrders 3 |
| `TankHoldsSpot` | TankSpot:129 | 15 | BotAIMeleeGate, BotDungeonMgrHold |
| `TankHoldsSpotLocked` | TankSpot:145 | 329 | BotDungeonMgrTankSpot |
| `MeleePointsRefused` | TankSpot:475 | 31 | BotDungeonMgrTankSpot |
| `PickSightPoint` | TankSpot:507 | 101 | BotDungeonMgrTankSpot |
| `TankSightPull` | TankSpot:609 | 177 | BotDungeonMgrTankSpot |
| `SightPullSpot` | TankSpot:787 | 72 | BotAIMeleeGate |
