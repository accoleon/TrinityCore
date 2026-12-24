-- A quest kill target that also drops a quest item: hostile to both factions, scaled by the quest's content
-- tuning, and spawned beside the quest's point of interest on the walkable floor.

DELETE FROM `creature` WHERE `guid`=99880010;
INSERT INTO `creature` (`guid`, `id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`) VALUES
(99880010, 237394, 6616, -3987, 91.7, 2.36, 60);

UPDATE `creature_template` SET `faction`=14, `BaseAttackTime`=2000 WHERE `entry`=237394;

DELETE FROM `creature_template_difficulty` WHERE `Entry`=237394;
INSERT INTO `creature_template_difficulty` (`Entry`, `DifficultyID`, `ContentTuningID`, `HealthScalingExpansion`, `HealthModifier`, `CreatureDifficultyID`, `TypeFlags`, `LootID`, `GoldMax`, `GoldMin`) VALUES
(237394, 0, 3085, 11, 4, 316332, 2147483720, 237394, 23746, 15831);
