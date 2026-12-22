# i1903ho: from The Hoardmonger to Sentinel of Winter at +20

Base: slice/i1903hf with slice/i1903hg merged. Two waves of eight +20 parties staged after The Hoardmonger (`den-key20.stage` with one
`--suffix` each, then `after-hoardmonger.stage` / `-2.stage`), `Bot.Dungeon.KeystoneForces = 0`, 900 s.
Wave 1 ran 233e7d22f8b, wave 2 6c19fd65e74d. The last commit of the code, 85c9b6cda49b (shelter ring), is built, booted and unit-tested, not played.

## Result: the goal is not met

| wave | at the Sentinel | of them without a wipe | their seconds | median | wipes | deaths | Pulverize hits |
|---|---|---|---|---|---|---|---|
| i1903gt 1 | 0 of 8 | | | | 3 | 42 | 49 |
| i1903gt 2 | 2 of 8 | | 773 813 | | 4 | 40 | 57 |
| i1903hg 1 | 0 of 8 | | | | 6 | 60 | 38 |
| i1903hg 2 | 2 of 8 | | 792 856 | | 7 | 54 | 20 |
| **1** | **5 of 8** | 4 | 688 709 722 793 866 | 722 | 4 | 28 | 26 |
| **2** | **5 of 8** | 4 | 643 678 708 788 889 | 708 | 3 | 22 | 24 |

The goal is no wipe and 515-550 s: no party was that fast. Counts of one reader (`wave1903hg.py`), eight parties a wave: no rate is proven. The
waves also carry everything of i1903hf, so the difference to i1903hg is not this slice's alone. The reader counts one wipe for
wave 1's he; its deaths at 732-800 s are a second one.

## 1 The walk to route pull 21
`blocked_straight` rows: 13 in i1903hg's wave 2, 5 in wave 1, 2 in wave 2. No wipe came from the Revenants at (4500,-5490).
- Wave 1: three walks to Curious Yearling 12195043 (hb hc hg), two to The Winter Squall 12195087 (ha hh). The commit message of the second pull-walk
  commit says six; it is five.
- Wave 2: seven parties took the Frostfang pack 12195032-34 as a pull of its own there (`way_pull`), one a Revenant (ie, 572 s).
- Open: id and ih still walked straight to The Winter Squall on the last leg; the creatures in the way were of the same gather and already fighting.

## 2 The run-back through the winds' area
- `WaitBeforeRunBack` alone does not solve it. Party run 4 (slice/i1903hm) has it: 24 of its 33 Harsh Winds deaths (`run4-wind-deaths.txt`,
  `run4-wind-entries.txt`; `hw.py` counts 32) are members of a party in recovery that entered the empty area with the tank outside or
  at its edge. That starts the cycle: the shelter order comes 4.0 s before the wind for a walk of 12 to 15 s.
- The new rule (`BotShelterPlan::OpensArea`) holds those members at the edge until the tank goes in. Waves 1 and 2: nine parties ran back,
  nobody died within 120 s of the first hold (`wave*-runback.txt`).

The 33 deaths of party run 4:

| the order | deaths | covered by |
|---|---|---|
| too late for the walk, cycle opened by the run-back (22 with an order, 2 whose walk found no shelter in time) | 24 | `OpensArea` |
| the member stood on its place, outside the ellipse (wc we we, 4424,-5570) | 3 | the ring commit, not played |
| the rest: entombed tank (vc), waiting for a hazard on the shelter (vb), late walks in a cycle that ran already | 6 | no change here |

No shelter walk was refused by another mover (0 `owner.refused` rows in the 14 s before the deaths). Nobody of the 24 was fighting or took other damage, so
no pack woken on the way had a part in them.

## 3 Pulverize and the Glacial Tombs
- Pulverize 1240280 stuns. **In all eight parties whose tank died, its first death follows such a hit by 2 to 4 s**: the tank is in its own tomb when it lands, about 8 s
  after the tombs, then avoids no hit (`wave*-tank-last-seconds.txt`: every cast refused, Stagger from 3 to 14-20 % a tick).
- References: 28 casts, 3 hits, none on a tank (`ref-pulverize.txt`).
- Hits on the tank among the volleys that held it: 13 of 73, then 9 of 79 with the tank's tomb ranked first.
- `wave*-tomb-reach.txt`: with a dealer within 6 yd of the tank 5 of 38, then 1 of 34; with none 8 of 35, then 8 of 45. The order cannot help a tank that is entombed 20 to 90 yd ahead of its party.
- The healer's tombs: free after a median of 6 s (i1903hg 10.5), 28 of 87 at 8 s or more (53 of 92).

## 4 The shelter rule of i1903hg
No code change (`shelter-none.txt`).
- wa's wipe: all five members had a shelter 36 yd away and were entombed before the wind.
- i1903hg's wave 2 has 69 `none` rows. 60 lie at the area's entrance, 80 yd or more from the first shelter, and all ten Harsh Winds deaths of that wave follow
  one of them: the run-back of section 2. Party run 4's build has no such rule and has 31 of them there.
- The other nine are one party's (wf), 13 to 40 yd from a patch: there the rule did leave members without a shelter. They lost 0 to 79 % of their health and nobody died,
  so the case "the wind would kill first" is not in the data. A member below about 80 % health there would be one; an exception for it is not written.
- Waves 1 and 2: nine rows inside the area, all within 25 yd of the entrance and 80 yd or more from a shelter, nobody died.

## What the next party run must show
1. No tank stunned by Pulverize while the party stands more than 6 yd from it. **Next change**: the members are within reach before the tank tags the Avatar
   of Determination's pack, or that leg comes last in the gather.
2. No Harsh Winds death with `shelter.entry` `tank_opens`/`party_apart` in the run-back; `hold` rows with `spot_yd` below 1 and `sheltered` false near 0
   (37 of 571 in party run 4, 10 of 354 and 11 of 313 here).
3. `pull.approach` `blocked_straight` only for a boss or a leg of the gather's own fighting creatures.
4. Time: the fights fill it (3600 s of eight parties); 11 to 77 s pass between the last kill before route pull 21 and its first engagement (`wave*-gap.txt`).

## Merge note
- `BotPullApproach`: `Eased`, `Floor`, `FloorStep`, `RoundConfig`, `RoundWay`, `Round` (new).
- `BotPullApproachOrders`: `Advance` (takes the controller), `WalkWorld`, `RoundLeg`, `NavStep`, `NoteJailer`, `JailerFights`, `JailHealerReach`.
- `BotForcesOrders`: `TakeWay`, `PartyFor`, `Fetch::OfWay`, `CloseOrders`. `BotPullerOrders::LetGo` is public. `BotDungeonMgr.h`: fields `WalkLeg::Promoted`,
  `WalkLeg::MarginYd`, `PullState::WalkRoundMs`.
- `BotShelterPlan`: `OpensArea`, `OpenWaitName`, `MemberSpot`, `MEMBER_RIM_YD` (`STACK_YD` is gone). `BotShelterOrders`: `ReadState`, `EntryHolds`, `Execute`,
  `OthersOutside`. `BotShelterState::running`; `instance_den_of_nalorakk` `GetBotShelterState` reports a cycle that waits for a player.
- `BotTargetPlanner`: `Enemy::Prison`, `Dealer::Rooted`, `targetOf`. `BotAITargetOrders`: `PrisonerOf`, the kill-first ranks. `BotAIStandSpot`: the healer's reach.
- Merge of i1903hg: `BotShelterPlan.cpp` keeps both `MemberSpot` (i1903hf) and `Draws` (i1903hg).
- The slice conf got five keys the code already read: `Bot.Dungeon.KeystoneForces` (0 for these waves only), `ForcesLeaveOut`, `GatherMaxCreatures`,
  `OverlapPullYards`, `WalkOnLeftoverSeconds`.
