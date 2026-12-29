-- The Bears and the Bees (49395): the beehives of the woods east of Tagart, each with Sticky Bee Honey for a player on the quest.
-- Places: the guides' points and a second hive some yards beside most of them, heights from the map. Estimates: the second hives, the respawn.
-- The wanted poster beside Tagart's camp offers WANTED: The Hornet (51368), which the guides turn in with it. Estimate: its facing.
UPDATE `gameobject_template` SET `Data1`=278257 WHERE `entry`=278257;

DELETE FROM `gameobject_loot_template` WHERE `Entry`=278257;
INSERT INTO `gameobject_loot_template` (`Entry`, `ItemType`, `Item`, `Chance`, `QuestRequired`, `LootMode`, `GroupId`, `MinCount`, `MaxCount`, `Comment`) VALUES
(278257, 0, 153595, 100, 1, 1, 0, 1, 1, 'Beehive - Sticky Bee Honey');

DELETE FROM `gameobject` WHERE `guid` BETWEEN 99945150 AND 99945170;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(99945150, 278257, 1643, 1306.3, 1620.7, 112.17, 1.49, 0.677972, 0.735088, 30, 255, 1),
(99945151, 278257, 1643, 1306.3, 1612, 112.66, 3.42, 0.990327, -0.138755, 30, 255, 1),
(99945152, 278257, 1643, 1294.9, 1579.2, 112.09, 2.32, 0.916803, 0.399340, 30, 255, 1),
(99945153, 278257, 1643, 1341.8, 1536.9, 111.62, 3.79, 0.947905, -0.318554, 30, 255, 1),
(99945154, 278257, 1643, 1345.8, 1520.6, 107.16, 3.93, 0.923303, -0.384073, 30, 255, 1),
(99945155, 278257, 1643, 1384.3, 1493.9, 113.01, 0.41, 0.203567, 0.979061, 30, 255, 1),
(99945156, 278257, 1643, 1384.3, 1485, 107.52, 0.08, 0.039989, 0.999200, 30, 255, 1),
(99945157, 278257, 1643, 1418.4, 1467.9, 98.66, 5.26, 0.489567, -0.871966, 30, 255, 1),
(99945158, 278257, 1643, 1418.4, 1459, 97.7, 1.63, 0.727726, 0.685868, 30, 255, 1),
(99945159, 278257, 1643, 1353.7, 1467.2, 94.14, 1.47, 0.670587, 0.741831, 30, 255, 1),
(99945160, 278257, 1643, 1353.7, 1458, 104.27, 6.25, 0.016592, -0.999862, 30, 255, 1),
(99945161, 278257, 1643, 1312.7, 1508.7, 111.92, 2.95, 0.995415, 0.095650, 30, 255, 1),
(99945162, 278257, 1643, 1312.7, 1500, 112.29, 5.25, 0.493920, -0.869507, 30, 255, 1),
(99945170, 289313, 1643, 1174.33, 1859.43, 124.43, 5.2, -0.515501, 0.856889, 300, 255, 1);

DELETE FROM `gameobject_queststarter` WHERE `id`=289313 AND `quest`=51368;
INSERT INTO `gameobject_queststarter` (`id`, `quest`) VALUES
(289313, 51368);
