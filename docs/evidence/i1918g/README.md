# i1918g: the pull chain leaves BotDungeonMgr (item 1918)

On `slice/i1903gx` 86ca3b51555. `BotDungeonMgrPullChain.cpp` is gone; its lane is `BotPullChainOrders.{h,cpp}`, its decisions are pure
rules in `BotPullChainRules.h`, the chain's types are in `BotPullChain.h`. No behaviour change is intended and no fix is mixed in.

## Functions, old and new

Read side by side; "exits" are the conditions under which the function returns early or answers false, in old and new the same.
Old lines are of `BotDungeonMgrPullChain.cpp` at 86ca3b51555.

| old `BotDungeonMgr::` | new `BotPullChainOrders::` | rules | exits |
|---|---|---|---|
| `ChainWaitOf` :51 | `WaitOf` | `WaitsAtStop` | none |
| `ChainFightReach` :59 | `FightReach` | `Draws`, `InMembersFight` | no bot or creature, creature dead or out of combat, no dungeon, no run on this map, no gather or wipe or ending, victim no player of the group, over 26 yd from the wait point. As before it does not ask for the bot's place in the run |
| `ChainPointClear` :78 | `PointClear` | - | a living pack creature not fighting the party reaches the point; `ClearOfUnengaged` |
| `ChainTrailStep` :95 | `TrailStep` | `AddsTrailPoint`, `PicksWait`, `WaitInReach`, `NewestClear` | looked at under 500 ms ago; the point is near enough and clear; no clear point (the wait point stays) |
| `ChainStandAt` :129 | `StandAt` | `AddsTrailPoint`, `NewestClear` | none; no clear point: the trail's newest |
| `ChainPartyWait` :156 | `PartyWait` | `AtStandSpot` | at the stand already; stand not clear |
| `ChainRangedTag`, `ChainRangedTagRank` :179, :185 | `RangedTag`, `RangedTagRank` | - | no such spell: null, the list's size |
| `ChainTagStep` :194 | `TagStep`, `GoTag` | `TagCallOf`, `TagRange`, `WalksToTag` | false: no creature left (`tag_done`), `TaggerStops`, handed back. true: given up after 15 s, cast from here, walk to it |
| `ChainTagging` :316 | `Tagging` | `TagsAway` | no bot, dead, no dungeon, no place in a run on this map |
| `IsChainTagger` :329 | `IsTagger` | - | the same, without the alive test |
| `ChainEnd` :339 | `End` | `FightsAfter`, `LeavesPack`, `JoinsPack` | none |
| `ChainPullFocus` :409 | `PullFocus` | `Focuses` | not in world, dead, no dungeon, no place |
| `LeftoverRuns` :420 | `LeftoverRuns` | - | the same, without the alive test |
| `ChainStackAnchor` :428 | `StackAnchor` | `Stacks` | as `PullFocus`; tank missing, dead or on another map |
| `ChainGatherOwnsMovement` :447 | `OwnsMovement`, `WalkToWait` | `OwnsMember`, `FightPlaces`, `NextTrailPoint`, `WaitMoveOf` | as `PullFocus`; not owned (rule). true: the tagger tags; its fight places it; walk, settle or stand |
| `BotDungeonMgrTankSpot.cpp:143` | `MovesTank` | - | |
| `BotDungeonMgrTankSpot.cpp:153` | `StepsOffGround` | - | chain not fought; the stand lane steps; no step |
| trail and bound constants in `BotDungeonMgrInternal.h` | `BotPullChainRules` | - | the old names stay as aliases there: `BotPullApproachOrders` reads them |

`BotDungeonMgrHold.cpp` holds no chain part. The chain's gate for a member's opening hit is in `BotDungeonMgrMoveGate.cpp` and stays
with that file (`remaining.md`, step 4).

What the reading had to settle, since these are written differently:

* `GoTag` has one walk for both kinds of tag; the old function had two. The point is the creature's own place without a ranged
  tag and inside the range without sight, else the point 1 yd inside the range on the bot's bearing, set on the ground.
* `End` works out the fight flag before it clears the gather flag; that rule reads only wipe, ending and the tank's life.
* The tagger flag and the wait distance are read before the fight test instead of after it. Nothing between them has a side effect.
* The step at the trail's end within 8 yd is the wait point itself (`NextTrailPoint` answers the trail's length).

## Comparison

`old-vs-new.cpp` holds the replaced conditions, transcribed, against the rules: 2,000,000 random inputs, 0 differences in 18
comparisons (`old-vs-new.txt`). For the two searches of the trail it also compares which points were asked for clearance and in which
order. It does not cover the functions' bodies (rows, motion calls, state writes): those are read, above.

## Orders

New kind `pull_chain` (`BotOrder::OrderKind::PullChain`, `ChainFields`), one open order per member and step:

| step | given | closed |
|---|---|---|
| `wait` | on the member's tick while the gather moves it; its point follows the wait point | landed: the gather ended and the member stood at the point; else cancelled |
| `tag` | to the tagger, per tag creature; fired with the ranged spell | landed: the creature fights the party or is dead; missed: given up after 15 s; cancelled: handed back, or the puller turned back |
| `stack` | to a member whose chain focus asks for the stack, target the tank | landed: the chain's fight ended; cancelled: wipe, ending, new chain |

A member's order is given and carried out on the same tick, so nothing happens a tick later than before. The controller's tick
(200 ms) only closes orders and drops records 10 s old. The kind makes no bot busy for another lane (`BusyForOtherKind`, unit test) and is no chat line.

`stack` directs the member's choice of target, which `BotAI::ChainFocusPick` makes from the anchor; the order records it and does not
move the member.

## State

The order records and the lane's clock are the controller's (`PullChainState`). The chain itself is still the member `Run::Chain`, of the
lane's type `BotPullChain::State`; the controller holds it, since it holds the run. It is not a party state of the lane yet:
139 lines of `BotPullApproachOrders.cpp` read it by that name, and three running slices edit that file. `BotDungeonMgr::ChainStand` and
`ChainStandKind` stay as aliases for the same reason. The chain's tables and loaders (`BotDungeonMgrData.cpp`) are step 1 of `remaining.md`.

## Lines touched outside the chain

| file | change |
|---|---|
| `BotPullApproachOrders.cpp` | 6 calls renamed (`End`, `RangedTagRank`, `StandAt`, `PointClear`, `PartyWait`, `TrailStep`), 3 comments that name them |
| `BotPullerOrders.cpp` | 1 call (`End`) |
| `BotAIAssist.cpp` | 8 calls (`PullFocus`, `LeftoverRuns`, `Tagging`, `IsTagger`, `FightReach` 2, `StackAnchor` 2) |
| `BotAIParty.cpp` | 2 calls (`OwnsMovement`) |
| `BotAITargetOrders.cpp` | 2 calls (`Tagging`, `LeftoverRuns`) |
| `BotAI.h` | 1 comment |
| `BotDungeonMgrTankSpot.cpp` | the two chain tests, one include |
| `BotDungeonMgrInternal.h` | five constants now read the rules, one include |
| `BotDungeonMgr.h` | declarations and `ChainState` removed, aliases, a friend |
| `BotOrderBoard.{h,cpp}`, `BotOrderEmit.cpp`, `BotInstanceController.{h,cpp}`, `BotInstanceControllerChat.cpp` | the order kind, the lane's state and tick |

Test merges (`git merge-tree`) with `slice/i1903gt` 07d96012b9c, `i1903gu` e70dbc2a9bd, `i1903gy` ff152c0468d and `i1903gz` f0bf330ffd8 give
the same number of conflicting files as 86ca3b51555 itself gives with each of them: 3, 1, 0, 4. One thing git does not show: `i1903gu` adds two calls
of `sBotDungeonMgr->ChainTagging` in `BotAITargetOrders.cpp`, which become `BotPullChainOrders::Tagging`.

## Staged party

One party, `i1903ea/den-key20.stage --suffix cg`, `.bots dungeon carry Viadokcg off` as the smoke party had it. `chain-cg.txt` is
this party, `chain-gx.txt` the smoke party of i1903gx, both by `chain.py`; seconds from the chain's `begin` row.

| row | i1903gx | this build |
|---|---|---|
| `begin` | 17 spawns, 15 added | the same |
| `stand_summoner`, `stand_plan` | stand at (4305.5, -5115.0), 170 yd, no tags | (4306.3, -5121.6), 176 yd, no tags |
| `party_approach` | 14, from 1.0 s to 13.1 s, trail points 3 to 28 | 12, from 1.0 s to 13.1 s, trail points 3 to 26 |
| `stand_turn` | 16.1 s | 16.6 s |
| first death | 62.2 s | 27.8 s |
| `regroup` | 31.5 s, after `stop` `tank_health` | 29.4 s |
| `stand` | 43.1 s, 15 fighting | 39.8 s, 17 fighting |
| end of the gather | `tank_health` at 43.1 s | `wipe` at 45.0 s |
| the fight | won by 107 s, 2 alive | **lost**, all 17 alive |
| orders | - | 4 `wait` from 0.0 s, 3 `stack` from 39.8 s; every one closed: 5 `dead`, 2 `need_gone` at the wipe |

What it shows: the gather draws, the members walk up the trail, take the stand and get their orders, and the orders close. What it does not:

* **No `tag` order was given**: this stage's stand has no tags, in the smoke party neither. The tagger is covered by reading and the
  rules' comparison only.
* No order closed as landed: every member died or the party wiped first.
* The party wiped, the smoke party did not. One run against one run decides nothing about survival. What is known of the
  first death (the Feral): in both runs it takes the stand on `stand_turn`, dashes ahead with Tiger Dash and reaches the stand alone at 22 s, the
  puller 50 to 90 yd away. In i1903gx it met the Spirit of Hunger there; here the stand lay 6.6 yd farther and it met a Territorial
  Matriarch, Keen-Eyed Strikers and Curious Yearlings, which killed it in 6 s. The stand's place (`stand_summoner`) and the moment the members take it (`stand_turn` in
  `PartyApproach`, which does not ask whether the stand is clear) are decided in `BotPullApproachOrders.cpp`, where this branch only
  renames calls. That the wipe has no other cause is not proven.

## Checks

`checks.txt`: unit tests `[pullchain]` 9 cases, 88 assertions; the whole binary 643 cases, 748227 assertions; `bot-state-teardown` 0
findings; `bot-event-log-schema` ok; `wow-sql-migration check` ok, no SQL added; boot without `Missing name`, no `DBErrors.log` line the
slice's first boot (the host's build) lacks (numbers of 6 digits and more left out). No config key is added; the slice's `bots.conf` got the
five keys its base reads (`WalkOnLeftoverSeconds`, `OverlapPullYards`, `GatherMaxCreatures`, `KeystoneForces`, `ForcesLeaveOut`).

## For `docs/bot-events.md`

`Group.controller.order` `kind=pull_chain`: `step` (`wait`, `tag`, `stack`), `chain`, `spot_x`, `spot_y` (a wait: the wait point at that moment; else the
target when the order was given), `at_point`, `age_ms`; a tag's `target_entry` and `spell` (0: a body pull). `Group.pull.chain` rows are unchanged.
