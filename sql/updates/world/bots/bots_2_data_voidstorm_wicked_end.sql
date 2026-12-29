-- The Wicked End (90924): the building Decimus is followed into, and Decimus to defeat in it.
-- Point: quest_poi_points and Zygor. Ground z: the navmesh floor. His level scaling, the zone's, is in bots_2_data_lw_quest_item_creature_loot.sql. Estimates: the range, the orientation, the respawn.

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceGroup`=1 AND `SourceEntry`=252868 AND `SourceId`=0;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=32 AND `SourceGroup`=5 AND `SourceEntry`=245060 AND `SourceId`=0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ConditionStringValue1`, `Comment`) VALUES
(22, 1, 252868, 0, 0, 47, 0, 90924, 8, 0, 0, '', '252868 credits by approach - quest 90924 in progress'),
(22, 1, 252868, 0, 0, 48, 0, 465423, 0, 0, 0, '', '252868 credits by approach - quest 90924 in progress'),
(32, 5, 245060, 0, 0, 47, 0, 90924, 8, 0, 0, '', 'Decimus - visible until defeated in The Wicked End'),
(32, 5, 245060, 0, 0, 48, 0, 465422, 0, 0, 0, '', 'Decimus - visible until defeated in The Wicked End');

DELETE FROM `creature` WHERE `guid` BETWEEN 99988191 AND 99988192;
INSERT INTO `creature` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `MovementType`) VALUES
(99988191, 252868, 2771, 2266, 118, -390.4, 0, 30, 0, 0),
(99988192, 245060, 2771, 2266.3, 117.5, -390.41, 5.2, 60, 0, 0);

UPDATE `creature_template` SET `unit_flags`=33554944, `flags_extra`=128 WHERE `entry`=252868;
UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry`=252868;
UPDATE `creature_template` SET `faction`=14, `BaseAttackTime`=2000 WHERE `entry`=245060;

DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (252868);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`, `target_type`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(252868, 0, 0, 0, 10, 2, 40, 0, 0, 1, 33, 252868, 0, 7, 0, 0, 0, 0, 'Player within 40 yd - Credit');
