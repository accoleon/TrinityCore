-- Weapons Crate spawns at the second and third crate points of the quest route: the guide's gameobject
-- credit lookup finds a spawn within range of each step point.

DELETE FROM `gameobject` WHERE `guid` IN (99531084, 99531085);
INSERT INTO `gameobject` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(99531084, 416392, 2552, 725.8, -2670.2, 3.96, 2.13427, -0.875821, -0.482636, 300, 255, 1),
(99531085, 416392, 2552, 634.6, -2781.3, 7.14, 2.13427, -0.875821, -0.482636, 300, 255, 1);
