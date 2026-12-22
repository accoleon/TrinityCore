# A gather fought where a patrol walks into it

Den of Nalorakk (map 2825), +24. Raw rows of the traced gather: the i1903lu set. Party runs: `RAW-WINDOWS.md`.

## The traced gather (seconds from its decision; stand at 31.0)

| s | patrol 11000565 | party | what was open |
|---|---|---|---|
| 0 | (4166,-5125), walks north | (4324,-5148); chooses 9 creatures, `patrols` empty, no fight place named | name (4126,-5127), 37 yd from the walk |
| 20 | far north end, about (4165,-5076) | draws | go on, draw the last pack at its own place |
| 31 | on its way back | stand at (4147,-5129), 20 yd from the walk | 11-15 yd west |
| 35 | | (4133,-5128), clear | stay |
| 40 | passes (38-46) | back at (4143,-5125), after immobile Starvation Effigies | 11-15 yd west again |
| 87 | joins on its way back | (4153,-5117) | - |

- `BotPatrolOrders::Joiners` took the place of the pack's last creature, 11000594, which walks a path itself, and moved it to a clear
  spot nearby: nobody comes. That exact spot is computed from the rules, no row holds it. The plan used another creature,
  which was clear too, so it named no place. The tank fought at neither.
- `patrol_stand` tested two places only, beside the tank and the tank's own, both on the walk: `no_spot`.

## Where seven logged +24 runs fight (`spirits.py`; fight seconds, yards to the patrol's walk)

11000565 is fought in none of them. 11000625 is always fought at its own place; 11000504 is pulled in the first gather by six.

| log | 11000625 | mean tank place | tank to the walk of 11000565, min/max | 11000504 |
|---|---|---|---|---|
| nMqTCFLx9XH31vG6#14 (reference) | 131.5-182.9 | (4130,-5128) | 30/39 | not fought |
| Rq8vjW6TXLaMwYPA#1 | 122.2-197.9 | (4130,-5116) | 15/41 | 28.1-62.2 |
| 36Q9x2WAbDnG4rBv#28 | 131.9-190.8 | (4135,-5127) | 19/40 | 31.6-67.3 |
| 1gtpwxF3DGCTaXhP#10 | 135.4-188.6 | (4127,-5128) | 29/43 | 37.9-69.3 |
| 87RHznXKB94bpfDg#57 | 120.3-181.0 | (4129,-5122) | 25/40 | 34.0-66.2 |
| CX2H3BzaRfc6gykG#6 | 143.1-202.4 | (4128,-5126) | 26/44 | 35.8-68.0 |
| GLnc8tjfHygRvNd4#13 | 124.0-185.9 | (4130,-5125) | 22/41 | 29.3-58.7 |

A round of 11000565 is 192 yd at 2.5 yd/s with two halts of 5.3 s, about 87 s. The logs never show it, so where on its walk it
was at a given second is not known; those fights last 51-76 s.

## The dungeon's patrols (`table.py spawns.txt route.txt`; route 1)

Computed from spawns and waypoints; line of sight and other packs are not counted, so the server may find a clear place farther off
or none. "Clear": 33 yd or more from the walk. "Moved": the nearest clear point. When a gather's last pack has none, the pack before it is tried;
with none at all the patrol counts as a joiner. The wait before a gather is at most 12 s.

| patrol | pulls near its walk |
|---|---|
| 11000504 Spirit of Hunger | 1: moved 5-10; 2: moved 25; 3: moved 10-20; 4 and 9: clear |
| 11000565 Spirit of Hunger | 6: moved 15-20; 7: clear; 8: moved 5-10, one clear |
| 11000594 Thornclaw Gatherer | belongs to pull 7; 6: clear |
| 12195065 (241869) | 21: moved 10-15, one clear; 22: moved 15; 23: moved 20-25, two clear; 24: moved 15-20; 25: clear |
| 12195069 (241876) | belongs to pull 22; 21: moved 5, rest clear; 23: clear; 24: 12195063 none within 25, others moved 20-25; 25: moved 20-25 |
| 11000473, 11000485, 11000508, 11000558, 11000603 | walk 10 yd or less: treated as standing |

## Party runs (four copies each, from the entrance: the parties killed the earlier pulls themselves)

| build | 11000565 joins the fight of 11000625 | |
|---|---|---|
| f4cc6656354 | 0 of 4, 11000625 dead in all | copy 1 named an unclear place and was led 40 yd; copies 2 and 4 pulled 11000625 in a later gather than pull 6 |
| c125606d39d | 1 of 4 (copy 3); copy 1 clean; copies 2 and 4 cut off with 11000625 alive | preferred a nearer spot to the planned place |
| 11eb14608db | not run with parties | puts the planned place first again, takes the members along |

Copy 3 of the second run: the tank was 30 yd from the patrol, a member 11 yd: it had waited at (4155,-5135), the point beside the
puller, which is on the walk.

Between the runs the capacity projection also changed (first gather 13 creatures, then 16; death chance of 16: 49, then 24 percent). It learns from
earlier fights (`bot_gather_incoming`), so the two runs differ in more than the build.
