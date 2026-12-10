# Run 56: ranged dealers standing in a Latent Cultist area (Nek'zali the Soulcoiler, raid finder wing 3316, DungeonEncounter 3470)

Slice `slice-i1385-r56`, based on `bots` (c194646875). `bots.conf`: `Bot.Raid.Enabled = 1`, `Bot.Raid.DungeonId = "3316"`,
`Bot.Debug.SpellHits = 1`, `Bot.Debug.CombatMetrics = 1`; `Bot.Raid.PartiesPerWing = 2` (`reload config`) before the
second roster, so it got its own instance while the first roster held its group. Rosters: run 51's `wing1-vb.stage`
under the fresh suffixes `xc` (organic pull, encounter 1) and `yc` (ledge pull, encounter 2); `stage-library check`: the
one acknowledged `role` finding of every finder roster; 501/501 lines ok each.

## Cause (run 54's raw rows, `stacks/evidence-archive-2026-12-09/docs/evidence/i1385/run54-ww-elemental/pull1/`)
- 1288554 is in the fight: DB2 SpellEffect 1306664 / 1317832 (difficulty 15) are an aura (periodic damage every 1000 ms,
  aura 3) plus a 40% snare (1317830, aura 33) on the unit, infinite duration (DurationIndex 21). Areatriggers 42081 /
  42390 (6 yd sphere, `areatrigger_template_actions` casts 1288554 on entry) apply it; the core removes it on exit. The
  sphere's test is `Unit::IsWithinDist` (3D, plus the player's combat reach): about 7.5 yd from the centre.
- The bots saw it: `Combat/avoid/hazard` `what ground` `spell_id 1288554` `radius 6` at 87.6 s for Argyllqa and 87.8 s
  for Joelqa (`hazard_x 178.9, hazard_y -4.1`, the Latent Cultist laid at 75.7 s), escape spot (183.3, 8.3).
- The escape never left the area. `BotSteer::MoveTo` runs every walk through `BotEncounter::DetourFor`, and its
  `HazardDetour` leaves the hazard the bot stands in out of its disks ("the escape's"), then routes round the first
  other hazard on the line: the Latent Cultist at (182.7, -1.9), 4.4 yd from the first. Its rim points (9.8 yd ring)
  at (174.2, -6.8) and (177.8, -10.4) are 5.4 and 6.4 yd from the first area's centre, inside it. The bot walked from one
  to the other and back: 29 `steer leg` `caller hazard` orders to each for Argyllqa, 25-27 for Joelqa, and 16-17 to each of the
  (173.8, -7.0) / (177.6, -10.8) pair, from 87.6 s to the end, taking 104 and 105 ticks. Each walk stopped its cast: 28.0 and 26.7 casts a
  minute.
- The stand picker was not the cause: the bots entered the area on a 3 yd chase toward an Echo of Jawae (target switch at
  87.2 s, `dps_spot` reason `out_of_range`), and the 100 s after it were the hazard escape's.

## Fixes
| where | change |
|---|---|
| `BotEncounter.cpp` `HazardDetour` | the hazards the bot stands in are kept as `inside` disks: a rim waypoint inside one is no waypoint, and the plain `CircleDetour` fallback is dropped when its point lies inside one (the straight walk out is kept) |
| `BotHazardMgr.cpp` `ChooseEscapeSpot` | an escape spot whose straight walk crosses another ground shape the bot stands outside ranks after the spots whose walk does not (`WalkCrossesOtherShape`, +1000 within the posture tier) |
| `BotAI.cpp` `UpdateStandSpot` | in a boss fight, a stand from which no walk reaches the target, the encounter's boss nor the two nearest members (tested once a second, per yard moved) is a navmesh island: the picker skips the 1.5 s miss grace and the cast wait and interrupts the cast to step off |

Nek'zali's policy data in `BotEncounter.cpp` (`Policies()`) is unchanged.

## Retail (`wcl-cultist-taken.txt`, `scripts/wcl_cultist.py`)
Warcraft Logs Nek'zali raid finder kills (12 fights from the Elemental, Affliction and Frost rankings), damage taken from
1288554 per player: the largest player total per kill has a median of 0.89 M (max 2.08 M, median 9.5 hits); the
per-kill median player 0.21 M.

## Pulls
| pull | roster | binary | kill | deaths | largest 1288554 taken | Argyll | Joel | Yves |
|---|---|---|---|---|---|---|---|---|
| run 51 pull 2 | vb | - | 246.0 s | 0 | - | 47.3 cpm | 36.8 | 35.1 |
| run 54 pull 1 | qa | 35d370738d | 265.5 s | 0 | Joelqa 9.11 M (105 hits), Argyllqa 8.41 M (104) | 28.0 | 26.7 | 40.0 |
| 1 (organic) | xc | c194646875 + this fix (b436133720) | 249.3 s | 0 | Wgwarrxc 0.48 M (5 hits); no ranged bot hit | 54.9 | 41.9 | 37.3 |
| 2 (ledge teleport) | yc | same | 245.6 s | 0 | Halseyyc 0.60 M (11 hits); no ranged bot hit | 52.3 | 40.5 | 40.8 |

`casting-loss-encounter-{1,2}.txt` (run 51's `casting_loss.py`): casts a minute alive. Encounter reports:
`pull-encounter-{1,2}.txt|json` (`telemetry encounter 1 --wcl`): Argyllxc active 84.0% (run 54: 41.8%), vs_ref 0.51; Joelxc
85.4%, vs_ref 0.84.

## Staged ledge (`staged-ledge-encounter-2-wgmageyc.txt`, run 53's `staged_ledge.py`)
Encounter 2 (roster `yc`, fresh instance): `.bots teleport Wgmageyc 152.7 -15.9 531.5` about 20 s into the fight.
`dps_spot` `from island_exit` at 0.6 s, on the floor (158.3, -9.2, 522.1) at 2.1 s (run 53 pull 15: 6.5 s and 8.6 s);
16 casts in the 18 s after.

## Left
- Kill 249.3 s against the 235 s target.
- Arc stand pacing between rim waypoints of the no-go disk and the Latent Cultists (run 53 Kozalnd, Gregoryne), and the
  `dest_z 0` / `path_type 8` melee orders: not reproduced here and not traced.
