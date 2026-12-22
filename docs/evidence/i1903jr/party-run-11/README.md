# Party run 11: the merged landing of slice/i1903jr (item 1903, Den of Nalorakk, map 2825, Mythic+)

Build 68e4036a4b93 (running revision read back). Six +20 (va-vf) and six +24 (wa-wf) keys, stage files `../../i1903ea/den-key{20,24}.stage`.

## Checks before the run (`merge-checks.txt`)

| check | result |
|---|---|
| `./dev-loop.sh --stack i1903jr` | built and booted; `Missing name` 0, FATAL 0, ASSERT 0 |
| offline tests, new build directory `/tmp/jr-tests-2` in the builder | All tests passed (750025 assertions in 800 test cases) |
| rotation-dsl-tree, dslcheck-pool, dslcheck-siblings, dslview-kits (`SRC` = slice tree) | exit 0 each |
| `bot-state-teardown.py --ref slice/i1903jr` | 0 findings |
| `bot-event-log-schema.py --ref slice/i1903jr` | ok, 0 failing (schema v8 unchanged) |
| `wow-sql-migration check --stack i1903jr` | ok, 0 pending |
| `wow-sql-migration check --stack live` | ok; 31 world and 17 characters files pending on live; 7 drift warnings (files edited since live applied them) |
| `tidy gate --base e35382bde322 --tip 68e4036a4b93 --jobs 6` | 0 new, 73 existing, 0 suppressed; 136 of 137 translation units compared, `Player.cpp` timed out at the tip and was not compared (`tidy-gate.txt`) |

The six `Bot.Dungeon.*` keys (`KeystoneForces`, `ForcesLeaveOut`, `GatherMaxCreatures`, `OverlapPullYards`, `WalkOnLeftoverSeconds`, `GatherLearn`) were not in this slice's
`bots.conf` and were added with their comment blocks.

## Party run 11

Build 68e4036a4b93, telemetry run_id 2. Settings as in run 10 (`GatherMaxCreatures` 10, `GatherLearn` 0, `KeystoneForces` 1, `ForcesLeaveOut` 0, `OverlapPullYards` 80,
`WalkOnLeftoverSeconds` 4, `Bot.Perf.Enable` 1, `AutoLogin` 0 / 1, `ThreatCeilingAoe` 0.9), carry off (`bounds.txt`), longest `world_tick` before staging 12 ms
(`before-staging.txt`), no GM command after the keystones; the sixty bots deleted after the last key was 2500 s old (`delete.stage`, 60 ok).
Runs 8, 9 and 10 are their archived databases read by the same `readers/table.py` (`table-run*.txt`). A party's window ends at 2500 s, at completion or 15 s after its third wipe.
Six parties an arm are counts, not rates.

No key finished in time: 0 of 12 in each of runs 8, 9, 10 and 11.

### Per run and party (median; values va..vf or wa..wf)

| +20 | run 8 | run 9 | run 10 | run 11 |
|---|---|---|---|---|
| Hoardmonger killed / pulls | 6/6 parties, 6 pulls | 6/6, 6 | 6/6, 6 | 6/6, 6 |
| pulled, s | 588: 666 568 579 598 683 568 | 591: 530 590 592 704 733 536 | 632: 612 520 653 702 776 541 | 573: 595 570 721 503 539 577 |
| kill time, s | 164: 159 170 182 162 165 159 | 171: 176 161 175 164 168 177 | 167: 154 166 173 156 170 167 | 167: 157 187 172 176 163 163 |
| its death to Sentinel pull, s | 1049: 1037 1062 1007 1090 939 1173 | 795: 745 827 763 727 873 904 | 840: 733 828 852 747 1111 1300 | 701: 705 697 662 724 669 1006 |
| Sentinel parties killed (pulls); kill on pull | 3 (9); va vd ve on 1 | 3 (11); vd ve vf on 1 | 6 (6); all on 1 | 6 (6); all on 1 |
| Sentinel kill time, s | 207: 207 - - 275 155 - | 213: - - - 239 213 207 | 201: 202 189 263 207 176 200 | 190: 200 167 201 187 173 194 |
| its death to Nalorakk pull, s | none pulled | 460: vf | 535: 561 507 510 591 - - | 379: 411 372 378 399 366 381 |
| Nalorakk parties pulled (pulls); killed | 0 | 1 (1); 0 | 4 (4); 0 | 6 (12); 0 |
| least health left, % | - | vf 61 | 51 40 49 52 - - | 52 45 55 49 40 54 |
| forces (729 needed) | 748: 802 694 680 859 872 684 | 771: 707 672 685 835 907 854 | 852: 874 829 929 900 808 789 | 864: 860 842 913 867 856 888 |
| deaths | 12: 16 12 17 6 10 11 | 10: 14 12 11 10 7 7 | 8: 9 8 3 8 12 15 | 10: 8 12 8 11 12 9 |
| wipes | 2: 2 1 3 1 1 2 | 2: 2 2 2 2 1 0 | 2: 2 1 0 1 2 2 | 2: 1 2 1 2 2 2 |
| `accept` pass / fail / not measured | 40 / 78 / 27 | 54 / 94 / 1 | 56 / 95 / 1 | 60 / 96 / 2 |

| +24 | run 8 | run 9 | run 10 | run 11 |
|---|---|---|---|---|
| Hoardmonger killed / pulls | 5/6 parties, 7 pulls | 6/6, 7 | 6/6, 6 | 5/6, 9 |
| first pulled, s | 1154: 1023 1351 1116 1085 1447 1192 | 909: 736 827 1169 1168 842 977 | 938: 805 960 979 949 894 926 | 903: 1150 739 945 1266 737 861 |
| kill time, s | 269: 269 287 287 261 - 260 | 259: 255 257 232 262 319 283 | 269: 275 256 269 268 283 261 | 265: - 265 252 273 268 261 |
| Sentinel parties pulled / killed | 0 | 1 / 0 (wb) | 1 / 0 (wc) | 0 / 0 |
| Nalorakk pulled | 0 | 0 | 0 | 0 |
| forces | 555: 518 518 592 610 346 611 | 551: 579 697 446 555 547 545 | 595: 447 551 675 596 594 615 | 557: 333 557 557 481 571 575 |
| deaths | 13: 16 17 10 8 14 12 | 16: 10 5 17 14 17 19 | 12: 20 16 3 10 9 13 | 14: 18 12 15 19 12 13 |
| wipes | 2: 2 3 2 1 3 2 | 2: 1 1 3 2 3 3 | 1.5: 3 3 0 1 1 2 | 2.5: 3 2 3 3 2 2 |
| `accept` pass / fail / not measured | 38 / 19 / 58 | 61 / 29 / 29 | 58 / 38 / 29 | 58 / 37 / 30 |

Wipes of run 11, where (`table-run11.txt`, `time-limit.txt`): +20 Nalorakk 9 (va 2197, vb 2134 2389, vc 2287, vd 2127 2348, ve 2061 2337, vf 2462), before the Sentinel 1
(vf 1167, gather of route pull 20). +24 before The Hoardmonger 4 (wa 158 621, wc 138, wd 561), The Hoardmonger 4 (wa 1387, wb 1041, wc 1151, wd 1472), before the
Sentinel 7 (wb 1915, wc 2353, wd 2429, we 1596 2058, wf 1839 2260).

### Per stretch: wipes / deaths, and deaths by killing blow (`table-run*.txt`; runs 8 and 9 there)

| level, stretch | run 10 | run 11 | run 11 deaths by spell (run 10) |
|---|---|---|---|
| +20 before The Hoardmonger | 1 / 5 | 0 / 2 | melee 2 (Earthwhisper Tender 1241214 3, melee 2) |
| +20 The Hoardmonger | 0 / 0 | 0 / 0 | - |
| +20 before the Sentinel | 2 / 16 | 1 / 8 | Cryo Surge 1239871 3 (7), melee 3 (5), Rumbling Ward 1296519 1 (1), Glacial Tomb 1241464 0 (2) |
| +20 the Sentinel | 0 / 1 | 0 / 0 | - (Raging Squall 1) |
| +20 before Nalorakk | 3 / 22 | 0 / 3 | Poison Spear 1247030 2 (14), Earthquake 1247367 1 (1) |
| +20 Nalorakk | 2 / 11 | 9 / 47 | Echoing Maul 1242887 23 (6), Overwhelming Onslaught 1297793 13 (3), Spectral Slash 1255577 6 (1), Forceful Slam 1297797 3 (1), Echoing Fury 1243408 2 (0) |
| +24 before The Hoardmonger | 2 / 18 | 4 / 30 | Spirit of Hunger: Feast of Misery 1238725 7 (4), melee 6 (2); Razor Dive 1238439 6 (3); Territorial Matriarch melee 4 (6); Thornclaw Gatherer 4 (2); other 3 |
| +24 The Hoardmonger | 0 / 1 | 4 / 19 | Hearty Bellow 1235125 7, Spoiled Supplies 1234734 5, Putrid Burst 1245593 4, Toxic Spores 1234846 3 (1) |
| +24 before the Sentinel | 8 / 52 | 7 / 40 | Cryo Surge 8 (10), Pulverize 1240280 7 (5), Terra Rumbler melee 6 (3), Glacial Tomb 5 (1), Rumbling Ward 4 (1), Frigid Mauler 4 (5), Avatar melee 3 (13), Frostfang 2 (3), Glacial Revenant melee 1 (3), Winter Squall 1252825 0 (8) |

### Damage per in-combat second and enemies struck, +24 (`mc-run*.md`, `mplus-compare all --ref 26582959`)

Per spec: damage per in-combat second (distinct hostile targets damaged per 1 s bin). Reference window: fight 0-270 s; ours: key start to first wipe.

| spec | reference | run 8 | run 9 | run 10 | run 11 |
|---|---|---|---|---|---|
| Brewmaster | 408k (9.71) | 232k (3.48) | 238k (3.65) | 218k (3.24) | 236k (3.79) |
| Restoration | 76.3k (5.60) | 64.2k (2.67) | 61.6k (2.58) | 65.3k (2.57) | 61.3k (2.77) |
| Feral | 1.23M (10.0) | 432k (3.36) | 433k (3.47) | 404k (3.20) | 465k (3.76) |
| Outlaw | 794k (9.06) | 372k (2.99) | 412k (3.20) | 363k (2.97) | 410k (3.43) |
| Arms | 930k (9.78) | 501k (3.25) | 495k (3.25) | 477k (3.09) | 524k (3.53) |
| party, of the reference | 3.44M | 0.47 | 0.48 | 0.44 | 0.49 |

The window of a party that wipes early holds only its gathers: in run 11 wa and wc (first wipe at 158 and 138 s) read 0.76 and 0.68 of the reference, the four others 0.44 to 0.58.

## What of each merged part shows

| part | numbers | 
|---|---|
| ix, The Hoardmonger to the Sentinel | +20 median 840 to 701 s (runs 8/9: 1049, 795); vf still 1006 s after a wipe at route pull 20 |
| jg, the Sentinel to Nalorakk | +20 median 535 to 379 s; parties pulling Nalorakk 4 to 6, pulls 4 to 12; Poison Spear deaths 14 to 2; wipes on the stretch 3 to 0 |
| jh, members' way to the stand | member-seconds held by a standing creature 103 to 2 (`jh-away.txt`); `way.round` seconds at the Keen-Eyed Strikers 11000579/11000585: one party, 494 s, to none (`jh-ends.txt`); members' deaths to melee with the tank alive 1 and 1 (`jh-deaths.txt`, route pulls to 12) |
| jd, the Sentinel at +24 | not measured: no +24 party pulled it. At +20 kill 201 to 190 s; tornado touches 2 to 7, `arena_walk_in` turn-backs 36 to 48, second-pair Shivercore alive at 113.7 s 2 of 6 both (`sentinel-rows.txt`) |
| iw, the first gather and the Starvation Effigy | +24 first gathers with a death 2 of 6 to 0 of 6 (`gather-bins.txt`); share of damage on the Effigy at +24, Brewmaster / Feral / Arms / Outlaw 1.7 / 1.6 / 2.0 / 2.5 to 1.9 / 1.5 / 1.6 / 2.2 % (`effigy.txt`) |
| enemy timings (run 10's build) | Healing Breeze first after engage 13.37 s both runs (retail 12.13); Earthwhisper Tender swings a second 0.225 (retail 0.225) (`casts-11.txt`, `melee-11.txt`) |

## Worse than run 10

| number | log lines | cause |
|---|---|---|
| +24 The Hoardmonger: 6 of 6 pulls killed, 1 death, to 5 of 9 pulls, 19 deaths, 4 wipes | `hoardmonger-trace.txt`: deaths 118 to 331 s into the pull; e.g. wa Kukokarn 209.1 s at 90 %, Hearty Bellow 86 % at 210.3, dead at 211.1; wb Tuflashor Spoiled Supplies 64 % and 71 % in 2.2 s; wc Kukokarn Bellow 71 % then five ticks, dead at 175.5; wd Kukokarn two Supplies of 54 and 57 %. `ic-wave.txt`: the cooldown order per bellow | not traced. Large hits (last section of `hoardmonger-trace.txt`: the same sizes and times on kill pulls and run 10), damage taken and healing in the first 150 s (50 to 57M both runs), healer mana per 30 s (`mana.py`) and cooldown casts do not differ between the wiping and the killing pulls. wb wiped on its first pull with no earlier wipe |
| +24 before The Hoardmonger: 2 wipes, 18 deaths to 4, 30 | `time-limit.txt`: wa 158 s; wc gather at 98 s (route pulls 5, 6, 8, Effigy 3 extra, first death Arms, Spirit of Hunger); wa gather at 558 s and wd at 520 s (route pulls 13, 14, neighbor 4, Effigy 3 extra, first death Restoration, Spirit of Hunger) | not traced |
| members turned back after the stand 92 (1269 yd) to 122 (1720 yd) | `jh-turned.txt`: hazard escape 31 to 49, posture 24 to 31, `UpdateCasterEscort` 11 to 14 | not traced to a merged part |
| +20 Nalorakk 2 wipes, 11 deaths to 9, 47 | `nalorakk-trace.txt`: deaths at about 99, 140 and 152 s in both runs; Echoing Maul, Overwhelming Onslaught | more pulls (12, 4); no pull of either run killed it, least health left median 50 and 50.5 % |
| +20 deaths a party 8 to 10 (total 55 to 60) | the Nalorakk row | follows the pulls above |
| +24 forces 595 to 557, Sentinel pulled 1 to 0 | `table-run11.txt` | follows the Hoardmonger and earlier wipes |
| +20 `accept` fail 95 to 96; pass 56 to 60 | `accept-20.txt` | not read |
| server update time p95 / p99 10 / 24 to 23 / 418 ms, longest `world_tick` median 580 to 886 ms | `update-time.txt`, `tick` archive | host load up to 75 (run 10: 38): other slice stacks, and this run's test build and tidy gate in its first 17 minutes; not attributed |

Better than run 10: +20 all six parties pull Nalorakk (4) and reach it 156 s sooner after the Sentinel; Hoardmonger to Sentinel 139 s shorter; +20 forces 852 to 864;
party damage per in-combat second 0.44 to 0.49 of the reference.

## Server

`Missing name`, FATAL, ASSERT 0 after the run; no restart. `DBErrors.log` has 3 `Deadlock found` lines that the previous boot's file lacks.

## Raw

`../RAW-WINDOWS.md`.
