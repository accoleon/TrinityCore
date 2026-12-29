-- Event Horizon (92511) and Devourer (92512). 92511: the northern Void Beacon (586801); the eastern and the southern one are in bots_2_data_midnight_quest_click_objects.sql. Each
-- beacon's own click credits its objective. Once the player has returned to Magister Umbric the ritual is over for whoever stands within 15 yd of him:
-- the ritual itself is not played. 92512: the same place credits the return to him after Ravenor's defeat.
-- Places: the guides' points; heights from the navmesh.

DELETE FROM `gameobject` WHERE `guid`=99945091;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(99945091, 586801, 2771, 1087.7, -471.5, -130.1, 0, 0, 1, 60, 255, 1);

UPDATE `creature_template` SET `unit_flags`=33554944, `flags_extra`=128, `AIName`='SmartAI' WHERE `entry` IN (254015, 254457);
DELETE FROM `creature` WHERE `guid` IN (99998024, 99998025);
INSERT INTO `creature` (`guid`, `id`, `map`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `MovementType`) VALUES
(99998024, 254015, 2771, 0, 933, -500.5, -127.5, 0, 60, 0, 0),
(99998025, 254457, 2771, 0, 932, -501.5, -127.5, 0, 60, 0, 0);
DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (254015, 254457);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `action_type`, `action_param1`, `target_type`, `target_param1`, `comment`) VALUES
(254015, 0, 0, 0, 60, 1000, 1000, 1000, 1000, 33, 254015, 18, 15, 'The ritual - Every 1 s, players within 15 yd - Quest Credit'),
(254457, 0, 0, 0, 60, 1000, 1000, 1000, 1000, 33, 254457, 18, 15, 'The return to Umbric - Every 1 s, players within 15 yd - Quest Credit');
