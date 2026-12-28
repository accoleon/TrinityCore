-- The objective "Commotion discovered" (credit 190292) of 66931 is given on arrival at the guides' point beside
-- Majordomo Selistra 190293, who takes the turn-in. The trigger's radius is a reconstruction.

DELETE FROM `areatrigger_template` WHERE `IsCustom`=1 AND `Id` IN (99876150);
INSERT INTO `areatrigger_template` (`Id`, `IsCustom`) VALUES
(99876150, 1);

DELETE FROM `areatrigger_create_properties` WHERE `IsCustom`=1 AND `Id` IN (99876150);
INSERT INTO `areatrigger_create_properties` (`Id`, `IsCustom`, `AreaTriggerId`, `IsAreatriggerCustom`, `Shape`, `ShapeData0`, `ShapeData1`) VALUES
(99876150, 1, 99876150, 1, 0, 12, 12);

DELETE FROM `areatrigger` WHERE `SpawnId` IN (99876150);
INSERT INTO `areatrigger` (`SpawnId`, `AreaTriggerCreatePropertiesId`, `IsCustom`, `MapId`, `SpawnDifficulties`, `PosX`, `PosY`, `PosZ`, `Orientation`, `ScriptName`, `Comment`) VALUES
(99876150, 99876150, 1, 2444, '0', 1498, -88, 337.3, 0, 'SmartAreaTriggerAI', 'Commotion at the Ruby Lifeshrine (66931)');

DELETE FROM `smart_scripts` WHERE `source_type`=12 AND `entryorguid` IN (99876150);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `target_type`, `target_param1`, `comment`) VALUES
(99876150, 12, 0, 0, 46, 0, 0, 33, 190292, 0, 0, 7, 0, 'Commotion at the Ruby Lifeshrine (66931)');

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceId`=12 AND `SourceEntry` IN (99876150);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `Comment`) VALUES
(22, 1, 99876150, 12, 0, 47, 0, 66931, 8, 0, '', 'quest 66931 incomplete');
