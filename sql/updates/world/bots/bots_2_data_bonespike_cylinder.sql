-- 37759 Bonespike (spell 1235192): a cylinder of radius 1 yd, 4 yd high from 3 yd below, in place of the sphere of 2.5 yd. A cylinder
-- holds a player's own position, a sphere also the player's combat reach.

DELETE FROM `areatrigger_create_properties` WHERE `Id`=37759;
INSERT INTO `areatrigger_create_properties` (`Id`, `IsCustom`, `AreaTriggerId`, `IsAreatriggerCustom`, `Shape`, `ShapeData0`, `ShapeData1`, `ShapeData2`, `ShapeData3`, `ShapeData4`, `ShapeData5`, `ScriptName`) VALUES
(37759, 0, 37759, 0, 4, 1, 1, 4, 4, -3, -3, 'at_hoardmonger_bonespike');
