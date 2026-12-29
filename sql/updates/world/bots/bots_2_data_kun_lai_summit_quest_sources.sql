-- Kun-Lai Summit: Repossession (30469), Staying Connected (30795), A Grummle's Luck (30808) and the monks' training at the Peak of Serenity
-- (31833 to 31844, 31944).
-- 30795: the relic brings an image of Lorewalker Cho, whose arrival credits the player who called him.
-- 30469, 30808: the stolen supplies and the bags of luckydos stand in the camps of their thieves.
-- The training: a master's option, while the quest needs it, brings that master to a duel with the player; he yields at a tenth of his
-- health and leaves. Master Hight's last test is taken beside the gong. The masters at the training ground whose scripts the ported set carries
-- have theirs in bots_2_data_six_maps_smart_scripts.sql.
-- Texts: the Pandaria data of LoA-Pandaria. Places: quest_poi_points and the guides' points; heights from the map. Estimates: the number, places
-- and respawn of the objects, the options' texts, the duels' place, level and spells.

UPDATE `creature_template` SET `npcflag`=1, `AIName`='SmartAI' WHERE `entry` IN (66258, 66253, 66254, 66255, 66256, 66257, 66207, 66744);
UPDATE `creature_template` SET `faction`=14, `AIName`='SmartAI' WHERE `entry` IN (66138, 65899, 65960, 66073, 66180, 66149, 65977, 66732);
UPDATE `creature_template_difficulty` SET `ContentTuningID`=1217 WHERE `Entry` IN (66138, 65899, 65960, 66073, 66180, 66149, 65977, 66732, 66744);
UPDATE `creature_template` SET `unit_flags`=0 WHERE `entry`=66257;
UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry`=61297;

DELETE FROM `creature` WHERE `guid` BETWEEN 99998400 AND 99998449;
INSERT INTO `creature` (`guid`, `id`, `map`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `MovementType`) VALUES
(99998400, 66744, 870, 0, 3886.1, 1815.6, 904.34, 0, 300, 0, 0);

DELETE FROM `gameobject` WHERE `guid` BETWEEN 99945050 AND 99945089 OR `guid` BETWEEN 99945340 AND 99945343;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(99945050, 211536, 870, 2775.5, 891.7, 560.89, 5.99, 0.14606819, -0.98927452, 30, 255, 1),
(99945051, 211537, 870, 2847.4, 913.6, 573.11, 4.34, 0.82578499, -0.56398506, 30, 255, 1),
(99945052, 211538, 870, 2762.4, 944.4, 567.89, 3.24, 0.99878974, -0.04918382, 30, 255, 1),
(99945053, 211536, 870, 2764.1, 887.7, 559.55, 3.88, 0.93261501, -0.36087288, 30, 255, 1),
(99945054, 211537, 870, 2728.3, 914.7, 561.91, 4.25, 0.85031979, -0.52626633, 30, 255, 1),
(99945055, 211538, 870, 2811.3, 892.4, 567.77, 0.34, 0.16918235, 0.98558477, 30, 255, 1),
(99945056, 211536, 870, 2797.3, 879.0, 562.87, 5.65, 0.31133037, -0.95030174, 30, 255, 1),
(99945057, 211537, 870, 2789.9, 939.1, 567.66, 4.9, 0.6377647, -0.77023125, 30, 255, 1),
(99945058, 211538, 870, 2807.2, 913.5, 571.97, 5.49, 0.38627771, -0.92238253, 30, 255, 1),
(99945059, 211536, 870, 2808.0, 845.2, 562.69, 5.01, 0.59445896, -0.80412595, 30, 255, 1),
(99945060, 211537, 870, 2819.7, 847.5, 562.73, 2.46, 0.9424888, 0.33423773, 30, 255, 1),
(99945061, 211538, 870, 2773.3, 838.6, 557.7, 2.51, 0.95054936, 0.31057352, 30, 255, 1),
(99945062, 211536, 870, 2783.6, 833.9, 559.16, 0.65, 0.31930879, 0.94765073, 30, 255, 1),
(99945063, 211537, 870, 2763.8, 880.1, 558.37, 3.98, 0.91341336, -0.40703321, 30, 255, 1),
(99945064, 211538, 870, 2818.4, 868.5, 562.69, 0.39, 0.19376653, 0.98104767, 30, 255, 1),
(99945065, 211536, 870, 2777.9, 929.0, 566.7, 0.42, 0.2084599, 0.97803091, 30, 255, 1),
(99945066, 211537, 870, 2765.2, 860.4, 558.4, 1.31, 0.60915924, 0.79304793, 30, 255, 1),
(99945067, 211538, 870, 2766.6, 952.4, 567.86, 1.02, 0.48817725, 0.87274451, 30, 255, 1),
(99945068, 210887, 870, 2356.6, 213.0, 478.44, 2.14, 0.8772005, 0.48012423, 30, 255, 1),
(99945069, 210887, 870, 2324.1, 211.2, 480.59, 0.33, 0.16425233, 0.98641836, 30, 255, 1),
(99945070, 210887, 870, 2362.2, 194.7, 481.03, 0.0, 0.0, 1.0, 30, 255, 1),
(99945071, 210887, 870, 2368.2, 169.6, 489.37, 0.95, 0.45733845, 0.88929272, 30, 255, 1),
(99945072, 210887, 870, 2344.0, 176.8, 481.34, 0.64, 0.31456656, 0.94923542, 30, 255, 1),
(99945073, 210887, 870, 2344.0, 218.8, 476.81, 2.28, 0.9086335, 0.4175945, 30, 255, 1),
(99945074, 210887, 870, 2369.7, 186.0, 482.88, 0.16, 0.07991469, 0.99680171, 30, 255, 1),
(99945075, 210887, 870, 2363.7, 217.6, 479.01, 5.49, 0.38627771, -0.92238253, 30, 255, 1),
(99945076, 210887, 870, 2339.3, 233.2, 475.12, 3.86, 0.93617705, -0.35152884, 30, 255, 1),
(99945077, 210887, 870, 2322.5, 163.8, 479.89, 0.93, 0.4484228, 0.89382157, 30, 255, 1),
(99945078, 210887, 870, 2341.0, 163.9, 483.36, 1.58, 0.71035327, 0.70384532, 30, 255, 1),
(99945079, 210887, 870, 2343.7, 186.4, 479.9, 2.18, 0.88662691, 0.46248537, 30, 255, 1),
(99945080, 210887, 870, 2083.4, 176.9, 478.75, 2.29, 0.9107101, 0.41304614, 30, 255, 1),
(99945081, 210887, 870, 2120.7, 225.0, 476.97, 0.77, 0.37555914, 0.92679843, 30, 255, 1),
(99945082, 210887, 870, 2127.8, 220.7, 477.23, 5.33, 0.4587542, -0.88856321, 30, 255, 1),
(99945083, 210887, 870, 2165.5, 186.3, 477.35, 6.24, 0.02159098, -0.99976689, 30, 255, 1),
(99945084, 210887, 870, 2091.1, 194.6, 478.74, 2.93, 0.99440879, 0.10559908, 30, 255, 1),
(99945085, 210887, 870, 2142.1, 206.3, 476.53, 3.04, 0.99871014, 0.05077448, 30, 255, 1),
(99945086, 210887, 870, 2086.9, 184.9, 478.77, 0.54, 0.26673144, 0.9637709, 30, 255, 1),
(99945087, 210887, 870, 2089.1, 170.7, 480.08, 0.64, 0.31456656, 0.94923542, 30, 255, 1),
(99945088, 210887, 870, 2106.5, 210.1, 476.61, 2.15, 0.87959015, 0.47573224, 30, 255, 1),
(99945089, 210887, 870, 2133.7, 211.7, 476.91, 1.66, 0.73793137, 0.67487576, 30, 255, 1),
(99945340, 210887, 870, 2063.0, 159.1, 476.98, 5.21, 0.5112105, -0.85945554, 30, 255, 1),
(99945341, 210887, 870, 2162.1, 209.9, 477.5, 1.01, 0.48380744, 0.87517447, 30, 255, 1),
(99945342, 210887, 870, 2101.5, 161.3, 480.39, 0.15, 0.07492971, 0.99718882, 30, 255, 1),
(99945343, 210887, 870, 2150.2, 212.4, 476.48, 5.97, 0.15595346, -0.9877644, 30, 255, 1);

UPDATE `gameobject_template` SET `Data1`=`entry` WHERE `entry` IN (210887, 211536, 211537, 211538);
DELETE FROM `gameobject_loot_template` WHERE `Entry` IN (210887, 211536, 211537, 211538);
INSERT INTO `gameobject_loot_template` (`Entry`, `ItemType`, `Item`, `Chance`, `QuestRequired`, `LootMode`, `GroupId`, `MinCount`, `MaxCount`, `Comment`) VALUES
(210887, 0, 79880, 100, 1, 1, 0, 1, 1, 'Untainted Supplies'),
(211536, 0, 81293, 100, 1, 1, 0, 1, 1, 'Stolen Bag of Luckydos'),
(211537, 0, 81293, 100, 1, 1, 0, 1, 1, 'Stolen Bag of Luckydos'),
(211538, 0, 81293, 100, 1, 1, 0, 1, 1, 'Stolen Bag of Luckydos');

DELETE FROM `creature_template_gossip` WHERE `CreatureID` IN (66258, 66253, 66254, 66255, 66256, 66257, 66207, 66744);
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`) VALUES
(66258, 10066258),
(66253, 10066253),
(66254, 10066254),
(66255, 10066255),
(66256, 10066256),
(66257, 10066257),
(66207, 10066207),
(66744, 10066744);

DELETE FROM `gossip_menu` WHERE `MenuID` IN (10066258, 10066253, 10066254, 10066255, 10066256, 10066257, 10066207, 10066744);
INSERT INTO `gossip_menu` (`MenuID`, `TextID`) VALUES
(10066258, 16777215),
(10066253, 16777215),
(10066254, 16777215),
(10066255, 16777215),
(10066256, 16777215),
(10066257, 16777215),
(10066207, 16777215),
(10066744, 16777215);

DELETE FROM `gossip_menu_option` WHERE `MenuID` IN (10066258, 10066253, 10066254, 10066255, 10066256, 10066257, 10066207, 10066744);
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionText`) VALUES
(10066258, 41015, 0, 'I am ready to begin my training.'),
(10066253, 40841, 0, 'I am ready to begin my training.'),
(10066254, 10066254, 0, 'I am ready to begin my training.'),
(10066255, 40843, 0, 'I am ready to begin my training.'),
(10066256, 40975, 0, 'I am ready to begin my training.'),
(10066257, 41014, 0, 'I am ready to begin my training.'),
(10066207, 40709, 0, 'I am ready to begin my training.'),
(10066744, 41235, 0, 'I am ready for my final test.');

DELETE FROM `creature_text` WHERE `CreatureID` IN (66138, 65899, 65960, 66073, 66180, 66149, 65977, 66732);
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `BroadcastTextId`) VALUES
(65899, 0, 0, 'Once you have learned to control your own actions, you must learn to control your opponent to gain the upper hand.  A slowed opponent allows you more time to attack, which can mean the difference between victory and defeat.', 12, 0, 100, 67438),
(65899, 1, 0, 'Bow to me and we shall begin.', 12, 0, 100, 67144),
(65899, 2, 0, 'I am defeated.', 12, 0, 100, 67388),
(65960, 0, 0, 'Sometimes a well timed precision strike is all you need to take down even the toughest of foes.', 12, 0, 100, 67437),
(65960, 1, 0, 'Bow to me and we shall begin.', 12, 0, 100, 67144),
(65960, 2, 0, 'Your power is impressive.  I admit defeat.', 12, 0, 100, 67389),
(65977, 0, 0, 'Some enemies gain most of their power from the weapon that they wield.  Take that away, and their power over you goes with it.', 12, 0, 100, 67436),
(65977, 1, 0, 'Bow to me and we shall begin.', 12, 0, 100, 67144),
(65977, 2, 0, 'Your power is impressive.  I admit defeat.', 12, 0, 100, 67389),
(66073, 0, 0, 'Sometimes the best defense is to prevent your opponent from acting against you.', 12, 0, 100, 67435),
(66073, 1, 0, 'Bow to me and we shall begin.', 12, 0, 100, 67144),
(66073, 2, 0, 'Your power is impressive.  I admit defeat.', 12, 0, 100, 67389),
(66149, 0, 0, 'Not all problems can be solved with your fists.  Sometimes you must center yourself and channel your energy towards a distant target.', 12, 0, 100, 67432),
(66149, 1, 0, 'Bow to me and we shall begin.', 12, 0, 100, 67144),
(66149, 2, 0, 'I am defeated.', 12, 0, 100, 67388),
(66180, 0, 0, 'A well-timed application of force to a pressure point will stop an opponent in their tracks, regardless of what they are doing.  Use this to your advantage to avoid dangerous attacks.', 12, 0, 100, 67431),
(66180, 1, 0, 'Bow to me and we shall begin.', 12, 0, 100, 67144),
(66180, 2, 0, 'Your power is impressive.  I admit defeat.', 12, 0, 100, 67389),
(66732, 0, 0, 'To defeat me, you will need to use all that you have learned from the other masters.  If you can do that, your training will be complete.', 12, 0, 100, 68159),
(66732, 1, 0, 'Bow to me and we shall begin.', 12, 0, 100, 67144),
(66732, 2, 0, 'Well done.  Your training is now complete.  Come see me in the Shrine of the Ox for your reward.', 12, 0, 100, 67870),
(66138, 0, 0, 'As a monk, your reflexes are among your greatest resources.  Often, the ability to think and move quickly can save your life.', 12, 0, 100, 67434),
(66138, 1, 0, 'Bow to me and we shall begin.', 12, 0, 100, 67144),
(66138, 2, 0, 'Well done.  Remember that swiftness of mind and body can keep you alive.', 12, 0, 100, 67386);

DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (66138, 65899, 65960, 66073, 66180, 66149, 65977, 66732, 66207, 66744, 61297);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `target_type`, `target_param1`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(66138, 0, 0, 1, 54, 0, 0, 0, 0, 0, 0, 42, 0, 5, 0, 0, 0, 1, 0, 0, 0, 0, 0, 'Master Cheng - Summoned - Does not die'),
(66138, 0, 1, 0, 61, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 'Master Cheng - Summoned - The lesson'),
(66138, 0, 2, 3, 2, 1, 0, 10, 0, 0, 0, 33, 66138, 0, 0, 0, 0, 24, 0, 0, 0, 0, 0, 'Master Cheng - At a tenth of his health - Quest credit'),
(66138, 0, 3, 4, 61, 0, 0, 0, 0, 0, 0, 1, 2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 'Master Cheng - At a tenth of his health - Yields'),
(66138, 0, 4, 5, 61, 0, 0, 0, 0, 0, 0, 2, 35, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 'Master Cheng - At a tenth of his health - Friendly'),
(66138, 0, 5, 6, 61, 0, 0, 0, 0, 0, 0, 27, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 'Master Cheng - At a tenth of his health - Stop fighting'),
(66138, 0, 6, 0, 61, 0, 0, 0, 0, 0, 0, 41, 4000, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 'Master Cheng - At a tenth of his health - Leaves'),
(66138, 0, 7, 0, 0, 0, 6000, 10000, 18000, 25000, 0, 11, 131664, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 'Master Cheng - In combat - Cast'),
(65899, 0, 0, 1, 54, 0, 0, 0, 0, 0, 0, 42, 0, 5, 0, 0, 0, 1, 0, 0, 0, 0, 0, 'Master Kistane - Summoned - Does not die'),
(65899, 0, 1, 0, 61, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 'Master Kistane - Summoned - The lesson'),
(65899, 0, 2, 3, 2, 1, 0, 10, 0, 0, 0, 33, 65899, 0, 0, 0, 0, 24, 0, 0, 0, 0, 0, 'Master Kistane - At a tenth of his health - Quest credit'),
(65899, 0, 3, 4, 61, 0, 0, 0, 0, 0, 0, 1, 2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 'Master Kistane - At a tenth of his health - Yields'),
(65899, 0, 4, 5, 61, 0, 0, 0, 0, 0, 0, 2, 35, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 'Master Kistane - At a tenth of his health - Friendly'),
(65899, 0, 5, 6, 61, 0, 0, 0, 0, 0, 0, 27, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 'Master Kistane - At a tenth of his health - Stop fighting'),
(65899, 0, 6, 0, 61, 0, 0, 0, 0, 0, 0, 41, 4000, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 'Master Kistane - At a tenth of his health - Leaves'),
(65899, 0, 7, 0, 0, 0, 6000, 10000, 18000, 25000, 0, 11, 129700, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 'Master Kistane - In combat - Cast'),
(65960, 0, 0, 1, 54, 0, 0, 0, 0, 0, 0, 42, 0, 5, 0, 0, 0, 1, 0, 0, 0, 0, 0, 'Master Woo - Summoned - Does not die'),
(65960, 0, 1, 0, 61, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 'Master Woo - Summoned - The lesson'),
(65960, 0, 2, 3, 2, 1, 0, 10, 0, 0, 0, 33, 65960, 0, 0, 0, 0, 24, 0, 0, 0, 0, 0, 'Master Woo - At a tenth of his health - Quest credit'),
(65960, 0, 3, 4, 61, 0, 0, 0, 0, 0, 0, 1, 2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 'Master Woo - At a tenth of his health - Yields'),
(65960, 0, 4, 5, 61, 0, 0, 0, 0, 0, 0, 2, 35, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 'Master Woo - At a tenth of his health - Friendly'),
(65960, 0, 5, 6, 61, 0, 0, 0, 0, 0, 0, 27, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 'Master Woo - At a tenth of his health - Stop fighting'),
(65960, 0, 6, 0, 61, 0, 0, 0, 0, 0, 0, 41, 4000, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 'Master Woo - At a tenth of his health - Leaves'),
(65960, 0, 7, 0, 0, 0, 6000, 10000, 18000, 25000, 0, 11, 131766, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 'Master Woo - In combat - Cast'),
(66073, 0, 0, 1, 54, 0, 0, 0, 0, 0, 0, 42, 0, 5, 0, 0, 0, 1, 0, 0, 0, 0, 0, 'Master Yoon - Summoned - Does not die'),
(66073, 0, 1, 0, 61, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 'Master Yoon - Summoned - The lesson'),
(66073, 0, 2, 3, 2, 1, 0, 10, 0, 0, 0, 33, 66073, 0, 0, 0, 0, 24, 0, 0, 0, 0, 0, 'Master Yoon - At a tenth of his health - Quest credit'),
(66073, 0, 3, 4, 61, 0, 0, 0, 0, 0, 0, 1, 2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 'Master Yoon - At a tenth of his health - Yields'),
(66073, 0, 4, 5, 61, 0, 0, 0, 0, 0, 0, 2, 35, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 'Master Yoon - At a tenth of his health - Friendly'),
(66073, 0, 5, 6, 61, 0, 0, 0, 0, 0, 0, 27, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 'Master Yoon - At a tenth of his health - Stop fighting'),
(66073, 0, 6, 0, 61, 0, 0, 0, 0, 0, 0, 41, 4000, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 'Master Yoon - At a tenth of his health - Leaves'),
(66073, 0, 7, 0, 0, 0, 6000, 10000, 18000, 25000, 0, 11, 131772, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 'Master Yoon - In combat - Cast'),
(66180, 0, 0, 1, 54, 0, 0, 0, 0, 0, 0, 42, 0, 5, 0, 0, 0, 1, 0, 0, 0, 0, 0, 'Master Cheng - Summoned - Does not die'),
(66180, 0, 1, 0, 61, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 'Master Cheng - Summoned - The lesson'),
(66180, 0, 2, 3, 2, 1, 0, 10, 0, 0, 0, 33, 66180, 0, 0, 0, 0, 24, 0, 0, 0, 0, 0, 'Master Cheng - At a tenth of his health - Quest credit'),
(66180, 0, 3, 4, 61, 0, 0, 0, 0, 0, 0, 1, 2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 'Master Cheng - At a tenth of his health - Yields'),
(66180, 0, 4, 5, 61, 0, 0, 0, 0, 0, 0, 2, 35, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 'Master Cheng - At a tenth of his health - Friendly'),
(66180, 0, 5, 6, 61, 0, 0, 0, 0, 0, 0, 27, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 'Master Cheng - At a tenth of his health - Stop fighting'),
(66180, 0, 6, 0, 61, 0, 0, 0, 0, 0, 0, 41, 4000, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 'Master Cheng - At a tenth of his health - Leaves'),
(66180, 0, 7, 0, 0, 0, 6000, 10000, 18000, 25000, 0, 11, 131616, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 'Master Cheng - In combat - Cast'),
(66149, 0, 0, 1, 54, 0, 0, 0, 0, 0, 0, 42, 0, 5, 0, 0, 0, 1, 0, 0, 0, 0, 0, 'Master Tsang - Summoned - Does not die'),
(66149, 0, 1, 0, 61, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 'Master Tsang - Summoned - The lesson'),
(66149, 0, 2, 3, 2, 1, 0, 10, 0, 0, 0, 33, 66149, 0, 0, 0, 0, 24, 0, 0, 0, 0, 0, 'Master Tsang - At a tenth of his health - Quest credit'),
(66149, 0, 3, 4, 61, 0, 0, 0, 0, 0, 0, 1, 2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 'Master Tsang - At a tenth of his health - Yields'),
(66149, 0, 4, 5, 61, 0, 0, 0, 0, 0, 0, 2, 35, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 'Master Tsang - At a tenth of his health - Friendly'),
(66149, 0, 5, 6, 61, 0, 0, 0, 0, 0, 0, 27, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 'Master Tsang - At a tenth of his health - Stop fighting'),
(66149, 0, 6, 0, 61, 0, 0, 0, 0, 0, 0, 41, 4000, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 'Master Tsang - At a tenth of his health - Leaves'),
(66149, 0, 7, 0, 0, 0, 6000, 10000, 18000, 25000, 0, 11, 131604, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 'Master Tsang - In combat - Cast'),
(65977, 0, 0, 1, 54, 0, 0, 0, 0, 0, 0, 42, 0, 5, 0, 0, 0, 1, 0, 0, 0, 0, 0, 'Master Hsu - Summoned - Does not die'),
(65977, 0, 1, 0, 61, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 'Master Hsu - Summoned - The lesson'),
(65977, 0, 2, 3, 2, 1, 0, 10, 0, 0, 0, 33, 65977, 0, 0, 0, 0, 24, 0, 0, 0, 0, 0, 'Master Hsu - At a tenth of his health - Quest credit'),
(65977, 0, 3, 4, 61, 0, 0, 0, 0, 0, 0, 1, 2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 'Master Hsu - At a tenth of his health - Yields'),
(65977, 0, 4, 5, 61, 0, 0, 0, 0, 0, 0, 2, 35, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 'Master Hsu - At a tenth of his health - Friendly'),
(65977, 0, 5, 6, 61, 0, 0, 0, 0, 0, 0, 27, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 'Master Hsu - At a tenth of his health - Stop fighting'),
(65977, 0, 6, 0, 61, 0, 0, 0, 0, 0, 0, 41, 4000, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 'Master Hsu - At a tenth of his health - Leaves'),
(65977, 0, 7, 0, 0, 0, 6000, 10000, 18000, 25000, 0, 11, 131743, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 'Master Hsu - In combat - Cast'),
(66732, 0, 0, 1, 54, 0, 0, 0, 0, 0, 0, 42, 0, 5, 0, 0, 0, 1, 0, 0, 0, 0, 0, 'Master Hight - Summoned - Does not die'),
(66732, 0, 1, 0, 61, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 'Master Hight - Summoned - The lesson'),
(66732, 0, 2, 3, 2, 1, 0, 10, 0, 0, 0, 33, 66732, 0, 0, 0, 0, 24, 0, 0, 0, 0, 0, 'Master Hight - At a tenth of his health - Quest credit'),
(66732, 0, 3, 4, 61, 0, 0, 0, 0, 0, 0, 1, 2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 'Master Hight - At a tenth of his health - Yields'),
(66732, 0, 4, 5, 61, 0, 0, 0, 0, 0, 0, 2, 35, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 'Master Hight - At a tenth of his health - Friendly'),
(66732, 0, 5, 6, 61, 0, 0, 0, 0, 0, 0, 27, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 'Master Hight - At a tenth of his health - Stop fighting'),
(66732, 0, 6, 0, 61, 0, 0, 0, 0, 0, 0, 41, 4000, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 'Master Hight - At a tenth of his health - Leaves'),
(66207, 0, 0, 1, 62, 0, 10066207, 0, 0, 0, 0, 72, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 'Master Hsu - Option selected - Close gossip'),
(66207, 0, 1, 0, 61, 0, 0, 0, 0, 0, 0, 12, 65977, 4, 20000, 0, 7, 8, 0, 3911, 1861, 904.4, 0, 'Master Hsu - Option selected - He comes to duel the player'),
(66744, 0, 0, 1, 62, 0, 10066744, 0, 0, 0, 0, 72, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 'Master Hight - Option selected - Close gossip'),
(66744, 0, 1, 0, 61, 0, 0, 0, 0, 0, 0, 12, 66732, 4, 20000, 0, 7, 8, 0, 3893, 1816, 904.4, 0, 'Master Hight - Option selected - He comes to duel the player'),
(61297, 0, 0, 0, 54, 0, 0, 0, 0, 0, 0, 33, 61166, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 'Image of Lorewalker Cho - Called by the relic - Quest credit');

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup` IN (10066258, 10066253, 10066254, 10066255, 10066256, 10066257, 10066207, 10066744) AND `SourceEntry`=0 AND `SourceId`=0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `Comment`) VALUES
(15, 10066258, 0, 0, 0, 47, 0, 31834, 8, 0, 0, 'Master Cheng - while his quest needs it'),
(15, 10066258, 0, 0, 1, 47, 0, 31840, 8, 0, 0, 'Master Cheng - while his quest needs it'),
(15, 10066253, 0, 0, 0, 47, 0, 31835, 8, 0, 0, 'Master Kistane - while his quest needs it'),
(15, 10066253, 0, 0, 1, 47, 0, 31842, 8, 0, 0, 'Master Kistane - while his quest needs it'),
(15, 10066254, 0, 0, 0, 47, 0, 31833, 8, 0, 0, 'Master Woo - while his quest needs it'),
(15, 10066254, 0, 0, 1, 47, 0, 31841, 8, 0, 0, 'Master Woo - while his quest needs it'),
(15, 10066255, 0, 0, 0, 47, 0, 31836, 8, 0, 0, 'Master Yoon - while his quest needs it'),
(15, 10066255, 0, 0, 1, 47, 0, 31843, 8, 0, 0, 'Master Yoon - while his quest needs it'),
(15, 10066256, 0, 0, 0, 47, 0, 31837, 8, 0, 0, 'Master Cheng - while his quest needs it'),
(15, 10066256, 0, 0, 1, 47, 0, 31844, 8, 0, 0, 'Master Cheng - while his quest needs it'),
(15, 10066257, 0, 0, 0, 47, 0, 31838, 8, 0, 0, 'Master Tsang - while his quest needs it'),
(15, 10066207, 0, 0, 0, 47, 0, 31839, 8, 0, 0, 'Master Hsu - while his quest needs it'),
(15, 10066744, 0, 0, 0, 47, 0, 31944, 8, 0, 0, 'Master Hight - while his quest needs it');
