-- The Anachronism (79213): a hostile, level-scaled creature with one spawn, back after 15 s. The quest wants its power siphoned (226840) before
-- its kill; the core credits the kill first, so its death credits both in the quest's order.

DELETE FROM `creature` WHERE `guid`=99859548;
INSERT INTO `creature` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`) VALUES
(99859548, 212582, 2552, 1039.08, -3687.34, 1.09, 3.94, 15);

UPDATE `creature_template` SET `KillCredit2`=226840, `faction`=14, `BaseAttackTime`=2000, `unit_flags2`=2048, `AIName`='SmartAI' WHERE `entry`=212582;

DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid`=212582;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `action_type`, `action_param1`, `target_type`, `comment`) VALUES
(212582, 0, 0, 1, 6, 33, 226840, 27, 'Sargassum Guardian - Death - Credit the siphoned power'),
(212582, 0, 1, 0, 61, 33, 212582, 27, 'Sargassum Guardian - Death - Credit the kill');

DELETE FROM `creature_template_difficulty` WHERE `Entry`=212582;
INSERT INTO `creature_template_difficulty` (`Entry`, `DifficultyID`, `ContentTuningID`, `HealthScalingExpansion`, `HealthModifier`, `CreatureDifficultyID`, `TypeFlags`, `LootID`) VALUES
(212582, 0, 2797, 10, 3, 261941, 2147483720, 212582);
