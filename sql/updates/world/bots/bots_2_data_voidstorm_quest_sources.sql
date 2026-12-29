-- Voidstorm: what credits the objectives of Techno-Magnetic Pulse (90852). The Crackling Energy Vessels are in bots_2_data_midnight_quest_click_objects.sql.
-- Places: quest_poi_points and the guides' points; heights from the navmesh and the floors.
-- 90852: throwing a vessel at a stasis chamber is an extra action button of the client; a click on the captive frees him, and the next one is
-- held there after 20 s. The vessel is an optional objective and is not asked for.
-- Estimates: the respawn times.

UPDATE `creature_template` SET `npcflag`=1 WHERE `entry`=246096;
UPDATE `creature_template` SET `npcflag`=1 WHERE `entry`=245813;
UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry` IN (245813, 246096);

DELETE FROM `creature` WHERE `guid` BETWEEN 99997800 AND 99997899;
INSERT INTO `creature` (`guid`, `id`, `map`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `MovementType`) VALUES
(99997800, 246096, 2771, 0, 2491.1, 843.8, -116.45, 0, 20, 0, 0),
(99997801, 246096, 2771, 0, 2592.4, 839.2, -93.05, 0, 20, 0, 0),
(99997802, 246096, 2771, 0, 2551.2, 1051.7, -91.45, 0, 20, 0, 0),
(99997803, 245813, 2771, 0, 2599.2, 1055.9, -92.1, 3.1, 20, 0, 0);

DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (246096, 245813);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(246096, 0, 0, 1, 64, 0, 0, 0, 0, 0, 0, 72, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 'Caged Betrayer - Clicked - Close Gossip'),
(246096, 0, 1, 2, 61, 0, 0, 0, 0, 0, 0, 33, 246096, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 'Caged Betrayer - Clicked - Quest Credit'),
(246096, 0, 2, 0, 61, 0, 0, 0, 0, 0, 0, 41, 500, 20, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 'Caged Betrayer - Clicked - Despawn'),
(245813, 0, 0, 1, 64, 0, 0, 0, 0, 0, 0, 72, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 'Veraan - Clicked - Close Gossip'),
(245813, 0, 1, 0, 61, 0, 0, 0, 0, 0, 0, 33, 245813, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 'Veraan - Clicked - Quest Credit');

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceGroup`=1 AND `SourceId`=0 AND `SourceEntry` IN (246096, 245813);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `Comment`) VALUES
(22, 1, 246096, 0, 0, 47, 0, 90852, 8, 0, 0, 'Caged Betrayer - while the quest needs it'),
(22, 1, 245813, 0, 0, 47, 0, 90852, 8, 0, 0, 'Veraan - while the quest needs it'),
(22, 1, 245813, 0, 0, 48, 0, 462205, 0, 0, 0, 'Veraan - while the quest needs it');
