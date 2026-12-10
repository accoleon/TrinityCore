-- Quest-phased hostile elementals in the university courtyard: the phase is shown while the quest is incomplete
DELETE FROM `phase_area` WHERE `AreaId` = 15969 AND `PhaseId` = 45857;
INSERT INTO `phase_area` (`AreaId`, `PhaseId`, `Comment`) VALUES
(15969, 45857, 'Rowdy Elementals in Thalassian University');

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 26 AND `SourceGroup` = 45857 AND `SourceEntry` = 15969;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(26, 45857, 15969, 0, 0, 47, 0, 92728, 8, 0, 0, 0, 0, '', 'Phase while the quest is incomplete');

DELETE FROM `creature` WHERE `guid` BETWEEN 99817001 AND 99817009;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnDifficulties`, `phaseUseFlags`, `PhaseId`, `PhaseGroup`, `terrainSwapMap`, `modelid`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `currentwaypoint`, `curHealthPct`, `MovementType`, `npcflag`, `unit_flags`, `unit_flags2`, `unit_flags3`, `ScriptName`, `StringId`, `VerifiedBuild`) VALUES
(99817001, 252889, 0, 0, 0, '0', 0, 45857, 0, -1, 0, 0, 8698.78, -4264.56, 97.2383, 0.765076, 300, 10, 0, NULL, 1, NULL, 32768, NULL, NULL, '', NULL, 0),
(99817002, 252889, 0, 0, 0, '0', 0, 45857, 0, -1, 0, 0, 8664, -4263.42, 97.2173, 0.765076, 300, 10, 0, NULL, 1, NULL, 32768, NULL, NULL, '', NULL, 0),
(99817003, 252889, 0, 0, 0, '0', 0, 45857, 0, -1, 0, 0, 8681.76, -4267.69, 97.2173, 0.765076, 300, 10, 0, NULL, 1, NULL, 32768, NULL, NULL, '', NULL, 0),
(99817004, 252889, 0, 0, 0, '0', 0, 45857, 0, -1, 0, 0, 8706.54, -4283.93, 97.2186, 4.016, 300, 10, 0, NULL, 1, NULL, 32768, NULL, NULL, '', NULL, 0),
(99817005, 252889, 0, 0, 0, '0', 0, 45857, 0, -1, 0, 0, 8684.09, -4300.77, 97.2186, 4.016, 300, 10, 0, NULL, 1, NULL, 32768, NULL, NULL, '', NULL, 0),
(99817006, 252889, 0, 0, 0, '0', 0, 45857, 0, -1, 0, 0, 8662.49, -4326.81, 97.2177, 6.26253, 300, 10, 0, NULL, 1, NULL, 32768, NULL, NULL, '', NULL, 0),
(99817007, 252889, 0, 0, 0, '0', 0, 45857, 0, -1, 0, 0, 8674.51, -4333.25, 97.2188, 2.68987, 300, 10, 0, NULL, 1, NULL, 32768, NULL, NULL, '', NULL, 0),
(99817008, 252889, 0, 0, 0, '0', 0, 45857, 0, -1, 0, 0, 8654.06, -4318.15, 97.2175, 2.98837, 300, 10, 0, NULL, 1, NULL, 32768, NULL, NULL, '', NULL, 0),
(99817009, 252889, 0, 0, 0, '0', 0, 45857, 0, -1, 0, 0, 8690.62, -4270.97, 97.2182, 2.14517, 300, 0, 0, NULL, 0, NULL, 32768, NULL, NULL, '', NULL, 0);

UPDATE `creature_template` SET `faction` = 14 WHERE `entry` = 252889 AND `faction` = 35;
UPDATE `creature_template_difficulty` SET `ContentTuningID` = 3313 WHERE `Entry` = 252889 AND `DifficultyID` = 0 AND `ContentTuningID` = 0;
