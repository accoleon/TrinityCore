# What is left in BotDungeonMgr after the pull chain (item 1918)

At `slice/i1918g`: 7790 lines in 9 files (`BotDungeonMgr.h` 1430, `BotDungeonMgrInternal.h` 236). Proposed order of the moves, one
section each. The tables are written by a script from the sources: line and length of the function, and its callers by file with the
number of calls (only calls written `sBotDungeonMgr->` or `BotDungeonMgr::` count outside BotDungeonMgr's own files). File names in
the second column stand for `BotDungeonMgr<name>.cpp`.

## 1 BotPullChainOrders (114 lines)

What the pull chain lane still asks BotDungeonMgr for. Small, and it ends the lane's calls back. `PullGatherPhase` and `PullStandMs` read only `Run::Chain` and two walk-plan fields. The two tables (`_pullChains`, `_pullChainOf`, `_chainStands`) move with their loaders; `BotPullApproachOrders` reads `_pullChainOf` directly in two places. With it: `Run::Chain` becomes the lane's own party state in the controller (about 200 reads, 139 lines of them in `BotPullApproachOrders`), once the branches that edit that file are merged, and the `BOT_DUNGEON_CHAIN_*` aliases in `BotDungeonMgrInternal.h` go.

| function | file:line | lines | callers (calls) |
|---|---|---|---|
| `PullGatherPhase` | BotDungeonMgr:284 | 14 | BotAIAssist 3, BotAIMeleeGate, BotPullApproachOrders, BotRotationMgr, BotRotationMgrKick |
| `PullStandMs` | BotDungeonMgr:299 | 15 | BotAIAssist, BotRotationMgr |
| `LoadPullChains` | Data:187 | 30 | BotDungeonMgrData |
| `LoadChainStands` | Data:218 | 31 | BotDungeonMgrData |
| `ChainStandOf` | Data:250 | 8 | BotForcesOrders, BotGatherCapacity, BotPullApproachOrders |
| `PullChainSpawns` | Data:259 | 8 | none |
| `PullChainOf` | Data:268 | 8 | BotForcesOrders, BotLustOrders |

## 2 BotPullerOrders (295 lines)

The committed pack and the route: the puller lane's own helpers. `PullChainSpawns` above and `CountFightableAttackers` have a doubtful owner: the first has no caller, the second serves only `BotGroupStuckMgr`.

| function | file:line | lines | callers (calls) |
|---|---|---|---|
| `CountFightableAttackers` | BotDungeonMgr:78 | 31 | BotGroupStuckMgr 2 |
| `UpdatePack` | BotDungeonMgr:798 | 18 | BotDungeonMgr |
| `SetGatherMax` | BotDungeonMgr:1206 | 15 | BotCommands |
| `SetCarry` | BotDungeonMgr:1222 | 18 | BotCommands |
| `LoadRoutes` | Data:284 | 33 | BotDungeonMgrData |
| `RoutePullSpawnsOfBoss` | Data:318 | 12 | BotStageMgr 2 |
| `RouteOf` | Data:331 | 6 | BotPullerOrdersRoute |
| `PartyFightingPack` | Hold:49 | 23 | BotPullerOrders |
| `NearestAlivePackMember` | Hold:73 | 24 | BotPullerOrders 4 |
| `NoteAdds` | Hold:352 | 45 | BotPullerOrders |
| `FollowNextTarget` | MoveGate:83 | 12 | BotAIFollow |
| `OpenOn` | MoveGate:681 | 58 | BotPrepOrdersPrePull, BotPullApproachOrders, BotPullerOrders 3 |

## 3 BotTankOrders (900 lines)

The hold spot and the sight pull; `TankHoldsSpotLocked` (317 lines) is the hard part: it mixes the shelter, the sight pull, the hold spot and the melee gate, and needs its rules pulled out first.

| function | file:line | lines | callers (calls) |
|---|---|---|---|
| `PickHoldSpot` | Hold:195 | 156 | BotPullerOrders |
| `HoldAnchor` | Hold:398 | 18 | BotDungeonMgrMoveGate, BotGateOrders 2, BotKeystoneOrders 2, BotPrepOrders 3, BotPrepOrdersHold 4, BotPrepOrdersPrePull 3, BotPullerOrders 12 |
| `TankMoveAllowed` | MoveGate:61 | 13 | BotAIMeleeGate |
| `TankHoldsSpot` | TankSpot:122 | 15 | BotAIMeleeGate, BotDungeonMgrMoveGate |
| `TankHoldsSpotLocked` | TankSpot:138 | 317 | BotDungeonMgrTankSpot |
| `MeleePointsRefused` | TankSpot:456 | 31 | BotDungeonMgrTankSpot |
| `PickSightPoint` | TankSpot:488 | 101 | BotDungeonMgrTankSpot |
| `TankSightPull` | TankSpot:590 | 177 | BotDungeonMgrTankSpot |
| `SightPullSpot` | TankSpot:768 | 72 | BotAIMeleeGate |

## 4 a new move and area gate (rules every lane asks) (659 lines)

Questions, not orders: whether a walk, a pet or an area may go where it would wake a creature. Asked by the core (`Spell`, `PetAI`, `TotemAI`) as well. They move as a rules class the lanes and the core ask. `OpenAllowed` and `AreaOpenAllowed` hold the chain's own gate (`ChainGathering`, `BOT_DUNGEON_CHAIN_ASSIST_YD`, `BOT_DUNGEON_CHAIN_PET_YD`), which goes to `BotPullChainOrders`. After 3, because the tank spot is their largest caller.

| function | file:line | lines | callers (calls) |
|---|---|---|---|
| `ClearOfUnengaged` | Hold:98 | 96 | BotDungeonMgrHold, BotDungeonMgrMoveGate 2, BotDungeonMgrTankSpot 11, BotPrepOrdersPrePull, BotPullApproachOrders 5, BotPullChainOrders, BotPullerOrdersPick 3, BotTankOrders |
| `InRunOnMap` | MoveGate:75 | 7 | BotAIDeath, BotAIFollow, BotAIMeleeGate, BotDungeonMgrMoveGate 2 |
| `MemberMoveAllowed` | MoveGate:96 | 41 | BotAIDeath, BotAIFollow 4, BotAIInternal, BotAIMeleeGate, BotAIStandSpot, BotDungeonMgrMoveGate, BotDungeonMgrTankSpot, BotRotationMgrDsl, BotRotationMgrKick |
| `MemberSpotClear` | MoveGate:138 | 14 | BotAIMeleeGate 7 |
| `PathEntersUnengagedBoss` | MoveGate:153 | 10 | BotAIMeleeGate 2 |
| `WalkEntersUnengagedBoss` | MoveGate:164 | 57 | BotDungeonMgrMoveGate 2 |
| `PetMoveAllowed` | MoveGate:222 | 80 | PetAI 2, pet_dk 3 |
| `FightsParty` | MoveGate:303 | 55 | BotAIFacing, BotCarryOrders 7, BotDungeonMgrMoveGate 5, BotForcesOrders, BotGateOrders, BotGatherCapacity 4, BotLustOrders, BotPrepOrders, BotPullApproachOrders 14, BotPullChainOrders 4, BotPullerOrders |
| `EnemyAreaRadius` | MoveGate:359 | 52 | BotDungeonMgrMoveGate 2, BotRotationMgrDsl 2 |
| `AreaSelects` | MoveGate:412 | 39 | BotDungeonMgrMoveGate, BotRotationMgrDsl |
| `PetAreaAllowed` | MoveGate:452 | 15 | PetAI 2, TotemAI, spell_shaman |
| `NoteOpenHit` | MoveGate:468 | 39 | Spell |
| `AreaOpenAllowed` | MoveGate:508 | 92 | BotDungeonMgrMoveGate, BotRotationMgrDsl |
| `OpenAllowed` | MoveGate:618 | 62 | BotAI, BotAIAssist 4, BotAIEngage, BotRotationMgrDsl, TotemAI |

## 5 BotBoonOrders, BotPrepOrders, BotGateOrders (146 lines)

Leftovers of lanes that exist: table loaders and two boon readers.

| function | file:line | lines | callers (calls) |
|---|---|---|---|
| `LoadEntryQuests` | Data:81 | 23 | BotMgr |
| `TakeEntryQuestsAtEntrance` | Data:105 | 45 | BotStageMgr |
| `LoadDungeonBoons` | Data:151 | 35 | BotCommands, BotMgr |
| `CopyDungeonBoons` | Data:277 | 6 | BotBoonOrders, BotForcesOrders |
| `BoonOf` | MoveGate:740 | 12 | BotPullerOrders |
| `BoonWalk` | MoveGate:753 | 25 | BotPullerOrders |

## 6 a new guide walk lane (1717 lines)

The largest part: the guide's cursor, its paths, the step loop and the route fallback. After 2 to 4, because the walk asks the puller and the gate for every step.

| function | file:line | lines | callers (calls) |
|---|---|---|---|
| `FinishLinkedGuideSteps` | BotDungeonMgr:262 | 21 | BotDungeonMgr 2 |
| `EventSummoned` | Data:24 | 7 | BotDungeonMgr, BotDungeonMgrData |
| `EventSummonedText` | Data:32 | 16 | BotDungeonMgr 3, BotDungeonMgrData |
| `LoadEventSummoned` | Data:49 | 31 | BotMgr |
| `ResolveGuide` | GuideWalk:202 | 68 | BotDungeonMgr |
| `SeedGuideFromBosses` | GuideWalk:271 | 73 | BotDungeonMgr |
| `SetStagedGuideStart` | GuideWalk:345 | 6 | BotStageMgr 2 |
| `ApplyStagedGuideStart` | GuideWalk:352 | 48 | BotDungeonMgr |
| `CurrentGuideStep` | GuideWalk:401 | 36 | BotBoonOrders, BotCrossOrders, BotDungeonMgr 2, BotDungeonMgrGuideWalk 6, BotGateOrders, BotPrepOrders, BotPrepOrdersPrePull, BotPullerOrders 3, BotPullerOrdersRoute |
| `GuideLinkedEncounter` | GuideWalk:438 | 54 | BotDungeonMgrGuideWalk 3, BotPullerOrdersPick |
| `GuideOrderEncounterLocked` | GuideWalk:493 | 30 | BotDungeonMgrGuideWalk |
| `GuideStepDone` | GuideWalk:524 | 45 | BotDungeonMgr, BotDungeonMgrGuideWalk |
| `AdvanceGuide` | GuideWalk:570 | 42 | BotDungeonMgr, BotDungeonMgrGuideWalk 4 |
| `LogSkippedGuideRow` | GuideWalk:613 | 14 | BotDungeonMgrGuideWalk 2 |
| `GuideStepInsideInstance` | GuideWalk:628 | 37 | BotDungeonMgrGuideWalk |
| `LogOutOfInstanceGuideRow` | GuideWalk:666 | 6 | BotDungeonMgrGuideWalk |
| `GuideStepZ` | GuideWalk:673 | 86 | BotCrossOrders, BotDungeonMgrGuideWalk 8, BotForcesOrders |
| `GuideWalkTarget` | GuideWalk:760 | 10 | BotCrossOrders, BotDungeonMgrGuideWalk 2, BotPullerOrders |
| `GuidePathRow` | GuideWalk:771 | 18 | BotDungeonMgrGuideWalk 4 |
| `AdvanceGuidePath` | GuideWalk:790 | 132 | BotDungeonMgrGuideWalk |
| `WaypointWalkClearTrash` | GuideWalk:923 | 40 | BotDungeonMgrGuideWalk |
| `GuideStepAhead` | GuideWalk:964 | 17 | BotPullerOrders |
| `SpawnAnchoredStep` | GuideWalk:982 | 125 | BotCrossOrders, BotPullerOrders |
| `WalkToGuideStep` | GuideWalk:1108 | 109 | BotPullerOrders |
| `RouteFallbackEnabled` | GuideWalk:1218 | 4 | BotPullerOrders |
| `RouteRowOutsideWing` | GuideWalk:1223 | 25 | BotDungeonMgrGuideWalk |
| `RouteRowDone` | GuideWalk:1249 | 11 | BotDungeonMgrGuideWalk 3 |
| `AdvanceRoute` | GuideWalk:1261 | 332 | BotPullerOrders |
| `GuideChat` | GuideWalk:1594 | 18 | BotDungeonMgrGuideWalk 2 |
| `AnnounceGuideStep` | GuideWalk:1613 | 70 | BotDungeonMgrGuideWalk |
| `KeepGuideClocks` | GuideWalk:1687 | 7 | BotKeystoneOrders 2, BotPrepOrders 3, BotPrepOrdersPrePull 3 |
| `NextBossOf` | GuideWalk:1695 | 10 | BotRotationMgr |
| `OpenGuideStep` | GuideWalk:1706 | 128 | BotPullerOrders |
| `LogEntryPocket` | Hold:423 | 41 | BotDungeonMgr |

## 7 a new completion lane (408 lines)

The kill book, the full clear and the ending phase.

| function | file:line | lines | callers (calls) |
|---|---|---|---|
| `IsRunEnding` | BotDungeonMgr:126 | 5 | BotLfgMgr |
| `LatchRunEnd` | BotDungeonMgr:164 | 10 | BotLfgMgr |
| `IsRunFinished` | BotDungeonMgr:507 | 4 | BotDungeonMgr |
| `EnterEnding` | BotDungeonMgr:512 | 13 | BotDungeonMgr 4 |
| `UpdateEnding` | BotDungeonMgr:526 | 51 | BotDungeonMgr 2 |
| `ScanKillBook` | BotDungeonMgr:817 | 52 | BotDungeonMgr |
| `CreditKillBook` | BotDungeonMgr:870 | 49 | BotDungeonMgr |
| `LootKillBook` | BotDungeonMgr:920 | 70 | BotDungeonMgr |
| `FullClear` | BotDungeonMgr:991 | 63 | BotDungeonMgr |
| `UpdateCompletion` | BotDungeonMgr:1055 | 86 | BotDungeonMgr |
| `EndedReason` | BotDungeonMgr:1148 | 5 | BotDungeonMgr 3, BotInstanceController 3 |

## 8 BotInstanceController (the run itself) (838 lines)

What is left is the run's life: entry, membership, the puller, the per-bot tick that calls the lanes, the status rows. It becomes the controller's own, and BotDungeonMgr can go.

| function | file:line | lines | callers (calls) |
|---|---|---|---|
| `instance` | BotDungeonMgr:110 | 5 | none |
| `IsRefillState` | BotDungeonMgr:116 | 9 | BotDungeonMgr 2 |
| `IsDrivingGroup` | BotDungeonMgr:132 | 4 | BotDungeonMgr 2, BotLfgMgr |
| `HoldsRunOnMap` | BotDungeonMgr:137 | 20 | BotMgrClient |
| `GetRunInstanceId` | BotDungeonMgr:158 | 5 | BotLfgMgr |
| `IsDrivingRun` | BotDungeonMgr:175 | 44 | BotAIParty, BotCombatMetrics 2, BotDungeonMgr 2, BotRotationMgr 2 |
| `ResolvePuller` | BotDungeonMgr:220 | 27 | BotDungeonMgr 3 |
| `GetMarchAnchor` | BotDungeonMgr:248 | 8 | BotAIParty |
| `IsMarchAnchor` | BotDungeonMgr:257 | 4 | BotAIParty 2 |
| `UpdateBot` | BotDungeonMgr:315 | 191 | BotAI 3 |
| `UpdateTankless` | BotDungeonMgr:578 | 66 | BotDungeonMgr |
| `MemberStillInRun` | BotDungeonMgr:645 | 31 | BotInstanceController 2 |
| `SyncRun` | BotDungeonMgr:677 | 120 | BotDungeonMgr |
| `EmitRunLeave` | BotDungeonMgr:1142 | 5 | BotInstanceController |
| `WriteRunEnd` | BotDungeonMgr:1154 | 15 | BotDungeonMgr 3, BotInstanceController, BotPrepOrdersHold, BotRecoveryOrders |
| `StopBot` | BotDungeonMgr:1170 | 6 | BotMgr |
| `CountBotState` | BotDungeonMgr:1177 | 28 | BotDungeonMgr 2, BotMgr |
| `GetRuns` | BotDungeonMgr:1241 | 70 | BotCommands, BotGroupStuckMgr |
| `StartWalkIn` | BotDungeonMgr:1322 | 69 | BotStageMgr |
| `UpdateWalkIn` | BotDungeonMgr:1392 | 106 | BotAI |
| `Announce` | Hold:417 | 5 | BotPrepOrders 4, BotPrepOrdersPrePull, BotPullerOrders, BotRecoveryOrders 2 |

## 9 `BotDungeonMgrInternal` (379 lines and the header)

Free functions and constants in `BotDungeonDetail`, read by the lanes too: creature reach (`AggroRadius`, `AggroReachExcess`,
`IsFightableHostile`, `IsEncounterBoss`), patrols (`PatrolPathOf`, `RoamThreatOf`, `PatrolTrackOf`, `PatrolCourseOf`), event rows
(`RunRow`, `RunBlockRow`, `DungeonGuideRow`), roles (`GuideRoleIndex`, `GuideRoleName`, `MemberRole`). No step of its own: patrols go to
`BotPatrolOrders` with step 4, the guide rows with step 6, the rest is renamed to a lane helper when the last file is gone.

`struct Run` itself (`BotDungeonMgr.h`) moves with step 8; each step before it takes its own `Run::` members along.
