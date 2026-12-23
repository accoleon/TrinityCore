-- Eversong library: three books are chests whose loot is a quest item, and a fourth book is read where it lies.

DELETE FROM `gameobject` WHERE `guid` IN (99898200, 99898201, 99898202, 99898203);
INSERT INTO `gameobject` (`guid`, `id`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(99898200, 555830, 7613.26, -5174.42, 109.54, 0.110155, -0.0550497, -0.998484, 300, 255, 1),
(99898201, 555878, 7592.08, -5190.16, 107.058, 2.61999, -0.966184, -0.257855, 300, 255, 1),
(99898202, 555829, 7518.8, -5245.16, 109.8, 0.110155, -0.0550497, -0.998484, 300, 255, 1),
(99898203, 555832, 7460.42, -5212.9, 105.2, 2.66483, -0.971721, -0.236132, 300, 255, 1);

DELETE FROM `gameobject_loot_template` WHERE `Entry` IN (555829, 555830, 555832);
INSERT INTO `gameobject_loot_template` (`Entry`, `ItemType`, `Item`, `QuestRequired`) VALUES
(555829, 0, 254558, 1),
(555830, 0, 254557, 1),
(555832, 0, 254559, 1);

UPDATE `gameobject_template` SET `Data1`=555829 WHERE `entry`=555829;
UPDATE `gameobject_template` SET `Data1`=555830 WHERE `entry`=555830;
UPDATE `gameobject_template` SET `Data1`=555832 WHERE `entry`=555832;
