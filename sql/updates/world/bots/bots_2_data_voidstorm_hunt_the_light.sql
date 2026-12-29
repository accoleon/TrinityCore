-- Hunt the Light (86520): Nexus-Point Xenas is reached at Alleria Windrunner's point.
-- Point: quest_poi_points. Ground z: the navmesh floor. Estimate: the range.

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceGroup`=1 AND `SourceEntry`=241025 AND `SourceId`=0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ConditionStringValue1`, `Comment`) VALUES
(22, 1, 241025, 0, 0, 47, 0, 86520, 8, 0, 0, '', '241025 credits by approach - quest 86520 in progress'),
(22, 1, 241025, 0, 0, 48, 0, 459797, 0, 0, 0, '', '241025 credits by approach - quest 86520 in progress');

DELETE FROM `creature` WHERE `guid` BETWEEN 99988182 AND 99988182;
INSERT INTO `creature` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `MovementType`) VALUES
(99988182, 241025, 2771, 1462.7, -1716.7, -132.2, 0, 30, 0, 0);

UPDATE `creature_template` SET `unit_flags`=33554944, `flags_extra`=128 WHERE `entry`=241025;
UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry`=241025;

DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (241025);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`, `target_type`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(241025, 0, 0, 0, 10, 2, 30, 0, 0, 1, 33, 241025, 0, 7, 0, 0, 0, 0, 'Player within 30 yd - Credit');
