# The bots' ways at the retail noticing distance (item 1903, slice i1903hx)

Base: slice/i1903hr + i1903ht (creatures notice at 16.5 yd between centres), with slice/i1903ho and slice/i1903hu merged.

## Answers

1. **The reference tank's way** (`reference.txt`, 24 logs, `readers/refway.py` with i1903hq's `lib.py`, `geometry.py` and extracted logs).
   - Key start to route pull 12: the tank never walks round a pack of its first gather. In Rq8vjW6TXLaMwYPA#1 pulls 1 and 4 are begun by members'
     spells from range, and the tank walks along x 4321-4325, 20-23 yd from Earthwhisper Tender 11000528.
   - Tender 11000528 fights in 15 of 24 runs, a median 5.4 s after the first creature (tank 7, member 2, by itself 6). Where it does not, it is passed at 20-23 yd.
   - Pull 17 to 21: Territorial Matriarch 12195031 with Frostfangs 12195032 and 12195033 is fought on the way in 23 of 24 runs, 14 s in. The Frostfangs come by themselves
     (22 of 23), the Matriarch mostly by the tank's Thrash or melee. Pull 18 follows at 18-21 s in the same gather. Matriarch 12195022 is fought in 9.
   - Creatures it does not fight are mostly passed at 17-22 yd and more. The few passes under 10 yd are not cleaned of deaths and stealth.
2. **Margins**: see the table. They were 2, 3, 5 and 7 yd beside each other. Every walk now keeps 2 yd, 3 yd from a creature that moves.
3. **No clear way**: see `AtClosedWay` below.

**Why the first stand came at 40-46 s** (i1903ht's wave with the change): the puller held 10 s for a way to Gatherer 11000520, closed at 23.5 yd by a later
leg of the same gather, skipped it, and held another 10 s before 11000522.

## Margins beyond the aggro radius

| lane | before | now | reason |
|---|---|---|---|
| gather and pull walk (`BotPullApproachOrders`) | 7, to the creature itself 5 | 2; 3 if it moves; 1 between two packs | the walk's straying and a creature's step |
| the pathfinder's own walk of a searched way | as searched | half of the way's margin | it bends a leg up to 2 yd inside its corridor |
| guard spots, clear spots, wait points (`BotPrepOrders`, `BotPullChainOrders`), jumps, offerings, gate errands, carry walks | 5 | 2 (carry: 3 if it moves) | as above |
| member walks (`BotWayRules`) | 2 / 3 | same | the rule the others now use |
| standing spot, `ClearOfUnengaged`, path choice | attack distance + 5 | same | without the reaches this is radius + 2 |
| boss in the way (`BotDungeonMgrMoveGate`) | 5 | same | a woken boss ends the run |
| ranged pull beside a boss, pre-pull distance | 15 | same | melee spot 5, party spread 8, 2 |

Not changed: `BotRecoveryOrders::RevivalThreat` compares a distance between centres without the reaches, so it is 3 yd short.

## The change

- `BotPullApproach::Round` ends where the creature notices the puller, or in Provoke's range when it sees it. A leg does not have to reach its creature.
  It asks the floor only for the step it takes, at most 2600 a search.
- `RoundConfig::Walks`: when a corner is cut the pathfinder is asked, and a nearer waypoint is taken where its walk strays. `Spared`: the spare also holds beside a creature the walk starts at.
- `AtClosedWay`, when no way exists: the pull's own creature on the way is drawn first (`drawn_first`); others join the gather when `FitsBeside` and the bound allow it
  (`taken_along`); else the leg comes later (`defer`), is waited for only if a creature on the way walks, and is left to the next pull at once if they stand. Before anybody fights they are a pull of their own (`way_pull`).
- The walk back to the stand searches the floor too. A tag within 2 s of its cast is cast although the stand began.

## Offline (`ways.txt`, `gather_ways.txt`, `legs.txt`, `steps.txt`)

`ways.cpp` runs `Round` on the server's navmesh and vmaps. Standing creatures only, start at the centre of the pull before.

| route pull | +7 | +2, to 15.5 yd |
|---|---|---|
| 3 / 4 / 5 | none | 41 / 43 / 73 yd |
| 6 / 7 | none | 62 / 50 yd |
| 18 | none | none at any margin: through Matriarch 12195031 and Frostfang 12195033, the reference's choice |
| 1, 23 | none | none: the floor does not lead there from that start (a drop, a boss room) |

- The first gather has all four legs at 2 yd, nobody left out.
- Of 108 ways four had a leg the pathfinder walks into the margin; with `Walks` none.
- Cost: `steps.txt` has the dearest searches. Ways found take up to 2305 steps, failed ones took 3630 before the bound. In wave 2 the longest search took 0.56 ms (`wave-legs.txt`).
  That is before `Walks`, which adds about one pathfinder call a leg, and one refused leg can ask up to five searches in a tick.

## Two waves: six +24 parties each, bound 11 (`wave1.txt`, `wave2.txt`; reader `../i1903ht/wave.py`)

| | i1903ht | wave 1 | wave 2 |
|---|---|---|---|
| build | 1bace1a0f52 | 01f24923390 | 58e0a4fde5b (with i1903hu) |
| first stand, s | 40-46 | 14-19 | 16-18 |
| first gather, creatures planned | 9 in all | 9 in five, 4 in one | 9 in all |
| planned creatures left out | 2 skipped in five parties | 3 in tc (tag given up) | none |
| `skip` / `defer` rows in the window | 10 / 4 | 0 / 1 | 0 / 0 |
| pull 5 dead | 5 of 6 | 6 of 6 | 5 of 6 |
| window, median s | 249 | 207 | 207 |
| woken outside the plan, median | 2 | 1.5 | 3 |
| deaths | 14 | 5 | 6 |

- **The waves differ in more than this change.** Wave 1 started from the seed rows and learned; wave 2 has i1903hu's projection, `GatherLearn` 0 and the rows wave 1 left
  (`rows-before-wave2.txt`, unchanged at its end). Gather sizes and deaths are not compared. The stands' times and the creatures left out do not depend on the rows.
- **More creatures were woken in wave 2, not fewer.** In va, vd and vf Gatherer 11000508 and Tender 11000528 came at 24 s by a member's Venomfang Burst 1306639 during the stand, not by a walk.
  Spirit of Hunger 11000504, a patrol, came in all six.
- **vc wiped in its second gather** (8 creatures, projected chance of a death 18 percent): Feral, Restoration, Outlaw, then the tank and Arms. i1903hu saw the same of second gathers.
- `taken_along` was played twice, in vd and vf, both times Spirit of Hunger 11000518 on the way to route pull 10. Both gathers then ended on `tank_health` (44 percent).
  In both a way round the Spirit had been found and refused for the pathfinder's bend, so these were not needed: this is why `Walks` was written, after wave 2.

**Not played**: `KeptMargin`, `Walks` and the 2600 steps (built, booted, unit and offline tests only), and route pulls 6, 7 and 18 at this radius.

## What the next party run must show

| observable | expected | look again when |
|---|---|---|
| first stand after the key | 14-20 s | over 25 s |
| `pull.chain` `skip`, `tag_late` in the first gather | none | any |
| `pull.approach` `tried` with `path_enters` on all four searches | rare | `taken_along` of 11000518 on the way to pull 10 |
| route pull 18 | `taken_along` or `way_pull` of Matriarch 12195031's pack | `way_closed`, or a hold over 10 s |
| `Debug.perf.window` `pull_way` `max_us` (`Bot.Perf.Enable` 1) | under 2000 | over it |

## Needed from i1903hu

- `FitsBeside` decides `taken_along`. The creatures taken are not in the open decision's creatures, so the outcome row compares a larger fight with the smaller projection.
- The second gather of vc wiped at a projected chance of 18 percent.

## Corrections to i1903ht's set

- Tender 11000539 is not spawned on Mythic Keystone (`spawnDifficulties` 1,2,205). Its reader did not ask, so "pull 5 has no way" and the 9 yd at the stand do not hold for keystones.
- The parties of both its waves are named ca-cf; ta-tf in the README is only a label.

## Merge note

- No SQL. `bots.conf`: no new key of this slice; `Bot.Dungeon.GatherLearn` comes with i1903hu (0 in the slice for wave 2, 1 on live).
- Conflict solved in `tests/game/BotPullApproach.cpp` (cases of i1903hr and i1903ho kept). i1903ho's shelter and Glacial Tomb parts and i1903hu's logic are unchanged.
- New values: `pull.approach` result `taken_along`; `BotPerf` timer `pull_way`.
