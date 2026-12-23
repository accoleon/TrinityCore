-- A gameobject a quest objective needs has a spawn at the point retail places it, on the ground.

DELETE FROM `gameobject` WHERE `guid`=99898001;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `zoneId`, `areaId`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(99898001, 242275, 1220, 7558, 7689, 1710.12, 6912.98, 27.0962, 0.725209, 0.354711, 0.934976, 300, 255, 1);
