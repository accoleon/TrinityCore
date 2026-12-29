-- The Lay of the Beast (90571): the three places of the Devouring Citadel to scout. Each counts once per player, by coming near it.
-- Points: quest_poi_points and Zygor. Ground z: the navmesh floor.
-- Estimates: the range of 35 yards, which reaches both the floor and a flyer at the height quest_poi names, and the approach in
-- place of the flight as Decimus's pet. The second place has two floors, so its creature stands on both.

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceGroup`=1 AND `SourceEntry`=239741 AND `SourceId`=0;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceGroup`=1 AND `SourceEntry`=239742 AND `SourceId`=0;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceGroup`=1 AND `SourceEntry`=239743 AND `SourceId`=0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ConditionStringValue1`, `Comment`) VALUES
(22, 1, 239741, 0, 0, 47, 0, 90571, 8, 0, 0, '', '239741 credits by approach - quest 90571 in progress'),
(22, 1, 239741, 0, 0, 48, 0, 461131, 0, 0, 0, '', '239741 credits by approach - quest 90571 in progress'),
(22, 1, 239742, 0, 0, 47, 0, 90571, 8, 0, 0, '', '239742 credits by approach - quest 90571 in progress'),
(22, 1, 239742, 0, 0, 48, 0, 461132, 0, 0, 0, '', '239742 credits by approach - quest 90571 in progress'),
(22, 1, 239743, 0, 0, 47, 0, 90571, 8, 0, 0, '', '239743 credits by approach - quest 90571 in progress'),
(22, 1, 239743, 0, 0, 48, 0, 461133, 0, 0, 0, '', '239743 credits by approach - quest 90571 in progress');

DELETE FROM `creature` WHERE `guid` BETWEEN 99988183 AND 99988186;
INSERT INTO `creature` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `MovementType`) VALUES
(99988183, 239741, 2771, 1484.4, -29, -304.4, 0, 30, 0, 0),
(99988184, 239742, 2771, 1658, -213.1, -252.8, 0, 30, 0, 0),
(99988185, 239743, 2771, 1863.5, -424.7, -282.4, 0, 30, 0, 0),
(99988186, 239742, 2771, 1658, -213.1, -297.3, 0.0, 30, 0, 0);

UPDATE `creature_template` SET `unit_flags`=33554944, `flags_extra`=128 WHERE `entry`=239741;
UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry`=239741;
UPDATE `creature_template` SET `unit_flags`=33554944, `flags_extra`=128 WHERE `entry`=239742;
UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry`=239742;
UPDATE `creature_template` SET `unit_flags`=33554944, `flags_extra`=128 WHERE `entry`=239743;
UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry`=239743;

DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (239741, 239742, 239743);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`, `target_type`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(239741, 0, 0, 1, 10, 2, 35, 0, 0, 1, 33, 239740, 0, 7, 0, 0, 0, 0, 'Player within 35 yd - Credit'),
(239741, 0, 1, 0, 61, 0, 0, 0, 0, 0, 33, 239741, 0, 7, 0, 0, 0, 0, 'Linked - Hidden credit'),
(239742, 0, 0, 1, 10, 2, 35, 0, 0, 1, 33, 239740, 0, 7, 0, 0, 0, 0, 'Player within 35 yd - Credit'),
(239742, 0, 1, 0, 61, 0, 0, 0, 0, 0, 33, 239742, 0, 7, 0, 0, 0, 0, 'Linked - Hidden credit'),
(239743, 0, 0, 1, 10, 2, 35, 0, 0, 1, 33, 239740, 0, 7, 0, 0, 0, 0, 'Player within 35 yd - Credit'),
(239743, 0, 1, 0, 61, 0, 0, 0, 0, 0, 33, 239743, 0, 7, 0, 0, 0, 0, 'Linked - Hidden credit');
