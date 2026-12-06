-- Competing Company (65895): the four clues and their "Clue found" credit (191078).
-- Clue found is credited by quest_competing_company when a clue item enters the quest's progress.
INSERT INTO `quest_template_addon` (`ID`, `ScriptName`) VALUES (65895, 'quest_competing_company')
    ON DUPLICATE KEY UPDATE `ScriptName` = VALUES(`ScriptName`);

-- Remains of Keskahz (376113) holds the Recruitment Roster (198078).
UPDATE `gameobject_template` SET `Data1` = 376113 WHERE `entry` = 376113;

DELETE FROM `gameobject_loot_template` WHERE `Entry` = 376113 AND `Item` = 198078;
INSERT INTO `gameobject_loot_template` (`Entry`, `ItemType`, `Item`, `Chance`, `QuestRequired`, `LootMode`, `GroupId`, `MinCount`, `MaxCount`, `Comment`) VALUES
(376113, 0, 198078, 100, 1, 1, 0, 1, 1, 'Remains of Keskahz - Recruitment Roster');

DELETE FROM `gameobject` WHERE `guid` = 99470228;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnDifficulties`, `phaseUseFlags`, `PhaseId`, `PhaseGroup`, `terrainSwapMap`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`, `ScriptName`, `StringId`, `VerifiedBuild`) VALUES
(99470228, 376113, 2444, 0, 0, '0', 0, 0, 0, -1, 481.514, 2146.3, 382.684, 6.20759, 0, 0, -0.0377862, 0.999286, 300, 255, 1, '', NULL, 0);
