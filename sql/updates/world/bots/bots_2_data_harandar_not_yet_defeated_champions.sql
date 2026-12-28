-- Not-Yet Defeated Champions (90622): entering the Grudge Pit gives the credit of the quest's first objective.
-- Sources: the pit's outline (the quest's map points), the credit (the objective "Enter the Grudge Pit").
-- Estimates: that an area trigger gives it, its circle.

DELETE FROM `areatrigger` WHERE `SpawnId`=99862003;
INSERT INTO `areatrigger` (`SpawnId`, `AreaTriggerCreatePropertiesId`, `IsCustom`, `MapId`, `PosX`, `PosY`, `PosZ`, `Orientation`, `PhaseUseFlags`, `Comment`) VALUES
(99862003, 99862003, 1, 2694, -804, -1841, 911, 0, 1, 'Not-Yet Defeated Champions - Enter the Grudge Pit');

DELETE FROM `areatrigger_create_properties` WHERE `Id`=99862003;
INSERT INTO `areatrigger_create_properties` (`Id`, `IsCustom`, `AreaTriggerId`, `IsAreatriggerCustom`, `ShapeData0`, `ShapeData1`, `ScriptName`) VALUES
(99862003, 1, 99862003, 1, 47, 47, 'SmartAreaTriggerAI');

DELETE FROM `areatrigger_template` WHERE `Id`=99862003;
INSERT INTO `areatrigger_template` (`Id`, `IsCustom`) VALUES
(99862003, 1);

DELETE FROM `smart_scripts` WHERE `entryorguid`=99862003 AND `source_type`=12;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `action_type`, `action_param1`, `target_type`, `comment`) VALUES
(99862003, 12, 0, 0, 46, 33, 252783, 7, 'The Grudge Pit - On enter - Credit the entry');
