-- What We Do Best (87457): the one Squatter, the hostile spider at the top of the ramp in the quest giver's house.
-- Position: the quest's own map point (quest_poi_points, objective 458223), on the floor of the upper storey; Wowhead, Zygor and
-- RestedXP name the same room. Respawn: about 60 seconds by a Wowhead comment. Orientation: towards the ramp (estimate).
-- Its level and item are in the quest item loot file.

DELETE FROM `creature` WHERE `guid`=99872900;
INSERT INTO `creature` (`guid`, `id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`) VALUES
(99872900, 238739, 8088, -4281, 51.17, 1.7, 60);

UPDATE `creature_template` SET `faction`=14 WHERE `entry`=238739;
