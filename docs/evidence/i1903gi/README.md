# i1903gi: why the parties fight 3-4 creatures at a time

Offline work on party run 1. No party ran on this code: every "after" is a replay of the recording or a simulation. The learned spike is taken as one creature's (run i1903gf's fix).

## Changes

1. **The next pull joins a fight on the healer's mana for that fight**, not on the 95% `ready` line of a party out of combat. The mana after the projected kill, at 0.35% a second, keeps 25%.
   `forced` no longer refuses: the projection answers for the fight as it is. New bound: 11 creatures in an overlapped fight, each counted by the share of its health it has left. The tank's walk is in the projection.
2. **A gather's stand keeps clear of a patrol near the stand**, not only of one within 120 yd of the tank that plans it.
3. `Group.pull.leftover` rows with `result: refused` carry every false condition, or each next pull's reason, with the values read.

## The Spirit of Hunger 245855 of route pull 7

- It is a waypoint patrol (path 24585500), not a linked pack. The guide's stand (4303,-5033) is 22 yd from the path's north end (4316,-5015), so the Spirit walks into the fight at 56-65 s of the key.
- The stand is meant to move off such a patrol (`BotPatrolOrders::WatchOf`), and the gather's projection to count it (`Joiners`). Both looked only within 120 yd of the tank. The gather is planned at the gate (4350,-4951), about 165 yd from the Spirit.
- Control: te planned the same stand from nearer and moved it 25 yd. Its Spirit first fought at 216 s, 129 s after the stand. No +24 party moved this stand.
- `spirit_when.txt`, +24, 16 others, recorded gather time:

| | kill | first member ends | healing needed |
|---|---|---|---|
| Spirit from the start | 139 s | 5 s | x2.65 |
| at 10 s (the reference) | 139 s | 15 s | x2.65 |
| at 30 s | 139 s | 35 s | x1.8 |
| at 42 s (recorded) | 139 s | 47 s | x2.05 |
| clear of it | 128 s | none | x0.7 |

- The projection finds no arrival time at +24 that everybody lives through, so the gather stays without it and really clear of it. At +20 every case lives and the Spirit stays in the gather.
- The projection is harsher than the recording here: no recorded member was killed by the Spirit within 10 s of its joining. In ua-ue one member died before it joined; every other death before 200 s came after.

## Lost target-seconds (`lost.txt`, against 9 creatures, a party, key start to route pull 12 dead)

| cause | +20 (2185) | +24 (3410) |
|---|---|---|
| recovery after deaths, fighting or not | 24% | 36% |
| overlap fits, a condition refused | about 27% | about 23% |
| carried packs next, nothing to bring | 14% | 10% |
| nobody fights, other | 9% | 9% |
| next pull farther than 80 yd | 9% | 8% |
| healer hold | 8% | 4% |
| walks and gather walks | 10% | 6% |
| overlap rightly refused | 0% | 5% |

## The overlap's conditions (`overlap.txt`)

Seconds in which each was the only false one, and what the next pull's question would then have answered:

| | +20 | +24 |
|---|---|---|
| asked | 1910 | 2941 |
| healer mana under 95% | 877: 212 fit, the rest had no pull to bring | 885: 109 fit |
| forced fight | 107: all fit | 273: 166 fit |
| all other conditions together | 92: 19 fit | 95: 11 fit |
| none false | 289 | 342 |

Reach: 100 and 120 yd gain nothing in the simulation, so it stays 80.

Members die in large fights the projection expects them to live through: with 12 or more creatures and everybody alive, 25 of 40 such windows at +20 had a death within 30 s, against 2 of 43 with 6-11 (`hazard2.txt`). That is the reason for the bound.

## Before and after

`sim.txt`, 100 samples, no deaths' delay or wipes simulated:

| | route pull 12 dead | nobody fights | expected deaths |
|---|---|---|---|
| +20 before / after | 224 / 220 s | 42 / 31 s | 1.8 / 1.8 |
| +24 before / after | 392 / 352 s | 62 / 32 s | 2.0 / 2.0 |

`replay.txt`, the rule asked at each recorded second:

| | overlaps, before / after | members dying within 30 s of an ask |
|---|---|---|
| run 1, +20, 6 parties | 5 / 16 | 0 / 0 |
| run 1, +24, 6 parties | 9 / 16 | 1 / 2 |
| held out, +24, 18 parties | 88 / 104 | 3 / 3 |

The replay's "saved" column does not take off the longer fight of two packs: use the simulation's seconds. The bound of 11 changes nothing in the simulated times at 80 yd; it guards against the hazard above.

## Later gathers and other sets of packs

- With one creature's spike, every +20 decision takes all that is offered. At +24 route pulls 10-12 give mostly 13 of 17. The small ones left (ub 378 s, ue 441 and 491, uf 468, 485 and 830) are refused for the pack of route pull 11 with the Spirit, in parties whose learned healing fell after wipes (`later.txt`).
- That pack (Spirit, Gatherer, two Tenders) and route pull 12 (two Gatherers, two Tenders) are each survivable with the rest, not together. Matriarchs, Yearlings and lone Gatherers only add targets (`sets.txt`).
- Another set is hardly better: 10, 11's Matriarch pack and 12 is 14 creatures instead of 13. The best split of 10-12 takes 173 s of killing, route order 178 (`split.txt`). `Choose` is unchanged. All of 10-12, as the reference takes it, ends a member at 30-52 s in the projection.

## Why the first gather lasts 119-140 s

- Full damage starts about 10 s after the stand (0.8-3.6 M/s in the first 10 s, the reference 9.5): 60% of the pack is near the tank only after 2-10 s, and in ta, tb and ua some dealers are 50-145 yd from the tank at the stand (`opener.txt`, `first.txt`). The reference's stand is taken as 37 s, so part of this is definition.
- The Spirit joins at 56-65 s, after the cooldowns.
- Deaths: ub, uc and ue fall to 0.3-1.9 M/s from 50-70 s on.
- The reference has 4 alive at 70 s and its next pack at 80 s. Five of the six +24 parties have 6-13 alive at 70 s and bring nothing: mana, `forced`, or route pull 10 beyond 80 yd.

## Not changed

- From route pull 12 to the boss (320-460 s a party, the reference 51 s) most time goes to offerings and carried packs, which no overlap can fill.
- Healer hold between pulls: using the fight's mana rule there gains nothing in the simulation.
- Not shown: a run in which the moved stand and the new overlaps happen.
