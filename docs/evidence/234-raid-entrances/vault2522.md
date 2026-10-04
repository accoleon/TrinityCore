# Evidence - roadmap item 234: LFG entrance for map 2522 Vault of the Incarnates

Slice `slice-vault2522`, 2026-10-04. Migration
`sql/updates/world/master/2026_10_04_02_world_raid_entrance_vault2522.sql` (applied hash
`5C07D1EF99E88444B5955244DBCD690C99D1DF9B`).

Authors one `world_safe_locs` row (id 200075, map 2522) plus the matching `areatrigger_teleport` row
(client `AreaTrigger` DB2 id 3367, `ContinentID 0`, unowned), exactly as
`2026_10_04_01_world_raid_entrances_midnight.sql` / `2026_10_03_05_world_raid_entrances_unresolved.sql`
do. `LFGMgr::LoadLFGDungeons` calls `GetMapEntranceTrigger(2522)` for each of the map's nine client
LFG entries and the destination comes from the WORLD-SAFE row, so `PortLocID` is the whole payload and
the trigger id only has to be a real, unowned client `AreaTrigger` DB2 record.

## Candidates - every in-client probe (GM, `.go xyz <x> <y> <z> 2522` then `.gps`)

| # | source | authored x y z | MMap / height data | arrival Z | FloorZ | grid |
|---|---|---|---|---|---|---|
| c1 | mine `world_safe_locs` 20129 'Vault' | -965 -89 361 | MMap 1, height data | 360.240662 | 360.240601 | [30,31]cell[1,6] |
| c2 | mine `world_safe_locs` 20130 'Vault' | 648 224 293 | MMap 1, height data | 292.327820 | 292.327667 | [33,32]cell[1,3] |
| c3 | mine `world_safe_locs` 20154 'VaultofInc' | -1465 -215 371 | MMap 1, height data | 370.059784 | 370.059631 | [29,31]cell[2,4] |
| c4 | client AreaPOI 7346 'The Vault Approach' | -388.7 -160.5 354.1 | MMap 1, height data | 354.100006 | 354.105133 | [31,31]cell[2,5] |

All four land inside the instance on a walkable surface. No mine point lands in the entrance area:
the client's own entrance POI is only c4, and the `.gps` `Area` of every probe reads the parent zone
14030, i.e. the server's terrain has no distinct entrance sub-area to key the choice on. So the winner
is decided by provenance (below).

### c1 - mine world_safe_locs 20129 (-965 -89 361), verbatim

```
You are outdoors.
Map: 2522 (Vault of the Incarnates) Zone: 14030 (Vault of the Incarnates) Area:
14030 (Vault of the Incarnates)
X: -965.000000 Y: -89.000000 Z: 360.240662 Orientation: 0.000000
grid[30,31]cell[1,6] InstanceID: 2
 ZoneX: -965.000000 ZoneY: -89.000000
GroundZ: 0.000000 FloorZ: 360.240601 MinHeight: -500.000000 Have
height data (Map: 1 VMap: 1 MMap: 1)
PhaseShift:
 Flags: 9, PersonalGuid: 0000000000000000 (N/A)
 UiWorldMapAreaSwaps: 165,
```

### c2 - mine world_safe_locs 20130 (648 224 293), verbatim

```
You are indoors.
Map: 2522 (Vault of the Incarnates) Zone: 14030 (Vault of the Incarnates) Area:
14030 (Vault of the Incarnates)
X: 648.000000 Y: 224.000000 Z: 292.327820 Orientation: 0.000000
grid[33,32]cell[1,3] InstanceID: 2
 ZoneX: 648.000000 ZoneY: 224.000000
GroundZ: 0.000000 FloorZ: 292.327667 MinHeight: -500.000000 Have
height data (Map: 1 VMap: 1 MMap: 1)
PhaseShift:
 Flags: 9, PersonalGuid: 0000000000000000 (N/A)
 UiWorldMapAreaSwaps: 165,
```

### c3 - WINNER, mine world_safe_locs 20154 (-1465 -215 371), verbatim

```
You are indoors.
Map: 2522 (Vault of the Incarnates) Zone: 14030 (Vault of the Incarnates) Area:
14030 (Vault of the Incarnates)
X: -1465.000000 Y: -215.000000 Z: 370.059784 Orientation: 0.000000
grid[29,31]cell[2,4] InstanceID: 2
 ZoneX: -1465.000000 ZoneY: -215.000000
GroundZ: 0.000000 FloorZ: 370.059631 MinHeight: -500.000000 Have
height data (Map: 1 VMap: 1 MMap: 1)
PhaseShift:
 Flags: 9, PersonalGuid: 0000000000000000 (N/A)
 UiWorldMapAreaSwaps: 165,
```

### c4 - client AreaPOI 7346 'The Vault Approach' (-388.7 -160.5 354.1), verbatim

```
You are outdoors.
Map: 2522 (Vault of the Incarnates) Zone: 14030 (Vault of the Incarnates) Area:
14030 (Vault of the Incarnates)
X: -388.700012 Y: -160.500000 Z: 354.100006 Orientation: 0.000000
grid[31,31]cell[2,5] InstanceID: 2
 ZoneX: -388.700012 ZoneY: -160.500000
GroundZ: 0.000000 FloorZ: 354.105133 MinHeight: -500.000000 Have
height data (Map: 1 VMap: 1 MMap: 1)
PhaseShift:
 Flags: 9, PersonalGuid: 0000000000000000 (N/A)
 UiWorldMapAreaSwaps: 165,
```

## Why c3 (mine 20154) won

The LoreWalker TDB mine is the campaign's anchor source of record (item 335 used mine rows for maps
2481 and 2549). Its rows on 2522:

    20129  2522  -965  -89  361  6.2    'Vault'
    20130  2522   648  224  293  2.09   'Vault'
    20154  2522 -1465 -215  371  0.311  'VaultofInc'

20154 is the mine's own instance-entrance row: it sits in the mine's block of "<instance> Entrance"
anchors - 20151 The Nokhud Offensive, 20152 Ruby Life Pools, 20153 Amirdrassil (the row the
`2026_10_03_05` file used for map 2549), 20154 Vault of the Incarnates ('VaultofInc'), 20155 Azure
Vault - and its comment names the instance. 20129/20130 sit in the unrelated 2444 Azure Span waypoint
block (`Oh Nara`, `Azure Span`) with a generic 'Vault' comment. So 20154 is the mine's entrance anchor
for 2522.

The authored z 371 is 0.94 yd above the walkable surface (FloorZ 370.059631), so it is corrected to
the client's arrival `FloorZ` (the 2912/2913 precedent: the server grounds the arrival on `FloorZ`,
which `.gps` reports separately from the raw `GroundZ`; here `GroundZ` is 0.000000 because the map has
only the vmap surface, `MMap: 1`).

The client AreaPOI 7346 'The Vault Approach' (c4) is on-mesh but is client-only data, not the
campaign's anchor source, and its `.gps` `Area` is the parent zone (no server-side entrance sub-area),
so the mine row 20154 is used.

## `.go` into the instance needs GM mode

`.go xyz ... 2522` from a normal (non-GM-mode) player aborts and the client shows "This raid is not yet
available on Normal difficulty.": `Map::CannotEnter` (Map.cpp:1819-1825) checks
`GetDownscaledMapDifficultyData` and the raid requirements BEFORE its `player->IsGameMaster()` bypass,
and 2522 is a real dungeon-flagged map with level-70 `MapDifficulty` 14/15/16/17, so a level-17
character is refused. All probes above ran after `.gm on`.

## Boot (DBErrors.log, this slice)

```
total=702
map2522=0
map1592=4
map2950=1
```

Before the migration the same slice log read 711 total with 9 map-2522 lines (the live baseline is
also 9); 702 = 711 - 9, and the two out-of-scope maps (1592=4, 2950=1) are unchanged.

```
>> Loaded 378 area trigger teleport definitions in 0 ms
```
(before: 377.)

A second restart re-applied nothing: 0 `Applying update` lines in `Server.log`, and the `updates` row
keeps the hash `5C07D1EF99E88444B5955244DBCD690C99D1DF9B`.

The nine client LFG entries for map 2522 (LFGDungeons DB2 2370/2371/2372/2388/2389/2390/2703/2705/2706)
now resolve `GetMapEntranceTrigger(2522)` and are back in the finder's pools.
