# Stairs, causeway and Loa Speaker Nanea at +21, second round (route `blood`)

14 parties of `blood` (`set.stage`, the stage of `i1903sq-stairs` with new names) from the end of Sentinel of Winter to the end of Loa Speaker Nanea, one
wave, on commit 351c2c3d5bb. Compared with the 14 parties of `i1903sq-stairs` and the stored logs at +20 and above. Two commits are later than the wave
and have not been measured in a dungeon: c9cd2872370 (next pack in one fight) and fe0aac3b712 (tank and healer strike the healthiest enemy).

## Result

| | asked | before | wave | |
|---|---|---|---|---|
| burst window opens at Nanea | 14 of 14 | 7 of 14 | 9 of 14 | fail |
| Nanea, median / worst s | 95 / 115 | 112.5 / 141.0 | 87.3 / 139.9 | median pass, worst fail |
| stairs and causeway, seconds of fight, median | 120 | 140.3 | 129.2 | fail |
| Warbringer dies at most 5 s after the others, stairs | all | 2 of 14, median +15.3 s | 12 of 14, median -1.1 s | |
| the same, causeway (the later of two) | all | 6 of 14, median +5.9 s | 6 of 14, median +5.4 s | fail |
| parties without a death / wipes | 13 / 0 | 11 / 0 | 13 / 0 | pass |
| Arms deaths | none with Defensive Stance free | 3 | 0 | pass |

Stairs alone: median 58.7 s after 70.1 s. Causeway alone: 72.6 s after 67.0 s, longer.

## What was wrong, and what the wave showed

1. **The damage dealers did not leave the Warbringer for last.** They name him in most of their casts once he is there. He came late: +17.2 s after the pull, logs
   +12.8 s. His Poison Spear Volley (a cast on itself that movement does not interrupt) held him 2 to 3 s; in the logs he casts it on the run, and no spell
   with the interrupt flag is ever cast moving (`tables/logs-moving-casts.txt`). `Creature::SetSpellFocus` no longer takes a focus for such a cast. He now
   joins at +14.2 s. About a second of the difference to the logs is left, cause open.
2. **The second burst window of the stairs** waited for a pack above 45 % mean health and opened at 34 to 59 s or never. It now opens at its time on what is
   left: 34 to 41 s in every party.
3. **Defensive Stance** was worn 1 to 4 % of the time, after the strikes: 2 of 235 strikes of 20 % and more fell in it. It follows the timeline now
   (`stance_due`): 132 of 158, 16 to 27 % of the time, 4 to 6 s at a time. The logs are split: eight of 15 wear it 0 to 2 % of the time, the others 4 to 40 %.
4. **Tank and healer** were ordered to the damage dealers' priority enemy. That helps where one creature is the largest, and hurts with two alike: on the
   causeway the second Warbringer has 42 % left when the first dies (31 % before) and lives 25 s more (18 s before) (`tables/causeway-pair.txt`). fe0aac3b712
   sends them to the enemy with the most health left instead. Not measured. How much of the longer causeway this explains is not proven.
5. **Nanea is not an encounter boss of the instance**, so the correction that lets a boss open the window (`Pack.Boss`) never applies to her. In the five
   long fights (127.6 to 139.9 s; the nine others 71.1 to 87.8 s) the count of the causeway pack (10 or 11) still stood, because she was pulled less than
   6 s after its last creature or beside it. c9cd2872370 counts a creature that joins long after the pack stood as the next pack once that pack is dead. Not
   measured.

## Deaths

| party | second | member | killer | what stood ready |
|---|---|---|---|---|
| b | 289.1 of the key, 106 s into Nanea | Mogruntdb, Elemental | Earthquake's ground (1247367), one tick of 673,884 at 64 % health | Astral Shift on cooldown (used 58 s before); forecast 0 % |

It finished a Lava Burst in the circle it had just dropped (`finish_cast`, `why` grace, 0.5 s left) and was 6.8 yd from the centre when the first tick came
1.5 s after the strike; the circle reaches 7.5 yd with its own reach. The same happened at 7.1 and 7.3 yd in `i1903sq-stairs` without a death.
The grace does not leave the time to get out. Open, not changed here.

## `kept_for_window`

`BotExternalPlanner.cpp` keeps an external for a raid damage window until the member is `KeptLateMs` (2500 ms) from its forecast death. In the earlier death the
forecast stood at 2.7 s when it was last read below zero for a strike in reach, and then moved. The tree of i1903si has the same rule. Not changed here; in this
wave 40 such waits with a forecast below zero cost no member.

## Files

`tables/` holds the outputs, `readers/` the scripts (`norm.py` first, then the others on its files; `dmg.py` has the split into pulls), `RAW-WINDOWS.md` the archive.
In `tables/warbringer-*.txt` each Warbringer appears twice (a second unit without damage); the end times are not affected, its `hp` sum is too high.
