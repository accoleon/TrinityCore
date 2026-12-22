# i1903js: Loa Speaker Nanea 244889 at +24 (Den of Nalorakk, map 2825)

Branch slice/i1903js on slice/i1903jr 68e4036a4b9. Staging: `readers/wave.sh` (stage files `i1903ho/den-key20.stage`, `i1903ea/den-key24.stage`; `.bots afterboss`
Sentinel of Winter 3208, timer 1143 s, 554 of 729 forces, carry off, fresh cooldowns). Read until Nalorakk's pull or 600 s after the Sentinel's death.
Retail: 33 stored runs at +23 to +25 (`tables/nanea-retail-23-25.txt`), 5 at +18 to +22. Reference: 26582959.

| run_id | build | parties | what |
|---|---|---|---|
| i1903jg run 8 | 4a8d1045bb8 | 4 +24, 3 +20 with a fight | before |
| 4 wave1 | f6bfbe11da7 | 6 +24, 4 +20 | marks at the cast's begin; stopped at the redeploy, 519 to 690 s read |
| 5 wave2 | 083752f91d9 | 6 +24, 4 +20 | marks kept by instance |
| 6 wave3 | ddbf25fb48a | 6 +24, 4 +20 | the kick rule narrowed |
| 7 wave4 | ae446672c08 | 6 +24, 4 +20 | the spot kept until the landing |

## The waves

| | before | wave1 | wave2 | wave3 | wave4 |
|---|---|---|---|---|---|
| +24: Nalorakk pulled within 600 s | 2 of 4 | 1 of 6 | 5 of 6 (the sixth at 612) | 5 of 6 | 5 of 6 (the sixth at 696, a wipe at the first Warbringers) |
| +20: the same | not compared (6 of 6 in i1903jg) | 3 of 4 | 4 of 4 | 4 of 4 | 4 of 4 |
| deaths at Nanea, ten parties | 12 (4 +24 parties) | 25 | 0 | 5 | 0 |
| Nanea +24, seconds, median (all) | 117 to 164 | not comparable, wipes | 112 (110-121) | 122 (111-179) | 114 (100-117) |
| landings by members struck | 57 of 61 two | 28 of 50 two, 18 three or more | 51 of 52 two | 53 of 55 two | 51 of 51 two |
| patch 1247367 ticks, +24 | 29 | 2 | 1 | 2 | 1 |
| third totem dead after, s, median | 5.5 | 6.0 | 5.6 | 5.8 | 4.7 |
| Arc Lightning 1297778 finished of begun | 9 of 108 | 7 of 126 | 3 of 114 | 5 of 116 | 7 of 115 |

wave1 and wave2 do not tell the corrections apart one by one: 1 and 2 went in together, 3 repaired 1. Retail Nanea: 99 s (79 to 124); the reference 97 s.
Wave1 was read 519 s or more; kc never pulled her.

## Each ability, +24

| | retail (33 fights) | before (4) | wave4 (6) |
|---|---|---|---|
| Earthquake 1296722 begun, first s, gap s | 206, 6.9, 15.79 | 38, 6.0, 15.8 | 35, 6.3, 15.8 |
| members a landing strikes | two in 190 of 200; the tank in none of 268 in all stored runs | two, the tank among them | two in 35 of 35, never the tank |
| landing 1247366, taken and absorbed | 620k | 649k (1.05) | 717k (1.16) |
| patch 1247367 ticks | 21 with damage, 58 without | 29 | 1 |
| Volatile Totem 1309925 begun, first s, gap s | 108, 13.3, 31.6 | 19, 12.8, 30.8 | 18, 12.2, 31.3 |
| Volatile Flames 1309931, size; hits a minute | 264k; 44.5 | 291k (1.10); 36.1 | 288k (1.09); 19.2 |
| Lightning Bolt 1290205 begun, finished | 445, 51 | 74, 5 | 66, 0 |

Sizes and timings are within 0.75 to 1.33; Volatile Flames hits a minute are not (0.43): with all dealers alive the three totems die 1.9, 3.5 and 4.7 s after the cast
(`tables/totems-wave4.txt`), sooner than retail's, by the ticks.

## Corrections

1. **Whom Earthquake marks** (`den_of_nalorakk.cpp`, `earthquake_targets.h`). Retail strikes exactly two players, never the tank, and in 174 of 181 landings in a row
   nobody twice running. Ours drew two at the cast's end, the tank included, so all five walked at each cast. Now two are picked as the cast begins and told to the
   bots. No aura or cast for the mark was found in logs or client data: a human player sees no mark, and that the pick falls at the begin is inferred from the two walking
   out during the cast.
2. **The walk to the drop** (`BotHazardMgr`, `BotAICarried.cpp`): round the earlier patches (14 of the 29 ticks before were on that walk), the drop outside the caster's
   melee ground.
3. **Marks by instance** (`BotHazard::CastMarks`). My own fault of correction 1, seen in wave1: Nanea has the same guid in every copy of the map, so another party's cast
   replaced the marks, the bearers stopped after 0.1 to 0.4 s and three to five members were struck by one landing (18 of 50; 16 deaths).
4. **Arc Lightning 1297778** (`BotKickPlanner.cpp`): a kicker held for one Mystic's predicted cast more than 0.5 s overdue goes to the cast that runs, unless the overdue one
   costs twice as much. **No effect is shown**: 7 of 115 in wave4. Of those seven three began with every interrupt in reach on cooldown (spent on Lightning Bolts
   seconds before), three kicks were lost to range or a step-in, one kicker was held for another cast. Merge note: slice/i1903jp edits the same function (step-in choice). Wave2 ran a wider form (any cast of the same spell) that failed two existing planner tests; wave3 runs the narrowed one.

5. **The spot is kept until the landing** (`BotHazard::HeldDrop`, `BotAICarried.cpp`). Wave3, party we: a member 14.4 yd off voided a bearer's spot 0.7 s before the landing, no
   other was in reach, the bearer was let go and walked back into melee: two dead, the fight 179 s, and 95 s later the healer died to Volatile Flames with those two still away. Seen twice in wave3 (428.1 and 523.2 s), not in wave2.

**Volatile Flames far away is not a defect.** Client data gives range and radius 50000 yd; the farthest located retail victim is 47 yd away, which neither shows nor
excludes a limit. Nothing changed.

## Damage side

Reference 790k/s (Arms 260, Outlaw 223, Feral 167, Brewmaster 98, Restoration 42). Wave4 +24: 607k to 705k/s, wave2 593k to 644k/s (Arms 156-184, Outlaw 142-178, Feral 136-161,
Brewmaster 88-106, Restoration 34-49), before 524k to 605k with all alive. The rest is casts a minute, not targets or distance (`tables/casts-wave2.txt`): that is the rotation work of
other slices. Avatar and Incarnation still start up to 38 and 61 s late in some fights. Healer: `tables/healer-wave2.txt`.

## What remains

- At +24 the deaths are before her: Warbringer packs 23 to 25 (9 of wave4's 10, 7 of them party xd) and one at 27.
- Arc Lightning: predictions come 2 s ahead, its timer runs 22 to 34 s; keeping an interrupt for it needs the timer read earlier. The other cause is reach.
- Members revived at the entrance during the fight are still struck by Volatile Flames there.

Checks: `checks.txt`. Raw windows: `RAW-WINDOWS.md`.
