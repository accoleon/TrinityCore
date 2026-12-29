-- Drain You (91885): the hidden objective for the voidwalker's first message (256093) is credited at the hunt and at the
-- quest's giver, so a player who already holds the quest gets it too. The quest does not complete without it.
-- Points: Zygor (the hunt), quest_poi_points (the giver). Ground z: the navmesh floor. Estimates: the places and ranges of the credit.

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceGroup`=1 AND `SourceEntry`=256093 AND `SourceId`=0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ConditionStringValue1`, `Comment`) VALUES
(22, 1, 256093, 0, 0, 47, 0, 91885, 8, 0, 0, '', '256093 credits by approach - quest 91885 in progress'),
(22, 1, 256093, 0, 0, 48, 0, 467277, 0, 0, 0, '', '256093 credits by approach - quest 91885 in progress');

DELETE FROM `creature` WHERE `guid` BETWEEN 99988110 AND 99988111;
INSERT INTO `creature` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `MovementType`) VALUES
(99988110, 256093, 2771, 311.3, -314.8, -266.6, 0, 30, 0, 0),
(99988111, 256093, 2771, 74, -155, -268.3, 0.0, 30, 0, 0);

UPDATE `creature_template` SET `unit_flags`=33554944, `flags_extra`=128 WHERE `entry`=256093;
UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry`=256093;

DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (256093);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`, `target_type`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(256093, 0, 0, 0, 10, 2, 60, 0, 0, 1, 33, 256093, 0, 7, 0, 0, 0, 0, 'Player within 60 yd - Credit');
DELETE FROM `smart_scripts` WHERE `source_type`=5 AND `entryorguid`=91885;
