-- The Sizzling Kegs stand at their quest's POI points on the floor under the fuse beams; their use spells give the
-- quest's kill credit.
DELETE FROM `gameobject` WHERE `guid` BETWEEN 99885000 AND 99885003;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnDifficulties`, `phaseUseFlags`, `PhaseId`, `PhaseGroup`, `terrainSwapMap`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`, `ScriptName`, `StringId`, `VerifiedBuild`) VALUES
(99885000, 422147, 2552, 0, 0, '0', 0, 0, 0, -1, 2708, -4728, 69.29, 0, 0, 0, 0, 1, 300, 255, 1, '', NULL, 0),
(99885001, 446634, 2552, 0, 0, '0', 0, 0, 0, -1, 2733, -4705, 69.31, 0, 0, 0, 0, 1, 300, 255, 1, '', NULL, 0),
(99885002, 446635, 2552, 0, 0, '0', 0, 0, 0, -1, 2763, -4696, 69.19, 0, 0, 0, 0, 1, 300, 255, 1, '', NULL, 0),
(99885003, 446636, 2552, 0, 0, '0', 0, 0, 0, -1, 2768, -4729, 69.18, 0, 0, 0, 0, 1, 300, 255, 1, '', NULL, 0);
