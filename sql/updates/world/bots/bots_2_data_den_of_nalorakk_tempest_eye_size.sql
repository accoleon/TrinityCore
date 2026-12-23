-- The eye of Frozen Tempest 1235656 (The Sentinel of Winter; 37817, and 40573 the Normal override): a cylinder of radius 10 yd in
-- place of the sphere. In the logs a player has the outside aura 1297749 from 10 yd of the boss by his own position. A cylinder
-- holds a player's own position, a sphere also the player's combat reach. It reaches from 5 yd below to 10 yd above the ground.

DELETE FROM `areatrigger_create_properties` WHERE `Id` IN (37817, 40573);
INSERT INTO `areatrigger_create_properties` (`Id`, `IsCustom`, `AreaTriggerId`, `IsAreatriggerCustom`, `Shape`, `ShapeData0`, `ShapeData1`, `ShapeData2`, `ShapeData3`, `ShapeData4`, `ShapeData5`, `ScriptName`) VALUES
(37817, 0, 37817, 0, 4, 10, 10, 15, 15, -5, -5, 'at_sentinel_tempest_eye'),
(40573, 0, 40573, 0, 4, 10, 10, 15, 15, -5, -5, 'at_sentinel_tempest_eye');
