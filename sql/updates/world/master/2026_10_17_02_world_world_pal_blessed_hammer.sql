-- Blessed Hammer (204019) effect 0 creates areatrigger createproperties 6006, which did not exist.
-- Geometry is an ESTIMATE (no sniff): orbit around the cast position, radius 2 -> 10 yd over 5 s, sphere radius 2.
DELETE FROM `areatrigger_create_properties_orbit` WHERE `AreaTriggerCreatePropertiesId` = 6006 AND `IsCustom` = 0;
DELETE FROM `areatrigger_create_properties` WHERE `Id` = 6006 AND `IsCustom` = 0;
DELETE FROM `areatrigger_template` WHERE `Id` = 36800 AND `IsCustom` = 1;

INSERT INTO `areatrigger_template` (`Id`, `IsCustom`, `Flags`, `ActionSetId`, `ActionSetFlags`, `VerifiedBuild`) VALUES
(36800, 1, 0, 0, 0, 0);

INSERT INTO `areatrigger_create_properties` (`Id`, `IsCustom`, `AreaTriggerId`, `IsAreatriggerCustom`, `Flags`, `MoveCurveId`, `ScaleCurveId`, `MorphCurveId`, `FacingCurveId`, `AnimId`, `AnimKitId`, `DecalPropertiesId`, `SpellForVisuals`, `PositionalSoundKitId`, `TimeToTargetScale`, `Speed`, `SpeedIsTime`, `Shape`, `ShapeData0`, `ShapeData1`, `ShapeData2`, `ShapeData3`, `ShapeData4`, `ShapeData5`, `ShapeData6`, `ShapeData7`, `ScriptName`, `VerifiedBuild`) VALUES
(6006, 0, 36800, 1, 0, 0, 0, 0, 0, -1, 0, 0, NULL, 0, 5000, 1, 0, 0, 2, 2, 0, 0, 0, 0, 0, 0, 'areatrigger_pal_blessed_hammer', 0);

INSERT INTO `areatrigger_create_properties_orbit` (`AreaTriggerCreatePropertiesId`, `IsCustom`, `ExtraTimeForBlending`, `CircleRadius`, `BlendFromRadius`, `InitialAngle`, `ZOffset`, `CounterClockwise`, `CanLoop`, `VerifiedBuild`) VALUES
(6006, 0, 0, 10, 2, 0, 0, 0, 1, 0);
