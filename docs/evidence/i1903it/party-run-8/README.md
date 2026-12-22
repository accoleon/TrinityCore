# Party run 8: merge round F (item 1903, Den of Nalorakk, map 2825, Mythic+)

Build fd713739ef55 (running revision read back), telemetry run_id 6. Twelve parties, va-vf +20, wa-wf +24, stage files `../../i1903ea/den-key{20,24}.stage`
(party runs 5 to 7), carry off for all (`bounds.txt`), no GM help after the keystone; the sixty bots were deleted once every key had passed 2400 s
(`delete.stage`, 60 ok, 0 characters left). Readers are party run 7's (`../../i1903im/party-run-7/readers` and its work directory) with the paths pointed at
this tree; `readers/` holds the drivers and the rows added here. Runs 6 and 7 were re-read where a row is new. Six parties an arm are counts, not rates.

## Setup

| check | result |
|---|---|
| running revision / tree HEAD | fd713739ef55 both |
| boot | `Missing name` 0, FATAL 0, ASSERT 0 (also after the run) |
| settings | as party run 7: `GatherMaxCreatures` 10, `GatherLearn` 0, `KeystoneForces` 1, `ForcesLeaveOut` 0, `OverlapPullYards` 80, `WalkOnLeftoverSeconds` 4, `Bot.Perf.Enable` 1, `AutoLogin` 0 / 1 |
| longest `world_tick` of the window before staging | 22 ms |

Offline tests and migration check: `../README.md` (not re-run).

## Per party (`rounds.txt`, `summary.txt`)

No key finished (0 of 12). Nalorakk was pulled by no party.

| median (range) | run 6 +20 | run 7 +20 | **run 8 +20** | run 6 +24 | run 7 +24 | **run 8 +24** | reference |
|---|---|---|---|---|---|---|---|
| route pull 5 dead, s | 128 | 140 (109-154) | **133 (117-167)** | 173 | 200 (167-253) | **193 (173-227)** | - |
| route pull 12 dead, s | 506 (313-616) | 340 (285-403) | **350 (336-386)** | 672 (458-751) | 515 (410-953) | **605 (459-920)** | - |
| deaths to it | 0 3 5 6 6 7 | 0 0 0 0 1 2 | **0 0 0 0 0 1** | 1 1 7 7 7 11 | 0 0 0 3 7 10 | **0 1 1 5 11 12** | - |
| wipes before The Hoardmonger | 5 | 0 | **0** | 5 | 4 | **5** (wb 2, we 2, wf 1) | - |
| The Hoardmonger pulled, s | 727 | 708 | **588 (568-683)** | 1216 (4 of 6) | 1116 | **1154 (1023-1447)** | 270 |
| route pull 12 to that pull, s | 301 | 344 | **225** | 525 | 616 | **535** | - |
| killed: parties / pulls | 6/6, 6/6 | 6/6, 6/6 | **6/6, 6/6** | 3/4, 3/8 | 5/6, 5/7 | **5/6, 5/7** | - |
| kill time, median s | 181 | 170 | **164** | 274 | 249 | **269** | 237.5 |
| boss health left at our wipes, % | - | - | - | 5, 9, 37, 3, 6 | 1, 0 | **4, 22** | - |
| Sentinel of Winter: parties pulled / killed (pulls) | 6 / 3 (7) | 5 / 2 (11) | **6 / 3 (9)** | 0 | 0 | **0** | kill 223.8 s |
| forces | 754 | 720 | **748** | 424 | 592 | **555** | 729 needed |
| deaths | 14 | 10 | **12** | 14 | 14 | **13** | - |
| `accept` pass / fail / not measured | 42 / 76 / 27 | 42 / 78 / 27 | **40 / 78 / 27** | 33 / 23 / 58 | 39 / 18 / 58 | **38 / 19 / 58** | - |

| seconds, median (`clock.txt`) | window | route fight | fight nobody ordered | walking | waiting | recovery |
|---|---|---|---|---|---|---|
| +20 run 6 / 7 / **8** | 2426 / 2458 / **2422** | 1582 / 1724 / **1774** | 256 / 134 / **105** | 127 / 121 / **131** | 278 / 256 / **248** | 138 / 113 / **160** |
| +24 run 6 / 7 / **8** | 1812 / 2474 / **2392** | 1478 / 1908 / **1841** | 22 / 116 / **118** | 87 / 116 / **98** | 154 / 231 / **206** | 75 / 111 / **92** |

## First loss before the limit (`time-limit.txt`)

No party had more than one boss dead at 1921 s. `ve` killed the Sentinel of Winter at 1943 s without a wipe.

| party | bosses / forces at 1921 s | first wipe before the limit | where |
|---|---|---|---|
| va +20 | 1 / 680 | 1204 | gather of route pull 20 (Frostfang, Frigid Mauler, Avatar of Determination) |
| vb +20 | 1 / 694 | none | pace; Sentinel of Winter wiped at 1964 s |
| vc +20 | 1 / 680 | 1291 | gather at route pull 21 (Avatar of Determination pack) |
| vd +20 | 1 / 680 | 1320 | gather at route pull 21 |
| ve +20 | 1 / 693 | none | pace |
| vf +20 | 1 / 684 | 1293 | gather at route pull 21 |
| wa +24 | 1 / 391 | 1313 | The Hoardmonger |
| wb +24 | 1 / 437 | 374 | gather of 8 at route pull 11, 18 met (9 Starvation Effigies), Spirit of Hunger; again at 632 |
| wc +24 | 1 / 480 | 1375 | The Hoardmonger |
| wd +24 | 1 / 535 | none | pace |
| we +24 | 0 / 346 | 470 | gather of 7, route pulls 11 and 12, Thornclaw Gatherer; again at 612 (Spirit of Hunger) |
| wf +24 | 1 / 518 | 304 | gather of 10, route pulls 10 and 11, Earthwhisper Tender |

## Gathers (`gather-bins.txt`, `merge-rows.txt`, `first-gather-and-list.txt`)

| level | gathers | creatures | run 7: n / with a death / wipes / chances | **run 8** |
|---|---|---|---|---|
| +20 | first | 10 | 6 / 1 / 0 / 0.3 | **6 / 0 / 0 / 0.2** |
| +20 | later | 1-8 | 32 / 10 / 4 / 1.5 | **28 / 5 / 1 / 1.3** |
| +20 | later | 9-11 | 26 / 2 / 0 / 2.9 | **31 / 7 / 4 / 3.6** |
| +24 | first | 10 | 6 / 0 / 0 / 1.1 | **6 / 0 / 0 / 0.7** |
| +24 | later | 1-8 | 43 / 11 / 6 / 5.9 | **36 / 11 / 6 / 4.6** |
| +24 | later | 9-11 | 16 / 4 / 3 / 3.6 | **20 / 3 / 2 / 3.9** |
| all | | | 129 / 28 / 13 / 15.3 | **127 / 26 / 13 / 14.2** |

Deaths-gathers over chances 1.83 in both. Recorded damage over `proj_damage_mean`, medians first +20 / +24 1.57 / 1.35 and 1.51 / 1.36, later 0.91 / 0.95 and
0.91 / 0.90. First gathers +20 / +24: fought 10 / 12 of 10 chosen, stand 16.9 / 16.8 s, 90 % of the pack within 8 yd 13.7 / 15.1 s after it (run 7
12.5 / 14.8, reference 8.8), party 4.09 / 3.65 M/s (3.76 / 3.96), share of the reference's raw damage 0.63 / 0.56 (0.58 / 0.61).

## The merged branches' rows

| from | row | run 7 | run 8 | verdict |
|---|---|---|---|---|
| ih, ip | members' yards from the tank at the first stand +0/+5/+10, median +20 (`run8-rows*.txt`; reference 7/5.5/6) | 41.5/7.4/9.1 | 34.5/8.8/11.8 | closer at 0 only |
| ih, ip | the same +24 | 37.8/8.8/8.1 | 27.6/8.3/8.6 | closer at 0 |
| ip | first Spirit of Hunger dead, s from the key, median; parties with 3+ Feasts of Misery (`feasts.txt`; reference one Feast) | 133.5; 5 | 125.4; 5 (all +24 but wb; +20 none) | **not held at +24** |
| ip | Starvation Effigy at its place: steps over 0.5 yd between `stand_pack` rows | 76 of 463, 57 of 439 | 0 of 566, 0 of 901 | held |
| ip | route pull 5 dead at +24, s (i1903ip's wave 203, i1903ih's 173) | 200 | 193 | as the branch's wave |
| io | barrels refused / gates done (`run8-rows*.txt`) | 1 (given up) / 12 of 12 | 0 / 12 of 12, 144 `used` rows | held |
| iq | the boss stands 10 s at Spoiled Supplies: position readings over 1 yd from the spot at 6-10 s (`boss-stand.txt`) | 123 of 132 | 13 of 132 | held |
| iq | steps Tank / Healer / Arms / Outlaw / Feral (`spores-outcome*.txt`; reference 64/31/5/0/0) | 47/16/15/14/9 % | 51/14/12/14/10 % | tank still under |
| iq | spores standing at a bellow, members: bellows 2-5 / 6 and later | 9 of 120 / 22 of 43 | 6 of 119 / 16 of 50 | held |
| iq | spores ticking during the throws, Supplies after 100 s (`throws.txt`) | 23 of 73 member-Supplies | 20 of 69 | no change |
| iq | first-pull deaths within 9 s of bellow 6 / 7 (pulls reaching it) | 1 (6) / 0 (2) | 0 (5) / 5 (5) | 6 held; 7 reached more often, deaths there |
| iq | raid cooldown at bellows 1 to 8, first pulls (`ic-wave.txt`) | 0, 5/6, 6/6, 0/6, 6/6, 6/6, 1/2 | 0/6, 6/6, 6/6, 1/6, 6/6, 4/5, 3/5, 0/1 | bellow 4 open in both |
| in | first deaths by an enraged Matriarch (`first-deaths-causes*.txt`; run 6: 7) | 1 (1 wipe) | 0 | held |
| in | deaths-gathers over chances by size: later 1-8 / 9-12 | 2.8 / 0.9 | 2.7 / 1.3 | **later 1-8 not held** |
| in | route pulls 16-21, gathers with a death / wiped / of (`pulls-16-21.txt`) +20 | 7 / 3 / 31 (run 6: 8 / 6 / 31) | 8 / 4 / 32 | no change |
| in | the same +24 | 10 / 5 / 36 (run 6: 3 / 2 / 13) | 8 / 5 / 33 | no change |
| im | Fractured Shivercores striking in more than one pull of their party (`shivercore.txt`) | 7 of 22 | 0 of 15; first hit on a re-pull at 104 s or later | held |

Older rows (`run7-rows.txt`, `waves.txt`, `turned-back.txt`, `pulv.txt`, `ic-orders.txt`, `first-gather-and-list.txt`): Pulverize on the tank with a wipe 8 of 19 Avatar
fights (6 of 20), tank dead within 8 s 7 (5); jail waits 14 chains held 202 s (13, 97 s); turned back 193 times, 2868 yd (235, 3411); first gather 3.38 M/s over
60 s (3.41), melee out of reach 11 % (10 %); raid cooldown outside the plan 1 own row (0); a second group cooldown under 45 s with fewer than 2 at 40 % in the
first three stands 2 (0).

## Worse than run 7

| result | rows | likely branch | smallest way to tell |
|---|---|---|---|
| +24 route pull 12 515 to 605 s, deaths to it up, wipes before The Hoardmonger 4 to 5 | wb (two wipes), we (two), wf, all at route pulls 10-12 with Spirit of Hunger; 3 of 6 parties against run 7's wb, wc, wd, we | i1903ip is the branch that changed this fight (Effigy sessile, summoner struck first); the wipes exist in run 7 too | offline, both archives: Insatiable Hunger 1238801 hits and Effigies alive at each Feast of Misery per first Spirit |
| +24 The Hoardmonger: kill time 249 to 269 s; first pulls 4 kills of 6 with 16 deaths against 5 of 6 with 7 | throw 1234734 deaths without spores 6 against 1: mostly two throws within 2.5 s of 0.55-0.7 of max health each. Members take two that close about as often in runs 6, 7 and 8 (about a third to a half) | none shown; i1903iq's boss stand is the one change to where the throws land | the dead members' positions at both throws, runs 7 and 8 |
| Pulverize: wipes 6 of 20 fights to 8 of 19, jail held 97 to 202 s | `pulv.txt`, `run7-rows.txt`; +20 first wipes are at route pulls 20-21 in va, vc, vd, vf | not a merged branch's rule (i1903hz is in run 7) | the tank's distance to the party at each Pulverize |
| second group cooldown under 45 s 0 to 2, one own-row raid cooldown | `first-gather-and-list.txt`, `ic-orders.txt` | i1903in or i1903iq | the two `wf` rows |
| `accept` +20 pass 42 to 40, deaths +20 10 to 12, recovery 113 to 160 s | tables above | none shown | - |
| longest `world_tick` of a window: median 151 to 228 ms, largest 2243 to 2446 ms; update p99 22 to 30, max 520 to 870 ms | below | not read; other waves ran on the host | `pass` timers of `perf-party-run-8.txt` |

Better than run 7: +20 route pull 12 to The Hoardmonger 344 to 225 s; +24 the same 616 to 535 s; +20 kill time; the Sentinel of Winter killed by 3 parties of 6 with no
early Shivercores; no enraged Matriarch first death; no barrel refused.

## Server

`update-time.txt`, 408 samples: p50 1 ms, p95 2, p99 30, max 870. 1-minute load 3.8-29. Perf windows of 60 s while all keys ran (33): longest `world_tick` median
228 ms, largest 2446; `map_update_dungeon` 491 ms; `dungeon_puller` 278 ms; `cooldown_plan` 11.5 ms; `gather_choose` 3.5 ms; `pull_way` 1.1 ms. No crash, ASSERT or FATAL.

## Raw

`../RAW-WINDOWS.md`.
