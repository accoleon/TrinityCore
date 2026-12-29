-- Tiragarde Sound: Stone Soup (48778) in Mistfall Cleft and Lucky Charm (48898) at the Norwington shore.
-- Stone Soup is taken from the Recipe Rock 276837 and turned in at the Bubbling Cauldron 276256; Soup Stones 276270 and the Stirring
-- Bone 276838 lie in the cave. Positions: the Zygor and RestedXP guides' points, z from the navmesh; the estimate is seven of the
-- Soup Stones, put on RestedXP's path through the cave.
-- Lucktail runs away twice (creature_text "runs away to safety!", "runs toward the waterfalls!") and dies the third time: 130600
-- credits "found near bridge" 130579 and 130601 "found on island" 130580. Estimates: the health at which he runs (60%), his way and
-- the 30 seconds until he is back. KillCredit1 credits a kill that comes before he runs.

DELETE FROM `gameobject` WHERE `guid` BETWEEN 99596010 AND 99596021;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(99596010, 276837, 1643, 1422.89, 820.65, 64.39, 0, 0, 1, 120, 255, 1),
(99596011, 276256, 1643, 1541.99, 791.73, 95.21, 0, 0, 1, 120, 255, 1),
(99596012, 276838, 1643, 1590.42, 679.77, 77.64, 0, 0, 1, 30, 255, 1),
(99596013, 276270, 1643, 1419.41, 824.13, 64.33, 0, 0, 1, 30, 255, 1),
(99596014, 276270, 1643, 1484.17, 800.63, 80.71, 0, 0, 1, 30, 255, 1),
(99596015, 276270, 1643, 1552.8, 822.5, 91.1, 0, 0, 1, 30, 255, 1),
(99596016, 276270, 1643, 1562.2, 720.5, 76.83, 0, 0, 1, 30, 255, 1),
(99596017, 276270, 1643, 1459.96, 746.5, 61.85, 0, 0, 1, 30, 255, 1),
(99596018, 276270, 1643, 1484.17, 654.56, 66.8, 0, 0, 1, 30, 255, 1),
(99596019, 276270, 1643, 1539.02, 814.71, 91.6, 0, 0, 1, 30, 255, 1),
(99596020, 276270, 1643, 1541.99, 764.29, 94.77, 0, 0, 1, 30, 255, 1),
(99596021, 276270, 1643, 1591.4, 697.56, 78.8, 0, 0, 1, 30, 255, 1);

DELETE FROM `gameobject_loot_template` WHERE `Entry` IN (276270, 276838);
INSERT INTO `gameobject_loot_template` (`Entry`, `ItemType`, `Item`, `QuestRequired`, `Comment`) VALUES
(276270, 0, 152670, 1, 'Soup Stone'),
(276838, 0, 152678, 1, 'Stirring Bone');
UPDATE `gameobject_template` SET `Data1`=276270, `Data2`=30 WHERE `entry`=276270;
UPDATE `gameobject_template` SET `Data1`=276838, `Data2`=30 WHERE `entry`=276838;

DELETE FROM `gameobject_queststarter` WHERE `id`=276837 AND `quest`=48778;
INSERT INTO `gameobject_queststarter` (`id`, `quest`) VALUES
(276837, 48778);
DELETE FROM `gameobject_questender` WHERE `id`=276256 AND `quest`=48778;
INSERT INTO `gameobject_questender` (`id`, `quest`) VALUES
(276256, 48778);

UPDATE `creature_template` SET `AIName`='SmartAI', `KillCredit1`=130579 WHERE `entry`=130600;
UPDATE `creature_template` SET `AIName`='SmartAI', `KillCredit1`=130580 WHERE `entry`=130601;

DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (130600, 130601);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_flags`, `event_param1`, `event_param2`, `action_type`, `action_param1`, `action_param2`, `target_type`, `target_x`, `target_y`, `target_z`, `comment`) VALUES
(130600, 0, 0, 1, 2, 1, 0, 60, 33, 130579, 0, 24, 0, 0, 0, 'Lucktail - At 60% health - Credit his attackers: found near the bridge'),
(130600, 0, 1, 2, 61, 0, 0, 0, 1, 0, 0, 1, 0, 0, 0, 'Lucktail - On link - Runs away to safety!'),
(130600, 0, 2, 3, 61, 0, 0, 0, 8, 0, 0, 1, 0, 0, 0, 'Lucktail - On link - Set passive'),
(130600, 0, 3, 4, 61, 0, 0, 0, 69, 1, 0, 8, 1000, 1395, 24, 'Lucktail - On link - Run toward the island'),
(130600, 0, 4, 0, 61, 0, 0, 0, 41, 3000, 30, 1, 0, 0, 0, 'Lucktail - On link - Despawn and respawn'),
(130601, 0, 0, 1, 2, 1, 0, 60, 33, 130580, 0, 24, 0, 0, 0, 'Lucktail - At 60% health - Credit his attackers: found on the island'),
(130601, 0, 1, 2, 61, 0, 0, 0, 1, 0, 0, 1, 0, 0, 0, 'Lucktail - On link - Runs toward the waterfalls!'),
(130601, 0, 2, 3, 61, 0, 0, 0, 8, 0, 0, 1, 0, 0, 0, 'Lucktail - On link - Set passive'),
(130601, 0, 3, 4, 61, 0, 0, 0, 69, 1, 0, 8, 1100, 1365, 31, 'Lucktail - On link - Run toward the waterfalls'),
(130601, 0, 4, 0, 61, 0, 0, 0, 41, 3000, 30, 1, 0, 0, 0, 'Lucktail - On link - Despawn and respawn');
