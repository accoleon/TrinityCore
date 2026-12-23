-- A hostile, level-scaled creature with one spawn for the quest that needs its kill.

DELETE FROM `creature` WHERE `guid`=99859548;
INSERT INTO `creature` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`) VALUES
(99859548, 212582, 2552, 1039.08, -3687.34, 1.09, 3.94, 300);

UPDATE `creature_template` SET `KillCredit2`=226840, `faction`=14, `BaseAttackTime`=2000, `unit_flags2`=2048 WHERE `entry`=212582;

DELETE FROM `creature_template_difficulty` WHERE `Entry`=212582;
INSERT INTO `creature_template_difficulty` (`Entry`, `DifficultyID`, `ContentTuningID`, `HealthScalingExpansion`, `HealthModifier`, `CreatureDifficultyID`, `TypeFlags`, `LootID`) VALUES
(212582, 0, 2797, 10, 3, 261941, 2147483720, 212582);
