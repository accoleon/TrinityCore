--
-- World data: Dungeon Finder entrances for THREE of the seven raid maps that
-- `2026_09_30_03_world_raid_lfg_entrances.sql` deliberately declined and `2026_10_03_05_world_raid_entrances_unresolved.sql`
-- declined a second time (roadmap item 234): map 2912 The Voidspire, map 2913 March on Quel'Danas
-- and map 3004 The Venomous Abyss.
--
-- THE GAP. All three maps have no `lfg_dungeon_template` row and no `areatrigger_teleport` row, so
-- `LFGMgr::LoadLFGDungeons` (LFGMgr.cpp) finds no target and logs, per finder id,
--
--   Failed to load dungeon The Voidspire (Id: 2912), cant find areatrigger for map 2912; it has no
--   usable teleport target and is locked out of the finder's queue.
--
-- (and the same for 2913 / 3004; the live `DBErrors.log` baseline is 2912=7, 2913=5, 3004=8), and
-- leaves the ids out of every pool (roadmap item 92).
--
-- THE MECHANISM, unchanged from the 2026_10_03_05 file. `ObjectMgr::LoadAreaTriggerTeleports`
-- validates `areatrigger_teleport.ID` against the client's `AreaTrigger` DB2 and `PortLocID` against
-- `world_safe_locs`, then `GetMapEntranceTrigger(map)` returns the first entry whose
-- `Loc.GetMapId() == map`. The destination map/coords/orientation come from the WORLD-SAFE, never
-- from the trigger id, so `PortLocID` is the whole payload and the trigger id only has to be a real
-- client `AreaTrigger` DB2 record (ContinentID 0, unplaced, so the client can never report it and
-- `GetGoBackTrigger` can never take it for an exit) that no `areatrigger_teleport` row owns yet.
--
-- THE ANCHORS:
--
--   map   instance             source
--   2912  The Voidspire        LoreWalker TDB mine `gameobject` 253127 "Instance Portal" on 2912
--   2913  March on Quel'Danas  same mine `gameobject` 253127 on 2913
--   3004  The Venomous Abyss   third-party RoleplayCore-12.1-ulatek `world_safe_locs` 9121002
--                              (sql/custom/world/Urlatek121/2026_09_08_00_mapping_baseline.sql:209),
--                              corroborated by their boss spawn 259927 on the same z.
--
-- For 2912 the mine's portal orientation is 2.33797; for 2913 it is 3.19405 (used verbatim as the
-- `Facing`, which `world_safe_locs` stores in DEGREES - cf. 2026_10_03_05). 3004 carries facing 0.
-- Every point was verified in-client with `.go xyz` + `.gps` (see
-- `docs/evidence/234-raid-entrances/entrances-3.md`). The candidate z was off the walkable floor for
-- 2912 (settled -261.214874, 4.89 yd below -256.327) and 2913 (settled 30.691328, 2.80 yd below
-- 33.4944), so both were corrected to the client's arrival `FloorZ` (the vmap surface the server
-- grounds the player on; on these two maps `.gps` reports a LOWER raw `GroundZ`, -275.881744 and
-- 23.204185, i.e. the terrain under the platform). 3004's candidate settled 0.15 yd from its
-- authored z (arrival 522.132019), so it is kept verbatim.
--
-- IDEMPOTENT: each DELETE names exactly the ids its INSERT then writes, so re-running the file
-- replaces only these six rows and cannot touch another map's entrance.
--

DELETE FROM `world_safe_locs` WHERE `ID` IN (200072,200073,200074);
INSERT INTO `world_safe_locs`
  (`ID`, `MapID`, `LocX`, `LocY`, `LocZ`, `Facing`, `TransportSpawnId`, `Comment`) VALUES
-- map 2912 The Voidspire - LoreWalker TDB gameobject 253127 "Instance Portal" (orientation 2.33797)
(200072, 2912, 3930.01, 1270.85, -261.214874, 2.33797, NULL, 'The Voidspire - Entrance (LoreWalker TDB gameobject 253127)'),
-- map 2913 March on Quel'Danas - same mine gameobject 253127 (orientation 3.19405)
(200073, 2913, 10115.4, -4616.84, 30.691328, 3.19405, NULL, 'March on Quel''Danas - Entrance (LoreWalker TDB gameobject 253127)'),
-- map 3004 The Venomous Abyss - the portal hall floor (navmesh, z 557.83) 35 yd east of LoreWalker TDB gameobject 253127
-- "Instance Portal" (-80.54, 0.03, 562.26), facing into the raid
(200074, 3004, -45.0, 0.0, 557.83, 0, NULL, 'The Venomous Abyss - Entrance (in front of LoreWalker TDB gameobject 253127)');

DELETE FROM `areatrigger_teleport` WHERE `ID` IN (3066,3106,3366);
INSERT INTO `areatrigger_teleport` (`ID`, `PortLocID`, `Name`) VALUES
-- map 2912 - client `AreaTrigger` DB2 3066 (ContinentID 0, unowned); PortLocID -> world_safe_locs 200072
(3066, 200072, 'The Voidspire - Entrance (world_safe_locs 200072)'),
-- map 2913 - client `AreaTrigger` DB2 3106 (ContinentID 0, unowned); PortLocID -> world_safe_locs 200073
(3106, 200073, 'March on Quel''Danas - Entrance (world_safe_locs 200073)'),
-- map 3004 - client `AreaTrigger` DB2 3366 (ContinentID 0, unowned); PortLocID -> world_safe_locs 200074
(3366, 200074, 'The Venomous Abyss - Entrance (world_safe_locs 200074)');
