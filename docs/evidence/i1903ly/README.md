# i1903ly: the gather projection for the Blood Death Knight group

Code work, no party ran. 386 stored gathers (i1903ks, i1903kt, i1903ky, i1903jx; 337 judged: no boss, not a reset without a death) and the gathers of two logs
(nMqTCFLx9XH31vG6#14, Blood; 26582959, Brewmaster) replayed offline through `BotGatherProjection.h`, base and tree (`replay.txt`, reader `readers/replay.py`).

**i1903kt did take the whole first gather** (its setting was 0): 17 creatures at +20, projected 10 to 14 percent, a death in five of six. The older projection
allowed the 15 and was wrong about them; the setting of 10 hid it.

## Before and after

| | gathers, with a death | expected deaths before, after | right calls before, after |
|---|---|---|---|
| Blood +20 (before the class corrections) | 54, 27 | 10.4, 22.9 | 34, 39 |
| Blood +24 (before) | 38, 25 | 6.8, 19.5 | 20, 33 |
| Blood +20 (i1903kt, after them) | 6, 5 | 1.4, 3.8 | 2, 5 |
| Brewmaster +20 | 109, 6 | 14.2, 18.3 | 84, 97 |
| Brewmaster +24 | 130, 36 | 32.6, 38.8 | 81, 93 |
| **all of ours** | 337, 99 | 65.3, 103.5 | **221 (0.66), 267 (0.79)** |
| Blood log +24 | 8, 0 | 1.3, 2.4 | 5, 6 |
| Brewmaster log +24 | 3, 0 | 0.8, 1.5 | 2, 1 |

Right: taken (chance at most the limit) and nobody died, or refused and somebody died; each side with its own limits (0.25 and 0.20 beside a fight before, 0.40 and
0.32 now). The constants are fitted on these same gathers; halves of them give 1.2 to 1.9 (tank) and 10.7 to 13.1 (others), the groups 3.2 and 0.7, 16.8 and 9.2 (`fit.txt`).
The share of right calls flatters both: taking every gather gives 238 (0.71), and with the old limits the tree has 234. What improved is the order and the size of the chance (`ranking.txt`):
of a gather with a death and one without, the first has the larger chance in 0.65 of the pairs before and 0.86 now. With the constants of the other group alone, right calls are
71 of 98 for Blood (56 before) and 172 of 239 for the Brewmaster (165 before); the rows of who fights come from the same archives, so none of this is a test on unseen fights.
The tank's constant is the least certain: 18 of the 99 first deaths are tanks.

**Not taken with the log's own numbers: 2 of 8 gathers**, 644 s (15 creatures, 48 percent) and 1352 s (7, 57 percent). Taken: 22 s (15, 30), 125 (9, 19), 513 (15, 24),
950 (6, 28), 1277 (5, 29), 1567 (5, 7). Gathers beside a boss are not judged. The rates of the Grizzled Warbringer 245146 and the Terra Rumbler 241876 on that group rest on under 60 creature-seconds.

## The wrong terms

| term | was | is | source |
|---|---|---|---|
| what kills | square of the loss, healing not counted | square of the loss beyond the healing, with its scatter | per unit of the loss the tanks died at 0.03 to 1.04 by group (`hazard.txt`) |
| scatter | none | each creature's blows on their own: the deviation grows with the root of the creatures | Blood 0.80 to 0.93, Brewmaster 0.56 to 0.62 at 2 to 17 creatures (`kits.txt`) |
| tank | Brewmaster's reach 0.37 and heal 9.5 percent of the party's damage for all | `bot_gather_tank` by specialization and key | own heal of Blood: 0.47 of the raw damage + 0.052 of the party's, R2 0.87; the log 0.48 and 0.025 (`ownheal.txt`) |
| entry rows | learned with the raw damage of whichever tank fought | learned over `raw_share` | raw over the rows: Blood 0.60, 0.60, 0.66, log 0.66; Brewmaster 1.5 to 1.7. Divided by it every entry agrees within about 15 percent across ours (`entries.txt`) |
| Holy Paladin | 414k a second from its model rate | 0.25 of its health (250k) | most over 20 s: median 250k in i1903kt, 287k the log's highest |
| others' loss | the rows' whole | 0.64 to 0.73 of it | `kits.txt` |
| cooldowns ready | a further factor of 0.14 for 90 s, 0.25 under haste | only the faster kill | the likelihood is best with none of the factors |
| arrivals | whole way at 8 yd a second: 57 s | less the range of the tank's gather ability a leg: 27 to 30 s | i1903kt stood at 24 to 27 s |
| major cooldowns | of the old group; the healer's and tank's counted | Shadow Blades, Ascendance and others added; damage dealers only | spell list |

Kill time was not wrong at size: 98 percent of the projection at 17 creatures, damage 3.3 M/s at 13 and 4.7 at 17 against n^0.45 (`curve.txt`). No gather is larger than 19: 20 to 26 creatures are extrapolated.
External and group cooldowns, stops and kicks: a ready group cooldown shows no effect of its own; the stops and kicks stay the cast clock's.

**The limit 0.40 is a choice to confirm.** The old 0.25 stood for more than it said: gathers it gave 15 to 25 percent lost a member in 42 percent of the cases. On the new scale the right calls are flat from 0.35 to 0.45 (148 of 175 alone).

Unmeasured tanks (66, 73, 104, 581): rows from Ignore Pain and Frenzied Regeneration, no other healing; `raw_share` and `spread` are Blood's, as a tank without deferral. They weigh 60 s, so the first fights move them. A healer without a row keeps its model rate.

## The reference route for our group (`route.txt`, nothing left over from the gather before)

+20: all pulls of every gather but two: the first ends at pull 4 (12 creatures, 34 percent; pull 5 would make 41), pull 33 waits for 32.
+24: 1-2 (4 creatures, 13 percent; pull 3 would make 41), 6 (pull 7 40.3), 8, 9, 10-13 (17; pull 14 46), 16-20 (23; pull 21 56), 22 forced (57), 23-24 (10), 25-26 (5; pull 27 57), 29, 30 forced (49), 32 (14; pull 33 88), 35.
At +24 three refusals lie within a point of the limit (pulls 3 and 7) or rest on one thin row (30, 33: 245146).

## To read in the next party run

`Group.pull.capacity` `decide` of chain 1010: `candidates`, `refused` (`pull.pack:entries:reason`; `chance_41%_over_40%_damage`, `gather_max`, `overlap_size`, `not_killed`, `behind`), `tank_spec` 250, `healer_spec` 65,
`tank_raw`, `tank_reach`, `tank_heal_taken`, `tank_heal_dealt`, `tank_spread`, `other_reach`, `other_spread`, `proj_draw_s` against `draw_s` of `outcome`. `tank_own` is gone. `learn` shows what moved; `Debug.startup.gather_incoming_load` counts `tank_rows` and `healer_rows`.

Tests: the gather file ran with a small stand-in for Catch2's macros, 37 cases, 156 checks, 0 failed; the full suite was not run.

Readers: `fights.py` and `reffights.py` write the gathers from the unpacked archives; the base header is `BotGatherProjection.h` of 72f3f1fc1ea, as WORK/base.h.
