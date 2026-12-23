-- Goobers whose use spell is the only credit of a quest objective stand at their documented points, and the quest's
-- chest stands beside them
DELETE FROM `gameobject` WHERE `guid` BETWEEN 99859001 AND 99859004;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnDifficulties`, `phaseUseFlags`, `PhaseId`, `PhaseGroup`, `terrainSwapMap`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`, `ScriptName`, `StringId`, `VerifiedBuild`) VALUES
(99859001, 527187, 0, 0, 0, '0', 0, 0, 0, -1, 7390.12, -4215.2, 70.1981, 4.12203, 0, 0, -0.88223, 0.470819, 300, 255, 1, '', NULL, 0),
(99859002, 527211, 0, 0, 0, '0', 0, 0, 0, -1, 7336.85, -4179.45, 89.095, 2.56669, 0, 0, -0.95897, -0.283509, 300, 255, 1, '', NULL, 0),
(99859003, 527209, 0, 0, 0, '0', 0, 0, 0, -1, 7277.6, -4279.04, 86.6213, 1.95755, 0, 0, -0.829815, -0.558039, 300, 255, 1, '', NULL, 0),
(99859004, 517146, 0, 0, 0, '0', 0, 0, 0, -1, 7260.24, -4287.81, 89.5787, 5.75343, 0, 0, -0.261792, 0.965124, 300, 255, 1, '', NULL, 0);

-- A quest chest fills from its own loot list, and shows the item only to a player who needs it
UPDATE `gameobject_template` SET `Data1` = 517146 WHERE `entry` = 517146;
DELETE FROM `gameobject_loot_template` WHERE `Entry` = 517146;
INSERT INTO `gameobject_loot_template` (`Entry`, `ItemType`, `Item`, `Chance`, `QuestRequired`, `LootMode`, `GroupId`, `MinCount`, `MaxCount`, `Comment`) VALUES
(517146, 0, 237722, 100, 1, 1, 0, 1, 1, NULL);
