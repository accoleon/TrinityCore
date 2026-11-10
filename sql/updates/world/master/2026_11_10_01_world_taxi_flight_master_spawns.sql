-- Item 699: spawn the 23 flight masters LibTaxi names whose creature row is missing.
-- Positions: wowhead g_mapperData (each within 12 yd of its DB2 TaxiNodes position), z = `.bots position`
-- "ground: vmap" measured on the slice at (x, y). Exceptions: 43225 Brogdul stands on the Stygian Bounty's
-- deck (gameobject 203398), z = the TaxiNodes 610 PosZ 9.78, as the deckhands (42424, z 8.2-10.8); the
-- vmap ground below is the sea floor. 142478 and 138022: the measuring bot was below the terrain, z = the
-- ground from the top. Guid block 99300000..99300022 is unused.

SET @CGUID := 99300000;

DELETE FROM `creature` WHERE `guid` BETWEEN @CGUID+0 AND @CGUID+22;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnDifficulties`, `phaseUseFlags`, `PhaseId`, `PhaseGroup`, `terrainSwapMap`, `modelid`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `currentwaypoint`, `curHealthPct`, `MovementType`, `npcflag`, `ScriptName`, `StringId`, `VerifiedBuild`) VALUES
(@CGUID+0, 43225, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, -6870.08, 4253.27, 9.78, 3.936, 120, 0, 0, NULL, 0, NULL, '', NULL, 0),
(@CGUID+1, 43289, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, -7187.72, 3916.75, 0.99, 3.510, 120, 0, 0, NULL, 0, NULL, '', NULL, 0),
(@CGUID+2, 43295, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, -7207.12, 3926.45, 14.86, 3.352, 120, 0, 0, NULL, 0, NULL, '', NULL, 0),
(@CGUID+3, 6726, 1, 0, 0, '0', 0, 0, 0, -1, 0, 0, -1766.37, 3262.23, 5.15, 2.206, 120, 0, 0, NULL, 0, NULL, '', NULL, 0),
(@CGUID+4, 84508, 1116, 0, 0, '0', 0, 0, 0, -1, 0, 0, 4640.98, 1190.73, 136.42, 4.944, 120, 0, 0, NULL, 0, NULL, '', NULL, 0),
(@CGUID+5, 90639, 1220, 0, 0, '0', 0, 0, 0, -1, 0, 0, 1410.81, 7142.7, 61.32, 3.543, 120, 0, 0, NULL, 0, NULL, '', NULL, 0),
(@CGUID+6, 100559, 1220, 0, 0, '0', 0, 0, 0, -1, 0, 0, 3899.38, 3503.65, 800.49, 3.574, 120, 0, 0, NULL, 0, NULL, '', NULL, 0),
(@CGUID+7, 111418, 1220, 0, 0, '0', 0, 0, 0, -1, 0, 0, -1805.41, 6417.85, 177.98, 5.945, 120, 0, 0, NULL, 0, NULL, '', NULL, 0),
(@CGUID+8, 111420, 1220, 0, 0, '0', 0, 0, 0, -1, 0, 0, 1795.79, 1818.98, 298.34, 5.297, 120, 0, 0, NULL, 0, NULL, '', NULL, 0),
(@CGUID+9, 139179, 1642, 0, 0, '0', 0, 0, 0, -1, 0, 0, -144.08, 1918.28, 452.06, 3.948, 120, 0, 0, NULL, 0, NULL, '', NULL, 0),
(@CGUID+10, 139180, 1642, 0, 0, '0', 0, 0, 0, -1, 0, 0, -1283.7, 259.23, 280.42, 3.124, 120, 0, 0, NULL, 0, NULL, '', NULL, 0),
(@CGUID+11, 139181, 1642, 0, 0, '0', 0, 0, 0, -1, 0, 0, -696.97, 1952.14, 714.81, 4.720, 120, 0, 0, NULL, 0, NULL, '', NULL, 0),
(@CGUID+12, 142478, 1642, 0, 0, '0', 0, 0, 0, -1, 0, 0, 1313.77, 1649.62, 40.76, 3.690, 120, 0, 0, NULL, 0, NULL, '', NULL, 0),
(@CGUID+13, 148157, 1642, 0, 0, '0', 0, 0, 0, -1, 0, 0, -1847.87, 1207.26, 53.36, 4.555, 120, 0, 0, NULL, 0, NULL, '', NULL, 0),
(@CGUID+14, 132044, 1643, 0, 0, '0', 0, 0, 0, -1, 0, 0, -318.55, 981.54, 1.02, 4.747, 120, 0, 0, NULL, 0, NULL, '', NULL, 0),
(@CGUID+15, 134842, 1643, 0, 0, '0', 0, 0, 0, -1, 0, 0, 2128.27, 346.25, 127.76, 2.012, 120, 0, 0, NULL, 0, NULL, '', NULL, 0),
(@CGUID+16, 134844, 1643, 0, 0, '0', 0, 0, 0, -1, 0, 0, 2642.8, 1141.04, 98.59, 3.565, 120, 0, 0, NULL, 0, NULL, '', NULL, 0),
(@CGUID+17, 134850, 1643, 0, 0, '0', 0, 0, 0, -1, 0, 0, 2741.17, -959.48, 85.12, 4.231, 120, 0, 0, NULL, 0, NULL, '', NULL, 0),
(@CGUID+18, 138022, 1643, 0, 0, '0', 0, 0, 0, -1, 0, 0, 346.58, 3158.34, 367.94, 2.799, 120, 0, 0, NULL, 0, NULL, '', NULL, 0),
(@CGUID+19, 138251, 1643, 0, 0, '0', 0, 0, 0, -1, 0, 0, 4133.43, -107.92, 208.32, 4.794, 120, 0, 0, NULL, 0, NULL, '', NULL, 0),
(@CGUID+20, 140533, 1643, 0, 0, '0', 0, 0, 0, -1, 0, 0, -802.83, 1040.86, 50.77, 3.119, 120, 0, 0, NULL, 0, NULL, '', NULL, 0),
(@CGUID+21, 140939, 1643, 0, 0, '0', 0, 0, 0, -1, 0, 0, 621.98, 1746.92, 1.35, 4.271, 120, 0, 0, NULL, 0, NULL, '', NULL, 0),
(@CGUID+22, 150634, 1643, 0, 0, '0', 0, 0, 0, -1, 0, 0, 3282.32, 4900.43, 3.58, 0.000, 120, 0, 0, NULL, 0, NULL, '', NULL, 0);
