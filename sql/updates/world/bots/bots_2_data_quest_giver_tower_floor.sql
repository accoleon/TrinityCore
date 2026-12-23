-- A quest giver in a tower stands on the tower's floor, the level the walkable mesh reaches, not on the
-- terrain under it.

DELETE FROM `creature` WHERE `guid`=99482683;
INSERT INTO `creature` (`guid`, `id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`) VALUES
(99482683, 247394, 7139.04, -4525.88, 134.635, 5.22713, 300);
