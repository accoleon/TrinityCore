-- Eversong library: three books are chests whose loot is a quest item, and a fourth book is read where it lies.

SET @RECIPES := 555830;
SET @HANDBOOK := 555829;
SET @SONGS := 555832;
SET @LEGENDS := 555878;
SET @RECIPESITEM := 254557;
SET @HANDBOOKITEM := 254558;
SET @SONGSITEM := 254559;
SET @GOGUID := 99898200;

UPDATE `gameobject_template` SET `Data1` = `entry` WHERE `entry` IN (@RECIPES, @HANDBOOK, @SONGS);

DELETE FROM `gameobject_loot_template` WHERE `Entry` IN (@RECIPES, @HANDBOOK, @SONGS);
INSERT INTO `gameobject_loot_template` (`Entry`, `ItemType`, `Item`, `Chance`, `QuestRequired`, `LootMode`, `GroupId`, `MinCount`, `MaxCount`, `Comment`) VALUES
(@RECIPES, 0, @RECIPESITEM, 100, 1, 1, 0, 1, 1, NULL),
(@HANDBOOK, 0, @HANDBOOKITEM, 100, 1, 1, 0, 1, 1, NULL),
(@SONGS, 0, @SONGSITEM, 100, 1, 1, 0, 1, 1, NULL);

DELETE FROM `gameobject` WHERE `guid` BETWEEN @GOGUID AND @GOGUID+3;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `spawnDifficulties`, `PhaseId`, `PhaseGroup`, `terrainSwapMap`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`, `VerifiedBuild`) VALUES
(@GOGUID+0, @RECIPES, 0, '0', 0, 0, -1, 7613.26, -5174.42, 109.54, 0.110155, 0, 0, -0.0550497, -0.998484, 300, 255, 1, 0),
(@GOGUID+1, @LEGENDS, 0, '0', 0, 0, -1, 7592.08, -5190.16, 107.058, 2.61999, 0, 0, -0.966184, -0.257855, 300, 255, 1, 0),
(@GOGUID+2, @HANDBOOK, 0, '0', 0, 0, -1, 7518.8, -5245.16, 109.8, 0.110155, 0, 0, -0.0550497, -0.998484, 300, 255, 1, 0),
(@GOGUID+3, @SONGS, 0, '0', 0, 0, -1, 7460.42, -5212.9, 105.2, 2.66483, 0, 0, -0.971721, -0.236132, 300, 255, 1, 0);
