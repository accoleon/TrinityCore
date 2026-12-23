-- A gameobject a quest objective needs has a spawn at the point the route guide names, on the ground.

DELETE FROM `gameobject` WHERE `guid` = 99829001;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnDifficulties`, `phaseUseFlags`, `PhaseId`, `PhaseGroup`, `terrainSwapMap`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`, `ScriptName`, `StringId`, `VerifiedBuild`) VALUES
(99829001, 381968, 2444, 0, 0, '0', 0, 0, 0, -1, 1103.95, -1033.51, 498.62, 0, 0, 0, 0, 1, 300, 255, 1, '', NULL, 0);
