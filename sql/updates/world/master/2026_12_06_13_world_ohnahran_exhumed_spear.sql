-- Return to Mender (66652): the Exhumed Spear (377138) beside Tombcaller Ganzaya holds Spear Retrieved (192496).
UPDATE `gameobject_template` SET `Data1` = 377138 WHERE `entry` = 377138;

DELETE FROM `gameobject_loot_template` WHERE `Entry` = 377138 AND `Item` = 192496;
INSERT INTO `gameobject_loot_template` (`Entry`, `ItemType`, `Item`, `Chance`, `QuestRequired`, `LootMode`, `GroupId`, `MinCount`, `MaxCount`, `Comment`) VALUES
(377138, 0, 192496, 100, 1, 1, 0, 1, 1, 'Exhumed Spear - Spear Retrieved');

DELETE FROM `gameobject` WHERE `guid` = 99470230;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnDifficulties`, `phaseUseFlags`, `PhaseId`, `PhaseGroup`, `terrainSwapMap`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`, `ScriptName`, `StringId`, `VerifiedBuild`) VALUES
(99470230, 377138, 2444, 0, 0, '0', 0, 0, 0, -1, -1893.32, 4015.6, 514.39, 4.46349, 0, 0, -0.78941, 0.613866, 300, 255, 1, '', NULL, 0);
