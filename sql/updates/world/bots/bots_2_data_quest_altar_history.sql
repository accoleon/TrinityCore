-- Altar History (93050): the four loa altars. The player empowers each with a button spell of the client that this server does not
-- give out, so coming up to an altar recharges it. Places: the guides' points; heights from the navmesh. The reach is an estimate.
-- Rakan, who gives the quest and takes it back, is in bots_2_data_lw_quest_giver_spawns.sql.

UPDATE `creature_template` SET `AIName` = 'SmartAI' WHERE `entry` IN (257776, 257779, 257780, 257781);
DELETE FROM `creature` WHERE `guid` BETWEEN 99995044 AND 99995047;
INSERT INTO `creature` (`guid`, `id`, `map`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `MovementType`) VALUES
(99995044, 257776, 0, 0, 4166.9, -7570.7, 168.6, 0, 60, 0, 0),
(99995045, 257779, 0, 0, 4239.7, -7500.9, 169.1, 0, 60, 0, 0),
(99995046, 257780, 0, 0, 4220, -7503.6, 168.9, 0, 60, 0, 0),
(99995047, 257781, 0, 0, 4183.6, -7523.3, 176.1, 0, 60, 0, 0);

DELETE FROM `smart_scripts` WHERE `source_type` = 0 AND `entryorguid` IN (257776, 257779, 257780, 257781);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `target_type`, `target_param1`, `comment`) VALUES
(257776, 0, 0, 0, 60, 0, 1000, 1000, 1000, 1000, 33, 257776, 18, 7, 'Altar of Nalorakk - Every 1 s, players within 7 yd - Quest credit'),
(257779, 0, 0, 0, 60, 0, 1000, 1000, 1000, 1000, 33, 257779, 18, 7, 'Altar of Jan''alai - Every 1 s, players within 7 yd - Quest credit'),
(257780, 0, 0, 0, 60, 0, 1000, 1000, 1000, 1000, 33, 257780, 18, 7, 'Altar of Halazzi - Every 1 s, players within 7 yd - Quest credit'),
(257781, 0, 0, 0, 60, 0, 1000, 1000, 1000, 1000, 33, 257781, 18, 7, 'Altar of Akil''zon - Every 1 s, players within 7 yd - Quest credit');
