-- To Deatholme (86635): arriving at Magister Umbric and Valeera Sanguinar in the Ruins of Deatholme. Point: the quest's own map point.

DELETE FROM `areatrigger` WHERE `SpawnId` IN (99412002);
INSERT INTO `areatrigger` (`SpawnId`, `AreaTriggerCreatePropertiesId`, `IsCustom`, `MapId`, `PosX`, `PosY`, `PosZ`, `Orientation`, `PhaseUseFlags`, `ScriptName`, `Comment`) VALUES
(99412002, 99412002, 1, 0, 4849, -4031, 38.55, 0, 1, 'SmartAreaTriggerAI', 'Ruins of Deatholme camp');

DELETE FROM `areatrigger_create_properties` WHERE `Id` IN (99412002);
INSERT INTO `areatrigger_create_properties` (`Id`, `IsCustom`, `AreaTriggerId`, `IsAreatriggerCustom`, `ShapeData0`, `ShapeData1`) VALUES
(99412002, 1, 99412002, 1, 15, 15);

DELETE FROM `areatrigger_template` WHERE `Id` IN (99412002);
INSERT INTO `areatrigger_template` (`Id`, `IsCustom`) VALUES
(99412002, 1);

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceId`=12 AND `SourceEntry` IN (99412002);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `Comment`) VALUES
(22, 1, 99412002, 12, 0, 47, 0, 86635, 8, 0, '', 'Ruins of Deatholme camp - while the quest is in progress'),
(22, 1, 99412002, 12, 0, 48, 0, 465112, 0, 0, '', 'Ruins of Deatholme camp - until the objective is done');

DELETE FROM `smart_scripts` WHERE `source_type`=12 AND `entryorguid` IN (99412002);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `action_type`, `action_param1`, `action_param2`, `target_type`, `target_param1`, `target_param2`, `comment`) VALUES
(99412002, 12, 0, 0, 46, 0, 0, 33, 252347, 0, 7, 0, 0, 'Ruins of Deatholme camp - On Enter - Kill Credit');
