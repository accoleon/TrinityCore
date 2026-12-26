# Creatures on the tank that run away from it in the second gather

Den of Nalorakk +21, route log-22980036. In the second gather creatures on the tank ran up to 20 yd away from it, toward the walk of patrol 11000565 near (4160,-5120). Base:
947d81831a8. Played: 9c128c64368. The change is in `PathGenerator`, so it reaches every unit that chases or follows.

## What the archives show

A step away: two samples of a creature on a member, 1.6 s apart at most, in which it comes 2 yd or more further from that member's old and new place; none under control, casting or
channelling (`readers/away.py`, `tables/away.txt`).

| set, seconds 15 to 240 | keys | steps away | from over 8 yd | of the running steps |
|---|---|---|---|---|
| i1903vu | 14 | 68 | 54 | 0.73 % |
| i1903vn | 14 | 18 | 17 | 0.17 % |
| i1903wb | 16 | 21 | 20 | 0.17 % |

- Two places hold most of those from over 8 yd: (4288,-5046) in the first gather (Curious Yearling, Territorial Matriarch; xd's Curious Yearling stood there for some 20 s), and the line y = -5120 to
  (4160,-5120) in the second (Spirit of Hunger, Curious Yearling, Keen-Eyed Striker, Territorial Matriarch).
- Their facing says nothing: every sample faces the target, also of a creature that runs the other way.
- No door, knockback, change of target or SmartAI row stands behind it.
- The stored logs (36, `tables/log_away.txt`): 1.06 % of the running steps, 0.52 % from over 8 yd. Their positions stand only in events, up to 3 s apart, and hold grips and knockbacks, so this share is an upper bound and
  does not tell our defect from theirs. The widest are the Keen-Eyed Striker's, 16 to 27 yd in 0.3 to 1 s: too fast for a run, they fit its Razor Dive (not checked against its casts).

## Cause

`PathGenerator::BuildPolyPath` kept the first four fifths of a chase's older polygon corridor when the target had left it, and searched only from there on. A corridor kept that way still leads over where the
target stood, and it can cross one polygon twice: the creature runs to the far corner and back, and as its place is looked up from the corridor's front, it can begin that loop again and stay at
the corner. The polygons of the slope are 20 yd wide and several share the corner (4160,-5120).

Proved with Detour on the real navmesh, from the logged places of creature and tank:

- `readers/replay.cpp` (`tables/replay.txt`): where the kept corridor and a new search part by 2 yd or more, the logged place is the kept corridor's in 204 of 233, 318 of 367 and 261 of 310 samples (i1903vu, i1903vn, i1903wb).
- `readers/one_chase.cpp` (`tables/one_chase.txt`): pn's Curious Yearling at 144 to 149 s is met to 0.0 yd on five samples by the kept corridor, and missed by up to 12.7 yd by a new search. Only 2 of 3000 replays, whose target is moved by up to 1.5 yd at random, take that way: it shows that
  the kept corridor can make this run, not that it must. xh's Keen-Eyed Striker is met at 118.5
  and 119.4 s (0.6 and 0.0 yd; a new search 6.0 and 12.2).

## Change

`PathGenerator.cpp`, `PathSearchRules.h` (`KeptCorridor`, unit test): the older corridor is kept only while both ends stand on it; else the path is searched anew from the mover.

Reach: every mover that keeps its `PathGenerator` between searches - `ChaseMovementGenerator` and `FollowMovementGenerator` of creatures, pets and players' bots in every map; random, fleeing and confused movement also, whose
next search begins at the end of the last one. The number of searches is the same, each begins at the mover. The bots' own searches took 50 us each beside 51; those of creatures are not measured apart.

## Result

16 parties from pulls 1 to 9 dead (`set.stage`, `readers/make_stage.py`: the median cooldowns of i1903wb's keys there), to second 150 of the key. Host load at the start 65: the set was started with
`--load-max 90` instead of the default 40, after a first start had waited at a load of 56 to 65 and was stopped before it staged anything; i1903wb's mean load was 60. No server stall in 16 keys. The bots were not compared with their logged players (`--no-verify`). No member died.

| check (second gather) | i1903wb | this set |
|---|---|---|
| steps away | 3, in 2 of 16 keys (i1903vu 22 in 10 of 14, i1903vn 12 in 3 of 14) | 0 of 4217 running steps; keys with one, Fisher: p 0.48 against i1903wb, 0.09 i1903vn, below 0.001 i1903vu |
| logged place, where the two rules part | 261 of 310 at the kept corridor (whole window) | 45 of 60 at the new rule |
| patrol 11000565 joined | 0 of 16 | 0 of 16 |
| the gather's damage per second, mean | 2.04M | 2.09M, ratio 1.02 (p 0.55; median 1.06) |
| damage in the first 75 s, mean | 171M | 173M, ratio 1.01 (p 0.64) |
| **the tank's damage taken per second, mean** | 184k | **205k, ratio 1.12 (p 0.09)**; first 75 s 1.11 (p 0.17) |

The tank's damage taken misses the band of 0.95 to 1.05. `tables/taken.txt`: the swings at it are 179 and 184 a key, those that land 72 and 76; the rest of the growth is the size of a hit. In the first 75 s it pressed Vampiric Blood 55233 0.06
times a key beside 0.56 and Marrowrend 195182 5.1 times beside 3.0, as a tank does that begins without Bone Shield. That points to the staged start, but no set with the old code and this
stage was played, so it is not proved. The two older sets, both from the entrance, part further: i1903vn 238k, i1903wb 184k (ratio 0.77, p below 0.01).

## Not proved

- pg's Spirit of Hunger (119 to 122 s) and xh at 114 to 118 s are not met by any replay; they end at the same corner, and the member samples are a second apart.
- That the played set improves on its base: i1903wb had 3 steps away and no wake, so 0 and 0 here do not tell the two apart (p 0.48). The cause rests on the replays, and i1903vu and i1903vn differ from this set in more than this change.
- That the patrol is woken less often. It walked in all 16 keys (`tables/patrol.txt`: the bots judged its walk as each gather began) and began no fight.
- The rest of the key, with 18 of i1903wb's 21 steps away: the stage begins after the first gather and ends at second 150.
- The cost of the creatures' searches, and other maps.

## Checks

Unit tests `tables/tests.txt` (1894 cases passed), `tidy gate --base 947d81831a8` `tables/tidy.txt`, SQL check `tables/sql-check.txt`. No SQL and no configuration key changed.
