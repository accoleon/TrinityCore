-- Quest kill targets wander the grounds at the documented points, neutral and attackable at the zone's level range
DELETE FROM `creature` WHERE `guid` BETWEEN 99855001 AND 99855009;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnDifficulties`, `phaseUseFlags`, `PhaseId`, `PhaseGroup`, `terrainSwapMap`, `modelid`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `currentwaypoint`, `curHealthPct`, `MovementType`, `npcflag`, `unit_flags`, `unit_flags2`, `unit_flags3`, `ScriptName`, `StringId`, `VerifiedBuild`) VALUES
(99855001, 247199, 0, 0, 0, '0', 0, 0, 0, -1, 0, 1, 7703.98, -5147.24, 102.77, 0.6, 120, 5, 0, NULL, 1, NULL, NULL, NULL, NULL, '', NULL, 0),
(99855002, 247199, 0, 0, 0, '0', 0, 0, 0, -1, 0, 1, 7616.1, -5147.24, 111.17, 1.3, 120, 5, 0, NULL, 1, NULL, NULL, NULL, NULL, '', NULL, 0),
(99855003, 247199, 0, 0, 0, '0', 0, 0, 0, -1, 0, 1, 7626.65, -5166.07, 108.46, 2.0, 120, 5, 0, NULL, 1, NULL, NULL, NULL, NULL, '', NULL, 0),
(99855004, 247199, 0, 0, 0, '0', 0, 0, 0, -1, 0, 1, 7779.3, -5203.73, 90.11, 2.7, 120, 5, 0, NULL, 1, NULL, NULL, NULL, NULL, '', NULL, 0),
(99855005, 247199, 0, 0, 0, '0', 0, 0, 0, -1, 0, 1, 7703.98, -5203.73, 104.45, 3.4, 120, 5, 0, NULL, 1, NULL, NULL, NULL, NULL, '', NULL, 0),
(99855006, 247199, 0, 0, 0, '0', 0, 0, 0, -1, 0, 1, 7565.88, -5203.73, 104.99, 4.1, 120, 5, 0, NULL, 1, NULL, NULL, NULL, NULL, '', NULL, 0),
(99855007, 247199, 0, 0, 0, '0', 0, 0, 0, -1, 0, 1, 7641.21, -5222.56, 108.68, 4.8, 120, 5, 0, NULL, 1, NULL, NULL, NULL, NULL, '', NULL, 0),
(99855008, 247199, 0, 0, 0, '0', 0, 0, 0, -1, 0, 1, 7490.56, -5222.56, 107.93, 5.5, 120, 5, 0, NULL, 1, NULL, NULL, NULL, NULL, '', NULL, 0),
(99855009, 247199, 0, 0, 0, '0', 0, 0, 0, -1, 0, 1, 7515.66, -5241.39, 109.24, 6.1, 120, 5, 0, NULL, 1, NULL, NULL, NULL, NULL, '', NULL, 0);

UPDATE `creature_template` SET `faction` = 7 WHERE `entry` = 247199 AND `faction` = 35;

UPDATE `creature_template_difficulty` SET `ContentTuningID` = 3321 WHERE `Entry` = 247199 AND `DifficultyID` = 0 AND `ContentTuningID` = 0;
