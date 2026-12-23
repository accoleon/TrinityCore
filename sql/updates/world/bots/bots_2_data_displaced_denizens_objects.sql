-- Goobers whose use spell is the only credit of a quest objective stand at their documented points, on the ground

DELETE FROM `gameobject` WHERE `guid` IN (99859005, 99859006, 99859007, 99859008, 99859009, 99859010);
INSERT INTO `gameobject` (`guid`, `id`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(99859005, 527827, 7257, -4300, 88.67, 1.2, 0.564642, 0.825336, 300, 255, 1),
(99859006, 537179, 7249, -4342, 111.05, 4, 0.909297, -0.416147, 300, 255, 1),
(99859007, 537177, 7230, -4149, 84.55, 2.6, 0.963558, 0.267499, 300, 255, 1),
(99859008, 527829, 7275, -4139, 88.83, 5.3, 0.472031, -0.881582, 300, 255, 1),
(99859009, 527831, 7308, -4183, 89.3, 0.7, 0.342898, 0.939373, 300, 255, 1),
(99859010, 537178, 7403, -4077, 64.54, 3.4, 0.991665, -0.128844, 300, 255, 1);
