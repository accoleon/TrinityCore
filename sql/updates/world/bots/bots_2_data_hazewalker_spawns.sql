-- The never-spawned credit creature of the research-notes objective: a KillCredit entry needs a template,
-- or the loader clears the link.
-- A hostile, level-scaled fungarian on the top floor of the research building, whose kill credits the
-- research-notes objective.

DELETE FROM `creature` WHERE `guid` IN (99816541, 99816542);
INSERT INTO `creature` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`) VALUES
(99816541, 219019, 2552, 754.841, -1386.65, 79.78, 3.278, 60),
(99816542, 219019, 2552, 751.5, -1393, 79.78, 1.9, 60);

DELETE FROM `creature_template` WHERE `entry`=218687;
INSERT INTO `creature_template` (`entry`, `name`, `faction`, `unit_class`, `unit_flags2`, `type`, `flags_extra`) VALUES
(218687, 'Research notes collected', 35, 1, 2048, 7, 128);
UPDATE `creature_template` SET `KillCredit1`=218687, `faction`=14 WHERE `entry`=219019;

DELETE FROM `creature_template_difficulty` WHERE `Entry`=219019;
INSERT INTO `creature_template_difficulty` (`Entry`, `DifficultyID`, `ContentTuningID`, `HealthScalingExpansion`, `HealthModifier`, `CreatureDifficultyID`, `TypeFlags`, `LootID`) VALUES
(219019, 0, 2797, 10, 2, 268583, 2147483720, 219019);
