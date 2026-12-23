-- Hostile, level-scaled named gorlocs with spawns for the quest that needs their kills.

DELETE FROM `creature` WHERE `guid` IN (99800086, 99800087, 99800088);
INSERT INTO `creature` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`) VALUES
(99800086, 214544, 2552, 441.108, -2730.26, 20.7563, 4.40598, 300),
(99800087, 214545, 2552, 363.303, -2553.95, 2.4489, 1.61304, 300),
(99800088, 214546, 2552, 309.058, -2724.62, 6.63116, 0.402282, 300);

UPDATE `creature_template` SET `faction`=14, `BaseAttackTime`=2000, `unit_class`=1, `unit_flags2`=2048 WHERE `entry` IN (214544, 214545, 214546);

DELETE FROM `creature_template_difficulty` WHERE `Entry` IN (214544, 214545, 214546);
INSERT INTO `creature_template_difficulty` (`Entry`, `DifficultyID`, `ContentTuningID`, `HealthScalingExpansion`, `HealthModifier`, `DamageModifier`, `CreatureDifficultyID`, `TypeFlags`) VALUES
(214544, 0, 2677, 10, 0.45, 0.1, 263986, 2147483712),
(214545, 0, 2677, 10, 0.45, 0.1, 263987, 2147483712),
(214546, 0, 2677, 10, 0.45, 0.1, 263988, 2147483712);
