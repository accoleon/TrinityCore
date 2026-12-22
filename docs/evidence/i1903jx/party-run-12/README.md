# Party run 12: slice/i1903jx (Den of Nalorakk, map 2825, Mythic+)

Build c4502c9a05e (running revision read back). Six +20 (va-vf) and six +24 (wa-wf) keys at once, stage files `../../i1903ea/den-key{20,24}.stage`. Added against run 11's build:
Nalorakk against the stored kills and the talent, passive and creature-armor corrections of the five specializations. Settings as in run 11 (`GatherMaxCreatures` 10,
`GatherLearn` 0, `KeystoneForces` 1, `ForcesLeaveOut` 0, `OverlapPullYards` 80, `WalkOnLeftoverSeconds` 4, `ThreatCeilingAoe` 0.9, `Bot.Perf.Enable` 1, `AutoLogin` 0 / 1),
carry off (`bounds.txt`), `world_tick` max 26 ms before staging (`before-staging.txt`), the drivers of run 11 (`readers/`), no other GM command after the keystones.
Checks before the run: `merge-checks.txt` (all pass; tidy 0 new; it analyzed 24 of the 571 files that include the 2 changed headers, its cap). After the run: `Missing name`,
FATAL, ASSERT 0, no restart (`setup.txt`). The sixty bots were deleted after the last key was 2500 s old.

## Keys

- **+20: 5 of 6 completed, 0 in time** (limit 1920 s): va 2378, vf 2419, vc 2400 s by 2500 s; vd 2536 and vb 2543 s before the bots were deleted. ve pulled Nalorakk at 2610 s
  and was 87 s into the fight, nobody dead, when the bots were deleted (`run12-extra.txt`, `encounters/enc26.txt`; its `wipe` result is the deletion).
- **+24: 0 of 6**; no party pulled the Sentinel of Winter.

## Runs 9 to 12: median, then va..vf or wa..wf

A party's window here ends at 2500 s, at completion or 15 s after its third wipe (`table-run*.txt`); runs 9 to 11 are their tables in `../../i1903jr/party-run-11/`.


| +20 | run9 | run10 | run11 | run12 |
|---|---|---|---|---|
| Hoardmonger pulled, s | 591: 530 590 592 704 733 536 | 632: 612 520 653 702 776 541 | 574: 595 570 721 503 539 577 | 596: 560 558 693 575 616 634 |
| Hoardmonger killed on pull | 1 1 1 1 1 1 | 1 1 1 1 1 1 | 1 1 1 1 1 1 | 1 1 1 1 1 1 |
| Sentinel killed on pull (s from the key start) | - - - 1 (1833) 1 (1987) 1 (1824) | 1 (1701) 1 (1704) 1 (1941) 1 (1812) 1 (2232) 1 (2209) | 1 (1657) 1 (1621) 1 (1756) 1 (1589) 1 (1543) 1 (1940) | 1 (1763) 1 (1906) 1 (1787) 1 (1896) 1 (2091) 1 (1800) |
| Nalorakk pulls / least health left % | 0 / - 0 / - 0 / - 0 / - 0 / - 1 / 61 | 1 / 51 1 / 40 1 / 49 1 / 52 0 / - 0 / - | 2 / 52 2 / 45 2 / 55 3 / 49 2 / 40 1 / 54 | 1 / killed 1 / killed 1 / killed 1 / killed 0 / - 1 / killed |
| Hoardmonger kill time, s | 172: 176 161 175 164 168 177 | 166: 154 166 173 156 170 167 | 168: 157 187 172 176 163 163 | 190: 188 210 197 187 192 189 |
| its death to Sentinel pull, s | 795: 745 827 763 727 873 904 | 840: 733 828 852 747 1111 1300 | 701: 705 697 662 724 669 1006 | 857: 784 930 681 939 1078 773 |
| Sentinel kill time, s | 213: - - - 239 213 207 | 201: 202 189 263 207 176 200 | 190: 200 167 201 187 173 194 | 207: 230 209 215 196 204 205 |
| its death to Nalorakk pull, s | 460: - - - - - 460 | 536: 561 507 510 591 - - | 380: 411 372 378 399 366 381 | 412: 412 441 413 386 - 395 |
| forces (729 needed) | 771: 707 672 685 835 907 854 | 852: 874 829 929 900 808 789 | 864: 860 842 913 867 856 888 | 850: 842 870 849 835 850 867 |
| deaths | 10: 14 12 11 10 7 7 | 8: 9 8 3 8 12 15 | 10: 8 12 8 11 12 9 | 2: 2 1 3 8 9 1 |
| wipes | 2: 2 2 2 2 1 0 | 2: 2 1 0 1 2 2 | 2: 1 2 1 2 2 2 | 0: 0 0 0 1 1 0 |

| +24 | run9 | run10 | run11 | run12 |
|---|---|---|---|---|
| Hoardmonger pulled, s | 910: 736 827 1169 1168 842 977 | 938: 805 960 979 949 894 926 | 903: 1150 739 945 1266 737 861 | 1046: 990 1074 1255 1111 1019 729 |
| Hoardmonger killed on pull | 1 1 1 1 1 2 | 1 1 1 1 1 1 | - 2 2 2 1 1 | 1 1 1 2 2 1 |
| Sentinel killed on pull (s from the key start) | - - - - - - | - - - - - - | - - - - - - | - - - - - - |
| Nalorakk pulls / least health left % | 0 / - 0 / - 0 / - 0 / - 0 / - 0 / - | 0 / - 0 / - 0 / - 0 / - 0 / - 0 / - | 0 / - 0 / - 0 / - 0 / - 0 / - 0 / - | 0 / - 0 / - 0 / - 0 / - 0 / - 0 / - |
| Hoardmonger kill time, s | 260: 255 257 232 262 319 283 | 268: 275 256 269 268 283 261 | 265: - 265 252 273 268 261 | 291: 287 286 272 295 306 314 |
| its death to Sentinel pull, s | 1344: - 1344 - - - - | 1196: - - 1196 - - - | - - - - - - | - - - - - - |
| Sentinel kill time, s | - - - - - - | - - - - - - | - - - - - - | - - - - - - |
| its death to Nalorakk pull, s | - - - - - - | - - - - - - | - - - - - - | - - - - - - |
| forces (729 needed) | 551: 579 697 446 555 547 545 | 595: 447 551 675 596 594 615 | 557: 333 557 557 481 571 575 | 518: 601 600 501 428 480 536 |
| deaths | 16: 10 5 17 14 17 19 | 12: 20 16 3 10 9 13 | 14: 18 12 15 19 12 13 | 14: 17 10 14 15 15 12 |
| wipes | 2: 1 1 3 2 3 3 | 2: 3 3 0 1 1 2 | 2: 3 2 3 3 2 2 | 2: 3 1 2 3 2 2 |

Nalorakk kill time at +20 in run 12: va 203, vb 196, vc 200, vd 253, vf 223 s (reference 223 s at +24). No run before had a kill.

## Seconds of each stretch at +20 beside the reference (26582959, +24)

| stretch | reference | run 9 | run 10 | run 11 | run 12 |
|---|---|---|---|---|---|
| key start to The Hoardmonger's pull | 270 | 591 | 632 | 574 | 596 |
| The Hoardmonger | 238 | 172 | 166 | 168 | 190 |
| to the Sentinel's pull | 411 | 795 | 840 | 701 | 857 |
| Sentinel of Winter | 224 | 213 | 201 | 190 | 207 |
| to Nalorakk's pull | 280 | 460 (1) | 536 (4) | 380 | 412 (5) |
| Nalorakk | 223 | - | - | - | 203 (5) |

`run12-stretch.txt` (runs 11 and 12, +20 medians): damage per in-combat second 1.77 to 1.66M (first stretch), 0.79 to 0.70 (Hoardmonger), 1.63 to 1.48 (to the Sentinel),
0.76 to 0.70 (Sentinel). To the Sentinel: in combat 541 to 621 s, out of combat 166 to 237 s.

## Deaths and wipes per stretch (deaths by spell; run 11 in brackets)

| level, stretch | run 11 wipes / deaths | run 12 wipes / deaths | run 12 by spell |
|---|---|---|---|
| +20 before The Hoardmonger | 0 / 2 | 0 / 1 | Thornclaw Gatherer melee 1 |
| +20 The Hoardmonger | 0 / 0 | 0 / 0 | - |
| +20 before the Sentinel | 1 / 8 | 2 / 13 | Cryo Surge 1239871 5 (3), Avatar melee 4, Frigid Mauler 2, Rumbling Ward 1296519 1, Pulverize 1240280 1 |
| +20 the Sentinel | 0 / 0 | 0 / 1 | Raging Squall 1 |
| +20 before Nalorakk | 0 / 3 | 0 / 5 | Poison Spear 1247030 5 (2) |
| +20 Nalorakk | 9 / 47 | 0 / 4 | Echoing Maul 1242887 2 (23), Spectral Slash 1255577 1 (6), Echoing Fury 1243408 1 (2), Overwhelming Onslaught 0 (13) |
| +24 before The Hoardmonger | 4 / 30 | 3 / 25 | Feast of Misery 1238725 9 (7), Razor Dive 1238439 5 (6), Thornclaw Gatherer melee 4, other 7 |
| +24 The Hoardmonger | 4 / 19 | 2 / 14 | Hearty Bellow 1235125 5 (7), Spoiled Supplies 1234734 4 (5), Toxic Spores 1234846 4 (3), Putrid Burst 1245593 1 (4) |
| +24 before the Sentinel | 7 / 40 | 8 / 44 | Pulverize 11 (7), Frigid Mauler 8 (4), Avatar melee 7 (3), Glacial Tomb 1241464 5 (5), Winter Squall 1252825 4 (0), Cryo Surge 4 (8), Frostfang 2, Rumbling Ward 2, Glacial Revenant 1 |

## The Hoardmonger at +24

6 kills in 8 pulls (run 11: 5 in 9), one kill a party. wd and we wiped on their first pull (287 and 292 s) and killed on the second. Deaths, s into the pull: kill pulls 178,
213, 300, 197; wipes wd 116, 251, 275, 286, 287 and we 117, 254, 260, 280, 292 (`run12-extra.txt`). Of the 14 deaths two fall in 194 to 216 s (197, 213), against run 11's cluster there.
Kill time 265 to 291 s; ten of the 14 deaths are in the two wiped pulls, eight of those after 250 s.

## Damage per in-combat second and enemies struck, +24 (`mc-run12.md`; runs before from run 11's README)

| spec | reference | run 9 | run 10 | run 11 | run 12 |
|---|---|---|---|---|---|
| Brewmaster | 408k (9.71) | 238k (3.65) | 218k (3.24) | 236k (3.79) | 233k (3.97) |
| Restoration | 76.3k (5.60) | 61.6k (2.58) | 65.3k (2.57) | 61.3k (2.77) | 64.0k (3.01) |
| Feral | 1.23M (10.0) | 433k (3.47) | 404k (3.20) | 465k (3.76) | 473k (4.09) |
| Outlaw | 794k (9.06) | 412k (3.20) | 363k (2.97) | 410k (3.43) | 383k (3.59) |
| Arms | 930k (9.78) | 495k (3.25) | 477k (3.09) | 524k (3.53) | 451k (3.73) |
| party, of the reference | 3.44M | 0.48 | 0.44 | 0.49 | 0.47 |

Pressed Heroic Strikes per Mortal Strike, Overpower and Execute (`heroic-strike-source.txt`): 0.108 (+20 0.117, +24 0.099); reference 0.080, pool 0.072, run 9 0.179.

## Parties that stand still (feature `carry`, type `round`, result `hold`; `run12-extra.txt`)

No whole party stood. Every hold is one to three released members on the way back:

| place | nearest spawn | parties, rows, s from the key start |
|---|---|---|
| (4250, -5610) | 12195024 (Curious Yearling) | wb 81 rows 2016-2482; we 24 rows 2405-2449; wc 21 rows 2144-2173; wf 4; wa 2; vd 2; ve 2 |
| (4260, -5050) | 11000518 | wd 24 rows 556-568 |
| (4180, -5110), (4160, -5150) | 11000565 | vf 1 row (gate use), wd 1 row (follow) |

## What each merged part shows

| part | numbers |
|---|---|
| Nalorakk against the stored kills | +20: 6 parties pulled, 5 killed on the first pull, the sixth cut off; deaths on Nalorakk 47 to 4, Echoing Maul 23 to 2, Overwhelming Onslaught 13 to 0, wipes 9 to 0. +24: not measured (no pull) |
| creature armor | median non-crit hit at +20, run 11 to 12: melee swing 8847 to 7828, Mortal Strike 67136 to 56648, Overpower 67868 to 58629, Dispatch 57806 to 51694, Sinister Strike 11004 to 9942, Keg Smash 14899 to 13006; bleeds and fire unchanged (Rip 19721 to 19628, Rake 16162 to 16337, Breath of Fire 848 to 844) (`run12-stretch.txt`) |
| talents and passives | pressed Heroic Strikes a use 0.179 (run 9) to 0.108 |

## Worse than run 11

| number | cause |
|---|---|
| +20 fights and trash longer: Hoardmonger 168 to 190 s, Sentinel 190 to 207 s; +24 Hoardmonger 265 to 291 s; Arms 524k to 451k, Outlaw 410k to 383k | the creature-armor correction: physical hits 10 to 16% smaller, bleeds and fire unchanged (`run12-stretch.txt`) |
| +20 Hoardmonger to Sentinel 701 to 857 s | in combat +80 s (armor). Out of combat +71 s: vd and ve wiped on the stretch (939, 1078 s); vb, with no wipe (930 s), has 45 s and 56 s without damage at about (4490, -5525) with no row of the tank (`run12-gaps.txt`): not traced |
| +20 before the Sentinel 8 to 13 deaths, 1 to 2 wipes (vd Avatar of Determination, ve Glacial Revenant); Poison Spear deaths 2 to 5 | not traced |
| +24 The Hoardmonger first pulled 903 to 1046 s, forces 557 to 518 | damage per in-combat second to the pull is equal in `run12-stretch24.txt` (1.49, 1.52M), out of combat 257 to 303 s: not traced |
| +24 before the Sentinel 7 to 8 wipes, 40 to 44 deaths | not traced |

Better than run 11 besides Nalorakk: +20 deaths a party 10 to 2 and wipes 2 to 0; +24 Hoardmonger pulls wiped 4 to 2 and its deaths 19 to 14; `accept` +20 pass 60 to 78, fail 96 to 81
(`accept-20.txt`); +24 pass 58 to 40, fail 37 to 19, not measured 30 to 58 (fewer pulls reached).

## Server

Update time over the run p50 1, p95 12, p99 91 ms (run 11: 23 / 418 p95 / p99), median of the windows' longest `world_tick` 218 ms (886), host load median 19, max 71.

## Raw

`../RAW-WINDOWS.md`.
