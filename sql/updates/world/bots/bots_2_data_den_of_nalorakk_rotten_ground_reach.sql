-- Den of Nalorakk: Rotten Ground 1297700 (areatrigger 43133) reaches a player 4 yd from its centre. A sphere's test
-- (AreaTrigger::SearchUnitInSphere, IsWithinDist) adds the unit's combat reach, 1.5 yd for a player, so the 4 yd sphere struck
-- at 5.5 yd. In 24 stored Mythic+ fights, 90 percent of 560 ticks of 1297701 fell on a player within 4.0 yd of the centre; 1 s after
-- the hit the pool was on 44 of 77 players at 3-4 yd, 13 of 84 at 4-5 yd and none of 49 at 5-6 yd.

DELETE FROM `areatrigger_create_properties` WHERE `Id`=43133;
INSERT INTO `areatrigger_create_properties` (`Id`, `IsCustom`, `AreaTriggerId`, `IsAreatriggerCustom`, `ShapeData0`, `ShapeData1`) VALUES
(43133, 0, 43133, 0, 2.5, 2.5);
