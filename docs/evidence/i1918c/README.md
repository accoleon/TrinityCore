# i1918c: the dungeon gates leave BotDungeonMgr

Offline refactor on top of `slice/i1918a` (`0c2ed9d0c1a`): no party was staged. The new home is one lane of
`BotInstanceController`, `BotGateOrders` (`src/server/game/Bots/BotGateOrders.{h,cpp}`), with its pure decisions in
`BotGateRules.h`. Commits: `9d1d2cfbd47` (the move), `4f6c4ef2b0f` (its board entries stand beside the boon lane's, which
leaves fewer merge conflicts).

## How the lane decides

Like `BotPrepOrders`: the decision is made on the puller's own tick with the controller held, at the gate's old place in the
guide walk; the order (`BotOrder::OrderKind::Gate`, steps `walk` and `use`) is issued, accepted and carried out in that tick.
The use is carried out in the puller's tick for whichever member was chosen, as before; the boon lane's form (the member acts
on its own tick) would move the use by up to one tick. `Plan` (every 500 ms) decides nothing for the party: it ends executed
uses, closes orders of ended runs and those not asked for 5 s, drops closed records after 60 s and writes the order rows.
A gate order makes no bot busy for another order kind (`BusyForOtherKind`) and gives no chat line.

The state is `BotGateOrders::State` on the controller, one `Party` per run (by group); it moves with the run in `EnsureRun`
and is erased in `EndRun`, as `Run::Gates.Gate*` did with the `Run`.

## Functions

| old (`BotDungeonMgr::`) | new (`BotGateOrders::`) | pure part (`BotGateRules::`) |
|---|---|---|
| `GateEval` | `Decide`, with `BuildSpawns` and `ChooseSpawn` | `StandOf`, `GapStepOf`, `StallOf` |
| `GatePending` | `Pending` | `StandOf` |
| `GateAct` | `CarryOut`, with `CarryOutWalk`, `ChooseUser`, `CarryOutUse` | `PickUser`, `GivesUpSpawn` |
| `GateHeldClickSpell` (static) | `HeldClickSpell` (file-local) | |
| the `GateHeldUsers` test in `BotPrepOrders::PartyGathered` | `HeldAtUse` (`PartyGathered` takes the controller) | |
| `LoadDungeonGates` | `LoadTable`; the boons, the startup row and the pull chains stay in `BotDungeonMgr::LoadDungeonBoons`, which calls it | |
| `CopyDungeonGates`, `GetGateMaps` | `GatesOf`, `GateMaps` | |
| none | `Plan` | `UseEndOf` |

## State

| old | new |
|---|---|
| `Run::Gates.GateSpawns`, `GateBuiltBoss`, `GateUsed`, `GateFails`, `GateDoneLogged`, `GateGaveUp` | `Party.Spawns`, `BuiltBoss`, `Spent`, `Fails`, `DoneLogged`, `GaveUp` |
| `GateCur`, `GateBest`, `GateBestMs`, `GateStartMs`, `GateEvalMs` | `Party.Chosen`, `BestYd`, `BestMs`, `StartMs`, `EvalMs` |
| `GateSettleMs`, `GateTryMs`, `GateMoveMs`, `GateUses`, `GateLastWs` | `Party.SettleMs`, `TryMs`, `MoveMs`, `Uses`, `LastWs` |
| `GateHeldWalkMs`, `GateHeldUsers` | `Party.HeldWalkMs`, `HeldUsers` |
| `GateHeld` | removed: nothing read or wrote it |
| `_gates` (under `_navMutex`) | `GatesByMap` (under its own lock) |
| structs `GateUse`, `DungeonGate`, `GateTarget` | `GateUse`, `Gate` (without the unread `MapId`), `Target` |
| `BOT_DUNGEON_GATE_*` | `GATE_*`, same values; the boon walk's arrival distance is `BOT_DUNGEON_BOON_ARRIVE_YARDS` (8, as before) |

`Run::GateState::GateSpawn` stays: the boon state and `BotOfferingOrders` (`slice/i1903dt`) use the same type.

Who takes part and did not move: the order in `PullerGuideWalk`, `BotDungeonMgrPuller.cpp` (route pull, gate, walk clear, shelter
leave, boss room, act), the boon walk, `TryNavLinkCross` / `TryNavLinkApproach`, `HoldAnchor`, `RunRoute`,
`BotCarryOrders::WaypointRound`. Data: `bot_dungeon_gate` has two bosses, The Hoardmonger (map 2825, world state 921911 >= 1,
6 entries) and boss 257361 (map 3004, world state 31579 >= 100, 1 entry).

## Evaluation order

| place | before | after |
|---|---|---|
| guide walk of the puller, a route pull found | `GatePending` keeps the step's give-up clocks | `Pending`, same place |
| after the route pull, unless a boon is active | `GateEval` | `Decide`, same place |
| walk clear | aims at the spawn until the puller stands by it | same |
| shelter leave, boss room (skipped while a gate is active) | same | same |
| the act | `GateAct` | `CarryOut`, same place |
| inside the decision | boss's gate, given up, done, clocks, bound, spawns built, choice, stall, give-up clocks | same |
| inside the act | crossing, settle, walk (cross, approach, march) or hold, 250 ms, user, use | the walk order is refreshed or cancelled first, then same |
| the walk's regroup question | a member with its held use's channel aura is not waited for | `HeldAtUse`, same place |
| end of the map tick | nothing | `Plan` after the boon lane |

## Differences that remain

* `Group.controller.order` rows of `kind=gate` are new (`step`, `boss`, `use_type`, `spawn`, `world_state`, `spot_x`, `spot_y`,
  `age_ms`).
* An executed use now has an outcome on its order: `landed` when the gate's world state rose or the spawn is spent, `missed`
  after 3.5 s without either; a held use stays open while its member channels. No decision reads it. The Hoardmonger's
  gathering uses raise another world state than the gate's, so their outcome comes from the spawn.
* On a reload the gates and the boons are swapped under two locks one after the other instead of one.

Kept as it was: once a spawn has one counted refusal, each further try refused for combat writes another `refused` row (the
row is written while the count is 1, and a combat refusal does not count).

## The offerings and the gates: one lane

`BotOfferingOrders` (`slice/i1903dt`, also in `slice/i1903ea`) has one function, `Pick`: which open spawn of a gate the party
walks to next. It has no state, no order and no act, and its only caller is the gate's decision; the `Group.gate.pick` / `use`
rows are the gate's. So it is the spawn choice of this lane and belongs in `BotGateOrders::ChooseSpawn`, not beside it.

On the merge the changed block of `GateEval` goes to `ChooseSpawn`: from the comment "A new use is chosen by its approach" to
the `pick` row, replaced by `BotOfferingOrders::Pick(puller, run, sBotDungeonMgr->RunRoute(puller, run), open)` and that
branch's `pick` row (it adds `costs`). Its signature fits as it is. Taking either side of the conflict in
`BotDungeonMgrMoveGate.cpp` without this step drops the healing-cost choice silently: our side compiles.

## Merges (`git merge-tree`, before this README)

| with | conflicts |
|---|---|
| `slice/i1903ea` (`0c352ab182d`, holds i1918a, i1918b, i1903dt) | `BotDungeonMgr.h` and `BotDungeonMgrData.cpp` (its new `PullChainOf` stands beside the removed gate accessors: keep it, drop them), `BotDungeonMgrMoveGate.cpp` (the step above), `BotInstanceController.h` (the one-line comment on `Update`), `BotOrderBoard.h` (the `OrderKind` line: keep `Prep`, `Gate`, `Shelter`) |
| `slice/i1918b` (`7944553130f`) alone | `BotDungeonMgr.h`, `BotDungeonMgrHold.cpp`, `BotInstanceController.{h,cpp}`, `BotInstanceControllerChat.cpp`, `BotOrderBoard.{h,cpp}`, `BotOrderEmit.cpp`: the same eight files `slice/i1918a` conflicts in with it |
| `slice/i1903dt` (`a216d046456`) alone | `BotDungeonMgr.h` (as `slice/i1918a`), `BotDungeonMgrMoveGate.cpp` |

`slice/i1903ea` is the branch to merge into: i1918a and i1918b are already resolved there. No other branch has a new caller of
an old gate name. The merged result was not built.

Edits in files the other branches change: `BotDungeonMgr.h`, `BotOrderBoard.{h,cpp}`, `BotOrderEmit.cpp`,
`BotInstanceController.{h,cpp}`, `BotInstanceControllerChat.cpp`, `BotDungeonMgrMoveGate.cpp`, `BotDungeonMgrPuller.cpp`,
`BotPrepOrders.h`, `BotPrepOrdersHold.cpp`, `BotCommands.cpp`.

At landing `docs/bot-events.md` (root repo) needs `kind=gate` for `Group.controller.order`.

## Rows a party run compares

| rows | values |
|---|---|
| `Group.gate.open`, `done`, `failed` | one per boss and run; `spawns`, `uses`, `s`, `reason` |
| `Group.gate.pick` | count per run, `cost`, `yd`, `candidates`, `threats` |
| `Group.gate.use` | `result` used / refused / gave_up, `held_spell`, `reason`, the using member |
| `Travel.navlink.cross`, `approach` with `reason=gate` | counts, results |
| `Guide.step.done` / `failed` of the gate boss's step | no `no_progress` while the gate works |
| `Group.lead.regroup` | no hold for a member that channels a held use |
| `Group.controller.order` `kind=gate` | new: each `used` row has one `fired` use that lands |

The Hoardmonger's offerings (Den of Nalorakk) cover the click uses, the pyre links and the route-first wait; the held use needs
the boss 257361 gate on map 3004.

## The next step: nav-link crossing (step 8)

What it shares with the gates: the `use` link is the same act as a gate's use (`ExecutePlanHop` with the same `PlanHop`: walk,
wait, executed, refused, retry); the walk to a mouth is the gate's walk; both suspend each other's clocks (the gate's stall
clock stops during an approach or a hop). What it does not share: a gate is the party's, decided by the puller, while a
crossing is each member's own and is asked from most movement code.

State it needs:

| state | today | owner after the move |
|---|---|---|
| `_navHops`, `_navApproach`, `_navLinkCooldown`, `_navProbeMs`, `_navApproachProbeMs`, `_navStall` | per bot on `BotDungeonMgr`, under `_navMutex`, dropped by `ClearNavState` | the member's record on the controller; hop and approach as orders (`cross`, `approach`) |
| `Run::Nav.TankUseLink*` | per run | the lane's `Party` |
| `_navIslands` | per map, flooded again after 60 s | with the link table: it holds no run state |
| `_navLinks` | the table, also read by `BotSteer`, `BotTravelMgr`, `BotGuideMgr`, `BotStageMgr`, `BotCommands` | a table of its own; the open world uses it without a run |

Callers of the two asks (`TryNavLinkCross`, `TryNavLinkApproach`): guide walk, route fallback, gate, boon, pack picker (two),
follow (`BotAIParty`), chase (`BotAIMeleeGate`), recovery's run-back, the stall probe. `BotPrepOrders`, `BotGateOrders` and
`FollowUseLink` read `_navApproach` directly under `_navMutex`.

Points to settle:

* `IsCrossing` is asked very often and today answers without a lock when no hop is in flight. On the controller each ask takes
  the controller's lock unless the thread holds it, and a lock refused from inside another instance answers "no run", which
  here would read as "not crossing". The lock-free counter has to stay, per controller or in the bot's tick view.
* A run's move to another instance leaves the hop state on `BotDungeonMgr` untouched today; on the controller it has to be
  dropped or carried in `EnsureRun` on purpose.
* `UpdateCross` runs before every other step of `UpdateBot` and yields to a hazard, a wipe and the recovery's holds: the
  shelter and recovery lanes must be merged first.
* The commit rule (`NOPATH`, `INCOMPLETE` with no gain, the far side's gap, the chain) is about 150 lines of decisions on path
  types and gaps: it can be pure, with tests, and should be so before it moves.

Order I would take, each one a commit that builds:

1. The link table and the islands to a data class; the five outside readers use it. No behavior in it.
2. Queries for the direct readers (the approach a member walks and its mouth), so no lane touches the maps.
3. The commit rule and the approach's release rules as pure functions with tests, still in place.
4. The per-member state to the controller, the asks keeping their signature; then the hop and the approach as orders.
5. `FollowUseLink`, `ReleaseChaseApproach`, `DropNavApproach` and the stall probe last.

I would do this before the puller (step 5 of the item's order), not after it: the guide walk, the pack picker and every lane
already moved call it through `friend` access to `BotDungeonMgr`, so moving the puller first would copy that access into the
new code. It should start from the tree in which `slice/i1903ea` and this branch are merged.

## Checks

* `./dev-loop.sh --stack i1918c`: built without a warning from the compiler and booted, twice (`9d1d2cfbd47`, `4f6c4ef2b0f`).
  `.bots navlinks reload` prints both gates.
* Unit tests at `4f6c4ef2b0f`: `[gate]` 6 cases, 32 assertions; `[bots]` 42 cases, 273 assertions; the whole binary 349 cases,
  717135 assertions; all passed. Five test files this branch does not touch (`BotQuestGuideParse`, `BotRotationDslFiles`,
  `BotRotationInterruptRules`, `BotRunTick`, `LfgJoinResultName`) compile only with the game's precompiled header included by
  force: they include headers that are not self-contained.
* `DBErrors.log`: no new line. The boot of the base binary (`75e66390504`) and both boots of this branch have the same set of
  lines, times and creature run-time counters left out.
* `rg` for the old function, struct, state and constant names in `src`, `tests` and `sql`: no match.
* `tools/tests/bot-state-teardown.py`: 14 findings on `slice/i1918a` and the same 14 here; none in this lane.
* `tools/tests/bot-event-log-schema.py`: pass.
