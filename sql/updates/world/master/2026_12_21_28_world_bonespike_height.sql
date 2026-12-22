-- The Hoardmonger's Bonespike (areatrigger 37759): its cylinder reaches 1 yd above the ground (4 yd high, from 3 yd below). In the
-- logs a player Hearty Bellow throws over the spikes is seldom struck; the flight's top is 2.6 yd above the ground.
UPDATE `areatrigger_create_properties` SET `ShapeData2` = 4, `ShapeData3` = 4 WHERE `Id` = 37759 AND `IsCustom` = 0;
