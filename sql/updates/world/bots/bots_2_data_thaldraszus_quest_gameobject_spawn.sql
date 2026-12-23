-- A gameobject a quest objective needs has a spawn at the point the route guide names, on the ground.

DELETE FROM `gameobject` WHERE `guid`=99829001;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(99829001, 381968, 2444, 1103.95, -1033.51, 498.62, 1, 300, 255, 1);
