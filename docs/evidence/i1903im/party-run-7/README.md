# Party run 7: merge round E (item 1903, Den of Nalorakk, map 2825, Mythic+)

Build b8f53e89ca8 (running revision read back), telemetry run_id 5. Twelve parties, va-vf +20, wa-wf +24, stage files `../../i1903ea/den-key{20,24}.stage`
(party run 5's and 6's), carry off for all (`bounds.txt`), no GM help after the keystone. Keys started within 195 s; the last ran past 2400 s before the sixty bots were
deleted (`delete.stage`, 60 ok, 0 characters left). Readers as party run 6 (slice/i1903if `party-run-6/readers`, paths pointed at this tree), plus `readers/`; runs 5 and 6
re-read with the new ones where they apply.

## Setup and checks

| check | result |
|---|---|
| offline tests, new directory `/build/im-tests-r7` | 749624 assertions in 739 cases pass |
| running revision / tree HEAD | b8f53e89ca8 both |
| boot | `Missing name` 0, FATAL 0, ASSERT 0 (also after the run) |
| `bots.conf` against i1903if's | `GatherMaxCreatures` 10 (was 0), `Bot.AutoLogin.Min` 0 (was 2), `Max` 1 (was 100). Staged bots are outside `Max`; 3 questing bots were online at the start |
| `GatherLearn`, `Bot.Perf.Enable` | 0, 1 |
| longest `world_tick` of the last window before staging | 69 ms |

Runs 5 and 6 ran with `Max` 100; run 5 bounded its +24 parties at 8 and three +20 parties at 11, run 6 had no bound.

## Per party (`rounds.txt`, `summary.txt`)

No key finished (0 of 12). Nalorakk was pulled by no party. Limit 1921 s.

| median (range) | run 5 +20 | run 6 +20 | **run 7 +20** | run 5 +24 | run 6 +24 | **run 7 +24** | reference |
|---|---|---|---|---|---|---|---|
| route pull 12 dead, s | 360 (284-444) | 506 (313-616) | **340 (285-403)** | 560 (513-744) | 672 (458-751) | **515 (410-953)** | - |
| deaths to it | 0 0 0 0 5 6 | 0 3 5 6 6 7 | **0 0 0 0 1 2** | 0 0 0 1 2 9 | 1 1 7 7 7 11 | **0 0 0 3 7 10** | - |
| wipes before The Hoardmonger | 4 | 5 | **0** | 1 | 5 | **4** | - |
| The Hoardmonger pulled, s | 681 | 727 | **708 (553-753)** | 927 | 1216 (4 of 6) | **1116 (919-1474), 6 of 6** | 270 |
| route pull 12 to that pull, s | 371 | 301 | **344** | 366 | 525 | **616** | - |
| killed: parties / pulls | 6/6, 6/6 | 6/6, 6/6 | **6/6, 6/6** | 4/6, 4/10 | 3/4, 3/8 | **5/6, 5/7** | - |
| kill time, median s | 191 | 181 | **170** | 276 | 274 | **249** | 237.5 |
| boss health left at our wipes, % | - | - | - | 5-58 | 5, 9, 37, 3, 6 | **1, 0** | - |
| Sentinel of Winter: parties pulled / killed (pulls) | 0 / 0 | 6 / 3 (7) | **5 / 2 (11)** | 0 | 0 | **0** | kill 223.8 s |
| forces | 584 | 754 | **720** | 510 | 424 | **592** | 729 needed |
| deaths | 16 | 14 | **10** | 17 | 14 | **14** | - |
| `accept` pass / fail / not measured | 26 / 32 / 58 | 42 / 76 / 27 | **42 / 78 / 27** | 35 / 22 / 58 | 33 / 23 / 58 | **39 / 18 / 58** | - |

| seconds, median (`clock.txt`) | window | route fight | fight nobody ordered | walking | waiting | recovery |
|---|---|---|---|---|---|---|
| run 6 +20 / **run 7 +20** | 2426 / **2458** | 1582 / **1724** | 256 / **134** | 127 / **121** | 278 / **256** | 138 / **113** |
| run 6 +24 / **run 7 +24** | 1812 / **2474** | 1478 / **1908** | 22 / **116** | 87 / **116** | 154 / **231** | 75 / **111** |

+24's windows are 660 s longer (fewer parties ended on a third wipe), so its columns do not compare second for second.

## What stood at the time limit (`time-limit.txt`)

No party had more than one boss dead at 1921 s. A party without an early wipe was still behind: route pull 12 dead at 285-403 s (+20), The Hoardmonger pulled at 2.0-5.5 times
the reference's 270 s. So the first event below is the largest single loss seen, not proof that the key would have been in time without it.

| party | bosses / forces at the limit | first wipe before the limit | where |
|---|---|---|---|
| va +20 | 1 / 606 | 1694 | gather at 1533 of route pull 21 (Glacial Revenant, Terra Rumbler, Avatar of Determination) |
| vb +20 | 1 / 657 | 1568 | the same pack, gather at 1463 |
| vc +20 | 1 / 749 | none | pace; Sentinel of Winter died at 1991 s |
| vd +20 | 1 / 659 | 1801 | Sentinel of Winter |
| ve +20 | 1 / 734 | 1466 | route pull 21, gather at 1363 |
| vf +20 | 1 / 657 | 1742 | Sentinel of Winter (Fractured Shivercore) |
| wa +24 | 1 / 579 | none | pace; route pull 12 dead at 482 s |
| wb +24 | 1 / 525 | 158 | gather of 6+1, route pulls 5 and 6, 13 met (6 Effigies), Spirit of Hunger |
| wc +24 | 1 / 494 | 472 | gather of 7, route pulls 13-15, Thornclaw Gatherer |
| wd +24 | 1 / 486 | 343 | gather of 10, route pulls 10 and 11, Territorial Matriarch |
| we +24 | 0 / 370 | 637 | gather of 7, route pulls 11 and 12, 17 met (7 Effigies) |
| wf +24 | 1 / 470 | 1514 | gather 2+9 at route pull 17 (Earthwhisper Tender, Thornclaw Gatherer) |

## Gathers (`gather-bins.txt`, `merge-rows.txt`, `first-gather-and-list.txt`)

| level | gathers | creatures | n | with a death | wipes | sum of the chances |
|---|---|---|---|---|---|---|
| +20 | first | 10 | 6 | 1 | 0 | 0.3 |
| +20 | later | 1-8 | 32 | 10 | 4 | 1.5 |
| +20 | later | 9-11 | 26 | 2 | 0 | 2.9 |
| +24 | first | 10 | 6 | 0 | 0 | 1.1 |
| +24 | later | 1-8 | 43 | 11 | 6 | 5.9 |
| +24 | later | 9-11 | 16 | 4 | 3 | 3.6 |
| all | | | 129 | 28 | 13 | 15.3 |

Deaths-gathers over chances 1.83 (run 6: 1.85 on 100). Wipes after the first gather 13 of 117, 11 % (run 6: 19 of 88, 22 %). Recorded damage over `proj_damage_mean`: first 1.58 and 1.35,
later 0.91 and 0.95. First gathers, +20 / +24: chosen 10 in all, fought 11 / 13, stand 16.5 / 16.8 s, 90 % of the pack within 8 yd 12.5 / 14.8 s after the stand (run 6:
12.8 / 13.3; reference 8.8), party 3.76 / 3.96 M/s, share of the reference's raw damage 0.58 / 0.61.

## The merged branches' rows (`run7-rows*.txt`, `merge-rows.txt`)

| from | row | run 7 | run 6 | verdict |
|---|---|---|---|---|
| hz | jail waits | 13 chains, held 97 s in all, median 2.9, longest 35.0 s, 5 with a wind wait, 1 leg left (Frigid Mauler); `leftover refused jailer` 4 | none (not merged) | seen, bound held |
| hz | Pulverize on the tank in at most 1 of 16 Avatar fights, no wipe there | on the tank in 9 of 20 fights, 6 of those wiped (`pulv7.py`); 29 hits, 13 on the tank, 11 entombed, tank dead within 6 s 5 | 8 of 13, 6 wiped; 20 hits, 10 on the tank | **not held** |
| ho | no tank stunned by Pulverize with the party over 6 yd away | 12 of 12 hits with a living member had none within 6 yd (10-283 yd) | 10 hits, 5 with nobody within 6 yd | **not held** |
| ic | bellow 6 covered, first +24 pulls | 6 of 6 reached (run 6 1 of 4, run 5 1 of 6); a death within 9 s in 1 of 6 (3 of 4, 3 of 6). Bellows 2, 3, 5: 5/6, 6/6, 6/6 | | held |
| ic | held cooldowns spent outside the plan | 0 of 28 raid cooldowns (+24 pulls) by the reactive planner or an own row (`ic-orders-run7.txt`) | 1 (run 5: 7) | held |
| ic | no `group_deadly` Rallying Cry | 0 of 14 Rallying Cry orders | 0 | held |
| ie | `Overwhelmed`: a second group cooldown under 45 s only at that loss | first three stands: 0 under 45 s with fewer than 2 at 40 % (`first-gather-and-list.txt`), deaths with Healing Tide or Spirit Link ready at 150 % lost 6 | 2, 10 | held |
| ie | members wait at the hold spot | 0 of 119 stand rows with the wait point over 12 yd from the tank | 0 of 102 | **not seen** |
| ig | `tank_pack` never from or to a boss | 0 of 204 rows | 0 boss rows of 175 | held |
| ig | no Fortifying Brew on a small boss spell before a larger hit | 9 casts in encounters; in 4 no boss spell struck the tank from -1 to +3 s and a 29-63 % one did 15-60 s later. What the press answered is not read | 4 of 4 | not judged |
| ig | The Twin Fangs: the tank stays in reach | the Den has no such boss | - | not applicable |
| ig | Hoardmonger first-pull kills, healer alive at bellow 6 | 11 of 12 first pulls killed; healer dead within 8 s of bellow 6 in 0 of 7 (+24) | - | held |
| ii | joiners' chances against who came | first gather: the Spirit 11000504, counted 100 %, engaged in all 12 parties: 4 during the gather, 6 within 10 s of its end, 2 later. Later gathers: chances sum 50.7, engaged before the next size choice 81 of 201 rows (`run7-rows.txt`; Matriarch 241808 7.4 against 20, Yearling 241809 14.8 against 40) | old row format | **later gathers not held** (the count is per creature listed, not per patrol event) |
| ib | no member sent back up the trail | turned back 235 times, 3411 yd, 2301 s | 227, 3316, 2623 (run 5: 270, 3973, 2784) | **not held** |
| ib | melee out of reach under 10 % from 10 s on | first gather median 10 % (mean 13 %), second 1 % | 13 % / 3 % (run 5: 9 / 3) | borderline |
| ib | party 3.6 M/s or more (at bound 11; here 10) | first gather median 3.41 M/s over its first 60 s | 3.40 (run 5: 3.02) | **not held** |
| ib | `ground_wait`, then `ground_clear` and `used` | 1 of 1 | - | held, one case |
| ho | no Harsh Winds death in a run-back | 2 wind deaths, neither in a run-back | 0 | held |
| ho | `hold` rows outside the place near 0 | 64 of 673 with `spot_yd` < 1 and not sheltered | 49 of 383 | **not held** |
| hu | deaths-gathers over chances 0.6-1.5 | 1.83 | 1.85 | **not held** |
| hy | Skull Bash about 1 s after bellows; Cat Form under one a minute after 120 s | 33 presses, 28 within 2 s of a bellow; 0.85 a minute | 34 / 31; 0.86 | held mostly |
| hv | `lust_schedule` `boss` 1 at him, never `next_pull` him | 6 of 6, 0 | 4 of 4 | held |
| hx | `pull_way` max under 2000 us | 2471 us | 2551 | **not held** |

## Toxic Spores on the healer at bellow 6 (`spores.txt`, slice/i1903ik's `spores.py`)

| +24 pulls | with a tick on the healer in the 2 s before the hit | healer ordered on a mushroom in the 14 s before | of those, spores at the hit | dead within 8 s |
|---|---|---|---|---|
| run 5 (i1903ik's table) | 4 of 9 | - | - | - |
| run 6 | 3 of 7 | 3 | 1 | 1 |
| **run 7** | **4 of 7** | 5 | 3 | 0 |

References: the healer carries spores into 1 of 6, 2 of 5, 1 of 7, 0 of 7, 0 of 7 bellows.

## Offering gate (`gate.txt`, telemetry `feature='gate'`)

No failure: 12 of 12 parties reached `done`, no `no_spawn_left`. One spawn given up, by `wf` at 1797932083-84 s (epoch): Barrel of Apples 11000469, `refused` then `gave_up`, `reason cast_result`,
5 fails. `use` rows with result `used` also carry the summary `the spellclick cast was refused` (37 of 144), so that text alone is no failure.

## Worse than run 6

Rows only; six parties an arm are counts, not rates.

| result | rows | likely branch | smallest way to tell |
|---|---|---|---|
| deaths to Fractured Shivercore 1235829: 20 against 4; three re-pulls (`vd` twice, `vf`) died in 38-59 s | `sentinel.txt`, `shivercore.txt`: on a re-pull four Shivercores strike at 25-55 s against 103 s or later on a first pull, and 7 of 22 Shivercores strike in more than one pull of their party. They survive the wipe | not a merged branch: run 6 has the same early strikes on its re-pull `vb` (40 s, `shivercore-run6.txt`). The Sentinel's script or the core's reset | one staged party wiped at the Sentinel: are the Shivercores despawned on evade |
| +20 Sentinel killed by 2 parties against 3, in 11 pulls against 7 | first pulls 2 kills of 5 against 2 of 6 in run 6; run 6's third kill was a re-pull | the row above | the same |
| +24 90 % of the first pack within 8 yd 13.3 to 14.8 s | `first-gather-and-list.txt`; +20 12.8 to 12.5 | ib (walks keep from area edges) or the bound | `pack-by-second` of i1903ib on both archives |
| Harsh Winds deaths 0 to 2 | `wind-deaths.txt`: one walking while fighting the Avatar, one entombed; neither in a run-back | hz (waits for the wind) or longer play | the two members' `shelter` rows |
| wipes at route pull 21 (+20 `va` `vb` `ve`, gathers of 7) | `time-limit.txt`; Avatar fights with a wipe 7 of 20 against 7 of 13, so not more often per fight | hz's row above (not met); no new cause shown | Pulverize's distance rows above |
| +24 wipes before The Hoardmonger 4 (run 6 5, run 5 1) | table above; better than run 6, worse than run 5 | the bound 10 against run 5's 8 | six +24 at bound 8 beside six at 10, to route pull 12 |

Better than run 6: +20 route pull 12 506 to 340 s with no wipe before The Hoardmonger; The Hoardmonger's kill time at both levels, 5 of 7 pulls killed at +24; bellow 6 covered; deaths at +20.
The bound and `Bot.AutoLogin.Max` differ from run 6, so the merge alone is not shown to be the cause.

## Server

`update-time.txt`, 401 samples: p50 1 ms, p95 2, p99 22, max 520 (run 6: 1, 14, 70, 6609). 1-minute load 4.6-35. Perf windows of 60 s while all keys ran (35 windows):
longest `world_tick` median 151 ms, largest 2243 ms (the last window before the deletion); `map_update_dungeon` 556 ms; `dungeon_puller` 393 ms; `cooldown_plan` 15.2 ms and
`gather_choose` 6.7 ms (the merge wave measured 2.0 and 4.9 ms). No crash, ASSERT or FATAL.

## Raw

`../RAW-WINDOWS.md`.
