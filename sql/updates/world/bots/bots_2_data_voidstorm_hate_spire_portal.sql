-- The Hate Spire (91566): Dar'gul offers it to the Horde, the Portal to Hate Spire (630574) beside him takes the player to the Hate
-- Spire (the landing of its spell 1247959), and Ziadan (247374) there takes it and gives For My Horde (94844) and The Bastion of Might (94845).
-- Points: the portal and Ziadan at the quest's map points, the landing on the bridge RestedXP names. Ground z: the navmesh floor.
-- Estimates: the landing's exact place, 25 yards before the quest's trigger, and the facings.

DELETE FROM `gameobject` WHERE `guid` BETWEEN 99988300 AND 99988300;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(99988300, 630574, 2771, 2996, 437, -108.2, 4, 0.909297, -0.416147, 10, 255, 1);

DELETE FROM `spell_target_position` WHERE `ID`=1247959;
INSERT INTO `spell_target_position` (`ID`, `EffectIndex`, `OrderIndex`, `MapID`, `PositionX`, `PositionY`, `PositionZ`, `Orientation`) VALUES
(1247959, 0, 0, 2771, 3751, 949, -129.48, 4.71);

DELETE FROM `creature` WHERE `guid` BETWEEN 99988300 AND 99988300;
INSERT INTO `creature` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `MovementType`) VALUES
(99988300, 247374, 2771, 3751, 921, -129.57, 1.57, 120, 0, 0);
