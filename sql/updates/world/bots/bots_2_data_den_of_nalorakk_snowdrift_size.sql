-- Snowdrift 37676 (The Sentinel of Winter, 1234314) and 40505 (Glacial Revenant, 1266178): a cylinder of radius 4 yd in place of the
-- sphere of 5 yd. In the logs a player has the slow (1235841, 1266193) up to 4 yd from the dead creature and not past it. A cylinder
-- holds a player's own position, a sphere also the player's combat reach. It reaches from 5 yd below to 10 yd above the ground.

DELETE FROM `areatrigger_create_properties` WHERE `Id` IN (37676, 40505);
INSERT INTO `areatrigger_create_properties` (`Id`, `IsCustom`, `AreaTriggerId`, `IsAreatriggerCustom`, `Shape`, `ShapeData0`, `ShapeData1`, `ShapeData2`, `ShapeData3`, `ShapeData4`, `ShapeData5`, `ScriptName`) VALUES
(37676, 0, 37676, 0, 4, 4, 4, 15, 15, -5, -5, 'at_sentinel_snowdrift'),
(40505, 0, 40505, 0, 4, 4, 4, 15, 15, -5, -5, 'at_den_of_nalorakk_snowdrift');
