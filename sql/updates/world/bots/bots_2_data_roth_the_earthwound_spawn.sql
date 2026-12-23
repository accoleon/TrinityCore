-- The kill objective's creature is hostile and level-scaled, with a spawn at the guide point.

DELETE FROM `creature` WHERE `guid`=99819800;
INSERT INTO `creature` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`) VALUES
(99819800, 226300, 2552, 2102.99, -3483.29, 154.71, 0.801088, 300);

UPDATE `creature_template` SET `faction`=14 WHERE `entry`=226300;

DELETE FROM `creature_template_difficulty` WHERE `Entry`=226300;
INSERT INTO `creature_template_difficulty` (`Entry`, `DifficultyID`, `ContentTuningID`, `HealthScalingExpansion`, `HealthModifier`, `CreatureDifficultyID`, `TypeFlags`, `LootID`) VALUES
(226300, 0, 2677, 10, 3, 277387, 2147484232, 226300);
