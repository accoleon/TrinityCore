# Evidence - roadmap item 234: LFG entrance for map 1592 Sporefall (and map 2950 verdict)

Slice `slice-entr234`, 2026-10-04. Migration
`sql/updates/world/master/2026_10_04_03_world_raid_entrances_sporefall_vault2950.sql` (applied hash
`D51B6BCB2FADA34A59F5F6C56BAA45E010912162`).

Authors ONE `world_safe_locs` row (id 200076, map 1592) plus the matching `areatrigger_teleport` row
(client `AreaTrigger` DB2 id 3530, `ContinentID 0`, unowned), exactly as
`2026_10_04_01_world_raid_entrances_midnight.sql` / `2026_10_04_02_world_raid_entrance_vault2522.sql`
do. `LFGMgr::LoadLFGDungeons` calls `GetMapEntranceTrigger(1592)` for each of the map's client LFG
entries; the destination comes from the WORLD-SAFE row, so `PortLocID` is the whole payload and the
trigger id only has to be a real, unowned client `AreaTrigger` DB2 record.

The second target, map 2950 "Vault of the Incarnates", is **not authorable** - the verdict and the
in-client failure are below.

All probes ran with `.gm on` (`.go` into a raid map is refused before `Map::CannotEnter`'s GM bypass).
Every `.gps` block below is the verbatim text the client received (`CHAT_MSG_SYSTEM`), captured to
SavedVariables by a local chat-capture hook in the slice's copy of `WowTestHarness`.

## Candidate summary - 1592 Sporefall

| # | source | authored x y z | arrival Z | GroundZ | FloorZ | grid | Area |
|---|---|---|---|---|---|---|---|
| c1 | **compiled guide, first step (chosen)** | 3900.3 -8675.19 (no z, sent 300) | 188.000076 | 10.729248 | 187.999313 | [39,15]cell[2,5] | 16298 Funggor Hollow |
| c2 | TaxiPathNode 11451 node0 | 4001.62 -8423.83 72.89 | 45.756241 | 45.758484 | 45.758484 | [39,16]cell[4,1] | 16297 Sporefall |
| c3 | TaxiPathNode 11451 node1 | 3976.07 -8458.88 71.40 | 45.636730 | 45.636414 | 45.636414 | [39,16]cell[3,1] | 16297 Sporefall |
| c4 | TaxiPathNode 11451 node2 | 3981.73 -8489.97 71.40 | 54.475986 | 40.288940 | 54.476269 | [39,16]cell[3,0] | 16297 Sporefall |
| c5 | TaxiPathNode 11451 node3 | 4010.35 -8553.93 58.72 | 30.844353 | 30.841370 | 30.841370 | [39,15]cell[4,7] | 16297 Sporefall |
| c6 | TaxiPathNode 11451 node4 | 3963.97 -8574.74 71.40 | 28.786116 | 28.781128 | 28.781128 | [39,15]cell[3,7] | 16297 Sporefall |
| c7 | corroborating prior-slice probe | 3980.209 -8565.625 (no z, sent 300) | 194.037552 | 29.814453 | 194.037384 | [39,15]cell[3,7] | 16297 Sporefall |

Every candidate lands on a walkable surface with `Have height data (Map: 1 VMap: 1 MMap: 1)` and the
correct `Zone: 16279 (Sporefall)`.

### c1 - compiled guide first positional step (3900.3 -8675.19, z sent 300) - CHOSEN

```
You are outdoors.
Map: 1592 (Sporefall) Zone: 16279 (Sporefall) Area: 16298 (Funggor Hollow)
X: 3900.300049 Y: -8675.190430 Z: 188.000076 Orientation: 0.000000
grid[39,15]cell[2,5] InstanceID: 2
 ZoneX: 3900.300049 ZoneY: -8675.190430
GroundZ: 10.729248 FloorZ: 187.999313 MinHeight: -500.000000 Have height data (Map: 1 VMap: 1 MMap: 1)
PhaseShift:
* Flags 9, PersonalGuid: 0000000000000000 (N/A)
* UiWorldMapAreaSwaps: 165,
```

### c2 - TaxiPathNode 11451 node0 (4001.62 -8423.83 72.89)

```
You are outdoors.
Map: 1592 (Sporefall) Zone: 16279 (Sporefall) Area: 16297 (Sporefall)
X: 4001.620117 Y: -8423.830078 Z: 45.756241 Orientation: 0.000000
grid[39,16]cell[4,1] InstanceID: 2
 ZoneX: 4001.620117 ZoneY: -8423.830078
GroundZ: 45.758484 FloorZ: 45.758484 MinHeight: -500.000000 Have height data (Map: 1 VMap: 1 MMap: 1)
PhaseShift:
* Flags 9, PersonalGuid: 0000000000000000 (N/A)
* UiWorldMapAreaSwaps: 165,
```

### c3 - TaxiPathNode 11451 node1 (3976.07 -8458.88 71.40)

```
You are outdoors.
Map: 1592 (Sporefall) Zone: 16279 (Sporefall) Area: 16297 (Sporefall)
X: 3976.070068 Y: -8458.879883 Z: 45.636730 Orientation: 0.000000
grid[39,16]cell[3,1] InstanceID: 2
 ZoneX: 3976.070068 ZoneY: -8458.879883
GroundZ: 45.636414 FloorZ: 45.636414 MinHeight: -500.000000 Have height data (Map: 1 VMap: 1 MMap: 1)
PhaseShift:
* Flags 9, PersonalGuid: 0000000000000000 (N/A)
* UiWorldMapAreaSwaps: 165,
```

### c4 - TaxiPathNode 11451 node2 (3981.73 -8489.97 71.40)

```
You are outdoors.
Map: 1592 (Sporefall) Zone: 16279 (Sporefall) Area: 16297 (Sporefall)
X: 3981.729980 Y: -8489.969727 Z: 54.475986 Orientation: 0.000000
grid[39,16]cell[3,0] InstanceID: 2
 ZoneX: 3981.729980 ZoneY: -8489.969727
GroundZ: 40.288940 FloorZ: 54.476269 MinHeight: -500.000000 Have height data (Map: 1 VMap: 1 MMap: 1)
PhaseShift:
* Flags 9, PersonalGuid: 0000000000000000 (N/A)
* UiWorldMapAreaSwaps: 165,
```

### c5 - TaxiPathNode 11451 node3 (4010.35 -8553.93 58.72)

```
You are outdoors.
Map: 1592 (Sporefall) Zone: 16279 (Sporefall) Area: 16297 (Sporefall)
X: 4010.350098 Y: -8553.929688 Z: 30.844353 Orientation: 0.000000
grid[39,15]cell[4,7] InstanceID: 2
 ZoneX: 4010.350098 ZoneY: -8553.929688
GroundZ: 30.841370 FloorZ: 30.841370 MinHeight: -500.000000 Have height data (Map: 1 VMap: 1 MMap: 1)
PhaseShift:
* Flags 9, PersonalGuid: 0000000000000000 (N/A)
* UiWorldMapAreaSwaps: 165,
```

### c6 - TaxiPathNode 11451 node4 (3963.97 -8574.74 71.40)

```
You are outdoors.
Map: 1592 (Sporefall) Zone: 16279 (Sporefall) Area: 16297 (Sporefall)
X: 3963.969971 Y: -8574.740234 Z: 28.786116 Orientation: 0.000000
grid[39,15]cell[3,7] InstanceID: 2
 ZoneX: 3963.969971 ZoneY: -8574.740234
GroundZ: 28.781128 FloorZ: 28.781128 MinHeight: -500.000000 Have height data (Map: 1 VMap: 1 MMap: 1)
PhaseShift:
* Flags 9, PersonalGuid: 0000000000000000 (N/A)
* UiWorldMapAreaSwaps: 165,
```

### c7 - corroborating prior-slice point (3980.209 -8565.625, z sent 300)

```
You are outdoors.
Map: 1592 (Sporefall) Zone: 16279 (Sporefall) Area: 16297 (Sporefall)
X: 3980.208984 Y: -8565.625000 Z: 194.037552 Orientation: 0.000000
grid[39,15]cell[3,7] InstanceID: 2
 ZoneX: 3980.208984 ZoneY: -8565.625000
GroundZ: 29.814453 FloorZ: 194.037384 MinHeight: -500.000000 Have height data (Map: 1 VMap: 1 MMap: 1)
PhaseShift:
* Flags 9, PersonalGuid: 0000000000000000 (N/A)
* UiWorldMapAreaSwaps: 165,
```

## Why c1 won (and what it is not)

Roadmap item 234 verified there is **no entrance anchor for 1592 anywhere**: no `world_safe_locs`,
`areatrigger_teleport` or `game_tele` row, and every mine tree carries only the name / map-id. So the
delivered anchor is the campaign's own sanitised positional source, the compiled bot guide
`Dungeon Guides\Midnight Raids\Sporefall` (`bot_guide_step`, `instance_map` 1592).

c1 resolves against client `UiMapAssignment` **68725**, whose `MapID` **is 1592** (`Region1`
3816.67,-8810.42 / `Region2` 4143.75,-8320.83), so (3900.3, -8675.19) is a genuine 1592 coordinate -
unlike the 2950 guide below, whose coordinates are 2522-derived. Its authored z is the client's
arrival `FloorZ` **187.999313** (the guide itself has no z; `GroundZ` 10.729248 is the raw terrain
below the instance platform), matching the 2026_10_04_01/02 precedent of correcting to `FloorZ`.
`Facing` 0, as for 3004.

Honest caveat: the guide's first positional step is the first boss's lair (Rotmire), not a portal -
no portal anchor exists for 1592. The alternatives were measured and are recorded above:
the client `TaxiPathNode` flight path 11451 (five aerial waypoints at z ~ 58..73 that settle on the
open Sporefall ground at z 28.78..54.48, c2..c6) and the prior-slice point c7 (which lands on a vmap
surface 164 yd above its own terrain, i.e. a mushroom cap). c1 was chosen because the guide is the
campaign's source of record and lands on a stable walkable floor (`FloorZ` 187.999313, height data
present, the player stood exactly on it). A later pass with a real entrance anchor could replace it.

## Map 2950 "Vault of the Incarnates" - NOT authorable

Facts up front: 2950 has no `UiMapAssignment` with `MapID 2950` (`wowdb2 find UiMapAssignment
--where MapID=2950` = 0 rows), so the guide's `(x, y)` for 2950 are the shared UiMap's **2522**
rectangle relabelled `instance_map=2950` - they are not independent 2950 measurements. The map has
no server zone/area, no walkable floor at any measured coordinate, and only a 20-tile extracted map
stub (against 2522's 182 tiles; 12 mmap tiles against 110).

### d1 - guide "first step" (-387.07 -106.32), settled 20 s from z 500

```
You are outdoors.
Map: 2950 (Vault of the Incarnates) Zone: 0 ( <unknown> ) Area: 0 ( <unknown> )
X: -387.070007 Y: -106.320000 Z: 0.000064 Orientation: 0.000000
grid[31,31]cell[2,6] InstanceID: 3
 ZoneX: -387.070007 ZoneY: -106.320000
GroundZ: 0.000000 FloorZ: 0.000000 MinHeight: -500.000000 Have height data (Map: 1 VMap: 1 MMap: 1)
PhaseShift:
* Flags 9, PersonalGuid: 0000000000000000 (N/A)
* UiWorldMapAreaSwaps: 165,
```

### d2 - 2522's own sourced entrance, probed ON 2950 (-1465 -215), settled 20 s from z 500

```
You are outdoors.
Map: 2950 (Vault of the Incarnates) Zone: 0 ( <unknown> ) Area: 0 ( <unknown> )
X: -1465.000000 Y: -215.000000 Z: 0.000594 Orientation: 0.000000
grid[29,31]cell[2,4] InstanceID: 3
 ZoneX: -1465.000000 ZoneY: -215.000000
GroundZ: 0.000000 FloorZ: 0.000000 MinHeight: -500.000000 Have height data (Map: 1 VMap: 1 MMap: 1)
PhaseShift:
* Flags 9, PersonalGuid: 0000000000000000 (N/A)
* UiWorldMapAreaSwaps: 165,
```

Both probes fell from z 500 straight through to z ~ 0 with `FloorZ` 0.000000 and `GroundZ` 0.000000 -
there is no terrain and no zone. (The same coordinate probed 1 s after `.go` still showed the character
mid-fall, Z 62.95 / 43.73; the 20 s settle shows it comes to rest at the void floor z ~ 0.)

### control - the same entrance coordinate on the REAL twin map 2522

```
Discovered Vault of the Incarnates: 350 experience gained
You are indoors.
Map: 2522 (Vault of the Incarnates) Zone: 14030 (Vault of the Incarnates) Area: 14030 (Vault of the Incarnates)
X: -1465.000000 Y: -215.000000 Z: 370.061066 Orientation: 0.000000
grid[29,31]cell[2,4] InstanceID: 4
 ZoneX: -1465.000000 ZoneY: -215.000000
GroundZ: 0.000000 FloorZ: 370.059631 MinHeight: -500.000000 Have height data (Map: 1 VMap: 1 MMap: 1)
PhaseShift:
* Flags 9, PersonalGuid: 0000000000000000 (N/A)
* UiWorldMapAreaSwaps: 165,
```

**Conclusion:** map 2950 is a floor-less client-only stub. Authoring a `world_safe_locs` row for it
would silence the finder lockout but teleport players into a void (they would fall to z ~ 0), so no
2950 row is written and its single lockout line is left in place on purpose.

## Id derivation

- migration id: `tools/sql-migration/wow-sql-migration next --db world --stream tree --slug
  raid_entrances_sporefall_vault2950` -> `2026_10_04_03_world_raid_entrances_sporefall_vault2950.sql`.
- `world_safe_locs`: our max id was 200075 -> 200076 allocated for 1592 (200077 left unused, 2950
  declined).
- client `AreaTrigger` DB2 ids with `ContinentID 0` unowned: the db2 set was `wowdb2 find AreaTrigger
  --where ContinentID=0` (484 records); after subtracting every id referenced by `areatrigger_teleport`,
  `areatrigger_tavern`, `areatrigger_template`, `areatrigger_involvedrelation`,
  `areatrigger_create_properties` and `areatrigger_scripts`, the lowest free ids are **3530** and
  3847. 3530 is used for 1592; 3847 is left unused (2950 declined).

## Boot / DBErrors (this slice)

`DBErrors.log` after the migration (first boot applied it):

```
1592=0
2950=1
total=3502
```

Before the migration the same file read 1592=**4**, 2950=**1**, total 3506; 3506 - 4 = 3502, and the
one 2950 line is unchanged (2950 declined on purpose). The four 1592 finder ids
(3266, 3265, 3214, 3215) now resolve `GetMapEntranceTrigger(1592)` and are back in the finder's pools.

```
>> Loaded 379 area trigger teleport definitions in 1 ms
```
(before: 378; +1, the single new definition.)

A second boot re-applied nothing: the restarted worldserver's `Server.log` has **0** `Applying update`
lines and still loads 379, and the `updates` row keeps the hash `D51B6BCB2FADA34A59F5F6C56BAA45E010912162`.
