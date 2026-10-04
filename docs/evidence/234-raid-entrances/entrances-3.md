# Evidence - roadmap item 234: LFG entrances for raid maps 2912 / 2913 / 3004

Slice `slice-raid-ent-3`, 2026-10-04. Migration
`sql/updates/world/master/2026_10_04_01_world_raid_entrances_midnight.sql` (applied hash
`A05FBD92B004FFB8F18400E6AA8695F799390A7D`).

Authors one `world_safe_locs` row per instance map plus the matching `areatrigger_teleport` row
(client `AreaTrigger` DB2 id, `ContinentID 0`, unowned), exactly as `2026_10_03_05` does:

| map | name | world_safe_locs | areatrigger_teleport | entry z | source |
|---|---|---|---|---|---|
| 2912 | The Voidspire | 200072 | 3066 | -261.214874 | LoreWalker TDB gameobject 253127 |
| 2913 | March on Quel'Danas | 200073 | 3106 | 30.691328 | LoreWalker TDB gameobject 253127 |
| 3004 | The Venomous Abyss | 200074 | 3366 | 522.28202 | RoleplayCore-12.1-ulatek world_safe_locs 9121002 |

## Boot (DBErrors.log)

Per-map `cant find areatrigger for map <N>;` counts on a clean boot (log cleared, then restarted):

```
total=711
map2912=0
map2913=0
map3004=0
map1592=4
map2950=1
```

Baseline (live) was 2912=7, 2913=5, 3004=8; 1592 (4) and 2950 (1) are out of scope and unchanged.

```
>>> Loaded 377 area trigger teleport definitions in 1 ms
```
(live baseline was 374; +3 rows, as expected).

A second restart re-applied nothing: `Applying update` is absent from the boot log and
`grep -c raid_entrances_midnight Server.log` = 0; the `world.updates` row keeps the same hash.

## In-client `.gps` (GM, verbatim)

Note: this client build's `.gps` prints both `GroundZ` (raw terrain, `GetMapHeight(MAX_HEIGHT)`) and
`FloorZ` (the surface under the player). On 2912/2913 the raw `GroundZ` is BELOW the walkable
platform, and the server grounds the arrival on `FloorZ`; the candidate z was corrected to that
arrival surface. 3004's candidate settled 0.15 yd from its authored z and is kept verbatim.

### 2912 The Voidspire - `.go xyz 3930.01 1270.85 -261.214874 2912`

```
You are outdoors.
Map: 2912 (The Voidspire) Zone: 16840 (The Voidspire) Area: 16829 (The Approach)
X: 3930.010010 Y: 1270.849376 Z: -261.214874 Orientation: 0.000000
grid[39,34]cell[2,3] InstanceID: 2
 ZoneX: 86.591980 ZoneY: 26.900923
GroundZ: -275.881744 FloorZ: -261.214874 MinHeight: -500.000000 Have height data (Map: 1 VMap: 1 MMap: 1)
PhaseShift:
 Flags: 9, PersonalGuid: 0000000000000000 (N/A)
 UiWorldMapAreaSwaps: 165,
```

### 2913 March on Quel'Danas - `.go xyz 10115.4 -4616.84 30.691328 2913`

```
You are indoors.
Map: 2913 (March on Quel'Danas) Zone: 16342 (Isle of Quel'Danas) Area: 16342 (Isle of Quel'Danas)
X: 10115.400391 Y: -4616.839844 Z: 30.691328 Orientation: 0.000000
grid[50,23]cell[7,2] InstanceID: 3
 ZoneX: 10115.400391 ZoneY: -4616.839844
GroundZ: 23.204185 FloorZ: 30.691328 MinHeight: -500.000000 Have height data (Map: 1 VMap: 1 MMap: 1)
PhaseShift:
 Flags: 9, PersonalGuid: 0000000000000000 (N/A)
 UiWorldMapAreaSwaps: 165,
```

### 3004 The Venomous Abyss - `.go xyz 171.42431 -3.05276 522.28202 3004`

```
You are indoors.
Map: 3004 (The Venomous Abyss) Zone: 16915 (The Venomous Abyss) Area: 17880 (The Soulcoil Well)
X: 171.424316 Y: -3.052760 Z: 522.132019 Orientation: 0.000000
grid[32,31]cell[2,7] InstanceID: 4
 ZoneX: 171.424316 ZoneY: -3.052760
GroundZ: 0.000000 FloorZ: 522.132019 MinHeight: -500.000000 Have height data (Map: 1 VMap: 1 MMap: 1)
PhaseShift:
 Flags: 9, PersonalGuid: 0000000000000000 (N/A)
 UiWorldMapAreaSwaps: 165,
```

Server-side corroboration (`characters` row for Amelia, after `saveall`, standing at 3004):

    name   map   position_x  position_y  position_z  orientation  zone
    Amelia 3004  171.424     -3.05276    522.132     0            16915

## Out-of-scope probe - 1592 Sporefall (NOT authored)

`.go xyz 3980.209 -8565.625 500 1592`:

```
You are outdoors.
Map: 1592 (Sporefall) Zone: 16279 (Sporefall) Area: 16297 (Sporefall)
X: 3980.208984 Y: -8565.625000 Z: 194.037277 Orientation: 0.000000
grid[39,15]cell[3,7] InstanceID: 5
 ZoneX: 3980.208984 ZoneY: -8565.625000
GroundZ: 29.814453 FloorZ: 194.037399 MinHeight: -500.000000 Have height data (Map: 1 VMap: 1 MMap: 1)
PhaseShift:
 Flags: 9, PersonalGuid: 0000000000000000 (N/A)
 UiWorldMapAreaSwaps: 165,
```

The candidate z (500) is 306 yd above the floor: no entrance point is authored for 1592 (or 2950).
