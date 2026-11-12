# Darnassus floor "lost between boots" - not reproduced; the reading is the under-the-world state

Slice `slice-906`, base `bots` 53a5ec3d8c. Bots: Halsey (guid 9, human warrior 14), Fanley (guid 10, human paladin
14), Kevyn (guid 11, human hunter 11); each `character_queststatus_rewarded` has no row for quest 25372, so each phase
shift holds exactly one visible terrain map, 719 (`.bots terrainprobe`: `visible maps [719 ]`). Goal `none` for all
three; staging by `.bots place` (exact point). The `.bots position` lines below are verbatim console replies.

Diagnostic `.bots terrainprobe <bot> <x> <y> <z>` (temporary, `terrainprobe-diagnostic.diff`): the bot's terrain map
at a point, `Map::GetHeight` with/without vmap, and for map 1 and every visible map the raw
`VMapManager::getHeight(id, x, y, z+2)` and the nearest poly of `MMapManager::GetNavMeshQuery(id, 1, 0)`.

## Before any reboot (boot 1, `.bots place` into Darnassus)
```
Bot 'Halsey' is online at (9838.5, 2431.6, 1315.8) map 1, orientation 1.21.
  area: terrain area 1662 zone 1657 (terrain map 719); bot area 1662 zone 1657
  ground: vmap 1315.78, no-vmap 1307.92, from top 1315.77; grid [13, 27]; flying 0 can_fly 1 swimming 0
  navmesh (map 719): nearest poly box 3 yd: poly at (9838.5, 2431.6, 1316.0), 0.2 yd away
Bot 'Fanley' is online at (9890.0, 2500.0, 1316.0) map 1, orientation 3.40.
  ground: vmap 1315.64, no-vmap 1306.37, from top 1318.02; grid [13, 27]; flying 0 can_fly 1 swimming 0
  navmesh (map 719): nearest poly box 3 yd: poly at (9890.0, 2500.0, 1318.6), 2.6 yd away
Bot 'Kevyn' is online at (9899.3, 2558.1, 1315.1) map 1, orientation 4.66.
  ground: vmap 1314.22, no-vmap 1314.22, from top 1314.22; grid [13, 27]; flying 0 can_fly 0 swimming 0
  navmesh (map 719): nearest poly box 3 yd: poly at (9899.3, 2558.1, 1314.5), 0.6 yd away
```

## After reboot 1 (`saveall`, `./dev-loop.sh --stack slice-906 --sql`; bots log in at the saved points)
The same three readings, digit for digit (Halsey 1315.78 / poly 0.2 yd, Fanley 1315.64 / 2.6 yd, Kevyn 1314.22 /
0.6 yd; terrain map 719, navmesh map 719).

## After reboot 2 (diagnostic build), relog, grid unload/reload
- Reboot 2: the same readings for Halsey and Fanley in Darnassus.
- Relog into a loaded grid (`.bots logout Fanley`, `.bots login Fanley`): Fanley `vmap 1315.64`, poly 2.6 yd.
- Grid unload/reload: all three placed in Rut'theran (grid [16, 30]) and left ~9 min (`GridCleanUpDelay` 300 s +
  `TerrainInfo::CleanupInterval` 1 min), then placed back, Kevyn first into the empty grid:
```
Bot 'Kevyn' is online at (9899.3, 2558.1, 1315.1) map 1, orientation 3.40.
  ground: vmap 1314.22, no-vmap 1314.22, from top 1314.22; grid [13, 27]; flying 0 can_fly 0 swimming 0
  navmesh (map 719): nearest poly box 3 yd: poly at (9899.3, 2558.1, 1314.5), 0.6 yd away
probe map 1 inst 0 (9838.5, 2431.6, 1315.8) grid [13, 27]: visible maps [719 ], terrain map 719; GetHeight vmap 1315.78 no-vmap 1307.92
  map 1: vmap height 1315.78; navmesh query yes, nearest poly (9838.5, 2431.6, 1316.0) 0.2 yd
  map 719: vmap height 1315.78; navmesh query yes, nearest poly (9838.5, 2431.6, 1316.0) 0.2 yd
```
Halsey and Fanley then read 1315.78 / 0.2 yd and 1315.64 / 2.6 yd again. Map 1 and map 719 give the same vmap height
and the same poly at every probed point.

## The reported reading is a bot more than 50 yd under the surface
`vmap -200000.00` (`Map::GetHeight`) needs the grid surface above z (`TerrainInfo::GetStaticHeight`,
TerrainMgr.cpp:699) and no vmap model below; a missing grid reads `-100000` (INVALID_HEIGHT) instead. `nearest poly
none within 50 yd` needs no poly within 50 yd vertically. Kevyn placed 64 yd under Darnassus:
```
Bot 'Kevyn' placed at (9899.30, 2558.10, 1250.00) map 1 (exact point).
  ground: vmap -200000.00, no-vmap -200000.00, from top 1314.22; grid [13, 27]; flying 0 can_fly 0 swimming 0
  navmesh (map 719): nearest poly none within 50 yd
  underworld: yes (floor below -200000.00, top-down ground 1314.22, poly within 5 yd none)
probe map 1 inst 0 (9899.3, 2558.1, 1250.0) grid [13, 27]: visible maps [719 ], terrain map 719; GetHeight vmap -200000.00 no-vmap -200000.00
  map 1: vmap height -200000.00; navmesh query yes, nearest poly none
  map 719: vmap height -200000.00; navmesh query yes, nearest poly none
```
The areatrigger-port staging point inside trigger 527 is itself under the floor: `(9947.5, 2628.0, 1316.5)` reads
`GetHeight vmap -200000.00 no-vmap -200000.00`, poly at z 1318.9 (2.4 yd above); `(9947.0, 2621.0, 1317.0)` reads
the same with the poly 0.6 yd above. Those are the areatrigger-port set's `landed at 9948,2628,1316 ... ground z
-200000` lines (Halsey and Fanley alike; raw `postfix-trace-Bots.log` lines 448 and 1048 in that set's archived
window).

## Reboot 3 with two bots saved under the surface (`acceptance.check`)
Fanley saved at (9890.0, 2500.0, 1200.0), Kevyn at (9899.3, 2558.1, 1250.0), Halsey on the floor; `saveall`, reboot:
```
INFO Bot 'Fanley' Travel.underworld.recovered trigger=login map=1 from=9890.0,2500.0,1200.0 ground_z=1318.02 floor_below=-200000.00 nearest_poly_dist=-1.0 method=ground to=9890.0,2500.0,1318.0 to_map=1
INFO Bot 'Kevyn' Travel.underworld.recovered trigger=login map=1 from=9899.3,2558.1,1250.0 ground_z=1314.22 floor_below=-200000.00 nearest_poly_dist=-1.0 method=ground to=9899.3,2558.1,1314.2 to_map=1
Bot 'Fanley' is online at (9890.0, 2500.0, 1318.0) map 1, orientation 3.40.
  ground: vmap 1318.01, no-vmap 1306.37, from top 1318.02; grid [13, 27]; flying 0 can_fly 1 swimming 0
  navmesh (map 719): nearest poly box 3 yd: poly at (9890.0, 2500.0, 1318.6), 0.6 yd away
Bot 'Kevyn' is online at (9899.3, 2558.1, 1314.2) map 1, orientation 3.40.
  ground: vmap 1314.22, no-vmap 1314.22, from top 1314.22; grid [13, 27]; flying 0 can_fly 0 swimming 0
  navmesh (map 719): nearest poly box 3 yd: poly at (9899.3, 2558.1, 1314.5), 0.3 yd away
```
`tools/observe/observe slice-906 check --since-boot acceptance.check`: 3 passed, 0 failed.

## Sarsam (guid 19, night elf druid 4, quest 28727) - not the same cause
Logged in staged with goal `none` at its saved point:
```
Bot 'Sarsam' is online at (10899.2, 917.3, 1444.3) map 1, orientation 3.14.
  ground: vmap 1444.29, no-vmap 1444.29, from top 1444.29; grid [11, 30]; flying 0 can_fly 0 swimming 0
  navmesh (map 719): nearest poly box 3 yd: poly at (10899.2, 917.3, 1444.8), 0.5 yd away
probe map 1 inst 0 (10899.2, 917.3, 1444.3) grid [11, 30]: visible maps [719 ], terrain map 719; GetHeight vmap 1444.29 no-vmap 1444.29
  map 1: vmap height 1342.25; navmesh query yes, nearest poly (10899.2, 917.3, 1444.8) 0.5 yd
  map 719: vmap height 1342.25; navmesh query yes, nearest poly (10899.2, 917.3, 1444.8) 0.5 yd
probe map 1 inst 0 (10945.1, 924.5, 1340.9) grid [11, 30]: visible maps [719 ], terrain map 719; GetHeight vmap 1340.85 no-vmap -200000.00
  map 1: vmap height 1340.85; navmesh query yes, nearest poly (10945.1, 924.5, 1341.3) 0.4 yd
  map 719: vmap height 1340.85; navmesh query yes, nearest poly (10945.1, 924.5, 1341.3) 0.4 yd
```
Sarsam stands on the terrain surface (1444.3) with a vmap floor 102 yd below it; its target (10945.1, 924.5, 1340.9)
is that lower floor, under the terrain surface (no-vmap -200000). Both have navmesh; map 1 and 719 agree. Its loop is
a route between two vertically stacked floors 46 yd apart in 2D, not a terrain-swap load.
