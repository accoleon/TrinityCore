# Party run 1 of the combined Den tree

Twelve parties at once, one wave, build 1f42f23b4155 (code of 46e7b81656d, no code change): six at +20 (ta-tf, `den-key20.stage`),
six at +24 (ua-uf, `den-key24.stage`). Telemetry run_id 50 (`RAW-WINDOWS.md`). No GM help after the keystone.
Times are seconds from the key's start; "median (lowest-highest, n)" where a spread is given. The time limit is 1921 s.

Checks before the wave: `sixteenth-round.check` 13 of 13, `Missing name` 0, telemetry of all twelve, key level 20 or 24 in every party.
World update time in the wave: median 1 ms, p99 7, highest 58 over 314 samples (`update-time.txt`); twelve parties do not distort the fights.

## 1. Acceptance: fail at both levels

| | finished | checks pass / fail / not measured | file |
|---|---|---|---|
| +20 | 0 of 6 | 42 / 71 / 29 | `accept-20.txt` |
| +24 | 0 of 6 | 23 / 36 / 59 | `accept-24.txt` |

`mplus-compare all` for +24: `compare-24/report.md`. Damage per second in combat is 0.47 of the reference (Feral 0.32, Outlaw 0.49,
Arms 0.56, Brewmaster 0.60, Restoration 0.74). With seven or more targets it is 0.82-1.32 of it: the parties fight 3.4-3.8 targets a
second where the reference fights 9-10. The missing damage is mostly pack size, not the rotation in a pack.

## 2. The clock per party

`ledger-20.txt`, `ledger-24.txt` (every stand with creatures and deaths), `boss-pulls.txt` (every boss pull), `clock-party.txt`.

| party | fight / recovery / idle s | deaths | wipes at | Hoardmonger pulled: result | Sentinel of Winter | forces of 729 |
|---|---|---|---|---|---|---|
| ta +20 | 1720 / 295 / 517 | 19 | 1173 1395 2525 | 692: killed 881 | 2387: wipe, 51% left | 653 |
| tb +20 | 1846 / 81 / 578 | 27 | 62 1864 | 948: killed 1129 | - | 668 |
| tc +20 | 1542 / 493 / 334 | 16 | 328 723 1775 | 1094: killed 1274 | - | 544 |
| td +20 | 1842 / 111 / 467 | 15 | 323 1810 | 869: killed 1049 | - | 689 |
| te +20 | 1762 / 0 / 559 | 10 | 2305 | 911: killed 1091 | 2179: wipe, 22% left | 739 |
| tf +20 | 1748 / 109 / 497 | 12 | 1902 | 615: killed 788 | 1746: wipe, 46% left; pulled again 2106, recording ends in it | 625 |
| ua +24 | 1356 / 682 / 359 | 17 | 1186 1531 1780 | 1017, 1294, 1666: 47, 38, 71% left | - | 284 |
| ub +24 | 1141 / 524 / 264 | 24 | 80 1150 1374 | 996, 1245: 43, 52% left | - | 279 |
| uc +24 | 1097 / 893 / 195 | 19 | 103 1215 1381 | 1017, 1288: 34, 70% left | - | 284 |
| ud +24 | 1380 / 649 / 366 | 17 | 1319 1564 1813 | 1221, 1449, 1682: 61, 56, 64% left | - | 328 |
| ue +24 | 1319 / 807 / 233 | 37 | 111 1216 1637 | 1102, 1453: 73, 38% left | - | 323 |
| uf +24 | 1603 / 362 / 374 | 22 | 1469 1818 2100 | 1340, 1596, 1930: 55, 32, 45% left | - | 316 |

Every +24 party ended at its third wipe (`WipeMaxRecoveries` 2). A wipe costs 215 s from its first death to the next pull (median, n 20),
a death without a wipe 101 s (n 21) (`reader-output/all-18e-recov.txt`).

Beside the simulation (i1903fq): The Hoardmonger dead at +20 1070 s (788-1274, n 6) against 626; key done 1689 s at +20 and 2370 s at
+24, never reached here.

Beside the earlier +24 recordings (`readers/earlier.py`; all archives exist). Only `i1903dd` run 5 (build 88f03e2f28f, 18 parties) is a
run from the key's start to the boss:

| +24, key start to the boss | i1903dd run 5 | this run |
|---|---|---|
| Hoardmonger pulled | 1088 s (965-1502), 15 of 18 | 1059 s (996-1340), 6 of 6 |
| deaths before it, per party | 6.0 | 10.8 (3 to 26; ue alone 26) |
| parties wiped before it | 6 of 18 | 3 of 6 |

The time is the same within the spread, and six parties cannot separate the deaths and wipes. The merged gather, route and walk changes
bring no measurable time at +24. Other recordings have no pull to compare: `i1903cz` run 7 (c4a84280941, 18 parties: 10.1 deaths, 13
wiped, none at the boss by 2139 s), `i1903df` 2 (82392636316, 9 parties: 7.8 deaths, 5 wiped) and 3, `i1903dg` 2, 3 (65051267945) and
5, 6 (56d5cef59e1), `i1903dd` 3 (b8da00ee6b4), `i1903dn` 3 (ed2138d920a); the `i1903dj` runs 4-9 were staged at the boss. None holds a +24 kill.

## 3. Each change against its trace

Verdicts: works / nothing / differs / not reached. "a / b" is +20 / +24, six parties each unless named. Files are in `reader-output/`
(`20-`, `24-`), `trace-20.txt` and `trace-24.txt`.

| from | number | expected | measured | verdict |
|---|---|---|---|---|
| fq | walks by a travel ability | 5 or more a key | 300 / 160 in all | works |
| fq | `pull.add` within 5 s of a dash | 0 | 8 / 1 | differs |
| fq | overlap at route pull 17 or later | present | 3 in ta, 1 in td, none in four / - | differs at +20 |
| ex | `overlap` rows, then `joined` | several a party | 6 then 5 / 2 then 2, all parties together | differs |
| ex | deaths within 30 s of an overlap | not more | 0 / 1 | works |
| ex, ff, merged | route pull 12 dead | 340-446 s | 458 (n 2) / 607 (472-768) | differs |
| ex, ff, merged | Hoardmonger pulled | 551-709 s | 890 (615-1094) / 1059 (996-1340) | differs |
| eg | share in combat to the boss | 0.85 | 0.74 / 0.78 | differs |
| eg | loot window / walk to pack / healer hold, s | 5 / 25 / 20 | 5 / 34 / 59; 4 / 22 / 28 | loot works, hold differs |
| ep | incense uses; errands | 12 a gate; none by the tank | the same | works |
| et | forces and penalty rows; completion | chain; one a key | present; none | rows work, completion not reached |
| ed | first Bloodlust | 45 s at most | 43-169 / 27-47 | differs in five of six at +20, works at +24 bar one at 47 |
| ei, edits | potions before the key and at the first stand | one each | the same | works |
| eh | Pummel refused 215 | 0 | 0 | works |
| er, ej | Bladestorm strikes, span; Killing Spree period | 10, 4.5 s; 310 ms | 10, 4.16 s; 312 ms | works |
| dp | Healing Tide Totem heals a cast | above 10 | 17 / 27 | works |
| dq | endangered member gets a Healing Wave | 0.4 | 0.15 / 0.19 | differs |
| dq | deaths with a Healing Wave on the member | a third | 0 of 15 / 0 of 8 | nothing |
| dq | dispel share in endangered seconds | 0.05 at most | 0.01 / 0.03 | works |
| ds | Touch of Death a minute | toward 0.41 | 0.52 / 0.39 | works |
| ek | Deep Wounds tick | 7.4k | 9.7k / 7.8k (before 4.97k) | works |
| em | Effigy distance; delay to the cast | 11-12 yd; 2.0 s | 5.0 yd; 2.1 s | distance differs, delay works |
| en | trash, farthest member over 35 / 40 yd | below 10 / 3.5% | 15.0 / 11.0%; 8.7 / 6.1% | differs |
| en | boss: tank distance; farthest over 40 yd | 20 yd; 10% | 17, 14 yd; 6% | works |
| eb | Vessel barrier on five members | every use | 42 of 98 / 32 of 74 | differs |
| ev | Spoiled Supplies throws on one member | 3 | 3 | works |
| ev | first pulls with a death in the first channel | 1 in 6 | 0 of 6 / 1 of 6 (uf, 77 s) | works |
| ew | first Ravenous Bellow `fresh`, cooldowns to the second | `fresh` | 4 of 6 / 1 of 15 | works as written, but at +24 one bellow exceeds a member's health and nothing is held for later (below) |
| ez | Clearcasting lost; Shreds a minute outside Incarnation | 0.1; 25.5 | 0; 21.6 / 22.4 | first works, second differs |
| fc | bellows apart; pile order | 40.1 s; bone, meat | 40.1 s; bone, meat | works |
| fe | `tank_at` rows | present | 187 / 233 | rows present; the spots at Frostspike not read |
| eu | `chain_most_health`, `pack_most_health` | present | 564, 469 / 76, 159 | works |
| eu | seconds with 1-2 alive before the boss | lower than 43-54% | 37% / 44% of the fight (`ex-clock`) | lower at +20, nothing at +24 |
| ff, fu | parties that engage patrol 11000565 | under 7 of 18 | 4 of 6 / 5 of 6 | differs |
| ff, dt | parties that engage 11000593 | 1 of 18 | 6 of 6 / 6 of 6 | nothing |
| ff | opening carry: `boss_pull_failed` | none | 5 / 1 | differs at +20: pack woken early |
| fd | Shiv; Soothe | casts with effect | 21-27 verified; 59, 30 casts, none verified | Shiv works, Soothe not shown |
| fi | first gather at route pull 12 | 17 | +20: 17, 17, 2, 2, 2, 9 | differs (defect A) |
| fv | first gather at +24 | 13 | 16 in five, 4 in uf | differs |
| fi | `party_heal_limit` | near 245k | mostly no value | nothing |
| fi | lost gathers of 8 or more | 1 in 4 at most | 3 wipes and 12 resets of 26 / 2 wipes of 5 | differs |
| fv | `casters_overrun` only with three casters | 3 | also with 2 | differs |
| fn | of the finished casts, ordered but not carried out in time | clearly below 56% | 21% / 40% | works |
| fn | finished Earth Bolts | lower | 163 of 621 / 87 of 508; interrupted share 0.61, reference 0.83 (+24) | below the reference |
| fg | Unleash Life spent on Chain Heal or Healing Wave | most | 202 of 312 / 145 of 230 | works |
| fg | Sudden Ambush, free bites without 1244483 | near 0.30 | 0.55 / 0.48 | differs |
| fk | tank alive at 100 s of The Hoardmonger | alive | 6 of 6 / the tank is the first to die in none of 15 pulls | works |
| fl | overlap at route pulls 19-21 | two a party | in ta and td only / - | differs |
| fp | majors held; Arms ceiling holds | some | 8 / 2 | works, rare |
| fm | estimate over the landed hit, Arms, no reduction | 0.92-1.09 | 0.96 / 0.91 | works |
| fr | hits under Fortifying Brew; maximum health under Rallying Cry | 0.80; x1.17 | 0.80, 0.81; x1.19 | works |
| fr | both reported as verified casts | yes | 0 of 31, 0 of 36 / 0 of 41, 0 of 35 | nothing: the effect is there, the verifier misses it |
| ft | first to die has used its defensives | yes | Survival Instincts, Cloak, Impending Victory or Astral Shift ready in most of 15 first deaths | differs |
| i1918e | battle resurrection of a dealer | works | 16, 16 waits; 24, 18 raised | works |
| i1918e | revival after The Hoardmonger's death | near (4252,-5284) | (4252,-5284) | works |
| i1918e | first death to next pull, wipe / no wipe | 155 / 94 s | 215 / 101 s (before 214 / 101) | nothing |
| i1918e | `since_wipe_s` at the hold's end | below 90 | 106 (82-183) / 90 (51-192) | differs |
| fj | a raid cooldown at four of six bellows, the last included | one each | +24: two at the first, one at the second, none at the third | differs (below) |
| dv | Sentinel's first casts and the 63.1 s cycle | 7.0, 13.0, 25.2, 50.6 | 8.3, 14.4, 25.7, 51.2; 63.1 | works |
| dv | Winter's Shroud completes | 0-3 | 5348k damage taken over three pulls, reference 0; 67 casts for 38 | differs |
| fh, fo | Glacial Torment three targets, never the tank; dispel order | - | 3 parties; not read per cast | not judged |
| dw, fh, ey, eo | Nanea, Nalorakk, the waits to them, 1297792 | - | no party got there | not reached |

Not measured, no working reader or no reading done: ef (its readers need pickles kept only in its slice), fd `plan_ref.py`, dt
`trash17.py` (file missing), fc `ours_soaks.py` (finds no soak order; cause not known), cz `capacity2.py`, dy's second defensives, eq, el,
ec, i1903ee, ej's Rage, i1918c, i1918d's order rows, fa, fw.

## 4. What costs most

### +24, six parties

| # | cost | cause | kind |
|---|---|---|---|
| 1 | 15 of 15 Hoardmonger pulls lost, 71 of 136 deaths, 15 of 18 wipes (recovery median 666 s a party) and the key | raid cooldowns run out before the third bellow | not fixed by ew, fj, ft |
| 2 | 65 deaths before the boss (3 to 26 a party); 3 of 6 parties wiped at 80-111 s | first gather of 16 creatures; five parties chose it, three wiped, the one that chose 4 lost nobody in it | made worse is not shown: earlier +24 runs wiped 6 of 18 |
| 3 | 22 deaths within 15 s of the member's own revival, 15 of them in ue | defect B | new, i1918e |
| 4 | 312 s idle a party (195-374), 44% of the fight at 1-2 creatures | overlap opens twice in six parties | ex, fl, fq do not take effect |

The Hoardmonger at +24: a Ravenous Bellow lands 2.1-2.4M on a member of 1.1-1.9M maximum health, over 10 s with its bleed (`bellows.txt`).
The plan's weight (2.3-2.7M) agrees, so the first bellow is rightly not `fresh`: Spirit Link Totem and Rallying Cry go at 4-5 s in most pulls,
Healing Tide Totem at 44-51 s, and none is ready for the bellow at 89-93 s. First deaths: 7 of 15 to a Hearty Bellow at 90-129 s, 3 to a Ravenous Bellow at
49-91 s, 4 to Spoiled Supplies at 76-116 s, 1 to Earth Bolt with a bellow. A raid cooldown stood in 2 of the 15. The party's damage leaves
the boss at 52% (32-73) at the wipe. At +20 the bellow lands 1.5-1.7M, and all six killed on the first pull in 173-190 s, faster than the +24 reference (237 s).

### +20, six parties

| # | cost | cause | kind |
|---|---|---|---|
| 1 | 1088 s (958-1506, n 3) from The Hoardmonger to the Sentinel; three parties never arrive; 48 deaths | The Winter Squall (15), Avatar of Determination (12), Glacial Revenant (9); damage held at the Glacial Tomb (defect C) | not reached by earlier runs |
| 2 | 36 deaths and four wipes before the boss in tb, tc, td; ta, te, tf had 0-1 | tb at the first gather of 17; tc and td, held to 2 creatures by defect A, wiped later: cause not read | A is new |
| 3 | three Sentinel pulls lost at 137, 142, 200 s, 13 deaths; no Bloodlust before 80 s | Raging Squall, Winter's Shroud and Fractured Shivercore damage that the reference does not take | first measured here |
| 4 | 507 s idle a party (334-578) | healer hold 59 s, walks 34 s, few overlaps | not fixed |

### Defects

- **A. One party's bad gather sets the learned hit for all parties.** `BotGatherCapacity.cpp:1363-1371` sums the damage of every creature of
  one entry on one member; `BotGatherProjection.h:260-263` reads the sum as one creature's hit. After ta learned 1.65M for Thornclaw
  Gatherer 241813 at 120 s of its key (the keys start 0-238 s apart), tc, td and te were forced to 2 creatures ("survival 0.0") and tf to 9; at +24 uf fell from 16 to 4. The rows are shared by
  the server and saved, so these parties are not independent and a second wave on this database starts from the wrong rows
  (`learned-rows-after.txt`). From `slice/i1903fi`, e6767970c65.
- **B. A wipe releases the dead into a pack that still stands.** `BotRecoveryRules.h:154-155` releases as soon as the party counts as wiped; the
  entrance is beside the first pack, and the raised member dies again. From `slice/i1918e`, 5cc05ad9788.
- **C. The damage dealers drop the Glacial Tomb every update.** The guide says `kill_first 246591`, the target order hands it out, and
  `BotAIAssist.cpp:1273-1279` drops it because it attacks nobody; `hold_no_threat` then restarts. 54998 such rows in 370 party-seconds
  (17-141 a party) at +20. The code is older than the merge rounds.

### Halving

No number is clearly worse than the earlier +24 recordings, so no range needs halving for a regression. To test A and B by build, run the same parties on
5eeab47c0f2 (eleventh round, before fi) against 51bcdd45371 (twelfth), and 0fed8995bd5 (thirteenth, before i1918e) against 22c3b493b8c (fourteenth).

## Commands

`tools/mplus-compare/mplus-compare accept --ref 26582959 --ours DB:50 --level 20` (24), `mplus-compare all --ref 26582959 --ours DB:50 --level 24 --out DIR`;
`readers/split.sh FULL DIR` makes the two databases of one level; `readers/run-readers.sh` and `run-readers-2.sh` ran the committed scripts;
`readers/{ledger,trace}.py`, `readers/{pulls,bellows,costs,clock_party}.py FULL 50`.
`mplus-compare` calls the run ended at the third wipe "run ended"; `ledger.py` prints 0 creatures for ones met before a wipe.

Repaired in copies outside the tree only: level 24 set to 20 for the +20 database; archive paths in `pack_lib.py`, `casts.py`, dy, fd, fm and fp; fj's
import path (i1903ev's copy). Encounter 23 in `encounters.txt` (tf's second Sentinel pull) shows "wipe" because the bots were deleted; the recording ends in it.
