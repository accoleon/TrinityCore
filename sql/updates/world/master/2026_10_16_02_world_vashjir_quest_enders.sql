-- Item 483: spawn the three Vashj'ir quest enders that have no creature row
-- (ledger reason turnin_ender_not_spawned). Coordinates from spawn-scout (item 482).
INSERT INTO `creature`
(`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnDifficulties`, `phaseUseFlags`, `PhaseId`, `PhaseGroup`,
 `terrainSwapMap`, `modelid`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`,
 `spawntimesecs`, `wander_distance`, `currentwaypoint`, `curHealthPct`, `MovementType`,
 `npcflag`, `unit_flags`, `unit_flags2`, `unit_flags3`, `ScriptName`, `StringId`, `VerifiedBuild`)
SELECT v.g, v.id, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, v.x, v.y, v.z, 0,
       300, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 69497
FROM (SELECT 99275068 AS g, 39881 AS id, -6612.1831 AS x, 4275.6497 AS y, -562.8750 AS z
      UNION ALL SELECT 99275069, 41324, -5136.2624, 3283.1040, -118.0000
      UNION ALL SELECT 99275070, 41600, -6883.9832, 5967.6330, -764.7720) v
WHERE NOT EXISTS (SELECT 1 FROM `creature` c WHERE c.`id` = v.id);
