# Party run 2 of the combined Den tree: gather hit, wipe release, Glacial Tomb

Twelve parties at once, build 0a8ec70a5684, the stages of party run 1 (`../i1903ea/den-key20.stage` ta-tf, `den-key24.stage` ua-uf). Telemetry run_id 6
(`RAW-WINDOWS.md`). No GM help after the keystone. Seconds are from the key's start; the time limit is 1921 s. Window: to the third wipe or 2500 s.
Before the wave: `boot.check` 4 of 4 (0 learned rows), `sixteenth-round.check` 13 of 13. The learned rows were deleted by migration `2026_12_21_13`, applied by the
updater at the boot. World update time: median 1 ms, p99 26, highest 332 over 394 samples (party run 1: 1, 7, 58).

**Two waves were run.** The first (run_id 5, build c15222a5c2bc, `wave-1/`) was stopped after about 1200 s: fix B did not hold in it (33 deaths within 15 s of a revival).
It confirmed fix C, and its first gathers are counted below where named. All other numbers are of the second wave.

## Result: 0 of 12 finished, as in party run 1

| | party run 1 +20 | this run +20 | party run 1 +24 | this run +24 |
|---|---|---|---|---|
| finished | 0 of 6 | 0 of 6 | 0 of 6 | 0 of 6 |
| acceptance checks pass / fail / not measured | 42 / 71 / 29 | 48 / 57 / 29 | 23 / 36 / 59 | 23 / 33 / 59 |
| The Hoardmonger killed | 6 of 6, at 1070 s (788-1274) | 6 of 6, at 1134 s (917-1344) | 0 of 6 | 0 of 6 |
| The Hoardmonger pulled | 6 | 6 | 6, at 1059 s (996-1340) | 5, at 1283 s (1003-1683) |
| Sentinel of Winter pulled | 3 | 1 | 0 | 0 |
| deaths | 99 | 101 | 136 | 95 |
| deaths before The Hoardmonger | 36 | 43 | 65 | 69 |
| wipes | 12 | 17 | 18 | 17 |
| wipes before The Hoardmonger (parties) | 4 (3) | 8 (5) | 3 (3) | **11 (6)** |
| deaths within 15 s of the member's revival, all / at the entrance | 3 / 0 | 2 / **0** | 22 / 18 | 2 / **0** |
| wipe outside a boss to the resume, median s | 208 (n 8) | **130** (n 12) | 179 (n 3) | **56** (n 10) |
| Glacial Tomb, cast to death, median / p90 / longest s | 5.8 / 16.3 / 86.3 | 5.2 / **9.5** / 25.9 | - | - |

Per party (`wave-2/ledger-*.txt`, `clock-party.txt`, `boss-pulls.txt`; the ledger's recovery also counts the time after a third wipe):

| party | deaths (run 1) | wipes at | Hoardmonger pulled: result | forces of 729 (run 1) | first gather | second gather (run 1) |
|---|---|---|---|---|---|---|
| ta +20 | 16 (19) | 102 496 1696 | 1166: killed 1344 | 476 (653) | 17 of 17 | 13 of 18 (5 of 18) |
| tb +20 | 13 (27) | 134 307 1900 | 862: killed 1035; Sentinel 1749: wipe, 44% left | 664 (668) | 17 of 17 | 18 of 18 (13 of 18) |
| tc +20 | 13 (16) | 65 503 1891 | 1120: killed 1302 | 559 (544) | 17 of 17 (2) | 13 of 18 (2 of 15) |
| td +20 | 20 (15) | 249 1436 1959 | 946: killed 1124 | 565 (689) | 17 of 17 (2) | 17 of 18 (2 of 15) |
| te +20 | 22 (10) | 1489 1798 2323 | 730: killed 917 | 633 (739) | 17 of 17 (2) | 18 of 18 (14 of 15) |
| tf +20 | 17 (12) | 262 1664 | 949: killed 1143 | 710 (625) | 17 of 17 (9) | 18 of 18 (13 of 18) |
| ua +24 | 16 (17) | 99 572 1473 | 1356: 56% left | 309 (284) | 16 of 17 | 7 of 7 (5 of 5) |
| ub +24 | 19 (24) | 89 1457 1639 | 1222, 1539: 32, 60% left | 330 (279) | 16 of 17 | 6 of 6 (5 of 18) |
| uc +24 | 18 (19) | 113 528 1757 | 1683: 76% left | 319 (284) | 16 of 17 | 3 of 6 (5 of 18) |
| ud +24 | 13 (17) | 52 483 685 | not reached | 138 (328) | 16 of 17 | 4 of 17 (5 of 18) |
| ue +24 | 14 (37) | 94 1160 1387 | 1003, 1273: 55, 60% left | 305 (323) | 16 of 17 | 2 of 8 (5 of 18) |
| uf +24 | 15 (22) | 86 476 1468 | 1283: 43% left | 284 (316) | 16 of 17 (4) | 8 of 8 (2 of 10) |

## A. The learned hit: the rows are right, the gathers that result are worse at +24

Change: `BotGatherCapacity.cpp` learns the worst 5 s of one source creature on one member. A fight is one observation and moves the row by 1/(fights + 1), at most 20
fights counted; a seed stands for 10, and a row under 3 fights is not used. The projection adds a part of the hit per further creature of the entry
(`BotGatherProjection.h` `WindowSpike`; the part is in the row, 0.18 where not measured). `hits.txt`, `hits_rules.txt`: fitted on i1903dd run 5 and i1903cz run 7, tested on party run 1.

| after each party's first gather | decisions | forced | projected death at 0 s | creatures chosen of ceiling |
|---|---|---|---|---|
| party run 1 recorded, +20 | 71 | 16 | 14 | 476 of 866 |
| party run 1 recorded, +24 | 27 | 17 | 17 | 116 of 279 |
| the same decisions replayed on this branch, +20 | 70 | 0 | 0 | 800 of 824 |
| the same decisions replayed on this branch, +24 | 28 | 3 | 0 | 209 of 303 |
| this run, +20 | 42 | 0 | 0 | 484 of 560 |
| this run, +24 | 23 | 1 | 0 | 167 of 249 |

The replay (`decisions.py`, `decisions-run1.txt`) rebuilds the recorded ceiling in 66 of 110 decisions; the others differ by leftover creatures and the route. It was not run on the
old rule, so its "before" is the recording. The three decisions still forced project a death at 4-5 s, on Gatherer + Spirit + Tender.
In the recording the weakest member of the forced decisions is Saedraglia, the Outlaw.

What the gathers then cost (`outcomes.py`: a wipe between the decision and 15 s after the outcome):

| +24, 14 or more creatures | gathers | with a wipe | deaths |
|---|---|---|---|
| party run 1 | 4 | 3 | 51 |
| first wave of this run | 6 | 6 | 69 |
| this run | 6 | 6 | 35 |

At +24, 8-13 creatures: 4 of 8 with a wipe (party run 1: 0 of 1). At +20, 14 or more: 6 of 22 (2 of 12). **The false 0 s limit kept the parties on small pulls. Without it the rule passes gathers
that the parties lose, so fix A as it stands is not ready to land alone.** On 939 archived +24 gathers (`archive.txt`), the lost gathers of 8 or more creatures that the
rule allows rise from 11 to 14 of 37 at 204k healing, and from 15 to 20 at 290k.
What the projection misses (`first_gather.py`): it expects 7.4M party damage a second at the full pack. From the first damage to the first death the parties do 2.6-3.6M in the four
+24 parties that lived past 50 s, the draw included, and 0.3M in the two that lost a member at 25-26 s, still in the draw. They meet 19-22 creatures where 16 were chosen. Not fixed here.

## B. The wipe release: works

Change: `BotRecoveryRules.h` `ThreatensRevival`, `DeathCall::WaitRevivalClear`; `BotRecoveryOrders.cpp` `RevivalThreat`. The dead of a wipe outside a boss fight wait while a living member still fights a
creature, while a creature fights or walks home within 50 yd of the revival point, or while one's aggro radius reaches it; at most 45 s from the party's last death.
No member died within 15 s of standing up at the entrance (18 in party run 1); the four that died within 15 s were raised by a player, which this rule does not cover.
The longest hold per wipe is 9 s (median), 45 s (longest). **Deviation from the task:** the first condition has no distance limit, so a fight 200 yd away also holds the dead, although the
revival point is clear; three wipes (tb, tc, td) waited the full 45 s that way. With the 50 yd limit (first wave) the dead stood up while the tank fought 55 yd away and the pack came to them.

## C. The Glacial Tomb: works, small effect

Cause: 246591 is not in the encounter policy, so it has no priority rank; it attacks nobody, and enters combat only at the first hit. The damage dealers' and the healer's rule (one path) dropped it, and the
threat wait held the swing. The tank does not pass that rule. Change: `BotAssistRules.h`: a `kill_first` creature that fights the party or holds a member is kept, and so is an accepted order's target.

| +20 | party run 1 | this run |
|---|---|---|
| rows "targets nobody" on a Tomb | 52865 | 0 |
| rows `hold_no_threat` on a Tomb | 52964 | 0 |
| Tombs hit: killed / not killed | 245 / 52 | 190 / 40 |
| cast to death over 10 s | 64 of 245 | 18 of 190 |

The long tail is gone; the median hardly moves. The deaths after The Hoardmonger do not fall (48 to 54).

## Recoveries after the last member is alive (`recoveries.py`)

| | party run 1 +20 | this run +20 | party run 1 +24 | this run +24 |
|---|---|---|---|---|
| recoveries | 25 | 28 | 28 | 26 |
| seconds after the last member is alive, median / longest | 42 / 115 | 39 / 114 | 43 / 158 | 22 / 209 |
| with 5 s or more of fight in that time | 13 | 8 | 10 | 7 |
| over 10 s in `wait` without a hit | 2 (tb: 34, 40 s) | 0 | 1 (uc: 119 s) | 0 |

The case of uc in party run 1 did not recur (longest 3 s). Its condition: `BotRecoveryOrders.cpp:606` `m.InCombat = Fights(member)`, true while any living creature the member has a combat reference with
is within 50 yd, hitting or not (`Fights`, line 95); `ResumeState` then returns `Wait` (`BotRecoveryRules.h:458`).
Another wait is common: the party stands alive at the entrance and nobody fights, because the run-back is held while a creature of the wiped pack `StillResets` (`BotRecoveryOrders.cpp:753`), up to
`WIPE_RESET_MAX_MS` 90 s from the wipe (line 83). It ran to that bound in 12 of 21 wipes with such a hold here and in 9 of 11 in party run 1 (`runback_holds.py`). Which creature holds it was not read.

## What six parties can and cannot show

- Shown: B (18 deaths at the entrance to 0; the shorter recovery) and C (the dropped rows). A: no decision projects a death at 0 s.
- Likely, not proven: more wipes before the boss at +24 (3 to 11; all six parties against three). The first waves agree, but the parties of a wave share the learned rows and are not independent.
- Not separable: the boss kill time at +20, total deaths and forces, and the Sentinel (3 parties to 1). A and B act at once, so the total deaths at +24 (136 to 95) cannot be split between them.
