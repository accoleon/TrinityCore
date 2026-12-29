-- Mighty and Superior (91382): the den of Den-Gorger Zitoc, where Fidoficus is watched. The kill counts after it.
-- Point: quest_poi_points and Zygor. Ground z: the navmesh floor. Estimates: the range, and reaching the den in place of the scene.

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceGroup`=1 AND `SourceEntry`=248527 AND `SourceId`=0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ConditionStringValue1`, `Comment`) VALUES
(22, 1, 248527, 0, 0, 47, 0, 91382, 8, 0, 0, '', '248527 credits by approach - quest 91382 in progress'),
(22, 1, 248527, 0, 0, 48, 0, 463476, 0, 0, 0, '', '248527 credits by approach - quest 91382 in progress');

DELETE FROM `creature` WHERE `guid` BETWEEN 99988186 AND 99988186;
INSERT INTO `creature` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `MovementType`) VALUES
(99988186, 248527, 2771, 578.5, -73.7, -357.8, 0, 30, 0, 0);

UPDATE `creature_template` SET `unit_flags`=33554944, `flags_extra`=128 WHERE `entry`=248527;
UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry`=248527;

DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (248527);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`, `target_type`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(248527, 0, 0, 0, 10, 2, 40, 0, 0, 1, 33, 248527, 0, 7, 0, 0, 0, 0, 'Player within 40 yd - Credit');
