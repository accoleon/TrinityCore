-- The eye of Frozen Tempest 1235656 (The Sentinel of Winter; 37817, and 40573 the Normal override): a cylinder of radius 10 yd in
-- place of the sphere. In the logs a player has the outside aura 1297749 from 10 yd of the boss by his own position. A cylinder
-- holds a player's own position, a sphere also the player's combat reach. It reaches from 5 yd below to 10 yd above the ground.
UPDATE `areatrigger_create_properties` SET `Shape` = 4, `ShapeData0` = 10, `ShapeData1` = 10, `ShapeData2` = 15, `ShapeData3` = 15, `ShapeData4` = -5, `ShapeData5` = -5, `ShapeData6` = 0, `ShapeData7` = 0
WHERE `Id` IN (37817, 40573) AND `IsCustom` = 0;
