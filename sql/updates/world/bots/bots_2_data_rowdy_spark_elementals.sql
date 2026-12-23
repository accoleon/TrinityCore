-- Quest-phased hostile elementals in the university courtyard: the phase is shown while the quest is incomplete

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup`=45857 AND `SourceEntry`=15969;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `Comment`) VALUES
(26, 45857, 15969, 0, 0, 47, 0, 92728, 8, 0, '', 'Phase while the quest is incomplete');

DELETE FROM `creature` WHERE `guid` IN (99817001, 99817002, 99817003, 99817004, 99817005, 99817006, 99817007, 99817008, 99817009);
INSERT INTO `creature` (`guid`, `id`, `PhaseId`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `MovementType`, `unit_flags`) VALUES
(99817001, 252889, 45857, 8698.78, -4264.56, 97.2383, 0.765076, 300, 10, 1, 32768),
(99817002, 252889, 45857, 8664, -4263.42, 97.2173, 0.765076, 300, 10, 1, 32768),
(99817003, 252889, 45857, 8681.76, -4267.69, 97.2173, 0.765076, 300, 10, 1, 32768),
(99817004, 252889, 45857, 8706.54, -4283.93, 97.2186, 4.016, 300, 10, 1, 32768),
(99817005, 252889, 45857, 8684.09, -4300.77, 97.2186, 4.016, 300, 10, 1, 32768),
(99817006, 252889, 45857, 8662.49, -4326.81, 97.2177, 6.26253, 300, 10, 1, 32768),
(99817007, 252889, 45857, 8674.51, -4333.25, 97.2188, 2.68987, 300, 10, 1, 32768),
(99817008, 252889, 45857, 8654.06, -4318.15, 97.2175, 2.98837, 300, 10, 1, 32768),
(99817009, 252889, 45857, 8690.62, -4270.97, 97.2182, 2.14517, 300, 0, 0, 32768);

UPDATE `creature_template` SET `faction`=14 WHERE `entry`=252889;

DELETE FROM `phase_area` WHERE `AreaId`=15969 AND `PhaseId`=45857;
INSERT INTO `phase_area` (`AreaId`, `PhaseId`, `Comment`) VALUES
(15969, 45857, 'Rowdy Elementals in Thalassian University');
