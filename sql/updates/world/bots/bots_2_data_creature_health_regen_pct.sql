-- the Vashj'ir quest enders and Rhea's Badlands camp spawns use the default health (curHealthPct NULL); their templates regenerate health.

DELETE FROM `creature` WHERE `guid` IN (99275068, 99275069, 99275070, 99275071, 99275072, 99275073);
INSERT INTO `creature` (`guid`, `id`, `position_x`, `position_y`, `position_z`, `spawntimesecs`, `VerifiedBuild`) VALUES
(99275068, 39881, -6612.183, 4275.65, -562.875, 300, 69497),
(99275069, 41324, -5136.262, 3283.104, -118, 300, 69497),
(99275070, 41600, -6883.9834, 5967.633, -764.772, 300, 69497),
(99275071, 46654, -7036.3, -2552.2, 252.3, 300, 69497),
(99275072, 46654, -6724.1, -2459.4, 272.8, 300, 69497),
(99275073, 46654, -6537.5, -2391.9, 293.3, 300, 69497);
