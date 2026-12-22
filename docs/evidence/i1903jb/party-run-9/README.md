# Party run 9: merge round G (item 1903, Den of Nalorakk, map 2825, Mythic+)

Build 130434f8b260 (running revision read back), telemetry run_id 2. Twelve parties, va-vf +20, wa-wf +24, stage files `../../i1903ea/den-key{20,24}.stage`,
carry off for all (`bounds.txt`), no GM help after the keystone; the sixty bots were deleted once every key had run 2400 s (`delete.stage`, 60 ok, 0 characters left). Settings and readers are party run 8's (slice/i1903it,
`docs/evidence/i1903it/party-run-8`), with the paths pointed at this tree; `readers/` holds the drivers and the rows added here (`stands.py`,
`run9rows.py`, `firsttomb.py`, `afights.py`, `second.py`). Run 8's columns are its committed values or its database re-read. Six parties an arm are
counts, not rates.

## Setup

| check | result |
|---|---|
| running revision / tree HEAD | 130434f8b260 both (`setup.txt`) |
| boot | `Missing name` 0, FATAL 0, ASSERT 0 (also after the run) |
| settings | `GatherMaxCreatures` 10, `GatherLearn` 0, `KeystoneForces` 1, `ForcesLeaveOut` 0, `OverlapPullYards` 80, `WalkOnLeftoverSeconds` 4, `Bot.Perf.Enable` 1, `AutoLogin` 0 / 1 |
| longest `world_tick` of the window before staging | 75 ms |

## Per party (`rounds.txt`, `summary.txt`)

No key finished (0 of 12). Two +20 parties pulled Nalorakk (vf at 2285 s, wiped with 61 % left; vd at 2543 s, after its window); no party did before.

| median (range) | run 7 +20 | run 8 +20 | **run 9 +20** | run 7 +24 | run 8 +24 | **run 9 +24** | reference |
|---|---|---|---|---|---|---|---|
| route pull 5 dead, s | 140 (109-154) | 133 (117-167) | **145 (127-170)** | 200 (167-253) | 193 (173-227) | **189 (172-314)** | - |
| route pull 12 dead, s | 340 (285-403) | 350 (336-386) | **352 (328-432)** | 515 (410-953) | 605 (459-920) | **635 (438-874)** | - |
| deaths to it | 0 0 0 0 1 2 | 0 0 0 0 0 1 | **0 0 0 0 1 1** | 0 0 0 3 7 10 | 0 1 1 5 11 12 | **0 1 2 4 7 8** | - |
| wipes before The Hoardmonger | 0 | 0 | **0** | 4 | 5 | **2** (wc, wf) | - |
| The Hoardmonger pulled, s | 708 | 588 (568-683) | **591 (530-733)** | 1116 | 1154 (1023-1447) | **909 (736-1169)** | 270 |
| route pull 12 to that pull, s | 344 | 225 | **256** | 616 | 535 | **303** | - |
| killed: parties / pulls | 6/6, 6/6 | 6/6, 6/6 | **6/6, 6/6** | 5/6, 5/7 | 5/6, 5/7 | **6/6, 6/7** | - |
| kill time, median s | 170 | 164 | **172** | 249 | 269 | **259** | 237.5 |
| Sentinel of Winter: parties pulled / killed (pulls) | 5 / 2 (11) | 6 / 3 (9) | **6 / 3 (11)** | 0 | 0 | **1 / 0 (1)** | kill 223.8 s |
| forces | 720 | 748 | **771** | 592 | 555 | **551** | 729 needed |
| deaths | 10 | 12 | **10** | 14 | 13 | **16** | - |
| wipes a party | | 2 | **2** | | 2 | **2** | - |
| `accept` pass / fail / not measured | 42 / 78 / 27 | 40 / 78 / 27 | **54 / 94 / 1** | 39 / 18 / 58 | 38 / 19 / 58 | **61 / 29 / 29** | - |

`accept` measures more rows because more parties reach later bosses.

| seconds, median (`clock.txt`) | window | route fight | fight nobody ordered | walking | waiting | recovery |
|---|---|---|---|---|---|---|
| +20 run 7 / 8 / **9** | 2458 / 2422 / **2500** | 1724 / 1774 / **1910** | 134 / 105 / **109** | 121 / 131 / **120** | 256 / 248 / **260** | 113 / 160 / **92** |
| +24 run 7 / 8 / **9** | 2474 / 2392 / **2469** | 1908 / 1841 / **1833** | 116 / 118 / **80** | 116 / 98 / **116** | 231 / 206 / **218** | 111 / 92 / **100** |

## First loss before the limit (`time-limit.txt`)

At 1921 s two parties have two bosses dead (vd, vf; run 8 none).

| party | bosses / forces at 1921 s | first wipe before the limit | where |
|---|---|---|---|
| va +20 | 1 / 636 | 1664 | Sentinel of Winter |
| vb +20 | 1 / 672 | 1866 | Sentinel of Winter (Fractured Shivercore) |
| vc +20 | 1 / 664 | 1780 | Sentinel of Winter |
| vd +20 | 2 / 675 | 1912 | trash after the Sentinel (Grizzled Warbringer) |
| ve +20 | 1 / 728 | none | pace (Sentinel killed at 1987) |
| vf +20 | 2 / 659 | none | pace |
| wa +24 | 1 / 533 | none | pace |
| wb +24 | 1 / 548 | 1921 | gather of route pull 21 |
| wc +24 | 1 / 423 | 543 | gather of 10, route pulls 10 and 11 (Spirit of Hunger) |
| wd +24 | 1 / 448 | none | pace |
| we +24 | 1 / 475 | 1139 | The Hoardmonger |
| wf +24 | 1 / 432 | 319 | gather of 10, route pulls 10 and 11; The Hoardmonger at 1157 |

## Gathers (`gather-bins.txt`, `waves.txt`, `first-gather-and-list.txt`)

| level | gathers | creatures | run 8: n / with a death / wipes / chances | **run 9** |
|---|---|---|---|---|
| +20 | first | 10 | 6 / 0 / 0 / 0.2 | **6 / 0 / 0 / 0.2** |
| +20 | later | 1-8 | 28 / 5 / 1 / 1.3 | **30 / 6 / 2 / 1.9** |
| +20 | later | 9-12 | 31 / 7 / 4 / 3.6 | **30 / 1 / 0 / 3.6** |
| +24 | first | 10 | 6 / 0 / 0 / 0.7 | **6 / 1 / 0 / 0.7** |
| +24 | later | 1-8 | 36 / 11 / 6 / 4.6 | **51 / 15 / 7 / 6.6** |
| +24 | later | 9-12 | 20 / 3 / 2 / 3.9 | **20 / 5 / 3 / 4.2** |
| all | | | 127 / 26 / 13 / 14.2 | **143 / 28 / 12 / 17.2** |

First gathers +20 / +24: fought 10 / 14 of 10 chosen (run 8 11 / 12), stand 15.9 / 17.3 s, 90 % of the pack within 8 yd 13.2 / 11.7 s after it
(13.7 / 15.1), party 3.50 / 3.75 M/s (4.09 / 3.65), share of the reference's raw damage 0.54 / 0.58 (0.63 / 0.56). Second gathers (`waves.txt`):
5 of 12 with a death (run 8 1).

## What the merged branches must show

| from | row | run 8 | **run 9** | verdict |
|---|---|---|---|---|
| iv | The Hoardmonger pulled, +20, about 540 s | 588 | **591** | **not held** |
| iv | The Hoardmonger pulled, +24, about 830 s | 1154 | **909** (736 827 842 977 1168 1169) | better, not held |
| iv | picks of Berry Bush 11000480 (with a nearer offering free) (`run9-rows*.txt`) | 33 (13) | **0 (0)**, no errand, no use | held |
| iv | `gate.use` rows refused / used; gates done | 0 / 144; 12 | **0 / 144; 12** | held |
| iv | route pulls 10-12, s (pull 9 dead to pull 12 dead) +20 / +24 | 185 / 350 | **172 / 388** | +20 held, +24 longer |
| iu | route pull 21, first Glacial Tomb: a damage dealer within 10 yd of the tank, fights (`first-tomb*.txt`) +20 / +24 | 2 of 6 / 1 of 2 | **6 of 6 / 3 of 5** | held at +20 |
| iu | gathers of route pulls 16-21 at +20: with a death / wiped / of (`pulls-16-21.txt`) | 8 / 4 / 32 | **2 / 0 / 32** | held |
| iu | the same +24 | 8 / 5 / 33 | **12 / 8 / 44** | more gathers reached; wiped share 15 to 18 % |
| iu | Pulverize: Avatar fights / on the tank / wiped / both (`pulv.txt`) | 19 / 10 / 8 / 8 | **23 / 8 / 6 / 4** | better |
| iu | other gathers, 90 % within 8 yd, median s (stands reached / all) +20; +24 (`stands*.txt`) | 10.7 (21/28); 13.0 (16/19) | **12.3 (20/26); 11.8 (18/22)** | +20 1.6 s later |
| iu | other gathers, melee out of reach, median (mean) % +20; +24 | 9.8 (12.2); 7.5 (13.2) | **4.5 (8.3); 8.8 (16.1)** | +24 higher |
| iu | gathers of route pulls 20/21, melee out of reach, median % +20; +24 | 26.6; 35.7 | **32.8; 24.1** | +20 higher |
| ir | Earthwhisper Tenders at route pull 13; 11000591 engaged, parties | 2; 12 | **1; 0** (pull 15 is 11000566) | held |

Older rows: members' yards from the tank at the first stand +0/+5/+10 +20 35.8 / 13.8 / 8.9 (run 8 34.5 / 8.8 / 11.8), +24 26.6 / 10.4 / 8.0
(27.6 / 8.3 / 8.6); Starvation Effigy steps over 0.5 yd 1 of 1296 (0 of 1467); Fractured Shivercores striking in more than one pull 0 of 24; The Hoardmonger's
10 s stand held (`boss-stand.txt`); raid cooldown at bellow 4 in 1 of 6 pulls (1 of 6); deaths at The Hoardmonger at +24 13 in 6 pulls (16); jail chains 12.

## Worse than run 8

| result | rows | likely branch | smallest way to tell |
|---|---|---|---|
| The healer dies at the second gather's stand (about 300-390 s) in ve, wb, we; run 8 none | `readers/second.py` run 8 and 9: 162-181 % of its health from a Territorial Matriarch and Curious Yearlings. ve and wb stood under `way` `hold`/`back` rows 47-52 yd from the tank at the stand | none shown: `BotWayOrders` is the same as in run 8 | the healer's path and `way` rows of these three parties beside the same parties of run 8; which spawns hit it |
| +24 route pull 12 605 to 635 s and pulls 10-12 350 to 388 s | wc (route pull 12 dead at 874 s) and wf (667 s) wiped in the gather of route pulls 10-11 with the Spirit of Hunger (wc's first Spirit dead at 334 s, five Feasts) | none shown; the fight of runs 7 and 8 (3 or more Feasts: 6 parties, 5) | as run 8's row: Insatiable Hunger 1238801 hits and Effigies alive at each Feast |
| +20 The Hoardmonger not earlier; route pull 12 to the pull 225 to 256 s | ve 238 s for pulls 10-12 and a Berry Bush 11000479 used at 511 s; vd's first use at 263 s (11000478 not used) | i1903iv (the offering order) | the `gate.pick` `trips` of vd and ve beside va (pull at 530 s) |
| Sentinel of Winter: 8 wipes in 11 pulls (6 in 9), no more kills | `sentinel.txt`: Fractured Shivercore 11 deaths, Raging Squall 7 | none: no merged branch touches the fight | slice i1903iy's runs |
| turned back 193 to 251 times, 2868 to 3559 yd | `turned-back.txt` | not read | the same reader by gather and party, both runs |
| +24 deaths a party 13 to 16 | tables above | parties get farther: more gathers per party | compare only gathers both runs reached |
| longest `world_tick` call of a window: largest 2446 to 3521 ms | `update-time.txt`; the median fell from 228 to 168 ms | not read; other waves ran on the host | `pass` timers of the perf file |

Better than run 8: The Hoardmonger at +24 245 s earlier with 2 wipes before him (5) and a kill by all six parties; no wipe in the gathers of route pulls
16-21 at +20; no first wipe at the Avatar pack before the limit at +20 (run 8 four); no walk to Berry Bush 11000480; two +20 parties kill the Sentinel of Winter
before the limit and two reach Nalorakk.

## Server

`update-time.txt`. No crash, ASSERT or FATAL.

## Raw

`../RAW-WINDOWS.md`.
