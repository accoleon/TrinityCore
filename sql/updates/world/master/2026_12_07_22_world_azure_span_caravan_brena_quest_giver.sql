-- The caravan Brena who appears after Catch the Caravan gives Howling in the Big Tree Hills and Snap the Traps.
-- The spawn stands beside the Brena who takes Catch the Caravan and copies her map, phase and difficulty columns.

DELETE FROM `creature` WHERE `guid` = 99483110;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnDifficulties`, `phaseUseFlags`, `PhaseId`, `PhaseGroup`, `terrainSwapMap`, `modelid`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `currentwaypoint`, `MovementType`, `VerifiedBuild`) VALUES
(99483110, 191810, 2444, 0, 0, '0', 0, 0, 0, -1, 0, 0, -3609.5, 1652, 529.554, 4.32167, 300, 0, 0, 0, 0);

DELETE FROM `creature_queststarter` WHERE `id` = 191810 AND `quest` IN (65866, 65867);
INSERT INTO `creature_queststarter` (`id`, `quest`, `VerifiedBuild`) VALUES
(191810, 65866, 0),
(191810, 65867, 0);
