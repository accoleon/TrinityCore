-- WANTED: Frigellus 376757, the gameobject_queststarter of quest 66488 (The Azure Span), at LoreWalker's spawn
DELETE FROM `gameobject` WHERE `guid` = 99505000;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnDifficulties`, `phaseUseFlags`, `PhaseId`, `PhaseGroup`, `terrainSwapMap`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`, `ScriptName`, `StringId`, `VerifiedBuild`) VALUES
(99505000, 376757, 2444, 0, 0, '0', 0, 0, 0, -1, -3802.69, 467.589, 648.035, 1.39198, 0, 0, 0.641144, 0.767421, 7200, 255, 1, '', NULL, 0);
