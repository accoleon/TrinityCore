-- Equine Retrieval (48087): Rose (127541) waits at the Norwington Estate's entrance and a click on her counts as mounting; a rider within 12 yd of
-- Lord Norwington, where the credit creature 127539 stands, has brought her back. Rose stays where she is: the ride itself is not played.
-- Her place is the guides' point; its height is the floor's.

UPDATE `creature_template` SET `faction`=35, `npcflag`=1, `AIName`='SmartAI' WHERE `entry`=127541;
UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry`=127539;

DELETE FROM `creature` WHERE `guid`=99998020;
INSERT INTO `creature` (`guid`, `id`, `map`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `MovementType`) VALUES
(99998020, 127541, 1643, 0, 796, 1048, 84.2, 5.2, 60, 0, 0);

DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (127539, 127541);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `action_type`, `action_param1`, `target_type`, `target_param1`, `comment`) VALUES
(127541, 0, 0, 1, 64, 0, 0, 0, 0, 72, 0, 7, 0, 'Rose - Clicked - Close Gossip'),
(127541, 0, 1, 0, 61, 0, 0, 0, 0, 33, 127538, 7, 0, 'Rose - Clicked - Quest Credit'),
(127539, 0, 0, 0, 60, 1000, 1000, 1000, 1000, 33, 127539, 18, 12, 'Lord Norwington - Every 1 s, players within 12 yd - Quest Credit');

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceGroup`=1 AND `SourceId`=0 AND `SourceEntry`=127541;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `Comment`) VALUES
(22, 1, 127541, 0, 0, 47, 0, 48087, 8, 0, 0, 'Rose - while the quest needs her');
