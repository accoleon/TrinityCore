-- Quest 39027 Dargrul and the Hammer: leaving the enclave through its upper exit credits "Escape Bitestone Enclave"
-- (creature 93805) once Dargrul is dead.
DELETE FROM `areatrigger` WHERE `SpawnId` = 99571001;
INSERT INTO `areatrigger` (`SpawnId`, `AreaTriggerCreatePropertiesId`, `IsCustom`, `MapId`, `PosX`, `PosY`, `PosZ`, `Orientation`, `PhaseUseFlags`, `ScriptName`, `Comment`) VALUES
(99571001, 99571001, 1, 1220, 3553, 4703, 707.67, 0, 1, 'SmartAreaTriggerAI', 'Quest 39027 - Bitestone Enclave exit');
DELETE FROM `areatrigger_create_properties` WHERE `Id` = 99571001;
INSERT INTO `areatrigger_create_properties` (`Id`, `IsCustom`, `AreaTriggerId`, `IsAreatriggerCustom`, `Speed`, `Shape`, `ShapeData0`, `ShapeData1`, `ShapeData2`, `ShapeData3`, `ShapeData4`, `ShapeData5`) VALUES
(99571001, 1, 99571001, 1, 1, 1, 20, 20, 20, 20, 20, 20);
DELETE FROM `areatrigger_template` WHERE `Id` = 99571001;
INSERT INTO `areatrigger_template` (`Id`, `IsCustom`) VALUES
(99571001, 1);
DELETE FROM `smart_scripts` WHERE `source_type` = 12 AND `entryorguid` = 99571001;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `action_type`, `action_param1`, `target_type`, `comment`) VALUES
(99571001, 12, 0, 0, 46, 33, 93805, 7, 'Quest 39027 - On enter - Credit Escape Bitestone Enclave');
