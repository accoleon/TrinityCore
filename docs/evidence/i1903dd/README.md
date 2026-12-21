# i1903dd: where a +24 party's time goes before The Hoardmonger, and the offering gate's clocks (item 1903)

Base: bots b8da00ee6b4 (slice/i1903dc's patrol lane, wave 3 evidence). Staging: `../i1903cx/den-key24.stage` /
`den-key2.stage` as is, fresh suffixes, no GM command. Wave A xa-xi +24, xj +2; wave B ya-yi +24, yj +2; one build
(88f03e2f28f), run_id 5 of the archive, 30 min from each key start. An aborted wave (wa-wj, run_id 3, build 759e699 =
the first fix alone) ran 13 min and is not counted: its gate still opened and started its clock at 0 s.

Readers: `segments.py DB RUN` (1 s bins per party: fight / draw / walk / wait by cause; route pull starts; the gate and
The Hoardmonger), `../i1903cz/capacity2.py` (wipes, where, bosses, deaths), `../i1903db/summary.py`. Baseline: i1903dc wave 3
(`dc-w3-segments.md`, `../i1903dc/w3-capacity.md`, archive `$RUNTIME_ROOT/evidence/i1903dc/bots-events-final.sqlite.zst` run 5).

## 1. Where the time went in i1903dc wave 3 (va-vi)

| +24 median, s | span | fight | draw | walk | wait: healer hold | regroup | gate use | after the gate failed | other |
|---|---|---|---|---|---|---|---|---|---|
| key start to route pull 12 | 589 | 508 | 45 | 4 | 1 | 2 | 0 | 0 | 29 |
| key start to 1800 s | 1800 | 753 | 60 | 80 | 2 | 8 | 10 | **824** | 64 |

- Before route pull 12, 86% of the time is fighting; walking, holds, patrol gates and drinking are under 40 s per party
  together (no drink between pulls: `Items.consumable.used` category drink = 50 rows = the key-start preparation only).
- After route pull 12 every +24 party stood still for the rest of the key: **the offering gate gave up** (`Group.gate.failed
  reason=timeout` in 9/9, at 900-1066 s). `BotDungeonMgr::GateEval` started its 900 s clock when the Hoardmonger kill step was
  first evaluated, at the key start (`Group.gate.open` at 0 s, pick Berry Bush 11000478 130 yd away), while the route's 12
  pulls ran first; its 120 s stall clock gave up Berry Bush 11000478 and Salmon Pool 11000458 during the route (17
  `gave_up stalled` rows, 2 per party), so the gate had 0-5 of its 6 offerings when the 900 s ran out.

## 2. Changes (BotDungeonMgrMoveGate.cpp, BotDungeonMgrPuller.cpp, BotDungeonMgr.h)

- **The route comes before the gate**: the puller tries `PickRoutePull` before `GateEval`; a route pull of a step whose gate
  is pending (`GatePending`) keeps the step's give-up clocks, as the gate's evaluation did before.
- **The gate's clocks count the gate's own ticks**: a gap of 2 s or more between two evaluations (the party fought, or the
  route's pull came first) moves the 900 s clock and the stall clock on by the gap; a gap of 15 s drops the chosen spawn, so
  the next spawn is chosen from where the party stands (after route pull 12 the gate re-picks from the route 10-12 stand
  instead of walking back to the key-start pick).

This is a fix of the existing gate code where it lives (BotDungeonMgr's gate); no new run logic and no lane. Item 1918
(phase out BotDungeonMgr) owns moving the gate into a controller lane. No guide change: no strategy fact changed.

## 3. Results: two +24 waves (18 parties + two +2 copies), against i1903dc wave 3

| | i1903dc wave 3 (va-vi, 9) | this run (xa-xi, ya-yi, 18) |
|---|---|---|
| gate result (+24) | failed by timeout 9/9, 0-5 offerings | 6 offerings + 6 urns in 18/18 (12 uses each), no spawn given up during the route (1 stalled row, yg, in the gate stretch) |
| The Hoardmonger engaged (+24) | 0/9 | **17/18**; key s median 1122 (wave A 1126, wave B 1100), range 965-1502; yd (two trash wipes) used its last urn after 1388 s and did not engage by 1800 s |
| The Hoardmonger killed (+24) | 0 | **0** (21 boss wipes) |
| +2 copy: The Hoardmonger kill (key s) | 480 | 522 (xj), 479 (yj) |
| wipes per party, mean (max) | 0.22 (1) | 1.56 (3): boss 21 (rp 14: 18, the three `@12` rows are boss pulls whose carried route pulls had no route row), trash 7 (rp 1: 1, 3: 1, 10: 2, 11: 3) = 0.39 per party before the boss |
| deaths (+24) | 20: Spirit 10, Matriarch 5, Striker 3, Tender 2 | 436: The Hoardmonger 356, Spirit of Hunger 54, Matriarch 14, Gatherer 4, Striker 4, Tender 4 |
| route pull at 30 min | 12: 8, 11: 1 | 14 (the boss pull): 14, 12: 4 |

### Time to each route pull (median s from the key start; parties reaching it)

| route pull | 1 | 3 | 4 | 5 | 9 | 10 | 11 | 12 | Hoardmonger engaged |
|---|---|---|---|---|---|---|---|---|---|
| reference (first hit) | 21 | 24 | 26 | 27 | 69 | 115 | 121 | 124-133 | ~235-240 (route 13/14 at 235/239, kill 270) |
| i1903dc wave 3 | 16 (9) | 137 (8) | 185 (9) | 241 (5) | 302 (9) | 336 (9) | 407 (9) | 589 (8) | - (0) |
| this run | 16 (18) | 159 (16) | 213 (17) | 259 (17) | 325 (17) | 357 (18) | 442 (18) | 664 (17) | 1122 (17) |

Route pull 12 is 75 s later than wave 3 (median): fight +29 s and wait:other +25 s, carried by the five parties with a
trash wipe before it (xc, xe, xg, yd, ye: 765-1010 s); the wipe-free parties reach it at 560-700 s as in wave 3. The gate is
not evaluated between key start and route pull 12 in either build (no pick row between 0 s and route pull 12 in 18/18 here),
so the change does not act on that stretch; the trash wipe rate before the boss (0.39) is within wave 1-3's spread
(1.11 / 0.56 / 0.22).

### Segments per party (`ab-segments.md`; +24 median)

| window | span | fight | draw | walk | wait: healer hold | regroup | gate use | other |
|---|---|---|---|---|---|---|---|---|
| key start to route pull 12 | 664 | 537 | 47 | 7 | 3 | 1 | 0 | 54 |
| route pull 12 to The Hoardmonger engaged | 442 | 236 | 20 | 60 | 0 | 1 | 39 | 57 |
| key start to 1800 s | 1800 | 924 | 110 | 106 | 5 | 3 | 38 | 492 (the open boss encounters, below) |

Reference: route pull 12 at 124-133 s, the boss at ~240 s: about 110 s from route pull 12 to the boss, against our 442 s.

### Packs per gather

The capacity lane's +24 gathers are unchanged by this run (same decisions as wave 3: `ab-capacity.md`): the first gather 4
of 17 creatures (route pulls 1-2), then 2-5 creature pulls; the reference's two route gathers before the boss hold 17 and 16
creatures (`ab-anchors.txt`, gathers 1 and 2 at 20.8-29.1 s and 114.8-132.9 s). Distinct targets damaged per second: ours
2.3-2.7, the reference 5.6-10.0 (`audit-ab/report.md`).

## 4. What remains

### The gate stretch (route pull 12 to the boss): 442 s against about 110 s

All 18 +24 parties use the same six offerings in the same greedy order (`Group.gate.pick`: the fewest woken creatures, the
nearest among equals): Barrels of Apples 11000492 and 11000469 at the route 10-12 stand, Salmon Pool 11000458, **Berry Bush
11000478** (137 yd north; it summons a Keen-Eyed Striker), **Barrel of Apples 11000453** (203 yd south, 9 yd from route
pull 13's pack), **Salmon Pool 11000498** (4 yd from Spirit of Hunger 11000593, beside route pull 14's pack). So every party
fights, before the boss and away from it: the summoned Striker (18/18), route pull 13 and the route 15 Tender 11000591
(18/18), and **Spirit of Hunger 11000593 with route pull 14's pack** (18/18, its Territorial Matriarch 11000551 17/18; xa 891-1012 s, 121 s with three Starvation
Effigies). The stored references fight 11000593 in none of 24 runs (`../i1903dc/ref-spirits.txt`), and carry route pulls
13 and 14 into the boss at +21..+25. Proposed (not built): the gate's approach cost weighs a woken creature by its health
(a Spirit of Hunger outweighs a Thornclaw Gatherer), so Barrel of Apples 11000479 (cost 6 now, beside Thornclaw Gatherer
11000553) is taken before Salmon Pool 11000498 (cost 2: the Spirit counts as one off-route creature); and a spawn beside a
carried route pull's pack is used last, so its pack is drawn to the boss. Both belong in a controller lane (item 1918 owns
the gate's move out of BotDungeonMgr).

### The Hoardmonger at +24: fight time and party damage

17 parties engaged, none killed; 21 boss wipes; 222 of 361 boss-wipe deaths to Ravenous Bellow 1234681, 59 to Spoiled
Supplies 1234734, 44 melee, 10 to 1245593. Wiped pulls last 33-92 s (the reference's kill is about 30-35 s). 12 of the 20
boss encounters stay open 541-661 s: after the wipe call the members release while one member still fights, then run back
one by one into the boss and die again (xb: 26 deaths in encounter 2, every 40-60 s), so the boss never resets; this is the
wipe recovery's corpse run into a live encounter, owner item 1918 (the run's recovery leaves BotDungeonMgr), not built here.

Party damage per in-combat second, key start to the boss pull, against the reference's 0-270 s (`audit-ab/report.md`):
party **0.43**; Brewmaster 0.56, Restoration 1.07, Feral **0.28**, Outlaw 0.43, Arms 0.50. In 7+ target seconds the ratios are
0.56-1.00: most of the gap is the target count (ours 2.3-2.7 per second, the reference 5.6-10.0), i.e. the gather size the
capacity lane passes, then the area rotations. Largest ability gaps (ranked): Outlaw Blade Flurry 22482 /cs 0.26, Feral Rip
1079 0.20, Arms Reap the Storm 446005 0.29, Feral Rampant Ferocity 391710 0.15, Brewmaster Harmonic Surge 1271011 0.29, Arms
Cleave 845 0.33 and Bladestorm 50622 0.41, Feral Frantic Frenzy 1244079 0.15 and Dreadful Wound 441812 0.18, Arms
Dreadnaught 315961 0.24, Outlaw Blade Rush 271881 0.19. Not fixed here (rotations are out of this run's scope).

## Files

- `segments.py` - the 1 s bin reader; `dc-w3-segments.md` (i1903dc wave 3), `ab-segments.md` (this run, both waves)
- `ab-capacity.md` - capacity2.py on run 5 (decisions, wipes, bosses, deaths)
- `ab-anchors.txt` - the reference's gathers and our chains (`mplus-compare anchors`)
- `audit-ab/report.md`, `report.json` - `mplus-compare audit --window run --pulls 12` on both waves (18 +24 parties)
- `RAW-WINDOWS.md` - the telemetry archive
