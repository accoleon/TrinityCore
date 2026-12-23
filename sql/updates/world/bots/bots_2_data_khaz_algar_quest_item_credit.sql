-- An item objective that becomes complete casts the kill credit spell of the quest's counting objective on the player
-- Each quest pile holds its own item only
-- The underwater pile stands on the lake bed: the map height at its point

DELETE FROM `gameobject` WHERE `guid`=99530431;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(99530431, 423596, 2552, 987.886, -3729.92, -13.15, 0.45504, -0.225562, -0.974229, 300, 255, 1);

DELETE FROM `quest_objectives_completion_effect` WHERE `ObjectiveID` IN (446774, 446775, 446776);
INSERT INTO `quest_objectives_completion_effect` (`ObjectiveID`, `SpellID`) VALUES
(446774, 435462),
(446775, 435462),
(446776, 435462);
