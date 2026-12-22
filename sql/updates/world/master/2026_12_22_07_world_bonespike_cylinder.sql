-- 37759 Bonespike (spell 1235192): a cylinder of radius 1 yd, 4 yd high from 3 yd below, in place of the sphere of 2.5 yd. A cylinder
-- holds a player's own position, a sphere also the player's combat reach.
UPDATE `areatrigger_create_properties` SET `Shape` = 4, `ShapeData0` = 1, `ShapeData1` = 1, `ShapeData2` = 4, `ShapeData3` = 4, `ShapeData4` = -3, `ShapeData5` = -3, `ShapeData6` = 0, `ShapeData7` = 0
WHERE `Id` = 37759 AND `IsCustom` = 0;
