-- After My Ohn Heart (70721), Ohn'ahran Plains: objective 431384 "Meet Narman and Dawa by the water." is
-- QUEST_OBJECTIVE_AREA_TRIGGER_ENTER on serverside areatrigger 24794, credited when a player enters it.
-- No source carries the 24794 shape or spawn; a sphere of radius 10 (inferred) is placed at the mountain-top pond
-- beside the turn-in NPC Hunter Narman 197011, phase 0 like that spawn.

SET @AT := 99449801;

DELETE FROM `areatrigger_template` WHERE `Id` = 24794 AND `IsCustom` = 0;
INSERT INTO `areatrigger_template` (`Id`, `IsCustom`, `Flags`, `ActionSetId`, `ActionSetFlags`, `VerifiedBuild`) VALUES (24794, 0, 0, 0, 0, 0);
DELETE FROM `areatrigger_create_properties` WHERE `Id` = @AT AND `IsCustom` = 1;
INSERT INTO `areatrigger_create_properties` (`Id`, `IsCustom`, `AreaTriggerId`, `IsAreatriggerCustom`, `Flags`, `MoveCurveId`, `ScaleCurveId`, `MorphCurveId`, `FacingCurveId`, `AnimId`, `AnimKitId`, `DecalPropertiesId`, `SpellForVisuals`, `TimeToTargetScale`, `Shape`, `ShapeData0`, `ShapeData1`, `ShapeData2`, `ShapeData3`, `ShapeData4`, `ShapeData5`, `ShapeData6`, `ShapeData7`, `ScriptName`, `VerifiedBuild`) VALUES
(@AT, 1, 24794, 0, 0, 0, 0, 0, 0, -1, 0, 0, NULL, 0, 0, 10, 10, 0, 0, 0, 0, 0, 0, '', 0);
DELETE FROM `areatrigger` WHERE `SpawnId` = @AT;
INSERT INTO `areatrigger` (`SpawnId`, `AreaTriggerCreatePropertiesId`, `IsCustom`, `MapId`, `SpawnDifficulties`, `PosX`, `PosY`, `PosZ`, `Orientation`, `PhaseUseFlags`, `PhaseId`, `PhaseGroup`, `ScriptName`, `Comment`, `VerifiedBuild`) VALUES
(@AT, @AT, 1, 2444, '0', -1632.0, 3284.0, 576.5, 0, 0, 0, 0, '', 'Ohn''ahran Plains pond - Meet Narman and Dawa by the water (70721)', 0);
