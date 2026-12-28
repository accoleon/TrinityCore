-- 39773: Soulkeeper Uriah's arrival credit. Dargrul and the Hammer (39027): the arrival before Dargrul gives the confrontation's
-- credit (a server areatrigger). 38909: the elder on the way up and the shaman beside Mayla Highmountain are its arrival credits.
-- Radii are a reconstruction.

UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry` IN (94547, 95078, 97095);

DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (94547, 95078, 97095);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`, `target_type`, `target_param1`, `target_param2`, `comment`) VALUES
(97095, 0, 0, 0, 10, 1, 15, 0, 0, 1, 33, 97095, 0, 7, 0, 0, 'Player in line of sight (15 yd) - Quest credit: Find Soulkeeper Uriah'),
(94547, 0, 0, 0, 10, 1, 25, 0, 0, 1, 33, 94547, 0, 7, 0, 0, 'Player in line of sight (25 yd) - Quest credit: Lead Jale Rivermane to Thunder Totem'),
(95078, 0, 0, 0, 10, 1, 15, 0, 0, 1, 33, 95078, 0, 7, 0, 0, 'Player in line of sight (15 yd) - Quest credit: Follow Jale to Mayla Highmountain');

DELETE FROM `areatrigger` WHERE `SpawnId` IN (99572001, 99572003);
INSERT INTO `areatrigger` (`SpawnId`, `AreaTriggerCreatePropertiesId`, `IsCustom`, `MapId`, `PosX`, `PosY`, `PosZ`, `Orientation`, `PhaseUseFlags`, `ScriptName`, `Comment`) VALUES
(99572001, 99572001, 1, 1220, 3465, 4508, 681, 0, 1, 'SmartAreaTriggerAI', 'Dargrul and the Hammer (39027) - Confront Dargrul the Underking'),
(99572003, 99572003, 1, 1220, 4047.5, 4475.9, 663.3, 0, 1, 'SmartAreaTriggerAI', 'Get to High Ground (38909) - Lead Jale Rivermane to Thunder Totem (lower entrance)');

DELETE FROM `areatrigger_create_properties` WHERE `Id` IN (99572001, 99572003);
INSERT INTO `areatrigger_create_properties` (`Id`, `IsCustom`, `AreaTriggerId`, `IsAreatriggerCustom`, `ShapeData0`, `ShapeData1`) VALUES
(99572001, 1, 99572001, 1, 30, 30),
(99572003, 1, 99572003, 1, 15, 15);

DELETE FROM `areatrigger_template` WHERE `Id` IN (99572001, 99572003);
INSERT INTO `areatrigger_template` (`Id`, `IsCustom`) VALUES
(99572001, 1),
(99572003, 1);

DELETE FROM `smart_scripts` WHERE `source_type`=12 AND `entryorguid` IN (99572001, 99572003);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`, `target_type`, `target_param1`, `target_param2`, `comment`) VALUES
(99572001, 12, 0, 0, 46, 0, 0, 0, 0, 0, 33, 94610, 0, 7, 0, 0, 'Dargrul and the Hammer (39027) - Confront Dargrul the Underking'),
(99572003, 12, 0, 0, 46, 0, 0, 0, 0, 0, 33, 94547, 0, 7, 0, 0, 'Get to High Ground (38909) - Lead Jale Rivermane to Thunder Totem (lower entrance)');
