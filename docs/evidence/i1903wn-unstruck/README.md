# Creatures the tank has not struck, and members under Razor Dive out of the healer's reach

Den of Nalorakk +21, route `log-22980036`, entrance to the second gather's end. Logs: 20 plays at +18 and above.

| set | build | keys | cleared | deaths |
|---|---|---|---|---|
| round 0 (`round0.stage`, names `q`) | bf5cdf07313 | 14 | 14 | 7 in 2 keys |
| rounds 1 and 2 (`round1.stage` names `w`, `round2.stage` names `v`) | dab510992a9 | 28 | 28 | 0 |

Round 0 failed the check, so the run was stopped, the cause read and the build changed; rounds 1 and 2 are the judged set.

## Judged set beside the logs and i1903wi wave 2

| check | logs | i1903wi | this set | verdict |
|---|---|---|---|---|
| swings of unstruck creatures at the healer, a gather (limit 0.16) | 0.12 | 0.09 | 0.21 (ratio 1.71, p 0.21 against i1903wi) | fail |
| the same at dealers (limit 0.20) | 0.15 | 0.12 | 0.07 (ratio 0.48) | pass |
| Dives with the member over 40 yd from the healer for more than 2 s | 1 of 174 | 0 | 0 | pass |
| deaths | 0 | 1 | 0 | pass |
| first pull to the second gather's end, median | - | 178.8 s | 168.4 s | pass |
| world tick median / p95 / largest | - | - | w 1 / 11 / 14 ms, v 1 / 15 / 79 ms (14:50:39); server stalls 0 | - |

`tables/time.txt` holds the time test (permutation of medians, from the first combat row: 161.2 s against 171.2 s, p 0.00015). i1903wi
played on another day with 4 map threads, this set with 8: the build is not the only difference. `tables/measure.txt` reads key `vn` as ended at 124.6 s
(a creature that died early); its second gather ended at 212 s, and the medians above use that.

All 12 swings at the healer come from one creature, the Thornclaw Gatherer that joins at 19.8 s (`tables/swing22.txt`, 8 keys, second 22 to 29). In 6
of the 8 the healer had struck it before the tank (Consecration 81297, Sacred Weapon 432616, 414448, melee).

## Round 0 deaths (`tables/round0-deaths.txt`)

- qf 120.1 s, Elemental Shaman, Razor Dive, 75 yd from the healer: out of combat the healer cast Holy Light 82326 on itself five times in a row
  (aftercare, 95 to 100 % health in four) while the tank gathered 85 yd away. Fixed by `BotAftercare::Holds`.
- qe 160 to 201 s, six deaths: the patrolling Spirit of Hunger 11000565 joined at 119.4 s when the Shaman's Void Eruption proc 1310209 reached it; two
  Spirits together happen in no other archive. The proc hold had begun at 119.15 s, 0.24 s before. Not fixed.

Raw windows: `RAW-WINDOWS.md`. Readers run with `readers/run X.py ARCHIVE`.
