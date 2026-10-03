# Item 332 follow-up - Innkeeper Jovia reposition (guid 11800200) - slice evidence

Slice: `joviafix` · branch `slice/joviafix` @ `339007e77c13` (bots tip) + one commit.
Change: new migration `sql/updates/world/master/2026_10_02_06_world_jovia_reposition.sql`.

## Migration contents (verbatim)

```sql
-- Item 332 follow-up - recenter Innkeeper Jovia (creature guid 11800200, entry 239630, Silvermoon
-- City hub, subzone 16645 Wayfarer's Rest, map 0) on the owner's own standing position inside the inn.
--
-- The previous 332 migration (2026_10_02_05_world_silvermoon_hub_spawns.sql) placed her from an
-- in-client .gps reading; the owner states that reading does not match the character's own
-- logged-out row.  Source of these four values: the live `characters` row of guid 4 'Andra'
-- (x 8456.677734, y -4920.370117, z 53.475388, orientation 1.56103) - the exact float32 the
-- database holds, same floor (delta z 0.0005) and subzone 16645, 8.37 yd from her old spot.
-- Every other row of that migration (the other 17 hub spawns, and 235787) is untouched.

UPDATE `creature` SET `position_x`=8456.677734, `position_y`=-4920.370117, `position_z`=53.475388, `orientation`=1.56103 WHERE `guid`=11800200;
```

## 1. `wow-sql-migration check --json --tree stacks/active/joviafix/tree`

```json
{ "verdict": "ok", "tree": "stacks/active/joviafix/tree", "local": "local_sql_fixes",
  "dbs": [ { "db": "world", "files": 129, "applied": 128,
             "pending": ["2026_10_02_06_world_jovia_reposition.sql"],
             "newestApplied": "2026_10_02_05_world_silvermoon_hub_spawns.sql",
             "stale": [], "upstreamStale": [], "duplicates": [], "drift": [],
             "archivedDrift": [], "orphans": [], "renameCollisions": [], "error": null }, ... ],
  "blockers": [], "warnings": [] }
```

## 2. Applied by the real updater on the slice worldserver (`op=build sqlOnly=true`)

```
>> Applying update "2026_10_02_06_world_jovia_reposition.sql" 'E6C726C'...
```

Read-back from the slice `world` DB:

```
guid      position_x  position_y   position_z  orientation
11800200  8456.68     -4920.37     53.4754     1.56103
```

## 3. Client proof (slice client, probe character Amelia, map 0)

`.go xyz 8456.677734 -4920.370117 53.475388 0`, then `.gps` (01-probe-gps-at-target.jpg):

```
You are indoors.
Map: 0 (Eastern Kingdoms) Zone: 15969 (Silvermoon City) Area: 16645 (Wayfarer's Rest)
X: 8456.677734 Y: -4920.370117 Z: 53.475388 Orientation: 0.000000
grid[47,22]cell[6,6] InstanceID: 0
ZoneX: 70.355736 ZoneY: 56.479431
GroundZ: -100000.000000 FloorZ: 53.474541 MinHeight: -100000.000000 Have height data (Map: 1 VMap: 1 MMap: 1)
PhaseShift:
* Flags 24, PersonalGuid: 0000000000000000 (N/A)
* Phases:
  27428 (Cosmetic - Lor'themar Theron at the Sanctum)
```

`.go creature 11800200`, `/target Innkeeper Jovia`, then a frame showing her (02-jovia-targeted.jpg),
then `.npc info` (03-npc-info.jpg):

```
NPC currently selected by player:
Name: Innkeeper Jovia
SpawnID: 11800200
GUID: Creature-0-1-0-0-239630-00000002EE
Entry: 239630
Faction: 35
NPC Flags: 65665
DisplayID: 138866 (Native: 138866)
Compatibility Mode: 0
Level: 83
EquipmentId: 0 (Original: 0)
Health (base): 47095 (max): 47095 (current): 47095
Movement type: HoverInitiallyEnabled: false, Chase: Run, Random: Walk,
InteractionPauseTimer: 180000
Unit Flags: 0
Unit Flags 2: 0
Unit Flags 3: 0
Dynamic Flags: 0
SpawnTime: Full:2m Remaining:0s
Loot: 0 Pickpocket: 0 Skinning: 0
InstanceID: 0
PhaseId: 0, PhaseGroup: 0
PhaseShift:
* Flags 8, PersonalGuid 0000000000000000 (N/A)
Armor: 387
Position: 8456.679688 -4920.370117 53.475399
AIName: ScriptName:
Template StringID: Spawn StringID:
Script StringID:
React state: AGGRESSIVE
Active AI: AggressorAI
Flags Extra: 0
NPC Flags: 65665
* has gossip menu (0x1)
* is vendor (generic) (0x80)
* is innkeeper (0x10000)
MechanicImmuneMask: 0x0
```

The targeted `.npc info` position `8456.679688 -4920.370117 53.475399` is the migrated row (the
4th decimal differs only in the printed float). PhaseId 0 = the plain phase, as authored.
