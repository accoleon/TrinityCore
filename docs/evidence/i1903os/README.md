# Seven causes of set i1903on, on 13 full keys at +20

One wave on build `93d275e8ab08`, telemetry run 2, the set of i1903on: 8 keys of route `blood`, 1 each of 23320902, 23351536, 24953478, 2 of 24460440.
The branch also holds i1903oq (creatures' steps, saving cooldowns) and i1903or (Holy Paladin): a change in times or deaths is that of all three together.

| route `blood` | ba | bi | bk | bf | bm | bg | bl | bj |
|---|---|---|---|---|---|---|---|---|
| finished, s (limit 1920) | 1621 | 1768 | 1770 | 1773 | 1777 | 1786 | 1804 | 1814 |
| deaths | 0 | 1 | 1 | 0 | 2 | 1 | 1 | 0 |

8 of 8 timed (i1903on 7), 3 with no death (3), 6 deaths (15). Median time 1775 s (1742), slowest 1814 s (1935).

| other routes | this set | i1903on | i1903oj |
|---|---|---|---|
| 24953478 | 1650 s, 0 deaths | 1591 s, 0 | 1619 s, 0; 1657 s, 1 |
| 23351536 | not timed, 8 | not timed, 4 | 1891 s, 1; 2095 s, 7 |
| 23320902 | not timed, 3 | not timed, 8 | not timed, 10 and 2 |
| 24460440 | not timed, 13 and 11 | not timed, 19 and 16 | not timed, 13 and 5 |

First gather of 24460440: the tank lives at 130 s in 0 of 2 (dead at 81 and 88 s); i1903oq 5 of 10.

| cause | count, i1903on -> this set | |
|---|---|---|
| 1 a throw towards resting creatures | creatures woken in blood 1 -> 0; members thrown off the ledge, 13 keys, 11 -> 2 | fixed |
| 2 the immunity for the Sentinel's circle | Divine Shield spent at the pack before him 2 -> 0; empty circles in blood 2 of 47 -> 3 of 48 | the hold works, the circles are not fixed |
| 3 two bearers' drops | pairs under 11.5 yd 2 of 48 -> 0 of 44, least 10.3 -> 13.8 yd | fixed |
| 4 an Echo's reach | touches, 13 keys, 8 -> 0; the new refusal answered once | none left; the rule explains at most a part |
| 5 members struck away from the tank | four mechanisms, none changed | open |
| 6 Harsh Winter after its caster's death | ticks 347 -> 0; bm's tank stood in Anti-Magic Shell as the Squall died, the case that failed | fixed |
| 7 Pulverize on the tank in its tomb | 3 -> 3 | open |

These counts are small and come from one wave a side.

The empty circles of cause 2, with the shield not on cooldown each time: bk 1116 s, the Paladin's order refused for range after 4 s; bl 1075 s, 36 yd from the
storm's eye as the party walked in; bl 1079 s, the tank stunned
13.5 yd from its centre on the way, its order refused and the storm's own order taking it back; no other member got one, the Paladin at 87 to 100 %
health 15 yd from it among them. Why the planner passed it over is not traced.

The six deaths of `blood`: bk 913 s and bg 1164 s, area damage of the ridge's pack (Cryo Surge, Rumbling Ward, Glacial Tomb) and three Raging Squalls;
bl 1079 s, the two Rime Detonations above; bm 1101 and 1103 s, healer and Shaman at 0.7 yd/s 17 and 22 yd from the storm's eye, source not found;
bi 1538 s, the Shaman on a navmesh island at (4953, -4856) with no path to the cover 55 yd away.

Creatures' steps: 61 evades with the party alive against 21 in i1903on. 49 of them ended within 5 s at full health and 12 after longer or with damage,
all of those on routes 24460440 and 23351536 after a wipe or a lost gather. In `blood` 5 creatures did (none in i1903on), each let go at full health
within 2 s near where it stood, before it reached a member. No step is seen to cause one; that a step never crosses a wall is checked by the code's own path
and sight test only, not by this set.

World tick (`tick.txt`, longest of each sample, ms): median 2.7 (3.3), 95 % 16.0 (14.9), most 21.1 (19.9).

## Files
- `tables/rules.txt`: every count above for both sets. `deaths.txt`, `times.txt`, `circles.txt`, `checks-by-key.txt`, `checks.txt`, `play.txt`, `staging-check.txt`.
- `readers/`: `rules.py`, `drops.py`, `throw.py`, `fights.py`; `tr.py`, `ev.py`, `hits.py`, `evd.py` read one key; `loghoard.py`, `lognanea.py` read the logs.
