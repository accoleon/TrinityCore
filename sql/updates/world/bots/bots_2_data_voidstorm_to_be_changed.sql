-- To Be Changed (91546): Riftblade Astre (249459) at her place in Silvermoon City, and the credit for finding her (249452) beside her once
-- Umbric has been asked.
-- Point: quest_poi_points and Zygor. Ground z: the navmesh floor. Estimates: the facing, the range, the name of the credit's
-- creature entry, which no data gives.

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceGroup`=1 AND `SourceEntry`=249452 AND `SourceId`=0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ConditionStringValue1`, `Comment`) VALUES
(22, 1, 249452, 0, 0, 47, 0, 91546, 8, 0, 0, '', '249452 credits by approach - To Be Changed in progress'),
(22, 1, 249452, 0, 0, 48, 0, 464048, 0, 1, 0, '', '249452 credits by approach - once Umbric has been asked'),
(22, 1, 249452, 0, 0, 48, 0, 464049, 0, 0, 0, '', '249452 credits by approach - while its objective is open');

DELETE FROM `creature` WHERE `guid` BETWEEN 99988397 AND 99988398;
INSERT INTO `creature` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `MovementType`) VALUES
(99988397, 249452, 0, 8140, -4243, 42.59, 0, 30, 0, 0),
(99988398, 249459, 0, 8139, -4243, 42.59, 1.6, 120, 0, 0);

DELETE FROM `creature_template` WHERE `entry`=249452;
INSERT INTO `creature_template` (`entry`, `name`, `faction`, `type`, `unit_class`) VALUES (249452, 'To Be Changed Astre Found Credit', 35, 10, 1);
DELETE FROM `creature_template_model` WHERE `CreatureID`=249452;
INSERT INTO `creature_template_model` (`CreatureID`, `Idx`, `CreatureDisplayID`, `DisplayScale`, `Probability`) VALUES (249452, 0, 52318, 1, 1);
UPDATE `creature_template` SET `unit_flags`=33554944, `flags_extra`=128 WHERE `entry`=249452;
UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry` IN (249452);

DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (249452);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `target_type`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(249452, 0, 0, 0, 10, 0, 2, 20, 0, 0, 1, 33, 249452, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'Player within 20 yd - Credit');
