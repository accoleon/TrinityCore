-- The Twin Fangs (DungeonEncounter 3421): Vexhul and Ithraz fight from fixed points in the venom off the east edge of
-- the Pit of Fangs platform, 32 yd apart, and their melee reaches the platform. Retail raid finder kills (Warcraft Logs)
-- place Vexhul at (691.6, -16.2) and Ithraz at (691.3, 15.9) for the whole fight, and the players' melee swings land on
-- them from 13 to 31 yd (the 10th to the 90th percentile): a combat reach of 17.5 at the display scale 1.6 (28 yd)
-- gives a melee range of 30.8 yd to a player.
-- Vexhul
-- Ithraz

DELETE FROM `creature` WHERE `guid` IN (99401951, 99401952);
INSERT INTO `creature` (`guid`, `id`, `map`, `spawnDifficulties`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `unit_flags`) VALUES
(99401951, 257361, 3004, '14,15,16,17', 691.6, -16.2, 464.553, 2.594, 604800, 0),
(99401952, 257368, 3004, '14,15,16,17', 691.3, 15.9, 464.553, 3.686, 604800, 0);

DELETE FROM `creature_model_info` WHERE `DisplayID` IN (140993, 141309);
INSERT INTO `creature_model_info` (`DisplayID`, `BoundingRadius`, `CombatReach`) VALUES
(140993, 10.17, 17.5),
(141309, 10.17, 17.5);
