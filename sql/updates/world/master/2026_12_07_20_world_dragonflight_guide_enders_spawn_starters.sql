-- Spawns for the Dragonflight guide quest enders that have none, and the creature_queststarter rows for the quests whose
-- Zygor accept step talks to them. Positions: Shiri 185472, Scalecommanders 199199 / 199204 and Tukkaraq 200558 are
-- LoreWalker world.creature rows (phase 0). Scalecommander Emberthal 199135 / 199141, Celormu 199118, Madam Shadow 203968
-- and the Demonic Gateway 405307 stand at the Zygor turn-in point with z from the navmesh; Madam Shadow is moved about
-- 3 yd off Korgol Crushskull (55402) onto the same wooden floor (z 17.07, as the bot-position floor read). Heleth the Wise 197100 and Venderthvan 197201 stand on the upper
-- layer (z ~1331) of the Zygor points 45.90,25.98 / 45.94,25.97 / 45.83,25.99, whose exact points are off the mesh.

DELETE FROM `creature` WHERE `guid` IN (99483100, 99483101, 99483102, 99483103, 99483104, 99483105, 99483106, 99483107, 99483108, 99483109);
INSERT INTO `creature` (`guid`, `id`, `map`, `spawnDifficulties`, `PhaseId`, `PhaseGroup`, `terrainSwapMap`, `modelid`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `currentwaypoint`, `MovementType`, `VerifiedBuild`) VALUES
(99483100, 185472, 1, '0', 0, 0, -1, 0, 0, 1603.94, -4357.01, 21.33, 2.225, 300, 0, 0, 0, 0),
(99483101, 199199, 2444, '0', 0, 0, -1, 0, 0, 6398.37, -2540.41, 12.83, 2.045, 300, 0, 0, 0, 0),
(99483102, 199204, 2444, '0', 0, 0, -1, 0, 0, 6422.75, -2550.73, 12.31, 0.873, 300, 0, 0, 0, 0),
(99483103, 200558, 2444, '0', 0, 0, -1, 0, 0, 6426.2, -2497.87, 13.8, 3.829, 300, 0, 0, 0, 0),
(99483104, 199135, 2444, '0', 0, 0, -1, 0, 0, 6125.2, -3598.1, 197.34, 0, 300, 0, 0, 0, 0),
(99483105, 199141, 2444, '0', 0, 0, -1, 0, 0, 6067.5, -3603.1, 199.63, 0, 300, 0, 0, 0, 0),
(99483106, 203968, 974, '0', 0, 0, -1, 0, 0, -4303.5, 6390.5, 17.07, 5.58, 300, 0, 0, 0, 0),
(99483107, 199118, 2444, '0', 0, 0, -1, 0, 0, -410, 148.3, 543.9, 0, 300, 0, 0, 0, 0),
(99483108, 197100, 2444, '0', 0, 0, -1, 0, 0, -2815, 497, 1331.33, 0, 300, 0, 0, 0, 0),
(99483109, 197201, 2444, '0', 0, 0, -1, 0, 0, -2815, 502, 1331.4, 0, 300, 0, 0, 0, 0);

DELETE FROM `gameobject` WHERE `guid` = 99505100;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnDifficulties`, `phaseUseFlags`, `PhaseId`, `PhaseGroup`, `terrainSwapMap`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`, `ScriptName`, `StringId`, `VerifiedBuild`) VALUES
(99505100, 405307, 974, 0, 0, '0', 0, 0, 0, -1, -4094.2, 6157.8, 15.71, 0, 0, 0, 0, 1, 300, 255, 1, '', NULL, 0);

DELETE FROM `creature_queststarter` WHERE (`id`, `quest`) IN ((197100,71094),(197100,71095),(197201,71096),(197201,71097),(193411,72483),(193411,72484),(199135,72514),(199141,72515),(203968,75539),(203968,75540));
INSERT INTO `creature_queststarter` (`id`, `quest`) VALUES
(197100, 71094),
(197100, 71095),
(197201, 71096),
(197201, 71097),
(193411, 72483),
(193411, 72484),
(199135, 72514),
(199141, 72515),
(203968, 75539),
(203968, 75540);

UPDATE `creature_template` SET `npcflag` = `npcflag` | 2 WHERE `entry` IN (197100, 197201, 193411, 199135, 199141, 203968);
