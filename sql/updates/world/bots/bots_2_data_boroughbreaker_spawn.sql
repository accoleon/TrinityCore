-- The kill objective's creature is hostile and level-scaled, with a spawn at the guide point.

DELETE FROM `creature` WHERE `guid`=99816630;
INSERT INTO `creature` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`) VALUES
(99816630, 226294, 2552, 1985.99, -2223.08, 13.1638, 0.168268, 300);

UPDATE `creature_template` SET `faction`=14 WHERE `entry`=226294;

DELETE FROM `creature_template_difficulty` WHERE `Entry`=226294;
INSERT INTO `creature_template_difficulty` (`Entry`, `DifficultyID`, `ContentTuningID`, `HealthScalingExpansion`, `HealthModifier`, `CreatureDifficultyID`, `TypeFlags`) VALUES
(226294, 0, 2677, 10, 3, 277381, 2147483720);
