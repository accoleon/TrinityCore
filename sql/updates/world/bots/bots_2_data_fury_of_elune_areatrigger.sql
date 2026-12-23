-- Fury of Elune 202770: its areatrigger 6887 damages the enemies around the spell's target every half second (211545).

DELETE FROM `areatrigger_create_properties` WHERE `Id`=6887;
INSERT INTO `areatrigger_create_properties` (`Id`, `IsCustom`, `AreaTriggerId`, `IsAreatriggerCustom`, `Flags`, `TimeToTargetScale`, `Speed`, `Shape`, `ShapeData0`, `ShapeData1`, `ShapeData2`, `ShapeData3`, `ShapeData4`, `ShapeData5`, `ScriptName`, `VerifiedBuild`) VALUES
(6887, 0, 11393, 0, 16, 8000, 7, 4, 8, 8, 15, 15, -3, -3, 'at_dru_fury_of_elune', 40120);
