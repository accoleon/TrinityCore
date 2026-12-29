-- Across Worlds (90875): Behold: Home (credit 246061) comes near the Lodestar of the Great Dark in Exiles' Hovel once it is placed.
-- Point: the Lodestar's. Ground z: the navmesh floor. Estimate: the range.

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceGroup`=1 AND `SourceEntry`=246061 AND `SourceId`=0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ConditionStringValue1`, `Comment`) VALUES
(22, 1, 246061, 0, 0, 47, 0, 90875, 8, 0, 0, '', '246061 credits by approach - Across Worlds in progress'),
(22, 1, 246061, 0, 0, 48, 0, 461822, 0, 1, 0, '', '246061 credits by approach - once the Lodestar is placed'),
(22, 1, 246061, 0, 0, 48, 0, 462316, 0, 0, 0, '', '246061 credits by approach - while its objective is open');

DELETE FROM `creature` WHERE `guid` BETWEEN 99988396 AND 99988396;
INSERT INTO `creature` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `MovementType`) VALUES
(99988396, 246061, 2771, 2399, 801, -336.08, 0, 30, 0, 0);

UPDATE `creature_template` SET `unit_flags`=33554944, `flags_extra`=128 WHERE `entry`=246061;
UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry` IN (246061);

DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (246061);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `target_type`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(246061, 0, 0, 0, 10, 0, 2, 20, 0, 0, 1, 33, 246061, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'Player within 20 yd - Credit');
