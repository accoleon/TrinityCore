-- Belly of the Beast (91380): the three places where Fidoficus exercises its dominance over prey, elves and bones.
-- Points: quest_poi_points and Zygor. Ground z: the navmesh floor. Estimates: the range, and coming to the place in place of the command button.

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceGroup`=1 AND `SourceEntry`=248465 AND `SourceId`=0;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceGroup`=1 AND `SourceEntry`=248494 AND `SourceId`=0;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceGroup`=1 AND `SourceEntry`=248507 AND `SourceId`=0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ConditionStringValue1`, `Comment`) VALUES
(22, 1, 248507, 0, 0, 47, 0, 91380, 8, 0, 0, '', '248507 credits by approach - quest 91380 in progress'),
(22, 1, 248507, 0, 0, 48, 0, 463466, 0, 0, 0, '', '248507 credits by approach - quest 91380 in progress'),
(22, 1, 248494, 0, 0, 47, 0, 91380, 8, 0, 0, '', '248494 credits by approach - quest 91380 in progress'),
(22, 1, 248494, 0, 0, 48, 0, 463448, 0, 0, 0, '', '248494 credits by approach - quest 91380 in progress'),
(22, 1, 248465, 0, 0, 47, 0, 91380, 8, 0, 0, '', '248465 credits by approach - quest 91380 in progress'),
(22, 1, 248465, 0, 0, 48, 0, 463445, 0, 0, 0, '', '248465 credits by approach - quest 91380 in progress');

DELETE FROM `creature` WHERE `guid` BETWEEN 99988184 AND 99988186;
INSERT INTO `creature` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `MovementType`) VALUES
(99988184, 248507, 2771, 981.3, -452.2, -133.5, 0, 30, 0, 0),
(99988185, 248494, 2771, 946.7, -529.5, -127.3, 0, 30, 0, 0),
(99988186, 248465, 2771, 879.5, -635.3, -131, 0, 30, 0, 0);

UPDATE `creature_template` SET `unit_flags`=33554944, `flags_extra`=128 WHERE `entry`=248507;
UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry`=248507;
UPDATE `creature_template` SET `unit_flags`=33554944, `flags_extra`=128 WHERE `entry`=248494;
UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry`=248494;
UPDATE `creature_template` SET `unit_flags`=33554944, `flags_extra`=128 WHERE `entry`=248465;
UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry`=248465;

DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (248465, 248494, 248507);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`, `target_type`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(248507, 0, 0, 0, 10, 2, 15, 0, 0, 1, 33, 248507, 0, 7, 0, 0, 0, 0, 'Player within 15 yd - Credit'),
(248494, 0, 0, 0, 10, 2, 15, 0, 0, 1, 33, 248494, 0, 7, 0, 0, 0, 0, 'Player within 15 yd - Credit'),
(248465, 0, 0, 0, 10, 2, 15, 0, 0, 1, 33, 248465, 0, 7, 0, 0, 0, 0, 'Player within 15 yd - Credit');
