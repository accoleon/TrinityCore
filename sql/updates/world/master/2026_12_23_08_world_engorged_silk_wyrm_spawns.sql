-- A creature that is the only source of a quest item wanders the grounds at the documented points, neutral and attackable at the zone's level range
DELETE FROM `creature` WHERE `guid` BETWEEN 99856001 AND 99856006;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnDifficulties`, `phaseUseFlags`, `PhaseId`, `PhaseGroup`, `terrainSwapMap`, `modelid`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `currentwaypoint`, `curHealthPct`, `MovementType`, `npcflag`, `unit_flags`, `unit_flags2`, `unit_flags3`, `ScriptName`, `StringId`, `VerifiedBuild`) VALUES
(99856001, 247649, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, 8017.83, -4224.62, 29.33, 0.6, 120, 5, 0, NULL, 1, NULL, NULL, NULL, NULL, '', NULL, 0),
(99856002, 247649, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, 7955.06, -4224.62, 30.58, 1.6, 120, 5, 0, NULL, 1, NULL, NULL, NULL, NULL, '', NULL, 0),
(99856003, 247649, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, 7919.4, -4224.62, 31.86, 2.6, 120, 5, 0, NULL, 1, NULL, NULL, NULL, NULL, '', NULL, 0),
(99856004, 247649, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, 7955.06, -4243.44, 29.99, 3.6, 120, 5, 0, NULL, 1, NULL, NULL, NULL, NULL, '', NULL, 0),
(99856005, 247649, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, 8005.28, -4262.27, 28.27, 4.6, 120, 5, 0, NULL, 1, NULL, NULL, NULL, NULL, '', NULL, 0),
(99856006, 247649, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, 7934.95, -4259.27, 29.75, 5.6, 120, 5, 0, NULL, 1, NULL, NULL, NULL, NULL, '', NULL, 0);

UPDATE `creature_template` SET `faction` = 7 WHERE `entry` = 247649 AND `faction` = 35;

UPDATE `creature_template_difficulty` SET `ContentTuningID` = 3321 WHERE `Entry` = 247649 AND `DifficultyID` = 0 AND `ContentTuningID` = 0;

-- The quest giver stands on the building's floor, not on the terrain under it
UPDATE `creature` SET `position_z` = 33.15 WHERE `guid` = 99482760 AND `id` = 250888 AND `position_z` < 30;
