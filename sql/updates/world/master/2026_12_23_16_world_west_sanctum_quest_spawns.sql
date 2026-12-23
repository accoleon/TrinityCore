-- Creatures that are the only source of a quest objective wander the documented grounds, attackable at the zone's level range, and the quest's ender stands beside its neighbour
DELETE FROM `creature` WHERE `guid` BETWEEN 99858001 AND 99858018;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnDifficulties`, `phaseUseFlags`, `PhaseId`, `PhaseGroup`, `terrainSwapMap`, `modelid`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `currentwaypoint`, `curHealthPct`, `MovementType`, `npcflag`, `unit_flags`, `unit_flags2`, `unit_flags3`, `ScriptName`, `StringId`, `VerifiedBuild`) VALUES
(99858001, 242604, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, 7653.76, -3640.91, 30.17, 5.23, 120, 8, 0, NULL, 1, NULL, NULL, NULL, NULL, '', NULL, 0),
(99858002, 242604, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, 7703.98, -3659.74, 31.61, 5.23, 120, 8, 0, NULL, 1, NULL, NULL, NULL, NULL, '', NULL, 0),
(99858003, 242604, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, 7703.98, -3678.57, 24.34, 5.23, 120, 8, 0, NULL, 1, NULL, NULL, NULL, NULL, '', NULL, 0),
(99858004, 242604, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, 7678.87, -3678.57, 22.97, 5.23, 120, 8, 0, NULL, 1, NULL, NULL, NULL, NULL, '', NULL, 0),
(99858005, 242604, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, 7816.96, -3716.23, 23.27, 5.23, 120, 8, 0, NULL, 1, NULL, NULL, NULL, NULL, '', NULL, 0),
(99858006, 242604, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, 7738.28, -3775.7, 25.01, 3.88, 120, 8, 0, NULL, 1, NULL, NULL, NULL, NULL, '', NULL, 0),
(99858007, 242520, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, 7744.7, -3655.89, 27.22, 4.16, 120, 8, 0, NULL, 1, NULL, NULL, NULL, NULL, '', NULL, 0),
(99858008, 242520, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, 7754.19, -3659.74, 27.6, 5.23, 120, 8, 0, NULL, 1, NULL, NULL, NULL, NULL, '', NULL, 0),
(99858009, 242520, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, 7666.31, -3697.4, 26.33, 5.23, 120, 8, 0, NULL, 1, NULL, NULL, NULL, NULL, '', NULL, 0),
(99858010, 242520, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, 7757.38, -3765.83, 22.96, 4.11, 120, 8, 0, NULL, 1, NULL, NULL, NULL, NULL, '', NULL, 0),
(99858011, 242520, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, 7729.08, -3753.89, 22.85, 5.23, 120, 8, 0, NULL, 1, NULL, NULL, NULL, NULL, '', NULL, 0),
(99858012, 242521, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, 7729.08, -3640.91, 29.16, 5.23, 120, 8, 0, NULL, 1, NULL, NULL, NULL, NULL, '', NULL, 0),
(99858013, 242521, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, 7766.75, -3659.74, 31.41, 5.23, 120, 8, 0, NULL, 1, NULL, NULL, NULL, NULL, '', NULL, 0),
(99858014, 242521, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, 7653.76, -3697.4, 28.94, 5.23, 120, 8, 0, NULL, 1, NULL, NULL, NULL, NULL, '', NULL, 0),
(99858015, 242521, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, 7795.13, -3721.27, 23.49, 0.68, 120, 8, 0, NULL, 1, NULL, NULL, NULL, NULL, '', NULL, 0),
(99858016, 242521, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, 7709.4, -3735.19, 24.21, 2.82, 120, 8, 0, NULL, 1, NULL, NULL, NULL, NULL, '', NULL, 0),
(99858017, 240416, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, 7717.97, -3448.16, 48.45, 3.78, 60, 5, 0, NULL, 1, NULL, NULL, NULL, NULL, '', NULL, 0),
(99858018, 240421, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, 7708.37, -3586.31, 37.2, 2.25, 300, 0, 0, NULL, 0, NULL, NULL, NULL, NULL, '', NULL, 0);

UPDATE `creature_template` SET `faction` = 7 WHERE `entry` IN (242604, 242520, 242521) AND `faction` = 35;
UPDATE `creature_template` SET `faction` = 14 WHERE `entry` = 240416 AND `faction` = 35;

UPDATE `creature_template_difficulty` SET `ContentTuningID` = 3321 WHERE `Entry` IN (242604, 242520, 242521, 240416) AND `DifficultyID` = 0 AND `ContentTuningID` = 0;

-- A quest chest with personal loot stands at its documented point and fills from the loot list of its personal loot id
DELETE FROM `gameobject` WHERE `guid` = 99858001;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnDifficulties`, `phaseUseFlags`, `PhaseId`, `PhaseGroup`, `terrainSwapMap`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`, `ScriptName`, `StringId`, `VerifiedBuild`) VALUES
(99858001, 526810, 0, 0, 0, '0', 0, 0, 0, -1, 7703.98, -3443.21, 47.41, 4.12203, 0, 0, -0.88223, 0.470819, 60, 255, 1, '', NULL, 0);

DELETE FROM `gameobject_loot_template` WHERE `Entry` = 132801 AND `ItemType` = 0 AND `Item` = 241192;
INSERT INTO `gameobject_loot_template` (`Entry`, `ItemType`, `Item`, `Chance`, `QuestRequired`, `LootMode`, `GroupId`, `MinCount`, `MaxCount`, `Comment`) VALUES
(132801, 0, 241192, 100, 1, 1, 0, 1, 1, NULL);
