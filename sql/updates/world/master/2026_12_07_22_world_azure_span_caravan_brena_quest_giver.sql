-- Brena (191810) is the questgiver of Howling in the Big Tree Hills (65867) and Snap the Traps (65866) at the
-- Azure Span caravan, beside Brena (186224) who takes Catch the Caravan (65864). Only 186618 Hanu, at the quests'
-- destination, otherwise starts them. 191810 already starts 65867 and ends 65866; it starts 65866 too.
-- The spawn copies 186224's map, phase and difficulty columns.

DELETE FROM `creature` WHERE `guid` = 99483110;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnDifficulties`, `phaseUseFlags`, `PhaseId`, `PhaseGroup`, `terrainSwapMap`, `modelid`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `currentwaypoint`, `MovementType`, `VerifiedBuild`) VALUES
(99483110, 191810, 2444, 0, 0, '0', 0, 0, 0, -1, 0, 0, -3609.5, 1652, 529.554, 4.32167, 300, 0, 0, 0, 0);

DELETE FROM `creature_queststarter` WHERE `id` = 191810 AND `quest` IN (65866, 65867);
INSERT INTO `creature_queststarter` (`id`, `quest`, `VerifiedBuild`) VALUES
(191810, 65866, 0),
(191810, 65867, 0);
