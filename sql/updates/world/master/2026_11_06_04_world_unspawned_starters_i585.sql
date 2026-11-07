-- Item 585: seven quest starters with no creature row (guide defect kind starter_unspawned), so the accept
-- steps of 14410, 27238, 27685, 25862, 27629, 24694 and 29133 are no longer dead and the head quests
-- 25447, 27239, 25587, 25863, 27632, 24695 and 29150 can be taken. Coordinates from spawn-scout (wowhead point).
-- z: 36487 creature-nearby gameobject 232508 (8 yd) checked against the map file ground (91.1-91.7);
--    38504 creature 364691 (27 yd); 41476 creature 345813 (21 yd); 47959 gameobject 206055 (7 yd), ground 111.0;
--    41252 creature 397403 (10 yd); 52753 creature 336816 (3 yd);
--    23569 (nearest spawn 214 yd away) = ground height of map 1 tile 36_40 (0001_36_40.map) at the point.
-- None is summoned (no smart_scripts action 12/56, creature_summon_groups row, scripts/ reference) and
-- every neighbouring spawn has PhaseId 0 / PhaseGroup 0, so the rows are unphased.
DELETE FROM `creature` WHERE `guid` BETWEEN 99275108 AND 99275114;
INSERT INTO `creature`
(`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnDifficulties`, `phaseUseFlags`, `PhaseId`, `PhaseGroup`,
 `terrainSwapMap`, `modelid`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`,
 `spawntimesecs`, `wander_distance`, `currentwaypoint`, `curHealthPct`, `MovementType`,
 `npcflag`, `unit_flags`, `unit_flags2`, `unit_flags3`, `ScriptName`, `StringId`, `VerifiedBuild`)
SELECT v.g, v.id, v.m, 0, 0, '0', 0, 0, 0, -1, 0, 0, v.x, v.y, v.z, 0,
       300, 0, 0, 100, 0, NULL, NULL, NULL, NULL, '', NULL, 69497
FROM (SELECT 99275108 AS g, 36487 AS id, 1 AS m, -1736.3935 AS x, 942.3825 AS y, 91.7389 AS z
      UNION ALL SELECT 99275109, 23569, 1, -2628.3300, -4314.0000, -1.1558
      UNION ALL SELECT 99275110, 41252, 0, -4889.5874, 3765.0623, -149.0000
      UNION ALL SELECT 99275111, 41476, 0, -7297.6497, 4440.5497, -318.3670
      UNION ALL SELECT 99275112, 47959, 1, -9433.0741, -964.8926, 111.8140
      UNION ALL SELECT 99275113, 38504, 1, -7505.8659, -1457.2686, -279.4690
      UNION ALL SELECT 99275114, 52753, 0, -11339.2296, -216.0500, 75.2972) v;
