-- Proto Problems (65898): The Black Locus (376121) on the platform above the valley, beside Hypoxicron (186334).
-- Its goober spell 392374 creates item 193601.

DELETE FROM `gameobject` WHERE `guid`=99470229;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `zoneId`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(99470229, 376121, 2444, 13645, 545.712, 2232.53, 396.327, 4.66908, -0.722252, 0.69163, 300, 255, 1);
