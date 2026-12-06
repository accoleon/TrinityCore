-- Sweetsuckle (376299) is a chest whose personal loot (Data30 110445) had no gameobject_loot_template row:
-- the click gave nothing. The row gives the quest's bloom while the quest needs it.
DELETE FROM `gameobject_loot_template` WHERE `Entry`=110445 AND `Item`=191160;
INSERT INTO `gameobject_loot_template` (`Entry`, `ItemType`, `Item`, `Chance`, `QuestRequired`, `LootMode`, `GroupId`, `MinCount`, `MaxCount`, `Comment`) VALUES
(110445, 0, 191160, 100, 1, 1, 0, 1, 1, 'Sweetsuckle Bloom');

-- Incense Burner (380938, a spellcaster whose spell 386437 makes its user cast 377805, the kill credit of
-- 191602) had no spawn. One stands at the guide's burn point inside Ohn Seshteng's building.
DELETE FROM `gameobject` WHERE `guid`=99470218;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnDifficulties`, `phaseUseFlags`, `PhaseId`, `PhaseGroup`, `terrainSwapMap`,
 `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`, `ScriptName`, `StringId`, `VerifiedBuild`) VALUES
(99470218, 380938, 2444, 0, 0, '0', 0, 0, 0, -1,
 -280.645, 2062.24, 453.37, 0, 0, 0, 0, 1, 120, 255, 1, '', NULL, 0);
