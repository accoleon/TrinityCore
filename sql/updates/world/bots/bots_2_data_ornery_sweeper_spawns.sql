-- Quest kill targets wander the grounds at the documented points, neutral and attackable at the zone's level range

DELETE FROM `creature` WHERE `guid` IN (99855001, 99855002, 99855003, 99855004, 99855005, 99855006, 99855007, 99855008, 99855009);
INSERT INTO `creature` (`guid`, `id`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `wander_distance`, `MovementType`) VALUES
(99855001, 247199, 1, 7703.98, -5147.24, 102.77, 0.6, 5, 1),
(99855002, 247199, 1, 7616.1, -5147.24, 111.17, 1.3, 5, 1),
(99855003, 247199, 1, 7626.65, -5166.07, 108.46, 2, 5, 1),
(99855004, 247199, 1, 7779.3, -5203.73, 90.11, 2.7, 5, 1),
(99855005, 247199, 1, 7703.98, -5203.73, 104.45, 3.4, 5, 1),
(99855006, 247199, 1, 7565.88, -5203.73, 104.99, 4.1, 5, 1),
(99855007, 247199, 1, 7641.21, -5222.56, 108.68, 4.8, 5, 1),
(99855008, 247199, 1, 7490.56, -5222.56, 107.93, 5.5, 5, 1),
(99855009, 247199, 1, 7515.66, -5241.39, 109.24, 6.1, 5, 1);

UPDATE `creature_template` SET `faction`=7 WHERE `entry`=247199;

DELETE FROM `creature_template_difficulty` WHERE `Entry`=247199;
INSERT INTO `creature_template_difficulty` (`Entry`, `DifficultyID`, `ContentTuningID`, `HealthScalingExpansion`, `CreatureDifficultyID`, `LootID`) VALUES
(247199, 0, 3321, 11, 326731, 247199);
