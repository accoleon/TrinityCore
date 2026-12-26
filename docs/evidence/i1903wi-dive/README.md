# Razor Dive, Feast of Misery and the second gather's Starvation Effigy

Den of Nalorakk +21, route `log-22980036`, from the entrance to second 250 (the first two gathers). Two waves of 28 parties at once.

**Verdict: fail.** The second wave has 1 death in 28 plays, but its time is 1.6 s later than the older sets' median, and the first wave, which the server did not keep up with, has 44 deaths and is not voided.

**Build.** Both waves: the code of e64793601df on `slice/i1903vt` 785b22bfa96 (wave 2 ran 7fc1e9d64de, which adds evidence files only).
Wave 1 ran with `MapUpdate.Threads = 4`, the default and the setting of the older sets of 14 parties. 28 parties saturated the four threads (`map_update_dungeon` 362 % of a core, sampled world tick 362 to 773 ms while the first gather was fought).
Wave 2 ran on a recreated slice with `MapUpdate.Threads = 8`, the older sets' threads a party. That setting was chosen after wave 1 was read.
No group without the change was played: the code has no switch for it. The comparison is with four older sets of 14 (i1903vq wave 1 and 2, i1903vx, i1903vn), called "older" below.

| check | wave 1 | wave 2 | older, 56 keys |
|---|---|---|---|
| deaths to the second gather's end | **44 in 13 keys** | 1 in 1 key | 11 in 7 keys |
| falls below 25 % a party minute | 0.962 | 0.203 | 0.261 |
| first pull to the second gather's end, median | 225.0 s, 22 of 28 cleared | **178.8 s**, 28 cleared | 177.2 s |
| second gather's first effigy, median life | not read (the reader mixes both gathers there) | 8.5 s, max 14.6 | 10.6 s, max 38.6 |
| server stalls of 1 s | 14, in 14 keys | 0 | |
| world tick, samples: median, p95, max | 58, 662, 773 ms | 15, 77, 128 ms | i1903vq wave 1: 1, 30, 262 ms |

Wave 2 against older: keys with a death p 0.26, falls a minute p 0.35, length p 0.63, effigy life p 0.039 (`tables/measure-wave2.txt`; Fisher, permutation of the keys). **Fewer deaths are not shown**, a shorter effigy life is.
One more member of wave 2 died at second 190 (ve), 6 s after its second gather was cleared: outside the window.
Of wave 1's 44 deaths 31 lie within 10 s of a gap of 1 s or at a sampled tick of 200 ms and more; without them 13 stay. The server was slow for the whole wave: a Razor Dive's ticks came 1.1 to 1.6 s apart (p90) instead of 1.0 (`tables/pace-wave1.txt`), and the members cast
half as often in the first gather. Its other 13 deaths are no clean measure either.

## Core side: no missing target rule (`tables/core-wave2.txt`)

| wave 2 beside the 9 logs of +20 to +22 | logs | ours | ratio |
|---|---|---|---|
| members struck a Feast, mean | 5.0 | 4.3 | 0.86 |
| Feast again after | 26.7 s | 26.8 s | 1.00 |
| Feast, taken a hit | 16.9 % | 14.4 % | 0.85 |
| Razor Dives a party | 15.1 | 11.5 | 0.76 |
| Dive, hits and interval | 11, 1.00 s | 11, 1.00 s | 1.00 |
| Dive, taken a hit | 16.5 % | 15.4 % | 0.93 |
| Dive at the healer | 26 % | 22 % | 0.85 |
| under a Feast and bleeding | 23 % | 26 % | 1.13 |
| ticks with both, a Feast | 0.69 | 0.95 | **1.38** |

The last row is out of 0.75 to 1.33. Against the 20 logs of +18 and above both overlap rows are (17 %: 1.53; 0.52: 1.83). Neither the script nor the DB2 shows a rule behind it; no spell was changed.
Feast before reductions (22.5 % against 14.4 %) is not comparable: ours is logged after part of the reductions.

## Party side

Crowd control is no gap. The largest difference was the first Starvation Effigy of the second gather: it lived up to 39 s, its Insatiable Hunger took 15 % maximum health a stack, and the members that died in da and dg had 25 to 40 % of theirs left.

1. **The tank's rotation struck the pack beside the stand from 18 to 33 yd** (Death's Caress), while its pull lane waits until it is 12 yd from the place. The Spirit came out, cast on the way and planted the effigy behind the stand.
2. **While the pack goes first in the burst no dealer had the effigy as a target**, not the Elemental that reached it from its place either (`LeavesPack`): in da, dk and yc the first order came 9.6 to 10.3 s after the summon.
3. **A melee dealer never joined during the burst** when a ranged one reached the effigy.

| | older | wave 2 |
|---|---|---|
| Spirit's pack woken by coming near, not by a strike | 13 of 56 | 28 of 28 |
| Elemental's first order later than 5 s | 5 of 54 | 2 of 24 |
| effigy lived over 14 s | 11 of 56 | 4 of 28 |

Which of the three carries the shorter life was not separated. Orders 2 and 3 are not shown on their own.

## The ten deaths

| death | reached by |
|---|---|
| vq da 150, da 165, dg 148, dg 157, dg 174 | 1, 2, 3 (stacks of the far effigy) |
| vx yg 126 | 2, 3 in part: 15 % of its maximum was gone and the last tick was 3 % |
| vq ci 114 | not reached: a Dive 46 to 58 yd from the healer, Astral Shift on cooldown |
| vn pm 186 | not reached: sent on a gate errand at 52 % health with a Dive and a Feast running |
| vn pb 103 | not reached: the Rogue ran 91 yd from the healer with a Dive |
| vx yc 95 | not reached: Rotten Ground 1297701 |

## Deaths

`tables/deaths-wave2.txt`, `tables/deaths-wave1.txt`: second, wall clock, killer, health, distances, what stood ready, Forbearance, tick.
Wave 2, vg 98 s: the Holy Paladin, Razor Dive 83 % and Rotten Supplies 17 %, 78, 100, 32 % health 6, 4 and 2 s before; nothing stood ready, no Forbearance. It cast Blessing of Protection on the Warrior 2.4 s before while it bled itself at 32 %.

## Not proved

- That fewer members die: p 0.26, against older sets that ran with 14 parties and four map threads.
- Why four effigies of wave 2 (qm, vn, qb, qg) still lived 14.4 to 14.6 s. They stood 14 to 34 yd from the tank 8 s after the summon, and the Elemental dealt 62 to 97 % of the damage to them.
- `off_walk_first` (the stand's pack drawn before Gatherer 11000603) goes with most far effigies of the older sets, but the median lives of the two orders do not differ clearly. Left as it is.

`readers/` ran beside unpacked copies in a work directory: `readers/run readers/NAME.py FILE.sqlite`.
