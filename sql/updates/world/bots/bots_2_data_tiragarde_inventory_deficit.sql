-- Inventory Deficit (49452), Tiragarde Sound: the Reclaimed Axes (158063) are picked up from the Abandoned Axes (281909), chests
-- with chestPersonalLoot 86510. The first five stand at the RestedXP guide's points; heights from the creatures spawned beside them.
-- Estimates: the last three positions (inside the quest's area), the orientations and the respawn time.

DELETE FROM `gameobject` WHERE `guid` BETWEEN 99580500 AND 99580507;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(99580500, 281909, 1643, 1337, -87, 10.4, 0, 0, 1, 60, 255, 1),
(99580501, 281909, 1643, 1376, -61, 12, 0, 0, 1, 60, 255, 1),
(99580502, 281909, 1643, 1354, -12, 13.5, 0, 0, 1, 60, 255, 1),
(99580503, 281909, 1643, 1379, -13, 13.5, 0, 0, 1, 60, 255, 1),
(99580504, 281909, 1643, 1417, -22, 15.7, 0, 0, 1, 60, 255, 1),
(99580505, 281909, 1643, 1404, -37, 11.7, 0, 0, 1, 60, 255, 1),
(99580506, 281909, 1643, 1427, -86, 6, 0, 0, 1, 60, 255, 1),
(99580507, 281909, 1643, 1384, -110, 6.4, 0, 0, 1, 60, 255, 1);

DELETE FROM `gameobject_loot_template` WHERE `Entry`=86510;
INSERT INTO `gameobject_loot_template` (`Entry`, `ItemType`, `Item`, `QuestRequired`, `MaxCount`, `Comment`) VALUES
(86510, 0, 158063, 1, 1, 'Reclaimed Axe');
