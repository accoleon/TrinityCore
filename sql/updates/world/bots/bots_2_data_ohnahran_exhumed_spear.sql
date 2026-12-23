-- Return to Mender (66652): the Exhumed Spear (377138) beside Tombcaller Ganzaya holds Spear Retrieved (192496).

DELETE FROM `gameobject` WHERE `guid`=99470230;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(99470230, 377138, 2444, -1893.32, 4015.6, 514.39, 4.46349, -0.78941, 0.613866, 300, 255, 1);

DELETE FROM `gameobject_loot_template` WHERE `Entry`=377138;
INSERT INTO `gameobject_loot_template` (`Entry`, `ItemType`, `Item`, `QuestRequired`, `Comment`) VALUES
(377138, 0, 192496, 1, 'Exhumed Spear - Spear Retrieved');

UPDATE `gameobject_template` SET `Data1`=377138 WHERE `entry`=377138;
