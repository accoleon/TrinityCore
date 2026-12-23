-- Goobers whose use spell is the only credit of a quest objective stand at their documented points, on the ground
DELETE FROM `gameobject` WHERE `guid` BETWEEN 99859005 AND 99859010;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnDifficulties`, `phaseUseFlags`, `PhaseId`, `PhaseGroup`, `terrainSwapMap`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`, `ScriptName`, `StringId`, `VerifiedBuild`) VALUES
(99859005, 527827, 0, 0, 0, '0', 0, 0, 0, -1, 7257, -4300, 88.67, 1.2, 0, 0, 0.564642, 0.825336, 300, 255, 1, '', NULL, 0),
(99859006, 537179, 0, 0, 0, '0', 0, 0, 0, -1, 7249, -4342, 111.05, 4.0, 0, 0, 0.909297, -0.416147, 300, 255, 1, '', NULL, 0),
(99859007, 537177, 0, 0, 0, '0', 0, 0, 0, -1, 7230, -4149, 84.55, 2.6, 0, 0, 0.963558, 0.267499, 300, 255, 1, '', NULL, 0),
(99859008, 527829, 0, 0, 0, '0', 0, 0, 0, -1, 7275, -4139, 88.83, 5.3, 0, 0, 0.472031, -0.881582, 300, 255, 1, '', NULL, 0),
(99859009, 527831, 0, 0, 0, '0', 0, 0, 0, -1, 7308, -4183, 89.3, 0.7, 0, 0, 0.342898, 0.939373, 300, 255, 1, '', NULL, 0),
(99859010, 537178, 0, 0, 0, '0', 0, 0, 0, -1, 7403, -4077, 64.54, 3.4, 0, 0, 0.991665, -0.128844, 300, 255, 1, '', NULL, 0);
