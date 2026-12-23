-- Snowdrift 37676 (The Sentinel of Winter, 1234314) and 40505 (Glacial Revenant, 1266178): a cylinder of radius 4 yd in place of the
-- sphere of 5 yd. In the logs a player has the slow (1235841, 1266193) up to 4 yd from the dead creature and not past it. A cylinder
-- holds a player's own position, a sphere also the player's combat reach. It reaches from 5 yd below to 10 yd above the ground.
UPDATE `areatrigger_create_properties` SET `Shape` = 4, `ShapeData0` = 4, `ShapeData1` = 4, `ShapeData2` = 15, `ShapeData3` = 15, `ShapeData4` = -5, `ShapeData5` = -5, `ShapeData6` = 0, `ShapeData7` = 0
WHERE `Id` IN (37676, 40505) AND `IsCustom` = 0;
