-- A quest kill target that also drops a quest item: hostile to both factions, scaled by the quest's content
-- tuning, and spawned beside the quest's point of interest on the walkable floor.

DELETE FROM `creature` WHERE `guid`=99880010;
INSERT INTO `creature` (`guid`, `id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`) VALUES
(99880010, 237394, 6616, -3987, 91.7, 2.36, 60);

UPDATE `creature_template` SET `faction`=14, `BaseAttackTime`=2000, `AIName`='SmartAI' WHERE `entry`=237394;

DELETE FROM `creature_template_difficulty` WHERE `Entry`=237394;
INSERT INTO `creature_template_difficulty` (`Entry`, `DifficultyID`, `ContentTuningID`, `HealthScalingExpansion`, `HealthModifier`, `CreatureDifficultyID`, `TypeFlags`, `LootID`, `GoldMax`, `GoldMin`) VALUES
(237394, 0, 3085, 11, 4, 316332, 2147483720, 237394, 23746, 15831);

-- Arator, met beside it, speaks when it dies.
DELETE FROM `smart_scripts` WHERE `entryorguid`=237394 AND `source_type`=0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `action_type`, `action_param1`, `target_type`, `target_param1`, `target_param2`, `comment`) VALUES
(237394, 0, 0, 0, 6, 1, 0, 19, 251871, 40, 'Lightblinded Rutaani Grovewarden - On Death - Arator Talks');
