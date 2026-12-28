-- An Audience with Torok (39374): Oakin Ironbull stands at the meeting place to take the quest, and the arrival there (a server
-- areatrigger) gives the credit. 39860: Navarrogg's arrival credit, on the way down to him (a server areatrigger)
-- and beside him. 39391: a click frees Shard (95273), Gravel (95276) and
-- Frag (95272). You Lift, Brul? (39440): the statue Liftbrul (95760) credits a player who carries Damrul's weights (189912);
-- Damrul's script rows are in bots_2_data_six_maps_smart_scripts.sql. Radii are a reconstruction.

DELETE FROM `creature` WHERE `guid` IN (99572012);
INSERT INTO `creature` (`guid`, `id`, `map`, `spawnDifficulties`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`) VALUES
(99572012, 95256, 1220, '0', 5335, 4920, 692, 4, 300);

DELETE FROM `areatrigger` WHERE `SpawnId` IN (99572002, 99572005);
INSERT INTO `areatrigger` (`SpawnId`, `AreaTriggerCreatePropertiesId`, `IsCustom`, `MapId`, `PosX`, `PosY`, `PosZ`, `Orientation`, `PhaseUseFlags`, `ScriptName`, `Comment`) VALUES
(99572002, 99572002, 1, 1220, 5335, 4920, 692, 0, 1, 'SmartAreaTriggerAI', 'An Audience with Torok (39374) - Meet Torok Bloodtotem'),
(99572005, 99572005, 1, 1220, 5237, 5009, 628.5, 0, 1, 'SmartAreaTriggerAI', 'Rite of Blood (39860) - Approach Navarrogg to Begin the Ritual');

DELETE FROM `areatrigger_create_properties` WHERE `Id` IN (99572002, 99572005);
INSERT INTO `areatrigger_create_properties` (`Id`, `IsCustom`, `AreaTriggerId`, `IsAreatriggerCustom`, `ShapeData0`, `ShapeData1`) VALUES
(99572002, 1, 99572002, 1, 15, 15),
(99572005, 1, 99572005, 1, 12, 12);

DELETE FROM `areatrigger_template` WHERE `Id` IN (99572002, 99572005);
INSERT INTO `areatrigger_template` (`Id`, `IsCustom`) VALUES
(99572002, 1),
(99572005, 1);

DELETE FROM `smart_scripts` WHERE `source_type`=12 AND `entryorguid` IN (99572002, 99572005);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`, `target_type`, `target_param1`, `target_param2`, `comment`) VALUES
(99572002, 12, 0, 0, 46, 0, 0, 0, 0, 0, 33, 95256, 0, 7, 0, 0, 'An Audience with Torok (39374) - Meet Torok Bloodtotem'),
(99572005, 12, 0, 0, 46, 0, 0, 0, 0, 0, 33, 95259, 0, 7, 0, 0, 'Rite of Blood (39860) - Approach Navarrogg to Begin the Ritual');

UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry` IN (95259, 95760);

UPDATE `creature_template` SET `npcflag`=`npcflag`|1, `AIName`='SmartAI' WHERE `entry` IN (95272, 95273, 95276);

DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (95259, 95272, 95273, 95276, 95760);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`, `target_type`, `target_param1`, `target_param2`, `comment`) VALUES
(95259, 0, 0, 0, 10, 1, 25, 0, 0, 1, 33, 95259, 0, 7, 0, 0, 'Player in line of sight (25 yd) - Quest credit: Approach Navarrogg to Begin the Ritual'),
(95760, 0, 0, 0, 10, 1, 12, 0, 0, 1, 33, 95760, 0, 7, 0, 0, 'Player in line of sight (12 yd) - Quest credit: Carry Weights to Statue'),
(95272, 0, 0, 1, 64, 0, 0, 0, 0, 0, 33, 95272, 0, 7, 0, 0, 'Frag - On click - Quest credit: rescued'),
(95272, 0, 1, 0, 61, 0, 0, 0, 0, 0, 41, 3000, 30, 1, 0, 0, 'Frag - Linked - Leave for 30 s'),
(95273, 0, 0, 1, 64, 0, 0, 0, 0, 0, 33, 95273, 0, 7, 0, 0, 'Shard - On click - Quest credit: rescued'),
(95273, 0, 1, 0, 61, 0, 0, 0, 0, 0, 41, 3000, 30, 1, 0, 0, 'Shard - Linked - Leave for 30 s'),
(95276, 0, 0, 1, 64, 0, 0, 0, 0, 0, 33, 95276, 0, 7, 0, 0, 'Gravel - On click - Quest credit: rescued'),
(95276, 0, 1, 0, 61, 0, 0, 0, 0, 0, 41, 3000, 30, 1, 0, 0, 'Gravel - Linked - Leave for 30 s');

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND ((`SourceEntry`=95760 AND `SourceGroup`=1) OR (`SourceEntry`=95799 AND `SourceGroup`=103));
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `Comment`) VALUES
(22, 1, 95760, 0, 0, 1, 0, 189912, 0, 0, 'Liftbrul - credit only while the player carries the weights'),
(22, 103, 95799, 0, 0, 47, 0, 39440, 8, 0, 'Damrul the Stronk - weights while quest 39440 is incomplete'),
(22, 103, 95799, 0, 0, 48, 0, 279427, 0, 0, 'Damrul the Stronk - weights until the statue is reached');

-- Rite of Blood (39860) is turned in to Navarrogg (96286) beside the place of the last challenge. His place is a reconstruction.
DELETE FROM `creature` WHERE `guid`=99572013;
INSERT INTO `creature` (`guid`, `id`, `map`, `spawnDifficulties`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`) VALUES
(99572013, 96286, 1220, '0', 5121.5, 5067.0, 628.3, 2.9, 300);
