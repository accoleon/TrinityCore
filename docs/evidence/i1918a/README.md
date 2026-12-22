# i1918a: first gather, between-pull readiness and the pre-pull phase leave BotDungeonMgr

Offline refactor: no party was staged. The new home is one lane of `BotInstanceController`, `BotPrepOrders`
(`src/server/game/Bots/BotPrepOrders.h`), in three parts: `BotPrepOrders.cpp` (first gather, healers' hold),
`BotPrepOrdersHold.cpp` (party holds), `BotPrepOrdersPrePull.cpp` (countdown, spots). Commits: `b015a4c4065` (step 1),
`2eaef586cb4` (step 2), `f148c225aa6` (step 3); each needs the one before it.

## How the lane decides

The decision is made on the member's (quest, take, spot) or the puller's (holds) own tick with the controller held; the order
(`BotOrder::OrderKind::Prep`, steps `quest`, `take`, `hold`, `spot`) is issued and accepted in that tick and carried out at
once. A decision in `Plan` at the end of the map tick would have come one tick later than before. `Plan` (every 500 ms) only
closes orders of ended runs, holds not asked for 5 s and spots whose countdown is over, and writes the order rows. A prep
order never makes a bot busy for another order kind (`BusyForOtherKind`).

The state is `BotPrepOrders::State` on the controller, one `Party` per run (by group); it moves with the run in
`EnsureRun` and is erased in `EndRun`.

The pre-pull phase is in this lane and not in the pull plan (`BotPullPlanOrders`): it is a bounded hold of the puller like the
others, and `BotPullPlanBoard::Party` is reset with each plan, while `Done` has to outlive it.

## Functions and state

| step | old function (`BotDungeonMgr::`) | new home (`BotPrepOrders::`) | state moved |
|---|---|---|---|
| 1 | `UpdateConjure` | `RecordPlacements`, `UpdateTake` | `Prep.ConjurePlaced/ConjureTaken/ConjureRetryMs` to `Party`; `Prep.ConjureWalks` to the open Take order |
| 1 | `ConjurePending`, `ConjureHolds` | same names, asked by `FirstGatherHolds` | `Prep.ConjureHoldSinceMs/ConjureTimedOut` to `Party` |
| 1 | `ConjureOwnsMovement` | `OwnsMovement` | none |
| 1 | `IsFirstGather` | `IsFirstGather` | none |
| 1 | `UpdateEntryQuests`, `PendingEntryQuest` | same names, `CarryOutQuest` | `Prep.EntryQuestDone` to `Party`; `Prep.EntryQuestWalks` to the open Quest order |
| 1 | `EntryQuestHolds` | same name, asked by `FirstGatherHolds` | `Prep.EntryQuestHoldSinceMs/EntryQuestTimedOut` to `Party` |
| 1 | drink supply and flask block of `UpdateBot` | `SupplyConsumables` | `Prep.DrinkChecked/FlaskCheckMs` to `Party` |
| 2 | `HealerManaFloor`, `HealerRegainsNoMana` | same names | none |
| 2 | `HealerReadyHolds` | `HealersHold`, `ReopenHolds`, `NoteResume`, `HealersHolding`, `HealersGaveUp` | `Prep.HealerHold*`, `Prep.HealerAnnounce*`, `Prep.HealerDryLoggedPull` to `Party` |
| 2 | `PartyHoldHolds`, `MeasureEntrySettle` | `PartyHolds`, `MeasureEntrySettle`, `OpenEntrySettle` | `Run::Gather.Entry*` to `Party.Gather` |
| 2 | `GatherHold`, `PartyGathered`, `MeasureGather`, `LogPartyCohesion` | `GatherHolds`, `PartyGathered`, `MeasureGather`, `LogCohesion`, `PullGatherTimedOut`, `EndWaitRow`, `NoteMemberAlive` | the rest of `Run::Gather` to `Party.Gather` |
| 2 | `HoldHumanLeash`, `ResetHumanLeash`, `LeaveOnHumanLeash`, `LeashChat`, `HumanLeashHolds` | same names | `Run::Gather.Leash*` to `Party.Gather` |
| 3 | `PrePullHolds` | `PrePullHolds`, asked by `WalkInHolds` and `CommitHolds` | `Prep.PrePullBoss/StartMs/EndMs/LandMs/Done/Settle*` to `Party.PrePull` |
| 3 | the kill-step loop at the end of `PullerPrePickHolds` | `WalkInHolds` | `Prep.PrePullWalkIn/Centre*/Hold*` to `Party.PrePull` |
| 3 | `PrePullOwnsMovement` | `PrePullOwnsMovement`, `GiveSpot` | `Prep.PrePullSpots` to each member's open Spot order |
| 3 | `PrePullOf` | same name | none |
| 3 | `PrePullOpenerWindow` (`BotDungeonMgrMoveGate.cpp`) | `OpenerWindow` | none |

`Run::Prep` and `Run::Gather` no longer exist. `BotDungeonMgrPrep.cpp` is deleted; its `KeepGuideClocks` and `NextBossOf` are in
`BotDungeonMgrGuideWalk.cpp`. Pure decisions with unit tests: `BotDungeonPrepRules` (`BoundedHold`, `TakeStepOf`,
`HealersKeepWaiting`, `HoldLapsed`, `GatherBoundMs`, `LinkHoldExtends`, `LeashStepOf`) and `BotPrePull` (`PhaseOf`,
`OpenerWindow`, `SpotBackYd`, `SpotOffsetYd`).

## Evaluation order

| place | before | after |
|---|---|---|
| `UpdateBot`, each member | recovery, shelter, `UpdateEntryQuests`, drinks, flask, `UpdateConjure`, keystone, boon, cohesion row | recovery, shelter, `Execute` (entry quests, drinks, flask, placements and take), keystone, boon, `LogCohesion` |
| `PullerPrePickHolds` | `ConjureHolds`, `EntryQuestHolds` (both only before the first pull), `HealerReadyHolds`, shelter, the kill-step pre-pull loop | `FirstGatherHolds` (conjure, entry quest; only before the first pull), `HealersHold`, shelter, `WalkInHolds` |
| `PullerFightPack` | `HealerReadyHolds` once after a wipe with the pack still committed | `ReopenHolds`, same place |
| `PartyHoldHolds` | entry settle, human leash, gather hold (walk or pull) | `PartyHolds`, same |
| guide walk, `AdvanceRoute`, `PullerCommit` | `PartyHoldHolds` | `PartyHolds`, same places |
| `TryNavLinkCross` | `GatherHold` with the `use_link` clock | `GatherHolds(Gather::UseLink)`, same place |
| `PullerCommit`, boss target | after the party hold and the patrol gate: `PrePullHolds` | `CommitHolds`, same place |
| `BotAIParty.cpp` follow and spacing | `ConjureOwnsMovement`, `PrePullOwnsMovement`, shelter | `OwnsMovement`, `PrePullOwnsMovement`, shelter |

## Differences that remain

* `Group.controller.order` rows of `kind=prep` are new (additive).
* A quest or take walk that was under way when its run moves to another instance starts its walk time again there (its order
  stays on the old instance's board).
* A pre-pull spot is kept on the member's order instead of a map; both are renewed when a countdown starts.

## Rows a party run compares

Same `result` values, counts per run and seconds are expected in:

| rows | results |
|---|---|
| `Group.run.conjure` | placed, took, no_item, waited, walk_checked |
| `Group.run.entry_quest` | walk, accepted, turned_in, timeout, waited |
| `Group.run.sync` | open, holding, over, safety_net |
| `Group.pull.healer_hold` | held, ready, gave_up, not_held |
| `Group.lead.regroup` | holding, gave_up, extended, walk_past, gathered, strung_out |
| `Group.lead.sight`, `Group.lead.anchor`, `Group.lead.leash` | all |
| `Group.pull.pull` (pulling) | `healer_gate`, `healers_not_ready`, `healer_mana_min`, `gather_timed_out`, `gather_worst_yd`, `gather_all_sight` |
| `Group.pull.prepull` | settling, started, pull, aborted |
| `Group.pull.prepull_spot` | role, slot, found, centre_yd |
| `Group.controller.chat` | Table, Waiting, Pull |

A first pull of a keystone run (conjure, holds), one between-pull drink and one boss the guide walks into (The Twin Fangs)
cover the three steps.

## Checks

* `./dev-loop.sh --stack i1918a`: step 1 and step 3 built and booted; step 2 was built, and booted only as part of step 3.
* Unit tests, built with `BUILD_TESTING=1` in the slice's builder: `[bots]` 35 cases, 237 assertions, all passed; the whole
  binary 342 cases, 717099 assertions, all passed.
* `tools/tests/bot-state-teardown.py`: the same 14 findings at the base `75e66390504` and at the branch; none in this lane.
