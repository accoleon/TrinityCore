-- Item 608: spawn quest NPC Rhea (46654) at the Dragon's Mouth, New Kargath and Hidden Clutch camps in Badlands.
INSERT INTO `creature`
(`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnDifficulties`, `phaseUseFlags`, `PhaseId`, `PhaseGroup`,
 `terrainSwapMap`, `modelid`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`,
 `spawntimesecs`, `wander_distance`, `currentwaypoint`, `curHealthPct`, `MovementType`,
 `npcflag`, `unit_flags`, `unit_flags2`, `unit_flags3`, `ScriptName`, `StringId`, `VerifiedBuild`)
SELECT v.g, v.id, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, v.x, v.y, v.z, 0,
       300, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 69497
FROM (SELECT 99275071 AS g, 46654 AS id, -7036.3 AS x, -2552.2 AS y, 252.3 AS z
      UNION ALL SELECT 99275072, 46654, -6724.1, -2459.4, 272.8
      UNION ALL SELECT 99275073, 46654, -6537.5, -2391.9, 293.3) v
WHERE NOT EXISTS (SELECT 1 FROM `creature` c WHERE c.`guid` = v.g);
