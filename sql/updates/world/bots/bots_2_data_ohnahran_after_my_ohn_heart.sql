-- After My Ohn Heart (70721), Ohn'ahran Plains: objective 431384 "Meet Narman and Dawa by the water." is
-- QUEST_OBJECTIVE_AREA_TRIGGER_ENTER on serverside areatrigger 24794, credited when a player enters it.
-- No source carries the 24794 shape or spawn; a sphere of radius 10 (inferred) is placed at the mountain-top pond
-- beside the turn-in NPC Hunter Narman 197011, phase 0 like that spawn.

DELETE FROM `areatrigger` WHERE `SpawnId`=99449801;
INSERT INTO `areatrigger` (`SpawnId`, `AreaTriggerCreatePropertiesId`, `IsCustom`, `MapId`, `PosX`, `PosY`, `PosZ`, `Orientation`, `Comment`) VALUES
(99449801, 99449801, 1, 2444, -1632, 3284, 576.5, 0, 'Ohn\'ahran Plains pond - Meet Narman and Dawa by the water (70721)');

DELETE FROM `areatrigger_create_properties` WHERE `Id`=99449801;
INSERT INTO `areatrigger_create_properties` (`Id`, `IsCustom`, `AreaTriggerId`, `IsAreatriggerCustom`, `ShapeData0`, `ShapeData1`) VALUES
(99449801, 1, 24794, 0, 10, 10);

DELETE FROM `areatrigger_template` WHERE `Id`=24794;
INSERT INTO `areatrigger_template` (`Id`, `IsCustom`) VALUES
(24794, 0);
