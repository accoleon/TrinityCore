# i1918f: the puller leaves BotDungeonMgr (item 1918, step 5)

Offline run on `17d7ee7f50e` (`slice/i1903ea`, fifteenth merge round); the merge into `bots` was a fast-forward, so no generated
SQL changed. No party was staged. The new home is one lane, `BotPullerOrders`, with its state in the lane's party state, pure rules
in `BotPullerRules.h` and one order kind, `pull`. The wanted change (the party goes on without a member that runs back) is **not
built**; the end of this file has the design.

## Map

`BPO` = `BotPullerOrders.cpp`, `Pick` = `BotPullerOrdersPick.cpp`, `Route` = `BotPullerOrdersRoute.cpp`, all in
`src/server/game/Bots/`. Old lines are at `17d7ee7f50e`: `Puller`, `PackPicker`, `Route` = `BotDungeonMgr<name>.cpp`.

| decision | old | now | rule |
|---|---|---|---|
| the puller's tick | `Puller:44` `UpdatePuller` | `BPO:59` | |
| dead or wiped puller, engaged rows, next boss, trail | `PullerPrelude` | `BPO:77` | |
| a pack in hand: let go behind a carry, unreachable, engaged elsewhere, no progress | `PullerFightPack` | `BPO:195` | `CarryDefers`, `EngagedElsewhere`, `HurtInFight`, `IdleAfter`, `IdleReason` |
| the pack cleared, the loot window | `BotDungeonMgr.cpp` `UpdatePack`, second half | `BPO:1044` `UpdateCommitted` | |
| holds before a pick | `PullerPrePickHolds` | `BPO:437` | the lanes' own |
| engaged pick and its hold | `PullerPick` | `BPO:510` | `EngagedOnly`, `StepHold` |
| the walk's picks: route, walk clear, boss room, step target | `PullerGuideWalk` | `BPO:644` | `RouteOnly`, `RefusalHoldsWalk` |
| boss-room hold | `BossRoomHolds` | `BPO:492` | `StepHold` |
| the commit | `PullerCommit` | `BPO:823` | `OpensFight`, `SkippedWhenGivenUp` |
| density gate | `PullDensity` | `BotPullDensity.h`, `Pick:288` | `BotDungeonPackMath::PullGateBeforeNearby` |
| nearest pack, its path hops | `PackPicker:412` `PickNextPack` | `Pick:413` | |
| patrol gate, patrol reach | `PackPicker:1052`, `:1001` | `Pick:1055`, `:1003` | |
| pack members out of reach | `PackPicker:1375` | `Pick:1379` | |
| ranged pull | `PackPicker:1469`-`1670` | `Pick:1474`-`1677` | |
| boss room, ahead of the walk, step target | `PackPicker:1734`, `:1878`, `:1910` | `Pick:1742`, `:1887`, `:1919` | |
| route of the run, walked past, pending, next route pull | `Route` | `Route:39`, `:63`, `:92`, `:140` | `BotDungeonRoute::Pending`, `WalksPast` |

Already in the controller, asked by the lane, unchanged: `BotPrepOrders` (party hold, healers, overlap, pre-pull),
`BotCarryOrders` (`Waits`, `HoldsBoss`), `BotPatrolOrders::WalkHolds`, `BotGateOrders` (`Pending`, `Decide`, `CarryOut`),
`BotShelterOrders`, `BotPullApproachOrders` (the walk to the pull and the chained gather), `BotGatherCapacity` (the gather's size),
`BotPaceOrders`.

Still in `BotDungeonMgr`:

| what | why |
|---|---|
| `OpenGuideStep` (`BotDungeonMgrGuideWalk.cpp:1706`): the step loop of `PullerGuideWalk` | the guide's cursor, step 9 |
| `AdvanceRoute`, `WaypointWalkClearTrash` | guide walk, step 9 |
| `BotDungeonMgrPullChain.cpp` | how a chained gather is walked, not which pack is next; its callers are in `BotPullApproachOrders`, where it belongs |
| `PartyFightingPack`, `NearestAlivePackMember`, `NoteAdds`, `PickHoldSpot` (`BotDungeonMgrHold.cpp`) | not touched: under change in `slice/i1903fu`, `slice/i1903fv` |
| the route, chain and stand tables with their loaders (`BotDungeonMgrData.cpp`) | read by many lanes; the lane reads a route through `RouteOf` |

## State

| old | now |
|---|---|
| `Run::PickState` (all of it) | `BotPullerOrders::Party` |
| `Run::PullState`: `EngagedSeen`, `NoPackLogMs`, `PackLinked`, `PackLinkedPuller`, `BossPullTrashOrder` | `Party` |
| `EngagedHoldSinceMs` + `GaveUp`, `BossRoomHoldSinceMs` + `GaveUp` | `Party::EngagedHold`, `BossRoomHold` (`HoldClock`) |
| `Pack`, `PackAlive`, the rest of `Run::PullState`, `Run::PullRouteState` | stay on `Run`: the committed pack and the resolved route, read by most lanes |

`Party` moves with its run to another instance's controller, is erased in `EndRun`, and is reset by `NoteResume` after a recovery.

## Comparison

`old-vs-new.cpp` holds the replaced inline conditions, transcribed, against `BotPullerRules`: 2,000,000 random inputs, 0 differences
(`old-vs-new.txt`; the build line is in its head). The functions around them were moved by a script (`run.Pick.` and the moved
fields to `party.`, a `controller` argument) and not rewritten, except `PullerGuideWalk`, split at the end of its step loop, and the
pack resets, now one function (`LetGo`). The harness does not cover that split: one error in it (the pick was skipped whenever the
party hold let the walk go on) was found by reading and fixed.

Deliberate differences:

| difference | reason |
|---|---|
| after a recovery the pick's state is reset: patrol wait, ranged pulls tried, holds, reach caches, refusal counts | the creatures are back at their places; a ranged pull is tried again instead of a walk into the boss beside it. Kept: the creatures given up on in this guide step, those out of reach, `BossPullTrashOrder` |
| a pack let go always clears the ranged-pull flags | three of the seven resets left them; a later commit sets them before anything reads them |
| the creatures given up on are forgotten when the puller sees a new guide order | before, on entry of the order. Differs only when a staged start or the boss seeding puts the run back on the same order: they stay given up |
| `Group.controller.order` rows of `kind=pull` are new | the lane's order |

## For `docs/bot-events.md`

`Group.controller.order` `kind=pull`: `picker`, `pull_n`, `pack`, `route_pull` (0: none), `age_ms`. `accepted` at the commit; `landed`
when the pack is cleared and looted; `missed` when it is given up for no progress; `cancelled` when it is let go (`other_order` a
carry or a new commit, `target_gone` unreachable, `busy` engaged elsewhere, `need_gone` another lane or the run's end). Every other row keeps its name and fields.

## Checks

* `./dev-loop.sh --stack i1918f` at `5800b69898f` (the C++ of this branch): built without a compiler warning, booted, running revision ok.
* Unit tests, built with `BUILD_TESTING=1` in the slice's builder: `[puller]` 7 cases, 46 assertions; `[bots]` 126 cases, 2314
  assertions; the whole binary 551 cases, 738479 assertions; all passed.
* `DBErrors.log`, numbers of 6 digits and more left out: one line that the first boot (`bots` 75e66390504) lacks, the count of
  skipped `spell_proc` entries, which the parent slice's boot also has. The `Validate()` lines are those of the first boot.
* `wow-sql-migration check`: `verdict: ok`. No SQL is added.
* `bot-state-teardown.py --ref slice/i1918f`: 0 findings. `bot-event-log-schema.py`: ok.
* The merged tree reads `Bot.Dungeon.WalkOnLeftoverSeconds` and `Bot.Dungeon.OverlapPullYards`; both are in the slice's
  `bots.conf` with the parent slice's values and comments. This step adds no key.

## What this cannot show

* That a party pulls as before: nothing ran. The moved functions' equality rests on the move being mechanical, and on reading.
* The order rows in a run.

## One later party run

One wave of the finder-formed Den keystone parties. In `bots-events.sqlite`, against the last archive of the parent:

| check | pass |
|---|---|
| `Group.pull.pull` `result=pulling`, count by `picker` | the same pickers; `route` most, as before |
| `Group.pull.pull` `result=gave_up` and `held_gave_up`, by reason | no more per run than before |
| `Group.controller.order` `kind=pull` | one `accepted` per `pulling` row, each closed by one `landed`, `missed` or `cancelled` |
| `Group.pull.route_pull` | the route's order |

## Open: the member that runs back

Two holds make the party wait, found by reading:

1. the recovery itself: `BotRecoveryRules::ResumeState` wants every living member within `RegroupYd` of the regroup point, so the
   puller stays in its `Regroup` order and `UpdatePuller` is not reached;
2. after the resume, the pull's gather hold: `BotPrepOrders::PartyGathered` counts a distant member (45 s bound).

Proposed, not built or measured:

* Hold cost: the member's route yards left over its run speed (`RecoveryFields::RouteAt`, `RouteGoal`).
* Cost of the pull without it: `BotGatherCapacity::FitsBeside` gives the projected kill time K with every member;
  `BotGatherCapacity::PartyDamage` with and without the member gives its share s. The pull is longer by about s x min(hold, K).
* That is always shorter than the hold, so survival decides. `FitsBeside` counts every living member, and its projection may not be
  edited here: it needs an argument that leaves a member out, once `slice/i1903fv` is merged.
* Always wait: a tank or healer, a real player, a boss pull, a corpse not yet released, no projection.
* The runner keeps its `RunBack` order when the others' recovery orders close, and `PartyGathered` leaves it out.
