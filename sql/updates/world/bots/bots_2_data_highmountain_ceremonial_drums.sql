-- Ceremonial drums of quest 42622 at the guide's own points, where no other spawn stands; z from the navmesh.
DELETE FROM `gameobject` WHERE `guid` BETWEEN 99571100 AND 99571109;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(99571100, 250904, 1220, 4060, 4428, 768.5, 0, 0, 0, 0, 1, 120, 255, 1),
(99571101, 250904, 1220, 3936, 4432, 769.3, 0, 0, 0, 0, 1, 120, 255, 1),
(99571102, 250903, 1220, 3912, 4446, 775.5, 0, 0, 0, 0, 1, 120, 255, 1),
(99571103, 250903, 1220, 3892, 4501, 776.8, 0, 0, 0, 0, 1, 120, 255, 1),
(99571104, 250904, 1220, 3896, 4501, 776.8, 0, 0, 0, 0, 1, 120, 255, 1),
(99571105, 250904, 1220, 4113, 4297, 768.3, 0, 0, 0, 0, 1, 120, 255, 1);
