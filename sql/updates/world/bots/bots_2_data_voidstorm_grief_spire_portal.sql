-- The Grief Spire (91565): the Portal to Grief Spire (630572) beside Amari Lyndon (257479), and where its spell (1248075) lands.
-- Points: the quest's map points; ground z: the navmesh floor. Estimates: the landing, 25 yards before the quest's trigger, and the facings.
DELETE FROM `gameobject` WHERE `guid`=99936107;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(99936107, 630572, 2771, 2867.5, 109, -109, 2.6, 0.9635582, 0.2674988, 10, 255, 1);
DELETE FROM `spell_target_position` WHERE `ID`=1248075;
INSERT INTO `spell_target_position` (`ID`, `EffectIndex`, `OrderIndex`, `MapID`, `PositionX`, `PositionY`, `PositionZ`, `Orientation`) VALUES
(1248075, 0, 0, 2771, 3111, -1400, -66.8, 1.57);
