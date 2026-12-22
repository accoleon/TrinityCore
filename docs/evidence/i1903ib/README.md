# i1903ib: does the tank gain anything by dragging a gathered pack out of the poison pools?

No. The stand lane is unchanged; the faults that kept melee members out of reach are fixed. Den of Nalorakk (map 2825), +24, bound 11.

## 1. The references (`refs.txt`, `facing.txt`, 8 runs, 16 gathers, 45 s from the stand)

- Every tank moves: 53-154 yd, 23-71 % of the time, mostly sideways and back, median bout 10 yd in 3.5 s.
- The moves do not lead out of the pools: over 81 bouts the pools within 8 yd of the pack are fewer at the end in 13, the same in 46, more in 22.
  The slow walk backwards out of the pools is one run's (26582959), not the group's.
- Creatures stay in front (1-8 % behind standing, 3-19 % moving), melee members are out of reach 0-1 % of the time whatever the pools, and
  cast as often while the tank moves (1.55 a second) as while it stands (1.58).
- The Warcraft Logs facing is mirrored: orientation = -facing/100 (`facing-sign.txt`: the players' own swings line up only then).

## 2. Ours (`ours.txt`, `reach.txt`, `spells-out.txt`, `replay.txt`: 30 first gathers of earlier slices)

- Path 50 yd, 45 % moving, pool ticks median 1 a gather, 3.7 % of the damage taken; throws 19.7 %.
- From one pool at the pack to four and more there is no trend in casts (1.03-1.06 a second) or in reach; none against one is about 5 %. That is all a drag could gain.
- Melee members were out of reach 20 % of the time. In 1534 of 1541 such samples a pool-free spot in reach existed: the member's spot is the fault, not the pack's place.

Faults fixed:

1. The announced pool counted 1.5 yd too large (`GroundRadius`, `den_of_nalorakk.cpp`).
2. An escape took a spot out of reach although one stood closer to the pool's edge (`ChooseReachSpots`; event field `close`).
3. A boon order sent its user back into a pool (`GroundWait`; rows `ground_wait`, `ground_clear`). Neither wave produced such a row: covered by no party run.
4. The walk to the wait point and to a boon led straight through pools (`BotAI::LegRoundGround`).
5. A member past the trail's end walked back to it (`BotPullChainRules::NextTrailPoint`). Found in wave 2, fixed after it: unit test and boot only.
   `turned-back.txt` counts members sent away from the wait point after the stand; it also holds steps of a fight near the point.

## 3. The waves (`waves-before.txt`, `waves-after.txt`, `pack-by-second.txt`)

Medians of six first gathers, 60 s from the stand. i1903hu's run 5 has the bound 17, the others 11.

| | i1903hu run 4 | i1903hu run 5 | wave 1 (faults 1-3) | wave 2 (faults 1-4) |
|---|---|---|---|---|
| melee out of reach from 10 s on, median (mean) | 16 % (19 %) | 10 % (11 %) | 10 % (9 %) | 12 % (13 %) |
| escape spots over 7 yd from every creature | 187 of 396 | 106 of 325 | 91 of 370 | 125 of 325 |
| party damage, M a second | 3.58 | 3.36 | 3.56 | 3.32 |
| pool ticks | 2.5 | 1.5 | 1 | 1.5 |
| tank's lowest health (worst) | 66 (47) | 66 (19) | 64 (57) | 67 (59) |
| others' lowest health (worst) | 50 (25) | 44 (30) | 43 (29) | 57 (1) |
| parties with a death | 0 | 1 | 0 | 0 |
| tank path, 45 s | 53 yd | 49 yd | 57 yd | 48 yd |
| hits on the tank from behind, 45 s | 2.8 % | 2.7 % | 2.8 % | 0.9 % |
| pack within 8 yd at 5 / 10 / 15 s | 54 / 94 / 100 % | 65 / 92 / 98 % | 47 / 81 / 98 % | 47 / 91 / 100 % |

Party damage did not rise, and time out of reach is lower than run 4 but not than run 5: six parties do not show a gain. Wave 2 is not better than wave 1.
Second gathers (chain 21, 10-12 creatures, 3 pools): xa, xc, xf, yb and yc lost most or all of the party there. i1903hu's run 5 reached it
with two parties and lost one. The cause was not traced.

## What the next party run must show

- `turned_back.py`: no healer or rogue sent tens of yards back up the trail after the stand (these waves: up to 87 yd).
- `waves.py`: melee out of reach from 10 s on under 10 %, party damage at least 3.6 M a second at the bound 11.
- A `ground_wait` row followed by `ground_clear` and `used`.

## Merge note

No SQL and no new `Bot.*` key. New event field `close` in `Combat.avoid.hazard`, new results `ground_wait` and `ground_clear` in `Group.boon.use`.
i1903hx and i1903hz also change `BotAIHazard.cpp`, `BotPullChainOrders.cpp` and (i1903hx) `BotPullChainRules.h`, in other functions.
`BotHazard::CLOSE_RELEASE_MARGIN` is the distance the walks keep from an area's edge.
